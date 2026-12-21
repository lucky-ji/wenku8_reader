# 第三方来源与许可证

轻小说文库及其独立 SDK 的自有代码、文档与资源采用 [MIT + NO CLAUDE（MITNC-1.0）](LICENSE)，采用 [The Shop 的协议原文](https://github.com/the-shop/mitnc/blob/c60939f0d38bcd3368c16680de33d2cf96adb87a/LICENSE) 并填写本项目版权信息。下列组件各自的版权、许可和源文件声明继续有效，不能以本项目许可证替代。第三方源码不参与自有代码的命名或格式整理。

## 分发组件

| 组件 | 版本与用途 | 许可证与原始文本 |
| --- | --- | --- |
| [curl](https://curl.se/) | 8.0.1；SDK HTTP 传输 | curl license；[完整文本](licenses/curl-8.0.1.txt)，源码归档中的 COPYING |
| [TinyXML-2](https://github.com/leethomason/tinyxml2/tree/10.0.0) | 10.0.0；XML 与存储清单 | zlib license；[原始 LICENSE](third_party/tinyxml2/LICENSE.txt) 与源文件头 |
| [libxml2](https://gitlab.gnome.org/GNOME/libxml2) | 2.15.4；HTML/XPath 解析 | MIT 及部分源文件补充声明；[完整文本](licenses/libxml2-2.15.4.txt) |
| [Qt](https://www.qt.io/) | 5.15.2；Core、Gui、Widgets、Svg、Concurrent、平台与图片插件 | 本项目选择 [LGPL v3](licenses/Qt-5.15.2-LGPL-3.0.txt)，并附上其引用的 [GPL v3](licenses/Qt-5.15.2-GPL-3.0.txt)。Qt 内置组件声明随对应源码和发行包保留 |
| [Qt Speech](https://code.qt.io/cgit/qt/qtspeech.git/tree/?h=v5.15.2) | 桌面系统文字转语音适配及平台插件；Android 使用自有 JNI 适配，不链接该模块 | 采用 [LGPL v3](licenses/Qt-5.15.2-LGPL-3.0.txt) 许可选项 |
| [Qt WebEngine / Chromium](https://doc.qt.io/archives/qt-5.15/qtwebengine-licensing.html) | 桌面登录与会话；包括 WebChannel 等传递依赖 | Qt 模块许可及 Chromium 多种第三方许可证；[保留声明](licenses/Qt-5.15.2-Chromium.txt)，完整组件归属随实际 Qt 源码和发行包提供 |
| [GNU libiconv / libcharset](https://www.gnu.org/software/libiconv/) | 1.17；Android 编码转换 | LGPL-2.1-or-later；[完整文本](licenses/libiconv-1.17.txt) |
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls/tree/mbedtls-3.6.5) | 3.6.5，Android 与鸿蒙原生网络依赖 | 采用 Apache-2.0 许可选项；[完整文本](licenses/mbedtls-3.6.5.txt)，内置第三方声明以原源码为准 |
| [LLVM libc++ filesystem](https://github.com/llvm/llvm-project/tree/llvmorg-9.0.1/libcxx) | 9.0.1；补足 NDK r21 的 filesystem 实现 | Apache-2.0 WITH LLVM-exception，含 GPL 兼容例外；[完整文本](third_party/libcxx-filesystem/LICENSE.TXT) |
| [OpenSSL](https://www.openssl.org/) | 1.1.1t；部分桌面 Qt 运行组件依赖 | OpenSSL / SSLeay 双许可证；[完整文本](licenses/OpenSSL-1.1.1t.txt) |
| [zlib](https://zlib.net/) | 1.2.13；部分 Qt 运行组件依赖 | zlib license；[完整文本](licenses/zlib-1.2.13.txt) |
| [ICU](https://github.com/unicode-org/icu/releases/tag/release-56-1) | 56.1；官方 Linux Qt kit 的 Unicode 运行依赖 | ICU、Unicode 数据及原始附加条款；[完整原始许可](licenses/icu-56.1.txt)，未经修改的源码地址和摘要见 [依赖来源](docs/DEPENDENCIES.md) |

Windows 默认 SDK cURL 使用系统 Schannel，不为此链接 OpenSSL。Android 系统 WebView 由操作系统提供，不随 APK 分发 Chromium。Qt AndroidExtras 的许可随 Qt 5 相应模块保留。上表描述本项目使用的版本；改用系统 cURL 或其他 Qt 构建时，必须按实际依赖更新发行材料。

听书通过 Windows SAPI、macOS 系统语音、Linux Speech Dispatcher 或 Android TextToSpeech 调用用户设备上的语音引擎与音色。本项目不分发这些系统语音数据，也不附带云端语音 SDK、API 密钥或自建语音服务。系统音色可能需要联网；应用默认不允许联网音色合成，用户明确允许后由所选系统引擎按其服务规则处理文字。语音引擎与音色的许可和隐私规则由对应提供方维护。

原生桌面构建补充：Linux x86_64 与 macOS Intel 使用官方 Qt 5.15.2，macOS SDK cURL 使用系统 SecureTransport；Linux SDK cURL 使用发行版 Mbed TLS，采用 Apache-2.0 许可选项。Ubuntu 24.04 ARM64 使用系统 Qt 5.15.13、Qt WebEngine 5.15.16 及系统 Mbed TLS，不随应用复制这些系统库。Linux 包内的 `BUILD-METADATA.json`、`RUNTIME-DEPENDENCIES.txt` 与对应源码材料记录实际系统包及源码版本，不能将其视为使用了表中全部同版本的私有库。QtMacExtras、QtX11Extras 等实际分发模块的原始源码与声明随桌面对应源码保留。

macOS ARM64 使用 Homebrew Qt 5.15.19 和操作系统提供的 WKWebView。程序包记录实际分发的 Homebrew 组件及其版本、构建配方和源码来源，随包保留组件许可。参见 [依赖来源](docs/DEPENDENCIES.md)。

鸿蒙 HAP 的 SDK 桥接库静态链接 cURL、libxml2、TinyXML-2 和 Mbed TLS，并分发 DevEco 工具链的 `libc++_shared.so`。ArkUI、ArkWeb 和 ICU 由系统提供。依赖原始文本随 HAP 分发。[鸿蒙构建说明](platform/harmony/README.md)

iOS 使用系统 WKWebView、SecureTransport 和编码转换库。应用静态链接 Qt 5.15.2、Qt Speech 与 C++ SDK，使用上述同版本组件的原始许可与对应源码。[iOS 构建与登录验证](platform/ios/README.md)

项目的线性 SVG 操作图标为自有资源；不包含外部图标字体。应用图标为本项目生成的视觉资源。小说、封面和插图仅在用户运行时从内容来源获取，不作为源码或安装包素材分发。

## 协议与交互参考

- [MewX/light-novel-library_Wenku8_Android](https://github.com/MewX/light-novel-library_Wenku8_Android)：公开协议、XML 与返回码参考，保留其 GPL v2 来源归属。历史 v1.9 参考提交为 `5fa7ad6e887b227e4c4c207e6c2c09ac2a324b97`。不链接其 Android 库，也不分发其字体、图片或广告组件。
- [Hikari](https://github.com/15dd/hikari_novel_flutter)（MIT）、[niuhuan/wild](https://github.com/niuhuan/wild)（GPL-3.0）、[pywenku8api](https://github.com/WorldObservationLog/pywenku8api)（AGPL-3.0）：用于核对可观察的 URL、表单和页面约定，未复制或链接其代码、资产或二进制。
- [LightNovelReader](https://github.com/Xempastissimo/LightNovelReader)：用于核对公开榜单 URL 与页面结构说明，未复制或链接其实现、测试、资产或二进制，不属于运行依赖。
- [wenku8-opds-readme](https://github.com/WorldObservationLog/wenku8-opds-readme)：OPDS 服务说明参考，未复制或分发其服务实现。
- [KOReader](https://github.com/koreader/koreader)、[Readest](https://github.com/readest/readest)、[Legado](https://github.com/Jer-Chao/legado)、CoolReader、Lector 和 foliate-js：阅读交互和架构研究参考，未复制、链接或分发它们的代码或资源，不属于本项目运行依赖。
- 听书的播放状态、逐段定位和控制布局参考 Legado 与 Readest 的公开功能组织；分段、状态控制与各平台系统语音适配均为本项目自行实现，未复制上游代码或资源。

## 对应源码与再分发

MITNC-1.0 的排除条款仅适用于本项目有权许可的作品。第三方库可按原许可单独使用和分发。允许用户为自行使用而修改、替换或重新链接 LGPL 库，并为调试这些修改而对组合程序进行逆向工程。

桌面端可替换与原版接口兼容的 Qt 动态库和插件。静态链接或需重新打包的平台可获取对应版本的应用及库源码，按[构建指南](docs/BUILDING.md)重新编译和安装。Android 可重建 [libiconv 和 libcharset](docs/ANDROID_BUILD.md)，替换依赖前缀后重新构建并使用自己的密钥签名。iOS 可将 QT5_IOS_ROOT 指向修改后的 Qt 套件，按 [iOS 构建说明](platform/ios/README.md)重新链接并自行签名。

本项目、SDK、平台适配及构建脚本从 [主仓库](https://github.com/lucky-ji/wenku8_reader) 获取；正式版本代码通过对应标签定位。仓库中的第三方源码与原始归档保持原样，其他依赖的精确版本、完整原始源码地址和摘要见 [依赖来源](docs/DEPENDENCIES.md)。Release 手动附件仅包含编译好的发布包，不再作为工程源码下载入口。源码获取方式的调整不改变任何组件的许可证或对应源码义务；重新分发时应持续保证匹配源码、原始声明和必要构建信息可获取，不能以摘要或上游首页替代实际匹配源码。

发布包的 `licenses/` 与源码归档中应保留完整原始声明。使用系统组件、不同 Qt 安装或不同 TLS 后端重新打包时，应重新核对实际分发的组件与源码。Microsoft CRT 等运行库遵循各自再分发条款，保留原始许可。

## 原始源码完整性

下列摘要记录原始依赖文件，第三方源文件的版权和许可证不作更改：

```text
curl-8.0.1.zip        9298ef7bfa305c4ea36752a7d44b7aa63aa3074650ab03abad0fe2d7225e514c
libxml2-2.15.4.tar.xz 98087fd181d9070724f3fbc65c7377db03038eb92bd882374daff44940138821
tinyxml2.cpp         d5a7fd2ad255d716c4d2a64d5686f90c7e27a8285c49c59a5d105cb400bdf703
tinyxml2.h           02f2389feb67fbb3efe42aaa6942034bc7d54695f357c5aac3cbd2f78a06ca4a
```
