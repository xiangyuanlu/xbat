set(TARGET_NAME bat)

add_library(${TARGET_NAME})
set(CMAKE_FIND_LIBRARY_SUFFIXES .a)

set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake;${CMAKE_MODULE_PATH}")
include(fmt)
include(spdlog)
include(concurrentqueue)
include(asio)
include(protobuf)
include(csvparser)
include(openxlsx)

target_include_directories(${TARGET_NAME} PUBLIC
        "include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/cinatra/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../North/src/mqtt/Protobuf"
        "${CMAKE_CURRENT_SOURCE_DIR}/../North/include"
        )

target_compile_features(${TARGET_NAME} PRIVATE cxx_std_17)
target_compile_definitions(${TARGET_NAME} PRIVATE SPDLOG_ACTIVE_LEVEL=0)
target_link_libraries(${TARGET_NAME} PUBLIC xbatconfig util spdlog pthread fmt concurrentqueue asio protobuf::libprotobuf csv OpenXLSX)
target_sources(
        ${TARGET_NAME}
        PRIVATE
        "src/GroupManager.cpp"
        "src/G3000Manager.cpp"
        "src/FirmwareManager.cpp"
        "src/AlarmManager.cpp"
        "src/Group.cpp"
        "src/Battery.cpp"
        "src/HistoryDataManager.cpp"
        "src/Transfer/Sensor.cpp"
        "src/Transfer/XbusManager.cpp"
        "src/Transfer/Xbus.cpp"
        "src/Transfer/Transaction.cpp"
        "src/Transfer/Request.cpp"
        "src/Transfer/Response.cpp"
        # "src/Transfer/DCDCManager.cpp"
        # "src/Transfer/Can.cpp"
        "src/Monitor/Metric.cpp"
        "src/Monitor/MetricManager.cpp"
        "src/Monitor/MetricQueue.cpp"
        "src/Monitor/Telemetry.cpp"
        "src/DischargeManager.cpp"
        "src/RTestRecordManager.cpp"
        # "src/CheckCapacity.cpp"
        "src/Capacity/CanBus.cpp"
        "src/Capacity/CapacityCheck.cpp"
        "src/Capacity/DcManager.cpp"
        "src/Capacity/RecordManager.cpp"
        "src/Capacity/DcRequest.cpp"
        "src/Capacity/DcResponse.cpp"
        "src/Capacity/Common.cpp"
        "src/Capacity/State/StateCharge.cpp"
        "src/Capacity/State/StateChargeWait.cpp"
        "src/Capacity/State/StateD1.cpp"
        "src/Capacity/State/StateDischarge.cpp"
        "src/Capacity/State/StateFrontDischarge.cpp"
        "src/Capacity/State/StateIdle.cpp"
        "src/Capacity/State/StateK.cpp"
        "src/Capacity/State/StateStop.cpp"
        "src/Capacity/State/StateBiz.cpp"
        "src/Capacity/State/StateChargeSmall.cpp"
        "src/Capacity/State/StateChargeConstI.cpp"
        "src/Capacity/State/StateChargeConstV.cpp"
)