cmake_minimum_required(VERSION 3.11)
project(test)
set(CMAKE_CXX_STANDARD 11)

include_directories("../../../third_party/include")
include_directories("../../../third_party/include/openssl/include")
include_directories("../../../third_party/include/grpc/include")
include_directories("../../../third_party/include/protobuf")
include_directories("../../../third_party/include/minizip")
include_directories("../../../third_party/include/zlib")
include_directories("../../../third_party/include/tinyxml2")
include_directories("../../../lib/http_client")
include_directories("./")
include_directories("../")
include_directories("../json")
include_directories("../sqlite/include/")
include_directories("../sqlite/sqlite3")
include_directories("../../../")

aux_source_directory("../../../lib/log" logSrc)
aux_source_directory("../" commonSrc)
aux_source_directory("./" commonTestSrc)
aux_source_directory("../json" commonJsonSrc)
aux_source_directory("../sqlite/sqlite3" sqlite3Src)
aux_source_directory("../sqlite/src" sqliteSrc)

list(APPEND allSrc ${logSrc})
list(APPEND allSrc ${commonSrc})
list(APPEND allSrc ${commonTestSrc})
list(APPEND allSrc ${sqliteSrc})
list(APPEND allSrc ${sqlite3Src})
list(APPEND allSrc ${commonJsonSrc})

foreach(src ${allSrc})
    if (${src} MATCHES "_test")
        continue()
    endif ()
    list(APPEND execSrc ${src})
endforeach()

link_directories("../../../third_party/lib/x86/release")
add_executable(${PROJECT_NAME} ${execSrc})

#target_link_libraries(${PROJECT_NAME} glog PocoJSON PocoFoundation handy miniexcel
#        paho-mqtt3c-static amqpcpp  grpc++ grpc gpr grpc++_reflection z cares
#        address_sorting protobuf pthread lua dl)

target_link_libraries(${PROJECT_NAME} glog PocoDataSQLite PocoData PocoJSON PocoFoundation minizip tinyxml2 z handy  pthread dl)

