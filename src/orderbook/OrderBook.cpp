#include "arbitrage/orderbook/OrderBook.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace arbitrage::orderbook {

void OrderBook::apply(const MarketUpdate& update) {
    for (const auto& level : update.bids) {
        if (!std::isfinite(level.price) || !std::isfinite(level.quantity) ||
            level.price <= 0.0 || level.quantity < 0.0) {
            throw std::invalid_argument("Invalid bid level");
        }
    }
    for (const auto& level : update.asks) {
        if (!std::isfinite(level.price) || !std::isfinite(level.quantity) ||
            level.price <= 0.0 || level.quantity < 0.0) {
            throw std::invalid_argument("Invalid ask level");
        }
    }

    if (update.type == UpdateType::delta && !initialized_) {
        throw std::logic_error("Cannot apply a delta before the first snapshot");
    }

    if (update.type == UpdateType::snapshot) {
        bids_.clear();
        asks_.clear();
        initialized_ = true;
    }

    for (const auto& level : update.bids) {
        if (level.quantity == 0.0) {
            bids_.erase(level.price);
        } else {
            bids_[level.price] = level.quantity;
        }
    }
    for (const auto& level : update.asks) {
        if (level.quantity == 0.0) {
            asks_.erase(level.price);
        } else {
            asks_[level.price] = level.quantity;
        }
    }
}

std::optional<double> OrderBook::vwap(BookSide side, double quantity) const {
    if (!initialized_ || !std::isfinite(quantity) || quantity <= 0.0) {
        return std::nullopt;
    }

    const double epsilon = std::max(1.0, quantity) * 1e-10;
    double remaining = quantity;
    double notional = 0.0;

    const auto accumulate = [&](const auto& levels) {
        for (const auto& [price, available] : levels) {
            if (remaining <= epsilon) {
                break;
            }
            const double executed = std::min(remaining, available);
            notional += executed * price;
            remaining -= executed;
        }
    };

    if (side == BookSide::asks) {
        accumulate(asks_);
    } else {
        accumulate(bids_);
    }

    if (remaining > epsilon) {
        return std::nullopt;
    }
    return notional / quantity;
}

std::size_t OrderBook::level_count(BookSide side) const noexcept {
    return side == BookSide::bids ? bids_.size() : asks_.size();
}

} // namespace arbitrage::orderbook
