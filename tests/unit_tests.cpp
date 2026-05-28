// 46 Unit-тестов
#include <catch2/catch_test_macros.hpp>

#include "support/test_utils.h"

#include "admin_controller.h"
#include "auth_service.h"
#include "cache_entry.h"
#include "cache_manager.h"
#include "logger.h"
#include "memory_cache_storage.h"
#include "request_handler.h"
#include "url_filter.h"

#include <algorithm>
#include <chrono>
#include <memory>
#include <regex>
#include <set>
#include <string>
#include <thread>

using namespace proxypp::test;

namespace {

std::set<std::string> toSet(const std::vector<std::string>& values)
{
    return std::set<std::string>(values.begin(), values.end());
}

json jsonBody(const httplib::Result& result)
{
    return parseJson(result);
}

bool logContains(const std::string& needle)
{
    const auto logs = Logger::getInstance().getLogs();
    return std::any_of(logs.begin(), logs.end(), [&](const LogEntry& entry) {
        return entry.message.find(needle) != std::string::npos;
    });
}

}  // namespace

// ============================================================================
// UrlFilter
// ============================================================================

TEST_CASE("UrlFilter allows all when whitelist is empty")
{
    resetSingletonState();

    UrlFilter& filter = UrlFilter::getInstance();

    REQUIRE(filter.getWhitelistSize() == 0);
    REQUIRE(filter.isAllowed("http://example.com"));
    REQUIRE(filter.isAllowed("https://google.com/path"));
    REQUIRE(filter.isAllowed("http://localhost:8080/api"));
    REQUIRE(filter.getAllDomains().empty());
}

TEST_CASE("UrlFilter adds domains and matches case-insensitively")
{
    resetSingletonState();

    UrlFilter& filter = UrlFilter::getInstance();
    filter.addDomain("Example.COM");
    filter.addDomain("api.github.com");

    REQUIRE(filter.getWhitelistSize() == 2);
    REQUIRE(filter.isAllowed("http://example.com"));
    REQUIRE(filter.isAllowed("https://EXAMPLE.COM/path"));
    REQUIRE(filter.isAllowed("https://api.github.com/repos"));
    REQUIRE_FALSE(filter.isAllowed("https://github.com"));

    const auto domains = toSet(filter.getAllDomains());
    REQUIRE(domains.count("example.com") == 1);
    REQUIRE(domains.count("api.github.com") == 1);
}

TEST_CASE("UrlFilter ignores duplicate domains")
{
    resetSingletonState();

    UrlFilter& filter = UrlFilter::getInstance();
    filter.addDomain("example.com");
    filter.addDomain("EXAMPLE.COM");
    filter.addDomain("example.com");

    REQUIRE(filter.getWhitelistSize() == 1);
    REQUIRE(toSet(filter.getAllDomains()) == std::set<std::string>{"example.com"});
}

TEST_CASE("UrlFilter supports domains with ports")
{
    resetSingletonState();

    UrlFilter& filter = UrlFilter::getInstance();
    filter.addDomain("localhost:3000");

    REQUIRE(filter.isAllowed("http://localhost:3000"));
    REQUIRE(filter.isAllowed("http://localhost:3000/api"));
    REQUIRE_FALSE(filter.isAllowed("http://localhost:8080"));
}

TEST_CASE("UrlFilter removes domains correctly")
{
    resetSingletonState();

    UrlFilter& filter = UrlFilter::getInstance();
    filter.addDomain("example.com");
    filter.addDomain("github.com");

    REQUIRE(filter.getWhitelistSize() == 2);

    filter.removeDomain("github.com");

    REQUIRE(filter.getWhitelistSize() == 1);
    REQUIRE(filter.isAllowed("http://example.com"));
    REQUIRE_FALSE(filter.isAllowed("http://github.com"));
}

TEST_CASE("UrlFilter clears whitelist and rejects invalid urls when whitelist is present")
{
    resetSingletonState();

    UrlFilter& filter = UrlFilter::getInstance();
    filter.addDomain("example.com");

    REQUIRE_FALSE(filter.isAllowed("not-a-url"));

    filter.clearWhitelist();

    REQUIRE(filter.getWhitelistSize() == 0);
    REQUIRE(filter.isAllowed("not-a-url"));
}

