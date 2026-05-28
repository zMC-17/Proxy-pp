/**
 * @file admin_controller.cpp
 * @brief Реализация Admin API контроллера
 */

#include "admin_controller.h"
#include "auth_service.h"
#include "auth_config.h"
#include "logger.h"
#include "cache_manager.h"
#include "url_filter.h"
#include <sstream>

/**
 * @brief Получить единственный экземпляр AdminController (Singleton)
 */
AdminController& AdminController::getInstance()
{
    static AdminController instance;
    return instance;
}

/**
 * @brief Приватный конструктор для Singleton
 */
AdminController::AdminController()
{
}

/**
 * @brief Зарегистрировать все Admin API endpoints на сервере
 */
void AdminController::registerEndpoints(httplib::Server* server)
{
    if (!server) {
        return;
    }

    this->server = server;

    Logger& logger = Logger::getInstance();
    logger.info("Регистрация Admin API endpoints...");

    // OPTIONS /api/* - CORS preflight для всех API endpoints
    server->Options("/api/.*",
        [](const httplib::Request& /*req*/, httplib::Response& res) {
            res.set_header("Access-Control-Allow-Origin", "*");
            res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
            res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
            res.set_header("Access-Control-Max-Age", "86400");
            res.status = 200;
        }
    );

    // POST /api/login - Аутентификация (БЕЗ требования токена)
    server->Post("/api/login",
        [this](const httplib::Request& req, httplib::Response& res) {
            this->handleLogin(req, res);
        }
    );

    // GET /api/whitelist - Получить whitelist
    server->Get("/api/whitelist",
        [this](const httplib::Request& req, httplib::Response& res) {
            this->handleGetWhitelist(req, res);
        }
    );

    // POST /api/whitelist/add - Добавить домен
    server->Post("/api/whitelist/add",
        [this](const httplib::Request& req, httplib::Response& res) {
            this->handleAddWhitelist(req, res);
        }
    );

    // POST /api/whitelist/remove - Удалить домен
    server->Post("/api/whitelist/remove",
        [this](const httplib::Request& req, httplib::Response& res) {
            this->handleRemoveWhitelist(req, res);
        }
    );

    // POST /api/cache/clear - Очистить кеш
    server->Post("/api/cache/clear",
        [this](const httplib::Request& req, httplib::Response& res) {
            this->handleCacheClear(req, res);
        }
    );

    // GET /api/cache - Получить информацию о кеше
    server->Get("/api/cache",
        [this](const httplib::Request& req, httplib::Response& res) {
            this->handleGetCache(req, res);
        }
    );

    // POST /api/cache/remove - Удалить из кеша
    server->Post("/api/cache/remove",
        [this](const httplib::Request& req, httplib::Response& res) {
            this->handleCacheRemove(req, res);
        }
    );

    // GET /api/logs - Получить логи
    server->Get("/api/logs",
        [this](const httplib::Request& req, httplib::Response& res) {
            this->handleGetLogs(req, res);
        }
    );

    // POST /api/settings/cache - Изменить TTL кеша
    server->Post("/api/settings/cache",
        [this](const httplib::Request& req, httplib::Response& res) {
            this->handleCacheSettings(req, res);
        }
    );

    // Admin API endpoints registered
}

/**
 * @brief POST /api/login - Аутентификация пользователя
 */
void AdminController::handleLogin(const httplib::Request& req, httplib::Response& res)
{
    Logger& logger = Logger::getInstance();

    // Проверяем пустое тело
    if (req.body.empty()) {
        logger.warning("POST /api/login - пустое тело запроса");
        sendError(res, "Ошибка: требуется JSON тело с паролем", 400);
        return;
    }

    json body_json;
    if (!parseJSON(req.body, body_json)) {
        logger.warning("POST /api/login - ошибка парсинга JSON: " + req.body);
        sendError(res, "Ошибка: некорректный JSON формат", 400);
        return;
    }

    // Проверяем наличие поля пароля
    if (!body_json.contains("password")) {
        logger.warning("POST /api/login - отсутствует поле 'password'");
        sendError(res, "Ошибка: требуется поле 'password'", 400);
        return;
    }

    std::string password = body_json["password"].get<std::string>();
    logger.info("POST /api/login - получен пароль длиной " + std::to_string(password.length()) + " символов");

    // Проверяем пустой пароль
    if (password.empty()) {
        logger.warning("POST /api/login - пароль пуст");
        sendError(res, "Ошибка: пароль не может быть пустым", 400);
        return;
    }

    // Проверка пароля против хеша из конфига
    AuthConfig& auth_config = AuthConfig::getInstance();
    if (!auth_config.verifyPassword(password)) {
        logger.warning("POST /api/login - неверный пароль");
        sendError(res, "Ошибка: неверный пароль", 401);
        return;
    }

    // Генерируем новый токен
    AuthService& auth = AuthService::getInstance();
    std::string token = auth.generateToken();

    json response;
    response["status"] = "ok";
    response["message"] = "Успешная аутентификация";
    response["token"] = token;

    sendJSON(res, response);
}

