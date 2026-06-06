# SSL/TLS 加密层 — OpenSSL BIO 加密
# 依赖 OpenSSL 和 net_lib

find_package(OpenSSL REQUIRED)

file(GLOB SSL_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

add_library(ssl_lib SHARED ${SSL_SOURCES})

target_include_directories(ssl_lib PRIVATE ${OPENSSL_INCLUDE_DIR})
target_link_libraries(ssl_lib net_lib ${OPENSSL_LIBRARIES} pthread)
