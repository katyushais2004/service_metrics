#include "MetricsProcessor.h"
#include <chrono>
#include <thread>

MetricsProcessor::MetricsProcessor(MetricsStorage& storage, Database& db, Logger& logger)
    : storage_(storage), db_(db), logger_(logger) {}

MetricsProcessor::~MetricsProcessor() {
    if (running_) {
        stop();
    }
}

void MetricsProcessor::start() {
    running_ = true;
    worker_ = std::thread(&MetricsProcessor::process, this);
}

void MetricsProcessor::stop() {
    running_ = false;
    if (worker_.joinable()) {
        worker_.join();
    }
}

void MetricsProcessor::process() {
    MetricData data;
    while (running_) {
        if (storage_.pop(data)) {
            db_.save_metrics(data.service_name, data.metrics);
            logger_.log("Saved metrics for: " + data.service_name);
        }
    }
}