// ============================================================================
// CacheEntry
// ============================================================================

TEST_CASE("CacheEntry exposes stored data")
{
    resetSingletonState();

    std::map<std::string, std::string> headers{{"Content-Type", "text/plain"}, {"X-Test", "yes"}};
    CacheEntry entry("http://example.com", "hello", 200, headers);

    REQUIRE(entry.getUrl() == "http://example.com");
    REQUIRE(entry.getContent() == "hello");
    REQUIRE(entry.getStatusCode() == 200);
    REQUIRE(entry.getHeaders().size() == 2);
    REQUIRE(entry.getHeader("Content-Type") == "text/plain");
    REQUIRE(entry.getHeader("Missing") == "");
}

TEST_CASE("CacheEntry keeps timestamp near construction time")
{
    resetSingletonState();

    CacheEntry entry("http://example.com", "body", 200, {});
    const auto now = std::chrono::system_clock::now();
    const auto age = std::chrono::duration_cast<std::chrono::seconds>(now - entry.getTimestamp()).count();

    REQUIRE(age >= 0);
    REQUIRE(age < 2);
}

TEST_CASE("CacheEntry respects large TTL as fresh")
{
    resetSingletonState();

    CacheEntry entry("http://example.com", "body", 200, {});

    REQUIRE_FALSE(entry.isExpired(60));
    REQUIRE_FALSE(entry.isExpired(3600));
}

TEST_CASE("CacheEntry expires after TTL")
{
    resetSingletonState();

    CacheEntry entry("http://example.com", "body", 200, {});
    std::this_thread::sleep_for(std::chrono::milliseconds(2200));

    REQUIRE(entry.isExpired(1));
}

TEST_CASE("CacheEntry handles zero and negative TTL as expired")
{
    resetSingletonState();

    CacheEntry entry("http://example.com", "body", 200, {});

    REQUIRE_FALSE(entry.isExpired(0));
    REQUIRE(entry.isExpired(-1));
}

// ============================================================================
// MemoryCacheStorage
// ============================================================================

TEST_CASE("MemoryCacheStorage saves and retrieves entries")
{
    resetSingletonState();

    MemoryCacheStorage storage;
    auto entry = std::make_shared<CacheEntry>("http://example.com", "hello", 200,
        std::map<std::string, std::string>{{"Content-Type", "text/plain"}});

    storage.save("http://example.com", entry);

    REQUIRE(storage.getSize() == 1);
    REQUIRE(storage.exists("http://example.com"));
    REQUIRE(storage.get("http://example.com") != nullptr);
    REQUIRE(storage.get("http://example.com")->getContent() == "hello");
}

TEST_CASE("MemoryCacheStorage returns null for missing keys")
{
    resetSingletonState();

    MemoryCacheStorage storage;

    REQUIRE_FALSE(storage.exists("http://missing"));
    REQUIRE(storage.get("http://missing") == nullptr);
    REQUIRE_FALSE(storage.remove("http://missing"));
}

TEST_CASE("MemoryCacheStorage removes stored entries")
{
    resetSingletonState();

    MemoryCacheStorage storage;
    storage.save("http://example.com", std::make_shared<CacheEntry>("http://example.com", "body", 200, std::map<std::string, std::string>{}));

    REQUIRE(storage.remove("http://example.com"));
    REQUIRE_FALSE(storage.exists("http://example.com"));
    REQUIRE(storage.getSize() == 0);
}

TEST_CASE("MemoryCacheStorage clear removes everything")
{
    resetSingletonState();

    MemoryCacheStorage storage;
    storage.save("http://a", std::make_shared<CacheEntry>("http://a", "a", 200, std::map<std::string, std::string>{}));
    storage.save("http://b", std::make_shared<CacheEntry>("http://b", "b", 200, std::map<std::string, std::string>{}));

    REQUIRE(storage.getSize() == 2);
    storage.clear();
    REQUIRE(storage.getSize() == 0);
    REQUIRE(storage.getAllKeys().empty());
}

