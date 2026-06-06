# 网络引擎层 (src/net/)

基于 Reactor 模式的高性能网络引擎，使用 epoll (LT 模式) + one-loop-per-thread 模型。
这是整个框架的最底层，不依赖框架内任何其他模块，仅依赖 pthread。

## 线程模型 — DO NOT VIOLATE

- 每个 EventLoop 绑定创建它的线程，通过 thread_local t_loopInThisThread 检查
- 跨线程操作 EventLoop 必须使用：
  - runInLoop(cb)：若在当前线程立即执行，否则调用 queueInLoop
  - queueInLoop(cb)：将 cb 放入 pendingFunctors_，通过 eventfd 唤醒目标线程
- Channel 的回调保证在 Channel 所属的 EventLoop 线程中执行
- TcpConnection 的回调保证在其 EventLoop 线程中执行
- **NEVER** 绕过上述机制直接跨线程操作

## 架构核心：事件循环 (EventLoop)

EventLoop::loop() 每次迭代：
1. poller_->poll(kPollTimeMs=10s, &activeChannels_)
2. 对每个 active channel 调用 channel->handleEvent(pollReturnTime)
3. doPendingFunctors() — 用 swap 技巧在锁外执行回调，避免死锁

EventLoop 拥有：
- unique_ptr<Poller> poller_        — 多路复用（EPollPoller）
- unique_ptr<TimerQueue> timerQueue_ — 定时器（timerfd）
- int wakeupFd_ + Channel           — 跨线程唤醒（eventfd）

## 连接生命周期 (TcpConnection)

状态机：kDisconnected → kConnecting → kConnected → kDisconnecting → kDisconnected

关键点：
- TcpConnection 使用 shared_ptr + enable_shared_from_this — 因为其生命周期由
  TcpServer(TcpConnectionPtr) 和 EventLoop(channel->tie(weak_ptr)) 共同管理
- Channel::tie() 存储 weak_ptr，在 handleEvent 时 lock()，
  若已销毁则安全跳过 — 这是防止 use-after-free 的核心机制
- TcpConnection::connectEstablished() 在 subLoop 线程中执行（由 TcpServer::newConnection 通过 runInLoop 调度）
- TcpConnection::connectDestroyed() 在 subLoop 线程中执行（由 TcpServer::removeConnectionInLoop 通过 queueInLoop 调度）

## 连接建立流程

mainLoop Acceptor 收到新连接
  → Acceptor::handleRead() → accept4() 获得 connfd（非阻塞+close-on-exec）
  → NewConnectionCallback_(connfd, peerAddr) = TcpServer::newConnection
  → 从线程池 round-robin 选取 subLoop
  → 创建 TcpConnection(ioLoop, name, sockfd, localAddr, peerAddr)
  → ioLoop->runInLoop(connectEstablished) ← 跨线程调度
  → subLoop 被 eventfd 唤醒 → doPendingFunctors()
  → TcpConnection::connectEstablished()
    → channel_.enableReading() — 在 subLoop 注册 EPOLLIN
    → connectionCallback_(shared_from_this()) — 用户回调

## 数据读取流程

subLoop epoll_wait 返回 EPOLLIN
  → Channel::handleEvent() → TcpConnection::handleRead()
  → inputBuffer_.readFd(fd) — 使用 readv() + 64KB 栈缓冲提升效率
  → messageCallback_(shared_from_this(), &inputBuffer_, receiveTime)

## Buffer 设计约束 — CRITICAL

内存布局：| prependable (8B) | readable data | writable space |
          ↑ readerIndex_   ↑ writerIndex_  ↑ buffer_.size()

- kCheapPrepend = 8，不可修改。HTTP 层依赖此区域在响应前插入头部
- readerIndex_ 最小值为 kCheapPrepend（8），不可设为 0
- retrieve() 系列方法只修改 readerIndex_，不移动数据
- retrieveUntil(const char* end) — 将 readerIndex_ 直接跳到 end 指针位置
- findCRLF() — 在可读区域查找 \r\n，返回指针或 nullptr
- append() 只追加到 writable 区域，不会插入到 prependable 区域

新增方法（为 HTTP 层添加，原 WebServer 无）：
- findCRLF() / retrieveUntil() / toStringPiece() / append(const string&)

## TcpServer 回调链

TcpServer 接收用户回调 → 保存在成员变量 → 在 newConnection() 中转发给 TcpConnection
  connectionCallback_  → TcpConnection::connectionCallback_
  messageCallback_     → TcpConnection::messageCallback_
  writeCompleteCallback_ → TcpConnection::writeCompleteCallback_

## TcpConnection::send() 行为

- 若在所属 EventLoop 线程中：直接调用 sendInLoop()
- 若在其他线程：通过 runInLoop(sendInLoop) 调度
- sendInLoop：先尝试直接 ::write()，若部分写入则将剩余数据放入 outputBuffer_，
  并注册 EPOLLOUT 事件等待可写

## 已知陷阱
- TcpServer 没有公开 getLoop()/name()/ipPort()，这些是整合时为 HttpServer 新增的
  — 参见整合计划 docs/integration-plan.md
- TcpConnection 的 context_ 是 std::any（C++17），用于存储 HttpContext，替代 Muduo 的 boost::any
- sendFile() 方法使用 Linux sendfile() 零拷贝，不支持其他平台
- writeCompleteCallback 在 outputBuffer_ 完全发送后才触发，不是每次 ::write() 后
