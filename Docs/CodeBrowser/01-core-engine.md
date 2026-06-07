# 核心引擎

## 源文件清单

核心源文件位于 `D:\code\CodeBrowser\src\core\`。

| 文件 | 责任 | 外部依赖 |
| --- | --- | --- |
| `Models.hpp` | 公共 DTO 模型和枚举 | C++ 标准库 |
| `Browser.hpp/.cpp` | 导航、渲染、图提取的门面 | core 内部模块 |
| `PageLoader.hpp/.cpp` | 文件加载和 HTTP/HTTPS 获取 | cpr, spdlog, filesystem |
| `SemanticExtractor.hpp/.cpp` | HTML DOM 解析和语义节点提取 | lexbor |
| `Formatters.hpp/.cpp` | Markdown/树/LLM 文本输出 | C++ 标准库 |
| `Json.hpp/.cpp` | 通过 nlohmann-json 进行 JSON 序列化 | nlohmann-json |
| `UrlTools.hpp/.cpp` | 通过 ada-url 进行 URL 分类和规范化 | ada-url |

## Models.hpp — 核心类型

这是项目的数据类型中心。所有 DTO 都在这里定义，以保持可序列化和无重型依赖。

### 枚举

```cpp
enum class SemanticRole {
    Document, Banner, Navigation, Main, ContentInfo,
    Complementary, Region, Form, Search, Article,
    Heading, Link, Button, TextBox, FileInput, Checkbox, Radio,
    Combobox, List, ListItem, Table, Row, Cell,
    ColumnHeader, RowHeader, Image, Dialog, IFrame,
    Generic, StaticText, Other
};
```

`ToString()` 函数将每个角色映射到一个字符串用于 JSON 和文本输出。`IsLandmark()` 将 `Banner`, `Navigation`, `Main`, `ContentInfo`, `Complementary`, `Region`, `Form`, `Search` 视为地标角色。

### 结构体

```
SemanticNode       ← 树中的语义节点（角色/名称/动作/子节点等）
TreeStats          ← 每个树节点的计数
SemanticTree       ← { Root, Stats }
NavigationLink     ← { Url, Label }
NavigationGraph    ← { InternalLinks[], ExternalLinks[] }
RedirectHop        ← { From, To, Status }
RedirectChain      ← { Hops[] }
PageSnapshot       ← { Url, Status, ContentType?, Title?, Html, Redirects? }
BrowserConfig      ← { UserAgent, TimeoutMs, EnableJavaScript, etc. }
TabInfo            ← { Id, Url, Title?, IsActive }
CookieEntry        ← { Name, Value, Domain, etc. }
SelectOption       ← { Value, Label, IsSelected }
OutputFormat       ← 枚举 { Markdown, Tree, Json, Llm }
```

### SemanticNode 选项语义

`SemanticNode` 上有字段仅在特定条件下存在：

| 字段 | 条件 |
| --- | --- |
| `Name` | 当文本内容、aria-label 或占位符存在时 |
| `Href` | 当 `<a>` 有 `href` 属性时 |
| `Action` | 当节点可交互时 ("navigate", "click", "fill", "toggle", "upload") |
| `ElementId` | 当节点可交互时（从 1 开始的序列 ID） |
| `Selector` | 当节点可交互时（DOM 选择器） |
| `InputType` | 当节点是 `<input>` 时 |
| `Placeholder` | 当 `<input>` 或 `<textarea>` 有 placeholder 时 |
| `CurrentValue` | 当元素有 value 属性时 |
| `Options` | 当节点有 select 选项时（非空时） |
| `IsDisabled` | 当元素有 disabled 属性时 (true) |
| `IsChecked` | 当元素有 checked 属性时 (true) |
| `IsRequired` | 当元素有 required 属性时 (true) |
| `IsReadonly` | 当元素有 readonly 属性时 (true) |
| `Multiple` | 当元素有 multiple 属性时 (true) |

## Browser — 门面

`Browser` 类是前端执行入口点。它协调 `PageLoader`、`SemanticExtractor` 和 `Json`/`Formatters`。

### 关键设计决策

```cpp
// Navigate 是 const 方法 — 不修改内部状态
// 这意味着同一个 Browser 可以安全地在多个调用中重用
NavigateResult Browser::Navigate(std::string_view url, bool interactiveOnly) const;

