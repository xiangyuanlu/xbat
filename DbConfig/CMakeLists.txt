set(TARGET_NAME dbConfig)
add_library(${TARGET_NAME})

set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake;${CMAKE_MODULE_PATH}")
include(sqlite)

target_include_directories(${TARGET_NAME} PUBLIC
        "include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/sqlite/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/sqlite/sqlite3"
        )

target_sources(${TARGET_NAME} PRIVATE
        "src/db.cc"
        "src/sqlite_util.cc"
        )
target_compile_features(${TARGET_NAME} PUBLIC cxx_std_17)

# find_package(Xlnt REQUIRED)
target_link_libraries(${TARGET_NAME} PUBLIC xbatconfig sqlite dl)
