# Maya Switch

**[Download MayaSwitch.exe for Windows x64](https://github.com/GrantKuz/MayaSwitch/releases/latest/download/MayaSwitch.exe)** · [Release history](https://github.com/GrantKuz/MayaSwitch/releases) · [Русский](../README.md)

Maya Switch changes the polling rate of the wireless **LAMZU Maya X** when selected applications run. The default is **8000 Hz**. The mouse returns to **500 Hz** when the last listed application closes.

## Requirements

- Windows x64 and a LAMZU Maya X 8K Dongle, USB `373E:001E`, interface `MI_02`.
- This build targets the wireless receiver only. The interface is in Russian.
- The portable executable is unsigned. The release includes a SHA-256 checksum.

## Getting started

1. Save the EXE in a permanent location and run it. LAMZU Aurora can stay closed.
2. CS2 and VALORANT are included by default. Choose **+ Добавить .exe** to browse, **Из открытых** to pick an open application, or drop one or more EXE files onto the window. Select a row and press Delete to remove a rule.
3. Enable **Запускать при входе в Windows** for optional startup at sign-in. Close the window to unload the settings process. The tray process keeps running.
4. Left-click the tray icon to reopen settings or right-click for the menu. **Автопереключение** toggles automatic switching. **Выход** quits the app and leaves the last rate in place.

## Setting the rate

Use the dropdown beside **Приложения** to choose 500, 1000, 2000, 4000 or 8000 Hz. By default the rate applies to every application in the list. Enable **Частота по приложениям** to select a row and set its rate independently. The app remembers both the shared rate and each individual setting. New entries start at the shared rate.

When several listed apps are running, the one in the foreground takes priority. If none of them has focus, Maya Switch uses the highest rate among the running apps. Minimizing a game keeps its rule active.

Rules match executable names without regard to case or location. Select the game executable if its launcher stays open after you exit. The VALORANT rule includes both `VALORANT.exe` and `VALORANT-Win64-Shipping.exe`.

Maya Switch reads back the configured polling rate of the active profile. It does not measure USB traffic. If the mouse is asleep, move it and use **Проверить** to check and apply the current rule.

Settings and the last status are stored in `%LOCALAPPDATA%\MayaSwitch`. To uninstall, disable startup, quit from the tray, and delete the EXE and settings directory.

## Build

Run `.\Build.ps1` from the repository root with Zig 0.13.0 in PATH, or provide the absolute compiler path via `-Zig`. To test without a receiver, run `.\Build.ps1 -Source test.c -Target Tests`, then run `Tests.exe` and check `tests.log`.

Maya Switch is an independent project with no affiliation to LAMZU.
