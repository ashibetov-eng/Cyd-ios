#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <Preferences.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <math.h>
#include <vector>
#include <utility>

void draw();
void drawCalcValue();
void drawWatchValue();
void calcKey(String k);
void gesture(int x0, int y0, int x, int y);
void kbKey(String k);
void drawKeyboard();
void drawWifiList();
void scanWifi();
void drawSplash();
void drawLock();
void drawCube();
void drawAppStore();
void drawSettings();
void drawHome();
void drawCalc();
void drawWatch();
void calibrate();
TS_Point waitTap();

TFT_eSPI tft;
SPIClass tspi(VSPI);
XPT2046_Touchscreen ts(33, 36);
Preferences prefs;

enum Screen {
  SPLASH, LOCK, HOME, CALC, WATCH, SETTINGS,
  WIFI_LIST, WIFI_KEYBOARD, APPSTORE, CUBE
};
Screen scr = SPLASH;

struct Cal { int sw, u0, u1, v0, v2; } cal;
int bright = 200, baseMin = 9 * 60 + 41, lastMin = -1;
bool swRun = false; uint32_t swStart = 0, swAcc = 0, swDraw = 0;
String cur = "0"; double acc = 0; char op = 0; bool fresh = true;

bool langRU = false;
String wifiSSID = "", wifiPass = "", bridgeIP = "192.168.1.100";
String inputBuf = "";
bool shiftOn = false;
bool numMode = false;
bool showPass = false;            // <-- показать пароль
String kbTarget = "wifi";
std::vector<String> wifiNetworks;
int wifiScroll = 0;
float cubeAngle = 0.0f;
uint32_t cubeTimer = 0;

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
void chrome(const char *title) {
  tft.fillScreen(TFT_BLACK);
  text(hhmm(), 30, 10, 2, TFT_WHITE, TFT_BLACK);
  tft.drawRoundRect(205, 4, 26, 12, 3, TFT_WHITE); tft.fillRect(207, 6, 20, 8, TFT_GREEN);
  text(title, 120, 40, 4, TFT_WHITE, TFT_BLACK);
  tft.fillRoundRect(70, 310, 100, 5, 2, TFT_WHITE);
}

void drawSplash() {
  tft.fillScreen(TFT_BLACK);
  text("ESP32 OS", 120, 130, 6, TFT_WHITE, TFT_BLACK);
  text("v1.0", 120, 170, 2, TFT_WHITE, TFT_BLACK);
  tft.fillRoundRect(60, 250, 120, 6, 3, TFT_WHITE);
}

void drawLock() {
  gradient();
  tft.setTextColor(TFT_WHITE); tft.setTextDatum(MC_DATUM);
  tft.drawString(hhmm(), 120, 80, 6);
  tft.drawString(tr("Swipe up to unlock", "Свайп вверх для входа"), 120, 285, 2);
  tft.fillRoundRect(70, 305, 100, 5, 2, TFT_WHITE);
}

