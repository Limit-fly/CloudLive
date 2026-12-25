# 云上直播 Android

[下载 APK](https://github.com/Limit-fly/CloudLive/releases/download/android-v1.0.0/CloudLive-Android.apk) · [功能与测试范围](RELEASE.md)

## 使用

点平台标签浏览分类，上下滚动选房。用搜索框输入名称，或输入纯数字房间号直接进入。进入直播间后横向滑动下方工具栏可以使用更多功能。点击「换房」返回该平台的列表。手机返回键可退出全屏或返回列表。

多屏模式可点上方的平台按钮加入或移除直播间。第一次添加某个平台时先选择房间。多路播放会增加网络、耗电和内存开销。网络异常时点「刷新」，也可先切回单屏。

「登录」在应用中打开对应平台的官网，可双指缩放。关闭页面后沿用系统 WebView 中的站点会话。应用不要求输入桌面端凭据，不导入电脑账号。应用保留最近每个平台 50 条观看记录，进入「历史」后可点「清空历史」。清除应用存储会一并删除会话、历史和偏好。

## 开发

使用 JDK 17、Android SDK Platform 35、Build Tools 35.0.0、Python 3.10 以上和 Windows PowerShell。设置 JAVA_HOME 和 ANDROID_HOME 后在仓库根目录执行 `python package.py --android`。输出位于 dist，签名采用 APK v2 / v3。构建脚本只打包所需的图标和共用脚本，无需 WebView2 或 Visual C++。

首次构建在当前 Windows 用户目录的 .android/CloudLive 中生成专属签名文件。密码由 Windows DPAPI 保护。发布者应妥善备份密钥和可恢复的密码，不要提交到仓库。后续覆盖更新须使用同一签名并提高 AndroidManifest.xml 的 versionCode。

- MainActivity 管理平台、选房、多屏组合和前后台生命周期。
- Site、Directory 和 Room 管理站点入口、卡片解析和本机历史。
- Web 限制顶层导航到站点 HTTPS 域名，播放器只通过 evaluateJavascript 调用共用脚本。
- Player 管理视频、音量、画质、弹幕和聊天。Ui 提供统一样式。
- 脚本取自仓库 src/web 及 src/platforms，Windows 与 Android 共用。
