#include "arbitrage/arbitrage/ArbitrageDetector.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace arbitrage::arbitrage {

ArbitrageDetector::ArbitrageDetector(DetectorConfig config)
    : config_(std::move(config)) {
    if (!std::isfinite(config_.min_profit_pct)) {
        throw std::invalid_argument("min_profit_pct must be finite");
    }
    for (const auto& [exchange, fee] : config_.taker_fees) {
        if (exchange.empty() || !std::isfinite(fee) || fee < 0.0 || fee >= 1.0) {
            throw std::invalid_argument("Each taker fee must be in [0, 1)");
        }
    }
    for (const auto& [symbol, quantity] : config_.order_sizes) {
        if (symbol.empty() || !std::isfinite(quantity) || quantity <= 0.0) {
            throw std::invalid_argument("Each configured order size must be positive and finite");
        }
    }
}

double ArbitrageDetector::fee_for(const std::string& exchange) const {
    const auto fee = config_.taker_fees.find(exchange);
    if (fee == config_.taker_fees.end()) {
        throw std::invalid_argument("Missing taker fee for exchange: " + exchange);
    }
    return fee->second;
}

std::vector<ArbitrageOpportunity> ArbitrageDetector::detect(
    const std::map<std::string, orderbook::OrderBook>& books,
    const std::string& symbol) const {
    const auto size_it = config_.order_sizes.find(symbol);
    if (size_it == config_.order_sizes.end()) {
        throw std::invalid_argument("Missing configured order size for symbol: " + symbol);
    }
    const double quantity = size_it->second;

    std::vector<ArbitrageOpportunity> opportunities;
    for (const auto& [buy_exchange, buy_book] : books) {
        if (!buy_book.initialized()) {
            continue;
        }
        const auto buy_vwap = buy_book.vwap(orderbook::BookSide::asks, quantity);
        if (!buy_vwap) {
            continue;
        }
        const double buy_fee = fee_for(buy_exchange);
        const double effective_buy_price = *buy_vwap * (1.0 + buy_fee);

        for (const auto& [sell_exchange, sell_book] : books) {
            if (buy_exchange == sell_exchange || !sell_book.initialized()) {
                continue;
            }
            const auto sell_vwap = sell_book.vwap(orderbook::BookSide::bids, quantity);
            if (!sell_vwap) {
                continue;
            }
            const double sell_fee = fee_for(sell_exchange);
            const double effective_sell_price = *sell_vwap * (1.0 - sell_fee);
            const double net_profit_pct =
                (effective_sell_price - effective_buy_price) / effective_buy_price * 100.0;

            if (net_profit_pct + 1e-12 < config_.min_profit_pct) {
                continue;
            }

            opportunities.push_back(ArbitrageOpportunity{
                symbol,
                buy_exchange,
                sell_exchange,
                quantity,
                *buy_vwap,
                *sell_vwap,
                buy_fee,
                sell_fee,
                (effective_sell_price - effective_buy_price) * quantity,
                net_profit_pct
            });
        }
    }

    std::sort(opportunities.begin(), opportunities.end(),
        [](const ArbitrageOpportunity& lhs, const ArbitrageOpportunity& rhs) {
            return lhs.net_profit_pct > rhs.net_profit_pct;
        });
    return opportunities;
}

} // namespace arbitrage::arbitrage
