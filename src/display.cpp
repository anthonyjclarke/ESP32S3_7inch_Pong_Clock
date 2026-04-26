#include "display.h"
#include "config.h"
#include "debug.h"
#include "web.h"
#include <Arduino.h>
#include <Wire.h>
#include "driver/gpio.h"

// ── Sprite ────────────────────────────────────────────────────────────────────
lgfx::LGFX_Sprite matrixSprite(&gfx);

uint8_t currentBrightness = BRIGHTNESS_DEFAULT;

static uint16_t colourOn  = 0;
static uint16_t colourOff = 0;

bool ledColourChanged = false;

// CH422G uses separate I2C addresses for each register.
static constexpr uint8_t CH422G_ADDR_WR_SET = 0x24;
static constexpr uint8_t CH422G_ADDR_WR_IO  = 0x38;
static uint8_t ch422gWrIo = 0xFF;
static bool touchIsPressed = false;

static void ch422gSetPin(uint8_t pin, uint8_t val) {
  if (val) {
    ch422gWrIo |= (1u << pin);
  } else {
    ch422gWrIo &= ~(1u << pin);
  }

  Wire.beginTransmission(CH422G_ADDR_WR_IO);
  Wire.write(ch422gWrIo);
  Wire.endTransmission();
}

// ── Backlight / reset (CH422G expander, digital backlight enable) ────────────
void initBacklight(uint8_t brightness) {
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  Wire.beginTransmission(CH422G_ADDR_WR_SET);
  Wire.write(0x01);
  Wire.endTransmission();

  Wire.beginTransmission(CH422G_ADDR_WR_IO);
  Wire.write(ch422gWrIo);
  Wire.endTransmission();

  ch422gSetPin(CH422G_LCD_RST, 0);
  delay(10);
  ch422gSetPin(CH422G_LCD_RST, 1);
  delay(100);

  setBacklightBrightness(brightness);
}

void setBacklightBrightness(uint8_t brightness) {
  ch422gSetPin(CH422G_LCD_BL, brightness > 0 ? 1 : 0);
}