TEST_CASE("MemoryCacheStorage returns all keys")
{
    resetSingletonState();

    MemoryCacheStorage storage;
    storage.save("http://a", std::make_shared<CacheEntry>("http://a", "a", 200, std::map<std::string, std::string>{}));
    storage.save("http://b", std::make_shared<CacheEntry>("http://b", "b", 200, std::map<std::string, std::string>{}));

    const auto keys = toSet(storage.getAllKeys());
    REQUIRE(keys == std::set<std::string>{"http://a", "http://b"});
}

TEST_CASE("MemoryCacheStorage removeExpired is safe no-op")
{
    resetSingletonState();

    MemoryCacheStorage storage;
    storage.save("http://a", std::make_shared<CacheEntry>("http://a", "a", 200, std::map<std::string, std::string>{}));
    storage.removeExpired();

    REQUIRE(storage.getSize() == 1);
}

// ============================================================================
// CacheManager
// ============================================================================

TEST_CASE("CacheManager caches responses and reports hits")
{
    resetSingletonState();

    CacheManager& cache = CacheManager::getInstance();
    cache.setStorage(std::make_shared<MemoryCacheStorage>()) ;
    cache.setTTL(3600);

    cache.cacheResponse("http://example.com", "cached-body", 200,
        std::map<std::string, std::string>{{"Content-Type", "text/plain"}});

    REQUIRE(cache.isCached("http://example.com"));
    REQUIRE(cache.getCacheSize() == 1);
    REQUIRE(cache.getFromCache("http://example.com") != nullptr);
    REQUIRE(cache.getFromCache("http://example.com")->getContent() == "cached-body");
}

TEST_CASE("CacheManager ignores empty urls")
{
    resetSingletonState();

    CacheManager& cache = CacheManager::getInstance();
    cache.setStorage(std::make_shared<MemoryCacheStorage>());
    cache.cacheResponse("", "body", 200, {});

    REQUIRE(cache.getCacheSize() == 0);
    REQUIRE_FALSE(cache.isCached(""));
    REQUIRE(cache.getFromCache("") == nullptr);
}

TEST_CASE("CacheManager removes expired entries")
{
    resetSingletonState();

    CacheManager& cache = CacheManager::getInstance();
    cache.setStorage(std::make_shared<MemoryCacheStorage>());
    cache.setTTL(1);
    cache.cacheResponse("http://example.com", "body", 200, {});

    std::this_thread::sleep_for(std::chrono::milliseconds(2200));

    REQUIRE_FALSE(cache.isCached("http://example.com"));
    REQUIRE(cache.getCacheSize() == 0);
}

TEST_CASE("CacheManager removes entries explicitly")
{
    resetSingletonState();

    CacheManager& cache = CacheManager::getInstance();
    cache.setStorage(std::make_shared<MemoryCacheStorage>());
    cache.cacheResponse("http://example.com", "body", 200, {});

    REQUIRE(cache.removeFromCache("http://example.com"));
    REQUIRE_FALSE(cache.isCached("http://example.com"));
    REQUIRE(cache.getCacheSize() == 0);
}

TEST_CASE("CacheManager clears cache and reports cached urls")
{
    resetSingletonState();

    CacheManager& cache = CacheManager::getInstance();
    cache.setStorage(std::make_shared<MemoryCacheStorage>());
    cache.cacheResponse("http://a", "a", 200, {});
    cache.cacheResponse("http://b", "b", 200, {});

    REQUIRE(cache.getCacheSize() == 2);
    REQUIRE(toSet(cache.getCachedUrls()) == std::set<std::string>{"http://a", "http://b"});

    cache.clearCache();

    REQUIRE(cache.getCacheSize() == 0);
    REQUIRE(cache.getCachedUrls().empty());
}

TEST_CASE("CacheManager keeps previous TTL when invalid TTL is passed")
{
    resetSingletonState();

    CacheManager& cache = CacheManager::getInstance();
    cache.setTTL(120);
    cache.setTTL(0);
    cache.setTTL(-50);

    REQUIRE(cache.getTTL() == 120);
}

