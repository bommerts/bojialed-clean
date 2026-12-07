# BojiaLed Clean (v1.0.0)

Clean, zero-ad, offline Bluetooth Low Energy (BLE) controllers for **BojiaLed / MohuanLED (`BJ_LED*`)** LED light strips, built for both **Windows PC** and **Android**.

## Downloads (Release v1.0.0)

Grab the ready-to-run binaries from the [Releases](../../releases/latest) page:

- **Windows Installer:** `BojiaLedPC-1.0.0-Setup.exe` (installs to `%LOCALAPPDATA%\Programs\BojiaLedPC`, adds Start Menu & Desktop shortcuts, registers in Windows Settings -> Apps)
- **Windows Portable:** `BojiaLedPC-1.0.0-Portable.exe` (single self-contained executable, no install required)
- **Android APK:** `BojiaLedClean-1.0.0.apk` (~35 KB, Bluetooth permissions only, no `INTERNET` permission)

## Features

Both the Windows PC app and Android app support:

- **Zero ads, zero telemetry, zero internet access**
- **Light / Dark / System theme** (follows Windows/Android system theme or lets you pick Light/Dark manually)
- **BLE scanning & auto-connect** (filters `BJ_LED*` / service `0xEEA0`, optional "Show all BLE devices", auto-connect on launch, and Forget Saved)
- **Power & RGBW Color control** (Turn On/Off, 9 quick color presets, R/G/B/White/Brightness sliders, live color preview, plus native Color Picker on PC)
- **22 built-in effects + Speed + Stop Effect** (all jump, fade, crossfade, and strobe modes, plus one-click Stop Effect to return to solid color)
- **4 hardware timer slots** (stored directly on the LED strip with Mon-Sun repeat and local clock sync)
- **System tray support** on Windows (minimize to tray with right-click On/Off menu)

## Architecture

### Windows PC App (`pc/`)
- **100% pure C (C17)**, compiled cleanly with MSVC `/TC /std:c17 /W4 /WX`
- **Zero external dependencies**: uses native Win32 UI + Windows 10/11 WinRT Bluetooth LE C ABI (`COBJMACROS`)
- **Bounded config storage**: saved to `%APPDATA%\BojiaLedPC\config.ini` (strictly capped under 16 KB)
- Includes a pure C native Windows installer (`pc/installer.c`) with clean uninstallation (`--uninstall`)

### Android App (`android/`)
- Clean native Android app (Java, Android 8.0+ / API 26+, target API 35)
- Requests **Bluetooth permissions only** (no `INTERNET` permission at all)
- Built directly with the Android SDK (`aapt2`, `javac`, `d8`, `zipalign`, `apksigner`) with zero external dependencies

## BLE Protocol Summary (`BJ_LED*`)

- **Service UUID:** `0000eea0-0000-1000-8000-00805f9b34fb`
- **Write Characteristic UUID:** `0000ee01-0000-1000-8000-00805f9b34fb` (Write Without Response)
- **Frame format:** `69 96 <payload_len> <payload...>` (no checksum)
  - Power On: `69 96 06 01 01 <R> <G> <B> <W>`
  - Power Off: `69 96 02 01 00`
  - Set RGBW / Stop Effect: `69 96 05 02 <R> <G> <B> <W>`
  - Built-in Effect: `69 96 03 03 <mode_id 00..15> <speed 01=fast..0A=slow>`
  - Sync Local Clock: `69 96 06 07 <local_unix_be32> <weekday 1=Mon..7=Sun>`
  - Hardware Timer: `69 96 06 05 <slot 0..3> <(enabled<<7)|days_mask> <hour> <minute> <1=On|0=Off>`

## Building from Source

### Windows PC (requires Visual Studio C/C++ Build Tools + Windows 10/11 SDK)
```powershell
powershell -ExecutionPolicy Bypass -File pc\build.ps1
```
Outputs `pc\build\BojiaLedPC-1.0.0-Portable.exe` and `pc\build\BojiaLedPC-1.0.0-Setup.exe` after running the pure C protocol unit tests.

### Android (requires JDK 11+ and Android SDK Platform 35 + Build Tools)
```powershell
powershell -ExecutionPolicy Bypass -File android\build.ps1
```
Outputs `android\build\BojiaLedClean-1.0.0.apk` after running the Java protocol unit tests and verifying the APK signature.

## Troubleshooting Bluetooth on Windows

- BLE LED strips only accept **one active connection at a time**. Close the original phone app (or toggle phone Bluetooth off briefly) if your PC cannot see the strip.
- Windows only uses **one active Bluetooth radio at a time**. If you add a USB Bluetooth dongle to a desktop PC with onboard Bluetooth, disable the onboard adapter in Device Manager so Windows activates the USB dongle.

## License

MIT License. See [LICENSE](LICENSE).
