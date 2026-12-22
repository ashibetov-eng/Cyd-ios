#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <Preferences.h>
#include <WiFi.h>
#include <math.h>
#include <vector>
#include <utility>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <IRrecv.h>

TFT_eSPI tft;
SPIClass tspi(VSPI);
XPT2046_Touchscreen ts(33, 36);
Preferences prefs;

const uint16_t IR_LED = 26;
const uint16_t IR_RECV = 27;
IRsend irsend(IR_LED);
IRrecv irrecv(IR_RECV);
decode_results irRes;
bool irReady = false;

const int BAT_PIN = 34;
int batteryPct = 100;
bool charging = false;
bool usbPowered = false;
uint32_t lastBat = 0;

bool screenOn = true;
bool fakeTouchId = true;

enum Screen {
  SPLASH, LOCK, HOME, CALC, WATCH, SETTINGS,
  WIFI_LIST, WIFI_KB, APPSTORE, INSTALL_CONFIRM,
  SUBWAY_MENU, SUBWAY, SANTA, MINECRAFT, AIDA64, ABOUT, EASTER, SHADE,
  IR_REMOTE
};
Screen scr = SPLASH;
Screen prevScr = HOME;

struct Cal { int sw, u0, u1, v0, v2; } cal;
int bright = 200;
int baseMin = 561;
int lastMin = -1;
bool swRun = false;
uint32_t swStart = 0, swAcc = 0, swDraw = 0;
bool langRU = true, navAndroid = false;

String cur = "0";
double acc = 0;
char op = 0;
bool fresh = true;

String wifiSSID = "", wifiPass = "", inputBuf = "";
bool shiftOn = false, numMode = false, showPass = false;
String kbTarget = "wifi";
std::vector<String> wifiNets;
int wifiScroll = 0;

float playerX = 120, playerY = 220, playerVY = 0, obstacleY = 40, obstacleSpeed = 3;
bool playerJump = false, subwayRunning = false;
int subwayScore = 0, currentLane = 1;

float santaY = 200, santaVY = 0, cactusX = 240;
bool santaJump = false, santaRunning = false;
int santaScore = 0;
uint32_t santaTimer = 0;

static const int MC_W = 5, MC_H = 4, MC_D = 5;
uint8_t mcWorld[MC_W][MC_H][MC_D];
float camX = 2.5f, camY = 3.0f, camZ = 5.5f, camYaw = 0.0f, camPitch = 0.3f;

struct AppInfo { String name; uint16_t color; String type; int x; int y; };
std::vector<AppInfo> icons;
String pendingName = "Subway", pendingType = "subway";
uint16_t pendingColor = 0x07E0;

int settingsTaps = 0;
uint32_t tapTimer = 0;
bool easterOn = false;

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
void navBar() {
  if (navAndroid) {
    tft.fillRect(0, 300, 240, 20, 0x18E3);
    button(10, 302, 70, 16, "Back", 0x8410);
    button(85, 302, 70, 16, "Home", 0x8410);
    button(160, 302, 70, 16, "Rec", 0x8410);
  } else {
    tft.fillRoundRect(70, 305, 100, 5, 2, TFT_WHITE);
  }
}
void chrome(const char *title) {
  tft.fillScreen(TFT_BLACK);
  text(hhmm(), 30, 10, 2, TFT_WHITE, TFT_BLACK);
  tft.drawRoundRect(205, 4, 26, 12, 3, TFT_WHITE);
  tft.fillRect(207, 6, 20, 8, TFT_GREEN);
  text(title, 120, 40, 4, TFT_WHITE, TFT_BLACK);
  navBar();
}

void initIcons() {
  icons.clear();
  icons.push_back({"Calc", 0xFCA0, "calc", 14, 40});
  icons.push_back({"Watch", 0x2104, "watch", 90, 40});
  icons.push_back({"Set", 0x8410, "settings", 166, 40});
  icons.push_back({"Store", 0x8410, "store", 14, 120});
  icons.push_back({"WiFi", 0x05E0, "wifi", 90, 120});
  icons.push_back({"MC", 0x07E0, "minecraft", 166, 120});
  icons.push_back({"IR", 0xF800, "ir", 14, 200});
  icons.push_back({"AIDA", 0x001F, "aida", 90, 200});
  icons.push_back({"About", 0x8410, "about", 166, 200});
}

