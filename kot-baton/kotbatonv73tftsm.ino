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
// ПРОШИВКА KOT-BATON V7.4 — БЛОК 14.1: ЭКРАН 3 (ЧАТ ИИ С АВТОПРОКРУТКОЙ)
// =========================================================================
unsigned long aiPageOpenedTime = 0;
String lastWrappedAiText = "";
int aiTotalTextLines = 0;

int countWrappedLines(const String& text, int maxWidth) {
  String line = "";
  String word = "";
  int linesCount = 0;

  for (unsigned int i = 0; i <= text.length(); i++) {
    char c = (i < text.length()) ? text.charAt(i) : ' ';
    if (c == ' ' || c == '\n' || i == text.length()) {
      String testLine = line.length() > 0 ? (line + " " + word) : word;
      if (u8g2_for_adafruit_gfx.getUTF8Width(testLine.c_str()) > maxWidth && line.length() > 0) {
        linesCount++;
        line = word;
      } else {
        line = testLine;
      }
      word = "";
      if (c == '\n' && line.length() > 0) {
        linesCount++;
        line = "";
      }
    } else {
      word += c;
    }
  }
  if (line.length() > 0) linesCount++;
  return max(1, linesCount);
}

void drawWrappedUtf8Scrolled(const String& text, int x, int baseY, int maxWidth, int lineHeight, int scrollOffsetPx, int clipTop, int clipBottom) {
  String line = "";
  String word = "";
  int lineIndex = 0;

  for (unsigned int i = 0; i <= text.length(); i++) {
    char c = (i < text.length()) ? text.charAt(i) : ' ';
    if (c == ' ' || c == '\n' || i == text.length()) {
      String testLine = line.length() > 0 ? (line + " " + word) : word;
      if (u8g2_for_adafruit_gfx.getUTF8Width(testLine.c_str()) > maxWidth && line.length() > 0) {
        int drawY = baseY + lineIndex * lineHeight - scrollOffsetPx;
        if (drawY >= clipTop && drawY <= clipBottom) {
          u8g2_for_adafruit_gfx.setCursor(x, drawY);
          u8g2_for_adafruit_gfx.print(line);
        }
        lineIndex++;
        line = word;
      } else {
        line = testLine;
      }
      word = "";
      if (c == '\n' && line.length() > 0) {
        int drawY = baseY + lineIndex * lineHeight - scrollOffsetPx;
        if (drawY >= clipTop && drawY <= clipBottom) {
          u8g2_for_adafruit_gfx.setCursor(x, drawY);
          u8g2_for_adafruit_gfx.print(line);
        }
        lineIndex++;
        line = "";
      }
    } else {
      word += c;
    }
  }

  if (line.length() > 0) {
    int drawY = baseY + lineIndex * lineHeight - scrollOffsetPx;
    if (drawY >= clipTop && drawY <= clipBottom) {
      u8g2_for_adafruit_gfx.setCursor(x, drawY);
      u8g2_for_adafruit_gfx.print(line);
    }
  }
}

void drawWrappedUtf8(String text, int x, int y, int maxWidth, int lineHeight, int maxLines) {
  drawWrappedUtf8Scrolled(text, x, y, maxWidth, lineHeight, 0, y - lineHeight, y + (maxLines - 1) * lineHeight + 4);
}

