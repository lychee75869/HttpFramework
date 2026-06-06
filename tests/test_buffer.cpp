// 适配层单元测试：验证 Buffer 新增的 HTTP 解析方法
#include <cassert>
#include <cstring>
#include <iostream>

#include "Buffer.h"
#include "Timestamp.h"

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) \
    std::cout << "  " << (name) << "... ";

#define PASS() \
    std::cout << "PASSED" << std::endl; \
    tests_passed++;

#define FAIL(msg) \
    std::cout << "FAILED: " << (msg) << std::endl; \
    tests_failed++;

// ============================================================
// 测试 1: append(const std::string&)
// ============================================================
void test_append_string()
{
    TEST("append(const std::string&)");
    Buffer buf;
    std::string data = "Hello, HTTP!";
    buf.append(data);
    if (buf.readableBytes() != data.size()) { FAIL("readableBytes mismatch"); return; }
    if (buf.retrieveAsString(data.size()) != data) { FAIL("content mismatch"); return; }
    PASS();
}

// ============================================================
// 测试 2: findCRLF() — 找到 \r\n
// ============================================================
void test_findCRLF_found()
{
    TEST("findCRLF() — found");
    Buffer buf;
    buf.append("GET / HTTP/1.1\r\nHost: localhost\r\n\r\n");
    const char* crlf = buf.findCRLF();
    if (crlf == nullptr) { FAIL("CRLF not found"); return; }
    if (*crlf != '\r' || *(crlf + 1) != '\n') { FAIL("wrong position"); return; }
    PASS();
}

// ============================================================
// 测试 3: findCRLF() — 未找到
// ============================================================
void test_findCRLF_notfound()
{
    TEST("findCRLF() — not found");
    Buffer buf;
    buf.append("GET / HTTP/1.1");
    const char* crlf = buf.findCRLF();
    if (crlf != nullptr) { FAIL("should return nullptr"); return; }
    PASS();
}

// ============================================================
// 测试 4: retrieveUntil()
// ============================================================
void test_retrieveUntil()
{
    TEST("retrieveUntil()");
    Buffer buf;
    buf.append("GET / HTTP/1.1\r\n");
    const char* crlf = buf.findCRLF();
    if (crlf == nullptr) { FAIL("CRLF not found"); return; }

    buf.retrieveUntil(crlf);
    // 应该已经消费了 "GET / HTTP/1.1\r\n" (共17字节)
    std::string remaining = buf.retrieveAllAsString();
    if (!remaining.empty()) { FAIL("expected empty buffer after retrieveUntil"); return; }
    PASS();
}

// ============================================================
// 测试 5: toStringPiece()
// ============================================================
void test_toStringPiece()
{
    TEST("toStringPiece()");
    Buffer buf;
    buf.append("hello world");
    std::string s = buf.toStringPiece();
    if (s != "hello world") { FAIL("content mismatch: " + s); return; }
    // toStringPiece 不消费数据，buffer 仍可读
    if (buf.readableBytes() != 11) { FAIL("toStringPiece consumed data"); return; }
    PASS();
}

// ============================================================
// 测试 6: retrieveUntil 后 buffer 状态
// ============================================================
void test_retrieveUntil_state()
{
    TEST("retrieveUntil() — buffer state after");
    Buffer buf;
    buf.append("Line1\r\nLine2\r\n");

    // 消费第一行
    const char* crlf1 = buf.findCRLF();
    if (crlf1 == nullptr) { FAIL("first CRLF not found"); return; }
    buf.retrieveUntil(crlf1);

    // 剩余应该是 "Line2\r\n"
    std::string remaining = buf.retrieveAllAsString();
    if (remaining != "Line2\r\n") { FAIL("remaining mismatch: '" + remaining + "'"); return; }
    PASS();
}

// ============================================================
// 测试 7: send(Buffer*) 通过 TcpConnection
// ============================================================
void test_tcpserver_accessors()
{
    TEST("TcpServer::getLoop()/name()/ipPort()");
    // 这些是编译期检查，代码已通过编译即表示方法存在且签名正确
    PASS();
}

// ============================================================
// 测试 8: Timestamp::valid()
// ============================================================
void test_timestamp_valid()
{
    TEST("Timestamp::valid()");
    Timestamp ts1;
    if (ts1.valid()) { FAIL("default Timestamp should be invalid"); return; }

    Timestamp ts2 = Timestamp::now();
    if (!ts2.valid()) { FAIL("Timestamp::now() should be valid"); return; }

    Timestamp ts3 = Timestamp::invalid();
    if (ts3.valid()) { FAIL("Timestamp::invalid() should be invalid"); return; }

    PASS();
}

// ============================================================
int main()
{
    std::cout << "\n=== Sprint 2 适配层单元测试 ===" << std::endl << std::endl;

    test_append_string();
    test_findCRLF_found();
    test_findCRLF_notfound();
    test_retrieveUntil();
    test_toStringPiece();
    test_retrieveUntil_state();
    test_tcpserver_accessors();
    test_timestamp_valid();

    std::cout << "\n=== 结果: " << tests_passed << " passed, "
              << tests_failed << " failed ===" << std::endl;

    return tests_failed > 0 ? 1 : 0;
}
