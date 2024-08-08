include(FetchContent)

FetchContent_Declare(
        csv
        SOURCE_DIR ${PROJECT_SOURCE_DIR}/ThirdParty/csv-parser
)

FetchContent_MakeAvailable(csv)