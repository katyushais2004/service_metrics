#pragma once
#include"Config.h"
#include"MetricsStorage.h"
#include<atomic>
#include<thread>
#include<optional>
class MetricsService{
public:
	MetricsService(const Config& config, MetricsStorage& storage);
	void start();
	void stop();
private:
	void collect_metrics();
	const Config& config_;
	MetricsStorage& storage_;private:
    // Вспомогательные методы
    std::string get_pid(const std::string& service);
	std::optional<double> get_cpu_usage(const std::string& pid);
	std::optional<double> get_memory_usage(const std::string& pid);
	std::atomic<bool> running_{false};//избегаем гонку данных
	std::thread worker_;//сбор метрик в фоне без блока основного потока
	std::string get_bin_path(const std::string& service);
	std::string get_service_start_time(const std::string& service);
	int get_process_count(const std::string& service);
	std::string get_service_uptime(const std::string& service);
};
