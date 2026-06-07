# 构建与运行

## 前提

当前工作区假设：
- Windows
- Visual Studio 18/2026 C++ 工具链
- 来自 Visual Studio 的 CMake
- 位于 `D:/Program Files/vcpkg/scripts/buildsystems/vcpkg.cmake` 的 vcpkg 工具链

预设定义在：
```
D:\code\CodeBrowser\CMakePresets.json
```

## 完整构建周期

### 1. 配置

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --preset default
```

触发 vcpkg 清单安装。首次运行可能需要几分钟。

### 2. 构建

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --build --preset default
```

调试二进制文件输出到：
```
D:\code\CodeBrowser\build\default\Debug\
```

### 3. 测试

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe' --test-dir build/default -C Debug --output-on-failure
```

当前测试：`CodeBrowser.CoreSmoke` — 单元和集成检查的单一可执行文件。

### 4. 运行 CLI

```powershell
# 帮助
& 'D:\code\CodeBrowser\build\default\Debug\open-browser.exe' --help

# 导航到 example.com，JSON 输出
& 'D:\code\CodeBrowser\build\default\Debug\open-browser.exe' navigate https://example.com --format json --with-nav --network-log

# CDP 服务器骨架
& 'D:\code\CodeBrowser\build\default\Debug\open-browser.exe' serve --host 127.0.0.1 --port 9222

# REST 服务器骨架
& 'D:\code\CodeBrowser\build\default\Debug\open-server.exe' --host 127.0.0.1 --port 7788 --dev

# 知识图谱骨架
& 'D:\code\CodeBrowser\build\default\Debug\open-browser.exe' map https://example.com --output kg.json
```

## 快捷别名

```powershell
# 将 CMake 放入变量以节省输入
$cmake = 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$ctest = 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe'
$out = 'D:\code\CodeBrowser\build\default\Debug'

& $cmake --preset default
& $cmake --build --preset default
& $ctest --test-dir build/default -C Debug --output-on-failure
& "$out\open-browser.exe" navigate https://example.com --format json
```

## 预期行为

### navigate https://example.com --format json --with-nav --network-log

应输出具有四个顶级键的 JSON：
```json
{
  "url": "https://example.com/",
  "title": "Example Domain",
  "semantic_tree": { "root": ..., "stats": ... },
  "navigation_graph": { "internal_links": [], "external_links": [...] },
  "network_log": { "total_requests": 1, ... }
}
```

### navigate 其他 URL

- **本地 HTML 文件**：`open-browser navigate bench/site/simple.html --format json`
- **文件 URL**：`open-browser navigate file:///D:/code/CodeBrowser/bench/site/simple.html --format json`
- **仅交互**：`open-browser navigate https://example.com --format json --interactive-only`

### serve / open-server

当前打印骨架消息并退出。不要期望服务器保持运行。

```
> open-browser serve
CDP server skeleton listening on ws://127.0.0.1:9222 (timeout 30s)
HTTP/WebSocket transport will be enabled in the Boost.Beast phase.
```

### map

将 JSON 文件写入磁盘：
```
> open-browser map https://example.com --output kg.json
Knowledge graph written to kg.json
```

## 安装

当前无安装目标。直接从构建目录运行。

## CI/CD

当前无 CI 配置。设置 `.github/workflows/` 或 `Jenkinsfile` 时：

```yaml
# 最低要求：
# - Windows runner
# - Visual Studio 2026 或更新版本
# - vcpkg（全局安装）
# - CMake 3.25+
```

## 跨平台注意事项

项目针对 Windows + MSVC 构建。Linux/macOS 移植将需要：
- 不同工具链的 CMake 预设
- 适用于 Linux 的 spdlog 配置
- cpr 在 Linux 上使用系统 libcurl
- 修复 Windows 特定的 `PageLoader::NormalizeFileUrl` 路径处理
- CTest 在非 Windows 平台上运行