void drawCube() {
  tft.fillScreen(TFT_BLACK);
  text(tr("3D Cube", "3D Куб"), 120, 20, 4, TFT_WHITE, TFT_BLACK);
  float v[8][3] = {{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
  int edges[12][2] = {{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
  for (int e = 0; e < 12; e++) {
    auto rot = [&](int i) {
      float x = v[i][0], y = v[i][1], z = v[i][2];
      float cy = cos(cubeAngle), sy = sin(cubeAngle);
      float cx = cos(cubeAngle * 0.7f), sx = sin(cubeAngle * 0.7f);
      float x1 = x * cy - z * sy, z1 = x * sy + z * cy;
      float y1 = y * cx - z1 * sx; z1 = y * sx + z1 * cx;
      int sx2 = 120 + x1 * 60 / (3.0f - z1);
      int sy2 = 160 + y1 * 60 / (3.0f - z1);
      return std::pair<int,int>(sx2, sy2);
    };
    auto a = rot(edges[e][0]), b = rot(edges[e][1]);
    tft.drawLine(a.first, a.second, b.first, b.second, TFT_WHITE);
  }
  button(80, 280, 80, 28, tr("Back", "Назад"), 0x39E7);
}

void drawAppStore() {
  chrome(tr("App Store", "App Store"));
  button(20, 80, 90, 70, "Google", 0x8410);
  button(130, 80, 90, 70, "Minecraft", 0x8410);
  button(20, 170, 90, 70, "3D Cube", 0x8410);
  button(130, 170, 90, 70, tr("Back", "Назад"), 0x39E7);
}

void scanWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  wifiNetworks.clear();
  int n = WiFi.scanNetworks(false, true);
  for (int i = 0; i < n && i < 20; i++) wifiNetworks.push_back(WiFi.SSID(i));
  wifiScroll = 0;
}

void drawWifiList() {
  chrome(tr("Wi-Fi Networks", "Wi-Fi Сети"));
  tft.setTextDatum(TL_DATUM); tft.setTextColor(TFT_WHITE, TFT_BLACK);
  int y = 60;
  for (int i = wifiScroll; i < (int)wifiNetworks.size() && i < wifiScroll + 6; i++) {
    tft.fillRoundRect(10, y, 220, 26, 6, 0x2104);
    text(wifiNetworks[i], 120, y + 13, 2, TFT_WHITE, 0x2104);
    y += 30;
  }
  button(10, 245, 220, 28, tr("Enter SSID manually", "Ввести SSID вручную"), 0x0500);
  button(10, 280, 100, 28, tr("Scan", "Скан"), 0x8410);
  button(130, 280, 100, 28, tr("Back", "Назад"), 0x39E7);
}

const char* kbLower = "qwertyuiopasdfghjklzxcvbnm";
const char* kbUpper = "QWERTYUIOPASDFGHJKLZXCVBNM";

struct KRect { int x, y, w, h; String label; uint16_t col; };
std::vector<KRect> numKeys;

void buildNumKeys() {
  numKeys.clear();
  const char* k[4][3] = {
    {"1","2","3"},
    {"4","5","6"},
    {"7","8","9"},
    {".","0","DEL"}
  };
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 3; c++) {
      KRect kr;
      kr.x = 10 + c * 76;
      kr.y = 78 + r * 34;
      kr.w = 70;
      kr.h = 30;
      kr.label = k[r][c];
      kr.col = (kr.label == "DEL") ? 0x2104 : 0x39E7;
      numKeys.push_back(kr);
    }
  }
  KRect abc; abc.x = 10; abc.y = 214; abc.w = 70; abc.h = 30; abc.label = "ABC"; abc.col = 0x8410; numKeys.push_back(abc);
  KRect sp;  sp.x = 84;  sp.y = 214; sp.w = 70;  sp.h = 30; sp.label = "SPACE"; sp.col = 0x8410; numKeys.push_back(sp);
  KRect ok;  ok.x = 158; ok.y = 214; ok.w = 72;  ok.h = 30; ok.label = "OK";    ok.col = 0x0500; numKeys.push_back(ok);
  KRect eye; eye.x = 10; eye.y = 250; eye.w = 108; eye.h = 30; eye.label = showPass ? "HIDE" : "SHOW"; eye.col = 0x8410; numKeys.push_back(eye);
  KRect cn;  cn.x = 122;  cn.y = 250; cn.w = 108; cn.h = 30; cn.label = "Cancel"; cn.col = 0x39E7; numKeys.push_back(cn);
}

void drawKeyboard() {
  tft.fillScreen(TFT_BLACK);
  String title = kbTarget == "ssid" ? tr("Wi-Fi Name (SSID)", "Имя Wi-Fi (SSID)")
               : kbTarget == "wifi" ? tr("Wi-Fi Password", "Пароль Wi-Fi")
                                    : tr("Bridge IP", "IP моста");
  text(title, 120, 20, 2, TFT_WHITE, TFT_BLACK);
  tft.fillRoundRect(10, 36, 220, 28, 6, 0x2104);
  tft.setTextDatum(ML_DATUM); tft.setTextColor(TFT_WHITE, 0x2104);
  String show = inputBuf.length() > 0 ? inputBuf : "_";
  if (kbTarget == "wifi" && !showPass) {
    show = "";
    for (int i = 0; i < inputBuf.length(); i++) show += "*";
    if (show == "") show = "_";
  }
  tft.drawString(show, 16, 50, 2);

  if (!numMode) {
    int y0 = 72;
    String letters = shiftOn ? kbUpper : kbLower;
    for (int i = 0; i < 26; i++) {
      int row = i / 10, col = i % 10;
      int x = 6 + col * 23, y = y0 + row * 30;
      button(x, y, 21, 26, String(letters[i]), 0x39E7);
    }
    button(6, 170, 60, 28, "123", 0x8410);
    button(70, 170, 60, 28, "@", 0x8410);
    button(134, 170, 52, 28, ".", 0x8410);
    button(190, 170, 44, 28, "-", 0x8410);

    button(6, 204, 60, 28, shiftOn ? "abc" : "SHIFT", 0x8410);
    button(70, 204, 60, 28, "SPACE", 0x8410);
    button(134, 204, 40, 28, "DEL", 0x2104);
    button(178, 204, 56, 28, "OK", 0x0500);
    button(6, 240, 108, 28, showPass ? "HIDE" : "SHOW", 0x8410);
    button(122, 240, 108, 28, tr("Cancel", "Отмена"), 0x39E7);
  } else {
    buildNumKeys();
    for (auto &k : numKeys) button(k.x, k.y, k.w, k.h, k.label, k.col);
  }
}

void kbKey(String k) {
  if (k == "123") { numMode = true; drawKeyboard(); return; }
  if (k == "ABC") { numMode = false; drawKeyboard(); return; }
  if (k == "SHIFT" || k == "abc") { shiftOn = !shiftOn; drawKeyboard(); return; }
  if (k == "SHOW" || k == "HIDE") { showPass = !showPass; drawKeyboard(); return; }
  if (k == "SPACE") { inputBuf += " "; drawKeyboard(); return; }
  if (k == "DEL") { if (inputBuf.length() > 0) inputBuf.remove(inputBuf.length() - 1); drawKeyboard(); return; }
  if (k == "OK") {
    if (kbTarget == "ssid") {
      wifiSSID = inputBuf;
      inputBuf = "";
      kbTarget = "wifi";
      numMode = false;
      drawKeyboard();
      return;
    } else if (kbTarget == "wifi") {
      wifiPass = inputBuf;
      WiFi.begin(wifiSSID.c_str(), wifiPass.c_str());
      unsigned long t = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - t < 8000) delay(100);
    } else if (kbTarget == "bridge") {
      bridgeIP = inputBuf;
    }
    inputBuf = "";
    numMode = false;
    showPass = false;
    scr = WIFI_LIST;
    draw();
    return;
  }
  if (k == "Cancel") { inputBuf = ""; numMode = false; showPass = false; scr = WIFI_LIST; draw(); return; }
  if (inputBuf.length() < 40) { inputBuf += k; drawKeyboard(); }
}

