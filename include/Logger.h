#pragma once
#include <fstream>
#include <string>
#include "Config.h"

class Logger {
public:
    explicit Logger(const Config& config);
    bool is_log_file_ok() const;
    void log(const std::string& message);

private:
    std::ofstream log_file_;
    std::string log_path_;
};