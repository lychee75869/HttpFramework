# HttpFramework

完全自包含的 C++17 高性能 HTTP 服务框架。从 epoll 网络引擎到 HTTP 协议解析全部自主实现，零第三方网络库依赖。

## 构建命令
# 标准构建
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# 可选模块开关
cmake .. -DBUILD_WITH_SSL=OFF      # 禁用 SSL/TLS
cmake .. -DBUILD_WITH_MYSQL=OFF    # 禁用 MySQL（默认关闭）
cmake .. -DBUILD_EXAMPLES=OFF      # 不编译示例应用

# 运行服务
./bin/HttpFramework                # HTTP 服务（8080 端口）
./bin/gomoku-server                # 五子棋示例应用

## 目录结构
src/
├── net/        # 网络引擎层 — Reactor + epoll + one-loop-per-thread
├── http/       # HTTP 协议层 — 请求解析、响应构建、路由分发
├── middleware/ # 中间件链 — before/after 管道，CORS
├── session/    # 会话管理 — 服务端 Session（内存存储）
├── ssl/        # SSL/TLS — OpenSSL BIO 加密层
├── log/        # 异步日志 — 双缓冲 + 异步磁盘写入
├── cache/      # 内存池 + LFU 缓存
├── db/         # MySQL 连接池（可选模块）
└── utils/      # FileUtil, JsonUtil, MysqlUtil
apps/GomokuServer/  # 五子棋 AI 对战示例
docs/               # 架构文档、API 参考
tests/              # 单元测试

## 模块依赖层次
apps/       ← 应用层
http/       ← HTTP 协议层（依赖 net/）
middleware/ ← 中间件层（依赖 http/）
session/    ← 会话层（依赖 http/）
ssl/        ← 加密层（依赖 net/ + OpenSSL）
net/        ← 网络引擎层（无内部依赖，仅依赖 pthread）
log/        ← 日志子系统（独立，被所有模块使用）
cache/      ← 缓存子系统（独立）
db/         ← 数据库子系统（独立，依赖 MySQL Connector/C++）

## 线程模型总览
- 主线程运行 mainLoop（EventLoop），仅处理 Acceptor 监听
- subLoop 线程池处理已连接套接字的 I/O（默认 0 = 单线程，主线程兼职工件）
- 跨线程通信：EventLoop::runInLoop() / queueInLoop() + eventfd 唤醒
- 每个 EventLoop 绑定创建它的线程（thread_local 检查）
- TcpConnection 始终在所属 EventLoop 线程中执行回调

## 代码约定
- C++17 标准（std::any, std::string_view, std::optional）
- 类名 PascalCase，成员变量 camelCase_（尾下划线），常量 kPascalCase
- RAII 管理所有资源，禁止裸 new/delete
- 头文件用 #pragma once
- HTTP 层在 namespace http {} 内，网络层无命名空间
- LOG_INFO/LOG_ERROR 等宏来自 src/log/Logger.h（非 Muduo）

## 不可修改区域
- src/net/EventLoop, Poller, EPollPoller, Channel — Reactor 核心，仅可扩展不可重构
- src/net/Buffer 的 prependable 8 字节设计 — HTTP 响应构建依赖此布局
- src/net/TimerQueue 的 timerfd 机制 — 经充分验证，修改风险极高

## 关键约束
- **NEVER** 在非 EventLoop 所属线程直接操作 Channel 或调用 conn->send()
  (send() 内部有 runInLoop 保护，但直接操作 Channel 没有)
- **NEVER** 将 Buffer::readerIndex_ 设置到 kCheapPrepend(8) 之前
- **ALWAYS** 通过 HttpServer::Get/Post/addRoute 注册路由，不要直接操作 Router
- **NEVER** 修改已有数据库 migration（db/ 如将来有持久化存储）

## 已知陷阱
- CorsMiddleware::before() 通过抛出 HttpResponse 异常截断 OPTIONS 请求，
  这不是 Bug，是有意的控制流设计。不要改为 return 或 error code。
- MiddlewareChain::processBefore 正序执行，processAfter 逆序执行
- WebServer 的 FileUtil.h (log/) 和 HTTPServer 的 FileUtil.h (utils/)
  是两个不同文件，功能不同（日志文件写入 vs HTTP 文件读取），不要合并。
- 编译需要 Linux + epoll + timerfd + eventfd，不支持 Windows/macOS

## 参考文档
- 项目起源与整合说明：docs/integration-plan.md
- 架构详细说明：docs/architecture.md
- 从 Muduo 迁移指南：docs/migration_guide.md
