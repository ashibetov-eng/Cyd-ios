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
#include <utility>

TFT_eSPI tft;
SPIClass tspi(VSPI);
XPT2046_Touchscreen ts(33, 36);
Preferences prefs;

enum Screen {
  SPLASH, LOCK, HOME, CALC, WATCH, SETTINGS,
  WIFI_LIST, WIFI_KB, APPSTORE, INSTALLER, INSTALL_CONFIRM,
  SUBWAY_MENU, SUBWAY, AIDA64, ABOUT, SANTA, EASTER
};
Screen scr = SPLASH;

struct Cal { int sw, u0, u1, v0, v2; } cal;
int bright = 200;
int baseMin = 561;
int lastMin = -1;
bool swRun = false;
uint32_t swStart = 0;
uint32_t swAcc = 0;
uint32_t swDraw = 0;
bool langRU = true;

String cur = "0";
double acc = 0;
char op = 0;
bool fresh = true;

String wifiSSID = "";
String wifiPass = "";
String inputBuf = "";
bool shiftOn = false;
bool numMode = false;
bool showPass = false;
String kbTarget = "wifi";
std::vector<String> wifiNets;
int wifiScroll = 0;

// Subway
float playerX = 120.0f;
float playerY = 220.0f;
float playerVY = 0.0f;
bool playerJump = false;
float obstacleY = 40.0f;
float obstacleSpeed = 3.0f;
int subwayScore = 0;
bool subwayRunning = false;
int currentLane = 1;

// Santa (Chrome dino style)
float santaY = 200.0f;
float santaVY = 0.0f;
bool santaJump = false;
float cactusX = 240.0f;
int santaScore = 0;
bool santaRunning = false;
uint32_t santaTimer = 0;

// Apps
struct EspApp {
  String name;
  uint16_t color;
  String type;
};
std::vector<EspApp> apps;
String pendingName = "Subway";
uint16_t pendingColor = 0x07E0;
String pendingType = "subway";

// Easter egg
int settingsTaps = 0;
uint32_t tapTimer = 0;
bool easterOn = false;

int nowMin() { return (baseMin + millis() / 60000) % 1440; }
String hhmm() { char b[6]; snprintf(b, 6, "%d:%02d", nowMin() / 60, nowMin() % 60); return b; }
const char* tr(const char* en, const char* ru) { return langRU ? ru : en; }

void text(const String &s, int x, int y, int font, uint16_t fg, uint16_t bg) {
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(fg, bg);
  tft.drawString(s, x, y, font);
}
void button(int x, int y, int w, int h, const String &s, uint16_t c) {
  tft.fillRoundRect(x, y, w, h, 10, c);
  text(s, x + w / 2, y + h / 2, 4, TFT_WHITE, c);
}
void gradient() {
  for (int y = 0; y < 320; y++) {
    tft.drawFastHLine(0, y, 240, tft.color565(30 + y / 3, 40, 160 - y / 5));
  }
}
void chrome(const char *title) {
  tft.fillScreen(TFT_BLACK);
  text(hhmm(), 30, 10, 2, TFT_WHITE, TFT_BLACK);
  tft.drawRoundRect(205, 4, 26, 12, 3, TFT_WHITE);
  tft.fillRect(207, 6, 20, 8, TFT_GREEN);
  text(title, 120, 40, 4, TFT_WHITE, TFT_BLACK);
  tft.fillRoundRect(70, 310, 100, 5, 2, TFT_WHITE);
}

void drawSplash() {
  tft.fillScreen(TFT_BLACK);
  text("ESP OS", 120, 120, 6, TFT_WHITE, TFT_BLACK);
  text("ColorOS style", 120, 160, 2, TFT_WHITE, TFT_BLACK);
}

void drawLock() {
  gradient();
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(hhmm(), 120, 80, 6);
  tft.drawString(tr("Swipe up to unlock", "Свайп вверх"), 120, 285, 2);
  tft.fillRoundRect(70, 305, 100, 5, 2, TFT_WHITE);
}

