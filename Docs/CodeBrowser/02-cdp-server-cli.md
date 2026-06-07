# CLI、CDP 和 REST 服务

## open-browser CLI

使用 `CLI11` 实现。命令路由在 `OpenBrowserMain.cpp` 中。

### 命令状态

| 命令 | 状态 | CLOC | 备注 |
| --- | --- | --- | --- |
| `navigate` | ✅ 工作 | ~50 行 | 获取页面，提取树，输出文本或 JSON |
| `serve` | 🔧 骨架 | ~10 行 | 打印 CDP 端点并退出 |
| `map` | 🔧 骨架 | ~10 行 | 调用 KG，写入 JSON 文件 |
| `interact` | 🔧 骨架 | ~5 行 | 打印站位消息 |
| `repl` | 🔧 骨架 | ~5 行 | 打印站位消息 |
| `tab` | 🔧 骨架 | ~3 行 | 打印空 JSON 数组 `[]` |
| `clean` | 🔧 骨架 | ~2 行 | 打印完成消息 |
| `screenshot` | 🔧 骨架 | ~3 行 | 打印站位消息 |

### navigate 选项

```powershell
open-browser navigate <url> [选项]

选项:
  --format,-f <md|tree|json|llm>   输出格式 (默认: md)
  --interactive-only                仅显示交互元素
  --with-nav                        包含导航图
  --network-log                     包含网络日志
  --har <path>                      网络日志写入 JSON 文件
  --coverage <path>                 写入分阶段的覆盖 JSON
```

### 输出路由

```
navigate 命令
  │
  ├─ browser.Navigate(url)
  ├─ browser.Render(result, format, withNav, withLog)
  │     └─ 输出到 stdout
  │
  ├─ --har path 存在?
  │     └─ to_json(result.Network) → 写入文件
  │
  └─ --coverage path 存在?
        └─ {"css":[],"js":[],"status":"staged"} → 写入文件
```

关于 `--coverage` 的说明：它目前写入静态占位符，因为 JS 和 CSS 覆盖收集尚未实现。Schema 将随着真实覆盖跟踪的实现而演变。

### serve 选项

```powershell
open-browser serve [选项]

选项:
  --host <host>     绑定的主机 (默认: 127.0.0.1)
  --port <port>     监听的端口 (默认: 9222)
  --timeout <sec>   非活动超时秒数 (默认: 30)
```

当前 `CdpServer::Run()` 打印一个骨架消息并返回 0。实际 TCP/WebSocket 绑定将在传输层冲刺中添加。

### map 选项

```powershell
open-browser map <url> [选项]

选项:
  --output,-o <path>     输出文件 (默认: kg.json)
  --depth,-d <N>         最大爬取深度 (默认: 3)
  --max-pages <N>        最大访问页面数 (默认: 50)
```

### 错误处理

- `CLI::ParseError` — 由 `app.exit(exception)` 处理（打印使用信息并返回错误码）
- `std::exception` — 捕获，打印 "open-browser error: " + what()，退出码 1
- `CLI::ValidationError` — 在 `ParseFormat()` 中为无效格式值抛出

所有未识别的子命令都返回 exit code 1，因为 `app.require_subcommand(1)` 强制需要子命令。

## CDP 协议

源文件：`src/cdp/CdpRouter.hpp/.cpp`, `src/cdp/CdpServer.hpp/.cpp`

### CdpRequest 结构

```cpp
struct CdpRequest {
    int Id = 0;               // JSON-RPC 请求 ID
    std::string Method;       // "Domain.method", 如 "Browser.getVersion"
    std::string ParamsJson;   // 参数 JSON 字符串 (可选)
    std::string SessionId;    // 会话 ID (可选)
};
```

### CdpRouter — 方法路由表

