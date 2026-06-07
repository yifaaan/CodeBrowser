# 架构概览

## 目标

再现 Openbrowser 在 C++23 中的行为，同时使用 C++ 原生架构和成熟的 vcpkg 库。

兼容性在以下边界测量：CLI 命令行为、语义树 JSON/Markdown 输出、CDP 请求/响应/事件 JSON、REST/Web API 合约、Playwright/Puppeteer 风格客户端的适配器兼容性、针对已知 HTML 和 URL 的黄金测试。

## 模块布局

```
┌──────────────────────────────────────────────────────────────┐
│                        Executables                           │
│  ┌──────────────┐  ┌──────────────┐  ┌────────────────────┐  │
│  │ open-browser  │  │ open-server  │  │ codebrowser (demo) │  │
│  │ CLI frontend  │  │ REST server  │  │ readiness check    │  │
│  └──────┬───────┘  └──────┬───────┘  └────────────────────┘  │
│         │                  │                                  │
├─────────┼──────────────────┼──────────────────────────────────┤
│         │    Libraries     │                                  │
│  ┌──────┴───────┐  ┌──────┴───────┐  ┌────────────────────┐  │
│  │ codebrowser  │  │ codebrowser  │  │ codebrowser        │  │
│  │ _cdp         │  │ _server      │  │ _kg                │  │
│  │ CDP router   │  │ REST server  │  │ Knowledge Graph    │  │
│  │ + server skel│  │ skeleton     │  │ crawler skeleton   │  │
│  └──────┬───────┘  └──────────────┘  └─────────┬──────────┘  │
│         │                                       │             │
│  ┌──────┴───────────────────────────────────────┴──────────┐  │
│  │                   codebrowser_core                        │  │
│  │  ┌──────────┐ ┌───────────┐ ┌────────────────────────┐  │  │
│  │  │ Browser  │ │PageLoader │ │SemanticExtractor        │  │  │
│  │  │ Facade   │ │HTTP/file  │ │lexbor → DOM traversal   │  │  │
│  │  └──────────┘ └───────────┘ └────────────────────────┘  │  │
│  │  ┌──────────┐ ┌───────────┐ ┌────────────────────────┐  │  │
│  │  │Json      │ │Formatters │ │UrlTools (ada-url)      │  │  │
│  │  │nlohmann  │ │md/tree/LLM│ │IsHttp/IsExternal/Norm  │  │  │
│  │  └──────────┘ └───────────┘ └────────────────────────┘  │  │
│  └─────────────────────────────────────────────────────────┘  │
│         │                                                     │
│  ┌──────┴───────┐                                             │
│  │ codebrowser  │                                             │
│  │ _debug       │                                             │
│  │ NetworkLog   │                                             │
│  └──────────────┘                                             │
└─────────────────────────────────────────────────────────────────┘
         │                    │                    │
         ▼                    ▼                    ▼
   ┌──────────┐   ┌──────────────────┐   ┌──────────────────┐
   │  CLI11   │   │ cpr + libcurl    │   │ lexbor (HTML5)   │
   │ CLI args │   │ HTTP/HTTPS fetch │   │ DOM parse/traverse│
   └──────────┘   └──────────────────┘   └──────────────────┘
   ┌──────────┐   ┌──────────────────┐   ┌──────────────────┐
   │ ada-url  │   │ nlohmann-json    │   │ spdlog           │
   │URL parser│   │ JSON serialization│  │ logging          │
   └──────────┘   └──────────────────┘   └──────────────────┘
```

## CMake 目标

| 目标 | 类型 | 责任 | 依赖 |
| --- | --- | --- | --- |
| `codebrowser_debug` | 静态库 | 网络记录模型 (NetworkLog) | spdlog |
| `codebrowser_core` | 静态库 | 浏览器门面、页面加载、语义提取、序列化、URL 工具 | codebrowser_debug, ada, cpr, lexbor, nlohmann_json |
| `codebrowser_cdp` | 静态库 | CDP 路由器 + 服务器骨架 | codebrowser_core |
| `codebrowser_server` | 静态库 | REST 服务器骨架 | codebrowser_core |
| `codebrowser_kg` | 静态库 | 知识图谱爬虫骨架 | codebrowser_core |
| `open-browser` | 可执行文件 | 主 CLI，兼容 Openbrowser 命令 | codebrowser_core/cdp/server/kg, CLI11 |
| `open-server` | 可执行文件 | REST/Web 服务器 CLI | codebrowser_server, CLI11 |
| `codebrowser` | 可执行文件 | 最小 readiness 可执行文件 | codebrowser_core |
| `codebrowser_tests` | 可执行文件 | CTest 烟雾测试 | codebrowser_core/cdp/server/kg |

