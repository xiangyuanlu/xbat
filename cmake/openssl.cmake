include(FetchContent)

FetchContent_Declare(
    openssl 
    SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/openssl-1.1.1k
)

FetchContent_MakeAvailable(openssl)