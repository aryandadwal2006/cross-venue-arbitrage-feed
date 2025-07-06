// src/benchmark/PipelineBenchmark.cpp

#include <benchmark/benchmark.h>
#include <chrono>
#include <string>
#include <thread>
#include "arbitrage/utils/LockFreeQueue.hpp"
#include <nlohmann/json.hpp>

// Single-threaded parse & measure latency using inline pop
static const int kIterations = 1000;
static const char* SAMPLE_JSON = R"({
  "timestamp_ns":1000000,
  "exchange":"TEST",
  "symbol":"BTC-USDT",
  "bids":[["50000","1.0"]],
  "asks":[["50001","1.5"]]
})";

// Benchmark fixture
struct PipelineFixture : public benchmark::Fixture {
    arbitrage::utils::LockFreeQueue queue{1024};
};

BENCHMARK_DEFINE_F(PipelineFixture, DetectionLatency)(benchmark::State& st) {
    for (auto _ : st) {
        // Prepare data
        // Embed real timestamp
        auto ts = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()
        ).count();
        std::string raw = std::string(R"({"timestamp_ns":)") +
                          std::to_string(ts) +
                          R"(,"exchange":"TEST","symbol":"BTC-USDT","bids":[["50000","1.0"]],"asks":[["50001","1.5"]]})";

        // Spawn consumer thread
        double latency_ms = 0;
        std::thread consumer([&](){
            std::string* msgPtr;
            while (!queue.pop(msgPtr)) std::this_thread::yield();
            // parse
            auto j = nlohmann::json::parse(*msgPtr);
            auto send_ts = j["timestamp_ns"].get<int64_t>();
            auto now = std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::high_resolution_clock::now().time_since_epoch()
            ).count();
            latency_ms = (now - send_ts) / 1e6;
            delete msgPtr;
        });

        // Push message
        queue.push(new std::string(std::move(raw)));
        consumer.join();

        st.SetIterationTime(latency_ms / 1000.0); // seconds
    }
}
BENCHMARK_REGISTER_F(PipelineFixture, DetectionLatency)
    ->UseManualTime()
    ->Iterations(kIterations);

BENCHMARK_DEFINE_F(PipelineFixture, Throughput)(benchmark::State& st) {
    std::string raw(SAMPLE_JSON);
    for (auto _ : st) {
        // Push and pop immediately in same thread
        auto msg = new std::string(raw);
        queue.push(msg);
        std::string* out;
        while (!queue.pop(out)) std::this_thread::yield();
        delete out;
    }
}
BENCHMARK_REGISTER_F(PipelineFixture, Throughput)
    ->Iterations(kIterations);

BENCHMARK_MAIN();
