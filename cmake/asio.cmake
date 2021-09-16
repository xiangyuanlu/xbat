include(FetchContent)

FetchContent_Declare(
    asio 
    SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/asio
)

FetchContent_MakeAvailable(asio)