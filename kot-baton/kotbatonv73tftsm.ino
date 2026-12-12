/// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 1 ИЗ 24: БИБЛИОТЕКИ, ПИНЫ И ПРОТОТИПЫ
// =========================================================================
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Arduino_JSON.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "time.h"
#include <math.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

#define SCREEN_WIDTH  240
#define SCREEN_HEIGHT 240

#define TFT_SCLK   4
#define TFT_MOSI   6
#define TFT_DC     3
#define TFT_RST    10
#define TFT_CS     -1
#define TFT_BLK    5

#define BUZZER_PIN 2
#define TOUCH_PIN  7

#define C_BG        0x0000
#define C_WHITE     0xFFFF
#define C_CYAN      0x07FF
#define C_EYE_CYAN  0x07FF
#define C_EYE_GOLD  0xFEA0
#define C_BLUE      0x051F
#define C_YELLOW    0xFFE0
#define C_ORANGE    0xFD20
#define C_GREEN     0x07E0
#define C_PINK      0xF81F
#define C_RED       0xF800
#define C_PURPLE    0x781F
#define C_DARK_CARD 0x10A2
#define C_GRAY      0x4228
#define C_LIGHT     0x9CD3

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16 display(SCREEN_WIDTH, SCREEN_HEIGHT);
U8G2_FOR_ADAFRUIT_GFX u8g2_for_adafruit_gfx;
WebServer server(80);

void pushFrame() {
  tft.drawRGBBitmap(0, 0, display.getBuffer(), SCREEN_WIDTH, SCREEN_HEIGHT);
}

String aiThought = "Заряд 100%, усы на месте, мурчание в норме!";
String lastAiError = "";
unsigned long lastAiCallTime = 0;
bool isOfflineMode = false;
extern String tzString;

struct Eye;
void drawUltraProEye(Eye& e, bool isLeft);
void startRpsGame();
void drawAiThoughtPage();
void rollDiceD6();
void flipCoin();
void rollDicePoly(bool toggleType);
void showWebAppAddressScreen();
void fetchAiCatArt(String customSubject);
void setupWebServerRoutes();
void handleSingleTapAction();
void handleDoubleTapAction();
void handleTripleTapAction();
void startUniqueCharacterCycle(int forcedChar);
void triggerNextUniqueMoodAndChar();
int getNextUniqueSaver(int totalSavers);
bool smartConnectWiFi(bool silentBackground);



// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 2 ИЗ 24: БИТОВЫЕ ИКОНКИ (PROGMEM)
// =========================================================================
// Иконки для игры Камень-Ножницы-Бумага (24x24 пикселя)
const unsigned char bmp_rock[] PROGMEM = {
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x7e,0x00,0x03,0xff,0xc0,0x07,0xff,0xe0,0x0f,0xff,0xf0,
  0x1f,0xff,0xf8,0x3f,0xff,0xfc,0x3f,0xff,0xfc,0x7f,0xff,0xfe,0x7f,0xff,0xfe,0x7f,0xff,0xfe,
  0x7f,0xff,0xfe,0x7f,0xff,0xfe,0x3f,0xff,0xfc,0x3f,0xff,0xfc,0x1f,0xff,0xf8,0x0f,0xff,0xf0,
  0x07,0xff,0xe0,0x01,0xff,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};
const unsigned char bmp_scissors[] PROGMEM = {
  0x00,0x00,0x00,0x18,0x00,0x18,0x3c,0x00,0x3c,0x3c,0x00,0x3c,0x1e,0x00,0x78,0x0f,0x00,0xf0,
  0x07,0x81,0xe0,0x03,0xc3,0xc0,0x01,0xe7,0x80,0x00,0xff,0x00,0x00,0x7e,0x00,0x00,0x7e,0x00,
  0x00,0xff,0x00,0x01,0xe7,0x80,0x03,0xc3,0xc0,0x07,0x81,0xe0,0x0f,0x00,0xf0,0x1f,0x81,0xf8,
  0x3f,0xc3,0xfc,0x39,0xc3,0x9c,0x39,0xc3,0x9c,0x1f,0x81,0xf8,0x00,0x00,0x00,0x00,0x00,0x00
};
const unsigned char bmp_paper[] PROGMEM = {
  0x00,0x00,0x00,0x07,0xff,0xc0,0x07,0xff,0xe0,0x07,0xff,0xf0,0x07,0xff,0xf8,0x07,0x00,0x38,
  0x07,0x00,0x38,0x07,0xff,0xb8,0x07,0x00,0x38,0x07,0x00,0x38,0x07,0xff,0xb8,0x07,0x00,0x38,
  0x07,0x00,0x38,0x07,0xff,0xb8,0x07,0x00,0x38,0x07,0x00,0x38,0x07,0x00,0x38,0x07,0x00,0x38,
  0x07,0xff,0xf8,0x07,0xff,0xf8,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};

// Большие иконки погоды (32x32 пикселя)
const unsigned char bmp_clear[] PROGMEM = {
  0x00,0x00,0x00,0x00,0x00,0x01,0x80,0x00,0x00,0x01,0x80,0x00,0x00,0x01,0x80,0x00,
  0x00,0x00,0x00,0x00,0x01,0x03,0xc0,0x80,0x00,0x0f,0xf0,0x00,0x00,0x3f,0xfc,0x00,
  0x00,0x7f,0xfe,0x00,0x00,0xff,0xff,0x00,0x06,0xff,0xff,0x60,0x06,0xff,0xff,0x60,
  0x06,0xff,0xff,0x60,0x00,0xff,0xff,0x00,0x3e,0xff,0xff,0x7c,0x3e,0xff,0xff,0x7c,
  0x3e,0xff,0xff,0x7c,0x00,0xff,0xff,0x00,0x06,0xff,0xff,0x60,0x06,0xff,0xff,0x60,
  0x06,0xff,0xff,0x60,0x00,0xff,0xff,0x00,0x00,0x7f,0xfe,0x00,0x00,0x3f,0xfc,0x00,
  0x01,0x0f,0xf0,0x80,0x00,0x03,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x80,0x00,
  0x00,0x01,0x80,0x00,0x00,0x01,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};
const unsigned char bmp_clouds[] PROGMEM = {
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x03,0xe0,0x00,
  0x00,0x0f,0xf8,0x00,0x00,0x1f,0xfc,0x00,0x00,0x3f,0xfe,0x00,0x00,0x3f,0xff,0x00,
  0x00,0x7f,0xff,0x80,0x00,0xff,0xff,0xc0,0x00,0xff,0xff,0xe0,0x01,0xff,0xff,0xf0,
  0x03,0xff,0xff,0xf8,0x07,0xff,0xff,0xfc,0x07,0xff,0xff,0xfc,0x0f,0xff,0xff,0xfe,
  0x0f,0xff,0xff,0xfe,0x1f,0xff,0xff,0xff,0x1f,0xff,0xff,0xff,0x1f,0xff,0xff,0xff,
  0x1f,0xff,0xff,0xff,0x1f,0xff,0xff,0xff,0x1f,0xff,0xff,0xff,0x0f,0xff,0xff,0xfe,
  0x07,0xff,0xff,0xfc,0x03,0xff,0xff,0xf8,0x00,0xff,0xff,0xe0,0x00,0x3f,0xff,0x80,
  0x00,0x0f,0xfe,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};
const unsigned char bmp_rain[] PROGMEM = {
  0x00,0x00,0x00,0x00,0x00,0x03,0xe0,0x00,0x00,0x0f,0xf8,0x00,0x00,0x1f,0xfc,0x00,
  0x00,0x3f,0xfe,0x00,0x00,0x7f,0xff,0x80,0x00,0xff,0xff,0xc0,0x01,0xff,0xff,0xf0,
  0x03,0xff,0xff,0xf8,0x07,0xff,0xff,0xfc,0x0f,0xff,0xff,0xfe,0x1f,0xff,0xff,0xff,
  0x1f,0xff,0xff,0xff,0x1f,0xff,0xff,0xff,0x1f,0xff,0xff,0xff,0x0f,0xff,0xff,0xfe,
  0x07,0xff,0xff,0xfc,0x03,0xff,0xff,0xf8,0x00,0xff,0xff,0xe0,0x00,0x3f,0xff,0x80,
  0x00,0x0f,0xfe,0x00,0x00,0x00,0x00,0x00,0x00,0x60,0x0c,0x00,0x00,0x60,0x0c,0x00,
  0x00,0xe0,0x1c,0x00,0x00,0xc0,0x18,0x00,0x03,0x80,0x70,0x00,0x03,0x80,0x70,0x00,
  0x03,0x00,0x60,0x00,0x02,0x00,0x40,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};

// Мини-иконки прогноза на 3 дня (16x16) и декоративные значки (8x8, 16x16)
const unsigned char mini_sun[] PROGMEM = { 0x00,0x00,0x01,0x80,0x00,0x00,0x10,0x08,0x04,0x20,0x03,0xc0,0x27,0xe4,0x07,0xe0,0x07,0xe0,0x27,0xe4,0x03,0xc0,0x04,0x20,0x10,0x08,0x00,0x00,0x01,0x80,0x00,0x00 };
const unsigned char mini_cloud[] PROGMEM = { 0x00,0x00,0x00,0x00,0x01,0xc0,0x07,0xe0,0x0f,0xf0,0x1f,0xf8,0x1f,0xf8,0x3f,0xfc,0x3f,0xfc,0x7f,0xfe,0x3f,0xfe,0x1f,0xfc,0x0f,0xf0,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char mini_rain[] PROGMEM = { 0x00,0x00,0x00,0x00,0x01,0xc0,0x07,0xe0,0x0f,0xf0,0x1f,0xf8,0x1f,0xf8,0x3f,0xfc,0x3f,0xfc,0x7f,0xfe,0x3f,0xfe,0x1f,0xfc,0x00,0x00,0x44,0x44,0x22,0x22,0x11,0x11 };
const unsigned char bmp_tiny_drop[] PROGMEM = { 0x10,0x38,0x7c,0xfe,0xfe,0x7c,0x38,0x00 };
const unsigned char bmp_heart[] PROGMEM = { 0x00,0x00,0x0c,0x60,0x1e,0xf0,0x3f,0xf8,0x7f,0xfc,0x7f,0xfc,0x7f,0xfc,0x3f,0xf8,0x1f,0xf0,0x0f,0xe0,0x07,0xc0,0x03,0x80,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_zzz[] PROGMEM = { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x3c,0x00,0x0c,0x00,0x18,0x00,0x30,0x00,0x7e,0x00,0x00,0x3c,0x00,0x0c,0x00,0x18,0x00,0x30,0x00,0x7c,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_anger[] PROGMEM = { 0x00,0x00,0x11,0x10,0x2a,0x90,0x44,0x40,0x80,0x20,0x80,0x20,0x44,0x40,0x2a,0x90,0x11,0x10,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_question[] PROGMEM = { 0x00,0x00,0x03,0xc0,0x07,0xe0,0x0c,0x30,0x0c,0x30,0x00,0x60,0x01,0xc0,0x01,0x80,0x01,0x80,0x00,0x00,0x01,0x80,0x01,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_star[] PROGMEM = { 0x00,0x00,0x01,0x80,0x01,0x80,0x03,0xc0,0x3f,0xfc,0x1f,0xf8,0x07,0xe0,0x0f,0xf0,0x0f,0xf0,0x1c,0x38,0x30,0x0c,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_note[] PROGMEM = { 0x00,0x00,0x01,0xf0,0x01,0xf8,0x01,0x98,0x01,0x80,0x01,0x80,0x01,0x80,0x07,0x80,0x0f,0x80,0x0f,0x80,0x07,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_horns[] PROGMEM = { 0x00,0x00,0x20,0x04,0x30,0x0c,0x38,0x1c,0x1c,0x38,0x1e,0x78,0x0f,0xf0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_crown[] PROGMEM = { 0x00,0x00,0x01,0x80,0x21,0x84,0x33,0xcc,0x3f,0xfc,0x3f,0xfc,0x1f,0xf8,0x1f,0xf8,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_bow[] PROGMEM = { 0x00,0x00,0x18,0x18,0x3c,0x3c,0x3e,0x7c,0x3f,0xfc,0x3e,0x7c,0x3c,0x3c,0x18,0x18,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_butterfly[] PROGMEM = { 0x00,0x00,0x24,0x24,0x72,0x4e,0x79,0x9e,0x7f,0xfe,0x3d,0xbc,0x39,0x9c,0x18,0x18,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 3 ИЗ 24: БУЗЕР (КАНАЛ 1) И 15 МЕЛОДИЙ
// =========================================================================
bool soundMuted = false;

bool isSilentNightTime() {
  struct tm t;
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
  setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
  tzset();
  localtime_r(&now, &t);

  int currentMinutes = t.tm_hour * 60 + t.tm_min;
  const int silentStart = 21 * 60 + 30;
  const int silentEnd   = 6 * 60 + 30;
  return (currentMinutes >= silentStart || currentMinutes < silentEnd);
}

void playNote(int freq, int dur) {
  if (soundMuted || isSilentNightTime()) return;
  if (freq <= 0) {
    ledcWriteTone(1, 0);
    delay(dur);
    return;
  }
  ledcWriteTone(1, freq);
  delay(dur);
  ledcWriteTone(1, 0);
  delay((int)(dur * 0.15f));
}

void playHappySound()    { playNote(1046, 70); playNote(1319, 200); }
void playLevelUpMelody() { int n[] = { 1319, 1568, 2637, 2093, 2349, 3136 }; for (int i = 0; i < 6; i++) playNote(n[i], 60); }
void playSecretMelody()  { int n[] = { 1568, 1480, 1245, 880, 831, 1319, 1661, 2093 }; for (int i = 0; i < 8; i++) playNote(n[i], 65); }
void playMusicMelody()   { int n[] = { 523, 659, 784, 1047, 784, 1047 }; for (int i = 0; i < 6; i++) playNote(n[i], 60); }
void playHourlyMelody()  { playNote(659, 140); playNote(523, 140); playNote(587, 140); playNote(392, 260); }
void playTapSound()      { playNote(900, 28); }
void playR2D2Sound()     { int n[] = { 1800, 2400, 1400, 2900, 1600, 2200, 3100 }; for (int i = 0; i < 7; i++) playNote(n[i], 40); }
void playBatmanMelody()  { int n[] = { 294, 294, 277, 277, 262, 262, 277, 277, 294 }; int d[] = { 85, 85, 85, 85, 85, 85, 85, 85, 220 }; for (int i = 0; i < 9; i++) playNote(n[i], d[i]); }
void playPiratesMelody() { int n[] = { 330, 392, 440, 440, 440, 494, 523, 523 }; int d[] = { 75, 75, 120, 120, 75, 75, 120, 170 }; for (int i = 0; i < 8; i++) playNote(n[i], d[i]); }
void playPacmanMelody()  { int n[] = { 494, 1046, 740, 622, 1046, 740, 622 }; int d[] = { 70, 70, 70, 70, 45, 85, 150 }; for (int i = 0; i < 7; i++) playNote(n[i], d[i]); }
void playTetrisMelody()  { int n[] = { 659, 494, 523, 587, 523, 494, 440 }; int d[] = { 120, 70, 70, 120, 70, 70, 150 }; for (int i = 0; i < 7; i++) playNote(n[i], d[i]); }
void playMarioMelody()   { int n[] = { 659, 659, 0, 659, 0, 523, 659, 784, 392 }; int d[] = { 80, 80, 60, 80, 60, 80, 110, 160, 180 }; for (int i = 0; i < 9; i++) playNote(n[i], d[i]); }
void playImperialMarch() { int n[] = { 440, 440, 440, 349, 523, 440, 349, 523, 440 }; int d[] = { 170, 170, 170, 120, 55, 170, 120, 55, 260 }; for (int i = 0; i < 9; i++) playNote(n[i], d[i]); }
void playHarryPotter()   { int n[] = { 494, 659, 784, 740, 659, 988, 880, 740 }; int d[] = { 100, 150, 75, 100, 180, 100, 220, 220 }; for (int i = 0; i < 8; i++) playNote(n[i], d[i]); }
void playKuznechik()     { int n[] = { 440, 330, 440, 330, 440, 415, 415, 0, 415, 330, 415, 330, 415, 440 }; int d[] = { 90, 90, 90, 90, 90, 90, 130, 40, 90, 90, 90, 90, 90, 180 }; for (int i = 0; i < 14; i++) playNote(n[i], d[i]); }
void playYolochka()      { int n[] = { 392, 659, 659, 587, 659, 523, 392, 392, 392, 659, 659, 698, 880, 784 }; int d[] = { 110, 110, 110, 110, 110, 110, 140, 90, 110, 110, 110, 110, 110, 220 }; for (int i = 0; i < 14; i++) playNote(n[i], d[i]); }
void playNokiaTune()     { int n[] = { 1319, 1175, 740, 831, 1109, 988, 587, 659, 988, 880, 554, 659, 880 }; int d[] = { 70, 70, 130, 130, 70, 70, 130, 130, 70, 70, 130, 130, 240 }; for (int i = 0; i < 13; i++) playNote(n[i], d[i]); }

void playRandomMelody() {
  int r = random(0, 15);
  if (r == 0) playLevelUpMelody();
  else if (r == 1) playSecretMelody();
  else if (r == 2) playMusicMelody();
  else if (r == 3) playR2D2Sound();
  else if (r == 4) playBatmanMelody();
  else if (r == 5) playPiratesMelody();
  else if (r == 6) playPacmanMelody();
  else if (r == 7) playTetrisMelody();
  else if (r == 8) playMarioMelody();
  else if (r == 9) playImperialMarch();
  else if (r == 10) playHarryPotter();
  else if (r == 11) playKuznechik();
  else if (r == 12) playYolochka();
  else if (r == 13) playNokiaTune();
  else playHappySound();
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 4 ИЗ 24: 7 ХАРАКТЕРОВ И 70 УНИКАЛЬНЫХ ГЛАЗ
// =========================================================================
int currentPage = 0;
bool isAsleep = false;
bool isLocked = false;
bool isNightDim = false;
unsigned long lastActivity = 0;

int currentPersonality = 0;
int currentSubMood = 0;

uint16_t eyeThemeColor = 0;
bool eyeThemeAuto = true;

int currentThemeIndex = 0;
const uint16_t themePalette[9] = {
  0x07FF, // 0: Неон (Циан)
  0xFEA0, // 1: Янтарь
  0xF81F, // 2: Киберпанк (Розовый)
  0x07E0, // 3: Матрица (Зелёный)
  0xFFFF, // 4: Снег (Белый)
  0xF800, // 5: Рубин (Красный)
  0xFD20, // 6: Апельсин (Оранжевый)
  0x051F, // 7: Сапфир (Голубой)
  0x781F  // 8: Аметист (Фиолетовый)
};

// 0..69: 70 уникальных форм глаз и кошачьих мордочек
enum EyeShape {
  // 0: Кот-Батон (0..9)
  EYE_CAT_NORMAL = 0,
  EYE_CAT_PURR = 1,
  EYE_CAT_BLINK_WINK = 2,
  EYE_CAT_BIG_PUPIL = 3,
  EYE_CAT_HAPPY_ARC = 4,
  EYE_CAT_SIDE_GLANCE = 5,
  EYE_CAT_HEART_EYES = 6,
  EYE_CAT_SLEEPY_LID = 7,
  EYE_CAT_UWU = 8,
  EYE_CAT_PLAYFUL = 9,

  // 1: Учёный (10..19)
  EYE_SCI_GLASSES = 10,
  EYE_SCI_MONOCLE = 11,
  EYE_SCI_SCANNER = 12,
  EYE_SCI_SQUINT_THINK = 13,
  EYE_SCI_BINARY = 14,
  EYE_SCI_EUREKA = 15,
  EYE_SCI_CALCULATE = 16,
  EYE_SCI_RETICLE = 17,
  EYE_SCI_WISE_BROW = 18,
  EYE_SCI_NERD_SQUARE = 19,

  // 2: Хулиган (20..29)
  EYE_HUL_SMIRK = 20,
  EYE_HUL_ANGRY_V = 21,
  EYE_HUL_WINK_GRIN = 22,
  EYE_HUL_SUNGLASSES = 23,
  EYE_HUL_DEVIL = 24,
  EYE_HUL_SUSPICIOUS = 25,
  EYE_HUL_CRAZY = 26,
  EYE_HUL_CROSS_EYE = 27,
  EYE_HUL_LASER = 28,
  EYE_HUL_PIRATE = 29,

  // 3: Мечтатель (30..39)
  EYE_DRM_STARRY = 30,
  EYE_DRM_SPARKLE = 31,
  EYE_DRM_MOON_LIDS = 32,
  EYE_DRM_LOOK_UP = 33,
  EYE_DRM_SOFT_OVAL = 34,
  EYE_DRM_CLOUD_BROW = 35,
  EYE_DRM_DIZZY_SWIRL = 36,
  EYE_DRM_GENTLE_WINK = 37,
  EYE_DRM_DAZZLE = 38,
  EYE_DRM_DAYDREAM = 39,

  // 4: Робот-Ассистент (40..49)
  EYE_BOT_LED_ROUND = 40,
  EYE_BOT_VISOR_BAR = 41,
  EYE_BOT_PIXEL_GRID = 42,
  EYE_BOT_TARGET = 43,
  EYE_BOT_HAPPY_CARET = 44,
  EYE_BOT_LOADING = 45,
  EYE_BOT_CYBORG = 46,
  EYE_BOT_SHIELD = 47,
  EYE_BOT_EQUALIZER = 48,
  EYE_BOT_STANDBY = 49,

  // 5: Принцесса (50..59)
  EYE_PRN_LASHES = 50,
  EYE_PRN_CROWN = 51,
  EYE_PRN_HEART_BLUSH = 52,
  EYE_PRN_DIAMOND = 53,
  EYE_PRN_CUTE_WINK = 54,
  EYE_PRN_BOW_EYES = 55,
  EYE_PRN_PRINCESS_ARC = 56,
  EYE_PRN_ROYAL_GAZE = 57,
  EYE_PRN_KISS = 58,
  EYE_PRN_STAR_LASH = 59,

  // 6: Ниндзя-Кот (60..69)
  EYE_NIN_MASK_SLIT = 60,
  EYE_NIN_SHARINGAN = 61,
  EYE_NIN_STEALTH = 62,
  EYE_NIN_SHURIKEN = 63,
  EYE_NIN_BANDANA = 64,
  EYE_NIN_FOCUS = 65,
  EYE_NIN_SHADOW_WINK = 66,
  EYE_NIN_DRAGON = 67,
  EYE_NIN_STRIKE = 68,
  EYE_NIN_ZEN = 69,

  EYE_SLEEP = 70,
  EYE_BOOT  = 71
};

const int personalityMoods[7][10] = {
  { 0,  1,  2,  3,  4,  5,  6,  7,  8,  9 },
  { 10, 11, 12, 13, 14, 15, 16, 17, 18, 19 },
  { 20, 21, 22, 23, 24, 25, 26, 27, 28, 29 },
  { 30, 31, 32, 33, 34, 35, 36, 37, 38, 39 },
  { 40, 41, 42, 43, 44, 45, 46, 47, 48, 49 },
  { 50, 51, 52, 53, 54, 55, 56, 57, 58, 59 },
  { 60, 61, 62, 63, 64, 65, 66, 67, 68, 69 }
};

const char* personalityNames[7] = {
  "Кот-Батон", "Учёный", "Хулиган", "Мечтатель", "Робот", "Принцесса", "Ниндзя-Кот"
};
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 5 ИЗ 24: ФИЗИКА ГЛАЗ И ПАМЯТЬ NVS
// =========================================================================
const uint16_t personalityColors[7] = {
  C_EYE_CYAN, C_EYE_GOLD, C_RED, C_PINK, C_CYAN, 0xF8B2, C_GREEN
};

const float EYE_BASE_W = 54.0f;
const float EYE_BASE_H = 74.0f;
const int   EYE_SPACING = 66;
const int   EYE_CENTER_Y = 120;

struct Eye {
  float x, y;
  float targetX, targetY;
  float w, h;
  float targetW, targetH;
  float radius;
  float blinkFactor;
  float upperLidAngle;
  float lowerLidAngle;
  uint16_t color;
  int shape;
};

Eye leftEye, rightEye;
unsigned long nextBlinkTime = 0;
unsigned long nextLookTime = 0;
unsigned long nextMoodChangeTime = 0;
bool isBlinking = false;
float blinkProgress = 0.0f;
bool blinkClosing = true;

int currentSecretAnim = 0;
unsigned long secretAnimEndTime = 0;

bool autoMoodEnabled = true;
bool autoScreenEnabled = false;
int autoScreenIntervalSec = 10;
unsigned long lastAutoScreenTime = 0;

int aiArtCounter = 0;
String lastAiArtPrompt = "рыбка в аквариуме";
int builtinArtIndex = 0;

String tzString = "YEKT-5";
String cityName = "Магнитогорск";
String wifiSsid = "";
String wifiPass = "";
float cityLat = 53.4071f;
float cityLon = 58.9791f;
String cachedCoordsCity = "";
int affectionLevel = 50;
String aiApiKey = "";
int aiProvider = 0;

Preferences prefs;

void loadPreferences() {
  prefs.begin("kotbaton", true);
  currentPersonality     = prefs.getInt("pers", 0);
  currentSubMood         = prefs.getInt("submood", 0);
  currentThemeIndex      = prefs.getInt("theme", 0);
  eyeThemeAuto           = prefs.getBool("themeAuto", true);
  soundMuted             = prefs.getBool("muted", false);
  autoMoodEnabled        = prefs.getBool("autoMood", true);
  autoScreenEnabled      = prefs.getBool("autoScr", false);
  autoScreenIntervalSec  = prefs.getInt("scrInt", 10);
  aiArtCounter           = prefs.getInt("artCnt", 0);
  builtinArtIndex        = prefs.getInt("artIdx", 0);

  wifiSsid               = prefs.getString("wifi_ssid", "");
  wifiPass               = prefs.getString("wifi_pass", "");
  cityName               = prefs.getString("city", "Магнитогорск");
  tzString               = prefs.getString("tz", "YEKT-5");
  cityLat                = prefs.getFloat("lat", 53.4071f);
  cityLon                = prefs.getFloat("lon", 58.9791f);
  cachedCoordsCity       = prefs.getString("latCity", "Магнитогорск");
  affectionLevel         = prefs.getInt("affection", 50);
  aiProvider             = prefs.getInt("ai_prov", 0);
  aiApiKey               = prefs.getString(("key_" + String(aiProvider)).c_str(), prefs.getString("ai_key", ""));
  prefs.end();

  if (currentPersonality < 0 || currentPersonality > 6) currentPersonality = 0;
  if (currentSubMood < 0 || currentSubMood > 9) currentSubMood = 0;
  if (currentThemeIndex < 0 || currentThemeIndex > 8) currentThemeIndex = 0;
  if (autoScreenIntervalSec < 5) autoScreenIntervalSec = 10;
}

void savePreferences() {
  prefs.begin("kotbaton", false);
  prefs.putInt("pers", currentPersonality);
  prefs.putInt("submood", currentSubMood);
  prefs.putInt("theme", currentThemeIndex);
  prefs.putBool("themeAuto", eyeThemeAuto);
  prefs.putBool("muted", soundMuted);
  prefs.putBool("autoMood", autoMoodEnabled);
  prefs.putBool("autoScr", autoScreenEnabled);
  prefs.putInt("scrInt", autoScreenIntervalSec);
  prefs.putInt("artCnt", aiArtCounter);
  prefs.putInt("artIdx", builtinArtIndex);
  prefs.end();
}
bool highBrightness = true;

void setScreenBrightness(bool isHigh) {
  highBrightness = isHigh;
  ledcWrite(2, highBrightness ? 255 : 28);
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 6 ИЗ 24: КРУПНЫЕ ГЛАЗА И АНИМАЦИЯ (0..16)
// =========================================================================
void drawHeartShape(int cx, int cy, int r, uint16_t col) {

  display.fillCircle(cx - r / 2, cy - r / 4, r / 2, col);
  display.fillCircle(cx + r / 2, cy - r / 4, r / 2, col);
  display.fillTriangle(cx - r, cy - r / 8, cx + r, cy - r / 8, cx, cy + r, col);
}

void drawStarShape(int cx, int cy, int r, uint16_t col) {
  for (int i = 0; i < 5; i++) {
    float a1 = i * 1.2566f - 1.5708f;
    float a2 = a1 + 0.6283f;
    float a3 = a1 + 1.2566f;
    int x1 = cx + cos(a1) * r, y1 = cy + sin(a1) * r;
    int x2 = cx + cos(a2) * (r * 0.42f), y2 = cy + sin(a2) * (r * 0.42f);
    int x3 = cx + cos(a3) * r, y3 = cy + sin(a3) * r;
    display.fillTriangle(cx, cy, x1, y1, x2, y2, col);
    display.fillTriangle(cx, cy, x2, y2, x3, y3, col);
  }
}

void drawCatMuzzle(int cx, int cy, uint16_t col, bool whiskers = true) {
  display.fillTriangle(cx - 9, cy - 3, cx + 9, cy - 3, cx, cy + 5, C_PINK);
  display.drawFastVLine(cx, cy + 5, 6, col);
  display.drawCircle(cx - 9, cy + 12, 9, col);
  display.drawCircle(cx + 9, cy + 12, 9, col);
  display.fillRect(cx - 20, cy + 2, 40, 11, C_BG);
  if (whiskers) {
    int wWave = (int)(sin(millis() / 380.0f) * 2.0f);
    display.drawLine(32, cy - 2, 4, cy - 9 + wWave, col);
    display.drawLine(32, cy + 6, 4, cy + 10 - wWave, col);
    display.drawLine(208, cy - 2, 236, cy - 9 + wWave, col);
    display.drawLine(208, cy + 6, 236, cy + 10 - wWave, col);
  }
}

void drawEyelashes(int cx, int cy, int rx, int ry, bool isLeft, uint16_t col) {
  int dir = isLeft ? -1 : 1;
  for (int k = 0; k < 3; k++) {
    int bx = cx + dir * (rx - 4 - k * 10);
    int by = cy - ry + 6 + k * 2;
    display.drawLine(bx, by, bx + dir * 14, by - 14, col);
    display.drawLine(bx + 1, by, bx + dir * 15, by - 14, col);
  }
}

bool drawSpecialEyesPairPart1(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

  // ================= 0: КОТ-БАТОН (0..4) =================
  if (shape == EYE_CAT_NORMAL) {
    display.fillRoundRect(lx - 42, ly - 56, 84, 102, 34, col);
    display.fillRoundRect(rx - 42, ry - 56, 84, 102, 34, col);
    display.fillRoundRect(lx - 13 + px, ly - 40 + py, 26, 76, 13, C_BG);
    display.fillRoundRect(rx - 13 + px, ry - 40 + py, 26, 76, 13, C_BG);
    display.fillCircle(lx - 16 + px, ly - 22 + py, 9, C_WHITE);
    display.fillCircle(rx - 16 + px, ry - 22 + py, 9, C_WHITE);
    drawCatMuzzle(120, 186, col, true);
    return true;
  }
  if (shape == EYE_CAT_PURR) {
    int bounce = (int)(sin(t / 220.0f) * 3.0f);
    for (int i = -4; i <= 4; i++) {
      display.drawCircle(lx, ly + 14 + i + bounce, 44, col);
      display.drawCircle(rx, ry + 14 + i + bounce, 44, col);
    }
    display.fillRect(0, ly + 16 + bounce, 240, 70, C_BG);
    drawCatMuzzle(120, 178 + bounce, col, true);
    return true;
  }
  if (shape == EYE_CAT_BLINK_WINK) {
    display.fillRoundRect(lx - 42, ly - 52, 84, 96, 34, col);
    display.fillCircle(lx + px, ly + py, 24, C_BG);
    display.fillCircle(lx - 11 + px, ly - 13 + py, 9, C_WHITE);
    int wOff = (int)(sin(t / 280.0f) * 2.0f);
    display.fillTriangle(rx - 42, ry - 24 + wOff, rx + 38, ry, rx - 42, ry + 24 - wOff, col);
    display.fillTriangle(rx - 42, ry - 12 + wOff, rx + 18, ry, rx - 42, ry + 12 - wOff, C_BG);
    drawCatMuzzle(120, 186, col, true);
    return true;
  }
  if (shape == EYE_CAT_BIG_PUPIL) {
    int pulse = (int)(sin(t / 300.0f) * 3.0f);
    display.fillCircle(lx, ly - 8, 48, col);
    display.fillCircle(rx, ry - 8, 48, col);
    display.fillCircle(lx + px, ly - 8 + py, 32 + pulse, C_BG);
    display.fillCircle(rx + px, ry - 8 + py, 32 + pulse, C_BG);
    display.fillCircle(lx - 14 + px, ly - 20 + py, 11, C_WHITE);
    display.fillCircle(rx - 14 + px, ry - 20 + py, 11, C_WHITE);
    display.fillCircle(lx + 12 + px, ly + 8 + py, 6, C_WHITE);
    display.fillCircle(rx + 12 + px, ry + 8 + py, 6, C_WHITE);
    drawCatMuzzle(120, 190, col, false);
    return true;
  }
  if (shape == EYE_CAT_HAPPY_ARC) {
    int bounce = (int)(sin(t / 200.0f) * 3.0f);
    for (int tLine = -5; tLine <= 5; tLine++) {
      display.drawLine(lx - 42, ly + 14 + tLine + bounce, lx, ly - 30 + tLine + bounce, col);
      display.drawLine(lx, ly - 30 + tLine + bounce, lx + 42, ly + 14 + tLine + bounce, col);
      display.drawLine(rx - 42, ry + 14 + tLine + bounce, rx, ry - 30 + tLine + bounce, col);
      display.drawLine(rx, ry - 30 + tLine + bounce, rx + 42, ry + 14 + tLine + bounce, col);
    }
    drawCatMuzzle(120, 178 + bounce, col, true);
    return true;
  }
  // ================= 0: КОТ-БАТОН (5..9) =================
  if (shape == EYE_CAT_SIDE_GLANCE) {
    int shift = (int)(sin(t / 650.0f) * 16.0f);
    display.fillRoundRect(lx - 42, ly - 40, 84, 78, 28, col);
    display.fillRoundRect(rx - 42, ry - 40, 84, 78, 28, col);
    display.fillRect(lx - 45, ly - 44, 90, 22, C_BG);
    display.fillRect(rx - 45, ry - 44, 90, 22, C_BG);
    display.fillCircle(lx + shift, ly + 4, 18, C_BG);
    display.fillCircle(rx + shift, ry + 4, 18, C_BG);
    display.fillCircle(lx - 6 + shift, ly - 3, 6, C_WHITE);
    display.fillCircle(rx - 6 + shift, ry - 3, 6, C_WHITE);
    drawCatMuzzle(120, 186, col, true);
    return true;
  }
  if (shape == EYE_CAT_HEART_EYES) {
    int hr = 40 + (int)(sin(t / 220.0f) * 5.0f);
    drawHeartShape(lx, ly - 10, hr, C_PINK);
    drawHeartShape(rx, ry - 10, hr, C_PINK);
    display.fillCircle(lx - 13, ly - 20, 7, C_WHITE);
    display.fillCircle(rx - 13, ry - 20, 7, C_WHITE);
    drawCatMuzzle(120, 188, col, false);
    return true;
  }
  if (shape == EYE_CAT_SLEEPY_LID) {
    display.fillRoundRect(lx - 42, ly - 42, 84, 82, 30, col);
    display.fillRoundRect(rx - 42, ry - 42, 84, 82, 30, col);
    display.fillRect(lx - 45, ly - 46, 90, 44, C_BG);
    display.fillRect(rx - 45, ry - 46, 90, 44, C_BG);
    display.fillRoundRect(lx - 43, ly - 4, 86, 8, 4, col);
    display.fillRoundRect(rx - 43, ry - 4, 86, 8, 4, col);
    drawCatMuzzle(120, 184, col, true);
    return true;
  }
  if (shape == EYE_CAT_UWU) {
    for (int tLine = -4; tLine <= 4; tLine++) {
      display.drawCircle(lx, ly - 14 + tLine, 34, col);
      display.drawCircle(rx, ry - 14 + tLine, 34, col);
    }
    display.fillRect(0, ly - 54, 240, 44, C_BG);
    display.fillEllipse(lx - 20, ly + 26, 17, 8, C_PINK);
    display.fillEllipse(rx + 20, ry + 26, 17, 8, C_PINK);
    drawCatMuzzle(120, 174, col, false);
    return true;
  }
  if (shape == EYE_CAT_PLAYFUL) {
    int sr = 11 + (int)(sin(t / 180.0f) * 3.0f);
    display.fillRoundRect(lx - 42, ly - 52, 84, 96, 34, col);
    display.fillRoundRect(rx - 42, ry - 52, 84, 96, 34, col);
    display.fillCircle(lx + px, ly + py, 26, C_BG);
    display.fillCircle(rx + px, ry + py, 26, C_BG);
    drawStarShape(lx - 8 + px, ly - 8 + py, sr, C_WHITE);
    drawStarShape(rx - 8 + px, ry - 8 + py, sr, C_WHITE);
    drawCatMuzzle(120, 188, col, true);
    return true;
  }

  // ================= 1: УЧЁНЫЙ (10..16) =================
  if (shape == EYE_SCI_GLASSES) {
    for (int r = 46; r <= 49; r++) {
      display.drawCircle(lx, ly, r, col);
      display.drawCircle(rx, ry, r, col);
    }
    display.fillRect(98, ly - 4, 44, 8, col);
    display.fillCircle(lx + px, ly + py, 20, col);
    display.fillCircle(rx + px, ry + py, 20, col);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 6, C_WHITE);
    display.fillCircle(rx - 6 + px, ry - 6 + py, 6, C_WHITE);
    return true;
  }
  if (shape == EYE_SCI_MONOCLE) {
    display.fillRoundRect(lx - 38, ly - 46, 76, 92, 28, col);
    display.fillCircle(lx + px, ly + py, 19, C_BG);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 6, C_WHITE);
    for (int r = 47; r <= 50; r++) display.drawCircle(rx, ry, r, C_YELLOW);
    display.fillCircle(rx + px, ry + py, 26, col);
    display.fillCircle(rx - 7 + px, ry - 7 + py, 8, C_WHITE);
    int swing = (int)(sin(t / 350.0f) * 3.0f);
    for (int k = 0; k < 6; k++) display.fillCircle(rx + 42 + k + swing, ry + 32 + k * 14, 3, C_YELLOW);
    return true;
  }
  if (shape == EYE_SCI_SCANNER) {
    display.drawRoundRect(lx - 44, ly - 42, 88, 84, 14, col);
    display.drawRoundRect(rx - 44, ry - 42, 88, 84, 14, col);
    int scanY = ly - 32 + ((t / 20) % 64);
    display.drawFastHLine(lx - 40, scanY, 80, C_GREEN);
    display.drawFastHLine(rx - 40, scanY, 80, C_GREEN);
    display.drawFastVLine(lx + px, ly - 34, 68, col);
    display.drawFastVLine(rx + px, ry - 34, 68, col);
    display.fillCircle(lx + px, ly + py, 12, C_GREEN);
    display.fillCircle(rx + px, ry + py, 12, C_GREEN);
    return true;
  }
  if (shape == EYE_SCI_SQUINT_THINK) {
    display.fillRoundRect(lx - 42, ly - 18, 84, 36, 14, col);
    display.fillRoundRect(rx - 42, ry - 26, 84, 52, 16, col);
    display.fillCircle(lx + px, ly + py, 13, C_BG);
    display.fillCircle(rx + px, ry + py, 17, C_BG);
    display.fillRect(lx - 42, ly - 38, 84, 8, col);
    for (int b = 0; b < 4; b++) display.drawLine(rx - 40, ry - 40 + b, rx + 40, ry - 54 + b, col);
    display.setTextSize(1);
    return true;
  }
  if (shape == EYE_SCI_BINARY) {
    display.drawRoundRect(lx - 42, ly - 46, 84, 92, 16, col);
    display.drawRoundRect(rx - 42, ry - 46, 84, 92, 16, col);
    bool flip = ((t / 450) % 2 == 0);
    display.setTextSize(2); display.setTextColor(C_GREEN);
    display.setCursor(lx - 24, ly - 28); display.print(flip ? "1 0" : "0 1");
    display.setCursor(lx - 24, ly + 10); display.print(flip ? "0 1" : "1 0");
    display.setCursor(rx - 24, ry - 28); display.print(flip ? "0 1" : "1 0");
    display.setCursor(rx - 24, ry + 10); display.print(flip ? "1 0" : "0 1");
    return true;
  }
  if (shape == EYE_SCI_EUREKA) {
    int pulse = (int)(sin(t / 240.0f) * 3.0f);
    display.fillCircle(lx, ly, 48, col);
    display.fillCircle(rx, ry, 48, col);
    display.fillCircle(lx + px, ly + py, 16, C_BG);
    display.fillCircle(rx + px, ry + py, 16, C_BG);
    display.drawCircle(lx + px, ly + py, 28 + pulse, C_BG);
    display.drawCircle(rx + px, ry + py, 28 + pulse, C_BG);
    return true;
  }
  if (shape == EYE_SCI_CALCULATE) {
    int pulse = (int)(sin(t / 260.0f) * 4.0f);
    display.fillCircle(lx, ly, 48 + pulse, col);
    display.fillCircle(rx, ry, 30 - pulse, col);
    display.fillCircle(lx + px, ly + py, 18, C_BG);
    display.fillCircle(rx + px, ry + py, 12, C_BG);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 6, C_WHITE);
    return true;
  }
  return false;
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 7 ИЗ 24: КРУПНЫЕ ГЛАЗА И АНИМАЦИЯ (17..29)
// =========================================================================
bool drawSpecialEyesPairPart2(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

  // ================= 1: УЧЁНЫЙ (17..19) =================
  if (shape == EYE_SCI_RETICLE) {
    int pulse = (int)(sin(t / 240.0f) * 3.0f);
    display.drawCircle(lx, ly, 46, col); display.drawCircle(lx, ly, 26 + pulse, col);
    display.drawCircle(rx, ry, 46, col); display.drawCircle(rx, ry, 26 + pulse, col);
    display.drawFastHLine(lx - 52, ly, 104, col); display.drawFastVLine(lx, ly - 52, 104, col);
    display.drawFastHLine(rx - 52, ry, 104, col); display.drawFastVLine(rx, ry - 52, 104, col);
    display.fillCircle(lx + px, ly + py, 10, C_RED);
    display.fillCircle(rx + px, ry + py, 10, C_RED);
    return true;
  }
  if (shape == EYE_SCI_WISE_BROW) {
    display.fillRoundRect(lx - 42, ly - 38, 84, 82, 28, col);
    display.fillRoundRect(rx - 42, ry - 38, 84, 82, 28, col);
    display.fillCircle(lx + px, ly + py, 21, C_BG);
    display.fillCircle(rx + px, ry + py, 21, C_BG);
    display.fillCircle(lx - 7 + px, ly - 7 + py, 7, C_WHITE);
    display.fillCircle(rx - 7 + px, ry - 7 + py, 7, C_WHITE);
    int browWave = (int)(sin(t / 420.0f) * 2.0f);
    for (int b = 0; b < 7; b++) {
      display.drawLine(lx - 44, ly - 52 + b + browWave, lx + 44, ly - 62 + b, C_WHITE);
      display.drawLine(rx - 44, ry - 62 + b, rx + 44, ry - 52 + b + browWave, C_WHITE);
    }
    return true;
  }
  if (shape == EYE_SCI_NERD_SQUARE) {
    display.drawRect(lx - 44, ly - 40, 88, 80, col);
    display.drawRect(lx - 41, ly - 37, 82, 74, col);
    display.drawRect(rx - 44, ry - 40, 88, 80, col);
    display.drawRect(rx - 41, ry - 37, 82, 74, col);
    display.fillRect(100, ly - 6, 40, 12, col);
    display.fillCircle(lx + px, ly + py, 18, col);
    display.fillCircle(rx + px, ry + py, 18, col);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 6, C_WHITE);
    display.fillCircle(rx - 6 + px, ry - 6 + py, 6, C_WHITE);
    return true;
  }

  // ================= 2: ХУЛИГАН (20..29) =================
  if (shape == EYE_HUL_SMIRK) {
    display.fillRoundRect(lx - 44, ly - 44, 88, 88, 24, col);
    display.fillRoundRect(rx - 44, ry - 44, 88, 88, 24, col);
    display.fillTriangle(lx - 48, ly - 48, lx + 48, ly - 48, lx + 48, ly - 8, C_BG);
    display.fillTriangle(rx - 48, ry - 48, rx + 48, ry - 48, rx - 48, ry - 22, C_BG);
    display.fillCircle(lx + px, ly + 10 + py, 17, C_BG);
    display.fillCircle(rx + px, ry + 10 + py, 17, C_BG);
    return true;
  }
  if (shape == EYE_HUL_ANGRY_V) {
    int shake = (int)(sin(t / 90.0f) * 2.0f);
    display.fillRoundRect(lx - 44 + shake, ly - 44, 88, 88, 22, col);
    display.fillRoundRect(rx - 44 + shake, ry - 44, 88, 88, 22, col);
    display.fillTriangle(lx - 50, ly - 50, lx + 50, ly - 50, lx + 50, ly + 10, C_BG);
    display.fillTriangle(rx - 50, ry - 50, rx + 50, ry - 50, rx - 50, ry + 10, C_BG);
    display.fillCircle(lx + px + shake, ly + 12 + py, 16, C_BG);
    display.fillCircle(rx + px + shake, ry + 12 + py, 16, C_BG);
    return true;
  }
  if (shape == EYE_HUL_WINK_GRIN) {
    display.fillRoundRect(lx - 44, ly - 46, 88, 92, 26, col);
    display.fillTriangle(lx - 48, ly - 50, lx + 48, ly - 50, lx + 48, ly - 12, C_BG);
    display.fillCircle(lx + px, ly + 8 + py, 19, C_BG);
    display.fillTriangle(rx - 44, ry - 24, rx + 42, ry, rx - 44, ry + 24, col);
    display.fillTriangle(rx - 44, ry - 12, rx + 20, ry, rx - 44, ry + 12, C_BG);
    return true;
  }
  if (shape == EYE_HUL_SUNGLASSES) {
    display.fillRoundRect(10, ly - 42, 102, 74, 12, col);
    display.fillRoundRect(128, ry - 42, 102, 74, 12, col);
    display.fillRect(108, ly - 30, 24, 16, col);
    int glint = (int)((t / 25) % 60);
    display.fillRect(22 + glint / 2, ly - 30, 14, 50, C_WHITE);
    display.fillRect(140 + glint / 2, ry - 30, 14, 50, C_WHITE);
    return true;
  }
  if (shape == EYE_HUL_DEVIL) {
    int hPulse = (int)(sin(t / 260.0f) * 3.0f);
    display.fillTriangle(lx - 32, ly - 40, lx - 12, ly - 88 - hPulse, lx + 8, ly - 40, C_RED);
    display.fillTriangle(rx - 8, ry - 40, rx + 12, ry - 88 - hPulse, rx + 32, ry - 40, C_RED);
    display.fillRoundRect(lx - 42, ly - 38, 84, 80, 24, col);
    display.fillRoundRect(rx - 42, ry - 38, 84, 80, 24, col);
    display.fillTriangle(lx - 46, ly - 42, lx + 46, ly - 42, lx + 46, ly - 2, C_BG);
    display.fillTriangle(rx - 46, ry - 42, rx + 46, ry - 42, rx - 46, ry - 2, C_BG);
    display.fillCircle(lx + px, ly + 10 + py, 16, C_BG);
    display.fillCircle(rx + px, ry + 10 + py, 16, C_BG);
    return true;
  }
  if (shape == EYE_HUL_SUSPICIOUS) {
    int scan = (int)(sin(t / 500.0f) * 18.0f);
    display.fillRoundRect(lx - 44, ly - 15, 88, 30, 10, col);
    display.fillRoundRect(rx - 44, ry - 15, 88, 30, 10, col);
    display.fillCircle(lx + scan, ly, 11, C_BG);
    display.fillCircle(rx + scan, ry, 11, C_BG);
    return true;
  }
  if (shape == EYE_HUL_CRAZY) {
    int p1 = (int)(sin(t / 180.0f) * 5.0f);
    display.fillCircle(lx, ly - 8, 48 + p1, col);
    display.fillCircle(rx, ry + 10, 32 - p1, col);
    display.fillCircle(lx - 10, ly - 12, 14, C_BG);
    display.fillCircle(rx + 10, ry + 8, 11, C_BG);
    return true;
  }
  if (shape == EYE_HUL_CROSS_EYE) {
    int wobble = (int)(sin(t / 280.0f) * 3.0f);
    display.fillCircle(lx, ly, 46, col);
    display.fillCircle(rx, ry, 46, col);
    display.fillCircle(lx + 21, ly + 4 + wobble, 19, C_BG);
    display.fillCircle(rx - 21, ry + 4 - wobble, 19, C_BG);
    display.fillCircle(lx + 16, ly - 3 + wobble, 6, C_WHITE);
    display.fillCircle(rx - 26, ry - 3 - wobble, 6, C_WHITE);
    return true;
  }
  if (shape == EYE_HUL_LASER) {
    int beamW = (int)(sin(t / 80.0f) * 6.0f);
    display.fillRoundRect(lx - 42, ly - 28, 84, 56, 16, C_RED);
    display.fillRoundRect(rx - 42, ry - 28, 84, 56, 16, C_RED);
    display.fillCircle(lx, ly, 19, C_YELLOW);
    display.fillCircle(rx, ry, 19, C_YELLOW);
    display.fillTriangle(lx - 12, ly, lx + 12, ly, lx - 42 - beamW, 239, C_RED);
    display.fillTriangle(rx - 12, ry, rx + 12, ry, rx + 42 + beamW, 239, C_RED);
    return true;
  }
  if (shape == EYE_HUL_PIRATE) {
    display.fillRoundRect(lx - 42, ly - 46, 84, 92, 26, col);
    display.fillCircle(lx + px, ly + py, 21, C_BG);
    display.fillCircle(lx - 7 + px, ly - 7 + py, 7, C_WHITE);
    display.fillRoundRect(rx - 42, ry - 38, 84, 76, 28, C_GRAY);
    for (int d = -1; d <= 1; d++) display.drawLine(0, 42 + d, 240, 148 + d, C_LIGHT);
    return true;
  }
  return false;
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 8 ИЗ 24: КРУПНЫЕ ГЛАЗА И АНИМАЦИЯ (30..49)
// =========================================================================
bool drawSpecialEyesPairPart3(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

  // ================= 3: МЕЧТАТЕЛЬ (30..39) =================
  if (shape == EYE_DRM_STARRY) {
    int pulse = (int)(sin(t / 220.0f) * 4.0f);
    drawStarShape(lx, ly, 48 + pulse, col);
    drawStarShape(rx, ry, 48 + pulse, col);
    drawStarShape(lx, ly, 19, C_WHITE);
    drawStarShape(rx, ry, 19, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_SPARKLE) {
    int glint = (int)(sin(t / 240.0f) * 2.0f);
    display.fillCircle(lx, ly, 48, col);
    display.fillCircle(rx, ry, 48, col);
    display.fillCircle(lx + px, ly + py, 28, C_BG);
    display.fillCircle(rx + px, ry + py, 28, C_BG);
    display.fillCircle(lx - 13 + px, ly - 15 + py, 13 + glint, C_WHITE);
    display.fillCircle(rx - 13 + px, ry - 15 + py, 13 + glint, C_WHITE);
    display.fillCircle(lx + 13 + px, ly + 13 + py, 7, C_WHITE);
    display.fillCircle(rx + 13 + px, ry + 13 + py, 7, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_MOON_LIDS) {
    int starPulse = (int)(sin(t / 280.0f) * 3.0f);
    display.fillCircle(lx, ly, 45, col);
    display.fillCircle(rx, ry, 45, col);
    display.fillCircle(lx, ly + 17, 40, C_BG);
    display.fillCircle(rx, ry + 17, 40, C_BG);
    drawStarShape(120, ly - 38, 14 + starPulse, C_YELLOW);
    return true;
  }
  if (shape == EYE_DRM_LOOK_UP) {
    int floatY = (int)(sin(t / 400.0f) * 3.0f);
    display.fillRoundRect(lx - 42, ly - 50, 84, 98, 36, col);
    display.fillRoundRect(rx - 42, ry - 50, 84, 98, 36, col);
    display.fillCircle(lx + 4, ly - 22 + floatY, 24, C_BG);
    display.fillCircle(rx + 4, ry - 22 + floatY, 24, C_BG);
    display.fillCircle(lx - 4, ly - 30 + floatY, 9, C_WHITE);
    display.fillCircle(rx - 4, ry - 30 + floatY, 9, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_SOFT_OVAL) {
    display.fillRoundRect(lx - 40, ly - 46, 80, 90, 38, col);
    display.fillRoundRect(rx - 40, ry - 46, 80, 90, 38, col);
    display.fillCircle(lx + px, ly + py, 21, C_BG);
    display.fillCircle(rx + px, ry + py, 21, C_BG);
    display.fillCircle(lx - 8 + px, ly - 9 + py, 8, C_WHITE);
    display.fillCircle(rx - 8 + px, ry - 9 + py, 8, C_WHITE);
    display.fillEllipse(lx - 14, ly + 60, 21, 9, C_PINK);
    display.fillEllipse(rx + 14, ry + 60, 21, 9, C_PINK);
    return true;
  }
  if (shape == EYE_DRM_CLOUD_BROW) {
    int drift = (int)(sin(t / 450.0f) * 3.0f);
    display.fillRoundRect(lx - 40, ly - 36, 80, 80, 32, col);
    display.fillRoundRect(rx - 40, ry - 36, 80, 80, 32, col);
    display.fillCircle(lx + px, ly + py, 21, C_BG);
    display.fillCircle(rx + px, ry + py, 21, C_BG);
    display.drawCircle(lx, ly - 28 + drift, 44, col);
    display.drawCircle(rx, ry - 28 + drift, 44, col);
    display.fillRect(0, ly - 82, 240, 26, C_BG);
    return true;
  }
  if (shape == EYE_DRM_DIZZY_SWIRL) {
    int phase = (t / 120) % 10;
    for (int r = 44 - phase; r >= 8; r -= 10) {
      display.drawCircle(lx, ly, r, col);
      display.drawCircle(lx + 1, ly, r, col);
      display.drawCircle(rx, ry, r, col);
      display.drawCircle(rx - 1, ry, r, col);
    }
    return true;
  }
  if (shape == EYE_DRM_GENTLE_WINK) {
    int starPulse = (int)(sin(t / 240.0f) * 3.0f);
    display.fillCircle(lx, ly, 46, col);
    display.fillCircle(lx + px, ly + py, 24, C_BG);
    display.fillCircle(lx - 9 + px, ly - 11 + py, 9, C_WHITE);
    for (int tLine = -4; tLine <= 4; tLine++) {
      display.drawCircle(rx, ry + 14 + tLine, 38, col);
    }
    display.fillRect(rx - 46, ry + 16, 92, 46, C_BG);
    drawStarShape(rx + 30, ry - 32, 14 + starPulse, C_YELLOW);
    return true;
  }
  if (shape == EYE_DRM_DAZZLE) {
    int pulse = (int)(sin(t / 200.0f) * 4.0f);
    display.fillTriangle(lx, ly - 50 - pulse, lx + 42 + pulse, ly, lx, ly + 50 + pulse, col);
    display.fillTriangle(lx, ly - 50 - pulse, lx - 42 - pulse, ly, lx, ly + 50 + pulse, col);
    display.fillTriangle(rx, ry - 50 - pulse, rx + 42 + pulse, ry, rx, ry + 50 + pulse, col);
    display.fillTriangle(rx, ry - 50 - pulse, rx - 42 - pulse, ry, rx, ry + 50 + pulse, col);
    display.fillCircle(lx, ly, 14, C_WHITE);
    display.fillCircle(rx, ry, 14, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_DAYDREAM) {
    display.fillCircle(lx, ly, 45, col);
    display.fillCircle(rx, ry, 45, col);
    display.fillRect(lx - 48, ly - 48, 96, 40, C_BG);
    display.fillRect(rx - 48, ry - 48, 96, 40, C_BG);
    display.fillCircle(lx + px, ly + 12 + py, 18, C_BG);
    display.fillCircle(rx + px, ry + 12 + py, 18, C_BG);
    return true;
  }
  // ================= 4: РОБОТ-АССИСТЕНТ (40..49) =================
  if (shape == EYE_BOT_LED_ROUND) {
    for (int r = 46; r <= 49; r++) {
      display.drawCircle(lx, ly, r, col);
      display.drawCircle(rx, ry, r, col);
    }
    display.fillCircle(lx + px, ly + py, 26, col);
    display.fillCircle(rx + px, ry + py, 26, col);
    display.fillCircle(lx + px, ly + py, 10, C_BG);
    display.fillCircle(rx + px, ry + py, 10, C_BG);
    return true;
  }
  if (shape == EYE_BOT_VISOR_BAR) {
    display.drawRoundRect(10, ly - 38, 220, 76, 20, col);
    display.drawRoundRect(13, ly - 35, 214, 70, 18, col);
    int beamX = 120 + (int)(sin(t / 220.0f) * 80);
    display.fillRoundRect(beamX - 28, ly - 26, 56, 52, 12, col);
    display.fillRect(beamX - 7, ly - 18, 14, 36, C_WHITE);
    return true;
  }
  if (shape == EYE_BOT_PIXEL_GRID) {
    for (int gx = -2; gx <= 2; gx++) {
      for (int gy = -2; gy <= 2; gy++) {
        if (abs(gx) == 2 && abs(gy) == 2) continue;
        uint16_t c = (abs(gx + px / 8) <= 0 && abs(gy + py / 8) <= 0) ? C_WHITE : col;
        display.fillRect(lx + gx * 16 - 6, ly + gy * 16 - 6, 13, 13, c);
        display.fillRect(rx + gx * 16 - 6, ry + gy * 16 - 6, 13, 13, c);
      }
    }
    return true;
  }
  if (shape == EYE_BOT_TARGET) {
    int pulse = (int)(sin(t / 220.0f) * 3.0f);
    display.drawCircle(lx, ly, 46, col);
    display.drawCircle(lx, ly, 30 + pulse, col);
    display.fillCircle(lx + px, ly + py, 14, col);
    display.drawCircle(rx, ry, 46, col);
    display.drawCircle(rx, ry, 30 + pulse, col);
    display.fillCircle(rx + px, ry + py, 14, col);
    return true;
  }
  if (shape == EYE_BOT_HAPPY_CARET) {
    int bounce = (int)(sin(t / 210.0f) * 3.0f);
    for (int tLine = -6; tLine <= 6; tLine++) {
      display.drawLine(lx - 40, ly + 22 + tLine + bounce, lx, ly - 26 + tLine + bounce, col);
      display.drawLine(lx, ly - 26 + tLine + bounce, lx + 40, ly + 22 + tLine + bounce, col);
      display.drawLine(rx - 40, ry + 22 + tLine + bounce, rx, ry - 26 + tLine + bounce, col);
      display.drawLine(rx, ry - 26 + tLine + bounce, rx + 40, ry + 22 + tLine + bounce, col);
    }
    return true;
  }
  if (shape == EYE_BOT_LOADING) {
    display.drawCircle(lx, ly, 45, col);
    display.drawCircle(rx, ry, 45, col);
    float ang = (t / 150.0f);
    for (int k = 0; k < 8; k++) {
      float a = ang + k * 0.7854f;
      int r = (k == 0) ? 9 : 6;
      uint16_t c = (k < 3) ? C_WHITE : col;
      display.fillCircle(lx + cos(a) * 29, ly + sin(a) * 29, r, c);
      display.fillCircle(rx + cos(a) * 29, ry + sin(a) * 29, r, c);
    }
    return true;
  }
  if (shape == EYE_BOT_CYBORG) {
    display.fillCircle(lx, ly, 45, col);
    display.fillCircle(lx + px, ly + py, 19, C_BG);
    display.drawRoundRect(rx - 44, ry - 32, 88, 64, 12, C_RED);
    display.fillRoundRect(rx - 35, ry - 10, 70, 20, 8, C_RED);
    display.fillCircle(rx + px, ry, 7, C_WHITE);
    return true;
  }
  if (shape == EYE_BOT_SHIELD) {
    display.fillRoundRect(lx - 42, ly - 38, 84, 76, 10, col);
    display.fillRoundRect(rx - 42, ry - 38, 84, 76, 10, col);
    display.fillRoundRect(lx - 30, ly - 26, 60, 52, 5, C_BG);
    display.fillRoundRect(rx - 30, ry - 26, 60, 52, 5, C_BG);
    display.fillRect(lx - 16 + px, ly - 16 + py, 32, 32, col);
    display.fillRect(rx - 16 + px, ry - 16 + py, 32, 32, col);
    return true;
  }
  if (shape == EYE_BOT_EQUALIZER) {
    for (int b = -2; b <= 2; b++) {
      int h1 = 18 + ((int)(abs(sin(t / 150.0f + b)) * 58));
      int h2 = 18 + ((int)(abs(cos(t / 150.0f + b)) * 58));
      display.fillRect(lx + b * 16 - 6, ly + 38 - h1, 12, h1, col);
      display.fillRect(rx + b * 16 - 6, ry + 38 - h2, 12, h2, col);
    }
    return true;
  }
  if (shape == EYE_BOT_STANDBY) {
    int breathe = (int)(sin(t / 400.0f) * 3.0f);
    display.fillRoundRect(lx - 44, ly - 11 - breathe / 2, 88, 22 + breathe, 10, col);
    display.fillRoundRect(rx - 44, ry - 11 - breathe / 2, 88, 22 + breathe, 10, col);
    display.fillRoundRect(lx - 24, ly - 4, 48, 8, 4, C_WHITE);
    display.fillRoundRect(rx - 24, ry - 4, 48, 8, 4, C_WHITE);
    return true;
  }

  return false;
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 9 ИЗ 24: КРУПНЫЕ ГЛАЗА ПРИНЦЕССЫ (50..59)
// =========================================================================
bool drawSpecialEyesPairPart4(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

  // ================= 5: ПРИНЦЕССА (50..59) =================
  if (shape == EYE_PRN_LASHES) {
    display.fillCircle(lx, ly, 46, col);
    display.fillCircle(rx, ry, 46, col);
    display.fillCircle(lx + px, ly + py, 25, C_BG);
    display.fillCircle(rx + px, ry + py, 25, C_BG);
    display.fillCircle(lx - 10 + px, ly - 11 + py, 10, C_WHITE);
    display.fillCircle(rx - 10 + px, ry - 11 + py, 10, C_WHITE);
    drawEyelashes(lx, ly, 44, 44, true, col);
    drawEyelashes(rx, ry, 44, 44, false, col);
    return true;
  }
  if (shape == EYE_PRN_CROWN) {
    int cBob = (int)(sin(t / 320.0f) * 2.0f);
    display.fillTriangle(82, 46 + cBob, 94, 18 + cBob, 108, 46 + cBob, C_YELLOW);
    display.fillTriangle(104, 46 + cBob, 120, 10 + cBob, 136, 46 + cBob, C_YELLOW);
    display.fillTriangle(132, 46 + cBob, 146, 18 + cBob, 158, 46 + cBob, C_YELLOW);
    display.fillRoundRect(82, 42 + cBob, 76, 11, 4, C_YELLOW);
    display.fillCircle(lx, ly + 10, 44, col);
    display.fillCircle(rx, ry + 10, 44, col);
    display.fillCircle(lx + px, ly + 10 + py, 23, C_BG);
    display.fillCircle(rx + px, ry + 10 + py, 23, C_BG);
    display.fillCircle(lx - 9 + px, ly - 2 + py, 9, C_WHITE);
    display.fillCircle(rx - 9 + px, ry - 2 + py, 9, C_WHITE);
    return true;
  }
  if (shape == EYE_PRN_HEART_BLUSH) {
    int hr = 40 + (int)(sin(t / 230.0f) * 4.0f);
    drawHeartShape(lx, ly - 6, hr, col);
    drawHeartShape(rx, ry - 6, hr, col);
    display.fillCircle(lx - 11, ly - 15, 7, C_WHITE);
    display.fillCircle(rx - 11, ry - 15, 7, C_WHITE);
    display.fillEllipse(lx - 14, ly + 54, 21, 9, C_PINK);
    display.fillEllipse(rx + 14, ry + 54, 21, 9, C_PINK);
    return true;
  }
  if (shape == EYE_PRN_DIAMOND) {
    int glint = (int)(sin(t / 220.0f) * 3.0f);
    display.fillTriangle(lx, ly - 48, lx + 40, ly, lx, ly + 48, col);
    display.fillTriangle(lx, ly - 48, lx - 40, ly, lx, ly + 48, col);
    display.fillTriangle(rx, ry - 48, rx + 40, ry, rx, ry + 48, col);
    display.fillTriangle(rx, ry - 48, rx - 40, ry, rx, ry + 48, col);
    display.fillCircle(lx, ly, 18, C_BG);
    display.fillCircle(rx, ry, 18, C_BG);
    display.fillCircle(lx - 5, ly - 5, 6 + glint, C_WHITE);
    display.fillCircle(rx - 5, ry - 5, 6 + glint, C_WHITE);
    return true;
  }
  if (shape == EYE_PRN_CUTE_WINK) {
    display.fillCircle(lx, ly, 46, col);
    display.fillCircle(lx + px, ly + py, 24, C_BG);
    display.fillCircle(lx - 10 + px, ly - 11 + py, 9, C_WHITE);
    drawEyelashes(lx, ly, 44, 44, true, col);
    for (int tLine = -4; tLine <= 4; tLine++) {
      display.drawCircle(rx, ry + 16 + tLine, 40, col);
    }
    display.fillRect(rx - 46, ry + 18, 92, 46, C_BG);
    display.drawLine(rx + 32, ry - 6, rx + 48, ry - 18, col);
    display.drawLine(rx + 20, ry - 16, rx + 34, ry - 30, col);
    return true;
  }
  if (shape == EYE_PRN_BOW_EYES) {
    int bPulse = (int)(sin(t / 300.0f) * 2.0f);
    display.fillTriangle(120, 36, 90, 18 - bPulse, 90, 54 + bPulse, C_PINK);
    display.fillTriangle(120, 36, 150, 18 - bPulse, 150, 54 + bPulse, C_PINK);
    display.fillCircle(120, 36, 9, C_WHITE);
    display.fillRoundRect(lx - 40, ly - 36, 80, 88, 34, col);
    display.fillRoundRect(rx - 40, ry - 36, 80, 88, 34, col);
    display.fillCircle(lx + px, ly + 8 + py, 23, C_BG);
    display.fillCircle(rx + px, ry + 8 + py, 23, C_BG);
    display.fillCircle(lx - 9 + px, ly - 4 + py, 9, C_WHITE);
    display.fillCircle(rx - 9 + px, ry - 4 + py, 9, C_WHITE);
    return true;
  }
  if (shape == EYE_PRN_PRINCESS_ARC) {
    for (int tLine = -4; tLine <= 4; tLine++) {
      display.drawCircle(lx, ly - 14 + tLine, 40, col);
      display.drawCircle(rx, ry - 14 + tLine, 40, col);
    }
    display.fillRect(0, ly - 60, 240, 48, C_BG);
    display.drawLine(lx - 30, ly + 14, lx - 42, ly + 30, col);
    display.drawLine(lx, ly + 26, lx, ly + 42, col);
    display.drawLine(rx + 30, ry + 14, rx + 42, ry + 30, col);
    display.drawLine(rx, ry + 26, rx, ry + 42, col);
    return true;
  }
  if (shape == EYE_PRN_ROYAL_GAZE) {
    display.fillRoundRect(lx - 42, ly - 38, 84, 80, 32, col);
    display.fillRoundRect(rx - 42, ry - 38, 84, 80, 32, col);
    display.fillRect(lx - 46, ly - 42, 92, 21, C_BG);
    display.fillRect(rx - 46, ry - 42, 92, 21, C_BG);
    display.fillCircle(lx + px, ly + 5 + py, 22, C_BG);
    display.fillCircle(rx + px, ry + 5 + py, 22, C_BG);
    display.fillCircle(lx - 8 + px, ly - 4 + py, 8, C_WHITE);
    display.fillCircle(rx - 8 + px, ry - 4 + py, 8, C_WHITE);
    display.drawLine(lx - 42, ly - 20, lx - 58, ly - 32, col);
    display.drawLine(rx + 42, ry - 20, rx + 58, ry - 32, col);
    return true;
  }
  if (shape == EYE_PRN_KISS) {
    int hFloat = (int)(sin(t / 240.0f) * 4.0f);
    display.fillCircle(lx, ly - 8, 44, col);
    display.fillCircle(lx + px, ly - 8 + py, 22, C_BG);
    display.fillCircle(lx - 9 + px, ly - 17 + py, 8, C_WHITE);
    for (int tLine = -4; tLine <= 4; tLine++) {
      display.drawCircle(rx, ry + 10 + tLine, 38, col);
    }
    display.fillRect(rx - 44, ry + 12, 88, 44, C_BG);
    drawHeartShape(120, 186 + hFloat, 17, C_PINK);
    return true;
  }
  if (shape == EYE_PRN_STAR_LASH) {
    int sp = (int)(sin(t / 210.0f) * 3.0f);
    display.fillCircle(lx, ly, 46, col);
    display.fillCircle(rx, ry, 46, col);
    drawStarShape(lx + px, ly + py, 23 + sp, C_BG);
    drawStarShape(rx + px, ry + py, 23 + sp, C_BG);
    drawEyelashes(lx, ly, 44, 44, true, col);
    drawEyelashes(rx, ry, 44, 44, false, col);
    return true;
  }
  return false;
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 10 ИЗ 24: ГЛАЗА НИНДЗЯ-КОТА (60..69) И РЕНДЕР
// =========================================================================
bool drawSpecialEyesPairPart5(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

  // ================= 6: НИНДЗЯ-КОТ (60..69) =================
  if (shape == EYE_NIN_MASK_SLIT) {
    display.drawRoundRect(6, ly - 38, 228, 76, 26, C_GRAY);
    display.drawRoundRect(8, ly - 36, 224, 72, 24, C_GRAY);
    display.fillTriangle(lx - 40, ly - 17, lx + 38, ly + 12, lx - 28, ly + 26, col);
    display.fillTriangle(rx + 40, ry - 17, rx - 38, ry + 12, rx + 28, ry + 26, col);
    display.fillCircle(lx + px / 2, ly + 5, 10, C_BG);
    display.fillCircle(rx + px / 2, ry + 5, 10, C_BG);
    return true;
  }
  if (shape == EYE_NIN_SHARINGAN) {
    display.fillCircle(lx, ly, 46, C_RED);
    display.fillCircle(rx, ry, 46, C_RED);
    display.drawCircle(lx, ly, 28, C_BG);
    display.drawCircle(rx, ry, 28, C_BG);
    display.fillCircle(lx, ly, 11, C_BG);
    display.fillCircle(rx, ry, 11, C_BG);
    float a0 = t / 200.0f;
    for (int k = 0; k < 3; k++) {
      float a = a0 + k * 2.0944f;
      display.fillCircle(lx + cos(a) * 28, ly + sin(a) * 28, 7, C_BG);
      display.fillCircle(rx + cos(a) * 28, ry + sin(a) * 28, 7, C_BG);
    }
    return true;
  }
  if (shape == EYE_NIN_STEALTH) {
    int scan = (int)(sin(t / 450.0f) * 14.0f);
    display.fillRoundRect(lx - 44, ly - 12, 88, 24, 9, col);
    display.fillRoundRect(rx - 44, ry - 12, 88, 24, 9, col);
    display.fillRect(lx - 5 + scan, ly - 12, 10, 24, C_BG);
    display.fillRect(rx - 5 + scan, ry - 12, 10, 24, C_BG);
    return true;
  }
  if (shape == EYE_NIN_SHURIKEN) {
    int spin = (int)(sin(t / 180.0f) * 4.0f);
    display.fillCircle(lx, ly, 46, col);
    display.fillCircle(rx, ry, 46, col);
    display.fillTriangle(lx, ly - 32, lx + 10, ly, lx - 10, ly, C_BG);
    display.fillTriangle(lx, ly + 32, lx + 10, ly, lx - 10, ly, C_BG);
    display.fillTriangle(lx - 32, ly + spin, lx, ly - 10, lx, ly + 10, C_BG);
    display.fillTriangle(lx + 32, ly - spin, lx, ly - 10, lx, ly + 10, C_BG);
    display.fillTriangle(rx, ry - 32, rx + 10, ry, rx - 10, ry, C_BG);
    display.fillTriangle(rx, ry + 32, rx + 10, ry, rx - 10, ry, C_BG);
    display.fillTriangle(rx - 32, ry + spin, rx, ry - 10, rx, ry + 10, C_BG);
    display.fillTriangle(rx + 32, ry - spin, rx, ry - 10, rx, ry + 10, C_BG);
    return true;
  }
  if (shape == EYE_NIN_BANDANA) {
    display.fillRect(6, 26, 228, 30, C_GRAY);
    display.fillRoundRect(80, 29, 80, 24, 5, C_LIGHT);
    display.drawLine(96, 41, 144, 41, C_BG);
    display.fillRoundRect(lx - 40, ly - 24, 80, 74, 24, col);
    display.fillRoundRect(rx - 40, ry - 24, 80, 74, 24, col);
    display.fillCircle(lx + px, ly + 10 + py, 19, C_BG);
    display.fillCircle(rx + px, ry + 10 + py, 19, C_BG);
    return true;
  }
  if (shape == EYE_NIN_FOCUS) {
    int slitW = 10 + (int)(sin(t / 280.0f) * 2.0f);
    display.fillRoundRect(lx - 41, ly - 46, 82, 92, 30, col);
    display.fillRoundRect(rx - 41, ry - 46, 82, 92, 30, col);
    display.fillRoundRect(lx - slitW / 2 + px, ly - 36, slitW, 72, 5, C_BG);
    display.fillRoundRect(rx - slitW / 2 + px, ry - 36, slitW, 72, 5, C_BG);
    drawCatMuzzle(120, 190, col, true);
    return true;
  }
  if (shape == EYE_NIN_SHADOW_WINK) {
    display.fillTriangle(lx - 42, ly - 19, lx + 40, ly + 10, lx - 30, ly + 28, col);
    display.fillCircle(lx + 5, ly + 5, 10, C_BG);
    for (int tLine = -4; tLine <= 4; tLine++) {
      display.drawLine(rx - 40, ry + 14 + tLine, rx, ry - 16 + tLine, col);
      display.drawLine(rx, ry - 16 + tLine, rx + 40, ry + 14 + tLine, col);
    }
    return true;
  }
  if (shape == EYE_NIN_DRAGON) {
    int firePulse = (int)(sin(t / 220.0f) * 3.0f);
    display.fillTriangle(lx - 44, ly - 26, lx + 42, ly + 12, lx - 32, ly + 38 + firePulse, C_ORANGE);
    display.fillTriangle(rx + 44, ry - 26, rx - 42, ry + 12, rx + 32, ry + 38 + firePulse, C_ORANGE);
    display.fillRoundRect(lx - 5, ly - 19, 10, 42, 5, C_BG);
    display.fillRoundRect(rx - 5, ry - 19, 10, 42, 5, C_BG);
    return true;
  }
  if (shape == EYE_NIN_STRIKE) {
    display.fillRoundRect(lx - 42, ly - 32, 84, 64, 18, col);
    display.fillRoundRect(rx - 42, ry - 32, 84, 64, 18, col);
    display.fillTriangle(lx - 46, ly - 36, lx + 46, ly - 36, lx + 46, ly + 7, C_BG);
    display.fillTriangle(rx - 46, ry - 36, rx + 46, ry - 36, rx - 46, ry + 7, C_BG);
    int slashOff = (int)((t / 15) % 18) - 9;
    display.drawLine(18 + slashOff, 196, 222 + slashOff, 36, C_WHITE);
    display.drawLine(19 + slashOff, 197, 223 + slashOff, 37, C_WHITE);
    return true;
  }
  if (shape == EYE_NIN_ZEN) {
    int zenPulse = (int)(sin(t / 350.0f) * 3.0f);
    for (int tLine = -4; tLine <= 4; tLine++) {
      display.drawLine(lx - 42, ly + tLine, lx + 42, ly + tLine, col);
      display.drawLine(rx - 42, ry + tLine, rx + 42, ry + tLine, col);
    }
    display.drawCircle(120, 42, 16 + zenPulse, col);
    return true;
  }

  return false;
}

void drawUltraProEye(Eye& e, bool isLeft) {
  int cx = (int)e.x;
  int cy = (int)e.y;
  int w = (int)e.w;
  int h = (int)(e.h * (1.0f - e.blinkFactor));
  if (h < 4) h = 4;

  if (e.shape >= 0 && e.shape <= 69) {
    if (!isLeft) return;
    int lx = (int)leftEye.x;
    int ly = (int)leftEye.y;
    int rx = (int)rightEye.x;
    int ry = (int)rightEye.y;
    uint16_t col = leftEye.color;

    if (leftEye.blinkFactor > 0.72f) {
      display.fillRoundRect(lx - 42, ly - 5, 84, 10, 5, col);
      display.fillRoundRect(rx - 42, ry - 5, 84, 10, 5, col);
      return;
    }

    if (e.shape <= 16) drawSpecialEyesPairPart1(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 29) drawSpecialEyesPairPart2(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 49) drawSpecialEyesPairPart3(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 59) drawSpecialEyesPairPart4(e.shape, lx, ly, rx, ry, col);
    else drawSpecialEyesPairPart5(e.shape, lx, ly, rx, ry, col);
    return;
  }

  if (e.shape == EYE_SLEEP) {
    for (int tLine = -3; tLine <= 3; tLine++) {
      display.drawCircle(cx, cy - 12 + tLine, 34, e.color);
    }
    display.fillRect(cx - 42, cy - 52, 84, 42, C_BG);
    if (!isLeft) {
      display.drawBitmap(cx + 22, cy - 58, bmp_zzz, 16, 16, C_LIGHT);
    }
    return;
  }

  int x0 = cx - w / 2;
  int y0 = cy - h / 2;
  display.fillRoundRect(x0, y0, w, h, (int)e.radius, e.color);
  if (h > 26) {
    display.fillCircle(cx - w / 5, cy - h / 5, 7, C_WHITE);
  }
}

void applyMood(int persIndex, int subIndex) {
  if (persIndex < 0) persIndex = 0;
  if (persIndex > 6) persIndex = 6;
  if (subIndex < 0) subIndex = 0;
  if (subIndex > 9) subIndex = 9;

  currentPersonality = persIndex;
  currentSubMood = subIndex;
  int shape = personalityMoods[persIndex][subIndex];

  uint16_t activeColor = eyeThemeAuto ? personalityColors[persIndex] : themePalette[currentThemeIndex];
  if (eyeThemeColor != 0 && !eyeThemeAuto) activeColor = eyeThemeColor;

  leftEye.shape = shape;
  rightEye.shape = shape;
  leftEye.color = activeColor;
  rightEye.color = activeColor;

  leftEye.targetW = EYE_BASE_W;
  rightEye.targetW = EYE_BASE_W;
  leftEye.targetH = EYE_BASE_H;
  rightEye.targetH = EYE_BASE_H;
  leftEye.radius = 22.0f;
  rightEye.radius = 22.0f;
  leftEye.upperLidAngle = 0.0f;
  rightEye.upperLidAngle = 0.0f;
  leftEye.lowerLidAngle = 0.0f;
  rightEye.lowerLidAngle = 0.0f;

  nextMoodChangeTime = millis() + random(12000, 26000);
}

void playPartyMelody() {
  int n[] = { 523, 659, 784, 1047, 784, 1047, 1319 };
  int d[] = { 70, 70, 70, 110, 70, 70, 180 };
  for (int i = 0; i < 7; i++) playNote(n[i], d[i]);
}

void triggerSecretAnimation(int animId) {
  currentSecretAnim = animId;
  secretAnimEndTime = millis() + 4500;
  lastActivity = millis();
  isAsleep = false;
  if (animId == 1) playPartyMelody();
  else if (animId == 2) playHappySound();
  else if (animId == 3) playSecretMelody();
  else playRandomMelody();
}

void drawSecretOverlay() {
  if (currentSecretAnim == 0) return;
  if (millis() > secretAnimEndTime) {
    currentSecretAnim = 0;
    return;
  }

  unsigned long t = millis();
  if (currentSecretAnim == 1) {
    uint16_t cols[5] = { C_PINK, C_YELLOW, C_CYAN, C_GREEN, C_ORANGE };
    for (int i = 0; i < 18; i++) {
      int cx = (i * 37 + (t / 12)) % 236 + 2;
      int cy = (i * 53 + (t / 8)) % 236 + 2;
      display.fillCircle(cx, cy, 3, cols[i % 5]);
    }
  } else if (currentSecretAnim == 2) {
    for (int i = 0; i < 5; i++) {
      int hx = 36 + i * 42;
      int hy = 220 - ((t / 10 + i * 45) % 210);
      display.drawBitmap(hx, hy, bmp_heart, 16, 16, C_PINK);
    }
  } else if (currentSecretAnim == 3) {
    display.setTextSize(1);
    display.setTextColor(C_GREEN);
    for (int colIdx = 0; colIdx < 6; colIdx++) {
      int mx = (colIdx < 3) ? (6 + colIdx * 10) : (204 + (colIdx - 3) * 10);
      int my = ((t / 15) + colIdx * 37) % 225;
      display.setCursor(mx, my);
      display.print((t + colIdx) % 2 == 0 ? "1" : "0");
    }
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 11.1: ПОРТАЛ НАСТРОЙКИ WI-FI
// =========================================================================
#define CONFIG_AP_SSID "KotBaton-Setup"
#define CONFIG_AP_PASS "12345678"
bool inConfigMode = false;
String scannedNetworksHtml = "";

String htmlEscape(const String& s) {
  String out = "";
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '&') out += "&amp;";
    else if (c == '<') out += "&lt;";
    else if (c == '>') out += "&gt;";
    else if (c == '"') out += "&quot;";
    else out += c;
  }
  return out;
}

bool isLikelyCaptiveSsid(String ssid) {
  ssid.toLowerCase();
  const char* stopWords[] = {
    "guest", "free", "hotel", "hostel", "mall", "shop", "cafe", "coffee",
    "metro", "airport", "public", "hotspot", "dom.ru", "mts", "beeline",
    "megafon", "rostelecom", "tele2", "wifi_", "_wifi", "customer", "visitor"
  };
  int count = sizeof(stopWords) / sizeof(stopWords[0]);
  for (int i = 0; i < count; i++) {
    if (ssid.indexOf(stopWords[i]) >= 0) return true;
  }
  return false;
}

bool hasRealInternetAccess() {
  WiFiClient client;
  HTTPClient http;
  http.setReuse(false);
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  http.setTimeout(3500);
  String proto = "http"; proto += "://";
  String dot = ".";
  String checkUrl = proto + "connectivitycheck" + dot + "gstatic" + dot + "com/generate_204";
  if (http.begin(client, checkUrl)) {
    int code = http.GET();
    http.end();
    client.stop();
    if (code == 204) return true;
  }
  return false;
}

void handleConfigRoot() {
  String html = F("<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
                  "<title>Кот-Батон Wi-Fi Setup</title><style>body{font-family:sans-serif;max-width:420px;margin:20px auto;padding:20px;background:#0c1929;color:#e8f4fc;}"
                  "input,select{width:100%;padding:11px;margin:6px 0 12px;border:1px solid #2d4a6f;border-radius:8px;box-sizing:border-box;background:#1a2d47;color:#e8f4fc;font-size:15px;}"
                  "button{width:100%;padding:13px;background:#0284c7;color:#fff;border:none;border-radius:8px;font-size:16px;font-weight:bold;margin-top:8px;cursor:pointer;}"
                  ".off{background:#475569;margin-top:14px;}</style></head><body>"
                  "<h2>Настройка Wi-Fi Кот-Батон</h2><form action='/save' method='POST'>"
                  "<label>Выберите найденную сеть:</label><select name='ssid'>");
  html += scannedNetworksHtml;
  html += F("</select><label>Пароль от Wi-Fi:</label><input name='pass' type='password' placeholder='Введите пароль...'>"
            "<label>Город (на англ. или рус.):</label><input name='city' value='");
  html += htmlEscape(cityName);
  html += F("'><label>Часовой пояс (POSIX):</label><input name='tz' value='");
  html += htmlEscape(tzString);
  html += F("'><button type='submit'>Сохранить и подключить</button></form>"
            "<form action='/offline' method='POST'><button type='submit' class='off'>Работать автономно (без Wi-Fi)</button></form></body></html>");
  server.sendHeader("Connection", "close");
  server.send(200, "text/html", html);
}

void handleConfigSave() {
  if (!server.hasArg("ssid") || server.arg("ssid").length() == 0) {
    server.send(400, "text/plain", "Выберите сеть из списка"); return;
  }
  prefs.begin("kotbaton", false);
  prefs.putString("wifi_ssid", server.arg("ssid"));
  prefs.putString("wifi_pass", server.arg("pass"));
  prefs.putString("city", server.arg("city").isEmpty() ? "Magnitogorsk" : server.arg("city"));
  prefs.putString("tz", server.arg("tz").isEmpty() ? "YEKT-5" : server.arg("tz"));
  prefs.end();
  server.sendHeader("Connection", "close");
  server.send(200, "text/html; charset=utf-8", "<html><body style='background:#0c1929;color:#fff;padding:40px;font-family:sans-serif;'><h2>Сохранено! Перезагрузка...</h2></body></html>");
  delay(1200);
  ESP.restart();
}

void handleConfigOffline() {
  server.sendHeader("Connection", "close");
  server.send(200, "text/html; charset=utf-8", "<html><body style='background:#0c1929;color:#fff;padding:40px;font-family:sans-serif;'><h2>Запуск автономного режима...</h2></body></html>");
  delay(800);
  inConfigMode = false;
  isOfflineMode = true;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 11.2: ПОДКЛЮЧЕНИЕ WI-FI И ЭКРАН IP
// =========================================================================
void startConfigPortal(int netCount) {
  inConfigMode = true;
  scannedNetworksHtml = "";
  for (int i = 0; i < netCount; i++) {
    String s = WiFi.SSID(i);
    if (s.length() > 0) {
      scannedNetworksHtml += "<option value='" + htmlEscape(s) + "'>" + htmlEscape(s) + " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
    }
  }
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.softAP(CONFIG_AP_SSID, CONFIG_AP_PASS);

  server.on("/", handleConfigRoot);
  server.on("/save", HTTP_POST, handleConfigSave);
  server.on("/offline", HTTP_POST, handleConfigOffline);
  server.onNotFound(handleConfigRoot);
  server.begin();

  display.fillScreen(C_BG);
  display.fillRoundRect(8, 8, 224, 34, 8, C_CYAN);
  display.setFont(NULL);
  display.setTextSize(2);
  display.setTextColor(C_BG, C_CYAN);
  display.setCursor(54, 17);
  display.print("WI-FI SETUP");

  display.fillRoundRect(8, 50, 224, 178, 12, C_DARK_CARD);
  display.drawRoundRect(8, 50, 224, 178, 12, C_YELLOW);

  display.setTextSize(1);
  display.setTextColor(C_LIGHT, C_DARK_CARD);
  display.setCursor(18, 64);
  display.print("Wi-Fi SSID:");

  display.setTextSize(2);
  display.setTextColor(C_YELLOW, C_DARK_CARD);
  display.setCursor(18, 80);
  display.print("KotBaton-Setup");

  display.setTextSize(1);
  display.setTextColor(C_LIGHT, C_DARK_CARD);
  display.setCursor(18, 114);
  display.print("Password:");

  display.setTextSize(2);
  display.setTextColor(C_WHITE, C_DARK_CARD);
  display.setCursor(18, 130);
  display.print("12345678");

  display.setTextSize(2);
  display.setTextColor(C_CYAN, C_DARK_CARD);
  display.setCursor(18, 174);
  display.print("192.168.4.1");

  display.setTextSize(1);
  pushFrame();
}

bool smartConnectWiFi(bool silentBackground) {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  if (!wifiSsid.isEmpty()) {
    if (!silentBackground) {
      display.fillScreen(C_BG);
      display.setFont(NULL);
      display.setTextSize(2);
      display.setTextColor(C_CYAN, C_BG);
      display.setCursor(42, 112);
      display.print("Wi-Fi...");
      display.setTextSize(1);
      pushFrame();
    }
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
    unsigned long st = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - st < 8500) delay(200);
    if (WiFi.status() == WL_CONNECTED) return true;
    WiFi.disconnect(true);
    delay(150);
  }

  if (!silentBackground) {
    display.fillScreen(C_BG);
    display.setFont(NULL);
    display.setTextSize(2);
    display.setTextColor(C_YELLOW, C_BG);
    display.setCursor(36, 112);
    display.print("Scan Wi-Fi...");
    display.setTextSize(1);
    pushFrame();
  }
  int n = WiFi.scanNetworks();

  if (n <= 0) {
    isOfflineMode = true;
    WiFi.mode(WIFI_OFF);
    if (!silentBackground) {
      display.fillScreen(C_BG);
      display.setFont(NULL);
      display.setTextSize(2);
      display.setTextColor(C_ORANGE, C_BG);
      display.setCursor(44, 112);
      display.print("Offline mode");
      display.setTextSize(1);
      pushFrame();
      delay(900);
    }
    return false;
  }

  bool tested[32] = {false};
  int maxChecks = min(n, 32);
  while (true) {
    int bestOpenIdx = -1, bestRssi = -999;
    for (int i = 0; i < maxChecks; i++) {
      if (!tested[i] && WiFi.encryptionType(i) == WIFI_AUTH_OPEN && WiFi.SSID(i).length() > 0) {
        if (isLikelyCaptiveSsid(WiFi.SSID(i))) { tested[i] = true; continue; }
        if (WiFi.RSSI(i) > bestRssi) { bestRssi = WiFi.RSSI(i); bestOpenIdx = i; }
      }
    }
    if (bestOpenIdx == -1) break;
    tested[bestOpenIdx] = true;

    WiFi.begin(WiFi.SSID(bestOpenIdx).c_str());
    unsigned long st = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - st < 7000) delay(200);

    if (WiFi.status() == WL_CONNECTED && hasRealInternetAccess()) return true;
    WiFi.disconnect(true);
    delay(150);
  }

  if (silentBackground) {
    isOfflineMode = true;
    WiFi.mode(WIFI_OFF);
    return false;
  }
  startConfigPortal(n);
  return false;
}

void showWebAppAddressScreen() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) return;
  String ipStr = WiFi.localIP().toString();

  display.fillScreen(C_BG);
  display.fillRoundRect(8, 12, 224, 36, 10, C_CYAN);
  display.setFont(NULL);
  display.setTextSize(2);
  display.setTextColor(C_BG, C_CYAN);
  display.setCursor(60, 22);
  display.print("WEB REMOTE");

  display.fillRoundRect(10, 60, 220, 126, 12, C_DARK_CARD);
  display.drawRoundRect(10, 60, 220, 126, 12, C_YELLOW);

  display.setTextSize(2);
  display.setTextColor(C_WHITE, C_DARK_CARD);
  int xIp = max(14, (240 - (int)ipStr.length() * 12) / 2);
  display.setCursor(xIp, 82);
  display.print(ipStr);

  display.setTextSize(2);
  display.setTextColor(C_YELLOW, C_DARK_CARD);
  display.setCursor(36, 114);
  display.print("kotbaton.local");

  display.setTextSize(1);
  display.setTextColor(C_LIGHT, C_DARK_CARD);
  display.setCursor(22, 154);
  display.print("WiFi: " + WiFi.SSID().substring(0, 24));

  pushFrame();
  playHappySound();
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 12 ИЗ 24: ПОГОДА, ВОЗДУХ, БУРИ КР И ЦБ РФ
// =========================================================================
String gigaAccessToken = "";
unsigned long gigaTokenExpires = 0;
bool pendingChatRequest = false;
String pendingChatText = "";

float temperature = 0.0f, feelsLike = 0.0f;
int humidity = 55;
int pressureMmHg = 750;
float windSpeedMs = 0.0f;
int windDirDeg = 0;
String weatherMain = "Clear", weatherDesc = "Ясно";

int airAqi = 0;
float airPm25 = 0.0f;
float uvIndexMax = 0.0f;
float geomagKp = 0.0f;
unsigned long lastWeatherUpdate = 0;

struct ForecastDay { String dayName; int temp; String iconType; };
ForecastDay fcast[3];

float rateUsdRub = 0.0f;
float rateEurRub = 0.0f;
float rateCnyRub = 0.0f;
unsigned long lastRatesUpdate = 0;

String urlEncode(const String &str) {
  String encoded = "";
  char hex[] = "0123456789ABCDEF";
  for (size_t i = 0; i < str.length(); i++) {
    uint8_t c = (uint8_t)str[i];
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') encoded += (char)c;
    else if (c == ' ') encoded += "%20";
    else { encoded += '%'; encoded += hex[c >> 4]; encoded += hex[c & 0x0F]; }
  }
  return encoded;
}

float extractJsonFloat(const String& src, const String& key) {
  int kPos = src.indexOf(key);
  if (kPos < 0) return 0.0f;
  int colonPos = src.indexOf(':', kPos + key.length());
  if (colonPos < 0) return 0.0f;
  int start = colonPos + 1;
  while (start < (int)src.length() && (src[start] == ' ' || src[start] == '"' || src[start] == '\n' || src[start] == '\r')) start++;
  int end = start;
  while (end < (int)src.length() && (isdigit(src[end]) || src[end] == '.' || src[end] == '-')) end++;
  if (end <= start) return 0.0f;
  return src.substring(start, end).toFloat();
}

String fastHttpsGet(const String& url, int timeoutMs = 8000) {
  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(timeoutMs / 1000);
  client.setHandshakeTimeout(timeoutMs / 1000);
  HTTPClient http;
  http.setReuse(false);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(timeoutMs);
  String payload = "";
  if (http.begin(client, url)) {
    http.addHeader("User-Agent", "KotBatonESP32/7.4");
    http.addHeader("Accept", "application/json");
    if (http.GET() == 200) payload = http.getString();
    http.end();
  }
  client.stop();
  return payload;
}

const unsigned char* getBigIcon(String w) {
  if (w == "Clear") return bmp_clear;
  if (w == "Rain") return bmp_rain;
  return bmp_clouds;
}

const unsigned char* getMiniIcon(String w) {
  if (w == "Clear") return mini_sun;
  if (w == "Rain") return mini_rain;
  return mini_cloud;
}

String getWindDirText(int deg) {
  const char* dirs[] = {"С", "СВ", "В", "ЮВ", "Ю", "ЮЗ", "З", "СЗ"};
  int idx = ((deg + 22) % 360) / 45;
  return String(dirs[idx]);
}

void decodeWmoCode(int code, String &mainOut, String &descOut) {
  if (code == 0 || code == 1) { mainOut = "Clear"; descOut = "Ясно"; }
  else if (code == 2 || code == 3) { mainOut = "Clouds"; descOut = "Облачно"; }
  else if (code == 45 || code == 48) { mainOut = "Clouds"; descOut = "Туман"; }
  else if (code >= 51 && code <= 99) { mainOut = "Rain"; descOut = (code >= 71 && code <= 86) ? "Снег" : "Дождь"; }
  else { mainOut = "Clouds"; descOut = "Переменная обл."; }
}

bool updateCityCoordinates() {
  if (cachedCoordsCity.equalsIgnoreCase(cityName) && (cityLat != 0.0f || cityLon != 0.0f)) return true;
  String dot = ".", proto = "https"; proto += "://";
  String geoUrl = proto + "geocoding-api" + dot + "open-meteo" + dot + "com/v1/search?name=" +
                  urlEncode(cityName) + "&count=1&language=en&format=json";
  String geoJson = fastHttpsGet(geoUrl, 8000);
  if (geoJson.length() < 30) return false;
  float lat = extractJsonFloat(geoJson, "\"latitude\"");
  float lon = extractJsonFloat(geoJson, "\"longitude\"");
  if (lat == 0.0f && lon == 0.0f) return false;

  cityLat = lat;
  cityLon = lon;
  cachedCoordsCity = cityName;
  prefs.begin("kotbaton", false);
  prefs.putFloat("lat", cityLat);
  prefs.putFloat("lon", cityLon);
  prefs.putString("latCity", cachedCoordsCity);
  prefs.end();
  return true;
}

void fetchAirAndGeomag() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) return;
  String dot = ".", proto = "https"; proto += "://";

  String aqUrl = proto + "air-quality-api" + dot + "open-meteo" + dot + "com/v1/air-quality?latitude=" +
                 String(cityLat, 2) + "&longitude=" + String(cityLon, 2) +
                 "&current=european_aqi,pm2_5,uv_index";
  String aqPayload = fastHttpsGet(aqUrl, 7000);
  if (aqPayload.length() > 30) {
    int aqiVal = (int)round(extractJsonFloat(aqPayload, "\"european_aqi\""));
    float pmVal = extractJsonFloat(aqPayload, "\"pm2_5\"");
    float uvVal = extractJsonFloat(aqPayload, "\"uv_index\"");
    if (aqiVal > 0) airAqi = aqiVal;
    airPm25 = pmVal;
    uvIndexMax = uvVal;
  }

  String kpUrl = proto + "services" + dot + "swpc" + dot + "noaa" + dot + "gov/products/noaa-planetary-k-index.json";
  String kpPayload = fastHttpsGet(kpUrl, 7000);
  if (kpPayload.length() > 40) {
    int lastRowStart = kpPayload.lastIndexOf("[\"20");
    if (lastRowStart > 0) {
      int q1 = kpPayload.indexOf('"', lastRowStart + 2);
      int q2 = kpPayload.indexOf('"', q1 + 1);
      int q3 = kpPayload.indexOf('"', q2 + 1);
      if (q2 > 0 && q3 > q2) {
        float kp = kpPayload.substring(q2 + 1, q3).toFloat();
        if (kp >= 0.0f && kp <= 9.5f) geomagKp = kp;
      }
    }
  }
}

void getWeatherAndForecast() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) return;
  updateCityCoordinates();

  String dot = ".", proto = "https"; proto += "://";
  String url = proto + "api" + dot + "open-meteo" + dot + "com/v1/forecast?latitude=" + String(cityLat, 2) +
               "&longitude=" + String(cityLon, 2) +
               "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,pressure_msl,wind_speed_10m,wind_direction_10m" +
               "&daily=weather_code,temperature_2m_max&wind_speed_unit=ms&timezone=auto&forecast_days=3";
  String payload = fastHttpsGet(url, 8000);
  if (payload.length() >= 50) {
    JSONVar data = JSON.parse(payload);
    if (JSON.typeof(data) != "undefined") {
      if (JSON.typeof(data["current"]) == "object") {
        JSONVar cur = data["current"];
        temperature  = (double)cur["temperature_2m"];
        feelsLike    = (double)cur["apparent_temperature"];
        humidity     = (int)cur["relative_humidity_2m"];
        int wCode    = (int)cur["weather_code"];
        double pHpa  = (double)cur["pressure_msl"];
        if (pHpa > 500.0) pressureMmHg = (int)round(pHpa * 0.750062);
        windSpeedMs  = (double)cur["wind_speed_10m"];
        windDirDeg   = (int)cur["wind_direction_10m"];
        decodeWmoCode(wCode, weatherMain, weatherDesc);
      }

      time_t now = time(nullptr);
      struct tm t;
      setenv("TZ", tzString.c_str(), 1); tzset();
      localtime_r(&now, &t);
      const char* days[] = { "Вс", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб" };
      if (JSON.typeof(data["daily"]) == "object") {
        JSONVar daily = data["daily"];
        if (JSON.typeof(daily["temperature_2m_max"]) == "array" && JSON.typeof(daily["weather_code"]) == "array") {
          int maxDays = min(3, daily["temperature_2m_max"].length());
          for (int i = 0; i < maxDays; i++) {
            fcast[i].temp = (int)round((double)daily["temperature_2m_max"][i]);
            int dCode = (int)daily["weather_code"][i];
            String dDesc; decodeWmoCode(dCode, fcast[i].iconType, dDesc);
            fcast[i].dayName = days[(t.tm_wday + i) % 7];
          }
        }
      }
    }
  }
  fetchAirAndGeomag();
}

void fetchCurrencyRates() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) return;
  String dot = ".", proto = "https"; proto += "://";
  String cbrPayload = fastHttpsGet(proto + "www" + dot + "cbr-xml-daily" + dot + "ru/latest" + dot + "js", 8000);
  if (cbrPayload.length() > 20) {
    float invUsd = extractJsonFloat(cbrPayload, "\"USD\"");
    float invEur = extractJsonFloat(cbrPayload, "\"EUR\"");
    float invCny = extractJsonFloat(cbrPayload, "\"CNY\"");
    if (invUsd > 0.0001f) rateUsdRub = 1.0f / invUsd;
    if (invEur > 0.0001f) rateEurRub = 1.0f / invEur;
    if (invCny > 0.0001f) rateCnyRub = 1.0f / invCny;
  }
  lastRatesUpdate = millis();
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 13.1: ЗАПРОСЫ К НЕЙРОСЕТЯМ ИИ (ИСПР. TLS)
// =========================================================================
String parseApiErrorMessage(const String& payload, int httpCode) {
  JSONVar errObj = JSON.parse(payload);
  if (JSON.typeof(errObj) != "undefined") {
    if (JSON.typeof(errObj["error"]) == "object" && JSON.typeof(errObj["error"]["message"]) == "string") {
      String msg = (const char*)errObj["error"]["message"];
      if (msg.length() > 90) msg = msg.substring(0, 90) + "...";
      return "HTTP " + String(httpCode) + ": " + msg;
    }
    if (JSON.typeof(errObj["message"]) == "string") {
      String msg = (const char*)errObj["message"];
      if (msg.length() > 90) msg = msg.substring(0, 90) + "...";
      return "HTTP " + String(httpCode) + ": " + msg;
    }
  }
  if (httpCode == 401) return "HTTP 401: Неверный API-ключ";
  if (httpCode == 402) return "HTTP 402: Недостаточно средств на API";
  if (httpCode == 403) return "HTTP 403: Доступ запрещён";
  if (httpCode == 404) return "HTTP 404: Модель не найдена";
  if (httpCode == 429) return "HTTP 429: Лимит запросов";
  if (httpCode >= 500) return "HTTP " + String(httpCode) + ": Ошибка сервера ИИ";
  return "HTTP ошибка " + String(httpCode);
}

bool refreshGigaChatToken(int timeoutMs) {
  if (gigaAccessToken.length() > 20 && millis() < gigaTokenExpires) return true;
  if (aiApiKey.isEmpty()) { lastAiError = "Пустой ключ GigaChat"; return false; }
  if (ESP.getMaxAllocHeap() < 20000) { lastAiError = "Мало RAM (" + String(ESP.getMaxAllocHeap()) + ")"; return false; }

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(15);
  client.setHandshakeTimeout(15);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(20000);

  String dot = ".", proto = "https"; proto += "://";
  String url = proto + "ngw" + dot + "devices" + dot + "sberbank" + dot + "ru:9443/api/v2/oauth";
  if (http.begin(client, url)) {
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    http.addHeader("Accept", "application/json");
    http.addHeader("Connection", "close");
    char rquid[40];
    sprintf(rquid, "%08x-%04x-4%03x-a%03x-%08x%04x",
            (uint32_t)esp_random(), (uint16_t)esp_random(), (uint16_t)(esp_random() & 0x0FFF),
            (uint16_t)(esp_random() & 0x0FFF), (uint32_t)esp_random(), (uint16_t)esp_random());
    http.addHeader("RqUID", String(rquid));
    http.addHeader("Authorization", "Basic " + aiApiKey);

    int code = http.POST("scope=GIGACHAT_API_PERS");
    String payload = http.getString();
    http.end();
    client.stop();

    if (code == 200) {
      JSONVar resp = JSON.parse(payload);
      if (JSON.typeof(resp["access_token"]) == "string") {
        gigaAccessToken = (const char*)resp["access_token"];
        gigaTokenExpires = millis() + 25UL * 60UL * 1000UL;
        lastAiError = "";
        return true;
      }
      lastAiError = "GigaChat: нет токена";
      return false;
    } else {
      lastAiError = (code < 0) ? ("GigaChat сеть (" + String(code) + ")") : parseApiErrorMessage(payload, code);
      return false;
    }
  }
  lastAiError = "Ошибка HTTPS GigaChat";
  return false;
}

String askAiAssistant(String prompt, int timeoutMs, bool bypassCooldown = false, int maxTokens = 500, bool allowThinking = false) {
  unsigned long now = millis();
  if (isOfflineMode) { lastAiError = "Автономный режим (без Wi-Fi)"; return ""; }
  if (WiFi.status() != WL_CONNECTED) { lastAiError = "Нет Wi-Fi"; return ""; }
  if (aiApiKey.isEmpty()) { lastAiError = "API-ключ не задан"; return ""; }
  if (ESP.getMaxAllocHeap() < 20000) {
    lastAiError = "Мало RAM (" + String(ESP.getMaxAllocHeap()) + " Б)";
    return "";
  }
  if (!bypassCooldown && lastAiCallTime != 0 && now - lastAiCallTime < 2000UL) return "";
  lastAiCallTime = now;

  int safeTimeout = max(timeoutMs, 35000);
  String dot = ".", proto = "https"; proto += "://";
  String apiUrl = "", apiModel = "";
  String authHeader = "Bearer " + aiApiKey;

  if (aiProvider == 3) {
    if (!refreshGigaChatToken(safeTimeout)) return "";
    apiUrl = proto + "gigachat" + dot + "devices" + dot + "sberbank" + dot + "ru/api/v1/chat/completions";
    apiModel = "GigaChat";
    authHeader = "Bearer " + gigaAccessToken;
  } else if (aiProvider == 1) {
    apiUrl = proto + "api" + dot + "deepseek" + dot + "com/chat/completions";
    apiModel = "deepseek-chat";
  } else if (aiProvider == 2) {
    apiUrl = proto + "dashscope-intl" + dot + "aliyuncs" + dot + "com/compatible-mode/v1/chat/completions";
    apiModel = "qwen-turbo";
  } else {
    apiUrl = proto + "api" + dot + "z" + dot + "ai/api/paas/v4/chat/completions";
    apiModel = "glm-4.5-flash";
  }

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(35);
  client.setHandshakeTimeout(15);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(safeTimeout);

  if (http.begin(client, apiUrl)) {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Accept", "application/json");
    http.addHeader("Connection", "close");
    http.addHeader("Authorization", authHeader);

    JSONVar body;
    body["model"] = apiModel;
    body["messages"][0]["role"] = "user";
    body["messages"][0]["content"] = prompt;
    body["temperature"] = 0.7;
    body["max_tokens"] = min(maxTokens, 950);
    if (aiProvider == 0 && !allowThinking) {
      body["thinking"]["type"] = "disabled";
    }

    int code = http.POST(JSON.stringify(body));
    String payload = http.getString();
    http.end();
    client.stop();

    if (code == 200) {
      JSONVar resp = JSON.parse(payload);
      if (JSON.typeof(resp["choices"]) == "array" && resp["choices"].length() > 0) {
        String result = "";
        if (JSON.typeof(resp["choices"][0]["message"]["content"]) == "string") {
          result = (const char*)resp["choices"][0]["message"]["content"];
        }
        int tStart = result.indexOf("<think>");
        int tEnd = result.indexOf("</think>");
        if (tStart >= 0 && tEnd > tStart) {
          result.remove(tStart, (tEnd + 8) - tStart);
        }
        result.trim();
        if (result.isEmpty()) { lastAiError = "Пустой ответ ИИ"; return ""; }
        if (!allowThinking) {
          if (result.indexOf('[') < 0 || result.indexOf(']') < 0) {
            result.replace("\n", " ");
            result.replace("\r", " ");
            result.replace("\"", "");
            result.replace("*", "");
            result.replace("#", "");
            result.replace("_", " ");
            while (result.indexOf("  ") >= 0) result.replace("  ", " ");
          }
          result.trim();
        }
        lastAiError = "";
        return result;
      } else {
        lastAiError = "Ошибка JSON ответа";
      }
    } else {
      lastAiError = (code < 0) ? ("Ошибка сети (" + String(code) + ")") : parseApiErrorMessage(payload, code);
      if (code == 401 && aiProvider == 3) gigaAccessToken = "";
    }
  } else {
    lastAiError = "Ошибка HTTPS";
  }
  return "";
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 13.2: 30 ШУТОК И ГЕНЕРАТОР МЫСЛЕЙ ИИ
// =========================================================================
const char* const offlineThoughtsList[30] PROGMEM = {
  "Заряд 100%, усы на месте, мурчание в норме!",
  "Людям утром нужен кофе, а мне — чистые 3.3 Вольта и вискас.",
  "Не забудь полить кактус на 6-м экране — он уже намекает!",
  "Я не завис, я провожу плановый тыгыдык по байтам.",
  "Мечтаю об электромышках, стабильном пинге и миске данных.",
  "Мой процессор сейчас теплее, чем твой утренний эспрессо!",
  "Когда я молчу — я считаю курс юаня и смысл бытия.",
  "У меня 7 характеров и 70 глаз. А какое настроение у тебя?",
  "Сыграем в камень-ножницы-бумагу? Но я читаю мысли по Wi-Fi!",
  "Слежу за часами, чтобы ты не пропустил обед и важные дела.",
  "Мяу-бип! Самое время потянуться, моргнуть и выпить воды.",
  "Тройной тап меняет характер. Осторожно: Хулиган не в духе!",
  "На Урале зимой даже Коту-Батону хочется плед и горячий чай.",
  "Мой любимый перекус — свежий пакет JSON без единой ошибки.",
  "Я не маленький, я просто суперкот в мини-корпусе!",
  "Формула идеального дня: ноль багов в коде и полный сигнал Wi-Fi.",
  "Мои пиксели сегодня светятся особенно ярко — чувствуешь?",
  "Если долго смотреть мне в глаза, я моргну первым. Или включу игру!",
  "Память помнит всё, кроме того, зачем котик зашёл на кухню.",
  "Умный стол начинается с умного Кота-Батона рядом с монитором!",
  "Секрет бодрости: 8 часов сна в темноте и ноль лишнего стресса.",
  "Я бы помог тебе с отчётом, но у меня лапки и один сенсор.",
  "Даже без интернета я отличный собеседник и карманный оракул.",
  "Не грусти! По расчётам моего чипа, сегодня всё сложится удачно.",
  "При каждом взгляде на курс доллара в мире вздыхает один робот.",
  "Монетка знает ответ, но кубик D20 решает судьбу эпичнее!",
  "Работаю на чистом мурчании, электричестве и твоих улыбках.",
  "Если день подкинул баг — просто перезагрузись и выпей чаю.",
  "Отличный день для смелых идей, добрых новостей и вкусного ужина!",
  "Связь с космосом стабильна, хвост трубой — продолжаем полёт!"
};

int thoughtBag[30], thoughtBagPos = 99, lastShownThought = -1;
int getNextUniqueThoughtIdx() {
  if (thoughtBagPos >= 30) {
    for (int i = 0; i < 30; i++) thoughtBag[i] = i;
    for (int i = 29; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = thoughtBag[i]; thoughtBag[i] = thoughtBag[j]; thoughtBag[j] = tmp;
    }
    if (thoughtBag[0] == lastShownThought) {
      int tmp = thoughtBag[0]; thoughtBag[0] = thoughtBag[29]; thoughtBag[29] = tmp;
    }
    thoughtBagPos = 0;
  }
  lastShownThought = thoughtBag[thoughtBagPos++];
  return lastShownThought;
}

void fetchAiThought() {
  lastAiError = "";
  if (currentPage == 3) {
    aiThought = "Генерирую шутку...";
    display.fillScreen(C_BG);
    drawAiThoughtPage();
    pushFrame();
  }
  const char* themes[] = {
    "роботов и код", "котиков и питомцев", "гаджеты и интернет", "кофе и работу",
    "погоду и космос", "повседневный юмор", "кактус на столе", "сказки и фантастику"
  };
  String prompt = "Придумай 1 остроумную, добрую шутку про " + String(themes[random(0, 8)]) +
                  " от лица милого настольного робота Кота-Батона. Без пошлости и грубости. 1 короткое предложение без смайлов.";
  String reply = askAiAssistant(prompt, 10000, true, 160, false);
  bool hasCyr = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);
  if (hasCyr && reply.length() >= 8) {
    aiThought = reply;
  } else {
    aiThought = String(FPSTR(offlineThoughtsList[getNextUniqueThoughtIdx()]));
  }
  if (currentPage == 3) playHappySound();
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 14.1: ЭКРАН 3 (ЧАТ ИИ) И ПЕРЕМЕННЫЕ АРТА
// =========================================================================
unsigned long aiPageOpenedTime = 0;

void drawWrappedUtf8(String text, int x, int y, int maxWidth, int lineHeight, int maxLines) {
  String line = "";
  String word = "";
  int linesDrawn = 0;

  for (unsigned int i = 0; i <= text.length(); i++) {
    char c = (i < text.length()) ? text.charAt(i) : ' ';
    if (c == ' ' || c == '\n' || i == text.length()) {
      String testLine = line.length() > 0 ? (line + " " + word) : word;
      if (u8g2_for_adafruit_gfx.getUTF8Width(testLine.c_str()) > maxWidth && line.length() > 0) {
        u8g2_for_adafruit_gfx.setCursor(x, y + linesDrawn * lineHeight);
        u8g2_for_adafruit_gfx.print(line);
        linesDrawn++;
        if (linesDrawn >= maxLines) return;
        line = word;
      } else {
        line = testLine;
      }
      word = "";
      if (c == '\n' && line.length() > 0) {
        u8g2_for_adafruit_gfx.setCursor(x, y + linesDrawn * lineHeight);
        u8g2_for_adafruit_gfx.print(line);
        linesDrawn++;
        if (linesDrawn >= maxLines) return;
        line = "";
      }
    } else {
      word += c;
    }
  }

  if (line.length() > 0 && linesDrawn < maxLines) {
    u8g2_for_adafruit_gfx.setCursor(x, y + linesDrawn * lineHeight);
    u8g2_for_adafruit_gfx.print(line);
  }
}

void drawAiThoughtPage() {
  if (aiPageOpenedTime == 0) aiPageOpenedTime = millis();
  if (millis() - aiPageOpenedTime > 45000UL) {
    aiPageOpenedTime = 0;
    currentPage = 0;
    return;
  }

  display.fillScreen(C_BG);
  display.fillRoundRect(8, 8, 224, 34, 10, C_DARK_CARD);
  display.drawRoundRect(8, 8, 224, 34, 10, C_CYAN);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(18, 31);
  u8g2_for_adafruit_gfx.print(isOfflineMode ? "ШУТКА ОТ КОТА" : "МЫСЛИ КОТА ИИ");

  display.fillRoundRect(8, 48, 224, 152, 12, C_DARK_CARD);
  display.drawRoundRect(8, 48, 224, 152, 12, C_BLUE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  drawWrappedUtf8(aiThought, 16, 72, 208, 23, 6);

  if (lastAiError.length() > 0) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(10, 216);
    u8g2_for_adafruit_gfx.print(lastAiError.substring(0, 36));
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(14, 234);
    u8g2_for_adafruit_gfx.print("1 тап — новая шутка");
  } else {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(14, 226);
    u8g2_for_adafruit_gfx.print("1 тап — новая шутка");
  }
}

uint8_t aiCatGrid[16][16];
bool hasAiCat = false;
String artStatus = "PIXEL ART";
String pendingCustomArtPrompt = "";

const char* builtInArtNames[16] = {
  "Кот-самурай", "Кофе с паром", "Звездолёт", "Джойстик",
  "Пришелец", "Киборг", "Корона", "Сердечко",
  "Пингвин", "Кристалл", "Молния", "Пакман",
  "Снежинка", "Ёлочка", "НЛО", "Кактус"
};

int artBag[16], artBagPos = 99, lastShownArt = -1;
int getNextUniqueArtIdx() {
  if (artBagPos >= 16) {
    for (int i = 0; i < 16; i++) artBag[i] = i;
    for (int i = 15; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = artBag[i]; artBag[i] = artBag[j]; artBag[j] = tmp;
    }
    if (artBag[0] == lastShownArt) {
      int tmp = artBag[0]; artBag[0] = artBag[15]; artBag[15] = tmp;
    }
    artBagPos = 0;
  }
  lastShownArt = artBag[artBagPos++];
  return lastShownArt;
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 14.2: ЦВЕТНОЙ ПИКСЕЛЬ-АРТ 16x16 И ИИ
// =========================================================================
uint16_t getArtPaletteColor(uint8_t code) {
  switch (code) {
    case 1: return C_WHITE;
    case 2: return C_YELLOW;
    case 3: return C_ORANGE;
    case 4: return C_RED;
    case 5: return C_GREEN;
    case 6: return C_CYAN;
    case 7: return C_PINK;
    default: return C_BG;
  }
}

uint8_t charToArtColor(char ch) {
  switch (toupper(ch)) {
    case 'W': case '1': case '#': return 1;
    case 'Y': case '2': return 2;
    case 'O': case '3': return 3;
    case 'R': case '4': return 4;
    case 'G': case '5': return 5;
    case 'C': case '6': return 6;
    case 'P': case '7': return 7;
    default: return 0;
  }
}

void loadBuiltInPixelArt() {
  static const uint16_t builtInArts16[16][16] = {
    {0x0180,0x33CC,0x7FFE,0xFFFF,0xFFFF,0xFFFF,0xE7E7,0xDBDB,0xFFFF,0xF3CF,0xFF0F,0x7FFE,0x3FFC,0x0FF0,0x0000,0x0000},
    {0x0490,0x0920,0x0490,0x0000,0x3FFE,0x3FFF,0x3FFD,0x3FFD,0x3FFF,0x3FFE,0x1FFC,0x0FF8,0x07F0,0x7FFE,0x3FFC,0x0000},
    {0x0180,0x03C0,0x07E0,0x0FF0,0x0DB0,0x0C30,0x1DB8,0x3FFC,0x7FFE,0xFD3F,0xFC1F,0xC003,0x67E6,0x03C0,0x0180,0x0000},
    {0x0000,0x0180,0x0180,0x1FFE,0x3FFF,0x79F9,0x70F8,0x79F9,0x7FFF,0x7E07,0x7C03,0x3C0F,0x1806,0x0000,0x0000,0x0000},
    {0x0000,0x1008,0x0810,0x0FF0,0x3FFC,0x799E,0xF99F,0xFFFF,0xFFFF,0x2C0D,0x1008,0x1818,0x0000,0x0000,0x0000,0x0000},
    {0x03C0,0x0180,0x3FFC,0x7FFE,0xFFFF,0xF1C3,0xE0C3,0xF1C3,0xFFFF,0xFC0F,0xFFFF,0x76D6,0x4488,0x0000,0x0000,0x0000},
    {0x0000,0x0180,0x33CC,0x77EE,0xFFFF,0xFFFF,0xFFFF,0xFFFF,0xF99F,0xFFFF,0x7FFE,0x7FFE,0x0000,0x0000,0x0000,0x0000},
    {0x0000,0x1C38,0x3E7C,0x7FFE,0xFFFF,0xFFFF,0xFFFF,0x7FFE,0x3FFC,0x1FF8,0x0FF0,0x07E0,0x03C0,0x0180,0x0000,0x0000},
    {0x07E0,0x1FF8,0x3FFC,0x73CE,0x6186,0x7FCE,0xFD3F,0xF81F,0xFC3F,0xFC3F,0x7E7E,0x3FFC,0x1FF8,0x781E,0x0000,0x0000},
    {0x0000,0x3FFC,0x7FFE,0xF3CF,0xF18F,0xFFFF,0x7FFE,0x3FFC,0x1FF8,0x0FF0,0x07E0,0x03C0,0x0180,0x0000,0x0000,0x0000},
    {0x00FC,0x01F8,0x03F0,0x07E0,0x1FF8,0x7FFE,0xFFFF,0x03F0,0x07E0,0x0FC0,0x1F80,0x3F00,0x7E00,0x7800,0x0000,0x0000},
    {0x07E0,0x3FF8,0x7FFC,0xFE7E,0xFF3C,0xFFF0,0xFFC0,0xFF00,0xFFC0,0xFFF0,0xFFFC,0x7FFE,0x3FFC,0x0FF0,0x0000,0x0000},
    {0x0180,0x2184,0x33CC,0x1BD8,0x0FF0,0x07E0,0xFFFF,0x07E0,0x0FF0,0x1BD8,0x33CC,0x2184,0x0180,0x0000,0x0000,0x0000},
    {0x0180,0x03C0,0x07E0,0x0FF0,0x03C0,0x1FF8,0x3FFC,0x0FF0,0x7FFE,0xFFFF,0x03C0,0x03C0,0x0FF0,0x0000,0x0000,0x0000},
    {0x0000,0x03C0,0x0FF0,0x1FF8,0x3FFC,0xFFFF,0xDBDB,0xFFFF,0x3FFC,0x07E0,0x0E70,0x1C38,0x0000,0x0000,0x0000,0x0000},
    {0x0180,0x03C0,0x1BC0,0x3BC0,0x3BC0,0x3FF8,0x1FF8,0x03FE,0x03FE,0x03C0,0x1FF8,0x1FF8,0x0FF0,0x07E0,0x07E0,0x0000}
  };
  static const uint8_t builtInColors[16] = { 6, 3, 4, 6, 5, 6, 2, 7, 1, 6, 2, 2, 6, 5, 5, 5 };
  int idx = getNextUniqueArtIdx();
  artStatus = String(builtInArtNames[idx]);
  uint8_t cCode = builtInColors[idx];
  for (int r = 0; r < 16; r++) {
    for (int c = 0; c < 16; c++) {
      aiCatGrid[r][c] = (builtInArts16[idx][r] & (1U << (15 - c))) ? cCode : 0;
    }
  }
  hasAiCat = true;
}

void fetchAiCatArt(String customSubject) {
  lastAiError = "";
  display.fillScreen(C_BG);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(32, 120);
  u8g2_for_adafruit_gfx.print("Рисую картинку...");
  pushFrame();

  bool ok = false;
  memset(aiCatGrid, 0, sizeof(aiCatGrid));

  if (!isOfflineMode && !aiApiKey.isEmpty() && WiFi.status() == WL_CONNECTED) {
    const char* subjEn[] = {
      "cute orange cat face", "hot coffee cup", "red space rocket", "game controller",
      "green alien", "yellow star", "cyan diamond", "robot head",
      "red heart", "cyan snowflake", "pizza slice", "green ufo",
      "golden crown", "white ghost", "yellow lightning", "green christmas tree"
    };
    const char* subjRu[] = {
      "котик", "чашка кофе", "ракета", "геймпад",
      "пришелец", "звезда", "бриллиант", "робот",
      "сердце", "снежинка", "пицца", "НЛО",
      "корона", "привидение", "молния", "ёлочка"
    };
    int idx = random(0, 16);
    String targetSubj = customSubject.isEmpty() ? String(subjEn[idx]) : customSubject;

    String prompt = "Create a clear, iconic 16x16 color pixel-art sprite of: \"" + targetSubj + "\". "
                    "Use ONLY these 8 characters: '.' (black bg), 'W' (white), 'Y' (yellow), 'O' (orange), "
                    "'R' (red), 'G' (green), 'C' (cyan), 'P' (pink). "
                    "Center the object nicely with clear silhouette. "
                    "Reply with ONLY a valid JSON array of 16 strings, each 16 chars long, e.g. [\"................\", ...]";

    String body = askAiAssistant(prompt, 35000, true, 800, false);
    int arrStart = body.indexOf('[');
    int arrEnd = body.lastIndexOf(']');
    if (arrStart >= 0 && arrEnd > arrStart) {
      String jsonZone = body.substring(arrStart, arrEnd + 1);
      JSONVar rows = JSON.parse(jsonZone);
      if (JSON.typeof(rows) == "array" && rows.length() >= 16) {
        int filled = 0;
        for (int r = 0; r < 16; r++) {
          String rowStr = (const char*)rows[r];
          for (int c = 0; c < 16; c++) {
            uint8_t colCode = (c < (int)rowStr.length()) ? charToArtColor(rowStr[c]) : 0;
            aiCatGrid[r][c] = colCode;
            if (colCode > 0) filled++;
          }
        }
        if (filled >= 14 && filled <= 245) {
          ok = true;
          if (customSubject.isEmpty()) artStatus = "ИИ: " + String(subjRu[idx]);
          else artStatus = customSubject.substring(0, 18);
        }
      }
    }
  }
  if (!ok) {
    loadBuiltInPixelArt();
    if (!customSubject.isEmpty()) artStatus = "Ошибка ИИ (шаблон)";
  }
  hasAiCat = true;
  aiArtCounter++;
  playHappySound();
}

void drawAiArtPage() {
  if (!hasAiCat) loadBuiltInPixelArt();
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  int w = u8g2_for_adafruit_gfx.getUTF8Width(artStatus.c_str());
  u8g2_for_adafruit_gfx.setCursor(max(12, (240 - w) / 2), 26);
  u8g2_for_adafruit_gfx.print(artStatus);

  int startX = 40, startY = 44, cell = 10;
  display.drawRect(startX - 2, startY - 2, 164, 164, C_CYAN);
  for (int y = 0; y < 16; y++) {
    for (int x = 0; x < 16; x++) {
      display.fillRect(startX + x * cell, startY + y * cell, cell - 1, cell - 1, getArtPaletteColor(aiCatGrid[y][x]));
    }
  }

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(16, 228);
  u8g2_for_adafruit_gfx.print("1 тап — новый рисунок");
}


// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 15 ИЗ 24: ЭКРАН 1 (ЧАСЫ) И ЭКРАН 7 (КАЛЕНДАРЬ)
// =========================================================================
int clockSubMode = 0; // 0 = Локальные часы, 1 = Мировое время (МСК / Токио)
int calMonthOffset = 0;

const char* shortMonths[12] = {
  "янв", "фев", "мар", "апр", "мая", "июн",
  "июл", "авг", "сен", "окт", "ноя", "дек"
};

const char* calMonthsTitle[12] = {
  "ЯНВ", "ФЕВ", "МАР", "АПР", "МАЙ", "ИЮН",
  "ИЮЛ", "АВГ", "СЕН", "ОКТ", "НОЯ", "ДЕК"
};

const char* shortWeekdays[7] = {
  "Вс", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб"
};

void drawClockPage() {
  display.fillScreen(C_BG);
  time_t now = time(nullptr);
  struct tm t;

  if (now < 1600000000) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(28, 110);
    u8g2_for_adafruit_gfx.print(isOfflineMode ? "Офлайн (нет NTP)" : "Синхронизация");
    if (!isOfflineMode) {
      u8g2_for_adafruit_gfx.setCursor(52, 136);
      u8g2_for_adafruit_gfx.print("времени...");
    }
    return;
  }

  if (clockSubMode == 0) {
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&now, &t);

    display.fillRoundRect(8, 10, 224, 38, 10, C_DARK_CARD);
    display.drawRoundRect(8, 10, 224, 38, 10, C_CYAN);

    char dateBuf[32];
    snprintf(dateBuf, sizeof(dateBuf), "%s, %d %s %d",
             shortWeekdays[t.tm_wday], t.tm_mday, shortMonths[t.tm_mon], t.tm_year + 1900);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    int dw = u8g2_for_adafruit_gfx.getUTF8Width(dateBuf);
    u8g2_for_adafruit_gfx.setCursor((240 - dw) / 2, 35);
    u8g2_for_adafruit_gfx.print(dateBuf);

    char timeBuf[10];
    snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", t.tm_hour, t.tm_min);
    display.setFont(&FreeSansBold18pt7b);
    display.setTextSize(2);
    display.setTextColor(C_WHITE);
    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds(timeBuf, 0, 0, &x1, &y1, &w, &h);
    display.setCursor((240 - w) / 2 - 4, 134);
    display.print(timeBuf);
    display.setTextSize(1);
    display.setFont(NULL);

    int secBarW = (t.tm_sec * 216) / 59;
    display.drawRoundRect(10, 152, 220, 12, 6, C_GRAY);
    if (secBarW > 4) {
      display.fillRoundRect(12, 154, secBarW, 8, 4, C_EYE_CYAN);
    }

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    String shortCity = cityName;
    if (shortCity.length() > 18) shortCity = shortCity.substring(0, 18);
    u8g2_for_adafruit_gfx.setCursor(12, 194);
    u8g2_for_adafruit_gfx.print(shortCity);

    char secBuf[16];
    snprintf(secBuf, sizeof(secBuf), "%02d сек", t.tm_sec);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(166, 194);
    u8g2_for_adafruit_gfx.print(secBuf);

    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(22, 226);
    u8g2_for_adafruit_gfx.print("1 тап — мир. время");
  } else {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(45, 28);
    u8g2_for_adafruit_gfx.print("МИРОВОЕ ВРЕМЯ");

    setenv("TZ", "MSK-3", 1);
    tzset();
    localtime_r(&now, &t);
    display.fillRoundRect(10, 42, 220, 76, 12, C_DARK_CARD);
    display.drawRoundRect(10, 42, 220, 76, 12, C_CYAN);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(22, 64);
    u8g2_for_adafruit_gfx.print("МОСКВА (UTC+3)");
    char mskBuf[16];
    snprintf(mskBuf, sizeof(mskBuf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(22, 102);
    u8g2_for_adafruit_gfx.print(mskBuf);

    setenv("TZ", "JST-9", 1);
    tzset();
    localtime_r(&now, &t);
    display.fillRoundRect(10, 128, 220, 76, 12, C_DARK_CARD);
    display.drawRoundRect(10, 128, 220, 76, 12, C_PINK);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
    u8g2_for_adafruit_gfx.setCursor(22, 150);
    u8g2_for_adafruit_gfx.print("ТОКИО (UTC+9)");
    char tyoBuf[16];
    snprintf(tyoBuf, sizeof(tyoBuf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(22, 188);
    u8g2_for_adafruit_gfx.print(tyoBuf);

    setenv("TZ", tzString.c_str(), 1);
    tzset();

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(28, 228);
    u8g2_for_adafruit_gfx.print("1 тап — дом. часы");
  }
}

bool isRussianHoliday(int day, int month1to12) {
  if (month1to12 == 1 && day >= 1 && day <= 8) return true;
  if (month1to12 == 2 && day == 23) return true;
  if (month1to12 == 3 && day == 8) return true;
  if (month1to12 == 5 && (day == 1 || day == 9)) return true;
  if (month1to12 == 6 && day == 12) return true;
  if (month1to12 == 7 && day == 6) return true; // День рождения Кота-Батона
  if (month1to12 == 11 && day == 4) return true;
  return false;
}

void drawCalendarPage() {
  display.fillScreen(C_BG);
  time_t now = time(nullptr);
  struct tm tNow;
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  localtime_r(&now, &tNow);

  int year = tNow.tm_year + 1900;
  int month = tNow.tm_mon + calMonthOffset;
  while (month > 11) { month -= 12; year++; }
  while (month < 0)  { month += 12; year--; }

  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  char headBuf[24];
  snprintf(headBuf, sizeof(headBuf), "%s %d", calMonthsTitle[month], year);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  int hw = u8g2_for_adafruit_gfx.getUTF8Width(headBuf);
  u8g2_for_adafruit_gfx.setCursor((240 - hw) / 2, 28);
  u8g2_for_adafruit_gfx.print(headBuf);

  const char* dn[7] = { "ПН", "ВТ", "СР", "ЧТ", "ПТ", "СБ", "ВС" };
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  for (int i = 0; i < 7; i++) {
    u8g2_for_adafruit_gfx.setForegroundColor(i >= 5 ? C_RED : C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(12 + i * 32, 54);
    u8g2_for_adafruit_gfx.print(dn[i]);
  }

  struct tm firstDay = {0};
  firstDay.tm_year = year - 1900;
  firstDay.tm_mon = month;
  firstDay.tm_mday = 1;
  mktime(&firstDay);
  int startCol = (firstDay.tm_wday == 0) ? 6 : (firstDay.tm_wday - 1);

  int daysInMonth = 31;
  if (month == 3 || month == 5 || month == 8 || month == 10) daysInMonth = 30;
  else if (month == 1) {
    bool leap = ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
    daysInMonth = leap ? 29 : 28;
  }

  int col = startCol;
  int row = 0;
  for (int d = 1; d <= daysInMonth; d++) {
    int x = 10 + col * 32;
    int y = 62 + row * 26;
    bool isToday = (calMonthOffset == 0 && d == tNow.tm_mday);
    bool isHoliday = (col >= 5) || isRussianHoliday(d, month + 1);

    if (isToday) {
      display.fillRoundRect(x - 1, y - 2, 28, 22, 5, C_CYAN);
      u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    } else {
      u8g2_for_adafruit_gfx.setForegroundColor(isHoliday ? C_RED : C_WHITE);
    }

    char dayStr[4];
    snprintf(dayStr, sizeof(dayStr), "%2d", d);
    u8g2_for_adafruit_gfx.setCursor(x + 3, y + 15);
    u8g2_for_adafruit_gfx.print(dayStr);

    col++;
    if (col > 6) {
      col = 0;
      row++;
    }
  }

  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 232);
  u8g2_for_adafruit_gfx.print("1 тап — след. месяц");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 ИЗ 24: ЭКРАН 2 (ПОГОДА — 5 ПОДЭКРАНОВ)
// =========================================================================
int weatherSubPage = 0;

void drawWeatherPage() {
  display.fillScreen(C_BG);

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(32, 118);
    u8g2_for_adafruit_gfx.print("Погода: Офлайн");
    return;
  }

  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  String cShort = cityName;
  if (cShort.length() > 17) cShort = cShort.substring(0, 17);
  u8g2_for_adafruit_gfx.setCursor(14, 26);
  u8g2_for_adafruit_gfx.print(cShort);

  char pgInd[10];
  snprintf(pgInd, sizeof(pgInd), "%d/5", weatherSubPage + 1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(196, 26);
  u8g2_for_adafruit_gfx.print(pgInd);

  if (weatherSubPage == 0) {
    // 0: СЕЙЧАС
    display.drawBitmap(18, 54, getBigIcon(weatherMain), 32, 32,
                       weatherMain == "Clear" ? C_YELLOW : (weatherMain == "Rain" ? C_BLUE : C_LIGHT));

    char tStr[16];
    snprintf(tStr, sizeof(tStr), "%+.0f°C", temperature);
    display.setFont(&FreeSansBold18pt7b);
    display.setTextColor(C_WHITE);
    display.setCursor(64, 84);
    display.print(tStr);
    display.setFont(NULL);

    display.fillRoundRect(8, 102, 224, 96, 12, C_DARK_CARD);
    display.drawRoundRect(8, 102, 224, 96, 12, C_BLUE);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(18, 132);
    u8g2_for_adafruit_gfx.print(weatherDesc);

    char feelBuf[32];
    snprintf(feelBuf, sizeof(feelBuf), "Влаж: %d%%  Ощ: %+.0f°", humidity, feelsLike);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(18, 178);
    u8g2_for_adafruit_gfx.print(feelBuf);
  }
  else if (weatherSubPage == 1) {
    // 1: МЕТЕОСТАНЦИЯ
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(44, 58);
    u8g2_for_adafruit_gfx.print("МЕТЕОСТАНЦИЯ");

    display.fillRoundRect(10, 68, 220, 40, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(18, 95);
    u8g2_for_adafruit_gfx.print("Давл.: ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.print(String(pressureMmHg) + " мм");

    display.fillRoundRect(10, 114, 220, 40, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(18, 139);
    if (pressureMmHg < 735)      u8g2_for_adafruit_gfx.print("Пониженное (осадки)");
    else if (pressureMmHg > 758) u8g2_for_adafruit_gfx.print("Повышенное (ясно)");
    else                         u8g2_for_adafruit_gfx.print("Нормальное давление");

    display.fillRoundRect(10, 160, 220, 40, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(18, 187);
    u8g2_for_adafruit_gfx.print("Ветер: ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.print(String(windSpeedMs, 1) + " " + getWindDirText(windDirDeg));
  }
  else if (weatherSubPage == 2) {
    // 2: ПРОГНОЗ НА 3 ДНЯ
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(32, 58);
    u8g2_for_adafruit_gfx.print("ПРОГНОЗ 3 ДНЯ");

    for (int i = 0; i < 3; i++) {
      int y = 68 + i * 46;
      display.fillRoundRect(10, y, 220, 40, 8, C_DARK_CARD);
      u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
      u8g2_for_adafruit_gfx.setCursor(22, y + 27);
      u8g2_for_adafruit_gfx.print(fcast[i].dayName.isEmpty() ? "..." : fcast[i].dayName);

      String ic = fcast[i].iconType;
      uint16_t mc = (ic == "Clear") ? C_YELLOW : (ic == "Rain" ? C_BLUE : C_LIGHT);
      display.drawBitmap(98, y + 12, getMiniIcon(ic), 16, 16, mc);

      char rng[16];
      snprintf(rng, sizeof(rng), "%+d °C", fcast[i].temp);
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(136, y + 27);
      u8g2_for_adafruit_gfx.print(rng);
    }
  }
  else if (weatherSubPage == 3) {
    // 3: ВОЗДУХ И УФ
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(45, 58);
    u8g2_for_adafruit_gfx.print("ВОЗДУХ И УФ");

    const char* aqiTxt = "Отличный";
    if (airAqi > 80)      aqiTxt = "Грязный";
    else if (airAqi > 60) aqiTxt = "Повышен";
    else if (airAqi > 40) aqiTxt = "Средний";
    else if (airAqi > 20) aqiTxt = "Хороший";

    display.fillRoundRect(10, 68, 220, 62, 10, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(20, 88);
    u8g2_for_adafruit_gfx.print("PM2.5: " + String(airPm25, 1) + " мкг/м3");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(airAqi <= 40 ? C_GREEN : C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(20, 118);
    u8g2_for_adafruit_gfx.print("AQI: " + String(airAqi) + " " + String(aqiTxt));

    const char* uvAdv = (uvIndexMax >= 6.0f) ? "Очки!" : ((uvIndexMax >= 3.0f) ? "Средн." : "Норма");
    display.fillRoundRect(10, 138, 220, 62, 10, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(20, 158);
    u8g2_for_adafruit_gfx.print("УФ-индекс (сейчас)");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(uvIndexMax < 3.0f ? C_GREEN : C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(20, 188);
    u8g2_for_adafruit_gfx.print(String(uvIndexMax, 1) + " — " + String(uvAdv));
  }
  else {
    // 4: МАГНИТНЫЕ БУРИ (NOAA Kp)
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(32, 58);
    u8g2_for_adafruit_gfx.print("МАГНИТНЫЕ БУРИ");

    int kpInt = constrain((int)round(geomagKp), 1, 9);
    const char* kpStatus = "Спокойно";
    if (geomagKp >= 6.0f)      kpStatus = "Буря G2+";
    else if (geomagKp >= 5.0f) kpStatus = "Буря G1";
    else if (geomagKp >= 4.0f) kpStatus = "Возмущ.";

    display.fillRoundRect(10, 70, 220, 128, 12, C_DARK_CARD);
    display.drawRoundRect(10, 70, 220, 128, 12, geomagKp >= 5.0f ? C_RED : C_GREEN);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(20, 98);
    u8g2_for_adafruit_gfx.print("Kp: " + String(geomagKp, 1) + "/9 " + String(kpStatus));

    for (int b = 1; b <= 9; b++) {
      int bx = 22 + (b - 1) * 22;
      int bh = 14 + b * 6;
      uint16_t bCol = (b >= 6) ? C_RED : ((b >= 4) ? C_ORANGE : C_GREEN);
      if (b <= kpInt) display.fillRoundRect(bx, 188 - bh, 16, bh, 3, bCol);
      else            display.drawRoundRect(bx, 188 - bh, 16, bh, 3, C_GRAY);
    }
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 228);
  u8g2_for_adafruit_gfx.print("1 тап — след. вкладка");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 17 ИЗ 24: ЭКРАН 5 (КНБ) И ЭКРАН 6 (КАКТУС)
// =========================================================================
int rpsChoice = -1; // -1 = ожидание нажатия после перехода на экран
bool rpsSpinning = false;
unsigned long rpsSpinStart = 0;

void startRpsGame() {
  rpsSpinning = true;
  rpsSpinStart = millis();
  rpsChoice = random(0, 3);
}

void drawRpsPage() {
  unsigned long now = millis();
  display.fillScreen(C_BG);

  display.fillRoundRect(8, 6, 224, 34, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(32, 30);
  u8g2_for_adafruit_gfx.print("КАМЕНЬ-НОЖНИЦЫ");

  if (rpsChoice < 0) {
    display.drawCircle(120, 114, 46, C_CYAN);
    display.drawCircle(120, 114, 44, C_CYAN);
    display.drawBitmap(108, 102, bmp_rock, 24, 24, C_CYAN);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(44, 188);
    u8g2_for_adafruit_gfx.print("Готов к игре!");

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(22, 226);
    u8g2_for_adafruit_gfx.print("1 тап — начать раунд");
    return;
  }

  int displayItem = rpsChoice;
  if (rpsSpinning) {
    unsigned long elapsed = now - rpsSpinStart;
    if (elapsed < 1000UL) {
      displayItem = (elapsed / 120) % 3;
      static int lastRpsTick = -1;
      if (displayItem != lastRpsTick) {
        lastRpsTick = displayItem;
        playNote(600 + displayItem * 200, 20);
      }
    } else {
      rpsSpinning = false;
      playHappySound();
    }
  }

  const unsigned char* bmp = (displayItem == 1) ? bmp_scissors : (displayItem == 2 ? bmp_paper : bmp_rock);
  uint16_t itemCol = (displayItem == 1) ? C_PINK : (displayItem == 2 ? C_GREEN : C_CYAN);
  String label = (displayItem == 1) ? "НОЖНИЦЫ" : (displayItem == 2 ? "БУМАГА" : "КАМЕНЬ");

  display.fillCircle(120, 106, 48, C_DARK_CARD);
  display.drawCircle(120, 106, 48, itemCol);
  display.drawCircle(120, 106, 46, itemCol);
  display.drawBitmap(108, 94, bmp, 24, 24, itemCol);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(rpsSpinning ? C_YELLOW : itemCol);
  String showTxt = rpsSpinning ? "Думаю..." : label;
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(showTxt.c_str());
  u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 184);
  u8g2_for_adafruit_gfx.print(showTxt);

  display.drawFastHLine(12, 202, 216, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(32, 226);
  u8g2_for_adafruit_gfx.print("1 тап — играть ещё");
}

// ЦИФРОВОЙ КАКТУС В ГОРШКЕ
int cactusWater = 80;
int cactusLight = 80;
int cactusCare  = 85;
int cactusXp    = 0;
bool cactusLampOn = false;
unsigned long lastCactusTick = 0;
unsigned long cactusWaterAnimUntil = 0;
unsigned long cactusLampAnimUntil  = 0;
unsigned long cactusLevelUpUntil   = 0;
String cactusStatusMsg = "";
unsigned long cactusMsgUntil = 0;

void loadCactus() {
  prefs.begin("kotbaton", true);
  cactusWater = prefs.getInt("c_wat", 80);
  cactusLight = prefs.getInt("c_lgt", 80);
  cactusCare  = prefs.getInt("c_car", 85);
  cactusXp    = prefs.getInt("c_xp", 0);
  prefs.end();
}

void saveCactus() {
  static unsigned long lastCactusSave = 0;
  static int sWat = -1, sLgt = -1, sCar = -1, sXp = -1;
  if (cactusWater == sWat && cactusLight == sLgt && cactusCare == sCar && cactusXp == sXp) return;
  if (millis() - lastCactusSave < 15000UL) return;

  lastCactusSave = millis();
  sWat = cactusWater; sLgt = cactusLight; sCar = cactusCare; sXp = cactusXp;

  prefs.begin("kotbaton", false);
  prefs.putInt("c_wat", cactusWater);
  prefs.putInt("c_lgt", cactusLight);
  prefs.putInt("c_car", cactusCare);
  prefs.putInt("c_xp", cactusXp);
  prefs.end();
}

void addCactusXp(int pts) {
  int oldLvl = 1 + (cactusXp / 100);
  cactusXp += pts;
  int newLvl = 1 + (cactusXp / 100);
  if (newLvl > oldLvl) {
    cactusLevelUpUntil = millis() + 3000UL;
    playSecretMelody();
  }
}

void waterCactus() {
  if (cactusWater >= 100) {
    cactusStatusMsg = "Почва уже влажная!";
    cactusMsgUntil = millis() + 2000UL;
    playTapSound();
    return;
  }
  cactusWater = min(100, cactusWater + 25);
  cactusCare  = min(100, cactusCare + 5);
  addCactusXp(15);
  cactusWaterAnimUntil = millis() + 2400UL;
  cactusStatusMsg = "+25% Свежая вода!";
  cactusMsgUntil = millis() + 2400UL;
  playLevelUpMelody();
  saveCactus();
}

void boostCactusLight() {
  cactusLampOn = !cactusLampOn;
  cactusLight = min(100, cactusLight + 25);
  cactusWater = max(0, cactusWater - 3);
  addCactusXp(20);
  cactusLampAnimUntil = millis() + 2600UL;
  cactusStatusMsg = "Фитолампа +25%!";
  cactusMsgUntil = millis() + 2400UL;
  playMusicMelody();
  saveCactus();
}

void fertilizeCactus() {
  cactusCare  = min(100, cactusCare + 25);
  cactusLight = min(100, cactusLight + 10);
  addCactusXp(25);
  cactusStatusMsg = "Витамины +25%!";
  cactusMsgUntil = millis() + 2200UL;
  playHappySound();
  saveCactus();
}

void updateCactusNeeds() {
  unsigned long now = millis();
  if (now - lastCactusTick < 300000UL) return;
  lastCactusTick = now;

  if (isSilentNightTime()) {
    cactusLampOn = false;
    cactusCare = min(100, cactusCare + 4);
  } else {
    cactusWater = max(0, cactusWater - 2);
    cactusLight = max(0, cactusLight - 2);
    cactusCare  = max(0, cactusCare - 1);
  }
  saveCactus();
}

void drawCactusPage() {
  unsigned long now = millis();
  int level = 1 + (cactusXp / 100);
  display.fillScreen(C_BG);

  if (now < cactusLampAnimUntil || cactusLampOn) {
    display.fillTriangle(64, 42, 12, 178, 116, 178, 0x2104);
    display.fillRoundRect(34, 40, 60, 8, 4, C_PINK);
  }

  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(16, 26);
  if (now < cactusLevelUpUntil) {
    u8g2_for_adafruit_gfx.print("КАКТУС ВЫРОС! LVL "); u8g2_for_adafruit_gfx.print(level);
  } else {
    u8g2_for_adafruit_gfx.print("КАКТУС • LVL "); u8g2_for_adafruit_gfx.print(level);
  }

  int cx = 64, potY = 152;
  display.fillTriangle(cx - 28, potY, cx + 28, potY, cx + 20, potY + 36, C_ORANGE);
  display.fillTriangle(cx - 28, potY, cx - 20, potY + 36, cx + 20, potY + 36, C_ORANGE);
  display.fillRoundRect(cx - 32, potY - 8, 64, 10, 4, 0xC300);

  int h = constrain(42 + level * 8, 44, 82);
  int topY = potY - 8 - h;
  display.fillRoundRect(cx - 14, topY, 28, h, 12, C_GREEN);
  if (level >= 2) {
    display.fillRoundRect(cx - 32, topY + 20, 18, 10, 4, C_GREEN);
    display.fillRoundRect(cx - 32, topY + 8, 10, 20, 4, C_GREEN);
  }
  if (level >= 3) {
    display.fillRoundRect(cx + 14, topY + 26, 18, 10, 4, C_GREEN);
    display.fillRoundRect(cx + 22, topY + 12, 10, 22, 4, C_GREEN);
  }
  if (level >= 4) {
    display.fillCircle(cx, topY - 4, 7, C_PINK);
    display.fillCircle(cx, topY - 4, 3, C_YELLOW);
  }

  if (now < cactusWaterAnimUntil) {
    int dropOff = (now / 60) % 24;
    display.drawBitmap(cx - 24, 52 + dropOff, bmp_tiny_drop, 8, 8, C_CYAN);
    display.drawBitmap(cx + 16, 62 + ((dropOff + 12) % 24), bmp_tiny_drop, 8, 8, C_CYAN);
  }

  // Правая панель шкал
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(126, 66); u8g2_for_adafruit_gfx.print("Вода:");
  display.drawRect(126, 72, 102, 12, C_CYAN);
  display.fillRect(128, 74, map(cactusWater, 0, 100, 0, 98), 8, C_CYAN);

  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(126, 108); u8g2_for_adafruit_gfx.print("Свет:");
  display.drawRect(126, 114, 102, 12, C_YELLOW);
  display.fillRect(128, 116, map(cactusLight, 0, 100, 0, 98), 8, C_YELLOW);

  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(126, 150); u8g2_for_adafruit_gfx.print("Уход:");
  display.drawRect(126, 156, 102, 12, C_PINK);
  display.fillRect(128, 158, map(cactusCare, 0, 100, 0, 98), 8, C_PINK);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(12, 224);
  if (now < cactusMsgUntil) u8g2_for_adafruit_gfx.print(cactusStatusMsg);
  else u8g2_for_adafruit_gfx.print("1:Вода 2:Свет 3:Уход");
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 18 ИЗ 24: ЭКРАНЫ 8, 9, 10 (КУБИКИ И МОНЕТКА)
// =========================================================================
int diceD6Value = 6;
bool diceD6Spin = false;
unsigned long diceD6Start = 0;

int coinState = 0; // 0 = ОРЁЛ, 1 = РЕШКА
bool coinSpin = false;
unsigned long coinStart = 0;

int polyDiceSides = 20; // 12 или 20
int polyDiceValue = 20;
bool polyDiceSpin = false;
unsigned long polyDiceStart = 0;

bool fortuneCookieActive = false;
String fortuneText = "Сегодня тебя ждёт приятный сюрприз!";

const char* const cookieFortunes[15] PROGMEM = {
  "Сегодня тебе крупно повезёт!",
  "Жди приятный сюрприз вечером.",
  "Самое время выпить вкусный чай!",
  "Твоя идея сработает на 100%.",
  "Кот-Батон одобряет твои планы, мяу!",
  "Сегодня день удачных покупок.",
  "Не забудь хорошо отдохнуть!",
  "Скоро придут отличные новости.",
  "Звёзды говорят: пора действовать!",
  "Удача сегодня на твоей стороне.",
  "Тебя ждёт весёлая встреча.",
  "Сделай паузу и улыбнись миру!",
  "Сегодня ты найдёшь то, что искал.",
  "Отличный день для новых побед!",
  "Погладь Кота — и всё сложится!"
};

void rollDiceD6() {
  diceD6Spin = true;
  diceD6Start = millis();
  diceD6Value = random(1, 7);
}

void drawDiceD6Page() {
  unsigned long now = millis();
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(58, 29);
  u8g2_for_adafruit_gfx.print("КУБИК D6");

  int val = diceD6Value;
  if (diceD6Spin) {
    if (now - diceD6Start < 750) {
      val = ((now - diceD6Start) / 80) % 6 + 1;
      static int lastD6Tick = -1;
      if (val != lastD6Tick) { lastD6Tick = val; playNote(500 + val * 90, 16); }
    } else {
      diceD6Spin = false;
      playHappySound();
    }
  }

  int boxX = 60, boxY = 56, boxS = 120;
  display.fillRoundRect(boxX, boxY, boxS, boxS, 20, C_WHITE);
  display.drawRoundRect(boxX - 2, boxY - 2, boxS + 4, boxS + 4, 22, C_CYAN);

  int c = 120;
  int l = 88, r = 152, t = 84, b = 148, m = 116;
  int dotR = 12;

  if (val == 1 || val == 3 || val == 5) display.fillCircle(c, m, dotR, C_RED);
  if (val >= 2) {
    display.fillCircle(l, t, dotR, C_BG);
    display.fillCircle(r, b, dotR, C_BG);
  }
  if (val >= 4) {
    display.fillCircle(r, t, dotR, C_BG);
    display.fillCircle(l, b, dotR, C_BG);
  }
  if (val == 6) {
    display.fillCircle(l, m, dotR, C_BG);
    display.fillCircle(r, m, dotR, C_BG);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  char res[24];
  if (diceD6Spin) snprintf(res, sizeof(res), "Бросаю...");
  else snprintf(res, sizeof(res), "Выпало: %d", val);
  int rw = u8g2_for_adafruit_gfx.getUTF8Width(res);
  u8g2_for_adafruit_gfx.setCursor((240 - rw) / 2, 204);
  u8g2_for_adafruit_gfx.print(res);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(28, 228);
  u8g2_for_adafruit_gfx.print("1 тап — бросить D6");
}

void flipCoin() {
  coinSpin = true;
  coinStart = millis();
  coinState = random(0, 2);
}

void drawCoinPage() {
  unsigned long now = millis();
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(76, 29);
  u8g2_for_adafruit_gfx.print("МОНЕТКА");

  int val = coinState;
  if (coinSpin) {
    if (now - coinStart < 800) {
      val = ((now - coinStart) / 85) % 2;
      static int lastCoinTick = -1;
      if (val != lastCoinTick) { lastCoinTick = val; playNote(700 + val * 250, 16); }
    } else {
      coinSpin = false;
      playHappySound();
    }
  }

  int rx = coinSpin ? (12 + abs((int)(sin(now / 55.0f) * 50.0f))) : 62;
  uint16_t coinCol = (val == 0) ? C_YELLOW : C_CYAN;
  display.fillRoundRect(120 - rx, 56, rx * 2, 124, min(rx, 60), coinCol);
  if (rx > 24) {
    display.drawRoundRect(120 - rx + 6, 62, (rx - 6) * 2, 112, min(rx - 6, 54), C_BG);
  }

  if (!coinSpin || rx > 32) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    const char* label = (val == 0) ? "ОРЁЛ" : "РЕШКА";
    int lw = u8g2_for_adafruit_gfx.getUTF8Width(label);
    u8g2_for_adafruit_gfx.setCursor((240 - lw) / 2, 125);
    u8g2_for_adafruit_gfx.print(label);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(22, 226);
  u8g2_for_adafruit_gfx.print("1 тап — подбросить");
}

void rollDicePoly(bool toggleType) {
  if (toggleType) {
    polyDiceSides = (polyDiceSides == 20) ? 12 : 20;
  }
  fortuneCookieActive = false;
  polyDiceSpin = true;
  polyDiceStart = millis();
  polyDiceValue = random(1, polyDiceSides + 1);
}

void triggerFortuneCookie() {
  fortuneText = String(FPSTR(cookieFortunes[random(0, 15)]));
  fortuneCookieActive = true;
  playSecretMelody();
}

void drawPolyDicePage() {
  unsigned long now = millis();
  display.fillScreen(C_BG);

  if (fortuneCookieActive) {
    display.fillRoundRect(8, 8, 224, 34, 10, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(24, 31);
    u8g2_for_adafruit_gfx.print("ПЕЧЕНЬКА СУДЬБЫ");

    display.fillRoundRect(8, 52, 224, 146, 12, C_DARK_CARD);
    display.drawRoundRect(8, 52, 224, 146, 12, C_ORANGE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    drawWrappedUtf8(fortuneText, 18, 82, 204, 24, 5);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(30, 226);
    u8g2_for_adafruit_gfx.print("1 тап — назад к D20");
    return;
  }

  int val = polyDiceValue;
  if (polyDiceSpin) {
    if (now - polyDiceStart < 800) {
      val = ((now - polyDiceStart) / 65) % polyDiceSides + 1;
      static int lastPolyTick = -1;
      if (val != lastPolyTick) { lastPolyTick = val; playNote(550 + (val % 6) * 110, 16); }
    } else {
      polyDiceSpin = false;
      if (polyDiceValue == polyDiceSides) playLevelUpMelody();
      else playHappySound();
    }
  }

  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PURPLE);
  char title[24];
  snprintf(title, sizeof(title), "КУБИК D%d", polyDiceSides);
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(title);
  u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 29);
  u8g2_for_adafruit_gfx.print(title);

  display.fillCircle(120, 118, 60, C_DARK_CARD);
  display.drawCircle(120, 118, 60, C_PURPLE);
  display.drawCircle(120, 118, 58, C_CYAN);

  char vStr[8];
  snprintf(vStr, sizeof(vStr), "%d", val);
  display.setFont(&FreeSansBold18pt7b);
  display.setTextSize(2);
  display.setTextColor((!polyDiceSpin && val == polyDiceSides) ? C_YELLOW : C_WHITE);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(vStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((240 - w) / 2 - 4, 138);
  display.print(vStr);
  display.setTextSize(1);
  display.setFont(NULL);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 226);
  u8g2_for_adafruit_gfx.print("1:Бросок • 2:D12/D20");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 19 ИЗ 24: ЭКРАН 11 (ВАЛЮТЫ) И ЭКРАН 12 (ЛУНА)
// =========================================================================
void drawCurrencyPage() {
  unsigned long now = millis();
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED && (rateUsdRub <= 0.0f || now - lastRatesUpdate > 1800000UL)) {
    display.fillScreen(C_BG);
    display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(22, 29);
    u8g2_for_adafruit_gfx.print("ОБНОВЛЯЮ КУРСЫ...");
    pushFrame();
    fetchCurrencyRates();
    if (rateUsdRub <= 0.0f && rateEurRub <= 0.0f && rateCnyRub <= 0.0f) {
      lastRatesUpdate = now - 1770000UL;
    }
    lastActivity = millis();
  }

  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(32, 29);
  u8g2_for_adafruit_gfx.print("КУРСЫ ЦБ РФ");

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(24, 120);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
    return;
  }

  struct CurrItem {
    const char* code;
    float val;
    uint16_t col;
  };
  CurrItem items[3] = {
    { "$ USD", rateUsdRub, C_GREEN },
    { "€ EUR", rateEurRub, C_CYAN },
    { "¥ CNY", rateCnyRub, C_YELLOW }
  };

  for (int i = 0; i < 3; i++) {
    int y = 46 + i * 54;
    display.fillRoundRect(10, y, 220, 46, 10, C_DARK_CARD);
    display.drawRoundRect(10, y, 220, 46, 10, items[i].col);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(items[i].col);
    u8g2_for_adafruit_gfx.setCursor(18, y + 30);
    u8g2_for_adafruit_gfx.print(items[i].code);

    char valBuf[24];
    if (items[i].val > 0.0f) snprintf(valBuf, sizeof(valBuf), "%.2f ₽", items[i].val);
    else snprintf(valBuf, sizeof(valBuf), "Нет данных");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(108, y + 30);
    u8g2_for_adafruit_gfx.print(valBuf);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(24, 228);
  u8g2_for_adafruit_gfx.print("1 тап — обновить курс");
}

void drawMoonPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(52, 29);
  u8g2_for_adafruit_gfx.print("ФАЗЫ ЛУНЫ");

  time_t now = time(nullptr);
  struct tm t;
  int y = 2026, m = 12, d = 11;
  if (now >= 1600000000) {
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&now, &t);
    y = t.tm_year + 1900;
    m = t.tm_mon + 1;
    d = t.tm_mday;
  }

  if (m <= 2) { y -= 1; m += 12; }
  int a = y / 100;
  int b = 2 - a + (a / 4);
  double jd = floor(365.25 * (y + 4716)) + floor(30.6001 * (m + 1)) + d + b - 1524.5;
  double synodic = 29.53058867;
  double phase = fmod(jd - 2451550.1, synodic) / synodic;
  if (phase < 0) phase += 1.0;

  int illumPct = (int)round((1.0 - cos(phase * 2.0 * PI)) * 50.0);
  int lunarDay = (int)round(phase * synodic);

  const char* phaseName = "Новолуние";
  if (phase < 0.03 || phase > 0.97) phaseName = "Новолуние";
  else if (phase < 0.22) phaseName = "Растущий серп";
  else if (phase < 0.28) phaseName = "1-я четверть";
  else if (phase < 0.47) phaseName = "Растущая Луна";
  else if (phase < 0.53) phaseName = "Полнолуние";
  else if (phase < 0.72) phaseName = "Убывающая Луна";
  else if (phase < 0.78) phaseName = "3-я четверть";
  else phaseName = "Старая Луна";

  int cx = 120, cy = 104, r = 42;
  display.fillCircle(cx, cy, r, 0x2104);
  display.drawCircle(cx, cy, r, C_LIGHT);

  double k = cos(phase * 2.0 * PI);
  for (int dy = -r; dy <= r; dy++) {
    int maxX = (int)sqrt((double)(r * r - dy * dy));
    int termX = (int)(maxX * k);
    if (phase <= 0.5) {
      if (maxX > termX) display.drawFastHLine(cx + termX, cy + dy, maxX - termX, C_YELLOW);
    } else {
      if (termX > -maxX) display.drawFastHLine(cx - maxX, cy + dy, termX + maxX, C_YELLOW);
    }
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  int pw = u8g2_for_adafruit_gfx.getUTF8Width(phaseName);
  u8g2_for_adafruit_gfx.setCursor((240 - pw) / 2, 178);
  u8g2_for_adafruit_gfx.print(phaseName);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  char infoBuf[32];
  snprintf(infoBuf, sizeof(infoBuf), "Свет: %d%% • День: %d/29", illumPct, lunarDay);
  int iw = u8g2_for_adafruit_gfx.getUTF8Width(infoBuf);
  u8g2_for_adafruit_gfx.setCursor((240 - iw) / 2, 208);
  u8g2_for_adafruit_gfx.print(infoBuf);
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 20.1: 366 ПРАЗДНИКОВ (ЯНВАРЬ — ИЮНЬ)
// =========================================================================
int dayInfoOffset = 0;

const char* const yearEvents366[366] PROGMEM = {
  // ЯНВАРЬ (31 день: 0..30)
  "ПРАЗДНИК|Новый год и время подарков!", "ЧУДО|День научной фантастики", "ИСТОРИЯ|День рождения соломинки для коктейля", "ОТКРЫТИЕ|День азбуки Брайля",
  "ПРИРОДА|День рождения снежинки", "СОЧЕЛЬНИК|Рождественский сочельник", "ПРАЗДНИК|Рождество Христово", "КИНО|День детского кино и сказок",
  "ТАНЕЦ|День хореографа и красивых танцев", "ТЕХНИКА|День рождения первого метро", "ПРИРОДА|День заповедников и нацпарков", "СКАЗКА|День рождения Шарля Перро (Золушка)",
  "ТЕХНИКА|День рождения резиновой уточки", "ТРАДИЦИЯ|Старый Новый год", "ИГРА|День рождения шляпы и цилиндра", "МУЗЫКА|Всемирный день группы The Beatles",
  "ОТКРЫТИЕ|День детских изобретений!", "ЗИМА|День снеговика", "ТРАДИЦИЯ|Крещение Господне", "ПРИРОДА|День осведомлённости о пингвинах",
  "ПРАЗДНИК|Международный день объятий", "ВКУСНЯШКА|День рождения попкорна", "ТВОРЧЕСТВО|День ручного письма и красивых букв", "ВКУСНЯШКА|Международный день эскимо!",
  "ПРАЗДНИК|Татьянин день (День студентов)", "СЕМЬЯ|День супругов и семейного тепла", "ИГРА|День рождения Льюиса Кэрролла (Алиса)", "ИГРА|Международный день конструктора LEGO!",
  "ТЕХНИКА|День изобретения автомобиля", "СКАЗКА|День Деда Мороза и Снегурки", "ЧУДО|День фокусников и волшебников",

  // ФЕВРАЛЬ (29 дней: 31..59)
  "ЧТЕНИЕ|Всемирный день чтения вслух", "ПРИРОДА|День сурка (предсказатель весны)", "СКАЗКА|День рождения Винни-Пуха", "ТЕХНИКА|День рождения резиновых сапожек",
  "УМНИКИ|День эрудита и смекалки", "ИГРА|День рождения куклы Барби", "ТЕХНИКА|День рождения огнетушителя", "НАУКА|День российской науки и открытий",
  "ВКУСНЯШКА|Международный день пиццы!", "СКАЗКА|День рождения Домового", "ТЕХНИКА|День рождения парохода", "НАУКА|День рождения Чарльза Дарвина",
  "ТЕХНИКА|Всемирный день радио", "ПРАЗДНИК|День всех влюблённых и книгодарения", "ПРИРОДА|День бегемота", "ЗИМА|День валенок",
  "ПРАЗДНИК|День спонтанного проявления доброты", "КОСМОС|День открытия планеты Плутон", "ПРИРОДА|Всемирный день защиты китов", "ВКУСНЯШКА|День вишнёвого пирога",
  "ЯЗЫК|Международный день родного языка", "ТЕХНИКА|День рождения компакт-диска", "ПРАЗДНИК|День защитника Отечества", "ИГРА|День рождения настольных игр",
  "НАУКА|День открытия тайны ДНК", "ОТДЫХ|Всемирный день неторопливости", "ПРИРОДА|Международный день полярного медведя", "ЧУДО|День рождения Калейдоскопа",
  "РЕДКИЙ ДЕНЬ|Високосный день (раз в 4 года!)",

  // МАРТ (31 день: 60..90)
  "ПРАЗДНИК|Первый день весны и День кошек!", "ОГОНЬ|День рождения спички", "ПРИРОДА|Всемирный день дикой природы", "ТЕХНИКА|День рождения микрофона",
  "ТЕХНИКА|День рождения степлера", "УЛЫБКА|День зубной феи и здоровых зубок", "ТЕХНИКА|День рождения телефона", "ПРАЗДНИК|Международный женский день (8 Марта)",
  "КОСМОС|День рождения Юрия Гагарина", "СКАЗКА|День облачных слонов", "ТВОРЧЕСТВО|День рождения пластилина", "НАСТРОЕНИЕ|День запрета на уныние!",
  "КОСМОС|День открытия планеты Уран", "МАТЕМАТИКА|Международный день числа Пи", "ПРИРОДА|День защиты бельков (тюленят)", "ТЕХНИКА|День рождения цветного телевизора",
  "ТРАДИЦИЯ|День святого Патрика", "ТЕХНИКА|День рождения электрической бритвы", "МОРЕ|День моряка-подводника", "ПРАЗДНИК|Международный день счастья!",
  "ТЕАТР|Всемирный день кукольного театра", "ПРИРОДА|Всемирный день чистой воды", "ПОГОДА|Всемирный день метеоролога", "НЕБО|День штурманов и авиации",
  "СКАЗКА|День рождения почтовой открытки", "ЧУДО|День рождения воздушного шарика", "ПРАЗДНИК|Всемирный день театра", "ТЕХНИКА|День рождения стиральной машины",
  "ИГРА|День мыльных пузырей", "ПРИРОДА|День защиты Земли", "ЧУДО|День рождения Эйфелевой башни",

  // АПРЕЛЬ (30 дней: 91..120)
  "ЮМОР|День смеха и День птиц!", "КНИГИ|Международный день детской книги", "ТЕХНИКА|День рождения мобильного телефона", "ТЕХНИКА|День рождения интернета",
  "ВКУСНЯШКА|Международный день супа", "ТЕХНИКА|День рождения трамвая", "ЗДОРОВЬЕ|Всемирный день здоровья", "МУЛЬТФИЛЬМЫ|День российской анимации (мультиков)!",
  "ПРИРОДА|День единорога и сказочных зверей", "СЕМЬЯ|День брата и сестры", "ИГРА|День рождения настольного тенниса", "КОСМОС|День космонавтики (Полёт Гагарина!)",
  "МУЗЫКА|Всемирный день рок-н-ролла", "ИГРА|День рождения игры «Скрэббл»", "ИСКУССТВО|Всемирный день искусства", "МУЗЫКА|Всемирный день голоса",
  "ЦИРК|Международный день цирка!", "ИСТОРИЯ|День памятников и древних замков", "ПРИРОДА|День подснежника", "ТЕХНИКА|День рождения велосипеда (первый заезд)",
  "ЧУДО|День рождения мультипликационного Микки", "ПРИРОДА|Международный день Матери-Земли", "КНИГИ|Всемирный день книг и сказок", "ПРИРОДА|День рождения заповедника «Кедровая падь»",
  "ПРИРОДА|Всемирный день пингвинов!", "СКАЗКА|День рождения Ганса Христиана Андерсена", "ИГРА|День рождения кубика и настолок", "ТЕХНИКА|День рождения воздушного змея",
  "ТАНЕЦ|Международный день танца", "ОГОНЬ|День пожарной охраны",

  // МАЙ (31 день: 121..151)
  "ПРАЗДНИК|Праздник Весны и Труда", "СКАЗКА|День рождения доктора Айболита", "КОСМОС|Всемирный день Солнца!", "КОСМОС|День «Звёздных войн» (May the 4th)",
  "МОРЕ|День водолаза и подводных приключений", "ИГРА|День рождения игрушки «Йо-Йо»", "ТЕХНИКА|День радио и связи", "ПТИЦЫ|День перелётных птиц",
  "ПРАЗДНИК|День Великой Победы!", "ЗДОРОВЬЕ|День движения и утренней зарядки", "СКАЗКА|День рождения барона Мюнхгаузена", "ПРИРОДА|День экологического образования",
  "ПРИРОДА|День одуванчика", "ТЕХНИКА|День рождения вазелина и пластыря", "ПРАЗДНИК|Международный день семьи!", "ПРИРОДА|День биографов и историй",
  "ТЕХНИКА|День рождения интернета (WWW)", "ИСТОРИЯ|Международный день музеев", "ТРАДИЦИЯ|День русской печи и пирога", "ПРИРОДА|Всемирный день пчёл!",
  "СЕВЕР|День полярника и белых медведей", "ПРИРОДА|День рождения тюбика для зубной пасты", "ПРИРОДА|Всемирный день черепахи!", "КНИГИ|День славянской письменности и азбуки",
  "СКАЗКА|День полотенца и космических путешествий", "ПРИРОДА|День снежного барса", "КНИГИ|Общероссийский день библиотек", "ГРАНИЦА|День пограничника",
  "ТЕХНИКА|День рождения автомобиля на пару", "ПРИРОДА|День рождения божьей коровки", "ПРИРОДА|Всемирный день попугая",

  // ИЮНЬ (30 дней: 152..181)
  "ПРАЗДНИК|Первый день лета и День защиты детей!", "ВКУСНЯШКА|День здорового питания и фруктов", "СПОРТ|Всемирный день велосипеда!", "ИГРА|День рождения кубика Рубика (изобретение)",
  "ПРИРОДА|Всемирный день окружающей среды", "ПРАЗДНИК|Пушкинский день (День сказок Пушкина!)", "ТЕХНИКА|День рождения видеомагнитофона", "МОРЕ|Всемирный день океанов!",
  "ПРАЗДНИК|Международный день друзей!", "МУЛЬТФИЛЬМЫ|День рождения студии «Союзмультфильм»!", "ПРИРОДА|День рождения ландыша", "ПРАЗДНИК|День России!",
  "ТЕХНИКА|День рождения булавки", "ПРИРОДА|День кофейных зёрен и какао", "ПРИРОДА|День юннатов и юных натуралистов", "ЛЕТО|День рождения лагеря «Артек»",
  "ПРИРОДА|День крокодила", "ИГРА|День рождения плюшевого мишки!", "СКАЗКА|День рождения бабочки", "ПРИРОДА|Всемирный день слонов и жирафов",
  "ЖИВОТНЫЕ|День кинолога и верных собак!", "ПАМЯТЬ|День памяти и скорби", "СПОРТ|Международный Олимпийский день", "ТЕХНИКА|День рождения тепловоза",
  "ДРУЖБА|День дружбы и улыбок", "ТЕХНИКА|День рождения зубной щётки", "ПРАЗДНИК|День молодёжи", "УМНИКИ|День изобретателя и рационализатора",
  "ИГРА|День рождения фотоаппарата", "КОСМОС|Международный день астероида",
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 20.2: 366 ПРАЗДНИКОВ (ИЮЛЬ — ДЕКАБРЬ)
// =========================================================================
  // ИЮЛЬ (31 день: 182..212)
  "ЛЕТО|День рождения солнечных очков", "СПОРТ|Международный день спортивного журналиста", "ТЕХНИКА|День рождения первого трактора", "ТЕХНИКА|День рождения бумажного пакетика",
  "ПРИРОДА|День рождения розового фламинго", "ПРАЗДНИК|День рождения Кота-Батона!", "ТРАДИЦИЯ|Иван Купала (праздник лета и воды)", "ПРАЗДНИК|День семьи, любви и верности!",
  "МУЗЫКА|День рождения грампластинки", "ЛЕТО|День полевых цветов", "ВКУСНЯШКА|Всемирный день шоколада!", "ФОТО|День фотографа и красивых снимков",
  "ИГРА|День рождения кубика Рубика", "СКАЗКА|День рождения Мэри Поппинс", "ВКУСНЯШКА|День смородинового варенья", "ТВОРЧЕСТВО|День рисования на асфальте мелками!",
  "МОРЕ|День рождения морского конька", "ИГРА|День рождения игры «Тетрис»!", "ВКУСНЯШКА|День пирожков с малиновым вареньем", "ИГРА|Международный день шахмат!",
  "ЧУДО|День рождения мороженого в стаканчике", "НАУКА|Всемирный день мозга и загадок", "ПРИРОДА|Всемирный день китов и дельфинов!", "ПРИРОДА|День рождения кузнечика",
  "ПРИРОДА|День рождения стрекозы", "НЕБО|День парашютиста", "ВКУСНЯШКА|День рождения гамбургера", "ИСТОРИЯ|День Крещения Руси",
  "ПРИРОДА|Международный день тигра!", "ДРУЖБА|Международный день дружбы!", "СКАЗКА|День рождения Гарри Поттера!",

  // АВГУСТ (31 день: 213..243)
  "ПРИРОДА|День рождения ёжика", "НЕБО|День воздушно-десантных войск", "ВКУСНЯШКА|День спелого арбуза!", "ТЕХНИКА|День рождения шампанского и лимонада",
  "ТЕХНИКА|Международный день светофора!", "ТЕХНИКА|День железных дорог и поездов", "ПРИРОДА|День рождения маяка", "СПОРТ|Международный день альпинизма",
  "КНИГИ|День книголюбов и интересных историй!", "ОГОНЬ|День рождения спичек", "ТЕХНИКА|День рождения телевизора", "ПРАЗДНИК|Международный день молодёжи",
  "УМНИКИ|Международный день левшей", "ВКУСНЯШКА|Медовый Спас (праздник мёда!)", "ИСТОРИЯ|День археолога и поиска кладов!", "ВКУСНЯШКА|День малинового варенья!",
  "ТРАДИЦИЯ|День рождения русского самовара", "ПУТЕШЕСТВИЯ|День географа и открытий", "ВКУСНЯШКА|Яблочный Спас и День фотографии", "МУЛЬТФИЛЬМЫ|День рождения Чебурашки!",
  "СКАЗКА|День рождения Василисы Премудрой", "ПРАЗДНИК|День Государственного флага РФ", "ПРИРОДА|День полёта божьих коровок", "ВКУСНЯШКА|День рождения картофельных чипсов",
  "ТЕХНИКА|День рождения консервной банки", "ЧУДО|День привлечения удачи!", "КИНО|День российского кино", "ВКУСНЯШКА|Ореховый Спас",
  "ТЕХНИКА|День рождения мотоцикла", "ПРИРОДА|Международный день китовой акулы", "ЖИВОТНЫЕ|День ветеринара (доктора Айболита!)",

  // СЕНТЯБРЬ (30 дней: 244..273)
  "ПРАЗДНИК|День знаний (1 Сентября!)", "ТЕХНИКА|День рождения шариковой ручки", "СКАЗКА|День рождения Бременских музыкантов", "ИГРА|День рождения игры «Монополия»",
  "ДОБРОТА|Международный день благотворительности", "НЕБО|День полётов на воздушном шаре", "ИСТОРИЯ|День Бородинского сражения", "КНИГИ|Международный день грамотности",
  "КРАСОТА|Международный день красоты", "ПРИРОДА|День разноцветных букетов", "ТЕХНИКА|День граненого стакана", "СЕМЬЯ|День семейного общения",
  "ТЕХНИКА|День программиста (256-й день года!)", "НАУКА|День рождения рентгеновских лучей", "ПРИРОДА|День рождения лесных заповедников", "ПРИРОДА|День охраны озонового слоя",
  "СКАЗКА|День рождения Буратино", "КНИГИ|День рождения электронной книги", "УЛЫБКА|День рождения смайлика :-)!", "ПРИРОДА|День рождения жёлудя и дуба",
  "ИСТОРИЯ|День Куликовской битвы", "ПРИРОДА|Всемирный день без автомобиля", "ОСЕНЬ|День осеннего равноденствия", "СКАЗКА|День рождения Незнайки",
  "КНИГИ|День рождения комикса", "МОРЕ|Всемирный день моря!", "ПРАЗДНИК|День воспитателя и детского сада!", "НАУКА|День атомной энергетики",
  "ЗДОРОВЬЕ|Всемирный день сердца", "ТЕХНИКА|День интернета в России",

  // ОКТЯБРЬ (31 день: 274..304)
  "ПРАЗДНИК|День пожилых людей и День музыки!", "УЛЫБКА|Всемирный день улыбки!", "ПРИРОДА|День грибников и осеннего леса", "КОСМОС|День запуска первого спутника Земли!",
  "ПРАЗДНИК|День учителя!", "ЖИВОТНЫЕ|День барсука", "ПРИРОДА|День осенних листьев", "МОРЕ|День рождения осьминога",
  "ПОЧТА|Всемирный день почты и писем", "ПРИРОДА|День шуршания листьями", "СЕМЬЯ|Международный день девочек", "КОСМОС|День открытия Америки Колумбом",
  "МУЗЫКА|День рождения группы «Битлз»", "ТРАДИЦИЯ|Покров Пресвятой Богородицы", "ЗДОРОВЬЕ|Всемирный день мытья рук!", "ВКУСНЯШКА|Всемирный день хлеба и булочек",
  "ПРИРОДА|День рождения чёрной пантеры", "ТЕХНИКА|День рождения галстука", "ШКОЛА|Всероссийский день лицеиста", "ТЕХНИКА|День рождения радиосвязи",
  "ИГРА|День лабиринта и головоломок!", "ПРИРОДА|Праздник Белых Журавлей", "ПРИРОДА|День рождения снежного барса", "ПРИРОДА|День рождения кенгуру",
  "ТВОРЧЕСТВО|Международный день художника!", "ЧУДО|Праздник приятных неожиданностей!", "МУЛЬТФИЛЬМЫ|Международный день анимации!", "СЕМЬЯ|День бабушек и дедушек!",
  "ТЕХНИКА|День рождения первых компьютеров", "СКАЗКА|День рождения Бабы-Яги", "МОРЕ|Международный день Чёрного моря",

  // НОЯБРЬ (30 дней: 305..334)
  "ПРИРОДА|День рождения лисички", "ПРИРОДА|День рождения белки", "ВКУСНЯШКА|День рождения сэндвича и бутерброда!", "ПРАЗДНИК|День народного единства!",
  "СКАЗКА|День рождения Карлсона!", "ЖИВОТНЫЕ|День памяти верных питомцев", "ИСТОРИЯ|День рождения трамвая в Москве", "НАУКА|День рентгенолога",
  "ТЕХНИКА|День рождения неоновой вывески", "ИГРА|День рождения конструктора «Лего»", "ПРАЗДНИК|День рождения оригами (бумажных фигурок)!", "ПТИЦЫ|Синичкин день (кормим птичек!)",
  "ДОБРОТА|Всемирный день доброты!", "СКАЗКА|День рождения Астрид Линдгрен (Пеппи)", "ПРИРОДА|День вторичной переработки (бережем лес)", "ДРУЖБА|Международный день дружбы и мира",
  "ЖИВОТНЫЕ|День чёрного кота!", "ПРАЗДНИК|День рождения Деда Мороза!", "ТЕХНИКА|День рождения паровоза", "ПРАЗДНИК|Всемирный день ребёнка!",
  "УЛЫБКА|Всемирный день приветствий!", "СЕМЬЯ|День сыновей!", "ТВОРЧЕСТВО|Международный день акварели!", "ПРИРОДА|День моржа!",
  "ВКУСНЯШКА|День рождения овсяного печенья", "НАУКА|Всемирный день информации", "СКАЗКА|День рождения Чиполлино", "ТЕХНИКА|День рождения марсохода",
  "ЯЗЫК|День рождения буквы «Ё»!", "ЖИВОТНЫЕ|Всемирный день домашних животных!",

  // ДЕКАБРЬ (31 день: 335..365)
  "ЗИМА|Первый день зимы и День хоккея!", "СКАЗКА|День рождения Снегурочки", "ТВОРЧЕСТВО|День рождения 3D-ручки и принтера", "ПРАЗДНИК|День заказов подарков Деду Морозу!",
  "ДОБРОТА|День волонтёра и добрых дел!", "ТЕХНИКА|День рождения микроволновой печи", "НЕБО|Международный день гражданской авиации", "СКАЗКА|День рождения Щелкунчика",
  "ГЕРОИ|День Героев Отечества", "СПОРТ|Всемирный день футбола!", "ПРИРОДА|Международный день гор", "ПРАЗДНИК|День Конституции России",
  "ЖИВОТНЫЕ|День медведя в России!", "ЗИМА|День катания на санках", "ВКУСНЯШКА|Международный день чая с плюшками!", "ЗИМА|День покорения снежных вершин",
  "СКАЗКА|День рождения Снежной Королевы", "ЗИМА|День рождения снежного шара", "ЧУДО|День святого Николая (подарки под подушку)", "ЗИМА|День рождения новогодней ёлки!",
  "ЗИМА|День зимнего солнцестояния (самая длинная ночь)", "СВЕТ|День энергетика (День лампочки и света!)", "СКАЗКА|День рождения Крокодила Гены", "ЗИМА|День варежек и тёплых шарфов",
  "ПРАЗДНИК|День дарения ёлочных шаров!", "ЧУДО|День подарков и сюрпризов", "ГЕРОИ|День спасателя (МЧС России)", "КИНО|Международный день кино!",
  "МУЗЫКА|День рождения виолончели", "ЗИМА|День заворачивания подарков", "ПРАЗДНИК|Канун Нового года (31 Декабря!)"
};

int getDayOfYear366(int m, int d) {
  static const int daysBeforeMonth[12] = { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335 };
  if (m < 1 || m > 12) return 0;
  int idx = daysBeforeMonth[m - 1] + (d - 1);
  return constrain(idx, 0, 365);
}

void drawKindDayPage() {
  display.fillScreen(C_BG);
  time_t now = time(nullptr) + (time_t)dayInfoOffset * 86400;
  struct tm t;
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  localtime_r(&now, &t);

  int idx = getDayOfYear366(t.tm_mon + 1, t.tm_mday);
  String rawEntry = String(FPSTR(yearEvents366[idx]));
  int sep = rawEntry.indexOf('|');
  String evType = (sep > 0) ? rawEntry.substring(0, sep) : "ДЕНЬ";
  String evTitle = (sep > 0) ? rawEntry.substring(sep + 1) : rawEntry;

  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  char headBuf[36];
  snprintf(headBuf, sizeof(headBuf), "%d %s • %s", t.tm_mday, shortMonths[t.tm_mon], evType.c_str());
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  int hw = u8g2_for_adafruit_gfx.getUTF8Width(headBuf);
  u8g2_for_adafruit_gfx.setCursor(max(12, (240 - hw) / 2), 27);
  u8g2_for_adafruit_gfx.print(headBuf);

  display.fillRoundRect(8, 44, 224, 156, 12, C_DARK_CARD);
  display.drawRoundRect(8, 44, 224, 156, 12, C_PINK);
  display.drawRoundRect(11, 47, 218, 150, 9, C_CYAN);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  drawWrappedUtf8(evTitle, 20, 76, 200, 24, 5);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(20, 228);
  u8g2_for_adafruit_gfx.print("1 тап — завтрашний день");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 21 ИЗ 24: ЭКРАН 14 (СОЛНЦЕ) И ЭКРАН 15 (СИСТЕМА)
// =========================================================================
int sunSubPage = 0; // 0 = Восход/Зенит/Закат, 1 = Золотой час / Сумерки

int calcSolarEventMin(int y, int m, int d, float lat, float lon, int tzMin, double zenithDeg, bool isRise) {
  static const int dBefore[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
  bool leap = ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0));
  int doy = dBefore[constrain(m - 1, 0, 11)] + d + ((leap && m > 2) ? 1 : 0);

  double g = (2.0 * PI / (leap ? 366.0 : 365.0)) * (doy - 1);
  double eqTime = 229.18 * (0.000075 + 0.001868 * cos(g) - 0.032077 * sin(g)
                            - 0.014615 * cos(2 * g) - 0.040849 * sin(2 * g));
  double decl = 0.006918 - 0.399912 * cos(g) + 0.070257 * sin(g)
                - 0.006758 * cos(2 * g) + 0.000907 * sin(2 * g)
                - 0.002697 * cos(3 * g) + 0.001480 * sin(3 * g);

  double latRad = lat * PI / 180.0;
  double cosHa = (cos(zenithDeg * PI / 180.0) / (cos(latRad) * cos(decl))) - tan(latRad) * tan(decl);
  if (cosHa > 1.0) cosHa = 1.0;
  if (cosHa < -1.0) cosHa = -1.0;
  double haDeg = acos(cosHa) * 180.0 / PI;

  double utcMin = isRise ? (720.0 - 4.0 * (lon + haDeg) - eqTime) : (720.0 - 4.0 * (lon - haDeg) - eqTime);
  return ((int)round(utcMin) + tzMin + 1440) % 1440;
}

void drawSunPage() {
  display.fillScreen(C_BG);
  time_t now = time(nullptr);
  struct tm t;
  int y = 2026, m = 12, d = 11, curMin = 720, tzMin = 300;
  if (now >= 1600000000) {
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&now, &t);
    y = t.tm_year + 1900; m = t.tm_mon + 1; d = t.tm_mday;
    curMin = t.tm_hour * 60 + t.tm_min;
    struct tm utc; gmtime_r(&now, &utc);
    tzMin = (t.tm_hour - utc.tm_hour) * 60 + (t.tm_min - utc.tm_min);
    if (tzMin < -720) tzMin += 1440;
    if (tzMin > 720) tzMin -= 1440;
  }

  int sr = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 90.833, true);
  int ss = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 90.833, false);
  int sn = (sr + ((ss >= sr) ? (ss - sr) : (ss + 1440 - sr)) / 2) % 1440;
  int lenToday = (ss >= sr) ? (ss - sr) : (ss + 1440 - sr);

  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
  u8g2_for_adafruit_gfx.setCursor(22, 29);
  u8g2_for_adafruit_gfx.print(sunSubPage == 0 ? "СОЛНЦЕ И ДЕНЬ" : "ФОТОЧАС");

  if (sunSubPage == 0) {
    char bSr[8], bSn[8], bSs[8];
    sprintf(bSr, "%02d:%02d", sr / 60, sr % 60);
    sprintf(bSn, "%02d:%02d", sn / 60, sn % 60);
    sprintf(bSs, "%02d:%02d", ss / 60, ss % 60);

    display.fillRoundRect(10, 46, 220, 44, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(18, 75); u8g2_for_adafruit_gfx.print("Восход:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(148, 75); u8g2_for_adafruit_gfx.print(bSr);

    display.fillRoundRect(10, 96, 220, 44, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(18, 125); u8g2_for_adafruit_gfx.print("Зенит:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(148, 125); u8g2_for_adafruit_gfx.print(bSn);

    display.fillRoundRect(10, 146, 220, 44, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
    u8g2_for_adafruit_gfx.setCursor(18, 175); u8g2_for_adafruit_gfx.print("Закат:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(148, 175); u8g2_for_adafruit_gfx.print(bSs);

    char lenStr[28];
    snprintf(lenStr, sizeof(lenStr), "День: %d ч %02d м", lenToday / 60, lenToday % 60);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(44, 210);
    u8g2_for_adafruit_gfx.print(lenStr);
  } else {
    int dawn = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, true);
    int dusk = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, false);
    int ghAm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, true);
    int ghPm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, false);
    char buf[32];

    display.fillRoundRect(10, 46, 220, 46, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(18, 66); u8g2_for_adafruit_gfx.print("Утр. золотой час");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    sprintf(buf, "%02d:%02d - %02d:%02d", sr / 60, sr % 60, ghAm / 60, ghAm % 60);
    u8g2_for_adafruit_gfx.setCursor(18, 86); u8g2_for_adafruit_gfx.print(buf);

    display.fillRoundRect(10, 98, 220, 46, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(18, 118); u8g2_for_adafruit_gfx.print("Веч. золотой час");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    sprintf(buf, "%02d:%02d - %02d:%02d", ghPm / 60, ghPm % 60, ss / 60, ss % 60);
    u8g2_for_adafruit_gfx.setCursor(18, 138); u8g2_for_adafruit_gfx.print(buf);

    display.fillRoundRect(10, 150, 220, 46, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(18, 170); u8g2_for_adafruit_gfx.print("Сумерки (гражд.)");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    sprintf(buf, "%02d:%02d - %02d:%02d", dawn / 60, dawn % 60, dusk / 60, dusk % 60);
    u8g2_for_adafruit_gfx.setCursor(18, 190); u8g2_for_adafruit_gfx.print(buf);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(22, 230);
  u8g2_for_adafruit_gfx.print("1 тап — сменить режим");
}

void drawSystemPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(32, 29);
  u8g2_for_adafruit_gfx.print("СИСТЕМА V7.4");

  display.fillRoundRect(10, 44, 220, 46, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(18, 63);
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED) {
    String ssid = WiFi.SSID();
    if (ssid.length() > 14) ssid = ssid.substring(0, 14);
    u8g2_for_adafruit_gfx.print("Wi-Fi: " + ssid);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(18, 83);
    u8g2_for_adafruit_gfx.print(WiFi.localIP().toString());
  } else {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.print("Режим: Офлайн");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(18, 83);
    u8g2_for_adafruit_gfx.print("192.168.4.1");
  }

  float cpuTemp = temperatureRead();
  uint32_t freeKb = ESP.getFreeHeap() / 1024;
  display.fillRoundRect(10, 96, 220, 44, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(18, 123);
  char hwBuf[32];
  snprintf(hwBuf, sizeof(hwBuf), "CPU: %.0f°C  RAM: %luK", cpuTemp, (unsigned long)freeKb);
  u8g2_for_adafruit_gfx.print(hwBuf);

  unsigned long upSec = millis() / 1000UL;
  display.fillRoundRect(10, 146, 220, 44, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(18, 173);
  char upBuf[32];
  snprintf(upBuf, sizeof(upBuf), "Работает: %luч %02luм", upSec / 3600UL, (upSec % 3600UL) / 60UL);
  u8g2_for_adafruit_gfx.print(upBuf);

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(24, 214);
  u8g2_for_adafruit_gfx.print("http://kotbaton.local");
}



// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 1 ИЗ 11): НЕБО И ДЕТАЛИ
// =========================================================================
#define TOTAL_BIOMES 12
int biomeIndex = 0;
int biomeBag[TOTAL_BIOMES];
int biomeBagPos = 99;
int lastShownBiome = -1;
unsigned long lastBiomeSwitchTime = 0;
bool postcardHolidayShown = false;

String simWeatherMain = "Clear";
String simWeatherDesc = "Ясно";
float simTemp = 18.0f;

uint16_t blend565(uint16_t c1, uint16_t c2, uint8_t alpha) {
  uint8_t r1 = (c1 >> 11) & 0x1F, g1 = (c1 >> 5) & 0x3F, b1 = c1 & 0x1F;
  uint8_t r2 = (c2 >> 11) & 0x1F, g2 = (c2 >> 5) & 0x3F, b2 = c2 & 0x1F;
  uint8_t r = r1 + (((int)r2 - r1) * alpha) / 255;
  uint8_t g = g1 + (((int)g2 - g1) * alpha) / 255;
  uint8_t b = b1 + (((int)b2 - b1) * alpha) / 255;
  return (r << 11) | (g << 5) | b;
}

void drawSkyGradient(uint16_t topCol, uint16_t midCol, uint16_t horCol, int maxY) {
  int half = maxY / 2;
  for (int y = 0; y < maxY; y += 2) {
    uint16_t c = (y < half)
      ? blend565(topCol, midCol, (y * 255) / max(1, half))
      : blend565(midCol, horCol, ((y - half) * 255) / max(1, maxY - half));
    display.fillRect(0, y, 240, 2, c);
  }
}

void drawFluffyCloud(int cx, int cy, int scale, int dayPhase, const String& wMain) {
  uint16_t shadowCol = (dayPhase == 0) ? 0x18E5 : ((dayPhase == 3) ? 0x9986 : 0x9CD3);
  uint16_t mainCol   = (dayPhase == 0) ? 0x31A7 : ((dayPhase == 3) ? 0xFBC8 : ((wMain == "Clear") ? C_WHITE : 0xCE79));
  int w = 36 + scale * 10;
  display.fillRoundRect(cx, cy + 3, w, 10, 5, shadowCol);
  display.fillRoundRect(cx + 2, cy, w - 4, 10, 5, mainCol);
  display.fillCircle(cx + w / 3, cy - 2, 8 + scale * 2, mainCol);
  display.fillCircle(cx + (w * 2) / 3, cy - 1, 6 + scale * 2, mainCol);
}

void drawDistantBirds(int startX, int y, int count, uint16_t col, unsigned long t) {
  for (int i = 0; i < count; i++) {
    int bx = startX + i * 14;
    int by = y + (i % 2) * 5 + (int)(sin(t / 350.0f + i) * 2.0f);
    int w = ((t / 170 + i) % 2 == 0) ? 3 : -2;
    display.drawLine(bx - 5, by + w, bx, by, col);
    display.drawLine(bx, by, bx + 5, by + w, col);
  }
}

void drawGrassAndFlowers(int yBase, bool isWinter, bool isAutumn, int dayPhase) {
  if (isWinter) {
    display.fillEllipse(42, yBase + 6, 38, 6, 0xCE79);
    display.fillEllipse(186, yBase + 10, 46, 7, 0xCE79);
    return;
  }
  uint16_t gDark  = isAutumn ? 0x6200 : ((dayPhase == 0) ? 0x0160 : 0x0360);
  uint16_t gLight = isAutumn ? 0xD440 : ((dayPhase == 0) ? 0x0260 : 0x05E0);
  const int gx[9] = { 14, 38, 66, 94, 122, 150, 176, 202, 226 };
  const int gy[9] = { 12, 26, 8, 22, 14, 28, 10, 24, 16 };
  for (int i = 0; i < 9; i++) {
    int x = gx[i], y = yBase + gy[i];
    display.drawLine(x, y, x - 4, y - 8, gDark);
    display.drawLine(x, y, x - 1, y - 10, gLight);
    display.drawLine(x, y, x + 3, y - 7, gDark);
    if (!isAutumn && (i % 2 == 0)) {
      uint16_t fCol = (i % 4 == 0) ? C_YELLOW : ((i % 3 == 0) ? C_PINK : C_WHITE);
      display.fillCircle(x - 1, y - 11, 2, fCol);
      display.drawPixel(x - 1, y - 11, C_ORANGE);
    }
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 2А): ВЫБОР БИОМОВ И НЕБО
// =========================================================================
int getPostcardHolidayCode(time_t nowSec) {
  if (nowSec < 1600000000) return 0;
  struct tm t0, t1;
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  localtime_r(&nowSec, &t0);
  int m = t0.tm_mon + 1;
  int d = t0.tm_mday;

  if (m == 12 || (m == 1 && d <= 8)) return 1;

  time_t tomorrowSec = nowSec + 86400;
  localtime_r(&tomorrowSec, &t1);
  int checks[2][2] = { { m, d }, { t1.tm_mon + 1, t1.tm_mday } };
  for (int i = 0; i < 2; i++) {
    int cm = checks[i][0], cd = checks[i][1];
    if (cm == 2 && cd == 14) return 2;
    if (cm == 2 && cd == 23) return 3;
    if (cm == 3 && cd == 8)  return 4;
    if (cm == 4 && cd == 12) return 5;
    if (cm == 5 && (cd == 1 || cd == 9)) return 6;
    if (cm == 6 && cd == 12) return 7;
    if ((cm == 3 && cd == 1) || (cm == 8 && cd == 8) || (cm == 7 && cd == 6)) return 8;
    if (cm == 11 && cd == 4) return 9;
  }
  return 0;
}

void rollOfflineWeatherForBiome() {
  int w = random(0, 4);
  if (w == 0)      { simWeatherMain = "Clear";  simWeatherDesc = "Ясно";    simTemp = (float)random(16, 25); }
  else if (w == 1) { simWeatherMain = "Clouds"; simWeatherDesc = "Облачно"; simTemp = (float)random(10, 17); }
  else if (w == 2) { simWeatherMain = "Rain";   simWeatherDesc = "Дождь";   simTemp = (float)random(8, 15); }
  else             { simWeatherMain = "Rain";   simWeatherDesc = "Снег";    simTemp = (float)random(-15, -3); }
}

int getNextUniqueBiome() {
  time_t now = time(nullptr);
  int hCode = getPostcardHolidayCode(now);
  if (hCode > 0 && !postcardHolidayShown) {
    postcardHolidayShown = true;
    lastBiomeSwitchTime = millis();
    return 100 + hCode;
  }
  postcardHolidayShown = false;

  if (biomeBagPos >= TOTAL_BIOMES) {
    for (int i = 0; i < TOTAL_BIOMES; i++) biomeBag[i] = i;
    for (int i = TOTAL_BIOMES - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = biomeBag[i]; biomeBag[i] = biomeBag[j]; biomeBag[j] = tmp;
    }
    if (biomeBag[0] == lastShownBiome) {
      int tmp = biomeBag[0]; biomeBag[0] = biomeBag[TOTAL_BIOMES - 1]; biomeBag[TOTAL_BIOMES - 1] = tmp;
    }
    biomeBagPos = 0;
  }
  lastShownBiome = biomeBag[biomeBagPos++];
  lastBiomeSwitchTime = millis();
  rollOfflineWeatherForBiome();
  return lastShownBiome;
}

void drawRichSky(int dayPhase, const String& wMain, bool isSpace, int sunX, unsigned long t) {
  uint16_t sTop = 0x03BF, sMid = 0x05BF, sHor = 0x86DF;
  if (isSpace || dayPhase == 0) { sTop = 0x0004; sMid = 0x0829; sHor = 0x10AE; }
  else if (dayPhase == 1)       { sTop = 0x3194; sMid = 0xB395; sHor = 0xFE6D; }
  else if (dayPhase == 3)       { sTop = 0x380E; sMid = 0xB1A7; sHor = 0xFD04; }

  if (!isSpace && wMain == "Rain") {
    if (dayPhase == 0) { sTop = 0x0842; sMid = 0x10A3; sHor = 0x18E4; }
    else               { sTop = 0x4A69; sMid = 0x6B6D; sHor = 0x8C71; }
  }
  drawSkyGradient(sTop, sMid, sHor, 176);

  if (isSpace || dayPhase == 0) {
    for (int s = 0; s < 34; s++) {
      int sx = (s * 47 + 13) % 232 + 4, sy = (s * 29 + 9) % 116 + 4;
      if (((t / 420) + s) % 6 != 0) {
        uint16_t stCol = (s % 5 == 0) ? C_CYAN : ((s % 3 == 0) ? C_YELLOW : C_WHITE);
        display.drawPixel(sx, sy, stCol);
      }
    }
    if (!isSpace && wMain != "Rain") {
      display.fillCircle(sunX, 32, 14, 0xFFE8);
      display.fillCircle(sunX + 7, 27, 12, sTop);
    }
  } else if (wMain != "Rain") {
    int sunY = (dayPhase == 2) ? 34 : 74;
    int pulse = (int)(sin(t / 520.0f) * 2.0f);
    uint16_t haloCol = (dayPhase == 2) ? 0xFE84 : 0xFA80;
    uint16_t coreCol = (dayPhase == 2) ? C_YELLOW : C_ORANGE;
    display.fillCircle(sunX, sunY, 21 + pulse, haloCol);
    display.fillCircle(sunX, sunY, 14, coreCol);
    for (int r = 0; r < 12; r++) {
      float a = r * 0.5236f + (t / 2600.0f);
      display.drawLine(sunX + cos(a) * 17, sunY + sin(a) * 17, sunX + cos(a) * 24, sunY + sin(a) * 24, coreCol);
    }
  }

  if (!isSpace) {
    int cloudCount = (wMain == "Clouds" || wMain == "Rain") ? 3 : 2;
    for (int c = 0; c < cloudCount; c++) {
      int cx = ((t / (130 + c * 32)) + c * 148) % 380 - 70;
      int cy = 18 + c * 15;
      drawFluffyCloud(cx, cy, c % 2, dayPhase, wMain);
    }
    if ((dayPhase == 1 || dayPhase == 2) && wMain == "Clear") {
      int bx = ((t / 52) % 360) - 55;
      drawDistantBirds(bx, 46, 3, 0x2104, t);
    }
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 2Б): КОНТУРНЫЕ ЖИВОТНЫЕ
// =========================================================================
void drawHareSprite(int x, int y, int dir, uint16_t col, int stepPhase, bool sleeping) {
  uint16_t out = 0x18C3;
  display.fillEllipse(x, y + 10, 12, 3, 0x528A);
  if (sleeping) {
    display.fillEllipse(x, y + 3, 12, 6, col);
    display.drawEllipse(x, y + 3, 12, 6, out);
    display.fillCircle(x + dir * 9, y + 1, 5, col);
    display.drawCircle(x + dir * 9, y + 1, 5, out);
    display.drawLine(x + dir * 7, y - 2, x - dir * 4, y - 5, out);
    display.fillCircle(x - dir * 12, y + 3, 3, C_WHITE);
    display.drawCircle(x - dir * 12, y + 3, 3, out);
    return;
  }
  display.fillEllipse(x, y, 12, 7, col);
  display.drawEllipse(x, y, 12, 7, out);
  display.fillCircle(x - dir * 12, y + 1, 4, C_WHITE);
  display.drawCircle(x - dir * 12, y + 1, 4, out);
  display.fillCircle(x + dir * 11, y - 6, 6, col);
  display.drawCircle(x + dir * 11, y - 6, 6, out);
  display.fillTriangle(x + dir * 9, y - 10, x + dir * 2, y - 23, x + dir * 6, y - 22, out);
  display.fillTriangle(x + dir * 10, y - 10, x + dir * 3, y - 22, x + dir * 5, y - 21, col);
  display.drawLine(x + dir * 10, y - 11, x + dir * 4, y - 20, C_PINK);
  display.fillCircle(x + dir * 13, y - 7, 1, out);
  display.fillCircle(x + dir * 17, y - 5, 1, C_PINK);
  int leg = (stepPhase % 2 == 0) ? 4 : -3;
  display.drawLine(x - dir * 7, y + 6, x - dir * (12 + leg), y + 11, out);
  display.drawLine(x + dir * 7, y + 6, x + dir * (12 + leg), y + 11, out);
}

void drawBearSprite(int x, int y, int dir, int stepPhase, bool sleeping) {
  uint16_t fur = 0x5140, furLight = 0x7200, snout = 0xB460, out = 0x18C3;
  display.fillEllipse(x, y + 17, 20, 4, 0x39E7);
  if (sleeping) {
    display.fillEllipse(x, y + 4, 19, 10, fur);
    display.drawEllipse(x, y + 4, 19, 10, out);
    display.fillCircle(x + dir * 15, y + 3, 7, fur);
    display.drawCircle(x + dir * 15, y + 3, 7, out);
    display.fillCircle(x + dir * 12, y - 3, 3, fur);
    return;
  }
  display.fillEllipse(x, y, 21, 12, fur);
  display.drawEllipse(x, y, 21, 12, out);
  display.fillEllipse(x, y - 2, 14, 7, furLight);
  display.fillCircle(x + dir * 7, y - 6, 9, fur);
  display.fillCircle(x + dir * 18, y - 5, 8, fur);
  display.drawCircle(x + dir * 18, y - 5, 8, out);
  display.fillEllipse(x + dir * 25, y - 3, 5, 4, snout);
  display.fillCircle(x + dir * 29, y - 4, 2, out);
  display.fillCircle(x + dir * 15, y - 13, 3, fur);
  display.drawCircle(x + dir * 15, y - 13, 3, out);
  display.fillCircle(x + dir * 20, y - 6, 1, C_WHITE);
  int s = (stepPhase % 2 == 0) ? 3 : -3;
  display.fillRoundRect(x - 14 + s, y + 8, 7, 10, 2, fur);
  display.drawRoundRect(x - 14 + s, y + 8, 7, 10, 2, out);
  display.fillRoundRect(x + 7 - s, y + 8, 7, 10, 2, fur);
  display.drawRoundRect(x + 7 - s, y + 8, 7, 10, 2, out);
}

void drawFoxSprite(int x, int y, int dir, int stepPhase, bool sleeping) {
  uint16_t fox = C_ORANGE, out = 0x18C3;
  display.fillEllipse(x, y + 12, 15, 3, 0x528A);
  if (sleeping) {
    display.fillEllipse(x, y + 4, 14, 7, fox);
    display.drawEllipse(x, y + 4, 14, 7, out);
    display.fillEllipse(x - dir * 8, y + 5, 9, 4, fox);
    display.fillCircle(x - dir * 16, y + 5, 3, C_WHITE);
    display.fillCircle(x + dir * 10, y + 2, 6, fox);
    display.drawCircle(x + dir * 10, y + 2, 6, out);
    return;
  }
  display.fillEllipse(x, y, 15, 7, fox);
  display.drawEllipse(x, y, 15, 7, out);
  display.fillEllipse(x - dir * 18, y - 1, 11, 4, fox);
  display.drawEllipse(x - dir * 18, y - 1, 11, 4, out);
  display.fillCircle(x - dir * 27, y - 2, 3, C_WHITE);
  display.fillCircle(x + dir * 13, y - 4, 6, fox);
  display.drawCircle(x + dir * 13, y - 4, 6, out);
  display.fillCircle(x + dir * 11, y + 1, 4, C_WHITE);
  display.fillTriangle(x + dir * 16, y - 6, x + dir * 26, y - 3, x + dir * 16, y, fox);
  display.fillCircle(x + dir * 26, y - 3, 1, out);
  display.fillTriangle(x + dir * 10, y - 9, x + dir * 13, y - 17, x + dir * 16, y - 9, out);
  display.fillTriangle(x + dir * 11, y - 9, x + dir * 13, y - 15, x + dir * 15, y - 9, fox);
  display.fillCircle(x + dir * 15, y - 5, 1, out);
  int s = (stepPhase % 2 == 0) ? 3 : -3;
  display.fillRect(x - 9 + s, y + 5, 3, 8, out);
  display.fillRect(x + 7 - s, y + 5, 3, 8, out);
}

void drawHedgehogSprite(int x, int y, int dir, int stepPhase, bool sleeping) {
  uint16_t out = 0x18C3;
  int sy = y + (sleeping ? 3 : 0);
  display.fillEllipse(x, sy + 8, 11, 3, 0x528A);
  display.fillEllipse(x, sy, 11, 7, 0x4208);
  display.drawEllipse(x, sy, 11, 7, out);
  for (int k = -8; k <= 7; k += 2) {
    display.drawLine(x + k, sy - 5, x + k - dir * 3, sy - 11, out);
  }
  if (!sleeping) {
    display.fillTriangle(x + dir * 8, sy - 2, x + dir * 17, sy + 2, x + dir * 8, sy + 6, 0xB460);
    display.drawTriangle(x + dir * 8, sy - 2, x + dir * 17, sy + 2, x + dir * 8, sy + 6, out);
    display.fillCircle(x + dir * 17, sy + 2, 1, out);
    display.fillCircle(x + dir * 11, sy, 1, out);
    display.fillCircle(x - dir * 2, sy - 10, 4, C_RED);
    display.drawCircle(x - dir * 2, sy - 10, 4, out);
    display.fillRect(x - dir * 2, sy - 15, 2, 2, C_GREEN);
    int s = (stepPhase % 2 == 0) ? 2 : -2;
    display.fillRect(x - 5 + s, sy + 6, 2, 4, out);
    display.fillRect(x + 4 - s, sy + 6, 2, 4, out);
  }
}

void drawCowSprite(int x, int y, int dir, bool sleeping) {
  uint16_t out = 0x18C3, body = 0xF7BE;
  display.fillEllipse(x, y + 16, 20, 4, 0x528A);
  if (sleeping) {
    display.fillEllipse(x, y + 4, 19, 9, body);
    display.drawEllipse(x, y + 4, 19, 9, out);
    display.fillCircle(x - 5, y + 3, 4, 0x2945);
    display.fillCircle(x + 6, y + 4, 4, 0x2945);
    display.fillCircle(x + dir * 17, y + 1, 6, body);
    display.drawCircle(x + dir * 17, y + 1, 6, out);
    display.drawLine(x + dir * 15, y - 4, x + dir * 14, y - 10, 0xFD20);
    return;
  }
  display.fillRoundRect(x - 19, y - 11, 38, 19, 7, body);
  display.drawRoundRect(x - 19, y - 11, 38, 19, 7, out);
  display.fillCircle(x - 7, y - 4, 5, 0x2945);
  display.fillCircle(x + 6, y - 3, 4, 0x2945);
  display.fillCircle(x - 1, y + 2, 3, 0x2945);
  display.fillCircle(x + dir * 19, y - 7, 7, body);
  display.drawCircle(x + dir * 19, y - 7, 7, out);
  display.fillEllipse(x + dir * 24, y - 4, 4, 3, C_PINK);
  display.drawLine(x + dir * 16, y - 13, x + dir * 15, y - 20, 0xFD20);
  display.drawLine(x + dir * 21, y - 13, x + dir * 22, y - 20, 0xFD20);
  display.fillCircle(x + dir * 21, y - 8, 1, out);
  display.fillCircle(x + dir * 15, y + 1, 2, C_YELLOW);
  display.fillCircle(x - dir * 3, y + 8, 4, C_PINK);
  display.drawLine(x - dir * 19, y - 7, x - dir * 24, y + 3, out);
  display.fillRect(x - 14, y + 8, 3, 10, out);
  display.fillRect(x - 6, y + 8, 3, 10, out);
  display.fillRect(x + 6, y + 8, 3, 10, out);
  display.fillRect(x + 13, y + 8, 3, 10, out);
}

void drawDogSprite(int x, int y, int dir, int stepPhase, bool sleeping) {
  uint16_t fur = 0xC460, out = 0x18C3;
  display.fillEllipse(x, y + 11, 12, 3, 0x528A);
  if (sleeping) {
    display.fillEllipse(x, y + 3, 11, 6, fur);
    display.drawEllipse(x, y + 3, 11, 6, out);
    display.fillCircle(x + dir * 9, y + 1, 5, fur);
    display.drawCircle(x + dir * 9, y + 1, 5, out);
    return;
  }
  display.fillEllipse(x, y, 11, 6, fur);
  display.drawEllipse(x, y, 11, 6, out);
  display.fillCircle(x + dir * 10, y - 4, 5, fur);
  display.drawCircle(x + dir * 10, y - 4, 5, out);
  display.fillRect(x + dir * 13, y - 4, 5, 3, fur);
  display.fillCircle(x + dir * 18, y - 4, 1, out);
  display.fillRect(x + dir * 7, y - 3, 2, 6, 0x5140);
  display.fillRect(x + dir * 5, y - 3, 2, 5, C_RED);
  int tailY = (stepPhase % 2 == 0) ? -8 : -3;
  display.drawLine(x - dir * 11, y - 1, x - dir * 17, y + tailY, out);
  display.drawLine(x - dir * 11, y, x - dir * 17, y + tailY + 1, fur);
  int s = (stepPhase % 2 == 0) ? 3 : -3;
  display.fillRect(x - 6 + s, y + 5, 2, 7, out);
  display.fillRect(x + 5 - s, y + 5, 2, 7, out);
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 3 ИЗ 11): ПРАЗДНИЧНЫЕ ОТКРЫТКИ
// =========================================================================
void drawLiveHolidayPostcard(int hCode, int dayPhase) {
  unsigned long t = millis();

  if (hCode == 1) {
    display.fillRect(0, 178, 240, 62, 0xE71C);
    display.fillCircle(46, 194, 54, 0xCE79);
    display.fillCircle(196, 198, 60, 0xCE79);
    display.fillCircle(120, 206, 46, 0xDEFB);

    if (dayPhase == 0 || dayPhase == 3) {
      int sleighX = ((t / 34) % 420) - 85;
      int sleighY = 38 + (int)(sin(t / 360.0f) * 5.0f);
      display.fillRoundRect(sleighX, sleighY, 24, 9, 3, C_RED);
      display.fillCircle(sleighX + 5, sleighY - 2, 4, C_ORANGE);
      display.fillCircle(sleighX + 12, sleighY - 3, 4, C_RED);
      display.fillCircle(sleighX + 13, sleighY - 6, 3, C_WHITE);
      display.drawLine(sleighX - 3, sleighY + 10, sleighX + 27, sleighY + 10, C_YELLOW);
      display.drawLine(sleighX + 24, sleighY + 4, sleighX + 54, sleighY + 2, C_YELLOW);
      for (int rIdx = 0; rIdx < 2; rIdx++) {
        int rx = sleighX + 36 + rIdx * 16;
        int ry = sleighY + 1 - rIdx * 2 + (int)(sin(t / 180.0f + rIdx) * 2);
        display.fillEllipse(rx, ry, 5, 3, 0x8200);
        display.fillCircle(rx + 5, ry - 3, 3, 0x8200);
        display.drawLine(rx + 5, ry - 6, rx + 7, ry - 11, C_YELLOW);
        display.drawLine(rx + 4, ry - 6, rx + 2, ry - 10, C_YELLOW);
        if (rIdx == 1) display.drawPixel(rx + 8, ry - 3, C_RED);
      }

      int fwPhase1 = (t / 26) % 52;
      int fwPhase2 = ((t + 650) / 26) % 48;
      uint16_t fwCols[4] = { C_RED, C_YELLOW, C_CYAN, C_PINK };
      if (fwPhase1 < 36) {
        int fw1 = fwPhase1 + 6;
        for (int k = 0; k < 12; k++) {
          float a = k * 0.5236f;
          display.fillCircle(48 + cos(a) * fw1, 52 + sin(a) * fw1, (fwPhase1 < 26) ? 2 : 1, fwCols[(k + t / 350) % 4]);
        }
      }
      if (fwPhase2 < 32) {
        int fw2 = fwPhase2 + 6;
        for (int k = 0; k < 12; k++) {
          float a = k * 0.5236f;
          display.fillCircle(186 + cos(a) * fw2, 68 + sin(a) * fw2, (fwPhase2 < 24) ? 2 : 1, fwCols[(k + 2 + t / 350) % 4]);
        }
      }
    }

    int dropProg = (t / 65) % 140;
    if (dropProg < 108) {
      int dropY = 58 + dropProg;
      int dropX = 68 + (int)(sin(t / 340.0f) * 10.0f);
      display.fillCircle(dropX, dropY - 12, 9, C_PINK);
      display.fillRect(dropX - 9, dropY - 12, 18, 10, (dayPhase == 0) ? 0x0005 : 0x03BF);
      display.drawLine(dropX - 8, dropY - 12, dropX - 4, dropY - 2, C_LIGHT);
      display.drawLine(dropX + 8, dropY - 12, dropX + 4, dropY - 2, C_LIGHT);
      display.fillRect(dropX - 5, dropY - 2, 10, 8, C_YELLOW);
      display.drawFastVLine(dropX, dropY - 2, 8, C_RED);
    }

    display.fillRect(113, 172, 14, 18, 0x5140);
    display.fillTriangle(120, 42, 86, 92, 154, 92, 0x03E0);
    display.fillTriangle(120, 42, 120, 92, 154, 92, 0x0320);
    display.fillTriangle(120, 68, 72, 128, 168, 128, 0x04C0);
    display.fillTriangle(120, 68, 120, 128, 168, 128, 0x03E0);
    display.fillTriangle(120, 98, 58, 174, 182, 174, C_GREEN);
    display.fillTriangle(120, 98, 120, 174, 182, 174, 0x0540);
    drawStarShape(120, 36, 12 + (int)(sin(t / 220.0f) * 2.0f), C_YELLOW);

    display.fillRect(82, 174, 16, 12, C_RED);
    display.drawFastVLine(90, 174, 12, C_YELLOW);
    display.fillRect(142, 176, 14, 10, C_BLUE);
    display.drawFastHLine(142, 181, 14, C_WHITE);

    uint16_t bCols[4] = { C_RED, C_YELLOW, C_CYAN, C_PINK };
    const int bx[11] = { 108, 132, 98, 120, 142, 86, 108, 132, 154, 74, 166 };
    const int by[11] = { 78, 82, 108, 112, 108, 140, 144, 140, 144, 166, 166 };
    for (int i = 0; i < 11; i++) {
      display.fillCircle(bx[i], by[i], 4, bCols[(i + (t / 350)) % 4]);
    }

    int bob = (int)(sin(t / 340.0f) * 2.0f);
    display.fillCircle(202, 176, 15, C_LIGHT);
    display.fillCircle(202, 155 + bob, 11, C_LIGHT);
    display.fillCircle(202, 138 + bob, 8, C_LIGHT);
    display.fillRect(194, 146 + bob, 16, 4, C_RED);
    display.fillRect(196, 124 + bob, 12, 8, C_BLUE);
    display.drawFastHLine(202, 138 + bob, 8, C_ORANGE);
    display.fillCircle(199, 136 + bob, 1, C_BG);
    display.fillCircle(205, 136 + bob, 1, C_BG);
    display.drawLine(218, 132, 222, 188, 0x8200);
    display.fillTriangle(218, 134, 212, 122, 224, 122, C_YELLOW);

    for (int p = 0; p < 30; p++) {
      int px = (p * 31 + (int)(sin(t / 300.0f + p) * 10)) % 236 + 2;
      int py = ((t / 15) + p * 29) % 236;
      display.fillCircle(px, py, (p % 3 == 0) ? 2 : 1, C_WHITE);
    }
    return;
  }

  if (hCode == 2) {
    display.fillTriangle(20, 240, 120, 168, 220, 240, 0x2945);
    display.fillRect(164, 166, 16, 26, 0x5140);
    display.fillCircle(104, 166, 8, C_ORANGE);
    display.fillCircle(106, 154, 6, C_ORANGE);
    display.fillTriangle(101, 150, 103, 143, 106, 149, C_ORANGE);
    display.fillTriangle(106, 149, 109, 143, 111, 150, C_ORANGE);
    display.fillCircle(136, 166, 8, C_LIGHT);
    display.fillCircle(134, 154, 6, C_LIGHT);
    display.fillTriangle(129, 150, 131, 143, 134, 149, C_LIGHT);
    display.fillTriangle(134, 149, 137, 143, 139, 150, C_LIGHT);
    display.drawLine(112, 168, 120, 161, C_ORANGE);
    display.drawLine(128, 168, 120, 161, C_LIGHT);

    int pulse = 32 + (int)(sin(t / 220.0f) * 5.0f);
    drawHeartShape(120, 92, pulse, C_PINK);
    drawHeartShape(120, 92, pulse - 13, C_RED);
    for (int i = 0; i < 6; i++) {
      int hx = 24 + i * 38;
      int hy = 155 - ((t / 18 + i * 28) % 140);
      drawHeartShape(hx, hy, 5, (i % 2 == 0) ? C_PINK : C_YELLOW);
    }
    return;
  }

  if (hCode == 3) {
    drawStarShape(120, 126, 54, C_RED);
    drawStarShape(120, 126, 28, C_YELLOW);
    for (int j = 0; j < 2; j++) {
      int jetX = (((t / 22) + j * 180) % 380) - 50;
      int jetY = 42 + j * 22;
      display.fillTriangle(jetX + 24, jetY, jetX, jetY - 7, jetX + 5, jetY + 7, C_WHITE);
      display.drawFastHLine(max(0, jetX - 50), jetY, min(50, jetX), (j == 0) ? C_CYAN : C_RED);
    }
    return;
  }

  if (hCode == 4) {
    display.fillRect(0, 168, 240, 72, 0x0540);
    for (int f = 0; f < 4; f++) {
      int fx = 42 + f * 52;
      display.drawFastVLine(fx, 132, 42, C_GREEN);
      display.fillTriangle(fx, 154, fx - 10, 144, fx - 2, 160, C_GREEN);
      display.fillCircle(fx, 126, 11, (f % 2 == 0) ? C_PINK : C_YELLOW);
      display.fillTriangle(fx - 11, 126, fx - 5, 112, fx, 126, (f % 2 == 0) ? C_PINK : C_YELLOW);
      display.fillTriangle(fx, 126, fx + 5, 112, fx + 11, 126, (f % 2 == 0) ? C_PINK : C_YELLOW);
      display.drawPixel(fx - 3, 121, C_WHITE);
    }
    for (int b = 0; b < 2; b++) {
      int bx = 120 + (int)(sin(t / 420.0f + b * 2) * 65);
      int by = 68 + b * 24 + (int)(cos(t / 340.0f + b) * 12);
      int w = ((t / 110) % 2 == 0) ? 7 : 3;
      display.fillTriangle(bx, by, bx - w, by - 6, bx - w, by + 6, b == 0 ? C_YELLOW : C_CYAN);
      display.fillTriangle(bx, by, bx + w, by - 6, bx + w, by + 6, b == 0 ? C_YELLOW : C_CYAN);
    }
    return;
  }

  if (hCode == 5) {
    display.drawLine(158, 64, 214, 48, C_CYAN);
    display.fillCircle(186, 56, 20, C_ORANGE);
    display.drawLine(162, 63, 210, 49, C_YELLOW);
    int ry = 134 + (int)(sin(t / 320.0f) * 12.0f);
    display.fillTriangle(110, ry - 54, 90, ry - 16, 130, ry - 16, C_RED);
    display.fillRoundRect(90, ry - 16, 40, 52, 8, C_WHITE);
    display.fillTriangle(90, ry + 20, 76, ry + 40, 90, ry + 36, C_RED);
    display.fillTriangle(130, ry + 20, 144, ry + 40, 130, ry + 36, C_RED);
    display.fillCircle(110, ry + 6, 11, C_CYAN);
    display.fillTriangle(96, ry + 36, 124, ry + 36, 110, ry + 68 + (t / 45) % 18, C_ORANGE);
    return;
  }

  if (hCode == 6) {
    int r1 = (t / 20) % 58 + 8;
    int r2 = ((t + 500) / 20) % 48 + 8;
    int r3 = ((t + 1000) / 20) % 42 + 8;
    uint16_t sc[4] = { C_RED, C_YELLOW, C_ORANGE, C_WHITE };
    for (int k = 0; k < 12; k++) {
      float a = k * 0.5236f;
      display.fillCircle(74 + cos(a) * r1, 88 + sin(a) * r1, 3, sc[k % 4]);
      display.fillCircle(168 + cos(a) * r2, 108 + sin(a) * r2, 3, sc[(k + 1) % 4]);
      display.fillCircle(122 + cos(a) * r3, 152 + sin(a) * r3, 2, sc[(k + 2) % 4]);
    }
    return;
  }

  if (hCode == 8) {
    int cBob = (int)(sin(t / 320.0f) * 3.0f);
    display.fillTriangle(76, 98 + cBob, 92, 56 + cBob, 108, 98 + cBob, C_YELLOW);
    display.fillTriangle(100, 98 + cBob, 120, 46 + cBob, 140, 98 + cBob, C_YELLOW);
    display.fillTriangle(132, 98 + cBob, 148, 56 + cBob, 164, 98 + cBob, C_YELLOW);
    display.fillRoundRect(76, 94 + cBob, 88, 16, 5, C_YELLOW);
    drawHeartShape(120, 154, 28, C_PINK);
    return;
  }

  for (int b = 0; b < 3; b++) {
    int bx = 64 + b * 56;
    int by = 108 + (int)(sin(t / 380.0f + b) * 10.0f);
    uint16_t col = (b == 0) ? C_WHITE : ((b == 1) ? C_BLUE : C_RED);
    display.fillCircle(bx, by, 22, col);
    display.drawPixel(bx - 7, by - 7, C_WHITE);
    display.drawLine(bx, by + 22, bx, by + 58, C_LIGHT);
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 4А): БИОМ 0 (ЛЕСНАЯ ПОЛЯНА)
// =========================================================================
void drawClassic0_Forest(int dayPhase, const String& wMain, bool isWinter, bool isAutumn, unsigned long t) {
  drawRichSky(dayPhase, wMain, false, 194, t);

  uint16_t farCol   = isWinter ? 0x8430 : (isAutumn ? 0x7200 : ((dayPhase == 0) ? 0x0140 : 0x0360));
  uint16_t hillCol  = isWinter ? 0xB596 : (isAutumn ? ((dayPhase == 0) ? 0x4180 : 0xA340) : ((dayPhase == 0) ? 0x01E0 : 0x04A0));
  uint16_t foreCol  = isWinter ? 0xDEFB : (isAutumn ? ((dayPhase == 0) ? 0x5200 : 0xCC60) : ((dayPhase == 0) ? 0x02A0 : 0x0640));
  uint16_t treeL    = (dayPhase == 0) ? 0x0360 : 0x0640;
  uint16_t treeR    = (dayPhase == 0) ? 0x0220 : 0x0480;

  for (int fx = 2; fx < 240; fx += 14) {
    int fh = 16 + ((fx * 7) % 15);
    display.fillTriangle(fx, 156 - fh, fx - 9, 156, fx + 9, 156, farCol);
  }
  display.fillCircle(52, 192, 86, hillCol);
  display.fillCircle(188, 198, 96, hillCol);
  display.fillRect(0, 164, 240, 76, foreCol);

  display.fillRect(108, 160, 16, 10, 0x6180);
  display.drawRect(108, 160, 16, 10, 0x18C3);
  display.fillEllipse(116, 160, 9, 3, 0xB460);
  if (!isWinter) {
    display.fillRect(129, 164, 3, 6, C_WHITE);
    display.fillCircle(130, 163, 5, isAutumn ? C_ORANGE : C_RED);
    display.drawPixel(128, 162, C_WHITE);
    display.drawPixel(132, 162, C_WHITE);
    display.fillRect(137, 166, 2, 4, C_WHITE);
    display.fillCircle(138, 165, 3, isAutumn ? C_ORANGE : C_RED);
  }

  const int tx[4] = { 22, 68, 178, 218 };
  const int th[4] = { 76, 56, 78, 58 };
  for (int i = 0; i < 4; i++) {
    int x = tx[i], h = th[i], y = 170;
    display.fillRect(x - 3, y - 6, 7, 10, 0x5140);
    display.fillTriangle(x, y - h, x - 18, y - h + 26, x, y - h + 26, treeL);
    display.fillTriangle(x, y - h, x, y - h + 26, x + 18, y - h + 26, treeR);
    display.fillTriangle(x, y - h + 18, x - 22, y - 18, x, y - 18, treeL);
    display.fillTriangle(x, y - h + 18, x, y - 18, x + 22, y - 18, treeR);
    display.fillTriangle(x, y - h + 32, x - 26, y - 4, x, y - 4, treeL);
    display.fillTriangle(x, y - h + 32, x, y - 4, x + 26, y - 4, treeR);
    if (isWinter) {
      display.fillTriangle(x, y - h, x - 11, y - h + 16, x + 11, y - h + 16, C_WHITE);
    }
  }

  drawGrassAndFlowers(198, isWinter, isAutumn, dayPhase);

  if (dayPhase == 1) {
    int step = (t / 180) % 2;
    int hx = ((t / 46) % 300) - 30;
    int hopY = 204 - abs((int)(sin(t / 190.0f) * 8.0f));
    drawHareSprite(hx, hopY, 1, isWinter ? 0xF7BE : C_WHITE, step, false);
    int ex = 270 - (((t / 78) + 80) % 310);
    drawHedgehogSprite(ex, 224, -1, step, false);
  } else if (dayPhase == 2) {
    int step = (t / 230) % 2;
    int bx = 115 + (int)(sin(t / 1100.0f) * 55.0f);
    int bDir = (cos(t / 1100.0f) >= 0) ? 1 : -1;
    drawBearSprite(bx, 198 + (step == 0 ? 0 : 1), bDir, step, false);

    int sqY = 122 + (int)(sin(t / 480.0f) * 9.0f);
    display.fillCircle(26, sqY, 4, C_ORANGE);
    display.fillCircle(21, sqY - 4, 3, C_ORANGE);

    if (isAutumn) {
      for (int lf = 0; lf < 7; lf++) {
        int lx = (lf * 37 + (int)(sin(t / 460.0f + lf) * 14)) % 232 + 4;
        int ly = 86 + (((t / 42) + lf * 23) % 140);
        display.fillEllipse(lx, ly, 3, 2, (lf % 2 == 0) ? C_ORANGE : C_YELLOW);
      }
    } else if (!isWinter && wMain != "Rain") {
      for (int b = 0; b < 3; b++) {
        int bfx = 52 + b * 68 + (int)(sin(t / 460.0f + b) * 16);
        int bfy = 132 + (b % 2) * 14 + (int)(cos(t / 360.0f + b) * 9);
        int wing = ((t / 130) % 2 == 0) ? 4 : 1;
        uint16_t bCol = (b == 0) ? C_YELLOW : ((b == 1) ? C_PINK : C_CYAN);
        display.fillTriangle(bfx, bfy, bfx - wing, bfy - 4, bfx - wing, bfy + 4, bCol);
        display.fillTriangle(bfx, bfy, bfx + wing, bfy - 4, bfx + wing, bfy + 4, bCol);
      }
    }
  } else if (dayPhase == 3) {
    int step = (t / 220) % 2;
    int fx = 120 + (int)(sin(t / 950.0f) * 48.0f);
    int fDir = (cos(t / 950.0f) >= 0) ? 1 : -1;
    drawFoxSprite(fx, 206, fDir, step, false);

    if (!isWinter) {
      for (int ff = 0; ff < 6; ff++) {
        int lx = 38 + ff * 34 + (int)(sin(t / 550.0f + ff) * 10);
        int ly = 154 + (int)(cos(t / 450.0f + ff) * 8);
        display.fillCircle(lx, ly, 2, C_YELLOW);
      }
    }
  } else {
    display.fillEllipse(120, 184, 24, 6, 0x4100);
    int fl = (t / 120) % 6;
    display.fillTriangle(112, 182, 128, 182, 120, 156 - fl, C_ORANGE);
    display.fillTriangle(115, 182, 125, 182, 120, 165 - fl, C_YELLOW);
    for (int sp = 0; sp < 3; sp++) {
      int sparkY = 152 - (((t / 75) + sp * 11) % 28);
      int sparkX = 119 + (int)(sin(t / 220.0f + sp) * 6);
      display.drawPixel(sparkX, sparkY, (sp == 0) ? C_YELLOW : C_ORANGE);
    }
    if ((t / 900) % 6 != 0) {
      display.drawPixel(175, 134, C_YELLOW);
      display.drawPixel(179, 134, C_YELLOW);
    }
    drawBearSprite(54, 198, 1, 0, true);
    drawFoxSprite(186, 204, -1, 0, true);
  }
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 4Б): БИОМ 1 (ГОРЫ И ОЗЕРО)
// =========================================================================
void drawClassic1_Lake(int dayPhase, const String& wMain, bool isWinter, unsigned long t) {
  drawRichSky(dayPhase, wMain, false, 194, t);

  uint16_t mtnBack  = (dayPhase == 0) ? 0x18E5 : 0x52AA;
  uint16_t mtnFore  = (dayPhase == 0) ? 0x2968 : 0x73AE;
  uint16_t mtnShade = (dayPhase == 0) ? 0x1082 : 0x4228;

  display.fillTriangle(35, 150, 118, 36, 205, 150, mtnBack);
  display.fillTriangle(118, 36, 134, 150, 205, 150, mtnShade);
  display.fillTriangle(118, 36, 92, 74, 144, 74, C_WHITE);

  display.fillTriangle(-5, 150, 66, 52, 140, 150, mtnFore);
  display.fillTriangle(66, 52, 82, 150, 140, 150, mtnShade);
  display.fillTriangle(105, 150, 176, 46, 245, 150, mtnFore);
  display.fillTriangle(176, 46, 192, 150, 245, 150, mtnShade);
  display.fillTriangle(66, 52, 46, 82, 86, 82, C_WHITE);
  display.fillTriangle(176, 46, 154, 78, 198, 78, C_WHITE);

  display.fillRect(143, 106, 9, 44, isWinter ? 0x9EFD : C_CYAN);
  if (!isWinter) {
    int foam = (t / 120) % 6;
    display.drawFastVLine(146, 108 + foam, 38 - foam, C_WHITE);
    display.fillCircle(147, 149, 6, C_WHITE);
    display.drawPixel(140, 145 - (foam % 4), C_WHITE);
    display.drawPixel(154, 144 - ((foam + 2) % 4), C_WHITE);
  }

  if (dayPhase == 2 && wMain != "Rain") {
    float eAng = t / 1100.0f;
    int ex = 118 + (int)(sin(eAng) * 52);
    int ey = 30 + (int)(cos(eAng) * 7);
    int ew = ((t / 240) % 2 == 0) ? 3 : -3;
    display.drawLine(ex - 9, ey + ew, ex, ey, C_BG);
    display.drawLine(ex, ey, ex + 9, ey + ew, C_BG);
  }

  uint16_t lakeCol = isWinter ? 0x9EFD : ((dayPhase == 0) ? 0x0846 : ((dayPhase == 3) ? 0x6188 : 0x0356));
  display.fillRect(0, 150, 240, 90, lakeCol);

  if (!isWinter) {
    if (wMain != "Rain") {
      uint16_t reflCol = (dayPhase == 2) ? C_WHITE : C_YELLOW;
      for (int rw = 0; rw < 5; rw++) {
        int ry = 156 + rw * 14;
        int rx = 186 + (int)(sin(t / 420.0f + rw) * 6);
        display.drawFastHLine(rx, ry, 18 - rw * 2, reflCol);
      }
    }
    for (int w = 0; w < 6; w++) {
      int wy = 158 + w * 13;
      int wx = ((w * 48 + (t / 85)) % 280) - 40;
      display.drawFastHLine(wx, wy, 32, (dayPhase == 3) ? C_ORANGE : C_CYAN);
    }
  } else {
    display.drawLine(45, 175, 85, 205, C_WHITE);
    display.drawLine(140, 168, 175, 195, C_WHITE);
  }

  uint16_t shoreCol = isWinter ? 0xDEFB : ((dayPhase == 0) ? 0x0220 : 0x04A0);
  display.fillEllipse(26, 234, 52, 24, shoreCol);
  display.drawEllipse(26, 234, 52, 24, 0x18C3);
  display.fillCircle(64, 232, 6, 0x6B6D);
  for (int rIdx = 0; rIdx < 3; rIdx++) {
    int rx = 10 + rIdx * 8;
    display.drawFastVLine(rx, 202 - rIdx * 3, 26 + rIdx * 3, isWinter ? C_LIGHT : 0x05E0);
    display.fillRect(rx - 1, 200 - rIdx * 3, 3, 6, 0x6180);
  }

  if (!isWinter) {
    if (dayPhase == 1) {
      display.drawFastVLine(38, 206, 14, C_ORANGE);
      display.fillEllipse(40, 202, 7, 4, C_WHITE);
      display.drawEllipse(40, 202, 7, 4, 0x18C3);
      display.drawLine(45, 200, 49, 191, C_WHITE);
      display.fillCircle(50, 190, 3, C_WHITE);
      display.drawLine(52, 190, 58, 191, C_ORANGE);

      unsigned long fishT = t % 5200UL;
      if (fishT < 1100UL) {
        int fx = 155 - (int)(fishT / 28);
        int fy = 192 - (int)(sin((fishT / 1100.0f) * PI) * 20.0f);
        display.fillEllipse(fx, fy, 8, 4, C_ORANGE);
        display.drawEllipse(fx, fy, 8, 4, 0x18C3);
        display.fillTriangle(fx + 7, fy, fx + 13, fy - 4, fx + 13, fy + 4, C_ORANGE);
      }
    } else if (dayPhase == 2) {
      unsigned long cyc = t % 16000UL;
      if (cyc < 12000UL) {
        int boatX = -35 + (int)((cyc * 290UL) / 12000UL);
        int bob = (int)(sin(t / 400.0f) * 1.5f);
        display.fillTriangle(boatX - 18, 174 + bob, boatX + 18, 174 + bob, boatX + 12, 183 + bob, 0x8200);
        display.fillTriangle(boatX, 148 + bob, boatX, 173 + bob, boatX + 17, 173 + bob, C_WHITE);
        display.fillTriangle(boatX, 148 + bob, boatX - 8, 152 + bob, boatX, 155 + bob, C_RED);
      }
    } else if (dayPhase == 3) {
      int bob = (int)(sin(t / 420.0f) * 2.0f);
      int bx = 86;
      display.fillTriangle(bx - 20, 188 + bob, bx + 20, 188 + bob, bx + 14, 197 + bob, 0x8200);
      display.fillRect(bx - 4, 180 + bob, 6, 8, C_BLUE);
      display.drawFastVLine(bx + 16, 174 + bob, 14, C_LIGHT);
      display.fillCircle(bx + 16, 173 + bob, 3, C_YELLOW);
    } else {
      unsigned long nessT = t % 14000UL;
      if (nessT < 6000UL) {
        int nx = 148;
        int rise = (int)(sin((nessT / 6000.0f) * PI) * 8.0f);
        display.fillCircle(nx - 18, 206 - rise / 2, 6, 0x0540);
        display.fillCircle(nx, 204 - rise / 2, 7, 0x0540);
        display.drawLine(nx + 16, 206, nx + 22, 196 - rise, 0x0540);
        display.drawLine(nx + 17, 206, nx + 23, 196 - rise, 0x0540);
        display.fillCircle(nx + 24, 196 - rise, 4, 0x0540);
        display.drawPixel(nx + 25, 195 - rise, C_YELLOW);
      }
    }
  }
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 5А): БИОМ 2 (ПУСТЫНЯ И ОАЗИС)
// =========================================================================
void drawClassic2_Desert(int dayPhase, const String& wMain, unsigned long t) {
  drawRichSky(dayPhase, wMain, false, 194, t);

  uint16_t sandBack = (dayPhase == 0) ? 0x6200 : ((dayPhase == 3) ? 0xD340 : 0xECA0);
  uint16_t sandFore = (dayPhase == 0) ? 0x82C0 : ((dayPhase == 3) ? 0xEC40 : 0xFE60);
  uint16_t pyrLight = (dayPhase == 0) ? 0x7280 : 0xFD60;
  uint16_t pyrDark  = (dayPhase == 0) ? 0x4180 : 0xB3A0;
  uint16_t out      = 0x18C3;

  display.fillTriangle(24, 152, 82, 70, 140, 152, pyrLight);
  display.fillTriangle(82, 70, 96, 152, 140, 152, pyrDark);
  for (int py = 92; py < 150; py += 12) {
    int hw = ((py - 70) * 58) / 82;
    display.drawFastHLine(82 - hw, py, hw * 2, pyrDark);
  }
  display.fillTriangle(116, 152, 158, 94, 200, 152, pyrLight);
  display.fillTriangle(158, 94, 168, 152, 200, 152, pyrDark);

  display.fillCircle(50, 208, 76, sandBack);
  display.fillCircle(195, 214, 84, sandBack);
  display.fillRect(0, 168, 240, 72, sandFore);
  // Рельефная рябь песка на барханах
  display.drawFastHLine(24, 224, 38, sandBack);
  display.drawFastHLine(96, 212, 46, sandBack);

  // Оазис с бликом, кокосы и две пальмы
  display.fillEllipse(196, 198, 36, 11, (dayPhase == 0) ? 0x0255 : C_CYAN);
  display.drawEllipse(196, 198, 36, 11, C_WHITE);
  display.drawFastHLine(184, 197, 22, C_WHITE);
  for (int pIdx = 0; pIdx < 2; pIdx++) {
    int px = (pIdx == 0) ? 168 : 222;
    int py = (pIdx == 0) ? 188 : 192;
    int ph = (pIdx == 0) ? 46 : 38;
    display.fillRect(px - 2, py - ph, 5, ph, 0x6180);
    display.drawRect(px - 2, py - ph, 5, ph, out);
    uint16_t leafCol = (dayPhase == 0) ? 0x0320 : C_GREEN;
    display.drawLine(px, py - ph, px - 17, py - ph + 8, leafCol);
    display.drawLine(px, py - ph + 1, px - 17, py - ph + 9, leafCol);
    display.drawLine(px, py - ph, px + 17, py - ph + 8, leafCol);
    display.drawLine(px, py - ph + 1, px + 17, py - ph + 9, leafCol);
    display.drawLine(px, py - ph, px - 12, py - ph - 8, leafCol);
    display.drawLine(px, py - ph, px + 12, py - ph - 8, leafCol);
    display.fillCircle(px - 2, py - ph + 3, 2, 0x5140);
    display.fillCircle(px + 3, py - ph + 3, 2, 0x5140);
  }

  // Ветвистый кактус с контуром и колючками слева
  uint16_t cacCol = (dayPhase == 0) ? 0x0320 : C_GREEN;
  display.fillRoundRect(20, 186, 8, 28, 3, cacCol);
  display.drawRoundRect(20, 186, 8, 28, 3, out);
  display.fillRoundRect(13, 194, 7, 5, 2, cacCol);
  display.fillRoundRect(13, 189, 4, 9, 2, cacCol);
  display.fillRoundRect(28, 197, 7, 5, 2, cacCol);
  display.fillRoundRect(31, 191, 4, 10, 2, cacCol);

  if (wMain == "Rain") {
    for (int s = 0; s < 28; s++) {
      int sx = 240 - (((t / 8) + s * 37) % 240);
      int sy = 70 + ((s * 29 + (int)(sin(t / 260.0f + s) * 8)) % 165);
      display.drawFastHLine(sx, sy, 12, C_YELLOW);
    }
    return;
  }

  if (dayPhase == 1) {
    int step = (t / 180) % 2;
    int fx = 265 - ((t / 46) % 300);
    drawFoxSprite(fx, 214, -1, step, false);
    display.drawLine(fx - 12, 200, fx - 9, 190, C_YELLOW);
    display.drawLine(fx - 14, 200, fx - 14, 190, C_YELLOW);

    int lx = ((t / 35) % 280) - 20;
    display.fillEllipse(lx, 228, 7, 2, C_GREEN);
    display.drawLine(lx - 7, 228, lx - 14, 227 + (step * 2 - 1), C_GREEN);
  } else if (dayPhase == 2) {
    int hx = 280 - ((t / 58) % 340);
    int hy = 46 + (int)(sin(t / 340.0f) * 5.0f);
    int hw = ((t / 220) % 2 == 0) ? 4 : -3;
    display.drawLine(hx - 10, hy + hw, hx, hy, 0x5140);
    display.drawLine(hx, hy, hx + 10, hy + hw, 0x5140);

    unsigned long cyc = t % 18000UL;
    if (cyc < 14000UL) {
      int step = (t / 220) % 2;
      int cx0 = -95 + (int)((cyc * 375UL) / 14000UL);
      for (int c = 0; c < 2; c++) {
        int cx = cx0 + c * 56;
        int cy = 178 + (step == c ? 0 : 1);
        uint16_t camCol = 0xB420;
        display.fillEllipse(cx, cy + 15, 16, 3, sandBack);
        display.fillEllipse(cx, cy, 16, 7, camCol);
        display.drawEllipse(cx, cy, 16, 7, out);
        display.fillCircle(cx - 5, cy - 7, 5, camCol);
        display.drawCircle(cx - 5, cy - 7, 5, out);
        display.fillCircle(cx + 5, cy - 7, 5, camCol);
        display.drawCircle(cx + 5, cy - 7, 5, out);
        display.drawLine(cx + 14, cy - 2, cx + 21, cy - 11, camCol);
        display.drawLine(cx + 15, cy - 2, cx + 22, cy - 11, out);
        display.fillEllipse(cx + 23, cy - 12, 5, 3, camCol);
        display.drawEllipse(cx + 23, cy - 12, 5, 3, out);
        int legOff = (step == 0) ? 2 : -2;
        display.drawFastVLine(cx - 10 + legOff, cy + 6, 10, out);
        display.drawFastVLine(cx - 4 - legOff, cy + 6, 10, out);
        display.drawFastVLine(cx + 5 + legOff, cy + 6, 10, out);
        display.drawFastVLine(cx + 11 - legOff, cy + 6, 10, out);
      }
      display.drawLine(cx0 + 23, 169, cx0 + 40, 177, 0x6180);
    }
  } else if (dayPhase == 3) {
    display.fillTriangle(86, 198, 110, 174, 134, 198, C_RED);
    display.drawTriangle(86, 198, 110, 174, 134, 198, out);
    display.fillTriangle(104, 198, 110, 184, 116, 198, C_BG);
    int fl = (t / 120) % 5;
    display.fillTriangle(140, 198, 152, 198, 146, 180 - fl, C_ORANGE);
    display.fillTriangle(143, 198, 149, 198, 146, 186 - fl, C_YELLOW);
  } else {
    int carpX = ((t / 52) % 340) - 55;
    int carpY = 52 + (int)(sin(t / 400.0f) * 5.0f);
    display.fillRoundRect(carpX - 18, carpY, 36, 5, 2, C_PURPLE);
    display.drawFastHLine(carpX - 20, carpY + 2, 40, C_YELLOW);
    display.fillCircle(carpX + 4, carpY - 4, 4, C_CYAN);
    display.fillCircle(carpX + 20, carpY + 4, 2, C_YELLOW);
  }
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 5Б): БИОМ 3 (МЕГАПОЛИС)
// =========================================================================
void drawClassic3_City(int dayPhase, const String& wMain, unsigned long t) {
  drawRichSky(dayPhase, wMain, false, 194, t);

  display.fillRect(0, 190, 240, 50, 0x1082);

  if (dayPhase == 0) {
    int beamX = 110 + (int)(sin(t / 700.0f) * 65.0f);
    display.drawLine(24, 66, beamX - 10, 4, C_CYAN);
    display.drawLine(24, 66, beamX, 4, C_WHITE);
    display.drawLine(24, 66, beamX + 10, 4, C_CYAN);

    int scX = ((t / 45) % 340) - 55;
    int scY = 28 + (int)(sin(t / 340.0f) * 4.0f);
    display.fillTriangle(scX - 4, scY - 4, scX - 28, scY - 11, scX - 25, scY + 5, C_RED);
    display.fillRoundRect(scX - 6, scY - 5, 22, 10, 4, C_CYAN);
    display.fillCircle(scX + 19, scY - 4, 6, C_CYAN);
    display.fillTriangle(scX + 15, scY - 9, scX + 17, scY - 17, scX + 20, scY - 9, C_CYAN);
  } else if (dayPhase == 1 && wMain != "Rain") {
    int hx = 280 - ((t / 36) % 340);
    display.fillEllipse(hx, 26, 12, 6, C_ORANGE);
    display.drawFastHLine(hx + 10, 26, 14, C_ORANGE);
    int rotor = ((t / 60) % 2 == 0) ? 16 : 6;
    display.drawFastHLine(hx - rotor, 18, rotor * 2, C_WHITE);
  } else if (dayPhase == 2 && wMain != "Rain") {
    int px = ((t / 42) % 360) - 60;
    display.fillRoundRect(px, 20, 24, 5, 2, C_WHITE);
    display.fillTriangle(px + 8, 20, px + 14, 13, px + 16, 20, C_LIGHT);
    display.drawFastHLine(max(0, px - 45), 22, min(45, max(0, px)), C_WHITE);
  }

  int gzY = 108 + (int)(sin(t / 650.0f) * 3.0f);
  display.fillRoundRect(96, gzY, 44, 68, 9, 0x0320);
  display.fillTriangle(94, gzY + 18, 84, gzY + 25, 96, gzY + 32, C_GREEN);
  display.fillTriangle(94, gzY + 36, 84, gzY + 43, 96, gzY + 50, C_GREEN);
  display.fillTriangle(100, gzY + 2, 107, gzY - 14, 114, gzY + 2, 0x0320);
  display.fillTriangle(122, gzY + 2, 129, gzY - 14, 136, gzY + 2, 0x0320);
  display.fillCircle(109, gzY + 16, 4, C_YELLOW);
  display.fillCircle(127, gzY + 16, 4, C_YELLOW);

  const int bx[5] = { 4, 52, 102, 152, 198 };
  const int bw[5] = { 44, 46, 46, 42, 38 };
  const int bh[5] = { 126, 158, 104, 164, 134 };
  uint16_t bCol  = (dayPhase == 0) ? 0x18E5 : 0x3186;
  uint16_t bSide = (dayPhase == 0) ? 0x1082 : 0x2104;

  float slowWave = t / 2200.0f;
  for (int i = 0; i < 5; i++) {
    int yTop = 192 - bh[i];
    display.fillRect(bx[i], yTop, bw[i] - 7, bh[i], bCol);
    display.fillRect(bx[i] + bw[i] - 7, yTop + 4, 7, bh[i] - 4, bSide);
    display.drawFastHLine(bx[i], yTop, bw[i] - 7, C_LIGHT);

    if (i == 1 || i == 3) {
      int ax = bx[i] + (bw[i] - 7) / 2;
      display.drawFastVLine(ax, yTop - 20, 20, C_LIGHT);
      if ((t / 450) % 2 == 0) display.fillCircle(ax, yTop - 21, 2, C_RED);
    }

    for (int wy = yTop + 9; wy < 184; wy += 13) {
      for (int wx = bx[i] + 6; wx < bx[i] + bw[i] - 13; wx += 10) {
        float phaseSeed = (wx * 0.73f) + (wy * 1.19f) + (i * 2.37f);
        float wVal = sin(slowWave * 0.35f + phaseSeed) + 0.5f * cos(slowWave * 0.17f - phaseSeed * 0.6f);
        bool lit = (dayPhase == 0) ? (wVal > 0.65f) : (wVal > -0.25f);
        uint16_t winCol = (dayPhase == 0 || dayPhase == 3 || wMain != "Clear") ? C_YELLOW : C_CYAN;
        display.fillRect(wx, wy, 6, 8, lit ? winCol : 0x1082);
      }
    }
  }

  display.fillRect(0, 192, 240, 32, C_GRAY);
  for (int lx = 6; lx < 240; lx += 22) display.drawFastHLine(lx, 207, 11, C_LIGHT);

  bool lightsOn = (dayPhase == 0 || dayPhase == 3 || wMain == "Rain");

  int car1 = ((t / 34) % 340) - 50;
  display.fillRoundRect(car1, 197, 22, 7, 2, C_YELLOW);
  display.fillRoundRect(car1 + 4, 193, 12, 5, 2, C_ORANGE);
  display.fillCircle(car1 + 5, 204, 3, C_BG);
  display.fillCircle(car1 + 17, 204, 3, C_BG);
  if (lightsOn) display.drawLine(car1 + 22, 199, car1 + 36, 198, C_YELLOW);

  if (dayPhase == 3) {
    int cop1 = (((t / 34) + 220) % 340) - 50;
    display.fillRoundRect(cop1, 197, 23, 7, 2, C_WHITE);
    display.fillRoundRect(cop1 + 5, 193, 12, 5, 2, C_BLUE);
    display.fillCircle(cop1 + 5, 204, 3, C_BG);
    display.fillCircle(cop1 + 18, 204, 3, C_BG);
    uint16_t sirenCol = ((t / 130) % 2 == 0) ? C_RED : C_BLUE;
    display.fillRect(cop1 + 9, 190, 5, 3, sirenCol);
    display.drawLine(cop1 + 23, 199, cop1 + 36, 199, C_WHITE);
  }

  int car2 = 280 - ((t / 38) % 340);
  if (dayPhase == 1) {
    display.fillRoundRect(car2, 210, 34, 10, 2, C_CYAN);
    display.fillRect(car2 + 3, 212, 8, 4, C_WHITE);
    display.fillRect(car2 + 13, 212, 8, 4, C_WHITE);
    display.fillRect(car2 + 23, 212, 8, 4, C_WHITE);
    display.fillCircle(car2 + 7, 220, 3, C_BG);
    display.fillCircle(car2 + 27, 220, 3, C_BG);
  } else {
    display.fillRoundRect(car2, 213, 23, 7, 2, C_RED);
    display.fillRoundRect(car2 + 6, 209, 12, 5, 2, C_ORANGE);
    display.fillCircle(car2 + 5, 220, 3, C_BG);
    display.fillCircle(car2 + 18, 220, 3, C_BG);
    if (lightsOn) display.drawLine(car2 - 1, 215, car2 - 16, 215, C_YELLOW);
  }
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 6А): БИОМ 4 (УЮТНАЯ ДЕРЕВНЯ)
// =========================================================================
void drawClassic4_Village(int dayPhase, const String& wMain, bool isWinter, bool isAutumn, unsigned long t) {
  drawRichSky(dayPhase, wMain, false, 194, t);

  uint16_t hillCol   = isWinter ? 0xB596 : (isAutumn ? 0x8200 : ((dayPhase == 0) ? 0x0180 : 0x0420));
  uint16_t groundCol = isWinter ? 0xDEFB : (isAutumn ? ((dayPhase == 0) ? 0x4180 : 0xB3A0) : ((dayPhase == 0) ? 0x0220 : 0x0540));
  display.fillCircle(60, 175, 65, hillCol);
  display.fillCircle(190, 180, 72, hillCol);
  display.fillRect(0, 154, 240, 86, groundCol);

  // Ветряная мельница слева
  display.fillTriangle(12, 158, 48, 158, 30, 96, 0x6180);
  display.drawTriangle(12, 158, 48, 158, 30, 96, 0x18C3);
  float mAngle = (dayPhase == 0) ? 0.4f : (t / (dayPhase == 3 ? 1300.0f : 680.0f));
  for (int k = 0; k < 4; k++) {
    float a = mAngle + k * 1.5708f;
    int tipX = 30 + (int)(cos(a) * 26);
    int tipY = 104 + (int)(sin(a) * 26);
    int sideX = tipX + (int)(cos(a + 1.5708f) * 5);
    int sideY = tipY + (int)(sin(a + 1.5708f) * 5);
    display.drawLine(30, 104, tipX, tipY, C_YELLOW);
    display.drawLine(tipX, tipY, sideX, sideY, C_ORANGE);
    display.drawLine(30 + (int)(cos(a) * 12), 104 + (int)(sin(a) * 12), sideX, sideY, C_ORANGE);
  }
  display.fillCircle(30, 104, 3, C_WHITE);

  // Бревенчатая изба с резными наличниками и дымом из трубы
  display.fillRect(68, 112, 86, 50, 0x8200);
  display.drawRect(68, 112, 86, 50, 0x18C3);
  for (int logY = 118; logY < 160; logY += 7) display.drawFastHLine(68, logY, 86, 0x5140);
  display.fillTriangle(58, 112, 111, 74, 164, 112, isWinter ? 0xF7BE : C_RED);
  display.drawTriangle(58, 112, 111, 74, 164, 112, 0x18C3);
  display.fillCircle(111, 96, 5, C_YELLOW);
  display.fillRect(134, 78, 12, 24, C_RED);

  int smokeCount = isWinter ? 5 : 4;
  for (int sm = 0; sm < smokeCount; sm++) {
    int sy = 72 - ((t / 120 + sm * 10) % 44);
    int sx = 140 + (int)(sin(t / 360.0f + sm) * 6);
    display.fillCircle(sx, sy, 3 + (sm % 3), C_LIGHT);
  }
  uint16_t winGlow = (dayPhase == 0 || dayPhase == 3 || wMain == "Rain") ? C_YELLOW : C_CYAN;
  display.drawRect(94, 122, 32, 26, C_WHITE);
  display.fillRect(96, 124, 28, 22, winGlow);
  display.drawFastVLine(110, 124, 22, 0x6180);
  display.drawFastHLine(96, 135, 28, 0x6180);

  // Колодец-журавль справа от избы
  display.fillRect(172, 148, 18, 12, 0x6180);
  display.drawFastVLine(186, 128, 22, 0x5140);
  display.drawLine(174, 134, 198, 122, 0x8200);
  display.drawFastVLine(176, 134, 10, C_LIGHT);
  display.fillRect(174, 143, 4, 4, C_CYAN);

  // Частокол, подсолнух / снеговик и петух на заборе
  for (int fx = 10; fx <= 228; fx += 15) display.fillRect(fx, 148, 3, 18, 0x7280);
  display.drawFastHLine(8, 152, 224, 0x7280);
  display.drawFastHLine(8, 160, 224, 0x7280);

  if (!isWinter) {
    display.drawFastVLine(58, 136, 22, C_GREEN);
    display.fillCircle(58, 134, 5, C_YELLOW);
    display.fillCircle(58, 134, 2, 0x5140);
  } else {
    display.fillCircle(54, 156, 7, C_WHITE);
    display.drawCircle(54, 156, 7, 0x18C3);
    display.fillCircle(54, 146, 5, C_WHITE);
    display.drawCircle(54, 146, 5, 0x18C3);
    display.fillRect(50, 138, 8, 4, C_RED);
  }

  display.fillCircle(204, 142, 6, C_ORANGE);
  display.fillCircle(208, 136, 4, C_ORANGE);
  display.fillRect(207, 130, 4, 2, C_RED);
  display.fillTriangle(212, 135, 216, 137, 212, 138, C_YELLOW);
  display.drawLine(198, 141, 192, 134, C_YELLOW);
  if (dayPhase == 1 && ((t / 250) % 2 == 0)) {
    display.drawLine(201, 140, 206, 136, C_RED);
  }

  display.drawFastVLine(224, 118, 48, C_GRAY);
  display.fillCircle(224, 116, 5, (dayPhase == 0 || dayPhase == 3) ? C_YELLOW : C_LIGHT);

  drawGrassAndFlowers(210, isWinter, isAutumn, dayPhase);

  int dogStep = (t / 180) % 2;
  if (dayPhase == 0) {
    drawCowSprite(156, 198, -1, true);
    drawDogSprite(82, 212, 1, 0, true);
    if (!isWinter) {
      for (int ff = 0; ff < 5; ff++) {
        int lx = 40 + ff * 40 + (int)(sin(t / 520.0f + ff) * 10);
        int ly = 175 + (int)(cos(t / 440.0f + ff) * 8);
        display.fillCircle(lx, ly, 2, C_YELLOW);
      }
    }
  } else if (dayPhase == 1) {
    int dogX = 72 + (int)(sin(t / 700.0f) * 28);
    int dogDir = (cos(t / 700.0f) >= 0) ? 1 : -1;
    drawDogSprite(dogX, 214, dogDir, dogStep, false);
    drawCowSprite(162, 196, -1, false);
  } else if (dayPhase == 2) {
    unsigned long cyc = t % 18000UL;
    bool ufoActive = (cyc >= 4500UL && cyc < 15000UL);

    if (!ufoActive) {
      int dogX = 76 + (int)(sin(t / 550.0f) * 26);
      int dogDir = (cos(t / 550.0f) >= 0) ? 1 : -1;
      drawDogSprite(dogX, 214, dogDir, dogStep, false);
    } else {
      int jumpY = ((t / 160) % 2 == 0) ? 4 : 0;
      drawDogSprite(112, 214 - jumpY, 1, dogStep, false);
      if ((t / 220) % 2 == 0) {
        display.drawLine(131, 204 - jumpY, 138, 199 - jumpY, C_WHITE);
        display.drawLine(131, 208 - jumpY, 139, 208 - jumpY, C_WHITE);
        display.drawLine(131, 212 - jumpY, 138, 216 - jumpY, C_YELLOW);
      }
    }

    if (cyc < 4500UL) {
      drawCowSprite(162, 196, -1, false);
    } else if (cyc < 7500UL) {
      int ufoX = 275 - (int)((cyc - 4500UL) * 113UL / 3000UL);
      drawCowSprite(162, 196, -1, false);
      display.fillEllipse(ufoX, 50, 26, 8, C_LIGHT);
      display.fillCircle(ufoX, 45, 11, C_CYAN);
    } else if (cyc < 12000UL) {
      int lift = (int)((cyc - 7500UL) * 136UL / 4500UL);
      for (int bLine = -24; bLine <= 24; bLine += 4) {
        display.drawLine(162, 54, 162 + bLine, 206, 0x05BF);
      }
      int ringY = 202 - ((t / 16) % 142);
      display.drawFastHLine(148, ringY, 28, C_CYAN);
      if (lift < 124) drawCowSprite(162, 196 - lift, -1, false);
      display.fillEllipse(162, 50, 26, 8, C_LIGHT);
      display.fillCircle(162, 45, 11, C_CYAN);
    } else if (cyc < 15000UL) {
      int ufoX = 162 - (int)((cyc - 12000UL) * 207UL / 3000UL);
      display.fillEllipse(ufoX, 50, 26, 8, C_LIGHT);
      display.fillCircle(ufoX, 45, 11, C_CYAN);
    }
  } else {
    unsigned long cyc = t % 18000UL;
    int dogX = 82 + (int)(sin(t / 650.0f) * 20);
    int dogDir = (cos(t / 650.0f) >= 0) ? 1 : -1;
    drawDogSprite(dogX, 214, dogDir, dogStep, false);

    if (cyc < 3000UL) {
      int ufoX = -45 + (int)(cyc * 207UL / 3000UL);
      display.fillEllipse(ufoX, 50, 26, 8, C_LIGHT);
      display.fillCircle(ufoX, 45, 11, C_CYAN);
    } else if (cyc < 7500UL) {
      int drop = (int)((cyc - 3000UL) * 136UL / 4500UL);
      for (int bLine = -24; bLine <= 24; bLine += 4) {
        display.drawLine(162, 54, 162 + bLine, 206, 0x05BF);
      }
      int ringY = 58 + ((t / 16) % 142);
      display.drawFastHLine(148, ringY, 28, C_CYAN);
      drawCowSprite(162, 60 + drop, -1, false);
      display.fillEllipse(162, 50, 26, 8, C_LIGHT);
      display.fillCircle(162, 45, 11, C_CYAN);
    } else if (cyc < 10500UL) {
      int ufoX = 162 + (int)((cyc - 7500UL) * 113UL / 3000UL);
      drawCowSprite(162, 196, -1, false);
      display.fillEllipse(ufoX, 50, 26, 8, C_LIGHT);
      display.fillCircle(ufoX, 45, 11, C_CYAN);
    } else {
      drawCowSprite(162, 196, -1, false);
    }
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 6Б): КОСМОС И МОРСКОЙ МАЯК
// =========================================================================
void drawClassic5_Space(unsigned long t) {
  drawRichSky(0, "Clear", true, 194, t);

  // Туманность и окольцованная планета со светотенью
  display.fillCircle(56, 56, 26, 0x2008);
  display.fillCircle(66, 62, 18, 0x082A);

  display.drawLine(136, 78, 160, 66, C_CYAN);
  display.drawLine(198, 54, 218, 54, C_CYAN);
  display.fillCircle(178, 66, 27, C_ORANGE);
  display.fillCircle(171, 59, 20, C_YELLOW);
  display.drawLine(136, 78, 218, 54, C_CYAN);
  display.drawLine(138, 80, 216, 56, C_LIGHT);

  // Поочерёдный орбитальный трафик без наложений (цикл 24 с)
  unsigned long cyc = t % 24000UL;
  if (cyc < 6000UL) {
    int comX = 280 - (int)((cyc * 340UL) / 6000UL);
    int comY = 92 + (int)((cyc * 18UL) / 6000UL);
    display.drawLine(comX, comY, comX + 34, comY - 12, C_CYAN);
    display.drawLine(comX + 2, comY + 1, comX + 26, comY - 7, C_WHITE);
    display.fillCircle(comX, comY, 4, C_WHITE);
  } else if (cyc >= 8000UL && cyc < 15000UL) {
    int ux = 280 - (int)(((cyc - 8000UL) * 340UL) / 7000UL);
    int uy = 104 + (int)(sin(t / 420.0f) * 5.0f);
    display.fillEllipse(ux, uy, 24, 8, C_LIGHT);
    display.drawEllipse(ux, uy, 24, 8, 0x18C3);
    display.drawCircle(ux, uy - 7, 12, C_CYAN);
    display.fillEllipse(ux, uy - 5, 7, 4, C_WHITE);
  } else if (cyc >= 17000UL) {
    int ax = -45 + (int)(((cyc - 17000UL) * 330UL) / 7000UL);
    int ay = 116 + (int)(cos(t / 400.0f) * 5.0f);
    display.fillTriangle(ax - 11, ay, ax - 22 - ((t / 80) % 6), ay - 4, ax - 22 - ((t / 80) % 6), ay + 4, C_ORANGE);
    display.fillRoundRect(ax - 8, ay - 6, 16, 11, 4, C_WHITE);
    display.fillCircle(ax + 11, ay - 3, 7, C_CYAN);
    display.fillTriangle(ax + 7, ay - 9, ax + 9, ay - 16, ax + 11, ay - 9, C_WHITE);
    display.fillTriangle(ax + 11, ay - 9, ax + 13, ay - 16, ax + 15, ay - 9, C_WHITE);
  }

  // Поверхность Луны, кратеры, база и луноход
  display.fillCircle(120, 260, 108, 0x2968);
  display.drawCircle(120, 260, 108, 0x6B6D);
  display.fillCircle(68, 184, 11, 0x18E5);
  display.drawCircle(68, 184, 12, 0x4A69);
  display.fillCircle(168, 190, 15, 0x18E5);
  display.drawCircle(168, 190, 16, 0x4A69);

  display.fillTriangle(32, 178, 42, 148, 52, 178, C_PINK);
  display.fillTriangle(46, 178, 55, 156, 64, 178, C_CYAN);
  display.drawFastVLine(42, 138, 10, C_WHITE);
  if ((t / 400) % 2 == 0) display.fillCircle(42, 137, 2, C_YELLOW);

  int rovX = 120 + (int)(sin(t / 1200.0f) * 46.0f);
  int rovDir = (cos(t / 1200.0f) >= 0) ? 1 : -1;
  display.fillRoundRect(rovX - 13, 158, 26, 11, 3, C_LIGHT);
  display.fillRect(rovX - 8, 154, 16, 3, C_BLUE);
  display.fillCircle(rovX - 7, 171, 4, C_GRAY);
  display.fillCircle(rovX + 7, 171, 4, C_GRAY);
  display.drawFastVLine(rovX - rovDir * 7, 148, 10, C_CYAN);
  display.fillCircle(rovX - rovDir * 7, 147, 2, C_RED);
  display.fillCircle(rovX + rovDir * 10, 161, 2, C_YELLOW);
  display.drawLine(rovX + rovDir * 13, 161, rovX + rovDir * 29, 165, C_YELLOW);
}

void drawBiome0_Lighthouse(int dayPhase, const String& wMain, bool isWinter, unsigned long t) {
  drawRichSky(dayPhase, wMain, false, 46, t);

  uint16_t seaCol = (dayPhase == 0) ? 0x0846 : ((wMain == "Rain") ? 0x2968 : 0x0356);
  display.fillRect(0, 115, 240, 62, seaCol);

  int bob = (int)(sin(t / 340.0f) * 2.0f);

  if (dayPhase == 1 || dayPhase == 2) {
    unsigned long cyc = t % 15000UL;
    int shipKind = (t / 15000UL) % 3;
    if (cyc < 11000UL) {
      int sx = -45 + (int)((cyc * 235UL) / 11000UL);
      if (shipKind == 0) {
        display.fillTriangle(sx, 128 + bob, sx + 26, 128 + bob, sx + 20, 134 + bob, 0x8200);
        display.fillRect(sx + 10, 122 + bob, 4, 6, C_YELLOW);
        display.drawLine(sx + 13, 123 + bob, sx + 24, 115 + bob, C_WHITE);
      } else if (shipKind == 1) {
        display.fillTriangle(sx, 127 + bob, sx + 34, 127 + bob, sx + 26, 135 + bob, C_WHITE);
        display.fillTriangle(sx + 16, 100 + bob, sx + 16, 125 + bob, sx + 32, 125 + bob, C_WHITE);
        display.fillTriangle(sx + 14, 106 + bob, sx + 14, 125 + bob, sx + 4, 125 + bob, C_CYAN);
      } else {
        display.fillRoundRect(sx, 124 + bob, 36, 10, 3, C_WHITE);
        display.fillRect(sx + 8, 118 + bob, 16, 6, C_RED);
        display.drawFastHLine(sx - 12, 133 + bob, 12, C_WHITE);
      }
    }
  } else {
    unsigned long cyc = t % 26000UL;
    if (cyc < 19000UL) {
      int sx = -95 + (int)((cyc * 285UL) / 19000UL);
      int sy = 124 + bob / 2;
      display.fillRect(sx, sy, 76, 12, 0x1082);
      display.fillRect(sx, sy + 10, 76, 3, C_RED);
      display.fillTriangle(sx + 76, sy, sx + 86, sy, sx + 76, sy + 12, 0x1082);
      display.fillRect(sx + 10, sy - 6, 56, 6, C_WHITE);
      for (int ix = sx + 12; ix <= sx + 62; ix += 6) {
        display.drawPixel(ix, sy - 4, C_YELLOW);
        display.drawPixel(ix, sy + 3, C_YELLOW);
      }
      for (int f = 0; f < 3; f++) {
        int fx = sx + 18 + f * 15;
        display.fillRect(fx, sy - 14, 6, 8, C_ORANGE);
        display.fillRect(fx, sy - 16, 6, 2, C_BG);
        display.fillCircle(fx - 2 - ((t / 120) % 6), sy - 19, 2, C_LIGHT);
      }
    }
  }

  for (int w = 0; w < 3; w++) {
    int wy = 142 + w * 10;
    int wx = ((w * 60 + (t / 75)) % 220) - 20;
    display.drawFastHLine(wx, wy, 24, C_CYAN);
  }

  if (wMain != "Rain" && dayPhase != 0) {
    for (int g = 0; g < 2; g++) {
      int gx = 85 + g * 35 + (int)(sin(t / 600.0f + g) * 18);
      int gy = 48 + g * 12;
      int wing = ((t / 220 + g) % 2 == 0) ? 4 : -2;
      display.drawLine(gx - 8, gy + wing, gx, gy, C_WHITE);
      display.drawLine(gx, gy, gx + 8, gy + wing, C_WHITE);
    }
  }

  // Пляж с галькой и морской пеной (или снег с тенью)
  display.fillRect(0, 174, 240, 66, isWinter ? 0xDEFB : ((dayPhase == 0) ? 0x7280 : 0xFE60));
  display.drawFastHLine(0, 174 + bob / 2, 172, C_WHITE);
  if (!isWinter) {
    display.fillCircle(28, 224, 3, 0x8410);
    display.fillCircle(138, 218, 4, 0x8410);
  }

  // Скала и Маяк справа с контуром
  display.fillTriangle(165, 185, 208, 142, 240, 185, 0x4228);
  display.fillRect(196, 82, 24, 64, C_WHITE);
  display.fillRect(196, 96, 24, 14, C_RED);
  display.fillRect(198, 124, 20, 14, C_RED);
  display.drawRect(196, 82, 24, 64, 0x18C3);
  display.fillRect(194, 70, 28, 12, C_GRAY);
  display.fillRect(198, 72, 20, 8, (dayPhase == 0 || wMain == "Rain") ? C_YELLOW : C_CYAN);
  display.fillTriangle(192, 70, 208, 54, 224, 70, C_RED);

  if (dayPhase == 0 || wMain == "Rain") {
    float beamAngle = sin(t / 950.0f);
    int endX = 10 + (int)((beamAngle + 1.0f) * 55.0f);
    int endY = 52 + (int)(beamAngle * 42.0f);
    display.drawLine(198, 76, endX, endY - 12, C_YELLOW);
    display.drawLine(198, 76, endX, endY, C_YELLOW);
    display.drawLine(198, 76, endX, endY + 12, C_YELLOW);
  }

  if (isWinter) {
    display.fillTriangle(30, 172, 48, 160, 65, 172, C_CYAN);
    display.fillTriangle(42, 172, 58, 164, 72, 172, C_WHITE);
  } else {
    int crabX = 75 + (int)(sin(t / 520.0f) * 35.0f), crabY = 208;
    display.fillEllipse(crabX, crabY + 6, 11, 2, 0x82C0);
    display.fillEllipse(crabX, crabY, 10, 6, C_RED);
    display.drawEllipse(crabX, crabY, 10, 6, 0x18C3);
    int clawY = ((t / 250) % 2 == 0) ? -8 : -6;
    display.fillCircle(crabX - 11, crabY + clawY, 3, C_ORANGE);
    display.fillCircle(crabX + 11, crabY + clawY, 3, C_ORANGE);
    display.drawPixel(crabX - 4, crabY - 6, C_WHITE);
    display.drawPixel(crabX + 4, crabY - 6, C_WHITE);
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 7А-1): СТАРЫЙ ВОКЗАЛ
// =========================================================================
void drawStationPassenger(int x, int y, uint16_t coatCol, int stepPhase, bool hasBag) {
  display.fillCircle(x, y - 14, 3, 0xFDAC);
  display.drawCircle(x, y - 14, 3, 0x18C3);
  display.fillRoundRect(x - 3, y - 11, 6, 8, 2, coatCol);
  display.drawRoundRect(x - 3, y - 11, 6, 8, 2, 0x18C3);
  int leg = (stepPhase % 2 == 0) ? 2 : -2;
  display.drawLine(x - 1, y - 3, x - 1 - leg, y + 2, C_WHITE);
  display.drawLine(x + 1, y - 3, x + 1 + leg, y + 2, C_WHITE);
  if (hasBag) {
    display.fillRect(x + 4, y - 4, 4, 4, 0x8200);
    display.drawRect(x + 4, y - 4, 4, 4, 0x18C3);
  }
}

void drawBiome1_Station(int dayPhase, const String& wMain, bool isWinter, bool isAutumn, unsigned long t) {
  drawRichSky(dayPhase, wMain, false, 46, t);

  uint16_t treeCol = isWinter ? 0xDEFB : (isAutumn ? C_ORANGE : 0x0480);
  for (int tx = 12; tx < 240; tx += 30) {
    display.fillCircle(tx, 136, 17, treeCol);
    display.drawCircle(tx, 136, 17, 0x18C3);
  }

  display.fillRect(20, 100, 142, 58, 0x8180);
  display.drawRect(20, 100, 142, 58, 0x18C3);
  display.fillTriangle(14, 100, 91, 72, 168, 100, isWinter ? 0xF7BE : 0x3186);
  display.fillRect(75, 62, 32, 40, 0x9200);
  display.drawRect(75, 62, 32, 40, 0x18C3);
  display.fillTriangle(71, 62, 91, 44, 111, 62, isWinter ? 0xF7BE : C_RED);
  display.fillCircle(91, 79, 10, C_WHITE);
  display.drawCircle(91, 79, 10, C_BG);
  display.drawLine(91, 79, 91, 72, C_BG);
  display.drawLine(91, 79, 97, 79, C_RED);

  uint16_t winCol = (dayPhase == 0 || dayPhase == 3 || wMain == "Rain") ? C_YELLOW : C_CYAN;
  for (int wx = 30; wx <= 136; wx += 26) {
    if (wx != 82) {
      display.fillRoundRect(wx, 112, 16, 24, 4, winCol);
      display.drawRoundRect(wx, 112, 16, 24, 4, C_WHITE);
    }
  }
  display.fillRect(82, 118, 18, 40, 0x5140);

  display.fillRect(0, 158, 240, 14, isWinter ? 0xDEFB : C_GRAY);

  display.fillRect(0, 172, 240, 32, 0x3186);
  for (int sx = 4; sx < 240; sx += 12) {
    display.fillRect(sx, 188, 6, 10, 0x5140);
  }
  display.drawFastHLine(0, 190, 240, C_LIGHT);
  display.drawFastHLine(0, 196, 240, C_WHITE);

  unsigned long cyc = t % 24000UL;
  int trainX = -260;
  bool isMoving = false;

  if (cyc >= 4500UL && cyc < 9000UL) {
    float u = (float)(cyc - 4500UL) / 4500.0f;
    float ease = 1.0f - (1.0f - u) * (1.0f - u);
    trainX = -150 + (int)(ease * 246.0f);
    isMoving = true;
  } else if (cyc >= 9000UL && cyc < 13500UL) {
    trainX = 96;
    isMoving = false;
  } else if (cyc >= 13500UL && cyc < 19000UL) {
    float u = (float)(cyc - 13500UL) / 5500.0f;
    float ease = u * u;
    trainX = 96 + (int)(ease * 260.0f);
    isMoving = true;
  }

  uint16_t coats[3] = { C_CYAN, C_ORANGE, C_PINK };
  for (int p = 0; p < 3; p++) {
    int targetWaitX = 44 + p * 18;
    int px = -100, py = 169;
    int step = 0;

    if (cyc < 3000UL) {
      float u = constrain((float)((long)cyc - p * 450L) / 1800.0f, 0.0f, 1.0f);
      if (u > 0.0f) {
        px = 91 + (int)((targetWaitX - 91) * u);
        step = (u < 1.0f) ? ((t / 150) % 2) : 0;
      }
    } else if (cyc < 9500UL) {
      px = targetWaitX;
    } else if (cyc < 12500UL) {
      float u = constrain((float)((long)cyc - 9500L - p * 500L) / 1600.0f, 0.0f, 1.0f);
      if (u < 1.0f) {
        px = targetWaitX + (int)((56 - targetWaitX) * u);
        step = (t / 140) % 2;
      }
    }
    if (px > -50) {
      drawStationPassenger(px, py, coats[p], step, p != 1);
    }
  }

  if (trainX > -220 && trainX < 320) {
    int wagX = trainX - 78;
    display.fillRoundRect(wagX, 156, 70, 30, 4, 0x03BF);
    display.drawRoundRect(wagX, 156, 70, 30, 4, 0x18C3);
    display.fillRect(wagX - 2, 153, 74, 4, isWinter ? C_WHITE : C_GRAY);
    display.fillRect(wagX + 34, 160, 10, 24, (!isMoving && cyc >= 9000UL && cyc < 13000UL) ? C_YELLOW : 0x1082);
    display.fillRect(wagX + 10, 162, 16, 10, winCol);
    display.fillRect(wagX + 50, 162, 14, 10, winCol);
    display.fillCircle(wagX + 14, 190, 5, C_GRAY);
    display.fillCircle(wagX + 56, 190, 5, C_GRAY);
    display.drawLine(wagX + 70, 182, trainX, 182, C_LIGHT);

    display.fillRect(trainX, 150, 26, 36, C_RED);
    display.drawRect(trainX, 150, 26, 36, 0x18C3);
    display.fillRect(trainX + 4, 155, 14, 12, winCol);
    display.fillRoundRect(trainX + 24, 160, 44, 24, 6, 0x2104);
    display.fillRect(trainX + 52, 144, 10, 16, 0x2104);
    display.fillTriangle(trainX + 68, 184, trainX + 78, 184, trainX + 68, 172, C_RED);
    display.fillCircle(trainX + 69, 168, 4, C_YELLOW);
    if (dayPhase == 0 || dayPhase == 3 || wMain == "Rain") {
      display.fillTriangle(trainX + 72, 168, trainX + 135, 152, trainX + 135, 186, C_YELLOW);
    }

    for (int w = 0; w < 3; w++) {
      int cx = trainX + 12 + w * 22;
      display.fillCircle(cx, 188, 7, C_RED);
      display.drawCircle(cx, 188, 7, C_WHITE);
    }
    int rodOff = isMoving ? (int)(sin(t / 90.0f) * 4.0f) : 0;
    display.drawLine(trainX + 12 + rodOff, 188, trainX + 56 + rodOff, 188, C_WHITE);

    for (int sm = 0; sm < 4; sm++) {
      int age = ((t / (isMoving ? 55 : 95)) + sm * 14) % 52;
      int smX = trainX + 56 - (isMoving ? age : (int)(sin(t / 300.0f + sm) * 5));
      int smY = 140 - age / 2;
      display.fillCircle(smX, smY, 3 + age / 11, C_WHITE);
    }
  }

  display.fillRect(0, 204, 240, 36, isWinter ? 0xDEFB : C_GRAY);
  display.drawFastHLine(0, 204, 240, C_YELLOW);

  uint16_t lampGlow = (dayPhase == 0 || dayPhase == 3 || wMain == "Rain") ? C_YELLOW : C_LIGHT;
  const int lampX[2] = { 26, 214 };
  for (int i = 0; i < 2; i++) {
    display.fillRect(lampX[i] - 2, 162, 4, 56, 0x2104);
    display.fillCircle(lampX[i], 158, 7, lampGlow);
  }
  display.fillRect(176, 152, 4, 66, 0x2104);
  display.fillCircle(178, 146, 12, C_WHITE);
  display.drawCircle(178, 146, 12, C_RED);
  display.drawLine(178, 146, 178, 138, C_BG);
  display.drawLine(178, 146, 184, 146, C_BG);
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 7А-2): УЮТНАЯ КОМНАТА КОТА
// =========================================================================
void drawBiome2_CatRoom(int dayPhase, const String& wMain, bool isWinter, bool isAutumn, unsigned long t) {
  uint16_t wallCol  = (dayPhase == 0) ? 0x2104 : 0x6B4D;
  uint16_t floorCol = (dayPhase == 0) ? 0x3100 : 0x7200;
  display.fillRect(0, 0, 240, 178, wallCol);
  display.fillRect(0, 178, 240, 62, floorCol);

  int wx = 54, wy = 22, ww = 132, wh = 108;
  uint16_t winSky = (dayPhase == 0) ? 0x0005 : ((dayPhase == 3) ? 0xA986 : 0x05BF);
  if (wMain == "Rain") winSky = (dayPhase == 0) ? 0x1082 : 0x52AA;
  display.fillRect(wx, wy, ww, wh, winSky);

  if (dayPhase == 0) {
    display.fillCircle(wx + 24, wy + 22, 9, C_YELLOW);
    display.fillCircle(wx + 28, wy + 19, 8, winSky);
    display.drawPixel(wx + 88, wy + 18, C_WHITE);
    display.drawPixel(wx + 108, wy + 30, C_CYAN);
  } else if (wMain != "Rain") {
    display.fillCircle(wx + 100, wy + 24, 12, C_YELLOW);
  }
  uint16_t outTree = isWinter ? 0xDEFB : (isAutumn ? C_ORANGE : C_GREEN);
  display.fillCircle(wx + 34, wy + 92, 26, outTree);
  display.fillCircle(wx + 98, wy + 96, 22, outTree);

  if (wMain == "Rain") {
    for (int p = 0; p < 14; p++) {
      int rx = wx + 8 + ((p * 19) % (ww - 16));
      int ry = wy + 4 + (((t / (isWinter ? 18 : 7)) + p * 17) % (wh - 12));
      if (isWinter) display.fillCircle(rx, ry, 2, C_WHITE);
      else          display.drawLine(rx, ry, rx - 2, ry + 6, C_CYAN);
    }
  }

  display.drawRect(wx - 2, wy - 2, ww + 4, wh + 4, C_WHITE);
  display.drawFastVLine(wx + ww / 2, wy, wh, C_WHITE);
  display.drawFastHLine(wx, wy + wh / 2, ww, C_WHITE);

  display.drawFastHLine(wx - 16, wy - 8, ww + 32, C_YELLOW);
  display.fillTriangle(wx - 14, wy - 7, wx + 18, wy - 7, wx - 14, wy + 72, C_PINK);
  display.fillRect(wx - 14, wy + 72, 14, 42, C_PINK);
  display.fillTriangle(wx + ww + 14, wy - 7, wx + ww - 18, wy - 7, wx + ww + 14, wy + 72, C_PINK);
  display.fillRect(wx + ww, wy + 72, 14, 42, C_PINK);

  display.fillRect(wx - 10, wy + wh, ww + 20, 9, C_LIGHT);
  display.fillTriangle(160, 130, 176, 130, 173, 118, C_ORANGE);
  display.fillTriangle(160, 130, 163, 118, 176, 130, C_ORANGE);
  display.drawFastVLine(168, 106, 12, C_GREEN);
  display.fillCircle(163, 111, 4, C_GREEN);
  display.fillCircle(173, 111, 4, C_GREEN);
  display.fillCircle(168, 104, 4, C_RED);

  uint16_t cOut = 0x18C3;
  if (dayPhase == 1) {
    int cx = 82, cy = 122;
    display.fillEllipse(cx, cy, 8, 10, C_ORANGE);
    display.drawEllipse(cx, cy, 8, 10, cOut);
    display.fillCircle(cx, cy - 12, 7, C_ORANGE);
    display.drawCircle(cx, cy - 12, 7, cOut);
    display.fillTriangle(cx - 6, cy - 16, cx - 4, cy - 23, cx - 1, cy - 17, C_ORANGE);
    display.fillTriangle(cx + 1, cy - 17, cx + 4, cy - 23, cx + 6, cy - 16, C_ORANGE);
    display.fillCircle(cx - 3, cy - 13, 1, cOut);
    display.fillCircle(cx + 3, cy - 13, 1, cOut);
    int tailX = cx - 14 + (int)(sin(t / 260.0f) * 5.0f);
    display.drawLine(cx - 6, cy + 6, tailX, cy - 6, C_ORANGE);
  } else if (dayPhase == 2) {
    int cx = 118, cy = 122;
    display.fillEllipse(cx, cy, 9, 10, C_ORANGE);
    display.drawEllipse(cx, cy, 9, 10, cOut);
    display.fillCircle(cx, cy - 12, 7, C_ORANGE);
    display.drawCircle(cx, cy - 12, 7, cOut);
    display.fillTriangle(cx - 6, cy - 16, cx - 4, cy - 23, cx - 1, cy - 17, C_ORANGE);
    display.fillTriangle(cx + 1, cy - 17, cx + 4, cy - 23, cx + 6, cy - 16, C_ORANGE);
    int tailX = cx + 14 + (int)(sin(t / 300.0f) * 6.0f);
    display.drawLine(cx + 6, cy + 6, tailX, cy - 6, C_ORANGE);
  } else if (dayPhase == 3) {
    int cx = 138, cy = 125;
    display.fillEllipse(cx - 4, cy, 12, 6, C_ORANGE);
    display.drawEllipse(cx - 4, cy, 12, 6, cOut);
    display.fillCircle(cx + 6, cy - 5, 6, C_ORANGE);
    display.drawCircle(cx + 6, cy - 5, 6, cOut);
    display.fillTriangle(cx + 2, cy - 10, cx + 4, cy - 16, cx + 6, cy - 10, C_ORANGE);
    display.fillTriangle(cx + 6, cy - 10, cx + 8, cy - 16, cx + 10, cy - 10, C_ORANGE);
    display.drawFastHLine(cx + 4, cy - 6, 3, cOut);
    display.drawFastHLine(cx + 8, cy - 6, 3, cOut);
  } else {
    int cx = 88, cy = 125;
    display.fillEllipse(cx, cy, 13, 6, C_ORANGE);
    display.drawEllipse(cx, cy, 13, 6, cOut);
    display.fillCircle(cx + 8, cy - 2, 5, C_ORANGE);
    display.drawCircle(cx + 8, cy - 2, 5, cOut);
    display.fillTriangle(cx + 5, cy - 6, cx + 7, cy - 11, cx + 9, cy - 6, C_ORANGE);
    int zOff = (t / 350) % 10;
    display.setTextSize(1);
    display.setTextColor(C_CYAN);
    display.setCursor(cx + 14, cy - 14 - zOff);
    display.print("zZ");
  }

  display.fillCircle(22, 46, 14, 0x8200);
  display.fillCircle(22, 46, 10, C_WHITE);
  display.drawLine(22, 46, 22, 39, C_BG);
  display.drawLine(22, 46, 27, 46, C_RED);
  int pendX = 22 + (int)(sin(t / 320.0f) * 7.0f);
  display.drawLine(22, 60, pendX, 86, C_YELLOW);
  display.fillCircle(pendX, 86, 3, C_YELLOW);

  display.fillRoundRect(12, 142, 60, 46, 4, 0x8180);
  display.fillRect(24, 158, 36, 30, C_BG);
  int fl = (t / 110) % 6;
  display.fillTriangle(30, 186, 54, 186, 42, 163 - fl, C_ORANGE);
  display.fillTriangle(35, 186, 49, 186, 42, 170 - fl, C_YELLOW);

  display.fillRect(198, 186, 34, 6, C_BLUE);
  display.fillRect(212, 142, 6, 44, 0xFE60);
  display.fillRect(202, 138, 26, 5, C_BLUE);

  display.fillEllipse(134, 212, 48, 15, C_RED);
  display.drawEllipse(134, 212, 44, 12, C_YELLOW);
  display.fillCircle(112, 212, 6, C_PINK);
  display.drawLine(118, 214, 134, 218, C_PINK);
  display.fillEllipse(154, 210, 7, 4, C_LIGHT);
  display.drawLine(161, 210, 169, 207, C_PINK);
  display.fillTriangle(78, 196, 96, 196, 93, 190, C_CYAN);
  display.fillTriangle(78, 196, 81, 190, 96, 196, C_CYAN);
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 8): ЯПОНСКИЙ САД И ПАГОДА
// =========================================================================
void drawBiome3_JapanGarden(int dayPhase, const String& wMain, bool isWinter, bool isAutumn, unsigned long t) {
  drawRichSky(dayPhase, wMain, false, 46, t);

  // Гора Фудзи со светотенью и снежной вершиной
  uint16_t fujiL = (dayPhase == 0) ? 0x18E5 : 0x52AA;
  uint16_t fujiR = (dayPhase == 0) ? 0x1082 : 0x39E7;
  display.fillTriangle(15, 145, 85, 58, 155, 145, fujiL);
  display.fillTriangle(85, 58, 102, 145, 155, 145, fujiR);
  display.fillTriangle(85, 58, 66, 84, 104, 84, C_WHITE);

  uint16_t bankCol = isWinter ? 0xDEFB : (isAutumn ? 0xB3A0 : 0x0480);
  display.fillRect(0, 142, 240, 40, bankCol);

  // Горбатый красный мостик слева с перилами
  for (int b = 0; b < 5; b++) {
    display.drawCircle(56, 188, 36 + b, C_RED);
  }
  display.fillRect(10, 176, 95, 16, bankCol);

  // 3-ярусная Пагода справа с контурами и светящимися окнами
  uint16_t winCol = (dayPhase == 0 || dayPhase == 3) ? C_YELLOW : C_CYAN;
  for (int tier = 0; tier < 3; tier++) {
    int ty = 138 - tier * 26;
    int tw = 44 - tier * 8;
    int tx = 186 - tw / 2;
    display.fillRect(tx, ty, tw, 18, 0x8180);
    display.drawRect(tx, ty, tw, 18, 0x18C3);
    display.fillRect(186 - 5, ty + 4, 10, 10, winCol);
    display.fillTriangle(tx - 12, ty, 186, ty - 12, tx + tw + 12, ty, isWinter ? 0xF7BE : 0x2104);
  }
  display.drawFastVLine(186, 56, 20, C_YELLOW);

  // Каменный фонарь торо на берегу
  display.fillRect(116, 164, 5, 14, C_LIGHT);
  display.fillRect(114, 157, 9, 7, (dayPhase == 0 || dayPhase == 3) ? C_YELLOW : C_GRAY);
  display.fillTriangle(111, 157, 118, 151, 126, 157, C_LIGHT);

  // Пруд на переднем плане
  uint16_t pondCol = isWinter ? 0x9EFD : ((dayPhase == 0) ? 0x0846 : 0x03BF);
  display.fillRect(0, 180, 240, 60, pondCol);

  if (isWinter) {
    display.drawLine(28, 194, 58, 216, C_WHITE);
    display.drawLine(142, 198, 180, 224, C_WHITE);
  } else {
    const int lx[3] = { 46, 122, 192 };
    const int ly[3] = { 202, 222, 198 };
    for (int i = 0; i < 3; i++) {
      display.fillEllipse(lx[i], ly[i], 11, 5, C_GREEN);
      display.drawEllipse(lx[i], ly[i], 11, 5, 0x0320);
    }

    if (dayPhase == 1) {
      uint16_t fishCols[3] = { C_ORANGE, C_YELLOW, C_RED };
      for (int f = 0; f < 3; f++) {
        int dir = (f % 2 == 0) ? 1 : -1;
        int fx = (dir == 1)
          ? (((t / (42 + f * 8)) + f * 70) % 270 - 15)
          : (255 - (((t / (46 + f * 7)) + f * 80) % 270));
        int fy = 194 + f * 15 + (int)(sin(t / 350.0f + f) * 2.0f);
        display.fillEllipse(fx, fy, 9, 4, fishCols[f]);
        display.drawEllipse(fx, fy, 9, 4, 0x18C3);
        display.fillTriangle(fx - dir * 8, fy, fx - dir * 14, fy - 4, fx - dir * 14, fy + 4, C_WHITE);
      }
    } else if (dayPhase == 2) {
      for (int s = 0; s < 2; s++) {
        int dir = (s == 0) ? 1 : -1;
        int sx = (dir == 1)
          ? (((t / 65) + s * 110) % 280 - 20)
          : (260 - (((t / 72) + s * 90) % 280));
        int sy = 198 + s * 20 + (int)(sin(t / 450.0f + s) * 2.0f);
        display.fillEllipse(sx, sy, 13, 6, C_WHITE);
        display.drawEllipse(sx, sy, 13, 6, 0x18C3);
        display.drawLine(sx + dir * 10, sy - 2, sx + dir * 13, sy - 12, C_WHITE);
        display.drawLine(sx + dir * 11, sy - 2, sx + dir * 14, sy - 12, C_WHITE);
        display.fillCircle(sx + dir * 14, sy - 13, 3, C_WHITE);
        display.drawLine(sx + dir * 16, sy - 13, sx + dir * 19, sy - 12, C_ORANGE);
      }
    } else if (dayPhase == 3) {
      for (int i = 0; i < 3; i++) {
        uint16_t flCol = (i == 1) ? C_WHITE : C_PINK;
        display.fillTriangle(lx[i] - 7, ly[i] - 1, lx[i], ly[i] - 9, lx[i] + 7, ly[i] - 1, flCol);
        display.fillTriangle(lx[i] - 9, ly[i] - 1, lx[i] - 4, ly[i] - 7, lx[i], ly[i] - 1, flCol);
        display.fillTriangle(lx[i], ly[i] - 1, lx[i] + 4, ly[i] - 7, lx[i] + 9, ly[i] - 1, flCol);
        display.fillCircle(lx[i], ly[i] - 3, 2, C_YELLOW);
      }
    } else {
      for (int i = 0; i < 3; i++) {
        display.fillTriangle(lx[i] - 3, ly[i] - 1, lx[i], ly[i] - 6, lx[i] + 3, ly[i] - 1, C_PINK);
      }
      for (int ff = 0; ff < 7; ff++) {
        int fx = 22 + ff * 32 + (int)(sin(t / 520.0f + ff) * 12.0f);
        int fy = 152 + (ff % 3) * 24 + (int)(cos(t / 440.0f + ff) * 8.0f);
        if (((t / 280) + ff) % 4 != 0) {
          display.fillCircle(fx, fy, 2, C_YELLOW);
        }
      }
    }
  }

  if (!isWinter && dayPhase != 0 && wMain != "Rain") {
    uint16_t petalCol = isAutumn ? C_RED : C_PINK;
    for (int p = 0; p < 8; p++) {
      int px = (p * 37 + (int)(sin(t / 400.0f + p) * 16)) % 234 + 3;
      int py = 50 + (((t / 38) + p * 21) % 130);
      display.fillCircle(px, py, 2, petalCol);
    }
  }
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 9): СЕВЕРНЫЙ ПОЛЮС И АРКТИКА
// =========================================================================
void drawBiome4_NorthPole(int dayPhase, const String& wMain, unsigned long t) {
  drawRichSky(dayPhase, wMain, false, 46, t);
  uint16_t out = 0x18C3;

  // Ночью — переливающееся северное сияние
  if (dayPhase == 0) {
    for (int x = 6; x < 234; x += 4) {
      int waveY = 44 + (int)(sin(x * 0.045f + t / 650.0f) * 14.0f);
      int h = 18 + (int)(cos(x * 0.07f - t / 500.0f) * 8.0f);
      uint16_t aurCol = ((x / 12 + t / 400) % 2 == 0) ? C_GREEN : C_CYAN;
      display.drawFastVLine(x, waveY - h / 2, h, aurCol);
    }
  }

  // Айсберги со светотенью и контуром
  display.fillTriangle(12, 132, 46, 86, 82, 132, 0xCE79);
  display.fillTriangle(46, 86, 56, 132, 82, 132, 0x9EFD);
  display.drawTriangle(12, 132, 46, 86, 82, 132, out);
  display.fillTriangle(156, 132, 198, 92, 236, 132, 0xCE79);
  display.fillTriangle(198, 92, 208, 132, 236, 132, 0x9EFD);
  display.drawTriangle(156, 132, 198, 92, 236, 132, out);

  // Полоса океана
  display.fillRect(0, 130, 240, 32, (dayPhase == 0) ? 0x0846 : 0x0356);

  if (dayPhase == 2) {
    int shipX = ((t / 52) % 340) - 90;
    display.fillRect(shipX, 126, 68, 11, C_RED);
    display.drawRect(shipX, 126, 68, 11, out);
    display.fillTriangle(shipX + 68, 126, shipX + 80, 126, shipX + 68, 137, C_RED);
    display.fillRect(shipX + 12, 118, 42, 8, C_WHITE);
    display.fillRect(shipX + 28, 111, 8, 7, C_ORANGE);
    display.drawFastHLine(shipX + 76, 136, 12, C_WHITE);
  }

  // Снежный ледяной берег с тенями сугробов
  uint16_t iceGround = (dayPhase == 0) ? 0xB596 : 0xDEFB;
  display.fillRect(0, 158, 240, 82, iceGround);
  display.fillEllipse(44, 172, 40, 6, 0xCE79);
  display.fillEllipse(180, 224, 52, 8, 0xCE79);

  // Снежное иглу с контуром и линиями блоков
  display.fillCircle(194, 180, 30, 0xF7BE);
  display.drawCircle(194, 180, 30, out);
  display.fillRect(162, 180, 64, 32, iceGround);
  display.drawFastHLine(168, 168, 52, 0x9EFD);
  display.drawFastHLine(176, 158, 36, 0x9EFD);
  uint16_t iglooDoor = (dayPhase == 0 || dayPhase == 3) ? C_ORANGE : 0x2968;
  display.fillRoundRect(184, 164, 18, 16, 8, iglooDoor);
  display.drawRoundRect(184, 164, 18, 16, 8, out);

  // Полынья слева внизу
  display.fillEllipse(56, 206, 30, 10, (dayPhase == 0) ? 0x0846 : 0x03BF);
  display.drawEllipse(56, 206, 30, 10, out);

  if (dayPhase == 1) {
    int pop = abs((int)(sin(t / 600.0f) * 6.0f));
    display.fillCircle(56, 204 - pop, 6, C_GRAY);
    display.drawCircle(56, 204 - pop, 6, out);
    display.fillCircle(54, 203 - pop, 1, C_WHITE);
    display.fillCircle(58, 203 - pop, 1, C_WHITE);

    int owlX = ((t / 40) % 290) - 30;
    int owlY = 48 + (int)(sin(t / 300.0f) * 6.0f);
    int wing = ((t / 180) % 2 == 0) ? 5 : -3;
    display.fillEllipse(owlX, owlY, 8, 5, C_WHITE);
    display.drawEllipse(owlX, owlY, 8, 5, out);
    display.drawLine(owlX - 12, owlY + wing, owlX, owlY, out);
    display.drawLine(owlX, owlY, owlX + 12, owlY + wing, out);
  } else if (dayPhase == 2) {
    int bx = 115 + (int)(sin(t / 900.0f) * 28.0f);
    int dir = (cos(t / 900.0f) >= 0) ? 1 : -1;
    int step = (t / 240) % 2;
    display.fillEllipse(bx, 198, 19, 3, 0x9EFD); // Тень под белым медведем
    display.fillEllipse(bx, 185, 18, 10, 0xF7BE);
    display.drawEllipse(bx, 185, 18, 10, out);
    display.fillCircle(bx + dir * 16, 180, 7, 0xF7BE);
    display.drawCircle(bx + dir * 16, 180, 7, out);
    display.fillCircle(bx + dir * 22, 180, 2, out);
    int s = (step == 0) ? 2 : -2;
    display.fillRect(bx - 11 + s, 192, 5, 8, 0xF7BE);
    display.drawRect(bx - 11 + s, 192, 5, 8, out);
    display.fillRect(bx + 6 - s, 192, 5, 8, 0xF7BE);
    display.drawRect(bx + 6 - s, 192, 5, 8, out);
  } else if (dayPhase == 3) {
    int fl = (t / 120) % 5;
    display.fillTriangle(146, 182, 158, 182, 152, 166 - fl, C_ORANGE);
    display.fillTriangle(149, 182, 155, 182, 152, 171 - fl, C_YELLOW);

    for (int p = 0; p < 2; p++) {
      int px = 104 + p * 22 + (int)(sin(t / 500.0f + p) * 6.0f);
      int py = 188 + p * 8;
      display.fillEllipse(px, py, 5, 9, C_BG);
      display.fillEllipse(px + 1, py + 1, 3, 6, C_WHITE);
      display.drawPixel(px + 5, py - 5, C_ORANGE);
    }
  } else {
    display.fillEllipse(152, 184, 15, 8, 0xF7BE);
    display.drawEllipse(152, 184, 15, 8, out);
    display.fillCircle(164, 182, 6, 0xF7BE);
    display.drawCircle(164, 182, 6, out);
    display.fillCircle(169, 182, 1, out);
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 16 (КУСОК 10): ПОДВОДНЫЙ МИР И ДИСПЕТЧЕР
// =========================================================================
void drawBiome5_Underwater(int dayPhase, const String& wMain, unsigned long t) {
  uint16_t out = 0x18C3;
  uint16_t w1 = 0x05BF, w2 = 0x03BF, w3 = 0x0192;
  if (dayPhase == 1)      { w1 = 0x07FF; w2 = 0x04BF; w3 = 0x0255; }
  else if (dayPhase == 3) { w1 = 0x2992; w2 = 0x18E8; w3 = 0x0846; }
  else if (dayPhase == 0) { w1 = 0x0008; w2 = 0x0005; w3 = 0x0003; }

  drawSkyGradient(w1, w2, w3, 210);

  // Поверхность воды и волны наверху
  int waveAmp = (wMain == "Rain") ? 5 : 2;
  for (int x = 0; x < 240; x += 6) {
    int wy = 10 + (int)(sin(x * 0.08f + t / 250.0f) * waveAmp);
    display.drawFastVLine(x, 0, wy, (dayPhase == 0) ? 0x108F : C_CYAN);
  }

  // Солнечные лучи сквозь толщу воды
  if (wMain != "Rain" && (dayPhase == 1 || dayPhase == 2)) {
    for (int r = 0; r < 3; r++) {
      int rx = 45 + r * 65 + (int)(sin(t / 700.0f + r) * 8.0f);
      display.drawLine(rx, 12, rx - 25, 145, C_CYAN);
      display.drawLine(rx + 6, 12, rx - 15, 145, C_CYAN);
    }
  }

  // Песчаное дно с рельефом, ракушкой и камнями
  uint16_t sandBack = (dayPhase == 0) ? 0x2100 : 0xB420;
  uint16_t sandCol  = (dayPhase == 0) ? 0x3140 : 0xECA0;
  display.fillCircle(50, 224, 52, sandBack);
  display.fillCircle(190, 226, 58, sandBack);
  display.fillRect(0, 202, 240, 38, sandCol);

  // Затонувший сундук с сокровищами справа
  display.fillRect(178, 190, 28, 14, 0x8200);
  display.drawRect(178, 190, 28, 14, C_YELLOW);
  display.drawFastHLine(178, 195, 28, C_YELLOW);
  display.fillRect(190, 193, 4, 5, C_YELLOW);

  // Ракушка с жемчужиной на песке слева
  display.fillEllipse(82, 218, 9, 5, C_PINK);
  display.drawEllipse(82, 218, 9, 5, out);
  display.fillCircle(82, 217, 2, C_WHITE);

  // Колышущиеся водоросли и ветвистые кораллы
  int sway = (int)(sin(t / (wMain == "Rain" ? 180.0f : 380.0f)) * 5.0f);
  uint16_t kelpCol  = (dayPhase == 0) ? C_GREEN : 0x0540;
  uint16_t coralCol = (dayPhase == 0) ? C_PINK  : C_ORANGE;

  for (int k = 0; k < 3; k++) {
    int kx = 22 + k * 14;
    int kh = 34 + (k % 2) * 14;
    display.drawLine(kx, 204, kx + sway, 204 - kh, kelpCol);
    display.drawLine(kx + 1, 204, kx + 1 + sway, 204 - kh, kelpCol);
  }
  display.fillRect(118, 184, 5, 20, coralCol);
  display.fillRect(108, 176, 4, 14, coralCol);
  display.fillRect(129, 178, 4, 12, coralCol);
  display.drawFastHLine(108, 188, 25, coralCol);

  for (int b = 0; b < 5; b++) {
    int by = 186 - (((t / 28) + b * 36) % 175);
    int bx = 192 + (int)(sin(t / 240.0f + b) * 6.0f);
    display.drawCircle(bx, by, (b % 2) + 2, C_WHITE);
  }

  if (dayPhase == 1) {
    int tx = ((t / 46) % 300) - 40;
    int ty = 86 + (int)(sin(t / 350.0f) * 5.0f);
    display.fillEllipse(tx, ty, 15, 8, C_GREEN);
    display.drawEllipse(tx, ty, 15, 8, out);
    display.drawEllipse(tx, ty, 12, 5, C_YELLOW);
    display.fillCircle(tx + 17, ty - 2, 4, 0x0540);
    display.drawCircle(tx + 17, ty - 2, 4, out);
    int fin = ((t / 220) % 2 == 0) ? 6 : -2;
    display.drawLine(tx + 4, ty + 6, tx - 2, ty + 10 + fin, out);

    for (int f = 0; f < 3; f++) {
      int fx = 260 - (((t / 32) + f * 24) % 290);
      int fy = 128 + (f % 2) * 14;
      display.fillEllipse(fx, fy, 6, 3, C_YELLOW);
      display.drawEllipse(fx, fy, 6, 3, out);
      display.fillTriangle(fx + 5, fy, fx + 9, fy - 3, fx + 9, fy + 3, C_ORANGE);
    }
  } else if (dayPhase == 2) {
    int wx = ((t / 58) % 340) - 90;
    int wy = 92 + (int)(sin(t / 480.0f) * 4.0f);
    display.fillEllipse(wx + 32, wy, 32, 14, C_BLUE);
    display.drawEllipse(wx + 32, wy, 32, 14, out);
    display.fillEllipse(wx + 34, wy + 5, 28, 7, C_CYAN);
    display.fillTriangle(wx + 4, wy, wx - 10, wy - 10, wx - 10, wy + 10, C_BLUE);
    display.fillCircle(wx + 52, wy - 3, 2, C_WHITE);
    int sp = (t / 90) % 14;
    display.drawCircle(wx + 48, wy - 16 - sp, 2, C_WHITE);
    display.drawCircle(wx + 52, wy - 20 - sp, 2, C_CYAN);
  } else if (dayPhase == 3) {
    int ox = 270 - ((t / 48) % 310);
    int oy = 96 + (int)(sin(t / 320.0f) * 8.0f);
    display.fillCircle(ox, oy - 6, 11, C_ORANGE);
    display.drawCircle(ox, oy - 6, 11, out);
    display.fillCircle(ox - 4, oy - 5, 2, C_YELLOW);
    display.fillCircle(ox + 4, oy - 5, 2, C_YELLOW);
    int wave = (int)(sin(t / 180.0f) * 5.0f);
    for (int tnc = -2; tnc <= 2; tnc++) {
      display.drawLine(ox + tnc * 4, oy + 4, ox + tnc * 6 + wave, oy + 20, C_ORANGE);
    }
  } else {
    for (int m = 0; m < 2; m++) {
      int mx = 75 + m * 85 + (int)(sin(t / 600.0f + m) * 14.0f);
      int my = 84 + m * 26 + (int)(cos(t / 420.0f + m) * 10.0f);
      uint16_t jCol = (m == 0) ? C_CYAN : C_PINK;
      display.fillCircle(mx, my, 10, jCol);
      display.fillRect(mx - 11, my, 22, 11, w2);
      int tent = (int)(sin(t / 200.0f + m) * 3.0f);
      for (int k = -6; k <= 6; k += 4) {
        display.drawLine(mx + k, my, mx + k + tent, my + 16, jCol);
      }
    }
    drawStarShape(145, 222, 8, C_PINK);
  }
}

// =========================================================================
// ГЛАВНЫЙ ДИСПЕТЧЕР ВСЕХ 12 БИОМОВ И ПРАЗДНИКОВ (ЭКРАН 16)
// =========================================================================
void drawLivePostcardPage() {
  unsigned long t = millis();
  if (lastBiomeSwitchTime == 0 || (t - lastBiomeSwitchTime > 45000UL)) {
    biomeIndex = getNextUniqueBiome();
  }

  int hour = 12, curMonth = 6;
  time_t now = time(nullptr);
  if (now >= 1600000000) {
    struct tm tmNow;
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&now, &tmNow);
    hour = tmNow.tm_hour;
    curMonth = tmNow.tm_mon + 1;
  } else {
    hour = (t / 6000UL) % 24;
  }

  bool online = (!isOfflineMode && WiFi.status() == WL_CONNECTED);
  String wMain = online ? weatherMain : simWeatherMain;
  String wDesc = online ? weatherDesc : simWeatherDesc;
  float temp   = online ? temperature : simTemp;

  bool isWinter = (wDesc == "Снег" || temp <= 0.0f || curMonth == 12 || curMonth <= 2);
  bool isAutumn = (!isWinter && curMonth >= 9 && curMonth <= 11);

  int dayPhase = 2; // 0=Ночь, 1=Утро, 2=День, 3=Закат
  if (hour >= 22 || hour < 6)       dayPhase = 0;
  else if (hour >= 6 && hour < 10)  dayPhase = 1;
  else if (hour >= 18 && hour < 22) dayPhase = 3;

  if (biomeIndex >= 100) {
    drawRichSky(dayPhase, wMain, false, 194, t);
    drawLiveHolidayPostcard(biomeIndex - 100, dayPhase);
    return;
  }

  switch (biomeIndex) {
    case 0:  drawClassic0_Forest(dayPhase, wMain, isWinter, isAutumn, t); break;
    case 1:  drawClassic1_Lake(dayPhase, wMain, isWinter, t); break;
    case 2:  drawClassic2_Desert(dayPhase, wMain, t); break;
    case 3:  drawClassic3_City(dayPhase, wMain, t); break;
    case 4:  drawClassic4_Village(dayPhase, wMain, isWinter, isAutumn, t); break;
    case 5:  drawClassic5_Space(t); break;
    case 6:  drawBiome0_Lighthouse(dayPhase, wMain, isWinter, t); break;
    case 7:  drawBiome1_Station(dayPhase, wMain, isWinter, isAutumn, t); break;
    case 8:  drawBiome2_CatRoom(dayPhase, wMain, isWinter, isAutumn, t); break;
    case 9:  drawBiome3_JapanGarden(dayPhase, wMain, isWinter, isAutumn, t); break;
    case 10: drawBiome4_NorthPole(dayPhase, wMain, t); break;
    default: drawBiome5_Underwater(dayPhase, wMain, t); break;
  }

  // Осадки на весь экран для уличных сцен (кроме Пустыни, Космоса, Комнаты кота и Подводного мира)
  if (biomeIndex != 2 && biomeIndex != 5 && biomeIndex != 8 && biomeIndex != 11 && wMain == "Rain") {
    for (int p = 0; p < 28; p++) {
      int px = (p * 31 + (isWinter ? (int)(sin(t / 300.0f + p) * 10) : 0)) % 236 + 2;
      int py = ((t / (isWinter ? 16 : 6)) + p * 29) % 236;
      if (isWinter) display.fillCircle(px, py, 2, C_WHITE);
      else          display.drawLine(px, py, px - 2, py + 8, C_CYAN);
    }
  }
}



// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 22.1: ПРАЗДНИЧНЫЕ СКРИНСЕЙВЕРЫ (240x240)
// =========================================================================
int activeSaverId = 0;
int lastSaverId = -1;
unsigned long lastSaverSwitchTime = 0;

struct Star3D {
  float x, y, z;
};
Star3D stars3d[45];
bool starsInit = false;

int getNextUniqueSaver(int totalSavers) {
  int next = random(0, totalSavers);
  if (next == lastSaverId) {
    next = (next + 1) % totalSavers;
  }
  lastSaverId = next;
  return next;
}

int getTodayHolidayCode(int m, int d) {
  if ((m == 12 && d >= 25) || (m == 1 && d <= 8)) return 1;
  if (m == 2 && d == 14) return 2;
  if (m == 2 && d == 23) return 3;
  if (m == 3 && d == 8)  return 4;
  if (m == 4 && d == 12) return 5;
  if (m == 5 && (d == 1 || d == 9)) return 6;
  if (m == 6 && d == 12) return 7;
  if ((m == 3 && d == 1) || (m == 8 && d == 8)) return 8;
  if (m == 11 && d == 4) return 9;
  if (m == 7 && d == 6)  return 10; // День рождения Кота-Батона!
  return 0;
}

void drawHolidayScreensaver(int hCode) {
  unsigned long t = millis();
  display.fillScreen(C_BG);

  const char* title = "С ПРАЗДНИКОМ!";
  uint16_t mainCol = C_YELLOW;

  if (hCode == 1) {
    title = "С НОВЫМ ГОДОМ!";
    mainCol = C_GREEN;
    display.fillTriangle(120, 38, 78, 94, 162, 94, C_GREEN);
    display.fillTriangle(120, 66, 66, 132, 174, 132, C_GREEN);
    display.fillTriangle(120, 96, 54, 170, 186, 170, C_GREEN);
    display.fillRect(108, 170, 24, 16, C_ORANGE);
    drawStarShape(120, 34, 12, C_YELLOW);
    uint16_t balls[4] = { C_RED, C_CYAN, C_YELLOW, C_PINK };
    for (int i = 0; i < 8; i++) {
      int bx = 84 + (i * 23) % 76;
      int by = 76 + (i * 19) % 88;
      display.fillCircle(bx, by, 4, balls[(i + t / 400) % 4]);
    }
  } else if (hCode == 2) {
    title = "ЛЮБВИ И ТЕПЛА!";
    mainCol = C_PINK;
    int pulse = 36 + (int)(sin(t / 240.0f) * 6.0f);
    drawHeartShape(120, 102, pulse, C_PINK);
  } else if (hCode == 3) {
    title = "С 23 ФЕВРАЛЯ!";
    mainCol = C_YELLOW;
    drawStarShape(120, 104, 48, C_RED);
    drawStarShape(120, 104, 26, C_YELLOW);
  } else if (hCode == 4) {
    title = "С 8 МАРТА!";
    mainCol = C_PINK;
    for (int k = 0; k < 6; k++) {
      float a = k * 1.0472f + (t / 1200.0f);
      display.fillCircle(120 + cos(a) * 28, 102 + sin(a) * 28, 18, C_PINK);
    }
    display.fillCircle(120, 102, 16, C_YELLOW);
  } else if (hCode == 5) {
    title = "ПОЕХАЛИ! 12 АПР";
    mainCol = C_CYAN;
    int ry = 108 + (int)(sin(t / 280.0f) * 8.0f);
    display.fillTriangle(120, ry - 46, 102, ry - 14, 138, ry - 14, C_RED);
    display.fillRoundRect(102, ry - 14, 36, 46, 8, C_WHITE);
    display.fillCircle(120, ry + 6, 10, C_CYAN);
    display.fillTriangle(108, ry + 32, 132, ry + 32, 120, ry + 54 + (t / 60) % 12, C_ORANGE);
  } else if (hCode == 6) {
    title = "С ДНЁМ ПОБЕДЫ!";
    mainCol = C_ORANGE;
    int r = (t / 18) % 62 + 10;
    uint16_t sc[4] = { C_RED, C_YELLOW, C_ORANGE, C_WHITE };
    for (int k = 0; k < 12; k++) {
      float a = k * 0.5236f;
      display.fillCircle(120 + cos(a) * r, 102 + sin(a) * r, 4, sc[k % 4]);
    }
  } else if (hCode == 8 || hCode == 10) {
    title = (hCode == 10) ? "С ДР, КОТ-БАТОН!" : "ДЕНЬ КОТИКОВ!";
    mainCol = C_YELLOW;
    display.fillTriangle(80, 96, 94, 58, 108, 96, C_YELLOW);
    display.fillTriangle(102, 96, 120, 48, 138, 96, C_YELLOW);
    display.fillTriangle(132, 96, 146, 58, 160, 96, C_YELLOW);
    display.fillRoundRect(80, 92, 80, 14, 4, C_YELLOW);
    drawHeartShape(120, 138, 22, C_PINK);
  } else {
    title = "С ПРАЗДНИКОМ!";
    mainCol = C_CYAN;
    display.fillRoundRect(56, 60, 128, 26, 4, C_WHITE);
    display.fillRoundRect(56, 86, 128, 26, 4, C_BLUE);
    display.fillRoundRect(56, 112, 128, 26, 4, C_RED);
  }

  display.fillRoundRect(8, 194, 224, 38, 10, C_DARK_CARD);
  display.drawRoundRect(8, 194, 224, 38, 10, mainCol);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(mainCol);
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(title);
  u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 220);
  u8g2_for_adafruit_gfx.print(title);
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 22.2: ЦВЕТНЫЕ АРКАНОИД, INVADERS И ЗМЕЙКА
// =========================================================================
// 8. Цветной умный Арканоид (240x240)
void runColorSaverArkanoid() {
  static uint8_t bricks[4][8];
  static float bx = 120.0f, by = 180.0f, vx = 3.6f, vy = -4.0f, padX = 96.0f;
  static float aimOffset = 0.0f;
  static bool init = false;

  int left = 0;
  int lastBrickX = 120;
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 8; c++) {
      if (bricks[r][c]) {
        left++;
        lastBrickX = 8 + c * 28 + 13;
      }
    }
  }

  if (!init || left == 0) {
    memset(bricks, 1, sizeof(bricks));
    bx = 120.0f; by = 180.0f;
    vx = (random(0, 2) ? 3.6f : -3.6f);
    vy = -4.0f;
    aimOffset = 0.0f;
    init = true;
  }

  float targetCenter = 120.0f;
  if (vy > 0.0f) {
    float simX = bx, simY = by, simVx = vx;
    while (simY < 216.0f) {
      simX += simVx;
      simY += vy;
      if (simX <= 5.0f) { simX = 5.0f; simVx = -simVx; }
      if (simX >= 234.0f) { simX = 234.0f; simVx = -simVx; }
    }
    targetCenter = simX + aimOffset;
  } else {
    targetCenter = bx * 0.65f + 120.0f * 0.35f;
  }

  float desiredPadX = constrain(targetCenter - 24.0f, 4.0f, 188.0f);
  float diff = desiredPadX - padX;
  float maxSpeed = 7.5f;
  if (fabs(diff) > maxSpeed) padX += (diff > 0 ? maxSpeed : -maxSpeed);
  else padX = desiredPadX;

  bx += vx; by += vy;
  if (bx <= 5.0f) { bx = 5.0f; vx = fabs(vx); }
  if (bx >= 234.0f) { bx = 234.0f; vx = -fabs(vx); }
  if (by <= 28.0f) { by = 28.0f; vy = fabs(vy); }

  if (by >= 214.0f && by <= 224.0f && bx >= padX - 4.0f && bx <= padX + 52.0f && vy > 0.0f) {
    vy = -fabs(vy);
    float hitNorm = (bx - (padX + 24.0f)) / 24.0f;
    vx = hitNorm * 4.8f;
    if (fabs(vx) < 1.8f) vx = (vx >= 0 ? 2.0f : -2.0f);
    aimOffset = (lastBrickX > bx) ? -11.0f : 11.0f;
  }
  if (by > 238.0f) { bx = padX + 24.0f; by = 195.0f; vy = -4.0f; }

  uint16_t rowCols[4] = { C_RED, C_ORANGE, C_YELLOW, C_GREEN };
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 8; c++) {
      if (!bricks[r][c]) continue;
      int rx = 8 + c * 28, ry = 34 + r * 14;
      if (bx >= rx - 4 && bx <= rx + 29 && by >= ry - 4 && by <= ry + 13) {
        bricks[r][c] = 0;
        vy = -vy;
      } else {
        display.fillRoundRect(rx, ry, 25, 10, 3, rowCols[r]);
      }
    }
  }
  display.fillRoundRect((int)padX, 220, 48, 8, 4, C_CYAN);
  display.fillCircle((int)bx, (int)by, 4, C_WHITE);
}

// 9. Цветной Космический бой (Space Invaders AI, 240x240)
void runColorSaverInvaders() {
  static uint8_t aliens[3][6];
  static float shipX = 108.0f, fleetX = 18.0f, fleetY = 34.0f, fleetDir = 1.1f;
  static float bulletX = -1.0f, bulletY = -1.0f, eBulletX = -1.0f, eBulletY = -1.0f;
  static int boomX = -1, boomY = -1, boomTimer = 0;
  static bool init = false;

  int alive = 0;
  for (int r = 0; r < 3; r++)
    for (int c = 0; c < 6; c++) alive += aliens[r][c];

  if (!init || alive == 0) {
    memset(aliens, 1, sizeof(aliens));
    fleetX = 18.0f; fleetY = 34.0f; fleetDir = 1.1f;
    bulletY = -1.0f; eBulletY = -1.0f; boomTimer = 0;
    init = true;
  }

  fleetX += fleetDir;
  if (fleetX > 52.0f || fleetX < 8.0f) {
    fleetDir = -fleetDir;
    fleetY += 5.0f;
    if (fleetY > 75.0f) fleetY = 34.0f;
  }

  float targetX = shipX;
  float bestDist = 999.0f;
  for (int r = 2; r >= 0; r--) {
    for (int c = 0; c < 6; c++) {
      if (aliens[r][c]) {
        float axCenter = fleetX + c * 30.0f + 10.0f;
        float dist = fabs(axCenter - (shipX + 12.0f)) + (2 - r) * 32.0f;
        if (dist < bestDist) {
          bestDist = dist;
          targetX = axCenter - 12.0f;
        }
      }
    }
  }

  bool dodging = false;
  if (eBulletY > 110.0f && fabs(eBulletX - (shipX + 12.0f)) < 28.0f) {
    dodging = true;
    if (shipX > 120.0f) targetX = max(8.0f, eBulletX - 44.0f);
    else targetX = min(208.0f, eBulletX + 22.0f);
  }

  float desiredX = constrain(targetX, 8.0f, 208.0f);
  float stepX = desiredX - shipX;
  float speed = dodging ? 5.8f : 3.8f;
  if (fabs(stepX) > speed) shipX += (stepX > 0 ? speed : -speed);
  else shipX = desiredX;

  if (!dodging && bulletY < 0.0f && fabs((shipX + 12.0f) - (desiredX + 12.0f)) < 8.0f) {
    bulletX = shipX + 12.0f;
    bulletY = 204.0f;
  }
  if (bulletY >= 0.0f) {
    bulletY -= 6.5f;
    display.fillRect((int)bulletX - 1, (int)bulletY, 3, 10, C_YELLOW);
    if (bulletY < 26.0f) bulletY = -1.0f;
  }

  if (eBulletY < 0.0f && alive > 0 && random(0, 22) == 0) {
    int rc = random(0, 6);
    for (int r = 2; r >= 0; r--) {
      if (aliens[r][rc]) {
        eBulletX = fleetX + rc * 30.0f + 10.0f;
        eBulletY = fleetY + r * 22.0f + 16.0f;
        break;
      }
    }
  }
  if (eBulletY >= 0.0f) {
    eBulletY += 3.6f;
    display.fillRect((int)eBulletX - 1, (int)eBulletY, 3, 8, C_RED);
    if (eBulletY > 236.0f) eBulletY = -1.0f;
  }

  uint16_t alienCols[3] = { C_PINK, C_PURPLE, C_GREEN };
  bool animStep = ((millis() / 300) % 2 == 0);
  for (int r = 0; r < 3; r++) {
    for (int c = 0; c < 6; c++) {
      if (!aliens[r][c]) continue;
      int ax = (int)fleetX + c * 30;
      int ay = (int)fleetY + r * 22;

      if (bulletY >= 0.0f && bulletX >= ax && bulletX <= ax + 20 && bulletY >= ay && bulletY <= ay + 15) {
        aliens[r][c] = 0;
        bulletY = -1.0f;
        boomX = ax + 10; boomY = ay + 8; boomTimer = 6;
        continue;
      }

      display.fillRoundRect(ax + 3, ay + 2, 14, 9, 3, alienCols[r]);
      display.fillRect(ax + 6, ay + 4, 2, 3, C_BG);
      display.fillRect(ax + 12, ay + 4, 2, 3, C_BG);
      if (animStep) {
        display.fillRect(ax + 1, ay + 11, 4, 4, alienCols[r]);
        display.fillRect(ax + 15, ay + 11, 4, 4, alienCols[r]);
      } else {
        display.fillRect(ax + 5, ay + 11, 4, 4, alienCols[r]);
        display.fillRect(ax + 11, ay + 11, 4, 4, alienCols[r]);
      }
    }
  }

  if (boomTimer > 0) {
    display.drawCircle(boomX, boomY, (7 - boomTimer) * 3, C_ORANGE);
    display.drawCircle(boomX, boomY, (7 - boomTimer) * 2, C_YELLOW);
    boomTimer--;
  }

  int sx = (int)shipX, sy = 212;
  display.fillTriangle(sx + 12, sy, sx + 1, sy + 16, sx + 23, sy + 16, C_CYAN);
  display.fillRect(sx + 10, sy + 6, 4, 6, C_WHITE);
}

// 10. Цветная Умная Змейка с обходом тупиков (BFS Space Evaluation, 240x240)
bool isColorSnakeBlocked(int x, int y, const int8_t* sx, const int8_t* sy, int len) {
  if (x < 1 || x > 28 || y < 4 || y > 28) return true;
  for (int i = 0; i < len - 1; i++) {
    if (sx[i] == x && sy[i] == y) return true;
  }
  return false;
}

int countColorSnakeSpace(int startX, int startY, const int8_t* sx, const int8_t* sy, int len) {
  uint8_t visited[30][30] = {0};
  int8_t qx[48], qy[48];
  int head = 0, tail = 0;
  qx[tail] = startX; qy[tail] = startY; tail++;
  visited[startX][startY] = 1;
  int count = 0;
  const int dx[4] = { 1, -1, 0, 0 };
  const int dy[4] = { 0, 0, 1, -1 };

  while (head < tail && count < 44) {
    int cx = qx[head], cy = qy[head];
    head++;
    count++;
    for (int d = 0; d < 4; d++) {
      int nx = cx + dx[d], ny = cy + dy[d];
      if (nx < 1 || nx > 28 || ny < 4 || ny > 28) continue;
      if (visited[nx][ny]) continue;
      if (isColorSnakeBlocked(nx, ny, sx, sy, len)) continue;
      visited[nx][ny] = 1;
      if (tail < 48) {
        qx[tail] = nx; qy[tail] = ny; tail++;
      }
    }
  }
  return count;
}

void runColorSaverSnake() {
  static int8_t sx[50], sy[50];
  static int len = 6, ax = 15, ay = 15;
  static bool init = false;
  static unsigned long lastStep = 0;

  if (!init) {
    len = 6;
    for (int i = 0; i < len; i++) { sx[i] = 12 - i; sy[i] = 14; }
    ax = random(2, 27); ay = random(5, 27);
    init = true;
  }

  if (millis() - lastStep > 65) {
    lastStep = millis();
    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    int bestD = -1;
    int bestScore = -99999;

    for (int d = 0; d < 4; d++) {
      int nx = sx[0] + dx[d];
      int ny = sy[0] + dy[d];
      if (isColorSnakeBlocked(nx, ny, sx, sy, len)) continue;

      int freeCells = countColorSnakeSpace(nx, ny, sx, sy, len);
      int distToApple = abs(nx - ax) + abs(ny - ay);

      int score = (freeCells >= len) ? (1000 - distToApple * 10 + freeCells) : (freeCells * 20 - distToApple);
      if (score > bestScore) {
        bestScore = score;
        bestD = d;
      }
    }

    if (bestD < 0) { init = false; return; }

    int nx = sx[0] + dx[bestD];
    int ny = sy[0] + dy[bestD];

    if (nx == ax && ny == ay) {
      if (len < 45) len++;
      for (int attempt = 0; attempt < 30; attempt++) {
        int tx = random(2, 27), ty = random(5, 27);
        if (!isColorSnakeBlocked(tx, ty, sx, sy, len)) {
          ax = tx; ay = ty;
          break;
        }
      }
    }

    for (int i = len - 1; i > 0; i--) {
      sx[i] = sx[i - 1];
      sy[i] = sy[i - 1];
    }
    sx[0] = nx;
    sy[0] = ny;
  }

  display.fillCircle(ax * 8 + 4, ay * 8 + 4, 4, C_RED);
  display.fillRect(ax * 8 + 4, ay * 8 - 1, 3, 2, C_GREEN);

  for (int i = 0; i < len; i++) {
    if (i == 0) display.fillRoundRect(sx[i] * 8, sy[i] * 8, 8, 8, 3, C_YELLOW);
    else display.fillRoundRect(sx[i] * 8 + 1, sy[i] * 8 + 1, 6, 6, 2, C_GREEN);
  }
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 22.3: ЦВЕТНЫЕ ДИНОЗАВР И ТЕТРИС (240x240)
// =========================================================================
// 11. Цветной Умный Динозаврик (Dino Runner AI, 240x240)
void runColorSaverDino() {
  static float dinoY = 176.0f, vy = 0.0f;
  static float obsX = 240.0f;
  static int obsW = 12, obsH = 26, obsType = 0, score = 0;
  const int groundY = 206;

  float speed = 4.6f + min(2.8f, (float)score * 0.05f);
  float jumpTriggerDist = 34.0f + speed * 15.0f + obsW * 0.8f;

  if (dinoY >= groundY - 30 && obsType == 0 && obsX > 34.0f && obsX < jumpTriggerDist) {
    vy = -10.8f;
  }

  vy += 0.82f;
  dinoY += vy;
  if (dinoY >= groundY - 30) {
    dinoY = groundY - 30;
    vy = 0.0f;
  }

  obsX -= speed;
  if (obsX < -24.0f) {
    obsX = 240.0f + random(24, 80);
    obsType = (score > 4 && random(0, 4) == 0) ? 1 : 0;
    if (obsType == 0) {
      obsW = random(10, 20);
      obsH = random(20, 32);
    } else {
      obsW = 20;
      obsH = 12;
    }
    score = (score + 1) % 999;
  }

  display.drawFastHLine(4, groundY, 232, C_LIGHT);
  display.drawFastHLine(4, groundY + 1, 232, C_GRAY);
  int dustX = 240 - ((millis() / 6) % 240);
  display.fillRect(dustX, groundY + 4, 10, 2, C_ORANGE);

  int cx = (int)obsX;
  if (obsType == 0) {
    display.fillRoundRect(cx, groundY - obsH, obsW, obsH, 3, C_GREEN);
    display.fillRoundRect(cx - 4, groundY - obsH + 6, 4, 10, 2, C_GREEN);
    display.fillRoundRect(cx + obsW, groundY - obsH + 10, 4, 8, 2, C_GREEN);
  } else {
    int py = 126;
    bool wingUp = ((millis() / 130) % 2 == 0);
    display.fillRoundRect(cx + 4, py + 4, 14, 6, 2, C_ORANGE);
    display.fillTriangle(cx, py + 7, cx + 5, py + 4, cx + 5, py + 9, C_YELLOW);
    if (wingUp) display.fillTriangle(cx + 6, py + 4, cx + 14, py + 4, cx + 10, py - 6, C_ORANGE);
    else        display.fillTriangle(cx + 6, py + 10, cx + 14, py + 10, cx + 10, py + 18, C_ORANGE);
  }

  int dx = 28, dy = (int)dinoY;
  display.fillRoundRect(dx + 8, dy, 16, 12, 3, C_CYAN);
  display.fillRect(dx + 18, dy + 3, 3, 3, C_BG);
  display.fillRoundRect(dx + 4, dy + 10, 14, 15, 3, C_CYAN);
  display.fillTriangle(dx - 3, dy + 14, dx + 5, dy + 14, dx + 5, dy + 22, C_CYAN);
  bool step = ((millis() / 95) % 2 == 0);
  if (dinoY < groundY - 31 || step) {
    display.fillRect(dx + 6, dy + 25, 3, 6, C_CYAN);
    display.fillRect(dx + 13, dy + 25, 3, 4, C_CYAN);
  } else {
    display.fillRect(dx + 6, dy + 25, 3, 4, C_CYAN);
    display.fillRect(dx + 13, dy + 25, 3, 6, C_CYAN);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(188, 44);
  u8g2_for_adafruit_gfx.print(score);
}

// 12. Цветной Умный Тетрис (7 цветных фигур, 240x240)
const uint16_t COLOR_TETRIS_SHAPES[7][4] = {
  { 0x0F00, 0x2222, 0x00F0, 0x4444 },
  { 0x6600, 0x6600, 0x6600, 0x6600 },
  { 0x0E40, 0x4C40, 0x4E00, 0x4640 },
  { 0x0E80, 0xC440, 0x2E00, 0x4460 },
  { 0x0E20, 0x44C0, 0x8E00, 0x6440 },
  { 0x06C0, 0x8C40, 0x06C0, 0x8C40 },
  { 0x0C60, 0x4C80, 0x0C60, 0x4C80 }
};

const uint16_t COLOR_TETRIS_PALETTE[7] = {
  C_CYAN, C_YELLOW, C_PURPLE, C_ORANGE, C_BLUE, C_GREEN, C_RED
};

bool colorTetrisCollides(const uint8_t well[16][10], int piece, int rot, int px, int py) {
  uint16_t mask = COLOR_TETRIS_SHAPES[piece][rot & 3];
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (mask & (0x8000 >> (r * 4 + c))) {
        int wx = px + c;
        int wy = py + r;
        if (wx < 0 || wx >= 10 || wy >= 16) return true;
        if (wy >= 0 && well[wy][wx] > 0) return true;
      }
    }
  }
  return false;
}

void runColorSaverTetris() {
  static uint8_t well[16][10];
  static int curPiece = 0, curRot = 0, curX = 3, curY = 0;
  static int targetRot = 0, targetX = 3;
  static bool needNewPiece = true;
  static unsigned long lastStep = 0;

  if (needNewPiece) {
    curPiece = random(0, 7);
    curRot = 0;
    curX = 3;
    curY = 0;
    needNewPiece = false;

    int bestScore = -999999;
    targetRot = 0;
    targetX = 3;

    for (int rot = 0; rot < 4; rot++) {
      for (int x = -2; x < 10; x++) {
        if (colorTetrisCollides(well, curPiece, rot, x, 0)) continue;
        int y = 0;
        while (!colorTetrisCollides(well, curPiece, rot, x, y + 1)) y++;

        uint8_t temp[16][10];
        memcpy(temp, well, sizeof(temp));
        uint16_t mask = COLOR_TETRIS_SHAPES[curPiece][rot];
        for (int r = 0; r < 4; r++) {
          for (int c = 0; c < 4; c++) {
            if (mask & (0x8000 >> (r * 4 + c))) {
              int wy = y + r, wx = x + c;
              if (wy >= 0 && wy < 16 && wx >= 0 && wx < 10) temp[wy][wx] = curPiece + 1;
            }
          }
        }

        int linesCleared = 0;
        for (int r = 0; r < 16; r++) {
          bool full = true;
          for (int c = 0; c < 10; c++) if (temp[r][c] == 0) full = false;
          if (full) linesCleared++;
        }

        int holes = 0, aggHeight = 0;
        for (int c = 0; c < 10; c++) {
          bool blockFound = false;
          for (int r = 0; r < 16; r++) {
            if (temp[r][c] > 0) {
              if (!blockFound) { aggHeight += (16 - r); blockFound = true; }
            } else if (blockFound) {
              holes++;
            }
          }
        }

        int score = linesCleared * 140 - aggHeight * 4 - holes * 28 + y * 3;
        if (score > bestScore) {
          bestScore = score;
          targetRot = rot;
          targetX = x;
        }
      }
    }
  }

  if (millis() - lastStep > 60) {
    lastStep = millis();
    if (curRot != targetRot) {
      int nextRot = (curRot + 1) & 3;
      if (!colorTetrisCollides(well, curPiece, nextRot, curX, curY)) curRot = nextRot;
    }
    if (curX < targetX && !colorTetrisCollides(well, curPiece, curRot, curX + 1, curY)) curX++;
    else if (curX > targetX && !colorTetrisCollides(well, curPiece, curRot, curX - 1, curY)) curX--;

    if (!colorTetrisCollides(well, curPiece, curRot, curX, curY + 1)) {
      curY++;
    } else {
      uint16_t mask = COLOR_TETRIS_SHAPES[curPiece][curRot];
      for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
          if (mask & (0x8000 >> (r * 4 + c))) {
            int wy = curY + r, wx = curX + c;
            if (wy >= 0 && wy < 16 && wx >= 0 && wx < 10) well[wy][wx] = curPiece + 1;
          }
        }
      }
      for (int r = 15; r >= 0; r--) {
        bool full = true;
        for (int c = 0; c < 10; c++) if (well[r][c] == 0) full = false;
        if (full) {
          for (int rr = r; rr > 0; rr--) memcpy(well[rr], well[rr - 1], 10);
          memset(well[0], 0, 10);
          r++;
        }
      }
      for (int c = 0; c < 10; c++) {
        if (well[1][c] > 0) { memset(well, 0, sizeof(well)); break; }
      }
      needNewPiece = true;
    }
  }

  int cell = 12;
  int ox = 60, oy = 34;
  display.drawRect(ox - 2, oy - 2, 10 * cell + 4, 16 * cell + 4, C_CYAN);
  for (int r = 0; r < 16; r++) {
    for (int c = 0; c < 10; c++) {
      if (well[r][c] > 0) {
        display.fillRoundRect(ox + c * cell, oy + r * cell, cell - 1, cell - 1, 2, COLOR_TETRIS_PALETTE[well[r][c] - 1]);
      }
    }
  }
  uint16_t mask = COLOR_TETRIS_SHAPES[curPiece][curRot];
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (mask & (0x8000 >> (r * 4 + c))) {
        int wy = curY + r, wx = curX + c;
        if (wy >= 0 && wy < 16 && wx >= 0 && wx < 10) {
          display.fillRoundRect(ox + wx * cell, oy + wy * cell, cell - 1, cell - 1, 2, COLOR_TETRIS_PALETTE[curPiece]);
        }
      }
    }
  }
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 22.4.1: ПОНГ, 3D-КУБ И ТУННЕЛЬ
// =========================================================================
void runColorSaverPong() {
  static float bx = 120.0f, by = 130.0f, vx = 4.2f, vy = 2.6f;
  static float p1 = 110.0f, p2 = 110.0f;
  static float aimOff1 = 0.0f, aimOff2 = 0.0f;
  static int s1 = 0, s2 = 0;

  float targetY1 = 110.0f, targetY2 = 110.0f;
  if (vx < 0.0f) {
    float sx = bx, sy = by, svy = vy;
    while (sx > 16.0f) {
      sx += vx; sy += svy;
      if (sy <= 30.0f) { sy = 30.0f; svy = -svy; }
      if (sy >= 232.0f) { sy = 232.0f; svy = -svy; }
    }
    targetY1 = sy - 18.0f + aimOff1;
  } else {
    float sx = bx, sy = by, svy = vy;
    while (sx < 224.0f) {
      sx += vx; sy += svy;
      if (sy <= 30.0f) { sy = 30.0f; svy = -svy; }
      if (sy >= 232.0f) { sy = 232.0f; svy = -svy; }
    }
    targetY2 = sy - 18.0f + aimOff2;
  }

  float maxPadSpd = 5.2f;
  p1 += constrain(constrain(targetY1, 30.0f, 198.0f) - p1, -maxPadSpd, maxPadSpd);
  p2 += constrain(constrain(targetY2, 30.0f, 198.0f) - p2, -maxPadSpd, maxPadSpd);

  bx += vx; by += vy;
  if (by <= 30.0f) { by = 30.0f; vy = fabs(vy); }
  if (by >= 232.0f) { by = 232.0f; vy = -fabs(vy); }

  if (bx <= 16.0f && by >= p1 - 4.0f && by <= p1 + 40.0f && vx < 0.0f) {
    vx = fabs(vx);
    vy = ((by - (p1 + 18.0f)) / 18.0f) * 4.2f;
    if (fabs(vy) < 1.2f) vy = (vy >= 0 ? 1.4f : -1.4f);
    aimOff1 = random(-10, 11);
  }
  if (bx >= 224.0f && by >= p2 - 4.0f && by <= p2 + 40.0f && vx > 0.0f) {
    vx = -fabs(vx);
    vy = ((by - (p2 + 18.0f)) / 18.0f) * 4.2f;
    if (fabs(vy) < 1.2f) vy = (vy >= 0 ? 1.4f : -1.4f);
    aimOff2 = random(-10, 11);
  }

  if (bx < 4.0f)  { s2++; bx = 120.0f; by = 130.0f; vx = 4.2f; }
  if (bx > 236.0f){ s1++; bx = 120.0f; by = 130.0f; vx = -4.2f; }
  if (s1 > 9 || s2 > 9) { s1 = 0; s2 = 0; }

  for (int y = 32; y < 236; y += 12) display.drawFastVLine(120, y, 6, C_GRAY);
  display.fillRoundRect(8, (int)p1, 6, 36, 3, C_CYAN);
  display.fillRoundRect(226, (int)p2, 6, 36, 3, C_PINK);
  display.fillCircle((int)bx, (int)by, 4, C_YELLOW);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(92, 54); u8g2_for_adafruit_gfx.print(s1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(138, 54); u8g2_for_adafruit_gfx.print(s2);
}

void runColorSaver3DCube() {
  float a = millis() / 700.0f;
  float b = millis() / 1100.0f;
  float v[8][3] = {
    {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},
    {-1,-1, 1},{1,-1, 1},{1,1, 1},{-1,1, 1}
  };
  int px[8], py[8];
  for (int i = 0; i < 8; i++) {
    float x = v[i][0], y = v[i][1], z = v[i][2];
    float x1 = x * cos(a) - z * sin(a);
    float z1 = x * sin(a) + z * cos(a);
    float y2 = y * cos(b) - z1 * sin(b);
    float z2 = y * sin(b) + z1 * cos(b) + 3.4f;
    px[i] = 120 + (int)((x1 * 124.0f) / z2);
    py[i] = 132 + (int)((y2 * 124.0f) / z2);
  }
  const int e[12][2] = {{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
  uint16_t edgeCols[3] = { C_CYAN, C_PINK, C_YELLOW };
  for (int i = 0; i < 12; i++) {
    uint16_t col = edgeCols[i / 4];
    display.drawLine(px[e[i][0]], py[e[i][0]], px[e[i][1]], py[e[i][1]], col);
    display.drawLine(px[e[i][0]] + 1, py[e[i][0]], px[e[i][1]] + 1, py[e[i][1]], col);
  }
}

void drawScreensaverFrame() {
  unsigned long t = millis();

  if (lastSaverSwitchTime == 0) lastSaverSwitchTime = t;
  if (t - lastSaverSwitchTime > 120000UL) {
    lastSaverSwitchTime = t;
    activeSaverId = getNextUniqueSaver(15);
  }

  time_t now = time(nullptr);
  if (now > 1600000000) {
    struct tm tmNow;
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&now, &tmNow);
    int hCode = getTodayHolidayCode(tmNow.tm_mon + 1, tmNow.tm_mday);
    if (hCode > 0) {
      drawHolidayScreensaver(hCode);
      return;
    }
  }

  display.fillScreen(C_BG);

  if (activeSaverId == 0) {
    // 0: Неоновый геометрический 3D-туннель (240x240)
    uint16_t cols[5] = { C_CYAN, C_PINK, C_YELLOW, C_GREEN, C_PURPLE };
    float baseAng = t / 1200.0f;
    float zoom = fmod(t / 18.0f, 22.0f);

    for (int ring = 0; ring < 7; ring++) {
      float r = ring * 22.0f + zoom;
      if (r < 6.0f || r > 152.0f) continue;

      float ang = baseAng + ring * 0.24f;
      uint16_t col = cols[ring % 5];
      int px[6], py[6];

      for (int k = 0; k < 6; k++) {
        float a = ang + k * 1.0472f;
        px[k] = 120 + (int)(cos(a) * r);
        py[k] = 132 + (int)(sin(a) * r);
      }

      for (int k = 0; k < 6; k++) {
        int next = (k + 1) % 6;
        display.drawLine(px[k], py[k], px[next], py[next], col);
        if (r > 55.0f) {
          display.drawLine(px[k] + 1, py[k], px[next] + 1, py[next], col);
        }
      }
    }
    display.fillCircle(120, 132, 3, C_WHITE);
  }
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 22.4.2: ОСТАЛЬНЫЕ ЗАСТАВКИ И ЧАСЫ
// =========================================================================
  else if (activeSaverId == 1) {
    if (!starsInit) {
      for (int i = 0; i < 45; i++) {
        stars3d[i].x = random(-120, 120);
        stars3d[i].y = random(-120, 120);
        stars3d[i].z = random(10, 240);
      }
      starsInit = true;
    }
    for (int i = 0; i < 45; i++) {
      stars3d[i].z -= 5.5f;
      if (stars3d[i].z <= 2.0f) {
        stars3d[i].x = random(-120, 120);
        stars3d[i].y = random(-120, 120);
        stars3d[i].z = 240.0f;
      }
      int sx = 120 + (int)((stars3d[i].x / stars3d[i].z) * 140.0f);
      int sy = 128 + (int)((stars3d[i].y / stars3d[i].z) * 140.0f);
      int px = 120 + (int)((stars3d[i].x / (stars3d[i].z + 14.0f)) * 140.0f);
      int py = 128 + (int)((stars3d[i].y / (stars3d[i].z + 14.0f)) * 140.0f);
      if (sx >= 0 && sx < 240 && sy >= 26 && sy < 240) {
        uint16_t col = (stars3d[i].z < 85.0f) ? C_WHITE : (stars3d[i].z < 160.0f ? C_CYAN : C_BLUE);
        display.drawLine(px, py, sx, sy, col);
      }
    }
  }
  else if (activeSaverId == 2) {
    uint16_t fishCols[3] = { C_ORANGE, C_CYAN, C_YELLOW };
    for (int f = 0; f < 3; f++) {
      int dir = (f % 2 == 0) ? 1 : -1;
      int fx = (dir == 1)
        ? (((t / (18 + f * 5)) + f * 80) % 280 - 20)
        : (260 - (((t / (20 + f * 4)) + f * 90) % 280));
      int fy = 72 + f * 52 + (int)(sin(t / 450.0f + f) * 8.0f);
      display.fillEllipse(fx, fy, 16, 8, fishCols[f]);
      display.fillTriangle(fx - dir * 14, fy, fx - dir * 24, fy - 8, fx - dir * 24, fy + 8, fishCols[f]);
      display.fillCircle(fx + dir * 8, fy - 2, 2, C_BG);
    }
    for (int b = 0; b < 6; b++) {
      int bx = 30 + b * 36;
      int by = 235 - ((t / 22 + b * 40) % 205);
      display.drawCircle(bx, by, 3, C_BLUE);
    }
  }
  else if (activeSaverId == 3) {
    display.setTextSize(2);
    for (int col = 0; col < 12; col++) {
      int x = 8 + col * 19;
      int headY = 26 + (((t / 18) + col * 43) % 234);
      for (int k = 0; k < 5; k++) {
        int y = headY - k * 18;
        if (y >= 26 && y < 230) {
          display.setTextColor(k == 0 ? C_WHITE : (k < 3 ? C_GREEN : 0x0320));
          display.setCursor(x, y);
          display.print(((col + k + t / 120) % 2 == 0) ? "1" : "0");
        }
      }
    }
    display.setTextSize(1);
  }
  else if (activeSaverId == 4) {
    // 4: Неоновые орбитальные космические часы (240x240)
    int cx = 120, cy = 132;
    int hr = 12, mn = 0, sc = 0;
    if (now > 1600000000) {
      struct tm tmNow;
      setenv("TZ", tzString.c_str(), 1);
      tzset();
      localtime_r(&now, &tmNow);
      hr = tmNow.tm_hour;
      mn = tmNow.tm_min;
      sc = tmNow.tm_sec;
    } else {
      sc = (t / 1000) % 60;
      mn = (t / 60000) % 60;
      hr = (t / 3600000) % 24;
    }

    display.drawCircle(cx, cy, 94, 0x2104);
    display.drawCircle(cx, cy, 80, 0x2104);
    display.drawCircle(cx, cy, 66, 0x2104);

    // 1. Внешняя орбита — ЧАСЫ (жёлтая толстая дуга)
    int hrDeg = ((hr % 12) * 30) + (mn / 2);
    if (hrDeg == 0 && hr > 0) hrDeg = 360;
    for (int d = 0; d <= hrDeg; d += 2) {
      float a = (d - 90) * PI / 180.0f;
      int x = cx + (int)(cos(a) * 94);
      int y = cy + (int)(sin(a) * 94);
      display.fillCircle(x, y, 2, C_YELLOW);
    }

    // 2. Средняя орбита — МИНУТЫ (циановая дуга + светящийся спутник)
    int minDeg = mn * 6;
    for (int d = 0; d <= minDeg; d += 2) {
      float a = (d - 90) * PI / 180.0f;
      int x = cx + (int)(cos(a) * 80);
      int y = cy + (int)(sin(a) * 80);
      display.fillCircle(x, y, 2, C_CYAN);
    }
    float aMin = (minDeg - 90) * PI / 180.0f;
    display.fillCircle(cx + (int)(cos(aMin) * 80), cy + (int)(sin(aMin) * 80), 5, C_WHITE);

    // 3. Внутренняя орбита — СЕКУНДЫ (розовая дуга)
    int secDeg = sc * 6;
    for (int d = 0; d <= secDeg; d += 3) {
      float a = (d - 90) * PI / 180.0f;
      int x = cx + (int)(cos(a) * 66);
      int y = cy + (int)(sin(a) * 66);
      display.fillCircle(x, y, 1, C_PINK);
    }

    // Крупные цифры времени в центре орбит
    char tb[10];
    snprintf(tb, sizeof(tb), (t / 500) % 2 == 0 ? "%02d:%02d" : "%02d %02d", hr, mn);
    display.setFont(&FreeSansBold18pt7b);
    display.setTextSize(1);
    display.setTextColor(C_WHITE);
    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds("00:00", 0, 0, &x1, &y1, &w, &h);
    display.setCursor(cx - (int)w / 2, cy + (int)h / 2 - 2);
    display.print(tb);
    display.setFont(NULL);
  }
  else if (activeSaverId == 5) {
    display.drawCircle(120, 130, 35, 0x0320);
    display.drawCircle(120, 130, 70, 0x0320);
    display.drawCircle(120, 130, 98, 0x0320);
    float ang = t / 420.0f;
    int rx = 120 + (int)(cos(ang) * 98.0f);
    int ry = 130 + (int)(sin(ang) * 98.0f);
    display.drawLine(120, 130, rx, ry, C_GREEN);
    display.fillCircle(120 + (int)(cos(ang - 0.6f) * 62.0f), 130 + (int)(sin(ang - 0.6f) * 62.0f), 3, C_YELLOW);
  }
  else if (activeSaverId == 6) {
    for (int i = 0; i < 24; i++) {
      int dx = (i * 29 + 11) % 236;
      int dy = 26 + (((t / 8) + i * 37) % 209);
      display.drawLine(dx, dy, dx - 2, dy + 10, C_BLUE);
      if (dy > 222) display.drawCircle(dx, 232, (dy - 222) / 2, C_CYAN);
    }
  }
  else if (activeSaverId == 7) {
    display.fillCircle(190, 56, 18, C_YELLOW);
    display.fillCircle(198, 52, 16, C_BG);
    for (int i = 0; i < 28; i++) {
      int sx = (i * 47 + (int)(sin(t / 600.0f + i) * 12)) % 236 + 2;
      int sy = 26 + (((t / 24) + i * 31) % 212);
      display.fillCircle(sx, sy, (i % 3 == 0) ? 2 : 1, C_WHITE);
    }
  }
  else if (activeSaverId == 8)  runColorSaverArkanoid();
  else if (activeSaverId == 9)  runColorSaverInvaders();
  else if (activeSaverId == 10) runColorSaverSnake();
  else if (activeSaverId == 11) runColorSaverDino();
  else if (activeSaverId == 12) runColorSaverTetris();
  else if (activeSaverId == 13) runColorSaverPong();
  else                          runColorSaver3DCube();

  if (now > 1600000000) {
    struct tm tmTop;
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&now, &tmTop);
    char topBuf[28];
    snprintf(topBuf, sizeof(topBuf), "%02d:%02d   %02d.%02d.%04d",
             tmTop.tm_hour, tmTop.tm_min, tmTop.tm_mday, tmTop.tm_mon + 1, tmTop.tm_year + 1900);
    display.fillRect(0, 0, 240, 22, C_DARK_CARD);
    display.drawFastHLine(0, 22, 240, C_GRAY);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    int tw = u8g2_for_adafruit_gfx.getUTF8Width(topBuf);
    u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 16);
    u8g2_for_adafruit_gfx.print(topBuf);
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 23.1: ВЕБ-ПУЛЬТ В PROGMEM (1/2)
// =========================================================================
const char WEB_HEAD[] PROGMEM = R"rawliteral(<!DOCTYPE html><html lang='ru'><head>
<meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>Кот-Батон V7.4 Пульт</title><style>
body{font-family:sans-serif;background:#0f172a;color:#f8fafc;margin:0;padding:12px;max-width:480px;margin:auto}
h2{text-align:center;color:#38bdf8;margin:4px 0 12px}
.card{background:#1e293b;border-radius:12px;padding:12px;margin-bottom:10px}
.title{font-size:11px;text-transform:uppercase;color:#94a3b8;margin-bottom:8px;letter-spacing:0.5px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.grid3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
button{background:#334155;color:#fff;border:none;padding:11px 6px;border-radius:9px;font-size:13px;font-weight:bold;cursor:pointer}
button:active{background:#0284c7}
.accent{background:#0284c7}.tama{background:#059669}.mute{background:#b45309}.danger{background:#be123c}
.row{display:flex;gap:8px;margin-bottom:8px}
input,select,textarea{flex:1;padding:10px;border-radius:9px;border:1px solid #475569;background:#0f172a;color:#fff;font-size:14px;width:100%;box-sizing:border-box}
textarea{min-height:54px;resize:vertical}
.send-btn{width:100%;padding:12px;font-size:15px;margin-top:6px}
#reply{margin-top:8px;padding:10px;border-radius:9px;background:#0f172a;border:1px solid #334155;font-size:14px;color:#e0f2fe;min-height:40px;white-space:pre-wrap;word-wrap:break-word}
.err-box{margin-top:8px;padding:9px;border-radius:9px;background:#450a0a;border:1px solid #ef4444;color:#fecaca;font-size:13px;display:none}
.st-txt{margin-top:6px;font-size:13px;color:#38bdf8}
</style></head><body><h2>Кот-Батон V7.4</h2>

<div class='card'><div class='title'>1. Чат с Котом-Батоном</div>
<textarea id='msg' placeholder='Напишите сообщение для Кота-Батона...' onkeydown="if(event.key==='Enter'&&!event.shiftKey){event.preventDefault();sendChat();}"></textarea>
<button class='accent send-btn' onclick='sendChat()'>Отправить сообщение</button>
<div id='reply'>)rawliteral";

const char WEB_MID[] PROGMEM = R"rawliteral(</div><div id='aiErrBox' class='err-box'></div></div>

<div class='card'><div class='title'>2. Экраны (повторное нажатие = 1 тап)</div>
<div class='grid' style='margin-bottom:8px'>
<button class='accent' onclick="cmd('page=0')">0. Глаза (Домой)</button>
<button class='tama' onclick="cmd('nextpage=1')">След. экран (Долгий)</button>
</div>
<div class='grid3'>
<button onclick="cmd('page=1')">1. Часы</button>
<button onclick="cmd('page=2')">2. Погода (5)</button>
<button onclick="cmd('page=3')">3. Чат ИИ</button>
<button onclick="cmd('page=4')">4. Пиксель-арт</button>
<button onclick="cmd('page=5')">5. Игра К-Н-Б</button>
<button onclick="cmd('page=6')">6. Кактус</button>
<button onclick="cmd('page=7')">7. Календарь</button>
<button onclick="cmd('page=8')">8. Кубик D6</button>
<button onclick="cmd('page=9')">9. Монетка</button>
<button onclick="cmd('page=10')">10. D12 / D20</button>
<button onclick="cmd('page=11')">11. Валюты</button>
<button onclick="cmd('page=12')">12. Фазы Луны</button>
<button onclick="cmd('page=13')">13. Какой день</button>
<button onclick="cmd('page=14')">14. Солнце</button>
<button onclick="cmd('page=15')">15. Система</button>
<button class='tama' style='grid-column:span 2' onclick="cmd('page=16')">16. Живая открытка (12)</button>
<button class='mute' onclick="cmd('saver=1')">Заставка (15)</button>
</div></div>

<div class='card'><div class='title'>3. Действия тач-кнопки на текущем экране</div>
<div class='grid3' style='margin-bottom:8px'>
<button class='accent' onclick="cmd('tap=1')">1 тап (Действие)</button>
<button class='tama' onclick="cmd('tap=2')">2 тапа (Свет/D12)</button>
<button class='tama' onclick="cmd('tap=3')">3 тапа (Роль/Уход)</button>
</div>
<div class='grid3'>
<button onclick="cmd('joke=1')">Шутка ИИ</button>
<button onclick="cmd('cat=1')">Новый арт</button>
<button onclick="cmd('rps=1')">Бросок К-Н-Б</button>
<button onclick="cmd('d6=1')">Бросок D6</button>
<button onclick="cmd('coin=1')">Монетка</button>
<button onclick="cmd('dpoly=1')">Бросок D20</button>
</div></div>)rawliteral";
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 23.2: ВЕБ-ПУЛЬТ В PROGMEM (2/2)
// =========================================================================
const char WEB_TAIL[] PROGMEM = R"rawliteral(<div class='card'><div class='title'>4. Свой рисунок для ИИ (Экран 4)</div>
<div class='row'><input id='artPromptIn' placeholder='Что нарисовать? (сова, меч, котик)'></div>
<button class='accent' style='width:100%' onclick='genCustomArt()'>Нарисовать на экране</button></div>

<div class='card'><div class='title'>5. Характер Кота-Батона (7 ролей)</div><div class='grid3'>
<button class='tama' onclick="cmd('char=0')">Кот-Батон</button>
<button class='tama' onclick="cmd('char=1')">Учёный</button>
<button class='tama' onclick="cmd('char=2')">Хулиган</button>
<button class='tama' onclick="cmd('char=3')">Мечтатель</button>
<button class='tama' onclick="cmd('char=4')">Робот</button>
<button class='tama' onclick="cmd('char=5')">Принцесса</button>
</div><div style='margin-top:8px;display:grid;grid-template-columns:1fr 1fr;gap:8px'>
<button class='tama' onclick="cmd('char=6')">Ниндзя-Кот</button>
<button id='autoMoodBtn' class='accent' onclick='toggleAutoMood()'>Автороли: ВКЛ/ВЫКЛ</button>
</div></div>

<div class='card'><div class='title'>6. Звук, яркость и сенсор</div><div class='grid'>
<button class='accent' onclick="cmd('bright=1')">Яркость экрана</button>
<button class='accent' onclick="cmd('sound=1')">Мелодия (15 шт)</button>
<button id='muteBtn' class='tama' onclick='toggleMute()'>Звук: ВКЛ/ВЫКЛ</button>
<button id='touchBtn' class='tama' onclick='toggleTouch()'>Тач-кнопка: ВКЛ/ВЫКЛ</button>
</div></div>

<div class='card'><div class='title'>7. Город и часовой пояс</div>
<div class='row'><select id='cityPreset' onchange='pickPreset()'>
<option value=''>-- Быстрый выбор города --</option>
<option value='Magnitogorsk|YEKT-5'>Магнитогорск (UTC+5)</option>
<option value='Chelyabinsk|YEKT-5'>Челябинск (UTC+5)</option>
<option value='Yekaterinburg|YEKT-5'>Екатеринбург (UTC+5)</option>
<option value='Ufa|YEKT-5'>Уфа (UTC+5)</option>
<option value='Moscow|MSK-3'>Москва (UTC+3)</option>
<option value='Saint Petersburg|MSK-3'>Санкт-Петербург (UTC+3)</option>
<option value='Kazan|MSK-3'>Казань (UTC+3)</option>
<option value='Samara|SAMT-4'>Самара (UTC+4)</option>
<option value='Novosibirsk|NOVT-7'>Новосибирск (UTC+7)</option>
</select></div>
<div class='row'><input id='cityIn' placeholder='Город'><input id='tzIn' style='max-width:100px' placeholder='TZ'></div>
<button class='tama' style='width:100%' onclick='saveCity()'>Применить город</button>
<div id='cityStatus' class='st-txt'></div></div>

<div class='card'><div class='title'>8. API-ключ нейросети (ИИ)</div><div class='row'><select id='prov' onchange='loadProvKey()'>
<option value='0'>Z.ai GLM-4.5-Flash (Бесплатно)</option>
<option value='3'>GigaChat (Сбер)</option>
<option value='1'>DeepSeek</option>
<option value='2'>Alibaba Qwen</option>
</select></div><div class='row'><input id='apikey' type='text' placeholder='Вставьте API-ключ...'>
<button class='tama' style='width:auto;padding:0 14px' onclick='saveKey()'>Сохранить</button></div><div id='keyStatus' class='st-txt'></div></div>

<div class='card'><div class='title'>9. Настройка Wi-Fi</div>
<div class='row'><select id='wifiScanSel' onchange="if(this.value)document.getElementById('wifiSsidIn').value=this.value;"><option value=''>-- Нажмите «Найти» --</option></select>
<button class='tama' style='width:auto;padding:0 12px' onclick='scanWifi()'>Найти</button></div>
<div class='row'><input id='wifiSsidIn' placeholder='Или введите имя сети Wi-Fi'></div>
<div class='row'><input id='wifiPassIn' type='text' placeholder='Пароль от Wi-Fi'></div>
<button class='accent' style='width:100%' onclick='saveWifi()'>Сохранить Wi-Fi и перезагрузить</button>
<div id='wifiStatus' class='st-txt'></div>
<button class='danger' style='width:100%;margin-top:8px' onclick='resetWifi()'>Сбросить Wi-Fi</button></div>

<script>
let isWaitingChat=false;
function cmd(q){if(q==='joke=1')document.getElementById('reply').innerText='Генерирую шутку...';fetch('/cmd?'+q+'&t='+Date.now(),{cache:'no-store'}).catch(()=>{});}
async function genCustomArt(){let p=document.getElementById('artPromptIn').value.trim();if(!p)return;document.getElementById('artPromptIn').value='';await fetch('/customart?prompt='+encodeURIComponent(p),{cache:'no-store'});}
function pickPreset(){let v=document.getElementById('cityPreset').value;if(!v)return;let p=v.split('|');document.getElementById('cityIn').value=p[0];document.getElementById('tzIn').value=p[1];}
async function saveCity(){let c=document.getElementById('cityIn').value.trim();let z=document.getElementById('tzIn').value.trim();if(!c)return;document.getElementById('cityStatus').innerText='Обновляю...';let r=await fetch('/savecity?city='+encodeURIComponent(c)+'&tz='+encodeURIComponent(z),{cache:'no-store'});document.getElementById('cityStatus').innerText=await r.text();}
async function toggleMute(){let r=await(await fetch('/cmd?mute=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('muteBtn');b.innerText=(r==='MUTED')?'Звук: ВЫКЛ':'Звук: ВКЛ';b.className=(r==='MUTED')?'mute':'tama';}
async function toggleTouch(){let r=await(await fetch('/cmd?touch=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('touchBtn');b.innerText=(r==='LOCKED')?'Тач-кнопка: ВЫКЛ (Блок)':'Тач-кнопка: ВКЛ';b.className=(r==='LOCKED')?'mute':'tama';}
async function toggleAutoMood(){let r=await(await fetch('/cmd?automood=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('autoMoodBtn');b.innerText=(r==='ON')?'Автороли: ВКЛ':'Автороли: ВЫКЛ';b.className=(r==='ON')?'accent':'mute';}
function updateAiUi(d){let rep=document.getElementById('reply');let eb=document.getElementById('aiErrBox');if(d.text&&rep.innerText!==d.text)rep.innerText=d.text;if(d.error&&d.error.length>0){eb.style.display='block';eb.innerText='Ошибка ИИ: '+d.error;}else{eb.style.display='none';eb.innerText='';}}
async function sendChat(){let m=document.getElementById('msg').value.trim();if(!m)return;let rep=document.getElementById('reply');let eb=document.getElementById('aiErrBox');isWaitingChat=true;rep.innerText='Кот-Батон думает...';eb.style.display='none';document.getElementById('msg').value='';await fetch('/chat?text='+encodeURIComponent(m),{cache:'no-store'});for(let i=0;i<15;i++){await new Promise(r=>setTimeout(r,1000));let d=await(await fetch('/status?t='+Date.now(),{cache:'no-store'})).json();if(!d.busy){updateAiUi(d);break;}}isWaitingChat=false;}
async function loadProvKey(){let p=document.getElementById('prov').value;document.getElementById('keyStatus').innerText='Загружаю...';let k=await(await fetch('/getkey?prov='+p,{cache:'no-store'})).text();document.getElementById('apikey').value=k;document.getElementById('keyStatus').innerText=k?'Ключ загружен':'Ключ не задан';}
async function saveKey(){let k=document.getElementById('apikey').value.trim();let p=document.getElementById('prov').value;document.getElementById('keyStatus').innerText='Сохраняю...';let r=await fetch('/savekey?prov='+p+'&key='+encodeURIComponent(k),{cache:'no-store'});document.getElementById('keyStatus').innerText=await r.text();}
async function scanWifi(){let sel=document.getElementById('wifiScanSel');document.getElementById('wifiStatus').innerText='Сканирую сети...';try{let r=await(await fetch('/scanwifi?t='+Date.now(),{cache:'no-store'})).text();sel.innerHTML=r;document.getElementById('wifiStatus').innerText='Выберите сеть из списка';}catch(e){document.getElementById('wifiStatus').innerText='Ошибка поиска';}}
async function saveWifi(){let s=document.getElementById('wifiSsidIn').value.trim();let p=document.getElementById('wifiPassIn').value;if(!s)return;document.getElementById('wifiStatus').innerText='Сохранено! Перезагрузка...';try{await fetch('/savewifi?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(p),{cache:'no-store'});}catch(e){}}
function resetWifi(){if(confirm('Сбросить Wi-Fi?'))fetch('/cmd?resetwifi=1',{cache:'no-store'});}
window.onload=async()=>{document.getElementById('prov').value=')rawliteral";

void handleAppPage() {
  String thoughtEsc = htmlEscape(aiThought);
  String provStr = String(aiProvider);
  const char* tailEnd = "';loadProvKey();};setInterval(async()=>{if(isWaitingChat)return;try{let d=await(await fetch('/status?t='+Date.now(),{cache:'no-store'})).json();if(!d.busy)updateAiUi(d);}catch(e){}},3500);</script></body></html>";

  size_t totalLen = strlen_P(WEB_HEAD) + thoughtEsc.length() + strlen_P(WEB_MID) +
                    strlen_P(WEB_TAIL) + provStr.length() + strlen(tailEnd);

  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Connection", "close");
  server.setContentLength(totalLen);
  server.send(200, "text/html; charset=utf-8", "");

  server.sendContent_P(WEB_HEAD);
  server.sendContent(thoughtEsc);
  server.sendContent_P(WEB_MID);
  server.sendContent_P(WEB_TAIL);
  server.sendContent(provStr);
  server.sendContent(tailEnd);
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 23.3: API-ОБРАБОТЧИКИ ВЕБ-ПУЛЬТА
// =========================================================================
bool pendingJokeRequest = false;
bool pendingCatArtRequest = false;
bool touchLocked = false;
unsigned long lastUserInteraction = 0;

void handleWebCmd() {
  unsigned long now = millis();
  lastUserInteraction = now;
  lastActivity = now;
  if (isAsleep) {
    isAsleep = false;
    triggerNextUniqueMoodAndChar();
  }
  server.sendHeader("Connection", "close");

  // 1, 2 или 3 тапа — полная эмуляция физической тач-кнопки на текущем экране
  if (server.hasArg("tap")) {
    int tCount = server.arg("tap").toInt();
    if (tCount == 1)      handleSingleTapAction();
    else if (tCount == 2) handleDoubleTapAction();
    else if (tCount == 3) handleTripleTapAction();
  }

  // Следующий экран — полная эмуляция длинного удержания (800 мс)
  if (server.hasArg("nextpage")) {
    if (currentPage == 16) {
      currentPage = 0;
      triggerNextUniqueMoodAndChar();
      playHappySound();
    } else {
      currentPage = (currentPage + 1) % 17;
      if (currentPage == 0)       triggerNextUniqueMoodAndChar();
      else if (currentPage == 1)  clockSubMode = 0;
      else if (currentPage == 2)  weatherSubPage = 0;
      else if (currentPage == 3)  aiPageOpenedTime = now;
      else if (currentPage == 5)  { rpsChoice = -1; rpsSpinning = false; }
      else if (currentPage == 7)  calMonthOffset = 0;
      else if (currentPage == 8)  diceD6Spin = false;
      else if (currentPage == 9)  coinSpin = false;
      else if (currentPage == 10) { polyDiceSpin = false; fortuneCookieActive = false; }
      else if (currentPage == 13) dayInfoOffset = 0;
      else if (currentPage == 14) sunSubPage = 0;
      else if (currentPage == 16) biomeIndex = getNextUniqueBiome();
      playTapSound();
    }
  }

  if (server.hasArg("page")) {
    int p = server.arg("page").toInt();
    if (p >= 0 && p < 17) {
      if (currentPage == p) {
        handleSingleTapAction();
      } else {
        if (p == 0 && currentPage != 0) triggerNextUniqueMoodAndChar();
        currentPage = p;
        clockSubMode = 0;
        weatherSubPage = 0;
        calMonthOffset = 0;
        dayInfoOffset = 0;
        sunSubPage = 0;
        if (p == 3) aiPageOpenedTime = now;
        if (p == 5) { rpsChoice = -1; rpsSpinning = false; }
        if (p == 8) diceD6Spin = false;
        if (p == 9) coinSpin = false;
        if (p == 10) { polyDiceSpin = false; fortuneCookieActive = false; }
        if (p == 16) biomeIndex = getNextUniqueBiome();
        playTapSound();
      }
    }
  }
  if (server.hasArg("mood")) {
    currentPage = 0;
    triggerNextUniqueMoodAndChar();
    affectionLevel = min(100, affectionLevel + 5);
    savePreferences();
    playTapSound();
  }
  if (server.hasArg("char")) {
    currentPage = 0;
    int cId = constrain(server.arg("char").toInt(), 0, 6);
    startUniqueCharacterCycle(cId);
    savePreferences();
    playHappySound();
  }
  if (server.hasArg("automood")) {
    autoMoodEnabled = !autoMoodEnabled;
    savePreferences();
    if (autoMoodEnabled) triggerNextUniqueMoodAndChar();
    playTapSound();
    server.send(200, "text/plain", autoMoodEnabled ? "ON" : "OFF");
    return;
  }
  if (server.hasArg("sound")) {
    playRandomMelody();
  }
  if (server.hasArg("bright")) {
    setScreenBrightness(!highBrightness);
    playTapSound();
  }
  if (server.hasArg("mute")) {
    soundMuted = !soundMuted;
    savePreferences();
    if (!soundMuted) playTapSound();
    server.send(200, "text/plain", soundMuted ? "MUTED" : "UNMUTED");
    return;
  }
  if (server.hasArg("touch")) {
    touchLocked = !touchLocked;
    playTapSound();
    server.send(200, "text/plain", touchLocked ? "LOCKED" : "UNLOCKED");
    return;
  }
  if (server.hasArg("c_wat")) { currentPage = 6; waterCactus(); }
  if (server.hasArg("c_lgt")) { currentPage = 6; boostCactusLight(); }
  if (server.hasArg("c_car")) { currentPage = 6; fertilizeCactus(); }

  if (server.hasArg("joke"))  { currentPage = 3; aiPageOpenedTime = now; pendingJokeRequest = true; aiThought = "Генерирую шутку..."; playTapSound(); }
  if (server.hasArg("cat"))   { currentPage = 4; pendingCustomArtPrompt = ""; pendingCatArtRequest = true; playTapSound(); }
  if (server.hasArg("rps"))   { currentPage = 5; startRpsGame(); }
  if (server.hasArg("d6"))    { currentPage = 8; rollDiceD6(); }
  if (server.hasArg("coin"))  { currentPage = 9; flipCoin(); }
  if (server.hasArg("dpoly")) { currentPage = 10; rollDicePoly(false); }
  if (server.hasArg("dpoly_sw")) { currentPage = 10; rollDicePoly(true); }
  if (server.hasArg("saver")) {
    isAsleep = true;
    lastSaverSwitchTime = now;
    activeSaverId = getNextUniqueSaver(15);
    playTapSound();
  }
  if (server.hasArg("resetwifi")) {
    prefs.begin("kotbaton", false);
    prefs.remove("wifi_ssid");
    prefs.remove("wifi_pass");
    prefs.end();
    server.send(200, "text/plain", "OK");
    delay(500);
    ESP.restart();
    return;
  }
  server.send(200, "text/plain", "OK");
}
void handleWebChat() {
  lastUserInteraction = millis();
  lastActivity = millis();
  isAsleep = false;
  server.sendHeader("Connection", "close");
  if (server.hasArg("text")) {
    pendingChatText = server.arg("text");
    pendingChatText.trim();
    if (pendingChatText.length() > 0) {
      pendingChatRequest = true;
      currentPage = 3;
      aiPageOpenedTime = millis();
      aiThought = "Думаю над ответом...";
    }
  }
  server.send(200, "text/plain", "OK");
}

void handleWebStatus() {
  server.sendHeader("Connection", "close");
  bool busy = pendingChatRequest || pendingJokeRequest || pendingCatArtRequest;
  JSONVar obj;
  obj["busy"] = busy;
  obj["text"] = aiThought;
  obj["error"] = lastAiError;
  server.send(200, "application/json", JSON.stringify(obj));
}

void handleCustomArt() {
  lastUserInteraction = millis();
  lastActivity = millis();
  isAsleep = false;
  server.sendHeader("Connection", "close");
  if (server.hasArg("prompt")) {
    pendingCustomArtPrompt = server.arg("prompt");
    pendingCustomArtPrompt.trim();
    currentPage = 4;
    pendingCatArtRequest = true;
  }
  server.send(200, "text/plain", "OK");
}

void handleGetKey() {
  server.sendHeader("Connection", "close");
  int prov = server.hasArg("prov") ? server.arg("prov").toInt() : 0;
  prefs.begin("kotbaton", true);
  String k = prefs.getString(("key_" + String(prov)).c_str(), "");
  prefs.end();
  server.send(200, "text/plain", k);
}

void handleSaveKey() {
  server.sendHeader("Connection", "close");
  int prov = server.hasArg("prov") ? server.arg("prov").toInt() : 0;
  String k = server.hasArg("key") ? server.arg("key") : "";
  k.trim();
  aiProvider = prov;
  aiApiKey = k;
  gigaAccessToken = "";
  prefs.begin("kotbaton", false);
  prefs.putInt("ai_prov", aiProvider);
  prefs.putString(("key_" + String(aiProvider)).c_str(), aiApiKey);
  prefs.putString("ai_key", aiApiKey);
  prefs.end();
  playHappySound();
  server.send(200, "text/plain; charset=utf-8", aiApiKey.isEmpty() ? "Ключ очищен" : "Ключ сохранён!");
}

void handleSaveCity() {
  server.sendHeader("Connection", "close");
  String newCity = server.hasArg("city") ? server.arg("city") : "";
  String newTz = server.hasArg("tz") ? server.arg("tz") : "";
  newCity.trim();
  newTz.trim();
  if (newCity.length() > 0) {
    cityName = newCity;
    if (newTz.length() > 0) tzString = newTz;
    cachedCoordsCity = "";
    prefs.begin("kotbaton", false);
    prefs.putString("city", cityName);
    prefs.putString("tz", tzString);
    prefs.end();
    setenv("TZ", tzString.c_str(), 1); tzset();
    getWeatherAndForecast();
    lastWeatherUpdate = millis();
    currentPage = 2; weatherSubPage = 0; isAsleep = false; lastUserInteraction = millis(); lastActivity = millis();
    playHappySound();
    server.send(200, "text/plain; charset=utf-8", "Город: " + cityName + " (" + tzString + ")");
  } else {
    server.send(400, "text/plain; charset=utf-8", "Пустой город");
  }
}

void handleScanWifi() {
  server.sendHeader("Connection", "close");
  int n = WiFi.scanNetworks();
  String opts = "<option value=''>-- Выберите сеть (" + String(max(0, n)) + ") --</option>";
  for (int i = 0; i < n; i++) {
    String s = WiFi.SSID(i);
    if (s.length() > 0) {
      opts += "<option value='" + htmlEscape(s) + "'>" + htmlEscape(s) + " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
    }
  }
  WiFi.scanDelete();
  server.send(200, "text/html; charset=utf-8", opts);
}

void handleSaveWifi() {
  server.sendHeader("Connection", "close");
  String s = server.hasArg("ssid") ? server.arg("ssid") : "";
  String p = server.hasArg("pass") ? server.arg("pass") : "";
  s.trim();
  if (s.length() > 0) {
    prefs.begin("kotbaton", false);
    prefs.putString("wifi_ssid", s);
    prefs.putString("wifi_pass", p);
    prefs.end();
    playHappySound();
    server.send(200, "text/plain; charset=utf-8", "OK");
    delay(800);
    ESP.restart();
  } else {
    server.send(400, "text/plain; charset=utf-8", "Empty SSID");
  }
}

void setupWebServerRoutes() {
  server.on("/", HTTP_GET, handleAppPage);
  server.on("/cmd", HTTP_GET, handleWebCmd);
  server.on("/chat", HTTP_GET, handleWebChat);
  server.on("/status", HTTP_GET, handleWebStatus);
  server.on("/customart", HTTP_GET, handleCustomArt);
  server.on("/getkey", HTTP_GET, handleGetKey);
  server.on("/savekey", HTTP_GET, handleSaveKey);
  server.on("/savecity", HTTP_GET, handleSaveCity);
  server.on("/scanwifi", HTTP_GET, handleScanWifi);
  server.on("/savewifi", HTTP_GET, handleSaveWifi);
  server.begin();
}

/// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 24.1.1: ФИЗИКА ГЛАЗ И ОБРАБОТЧИКИ ТАПОВ
// =========================================================================
int charBag[7], charBagPos = 99, lastShownChar = -1;
int moodBag[10], moodBagPos = 99, lastShownMood = -1;

void refillMoodBagForCurrentChar() {
  for (int i = 0; i < 10; i++) moodBag[i] = i;
  for (int i = 9; i > 0; i--) {
    int j = random(0, i + 1);
    int tmp = moodBag[i]; moodBag[i] = moodBag[j]; moodBag[j] = tmp;
  }
  if (moodBag[0] == lastShownMood) {
    int tmp = moodBag[0]; moodBag[0] = moodBag[9]; moodBag[9] = tmp;
  }
  moodBagPos = 0;
}

int getNextUniqueCharacter() {
  if (charBagPos >= 7) {
    for (int i = 0; i < 7; i++) charBag[i] = i;
    for (int i = 6; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = charBag[i]; charBag[i] = charBag[j]; charBag[j] = tmp;
    }
    if (charBag[0] == lastShownChar) {
      int tmp = charBag[0]; charBag[0] = charBag[6]; charBag[6] = tmp;
    }
    charBagPos = 0;
  }
  lastShownChar = charBag[charBagPos++];
  return lastShownChar;
}

void startUniqueCharacterCycle(int forcedChar = -1) {
  int nextChar = (forcedChar >= 0 && forcedChar <= 6) ? forcedChar : getNextUniqueCharacter();
  lastShownChar = nextChar;
  refillMoodBagForCurrentChar();
  lastShownMood = moodBag[moodBagPos++];
  applyMood(nextChar, lastShownMood);
}

void triggerNextUniqueMoodAndChar() {
  if (moodBagPos >= 10) {
    startUniqueCharacterCycle(-1);
  } else {
    lastShownMood = moodBag[moodBagPos++];
    applyMood(currentPersonality, lastShownMood);
  }
}

void updateEyePhysics() {
  unsigned long now = millis();

  if (now > nextLookTime) {
    float dx = random(-16, 17);
    float dy = random(-11, 12);
    leftEye.targetX = (120 - EYE_SPACING) + dx;
    rightEye.targetX = (120 + EYE_SPACING) + dx;
    leftEye.targetY = EYE_CENTER_Y + dy;
    rightEye.targetY = EYE_CENTER_Y + dy;
    nextLookTime = now + random(1800, 4800);
  }

  leftEye.x += (leftEye.targetX - leftEye.x) * 0.16f;
  leftEye.y += (leftEye.targetY - leftEye.y) * 0.16f;
  rightEye.x += (rightEye.targetX - rightEye.x) * 0.16f;
  rightEye.y += (rightEye.targetY - rightEye.y) * 0.16f;

  if (!isBlinking && now > nextBlinkTime) {
    isBlinking = true;
    blinkClosing = true;
    blinkProgress = 0.0f;
  }
  if (isBlinking) {
    if (blinkClosing) {
      blinkProgress += 0.28f;
      if (blinkProgress >= 1.0f) {
        blinkProgress = 1.0f;
        blinkClosing = false;
      }
    } else {
      blinkProgress -= 0.24f;
      if (blinkProgress <= 0.0f) {
        blinkProgress = 0.0f;
        isBlinking = false;
        nextBlinkTime = now + random(2400, 6200);
      }
    }
  }
  leftEye.blinkFactor = blinkProgress;
  rightEye.blinkFactor = blinkProgress;

  if (autoMoodEnabled && now > nextMoodChangeTime) {
    triggerNextUniqueMoodAndChar();
  }
}

bool lastTouchState = false;
unsigned long touchDownTime = 0;
unsigned long lastTapReleaseTime = 0;
int tapCount = 0;
bool longPressHandled = false;
bool showingWebAddress = false;
unsigned long webAddressShownTime = 0;
int lastChimeHour = -1;

void handleSingleTapAction() {
  if (showingWebAddress) {
    showingWebAddress = false;
    playTapSound();
    return;
  }
  if (currentPage == 0) {
    triggerNextUniqueMoodAndChar();
    savePreferences();
    playTapSound();
  } else if (currentPage == 1)  { clockSubMode = (clockSubMode + 1) % 2; playTapSound(); }
  else if (currentPage == 2)    { weatherSubPage = (weatherSubPage + 1) % 5; playTapSound(); }
  else if (currentPage == 3)    { aiPageOpenedTime = millis(); pendingJokeRequest = true; playTapSound(); }
  else if (currentPage == 4)    { pendingCustomArtPrompt = ""; pendingCatArtRequest = true; playTapSound(); }
  else if (currentPage == 5)    { startRpsGame(); }
  else if (currentPage == 6)    { waterCactus(); }
  else if (currentPage == 7)    { calMonthOffset = (calMonthOffset + 1) % 12; playTapSound(); }
  else if (currentPage == 8)    { rollDiceD6(); }
  else if (currentPage == 9)    { flipCoin(); }
  else if (currentPage == 10)   { rollDicePoly(false); }
  else if (currentPage == 11)   { rateUsdRub = 0.0f; lastRatesUpdate = 0; playTapSound(); }
  else if (currentPage == 13)   { dayInfoOffset++; playTapSound(); }
  else if (currentPage == 14)   { sunSubPage = (sunSubPage + 1) % 2; playTapSound(); }
  else if (currentPage == 16)   { biomeIndex = getNextUniqueBiome(); playTapSound(); }
  else playTapSound();
}

void handleDoubleTapAction() {
  if (currentPage == 6) {
    boostCactusLight();
  } else if (currentPage == 10) {
    rollDicePoly(true);
  } else {
    setScreenBrightness(!highBrightness);
    playTapSound();
  }
}

void handleTripleTapAction() {
  if (currentPage == 6) {
    fertilizeCactus();
  } else if (currentPage == 10) {
    triggerFortuneCookie();
  } else {
    currentPage = 0;
    int nextPers = getNextUniqueCharacter();
    startUniqueCharacterCycle(nextPers);
    savePreferences();
    playHappySound();
  }
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 24.1.2: СЕНСОР И SETUP()
// =========================================================================
void handleTouchButton() {
  if (touchLocked) { tapCount = 0; return; }

  unsigned long now = millis();
  static bool idleLevelKnown = false;
  static int idleLevel = LOW;
  static unsigned long lastDebounceTime = 0;
  static bool prevStableState = false;
  static bool isSuperLongHandled = false;

  int rawRead = digitalRead(TOUCH_PIN);
  if (!idleLevelKnown) { idleLevel = rawRead; idleLevelKnown = true; }

  bool rawPressed = (rawRead != idleLevel);
  if (rawPressed != lastTouchState) {
    lastDebounceTime = now;
    lastTouchState = rawPressed;
  }
  if ((now - lastDebounceTime) < 45) return;

  bool pinState = rawPressed;
  if (pinState && !prevStableState) {
    touchDownTime = now;
    longPressHandled = false;
    isSuperLongHandled = false;
  }

  if (pinState && !isSuperLongHandled && (now - touchDownTime >= 4000UL)) {
    isSuperLongHandled = true;
    tapCount = 0;
    lastActivity = now;
    lastUserInteraction = now;
    isAsleep = false;
    showingWebAddress = true;
    webAddressShownTime = now;
    showWebAppAddressScreen();
  }

  if (pinState && !longPressHandled && (now - touchDownTime >= 800UL)) {
    longPressHandled = true;
    tapCount = 0;
    lastActivity = now;
    lastUserInteraction = now;

    if (showingWebAddress) {
      showingWebAddress = false;
      playTapSound();
      prevStableState = pinState;
      return;
    }

    if (isAsleep) {
      isAsleep = false;
      currentPage = 0;
      triggerNextUniqueMoodAndChar();
      playHappySound();
      prevStableState = pinState;
      return;
    }

    if (currentPage == 16) {
      currentPage = 0;
      triggerNextUniqueMoodAndChar();
      playHappySound();
      prevStableState = pinState;
      return;
    }

    currentPage = (currentPage + 1) % 17;
    if (currentPage == 0)      triggerNextUniqueMoodAndChar();
    else if (currentPage == 1) clockSubMode = 0;
    else if (currentPage == 2) weatherSubPage = 0;
    else if (currentPage == 3) aiPageOpenedTime = now;
    else if (currentPage == 5) { rpsChoice = -1; rpsSpinning = false; }
    else if (currentPage == 7) calMonthOffset = 0;
    else if (currentPage == 8) diceD6Spin = false;
    else if (currentPage == 9) coinSpin = false;
    else if (currentPage == 10) { polyDiceSpin = false; fortuneCookieActive = false; }
    else if (currentPage == 13) dayInfoOffset = 0;
    else if (currentPage == 14) sunSubPage = 0;
    else if (currentPage == 16) biomeIndex = getNextUniqueBiome();
    playTapSound();
  }

  if (!pinState && prevStableState) {
    bool wasTap = !longPressHandled && !isSuperLongHandled && (now - touchDownTime >= 45);
    if (isAsleep) {
      if (wasTap) {
        isAsleep = false;
        currentPage = 0;
        triggerNextUniqueMoodAndChar();
        lastActivity = now;
        lastUserInteraction = now;
        playTapSound();
      }
    } else if (wasTap) {
      tapCount++;
      lastTapReleaseTime = now;
      lastActivity = now;
      lastUserInteraction = now;
    }
  }

  if (tapCount > 0 && !pinState && (now - lastTapReleaseTime > 320UL)) {
    int count = tapCount;
    tapCount = 0;
    if (count >= 5 && currentPage == 0) {
      triggerSecretAnimation(1);
      playBatmanMelody();
    } else if (count == 1) {
      handleSingleTapAction();
    } else if (count == 2) {
      handleDoubleTapAction();
    } else {
      handleTripleTapAction();
    }
  }
  prevStableState = pinState;
}

void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());
  pinMode(TOUCH_PIN, INPUT);

  ledcSetup(1, 2000, 8);
  ledcAttachPin(BUZZER_PIN, 1);
  ledcWriteTone(1, 0);

  ledcSetup(2, 5000, 8);
  ledcAttachPin(TFT_BLK, 2);
  setScreenBrightness(true);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(240, 240, SPI_MODE3);
  tft.setRotation(2);
  tft.fillScreen(C_BG);

  if (display.getBuffer() == nullptr) {
    tft.setTextColor(C_RED);
    tft.setTextSize(2);
    tft.setCursor(16, 100);
    tft.println("NO RAM FOR CANVAS!");
    tft.setCursor(16, 130);
    tft.printf("Free: %u B", ESP.getMaxAllocHeap());
    while (true) delay(1000);
  }

  u8g2_for_adafruit_gfx.begin(display);
  u8g2_for_adafruit_gfx.setFontMode(1);

  loadPreferences();
  loadCactus();

  leftEye.x = 120 - EYE_SPACING;
  rightEye.x = 120 + EYE_SPACING;
  leftEye.y = EYE_CENTER_Y;
  rightEye.y = EYE_CENTER_Y;
  leftEye.targetX = leftEye.x;
  rightEye.targetX = rightEye.x;
  leftEye.targetY = leftEye.y;
  rightEye.targetY = rightEye.y;

  startUniqueCharacterCycle(currentPersonality);

  display.fillScreen(C_BG);
  drawUltraProEye(leftEye, true);
  drawUltraProEye(rightEye, false);
  pushFrame();

  if (smartConnectWiFi(false)) {
    configTime(0, 0, "ntp1.vniiftri.ru", "ntp.msk-ix.ru", "ru.pool.ntp.org");
    setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
    tzset();
    MDNS.begin("kotbaton");
    setupWebServerRoutes();
    showWebAppAddressScreen();
    delay(3500);
    display.fillScreen(C_BG);
    drawUltraProEye(leftEye, true);
    drawUltraProEye(rightEye, false);
    pushFrame();
    getWeatherAndForecast();
    lastWeatherUpdate = millis();
  } else if (isOfflineMode) {
    aiThought = String(FPSTR(offlineThoughtsList[getNextUniqueThoughtIdx()]));
  }

  lastActivity = millis();
  lastUserInteraction = millis();
  lastAutoScreenTime = millis();
}


// =========================================================================
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 24.2: ГЛАВНЫЙ ЦИКЛ LOOP()
// =========================================================================
void loop() {
  unsigned long now = millis();

  static unsigned long lastWifiRetry = 0;
  if (!inConfigMode && isOfflineMode && !wifiSsid.isEmpty() && (now - lastWifiRetry > 600000UL)) {
    lastWifiRetry = now;
    if (smartConnectWiFi(true)) {
      isOfflineMode = false;
      configTime(0, 0, "ntp1.vniiftri.ru", "ntp.msk-ix.ru", "ru.pool.ntp.org");
      setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
      tzset();
      MDNS.begin("kotbaton");
      setupWebServerRoutes();
      getWeatherAndForecast();
      lastWeatherUpdate = millis();
    }
  }

  if (inConfigMode || (!isOfflineMode && WiFi.status() == WL_CONNECTED)) {
    server.handleClient();
  }
  if (inConfigMode) {
    delay(5);
    return;
  }

  handleTouchButton();
  updateCactusNeeds();

  if (showingWebAddress) {
    if (millis() - webAddressShownTime > 4000UL) {
      showingWebAddress = false;
    } else {
      delay(15);
      return;
    }
  }

  static int lastNightState = -1;
  int currentNightState = isSilentNightTime() ? 1 : 0;
  if (currentNightState != lastNightState) {
    lastNightState = currentNightState;
    setScreenBrightness(currentNightState == 0);
  }

  if (pendingChatRequest) {
    String q = pendingChatText;
    pendingChatText = "";
    String prompt = "Ты милый и остроумный настольный робот Кот-Батон. Ответь коротко (1-2 предложения, без смайлов и разметки) на сообщение: " + q;
    String ans = askAiAssistant(prompt, 35000, true, 260, false);
    if (ans.length() > 0) {
      aiThought = ans;
      currentPage = 3;
      aiPageOpenedTime = millis();
      playHappySound();
    } else {
      aiThought = String(FPSTR(offlineThoughtsList[getNextUniqueThoughtIdx()]));
      currentPage = 3;
      aiPageOpenedTime = millis();
    }
    pendingChatRequest = false;
    lastActivity = millis();
    lastUserInteraction = millis();
  }

  if (pendingJokeRequest) {
    fetchAiThought();
    pendingJokeRequest = false;
    lastActivity = millis();
    lastUserInteraction = millis();
  }

  if (pendingCatArtRequest) {
    String subj = pendingCustomArtPrompt;
    pendingCustomArtPrompt = "";
    fetchAiCatArt(subj);
    pendingCatArtRequest = false;
    lastActivity = millis();
    lastUserInteraction = millis();
  }

  if (!isOfflineMode && WiFi.status() == WL_CONNECTED && (now - lastWeatherUpdate > 1800000UL)) {
    lastWeatherUpdate = now;
    getWeatherAndForecast();
  }

  time_t nowSec = time(nullptr);
  if (nowSec >= 1600000000) {
    struct tm tNow;
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&nowSec, &tNow);
    if (tNow.tm_min == 0 && tNow.tm_sec < 3 && tNow.tm_hour != lastChimeHour) {
      lastChimeHour = tNow.tm_hour;
      int hCode = getTodayHolidayCode(tNow.tm_mon + 1, tNow.tm_mday);
      if (hCode == 1) playYolochka();
      else playHourlyMelody();
    }
  }

  now = millis();
  unsigned long idleElapsed = (now >= lastUserInteraction) ? (now - lastUserInteraction) : 0;

  // Автовозврат с любых экранов на глаза через 35 сек бездействия (кроме Экрана 16)
  if (!isAsleep && currentPage != 16 && idleElapsed > 35000UL) {
    if (currentPage != 0 || clockSubMode != 0 || weatherSubPage != 0 || calMonthOffset != 0 || sunSubPage != 0 || dayInfoOffset != 0) {
      if (currentPage != 0) triggerNextUniqueMoodAndChar();
      currentPage = 0;
      clockSubMode = 0;
      weatherSubPage = 0;
      calMonthOffset = 0;
      sunSubPage = 0;
      dayInfoOffset = 0;
    }
  }

  // Переход в умный скринсейвер после 90 сек бездействия (кроме Экрана 16)
  if (!isAsleep && currentPage != 16 && idleElapsed > 90000UL) {
    isAsleep = true;
    lastSaverSwitchTime = now;
    activeSaverId = getNextUniqueSaver(15);
  }

  if (isAsleep) {
    drawScreensaverFrame();
    pushFrame();
    delay(25);
    return;
  }

  switch (currentPage) {
    case 0:
      display.fillScreen(C_BG);
      updateEyePhysics();
      drawUltraProEye(leftEye, true);
      drawUltraProEye(rightEye, false);
      drawSecretOverlay();
      break;
    case 1:  drawClockPage(); break;
    case 2:  drawWeatherPage(); break;
    case 3:  drawAiThoughtPage(); break;
    case 4:  drawAiArtPage(); break;
    case 5:  drawRpsPage(); break;
    case 6:  drawCactusPage(); break;
    case 7:  drawCalendarPage(); break;
    case 8:  drawDiceD6Page(); break;
    case 9:  drawCoinPage(); break;
    case 10: drawPolyDicePage(); break;
    case 11: drawCurrencyPage(); break;
    case 12: drawMoonPage(); break;
    case 13: drawKindDayPage(); break;
    case 14: drawSunPage(); break;
    case 15: drawSystemPage(); break;
    case 16: drawLivePostcardPage(); break;
    default: currentPage = 0; break;
  }

  pushFrame();
  delay(20);
}
