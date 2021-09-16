set(TARGET_NAME north)
add_library(${TARGET_NAME})

set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake;${CMAKE_MODULE_PATH}")
include(modbus)
include(snmp)

target_include_directories(${TARGET_NAME} PUBLIC
        "include"
        "include/modbus"
        "include/snmp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/modbus"
        "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/snmp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/cinatra/include"
        )


target_compile_features(${TARGET_NAME} PUBLIC cxx_std_17)
target_compile_definitions(${TARGET_NAME} PRIVATE SPDLOG_ACTIVE_LEVEL=0)

target_link_libraries(${TARGET_NAME} PUBLIC bat modbus snmp config spdlog resource_csv crypto pthread)

target_sources(${TARGET_NAME} PRIVATE
        "src/NorthManager.cpp"
        "src/modbus/modbus_service.cpp"
        "src/snmp/snmp_service.cc"
        "src/snmp/oid_manager.cc"
        )