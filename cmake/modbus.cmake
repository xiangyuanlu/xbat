include(FetchContent)

FetchContent_Declare(
        modbus
        SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/modbus
)

FetchContent_MakeAvailable(modbus)