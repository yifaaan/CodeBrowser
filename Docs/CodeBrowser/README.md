# CodeBrowser 设计文档

CodeBrowser 是一个 C++23 语义浏览器实现，https://github.com/JasonHonKL/Openbrowser的C++重新版本。

## 文档索引

| # | 文档 | 内容 |
| --- | --- | --- |
| 00 | [架构概览](00-architecture.md) | 模块布局、Rust 到 C++ 映射、核心流程 |
| 01 | [核心引擎](01-core-engine.md) | 页面加载、语义提取、导航图、格式化输出 |
| 02 | [CLI/CDP/REST 服务](02-cdp-server-cli.md) | 命令行接口、CDP 协议路由、REST 服务 |
| 03 | [高级功能](03-advanced-features.md) | 知识图谱、挑战检测、PDF、JS 运行时等 |
| 04 | [测试与迁移](04-test-migration.md) | 测试策略、黄金测试、各层测试覆盖 |
| 05 | [构建与运行](05-build-and-run.md) | 构建命令、运行命令、预期行为 |
| 06 | [依赖管理](06-dependencies.md) | vcpkg 策略、清单、使用映射 |
| 07 | [开发规范](07-development-conventions.md) | 命名、风格、错误处理、边界规则 |
| 08 | [API 与 Schema](08-api-and-schemas.md) | JSON 形状、CDP 合约、CLI 协议 |
| 09 | [模块参考](09-module-reference.md) | 每个源文件的技术细节和演进方向 |
| 10 | [兼容性矩阵](10-compatibility-matrix.md) | Openbrowser 兼容性追踪 |
| 11 | [路线图](11-roadmap-next-sprints.md) | 冲刺计划和时间线 |
| 12 | [故障排除](12-troubleshooting.md) | 常见构建/运行时问题 |

## 核心原则

1. **兼容性优先** — 测量 CLI、JSON、CDP 和 REST 边界的行为一致性
2. **库优先** — 通用基础设施来自 vcpkg 包，项目代码聚焦语义行为
3. **渐进式实现** — 从骨架到完整，每个冲刺保持可构建和可测试
