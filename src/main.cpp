#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <Preferences.h>

TFT_eSPI tft;
SPIClass tspi(VSPI);
XPT2046_Touchscreen ts(33, 36);
Preferences prefs;

enum Screen { LOCK, HOME, CALC, WATCH, SETTINGS };
Screen scr = LOCK;

struct Cal { int sw, u0, u1, v0, v2; } cal;
int bright = 200, baseMin = 9 * 60 + 41, lastMin = -1;
bool swRun = false; uint32_t swStart = 0, swAcc = 0, swDraw = 0;
String cur = "0"; double acc = 0; char op = 0; bool fresh = true;

int nowMin() { return (baseMin + millis() / 60000) % 1440; }
String hhmm() { char b[6]; snprintf(b, 6, "%d:%02d", nowMin() / 60, nowMin() % 60); return b; }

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

void drawCalcValue() {
  tft.fillRect(0, 58, 240, 34, TFT_BLACK);
  tft.setTextDatum(MR_DATUM); tft.setTextColor(TFT_WHITE, TFT_BLACK); tft.drawString(cur, 232, 75, 4);
}
const char *KEYS[5][4] = {{"C","+-","%","/"},{"7","8","9","x"},{"4","5","6","-"},{"1","2","3","+"},{"0","",".","="}};

void drawWatchValue() {
  uint32_t t = swAcc + (swRun ? millis() - swStart : 0);
  char b[12]; snprintf(b, 12, "%02u:%02u.%u", (unsigned)(t / 60000), (unsigned)(t / 1000 % 60), (unsigned)(t / 100 % 10));
  tft.setTextPadding(220); text(b, 120, 110, 6, TFT_WHITE, TFT_BLACK); tft.setTextPadding(0);
}

void draw() {
  lastMin = nowMin();
  if (scr == LOCK) {
    gradient(); tft.setTextColor(TFT_WHITE); tft.setTextDatum(MC_DATUM);
    tft.drawString(hhmm(), 120, 80, 6);
    tft.drawString("Swipe up to unlock", 120, 285, 2);
    tft.fillRoundRect(70, 305, 100, 5, 2, TFT_WHITE);
  } else if (scr == HOME) {
    gradient(); tft.setTextColor(TFT_WHITE); tft.setTextDatum(MC_DATUM);
    tft.drawString(hhmm(), 30, 10, 2);
    const char *names[] = {"Calculator", "Stopwatch", "Settings"};
    const char *glyph[] = {"+-", "00", "@"};
    uint16_t col[] = {0xFCA0, 0x2104, 0x8410};
    for (int i = 0; i < 3; i++) {
      int x = 14 + i * 76;
      button(x, 40, 60, 60, glyph[i], col[i]);
      tft.setTextColor(TFT_WHITE); tft.drawString(names[i], x + 30, 112, 2);
    }
    tft.fillRoundRect(70, 310, 100, 5, 2, TFT_WHITE);
  } else if (scr == CALC) {
    chrome("Calculator"); drawCalcValue();
    for (int r = 0; r < 5; r++) for (int c = 0; c < 4; c++) if (KEYS[r][c][0])
      button(4 + c * 59, 96 + r * 42, (r == 4 && c == 0) ? 114 : 55, 38, KEYS[r][c], c == 3 ? 0xFCA0 : 0x39E7);
  } else if (scr == WATCH) {
    chrome("Stopwatch"); drawWatchValue();
    button(20, 190, 95, 60, "Reset", 0x39E7);
    button(125, 190, 95, 60, swRun ? "Stop" : "Start", swRun ? TFT_RED : 0x0500);
  } else {
    chrome("Settings");
    text("Brightness " + String(bright * 100 / 255) + "%", 120, 80, 2, TFT_WHITE, TFT_BLACK);
    button(20, 95, 95, 45, "-", 0x39E7); button(125, 95, 95, 45, "+", 0x39E7);
    text("Time " + hhmm(), 120, 175, 4, TFT_WHITE, TFT_BLACK);
    button(20, 200, 95, 45, "Hour", 0x39E7); button(125, 200, 95, 45, "Min", 0x39E7);
  }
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
  if (scr == LOCK) { if (y0 - y > 60) { scr = HOME; draw(); } return; }
  if (y0 > 295) { scr = HOME; draw(); return; }
  if (scr == HOME) {
    if (y > 35 && y < 125) { scr = x < 82 ? CALC : x < 158 ? WATCH : SETTINGS; draw(); }
  } else if (scr == CALC && y >= 96 && y < 306) {
    int r = (y - 96) / 42, c = constrain((x - 4) / 59, 0, 3);
    if (r == 4 && c == 1) c = 0;
    calcKey(KEYS[r][c]);
  } else if (scr == WATCH && y >= 190 && y <= 250) {
    if (x > 120) { if (swRun) swAcc += millis() - swStart; else swStart = millis(); swRun = !swRun; }
    else { swRun = false; swAcc = 0; }
    draw();
  } else if (scr == SETTINGS) {
    if (y >= 95 && y <= 140) { bright = constrain(bright + (x > 120 ? 25 : -25), 30, 255); ledcWrite(0, bright); draw(); }
    if (y >= 200 && y <= 245) { baseMin = (baseMin + (x > 120 ? 1 : 60)) % 1440; draw(); }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  tft.init(); tft.setRotation(0); tft.fillScreen(TFT_BLACK);
  ledcSetup(0, 5000, 8); ledcAttachPin(21, 0); ledcWrite(0, bright);
  tspi.begin(25, 39, 32, 33); ts.begin(tspi);
  prefs.begin("cyd");
  delay(1000);  // hold BOOT now to recalibrate
  if (digitalRead(0) == LOW || prefs.getBytes("cal", &cal, sizeof(cal)) != sizeof(cal)) calibrate();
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
  if (!down && nowMin() != lastMin && scr != WATCH && scr != CALC) draw();
  delay(10);
}
