/*
 * MemoryCacheStorage - реализация хранилища в памяти
 */

#include "memory_cache_storage.h"
#include "logger.h"
#include <iostream>

void MemoryCacheStorage::save(const std::string& url,
                               const std::shared_ptr<CacheEntry>& entry)
{
    if (!url.empty() && entry) {
        cache[url] = entry;
        Logger::getInstance().info("MemoryCacheStorage: save " + url);
    }
}

std::shared_ptr<CacheEntry> MemoryCacheStorage::get(const std::string& url)
{
    auto it = cache.find(url);
    if (it != cache.end()) {
        return it->second;
    }
    return nullptr;
}

bool MemoryCacheStorage::exists(const std::string& url)
{
    return cache.find(url) != cache.end();
}

bool MemoryCacheStorage::remove(const std::string& url)
{
    auto it = cache.find(url);
    if (it != cache.end()) {
        cache.erase(it);
        return true;
    }
    return false;
}

void MemoryCacheStorage::clear()
{
    cache.clear();
}

size_t MemoryCacheStorage::getSize()
{
    return cache.size();
}

void MemoryCacheStorage::removeExpired()
{
    // Для MemoryCacheStorage расчет TTL делается в CacheManager
    // Здесь мы просто перебираем и удаляем устаревшие записи
    // Реальная логика будет в CacheManager::removeExpired()
}

std::vector<std::string> MemoryCacheStorage::getAllKeys() const
{
    std::vector<std::string> keys;
    for (const auto& pair : cache) {
        keys.push_back(pair.first);
    }
    return keys;
}
