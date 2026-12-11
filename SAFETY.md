# Command and stability review — dev11

## dev22 status freshness correction

A stale cached status no longer rejects a new tap before the worker can query the printer. Admission still requires an online, ready connection; dispatch always queries current Klipper readiness and a known print state. A successful preflight refreshes the cached timestamp. The two-second command lifetime, connection generation, emergency-stop cancellation, busy-command policy and no automatic retry remain unchanged. Status read failures, Klipper not-ready states and expired commands now have separate messages. Sixteen command-gate regression assertions cover successful Live Z, read failure, unknown state, expiry, reconnect, emergency stop and blocked homing during a print, in addition to the existing command-policy tests. Physical validation pending.

## dev21 Live Z correction

Live Z is allowed during printing and paused prints using relative `SET_GCODE_OFFSET Z_ADJUST` steps no larger than 0.1 mm, with `MOVE=1`. The UI requests 5 mm/s. The shared enqueue/dispatch policy rejects absolute offsets, X/Y adjustments, duplicate or malformed parameters, non-finite values and larger steps during a print. Reset, save, homing and ordinary jogging remain blocked. Connection freshness, ready-state checks, command expiry and no-retry behavior remain in place.

Settings → Klipper exposes the persistent Moving bed / Invert Z switch. With it enabled, bed up means closer (negative offset); with it disabled, nozzle up means farther (positive offset). Validation covers 53 command-policy assertions and 20 real-LVGL interactions, including both directions during a simulated print. No real printer motion was used to test this correction.

Review scope: UI actions, command translation, queued HTTP delivery, connection/config handling and the browser simulator. No real motion, heating or print was initiated for this review. Tests are evidence for the stated behavior, not a guarantee that a printer or user macro is safe.

## Fixed in this revision

| Finding | Change |
| --- | --- |
| Manual motion and maintenance could be sent during an active or paused print | A shared policy blocks jog, homing, motor disable, maintenance, restart and arbitrary macros while printing/paused or when print state is unknown. Print controls and temperature/fan/speed/flow adjustments remain available. |
| An old idle action could survive a delayed network request or reconnection | Writes expire after 2 seconds, carry a connection generation, require a fresh ready status and re-query Moonraker immediately before dispatch. Print start, deletion and host power actions are blocked while busy. |
| Emergency stop shared a potentially full command queue | E-stop has a separate atomic pending flag and invalidates older writes. It is dispatched before queued work on the next worker iteration. UI says “requested”; only a successful HTTP response produces an acknowledgement. Failed delivery reports the physical-stop fallback. |
| Origin override bypassed the printer's established coordinates | `SET_KINEMATIC_POSITION` and `FORCE_MOVE` are rejected, including idle console commands. Origin action now tells the user to home instead. |
| HTTP bodies with unknown size could grow without bound | Chunked and fixed-length bodies use a bounded sink, capped at 512 KiB. Overflow/allocation failures become request failures. |
| Unlock slider showed a second rounded fill behind the thumb | The indicator is transparent, leaving one track and one moving thumb. |

## Validation

- 32 assertions exercise active-print allow/deny policy, multiline scripts, comments, whitespace, case handling, unsafe idle overrides and normal idle jogging.
- Seven Node tests cover config parsing, fragmented serial acknowledgement, failure reporting, USB release and board identity mismatch before credential transmission.
- The actual LVGL UI is compiled into WebAssembly. Thirteen screen renders are captured; seven real-LVGL pointer assertions verify rendering, short/full unlock drags, Home All confirmation, cancellation, pagination and reset. Browser checks cover the live initial active-print lock screen, drag-to-unlock and file pagination.
- Firmware compile results and published binary hashes are recorded in the installer release metadata. A successful compile is not a physical hardware test.

## Remaining limits

- There is no atomic “check status and execute” operation across the HTTP requests. A print started by another client can race the preflight check. Klipper's own motion, thermal, homing and extrusion limits remain authoritative.
- A network emergency stop is not a hardware interlock. It can wait for an in-flight HTTP request, or fail with Wi-Fi/server/power loss. Do not rely on a touchscreen as the only stop mechanism.
- Idle custom macros and console commands can contain arbitrary printer-specific actions. The client cannot prove their safety. Even allowed command names can be overridden by a printer configuration.
- Print start/cancel/pause/resume responses can be lost after execution. Mutations are never automatically retried; inspect actual printer state before trying again.
- When printer readiness cannot be verified, normal commands, including restart commands, are blocked. Recover through your existing Klipper interface where needed.
- Direct Moonraker support for queue, Spoolman and object exclusion is incomplete. The browser demo clearly labels simulated behavior; it does not establish backend support.
- Hardware regression of dev11, actual printing, motion boundaries, extrusion and thermal behavior still require supervised tests on each printer/board. Prior Guition dev10 display/network validation does not cover these operations.

