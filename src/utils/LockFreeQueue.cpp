#include "arbitrage/utils/LockFreeQueue.hpp"

namespace arbitrage::utils {

LockFreeQueue::LockFreeQueue(size_t capacity)
  : queue_(capacity)
{}

bool LockFreeQueue::push(RawMsgPtr msg) {
    return queue_.push(msg);
}

bool LockFreeQueue::pop(RawMsgPtr &msg) {
    return queue_.pop(msg);
}

}  // namespace arbitrage::utils