void drawSettings() {
  chrome(tr("Settings", "Настройки"));
  text(tr("Brightness ", "Яркость ") + String(bright * 100 / 255) + "%", 120, 78, 2, TFT_WHITE, TFT_BLACK);
  button(20, 92, 95, 38, "-", 0x39E7); button(125, 92, 95, 38, "+", 0x39E7);
  text(tr("Time ", "Время ") + hhmm(), 120, 148, 4, TFT_WHITE, TFT_BLACK);
  button(20, 166, 95, 36, tr("Hour", "Час"), 0x39E7); button(125, 166, 95, 36, tr("Min", "Мин"), 0x39E7);
  button(20, 208, 95, 36, langRU ? "RU" : "EN", 0x39E7);
  button(125, 208, 95, 36, tr("Wi-Fi", "Wi-Fi"), 0x39E7);
  button(20, 250, 95, 36, tr("Bridge IP", "IP моста"), 0x39E7);
  button(125, 250, 95, 36, tr("Apps", "Store"), 0x39E7);
}

void drawHome() {
  gradient();
  tft.setTextColor(TFT_WHITE); tft.setTextDatum(MC_DATUM);
  tft.drawString(hhmm(), 30, 10, 2);
  const char *names[] = {"Calculator", "Stopwatch", "Settings"};
  const char *glyph[] = {"+-", "00", "@"};
  uint16_t col[] = {0xFCA0, 0x2104, 0x8410};
  for (int i = 0; i < 3; i++) {
    int x = 14 + i * 76;
    button(x, 40, 60, 60, glyph[i], col[i]);
    tft.setTextColor(TFT_WHITE); tft.drawString(names[i], x + 30, 112, 2);
  }
  button(14, 150, 60, 60, "Store", 0x8410);
  button(90, 150, 60, 60, "Wi-Fi", 0x8410);
  button(166, 150, 60, 60, "Cube", 0x8410);
  tft.fillRoundRect(70, 310, 100, 5, 2, TFT_WHITE);
}