void drawHome() {
  gradient();
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(hhmm(), 30, 10, 2);
  button(14, 40, 60, 60, "+-", 0xFCA0);
  button(90, 40, 60, 60, "00", 0x2104);
  button(166, 40, 60, 60, "@", 0x8410);
  button(14, 150, 60, 60, "St", 0x8410);
  button(90, 150, 60, 60, "Wi", 0x05E0);
  button(166, 150, 60, 60, "Sb", 0x07E0);
  button(14, 220, 60, 60, "AI", 0xF800);
  button(90, 220, 60, 60, "Ab", 0x001F);
  button(166, 220, 60, 60, "In", 0x8410);
  for (int i = 0; i < (int)apps.size(); i++) {
    int x = 14 + (i % 3) * 76;
    int y = 300;
    if (y < 300) button(x, y, 60, 60, apps[i].name.substring(0, 4), apps[i].color);
  }
  tft.fillRoundRect(70, 310, 100, 5, 2, TFT_WHITE);
}

void drawCalcValue() {
  tft.fillRect(0, 58, 240, 34, TFT_BLACK);
  tft.setTextDatum(MR_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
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
  chrome("Calculator");
  drawCalcValue();
  for (int r = 0; r < 5; r++) {
    for (int c = 0; c < 4; c++) {
      if (KEYS[r][c][0]) {
        int w = 55;
        if (r == 4 && c == 0) w = 114;
        uint16_t col = 0x39E7;
        if (c == 3) col = 0xFCA0;
        button(4 + c * 59, 96 + r * 42, w, 38, KEYS[r][c], col);
      }
    }
  }
}

void drawWatchValue() {
  uint32_t t = swAcc + (swRun ? millis() - swStart : 0);
  char b[12];
  snprintf(b, 12, "%02u:%02u.%u",
    (unsigned)(t / 60000),
    (unsigned)(t / 1000 % 60),
    (unsigned)(t / 100 % 10));
  tft.setTextPadding(220);
  text(b, 120, 110, 6, TFT_WHITE, TFT_BLACK);
  tft.setTextPadding(0);
}
void drawWatch() {
  chrome("Stopwatch");
  drawWatchValue();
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
  button(20, 250, 95, 36, "AIDA64", 0x39E7);
  button(125, 250, 95, 36, "About", 0x39E7);
  if (easterOn) {
    tft.fillRoundRect(70, 295, 100, 20, 6, 0xF800);
    text("ESP OS 1", 120, 305, 2, TFT_WHITE, 0xF800);
  }
}

void drawWifiList() {
  chrome("Wi-Fi");
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  int y = 60;
  for (int i = wifiScroll; i < (int)wifiNets.size() && i < wifiScroll + 6; i++) {
    tft.fillRoundRect(10, y, 220, 26, 6, 0x2104);
    text(wifiNets[i], 120, y + 13, 2, TFT_WHITE, 0x2104);
    y += 30;
  }
  button(10, 245, 220, 28, "Enter SSID", 0x0500);
  button(10, 280, 100, 28, "Scan", 0x8410);
  button(130, 280, 100, 28, "Back", 0x39E7);
}

const char* kbLower = "qwertyuiopasdfghjklzxcvbnm";
const char* kbUpper = "QWERTYUIOPASDFGHJKLZXCVBNM";

void drawKeyboard() {
  tft.fillScreen(TFT_BLACK);
  text("Password", 120, 20, 2, TFT_WHITE, TFT_BLACK);
  tft.fillRoundRect(10, 36, 220, 28, 6, 0x2104);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(TFT_WHITE, 0x2104);
  String show = inputBuf;
  if (show.length() == 0) show = "_";
  if (kbTarget == "wifi" && !showPass) {
    String s = "";
    for (int i = 0; i < inputBuf.length(); i++) s += "*";
    if (s.length() == 0) s = "_";
    show = s;
  }
  tft.drawString(show, 16, 50, 2);

  if (!numMode) {
    String letters = shiftOn ? kbUpper : kbLower;
    for (int i = 0; i < 26; i++) {
      int row = i / 10;
      int col = i % 10;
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
    const char* k[4][3] = {
      {"1","2","3"},
      {"4","5","6"},
      {"7","8","9"},
      {".","0","DEL"}
    };
    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < 3; c++) {
        uint16_t col = 0x39E7;
        if (strcmp(k[r][c], "DEL") == 0) col = 0x2104;
        button(10 + c * 76, 78 + r * 34, 70, 30, k[r][c], col);
      }
    }
    button(10, 214, 70, 30, "ABC", 0x8410);
    button(84, 214, 70, 30, "SPACE", 0x8410);
    button(158, 214, 72, 30, "OK", 0x0500);
    button(10, 250, 108, 30, showPass ? "HIDE" : "SHOW", 0x8410);
    button(122, 250, 108, 30, "Cancel", 0x39E7);
  }
}void drawAppStore() {
  chrome("App Store");
  // витрина приложений
  button(14, 70, 60, 60, "Sub", 0x07E0);
  text("Subway", 44, 140, 2, TFT_WHITE, TFT_BLACK);
  button(90, 70, 60, 60, "San", 0xF800);
  text("Santa", 120, 140, 2, TFT_WHITE, TFT_BLACK);
  button(166, 70, 60, 60, "Cub", 0x001F);
  text("Cube", 196, 140, 2, TFT_WHITE, TFT_BLACK);
  // установка по тапу на карточку
  button(20, 180, 200, 40, "Install Subway", 0x0500);
  button(20, 230, 200, 40, "Install Santa", 0x0500);
  button(20, 280, 90, 30, "Back", 0x39E7);
}

