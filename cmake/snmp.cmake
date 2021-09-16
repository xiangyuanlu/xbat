include(FetchContent)

FetchContent_Declare(
        snmp
        SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/snmp
)

FetchContent_MakeAvailable(snmp)