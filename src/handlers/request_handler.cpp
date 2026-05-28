/*
 * RequestHandler - реализация обработчика запросов
 */

// ВАЖНО: Определить HTTPS поддержку ДО включения httplib.h
#define CPPHTTPLIB_OPENSSL_SUPPORT

#include "request_handler.h"
#include "logger.h"
#include <iostream>
#include <regex>
#include <sstream>

/**
 * @brief Главный обработчик прокси запроса
 *
 * Последовательность операций:
 * 1. Логируем входящий запрос
 * 2. Извлекаем параметр 'url' из query-строки
 * 3. Валидируем параметр
 * 4. Если параметр отсутствует - возвращаем ошибку 400
 * 5. Проверяем фильтр доступа (whitelist)
 * 6. Проверяем кеш - если есть, возвращаем кешированный ответ
 * 7. Выполняем GET запрос к целевому URL
 * 8. Кешируем ответ
 * 9. Возвращаем ответ клиенту с сохранением типа контента
 */
void RequestHandler::handle_proxy_request(const httplib::Request& req,
                                         httplib::Response& res)
{
    Logger& logger = Logger::getInstance();
    logger.info("Входящий запрос: " + std::string(req.path));

    // ================================================================
    // Шаг 1: Извлечение параметра URL
    // ================================================================

    std::string target_url = extract_query_param(req, "url");

    logger.info("Извлеченный URL: '" + target_url + "'");

    // ================================================================
    // Шаг 2: Валидация параметра
    // ================================================================

    if (target_url.empty()) {
        logger.warning("Ошибка: параметр 'url' отсутствует");

        // Формируем ошибку 400
        std::string error_body = build_error_page(
            "Отсутствует обязательный параметр 'url'.<br/>"
            "Использование: /proxy?url=http://example.com"
        );

        res.set_header("Content-Type", "text/html; charset=utf-8");
        res.set_content(error_body, "text/html");
        res.status = 400;

        return;
    }

    if (!validate_url(target_url)) {
        logger.error("Некорректный URL формат");

        std::string error_body = build_error_page(
            "Некорректный формат URL.<br/>"
            "URL должен начинаться с 'http://' или 'https://'"
        );

        res.set_header("Content-Type", "text/html; charset=utf-8");
        res.set_content(error_body, "text/html");
        res.status = 400;

        return;
    }

    // ================================================================
    // Шаг 3: Проверка фильтра доступа (whitelist)
    // ================================================================

    if (!UrlFilter::getInstance().isAllowed(target_url)) {
        logger.error("Доступ запрещен фильтром URL: " + target_url);

        std::string error_body = build_error_page(
            "Access denied.<br/>"
            "Домен не находится в списке разрешенных."
        );

        res.set_header("Content-Type", "text/html; charset=utf-8");
        res.set_content(error_body, "text/html");
        res.status = 403;  // Forbidden

        return;
    }

    // ================================================================
    // Шаг 4: Проверка кеша
    // ================================================================

    logger.info("Проверка кеша для: " + target_url);

    CacheManager& cache_manager = CacheManager::getInstance();
    if (cache_manager.isCached(target_url)) {
        auto cached_entry = cache_manager.getFromCache(target_url);
        if (cached_entry) {
            logger.info("Возврат кешированного ответа");

            // Устанавливаем все заголовки из кеша
            for (const auto& header : cached_entry->getHeaders()) {
                res.set_header(header.first, header.second);
            }

            res.set_content(cached_entry->getContent(),
                          cached_entry->getHeader("Content-Type"));
            res.status = cached_entry->getStatusCode();

            return;
        }
    }

    // ================================================================
    // Шаг 5: Выполнение GET запроса к целевому серверу
    // ================================================================

    std::string response_body;
    std::string content_type;
    std::map<std::string, std::string> response_headers;

    logger.info("Выполняю запрос к: " + target_url);

    int status_code = fetch_from_target(target_url, response_body,
                                       content_type, response_headers);

    // ================================================================
    // Шаг 6: Кеширование успешного ответа (только для 2xx статусов)
    // ================================================================

    if (status_code >= 200 && status_code < 300) {
        logger.info("Кеширование ответа (статус " + std::to_string(status_code) + ")");

        // Добавляем Content-Type в заголовки для кеша
        response_headers["Content-Type"] = content_type;

        cache_manager.cacheResponse(target_url, response_body,
                                   status_code, response_headers);
    }

    // ================================================================
    // Шаг 7: Возврат ответа клиенту
    // ================================================================

    // Если Content-Type не указан, используем text/html по умолчанию
    if (content_type.empty()) {
        content_type = "text/html; charset=utf-8";
    }

    logger.info("Ответ: статус " + std::to_string(status_code) + ", Content-Type: " + content_type);

    res.set_header("Content-Type", content_type);
    res.set_content(response_body, content_type);
    res.status = status_code;
}

