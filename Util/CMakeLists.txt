cmake_minimum_required(VERSION 3.14)
set(TARGET_NAME util)
add_library(${TARGET_NAME})
set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake;${CMAKE_MODULE_PATH}")
include(cinatra)
include(fmt)
# include(openssl)
set(CMAKE_FIND_LIBRARY_SUFFIXES .a)

find_package(OpenSSL REQUIRED)
target_include_directories(${TARGET_NAME} PUBLIC "include" )
target_compile_definitions(${TARGET_NAME} PRIVATE SPDLOG_ACTIVE_LEVEL=0)
target_sources(${TARGET_NAME} PRIVATE
        "src/SerialPort.cpp"
        "src/Network.cpp"
        "src/CRC.cpp"
        "src/Exec.cpp"
        "src/Gpio.cpp"
        "src/UtilTime.cpp"
        "src/UtilString.cpp"
        "src/csvparser.c"
        "src/UtilFile.cpp"
        "src/HwAgent.cpp"
        "src/XSplit.cpp"
        "src/SslTools.cpp"
        "src/Shell.cpp"
        "src/SocketCan.cpp"
        "src/xshm.cpp"
        "src/shm_implement.cpp"
        )

target_compile_features(${TARGET_NAME} PUBLIC cxx_std_17)
target_link_libraries(${TARGET_NAME} PUBLIC cinatra resource_misc fmt OpenSSL::SSL spdlog)