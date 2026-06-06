# SSL/TLS 加密层 (src/ssl/)

基于 OpenSSL BIO 的自定义加密层，在 TCP 连接之上提供 TLS 加密传输。
依赖 src/net/（TcpConnection, Buffer）和 OpenSSL。

## 架构：为什么用内存 BIO 而非 socket BIO

标准 OpenSSL 做法是 SSL_set_fd(ssl, sockfd)，由 OpenSSL 直接读写 socket。
本项目使用**内存 BIO**（BIO_s_mem），自建 bioRead/bioWrite 桥接：
- bioRead：TcpConnection 的 socket 数据 → OpenSSL 解密
- bioWrite：OpenSSL 加密数据 → TcpConnection::send() 发送

这样设计的原因：项目使用非阻塞 I/O + epoll，OpenSSL 的 socket BIO 在非阻塞模式下
EAGAIN/WANT_READ 处理复杂。内存 BIO 让我们完全控制读写时机，与 epoll 事件循环更好集成。

## 数据流详解

**接收（解密）路径：**
1. TcpConnection 收到密文 → messageCallback → SslConnection::onRead()
2. 密文写入 readBuffer_ → BIO_write(rbio, ciphertext, len)
3. SSL_read(ssl, plaintext, size) → 解密
4. 解密后的明文写入 decryptedBuffer_
5. HttpServer::onMessage 从 decryptedBuffer_ 读取明文进行 HTTP 解析

**发送（加密）路径：**
1. 上层调用 TcpConnection::send(data, len)
2. SslConnection 拦截 → SSL_write(ssl, data, len)
3. OpenSSL 加密 → 输出到 wbio（内存 BIO）
4. bioWrite 回调 → 从 wbio 读取密文 → writeBuffer_
5. conn_->send(&writeBuffer_) 通过 TCP 发送密文

## 关键 Buffer（3 个独立的 Buffer 成员）

| Buffer | 作用 | 所有权 |
|--------|------|--------|
| readBuffer_ | 暂存从 TCP 收到的密文 | SslConnection |
| writeBuffer_ | 暂存待发送的密文 | SslConnection |
| decryptedBuffer_ | 存储解密后的明文（交给 HttpServer 处理）| SslConnection |

这三个 Buffer 在整合后使用 src/net/Buffer.h（非 Muduo Buffer），类型一致。

## SSL 连接状态机

HANDSHAKE → ESTABLISHED → SHUTDOWN → ERROR

- startHandshake()：在 onConnection 中调用，启动 SSL_accept
- SSL_accept 可能需要多次握手（非阻塞模式下返回 WANT_READ/WANT_WRITE）
- isHandshakeCompleted()：HttpServer::onMessage 检查，握手未完成则暂不处理 HTTP 数据
- 握手完成后，之后的 onMessage 调用 SSL_read 解密再传递给 HTTP 解析

## SslConnection 生命周期

- 创建于 HttpServer::onConnection()（当 conn->connected() 且 useSSL_ == true 时）
- 存储在 HttpServer::sslConns_ map 中（key = TcpConnectionPtr）
- 销毁于连接断开时（sslConns_.erase(conn)）
- 持有 TcpConnection 的 weak_ptr，不延长 TCP 连接生命周期

## 已知陷阱

- SSL 握手期间 onMessage 可能被多次调用，每次都要检查 isHandshakeCompleted()
- bioRead 的回调中，bioMethod_ 的指针转换假定是 SslConnection*，
  不要更改 BIO 的 callback 参数结构
- SslConfig 必须在调用 server.start() 之前通过 setSslConfig() 设置，
  之后修改无效（SSL_CTX 已初始化）
- OpenSSL 初始化在 SslContext 中处理，SSL_library_init() 和 OpenSSL_add_all_algorithms()
  只调用一次
- 当前仅支持 TLS 服务端模式，不支持客户端证书验证
