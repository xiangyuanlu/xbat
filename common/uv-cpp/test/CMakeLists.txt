# CMakeLists.txt
# Copyright (C) orcaer@yeah.net. All rights reserved.
# Last modified: 2019-9-3

CMAKE_MINIMUM_REQUIRED(VERSION 2.8)

PROJECT(tcpDemo)
set(CMAKE_CXX_STANDARD 11)

include_directories("../libuv1.22.0/include")
include_directories("../uv")
include_directories("./")

aux_source_directory("./" tcpSrc)
aux_source_directory("../uv" uvSrc)

list(APPEND allSrc ${tcpSrc})
list(APPEND allSrc ${uvSrc})

foreach(src ${allSrc})
	if (${src} MATCHES "_test")
		continue()
	endif ()
	list(APPEND execSrc ${src})
endforeach()


link_directories("${PROJECT_SOURCE_DIR}../libuv1.22.0/lib/gcc7.4.0")


add_executable(${PROJECT_NAME} ${execSrc})

target_link_libraries(${PROJECT_NAME} "${PROJECT_SOURCE_DIR}/../libuv1.22.0/lib/gcc7.4.0/libuv.a" pthread)

MESSAGE("building...")

