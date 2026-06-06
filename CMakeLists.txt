# ============================================================
# HttpFramework - 完全自包含的 C++17 高性能 HTTP 服务框架
# ============================================================
cmake_minimum_required(VERSION 3.10)
project(HttpFramework)

# C++17 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 可选模块开关
option(BUILD_WITH_SSL   "Build with OpenSSL/TLS support"  ON)
option(BUILD_WITH_MYSQL "Build with MySQL support"        OFF)
option(BUILD_EXAMPLES   "Build example applications"      ON)

# 全局 include 路径
include_directories(${PROJECT_SOURCE_DIR}/include)
include_directories(${PROJECT_SOURCE_DIR}/include/http)
include_directories(${PROJECT_SOURCE_DIR}/include/middleware)
include_directories(${PROJECT_SOURCE_DIR}/include/router)
include_directories(${PROJECT_SOURCE_DIR}/include/session)
include_directories(${PROJECT_SOURCE_DIR}/include/ssl)
include_directories(${PROJECT_SOURCE_DIR}/include/utils)

# 输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)

# 全局链接库
set(LIBS pthread)

# 基础子模块（无额外依赖）
add_subdirectory(src/net)
add_subdirectory(src/log)
add_subdirectory(src/cache)

# HTTP 层（依赖 net_lib）
add_subdirectory(src/http)

# 中间件（依赖 http_lib）
add_subdirectory(src/middleware)

# 会话管理（依赖 http_lib）
add_subdirectory(src/session)

# SSL/TLS 加密层（依赖 net_lib + OpenSSL）
if(BUILD_WITH_SSL)
    find_package(OpenSSL QUIET)
    if(OPENSSL_FOUND)
        message(STATUS "OpenSSL found: ${OPENSSL_VERSION}")
        add_subdirectory(src/ssl)
        add_compile_definitions(HTTP_FRAMEWORK_SSL)
    else()
        message(WARNING "OpenSSL not found. SSL/TLS support disabled.")
        message(WARNING "Install with: sudo apt-get install libssl-dev")
    endif()
endif()

# 数据库连接池（依赖 MySQL Connector/C++）
if(BUILD_WITH_MYSQL)
    find_library(MYSQLCPPCONN_LIBRARY
        NAMES mysqlcppconn mysqlcppconn8
        PATHS /usr/lib /usr/lib64 /usr/local/lib)
    if(MYSQLCPPCONN_LIBRARY)
        message(STATUS "MySQL Connector/C++ found: ${MYSQLCPPCONN_LIBRARY}")
        add_subdirectory(src/db)
    else()
        message(WARNING "MySQL Connector/C++ not found. DB support disabled.")
    endif()
endif()

# 主可执行文件（HTTP 服务入口）
add_executable(HttpFramework src/main.cpp)
target_link_libraries(HttpFramework
    -Wl,--no-as-needed
    http_lib middleware_lib session_lib log_lib cache_lib net_lib
    -Wl,--as-needed
    pthread
)

# 示例应用（需要 MySQL）
if(BUILD_EXAMPLES AND BUILD_WITH_MYSQL)
    add_subdirectory(apps/GomokuServer)
elseif(BUILD_EXAMPLES)
    message(STATUS "GomokuServer requires MySQL (BUILD_WITH_MYSQL=ON). Skipping.")
endif()