void drawCalcValue() {
  tft.fillRect(0, 58, 240, 34, TFT_BLACK);
  tft.setTextDatum(MR_DATUM); tft.setTextColor(TFT_WHITE, TFT_BLACK); tft.drawString(cur, 232, 75, 4);
}
const char *KEYS[5][4] = {{"C","+-","%","/"},{"7","8","9","x"},{"4","5","6","-"},{"1","2","3","+"},{"0","",".","="}};
void drawCalc() {
  chrome("Calculator"); drawCalcValue();
  for (int r = 0; r < 5; r++) for (int c = 0; c < 4; c++) if (KEYS[r][c][0])
    button(4 + c * 59, 96 + r * 42, (r == 4 && c == 0) ? 114 : 55, 38, KEYS[r][c], c == 3 ? 0xFCA0 : 0x39E7);
}
void drawWatchValue() {
  uint32_t t = swAcc + (swRun ? millis() - swStart : 0);
  char b[12]; snprintf(b, 12, "%02u:%02u.%u", (unsigned)(t / 60000), (unsigned)(t / 1000 % 60), (unsigned)(t / 100 % 10));
  tft.setTextPadding(220); text(b, 120, 110, 6, TFT_WHITE, TFT_BLACK); tft.setTextPadding(0);
}
void drawWatch() {
  chrome("Stopwatch"); drawWatchValue();
  button(20, 190, 95, 60, "Reset", 0x39E7);
  button(125, 190, 95, 60, swRun ? "Stop" : "Start", swRun ? TFT_RED : 0x0500);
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
  if (scr == WIFI_KEYBOARD) { drawKeyboard(); return; }
  if (scr == APPSTORE) { drawAppStore(); return; }
  if (scr == CUBE) { drawCube(); return; }
}

