#include <Arduino.h>
#include <WiFiManager.h>
#include <ezTime.h>
#include "waveshare_display.h"
#include "config.h"
#include "config_nvs.h"
#include "secrets.h"
#include "debug.h"
#include "display.h"
#include "clock.h"
#include "web.h"

// ── Global display instance ───────────────────────────────────────────────────
// Defined here; declared extern in waveshare_display.h.
WaveshareDisplay gfx;

// ── Splash screen ─────────────────────────────────────────────────────────────
static void drawLedBorder() {
  for (byte x = 0; x < LED_WIDTH; x++) {
    plot(x, 0,              true);
    plot(x, LED_HEIGHT - 1, true);
  }
  for (byte y = 1; y < LED_HEIGHT - 1; y++) {
    plot(0,             y, true);
    plot(LED_WIDTH - 1, y, true);
  }
}

static void showSplash() {
  cls();
  drawLedBorder();
  pushMatrix();

  // "PONG" centred in 80 cols — span = 4×6-1 = 23 px → x_start = (80-23)/2 = 28
  const byte xP[4] = {28, 34, 40, 46};
  const char sP[4] = {'P', 'O', 'N', 'G'};
  for (byte i = 0; i < 4; i++) { putChar(xP[i], 2, sP[i]); pushMatrix(); delay(60); }

  // "CLOCK" centred in 80 cols — span = 5×6-1 = 29 px → x_start = (80-29)/2 = 25
  const byte xC[5] = {25, 31, 37, 43, 49};
  const char sC[5] = {'C', 'L', 'O', 'C', 'K'};
  for (byte i = 0; i < 5; i++) { putChar(xC[i], 12, sC[i]); pushMatrix(); delay(60); }

  // Version string — self-centring formula
  char verBuf[8];
  snprintf(verBuf, sizeof(verBuf), "v%s", FW_VERSION);
  byte vlen = (byte)strlen(verBuf);
  byte vx   = (byte)((LED_WIDTH - (vlen * 6 - 1)) / 2);
  delay(100);
  for (byte i = 0; i < vlen; i++) { putChar(vx + i * 6, 22, verBuf[i]); pushMatrix(); delay(60); }

  delay(900);

  // CRT-collapse: rows fold inward from top and bottom simultaneously
  for (byte i = 0; i < LED_HEIGHT / 2; i++) {
    for (byte x = 0; x < LED_WIDTH; x++) {
      plot(x, i,                  false);
      plot(x, LED_HEIGHT - 1 - i, false);
    }
    pushMatrix();
    delay(15);
  }

  gfx.fillScreen(gfx.color565(BACKGROUND_COLOUR_R, BACKGROUND_COLOUR_G, BACKGROUND_COLOUR_B));
  cls(); pushMatrix();
}

// ── Boot status line (drawn directly on the display, overlaying the sprite) ────
// The preserved 800x320 Pong matrix is centered on the 800x480 display,
// leaving temporary boot status space below it.
// Font2 char dimensions: ~6 px wide, ~14 px tall at textSize 1.
static constexpr int16_t kStatusLineY = 430;

static void showStatus(const char* msg) {
  gfx.setFont(&lgfx::fonts::Font2);
  gfx.setTextColor(gfx.color565(180, 100, 0),
                   gfx.color565(BACKGROUND_COLOUR_R, BACKGROUND_COLOUR_G, BACKGROUND_COLOUR_B));
  gfx.setTextSize(1);
  gfx.fillRect(0, kStatusLineY, gfx.width(), 16,
               gfx.color565(BACKGROUND_COLOUR_R, BACKGROUND_COLOUR_G, BACKGROUND_COLOUR_B));
  int16_t x = (gfx.width() - (int16_t)(strlen(msg) * 6)) / 2;
  gfx.drawString(msg, x > 0 ? x : 0, kStatusLineY);
}

