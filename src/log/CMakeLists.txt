# 异步日志子系统 — 双缓冲 + 异步磁盘写入

file(GLOB LOG_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cc)

add_library(log_lib SHARED ${LOG_SOURCES})

target_link_libraries(log_lib pthread)
