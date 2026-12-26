// ESP32 "iOS-like" firmware for ESP32-2432S028 (Cheap Yellow Display)
#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <Preferences.h>
#include <WiFi.h>
#include <time.h>
#include <math.h>
#include <vector>
#include <SD.h>
#include <Update.h>
#include <TJpg_Decoder.h>

// Russian font 8x16 (compressed)
static const char RUF_B64[] =
  "AAAAAAAAAAAAAAAAAAAAAAAAAAgICAgICAgACAgAAAAAIiIiIgAAAAAAAAAAAAAAAAAAEhISfiQkfkhISAAAAAAAAA"
  "g+SUg4DglJPggAAAAAAAAxSko0CAgWKSlGAAAAAAAAHCIiFBgpRUJGOQAAAAAICAgIAAAAAAAAAAAAAAAAAAQICBAQ"
  "EBAQEAgIBAAAAAAgEBAICAgICAgQECAAAAAAAAAACEkqHCpJCAAAAAAAAAAAAAgICH8ICAgAAAAAAAAAAAAAAAAAAA"
  "AYCAgQAAAAAAAAAAAAPAAAAAAAAAAAAAAAAAAAAAAAABgYAAAAAAAAAgIECAgQECBAQAAAAAAAABgkQkZKUmJCJBgA"
  "AAAAAAAIGCgICAgICAg+AAAAAAAAPEJCAgwQIEBAfgAAAAAAADxCQgIcAgJCQjwAAAAAAAAEDBQkRER+BAQEAAAAAA"
  "AAfkBAQHwCAgJCPAAAAAAAABwgQEB8QkJCQjwAAAAAAAB+AgIEBAQICAgIAAAAAAAAPEJCQjxCQkJCPAAAAAAAADxC"
  "QkI+AgICBDgAAAAAAAAAABgYAAAAGBgAAAAAAAAAAAAYGAAAABgICBAAAAAAAAACBAgQIBAIBAIAAAAAAAAAAAB+AA"
  "AAfgAAAAAAAAAAAEAgEAgECBAgQAAAAAAAADxCQgIECAgACAgAAAAAAAAcIkpWUlJSTiAeAAAAAAAAGCQkQkJ+QkJC"
  "QgAAAAAAAHxCQkJ8QkJCQnwAAAAAAAA8QkJAQEBAQkI8AAAAAAAAeERCQkJCQkJEeAAAAAAAAH5AQEB8QEBAQH4AAA"
  "AAAAB+QEBAfEBAQEBAAAAAAAAAPEJCQEBOQkJGOgAAAAAAAEJCQkJ+QkJCQkIAAAAAAAA+CAgICAgICAg+AAAAAAAA"
  "HwQEBAQEBEREOAAAAAAAAEJESFBgYFBIREIAAAAAAABAQEBAQEBAQEB+AAAAAAAAQkJmZlpaQkJCQgAAAAAAAEJiYl"
  "JSSkpGRkIAAAAAAAA8QkJCQkJCQkI8AAAAAAAAfEJCQnxAQEBAQAAAAAAAADxCQkJCQkJaZjwDAAAAAAB8QkJCfEhE"
  "REJCAAAAAAAAPEJCQDAMAkJCPAAAAAAAAH8ICAgICAgICAgAAAAAAABCQkJCQkJCQkI8AAAAAAAAQUFBIiIiFBQICA"
  "AAAAAAAEJCQkJaWmZmQkIAAAAAAABCQiQkGBgkJEJCAAAAAAAAQUEiIhQICAgICAAAAAAAAH4CAgQIECBAQH4AAAAA"
  "AA4ICAgICAgICAgIDgAAAAAAQEAgEBAICAQCAgAAAAAAcBAQEBAQEBAQEBBwAAAAGCRCAAAAAAAAAAAAAAAAAAAAAA"
  "AAAAAAAAAAAH8AACAQCAAAAAAAAAAAAAAAAAAAAAAAADxCAj5CQkY6AAAAAABAQEBcYkJCQkJiXAAAAAAAAAAAPEJA"
  "QEBAQjwAAAAAAAICAjpGQkJCQkY6AAAAAAAAAAA8QkJ+QEBCPAAAAAAADBAQEHwQEBAQEBAAAAAAAAAAAjpEREQ4ID"
  "xCQjwAAABAQEBcYkJCQkJCQgAAAAAACAgAGAgICAgICD4AAAAAAAQEAAwEBAQEBAQESDAAAABAQEBESFBgUEhEQgAA"
  "AAAAGAgICAgICAgICD4AAAAAAAAAAHZJSUlJSUlJAAAAAAAAAABcYkJCQkJCQgAAAAAAAAAAPEJCQkJCQjwAAAAAAA"
  "AAAFxiQkJCQmJcQEAAAAAAAAA6RkJCQkJGOgICAAAAAAAAXGJCQEBAQEAAAAAAAAAAADxCQDAMAkI8AAAAAAAAEBAQ"
  "fBAQEBAQDAAAAAAAAAAAQkJCQkJCRjoAAAAAAAAAAEJCQiQkJBgYAAAAAAAAAABBSUlJSUlJNgAAAAAAAAAAQkIkGB"
  "gkQkIAAAAAAAAAAEJCQkJCJhoCAjwAAAAAAAB+AgQIECBAfgAAAAAADBAQCAgQIBAICBAQDAAACAgICAgICAgICAgI"
  "CAgAAAAwCAgQEAgECBAQCAgwAAAAMUlGAAAAAAAAAAAAAAAAAAAYJCRCQn5CQkJCAAAAAAAAfEBAQHxCQkJCfAAAAA"
  "AAAHxCQkJ8QkJCQnwAAAAAAAB+QEBAQEBAQEBAAAAAAAAADhISEiIiIkJC/4GBAAAAAH5AQEB8QEBAQH4AAAAAAABJ"
  "SSoqHBwqKklJAAAAAAAAPEICAjwEAgJCPAAAAAAAAEJGRkpKUlJiYkIAAAAkGABCRkZKSlJSYmJCAAAAAAAARkhIUF"
  "BgUEhEQgAAAAAAAB4SEhISEhIiIkIAAAAAAABCQmZmWlpCQkJCAAAAAAAAQkJCQn5CQkJCQgAAAAAAADxCQkJCQkJC"
  "QjwAAAAAAAB+QkJCQkJCQkJCAAAAAAAAfEJCQnxAQEBAQAAAAAAAADxCQkBAQEBCQjwAAAAAAAB/CAgICAgICAgIAA"
  "AAAAAAQUEiIhQUCAgQMAAAAAAACD5JSUlJST4ICAgAAAAAAABCQiQkGBgkJEJCAAAAAAAAQkJCQkJCQkJCfwEBAAAA"
  "AEJCQkJCRjoCAgIAAAAAAABJSUlJSUlJSUl/AAAAAAAAkpKSkpKSkpKS/wEBAAAAAHAQEBAeERERER4AAAAAAABCQk"
  "JCckpKSkpyAAAAAAAAQEBAQHxCQkJCfAAAAAAAADhEAgI+AgICRDgAAAAAAABMUlJSclJSUlJMAAAAAAAAPkJCQj4S"
  "IiJCQgAAAAAAAAAAPEICPkJCRjoAAAAAAhwgQHxCQkJCQkI8AAAAAAAAAAB8QkJ8QkJCfAAAAAAAAAAAfkBAQEBAQE"
  "AAAAAAAAAAAB4SIiJCQkJ/QQAAAAAAAAA8QkJ+QEBCPAAAAAAAAAAASUkqHBwqSUkAAAAAAAAAADxCAjwEAkI8AAAA"
  "AAAAAABGRkpKUlJiYgAAAAAkGAAARkZKSlJSYmIAAAAAAAAAAEZIUGBQSERCAAAAAAAAAAAeEhISEiIiQgAAAAAAAA"
  "AAQmZmWlpCQkIAAAAAAAAAAEJCQn5CQkJCAAAAAAAAAAA8QkJCQkJCPAAAAAAAAAAAfkJCQkJCQkIAAAAAAAAAAFxi"
  "QkJCQmJcQEAAAAAAAAA8QkBAQEBCPAAAAAAAAAAAfwgICAgICAgAAAAAAAAAAEJCJCQYGBAQIGAAAAAICAg+SUlJSU"
  "lJPggIAAAAAAAAQkIkGBgkQkIAAAAAAAAAAEJCQkJCQkJ/AQEAAAAAAABCQkJCRjoCAgAAAAAAAAAASUlJSUlJSX8A"
  "AAAAAAAAAJKSkpKSkpL/AQEAAAAAAABwEBAeERERHgAAAAAAAAAAQkJCckpKSnIAAAAAAAAAAEBAQHxCQkJ8AAAAAA"
  "AAAAA4RAI+AgJEOAAAAAAAAAAATFJSclJSUkwAAAAAAAAAAD5CQkI+EiJCAAAAJAAAfkBAQHxAQEBAfgAAAAAkJAAA"
  "PEJCfkBAQjwAAAAAAAAAAABCJBgkQgAAAAAAAAAAAAAYAAB+AAAYAAAAAAAAAAAAAAAAfgAAAAAAAAAAAAAAAAAIBP"
  "4ECAAAAAAAAAAAAABgGAYYYAB+AAAAAAAAAAAABhhgGAYAfgAAAAAAAAAAEhIkJEgkJBISAAAAAAAAAEhIJCQSJCRI"
  "SAAAAAAAAAAAADh8fHw4AAAAAAA=";
static uint8_t RUF[170][16];
void ruInit() {
  int acc = 0, bits = 0, n = 0;
  for (const char* p = RUF_B64; *p && *p != '='; p++) {
    char c = *p; int v = (c >= 'A' && c <= 'Z') ? c - 'A' : (c >= 'a' && c <= 'z') ? c - 'a' + 26 : (c >= '0' && c <= '9') ? c - '0' + 52 : c == '+' ? 62 : 63;
    acc = (acc << 6) | v; bits += 6;
    if (bits >= 8) { bits -= 8; if (n < 170 * 16) RUF[n / 16][n % 16] = (acc >> bits) & 0xFF; n++; }
  }
}


TFT_eSPI tft;
TFT_eSprite spr = TFT_eSprite(&tft);
SPIClass tspi(VSPI);
XPT2046_Touchscreen ts(33, 36);
Preferences prefs;

// ---------------------------------------------------------------- colors
static inline uint16_t rgb(int r, int g, int b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | ((b & 0xFF) >> 3);
}
static uint16_t mixc(uint16_t c, int pct) {  // lighten towards white
  int r = ((c >> 11) & 31) * 255 / 31, g = ((c >> 5) & 63) * 255 / 63, b = (c & 31) * 255 / 31;
  r += (255 - r) * pct / 100; g += (255 - g) * pct / 100; b += (255 - b) * pct / 100;
  return rgb(r, g, b);
}
static const uint16_t cBlue = rgb(10, 132, 255), cGreen = rgb(48, 209, 88), cRed = rgb(255, 69, 58),
                      cOrange = rgb(255, 149, 0), cGray = rgb(142, 142, 147), cDark2 = rgb(28, 28, 30),
                      cDark3 = rgb(58, 58, 62), cPurple = rgb(88, 86, 214), cKey = rgb(84, 84, 88),
                      cWhite = 0xFFFF, cBlack = 0x0000;

// ---------------------------------------------------------------- ids
enum Screen {
  S_BOOT, S_LOCK, S_PIN, S_PAT, S_HOME, S_CALC, S_CLOCK, S_SETT, S_WIFI, S_KB, S_PASSCODE,
  S_STORE, S_PAINT, S_CUBE, S_MC, S_HELP, S_HRES, S_HTHEORY, S_FLAPPY, S_MAGISK, S_MGMOD, S_MGSU, S_MGCUST, S_FILES, S_PKG, S_VIDEO, S_DUMMY, S_DRAWER, S_TWRP, S_TWFW, S_RECOVERY
};
Screen scr = S_BOOT;

enum { A_CALC = 1, A_CLOCK, A_SETT, A_STORE, A_MC, A_CUBE, A_PAINT, A_HELP, A_FLAPPY, A_MAGISK, A_CAM, A_NOTES, A_WEATHER, A_MUSIC, A_FILES, A_PKG, A_VIDEO };
enum {
  B_BACK = 19,
  CK = 20,
  W_RESET = 40, W_LAP, W_GO,
  ST_WIFI = 50, ST_PASS, ST_SLIDER, ST_HP, ST_MP, ST_TZM, ST_TZP,
  WF_SCAN = 60, WF_UP, WF_DOWN, WF_OTHER, WF_DISC, WF_NET = 70,
  K_KEY = 100, K_SHIFT = 140, K_DEL, K_SPACE, K_NUM, K_OK, K_EYE, K_CANCEL,
  P_DIG = 150, P_DEL = 160, P_CANCEL,
  PC_OFF = 170, PC_PIN, PC_PIN6, PC_PASS, PC_PAT, PC_PAT4,
  GET0 = 180,
  PT_CLEAR = 190, PT_SMALL, PT_BIG, PT_COL = 200,
  MC_L = 210, MC_F, MC_R, MC_J, MC_PL, MC_B, MC_X, MC_SLOT = 220,
  H_KEY = 240, H_BACK = 260, H_UP, H_DN, H_TOPIC = 270,
  SH_WIFI = 290, SH_LOCK, SH_HOME, SH_SLIDER, R_REBOOT = 300, R_CAL, R_PASS, R_RESET, R_MAGISK,
  HQ_WIFI = 330, HQ_LOCK, HQ_SLEEP, HQ_LIGHT, HQ_SEARCH, DR_SEARCH, MG_MOD = 340
};
enum { MG_INS = 360, MG_GO = 370, SU_T = 375, CU_WP = 380, CU_CC = 384, LK_FP = 388, R_TWRP = 389,
       FM_ITEM = 400, FM_UP = 410, FM_DN, TW_FW = 420, TW_PRO, TW_WIPE, TW_REBOOT, TF_ITEM = 430, PK_RUN = 440, PK_ITEM = 441, VD_ITEM = 450 };

// ---------------------------------------------------------------- state
struct Cal { int sw, u0, u1, v0, v2; } cal;
bool calOk = false;
int bright = 200;
uint8_t installed = 0;            // bit0 Minecraft, bit1 Cube, bit2 Paint, bit3 Helper
uint8_t lockType = 0;             // 0 none, 1 PIN, 2 pattern
uint32_t lockHash = 0;
int8_t tzH = 3;
bool ntpOk = false, ntpStarted = false;
uint32_t baseSec = 9 * 3600 + 41 * 60, ntpChk = 0;
int curApp = 0, lastMin = -1;
uint32_t toastUntil = 0;
String wSsid = "", wPass = "";
bool shade = false, resetArmed = false; int pinLen = 4; String pwFirst = "";
bool magisk = false, asleep = false, btnWas = false; uint8_t mods = 0; int dummyApp = A_CAM, patGrid = 3, fbBest = 0;
String drFilter = ""; int drRow = 0;
bool pro = false, twrp = false; uint8_t minst = 0, suMask = 0, wpv = 0, lcol = 0;
const int SH_H = 200;
void calibrate();
void drawScreen();

// ---------------------------------------------------------------- buttons
struct Btn { int16_t x, y, w, h, id; uint16_t col, fg; const char* lbl; uint8_t font, ru, r, kind; };
Btn btns[64];
int nb = 0;
void clearBtns() { nb = 0; }
int addBtn(int x, int y, int w, int h, int id, const char* lbl, uint16_t col, uint8_t font = 2,
           uint16_t fg = 0xFFFF, uint8_t r = 8, uint8_t kind = 0, uint8_t ru = 0) {
  if (nb >= 64) return -1;
  Btn& b = btns[nb];
  b.x = x; b.y = y; b.w = w; b.h = h; b.id = id; b.col = col; b.fg = fg; b.lbl = lbl;
  b.font = font; b.ru = ru; b.r = r; b.kind = kind;
  return nb++;
}
int hitBtn(int x, int y) {
  int best = -1, bd = 1 << 30;
  for (int i = 0; i < nb; i++) {
    Btn& b = btns[i];
    if (x >= b.x - 2 && x < b.x + b.w + 2 && y >= b.y - 2 && y < b.y + b.h + 2) {
      int dx = x - (b.x + b.w / 2), dy = y - (b.y + b.h / 2);
      int d = dx * dx + dy * dy;
      if (d < bd) { bd = d; best = i; }
    }
  }
  return best;
}

// ---------------------------------------------------------------- Russian bitmap font
int ruIndex(uint32_t cp) {
  if (cp >= 0x20 && cp <= 0x7E) return cp - 0x20;
  if (cp >= 0x410 && cp <= 0x44F) return 95 + (cp - 0x410);
  if (cp == 0x401) return 159;
  if (cp == 0x451) return 160;
  static const uint16_t EX[] = {0xD7, 0xF7, 0x2212, 0x2192, 0x2265, 0x2264, 0xAB, 0xBB, 0x2022};
  for (int i = 0; i < 9; i++) if (EX[i] == cp) return 161 + i;
  return 31;  // '?'
}
uint32_t nextCp(const char*& p) {
  uint8_t c = (uint8_t)*p++;
  if (c < 0x80) return c;
  if ((c & 0xE0) == 0xC0) { uint32_t r = ((c & 0x1F) << 6) | (*p++ & 0x3F); return r; }
  if ((c & 0xF0) == 0xE0) { uint32_t r = ((c & 0x0F) << 12); r |= ((*p++ & 0x3F) << 6); r |= (*p++ & 0x3F); return r; }
  return '?';
}
int ruLen(const char* s) { int n = 0; while (*s) { nextCp(s); n++; } return n; }
void ruChar(uint32_t cp, int x, int y, uint16_t col, int sc) {
  int i = ruIndex(cp);
  for (int r = 0; r < 16; r++) {
    uint8_t b = RUF[i][r];
    int c = 0;
    while (c < 8) {
      if (b & (0x80 >> c)) {
        int s = c;
        while (c < 8 && (b & (0x80 >> c))) c++;
        tft.fillRect(x + s * sc, y + r * sc, (c - s) * sc, sc, col);
      } else c++;
    }
  }
}
void ruDraw(const char* s, int x, int y, uint16_t col, int sc = 1) {
  while (*s) { uint32_t cp = nextCp(s); ruChar(cp, x, y, col, sc); x += 8 * sc; }
}
void ruCenter(const char* s, int cx, int cy, uint16_t col, int sc = 1) {
  ruDraw(s, cx - ruLen(s) * 4 * sc, cy - 8 * sc, col, sc);
}

// ---------------------------------------------------------------- time
uint32_t nowSec() {
  if (ntpOk) { long t = ((long)time(nullptr) + (long)tzH * 3600L) % 86400L; if (t < 0) t += 86400L; return (uint32_t)t; }
  return (baseSec + millis() / 1000) % 86400;
}
void adjustTime(long delta) { long b = ((long)nowSec() + delta - (long)(millis() / 1000)) % 86400L; if (b < 0) b += 86400L; baseSec = (uint32_t)b; }
String hhmm() {
  uint32_t s = nowSec(); char b[8];
  snprintf(b, sizeof(b), "%d:%02d", (int)(s / 3600), (int)((s / 60) % 60));
  return String(b);
}

