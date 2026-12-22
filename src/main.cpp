#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>
#include <math.h>
#include <vector>
#include <utility>

TFT_eSPI tft;
SPIClass tspi(VSPI);
XPT2046_Touchscreen ts(33, 36);
Preferences prefs;
WebServer server(80);

enum Screen {
  SPLASH, LOCK, HOME, CALC, WATCH, SETTINGS,
  WIFI_LIST, WIFI_KB, APPSTORE, CUBE3D, MINECRAFT, HELPER, HELPER_KB, PHONE
};
Screen scr = SPLASH;

struct Cal { int sw, u0, u1, v0, v2; } cal;
int bright = 200, baseMin = 9 * 60 + 41, lastMin = -1;
bool swRun = false; uint32_t swStart = 0, swAcc = 0, swDraw = 0;
String cur = "0"; double acc = 0; char op = 0; bool fresh = true;

bool langRU = true;
String wifiSSID = "", wifiPass = "", bridgeIP = "192.168.4.1";
String inputBuf = "";
bool shiftOn = false, numMode = false, showPass = false;
String kbTarget = "wifi";
std::vector<String> wifiNets;
int wifiScroll = 0;
float cubeAngle = 0.0f; uint32_t cubeTimer = 0;

static const int MC_W = 5, MC_H = 4, MC_D = 5;
uint8_t mcWorld[MC_W][MC_H][MC_D];
float camX = 2.5f, camY = 3.0f, camZ = 5.5f, camYaw = 0.0f, camPitch = 0.3f;

String helperQ = "", helperA = "";
String phoneNumber = "";

struct Icon { String name; int x, y; uint16_t color; };
std::vector<Icon> icons;

void initIcons() {
  icons.clear();
  icons.push_back({"Calc",   14, 40, 0xFCA0});
  icons.push_back({"Watch",  90, 40, 0x2104});
  icons.push_back({"Settings",166,40, 0x8410});
  icons.push_back({"Store",  14, 150, 0x8410});
  icons.push_back({"Wi-Fi",  90, 150, 0x05E0});
  icons.push_back({"Cube",   166,150, 0x001F});
  icons.push_back({"Help",   14, 220, 0x0500});
  icons.push_back({"Phone",  90, 220, 0xF800});
}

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

void setupWeb() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("ESP32-Phone", "12345678");
  server.on("/", []() {
    server.send(200, "text/html",
      "<!doctype html><meta name=viewport content='width=device-width'>"
      "<h2>ESP32 Phone</h2>"
      "<p>Wi-Fi: ESP32-Phone / 12345678</p>"
      "<input id=n placeholder='Номер'><button onclick=call()>Позвонить</button>"
      "<script>function call(){location='tel:'+document.getElementById('n').value;}</script>");
  });
  server.on("/call", []() {
    phoneNumber = server.arg("num");
    server.send(200, "text/plain", "OK");
  });
  server.begin();
}

void drawSplash() {
  tft.fillScreen(TFT_BLACK);
  text("ESP32 OS", 120, 130, 6, TFT_WHITE, TFT_BLACK);
  text("v1.0", 120, 170, 2, TFT_WHITE, TFT_BLACK);
}

void drawLock() {
  gradient();
  tft.setTextColor(TFT_WHITE); tft.setTextDatum(MC_DATUM);
  tft.drawString(hhmm(), 120, 80, 6);
  tft.drawString(tr("Swipe up to unlock", "Swipe up"), 120, 285, 2);
  tft.fillRoundRect(70, 305, 100, 5, 2, TFT_WHITE);
}

void drawHome() {
  gradient();
  tft.setTextColor(TFT_WHITE); tft.setTextDatum(MC_DATUM);
  tft.drawString(hhmm(), 30, 10, 2);
  for (auto &ic : icons) {
    button(ic.x, ic.y, 60, 60, ic.name.substring(0, 4), ic.color);
    tft.drawString(ic.name, ic.x + 30, ic.y + 72, 2);
  }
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
  button(125, 190, 95, 60, swRun ? "Stop" : "Start", swRun ? 0xF800 : 0x0500);
}