// Render 接受 NavigateResult 加上标志
// 它不访问 _config，使其纯粹且可测试
std::string Browser::Render(const NavigateResult& result, OutputFormat format,
                            bool withNavigationGraph, bool withNetworkLog) const;
```

**为什么 Navigate 是 const？** 这是有意的架构选择：
1. 允许多次导航而不需要可变状态
2. 简化未来并发（每个导航调用自己的提取）
3. 强制明确的状态管理（调用者存储结果）

**权衡**：没有内部状态意味着跨导航不保留 Cookie、缓存或会话。`BrowserConfig` 中的 `PersistentSession` 标志是为此预留的，但在 `Browser` 变成非 const 或有单独的 `Session` 对象之前不会被实现。

### NavigateResult 结构

```cpp
struct NavigateResult {
    PageSnapshot Page;       // 原始页面数据（URL、HTML、标题等）
    SemanticTree Tree;       // 提取的语义树
    NavigationGraph Graph;   // 从树中提取的链接图
    Debug::NetworkLog Network; // 此导航的网络请求记录
};
```

## PageLoader — 页面获取

`PageLoader` 支持四种模式：

```
输入 URL
  │
  ├─ "file://" 前缀
  │     └─ 去除前缀，读为本地文件
  │
  ├─ "file:///C:/..." (Windows 绝对路径)
  │     └─ 去除前缀和开头的 '/'，读为本地文件
  │
  ├─ 现有文件系统路径 (std::filesystem::exists)
  │     └─ 读为本地文件
  │
  ├─ "http://" 或 "https://"
  │     └─ cpr::Get 并设置 User-Agent 和 Timeout
  │         └─ 失败时 → 占位符 HTML + spdlog 警告
  │
  └─ 其他 / 无法识别
        └─ 占位符 HTML
```

### HTTP 错误处理

当 `cpr::Get` 返回非 OK 错误码时：
1. 记录 spdlog 警告，包含 URL 和错误消息
2. 返回包含 `"CodeBrowser Placeholder"` 标题页面的 `PageSnapshot`
3. 网络日志记录一个状态为 200 的条目（占位符成功）

**⚠ 注意**：这意味着 HTTP 4xx/5xx 状态码目前不会被转发给调用者。如果请求到达服务器但服务器返回错误，`cpr` 可能仍认为它是 OK 的。这是已知限制。

### 标题提取

`PageLoader` 使用简单的标签匹配从原始 HTML 中提取 `<title>`：
```cpp
const auto start = lowerHtml.find("<title");
const auto closeTag = lowerHtml.find('>', start);
const auto end = lowerHtml.find("</title>", closeTag);
// 在 closeTag+1 和 end 之间取子串
```

这不是基于 DOM 的，但具有实用性，因为在语义提取之前就需要标题。

## SemanticExtractor — DOM 遍历

使用 `lexbor` 库进行 HTML5 解析和 DOM 遍历。

### 解析保证

- `ParseHtml` 对 `lxb_html_document_create` 分配失败或解析失败都抛出 `std::runtime_error`
- 通过 RAII 使用 `std::unique_ptr` 的自定义删除器管理文档生命周期
- 所有 lexbor C API 调用都封装在匿名命名空间函数中

### 遍历算法

```
Visit(node, root, interactiveOnly, nextElementId, ordinal)
  │
  └─ for child in node.first_child ... child.next:
       │
       ├─ 如果 child 是文本/非元素节点 → 递归 Visit(child, ...)
       │
       ├─ 如果 child 是元素节点:
       │    ├─ 获取标签名 (小写化)
       │    │
       │    ├─ h1-h6 → SemanticNode{ role: heading, headingLevel }
       │    ├─ a     → SemanticNode{ role: link, href, selector, elementId, action: navigate }
       │    ├─ button → SemanticNode{ role: button, action: click, selector, elementId }
       │    ├─ input  →
       │    │    ├─ type=checkbox → role=checkbox, action=toggle
       │    │    ├─ type=radio    → role=radio, action=toggle
       │    │    ├─ type=file     → role=fileinput, action=upload
       │    │    ├─ type=submit/button → role=button, action=click
       │    │    └─ 其他/无类型  → role=textbox, action=fill
       │    │
       │    └─ 如果 (!interactiveOnly || node.IsInteractive) → 加入 root.Children
       │
       └─ 递归 Visit(child, root, ...)
