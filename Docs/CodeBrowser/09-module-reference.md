# 模块参考

逐文件实现注释。

## src/core/Models.hpp

**依赖**：仅 C++ 标准库 (`<string>`, `<vector>`, `<optional>`, `<cstdint>`)

**内容**：
- `SemanticRole` 枚举，带领域感知的 `ToString()` 和 `IsLandmark()` 辅助函数
- `SemanticNode` 结构体 — 整个模块树的节点类型
- `SemanticTree`, `NavigationGraph`, `PageSnapshot`, `BrowserConfig` — 核心 DTO
- `TabInfo`, `CookieEntry` — 用于未来会话管理的 DTO
- `SelectOption` — `<select>` 元素的嵌套结构
- `RedirectHop`, `RedirectChain` — 用于未来重定向追踪

**维护规则**：
- 此文件保持无重型依赖
- 它是共享合约层
- 添加新字段使用 `std::optional` 以保持向后兼容
- 不在此文件之外手动连接 JSON 字符串

**定义的角色映射** (`ToString`)：

`ToString()` 是一个自由函数，而不是方法，以保持 `SemanticNode` 作为纯数据 POD。角色字符串是 JSON 和文本输出的规范形式。

## src/core/Browser.hpp/.cpp

**公开 API**：
```cpp
Browser();                                   // 默认 BrowserConfig
explicit Browser(BrowserConfig config);
std::string GetVersion() const;              // 返回 "0.1.0"
NavigateResult Navigate(string_view url, bool interactiveOnly = false) const;
std::string Render(const NavigateResult&, OutputFormat, bool withNav, bool withLog) const;
std::vector<TabInfo> ListTabs() const;       // 当前返回空 {}
```

**实现细节**：
- `_config` 是唯一成员变量（目前）
- `Navigate()` 创建本地的 `NetworkLog`，然后调用 `PageLoader::Load()` → `SemanticExtractor::Extract()` → 图构建
- `Render()` 直接调度到格式化器或 `nlohmann-json`
- 导航图是通过遍历根语义节点子节点中的 `<a>` 元素来构建的

**🐛 当前错误**：`Render()` 使用 `withNavigationGraph` 和 `withNetworkLog` 参数，但导航图是**总是**在 `NavigateResult` 中构建的。如果你导航时不带 `--with-nav`，构建图仍然发生 — 只是在输出中跳过。这是一个微小优化，在内存受限的环境中可能很显著。

**演进路径**：
```cpp
// 未来：可变 Browser 支持会话
class Browser {
    Session _session;  // 持有 Cookie、缓存、活动标签页
    NavigateResult Navigate(string_view url);  // 非 const，更新 _session
};
```

## src/core/PageLoader.hpp/.cpp

**页面获取架构**：
```cpp
PageSnapshot Load(string_view url, Debug::NetworkLog& networkLog) const;
```

内部：
- `LoadFile(path, originalUrl, networkLog)` — 使用 `std::ifstream` 加载，提取标题
- `LoadHttp(url, networkLog)` — 使用 `cpr::Get`，包含 User-Agent 和超时
- `LoadPlaceholder(url, networkLog)` — 返回具有说明文本的占位符页面

**网络日志集成**：
- `networkLog` 通过非 const 引用传入
- 每个 Load* 方法在返回 PageSnapshot 之前添加一个 `NetworkRecord`
- 文件加载：状态 = 200，从 `ifstream` 获取正文大小
- HTTP 加载：从 `cpr::Response` 获取状态、内容类型、大小和耗时
- 占位符：状态 = 200，耗时 = 0

**HTTP 失败模式**：
```cpp
if (response.error.code != cpr::ErrorCode::OK) {
    spdlog::warn("HTTP fetch failed for {}: {}; using placeholder", url, response.error.message);
    return LoadPlaceholder(url, networkLog);
}
```

`cpr::ErrorCode` 的可能值包括 `OK`, `CONNECTION_FAILURE`, `TIMEOUT`, `HOST_RESOLUTION_FAILURE`, `NETWORK_FAILURE`, `SSL_CONNECT_ERROR` 等。

**文件路径解析**：
- `file://` 前缀被去除
- Windows `file:///C:/...` 路径中去掉多余的前导 `/`
- 裸文件系统路径按原样使用

