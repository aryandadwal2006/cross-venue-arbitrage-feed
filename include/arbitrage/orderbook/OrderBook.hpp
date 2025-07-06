#pragma once

#include "OrderBookUpdate.hpp"
#include <map>
#include <string>
#include <shared_mutex>
#include <utility>

namespace arbitrage::orderbook {

class OrderBook {
public:
    // Apply an L2 snapshot/update
    void applyUpdate(const OrderBookUpdate& upd);

    // Get best bid and ask {bid, ask}
    std::pair<double,double> getBestBidAsk() const;

    // Returns cumulative volume on the given side ("bids" or "asks") up to priceLimit
    double getCumulativeVolume(const std::string& side, double priceLimit) const;

private:
    mutable std::shared_mutex mtx_;
    std::map<double,double, std::greater<>> bids_; // descending
    std::map<double,double, std::less<>>    asks_; // ascending
};

} // namespace arbitrage::orderbook
