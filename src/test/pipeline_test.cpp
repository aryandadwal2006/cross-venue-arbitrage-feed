#include <iostream>
#include <thread>
#include "arbitrage/utils/LockFreeQueue.hpp"
#include "arbitrage/utils/ThreadPool.hpp"
#include "arbitrage/arbitrage/ArbitrageDetector.hpp"


int main() {
    using namespace arbitrage::utils;

    LockFreeQueue queue(128);
    ThreadPool pool(2, queue);
    pool.start();

    // Producers allocate strings and push raw pointers
    auto producer = [&]() {
     for (int i = 0; i < 100; ++i) {
        // Create valid JSON for a fake orderbook update
        std::string json = "{"
            "\"exchange\":\"TEST\","
            "\"symbol\":\"TST\","
            "\"timestamp\":\"" + std::to_string(1000000000 + i) + "\","
            "\"bids\":[[\"100.0\",\"1.0\"]],"
            "\"asks\":[[\"101.0\",\"1.5\"]]"
        "}";
        auto s = new std::string(std::move(json));
        while (!queue.push(s)) {
            std::this_thread::yield();
        }
     }
    };


    std::thread p1(producer), p2(producer);
    p1.join(); p2.join();

    // Give consumers time to process
    std::this_thread::sleep_for(std::chrono::seconds(1));
    pool.stop();

    std::cout << "Pipeline test complete\n";
    return 0;
}
