#include "support/test_utils.h"

#include <iostream>
#include <set>

int main()
{
    using namespace proxypp::test;

    resetSingletonState();

    UrlFilter& filter = UrlFilter::getInstance();

    std::cout << "=== UrlFilter Scenario ===\n\n";

    std::cout << "1) Пустой whitelist\n";
    std::cout << "Размер: " << filter.getWhitelistSize() << "\n";
    std::cout << "http://example.com -> " << filter.isAllowed("http://example.com") << "\n\n";

    std::cout << "2) Добавляем домены\n";
    filter.addDomain("example.com");
    filter.addDomain("github.com");
    filter.addDomain("api.github.com");
    std::cout << "Размер: " << filter.getWhitelistSize() << "\n";

    std::cout << "3) Проверяем разрешённые домены\n";
    std::cout << "http://example.com -> " << filter.isAllowed("http://example.com") << "\n";
    std::cout << "https://github.com/user/repo -> " << filter.isAllowed("https://github.com/user/repo") << "\n";
    std::cout << "https://api.github.com/v3 -> " << filter.isAllowed("https://api.github.com/v3") << "\n\n";

    std::cout << "4) Проверяем заблокированные домены\n";
    std::cout << "http://blocked.com -> " << filter.isAllowed("http://blocked.com") << "\n";
    std::cout << "https://facebook.com -> " << filter.isAllowed("https://facebook.com") << "\n\n";

    std::cout << "5) Удаляем домен github.com\n";
    filter.removeDomain("github.com");
    std::cout << "Размер: " << filter.getWhitelistSize() << "\n";
    std::cout << "https://github.com -> " << filter.isAllowed("https://github.com") << "\n\n";

    std::cout << "6) Очищаем whitelist\n";
    filter.clearWhitelist();
    std::cout << "Размер: " << filter.getWhitelistSize() << "\n";
    std::cout << "http://example.com -> " << filter.isAllowed("http://example.com") << "\n";

    return 0;
}