/*
 * MemoryCacheStorage - реализация кеша в оперативной памяти
 *
 * Хранит кеш в виде unordered_map для O(1) доступа
 */

#ifndef PROXY_MEMORY_CACHE_STORAGE_H
#define PROXY_MEMORY_CACHE_STORAGE_H

#include <unordered_map>
#include <memory>
#include <string>
#include <vector>
#include "icache_storage.h"
#include "cache_entry.h"

/**
 * @class MemoryCacheStorage
 * @brief Хранилище кеша в памяти (RAM)
 *
 * Реализует интерфейс ICacheStorage, сохраняя записи в unordered_map.
 * Обеспечивает быстрый доступ O(1) к кешированным записям.
 *
 * Особенности:
 *   - Быстрый доступ
 *   - Данные теряются при перезагрузке сервера
 *   - Подходит для учебного прототипа
 */
class MemoryCacheStorage : public ICacheStorage {
public:
    MemoryCacheStorage() = default;
    ~MemoryCacheStorage() override = default;

    /**
     * @brief Сохранить запись в кеш (в памяти)
     */
    void save(const std::string& url, const std::shared_ptr<CacheEntry>& entry) override;

    /**
     * @brief Загрузить запись из кеша
     */
    std::shared_ptr<CacheEntry> get(const std::string& url) override;

    /**
     * @brief Проверить наличие запись в кеше (и что она не устарела)
     */
    bool exists(const std::string& url) override;

    /**
     * @brief Удалить запись из кеша
     */
    bool remove(const std::string& url) override;

    /**
     * @brief Очистить весь кеш
     */
    void clear() override;

    /**
     * @brief Получить количество записей в кеше
     */
    size_t getSize() override;

    /**
     * @brief Удалить все устаревшие записи
     */
    void removeExpired() override;

    /**
     * @brief Получить список всех URL в кеше
     */
    std::vector<std::string> getAllKeys() const;
    // Карта: URL → CacheEntry
    std::unordered_map<std::string, std::shared_ptr<CacheEntry>> cache;
};

#endif // PROXY_MEMORY_CACHE_STORAGE_H
