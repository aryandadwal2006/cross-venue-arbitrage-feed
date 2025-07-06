#include <iostream>
#include <thread>
#include "arbitrage/websocket/WebSocketFactory.hpp"

int main() {
    auto okx   = arbitrage::websocket::makeOKXClient();
    auto bybit = arbitrage::websocket::makeBybitClient();
    auto derib = arbitrage::websocket::makeDeribitClient();

    okx->setMessageHandler([](auto m){
        std::cout << "[OKX] " << m.raw.substr(0, 80) << "...\n";
    });
    bybit->setMessageHandler([](auto m){
        std::cout << "[Bybit] " << m.raw.substr(0, 80) << "...\n";
    });
    derib->setMessageHandler([](auto m){
        std::cout << "[Deribit] " << m.raw.substr(0, 80) << "...\n";
    });

    okx->connect();
    bybit->connect();
    derib->connect();

    std::this_thread::sleep_for(std::chrono::seconds(5));
    std::cout << "Test complete.\n";
    return 0;
}
