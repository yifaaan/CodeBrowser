# API 与 Schema

本文档捕获当前公共形状。这些是兼容性面对的内容，应谨慎更改。

## CLI: open-browser navigate

### 完整命令签名

```powershell
open-browser navigate <url> [选项]

参数:
  url  URL 或文件路径来导航

选项:
  --format,-f <md|tree|json|llm>   输出格式 (默认: md)
  --interactive-only                仅输出交互元素
  --with-nav                        包含导航图
  --network-log                     包含网络日志
  --har <path>                      将网络日志写入 JSON 文件
  --coverage <path>                 写入分阶段覆盖 JSON
```

### 格式区分

| 格式 | 行为 | CLI11 验证 |
| --- | --- | --- |
| `md` | `FormatMarkdown()` — 树状文本 | `IsMember({"md","tree","json","llm"})` |
| `tree` | 当前 = md | 同上 |
| `json` | `nlohmann::json::dump()` | 同上 |
| `llm` | 统计摘要 + 树 | 同上 |

## JSON Schema: navigate 输出

当 `--format json` 时：

```json
{
  "url": "string (必填，最终 URL)",
  "title": "string (可选，HTML <title> 内容)",
  "semantic_tree": {
    "root": { "SemanticNode" },
    "stats": { "TreeStats" }
  },
  "navigation_graph": { "NavigationGraph" },   // 仅当 --with-nav
  "network_log": { "NetworkLog" }               // 仅当 --network-log
}
```

顶级 `semantic_tree` 通过 `parse(NodeToJson(tree.Root))` 序列化以嵌套为单个键。

## JSON Schema: SemanticNode

```json
{
  "role": "string (必填，角色名如 'link', 'heading (h2)')",
  "tag": "string (必填，HTML 标签如 'a', 'h2')",
  "interactive": "bool (必填)",
  "children": "array (必填，SemanticNode[])",
  "name": "string (可选，计算出的无障碍名称)",
  "href": "string (可选，仅链接)",
  "action": "string (可选，仅交互节点)",
  "element_id": "int (可选，仅交互节点，从 1 开始)",
  "selector": "string (可选，仅交互节点，CSS 选择器)",
  "heading_level": "int (可选，仅标题 1-6)",
  "is_disabled": "bool (可选，仅 disabled 元素)",
  "input_type": "string (可选，仅 <input>)",
  "placeholder": "string (可选，仅 input/textarea)",
  "is_required": "bool (可选，仅 required 元素)",
  "is_readonly": "bool (可选，仅 readonly 元素)",
  "current_value": "string (可选，仅 value 属性)",
  "is_checked": "bool (可选，仅 checked 元素)",
  "options": [
    { "value": "string", "label": "string", "is_selected": "bool (可选)" }
  ] " (可选，仅 <select> 选项)",
  "pattern": "string (可选，仅 pattern 属性)",
  "min_length": "int (可选，仅 minlength 属性)",
  "max_length": "int (可选，仅 maxlength 属性)",
  "min_val": "string (可选，仅 min 属性)",
  "max_val": "string (可选，仅 max 属性)",
  "step_val": "string (可选，仅 step 属性)",
  "autocomplete": "string (可选，仅 autocomplete 属性)",
  "accept": "string (可选，仅 accept 属性)",
  "multiple": "bool (可选，仅 multiple 属性)"
}
```

### 角色 → JSON 字符串映射

`ToString(SemanticRole)` 产生人类可读的字符串：

