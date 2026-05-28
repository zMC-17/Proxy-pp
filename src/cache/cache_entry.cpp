/*
 * CacheEntry - реализация
 */

#include "cache_entry.h"
#include <iostream>

CacheEntry::CacheEntry(const std::string& url,
                       const std::string& content,
                       int status_code,
                       const std::map<std::string, std::string>& headers)
    : url(url),
      content(content),
      status_code(status_code),
      headers(headers),
      timestamp(std::chrono::system_clock::now())
{
}

const std::string& CacheEntry::getUrl() const {
    return url;
}

const std::string& CacheEntry::getContent() const {
    return content;
}

int CacheEntry::getStatusCode() const {
    return status_code;
}

const std::map<std::string, std::string>& CacheEntry::getHeaders() const {
    return headers;
}

std::string CacheEntry::getHeader(const std::string& header_name) const {
    auto it = headers.find(header_name);
    if (it != headers.end()) {
        return it->second;
    }
    return "";
}

std::chrono::system_clock::time_point CacheEntry::getTimestamp() const {
    return timestamp;
}

bool CacheEntry::isExpired(int ttl_seconds) const {
    auto now = std::chrono::system_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
        now - timestamp
    );
    return elapsed.count() > ttl_seconds;
}
