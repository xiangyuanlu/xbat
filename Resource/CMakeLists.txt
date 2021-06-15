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
        "toml/ntp.toml"
        "toml/timezone.toml"
)

#cmrc_add_resource_library(
#        resource_misc
#        NAMESPACE
#        misc
#        WHENCE
#        misc
#        PREFIX
#        misc
#        "misc/S68xassets"
#
#)


