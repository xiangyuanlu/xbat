include(FetchContent)

FetchContent_Declare(
        sqlite
        SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/sqlite
)

FetchContent_MakeAvailable(sqlite)