String dateStr() {
  if (!ntpOk) return String("");
  time_t t = time(nullptr) + (long)tzH * 3600L; struct tm* m = gmtime(&t);
  static const char* wd[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  static const char* mo[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  char b[24]; snprintf(b, sizeof(b), "%s, %s %d", wd[m->tm_wday], mo[m->tm_mon], m->tm_mday);
  return String(b);
}
void toggleWifi() {
  if (WiFi.getMode() != WIFI_OFF) { WiFi.disconnect(true); WiFi.mode(WIFI_OFF); }
  else { WiFi.mode(WIFI_STA); if (wSsid.length()) { if (wPass.length()) WiFi.begin(wSsid.c_str(), wPass.c_str()); else WiFi.begin(wSsid.c_str()); } }
}
// ---------------------------------------------------------------- drawing helpers
void txt(const char* s, int x, int y, int f, uint16_t fg, uint8_t datum = MC_DATUM) {
  tft.setTextDatum(datum); tft.setTextColor(fg); tft.drawString(s, x, y, f);
}
void thickLine(int x0, int y0, int x1, int y1, uint16_t c) {
  for (int d = -1; d <= 1; d++) { tft.drawLine(x0 + d, y0, x1 + d, y1, c); tft.drawLine(x0, y0 + d, x1, y1 + d, c); }
}
uint16_t wpCol(int y) {
  int v = (mods & 16) ? wpv : 0;
  if (v == 1) return rgb(255 - y * 135 / 320, 110 - y * 70 / 320, 60 + y * 50 / 320);
  if (v == 2) return rgb(20 - y * 10 / 320, 120 - y * 70 / 320, 100 - y * 40 / 320);
  if (v == 3) return rgb(10 + y * 30 / 320, 10 + y * 10 / 320, 30 + y * 40 / 320);
  return rgb(40 + y * 150 / 320, 40 + y * 40 / 320, 150 - y * 40 / 320);
}
uint16_t lockClockCol() {
  if (!(mods & 16)) return 0xFFFF;
  switch (lcol) { case 1: return rgb(255, 214, 10); case 2: return rgb(90, 220, 250); case 3: return rgb(255, 120, 190); default: return 0xFFFF; }
}
void wallpaperRegion(int y0, int y1, int dy = 0) {
  for (int y = y0; y < y1; y += 4) tft.fillRect(0, y + dy, 240, 4, wpCol(y));
}
void wallpaper(int dy = 0) { wallpaperRegion(0, 320, dy); }

void paintBtn(int i, bool pressed) {
  Btn& b = btns[i];
  if (b.kind == 1) { if (pressed) tft.drawRoundRect(b.x, b.y, b.w, b.h, 8, 0xFFFF); return; }
  uint16_t c = pressed ? mixc(b.col, 35) : b.col;
  if (b.r == 255) tft.fillCircle(b.x + b.w / 2, b.y + b.h / 2, (b.w < b.h ? b.w : b.h) / 2, c);
  else tft.fillRoundRect(b.x, b.y, b.w, b.h, b.r, c);
  if (b.lbl) {
    if (b.ru) ruCenter(b.lbl, b.x + b.w / 2, b.y + b.h / 2, b.fg, b.ru);
    else { tft.setTextDatum(MC_DATUM); tft.setTextColor(b.fg, c); tft.drawString(b.lbl, b.x + b.w / 2, b.y + b.h / 2, b.font); }
  }
}
void drawBtn(int x, int y, int w, int h, int id, const char* lbl, uint16_t col, uint8_t font = 2,
             uint16_t fg = 0xFFFF, uint8_t r = 8, uint8_t ru = 0) {
  int i = addBtn(x, y, w, h, id, lbl, col, font, fg, r, 0, ru);
  if (i >= 0) paintBtn(i, false);
}
void statusBar() {
  txt(hhmm().c_str(), 12, 12, 2, 0xFFFF, ML_DATUM);
  tft.drawRoundRect(204, 6, 24, 12, 3, 0xFFFF); tft.fillRoundRect(206, 8, 20, 8, 1, cGreen);
  tft.fillRect(229, 10, 2, 4, 0xFFFF);
  if (WiFi.status() == WL_CONNECTED) {
    int rs = WiFi.RSSI(), bars = rs > -55 ? 4 : rs > -67 ? 3 : rs > -78 ? 2 : 1;
    for (int i = 0; i < 4; i++) { int h = 3 + i * 3; tft.fillRect(176 + i * 5, 18 - h, 3, h, i < bars ? 0xFFFF : rgb(100, 100, 110)); }
  }
  if (lockType) { tft.drawRoundRect(158, 4, 7, 8, 3, 0xFFFF); tft.fillRect(156, 9, 11, 9, 0xFFFF); }
}
void homeBar() { tft.fillRoundRect(80, 310, 80, 4, 2, 0xFFFF); }
void screenTitle(const char* t) { tft.fillScreen(cBlack); statusBar(); txt(t, 120, 38, 4, 0xFFFF); homeBar(); }
void backBtn() {
  txt("< Back", 10, 38, 2, cBlue, ML_DATUM);
  addBtn(4, 26, 70, 24, B_BACK, NULL, 0, 2, 0, 8, 1);
}
void toast(const String& m) {
  int w = m.length() * 9 + 28; if (w > 230) w = 230;
  int x = (240 - w) / 2;
  tft.fillRoundRect(x, 268, w, 28, 14, rgb(70, 70, 74));
  txt(m.c_str(), 120, 282, 2, 0xFFFF);
  toastUntil = millis() + 1600;
}

// ---------------------------------------------------------------- icons
const char* appName(int a) {
  switch (a) { case A_CALC: return "Calculator"; case A_CLOCK: return "Stopwatch"; case A_SETT: return "Settings";
    case A_STORE: return "App Store"; case A_MC: return "Minecraft"; case A_CUBE: return "3D Cube";
    case A_PAINT: return "Paint"; case A_FLAPPY: return "Flappy"; case A_MAGISK: return pro ? "Magisk Pro" : "Magisk";
    case A_CAM: return "Camera"; case A_NOTES: return "Notes"; case A_WEATHER: return "Weather"; case A_MUSIC: return "Music"; case A_FILES: return "Files"; case A_PKG: return "Apps"; case A_VIDEO: return "Video";
    default: return "Helper"; }
}
uint16_t appCol(int a) {
  switch (a) { case A_CALC: return rgb(44, 44, 46); case A_CLOCK: return rgb(20, 20, 22); case A_SETT: return cGray;
    case A_STORE: return cBlue; case A_MC: return rgb(110, 180, 235); case A_CUBE: return cPurple;
    case A_PAINT: return rgb(245, 245, 247); case A_FLAPPY: return rgb(112, 197, 206); case A_MAGISK: return rgb(0, 137, 123);
    case A_CAM: return rgb(110, 110, 118); case A_NOTES: return rgb(255, 204, 0); case A_WEATHER: return rgb(50, 130, 230);
    case A_MUSIC: return rgb(255, 59, 92); case A_FILES: return rgb(255, 160, 0); case A_PKG: return rgb(175, 82, 222); case A_VIDEO: return rgb(235, 60, 60); default: return cGreen; }
}
void drawIcon(int a, int x, int y) {
  uint16_t bg = (mods & 1) ? rgb(20, 20, 22) : appCol(a);
  tft.fillRoundRect(x, y, 48, 48, 11, bg);
  if (mods & 1) tft.drawRoundRect(x, y, 48, 48, 11, appCol(a));
  switch (a) {
    case A_CALC: {
      uint16_t g = rgb(110, 110, 116);
      tft.fillCircle(x + 14, y + 14, 7, g); tft.fillCircle(x + 34, y + 14, 7, g);
      tft.fillCircle(x + 14, y + 34, 7, g); tft.fillCircle(x + 34, y + 34, 7, cOrange);
    } break;
    case A_CLOCK:
      tft.fillCircle(x + 24, y + 24, 19, 0xFFFF);
      tft.drawLine(x + 24, y + 24, x + 24, y + 10, 0); tft.drawLine(x + 25, y + 24, x + 25, y + 10, 0);
      tft.drawLine(x + 24, y + 24, x + 34, y + 29, cRed); tft.fillCircle(x + 24, y + 24, 2, 0);
      break;
    case A_SETT: {
      uint16_t l = rgb(225, 225, 230);
      for (int k = 0; k < 8; k++) {
        float an = k * 0.7853982f;
        tft.fillCircle(x + 24 + (int)(17 * cosf(an)), y + 24 + (int)(17 * sinf(an)), 3, l);
      }
      tft.fillCircle(x + 24, y + 24, 14, l); tft.fillCircle(x + 24, y + 24, 6, bg);
    } break;
    case A_STORE:
      thickLine(x + 24, y + 11, x + 14, y + 37, 0xFFFF); thickLine(x + 24, y + 11, x + 34, y + 37, 0xFFFF);
      thickLine(x + 18, y + 29, x + 30, y + 29, 0xFFFF);
      break;
    case A_MC:
      tft.fillTriangle(x + 24, y + 8, x + 40, y + 16, x + 24, y + 24, rgb(95, 159, 53));
      tft.fillTriangle(x + 24, y + 8, x + 8, y + 16, x + 24, y + 24, rgb(110, 175, 60));
      tft.fillTriangle(x + 8, y + 16, x + 24, y + 24, x + 24, y + 42, rgb(134, 96, 67));
      tft.fillTriangle(x + 8, y + 16, x + 8, y + 34, x + 24, y + 42, rgb(134, 96, 67));
      tft.fillTriangle(x + 24, y + 24, x + 40, y + 16, x + 40, y + 34, rgb(100, 70, 48));
      tft.fillTriangle(x + 24, y + 24, x + 24, y + 42, x + 40, y + 34, rgb(100, 70, 48));
      break;
    case A_CUBE:
      tft.drawRect(x + 10, y + 18, 20, 20, 0xFFFF); tft.drawRect(x + 18, y + 10, 20, 20, 0xFFFF);
      tft.drawLine(x + 10, y + 18, x + 18, y + 10, 0xFFFF); tft.drawLine(x + 30, y + 18, x + 38, y + 10, 0xFFFF);
      tft.drawLine(x + 10, y + 38, x + 18, y + 30, 0xFFFF); tft.drawLine(x + 30, y + 38, x + 38, y + 30, 0xFFFF);
      break;
    case A_PAINT:
      tft.fillCircle(x + 24, y + 24, 18, rgb(205, 170, 120));
      tft.fillCircle(x + 15, y + 19, 4, cRed); tft.fillCircle(x + 24, y + 13, 4, cOrange);
      tft.fillCircle(x + 33, y + 19, 4, cGreen); tft.fillCircle(x + 14, y + 30, 4, cBlue);
      tft.fillCircle(x + 31, y + 32, 5, bg);
      break;
    case A_VIDEO:
      tft.fillTriangle(x + 17, y + 11, x + 17, y + 37, x + 39, y + 24, 0xFFFF);
      break;
    case A_PKG:
      tft.fillRoundRect(x + 9, y + 9, 13, 13, 3, 0xFFFF); tft.fillRoundRect(x + 26, y + 9, 13, 13, 3, 0xFFFF);
      tft.fillRoundRect(x + 9, y + 26, 13, 13, 3, 0xFFFF); tft.fillCircle(x + 32, y + 32, 7, rgb(255, 204, 0));
      break;
    case A_FILES:
      tft.fillRoundRect(x + 8, y + 17, 32, 22, 4, 0xFFFF); tft.fillRoundRect(x + 8, y + 12, 15, 8, 3, 0xFFFF);
      break;
    case A_FLAPPY:
      tft.fillCircle(x + 22, y + 22, 11, rgb(255, 204, 0)); tft.fillCircle(x + 26, y + 19, 4, 0xFFFF); tft.fillCircle(x + 27, y + 19, 2, 0);
      tft.fillTriangle(x + 31, y + 23, x + 40, y + 26, x + 31, y + 30, cOrange); tft.fillRect(x + 4, y + 38, 8, 10, rgb(94, 190, 50));
      break;
    case A_MAGISK:
      thickLine(x + 13, y + 35, x + 13, y + 14, 0xFFFF); thickLine(x + 13, y + 14, x + 24, y + 26, 0xFFFF);
      thickLine(x + 24, y + 26, x + 35, y + 14, 0xFFFF); thickLine(x + 35, y + 14, x + 35, y + 35, 0xFFFF);
      break;
    case A_CAM:
      tft.fillRect(x + 8, y + 8, 12, 5, rgb(40, 40, 44)); tft.fillCircle(x + 24, y + 26, 14, rgb(40, 40, 44));
      tft.fillCircle(x + 24, y + 26, 9, rgb(70, 90, 140)); tft.fillCircle(x + 20, y + 22, 3, 0xFFFF);
      break;
    case A_NOTES:
      tft.fillRoundRect(x + 10, y + 8, 28, 32, 4, 0xFFFF);
      for (int k = 0; k < 4; k++) tft.drawFastHLine(x + 14, y + 16 + 6 * k, 20, rgb(200, 160, 0));
      break;
    case A_WEATHER:
      tft.fillCircle(x + 19, y + 19, 9, rgb(255, 204, 0)); tft.fillCircle(x + 26, y + 30, 8, 0xFFFF);
      tft.fillCircle(x + 36, y + 32, 6, 0xFFFF); tft.fillCircle(x + 17, y + 33, 6, 0xFFFF); tft.fillRect(x + 17, y + 33, 20, 6, 0xFFFF);
      break;
    case A_MUSIC:
      tft.fillCircle(x + 18, y + 35, 6, 0xFFFF); tft.fillCircle(x + 34, y + 31, 6, 0xFFFF);
      thickLine(x + 23, y + 35, x + 23, y + 13, 0xFFFF); thickLine(x + 39, y + 31, x + 39, y + 10, 0xFFFF); thickLine(x + 23, y + 13, x + 39, y + 10, 0xFFFF);
      break;
    default:
      txt("1", x + 24, y + 14, 2, 0xFFFF);
      thickLine(x + 13, y + 24, x + 35, y + 24, 0xFFFF);
      txt("2", x + 24, y + 35, 2, 0xFFFF);
  }
}

// ---------------------------------------------------------------- home
const int dockApps[4] = {A_CAM, A_NOTES, A_STORE, A_SETT};
int homeApps[8], nHome = 0, allApps[20], nAll = 0;
bool appAvail(int a) {
  if (a >= A_MC && a <= A_FLAPPY) return (installed >> (a - A_MC)) & 1;
  if (a == A_MAGISK) return magisk;
  return true;
}
bool inDock(int a) { for (int i = 0; i < 4; i++) if (dockApps[i] == a) return true; return false; }
void buildHome() {
  static const int base[17] = {A_CALC, A_CLOCK, A_FILES, A_PKG, A_VIDEO, A_SETT, A_STORE, A_MC, A_CUBE, A_PAINT, A_HELP, A_FLAPPY, A_MAGISK, A_CAM, A_NOTES, A_WEATHER, A_MUSIC};
  nAll = 0; nHome = 0;
  for (int i = 0; i < 17; i++) if (appAvail(base[i])) allApps[nAll++] = base[i];
  for (int i = 0; i < nAll; i++) if (!inDock(allApps[i]) && nHome < 8) homeApps[nHome++] = allApps[i];
}
void iconPos(int idx, int& x, int& y) { x = 12 + 57 * (idx % 4); y = 108 + 66 * (idx / 4); }
void dockPos(int i, int& x, int& y) { x = 12 + 57 * i; y = 250; }
void iconCenter(int app, int& cx, int& cy) {
  int x, y;
  for (int i = 0; i < 4; i++) if (dockApps[i] == app) { dockPos(i, x, y); cx = x + 24; cy = y + 24; return; }
  for (int i = 0; i < nHome; i++) if (homeApps[i] == app) { iconPos(i, x, y); cx = x + 24; cy = y + 24; return; }
  cx = 120; cy = 160;
}
void drawHome() {
  clearBtns(); wallpaper(); statusBar(); buildHome();
  uint16_t gl = mixc(wpCol(45), 28);
  const char* ql[4] = {"Wi-Fi", "Lock", "Sleep", "Light"};
  bool won = WiFi.getMode() != WIFI_OFF;
  for (int i = 0; i < 4; i++) {
    int x = 8 + 57 * i;
    tft.fillRoundRect(x, 28, 52, 34, 17, (i == 0 && won) ? cBlue : gl);
    txt(ql[i], x + 26, 45, 2, 0xFFFF);
    addBtn(x, 28, 52, 34, HQ_WIFI + i, NULL, 0, 2, 0, 17, 1);
  }
  tft.fillRoundRect(8, 70, 224, 28, 14, mixc(wpCol(84), 22));
  tft.drawCircle(26, 83, 5, 0xFFFF); tft.drawLine(30, 87, 34, 91, 0xFFFF);
  txt("Search", 120, 84, 2, mixc(wpCol(84), 85));
  addBtn(8, 70, 224, 28, HQ_SEARCH, NULL, 0, 2, 0, 14, 1);
  for (int i = 0; i < nHome; i++) {
    int x, y; iconPos(i, x, y);
    drawIcon(homeApps[i], x, y);
    if (!(mods & 2)) txt(appName(homeApps[i]), x + 24, y + 58, 1, 0xFFFF, TC_DATUM);
    addBtn(x - 3, y - 3, 54, 66, homeApps[i], NULL, 0, 2, 0, 8, 1);
  }
  tft.fillRoundRect(8, 244, 224, 60, 16, mixc(wpCol(274), 18));
  for (int i = 0; i < 4; i++) {
    int x, y; dockPos(i, x, y);
    drawIcon(dockApps[i], x, y);
    addBtn(x - 3, y - 3, 54, 54, dockApps[i], NULL, 0, 2, 0, 8, 1);
  }
  homeBar();
}
void flashlight() {
  tft.fillScreen(0xFFFF); ledcWrite(0, 255);
  pinMode(4, OUTPUT); pinMode(16, OUTPUT); pinMode(17, OUTPUT);
  digitalWrite(4, LOW); digitalWrite(16, LOW); digitalWrite(17, LOW);
  while (ts.touched()) delay(20);
  delay(200);
  while (!ts.touched() && digitalRead(0) != LOW) delay(20);
  while (ts.touched()) delay(20);
  digitalWrite(4, HIGH); digitalWrite(16, HIGH); digitalWrite(17, HIGH);
  ledcWrite(0, bright); drawScreen();
}
void zoomRect(int cx, int cy, float t, uint16_t col) {
  int x0 = (int)((cx - 24) * (1 - t)), y0 = (int)((cy - 24) * (1 - t));
  int x1 = (int)((cx + 24) + (240 - (cx + 24)) * t), y1 = (int)((cy + 24) + (320 - (cy + 24)) * t);
  tft.fillRoundRect(x0, y0, x1 - x0, y1 - y0, (int)(11 * (1 - t)), col);
}
void zoomOpen(int cx, int cy, uint16_t col) {
  for (int f = 1; f <= 6; f++) { float t = f / 6.0f; t = 1 - (1 - t) * (1 - t); zoomRect(cx, cy, t, col); }
}
void zoomClose(int app) {
  buildHome(); int cx, cy; iconCenter(app, cx, cy);
  for (int f = 5; f >= 1; f--) {
    float t = f / 6.0f; t = 1 - (1 - t) * (1 - t);
    drawHome(); zoomRect(cx, cy, t, appCol(app));
  }
}

// ---------------------------------------------------------------- lock screen
uint32_t hashStr(const String& s) {
  uint32_t h = 2166136261u;
  for (unsigned i = 0; i < s.length(); i++) { h ^= (uint8_t)s[i]; h *= 16777619u; }
  return h;
}
void drawFp(int dy) {
  for (int r = 6; r <= 22; r += 4) tft.drawCircle(120, 246 + dy, r, 0xFFFF);
  tft.fillCircle(120, 246 + dy, 3, 0xFFFF);
}
void drawLockBody(int dy) {
  wallpaper(dy);
  uint16_t cc = lockClockCol(); int dateY = 134;
  if (mods & 4) { ruCenter(hhmm().c_str(), 120, 96 + dy, cc, 4); dateY = 160; }
  else txt(hhmm().c_str(), 120, 92 + dy, 6, cc);
  { String d = dateStr(); if (d.length()) txt(d.c_str(), 120, dateY + dy, 2, 0xFFFF); }
  if (mods & 8) drawFp(dy);
  tft.fillRoundRect(80, 308 + dy, 80, 4, 2, 0xFFFF);
}
void drawLockHint(int v) { txt("Swipe up to unlock", 120, 280, 2, rgb(v, v, v)); }
void drawLock() {
  clearBtns(); drawLockBody(0); statusBar(); drawLockHint(230);
  if (mods & 8) addBtn(90, 214, 60, 64, LK_FP, NULL, 0, 2, 0, 12, 1);
}
void slideUnlock() {
  for (int f = 1; f <= 7; f++) {
    int off = 320 * f / 7;
    if (320 - off > 0) { tft.setViewport(0, 0, 240, 320 - off, false); drawLockBody(-off); tft.resetViewport(); }
    tft.setViewport(0, 320 - off, 240, off, false); drawHome(); tft.resetViewport();
  }
  scr = S_HOME; drawHome();
}

// PIN pad
String pinBuf = "", pinFirst = "";
int lockMode = 0;  // 0 unlock, 1 setup (first entry), 2 setup (confirm)
const char* lockTitle(bool pin) {
  if (lockMode == 0) return pin ? "Enter Passcode" : "Draw Pattern";
  if (lockMode == 1) return pin ? "New Passcode" : "New Pattern";
  return pin ? "Confirm Passcode" : "Draw Again";
}
void drawPinDots(int off, uint16_t col) {
  wallpaperRegion(56, 92);
  for (int i = 0; i < pinLen; i++) {
    int x = 120 - (pinLen - 1) * 12 + 24 * i + off;
    if (i < (int)pinBuf.length()) tft.fillCircle(x, 72, 7, col); else tft.drawCircle(x, 72, 7, col);
  }
}
void drawPin() {
  clearBtns(); wallpaper(); statusBar();
  txt(lockTitle(true), 120, 38, 4, 0xFFFF);
  drawPinDots(0, 0xFFFF);
  static const char* DL[10] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
  int cxs[3] = {52, 120, 188};
  for (int d = 1; d <= 9; d++) {
    int r = (d - 1) / 3, c = (d - 1) % 3, cy = 118 + 54 * r;
    drawBtn(cxs[c] - 24, cy - 24, 48, 48, P_DIG + d, DL[d], mixc(wpCol(cy), 28), 4, 0xFFFF, 255);
  }
  drawBtn(120 - 24, 280 - 24, 48, 48, P_DIG, "0", mixc(wpCol(280), 28), 4, 0xFFFF, 255);
  drawBtn(52 - 24, 280 - 24, 48, 48, P_CANCEL, "Cancel", wpCol(280), 2, 0xFFFF, 255);
  drawBtn(188 - 24, 280 - 24, 48, 48, P_DEL, "Delete", wpCol(280), 2, 0xFFFF, 255);
}
void shakeDots() {
  for (int i = 0; i < 6; i++) { drawPinDots((i & 1) ? 9 : -9, cRed); delay(45); }
  pinBuf = ""; drawPinDots(0, 0xFFFF);
}

// Pattern lock
int patSeq[16], patN = 0;
String patMsg = "";
void patCenter(int k, int& x, int& y) {
  if (patGrid == 4) { x = 48 + 48 * (k % 4); y = 96 + 48 * (k / 4); }
  else { x = 60 + 60 * (k % 3); y = 120 + 60 * (k / 3); }
}
void drawPatDots(uint16_t col) {
  wallpaperRegion(90, 290);
  for (int i = 1; i < patN; i++) {
    int x0, y0, x1, y1; patCenter(patSeq[i - 1], x0, y0); patCenter(patSeq[i], x1, y1);
    thickLine(x0, y0, x1, y1, col);
  }
  for (int k = 0; k < patGrid * patGrid; k++) {
    int x, y; patCenter(k, x, y);
    bool used = false; for (int i = 0; i < patN; i++) if (patSeq[i] == k) used = true;
    tft.drawCircle(x, y, 12, col); tft.drawCircle(x, y, 11, col);
    if (used) tft.fillCircle(x, y, 7, col); else tft.fillCircle(x, y, 3, col);
  }
}
void drawPatMsg() {
  wallpaperRegion(56, 90);
  if (patMsg.length()) txt(patMsg.c_str(), 120, 72, 2, 0xFFFF);
}
void drawPat() {
  clearBtns(); wallpaper(); statusBar();
  txt(lockTitle(false), 120, 38, 4, 0xFFFF);
  drawPatMsg(); drawPatDots(0xFFFF);
  drawBtn(80, 284, 80, 24, P_CANCEL, "Cancel", wpCol(296), 2, 0xFFFF, 12);
}
String patString() { String s = ""; for (int i = 0; i < patN; i++) s += String(patSeq[i]); return s; }
void patAdd(int x, int y) {
  int th = patGrid == 4 ? 21 : 26;
  for (int k = 0; k < patGrid * patGrid; k++) {
    int cx, cy; patCenter(k, cx, cy);
    if ((x - cx) * (x - cx) + (y - cy) * (y - cy) < th * th) {
      for (int i = 0; i < patN; i++) if (patSeq[i] == k) return;
      patSeq[patN++] = k;
      if (patN > 1) { int x0, y0; patCenter(patSeq[patN - 2], x0, y0); thickLine(x0, y0, cx, cy, 0xFFFF); }
      tft.fillCircle(cx, cy, 8, 0xFFFF);
      return;
    }
  }
}

// ---------------------------------------------------------------- calculator
String cur = "0"; double acc = 0; char op = 0; bool fresh = true;
const char* CL[19] = {"C", "+/-", "%", "/", "7", "8", "9", "x", "4", "5", "6", "-", "1", "2", "3", "+", "0", ".", "="};
String fmtNum(double v) {
  if (isnan(v) || isinf(v) || fabs(v) >= 1e12) return String("Error");
  char b[24]; snprintf(b, sizeof(b), "%.9g", v); return String(b);
}
void showCalc() {
  tft.fillRect(0, 54, 240, 44, cBlack);
  tft.setTextDatum(MR_DATUM); tft.setTextColor(0xFFFF, cBlack);
  tft.drawString(cur.c_str(), 230, 78, cur.length() > 10 ? 2 : 4);
}
void calcInput(char k) {
  if (k == 'C') { cur = "0"; acc = 0; op = 0; fresh = true; }
  else if (k == '~') { if (cur != "0" && cur != "Error") cur = fmtNum(-cur.toDouble()); }
  else if (k == '%') cur = fmtNum(cur.toDouble() / 100);
  else if ((k >= '0' && k <= '9') || k == '.') {
    if (fresh || cur == "Error") { cur = "0"; fresh = false; }
    if (k == '.') { if (cur.indexOf('.') < 0) cur += "."; }
    else if (cur.length() < 11) cur = (cur == "0") ? String(k) : cur + String(k);
  } else {
    double v = cur.toDouble();
    if (op && !fresh) {
      if (op == '+') acc += v; else if (op == '-') acc -= v;
      else if (op == 'x') acc *= v; else if (op == '/') acc = (v != 0) ? acc / v : NAN;
      cur = fmtNum(acc);
    } else acc = v;
    op = (k == '=') ? 0 : k; fresh = true;
  }
  showCalc();
}
void drawCalc() {
  clearBtns(); tft.fillScreen(cBlack); statusBar(); homeBar(); showCalc();
  for (int i = 0; i < 19; i++) {
    int r = i / 4, c = i % 4, w = 54;
    if (i == 16) { r = 4; c = 0; w = 112; } else if (i == 17) { r = 4; c = 2; } else if (i == 18) { r = 4; c = 3; }
    uint16_t col = (i < 3) ? rgb(165, 165, 165) : (c == 3 ? cOrange : rgb(51, 51, 51));
    drawBtn(6 + 58 * c, 102 + 40 * r, w, 36, CK + i, CL[i], col, 4, i < 3 ? cBlack : 0xFFFF, 10);
  }
}

// ---------------------------------------------------------------- stopwatch
bool swRun = false; uint32_t swStart = 0, swAcc = 0, swDraw = 0; uint32_t laps[4]; int nLaps = 0;
uint32_t swNow() { return swAcc + (swRun ? millis() - swStart : 0); }
String fmtT(uint32_t t) {
  char b[16]; snprintf(b, sizeof(b), "%02u:%02u.%u", (unsigned)(t / 60000), (unsigned)((t / 1000) % 60), (unsigned)((t / 100) % 10));
  return String(b);
}
void drawSwTime() {
  tft.setTextPadding(220); tft.setTextDatum(MC_DATUM); tft.setTextColor(0xFFFF, cBlack);
  tft.drawString(fmtT(swNow()).c_str(), 120, 110, 6); tft.setTextPadding(0);
}
void drawClock() {
  screenTitle("Stopwatch"); clearBtns(); drawSwTime();
  drawBtn(8, 168, 72, 44, W_RESET, "Reset", cDark3, 2, 0xFFFF, 22);
  drawBtn(84, 168, 72, 44, W_LAP, "Lap", cDark3, 2, 0xFFFF, 22);
  drawBtn(160, 168, 72, 44, W_GO, swRun ? "Stop" : "Start", swRun ? cRed : cGreen, 2, 0xFFFF, 22);
  for (int i = 0; i < nLaps; i++) {
    char b[32]; snprintf(b, sizeof(b), "Lap %d   %s", nLaps - i, fmtT(laps[nLaps - 1 - i]).c_str());
    txt(b, 120, 232 + 18 * i, 2, cGray);
  }
}

// ---------------------------------------------------------------- settings / passcode
bool sliding = false;
void drawSlider() {
  tft.fillRoundRect(8, 148, 224, 56, 8, cDark2);
  txt("Brightness", 18, 162, 2, 0xFFFF, ML_DATUM);
  int pos = 24 + (bright - 20) * 192 / 235;
  tft.fillRoundRect(24, 184, 192, 4, 2, cDark3); tft.fillRoundRect(24, 184, pos - 24, 4, 2, cBlue);
  tft.fillCircle(pos, 186, 9, 0xFFFF);
}
void card(int y, const char* label, const String& value, bool chevron) {
  tft.fillRoundRect(8, y, 224, 42, 8, cDark2);
  txt(label, 18, y + 21, 2, 0xFFFF, ML_DATUM);
  tft.setTextDatum(MR_DATUM); tft.setTextColor(cGray);
  tft.drawString(value.c_str(), chevron ? 208 : 222, y + 21, 2);
  if (chevron) txt(">", 222, y + 21, 2, cGray, MR_DATUM);
}
const char* lockName(int t) { return t == 1 ? "PIN 4" : t == 3 ? "PIN 6" : t == 2 ? "Pattern" : t == 5 ? "Long pattern" : t == 4 ? "Password" : "Off"; }
void drawSettings() {
  screenTitle("Settings"); clearBtns();
  String ws = (WiFi.status() == WL_CONNECTED) ? WiFi.SSID() : String("Off");
  if (ws.length() > 12) ws = ws.substring(0, 12);
  card(56, "Wi-Fi", ws, true); addBtn(8, 56, 224, 42, ST_WIFI, NULL, 0, 2, 0, 8, 1);
  card(102, "Passcode", lockName(lockType), true);
  addBtn(8, 102, 224, 42, ST_PASS, NULL, 0, 2, 0, 8, 1);
  drawSlider(); addBtn(8, 148, 224, 56, ST_SLIDER, NULL, 0, 2, 0, 8, 1);
  card(208, "Time", ntpOk ? dateStr() : String(""), false);
  if (!ntpOk) {
    tft.fillRect(100, 212, 130, 34, cDark2);
    txt(hhmm().c_str(), 108, 229, 2, cGray, ML_DATUM);
    drawBtn(150, 214, 36, 30, ST_HP, "H+", cDark3, 2, 0xFFFF, 8);
    drawBtn(190, 214, 36, 30, ST_MP, "M+", cDark3, 2, 0xFFFF, 8);
  }
  card(254, "Time zone", String(""), false);
  char b[12]; snprintf(b, sizeof(b), "UTC%+d", (int)tzH);
  txt(b, 124, 275, 2, cGray, ML_DATUM);
  drawBtn(150, 260, 36, 30, ST_TZM, "-", cDark3, 2, 0xFFFF, 8);
  drawBtn(190, 260, 36, 30, ST_TZP, "+", cDark3, 2, 0xFFFF, 8);
}
void drawPasscode() {
  screenTitle("Passcode"); clearBtns(); backBtn();
  const char* names[6] = {"Off", "PIN (4 digits)", "PIN (6 digits)", "Password", "Pattern (3x3)", "Long pattern (4x4)"};
  const int types[6] = {0, 1, 3, 4, 2, 5};
  for (int i = 0; i < 6; i++) {
    int y = 56 + 42 * i;
    tft.fillRoundRect(8, y, 224, 38, 8, cDark2);
    txt(names[i], 20, y + 19, 2, 0xFFFF, ML_DATUM);
    if (lockType == types[i]) txt("*", 214, y + 19, 4, cBlue, MR_DATUM);
    addBtn(8, y, 224, 38, PC_OFF + i, NULL, 0, 2, 0, 8, 1);
  }
}

// ---------------------------------------------------------------- Wi-Fi
struct Net { String ssid; int rssi; bool enc; };
Net nets[12]; int nNets = 0, netScroll = 0;
bool scanning = false, connecting = false; uint32_t connT = 0, spinT = 0; int spinK = 0;

void startScan() {
  WiFi.mode(WIFI_STA); WiFi.scanDelete(); WiFi.scanNetworks(true); scanning = true; netScroll = 0; nNets = 0;
}
void drawWifi() {
  screenTitle("Wi-Fi"); clearBtns(); backBtn();
  tft.fillRoundRect(8, 56, 224, 34, 8, cDark2);
  bool con = WiFi.status() == WL_CONNECTED;
  String s = con ? WiFi.SSID() : String("Not connected");
  if (s.length() > 18) s = s.substring(0, 18);
  txt(s.c_str(), 18, 73, 2, 0xFFFF, ML_DATUM);
  if (con) drawBtn(186, 60, 42, 26, WF_DISC, "Off", cDark3, 2, 0xFFFF, 13);
  if (scanning) {
    txt("Scanning...", 120, 170, 2, cGray);
  } else if (nNets == 0) {
    txt("No networks found", 120, 170, 2, cGray);
  }
  for (int i = 0; i < 5 && netScroll + i < nNets; i++) {
    Net& n = nets[netScroll + i]; int y = 98 + 32 * i;
    tft.fillRoundRect(8, y, 224, 30, 8, cDark2);
    String nm = n.ssid; if (nm.length() > 17) nm = nm.substring(0, 17);
    txt(nm.c_str(), 16, y + 15, 2, 0xFFFF, ML_DATUM);
    int bars = n.rssi > -55 ? 4 : n.rssi > -67 ? 3 : n.rssi > -78 ? 2 : 1;
    for (int b = 0; b < 4; b++) { int h = 3 + b * 2; tft.fillRect(205 + b * 5, y + 22 - h, 3, h, b < bars ? 0xFFFF : cDark3); }
    if (n.enc) { tft.drawRect(188, y + 8, 7, 5, 0xFFFF); tft.fillRect(186, y + 12, 11, 8, 0xFFFF); }
    addBtn(8, y, 224, 30, WF_NET + i, NULL, 0, 2, 0, 8, 1);
  }
  drawBtn(8, 266, 64, 30, WF_SCAN, "Rescan", cDark3, 2, 0xFFFF, 8);
  drawBtn(78, 266, 64, 30, WF_OTHER, "Other", cDark3, 2, 0xFFFF, 8);
  drawBtn(150, 266, 38, 30, WF_UP, "^", cDark3, 2, 0xFFFF, 8);
  drawBtn(194, 266, 38, 30, WF_DOWN, "v", cDark3, 2, 0xFFFF, 8);
}
void drawConnecting() {
  tft.fillRoundRect(40, 120, 160, 70, 14, rgb(60, 60, 64));
  txt("Connecting", 120, 145, 2, 0xFFFF);
  for (int i = 0; i < 3; i++) tft.fillCircle(100 + 20 * i, 170, 5, i == spinK ? 0xFFFF : cGray);
}
void scanPoll() {
  if (!scanning) return;
  int n = WiFi.scanComplete();
  if (n == -1) {
    if (scr == S_WIFI && !shade && millis() - spinT > 250) {
      spinT = millis(); spinK = (spinK + 1) % 3;
      tft.fillRect(60, 200, 120, 20, cBlack);
      for (int i = 0; i < 3; i++) tft.fillCircle(100 + 20 * i, 210, 4, i == spinK ? 0xFFFF : cDark3);
    }
    return;
  }
  scanning = false; nNets = 0;
  if (n > 0) {
    for (int i = 0; i < n && nNets < 12; i++) {
      String s = WiFi.SSID(i); if (!s.length()) continue;
      bool dup = false; for (int k = 0; k < nNets; k++) if (nets[k].ssid == s) dup = true;
      if (dup) continue;
      nets[nNets].ssid = s; nets[nNets].rssi = WiFi.RSSI(i); nets[nNets].enc = WiFi.encryptionType(i) != WIFI_AUTH_OPEN; nNets++;
    }
    for (int i = 1; i < nNets; i++) {  // sort by signal
      Net t = nets[i]; int j = i - 1;
      while (j >= 0 && nets[j].rssi < t.rssi) { nets[j + 1] = nets[j]; j--; }
      nets[j + 1] = t;
    }
  }
  WiFi.scanDelete();
  if (scr == S_WIFI && !shade) drawWifi();
}
void wifiConnect(const String& s, const String& p) {
  wSsid = s; wPass = p;
  WiFi.mode(WIFI_STA); WiFi.disconnect();
  if (p.length()) WiFi.begin(s.c_str(), p.c_str()); else WiFi.begin(s.c_str());
  connecting = true; connT = millis(); spinK = 0;
  scr = S_WIFI; drawWifi(); drawConnecting();
}
void connectPoll() {
  if (!connecting) return;
  if (WiFi.status() == WL_CONNECTED) {
    connecting = false; prefs.putString("ws", wSsid); prefs.putString("wp", wPass);
    ntpStarted = false;
    if (scr == S_WIFI && !shade) { drawWifi(); toast("Connected"); }
    return;
  }
  if (millis() - connT > 14000) {
    connecting = false; WiFi.disconnect();
    if (scr == S_WIFI && !shade) { drawWifi(); toast("Could not connect"); }
    return;
  }
  if (scr == S_WIFI && !shade && millis() - spinT > 220) { spinT = millis(); spinK = (spinK + 1) % 3; drawConnecting(); }
}
void ntpPoll() {
  if (ntpOk) return;
  if (WiFi.status() != WL_CONNECTED) { ntpStarted = false; return; }
  if (!ntpStarted) { configTime(0, 0, "pool.ntp.org", "time.google.com"); ntpStarted = true; }
  if (millis() - ntpChk > 1000) { ntpChk = millis(); if (time(nullptr) > 1700000000L) ntpOk = true; }
}

// ---------------------------------------------------------------- keyboard
String kbBuf = ""; bool kbShift = false, kbNum = false, kbHide = true; int kbTarget = 0;  // 0 password, 1 network name
char keyLbl[40][2]; char kbCh[40]; int nKeys = 0;
const char *KL1 = "qwertyuiop", *KL2 = "asdfghjkl", *KL3 = "zxcvbnm";
const char *KN1 = "1234567890", *KN2 = "-/:;()$&@\"", *KN3 = ".,?!'_+";
void drawKbField() {
  tft.fillRoundRect(8, 30, 192, 34, 8, cDark2);
  String s = kbBuf;
  if (kbHide && kbTarget != 1 && kbTarget != 5) { s = ""; for (unsigned i = 0; i < kbBuf.length(); i++) s += "*"; }
  if (s.length() > 17) s = s.substring(s.length() - 17);
  s += "_";
  txt(s.c_str(), 16, 47, 2, 0xFFFF, ML_DATUM);
}
void drawKb() {
  clearBtns(); tft.fillScreen(cBlack);
  String t = kbTarget == 1 ? String("Network name") : kbTarget == 0 ? String("Password: ") + wSsid : kbTarget == 5 ? String("Search apps") : kbTarget == 2 ? String("Enter password") : kbTarget == 3 ? String("New password") : String("Confirm password");
  if (t.length() > 26) t = t.substring(0, 26);
  txt(t.c_str(), 120, 14, 2, cGray);
  drawKbField();
  if (kbTarget != 1 && kbTarget != 5) drawBtn(204, 30, 32, 34, K_EYE, kbHide ? "abc" : "***", cDark3, 1, 0xFFFF, 8);
  drawBtn(8, 74, 70, 26, K_CANCEL, "Cancel", cDark3, 2, 0xFFFF, 8);
  nKeys = 0;
  const char* r1 = kbNum ? KN1 : KL1; const char* r2 = kbNum ? KN2 : KL2; const char* r3 = kbNum ? KN3 : KL3;
  for (int i = 0; r1[i]; i++) { kbCh[nKeys] = r1[i]; nKeys++; }
  for (int i = 0; r2[i]; i++) { kbCh[nKeys] = r2[i]; nKeys++; }
  for (int i = 0; r3[i]; i++) { kbCh[nKeys] = r3[i]; nKeys++; }
  if (!kbNum && kbShift) for (int i = 0; i < nKeys; i++) kbCh[i] = toupper(kbCh[i]);
  int k = 0;
  for (int i = 0; r1[i]; i++, k++) { keyLbl[k][0] = kbCh[k]; keyLbl[k][1] = 0; drawBtn(24 * i + 1, 152, 22, 38, K_KEY + k, keyLbl[k], cKey, 2, 0xFFFF, 5); }
  for (int i = 0; r2[i]; i++, k++) { keyLbl[k][0] = kbCh[k]; keyLbl[k][1] = 0; drawBtn(12 + 24 * i + 1, 194, 22, 38, K_KEY + k, keyLbl[k], cKey, 2, 0xFFFF, 5); }
  for (int i = 0; r3[i]; i++, k++) { keyLbl[k][0] = kbCh[k]; keyLbl[k][1] = 0; drawBtn(36 + 24 * i + 1, 236, 22, 38, K_KEY + k, keyLbl[k], cKey, 2, 0xFFFF, 5); }
  drawBtn(1, 236, 33, 38, K_SHIFT, kbNum ? "" : (kbShift ? "UP" : "up"), kbShift ? 0xFFFF : cDark3, 1, kbShift ? cBlack : 0xFFFF, 5);
  drawBtn(205, 236, 34, 38, K_DEL, "<", cDark3, 2, 0xFFFF, 5);
  drawBtn(1, 278, 55, 38, K_NUM, kbNum ? "ABC" : "123", cDark3, 1, 0xFFFF, 5);
  drawBtn(58, 278, 120, 38, K_SPACE, "space", cKey, 1, 0xFFFF, 5);
  drawBtn(180, 278, 59, 38, K_OK, kbTarget == 1 ? "Next" : kbTarget == 0 ? "Join" : kbTarget == 5 ? "Go" : "OK", cBlue, 1, 0xFFFF, 5);
}
void kbOpen(int target) { kbTarget = target; kbBuf = ""; kbShift = false; kbNum = false; kbHide = true; scr = S_KB; drawKb(); }

// ---------------------------------------------------------------- App Store
const char* storeDesc[5] = {"Blocks and worlds", "Spinning 3D cube", "Draw with colors", "Fractions, grade 5", "Tap to flap"};
int storeApp(int i) { return A_MC + i; }
void drawStore() {
  screenTitle("App Store"); clearBtns(); backBtn();
  for (int i = 0; i < 5; i++) {
    int y = 54 + 50 * i;
    drawIcon(storeApp(i), 10, y);
    txt(appName(storeApp(i)), 68, y + 14, 2, 0xFFFF, ML_DATUM);
    txt(storeDesc[i], 68, y + 34, 1, cGray, ML_DATUM);
    bool has = installed & (1 << i);
    drawBtn(170, y + 10, 62, 28, GET0 + i, has ? "OPEN" : "GET", has ? cGreen : cBlue, 2, 0xFFFF, 14);
  }
}
void storeInstall(int i) {
  int y = 54 + 50 * i;
  for (int p = 0; p <= 100; p += 5) {
    tft.fillRoundRect(170, y + 10, 62, 28, 14, cDark3);
    int w = 62 * p / 100; if (w > 8) tft.fillRoundRect(170, y + 10, w, 28, 14, cBlue);
    delay(22);
  }
  installed |= (1 << i); prefs.putUChar("inst", installed);
  drawStore();
}

// ---------------------------------------------------------------- Paint
uint16_t pCol = 0; int pSize = 1; int pLx = -1, pLy = -1;
const int PR[4] = {1, 2, 4, 7};
uint16_t palette(int i) {
  uint16_t p[8] = {cBlack, cRed, cOrange, rgb(255, 204, 0), cGreen, cBlue, cPurple, 0xFFFF};
  return p[i];
}
void clearCanvas() { tft.fillRect(6, 58, 228, 206, 0xFFFF); }
void drawPaintBar() {
  tft.fillRect(100, 26, 32, 30, cBlack);
  tft.fillCircle(116, 41, PR[pSize] + 1, 0xFFFF); tft.fillCircle(116, 41, PR[pSize], pCol);
}
void drawRings() {
  for (int i = 0; i < 8; i++) {
    int x = 6 + 29 * i; bool sel = palette(i) == pCol;
    tft.drawRoundRect(x - 2, 270, 30, 30, 8, sel ? 0xFFFF : cBlack);
    tft.drawRoundRect(x - 1, 271, 28, 28, 7, sel ? 0xFFFF : cBlack);
  }
}
void drawPaint() {
  clearBtns(); tft.fillScreen(cBlack); statusBar(); homeBar();
  drawBtn(6, 27, 56, 28, PT_CLEAR, "Clear", cDark3, 2, 0xFFFF, 8);
  drawBtn(66, 27, 30, 28, PT_SMALL, "-", cDark3, 2, 0xFFFF, 8);
  drawBtn(136, 27, 30, 28, PT_BIG, "+", cDark3, 2, 0xFFFF, 8);
  drawBtn(174, 27, 60, 28, B_BACK, "Close", cDark3, 2, 0xFFFF, 8);
  drawPaintBar(); clearCanvas();
  for (int i = 0; i < 8; i++) {
    int x = 6 + 29 * i;
    drawBtn(x, 272, 26, 26, PT_COL + i, NULL, palette(i), 2, 0xFFFF, 6);
  }
  drawRings();
}
void paintSeg(int x0, int y0, int x1, int y1) {
  tft.setViewport(6, 58, 228, 206, false);
  int dx = x1 - x0, dy = y1 - y0, n = abs(dx) > abs(dy) ? abs(dx) : abs(dy); if (n == 0) n = 1;
  int r = PR[pSize]; if (r < 2) r = 1;
  for (int i = 0; i <= n; i += (r > 3 ? 2 : 1)) {
    int x = x0 + dx * i / n, y = y0 + dy * i / n;
    if (r == 1) tft.drawPixel(x, y, pCol); else tft.fillCircle(x, y, r, pCol);
  }
  tft.resetViewport();
}

// ---------------------------------------------------------------- 3D cube
float cax = 0.5f, cay = 0.7f, cvx = 0.021f, cvy = 0.033f; uint32_t cubeT = 0; bool spr8 = false;
const int8_t CV[8][3] = {{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
const uint8_t CF[6][4] = {{0,1,2,3},{5,4,7,6},{4,0,3,7},{1,5,6,2},{4,5,1,0},{3,2,6,7}};
const int8_t CN[6][3] = {{0,0,-1},{0,0,1},{-1,0,0},{1,0,0},{0,-1,0},{0,1,0}};
void rot3(float x, float y, float z, float& ox, float& oy, float& oz) {
  float c1 = cosf(cay), s1 = sinf(cay), c2 = cosf(cax), s2 = sinf(cax);
  float x1 = x * c1 + z * s1, z1 = -x * s1 + z * c1;
  float y1 = y * c2 - z1 * s2, z2 = y * s2 + z1 * c2;
  ox = x1; oy = y1; oz = z2;
}
void renderCube() {
  spr.fillSprite(cBlack);
  uint16_t fc[6] = {cRed, cOrange, rgb(255, 204, 0), cGreen, cBlue, cPurple};
  int sx[8], sy[8];
  for (int i = 0; i < 8; i++) {
    float x, y, z; rot3(CV[i][0], CV[i][1], CV[i][2], x, y, z);
    float k = 300.0f / (z + 4.2f); sx[i] = 120 + (int)(x * k); sy[i] = 115 - (int)(y * k);
  }
  for (int f = 0; f < 6; f++) {
    float nx, ny, nz; rot3(CN[f][0], CN[f][1], CN[f][2], nx, ny, nz);
    if (1.0f + 4.2f * nz >= 0) continue;  // facing away
    float l = 0.35f * nx + 0.5f * ny - 0.8f * nz; if (l < 0) l = 0;
    float sh = 0.4f + 0.6f * l; if (sh > 1) sh = 1;
    int r = ((fc[f] >> 11) & 31) * 8, g = ((fc[f] >> 5) & 63) * 4, b = (fc[f] & 31) * 8;
    uint16_t col = rgb((int)(r * sh), (int)(g * sh), (int)(b * sh));
    const uint8_t* q = CF[f];
    spr.fillTriangle(sx[q[0]], sy[q[0]], sx[q[1]], sy[q[1]], sx[q[2]], sy[q[2]], col);
    spr.fillTriangle(sx[q[0]], sy[q[0]], sx[q[2]], sy[q[2]], sx[q[3]], sy[q[3]], col);
    for (int e = 0; e < 4; e++) spr.drawLine(sx[q[e]], sy[q[e]], sx[q[(e + 1) & 3]], sy[q[(e + 1) & 3]], 0xFFFF);
  }
  spr.pushSprite(0, 48);
}
void drawCube() {
  clearBtns(); screenTitle("3D Cube");
  drawBtn(80, 284, 80, 24, B_BACK, "Close", cDark3, 2, 0xFFFF, 12);
  renderCube();
}

// ---------------------------------------------------------------- Minecraft-like world
const int WX = 32, WY = 16, WZ = 32;
uint8_t world[WX][WY][WZ];
float px = 16.5f, py = 12, pz = 16.5f, pvy = 0, mcYaw = 0, mcPit = -0.2f;
bool onGround = false, mcDirty = true, mcInit = false; int mcSel = 0; uint32_t mcT = 0;
bool mcOrbit = false; float orbA = 0, svX = 0, svY = 0, svZ = 0, svYaw = 0, svPit = 0;
const uint8_t HB[6] = {1, 2, 3, 4, 5, 6};
uint32_t hsh(int x, int y, int z) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2147483647u;
  h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16);
}
void blockRGB(int b, int& r, int& g, int& bl) {
  switch (b) {
    case 1: r = 95; g = 159; bl = 53; break;
    case 2: r = 134; g = 96; bl = 67; break;
    case 3: r = 125; g = 125; bl = 125; break;
    case 4: r = 102; g = 81; bl = 50; break;
    case 5: r = 50; g = 125; bl = 40; break;
    default: r = 170; g = 134; bl = 80;
  }
}
void mcGen() {
  memset(world, 0, sizeof(world));
  for (int x = 0; x < WX; x++) for (int z = 0; z < WZ; z++) {
    float hf = 6 + 2.5f * sinf(x * 0.35f) + 2.0f * cosf(z * 0.3f) + 1.5f * sinf((x + z) * 0.18f);
    int h = (int)hf; if (h < 3) h = 3; if (h > 11) h = 11;
    for (int y = 0; y < h; y++) world[x][y][z] = (y == h - 1) ? 1 : (y >= h - 4 ? 2 : 3);
  }
  for (int x = 3; x < WX - 3; x++) for (int z = 3; z < WZ - 3; z++) {
    if (hsh(x, 7, z) % 29 != 0) continue;
    int h = 0; while (h < WY && world[x][h][z]) h++;
    if (h > 9 || (abs(x - 16) < 3 && abs(z - 16) < 3)) continue;
    for (int t = 0; t < 4; t++) world[x][h + t][z] = 4;
    for (int dy = 3; dy <= 5; dy++) for (int dx = -2; dx <= 2; dx++) for (int dz = -2; dz <= 2; dz++) {
      int ad = abs(dx) + abs(dz);
      if (dy == 5 && ad > 1) continue; if (dy < 5 && ad > 3) continue;
      if (!world[x + dx][h + dy][z + dz]) world[x + dx][h + dy][z + dz] = 5;
    }
  }
  int h = 0; while (h < WY - 1 && world[16][h][16]) h++;
  px = 16.5f; pz = 16.5f; py = h + 0.05f; pvy = 0; mcYaw = 0; mcPit = -0.2f; mcDirty = true;
}
bool solidAt(int x, int y, int z) {
  if (x < 0 || x >= WX || z < 0 || z >= WZ || y < 0) return true;
  if (y >= WY) return false;
  return world[x][y][z] != 0;
}
bool collide(float x, float y, float z) {
  for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) for (int k = 0; k < 3; k++)
    if (solidAt((int)floorf(x + a * 0.3f), (int)floorf(y + 0.05f + k * 0.8f), (int)floorf(z + b * 0.3f))) return true;
  return false;
}
void mcSetOrbit(bool on) {
  if (on && !mcOrbit) { svX = px; svY = py; svZ = pz; svYaw = mcYaw; svPit = mcPit; orbA = mcYaw + 3.14159f; }
  if (!on && mcOrbit) { px = svX; py = svY; pz = svZ; mcYaw = svYaw; mcPit = svPit; pvy = 0; }
  mcOrbit = on; mcDirty = true;
}
void mcOrbitStep(float dt) {
  orbA += 0.55f * dt;
  px = 16 + 14 * sinf(orbA); pz = 16 + 14 * cosf(orbA); py = 14.8f; pvy = 0;
  mcYaw = orbA + 3.14159f; mcPit = -0.62f; mcDirty = true;
}
void mcMove(float fwd, float strafe, float dt) {
  float sp = 4.0f * dt, sy = sinf(mcYaw), cy = cosf(mcYaw);
  float mx = (sy * fwd + cy * strafe) * sp, mz = (cy * fwd - sy * strafe) * sp;
  if (!collide(px + mx, py, pz)) px += mx;
  if (!collide(px, py, pz + mz)) pz += mz;
  mcDirty = true;
}
void mcPhysics(float dt) {
  pvy -= 24.0f * dt; float ny = py + pvy * dt;
  if (collide(px, ny, pz)) { if (pvy < 0) onGround = true; pvy = 0; }
  else { py = ny; onGround = false; mcDirty = true; }
  if (py < -5) { px = 16.5f; pz = 16.5f; py = 14; pvy = 0; }
}
uint16_t skyCol(int row) {
  float k = row / 30.0f; if (k > 1) k = 1;
  return rgb(86 + (int)(84 * k), 140 + (int)(70 * k), 230 + (int)(20 * k));
}
uint16_t castRay(float ox, float oy, float oz, float dx, float dy, float dz, int row) {
  int mx = (int)floorf(ox), my = (int)floorf(oy), mz = (int)floorf(oz);
  float ddx = dx == 0 ? 1e30f : fabsf(1.0f / dx), ddy = dy == 0 ? 1e30f : fabsf(1.0f / dy), ddz = dz == 0 ? 1e30f : fabsf(1.0f / dz);
  int stx = dx < 0 ? -1 : 1, sty = dy < 0 ? -1 : 1, stz = dz < 0 ? -1 : 1;
  float sdx = dx == 0 ? 1e30f : (dx < 0 ? (ox - mx) : (mx + 1 - ox)) * ddx;
  float sdy = dy == 0 ? 1e30f : (dy < 0 ? (oy - my) : (my + 1 - oy)) * ddy;
  float sdz = dz == 0 ? 1e30f : (dz < 0 ? (oz - mz) : (mz + 1 - oz)) * ddz;
  int axis = 0; float t = 0;
  for (int n = 0; n < 48; n++) {
    if (sdx < sdy && sdx < sdz) { t = sdx; sdx += ddx; mx += stx; axis = 0; }
    else if (sdy < sdz) { t = sdy; sdy += ddy; my += sty; axis = 1; }
    else { t = sdz; sdz += ddz; mz += stz; axis = 2; }
    if (mx < 0 || mx >= WX || mz < 0 || mz >= WZ || my < 0) break;
    if (my >= WY) { if (sty > 0) break; else continue; }
    int b = world[mx][my][mz];
    if (!b) continue;
    float hx = ox + dx * t, hy = oy + dy * t, hz = oz + dz * t;
    int r, g, bl; blockRGB(b, r, g, bl);
    float f;
    if (axis == 1) {
      f = sty < 0 ? 1.0f : 0.5f;
      if (b == 1 && sty > 0) { r = 134; g = 96; bl = 67; }
    } else {
      f = axis == 0 ? 0.82f : 0.68f;
      if (b == 1) { float fr = hy - floorf(hy); if (fr < 0.78f) { r = 134; g = 96; bl = 67; } }
      if (b == 4) { r = 86; g = 66; bl = 40; }
    }
    int nz = (int)(hsh((int)floorf(hx * 4) + mx * 3, (int)floorf(hy * 4), (int)floorf(hz * 4) + mz * 7) & 15) - 8;
    r += nz; g += nz; bl += nz;
    float fog = t / 30.0f; if (fog > 1) fog = 1;
    float sr = 170, sg = 210, sb = 250;
    r = (int)((r * f) * (1 - fog) + sr * fog); g = (int)((g * f) * (1 - fog) + sg * fog); bl = (int)((bl * f) * (1 - fog) + sb * fog);
    if (r < 0) r = 0; if (g < 0) g = 0; if (bl < 0) bl = 0;
    return rgb(r > 255 ? 255 : r, g > 255 ? 255 : g, bl > 255 ? 255 : bl);
  }
  return skyCol(row);
}
void mcRender() {
  const int RW = 80, RH = 60;
  float cy_ = cosf(mcYaw), sy_ = sinf(mcYaw), cp = cosf(mcPit), sp = sinf(mcPit);
  float fx = sy_ * cp, fy = sp, fz = cy_ * cp, rx = cy_, rz = -sy_, ux = -sy_ * sp, uy = cp, uz = -cy_ * sp;
  float ex = px, ey = py + 1.6f, ez = pz;
  for (int j = 0; j < RH; j++) {
    float v = (1.0f - (j + 0.5f) * 2.0f / RH) * 0.5625f;
    for (int i = 0; i < RW; i++) {
      float u = ((i + 0.5f) * 2.0f / RW - 1.0f) * 0.75f;
      uint16_t c = castRay(ex, ey, ez, fx + rx * u + ux * v, fy + uy * v, fz + rz * u + uz * v, j);
      spr.fillRect(i * 3, j * 3, 3, 3, c);
    }
  }
  spr.drawFastHLine(112, 90, 16, 0xFFFF); spr.drawFastVLine(120, 82, 16, 0xFFFF);
  spr.pushSprite(0, 26);
}
bool mcTarget(int& bx, int& by, int& bz, int& ax, int& ay, int& az) {
  float cp = cosf(mcPit);
  float dx = sinf(mcYaw) * cp, dy = sinf(mcPit), dz = cosf(mcYaw) * cp;
  float ox = px, oy = py + 1.6f, oz = pz;
  int mx = (int)floorf(ox), my = (int)floorf(oy), mz = (int)floorf(oz);
  ax = mx; ay = my; az = mz;
  float ddx = dx == 0 ? 1e30f : fabsf(1.0f / dx), ddy = dy == 0 ? 1e30f : fabsf(1.0f / dy), ddz = dz == 0 ? 1e30f : fabsf(1.0f / dz);
  int stx = dx < 0 ? -1 : 1, sty = dy < 0 ? -1 : 1, stz = dz < 0 ? -1 : 1;
  float sdx = dx == 0 ? 1e30f : (dx < 0 ? (ox - mx) : (mx + 1 - ox)) * ddx;
  float sdy = dy == 0 ? 1e30f : (dy < 0 ? (oy - my) : (my + 1 - oy)) * ddy;
  float sdz = dz == 0 ? 1e30f : (dz < 0 ? (oz - mz) : (mz + 1 - oz)) * ddz;
  for (int n = 0; n < 12; n++) {
    float t;
    ax = mx; ay = my; az = mz;
    if (sdx < sdy && sdx < sdz) { t = sdx; sdx += ddx; mx += stx; }
    else if (sdy < sdz) { t = sdy; sdy += ddy; my += sty; }
    else { t = sdz; sdz += ddz; mz += stz; }
    if (t > 6.0f) return false;
    if (mx < 0 || mx >= WX || mz < 0 || mz >= WZ || my < 0 || my >= WY) return false;
    if (world[mx][my][mz]) { bx = mx; by = my; bz = mz; return true; }
  }
  return false;
}
void mcBreak() {
  int bx, by, bz, ax, ay, az;
  if (mcTarget(bx, by, bz, ax, ay, az) && by > 0) { world[bx][by][bz] = 0; mcDirty = true; }
}
void mcPlace() {
  int bx, by, bz, ax, ay, az;
  if (mcTarget(bx, by, bz, ax, ay, az) && !solidAt(ax, ay, az) && ay < WY) {
    world[ax][ay][az] = HB[mcSel];
    if (collide(px, py, pz)) world[ax][ay][az] = 0; else mcDirty = true;
  }
}
void drawHotbar() {
  for (int i = 0; i < 6; i++) {
    int x = 4 + 39 * i, r, g, b; blockRGB(HB[i], r, g, b);
    tft.fillRoundRect(x, 288, 36, 22, 4, rgb(r, g, b));
    if (i == mcSel) { tft.drawRoundRect(x - 1, 287, 38, 24, 5, 0xFFFF); tft.drawRoundRect(x, 288, 36, 22, 4, 0xFFFF); }
    addBtn(x, 288, 36, 22, MC_SLOT + i, NULL, 0, 2, 0, 4, 1);
  }
}
void drawMC() {
  clearBtns(); tft.fillScreen(cBlack); statusBar();
  drawBtn(94, 3, 52, 18, MC_L + 101, mcOrbit ? "Orbit ON" : "Orbit", mcOrbit ? cGreen : cDark3, 1, 0xFFFF, 6);
  drawBtn(3, 210, 54, 34, MC_L, "<", cDark3, 2, 0xFFFF, 8);
  drawBtn(63, 210, 54, 34, MC_F, "Fwd", cDark3, 2, 0xFFFF, 8);
  drawBtn(123, 210, 54, 34, MC_R, ">", cDark3, 2, 0xFFFF, 8);
  drawBtn(183, 210, 54, 34, MC_J, "Jump", cBlue, 2, 0xFFFF, 8);
  drawBtn(3, 248, 54, 34, MC_PL, "Place", cGreen, 2, 0xFFFF, 8);
  drawBtn(63, 248, 54, 34, MC_B, "Back", cDark3, 2, 0xFFFF, 8);
  drawBtn(123, 248, 54, 34, MC_L + 100, "Break", cRed, 2, 0xFFFF, 8);
  drawBtn(183, 248, 54, 34, MC_X, "Exit", cDark3, 2, 0xFFFF, 8);
  drawHotbar(); mcDirty = true;
  if (spr8) mcRender();
}

// ---------------------------------------------------------------- Helper (fractions, grade 5)
typedef long LL;
LL gcdl(LL a, LL b) { if (a < 0) a = -a; if (b < 0) b = -b; while (b) { LL t = a % b; a = b; b = t; } return a; }
String Ls(LL v) { return String(v); }
String fr(LL n, LL d) { return Ls(n) + "/" + Ls(d); }
String mixedStr(LL n, LL d) {
  LL q = n / d, r = n % d;
  if (r == 0) return Ls(q);
  if (q == 0) return fr(r, d);
  return Ls(q) + " " + fr(r, d);
}
struct Num { LL w, n, d; bool frac, mixed; String raw; };
std::vector<String> hLines; String hIn = "", hTitle = ""; int hScroll = 0; Screen hBack = S_HELP;
void H(const String& s) { hLines.push_back(s); }
bool isDigits(const String& s) { if (!s.length()) return false; for (unsigned i = 0; i < s.length(); i++) if (s[i] < '0' || s[i] > '9') return false; return s.length() <= 4; }
bool parseNum(String s, Num& o) {
  s.trim(); o.raw = s; o.w = 0; o.n = 0; o.d = 1; o.frac = false; o.mixed = false;
  int sl = s.indexOf('/');
  if (sl < 0) { if (!isDigits(s)) return false; o.w = s.toInt(); return true; }
  String left = s.substring(0, sl), right = s.substring(sl + 1); left.trim(); right.trim();
  int sp = left.lastIndexOf(' '); String ws = "", ns = left;
  if (sp >= 0) { ws = left.substring(0, sp); ns = left.substring(sp + 1); ws.trim(); ns.trim(); }
  if (!isDigits(ns) || !isDigits(right)) return false;
  if (ws.length() && !isDigits(ws)) return false;
  o.frac = true; o.n = ns.toInt(); o.d = right.toInt(); o.w = ws.length() ? ws.toInt() : 0; o.mixed = ws.length() > 0;
  return o.d != 0;
}
LL improper(const Num& a) { return a.w * a.d + a.n; }
LL lcm2(LL a, LL b) { return a / gcdl(a, b) * b; }
String showNum(const Num& a) { return a.raw; }
void explainOne(const Num& a) {
  if (!a.frac) {
    H("Это натуральное число " + Ls(a.w) + ".");
    H("Любое натуральное число можно записать дробью со знаменателем 1: " + Ls(a.w) + " = " + fr(a.w, 1) + ".");
    return;
  }
  if (a.mixed) {
    H("Смешанное число: " + Ls(a.w) + " — целая часть, " + fr(a.n, a.d) + " — дробная часть.");
    H("Переведём в неправильную дробь: (целая × знаменатель + числитель) / знаменатель.");
    H("(" + Ls(a.w) + " × " + Ls(a.d) + " + " + Ls(a.n) + ") / " + Ls(a.d) + " = " + fr(improper(a), a.d));
    return;
  }
  if (a.n < a.d) {
    H("Дробь " + fr(a.n, a.d) + " правильная: числитель " + Ls(a.n) + " меньше знаменателя " + Ls(a.d) + ".");
    H("Знаменатель " + Ls(a.d) + " показывает, на сколько равных частей разделили целое, а числитель " + Ls(a.n) + " — сколько таких частей взяли.");
    H("Правильная дробь меньше 1.");
  } else {
    H("Дробь " + fr(a.n, a.d) + " неправильная: числитель не меньше знаменателя.");
    H("Выделим целую часть: " + Ls(a.n) + " : " + Ls(a.d) + " = " + Ls(a.n / a.d) + (a.n % a.d ? " (остаток " + Ls(a.n % a.d) + ")" : String("")) + ".");
    H("Ответ: " + mixedStr(a.n, a.d));
  }
}
void toCommon(const Num& a, const Num& b, LL& pa, LL& pb, LL& L) {
  LL ia = improper(a), ib = improper(b);
  if (a.mixed) H(a.raw + " = (" + Ls(a.w) + " × " + Ls(a.d) + " + " + Ls(a.n) + ") / " + Ls(a.d) + " = " + fr(ia, a.d));
  if (b.mixed) H(b.raw + " = (" + Ls(b.w) + " × " + Ls(b.d) + " + " + Ls(b.n) + ") / " + Ls(b.d) + " = " + fr(ib, b.d));
  if (a.d == b.d) { L = a.d; pa = ia; pb = ib; H("Знаменатели одинаковые: " + Ls(L) + "."); return; }
  L = lcm2(a.d, b.d); LL ka = L / a.d, kb = L / b.d; pa = ia * ka; pb = ib * kb;
  H("Знаменатели разные. Приведём к общему знаменателю " + Ls(L) + " (это тема 6 класса):");
  H(fr(ia, a.d) + " = " + fr(pa, L) + ",  " + fr(ib, b.d) + " = " + fr(pb, L));
}
void helperSolve(String in) {
  hLines.clear(); hScroll = 0; hTitle = "Решение";
  in.trim();
  if (!in.length()) { H("Введи пример, например: 3/7+2/7"); return; }
  int p = -1; char op = 0;
  for (unsigned i = 1; i < in.length(); i++) { char c = in[i]; if (c == '+' || c == '-' || c == '?' || c == ':') { p = i; op = c; break; } }
  Num a, b;
  if (p < 0) {
    if (!parseNum(in, a)) { H("Не понял запись. Пиши так: 2/7 или 1_2/7 (_ — это пробел)."); return; }
    explainOne(a); return;
  }
  if (!parseNum(in.substring(0, p), a) || !parseNum(in.substring(p + 1), b)) {
    H("Не понял запись. Пиши так: 3/7+2/7 или 1_2/7-3/7 (_ — это пробел). Знаменатель не может быть 0."); return;
  }
  if (op == '+' || op == '-') {
    H(String(op == '+' ? "Сложение: " : "Вычитание: ") + a.raw + " " + String(op) + " " + b.raw);
    LL pa, pb, L; toCommon(a, b, pa, pb, L);
    if (op == '-' && pa < pb) { H("Первое число меньше второго. В 5 классе так вычитать нельзя."); return; }
    LL r = (op == '+') ? pa + pb : pa - pb;
    H(String("Знаменатель оставляем, ") + (op == '+' ? "числители складываем: " : "числители вычитаем: ") + Ls(pa) + String(op) + Ls(pb) + " = " + Ls(r) + ".");
    H(fr(pa, L) + " " + String(op) + " " + fr(pb, L) + " = " + fr(r, L));
    if (r == 0) { H("Ответ: 0"); return; }
    if (r >= L && r % L) {
      H("Это неправильная дробь, выделим целую часть: " + Ls(r) + " : " + Ls(L) + " = " + Ls(r / L) + " (остаток " + Ls(r % L) + ").");
    }
    H("Ответ: " + mixedStr(r, L));
    LL g = gcdl(r % L ? r % L : r, L);
    if (r % L && g > 1) H("Дробь можно сократить на " + Ls(g) + " (это тема 6 класса).");
    return;
  }
  if (op == '?') {
    H("Сравнение: " + a.raw + " и " + b.raw);
    LL pa, pb, L; toCommon(a, b, pa, pb, L);
    if (a.d == b.d) H("Знаменатели равны: больше та дробь, у которой числитель больше. Сравним " + Ls(pa) + " и " + Ls(pb) + ".");
    else H("Теперь сравним числители: " + Ls(pa) + " и " + Ls(pb) + ".");
    String sg = pa < pb ? "<" : (pa > pb ? ">" : "=");
    H("Ответ: " + a.raw + " " + sg + " " + b.raw);
    return;
  }
  // ':'
  if (a.frac || b.frac) { H("Деление дробей изучают в 6 классе. В 5 классе: a : b = a/b для натуральных чисел."); return; }
  if (b.w == 0) { H("На ноль делить нельзя."); return; }
  H("Деление и дроби: частное можно записать дробью, черта дроби — знак деления.");
  H(Ls(a.w) + " : " + Ls(b.w) + " = " + fr(a.w, b.w));
  if (a.w >= b.w) {
    H("Неправильная дробь, выделим целую часть: " + Ls(a.w) + " : " + Ls(b.w) + " = " + Ls(a.w / b.w) + (a.w % b.w ? " (остаток " + Ls(a.w % b.w) + ")" : String("")) + ".");
  } else H("Дробь правильная: она меньше 1.");
  H("Ответ: " + mixedStr(a.w, b.w));
}
const char* TH_T[7] = {"Что такое дробь", "Правильные и неправильные", "Сравнение дробей", "Сложение и вычитание",
                       "Деление и дроби", "Смешанные числа", "Сложение смешанных"};
const char* TH_X[7] = {
  "Дробь a/b показывает, что целое разделили на b равных частей и взяли a таких частей.\nЧисло под чертой — знаменатель: на сколько частей разделили.\nЧисло над чертой — числитель: сколько частей взяли.\nПример: 3/8 — это 3 части из 8.",
  "Дробь правильная, если числитель меньше знаменателя. Она меньше 1. Пример: 3/7.\nДробь неправильная, если числитель больше знаменателя или равен ему. Она больше 1 или равна 1. Пример: 9/7 и 5/5.",
  "1) Знаменатели равны: больше та дробь, у которой числитель больше. 5/9 > 2/9.\n2) Числители равны: больше та дробь, у которой знаменатель меньше. 3/4 > 3/8.\n3) Правильная дробь меньше 1, а неправильная не меньше 1, поэтому неправильная больше правильной.",
  "С одинаковыми знаменателями: знаменатель оставляем, числители складываем или вычитаем.\n2/9 + 5/9 = 7/9\n8/11 - 3/11 = 5/11\nЕсли получилась неправильная дробь, выделяем целую часть.",
  "Частное двух натуральных чисел можно записать дробью: a : b = a/b.\nЧерта дроби — это знак деления.\n3 : 4 = 3/4\n7 : 2 = 7/2 = 3 1/2",
  "Смешанное число состоит из целой и дробной части: 2 3/5.\nНеправильную дробь в смешанное число: делим числитель на знаменатель. Частное — целая часть, остаток — числитель.\n17/5: 17 : 5 = 3 (остаток 2), значит 3 2/5.\nСмешанное в неправильную: (целая × знаменатель + числитель) / знаменатель.\n3 2/5 = (3×5+2)/5 = 17/5.",
  "Складываем отдельно целые части и отдельно дробные.\n2 3/7 + 1 2/7 = 3 5/7\nЕсли дробная часть получилась неправильной, выделяем из неё целую часть и прибавляем к целой.\nПри вычитании, если дробная часть уменьшаемого меньше, занимаем 1 у целой части.\n5 2/7 - 1 4/7 = 4 9/7 - 1 4/7 = 3 5/7"};
void wrapRu(const String& text, std::vector<String>& out, int maxc) {
  String s = text, line = ""; int lc = 0;
  s += "\n";
  String word = ""; int wc = 0;
  const char* p = s.c_str();
  auto flushWord = [&]() {
    if (!wc) return;
    if (lc && lc + 1 + wc > maxc) { out.push_back(line); line = ""; lc = 0; }
    if (lc) { line += " "; lc++; }
    line += word; lc += wc; word = ""; wc = 0;
  };
  while (*p) {
    const char* st = p; uint32_t cp = nextCp(p);
    if (cp == '\n') { flushWord(); out.push_back(line); line = ""; lc = 0; }
    else if (cp == ' ') flushWord();
    else { if (wc >= maxc) { flushWord(); out.push_back(line); line = ""; lc = 0; } for (const char* q = st; q < p; q++) word += *q; wc++; }
  }
  flushWord(); if (lc) out.push_back(line);
}
const char* HKL[20] = {"7", "8", "9", "C", "4", "5", "6", "<", "1", "2", "3", "+", "0", "/", "_", "-", "?", ":", "=", "T"};
void drawHelp() {
  clearBtns(); tft.fillScreen(cBlack); statusBar(); homeBar();
  ruCenter("Помощник", 120, 38, 0xFFFF, 2);
  ruCenter("Пример: 1_2/5+3/5  (_ — пробел)", 120, 64, cGray, 1);
  tft.fillRoundRect(6, 78, 228, 32, 8, cDark2);
  String s = hIn; s.replace(" ", "_"); if (s.length() > 24) s = s.substring(s.length() - 24); s += "|";
  txt(s.c_str(), 14, 94, 2, 0xFFFF, ML_DATUM);
  for (int i = 0; i < 20; i++) {
    int r = i / 4, c = i % 4; int x = 6 + 58 * c, y = 118 + 38 * r;
    uint16_t col = (i == 18) ? cBlue : ((i % 4 == 3 || i == 14 || i == 16 || i == 17) ? cDark3 : cKey);
    if (i == 19) drawBtn(x, y, 54, 34, H_KEY + i, "Теория", cGreen, 2, 0xFFFF, 8, 1);
    else drawBtn(x, y, 54, 34, H_KEY + i, HKL[i], col, 2, 0xFFFF, 8);
  }
}
void drawHres() {
  clearBtns(); tft.fillScreen(cBlack); statusBar(); homeBar();
  ruCenter(hTitle.c_str(), 120, 36, 0xFFFF, 1);
  std::vector<String> w; for (unsigned i = 0; i < hLines.size(); i++) wrapRu(hLines[i], w, 28);
  int maxs = (int)w.size() - 13; if (maxs < 0) maxs = 0; if (hScroll > maxs) hScroll = maxs; if (hScroll < 0) hScroll = 0;
  for (int i = 0; i < 13 && hScroll + i < (int)w.size(); i++) ruDraw(w[hScroll + i].c_str(), 8, 52 + 17 * i, 0xFFFF, 1);
  drawBtn(6, 278, 100, 28, H_BACK, "Назад", cDark3, 2, 0xFFFF, 8, 1);
  drawBtn(120, 278, 52, 28, H_UP, "^", cDark3, 2, 0xFFFF, 8);
  drawBtn(180, 278, 52, 28, H_DN, "v", cDark3, 2, 0xFFFF, 8);
}
void drawTheory() {
  clearBtns(); tft.fillScreen(cBlack); statusBar(); homeBar();
  ruCenter("Теория", 120, 36, 0xFFFF, 2);
  for (int i = 0; i < 7; i++) drawBtn(8, 56 + 36 * i, 224, 32, H_TOPIC + i, TH_T[i], cDark2, 2, 0xFFFF, 8, 1);
}
void openTheory(int i) {
  hLines.clear(); hLines.push_back(String(TH_X[i])); hTitle = TH_T[i]; hScroll = 0; hBack = S_HTHEORY;
  scr = S_HRES; drawHres();
}

// ---------------------------------------------------------------- Flappy
const int FB_G = 248;
float fbY = 120, fbV = 0; int fbPX[3], fbGap[3], fbScore = 0, fbState = 0, fbRnd = 0; bool fbPassed[3]; uint32_t fbT = 0;
int fbNewGap() { return 36 + (int)(hsh(fbScore, fbRnd++, 3) % 114); }
void fbReset() {
  fbY = 120; fbV = 0; fbScore = 0; fbState = 0;
  for (int i = 0; i < 3; i++) { fbPX[i] = 270 + i * 130; fbGap[i] = fbNewGap(); fbPassed[i] = false; }
}
void fbFlap() { if (fbState == 2) { fbReset(); return; } if (fbState == 0) fbState = 1; fbV = -6.4f; }
void fbStep() {
  if (fbState != 1) return;
  fbV += 0.55f; fbY += fbV;
  for (int i = 0; i < 3; i++) {
    fbPX[i] -= 3;
    if (fbPX[i] < -42) { fbPX[i] += 390; fbGap[i] = fbNewGap(); fbPassed[i] = false; }
    if (!fbPassed[i] && fbPX[i] + 36 < 60) { fbPassed[i] = true; fbScore++; }
    if (60 + 9 > fbPX[i] && 60 - 9 < fbPX[i] + 36 && (fbY - 9 < fbGap[i] || fbY + 9 > fbGap[i] + 82)) fbState = 2;
  }
  if (fbY + 10 >= FB_G || fbY < 0) fbState = 2;
  if (fbState == 2 && fbScore > fbBest) { fbBest = fbScore; prefs.putInt("fb", fbBest); }
}
void fbDraw() {
  spr.fillSprite(rgb(112, 197, 206));
  for (int i = 0; i < 3; i++) {
    int x = fbPX[i], g = fbGap[i];
    spr.fillRect(x, 0, 36, g, rgb(94, 190, 50)); spr.fillRect(x - 3, g - 14, 42, 14, rgb(70, 150, 40));
    spr.fillRect(x, g + 82, 36, FB_G - g - 82, rgb(94, 190, 50)); spr.fillRect(x - 3, g + 82, 42, 14, rgb(70, 150, 40));
  }
  spr.fillRect(0, FB_G, 240, 22, rgb(222, 216, 149)); spr.fillRect(0, FB_G, 240, 3, rgb(120, 190, 60));
  int by = (int)fbY;
  spr.fillCircle(60, by, 10, rgb(255, 204, 0)); spr.fillCircle(64, by - 3, 4, 0xFFFF); spr.fillCircle(65, by - 3, 2, 0);
  spr.fillTriangle(68, by + 1, 77, by + 4, 68, by + 7, cOrange);
  spr.setTextDatum(TC_DATUM); spr.setTextColor(0xFFFF);
  spr.drawString(String(fbScore).c_str(), 120, 10, 4);
  if (fbState == 0) spr.drawString("Tap to flap", 120, 90, 2);
  if (fbState == 2) { spr.drawString("Game over", 120, 76, 4); spr.drawString((String("Best ") + String(fbBest) + "   tap to retry").c_str(), 120, 112, 2); }
  spr.pushSprite(0, 24);
}
void drawFlappy() { clearBtns(); tft.fillScreen(cBlack); statusBar(); homeBar(); if (spr8) fbDraw(); }

// ---------------------------------------------------------------- Magisk / dummy apps
void drawDummy() {
  screenTitle(appName(dummyApp)); clearBtns();
  drawIcon(dummyApp, 96, 100);
  txt("Coming soon", 120, 180, 4, 0xFFFF);
  txt("This is a placeholder app.", 120, 214, 2, cGray);
}

// ---------------------------------------------------------------- SD card
bool sdOn = false;
bool sdBegin() { tspi.end(); SPI.begin(18, 19, 23, 5); sdOn = SD.begin(5, SPI, 20000000); return sdOn; }
void sdEnd() { SD.end(); SPI.end(); tspi.begin(25, 39, 32, 33); ts.begin(tspi); sdOn = false; }
String fmName[24]; bool fmDir[24]; uint32_t fmSize[24]; int fmN = 0, fmScroll = 0, twSel = -1; String fmPath = "/"; bool fmOk = true;
bool fmLoad(int mode) {
  fmN = 0; fmScroll = 0; fmOk = sdBegin();
  if (fmOk) {
    String p = fmPath; if (p.length() > 1) p.remove(p.length() - 1);
    File root = SD.open(p.c_str());
    if (!root || !root.isDirectory()) fmOk = false;
    else {
      File f = root.openNextFile();
      while (f && fmN < 24) {
        String n = String(f.name()); bool d = f.isDirectory(); String l = n; l.toLowerCase();
        if (n.length() && n[0] != '.' && (!mode || (!d && ((mode == 1 && l.endsWith(".bin")) || (mode == 2 && l.endsWith(".cys")) || (mode == 3 && l.endsWith(".avi")))))) { fmName[fmN] = n; fmDir[fmN] = d; fmSize[fmN] = f.size(); fmN++; }
        f.close(); f = root.openNextFile();
      }
      root.close();
    }
  }
  sdEnd(); return fmOk;
}
String fmtSize(uint32_t b) {
  char s[16];
  if (b < 1024) snprintf(s, sizeof(s), "%u B", (unsigned)b);
  else if (b < 1048576) snprintf(s, sizeof(s), "%u KB", (unsigned)(b / 1024));
  else snprintf(s, sizeof(s), "%.1f MB", b / 1048576.0);
  return String(s);
}
void fmRows(int y0, uint16_t bg, int idBase, int sel) {
  for (int i = 0; i < 6 && fmScroll + i < fmN; i++) {
    int k = fmScroll + i, y = y0 + 34 * i;
    tft.fillRoundRect(8, y, 224, 30, 8, k == sel ? cBlue : bg);
    tft.fillRoundRect(16, y + 8, 16, 14, 3, fmDir[k] ? cOrange : cGray);
    String n = fmName[k]; if (n.length() > 17) n = n.substring(0, 16) + "~";
    txt(n.c_str(), 40, y + 15, 2, 0xFFFF, ML_DATUM);
    if (!fmDir[k]) txt(fmtSize(fmSize[k]).c_str(), 226, y + 15, 1, cGray, MR_DATUM);
    addBtn(8, y, 224, 30, idBase + i, NULL, 0, 2, 0, 8, 1);
  }
  drawBtn(150, 286, 38, 22, FM_UP, "^", cDark3, 2, 0xFFFF, 6);
  drawBtn(194, 286, 38, 22, FM_DN, "v", cDark3, 2, 0xFFFF, 6);
}
void drawFiles() {
  screenTitle("Files"); clearBtns(); backBtn();
  String p = fmPath; if (p.length() > 26) p = String("...") + p.substring(p.length() - 23);
  txt(p.c_str(), 120, 66, 2, cGray);
  if (!fmOk) { txt("No SD card", 120, 150, 4, 0xFFFF); txt("FAT32, up to 32 GB", 120, 184, 2, cGray); return; }
  if (!fmN) txt("Empty folder", 120, 150, 2, cGray);
  fmRows(82, cDark2, FM_ITEM, -1);
}

// ---------------------------------------------------------------- Magisk
const char* MN[5] = {"Black icons", "No icon labels", "Big lock clock", "Fake fingerprint", "Lock screen styles"};
const char* MD[5] = {"Dark monochrome icons", "Hide app names", "Big clock on lock", "Lock scanner (decor)", "Wallpaper, clock color"};
void drawMagisk() {
  screenTitle(pro ? "Magisk Pro" : "Magisk"); clearBtns(); backBtn();
  txt(pro ? "Installed  v2.0 Pro" : "Installed  v1.0", 120, 70, 2, cGreen);
  card(92, "Modules", String(""), true); addBtn(8, 92, 224, 42, MG_GO, NULL, 0, 2, 0, 8, 1);
  if (pro) { card(140, "Superuser", String(""), true); addBtn(8, 140, 224, 42, MG_GO + 1, NULL, 0, 2, 0, 8, 1); }
  if (pro && (minst & 16)) { card(188, "Customize", String(""), true); addBtn(8, 188, 224, 42, MG_GO + 2, NULL, 0, 2, 0, 8, 1); }
  txt(pro ? "Pro is installed from TWRP." : "Magisk Pro: install it from TWRP.", 120, 262, 1, cGray);
}
void drawMgMod() {
  screenTitle("Modules"); clearBtns(); backBtn();
  int n = pro ? 5 : 2;
  for (int i = 0; i < n; i++) {
    int y = 52 + 48 * i; bool inst = (minst >> i) & 1, on = (mods >> i) & 1;
    tft.fillRoundRect(8, y, 224, 44, 10, cDark2);
    txt(MN[i], 16, y + 14, 2, 0xFFFF, ML_DATUM); txt(MD[i], 16, y + 32, 1, cGray, ML_DATUM);
    if (!inst) drawBtn(168, y + 8, 56, 28, MG_INS + i, "Install", cBlue, 2, 0xFFFF, 14);
    else {
      tft.fillRoundRect(178, y + 10, 44, 24, 12, on ? cGreen : cDark3); tft.fillCircle(on ? 210 : 190, y + 22, 9, 0xFFFF);
      addBtn(150, y, 82, 44, MG_MOD + i, NULL, 0, 2, 0, 10, 1);
    }
  }
}
void modInstall(int i) {
  int y = 52 + 48 * i;
  for (int p = 0; p <= 100; p += 8) {
    tft.fillRoundRect(168, y + 8, 56, 28, 14, cDark3);
    int w = 56 * p / 100; if (w > 8) tft.fillRoundRect(168, y + 8, w, 28, 14, cBlue);
    delay(25);
  }
  minst |= (1 << i); prefs.putUChar("minst", minst); drawMgMod();
}
const char* SUN[4] = {"Settings", "Paint", "Helper", "Minecraft"};
void drawMgSu() {
  screenTitle("Superuser"); clearBtns(); backBtn();
  txt("Demo list of root requests", 120, 66, 2, cGray);
  for (int i = 0; i < 4; i++) {
    int y = 84 + 46 * i; bool on = (suMask >> i) & 1;
    tft.fillRoundRect(8, y, 224, 40, 10, cDark2); txt(SUN[i], 18, y + 20, 2, 0xFFFF, ML_DATUM);
    tft.fillRoundRect(178, y + 8, 44, 24, 12, on ? cGreen : cDark3); tft.fillCircle(on ? 210 : 190, y + 20, 9, 0xFFFF);
    addBtn(150, y, 82, 40, SU_T + i, NULL, 0, 2, 0, 10, 1);
  }
}
void drawMgCust() {
  screenTitle("Customize"); clearBtns(); backBtn();
  const char* wn[4] = {"Aurora", "Sunset", "Forest", "Night"}; const char* cn[4] = {"White", "Yellow", "Cyan", "Pink"};
  tft.fillRoundRect(8, 60, 224, 44, 10, cDark2); txt("Wallpaper", 16, 82, 2, 0xFFFF, ML_DATUM);
  drawBtn(108, 68, 30, 28, CU_WP, "<", cDark3, 2, 0xFFFF, 8); txt(wn[wpv], 160, 82, 2, cGray); drawBtn(198, 68, 28, 28, CU_WP + 1, ">", cDark3, 2, 0xFFFF, 8);
  tft.fillRoundRect(8, 110, 224, 44, 10, cDark2); txt("Clock color", 16, 132, 2, 0xFFFF, ML_DATUM);
  drawBtn(108, 118, 30, 28, CU_CC, "<", cDark3, 2, 0xFFFF, 8); txt(cn[lcol], 160, 132, 2, cGray); drawBtn(198, 118, 28, 28, CU_CC + 1, ">", cDark3, 2, 0xFFFF, 8);
  for (int k = 0; k < 20; k++) tft.fillRect(8, 164 + 4 * k, 224, 4, wpCol(k * 16));
  txt(hhmm().c_str(), 120, 204, 4, lockClockCol());
  if (!(mods & 16)) txt("Turn the module on in Modules", 120, 262, 2, cGray);
}

// ---------------------------------------------------------------- TWRP
void drawTwrp() {
  clearBtns(); tft.fillScreen(rgb(10, 20, 30));
  txt("TWRP", 120, 30, 4, rgb(0, 200, 200)); ruCenter("Пчелкафон", 120, 58, cGray, 1);
  drawBtn(20, 80, 200, 36, TW_FW, "Install firmware (SD)", cDark3, 2, 0xFFFF, 12);
  drawBtn(20, 122, 200, 36, TW_PRO, pro ? "Remove Magisk Pro" : "Install Magisk Pro", cGreen, 2, 0xFFFF, 12);
  drawBtn(20, 164, 200, 36, TW_WIPE, "Wipe modules", cDark3, 2, 0xFFFF, 12);
  drawBtn(20, 206, 200, 36, TW_REBOOT, "Reboot system", cBlue, 2, 0xFFFF, 12);
  txt("Hold BOOT twice at the logo to open", 120, 270, 1, cGray);
}
void drawTwfw() {
  clearBtns(); tft.fillScreen(rgb(10, 20, 30));
  txt("Install firmware", 120, 30, 4, rgb(0, 200, 200)); backBtn();
  if (!fmOk) { txt("No SD card", 120, 150, 4, 0xFFFF); txt("FAT32, up to 32 GB", 120, 184, 2, cGray); return; }
  if (!fmN) { txt("No .bin files in the", 120, 140, 2, cGray); txt("root folder of the SD card", 120, 162, 2, cGray); return; }
  fmRows(60, cDark2, TF_ITEM, twSel);
  if (twSel >= 0) txt("Tap again to install", 120, 274, 2, cOrange);
}
void twInstall(const String& name) {
  tft.fillScreen(rgb(10, 20, 30)); txt("Installing", 120, 90, 4, 0xFFFF); txt(name.c_str(), 120, 126, 2, cGray);
  tft.drawRoundRect(30, 160, 180, 14, 6, 0xFFFF);
  String err = ""; bool done = false;
  if (!sdBegin()) err = "SD card error";
  else {
    File f = SD.open((String("/") + name).c_str());
    if (!f) err = "Cannot open file";
    else {
      size_t sz = f.size();
      if (!Update.begin(sz)) err = "File too big for slot";
      else {
        uint8_t* buf = (uint8_t*)malloc(2048); size_t dn = 0; int last = -1;
        if (!buf) err = "Not enough memory";
        while (!err.length() && f.available()) {
          int n = f.read(buf, 2048);
          if (n <= 0 || Update.write(buf, n) != (size_t)n) { err = "Write failed"; break; }
          dn += n; int pc = (int)(dn * 100 / sz);
          if (pc != last) { last = pc; tft.fillRoundRect(32, 162, 176 * pc / 100, 10, 4, cGreen); }
        }
        if (buf) free(buf);
        if (!err.length()) { if (Update.end(true)) done = true; else err = "Image is not valid"; } else Update.abort();
      }
      f.close();
    }
  }
  sdEnd();
  if (done) { txt("Done. Rebooting...", 120, 214, 2, cGreen); delay(1500); ESP.restart(); }
  else { txt(err.c_str(), 120, 214, 2, cRed); delay(2200); drawTwfw(); }
}

// ---------------------------------------------------------------- .cys scripts (own app format)
static const char* DEMO_CYS = R"CYS(; Clicker: built-in demo of the .cys format
clear 0 0 40
textc 120 40 2 255 204 0 "Clicker"
textc 120 76 1 200 200 200 "Привет! Нажимай на кнопку"
set s 0
loop:
rect 40 110 160 100 255 149 0
textc 120 160 2 255 255 255 "TAP"
rect 80 230 80 40 0 0 40
num 100 232 2 255 255 255 s
tap
if y > 300 goto fin
if y < 110 goto loop
if y > 210 goto loop
add s 1
goto loop
fin:
end
)CYS";
std::vector<String> sl; int sv[26];
int sval(const String& t) { if (t.length() == 1 && t[0] >= 'a' && t[0] <= 'z') return sv[t[0] - 'a']; return (int)t.toInt(); }
int* svar(const String& t) { static int dummy; if (t.length() == 1 && t[0] >= 'a' && t[0] <= 'z') return &sv[t[0] - 'a']; return &dummy; }
void tokenize(const String& line, std::vector<String>& t) {
  t.clear(); String cur = ""; bool q = false;
  for (unsigned i = 0; i < line.length(); i++) {
    char c = line[i];
    if (c == '"') { q = !q; if (!q) { t.push_back(cur); cur = ""; } continue; }
    if (!q && (c == ' ' || c == '\t')) { if (cur.length()) { t.push_back(cur); cur = ""; } }
    else cur += c;
  }
  if (cur.length()) t.push_back(cur);
}
int labelLine(const String& name) {
  for (unsigned i = 0; i < sl.size(); i++) { String l = sl[i]; l.trim(); if (l.length() > 1 && l.endsWith(":") && l.substring(0, l.length() - 1) == name) return (int)i; }
  return -1;
}
bool touchXY(int& x, int& y) {
  if (!ts.touched()) return false;
  TS_Point p = ts.getPoint();
  int u = cal.sw ? p.y : p.x, v = cal.sw ? p.x : p.y;
  x = constrain(map(u, cal.u0, cal.u1, 20, 220), 0, 239); y = constrain(map(v, cal.v0, cal.v2, 20, 300), 0, 319);
  return true;
}
uint32_t cysRnd = 12345;
void runScript(const String& text) {
  sl.clear(); { String cur = ""; for (unsigned i = 0; i < text.length(); i++) { char c = text[i]; if (c == '\n') { sl.push_back(cur); cur = ""; } else if (c != '\r') cur += c; } sl.push_back(cur); }
  for (int i = 0; i < 26; i++) sv[i] = 0;
  tft.fillScreen(cBlack);
  std::vector<String> t; int pc = 0, steps = 0; bool quit = false; String err = "";
  while (pc < (int)sl.size() && !quit) {
    if ((++steps & 31) == 0) { if (digitalRead(0) == LOW) break; delay(1); }
    String line = sl[pc++]; line.trim();
    if (!line.length() || line[0] == ';' || (line.endsWith(":") && line.indexOf(' ') < 0)) continue;
    tokenize(line, t); if (t.empty()) continue;
    String c = t[0]; c.toLowerCase();
    auto V = [&](unsigned i) -> int { return i < t.size() ? sval(t[i]) : 0; };
    auto COL = [&](unsigned i) -> uint16_t { return rgb(V(i), V(i + 1), V(i + 2)); };
    if (c == "end") break;
    else if (c == "clear") tft.fillScreen(COL(1));
    else if (c == "rect") tft.fillRect(V(1), V(2), V(3), V(4), COL(5));
    else if (c == "box") tft.drawRect(V(1), V(2), V(3), V(4), COL(5));
    else if (c == "circle") tft.fillCircle(V(1), V(2), V(3), COL(4));
    else if (c == "ring") tft.drawCircle(V(1), V(2), V(3), COL(4));
    else if (c == "line") tft.drawLine(V(1), V(2), V(3), V(4), COL(5));
    else if (c == "text" && t.size() >= 8) ruDraw(t[7].c_str(), V(1), V(2), COL(4), V(3) < 1 ? 1 : V(3));
    else if (c == "textc" && t.size() >= 8) ruCenter(t[7].c_str(), V(1), V(2), COL(4), V(3) < 1 ? 1 : V(3));
    else if (c == "num" && t.size() >= 8) ruDraw(String(V(7)).c_str(), V(1), V(2), COL(4), V(3) < 1 ? 1 : V(3));
    else if (c == "set" && t.size() >= 3) *svar(t[1]) = V(2);
    else if (c == "add" && t.size() >= 3) *svar(t[1]) += V(2);
    else if (c == "sub" && t.size() >= 3) *svar(t[1]) -= V(2);
    else if (c == "mul" && t.size() >= 3) *svar(t[1]) *= V(2);
    else if (c == "div" && t.size() >= 3) { if (V(2)) *svar(t[1]) /= V(2); }
    else if (c == "mod" && t.size() >= 3) { if (V(2)) *svar(t[1]) %= V(2); }
    else if (c == "rnd" && t.size() >= 3) { cysRnd = cysRnd * 1664525u + 1013904223u + millis(); int m = V(2); *svar(t[1]) = m > 0 ? (int)((cysRnd >> 8) % (uint32_t)m) : 0; }
    else if (c == "wait") { int ms = V(1); for (int w = 0; w < ms && !quit; w += 20) { delay(20); if (digitalRead(0) == LOW) quit = true; } }
    else if (c == "goto" && t.size() >= 2) { int L = labelLine(t[1]); if (L < 0) { err = "No label: " + t[1]; break; } pc = L + 1; }
    else if (c == "if" && t.size() >= 6) {
      int a = V(1), b = V(3); String o = t[2]; bool r = false;
      if (o == "==") r = a == b; else if (o == "!=") r = a != b; else if (o == "<") r = a < b;
      else if (o == ">") r = a > b; else if (o == "<=") r = a <= b; else if (o == ">=") r = a >= b;
      if (r) { int L = labelLine(t[5]); if (L < 0) { err = "No label: " + t[5]; break; } pc = L + 1; }
    }
    else if (c == "poll") {
      int x, y; sv['t' - 'a'] = 0;
      if (touchXY(x, y)) { sv['x' - 'a'] = x; sv['y' - 'a'] = y; sv['t' - 'a'] = 1; if (y >= 304) quit = true; }
    }
    else if (c == "tap") {
      int x = 0, y = 0;
      while (ts.touched() && !quit) { if (digitalRead(0) == LOW) quit = true; delay(5); }
      while (!quit) { if (digitalRead(0) == LOW) { quit = true; break; } if (ts.touched()) { delay(30); if (touchXY(x, y)) break; } delay(5); }
      while (ts.touched()) delay(5);
      if (!quit) { sv['x' - 'a'] = x; sv['y' - 'a'] = y; if (y >= 304) quit = true; }
    }
    else { err = "Unknown: " + c; break; }
  }
  if (err.length()) { tft.fillRect(0, 0, 240, 22, cRed); ruDraw(err.c_str(), 4, 3, 0xFFFF, 1); delay(2500); }
  while (digitalRead(0) == LOW) delay(10);
  delay(150);
}
void runFromSd(const String& name) {
  String text = "";
  if (sdBegin()) {
    File f = SD.open((String("/apps/") + name).c_str());
    if (f) { uint8_t b[256]; int n; while (text.length() < 8000 && (n = f.read(b, 256)) > 0) for (int i = 0; i < n; i++) text += (char)b[i]; f.close(); }
  }
  sdEnd();
  if (!text.length()) { tft.fillScreen(cBlack); txt("Cannot read file", 120, 150, 2, cRed); delay(1500); return; }
  runScript(text);
}
void drawPkg() {
  screenTitle("Apps"); clearBtns(); backBtn();
  drawBtn(8, 58, 224, 30, PK_RUN, "Run demo: Clicker", cBlue, 2, 0xFFFF, 10);
  txt("SD card: /apps/*.cys", 120, 104, 2, cGray);
  if (!fmOk) { txt("No SD card", 120, 170, 2, cGray); return; }
  if (!fmN) txt("No .cys files in /apps", 120, 170, 2, cGray);
  for (int i = 0; i < 5 && fmScroll + i < fmN; i++) {
    int k = fmScroll + i, y = 120 + 32 * i;
    tft.fillRoundRect(8, y, 224, 28, 8, cDark2);
    String n = fmName[k]; if (n.length() > 20) n = n.substring(0, 19) + "~";
    txt(n.c_str(), 16, y + 14, 2, 0xFFFF, ML_DATUM);
    addBtn(8, y, 224, 28, PK_ITEM + i, NULL, 0, 2, 0, 8, 1);
  }
  drawBtn(150, 286, 38, 22, FM_UP, "^", cDark3, 2, 0xFFFF, 6);
  drawBtn(194, 286, 38, 22, FM_DN, "v", cDark3, 2, 0xFFFF, 6);
}

