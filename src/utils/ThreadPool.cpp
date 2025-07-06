#include "arbitrage/utils/ThreadPool.hpp"
#include "arbitrage/orderbook/JsonParser.hpp"
#include "arbitrage/orderbook/OrderBook.hpp"
#include "arbitrage/orderbook/OrderBookUpdate.hpp"
#include "arbitrage/arbitrage/ArbitrageDetector.hpp"
#include <iostream>
#include <thread>
#include <mutex>
#include <vector>

namespace arbitrage::utils {

ThreadPool::ThreadPool(size_t nThreads, LockFreeQueue &queue)
  : queue_(queue)
{
  workers_.reserve(nThreads);
}

ThreadPool::~ThreadPool() {
  stop();
}

void ThreadPool::start() {
  running_ = true;
  for (size_t i = 0; i < workers_.capacity(); ++i) {
    workers_.emplace_back(&ThreadPool::workerLoop, this);
  }
}

void ThreadPool::stop() {
  running_ = false;
  for (auto &t : workers_) {
    if (t.joinable()) t.join();
  }
}

void ThreadPool::workerLoop() {
  ::arbitrage::orderbook::OrderBook book;
  ::arbitrage::arbitrage::ArbitrageDetector detector(0.1);

  while (running_) {
    RawMsgPtr rawPtr = nullptr;
    if (queue_.pop(rawPtr)) {
      ::arbitrage::orderbook::OrderBookUpdate upd;
      if (::arbitrage::orderbook::parseRawMessage(*rawPtr, upd)) {
        book.applyUpdate(upd);
        auto [bid, ask] = book.getBestBidAsk();
        detector.updateBook(upd.exchange, bid, ask);

        auto opps = detector.detect();
        for (const auto &o : opps) {
          std::cout << "[ARB] Buy@" << o.buyExchange << " "
                    << o.buyPrice << " Sell@" << o.sellExchange
                    << " " << o.sellPrice << " Prof%=" << o.profitPercent
                    << "\n";
        }
      }
      delete rawPtr;
      rawPtr = nullptr; 
    } else {
      std::this_thread::yield();
    }
  }
}

} // namespace arbitrage::utils
