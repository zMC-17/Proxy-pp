/**
 * @file logger.cpp
 * @brief Реализация системы логирования
 */

#include "logger.h"
#include <iostream>
#include <iomanip>
#include <sstream>

/**
 * @brief Преобразование LogEntry в строку для вывода
 */
std::string LogEntry::toString() const
{
    // Конвертируем time_point в time_t для форматирования
    auto time_t_value = std::chrono::system_clock::to_time_t(timestamp);
    auto tm_info = std::localtime(&time_t_value);

    // Форматируем дату и время
    std::stringstream ss;
    ss << std::put_time(tm_info, "%Y-%m-%d %H:%M:%S");
    std::string time_str = ss.str();

    // Преобразуем уровень в строку
    std::string level_str;
    switch (level) {
        case LogLevel::INFO:
            level_str = "INFO";
            break;
        case LogLevel::WARNING:
            level_str = "WARNING";
            break;
        case LogLevel::ERROR:
            level_str = "ERROR";
            break;
    }

    // Формируем итоговую строку
    std::stringstream result;
    result << "[" << time_str << "] "
           << "[" << level_str << "] "
           << message;

    return result.str();
}

/**
 * @brief Получить единственный экземпляр Logger (Singleton)
 */
Logger& Logger::getInstance()
{
    static Logger instance;
    return instance;
}

/**
 * @brief Приватный конструктор Logger
 */
Logger::Logger() : max_log_count(10000)
{
    // Инициализируем логгер
    std::cout << "[Logger] ✅ Logger инициализирован (Singleton)\n";
    // По умолчанию логируем все уровни
    current_level = LogLevel::INFO;
}

/**
 * @brief Логировать информационное сообщение
 */
void Logger::info(const std::string& message)
{
    if (static_cast<int>(LogLevel::INFO) < static_cast<int>(current_level)) {
        return;
    }
    LogEntry entry(LogLevel::INFO, message);
    addLogEntry(entry);
}

/**
 * @brief Логировать предупреждение
 */
void Logger::warning(const std::string& message)
{
    if (static_cast<int>(LogLevel::WARNING) < static_cast<int>(current_level)) {
        return;
    }
    LogEntry entry(LogLevel::WARNING, message);
    addLogEntry(entry);
}

/**
 * @brief Логировать ошибку
 */
void Logger::error(const std::string& message)
{
    if (static_cast<int>(LogLevel::ERROR) < static_cast<int>(current_level)) {
        return;
    }
    LogEntry entry(LogLevel::ERROR, message);
    addLogEntry(entry);
}

void Logger::setLevel(LogLevel level)
{
    std::lock_guard<std::mutex> lock(mutex);
    current_level = level;
}

/**
 * @brief Получить все записи логов
 */
std::vector<LogEntry> Logger::getLogs() const
{
    std::lock_guard<std::mutex> lock(mutex);
    return logs;
}

/**
 * @brief Получить количество записей логов
 */
size_t Logger::getLogCount() const
{
    std::lock_guard<std::mutex> lock(mutex);
    return logs.size();
}

/**
 * @brief Очистить все логи
 */
void Logger::clearLogs()
{
    std::lock_guard<std::mutex> lock(mutex);
    logs.clear();
}

/**
 * @brief Получить последние N логов
 */
std::vector<LogEntry> Logger::getLastLogs(size_t count) const
{
    std::lock_guard<std::mutex> lock(mutex);

    if (logs.empty() || count == 0) {
        return std::vector<LogEntry>();
    }

    size_t start_idx = logs.size() > count ? logs.size() - count : 0;
    return std::vector<LogEntry>(logs.begin() + start_idx, logs.end());
}

/**
 * @brief Установить максимальное количество хранимых логов
 */
void Logger::setMaxLogCount(size_t maxCount)
{
    std::lock_guard<std::mutex> lock(mutex);
    max_log_count = maxCount;

    // Если текущее количество логов больше нового максимума,
    // удаляем самые старые логи
    if (logs.size() > max_log_count) {
        size_t excess = logs.size() - max_log_count;
        logs.erase(logs.begin(), logs.begin() + excess);
    }
}

/**
 * @brief Приватный метод для добавления записи в логи
 */
void Logger::addLogEntry(const LogEntry& entry)
{
    {
        std::lock_guard<std::mutex> lock(mutex);

        // Добавляем запись в хранилище
        logs.push_back(entry);

        // Если превышено максимальное количество, удаляем самую старую запись
        if (logs.size() > max_log_count) {
            logs.erase(logs.begin());
        }
    }

    // Выводим в консоль с цветными кодами
    std::string level_str;
    std::string color;

    switch (entry.level) {
        case LogLevel::INFO:
            level_str = "ℹ️  INFO";
            color = "\033[36m";  // Cyan
            break;
        case LogLevel::WARNING:
            level_str = "⚠️  WARNING";
            color = "\033[33m";  // Yellow
            break;
        case LogLevel::ERROR:
            level_str = "❌ ERROR";
            color = "\033[31m";  // Red
            break;
    }

    std::string reset = "\033[0m";  // Reset color

    // Выводим лог в консоль
    std::cout << color << "[" << level_str << "] " << entry.message << reset << "\n";
}

/**
 * @brief Конвертировать LogLevel в строку
 */
std::string Logger::levelToString(LogLevel level)
{
    switch (level) {
        case LogLevel::INFO:
            return "INFO";
        case LogLevel::WARNING:
            return "WARNING";
        case LogLevel::ERROR:
            return "ERROR";
        default:
            return "UNKNOWN";
    }
}

/**
 * @brief Получить цветовой код ANSI для уровня логирования
 */
std::string Logger::getLevelColor(LogLevel level)
{
    switch (level) {
        case LogLevel::INFO:
            return "\033[36m";   // Cyan
        case LogLevel::WARNING:
            return "\033[33m";   // Yellow
        case LogLevel::ERROR:
            return "\033[31m";   // Red
        default:
            return "\033[0m";    // Reset
    }
}
