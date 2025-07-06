#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <fstream>    // for std::ifstream
#include <stdexcept>  // for std::runtime_error

namespace arbitrage::config {

struct Settings {
    std::unordered_map<std::string,double> fees;
    std::unordered_map<std::string,double> orderSize;
    double volatilityRate;
};

class ConfigLoader {
public:
    static Settings load(const std::string& path) {
        // Open the file
        std::ifstream in(path);
        if (!in.is_open()) {
            throw std::runtime_error("Failed to open config file: " + path);
        }

        // Parse JSON
        nlohmann::json j;
        in >> j;

        // Populate Settings
        Settings s;
        s.fees           = j.at("fees").get<decltype(s.fees)>();
        s.orderSize      = j.at("orderSize").get<decltype(s.orderSize)>();
        s.volatilityRate = j.at("volatilityRate").get<double>();
        return s;
    }
};

} // namespace arbitrage::config