void drawBatterySmall(int x, int y) {
  tft.drawRoundRect(x, y, 26, 12, 3, TFT_WHITE);
  int bw = batteryPct * 20 / 100;
  tft.fillRect(x + 2, y + 2, bw, 8, batteryPct > 20 ? TFT_GREEN : TFT_RED);
  if (charging) tft.drawString("+", x + 30, y - 2, 2);
}

void drawSplash() {
  tft.fillScreen(TFT_BLACK);
  text("ESP OS", 120, 120, 6, TFT_WHITE, TFT_BLACK);
  text("CYD iOS", 120, 160, 2, TFT_WHITE, TFT_BLACK);
}

void drawLock() {
  gradient();
  tft.setTextColor(TFT_WHITE); tft.setTextDatum(MC_DATUM);
  tft.drawString(hhmm(), 120, 70, 6);
  tft.drawString(tr("Swipe up to unlock", "Свайп вверх"), 120, 280, 2);
  drawBatterySmall(190, 4);
  if (fakeTouchId) {
    tft.drawCircle(120, 170, 28, TFT_WHITE);
    tft.drawCircle(120, 170, 22, 0x39E7);
    text("Touch ID", 120, 170, 2, TFT_WHITE, 0x0000);
  }
  navBar();
}

void drawHome() {
  gradient();
  tft.setTextColor(TFT_WHITE); tft.setTextDatum(MC_DATUM);
  tft.drawString(hhmm(), 30, 10, 2);
  for (auto &ic : icons) {
    button(ic.x, ic.y, 60, 60, ic.name.substring(0, 4), ic.color);
    tft.drawString(ic.name, ic.x + 30, ic.y + 72, 2);
  }
  tft.fillRoundRect(8, 250, 224, 50, 14, 0x18E3);
  button(20, 256, 44, 38, "Ph", 0x0500);
  button(74, 256, 44, 38, "Go", 0x8410);
  button(128, 256, 44, 38, "Sm", 0x07E0);
  button(182, 256, 44, 38, "Lk", 0x2104);
  navBar();
}