// ---------------------------------------------------------------- video player (MJPEG .avi from SD)
bool tjOut(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bmp) {
  if (y >= tft.height()) return false;
  tft.pushImage(x, y, w, h, bmp); return true;
}
uint32_t rd32(File& f) { uint8_t b[4]; if (f.read(b, 4) != 4) return 0xFFFFFFFFu; return b[0] | (b[1] << 8) | (b[2] << 16) | ((uint32_t)b[3] << 24); }
int playAvi(const String& name) {
  int frames = 0; String err = "";
  if (!sdBegin()) err = "No SD card";
  File f; uint8_t* buf = NULL;
  if (!err.length()) { f = SD.open((String("/video/") + name).c_str()); if (!f) err = "Cannot open file"; }
  if (!err.length()) { buf = (uint8_t*)malloc(40960); if (!buf) err = "Not enough memory"; }
  uint8_t hdr[12];
  if (!err.length() && (f.read(hdr, 12) != 12 || memcmp(hdr, "RIFF", 4) != 0 || memcmp(hdr + 8, "AVI ", 4) != 0)) err = "Not an AVI file";
  if (!err.length()) {
    bool started = false; int vw = 320, vh = 240;
    TJpgDec.setJpgScale(1); TJpgDec.setSwapBytes(true); TJpgDec.setCallback(tjOut);
    uint32_t usPer = 66666, next = millis(); bool quit = false;
    while (!quit && f.available()) {
      char id[4]; if (f.read((uint8_t*)id, 4) != 4) break;
      uint32_t sz = rd32(f); if (sz == 0xFFFFFFFFu) break;
      if (!memcmp(id, "LIST", 4)) {
        char lt[4]; if (f.read((uint8_t*)lt, 4) != 4) break;
        if (!memcmp(lt, "movi", 4)) continue;
        uint32_t end = (uint32_t)f.position() + sz - 4;
        if (!memcmp(lt, "hdrl", 4)) {
          char a[4]; if (f.read((uint8_t*)a, 4) == 4) { rd32(f); if (!memcmp(a, "avih", 4)) { uint32_t us = rd32(f); if (us > 5000 && us < 500000) usPer = us; for (int k = 0; k < 7; k++) rd32(f); uint32_t w = rd32(f), h = rd32(f); if (w > 0 && w < 2000 && h > 0 && h < 2000) { vw = (int)w; vh = (int)h; } } }
        }
        f.seek(end); continue;
      }
      if (!memcmp(id, "idx1", 4)) break;
      uint32_t pad = sz + (sz & 1);
      if (id[2] == 'd' && id[3] == 'c' && sz > 0 && sz <= 40960) {
        if (f.read(buf, sz) != (int)sz) break;
        if (sz & 1) f.seek((uint32_t)f.position() + 1);
        if (!started) { tft.setRotation(vh > vw ? 0 : 1); tft.fillScreen(cBlack); started = true; next = millis(); }
        while (millis() < next && !quit) { if (digitalRead(0) == LOW) quit = true; delay(1); }
        if (millis() > next + 250) next = millis();
        TJpgDec.drawJpg(0, 0, buf, sz); frames++;
        next += usPer / 1000;
      } else f.seek((uint32_t)f.position() + pad);
      if (digitalRead(0) == LOW) quit = true;
    }
    tft.setRotation(0);
  }
  if (buf) free(buf);
  if (f) f.close();
  sdEnd();
  while (digitalRead(0) == LOW) delay(10);
  tft.fillScreen(cBlack);
  if (err.length()) { txt(err.c_str(), 120, 150, 2, cRed); delay(1800); }
  return frames;
}
void drawVideoList() {
  screenTitle("Video"); clearBtns(); backBtn();
  txt("SD: /video/*.avi (MJPEG 320x240)", 120, 62, 1, cGray);
  txt("BOOT button stops playback", 120, 76, 1, cGray);
  if (!fmOk) { txt("No SD card", 120, 170, 2, cGray); return; }
  if (!fmN) txt("No .avi files in /video", 120, 170, 2, cGray);
  for (int i = 0; i < 5 && fmScroll + i < fmN; i++) {
    int k = fmScroll + i, y = 92 + 38 * i;
    tft.fillRoundRect(8, y, 224, 34, 8, cDark2);
    tft.fillTriangle(18, y + 9, 18, y + 25, 31, y + 17, cRed);
    String n = fmName[k]; if (n.length() > 16) n = n.substring(0, 15) + "~";
    txt(n.c_str(), 40, y + 17, 2, 0xFFFF, ML_DATUM);
    txt(fmtSize(fmSize[k]).c_str(), 226, y + 17, 1, cGray, MR_DATUM);
    addBtn(8, y, 224, 34, VD_ITEM + i, NULL, 0, 2, 0, 8, 1);
  }
  drawBtn(150, 286, 38, 22, FM_UP, "^", cDark3, 2, 0xFFFF, 6);
  drawBtn(194, 286, 38, 22, FM_DN, "v", cDark3, 2, 0xFFFF, 6);
}

