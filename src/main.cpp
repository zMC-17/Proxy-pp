/*
 * Proxy++ - Минималистичный HTTP/HTTPS прокси-сервер на C++17
 *
 * Возможности:
 *   - HTTP и HTTPS поддержка (с использованием OpenSSL)
 *   - GET /health - проверка здоровья сервера (JSON)
 *   - GET /proxy?url=<target_url> - прокси функциональность
 *   - Фильтрация доменов - белый список (UrlFilter)
 *   - Подробное логирование всех операций
 *
 * Компиляция: см. CMakeLists.txt
 */

// ВАЖНО: Определить HTTPS поддержку ДО включения httplib.h
#define CPPHTTPLIB_OPENSSL_SUPPORT

#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <vector>
#include <nlohmann/json.hpp>
#include <httplib.h>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

// Подключаем заголовок RequestHandler
#include "../include/request_handler.h"
#include "../include/cache_manager.h"
#include "../include/admin_controller.h"
#include "../include/auth_service.h"
#include "../include/auth_config.h"
#include "../include/logger.h"

// Сокращение для удобства работы с JSON
using json = nlohmann::json;
namespace fs = std::filesystem;

// ====================================================================
// Константы конфигурации
// ====================================================================

constexpr int HTTP_PORT = 8080;
constexpr const char* SERVER_HOST = "127.0.0.1";
constexpr const char* LOG_PREFIX = "[Proxy++]";

struct RuntimeOptions
{
    std::string host = SERVER_HOST;
    int port = HTTP_PORT;
    bool show_help = false;
};

// ====================================================================
// Флаги конфигурации
// ====================================================================

// Включить фильтрацию по белому списку доменов
constexpr bool ENABLE_WHITELIST_FILTER = true;

// ====================================================================
// Функции обработки запросов
// ====================================================================

/**
 * Добавить CORS headers к ответу
 */
void addCORSHeaders(httplib::Response& res)
{
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
    res.set_header("Access-Control-Max-Age", "86400");
}

/**
 * Обработчик OPTIONS (preflight) для CORS
 */
void handle_options(const httplib::Request& /*req*/, httplib::Response& res)
{
    addCORSHeaders(res);
    res.status = 200;
}

/**
 * Прочитать статический файл из frontend директории
 */
fs::path resolveFrontendDirectory()
{
#ifdef __APPLE__
    uint32_t buffer_size = 0;
    _NSGetExecutablePath(nullptr, &buffer_size);

    std::vector<char> executable_path(buffer_size + 1, '\0');
    if (_NSGetExecutablePath(executable_path.data(), &buffer_size) == 0) {
        fs::path executable_dir = fs::path(executable_path.data()).parent_path();
        fs::path parent_frontend = executable_dir.parent_path() / "frontend";
        if (fs::exists(parent_frontend)) {
            return parent_frontend;
        }

        fs::path local_frontend = executable_dir / "frontend";
        if (fs::exists(local_frontend)) {
            return local_frontend;
        }
    }
#endif

    fs::path cwd_frontend = fs::current_path() / "frontend";
    if (fs::exists(cwd_frontend)) {
        return cwd_frontend;
    }

    fs::path parent_frontend = fs::current_path().parent_path() / "frontend";
    if (fs::exists(parent_frontend)) {
        return parent_frontend;
    }

    return cwd_frontend;
}

