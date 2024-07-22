include(FetchContent)

FetchContent_Declare(
    protobuf 
    SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/protobuf-25.1
)

FetchContent_MakeAvailable(protobuf)