// ---------------------------------------------------------------- app drawer
int drList[20], nDr = 0;
void buildDrawerList() {
  buildHome(); nDr = 0;
  String f = drFilter; f.toLowerCase();
  for (int i = 0; i < nAll; i++) {
    String n = String(appName(allApps[i])); n.toLowerCase();
    if (!f.length() || n.indexOf(f) >= 0) drList[nDr++] = allApps[i];
  }
}
void drawerBody(int dy, bool reg) {
  if (reg) clearBtns();
  tft.fillRoundRect(0, dy, 240, 340, 18, rgb(14, 14, 18));
  tft.fillRoundRect(8, dy + 12, 224, 28, 14, rgb(52, 52, 56));
  tft.drawCircle(26, dy + 26, 5, 0xFFFF); tft.drawLine(30, dy + 30, 34, dy + 34, 0xFFFF);
  txt(drFilter.length() ? drFilter.c_str() : "Search apps", 46, dy + 26, 2, drFilter.length() ? 0xFFFF : cGray, ML_DATUM);
  if (reg) addBtn(8, 12, 224, 28, DR_SEARCH, NULL, 0, 2, 0, 14, 1);
  if (!nDr) txt("No apps found", 120, dy + 150, 2, cGray);
  for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) {
    int idx = (drRow + r) * 4 + c; if (idx >= nDr) continue;
    int x = 12 + 57 * c, y = dy + 52 + 68 * r;
    drawIcon(drList[idx], x, y);
    if (!(mods & 2)) txt(appName(drList[idx]), x + 24, y + 58, 1, 0xFFFF, TC_DATUM);
    if (reg) addBtn(x - 3, 52 + 68 * r - 3, 54, 66, drList[idx], NULL, 0, 2, 0, 8, 1);
  }
  if ((drRow + 3) * 4 < nDr) txt("v", 120, dy + 296, 2, cGray);
  tft.fillRoundRect(80, dy + 310, 80, 4, 2, 0xFFFF);
}
void openDrawer() {
  drRow = 0; buildDrawerList();
  for (int f = 1; f <= 6; f++) {
    int off = 320 * f / 6;
    tft.setViewport(0, 320 - off, 240, off, false); drawerBody(320 - off, false); tft.resetViewport();
  }
  scr = S_DRAWER; drawerBody(0, true);
}
void closeDrawer() {
  for (int f = 5; f >= 1; f--) {
    int off = 320 * f / 6;
    tft.setViewport(0, 0, 240, 320 - off, false); drawHome(); tft.resetViewport();
    tft.setViewport(0, 320 - off, 240, off, false); drawerBody(320 - off, false); tft.resetViewport();
  }
  scr = S_HOME; drawHome();
}

