# Maya Switch

**[Download for Windows x64 (EN)](https://github.com/GrantKuz/MayaSwitch/releases/download/v2.2.0-en/MayaSwitch.exe)** · [All releases](https://github.com/GrantKuz/MayaSwitch/releases) · [Русский](docs/russian.md)

Maya Switch automatically changes the polling rate of your wireless **LAMZU Maya X** when you launch a game or app. It defaults to **8000 Hz** while a listed app is running and returns to **500 Hz** when the last one closes.

## Choose your language

| Windows x64 | Download | Release notes |
| --- | --- | --- |
| English | [MayaSwitch.exe (EN)](https://github.com/GrantKuz/MayaSwitch/releases/download/v2.2.0-en/MayaSwitch.exe) | [2.2.0 EN](https://github.com/GrantKuz/MayaSwitch/releases/tag/v2.2.0-en) |
| Russian | [MayaSwitch.exe (RU)](https://github.com/GrantKuz/MayaSwitch/releases/download/v2.2.0-ru/MayaSwitch.exe) | [2.2.0 RU](https://github.com/GrantKuz/MayaSwitch/releases/tag/v2.2.0-ru) |

Both editions have the same features and share your rules. Download just one. To upgrade or change languages, right-click the tray icon, choose **Exit** (**Выход** in Russian), replace `MayaSwitch.exe` in the same folder and start it again. Keeping the same path preserves your startup setting. Windows supplies the system file picker and standard dialog buttons.

<img src="docs/settings-en.png" alt="Maya Switch settings showing 8000 Hz for CS2 and 4000 Hz for VALORANT" width="418">

## Quick start

1. Plug in the **LAMZU Maya X 8K Dongle** and turn on the mouse. Maya Switch supports the wireless receiver with USB ID `373E:001E` and interface `MI_02`. Other models and wired mode are unsupported.
2. Save `MayaSwitch.exe` in a permanent folder and run it. LAMZU Aurora can stay closed. The portable EXE is unsigned. Each release includes a SHA-256 checksum.
3. **CS2** and **VALORANT** are already on the list. Drag one or more EXE files into the window, click **+ Add .exe** to browse, or choose **Open apps** to pick an open app.
4. To start Maya Switch when you sign in, enable **Start at Windows sign-in**. Click **Hide to tray** to close the settings window and leave only the tray process running.

To remove a rule, select its row and press Delete or click **Remove**. This leaves the application itself intact.

## Choose a polling rate

Click the dropdown to the right of **Apps**. Choose **500, 1000, 2000, 4000 or 8000 Hz**.

| Per-app rates | How to set the rate |
| --- | --- |
| Off | Choose one rate for the entire list. The selected row has no effect. |
| On | Select an app, then choose its rate. Repeat for each app. New apps start at the shared rate. |

Changes are saved immediately. Turning off per-app rates restores the shared value and keeps each individual setting for later.

If several listed apps are running, the one in the foreground takes priority. When the desktop or an unlisted app has focus, Maya Switch uses the highest rate among the running listed apps. Minimizing a game keeps its rule active.

## How rules work

- Rules match executable names regardless of case or folder. If a launcher stays open after a game exits, select the game executable itself.
- The `VALORANT.exe` rule also covers `VALORANT-Win64-Shipping.exe`. Steam and Riot Client alone do not trigger the default rules.
- Maya Switch changes only the polling rate in the active mouse profile, then reads it back. The display shows the confirmed setting. It does not measure USB traffic.
- If the mouse is asleep, move it to resume automatic checks.
- An empty list keeps the mouse at 500 Hz. To adjust the rate manually in Aurora, turn off **Automatic switching**. Pausing keeps the current rate until you resume or restart Maya Switch.

## Live polling rate test

Click **Check** or choose **Polling rate test** from the tray. Keep the test in the foreground and move the mouse quickly in wide circles. The live reading counts Maya X movement reports received through Windows Raw Input over roughly half a second. Slow movement, pauses and Windows scheduling can lower the reading. At rest it drops to zero. This measures delivered movement reports, not the USB bus clock.

Compare the reading with the configured rate. **Reset** clears the peak and graph. **Back** or Escape stops the test. The test does not write a rate to the mouse. Normal switching rules still apply.

## Tray controls

Left-click the tray icon or run the EXE again to open settings. Right-click for the menu. Closing or minimizing the window, or pressing Escape, unloads the settings process. **Exit** quits Maya Switch and leaves the mouse at its last rate.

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

To uninstall, disable startup, choose **Exit** from the tray menu, then delete the EXE and the `%LOCALAPPDATA%\MayaSwitch` folder.

## Build and test

Maya Switch is written in C for Windows x64. The build was tested with Zig 0.13.0. From the repository root, run this command in PowerShell.

```powershell
.\Build.ps1 -Language EN
```

If Zig is outside your PATH, pass its absolute path with `-Zig`. English is the default. Use `-Language RU` for Russian. The output files are `bin\EN\MayaSwitch.exe` and `bin\RU\MayaSwitch.exe`.

To test the app list, polling rate rules and UI rendering without a connected receiver, run the following commands.

```powershell
.\Build.ps1 -Language EN -Source test.c -Target Tests
Start-Process -FilePath .\bin\EN\Tests.exe -Wait
Get-Content .\tests.log
```

For the Russian tests, use `RU` in both the build command and the executable path. The test produces `tests.log`, `initial.bmp`, `individual.bmp` and `list.bmp`. The screenshot above comes from the test window. Process detection uses [NtQuerySystemInformation](https://learn.microsoft.com/en-us/windows/win32/api/winternl/nf-winternl-ntquerysysteminformation) with a fallback to `CreateToolhelp32Snapshot`.

Maya Switch is an independent project with no affiliation to LAMZU.
