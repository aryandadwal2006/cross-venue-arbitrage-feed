#pragma once

#include "arbitrage/orderbook/OrderBook.hpp"

#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace arbitrage::arbitrage {

struct DetectorConfig {
    std::unordered_map<std::string, double> taker_fees;
    std::unordered_map<std::string, double> order_sizes;
    double min_profit_pct{0.1};
};

struct ArbitrageOpportunity {
    std::string symbol;
    std::string buy_exchange;
    std::string sell_exchange;
    double quantity{0.0};
    double buy_vwap{0.0};
    double sell_vwap{0.0};
    double buy_fee{0.0};
    double sell_fee{0.0};
    double estimated_net_profit{0.0};
    double net_profit_pct{0.0};
};

class ArbitrageDetector {
public:
    explicit ArbitrageDetector(DetectorConfig config);

    std::vector<ArbitrageOpportunity> detect(
        const std::map<std::string, orderbook::OrderBook>& books,
        const std::string& symbol) const;

private:
    DetectorConfig config_;
    double fee_for(const std::string& exchange) const;
};

} // namespace arbitrage::arbitrage
