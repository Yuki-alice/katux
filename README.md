# Katux

> 轻量、快速、数据开放的文献阅读管理器 —— 边看论文边写 Markdown 笔记。

Katux 面向"受够了 Zotero 臃肿、工位电脑配置有限"的研究者：

- **轻**：Qt 6 Widgets 原生界面，绿色版下载约 15 MB，运行内存目标 < 100 MB（8 GB 内存机器流畅）。
- **快**：PDF 仅渲染可视页，带上限的页面缓存，大文件不卡。
- **开放**：PDF 是普通文件，笔记是普通 `.md`，元数据存 SQLite，可导出 BibTeX / CSL-JSON；同步交给网盘或 Git。
- **免安装**：Windows 解压即用，数据可放在程序目录（便携模式），无需管理员权限。

## 状态

🚧 早期开发中（pre-alpha）。路线图见 [docs/DESIGN.md](docs/DESIGN.md#路线图)。

## 平台

| 平台 | 最低版本 |
|---|---|
| Windows | 10 1809+ (x64) |
| macOS | 12+（Universal: Apple Silicon + Intel） |

## 构建

macOS 开发环境搭建见 [docs/DEV_SETUP_MACOS.md](docs/DEV_SETUP_MACOS.md)。快速版：

```bash
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="$HOME/Qt/6.8.3/macos" -DCMAKE_BUILD_TYPE=Debug
cmake --build build
open build/katux.app
```

## 文档

- [设计文档](docs/DESIGN.md)：目标、架构、数据模型、路线图
- [macOS 开发环境](docs/DEV_SETUP_MACOS.md)
- [贡献指南](CONTRIBUTING.md)

## 许可证

[GPL-3.0](LICENSE)。Qt 以 LGPL-3.0 使用；QtPdf 基于 PDFium（BSD-3-Clause）。
