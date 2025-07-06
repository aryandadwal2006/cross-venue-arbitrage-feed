# Cross-Venue Arbitrage Feed

## Overview
This C++17 application connects to real-time L2 order-book streams from OKX, Bybit, and Deribit, maintains synchronized in-memory order books, and detects fee-adjusted arbitrage opportunities within 10 ms. It provides:
- A REST API for health checks, configuration viewing, and test signals.
- A WebSocket feed broadcasting execution-ready arbitrage signals.
- Built-in benchmarks for latency and throughput.

## Prerequisites
- C++17 compatible compiler (MSVC, GCC, or Clang)
- CMake version 3.16 or higher
- `vcpkg` for dependency management

### Install dependencies using vcpkg:
```bash
vcpkg install boost-lockfree boost-system boost-thread nlohmann-json spdlog fmt benchmark openssl
```

## Build & Run

### Step 1: Configure and Build (Debug mode)
```bash
./configure.bat Debug
cmake --build ./build --config Debug --target arbitrage_main
```

### Step 2: Run the Engine
```bash
./build/src/Debug/arbitrage_main.exe
```

The engine will start with:
- REST API on port `8080`
- WebSocket feed on port `8090`

## Configuration File

Create a file at `config/fees_and_sizes.json` with the following content:
```json
{
  "fees": {
    "OKX": 0.002,
    "BYBIT": 0.0015,
    "DERIBIT": 0.0008
  },
  "orderSize": {
    "BTC-USDT": 0.1,
    "ETH-USDT": 1.0
  },
  "volatilityRate": 0.05
}
```

## REST API Endpoints
- `GET /health` – Returns `200 OK` with `OK` in the response body
- `GET /config` – Returns the current config JSON
- `GET /test-signal` – Triggers and broadcasts a synthetic 10% profit opportunity

## WebSocket Feed

Connect to the WebSocket at:
```
ws://localhost:8090
```

Use `wscat` or any compatible WebSocket client:
```bash
wscat -c ws://localhost:8090
```

Example test message:
```json
{
  "buyExchange": "TEST_BUY",
  "sellExchange": "TEST_SELL",
  "symbol": "BTC-USDT",
  "buyPrice": 100.0,
  "sellPrice": 110.0,
  "profitPercent": 10.0
}
```

## Benchmarks

Build and run benchmark pipeline:
```bash
cmake --build ./build --config Debug --target benchmark_pipeline
./build/src/Debug/benchmark_pipeline.exe --benchmark_repetitions=5
```

Expected: Latency < 10ms and throughput > 1000 messages per second

## Tips for Use
- Lower the profit threshold in `main.cpp` for higher sensitivity (e.g., 0.0001)
- Monitor logs in `arbitrage.log`
- Add more trading pairs in `main.cpp` to expand scope

## Project Structure
```
arbitrage_engine/
├── include/
├── src/
│   ├── orderbook/
│   ├── utils/
│   ├── websocket/
│   ├── arbitrage/
│   ├── benchmark/
│   └── main.cpp
├── config/fees_and_sizes.json
├── CMakeLists.txt
└── README.md
```

## License

This project is licensed under the MIT License.

