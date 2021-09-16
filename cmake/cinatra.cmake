include(FetchContent)

FetchContent_Declare(
    cinatra 
    SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/cinatra
)

FetchContent_MakeAvailable(cinatra)