void drawAiThoughtPage() {
  unsigned long now = millis();
  if (aiPageOpenedTime == 0) aiPageOpenedTime = now;

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  if (aiThought != lastWrappedAiText) {
    lastWrappedAiText = aiThought;
    aiTotalTextLines = countWrappedLines(aiThought, 204);
    aiPageOpenedTime = now;
  }

  const int lineHeight = 23;
  const int visibleLines = 6;
  int extraLines = max(0, aiTotalTextLines - visibleLines);
  int maxScrollPx = extraLines * lineHeight;

  // Вычисляем плавную вертикальную прокрутку: 2.5 сек пауза сверху -> плавный скролл -> 2.5 сек пауза снизу
  int scrollOffset = 0;
  unsigned long scrollDurationMs = (unsigned long)maxScrollPx * 45UL; // ~22 пикселя/сек
  if (maxScrollPx > 0) {
    unsigned long cycleMs = 2500UL + scrollDurationMs + 2500UL;
    unsigned long phase = (now - aiPageOpenedTime) % cycleMs;
    if (phase < 2500UL) {
      scrollOffset = 0;
    } else if (phase < 2500UL + scrollDurationMs) {
      scrollOffset = (int)(((phase - 2500UL) * (unsigned long)maxScrollPx) / scrollDurationMs);
    } else {
      scrollOffset = maxScrollPx;
    }
  }

  // Продлеваем время до автовозврата на глаза, если текст длинный, чтобы успеть дочитать
  unsigned long pageTimeout = max(45000UL, scrollDurationMs + 10000UL);
  if (now - aiPageOpenedTime > pageTimeout) {
    aiPageOpenedTime = 0;
    currentPage = 0;
    return;
  }

  display.fillScreen(C_BG);
  display.fillRoundRect(8, 8, 224, 34, 10, C_DARK_CARD);
  display.drawRoundRect(8, 8, 224, 34, 10, C_CYAN);

  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(18, 31);
  u8g2_for_adafruit_gfx.print(isOfflineMode ? "ШУТКА ОТ КОТА" : "МЫСЛИ КОТА ИИ");

  display.fillRoundRect(8, 48, 224, 152, 12, C_DARK_CARD);
  display.drawRoundRect(8, 48, 224, 152, 12, C_BLUE);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  drawWrappedUtf8Scrolled(aiThought, 15, 72, 204, lineHeight, scrollOffset, 66, 195);

  // Полоса прокрутки справа внутри рамки, если текст длинный
  if (maxScrollPx > 0) {
    int barTrackH = 136;
    int barH = max(16, (visibleLines * barTrackH) / aiTotalTextLines);
    int barY = 56 + (scrollOffset * (barTrackH - barH)) / maxScrollPx;
    display.fillRoundRect(225, barY, 3, barH, 1, C_CYAN);
  }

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

  int16_t x1, y1;
  uint16_t w, h;

  if (weatherSubPage == 0) {
    // 0: СЕЙЧАС (Крупная температура FreeSansBold18pt7b x2)
    display.drawBitmap(14, 54, getBigIcon(weatherMain), 32, 32,
                       weatherMain == "Clear" ? C_YELLOW : (weatherMain == "Rain" ? C_BLUE : C_LIGHT));

    char tStr[16];
    snprintf(tStr, sizeof(tStr), "%+.0f", temperature);
    display.setFont(&FreeSansBold18pt7b);
    display.setTextSize(2);
    display.setTextColor(C_WHITE);
    display.getTextBounds(tStr, 0, 0, &x1, &y1, &w, &h);
    int tx = max(56, 214 - (int)w);
    display.setCursor(tx, 93);
    display.print(tStr);
    display.setTextSize(1);
    display.setFont(NULL);

    // Крупный знак градуса ° справа от цифр
    display.drawCircle(224, 53, 5, C_CYAN);
    display.drawCircle(224, 53, 4, C_CYAN);

    display.fillRoundRect(8, 102, 224, 96, 12, C_DARK_CARD);
    display.drawRoundRect(8, 102, 224, 96, 12, C_BLUE);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(18, 134);
    u8g2_for_adafruit_gfx.print(weatherDesc);

    char feelBuf[32];
    snprintf(feelBuf, sizeof(feelBuf), "Влаж: %d%%  Ощ: %+.0f°", humidity, feelsLike);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(18, 178);
    u8g2_for_adafruit_gfx.print(feelBuf);
  }
  else if (weatherSubPage == 1) {
    // 1: МЕТЕОСТАНЦИЯ (Цифры FreeSansBold12pt7b)
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(44, 58);
    u8g2_for_adafruit_gfx.print("МЕТЕОСТАНЦИЯ");

    display.fillRoundRect(10, 68, 220, 40, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(18, 95);
    u8g2_for_adafruit_gfx.print("Давл.:");

    display.setFont(&FreeSansBold12pt7b);
    display.setTextColor(C_WHITE);
    String pStr = String(pressureMmHg);
    display.getTextBounds(pStr.c_str(), 0, 0, &x1, &y1, &w, &h);
    display.setCursor(192 - (int)w, 96);
    display.print(pStr);
    display.setFont(NULL);

    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(198, 95);
    u8g2_for_adafruit_gfx.print("мм");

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
    u8g2_for_adafruit_gfx.print("Ветер:");

    display.setFont(&FreeSansBold12pt7b);
    display.setTextColor(C_WHITE);
    String wStr = String(windSpeedMs, 1);
    display.getTextBounds(wStr.c_str(), 0, 0, &x1, &y1, &w, &h);
    display.setCursor(192 - (int)w, 188);
    display.print(wStr);
    display.setFont(NULL);

    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(198, 187);
    u8g2_for_adafruit_gfx.print(getWindDirText(windDirDeg));
  }
  else if (weatherSubPage == 2) {
    // 2: ПРОГНОЗ НА 3 ДНЯ (Температура FreeSansBold12pt7b)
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
      display.drawBitmap(92, y + 12, getMiniIcon(ic), 16, 16, mc);

      char rng[16];
      snprintf(rng, sizeof(rng), "%+d", fcast[i].temp);
      display.setFont(&FreeSansBold12pt7b);
      display.setTextColor(C_WHITE);
      display.getTextBounds(rng, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(194 - (int)w, y + 28);
      display.print(rng);
      display.setFont(NULL);

      u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
      u8g2_for_adafruit_gfx.setCursor(198, y + 27);
      u8g2_for_adafruit_gfx.print("°C");
    }
  }
  else if (weatherSubPage == 3) {
    // 3: ВОЗДУХ И УФ (Показатели FreeSansBold12pt7b)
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
    u8g2_for_adafruit_gfx.setCursor(18, 87);
    u8g2_for_adafruit_gfx.print("PM2.5: " + String(airPm25, 1) + " мкг/м3");

    display.setFont(&FreeSansBold12pt7b);
    display.setTextColor(airAqi <= 40 ? C_GREEN : C_ORANGE);
    display.setCursor(18, 120);
    display.print("AQI " + String(airAqi));
    display.setFont(NULL);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(132, 119);
    u8g2_for_adafruit_gfx.print(aqiTxt);

    const char* uvAdv = (uvIndexMax >= 6.0f) ? "Очки!" : ((uvIndexMax >= 3.0f) ? "Средн." : "Норма");
    display.fillRoundRect(10, 138, 220, 62, 10, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(18, 157);
    u8g2_for_adafruit_gfx.print("УФ-индекс (сейчас)");

    display.setFont(&FreeSansBold12pt7b);
    display.setTextColor(uvIndexMax < 3.0f ? C_GREEN : C_YELLOW);
    display.setCursor(18, 190);
    display.print("UV " + String(uvIndexMax, 1));
    display.setFont(NULL);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(132, 189);
    u8g2_for_adafruit_gfx.print(uvAdv);
  }
  else {
    // 4: МАГНИТНЫЕ БУРИ (Kp FreeSansBold12pt7b)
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

    display.setFont(&FreeSansBold12pt7b);
    display.setTextColor(C_CYAN);
    display.setCursor(18, 102);
    display.print("Kp " + String(geomagKp, 1));
    display.setFont(NULL);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(124, 100);
    u8g2_for_adafruit_gfx.print(kpStatus);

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

  int16_t x1, y1;
  uint16_t w, h;

  for (int i = 0; i < 3; i++) {
    int y = 46 + i * 54;
    display.fillRoundRect(10, y, 220, 46, 10, C_DARK_CARD);
    display.drawRoundRect(10, y, 220, 46, 10, items[i].col);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(items[i].col);
    u8g2_for_adafruit_gfx.setCursor(16, y + 30);
    u8g2_for_adafruit_gfx.print(items[i].code);

    if (items[i].val > 0.0f) {
      char valBuf[16];
      snprintf(valBuf, sizeof(valBuf), "%.2f", items[i].val);
      display.setFont(&FreeSansBold18pt7b);
      display.setTextSize(1);
      display.setTextColor(C_WHITE);
      display.getTextBounds(valBuf, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(206 - (int)w, y + 35);
      display.print(valBuf);
      display.setFont(NULL);

      u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
      u8g2_for_adafruit_gfx.setCursor(210, y + 30);
      u8g2_for_adafruit_gfx.print("₽");
    } else {
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(116, y + 30);
      u8g2_for_adafruit_gfx.print("Нет данных");
    }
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

  int cx = 120, cy = 98, r = 40;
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
  u8g2_for_adafruit_gfx.setCursor((240 - pw) / 2, 168);
  u8g2_for_adafruit_gfx.print(phaseName);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  char infoBuf[32];
  snprintf(infoBuf, sizeof(infoBuf), "Свет: %d%% • День %d", illumPct, lunarDay);
  int iw = u8g2_for_adafruit_gfx.getUTF8Width(infoBuf);
  u8g2_for_adafruit_gfx.setCursor((240 - iw) / 2, 204);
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

  int16_t x1, y1;
  uint16_t w, h;

  if (sunSubPage == 0) {
    char bSr[8], bSn[8], bSs[8];
    sprintf(bSr, "%02d:%02d", sr / 60, sr % 60);
    sprintf(bSn, "%02d:%02d", sn / 60, sn % 60);
    sprintf(bSs, "%02d:%02d", ss / 60, ss % 60);

    display.fillRoundRect(10, 46, 220, 44, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(16, 75); u8g2_for_adafruit_gfx.print("Восход:");
    display.setFont(&FreeSansBold18pt7b); display.setTextColor(C_WHITE);
    display.getTextBounds(bSr, 0, 0, &x1, &y1, &w, &h);
    display.setCursor(222 - (int)w, 80); display.print(bSr);
    display.setFont(NULL);

    display.fillRoundRect(10, 96, 220, 44, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(16, 125); u8g2_for_adafruit_gfx.print("Зенит:");
    display.setFont(&FreeSansBold18pt7b); display.setTextColor(C_WHITE);
    display.getTextBounds(bSn, 0, 0, &x1, &y1, &w, &h);
    display.setCursor(222 - (int)w, 130); display.print(bSn);
    display.setFont(NULL);

    display.fillRoundRect(10, 146, 220, 44, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
    u8g2_for_adafruit_gfx.setCursor(16, 175); u8g2_for_adafruit_gfx.print("Закат:");
    display.setFont(&FreeSansBold18pt7b); display.setTextColor(C_WHITE);
    display.getTextBounds(bSs, 0, 0, &x1, &y1, &w, &h);
    display.setCursor(222 - (int)w, 180); display.print(bSs);
    display.setFont(NULL);

    char lenStr[28];
    snprintf(lenStr, sizeof(lenStr), "День: %d ч %02d м", lenToday / 60, lenToday % 60);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    int lw = u8g2_for_adafruit_gfx.getUTF8Width(lenStr);
    u8g2_for_adafruit_gfx.setCursor((240 - lw) / 2, 212);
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
    u8g2_for_adafruit_gfx.setCursor(18, 63); u8g2_for_adafruit_gfx.print("Утр. золотой час");
    display.setFont(&FreeSansBold12pt7b); display.setTextColor(C_WHITE);
    sprintf(buf, "%02d:%02d - %02d:%02d", sr / 60, sr % 60, ghAm / 60, ghAm % 60);
    display.setCursor(18, 86); display.print(buf);
    display.setFont(NULL);

    display.fillRoundRect(10, 98, 220, 46, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(18, 115); u8g2_for_adafruit_gfx.print("Веч. золотой час");
    display.setFont(&FreeSansBold12pt7b); display.setTextColor(C_WHITE);
    sprintf(buf, "%02d:%02d - %02d:%02d", ghPm / 60, ghPm % 60, ss / 60, ss % 60);
    display.setCursor(18, 138); display.print(buf);
    display.setFont(NULL);

    display.fillRoundRect(10, 150, 220, 46, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(18, 167); u8g2_for_adafruit_gfx.print("Сумерки (гражд.)");
    display.setFont(&FreeSansBold12pt7b); display.setTextColor(C_WHITE);
    sprintf(buf, "%02d:%02d - %02d:%02d", dawn / 60, dawn % 60, dusk / 60, dusk % 60);
    display.setCursor(18, 190); display.print(buf);
    display.setFont(NULL);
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
  u8g2_for_adafruit_gfx.setCursor(18, 62);
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED) {
    String ssid = WiFi.SSID();
    if (ssid.length() > 14) ssid = ssid.substring(0, 14);
    u8g2_for_adafruit_gfx.print("Wi-Fi: " + ssid);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(18, 84);
    u8g2_for_adafruit_gfx.print(WiFi.localIP().toString());
  } else {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(18, 62);
    u8g2_for_adafruit_gfx.print("Режим: Офлайн");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(18, 84);
    u8g2_for_adafruit_gfx.print("192.168.4.1");
  }

  float cpuTemp = temperatureRead();
  uint32_t freeKb = ESP.getFreeHeap() / 1024;
  display.fillRoundRect(10, 96, 220, 44, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(16, 125);
  char hwBuf[32];
  snprintf(hwBuf, sizeof(hwBuf), "CPU:%.0f°C  RAM:%luK", cpuTemp, (unsigned long)freeKb);
  u8g2_for_adafruit_gfx.print(hwBuf);

  unsigned long upSec = millis() / 1000UL;
  display.fillRoundRect(10, 146, 220, 44, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(16, 175);
  char upBuf[32];
  snprintf(upBuf, sizeof(upBuf), "Аптайм: %luч %02luм", upSec / 3600UL, (upSec % 3600UL) / 60UL);
  u8g2_for_adafruit_gfx.print(upBuf);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(24, 214);
  u8g2_for_adafruit_gfx.print("http://kotbaton.local");
}

// =========================================================================
// РАЗДЕЛ 16: ЖИВЫЕ ОТКРЫТКИ 16-BIT (11 БИОМОВ + 6 ПРАЗДНИКОВ, БЕЗ ПРИМИТИВОВ)
// =========================================================================
#define spr display

int biomeIndex = 0;
int lastBiomeShown = -1;
int biomeBag[12], biomeBagPos = 99, biomeBagSize = 0;
uint8_t forcedHolidayCode = 0;
int8_t  forcedDayPhase = -1;
int8_t  forcedSeason   = -1;
int8_t  forcedWeather  = -1;
unsigned long lastPostcardAutoSwitch = 0;
const unsigned long POSTCARD_AUTO_INTERVAL_MS = 90000UL; // Автосмена открыток каждые 90 сек

uint8_t getTodayPostcardHoliday() {
  if (forcedHolidayCode > 0) return forcedHolidayCode;
  time_t now = time(nullptr);
  if (now < 1600000000) return 0;
  struct tm t;
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  localtime_r(&now, &t);
  uint8_t day = t.tm_mday;
  uint8_t month = t.tm_mon + 1;

  if (month == 12 || (month == 1 && day <= 8 && day != 7)) return 1; // Новый год
  if (month == 1 && day == 7)  return 2; // Рождество
  if (month == 2 && day == 23) return 3; // 23 Февраля
  if (month == 3 && day == 8)  return 4; // 8 Марта
  if (month == 5 && day == 1)  return 5; // 1 Мая
  if (month == 5 && day == 9)  return 6; // 9 Мая
  return 0;
}

int getNextUniqueBiome() {
  uint8_t activeHol = getTodayPostcardHoliday();
  int targetSize = (activeHol > 0) ? 12 : 11;

  if (biomeBagPos >= biomeBagSize || biomeBagSize != targetSize) {
    biomeBagSize = targetSize;
    for (int i = 0; i < biomeBagSize; i++) biomeBag[i] = i;
    for (int i = biomeBagSize - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = biomeBag[i]; biomeBag[i] = biomeBag[j]; biomeBag[j] = tmp;
    }
    if (biomeBag[0] == lastBiomeShown && biomeBagSize > 1) {
      int tmp = biomeBag[0]; biomeBag[0] = biomeBag[biomeBagSize - 1]; biomeBag[biomeBagSize - 1] = tmp;
    }
    biomeBagPos = 0;
  }
  lastBiomeShown = biomeBag[biomeBagPos++];
  return lastBiomeShown;
}

uint16_t blend565(uint8_t k, uint16_t c1, uint16_t c2) {
  uint8_t r1 = (c1 >> 11) & 0x1F, g1 = (c1 >> 5) & 0x3F, b1 = c1 & 0x1F;
  uint8_t r2 = (c2 >> 11) & 0x1F, g2 = (c2 >> 5) & 0x3F, b2 = c2 & 0x1F;
  uint8_t r = r1 + (((int)r2 - r1) * k) / 255;
  uint8_t g = g1 + (((int)g2 - g1) * k) / 255;
  uint8_t b = b1 + (((int)b2 - b1) * k) / 255;
  return (r << 11) | (g << 5) | b;
}

uint8_t getPostcardSeason(uint8_t month) {
  if (forcedSeason >= 0) return (uint8_t)forcedSeason;
  if (month == 12 || month <= 2) return 0;
  if (month >= 3 && month <= 5)  return 1;
  if (month >= 6 && month <= 8)  return 2;
  return 3;
}

uint8_t getPostcardDayPhase(uint8_t hour) {
  if (forcedDayPhase >= 0) return (uint8_t)forcedDayPhase;
  if (hour >= 6 && hour <= 10)  return 1;
  if (hour >= 11 && hour <= 16) return 2;
  if (hour >= 17 && hour <= 21) return 3;
  return 0;
}

uint16_t getSpritePalColor(uint8_t idx) {
  static const uint16_t pal[16] = {
    0x0000, 0x0841, 0xFFFF, 0xAD55, 0x39E7, 0xE041, 0xFD20, 0xFFE0,
    0x7A21, 0xC444, 0x5E7F, 0x1B5B, 0x2EE6, 0x1544, 0xFB38, 0x7A5D
  };
  return pal[idx & 0x0F];
}

void drawSprite16(const uint8_t* data, int w, int h, int cx, int cy, int scale, bool flipX, uint8_t swapFrom = 0, uint16_t swapTo = 0) {
  int x0 = cx - (w * scale) / 2;
  int y0 = cy - (h * scale) / 2;
  for (int y = 0; y < h; y++) {
    if (y0 + y * scale >= 240 || y0 + (y + 1) * scale <= 0) continue;
    for (int x = 0; x < w; x++) {
      int sx = flipX ? (w - 1 - x) : x;
      uint8_t idx = pgm_read_byte(data + y * w + sx);
      if (idx == 0) continue;
      uint16_t col = (swapFrom > 0 && idx == swapFrom) ? swapTo : getSpritePalColor(idx);
      spr.fillRect(x0 + x * scale, y0 + y * scale, scale, scale, col);
    }
  }
}



// Настоящий 16-bit спрайт пушистого облака 16x7 (без прямоугольников!)
void drawPixelCloud(int cx, int cy, uint16_t cMain, uint16_t cShad) {
  static const uint8_t clMap[7][16] PROGMEM = {
    {0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0},{0,0,1,1,1,2,2,2,2,2,1,1,0,0,0,0},
    {0,1,2,2,2,2,2,2,2,2,2,2,1,1,0,0},{1,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0},
    {1,3,3,2,2,2,2,2,2,2,2,2,3,3,2,1},{0,1,1,3,3,3,3,3,3,3,3,3,3,1,1,0},
    {0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0}
  };
  int x0 = cx - 16, y0 = cy - 7;
  for (int y = 0; y < 7; y++) {
    for (int x = 0; x < 16; x++) {
      uint8_t v = pgm_read_byte(&clMap[y][x]);
      if (!v) continue;
      spr.fillRect(x0 + x * 2, y0 + y * 2, 2, 2, (v == 1) ? 0x0841 : (v == 2) ? cMain : cShad);
    }
  }
}

void drawPostcardSky(uint8_t dayPhase, bool isRain, uint8_t season) {
  uint16_t topCol, botCol;
  if (isRain) {
    if (dayPhase == 0) { topCol = 0x0822; botCol = 0x18A4; }
    else               { topCol = 0x4A69; botCol = 0x7BCF; }
  } else if (dayPhase == 1) {
    topCol = (season == 0) ? 0x5D5B : 0x4DFD;
    botCol = (season == 0) ? 0xCEBF : 0xFDE8;
  } else if (dayPhase == 2) {
    topCol = (season == 0) ? 0x4C59 : 0x2D9F;
    botCol = (season == 0) ? 0xBDFD : 0x9F3F;
  } else if (dayPhase == 3) {
    topCol = 0x3109; botCol = 0xFCA6;
  } else {
    topCol = 0x0821; botCol = 0x1084;
  }
  for (int y = 0; y < 142; y++) {
    spr.drawFastHLine(0, y, 240, blend565((y * 255) / 142, botCol, topCol));
  }
  if (!isRain && dayPhase != 0) {
    uint16_t cMain = (dayPhase == 3) ? 0xFDB2 : 0xFFFF;
    uint16_t cShad = (dayPhase == 3) ? 0xE488 : 0xDEFB;
    drawPixelCloud(38, 26, cMain, cShad);
    drawPixelCloud(128, 20, cMain, cShad);
    drawPixelCloud(206, 32, cMain, cShad);
  }
  if (!isRain && (dayPhase == 0 || dayPhase == 3)) {
    int count = (dayPhase == 0) ? 32 : 10;
    for (int i = 0; i < count; i++) {
      int sx = (i * 53 + 17) % 234 + 3;
      int sy = (i * 29 + 11) % 88 + 4;
      spr.drawPixel(sx, sy, ((millis() / 350 + i) % 3 == 0) ? 0xFFE0 : 0xFFFF);
    }
  }
}

void drawPixelMountain(int peakX, int peakY, int baseW, int baseY, uint16_t rockLight, uint16_t rockDark, uint16_t snowCol) {
  int h = baseY - peakY;
  if (h <= 0) return;
  for (int dy = 0; dy <= h; dy++) {
    int y = peakY + dy;
    int jagL = ((dy * 7) % 5) - 2;
    int jagR = ((dy * 11) % 5) - 2;
    int halfW = (dy * (baseW / 2)) / h;
    int xL = peakX - halfW + jagL;
    int xR = peakX + halfW + jagR;
    int ridgeX = peakX + ((dy * 5) % 7) - 3;
    if (xL < ridgeX) spr.drawFastHLine(xL, y, ridgeX - xL, rockLight);
    if (xR > ridgeX) spr.drawFastHLine(ridgeX, y, xR - ridgeX, rockDark);
    int snowLimit = (h * 42) / 100 + ((dy * 3) % 4);
    if (dy < snowLimit && xR > xL) spr.drawFastHLine(xL + 1, y, xR - xL - 1, snowCol);
    spr.drawPixel(xL, y, 0x0841);
    spr.drawPixel(xR, y, 0x0841);
  }
}

void drawPixelTree(int cx, int bottomY, uint16_t c1, uint16_t c2) {
  static const uint8_t treeMap[22][16] PROGMEM = {
    {0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0},{0,0,0,1,1,3,3,3,3,2,2,1,1,0,0,0},
    {0,0,1,3,3,3,3,3,2,2,2,2,2,1,0,0},{0,1,3,3,3,3,3,3,3,2,2,2,2,2,1,0},
    {0,1,3,3,3,3,3,3,3,3,2,2,2,2,1,0},{1,3,3,3,3,3,3,3,3,3,3,2,2,2,2,1},
    {1,3,3,3,3,3,3,3,3,3,3,3,2,2,2,1},{1,3,3,3,3,3,3,3,3,3,3,3,3,2,2,1},
    {0,1,3,3,3,3,3,3,3,3,3,3,3,2,1,0},{0,1,1,3,3,3,3,3,3,3,3,3,3,1,1,0},
    {0,0,1,3,3,3,3,3,3,3,3,3,3,1,0,0},{0,0,0,1,1,1,3,3,3,3,1,1,1,0,0,0},
    {0,0,0,0,0,1,1,4,4,1,1,0,0,0,0,0},{0,0,0,0,0,0,1,4,4,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,4,4,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,4,4,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,4,4,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,4,4,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,4,4,1,0,0,0,0,0,0},{0,0,0,0,0,1,4,4,4,4,1,0,0,0,0,0},
    {0,0,0,0,1,1,1,1,1,1,1,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  };
  int x0 = cx - 16, y0 = bottomY - 44;
  for (int y = 0; y < 22; y++) {
    for (int x = 0; x < 16; x++) {
      uint8_t v = pgm_read_byte(&treeMap[y][x]);
      if (!v) continue;
      spr.fillRect(x0 + x * 2, y0 + y * 2, 2, 2, (v == 1) ? 0x0841 : (v == 2) ? c2 : (v == 3) ? c1 : 0x5A23);
    }
  }
}

void drawPixelBush(int cx, int bottomY, uint16_t col, bool snow, uint16_t flowerCol = 0) {
  static const uint8_t bushMap[7][12] PROGMEM = {
    {0,0,0,1,1,0,0,1,1,0,0,0},{0,0,1,2,2,1,1,2,2,1,0,0},
    {0,1,2,2,2,2,2,2,2,2,1,0},{1,2,2,3,2,2,2,2,3,2,2,1},
    {1,2,2,2,2,3,2,2,2,2,2,1},{0,1,1,1,1,1,1,1,1,1,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0}
  };
  int x0 = cx - 12, y0 = bottomY - 12;
  for (int y = 0; y < 7; y++) {
    for (int x = 0; x < 12; x++) {
      uint8_t v = pgm_read_byte(&bushMap[y][x]);
      if (!v) continue;
      uint16_t c = (v == 1) ? 0x0841 : (snow && y <= 2) ? 0xFFFF : (v == 3 && flowerCol > 0) ? flowerCol : col;
      spr.fillRect(x0 + x * 2, y0 + y * 2, 2, 2, c);
    }
  }
}

void drawPixelRock(int x, int y, int w, int h, bool snow) {
  int hw = max(4, w / 2);
  for (int dy = 0; dy < h; dy++) {
    int inset = (dy == h - 1) ? 3 : (dy == h - 2) ? 1 : ((dy == 0) ? 1 : 0);
    int rowY = y - dy, xL = x - hw + inset, xR = x + hw - inset;
    if (xR > xL) {
      uint16_t c = (dy > h / 2) ? 0x9CF3 : 0x6B4D;
      if (snow && dy >= h - 2) c = 0xFFFF;
      spr.drawFastHLine(xL, rowY, xR - xL, c);
      spr.drawPixel(xL, rowY, 0x0841);
      spr.drawPixel(xR, rowY, 0x0841);
    }
  }
  spr.drawFastHLine(x - hw + 1, y, hw * 2 - 2, 0x0841);
  spr.drawFastHLine(x - hw + 3, y - h, hw * 2 - 6, 0x0841);
  if (h >= 6) spr.drawLine(x - 1, y - h + 2, x + 2, y - 2, 0x0841);
}

void drawPixelStump(int cx, int bottomY, bool snow) {
  static const uint8_t stumpMap[7][10] PROGMEM = {
    {0,0,1,1,1,1,1,1,0,0},{0,1,9,7,9,7,9,9,1,0},{0,0,1,1,1,1,1,1,0,0},
    {0,0,1,8,4,8,8,1,0,0},{0,0,1,8,8,4,8,1,0,0},{0,1,8,8,8,8,8,8,1,0},{1,1,1,1,1,1,1,1,1,1}
  };
  int x0 = cx - 10, y0 = bottomY - 12;
  for (int y = 0; y < 7; y++) {
    for (int x = 0; x < 10; x++) {
      uint8_t v = pgm_read_byte(&stumpMap[y][x]);
      if (!v) continue;
      spr.fillRect(x0 + x * 2, y0 + y * 2, 2, 2, (snow && y <= 1 && v != 1) ? 0xFFFF : getSpritePalColor(v));
    }
  }
}

void drawPixelHaystack(int cx, int bottomY, bool snow) {
  static const uint8_t hayMap[8][12] PROGMEM = {
    {0,0,0,0,1,1,1,1,0,0,0,0},{0,0,1,1,7,7,7,7,1,1,0,0},{0,1,7,7,6,7,7,6,7,7,1,0},
    {1,7,6,7,7,7,6,7,7,6,7,1},{1,7,7,7,6,7,7,7,6,7,7,1},{1,6,7,6,7,7,6,7,7,6,6,1},
    {0,1,1,1,1,1,1,1,1,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,0}
  };
  int x0 = cx - 12, y0 = bottomY - 13;
  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 12; x++) {
      uint8_t v = pgm_read_byte(&hayMap[y][x]);
      if (!v) continue;
      spr.fillRect(x0 + x * 2, y0 + y * 2, 2, 2, (snow && y <= 2 && v != 1) ? 0xFFFF : getSpritePalColor(v));
    }
  }
}

void drawPixelGrassTuft(int x, int y, uint8_t season) {
  uint16_t gCol = (season == 0) ? 0xBDFD : (season == 3) ? 0xC3A2 : 0x1544;
  spr.drawFastVLine(x, y - 5, 5, gCol);
  spr.drawLine(x - 2, y - 4, x - 1, y, gCol);
  spr.drawLine(x + 2, y - 4, x + 1, y, gCol);
  if (season == 1 || season == 2) spr.drawPixel(x, y - 6, (x % 2 == 0) ? 0xFFE0 : 0xFB38);
}

void drawPixelMushroom(int x, int y, bool redCap) {
  spr.fillRect(x - 1, y - 3, 2, 3, 0xFFFF);
  spr.fillRect(x - 3, y - 6, 6, 3, redCap ? 0xE041 : 0xC444);
  spr.drawRect(x - 3, y - 6, 6, 3, 0x0841);
  if (redCap) spr.drawPixel(x - 1, y - 5, 0xFFFF);
}

void drawPixelRoof(int x0, int yBot, int w, int h, uint16_t col, bool snow) {
  for (int dy = 0; dy < h; dy++) {
    int inset = (dy * (w / 3)) / h;
    spr.drawFastHLine(x0 + inset, yBot - dy, w - inset * 2, col);
    spr.drawPixel(x0 + inset, yBot - dy, 0x0841);
    spr.drawPixel(x0 + w - inset - 1, yBot - dy, 0x0841);
  }
  spr.drawFastHLine(x0, yBot, w, 0x0841);
  if (snow) spr.drawFastHLine(x0 + 2, yBot - 1, w - 4, 0xFFFF);
}

// =========================================================================
// БИОМ 0: ВОКЗАЛ — УКРУПНЁННЫЕ СПРАЙТЫ ПАРОВОЗА И ПАССАЖИРОВ
// =========================================================================
const uint8_t spr_locomotive[18][32] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,2,2,3,1,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},
  {0,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1,4,4,1,0,0,0,0,0,0},
  {0,1,5,5,5,5,5,5,5,1,0,0,0,0,0,0,0,0,0,0,0,0,1,4,4,1,0,0,0,0,0,0},
  {0,1,10,10,10,1,10,10,10,1,0,1,1,1,1,1,1,1,1,1,1,1,4,4,1,1,1,0,0,0,0,0},
  {0,1,10,10,10,1,10,10,10,1,1,4,4,4,4,7,4,4,4,4,7,4,4,4,4,4,7,1,0,0,0,0},
  {0,1,4,4,4,4,4,4,4,4,4,4,4,4,4,7,4,4,4,4,7,4,4,4,4,4,7,1,0,0,0,0},
  {0,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,1,0,0,0},
  {1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,7,1,0,0},
  {1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,0,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0},
  {0,0,1,2,2,1,0,0,1,2,2,2,1,0,0,1,2,2,2,1,0,0,1,2,2,1,0,0,1,1,0,0},
  {0,1,2,5,5,2,1,1,2,5,5,5,2,1,1,2,5,5,5,2,1,1,2,5,5,2,1,0,0,0,0,0},
  {0,1,2,5,5,2,1,1,2,5,5,5,2,1,1,2,5,5,5,2,1,1,2,5,5,2,1,0,0,0,0,0},
  {0,0,1,2,2,1,0,0,1,2,2,2,1,0,0,1,2,2,2,1,0,0,1,2,2,1,0,0,0,0,0,0},
  {0,0,0,1,1,0,0,0,0,1,1,1,0,0,0,0,1,1,1,0,0,0,0,1,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_person[2][18][12] PROGMEM = {
  {
    {0,0,0,1,1,1,1,0,0,0,0,0},{0,0,1,8,8,8,8,1,0,0,0,0},{0,1,1,1,1,1,1,1,1,0,0,0},
    {0,0,1,9,9,9,9,1,0,0,0,0},{0,0,1,9,9,1,9,1,0,0,0,0},{0,0,0,1,1,1,1,0,0,0,0,0},
    {0,0,1,11,11,2,11,1,0,0,0,0},{0,1,11,11,11,2,11,11,1,0,0,0},{0,1,11,11,11,11,11,11,1,0,0,0},
    {0,1,9,1,11,11,1,9,1,1,1,0},{0,0,1,1,11,11,1,8,8,8,8,1},{0,0,0,1,4,4,1,8,7,7,8,1},
    {0,0,0,1,4,4,1,8,8,8,8,1},{0,0,0,1,4,4,1,1,1,1,1,0},{0,0,0,1,4,4,1,0,0,0,0,0},
    {0,0,0,1,8,8,1,0,0,0,0,0},{0,0,0,1,1,1,1,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,1,1,1,1,0,0,0,0,0},{0,0,1,8,8,8,8,1,0,0,0,0},{0,1,1,1,1,1,1,1,1,0,0,0},
    {0,0,1,9,9,9,9,1,0,0,0,0},{0,0,1,9,9,1,9,1,0,0,0,0},{0,0,0,1,1,1,1,0,0,0,0,0},
    {0,0,1,11,11,2,11,1,0,0,0,0},{0,1,11,11,11,2,11,11,1,0,0,0},{0,1,11,11,11,11,11,11,1,0,0,0},
    {0,1,9,1,11,11,1,9,1,1,1,0},{0,0,1,1,11,11,1,8,8,8,8,1},{0,0,0,1,4,4,1,8,7,7,8,1},
    {0,0,1,4,1,1,4,8,8,8,8,1},{0,1,4,1,0,0,1,4,1,1,1,0},{1,8,1,0,0,0,0,1,8,1,0,0},
    {1,1,1,0,0,0,0,1,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0}
  }
};


void drawStationWagon(int cx, int cy, bool lightsOn, int doorOpenPx) {
  int w = 72, h = 30;
  int x0 = cx - w / 2, y0 = cy - h / 2;
  spr.fillRect(x0 + w, y0 + 20, 6, 3, 0x0841);
  spr.fillRect(x0 + 10, y0 + h - 2, 8, 5, 0x0841); spr.fillRect(x0 + 12, y0 + h - 1, 4, 3, 0xAD55);
  spr.fillRect(x0 + w - 18, y0 + h - 2, 8, 5, 0x0841); spr.fillRect(x0 + w - 16, y0 + h - 1, 4, 3, 0xAD55);
  spr.fillRect(x0, y0, w, h, 0x1544); spr.drawRect(x0, y0, w, h, 0x0841);
  spr.fillRect(x0 + 2, y0 + 18, w - 4, 3, 0xFFE0);
  uint16_t winCol = lightsOn ? 0xFFE0 : 0x2965;
  int wx[4] = {x0 + 6, x0 + 19, x0 + 46, x0 + 58};
  for (int i = 0; i < 4; i++) {
    spr.fillRect(wx[i], y0 + 5, 8, 10, 0x0841);
    spr.fillRect(wx[i] + 1, y0 + 6, 6, 8, winCol);
  }
  int dx = x0 + 31, dw = 10;
  spr.fillRect(dx, y0 + 5, dw, 23, 0x0841);
  if (doorOpenPx > 0) spr.fillRect(dx + 1, y0 + 6, dw - 2, 21, 0xFFE0);
  int leafW = max(1, (dw / 2) - doorOpenPx);
  spr.fillRect(dx + 1, y0 + 6, leafW, 21, 0x2EE6);
  spr.fillRect(dx + dw - 1 - leafW, y0 + 6, leafW, 21, 0x2EE6);
}

void drawBiome0_Station(uint8_t hour, uint8_t minute, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool lampsOn = (isNight || dayPhase == 3 || isRain);
  drawPostcardSky(dayPhase, isRain, season);

  uint16_t t1 = (season == 0) ? 0xEFDF : (season == 1) ? 0x6F2A : (season == 2) ? 0x2545 : 0xD443;
  uint16_t t2 = (season == 0) ? 0xCE7F : (season == 1) ? 0x4EC7 : (season == 2) ? 0x1C84 : 0xB382;
  drawPixelTree(18, 150, t1, t2);
  drawPixelTree(222, 150, t1, t2);

  spr.fillRect(34, 76, 172, 74, 0xB307); spr.drawRect(34, 76, 172, 74, 0x0841);
  uint16_t roofCol = (season == 0) ? 0xFFFF : 0x5183;
  drawPixelRoof(28, 76, 184, 24, roofCol, season == 0);
  spr.fillRect(102, 34, 36, 20, 0x7244); spr.drawRect(102, 34, 36, 20, 0x0841);
  drawPixelRoof(98, 34, 44, 14, roofCol, season == 0);

  spr.fillRect(108, 52, 24, 22, 0x0841); spr.fillRect(110, 54, 20, 18, 0xFFFF);
  float angM = (minute / 60.0f) * 6.28318f - 1.5708f;
  float angH = (((hour % 12) + minute / 60.0f) / 12.0f) * 6.28318f - 1.5708f;
  spr.drawLine(120, 63, 120 + cosf(angH) * 6, 63 + sinf(angH) * 6, 0x0841);
  spr.drawLine(120, 63, 120 + cosf(angM) * 8, 63 + sinf(angM) * 8, 0x0841);

  uint16_t winCol = lampsOn ? 0xFFE0 : 0x3A6E;
  for (int i = 0; i < 6; i++) {
    if (i == 2 || i == 3) continue;
    int wx = 46 + i * 25;
    spr.fillRect(wx, 90, 14, 20, 0x0841);
    spr.fillRect(wx + 2, 92, 10, 16, (isNight && i != 1) ? 0x2104 : winCol);
  }
  spr.fillRect(106, 98, 28, 52, 0x18E3); spr.drawRect(106, 98, 28, 52, 0x0841);
  spr.fillRect(24, 121, 192, 6, 0x6283); spr.drawRect(24, 121, 192, 6, 0x0841);
  if (season == 0) spr.fillRect(24, 119, 192, 2, 0xFFFF);

  spr.fillRect(0, 150, 240, 32, 0xAD55);
  spr.drawFastHLine(0, 180, 240, 0xFFE0);
  spr.fillRect(42, 145, 22, 4, 0x7A21); spr.drawRect(42, 145, 22, 4, 0x0841);
  spr.drawFastVLine(45, 149, 5, 0x0841); spr.drawFastVLine(61, 149, 5, 0x0841);
  spr.fillRect(68, 145, 5, 8, 0x1544); spr.drawRect(68, 145, 5, 8, 0x0841);

  spr.fillRect(0, 182, 240, 58, (season == 0) ? 0xDEFB : 0x5A89);
  for (int x = 4; x < 240; x += 14) spr.fillRect(x, 194, 8, 16, 0x41A1);
  spr.fillRect(0, 196, 240, 3, 0xDEFB);
  spr.fillRect(0, 207, 240, 3, 0xDEFB);
  drawPixelBush(28, 226, t1, season == 0, 0xFFE0);
  drawPixelBush(208, 228, t1, season == 0, 0xFB38);
  drawPixelGrassTuft(64, 228, season);
  drawPixelGrassTuft(124, 230, season);
  drawPixelGrassTuft(172, 226, season);

  int lampX[3] = {24, 156, 216};
  for (int i = 0; i < 3; i++) {
    int lx = lampX[i];
    spr.fillRect(lx - 1, 114, 3, 44, 0x0841);
    if (lampsOn) spr.fillRect(lx - 7, 102, 14, 14, 0x6300);
    spr.fillRect(lx - 4, 105, 8, 9, lampsOn ? 0xFFE0 : 0x8410); spr.drawRect(lx - 4, 105, 8, 9, 0x0841);
  }
  spr.fillRect(80, 126, 3, 32, 0x0841);
  spr.fillRect(74, 117, 14, 14, 0x0841); spr.fillRect(76, 119, 10, 10, 0xFFFF);
  spr.drawLine(81, 124, 81 + cosf(angH) * 4, 124 + sinf(angH) * 4, 0x0841);
  spr.drawLine(81, 124, 81 + cosf(angM) * 5, 124 + sinf(angM) * 5, 0x0841);

  uint32_t t = ms % 16500;
  int frameWalk = (ms / 220) % 2;
  int locoX = -110;
  bool wagonLights = false;
  int doorOpen = 0;

  if (isNight) {
    // Ночной дежурный с фонариком прогуливается по перрону (нет пустых пауз)
    int guardX = 120 + (int)(sinf(ms / 2200.0f) * 65.0f);
    bool guardLeft = cosf(ms / 2200.0f) < 0;
    drawSprite16(&spr_person[frameWalk][0][0], 12, 18, guardX, 156, 2, guardLeft, 11, 0xFD20);
    int lx = guardLeft ? (guardX - 13) : (guardX + 13);
    spr.fillRect(lx - 2, 160, 5, 5, 0xFFE0);

    // Ночной скорый поезд без пауз на перроне
    uint32_t tn = ms % 9200;
    if (tn < 8200) locoX = -50 + (int)((tn * 380) / 8200);
    wagonLights = false;
  } else {
    if (t >= 3000 && t < 6000) {
      float k = (t - 3000) / 3000.0f;
      k = 1.0f - (1.0f - k) * (1.0f - k);
      locoX = -50 + (int)(k * 204);
    } else if (t >= 6000 && t < 11000) {
      locoX = 154; wagonLights = true;
      if (t < 6600) doorOpen = ((t - 6000) * 4) / 600;
      else if (t > 10400) doorOpen = ((11000 - t) * 4) / 600;
      else doorOpen = 4;
    } else if (t >= 11000 && t < 14500) {
      float k = (t - 11000) / 3500.0f;
      locoX = 154 + (int)(k * k * 230); wagonLights = true;
    }

    int passCount = (dayPhase == 2) ? 4 : (dayPhase == 1) ? 2 : 1;
    uint16_t coats[4] = {0x1B5B, 0xE041, 0x2EE6, 0x7A5D};
    if (t < 9600) {
      for (int p = 0; p < passCount; p++) {
        int px = 114 + p * 8, py = 144, pf = 0;
        uint32_t enterT = 6800 + p * 650;
        if (t < 2800) {
          float k = t / 2800.0f;
          px = (114 + p * 8) - (int)(k * (28 - p * 4));
          py = 144 + (int)(k * 14);
          pf = (frameWalk + p) % 2;
        } else if (t < enterT) {
          px = 86 + p * 12; py = 158;
        } else if (t < enterT + 800) {
          px = 86; py = 158 + ((t - enterT) * 8) / 800;
          pf = frameWalk;
        } else {
          px = -50;
        }
        if (px > 0) drawSprite16(&spr_person[pf][0][0], 12, 18, px, py, 2, (p % 2 == 1), 11, coats[p]);
      }
    } else if (t >= 14500) {
      // В конце цикла из дверей вокзала заранее выходят новые пассажиры
      float k = (t - 14500) / 2000.0f;
      drawSprite16(&spr_person[frameWalk][0][0], 12, 18, 118 - (int)(k * 16), 144 + (int)(k * 8), 2, false, 11, coats[1]);
    }
  }

  if (locoX > -100 && locoX < 350) {
    drawStationWagon(locoX - 68, 188, wagonLights, doorOpen);
    drawSprite16(&spr_locomotive[0][0], 32, 18, locoX, 185, 2, false);
    if (lampsOn) {
      for (int dx = 0; dx < 28; dx++) spr.drawFastVLine(locoX + 30 + dx, 184 - dx / 4, 4 + dx / 2, 0x6300);
    }
  }
}

// =========================================================================
// БИОМ 1: МЕГАПОЛИС — 16-BIT СПРАЙТЫ ТРАНСПОРТА И ЛОДОЧЕК (СМОТРЯТ ВПРАВО)
// =========================================================================
const uint8_t spr_car[10][20] PROGMEM = {
  {0,0,0,0,0,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0},
  {0,0,0,0,1,5,5,5,5,5,5,5,5,5,1,0,0,0,0,0},
  {0,0,0,1,5,10,10,10,1,10,10,10,10,5,1,0,0,0,0,0},
  {0,1,1,1,5,10,10,10,1,10,10,10,10,5,1,1,1,1,0,0},
  {1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,0},
  {1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,7,1},
  {1,5,5,1,1,1,1,5,5,5,5,5,5,1,1,1,1,5,7,1},
  {0,1,1,1,4,2,4,1,1,1,1,1,1,1,4,2,4,1,1,0},
  {0,0,0,1,4,4,4,1,0,0,0,0,0,1,4,4,4,1,0,0},
  {0,0,0,0,1,1,1,0,0,0,0,0,0,0,1,1,1,0,0,0}
};

const uint8_t spr_bus[11][26] PROGMEM = {
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0},
  {1,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,1,0},
  {1,11,10,10,10,1,10,10,10,1,10,10,10,1,10,10,10,1,10,10,10,10,11,11,1,0},
  {1,11,10,10,10,1,10,10,10,1,10,10,10,1,10,10,10,1,10,10,10,10,11,11,1,0},
  {1,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,1,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0},
  {1,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,7,1,0},
  {1,11,11,1,1,1,1,11,11,11,11,11,11,11,11,11,11,11,1,1,1,1,11,7,1,0},
  {0,1,1,1,4,2,4,1,1,1,1,1,1,1,1,1,1,1,1,4,2,4,1,1,0,0},
  {0,0,0,1,4,4,4,1,0,0,0,0,0,0,0,0,0,0,1,4,4,4,1,0,0,0},
  {0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0}
};

// Городской грузовик-фургон 24x11 (смотрит вправо)
const uint8_t spr_truck[11][24] PROGMEM = {
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1,1,0,0,0,0},
  {1,2,12,12,12,12,12,12,12,12,12,12,12,2,1,6,6,6,6,6,1,0,0,0},
  {1,2,12,12,12,12,12,12,12,12,12,12,12,2,1,6,10,10,10,6,1,0,0,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,2,2,1,6,10,10,10,6,1,1,1,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,2,2,1,6,6,6,6,6,6,6,6,1},
  {1,4,4,4,4,4,4,4,4,4,4,4,4,4,1,6,6,6,6,6,6,6,7,1},
  {0,1,1,4,2,4,1,1,1,1,1,1,1,1,1,1,1,4,2,4,1,1,1,0},
  {0,0,1,4,4,4,1,0,0,0,0,0,0,0,0,0,1,4,4,4,1,0,0,0},
  {0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_boat[10][22] PROGMEM = {
  {0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,1,1,1,1,2,1,1,1,1,1,0,0,0,0,0,0,0},
  {0,0,0,0,1,2,2,2,2,2,2,2,2,2,2,1,0,0,0,0,0,0},
  {0,0,0,1,2,10,10,1,10,10,1,10,10,10,2,1,0,0,0,0,0,0},
  {0,1,1,1,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1,1,0},
  {1,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,1,0},
  {1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,0,0},
  {0,1,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,1,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// Прогулочная лодочка / катер 15x7 (смотрит вправо)
const uint8_t spr_small_boat[7][15] PROGMEM = {
  {0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},
  {0,0,0,0,1,10,10,10,10,1,0,0,0,0,0},
  {0,1,1,1,1,2,2,2,2,2,1,1,1,1,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,2,1,0},
  {0,1,5,5,5,5,5,5,5,5,5,5,1,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_plane[9][22] PROGMEM = {
  {0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,1,5,1,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0},
  {0,1,2,2,1,1,1,1,1,2,2,1,1,1,1,1,1,1,0,0,0,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,10,10,1,1,0,0},
  {1,2,10,1,10,1,10,1,10,1,10,1,10,1,10,2,2,2,2,2,1,0},
  {0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0},
  {0,0,1,1,1,1,1,1,1,2,2,1,1,1,1,1,1,1,1,1,0,0},
  {0,0,0,0,0,0,0,0,1,3,3,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_heli[11][22] PROGMEM = {
  {0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0},
  {0,1,1,0,0,0,0,0,0,1,1,1,1,1,1,1,0,0,0,0,0,0},
  {1,3,3,1,0,0,0,0,1,11,11,11,11,11,10,10,1,0,0,0,0,0},
  {1,3,3,1,1,1,1,1,11,11,11,11,10,10,10,10,10,1,0,0,0,0},
  {0,1,1,11,11,11,11,11,11,11,11,11,10,10,10,10,10,1,0,0,0,0},
  {0,0,0,1,1,11,11,11,11,11,11,11,11,11,11,11,1,0,0,0,0,0},
  {0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawBiome1_City(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool isEve   = (dayPhase == 3);
  bool isMorn  = (dayPhase == 1);
  bool headlightsOn = (isNight || isEve || isRain);
  drawPostcardSky(dayPhase, isRain, season);

  static const uint8_t bx[7] = {4, 38, 74, 108, 144, 178, 210};
  static const uint8_t bw[7] = {32, 34, 32, 34, 32, 30, 28};
  static const uint8_t bh[7] = {74, 96, 82, 108, 88, 76, 68};
  uint16_t bldCol = isNight ? 0x18E4 : isEve ? 0x31A7 : 0x4A8B;
  uint16_t winOff = isNight ? 0x1082 : 0x6D5B;

  for (int b = 0; b < 7; b++) {
    int yTop = 148 - bh[b];
    spr.fillRect(bx[b], yTop, bw[b], bh[b], bldCol);
    spr.drawRect(bx[b], yTop, bw[b], bh[b], 0x0841);
    if (season == 0) spr.fillRect(bx[b], yTop - 2, bw[b], 2, 0xFFFF);
    if (b == 1 || b == 3 || b == 4) {
      int sx = bx[b] + bw[b] / 2;
      spr.drawFastVLine(sx, yTop - 14, 14, 0x0841);
      if ((isNight || isEve) && ((ms / 400 + b) % 2 == 0)) spr.fillRect(sx - 1, yTop - 16, 3, 3, 0xF800);
    }
    for (int wy = yTop + 6; wy < 142; wy += 8) {
      for (int wx = bx[b] + 4; wx < bx[b] + bw[b] - 6; wx += 7) {
        uint8_t h = (uint8_t)((b * 31 + wy * 17 + wx * 13) & 0xFF);
        bool lit = false;
        if (dayPhase == 2) lit = false;
        else if (isMorn)   lit = (h < 36) && ((h % 8) > ((ms / 2500) % 8));
        else if (isEve)    lit = (h < 175) && ((h % 16) <= ((ms / 900) % 16));
        else               lit = (h < 22);
        spr.fillRect(wx, wy, 4, 5, lit ? 0xFFE0 : winOff);
      }
    }
  }
  if (isNight || isEve) {
    spr.fillRect(44, 128, 22, 6, 0x07FF);
    spr.fillRect(150, 122, 20, 6, 0xF81F);
  }

  // Набережная с попиксельными кустами, скамейками, урнами и фонарями вдоль дороги
  uint16_t bushCol = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2545 : 0xD443;
  spr.fillRect(0, 148, 240, 34, 0x4A49);
  for (int x = 6; x < 240; x += 22) spr.fillRect(x, 164, 12, 2, 0xDEFB);
  spr.fillRect(0, 182, 240, 8, (season == 0) ? 0xFFFF : 0x9CF3);
  for (int tx = 24; tx < 235; tx += 64) {
    drawPixelBush(tx, 148, bushCol, season == 0, 0xFB38);
    int lx = tx + 24;
    spr.drawFastVLine(lx, 130, 18, 0x0841);
    spr.fillRect(lx - 2, 128, 5, 3, headlightsOn ? 0xFFE0 : 0xAD55);
  }
  spr.fillRect(88, 179, 18, 3, 0x7A21); spr.drawRect(88, 179, 18, 3, 0x0841);
  spr.fillRect(172, 179, 18, 3, 0x7A21); spr.drawRect(172, 179, 18, 3, 0x0841);

  uint16_t riverCol = isNight ? 0x0969 : isEve ? 0x2352 : 0x1B94;
  spr.fillRect(0, 190, 240, 50, riverCol);
  for (int y = 198; y < 236; y += 10) spr.drawFastHLine(16 + (y % 24), y, 38, isNight ? 0x1A6E : 0x5E7F);

    // Нижняя полоса дороги (движение вправо без пустых пауз)
  uint32_t period1 = isNight ? 6200 : 4500;
  uint32_t cyc1 = ms / period1;
  uint32_t t1 = ms % period1;
  if (t1 < 4400) {
    int cx1 = -40 + (int)((t1 * 320) / 4400);
    uint16_t body1 = (cyc1 % 2 == 0) ? 0xE041 : 0xFFE0;
    drawSprite16(&spr_car[0][0], 20, 10, cx1, 171, 2, false, 5, body1);
    if (headlightsOn) {
      for (int dx = 0; dx < 18; dx++) spr.drawFastVLine(cx1 + 20 + dx, 171 - dx / 4, 3 + dx / 2, 0xFFE0);
    }
  }

  // Верхняя полоса дороги (движение влево)
  uint32_t period2 = isNight ? 7400 : 5800;
  uint32_t cyc2 = (ms + 2300) / period2;
  uint32_t t2 = (ms + 2300) % period2;
  if (t2 < 5400) {
    int bx2 = 285 - (int)((t2 * 340) / 5400);
    if (isNight) {
      drawSprite16(&spr_car[0][0], 20, 10, bx2, 155, 2, true, 5, 0x5E7F);
    } else if (cyc2 % 2 == 0) {
      drawSprite16(&spr_bus[0][0], 26, 11, bx2, 154, 2, true);
    } else {
      drawSprite16(&spr_truck[0][0], 24, 11, bx2, 154, 2, true);
    }
    if (headlightsOn) {
      for (int dx = 0; dx < 18; dx++) spr.drawFastVLine(bx2 - 26 - dx, 154 - dx / 4, 3 + dx / 2, 0xFFE0);
    }
  }

  // Водная гладь: днём 2 судна, ночью прогулочный катер с включёнными ходовыми огнями
  if (!isNight) {
    uint32_t tb = ms % 11000;
    if (tb < 10000) {
      int boatX = 275 - (int)((tb * 320) / 10000);
      drawSprite16(&spr_boat[0][0], 22, 10, boatX, 202, 2, true);
    }
    uint32_t ts = (ms + 4000) % 9000;
    if (ts < 8000) {
      int smallX = -25 + (int)((ts * 290) / 8000);
      drawSprite16(&spr_small_boat[0][0], 15, 7, smallX, 226, 2, false);
      spr.drawFastHLine(smallX - 24, 232, 14, 0xFFFF);
    }
  } else {
    uint32_t tn = ms % 10500;
    if (tn < 9500) {
      int smallX = -25 + (int)((tn * 290) / 9500);
      drawSprite16(&spr_small_boat[0][0], 15, 7, smallX, 214, 2, false, 10, 0xFFE0);
      spr.fillRect(smallX + 14, 213, 3, 3, 0x2EE6);
      spr.fillRect(smallX - 15, 212, 3, 3, 0xE041);
    }
  }

  // Небо: днём самолёт, вечером/ночью вертолёт с ярким лучом прожектора
  uint32_t ta = ms % 9200;
  if (ta < 8000) {
    int airX = -35 + (int)((ta * 310) / 8000);
    int airY = 26 + (int)(sinf(ms / 500.0f) * 3);
    if (isNight || isEve) {
      for (int dy = 0; dy < 44; dy += 2) {
        int halfW = 2 + dy / 3;
        spr.drawFastHLine(airX + 8 - halfW, airY + 10 + dy, halfW * 2, (dy % 4 == 0) ? 0xFFE0 : 0xFFF0);
      }
      drawSprite16(&spr_heli[0][0], 22, 11, airX, airY, 2, false);
    } else {
      drawSprite16(&spr_plane[0][0], 22, 9, airX, airY, 2, false);
    }
  }
}

// =========================================================================
// БИОМ 2: КОМНАТА КОТА — СПРАЙТЫ 16-BIT (ОДИН И ТОТ ЖЕ КОТ, ПТИЧКА, ОГОНЬ)
// =========================================================================
const uint8_t spr_cat_sit[19][16] PROGMEM = {
  {0,0,1,1,0,0,0,0,0,1,1,0,0,0,0,0},{0,1,6,14,1,0,0,0,1,14,6,1,0,0,0,0},
  {0,1,6,6,6,1,1,1,6,6,6,1,0,0,0,0},{0,1,6,6,8,6,8,6,8,6,6,1,0,0,0,0},
  {1,6,6,6,6,6,6,6,6,6,6,6,1,0,0,0},{1,6,6,1,2,6,6,2,1,6,6,6,1,0,0,0},
  {0,1,6,2,2,2,14,2,2,2,6,1,0,0,0,0},{0,0,1,1,2,2,2,2,2,1,1,0,0,0,0,0},
  {0,0,0,1,2,2,2,2,2,1,0,0,0,0,0,0},{0,0,1,6,6,2,2,2,6,6,1,0,0,0,0,0},
  {0,1,6,6,6,2,2,2,6,6,6,1,0,0,1,1},{0,1,8,6,6,2,2,2,6,6,8,1,0,1,6,1},
  {0,1,6,6,6,2,2,2,6,6,6,1,1,6,8,1},{0,1,8,6,6,2,2,2,6,6,8,1,6,6,1,0},
  {0,1,6,6,6,2,2,2,6,6,6,1,1,1,0,0},{0,1,6,6,6,2,2,2,6,6,6,1,0,0,0,0},
  {0,0,1,2,2,1,1,1,2,2,1,0,0,0,0,0},{0,0,1,1,1,0,0,0,1,1,1,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// Тот же рыжий полосатый кот, развёрнутый лицом к стеклу окна и хвостом к нам 16x19
const uint8_t spr_cat_back[19][16] PROGMEM = {
  {0,0,1,1,0,0,0,0,0,1,1,0,0,0,0,0},{0,1,6,6,1,0,0,0,1,6,6,1,0,0,0,0},
  {0,1,6,6,6,1,1,1,6,6,6,1,0,0,0,0},{0,1,6,8,6,8,6,8,6,8,6,1,0,0,0,0},
  {1,6,6,6,6,6,6,6,6,6,6,6,1,0,0,0},{1,6,6,8,6,6,6,6,8,6,6,6,1,0,0,0},
  {0,1,6,6,6,6,6,6,6,6,6,1,0,0,0,0},{0,0,1,1,6,6,6,6,6,1,1,0,0,0,0,0},
  {0,0,1,6,6,8,6,8,6,6,1,0,0,0,0,0},{0,1,6,6,6,6,6,6,6,6,6,1,0,0,0,0},
  {0,1,8,6,6,8,6,8,6,6,8,1,0,0,0,0},{0,1,6,6,6,6,6,6,6,6,6,1,0,0,0,0},
  {0,1,8,6,6,8,6,8,6,6,8,1,0,0,0,0},{0,1,6,6,6,1,1,1,6,6,6,1,0,0,0,0},
  {0,1,6,6,1,6,8,6,1,6,6,1,0,0,0,0},{0,0,1,1,1,6,6,6,1,1,1,0,0,0,0,0},
  {0,0,0,0,1,6,8,6,1,0,0,0,0,0,0,0},{0,0,0,0,0,1,2,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_cat_sleep[11][20] PROGMEM = {
  {0,0,0,1,1,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0},{0,0,1,6,14,1,1,1,14,6,1,1,1,1,1,1,0,0,0,0},
  {0,1,6,6,6,6,6,6,6,6,6,8,6,6,8,6,1,0,0,0},{1,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0},
  {1,6,6,1,6,6,6,1,6,6,8,6,6,8,6,6,6,6,1,0},{1,6,2,2,2,14,2,2,2,6,6,6,6,6,6,6,6,6,1,0},
  {0,1,1,2,2,2,2,2,1,6,6,6,6,6,6,6,6,6,1,0},{0,0,1,6,6,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0},
  {0,0,1,2,2,2,1,1,2,2,2,2,2,2,2,2,1,0,0,0},{0,0,0,1,1,1,0,0,1,1,1,1,1,1,1,1,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_bird[7][9] PROGMEM = {
  {0,0,0,0,1,1,1,0,0},{0,0,0,1,11,1,11,1,6},{0,1,1,1,11,11,11,1,0},
  {1,3,11,11,7,7,7,1,0},{0,1,1,11,7,7,1,0,0},{0,0,0,1,0,1,0,0,0},{0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_toy_mouse[6][10] PROGMEM = {
  {0,0,0,0,0,0,1,1,0,0},{0,0,0,1,1,1,14,1,0,0},{1,1,1,3,3,3,3,3,1,0},
  {0,1,3,3,3,3,1,3,14,1},{0,0,1,1,1,1,1,1,1,0},{0,0,0,0,0,0,0,0,0,0}
};

void drawPixelFireplaceFire(int cx, int cy, uint32_t ms) {
  static const uint8_t fireFrames[3][11][8] PROGMEM = {
    {{0,0,0,6,0,0,0,0},{0,0,6,7,6,0,0,0},{0,0,6,7,6,0,6,0},{0,5,6,7,7,6,5,0},{0,5,6,7,2,7,6,0},{5,6,7,2,2,7,6,5},{5,6,7,2,2,2,7,5},{5,6,7,7,2,7,6,5},{5,5,6,7,7,6,5,5},{0,5,6,6,6,6,5,0},{0,0,5,5,5,5,0,0}},
    {{0,0,0,0,6,0,0,0},{0,6,0,6,7,6,0,0},{0,6,6,7,7,6,0,0},{0,5,6,7,2,7,6,0},{5,6,7,7,2,7,6,5},{5,6,7,2,2,7,6,5},{5,6,7,2,2,2,7,5},{5,6,7,7,2,7,6,5},{5,5,6,7,7,6,5,5},{0,5,6,6,6,6,5,0},{0,0,5,5,5,5,0,0}},
    {{0,0,6,0,0,6,0,0},{0,0,6,7,6,0,0,0},{0,5,6,7,7,6,5,0},{0,5,6,7,2,7,6,0},{5,6,7,2,2,7,6,5},{5,6,7,2,2,7,6,5},{5,6,7,7,2,2,7,5},{5,6,7,7,2,7,6,5},{5,5,6,7,7,6,5,5},{0,5,6,6,6,6,5,0},{0,0,5,5,5,5,0,0}}
  };
  drawSprite16(&fireFrames[(ms / 130) % 3][0][0], 8, 11, cx, cy, 3, false);
}

void drawBiome2_CatRoom(uint8_t hour, uint8_t minute, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool isEve   = (dayPhase == 3);

  uint16_t wallBg = isNight ? 0x18E4 : isEve ? 0x39E7 : 0x52CB;
  uint16_t brickC = isNight ? 0x2146 : isEve ? 0x4A69 : 0x6B4D;
  spr.fillRect(0, 0, 240, 178, wallBg);
  for (int y = 6; y < 176; y += 10) {
    spr.drawFastHLine(0, y, 240, 0x0841);
    int off = ((y / 10) % 2) * 10;
    for (int x = off; x < 240; x += 20) spr.drawFastVLine(x, y, 10, brickC);
  }
  uint16_t plankCol = isNight ? 0x5A23 : isEve ? 0x7A44 : 0x9B26;
  spr.fillRect(0, 178, 240, 62, plankCol);
  for (int y = 178; y < 240; y += 10) {
    spr.drawFastHLine(0, y, 240, 0x0841);
    int off = ((y / 10) % 2) * 18;
    for (int x = off; x < 240; x += 36) spr.drawFastVLine(x, y, 10, 0x41A1);
  }

  // Узорчатый ковёр + круглый попиксельный клубок пряжи и заводная мышка
  spr.fillRect(58, 194, 126, 34, isNight ? 0x60C3 : 0xB183); spr.drawRect(58, 194, 126, 34, 0x0841);
  spr.drawRect(62, 198, 118, 26, 0xFFE0);
  for (int rx = 76; rx <= 160; rx += 22) {
    spr.drawRect(rx, 206, 10, 10, 0x5E7F);
    spr.fillRect(rx + 3, 209, 4, 4, 0xFFE0);
  }
  for (int y = 196; y <= 226; y += 4) { spr.drawFastHLine(54, y, 4, 0xDEFB); spr.drawFastHLine(184, y, 4, 0xDEFB); }
  spr.fillRect(157, 214, 8, 10, 0x1B5B); spr.fillRect(156, 216, 10, 6, 0x1B5B);
  spr.drawLine(158, 217, 164, 221, 0x5E7F); spr.drawLine(166, 223, 176, 226, 0x1B5B);
    // Днём заводная мышка бегает по ковру с вращающимся ключиком, в остальное время стоит на месте
  int mouseX = (dayPhase == 2) ? (116 + (int)(sinf(ms / 1100.0f) * 34.0f)) : 86;
  bool mouseLeft = (dayPhase == 2) && (cosf(ms / 1100.0f) < 0);
  drawSprite16(&spr_toy_mouse[0][0], 10, 6, mouseX, 222, 2, mouseLeft);
  if (dayPhase == 2) {
    int keyH = ((ms / 160) % 2 == 0) ? 4 : 2;
    spr.fillRect(mouseX - 1, 215 - keyH, 3, keyH, 0xFFE0);
  }

  // Окно по центру с резным карнизом и шторами
  spr.fillRect(62, 18, 108, 118, 0x39E7); spr.drawRect(62, 18, 108, 118, 0x0841);
  uint16_t winSky = isNight ? 0x0844 : isEve ? 0xFA68 : (dayPhase == 1) ? 0x8E7F : 0x5DDF;
  if (isRain) winSky = isNight ? 0x10A3 : 0x5AEB;
  spr.fillRect(67, 23, 98, 106, winSky);

  if (isNight && !isRain) {
    for (int dy = -12; dy <= 12; dy++) {
      int w = (int)sqrtf(144 - dy * dy);
      spr.drawFastHLine(104 - w, 48 + dy, w * 2, 0xFFF0);
    }
    spr.drawPixel(134, 34, 0xFFFF); spr.drawPixel(146, 56, 0xFFE0); spr.drawPixel(82, 38, 0xFFFF);
  }
  uint16_t leafCol = (season == 0) ? 0xFFFF : (season == 1) ? 0xFB38 : (season == 2) ? 0x2EE6 : 0xFD20;
  spr.drawLine(67, 82, 112, 64, 0x41A1); spr.drawLine(67, 83, 112, 65, 0x41A1);
  drawPixelBush(86, 74, leafCol, season == 0, (season == 1) ? 0xFFFF : 0);
  drawPixelBush(104, 68, leafCol, season == 0, 0);
  if (season == 0) spr.fillRect(67, 123, 98, 6, 0xFFFF);

  spr.fillRect(126, 23, 4, 106, 0xDEFB);
  spr.fillRect(67, 74, 98, 4, 0xDEFB);
  spr.fillRect(54, 12, 124, 4, 0x6283); spr.drawRect(54, 12, 124, 4, 0x0841);
  spr.fillRect(51, 11, 4, 6, 0xFFE0); spr.fillRect(177, 11, 4, 6, 0xFFE0);
  spr.fillRect(60, 16, 11, 114, 0x1544); spr.drawRect(60, 16, 11, 114, 0x0841);
  spr.fillRect(161, 16, 11, 114, 0x1544); spr.drawRect(161, 16, 11, 114, 0x0841);

  spr.fillRect(58, 129, 116, 7, 0x7A21); spr.drawRect(58, 129, 116, 7, 0x0841);
  spr.fillRect(142, 119, 10, 10, 0xB283);
  drawPixelBush(147, 119, (season == 3) ? 0xFD20 : 0x2EE6, false, 0xFFE0);

  spr.fillRect(6, 24, 48, 86, 0x6283); spr.drawRect(6, 24, 48, 86, 0x0841);
  for (int s = 0; s < 2; s++) {
    int sy = 62 + s * 40;
    spr.fillRect(9, sy, 42, 4, 0x39A2);
    spr.fillRect(12, sy - 18, 6, 18, 0xE041);
    spr.fillRect(20, sy - 16, 6, 16, 0x1B5B);
    spr.fillRect(28, sy - 19, 7, 19, 0xFFE0);
    spr.fillRect(37, sy - 15, 6, 15, 0x2EE6);
  }

  spr.fillRect(194, 34, 28, 28, 0x6283); spr.drawRect(194, 34, 28, 28, 0x0841);
  spr.fillRect(198, 38, 20, 20, 0xFFFF); spr.drawRect(198, 38, 20, 20, 0x0841);
  float angM = (minute / 60.0f) * 6.28318f - 1.5708f;
  float angH = (((hour % 12) + minute / 60.0f) / 12.0f) * 6.28318f - 1.5708f;
  spr.drawLine(208, 48, 208 + cosf(angH) * 5, 48 + sinf(angH) * 5, 0x0841);
  spr.drawLine(208, 48, 208 + cosf(angM) * 7, 48 + sinf(angM) * 7, 0xE041);

  spr.fillRect(180, 92, 56, 88, 0x8C71); spr.drawRect(180, 92, 56, 88, 0x0841);
  spr.fillRect(176, 86, 64, 7, 0x7A21); spr.drawRect(176, 86, 64, 7, 0x0841);
  spr.fillRect(184, 81, 16, 5, 0x1B5B); spr.drawRect(184, 81, 16, 5, 0x0841);
  spr.fillRect(216, 76, 4, 10, 0xFFFF); spr.drawPixel(218, 74, 0xFFE0);
  spr.fillRect(190, 122, 36, 58, 0x1082); spr.drawRect(190, 122, 36, 58, 0x0841);
  if (isNight || isEve || isRain || season == 0) drawPixelFireplaceFire(208, 162, ms);
  if (season == 0) { spr.fillRect(188, 93, 6, 11, 0xE041); spr.fillRect(218, 93, 6, 11, 0x2EE6); }

  spr.fillRect(12, 134, 48, 30, 0x4A8B); spr.drawRect(12, 134, 48, 30, 0x0841);
  spr.fillRect(8, 152, 8, 28, 0x39E7);  spr.drawRect(8, 152, 8, 28, 0x0841);
  spr.fillRect(56, 152, 8, 28, 0x39E7); spr.drawRect(56, 152, 8, 28, 0x0841);
  spr.fillRect(16, 162, 40, 12, 0x6D5B); spr.drawRect(16, 162, 40, 12, 0x0841);
  spr.fillRect(16, 174, 40, 6, 0x4A8B);  spr.drawRect(16, 174, 40, 6, 0x0841);

  if (dayPhase == 1) {
    drawSprite16(&spr_cat_back[0][0], 16, 19, 98, 110, 2, false);
    uint32_t bt = ms % 6000;
    if (bt < 5000) {
      int bx = 158 - (int)(sinf((bt / 5000.0f) * 3.14159f) * 36);
      drawSprite16(&spr_bird[0][0], 9, 7, bx, 68, 2, true);
    }
  } else if (dayPhase == 2) {
    drawSprite16(&spr_cat_back[0][0], 16, 19, 98, 110, 2, false);
    spr.fillRect(126, 124, 12, 5, 0xE041); spr.drawRect(126, 124, 12, 5, 0x0841);
  } else if (dayPhase == 3) {
    drawSprite16(&spr_cat_sit[0][0], 16, 19, 36, 144, 2, false);
    uint32_t bt = ms % 6500;
    if (bt < 5000) {
      int bx = 76 + (int)((bt * 82) / 5000);
      drawSprite16(&spr_bird[0][0], 9, 7, bx, 46, 2, false, 11, 0xFD20);
    }
  } else {
    drawSprite16(&spr_cat_sleep[0][0], 20, 11, 36, 152, 2, false);
  }
}

// =========================================================================
// БИОМ 3: ЯПОНСКИЙ ДВОРИК — СПРАЙТЫ 16-BIT (КАРПЫ КОИ, ЛЕБЕДИ, КУВШИНКИ)
// =========================================================================
const uint8_t spr_koi[2][9][18] PROGMEM = {
  {
    {0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0},
    {0,0,0,0,0,1,1,2,2,2,2,1,1,0,0,0,0,0},
    {0,1,1,1,1,2,5,5,2,2,5,5,2,1,1,0,0,0},
    {1,6,6,1,2,2,5,5,2,2,5,2,2,2,2,1,1,0},
    {1,6,6,1,2,2,2,2,2,2,2,2,2,2,1,2,1,0},
    {1,6,6,1,2,2,2,2,5,5,2,2,2,2,2,1,1,0},
    {0,1,1,1,1,2,2,2,5,5,2,2,2,1,1,0,0,0},
    {0,0,0,0,0,1,1,2,2,2,2,1,1,0,0,0,0,0},
    {0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0},
    {1,1,0,0,0,1,1,2,2,2,2,1,1,0,0,0,0,0},
    {1,6,1,1,1,2,5,5,2,2,5,5,2,1,1,0,0,0},
    {0,1,6,1,2,2,5,5,2,2,5,2,2,2,2,1,1,0},
    {0,1,6,1,2,2,2,2,2,2,2,2,2,2,1,2,1,0},
    {1,6,1,1,2,2,2,2,5,5,2,2,2,2,2,1,1,0},
    {1,1,0,0,1,2,2,2,5,5,2,2,2,1,1,0,0,0},
    {0,0,0,0,0,1,1,2,2,2,2,1,1,0,0,0,0,0},
    {0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_swan[14][18] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,1,0},
  {0,0,0,0,0,0,0,0,0,0,0,1,2,1,2,2,6,6},
  {0,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,1,1},
  {0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,0,0},
  {0,0,0,0,0,1,1,1,1,1,1,0,1,2,2,1,0,0},
  {0,0,0,1,1,2,2,2,2,2,2,1,1,2,2,1,0,0},
  {0,0,1,2,2,2,3,3,3,3,2,2,2,2,2,1,0,0},
  {0,1,2,2,2,3,3,3,3,3,2,2,2,2,2,1,0,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// Детализированная кувшинка с резным листом с прожилками и многослойным лотосом 18x11
const uint8_t spr_lotus[2][11][18] PROGMEM = {
  {
    {0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,14,2,2,14,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,14,14,14,14,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,1,14,14,1,0,0,0,0,0,0,0},
    {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0},
    {0,1,12,12,13,12,12,12,12,12,12,12,13,12,12,12,1,0},
    {1,12,12,13,12,12,12,12,12,12,12,1,1,1,1,12,12,1},
    {0,1,12,12,12,12,13,12,12,13,12,12,12,12,12,12,1,0},
    {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0},
    {0,0,0,10,10,10,10,10,10,10,10,10,10,10,10,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,1,1,0,0,1,1,0,0,1,1,0,0,0,0},
    {0,0,0,1,14,2,1,1,2,2,1,1,2,14,1,0,0,0},
    {0,0,1,14,14,14,14,7,7,7,14,14,14,14,1,0,0},
    {0,0,0,1,1,14,14,14,14,14,14,14,1,1,0,0,0,0},
    {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0},
    {0,1,12,12,13,12,12,12,12,12,12,12,13,12,12,12,1,0},
    {1,12,12,13,12,12,12,12,12,12,12,1,1,1,1,12,12,1},
    {0,1,12,12,12,12,13,12,12,13,12,12,12,12,12,12,1,0},
    {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0},
    {0,0,0,10,10,10,10,10,10,10,10,10,10,10,10,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};
void drawJapanPagoda(int px, int baseY, uint16_t roofCol, bool lampsOn, bool snow) {
  // Каменный цоколь пагоды
  spr.fillRect(px - 22, baseY - 6, 44, 6, 0x8410); spr.drawRect(px - 22, baseY - 6, 44, 6, 0x0841);
  for (int tier = 0; tier < 3; tier++) {
    int ty = baseY - 22 - tier * 24;
    int tw = 38 - tier * 6;
    // Стены яруса с красными колоннами и светящимися окнами-сёдзи
    spr.fillRect(px - tw / 2 + 4, ty, tw - 8, 16, 0xF7BE);
    spr.drawRect(px - tw / 2 + 4, ty, tw - 8, 16, 0x0841);
    spr.fillRect(px - tw / 2 + 4, ty, 3, 16, 0xB800);
    spr.fillRect(px + tw / 2 - 7, ty, 3, 16, 0xB800);
    spr.fillRect(px - 4, ty + 3, 8, 9, lampsOn ? 0xFFE0 : 0x3186);
    spr.drawRect(px - 4, ty + 3, 8, 9, 0x0841);
    // Резной балкончик с перилами
    spr.fillRect(px - tw / 2 + 1, ty + 14, tw - 2, 3, 0xB800);
    spr.drawRect(px - tw / 2 + 1, ty + 14, tw - 2, 3, 0x0841);
    // Крыша с загнутыми вверх краями и подвесными фонариками
    drawPixelRoof(px - tw / 2 - 4, ty + 2, tw + 8, 10, roofCol, snow);
    spr.fillRect(px - tw / 2 - 6, ty - 1, 3, 3, roofCol);
    spr.fillRect(px + tw / 2 + 3, ty - 1, 3, 3, roofCol);
    if (tier == 0 && lampsOn) {
      spr.fillRect(px - tw / 2 - 3, ty + 3, 3, 4, 0xE041);
      spr.fillRect(px + tw / 2, ty + 3, 3, 4, 0xE041);
    }
  }
  // Шпиль сорин с кольцами
  spr.fillRect(px - 1, baseY - 94, 2, 16, 0xFFE0);
  spr.drawFastHLine(px - 3, baseY - 88, 6, 0xFFE0);
  spr.drawFastHLine(px - 2, baseY - 84, 4, 0xFFE0);
}

void drawBiome3_JapanGarden(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool lampsOn = (dayPhase == 0 || dayPhase == 3 || isRain);
  drawPostcardSky(dayPhase, isRain, season);

  uint16_t fLight = (dayPhase == 0) ? 0x2967 : 0x6C14;
  uint16_t fDark  = (dayPhase == 0) ? 0x18E4 : 0x4A8B;
  drawPixelMountain(154, 60, 144, 132, fLight, fDark, 0xFFFF);

  // Красивая детализированная японская пагода справа
  drawJapanPagoda(198, 134, (season == 0) ? 0xFFFF : 0x2965, lampsOn, season == 0);

  // Берег с травой, камнями и множеством цветущих кустов (без примитивов!)
  uint16_t bankCol = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2D45 : 0xC3C2;
  spr.fillRect(0, 128, 240, 22, bankCol);
  spr.drawFastHLine(0, 128, 240, 0x0841);
  for (int x = 10; x < 235; x += 26) drawPixelGrassTuft(x, 144, season);

  // Бамбук и сакура слева + цветущие кусты азалии вдоль берега
  spr.drawFastVLine(6, 84, 46, 0x1544); spr.drawFastVLine(10, 90, 40, 0x2EE6);
  uint16_t crown1 = (season == 0) ? 0xFFFF : (season == 1) ? 0xFB38 : (season == 2) ? 0x2D85 : 0xE321;
  uint16_t crown2 = (season == 0) ? 0xCE7F : (season == 1) ? 0xFDDC : (season == 2) ? 0x4EC8 : 0xF522;
  drawPixelTree(30, 132, crown1, crown2);

  uint16_t bLeaf = (season == 0) ? 0xFFFF : (season == 3) ? 0xD443 : 0x1C84;
  uint16_t bFlw  = (season == 0) ? 0 : (season == 1) ? 0xFB38 : (season == 2) ? 0xE041 : 0xFFE0;
  drawPixelBush(16, 142, bLeaf, season == 0, bFlw);
  drawPixelBush(48, 144, bLeaf, season == 0, bFlw);
  drawPixelBush(156, 143, bLeaf, season == 0, bFlw);
  drawPixelBush(224, 144, bLeaf, season == 0, bFlw);
  drawPixelRock(68, 147, 14, 6, season == 0);

  // Каменный фонарь Торо
  spr.fillRect(138, 114, 6, 18, 0x8410); spr.drawRect(138, 114, 6, 18, 0x0841);
  spr.fillRect(135, 108, 12, 6, lampsOn ? 0xFFE0 : 0x528A); spr.drawRect(135, 108, 12, 6, 0x0841);
  drawPixelRoof(132, 108, 18, 7, (season == 0) ? 0xFFFF : 0x632C, season == 0);

  // Пруд с неровным берегом
  uint16_t waterCol = (dayPhase == 0) ? 0x0989 : (dayPhase == 3) ? 0x2352 : 0x1B94;
  spr.fillRect(0, 148, 240, 92, waterCol);
  for (int x = 0; x < 240; x += 6) {
    int edgeH = 2 + ((x * 7) % 4);
    spr.fillRect(x, 148, 6, edgeH, bankCol);
    spr.drawFastHLine(x, 148 + edgeH, 6, 0x0841);
  }
  for (int y = 160; y < 236; y += 12) {
    spr.drawFastHLine(12 + (y % 18), y, 36, (dayPhase == 0) ? 0x1A6E : 0x5E7F);
    spr.drawFastHLine(130 - (y % 14), y + 4, 42, (dayPhase == 0) ? 0x1A6E : 0x5E7F);
  }

  // Красный арочный японский мостик
  for (int x = 66; x <= 146; x++) {
    float t = (x - 106) / 40.0f;
    int by = 148 - (int)((1.0f - t * t) * 18);
    spr.drawFastVLine(x, by - 8, 3, 0xE041);
    spr.drawFastVLine(x, by, 5, 0xB800);
    if ((x - 66) % 16 == 0) spr.drawFastVLine(x, by - 9, 10, 0x0841);
  }

  // Птички в небе и кружащиеся лепестки сакуры / осенние листья
  if (dayPhase == 1 || dayPhase == 2) {
    uint32_t tb = ms % 9500;
    if (tb < 8000) {
      int bx = -20 + (int)((tb * 280) / 8000);
      drawSprite16(&spr_bird[0][0], 9, 7, bx, 46 + (int)(sinf(ms / 400.0f) * 3), 2, false);
    }
  }
  if (season == 1 || season == 3) {
    uint16_t pCol = (season == 1) ? 0xFB38 : 0xFD20;
    for (int i = 0; i < 12; i++) {
      int px2 = (i * 23 + (ms / 35) + (int)(sinf(ms / 500.0f + i) * 10)) % 236;
      int py2 = 64 + ((i * 19 + (ms / 45)) % 140);
      spr.fillRect(px2, py2, 2, 2, pCol);
    }
  }

  int animF = (ms / 200) % 2;
  if (dayPhase == 1) {
    uint32_t tk1 = ms % 9000;
    if (tk1 < 7500) drawSprite16(&spr_koi[animF][0][0], 18, 9, -25 + (int)((tk1 * 290) / 7500), 184, 2, false);
    uint32_t tk2 = (ms + 3800) % 10000;
    if (tk2 < 8000) drawSprite16(&spr_koi[1 - animF][0][0], 18, 9, 265 - (int)((tk2 * 290) / 8000), 212, 2, true);
  } else if (dayPhase == 2) {
    uint32_t ts = ms % 14000;
    if (ts < 12000) {
      int s1x = -30 + (int)((ts * 300) / 12000);
      int r = 14 + ((ms / 180) % 7);
      spr.drawFastHLine(s1x - r, 196, r * 2, 0x8F7F);
      drawSprite16(&spr_swan[0][0], 18, 14, s1x, 184, 2, false);
      spr.drawFastHLine(s1x - 42 - r, 216, r * 2, 0x8F7F);
      drawSprite16(&spr_swan[0][0], 18, 14, s1x - 42, 204, 2, false);
    }
  } else if (dayPhase == 3) {
    drawSprite16(&spr_lotus[1][0][0], 18, 11, 44, 192, 2, false);
    drawSprite16(&spr_lotus[1][0][0], 18, 11, 114, 214, 2, false);
    drawSprite16(&spr_lotus[1][0][0], 18, 11, 188, 196, 2, false);
  } else {
    drawSprite16(&spr_lotus[0][0][0], 18, 11, 44, 192, 2, false);
    drawSprite16(&spr_lotus[0][0][0], 18, 11, 114, 214, 2, false);
    drawSprite16(&spr_lotus[0][0][0], 18, 11, 188, 196, 2, false);
    for (int i = 0; i < 9; i++) {
      int fx = 24 + ((i * 27 + (int)(sinf(ms / 900.0f + i) * 14)) % 196);
      int fy = 110 + ((i * 19 + (int)(cosf(ms / 750.0f + i) * 12)) % 95);
      if (((ms / 220 + i) % 3) != 0) { spr.fillRect(fx - 1, fy - 1, 3, 3, 0x6300); spr.drawPixel(fx, fy, 0xFFE0); }
    }
  }
}

// =========================================================================
// БИОМ 4: СЕВЕРНЫЙ ПОЛЮС — СПРАЙТЫ 16-BIT (МЕДВЕДЬ, ПИНГВИН, МОРЖ, ЛЕДОКОЛ)
// =========================================================================
const uint8_t spr_bear_walk[2][15][26] PROGMEM = {
  {
    {0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,1,4,4,4,4,1,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,1,4,2,2,6,6,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,1,4,2,2,1,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0},{0,0,0,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,0,0,0,0,0},
    {0,0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,0},{0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {0,1,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,2,2,1,1},{0,0,1,3,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0},
    {0,0,0,1,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,0,0},{0,0,0,1,3,2,1,0,0,1,3,2,1,0,0,1,3,2,1,0,0,0,0,0,0,0},
    {0,0,0,1,3,2,1,0,0,1,3,2,1,0,0,1,3,2,1,0,0,0,0,0,0,0},{0,0,0,1,1,1,1,0,0,1,1,1,1,0,0,1,1,1,1,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,1,4,4,4,4,1,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,1,4,2,2,6,6,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,1,4,2,2,1,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0},{0,0,0,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,0,0,0,0,0},
    {0,0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,0},{0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {0,1,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,2,2,1,1},{0,0,1,3,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0},
    {0,0,0,1,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,0,0},{0,0,1,3,2,1,0,0,0,0,1,3,2,1,0,0,0,1,3,2,1,0,0,0,0,0},
    {0,1,3,2,1,0,0,0,0,0,1,3,2,1,0,0,0,0,1,3,2,1,0,0,0,0},{0,1,1,1,1,0,0,0,0,0,1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_bear_sleep[10][22] PROGMEM = {
  {0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0},{0,0,0,1,1,2,2,2,2,2,2,2,2,2,2,2,2,1,1,0,0,0},
  {0,0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0},{0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0},
  {1,2,2,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},{1,2,2,2,2,2,2,1,2,2,2,2,2,2,2,2,2,2,2,3,2,1},
  {1,1,2,1,1,2,2,1,3,3,2,2,2,2,2,2,2,3,3,3,2,1},{0,1,2,2,2,2,1,3,3,3,3,3,3,3,3,3,3,3,3,3,1,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_penguin[15][12] PROGMEM = {
  {0,0,0,0,1,1,1,1,0,0,0,0},{0,0,0,1,4,4,4,4,1,0,0,0},{0,0,0,1,4,1,4,4,1,6,6,0},
  {0,0,0,1,4,4,4,4,1,1,0,0},{0,0,1,4,4,4,6,6,4,1,0,0},{0,0,1,4,4,2,2,2,2,1,0,0},
  {0,1,4,4,4,2,2,2,2,1,0,0},{0,1,4,4,4,2,2,2,2,1,0,0},{0,1,4,4,4,2,2,2,2,1,0,0},
  {0,0,1,4,4,2,2,2,1,0,0,0},{0,0,1,4,4,2,2,2,1,0,0,0},{0,0,0,1,4,4,4,1,0,0,0,0},
  {0,0,1,6,6,1,6,6,1,0,0,0},{0,0,1,1,1,1,1,1,1,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0}
};

// Детализированный 16-bit морж с клыками, усами, складками и ластами 22x14
const uint8_t spr_walrus[14][22] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,8,8,8,8,1,0,0},
  {0,0,0,1,1,1,1,1,1,1,0,0,0,0,1,8,1,8,8,8,1,0},
  {0,0,1,8,8,9,8,8,9,8,1,1,1,1,8,8,8,8,9,9,1,0},
  {0,1,8,8,8,9,8,8,9,8,8,8,8,8,8,8,8,8,3,3,1,0},
  {1,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,2,8,2,1,0},
  {1,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,2,8,2,1,0},
  {0,1,8,8,8,8,8,8,8,8,8,8,8,8,8,8,1,2,1,2,1,0},
  {0,0,1,1,1,1,8,8,8,1,1,1,1,1,1,1,0,2,0,2,0,0},
  {0,0,0,0,0,1,8,8,8,1,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_icebreaker[11][24] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,1,1,1,1,5,1,1,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,2,2,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0},{0,0,0,0,0,1,2,10,1,10,1,10,1,10,2,1,0,0,0,0,0,0,0,0},
  {0,1,1,1,1,1,2,2,2,2,2,2,2,2,2,1,1,1,1,1,1,1,1,0},{1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,0},
  {1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,0,0},{0,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,1,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawArcticFloe(int x0, int y0, int w, int h, uint16_t iceLight, uint16_t iceShade) {
  // Настоящая льдина с рваной ледяной кромкой, подводным бортом и трещинами (без прямоугольников!)
  for (int dx = 0; dx < w; dx++) {
    int topJag = ((dx * 7) % 4) - ((dx > 6 && dx < w - 6) ? 2 : 0);
    int botJag = ((dx * 11) % 5);
    int yTop = y0 + topJag;
    int yBot = y0 + h + botJag;
    spr.drawFastVLine(x0 + dx, yTop, h - topJag, iceLight);
    spr.drawFastVLine(x0 + dx, y0 + h, botJag + 5, iceShade);
    spr.drawPixel(x0 + dx, yTop, 0x0841);
    spr.drawPixel(x0 + dx, yBot + 4, 0x0841);
  }
  spr.drawFastVLine(x0, y0, h + 5, 0x0841);
  spr.drawFastVLine(x0 + w - 1, y0, h + 5, 0x0841);
  // Ледяные трещины на поверхности
  spr.drawLine(x0 + w / 4, y0 + 5, x0 + w / 4 + 8, y0 + 11, iceShade);
  spr.drawLine(x0 + (w * 2) / 3, y0 + 4, x0 + (w * 2) / 3 - 6, y0 + 12, iceShade);
}

void drawArcticIgloo(int cx, int baseY, uint16_t iceLight, uint16_t iceShade, bool warmInside) {
  // Настоящее полукруглое купольное иглу со снежной кладкой и входным туннелем
  int r = 22;
  for (int dy = 0; dy <= r; dy++) {
    int hw = (int)sqrtf((float)(r * r - dy * dy));
    int y = baseY - dy;
    spr.drawFastHLine(cx - hw, y, hw * 2, (dy % 5 == 0) ? iceShade : iceLight);
    if (hw > 3) spr.drawFastHLine(cx + 2, y, hw - 2, iceShade); // теневой бок купола
    spr.drawPixel(cx - hw, y, 0x0841);
    spr.drawPixel(cx + hw, y, 0x0841);
  }
  spr.drawFastHLine(cx - r, baseY, r * 2, 0x0841);
  // Входной снежный тамбур слева
  for (int dy = 0; dy <= 11; dy++) {
    int hw = (int)sqrtf((float)(121 - dy * dy));
    spr.drawFastHLine(cx - r - 4, baseY - dy, hw + 6, iceLight);
    spr.drawPixel(cx - r - 4, baseY - dy, 0x0841);
  }
  spr.fillRect(cx - r - 2, baseY - 8, 9, 8, warmInside ? 0xFFE0 : 0x2967);
  spr.drawRect(cx - r - 2, baseY - 8, 9, 8, 0x0841);
}

void drawBiome4_NorthPole(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season);

  // Многослойное волнистое северное сияние вечером и ночью
  if (!isRain && (isNight || dayPhase == 3)) {
    for (int x = 0; x < 240; x += 2) {
      int ay = 24 + (int)(sinf(x / 32.0f + ms / 1400.0f) * 11);
      spr.drawFastVLine(x, ay, 24, 0x07EC);
      spr.drawFastVLine(x + 1, ay + 6, 18, 0x1D9F);
      if ((x % 6) == 0) spr.drawFastVLine(x, ay - 4, 10, 0x7A5D);
    }
  } else if (!isRain) {
    // Низкое полярное солнце с мягким ореолом
    for (int dy = -11; dy <= 11; dy++) {
      int w = (int)sqrtf(121 - dy * dy);
      spr.drawFastHLine(44 - w, 34 + dy, w * 2, 0xFFF0);
    }
  }

  // Рельефные ледяные горы (айсберги) на горизонте
  uint16_t iceLight = (season == 2) ? 0xE7FF : 0xFFFF;
  uint16_t iceShade = (season == 3) ? 0x8C7B : 0x7DDF;
  drawPixelMountain(48, 80, 84, 134, iceLight, iceShade, iceLight);
  drawPixelMountain(178, 72, 96, 134, iceLight, iceShade, iceLight);

  uint16_t seaCol = isNight ? 0x0969 : (dayPhase == 3) ? 0x1B53 : 0x1C7B;
  spr.fillRect(0, 134, 240, 106, seaCol);
  for (int y = 144; y < 235; y += 16) spr.drawFastHLine(16 + (y % 25), y, 42, 0x5E5F);

  if (dayPhase == 2) {
    uint32_t tb = ms % 14000;
    if (tb < 11500) drawSprite16(&spr_icebreaker[0][0], 24, 11, -30 + (int)((tb * 300) / 11500), 125, 2, false);
  }

  // Настоящие дрейфующие льдины с рваным краем и трещинами
  drawArcticFloe(6, 172, 86, 18, iceLight, iceShade);
  drawPixelRock(36, 171, 12, 5, true);
  spr.fillRect(22, 144, 3, 28, 0xE041);
  spr.fillRect(12, 146, 22, 6, 0xFFFF); spr.drawRect(12, 146, 22, 6, 0x0841);

  drawArcticFloe(110, 160, 126, 36, iceLight, iceShade);
  drawPixelRock(122, 159, 14, 6, true);
  drawArcticIgloo(202, 160, iceLight, iceShade, isNight || dayPhase == 3);

  // Живые сюжеты (костёр остаётся наш попиксельный без изменений!)
  int stepF = (ms / 240) % 2;
  if (dayPhase == 1) {
    drawSprite16(&spr_penguin[0][0], 12, 15, 76, 158, 2, false);
    spr.drawLine(86, 152, 102, 174, 0x7A21);
    drawSprite16(&spr_walrus[0][0], 22, 14, 148, 150, 2, true);
  } else if (dayPhase == 2) {
    int mx = 148 + (int)(sinf(ms / 2400.0f) * 14);
    drawSprite16(&spr_bear_walk[stepF][0][0], 26, 15, mx, 148, 2, cosf(ms / 2400.0f) < 0);
    drawSprite16(&spr_walrus[0][0], 22, 14, 56, 162, 2, false);
  } else if (dayPhase == 3) {
    drawPixelFireplaceFire(158, 146, ms);
    drawSprite16(&spr_bear_walk[0][0][0], 26, 15, 128, 148, 2, false);
    drawSprite16(&spr_penguin[0][0], 12, 15, 176, 150, 2, true);
  } else {
    drawSprite16(&spr_bear_sleep[0][0], 22, 10, 152, 152, 2, false);
    drawSprite16(&spr_penguin[0][0], 12, 15, 58, 158, 2, false);
  }
}

// =========================================================================
// БИОМ 5: ГОРЫ С ОЗЕРОМ — СПРАЙТЫ 16-BIT (ЦАПЛЯ, ПАРУСНИК, РЫБАК, НЕССИ)
// =========================================================================
const uint8_t spr_heron[21][14] PROGMEM = {
  {0,0,0,0,0,1,1,1,1,0,0,0,0,0},{0,0,0,1,1,10,10,10,10,1,1,1,0,0},
  {0,0,1,4,4,10,1,7,10,6,6,6,1,0},{0,0,0,1,1,1,10,10,1,1,1,1,0,0},
  {0,0,0,0,0,0,1,10,1,0,0,0,0,0},{0,0,0,0,0,0,1,10,1,0,0,0,0,0},
  {0,0,0,0,0,0,1,10,1,0,0,0,0,0},{0,0,0,0,0,1,10,10,1,0,0,0,0,0},
  {0,0,0,1,1,10,10,10,1,0,0,0,0,0},{0,0,1,10,10,10,10,10,1,0,0,0,0,0},
  {0,1,10,10,3,3,10,10,1,0,0,0,0,0},{1,10,10,10,3,3,10,1,0,0,0,0,0,0},
  {0,1,1,1,1,1,1,1,0,0,0,0,0,0},{0,0,0,0,1,8,1,1,8,1,0,0,0,0},
  {0,0,0,0,1,8,1,1,8,1,0,0,0,0},{0,0,0,0,1,8,1,1,8,1,0,0,0,0},
  {0,0,0,0,1,8,1,1,8,1,0,0,0,0},{0,0,0,0,1,8,1,1,8,1,0,0,0,0},
  {0,0,0,1,1,1,0,1,1,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_sailboat[21][22] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,1,5,5,5,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,1,2,1,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,2,2,1,2,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,1,2,2,2,1,2,2,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,1,2,2,2,2,1,2,2,2,1,0,0,0,0,0,0,0},{0,0,0,0,1,2,2,2,2,2,1,2,2,2,2,1,0,0,0,0,0,0},
  {0,0,0,1,2,2,2,2,2,2,1,2,2,2,2,2,1,0,0,0,0,0},{0,0,1,2,2,2,2,2,2,2,1,2,2,2,2,2,2,1,0,0,0,0},
  {0,1,2,2,2,2,2,2,2,2,1,2,2,2,2,2,2,2,1,0,0,0},{1,2,2,2,2,2,2,2,2,2,1,2,2,2,2,2,2,2,2,1,0,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},{0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},{1,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,1,0},
  {0,1,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,1,0,0},{0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_fisher_boat[14][24] PROGMEM = {
  {0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0},{0,0,0,0,1,12,12,12,12,1,0,0,0,0,0,0,0,0,0,1,1,2,0,0},
  {0,0,0,0,0,1,9,9,1,0,0,0,0,0,0,0,0,1,1,0,0,2,0,0},{0,0,0,0,0,1,8,8,1,0,0,0,0,0,0,1,1,0,0,0,0,2,0,0},
  {0,0,0,0,1,5,5,5,5,1,0,0,0,1,1,0,0,0,0,0,0,2,0,0},{0,0,0,0,1,5,5,5,5,1,1,1,1,0,0,0,0,0,0,0,1,5,1,0},
  {0,0,0,0,1,5,5,5,5,1,0,0,0,0,0,0,0,0,0,1,5,5,5,1},{0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,1,5,1,0},
  {1,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,1,0,0,0,0,1,0,0},{0,1,8,8,8,8,8,8,8,8,8,8,8,8,8,1,0,0,0,0,0,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_nessie[14][24] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,10,10,10,10,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,10,1,2,10,10,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,10,10,10,10,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,10,10,1,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,10,10,1,0,0,0},
  {0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,1,10,10,1,0,0,0},{0,0,0,1,1,10,10,10,10,10,1,1,0,0,0,0,1,10,10,10,1,0,0,0},
  {1,1,1,10,10,10,10,10,10,10,10,10,1,1,1,1,10,10,10,10,1,0,0,0},{0,1,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,1,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// Выпрыгивающая рыбка 10x6
const uint8_t spr_fish_jump[6][10] PROGMEM = {
  {0,0,0,1,1,1,1,0,0,0},{1,1,1,6,6,6,6,1,1,0},{1,6,1,6,7,6,6,1,6,1},
  {1,1,1,6,6,6,6,1,1,0},{0,0,0,1,1,1,1,0,0,0},{0,0,0,0,0,0,0,0,0,0}
};

void drawPixelPineTree(int cx, int bottomY, int height, uint16_t col, bool snowCap) {
  spr.fillRect(cx - 2, bottomY - 8, 4, 8, 0x5A23); spr.drawRect(cx - 2, bottomY - 8, 4, 8, 0x0841);
  for (int t = 0; t < 4; t++) {
    int yBot = bottomY - 6 - t * (height / 5);
    int yTop = yBot - (height / 3);
    int halfW = 12 - t * 2;
    for (int dy = 0; dy <= (yBot - yTop); dy++) {
      int w = (dy * halfW) / max(1, (yBot - yTop));
      uint16_t c = (snowCap && dy < (yBot - yTop) / 2) ? 0xFFFF : col;
      spr.drawFastHLine(cx - w, yTop + dy, w * 2 + 1, c);
      spr.drawPixel(cx - w, yTop + dy, 0x0841);
      spr.drawPixel(cx + w, yTop + dy, 0x0841);
    }
  }
}
extern const uint8_t spr_seagull[2][7][12] ;

void drawBiome5_Lake(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season);

  uint16_t mLight = isNight ? 0x2967 : 0x6C14;
  uint16_t mDark  = isNight ? 0x18E4 : 0x4A8B;
  uint16_t mSnow  = isNight ? 0x8C7B : 0xFFFF;
  drawPixelMountain(42, 78, 86, 134, mLight, mDark, mSnow);
  drawPixelMountain(156, 68, 92, 134, mLight, mDark, mSnow);
  drawPixelMountain(104, 42, 138, 134, mLight, mDark, mSnow);

  uint16_t bankCol = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2545 : 0xC3C2;
  uint16_t pineCol = (season == 0) ? 0x1544 : (season == 1) ? 0x2EE6 : (season == 2) ? 0x1C84 : 0x1544;
  uint16_t leaf1   = (season == 0) ? 0xEFDF : (season == 1) ? 0x6F2A : (season == 2) ? 0x2EE6 : 0xE321;
  uint16_t leaf2   = (season == 0) ? 0xCE7F : (season == 1) ? 0xFB38 : (season == 2) ? 0x4EC7 : 0xFFE0;
  spr.fillRect(0, 130, 240, 12, bankCol);
  spr.drawFastHLine(0, 130, 240, 0x0841);

  drawPixelPineTree(146, 134, 42, pineCol, season == 0);
  drawPixelTree(174, 134, leaf1, leaf2);
  drawPixelPineTree(202, 134, 46, pineCol, season == 0);
  drawPixelTree(226, 134, leaf1, leaf2);
  drawPixelBush(160, 138, leaf1, season == 0, 0xFFE0);
  drawPixelRock(132, 138, 14, 6, season == 0);
  drawPixelGrassTuft(188, 139, season);

  // Озеро с точным зеркальным отражением ВСЕХ 3 гор (42, 156, 104) и снежных вершин
  uint16_t lakeCol = isNight ? 0x0969 : (dayPhase == 3) ? 0x3B73 : 0x2C7A;
  uint16_t refRock = isNight ? 0x11C9 : (dayPhase == 3) ? 0x528A : 0x3B94;
  uint16_t refSnow = isNight ? 0x3B73 : (dayPhase == 3) ? 0x9CF3 : 0x8E9F;
  spr.fillRect(0, 142, 240, 98, lakeCol);

  int peaksX[3] = { 42, 156, 104 };
  int peaksH[3] = { 34, 40, 56 };
  int peaksW[3] = { 43, 46, 69 };
  for (int m = 0; m < 3; m++) {
    int h = peaksH[m];
    for (int dy = 0; dy < h; dy++) {
      int y = 144 + dy;
      if (y >= 238) break;
      int halfW = ((h - dy) * peaksW[m]) / h;
      int ripple = (int)(sinf(dy * 0.45f + ms / 300.0f) * 2.0f);
      uint16_t c = (dy > (h * 58) / 100) ? refSnow : refRock;
      if (dy % 3 != 0) spr.drawFastHLine(peaksX[m] - halfW + ripple, y, halfW * 2, c);
    }
  }

  for (int x = 0; x < 240; x += 6) {
    int edgeH = 2 + ((x * 5 + (x / 18)) % 5);
    spr.fillRect(x, 142, 6, edgeH, bankCol);
    spr.drawFastHLine(x, 142 + edgeH, 6, 0x0841);
  }

  for (int x = 0; x < 64; x++) {
    int mH = 12 - (x / 7) + ((x * 3) % 3);
    spr.drawFastVLine(x, 146, mH, bankCol);
    spr.drawPixel(x, 146 + mH, 0x0841);
  }
  drawPixelTree(16, 150, leaf1, leaf2);
  drawPixelRock(34, 154, 14, 6, season == 0);
  drawPixelGrassTuft(26, 155, season);
  spr.drawFastVLine(54, 138, 12, 0x1544); spr.fillRect(53, 136, 3, 5, 0x7A21);
  spr.drawFastVLine(58, 140, 10, 0x1544); spr.fillRect(57, 138, 3, 5, 0x7A21);

  int wingF = (ms / 220) % 2;
  if (dayPhase == 1 || dayPhase == 2) {
    uint32_t tg = ms % 9200;
    if (tg < 8500) {
      int gx = 260 - (int)((tg * 290) / 8500);
      drawSprite16(&spr_seagull[wingF][0][0], 12, 7, gx, 38, 2, true);
      drawSprite16(&spr_seagull[1 - wingF][0][0], 12, 7, gx + 28, 48, 2, true);
    }
  }

  if (dayPhase == 1) {
    drawSprite16(&spr_heron[0][0], 14, 21, 42, 130, 2, false);
    uint32_t jt = ms % 3600;
    if (jt < 1100) {
      int fy = 180 - (int)(sinf((jt / 1100.0f) * 3.14159f) * 20);
      drawSprite16(&spr_fish_jump[0][0], 10, 6, 132, fy, 2, false);
    }
  } else if (dayPhase == 2) {
    uint32_t ts = ms % 12800;
    if (ts < 12000) drawSprite16(&spr_sailboat[0][0], 22, 21, -30 + (int)((ts * 300) / 12000), 156, 2, false);
  } else if (dayPhase == 3) {
    int bx = 116 + (int)(sinf(ms / 1800.0f) * 8);
    drawSprite16(&spr_fisher_boat[0][0], 24, 14, bx, 172, 2, false);
    // Вечерняя рыбка периодически выпрыгивает возле удочки рыбака
    uint32_t jt = ms % 4200;
    if (jt < 1100) {
      int fy = 178 - (int)(sinf((jt / 1100.0f) * 3.14159f) * 16);
      drawSprite16(&spr_fish_jump[0][0], 10, 6, bx + 26, fy, 2, true);
    }
  } else {
    for (int dy = -10; dy <= 10; dy++) {
      int w = (int)sqrtf(100 - dy * dy);
      spr.drawFastHLine(196 - w, 30 + dy, w * 2, 0xFFF0);
    }
    int nx = 118 + (int)(sinf(ms / 2400.0f) * 14);
    spr.fillRect(nx - 18, 182, 32, 6, 0x136D);
    drawSprite16(&spr_nessie[0][0], 24, 14, nx, 168, 2, false);
  }
}

// =========================================================================
// БИОМ 6: ПУСТЫНЯ — СПРАЙТЫ 16-BIT (ВЕРБЛЮД, ФЕНЕК, ГЕККОН, ПАЛЬМА)
// =========================================================================
const uint8_t spr_camel_walk[2][19][22] PROGMEM = {
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,9,9,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,1,9,9,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,5,9,1,0,0},
    {0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,1,9,9,1,0,0,0},{0,0,0,0,0,0,1,5,5,5,5,5,1,0,0,1,9,9,1,0,0,0},
    {0,0,0,0,0,1,9,9,9,9,9,9,9,1,1,9,9,9,1,0,0,0},{0,0,0,0,1,9,9,5,9,9,9,5,9,9,9,9,9,1,0,0,0,0},
    {0,0,0,1,9,9,9,5,9,9,9,5,9,9,9,9,1,0,0,0,0,0},{0,0,1,9,9,9,9,9,9,9,9,9,9,9,9,1,0,0,0,0,0,0},
    {0,1,8,1,9,9,1,1,1,1,1,1,1,9,9,1,0,0,0,0,0,0},{0,1,8,1,9,9,1,0,0,0,0,0,1,9,9,1,0,0,0,0,0,0},
    {0,0,0,0,1,9,1,0,0,0,0,0,1,9,1,0,0,0,0,0,0,0},{0,0,0,0,1,9,1,0,0,0,0,0,1,9,1,0,0,0,0,0,0,0},
    {0,0,0,0,1,9,1,0,0,0,0,0,1,9,1,0,0,0,0,0,0,0},{0,0,0,0,1,9,1,0,0,0,0,0,1,9,1,0,0,0,0,0,0,0},
    {0,0,0,0,1,8,1,0,0,0,0,0,1,8,1,0,0,0,0,0,0,0},{0,0,0,1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,9,9,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,1,9,9,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,5,9,1,0,0},
    {0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,1,9,9,1,0,0,0},{0,0,0,0,0,0,1,5,5,5,5,5,1,0,0,1,9,9,1,0,0,0},
    {0,0,0,0,0,1,9,9,9,9,9,9,9,1,1,9,9,9,1,0,0,0},{0,0,0,0,1,9,9,5,9,9,9,5,9,9,9,9,9,1,0,0,0,0},
    {0,0,0,1,9,9,9,5,9,9,9,5,9,9,9,9,1,0,0,0,0,0},{0,0,1,9,9,9,9,9,9,9,9,9,9,9,9,1,0,0,0,0,0,0},
    {0,1,8,1,9,9,1,1,1,1,1,1,1,9,9,1,0,0,0,0,0,0},{0,1,8,1,9,9,1,0,0,0,0,0,1,9,9,1,0,0,0,0,0,0},
    {0,0,0,1,9,1,0,0,0,0,0,0,0,1,9,1,0,0,0,0,0,0},{0,0,1,9,1,0,0,0,0,0,0,0,0,0,1,9,1,0,0,0,0,0},
    {0,0,1,9,1,0,0,0,0,0,0,0,0,0,1,9,1,0,0,0,0,0},{0,0,1,8,1,0,0,0,0,0,0,0,0,0,1,8,1,0,0,0,0,0},
    {0,1,1,1,1,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_camel_lie[12][22] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,9,9,1,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,1,9,9,1,0},{0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,1,9,5,9,1,0,0},
  {0,0,0,0,0,0,1,5,5,5,5,5,1,0,0,1,9,9,1,0,0,0},{0,0,0,0,0,1,9,9,9,9,9,9,9,1,1,9,9,9,1,0,0,0},
  {0,0,0,1,1,9,9,5,9,9,9,5,9,9,9,9,9,1,0,0,0,0},{0,0,1,9,9,9,9,9,9,9,9,9,9,9,9,9,1,0,0,0,0,0},
  {0,1,9,9,9,9,9,9,9,9,9,9,9,9,9,9,1,0,0,0,0,0},{1,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,1,0,0,0,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_fennec[11][16] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0},{0,0,0,0,0,0,0,0,1,7,7,1,1,7,7,1},
  {0,0,0,0,0,0,0,0,1,7,7,7,7,7,7,1},{0,0,1,1,1,1,0,0,1,7,7,1,7,7,7,1},
  {0,1,2,2,7,7,1,1,7,7,7,7,7,7,1,0},{1,2,2,7,7,7,7,7,7,7,7,7,7,1,0,0},
  {0,1,1,1,7,7,7,7,7,7,7,7,7,1,0,0},{0,0,0,0,1,7,7,7,7,7,7,7,1,0,0,0},
  {0,0,0,0,1,7,7,1,0,1,7,7,1,0,0,0},{0,0,0,0,1,1,1,1,0,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_gecko[6][16] PROGMEM = {
  {0,0,0,0,0,0,1,1,1,1,1,1,1,1,0,0},{1,1,0,0,0,1,9,6,9,6,9,9,1,9,1,0},
  {0,1,1,1,1,9,9,9,9,9,9,9,9,9,1,0},{0,0,1,1,1,1,1,1,1,1,1,1,1,1,0,0},
  {0,0,0,0,1,9,1,0,0,0,1,9,1,0,0,0},{0,0,0,0,1,1,1,0,0,0,1,1,1,0,0,0}
};

const uint8_t spr_carpet[9][22] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,7},{0,0,0,0,0,0,0,1,1,1,1,1,15,15,7,15,15,15,15,15,1,0},
  {0,0,1,1,1,1,1,15,15,15,15,15,15,15,15,15,15,1,1,1,7,0},{7,1,11,11,7,11,11,11,11,11,11,11,1,1,1,1,1,0,0,0,0,0},
  {0,1,11,11,11,11,11,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0},{7,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// Настоящая 16-bit финиковая пальма 18x22 с изогнутым кольчатым стволом, гроздьями фиников и раскидистой кроной
const uint8_t spr_palm[22][18] PROGMEM = {
  {0,0,0,0,1,1,1,0,0,0,0,1,1,1,0,0,0,0},
  {0,0,1,1,12,12,12,1,1,1,1,12,12,12,1,1,0,0},
  {0,1,12,12,13,12,12,12,1,12,12,12,13,12,12,1,0,0},
  {1,12,13,1,1,12,12,12,12,12,12,12,1,1,13,12,1,0},
  {1,12,1,0,0,1,12,13,12,13,12,1,0,0,1,12,1,0},
  {0,1,0,1,1,12,12,1,6,6,1,12,12,1,1,0,1,0},
  {0,0,1,12,12,13,1,6,5,6,6,1,13,12,12,1,0,0},
  {0,1,12,12,1,1,0,1,8,8,1,0,1,1,12,12,1,0},
  {0,1,13,1,0,0,0,1,9,8,1,0,0,0,1,13,1,0},
  {0,0,1,0,0,0,1,8,8,1,0,0,0,0,0,1,0,0},
  {0,0,0,0,0,0,1,9,8,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,1,8,8,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,1,9,8,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,1,8,8,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,1,9,8,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,1,8,8,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,1,9,8,1,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,1,8,8,1,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,1,9,8,1,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,1,8,9,8,8,1,0,0,0,0,0,0,0,0,0,0},
  {0,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawDesertCactusSmall(int x, int y, uint16_t col) {
  spr.fillRect(x - 4, y - 10, 8, 10, col); spr.drawRect(x - 4, y - 10, 8, 10, 0x0841);
  spr.fillRect(x - 8, y - 14, 5, 6, col);  spr.drawRect(x - 8, y - 14, 5, 6, 0x0841);
  spr.fillRect(x + 3, y - 13, 5, 5, col);  spr.drawRect(x + 3, y - 13, 5, 5, 0x0841);
  spr.drawPixel(x - 6, y - 16, 0xFFE0);
  spr.drawPixel(x, y - 6, 0xFFFF);
}

void drawDesertThorn(int x, int y) {
  spr.drawLine(x, y, x - 5, y - 6, 0x7A21);
  spr.drawLine(x, y, x + 5, y - 6, 0x7A21);
  spr.drawLine(x, y, x - 2, y - 8, 0x9B26);
  spr.drawLine(x, y, x + 2, y - 7, 0x9B26);
}

void drawBiome6_Desert(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season);

  uint16_t pyrL = isNight ? 0x39A3 : 0xE5A5;
  uint16_t pyrD = isNight ? 0x2123 : 0xB3E2;
  drawPixelMountain(62, 94, 66, 136, pyrL, pyrD, pyrL);
  drawPixelMountain(98, 108, 46, 136, pyrL, pyrD, pyrL);

  uint16_t sandLight = isNight ? 0x39C5 : (season == 0) ? 0xEF37 : (season == 3) ? 0xE5A5 : 0xFE68;
  uint16_t sandShade = isNight ? 0x2123 : (season == 0) ? 0xBD53 : (season == 3) ? 0xB3E2 : 0xD4C4;
  spr.fillRect(0, 134, 240, 106, sandLight);
  for (int x = 0; x < 240; x++) {
    int y1 = 136 + (int)(sinf(x / 34.0f) * 7);
    spr.drawFastVLine(x, y1, 240 - y1, sandShade);
    int y2 = 158 + (int)(cosf(x / 42.0f) * 8);
    spr.drawFastVLine(x, y2, 240 - y2, sandLight);
    int y3 = 196 + (int)(sinf(x / 38.0f + 1.2f) * 7);
    spr.drawFastVLine(x, y3, 240 - y3, sandShade);
  }

  uint16_t palmCol = (season == 0) ? 0x4C68 : (season == 1) ? 0x4EC7 : (season == 2) ? 0x2545 : 0x9B82;
  spr.fillRect(16, 134, 6, 30, palmCol); spr.drawRect(16, 134, 6, 30, 0x0841);
  spr.fillRect(10, 144, 6, 4, palmCol); spr.fillRect(10, 137, 4, 8, palmCol);
  spr.fillRect(22, 148, 6, 4, palmCol); spr.fillRect(25, 140, 4, 9, palmCol);
  drawDesertCactusSmall(44, 152, palmCol);
  drawDesertCactusSmall(88, 232, palmCol);
  drawDesertThorn(32, 224);
  drawDesertThorn(118, 154);
  drawDesertThorn(226, 226);
  drawPixelRock(64, 228, 10, 5, false);
  drawPixelRock(132, 234, 12, 5, false);

  // Оазис смещён выше и правее (y = 154..172), чтобы нижняя песчаная тропа (y = 196..220) была 100% сухой!
  uint16_t oazCol = isNight ? 0x0969 : 0x1D9B;
  for (int dy = -9; dy <= 9; dy++) {
    int w = (int)(sqrtf(81 - dy * dy) * 3.8f) + ((dy * 5) % 3);
    spr.drawFastHLine(192 - w, 163 + dy, w * 2, oazCol);
    spr.drawPixel(192 - w, 163 + dy, 0x0841);
    spr.drawPixel(192 + w, 163 + dy, 0x0841);
  }
  // Настоящие 16-bit финиковые пальмы у оазиса
  drawSprite16(&spr_palm[0][0], 18, 22, 164, 142, 2, false, 12, palmCol);
  drawSprite16(&spr_palm[0][0], 18, 22, 218, 144, 2, true, 12, palmCol);
  spr.drawFastVLine(158, 156, 8, 0x1544); spr.fillRect(157, 154, 3, 4, 0x7A21);

  // Животные движутся строго по нижней песчаной тропе (y = 196..218), не заходя на воду оазиса!
  int stepF = (ms / 240) % 2;
  if (dayPhase == 1) {
    uint32_t tf = ms % 9000;
    if (tf < 7500) drawSprite16(&spr_fennec[0][0], 16, 11, -20 + (int)((tf * 280) / 7500), 196, 2, false);
    uint32_t tg = (ms + 2500) % 8500;
    if (tg < 7000) drawSprite16(&spr_gecko[0][0], 16, 6, 260 - (int)((tg * 280) / 7000), 218, 2, true);
  } else if (dayPhase == 2) {
    uint32_t tc = ms % 14000;
    if (tc < 12000) {
      int cx = -30 + (int)((tc * 340) / 12000);
      drawSprite16(&spr_camel_walk[stepF][0][0], 22, 19, cx, 198, 2, false);
      drawSprite16(&spr_camel_walk[1 - stepF][0][0], 22, 19, cx - 52, 204, 2, false);
    }
  } else if (dayPhase == 3) {
    drawPixelRoof(34, 196, 64, 32, 0xD465, false);
    spr.fillRect(60, 180, 12, 16, 0x4182);
    drawPixelFireplaceFire(108, 186, ms);
    drawSprite16(&spr_camel_lie[0][0], 22, 12, 140, 194, 2, true);
  } else {
    uint32_t tk = ms % 11000;
    if (tk < 9000) {
      int kx = -30 + (int)((tk * 300) / 9000);
      int ky = 68 + (int)(sinf(ms / 600.0f) * 6);
      drawSprite16(&spr_carpet[0][0], 22, 9, kx, ky, 2, false);
    }
  }
}

// =========================================================================
// БИОМ 7: МАЯК — СПРАЙТЫ 16-BIT (СУХОГРУЗ, ДЕЛЬФИН, ЧАЙКА, ЛОДКА)
// =========================================================================
const uint8_t spr_ship[11][26] PROGMEM = {
  {0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,1,2,2,2,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,1,2,5,5,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,1,2,10,1,10,2,2,2,2,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0},
  {0,1,1,2,2,2,2,2,2,2,2,1,5,5,5,1,11,11,11,1,1,1,1,1,1,0},{1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,1,0},
  {1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,1,0,0},{0,1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_dolphin[10][18] PROGMEM = {
  {0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0},{0,0,0,0,0,1,1,10,10,10,1,1,0,0,0,0,0,0},
  {0,0,0,1,1,10,10,10,10,10,10,10,1,1,0,0,0,0},{1,1,1,10,10,10,10,10,10,10,10,1,2,10,1,1,1,0},
  {0,1,10,10,10,2,2,2,2,2,2,10,10,10,10,10,10,1},{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_seagull[2][7][12] PROGMEM = {
  {
    {0,1,1,0,0,0,0,0,0,1,1,0},{1,2,2,1,0,0,0,0,1,2,2,1},{0,1,2,2,1,1,1,1,2,2,1,0},
    {0,0,1,2,2,2,2,2,2,1,6,0},{0,0,0,1,1,1,1,1,1,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,1,1,1,1,0,0,0,0},{0,0,0,1,2,2,2,2,1,0,6,0},
    {0,1,1,2,2,2,2,2,2,1,1,0},{1,2,2,1,0,0,0,0,1,2,2,1},{0,1,1,0,0,0,0,0,0,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

void drawBiome7_Lighthouse(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool beamOn = (isNight || dayPhase == 3 || isRain);
  drawPostcardSky(dayPhase, isRain, season);

  uint16_t seaCol = isNight ? 0x0969 : (season == 0) ? 0x1B94 : (season == 1) ? 0x1D5B : (season == 2) ? 0x1C7B : 0x2B53;
  spr.fillRect(0, 136, 240, 104, seaCol);
  for (int y = 144; y < 235; y += 12) spr.drawFastHLine(10 + (y % 28), y, 44, isNight ? 0x1A6E : 0x6E9C);

  if (dayPhase == 2) {
    uint32_t ts = ms % 12600;
    if (ts < 12000) drawSprite16(&spr_ship[0][0], 26, 11, -35 + (int)((ts * 310) / 12000), 127, 2, false);
  }

  // Ступенчатый скалистый утёс справа с трещинами и камнями с пеной прибоя
  uint16_t grassCol = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2545 : 0xC3C2;
  for (int dy = 0; dy < 44; dy++) {
    int x0 = 152 - (dy * 34) / 44 + ((dy * 5) % 4);
    spr.drawFastHLine(x0, 134 + dy, 240 - x0, 0x528A);
    spr.drawPixel(x0, 134 + dy, 0x0841);
  }
  spr.drawLine(162, 144, 152, 162, 0x0841);
  spr.drawLine(184, 148, 176, 170, 0x0841);
  spr.fillRect(148, 130, 92, 6, grassCol); spr.drawRect(148, 130, 92, 6, 0x0841);
  drawPixelRock(114, 182, 16, 7, season == 0);
  spr.drawFastHLine(104, 183, 24, 0xFFFF);
  drawPixelGrassTuft(156, 130, season);
  drawPixelGrassTuft(196, 130, season);

  // Деревянный пирс с причальными тумбами и бочкой
  spr.fillRect(72, 158, 66, 5, 0x7A21); spr.drawRect(72, 158, 66, 5, 0x0841);
  spr.drawFastVLine(80, 163, 18, 0x0841); spr.drawFastVLine(104, 163, 18, 0x0841); spr.drawFastVLine(128, 163, 18, 0x0841);
  spr.fillRect(92, 153, 4, 5, 0x39E7);
  spr.fillRect(118, 150, 7, 8, 0x8A22); spr.drawRect(118, 150, 7, 8, 0x0841);

  // Домик смотрителя маяка
  spr.fillRect(146, 104, 42, 26, 0xDEFB); spr.drawRect(146, 104, 42, 26, 0x0841);
  drawPixelRoof(142, 104, 50, 16, (season == 0) ? 0xFFFF : 0xB800, season == 0);
  spr.fillRect(152, 111, 9, 9, beamOn ? 0xFFE0 : 0x3A6E); spr.drawRect(152, 111, 9, 9, 0x0841);
  spr.fillRect(172, 114, 8, 16, 0x6283);
  drawPixelBush(138, 130, grassCol, season == 0, 0xFFE0);
  for (int fx = 122; fx <= 144; fx += 5) spr.drawFastVLine(fx, 124, 6, 0xFFFF);

  // Полосатый маяк (луч рисуется до крыши фонаря, чтобы не перекрывать купол)
  int mx = 212;
  for (int s = 0; s < 5; s++) {
    int sy = 64 + s * 13, sw = 14 + s * 2;
    spr.fillRect(mx - sw / 2, sy, sw, 13, (s % 2 == 0) ? 0xE041 : 0xFFFF);
    spr.drawRect(mx - sw / 2, sy, sw, 13, 0x0841);
  }
  spr.fillRect(mx - 10, 60, 20, 4, 0x0841);
  spr.fillRect(mx - 6, 48, 12, 12, beamOn ? 0xFFE0 : 0x8DFD); spr.drawRect(mx - 6, 48, 12, 12, 0x0841);

  if (beamOn) {
    float ang = sinf(ms / 1500.0f) * 0.45f;
    int bx2 = 10, by2 = 75 + (int)(ang * 90);
    spr.drawLine(mx - 6, 54, bx2, by2 - 12, 0xFFE0);
    spr.drawLine(mx - 6, 54, bx2, by2 + 12, 0xFFE0);
    spr.drawLine(mx - 6, 54, bx2, by2, 0xFFF0);
  }
  drawPixelRoof(mx - 8, 48, 16, 10, (season == 0) ? 0xFFFF : 0xE041, season == 0);

  // Живые сюжеты по времени суток без пустых пауз
  int wingF = (ms / 220) % 2;
  int walkF = (ms / 240) % 2;
  if (dayPhase == 1) {
    // Утро: рыбак выходит из двери домика, идёт к краю пирса и рыбачит + чайка
    uint32_t tf = ms % 18000;
    int fx = 78, fy = 142, ff = 0;
    if (tf < 4000) {
      float k = tf / 4000.0f;
      fx = 172 - (int)(k * 94);
      fy = 116 + (int)(k * 26);
      ff = walkF;
    }
    drawSprite16(&spr_person[ff][0][0], 12, 18, fx, fy, 2, true);
    if (tf >= 4000) {
      spr.drawLine(70, 146, 50, 136, 0x7A21);
      spr.drawFastVLine(50, 136, 28, 0xFFFF);
    }
    uint32_t tg = ms % 8200;
    if (tg < 7500) drawSprite16(&spr_seagull[wingF][0][0], 12, 7, 255 - (int)((tg * 280) / 7500), 48, 2, true);
  } else if (dayPhase == 2) {
    // День: на горизонте сухогруз, на пирсе рыбак ловит рыбу, в небе летят 2 чайки
    drawSprite16(&spr_person[0][0][0], 12, 18, 78, 142, 2, true);
    spr.drawLine(70, 146, 50, 136, 0x7A21);
    spr.drawFastVLine(50, 136, 28, 0xFFFF);

    uint32_t tg = ms % 8600;
    if (tg < 8000) {
      int gx = -20 + (int)((tg * 280) / 8000);
      drawSprite16(&spr_seagull[wingF][0][0], 12, 7, gx, 42, 2, false);
      drawSprite16(&spr_seagull[1 - wingF][0][0], 12, 7, gx - 26, 54, 2, false);
    }
  } else if (dayPhase == 3) {
    // Вечер: дельфин проплывает дугой по волнам, а чайка летит к берегу
    uint32_t dt = ms % 8000;
    if (dt < 7500) {
      int dx = 260 - (int)((dt * 290) / 7500);
      int wave = (int)(sinf((dt / 7500.0f) * 12.566f) * 14);
      if (wave > 0) drawSprite16(&spr_dolphin[0][0], 18, 10, dx, 188 - wave, 2, true);
    }
    uint32_t tg = (ms + 2500) % 8500;
    if (tg < 7800) drawSprite16(&spr_seagull[wingF][0][0], 12, 7, -18 + (int)((tg * 270) / 7800), 50, 2, false);
  } else {
    // Ночь: рыбацкая лодка с фонариком проплывает слева направо сквозь весь экран
    uint32_t tl = ms % 12600;
    if (tl < 12000) {
      int lx = -30 + (int)((tl * 300) / 12000);
      drawSprite16(&spr_fisher_boat[0][0], 24, 14, lx, 188, 2, false);
      spr.fillRect(lx + 16, 186, 5, 5, 0xFFE0);
    }
  }
}



// =========================================================================
// БИОМ 8: ДЕРЕВНЯ — СПРАЙТЫ 16-BIT (КОРОВА, ПЁС, НЛО С ПРИШЕЛЬЦЕМ)
// =========================================================================
const uint8_t spr_cow[14][22] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,1,2,2,1},
  {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,2,1,2,2,2,2,1},{0,0,1,2,2,4,4,4,2,2,2,4,4,2,2,2,2,2,2,14,14,1},
  {0,1,2,2,4,4,4,4,2,2,4,4,4,4,2,2,2,2,2,14,1,1},{1,8,2,2,2,4,4,2,2,2,2,4,4,2,2,2,2,1,1,1,0,0},
  {1,8,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0,0,0},{0,1,2,2,2,2,2,2,14,14,14,2,2,2,2,1,0,0,0,0,0,0},
  {0,0,1,2,2,1,1,1,14,14,14,1,1,2,2,1,0,0,0,0,0,0},{0,0,1,2,2,1,0,0,1,1,1,0,0,1,2,2,1,0,0,0,0,0},
  {0,0,1,2,2,1,0,0,0,0,0,0,0,1,2,2,1,0,0,0,0,0},{0,0,1,4,4,1,0,0,0,0,0,0,0,1,4,4,1,0,0,0,0,0},
  {0,0,1,1,1,1,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// Спящая на сене у сарая пятнистая корова 22x10
const uint8_t spr_cow_sleep[10][22] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,1,2,2,1},
  {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,1},{0,0,1,2,2,4,4,4,2,2,2,4,4,2,2,2,1,2,2,14,14,1},
  {0,1,2,2,4,4,4,4,2,2,4,4,4,4,2,2,2,2,2,14,1,1},{1,8,2,2,2,4,4,2,2,2,2,4,4,2,2,2,2,1,1,1,0,0},
  {1,8,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0,0,0},{0,1,2,2,2,2,2,2,14,14,14,2,2,2,2,1,0,0,0,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_dog[2][11][16] PROGMEM = {
  {
    {0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1},{0,0,0,0,0,0,0,0,0,1,8,8,1,1,8,1},
    {0,0,0,0,0,0,0,0,0,1,8,1,8,8,8,1},{0,1,1,0,0,0,0,0,0,1,8,8,8,8,1,1},
    {1,8,1,1,1,1,1,1,1,8,8,8,8,8,1,0},{0,1,8,8,8,8,8,8,8,8,8,8,8,1,0,0},
    {0,0,1,8,8,8,8,8,8,8,8,8,1,0,0,0},{0,0,1,8,1,1,1,1,1,1,8,8,1,0,0,0},
    {0,0,1,8,1,0,0,0,0,1,8,1,0,0,0,0},{0,0,1,1,1,0,0,0,0,1,1,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1},{0,0,0,0,0,0,0,0,0,1,8,8,1,1,8,1},
    {0,0,0,0,0,0,0,0,0,1,8,1,8,8,8,1},{1,1,0,0,0,0,0,0,0,1,8,8,5,5,1,1},
    {1,8,1,1,1,1,1,1,1,8,8,8,8,8,1,0},{0,1,8,8,8,8,8,8,8,8,8,8,8,1,0,0},
    {0,0,1,8,8,8,8,8,8,8,8,8,1,0,0,0},{0,1,8,1,1,1,1,1,1,0,1,8,1,0,0,0},
    {1,8,1,0,0,0,0,0,0,0,0,1,8,1,0,0},{1,1,1,0,0,0,0,0,0,0,0,1,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_ufo_alien[16][24] PROGMEM = {
  {0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,1,1,10,10,2,2,10,10,10,10,1,1,0,0,0,0,0,0},
  {0,0,0,0,0,1,10,2,10,10,10,10,10,10,10,10,10,10,1,0,0,0,0,0},{0,0,0,0,1,10,2,10,10,12,12,12,12,12,12,10,10,10,10,1,0,0,0,0},
  {0,0,0,0,1,10,10,10,12,12,1,12,12,1,12,12,10,10,10,1,0,0,0,0},{0,0,0,0,1,10,10,10,12,12,12,12,12,12,12,12,10,10,10,1,0,0,0,0},
  {0,0,0,1,6,6,6,6,6,12,12,12,12,12,12,6,6,6,6,6,1,0,0,0},{0,0,1,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,1,0,0},
  {0,1,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,1,0},{1,11,11,5,5,11,11,11,5,5,11,11,11,11,5,5,11,11,11,5,5,11,11,1},
  {1,4,11,5,5,11,11,11,5,5,11,11,11,11,5,5,11,11,11,5,5,11,4,1},{0,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,1,0},
  {0,0,1,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,1,1,0,0},{0,0,0,0,1,1,1,6,6,1,1,1,1,1,1,6,6,1,1,1,0,0,0,0},
  {0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawUfoAlien(int cx, int cy, int scale, uint32_t ms) {
  bool blink = ((ms / 240) % 2) == 0;
  drawSprite16(&spr_ufo_alien[0][0], 24, 16, cx, cy, scale, false, 5, blink ? 0xE041 : 0xFFE0);
}

void drawBiome8_Village(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0), lampsOn = (isNight || dayPhase == 3 || isRain);
  drawPostcardSky(dayPhase, isRain, season);

  // 1. Красная силосная башня и амбар слева с попиксельной крышей
  uint16_t roofCol = (season == 0) ? 0xFFFF : 0x5183;
  spr.fillRect(10, 68, 22, 76, 0xC882); spr.drawRect(10, 68, 22, 76, 0x0841);
  drawPixelRoof(10, 68, 22, 10, (season == 0) ? 0xFFFF : 0x9CF3, season == 0);
  for (int y = 78; y < 140; y += 14) spr.drawFastHLine(10, y, 22, 0x0841);

  spr.fillRect(28, 92, 54, 52, 0xD000); spr.drawRect(28, 92, 54, 52, 0x0841);
  drawPixelRoof(24, 92, 62, 26, (season == 0) ? 0xFFFF : 0x8000, season == 0);
  spr.fillRect(45, 114, 20, 30, 0x7000); spr.drawRect(45, 114, 20, 30, 0xFFFF);
  spr.drawLine(45, 114, 65, 144, 0xFFFF); spr.drawLine(65, 114, 45, 144, 0xFFFF);
  for (int w = 0; w < 3; w++) {
    spr.fillRect(36 + w * 14, 98, 8, 8, lampsOn ? 0xFFE0 : 0xFFFF);
    spr.drawRect(36 + w * 14, 98, 8, 8, 0x0841);
  }
  drawPixelHaystack(92, 144, season == 0);

  // 2. Каменная ветряная мельница по центру
  for (int dy = 0; dy < 68; dy++) {
    int hw = 8 + (dy * 7) / 68;
    spr.drawFastHLine(119 - hw, 76 + dy, hw * 2, 0x9CF3);
    spr.drawPixel(119 - hw, 76 + dy, 0x0841);
    spr.drawPixel(119 + hw, 76 + dy, 0x0841);
  }
  drawPixelRoof(110, 76, 18, 9, roofCol, season == 0);
  spr.fillRect(114, 124, 10, 20, 0x18E3);
  float ang = ms / 900.0f;
  for (int b = 0; b < 4; b++) {
    float a = ang + b * 1.5708f;
    int bx = 119 + (int)(cosf(a) * 32), by = 78 + (int)(sinf(a) * 32);
    spr.drawLine(119, 78, bx, by, 0x0841);
    spr.drawLine(119 + 1, 78, bx + 1, by, 0x8A22);
  }

  // 3. Деревянный домик справа, подсолнухи и грядки огорода
  spr.fillRect(160, 106, 56, 38, 0x9B26); spr.drawRect(160, 106, 56, 38, 0x0841);
  spr.fillRect(198, 84, 7, 16, 0x632C);
  drawPixelRoof(154, 106, 68, 20, (season == 0) ? 0xFFFF : 0x6283, season == 0);
  spr.fillRect(168, 120, 10, 24, 0x41A1);
  spr.fillRect(184, 116, 10, 10, lampsOn ? 0xFFE0 : 0x3A6E); spr.drawRect(184, 116, 10, 10, 0x0841);
  spr.fillRect(199, 116, 10, 10, lampsOn ? 0xFFE0 : 0x3A6E); spr.drawRect(199, 116, 10, 10, 0x0841);

  uint16_t t1 = (season == 0) ? 0xFFFF : (season == 1) ? 0x6F2A : (season == 2) ? 0x2545 : 0xE3C2;
  uint16_t t2 = (season == 0) ? 0xCE7F : (season == 1) ? 0x4EC7 : (season == 2) ? 0x1C84 : 0xB382;
  drawPixelTree(228, 144, t1, t2);
  drawPixelBush(6, 144, t1, season == 0, 0xFFE0);

  // Луг, грядки огорода с ботвой, подсолнухами и тыквами + срез земли внизу
  uint16_t grassCol = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2D85 : 0xC3C2;
  spr.fillRect(0, 144, 240, 22, grassCol);
  spr.drawFastHLine(0, 144, 240, 0x0841);

  spr.fillRect(12, 148, 70, 14, 0x5A23); spr.drawRect(12, 148, 70, 14, 0x0841);
  for (int gx = 18; gx <= 74; gx += 14) {
    if (season == 0) {
      spr.fillRect(gx - 2, 147, 8, 3, 0xFFFF);
    } else {
      spr.drawFastVLine(gx, 143, 6, 0x1544);
      spr.drawFastVLine(gx - 2, 145, 4, 0x2EE6);
      spr.drawFastVLine(gx + 2, 145, 4, 0x2EE6);
      if (season == 2 || season == 3) {
        spr.fillRect(gx + 3, 155, 6, 5, 0xFD20); spr.drawRect(gx + 3, 155, 6, 5, 0x0841);
      }
    }
  }
  if (season == 1 || season == 2 || season == 3) {
    for (int sx = 216; sx <= 232; sx += 8) {
      spr.drawFastVLine(sx, 132, 12, 0x1544);
      spr.fillRect(sx - 2, 128, 5, 5, 0xFFE0); spr.drawPixel(sx, 130, 0x5A23);
    }
  }
  for (int gx = 96; gx < 234; gx += 26) drawPixelGrassTuft(gx, 162, season);

  spr.fillRect(0, 166, 240, 74, 0x6A22);
  for (int i = 0; i < 36; i++) spr.fillRect((i * 37) % 234, 172 + (i * 19) % 62, 5, 4, 0x528A);

  // Крупная контрастная собачья будка на переднем плане (x = 128..154, y = 136..160)
  spr.fillRect(128, 136, 26, 24, 0xB307); spr.drawRect(128, 136, 26, 24, 0x0841);
  spr.drawFastVLine(134, 137, 22, 0x7A21);
  spr.drawFastVLine(148, 137, 22, 0x7A21);
  drawPixelRoof(125, 136, 32, 10, (season == 0) ? 0xFFFF : 0xD000, season == 0);
  // Тёмный лаз будки
  spr.fillRect(135, 144, 12, 15, 0x1082); spr.drawRect(135, 144, 12, 15, 0x0841);

  // 4 живых сценария по времени суток
  int stepF = (ms / 200) % 2;
  if (dayPhase == 1) {
    // УТРО: животные мирно гуляют во дворе
    int dogX = 104 + (int)(sinf(ms / 1800.0f) * 24);
    drawSprite16(&spr_dog[stepF][0][0], 16, 11, dogX, 180, 2, cosf(ms / 1800.0f) < 0);
    drawSprite16(&spr_cow[0][0], 22, 14, 182, 178, 2, true);
  } else if (dayPhase == 2) {
    // ДЕНЬ: похищение коровы НЛО под лай собаки (без пустой паузы в конце)
    uint32_t tc = ms % 10500;
    int cowX = 182, cowY = 178;
    bool cowVisible = true;
    int ufoX = -40, ufoY = 54;
    bool beam = false;
    bool dogBark = false;

    if (tc < 1800) {
      // Корова пасётся на дворе
    } else if (tc < 3800) {
      float k = (tc - 1800) / 2000.0f;
      ufoX = -30 + (int)(k * (cowX + 30));
      dogBark = true;
    } else if (tc < 7300) {
      ufoX = cowX; beam = true; dogBark = true;
      float k = (tc - 3800) / 3500.0f;
      cowY = 178 - (int)(k * 108);
      if (cowY < 76) cowVisible = false;
    } else {
      float k = (tc - 7300) / 3200.0f;
      ufoX = cowX + (int)(k * 110);
      cowVisible = false; dogBark = true;
    }

    int dogX = dogBark ? (134 + (int)(sinf(ms / 120.0f) * 4)) : 112;
    int dogJump = dogBark ? abs((int)(sinf(ms / 110.0f) * 5)) : 0;
    drawSprite16(&spr_dog[dogBark ? stepF : 0][0][0], 16, 11, dogX, 180 - dogJump, 2, false);
    if (dogBark && ((ms / 180) % 2 == 0)) {
      spr.drawLine(dogX + 18, 168 - dogJump, dogX + 24, 164 - dogJump, 0xFFFF);
      spr.drawLine(dogX + 19, 173 - dogJump, dogX + 25, 173 - dogJump, 0xFFE0);
    }
    if (beam) {
      for (int dy = 0; dy < 118; dy += 2) spr.drawFastHLine(ufoX - 4 - dy / 6, ufoY + 12 + dy, 8 + dy / 3, 0x2EE6);
    }
    if (cowVisible) drawSprite16(&spr_cow[0][0], 22, 14, cowX, cowY, 2, true);
    if (ufoX > -35 && ufoX < 280) drawUfoAlien(ufoX, ufoY + (int)(sinf(ms / 300.0f) * 3), 2, ms);
  } else if (dayPhase == 3) {
    // ВЕЧЕР: прилетает НЛО, выгружает корову и улетает, а пёс бегает навстречу
    uint32_t te = ms % 10500;
    int cowX = 182, cowY = 72;
    bool cowVisible = false;
    int ufoX = -40, ufoY = 54;
    bool beam = false;

    if (te < 2400) {
      float k = te / 2400.0f;
      ufoX = 270 - (int)(k * (270 - cowX));
    } else if (te < 6000) {
      ufoX = cowX; beam = true; cowVisible = true;
      float k = (te - 2400) / 3600.0f;
      cowY = 74 + (int)(k * 104);
    } else if (te < 8500) {
      float k = (te - 6000) / 2500.0f;
      ufoX = cowX - (int)(k * 220);
      cowVisible = true; cowY = 178;
    } else {
      cowVisible = true; cowY = 178;
    }

    int dogX = 116 + (int)(sinf(ms / 1500.0f) * 16);
    drawSprite16(&spr_dog[stepF][0][0], 16, 11, dogX, 180, 2, cosf(ms / 1500.0f) < 0);
    if (beam) {
      for (int dy = 0; dy < 118; dy += 2) spr.drawFastHLine(ufoX - 4 - dy / 6, ufoY + 12 + dy, 8 + dy / 3, 0x5E7F);
    }
    if (cowVisible) drawSprite16(&spr_cow[0][0], 22, 14, cowX, cowY, 2, true);
    if (ufoX > -35 && ufoX < 280) drawUfoAlien(ufoX, ufoY + (int)(sinf(ms / 300.0f) * 3), 2, ms);
  } else {
    // НОЧЬ: пёс спит в крупной будке (отчётливо видны рыжая мордочка, ушки, закрытые глаза, лапки на пороге и Zzz)
    spr.fillRect(136, 148, 10, 10, 0xFD20); // рыжая голова и спинка пса в проёме
    spr.fillRect(136, 146, 3, 3, 0x7A21);   // левое ушко
    spr.fillRect(143, 146, 3, 3, 0x7A21);   // правое ушко
    spr.drawFastHLine(137, 151, 2, 0x0841); // левый закрытый глаз
    spr.drawFastHLine(142, 151, 2, 0x0841); // правый закрытый глаз
    spr.fillRect(140, 153, 2, 2, 0x0841);   // носик
    spr.fillRect(136, 158, 4, 2, 0xFDE8); spr.drawRect(136, 158, 4, 2, 0x0841); // левая лапка на пороге
    spr.fillRect(142, 158, 4, 2, 0xFDE8); spr.drawRect(142, 158, 4, 2, 0x0841); // правая лапка на пороге

    // Поднимающиеся буквы zZ над крышей будки
    int zOff = (ms / 350) % 8;
    spr.drawFastHLine(148, 124 - zOff, 4, 0x5E7F);
    spr.drawLine(151, 124 - zOff, 148, 127 - zOff, 0x5E7F);
    spr.drawFastHLine(148, 127 - zOff, 4, 0x5E7F);

    drawSprite16(&spr_cow_sleep[0][0], 22, 10, 92, 142, 2, false);
  }
}


// =========================================================================
// БИОМ 9: ЛЕСНАЯ ПОЛЯНА — СПРАЙТЫ 16-BIT (ОЛЕНЁНОК, ЛИСА, ЗАЯЦ, ЁЖИК)
// =========================================================================
const uint8_t spr_deer[16][18] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,1,1,0,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,1,8,8,1,8,8,1,0},
  {0,0,0,0,0,0,0,0,0,0,1,8,8,8,8,8,1,0},{0,0,0,0,0,0,0,0,0,0,1,8,1,8,8,8,1,0},
  {0,0,0,0,0,0,0,0,0,0,1,8,8,8,8,1,0,0},{0,0,1,1,1,1,1,1,1,1,1,8,8,1,1,0,0,0},
  {0,1,8,8,2,8,8,2,8,8,8,8,1,0,0,0,0,0},{1,8,8,8,8,8,2,8,8,8,8,8,1,0,0,0,0,0},
  {1,2,8,8,8,8,8,8,8,8,8,8,1,0,0,0,0,0},{0,1,8,8,8,8,8,8,8,8,8,1,0,0,0,0,0,0},
  {0,0,1,8,1,1,1,1,1,1,8,1,0,0,0,0,0,0},{0,0,1,8,1,0,0,0,0,1,8,1,0,0,0,0,0,0},
  {0,0,1,8,1,0,0,0,0,1,8,1,0,0,0,0,0,0},{0,0,1,4,1,0,0,0,0,1,4,1,0,0,0,0,0,0},
  {0,0,1,1,1,0,0,0,0,1,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_fox_sit[15][14] PROGMEM = {
  {0,1,1,0,0,0,0,0,1,1,0,0,0,0},{1,6,6,1,0,0,0,1,6,6,1,0,0,0},
  {1,6,6,6,1,1,1,6,6,6,1,0,0,0},{1,6,6,6,6,6,6,6,6,6,1,0,0,0},
  {1,6,6,1,6,6,1,6,6,6,1,0,0,0},{1,2,2,6,6,6,6,2,2,1,0,0,0,0},
  {0,1,1,2,2,2,2,1,1,0,0,0,0,0},{0,0,1,2,2,2,2,1,0,0,0,0,0,0},
  {0,1,6,6,2,2,6,6,1,0,0,0,1,1},{1,6,6,6,2,2,6,6,6,1,0,1,6,2},
  {1,6,6,6,2,2,6,6,6,1,1,6,6,2},{1,6,6,6,2,2,6,6,6,6,6,6,2,1},
  {0,1,4,4,1,1,4,4,1,1,1,1,1,0},{0,1,1,1,0,0,1,1,1,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_fox_sleep[8][16] PROGMEM = {
  {0,0,1,1,0,0,1,1,0,0,0,0,0,0,0,0},{0,1,6,6,1,1,6,6,1,1,1,1,1,0,0,0},
  {1,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0},{1,6,1,6,6,1,6,6,6,6,6,6,6,6,1,0},
  {1,2,2,2,2,2,6,6,6,6,6,6,2,2,2,1},{0,1,1,1,1,6,6,6,6,6,6,2,2,2,1,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_bunny[12][11] PROGMEM = {
  {0,0,0,0,1,1,0,1,1,0,0},{0,0,0,0,1,2,1,2,1,0,0},{0,0,0,0,1,2,1,2,1,0,0},
  {0,0,0,0,1,2,2,2,1,0,0},{0,0,0,1,2,2,1,2,14,1,0},{0,1,1,1,2,2,2,2,2,1,0},
  {1,2,2,2,2,2,2,2,1,0,0},{1,2,2,2,2,2,2,2,1,0,0},{0,1,2,2,2,2,2,2,1,0,0},
  {0,0,1,2,2,1,2,2,1,0,0},{0,0,1,1,1,1,1,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_hedgehog[8][12] PROGMEM = {
  {0,0,0,1,1,1,1,1,0,0,0,0},{0,0,1,4,3,4,3,4,1,0,0,0},{0,1,4,3,4,3,4,3,4,1,1,0},
  {1,4,3,4,3,4,3,4,9,9,9,1},{1,4,4,4,4,4,4,4,9,9,1,0},{0,1,1,1,1,1,1,1,1,1,0,0},
  {0,0,1,1,0,0,1,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0}
};

// 16-bit спрайт камыша с початками 6x10
const uint8_t spr_cattail[10][6] PROGMEM = {
  {0,1,1,0,0,0},{1,8,8,1,0,0},{1,8,8,1,1,1},{1,8,8,1,8,8},
  {0,1,1,1,8,8},{0,1,12,1,8,8},{0,1,12,1,1,1},{0,1,12,1,12,1},
  {0,1,12,1,12,1},{0,1,12,1,12,1}
};

// 16-bit спрайт кострища из брёвен 12x6
const uint8_t spr_campfire[6][12] PROGMEM = {
  {0,0,1,1,0,0,0,0,1,1,0,0},{0,1,8,9,1,0,0,1,9,8,1,0},
  {0,0,1,8,8,1,1,8,8,1,0,0},{0,1,8,8,9,8,8,9,8,8,1,0},
  {1,8,9,8,1,1,1,1,8,9,8,1},{0,1,1,1,0,0,0,0,1,1,1,0}
};

void drawBiome9_ForestGlade(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season);

  // Горы и небо на заднем фоне
  uint16_t mLight = isNight ? 0x2967 : 0x6C14;
  uint16_t mDark  = isNight ? 0x18E4 : 0x4A8B;
  uint16_t mSnow  = isNight ? 0x8C7B : 0xFFFF;
  drawPixelMountain(56, 76, 98, 134, mLight, mDark, mSnow);
  drawPixelMountain(184, 72, 104, 134, mLight, mDark, mSnow);
  drawPixelMountain(120, 56, 128, 134, mLight, mDark, mSnow);

  // Палитра смешанного леса
  uint16_t pineCol = (season == 0) ? 0x1544 : 0x1C84;
  uint16_t leaf1   = (season == 0) ? 0xEFDF : (season == 1) ? 0x6F2A : (season == 2) ? 0x2EE6 : 0xE321;
  uint16_t leaf2   = (season == 0) ? 0xCE7F : (season == 1) ? 0xFB38 : (season == 2) ? 0x4EC7 : 0xFFE0;

  // Смешанный лес по бокам и вдоль опушки
  drawPixelPineTree(14, 138, 42, pineCol, season == 0);
  drawPixelTree(36, 138, leaf1, leaf2);
  drawPixelPineTree(60, 136, 36, pineCol, season == 0);
  drawPixelTree(82, 136, leaf1, leaf2);

  drawPixelTree(158, 136, leaf1, leaf2);
  drawPixelPineTree(180, 136, 36, pineCol, season == 0);
  drawPixelTree(204, 138, leaf1, leaf2);
  drawPixelPineTree(226, 138, 42, pineCol, season == 0);

  // Поляна
  uint16_t meadowCol = (season == 0) ? 0xEFDF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2545 : 0xB382;
  spr.fillRect(0, 134, 240, 106, meadowCol);

  // Кусты по бокам и вдоль леса
  drawPixelBush(16, 144, leaf1, season == 0, 0xFFE0);
  drawPixelBush(48, 142, pineCol, season == 0, 0);
  drawPixelBush(76, 140, leaf1, season == 0, 0xFB38);
  drawPixelBush(164, 140, leaf1, season == 0, 0xFFE0);
  drawPixelBush(192, 142, pineCol, season == 0, 0);
  drawPixelBush(224, 144, leaf1, season == 0, 0xFB38);
  drawPixelBush(18, 182, leaf1, season == 0, 0xFFE0);
  drawPixelBush(222, 198, leaf1, season == 0, 0xFB38);

    // Два рельефных лесных камня разного размера, пень, грибы и трава
  drawPixelRock(36, 166, 18, 7, season == 0);
  drawPixelRock(54, 168, 12, 5, season == 0);

  drawPixelStump(28, 196, season == 0);
  if (season != 0) {
    drawPixelMushroom(40, 196, true);
    drawPixelMushroom(48, 198, false);
    drawPixelMushroom(198, 212, true);
  }
  for (int gx = 30; gx <= 214; gx += 28) {
    drawPixelGrassTuft(gx, 222 + (gx % 12), season);
    drawPixelGrassTuft(gx + 10, 152 + (gx % 8), season);
  }

  // Лесное озеро с попиксельным спрайтом камыша
  uint16_t pondC = isNight ? 0x0969 : 0x2C7A;
  for (int dy = -11; dy <= 11; dy++) {
    int w = (int)(sqrtf(121 - dy * dy) * 3.1f) + ((dy * 5) % 4);
    spr.drawFastHLine(184 - w, 162 + dy, w * 2, pondC);
    spr.drawPixel(184 - w, 162 + dy, 0x0841);
    spr.drawPixel(184 + w, 162 + dy, 0x0841);
  }
  spr.drawFastHLine(170, 160, 22, 0x5E7F);
  spr.drawFastHLine(176, 166, 18, 0x5E7F);
  drawSprite16(&spr_cattail[0][0], 6, 10, 216, 154, 2, false);

  // Птички над лесом
  uint32_t tb = ms % 14000;
  if (tb < 7000 && !isNight) {
    int bx = -16 + (int)((tb * 270) / 7000);
    drawSprite16(&spr_bird[0][0], 9, 7, bx, 38 + (int)(sinf(ms / 400.0f) * 3), 2, false);
  }

  // Попиксельный спрайт кострища
  drawSprite16(&spr_campfire[0][0], 12, 6, 120, 190, 2, false);
  if (dayPhase == 3) drawPixelFireplaceFire(120, 172, ms);
  else if (dayPhase == 0) {
    spr.fillRect(116, 187, 3, 3, 0xE041); spr.fillRect(122, 188, 3, 3, 0xFD20);
  }

  // Лесные жители
  if (dayPhase == 1) {
    drawSprite16(&spr_deer[0][0], 18, 16, 146, 142, 3, false);
  } else if (dayPhase == 2) {
    drawSprite16(&spr_fox_sit[0][0], 14, 15, 44, 130, 3, false);
    drawSprite16(&spr_bunny[0][0], 11, 12, 112, 156, 3, false);
    int hx = 148 + (int)(sinf(ms / 1800.0f) * 16);
    drawSprite16(&spr_hedgehog[0][0], 12, 8, hx, 202, 3, cosf(ms / 1800.0f) < 0);
  } else if (dayPhase == 3) {
    drawSprite16(&spr_fox_sit[0][0], 14, 15, 80, 174, 3, false);
    drawSprite16(&spr_bunny[0][0], 11, 12, 156, 176, 3, true);
    drawSprite16(&spr_hedgehog[0][0], 12, 8, 100, 204, 3, false);
  } else {
    drawSprite16(&spr_fox_sleep[0][0], 16, 8, 82, 182, 3, false);
    drawSprite16(&spr_bunny[0][0], 11, 12, 154, 178, 3, true);
    drawSprite16(&spr_hedgehog[0][0], 12, 8, 118, 206, 3, false);
    for (int i = 0; i < 6; i++) {
      spr.drawPixel(40 + ((i * 31 + (int)(sinf(ms / 800.0f + i) * 12)) % 160), 90 + ((i * 23) % 70), 0xFFE0);
    }
  }
}


// =========================================================================
// БИОМ 10: КОСМОС — СПРАЙТ КОСМОНАВТА С ПОДНЯТОЙ РУКОЙ И СМЕНА ПЛАНЕТ
// =========================================================================
const uint8_t spr_astronaut[18][14] PROGMEM = {
  {0,0,0,0,1,1,1,1,1,0,0,1,1,0},
  {0,0,0,1,2,2,2,2,2,1,1,2,1,0},
  {0,0,1,2,10,10,10,2,2,1,2,1,0,0},
  {0,0,1,2,10,10,10,2,2,1,2,1,0,0},
  {0,0,1,2,2,2,2,2,2,1,2,1,0,0},
  {0,1,1,1,1,1,1,1,1,1,2,1,0,0},
  {1,3,3,1,2,5,2,11,2,2,1,0,0,0},
  {1,3,3,1,2,2,2,2,2,1,0,0,0,0},
  {1,3,3,1,2,2,2,2,2,1,0,0,0,0},
  {0,1,1,1,2,2,2,2,2,1,0,0,0,0},
  {0,0,1,2,2,2,2,2,2,1,0,0,0,0},
  {0,0,0,1,2,2,1,2,2,1,0,0,0,0},
  {0,0,0,1,2,2,1,2,2,1,0,0,0,0},
  {0,0,0,1,2,2,1,2,2,1,0,0,0,0},
  {0,0,0,1,3,3,1,3,3,1,0,0,0,0},
  {0,0,1,3,3,3,1,3,3,3,1,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawSpacePlanet(int cx, int cy, uint8_t kind) {
  int r = 16;
  uint16_t cMain = 0xFDE8, cBand = 0xFD20, cSpot = 0xFFFF;
  if (kind == 1)      { cMain = 0x1B5B; cBand = 0x2EE6; cSpot = 0xFFFF; } // Земля
  else if (kind == 2) { cMain = 0xD242; cBand = 0x8A22; cSpot = 0xFFFF; } // Марс
  else if (kind == 3) { cMain = 0xE5A5; cBand = 0x9B26; cSpot = 0xE041; } // Юпитер

  for (int dy = -r; dy <= r; dy++) {
    int hw = (int)sqrtf((float)(r * r - dy * dy));
    uint16_t rowCol = (abs(dy) % 5 == 0) ? cBand : cMain;
    spr.drawFastHLine(cx - hw, cy + dy, hw * 2, rowCol);
    if (kind == 1 && dy > -6 && dy < 7 && hw > 4) spr.drawFastHLine(cx - hw / 2, cy + dy, hw, cBand);
    if (kind == 2 && dy < -11 && hw > 2) spr.drawFastHLine(cx - hw + 1, cy + dy, hw * 2 - 2, cSpot);
    if (kind == 3 && dy > 2 && dy < 7 && hw > 5) spr.fillRect(cx + 2, cy + 3, 5, 3, cSpot);
    spr.drawPixel(cx - hw, cy + dy, 0x0841);
    spr.drawPixel(cx + hw, cy + dy, 0x0841);
  }
  if (kind == 0) { // Попиксельные кольца Сатурна (без примитивов!)
    for (int dx = -30; dx <= 30; dx++) {
      int ry = (int)(sqrtf(max(0.0f, 1.0f - (dx * dx) / 900.0f)) * 5.0f);
      if (abs(dx) > r - 2 || ry > 0) {
        spr.drawPixel(cx + dx, cy + ry, 0xFFE0);
        spr.drawPixel(cx + dx, cy + ry + 1, 0xFD20);
      }
    }
  }
}

void drawSpaceStation(int x0, int baseY, bool lightsOn) {
  // Купольный жилой модуль космической станции справа со шлюзом, антенной и светящимися иллюминаторами
  spr.fillRect(x0, baseY - 22, 54, 22, 0xAD55); spr.drawRect(x0, baseY - 22, 54, 22, 0x0841);
  spr.fillRect(x0 + 6, baseY - 28, 42, 6, 0xDEFB); spr.drawRect(x0 + 6, baseY - 28, 42, 6, 0x0841);
  // Солнечная панель сверху
  spr.drawFastVLine(x0 + 27, baseY - 38, 10, 0x0841);
  spr.fillRect(x0 + 6, baseY - 44, 42, 6, 0x1B5B); spr.drawRect(x0 + 6, baseY - 44, 42, 6, 0x0841);
  spr.drawFastHLine(x0 + 7, baseY - 41, 40, 0x5E7F);
  // Шлюзовая дверь
  spr.fillRect(x0 + 6, baseY - 16, 10, 16, 0x39E7); spr.drawRect(x0 + 6, baseY - 16, 10, 16, 0x0841);
  // Иллюминаторы станции (светятся в зависимости от времени суток!)
  uint16_t portCol = lightsOn ? 0xFFE0 : 0x2965;
  for (int i = 0; i < 3; i++) {
    int px = x0 + 21 + i * 10;
    spr.fillRect(px, baseY - 15, 7, 7, 0x0841);
    spr.fillRect(px + 1, baseY - 14, 5, 5, portCol);
  }
}

void drawBiome10_Space(uint8_t hour, uint32_t ms) {
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool lightsOn = (isNight || dayPhase == 3);

  // Чистое глубокое звёздное небо без вертикальных полос!
  spr.fillScreen(0x0000);
  for (int i = 0; i < 46; i++) {
    int sx = (i * 59 + 13) % 236 + 2;
    int sy = (i * 37 + 19) % 176 + 4;
    uint16_t sc = ((ms / 300 + i) % 4 == 0) ? 0xFFE0 : (i % 5 == 0) ? 0x5E7F : 0xFFFF;
    spr.drawPixel(sx, sy, sc);
  }

  // На небе сменяются 4 планеты по времени суток (Сатурн -> Земля -> Марс -> Юпитер)
  uint8_t planetKind = (dayPhase == 1) ? 0 : (dayPhase == 2) ? 1 : (dayPhase == 3) ? 2 : 3;
  drawSpacePlanet(52, 48, planetKind);

  // Освещённость поверхности планеты меняется от времени суток (без примитивов!)
  uint16_t surfMain = (dayPhase == 1) ? 0xC444 : (dayPhase == 2) ? 0x9CF3 : (dayPhase == 3) ? 0x9B26 : 0x39E7;
  uint16_t surfRim  = (dayPhase == 1) ? 0xFDE8 : (dayPhase == 2) ? 0xDEFB : (dayPhase == 3) ? 0xFD20 : 0x6B4D;
  spr.fillRect(0, 184, 240, 56, surfMain);
  spr.drawFastHLine(0, 184, 240, surfRim);
  spr.drawFastHLine(0, 185, 240, 0x0841);

  // Детали на поверхности: рельефные валуны, гребни кратеров и россыпь мелких камешков
  drawPixelRock(22, 198, 22, 8, false);
  drawPixelRock(138, 212, 18, 6, false);
  drawPixelRock(48, 226, 26, 7, false);
  for (int k = 0; k < 18; k++) {
    int kx = (k * 41 + 9) % 232 + 4;
    int ky = 190 + (k * 17) % 44;
    spr.fillRect(kx, ky, 3, 2, surfRim);
    spr.drawPixel(kx, ky + 2, 0x0841);
  }

  // Космическая станция справа на поверхности планеты со светящимися иллюминаторами
  drawSpaceStation(178, 184, lightsOn);

  // Космонавт с поднятой вверх рукой рядом с развевающимся флагом
  drawSprite16(&spr_astronaut[0][0], 14, 18, 84, 168, 2, false);
  spr.drawFastVLine(108, 148, 36, 0xDEFB);
  int wave = (int)(sinf(ms / 260.0f) * 2);
  spr.fillRect(109, 148 + wave, 16, 3, 0xFFFF);
  spr.fillRect(109, 151 + wave, 16, 3, 0x001F);
  spr.fillRect(109, 154 + wave, 16, 3, 0xF800);
  spr.drawRect(109, 148 + wave, 16, 9, 0x0841);

  // Сквозной пролёт НЛО с зелёным пришельцем
  uint32_t tu = ms % 9000;
  if (tu < 7500) {
    int ux = -30 + (int)((tu * 300) / 7500);
    int uy = 96 + (int)(sinf(ms / 600.0f) * 12);
    drawUfoAlien(ux, uy, 2, ms);
  }
}

// =========================================================================
// ПРАЗДНИЧНЫЕ ОТКРЫТКИ 16-BIT (ЧАСТЬ 1: НОВЫЙ ГОД С САНТОЙ И РОЖДЕСТВО)
// =========================================================================
const uint8_t spr_xmas_tree[25][20] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,1,7,7,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,1,7,7,7,7,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,0,1,7,7,7,7,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,1,12,12,1,1,0,0,0,0,0,0,0},{0,0,0,0,0,0,1,12,12,12,12,12,12,1,0,0,0,0,0,0},
  {0,0,0,0,0,1,12,5,12,12,12,10,12,12,1,0,0,0,0,0},{0,0,0,0,1,2,2,12,12,7,12,12,2,2,12,1,0,0,0,0},
  {0,0,0,0,0,1,1,12,12,12,12,12,1,1,0,0,0,0,0,0},{0,0,0,0,1,12,12,12,14,12,12,5,12,12,12,1,0,0,0,0},
  {0,0,0,1,12,12,12,12,12,12,12,12,12,12,12,12,1,0,0,0},{0,0,1,2,2,12,10,12,12,12,7,12,12,5,2,2,12,1,0,0},
  {0,0,0,1,1,12,12,12,12,12,12,12,12,12,1,1,0,0,0,0},{0,0,0,1,12,12,5,12,12,12,12,12,14,12,12,12,1,0,0,0},
  {0,0,1,12,12,12,12,12,7,12,12,12,12,12,12,12,12,1,0,0},{0,1,2,2,12,12,12,12,12,12,10,12,12,12,12,2,2,12,1,0},
  {0,0,1,1,12,12,12,12,12,12,12,12,12,12,12,1,1,0,0,0},{0,0,1,12,12,10,12,12,5,12,12,7,12,12,5,12,12,1,0,0},
  {0,1,12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,1,0},{1,2,2,12,12,12,14,12,12,12,12,12,10,12,12,12,2,2,12,1},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},{0,0,0,0,0,0,0,1,8,8,8,8,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,8,8,8,8,1,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_snowman[18][13] PROGMEM = {
  {0,0,0,0,1,1,1,1,1,0,0,0,0},{0,0,0,0,1,5,5,5,1,0,0,0,0},{0,0,0,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,1,2,2,2,2,2,1,0,0,0},{0,0,0,1,2,1,2,1,2,1,0,0,0},{0,0,0,1,2,2,6,6,6,1,0,0,0},
  {0,0,0,0,1,5,5,5,1,0,0,0,0},{0,0,1,1,2,2,2,2,2,1,1,0,0},{0,1,2,2,2,2,1,2,2,2,2,1,0},
  {0,1,2,2,2,2,2,2,2,2,2,1,0},{0,0,1,2,2,2,1,2,2,2,1,0,0},{0,1,2,2,2,2,2,2,2,2,2,1,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,1},{1,2,2,2,2,2,2,2,2,2,2,2,1},{1,3,2,2,2,2,2,2,2,2,2,3,1},
  {0,1,3,3,3,3,3,3,3,3,3,1,0},{0,0,1,1,1,1,1,1,1,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// Упряжка Санты на санях с оленями 28x11 (смотрит вправо)
const uint8_t spr_santa_sleigh[11][28] PROGMEM = {
  {0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0},
  {0,0,0,1,5,5,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,8,1,8,1,0},
  {0,0,0,1,9,1,9,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,8,8,8,5,1},
  {0,1,0,1,5,5,5,1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,8,8,8,1,1,0},
  {1,5,1,1,5,5,5,1,1,1,7,7,7,7,7,8,8,8,8,8,8,8,8,8,1,0,0,0},
  {1,5,5,5,5,5,5,5,5,5,1,0,0,0,1,8,8,8,8,8,8,8,8,1,0,0,0,0},
  {0,1,5,5,5,5,5,5,5,1,0,0,0,0,1,8,1,0,0,0,0,1,8,1,0,0,0,0},
  {0,0,1,1,1,1,1,1,1,0,0,0,0,1,8,1,0,0,0,0,0,0,1,8,1,0,0,0},
  {1,7,7,7,7,7,7,7,7,7,1,0,0,1,1,0,0,0,0,0,0,0,0,1,1,0,0,0},
  {0,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_sheep[9][12] PROGMEM = {
  {0,0,1,1,1,1,1,1,0,0,0,0},{0,1,2,2,2,2,2,2,1,1,1,0},{1,2,2,2,2,2,2,2,1,4,4,1},
  {1,2,2,2,2,2,2,2,1,4,1,1},{0,1,2,2,2,2,2,2,1,1,0,0},{0,0,1,1,1,1,1,1,0,0,0,0},
  {0,0,1,4,1,0,1,4,1,0,0,0},{0,0,1,1,1,0,1,1,1,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0}
};
void drawGiftBox(int x, int y, int w, int h, uint16_t boxCol, uint16_t ribCol) {
  spr.fillRect(x, y, w, h, boxCol);
  spr.drawRect(x, y, w, h, 0x0841);
  spr.fillRect(x + w / 2 - 1, y + 1, 2, h - 2, ribCol);
  spr.fillRect(x + 1, y + h / 2 - 1, w - 2, 2, ribCol);
  spr.drawPixel(x + w / 2 - 2, y - 1, ribCol);
  spr.drawPixel(x + w / 2 + 1, y - 1, ribCol);
}

void drawHoliday1_NewYear(uint32_t ms) {
  for (int y = 0; y < 140; y++) spr.drawFastHLine(0, y, 240, blend565((y * 255) / 140, 0x298B, 0x0843));
  for (int i = 0; i < 26; i++) spr.drawPixel((i * 47 + 9) % 236, (i * 23 + 7) % 96, ((ms / 300 + i) % 3 == 0) ? 0xFFE0 : 0xFFFF);

  // Рельефные попиксельные снежные сугробы и поляна подарков справа возле снеговика
  spr.fillRect(116, 118, 124, 122, 0xDEFB); spr.drawRect(116, 118, 124, 122, 0x0841);
  spr.fillRect(82, 154, 158, 86, 0xFFFF);  spr.drawRect(82, 154, 158, 86, 0x0841);
  spr.fillRect(0, 198, 240, 42, 0xFFFF);
  drawPixelRock(146, 198, 16, 5, true);

  // Красный праздничный подиум слева с гирляндой
  spr.fillRect(10, 186, 98, 20, 0xB800); spr.drawRect(10, 186, 98, 20, 0x0841);
  spr.drawFastHLine(11, 187, 96, 0xFFE0);
  for (int gx = 18; gx <= 96; gx += 16) {
    spr.fillRect(gx - 3, 192, 7, 7, 0x1C84);
    spr.fillRect(gx - 1, 194, 3, 3, 0xE041);
  }

  // Нарядная 16-bit ёлка и подарки на подиуме
  bool blink = ((ms / 350) % 2) == 0;
  drawSprite16(&spr_xmas_tree[0][0], 20, 25, 58, 148, 3, false, 5, blink ? 0xE041 : 0xFFE0);
  drawGiftBox(16, 172, 14, 14, 0x2545, 0xFFE0);
  drawGiftBox(84, 174, 16, 12, 0xE041, 0xFFE0);

  // Пряничный домик на холме справа с дымом из трубы
  spr.fillRect(156, 76, 56, 44, 0xB800); spr.drawRect(156, 76, 56, 44, 0x0841);
  spr.fillRect(196, 54, 7, 16, 0x7A21); spr.drawRect(196, 54, 7, 16, 0x0841);
  int smY = 48 - ((ms / 180) % 12);
  spr.fillRect(198, smY, 4, 4, 0xDEFB); spr.fillRect(200, smY - 6, 5, 4, 0xFFFF);
  drawPixelRoof(148, 76, 72, 24, 0xFFFF, true);
  spr.fillRect(178, 92, 12, 28, 0x5A23); spr.drawRect(178, 92, 12, 28, 0x0841);
  spr.fillRect(162, 92, 10, 12, 0xFFE0); spr.drawRect(162, 92, 10, 12, 0x0841);
  spr.fillRect(196, 92, 10, 12, 0xFFE0); spr.drawRect(196, 92, 10, 12, 0x0841);

  // Снеговик с контуром и ГОРА РАЗНОЦВЕТНЫХ ПОДАРКОВ на поляне справа от него (x = 162..228)
  drawSprite16(&spr_snowman[0][0], 13, 18, 128, 180, 2, false);
  drawGiftBox(162, 186, 16, 12, 0xE041, 0xFFE0);
  drawGiftBox(180, 184, 18, 14, 0x1B5B, 0xFFFF);
  drawGiftBox(200, 186, 16, 12, 0x2EE6, 0xFFE0);
  drawGiftBox(218, 188, 14, 10, 0x7A5D, 0xFFE0);
  drawGiftBox(171, 173, 15, 11, 0xFD20, 0xFFFF);
  drawGiftBox(189, 172, 16, 12, 0xFB38, 0xFFE0);
  drawGiftBox(181, 162, 13, 10, 0xE041, 0xFFE0);

  // Пролетающий по небу Санта на санях с оленями (сквозной пролёт + сброс подарка на поляну!)
  uint32_t ts = ms % 11000;
  if (ts < 9000) {
    int sx = -45 + (int)((ts * 340) / 9000);
    int sy = 32 + (int)(sinf(ms / 450.0f) * 4);
    drawSprite16(&spr_santa_sleigh[0][0], 28, 11, sx, sy, 2, false);
    // Сброс подарка с парашютиком на поляну подарков (когда Санта пролетает над центром/правой частью)
    if (ts >= 4200 && ts < 8200) {
      float k = (ts - 4200) / 4000.0f;
      int dropX = 156 + (int)(k * 34);
      int dropY = 44 + (int)(k * 116);
      // Купол мини-парашюта и падающая коробка подарка
      spr.drawFastHLine(dropX + 1, dropY - 7, 10, 0xFFFF);
      spr.drawFastHLine(dropX + 3, dropY - 9, 6, 0xE041);
      spr.drawLine(dropX + 2, dropY - 6, dropX + 4, dropY, 0xDEFB);
      spr.drawLine(dropX + 9, dropY - 6, dropX + 7, dropY, 0xDEFB);
      drawGiftBox(dropX, dropY, 12, 10, 0x2EE6, 0xFFE0);
    }
  }

  for (int i = 0; i < 24; i++) {
    int sx = (i * 37 + (ms / 60)) % 240;
    int sy = (i * 29 + (ms / 35)) % 236;
    spr.fillRect(sx, sy, (i % 3 == 0) ? 2 : 1, (i % 3 == 0) ? 2 : 1, 0xFFFF);
  }
}

void drawHoliday2_Christmas(uint8_t hour, uint32_t ms) {
  uint8_t dayPhase = getPostcardDayPhase(hour);
  drawPostcardSky(dayPhase, false, 0);
  if (dayPhase == 1 || dayPhase == 2 || dayPhase == 0) {
    uint16_t orbC = (dayPhase == 0) ? 0xFFF0 : 0xFFE0;
    for (int dy = -8; dy <= 8; dy++) {
      int hw = (int)sqrtf((float)(64 - dy * dy));
      spr.drawFastHLine(34 - hw, 34 + dy, hw * 2, orbC);
      spr.drawPixel(34 - hw, 34 + dy, 0x0841);
      spr.drawPixel(34 + hw, 34 + dy, 0x0841);
    }
  }

  spr.fillRect(0, 184, 240, 56, 0xFFFF); spr.drawFastHLine(0, 184, 240, 0x0841);
  int ex[4] = {20, 46, 194, 220};
  for (int i = 0; i < 4; i++) drawPixelPineTree(ex[i], 184, 62 - (i % 2) * 12, 0x1C84, true);

  spr.fillRect(72, 118, 6, 66, 0x6283); spr.drawRect(72, 118, 6, 66, 0x0841);
  spr.fillRect(162, 118, 6, 66, 0x6283); spr.drawRect(162, 118, 6, 66, 0x0841);
  drawPixelRoof(62, 120, 116, 38, 0x8A22, true);

  spr.fillRect(104, 152, 32, 30, 0x6300);
  spr.fillRect(108, 174, 24, 8, 0xFD20);
  spr.fillRect(117, 170, 6, 5, 0xFFE0);
  spr.fillRect(94, 146, 10, 36, 0x3B9F); spr.fillRect(96, 138, 6, 7, 0xFDB6);
  spr.fillRect(136, 142, 10, 40, 0x7A21); spr.fillRect(138, 134, 6, 7, 0xFDB6);

  drawSprite16(&spr_sheep[0][0], 12, 9, 58, 186, 2, false);
  drawSprite16(&spr_sheep[0][0], 12, 9, 182, 188, 2, true);
  int dy = (int)(sinf(ms / 600.0f) * 3);
  drawSprite16(&spr_seagull[(ms / 250) % 2][0][0], 12, 7, 84, 72 + dy, 2, false);
  drawSprite16(&spr_seagull[(ms / 250) % 2][0][0], 12, 7, 156, 70 - dy, 2, true);

  int r = 14 + ((ms / 250) % 4);
  spr.drawFastVLine(120, 54 - r, r * 2, 0xFFE0);
  spr.drawFastHLine(120 - r, 54, r * 2, 0xFFE0);
  spr.drawLine(120 - 8, 54 - 8, 120 + 8, 54 + 8, 0xFFF0);
  spr.drawLine(120 + 8, 54 - 8, 120 - 8, 54 + 8, 0xFFF0);
  spr.fillRect(117, 51, 7, 7, 0xFFFF);
}

// =========================================================================
// ПРАЗДНИЧНЫЕ ОТКРЫТКИ 16-BIT (ЧАСТЬ 2: 23 ФЕВРАЛЯ, 8 МАРТА, 1 МАЯ, 9 МАЯ)
// =========================================================================
const uint8_t spr_tank_bc[13][13] PROGMEM = {
  {0,0,0,0,0,1,2,1,0,0,0,0,0},{0,0,0,0,0,1,2,1,0,0,0,0,0},{0,1,1,1,0,1,2,1,0,1,1,1,0},
  {1,12,4,12,1,1,2,1,1,12,4,12,1},{1,4,12,4,1,12,12,12,1,4,12,4,1},{1,12,4,12,12,7,7,7,12,12,4,12,1},
  {1,4,12,4,12,7,5,7,12,4,12,4,1},{1,12,4,12,12,7,7,7,12,12,4,12,1},{1,4,12,4,1,12,12,12,1,4,12,4,1},
  {1,12,4,12,1,1,1,1,1,12,4,12,1},{0,1,1,1,0,0,0,0,0,1,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_tank_parade[12][24] PROGMEM = {
  {0,0,0,0,0,0,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,1,12,12,12,12,5,12,12,12,1,1,1,1,1,1,1,1,1,0},
  {0,0,0,0,1,12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,1},{0,0,0,0,1,12,12,12,12,12,12,12,12,12,1,1,1,1,1,1,1,1,1,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0},{0,1,13,13,13,13,6,1,6,1,6,13,13,13,13,13,13,13,1,0,0,0,0,0},
  {1,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,1,0,0,0,0},{0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0},
  {0,1,4,3,4,3,4,3,4,3,4,3,4,3,4,3,4,3,1,0,0,0,0,0},{0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawBattleCityTank(int cx, int cy, bool down, uint16_t bodyCol) {
  int x0 = cx - 13, y0 = cy - 13;
  for (int y = 0; y < 13; y++) {
    int sy = down ? (12 - y) : y;
    for (int x = 0; x < 13; x++) {
      uint8_t idx = pgm_read_byte(&spr_tank_bc[sy][x]);
      if (!idx) continue;
      spr.fillRect(x0 + x * 2, y0 + y * 2, 2, 2, (idx == 12) ? bodyCol : getSpritePalColor(idx));
    }
  }
}

void drawHoliday3_Feb23(uint32_t ms) {
  spr.fillScreen(0x0000);
  for (int x = 0; x < 240; x += 12) {
    spr.drawRect(x + 1, 2, 10, 10, 0x3D9F); spr.drawRect(x + 3, 4, 6, 6, 0x3D9F);
    spr.drawRect(x + 1, 228, 10, 10, 0x2545); spr.drawRect(x + 3, 230, 6, 6, 0x2545);
  }
  spr.setTextSize(3);
  spr.setTextColor(0xDEFB); spr.setCursor(22, 92); spr.print("23");
  spr.setTextColor(0xD242); spr.setCursor(66, 92); spr.print("FEVRALYA");
  spr.fillRect(94, 188, 8, 34, 0x9CF3); spr.fillRect(138, 188, 8, 34, 0x9CF3);
  spr.fillRect(94, 188, 52, 8, 0x9CF3); spr.fillRect(112, 200, 16, 16, 0xE041);
  drawBattleCityTank(74, 164 + (int)(sinf(ms / 600.0f) * 14), false, 0x2EE6);
  drawBattleCityTank(176 + (int)(cosf(ms / 700.0f) * 20), 168, false, 0xFFE0);
  drawBattleCityTank(58 + (int)(sinf(ms / 800.0f) * 26), 42, true, 0xAD55);
  drawBattleCityTank(182, 44 + (int)(cosf(ms / 650.0f) * 14), true, 0xDEFB);
  spr.fillRect(73, 148 - ((ms / 8) % 100), 3, 5, 0xFFE0);
  spr.fillRect(181, 58 + ((ms / 9) % 100), 3, 5, 0xE041);
  if (((ms / 350) % 4) == 0) { spr.fillRect(114, 138, 12, 12, 0xFD20); spr.fillRect(117, 141, 6, 6, 0xFFE0); }
}

// Крупный 16-bit цветок с лепестками, листьями и улыбающейся мордочкой 15x18 (scale = 3)
const uint8_t spr_cute_flower[18][15] PROGMEM = {
  {0,0,0,0,0,1,1,1,1,1,0,0,0,0,0},{0,0,1,1,1,14,14,14,14,14,1,1,1,0,0},
  {0,1,14,14,14,14,14,14,14,14,14,14,14,1,0},{1,14,14,14,1,1,7,7,7,1,1,14,14,14,1},
  {1,14,14,1,7,7,7,7,7,7,7,1,14,14,1},{1,14,14,1,7,1,7,7,7,1,7,1,14,14,1},
  {0,1,14,1,7,14,7,7,7,14,7,1,14,1,0},{1,14,14,1,7,7,1,5,1,7,7,1,14,14,1},
  {1,14,14,14,1,7,7,7,7,7,1,14,14,14,1},{0,1,14,14,14,1,1,1,1,1,14,14,14,1,0},
  {0,0,1,1,1,14,14,1,14,14,1,1,1,0,0},{0,0,0,0,0,1,1,13,1,1,0,0,0,0,0},
  {0,0,1,1,1,0,1,13,1,0,1,1,1,0,0},{0,1,12,12,12,1,1,13,1,1,12,12,12,1,0},
  {0,0,1,1,1,1,1,13,1,1,1,1,1,0,0},{0,0,0,0,0,0,1,13,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,13,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,1,1,0,0,0,0,0,0}
};

// Летающее в облаках сердечко с крылышками и милой мордочкой 17x11 (scale = 2)
const uint8_t spr_cute_heart[11][17] PROGMEM = {
  {0,0,0,0,0,1,1,0,0,0,1,1,0,0,0,0,0},{0,1,1,0,1,14,14,1,0,1,14,14,1,0,1,1,0},
  {1,2,2,1,14,2,14,14,1,14,14,14,14,1,2,2,1},{1,2,10,1,14,14,14,14,14,14,14,14,14,1,10,2,1},
  {0,1,1,1,14,14,1,14,14,14,1,14,14,1,1,1,0},{0,0,0,1,14,14,14,14,5,14,14,14,14,1,0,0,0},
  {0,0,0,0,1,14,14,14,14,14,14,14,1,0,0,0,0},{0,0,0,0,0,1,14,14,14,14,14,1,0,0,0,0,0},
  {0,0,0,0,0,0,1,14,14,14,1,0,0,0,0,0,0},{0,0,0,0,0,0,0,1,14,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0}
};

// Крупная праздничная коробка подарка с пышным бантом 16x15 (scale = 2)
const uint8_t spr_big_gift[15][16] PROGMEM = {
  {0,0,0,1,1,1,0,0,0,0,1,1,1,0,0,0},{0,0,1,5,5,5,1,1,1,1,5,5,5,1,0,0},
  {0,0,1,5,7,5,5,5,5,5,5,7,5,1,0,0},{0,0,0,1,1,1,5,5,5,5,1,1,1,0,0,0},
  {1,1,1,1,1,1,1,5,5,1,1,1,1,1,1,1},{1,14,14,14,14,14,1,5,5,1,14,14,14,14,14,1},
  {1,14,14,14,14,14,1,5,5,1,14,14,14,14,14,1},{1,1,1,1,1,1,1,5,5,1,1,1,1,1,1,1},
  {0,1,14,14,14,14,1,5,5,1,14,14,14,14,1,0},{0,1,14,14,14,14,1,5,5,1,14,14,14,14,1,0},
  {0,1,5,5,5,5,5,5,5,5,5,5,5,5,1,0},{0,1,14,14,14,14,1,5,5,1,14,14,14,14,1,0},
  {0,1,14,14,14,14,1,5,5,1,14,14,14,14,1,0},{0,1,14,14,14,14,1,5,5,1,14,14,14,14,1,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0}
};

void drawHoliday4_Mar8(uint32_t ms) {
  spr.fillScreen(0x4DFD);
  // Пушистые облака на небе
  drawPixelCloud(54, 48, 0xFFFF, 0xFB38);
  drawPixelCloud(182, 42, 0xFFFF, 0xFB38);

  // Зелёный весенний луг с травинками
  spr.fillRect(0, 158, 240, 82, 0x4EC7);
  spr.drawFastHLine(0, 158, 240, 0x0841);
  for (int x = 8; x < 236; x += 18) drawPixelGrassTuft(x, 224 - (x % 14), 1);

  // Крупные качающиеся цветы с милыми мордочками (scale = 3 -> 45x54 px!)
  int sway1 = (int)(sinf(ms / 480.0f) * 5);
  int sway2 = (int)(cosf(ms / 520.0f) * 5);
  drawSprite16(&spr_cute_flower[0][0], 15, 18, 46 + sway1, 166, 3, false, 14, 0xFB38);
  drawSprite16(&spr_cute_flower[0][0], 15, 18, 194 + sway2, 168, 3, true, 14, 0xFFFF);

  // Крупные подарки с пышными ленточками по центру поляны (scale = 2 -> 32x30 px!)
  drawSprite16(&spr_big_gift[0][0], 16, 15, 106, 182, 2, false, 14, 0xFB38);
  drawSprite16(&spr_big_gift[0][0], 16, 15, 136, 186, 2, true, 14, 0x5E7F);

  // Летающие в облаках сердечки с крылышками и милыми мордочками (scale = 2 -> 34x22 px!)
  int h1x = 84 + (int)(sinf(ms / 750.0f) * 22);
  int h1y = 66 + (int)(cosf(ms / 450.0f) * 6);
  int h2x = 158 + (int)(cosf(ms / 820.0f) * 22);
  int h2y = 54 + (int)(sinf(ms / 490.0f) * 6);
  drawSprite16(&spr_cute_heart[0][0], 17, 11, h1x, h1y, 2, false);
  drawSprite16(&spr_cute_heart[0][0], 17, 11, h2x, h2y, 2, true, 14, 0xE041);

  spr.setTextSize(2);
  spr.setTextColor(0x0841); spr.setCursor(74, 16); spr.print("8 MARTA!");
  spr.setTextColor(0xFFE0); spr.setCursor(72, 14); spr.print("8 MARTA!");
}


void drawHoliday5_May1(uint32_t ms) {
  spr.fillScreen(0x4DFD);
  drawPixelTree(28, 174, 0xFB38, 0xFDDC); drawPixelTree(212, 174, 0x35C6, 0x4EC7);
  spr.drawLine(144, 168, 178, 36, 0x6283);
  for (int i = 0; i < 64; i++) {
    int fx = 178 - i, fy = 38 + (i / 4) + (int)(sinf(ms / 350.0f + i * 0.12f) * 3);
    spr.drawFastVLine(fx, fy, 11, 0xFFFF); spr.drawFastVLine(fx, fy + 11, 11, 0x001F); spr.drawFastVLine(fx, fy + 22, 11, 0xE041);
  }
  // Шарики плавно поднимаются с y=155 до самого верха экрана (y=-15) без телепортации
  int by = 155 - ((ms / 45) % 175);
  int sway = (int)(sinf(ms / 320.0f) * 4);
  spr.drawLine(78 + sway, by + 6, 76 + sway, by + 18, 0xFFFF);
  spr.fillRect(74 + sway, by - 4, 9, 10, 0xE041); spr.drawRect(74 + sway, by - 4, 9, 10, 0x0841);
  spr.drawLine(92 - sway, by + 14, 90 - sway, by + 26, 0xFFFF);
  spr.fillRect(88 - sway, by + 4, 9, 10, 0x3B9F); spr.drawRect(88 - sway, by + 4, 9, 10, 0x0841);

  spr.fillRect(0, 174, 240, 66, 0x4EC7);
  uint16_t coats[4] = {0x1B5B, 0xE041, 0x2EE6, 0xFB38};
  int walkF = (ms / 220) % 2;
  for (int p = 0; p < 4; p++) drawSprite16(&spr_person[walkF][0][0], 12, 18, 42 + p * 48, 170, 2, false, 11, coats[p]);
  spr.fillRect(68, 134, 54, 16, 0xE041); spr.drawRect(68, 134, 54, 16, 0x0841);
  spr.setTextSize(1); spr.setTextColor(0xFFFF); spr.setCursor(77, 138); spr.print("1 MAYA!");
}

// 16-bit спрайт Спасской башни с рубиновой звездой и круглыми золотыми курантами 22x42 (scale = 2)
const uint8_t spr_spasskaya[42][22] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,1,1,5,5,1,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,5,5,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,7,7,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,12,12,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,1,12,12,12,12,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,1,12,13,12,12,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,12,12,12,12,12,12,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,12,12,12,13,12,12,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,12,12,12,12,12,12,12,12,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,12,13,12,12,12,12,12,12,1,0,0,0,0,0,0},
  {0,0,0,0,0,1,12,12,12,12,12,12,12,12,12,12,1,0,0,0,0,0},
  {0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},
  {0,0,0,0,1,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0,0},
  {0,0,0,0,1,9,9,1,9,9,9,9,9,9,1,9,9,1,0,0,0,0},
  {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,0,1,2,2,2,2,2,7,7,7,7,7,7,2,2,2,2,2,1,0,0},
  {0,0,1,9,9,9,7,7,1,1,1,1,1,1,7,7,9,9,9,1,0,0},
  {0,0,1,9,9,7,1,1,1,1,2,2,1,1,1,1,7,9,9,1,0,0},
  {0,0,1,9,9,7,1,1,1,1,2,2,1,1,1,1,7,9,9,1,0,0},
  {0,0,1,9,9,7,1,1,7,7,2,2,1,1,1,1,7,9,9,1,0,0},
  {0,0,1,9,9,7,1,1,1,1,2,2,1,1,1,1,7,9,9,1,0,0},
  {0,0,1,9,9,7,1,1,1,1,1,1,1,1,1,1,7,9,9,1,0,0},
  {0,0,1,9,9,9,7,7,1,1,1,1,1,1,7,7,9,9,9,1,0,0},
  {0,0,1,2,2,2,2,2,7,7,7,7,7,7,2,2,2,2,2,1,0,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
  {0,1,9,1,9,1,9,1,9,1,9,1,9,1,9,1,9,1,9,1,9,1},
  {0,1,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,1},
  {0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
  {0,1,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,1},
  {0,1,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,1},
  {0,1,9,9,9,9,9,9,1,1,1,1,1,1,9,9,9,9,9,9,9,1},
  {0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},
  {0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},
  {0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},
  {0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},
  {0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},
  {0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},
  {0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// 16-bit спрайт флагштока с развевающимся триколором 18x28 (2 кадра, scale = 2)
const uint8_t spr_ru_flag[2][28][18] PROGMEM = {
  {
    {0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{1,7,7,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0},{0,1,3,1,2,2,2,2,1,1,1,1,1,1,1,1,0,0},
    {0,1,3,1,2,2,2,2,2,2,2,2,2,2,2,2,1,0},{0,1,3,1,2,2,2,2,2,2,2,2,2,2,2,2,1,0},
    {0,1,3,1,11,11,11,11,2,2,2,2,2,2,2,2,1,0},{0,1,3,1,11,11,11,11,11,11,11,11,11,11,11,11,1,0},
    {0,1,3,1,11,11,11,11,11,11,11,11,11,11,11,11,1,0},{0,1,3,1,5,5,5,5,11,11,11,11,11,11,11,11,1,0},
    {0,1,3,1,5,5,5,5,5,5,5,5,5,5,5,5,1,0},{0,1,3,1,5,5,5,5,5,5,5,5,5,5,5,5,1,0},
    {0,1,3,1,1,1,1,1,5,5,5,5,5,5,5,5,1,0},{0,1,3,1,0,0,0,0,1,1,1,1,1,1,1,1,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{1,7,7,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,0,0},{0,1,3,1,1,1,1,1,2,2,2,2,2,2,2,2,1,0},
    {0,1,3,1,2,2,2,2,2,2,2,2,2,2,2,2,1,0},{0,1,3,1,2,2,2,2,2,2,2,2,2,2,2,2,1,0},
    {0,1,3,1,2,2,2,2,11,11,11,11,11,11,11,11,1,0},{0,1,3,1,11,11,11,11,11,11,11,11,11,11,11,11,1,0},
    {0,1,3,1,11,11,11,11,11,11,11,11,11,11,11,11,1,0},{0,1,3,1,11,11,11,11,5,5,5,5,5,5,5,5,1,0},
    {0,1,3,1,5,5,5,5,5,5,5,5,5,5,5,5,1,0},{0,1,3,1,5,5,5,5,5,5,5,5,5,5,5,5,1,0},
    {0,1,3,1,5,5,5,5,1,1,1,1,1,1,1,1,0,0},{0,1,3,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,1,3,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

void drawHoliday6_May9(uint8_t hour, uint32_t ms) {
  drawPostcardSky(getPostcardDayPhase(hour), false, 1);

  // Кремлёвская стена с зубцами
  spr.fillRect(0, 108, 240, 44, 0xB183); spr.drawRect(0, 108, 240, 44, 0x0841);
  for (int x = 2; x < 238; x += 10) spr.fillRect(x, 102, 6, 6, 0xB183);

  // Попиксельный 16-bit спрайт Спасской башни с рубиновой звездой и круглыми золотыми курантами
  drawSprite16(&spr_spasskaya[0][0], 22, 42, 120, 110, 2, false);

  // Попиксельный 16-bit спрайт флагштока с развевающимся триколором сбоку от башни
  int flagF = (ms / 260) % 2;
  drawSprite16(&spr_ru_flag[flagF][0][0], 18, 28, 168, 76, 2, false);

  // Брусчатка Красной площади, танки и салют
  spr.fillRect(0, 152, 240, 88, 0x632C);
  spr.drawFastHLine(0, 184, 240, 0xFFE0); spr.drawFastHLine(0, 214, 240, 0xFFE0);
  int shift = (ms / 40) % 90;
  for (int t = 0; t < 4; t++) drawSprite16(&spr_tank_parade[0][0], 24, 12, 260 - shift - t * 88, 174, 2, true);
  int fwX[2] = {44, 202}; uint16_t fwC[2] = {0xFFE0, 0xE041};
  int rad = 8 + ((ms / 90) % 18);
  for (int f = 0; f < 2; f++)
    for (int a = 0; a < 8; a++) spr.drawPixel(fwX[f] + cosf(a * 0.7854f) * rad, 44 + sinf(a * 0.7854f) * rad, fwC[f]);

  spr.setTextSize(2);
  spr.setTextColor(0x0841); spr.setCursor(74, 14); spr.print("9 MAYA!");
  spr.setTextColor(0xFFE0); spr.setCursor(72, 12); spr.print("9 MAYA!");
}


void drawLivePostcardScene(uint8_t mode, uint8_t hour, uint8_t minute, uint8_t day, uint8_t month, bool isRain) {
  uint32_t ms = millis();
  uint8_t hCode = getTodayPostcardHoliday();

  if (forcedHolidayCode > 0 || (mode == 11 && hCode > 0)) {
    uint8_t showHol = (forcedHolidayCode > 0) ? forcedHolidayCode : hCode;
    if (showHol == 1)      { drawHoliday1_NewYear(ms); return; }
    else if (showHol == 2) { drawHoliday2_Christmas(hour, ms); return; }
    else if (showHol == 3) { drawHoliday3_Feb23(ms); return; }
    else if (showHol == 4) { drawHoliday4_Mar8(ms); return; }
    else if (showHol == 5) { drawHoliday5_May1(ms); return; }
    else if (showHol == 6) { drawHoliday6_May9(hour, ms); return; }
  }

  uint8_t biome = mode % 11;
  switch (biome) {
    case 0:  drawBiome0_Station(hour, minute, month, isRain, ms); break;
    case 1:  drawBiome1_City(hour, month, isRain, ms); break;
    case 2:  drawBiome2_CatRoom(hour, minute, month, isRain, ms); break;
    case 3:  drawBiome3_JapanGarden(hour, month, isRain, ms); break;
    case 4:  drawBiome4_NorthPole(hour, month, isRain, ms); break;
    case 5:  drawBiome5_Lake(hour, month, isRain, ms); break;
    case 6:  drawBiome6_Desert(hour, month, isRain, ms); break;
    case 7:  drawBiome7_Lighthouse(hour, month, isRain, ms); break;
    case 8:  drawBiome8_Village(hour, month, isRain, ms); break;
    case 9:  drawBiome9_ForestGlade(hour, month, isRain, ms); break;
    default: drawBiome10_Space(hour, ms); break;
  }

  if (isRain && biome != 2 && biome != 6 && biome != 10) {
    uint8_t season = getPostcardSeason(month);
    for (int i = 0; i < 22; i++) {
      int rx = (i * 31 + (ms / 25)) % 240, ry = (i * 23 + (ms / 15)) % 230;
      if (season == 0) spr.fillRect(rx, ry, 2, 2, 0xFFFF);
      else             spr.drawLine(rx, ry, rx - 2, ry + 5, 0x8DFD);
    }
  }
}

void drawLivePostcardPage() {
  uint32_t ms = millis();
  if (lastPostcardAutoSwitch == 0) lastPostcardAutoSwitch = ms;

  if (forcedHolidayCode == 0 && (ms - lastPostcardAutoSwitch >= POSTCARD_AUTO_INTERVAL_MS)) {
    lastPostcardAutoSwitch = ms;
    biomeIndex = getNextUniqueBiome();
  }

  uint8_t hour = 12, minute = 0, day = 13, month = 12;
  time_t now = time(nullptr);
  if (now >= 1600000000) {
    struct tm t; setenv("TZ", tzString.c_str(), 1); tzset(); localtime_r(&now, &t);
    hour = t.tm_hour; minute = t.tm_min; day = t.tm_mday; month = t.tm_mon + 1;
  } else {
    hour = ((ms / 3333UL) % 24); minute = (ms / 55UL) % 60;
  }
  bool isRain = (forcedWeather >= 0) ? (forcedWeather == 1) : (!isOfflineMode && weatherMain == "Rain");
  drawLivePostcardScene((uint8_t)biomeIndex, hour, minute, day, month, isRain);
}
#undef spr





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
<button class='tama' style='grid-column:span 2' onclick="cmd('page=16')">16. Живая открытка (11)</button>
<button class='mute' onclick="cmd('saver=1')">Заставка (15)</button>
<button onclick="cmd('hol=1')">Новый год</button>
<button onclick="cmd('hol=2')">Рождество</button>
<button onclick="cmd('hol=3')">23 Февраля</button>
<button onclick="cmd('hol=4')">8 Марта</button>
<button onclick="cmd('hol=5')">1 Мая</button>
<button onclick="cmd('hol=6')">9 Мая</button>
</div><div class='title' style='margin-top:10px'>Тест открытки: Сутки, Сезон, Погода</div>
<div class='grid' style='grid-template-columns:1fr 1fr 1fr 1fr;margin-bottom:6px'>
<button onclick="cmd('p_time=1')">Утро</button>
<button onclick="cmd('p_time=2')">День</button>
<button onclick="cmd('p_time=3')">Вечер</button>
<button onclick="cmd('p_time=0')">Ночь</button>
<button onclick="cmd('p_sea=0')">Зима</button>
<button onclick="cmd('p_sea=1')">Весна</button>
<button onclick="cmd('p_sea=2')">Лето</button>
<button onclick="cmd('p_sea=3')">Осень</button>
</div><div class='grid3'>
<button onclick="cmd('p_wth=0')">Ясно</button>
<button onclick="cmd('p_wth=1')">Осадки</button>
<button class='accent' onclick="cmd('p_auto=1')">Авто (Реал)</button>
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

  if (server.hasArg("tap")) {
    int tCount = server.arg("tap").toInt();
    if (tCount == 1)      handleSingleTapAction();
    else if (tCount == 2) handleDoubleTapAction();
    else if (tCount == 3) handleTripleTapAction();
  }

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
        clockSubMode = 0; weatherSubPage = 0; calMonthOffset = 0; dayInfoOffset = 0; sunSubPage = 0;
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
  if (server.hasArg("hol")) {
    forcedHolidayCode = (uint8_t)constrain(server.arg("hol").toInt(), 1, 6);
    currentPage = 16; playHappySound();
  }
  if (server.hasArg("p_time")) {
    forcedDayPhase = constrain(server.arg("p_time").toInt(), 0, 3);
    currentPage = 16; playTapSound();
  }
  if (server.hasArg("p_sea")) {
    forcedSeason = constrain(server.arg("p_sea").toInt(), 0, 3);
    currentPage = 16; playTapSound();
  }
  if (server.hasArg("p_wth")) {
    forcedWeather = constrain(server.arg("p_wth").toInt(), 0, 1);
    currentPage = 16; playTapSound();
  }
  if (server.hasArg("p_auto")) {
    forcedHolidayCode = 0; forcedDayPhase = -1; forcedSeason = -1; forcedWeather = -1;
    currentPage = 16; playHappySound();
  }
  if (server.hasArg("mood")) {
    currentPage = 0; triggerNextUniqueMoodAndChar();
    affectionLevel = min(100, affectionLevel + 5); savePreferences(); playTapSound();
  }
  if (server.hasArg("char")) {
    currentPage = 0; startUniqueCharacterCycle(constrain(server.arg("char").toInt(), 0, 6));
    savePreferences(); playHappySound();
  }
  if (server.hasArg("automood")) {
    autoMoodEnabled = !autoMoodEnabled; savePreferences();
    if (autoMoodEnabled) triggerNextUniqueMoodAndChar();
    playTapSound(); server.send(200, "text/plain", autoMoodEnabled ? "ON" : "OFF"); return;
  }
  if (server.hasArg("sound"))  { playRandomMelody(); }
  if (server.hasArg("bright")) { setScreenBrightness(!highBrightness); playTapSound(); }
  if (server.hasArg("mute")) {
    soundMuted = !soundMuted; savePreferences(); if (!soundMuted) playTapSound();
    server.send(200, "text/plain", soundMuted ? "MUTED" : "UNMUTED"); return;
  }
  if (server.hasArg("touch")) {
    touchLocked = !touchLocked; playTapSound();
    server.send(200, "text/plain", touchLocked ? "LOCKED" : "UNLOCKED"); return;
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
  if (server.hasArg("saver")) { isAsleep = true; lastSaverSwitchTime = now; activeSaverId = getNextUniqueSaver(15); playTapSound(); }
  if (server.hasArg("resetwifi")) {
    prefs.begin("kotbaton", false); prefs.remove("wifi_ssid"); prefs.remove("wifi_pass"); prefs.end();
    server.send(200, "text/plain", "OK"); delay(500); ESP.restart(); return;
  }
  server.send(200, "text/plain", "OK");
}
void handleWebChat() {
  lastUserInteraction = millis(); lastActivity = millis(); isAsleep = false;
  server.sendHeader("Connection", "close");
  if (server.hasArg("text")) {
    pendingChatText = server.arg("text"); pendingChatText.trim();
    if (pendingChatText.length() > 0) {
      pendingChatRequest = true; currentPage = 3; aiPageOpenedTime = millis();
      aiThought = "Думаю над ответом...";
    }
  }
  server.send(200, "text/plain", "OK");
}

void handleWebStatus() {
  server.sendHeader("Connection", "close");
  bool busy = pendingChatRequest || pendingJokeRequest || pendingCatArtRequest;
  JSONVar obj; obj["busy"] = busy; obj["text"] = aiThought; obj["error"] = lastAiError;
  server.send(200, "application/json", JSON.stringify(obj));
}

void handleCustomArt() {
  lastUserInteraction = millis(); lastActivity = millis(); isAsleep = false;
  server.sendHeader("Connection", "close");
  if (server.hasArg("prompt")) {
    pendingCustomArtPrompt = server.arg("prompt"); pendingCustomArtPrompt.trim();
    currentPage = 4; pendingCatArtRequest = true;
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
  String k = server.hasArg("key") ? server.arg("key") : ""; k.trim();
  aiProvider = prov; aiApiKey = k; gigaAccessToken = "";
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
  newCity.trim(); newTz.trim();
  if (newCity.length() > 0) {
    cityName = newCity; if (newTz.length() > 0) tzString = newTz;
    cachedCoordsCity = "";
    prefs.begin("kotbaton", false); prefs.putString("city", cityName); prefs.putString("tz", tzString); prefs.end();
    setenv("TZ", tzString.c_str(), 1); tzset();
    getWeatherAndForecast(); lastWeatherUpdate = millis();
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
    if (s.length() > 0) opts += "<option value='" + htmlEscape(s) + "'>" + htmlEscape(s) + " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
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
    prefs.begin("kotbaton", false); prefs.putString("wifi_ssid", s); prefs.putString("wifi_pass", p); prefs.end();
    playHappySound();
    server.send(200, "text/plain; charset=utf-8", "OK"); delay(800); ESP.restart();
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
  else if (currentPage == 16)   { forcedHolidayCode = 0; biomeIndex = getNextUniqueBiome(); lastPostcardAutoSwitch = millis(); playTapSound(); }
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
  biomeIndex = getNextUniqueBiome();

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
