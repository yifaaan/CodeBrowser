# 高级功能

本文档跟踪在核心语义导航和传输兼容性稳定后应该实现的功能。

## 知识图谱

**当前实现**：`KnowledgeGraphCrawler::Crawl()` 导航到根 URL 并返回一个单状态 JSON 文档。`maxDepth` 和 `maxPages` 参数被接收但被忽略。

**架构**：
```
KG 爬虫
  │
  ├─ URL 队列 (BFS)
  ├─ 访问集 (已规范化 URL)
  ├─ 状态存储 (URL → SemanticTree)
  ├─ 转换查找器 (链接、哈希、分页、表单)
  └─ 转换验证器 (URL 解析 + 状态检查)
```

**BFS 算法**（待实现）：
```
队列初始化为 rootUrl
访问集初始化为空
当队列非空且 visited < maxPages:
  url = 队列出队
  如果 url 已访问，跳过
  标记为已访问
  page = _browser.Navigate(url)
  从 page 中提取转换（链接、表单）
  为每个转换：
    规范化 URL
    如果 sameOrigin 且未访问且 depth < maxDepth，入队
```

**状态指纹**：使用 HTML 正文内容的 BLAKE3 或 SHA-256 哈希来检测重复或不变的状态。

**转换发现**：
- `<a href>` 链接
- 哈希导航 (`<a href="#section">`)
- 分页 (`?page=2`, `/page/2/`)
- `GET` 表单提交

## 挑战检测

**目标行为**：
- 检测 Cloudflare, DataDome, PerimeterX, Akamai, reCAPTCHA, hCaptcha, Turnstile
- 通过请求/响应拦截器集成
- 暂停浏览并允许人工交接
- 将会话 cookie 同步回无头语义浏览器

**推荐方法**：
- 使用项目代码进行检测规则
- 使用已有库进行 HTTP、cookie 和交接管道
- 不需要外部 AI/ML 服务进行检测 — 检测基于响应模式、cookies 和 headers

**挑战信号**：
| 服务 | 指标 |
| --- | --- |
| Cloudflare | CF 特定响应 headers, cookie, JS 挑战页面 |
| DataDome | dd 特定的 header/URL 模式 |
| reCAPTCHA | g-recaptcha 元素, 特定脚本 URL |
| hCaptcha | hcaptcha 元素, 特定脚本 URL |

## PDF 和 Feed

**当前依赖**：`pugixml` 在 `vcpkg.json` 中可用，用于 RSS/Atom/XML 解析。

**PDF 提取**：
- 添加时评估 Poppler（GPL）或 MuPDF（AGPL）的许可证兼容性
- 通过命令行实用程序管道输出（作为回退）

## JavaScript 运行时

V8 集成应推迟到核心功能稳定。

**目标架构**：
```
V8 隔离
  ├─ DOM 垫片 (C++ 函数)
  ├─ 原生操作桥 (C++ 导航/查询函数)
  ├─ 定时器 (Browser 线程安全定时器)
  ├─ Fetch 集成 (cpr 回调)
  ├─ 存储/Cookie API (Browser Session)
  └─ 脚本超时/中断 (V8 终止)
```

**沙盒策略**：
- 默认禁用 JS（由 BrowserConfig::EnableJavaScript 控制）
- 每个页面独立的 V8 隔离
- 硬超时（`V8::TerminateExecution`）
- 对 navigator/screen/window API 的最小暴露

**不要手写 JS 运行时。** 采用 V8 的 C++ API 进行嵌入。

## 截图

使用成熟的 Chrome/CDP 客户端或浏览器自动化库，而不是实现渲染。

方法：
1. （低努力）调用外部工具：`Chrome --headless --screenshot`
2. （高努力）集成 Skia/OpenGL 渲染管道

推荐：方法 1 用于 MVP，在必要时进行方法 2。

## Tauri, Web UI 和适配器

**推荐方法**：
- 保持现有的 React/Tauri/Node/Python 客户端作为外部消费者
- 使 C++ `open-browser serve` 和 REST/CDP 合约与之兼容
- 仅在必要时调整二进制路径/配置

**当前适配器状态**：无。REST 和 CDP 服务器需要在适配器连接之前达到功能完整性。

## 无障碍树与 DOM 树比较

| 方面 | 无障碍树 | DOM 树 |
| --- | --- | --- |
| 节点 | 语义角色（链接、按钮等） | 所有 HTML 元素 |
| 文本 | 计算出的无障碍名称 | 原始 textContent |
| 隐藏 | 默认修剪 | 存在 |
| 样式 | 不关心 | 存在 |
| 事件 | action 映射 | 全部 |
| 消费者 | AI 代理, 自动化 | DOM 脚本, 测试 |

CodeBrowser 的目标是无障碍树等价（语义角色 + 名称 + 动作），而不是完整的 DOM 树序列化。