// ============================================================================
// Logger
// ============================================================================

TEST_CASE("Logger stores info warning and error messages")
{
    resetSingletonState();

    Logger& logger = Logger::getInstance();
    logger.info("info message");
    logger.warning("warning message");
    logger.error("error message");

    REQUIRE(logger.getLogCount() == 3);
    const auto logs = logger.getLogs();
    REQUIRE(logs[0].message == "info message");
    REQUIRE(logs[1].message == "warning message");
    REQUIRE(logs[2].message == "error message");
}

TEST_CASE("Logger level filters lower priority messages")
{
    resetSingletonState();

    Logger& logger = Logger::getInstance();
    logger.setLevel(LogLevel::WARNING);
    logger.info("suppressed info");
    logger.warning("kept warning");
    logger.error("kept error");

    REQUIRE(logger.getLogCount() == 2);
    REQUIRE_FALSE(logContains("suppressed info"));
    REQUIRE(logContains("kept warning"));
    REQUIRE(logContains("kept error"));
}

TEST_CASE("Logger error-only mode keeps only errors")
{
    resetSingletonState();

    Logger& logger = Logger::getInstance();
    logger.setLevel(LogLevel::ERROR);
    logger.info("info");
    logger.warning("warning");
    logger.error("error");

    REQUIRE(logger.getLogCount() == 1);
    REQUIRE(logger.getLogs().front().message == "error");
}

TEST_CASE("Logger respects max log count")
{
    resetSingletonState();

    Logger& logger = Logger::getInstance();
    logger.setMaxLogCount(2);
    logger.info("one");
    logger.info("two");
    logger.info("three");

    REQUIRE(logger.getLogCount() == 2);
    const auto logs = logger.getLogs();
    REQUIRE(logs.front().message == "two");
    REQUIRE(logs.back().message == "three");
}

TEST_CASE("Logger getLastLogs returns requested tail")
{
    resetSingletonState();

    Logger& logger = Logger::getInstance();
    logger.info("one");
    logger.info("two");
    logger.info("three");

    REQUIRE(logger.getLastLogs(0).empty());
    REQUIRE(logger.getLastLogs(2).size() == 2);
    REQUIRE(logger.getLastLogs(2).front().message == "two");
    REQUIRE(logger.getLastLogs(5).size() == 3);
}

TEST_CASE("Logger clearLogs removes everything")
{
    resetSingletonState();

    Logger& logger = Logger::getInstance();
    logger.info("one");
    logger.warning("two");

    REQUIRE(logger.getLogCount() == 2);
    logger.clearLogs();
    REQUIRE(logger.getLogCount() == 0);
    REQUIRE(logger.getLogs().empty());
}

// ============================================================================
// AuthService
// ============================================================================

TEST_CASE("AuthService generates 32-character hex tokens")
{
    resetSingletonState();

    AuthService& auth = AuthService::getInstance();
    const std::string token = auth.generateToken();

    REQUIRE(token.size() == 32);
    REQUIRE(std::regex_match(token, std::regex("[0-9a-f]{32}")));
    REQUIRE(auth.isAuthenticated());
    REQUIRE(auth.validateToken(token));
}

TEST_CASE("AuthService generates different tokens on successive calls")
{
    resetSingletonState();

    AuthService& auth = AuthService::getInstance();
    const std::string first = auth.generateToken();
    const std::string second = auth.generateToken();

    REQUIRE(first != second);
    REQUIRE(auth.validateToken(second));
    REQUIRE_FALSE(auth.validateToken(first));
}

TEST_CASE("AuthService setToken and getToken work together")
{
    resetSingletonState();

    AuthService& auth = AuthService::getInstance();
    auth.setToken("0123456789abcdef0123456789abcdef");

    REQUIRE(auth.isAuthenticated());
    REQUIRE(auth.getToken() == "0123456789abcdef0123456789abcdef");
    REQUIRE(auth.validateToken("0123456789abcdef0123456789abcdef"));
}

