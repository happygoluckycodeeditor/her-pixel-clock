/*
  ============================================================
   HER PIXEL CLOCK  (v5, landscape 320x240, WiFi setup from your phone)
   XIAO ESP32-S3 + 2.2" ILI9341 SPI TFT + 1 button
  ============================================================
   Same wiring as v2/v3. Left: her pixel-art scene for the time
   of day. Right: big stacked clock. Button: clock <-> weather.

     every day   23:00-06:00  sleeping
                 06:00-09:00  good morning (coffee)
     weekdays    09:00-18:00  work mode (laptop + lamp)
     Sat / Sun   09:00-13:00  weekend (ice cream in the park)
                 13:00-18:00  game time
     every day   18:00-23:00  evening (phone + hearts)
     raining     umbrella scene (whenever she is awake)

   The animation frames live in her_scenes.h (keep it in the
   same folder as this .ino - it shows up as a second tab).

   Libraries: "GFX Library for Arduino" (Moon On Our Nation)
              "ArduinoJson" (v7)
   Board:     XIAO_ESP32S3, Tools > PSRAM > "OPI PSRAM"
  ============================================================
*/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Arduino_GFX_Library.h>
#include <time.h>
#include <WebServer.h>    // setup page
#include <DNSServer.h>    // makes the setup page pop up by itself
#include <Preferences.h>  // remembers your WiFi in flash
#include "her_scenes.h"   // her animation frames

// ================== TYPES ==================
// (kept at the very top so the Arduino IDE's auto-generated prototypes can see them)
struct Glyph { char c; uint8_t w; uint8_t rows[5]; };
// A "Pen" maps sprite pixels to screen pixels: (ox + x*s, oy + y*s), each s x s big.
struct Pen { int ox, oy, s; };
enum IconKind { IC_SUN, IC_PARTLY, IC_CLOUD, IC_FOG, IC_RAIN, IC_SNOW, IC_THUNDER };
struct SceneStyle { const char *label; uint16_t color, shade; };
enum ScreenMode { SCREEN_CLOCK, SCREEN_WEATHER };

// ================== YOUR SETTINGS ==================
// WiFi is set up from your phone - no password in the code any more!
//   First boot (or saved WiFi not working): the clock creates a WiFi network
//   called "HerClock-Setup". Join it, a setup page pops up, pick your WiFi.
//   To change WiFi later: hold the button for 5 seconds.
const char *SETUP_AP_NAME = "HerClock-Setup";
const uint32_t LONG_PRESS_MS = 5000;                 // hold this long to open WiFi setup
const uint32_t PORTAL_TIMEOUT_MS = 5UL * 60 * 1000;  // retry saved WiFi after 5 min in setup

// Location is found automatically from your internet connection's IP address
// (looked up at every boot), so the weather, city name and time zone follow the
// clock wherever it's plugged in. It's your internet provider's location, so it
// can be a nearby town rather than your exact street.
// These are only used until the first lookup works (after that, the last place
// found is remembered in flash).
const char *FALLBACK_CITY = "TOKYO";
const float FALLBACK_LAT = 35.68;
const float FALLBACK_LON = 139.77;
const long FALLBACK_UTC_OFFSET = 9 * 3600;  // seconds ahead of UTC (Japan = +9 h)

const uint32_t AUTO_RETURN_MS = 30000;               // weather screen -> clock after 30 s (0 = never)
const uint32_t WEATHER_EVERY_MS = 15UL * 60 * 1000;  // refresh weather every 15 min

// ================== PINS (XIAO ESP32-S3) ==================
#define TFT_SCK D8     // display SCK
#define TFT_MOSI D10   // display SDI (MOSI)
#define TFT_CS D1      // display CS
#define TFT_DC D3      // display DC / RS
#define TFT_RST D2     // display RESET
#define BUTTON_PIN D0  // button: one leg to D0, other leg to GND

#define SCREEN_ROTATION 1     // landscape: 1 or 3 (swap if the picture is upside down)
#define SCR_W 320
#define SCR_H 240
#define SPI_SPEED 40000000    // drop to 27000000 if you see glitches

// ================== DISPLAY OBJECTS ==================
// We draw everything into a 320x240 frame buffer (in PSRAM) and then
// push the whole frame to the screen at once -> zero flicker.
Arduino_DataBus *bus = new Arduino_ESP32SPI(TFT_DC, TFT_CS, TFT_SCK, TFT_MOSI, GFX_NOT_DEFINED);
// type2 init = the "full" ILI9341 setup incl. gamma correction -> much better contrast
// than the library default (type1), which skips the gamma tables.
Arduino_GFX *panel = new Arduino_ILI9341(bus, TFT_RST, SCREEN_ROTATION, false,
                                         240, 320, 0, 0, 0, 0,
                                         ili9341_type2_init_operations,
                                         sizeof(ili9341_type2_init_operations));
Arduino_Canvas *gfx = new Arduino_Canvas(SCR_W, SCR_H, panel);

// ================== COLOURS ==================
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
const uint16_t C_BG = rgb(0, 0, 0);
const uint16_t C_FRAME = rgb(60, 64, 84);
const uint16_t C_CARD = rgb(28, 30, 42);
const uint16_t C_SHADOW = rgb(36, 38, 54);
const uint16_t C_DIM = rgb(150, 156, 180);
const uint16_t C_TEXT = rgb(255, 255, 255);
const uint16_t C_BODY = rgb(255, 248, 232);
const uint16_t C_BODY_SH = rgb(214, 203, 184);
const uint16_t C_CHEEK = rgb(255, 120, 150);
const uint16_t C_EYE = rgb(0, 0, 0);
const uint16_t C_MOUTH = rgb(120, 44, 60);
const uint16_t C_LEAF = rgb(92, 196, 96);
const uint16_t C_STEM = rgb(56, 140, 66);
const uint16_t C_SUN = rgb(255, 204, 72);
const uint16_t C_SUN_SH = rgb(244, 150, 50);
const uint16_t C_MOON = rgb(246, 230, 160);
const uint16_t C_MOON_SH = rgb(206, 186, 120);
const uint16_t C_CLOUD = rgb(232, 236, 246);
const uint16_t C_CLOUD_SH = rgb(160, 168, 188);
const uint16_t C_STORM = rgb(134, 144, 166);
const uint16_t C_STORM_SH = rgb(88, 96, 118);
const uint16_t C_RAIN = rgb(84, 160, 240);
const uint16_t C_RAIN_DIM = rgb(44, 82, 130);
const uint16_t C_SNOW = rgb(240, 248, 255);
const uint16_t C_BOLT = rgb(255, 226, 80);
const uint16_t C_UMB = rgb(232, 78, 78);
const uint16_t C_UMB2 = rgb(246, 176, 160);
const uint16_t C_WOOD = rgb(150, 98, 60);
const uint16_t C_MUG = rgb(214, 110, 60);
const uint16_t C_LAPTOP = rgb(150, 158, 178);
const uint16_t C_LAPTOP_SH = rgb(92, 100, 120);
const uint16_t C_STEAM = rgb(120, 124, 140);
const uint16_t C_STAR_DIM = rgb(80, 80, 140);
const uint16_t C_STAR = rgb(255, 255, 255);