void drawSettings() {
  chrome(tr("Settings", "Settings"));
  text(tr("Bright ", "Bright ") + String(bright * 100 / 255) + "%", 120, 78, 2, TFT_WHITE, TFT_BLACK);
  button(20, 92, 95, 38, "-", 0x39E7); button(125, 92, 95, 38, "+", 0x39E7);
  text(tr("Time ", "Time ") + hhmm(), 120, 148, 4, TFT_WHITE, TFT_BLACK);
  button(20, 166, 95, 36, "Hour", 0x39E7); button(125, 166, 95, 36, "Min", 0x39E7);
  button(20, 208, 95, 36, langRU ? "RU" : "EN", 0x39E7);
  button(125, 208, 95, 36, "Wi-Fi", 0x39E7);
  button(20, 250, 95, 36, "Bridge", 0x39E7);
  button(125, 250, 95, 36, "Store", 0x39E7);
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
  button(130, 280, 100, 28, "Back", 0x39E7);
}

const char* kbLower = "qwertyuiopasdfghjklzxcvbnm";
const char* kbUpper = "QWERTYUIOPASDFGHJKLZXCVBNM";

void drawKeyboard() {
  tft.fillScreen(TFT_BLACK);
  String title = kbTarget == "ssid" ? "Wi-Fi SSID"
               : kbTarget == "wifi" ? "Password"
               : kbTarget == "helper" ? "Ask"
               : kbTarget == "phone" ? "Number"
               : "Bridge IP";
  text(title, 120, 20, 2, TFT_WHITE, TFT_BLACK);
  tft.fillRoundRect(10, 36, 220, 28, 6, 0x2104);
  tft.setTextDatum(ML_DATUM); tft.setTextColor(TFT_WHITE, 0x2104);
  String show = inputBuf.length() ? inputBuf : "_";
  if (kbTarget == "wifi" && !showPass) {
    show = ""; for (int i = 0; i < inputBuf.length(); i++) show += "*";
    if (!show.length()) show = "_";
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
  button(20, 80, 90, 70, "Google", 0x8410);
  button(130, 80, 90, 70, "Minecraft", 0x8410);
  button(20, 170, 90, 70, "3D Cube", 0x8410);
  button(130, 170, 90, 70, "Back", 0x39E7);
}

void drawCube() {
  tft.fillScreen(TFT_BLACK);
  text("3D Cube", 120, 20, 4, TFT_WHITE, TFT_BLACK);
  float v[8][3] = {{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
  int edges[12][2] = {{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
  for (int e = 0; e < 12; e++) {
    auto rot = [&](int i) {
      float x = v[i][0], y = v[i][1], z = v[i][2];
      float cy = cos(cubeAngle), sy = sin(cubeAngle);
      float cx = cos(cubeAngle * 0.7f), sx = sin(cubeAngle * 0.7f);
      float x1 = x * cy - z * sy, z1 = x * sy + z * cy;
      float y1 = y * cx - z1 * sx; z1 = y * sx + z1 * cx;
      return std::pair<int,int>(120 + (int)(x1 * 60 / (3.0f - z1)), 160 + (int)(y1 * 60 / (3.0f - z1)));
    };
    auto a = rot(edges[e][0]), b = rot(edges[e][1]);
    tft.drawLine(a.first, a.second, b.first, b.second, TFT_WHITE);
  }
  button(80, 280, 80, 28, "Back", 0x39E7);
}

void mcInit() {
  for (int x = 0; x < MC_W; x++) for (int y = 0; y < MC_H; y++) for (int z = 0; z < MC_D; z++)
    mcWorld[x][y][z] = (y < 2) ? (y == 1 ? 1 : 2) : 0;
  camX = 2.5f; camY = 3.0f; camZ = 5.5f; camYaw = 0.0f; camPitch = 0.3f;
}

struct Pt2 { int x, y; };
Pt2 mcProject(float x, float y, float z) {
  float dx = x - camX, dy = y - camY, dz = z - camZ;
  float cy = cos(-camYaw), sy = sin(-camYaw);
  float x1 = dx * cy - dz * sy, z1 = dx * sy + dz * cy;
  float cx = cos(camPitch), sx = sin(camPitch);
  float y1 = dy * cx - z1 * sx, z2 = dy * sx + z1 * cx;
  float f = 200.0f / (z2 + 0.1f);
  return { 120 + (int)(x1 * f), 160 - (int)(y1 * f) };
}

void drawMinecraft() {
  tft.fillScreen(TFT_BLACK);
  text("Minecraft 3D", 120, 16, 2, TFT_WHITE, TFT_BLACK);
  for (int x = 0; x < MC_W; x++) for (int y = 0; y < MC_H; y++) for (int z = 0; z < MC_D; z++) {
    if (mcWorld[x][y][z] == 0) continue;
    float bx = x - MC_W/2.0f, by = y, bz = z - MC_D/2.0f, s = 0.5f;
    Pt2 v[8]; int idx = 0;
    for (int dx = -1; dx <= 1; dx += 2)
      for (int dy = -1; dy <= 1; dy += 2)
        for (int dz = -1; dz <= 1; dz += 2)
          v[idx++] = mcProject(bx + dx*s, by + dy*s, bz + dz*s);
    uint16_t col = (mcWorld[x][y][z] == 1 ? 0x8A22 : TFT_GRAY);
    int edges[12][2] = {{0,1},{1,3},{3,2},{2,0},{4,5},{5,7},{7,6},{6,4},{0,4},{1,5},{2,6},{3,7}};
    for (auto &e : edges) tft.drawLine(v[e[0]].x, v[e[0]].y, v[e[1]].x, v[e[1]].y, col);
  }
  button(10, 250, 45, 30, "<", 0x39E7);
  button(60, 250, 45, 30, "^", 0x39E7);
  button(110, 250, 45, 30, "v", 0x39E7);
  button(160, 250, 45, 30, ">", 0x39E7);
  button(10, 285, 95, 28, "Break", 0x2104);
  button(110, 285, 95, 28, "Place", 0x0500);
}

String fracToStr(double v) {
  for (int d = 1; d <= 64; d++) {
    double n = v * d;
    if (fabs(n - round(n)) < 1e-6) {
      long nn = (long)round(n);
      return d == 1 ? String(nn) : String(nn) + "/" + String(d);
    }
  }
  return String(v, 4);
}

String helperAnswer(const String &q0) {
  String q = q0; q.toLowerCase(); q.trim();
  if (!q.length()) return "?";
  if (q.indexOf("f=ma") >= 0 || q.indexOf("сила") >= 0) return "F = m * a";
  if (q.indexOf("плотность") >= 0) return "p = m / V";
  if (q.indexOf("скорость") >= 0) return "v = S / t";
  if (q.indexOf("процент") >= 0 || q.indexOf('%') >= 0) return "x% = x / 100";
  if (q.indexOf("вода") >= 0 || q.indexOf("h2o") >= 0) return "H2O";
  if (q.indexOf("пи") >= 0 || q.indexOf("pi") >= 0) return "3.14159";
  if (q.indexOf("привет") >= 0 || q.indexOf("hello") >= 0) return "Hi!";
  if (q.indexOf("столица") >= 0) return "Москва";

  int slash = q.indexOf('/');
  if (slash > 0) {
    int opi = -1; char opc = 0;
    for (int i = 0; i < (int)q.length(); i++) {
      char c = q[i];
      if (c == '+' || c == '-' || c == '*' || c == '/') {
        if (c == '/' && i == slash) continue;
        opi = i; opc = c; break;
      }
    }
    if (opi > 0) {
      String a = q.substring(0, slash);
      String b = q.substring(slash + 1, opi);
      int s2 = q.indexOf('/', opi + 1);
      if (s2 > 0) {
        String c = q.substring(opi + 1, s2);
        String d = q.substring(s2 + 1);
        double av = a.toDouble(), bv = b.toDouble(), cv = c.toDouble(), dv = d.toDouble();
        double res = 0;
        if (opc == '+') res = (av * dv + cv * bv) / (bv * dv);
        else if (opc == '-') res = (av * dv - cv * bv) / (bv * dv);
        else if (opc == '*') res = (av * cv) / (bv * dv);
        else if (opc == '/') res = (av * dv) / (bv * cv);
        return fracToStr(res);
      }
    }
  }

  int eq = q.indexOf('=');
  if (eq > 0) {
    String left = q.substring(0, eq), right = q.substring(eq + 1);
    int xp = left.indexOf('x');
    if (xp > 0) {
      double a = left.substring(0, xp).toDouble();
      double b = left.substring(xp + 1).toDouble();
      double c = right.toDouble();
      if (a != 0) return "x = " + String((c - b) / a, 4);
    }
  }
  return "Unknown";
}

void drawHelper() {
  chrome("Helper");
  tft.setTextDatum(TL_DATUM); tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(helperQ, 10, 70, 2);
  tft.drawString(helperA, 10, 110, 4);
  button(10, 160, 100, 40, "Ask", 0x0500);
  button(130, 160, 100, 40, "Back", 0x39E7);
}

void drawPhone() {
  chrome("Phone");
  text("Phone number:", 120, 70, 2, TFT_WHITE, TFT_BLACK);
  text(phoneNumber.length() ? phoneNumber : "_", 120, 100, 4, TFT_WHITE, TFT_BLACK);
  button(10, 150, 100, 40, "Dial", 0x0500);
  button(130, 150, 100, 40, "Back", 0x39E7);
  text("Wi-Fi: ESP32-Phone / 12345678", 120, 220, 2, TFT_CYAN, TFT_BLACK);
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
  if (scr == CUBE3D) { drawCube(); return; }
  if (scr == MINECRAFT) { drawMinecraft(); return; }
  if (scr == HELPER) { drawHelper(); return; }
  if (scr == HELPER_KB) { drawKeyboard(); return; }
  if (scr == PHONE) { drawPhone(); return; }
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
    tft.fillCircle(pts[i][0], pts[i][1], 6, 0xF800); p[i] = waitTap(); delay(300);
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

void scanWifi() {
  WiFi.mode(WIFI_STA); WiFi.disconnect(); delay(100);
  wifiNets.clear();
  int n = WiFi.scanNetworks(false, true);
  for (int i = 0; i < n && i < 20; i++) wifiNets.push_back(WiFi.SSID(i));
  wifiScroll = 0;
}

void kbKey(String k) {
  if (k == "123") { numMode = true; drawKeyboard(); return; }
  if (k == "ABC") { numMode = false; drawKeyboard(); return; }
  if (k == "SHIFT" || k == "abc") { shiftOn = !shiftOn; drawKeyboard(); return; }
  if (k == "SHOW" || k == "HIDE") { showPass = !showPass; drawKeyboard(); return; }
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
    } else if (kbTarget == "bridge") {
      bridgeIP = inputBuf;
    } else if (kbTarget == "helper") {
      helperQ = inputBuf;
      helperA = helperAnswer(helperQ);
      inputBuf = "";
      scr = HELPER;
      draw();
      return;
    } else if (kbTarget == "phone") {
      phoneNumber = inputBuf;
      inputBuf = "";
      scr = PHONE;
      draw();
      return;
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

void handleKbTap(int x, int y) {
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
      if (x < 118) {
        if (showPass) kbKey("HIDE"); else kbKey("SHOW");
        return;
      }
      kbKey("Cancel");
      return;
    }
    return;
  }

  const char* k[4][3] = {{"1","2","3"},{"4","5","6"},{"7","8","9"},{".","0","DEL"}};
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
    if (x >= 10 && x < 118) {
      if (showPass) kbKey("HIDE"); else kbKey("SHOW");
      return;
    }
    if (x >= 122 && x < 230) {
      kbKey("Cancel");
      return;
    }
  }
}

void gesture(int x0, int y0, int x, int y) {
  if (scr == LOCK) {
    if (y0 - y > 60) {
      scr = HOME;
      draw();
    }
    return;
  }
  if (scr == HOME) {
    for (int i = 0; i < (int)icons.size(); i++) {
      if (x >= icons[i].x && x < icons[i].x + 60 && y >= icons[i].y && y < icons[i].y + 60) {
        if (icons[i].name == "Calc") scr = CALC;
        else if (icons[i].name == "Watch") scr = WATCH;
        else if (icons[i].name == "Settings") scr = SETTINGS;
        else if (icons[i].name == "Store") scr = APPSTORE;
        else if (icons[i].name == "Wi-Fi") { scanWifi(); scr = WIFI_LIST; }
        else if (icons[i].name == "Cube") { scr = CUBE3D; cubeAngle = 0; cubeTimer = millis(); }
        else if (icons[i].name == "Help") { inputBuf = ""; kbTarget = "helper"; numMode = false; scr = HELPER_KB; }
        else if (icons[i].name == "Phone") { scr = PHONE; }
        draw();
        return;
      }
    }
    return;
  }
  if (scr == CALC && y >= 96 && y < 306) {
    int r = (y - 96) / 42, c = constrain((x - 4) / 59, 0, 3);
    if (r == 4 && c == 1) c = 0;
    calcKey(KEYS[r][c]);
    return;
  }
  if (scr == WATCH && y >= 190 && y <= 250) {
    if (x > 120) { if (swRun) swAcc += millis() - swStart; else swStart = millis(); swRun = !swRun; }
    else { swRun = false; swAcc = 0; }
    draw();
    return;
  }
  if (scr == SETTINGS) {
    if (y >= 92 && y <= 132) { bright = constrain(bright + (x > 120 ? 25 : -25), 30, 255); ledcWrite(0, bright); draw(); return; }
    if (y >= 166 && y <= 202) { baseMin = (baseMin + (x > 120 ? 1 : 60)) % 1440; draw(); return; }
    if (y >= 208 && y <= 244) {
      if (x < 120) { langRU = !langRU; draw(); return; }
      else { scanWifi(); scr = WIFI_LIST; draw(); return; }
    }
    if (y >= 250 && y <= 286) {
      if (x < 120) { inputBuf = bridgeIP; kbTarget = "bridge"; numMode = true; scr = WIFI_KB; draw(); return; }
      else { scr = APPSTORE; draw(); return; }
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
    if (y >= 245 && y < 273) {
      inputBuf = ""; kbTarget = "ssid"; numMode = false; showPass = false; scr = WIFI_KB; draw(); return;
    }
    if (y >= 280) {
      if (x < 120) { scanWifi(); draw(); return; }
      else { scr = HOME; draw(); return; }
    }
    return;
  }
  if (scr == WIFI_KB || scr == HELPER_KB) {
    handleKbTap(x, y);
    return;
  }
  if (scr == APPSTORE) {
    if (y >= 80 && y <= 150) {
      if (x < 120) { scr = HOME; draw(); }
      else { mcInit(); scr = MINECRAFT; draw(); }
      return;
    }
    if (y >= 170 && y <= 240) {
      if (x < 120) { scr = CUBE3D; cubeAngle = 0; cubeTimer = millis(); draw(); return; }
      else { scr = HOME; draw(); return; }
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
      if (x < 120) {
        int bx = constrain((int)round(camX) + MC_W/2, 0, MC_W-1);
        int bz = constrain((int)round(camZ) + MC_D/2, 0, MC_D-1);
        for (int y2 = MC_H - 1; y2 >= 0; y2--) if (mcWorld[bx][y2][bz] != 0) { mcWorld[bx][y2][bz] = 0; break; }
      } else {
        int bx = constrain((int)round(camX) + MC_W/2, 0, MC_W-1);
        int bz = constrain((int)round(camZ) + MC_D/2, 0, MC_D-1);
        for (int y2 = 0; y2 < MC_H; y2++) if (mcWorld[bx][y2][bz] == 0) { mcWorld[bx][y2][bz] = 1; break; }
      }
      drawMinecraft(); return;
    }
    return;
  }
  if (scr == HELPER) {
    if (y >= 160 && y <= 200) {
      if (x < 120) { inputBuf = ""; kbTarget = "helper"; numMode = false; scr = HELPER_KB; draw(); return; }
      else { scr = HOME; draw(); return; }
    }
    return;
  }
  if (scr == PHONE) {
    if (y >= 150 && y <= 190) {
      if (x < 120) { inputBuf = ""; kbTarget = "phone"; numMode = true; scr = WIFI_KB; draw(); return; }
      else { scr = HOME; draw(); return; }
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
  delay(500);
  if (digitalRead(0) == LOW || prefs.getBytes("cal", &cal, sizeof(cal)) != sizeof(cal)) calibrate();
  initIcons();
  setupWeb();
  draw();
}

void loop() {
  server.handleClient();
  static bool down = false; static int x0, y0, x1, y1;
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
  if (scr == CUBE3D && millis() - cubeTimer > 50) { cubeTimer = millis(); cubeAngle += 0.08f; drawCube(); }
  if (scr == MINECRAFT && millis() - cubeTimer > 120) { cubeTimer = millis(); drawMinecraft(); }
  if (!down && nowMin() != lastMin && scr != WATCH && scr != CALC && scr != MINECRAFT) draw();
  delay(10);
}
