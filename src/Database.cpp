#include "Database.h"
#include <iostream>
#include<pqxx/pqxx>
Database::Database(const Config& config) {
    std::string conn_str = config.db_config.connection_string();
    std::cerr << "[DB] Connecting with: " << conn_str << "\n";

    try {
        connection_ = pqxx::connection("dbname=root user=root password=NewSecurePass123 hostaddr=127.0.0.1 port=5432");
        
        pqxx::work txn(connection_);
        auto version = txn.query_value<std::string>("SELECT version()");
        txn.commit();
        
        std::cerr << "[DB] Connected to: " << version << "\n";
    } 
    catch (const pqxx::broken_connection& e) {
        std::cerr << "[DB ERROR] Connection failed: " << e.what() << "\n";
        throw;
    }
}

bool Database::is_connected() const {
    return connection_.is_open();
}

void Database::save_metrics(const std::string& service,
                          const std::unordered_map<std::string, std::optional<std::string>>& metrics) {
    if (!is_connected()) return;
    std::cout << "[DB] Saving metrics for: " << service << " | " << metrics.size() << " metrics\n";
    try {
        pqxx::work txn(connection_);
        for (const auto& [key, value] : metrics) {
            if (value.has_value()) {
                txn.exec_params(
                    "INSERT INTO metrics(service, name, value) VALUES($1, $2, $3)",
                    service, key, *value);
            } else {
                txn.exec_params(
                    "INSERT INTO metrics(service, name, value) VALUES($1, $2, NULL)",
                    service, key);
            }
        }
        txn.commit();
    } catch (const std::exception& e) {
        std::cerr << "[DB ERROR] Save failed: " << e.what() << "\n";
    }
}