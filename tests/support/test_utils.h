#ifndef PROXYPP_TEST_UTILS_H
#define PROXYPP_TEST_UTILS_H

#include "auth_service.h"
#include "auth_config.h"
#include "cache_manager.h"
#include "logger.h"
#include "memory_cache_storage.h"
#include "url_filter.h"

#include <chrono>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <httplib.h>
#include <nlohmann/json.hpp>

namespace proxypp::test {

using json = nlohmann::json;

inline constexpr const char* kLoopbackHost = "127.0.0.1";

inline void resetSingletonState()
{
    Logger& logger = Logger::getInstance();
    logger.clearLogs();
    logger.setMaxLogCount(10000);
    logger.setLevel(LogLevel::INFO);

    UrlFilter::getInstance().clearWhitelist();

    CacheManager& cache = CacheManager::getInstance();
    cache.setStorage(std::make_shared<MemoryCacheStorage>());
    cache.clearCache();
    cache.setTTL(3600);

    AuthService::getInstance().clearToken();

    // Инициализировать AuthConfig с конфигом для тестов
    AuthConfig& auth_config = AuthConfig::getInstance();
    auth_config.initialize();

    logger.clearLogs();
}

inline httplib::Client makeClient(uint16_t port)
{
    httplib::Client client(kLoopbackHost, port);
    client.set_connection_timeout(2, 0);
    client.set_read_timeout(2, 0);
    return client;
}

inline void waitForServer(uint16_t port)
{
    for (int attempt = 0; attempt < 100; ++attempt) {
        try {
            auto client = makeClient(port);
            auto result = client.Get("/");
            if (result) {
                return;
            }
        } catch (...) {
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }

    throw std::runtime_error("Сервер не запустился вовремя на порту " + std::to_string(port));
}

class ScopedServer {
public:
    using SetupFn = std::function<void(httplib::Server&)>;

    ScopedServer(uint16_t port, SetupFn setup)
        : port_(port)
    {
        setup(server_);
        worker_ = std::thread([this]() {
            server_.listen(kLoopbackHost, port_);
        });
        waitForServer(port_);
    }

    ~ScopedServer()
    {
        server_.stop();
        if (worker_.joinable()) {
            worker_.join();
        }
    }

    ScopedServer(const ScopedServer&) = delete;
    ScopedServer& operator=(const ScopedServer&) = delete;

private:
    httplib::Server server_;
    std::thread worker_;
    uint16_t port_;
};

inline std::string getBody(const httplib::Result& result)
{
    return result ? result->body : std::string();
}

inline json parseJson(const httplib::Result& result)
{
    if (!result || result->body.empty()) {
        return json{};
    }
    return json::parse(result->body);
}

inline std::string authHeader(const std::string& token)
{
    return "Bearer " + token;
}

}  // namespace proxypp::test

#endif // PROXYPP_TEST_UTILS_H