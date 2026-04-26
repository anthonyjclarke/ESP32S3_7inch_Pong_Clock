#pragma once

#include <Arduino.h>

// ── Firmware ──────────────────────────────────────────────────────────────────
#define FW_VERSION  "0.1.1"

// ── Hardware pins (Waveshare ESP32-S3-Touch-LCD-7) ────────────────────────────
namespace cfg {

constexpr int kScreenWidth  = 800;
constexpr int kScreenHeight = 480;

constexpr int kPinD0  = 14;
constexpr int kPinD1  = 38;
constexpr int kPinD2  = 18;
constexpr int kPinD3  = 17;
constexpr int kPinD4  = 10;
constexpr int kPinD5  = 39;
constexpr int kPinD6  = 0;
constexpr int kPinD7  = 45;
constexpr int kPinD8  = 48;
constexpr int kPinD9  = 47;
constexpr int kPinD10 = 21;
constexpr int kPinD11 = 1;
constexpr int kPinD12 = 2;
constexpr int kPinD13 = 42;
constexpr int kPinD14 = 41;
constexpr int kPinD15 = 40;

constexpr int kPinDe    = 5;
constexpr int kPinVsync = 3;
constexpr int kPinHsync = 46;
constexpr int kPinPclk  = 7;

// NOTE: CHANGELOG 2.0.5 documented reducing this from 18 MHz to 14 MHz to
// prevent PSRAM bus contention with WiFi. If display jitter reappears under
// WiFi load, reduce to 14000000.
constexpr uint32_t kRgbClockHz = 14000000;

}  // namespace cfg

// ── Touch input ───────────────────────────────────────────────────────────────
#define I2C_SDA_PIN             8
#define I2C_SCL_PIN             9
#define TOUCH_I2C_ADDR          0x5D
#define GT911_INT_PIN           4
#define ENABLE_TOUCH            1

constexpr uint16_t BUTTON_LONG_PRESS_MS  = 600;   // touch hold >= 600 ms cycles brightness
constexpr uint16_t BUTTON_DEBOUNCE_MS   = 300;   // minimum ms between registered presses
constexpr uint8_t  BRIGHTNESS_STEPS     = 4;      // 4-step cycle: 60/120/180/255

// CH422G IO expander virtual pin assignments
constexpr uint8_t CH422G_TP_RST  = 1;
constexpr uint8_t CH422G_LCD_BL  = 2;
constexpr uint8_t CH422G_LCD_RST = 3;

// ── LED matrix ────────────────────────────────────────────────────────────────
// Preserve the original Pong Clock 80x32 grid at 10 px/LED.
// On the 800x480 TFT this is an 800x320 sprite centered vertically.
constexpr uint8_t  LED_WIDTH    = 80;
constexpr uint8_t  LED_HEIGHT   = 32;
constexpr uint8_t  PIXEL_SIZE   = 10;
constexpr uint8_t  PIXEL_INNER  = 8;     // filled inner rect (1 px gap each side in 10 px cell)
constexpr uint8_t  PIXEL_MARGIN = 1;
constexpr int16_t  LED_X_OFFSET = 0;
constexpr int16_t  LED_Y_OFFSET = 80;

// ── Background fill colour (warm black) ──────────────────────────────────────
// Used for the border area around the 800x320 LED canvas and for footer text BG.
constexpr uint8_t BACKGROUND_COLOUR_R = 5;
constexpr uint8_t BACKGROUND_COLOUR_G = 2;
constexpr uint8_t BACKGROUND_COLOUR_B = 0;

// ── Clock modes ───────────────────────────────────────────────────────────────
constexpr uint8_t NUM_MODES          = 5;   // 0=Slide 1=Pong 2=Digits 3=WordClock 4=Invaders
constexpr uint8_t DEFAULT_CLOCK_MODE = 0;
constexpr bool    AMPM_MODE          = false; // false = 24-hour, true = 12-hour AM/PM

// ── Pong bat and ball constants ───────────────────────────────────────────────
// Scaled from 48-wide (CYD) to 80-wide: factor ≈ 1.67
constexpr uint8_t BAT1_X       = 3;    // left bat x-position (LED column)
constexpr uint8_t BAT2_X       = 76;   // right bat x-position
constexpr uint8_t BAT_HEIGHT   = 8;    // bat height in LED rows
constexpr uint8_t BAT_MAX_Y    = 24;   // max bat top row (LED_HEIGHT - BAT_HEIGHT)
constexpr uint8_t BALL_START_X = 39;   // initial ball x (midfield for 80-wide)
constexpr uint8_t MIDFIELD_LEFT  = 39; // predict trigger x for vx < 0
constexpr uint8_t MIDFIELD_RIGHT = 41; // predict trigger x for vx > 0

// ── Timing ────────────────────────────────────────────────────────────────────
constexpr uint8_t SLIDE_DELAY          = 20;  // ms between slide animation frames
constexpr uint8_t PONG_BALL_DELAY      = 20;  // ms between ball movement frames
constexpr uint8_t INVADER_SCROLL_DELAY = 100; // ms per invader scroll step
constexpr uint8_t FADE_DELAY           = 25;  // ms per fade step

// ── Brightness ────────────────────────────────────────────────────────────────
constexpr uint8_t BRIGHTNESS_DEFAULT = 180;
constexpr uint8_t BRIGHTNESS_MIN     = 60;
constexpr uint8_t BRIGHTNESS_MAX     = 255;

// ── LED colours (default amber) ───────────────────────────────────────────────
constexpr uint8_t COLOUR_LED_ON_R  = 255;
constexpr uint8_t COLOUR_LED_ON_G  = 140;
constexpr uint8_t COLOUR_LED_ON_B  = 0;
constexpr uint8_t COLOUR_LED_OFF_R = 20;
constexpr uint8_t COLOUR_LED_OFF_G = 8;
constexpr uint8_t COLOUR_LED_OFF_B = 0;

// ── Date display ─────────────────────────────────────────────────────────────
constexpr uint8_t DATE_DISPLAY_MINS = 10;   // show date every N minutes in Slide/Digits

// ── WiFi ─────────────────────────────────────────────────────────────────────
#define WIFI_AP_NAME        "ESP32-S3-PongClock"
constexpr uint8_t WIFI_TIMEOUT_S = 60;     // captive-portal auto-close timeout

// ── NTP / time ───────────────────────────────────────────────────────────────
#define NTP_TIMEZONE       "Australia/Sydney"
#define NTP_POSIX_FALLBACK "AEST-10AEDT,M10.1.0,M4.1.0/3"
constexpr uint8_t NTP_SYNC_TIMEOUT_S = 20;

// ── Web server ────────────────────────────────────────────────────────────────
constexpr uint16_t WEB_SERVER_PORT = 80;