std::string readStaticFile(const std::string& filename)
{
    static const fs::path base_path = resolveFrontendDirectory();
    std::ifstream file(base_path / filename);

    if (!file.is_open()) {
        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

/**
 * Обработчик GET /
 * Возвращает главную страницу (index.html)
 */
void handle_root(const httplib::Request& /*req*/, httplib::Response& res)
{
    std::string content = readStaticFile("index.html");

    if (content.empty()) {
        addCORSHeaders(res);
        res.set_header("Content-Type", "text/html; charset=utf-8");
        res.set_content("<h1>404 - Frontend files not found</h1>", "text/html");
        res.status = 404;
        return;
    }

    addCORSHeaders(res);
    res.set_header("Content-Type", "text/html; charset=utf-8");
    res.set_content(content, "text/html");
    res.status = 200;
}

/**
 * Обработчик GET /login
 * Возвращает страницу входа (login.html)
 */
void handle_login(const httplib::Request& /*req*/, httplib::Response& res)
{
    std::string content = readStaticFile("login.html");

    if (content.empty()) {
        addCORSHeaders(res);
        res.set_header("Content-Type", "text/html; charset=utf-8");
        res.set_content("<h1>404 - Login page not found</h1>", "text/html");
        res.status = 404;
        return;
    }

    addCORSHeaders(res);
    res.set_header("Content-Type", "text/html; charset=utf-8");
    res.set_content(content, "text/html");
    res.status = 200;
}

/**
 * Обработчик GET /styles.css
 * Возвращает CSS стили
 */
void handle_styles(const httplib::Request& /*req*/, httplib::Response& res)
{
    std::string content = readStaticFile("styles.css");

    if (content.empty()) {
        addCORSHeaders(res);
        res.status = 404;
        return;
    }

    addCORSHeaders(res);
    res.set_header("Content-Type", "text/css; charset=utf-8");
    res.set_content(content, "text/css");
    res.status = 200;
}

/**
 * Обработчик GET /app.js
 * Возвращает JavaScript логику
 */
void handle_app_js(const httplib::Request& /*req*/, httplib::Response& res)
{
    std::string content = readStaticFile("app.js");

    if (content.empty()) {
        addCORSHeaders(res);
        res.status = 404;
        return;
    }

    addCORSHeaders(res);
    res.set_header("Content-Type", "application/javascript; charset=utf-8");
    res.set_content(content, "application/javascript");
    res.status = 200;
}

/**
 * Обработчик здоровья сервера GET /health
 *
 * Возвращает состояние сервера в формате JSON
 *
 * Ответ:
 *   {
 *     "status": "ok"
 *   }
 *
 * HTTP код ответа: 200 OK
 */
void handle_health(const httplib::Request& /*req*/, httplib::Response& res)
{
    json response_body = {
        {"status", "ok"}
    };

    addCORSHeaders(res);
    res.set_header("Content-Type", "application/json; charset=utf-8");
    res.set_content(response_body.dump(), "application/json");
    res.status = 200;

    std::cout << LOG_PREFIX << " GET /health - успешно обработан\n";
}

/**
 * Обработчик 404 Not Found
 */
void handle_not_found(const httplib::Request& req, httplib::Response& res)
{
    json error_response = {
        {"error", "Not Found"},
        {"path", req.path},
        {"message", "Запрошенный ресурс не найден"}
    };

    addCORSHeaders(res);
    res.set_header("Content-Type", "application/json; charset=utf-8");
    res.set_content(error_response.dump(), "application/json");
    res.status = 404;

    std::cout << LOG_PREFIX << " " << req.method << " " << req.path
              << " - не найден (404)\n";
}

void printUsage(const char* program_name)
{
    std::cout << "Использование: " << program_name << " [--host HOST] [--port PORT] [--help]\n";
    std::cout << "  --host HOST   Адрес для прослушивания (по умолчанию 127.0.0.1)\n";
    std::cout << "  --port PORT   Порт сервера (по умолчанию 8080)\n";
    std::cout << "  --help        Показать эту справку\n";
}

bool parseCommandLine(int argc, char* argv[], RuntimeOptions& options)
{
    for (int index = 1; index < argc; ++index) {
        std::string argument = argv[index];

        if (argument == "--help" || argument == "-h") {
            options.show_help = true;
            return true;
        }

        if (argument == "--host") {
            if (index + 1 >= argc) {
                std::cerr << LOG_PREFIX << " ❌ ОШИБКА: Не указан адрес после --host\n";
                return false;
            }
            options.host = argv[++index];
            continue;
        }

        if (argument.rfind("--host=", 0) == 0) {
            options.host = argument.substr(7);
            continue;
        }

        if (argument == "--port") {
            if (index + 1 >= argc) {
                std::cerr << LOG_PREFIX << " ❌ ОШИБКА: Не указан порт после --port\n";
                return false;
            }
            try {
                options.port = std::stoi(argv[++index]);
            } catch (...) {
                std::cerr << LOG_PREFIX << " ❌ ОШИБКА: Некорректный порт\n";
                return false;
            }
            continue;
        }

        if (argument.rfind("--port=", 0) == 0) {
            try {
                options.port = std::stoi(argument.substr(7));
            } catch (...) {
                std::cerr << LOG_PREFIX << " ❌ ОШИБКА: Некорректный порт\n";
                return false;
            }
            continue;
        }

        std::cerr << LOG_PREFIX << " ❌ ОШИБКА: Неизвестный аргумент: " << argument << "\n";
        return false;
    }

    if (options.port <= 0 || options.port > 65535) {
        std::cerr << LOG_PREFIX << " ❌ ОШИБКА: Порт должен быть в диапазоне 1-65535\n";
        return false;
    }

    return true;
}

// ====================================================================
// Основная функция
// ====================================================================

int main(int argc, char* argv[])
{
    RuntimeOptions options;
    if (!parseCommandLine(argc, argv, options)) {
        printUsage(argv[0]);
        return 1;
    }

    if (options.show_help) {
        printUsage(argv[0]);
        return 0;
    }

    std::cout << "\n";
    std::cout << "╔════════════════════════════════════════════════════════════════╗\n";
    std::cout << "║              🚀 Proxy++ - HTTP/HTTPS Proxy Server              ║\n";
    std::cout << "╚════════════════════════════════════════════════════════════════╝\n";
    std::cout << "\n";

    std::cout << LOG_PREFIX << " Инициализация...\n";
    std::cout << LOG_PREFIX << " Версия C++: " << __cplusplus << "\n";
    std::cout << LOG_PREFIX << " Аргументы: host=" << options.host << ", port=" << options.port << "\n";

    // Установим подробный уровень логирования (INFO) чтобы было видно выполнение запросов и кеш
    Logger::getInstance().setLevel(LogLevel::INFO);

    // ================================================================
    // Инициализация обработчика запросов
    // ================================================================

    RequestHandler request_handler;

    // ================================================================
    // Инициализация конфигурации администратора
    // ================================================================

    std::cout << LOG_PREFIX << " 🔐 Инициализация конфигурации администратора...\n";
    AuthConfig& auth_config = AuthConfig::getInstance();
    if (!auth_config.initialize()) {
        std::cerr << LOG_PREFIX << " ❌ ОШИБКА: Не удалось загрузить конфигурацию администратора!\n";
        return 1;
    }
    std::cout << LOG_PREFIX << " ✅ Конфигурация администратора загружена\n";

    std::cout << "\n";

    // ================================================================
    // Инициализация фильтра доменов
    // ================================================================

    if (ENABLE_WHITELIST_FILTER) {
        std::cout << LOG_PREFIX << " 🔒 Инициализация фильтра доменов (белый список)...\n";

        // Добавляем разрешенные домены (HTTP и HTTPS)
        request_handler.addWhitelistDomain("example.com");
        request_handler.addWhitelistDomain("github.com");
        request_handler.addWhitelistDomain("api.github.com");
        request_handler.addWhitelistDomain("httpbin.org");
        request_handler.addWhitelistDomain("jsonplaceholder.typicode.com");
        request_handler.addWhitelistDomain("localhost");
        request_handler.addWhitelistDomain("127.0.0.1");
        request_handler.addWhitelistDomain("www.example.com");
        request_handler.addWhitelistDomain("raw.githubusercontent.com");

        std::cout << LOG_PREFIX << " ✅ Фильтр ВКЛЮЧЕН с "
                  << request_handler.getFilter().getWhitelistSize()
                  << " разрешенными доменами\n";
    } else {
        std::cout << LOG_PREFIX << " ℹ️ Фильтр доменов ОТКЛЮЧЕН - разрешены ВСЕ домены\n";
    }

    std::cout << "\n";

    // ================================================================
    // Инициализация системы кеширования
    // ================================================================

    std::cout << LOG_PREFIX << " 💾 Инициализация системы кеширования...\n";

    CacheManager& cache_manager = CacheManager::getInstance();
    cache_manager.setTTL(3600);  // TTL: 1 час (3600 секунд)

    std::cout << LOG_PREFIX << " ✅ Кеш инициализирован\n";
    std::cout << LOG_PREFIX << "   Хранилище: MemoryCacheStorage (память)\n";
    std::cout << LOG_PREFIX << "   TTL: 3600 секунд (1 час)\n";

    std::cout << "\n";

    // ================================================================
    // Информация о конфигурации
    // ================================================================

    std::cout << LOG_PREFIX << " Конфигурация:\n";
    std::cout << LOG_PREFIX << "   HTTP:  http://" << options.host << ":" << options.port << "\n";

    #ifdef CPPHTTPLIB_OPENSSL_SUPPORT
        std::cout << LOG_PREFIX << "   HTTPS: поддержка АКТИВИРОВАНА через OpenSSL\n";
    #else
        std::cout << LOG_PREFIX << "   HTTPS: не поддерживается\n";
    #endif

    std::cout << LOG_PREFIX << "   Фильтр: " << (ENABLE_WHITELIST_FILTER ? "ВКЛЮЧЕН" : "отключен") << "\n";
    std::cout << LOG_PREFIX << "   Кеш: ВКЛЮЧЕН (MemoryCacheStorage, TTL=3600s)\n";
    std::cout << "\n";

    // ================================================================
    // Создание и запуск HTTP сервера
    // ================================================================

    std::cout << LOG_PREFIX << " Создание HTTP сервера...\n";
    httplib::Server svr;

    // Регистрация CORS обработчика для всех путей (preflight запросы)
    svr.Options(".*", handle_options);

    // Регистрация обработчиков маршрутов для фронтенда
    svr.Get("/", handle_root);
    svr.Get("/login", handle_login);
    svr.Get("/styles.css", handle_styles);
    svr.Get("/app.js", handle_app_js);

    // Регистрация обработчиков маршрутов для API
    svr.Get("/health", handle_health);

    svr.Get("/proxy", [&](const httplib::Request& req, httplib::Response& res) {
        request_handler.handle_proxy_request(req, res);
    });

    // ================================================================
    // Регистрация Admin API endpoints
    // ================================================================

    std::cout << LOG_PREFIX << " Регистрация Admin API...\n";
    AdminController& admin = AdminController::getInstance();
    admin.registerEndpoints(&svr);

    std::cout << LOG_PREFIX << " ✅ Admin API зарегистрирован\n";
    std::cout << LOG_PREFIX << "   Логин: POST /api/login (password: admin)\n";
    std::cout << LOG_PREFIX << "   Whitelist: GET /api/whitelist, POST /api/whitelist/add/remove\n";
    std::cout << LOG_PREFIX << "   Cache: POST /api/cache/clear, POST /api/cache/remove\n";
    std::cout << LOG_PREFIX << "   Logs: GET /api/logs\n";
    std::cout << LOG_PREFIX << "   Settings: POST /api/settings/cache\n";
    std::cout << "\n";

    // ================================================================
    // Информация о фронтенде
    // ================================================================

    std::cout << LOG_PREFIX << " ✅ Frontend Web UI зарегистрирован\n";
    std::cout << LOG_PREFIX << "   Admin Panel: http://" << options.host << ":" << options.port << "\n";
    std::cout << LOG_PREFIX << "   Login: http://" << options.host << ":" << options.port << "/login\n";
    std::cout << LOG_PREFIX << "   Пароль: admin\n";
    std::cout << "\n";

    // Обработчик для всех остальных маршрутов
    svr.set_post_routing_handler(
        [&](const httplib::Request& req, httplib::Response& res) {
            if (res.status == -1) {
                handle_not_found(req, res);
            }
        }
    );

    // ================================================================
    // Вывод справочной информации
    // ================================================================

    std::cout << LOG_PREFIX << " Сервер готов к запуску\n";
    std::cout << LOG_PREFIX << " Примеры использования:\n";
    std::cout << LOG_PREFIX << "   Проверка здоровья:\n";
    std::cout << LOG_PREFIX << "     curl http://" << options.host << ":" << options.port << "/health\n";
    std::cout << LOG_PREFIX << "   \n";
    std::cout << LOG_PREFIX << "   HTTP прокси (разрешенный домен, будет кеширован):\n";
    std::cout << LOG_PREFIX << "     curl \"http://" << options.host << ":" << options.port << "/proxy?url=http://example.com\"\n";
    std::cout << LOG_PREFIX << "   \n";
    std::cout << LOG_PREFIX << "   HTTPS прокси (разрешенный домен, будет кеширован):\n";
    std::cout << LOG_PREFIX << "     curl -k \"http://" << options.host << ":" << options.port << "/proxy?url=https://github.com\"\n";
    std::cout << LOG_PREFIX << "   \n";
    std::cout << LOG_PREFIX << "   Повторный запрос (вернет ответ из кеша):\n";
    std::cout << LOG_PREFIX << "     curl \"http://" << options.host << ":" << options.port << "/proxy?url=http://example.com\"\n";
    std::cout << LOG_PREFIX << "   \n";
    std::cout << LOG_PREFIX << "   Заблокированный домен:\n";
    std::cout << LOG_PREFIX << "     curl -i \"http://" << options.host << ":" << options.port << "/proxy?url=http://google.com\"\n";
    std::cout << LOG_PREFIX << "     → HTTP 403 Forbidden (если фильтр включен)\n";
    std::cout << "\n";
    std::cout << LOG_PREFIX << " Для остановки нажмите Ctrl+C\n";
    std::cout << "\n";

    // ================================================================
    // Запуск сервера
    // ================================================================

    if (!svr.listen(options.host.c_str(), options.port)) {
        std::cerr << LOG_PREFIX << " ❌ ОШИБКА: Не удалось запустить сервер!\n";
        std::cerr << LOG_PREFIX << " Проверьте, свободен ли порт " << options.port << "\n";
        return 1;
    }

    return 0;
}
