include(FetchContent)

FetchContent_Declare(
        concurrentqueue
        SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/concurrentqueue
)

FetchContent_MakeAvailable(concurrentqueue)