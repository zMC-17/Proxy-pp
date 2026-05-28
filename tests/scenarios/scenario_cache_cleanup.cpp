#include "support/test_utils.h"
#include "admin_controller.h"

#include <iostream>

int main()
{
    using namespace proxypp::test;

    resetSingletonState();

    constexpr uint16_t admin_port = 19250;
    AdminController& admin = AdminController::getInstance();

    CacheManager& cache = CacheManager::getInstance();
    cache.cacheResponse("http://cleanup.local", "cached", 200,
        std::map<std::string, std::string>{{"Content-Type", "text/plain"}});

    ScopedServer server(admin_port, [&admin](httplib::Server& http_server) {
        admin.registerEndpoints(&http_server);
    });

    auto client = makeClient(admin_port);
    auto login = client.Post("/api/login", json{{"password", "admin"}}.dump(), "application/json");
    const std::string token = parseJson(login)["token"].get<std::string>();
    const httplib::Headers headers{{"Authorization", authHeader(token)}};

    auto stats_before = client.Get("/api/cache", headers);
    auto clear = client.Post("/api/cache/clear", headers, "", "application/json");
    auto stats_after = client.Get("/api/cache", headers);

    std::cout << "=== Cache Cleanup Scenario ===\n";
    std::cout << "До очистки: " << (stats_before ? stats_before->body : std::string("ошибка")) << "\n";
    std::cout << "Очистка: " << (clear ? std::to_string(clear->status) : "ошибка") << "\n";
    std::cout << "После очистки: " << (stats_after ? stats_after->body : std::string("ошибка")) << "\n";

    return 0;
}