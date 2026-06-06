#include "http/HttpResponse.h"

namespace http
{

void HttpResponse::appendToBuffer(Buffer* outputBuf) const
{
    // HttpResponse封装的信息格式化输出
    char buf[64];
    snprintf(buf, sizeof buf, "%s %d ", httpVersion_.c_str(), statusCode_);

    outputBuf->append(buf);
    outputBuf->append(statusMessage_);
    outputBuf->append("\r\n");

    if (closeConnection_)
    {
        outputBuf->append("Connection: close\r\n");
    }
    else
    {
        outputBuf->append("Connection: Keep-Alive\r\n");
    }

    // 自动设置 Content-Length（如果未由调用者设置）
    bool hasContentLength = (headers_.find("Content-Length") != headers_.end());
    if (!hasContentLength && !body_.empty())
    {
        snprintf(buf, sizeof buf, "Content-Length: %zu\r\n", body_.size());
        outputBuf->append(buf);
    }

    for (const auto& header : headers_)
    {
        outputBuf->append(header.first);
        outputBuf->append(": ");
        outputBuf->append(header.second);
        outputBuf->append("\r\n");
    }
    outputBuf->append("\r\n");

    outputBuf->append(body_);
}

void HttpResponse::setStatusLine(const std::string& version,
                                 HttpStatusCode statusCode,
                                 const std::string& statusMessage)
{
    httpVersion_ = version;
    statusCode_ = statusCode;
    statusMessage_ = statusMessage;
}

} // namespace http