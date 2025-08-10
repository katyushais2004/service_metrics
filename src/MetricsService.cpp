#include "MetricsService.h"
#include <fstream>
#include <sstream>
#include <cstdio>
#include <chrono>
#include <thread>
#include <sys/sysinfo.h>
#include <optional>
#include <iostream>

MetricsService::MetricsService(const Config& config, MetricsStorage& storage) :
    config_(config), storage_(storage) {}

void MetricsService::start() {
    running_ = true;
    worker_ = std::thread(&MetricsService::collect_metrics, this);
}

void MetricsService::stop() {
    running_ = false;
    if (worker_.joinable()) worker_.join();
}

std::string MetricsService::get_pid(const std::string& service) {
    std::string cmd;
    
    // Улучшенный поиск PID для разных сервисов
    if (service == "postgresql") {
        cmd = "pgrep -o postgres";  // Основной процесс PostgreSQL
    } 
    else if (service == "nginx") {
        cmd = "pgrep -o nginx";     // Используем pgrep вместо pidof для надежности
    }
    else {
        cmd = "pgrep -o " + service; // Универсальный вариант для других сервисов
    }

    char buffer[128];
    std::string result;
    
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) {
        std::cerr << "[ERROR] Failed to execute command: " << cmd << std::endl;
        return "";
    }
    
    if (fgets(buffer, sizeof(buffer), pipe)) {
        result = buffer;
        // Удаляем символы перевода строки
        result.erase(std::remove(result.begin(), result.end(), '\n'), result.end());
    }
    pclose(pipe);
    
    return result;
}

std::optional<double> MetricsService::get_cpu_usage(const std::string& pid) {
    if (pid.empty()) return std::nullopt;

    std::string cmd = "ps -p " + pid + " -o %cpu= | awk '{print $1}'";
    std::cerr << "[DEBUG] Executing CPU command: " << cmd << "\n";
    
    char buffer[128];
    std::string result;
    
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return std::nullopt;
    
    if (fgets(buffer, sizeof(buffer), pipe)) {
        result = buffer;
        // Удаляем символы перевода строки
        result.erase(std::remove(result.begin(), result.end(), '\n'), result.end());
    }
    pclose(pipe);
    
    std::cerr << "[DEBUG] CPU result: " << result << "\n";
    std::replace(result.begin(), result.end(), ',', '.');
    
    try {
        return result.empty() ? std::nullopt : std::optional<double>(std::stod(result));
    } catch (...) {
        return std::nullopt;
    }
}

std::optional<double> MetricsService::get_memory_usage(const std::string& pid) {
    if (pid.empty()) return std::nullopt;

    // Более надежный вариант команды
    std::string cmd = "ps -p " + pid + " -o rss= | awk '{print $1/1024}'";
    std::cerr << "[DEBUG] Executing Memory command: " << cmd << "\n";
    
    char buffer[128];
    std::string result;
    
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return std::nullopt;
    
    if (fgets(buffer, sizeof(buffer), pipe)) {
        result = buffer;
        // Удаляем символы перевода строки
        result.erase(std::remove(result.begin(), result.end(), '\n'), result.end());
    }
    pclose(pipe);
    
    std::cerr << "[DEBUG] Memory result: " << result << "\n";
    std::replace(result.begin(), result.end(), ',', '.');
    std::cerr << "[DEBUG] Memory result (converted): " << result << "\n";
    
    try {
        return result.empty() ? std::nullopt : std::optional<double>(std::stod(result));
    } catch (...) {
        return std::nullopt;
    }
}

std::string MetricsService::get_bin_path(const std::string& service) {
    std::string cmd = "systemctl show " + service + " --property=ExecStart --no-pager | cut -d= -f2";
    char buffer[256];
    std::string result;

    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "";

    if (fgets(buffer, sizeof(buffer), pipe)) {  // Добавлены недостающие скобки
        result = buffer;
        result.erase(std::remove(result.begin(), result.end(), '\n'), result.end());
    }
    
    pclose(pipe);
    return result;
}


