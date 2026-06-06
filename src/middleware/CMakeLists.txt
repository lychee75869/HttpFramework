# 中间件链 — before/after 管道，CORS

file(GLOB MIDDLEWARE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

add_library(middleware_lib SHARED ${MIDDLEWARE_SOURCES})

target_link_libraries(middleware_lib http_lib pthread)
