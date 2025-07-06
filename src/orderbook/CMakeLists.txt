# src/orderbook/CMakeLists.txt

cmake_minimum_required(VERSION 3.16)

# 1) JSON parser
add_library(orderbook_engine
    JsonParser.cpp          # ← add this
    OrderBook.cpp
    OrderBookUpdate.hpp      # headers can also be listed
    JsonParser.hpp
)

target_include_directories(orderbook_engine
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(orderbook_engine
    PUBLIC
        nlohmann_json::nlohmann_json
)
