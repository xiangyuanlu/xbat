set(TARGET_NAME "modbus")

add_library(${TARGET_NAME})

target_include_directories(${TARGET_NAME} PUBLIC "./")
target_sources(${TARGET_NAME} PRIVATE
        "modbus.c"
        "modbus-data.c"
        "modbus-rtu.c"
        "modbus-tcp.c"
)