/**
 * @brief GET /api/whitelist - Получить список разрешенных доменов
 */
void AdminController::handleGetWhitelist(const httplib::Request& req, httplib::Response& res)
{
    if (!validateBearerToken(req, res)) {
        return;
    }

    // Получить реальный список доменов из UrlFilter singleton
    UrlFilter& filter = UrlFilter::getInstance();
    std::vector<std::string> domains = filter.getAllDomains();

    json response;
    response["status"] = "ok";
    response["domains"] = domains;
    response["count"] = domains.size();
    response["message"] = "Список доменов whitelist получен";

    sendJSON(res, response);
}

/**
 * @brief POST /api/whitelist/add - Добавить домен в whitelist
 */
void AdminController::handleAddWhitelist(const httplib::Request& req, httplib::Response& res)
{
    Logger& logger = Logger::getInstance();

    if (!validateBearerToken(req, res)) {
        logger.warning("Неавторизованный доступ к POST /api/whitelist/add");
        return;
    }

    json body_json;
    if (!parseJSON(req.body, body_json)) {
        sendError(res, "Ошибка: некорректный JSON формат");
        return;
    }

    if (!body_json.contains("domain")) {
        sendError(res, "Ошибка: требуется поле 'domain'");
        return;
    }

    std::string domain = body_json["domain"].get<std::string>();

    if (domain.empty()) {
        sendError(res, "Ошибка: домен не может быть пустым");
        return;
    }

    // Добавить домен в реальный UrlFilter
    UrlFilter& filter = UrlFilter::getInstance();
    filter.addDomain(domain);

    json response;
    response["status"] = "ok";
    response["message"] = "Домен '" + domain + "' добавлен в whitelist";
    response["domain"] = domain;
    response["count"] = filter.getWhitelistSize();

    sendJSON(res, response);
}

/**
 * @brief POST /api/whitelist/remove - Удалить домен из whitelist
 */
void AdminController::handleRemoveWhitelist(const httplib::Request& req, httplib::Response& res)
{
    Logger& logger = Logger::getInstance();

    if (!validateBearerToken(req, res)) {
        logger.warning("Неавторизованный доступ к POST /api/whitelist/remove");
        return;
    }

    json body_json;
    if (!parseJSON(req.body, body_json)) {
        sendError(res, "Ошибка: некорректный JSON формат");
        return;
    }

    if (!body_json.contains("domain")) {
        sendError(res, "Ошибка: требуется поле 'domain'");
        return;
    }

    std::string domain = body_json["domain"].get<std::string>();

    if (domain.empty()) {
        sendError(res, "Ошибка: домен не может быть пустым");
        return;
    }

    // Удалить домен из реального UrlFilter
    UrlFilter& filter = UrlFilter::getInstance();
    filter.removeDomain(domain);

    json response;
    response["status"] = "ok";
    response["message"] = "Домен '" + domain + "' удален из whitelist";
    response["domain"] = domain;
    response["count"] = filter.getWhitelistSize();

    sendJSON(res, response);
}

/**
 * @brief POST /api/cache/clear - Очистить весь кеш
 */
void AdminController::handleCacheClear(const httplib::Request& req, httplib::Response& res)
{
    if (!validateBearerToken(req, res)) {
        return;
    }

    CacheManager& cache = CacheManager::getInstance();
    cache.clearCache();

    json response;
    response["status"] = "ok";
    response["message"] = "Кеш успешно очищен";

    sendJSON(res, response);
}

/**
 * @brief POST /api/cache/remove - Удалить конкретный URL из кеша
 */
void AdminController::handleCacheRemove(const httplib::Request& req, httplib::Response& res)
{
    if (!validateBearerToken(req, res)) {
        return;
    }

    json body_json;
    if (!parseJSON(req.body, body_json)) {
        sendError(res, "Ошибка: некорректный JSON формат");
        return;
    }

    if (!body_json.contains("url")) {
        sendError(res, "Ошибка: требуется поле 'url'");
        return;
    }

    std::string url = body_json["url"].get<std::string>();

    if (url.empty()) {
        sendError(res, "Ошибка: URL не может быть пустым");
        return;
    }

    CacheManager& cache = CacheManager::getInstance();
    cache.removeFromCache(url);

    json response;
    response["status"] = "ok";
    response["message"] = "URL '" + url + "' удален из кеша";
    response["url"] = url;

    sendJSON(res, response);
}

/**
 * @brief GET /api/cache - Получить статистику кеша
 */
void AdminController::handleGetCache(const httplib::Request& req, httplib::Response& res)
{
    Logger& logger = Logger::getInstance();

    if (!validateBearerToken(req, res)) {
        logger.warning("Неавторизованный доступ к GET /api/cache");
        return;
    }

    CacheManager& cache = CacheManager::getInstance();
    size_t cache_size = cache.getCacheSize();
    int ttl_seconds = cache.getTTL();
    std::vector<std::string> cached_urls = cache.getCachedUrls();

    json response;
    response["status"] = "ok";
    response["cache_size"] = cache_size;
    response["ttl_seconds"] = ttl_seconds;
    response["cached_urls"] = cached_urls;
    response["message"] = "Информация о кеше получена";

    sendJSON(res, response);
}

