include(FetchContent)

FetchContent_Declare(
        fmt
        SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/fmt
)

FetchContent_MakeAvailable(fmt)