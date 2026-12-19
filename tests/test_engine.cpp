#include "arbitrage/arbitrage/ArbitrageDetector.hpp"
#include "arbitrage/orderbook/MarketUpdate.hpp"
#include "arbitrage/orderbook/OrderBook.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void require_near(double actual, double expected, double tolerance, const std::string& message) {
    require(std::abs(actual - expected) <= tolerance,
            message + " (actual=" + std::to_string(actual) +
            ", expected=" + std::to_string(expected) + ")");
}

void test_parser_and_snapshot() {
    const auto update = arbitrage::orderbook::parse_market_update(
        R"({"timestamp_ms":"123","exchange":"OKX","symbol":"BTC-USDT","type":"snapshot","bids":[["100","2"]],"asks":[[101,1.5]]})");
    require(update.exchange == "OKX", "parser should preserve exchange");
    require(update.timestamp_ms == 123, "parser should accept integer timestamp strings");
    require(update.bids.size() == 1 && update.asks.size() == 1, "parser should read both sides");

    arbitrage::orderbook::OrderBook book;
    book.apply(update);
    require(book.initialized(), "snapshot should initialize the book");
    require_near(*book.vwap(arbitrage::orderbook::BookSide::asks, 1.0),
                 101.0, 1e-9, "snapshot ask VWAP should match top level");
}

void test_delta_and_multi_level_vwap() {
    arbitrage::orderbook::OrderBook book;
    auto snapshot = arbitrage::orderbook::parse_market_update(
        R"({"exchange":"OKX","symbol":"BTC-USDT","type":"snapshot","bids":[[100,1]],"asks":[[101,0.25],[102,0.75]]})");
    book.apply(snapshot);

    const auto initial_vwap = book.vwap(arbitrage::orderbook::BookSide::asks, 0.5);
    require(initial_vwap.has_value(), "multi-level order should be executable");
    require_near(*initial_vwap, 101.5, 1e-9, "VWAP should consume more than one level");

    auto delta = arbitrage::orderbook::parse_market_update(
        R"({"exchange":"OKX","symbol":"BTC-USDT","type":"delta","bids":[],"asks":[[101,0],[103,1]]})");
    book.apply(delta);
    require(book.level_count(arbitrage::orderbook::BookSide::asks) == 2,
            "zero quantity should delete a level and delta should add a level");

    const auto updated_vwap = book.vwap(arbitrage::orderbook::BookSide::asks, 0.5);
    require(updated_vwap.has_value(), "updated book should retain sufficient depth");
    require_near(*updated_vwap, 102.0, 1e-9, "deleted price level must not remain executable");
}

void test_delta_requires_snapshot() {
    arbitrage::orderbook::OrderBook book;
    const auto delta = arbitrage::orderbook::parse_market_update(
        R"({"exchange":"OKX","symbol":"BTC-USDT","type":"delta","bids":[[100,1]],"asks":[]})");
    bool threw = false;
    try {
        book.apply(delta);
    } catch (const std::logic_error&) {
        threw = true;
    }
    require(threw, "delta before snapshot must be rejected");
}

void test_fee_adjusted_arbitrage() {
    arbitrage::orderbook::OrderBook buy_book;
    buy_book.apply(arbitrage::orderbook::parse_market_update(
        R"({"exchange":"OKX","symbol":"BTC-USDT","type":"snapshot","bids":[[100,2]],"asks":[[101,2]]})"));

    arbitrage::orderbook::OrderBook sell_book;
    sell_book.apply(arbitrage::orderbook::parse_market_update(
        R"({"exchange":"BYBIT","symbol":"BTC-USDT","type":"snapshot","bids":[[102,2]],"asks":[[103,2]]})"));

    std::map<std::string, arbitrage::orderbook::OrderBook> books;
    books.emplace("OKX", buy_book);
    books.emplace("BYBIT", sell_book);

    arbitrage::arbitrage::DetectorConfig config;
    config.taker_fees = {{"OKX", 0.001}, {"BYBIT", 0.001}};
    config.order_sizes = {{"BTC-USDT", 0.5}};
    config.min_profit_pct = 0.1;

    const arbitrage::arbitrage::ArbitrageDetector detector(config);
    const auto opportunities = detector.detect(books, "BTC-USDT");
    require(opportunities.size() == 1, "detector should find one profitable direction");
    require(opportunities.front().buy_exchange == "OKX", "detector should buy on the cheaper venue");
    require(opportunities.front().sell_exchange == "BYBIT", "detector should sell on the richer venue");

    const double expected_buy = 101.0 * 1.001;
    const double expected_sell = 102.0 * 0.999;
    const double expected_pct = (expected_sell - expected_buy) / expected_buy * 100.0;
    require_near(opportunities.front().net_profit_pct, expected_pct, 1e-9,
                 "detector should apply both taker fees");
    require_near(opportunities.front().estimated_net_profit,
                 (expected_sell - expected_buy) * 0.5, 1e-9,
                 "detector should calculate net profit for configured quantity");
}

} // namespace

int main() {
    try {
        test_parser_and_snapshot();
        test_delta_and_multi_level_vwap();
        test_delta_requires_snapshot();
        test_fee_adjusted_arbitrage();
        std::cout << "All engine tests passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "Test failure: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
