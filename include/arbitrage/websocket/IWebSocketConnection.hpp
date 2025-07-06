#pragma once
#include <string>
#include <functional>

namespace arbitrage::websocket {

struct MarketMessage {
    std::string raw;
    std::string exchange;
    std::string symbol;
};

class IWebSocketConnection {
public:
    using MessageHandler = std::function<void(const MarketMessage&)>;
    virtual ~IWebSocketConnection() = default;

    // Open the connection (in its own thread)
    virtual void connect() = 0;

    // Subscribe to updates for a specific symbol
    virtual void subscribe(const std::string& symbol) = 0;

    // Set callback for incoming market messages
    virtual void setMessageHandler(MessageHandler handler) = 0;
};

}  // namespace arbitrage::websocket
