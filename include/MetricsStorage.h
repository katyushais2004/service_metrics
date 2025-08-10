#pragma once
#include <optional>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <unordered_map>
#include <string> 

struct MetricData {
	std::string service_name;
	std::unordered_map<std::string, std::optional<std::string>> metrics;
	std::string status;
};

class MetricsStorage {
public:
	void push(const MetricData& data);
	bool pop(MetricData& data);
	void stop();
private:
	std::queue<MetricData> queue_;
	std::mutex mutex_;
	std::condition_variable cv_;
	bool stopped_ = false;
};
