#pragma once
#include <Arduino.h>
#include "waveshare_display.h"

// ── Sprite ────────────────────────────────────────────────────────────────────
extern lgfx::LGFX_Sprite matrixSprite;

// ── State ─────────────────────────────────────────────────────────────────────
extern uint8_t  currentBrightness;
extern bool     ledColourChanged;

// ── Backlight / hardware init (CH422G) ────────────────────────────────────────
// initBacklight() runs Wire.begin(), resets the LCD via CH422G, and sets the
// initial backlight state. Must be called before gfx.init().
void initBacklight(uint8_t brightness);
void setBacklightBrightness(uint8_t brightness);

// ── Colour + sprite init ──────────────────────────────────────────────────────
void initColours();   // call after gfx.init() and gfx.setRotation()

// ── Drawing ───────────────────────────────────────────────────────────────────
void plot(int x, int y, bool on);
void cls();
void clsNow();
void pushMatrix();

// ── Brightness ────────────────────────────────────────────────────────────────
void setBrightness(uint8_t pwm);

// ── Colour ───────────────────────────────────────────────────────────────────
void setLedColours(uint8_t onR, uint8_t onG, uint8_t onB,
                   uint8_t offR, uint8_t offG, uint8_t offB);

// ── Touch ────────────────────────────────────────────────────────────────────
void initTouch();
void pollTouch();
bool touchPressed();

// ── Transition effects ────────────────────────────────────────────────────────
// Backlight is digital (on/off only). These functions service the web loop for
// ~550 ms while the backlight is on, then turn it off, clear and push the
// sprite, then restore backlight — providing a brief visual "cut" between modes.
void fade_down();
void fade_up();
