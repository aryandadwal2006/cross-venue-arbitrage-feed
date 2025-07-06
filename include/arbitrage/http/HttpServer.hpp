#pragma once

#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/version.hpp>
#include <boost/asio.hpp>
#include <nlohmann/json.hpp>
#include <memory>
#include <string>
#include <iostream>

namespace arbitrage::http {

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = net::ip::tcp;

// HTTP session class to handle individual connections
class HttpSession : public std::enable_shared_from_this<HttpSession> {
    beast::tcp_stream stream_;
    beast::flat_buffer buffer_;
    http::request<http::string_body> req_;

public:
    explicit HttpSession(tcp::socket&& socket)
        : stream_(std::move(socket)) {}

    void run() {
        net::dispatch(stream_.get_executor(),
            beast::bind_front_handler(&HttpSession::doRead, shared_from_this()));
    }

private:
    void doRead() {
        req_ = {};
        stream_.expires_after(std::chrono::seconds(30));
        
        http::async_read(stream_, buffer_, req_,
            beast::bind_front_handler(&HttpSession::onRead, shared_from_this()));
    }

    void onRead(beast::error_code ec, std::size_t bytes_transferred) {
        boost::ignore_unused(bytes_transferred);
        
        if(ec == http::error::end_of_stream) {
            return doClose();
        }
        
        if(ec) {
            std::cerr << "HTTP read error: " << ec.message() << std::endl;
            return;
        }

        // Process the request
        handleRequest();
    }

    void handleRequest() {
        // Create response
        http::response<http::string_body> res{http::status::ok, req_.version()};
        res.set(http::field::server, BOOST_BEAST_VERSION_STRING);
        res.set(http::field::content_type, "text/plain");

        // Route the request
        if(req_.method() != http::verb::get) {
            res.result(http::status::method_not_allowed);
            res.body() = "Method Not Allowed";
        }
        else if(req_.target() == "/health") {
            res.body() = "OK";
        }
        else if(req_.target() == "/config") {
            nlohmann::json j;
            j["exchanges"] = {"OKX", "BINANCE", "BYBIT"};
            j["pairs"] = {"BTC-USDT", "ETH-USDT"};
            j["threshold"] = 0.1;
            j["port"] = 8080;
            res.set(http::field::content_type, "application/json");
            res.body() = j.dump(2);
        }
        else {
            res.result(http::status::not_found);
            res.body() = "Not Found";
        }

        res.prepare_payload();
        
        // Send the response
        http::async_write(stream_, res,
            beast::bind_front_handler(&HttpSession::onWrite, shared_from_this()));
    }

    void onWrite(beast::error_code ec, std::size_t bytes_transferred) {
        boost::ignore_unused(bytes_transferred);
        
        if(ec) {
            std::cerr << "HTTP write error: " << ec.message() << std::endl;
            return;
        }
        
        doClose();
    }

    void doClose() {
        beast::error_code ec;
        stream_.socket().shutdown(tcp::socket::shutdown_send, ec);
    }
};

// HTTP listener class to accept connections
class HttpListener : public std::enable_shared_from_this<HttpListener> {
    net::io_context& ioc_;
    tcp::acceptor acceptor_;

public:
    HttpListener(net::io_context& ioc, tcp::endpoint endpoint)
        : ioc_(ioc), acceptor_(net::make_strand(ioc)) {
        beast::error_code ec;

        acceptor_.open(endpoint.protocol(), ec);
        if(ec) {
            std::cerr << "HTTP listener open error: " << ec.message() << std::endl;
            return;
        }

        acceptor_.set_option(net::socket_base::reuse_address(true), ec);
        if(ec) {
            std::cerr << "HTTP listener set_option error: " << ec.message() << std::endl;
            return;
        }

        acceptor_.bind(endpoint, ec);
        if(ec) {
            std::cerr << "HTTP listener bind error: " << ec.message() << std::endl;
            return;
        }

        acceptor_.listen(net::socket_base::max_listen_connections, ec);
        if(ec) {
            std::cerr << "HTTP listener listen error: " << ec.message() << std::endl;
            return;
        }
    }

    void run() {
        doAccept();
    }

private:
    void doAccept() {
        acceptor_.async_accept(
            net::make_strand(ioc_),
            beast::bind_front_handler(&HttpListener::onAccept, shared_from_this()));
    }

    void onAccept(beast::error_code ec, tcp::socket socket) {
        if(ec) {
            std::cerr << "HTTP accept error: " << ec.message() << std::endl;
        } else {
            std::make_shared<HttpSession>(std::move(socket))->run();
        }

        doAccept();
    }
};

} // namespace arbitrage::http
