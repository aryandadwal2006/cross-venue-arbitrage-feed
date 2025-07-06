#pragma once

#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/beast/websocket/stream.hpp>
#include <boost/asio.hpp>
#include <nlohmann/json.hpp>
#include <set>
#include <mutex>
#include <memory>
#include "arbitrage/arbitrage/ArbitrageOpportunity.hpp"

namespace arbitrage::ws {

namespace beast      = boost::beast;
namespace websocket = beast::websocket;
namespace net       = boost::asio;
using tcp           = net::ip::tcp;

class SignalSession : public std::enable_shared_from_this<SignalSession> {
    websocket::stream<beast::tcp_stream> ws_;
    beast::flat_buffer                   buffer_;
    std::mutex&                          clients_mutex_;
    std::set<SignalSession*>&            clients_;

public:
    SignalSession(tcp::socket&& socket,
                  std::mutex& mtx,
                  std::set<SignalSession*>& clients)
      : ws_(std::move(socket))
      , clients_mutex_(mtx)
      , clients_(clients)
    {}

    // Start the session
    void run() {
        // Set timeout and accept handshake
        ws_.set_option(websocket::stream_base::timeout::suggested(beast::role_type::server));
        ws_.accept();

        // Register this session
        {
            std::lock_guard<std::mutex> lock(clients_mutex_);
            clients_.insert(this);
        }

        // Start reading to detect disconnect
        doRead();
    }

    // Send a JSON message
    void send(const nlohmann::json& msg) {
        auto s = msg.dump();
        ws_.text(true);
        ws_.async_write(
            net::buffer(s),
            [](beast::error_code /*ec*/, std::size_t /*bytes*/) {}
        );
    }

    // Close this session
    void close() {
        beast::error_code ec;
        ws_.close(websocket::close_code::normal, ec);
    }

private:
    void doRead() {
        auto self = shared_from_this();
        ws_.async_read(
            buffer_,
            [self](beast::error_code /*ec*/, std::size_t /*bytes*/) {
                // On any error or client close, unregister
                std::lock_guard<std::mutex> lock(self->clients_mutex_);
                self->clients_.erase(self.get());
            }
        );
    }
};

class SignalServer : public std::enable_shared_from_this<SignalServer> {
    net::io_context&         ioc_;
    tcp::acceptor            acceptor_;
    std::mutex               clients_mutex_;
    std::set<SignalSession*> clients_;

public:
    SignalServer(net::io_context& ioc, tcp::endpoint endpoint)
      : ioc_(ioc)
      , acceptor_(net::make_strand(ioc))
    {
        beast::error_code ec;
        acceptor_.open  (endpoint.protocol(),             ec);
        acceptor_.set_option(net::socket_base::reuse_address(true), ec);
        acceptor_.bind  (endpoint,                         ec);
        acceptor_.listen(net::socket_base::max_listen_connections, ec);
    }

    // Start accepting incoming WebSocket connections
    void run() {
        doAccept();
    }

    // Broadcast an arbitrage opportunity to all connected clients
    void broadcast(const ::arbitrage::arbitrage::ArbitrageOpportunity& opp) {
        nlohmann::json j = {
            {"buyExchange",   opp.buyExchange},
            {"sellExchange",  opp.sellExchange},
            {"symbol",        opp.symbol},
            {"buyPrice",      opp.buyPrice},
            {"sellPrice",     opp.sellPrice},
            {"profitPercent", opp.profitPercent}
        };
        std::lock_guard<std::mutex> lock(clients_mutex_);
        for (auto* sess : clients_) {
            sess->send(j);
        }
    }

private:
    void doAccept() {
        acceptor_.async_accept(
            net::make_strand(ioc_),
            [self = shared_from_this()](beast::error_code ec, tcp::socket sock) {
                if (!ec) {
                    std::make_shared<SignalSession>(
                        std::move(sock),
                        self->clients_mutex_,
                        self->clients_
                    )->run();
                }
                // Continue accepting
                self->doAccept();
            }
        );
    }
};

} // namespace arbitrage::ws
