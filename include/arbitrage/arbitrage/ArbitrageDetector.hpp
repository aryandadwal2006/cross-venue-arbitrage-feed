// include/arbitrage/arbitrage/ArbitrageDetector.hpp
#pragma once

#include "ArbitrageOpportunity.hpp"
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <mutex>
#include <functional>

namespace arbitrage::orderbook {
    class OrderBook;  // forward declaration
}

namespace arbitrage::arbitrage {

struct ArbitrageOpportunity;
using OpportunityCallback = std::function<void(const ArbitrageOpportunity&)>;

class ArbitrageDetector {
public:
    explicit ArbitrageDetector(double profitThreshold);

    // Update best bid/ask for an exchange
    void updateBook(const std::string& exchange, double bid, double ask);

    // Set fee, size, and volatility parameters
    void setRiskParams(const std::unordered_map<std::string,double>& fees,
                       const std::unordered_map<std::string,double>& sizes,
                       double volatilityRate);

    // Register an OrderBook pointer for depth checks
    void registerOrderBook(const std::string& exchange,
                           orderbook::OrderBook* book);

    // Run detection and return vector of opportunities
    std::vector<ArbitrageOpportunity> detect();

    // Set callback invoked on each detected opportunity
    static void setCallback(OpportunityCallback cb);

private:
    double profitThreshold_;
    mutable std::mutex mtx_;
    struct BookState { double bid = 0.0, ask = 0.0; };
    std::map<std::string, BookState> exchanges_;

    // Pointers to each exchange’s OrderBook for depth checks
    std::unordered_map<std::string, orderbook::OrderBook*> books_;

    // Risk parameters
    std::unordered_map<std::string, double> fees_;
    std::unordered_map<std::string, double> orderSize_;
    double volatilityRate_{0.0};

    static OpportunityCallback callback_;

    // Helper to get fee for an exchange
    double getFee(const std::string& exchange) const;
};

} // namespace arbitrage::arbitrage
