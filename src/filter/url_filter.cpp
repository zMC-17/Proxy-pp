/*
 * Реализация UrlFilter - фильтр для проверки разрешенных доменов
 */

#include "../../include/url_filter.h"
#include "logger.h"
#include <iostream>
#include <algorithm>
#include <regex>

/**
 * @brief Получить единственный экземпляр UrlFilter (Singleton)
 */
UrlFilter& UrlFilter::getInstance()
{
    static UrlFilter instance;
    return instance;
}

/**
 * @brief Нормализовать доменное имя (перевести в нижний регистр)
 */
std::string UrlFilter::normalizeDomain(const std::string& domain) const {
    std::string normalized = domain;
    std::transform(normalized.begin(), normalized.end(),
                  normalized.begin(), ::tolower);
    return normalized;
}

/**
 * @brief Извлечь доменное имя из URL
 *
 * Парсит URL и возвращает только доменную часть (с портом если указан).
 *
 * Примеры обработки:
 *   "http://example.com/path" → "example.com"
 *   "https://api.github.com:443/v3" → "api.github.com:443"
 *   "http://localhost:8080" → "localhost:8080"
 */
std::string UrlFilter::extractDomain(const std::string& url) const {
    try {
        // Найти начало доменной части (после "://" или ":///")
        size_t proto_end = url.find("://");
        if (proto_end == std::string::npos) {
            return "";
        }

        size_t domain_start = proto_end + 3;

        // Найти конец доменной части (first "/" или "?" или конец строки)
        size_t domain_end = url.find_first_of("/?", domain_start);
        if (domain_end == std::string::npos) {
            domain_end = url.length();
        }

        std::string domain = url.substr(domain_start, domain_end - domain_start);

        // Нормализовать (перевести в нижний регистр)
        return normalizeDomain(domain);
    } catch (const std::exception& e) {
        return "";
    }
}

/**
 * @brief Добавить домен в whitelist
 */
void UrlFilter::addDomain(const std::string& domain) {
    if (domain.empty()) {
        return;
    }

    std::string normalized = normalizeDomain(domain);

    if (whitelist_domains.count(normalized) > 0) {
        return;
    }

    whitelist_domains.insert(normalized);
}

/**
 * @brief Удалить домен из whitelist
 */
void UrlFilter::removeDomain(const std::string& domain) {
    if (domain.empty()) {
        return;
    }

    std::string normalized = normalizeDomain(domain);
    whitelist_domains.erase(normalized);
}

/**
 * @brief Проверить, разрешен ли доступ к URL
 */
bool UrlFilter::isAllowed(const std::string& url) const {
    // Если whitelist пуст, разрешаем все (режим без фильтрации)
    if (whitelist_domains.empty()) {
        return true;
    }

    // Извлечь домен из URL
    std::string domain = extractDomain(url);

    if (domain.empty()) {
        return false;
    }

    // Проверить наличие в whitelist
    return whitelist_domains.count(domain) > 0;
}

/**
 * @brief Получить количество доменов в whitelist
 */
size_t UrlFilter::getWhitelistSize() const {
    return whitelist_domains.size();
}

/**
 * @brief Очистить whitelist
 */
void UrlFilter::clearWhitelist() {
    whitelist_domains.clear();
}

/**
 * @brief Получить список всех доменов в whitelist
 */
std::vector<std::string> UrlFilter::getAllDomains() const {
    return std::vector<std::string>(whitelist_domains.begin(), whitelist_domains.end());
}
