#include "Config.h"
#include <fstream>
#include <stdexcept>
#include <iostream>

using json = nlohmann::json;

bool Config::validate() const {
    if (period_ms <= 0) {
        std::cerr << "[ERROR] Period must be greater than 0\n";
        return false;
    }
    if (services.empty()) {
        std::cerr << "[ERROR] No services defined\n";
        return false;
    }
    if (params.empty()) {
        std::cerr << "[ERROR] No metrics to collect\n";
        return false;
    }
    return true;
}

Config Config::load(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open config file: " + filepath);
    }

    json j;
    file >> j;

    Config config;
    config.period_ms = j.value("period", 1000);
    config.services = j["services"].get<std::vector<std::string>>();
    config.params = j["param"].get<std::vector<std::string>>();

    auto& cs = j["connection_string"];
    config.db_config = {
        cs.value("host", "127.0.0.1"),
        cs.value("port", 5432),
        cs.value("dbname", "root"),
        cs.value("user", "root"),
        cs.value("password", "NewSecurePass123")
    };

    auto& log = j["log"];
    config.log_config = {
        log.value("path", "/tmp/metrics_service.log"),
        log.value("level", "info"),
        log.value("max_size", static_cast<size_t>(1048576)),
        log.value("max_files", 5)
    };

    if (!config.validate()) {
        throw std::runtime_error("Invalid configuration");
    }

    std::cout << "[CONFIG] Loaded successfully\n";
    std::cout << "DB Connection: " << config.db_config.connection_string() << "\n";
    
    return config;
}