```

### 命名算法

当前 `<input>` 命名优先级：
1. `aria-label`
2. `placeholder`
3. `name` 属性

对 `<a>` 和 `<button>`：使用 `lxb_dom_node_text_content` 的文本内容。

**已知限制**：尚未实现：
- `aria-labelledby` 引用
- 关联的 `<label>` 元素
- `<img>` 的 `alt` 属性
- `<title>` 属性（除 aria-label 回退外）
- 后裔文本聚合（对于没有直接文本的容器）

### 选择器生成

`BuildSelector` 生成交互元素的 CSS 选择器：

```
如果有 id → "#id值"
否则如果有 name 属性 → "tag[name=\"name值\"]"
否则 → "tag:nth-of-type(N)"
```

`ordinal` 计数器会跟踪 HTML 文档顺序，跨所有标签。因此，`a:nth-of-type(1)` 是该文档顺序中遇到的第一个 `<a>`。

### 排序

每个交互元素从 `nextElementId` 获得一个递增的 `element_id`，从 1 开始。ID 按 DOM 遍历顺序分配（深度优先，先序遍历）。

## UrlTools — URL 工具

对 `ada-url` 库的轻量包装。

| 函数 | 行为 |
| --- | --- |
| `IsHttpUrl(url)` | 解析 URL，协议是 "http:" 或 "https:" 时返回 true |
| `IsExternalUrl(url)` | 当前等同于 IsHttpUrl |
| `NormalizeUrl(url)` | 通过 ada 解析和重建来规范化 |

**当前限制**：`IsExternalUrl` 不知道当前页面来源。所有 HTTP/HTTPS URL 都被视为外部。正确实现需要传入来源 URL 的同源检查。

## Formatters — 格式化器

### Markdown 树格式：

```
[#1] link "Example" -> https://example.org [action: navigate]
    |-- [#2] button "Submit" [action: click]
    `-- [#3] textbox [action: fill]
```

- `prefix` 跟踪树深度
- `isLast` 控制 `|--` 与 `` `-- `` 前缀
- 元素 ID 显示为 `[#N]`
- 动作显示为 `[action: name]`
- 链接显示为 `-> URL`

### LLM 格式：

```
Semantic page state
Nodes: 5
Links: 2
Headings: 1
Actions: 3

(hierarchical tree follows)
```

## 待办核心工作

1. **提取更多标签**：`<select>`, `<textarea>`, `<form>`, `<img>`, `<iframe>`, `<nav>`, `<main>`, `<table>`, `<ul>`/`<ol>`, 地标
2. **选择器增强**：使用 DOM 祖先链提高选择器特异性
3. **无障碍名称算法**：实现完整的 ARIA 规范
4. **Base URL 解析**：处理 `<base>` 标签和相对 URL
5. **隐藏/禁用节点修剪**：通过 CSS `display:none`、`visibility:hidden`、`hidden` 属性
6. **Cookie 和缓存**：跨导航持久化
7. **重定向链捕获**：追踪 HTTP 重定向序列
8. **响应头模型**：传递内容类型、缓存控制等。
9. **SSRF 保护**：阻止私有网络 URL