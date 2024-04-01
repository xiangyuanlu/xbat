include(FetchContent)

FetchContent_Declare(
    mosquitto 
    SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/mosquitto-1.6.15
)

FetchContent_MakeAvailable(mosquitto)