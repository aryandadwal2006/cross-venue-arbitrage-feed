cmake_minimum_required(VERSION 3.16)
project(arbitrage_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Third-party
find_package(Boost REQUIRED COMPONENTS lockfree system thread)
find_package(OpenSSL REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(spdlog REQUIRED)
find_package(fmt REQUIRED)
find_package(benchmark REQUIRED)

# Include headers
include_directories(${CMAKE_SOURCE_DIR}/include)

# 1) orderbook_engine
add_library(orderbook_engine
    orderbook/OrderBook.cpp
    orderbook/JsonParser.cpp
)
target_include_directories(orderbook_engine PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(orderbook_engine PUBLIC nlohmann_json::nlohmann_json)

# 2) utils_queue
add_library(utils_queue utils/LockFreeQueue.cpp)
target_include_directories(utils_queue PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(utils_queue PUBLIC Boost::lockfree)

# 3) utils_pool
add_library(utils_pool utils/ThreadPool.cpp)
target_include_directories(utils_pool PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(utils_pool
    PUBLIC utils_queue
    PUBLIC orderbook_engine
)

# 4) websocket_client
add_library(websocket_client websocket/WebSocketConnection.cpp)
target_include_directories(websocket_client PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(websocket_client
    PRIVATE Boost::system Boost::thread
    PRIVATE OpenSSL::SSL OpenSSL::Crypto crypt32
)

# 5) arbitrage_engine
add_library(arbitrage_engine arbitrage/ArbitrageDetector.cpp)
target_include_directories(arbitrage_engine PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(arbitrage_engine
    PUBLIC orderbook_engine
    PUBLIC utils_queue
    PUBLIC utils_pool
    PUBLIC spdlog::spdlog
)

# 6) arbitrage_main executable
add_executable(arbitrage_main main.cpp)
target_include_directories(arbitrage_main PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(arbitrage_main
    PRIVATE websocket_client
    PRIVATE utils_queue
    PRIVATE utils_pool
    PRIVATE orderbook_engine
    PRIVATE arbitrage_engine
    PRIVATE Boost::system
    PRIVATE nlohmann_json::nlohmann_json
    PRIVATE fmt::fmt
    PRIVATE spdlog::spdlog
)

# 7) benchmark_pipeline executable
add_executable(benchmark_pipeline benchmark/PipelineBenchmark.cpp)
target_include_directories(benchmark_pipeline PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(benchmark_pipeline
    PRIVATE orderbook_engine
    PRIVATE utils_queue
    PRIVATE utils_pool
    PRIVATE arbitrage_engine
    PRIVATE fmt::fmt
    PRIVATE benchmark::benchmark
)
