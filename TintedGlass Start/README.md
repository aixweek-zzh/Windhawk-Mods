# TintedGlass Start 1.6.1

这是一个面向 Windows 11 的 Windhawk 开始菜单模组。它只保留 TintedGlass 风格的玻璃材质，并补充开始菜单、搜索页和任务栏搜索浮窗的布局控制。

<p align="center">
  <a href="./示例图.png">
    <img src="./示例图.png" alt="TintedGlass Start 开始菜单的半透明玻璃背景与七列固定应用布局" width="720">
  </a>
  <br>
  <sub>七列固定应用布局与玻璃背景 · 点击查看原图</sub>
</p>

## 已实现功能

- 首页隐藏顶部搜索框、“已固定”标题和右侧“显示简略信息”按钮。
- “已固定”标题和“显示简略信息”控件通过可见性属性回调永久禁用，同时关闭鼠标和键盘交互，不使用持续轮询。
- 保留原生键盘搜索逻辑。在开始菜单打开时直接输入文字，仍然进入 Windows 搜索结果页，搜索结果页保留输入框。
- 首页、搜索页和任务栏搜索浮窗共用玻璃模糊、半透明调色、圆角和尺寸参数。
- 固定应用文件夹展开层使用与主菜单相同的玻璃背景、模糊和圆角。
- 玻璃背景使用高斯模糊 18 和半透明黑色调层，透明度可以在设置中用百分比调整。
- 设置修改后会立即刷新已注入的界面。重新打开开始菜单即可看到完整效果。

## 1.6.1 文件夹背景修复

旧版只在开始菜单刷新时选择文件夹内第一个宽度大于 220、高度大于 150 的可见边框。本机记录到文件夹收起时，原生亚克力底板只有 2 × 2 逻辑像素，首次展开可能错过样式更新。

新版通过 `StartFolderModal` 下的 `Root`、`LightDismissLayer` 和 `ContentControl` 识别底板。只对根网格中唯一的匿名直属边框应用玻璃，尺寸为零时也可生效。模板不明确时跳过，避免误改应用图标。

文件夹展开、内容加载或背景被重新赋值时，模组会合并同一批通知，只更新文件夹。内容区沿通往图标列表的路径处理不透明纯色和亚克力背景，保留应用磁贴、名称编辑框和点击空白处关闭的遮罩。没有新增定时轮询。

## 设置说明

### 每行图标数量

宽度不再直接填写逻辑像素，而是填写每行能够容纳的图标数量，范围为 1 到 12，建议使用 4 到 10。

当前固定网格参数如下。

- 左右留白均为 65 px
- 单个图标槽位为 32 × 32 px
- 图标列间距为 64 px

宽度按 `96 × 图标数量 + 90` 计算。默认 6 列对应约 666 逻辑像素外框。

### 开始菜单与搜索高度

单位为 Windows 逻辑像素。`0` 表示使用系统高度。搜索页会跟随首页最近一次实际布局读数。

### 首行图标顶部间距

`-1` 表示自动模式。自动模式使用固定左右留白 65 px 作为顶部基准，再应用“自动模式顶部上移量”，不会因为较大的菜单高度导致图标区垂直居中而产生额外空白。`0` 或正数表示直接指定图标上缘到玻璃面板上沿的逻辑像素距离。

### 自动模式顶部上移量

只在“首行图标顶部间距”为 `-1` 时生效。正数会让首行向上移动，负数会向下移动。默认值为 `10` 逻辑像素。该值不会改变用户设置的菜单高度。

### 玻璃透明度（%）

输入框中的整数就是当前已保存并生效的百分比，范围为 `0` 到 `100`。数值越低越透明，数值越高越不透明，默认值为 `50`。首页、搜索页、文件夹展开层和任务栏搜索浮窗会同步使用该设置。

## 修改和升级注意事项

修改模组源码或用新版本覆盖旧版本前，必须先读取并保留旧版本已有的参数设置。当前版本的主要参数包括 `columns`、`height`、`topGap`、`autoTopOffset` 和 `opacity`。

维护文件夹逻辑时，应先解除事件监听再还原原有属性和绑定。Windows 更新后如果模板变化，请分别核对收起和展开时的控件路径，不要按首次测量的尺寸猜测底板。排查时可临时启用 `diagnostic` 并查看 `FolderCheck`，其中 `glass=1` 表示底板已绑定玻璃画刷，仍需展开文件夹检查最终画面。排查后清除诊断项。

升级时应保留旧设置并迁移同名参数。新增设置使用默认值即可，不能因为替换源码或 DLL 而重置用户已经调整过的参数。除非用户明确要求恢复默认值，否则不要删除 Windhawk 的设置项、注册表值或旧版备份。

请避免同时启用 Windows 11 Start Menu Styler、其他开始菜单尺寸模组或其他会修改 SearchHost 的模组。它们可能互相覆盖 XAML 属性或搜索浮窗尺寸。

## 兼容性

本机验证环境为 Windows 11 24H2 26100.9168、Windhawk 1.7.3、x64。模组注入以下进程。

- `StartMenuExperienceHost.exe`
- `SearchHost.exe`
- `explorer.exe`

Windows 更新后如果搜索浮窗暂时没有同步尺寸，可能需要等待 Windhawk 下载对应版本的 `twinui.pcshell.dll` 微软符号，然后重新打开开始菜单。

## 安装方法

推荐在 Windhawk 的本地模组编辑器中打开 `tinted-glass-start.wh.cpp`，编译并安装。编译完成后启用模组，再重新打开开始菜单。

目录中提供的 DLL 是 x64 预编译版本。直接替换 DLL 时必须同时更新模组版本和库文件名，并先停用旧版，避免旧进程继续加载旧 DLL。更新前请先备份当前设置。

## 恢复方法

在 Windhawk 中停用 TintedGlass Start，再启用原来的 Windows 11 Start Menu Styler。不要同时启用两个开始菜单主题模组。Windhawk 的 ModsSource 目录中应保留旧版源文件备份，方便恢复。

## 参考来源

- [TintedGlass 主题参考](https://github.com/ramensoftware/windows-11-start-menu-styling-guide/tree/main/Themes/TintedGlass)
- [开始菜单尺寸接口](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/start-menu-size.wh.cpp)
- [Windows 11 Start Menu Styler](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/windows-11-start-menu-styler.wh.cpp)
- [TranslucentTB 效果实现](https://github.com/TranslucentTB/TranslucentTB/tree/release/ExplorerTAP)
