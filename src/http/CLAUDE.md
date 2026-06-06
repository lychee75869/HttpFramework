# HTTP 协议层 (src/http/)

HTTP/1.1 协议实现，包含请求解析、响应构建、路由分发、中间件管道。
依赖 src/net/（Buffer, TcpConnection, Timestamp）。

## 请求解析状态机 (HttpContext)

状态转换：kExpectRequestLine → kExpectHeaders → kExpectBody → kGotAll

- 解析由 Buffer 提供数据（peek/findCRLF/retrieve/retrieveUntil/readableBytes）
- 请求行：METHOD SP PATH SP VERSION CRLF
- 请求头：Key: Value CRLF（直到空行 CRLF）
- 请求体：根据 Content-Length 读取指定字节数（当前实现不处理 chunked）
- parseRequest() 可被多次调用处理分片到达的数据（状态机保持中间态）
- gotAll() 为 true 时，HttpServer 调用 onRequest() → 重置 state_

## HttpServer 核心流程

1. start() → server_.start() (Acceptor 开始监听) → mainLoop_.loop() (进入事件循环)
2. 新连接 → onConnection() → conn->setContext(HttpContext()) (存储 per-connection 状态)
3. 数据到达 → onMessage() → 从 conn 的 context 取出 HttpContext → parseRequest()
4. 解析完成 → onRequest() → handleRequest()（中间件 → 路由 → 中间件）→ 发送响应

## 上下文存储

- 使用 std::any (C++17) 替代 Muduo 的 std::any
- 在 onConnection 中设置：conn->setContext(HttpContext())
- 在 onMessage 中取出：std::any_cast<HttpContext>(conn->getMutableContext())
- 每个连接拥有独立的 HttpContext（通过 TcpConnection 的 context_ 成员）
- HttpContext 是值类型，存储在 std::any 中

## 路由规则

Router 使用两层匹配：
1. **精确匹配优先**：unordered_map<RouteKey, Handler>，Method + Path 完全匹配
2. **动态路由回退**：std::vector<RegexEntry>，按注册顺序匹配
   - 路径模式 /:param 自动转换为正则 ([^/]+)
   - 匹配后将捕获组存入 HttpRequest::pathParameters_
   - 正则编译在注册时完成（注册顺序无关，因为精确匹配优先）

RouterHandler（对象式）vs HandlerCallback（函数式）两种注册方式，
分别存储在不同的容器中，查找时先 Handler 再 Callback。

## 中间件链 (MiddlewareChain)

- processBefore：按添加顺序 (m1 → m2 → m3) 正向遍历
- processAfter：按添加顺序的逆序 (m3 → m2 → m1) 反向遍历
- 中间件可以修改 HttpRequest（before）和 HttpResponse（after）

## 已知陷阱 — CRITICAL

**CORS 中间件的异常控制流**
CorsMiddleware::before() 在检测到 OPTIONS 预检请求时，直接 throw HttpResponse 对象。
这不是 Bug — 是故意用异常截断请求流，让 handleRequest() 的 catch 块捕获并直接返回。
如果去除这个异常，OPTIONS 请求会继续路由匹配，导致 404。
不要将此改为 return 或 error code 模式。

**HttpResponse::appendToBuffer 的序列化方式**
响应内容通过多次 outputBuf->append() 调用逐步构建：
状态行 → 头部（逐个 key: value）→ 空行 → 响应体
每个 append 调用依赖于 Buffer 的 writable 空间自动扩展。

**HttpRequest::swap 用于 reset**
HttpContext::reset() 通过 swap 清空 HttpRequest，比逐字段清除更高效且保证完整性。
新增字段时必须同步更新 swap() 方法。