**标题提取**：
- 字符串搜索 `<title>`，不基于 lexbor DOM
- 在 PageLoader 中使用，因为在语义提取之前就需要标题
- 不处理 HTML 实体、编码或嵌套标签

## src/core/SemanticExtractor.hpp/.cpp

**入口**：
```cpp
SemanticTree Extract(string_view html, string_view baseUrl, bool interactiveOnly = false) const;
```

**当前提取的 HTML 元素**：

| 标签 | 角色 | 交互式 | 动作 | 命名来源 |
| --- | --- | --- | --- | --- |
| h1-h6 | Heading | 否 | — | text_content() |
| a | Link | 是 | navigate | text_content() |
| button | Button | 是 | click | text_content() |
| input[type=text] | TextBox | 是 | fill | aria-label > placeholder > name |
| input[type=checkbox] | Checkbox | 是 | toggle | 同上 |
| input[type=radio] | Radio | 是 | toggle | 同上 |
| input[type=file] | FileInput | 是 | upload | 同上 |
| input[type=submit/button] | Button | 是 | click | 同上 |

**未提取的标签**（将在冲刺 1 中添加）：
`<select>`, `<textarea>`, `<form>`, `<img>`, `<iframe>`, `<nav>`, `<main>`, `<header>`, `<footer>`, `<aside>`, `<section>`, `<article>`, `<table>`, `<ul>`, `<ol>`, `<li>`

**选择器生成**：
```cpp
// 在 SemanticExtractor.cpp 中
std::string BuildSelector(lxb_dom_element_t* element, string_view tag, size_t ordinal) {
    const auto id = AttributeValue(element, "id");
    if (!id.empty()) return "#" + id;

    const auto nameAttr = AttributeValue(element, "name");
    if (!nameAttr.empty()) return std::string{tag} + "[name=\"" + nameAttr + "\"]";

    return std::string{tag} + ":nth-of-type(" + std::to_string(ordinal) + ")";
}
```

`ordinal` 跨所有标签类型在文档序中递增。这意味着只要在文档中更早发现了一个 `<a>` 标签，`input:nth-of-type(1)` 可能不是第一个 `<input>`。

**RAII 包装**：
```cpp
struct HtmlDocumentDeleter {
    void operator()(lxb_html_document_t* doc) const noexcept {
        if (doc) lxb_html_document_destroy(doc);
    }
};
using HtmlDocumentPtr = std::unique_ptr<lxb_html_document_t, HtmlDocumentDeleter>;
```

**分配失败处理**：
- `lxb_html_document_create()` 失败 → 抛出 `std::runtime_error`
- `lxb_html_document_parse()` 失败 → 销毁文档，抛出 `std::runtime_error`

**空内容行为**：
- 空 HTML → 一个根文档节点，无子节点，`TotalNodes=1`，所有统计=0
- 仅有 HTML 标签但没有标题内容 → `Name` 字段为空

**baseUrl 参数**：当前已接收但未使用。在基 URI 解析实现之前，相对 href 不会被解析。

## src/core/Json.hpp/.cpp

**序列化函数**：
```cpp
std::string ToJson(const SemanticTree& tree);
std::string ToJson(const PageSnapshot& page);
std::string ToJson(const NavigationGraph& graph);
std::string ToJson(const Debug::NetworkLog& log);
```

**不使用 `ToJson` 的场景**：JSON 输出还通过 `Browser::Render()` 中的 `nlohmann::json::parse(ToJson(tree))` 包装在顶层 JSON 中。这是 JSON 解析然后又重新字符串化。对于非关键路径可以接受，但未来可以通过直接构建顶层 JSON 对象进行优化。

**可选字段策略**：`NodeToJson()` 仅为有值的字段向 JSON 对象添加键。这可以产生更清洁的输出，但意味着消费者必须处理缺失键。

**序列化顺序**：nlohmann-json 按插入顺序保留 JSON 键。`NodeToJson()` 按顺序添加：role, tag, interactive, children, name, is_disabled, href, action, element_id, selector, input_type, placeholder, is_required, is_readonly, current_value, is_checked, options, pattern, min_length, max_length, min_val, max_val, step_val, autocomplete, accept, multiple。

## src/core/Formatters.hpp/.cpp