void drawCalcValue() {
  tft.fillRect(0, 58, 240, 34, TFT_BLACK);
  tft.setTextDatum(MR_DATUM); tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(cur, 232, 75, 4);
}
const char *KEYS[5][4] = {
  {"C","+-","%","/"},
  {"7","8","9","x"},
  {"4","5","6","-"},
  {"1","2","3","+"},
  {"0","",".","="}
};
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
  button(20, 250, 95, 36, fakeTouchId ? "ID: ON" : "ID: OFF", 0x39E7);
  button(125, 250, 95, 36, navAndroid ? "Nav:And" : "Nav:iOS", 0x39E7);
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
}void drawAppStore() {
  chrome("App Store");
  button(14, 70, 60, 60, "Sub", 0x07E0);
  button(90, 70, 60, 60, "San", 0xF800);
  button(166, 70, 60, 60, "Cub", 0x001F);
  button(20, 180, 200, 40, "Install Subway", 0x0500);
  button(20, 230, 200, 40, "Install Santa", 0x0500);
}
void drawSubwayMenu() {
  chrome("Subway");
  button(40, 90, 160, 50, "Start", 0x0500);
}
void drawSubway() {
  tft.fillScreen(TFT_BLACK);
  for (int i = 0; i < 3; i++) tft.drawFastVLine(40 + i * 60, 40, 240, 0x39E7);
  tft.fillRect((int)playerX, (int)playerY, 20, 30, TFT_CYAN);
  tft.fillRect(40 + currentLane * 60 + 5, (int)obstacleY, 40, 40, TFT_RED);
  text("Score: " + String(subwayScore), 120, 280, 2, TFT_WHITE, TFT_BLACK);
  button(10, 285, 60, 25, "Jump", 0x39E7);
  button(80, 285, 60, 25, "Left", 0x39E7);
  button(150, 285, 60, 25, "Right", 0x39E7);
  navBar();
}
void drawSanta() {
  tft.fillScreen(TFT_BLACK);
  text("Santa Run", 120, 20, 2, TFT_WHITE, TFT_BLACK);
  tft.fillRect(0, 240, 240, 2, TFT_WHITE);
  tft.fillCircle(40, (int)santaY, 12, TFT_RED);
  tft.fillRect((int)cactusX, 210, 16, 30, TFT_GREEN);
  text("Score: " + String(santaScore), 120, 280, 2, TFT_WHITE, TFT_BLACK);
  navBar();
}
void mcInit() {
  for (int x = 0; x < MC_W; x++) for (int y = 0; y < MC_H; y++) for (int z = 0; z < MC_D; z++) mcWorld[x][y][z] = 0;
  for (int x = 0; x < MC_W; x++) for (int z = 0; z < MC_D; z++) { mcWorld[x][0][z] = 2; mcWorld[x][1][z] = 1; }
  camX = 2.5f; camY = 3.0f; camZ = 5.5f; camYaw = 0.0f; camPitch = 0.3f;
}
struct Pt2 { int x; int y; };
Pt2 mcProject(float x, float y, float z) {
  float dx = x - camX, dy = y - camY, dz = z - camZ;
  float cy = cos(-camYaw), sy = sin(-camYaw);
  float x1 = dx * cy - dz * sy, z1 = dx * sy + dz * cy;
  float cx = cos(camPitch), sx = sin(camPitch);
  float y1 = dy * cx - z1 * sx, z2 = dy * sx + z1 * cx;
  float f = 200.0f / (z2 + 0.1f);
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
  navBar();
}
void drawIR() {
  chrome("IR Remote");
  button(20, 70, 90, 45, "Power", 0xF800);
  button(130, 70, 90, 45, "Mute", 0x8410);
  button(20, 125, 90, 45, "Vol+", 0x39E7);
  button(130, 125, 90, 45, "Vol-", 0x39E7);
  button(20, 180, 90, 45, "Ch+", 0x39E7);
  button(130, 180, 90, 45, "Ch-", 0x39E7);
  text(irReady ? "IR ready" : "IR no recv", 120, 245, 2, irReady ? TFT_GREEN : TFT_RED, TFT_BLACK);
}
void drawAIDA64() {
  chrome("AIDA64");
  tft.setTextDatum(TL_DATUM); tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("Chip: ESP32-S3", 10, 60, 2);
  tft.drawString("CPU: " + String(getCpuFrequencyMhz()) + " MHz", 10, 85, 2);
  tft.drawString("Flash: " + String(ESP.getFlashChipSize() / 1048576) + " MB", 10, 110, 2);
  tft.drawString("RAM: " + String(ESP.getFreeHeap() / 1024) + " KB", 10, 135, 2);
  tft.drawString("Bat: " + String(batteryPct) + "%" + (charging ? " CHG" : ""), 10, 160, 2);
}
void drawAbout() {
  chrome("About");
  tft.setTextDatum(MC_DATUM); tft.setTextColor(TFT_WHITE, TFT_BLACK);
  text("ESP OS", 120, 80, 6, TFT_WHITE, TFT_BLACK);
  text("CYD iOS", 120, 120, 4, TFT_WHITE, TFT_BLACK);
  text("v6.0", 120, 150, 2, TFT_WHITE, TFT_BLACK);
}
void drawInstallConfirm() {
  tft.fillScreen(TFT_BLACK);
  tft.fillRoundRect(20, 40, 200, 240, 16, 0x2104);
  tft.fillRoundRect(90, 70, 60, 60, 12, pendingColor);
  text(pendingName, 120, 160, 4, TFT_WHITE, 0x2104);
  text("Install?", 120, 200, 2, TFT_WHITE, 0x2104);
  button(40, 230, 70, 30, "Install", 0x0500);
  button(130, 230, 70, 30, "Cancel", 0x39E7);
}
void drawEaster() {
  tft.fillScreen(TFT_BLACK);
  text("ESP OS 1", 120, 150, 6, TFT_WHITE, TFT_BLACK);
  text("Tap to start", 120, 190, 2, TFT_WHITE, TFT_BLACK);
  navBar();
}
void drawShade() {
  tft.fillRoundRect(0, 0, 240, 170, 0, 0x18E3);
  tft.setTextDatum(TL_DATUM); tft.setTextColor(TFT_WHITE, 0x18E3);
  tft.drawString(hhmm(), 10, 10, 2);
  tft.drawString("Wi-Fi: " + String(WiFi.status() == WL_CONNECTED ? "ON" : "OFF"), 100, 10, 2);
  tft.drawString("Lang: " + String(langRU ? "RU" : "EN"), 100, 35, 2);
  button(10, 60, 100, 30, "Wi-Fi", 0x05E0);
  button(130, 60, 100, 30, "Lang", 0x8410);
  button(10, 100, 220, 30, "Close", 0x39E7);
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
  if (scr == APPSTORE) { drawAppStore(); return; }
  if (scr == SUBWAY_MENU) { drawSubwayMenu(); return; }
  if (scr == SUBWAY) { drawSubway(); return; }
  if (scr == SANTA) { drawSanta(); return; }
  if (scr == MINECRAFT) { drawMinecraft(); return; }
  if (scr == IR_REMOTE) { drawIR(); return; }
  if (scr == AIDA64) { drawAIDA64(); return; }
  if (scr == ABOUT) { drawAbout(); return; }
  if (scr == INSTALL_CONFIRM) { drawInstallConfirm(); return; }
  if (scr == EASTER) { drawEaster(); return; }
  if (scr == SHADE) { drawShade(); return; }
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
void screenOff() {
  ledcWrite(0, 0);
  screenOn = false;
  delay(50);
  esp_light_sleep_start();
  screenOn = true;
  ledcWrite(0, bright);
  scr = LOCK;
  draw();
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
  if (y0 < 15 && y - y0 > 40 && scr != SHADE) { prevScr = scr; scr = SHADE; draw(); return; }
  if (y0 > 295 && y0 - y > 40 && scr != LOCK && scr != SPLASH) { scr = HOME; draw(); return; }
  if (scr == SHADE) {
    if (y >= 100 && y <= 130) { scr = prevScr; draw(); return; }
    if (y >= 60 && y <= 90) {
      if (x < 120) {
        WiFi.mode(WIFI_STA); WiFi.disconnect(); delay(100); wifiNets.clear();
        int n = WiFi.scanNetworks(false, true);
        for (int i = 0; i < n && i < 20; i++) wifiNets.push_back(WiFi.SSID(i));
        scr = WIFI_LIST;
      } else langRU = !langRU;
      draw(); return;
    }
    return;
  }
  if (scr == LOCK) {
    if (fakeTouchId && x > 90 && x < 150 && y > 140 && y < 200) { scr = HOME; draw(); return; }
    if (y0 - y > 60) { scr = HOME; draw(); }
    return;
  }
  if (scr == HOME) {
    for (int i = 0; i < (int)icons.size(); i++) {
      if (x >= icons[i].x && x < icons[i].x + 60 && y >= icons[i].y && y < icons[i].y + 60) {
        if (icons[i].type == "calc") scr = CALC;
        else if (icons[i].type == "watch") scr = WATCH;
        else if (icons[i].type == "settings") scr = SETTINGS;
        else if (icons[i].type == "store") scr = APPSTORE;
        else if (icons[i].type == "wifi") {
          WiFi.mode(WIFI_STA); WiFi.disconnect(); delay(100); wifiNets.clear();
          int n = WiFi.scanNetworks(false, true);
          for (int k = 0; k < n && k < 20; k++) wifiNets.push_back(WiFi.SSID(k));
          scr = WIFI_LIST;
        } else if (icons[i].type == "minecraft") { mcInit(); scr = MINECRAFT; }
        else if (icons[i].type == "ir") scr = IR_REMOTE;
        else if (icons[i].type == "aida") scr = AIDA64;
        else if (icons[i].type == "about") scr = ABOUT;
        draw(); return;
      }
    }
    if (y >= 250 && y <= 300) {
      if (x >= 20 && x < 64) { scr = HOME; draw(); return; }
      if (x >= 182 && x < 226) { screenOff(); return; }
    }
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
      if (x < 120) { langRU = !langRU; draw(); return; }
      WiFi.mode(WIFI_STA); WiFi.disconnect(); delay(100); wifiNets.clear();
      int n = WiFi.scanNetworks(false, true);
      for (int i = 0; i < n && i < 20; i++) wifiNets.push_back(WiFi.SSID(i));
      scr = WIFI_LIST; draw(); return;
    }
    if (y >= 250 && y <= 286) {
      if (x < 120) fakeTouchId = !fakeTouchId;
      else navAndroid = !navAndroid;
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
  if (scr == APPSTORE) {
    if (y >= 180 && y <= 220) { pendingName = "Subway"; pendingColor = 0x07E0; pendingType = "subway"; scr = INSTALL_CONFIRM; draw(); return; }
    if (y >= 230 && y <= 270) { pendingName = "Santa"; pendingColor = 0xF800; pendingType = "santa"; scr = INSTALL_CONFIRM; draw(); return; }
    return;
  }
  if (scr == INSTALL_CONFIRM) {
    if (y >= 230 && y <= 260 && x < 120) {
      AppInfo a; a.name = pendingName; a.color = pendingColor; a.type = pendingType; a.x = 14; a.y = 270;
      icons.push_back(a);
    }
    scr = APPSTORE; draw(); return;
  }
  if (scr == SUBWAY_MENU) {
    if (y >= 90 && y <= 140) {
      subwayScore = 0; currentLane = 1; obstacleY = 40; playerY = 220; playerJump = false; subwayRunning = true;
      scr = SUBWAY; draw();
    }
    return;
  }
  if (scr == SUBWAY) {
    if (y >= 285) {
      if (x < 70) playerJump = true;
      else if (x < 140) currentLane = constrain(currentLane - 1, 0, 2);
      else currentLane = constrain(currentLane + 1, 0, 2);
      drawSubway();
    }
    return;
  }
  if (scr == SANTA) { if (!santaJump) { santaJump = true; santaVY = -7.0f; } return; }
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
  if (scr == IR_REMOTE) {
    if (y >= 70 && y <= 115) {
      if (x < 120) irsend.sendNEC(0x20DF10EF, 32);
      else irsend.sendNEC(0x20DF906F, 32);
      return;
    }
    if (y >= 125 && y <= 170) {
      if (x < 120) irsend.sendNEC(0x20DF40BF, 32);
      else irsend.sendNEC(0x20DFC03F, 32);
      return;
    }
    if (y >= 180 && y <= 225) {
      if (x < 120) irsend.sendNEC(0x20DF00FF, 32);
      else irsend.sendNEC(0x20DF807F, 32);
      return;
    }
    return;
  }
  if (scr == EASTER && y >= 130 && y <= 200) {
    santaScore = 0; santaY = 200; santaJump = false; cactusX = 240; santaRunning = true;
    scr = SANTA; draw(); return;
  }
}
void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  tft.init(); tft.setRotation(0); tft.fillScreen(TFT_BLACK);
  ledcSetup(0, 5000, 8); ledcAttachPin(21, 0); ledcWrite(0, bright);
  tspi.begin(25, 39, 32, 33); ts.begin(tspi);
  prefs.begin("cyd");
  delay(500);
  if (digitalRead(0) == LOW || prefs.getBytes("cal", &cal, sizeof(cal)) != sizeof(cal)) calibrate();
  initIcons();
  irsend.begin();
  irrecv.enableIRIn();
  irReady = true;
  pinMode(BAT_PIN, INPUT);
  updateBattery();
  WiFi.mode(WIFI_STA);
  draw();
}
void loop() {
  static bool down = false;
  static int x0, y0, x1, y1;
  static bool bootPrev = HIGH;

  if (millis() - lastBat > 5000) {
    lastBat = millis();
    updateBattery();
  }
  bool bootNow = digitalRead(0);
  if (bootPrev == HIGH && bootNow == LOW) {
    screenOff();
  }
  bootPrev = bootNow;

  if (!screenOn) {
    if (ts.touched()) {
      screenOn = true;
      ledcWrite(0, bright);
      scr = LOCK;
      draw();
    }
    delay(10);
    return;
  }

  if (ts.touched()) {
    TS_Point p = ts.getPoint();
    int u = cal.sw ? p.y : p.x, v = cal.sw ? p.x : p.y;
    x1 = constrain(map(u, cal.u0, cal.u1, 20, 220), 0, 239);
    y1 = constrain(map(v, cal.v0, cal.v2, 20, 300), 0, 319);
    if (!down) { down = true; x0 = x1; y0 = y1; }
  } else if (down) {
    down = false;
    gesture(x0, y0, x1, y1);
    delay(50);
  }

  if (scr == WATCH && swRun && millis() - swDraw > 100) { swDraw = millis(); drawWatchValue(); }
  if (scr == SUBWAY && subwayRunning && millis() - swDraw > 40) {
    swDraw = millis();
    obstacleY += obstacleSpeed;
    if (obstacleY > 320) { obstacleY = 40; currentLane = random(0, 3); subwayScore++; }
    if (playerJump) {
      playerVY -= 0.6f; playerY += playerVY;
      if (playerY > 220) { playerY = 220; playerVY = 0; playerJump = false; }
    }
    drawSubway();
  }
  if (scr == SANTA && santaRunning && millis() - santaTimer > 40) {
    santaTimer = millis();
    cactusX -= 4;
    if (cactusX < 20) { cactusX = 240; santaScore++; }
    if (santaJump) {
      santaVY += 0.7f; santaY += santaVY;
      if (santaY > 200) { santaY = 200; santaVY = 0; santaJump = false; }
    }
    drawSanta();
  }
  if (irrecv.decode(&irRes)) irrecv.resume();
  if (!down && nowMin() != lastMin && scr != WATCH && scr != CALC && scr != SUBWAY && scr != SANTA) draw();
  delay(10);
}
