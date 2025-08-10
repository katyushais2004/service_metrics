#include <iostream>
#include <csignal>
#include <thread>       // Добавлен этот заголовочный файл
#include <chrono>       // Добавлен для std::chrono
#include <atomic>
#include "Config.h"
#include "Database.h"
#include "Logger.h"
#include "MetricsService.h"
#include "MetricsStorage.h"
#include "MetricsProcessor.h"

std::atomic<bool> running{true};

void signal_handler(int) {
    running = false;
}

int main() {
    std::signal(SIGINT, signal_handler);

    try {
        Config config = Config::load("config.json");
        
        if (!config.validate()) {
            throw std::runtime_error("Invalid configuration file");
        }

        MetricsStorage storage;
        Database db(config);
        Logger logger(config);

        if (!db.is_connected()) {
            throw std::runtime_error("Database connection failed");
        }

        if (!logger.is_log_file_ok()) {
            throw std::runtime_error("Log file initialization failed");
        }

        MetricsService service(config, storage);
        MetricsProcessor processor(storage, db, logger);

        service.start();
        processor.start();

        while (running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(config.period_ms));
        }

        service.stop();
        processor.stop();

    } catch (const std::exception& e) {
        std::cerr << "\n[ERROR] " << e.what() << std::endl;
        return 1;
    }

    return 0;
}