/*
 * RequestHandler - обработчик HTTP/HTTPS запросов прокси-сервера
 *
 * Отвечает за:
 *   - обработку клиентских запросов (HTTP и HTTPS)
 *   - валидацию параметров
 *   - перенаправление на целевые URL
 *   - кеширование ответов
 *   - обработку ошибок
 *   - фильтрацию доступа на основе whitelist
 */

#ifndef PROXY_REQUEST_HANDLER_H
#define PROXY_REQUEST_HANDLER_H

// ВАЖНО: Определить HTTPS поддержку ДО включения httplib.h
#define CPPHTTPLIB_OPENSSL_SUPPORT

#include <string>
#include <map>
#include <httplib.h>
#include "url_filter.h"
#include "cache_manager.h"

/**
 * @class RequestHandler
 * @brief Обработчик запросов к прокси-серверу
 *
 * Этот класс отвечает за обработку входящих запросов
 * и взаимодействие с целевыми серверами. Включает фильтрацию
 * на основе whitelist разрешенных доменов и кеширование ответов.
 *
 * Поддерживает:
 *   - HTTP запросы
 *   - HTTPS запросы (через OpenSSL)
 *   - Кеширование ответов с TTL
 *   - Фильтрацию по whitelist доменов
 */
class RequestHandler {
public:
    RequestHandler() = default;
    ~RequestHandler() = default;

    /**
     * @brief Обработать запрос к прокси (GET /proxy?url=<target_url>)
     *
     * @param req - входящий запрос от клиента
     * @param res - объект для формирования ответа
     *
     * Процесс обработки:
     *   1. Извлечь параметр 'url' из query-строки
     *   2. Валидировать, что параметр существует
     *   3. Проверить, разрешен ли доступ к домену (UrlFilter)
     *   4. Проверить наличие записи в кеше
     *   5. Если в кеше - вернуть кешированный ответ
     *   6. Если нет в кеше - выполнить GET запрос к целевому серверу
     *   7. Сохранить ответ в кеш
     *   8. Вернуть ответ клиенту с сохранением Content-Type
     *   9. При ошибке вернуть HTTP 400 или 403
     */
    void handle_proxy_request(const httplib::Request& req, httplib::Response& res);

    /**
     * @brief Добавить домен в whitelist
     *
     * @param domain - доменное имя (например: example.com)
     */
    void addWhitelistDomain(const std::string& domain);

    /**
     * @brief Удалить домен из whitelist
     *
     * @param domain - доменное имя
     */
    void removeWhitelistDomain(const std::string& domain);

    /**
     * @brief Получить ссылку на UrlFilter для доступа к его методам
     *
     * @return ссылка на объект UrlFilter
     */
    UrlFilter& getFilter();

private:
    // Заметка: UrlFilter теперь является Singleton, используйте UrlFilter::getInstance()
    /**
     * @brief Извлечь параметр из query-строки
     *
     * @param req - HTTP запрос
     * @param param_name - имя параметра
     * @return значение параметра или пустая строка если не найден
     */
    std::string extract_query_param(const httplib::Request& req,
                                    const std::string& param_name);

    /**
     * @brief Валидировать URL параметр
     *
     * @param url - URL для проверки
     * @return true если URL корректен, false иначе
     */
    bool validate_url(const std::string& url);

    /**
     * @brief Выполнить GET запрос к целевому серверу
     *
     * @param url - целевой URL
     * @param[out] response_body - тело ответа
     * @param[out] content_type - тип контента из заголовков
     * @param[out] response_headers - HTTP заголовки ответа
     * @return статус код ответа (200, 404, 500 и т.д.)
     */
    int fetch_from_target(const std::string& url,
                         std::string& response_body,
                         std::string& content_type,
                         std::map<std::string, std::string>& response_headers);

    /**
     * @brief Сформировать HTML страницу с ошибкой
     *
     * @param error_message - сообщение об ошибке
     * @return HTML строка
     */
    std::string build_error_page(const std::string& error_message);
};

#endif // PROXY_REQUEST_HANDLER_H
