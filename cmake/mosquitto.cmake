include(FetchContent)

FetchContent_Declare(
    mosquitto 
    SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/mosquitto-2.0.14
)

FetchContent_MakeAvailable(mosquitto)