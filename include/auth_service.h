/**
 * @file auth_service.h
 * @brief Сервис аутентификации с token-based авторизацией
 *
 * AuthService предоставляет простую token-based аутентификацию для Admin API.
 * Токены хранятся в памяти и используются для защиты админских endpoints.
 */

#ifndef AUTH_SERVICE_H
#define AUTH_SERVICE_H

#include <string>
#include <mutex>
#include <memory>

/**
 * @class AuthService
 * @brief Singleton сервис для управления аутентификацией
 *
 * Обеспечивает:
 * - Генерацию случайных токенов
 * - Валидацию токенов
 * - Хранение активного токена в памяти
 * - Thread-safe операции с mutex
 */
class AuthService
{
public:
    /**
     * @brief Получить единственный экземпляр AuthService (Singleton)
     */
    static AuthService& getInstance();

    /**
     * @brief Генерировать новый random токен (32 символа, hex)
     * @return Новый сгенерированный токен
     */
    std::string generateToken();

    /**
     * @brief Проверить валидность предоставленного токена
     * @param token Токен для проверки
     * @return true если токен корректный, false если нет
     */
    bool validateToken(const std::string& token) const;

    /**
     * @brief Установить новый активный токен
     * @param token Новый токен для установки
     */
    void setToken(const std::string& token);

    /**
     * @brief Получить текущий активный токен
     * @return Текущий токен или пустая строка если не установлен
     */
    std::string getToken() const;

    /**
     * @brief Очистить токен (выйти из аккаунта)
     */
    void clearToken();

    /**
     * @brief Проверить, установлен ли токен
     * @return true если токен установлен, false если нет
     */
    bool isAuthenticated() const;

private:
    /**
     * @brief Приватный конструктор для Singleton
     */
    AuthService();

    // Запретить копирование
    AuthService(const AuthService&) = delete;
    AuthService& operator=(const AuthService&) = delete;

    /// Текущий активный токен
    std::string current_token;

    /// Mutex для thread-safe операций
    mutable std::mutex mutex;
};

#endif // AUTH_SERVICE_H
