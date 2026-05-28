/**
 * @file logger.h
 * @brief Простая система логирования для прокси-сервера
 *
 * Предоставляет:
 *   - Логирование с разными уровнями (INFO, WARNING, ERROR)
 *   - Хранение логов в памяти
 *   - Вывод в консоль
 *   - Singleton паттерн для глобального доступа
 *   - Временные метки для каждой записи
 */

#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <vector>
#include <chrono>
#include <memory>
#include <mutex>

/**
 * @brief Уровни логирования
 */
enum class LogLevel {
    INFO,      ///< Информационное сообщение
    WARNING,   ///< Предупреждение
    ERROR      ///< Ошибка
};

/**
 * @brief Структура для хранения одной записи лога
 */
struct LogEntry {
    /**
     * @brief Временная метка записи
     */
    std::chrono::system_clock::time_point timestamp;

    /**
     * @brief Уровень логирования
     */
    LogLevel level;

    /**
     * @brief Сообщение лога
     */
    std::string message;

    /**
     * @brief Конструктор LogEntry
     *
     * @param lvl Уровень логирования
     * @param msg Сообщение
     */
    LogEntry(LogLevel lvl, const std::string& msg)
        : timestamp(std::chrono::system_clock::now()),
          level(lvl),
          message(msg) {}

    /**
     * @brief Преобразование LogEntry в строку для вывода
     *
     * @return Отформатированная строка с временем, уровнем и сообщением
     */
    std::string toString() const;
};

/**
 * @brief Класс Logger - Singleton для управления логами
 *
 * Предоставляет централизованное логирование для всей системы.
 * Использует паттерн Singleton для гарантирования единственного экземпляра.
 *
 * Пример использования:
 * @code
 *   Logger& logger = Logger::getInstance();
 *   logger.info("Сервер запущен");
 *   logger.warning("Низкая память");
 *   logger.error("Ошибка соединения");
 *
 *   auto logs = logger.getLogs();
 *   for (const auto& entry : logs) {
 *       std::cout << entry.toString() << "\n";
 *   }
 * @endcode
 */
class Logger {
public:
    /**
     * @brief Получить единственный экземпляр Logger (Singleton)
     *
     * @return Ссылка на единственный экземпляр Logger
     */
    static Logger& getInstance();

    /**
     * @brief Логировать информационное сообщение
     *
     * @param message Сообщение для логирования
     */
    void info(const std::string& message);

    /**
     * @brief Логировать предупреждение
     *
     * @param message Сообщение для логирования
     */
    void warning(const std::string& message);

    /**
     * @brief Логировать ошибку
     *
     * @param message Сообщение для логирования
     */
    void error(const std::string& message);

    /**
     * @brief Получить все записи логов
     *
     * @return Вектор всех LogEntry записей
     */
    std::vector<LogEntry> getLogs() const;

    /**
     * @brief Получить количество записей логов
     *
     * @return Количество логов в хранилище
     */
    size_t getLogCount() const;

    /**
     * @brief Очистить все логи
     */
    void clearLogs();

    /**
     * @brief Получить последние N логов
     *
     * @param count Количество логов для возврата
     * @return Вектор последних N LogEntry записей
     */
    std::vector<LogEntry> getLastLogs(size_t count) const;

    /**
     * @brief Установить максимальное количество хранимых логов
     *
     * Когда количество логов превышает это значение,
     * самые старые логи удаляются.
     *
     * @param maxCount Максимальное количество логов
     */
    void setMaxLogCount(size_t maxCount);

    /**
     * @brief Установить минимальный уровень логирования
     * Сообщения с уровнем ниже заданного будут игнорироваться.
     */
    void setLevel(LogLevel level);

private:
    /**
     * @brief Приватный конструктор (Singleton паттерн)
     */
    Logger();

    /**
     * @brief Удалённый конструктор копирования
     */
    Logger(const Logger&) = delete;

    /**
     * @brief Удалённый оператор присваивания
     */
    Logger& operator=(const Logger&) = delete;

    /**
     * @brief Приватный метод для добавления записи в логи
     *
     * @param entry LogEntry для добавления
     */
    void addLogEntry(const LogEntry& entry);

    /**
     * @brief Конвертировать LogLevel в строку
     *
     * @param level Уровень логирования
     * @return Строковое представление уровня
     */
    static std::string levelToString(LogLevel level);

    /**
     * @brief Получить цветовой код ANSI для уровня логирования
     *
     * @param level Уровень логирования
     * @return ANSI цветовой код для консоли
     */
    static std::string getLevelColor(LogLevel level);

    /**
     * @brief Вектор для хранения всех записей логов
     */
    std::vector<LogEntry> logs;

    /**
     * @brief Максимальное количество хранимых логов
     */
    size_t max_log_count;

    /**
     * @brief Текущий минимальный уровень логирования
     */
    LogLevel current_level;

    /**
     * @brief Мьютекс для потокобезопасности
     */
    mutable std::mutex mutex;
};

#endif // LOGGER_H
