# HttpFramework

[![Build](https://github.com/lychee75869/HttpFramework/workflows/Build/badge.svg)](https://github.com/lychee75869/HttpFramework/actions)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com/w/cpp/17)
[![Platform: Linux](https://img.shields.io/badge/Platform-Linux-lightgrey.svg)]()

完全自包含的 C++17 高性能 HTTP 服务框架。从底层 epoll 网络引擎到上层 HTTP 协议解析、路由分发、中间件管道、会话管理，全部自主实现，零第三方网络库依赖。

## 特性

- 🚀 基于 Reactor + epoll 的高性能事件驱动引擎（LT 模式）
- 🧵 one-loop-per-thread 多线程模型 + eventfd 跨线程唤醒
- 📡 完整 HTTP/1.1 协议支持（请求解析、响应构建、Keep-Alive）
- 🛤️ 静态路由 + 动态路由（正则匹配，支持 `/users/:id`）
- 🔗 中间件管道（请求前置/响应后置，内置 CORS 中间件）
- 🍪 服务端会话管理（内存存储，可扩展）
- 🔒 SSL/TLS 加密通信（基于 OpenSSL 内存 BIO，可选）
- 🗄️ 数据库连接池（MySQL，可选模块）
- 📝 异步日志系统（双缓冲，异步磁盘写入，支持日志滚动）
- 🧠 内存池 + LFU 缓存
- 🎮 内置五子棋 AI 对战示例应用

## 快速开始

### 环境要求

- **Linux** (kernel 2.6.28+) — 项目使用 epoll / timerfd / eventfd
- GCC 7+ 或 Clang 5+（需支持 C++17）
- CMake 3.10+
- OpenSSL 1.1+（可选，启用 SSL 时需要）
- MySQL Connector/C++ 8.0（可选，启用数据库时需要）

### 编译

```bash
git clone https://github.com/lychee75869/HttpFramework.git
cd HttpFramework
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### CMake 选项

| 选项 | 默认值 | 说明 |
|------|--------|------|
| `BUILD_WITH_SSL` | ON | 编译 SSL/TLS 模块（需 libssl-dev） |
| `BUILD_WITH_MYSQL` | OFF | 编译数据库模块（需 MySQL Connector/C++） |
| `BUILD_EXAMPLES` | ON | 编译示例应用 |

```bash
# 禁用 SSL
cmake .. -DBUILD_WITH_SSL=OFF

# 启用 MySQL + 示例应用
cmake .. -DBUILD_WITH_MYSQL=ON -DBUILD_EXAMPLES=ON
```

### 运行

```bash
# HTTP 服务（默认 8080 端口）
./bin/HttpFramework

# 指定端口
./bin/HttpFramework 9000

# 五子棋示例（需 MySQL）
./bin/gomoku-server
```

### 测试

```bash
curl http://localhost:8080/           # 首页
curl http://localhost:8080/api/hello  # JSON API
curl http://localhost:8080/health     # 健康检查
curl -X POST http://localhost:8080/api/echo -d "hello"  # POST echo
```

## 架构

```
apps/          ← 应用层 (GomokuServer)
http/          ← HTTP 协议层 (请求解析、响应构建、路由)
middleware/    ← 中间件层 (before/after 管道、CORS)
session/       ← 会话层 (服务端 Session)
ssl/           ← 加密层 (OpenSSL BIO)
net/           ← 网络引擎层 (Reactor + epoll)
log/           ← 日志子系统 (异步双缓冲)
cache/         ← 缓存子系统 (内存池 + LFU)
db/            ← 数据库子系统 (MySQL 连接池)
```

## 使用示例

```cpp
#include "http/HttpServer.h"

int main() {
    http::HttpServer server(8080, "MyServer");

    server.Get("/", [](const http::HttpRequest& req, http::HttpResponse* resp) {
        resp->setStatusCode(http::HttpResponse::k200Ok);
        resp->setContentType("text/plain");
        resp->setBody("Hello, HttpFramework!");
    });

    server.start();
    return 0;
}
```

## 项目结构

```
HttpFramework/
├── src/net/        # 网络引擎 (EventLoop, TcpServer, Buffer...)
├── src/http/       # HTTP 协议 (HttpServer, Router, HttpContext...)
├── src/middleware/  # 中间件 (MiddlewareChain, CorsMiddleware)
├── src/session/    # 会话管理 (SessionManager, SessionStorage)
├── src/ssl/        # SSL/TLS (SslConnection, SslContext)
├── src/log/        # 日志 (AsyncLogging, Logger, LogFile)
├── src/cache/      # 缓存 (MemoryPool, LFU)
├── src/db/         # 数据库 (DbConnectionPool)
├── apps/           # 示例应用
├── include/        # 公共头文件
├── tests/          # 测试
└── docs/           # 文档
```

## 致谢

本项目整合自"代码随想录"知识星球的 WebServer(kama-webserver) 和 HTTPServer(Kama-HTTPServer) 两个项目。

## License

MIT License. See [LICENSE](LICENSE) for details.
