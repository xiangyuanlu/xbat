include(FetchContent)

FetchContent_Declare(
    sqlite3 
    SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/sqlite-3.45.2
)

FetchContent_MakeAvailable(sqlite3)