#pragma once
#include <boost/lockfree/queue.hpp>
#include <string>

namespace arbitrage::utils {

// Now queue raw pointers to std::string
using RawMsgPtr = std::string*;

class LockFreeQueue {
public:
    // capacity must be power of 2
    explicit LockFreeQueue(size_t capacity = 1024);
    bool push(RawMsgPtr msg);
    bool pop(RawMsgPtr &msg);

private:
    boost::lockfree::queue<RawMsgPtr> queue_;
};

}  // namespace arbitrage::utils
