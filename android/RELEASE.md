## 云上直播 Android v1.2.10

- 三个平台只显示账号登录表单，移除扫码登录入口。密码、短信和安全验证由各平台提供。
- 可按直播间名或主播名搜索，优先展示已加载的匹配房间。未登录时禁用发言栏。
- 抖音推荐和分类改为分批读取、按房间号去重，并在图片加载后补齐封面。
- 停止抖音列表自动播放的预览。切回单屏时发现上次的房间已下播，会返回该平台的「关注」页。
- 优化直播间、会员和礼物面板的首次加载。抖音礼物列表可能先显示部分预览，价格核实后才能选择和赠送。

### 测试范围

在雷电模拟器上检查了三个平台的账号登录表单、密码和验证码切换、游客发言限制、已登录账号的关注列表、单屏和多屏播放、礼物与会员面板。未发送短信、赠送礼物或提交付款。

### 升级

在「设置 → 软件更新」中检查更新，或[下载 APK](https://github.com/Limit-fly/CloudLive/releases/download/android-v1.2.10/CloudLive-Android.apk) 覆盖安装。请勿先卸载，以保留登录会话、观看历史和偏好设置。

[SHA-256 校验文件](https://github.com/Limit-fly/CloudLive/releases/download/android-v1.2.10/Android-SHA256SUMS.txt) · [本版源码](https://github.com/Limit-fly/CloudLive/tree/android-v1.2.10/android)

## 云上直播 Android v1.2.7

### 直播间和弹窗

- 修复 Android 重建界面后跳回 B 站的问题。现在会恢复原平台、各平台的直播间和多屏勾选。正常退出后重新启动仍默认进入 B 站关注页。
- 切换平台或换房后，旧列表的延迟点击不会再打开错误的房间。
- 主界面和弹窗忽略手柄按键和摇杆输入，避免误切平台或误关窗口。触屏、鼠标和键盘仍可使用。
- 修复多屏同看时抖音礼物列表偶尔为空的问题。首次加载仍可能需要等待片刻。

界面重建后不会自动重新打开会员、送礼或付款窗口。若之前已提交订单，请先核对平台记录，避免重复支付。

### 测试范围

已在雷电模拟器上测试 B 站、斗鱼和抖音的换房、重复打开会员和礼物面板、单屏与多屏切换，以及系统重建界面后的房间恢复。测试未提交赠送或付款操作。

### 升级

可在应用内打开「设置 → 软件更新 → 检查更新」，或[下载 Android 安装包](https://github.com/Limit-fly/CloudLive/releases/download/android-v1.2.7/CloudLive-Android.apk)直接覆盖安装。请勿先卸载，以保留登录、观看历史和偏好设置。

[SHA-256 校验文件](https://github.com/Limit-fly/CloudLive/releases/download/android-v1.2.7/Android-SHA256SUMS.txt) · [本版源码](https://github.com/Limit-fly/CloudLive/tree/android-v1.2.7/android)
