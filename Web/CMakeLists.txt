set(TARGET_NAME web)

add_library(${TARGET_NAME})

set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake;${CMAKE_MODULE_PATH}")
include(asio)
include(cinatra)
include(fmt)
# include(openssl)
# include(sqlite3)
include(csvparser)
set(CMAKE_FIND_LIBRARY_SUFFIXES ".a")
find_package(OpenSSL REQUIRED)

target_include_directories(
        ${TARGET_NAME}
        PUBLIC "include")

target_compile_features(${TARGET_NAME} PUBLIC cxx_std_17)
target_compile_definitions(${TARGET_NAME} PRIVATE SPDLOG_ACTIVE_LEVEL=0)
target_link_libraries(
        ${TARGET_NAME}
        PUBLIC ${DROGON_LIBRARIES}
        xbatconfig
        bat
        north
        # sqlite3
        resource_csv
        resource_ssl
        asio
        OpenSSL::SSL
        cinatra
        fmt
        csv
        pthread
        -lstdc++fs
        -latomic)
target_sources(${TARGET_NAME} PRIVATE
        "src/WebAPI.cpp"
        "src/Auth/AuthHandler.cpp"
        "src/BatManager/GroupHandler.cpp"
        "src/BatManager/XbusHandler.cpp"
        "src/System/SystemHandler.cpp"
        "src/AlarmManager/AlarmHandler.cpp"
        "src/OpLog/OpLog.cpp"
        )