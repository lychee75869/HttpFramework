# 贡献指南

## 代码规范

- C++17 标准
- 类名 PascalCase，成员变量 camelCase_（尾下划线），常量 kPascalCase
- RAII 管理所有资源，禁止裸 new/delete
- 头文件使用 `#pragma once`
- HTTP 层代码在 `namespace http {}` 内，网络层无命名空间

## Commit 规范

采用 Conventional Commits：

```
<type>(<scope>): <subject>
```

| Type | 用途 |
|------|------|
| feat | 新功能/新模块 |
| fix | Bug 修复 |
| refactor | 重构 |
| docs | 文档更新 |
| test | 测试代码 |
| chore | 构建/工具/配置 |

## 提交 PR 前

1. `mkdir build && cd build && cmake .. -DCMAKE_BUILD_TYPE=Release && make -j$(nproc)`
2. 确保 0 warnings
3. 运行测试（如有）

## 模块约束

- **不可修改** `src/net/` 的 Reactor 核心（EventLoop/Poller/EPollPoller/Channel）
- **不可修改** `Buffer::kCheapPrepend = 8`（HTTP 响应构建依赖）
- **ALWAYS** 通过 HttpServer::Get/Post/addRoute 注册路由
