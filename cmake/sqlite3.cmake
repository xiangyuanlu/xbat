include(FetchContent)

FetchContent_Declare(
    sqlite3 
    SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/sqlite-3.39.0
)

FetchContent_MakeAvailable(sqlite3)