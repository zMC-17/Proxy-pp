/*
 * CacheManager - реализация менеджера кеша (Singleton)
 */

#include "cache_manager.h"
#include "memory_cache_storage.h"
#include "logger.h"
#include <iostream>

// Инициализация Singleton
CacheManager& CacheManager::getInstance()
{
    static CacheManager instance;
    return instance;
}

CacheManager::CacheManager()
    : ttl_seconds(3600)  // По умолчанию 1 час
{
    // Создаем default storage (MemoryCacheStorage)
    storage = std::make_shared<MemoryCacheStorage>();
}

void CacheManager::setStorage(std::shared_ptr<ICacheStorage> new_storage)
{
    if (new_storage) {
        storage = new_storage;
    }
}

void CacheManager::cacheResponse(const std::string& url,
                                 const std::string& content,
                                 int status_code,
                                 const std::map<std::string, std::string>& headers)
{
    if (!url.empty() && storage) {
        auto entry = std::make_shared<CacheEntry>(url, content, status_code, headers);
        storage->save(url, entry);
        Logger::getInstance().info("Ответ сохранён в кеш: " + url);
    }
}

bool CacheManager::isCached(const std::string& url)
{
    Logger& logger = Logger::getInstance();
    if (!storage || url.empty()) {
        return false;
    }

    // Проверяем наличие в хранилище
    if (!storage->exists(url)) {
        return false;
    }

    // Проверяем TTL
    auto entry = storage->get(url);
    if (entry && entry->isExpired(ttl_seconds)) {
        logger.warning("Запись устарела (TTL истек): " + url);
        storage->remove(url);
        return false;
    }

    logger.info("Cache hit: " + url);
    return true;
}

std::shared_ptr<CacheEntry> CacheManager::getFromCache(const std::string& url)
{
    Logger& logger = Logger::getInstance();
    if (!storage || url.empty()) {
        return nullptr;
    }

    auto entry = storage->get(url);

    // Проверяем TTL при загрузке
    if (entry && entry->isExpired(ttl_seconds)) {
        logger.warning("Запись устарела при загрузке: " + url);
        storage->remove(url);
        return nullptr;
    }

    return entry;
}

bool CacheManager::removeFromCache(const std::string& url)
{
    if (!storage || url.empty()) {
        return false;
    }
    return storage->remove(url);
}

void CacheManager::clearCache()
{
    if (storage) {
        storage->clear();
        std::cout << "[CacheManager] ✅ Весь кеш очищен\n";
    }
}

size_t CacheManager::getCacheSize()
{
    if (!storage) {
        return 0;
    }
    return storage->getSize();
}

void CacheManager::setTTL(int ttl)
{
    if (ttl > 0) {
        ttl_seconds = ttl;
        std::cout << "[CacheManager] ✅ TTL установлен: " << ttl_seconds << " секунд\n";
    }
}

int CacheManager::getTTL() const
{
    return ttl_seconds;
}

std::vector<std::string> CacheManager::getCachedUrls() const
{
    if (!storage) {
        return std::vector<std::string>();
    }
    // Попытаемся приложить динамический cast на MemoryCacheStorage
    // Если это не MemoryCacheStorage, вернем пустой вектор
    auto memory_storage = dynamic_cast<MemoryCacheStorage*>(storage.get());
    if (memory_storage) {
        return memory_storage->getAllKeys();
    }
    return std::vector<std::string>();
}
