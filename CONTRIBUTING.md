# 贡献指南

欢迎 Issue 与 PR！

- 开发环境：见 [docs/DEV_SETUP_MACOS.md](docs/DEV_SETUP_MACOS.md)（Windows 需 Qt 6.8 + MSVC 2022 或 MinGW）。
- 代码风格：C++17，`.clang-format` 为准；类名 `PascalCase`，成员 `m_camelCase`。
- 提交信息：[Conventional Commits](https://www.conventionalcommits.org/)，如 `feat(reader): add page cache`。
- 设计原则：**轻量优先**。新增依赖或常驻功能前请先开 Issue 讨论，参考 [设计文档](docs/DESIGN.md) 的非目标列表。
- 贡献代码即同意以 GPL-3.0 授权。
