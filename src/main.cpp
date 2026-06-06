// ============================================================
// HttpFramework - 统一入口示例
// 整合：异步日志 → 内存池 → LFU缓存 → HTTP 服务
// ============================================================
#include <iostream>
#include <sstream>
#include <string>
#include <sys/stat.h>

#include "http/HttpServer.h"
#include "Logger.h"
#include "AsyncLogging.h"
#include "memoryPool.h"
#include "LFU.h"

// 日志文件滚动大小为 1MB
static const off_t kRollSize = 1 * 1024 * 1024;
AsyncLogging* g_asyncLog = nullptr;

AsyncLogging* getAsyncLog() { return g_asyncLog; }

void asyncLog(const char* msg, int len)
{
    if (g_asyncLog)
    {
        g_asyncLog->append(msg, len);
    }
}

int main(int argc, char* argv[])
{
    // ==========================================
    // 第一步：启动异步日志系统
    // ==========================================
    const std::string logDir = "logs";
    mkdir(logDir.c_str(), 0755);

    std::ostringstream logFilePath;
    logFilePath << logDir << "/" << (argc > 0 ? ::basename(argv[0]) : "HttpFramework");

    AsyncLogging log(logFilePath.str(), kRollSize);
    g_asyncLog = &log;
    Logger::setOutput(asyncLog);
    log.start();
    LOG_INFO << "=== HttpFramework Starting ===";

    // ==========================================
    // 第二步：初始化内存池和 LFU 缓存
    // ==========================================
    memoryPool::HashBucket::initMemoryPool();
    LOG_INFO << "Memory pool initialized";

    const int kCacheCapacity = 100;
    KamaCache::KLfuCache<int, std::string> lfuCache(kCacheCapacity);
    LOG_INFO << "LFU cache initialized (capacity=" << kCacheCapacity << ")";

    // ==========================================
    // 第三步：创建并配置 HTTP 服务
    // ==========================================
    int port = 8080;
    if (argc > 1)
    {
        port = std::stoi(argv[1]);
    }

    http::HttpServer server(port, "HttpFramework");

    // 注册路由：首页
    server.Get("/", [](const http::HttpRequest& req, http::HttpResponse* resp) {
        resp->setStatusCode(http::HttpResponse::k200Ok);
        resp->setStatusMessage("OK");
        resp->setContentType("text/html; charset=utf-8");
        resp->setBody(
            "<html><body>"
            "<h1>HttpFramework</h1>"
            "<p>A self-contained C++17 HTTP server framework.</p>"
            "<ul>"
            "<li>Reactor + epoll network engine</li>"
            "<li>HTTP/1.1 request parsing & response building</li>"
            "<li>Static & dynamic routing</li>"
            "<li>Middleware pipeline</li>"
            "<li>Server-side session management</li>"
            "<li>Async logging with double-buffering</li>"
            "<li>Memory pool & LFU cache</li>"
            "</ul>"
            "<p>Try <a href='/api/hello'>GET /api/hello</a></p>"
            "</body></html>"
        );
    });

    // 注册路由：JSON API
    server.Get("/api/hello", [](const http::HttpRequest& req, http::HttpResponse* resp) {
        resp->setStatusCode(http::HttpResponse::k200Ok);
        resp->setStatusMessage("OK");
        resp->setContentType("application/json");
        resp->setBody("{\"message\": \"Hello from HttpFramework!\", \"version\": \"1.0.0\"}");
    });

    // 注册路由：健康检查
    server.Get("/health", [](const http::HttpRequest& req, http::HttpResponse* resp) {
        resp->setStatusCode(http::HttpResponse::k200Ok);
        resp->setStatusMessage("OK");
        resp->setContentType("application/json");
        resp->setBody("{\"status\": \"healthy\"}");
    });

    // 注册路由：POST 测试
    server.Post("/api/echo", [](const http::HttpRequest& req, http::HttpResponse* resp) {
        resp->setStatusCode(http::HttpResponse::k200Ok);
        resp->setStatusMessage("OK");
        resp->setContentType("application/json");
        resp->setBody("{\"received\": \"" + req.getBody() + "\"}");
    });

    // ==========================================
    // 第四步：启动服务
    // ==========================================
    std::cout << "========================================" << std::endl;
    std::cout << "  HttpFramework v1.0.0" << std::endl;
    std::cout << "  Listening on port " << port << std::endl;
    std::cout << "  Press Ctrl+C to stop" << std::endl;
    std::cout << "========================================" << std::endl;

    server.start();

    // ==========================================
    // 清理
    // ==========================================
    log.stop();
    return 0;
}
