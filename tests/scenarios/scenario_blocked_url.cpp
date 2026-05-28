#include "support/test_utils.h"
#include "request_handler.h"
#include "url_filter.h"

#include <iostream>

int main()
{
    using namespace proxypp::test;

    resetSingletonState();

    constexpr uint16_t proxy_port = 19230;
    UrlFilter::getInstance().addDomain("127.0.0.1:12345");

    RequestHandler handler;
    ScopedServer proxy(proxy_port, [&handler](httplib::Server& server) {
        server.Get("/proxy", [&handler](const httplib::Request& req, httplib::Response& res) {
            handler.handle_proxy_request(req, res);
        });
    });

    auto client = makeClient(proxy_port);
    auto result = client.Get("/proxy?url=http://blocked.example.com/path");

    std::cout << "=== Blocked URL Scenario ===\n";
    if (!result) {
        std::cout << "Не удалось выполнить запрос\n";
        return 1;
    }

    std::cout << "HTTP статус: " << result->status << "\n";
    std::cout << "Ответ: " << result->body << "\n";

    return 0;
}