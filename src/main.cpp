#include "arbitrage/arbitrage/ArbitrageDetector.hpp"
#include "arbitrage/orderbook/MarketUpdate.hpp"
#include "arbitrage/orderbook/OrderBook.hpp"

#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <nlohmann/json.hpp>

namespace {

struct RunConfig {
    arbitrage::arbitrage::DetectorConfig detector;
};

RunConfig load_config(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open config file: " + path);
    }

    nlohmann::json document;
    input >> document;
    if (!document.is_object() || !document.contains("fees") ||
        !document.contains("orderSize")) {
        throw std::runtime_error("Config requires 'fees' and 'orderSize' objects");
    }

    RunConfig config;
    for (auto it = document.at("fees").begin(); it != document.at("fees").end(); ++it) {
        config.detector.taker_fees[it.key()] = it.value().get<double>();
    }
    for (auto it = document.at("orderSize").begin(); it != document.at("orderSize").end(); ++it) {
        config.detector.order_sizes[it.key()] = it.value().get<double>();
    }
    config.detector.min_profit_pct = document.value("minProfitPct", 0.1);

    if (config.detector.taker_fees.empty() || config.detector.order_sizes.empty()) {
        throw std::runtime_error("Config fee and order-size maps cannot be empty");
    }
    return config;
}

void print_help(const char* executable) {
    std::cout
        << "Cross-Venue Arbitrage Feed\n\n"
        << "Usage: " << executable << " [--replay PATH] [--config PATH]\n\n"
        << "Defaults: --replay data/sample_l2.jsonl "
        << "--config config/fees_and_sizes.json\n";
}

nlohmann::json to_json(const arbitrage::arbitrage::ArbitrageOpportunity& opportunity) {
    return {
        {"type", "arbitrage_opportunity"},
        {"symbol", opportunity.symbol},
        {"buy_exchange", opportunity.buy_exchange},
        {"sell_exchange", opportunity.sell_exchange},
        {"quantity", opportunity.quantity},
        {"buy_vwap", opportunity.buy_vwap},
        {"sell_vwap", opportunity.sell_vwap},
        {"buy_fee", opportunity.buy_fee},
        {"sell_fee", opportunity.sell_fee},
        {"estimated_net_profit", opportunity.estimated_net_profit},
        {"net_profit_pct", opportunity.net_profit_pct}
    };
}

} // namespace

int main(int argc, char** argv) {
    try {
        std::string replay_path = "data/sample_l2.jsonl";
        std::string config_path = "config/fees_and_sizes.json";

        for (int index = 1; index < argc; ++index) {
            const std::string argument = argv[index];
            if (argument == "--help" || argument == "-h") {
                print_help(argv[0]);
                return 0;
            }
            if (argument == "--replay" || argument == "--config") {
                if (index + 1 >= argc) {
                    throw std::runtime_error("Missing value after " + argument);
                }
                const std::string value = argv[++index];
                if (argument == "--replay") {
                    replay_path = value;
                } else {
                    config_path = value;
                }
            } else {
                throw std::runtime_error("Unknown argument: " + argument);
            }
        }

        const auto config = load_config(config_path);
        const arbitrage::arbitrage::ArbitrageDetector detector(config.detector);

        std::ifstream replay(replay_path);
        if (!replay) {
            throw std::runtime_error("Cannot open replay file: " + replay_path);
        }

        // Keep separate books per symbol, then per exchange.
        std::map<std::string, std::map<std::string, arbitrage::orderbook::OrderBook>> books_by_symbol;
        std::string line;
        std::size_t line_number = 0;
        std::size_t update_count = 0;
        std::size_t opportunity_count = 0;

        while (std::getline(replay, line)) {
            ++line_number;
            if (line.empty() || line[0] == '#') {
                continue;
            }

            try {
                const auto update = arbitrage::orderbook::parse_market_update(line);
                if (config.detector.order_sizes.find(update.symbol) ==
                    config.detector.order_sizes.end()) {
                    throw std::runtime_error("No configured order size for symbol: " + update.symbol);
                }

                auto& books = books_by_symbol[update.symbol];
                auto& book = books[update.exchange];
                book.apply(update);
                ++update_count;

                const auto opportunities = detector.detect(books, update.symbol);
                for (const auto& opportunity : opportunities) {
                    std::cout << to_json(opportunity).dump() << '\n';
                    ++opportunity_count;
                }
            } catch (const std::exception& error) {
                throw std::runtime_error(
                    replay_path + ":" + std::to_string(line_number) + ": " + error.what());
            }
        }

        if (update_count == 0) {
            throw std::runtime_error("Replay contained no market updates");
        }

        std::cerr << "Replay complete: " << update_count << " updates, "
                  << opportunity_count << " opportunities\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
