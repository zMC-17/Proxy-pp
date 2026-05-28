/**
 * @file auth_service.cpp
 * @brief Реализация сервиса аутентификации
 */

#include "auth_service.h"
#include "logger.h"
#include <random>
#include <iomanip>
#include <sstream>

/**
 * @brief Получить единственный экземпляр AuthService (Singleton)
 */
AuthService& AuthService::getInstance()
{
    static AuthService instance;
    return instance;
}

/**
 * @brief Приватный конструктор для Singleton
 */
AuthService::AuthService() : current_token("")
{
    Logger& logger = Logger::getInstance();
    logger.info("AuthService инициализирован (Singleton)");
}

/**
 * @brief Генерировать новый random токен (32 символа, hex)
 */
std::string AuthService::generateToken()
{
    Logger& logger = Logger::getInstance();

    // Генерируем 16 случайных байт
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 255);

    std::stringstream ss;
    ss << std::hex << std::setfill('0');

    for (int i = 0; i < 16; ++i) {
        ss << std::setw(2) << dis(gen);
    }

    std::string token = ss.str();

    {
        std::lock_guard<std::mutex> lock(mutex);
        current_token = token;
    }

    logger.info("Новый токен сгенерирован: " + token.substr(0, 8) + "...");

    return token;
}

/**
 * @brief Проверить валидность предоставленного токена
 */
bool AuthService::validateToken(const std::string& token) const
{
    if (token.empty()) {
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex);
    return token == current_token && !current_token.empty();
}

/**
 * @brief Установить новый активный токен
 */
void AuthService::setToken(const std::string& token)
{
    Logger& logger = Logger::getInstance();

    std::lock_guard<std::mutex> lock(mutex);
    current_token = token;

    if (!token.empty()) {
        logger.info("Токен установлен: " + token.substr(0, 8) + "...");
    } else {
        logger.info("Токен очищен");
    }
}

/**
 * @brief Получить текущий активный токен
 */
std::string AuthService::getToken() const
{
    std::lock_guard<std::mutex> lock(mutex);
    return current_token;
}

/**
 * @brief Очистить токен (выйти из аккаунта)
 */
void AuthService::clearToken()
{
    Logger& logger = Logger::getInstance();

    {
        std::lock_guard<std::mutex> lock(mutex);
        current_token.clear();
    }

    logger.info("Токен очищен - выход из Admin API");
}

/**
 * @brief Проверить, установлен ли токен
 */
bool AuthService::isAuthenticated() const
{
    std::lock_guard<std::mutex> lock(mutex);
    return !current_token.empty();
}
