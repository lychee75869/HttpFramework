// Verify net layer: TcpServer + TcpConnection work
#include "TcpServer.h"
#include "EventLoop.h"
#include "InetAddress.h"
#include "Logger.h"
#include <iostream>

class EchoServer {
public:
    EchoServer(EventLoop* loop, const InetAddress& addr)
        : server_(loop, addr, "EchoServer"), loop_(loop)
    {
        server_.setConnectionCallback(
            [this](const TcpConnectionPtr& conn) {
                if (conn->connected())
                    std::cout << "[UP] " << conn->peerAddress().toIpPort() << std::endl;
                else
                    std::cout << "[DOWN]" << std::endl;
            });
        server_.setMessageCallback(
            [this](const TcpConnectionPtr& conn, Buffer* buf, Timestamp) {
                std::string msg = buf->retrieveAllAsString();
                std::cout << "[RECV] " << msg;
                conn->send(msg);
            });
    }
    void start() { server_.start(); }

private:
    TcpServer server_;
    EventLoop* loop_;
};

int main(int argc, char* argv[]) {
    int port = argc > 1 ? std::stoi(argv[1]) : 9093;
    EventLoop loop;
    InetAddress addr(port);
    EchoServer server(&loop, addr);
    std::cout << "Echo server on port " << port << std::endl;
    server.start();
    loop.loop();
    return 0;
}
