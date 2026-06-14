#ifdef BUILD_WITH_BOOST_BEAST

#include "websocket_beast_client.h"
#include <boost/beast/websocket/ssl.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio/ssl/stream.hpp>
#include <thread>
#include <iostream>

using namespace std;

namespace realtime {

namespace beast = boost::beast;
namespace http = beast::http;
namespace websocket = beast::websocket;
namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;
using json = nlohmann::json;

struct WebSocketBeastClient::Impl {
    WebSocketClientConfig config;
    function<void(const string&)> msg_handler;
    atomic<ConnectionState> state{ConnectionState::DISCONNECTED};

    net::io_context ioc;
    net::ssl::context ctx{net::ssl::context::tlsv12_client};
    std::unique_ptr<websocket::stream<beast::ssl_stream<tcp::socket>>> ws;
    thread ioc_thread;
    thread read_thread;
    mutex mtx; // protects subscriptions and state transitions
    mutex write_mtx; // serializes writes
    vector<string> subscriptions;
    atomic<bool> stop_requested{false};

    Impl() {
        ctx.set_default_verify_paths();
        ctx.set_verify_mode(net::ssl::verify_peer);
    }

    ~Impl() {
        stop();
    }

    void run_io() {
        ioc.run();
    }

    void stop() {
        stop_requested = true;
        try {
            lock_guard<mutex> lk(mtx);
            if (ws && ws->is_open()) {
                // Close the underlying socket to safely interrupt blocking reads
                beast::error_code ec;
                beast::get_lowest_layer(*ws).close(ec);
                if (config.verbose_logging && ec) std::cerr << "[lowest_layer close ec] " << ec.message() << "\n";
            }
        } catch (...) {}

        // Stop io_context and join threads
        ioc.stop();
        if (read_thread.joinable()) read_thread.join();
        if (ioc_thread.joinable()) ioc_thread.join();
        state = ConnectionState::SHUTDOWN;
    }

    void on_read(beast::flat_buffer& buffer) {
        try {
            string msg = beast::buffers_to_string(buffer.data());
            if (msg_handler) msg_handler(msg);
        } catch (...) {}
    }
};

WebSocketBeastClient::WebSocketBeastClient() : impl_(new Impl()) {}
WebSocketBeastClient::~WebSocketBeastClient() { impl_.reset(); }

void WebSocketBeastClient::configure(const WebSocketClientConfig& config) {
    impl_->config = config;
}

void WebSocketBeastClient::connect() {
    if (impl_->state == ConnectionState::CONNECTED) return;
    impl_->state = ConnectionState::CONNECTING;

    // Parse uri e.g. wss://stream.binance.com:9443/ws
    string uri = impl_->config.uri;
    // Basic parsing
    const string https_prefix = "wss://";
    if (uri.rfind(https_prefix, 0) != 0) {
        throw std::runtime_error("Only wss:// URIs supported");
    }
    string hostport = uri.substr(https_prefix.size());
    string host = hostport;
    string target = "/";
    string port = "443";
    auto pos = hostport.find('/');
    if (pos != string::npos) {
        host = hostport.substr(0,pos);
        target = hostport.substr(pos);
    }
    auto colon = host.find(':');
    if (colon != string::npos) {
        port = host.substr(colon+1);
        host = host.substr(0,colon);
    }

    // Resolve and connect
    tcp::resolver resolver(impl_->ioc);
    auto const results = resolver.resolve(host, port);
    impl_->ws = std::make_unique<websocket::stream<beast::ssl_stream<tcp::socket>>>(impl_->ioc, impl_->ctx);

    if (impl_->config.verify_peer) {
        impl_->ctx.set_verify_mode(net::ssl::verify_peer);
    } else {
        impl_->ctx.set_verify_mode(net::ssl::verify_none);
    }

    net::connect(beast::get_lowest_layer(*impl_->ws), results);

    if (impl_->config.verify_peer) {
        impl_->ctx.set_verify_mode(net::ssl::verify_peer);
        impl_->ws->next_layer().set_verify_mode(net::ssl::verify_peer);
    } else {
        impl_->ctx.set_verify_mode(net::ssl::verify_none);
        impl_->ws->next_layer().set_verify_mode(net::ssl::verify_none);
    }

    impl_->ws->next_layer().handshake(net::ssl::stream_base::client);
    impl_->ws->set_option(websocket::stream_base::timeout::suggested(beast::role_type::client));
    impl_->ws->handshake(host, target);

    impl_->state = ConnectionState::CONNECTED;

    // Start ioc thread
    impl_->ioc_thread = thread([this]{ impl_->run_io(); });

    // Start a single dedicated read thread (joinable)
    auto self = impl_.get();
    impl_->read_thread = thread([self](){
        beast::flat_buffer buffer;
        try {
            while (!self->stop_requested.load() && self->ws && self->ws->is_open()) {
                beast::error_code ec;
                self->ws->read(buffer, ec);
                if (ec) {
                    if (self->config.verbose_logging) std::cerr << "[beast read ec] " << ec.message() << "\n";
                    break;
                }
                self->on_read(buffer);
                buffer.consume(buffer.size());
            }
        } catch (const std::exception& ex) {
            if (self->config.verbose_logging) std::cerr << "[beast read exception] " << ex.what() << "\n";
        }
        self->state = ConnectionState::DISCONNECTED;
    });
}

void WebSocketBeastClient::disconnect() {
    impl_->stop();
}

bool WebSocketBeastClient::is_connected() const {
    return impl_->state == ConnectionState::CONNECTED;
}

void WebSocketBeastClient::send(const string& message) {
    if (!impl_->ws) return;
    lock_guard<mutex> lk(impl_->write_mtx);
    beast::error_code ec;
    impl_->ws->write(net::buffer(message), ec);
    if (ec && impl_->config.verbose_logging) std::cerr << "[beast write ec] " << ec.message() << "\n";
}

void WebSocketBeastClient::subscribe(const string& stream) {
    // Binance websocket uses JSON subscribe messages for combined streams when using websocket API
    // For simplicity, send a subscribe JSON via send(). Upstream may call subscribe multiple times.
    impl_->subscriptions.push_back(stream);
    json j;
    j["method"] = "SUBSCRIBE";
    j["params"] = json::array({stream});
    j["id"] = 1;
    send(j.dump());
}

void WebSocketBeastClient::set_message_handler(function<void(const string&)> handler) {
    impl_->msg_handler = std::move(handler);
}

ConnectionState WebSocketBeastClient::get_connection_state() const {
    return impl_->state.load();
}

} // namespace realtime

#endif // BUILD_WITH_BOOST_BEAST
