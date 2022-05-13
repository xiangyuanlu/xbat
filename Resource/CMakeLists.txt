set(TARGETNAME resource)

include(CMakeRC.cmake)
cmrc_add_resource_library(
        resource_toml
        NAMESPACE
        toml
        WHENCE
        toml
        PREFIX
        toml
        "toml/global.toml"
        "toml/group.toml"
        "toml/north.toml"
        "toml/xbus.toml"
        "toml/auth.toml"
        "toml/time.toml"
        "toml/system.toml"
        "toml/gpio.toml"
)

cmrc_add_resource_library(
        resource_misc
        NAMESPACE
        misc
        WHENCE
        misc
        PREFIX
        misc
        "misc/S45app"
)

cmrc_add_resource_library(
        resource_csv
        NAMESPACE
        csv
        WHENCE
        csv
        PREFIX
        csv
        "csv/modbus.csv"
        "csv/snmp.csv"
        "csv/Group.xlsx"
)

cmrc_add_resource_library(
        resource_ssl
        NAMESPACE
        ssl
        WHENCE
        ssl
        PREFIX
        ssl
        "ssl/server.crt"
        "ssl/server.key"
)