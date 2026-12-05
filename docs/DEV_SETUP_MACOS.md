# macOS 开发环境搭建

适用于 Apple Silicon（M1–M4）与 Intel Mac，macOS 12+。全程约 20 分钟，占用约 5 GB。

## 1. 基础工具

```bash
xcode-select --install            # Clang 编译器，无需完整 Xcode
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"   # 如未安装 Homebrew
brew install cmake ninja pipx git gh
pipx ensurepath
```

## 2. 安装 Qt（固定版本，不用 brew 的 qt）

用 aqtinstall 免登录安装官方二进制（含 Universal 架构）：

```bash
pipx install aqtinstall
aqt install-qt mac desktop 6.8.3 clang_64 -m qtpdf -O ~/Qt
```

安装后路径为 `~/Qt/6.8.3/macos`。可写进 shell 配置：

```bash
echo 'export CMAKE_PREFIX_PATH="$HOME/Qt/6.8.3/macos"' >> ~/.zshrc
source ~/.zshrc
```

> ⚠️ 不要用 `brew install qt` 做发布构建：它会自动升级、仅本机架构，`macdeployqt` 易出问题。
> ⚠️ 不要从源码编译 QtPdf（依赖 Chromium 组件，需数小时）。

（可选）Qt Creator：`aqt install-tool mac desktop tools_qtcreator_gui -O ~/Qt`，或 `brew install --cask qt-creator`。

## 3. 获取代码并构建

```bash
gh repo clone Yuki-alice/katux
cd katux
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
open build/katux.app
```

## 4. 编辑器

**方案 A：Qt Creator** —— 打开 `CMakeLists.txt`，选择 Qt 6.8.3 kit，即可调试。

**方案 B：VS Code** —— 安装扩展：
- CMake Tools（ms-vscode.cmake-tools）
- clangd（llvm-vs-code-extensions.vscode-clangd）
- CodeLLDB（vadimcn.vscode-lldb）调试

工程已开启 `CMAKE_EXPORT_COMPILE_COMMANDS`，clangd 会自动读取 `build/compile_commands.json`。

## 5. 打包（本地验证）

```bash
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build-release
~/Qt/6.8.3/macos/bin/macdeployqt build-release/katux.app -dmg
```

Windows 版需在 Windows 上构建（Qt 6.8.3 `win64_msvc2022_64` + VS 2022 Build Tools），然后：

```powershell
windeployqt --release --no-translations --no-opengl-sw --no-system-d3d-compiler --no-quick-import --compiler-runtime dist\katux\katux.exe
```

## 6. 未签名应用的放行

产物未经 Apple 公证，首次打开会被拦截：
- 系统设置 → 隐私与安全性 → 「仍要打开」；或
- `xattr -cr /Applications/katux.app`

## 7. 跨平台注意事项（在 Mac 开发、在 Windows 使用）

- 快捷键用 `QKeySequence::StandardKey`，Cmd/Ctrl 自动映射。
- 路径一律用 `QDir` / `QFileInfo`，不要手拼 `/`；注意中文路径与 Windows 文件锁。
- 不硬编码字体与像素尺寸；在 Windows 125%/150% 缩放下检查布局。
- 每个里程碑在工位 Windows 机器上构建并实测。