**输出格式**：
```cpp
std::string FormatMarkdown(const SemanticTree& tree);  // 树状输出
std::string FormatTree(const SemanticTree& tree);       // 当前 = Markdown
std::string FormatLlm(const SemanticTree& tree);        // 统计 + Markdown
```

**Markdown 格式算法**：
- 每行一个节点
- 前缀跟踪缩进级别
- `|-- ` 用于非最后一个子节点
- `` `-- `` 用于最后一个子节点
- 空 prefix 表示根节点

**未来工作**：`FormatTree` 应与 `FormatMarkdown` 区分开，可能使用无前缀框绘制字符。

## src/core/UrlTools.hpp/.cpp

**当前函数**：
```cpp
bool IsHttpUrl(string_view value);      // 使用 ada::parse
bool IsExternalUrl(string_view value);  // 当前 = IsHttpUrl
string NormalizeUrl(string_view value); // ada 解析 → href
```

**需要补充的函数**：
```cpp
string ResolveUrl(string_view base, string_view href);  // 相对 URL 解析
bool IsSameOrigin(string_view a, string_view b);        // 源比较
string OriginOf(string_view url);                       // 源提取
bool ShouldBypassProxy(string_view url, ...);           // 无代理规则
```

**字符串所有权**：请注意 `NormalizeUrl` 按值返回 `std::string`，而不是视图。这确保调用者拥有规范化的 URL。

## src/debug/NetworkLog.hpp/.cpp

**NetworkLog 作为动态数组**：
```cpp
class NetworkLog {
    vector<NetworkRecord> _records;
public:
    void Add(NetworkRecord record);  // 设置 Id = _records.size() + 1
    size_t TotalRequests() const;
    size_t TotalBytes() const;       // 所有记录的 BodySize 之和
    size_t FailedRequests() const;   // 状态 >= 400 或状态 == 0 的计数
};
```

在 `Add()` 中自动分配 ID。ID 从 1 开始。

**NetworkRecord 字段**：
```cpp
struct NetworkRecord {
    size_t Id = 0;           // 由 NetworkLog::Add 分配
    string Method = "GET";    // 当前总是 GET
    string Type = "document"; // 未来将区分资源类型
    string Initiator = "navigation";
    string Description;       // "document · navigation"
    string Url;
    uint16_t Status = 0;
    string ContentType;
    size_t BodySize = 0;
    uint64_t TimingMs = 0;
};
```

## src/cdp/CdpRouter.hpp/.cpp

在 `CdpRouter::Route()` 中进行方法路由。请参阅 `02-cdp-server-cli.md` 获取完整路由表。

## src/cdp/CdpServer.hpp/.cpp

提供：
- `VersionResponse()` — 对 `GET /json/version` 的 CDP 格式响应
- `ListResponse()` — 对 `GET /json/list` 的空数组
- `Run()` — 当前为骨架（打印并退出）

## src/server/RestServer.hpp/.cpp

提供：
- `Health()` — `{"status":"ok","version":"0.1.0","dev":真假}`
- `Run()` — 当前为骨架（打印并退出）

## src/kg/KnowledgeGraph.hpp/.cpp

**当前实现**：
```cpp
string Crawl(string_view rootUrl, size_t maxDepth, size_t maxPages) const {
    auto result = _browser.Navigate(rootUrl);
    // 返回根状态 + 空转换的 JSON
}
```

**含义**：BFS 尚未实现，因此 `maxDepth` 和 `maxPages` 被接收但被忽略。只有一个状态被返回。当真正的 BFS 实现后，这些参数将得到尊重。

## src/cli/OpenBrowserMain.cpp

**架构**：
- `CLI::App` 为每个子命令创建一个
- 使用 `CLI::IsMember` 在解析时验证格式
- 使用 `app.got_subcommand()` 检查哪个子命令被调用
- 每个骨架子命令打印一个适当的状态消息

**未使用的变量**：`serveTimeout` 和 `servePort` 目前由解析器设置，但由于 `CdpServer::Run()` 立即返回，实际上未使用。

## 测试

**tests/CoreSmokeTests.cpp**：
- 集成风格的烟雾测试
- 断言标准 HTML 的最少节点计数
- 验证 CDP、REST 和 KG 合约的字符串包含
- 在可能的情况下避免对外部 HTTP 的依赖（占位符处理）
