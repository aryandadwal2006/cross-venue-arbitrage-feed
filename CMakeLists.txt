cmake_minimum_required(VERSION 3.16)
project(CrossVenueArbitrageFeed VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(nlohmann_json 3.2.0 REQUIRED)

add_library(arbitrage_core
    src/orderbook/MarketUpdate.cpp
    src/orderbook/OrderBook.cpp
    src/arbitrage/ArbitrageDetector.cpp
)
target_include_directories(arbitrage_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(arbitrage_core PUBLIC nlohmann_json::nlohmann_json)

add_executable(arbitrage_engine src/main.cpp)
target_link_libraries(arbitrage_engine PRIVATE arbitrage_core)

if(MSVC)
    target_compile_options(arbitrage_core PRIVATE /W4)
    target_compile_options(arbitrage_engine PRIVATE /W4)
else()
    target_compile_options(arbitrage_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(arbitrage_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(engine_tests tests/test_engine.cpp)
    target_link_libraries(engine_tests PRIVATE arbitrage_core)
    if(MSVC)
        target_compile_options(engine_tests PRIVATE /W4)
    else()
        target_compile_options(engine_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME engine_unit_tests COMMAND engine_tests)
    add_test(
        NAME sample_replay
        COMMAND arbitrage_engine
            --replay ${CMAKE_CURRENT_SOURCE_DIR}/data/sample_l2.jsonl
            --config ${CMAKE_CURRENT_SOURCE_DIR}/config/fees_and_sizes.json
    )
endif()
