# ESP32S3 7-inch Pong Clock

![Version](https://img.shields.io/badge/version-0.1.2-blue.svg)
![Platform](https://img.shields.io/badge/platform-ESP32--S3-green.svg)
![PlatformIO](https://img.shields.io/badge/PlatformIO-6.x-orange.svg)
![Board](https://img.shields.io/badge/Waveshare-ESP32--S3--Touch--LCD--7-yellow.svg)
![License](https://img.shields.io/badge/license-MIT-lightgrey.svg)

Pong Clock re-platform for the Waveshare ESP32-S3-Touch-LCD-7. Starts from the proven 7-inch Retro Clock hardware configuration and brings across the Pong Clock application structure, web UI, NVS config, and five clock modes.

The first release preserves the original Pong Clock visual layout: an 80×32 virtual LED matrix rendered as an 800×320 sprite, centered vertically on the 800×480 TFT. The 80 px top and bottom strips are used for boot status only.

---

## Hardware

| Feature      | Detail                                         |
|:-------------|:-----------------------------------------------|
| MCU          | ESP32-S3, 16 MB flash, 8 MB OPI PSRAM          |
| Display      | ST7262, 800×480, 16-bit RGB parallel           |
| Touch        | GT911 capacitive, I2C on GPIO8/GPIO9           |
| IO expander  | CH422G: LCD reset, touch reset, backlight      |
| Filesystem   | LittleFS                                       |

---

## Controls

| Gesture              | Action                                          |
|:---------------------|:------------------------------------------------|
| Short tap            | Advance to next clock mode                      |
| Touch hold ≥ 600 ms  | Cycle brightness: 60 → 120 → 180 → 255          |

---

## Clock Modes

| # | Mode        | Description                                      |
|:--|:------------|:-------------------------------------------------|
| 0 | Slide       | HH:MM:SS with sliding digit transitions          |
| 1 | Pong        | Pong game — score displays the current time      |
| 2 | Digits      | Large 7-segment style HH:MM, flashing colon      |
| 3 | Word Clock  | Time spoken as words with date row               |
| 4 | Invaders    | Space Invaders sprites animate with time display |

---

## Build

Compile:

```bash
pio run
```

Upload firmware:

```bash
pio run -t upload
```

Upload the LittleFS web UI assets:

```bash
pio run -t uploadfs
```

If you edit `data/clock.js`, `data/style.css`, or `data/index.html`, regenerate the compressed assets before uploading:

```bash
gzip -9 -k -f data/clock.js data/style.css data/index.html
```

---

## WiFi Provisioning

On first boot the device opens a captive portal AP named `ESP32-S3-PongClock`. Connect with a phone or laptop and enter your WiFi credentials. They are saved to NVS and the portal will not reopen on subsequent boots.

For developer convenience on frequent reflash, populate `include/secrets.h` (gitignored) with your credentials — the device will connect automatically without opening the portal:

```cpp
#define SECRET_WIFI_SSID  "YourNetwork"
#define SECRET_WIFI_PASS  "YourPassword"
```

---

## Web UI

Once connected, navigate to `http://<device-ip>/` or `http://S3-7inch-PongClock.local/`.

| Endpoint          | Method     | Description                         |
|:------------------|:-----------|:------------------------------------|
| `/`               | GET        | Web UI (index.html)                 |
| `/api/config`     | GET / POST | Read or update device settings      |
| `/api/info`       | GET        | Firmware version, heap, uptime      |
| `/screenshot.bmp` | GET        | Current matrix frame as 24-bit BMP  |
| `/api/wifi-reset` | POST       | Erase WiFi credentials and restart  |

---

## Project Structure

| Path                           | Purpose                                       |
|:-------------------------------|:----------------------------------------------|
| `platformio.ini`               | Board, platform, flash/PSRAM/FS settings      |
| `partitions_custom.csv`        | 5 MB app slots, ~6 MB LittleFS                |
| `src/main.cpp`                 | Boot, splash, WiFi, NTP, mode dispatch        |
| `src/display.cpp`              | Sprite, CH422G backlight, GT911 touch         |
| `src/clock.cpp`                | Clock modes and touch controls                |
| `src/web.cpp`                  | Web UI and REST API                           |
| `include/waveshare_display.h`  | ST7262 RGB panel class                        |
| `include/config.h`             | Hardware and layout constants                 |
| `include/secrets.h`            | WiFi credentials (gitignored)                 |
| `docs/ARCHITECTURE.md`         | Re-platform architecture notes                |

---

## Origin Projects

| Source                    | Role                                             |
|:--------------------------|:-------------------------------------------------|
| ESP32S3_7inch_Retro_Clock | 7-inch hardware layer, display, touch, partition |
| ESP32-S3-LCD-PongClock    | App logic, web UI, NVS config, clock modes       |
