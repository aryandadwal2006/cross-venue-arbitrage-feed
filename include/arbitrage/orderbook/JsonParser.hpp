#pragma once

#include "arbitrage/orderbook/OrderBookUpdate.hpp"
#include <string>
#include <nlohmann/json.hpp>

namespace arbitrage {
namespace orderbook {

/**
 * Parse a raw JSON message into an OrderBookUpdate struct.
 * @param rawJson The raw JSON string received from the exchange.
 * @param update  The OrderBookUpdate object to populate.
 * @return true if parsing succeeded, false otherwise.
 */
bool parseRawMessage(const std::string& rawJson, OrderBookUpdate& update);

}  // namespace orderbook
}  // namespace arbitrage
