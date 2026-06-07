# 开发规范

## 命名规范

遵循类似 C# 的风格。

| 元素 | 风格 | 示例 |
| --- | --- | --- |
| 命名空间 | PascalCase | `CodeBrowser::Core`, `CodeBrowser::Cdp` |
| 类型 | PascalCase | `SemanticNode`, `NetworkLog` |
| 方法/函数 | PascalCase | `Navigate()`, `GetVersion()` |
| 公共 DTO 成员 | PascalCase | `ElementId`, `ContentType` |
| 局部变量 | camelCase | `networkLog`, `treeResult` |
| 参数 | camelCase | `interactiveOnly`, `baseUrl` |
| 私有成员 | `_camelCase` | `_config`, `_records` |

### 命名示例

```cpp
// ✅ 好
class PageLoader {
public:
    PageSnapshot Load(std::string_view url, Debug::NetworkLog& networkLog) const;
private:
    BrowserConfig _config;
};

// ❌ 不好
class page_loader {
public:
    page_snapshot load(string_view url, Debug::NetworkLog& log) const;
private:
    browser_config cfg;
};
```

## C++ 风格

### 标准

- C++23
- 使用标准库特性：`std::optional`, `std::string_view`, `std::span`, `std::ranges`
- 避免 C++20 之前的模式（如裸指针拥有资源）

### 内存管理

- RAII 用于资源所有权
- 没有拥有所有权的裸 `new`/`delete`
- 使用 `std::unique_ptr` 用于拥有所有权的指针
- 对可选参数使用 `std::optional<T>` 而不是拥有所有权的指针

### 常量正确性

- 在可能的地方和方法中使用 `const`
- 按值返回字符串（调用者拥有）
- `[[nodiscard]]` 用于不应忽略返回值的函数

### 现代化

- 使用 `std::string_view` 用于函数参数（除非调用者需要空终止）
- 使用 `std::span<T>` 用于数组参数
- 使用 `auto` 推导变量类型（当右侧类型明显时）
- 使用基于范围的 for 循环和 `std::ranges`

```cpp
// ✅ 好
const auto extractor = SemanticExtractor{};
auto tree = extractor.Extract(page.Html, page.Url, interactiveOnly);

for (const auto& record : networkLog.Records()) {
    total += record.BodySize;
}

// ❌ 不好
SemanticExtractor extractor;
SemanticTree tree = extractor.Extract(page.Html, page.Url, interactiveOnly);

for (size_t i = 0; i < networkLog.Records().size(); i++) {
    total += networkLog.Records()[i].BodySize;
}
```

### Lambda 和匿名命名空间

- 在 `.cpp` 文件中将文件局部辅助函数放在匿名命名空间中
- Lambda 用于短回调
- 选择：匿名命名空间用于多语句辅助函数，lambda 用于单次使用谓词

```cpp
// 匿名命名空间用于文件中多个地方使用的辅助函数
namespace {
    std::string Trim(std::string value) { ... }
    bool IsHeadingTag(std::string_view tag) { ... }
}
```

## 错误处理

### 当前策略

- 对不可恢复的局部故障（如解析器分配失败）使用异常
- 网络获取失败降级为占位符回退以使 CLI 在离线/代理故障环境中可用
- 日志使用 `spdlog::warn` 用于预期故障，`spdlog::error` 用于意外故障

### 未来方向

- 为 CLI/CDP/REST 兼容性引入类型化错误码
- 在服务器模式中使用 `std::expected<T, E>` 进行可恢复错误
- 在 CDP 响应中使用结构化 JSON-RPC 错误码

```cpp
// 未来模式
using Result = std::expected<SemanticTree, BrowserError>;

BrowserError {
    enum Code { NetworkTimeout, ParseFailure, InvalidUrl, ... };
    Code code;
    std::string message;
};
```

### 异常类型

| 情况 | 异常 | 处理者 |
| --- | --- | --- |
| CLI 解析错误 | `CLI::ParseError` | `OpenBrowserMain` / `OpenServerMain` (退出) |
| 无效格式值 | `CLI::ValidationError` | `ParseFormat()` (转换为 CLI::ParseError) |
| lexbor 分配失败 | `std::runtime_error` | 传播到 CLI 主函数 (退出并返回错误) |
| lexbor 解析失败 | `std::runtime_error` | 传播到 CLI 主函数 |
| 文件打开失败 | `std::runtime_error` | 传播到 CLI 主函数 |
| HTTP 获取失败 | (无异常 — 降级为占位符) | `PageLoader::LoadHttp` 内部 |
| 通用异常 | `std::exception` | 顶级主函数 catch |

## 库边界规则

**使用库进行**：
- 命令行解析 (CLI11)
- HTTP 客户端 (cpr/libcurl)
- HTML DOM (lexbor)
- URL 解析 (ada-url)
- JSON 序列化 (nlohmann-json)
- 日志记录 (spdlog)
- XML/PDF/密码学（如可用）

**编写项目代码进行**：
- 语义浏览器行为
- 兼容性 schemas
- 协议路由
- 特定业务转换
- 测试夹具和黄金比较

## 文件组织

### 每个模块

```
src/<module>/<Name>.hpp    — 公共 API（头文件）
src/<module>/<Name>.cpp    — 实现
```

- 不需要单独的实现文件，除非有实际的实现
- 将所有头文件保存在 `src/` 下，使用基于路径的包含（例如 `#include "core/Models.hpp"`）
- 保持 DTO 头文件（如 `Models.hpp`）轻量且无重型依赖

### 测试文件

```
tests/<TestName>.cpp
```

- 每个测试可执行文件一个文件
- 使用简单的 assert，而不是测试框架（目前）
- 未来：迁移到 Google Test 或 Catch2

### 源文件最大长度

针对 500 行。如果文件超过 1000 行，考虑重构。

当前规模：
- `SemanticExtractor.cpp` — ~380 行（可接受）
- `OpenBrowserMain.cpp` — ~160 行（可接受）
- `Models.hpp` — ~170 行（可接受）

## 构建卫生

- 在 `vcpkg.json` 中保持 vcpkg 依赖项
- 在 `CMakeLists.txt` 中添加 `find_package` 和目标链接
- 不要添加依赖项，除非代码现在使用它或下一冲刺已经承诺
- 在 MSVC 上保持警告级别 `/W4 /permissive-`
- 0 警告构建（当前目标）

## 测试约定

- 使用 `assert()` 进行简单的真值检查
- 测试应该是自包含的（非交互式，确定性）
- 避免测试中的外部网络依赖（使用文件 URL 或占位符行为）
- 命名：`CoreSmokeTests` 表示集成烟雾测试

## 提交信息约定

```
<模块>: <简短的描述性更改>

<可选: 详细说明>

Co-Authored-By: Claude Opus 4.8 <noreply@anthropic.com>
```

示例：
```
core: Add form role and action detection

Extracts <form> elements with action attribute. Updates TreeStats.Forms.
```

## 代码审查清单

合并前：
- [ ] 构建 0 警告
- [ ] `ctest --output-on-failure` 通过
- [ ] 新代码有测试（黄金、烟雾或手动断言）
- [ ] 没有死代码（注释掉的块，未使用的函数）
- [ ] JSON 形状对消费者向后兼容（新的可选字段确定）
- [ ] 通过 spdlog 正确处理错误
- [ ] API 变化在适当情况下有文档记录