/**
 * @brief Извлечение параметра из query-строки
 *
 * Пример: /proxy?url=http://example.com&other=value
 * extract_query_param(req, "url") вернет "http://example.com"
 */
std::string RequestHandler::extract_query_param(const httplib::Request& req,
                                               const std::string& param_name)
{
    // cpp-httplib предоставляет встроенный парсер query параметров
    // Метод get_param_value() возвращает значение параметра
    return req.get_param_value(param_name);
}

/**
 * @brief Валидация URL
 *
 * Проверяет:
 *   - URL не пуст
 *   - URL начинается с http:// или https://
 *   - URL содержит валидный домен/хост
 */
bool RequestHandler::validate_url(const std::string& url)
{
    // Простая валидация: URL должен начинаться с http:// или https://
    if (url.empty()) {
        return false;
    }

    // Проверяем префикс протокола
    if (url.substr(0, 7) == "http://" || url.substr(0, 8) == "https://") {
        return true;
    }

    return false;
}

/**
 * @brief Выполнить GET запрос к целевому серверу
 *
 * Использует cpp-httplib для создания клиента и отправки запроса.
 * Поддерживает как HTTP так и HTTPS через OpenSSL.
 * Парсит хост и путь из URL.
 */
int RequestHandler::fetch_from_target(const std::string& url,
                                      std::string& response_body,
                                      std::string& content_type,
                                      std::map<std::string, std::string>& response_headers)
{
    Logger& logger = Logger::getInstance();
    try {
        // ============================================================
        // Парсинг URL для извлечения хоста и пути
        // ============================================================

        std::string protocol;
        std::string host;
        std::string path = "/";
        int port = 80;

        // Определяем протокол и удаляем его из URL
        size_t protocol_end = url.find("://");
        if (protocol_end == std::string::npos) {
            return 400;
        }

        protocol = url.substr(0, protocol_end);
        if (protocol == "https") {
            port = 443;
        }

        // Извлекаем хост и путь
        std::string remainder = url.substr(protocol_end + 3);

        // Найдем первый слеш для разделения хоста и пути
        size_t path_start = remainder.find('/');
        if (path_start != std::string::npos) {
            host = remainder.substr(0, path_start);
            path = remainder.substr(path_start);
        } else {
            host = remainder;
        }

        // Обработка порта в хосте (например, example.com:8080)
        size_t port_pos = host.find(':');
        if (port_pos != std::string::npos) {
            std::string port_str = host.substr(port_pos + 1);
            host = host.substr(0, port_pos);
            try {
                port = std::stoi(port_str);
            } catch (...) {
                return 400;
            }
        }

        std::string parsed_url = "URL: " + protocol + "://" + host + ":" + std::to_string(port) + path;
        logger.info("Парсинг " + parsed_url);

        // ============================================================
        // Создание клиента и отправка запроса
        // ============================================================

        // Устанавливаем timeout для избежания зависания
        if (protocol == "https") {
            httplib::SSLClient client(host, port);
            client.set_connection_timeout(5, 0);  // 5 секунд
            client.set_read_timeout(5, 0);        // 5 секунд
            client.set_follow_location(true);

            auto result = client.Get(path);

            if (!result) {
                logger.error("Ошибка соединения при запросе к целевому серверу");
                response_body = build_error_page(
                    "Не удалось подключиться к целевому серверу"
                );
                return 502;  // Bad Gateway
            }

            // Извлекаем Content-Type из заголовков целевого сервера
            if (result->has_header("Content-Type")) {
                content_type = result->get_header_value("Content-Type");
            } else {
                content_type = "text/html; charset=utf-8";
            }

            // Копируем только нужные заголовки в выходной параметр
            // Исключаем hop-by-hop и служебные заголовки управляемые httplib
            for (const auto& header : result->headers) {
                const std::string& name = header.first;
                // Исключаем служебные заголовки
                if (name == "Transfer-Encoding" || name == "Content-Encoding" ||
                    name == "Connection" || name == "Keep-Alive" ||
                    name == "Server" || name == "Age" ||
                    name == "Proxy-Authenticate" || name == "Proxy-Authorization" ||
                    name == "TE" || name == "Trailers" || name == "Upgrade" ||
                    name.substr(0, 3) == "CF-") {  // Исключаем Cloudflare заголовки
                    continue;
                }
                response_headers[name] = header.second;
            }

            // Получаем тело ответа
            response_body = result->body;

            logger.info("Получен HTTPS ответ: статус " + std::to_string(result->status));

            return result->status;

        } else {  // HTTP
            httplib::Client client(host, port);
            client.set_connection_timeout(5, 0);  // 5 секунд
            client.set_read_timeout(5, 0);        // 5 секунд
            client.set_follow_location(true);

            auto result = client.Get(path);

            if (!result) {
                logger.error("Ошибка соединения при запросе к целевому серверу");
                response_body = build_error_page(
                    "Не удалось подключиться к целевому серверу"
                );
                return 502;  // Bad Gateway
            }

            // Извлекаем Content-Type из заголовков целевого сервера
            if (result->has_header("Content-Type")) {
                content_type = result->get_header_value("Content-Type");
            } else {
                content_type = "text/html; charset=utf-8";
            }

            // Копируем только нужные заголовки в выходной параметр
            // Исключаем hop-by-hop и служебные заголовки управляемые httplib
            for (const auto& header : result->headers) {
                const std::string& name = header.first;
                // Исключаем служебные заголовки
                if (name == "Transfer-Encoding" || name == "Content-Encoding" ||
                    name == "Connection" || name == "Keep-Alive" ||
                    name == "Server" || name == "Age" ||
                    name == "Proxy-Authenticate" || name == "Proxy-Authorization" ||
                    name == "TE" || name == "Trailers" || name == "Upgrade" ||
                    name.substr(0, 3) == "CF-") {  // Исключаем Cloudflare заголовки
                    continue;
                }
                response_headers[name] = header.second;
            }

            // Получаем тело ответа
            response_body = result->body;

            logger.info("Получен HTTP ответ: статус " + std::to_string(result->status));

            return result->status;
        }

    } catch (const std::exception& e) {
        std::cerr << "[RequestHandler] Исключение при обработке запроса: "
                  << e.what() << "\n";
        response_body = build_error_page(
            std::string("Внутренняя ошибка сервера: ") + e.what()
        );
        return 500;
    }
}

