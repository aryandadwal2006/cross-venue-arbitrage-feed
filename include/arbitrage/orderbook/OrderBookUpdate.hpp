#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace arbitrage::orderbook {

// Represents one L2 snapshot/update
struct OrderBookUpdate {
    std::string exchange;
    std::string symbol;
    uint64_t timestamp; // epoch ms
    std::vector<std::pair<double,double>> bids; // price, size
    std::vector<std::pair<double,double>> asks; // price, size
};

} // namespace arbitrage::orderbook
