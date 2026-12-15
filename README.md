<div align="center">

# AudioSync

**Switch headphones in Windows. Your microphone follows.**<br>
在 Windows 切换耳机，麦克风自动跟随。

English · [简体中文](README.zh-CN.md) &nbsp; | &nbsp; [Download AudioSync.exe](https://github.com/Nick-6677/AudioSync/releases/latest/download/AudioSync.exe) · [Release notes](https://github.com/Nick-6677/AudioSync/releases)

Windows 11 x64 &nbsp; · &nbsp; Portable EXE &nbsp; · &nbsp; Native C++ &nbsp; · &nbsp; Offline &nbsp; · &nbsp; [MIT](LICENSE)

</div>

Windows can keep using your desk mic after you switch to a gaming headset. AudioSync listens for changes to the default playback device and selects the mic you paired with it, including the default communications mic. Keep using the sound picker in the taskbar.

<p align="center">
  <img src="docs/home.png" width="46%" alt="AudioSync showing the current output, active mic and two pairings">
  <img src="docs/edit.png" width="46%" alt="Pair editor in dark mode with separate output and microphone selectors">
</p>

## Upgrading from v1.0.0

1. Right-click the AudioSync tray icon and choose **退出** (Quit). Replace the old EXE in the same folder with [v1.0.1](https://github.com/Nick-6677/AudioSync/releases/download/v1.0.1/AudioSync.exe), then launch it. Your pairings stay in place.
2. If **登录 Windows 时自动启动** (Start at sign-in) shows **旧版启动项** (Legacy entry), switch it off and back on once. If you prefer to start manually, leave it off.
3. Look for **登录后延迟 10 秒启动** (Start 10 seconds after sign-in). At your next Windows sign-in, wait for the tray icon. Opening settings from the tray should show **本次已自动启动** (Started automatically).

## Get started

The **v1.0.1 desktop interface is in Simplified Chinese**. The labels below match the app.

1. Download [AudioSync.exe](https://github.com/Nick-6677/AudioSync/releases/latest/download/AudioSync.exe) and run it from a permanent folder. No installer is needed. The executable is unsigned. The [release notes](https://github.com/Nick-6677/AudioSync/releases/tag/v1.0.1) include its SHA-256 checksum.
2. Click **编辑配对** (Edit pairs). Choose two different playback devices under **声音输出** and a **麦克风** (microphone) for each. Both can use the same mic. EarPods and AULA-G7 are preselected when uniquely recognized. Other devices can be selected manually.
3. Select **完成编辑** (Done), review **登录 Windows 时自动启动** (Start at sign-in, enabled by default), then click **确认配对并启用** (Confirm and enable).
4. Switch the Windows sound output to either paired device. AudioSync leaves your current mic alone at startup. To apply the current pair right away, right-click the tray icon and choose **立即同步一次** (Sync once).

## Everyday controls

| What you do | What happens |
| --- | --- |
| Switch to a paired output | AudioSync changes the default recording and communications devices. Windows-initiated switches work too. |
| Switch to any other output | AudioSync leaves the input alone. |
| Pick a microphone manually | Your choice lasts until the next output change. |
| Close the settings window after setup | AudioSync stays in the tray. Hover over the icon to check the microphone. |
| Choose **暂停联动** (Pause) | Select **恢复联动** (Resume) or sign in again to resume. |
| Choose **退出** (Quit) | AudioSync stops for the current session. |

## If your app still uses the old mic

- Select **System default** for the input in the game or voice app. An active call may need to reopen the microphone.
- If a device appears offline after a USB port or driver change, use **编辑设备配对** (Edit device pairs) in the tray menu, select it again and click **保存配对** (Save pairs).
- AudioSync briefly retries an unavailable mic. You can turn off **切换失败时提醒** (Notify on failure) in settings.

## Privacy and compatibility

AudioSync does not record audio or connect to the internet. It stores device IDs and preferences under `HKCU\Software\AudioSync`. When enabled, Windows Task Scheduler launches AudioSync for the current user ten seconds after sign-in without elevation. Settings check the task, trigger and EXE path. To uninstall, disable startup, quit from the tray and delete the EXE. The preferences key can be removed separately.

Tested on Windows 11 x64 with EarPods and AULA-G7. The app uses Windows Core Audio notifications and the undocumented PolicyConfig interface to set defaults. Compatibility may change in future Windows updates.

## Build and test

Install the Visual Studio 2022 C++ x64 build tools and Windows SDK. In an **x64 Native Tools Command Prompt**, run the following from the repository root.

```bat
build.cmd
build.cmd test
```

The first command creates `AudioSync.exe`, the only file needed at runtime. The second runs simulated routing tests without touching your Windows audio settings.
