# Klipper SmartDeck

Read README.md and SAFETY.md first. Firmware lives in klipper/KLIPPER_ESP32_SCREEN; website and real-LVGL WASM demo live in web/ and demo/. The installer source is klipper/installer/, mirrored into web/install/ for publication.

- Preserve the Guition QIO bootloader selection and RGB44 timing. A successful app-only flash does not validate a merged factory image.
- Do not send motion, heating, printing or power-control commands to a connected printer for automated tests. Use the simulator or a mock transport.
- Keep hardware-tested claims per board and per release. Compile success is not a hardware test.
- UI and network work run on separate tasks. Do not call LVGL from the HTTP worker.
- Never retry a mutation after an unknown delivery result. Keep stale-command and active-print guards in the delivery path, not only in UI callbacks.
- Run node --test klipper/tests/*.test.mjs and the C command_guard test for related changes. Rebuild the WASM demo after ui_deck.c changes.
- Do not commit credentials, local Arduino configuration, build caches or device logs.
- Canonical repository: ozancs/klipper-smart-deck. Product site: https://oznlab.com/klipper-smartdeck/.
