#include "Logger.h"
#include <filesystem>
#include <chrono>
#include <ctime>

Logger::Logger(const Config& config) : 
    log_path_(config.log_config.path)
{
    log_file_.open(log_path_, std::ios::app);
    if (!log_file_.is_open()) {
        throw std::runtime_error("Cannot open log file: " + log_path_);
    }
}

bool Logger::is_log_file_ok() const {
    return log_file_.is_open();
}

void Logger::log(const std::string& message) {
    if (!log_file_.is_open()) return;
    
    auto now = std::chrono::system_clock::now();
    std::time_t current_time = std::chrono::system_clock::to_time_t(now);
    log_file_ << std::ctime(&current_time) << " | " << message << std::endl;
}