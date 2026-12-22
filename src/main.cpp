#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <Preferences.h>
#include <WiFi.h>
#include <FS.h>
#include <LittleFS.h>
#include <math.h>
#include <vector>

TFT_eSPI tft;
SPIClass tspi(VSPI);
XPT2046_Touchscreen ts(33, 36);
Preferences prefs;

enum Screen {
  SPLASH, LOCK, HOME, CALC, WATCH, SETTINGS,
  WIFI_LIST, WIFI_KB, CUBE3D, MINECRAFT, FLAPPY, INSTALLER
};
Screen scr = SPLASH;

struct Cal { int sw, u0, u1, v0, v2; } cal;
int bright = 200;
int baseMin = 561;
int lastMin = -1;
bool swRun = false;
uint32_t swStart = 0, swAcc = 0, swDraw = 0;
bool langRU = true;

String cur = "0";
double acc = 0;
char op = 0;
bool fresh = true;

String wifiSSID = "", wifiPass = "", inputBuf = "";
bool shiftOn = false, numMode = false, showPass = false;
String kbTarget = "wifi";
std::vector<String> wifiNets;
int wifiScroll = 0;

float cubeAngle = 0.0f;
uint32_t cubeTimer = 0;

static const int MC_W = 4, MC_H = 3, MC_D = 4;
uint8_t mcWorld[MC_W][MC_H][MC_D];
float camX = 2.0f, camY = 2.5f, camZ = 4.5f, camYaw = 0.0f, camPitch = 0.3f;

// Flappy
float birdY = 120.0f;
float birdVY = 0.0f;
int pipeX = 240;
int pipeGapY = 70;
int pipeGapH = 80;
int score = 0;
bool flappyRunning = false;
uint32_t flappyTimer = 0;

// Батарея
const int BAT_PIN = 34;
int batteryPct = 100;
bool charging = false;
bool usbPowered = false;
uint32_t lastBat = 0;

int nowMin() { return (baseMin + millis() / 60000) % 1440; }
String hhmm() { char b[6]; snprintf(b, 6, "%d:%02d", nowMin() / 60, nowMin() % 60); return b; }
const char* tr(const char* en, const char* ru) { return langRU ? ru : en; }

void text(const String &s, int x, int y, int font, uint16_t fg, uint16_t bg) {
  tft.setTextDatum(MC_DATUM); tft.setTextColor(fg, bg); tft.drawString(s, x, y, font);
}
void button(int x, int y, int w, int h, const String &s, uint16_t c) {
  tft.fillRoundRect(x, y, w, h, 10, c); text(s, x + w / 2, y + h / 2, 4, TFT_WHITE, c);
}
void gradient() {
  for (int y = 0; y < 320; y++)
    tft.drawFastHLine(0, y, 240, tft.color565(30 + y / 3, 40, 160 - y / 5));
}
void homeBar() { tft.fillRoundRect(70, 305, 100, 5, 2, TFT_WHITE); }
void chrome(const char *title) {
  tft.fillScreen(TFT_BLACK);
  text(hhmm(), 30, 10, 2, TFT_WHITE, TFT_BLACK);
  tft.drawRoundRect(205, 4, 26, 12, 3, TFT_WHITE);
  tft.fillRect(207, 6, 20, 8, TFT_GREEN);
  text(title, 120, 40, 4, TFT_WHITE, TFT_BLACK);
  homeBar();
}
void drawBatterySmall(int x, int y) {
  tft.drawRoundRect(x, y, 26, 12, 3, TFT_WHITE);
  int bw = batteryPct * 20 / 100;
  tft.fillRect(x + 2, y + 2, bw, 8, batteryPct > 20 ? TFT_GREEN : TFT_RED);
  if (charging) tft.drawString("+", x + 30, y - 2, 2);
}

