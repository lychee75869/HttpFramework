# 缓存与内存池子系统 — LFU 缓存 + 定长内存池

file(GLOB CACHE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cc)

add_library(cache_lib SHARED ${CACHE_SOURCES})

target_link_libraries(cache_lib pthread)
