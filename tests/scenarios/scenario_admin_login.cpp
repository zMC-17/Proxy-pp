#include "support/test_utils.h"
#include "admin_controller.h"

#include <iostream>

int main()
{
    using namespace proxypp::test;

    resetSingletonState();

    constexpr uint16_t admin_port = 19240;
    AdminController& admin = AdminController::getInstance();

    ScopedServer server(admin_port, [&admin](httplib::Server& http_server) {
        admin.registerEndpoints(&http_server);
    });

    auto client = makeClient(admin_port);
    auto result = client.Post("/api/login", json{{"password", "admin"}}.dump(), "application/json");

    std::cout << "=== Admin Login Scenario ===\n";
    if (!result) {
        std::cout << "Не удалось выполнить вход\n";
        return 1;
    }

    std::cout << "HTTP статус: " << result->status << "\n";
    const auto body = parseJson(result);
    std::cout << "Токен: " << body["token"].get<std::string>() << "\n";
    std::cout << "Токен в AuthService: " << AuthService::getInstance().getToken() << "\n";

    const httplib::Headers headers{{"Authorization", authHeader(body["token"].get<std::string>())}};
    auto add = client.Post("/api/whitelist/add", headers, json{{"domain", "scenario.example.com"}}.dump(), "application/json");
    std::cout << "Добавление домена: " << (add ? std::to_string(add->status) : "ошибка") << "\n";

    auto list = client.Get("/api/whitelist", headers);
    std::cout << "Список доменов: " << (list ? list->body : std::string("ошибка")) << "\n";

    return 0;
}