/**
 * @brief GET /api/logs - Получить логи
 */
void AdminController::handleGetLogs(const httplib::Request& req, httplib::Response& res)
{
    if (!validateBearerToken(req, res)) {
        return;
    }

    Logger& logger = Logger::getInstance();

    // Парсим query параметры
    size_t count = 50;  // По умолчанию последние 50 логов
    if (req.has_param("count")) {
        try {
            count = std::stoul(req.get_param_value("count"));
        } catch (...) {
            count = 50;
        }
    }

    auto logs = logger.getLastLogs(count);
    auto total_count = logger.getLogCount();

    json response;
    response["status"] = "ok";
    response["logs"] = json::array();
    response["total_count"] = total_count;
    response["returned_count"] = logs.size();

    // Преобразуем логи в JSON
    for (const auto& log_entry : logs) {
        json log_json;
        log_json["message"] = log_entry.message;

        // Преобразуем уровень логирования в строку
        std::string level_str;
        switch (log_entry.level) {
            case LogLevel::INFO:
                level_str = "INFO";
                break;
            case LogLevel::WARNING:
                level_str = "WARNING";
                break;
            case LogLevel::ERROR:
                level_str = "ERROR";
                break;
        }
        log_json["level"] = level_str;

        // Преобразуем timestamp в строку
        auto time_t_value = std::chrono::system_clock::to_time_t(log_entry.timestamp);
        std::stringstream time_ss;
        time_ss << std::put_time(std::localtime(&time_t_value), "%Y-%m-%d %H:%M:%S");
        log_json["timestamp"] = time_ss.str();

        response["logs"].push_back(log_json);
    }

    sendJSON(res, response);
}

/**
 * @brief POST /api/settings/cache - Изменить TTL кеша
 */
void AdminController::handleCacheSettings(const httplib::Request& req, httplib::Response& res)
{
    if (!validateBearerToken(req, res)) {
        return;
    }

    json body_json;
    if (!parseJSON(req.body, body_json)) {
        sendError(res, "Ошибка: некорректный JSON формат");
        return;
    }

    if (!body_json.contains("ttl_seconds")) {
        sendError(res, "Ошибка: требуется поле 'ttl_seconds'");
        return;
    }

    int ttl_seconds = body_json["ttl_seconds"].get<int>();

    if (ttl_seconds <= 0) {
        sendError(res, "Ошибка: TTL должен быть > 0");
        return;
    }

    CacheManager& cache = CacheManager::getInstance();
    cache.setTTL(ttl_seconds);

    json response;
    response["status"] = "ok";
    response["message"] = "TTL кеша изменен на " + std::to_string(ttl_seconds) + " секунд";
    response["ttl_seconds"] = ttl_seconds;

    sendJSON(res, response);
}

/**
 * @brief Проверить Bearer token в заголовке Authorization
 */
bool AdminController::validateBearerToken(const httplib::Request& req, httplib::Response& res)
{
    if (!req.has_header("Authorization")) {
        sendError(res, "Ошибка: требуется Authorization заголовок", 401);
        return false;
    }

    std::string auth_header = req.get_header_value("Authorization");

    // Проверяем формат "Bearer <token>"
    const std::string bearer_prefix = "Bearer ";
    if (auth_header.length() < bearer_prefix.length() ||
        auth_header.substr(0, bearer_prefix.length()) != bearer_prefix) {
        sendError(res, "Ошибка: неверный формат Authorization (используйте 'Bearer TOKEN')", 401);
        return false;
    }

    std::string token = auth_header.substr(bearer_prefix.length());

    if (token.empty()) {
        sendError(res, "Ошибка: токен не может быть пустым", 401);
        return false;
    }

    AuthService& auth = AuthService::getInstance();
    if (!auth.validateToken(token)) {
        sendError(res, "Ошибка: неверный или истекший токен", 401);
        return false;
    }

    return true;
}

/**
 * @brief Добавить CORS headers к ответу
 */
static void addCORSHeaders(httplib::Response& res)
{
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
    res.set_header("Access-Control-Max-Age", "86400");
}

/**
 * @brief Отправить JSON ответ
 */
void AdminController::sendJSON(httplib::Response& res, const json& json_data, int status_code)
{
    addCORSHeaders(res);
    res.set_header("Content-Type", "application/json; charset=utf-8");
    res.set_content(json_data.dump(2), "application/json");
    res.status = status_code;
}

/**
 * @brief Отправить ошибку JSON ответа
 */
void AdminController::sendError(httplib::Response& res, const std::string& message, int status_code)
{
    json error_json;
    error_json["status"] = "error";
    error_json["message"] = message;

    sendJSON(res, error_json, status_code);
}

/**
 * @brief Парсить JSON тело запроса
 */
bool AdminController::parseJSON(const std::string& body, json& out_json)
{
    try {
        out_json = json::parse(body);
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}
