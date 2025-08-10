#pragma once
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

struct DBConfig {
    std::string host;
    int port;
    std::string dbname;
    std::string user;
    std::string password;
    
    std::string connection_string() const {
        return "host=" + (host.empty() ? "127.0.0.1" : host) + " " +
               "port=" + std::to_string(port <= 0 ? 5432 : port) + " " +
               "dbname=" + (dbname.empty() ? "postgres" : dbname) + " " +
               "user=" + (user.empty() ? "postgres" : user) + " " +
               "password=" + password + " " +
               "sslmode=disable";
    }
};

struct LogConfig {
    std::string path;
    std::string level;
    size_t max_size;
    int max_files;
};

class Config {
public:
    int period_ms;
    std::vector<std::string> services;
    std::vector<std::string> params;
    DBConfig db_config;
    LogConfig log_config;

    static Config load(const std::string& filepath);
    bool validate() const;
};