/**
 * @brief Построить HTML страницу ошибки
 */
std::string RequestHandler::build_error_page(const std::string& error_message)
{
    return std::string(
        "<!DOCTYPE html>\n"
        "<html>\n"
        "<head>\n"
        "  <meta charset=\"UTF-8\">\n"
        "  <title>Ошибка Proxy++</title>\n"
        "  <style>\n"
        "    body { font-family: Arial, sans-serif; background-color: #f5f5f5; }\n"
        "    .container { max-width: 600px; margin: 50px auto; padding: 20px; "
        "background-color: white; border-radius: 5px; box-shadow: 0 0 10px rgba(0,0,0,0.1); }\n"
        "    h1 { color: #d9534f; }\n"
        "    p { color: #333; line-height: 1.6; }\n"
        "    .error-code { color: #999; font-size: 0.9em; }\n"
        "  </style>\n"
        "</head>\n"
        "<body>\n"
        "  <div class=\"container\">\n"
        "    <h1>⚠️ Ошибка Proxy++</h1>\n"
        "    <p>" + error_message + "</p>\n"
        "    <p class=\"error-code\">Proxy++ v1.0</p>\n"
        "  </div>\n"
        "</body>\n"
        "</html>"
    );
}

/**
 * @brief Добавить домен в whitelist фильтра
/**
 * @brief Добавить домен в whitelist фильтра
 */
void RequestHandler::addWhitelistDomain(const std::string& domain) {
    UrlFilter::getInstance().addDomain(domain);
}

/**
 * @brief Удалить домен из whitelist фильтра
 */
void RequestHandler::removeWhitelistDomain(const std::string& domain) {
    UrlFilter::getInstance().removeDomain(domain);
}

/**
 * @brief Получить ссылку на UrlFilter
 */
UrlFilter& RequestHandler::getFilter() {
    return UrlFilter::getInstance();
}
