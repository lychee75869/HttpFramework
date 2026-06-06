# 网络引擎层 — Reactor + epoll + one-loop-per-thread
# 无内部依赖，仅依赖 pthread

file(GLOB NET_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cc)

add_library(net_lib SHARED ${NET_SOURCES})

target_link_libraries(net_lib pthread)
