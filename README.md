<p align="center"><img src="assets/logo.svg" width="100" alt="Klipper SmartDeck"></p>

# Klipper SmartDeck

**Turn your ESP32 touchscreen into a modern Klipper control panel.**

Keep your printer within reach: temperatures, print progress, fans, files and favourite macros on a dedicated touchscreen. Connect directly over Wi-Fi to Moonraker. No hub or ESP-NOW pairing required.

**[Website](https://oznlab.com/klipper-smartdeck/) · [Interactive demo](https://oznlab.com/klipper-smartdeck/#demo) · [USB installer](https://oznlab.com/klipper-smartdeck/install/)**

![Klipper SmartDeck lock screen and dashboard](web/assets/product.png)

The demo runs the **same LVGL interface source as the firmware**, compiled to WebAssembly. It starts locked with a simulated active print. Slide to unlock, tap the tabs and try the controls. No printer transport is linked into the demo; it cannot operate a printer.

## What it does

- Discovers actual Klipper components and macro names through Moonraker. Optional explicit chamber, auxiliary fan and light mappings.
- Compact dashboard with nozzle, bed, chamber, EBB and power temperatures when those components are available.
- Favourite macros, five-file pages and ellipsis for long labels.
- Homing, maintenance, presets and macros use confirmation dialogs.
- Touch calibration on first boot, themes, brightness and a print-aware lock screen.
- Background network I/O keeps HTTP waits off the UI task.
- Downloads the current G-code PNG thumbnail from Moonraker and fits it to the dashboard preview. PNGs up to 512×512 and 512 KiB are supported.
- USB setup separates **flash firmware** from **save connection settings**. Config files are parsed locally; they do not supply your Wi-Fi password or Moonraker address automatically.

This is **development firmware**, not a production-certified printer controller. Read [SAFETY.md](SAFETY.md) for protections, verified tests and remaining limits. Real motion and printing have not been validated. Some inherited screens (queue, Spoolman, object exclusion) remain interface previews without complete direct-Moonraker transport support.

## Install

1. Open the [USB installer](https://oznlab.com/klipper-smartdeck/install/) in desktop Chrome or Edge. Select the exact model and USB port. A clean installation erases saved settings.
2. Close the flashing dialog to release the port. Enter your **2.4 GHz Wi-Fi** and local Moonraker address, then use **Choose port & save settings**.
3. Tap and release the calibration targets on the display. The fourth target verifies the calibration. Check the connection status before using controls.

No printer name is hardcoded. Component discovery follows the server; ambiguous roles can be mapped in the installer. Keep Moonraker on a trusted local network. Firmware uses HTTP and supports a Moonraker API key; it does not provide TLS transport.

## Firmware updates

dev13 and newer add update checks over HTTPS after Wi-Fi connects and every six hours. A badge beside the printer status opens the update popup. Settings → Wi-Fi → Updates checks manually. Updates are installed only after tapping Update, with a fresh idle Moonraker status; an active/paused print, connection loss or emergency stop prevents or aborts installation. Wi-Fi and calibration settings are preserved.

Guition and the other 16 MB dual-slot profiles support OTA. Existing Waveshare profiles use USB updates; their popup shows the installer URL. Devices running dev12 or earlier need one USB update to the current release first. Downloads are buffered and verified in PSRAM. The screen intentionally goes dark only while installing to flash, then restarts; this avoids showing corrupted RGB frames. The new firmware is marked valid after its display/UI runs for 30 seconds. A physical dev13 to dev14 OTA update and retained settings were verified on Guition JC8048W550. The revised download display and recovery after an interrupted installation still need physical validation.

## Hardware

| Board | Status |
| --- | --- |
| Guition JC8048W550, 5″, 16 MB | Display, touch, brightness, Wi-Fi scanning/reconnection and Moonraker tested on dev10. dev11 safety changes are compile/test validated; physical regression pending. |
| ESP32-8048S070C, 7″, 16 MB | Previously working with hub firmware. This Moonraker version and colour accuracy need hardware validation. |
| ESP32-8048S043C / ESP32-8048S050C | Experimental profiles; hardware untested. |
| Waveshare ESP32-S3-Touch-LCD-4.3 / 7 | Experimental original CH422G revision, 8 MB; hardware untested. |
| MaTouch 7″ 800×480 / 1024×600 | Experimental profiles; hardware untested. |

Use the printed board model and verify flash/PSRAM capacity. A matching resolution alone is not sufficient. Build support does not mean hardware-tested support.

## Screens

These are actual LVGL demo renders, not photographs of physical displays.

| Home | Move |
| --- | --- |
| ![Home](web/assets/screens/home.png) | ![Move](web/assets/screens/move.png) |
| Temperature | Macros |
| ![Temperature](web/assets/screens/temperature.png) | ![Macros](web/assets/screens/macros.png) |
| Files | Console |
| ![Files](web/assets/screens/files.png) | ![Console](web/assets/screens/console.png) |
| Settings | Lock screen |
| ![Settings](web/assets/screens/settings.png) | ![Lock screen](web/assets/screens/lock.png) |
| Wi-Fi | Diagnostics |
| ![Wi-Fi](web/assets/screens/wifi.png) | ![Diagnostics](web/assets/screens/diagnostics.png) |
| System health | Exclude objects (UI preview) |
| ![Health](web/assets/screens/health.png) | ![Exclude objects](web/assets/screens/exclude.png) |
| Print queue (UI preview) | |
| ![Queue](web/assets/screens/queue.png) | |

## Development

Firmware: Arduino ESP32 **3.3.2**, LVGL **9.5.0**, ArduinoJson **7.4.2**, TAMC_GT911 **1.0.2**. Use an isolated Arduino configuration.

```sh
python tools/build_klipper.py JC8048W550 --output output/JC8048W550
node --test klipper/tests/*.test.mjs
cc klipper/tests/command_guard.c -Iklipper/KLIPPER_ESP32_SCREEN -o guard && ./guard
```

For the real-UI demo, install **Emscripten 4.0.20** and supply an LVGL 9.5.0 checkout:

```sh
python tools/build_demo.py --lvgl /path/to/lvgl --emcc emcc
python -m http.server 8768 --directory web
node tools/test_demo.cjs
node tools/capture_demo.cjs
```

`capture_demo.cjs` produces PPM images from the WASM renderer without a browser or printer. The published PNGs are converted from those pixels. `web/` contains the product page and demo; `klipper/installer/` is copied to `web/install/` for publication along with the selected firmware manifests and merged binaries.

## Project and licence

Klipper SmartDeck is the independent Klipper touchscreen project extracted from the Klipper work in [ozancs/smartdeck](https://github.com/ozancs/smartdeck), source snapshot `2a51370`. Desktop macro-deck development stays in that repository.

GPL-3.0; see [LICENSE](LICENSE). Bundled display-driver sources retain their notices. LVGL is MIT licensed and compiled into the demo; see [third-party notices](THIRD_PARTY.md). Klipper and Moonraker are separate projects; this is an independent client.
