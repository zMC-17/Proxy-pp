/**
 * @file admin_controller.h
 * @brief Admin API контроллер для управления proxy server
 *
 * AdminController обеспечивает HTTP endpoints для:
 * - Управления whitelist доменов
 * - Управления кешем
 * - Просмотра логов
 * - Настройки кеша
 * - Аутентификации
 *
 * Все endpoints требуют Bearer токен (кроме /api/login)
 */

#ifndef ADMIN_CONTROLLER_H
#define ADMIN_CONTROLLER_H

#include <memory>
#include <functional>
#include <httplib.h>
#include <nlohmann/json.hpp>

// Forward declarations
class UrlFilter;
class CacheManager;

using json = nlohmann::json;

/**
 * @class AdminController
 * @brief Singleton контроллер для Admin API endpoints
 *
 * Обеспечивает:
 * - Управление whitelist доменов (add, remove, list)
 * - Управление кешем (clear, remove)
 * - Просмотр логов
 * - Настройка TTL кеша
 * - Аутентификацию через POST /api/login
 */
class AdminController
{
public:
    /**
     * @brief Получить единственный экземпляр AdminController (Singleton)
     */
    static AdminController& getInstance();

    /**
     * @brief Зарегистрировать все Admin API endpoints на сервере
     * @param server Указатель на httplib::Server
     */
    void registerEndpoints(httplib::Server* server);

private:
    /**
     * @brief Приватный конструктор для Singleton
     */
    AdminController();

    // Запретить копирование
    AdminController(const AdminController&) = delete;
    AdminController& operator=(const AdminController&) = delete;

    // ====================================================================
    // Endpoint handlers (HTTP handlers)
    // ====================================================================

    /**
     * @brief POST /api/login - Аутентификация пользователя
     * Требует JSON: { "password": "admin" }
     * Возвращает: { "status": "ok", "token": "..." } или { "status": "error", "message": "..." }
     */
    void handleLogin(const httplib::Request& req, httplib::Response& res);

    /**
     * @brief GET /api/whitelist - Получить список разрешенных доменов
     * Требует: Bearer token в Authorization заголовке
     * Возвращает: { "status": "ok", "domains": [...], "count": N }
     */
    void handleGetWhitelist(const httplib::Request& req, httplib::Response& res);

    /**
     * @brief POST /api/whitelist/add - Добавить домен в whitelist
     * Требует: Bearer token в Authorization заголовке
     * JSON: { "domain": "example.com" }
     * Возвращает: { "status": "ok", "message": "..." }
     */
    void handleAddWhitelist(const httplib::Request& req, httplib::Response& res);

    /**
     * @brief POST /api/whitelist/remove - Удалить домен из whitelist
     * Требует: Bearer token в Authorization заголовке
     * JSON: { "domain": "example.com" }
     * Возвращает: { "status": "ok", "message": "..." }
     */
    void handleRemoveWhitelist(const httplib::Request& req, httplib::Response& res);

    /**
     * @brief POST /api/cache/clear - Очистить весь кеш
     * Требует: Bearer token в Authorization заголовке
     * Возвращает: { "status": "ok", "message": "..." }
     */
    void handleCacheClear(const httplib::Request& req, httplib::Response& res);

    /**
     * @brief POST /api/cache/remove - Удалить конкретный URL из кеша
     * Требует: Bearer token в Authorization заголовке
     * JSON: { "url": "http://example.com" }
     * Возвращает: { "status": "ok", "message": "..." }
     */
    void handleCacheRemove(const httplib::Request& req, httplib::Response& res);

    /**
     * @brief GET /api/cache - Получить статистику кеша и список закешированных URL
     * Требует: Bearer token в Authorization заголовке
     * Возвращает: { "status": "ok", "cache_info": {...}, "cache_size": N, "ttl_seconds": N }
     */
    void handleGetCache(const httplib::Request& req, httplib::Response& res);

    /**
     * @brief GET /api/logs - Получить логи
     * Требует: Bearer token в Authorization заголовке
     * Query params: ?count=50&level=INFO (опционально)
     * Возвращает: { "status": "ok", "logs": [...], "total_count": N }
     */
    void handleGetLogs(const httplib::Request& req, httplib::Response& res);

    /**
     * @brief POST /api/settings/cache - Изменить TTL кеша
     * Требует: Bearer token в Authorization заголовке
     * JSON: { "ttl_seconds": 3600 }
     * Возвращает: { "status": "ok", "message": "...", "ttl_seconds": N }
     */
    void handleCacheSettings(const httplib::Request& req, httplib::Response& res);

    // ====================================================================
    // Helper methods
    // ====================================================================

    /**
     * @brief Проверить Bearer token в заголовке Authorization
     * @param req HTTP запрос
     * @param res HTTP ответ (заполняется если ошибка)
     * @return true если токен валиден, false если нет
     */
    bool validateBearerToken(const httplib::Request& req, httplib::Response& res);

    /**
     * @brief Отправить JSON ответ
     * @param res HTTP ответ
     * @param json_data JSON данные для отправки
     * @param status_code HTTP статус код (по умолчанию 200)
     */
    void sendJSON(httplib::Response& res, const json& json_data, int status_code = 200);

    /**
     * @brief Отправить ошибку JSON ответа
     * @param res HTTP ответ
     * @param message Текст ошибки
     * @param status_code HTTP статус код (по умолчанию 400)
     */
    void sendError(httplib::Response& res, const std::string& message, int status_code = 400);

    /**
     * @brief Парсить JSON тело запроса
     * @param body Тело HTTP запроса
     * @param out_json Выходной JSON объект
     * @return true если парсинг успешный, false если ошибка
     */
    bool parseJSON(const std::string& body, json& out_json);

    /// Указатель на сервер (устанавливается в registerEndpoints)
    httplib::Server* server = nullptr;
};

#endif // ADMIN_CONTROLLER_H