TEST_CASE("AuthService rejects invalid tokens")
{
    resetSingletonState();

    AuthService& auth = AuthService::getInstance();
    auth.setToken("0123456789abcdef0123456789abcdef");

    REQUIRE_FALSE(auth.validateToken(""));
    REQUIRE_FALSE(auth.validateToken("wrong"));
    REQUIRE_FALSE(auth.validateToken("0123456789abcdef0123456789abcdee"));
}

TEST_CASE("AuthService clearToken resets authentication state")
{
    resetSingletonState();

    AuthService& auth = AuthService::getInstance();
    auth.setToken("0123456789abcdef0123456789abcdef");
    auth.clearToken();

    REQUIRE_FALSE(auth.isAuthenticated());
    REQUIRE(auth.getToken().empty());
    REQUIRE_FALSE(auth.validateToken("0123456789abcdef0123456789abcdef"));
}

// ============================================================================
// RequestHandler
// ============================================================================

TEST_CASE("RequestHandler proxies successful HTTP requests")
{
    resetSingletonState();

    constexpr uint16_t target_port = 19110;
    constexpr uint16_t proxy_port = 19111;

    UrlFilter::getInstance().addDomain(std::string("127.0.0.1:") + std::to_string(target_port));

    ScopedServer target(target_port, [](httplib::Server& server) {
        server.Get("/hello", [](const httplib::Request&, httplib::Response& res) {
            res.set_header("Content-Type", "text/plain");
            res.set_content("hello from target", "text/plain");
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

    REQUIRE(result);
    REQUIRE(result->status == 200);
    REQUIRE(result->body == "hello from target");
    REQUIRE(CacheManager::getInstance().getCacheSize() == 1);
    REQUIRE(logContains("Кеширование ответа"));
    REQUIRE(logContains("Ответ сохранён в кеш"));
}

TEST_CASE("RequestHandler returns cache hits on repeated HTTP requests")
{
    resetSingletonState();

    constexpr uint16_t target_port = 19112;
    constexpr uint16_t proxy_port = 19113;

    UrlFilter::getInstance().addDomain(std::string("127.0.0.1:") + std::to_string(target_port));

    ScopedServer target(target_port, [](httplib::Server& server) {
        server.Get("/cached", [](const httplib::Request&, httplib::Response& res) {
            res.set_header("Content-Type", "text/plain");
            res.set_content("cached payload", "text/plain");
        });
    });

    RequestHandler handler;
    ScopedServer proxy(proxy_port, [&handler](httplib::Server& server) {
        server.Get("/proxy", [&handler](const httplib::Request& req, httplib::Response& res) {
            handler.handle_proxy_request(req, res);
        });
    });

    auto client = makeClient(proxy_port);
    const std::string url = "/proxy?url=http://127.0.0.1:" + std::to_string(target_port) + "/cached";

    auto first = client.Get(url.c_str());
    auto second = client.Get(url.c_str());

    REQUIRE(first);
    REQUIRE(second);
    REQUIRE(first->status == 200);
    REQUIRE(second->status == 200);
    REQUIRE(second->body == "cached payload");
    REQUIRE(CacheManager::getInstance().getCacheSize() == 1);
    REQUIRE(logContains("Cache hit: http://127.0.0.1:" + std::to_string(target_port) + "/cached"));
    REQUIRE(logContains("Возврат кешированного ответа"));
}

TEST_CASE("RequestHandler blocks URLs outside whitelist")
{
    resetSingletonState();

    constexpr uint16_t proxy_port = 19114;

    UrlFilter::getInstance().addDomain("127.0.0.1:12345");

    RequestHandler handler;
    ScopedServer proxy(proxy_port, [&handler](httplib::Server& server) {
        server.Get("/proxy", [&handler](const httplib::Request& req, httplib::Response& res) {
            handler.handle_proxy_request(req, res);
        });
    });

    auto client = makeClient(proxy_port);
    auto result = client.Get("/proxy?url=http://blocked.example.com/path");

    REQUIRE(result);
    REQUIRE(result->status == 403);
    REQUIRE(result->body.find("Access denied") != std::string::npos);
    REQUIRE_FALSE(logContains("Выполняю запрос к: http://blocked.example.com/path"));
}

TEST_CASE("RequestHandler validates missing parameters")
{
    resetSingletonState();

    constexpr uint16_t proxy_port = 19115;
    RequestHandler handler;
    ScopedServer proxy(proxy_port, [&handler](httplib::Server& server) {
        server.Get("/proxy", [&handler](const httplib::Request& req, httplib::Response& res) {
            handler.handle_proxy_request(req, res);
        });
    });

    auto client = makeClient(proxy_port);
    auto result = client.Get("/proxy");

    REQUIRE(result);
    REQUIRE(result->status == 400);
    REQUIRE(result->body.find("Отсутствует обязательный параметр") != std::string::npos);
}

TEST_CASE("RequestHandler validates url format")
{
    resetSingletonState();

    constexpr uint16_t proxy_port = 19116;
    RequestHandler handler;
    ScopedServer proxy(proxy_port, [&handler](httplib::Server& server) {
        server.Get("/proxy", [&handler](const httplib::Request& req, httplib::Response& res) {
            handler.handle_proxy_request(req, res);
        });
    });

    auto client = makeClient(proxy_port);
    auto result = client.Get("/proxy?url=example.com");

    REQUIRE(result);
    REQUIRE(result->status == 400);
    REQUIRE(result->body.find("Некорректный формат URL") != std::string::npos);
}

TEST_CASE("RequestHandler reports unavailable upstream servers")
{
    resetSingletonState();

    constexpr uint16_t proxy_port = 19117;
    UrlFilter::getInstance().addDomain("127.0.0.1:19999");

    RequestHandler handler;
    ScopedServer proxy(proxy_port, [&handler](httplib::Server& server) {
        server.Get("/proxy", [&handler](const httplib::Request& req, httplib::Response& res) {
            handler.handle_proxy_request(req, res);
        });
    });

    auto client = makeClient(proxy_port);
    auto result = client.Get("/proxy?url=http://127.0.0.1:19999/unavailable");

    REQUIRE(result);
    REQUIRE(result->status == 502);
    REQUIRE(result->body.find("Не удалось подключиться к целевому серверу") != std::string::npos);
}

// ============================================================================
// AdminController
// ============================================================================

TEST_CASE("AdminController login returns token for admin password")
{
    resetSingletonState();

    constexpr uint16_t admin_port = 19120;
    AdminController& admin = AdminController::getInstance();
    ScopedServer server(admin_port, [&admin](httplib::Server& http_server) {
        admin.registerEndpoints(&http_server);
    });

    auto client = makeClient(admin_port);
    auto result = client.Post("/api/login", json{{"password", "admin"}}.dump(), "application/json");

    REQUIRE(result);
    REQUIRE(result->status == 200);

    const auto body = jsonBody(result);
    REQUIRE(body["status"] == "ok");
    REQUIRE(body.contains("token"));
    REQUIRE(body["token"].get<std::string>().size() == 32);
}

TEST_CASE("AdminController rejects invalid login password")
{
    resetSingletonState();

    constexpr uint16_t admin_port = 19121;
    AdminController& admin = AdminController::getInstance();
    ScopedServer server(admin_port, [&admin](httplib::Server& http_server) {
        admin.registerEndpoints(&http_server);
    });

    auto client = makeClient(admin_port);
    auto result = client.Post("/api/login", json{{"password", "wrong"}}.dump(), "application/json");

    REQUIRE(result);
    REQUIRE(result->status == 401);
    REQUIRE(jsonBody(result)["status"] == "error");
}

TEST_CASE("AdminController whitelist add list and remove work together")
{
    resetSingletonState();

    constexpr uint16_t admin_port = 19122;
    AdminController& admin = AdminController::getInstance();
    ScopedServer server(admin_port, [&admin](httplib::Server& http_server) {
        admin.registerEndpoints(&http_server);
    });

    auto client = makeClient(admin_port);
    auto login = client.Post("/api/login", json{{"password", "admin"}}.dump(), "application/json");
    const std::string token = jsonBody(login)["token"].get<std::string>();

    const httplib::Headers headers{{"Authorization", authHeader(token)}};

    auto add = client.Post("/api/whitelist/add", headers, json{{"domain", "unit.example.com"}}.dump(), "application/json");
    REQUIRE(add);
    REQUIRE(add->status == 200);

    auto list = client.Get("/api/whitelist", headers);
    REQUIRE(list);
    REQUIRE(list->status == 200);

    auto list_body = jsonBody(list);
    REQUIRE(list_body["count"].get<int>() == 1);
    REQUIRE(std::find(list_body["domains"].begin(), list_body["domains"].end(), "unit.example.com") != list_body["domains"].end());

    auto remove = client.Post("/api/whitelist/remove", headers, json{{"domain", "unit.example.com"}}.dump(), "application/json");
    REQUIRE(remove);
    REQUIRE(remove->status == 200);

    auto list_after = client.Get("/api/whitelist", headers);
    REQUIRE(jsonBody(list_after)["count"].get<int>() == 0);
}

TEST_CASE("AdminController rejects invalid bearer token")
{
    resetSingletonState();

    constexpr uint16_t admin_port = 19123;
    AdminController& admin = AdminController::getInstance();
    ScopedServer server(admin_port, [&admin](httplib::Server& http_server) {
        admin.registerEndpoints(&http_server);
    });

    auto client = makeClient(admin_port);
    const httplib::Headers headers{{"Authorization", "Bearer invalid-token"}};

    auto result = client.Get("/api/whitelist", headers);
    REQUIRE(result);
    REQUIRE(result->status == 401);
}

TEST_CASE("AdminController reports cache stats and can remove cached urls")
{
    resetSingletonState();

    constexpr uint16_t admin_port = 19124;
    AdminController& admin = AdminController::getInstance();
    CacheManager& cache = CacheManager::getInstance();
    cache.cacheResponse("http://admin-cache.local", "cached", 200,
        std::map<std::string, std::string>{{"Content-Type", "text/plain"}});

    ScopedServer server(admin_port, [&admin](httplib::Server& http_server) {
        admin.registerEndpoints(&http_server);
    });

    auto client = makeClient(admin_port);
    auto login = client.Post("/api/login", json{{"password", "admin"}}.dump(), "application/json");
    const std::string token = jsonBody(login)["token"].get<std::string>();

    const httplib::Headers headers{{"Authorization", authHeader(token)}};

    auto stats = client.Get("/api/cache", headers);
    REQUIRE(stats);
    REQUIRE(stats->status == 200);

    auto stats_body = jsonBody(stats);
    REQUIRE(stats_body["cache_size"].get<int>() >= 1);
    REQUIRE(stats_body["ttl_seconds"].get<int>() > 0);
    REQUIRE(std::find(stats_body["cached_urls"].begin(), stats_body["cached_urls"].end(), "http://admin-cache.local") != stats_body["cached_urls"].end());

    auto remove = client.Post("/api/cache/remove", headers, json{{"url", "http://admin-cache.local"}}.dump(), "application/json");
    REQUIRE(remove);
    REQUIRE(remove->status == 200);
    REQUIRE_FALSE(CacheManager::getInstance().isCached("http://admin-cache.local"));
}

TEST_CASE("AdminController updates cache ttl settings")
{
    resetSingletonState();

    constexpr uint16_t admin_port = 19125;
    AdminController& admin = AdminController::getInstance();
    ScopedServer server(admin_port, [&admin](httplib::Server& http_server) {
        admin.registerEndpoints(&http_server);
    });

    auto client = makeClient(admin_port);
    auto login = client.Post("/api/login", json{{"password", "admin"}}.dump(), "application/json");
    const std::string token = jsonBody(login)["token"].get<std::string>();

    const httplib::Headers headers{{"Authorization", authHeader(token)}};

    auto update = client.Post("/api/settings/cache", headers, json{{"ttl_seconds", 90}}.dump(), "application/json");
    REQUIRE(update);
    REQUIRE(update->status == 200);
    REQUIRE(CacheManager::getInstance().getTTL() == 90);
}