std::string MetricsService::get_service_start_time(const std::string& service) {
    std::string cmd = "systemctl show " + service + " --property=ActiveEnterTimestamp --no-pager | cut -d= -f2";
    char buffer[256];
    std::string result;
    
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "";
    
    if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        result = buffer;
        result.erase(std::remove(result.begin(), result.end(), '\n'), result.end());
    }
    pclose(pipe);
    return result;
}

int MetricsService::get_process_count(const std::string& service) {
    std::string cmd = "pgrep -c " + (service == "postgresql" ? "postgres" : service);
    char buffer[16];
    int count = 0;
    
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return 0;
    
    if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        count = std::stoi(buffer);
    }
    pclose(pipe);
    return count;
}

std::string MetricsService::get_service_uptime(const std::string& service) {
    std::string cmd = "systemctl show " + service + " --property=ActiveEnterTimestamp --no-pager | cut -d= -f2";
    char buffer[256];
    std::string result;
    
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "";
    
    if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        result = buffer;
        result.erase(std::remove(result.begin(), result.end(), '\n'), result.end());
    }
    pclose(pipe);
    return result;
}


void MetricsService::collect_metrics() {
    while (running_) {
        for (const auto& service : config_.services) {
            MetricData data;
            data.service_name = service;
            
            std::string pid = get_pid(service);
            std::cerr << "[DEBUG] Service: " << service << ", PID: " 
                     << (pid.empty() ? "NOT FOUND" : pid) << "\n";
            
            if (pid.empty()) {
                data.status = "not_running";
                data.metrics["status"] = "not_running";
                data.metrics["pid"] = "";
                data.metrics["bin"] = "";
                data.metrics["time_start"] = "";
                data.metrics["processes_count"] = "0";
            } else {
                data.status = "running";
                
                // Сначала пробуем получить реальные метрики
                for (const auto& param : config_.params) {
                    if (param == "cpu") {
                        if (auto cpu = get_cpu_usage(pid)) {
                            data.metrics["cpu"] = std::to_string(*cpu);
                        }
                    }
                    else if (param == "mb") {
                        if (auto mem = get_memory_usage(pid)) {
                            data.metrics["mb"] = std::to_string(*mem);
                        }
                    }
                }
                data.metrics["status"] = "running";
                data.metrics["pid"] = pid;
                data.metrics["bin"] = get_bin_path(service);
                data.metrics["time_start"] = get_service_start_time(service);
                data.metrics["processes_count"] = std::to_string(get_process_count(service));


                bool has_cpu = false, has_mb = false;
                for (const auto& param : config_.params) {
                    if (param == "cpu") {
                        if (auto cpu = get_cpu_usage(pid)) {
                            data.metrics["cpu"] = std::to_string(*cpu);
                            has_cpu = true;
                        }
                    }
                    else if (param == "mb") {
                        if (auto mem = get_memory_usage(pid)) {
                            data.metrics["mb"] = std::to_string(*mem);
                            has_mb = true;
                        }
                    }
                }

                // 3. Проверяем и добавляем значения по умолчанию для cpu/mb
                if (!has_cpu) {
                    data.metrics["cpu"] = "0.0";
                    std::cerr << "[WARN] Using default CPU for " << service << "\n";
                }
                if (!has_mb) {
                    data.metrics["mb"] = "0.0";   // Строка, а не double!
                    std::cerr << "[WARN] Using default Memory for " << service << "\n";
                }
            }
            
            // Логирование всех метрик
            std::cerr << "[DEBUG] Metrics before push:\n"
                     << "  CPU: " << data.metrics["cpu"].value_or("NULL") << "\n"
                     << "  MB: " << data.metrics["mb"].value_or("NULL") << "\n"
                     << "  PID: " << data.metrics["pid"].value_or("NULL") << "\n"
                     << "  Status: " << data.metrics["status"].value_or("NULL") << "\n";
            
            storage_.push(data);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(config_.period_ms));
    }
}