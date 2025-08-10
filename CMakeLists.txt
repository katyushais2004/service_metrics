cmake_minimum_required(VERSION 3.14)
project(service_metric)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PostgreSQL REQUIRED)
find_package(nlohmann_json 3.7.3 REQUIRED)


find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED libpqxx)


set(SOURCES
    src/Config.cpp
    src/Database.cpp
    src/Logger.cpp
    src/MetricsProcessor.cpp
    src/MetricsService.cpp
    src/MetricsStorage.cpp
    src/main.cpp
)


add_executable(service_metric ${SOURCES})


target_include_directories(service_metric
    PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${PQXX_INCLUDE_DIRS}
)


target_link_libraries(service_metric
    PRIVATE
    PostgreSQL::PostgreSQL
    nlohmann_json::nlohmann_json
    ${PQXX_LIBRARIES}
    pthread
)


if(NOT PQXX_FOUND)
    message(FATAL_ERROR "libpqxx not found! Install with: sudo apt-get install libpqxx-dev")
endif()