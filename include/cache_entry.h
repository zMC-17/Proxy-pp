/*
 * CacheEntry - запись в кеше
 *
 * Представляет кешированный ответ с метаданными
 */

#ifndef PROXY_CACHE_ENTRY_H
#define PROXY_CACHE_ENTRY_H

#include <string>
#include <map>
#include <chrono>

/**
 * @class CacheEntry
 * @brief Запись в кеше с содержимым и метаданными
 *
 * Хранит:
 *   - url: адрес ресурса
 *   - content: HTML содержимое ответа
 *   - status_code: HTTP статус код (200, 404 и т.д.)
 *   - headers: HTTP заголовки ответа
 *   - timestamp: время кеширования для расчета TTL
 */
class CacheEntry {
public:
    /**
     * @brief Конструктор CacheEntry
     *
     * @param url - адрес ресурса
     * @param content - содержимое ответа
     * @param status_code - HTTP статус код
     * @param headers - карта HTTP заголовков
     */
    CacheEntry(const std::string& url,
               const std::string& content,
               int status_code,
               const std::map<std::string, std::string>& headers);

    /**
     * @brief Получить URL
     */
    const std::string& getUrl() const;

    /**
     * @brief Получить содержимое (HTML/текст)
     */
    const std::string& getContent() const;

    /**
     * @brief Получить HTTP статус код
     */
    int getStatusCode() const;

    /**
     * @brief Получить HTTP заголовки
     */
    const std::map<std::string, std::string>& getHeaders() const;

    /**
     * @brief Получить значение конкретного заголовка
     *
     * @param header_name - имя заголовка
     * @return значение заголовка или пустая строка если не найден
     */
    std::string getHeader(const std::string& header_name) const;

    /**
     * @brief Получить временную метку создания
     */
    std::chrono::system_clock::time_point getTimestamp() const;

    /**
     * @brief Проверить, истек ли срок жизни записи (TTL)
     *
     * @param ttl_seconds - время жизни в секундах
     * @return true если запись устарела, false если еще свежа
     */
    bool isExpired(int ttl_seconds) const;

private:
    std::string url;
    std::string content;
    int status_code;
    std::map<std::string, std::string> headers;
    std::chrono::system_clock::time_point timestamp;
};

#endif // PROXY_CACHE_ENTRY_H
