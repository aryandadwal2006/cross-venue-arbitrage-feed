#include "arbitrage/websocket/IWebSocketConnection.hpp"
#include "arbitrage/websocket/WebSocketFactory.hpp"
#include "arbitrage/utils/WinCerts.hpp"
#include "arbitrage/utils/LockFreeQueue.hpp"
#include <boost/beast/core.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/beast/websocket/ssl.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl/stream.hpp>
#include <openssl/err.h>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

namespace arbitrage::websocket {

namespace beast      = boost::beast;
namespace websocket = beast::websocket;
namespace net       = boost::asio;
namespace ssl       = net::ssl;
using tcp           = net::ip::tcp;

class WebSocketConnectionSSL : public IWebSocketConnection {
    std::string host_, port_, target_, exchange_;
    MessageHandler handler_;
    net::io_context ioc_;
    ssl::context ctx_;
    std::unique_ptr<websocket::stream<ssl::stream<tcp::socket>>> ws_;
    arbitrage::utils::LockFreeQueue* queue_;

public:
    WebSocketConnectionSSL(std::string host,
                           std::string port,
                           std::string target,
                           std::string exchange,
                           arbitrage::utils::LockFreeQueue* queue = nullptr)
        : host_(std::move(host))
        , port_(std::move(port))
        , target_(std::move(target))
        , exchange_(std::move(exchange))
        , ctx_(ssl::context::tlsv12_client)
        , queue_(queue)
    {
        load_windows_root_certs(ctx_);
        ctx_.set_verify_mode(ssl::verify_peer);
    }

    void setMessageHandler(MessageHandler h) override {
        handler_ = std::move(h);
    }

    void setQueue(arbitrage::utils::LockFreeQueue* queue) {
        queue_ = queue;
    }

    void connect() override {
        std::thread([this]() {
            try {
                tcp::resolver resolver{ioc_};
                auto const results = resolver.resolve(host_, port_);

                ws_ = std::make_unique<websocket::stream<ssl::stream<tcp::socket>>>(
                    ioc_, ctx_);

                // Correctly connect the underlying socket
                boost::asio::connect(
                    beast::get_lowest_layer(*ws_),
                    results
                );

                if (!SSL_set_tlsext_host_name(
                        ws_->next_layer().native_handle(),
                        host_.c_str()))
                {
                    throw beast::system_error{
                        static_cast<int>(ERR_get_error()),
                        net::error::get_ssl_category()
                    };
                }

                // Perform TLS handshake
                ws_->next_layer().handshake(ssl::stream_base::client);

                // Suggest timeouts for the WebSocket stream
                ws_->set_option(
                    websocket::stream_base::timeout::suggested(
                        beast::role_type::client));
                ws_->set_option(websocket::stream_base::decorator(
                    [](websocket::request_type& req) {
                        req.set(beast::http::field::user_agent,
                                std::string(BOOST_BEAST_VERSION_STRING)
                                + " websocket-client-ssl");
                    }));

                // Complete WebSocket handshake
                ws_->handshake(host_, target_);

                // Read loop
                while (true) {
                    beast::flat_buffer buffer;
                    ws_->read(buffer);
                    std::string msg = beast::buffers_to_string(buffer.data());

                    std::cout << "[" << exchange_ << "] "
                              << msg.substr(0, 80) << "...\n";

                    // Push to lock-free queue if configured
                    if (queue_) {
                        auto* ptr = new std::string(msg);
                        if (!queue_->push(ptr)) {
                            delete ptr;
                            std::cerr << "[" << exchange_
                                      << "] Queue full, dropping message\n";
                        }
                    }

                    // Invoke handler for backward compatibility
                    if (handler_) {
                        MarketMessage mm;
                        mm.raw      = msg;
                        mm.exchange = exchange_;
                        mm.symbol   = extractSymbol(target_);
                        handler_(mm);
                    }
                }
            }
            catch (const std::exception& e) {
                std::cerr << "[" << exchange_ << target_
                          << "] Exception: " << e.what() << "\n";
            }
        }).detach();
    }

    void subscribe(const std::string& symbol) override {
        std::cout << "[" << exchange_ << "] Auto-subscribed to "
                  << symbol << "\n";
    }

private:
    static std::string extractSymbol(const std::string& tgt) {
        if (tgt.find("BTC-USDT")  != std::string::npos) return "BTC-USDT";
        if (tgt.find("BTCUSDT")   != std::string::npos) return "BTCUSDT";
        if (tgt.find("BTC_USDT")  != std::string::npos) return "BTC_USDT";
        return "UNKNOWN";
    }
};

// Factory functions with queue support
std::shared_ptr<IWebSocketConnection>
makeOKXClient(arbitrage::utils::LockFreeQueue* q) {
    return std::make_shared<WebSocketConnectionSSL>(
        "ws.gomarket-cpp.goquant.io", "443",
        "/ws/l2-orderbook/okx/BTC-USDT", "OKX", q);
}

std::shared_ptr<IWebSocketConnection>
makeBybitClient(arbitrage::utils::LockFreeQueue* q) {
    return std::make_shared<WebSocketConnectionSSL>(
        "ws.gomarket-cpp.goquant.io", "443",
        "/ws/l2-orderbook/bybit/BTCUSDT/spot", "BYBIT", q);
}

std::shared_ptr<IWebSocketConnection>
makeDeribitClient(arbitrage::utils::LockFreeQueue* q) {
    return std::make_shared<WebSocketConnectionSSL>(
        "ws.gomarket-cpp.goquant.io", "443",
        "/ws/l2-orderbook/deribit/BTC_USDT", "DERIBIT", q);
}

// Backward-compatible overloads
std::shared_ptr<IWebSocketConnection> makeOKXClient() {
    return makeOKXClient(nullptr);
}
std::shared_ptr<IWebSocketConnection> makeBybitClient() {
    return makeBybitClient(nullptr);
}
std::shared_ptr<IWebSocketConnection> makeDeribitClient() {
    return makeDeribitClient(nullptr);
}

}  // namespace arbitrage::websocket
