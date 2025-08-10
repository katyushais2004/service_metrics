#include "MetricsStorage.h"
#include<iostream>

void MetricsStorage::push(const MetricData& data) {
    std::lock_guard<std::mutex> lock(mutex_);
    queue_.push(data);
    std::cout << "[Storage] Pushed data for: " << data.service_name << "\n";//надо убрать
    cv_.notify_one();
}

bool MetricsStorage::pop(MetricData& data) {
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock, [this] { return !queue_.empty() || stopped_; });
    
    if (stopped_ && queue_.empty()) return false;
    
    data = queue_.front();
    std::cout << "[Storage] Popping data for: " << data.service_name << "\n"; //надо убрать
    queue_.pop();
    return true;
}

void MetricsStorage::stop() {
    std::lock_guard<std::mutex> lock(mutex_);
    stopped_ = true;
    cv_.notify_all();
}