// ── WiFi init ─────────────────────────────────────────────────────────────────
static void initWiFi() {
  showStatus("Connecting WiFi...");
  WiFiManager wm;

  bool hasSaved  = WiFi.SSID().length() > 0;
  bool hasSecret = strlen(SECRET_WIFI_SSID) > 0;

  // Keep portal open forever on a blank device; auto-close if creds exist.
  wm.setConfigPortalTimeout((hasSaved || hasSecret) ? WIFI_TIMEOUT_S : 0);
  DBG_INFO("WiFiManager portal timeout: %d s  saved=%d secret=%d",
           (hasSaved || hasSecret) ? WIFI_TIMEOUT_S : 0, hasSaved, hasSecret);

  // Pre-seed from secrets.h when no saved WiFiManager credentials exist.
  if (hasSecret && !hasSaved) {
    WiFi.begin(SECRET_WIFI_SSID, SECRET_WIFI_PASS);
  }

  if (!wm.autoConnect(WIFI_AP_NAME)) {
    DBG_WARN("WiFi: connect timeout, continuing offline");
    showStatus("WiFi offline");
  } else {
    DBG_INFO("WiFi connected: %s", WiFi.localIP().toString().c_str());
    showStatus("WiFi OK");
  }
}

// ── Time init ─────────────────────────────────────────────────────────────────
static void initTime() {
  waitForSync(NTP_SYNC_TIMEOUT_S);

  if (timeStatus() == timeNotSet) {
    DBG_WARN("Time: NTP sync failed — clock will show 0");
  }

  if (!myTZ.setLocation(F(NTP_TIMEZONE))) {
    DBG_WARN("Time: Olson lookup failed — applying POSIX fallback: %s", NTP_POSIX_FALLBACK);
    myTZ.setPosix(NTP_POSIX_FALLBACK);
  }

  DBG_INFO("Time synced: %s  tz=%s offset=%s",
           myTZ.dateTime("H:i:s d-M-Y").c_str(),
           myTZ.dateTime("T").c_str(),
           myTZ.dateTime("O").c_str());
}

// ── setup ─────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(1000);  // wait for USB CDC enumeration

  DBG_INFO("=== ESP32-S3 PongClock %s starting ===", FW_VERSION);

  // Load NVS config first — values used during display init below
  loadConfig();

  // Backlight: start dark so the panel init sequence isn't visible
  initBacklight(0);
  delay(20);

  // Display: native landscape rotation (logical 800x480)
  gfx.init();
  gfx.setRotation(0);
  gfx.setColorDepth(16);
  gfx.fillScreen(0);

  // Sprite + colour init — allocates 800×320 8-bit sprite in PSRAM
  initColours();
  clsNow();

  // Apply persisted brightness and LED colours
  setBrightness(rtCfg.brightness);
  setLedColours(rtCfg.ledOnR, rtCfg.ledOnG, rtCfg.ledOnB,
                rtCfg.ledOffR, rtCfg.ledOffG, rtCfg.ledOffB);

  // Apply persisted clock state
  clock_mode = rtCfg.clockMode;
  ampm       = rtCfg.ampm;

  showSplash();

  initButton();
  initWiFi();
  initTime();
  initWeb();

  showStatus("");  // clear boot status line before entering clock loop

  // Seed RNG — ADC on any floating pin gives good entropy on ESP32-S3
  randomSeed(esp_random());

  DBG_INFO("Setup complete — heap=%u bytes  PSRAM=%u bytes",
           ESP.getFreeHeap(), ESP.getFreePsram());
}

// ── loop ──────────────────────────────────────────────────────────────────────
void loop() {
  events();  // ezTime NTP re-sync housekeeping

  switch (clock_mode) {
    case 0: slide();      break;
    case 1: pong();       break;
    case 2: digits();     break;
    case 3: word_clock(); break;
    case 4: invaders();   break;
    default: clock_mode = 0; break;
  }
}
