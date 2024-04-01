include(FetchContent)

FetchContent_Declare(
    protobuf 
    SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/protobuf-3.18.0/cmake
   
)

FetchContent_MakeAvailable(protobuf)