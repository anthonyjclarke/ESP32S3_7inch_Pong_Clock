# Changelog

## [0.1.2] unreleased

### Fixed
- Boot status line ("WiFi OK") now cleared before entering the clock loop.

---

## [0.1.1] 2026-04-27

### Added
- `include/secrets.h` (gitignored) — WiFi credential template per global scaffold
  convention. Pre-seeds WiFiManager with `SECRET_WIFI_SSID` / `SECRET_WIFI_PASS`
  on first boot when non-empty; falls back to captive portal otherwise.

### Changed
- All numeric constants in `include/config.h` converted from `#define` to
  `constexpr` for type safety. String literals (AP name, timezone, POSIX
  fallback) remain `#define` for F-macro compatibility.
- `kRgbClockHz` reduced from 16 MHz to 14 MHz — prevents PSRAM bus contention
  between LCD DMA and WiFi active transfers.
- `web.cpp`: `DynamicJsonDocument(512)` replaced with `StaticJsonDocument<512>`.
- `initBacklight()` / `setBacklightBrightness()` declarations moved from
  `waveshare_display.h` to `display.h`; `fade_down/up` documented as
  digital-backlight web-service delay loops (no visual fade on this hardware).
- `BACKGROUND_COLOUR_R/G/B` constants added to `config.h`; magic
  `gfx.color565(5,2,0)` calls replaced throughout.
- `showFooterLine()` helper removed; `showStatus()` is now a direct function.

### Removed
- Boot IP address display on LED matrix canvas (`showBootIpOnMatrix()`).
- "Syncing NTP..." boot status footer text.
- Dead `FIRMWARE_VERSION` alias from `config.h`.

### Fixed
- `clock.cpp`: `restart = 1` corrected to `restart = true` (bool/int mismatch).
- `clock.h`: `checkButton()` return-value comment corrected — returns 0 or +1
  only; never -1.
- `.gitignore` updated to include `*.map` and `node_modules/`.
- `platformio.ini`: `upload_flags = --no-stub` added to main env to prevent
  LittleFS upload stalls via USB CDC.

---

## [0.1.0] 2026-04-26

### Added
- New `ESP32S3_7inch_Pong_Clock` PlatformIO project scaffold.
- Started from the working 7-inch Retro Clock PlatformIO, partition, ST7262
  display, CH422G, and GT911 touch setup.
- Brought across Pong Clock app structure: `src/`, `include/`, `data/`,
  README/changelog/assistant notes, LittleFS web UI, and NVS config.
- Preserved the initial Pong Clock visual layout as an 80×32 LED matrix
  rendered at 800×320 and centered vertically on the 800×480 display.
- Added `docs/ARCHITECTURE.md` and `docs/REPLATFORM_PLAN.md`.

### Changed
- Replaced the old ST7701 3.16-inch display class with the 7-inch `Panel_RGB`
  ST7262 setup.
- Replaced GPIO4 tactile button behavior with GT911 touch tap/hold behavior.
- Replaced LEDC PWM backlight with CH422G digital backlight enable.

---

## Heritage — ported from CYD_PongClock source project

The entries below document the development history of the CYD_PongClock source
project (ESP32-2432S028R / ILI9341 / TFT_eSPI). All fixes and features described
here were incorporated into this project at v0.1.0.

---

## [2.0.5] 2026-04-21

### Fixed
- Display jitter (vertical roll) when WiFi is active: `cls()` was calling
  `fillRoundRect(colourOff)` 2560 times per frame — 2560 individual PSRAM writes
  saturated the bus alongside LCD DMA reads and WiFi buffer traffic, causing DMA
  underruns. Fix: `cls()` is now a single `fillSprite(colourOff)` bulk-fill.
- RGB pixel clock reduced from 18 MHz to 14 MHz (`kRgbClockHz` in `config.h`),
  reducing LCD DMA PSRAM read rate from ~27 MB/s to ~21 MB/s.
- LittleFS `uploadfs` stalling at 0%: added `upload_flags = --no-stub` to
  `platformio.ini`. The stub flasher's higher-speed protocol caused the USB CDC
  connection to drop mid-transfer on this board.
- Sprite allocation failure after crash/watchdog reset: try DMA allocation first;
  fall back to `setPsram(true)` if internal heap is fragmented.

## [2.0.4] 2026-04-21

### Fixed
- All 5 clock mode loops now use `keepRunningMode(n)` so a web API mode change
  takes effect immediately.
- Pong, Digits, Word Clock, and Invaders `ledColourChanged` handlers now call
  `cls()` before repaint.
- Invaders `invader_scroll()`: added `clock_mode != 4` guard so an API mode
  change exits the scroll immediately.
- WiFi portal timeout set to `0` on first boot (no saved credentials) so the
  portal stays open until the user connects.

### Changed
- Web UI: mode selection is pills-only; duplicate radio buttons removed from
  Config tab.

## [2.0.3] 2026-04-11

### Fixed
- LED colour change full redraw: all clock modes immediately redraw in new
  colours on `ledColourChanged` without waiting for the next natural refresh.

## [2.0.2] 2026-04-11

### Added
- Boot IP address display on LED matrix canvas (`showBootIpOnMatrix()`).

## [2.0.1] 2026-04-11

### Fixed
- Web server unresponsive during `fade_down/up`: added `webLoop()` call per
  fade step.
- `request handler not found` log on every page load: added explicit route for
  `/pong-logo.png`.
- TFT animation freezes during web UI load: added `.gz` pre-compressed asset
  support to `serveFile()`.
- Duplicate `Content-Encoding: gzip` header causing blank web UI: removed
  manual `sendHeader` call; rely on `_streamFileCore` auto-header.
- VFS `[E]` on missing `.png.gz` probe: skip `.gz` probe for binary file types.

## [2.0.0] 2026-04-10

### Added
- Full PongClock port from CYD_PongClock (ESP32-2432S028R / ILI9341 / TFT_eSPI).
- Five clock modes: Slide, Pong, Digits, Word Clock, Invaders.
- 80×32 virtual LED grid at 10 px/LED — 800×320 PSRAM sprite (RGB332, 256 KB).
- WiFiManager captive-portal provisioning.
- ezTime NTP sync with Olson timezone and POSIX DST fallback.
- Web UI: LittleFS-served SPA with live canvas preview and config form.
- `/api/config` GET/POST, `/api/info`, `/screenshot.bmp` REST endpoints.
- NVS persistence: mode, brightness, AM/PM, LED colours, timezone, NTP server,
  date interval.
- Splash screen with CRT-collapse animation.

## [1.0.0] 2026-04-10

### Added
- Initial LovyanGFX bring-up for Waveshare ESP32-S3-LCD-3.16.
- ST7701 RGB parallel panel driver via `WaveshareDisplay`.
- LEDC PWM backlight, three-scene demo, `debug.h` leveled macro system.
- Project scaffolding: `LICENSE`, `CHANGELOG.md`, `CLAUDE.md`, `.gitignore`.