void drawSubwayMenu() {
  chrome("Subway Surfers");
  button(40, 90, 160, 50, "Start Game", 0x0500);
  button(40, 160, 160, 50, "Exit", 0xF800);
}

void drawSubway() {
  tft.fillScreen(TFT_BLACK);
  for (int i = 0; i < 3; i++) {
    int laneX = 40 + i * 60;
    tft.drawFastVLine(laneX, 40, 240, 0x39E7);
  }
  tft.fillRect((int)playerX, (int)playerY, 20, 30, TFT_CYAN);
  tft.fillRect(40 + currentLane * 60 + 5, (int)obstacleY, 40, 40, TFT_RED);
  text("Score: " + String(subwayScore), 120, 280, 2, TFT_WHITE, TFT_BLACK);
  button(10, 285, 60, 25, "Jump", 0x39E7);
  button(80, 285, 60, 25, "Left", 0x39E7);
  button(150, 285, 60, 25, "Right", 0x39E7);
  tft.fillRoundRect(70, 310, 100, 5, 2, TFT_WHITE);
}

void drawSanta() {
  tft.fillScreen(TFT_BLACK);
  text("Santa Run", 120, 20, 2, TFT_WHITE, TFT_BLACK);
  tft.fillRect(0, 240, 240, 2, TFT_WHITE);
  tft.fillCircle(40, (int)santaY, 12, TFT_RED);
  tft.fillRect((int)cactusX, 210, 16, 30, TFT_GREEN);
  text("Score: " + String(santaScore), 120, 280, 2, TFT_WHITE, TFT_BLACK);
  tft.fillRoundRect(70, 310, 100, 5, 2, TFT_WHITE);
}

void drawAIDA64() {
  chrome("AIDA64");
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("Chip: ESP32-S3", 10, 60, 2);
  tft.drawString("CPU: " + String(getCpuFrequencyMhz()) + " MHz", 10, 85, 2);
  tft.drawString("Flash: " + String(ESP.getFlashChipSize() / 1048576) + " MB", 10, 110, 2);
  tft.drawString("RAM: " + String(ESP.getFreeHeap() / 1024) + " KB free", 10, 135, 2);
  tft.drawString("IP: " + WiFi.localIP().toString(), 10, 160, 2);
  tft.drawString("MAC: " + WiFi.macAddress(), 10, 185, 2);
  button(80, 270, 80, 28, "Back", 0x39E7);
}

void drawAbout() {
  chrome("About");
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  text("ESP OS", 120, 80, 6, TFT_WHITE, TFT_BLACK);
  text("CYD iOS", 120, 120, 4, TFT_WHITE, TFT_BLACK);
  text("v5.0 beta", 120, 150, 2, TFT_WHITE, TFT_BLACK);
  text("Device: ESP32-S3", 120, 180, 2, TFT_WHITE, TFT_BLACK);
  button(80, 270, 80, 28, "Back", 0x39E7);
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
  text("Click to start", 120, 190, 2, TFT_WHITE, TFT_BLACK);
  button(80, 260, 80, 30, "Back", 0x39E7);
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
  if (scr == AIDA64) { drawAIDA64(); return; }
  if (scr == ABOUT) { drawAbout(); return; }
  if (scr == INSTALL_CONFIRM) { drawInstallConfirm(); return; }
  if (scr == EASTER) { drawEaster(); return; }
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
    p[i] = waitTap();
    delay(300);
  }
  cal.sw = abs(p[1].x - p[0].x) < abs(p[1].y - p[0].y);
  if (cal.sw) {
    cal.u0 = p[0].y;
    cal.u1 = p[1].y;
    cal.v0 = p[0].x;
    cal.v2 = p[2].x;
  } else {
    cal.u0 = p[0].x;
    cal.u1 = p[1].x;
    cal.v0 = p[0].y;
    cal.v2 = p[2].y;
  }
  prefs.putBytes("cal", &cal, sizeof(cal));
}