const uint16_t C_PURPLE = rgb(150, 130, 255);
const uint16_t C_ORANGE = rgb(255, 180, 40);
const uint16_t C_GREEN = rgb(60, 230, 120);
const uint16_t C_BLUE = rgb(80, 170, 255);
const uint16_t C_PINK = rgb(255, 110, 170);

// ================== STATE ==================
ScreenMode screenMode = SCREEN_CLOCK;
uint32_t screenSince = 0;
uint32_t transitionStart = 0;
uint32_t frameNo = 0;
uint32_t lastFrameMs = 0;
const uint32_t FRAME_MS = 80;  // ~12 fps, feels nicely "pixel-y"

struct Weather {
  bool valid = false;
  float temp = 0, feels = 0, wind = 0;
  int humidity = 0, code = 0;
  bool isDay = true;
  int dCode[4] = {0};
  float dMax[4] = {0}, dMin[4] = {0};
  int dRain[4] = {0};
  int updHour = 0, updMin = 0;
} wx;
uint32_t lastWeatherTry = 0;
bool weatherEverTried = false;

// where the clock is (filled in by fetchLocation)
char cityName[25] = "";
float latitude = FALLBACK_LAT, longitude = FALLBACK_LON;
long utcOffset = FALLBACK_UTC_OFFSET;
char tzString[24] = "UTC0";
bool locationOk = false;  // true once the IP lookup has worked this boot

// ================== PIXEL FONT (3x5) ==================
const Glyph FONT[] = {
  {'0', 3, {7, 5, 5, 5, 7}}, {'1', 3, {2, 6, 2, 2, 7}}, {'2', 3, {7, 1, 7, 4, 7}}, {'3', 3, {7, 1, 7, 1, 7}},
  {'4', 3, {5, 5, 7, 1, 1}}, {'5', 3, {7, 4, 7, 1, 7}}, {'6', 3, {7, 4, 7, 5, 7}}, {'7', 3, {7, 1, 1, 1, 1}},
  {'8', 3, {7, 5, 7, 5, 7}}, {'9', 3, {7, 5, 7, 1, 7}},
  {'A', 3, {2, 5, 7, 5, 5}}, {'B', 3, {6, 5, 6, 5, 6}}, {'C', 3, {3, 4, 4, 4, 3}}, {'D', 3, {6, 5, 5, 5, 6}},
  {'E', 3, {7, 4, 7, 4, 7}}, {'F', 3, {7, 4, 7, 4, 4}}, {'G', 3, {3, 4, 5, 5, 3}}, {'H', 3, {5, 5, 7, 5, 5}},
  {'I', 3, {7, 2, 2, 2, 7}}, {'J', 3, {1, 1, 1, 5, 2}}, {'K', 3, {5, 5, 6, 5, 5}}, {'L', 3, {4, 4, 4, 4, 7}},
  {'M', 3, {5, 7, 7, 5, 5}}, {'N', 3, {6, 5, 5, 5, 5}}, {'O', 3, {2, 5, 5, 5, 2}}, {'P', 3, {6, 5, 6, 4, 4}},
  {'Q', 3, {2, 5, 5, 6, 3}}, {'R', 3, {6, 5, 6, 5, 5}}, {'S', 3, {3, 4, 2, 1, 6}}, {'T', 3, {7, 2, 2, 2, 2}},
  {'U', 3, {5, 5, 5, 5, 7}}, {'V', 3, {5, 5, 5, 5, 2}}, {'W', 3, {5, 5, 7, 7, 5}}, {'X', 3, {5, 5, 2, 5, 5}},
  {'Y', 3, {5, 5, 2, 2, 2}}, {'Z', 3, {7, 1, 2, 4, 7}},
  {':', 1, {0, 1, 0, 1, 0}}, {'.', 1, {0, 0, 0, 0, 1}}, {'-', 3, {0, 0, 7, 0, 0}}, {'/', 3, {1, 1, 2, 4, 4}},
  {'%', 3, {5, 1, 2, 4, 5}}, {'*', 2, {3, 3, 0, 0, 0}}, {'+', 3, {0, 2, 7, 2, 0}}, {'<', 3, {1, 2, 4, 2, 1}},
  {'>', 3, {4, 2, 1, 2, 4}}, {'!', 1, {1, 1, 1, 0, 1}}, {' ', 2, {0, 0, 0, 0, 0}},
};  // '*' is drawn as a degree sign

const Glyph *findGlyph(char c) {
  if (c >= 'a' && c <= 'z') c -= 32;
  for (const Glyph &g : FONT)
    if (g.c == c) return &g;
  return &FONT[sizeof(FONT) / sizeof(FONT[0]) - 1];  // space
}

int textWidth(const char *s, int sc) {
  int w = 0;
  for (; *s; s++) w += (findGlyph(*s)->w + 1) * sc;
  return w > 0 ? w - sc : 0;
}

void drawText(const char *s, int x, int y, int sc, uint16_t col) {
  for (; *s; s++) {
    const Glyph *g = findGlyph(*s);
    for (int r = 0; r < 5; r++)
      for (int c = 0; c < g->w; c++)
        if (g->rows[r] & (1 << (g->w - 1 - c)))
          gfx->fillRect(x + c * sc, y + r * sc, sc, sc, col);
    x += (g->w + 1) * sc;
  }
}

void drawTextC(const char *s, int cx, int y, int sc, uint16_t col) {
  drawText(s, cx - textWidth(s, sc) / 2, y, sc, col);
}
void drawTextR(const char *s, int rx, int y, int sc, uint16_t col) {
  drawText(s, rx - textWidth(s, sc), y, sc, col);
}

