# 依赖管理

## 策略

避免重复造轮子。优先使用成熟的 vcpkg 库进行解析、网络、序列化、协议、日志、加密和文档格式。

项目代码主要实现：
- 语义角色映射
- 浏览器兼容性 schemas
- 状态转换
- 特定产品行为
- 协调逻辑

## 当前 vcpkg 清单

```json
{
  "dependencies": [
    "ada-url",        // URL 解析
    "cli11",          // 命令行解析
    "cpr",            // HTTP 客户端 (libcurl 包装)
    "lexbor",         // HTML5 DOM 解析
    "nlohmann-json",  // JSON 序列化
    "openssl",        // 未使用，但 cpr 需要
    "pugixml",        // 未使用，为 RSS/XML 准备
    "spdlog"          // 日志记录
  ]
}
```

## 使用映射

| 库 | 使用位置 | 用于 |
| --- | --- | --- |
| CLI11 | `OpenBrowserMain.cpp`, `OpenServerMain.cpp` | 命令行解析和验证 |
| cpr/libcurl | `PageLoader.cpp` | HTTP/HTTPS 页面获取 |
| lexbor | `SemanticExtractor.cpp` | HTML5 DOM 解析和遍历 |
| ada-url | `UrlTools.cpp` | HTTP/HTTPS URL 分类和规范化 |
| nlohmann-json | `Json.cpp`, `CdpRouter.cpp`, `CdpServer.cpp`, `RestServer.cpp`, `KnowledgeGraph.cpp`, `Browser.cpp` | JSON 序列化用于核心、CDP、REST、KG |
| spdlog | `PageLoader.cpp` | HTTP 获取回退的警告日志 |
| openssl | (通过 cpr 传递) | TLS/SSL 用于 cpr |
| pugixml | (尚未使用) | 为 RSS/Atom/XML 解析预留 |

## 依赖版本

通过 vcpkg 管理 — `vcpkg.json` 通过 `version>=` 约束控制版本需求。

当前使用的关键库：
- cpr 1.10.x+ (libcurl 包装)
- lexbor 2.x+ (HTML5 解析器)
- ada-url 2.x+ (WHATWG URL 解析器)
- CLI11 2.x+
- nlohmann-json 3.11+
- spdlog 1.12+

## 下一阶段可用

| 库 | 预期用途 | 阶段 |
| --- | --- | --- |
| `openssl` | TLS 钉扎、SPKI 哈希、加密助手 | 冲刺 4 (HTTP 管道) |
| `pugixml` | RSS/Atom/XML 解析 | 冲刺 7 (KG + 高级内容) |

## 候选添加项

| 需求 | 候选 | 阶段 |
| --- | --- | --- |
| WebSocket / HTTP 服务器 | Boost.Beast, Drogon, uWebSockets, websocketpp | 冲刺 5 (CDP 传输) |
| PDF 文本提取 | Poppler, MuPDF | 冲刺 9 |
| BLAKE3 / 指纹 | 官方 BLAKE3 C 包 (如果可用) | 冲刺 7 (KG) |
| JS 运行时 | V8 包或维护的嵌入策略 | 冲刺 11 |
| 图像/截图处理 | OpenCV, stb 图像栈 | 冲刺 12 |

## 已替换的手写代码

**已移除**：
- ~~基于正则表达式的 HTML/属性提取~~ → lexbor DOM
- ~~手写 JSON 字符串转义~~ → nlohmann-json
- ~~手写 HTTP/HTTPS URL 检查~~ → ada-url
- ~~手写 CLI 解析器~~ → CLI11

**仍是项目特有的**：
- 语义角色映射 (`SemanticExtractor.cpp` 中的 `if/else` 链)
- 动作赋值 (例如 "navigate", "click", "fill")
- 元素 ID 赋值 (DOM 序计数器)
- 兼容性 DTO (`Models.hpp` 中的结构)
- 输出 schema 组合 (`Browser::Render` 中的协调)
- Selector 生成 (`SemanticExtractor.cpp` 中的 `BuildSelector`)

## 依赖评估标准

在将新库添加到 vcpkg.json 之前：

1. **此功能是否需要新库？** 或者开发中的手写方法是否足够？
2. **库是否在 vcpkg 中？** 更喜欢已封装的包。
3. **许可证是否兼容？** MIT/Apache/BSL 优于 GPL/AGPL（用于商业使用）。LGPL 可以接受，如果是动态链接。
4. **API 是否稳定且文档齐全？** 避免 alpha 或废弃的包。
5. **依赖性是否有重量级？** 例如，Boost.Beast 带来了庞大的 Boost 依赖树。uWebSocket 更轻量。

## 添加依赖项步骤

```json
// 1. 添加到 vcpkg.json
{ "dependencies": [ ..., "new-lib" ] }

// 2. 添加查找到 CMakeLists.txt
find_package(newlib CONFIG REQUIRED)

// 3. 链接到目标
target_link_libraries(codebrowser_core PUBLIC newlib::newlib)

// 4. 重新配置
cmake --preset default

// 5. 在代码中使用
#include <newlib/header.hpp>
