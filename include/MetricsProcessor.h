#pragma once
#include "MetricsStorage.h"
#include "Database.h"
#include "Logger.h"
#include <thread>
#include <atomic>
#include <chrono>

class MetricsProcessor {
public:
    explicit MetricsProcessor(MetricsStorage& storage, Database& db, Logger& logger);
    ~MetricsProcessor();

    void start();
    void stop();

private:
    void process();

    MetricsStorage& storage_;
    Database& db_;
    Logger& logger_;

    std::thread worker_;
    std::atomic<bool> running_{false};
};