void calcKey(String k) {
  if (k == "C") {
    cur = "0";
    acc = 0;
    op = 0;
    fresh = true;
  } else if (k == "+-") {
    cur = String(-cur.toDouble(), 6);
  } else if (k == "%") {
    cur = String(cur.toDouble() / 100, 6);
  } else if (isdigit(k[0]) || k == ".") {
    if (fresh) { cur = "0"; fresh = false; }
    if (k == ".") {
      if (cur.indexOf('.') < 0) cur += ".";
    } else {
      if (cur.length() < 12) {
        if (cur == "0") cur = k;
        else cur = cur + k;
      }
    }
  } else {
    double v = cur.toDouble();
    if (op && !fresh) {
      if (op == '+') acc += v;
      else if (op == '-') acc -= v;
      else if (op == 'x') acc *= v;
      else if (op == '/') {
        if (v != 0) acc = acc / v;
        else acc = NAN;
      }
      cur = String(acc, 6);
    } else if (!op || k != "=") {
      acc = v;
    }
    if (k == "=") op = 0;
    else op = k[0];
    fresh = true;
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
  if (k == "SHIFT") { shiftOn = !shiftOn; drawKeyboard(); return; }
  if (k == "abc") { shiftOn = !shiftOn; drawKeyboard(); return; }
  if (k == "SHOW") { showPass = true; drawKeyboard(); return; }
  if (k == "HIDE") { showPass = false; drawKeyboard(); return; }
  if (k == "RU") { langRU = !langRU; drawKeyboard(); return; }
  if (k == "SPACE") { inputBuf += " "; drawKeyboard(); return; }
  if (k == "DEL") {
    if (inputBuf.length() > 0) inputBuf.remove(inputBuf.length() - 1);
    drawKeyboard();
    return;
  }
  if (k == "Cancel") {
    inputBuf = "";
    numMode = false;
    showPass = false;
    scr = WIFI_LIST;
    draw();
    return;
  }
  if (k == "OK") {
    if (kbTarget == "ssid") {
      wifiSSID = inputBuf;
      inputBuf = "";
      kbTarget = "wifi";
      numMode = false;
      drawKeyboard();
      return;
    }
    if (kbTarget == "wifi") {
      wifiPass = inputBuf;
      WiFi.begin(wifiSSID.c_str(), wifiPass.c_str());
      unsigned long t = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - t < 8000) delay(100);
    }
    inputBuf = "";
    numMode = false;
    showPass = false;
    scr = WIFI_LIST;
    draw();
    return;
  }
  if (inputBuf.length() < 40) {
    inputBuf += k;
    drawKeyboard();
  }
}

