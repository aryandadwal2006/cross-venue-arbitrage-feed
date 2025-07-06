#pragma once
#include <string>

namespace arbitrage::arbitrage {

struct ArbitrageOpportunity {
    std::string buyExchange;
    std::string sellExchange;
    std::string symbol;
    double buyPrice;
    double sellPrice;
    double profitPercent;
};

} // namespace arbitrage::arbitrage
