cmake_minimum_required(VERSION 3.11)
project(csv)
set(CMAKE_CXX_STANDARD 11)

include_directories("../include")

aux_source_directory("../src" csvSrc)
aux_source_directory("./" testSrc)

list(APPEND allSrc ${csvSrc})
list(APPEND allSrc ${testSrc})

foreach(src ${allSrc})
    if (${src} MATCHES "_test")
        continue()
    endif ()
    list(APPEND execSrc ${src})
endforeach()

add_executable(${PROJECT_NAME} ${execSrc})

target_link_libraries(${PROJECT_NAME} )