// ── GT911 touch ──────────────────────────────────────────────────────────────
static bool gt911WriteReg(uint16_t reg, uint8_t val) {
  Wire.beginTransmission(TOUCH_I2C_ADDR);
  Wire.write((uint8_t)(reg >> 8));
  Wire.write((uint8_t)(reg & 0xFF));
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool gt911ReadBytes(uint16_t reg, uint8_t* buf, size_t len) {
  Wire.beginTransmission(TOUCH_I2C_ADDR);
  Wire.write((uint8_t)(reg >> 8));
  Wire.write((uint8_t)(reg & 0xFF));
  if (Wire.endTransmission(false) != 0) return false;

  if (Wire.requestFrom((uint8_t)TOUCH_I2C_ADDR, len) != len) return false;
  for (size_t i = 0; i < len; i++) {
    buf[i] = Wire.read();
  }
  return true;
}

void initTouch() {
#if ENABLE_TOUCH
  gpio_set_direction((gpio_num_t)GT911_INT_PIN, GPIO_MODE_OUTPUT);
  gpio_set_level((gpio_num_t)GT911_INT_PIN, 0);
  delay(10);
  ch422gSetPin(CH422G_TP_RST, 0);
  delay(100);
  ch422gSetPin(CH422G_TP_RST, 1);
  delay(200);
  gpio_reset_pin((gpio_num_t)GT911_INT_PIN);

  uint8_t id[4] = {};
  if (gt911ReadBytes(0x8140, id, sizeof(id))) {
    DBG_INFO("GT911 touch OK: %c%c%c", id[0], id[1], id[2]);
  } else {
    DBG_WARN("GT911 touch not responding at 0x%02X", TOUCH_I2C_ADDR);
  }
#endif
}

void pollTouch() {
#if ENABLE_TOUCH
  static uint32_t lastPoll = 0;
  uint32_t now = millis();
  if (now - lastPoll < 20) return;
  lastPoll = now;

  uint8_t status = 0;
  if (!gt911ReadBytes(0x814E, &status, 1)) return;
  if (!(status & 0x80)) return;

  uint8_t count = status & 0x0F;
  touchIsPressed = count > 0;
  gt911WriteReg(0x814E, 0x00);
#endif
}

bool touchPressed() {
  pollTouch();
  return touchIsPressed;
}

// ── Colour + sprite init ──────────────────────────────────────────────────────
void initColours() {
  colourOn  = gfx.color565(COLOUR_LED_ON_R,  COLOUR_LED_ON_G,  COLOUR_LED_ON_B);
  colourOff = gfx.color565(COLOUR_LED_OFF_R, COLOUR_LED_OFF_G, COLOUR_LED_OFF_B);

  // 8-bit depth (RGB332): 800×320 = 256 KB.
  // Try DMA-capable internal RAM first (faster, less PSRAM bus pressure).
  // Fall back to PSRAM if internal heap is fragmented (e.g. after a crash reset).
  matrixSprite.setColorDepth(8);
  void* buf = matrixSprite.createSprite(LED_WIDTH * PIXEL_SIZE, LED_HEIGHT * PIXEL_SIZE);
  if (!buf) {
    matrixSprite.setPsram(true);
    buf = matrixSprite.createSprite(LED_WIDTH * PIXEL_SIZE, LED_HEIGHT * PIXEL_SIZE);
  }
  if (!buf) {
    DBG_ERROR("Sprite alloc FAILED — heap %d bytes, PSRAM %d bytes",
              ESP.getFreeHeap(), ESP.getFreePsram());
  } else {
    DBG_INFO("Sprite OK — buffer @ %p  heap=%d  PSRAM=%d",
             buf, ESP.getFreeHeap(), ESP.getFreePsram());
  }
  matrixSprite.fillSprite(colourOff);

  // Background colour for the area around the preserved 800x320 LED grid.
  gfx.fillScreen(gfx.color565(BACKGROUND_COLOUR_R, BACKGROUND_COLOUR_G, BACKGROUND_COLOUR_B));
}

// ── Virtual LED operations ────────────────────────────────────────────────────
void plot(int x, int y, bool on) {
  if (x < 0 || x >= LED_WIDTH || y < 0 || y >= LED_HEIGHT) return;

  uint16_t colour = on ? colourOn : colourOff;
  int px = x * PIXEL_SIZE + PIXEL_MARGIN;
  int py = y * PIXEL_SIZE + PIXEL_MARGIN;
  matrixSprite.fillRoundRect(px, py, PIXEL_INNER, PIXEL_INNER, 1, colour);
}

void pushMatrix() {
  matrixSprite.pushSprite(LED_X_OFFSET, LED_Y_OFFSET);
}

void cls() {
  // fillSprite already sets every pixel — including all LED cell areas — to
  // colourOff. A redundant 80×32 loop of fillRoundRect(colourOff) over an
  // already-colourOff background produced 2560 unnecessary PSRAM writes per
  // frame, which caused display jitter under PSRAM bus contention with WiFi.
  matrixSprite.fillSprite(colourOff);
}

void clsNow() {
  cls();
  pushMatrix();
}

// ── Brightness ────────────────────────────────────────────────────────────────
void setBrightness(uint8_t pwm) {
  currentBrightness = pwm;
  setBacklightBrightness(pwm);
}

// ── Fades ─────────────────────────────────────────────────────────────────────
// Backlight is digital on/off only — no PWM on this hardware. These functions
// don't produce a visual fade; the loop exists to service the web server for
// ~550 ms before the cut. fade_down() turns off, clears, then restores backlight.
// fade_up() provides a matching delay on entry to a new mode.
void fade_down() {
  for (int i = currentBrightness; i >= 0; i -= 8) {
    setBacklightBrightness((uint8_t)i);
    webLoop();
    delay(FADE_DELAY);
  }
  setBacklightBrightness(0);
  cls();
  pushMatrix();
  setBacklightBrightness(currentBrightness);
}

void fade_up() {
  for (int i = 0; i <= currentBrightness; i += 8) {
    setBacklightBrightness((uint8_t)i);
    webLoop();
    delay(FADE_DELAY);
  }
  setBacklightBrightness(currentBrightness);
}

// ── Colour update ─────────────────────────────────────────────────────────────
void setLedColours(uint8_t onR, uint8_t onG, uint8_t onB,
                   uint8_t offR, uint8_t offG, uint8_t offB) {
  colourOn  = gfx.color565(onR, onG, onB);
  colourOff = gfx.color565(offR, offG, offB);
  cls();
  pushMatrix();
  ledColourChanged = true;
}
