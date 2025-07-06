#include "arbitrage/arbitrage/ArbitrageDetector.hpp"
#include "arbitrage/orderbook/OrderBook.hpp"
#include <spdlog/spdlog.h>

namespace arbitrage::arbitrage {

OpportunityCallback ArbitrageDetector::callback_ = nullptr;

ArbitrageDetector::ArbitrageDetector(double profitThreshold)
  : profitThreshold_(profitThreshold) {}

void ArbitrageDetector::setCallback(OpportunityCallback cb) {
    callback_ = std::move(cb);
}

void ArbitrageDetector::setRiskParams(
    const std::unordered_map<std::string,double>& fees,
    const std::unordered_map<std::string,double>& sizes,
    double volRate)
{
    std::lock_guard lock(mtx_);
    fees_ = fees;
    orderSize_ = sizes;
    volatilityRate_ = volRate;
}

double ArbitrageDetector::getFee(const std::string& exchange) const {
    auto it = fees_.find(exchange);
    return (it != fees_.end()) ? it->second : 0.0;
}

void ArbitrageDetector::updateBook(const std::string& exchange, double bid, double ask) {
    std::lock_guard lock(mtx_);
    exchanges_[exchange] = {bid, ask};
}

void ArbitrageDetector::registerOrderBook(const std::string& exchange,
                                          orderbook::OrderBook* book) {
    std::lock_guard lock(mtx_);
    books_[exchange] = book;
}

std::vector<ArbitrageOpportunity> ArbitrageDetector::detect() {
    std::vector<ArbitrageOpportunity> results;
    std::lock_guard lock(mtx_);

    for (auto const& [buyEx, buySt] : exchanges_) {
        for (auto const& [sellEx, sellSt] : exchanges_) {
            if (buyEx == sellEx) continue;
            if (buySt.ask <= 0.0 || sellSt.bid <= 0.0) continue;

            double bFee = getFee(buyEx), sFee = getFee(sellEx);
            double netBuy  = buySt.ask * (1.0 + bFee);
            double netSell = sellSt.bid * (1.0 - sFee);
            double netProfit = (netSell - netBuy) / netBuy * 100.0;
            if (netProfit <= profitThreshold_) continue;

            double reqSize = orderSize_.count("BTC-USDT") ? orderSize_["BTC-USDT"] : 0.0;
            auto* bkb = books_.at(buyEx);
            auto* skb = books_.at(sellEx);
            double buyDepth  = bkb->getCumulativeVolume("asks", buySt.ask * (1+bFee));
            double sellDepth = skb->getCumulativeVolume("bids", sellSt.bid * (1-sFee));
            if (buyDepth < reqSize || sellDepth < reqSize) continue;

            ArbitrageOpportunity opp{buyEx, sellEx, "BTC-USDT",
                                     buySt.ask, sellSt.bid, netProfit};
            results.push_back(opp);
            if (callback_) callback_(opp);
        }
    }
    return results;
}

} // namespace arbitrage::arbitrage
