include(FetchContent)

FetchContent_Declare(
    spdlog 
    SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/spdlog
)

FetchContent_MakeAvailable(spdlog)