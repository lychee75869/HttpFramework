# GomokuServer — 五子棋 AI 对战示例应用
# 依赖 http_lib, middleware_lib, session_lib 和 MySQL

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

file(GLOB GOMOKU_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/handlers/*.cpp
)

add_executable(gomoku-server ${GOMOKU_SOURCES})

target_link_libraries(gomoku-server
    http_lib
    middleware_lib
    session_lib
    net_lib
    log_lib
    ${MYSQLCPPCONN_LIBRARY}
    mysqlclient
    pthread
)
