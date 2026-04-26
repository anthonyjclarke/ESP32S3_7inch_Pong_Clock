# Architecture

## Goal

Run the existing Pong Clock application on the Waveshare ESP32-S3-Touch-LCD-7 without changing the original source projects.

## Baseline Choices

The project uses the 7-inch Retro Clock as the hardware baseline because its PlatformIO settings, ST7262 RGB panel setup, CH422G IO expander handling, GT911 touch setup, flash layout, and PSRAM configuration are already proven on the target device.

The project uses the Pong Clock source tree as the application baseline because it already contains the desired modes, NVS schema, web UI, fonts, and LED matrix rendering model.

## Layers

| Layer | Source | Notes |
|:--|:--|:--|
| PlatformIO/partitions | Retro Clock | Known-good 7-inch board settings |
| Display class | Retro Clock | LovyanGFX `Panel_RGB` / `Bus_RGB` for ST7262 |
| Backlight/reset | Retro Clock | CH422G controls LCD reset and backlight |
| Touch | Retro Clock | GT911 over I2C, simplified to tap/hold controls |
| App modes | Pong Clock | Slide, Pong, Digits, Word Clock, Invaders |
| Web UI | Pong Clock | LittleFS SPA and REST endpoints |
| Persistence | Pong Clock | NVS namespace and config fields preserved |

## Preserved Layout

Initial layout intentionally keeps:

- `LED_WIDTH=80`
- `LED_HEIGHT=32`
- `PIXEL_SIZE=10`
- sprite size `800x320`

On the 7-inch display:

- horizontal offset is `0`
- vertical offset is `80`
- unused vertical space remains above and below the matrix

This keeps the first re-platform behavior close to the existing Pong Clock before later layout expansion work.

## Touch Mapping

The old GPIO4 button cannot be reused because GPIO4 is the GT911 INT pin on the 7-inch board. For the initial release, GT911 touch is mapped to the same semantic controls:

- tap: next mode
- hold: brightness cycle

Future releases can add touch regions or settings pages without changing the clock mode code paths.