| 枚举值 | 字符串 | 备注 |
| --- | --- | --- |
| Document | `"document"` | |
| Banner | `"banner"` | |
| Navigation | `"navigation"` | |
| Main | `"main"` | |
| ContentInfo | `"contentinfo"` | |
| Complementary | `"complementary"` | |
| Region | `"region"` | |
| Form | `"form"` | |
| Search | `"search"` | |
| Article | `"article"` | |
| Heading | `"heading (hN)"` | N 为级别 1-6 |
| Link | `"link"` | |
| Button | `"button"` | |
| TextBox | `"textbox"` | |
| FileInput | `"fileinput"` | |
| Checkbox | `"checkbox"` | |
| Radio | `"radio"` | |
| Combobox | `"combobox"` | |
| List | `"list"` | |
| ListItem | `"listitem"` | |
| Table | `"table"` | |
| Row | `"row"` | |
| Cell | `"cell"` | |
| ColumnHeader | `"columnheader"` | |
| RowHeader | `"rowheader"` | |
| Image | `"img"` | |
| Dialog | `"dialog"` | |
| IFrame | `"iframe"` | |
| Generic | `"generic"` | |
| StaticText | `"text"` | |
| Other | `"other"` | |

## JSON Schema: TreeStats

```json
{
  "landmarks":  "int (地标节点计数)",
  "links":      "int (<a> 节点计数)",
  "headings":   "int (h1-h6 计数)",
  "actions":    "int (interactive 节点计数)",
  "forms":      "int (<form> 计数，当前总是 0)",
  "images":     "int (<img> 计数，当前总是 0)",
  "iframes":    "int (<iframe> 计数，当前总是 0)",
  "total_nodes": "int (全部语义节点计数)"
}
```

## JSON Schema: NavigationGraph

```json
{
  "internal_links": [
    { "url": "string", "label": "string" }
  ],
  "external_links": [
    { "url": "string", "label": "string" }
  ]
}
```

## JSON Schema: NetworkLog

```json
{
  "total_requests": "int",
  "total_bytes": "int",
  "failed": "int (status >= 400 或 status = 0)",
  "requests": [
    {
      "id": "int (从 1 开始自增)",
      "method": "string (当前总是 'GET')",
      "type": "string (当前总是 'document')",
      "initiator": "string (当前总是 'navigation')",
      "description": "string (当前 'document · navigation')",
      "url": "string",
      "status": "int (HTTP 状态码，当前文件加载总是 200)",
      "content_type": "string (如 'text/html')",
      "body_size": "int",
      "timing_ms": "int (请求耗时毫秒)"
    }
  ]
}
```

**⚠ 注意**：这不是完整的 HAR 1.2 格式。缺少请求头、响应头、Cookie、时间阶段和重定向细节。

## JSON Schema: KG Crawl 输出

```json
{
  "root_url": "string",
  "max_depth": "int",
  "max_pages": "int",
  "states": [
    {
      "url": "string",
      "semantic_tree": { "SemanticTree JSON" }
    }
  ],
  "transitions": []
}
```

当前只返回第一个状态。`transitions` 是一个空数组。

## JSON Schema: REST Health

```json
{
  "status": "string (当前 'ok')",
  "version": "string (当前 '0.1.0')",
  "dev": "bool (来自 --dev 标志)"
}
```

## CdpRouter 合约

```cpp
// 输入
CodeBrowser::Cdp::CdpRequest{
    .Id = 1,
    .Method = "Browser.getVersion",
    .ParamsJson = "{}",
    .SessionId = ""
}

// 成功输出
{
  "id": 1,
  "result": { ... }
}

// 错误输出
{
  "id": 1,
  "error": {
    "code": -32601,
    "message": "Method not found: Unknown.method"
  }
}

// session 传递 — 当输入有 SessionId 时，输出也包含
{
  "id": 1,
  "result": { ... },
  "sessionId": "my-session"
}
```

## 向后兼容性保证

当前阶段（0.1.x）：
- 字段可以添加
- 新字段是 JSON 中可选的
- 在 main 1.0.0 之前不移除或重命名字段
- 数字变化需要版本公告

## HAR 导出格式（当前）

`--har path` 写入网络日志 JSON 模型（不是完整 HAR 1.2）。完整 HAR 兼容性在路线图中。