// ================== SPRITE HELPERS ==================
inline void P(const Pen &p, int x, int y, uint16_t c) {
  gfx->fillRect(p.ox + x * p.s, p.oy + y * p.s, p.s, p.s, c);
}
inline void PR(const Pen &p, int x, int y, int w, int h, uint16_t c) {  // sprite-pixel rectangle
  gfx->fillRect(p.ox + x * p.s, p.oy + y * p.s, w * p.s, h * p.s, c);
}

uint16_t pal(char ch) {
  switch (ch) {
    case 'W': return C_BODY;
    case 'S': return C_BODY_SH;
    case 'L': return C_LEAF;
    case 'G': return C_STEM;
    case 'Y': return C_SUN;
    case 'O': return C_SUN_SH;
    case 'C': return C_CLOUD;
    case 'c': return C_CLOUD_SH;
    case 'K': return C_STORM;
    case 'k': return C_STORM_SH;
    default: return C_BG;
  }
}

void drawRows(const Pen &p, const char *const *rows, int n, int dx, int dy) {
  for (int r = 0; r < n; r++)
    for (int c = 0; rows[r][c]; c++)
      if (rows[r][c] != '.') P(p, dx + c, dy + r, pal(rows[r][c]));
}

uint32_t hash32(uint32_t x) {
  x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16;
  return x;
}

// ================== WEATHER ICONS (16x16 sprite pixels) ==================
const char *const CLOUD_ROWS[] = {
  ".....CCCC.......",
  "....CCCCCC.CCC..",
  "..CCCCCCCCCCCCC.",
  ".CCCCCCCCCCCCCCC",
  "CCCCCCCCCCCCCCCC",
  "CCCCCCCCCCCCCCCC",
  "cCCCCCCCCCCCCCCc",
  ".cccccccccccccc.",
};
const char *const STORM_ROWS[] = {
  ".....KKKK.......",
  "....KKKKKK.KKK..",
  "..KKKKKKKKKKKKK.",
  ".KKKKKKKKKKKKKKK",
  "KKKKKKKKKKKKKKKK",
  "KKKKKKKKKKKKKKKK",
  "kKKKKKKKKKKKKKKk",
  ".kkkkkkkkkkkkkk.",
};
const char *const SUN_CORE[] = {
  "..YYYY..",
  ".YYYYYY.",
  "YYYYYYYY",
  "YYYYYYYY",
  "YYYYYYYO",
  "YYYYYYOO",
  ".YYYYOO.",
  "..OOOO..",
};

void iconSun(const Pen &p, int dx, int dy, uint32_t f) {
  if ((f / 5) % 2 == 0) {  // straight rays
    PR(p, dx + 7, dy + 0, 2, 2, C_SUN_SH);
    PR(p, dx + 7, dy + 14, 2, 2, C_SUN_SH);
    PR(p, dx + 0, dy + 7, 2, 2, C_SUN_SH);
    PR(p, dx + 14, dy + 7, 2, 2, C_SUN_SH);
  } else {  // diagonal rays
    P(p, dx + 1, dy + 1, C_SUN_SH); P(p, dx + 2, dy + 2, C_SUN_SH);
    P(p, dx + 14, dy + 1, C_SUN_SH); P(p, dx + 13, dy + 2, C_SUN_SH);
    P(p, dx + 1, dy + 14, C_SUN_SH); P(p, dx + 2, dy + 13, C_SUN_SH);
    P(p, dx + 14, dy + 14, C_SUN_SH); P(p, dx + 13, dy + 13, C_SUN_SH);
  }
  drawRows(p, SUN_CORE, 8, dx + 4, dy + 4);
}

void iconMoon(const Pen &p, int dx, int dy) {
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      float ax = x - 7.5f, ay = y - 7.5f, bx = x - 11.0f, by = y - 4.5f;
      bool inA = ax * ax + ay * ay < 42.0f;
      bool inB = bx * bx + by * by < 30.0f;
      if (inA && !inB) P(p, dx + x, dy + y, (ax * ax + ay * ay > 28.0f && ay > 0) ? C_MOON_SH : C_MOON);
    }
}

void iconCloud(const Pen &p, int dx, int dy, bool storm) {
  drawRows(p, storm ? STORM_ROWS : CLOUD_ROWS, 8, dx, dy);
}


IconKind iconFor(int code) {
  if (code <= 1) return IC_SUN;
  if (code == 2) return IC_PARTLY;
  if (code == 3) return IC_CLOUD;
  if (code == 45 || code == 48) return IC_FOG;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return IC_SNOW;
  if (code >= 95) return IC_THUNDER;
  return IC_RAIN;  // drizzle, rain, showers
}

bool isWetCode(int code) {
  IconKind k = iconFor(code);
  return k == IC_RAIN || k == IC_SNOW || k == IC_THUNDER;
}

const char *weatherText(int code) {
  switch (code) {
    case 0: return "CLEAR";
    case 1: return "MOSTLY CLEAR";
    case 2: return "PARTLY CLOUDY";
    case 3: return "CLOUDY";
    case 45: case 48: return "FOGGY";
    case 51: case 53: case 55: case 56: case 57: return "DRIZZLE";
    case 61: case 63: case 66: return "RAIN";
    case 65: case 67: return "HEAVY RAIN";
    case 71: case 73: case 75: case 77: return "SNOW";
    case 80: case 81: case 82: return "SHOWERS";
    case 85: case 86: return "SNOW SHOWERS";
    case 95: case 96: case 99: return "THUNDER";
    default: return "???";
  }
}

