<div align="center">

# AudioSync · 音频联动助手

**在 Windows 切换耳机，麦克风自动跟随。**

[English](README.md) · 简体中文 &nbsp; | &nbsp; [下载 AudioSync.exe](https://github.com/Nick-6677/AudioSync/releases/latest/download/AudioSync.exe) · [版本说明](https://github.com/Nick-6677/AudioSync/releases)

Windows 11 x64 &nbsp; · &nbsp; 单文件免安装 &nbsp; · &nbsp; 原生 C++ &nbsp; · &nbsp; 离线运行 &nbsp; · &nbsp; [MIT](LICENSE)

</div>

打游戏时换上无线耳机，队友听到的却还是桌上的麦克风？在 AudioSync 里配对一次，以后照常在 Windows 右下角切换声音输出，系统默认麦克风和默认通信麦克风就会一起切换。

<p align="center">
  <img src="docs/home.png" width="46%" alt="首页分别显示当前声音输出、实际使用的麦克风和两组配对">
  <img src="docs/edit.png" width="46%" alt="深色模式下的配对编辑页，可分别选择输出设备和麦克风">
</p>

## 从 v1.0.0 升级

1. 右键托盘图标，选择 **退出**。将[新版 AudioSync.exe](https://github.com/Nick-6677/AudioSync/releases/download/v1.0.1/AudioSync.exe) 放到原目录，替换旧文件并运行。原有配对会保留。
2. 如需自启，查看 **登录 Windows 时自动启动**。如果下方显示 **旧版启动项**，请把开关关闭后再开启一次。习惯手动启动的用户可以保持关闭。
3. 设置页显示 **登录后延迟 10 秒启动**，说明计划任务已配置。下次登录 Windows 后等托盘图标出现，从托盘打开设置，应能看到 **本次已自动启动**。

## 第一次使用

1. 下载 [AudioSync.exe](https://github.com/Nick-6677/AudioSync/releases/latest/download/AudioSync.exe)，放在固定文件夹中双击运行。v1.0.1 的软件界面为简体中文。程序尚未签名，可在[版本说明](https://github.com/Nick-6677/AudioSync/releases/tag/v1.0.1)核对 SHA-256。
2. 点击 **编辑配对**，为两个不同的声音输出分别选择麦克风。两组可以共用同一支麦克风。如果检测到唯一匹配的 EarPods 或 AULA-G7，程序会自动预填。其他型号请手动选择。
3. 点击 **完成编辑**，按需保留默认勾选的 **登录 Windows 时自动启动**，然后点 **确认配对并启用**。
4. 在 Windows 右下角切换一次已配对的输出，检查麦克风是否跟随。启动时程序会保留现有输入。如果希望马上对齐当前配对，右键托盘图标，选择 **立即同步一次**。

## 日常使用

| 你的操作 | 程序的反应 |
| --- | --- |
| 切到已配对的输出 | 同步默认麦克风和通信麦克风。Windows 自动切换输出时也生效。 |
| 切到其他输出 | 不调整麦克风。 |
| 单独改选麦克风 | 保留你的选择，直到下一次输出变化。 |
| 启用后关闭设置窗口 | 留在托盘运行，鼠标悬停可查看当前麦克风。 |
| 暂停联动 | 可手动恢复，下次登录 Windows 时也会恢复。 |
| 从托盘菜单退出 | 结束本次运行。 |

## 麦克风没有跟随时

- 检查游戏或语音应用的输入选项，选择 **系统默认设备**。已在通话中的应用可能需要重新开麦。
- 如果更换 USB 接口或重装驱动后设备显示离线，请在托盘菜单选择 **编辑设备配对**，重新选中设备并点击 **保存配对**。
- 目标麦克风暂时不可用时，程序会短暂重试。可在偏好设置关闭 **切换失败时提醒**。

## 隐私与兼容性

程序不录音、不联网。设备 ID 和偏好保存在当前用户的 `HKCU\Software\AudioSync`。开启自启后，Windows 任务计划程序会在当前用户登录 10 秒后以普通权限启动 AudioSync。设置页会检查任务、登录触发器和程序路径。移除软件时，请先关闭自启，再从托盘退出并删除 EXE。若需清空偏好，可另行删除上述配置键。

已在 Windows 11 x64 上使用 EarPods 和 AULA-G7 实测。程序通过 Windows Core Audio 接收设备变化通知，使用未公开的 PolicyConfig 接口设置默认设备。未来的 Windows 更新可能影响兼容性。

## 构建与测试

安装 Visual Studio 2022 的 C++ x64 构建工具和 Windows SDK，在 **x64 Native Tools Command Prompt** 中进入仓库根目录并运行以下命令。

```bat
build.cmd
build.cmd test
```

第一条命令生成 `AudioSync.exe`，运行时只需要这个文件。第二条命令使用模拟设备验证联动逻辑，不修改真实音频设置。