Next hardware gate: first verify display, touch, connection loss/recovery and refusal of commands with a disconnected/paused test configuration. Only then perform supervised idle motion and thermal tests with known limits, followed by a small print. This release must remain labelled a preview until those checks are recorded.

## dev12 thumbnail update

Current-file thumbnails are fetched with read-only metadata/file requests on the network task. PNG input is limited to 512 KiB and 512×512 pixels; decoding uses the standard heap, separate from LVGL. Only the UI task copies the completed RGB565 image into LVGL. Filename and connection-generation checks discard obsolete frames. Requests run behind commands and status polling, one HTTP step per worker iteration, with at most three attempts. Missing/unsupported images retain the placeholder. Physical thumbnail display validation is pending; prior command safety limits still apply.

## dev13 OTA update

Firmware checks a fixed oznlab HTTPS endpoint using ISRG X1/X2 trust roots and verified time. A board-specific manifest pins build number, application size and SHA-256; older/same builds, wrong boards, invalid hashes and oversized images are refused. Only the inactive app partition is written. Boot selection changes only after a complete download, matching SHA-256 and ESP image validation. NVS and bootloader are untouched.

An independent OTA task leaves Moonraker polling and UI running. Installation requires a fresh idle printer status throughout transfer; writes from the screen are blocked while updating, while E-stop remains available and aborts OTA through the connection generation. There remains a small race between the final idle check and reboot; a screen reboot does not stop or start the printer. The first release requires USB installation. Single-slot boards get a USB installer popup.

Arduino automatic early OTA confirmation is deferred until the application has run its UI for 30 seconds. This does not prove every peripheral or printer function works. A physical dev13 to dev14 update completed on Guition JC8048W550, retained Wi-Fi/calibration settings, and reached a valid boot state. Interruption and rollback tests remain pending; no print, motion or heating is initiated for testing.

## Download/display correction (dev15+)

Physical dev13 → dev14 OTA succeeded and retained settings, but streaming flash writes caused visible RGB DMA glitches. Downloads are now buffered and SHA-256-verified in PSRAM before any erase/write. The UI acknowledges a dark-backlight installation window before flash writes start; on failure it restarts RGB scanout and restores brightness, and on success normal startup restores the display. A failed download never touches an OTA partition.

## Compact layout (dev17)

Six primary tabs put Temperature and Calibration inside Printer and retain direct Move access. Calibration discovery follows Moonraker objects. Extrusion amounts now include 150 mm; Klipper extrusion limits and the existing transport guards remain authoritative. Settings can disable UI confirmations; this does not disable active-print, stale-status or command-delivery guards. Confirmations default to enabled.

Validation: Guition JC8048W550 compiled and app-only flashed into its existing active slot, preserving NVS and the QIO bootloader. Serial identity reports dev17, boot state valid, and sampled RGB DMA late count is zero. Twelve real-LVGL interaction assertions, nine setup tests and 32 command-policy assertions passed. Physical touch/layout approval is pending; no printer motion, heating or print commands were sent. The separate HTML design study still contains features and styling not yet ported to firmware.

## Design study port (dev18)

Graphite, Porcelain and Signal palettes and the study's compact dashboard, horizontal navigation, grouped jog controls, temperature/chart split, preset editor, settings rail and lock-screen cards now use native LVGL widgets. A one-time migration selects Graphite without clearing Wi-Fi, calibration or other preferences. Dashboard choices and edited material presets persist in NVS. Saving a preset only changes stored values; applying it remains a separate action through the existing guarded transport.

Guition firmware compilation, fifteen real-LVGL interaction assertions (including preset editing and the dashboard switch), nine setup tests and 32 command-policy assertions passed. Rendered Home, Move, Temperature, Settings and Lock pages were inspected before app-only USB installation. Fonts/icons and hardware-specific controls still differ from the browser's system-font/SVG rendering. Physical touch and panel appearance require user review; no real printer commands were used for validation.
