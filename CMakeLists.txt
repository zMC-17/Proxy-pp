cmake_minimum_required(VERSION 3.16)
project(Proxy++ VERSION 1.0.0 LANGUAGES CXX)

# ====================================================================
# Основные параметры проекта
# ====================================================================

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")

# ====================================================================
# Пути проекта
# ====================================================================

set(PROJECT_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(EXTERNAL_DIR ${PROJECT_ROOT}/external)
set(INCLUDE_DIR ${PROJECT_ROOT}/include)
set(SRC_DIR ${PROJECT_ROOT}/src)
set(TESTS_DIR ${PROJECT_ROOT}/tests)

option(PROXYPP_BUILD_TESTS "Build unit and scenario tests" ON)

# ====================================================================
# Поиск и конфигурация зависимостей
# ====================================================================

# Попытка найти cpp-httplib
# Для macOS рекомендуется установить через Homebrew:
# brew install cpp-httplib
find_package(httplib QUIET)
if(NOT httplib_FOUND)
    message(STATUS "cpp-httplib не найден, попытка использовать локальную версию...")
    # Если локальная версия в external/, раскомментируйте:
    # set(HTTPLIB_INCLUDE_DIR ${EXTERNAL_DIR}/cpp-httplib)
    # include_directories(${HTTPLIB_INCLUDE_DIR})
endif()

find_library(HTTPLIB_LIBRARY
    NAMES cpp-httplib httplib
)

# Попытка найти nlohmann_json
# Для macOS рекомендуется установить через Homebrew:
# brew install nlohmann-json
find_package(nlohmann_json QUIET)
if(NOT nlohmann_json_FOUND)
    message(STATUS "nlohmann_json не найден, попытка использовать локальную версию...")
    # Если локальная версия в external/, раскомментируйте:
    # set(NLOHMANN_JSON_INCLUDE_DIR ${EXTERNAL_DIR}/nlohmann_json/single_include)
    # include_directories(${NLOHMANN_JSON_INCLUDE_DIR})
endif()

# Поиск OpenSSL для поддержки HTTPS
find_package(OpenSSL QUIET)
if(OPENSSL_FOUND)
    message(STATUS "OpenSSL найден: ${OPENSSL_INCLUDE_DIR}")
else()
    message(STATUS "OpenSSL не найден (HTTPS будет работать если установлен через Homebrew)")
endif()

# ====================================================================
# Общая библиотека проекта
# ====================================================================

add_library(proxy_core STATIC
    ${SRC_DIR}/handlers/request_handler.cpp
    ${SRC_DIR}/filter/url_filter.cpp
    ${SRC_DIR}/cache/cache_entry.cpp
    ${SRC_DIR}/cache/memory_cache_storage.cpp
    ${SRC_DIR}/cache/cache_manager.cpp
    ${SRC_DIR}/logging/logger.cpp
    ${SRC_DIR}/admin/auth_service.cpp
    ${SRC_DIR}/admin/auth_config.cpp
    ${SRC_DIR}/admin/admin_controller.cpp
)

target_compile_definitions(proxy_core PUBLIC CPPHTTPLIB_OPENSSL_SUPPORT)

target_include_directories(proxy_core PUBLIC
    ${INCLUDE_DIR}
    ${EXTERNAL_DIR}/cpp-httplib
    ${EXTERNAL_DIR}/nlohmann_json/single_include
)

if(OPENSSL_FOUND)
    target_include_directories(proxy_core PUBLIC ${OPENSSL_INCLUDE_DIR})
endif()

if(TARGET httplib::httplib)
    target_link_libraries(proxy_core PUBLIC httplib::httplib)
elseif(HTTPLIB_LIBRARY)
    target_link_libraries(proxy_core PUBLIC ${HTTPLIB_LIBRARY})
endif()

if(TARGET nlohmann_json::nlohmann_json)
    target_link_libraries(proxy_core PUBLIC nlohmann_json::nlohmann_json)
endif()

if(OPENSSL_FOUND)
    target_link_libraries(proxy_core PUBLIC OpenSSL::SSL OpenSSL::Crypto)
endif()

if(APPLE)
    target_link_libraries(proxy_core PUBLIC
        "-framework CoreFoundation"
        "-framework Security"
    )
endif()

# ====================================================================
# Целевой исполняемый файл
# ====================================================================

add_executable(proxy++
    ${SRC_DIR}/main.cpp
)

target_compile_definitions(proxy++ PRIVATE CPPHTTPLIB_OPENSSL_SUPPORT)
target_include_directories(proxy++ PRIVATE
    ${INCLUDE_DIR}
    ${EXTERNAL_DIR}/cpp-httplib
    ${EXTERNAL_DIR}/nlohmann_json/single_include
)

target_link_libraries(proxy++ PRIVATE proxy_core)

install(TARGETS proxy++
    RUNTIME DESTINATION bin
)

install(DIRECTORY ${PROJECT_ROOT}/config/
    DESTINATION config
)

install(DIRECTORY ${PROJECT_ROOT}/frontend/
    DESTINATION frontend
)

enable_testing()

if(PROXYPP_BUILD_TESTS)
    add_subdirectory(${TESTS_DIR})
endif()

# ====================================================================
# Вывод информации о конфигурации
# ====================================================================

message(STATUS "================================================")
message(STATUS "Proxy++ конфигурация")
message(STATUS "================================================")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Project Root: ${PROJECT_ROOT}")
message(STATUS "External Dir: ${EXTERNAL_DIR}")
message(STATUS "Source Dir: ${SRC_DIR}")
message(STATUS "================================================")
