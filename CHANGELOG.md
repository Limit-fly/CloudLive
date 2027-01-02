# 云上直播更新记录

## v1.1.18 · Windows x64

- 搜索支持「综合」「直播间名」「主播名」。先显示已加载的匹配房间，再合并平台返回的结果。
- 抖音推荐和分类支持继续翻页。异步加载封面的房间会先显示标题，再补全缩略图。
- 游客发言栏置灰。抖音扫码确认后重新核对当前会话，避免旧页面的结果覆盖新状态。
- Windows 三个平台收到登录成功结果后立即关闭扫码框，自动刷新昵称和关注列表。还在等待手机确认或安全验证时，窗口保持打开。
- 停止抖音推荐和分类列表中自动播放的预览，减少浏览列表时的网络和解码开销。
- 从 v1.1.16 升级的用户还会获得未开播房间自动返回「关注」的改进。网络超时或状态不明时保留当前画面。

### 下载与升级

[安装版](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.18/CloudLive-Setup-x64.exe) · [绿色版](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.18/CloudLive-Portable-x64.zip) · [SHA-256 校验文件](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.18/SHA256SUMS.txt) · [源码](https://github.com/Limit-fly/CloudLive/tree/v1.1.18)

已有版本可从账号菜单检查更新，或关闭播放器后覆盖原目录。请勿先卸载，以保留本机登录会话、观看历史与设置。安装程序尚未进行 Windows 代码签名。

## v1.1.17 · Windows x64

- 切回 B 站、斗鱼或抖音时，同时加载上次的直播间并核对开播状态。确认未开播或轮播后，立即停止加载并返回该平台的「关注」页。
- 网络超时、接口异常或房间号不匹配时保留当前页面。快速切换平台、换房或进入多屏后，旧请求不会把新画面切走。

## v1.1.16 · Windows x64

### 抖音主播会员

- 支付回执与会员生效分开显示。收到「购买成功」或「支付成功」后先核对会员状态。抖音明确确认开通、续费，或会员有效期增加后，才提示会员生效。
- 修复扫码等待超过 90 秒后可能错过结果的问题。关闭付款面板后自动核对同一主播的会员详情，确认生效后刷新有效期，不自动提交订单。
- 支持已开通用户的会员入口和日期格式。详情页会显示当前会员状态和剩余天数，过期天数增加不会被误判为续费。
- 若已付款但尚未确认会员生效，请先核对抖音订单和会员页，勿重复支付。直接关闭二维码不代表订单已取消。

### 安装与升级

- [安装版](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.16/CloudLive-Setup-x64.exe) 支持选择安装目录和桌面快捷方式。
- [绿色版](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.16/CloudLive-Portable-x64.zip) 请完整解压到可写目录。
- 手动更新前请从托盘退出，直接覆盖原目录以保留登录、历史和偏好。请勿先卸载。
- [SHA256 校验文件](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.16/SHA256SUMS.txt)

## v1.1.15 · Windows x64

### 抖音主播会员

- 修复确认续费后补差价二维码可能被隐藏或移到窗口外的问题。抖音返回付款面板时，原有面板会贴在会员窗口下方，并随窗口大小缩放。
- 区分等待平台响应、付款提示、会员有效期变化和结果未确认等状态。关闭付款面板不代表订单已取消。未收到明确结果时，请先核对会员状态和平台订单，避免重复提交。
- 部分房间需先关注主播才会显示会员入口。请核对主播、套餐及金额，确认操作可能立即扣款。软件不提供单独的充值入口。

### 关注、粉丝团和直播间

- B 站、斗鱼和抖音都可在音量右侧关注或取消关注。多屏时每个画面上方独立显示操作按钮，鼠标移入时显示背景。
- 粉丝勋章和粉丝团窗口按平台内容调整大小，减少白边。斗鱼会等粉丝团内容加载后再显示面板。
- 优化 B 站和斗鱼网页聊天栏的收起与恢复，以及直播间短号跳转后的聊天发送目标校验。
- 加快关注状态读取、列表和搜索结果首屏显示。缩略图在后台解码和缩放，减少翻页时卡顿。

### 安装与升级

- [安装版](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.15/CloudLive-Setup-x64.exe) 支持选择安装目录和桌面快捷方式。
- [绿色版](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.15/CloudLive-Portable-x64.zip) 请完整解压到可写目录。
- 手动更新时先从托盘退出，直接覆盖原目录，保留登录、历史和偏好。请勿先卸载。
- [SHA256 校验文件](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.15/SHA256SUMS.txt)

## v1.1.12 · Windows x64

### 抖音网页聊天

- 修复点击网页聊天栏左上角收起图标后，可能显示「已退出直播间，无法评论」且无法重新展开的问题。收起时保留原聊天输入框。
- 点击画面右上角的「‹」重新展开聊天栏，也可使用底栏「显示聊天」或 Ctrl+H。
- 隐藏在线观众栏右上角的纸飞机图标，保留底部发送按钮及表情入口。

### 安装与升级

- [安装版](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.12/CloudLive-Setup-x64.exe) 支持选择安装目录和桌面快捷方式。
- [绿色版](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.12/CloudLive-Portable-x64.zip) 请完整解压到可写目录。
- 手动升级请先从托盘退出，再覆盖原目录，保留登录、历史和偏好。旧版若已提示退出直播间，请先保存草稿，再重新进入房间。
- [SHA256 校验文件](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.12/SHA256SUMS.txt)

## v1.1.11 · Windows x64

### 关注与个性化设置

- 启动时直接打开 B 站「关注」，首次切入斗鱼和抖音也会显示各自的关注列表。正在直播和暂未开播的主播分组显示。
- 可从托盘右键菜单和账号菜单打开设置，管理当前用户的开机启动选项。
- 支持中英文切换、跟随 Windows 强调色和自定义 RGB 或十六进制主题色。
- 开机启动默认关闭。切换语言不会翻译直播标题、聊天消息或平台原生网页。

### 下载与升级

- [安装版](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.11/CloudLive-Setup-x64.exe) 支持选择安装目录和桌面快捷方式。
- [绿色版](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.11/CloudLive-Portable-x64.zip) 请完整解压至可写目录。
- 手动升级时，请先从系统托盘退出程序，再覆盖安装或解压至原目录。请勿先卸载，以保留登录、历史和设置。
- [SHA256 校验文件](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.11/SHA256SUMS.txt)

## v1.1.10 · Windows x64

### 多显示器与系统托盘

- **记住上次使用的屏幕。** 例如，在 2 号屏退出播放器后，下次启动会在 2 号屏最大化。找不到原显示器时，窗口会回到主屏。
- **自定义关闭方式。** 点击窗口关闭按钮，可选择「最小化到托盘」或「退出程序」。勾选「记住我的选择」后，下次关闭直接执行所选操作。
- **随时修改选择。** 在账号菜单或托盘右键菜单的「关闭窗口时」中，可切换关闭方式或恢复「每次询问」。

收起到托盘后，直播会继续播放并使用流量。点击托盘图标可恢复窗口。要停止播放并关闭程序，请右键点击托盘图标，选择「退出程序」。

### 下载与升级

- [安装版 CloudLive-Setup-x64.exe](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.10/CloudLive-Setup-x64.exe) 支持选择安装目录和桌面快捷方式。
- [绿色版 CloudLive-Portable-x64.zip](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.10/CloudLive-Portable-x64.zip) 完整解压后运行 CloudLive.exe。
- 手动升级前请彻底退出播放器，覆盖安装或完整解压至原目录。请勿先卸载，以保留登录状态、观看历史和设置。
- 可下载 [SHA256SUMS.txt](https://github.com/Limit-fly/CloudLive/releases/download/v1.1.10/SHA256SUMS.txt) 核对两个文件的校验值。

## v1.1.9 · Windows x64

- 修复 B 站、斗鱼和抖音网页版聊天栏四角露出底层背景的问题。固定侧栏边界，避免输入时底部横向滚动条挤动画面，保留消息列表纵向滚动和输入框圆角。
- 安装版与绿色版随附 VC++ x64 动态库。Windows 10 和 11 缺少 WebView2 时，可从播放器启动微软在线安装程序，也可下载独立安装包后重新检测。
- 按平台拆分分类、列表、搜索、账号和部分礼物逻辑，分离共享组件、主题资源、测试与打包脚本。

### 下载与升级

- 安装版请选择 CloudLive-Setup-x64.exe，绿色版请选择 CloudLive-Portable-x64.zip。升级前请退出播放器，安装或完整解压至原目录。请保留原有历史、缓存和设置文件。
- WebView2 引导程序需要联网。离线电脑可使用[微软官方 x64 独立安装包](https://developer.microsoft.com/microsoft-edge/webview2/#download)。Windows 7 SP1 仍需预装兼容的 WebView2 109。

## v1.1.8 · Windows x64

本次更新包含上一个公开版本 v1.1.5 以来的改进，重点是缩短切台等待时间，修复语音房黑屏和清晰度切换误报。

### 播放与切台

- 返回已浏览的分类时先显示缓存的直播间列表，按需刷新。快速切换时取消过期请求，单屏模式继续停止上一直播间的播放。
- 进房时先确认视频帧可见，再按原来的音量和静音设置播放声音。
- 修复斗鱼和 B 站多人语音房只播放声音、画面全黑或一直加载的问题。语音房现在显示平台提供的背景、头像和麦位。
- 进房和切换清晰度后，在内存中抽查画面，不保存截图。连续检测到黑屏时尝试恢复显示层。音频解码停滞或意外静音时尝试恢复声音，不会自动降低清晰度。

### 清晰度与稳定性

- 改善斗鱼清晰度菜单延迟加载时读不到档位的问题。
- 修正 B 站部分非 16:9 直播间已切换到原画却仍显示未确认的问题。
- 修复快速重启时因临时会话文件已被清理而启动失败的一种情况。操作日志增加首帧耗时、音画恢复和解码异常记录。

### 已知问题

个别抖音直播间仍可能出现音频包解码失败。软件会自动重试一次。若仍无画面或声音，请选中对应直播间，点击「重试」刷新。

### 下载与更新

- **CloudLive-Setup-x64.exe** 为安装版，可选择安装目录和桌面快捷方式。
- **CloudLive-Portable-x64.zip** 为绿色版，完整解压后运行 CloudLive.exe。
- **SHA256SUMS.txt** 包含两个下载文件的 SHA-256 校验值。

已有用户可在账号菜单中选择「检查更新」。正常覆盖更新保留登录状态、观看历史和设置。请勿先卸载，卸载会清除共享登录状态和本机数据。

运行需要 WebView2 Runtime 和 VC++ x64 运行库。安装包未签名。详见[使用说明](https://github.com/Limit-fly/CloudLive/blob/v1.1.8/使用说明.md)。
