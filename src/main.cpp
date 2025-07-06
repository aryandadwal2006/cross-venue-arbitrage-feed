#include "arbitrage/http/HttpServer.hpp"
#include "arbitrage/utils/LockFreeQueue.hpp"
#include "arbitrage/utils/ThreadPool.hpp"
#include "arbitrage/websocket/WebSocketFactory.hpp"
#include "arbitrage/ws/SignalServer.hpp"
#include "arbitrage/config/ConfigLoader.hpp"
#include "arbitrage/arbitrage/ArbitrageDetector.hpp"
#include "arbitrage/orderbook/OrderBook.hpp"
#include "arbitrage/orderbook/JsonParser.hpp"
#include "arbitrage/orderbook/OrderBookUpdate.hpp"

#include <boost/asio.hpp>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/spdlog.h>
#include <memory>
#include <thread>

int main() {
    auto logger = spdlog::basic_logger_mt("arb_log", "arbitrage.log");
    spdlog::set_default_logger(logger);
    spdlog::set_level(spdlog::level::info);

    auto cfg = arbitrage::config::ConfigLoader::load("config/fees_and_sizes.json");
    spdlog::info("Loaded config: {} fees, volatility {}%", 
                 cfg.fees.size(), cfg.volatilityRate * 100);

    boost::asio::io_context ioc{1};

    auto httpL = std::shared_ptr<arbitrage::http::HttpListener>(
        new arbitrage::http::HttpListener(ioc, {boost::asio::ip::make_address("0.0.0.0"),8080})
    );
    httpL->run(); spdlog::info("HTTP on 8080");

    auto sigS = std::shared_ptr<arbitrage::ws::SignalServer>(
        new arbitrage::ws::SignalServer(ioc, {boost::asio::ip::make_address("0.0.0.0"),8090})
    );
    sigS->run(); spdlog::info("WebSocket on 8090");

    arbitrage::orderbook::OrderBook okxBook, bybitBook, derBook;
    arbitrage::arbitrage::ArbitrageDetector det(0.1);
    det.setRiskParams(cfg.fees, cfg.orderSize, cfg.volatilityRate);
    det.registerOrderBook("OKX", &okxBook);
    det.registerOrderBook("BYBIT", &bybitBook);
    det.registerOrderBook("DERIBIT", &derBook);
    arbitrage::arbitrage::ArbitrageDetector::setCallback(
        [sigS](auto const& opp){ sigS->broadcast(opp); }
    );

    arbitrage::utils::LockFreeQueue queue{1024};
    arbitrage::utils::ThreadPool pool{3, queue};
    pool.start();

    auto okx   = arbitrage::websocket::makeOKXClient(&queue);
    auto bybit = arbitrage::websocket::makeBybitClient(&queue);
    auto der   = arbitrage::websocket::makeDeribitClient(&queue);
    okx->connect(); okx->subscribe("BTC-USDT");
    bybit->connect(); bybit->subscribe("BTCUSDT");
    der->connect(); der->subscribe("BTC_USDT");

    std::thread([&](){
    while (true) {
        std::string* raw = nullptr;
        if (!queue.pop(raw)) continue;

        // 1) Parse into update struct
        arbitrage::orderbook::OrderBookUpdate upd;
        if (arbitrage::orderbook::parseRawMessage(*raw, upd)) {
            // 2) Apply to the right OrderBook
            auto& book = (upd.exchange=="OKX"   ? okxBook
                         : upd.exchange=="BYBIT" ? bybitBook
                                                 : derBook);
            book.applyUpdate(upd);

            // 3) Update detector with new best prices
            auto [bid, ask] = book.getBestBidAsk();
            det.updateBook(upd.exchange, bid, ask);

            // 4) Run detection
            det.detect();
        }
        delete raw;
    }
    }).detach();

    spdlog::info("Engine running; Ctrl+C to exit");
    ioc.run();
    pool.stop();
    return 0;
}
