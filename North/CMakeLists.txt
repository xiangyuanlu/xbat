set(TARGET_NAME north)
add_library(${TARGET_NAME})

target_compile_features(${TARGET_NAME} PUBLIC cxx_std_17)

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${PROJECT_SOURCE_DIR}/cmake)
include(modbus)
include(mosquitto)
include(protobuf)

# include(snmp)

# find_package(PkgConfig REQUIRED)
# pkg_search_module(PKG_MOSQUITTO REQUIRED  "libmosquittopp")

target_include_directories(${TARGET_NAME} PUBLIC
        "include"
        "include/modbus"
        "include/mqtt"
        # "include/snmp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/modbus"
        # "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/snmp"
        "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/cinatra/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/mosquitto-2.0.14/include"
        # ${PKG_MOSQUITTO_INCLUDE_DIRS}
        )

# find_package(Protobuf REQUIRED)

add_definitions(-D MQTT_BREAKCACHE)

target_compile_definitions(${TARGET_NAME} PRIVATE SPDLOG_ACTIVE_LEVEL=0)


target_sources(${TARGET_NAME} PRIVATE
        "src/NorthManager.cpp"
        "src/modbus/modbus_service.cpp"
        # "src/snmp/snmp_service.cc"
        # "src/snmp/oid_manager.cc"
        "src/mqtt/mqttClient.cpp"
        "src/mqtt/Protobuf/XLink.pb.cc"
        )

target_link_libraries(${TARGET_NAME} PUBLIC
        bat modbus config spdlog resource_csv crypto util mosquittopp_static
        protobuf pthread -lstdc++fs -latomic)