// Draws an animated 16x16 weather icon. 'night' swaps the sun for the moon.
void drawWeatherIcon(int x, int y, int s, int code, bool night, uint32_t f) {
  Pen p{x, y, s};
  IconKind k = iconFor(code);
  int drift = (f / 8) % 2;  // clouds bob left/right
  switch (k) {
    case IC_SUN:
      if (night) iconMoon(p, 0, 0);
      else iconSun(p, 0, 0, f);
      break;
    case IC_PARTLY:
      if (night) iconMoon(p, -1, -2);
      else iconSun(p, -1, -2, f);
      iconCloud(p, 1 + drift, 7, false);
      break;
    case IC_CLOUD:
      iconCloud(p, 0 + drift, 2, true);
      iconCloud(p, 0 - drift, 6, false);
      break;
    case IC_FOG:
      iconCloud(p, drift, 0, false);
      for (int i = 0; i < 3; i++) {
        int off = ((f / 6) + i) % 2 ? 1 : 0;
        PR(p, 1 + off + (i % 2) * 2, 10 + i * 2, 12, 1, C_CLOUD_SH);
      }
      break;
    case IC_RAIN:
    case IC_THUNDER: {
      bool storm = (k == IC_THUNDER);
      iconCloud(p, drift, 1, storm);
      const int xs[4] = {3, 6, 9, 12};
      for (int i = 0; i < 4; i++) {
        int yy = 10 + (int)((f + i * 2) % 6);
        P(p, xs[i] - (yy - 10) / 3, yy, C_RAIN);
        if (yy < 15) P(p, xs[i] - (yy - 10) / 3, yy + 1, C_RAIN_DIM);
      }
      if (storm && (f % 14) < 7) {
        P(p, 9, 8, C_BOLT); P(p, 8, 9, C_BOLT); P(p, 7, 10, C_BOLT);
        PR(p, 7, 11, 3, 1, C_BOLT); P(p, 8, 12, C_BOLT); P(p, 7, 13, C_BOLT);
      }
      break;
    }
    case IC_SNOW: {
      iconCloud(p, drift, 1, false);
      const int xs[5] = {2, 5, 8, 11, 14};
      for (int i = 0; i < 5; i++) {
        int yy = 10 + (int)((f / 2 + i * 3) % 6);
        int xx = xs[i] + (((f / 4) + i) % 2);
        P(p, xx, yy, C_SNOW);
      }
      break;
    }
  }
}

// ================== SCREEN FURNITURE ==================
void drawFrameBorder() {
  const uint16_t c = C_FRAME;
  gfx->fillRect(8, 2, SCR_W - 16, 2, c);
  gfx->fillRect(8, SCR_H - 4, SCR_W - 16, 2, c);
  gfx->fillRect(2, 8, 2, SCR_H - 16, c);
  gfx->fillRect(SCR_W - 4, 8, 2, SCR_H - 16, c);
  // beveled pixel corners
  gfx->fillRect(4, 4, 4, 2, c);                 gfx->fillRect(4, 6, 2, 2, c);
  gfx->fillRect(SCR_W - 8, 4, 4, 2, c);         gfx->fillRect(SCR_W - 6, 6, 2, 2, c);
  gfx->fillRect(4, SCR_H - 6, 4, 2, c);         gfx->fillRect(4, SCR_H - 8, 2, 2, c);
  gfx->fillRect(SCR_W - 8, SCR_H - 6, 4, 2, c); gfx->fillRect(SCR_W - 6, SCR_H - 8, 2, 2, c);
}

void drawCard(int x, int y, int w, int h, uint16_t c) {  // rectangle with pixel corners
  gfx->fillRect(x + 4, y, w - 8, h, c);
  gfx->fillRect(x, y + 4, w, h - 8, c);
  gfx->fillRect(x + 2, y + 2, w - 4, h - 4, c);
}

void drawDottedV(int x, int y0, int y1) {
  for (int y = y0; y < y1; y += 8) gfx->fillRect(x, y, 2, 4, C_FRAME);
}
void drawDottedH(int x0, int x1, int y) {
  for (int x = x0; x < x1; x += 8) gfx->fillRect(x, y, 4, 2, C_FRAME);
}

// ================== HER SCENES ==================
// Draws the current animation frame of a scene straight into the frame buffer,
// each art pixel blown up to scale x scale screen pixels.
void drawHerFrame(int sceneId, int x0, int y0, int scale) {
  const HerScene &s = HER_SCENES[sceneId];
  int frame = (millis() / s.frameMs) % s.count;
  const uint8_t *p = HER_RLE + HER_FRAME_OFS[s.first + frame];  // flash data: read it directly
  uint16_t *fb = gfx->getFramebuffer();
  int px = 0;
  const int total = HER_W * HER_H;
  while (px < total) {
    int run = *p++ + 1;            // run-length: how many pixels in a row share...
    uint16_t c = HER_PAL[*p++];    // ...this colour
    while (run-- > 0 && px < total) {
      uint16_t *dst = fb + (y0 + (px / HER_W) * scale) * SCR_W + x0 + (px % HER_W) * scale;
      for (int dy = 0; dy < scale; dy++, dst += SCR_W)
        for (int dx = 0; dx < scale; dx++) dst[dx] = c;
      px++;
    }
  }
}

// ================== CLOCK SCREEN ==================
// LANDSCAPE LAYOUT (320 x 240):
//   left panel  x 8..166  -> her scene (64x64 art shown 2x = 128x128) + label
//   right panel x 176..312 -> date, big stacked clock, progress bar
const int PANEL_X1 = 166;
const int DIVIDER_X = 170;
const int RCOL_X = 178, RCOL_R = 310, RCOL_CX = 244;
const int ART_X = 22, ART_Y = 50;  // where the 128x128 scene goes

// order must match HerSceneId in her_scenes.h
const SceneStyle STYLE[HER_SCENE_COUNT] = {
  {"SLEEPING", C_PURPLE, rgb(60, 50, 120)},
  {"GOOD MORNING", C_ORANGE, rgb(120, 76, 20)},
  {"WORK MODE", C_GREEN, rgb(20, 90, 50)},
  {"EVENING", C_PINK, rgb(110, 40, 76)},
  {"RAINY DAY", C_BLUE, rgb(30, 70, 120)},
  {"WEEKEND", C_ORANGE, rgb(120, 76, 20)},
  {"GAME TIME", C_GREEN, rgb(20, 90, 50)},
};

bool isWeekend(const tm &t) { return t.tm_wday == 0 || t.tm_wday == 6; }

int pickScene(const tm &t) {
  int h = t.tm_hour;
  if (h >= 23 || h < 6) return HER_NIGHT;
  if (wx.valid && isWetCode(wx.code)) return HER_RAIN;
  if (h < 9) return HER_MORNING;
  if (h < 18) {
    if (!isWeekend(t)) return HER_STUDY;
    return h < 13 ? HER_WEEKEND_PARK : HER_WEEKEND_GAME;
  }
  return HER_EVENING;
}

// how far through the current time-block we are (0..100)
int blockProgress(const tm &t) {
  int h = t.tm_hour, m = h * 60 + t.tm_min;
  int start, len;
  if (h >= 23 || h < 6) { start = 23 * 60; len = 7 * 60; }
  else if (h < 9) { start = 6 * 60; len = 3 * 60; }
  else if (h < 18) {
    if (!isWeekend(t)) { start = 9 * 60; len = 9 * 60; }
    else if (h < 13) { start = 9 * 60; len = 4 * 60; }
    else { start = 13 * 60; len = 5 * 60; }
  }
  else { start = 18 * 60; len = 5 * 60; }
  int done = (m - start + 1440) % 1440;
  return constrain(done * 100 / len, 0, 100);
}