| 方法 | 响应 | 状态 |
| --- | --- | --- |
| `Browser.getVersion` | `{ protocolVersion, product, revision, userAgent, jsVersion }` | ✅ |
| `Target.getTargets` | `{ targetInfos: [] }` | ✅ |
| `Page.enable` | `{}` | ✅ (仅确认) |
| `DOM.enable` | `{}` | ✅ (仅确认) |
| `Network.enable` | `{}` | ✅ (仅确认) |
| `Runtime.enable` | `{}` | ✅ (仅确认) |
| `Log.enable` | `{}` | ✅ (仅确认) |
| `Console.enable` | `{}` | ✅ (仅确认) |
| `Open.enable` | `{}` | ✅ (仅确认) |
| `Open.semanticTree` | 语义树 JSON | ✅ |
| `Unknown.method` | `{ code: -32601, message: "Method not found: ..." }` | ✅ |

### JSON-RPC 响应格式

```json
// 成功
{ "id": 1, "result": { ... } }

// 错误
{ "id": 1, "error": { "code": -32601, "message": "Method not found: X" } }

// 带 sessionId
{ "id": 1, "result": { ... }, "sessionId": "..." }
```

### CdpServer

`CdpServer` 持有路由器和浏览器引用。当前提供：

- `VersionResponse()` — 返回包含 `webSocketDebuggerUrl` 的 JSON
- `ListResponse()` — 返回 `[]`
- `Run()` — 打印骨架消息并退出

### CDP 通信序列（未来）

```
客户端               open-browser serve
  │                        │
  │  GET /json/version     │  → VersionResponse() JSON
  │◄─────── JSON ──────────│
  │                        │
  │  GET /json/list        │  → ListResponse() JSON
  │◄─────── JSON ──────────│
  │                        │
  │  WebSocket 升级        │
  │════════════════════════│
  │  → JSON-RPC 请求      │
  │  ← JSON-RPC 响应      │
  │  ← 事件               │
```

## open-server REST

源文件：`src/server/RestServer.hpp/.cpp`, `src/cli/OpenServerMain.cpp`

### CLI 选项

```powershell
open-server [选项]

选项:
  --host <host>     绑定的主机 (默认: 127.0.0.1)
  --port <port>     监听的端口 (默认: 7788)
  --dev             启用开发模式
```

### RestServer 合约

```cpp
// 构造函数
RestServer("127.0.0.1", 7788, true);

// 返回健康 JSON
std::string Health();  // {"status":"ok","version":"0.1.0","dev":true}

// 运行服务器
int Run();  // 目前打印消息并返回 0
```

### 计划路由

一旦 HTTP 服务器就绪（未来冲刺），将注册以下路由：

| 路由 | 方法 | 功能 |
| --- | --- | --- |
| `/api/health` | GET | 健康检查 |
| `/api/pages/navigate` | POST | 导航到 URL |
| `/api/pages/reload` | POST | 重新加载页面 |
| `/api/pages/current` | GET | 获取当前页面 |
| `/api/pages/html` | GET | 获取原始 HTML |
| `/api/tabs` | GET | 列出标签页 |
| `/api/semantic/tree` | GET | 获取语义树 |
| `/api/semantic/stats` | GET | 树统计摘要 |
| `/api/interact/*` | POST | DOM 交互 |
| `/api/network/requests` | GET | 网络日志 |
| `/api/network/har` | GET | HAR 导出 |
| `/api/cookies` | GET/POST | Cookie 操作 |
| `/ws` | WebSocket | 事件流 |

### CdpServer / RestServer 比较

| 方面 | CdpServer | RestServer |
| --- | --- | --- |
| 端口默认值 | 9222 | 7788 |
| 协议 | CDP (JSON-RPC over WebSocket) | RESTful HTTP + WebSocket |
| 主要消费者 | Playwright, Puppeteer | Web UI, 自定义集成 |
| 状态 | 骨架 | 骨架 |
| 需要的传输库 | Boost.Beast / websocketpp | Drogon / Boost.Beast / oatpp |
