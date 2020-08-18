cmake_minimum_required(VERSION 3.11)
project(transfer)
set(CMAKE_CXX_STANDARD 11)
set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)

include_directories("../../../third_party/include")
include_directories("../../..")

aux_source_directory("../.." allSrc)

foreach(src ${allSrc})
    if (${src} MATCHES "_test")
        continue()
    endif ()
    list(APPEND execSrc ${src})
endforeach()

add_library(${PROJECT_NAME} SHARED ${execSrc})