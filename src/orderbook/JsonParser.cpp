#include "arbitrage/orderbook/JsonParser.hpp"
#include "arbitrage/orderbook/OrderBookUpdate.hpp"
#include <iostream>

namespace arbitrage {
namespace orderbook {

static double to_number(const nlohmann::json& v) {
    if (v.is_string()) return std::stod(v.get<std::string>());
    return v.get<double>();
}

bool parseRawMessage(const std::string& rawJson, OrderBookUpdate& update) {
    try {
        auto j = nlohmann::json::parse(rawJson);

        update.exchange  = j.value("exchange", std::string{});
        update.symbol    = j.value("symbol", std::string{});
        update.timestamp = j.value("timestamp", uint64_t{0});

        update.bids.clear();
        if (j.contains("bids") && j["bids"].is_array()) {
            for (auto& entry : j["bids"]) {
                if (entry.is_array() && entry.size() >= 2) {
                    update.bids.emplace_back(
                        to_number(entry[0]),
                        to_number(entry[1])
                    );
                }
            }
        }

        update.asks.clear();
        if (j.contains("asks") && j["asks"].is_array()) {
            for (auto& entry : j["asks"]) {
                if (entry.is_array() && entry.size() >= 2) {
                    update.asks.emplace_back(
                        to_number(entry[0]),
                        to_number(entry[1])
                    );
                }
            }
        }

        return true;
    }
    catch (const std::exception& ex) {
        std::cerr << "JsonParser error: " << ex.what() << std::endl;
        return false;
    }
}

}  // namespace orderbook
}  // namespace arbitrage
