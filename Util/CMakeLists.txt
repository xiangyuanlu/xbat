cmake_minimum_required(VERSION 3.14)
set(TARGET_NAME util)
add_library(${TARGET_NAME})

target_include_directories(${TARGET_NAME} PUBLIC "include" )
set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake;${CMAKE_MODULE_PATH}")
include(openssl)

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
        )

target_compile_features(${TARGET_NAME} PUBLIC cxx_std_17)
target_link_libraries(${TARGET_NAME} PUBLIC ssl)
