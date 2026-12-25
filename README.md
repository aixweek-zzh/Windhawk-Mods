<h1 align="center">Windhawk Mods</h1>

<p align="center">
  用 Windhawk 自定义 Windows 11 的界面与布局
</p>

<p align="center">
  <a href="#模组一览">浏览模组</a> ·
  <a href="#快速安装">快速安装</a> ·
  <a href="#修改准则">修改准则</a> ·
  <a href="https://windhawk.net/">Windhawk 官网 ↗</a>
</p>

## 模组一览

| 模组 | 用途 | 版本 | 获取 |
| :--- | :--- | :---: | :--- |
| **[TintedGlass Start](./TintedGlass%20Start/README.md)** | 为开始菜单、搜索页和固定应用文件夹添加玻璃效果，支持调整布局与透明度。 | `v1.6.1` | [源码](./TintedGlass%20Start/tinted-glass-start.wh.cpp) · [目录](./TintedGlass%20Start/) |

<p align="center">
  <a href="./TintedGlass%20Start/示例图.png">
    <img src="./TintedGlass%20Start/示例图.png" alt="TintedGlass Start 开始菜单的半透明玻璃背景与七列固定应用布局" width="480">
  </a>
  <br>
  <sub>TintedGlass Start · 点击查看原图</sub>
</p>

**TintedGlass Start 快速导航**　[调整布局与透明度](./TintedGlass%20Start/README.md#设置说明) · [查看兼容性](./TintedGlass%20Start/README.md#兼容性) · [恢复原有样式](./TintedGlass%20Start/README.md#恢复方法)

## 快速安装

推荐使用 Windhawk 自带的编辑器从源码安装。

1. **准备环境**　安装并打开 [Windhawk](https://windhawk.net/)，先停用会修改同一界面元素的其他模组。
2. **复制源码**　点击上表中的 **源码**，在 GitHub 文件页复制完整的 `.wh.cpp` 文件内容。
3. **编译安装**　在 Windhawk 中新建本地模组，用复制的源码替换编辑器中的模板，点击 **编译并安装**。
4. **启用模组**　按需调整设置并保存，重新打开目标界面查看效果。

<details>
<summary><strong>手动安装预编译 DLL</strong> · 适用于已有本地模组的用户</summary>

从模组目录选择与源码版本、模组 ID 和系统架构匹配的 DLL。先备份现有设置和旧版文件，再停用模组。放入新 DLL 后，同步更新 Windhawk 中的版本号和库文件名，重新启用并确认目标进程加载了新版。

</details>

## 修改准则

> [!IMPORTANT]
> **升级或覆盖旧版模组前，必须先读取并备份用户已有的参数设置。**
> 沿用原有键名并保留对应值，仅为新增设置提供默认值。升级后逐项核对，避免重置用户配置。

<details>
<summary><strong>开发、测试与提交检查清单</strong></summary>

- [ ] 修改前备份旧版源码、README 和 DLL，记录将要调整的注册表值，确保可以回退。
- [ ] 排除模组冲突，确认目标进程加载了正确版本，分别验证默认设置、用户配置和恢复流程。
- [ ] 测试完成后清理临时诊断项，保留正式设置和旧版备份。
- [ ] 同步更新模组说明与首页版本，确保预编译 DLL 和源码版本一致。
- [ ] 使用中文提交标题和正文，写明改动的模组及其行为变化。

</details>
