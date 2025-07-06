#pragma once
#include "IWebSocketConnection.hpp"
#include "arbitrage/utils/LockFreeQueue.hpp"
#include <memory>

namespace arbitrage::websocket {

// Factory functions with queue support (for real-time pipeline)
std::shared_ptr<IWebSocketConnection> makeOKXClient(arbitrage::utils::LockFreeQueue* queue);
std::shared_ptr<IWebSocketConnection> makeBybitClient(arbitrage::utils::LockFreeQueue* queue);
std::shared_ptr<IWebSocketConnection> makeDeribitClient(arbitrage::utils::LockFreeQueue* queue);

// Backward compatibility functions (without queue)
std::shared_ptr<IWebSocketConnection> makeOKXClient();
std::shared_ptr<IWebSocketConnection> makeBybitClient();
std::shared_ptr<IWebSocketConnection> makeDeribitClient();

} // namespace arbitrage::websocket
