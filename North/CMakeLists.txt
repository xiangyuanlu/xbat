set(TARGET_NAME north)
add_library(${TARGET_NAME})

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

# find_package(Xlnt REQUIRED)
target_link_libraries(${TARGET_NAME} PUBLIC bat config spdlog resource_csv crypto pthread)

target_sources(${TARGET_NAME} PRIVATE
        "src/NorthManager.cpp"
        "src/modbus/modbus_service.cc"
        "src/snmp/snmp_service.cc"
        "src/snmp/oid_manager.cc"
        "../ThirdParty/modbus/modbus.c"
        "../ThirdParty/modbus/modbus-data.c"
        "../ThirdParty/modbus/modbus-rtu.c"
        "../ThirdParty/modbus/modbus-tcp.c"
        "../ThirdParty/snmp/asn1.cc"
        "../ThirdParty/snmp/message.cc"
        "../ThirdParty/snmp/pdu.cc"
        "../ThirdParty/snmp/snmp.cc"
        "../ThirdParty/snmp/tlv_pool.cc"
        "../ThirdParty/snmp/usm.cc"
        )