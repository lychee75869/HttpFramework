# 会话管理 — 服务端 Session（内存存储）

file(GLOB SESSION_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

add_library(session_lib SHARED ${SESSION_SOURCES})

target_link_libraries(session_lib http_lib pthread)
