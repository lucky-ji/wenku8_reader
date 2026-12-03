# 平台适配

`LoginHost.h` 是客户端登录窗口与会话传输的边界；它属于 Qt 应用适配层，不进入纯 C++ SDK。

- `desktop/`：Qt 5 WebEngine 会话传输与桌面登录窗口。
- `android/`：正式 AndroidManifest、Gradle 配置、Java WebView/资源传输、JNI 与音量键适配。应用 ID 为 `io.github.lucky_ji.wenku8_reader`。
- `windows/`：Windows MSI、图标及本地打包维护工具。
- `apple/`：iOS 和 macOS Apple Silicon 共用的 WKWebView 会话核心，以及各自的登录窗口。
- `ios/`：启动界面、系统文件导出和 [构建与登录验证](ios/README.md)。
- `macos/`：Intel 与 Apple Silicon 的应用打包、依赖检查和原生登录测试。[构建指南](../docs/NATIVE_DESKTOP.md)
- `harmony/`：鸿蒙 Stage 工程、ArkUI 界面、ArkWeb 会话和 C++ SDK 的 N-API 桥接。支持 [构建未签名 Release HAP](harmony/README.md)。

平台库只依赖 SDK、公共 Qt 组件与 `reader_widgets`，不依赖主窗口或会话服务。Android 公共资源传输实现虽存放在平台目录，但编译到应用网络组件中，以避免静态库循环依赖。
