#include "support/test_utils.h"
#include "request_handler.h"
#include "url_filter.h"

#include <iostream>

int main()
{
    using namespace proxypp::test;

    resetSingletonState();

    constexpr uint16_t target_port = 19210;
    constexpr uint16_t proxy_port = 19211;

    UrlFilter::getInstance().addDomain(std::string("127.0.0.1:") + std::to_string(target_port));

    ScopedServer target(target_port, [](httplib::Server& server) {
        server.Get("/hello", [](const httplib::Request&, httplib::Response& res) {
            res.set_header("Content-Type", "text/plain");
            res.set_content("Здравствуйте из target-сервера", "text/plain");
        });
    });

    RequestHandler handler;
    ScopedServer proxy(proxy_port, [&handler](httplib::Server& server) {
        server.Get("/proxy", [&handler](const httplib::Request& req, httplib::Response& res) {
            handler.handle_proxy_request(req, res);
        });
    });

    auto client = makeClient(proxy_port);
    auto result = client.Get(("/proxy?url=http://127.0.0.1:" + std::to_string(target_port) + "/hello").c_str());

    std::cout << "=== HTTP Proxy Scenario ===\n";
    if (!result) {
        std::cout << "Не удалось выполнить запрос\n";
        return 1;
    }

    std::cout << "HTTP статус: " << result->status << "\n";
    std::cout << "Тело ответа: " << result->body << "\n";
    std::cout << "Размер кеша: " << CacheManager::getInstance().getCacheSize() << "\n";

    return 0;
}