void gesture(int x0, int y0, int x, int y) {
  if (scr == LOCK) {
    if (y0 - y > 60) { scr = HOME; draw(); }
    return;
  }
  if (scr == HOME) {
    if (y > 35 && y < 125) {
      if (x < 82) scr = CALC;
      else if (x < 158) scr = WATCH;
      else scr = SETTINGS;
      draw();
      return;
    }
    if (y > 140 && y < 220) {
      if (x < 82) scr = APPSTORE;
      else if (x < 158) {
        WiFi.mode(WIFI_STA);
        WiFi.disconnect();
        delay(100);
        wifiNets.clear();
        int n = WiFi.scanNetworks(false, true);
        for (int i = 0; i < n && i < 20; i++) wifiNets.push_back(WiFi.SSID(i));
        scr = WIFI_LIST;
      } else {
        scr = SUBWAY_MENU;
      }
      draw();
      return;
    }
    if (y > 220 && y < 300) {
      if (x < 82) scr = AIDA64;
      else if (x < 158) scr = ABOUT;
      else scr = SETTINGS;
      draw();
      return;
    }
    return;
  }
  if (scr == CALC && y >= 96 && y < 306) {
    int r = (y - 96) / 42;
    int c = constrain((x - 4) / 59, 0, 3);
    if (r == 4 && c == 1) c = 0;
    calcKey(KEYS[r][c]);
    return;
  }
  if (scr == WATCH && y >= 190 && y <= 250) {
    if (x > 120) {
      if (swRun) swAcc += millis() - swStart;
      else swStart = millis();
      swRun = !swRun;
    } else {
      swRun = false;
      swAcc = 0;
    }
    draw();
    return;
  }
  if (scr == SETTINGS) {
    if (y >= 92 && y <= 132) {
      bright = constrain(bright + (x > 120 ? 25 : -25), 30, 255);
      ledcWrite(0, bright);
      draw();
      return;
    }
    if (y >= 166 && y <= 202) {
      baseMin = (baseMin + (x > 120 ? 1 : 60)) % 1440;
      draw();
      return;
    }
    if (y >= 208 && y <= 244) {
      if (x < 120) { langRU = !langRU; draw(); return; }
      WiFi.mode(WIFI_STA);
      WiFi.disconnect();
      delay(100);
      wifiNets.clear();
      int n = WiFi.scanNetworks(false, true);
      for (int i = 0; i < n && i < 20; i++) wifiNets.push_back(WiFi.SSID(i));
      scr = WIFI_LIST;
      draw();
      return;
    }
    if (y >= 250 && y <= 286) {
      if (x < 120) scr = AIDA64;
      else scr = ABOUT;
      draw();
      return;
    }
    // Пасхалка: 3 тапа по пустому месту
    if (millis() - tapTimer > 2000) settingsTaps = 0;
    tapTimer = millis();
    settingsTaps++;
    if (settingsTaps >= 3) {
      settingsTaps = 0;
      easterOn = true;
      scr = EASTER;
      draw();
    }
    return;
  }
  if (scr == WIFI_LIST) {
    if (y >= 60 && y < 240) {
      int idx = wifiScroll + (y - 60) / 30;
      if (idx < (int)wifiNets.size()) {
        wifiSSID = wifiNets[idx];
        inputBuf = "";
        kbTarget = "wifi";
        numMode = false;
        showPass = false;
        scr = WIFI_KB;
        draw();
      }
      return;
    }
    if (y >= 245 && y < 273) {
      inputBuf = "";
      kbTarget = "ssid";
      numMode = false;
      showPass = false;
      scr = WIFI_KB;
      draw();
      return;
    }
    if (y >= 280) {
      if (x < 120) {
        WiFi.mode(WIFI_STA);
        WiFi.disconnect();
        delay(100);
        wifiNets.clear();
        int n = WiFi.scanNetworks(false, true);
        for (int i = 0; i < n && i < 20; i++) wifiNets.push_back(WiFi.SSID(i));
      } else {
        scr = HOME;
      }
      draw();
      return;
    }
    return;
  }
  if (scr == WIFI_KB) {
    if (!numMode) {
      String letters = shiftOn ? kbUpper : kbLower;
      for (int i = 0; i < 26; i++) {
        int row = i / 10;
        int col = i % 10;
        int bx = 6 + col * 23;
        int by = 72 + row * 30;
        if (x >= bx && x < bx + 21 && y >= by && y < by + 26) {
          kbKey(String(letters[i]));
          return;
        }
      }
      if (y >= 170 && y < 198) {
        if (x < 66) { kbKey("123"); return; }
        if (x < 130) { kbKey("RU"); return; }
        if (x < 182) { kbKey("."); return; }
        kbKey("-");
        return;
      }
      if (y >= 204 && y < 232) {
        if (x < 66) { kbKey("SHIFT"); return; }
        if (x < 130) { kbKey("SPACE"); return; }
        if (x < 174) { kbKey("DEL"); return; }
        kbKey("OK");
        return;
      }
      if (y >= 240 && y < 268) {
        if (x < 118) { kbKey(showPass ? "HIDE" : "SHOW"); return; }
        kbKey("Cancel");
        return;
      }
      return;
    }
    const char* k[4][3] = {
      {"1","2","3"},
      {"4","5","6"},
      {"7","8","9"},
      {".","0","DEL"}
    };
    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < 3; c++) {
        int bx = 10 + c * 76;
        int by = 78 + r * 34;
        if (x >= bx && x < bx + 70 && y >= by && y < by + 30) {
          kbKey(k[r][c]);
          return;
        }
      }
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
    if (y >= 180 && y <= 220) {
      pendingName = "Subway";
      pendingColor = 0x07E0;
      pendingType = "subway";
      scr = INSTALL_CONFIRM;
      draw();
      return;
    }
    if (y >= 230 && y <= 270) {
      pendingName = "Santa";
      pendingColor = 0xF800;
      pendingType = "santa";
      scr = INSTALL_CONFIRM;
      draw();
      return;
    }
    if (y >= 280) {
      scr = HOME;
      draw();
      return;
    }
    return;
  }
  if (scr == INSTALL_CONFIRM) {
    if (y >= 230 && y <= 260) {
      if (x < 120) {
        EspApp a;
        a.name = pendingName;
        a.color = pendingColor;
        a.type = pendingType;
        apps.push_back(a);
      }
      scr = APPSTORE;
      draw();
      return;
    }
    return;
  }
  if (scr == SUBWAY_MENU) {
    if (y >= 90 && y <= 140) {
      subwayScore = 0;
      currentLane = 1;
      obstacleY = 40;
      playerY = 220;
      playerJump = false;
      subwayRunning = true;
      scr = SUBWAY;
      draw();
      return;
    }
    if (y >= 160 && y <= 210) {
      scr = HOME;
      draw();
      return;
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
  if (scr == SANTA) {
    if (!santaJump) {
      santaJump = true;
      santaVY = -7.0f;
    }
    return;
  }
  if (scr == AIDA64 || scr == ABOUT) {
    if (y >= 270) {
      scr = (scr == AIDA64) ? SETTINGS : HOME;
      draw();
    }
    return;
  }
  if (scr == EASTER) {
    if (y >= 260) {
      scr = HOME;
      draw();
      return;
    }
    if (y >= 130 && y <= 200) {
      // запуск Санта-игры
      santaScore = 0;
      santaY = 200;
      santaJump = false;
      cactusX = 240;
      santaRunning = true;
      scr = SANTA;
      draw();
      return;
    }
    return;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  tft.init();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);
  ledcSetup(0, 5000, 8);
  ledcAttachPin(21, 0);
  ledcWrite(0, bright);
  tspi.begin(25, 39, 32, 33);
  ts.begin(tspi);
  prefs.begin("cyd");
  delay(500);
  if (digitalRead(0) == LOW || prefs.getBytes("cal", &cal, sizeof(cal)) != sizeof(cal)) calibrate();
  WiFi.mode(WIFI_STA);
  draw();
}

void loop() {
  static bool down = false;
  static int x0, y0, x1, y1;
  if (ts.touched()) {
    TS_Point p = ts.getPoint();
    int u = cal.sw ? p.y : p.x;
    int v = cal.sw ? p.x : p.y;
    x1 = constrain(map(u, cal.u0, cal.u1, 20, 220), 0, 239);
    y1 = constrain(map(v, cal.v0, cal.v2, 20, 300), 0, 319);
    if (!down) {
      down = true;
      x0 = x1;
      y0 = y1;
    }
  } else if (down) {
    down = false;
    gesture(x0, y0, x1, y1);
    delay(50);
  }
  if (scr == WATCH && swRun && millis() - swDraw > 100) {
    swDraw = millis();
    drawWatchValue();
  }
  if (scr == SUBWAY && subwayRunning) {
    if (millis() - swDraw > 40) {
      swDraw = millis();
      obstacleY += obstacleSpeed;
      if (obstacleY > 320) {
        obstacleY = 40;
        currentLane = random(0, 3);
        subwayScore++;
      }
      if (playerJump) {
        playerVY -= 0.6f;
        playerY += playerVY;
        if (playerY > 220) {
          playerY = 220;
          playerVY = 0;
          playerJump = false;
        }
      }
      drawSubway();
    }
  }
  if (scr == SANTA && santaRunning) {
    if (millis() - santaTimer > 40) {
      santaTimer = millis();
      cactusX -= 4;
      if (cactusX < 20) {
        cactusX = 240;
        santaScore++;
      }
      if (santaJump) {
        santaVY += 0.7f;
        santaY += santaVY;
        if (santaY > 200) {
          santaY = 200;
          santaVY = 0;
          santaJump = false;
        }
      }
      drawSanta();
    }
  }
  if (!down && nowMin() != lastMin && scr != WATCH && scr != CALC && scr != SUBWAY && scr != SANTA) draw();
  delay(10);
}
