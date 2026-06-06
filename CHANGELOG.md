# Changelog

## v1.0.0 (2026-06-06)

### 初始发布

整合"代码随想录"知识星球的 WebServer(kama-webserver) 和 HTTPServer(Kama-HTTPServer) 两个项目，
构建完全自包含的 C++17 高性能 HTTP 服务框架。

#### 核心模块
- **net**: Reactor + epoll + one-loop-per-thread 网络引擎
- **http**: HTTP/1.1 请求解析、响应构建、路由分发（静态+动态正则）
- **middleware**: 中间件管道（before/after），内置 CORS 中间件
- **session**: 服务端会话管理（内存存储）
- **ssl**: SSL/TLS 加密通信（OpenSSL BIO，可选）
- **log**: 异步日志系统（双缓冲 + 异步磁盘写入）
- **cache**: 内存池 + LFU 缓存
- **db**: MySQL 连接池（可选模块）

#### 技术栈
- C++17
- CMake 3.10+
- 零第三方网络库依赖（从 epoll 到 HTTP 全部自研）
