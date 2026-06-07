# 测试与迁移策略

## 当前测试

```powershell
cd D:\code\CodeBrowser
& 'C:\Program Files\...\ctest.exe' --test-dir build/default -C Debug --output-on-failure
```

单个 CTest 入口：`CodeBrowser.CoreSmoke`

### 烟雾测试覆盖

在 `tests/CoreSmokeTests.cpp` 中测试：

| 断言 | 目标 |
| --- | --- |
| `browser.Navigate("https://example.com")` | 基本导航 |
| `result.Tree.Stats.TotalNodes >= 3` | 语义树包含节点 |
| `result.Tree.Stats.Links >= 1` | 至少找到一个链接 |
| 包含 `"semantic_tree"` 的 JSON | JSON 渲染有效 |
| 包含 `"network_log"` 的 JSON | 网络日志包含 |
| `CdpRouter::Route(Browser.getVersion)` | CDP 路由 |
| `RestServer::Health()` | REST 健康合约 |
| `KgCrawler::Crawl(...)` | KG 骨架输出 |

### 当前限制

- 仅一个测试可执行文件
- 无参数化测试
- 无进程级 CLI 测试
- 无黄金文件比较
- 无覆盖率收集
- 无 CI 集成

## 黄金测试计划

### 概念

黄金文件是标准 `bench/site/*.html` 文件的已知正确输出的快照。测试会执行导航，捕获 JSON，并将当前输出与黄金文件进行比较。

### 测试页面 (bench/site/)

| 文件 | 内容 | 状态 |
| --- | --- | --- |
| `simple.html` | 基本页面，几个标题和链接 | 可用 |
| `interactive.html` | 按钮、输入、表单 | 可用 |
| `forms.html` | 完整表单集 | 计划中 |
| `tables.html` | 数据表格 | 计划中 |
| `navigation.html` | 导航密集页面 | 计划中 |

### 每个页面要比较的内容

- 语义树 JSON (完整展开)
- `--format md` 输出
- `--format tree` 输出
- `TreeStats` 数值
- 元素 ID 分配
- 选择器字符串
- 导航图链接
- `--interactive-only` 过滤结果

## CLI 测试计划

添加进程级测试（从子进程运行 `open-browser`）：

```
open-browser --help                     → 验证帮助文本
open-browser navigate file:///bench/... → 导航到本地文件
open-browser navigate --format json     → 验证 JSON 输出
open-browser navigate --interactive-only  → 交互过滤
open-browser navigate --with-nav        → 导航图存在
open-browser navigate --network-log     → 网络日志存在
open-browser map                        → KG JSON 输出
```

## CDP 测试计划

传输层存在后：

```
JSON-RPC 成功响应    → 格式正确
JSON-RPC 错误响应    → 格式正确
sessionId 传递       → 响应中保留
方法未找到           → -32601 错误
畸形 JSON            → 解析错误
目标生命周期         → 创建/销毁事件
导航事件顺序         → 事件序列正确
```

## REST 测试计划

HTTP 服务器存在后：

```
GET /api/health         → 健康 JSON
POST /api/pages/navigate → 导航并返回树
GET /api/semantic/tree   → 树 JSON
GET /api/network/requests → 网络日志
WebSocket /ws            → 事件流开始
```

## 网络测试

```
重定向链     → 追踪 301/302 序列
超时         → 超过超时的 URL
代理         → HTTP_PROXY 尊重
获取失败     → 占位符回退
Cookie 存储  → 跨导航持久化
SSRF 阻止    → 私有 IP 拒绝
CSP 解析     → 策略评估
TLS 钉扎     → SPKI 指纹检查
```

## 性能测试

| 指标 | 方法 |
| --- | --- |
| 冷启动时间 | 从进程创建到输出的时间 |
| 获取 + 解析时间 | 每个页面的 PageLoader + SemanticExtractor |
| 语义提取时间 | 仅 SemanticExtractor |
| JSON 序列化时间 | 仅 ToJson |
| 每页内存 | 分配/释放模式 |

从原始 `open-browser` 基准资产中复用。

## 测试策略总结

```
当前:          一个烟雾测试二进制
下一冲刺:      黄金测试 + 文件 I/O
传输层后:      CDP + REST 集成测试
功能完备后:    网络 + 性能 + 安全测试
