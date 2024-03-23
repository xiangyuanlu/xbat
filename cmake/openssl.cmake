include(FetchContent)

FetchContent_Declare(
    openssl 
    SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/openssl-3.2.1
)

FetchContent_MakeAvailable(openssl)