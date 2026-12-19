#pragma once

#include "arbitrage/orderbook/MarketUpdate.hpp"

#include <cstddef>
#include <functional>
#include <map>
#include <optional>

namespace arbitrage::orderbook {

enum class BookSide {
    bids,
    asks
};

class OrderBook {
public:
    // A delta cannot be applied until a snapshot has initialized the book.
    void apply(const MarketUpdate& update);

    // Returns executable average price for quantity, or nullopt if depth is insufficient.
    std::optional<double> vwap(BookSide side, double quantity) const;

    bool initialized() const noexcept { return initialized_; }
    std::size_t level_count(BookSide side) const noexcept;

private:
    std::map<double, double, std::greater<double>> bids_;
    std::map<double, double, std::less<double>> asks_;
    bool initialized_{false};
};

} // namespace arbitrage::orderbook