void renderClock(const tm &t, bool timeOk) {
  gfx->fillScreen(C_BG);
  drawFrameBorder();

  if (!timeOk) {
    drawTextC("SYNCING TIME", SCR_W / 2, 20, 3, C_TEXT);
    drawHerFrame(HER_MORNING, (SCR_W - 128) / 2, 56, 2);
    return;
  }

  int sc = pickScene(t);
  const SceneStyle &st = STYLE[sc];
  char buf[24];

  // ---- left panel: her scene in a little frame ----
  gfx->fillRect(ART_X - 3, ART_Y - 3, 134, 134, C_FRAME);
  drawHerFrame(sc, ART_X, ART_Y, 2);
  if (wx.valid) {  // temperature chip above the scene
    snprintf(buf, sizeof(buf), "%ld*C", lroundf(wx.temp));
    int w = textWidth(buf, 2);
    drawText(buf, ART_X + 130 - w, 14, 2, st.color);
    drawWeatherIcon(ART_X + 130 - w - 20, 11, 1, wx.code, !wx.isDay, frameNo);
  }
  drawTextC(st.label, ART_X + 64, 196, 2, st.color);

  drawDottedV(DIVIDER_X, 14, SCR_H - 14);

  // ---- right panel: date, stacked time, progress ----
  static const char *DOW[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  snprintf(buf, sizeof(buf), "%s %02d/%02d", DOW[t.tm_wday], t.tm_mon + 1, t.tm_mday);
  drawTextC(buf, RCOL_CX, 12, 2, C_DIM);

  char hh[3], mm[3];
  snprintf(hh, 3, "%02d", t.tm_hour);
  snprintf(mm, 3, "%02d", t.tm_min);
  const int S = 13;                      // each digit is 39 x 65 px
  const int DX = RCOL_CX - (7 * S) / 2;  // two digits = 7 units wide
  for (int pass = 0; pass < 2; pass++) {
    int o = pass == 0 ? 4 : 0;
    uint16_t c = pass == 0 ? st.shade : st.color;
    drawText(hh, DX + o, 30 + o, S, c);
    drawText(mm, DX + o, 113 + o, S, c);
  }
  if ((t.tm_sec % 2) == 0) {  // blinking "colon", laid sideways between hours and minutes
    gfx->fillRect(RCOL_CX - 16, 100, 10, 8, st.color);
    gfx->fillRect(RCOL_CX + 6, 100, 10, 8, st.color);
  }

  int prog = blockProgress(t);
  snprintf(buf, sizeof(buf), "%d%%", prog);
  drawTextR(buf, RCOL_R, 190, 2, C_DIM);
  gfx->fillRect(RCOL_X, 206, RCOL_R - RCOL_X, 8, C_CARD);
  gfx->fillRect(RCOL_X, 206, (RCOL_R - RCOL_X) * prog / 100, 8, st.color);
  // seconds ticker: a small dot that walks along under the bar
  gfx->fillRect(RCOL_X + t.tm_sec * (RCOL_R - RCOL_X - 4) / 59, 218, 4, 2, st.shade);
}

// ================== WEATHER SCREEN ==================
void renderWeather(const tm &t) {
  gfx->fillScreen(C_BG);
  drawFrameBorder();
  char buf[24];

  drawText(cityName[0] ? cityName : FALLBACK_CITY, 16, 12, 2, C_TEXT);
  if (!wx.valid) {
    drawTextC("NO WEATHER YET", SCR_W / 2, 40, 2, C_TEXT);
    drawTextC(WiFi.status() == WL_CONNECTED ? "FETCHING..." : "CHECK WIFI", SCR_W / 2, 58, 2, C_DIM);
    drawHerFrame(HER_RAIN, (SCR_W - 128) / 2, 84, 2);
    return;
  }
  snprintf(buf, sizeof(buf), "UPD %02d:%02d", wx.updHour, wx.updMin);
  drawTextR(buf, SCR_W - 16, 12, 2, C_DIM);

  // big icon + temperature (left/middle)
  drawWeatherIcon(14, 34, 6, wx.code, !wx.isDay, frameNo);
  snprintf(buf, sizeof(buf), "%ld*", lroundf(wx.temp));
  drawText(buf, 124, 40, 8, C_TEXT);
  drawText(weatherText(wx.code), 124, 92, 2, C_BLUE);
  snprintf(buf, sizeof(buf), "H%ld L%ld", lroundf(wx.dMax[0]), lroundf(wx.dMin[0]));
  drawText(buf, 124, 110, 2, C_DIM);

  // stats column (right)
  const int SX = 276;
  drawDottedV(238, 34, 140);
  drawTextC("FEELS", SX, 34, 2, C_DIM);
  snprintf(buf, sizeof(buf), "%ld*", lroundf(wx.feels));
  drawTextC(buf, SX, 46, 3, C_ORANGE);
  drawTextC("HUMID", SX, 72, 2, C_DIM);
  snprintf(buf, sizeof(buf), "%d%%", wx.humidity);
  drawTextC(buf, SX, 84, 3, C_BLUE);
  drawTextC("WIND", SX, 110, 2, C_DIM);
  snprintf(buf, sizeof(buf), "%ldM/S", lroundf(wx.wind));
  drawTextC(buf, SX, 122, 3, C_GREEN);

  drawDottedH(16, SCR_W - 16, 146);

  // next 3 days, side by side
  static const char *DOW[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  for (int i = 1; i <= 3; i++) {
    int x = 10 + (i - 1) * 101;
    drawCard(x, 156, 97, 70, C_CARD);
    drawTextC(DOW[(t.tm_wday + i) % 7], x + 48, 162, 2, C_TEXT);
    drawWeatherIcon(x + 8, 182, 2, wx.dCode[i], false, frameNo + i * 5);
    snprintf(buf, sizeof(buf), "%ld/%ld", lroundf(wx.dMax[i]), lroundf(wx.dMin[i]));
    drawText(buf, x + 46, 186, 2, C_TEXT);
    snprintf(buf, sizeof(buf), "%d%%", wx.dRain[i]);
    drawText(buf, x + 46, 202, 2, C_BLUE);
  }
}

// ================== TRANSITION (pixel dissolve) ==================
void drawTransitionMask() {
  const uint32_t DUR = 360;
  uint32_t el = millis() - transitionStart;
  if (el >= DUR) return;
  int prog = el * 100 / DUR;
  for (int ty = 0; ty < SCR_H / 20; ty++)
    for (int tx = 0; tx < SCR_W / 20; tx++)
      if ((int)(hash32(ty * 16 + tx + 99) % 100) >= prog)
        gfx->fillRect(tx * 20, ty * 20, 20, 20, C_BG);
}

// ================== WEATHER FETCH ==================
void applyUtcOffset(long sec);  // defined below, in LOCATION FROM IP ADDRESS

bool fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) return false;
  char url[420];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,relative_humidity_2m,apparent_temperature,is_day,weather_code,wind_speed_10m"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
           "&timezone=auto&forecast_days=4&wind_speed_unit=ms",
           latitude, longitude);

  WiFiClientSecure client;
  client.setInsecure();  // fine for public weather data
  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(client, url)) return false;
  int status = http.GET();
  if (status != 200) {
    Serial.printf("[weather] HTTP %d\n", status);
    http.end();
    return false;
  }
  String body = http.getString();
  http.end();

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, body);
  if (err) {
    Serial.printf("[weather] JSON error: %s\n", err.c_str());
    return false;
  }
  // Open-Meteo knows the local time zone for these coordinates, including summer
  // time, so this keeps the clock right when daylight saving starts or ends.
  if (doc["utc_offset_seconds"].is<long>()) {
    long off = doc["utc_offset_seconds"];
    if (off != utcOffset) applyUtcOffset(off);
  }
  JsonObject cur = doc["current"];
  wx.temp = cur["temperature_2m"] | 0.0f;
  wx.feels = cur["apparent_temperature"] | 0.0f;
  wx.humidity = cur["relative_humidity_2m"] | 0;
  wx.wind = cur["wind_speed_10m"] | 0.0f;
  wx.code = cur["weather_code"] | 0;
  wx.isDay = (cur["is_day"] | 1) == 1;
  JsonObject d = doc["daily"];
  for (int i = 0; i < 4; i++) {
    wx.dCode[i] = d["weather_code"][i] | 0;
    wx.dMax[i] = d["temperature_2m_max"][i] | 0.0f;
    wx.dMin[i] = d["temperature_2m_min"][i] | 0.0f;
    wx.dRain[i] = d["precipitation_probability_max"][i] | 0;
  }
  time_t now = time(nullptr);
  tm lt;
  localtime_r(&now, &lt);
  wx.updHour = lt.tm_hour;
  wx.updMin = lt.tm_min;
  wx.valid = true;
  Serial.printf("[weather] %.1fC code %d, hum %d%%\n", wx.temp, wx.code, wx.humidity);
  return true;
}

