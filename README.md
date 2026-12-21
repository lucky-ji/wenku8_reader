# 轻小说文库

<img src="app/resources/app-icon.png" width="112" alt="轻小说文库图标" />

基于 C++17 与 Qt 5 的 Wenku8 阅读客户端，提供独立的纯 C++ SDK。

[![Version](https://img.shields.io/badge/version-1.0.12-315b46)](docs/CHANGELOG.md)
[![License](https://img.shields.io/badge/license-MITNC--1.0-red)](LICENSE)
[![Qt](https://img.shields.io/badge/Qt-5.15-41cd52)](https://doc.qt.io/archives/qt-5.15/)

[下载与发布](https://github.com/lucky-ji/wenku8_reader/releases) · [构建指南](docs/BUILDING.md) · [SDK 架构](docs/ARCHITECTURE.md) · [更新日志](docs/CHANGELOG.md) · [软件许可](LICENSE) · [第三方声明](THIRD_PARTY_NOTICES.md)

SDK 独立版本为 1.1.1，支持初始化时配置自动重试。详见 [SDK 使用说明](sdk/README.md)。

## 功能

- 启动直接进入客户端，后台验证本机会话。在「我的」登录后可使用书架、最近更新和搜索。
- 最近更新滚动到底部自动加载。书架与最近更新支持封面平铺和紧凑列表，浏览卡片显示作者与连载状态。
- 书籍详情显示阅读进度，目录可按卷名或章名筛选。移动书架的继续阅读卡片可关闭。
- 书架、最近更新、搜索结果和本地列表可按作者、连载状态及最近阅读筛选已加载的书目。
- 下载缓存后可离线查找全书，搜索结果显示上下文并可跳到正文。阅读笔记按书保存，支持按原文位置回看和导出 UTF-8 文本。
- 正文与插图阅读，滚动和翻页模式，移动端音量键翻页。
- 每本书独立保存阅读位置，支持阅读历史与书签。
- 本章进度拖动跳转、章内前后循环查找与正文预览，阅读页可直接访问书签和外观。
- 桌面目录、查找与书签侧栏，正文保持可操作；支持快捷键查找、书签、章节切换与全屏。
- 系统字体、正文粗体、即时排版预览，以及可选舒适宽度或全宽阅读。
- 连续切章保留菜单状态，移动端可选阅读常亮，书签支持直达、管理与删除撤销。
- 后台下载缓存与离线阅读。未登录时也能从「下载缓存」打开已下载的小说。支持小说导出、下载进度、暂停与断点恢复。
- 封面缓存、网络失败重试与保留已有内容，应用内提供源码地址与意见反馈入口。
- 在「我的」检查 GitHub 正式版本，发现新版时可打开对应发布页。
- 明亮、暗色、护眼三种外观，桌面与触屏分别适配。

## 听书

从阅读页的“听书”进入，使用系统语音引擎朗读当前小说，支持段落定位、暂停继续、语速与音色选择、自动切章和睡眠定时（支持 1–1440 分钟自定义）。阅读页保留简洁播控；手动滑动正文时暂停自动跟随，可随时重新开启。

当前为前台听书，进入后台会暂停。默认优先离线中文音色，需要联网的系统音色须单独允许。设备需安装可用的文字转语音引擎和语音数据，详见 [听书说明](docs/READ_ALOUD.md)。

## 下载与阅读设置

下载缓存与用户保存的小说文件分别管理，可按用途选择。

- **下载缓存**：保存在应用数据目录，由应用管理，用于应用内离线阅读。Android 使用内部私有存储，不要求文件管理器或共享目录权限；卸载应用会清除。桌面端使用应用数据目录，设备所有者或管理员仍可访问，并非加密保险箱。
- **下载到本地**：首次操作选择目录，之后自动记住。Android 通过系统目录选择器授予所选目录权限；如权限撤销或目录被移除，可在「下载与存储」重新选择。
- 每本书保存到独立目录，包含 `novel.txt`（UTF-8）与 `index.html`（离线阅读），勾选包含插图时一并保存图片。重名时新建目录，不覆盖已有文件。
- 本地下载优先复用已有完整缓存；缺少内容时联网补全到临时空间。仅下载到本地不会将该书加入缓存书库，两者可分别使用。
- 下载使用复用当前登录状态的独立网页会话，与前台浏览和阅读分开请求；两种下载均使用后台队列，不锁定页面；在「下载缓存」查看缓存与本地下载的进度、暂停、继续和移除记录，完成时显示自动消失且不拦截点击的浮动提示。
- 每个已完成章节和图片均持久化保存。程序异常退出后，重新打开并验证原账号即可自动恢复运行中及排队任务；手动暂停的任务保持暂停。断点为章节/图片级，尚未下载完整的单次响应会重新请求。
- Android 系统休眠或结束进程时，任务可能被暂停；本功能不承诺进程结束后仍持续联网，重新打开应用会按断点继续。
- 阅读设置新增行距、段落间距与页边留白，设置自动保存，排版变化保留原阅读位置。

## 平台

| 平台 | 状态 | 登录组件 |
| --- | --- | --- |
| Windows x64 / x86 | 安装包、便携包构建与校验通过 | Qt 5 WebEngine |
| Android ARM64 / ARMv7 / x86 / x86_64 | Release 构建与架构检查通过 | Android 系统 WebView |
| Linux x86_64 | Ubuntu 22.04 原生构建与启动检查通过 | Qt 5 WebEngine |
| Linux ARM64 | Ubuntu 24.04 原生构建与启动检查通过 | 系统 Qt 5 WebEngine |
| macOS Intel x86_64 | 原生构建、部署与 WebEngine 启动检查通过 | Qt 5 WebEngine |
| macOS Apple Silicon ARM64 | 原生构建、解压启动与本机 HTTPS 会话测试通过，支持 macOS 15 及以上 | 系统 WKWebView |
| 鸿蒙 PC / 手机 / 平板（ARM64） | HarmonyOS 6.0.0+，提供未签名 Release HAP | ArkWeb |
| iOS / iPadOS（ARM64） | iOS 15.0+，提供未签名应用包 | 系统 WKWebView |

需要使用在线书库时，从「我的」打开登录窗口。网站验证成功后自动关闭登录网页，后续操作在 Qt 界面完成。网站可用性及验证要求取决于源站。

## 工程结构

```text
sdk/                 纯 C++ SDK：协议、数据解析、HTTP 抽象、缓存、下载
app/ui/              桌面与移动端界面
app/widgets/         外观、图标、触控与加载组件
app/reader/          正文呈现、阅读位置与书签
app/services/        应用会话、封面与网络协调
app/resources/       图标、登录样式、版本与许可资源
platform/            平台登录、JNI 与打包适配
cmake/               构建与依赖配置
third_party/         构建所需的第三方源码及原始声明
docs/                构建、架构与正式更新记录
licenses/            完整第三方许可证
```

SDK 不依赖 Qt、JNI 或阅读器界面。主程序链接 `Wenku8::Sdk` 库，由平台适配层实现登录与会话传输。需要仅使用 SDK 时可以关闭客户端构建，详见 [架构与 SDK 接入](docs/ARCHITECTURE.md)。

鸿蒙客户端使用 ArkUI 和 ArkWeb，通过 N-API 调用同一个 C++ SDK。适配和打包步骤见 [鸿蒙构建说明](platform/harmony/README.md)。

iOS 和 iPadOS 复用 Qt 5 移动界面与 C++ SDK。模拟器、真机构建与登录验证步骤见 [iOS 构建与登录验证](platform/ios/README.md)。

## 从源码构建

先从主仓库获取工程：

```sh
git clone https://github.com/lucky-ji/wenku8_reader.git
cd wenku8_reader
```

默认获取 `main` 分支。可执行 `git switch --detach v1.0.12` 获取正式版本代码。最新环境与构建说明见主仓库的 [构建指南](https://github.com/lucky-ji/wenku8_reader/blob/main/docs/BUILDING.md)。

需要 CMake 3.24+、支持 C++17 的编译器。客户端仅使用 Qt 5.15；Qt、Visual Studio、Android SDK/NDK 和 JDK 均由开发者自行安装，不包含在源码仓库中。

Windows 在匹配 Qt 的 MSVC x64 开发者终端中执行：

```powershell
$env:QT5_ROOT = "C:/Qt/5.15.2/msvc2019_64"
cmake --preset windows-qt5
cmake --build --preset windows-qt5
```

仅构建 SDK：

```sh
cmake -S . -B build/sdk -DWENKU8_BUILD_CLIENT=OFF
cmake --build build/sdk --config Release
```

第三方依赖的版本、源码地址和摘要见 [依赖来源](docs/DEPENDENCIES.md)。Release 手动附件只保留编译好的发布包。

Android 的 Qt、NDK、JDK 和目标原生依赖必须匹配，四 ABI 可使用 [依赖构建脚本](docs/ANDROID_BUILD.md) 分别准备。Linux/macOS 的原生构建与部署见 [原生桌面指南](docs/NATIVE_DESKTOP.md)。完整配置、APK 生成与打包说明见 [构建指南](docs/BUILDING.md)。

Linux 包依赖对应 Ubuntu 的系统运行库。macOS 包使用 ad-hoc 签名，Apple Silicon 包包含原生 Qt 5 运行库。启动检查与真实账号的登录验收分别进行。

## 反馈与后续计划

问题和建议请通过 [GitHub Issues](https://github.com/lucky-ji/wenku8_reader/issues/new) 提交。应用内「我的」、桌面端「帮助」菜单和「版本说明」也提供意见反馈及项目源码入口。

- **1.0.x**：持续优化阅读体验、触控交互、下载和离线使用，以及跨平台稳定性。
- **1.1.0 计划**：增加本地文件阅读，让用户可以打开自己保存的电子书。
- **后续大版本计划**：扩展其他书源，并逐步完善相应的浏览与阅读体验。

以上为后续规划，尚未实现的功能不属于当前版本能力，具体范围与时间以实际发布说明为准。当前的「下载到本地」仅用于保存 Wenku8 小说，不代表已经支持导入或阅读本地文件。

## 许可与致谢

从客户端 1.0.12 和 SDK 1.1.1 起，自有代码、文档与资源采用 [MIT + NO CLAUDE（MITNC-1.0）](LICENSE)。这是源码可用许可，SPDX 自定义标识为 `LicenseRef-MITNC-1.0`。

第 2 条排除 Anthropic、其关联方、代表其行事的人员及为其利益运行的 Claude 等系统。其他用户可按条款使用、修改、再分发和销售本项目。独立用户可为自己的目的选择工具。再分发时请保留版权与授权声明及第 2 条。完整条款见 [LICENSE](LICENSE)。

此前按 GPL-2.0-only 发布的版本继续适用原许可。第三方组件保留各自版权和许可证；详细来源、适用平台及对应源码安排见 [第三方声明](THIRD_PARTY_NOTICES.md)。

协议研究参考 [MewX/light-novel-library_Wenku8_Android](https://github.com/MewX/light-novel-library_Wenku8_Android) 及其 [项目主页](https://wenku8.mewx.org/)。本项目是独立客户端，与 Wenku8 网站及参考项目无隶属关系。小说内容的权利归各自权利人，源码与安装包不包含小说、个人书架或账号数据。

开发者：[lucky_ji](https://github.com/lucky-ji)。

