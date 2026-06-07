# 路线图：冲刺计划

实现导向路线图。每个冲刺应保持可构建、可运行、可测试。

## 冲刺 0.1：当前状态基线

**当前可执行文件的行为**：
- `open-browser navigate https://example.com --format json` 输出一个包含 `url`、`semantic_tree` 的 JSON 对象
- `--with-nav` 和 `--network-log` 添加可选键

**已实现**：
- CMake 多目标项目 (9 个目标)
- CLI 解析 (7 个命令，navigate 工作)
- HTTP/HTTPS 文件获取 (cpr, ifstream)
- HTML5 DOM 解析 (lexbor)
- 4 类 HTML 元素提取 (h1-h6, a, button, input 有 4 个子类型)
- JSON 序列化 (nlohmann-json)
- 3 种文本格式 (markdown, tree, llm)
- URL 工具 (ada-url: IsHttp, IsExternal, Normalize)
- 网络日志模型 (NetworkLog + NetworkRecord)
- CDP 路由器 (11 个方法，6 个确认)
- REST 服务器骨架 (Health, Run)
- KG 爬虫骨架 (单状态 JSON)
- 烟雾测试 (CoreSmoke 测试通过)

**规模**：~(TBD: 运行 cloc 对此项目)

## 冲刺 1：语义提取完备性

**目标**：使静态语义树更接近 Openbrowser。

**任务**：
1. `<main>`, `<nav>`, `<header>`, `<footer>`, `<aside>`, `<section>`, `<article>` → 地标角色
2. `<form>` → Form 角色 + `action` 属性
3. `<ul>`, `<ol>` → List 角色; `<li>` → ListItem 角色
4. `<table>`, `<tr>`, `<td>`, `<th>` → 表格角色
5. `<img>` → Image 角色 + `alt` 属性
6. `<iframe>` → IFrame 角色
7. `<select>` → Combobox 角色 + `Options` 填充
8. `<textarea>` → TextBox 角色
9. ARIA 角色覆盖 (`role` 属性)
10. 无障碍名称算法（完整优先级顺序）
11. `<label>` 关联
12. 每个标签族添加测试

**验收标准**：
- `open-browser navigate bench/site/forms.html --format json` 显示表单字段
- 统计信息包括表单、图像、地标、列表、表格
- `TreeStats` 在所有类别中反映真实的计数

## 冲刺 2：选择器和元素身份

**目标**：使元素引用足够可靠以进行交互。

**任务**：
1. 简单序号 → DOM 祖先链选择器
2. 优先使用 `id`
3. 然后稳定的 `name`/`type` 属性
4. 然后使用 `nth-of-type` 的父链
5. 确保元素 ID 按 DOM 顺序分配
6. 添加按 ID 的元素查找
7. 为重复的链接、按钮、输入添加黄金测试

**验收标准**：
- 重复元素获得唯一选择器
- `interactive-only` 保留正确的元素 ID
- 同一文档中具有相同标签的多个输入具有可区分的 `:nth-of-type` 选择器

## 冲刺 3：交互模型

**目标**：实现无 JS 的静态 HTML 交互。

**任务**：
1. `click` 链接导航 — 关注 URL，返回新树
2. `click-id` — 按元素 ID 定位
3. `type` / `type-id` — 设置输入值
4. `submit` 表单 GET/POST URL 构建
5. `wait` — 当前为静态选择器存在检查
6. `scroll` — 仅确认响应的分阶段空操作
7. `upload` — 文件输入元数据赋值

**验收标准**：
- CLI `interact` 返回更新的页面语义树
- 链接导航后树内容发生变化
- 测试覆盖链接导航和表单提交

## 冲刺 4：HTTP 管道

**目标**：从简单获取过渡到类浏览器获取管道。

**任务**：
1. BrowserConfig 代理设置
2. 重试策略（指数退避，最大重试次数）
3. 重定向链捕获（在 PageSnapshot 中填充 `RedirectChain`）
4. 请求/响应头模型（NetworkRecord 扩展）
5. 内容类型路由
6. 超时错误传播
7. Cookie Jar（在 Browser 会话中跨导航持久化）
8. 缓存骨架（ETag/Last-Modified）
9. 网络日志丰富化

**验收标准**：
- 重定向测试通过
- Cookie 在一个浏览器实例中跨顺序导航持久化
- 网络日志包括请求/响应头字段
- `maxDepth` 在重定向行为中受到尊重

## 冲刺 5：CDP 传输

**目标**：使 `open-browser serve` 可连接。

**任务**：
1. 选择 vcpkg 传输库 (Boost.Beast, Drogon, uWebSockets, websocketpp)
2. 绑定 HTTP 服务器
3. 实现 `/json/version`
4. 实现 `/json/list`
5. 实现 WebSocket 升级
6. 解析传入的 CDP JSON-RPC 请求
7. 路由到 `CdpRouter`
8. 添加事件总线骨架

**验收标准**：
- WebSocket 客户端可以发送 `Browser.getVersion` 并接收响应
- `/json/version` 返回真实的 `webSocketDebuggerUrl`
- 多个客户端可以连接和断开

## 冲刺 6：REST 服务器

**目标**：公开 Web UI API。

**任务**：
1. 选择服务器库
2. 实现 `/api/health`
3. 实现导航路由 (`POST /api/pages/navigate`)
4. 实现语义树路由 (`GET /api/semantic/tree`)
5. 实现网络日志路由 (`GET /api/network/requests`)
6. 实现浏览器 actor（并发安全状态管理）
7. 添加 CORS 头

**验收标准**：
- HTTP 客户端可以导航和检索树
- 并发路由调用不会损坏浏览器状态
- `/api/health` 返回预期的 JSON

## 冲刺 7：KG 和高级内容

**目标**：扩展到单页状态之外。

**任务**：
1. BFS 队列实现
2. 同源过滤
3. URL 规范化 (`UrlTools` 丰富化)
4. 状态指纹
5. 转换发现（链接、哈希、分页、表单）
6. RSS/Atom 通过 `pugixml`
7. 转换验证

**验收标准**：
- `map` 在链接可用时访问多个页面
- 图 JSON 具有状态和转换
- 同源过滤防止爬虫离开站点

## 未来冲刺想法

**冲刺 8**：挑战检测（Cloudflare, DataDome, reCAPTCHA 等）
**冲刺 9**：PDF 和 XML 提取
**冲刺 10**：Openbrowser 测试套件兼容性（黄金文件对齐）
**冲刺 11**：V8/JS 运行时集成
**冲刺 12**：截图，Tauri/Web UI 适配器