// ---------------------------------------------------------------- recovery
void drawRecovery() {
  clearBtns(); tft.fillScreen(cBlack);
  txt("Recovery", 120, 28, 4, cRed);
  ruCenter("Пчелкафон", 120, 54, cGray, 1);
  drawBtn(20, 72, 200, 32, R_REBOOT, "Reboot system", cBlue, 2, 0xFFFF, 12);
  drawBtn(20, 108, 200, 32, R_CAL, "Recalibrate touch", cDark3, 2, 0xFFFF, 12);
  drawBtn(20, 144, 200, 32, R_PASS, "Remove passcode", cDark3, 2, 0xFFFF, 12);
  drawBtn(20, 180, 200, 32, R_MAGISK, magisk ? "Uninstall Magisk" : "Install Magisk", cGreen, 2, 0xFFFF, 12);
  drawBtn(20, 216, 200, 32, R_TWRP, twrp ? "Remove TWRP" : "Install TWRP", rgb(0, 130, 130), 2, 0xFFFF, 12);
  drawBtn(20, 252, 200, 32, R_RESET, resetArmed ? "Tap again to confirm" : "Factory reset", resetArmed ? cRed : rgb(120, 40, 40), 2, 0xFFFF, 12);
}
void hexa(int cx, int cy, int r, uint16_t col) {
  int vx[6], vy[6];
  for (int k = 0; k < 6; k++) { float a = k * 1.0471976f + 0.5235988f; vx[k] = cx + (int)(r * cosf(a)); vy[k] = cy + (int)(r * sinf(a)); }
  for (int k = 0; k < 6; k++) tft.fillTriangle(cx, cy, vx[k], vy[k], vx[(k + 1) % 6], vy[(k + 1) % 6], col);
}
int bootAnim() {
  int presses = 0; bool prev = false;
  tft.fillScreen(cBlack);
  const int R = 17, cx = 120, cy = 100; const float D = R * 1.732f;
  txt("BOOT: recovery    BOOT x2: TWRP", 120, 305, 1, cDark3);
  auto poll = [&](int ms) {
    for (int t = 0; t < ms; t += 15) {
      bool low = digitalRead(0) == LOW;
      if (low && !prev) presses++;
      prev = low; delay(15);
    }
  };
  for (int f = 0; f <= 16; f++) {
    for (int k = 0; k < 7; k++) {
      float sc = (f - k * 1.6f) / 4.0f; if (sc <= 0) continue; if (sc > 1) sc = 1;
      int hx = cx, hy = cy;
      if (k > 0) { float a = (k - 1) * 1.0471976f; hx = cx + (int)(D * cosf(a)); hy = cy + (int)(D * sinf(a)); }
      hexa(hx, hy, (int)(R * 0.92f * sc), k == 0 ? cOrange : rgb(255, 204 - k * 6, 0));
    }
    poll(45);
  }
  for (int v = 40; v <= 255; v += 43) { ruCenter("Пчелкафон", 120, 190, rgb(v, v, v), 2); poll(60); }
  poll(250);
  if (presses >= 2) return 2;
  return (presses == 1) ? 1 : 0;
}

