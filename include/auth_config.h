/**
 * @file auth_config.h
 * @brief Загрузчик конфигурации для административной аутентификации
 *
 * AuthConfig читает конфигурацию пароля администратора из файла config/admin.json
 * и предоставляет методы для проверки пароля по хешу SHA-256.
 */

#ifndef AUTH_CONFIG_H
#define AUTH_CONFIG_H

#include <string>
#include <filesystem>

namespace fs = std::filesystem;

/**
 * @class AuthConfig
 * @brief Singleton для управления конфигурацией административной аутентификации
 *
 * Обеспечивает:
 * - Загрузку конфига из config/admin.json
 * - Создание шаблона конфига если его нет
 * - Проверку пароля по SHA-256 хешу
 * - Thread-safe операции
 */
class AuthConfig
{
public:
    /**
     * @brief Получить единственный экземпляр AuthConfig (Singleton)
     */
    static AuthConfig& getInstance();

    /**
     * @brief Инициализировать конфиг (загрузить из файла)
     * @return true если успешно загружен, false если ошибка
     */
    bool initialize();

    /**
     * @brief Проверить пароль против хеша из конфига
     * @param password Пароль для проверки
     * @return true если пароль верный, false если нет
     */
    bool verifyPassword(const std::string& password) const;

    /**
     * @brief Получить путь к файлу конфига
     */
    static fs::path getConfigPath();

    /**
     * @brief Создать пример конфига если его нет
     */
    static bool createExampleConfig();

    /**
     * @brief Вычислить SHA-256 хеш пароля
     * @param password Пароль
     * @return Hex-строка хеша или пустая строка при ошибке
     */
    static std::string hashPassword(const std::string& password);

private:
    /**
     * @brief Приватный конструктор для Singleton
     */
    AuthConfig();

    // Запретить копирование
    AuthConfig(const AuthConfig&) = delete;
    AuthConfig& operator=(const AuthConfig&) = delete;

    /// Загруженный хеш пароля администратора
    std::string password_hash;

    /// Флаг инициализации
    bool initialized = false;
};

#endif // AUTH_CONFIG_H