// ================== LOCATION FROM IP ADDRESS ==================
// Sets the clock's time zone from "seconds ahead of UTC".
void applyUtcOffset(long sec) {
  utcOffset = sec;
  long o = -sec;  // POSIX TZ strings count the other way round: UTC+9 is written "UTC-9"
  char sign = o < 0 ? '-' : '+';
  if (o < 0) o = -o;
  snprintf(tzString, sizeof(tzString), "UTC%c%ld:%02ld", sign, o / 3600, (o % 3600) / 60);
  setenv("TZ", tzString, 1);
  tzset();
  Serial.printf("[location] time zone %s\n", tzString);
}

// The pixel font only has A-Z, so turn e.g. "Zürich" into "ZURICH" and drop
// any other non-English letters.
void toPlainText(const char *in, char *out, size_t n) {
  // what U+00C0..U+00FF (À..ÿ) look like without their accents
  static const char LATIN1[] = "AAAAAAACEEEEIIIIDNOOOOO OUUUUYTSAAAAAAACEEEEIIIIDNOOOOO OUUUUYTY";
  size_t j = 0;
  for (const uint8_t *p = (const uint8_t *)in; *p && j + 1 < n; p++) {
    if (*p < 0x80) {
      out[j++] = *p;
    } else if (*p == 0xC3 && (p[1] & 0xC0) == 0x80) {
      out[j++] = LATIN1[p[1] & 0x3F];
      p++;
    } else if (*p >= 0xC0) {
      while ((p[1] & 0xC0) == 0x80) p++;  // skip the rest of this letter
    }
  }
  out[j] = 0;
}

void loadLocation() {
  Preferences prefs;
  if (prefs.begin("loc", true)) {  // false = nothing saved yet, keep the fallback
    strlcpy(cityName, prefs.getString("city", FALLBACK_CITY).c_str(), sizeof(cityName));
    latitude = prefs.getFloat("lat", FALLBACK_LAT);
    longitude = prefs.getFloat("lon", FALLBACK_LON);
    utcOffset = prefs.getLong("off", FALLBACK_UTC_OFFSET);
    prefs.end();
  }
  applyUtcOffset(utcOffset);
}

void saveLocation() {
  Preferences prefs;
  prefs.begin("loc", false);
  prefs.putString("city", cityName);
  prefs.putFloat("lat", latitude);
  prefs.putFloat("lon", longitude);
  prefs.putLong("off", utcOffset);
  prefs.end();
}

// Asks ip-api.com where this internet connection is. Free, no key needed.
// (Its free tier is plain http, which is fine: nothing private is sent.)
bool fetchLocation() {
  if (WiFi.status() != WL_CONNECTED) return false;
  WiFiClient client;
  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(client, "http://ip-api.com/json/?fields=status,city,lat,lon,offset")) return false;
  int status = http.GET();
  if (status != 200) {
    Serial.printf("[location] HTTP %d\n", status);
    http.end();
    return false;
  }
  String body = http.getString();
  http.end();

  JsonDocument doc;
  if (deserializeJson(doc, body) || strcmp(doc["status"] | "", "success") != 0) {
    Serial.println("[location] lookup failed");
    return false;
  }
  toPlainText(doc["city"] | "", cityName, sizeof(cityName));
  latitude = doc["lat"] | FALLBACK_LAT;
  longitude = doc["lon"] | FALLBACK_LON;
  applyUtcOffset(doc["offset"] | FALLBACK_UTC_OFFSET);
  locationOk = true;
  saveLocation();
  Serial.printf("[location] %s (%.2f, %.2f)\n", cityName, latitude, longitude);
  return true;
}

