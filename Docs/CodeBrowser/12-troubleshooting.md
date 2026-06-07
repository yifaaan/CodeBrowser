# 故障排除

## 构建问题

### cmake 未找到

PowerShell 的 PATH 中可能没有 CMake。

```powershell
# 使用 Visual Studio CMake（推荐）
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --preset default
```

### vcpkg 找不到包

检查 `CMakePresets.json` 中的工具链路径是否正确：

```json
"CMAKE_TOOLCHAIN_FILE": "D:/Program Files/vcpkg/scripts/buildsystems/vcpkg.cmake"
```

如果路径错误，调整 `cacheVariables` 中的预设。

### vcpkg registry 锁定错误

当多个 vcpkg 操作同时运行时可能发生：

```text
error: Failed to lock vcpkg registry
```

**修复**：等待其他 vcpkg 命令完成，然后重新运行配置。避免并发的 `vcpkg search` 或 install 命令。

### 链接器找不到 vcpkg 库

如果连接器报告未解析的外部符号（如 `lxb_html_document_create`）：

```powershell
cmake --preset default   # 重新运行配置（安装缺失的包）
cmake --build --preset default
```

### MSVC 编译器版本不匹配

项目需要 C++23。检查：

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat'
cl /std:c++23 /?
```

## 运行时问题

### 代理/网络获取问题

`PageLoader` 使用 `cpr`/`libcurl`。如果获取失败，实现当前会记录警告并回退到占位符 HTML。

**检查**：
- Windows 代理设置（Internet 选项 → 连接 → LAN 设置）
- `HTTP_PROXY` / `HTTPS_PROXY` 环境变量
- 企业 TLS 拦截 / 证书钉扎
- 端点可用性（`ping`/`Test-NetConnection`）

**调试**：
```cpp
// 在 PageLoader.cpp::LoadHttp 中，cpr::Get 调用后：
spdlog::warn("HTTP fetch failed: code={}, message={}",
    response.error.code, response.error.message);
// 要查看更多详细信息，将上述行的级别从 warn 改为 info，并检查 cpr::ErrorCode 枚举
```

### 输出与预期不同

当前语义提取是不完整的。它处理标题、链接、按钮和输入。其他标签将被忽略，直到实现冲刺 1。

**缺少树中的元素**？这些标签尚未提取：

✅ 已提取：`h1-h6`, `a`, `button`, `input[text/checkbox/radio/file/submit]`

⬜ 尚未提取：`select`, `textarea`, `form`, `img`, `iframe`, `nav`, `main`, `header`, `footer`, `aside`, `table`, `ul/ol/li`, ARIA 角色

### JSON 字段缺失

许多字段被列出但仅在有意义时包含：

- `href` 仅在 `<a>` 元素上
- `action` 在交互元素上
- `element_id` 在交互元素上（1..N 自增）
- `network_log` 仅在 `--network-log` 时
- `navigation_graph` 仅在 `--with-nav` 时

如果 JSON 输出中缺少可选字段，检查元素是否实际上设置了该属性。

### 服务器立即退出

当前预期行为。

```powershell
# 输出：
# CDP server skeleton listening on ws://127.0.0.1:9222 (timeout 30s)
# HTTP/WebSocket transport will be enabled in the Boost.Beast phase.
# 然后进程退出

open-browser serve
```

真正的 HTTP/WebSocket 绑定计划在冲刺 5 中。

同样：
```powershell
open-server --host 127.0.0.1 --port 7788 --dev
# 输出：
# REST server skeleton listening on http://127.0.0.1:7788
# Routes staged: /api/health, /api/pages/*, ...
# 然后进程退出
```

## 测试问题

### 测试使用过时的可执行文件

总是从已配置的构建目录运行测试：

```powershell
cmake --build --preset default                    # 先构建
ctest --test-dir build/default -C Debug --output-on-failure  # 然后测试
```

如果测试二进制文件未更新，运行构建步骤。

### 测试因网络问题失败

烟雾测试使用 `https://example.com`。在离线或代理中断的环境中，`PageLoader` 可能回退到占位符 HTML。占位符页面有 `TotalNodes=3`（文档 + 标题 + 链接），所以如果烟雾测试断言 `TotalNodes >= 3`，它将通过。如果测试期望更多的节点（如链接），修改测试以接受占位符计数。

要强制使用占位符而不进行网络调用，可以导航到 `file:///` 或使用 `about:blank-equivalent`。

## Windows 特定问题

### 终端显示乱码历史中文文档

当前文档故意使用英文字符以避免代码页问题。如果旧输出仍然乱码，使用 UTF-8 在编辑器中重新打开文件。

### MSVC 链接器 LNK 错误

如果连接器报告 LNK2001/LNK2019：

1. 验证 `find_package` 调用是否覆盖了所有 CMakeLists.txt 中 `target_link_libraries` 中引用的包
2. 检查 vcpkg 是否安装了正确架构的包（x64-windows vs x86-windows）
3. 确保 `CMakePresets.json` 中设置了 `VCPKG_TARGET_TRIPLET`

### 文件路径错误

Windows 的 `file:///C:/path` 格式在 `PageLoader::NormalizeFileUrl` 中有特殊处理：

```cpp
// Windows 绝对路径 'file:///C:/...' → 'C:/...'
if (value.starts_with('/') && value.size() > 3 && value[2] == ':') {
    value.erase(value.begin());
}
```

如果你从 WSL 或 MSYS2 传递正斜杠路径，它们当前不会被正确处理。在 CLI 中使用可移植路径格式。

## 调试技巧

### 启用 spdlog 详细输出

```cpp
// 在 PageLoader.cpp 中（临时）：
spdlog::set_level(spdlog::level::debug);
```

目前，`PageLoader` 仅记录 HTTP 获取失败的警告。需要在 `Browser` 中注册一个 spdlog 接收器来查看所有输出。

### 转储原始 lexbor DOM

```cpp
// 在 SemanticExtractor 中，解析后转储 body 的 outerHTML
auto* body = lxb_html_document_body_element(document.get());
auto* html = lxb_dom_element_outer_html(body);
// 获取 lxb_char_t* 并记录
```

### 转储 JSON 输出为可读格式

```powershell
open-browser navigate https://example.com --format json | python -m json.tool
```

（需要 Python 中的 `py` 启动器或 `python` 在你的 PATH 中）
