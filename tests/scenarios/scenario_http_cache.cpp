#include "support/test_utils.h"
#include "request_handler.h"
#include "url_filter.h"

#include <iostream>

int main()
{
    using namespace proxypp::test;

    resetSingletonState();

    constexpr uint16_t target_port = 19220;
    constexpr uint16_t proxy_port = 19221;

    UrlFilter::getInstance().addDomain(std::string("127.0.0.1:") + std::to_string(target_port));

    ScopedServer target(target_port, [](httplib::Server& server) {
        server.Get("/cached", [](const httplib::Request&, httplib::Response& res) {
            res.set_header("Content-Type", "text/plain");
            res.set_content("Кешируемый ответ", "text/plain");
        });
    });

    RequestHandler handler;
    ScopedServer proxy(proxy_port, [&handler](httplib::Server& server) {
        server.Get("/proxy", [&handler](const httplib::Request& req, httplib::Response& res) {
            handler.handle_proxy_request(req, res);
        });
    });

    auto client = makeClient(proxy_port);
    const std::string path = "/proxy?url=http://127.0.0.1:" + std::to_string(target_port) + "/cached";

    auto first = client.Get(path.c_str());
    auto second = client.Get(path.c_str());

    std::cout << "=== HTTP Cache Scenario ===\n";
    std::cout << "Первый запрос: " << (first ? std::to_string(first->status) : "ошибка") << "\n";
    std::cout << "Второй запрос: " << (second ? std::to_string(second->status) : "ошибка") << "\n";
    std::cout << "Кешированные URL: ";

    const auto urls = CacheManager::getInstance().getCachedUrls();
    for (const auto& url : urls) {
        std::cout << url << ' ';
    }
    std::cout << "\n";

    const auto logs = Logger::getInstance().getLogs();
    for (const auto& log : logs) {
        if (log.message.find("Cache hit") != std::string::npos) {
            std::cout << "Найден лог cache hit: " << log.message << "\n";
        }
    }

    return 0;
}