void drawSplash() { tft.fillScreen(TFT_BLACK); text("ESP OS", 120, 130, 6, TFT_WHITE, TFT_BLACK); }
void drawLock() {
  gradient();
  tft.setTextColor(TFT_WHITE); tft.setTextDatum(MC_DATUM);
  tft.drawString(hhmm(), 120, 80, 6);
  tft.drawString(tr("Swipe up", "Свайп вверх"), 120, 285, 2);
  drawBatterySmall(190, 4);
  homeBar();
}
void drawHome() {
  gradient();
  tft.setTextColor(TFT_WHITE); tft.setTextDatum(MC_DATUM);
  tft.drawString(hhmm(), 30, 10, 2);
  drawBatterySmall(190, 4);
  button(14, 40, 60, 60, "+-", 0xFCA0);
  button(90, 40, 60, 60, "00", 0x2104);
  button(166, 40, 60, 60, "@", 0x8410);
  button(14, 150, 60, 60, "Wi", 0x05E0);
  button(90, 150, 60, 60, "3D", 0x001F);
  button(166, 150, 60, 60, "MC", 0x07E0);
  button(14, 220, 60, 60, "Fl", 0xF800);
  homeBar();
}
void drawCalcValue() {
  tft.fillRect(0, 58, 240, 34, TFT_BLACK);
  tft.setTextDatum(MR_DATUM); tft.setTextColor(TFT_WHITE, TFT_BLACK); tft.drawString(cur, 232, 75, 4);
}
const char *KEYS[5][4] = {{"C","+-","%","/"},{"7","8","9","x"},{"4","5","6","-"},{"1","2","3","+"},{"0","",".","="}};
void drawCalc() {
  chrome("Calculator"); drawCalcValue();
  for (int r = 0; r < 5; r++) for (int c = 0; c < 4; c++) if (KEYS[r][c][0]) {
    int w = (r == 4 && c == 0) ? 114 : 55;
    uint16_t col = (c == 3) ? 0xFCA0 : 0x39E7;
    button(4 + c * 59, 96 + r * 42, w, 38, KEYS[r][c], col);
  }
}
void drawWatchValue() {
  uint32_t t = swAcc + (swRun ? millis() - swStart : 0);
  char b[12]; snprintf(b, 12, "%02u:%02u.%u", (unsigned)(t / 60000), (unsigned)(t / 1000 % 60), (unsigned)(t / 100 % 10));
  tft.setTextPadding(220); text(b, 120, 110, 6, TFT_WHITE, TFT_BLACK); tft.setTextPadding(0);
}
void drawWatch() {
  chrome("Stopwatch"); drawWatchValue();
  button(20, 190, 95, 60, "Reset", 0x39E7);
  if (swRun) button(125, 190, 95, 60, "Stop", 0xF800);
  else button(125, 190, 95, 60, "Start", 0x0500);
}
void drawSettings() {
  chrome("Settings");
  text("Bright " + String(bright * 100 / 255) + "%", 120, 78, 2, TFT_WHITE, TFT_BLACK);
  button(20, 92, 95, 38, "-", 0x39E7);
  button(125, 92, 95, 38, "+", 0x39E7);
  text("Time " + hhmm(), 120, 148, 4, TFT_WHITE, TFT_BLACK);
  button(20, 166, 95, 36, "Hour", 0x39E7);
  button(125, 166, 95, 36, "Min", 0x39E7);
  button(20, 208, 95, 36, langRU ? "RU" : "EN", 0x39E7);
  button(125, 208, 95, 36, "Wi-Fi", 0x39E7);
  text("Bat " + String(batteryPct) + "%" + (charging ? " +" : ""), 120, 285, 2, TFT_WHITE, TFT_BLACK);
}
void drawWifiList() {
  chrome("Wi-Fi");
  tft.setTextDatum(TL_DATUM); tft.setTextColor(TFT_WHITE, TFT_BLACK);
  int y = 60;
  for (int i = wifiScroll; i < (int)wifiNets.size() && i < wifiScroll + 6; i++) {
    tft.fillRoundRect(10, y, 220, 26, 6, 0x2104);
    text(wifiNets[i], 120, y + 13, 2, TFT_WHITE, 0x2104);
    y += 30;
  }
  button(10, 245, 220, 28, "Enter SSID", 0x0500);
  button(10, 280, 100, 28, "Scan", 0x8410);
}
const char* kbLower = "qwertyuiopasdfghjklzxcvbnm";
const char* kbUpper = "QWERTYUIOPASDFGHJKLZXCVBNM";
void drawKeyboard() {
  tft.fillScreen(TFT_BLACK);
  text("Password", 120, 20, 2, TFT_WHITE, TFT_BLACK);
  tft.fillRoundRect(10, 36, 220, 28, 6, 0x2104);
  tft.setTextDatum(ML_DATUM); tft.setTextColor(TFT_WHITE, 0x2104);
  String show = inputBuf.length() ? inputBuf : "_";
  if (kbTarget == "wifi" && !showPass) {
    String s = ""; for (int i = 0; i < inputBuf.length(); i++) s += "*";
    if (s.length() == 0) s = "_";
    show = s;
  }
  tft.drawString(show, 16, 50, 2);
  if (!numMode) {
    String letters = shiftOn ? kbUpper : kbLower;
    for (int i = 0; i < 26; i++) {
      int row = i / 10, col = i % 10;
      button(6 + col * 23, 72 + row * 30, 21, 26, String(letters[i]), 0x39E7);
    }
    button(6, 170, 60, 28, "123", 0x8410);
    button(70, 170, 60, 28, "RU", 0x8410);
    button(134, 170, 52, 28, ".", 0x8410);
    button(190, 170, 44, 28, "-", 0x8410);
    button(6, 204, 60, 28, shiftOn ? "abc" : "SHIFT", 0x8410);
    button(70, 204, 60, 28, "SPACE", 0x8410);
    button(134, 204, 40, 28, "DEL", 0x2104);
    button(178, 204, 56, 28, "OK", 0x0500);
    button(6, 240, 108, 28, showPass ? "HIDE" : "SHOW", 0x8410);
    button(122, 240, 108, 28, "Cancel", 0x39E7);
  } else {
    const char* k[4][3] = {{"1","2","3"},{"4","5","6"},{"7","8","9"},{".","0","DEL"}};
    for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) {
      uint16_t col = 0x39E7;
      if (strcmp(k[r][c], "DEL") == 0) col = 0x2104;
      button(10 + c * 76, 78 + r * 34, 70, 30, k[r][c], col);
    }
    button(10, 214, 70, 30, "ABC", 0x8410);
    button(84, 214, 70, 30, "SPACE", 0x8410);
    button(158, 214, 72, 30, "OK", 0x0500);
    button(10, 250, 108, 30, showPass ? "HIDE" : "SHOW", 0x8410);
    button(122, 250, 108, 30, "Cancel", 0x39E7);
  }
}void drawCube() {
  tft.fillScreen(TFT_BLACK);
  text("3D Cube", 120, 20, 4, TFT_WHITE, TFT_BLACK);
  float v[8][3] = {{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
  int edges[12][2] = {{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
  for (int e = 0; e < 12; e++) {
    float ax = v[edges[e][0]][0], ay = v[edges[e][0]][1], az = v[edges[e][0]][2];
    float bx = v[edges[e][1]][0], by = v[edges[e][1]][1], bz = v[edges[e][1]][2];
    float cy = cos(cubeAngle), sy = sin(cubeAngle);
    float cx = cos(cubeAngle * 0.7f), sx = sin(cubeAngle * 0.7f);
    float x1 = ax * cy - az * sy, z1 = ax * sy + az * cy;
    float y1 = ay * cx - z1 * sx; z1 = ay * sx + z1 * cx;
    float x2 = bx * cy - bz * sy, z2 = bx * sy + bz * cy;
    float y2 = by * cx - z2 * sx; z2 = by * sx + z2 * cx;
    tft.drawLine(120 + (int)(x1 * 60 / (3.0f - z1)), 160 + (int)(y1 * 60 / (3.0f - z1)),
                 120 + (int)(x2 * 60 / (3.0f - z2)), 160 + (int)(y2 * 60 / (3.0f - z2)), TFT_WHITE);
  }
  homeBar();
}
void mcInit() {
  for (int x = 0; x < MC_W; x++) for (int y = 0; y < MC_H; y++) for (int z = 0; z < MC_D; z++) mcWorld[x][y][z] = 0;
  for (int x = 0; x < MC_W; x++) for (int z = 0; z < MC_D; z++) { mcWorld[x][0][z] = 2; mcWorld[x][1][z] = 1; }
  camX = 2.0f; camY = 2.5f; camZ = 4.5f; camYaw = 0.0f; camPitch = 0.3f;
}
struct Pt2 { int x; int y; };
Pt2 mcProject(float x, float y, float z) {
  float dx = x - camX, dy = y - camY, dz = z - camZ;
  float cy = cos(-camYaw), sy = sin(-camYaw);
  float x1 = dx * cy - dz * sy, z1 = dx * sy + dz * cy;
  float cx = cos(camPitch), sx = sin(camPitch);
  float y1 = dy * cx - z1 * sx, z2 = dy * sx + z1 * cx;
  float f = 180.0f / (z2 + 0.1f);
  Pt2 p; p.x = 120 + (int)(x1 * f); p.y = 160 - (int)(y1 * f); return p;
}
void drawMinecraft() {
  tft.fillScreen(TFT_BLACK);
  text("Minecraft 3D", 120, 16, 2, TFT_WHITE, TFT_BLACK);
  for (int x = 0; x < MC_W; x++) for (int y = 0; y < MC_H; y++) for (int z = 0; z < MC_D; z++) {
    if (mcWorld[x][y][z] == 0) continue;
    float bx = x - MC_W / 2.0f, by = y, bz = z - MC_D / 2.0f, s = 0.5f;
    Pt2 v[8]; int idx = 0;
    for (int dx = -1; dx <= 1; dx += 2) for (int dy = -1; dy <= 1; dy += 2) for (int dz = -1; dz <= 1; dz += 2)
      v[idx++] = mcProject(bx + dx * s, by + dy * s, bz + dz * s);
    uint16_t col = (mcWorld[x][y][z] == 1) ? 0x8A22 : 0x7BEF;
    int edges[12][2] = {{0,1},{1,3},{3,2},{2,0},{4,5},{5,7},{7,6},{6,4},{0,4},{1,5},{2,6},{3,7}};
    for (int e = 0; e < 12; e++) tft.drawLine(v[edges[e][0]].x, v[edges[e][0]].y, v[edges[e][1]].x, v[edges[e][1]].y, col);
  }
  button(10, 250, 45, 30, "<", 0x39E7);
  button(60, 250, 45, 30, "^", 0x39E7);
  button(110, 250, 45, 30, "v", 0x39E7);
  button(160, 250, 45, 30, ">", 0x39E7);
  button(10, 285, 95, 28, "Break", 0x2104);
  button(110, 285, 95, 28, "Place", 0x0500);
  homeBar();
}
void drawFlappy() {
  tft.fillScreen(TFT_BLACK);
  tft.fillRect(0, 300, 240, 2, TFT_WHITE);
  tft.fillRect(pipeX, 0, 30, pipeGapY, TFT_GREEN);
  tft.fillRect(pipeX, pipeGapY + pipeGapH, 30, 300 - pipeGapY - pipeGapH, TFT_GREEN);
  tft.fillCircle(60, (int)birdY, 10, TFT_YELLOW);
  text("Score " + String(score), 120, 20, 2, TFT_WHITE, TFT_BLACK);
  homeBar();
}
void updateBattery() {
  int raw = analogRead(BAT_PIN);
  float v = raw * 3.3f / 4095.0f * 2.0f;
  batteryPct = constrain((int)((v - 3.0f) / 1.2f * 100.0f), 0, 100);
  usbPowered = v > 4.6f;
  charging = usbPowered && batteryPct < 100;
  if (batteryPct <= 5 && !usbPowered) {
    ledcWrite(0, 0);
    esp_deep_sleep_start();
  }
}
void draw() {
  lastMin = nowMin();
  if (scr == SPLASH) { drawSplash(); scr = LOCK; draw(); return; }
  if (scr == LOCK) { drawLock(); return; }
  if (scr == HOME) { drawHome(); return; }
  if (scr == CALC) { drawCalc(); return; }
  if (scr == WATCH) { drawWatch(); return; }
  if (scr == SETTINGS) { drawSettings(); return; }
  if (scr == WIFI_LIST) { drawWifiList(); return; }
  if (scr == WIFI_KB) { drawKeyboard(); return; }
  if (scr == CUBE3D) { drawCube(); return; }
  if (scr == MINECRAFT) { drawMinecraft(); return; }
  if (scr == FLAPPY) { drawFlappy(); return; }
}
TS_Point waitTap() {
  while (ts.touched()) delay(20);
  while (!ts.touched()) delay(20);
  delay(60);
  TS_Point p = ts.getPoint();
  while (ts.touched()) delay(20);
  return p;
}
void calibrate() {
  const int pts[3][2] = {{20, 20}, {220, 20}, {20, 300}};
  TS_Point p[3];
  for (int i = 0; i < 3; i++) {
    tft.fillScreen(TFT_BLACK);
    text("Tap the dot", 120, 160, 4, TFT_WHITE, TFT_BLACK);
    tft.fillCircle(pts[i][0], pts[i][1], 6, 0xF800);
    p[i] = waitTap(); delay(300);
  }
  cal.sw = abs(p[1].x - p[0].x) < abs(p[1].y - p[0].y);
  if (cal.sw) { cal.u0 = p[0].y; cal.u1 = p[1].y; cal.v0 = p[0].x; cal.v2 = p[2].x; }
  else { cal.u0 = p[0].x; cal.u1 = p[1].x; cal.v0 = p[0].y; cal.v2 = p[2].y; }
  prefs.putBytes("cal", &cal, sizeof(cal));
}
void calcKey(String k) {
  if (k == "C") { cur = "0"; acc = 0; op = 0; fresh = true; }
  else if (k == "+-") cur = String(-cur.toDouble(), 6);
  else if (k == "%") cur = String(cur.toDouble() / 100, 6);
  else if (isdigit(k[0]) || k == ".") {
    if (fresh) { cur = "0"; fresh = false; }
    if (k == ".") { if (cur.indexOf('.') < 0) cur += "."; }
    else if (cur.length() < 12) cur = (cur == "0") ? k : cur + k;
  } else {
    double v = cur.toDouble();
    if (op && !fresh) {
      if (op == '+') acc += v; else if (op == '-') acc -= v;
      else if (op == 'x') acc *= v; else if (op == '/') acc = v != 0 ? acc / v : NAN;
      cur = String(acc, 6);
    } else if (!op || k != "=") acc = v;
    op = k == "=" ? 0 : k[0]; fresh = true;
  }
  if (cur.indexOf('.') >= 0 && fresh) {
    while (cur.endsWith("0")) cur.remove(cur.length() - 1);
    if (cur.endsWith(".")) cur.remove(cur.length() - 1);
  }
  drawCalcValue();
}
void kbKey(String k) {
  if (k == "123") { numMode = true; drawKeyboard(); return; }
  if (k == "ABC") { numMode = false; drawKeyboard(); return; }
  if (k == "SHIFT" || k == "abc") { shiftOn = !shiftOn; drawKeyboard(); return; }
  if (k == "SHOW") { showPass = true; drawKeyboard(); return; }
  if (k == "HIDE") { showPass = false; drawKeyboard(); return; }
  if (k == "RU") { langRU = !langRU; drawKeyboard(); return; }
  if (k == "SPACE") { inputBuf += " "; drawKeyboard(); return; }
  if (k == "DEL") { if (inputBuf.length() > 0) inputBuf.remove(inputBuf.length() - 1); drawKeyboard(); return; }
  if (k == "Cancel") { inputBuf = ""; numMode = false; showPass = false; scr = WIFI_LIST; draw(); return; }
  if (k == "OK") {
    if (kbTarget == "ssid") { wifiSSID = inputBuf; inputBuf = ""; kbTarget = "wifi"; numMode = false; drawKeyboard(); return; }
    if (kbTarget == "wifi") {
      wifiPass = inputBuf;
      WiFi.begin(wifiSSID.c_str(), wifiPass.c_str());
      unsigned long t = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - t < 8000) delay(100);
    }
    inputBuf = ""; numMode = false; showPass = false; scr = WIFI_LIST; draw(); return;
  }
  if (inputBuf.length() < 40) { inputBuf += k; drawKeyboard(); }
}
void gesture(int x0, int y0, int x, int y) {
  if (y0 > 295 && y0 - y > 40 && scr != LOCK && scr != SPLASH) { scr = HOME; draw(); return; }
  if (scr == LOCK) {
    if (y0 - y > 60) { scr = HOME; draw(); }
    return;
  }
  if (scr == HOME) {
    if (y > 35 && y < 125) {
      if (x < 82) scr = CALC;
      else if (x < 158) scr = WATCH;
      else scr = SETTINGS;
      draw(); return;
    }
    if (y > 140 && y < 220) {
      if (x < 82) {
        WiFi.mode(WIFI_STA); WiFi.disconnect(); delay(100); wifiNets.clear();
        int n = WiFi.scanNetworks(false, true);
        for (int i = 0; i < n && i < 20; i++) wifiNets.push_back(WiFi.SSID(i));
        scr = WIFI_LIST;
      } else if (x < 158) {
        scr = CUBE3D; cubeAngle = 0; cubeTimer = millis();
      } else {
        mcInit(); scr = MINECRAFT;
      }
      draw(); return;
    }
    if (y > 220 && y < 300 && x < 82) {
      score = 0; birdY = 120; birdVY = 0; pipeX = 240;
      flappyRunning = true; scr = FLAPPY;
      draw(); return;
    }
    return;
  }
  if (scr == FLAPPY) {
    if (flappyRunning) birdVY = -5.0f;
    return;
  }
  if (scr == CALC && y >= 96 && y < 306) {
    int r = (y - 96) / 42, c = constrain((x - 4) / 59, 0, 3);
    if (r == 4 && c == 1) c = 0;
    calcKey(KEYS[r][c]); return;
  }
  if (scr == WATCH && y >= 190 && y <= 250) {
    if (x > 120) { if (swRun) swAcc += millis() - swStart; else swStart = millis(); swRun = !swRun; }
    else { swRun = false; swAcc = 0; }
    draw(); return;
  }
  if (scr == SETTINGS) {
    if (y >= 92 && y <= 132) { bright = constrain(bright + (x > 120 ? 25 : -25), 30, 255); ledcWrite(0, bright); draw(); return; }
    if (y >= 166 && y <= 202) { baseMin = (baseMin + (x > 120 ? 1 : 60)) % 1440; draw(); return; }
    if (y >= 208 && y <= 244) {
      if (x < 120) langRU = !langRU;
      else {
        WiFi.mode(WIFI_STA); WiFi.disconnect(); delay(100); wifiNets.clear();
        int n = WiFi.scanNetworks(false, true);
        for (int i = 0; i < n && i < 20; i++) wifiNets.push_back(WiFi.SSID(i));
        scr = WIFI_LIST;
      }
      draw(); return;
    }
    return;
  }
  if (scr == WIFI_LIST) {
    if (y >= 60 && y < 240) {
      int idx = wifiScroll + (y - 60) / 30;
      if (idx < (int)wifiNets.size()) {
        wifiSSID = wifiNets[idx]; inputBuf = ""; kbTarget = "wifi"; numMode = false; showPass = false;
        scr = WIFI_KB; draw();
      }
      return;
    }
    if (y >= 245 && y < 273) { inputBuf = ""; kbTarget = "ssid"; numMode = false; showPass = false; scr = WIFI_KB; draw(); return; }
    if (y >= 280) {
      if (x < 120) {
        WiFi.mode(WIFI_STA); WiFi.disconnect(); delay(100); wifiNets.clear();
        int n = WiFi.scanNetworks(false, true);
        for (int i = 0; i < n && i < 20; i++) wifiNets.push_back(WiFi.SSID(i));
      } else scr = HOME;
      draw(); return;
    }
    return;
  }
  if (scr == WIFI_KB) {
    if (!numMode) {
      String letters = shiftOn ? kbUpper : kbLower;
      for (int i = 0; i < 26; i++) {
        int row = i / 10, col = i % 10;
        int bx = 6 + col * 23, by = 72 + row * 30;
        if (x >= bx && x < bx + 21 && y >= by && y < by + 26) { kbKey(String(letters[i])); return; }
      }
      if (y >= 170 && y < 198) {
        if (x < 66) { kbKey("123"); return; }
        if (x < 130) { kbKey("RU"); return; }
        if (x < 182) { kbKey("."); return; }
        kbKey("-"); return;
      }
      if (y >= 204 && y < 232) {
        if (x < 66) { kbKey("SHIFT"); return; }
        if (x < 130) { kbKey("SPACE"); return; }
        if (x < 174) { kbKey("DEL"); return; }
        kbKey("OK"); return;
      }
      if (y >= 240 && y < 268) {
        if (x < 118) { kbKey(showPass ? "HIDE" : "SHOW"); return; }
        kbKey("Cancel"); return;
      }
      return;
    }
    const char* k[4][3] = {{"1","2","3"},{"4","5","6"},{"7","8","9"},{".","0","DEL"}};
    for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) {
      int bx = 10 + c * 76, by = 78 + r * 34;
      if (x >= bx && x < bx + 70 && y >= by && y < by + 30) { kbKey(k[r][c]); return; }
    }
    if (y >= 214 && y < 244) {
      if (x >= 10 && x < 80) { kbKey("ABC"); return; }
      if (x >= 84 && x < 154) { kbKey("SPACE"); return; }
      if (x >= 158 && x < 230) { kbKey("OK"); return; }
    }
    if (y >= 250 && y < 280) {
      if (x >= 10 && x < 118) { kbKey(showPass ? "HIDE" : "SHOW"); return; }
      if (x >= 122 && x < 230) { kbKey("Cancel"); return; }
    }
    return;
  }
  if (scr == CUBE3D && y >= 280) { scr = HOME; draw(); return; }
  if (scr == MINECRAFT) {
    if (y >= 250 && y < 285) {
      if (x < 55) camYaw += 0.15f;
      else if (x < 105) camZ -= 0.3f;
      else if (x < 155) camZ += 0.3f;
      else camYaw -= 0.15f;
      drawMinecraft(); return;
    }
    if (y >= 285) {
      int bx = constrain((int)round(camX) + MC_W / 2, 0, MC_W - 1);
      int bz = constrain((int)round(camZ) + MC_D / 2, 0, MC_D - 1);
      if (x < 120) {
        for (int y2 = MC_H - 1; y2 >= 0; y2--) if (mcWorld[bx][y2][bz] != 0) { mcWorld[bx][y2][bz] = 0; break; }
      } else {
        for (int y2 = 0; y2 < MC_H; y2++) if (mcWorld[bx][y2][bz] == 0) { mcWorld[bx][y2][bz] = 1; break; }
      }
      drawMinecraft(); return;
    }
    return;
  }
}
void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  tft.init(); tft.setRotation(0); tft.fillScreen(TFT_BLACK);
  ledcSetup(0, 5000, 8); ledcAttachPin(21, 0); ledcWrite(0, bright);
  tspi.begin(25, 39, 32, 33); ts.begin(tspi);
  prefs.begin("cyd");
  delay(300);
  if (digitalRead(0) == LOW || prefs.getBytes("cal", &cal, sizeof(cal)) != sizeof(cal)) calibrate();
  pinMode(BAT_PIN, INPUT);
  updateBattery();
  WiFi.mode(WIFI_STA);
  draw();
}
void loop() {
  static bool down = false;
  static int x0, y0, x1, y1;
  if (millis() - lastBat > 5000) { lastBat = millis(); updateBattery(); }
  if (ts.touched()) {
    TS_Point p = ts.getPoint();
    int u = cal.sw ? p.y : p.x, v = cal.sw ? p.x : p.y;
    x1 = constrain(map(u, cal.u0, cal.u1, 20, 220), 0, 239);
    y1 = constrain(map(v, cal.v0, cal.v2, 20, 300), 0, 319);
    if (!down) { down = true; x0 = x1; y0 = y1; }
  } else if (down) {
    down = false; gesture(x0, y0, x1, y1); delay(50);
  }
  if (scr == WATCH && swRun && millis() - swDraw > 100) { swDraw = millis(); drawWatchValue(); }
  if (scr == CUBE3D && millis() - cubeTimer > 60) { cubeTimer = millis(); cubeAngle += 0.08f; drawCube(); }
  if (scr == FLAPPY && flappyRunning && millis() - flappyTimer > 40) {
    flappyTimer = millis();
    birdVY += 0.6f; birdY += birdVY;
    pipeX -= 4;
    if (pipeX < -30) { pipeX = 240; pipeGapY = random(30, 150); score++; }
    if (birdY < 10) { birdY = 10; birdVY = 0; }
    if (birdY > 290) { flappyRunning = false; scr = HOME; draw(); return; }
    if (pipeX < 70 && pipeX > 30 && (birdY < pipeGapY || birdY > pipeGapY + pipeGapH)) {
      flappyRunning = false; scr = HOME; draw(); return;
    }
    drawFlappy();
  }
  if (!down && nowMin() != lastMin && scr != WATCH && scr != CALC && scr != FLAPPY && scr != CUBE3D) draw();
  delay(10);
}
