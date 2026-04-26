# CLAUDE.md - ESP32S3 7-inch Pong Clock

## Target Hardware

Waveshare ESP32-S3-Touch-LCD-7:

- ESP32-S3 with 16 MB flash and 8 MB OPI PSRAM
- ST7262 800×480 RGB parallel TFT
- GT911 capacitive touch on I2C GPIO8/GPIO9
- CH422G IO expander for LCD reset (VP3), touch reset (VP1), and backlight enable (VP2)

## Project Intent

7-inch re-platform of `ESP32-S3-LCD-PongClock`. The initial release preserves the original Pong Clock layout and behaviour, replacing the 3.16-inch ST7701/LEDC/button hardware layer with the proven 7-inch Retro Clock hardware layer.

The preserved visual canvas is an 80×32 LED matrix at 10 px per LED, producing an 800×320 sprite centered vertically on the 800×480 display (`LED_Y_OFFSET = 80` in `config.h`).

## Source Structure

| File | Purpose |
|:--|:--|
| `src/main.cpp` | Setup, splash, WiFi/NTP init, mode dispatch |
| `src/display.cpp` | LovyanGFX sprite, CH422G reset/backlight, GT911 touch polling |
| `src/clock.cpp` | Clock modes and touch-as-button mode/brightness controls |
| `src/web.cpp` | LittleFS web UI and API endpoints |
| `src/config_nvs.cpp` | Preferences/NVS persistence |
| `include/waveshare_display.h` | ST7262 RGB panel class (`WaveshareDisplay`) — no function declarations |
| `include/display.h` | Sprite, backlight, touch, drawing, and animation declarations |
| `include/config.h` | Hardware constants, layout constants, WiFi/NTP defaults |
| `include/fonts.h` | PROGMEM font bitmaps: 5×7, 3×5 tiny, 10×14 big, invader sprites |
| `data/` | LittleFS web UI assets and `.gz` pre-compressed variants |
| `docs/` | Architecture and re-platform planning notes |

## Hardware Notes

- `gfx.setRotation(0)` is the native 800×480 landscape orientation.
- Backlight is **digital on/off only** via CH422G VP2 — no PWM, no brightness levels.
  `setBrightness()` and `fade_down/up()` are inherited API; `setBrightness` stores the
  value for persistence but the hardware pin only tracks `> 0`. `fade_down/up` service
  the web loop during the ~550 ms pause before a mode cut — they do not visually fade.
- LCD reset: CH422G VP3. Touch reset: CH422G VP1.
- GT911 INT is GPIO4 — used during reset sequence to latch I2C address `0x5D`.
  **Do not restore GPIO4 as a tactile button.** It is part of the touch controller init.
- I2C bus (GPIO8 SDA / GPIO9 SCL) is shared by CH422G and GT911.

## Display Notes

`include/waveshare_display.h` uses `lgfx::Panel_RGB` and `lgfx::Bus_RGB`. No ST7701
sideband-SPI init sequence. `kRgbClockHz = 14000000` (14 MHz) — reduces LCD DMA
PSRAM read rate from ~21 MB/s vs ~27 MB/s at 16 MHz, preventing bus contention
with WiFi. Do not increase without verifying display stability under WiFi load.

The Pong Clock rendering path uses `LGFX_Sprite matrixSprite(&gfx)` with `plot()`,
`cls()`, and `pushMatrix()`. The 800×320 sprite is pushed to `(LED_X_OFFSET=0,
LED_Y_OFFSET=80)`. The surrounding 80 px top/bottom strips use `BACKGROUND_COLOUR_*`
(warm black: R=5 G=2 B=0), defined in `config.h`.

## Constants and Naming

All numeric hardware and layout constants in `include/config.h` use `constexpr` (not
`#define`). String literals (AP name, NTP timezone, POSIX fallback) remain as `#define`
for F-macro and string-concatenation compatibility.

## WiFi Credentials

`include/secrets.h` (gitignored) holds `SECRET_WIFI_SSID` and `SECRET_WIFI_PASS`.
When `SECRET_WIFI_SSID` is non-empty and no WiFiManager credentials are saved, `main.cpp`
calls `WiFi.begin()` before `autoConnect()` to skip the portal on reflash. Leave both
blank to use the captive portal on first boot (standard end-user provisioning path).

## Web UI Notes

- `/` → `index.html`, `/clock.js`, `/style.css`, `/pong-logo.png`
- `/api/config` GET/POST, `/api/info`, `/screenshot.bmp`
- `/api/wifi-reset` POST — erases WiFiManager credentials and restarts

`.gz` pre-compressed variants of `.html`, `.js`, `.css` in `data/` must be regenerated
after editing those files:

```bash
gzip -9 -k -f data/clock.js data/style.css data/index.html
```

`serveFile()` prefers `<path>.gz` automatically. Do **not** manually add
`Content-Encoding: gzip` — `WebServer::_streamFileCore()` adds it based on the
`.gz` filename suffix. Adding it twice produces a duplicate header that browsers
treat as double-gzip, silently aborting the response.

## Build Notes

- Platform: pioarduino (required for ESP32-S3 + OPI PSRAM support)
- Partition table: 5 MB app slots, ~6 MB LittleFS — inherited from Retro Clock project
- `upload_flags = --no-stub` in `platformio.ini` is required for LittleFS uploads
  (`pio run -t uploadfs`). Without it the USB CDC connection drops mid-transfer on
  this board.
- OTA env uses `--auth=change-me` — **update before any OTA flash**.
- Filesystem: `board_build.filesystem = littlefs`. The partition sub-type is `spiffs`
  in the CSV — this is expected; LittleFS mounts the same partition.

## NVS Config

Namespace `pclock`. Keys: `mode`, `bright`, `ampm`, `onR/G/B`, `offR/G/B`, `tz`,
`ntp`, `dateInt`, `fwver`. A `fwver` mismatch on boot (new firmware flashed) resets
`clock_mode` to `DEFAULT_CLOCK_MODE` and re-persists the tag.
