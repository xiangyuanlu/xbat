cmake_minimum_required(VERSION 3.24)

set(TARGET_NAME xbat)
set(CMAKE_FIND_LIBRARY_SUFFIXES ".a" CACHE STRING "use static library")

project(xbat-V3.1)
add_executable(${TARGET_NAME})


set(COMMIT_HASH "")
set(BRANCH_NAME "")
set(TAG_NAME "")
find_package(Git QUIET)
if(GIT_FOUND)
    execute_process(
            COMMAND ${GIT_EXECUTABLE} log -1 --pretty=format:%H
            OUTPUT_VARIABLE COMMIT_HASH
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
    execute_process(
            COMMAND ${GIT_EXECUTABLE} symbolic-ref --short -q HEAD
            OUTPUT_VARIABLE BRANCH_NAME
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
    execute_process(
            COMMAND ${GIT_EXECUTABLE} describe --tags HEAD
            OUTPUT_VARIABLE TAG_NAME
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
    message(STATUS "GIT_FOUND TRUE")
endif()
message(STATUS "Git version is ${BRANCH_NAME}:${COMMIT_HASH}:${TAG_NAME}")


configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/version.h.tmpl
        ${CMAKE_CURRENT_SOURCE_DIR}/Version/version.h
        @ONLY
)

find_package(PkgConfig REQUIRED)
pkg_search_module(PKG_BREAKPAD REQUIRED  "breakpad")


target_sources(${TARGET_NAME} PRIVATE main.cpp)

target_include_directories(
        ${TARGET_NAME}
        PUBLIC
        "include"
        "${PKG_BREAKPAD_INCLUDE_DIRS}"
        "${CMAKE_CURRENT_SOURCE_DIR}/./Config/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/./Web/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/./Bat/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/./North/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/./ThirdParty/asio/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/./ThirdParty/cmdline"
        "${CMAKE_CURRENT_SOURCE_DIR}/./ThirdParty/cinatra/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/./Display")


message(("${PKG_BREAKPAD_INCLUDE_DIRS}"))

target_compile_features(${TARGET_NAME} PUBLIC cxx_std_17)

set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake;${CMAKE_MODULE_PATH}")
include(spdlog)

add_subdirectory(Config)
add_subdirectory(Resource)
add_subdirectory(Util)
add_subdirectory(Bat)
add_subdirectory(Web)
add_subdirectory(North)
add_subdirectory(Display)
# add_subdirectory(DbConfig)

target_compile_definitions(${TARGET_NAME} PRIVATE SPDLOG_ACTIVE_LEVEL=0)

# target_link_libraries(${TARGET_NAME} PRIVATE resource_misc web display bat north util dbConfig breakpad_client pthread spdlog)
target_link_libraries(${TARGET_NAME} PRIVATE resource_misc web display bat north util breakpad_client pthread spdlog)

# target_link_libraries(${TARGET_NAME}  PRIVATE -Wl,-Bstatic z -Wl,-Bdynamic)
target_link_options(${TARGET_NAME} PRIVATE -static)