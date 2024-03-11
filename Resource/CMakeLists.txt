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
        "toml/xbus_v3.toml"
        "toml/auth.toml"
        "toml/time.toml"
        "toml/system.toml"
        "toml/gpio.toml"
        "toml/gpio_v3.toml"
        "toml/language.toml"
        "toml/friend.toml"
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
        "misc/S30bond"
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

