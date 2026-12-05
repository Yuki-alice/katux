# Katux 设计文档

## 1. 目标与非目标

### 目标
1. **替代 Zotero 的日常 80%**：导入 PDF、元数据管理、阅读、高亮、笔记、导出引用。
2. **低资源**：8 GB 内存 / 老旧核显 / 远程桌面下流畅；空闲内存 < 100 MB，打开 3 篇论文 < 250 MB。
3. **绿色便携**：Windows 解压即用，无需管理员权限；支持便携模式（数据在程序目录）。
4. **数据开放**：所有数据都能脱离 Katux 使用（PDF 文件夹 + Markdown + SQLite + BibTeX）。
5. **从 Zotero 迁移**：导入 Zotero 库（`zotero.sqlite` + storage）及 BibTeX。

### 非目标（至少 1.0 前不做）
- 浏览器 Connector、自建云同步、插件系统、Word/LibreOffice 引文插件、协作。
- 这些正是 Zotero 臃肿的主要来源。同步交给网盘 / Git / Syncthing。

## 2. 技术选型

| 关注点 | 选择 | 理由 |
|---|---|---|
| 语言 | C++17/20 | Qt 一等公民 |
| UI | **Qt 6 Widgets**（不用 QML） | 软件光栅化稳定、内存低、IME 成熟、老机/远程桌面友好 |
| 样式 | QSS 主题（亮/暗） | 类 CSS，跟随系统配色（Qt 6.5+） |
| PDF | **QtPdf / QtPdfWidgets**（PDFium） | Qt 官方模块，BSD 许可；后续可抽象接口换 MuPDF |
| 数据库 | SQLite（Qt SQL `QSQLITE` 驱动）+ FTS5 | 零部署，全文检索 |
| Markdown 编辑 | `QPlainTextEdit` + `QSyntaxHighlighter` | 大文本性能好、IME 稳 |
| Markdown 预览 | md4c → HTML → `QTextBrowser`（可选） | 轻量；公式先以源码显示，后续再议 |
| 网络 | `QNetworkAccessManager` | DOI → Crossref / arXiv 元数据 |
| 构建 | CMake + Ninja | |
| CI | GitHub Actions（Windows MSVC + macOS Universal） | 单台 Mac 即可发布双平台 |

Qt 最低版本：**6.8 LTS**（macOS 12+，Windows 10+）。

## 3. 架构

```mermaid
flowchart TD
    subgraph UI["UI 层 (Widgets)"]
      LibView["文献库视图 QTreeView/QTableView"]
      Reader["阅读器 QPdfView + 高亮覆盖层"]
      Editor["笔记编辑器 QPlainTextEdit"]
    end
    subgraph Svc["服务层"]
      LibSvc["LibraryService 增删改查/标签"]
      MetaSvc["MetadataService DOI/arXiv 抓取"]
      NoteSvc["NoteService .md 读写/自动保存"]
      AnnSvc["AnnotationService 高亮/摘录"]
      IOSvc["Import/Export Zotero, BibTeX, CSL-JSON"]
    end
    Store["存储层: SQLite + 文件系统"]
    UI --> Svc
    Svc --> Store
```

### 目录结构（规划）
```
src/
  app/          main.cpp, MainWindow, 设置, 主题
  library/      文献库模型与视图
  reader/       PDF 阅读器, 页面缓存, 高亮层
  notes/        Markdown 编辑器, 高亮器, 预览
  core/         数据库, 模型实体, 服务
  io/           Zotero/BibTeX 导入导出, Crossref 客户端
resources/      图标, QSS 主题, 翻译
tests/          Qt Test 单元测试
```

## 4. 数据布局

一个"库"就是一个普通文件夹：

```
KatuxLibrary/
  katux.sqlite          # 元数据、标签、高亮、全文索引
  files/                # PDF，按 citekey 命名: smith2023attention.pdf
  notes/                # 每篇文献一个 Markdown: smith2023attention.md
```

- 便携模式：程序目录下存在 `portable.flag` 时，配置与默认库都放在程序目录。
- 笔记文件头部带 YAML front matter，脱离 Katux 也能被 Obsidian 等识别：

```markdown
---
citekey: smith2023attention
title: "Attention Is All You Need"
doi: 10.48550/arXiv.1706.03762
---

## 摘录
> 原文摘录…… [p.3](katux://open/smith2023attention?page=3)
```

### 核心表（初稿）
| 表 | 字段 |
|---|---|
| `items` | id, citekey(唯一), type, title, year, doi, url, abstract, file_path, added_at, updated_at |
| `creators` | id, item_id, role, family, given, position |
| `tags` / `item_tags` | 标签与多对多 |
| `collections` / `item_collections` | 分组（支持嵌套 parent_id） |
| `annotations` | id, item_id, page, rects(JSON), color, text, comment, created_at |
| `fts_items` | FTS5：title, abstract, creators, fulltext |

## 5. 性能策略

1. **页面缓存有上限**：LRU，按字节计（默认 128 MB），超出即淘汰；离开视口的页释放位图。
2. **按缩放分级渲染**：滚动中先显示低分辨率，停止后再精绘。
3. **后台线程**：PDF 全文抽取、FTS 建索引、元数据抓取放 `QThreadPool`，UI 线程只做绘制。
4. **懒加载**：文献列表用 Model/View 虚拟化；启动时不打开任何 PDF。
5. **体积**：部署时去掉 `opengl32sw`、d3dcompiler、翻译与无用插件。

## 6. 关键交互

- **分栏阅读**：左 PDF，右笔记（`QSplitter`，可交换、可隐藏）；多篇用标签页。
- **摘录**：选中 PDF 文本 → 快捷键 → 以引用块 + 页码链接插入笔记光标处。
- **回跳**：点击笔记中的 `katux://` 链接 → 跳转对应 PDF 页并闪烁高亮。
- **快速添加**：拖入 PDF → 后台识别 DOI → 抓取元数据 → 生成 citekey 并重命名。

## 7. 路线图

| 里程碑 | 内容 |
|---|---|
| **M0 骨架** | CMake 工程、主窗口分栏、打开 PDF、编辑并保存 .md、CI 双平台产物 |
| **M1 文献库** | SQLite 模式、导入 PDF、列表/搜索/标签、citekey 生成 |
| **M2 阅读+笔记** | 页面缓存、高亮层、摘录到笔记、页码回跳、自动保存 |
| **M3 元数据** | DOI/arXiv 识别与抓取、BibTeX/CSL-JSON 导出 |
| **M4 迁移** | Zotero 库导入、BibTeX 导入 |
| **M5 打磨 → 0.1 发布** | 主题、快捷键、便携模式、设置、性能基准 |

## 8. 风险

| 风险 | 对策 |
|---|---|
| QtPdf 高亮/批注 API 有限 | 高亮自绘覆盖层，存库不写回 PDF；必要时抽象 `PdfEngine` 换 MuPDF（需转 AGPL，慎重） |
| Mac 开发、Windows 使用的差异（DPI、字体、路径） | 工位机作为主测试机；CI 产物每次实测 |
| macOS 未签名被 Gatekeeper 拦截 | README 说明放行方法；后续视情况签名公证 |
