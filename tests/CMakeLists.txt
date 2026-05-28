cmake_minimum_required(VERSION 3.16)

include(FetchContent)

find_package(Catch2 3 QUIET)
if(NOT Catch2_FOUND)
    message(STATUS "Catch2 не найден, загружаем через FetchContent...")
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.7.1
    )
    FetchContent_MakeAvailable(Catch2)
endif()

set(TEST_SUPPORT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/support)
set(TEST_SCENARIO_DIR ${CMAKE_CURRENT_SOURCE_DIR}/scenarios)

add_executable(proxy_unit_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/unit_tests.cpp
)

target_include_directories(proxy_unit_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${TEST_SUPPORT_DIR}
)

target_link_libraries(proxy_unit_tests PRIVATE
    proxy_core
    Catch2::Catch2WithMain
)

add_test(NAME proxy_unit_tests COMMAND proxy_unit_tests)

function(add_proxy_scenario target_name source_file)
    add_executable(${target_name} ${source_file})
    target_include_directories(${target_name} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${TEST_SUPPORT_DIR}
    )
    target_link_libraries(${target_name} PRIVATE proxy_core)
    add_test(NAME ${target_name} COMMAND ${target_name})
endfunction()

add_proxy_scenario(proxy_scenario_url_filter ${CMAKE_CURRENT_SOURCE_DIR}/test_url_filter.cpp)
add_proxy_scenario(proxy_scenario_http_success ${TEST_SCENARIO_DIR}/scenario_http_proxy.cpp)
add_proxy_scenario(proxy_scenario_http_cache ${TEST_SCENARIO_DIR}/scenario_http_cache.cpp)
add_proxy_scenario(proxy_scenario_blocked_url ${TEST_SCENARIO_DIR}/scenario_blocked_url.cpp)
add_proxy_scenario(proxy_scenario_admin_login ${TEST_SCENARIO_DIR}/scenario_admin_login.cpp)
add_proxy_scenario(proxy_scenario_cache_cleanup ${TEST_SCENARIO_DIR}/scenario_cache_cleanup.cpp)

install(TARGETS
    proxy_unit_tests
    proxy_scenario_url_filter
    proxy_scenario_http_success
    proxy_scenario_http_cache
    proxy_scenario_blocked_url
    proxy_scenario_admin_login
    proxy_scenario_cache_cleanup
    RUNTIME DESTINATION bin
)