// ---------------------------------------------------------------- screens
void drawScreen() {
  switch (scr) {
    case S_LOCK: drawLock(); break;
    case S_PIN: drawPin(); break;
    case S_PAT: drawPat(); break;
    case S_HOME: drawHome(); break;
    case S_CALC: drawCalc(); break;
    case S_CLOCK: drawClock(); break;
    case S_SETT: drawSettings(); break;
    case S_WIFI: drawWifi(); break;
    case S_KB: drawKb(); break;
    case S_PASSCODE: drawPasscode(); break;
    case S_STORE: drawStore(); break;
    case S_PAINT: drawPaint(); break;
    case S_CUBE: drawCube(); break;
    case S_MC: drawMC(); break;
    case S_HELP: drawHelp(); break;
    case S_HRES: drawHres(); break;
    case S_HTHEORY: drawTheory(); break;
    case S_FLAPPY: drawFlappy(); break;
    case S_MAGISK: drawMagisk(); break;
    case S_MGMOD: drawMgMod(); break;
    case S_MGSU: drawMgSu(); break;
    case S_MGCUST: drawMgCust(); break;
    case S_FILES: drawFiles(); break;
    case S_PKG: drawPkg(); break;
    case S_VIDEO: drawVideoList(); break;
    case S_TWRP: drawTwrp(); break;
    case S_TWFW: drawTwfw(); break;
    case S_DUMMY: drawDummy(); break;
    case S_DRAWER: buildDrawerList(); drawerBody(0, true); break;
    case S_RECOVERY: drawRecovery(); break;
    default: break;
  }
}
void freeSprite() { if (spr8) { spr.deleteSprite(); spr8 = false; } }
bool isAppScreen(Screen s) { return s >= S_CALC && s <= S_DUMMY && s != S_KB; }
void goHome() {
  if (scr == S_HOME) return;
  freeSprite();
  if (curApp) zoomClose(curApp);
  scr = S_HOME; drawHome();
}
void launch(int app, int cx, int cy) {
  curApp = app; zoomOpen(cx, cy, appCol(app));
  switch (app) {
    case A_CALC: scr = S_CALC; break;
    case A_CLOCK: scr = S_CLOCK; break;
    case A_SETT: scr = S_SETT; break;
    case A_STORE: scr = S_STORE; break;
    case A_PAINT: scr = S_PAINT; break;
    case A_HELP: scr = S_HELP; break;
    case A_MAGISK: scr = S_MAGISK; break;
    case A_FILES: scr = S_FILES; fmPath = "/"; fmLoad(0); break;
    case A_PKG: scr = S_PKG; fmPath = "/apps/"; fmLoad(2); break;
    case A_VIDEO: scr = S_VIDEO; fmPath = "/video/"; fmLoad(3); break;
    case A_FLAPPY:
      spr.setColorDepth(8); spr8 = spr.createSprite(240, 270) != NULL; fbReset(); scr = S_FLAPPY; break;
    case A_CAM: case A_NOTES: case A_WEATHER: case A_MUSIC: dummyApp = app; scr = S_DUMMY; break;
    case A_CUBE:
      spr.setColorDepth(8); spr8 = spr.createSprite(240, 230) != NULL; scr = S_CUBE; break;
    case A_MC:
      spr.setColorDepth(8); spr8 = spr.createSprite(240, 180) != NULL;
      if (!mcInit) { mcGen(); mcInit = true; }
      if (mcOrbit) mcSetOrbit(false);
      scr = S_MC; break;
  }
  drawScreen();
}
void goSleep() {
  freeSprite(); shade = false; asleep = true; curApp = 0; lockMode = 0; pinBuf = ""; patN = 0;
  if (scr != S_RECOVERY && scr != S_TWRP) scr = S_LOCK;
  ledcWrite(0, 0);
}
void wake() {
  asleep = false; ledcWrite(0, bright);
  if (scr == S_TWRP) drawTwrp(); else if (scr == S_RECOVERY) drawRecovery(); else { scr = S_LOCK; drawLock(); }
}
void goBack() {
  switch (scr) {
    case S_DRAWER: closeDrawer(); break;
    case S_MGMOD: case S_MGSU: case S_MGCUST: scr = S_MAGISK; drawScreen(); break;
    case S_TWFW: scr = S_TWRP; drawScreen(); break;
    case S_FILES:
      if (fmPath.length() > 1) {
        String p = fmPath; p.remove(p.length() - 1); int k = p.lastIndexOf('/'); fmPath = p.substring(0, k + 1);
        fmLoad(false); drawFiles();
      } else goHome();
      break;
    case S_WIFI: case S_PASSCODE: scr = S_SETT; drawScreen(); break;
    case S_KB:
      kbBuf = "";
      if (kbTarget == 5) scr = S_DRAWER; else if (kbTarget >= 2) scr = (lockMode == 0) ? S_LOCK : S_PASSCODE; else scr = S_WIFI;
      lockMode = (scr == S_LOCK) ? 0 : lockMode; drawScreen(); break;
    case S_PIN: case S_PAT:
      pinBuf = ""; patN = 0;
      if (lockMode == 0) scr = S_LOCK; else scr = S_PASSCODE;
      lockMode = 0; drawScreen(); break;
    case S_HRES: scr = hBack; drawScreen(); break;
    case S_HTHEORY: scr = S_HELP; drawScreen(); break;
    default: goHome();
  }
}
// ---------------------------------------------------------------- shade (swipe down from top)
void sTile(int x, int y, int w, int h, int id, const char* l, uint16_t c, int dy, bool reg) {
  tft.fillRoundRect(x, y + dy, w, h, 12, c); txt(l, x + w / 2, y + h / 2 + dy, 2, 0xFFFF);
  if (reg) addBtn(x, y, w, h, id, NULL, 0, 2, 0, 12, 1);
}
void shadeSliderDraw(int dy) {
  tft.fillRoundRect(8, 126 + dy, 224, 48, 12, rgb(52, 52, 56));
  txt("Brightness", 18, 140 + dy, 2, 0xFFFF, ML_DATUM);
  int pos = 24 + (bright - 20) * 192 / 235;
  tft.fillRoundRect(24, 158 + dy, 192, 4, 2, cDark3); tft.fillRoundRect(24, 158 + dy, pos - 24, 4, 2, cBlue);
  tft.fillCircle(pos, 160 + dy, 9, 0xFFFF);
}
void shadeBody(int dy, bool reg) {
  if (reg) clearBtns();
  tft.fillRoundRect(0, dy - 24, 240, SH_H + 24, 20, rgb(30, 30, 34));
  txt(hhmm().c_str(), 14, 26 + dy, 4, 0xFFFF, ML_DATUM);
  ruDraw("Пчелкафон", 14, 44 + dy, cGray, 1);
  txt(dateStr().c_str(), 226, 26 + dy, 2, cGray, MR_DATUM);
  bool on = WiFi.getMode() != WIFI_OFF;
  sTile(8, 72, 70, 46, SH_WIFI, "Wi-Fi", on ? cBlue : rgb(70, 70, 74), dy, reg);
  sTile(85, 72, 70, 46, SH_LOCK, "Lock", rgb(70, 70, 74), dy, reg);
  sTile(162, 72, 70, 46, SH_HOME, "Home", scr == S_LOCK ? rgb(44, 44, 46) : rgb(70, 70, 74), dy, reg && scr != S_LOCK);
  shadeSliderDraw(dy);
  if (reg) addBtn(8, 126, 224, 48, SH_SLIDER, NULL, 0, 2, 0, 12, 1);
  tft.fillRoundRect(100, 186 + dy, 40, 5, 2, cGray);
}
bool shadeAllowed() { return scr != S_BOOT && scr != S_PIN && scr != S_PAT && scr != S_KB && scr != S_RECOVERY && scr != S_TWRP && scr != S_TWFW; }
void openShade() {
  shade = true;
  for (int f = 1; f <= 6; f++) {
    int off = SH_H * f / 6;
    tft.setViewport(0, 0, 240, off, false); shadeBody(off - SH_H, false); tft.resetViewport();
  }
  shadeBody(0, true);
}
void closeShade(bool anim) {
  if (anim && !spr8) {
    for (int f = 5; f >= 1; f--) {
      int off = SH_H * f / 6;
      tft.setViewport(0, off, 240, SH_H - off, false); drawScreen(); tft.resetViewport();
      tft.setViewport(0, 0, 240, off, false); shadeBody(off - SH_H, false); tft.resetViewport();
    }
  }
  shade = false; drawScreen();
}
void shadeAct(int id) {
  if (id == SH_WIFI) {
    if (WiFi.getMode() != WIFI_OFF) { WiFi.disconnect(true); WiFi.mode(WIFI_OFF); }
    else { WiFi.mode(WIFI_STA); if (wSsid.length()) { if (wPass.length()) WiFi.begin(wSsid.c_str(), wPass.c_str()); else WiFi.begin(wSsid.c_str()); } }
    shadeBody(0, true);
  } else if (id == SH_LOCK) {
    shade = false; freeSprite(); curApp = 0; scr = S_LOCK; drawLock();
  } else if (id == SH_HOME) {
    shade = false; if (scr == S_HOME) drawHome(); else goHome();
  }
}
void saveLock(int type, const String& code) {
  lockType = type; lockHash = type ? hashStr(String((type == 1 || type == 3) ? "P" : (type == 2 || type == 5) ? "G" : "W") + code) : 0;
  prefs.putUChar("lt", lockType); prefs.putUInt("lh", lockHash);
  lockMode = 0; scr = S_PASSCODE; drawPasscode(); toast(type ? "Passcode set" : "Passcode off");
}
void pinDone() {
  if (lockMode == 0) {
    if (hashStr(String("P") + pinBuf) == lockHash) { pinBuf = ""; slideUnlock(); } else shakeDots();
  } else if (lockMode == 1) { pinFirst = pinBuf; pinBuf = ""; lockMode = 2; drawPin(); }
  else {
    if (pinBuf == pinFirst) saveLock(pinLen == 6 ? 3 : 1, pinBuf);
    else { shakeDots(); lockMode = 1; pinFirst = ""; drawPin(); }
  }
}
// ---------------------------------------------------------------- buttons dispatch
String patFirst = "";
void patDone2() {
  String s = patString();
  if (patN < (patGrid == 4 ? 6 : 4)) { patMsg = patGrid == 4 ? "Connect at least 6 dots" : "Connect at least 4 dots"; drawPatMsg(); drawPatDots(cRed); delay(450); patN = 0; patMsg = ""; drawPatMsg(); drawPatDots(0xFFFF); return; }
  if (lockMode == 0) {
    if (hashStr(String("G") + s) == lockHash) { patN = 0; patMsg = ""; slideUnlock(); }
    else { patMsg = "Wrong pattern"; drawPatMsg(); drawPatDots(cRed); delay(450); patN = 0; patMsg = ""; drawPatMsg(); drawPatDots(0xFFFF); }
  } else if (lockMode == 1) { patFirst = s; patN = 0; lockMode = 2; patMsg = ""; drawPat(); }
  else {
    if (s == patFirst) { patN = 0; patMsg = ""; saveLock(patGrid == 4 ? 5 : 2, s); }
    else { patMsg = "Did not match"; drawPatMsg(); drawPatDots(cRed); delay(450); patN = 0; lockMode = 1; patMsg = ""; drawPat(); }
  }
}
void startUnlock() {
  lockMode = 0;
  if (lockType == 0) slideUnlock();
  else if (lockType == 1 || lockType == 3) { pinLen = lockType == 3 ? 6 : 4; pinBuf = ""; scr = S_PIN; drawPin(); }
  else if (lockType == 2 || lockType == 5) { patGrid = lockType == 5 ? 4 : 3; patN = 0; patMsg = ""; scr = S_PAT; drawPat(); }
  else kbOpen(2);
}
void fpScan() {
  for (int r = 6; r <= 22; r += 2) { tft.drawCircle(120, 246, r, cGreen); delay(30); }
  delay(150); startUnlock();
}
void onBtn(int id) {
  if (shade) { shadeAct(id); return; }
  if (id == B_BACK) { goBack(); return; }
  if (scr == S_HOME) {
    if (id >= A_CALC && id <= A_VIDEO) { int cx, cy; iconCenter(id, cx, cy); launch(id, cx, cy); }
    else if (id == HQ_WIFI) { toggleWifi(); drawHome(); }
    else if (id == HQ_LOCK) { curApp = 0; scr = S_LOCK; drawLock(); }
    else if (id == HQ_SLEEP) goSleep();
    else if (id == HQ_LIGHT) flashlight();
    else if (id == HQ_SEARCH) openDrawer();
    return;
  }
  switch (scr) {
    case S_PIN:
      if (id == P_CANCEL) { goBack(); }
      else if (id == P_DEL) { if (pinBuf.length()) pinBuf.remove(pinBuf.length() - 1); drawPinDots(0, 0xFFFF); }
      else if (id >= P_DIG && id <= P_DIG + 9 && (int)pinBuf.length() < pinLen) {
        pinBuf += String(id - P_DIG); drawPinDots(0, 0xFFFF); if ((int)pinBuf.length() == pinLen) { delay(120); pinDone(); }
      }
      break;
    case S_PAT: if (id == P_CANCEL) goBack(); break;
    case S_CALC:
      if (id >= CK && id < CK + 19) { int i = id - CK; calcInput(i == 1 ? '~' : CL[i][0]); }
      break;
    case S_CLOCK:
      if (id == W_GO) { if (swRun) swAcc += millis() - swStart; else swStart = millis(); swRun = !swRun; drawClock(); }
      else if (id == W_RESET) { swRun = false; swAcc = 0; nLaps = 0; drawClock(); }
      else if (id == W_LAP && swRun) {
        if (nLaps == 4) { for (int i = 0; i < 3; i++) laps[i] = laps[i + 1]; nLaps = 3; }
        laps[nLaps++] = swNow(); drawClock();
      }
      break;
    case S_SETT:
      if (id == ST_WIFI) { scr = S_WIFI; if (!nNets && !scanning) startScan(); drawWifi(); }
      else if (id == ST_PASS) { scr = S_PASSCODE; drawPasscode(); }
      else if (id == ST_HP) { adjustTime(3600); drawSettings(); }
      else if (id == ST_MP) { adjustTime(60); drawSettings(); }
      else if (id == ST_TZP || id == ST_TZM) { tzH += (id == ST_TZP) ? 1 : -1; if (tzH > 14) tzH = -12; if (tzH < -12) tzH = 14; prefs.putChar("tz", tzH); drawSettings(); }
      break;
    case S_PASSCODE:
      if (id == PC_OFF) saveLock(0, "");
      else if (id == PC_PIN || id == PC_PIN6) { pinLen = id == PC_PIN6 ? 6 : 4; lockMode = 1; pinBuf = ""; scr = S_PIN; drawPin(); }
      else if (id == PC_PASS) { lockMode = 1; kbOpen(3); }
      else if (id == PC_PAT || id == PC_PAT4) { patGrid = id == PC_PAT4 ? 4 : 3; lockMode = 1; patN = 0; patMsg = ""; scr = S_PAT; drawPat(); }
      break;
    case S_WIFI:
      if (id == WF_SCAN) { startScan(); drawWifi(); }
      else if (id == WF_UP) { if (netScroll > 0) { netScroll--; drawWifi(); } }
      else if (id == WF_DOWN) { if (netScroll + 5 < nNets) { netScroll++; drawWifi(); } }
      else if (id == WF_OTHER) kbOpen(1);
      else if (id == WF_DISC) { WiFi.disconnect(); wSsid = ""; wPass = ""; prefs.putString("ws", ""); prefs.putString("wp", ""); drawWifi(); }
      else if (id >= WF_NET && id < WF_NET + 5) {
        int i = netScroll + (id - WF_NET);
        if (i < nNets) { wSsid = nets[i].ssid; if (nets[i].enc) kbOpen(0); else wifiConnect(wSsid, ""); }
      }
      break;
    case S_KB:
      if (id >= K_KEY && id < K_KEY + nKeys) {
        if (kbBuf.length() < 40) kbBuf += String(kbCh[id - K_KEY]);
        if (kbShift && !kbNum) { kbShift = false; drawKb(); } else drawKbField();
      }
      else if (id == K_SHIFT) { if (!kbNum) { kbShift = !kbShift; drawKb(); } }
      else if (id == K_NUM) { kbNum = !kbNum; drawKb(); }
      else if (id == K_SPACE) { kbBuf += " "; drawKbField(); }
      else if (id == K_DEL) { if (kbBuf.length()) kbBuf.remove(kbBuf.length() - 1); drawKbField(); }
      else if (id == K_EYE) { kbHide = !kbHide; drawKb(); }
      else if (id == K_CANCEL) goBack();
      else if (id == K_OK) {
        if (kbTarget == 1) { if (kbBuf.length()) { wSsid = kbBuf; kbOpen(0); } }
        else if (kbTarget == 0) wifiConnect(wSsid, kbBuf);
        else if (kbTarget == 5) { drFilter = kbBuf; kbBuf = ""; drRow = 0; scr = S_DRAWER; drawScreen(); }
        else if (kbTarget == 2) {
          if (hashStr(String("W") + kbBuf) == lockHash) { kbBuf = ""; slideUnlock(); }
          else { kbBuf = ""; drawKb(); txt("Wrong password", 120, 120, 2, cRed); }
        } else if (kbTarget == 3) {
          if (kbBuf.length() < 4) txt("At least 4 characters", 120, 120, 2, cRed);
          else { pwFirst = kbBuf; kbOpen(4); }
        } else {
          if (kbBuf == pwFirst) { String pw = kbBuf; kbBuf = ""; saveLock(4, pw); }
          else { kbOpen(3); txt("Did not match", 120, 120, 2, cRed); }
        }
      }
      break;
    case S_STORE:
      if (id >= GET0 && id < GET0 + 5) {
        int i = id - GET0;
        if (installed & (1 << i)) launch(storeApp(i), 200, 54 + 50 * i + 24); else storeInstall(i);
      }
      break;
    case S_PAINT:
      if (id == PT_CLEAR) clearCanvas();
      else if (id == PT_SMALL) { if (pSize > 0) pSize--; drawPaintBar(); }
      else if (id == PT_BIG) { if (pSize < 3) pSize++; drawPaintBar(); }
      else if (id >= PT_COL && id < PT_COL + 8) { pCol = palette(id - PT_COL); drawRings(); drawPaintBar(); }
      break;
    case S_CUBE: break;
    case S_MC:
      if (id == MC_L + 101) { mcSetOrbit(!mcOrbit); drawMC(); }
      else if (id == MC_PL) { mcPlace(); }
      else if (id == MC_L + 100) { mcBreak(); }
      else if (id == MC_X) goHome();
      else if (id >= MC_SLOT && id < MC_SLOT + 6) { mcSel = id - MC_SLOT; drawHotbar(); }
      break;
    case S_HELP:
      if (id >= H_KEY && id < H_KEY + 20) {
        int i = id - H_KEY; char c = HKL[i][0];
        if (i == 19) { scr = S_HTHEORY; drawTheory(); }
        else if (c == 'C') { hIn = ""; drawHelp(); }
        else if (c == '<') { if (hIn.length()) hIn.remove(hIn.length() - 1); drawHelp(); }
        else if (c == '=') { helperSolve(hIn); hBack = S_HELP; scr = S_HRES; drawHres(); }
        else { if (hIn.length() < 30) hIn += String(c == '_' ? ' ' : c); drawHelp(); }
      }
      break;
    case S_DRAWER:
      if (id == DR_SEARCH) { kbOpen(5); kbBuf = drFilter; drawKbField(); }
      else if (id >= A_CALC && id <= A_VIDEO) {
        int cx = 120, cy = 160;
        for (int i = 0; i < nb; i++) if (btns[i].id == id) { cx = btns[i].x + 27; cy = btns[i].y + 27; break; }
        launch(id, cx, cy);
      }
      break;
    case S_LOCK:
      if (id == LK_FP) fpScan();
      break;
    case S_MAGISK:
      if (id >= MG_GO && id < MG_GO + 3) { scr = id == MG_GO ? S_MGMOD : id == MG_GO + 1 ? S_MGSU : S_MGCUST; drawScreen(); }
      break;
    case S_MGMOD:
      if (id >= MG_INS && id < MG_INS + 5) modInstall(id - MG_INS);
      else if (id >= MG_MOD && id < MG_MOD + 5) { mods ^= (1 << (id - MG_MOD)); prefs.putUChar("mod", mods); drawMgMod(); }
      break;
    case S_MGSU:
      if (id >= SU_T && id < SU_T + 4) { suMask ^= (1 << (id - SU_T)); prefs.putUChar("su", suMask); drawMgSu(); }
      break;
    case S_MGCUST:
      if (id == CU_WP) wpv = (wpv + 3) % 4; else if (id == CU_WP + 1) wpv = (wpv + 1) % 4;
      else if (id == CU_CC) lcol = (lcol + 3) % 4; else if (id == CU_CC + 1) lcol = (lcol + 1) % 4;
      prefs.putUChar("wpv", wpv); prefs.putUChar("lcol", lcol); drawMgCust();
      break;
    case S_FILES:
      if (id >= FM_ITEM && id < FM_ITEM + 6) {
        int k = fmScroll + id - FM_ITEM;
        if (k < fmN && fmDir[k]) { fmPath += fmName[k] + "/"; fmLoad(false); drawFiles(); }
      } else if (id == FM_UP) { if (fmScroll > 0) { fmScroll -= 3; if (fmScroll < 0) fmScroll = 0; drawFiles(); } }
      else if (id == FM_DN) { if (fmScroll + 6 < fmN) { fmScroll += 3; drawFiles(); } }
      break;
    case S_TWRP:
      if (id == TW_FW) { twSel = -1; fmPath = "/"; fmLoad(true); scr = S_TWFW; drawTwfw(); }
      else if (id == TW_PRO) {
        pro = !pro; if (pro) magisk = true; else { mods &= 3; minst &= 3; }
        prefs.putUChar("pro", pro); prefs.putUChar("mg", magisk); prefs.putUChar("mod", mods); prefs.putUChar("minst", minst); drawTwrp();
      }
      else if (id == TW_WIPE) { mods = 0; minst = 0; prefs.putUChar("mod", 0); prefs.putUChar("minst", 0); drawTwrp(); }
      else if (id == TW_REBOOT) ESP.restart();
      break;
    case S_VIDEO:
      if (id >= VD_ITEM && id < VD_ITEM + 5) { int k = fmScroll + id - VD_ITEM; if (k < fmN && !fmDir[k]) { playAvi(fmName[k]); fmLoad(3); drawVideoList(); } }
      else if (id == FM_UP) { if (fmScroll > 0) { fmScroll -= 3; if (fmScroll < 0) fmScroll = 0; drawVideoList(); } }
      else if (id == FM_DN) { if (fmScroll + 5 < fmN) { fmScroll += 3; drawVideoList(); } }
      break;
    case S_PKG:
      if (id == PK_RUN) { runScript(String(DEMO_CYS)); drawPkg(); }
      else if (id >= PK_ITEM && id < PK_ITEM + 5) { int k = fmScroll + id - PK_ITEM; if (k < fmN && !fmDir[k]) { runFromSd(fmName[k]); fmLoad(2); drawPkg(); } }
      else if (id == FM_UP) { if (fmScroll > 0) { fmScroll -= 3; if (fmScroll < 0) fmScroll = 0; drawPkg(); } }
      else if (id == FM_DN) { if (fmScroll + 5 < fmN) { fmScroll += 3; drawPkg(); } }
      break;
    case S_TWFW:
      if (id >= TF_ITEM && id < TF_ITEM + 6) {
        int k = fmScroll + id - TF_ITEM;
        if (k < fmN) { if (twSel == k) twInstall(fmName[k]); else { twSel = k; drawTwfw(); } }
      } else if (id == FM_UP) { if (fmScroll > 0) { fmScroll -= 3; if (fmScroll < 0) fmScroll = 0; drawTwfw(); } }
      else if (id == FM_DN) { if (fmScroll + 6 < fmN) { fmScroll += 3; drawTwfw(); } }
      break;
    case S_RECOVERY:
      if (id == R_REBOOT) ESP.restart();
      else if (id == R_CAL) { calibrate(); drawRecovery(); }
      else if (id == R_PASS) { lockType = 0; lockHash = 0; prefs.putUChar("lt", 0); prefs.putUInt("lh", 0); toast("Passcode removed"); }
      else if (id == R_MAGISK) { magisk = !magisk; if (!magisk) { mods = 0; minst = 0; pro = false; } prefs.putUChar("mg", magisk); prefs.putUChar("mod", mods); prefs.putUChar("minst", minst); prefs.putUChar("pro", pro); drawRecovery(); }
      else if (id == R_TWRP) { twrp = !twrp; prefs.putUChar("twrp", twrp); drawRecovery(); }
      else if (id == R_RESET) { if (resetArmed) { prefs.clear(); ESP.restart(); } else { resetArmed = true; drawRecovery(); } }
      break;
    case S_HRES:
      if (id == H_BACK) { scr = hBack; drawScreen(); }
      else if (id == H_UP) { hScroll -= 4; drawHres(); }
      else if (id == H_DN) { hScroll += 4; drawHres(); }
      break;
    case S_HTHEORY:
      if (id >= H_TOPIC && id < H_TOPIC + 7) openTheory(id - H_TOPIC);
      break;
    default: break;
  }
}

