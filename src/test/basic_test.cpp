#include <iostream>
#include <boost/version.hpp>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

int main() {
    std::cout << "=== ArbitrageEngine Build Test ===" << std::endl;
    std::cout << "Boost version: "
              << BOOST_VERSION / 100000 << "."
              << (BOOST_VERSION / 100) % 1000 << "."
              << BOOST_VERSION % 100 << std::endl;

    nlohmann::json j = {{"test", "value"}, {"number", 42}};
    std::cout << "JSON test output: " << j.dump() << std::endl;

    spdlog::info("spdlog logging works!");

    std::cout << "All dependencies loaded successfully!" << std::endl;
    return 0;
}
