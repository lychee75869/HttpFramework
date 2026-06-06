# HTTP 协议层 — 请求解析、响应构建、路由分发
# 依赖 net_lib

file(GLOB HTTP_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

add_library(http_lib SHARED ${HTTP_SOURCES})

target_link_libraries(http_lib net_lib pthread)
