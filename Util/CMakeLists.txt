cmake_minimum_required(VERSION 3.14)
set(TARGET_NAME util)
add_library(${TARGET_NAME})

find_package(OpenSSL REQUIRED)
target_include_directories(${TARGET_NAME} PUBLIC "include"  "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/cinatra/include")
target_sources(${TARGET_NAME} PRIVATE
        "src/SerialPort.cpp"
        "src/Network.cpp"
        )


target_link_libraries(${TARGET_NAME} PRIVATE uuid resource_misc ${OPENSSL_LIBRARIES})