### 依赖方向

```
codebrowser_debug  (无依赖)
       ↑
codebrowser_core
       ↑
┌──────┼──────────┐
│      │          │
▼      ▼          ▼
cdp   server     kg
│      │          │
├──────┴──────────┤
▼                 ▼
open-browser   open-server
```

箭头表示链接依赖。下层不知道上层。`codebrowser_core` 是共享基座。所有静态库都设计为独立可测试。

## Rust 到 C++ 映射

| Openbrowser 区域 | C++ 目标/模块 | 迁移状态 |
| --- | --- | --- |
| `open-core` | `codebrowser_core` | 实现中：页面加载、语义提取、JSON、格式化 |
| `open-debug` | `codebrowser_debug` | 实现中：网络日志模型 |
| `open-cdp` | `codebrowser_cdp` | 骨架：路由器存在，传输层缺失 |
| `open-server` | `codebrowser_server` | 骨架：健康端点存在，HTTP 绑定缺失 |
| `open-kg` | `codebrowser_kg` | 骨架：单状态输出，BFS 缺失 |
| `open-cli` | `open-browser` | 实现中：navigate 工作，其他命令为骨架 |
| `open-challenge` | 未来 `codebrowser_challenge` 或 core 拦截器 | 未开始 |
| `open-tauri`, web, 适配器 | 外部消费者 | CDP/REST 合约成熟后 |

## 核心数据流

### navigate 命令执行流程

```
用户 CLI 输入
     │
     ▼
CLI11 解析参数 (url, format, flags)
     │
     ▼
Browser::Navigate(url, interactiveOnly)
     │
     ├─► PageLoader::Load(url, networkLog)
     │       │
     │       ├─ file:// 或本地路径 → LoadFile (ifstream)
     │       ├─ http/https → LoadHttp (cpr::Get)
     │       └─ 其他或失败 → LoadPlaceholder (回退 HTML)
     │       │
     │       └─► 返回 PageSnapshot { url, status, contentType, title, html, redirects? }
     │
     ├─► SemanticExtractor::Extract(html, baseUrl, interactiveOnly)
     │       │
     │       ├─ lxb_html_document_parse → HTML5 DOM
     │       ├─ 递归 DOM 遍历
     │       │   ├─ h1-h6  → heading
     │       │   ├─ a      → link (interactive, action: navigate)
     │       │   ├─ button → button (interactive, action: click)
     │       │   └─ input  → textbox/checkbox/radio/file/button (带类型映射)
     │       │
     │       └─► 返回 SemanticTree { root, stats }
     │
     ├─► 从树中提取链接 → 构建 NavigationGraph
     │       ├─ 外部链接 (http/https)
     │       └─ 内部链接 (其他)
     │
     └─► Browser::Render(result, format, withNav, withLog)
             │
             ├─ JSON → nlohmann::json::dump
             ├─ Markdown → 前缀树格式文本
             ├─ Tree → = Markdown
             └─ LLM → 统计摘要 + Markdown
```

### 关键设计约束

- **不可变性**：`Browser::Navigate` 是 `const` 方法，返回新结果，不修改 Browser 内部状态。这对并发安全至关重要。
- **故障隔离**：HTTP 获取失败不会使 CLI 崩溃 — 回退到占位符 HTML 并记录警告。
- **条件输出**：`navigation_graph` 和 `network_log` 在 JSON 输出中是有条件包含的，由 CLI 标志控制。
- **交互式过滤**：`interactiveOnly=true` 时，非交互节点从根级子节点中滤除（统计仍计算所有节点）。

## 设计边界

项目代码应专注于语义浏览器行为：
- 角色映射
- 兼容性 Schema
- 协调
- 状态转换
- 特定产品行为

不应重复造轮子的通用基础设施（见 `06-dependencies.md`）。
