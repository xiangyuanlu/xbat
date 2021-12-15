set(TARGET_NAME "sqlite")

add_library(${TARGET_NAME})

target_include_directories(${TARGET_NAME} PUBLIC "./include"  "./sqlite3")
target_sources(${TARGET_NAME} PRIVATE
        "sqlite3/sqlite3.c"
        "src/Backup.cpp"
        "src/Column.cpp"
        "src/Database.cpp"
        "src/Exception.cpp"
        "src/Statement.cpp"
        "src/Transaction.cpp"
)