TS_Point waitTap() {
  while (ts.touched()) delay(20);
  while (!ts.touched()) delay(20);
  delay(60); TS_Point p = ts.getPoint();
  while (ts.touched()) delay(20);
  return p;
}
void calibrate() {
  const int pts[3][2] = {{20, 20}, {220, 20}, {20, 300}}; TS_Point p[3];
  for (int i = 0; i < 3; i++) {
    tft.fillScreen(TFT_BLACK); text("Tap the dot", 120, 160, 4, TFT_WHITE, TFT_BLACK);
    tft.fillCircle(pts[i][0], pts[i][1], 6, TFT_RED); p[i] = waitTap(); delay(300);
  }
  cal.sw = abs(p[1].x - p[0].x) < abs(p[1].y - p[0].y);
  cal.u0 = cal.sw ? p[0].y : p[0].x; cal.u1 = cal.sw ? p[1].y : p[1].x;
  cal.v0 = cal.sw ? p[0].x : p[0].y; cal.v2 = cal.sw ? p[2].x : p[2].y;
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
      if (op == '+') acc += v; if (op == '-') acc -= v; if (op == 'x') acc *= v;
      if (op == '/') acc = v != 0 ? acc / v : NAN;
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

void gesture(int x0, int y0, int x, int y) {
  if (scr == LOCK) {
    if (y0 - y > 60) { scr = HOME; draw(); }
    return;
  }
  if (y0 > 295) { scr = HOME; draw(); return; }
  if (scr == HOME) {
    if (y > 35 && y < 125) { scr = x < 82 ? CALC : x < 158 ? WATCH : SETTINGS; draw(); return; }
    if (y > 140 && y < 220) {
      if (x < 82) scr = APPSTORE;
      else if (x < 158) { scanWifi(); scr = WIFI_LIST; }
      else scr = CUBE;
      draw(); return;
    }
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
      else { scanWifi(); scr = WIFI_LIST; draw(); return; }
    }
    if (y >= 250 && y <= 286) {
      if (x < 120) { inputBuf = bridgeIP; kbTarget = "bridge"; numMode = true; scr = WIFI_KEYBOARD; draw(); return; }
      else { scr = APPSTORE; draw(); return; }
    }
  }
  if (scr == WIFI_LIST) {
    if (y >= 60 && y < 60 + 30 * 6) {
      int idx = wifiScroll + (y - 60) / 30;
      if (idx < (int)wifiNetworks.size()) {
        wifiSSID = wifiNetworks[idx];
        inputBuf = "";
        kbTarget = "wifi";
        numMode = false;
        showPass = false;
        scr = WIFI_KEYBOARD;
        draw();
      }
      return;
    }
    if (y >= 245 && y < 273) {
      inputBuf = "";
      kbTarget = "ssid";
      numMode = false;
      showPass = false;
      scr = WIFI_KEYBOARD;
      draw();
      return;
    }
    if (y >= 280) {
      if (x < 120) { scanWifi(); draw(); return; }
      else { scr = HOME; draw(); return; }
    }
  }
  if (scr == WIFI_KEYBOARD) {
    if (!numMode) {
      String letters = shiftOn ? kbUpper : kbLower;
      int y0 = 72;
      for (int i = 0; i < 26; i++) {
        int row = i / 10, col = i % 10;
        int x1 = 6 + col * 23, y1 = y0 + row * 30;
        if (x >= x1 && x < x1 + 21 && y >= y1 && y < y1 + 26) {
          kbKey(String(letters[i])); return;
        }
      }
      if (y >= 170 && y < 198) {
        if (x < 66) { kbKey("123"); return; }
        if (x < 130) { kbKey("@"); return; }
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
    } else {
      if (numKeys.empty()) buildNumKeys();
      for (auto &k : numKeys) {
        if (x >= k.x && x < k.x + k.w && y >= k.y && y < k.y + k.h) {
          kbKey(k.label); return;
        }
      }
    }
  }
  if (scr == APPSTORE) {
    if (y >= 80 && y <= 150) {
      if (x < 120) {
        if (WiFi.status() != WL_CONNECTED) { scanWifi(); scr = WIFI_LIST; draw(); }
        else { HTTPClient http; http.begin("http://" + bridgeIP + ":8080/open?pkg=com.google.android.googlequicksearchbox"); http.GET(); http.end(); }
      } else {
        if (WiFi.status() != WL_CONNECTED) { scanWifi(); scr = WIFI_LIST; draw(); }
        else { HTTPClient http; http.begin("http://" + bridgeIP + ":8080/open?pkg=com.mojang.minecraftpe"); http.GET(); http.end(); }
      }
      return;
    }
    if (y >= 170 && y <= 240) {
      if (x < 120) { scr = CUBE; cubeAngle = 0; cubeTimer = millis(); draw(); return; }
      else { scr = HOME; draw(); return; }
    }
  }
  if (scr == CUBE) {
    if (y >= 280) { scr = HOME; draw(); }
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
  WiFi.mode(WIFI_STA);
  draw();
}

void loop() {
  static bool down = false; static int x0, y0, x1, y1;
  if (ts.touched()) {
    TS_Point p = ts.getPoint();
    int u = cal.sw ? p.y : p.x, v = cal.sw ? p.x : p.y;
    x1 = constrain(map(u, cal.u0, cal.u1, 20, 220), 0, 239);
    y1 = constrain(map(v, cal.v0, cal.v2, 20, 300), 0, 319);
    if (!down) { down = true; x0 = x1; y0 = y1; }
  } else if (down) { down = false; gesture(x0, y0, x1, y1); delay(50); }
  if (scr == WATCH && swRun && millis() - swDraw > 100) { swDraw = millis(); drawWatchValue(); }
  if (scr == CUBE) {
    if (millis() - cubeTimer > 50) {
      cubeTimer = millis();
      cubeAngle += 0.08f;
      drawCube();
    }
  }
  if (!down && nowMin() != lastMin && scr != WATCH && scr != CALC) draw();
  delay(10);
}