void maybeUpdateWeather() {
  uint32_t now = millis();
  uint32_t wait = wx.valid ? WEATHER_EVERY_MS : 60000;  // retry every minute until it works
  if (weatherEverTried && now - lastWeatherTry < wait) return;
  if (WiFi.status() != WL_CONNECTED) return;
  weatherEverTried = true;
  lastWeatherTry = now;
  if (!locationOk) fetchLocation();  // boot lookup failed: try again first
  fetchWeather();
}

// ================== BUTTON ==================
bool buttonDown = false;
uint32_t pressStart = 0;
void runSetupPortal(bool hadWifi);

void handleButton() {
  static bool lastReading = HIGH, stable = HIGH;
  static uint32_t lastChange = 0;
  bool r = digitalRead(BUTTON_PIN);
  if (r != lastReading) { lastReading = r; lastChange = millis(); }
  if (millis() - lastChange > 30 && r != stable) {
    stable = r;
    if (stable == LOW) {          // pressed
      buttonDown = true;
      pressStart = millis();
    } else if (buttonDown) {      // released: short press switches screens
      buttonDown = false;
      if (millis() - pressStart < 1000) {
        screenMode = (screenMode == SCREEN_CLOCK) ? SCREEN_WEATHER : SCREEN_CLOCK;
        screenSince = millis();
        transitionStart = millis();
      }
    }
  }
  if (buttonDown && millis() - pressStart >= LONG_PRESS_MS) runSetupPortal(true);  // long press
  if (AUTO_RETURN_MS && screenMode == SCREEN_WEATHER && millis() - screenSince > AUTO_RETURN_MS) {
    screenMode = SCREEN_CLOCK;
    transitionStart = millis();
  }
}

// shown while the button is held, so you know a long press is coming
void drawHoldOverlay() {
  if (!buttonDown) return;
  uint32_t held = millis() - pressStart;
  if (held < 1000) return;
  drawCard(50, 84, 220, 72, C_FRAME);
  drawCard(53, 87, 214, 66, C_BG);
  drawTextC("KEEP HOLDING FOR", SCR_W / 2, 98, 2, C_TEXT);
  drawTextC("WIFI SETUP", SCR_W / 2, 114, 2, C_ORANGE);
  int w = 180 * min(held, LONG_PRESS_MS) / LONG_PRESS_MS;
  gfx->fillRect(70, 136, 180, 6, C_CARD);
  gfx->fillRect(70, 136, w, 6, C_ORANGE);
}

// ================== BOOT SCREEN ==================
void renderBoot(const char *msg) {
  gfx->fillScreen(C_BG);
  drawFrameBorder();
  drawTextC("GOOD MORNING", SCR_W / 2, 16, 3, C_ORANGE);
  drawHerFrame(HER_MORNING, (SCR_W - 128) / 2, 42, 2);
  drawTextC(msg, SCR_W / 2, 182, 2, C_TEXT);
  for (int i = 0; i < 3; i++)
    gfx->fillRect(SCR_W / 2 - 13 + i * 10, 202, 6, 6, ((frameNo / 3) % 3) == (uint32_t)i ? C_GREEN : C_CARD);
  pushFrame();
  frameNo++;
}

// ================== SMART FLUSH (anti-flicker) ==================
// Instead of re-sending every row every frame, compare the new frame with the
// last one we sent and only push the horizontal strips that actually changed.
// The big clock digits now only get re-sent once a minute, so they stay rock solid.
uint16_t *sentFrame = nullptr;  // copy of what is currently on the glass (PSRAM)
const int BAND = 8;             // rows per strip

void pushFrame() {
  uint16_t *fb = gfx->getFramebuffer();
  if (!sentFrame) { gfx->flush(); return; }  // fallback: full push
  const size_t bandPx = SCR_W * BAND;
  int y = 0;
  while (y < SCR_H) {
    if (memcmp(fb + y * SCR_W, sentFrame + y * SCR_W, bandPx * 2) == 0) { y += BAND; continue; }
    int y2 = y + BAND;  // merge neighbouring changed strips into one transfer
    while (y2 < SCR_H && memcmp(fb + y2 * SCR_W, sentFrame + y2 * SCR_W, bandPx * 2) != 0) y2 += BAND;
    panel->draw16bitRGBBitmap(0, y, fb + y * SCR_W, SCR_W, y2 - y);
    memcpy(sentFrame + y * SCR_W, fb + y * SCR_W, (y2 - y) * SCR_W * 2);
    y = y2;
  }
}

// ================== WIFI SETUP PORTAL ==================
Preferences prefs;
String savedSsid, savedPass;
WebServer server(80);
DNSServer dns;
String networkOptions;  // <option> list of nearby networks for the web page
bool portalSaved = false;

void loadWifi() {
  prefs.begin("wifi", true);
  savedSsid = prefs.getString("ssid", "");
  savedPass = prefs.getString("pass", "");
  prefs.end();
}

void saveWifi(const String &ssid, const String &pass) {
  prefs.begin("wifi", false);
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  prefs.end();
}

String htmlEscape(const String &in) {
  String o;
  for (char c : in) {
    if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;";
    else if (c == '&') o += "&amp;";
    else o += c;
  }
  return o;
}

