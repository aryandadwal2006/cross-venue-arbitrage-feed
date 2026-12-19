#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace arbitrage::orderbook {

struct PriceLevel {
    double price{0.0};
    double quantity{0.0};
};

enum class UpdateType {
    snapshot,
    delta
};

struct MarketUpdate {
    std::uint64_t timestamp_ms{0};
    std::string exchange;
    std::string symbol;
    UpdateType type{UpdateType::snapshot};
    std::vector<PriceLevel> bids;
    std::vector<PriceLevel> asks;
};

// Parse one normalized JSONL record. Throws std::runtime_error on invalid input.
MarketUpdate parse_market_update(const std::string& line);

} // namespace arbitrage::orderbook
