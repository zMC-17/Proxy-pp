/**
 * @file auth_config.cpp
 * @brief Реализация загрузчика конфигурации административной аутентификации
 */

#include "auth_config.h"
#include "logger.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <nlohmann/json.hpp>
#include <openssl/evp.h>
#include <iomanip>

using json = nlohmann::json;

/**
 * @brief Получить единственный экземпляр AuthConfig (Singleton)
 */
AuthConfig& AuthConfig::getInstance()
{
    static AuthConfig instance;
    return instance;
}

/**
 * @brief Приватный конструктор для Singleton
 */
AuthConfig::AuthConfig() : password_hash(""), initialized(false)
{
}

/**
 * @brief Получить путь к файлу конфига
 */
fs::path AuthConfig::getConfigPath()
{
    // Сначала пытаемся найти конфиг в текущем каталоге
    fs::path cwd = fs::current_path();
    fs::path config_file = cwd / "config" / "admin.json";

    if (fs::exists(config_file)) {
        return config_file;
    }

    // Если сервер запущен из build/, ищем в родительской папке
    fs::path parent_config = cwd.parent_path() / "config" / "admin.json";
    if (fs::exists(parent_config)) {
        return parent_config;
    }

    // По умолчанию возвращаем путь в текущей директории
    return config_file;
}

/**
 * @brief Создать пример конфига если его нет
 */
bool AuthConfig::createExampleConfig()
{
    fs::path cwd = fs::current_path();

    // Определяем директорию конфига
    fs::path config_dir = cwd / "config";

    // Если запущены из build/, ищем конфиг в родительской папке
    if (!fs::exists(config_dir) && fs::exists(cwd.parent_path() / "config")) {
        config_dir = cwd.parent_path() / "config";
    }

    fs::path config_file = config_dir / "admin.json";
    fs::path example_file = config_dir / "admin.json.example";

    // Создать директорию если её нет
    if (!fs::exists(config_dir)) {
        try {
            fs::create_directories(config_dir);
        } catch (...) {
            return false;
        }
    }

    // Если пример не существует, создать его
    if (!fs::exists(example_file)) {
        try {
            std::ofstream out(example_file);
            // SHA-256 хеш пароля "admin"
            out << "{\n";
            out << "  \"admin\": {\n";
            out << "    \"password_hash\": \"8c6976e5b5410415bde908bd4dee15dfb167a9c873fc4bb8a81f6f2ab448a918\"\n";
            out << "  }\n";
            out << "}\n";
            out.close();
        } catch (...) {
            return false;
        }
    }

    // Если основной конфиг не существует, вывести инструкции
    if (!fs::exists(config_file)) {
        std::cerr << "\n❌ Файл конфигурации не найден: " << config_file << "\n\n";
        std::cerr << "📝 Инструкции по инициализации:\n\n";
        std::cerr << "1. Сгенерируйте SHA-256 хеш вашего пароля:\n";
        std::cerr << "   echo -n \"yourpassword\" | openssl dgst -sha256 -hex\n\n";
        std::cerr << "2. Скопируйте хеш и создайте файл " << config_file << ":\n\n";
        std::cerr << "   {\n";
        std::cerr << "     \"admin\": {\n";
        std::cerr << "       \"password_hash\": \"СКОПИРУЙТЕ_ХЕШ_ЗДЕСЬ\"\n";
        std::cerr << "     }\n";
        std::cerr << "   }\n\n";
        std::cerr << "3. Перезапустите сервер.\n\n";
        std::cerr << "📌 Примечание: для пароля 'admin' хеш: 8c6976e5b5410415bde908bd4dee15dfb167a9c873fc4bb8a81f6f2ab448a918\n\n";
        return false;
    }

    return true;
}

/**
 * @brief Вычислить SHA-256 хеш пароля
 */
std::string AuthConfig::hashPassword(const std::string& password)
{
    EVP_MD_CTX* mdctx = EVP_MD_CTX_new();
    const EVP_MD* md = EVP_sha256();
    unsigned char md_value[EVP_MAX_MD_SIZE];
    unsigned int md_len = 0;

    EVP_DigestInit_ex(mdctx, md, nullptr);
    EVP_DigestUpdate(mdctx, password.c_str(), password.length());
    EVP_DigestFinal_ex(mdctx, md_value, &md_len);
    EVP_MD_CTX_free(mdctx);

    // Преобразуем в hex строку
    std::stringstream ss;
    for (unsigned int i = 0; i < md_len; ++i) {
        ss << std::hex << std::setw(2) << std::setfill('0') << (int)md_value[i];
    }

    return ss.str();
}

/**
 * @brief Инициализировать конфиг (загрузить из файла)
 */
bool AuthConfig::initialize()
{
    Logger& logger = Logger::getInstance();

    // Проверить и создать пример конфига если его нет
    if (!createExampleConfig()) {
        logger.error("Не удалось создать пример конфига");
        return false;
    }

    fs::path config_file = getConfigPath();

    // Если основной конфиг не существует, это критическая ошибка
    if (!fs::exists(config_file)) {
        logger.error("Файл конфига не найден: " + config_file.string());
        return false;
    }

    try {
        std::ifstream config_stream(config_file);
        json config_json;
        config_stream >> config_json;

        // Проверить структуру JSON
        if (!config_json.contains("admin")) {
            logger.error("Конфиг не содержит секцию 'admin'");
            return false;
        }

        auto admin_config = config_json["admin"];
        if (!admin_config.contains("password_hash")) {
            logger.error("Конфиг не содержит 'password_hash'");
            return false;
        }

        password_hash = admin_config["password_hash"].get<std::string>();

        if (password_hash.empty()) {
            logger.error("password_hash пуст");
            return false;
        }

        initialized = true;
        logger.info("✅ Конфиг администратора загружен успешно");
        return true;

    } catch (const std::exception& e) {
        logger.error("Ошибка при загрузке конфига: " + std::string(e.what()));
        return false;
    }
}

/**
 * @brief Проверить пароль против хеша из конфига
 */
bool AuthConfig::verifyPassword(const std::string& password) const
{
    if (!initialized || password_hash.empty()) {
        return false;
    }

    std::string input_hash = hashPassword(password);
    return input_hash == password_hash;
}
