/*
 * CacheManager - менеджер для управления кешем
 *
 * Реализует паттерн Singleton для обеспечения единственного экземпляра.
 * Работает через интерфейс ICacheStorage для гибкости.
 */

#ifndef PROXY_CACHE_MANAGER_H
#define PROXY_CACHE_MANAGER_H

#include <memory>
#include <string>
#include <map>
#include <vector>
#include "icache_storage.h"
#include "cache_entry.h"

/**
 * @class CacheManager
 * @brief Менеджер для работы с кешем
 *
 * Реализует паттерн Singleton - в системе есть только один экземпляр.
 * Обеспечивает централизованное управление кешем для всей системы.
 *
 * Возможности:
 *   - Сохранение и загрузка кешированных ответов
 *   - Проверка наличия записи в кеше
 *   - Удаление записей и очистка кеша
 *   - Поддержка TTL для автоматического истечения
 */
class CacheManager {
public:
    /**
     * @brief Получить единственный экземпляр CacheManager (Singleton)
     *
     * @return статический экземпляр CacheManager
     */
    static CacheManager& getInstance();

    /**
     * @brief Установить реализацию хранилища кеша
     *
     * @param storage - указатель на реализацию ICacheStorage
     *
     * Примеры:
     *   - MemoryCacheStorage - в памяти
     *   - FileCacheStorage - в файлах (для будущих версий)
     *   - DatabaseCacheStorage - в БД (для будущих версий)
     */
    void setStorage(std::shared_ptr<ICacheStorage> storage);

    /**
     * @brief Сохранить ответ в кеш
     *
     * @param url - адрес ресурса
     * @param content - HTML/текстовое содержимое
     * @param status_code - HTTP статус код
     * @param headers - HTTP заголовки ответа
     */
    void cacheResponse(const std::string& url,
                      const std::string& content,
                      int status_code,
                      const std::map<std::string, std::string>& headers);

    /**
     * @brief Проверить наличие записи в кеше
     *
     * @param url - адрес ресурса
     * @return true если запись в кеше и не устарела, false иначе
     */
    bool isCached(const std::string& url);

    /**
     * @brief Загрузить запись из кеша
     *
     * @param url - адрес ресурса
     * @return указатель на CacheEntry если найдена, nullptr иначе
     */
    std::shared_ptr<CacheEntry> getFromCache(const std::string& url);

    /**
     * @brief Удалить запись из кеша по URL
     *
     * @param url - адрес ресурса
     * @return true если удалена, false если не найдена
     */
    bool removeFromCache(const std::string& url);

    /**
     * @brief Очистить весь кеш
     */
    void clearCache();

    /**
     * @brief Получить количество записей в кеше
     *
     * @return число записей
     */
    size_t getCacheSize();

    /**
     * @brief Установить время жизни кеша (TTL) в секундах
     *
     * @param ttl - TTL в секундах (по умолчанию 3600 = 1 час)
     */
    void setTTL(int ttl);

    /**
     * @brief Получить текущее значение TTL
     */
    int getTTL() const;

    /**
     * @brief Получить список всех кешированных URL
     *
     * @return вектор с URL всех кешированных записей
     */
    std::vector<std::string> getCachedUrls() const;

private:
    /**
     * Приватный конструктор для Singleton
     */
    CacheManager();

    // Запретить копирование и перемещение
    CacheManager(const CacheManager&) = delete;
    CacheManager& operator=(const CacheManager&) = delete;
    CacheManager(CacheManager&&) = delete;
    CacheManager& operator=(CacheManager&&) = delete;

private:
    std::shared_ptr<ICacheStorage> storage;
    int ttl_seconds;  // Время жизни записи в секундах (по умолчанию 1 час)
};

#endif // PROXY_CACHE_MANAGER_H