const char PAGE_HEAD[] = R"HTML(<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Clock WiFi setup</title>
<style>body{font-family:-apple-system,sans-serif;background:#111;color:#eee;max-width:420px;margin:auto;padding:20px}
h2{color:#ffb428}label{display:block;margin-top:14px}select,input,button{width:100%;padding:12px;margin-top:6px;
font-size:16px;border-radius:10px;border:1px solid #444;background:#222;color:#eee;box-sizing:border-box}
button{background:#3ce678;color:#000;border:none;font-weight:bold;margin-top:20px}small{color:#999}</style></head><body>)HTML";

void handleRoot() {
  String h = PAGE_HEAD;
  h += "<h2>&#9200; Clock WiFi setup</h2><form method='POST' action='/save'>";
  h += "<label>Choose your WiFi</label><select name='s'>" + networkOptions + "</select>";
  h += "<label><small>Not in the list? Type its name instead:</small></label>";
  h += "<input name='m' placeholder='WiFi name (optional)' autocapitalize='none'>";
  h += "<label>Password</label><input name='p' type='password' placeholder='WiFi password'>";
  h += "<button type='submit'>Save &amp; restart clock</button></form>";
  h += "<p><small>Tip: the clock only works with 2.4 GHz WiFi (not 5 GHz).</small></p></body></html>";
  server.send(200, "text/html", h);
}

void handleSave() {
  String ssid = server.arg("m");
  ssid.trim();
  if (ssid.isEmpty()) ssid = server.arg("s");
  String pass = server.arg("p");
  if (ssid.isEmpty()) {
    server.send(400, "text/html", String(PAGE_HEAD) + "<h2>Please choose a network</h2><a href='/'>Back</a></body></html>");
    return;
  }
  saveWifi(ssid, pass);
  server.send(200, "text/html", String(PAGE_HEAD) + "<h2>Saved! &#10024;</h2><p>The clock is restarting and will join <b>" +
                                    htmlEscape(ssid) + "</b>.</p><p>You can switch your phone back to your normal WiFi.</p></body></html>");
  portalSaved = true;
}

// any other address (phones probe e.g. /generate_204 or /hotspot-detect.html) -> our page.
// This redirect is what makes the setup page pop up by itself.
void handleRedirect() {
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}

void renderPortalScreen(const char *status) {
  gfx->fillScreen(C_BG);
  drawFrameBorder();
  gfx->fillRect(ART_X - 3, ART_Y - 3, 134, 134, C_FRAME);
  drawHerFrame(HER_EVENING, ART_X, ART_Y, 2);
  drawTextC("WIFI SETUP", ART_X + 64, 14, 2, C_ORANGE);
  drawTextC(status ? status : "WAITING...", ART_X + 64, 196, 2, status ? C_GREEN : C_PINK);
  drawDottedV(DIVIDER_X, 14, SCR_H - 14);
  if (status) return;
  drawText("1. ON YOUR PHONE", RCOL_X, 20, 2, C_DIM);
  drawText("JOIN WIFI:", RCOL_X, 36, 2, C_DIM);
  drawText(SETUP_AP_NAME, RCOL_X, 54, 2, C_PINK);
  drawText("2. A PAGE OPENS", RCOL_X, 84, 2, C_DIM);
  drawText("OR GO TO", RCOL_X, 100, 2, C_DIM);
  drawText("192.168.4.1", RCOL_X, 118, 2, C_PINK);
  drawText("3. PICK YOUR", RCOL_X, 148, 2, C_DIM);
  drawText("WIFI + PASSWORD", RCOL_X, 164, 2, C_DIM);
  drawText("4. SAVE!", RCOL_X, 194, 2, C_GREEN);
}

// Runs the setup portal until WiFi is saved, then restarts. Never returns.
void runSetupPortal(bool hadWifi) {
  Serial.println("Starting WiFi setup portal");
  buttonDown = false;
  renderPortalScreen("SCANNING...");
  pushFrame();
  WiFi.disconnect(true);
  delay(200);
  WiFi.mode(WIFI_AP_STA);

  int n = WiFi.scanNetworks();  // list nearby networks for the page
  networkOptions = "";
  for (int i = 0; i < n; i++) {
    String name = WiFi.SSID(i);
    if (name.isEmpty()) continue;
    String esc = htmlEscape(name);
    if (networkOptions.indexOf("value=\"" + esc + "\"") >= 0) continue;  // skip duplicates
    networkOptions += "<option value=\"" + esc + "\"" + (name == savedSsid ? " selected" : "") + ">" + esc +
                      (WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? " (open)" : "") + "</option>";
  }
  WiFi.scanDelete();
  if (networkOptions.isEmpty()) networkOptions = "<option value=''>No networks found - type the name below</option>";

  WiFi.softAP(SETUP_AP_NAME);
  delay(300);
  dns.start(53, "*", WiFi.softAPIP());  // answer every web address with the clock's own IP
  server.on("/", HTTP_GET, handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.onNotFound(handleRedirect);
  server.begin();
  Serial.print("Setup page at http://");
  Serial.println(WiFi.softAPIP());

  uint32_t start = millis(), savedAt = 0;
  while (true) {
    dns.processNextRequest();
    server.handleClient();
    if (portalSaved && !savedAt) savedAt = millis();
    if (savedAt && millis() - savedAt > 2500) ESP.restart();                   // let the page load, then reboot
    if (hadWifi && !portalSaved && millis() - start > PORTAL_TIMEOUT_MS) ESP.restart();  // e.g. router was just slow to boot
    if (millis() - lastFrameMs >= FRAME_MS) {
      lastFrameMs = millis();
      frameNo++;
      renderPortalScreen(portalSaved ? "SAVED! RESTART" : nullptr);
      pushFrame();
    }
    delay(2);
  }
}

// ================== SETUP / LOOP ==================
void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  if (!gfx->begin(SPI_SPEED)) {
    Serial.println("Display/frame buffer init FAILED. Is Tools > PSRAM set to 'OPI PSRAM'?");
    while (true) delay(1000);
  }
  sentFrame = (uint16_t *)ps_malloc(SCR_W * SCR_H * 2);
  if (sentFrame) memset(sentFrame, 0xA5, SCR_W * SCR_H * 2);  // force the first full push

  loadWifi();
  loadLocation();  // last place found (or the fallback) until the lookup below answers
  bool heldAtBoot = digitalRead(BUTTON_PIN) == LOW;  // button held while plugging in = setup
  if (savedSsid.isEmpty() || heldAtBoot) runSetupPortal(!savedSsid.isEmpty());

  WiFi.mode(WIFI_STA);
  WiFi.begin(savedSsid.c_str(), savedPass.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    renderBoot("CONNECTING WIFI");
    delay(60);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi OK, IP: ");
    Serial.println(WiFi.localIP());
    renderBoot("FINDING LOCATION");
    fetchLocation();
    configTzTime(tzString, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
    start = millis();
    while (time(nullptr) < 1700000000 && millis() - start < 10000) {
      renderBoot("SYNCING TIME");
      delay(60);
    }
    renderBoot("GETTING WEATHER");
    weatherEverTried = true;
    lastWeatherTry = millis();
    fetchWeather();
  } else {
    Serial.println("WiFi failed - opening setup portal");
    for (int i = 0; i < 30; i++) { renderBoot("WIFI NOT FOUND"); delay(60); }
    runSetupPortal(true);
  }
  transitionStart = millis();
}

void loop() {
  handleButton();
  maybeUpdateWeather();

  if (millis() - lastFrameMs < FRAME_MS) return;
  lastFrameMs = millis();
  frameNo++;

  time_t now = time(nullptr);
  tm t;
  localtime_r(&now, &t);
  bool timeOk = now > 1700000000;

  if (screenMode == SCREEN_CLOCK) renderClock(t, timeOk);
  else renderWeather(t);
  drawTransitionMask();
  drawHoldOverlay();
  pushFrame();
}