// ---------------------------------------------------------------- touch
void calibrate() {
  const int pts[3][2] = {{20, 20}, {220, 20}, {20, 300}}; TS_Point p[3];
  for (int i = 0; i < 3; i++) {
    tft.fillScreen(cBlack); txt("Tap the dot", 120, 160, 4, 0xFFFF); tft.fillCircle(pts[i][0], pts[i][1], 6, cRed);
    while (ts.touched()) delay(20);
    while (!ts.touched()) delay(20);
    delay(80); p[i] = ts.getPoint();
    while (ts.touched()) delay(20);
    delay(300);
  }
  cal.sw = abs(p[1].x - p[0].x) < abs(p[1].y - p[0].y);
  cal.u0 = cal.sw ? p[0].y : p[0].x; cal.u1 = cal.sw ? p[1].y : p[1].x;
  cal.v0 = cal.sw ? p[0].x : p[0].y; cal.v2 = cal.sw ? p[2].x : p[2].y;
  prefs.putBytes("cal", &cal, sizeof(cal)); calOk = true;
}
bool tDown = false; int tx = 0, ty = 0, sx = 0, sy = 0, lx = 0, ly = 0, missCnt = 0, heldIdx = -1, heldId = -1;
bool dragView = false, sliding2 = false;
bool isHoldId(int id) { return scr == S_MC && (id == MC_L || id == MC_F || id == MC_R || id == MC_B || id == MC_J); }

