set(TARGET_NAME xbatconfig)
add_library(${TARGET_NAME})
set(CMAKE_FIND_LIBRARY_SUFFIXES .a)

set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake;${CMAKE_MODULE_PATH}")
include(openxlsx)
include(spdlog)

target_include_directories(${TARGET_NAME} PUBLIC "include")
target_compile_definitions(${TARGET_NAME} PRIVATE SPDLOG_ACTIVE_LEVEL=0)

target_sources(${TARGET_NAME} PRIVATE
        "src/Config.cpp"
        "src/ConfigGlobal.cpp"
        "src/ConfigAuth.cpp"
        "src/ConfigXbus.cpp"
        "src/ConfigGroup.cpp"
        "src/ConfigTime.cpp"
        "src/ConfigGpio.cpp"
        "src/ConfigSystem.cpp"
        "src/ConfigNorth.cpp"
        "src/ConfigSOC.cpp"
        "src/ConfigLanguage.cpp"
        "src/ConfigLanguageSel.cpp"
        "src/ConfigFriend.cpp"
        "src/ConfigFliter.cpp"
        )
target_compile_features(${TARGET_NAME} PUBLIC cxx_std_17)

# find_package(Xlnt REQUIRED)
target_link_libraries(${TARGET_NAME} PUBLIC util resource_toml OpenXLSX spdlog)
