#pragma once
#include "LockFreeQueue.hpp"
#include <vector>
#include <thread>
#include <atomic>

namespace arbitrage::utils {

class ThreadPool {
public:
    // Constructor: takes number of threads and reference to message queue
    ThreadPool(size_t nThreads, LockFreeQueue &queue);
    
    // Destructor: stops all threads
    ~ThreadPool();
    
    // Start all worker threads
    void start();
    
    // Stop all worker threads
    void stop();

private:
    // Worker thread main loop
    void workerLoop();
    
    LockFreeQueue &queue_;
    std::vector<std::thread> workers_;
    std::atomic<bool> running_{false};
};

} // namespace arbitrage::utils