void setBright(int x) {
  int v = 20 + (x - 24) * 235 / 192; if (v < 20) v = 20; if (v > 255) v = 255;
  bright = v; ledcWrite(0, bright);
  if (shade) shadeSliderDraw(0); else drawSlider();
}
void onDown(int x, int y) {
  heldIdx = hitBtn(x, y); heldId = heldIdx >= 0 ? btns[heldIdx].id : -1;
  if (heldIdx >= 0 && heldId != ST_SLIDER && heldId != SH_SLIDER) paintBtn(heldIdx, true);
  sliding2 = (scr == S_SETT && heldId == ST_SLIDER) || (shade && heldId == SH_SLIDER);
  if (sliding2) setBright(x);
  if (shade) return;
  dragView = (scr == S_MC && y >= 26 && y < 206);
  if (scr == S_FLAPPY && y >= 24 && y < 296) fbFlap();
  if (scr == S_MC && mcOrbit && heldId != MC_L + 101 && heldId != MC_X && heldId != MC_PL && heldId != MC_L + 100 && !(heldId >= MC_SLOT && heldId < MC_SLOT + 6)) mcSetOrbit(false);
  if (scr == S_PAT) { patN = 0; patMsg = ""; drawPatMsg(); drawPatDots(0xFFFF); patAdd(x, y); }
  if (scr == S_PAINT && x >= 6 && x < 234 && y >= 58 && y < 264) { paintSeg(x, y, x, y); pLx = x; pLy = y; } else pLx = -1;
  if (scr == S_MC && heldId == MC_J && onGround) { pvy = 8.0f; onGround = false; }
}
void onMove(int x, int y) {
  if (heldIdx >= 0 && hitBtn(x, y) != heldIdx) { int i = heldIdx; heldIdx = -1; heldId = -1; if (btns[i].kind == 0) paintBtn(i, false); }
  if (shade) { if (sliding2) setBright(x); return; }
  if (scr == S_PAT) patAdd(x, y);
  if (sliding2) setBright(x);
  if (scr == S_PAINT && pLx >= 0) { if (x >= 6 && x < 234 && y >= 58 && y < 264) { paintSeg(pLx, pLy, x, y); pLx = x; pLy = y; } else pLx = -1; }
  if (scr == S_MC && dragView) { mcYaw += (x - lx) * 0.014f; mcPit -= (y - ly) * 0.012f; if (mcPit > 1.3f) mcPit = 1.3f; if (mcPit < -1.3f) mcPit = -1.3f; mcDirty = true; }
  if (scr == S_CUBE) { cay += (x - lx) * 0.02f; cax += (y - ly) * 0.02f; }
}
void onUp(int x, int y) {
  int i = heldIdx, id = heldId; heldIdx = -1; heldId = -1;
  if (sliding2) { sliding2 = false; prefs.putUChar("br", bright); return; }
  if (shade) {
    if (sy - y > 30 || (i < 0 && y > SH_H)) { closeShade(true); return; }
    if (i >= 0 && i < nb && btns[i].id == id && hitBtn(x, y) == i) shadeAct(id);
    return;
  }
  if (sy <= 20 && y - sy >= 35 && shadeAllowed()) { openShade(); return; }
  if (scr == S_HOME && sy >= 292 && sy - y >= 25) { openDrawer(); return; }
  if (scr == S_DRAWER && abs(y - sy) >= 40) {
    if (sy - y >= 40) { if ((drRow + 3) * 4 < nDr) { drRow++; drawScreen(); } }
    else { if (drRow > 0) { drRow--; drawScreen(); } else closeDrawer(); }
    return;
  }
  if (scr == S_PAT && patN) { patDone2(); return; }
  if (scr == S_LOCK && sy - y > 50) {
    startUnlock();
    return;
  }
  if (isAppScreen(scr) && sy >= 292 && sy - y >= 25) { goHome(); return; }
  if (scr == S_MC && dragView && abs(x - sx) < 8 && abs(y - sy) < 8) { mcBreak(); return; }
  if (i >= 0 && i < nb && btns[i].id == id) {
    if (btns[i].kind == 0) paintBtn(i, false);
    if (hitBtn(x, y) == i && !isHoldId(id)) onBtn(id);
    else if (btns[i].kind == 1 && scr == S_HOME) drawHome();
  }
}
void touchPoll() {
  bool t = ts.touched();
  if (t) {
    TS_Point p = ts.getPoint();
    int u = cal.sw ? p.y : p.x, v = cal.sw ? p.x : p.y;
    int x = constrain(map(u, cal.u0, cal.u1, 20, 220), 0, 239), y = constrain(map(v, cal.v0, cal.v2, 20, 300), 0, 319);
    missCnt = 0;
    if (!tDown) { tDown = true; sx = tx = lx = x; sy = ty = ly = y; onDown(x, y); }
    else { tx = x; ty = y; onMove(x, y); lx = x; ly = y; }
  } else if (tDown && ++missCnt >= 3) { tDown = false; missCnt = 0; onUp(tx, ty); }
}

// ---------------------------------------------------------------- periodic work
uint32_t lastLoop = 0, pulseT = 0;
void tick() {
  scanPoll(); connectPoll(); ntpPoll();
  if (toastUntil && millis() > toastUntil) {
    toastUntil = 0;
    if (!shade && (scr == S_WIFI || scr == S_PASSCODE || scr == S_SETT || scr == S_STORE || scr == S_RECOVERY || scr == S_TWRP)) drawScreen();
  }
  if (shade) return;
  uint32_t now = millis();
  float dt = (now - lastLoop) / 1000.0f; lastLoop = now; if (dt > 0.08f) dt = 0.08f;
  int mn = nowSec() / 60;
  if (mn != lastMin) {
    lastMin = mn;
    if (scr == S_LOCK) drawLock();
    else if (scr == S_HOME) { wallpaperRegion(0, 24); statusBar(); }
  }
  if (scr == S_LOCK && now - pulseT > 60) { pulseT = now; drawLockHint(150 + (int)(90 * sinf(now * 0.004f))); }
  if (scr == S_CLOCK && swRun && now - swDraw > 100) { swDraw = now; drawSwTime(); }
  if (scr == S_CUBE && spr8 && now - cubeT > 30) {
    cubeT = now; if (!tDown) { cay += cvy; cax += cvx; } renderCube();
  }
  if (scr == S_FLAPPY && spr8 && now - fbT > 30) { fbT = now; fbStep(); fbDraw(); }
  if (scr == S_MC && spr8) {
    if (tDown) {
      if (heldId == MC_F) mcMove(1, 0, dt); else if (heldId == MC_B) mcMove(-1, 0, dt);
      else if (heldId == MC_L) mcMove(0, -1, dt); else if (heldId == MC_R) mcMove(0, 1, dt);
    }
    if (mcOrbit) mcOrbitStep(dt); else mcPhysics(dt);
    if (mcDirty && now - mcT > 40) { mcT = now; mcDirty = false; mcRender(); }
  }
}

// ---------------------------------------------------------------- setup / loop
void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  tft.init(); tft.setRotation(0); tft.fillScreen(cBlack);
  ledcSetup(0, 5000, 8); ledcAttachPin(21, 0);
  prefs.begin("cyd");
  calOk = prefs.getBytes("cal", &cal, sizeof(cal)) == sizeof(cal);
  installed = prefs.getUChar("inst", 0); lockType = prefs.getUChar("lt", 0); lockHash = prefs.getUInt("lh", 0);
  tzH = prefs.getChar("tz", 3); bright = prefs.getUChar("br", 200);
  magisk = prefs.getUChar("mg", 0); mods = prefs.getUChar("mod", 0); fbBest = prefs.getInt("fb", 0);
  pro = prefs.getUChar("pro", 0); twrp = prefs.getUChar("twrp", 0); minst = prefs.getUChar("minst", mods); mods &= minst;
  suMask = prefs.getUChar("su", 0); wpv = prefs.getUChar("wpv", 0); lcol = prefs.getUChar("lcol", 0);
  wSsid = prefs.getString("ws", ""); wPass = prefs.getString("wp", "");
  ledcWrite(0, bright);
  tspi.begin(25, 39, 32, 33); ts.begin(tspi);
  ruInit();
  int rec = bootAnim();
  if (!calOk) calibrate();
  WiFi.mode(WIFI_STA);
  if (wSsid.length()) { if (wPass.length()) WiFi.begin(wSsid.c_str(), wPass.c_str()); else WiFi.begin(wSsid.c_str()); }
  if (rec == 2 && twrp) { scr = S_TWRP; drawTwrp(); }
  else if (rec >= 1) { scr = S_RECOVERY; drawRecovery(); }
  else { scr = S_LOCK; drawLock(); }
  lastLoop = millis(); btnWas = (digitalRead(0) == LOW);
}
void loop() {
  bool b = digitalRead(0) == LOW;
  if (b && !btnWas) { delay(30); if (digitalRead(0) == LOW) { if (asleep) wake(); else goSleep(); } }
  btnWas = b;
  if (asleep) { delay(30); return; }
  touchPoll();
  tick();
  delay(4);
}
