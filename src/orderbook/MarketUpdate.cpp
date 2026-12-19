#include "arbitrage/orderbook/MarketUpdate.hpp"

#include <cmath>
#include <stdexcept>
#include <string>
#include <nlohmann/json.hpp>

namespace arbitrage::orderbook {
namespace {

double read_number(const nlohmann::json& value, const char* field_name) {
    double result = 0.0;
    if (value.is_number()) {
        result = value.get<double>();
    } else if (value.is_string()) {
        const std::string text = value.get<std::string>();
        std::size_t consumed = 0;
        try {
            result = std::stod(text, &consumed);
        } catch (const std::exception&) {
            throw std::runtime_error(std::string("Invalid numeric value for ") + field_name);
        }
        if (consumed != text.size()) {
            throw std::runtime_error(std::string("Invalid numeric value for ") + field_name);
        }
    } else {
        throw std::runtime_error(std::string("Expected a number or numeric string for ") + field_name);
    }

    if (!std::isfinite(result)) {
        throw std::runtime_error(std::string("Non-finite numeric value for ") + field_name);
    }
    return result;
}

std::uint64_t read_timestamp(const nlohmann::json& value) {
    if (value.is_number_unsigned()) {
        return value.get<std::uint64_t>();
    }
    if (value.is_number_integer()) {
        const auto timestamp = value.get<std::int64_t>();
        if (timestamp < 0) {
            throw std::runtime_error("timestamp_ms cannot be negative");
        }
        return static_cast<std::uint64_t>(timestamp);
    }
    if (value.is_string()) {
        const std::string text = value.get<std::string>();
        if (text.empty() || text.front() == '-') {
            throw std::runtime_error("timestamp_ms cannot be negative or empty");
        }
        std::size_t consumed = 0;
        try {
            const auto timestamp = std::stoull(text, &consumed);
            if (consumed != text.size()) {
                throw std::runtime_error("Invalid timestamp_ms");
            }
            return timestamp;
        } catch (const std::exception&) {
            throw std::runtime_error("Invalid timestamp_ms");
        }
    }
    throw std::runtime_error("timestamp_ms must be an integer or integer string");
}

std::vector<PriceLevel> read_levels(const nlohmann::json& value, const char* side) {
    if (!value.is_array()) {
        throw std::runtime_error(std::string(side) + " must be an array");
    }

    std::vector<PriceLevel> levels;
    levels.reserve(value.size());
    for (const auto& entry : value) {
        if (!entry.is_array() || entry.size() != 2) {
            throw std::runtime_error(std::string("Each ") + side + " level must be [price, quantity]");
        }

        PriceLevel level{
            read_number(entry[0], "price"),
            read_number(entry[1], "quantity")
        };
        if (level.price <= 0.0 || level.quantity < 0.0) {
            throw std::runtime_error("Prices must be positive and quantities cannot be negative");
        }
        levels.push_back(level);
    }
    return levels;
}

} // namespace

MarketUpdate parse_market_update(const std::string& line) {
    nlohmann::json document;
    try {
        document = nlohmann::json::parse(line);
    } catch (const std::exception& error) {
        throw std::runtime_error(std::string("Invalid JSON: ") + error.what());
    }

    if (!document.is_object()) {
        throw std::runtime_error("A market update must be a JSON object");
    }

    MarketUpdate update;
    try {
        update.exchange = document.at("exchange").get<std::string>();
        update.symbol = document.at("symbol").get<std::string>();
    } catch (const std::exception&) {
        throw std::runtime_error("Each update requires string fields 'exchange' and 'symbol'");
    }

    if (update.exchange.empty() || update.symbol.empty()) {
        throw std::runtime_error("'exchange' and 'symbol' cannot be empty");
    }

    if (document.contains("timestamp_ms")) {
        update.timestamp_ms = read_timestamp(document.at("timestamp_ms"));
    }

    const std::string type = document.value("type", std::string("snapshot"));
    if (type == "snapshot") {
        update.type = UpdateType::snapshot;
    } else if (type == "delta") {
        update.type = UpdateType::delta;
    } else {
        throw std::runtime_error("'type' must be 'snapshot' or 'delta'");
    }

    update.bids = read_levels(document.value("bids", nlohmann::json::array()), "bids");
    update.asks = read_levels(document.value("asks", nlohmann::json::array()), "asks");
    return update;
}

} // namespace arbitrage::orderbook
