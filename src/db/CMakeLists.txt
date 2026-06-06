# 数据库连接池 — MySQL Connector/C++（可选模块）

file(GLOB DB_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

add_library(db_lib SHARED ${DB_SOURCES})

# MySQL 依赖在顶层 CMakeLists.txt 中通过 BUILD_WITH_MYSQL 控制
