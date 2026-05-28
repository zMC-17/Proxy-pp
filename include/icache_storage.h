/*
 * ICacheStorage - интерфейс для хранилища кеша
 *
 * Позволяет реализовать различные стратегии хранения кеша:
 * - MemoryCacheStorage (в памяти)
 * - FileCacheStorage (в файлах)
 * - DatabaseCacheStorage (в БД)
 */

#ifndef PROXY_ICACHE_STORAGE_H
#define PROXY_ICACHE_STORAGE_H

#include <string>
#include <memory>
#include "cache_entry.h"

/**
 * @interface ICacheStorage
 * @brief Интерфейс для работы с кешем
 *
 * Определяет методы для сохранения, загрузки, удаления и очистки кеша.
 * Различные реализации могут использовать разные способы хранения.
 */
class ICacheStorage {
public:
    virtual ~ICacheStorage() = default;

    /**
     * @brief Сохранить запись в кеш
     *
     * @param url - адрес ресурса
     * @param entry - кешированная запись
     */
    virtual void save(const std::string& url, const std::shared_ptr<CacheEntry>& entry) = 0;

    /**
     * @brief Загрузить запись из кеша
     *
     * @param url - адрес ресурса
     * @return указатель на CacheEntry если найдена, nullptr если не найдена
     */
    virtual std::shared_ptr<CacheEntry> get(const std::string& url) = 0;

    /**
     * @brief Проверить наличие записи в кеше
     *
     * @param url - адрес ресурса
     * @return true если запись есть и не устарела, false иначе
     */
    virtual bool exists(const std::string& url) = 0;

    /**
     * @brief Удалить запись из кеша
     *
     * @param url - адрес ресурса
     * @return true если запись удалена, false если не найдена
     */
    virtual bool remove(const std::string& url) = 0;

    /**
     * @brief Очистить весь кеш
     */
    virtual void clear() = 0;

    /**
     * @brief Получить количество записей в кеше
     *
     * @return число записей
     */
    virtual size_t getSize() = 0;

    /**
     * @brief Удалить устаревшие записи (TTL истек)
     */
    virtual void removeExpired() = 0;
};

#endif // PROXY_ICACHE_STORAGE_H
