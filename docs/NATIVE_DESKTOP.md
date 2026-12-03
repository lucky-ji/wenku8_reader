# 原生 Linux 与 macOS 构建

工作流 `Native Qt 5 desktop builds` 支持手动执行，以及限定 `codex/native-desktop-builds` 分支的 push 触发；仅构建和保存 Actions artifacts，不创建标签、不修改 Release、不自动发布。main 的普通 push 不触发构建。

| 目标 | 原生 runner | Qt 来源 | SDK TLS |
| --- | --- | --- | --- |
| Linux x86_64 | Ubuntu 22.04 | 官方 Qt 5.15.2 gcc_64，含 WebEngine | OS Mbed TLS，选择 GPL-2.0-or-later 选项 |
| Linux ARM64 | Ubuntu 24.04 ARM64 | Ubuntu 实际提供的 Qt 5/WebEngine 包，准确版本写入 metadata | OS Mbed TLS，选择 GPL-2.0-or-later 选项 |
| macOS x86_64 | macos-15-intel | 官方 Qt 5.15.2 clang_64，含 WebEngine | 系统 SecureTransport |
| macOS ARM64 | macos-15 | Homebrew Qt 5.15.19，macOS 15 ARM64 bottle | 系统 SecureTransport |

Apple Silicon 的登录窗口使用系统 WKWebView，桌面界面和阅读器使用 Qt 5。账户验证和后台下载各有网页会话通道，共享系统 WebKit 持久数据。Intel 包使用 Qt WebEngine，换用 ARM64 版本时请在「我的」重新登录一次。

桌面听书使用 Qt 5 `TextToSpeech` 与对应的系统引擎。官方 Qt 安装需同时选择 `qtspeech` 模块；Ubuntu ARM64 安装 `libqt5texttospeech5-dev`、`qtspeech5-speechd-plugin`，Linux 运行时需 Speech Dispatcher 及语音数据。打包会检查并复制官方 Qt 的 `texttospeech` 插件，macOS 检查 QtTextToSpeech framework 与系统语音插件；OS 服务和音色仍由系统安装，不随程序包分发。CI 的无声启动检查不能替代中文朗读、音频焦点或耳机拔出验收。

aqtinstall 的 Qt 5.15.2 桌面包中，`qtspeech` 属于默认基础归档，不是 `--modules` 的可选扩展名；工作流安装基础 kit 后检查 `Qt5TextToSpeechConfig.cmake`，避免传入不存在的可选模块名称。

## 运行

在 GitHub Actions 中选择该工作流，使用 `Run workflow` 指定源码 ref；或使用：

```sh
gh workflow run native-desktop.yml --ref main -f ref=main
gh workflow run native-desktop.yml --ref main -f ref=main -f target=macos-arm64
```

工作流检查出指定 ref，分别原生编译完整 SDK、Qt 界面与平台登录适配。Linux 和 macOS Intel 启动部署后的客户端并检查 WebEngine 辅助进程。Apple Silicon 校验原生 Mach-O 和依赖闭合，使用本机 HTTPS 模拟登录检查会话恢复、下载会话共享和切换账号，然后启动部署后的应用。真实账号和源站业务需在用户设备上验收。

每个平台产生 binary 和 provenance 两个 artifact。`BUILD-METADATA.json` 记录实际 commit、Git tree、架构、Qt 版本、Qt 部署模块与系统运行库版本。即使后续仅整理 Git 提交信息，也可以用 tree 比对确认构建源码是否保持一致。

## 安装与运行边界

Linux 以 `.tar.gz` 提供。解压后运行 `wenku8_reader`；`RUNTIME-DEPENDENCIES.txt` 列出所需 Ubuntu OS 运行库。x86_64 包含实际需要的官方 Qt 私有库、插件、WebEngine helper 与资源；ARM64 使用 Ubuntu 系统 Qt，不随包复制 Qt 库。两种包均不复制 OS 库，不能将其视为任意 Linux 发行版通用的静态二进制。中文界面建议安装系统 `fonts-noto-cjk` 字体包；官方 x86_64 Qt kit 另带 ICU 56.1，其原始许可随运行包保留，源码版本与上游地址见 [依赖来源](DEPENDENCIES.md)。

macOS 以 `.zip` 提供应用 bundle。Intel 包最低支持 macOS 10.15，Apple Silicon 包最低支持 macOS 15。打包验证 Mach-O 声明的系统版本、架构和签名。macOS 包使用 ad-hoc 签名，下载后可按系统提示管理打开权限。

### Apple Silicon 本机构建

在 Apple Silicon Mac 上安装 Xcode Command Line Tools、CMake 3.24+、Ninja 和 Homebrew Qt 5。发布工作流使用 macOS 15 的 Qt 5.15.19 bottle。

```sh
brew install cmake ninja qt@5
export QT5_ROOT="$(brew --prefix qt@5)"
cmake --preset macos-arm64-qt5
cmake --build --preset macos-arm64-qt5
bash platform/macos/package.sh build/macos-arm64 "$QT5_ROOT" out/macos-arm64 arm64
```

## 源码与许可

自编译先从主仓库克隆工程，再按本页配置原生环境：

```sh
git clone https://github.com/lucky-ji/wenku8_reader.git
cd wenku8_reader
```

可切换到 Releases 页面对应的 Git 标签获取正式版本代码。Qt 5、ICU、TLS 后端等第三方依赖的固定版本、地址和摘要见 [依赖来源](DEPENDENCIES.md)。

Actions 的 provenance artifact 仅用于记录构建身份、系统包和原始声明，不作为用户获取工程源码的入口，也不上传为 Release 附件。Release 手动附件仅保留编译好的平台发布包。

Linux ARM64 的系统 Qt 版本不假定为 5.15.2；实际版本在运行包的 `BUILD-METADATA.json` 中记录。系统 Qt 和 OS 库未随二进制复制，作为明确的系统前置依赖处理。重新分发时仍需遵守各组件原始许可并保留相应声明与源码获取安排。
