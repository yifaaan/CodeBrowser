# 兼容性矩阵

针对 Openbrowser 的行为追踪。

**状态值**：
- ✅ Done — 在当前 C++ 实现中工作
- 🔧 Partial — 形状存在但行为不完整
- 📋 Staged — 命令/API 入口存在但无实际实现
- ⬜ Missing — 未开始

## CLI

| 特性 | 状态 | 备注 |
| --- | --- | --- |
| `open-browser navigate <url>` | ✅ Done | 获取 HTTP/HTTPS 和本地文件 |
| `--format md` | ✅ Done | 基本 Markdown 树 |
| `--format tree` | 🔧 Partial | 当前与 Markdown 相同 |
| `--format json` | ✅ Done | 使用 nlohmann-json |
| `--format llm` | ✅ Done | 基本摘要 + 树 |
| `--interactive-only` | 🔧 Partial | 过滤提取的顶级语义节点 |
| `--with-nav` | 🔧 Partial | 仅链接图 |
| `--network-log` | 🔧 Partial | 当前仅单个文档请求 |
| `--har` | 🔧 Partial | 写入网络日志 JSON，非 HAR 1.2 |
| `--coverage` | 📋 Staged | 写入分阶段 JSON |
| `interact` | 📋 Staged | 存在入口 |
| `serve` | 📋 Staged | 打印骨架服务器消息 |
| `repl` | 📋 Staged | 存在入口 |
| `tab` | 📋 Staged | 存在入口，输出 `[]` |
| `clean` | 📋 Staged | 存在入口 |
| `map` | 🔧 Partial | 写入单状态图 |
| `screenshot` | 📋 Staged | 存在入口 |

## Core

| 特性 | 状态 | 备注 |
| --- | --- | --- |
| HTTP 获取 | ✅ Done | 通过 cpr |
| HTML5 解析 | ✅ Done | 通过 lexbor |
| URL 解析 | ✅ Done | 通过 ada-url |
| JSON 序列化 | ✅ Done | 通过 nlohmann-json |
| 标题 (h1-h6) | ✅ Done | |
| 链接 (a) | ✅ Done | |
| 按钮 (button) | ✅ Done | |
| 输入 | 🔧 Partial | 基本类型到角色映射 |
| 表单 | ⬜ Missing | 需要字段分组和提交行为 |
| Select/textarea | ⬜ Missing | 需要语义元数据 |
| 图像 | ⬜ Missing | 需要 alt 和角色映射 |
| 地标 | ⬜ Missing | 需要标签和 ARIA 角色映射 |
| 表格/列表 | ⬜ Missing | 需要结构化角色 |
| iframe | ⬜ Missing | 需要递归加载 |
| Shadow DOM | ⬜ Missing | 需要解析器/运行时支持 |
| 无障碍名称 | 🔧 Partial | 基本文本/aria-label/placeholder |
| 隐藏修剪 | ⬜ Missing | 需要样式/属性处理 |
| 元素选择器 | 🔧 Partial | 简单 id/name/nth-of-type |

## CDP

| 特性 | 状态 | 备注 |
| --- | --- | --- |
| 路由器 | 🔧 Partial | 仅库级别 |
| JSON-RPC 响应 | 🔧 Partial | 成功/错误形状 |
| HTTP 发现 | ⬜ Missing | 需要真正的 HTTP 服务器 |
| WebSocket 传输 | ⬜ Missing | 需要传输库 |
| Browser 域 | 🔧 Partial | getVersion |
| Target 域 | 🔧 Partial | getTargets |
| Page 域 | 📋 Staged | Page.enable 仅确认 |
| DOM 域 | 📋 Staged | DOM.enable 仅确认 |
| Network 域 | 📋 Staged | Network.enable 仅确认 |
| Runtime 域 | 📋 Staged | Runtime.enable 仅确认 |
| Open 域 | 🔧 Partial | Open.semanticTree 分阶段响应 |

## REST

| 特性 | 状态 | 备注 |
| --- | --- | --- |
| CLI | ✅ Done | `open-server --host --port --dev` |
| Health 合约 | 🔧 Partial | 存在库方法 |
| HTTP 绑定 | ⬜ Missing | 需要服务器传输 |
| 路由 | ⬜ Missing | 仅计划 |
| WebSocket 事件 | ⬜ Missing | 仅计划 |

## 高级

| 特性 | 状态 | 备注 |
| --- | --- | --- |
| KG 爬虫 | 🔧 Partial | 仅一个状态 |
| 挑战检测 | ⬜ Missing | 未开始 |
| PDF | ⬜ Missing | 未选择依赖 |
| RSS/Atom | ⬜ Missing | pugixml 可用 |
| OAuth | ⬜ Missing | 未开始 |
| JS/V8 | ⬜ Missing | 未开始 |
| 截图 | ⬜ Missing | 未开始 |

## 兼容性目标优先级

1. **P0** — navigate 输出 (JSON 语义树)
2. **P0** — 核心 CLI 合约 (--format, --interactive-only)
3. **P1** — CDP 浏览器/目标域
4. **P1** — REST 健康端点
5. **P2** — CDP 传输层 (WebSocket)
6. **P2** — KG 基本爬取
7. **P3** — DOM 交互 (click/type/submit)
8. **P3** — Cookie/会话持久化
9. **P4** — 高级提取 (iframe, shadow DOM)
10. **P4** — 截图/PDF/V8
