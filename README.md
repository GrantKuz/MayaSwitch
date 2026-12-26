# Maya Switch

**[Download MayaSwitch.exe for Windows x64](https://github.com/GrantKuz/MayaSwitch/releases/latest/download/MayaSwitch.exe)** · [All releases](https://github.com/GrantKuz/MayaSwitch/releases) · [Русский](docs/russian.md)

Maya Switch automatically changes the polling rate of your wireless **LAMZU Maya X** when you launch a game or app. It defaults to **8000 Hz** while a listed app is running and returns to **500 Hz** when the last one closes.

**Per-app rates are available in 2.1.** The [2.0 release](https://github.com/GrantKuz/MayaSwitch/releases/tag/v2.0.0) uses a fixed 8000 Hz for every listed app. To try the new controls, [build from source](#build-and-test).

<img src="docs/settings.png" alt="Maya Switch settings showing 8000 Hz for CS2 and 4000 Hz for VALORANT" width="418">

## Quick start

1. Plug in the **LAMZU Maya X 8K Dongle** and turn on the mouse. Maya Switch supports the wireless receiver with USB ID `373E:001E` and interface `MI_02`. Other models and wired mode are unsupported.
2. Save `MayaSwitch.exe` in a permanent folder and run it. LAMZU Aurora can stay closed. The portable EXE is unsigned. Each release includes a SHA-256 checksum.
3. **CS2** and **VALORANT** are already on the list. Drag one or more EXE files into the window, click **+ Добавить .exe** to browse, or choose **Из открытых** to pick an open app.
4. To start Maya Switch when you sign in, enable **Запускать при входе в Windows**. Click **Скрыть в трей** to close the settings window and leave only the tray process running.

The interface is in Russian. To remove a rule, select its row and press Delete or click **Удалить**. This leaves the application itself intact.

## Choose a polling rate

Click the dropdown to the right of **Приложения** (Applications). Choose **500, 1000, 2000, 4000 or 8000 Hz**.

| Per-app switch (Частота по приложениям) | How to set the rate |
| --- | --- |
| Off | Choose one rate for the entire list. The selected row has no effect. |
| On | Select an app, then choose its rate. Repeat for each app. New apps start at the shared rate. |

Changes are saved immediately. Turning off per-app rates restores the shared value and keeps each individual setting for later.

If several listed apps are running, the one in the foreground takes priority. When the desktop or an unlisted app has focus, Maya Switch uses the highest rate among the running listed apps. Minimizing a game keeps its rule active.

## How rules work

- Rules match executable names regardless of case or folder. If a launcher stays open after a game exits, select the game executable itself.
- The `VALORANT.exe` rule also covers `VALORANT-Win64-Shipping.exe`. Steam and Riot Client alone do not trigger the default rules.
- Maya Switch changes only the polling rate in the active mouse profile, then reads it back. The display shows the confirmed setting. It does not measure USB traffic.
- If the mouse is asleep, move it and use **Проверить** to check and apply the current rule.
- An empty list keeps the mouse at 500 Hz. To adjust the rate manually in Aurora, turn off **Автопереключение**. Pausing keeps the current rate until you resume or restart Maya Switch.

## Tray controls

Left-click the tray icon or run the EXE again to open settings. Right-click for the menu. Closing or minimizing the window, or pressing Escape, unloads the settings process. **Выход** quits Maya Switch and leaves the mouse at its last rate.

| Icon color | Status |
| --- | --- |
| Mint | Desktop mode, 500 Hz |
| Blue | An application rule is active |
| Yellow | Waiting for the mouse or unable to connect |
| Gray | Paused |

## Local data and removal

Maya Switch reads process names through Windows APIs without opening game processes or reading their memory.

| Location | Contents |
| --- | --- |
| `%LOCALAPPDATA%\MayaSwitch\rules.tsv` | Mode, shared rate and per-app rules. Created when you first edit the list or rates. |
| `%LOCALAPPDATA%\MayaSwitch\apps.txt` | Legacy 2.0 list. Used until `rules.tsv` exists. The original file is preserved. |
| `%LOCALAPPDATA%\MayaSwitch\status.txt` | Latest status, including the active app name. No history is kept. |
| `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` | When startup is enabled, the `MayaSwitch` entry runs the EXE with `--tray`. |

To uninstall, disable startup, choose **Выход** from the tray menu, then delete the EXE and the `%LOCALAPPDATA%\MayaSwitch` folder.

## Build and test

Maya Switch is written in C for Windows x64. The build was tested with Zig 0.13.0. From the repository root, run this command in PowerShell.

```powershell
.\Build.ps1
```

If Zig is outside your PATH, pass its absolute path with `-Zig`. The build writes `MayaSwitch.exe` to the repository root. Use a separate working copy if you already run the executable from that directory.

To test the app list, polling rate rules and UI rendering without a connected receiver, run the following commands.

```powershell
.\Build.ps1 -Source test.c -Target Tests
Start-Process -FilePath .\Tests.exe -Wait
Get-Content .\tests.log
```

The test produces `tests.log`, `initial.bmp`, `individual.bmp` and `list.bmp`. The screenshot above comes from the test window. Process detection uses [NtQuerySystemInformation](https://learn.microsoft.com/en-us/windows/win32/api/winternl/nf-winternl-ntquerysysteminformation) with a fallback to `CreateToolhelp32Snapshot`.

Maya Switch is an independent project with no affiliation to LAMZU.
