#pragma once

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <unordered_map>

#include "TcpServer.h"
#include "EventLoop.h"
#include "Logger.h"

#include "HttpContext.h"
#include "HttpRequest.h"
#include "HttpResponse.h"
#include "../router/Router.h"
#include "../session/SessionManager.h"
#include "../middleware/MiddlewareChain.h"
#include "../middleware/cors/CorsMiddleware.h"

#ifdef HTTP_FRAMEWORK_SSL
#include "../ssl/SslConnection.h"
#include "../ssl/SslContext.h"
#endif

class HttpRequest;
class HttpResponse;

namespace http
{

class HttpServer : noncopyable
{
public:
    using HttpCallback = std::function<void (const http::HttpRequest&, http::HttpResponse*)>;

    HttpServer(int port,
               const std::string& name,
               bool useSSL = false,
               TcpServer::Option option = TcpServer::kNoReusePort);

    ~HttpServer();  // 显式声明，在 .cpp 中定义（unique_ptr 成员需完整类型）

    void setThreadNum(int numThreads)
    {
        server_.setThreadNum(numThreads);
    }

    void start();

    EventLoop* getLoop() const
    {
        return server_.getLoop();
    }

    void setHttpCallback(const HttpCallback& cb)
    {
        httpCallback_ = cb;
    }

    void Get(const std::string& path, const HttpCallback& cb)
    {
        router_.registerCallback(HttpRequest::kGet, path, cb);
    }

    void Get(const std::string& path, router::Router::HandlerPtr handler)
    {
        router_.registerHandler(HttpRequest::kGet, path, handler);
    }

    void Post(const std::string& path, const HttpCallback& cb)
    {
        router_.registerCallback(HttpRequest::kPost, path, cb);
    }

    void Post(const std::string& path, router::Router::HandlerPtr handler)
    {
        router_.registerHandler(HttpRequest::kPost, path, handler);
    }

    void addRoute(HttpRequest::Method method, const std::string& path, router::Router::HandlerPtr handler)
    {
        router_.addRegexHandler(method, path, handler);
    }

    void addRoute(HttpRequest::Method method, const std::string& path, const router::Router::HandlerCallback& callback)
    {
        router_.addRegexCallback(method, path, callback);
    }

    void setSessionManager(std::unique_ptr<session::SessionManager> manager)
    {
        sessionManager_ = std::move(manager);
    }

    session::SessionManager* getSessionManager() const
    {
        return sessionManager_.get();
    }

    void addMiddleware(std::shared_ptr<middleware::Middleware> middleware)
    {
        middlewareChain_.addMiddleware(middleware);
    }

#ifdef HTTP_FRAMEWORK_SSL
    void enableSSL(bool enable)
    {
        useSSL_ = enable;
    }

    void setSslConfig(const ssl::SslConfig& config);
#endif

private:
    void initialize();

    void onConnection(const TcpConnectionPtr& conn);
    void onMessage(const TcpConnectionPtr& conn,
                   Buffer* buf,
                   Timestamp receiveTime);
    void onRequest(const TcpConnectionPtr&, const HttpRequest&);

    void handleRequest(const HttpRequest& req, HttpResponse* resp);

private:
    InetAddress                           listenAddr_;
    TcpServer                             server_;
    EventLoop                             mainLoop_;
    HttpCallback                          httpCallback_;
    router::Router                        router_;
    std::unique_ptr<session::SessionManager> sessionManager_;
    middleware::MiddlewareChain           middlewareChain_;

#ifdef HTTP_FRAMEWORK_SSL
    std::unique_ptr<ssl::SslContext>      sslCtx_;
    bool                                  useSSL_ = false;
    std::map<TcpConnectionPtr, std::unique_ptr<ssl::SslConnection>> sslConns_;
#endif
};

} // namespace http
