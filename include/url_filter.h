/*
 * UrlFilter - фильтр для проверки разрешенных доменов
 *
 * Отвечает за:
 *   - управление whitelist доменами
 *   - проверку разрешен ли доступ к целевому URL
 *   - извлечение доменного имени из URL
 */

#ifndef PROXY_URL_FILTER_H
#define PROXY_URL_FILTER_H

#include <string>
#include <unordered_set>
#include <vector>

/**
 * @class UrlFilter
 * @brief Фильтр для контроля доступа на основе whitelist доменов
 *
 * Реализует паттерн Strategy для фильтрации запросов.
 * Хранит список разрешенных доменов в памяти и проверяет
 * соответствие целевых URL этому списку.
 *
 * Также реализует паттерн Singleton для единственного экземпляра.
 */
class UrlFilter {
public:
    /**
     * @brief Получить единственный экземпляр UrlFilter (Singleton)
     */
    static UrlFilter& getInstance();

    // Удалить конструктор по умолчанию чтобы только getInstance() мог создавать
    UrlFilter() = default;
    ~UrlFilter() = default;

    /**
     * @brief Добавить домен в whitelist
     *
     * Домен сохраняется в нижнем регистре для
     * регистронезависимого сравнения.
     *
     * @param domain - доменное имя (например: example.com)
     *
     * Примеры:
     *   - addDomain("example.com")
     *   - addDomain("api.github.com")
     *   - addDomain("localhost:3000") // с портом
     */
    void addDomain(const std::string& domain);

    /**
     * @brief Удалить домен из whitelist
     *
     * @param domain - доменное имя
     */
    void removeDomain(const std::string& domain);

    /**
     * @brief Проверить, разрешен ли доступ к URL
     *
     * Метод:
     *   1. Парсит домен из URL
     *   2. Нормализует домен (нижний регистр)
     *   3. Проверяет наличие в whitelist
     *
     * @param url - полный URL (например: http://example.com/path)
     * @return true если домен в whitelist, false иначе
     *
     * Примеры:
     *   - isAllowed("http://example.com/path") → true если example.com добавлен
     *   - isAllowed("https://api.github.com/repos") → true если api.github.com добавлен
     *   - isAllowed("http://blocked.com") → false если blocked.com не в whitelist
     */
    bool isAllowed(const std::string& url) const;

    /**
     * @brief Получить количество доменов в whitelist
     *
     * @return количество добавленных доменов
     */
    size_t getWhitelistSize() const;

    /**
     * @brief Очистить whitelist
     */
    void clearWhitelist();

    /**
     * @brief Получить список всех доменов в whitelist
     *
     * @return вектор всех доменов
     */
    std::vector<std::string> getAllDomains() const;

private:
    // Запретить копирование и перемещение для Singleton
    UrlFilter(const UrlFilter&) = delete;
    UrlFilter& operator=(const UrlFilter&) = delete;
    UrlFilter(UrlFilter&&) = delete;
    UrlFilter& operator=(UrlFilter&&) = delete;

    // Хранилище whitelist доменов
    std::unordered_set<std::string> whitelist_domains;

    /**
     * @brief Извлечь доменное имя из URL
     *
     * Парсит URL и возвращает только доменную часть.
     *
     * @param url - полный URL
     * @return доменное имя в нижнем регистре или пустая строка если ошибка
     *
     * Примеры:
     *   - "http://example.com/path" → "example.com"
     *   - "https://api.github.com:443/v3" → "api.github.com"
     *   - "http://localhost:8080" → "localhost:8080"
     */
    std::string extractDomain(const std::string& url) const;

    /**
     * @brief Нормализовать доменное имя (перевести в нижний регистр)
     *
     * @param domain - исходный домен
     * @return нормализованный домен
     */
    std::string normalizeDomain(const std::string& domain) const;
};

#endif // PROXY_URL_FILTER_H
