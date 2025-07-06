#include "arbitrage/orderbook/OrderBook.hpp"

namespace arbitrage::orderbook {

void OrderBook::applyUpdate(const OrderBookUpdate& upd) {
    std::unique_lock lock(mtx_);
    bids_.clear();
    asks_.clear();
    for (auto const& [p,s] : upd.bids) bids_[p] = s;
    for (auto const& [p,s] : upd.asks) asks_[p] = s;
}

std::pair<double,double> OrderBook::getBestBidAsk() const {
    std::shared_lock lock(mtx_);
    double bid = bids_.empty() ? 0.0 : bids_.begin()->first;
    double ask = asks_.empty() ? 0.0 : asks_.begin()->first;
    return {bid, ask};
}

double OrderBook::getCumulativeVolume(const std::string& side, double priceLimit) const {
    std::shared_lock lock(mtx_);
    double total = 0.0;
    if (side == "bids") {
        for (auto const& [p,s] : bids_) {
            if (p < priceLimit) break;
            total += s;
        }
    } else {
        for (auto const& [p,s] : asks_) {
            if (p > priceLimit) break;
            total += s;
        }
    }
    return total;
}

} // namespace arbitrage::orderbook
