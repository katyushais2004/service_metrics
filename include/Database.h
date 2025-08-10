#pragma once
#include "Config.h"
#include <pqxx/pqxx>
#include <unordered_map>
#include <optional>
class Database {
public:
    explicit Database(const Config& config);
    bool is_connected() const;
    void save_metrics(const std::string& service, 
                     const std::unordered_map<std::string, std::optional<std::string>>& metrics);
private:
    pqxx::connection connection_;
};