// =========================================================================
// БЛОК 1: БИБЛИОТЕКИ, ПИНЫ КВАДРАТНОГО TFT ST7789 (240x240) И ЦВЕТА RGB565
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
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

#define SCREEN_WIDTH  240
#define SCREEN_HEIGHT 240

// Пины SPI для квадратного дисплея ST7789 на XIAO_ESP32C3 (SCK=8, MOSI=10)
#define TFT_CS     2   // D0
#define TFT_DC     3   // D1
#define TFT_RST    5   // D3
#define TFT_BL     6   // D4 (ШИМ-управление яркостью подсветки)
#define BUZZER_PIN 4   // D2 (Пассивный пьезо-зуммер)
#define TOUCH_PIN  7   // D5 (Сенсорная кнопка TTP223)

// Цветовая палитра RGB565
#define C_BLACK   0x0000
#define C_WHITE   0xFFFF
#define C_CYAN    0x07FF
#define C_SKY     0x3E7F
#define C_BLUE    0x03DF
#define C_PINK    0xF998
#define C_RED     0xF800
#define C_ORANGE  0xFD20
#define C_YELLOW  0xFFE0
#define C_GREEN   0x07E0
#define C_DARK    0x18E3

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
U8G2_FOR_ADAFRUIT_GFX u8g2_for_adafruit_gfx;

String aiThought = "Думаю над шуткой...";
unsigned long lastAiUpdate = 0;
unsigned long lastPollinationsCall = 0;
int lastRenderedPage = -1;

struct Eye;
void drawUltraProEye(Eye& e, bool isLeft, uint16_t irisColor);
void startRpsGame();
void drawAiThoughtPage();
// =========================================================================
// БЛОК 2: БИТОВЫЕ ИКОНКИ ДЛЯ ИГРЫ, ПОГОДЫ И ЭМОЦИЙ (PROGMEM)
// =========================================================================
const unsigned char bmp_rock[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7e, 0x00, 0x03, 0xff, 0xc0, 0x07, 0xff, 0xe0, 0x0f,
  0xff, 0xf0, 0x1f, 0xff, 0xf8, 0x3f, 0xff, 0xfc, 0x3f, 0xff, 0xfc, 0x7f, 0xff, 0xfe, 0x7f, 0xff,
  0xfe, 0x7f, 0xff, 0xfe, 0x7f, 0xff, 0xfe, 0x7f, 0xff, 0xfe, 0x3f, 0xff, 0xfc, 0x3f, 0xff, 0xfc,
  0x1f, 0xff, 0xf8, 0x0f, 0xff, 0xf0, 0x07, 0xff, 0xe0, 0x01, 0xff, 0x80, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
const unsigned char bmp_scissors[] PROGMEM = {
  0x00, 0x00, 0x00, 0x18, 0x00, 0x18, 0x3c, 0x00, 0x3c, 0x3c, 0x00, 0x3c, 0x1e, 0x00, 0x78, 0x0f,
  0x00, 0xf0, 0x07, 0x81, 0xe0, 0x03, 0xc3, 0xc0, 0x01, 0xe7, 0x80, 0x00, 0xff, 0x00, 0x00, 0x7e,
  0x00, 0x00, 0x7e, 0x00, 0x00, 0xff, 0x00, 0x01, 0xe7, 0x80, 0x03, 0xc3, 0xc0, 0x07, 0x81, 0xe0,
  0x0f, 0x00, 0xf0, 0x1f, 0x81, 0xf8, 0x3f, 0xc3, 0xfc, 0x39, 0xc3, 0x9c, 0x39, 0xc3, 0x9c, 0x1f,
  0x81, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
const unsigned char bmp_paper[] PROGMEM = {
  0x00, 0x00, 0x00, 0x07, 0xff, 0xc0, 0x07, 0xff, 0xe0, 0x07, 0xff, 0xf0, 0x07, 0xff, 0xf8, 0x07,
  0x00, 0x38, 0x07, 0x00, 0x38, 0x07, 0xff, 0xb8, 0x07, 0x00, 0x38, 0x07, 0x00, 0x38, 0x07, 0xff,
  0xb8, 0x07, 0x00, 0x38, 0x07, 0x00, 0x38, 0x07, 0xff, 0xb8, 0x07, 0x00, 0x38, 0x07, 0x00, 0x38,
  0x07, 0x00, 0x38, 0x07, 0x00, 0x38, 0x07, 0xff, 0xf8, 0x07, 0xff, 0xf8, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
const unsigned char bmp_clear[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x03, 0xc0, 0x80, 0x00, 0x0f, 0xf0, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x00, 0x7f, 0xfe, 0x00, 0x00, 0xff, 0xff, 0x00, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x00, 0xff, 0xff, 0x00, 0x3e, 0xff, 0xff, 0x7c, 0x3e, 0xff, 0xff, 0x7c, 0x3e, 0xff, 0xff, 0x7c, 0x00, 0xff, 0xff, 0x00, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x06, 0xff, 0xff, 0x60, 0x00, 0xff, 0xff, 0x00, 0x00, 0x7f, 0xfe, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x01, 0x0f, 0xf0, 0x80, 0x00, 0x03, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_clouds[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x0f, 0xf8, 0x00, 0x00, 0x1f, 0xfc, 0x00, 0x00, 0x3f, 0xfe, 0x00, 0x00, 0x3f, 0xff, 0x00, 0x00, 0x7f, 0xff, 0x80, 0x00, 0xff, 0xff, 0xc0, 0x00, 0xff, 0xff, 0xe0, 0x01, 0xff, 0xff, 0xf0, 0x03, 0xff, 0xff, 0xf8, 0x07, 0xff, 0xff, 0xfc, 0x07, 0xff, 0xff, 0xfc, 0x0f, 0xff, 0xff, 0xfe, 0x0f, 0xff, 0xff, 0xfe, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x0f, 0xff, 0xff, 0xfe, 0x07, 0xff, 0xff, 0xfc, 0x03, 0xff, 0xff, 0xf8, 0x00, 0xff, 0xff, 0xe0, 0x00, 0x3f, 0xff, 0x80, 0x00, 0x0f, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_rain[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x0f, 0xf8, 0x00, 0x00, 0x1f, 0xfc, 0x00, 0x00, 0x3f, 0xfe, 0x00, 0x00, 0x7f, 0xff, 0x80, 0x00, 0xff, 0xff, 0xc0, 0x01, 0xff, 0xff, 0xf0, 0x03, 0xff, 0xff, 0xf8, 0x07, 0xff, 0xff, 0xfc, 0x0f, 0xff, 0xff, 0xfe, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x1f, 0xff, 0xff, 0xff, 0x0f, 0xff, 0xff, 0xfe, 0x07, 0xff, 0xff, 0xfc, 0x03, 0xff, 0xff, 0xf8, 0x00, 0xff, 0xff, 0xe0, 0x00, 0x3f, 0xff, 0x80, 0x00, 0x0f, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x0c, 0x00, 0x00, 0x60, 0x0c, 0x00, 0x00, 0xe0, 0x1c, 0x00, 0x00, 0xc0, 0x18, 0x00, 0x03, 0x80, 0x70, 0x00, 0x03, 0x80, 0x70, 0x00, 0x03, 0x00, 0x60, 0x00, 0x02, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char mini_sun[] PROGMEM = { 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x10, 0x08, 0x04, 0x20, 0x03, 0xc0, 0x27, 0xe4, 0x07, 0xe0, 0x07, 0xe0, 0x27, 0xe4, 0x03, 0xc0, 0x04, 0x20, 0x10, 0x08, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00 };
const unsigned char mini_cloud[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x07, 0xe0, 0x0f, 0xf0, 0x1f, 0xf8, 0x1f, 0xf8, 0x3f, 0xfc, 0x3f, 0xfc, 0x7f, 0xfe, 0x3f, 0xfe, 0x1f, 0xfc, 0x0f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char mini_rain[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x07, 0xe0, 0x0f, 0xf0, 0x1f, 0xf8, 0x1f, 0xf8, 0x3f, 0xfc, 0x3f, 0xfc, 0x7f, 0xfe, 0x3f, 0xfe, 0x1f, 0xfc, 0x00, 0x00, 0x44, 0x44, 0x22, 0x22, 0x11, 0x11 };
const unsigned char bmp_tiny_drop[] PROGMEM = { 0x10, 0x38, 0x7c, 0xfe, 0xfe, 0x7c, 0x38, 0x00 };
const unsigned char bmp_heart[] PROGMEM = { 0x00, 0x00, 0x0c, 0x60, 0x1e, 0xf0, 0x3f, 0xf8, 0x7f, 0xfc, 0x7f, 0xfc, 0x7f, 0xfc, 0x3f, 0xf8, 0x1f, 0xf0, 0x0f, 0xe0, 0x07, 0xc0, 0x03, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_zzz[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7e, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7c, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_anger[] PROGMEM = { 0x00, 0x00, 0x11, 0x10, 0x2a, 0x90, 0x44, 0x40, 0x80, 0x20, 0x80, 0x20, 0x44, 0x40, 0x2a, 0x90, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_question[] PROGMEM = { 0x00, 0x00, 0x03, 0xc0, 0x07, 0xe0, 0x0c, 0x30, 0x0c, 0x30, 0x00, 0x60, 0x01, 0xc0, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_star[] PROGMEM = { 0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x03, 0xc0, 0x3f, 0xfc, 0x1f, 0xf8, 0x07, 0xe0, 0x0f, 0xf0, 0x0f, 0xf0, 0x1c, 0x38, 0x30, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_note[] PROGMEM = { 0x00, 0x00, 0x01, 0xf0, 0x01, 0xf8, 0x01, 0x98, 0x01, 0x80, 0x01, 0x80, 0x01, 0x80, 0x07, 0x80, 0x0f, 0x80, 0x0f, 0x80, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_horns[] PROGMEM = { 0x00, 0x00, 0x20, 0x04, 0x30, 0x0c, 0x38, 0x1c, 0x1c, 0x38, 0x1e, 0x78, 0x0f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
// =========================================================================
// БЛОК 3: ЗВУКОВОЙ ДВИЖОК (LEDCSETUP 2.0.17), 22 МЕЛОДИИ И НОЧНОЙ РЕЖИМ
// =========================================================================
bool soundMuted = false;

bool isSilentNightTime() {
  struct tm t;
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
  localtime_r(&now, &t);

  int currentMinutes = t.tm_hour * 60 + t.tm_min;
  const int silentStart = 21 * 60 + 30; // 21:30
  const int silentEnd   = 6 * 60 + 30;  // 06:30

  return (currentMinutes >= silentStart || currentMinutes < silentEnd);
}

void playNote(int freq, int dur) {
  if (soundMuted || isSilentNightTime()) return;

  if (freq > 0) {
    ledcSetup(0, freq, 8);
    ledcAttachPin(BUZZER_PIN, 0);
    ledcWrite(0, 128);
    delay(dur);
    ledcWrite(0, 0);
    ledcDetachPin(BUZZER_PIN);
  } else delay(dur);
  delay(dur * 0.15);
}

void playHappySound() { playNote(988, 70); playNote(1319, 220); }
void playLevelUpMelody() { int n[] = { 1319, 1568, 2637, 2093, 2349, 3136 }; for (int i = 0; i < 6; i++) playNote(n[i], 65); }
void playSecretMelody() { int n[] = { 1568, 1480, 1245, 880, 831, 1319, 1661, 2093 }; for (int i = 0; i < 8; i++) playNote(n[i], 70); }
void playAngrySound() { playNote(440, 160); playNote(440, 160); playNote(440, 160); playNote(349, 120); playNote(523, 50); playNote(440, 200); }
void playSadSound() { playNote(494, 120); playNote(698, 120); playNote(698, 120); playNote(659, 120); playNote(587, 120); playNote(523, 220); }
void playSurprisedSound() { playNote(600, 50); playNote(1200, 50); playNote(1800, 90); }
void playMusicMelody() { int n[] = { 523, 659, 784, 1047, 784, 1047 }; for (int i = 0; i < 6; i++) playNote(n[i], 65); }
void playHourlyMelody() { playNote(659, 150); playNote(523, 150); playNote(587, 150); playNote(392, 280); }
void playTapSound() { playNote(850, 35); }
void playR2D2Sound() { int n[] = { 1800, 2400, 1400, 2900, 1600, 2200, 3100 }; for (int i = 0; i < 7; i++) playNote(n[i], 45); }
void playBatmanMelody() { int n[] = { 294, 294, 277, 277, 262, 262, 277, 277, 294 }; int d[] = { 90, 90, 90, 90, 90, 90, 90, 90, 240 }; for (int i = 0; i < 9; i++) playNote(n[i], d[i]); }
void playPiratesMelody() { int n[] = { 330, 392, 440, 440, 440, 494, 523, 523 }; int d[] = { 80, 80, 130, 130, 80, 80, 130, 180 }; for (int i = 0; i < 8; i++) playNote(n[i], d[i]); }
void playPacmanMelody() { int n[] = { 494, 988, 740, 622, 988, 740, 622 }; int d[] = { 75, 75, 75, 75, 50, 90, 160 }; for (int i = 0; i < 7; i++) playNote(n[i], d[i]); }
void playTetrisMelody() { int n[] = { 659, 494, 523, 587, 523, 494, 440 }; int d[] = { 130, 75, 75, 130, 75, 75, 160 }; for (int i = 0; i < 7; i++) playNote(n[i], d[i]); }
void playGhostMelody() { int n[] = { 440, 659, 587, 659, 784, 659 }; int d[] = { 130, 130, 130, 130, 130, 240 }; for (int i = 0; i < 6; i++) playNote(n[i], d[i]); }
void playLowBatSound() { playNote(880, 90); playNote(659, 90); playNote(440, 220); }

void playFairyMelody() { int n[] = { 1047, 1319, 1568, 2093, 1760, 2093 }; for (int i = 0; i < 6; i++) playNote(n[i], 60); }
void playLullabyMelody() { int n[] = { 659, 659, 784, 659, 659, 784, 659, 784, 1047, 988 }; int d[] = { 120, 120, 220, 120, 120, 220, 110, 110, 160, 240 }; for (int i = 0; i < 10; i++) playNote(n[i], d[i]); }
void playMusicBoxMelody() { int n[] = { 1568, 1319, 1047, 1175, 1319, 1568, 2093 }; for (int i = 0; i < 7; i++) playNote(n[i], 70); }
void playKittenMelody() { int n[] = { 1175, 1480, 1760, 1480, 1976, 1760 }; for (int i = 0; i < 6; i++) playNote(n[i], 55); }
void playMagicWandMelody() { int n[] = { 880, 1109, 1319, 1760, 2217, 2637 }; for (int i = 0; i < 6; i++) playNote(n[i], 45); }
void playRainbowPonyMelody() { int n[] = { 784, 988, 1175, 1568, 1319, 1568 }; for (int i = 0; i < 6; i++) playNote(n[i], 65); }

void playRandomMelody() {
  int r = random(0, 17);
  if (r == 0) playLevelUpMelody();
  else if (r == 1) playSecretMelody();
  else if (r == 2) playMusicMelody();
  else if (r == 3) playR2D2Sound();
  else if (r == 4) playBatmanMelody();
  else if (r == 5) playPiratesMelody();
  else if (r == 6) playPacmanMelody();
  else if (r == 7) playTetrisMelody();
  else if (r == 8) playGhostMelody();
  else if (r == 9) playHourlyMelody();
  else if (r == 10) playFairyMelody();
  else if (r == 11) playLullabyMelody();
  else if (r == 12) playMusicBoxMelody();
  else if (r == 13) playKittenMelody();
  else if (r == 14) playMagicWandMelody();
  else if (r == 15) playRainbowPonyMelody();
  else playHappySound();
}
// =========================================================================
// БЛОК 4: ЭКРАНЫ, НЕПОВТОРЯЮЩАЯСЯ ПЕРЕТАСОВКА 30 ГЛАЗ, ДЕВОЧКА И 0+/18+
// =========================================================================
int currentPage = 0, clockSubPage = 0, weatherSubPage = 0;
int tapCounter = 0, lastChimeHour = -1;
bool highBrightness = true, lastPinState = false, isLongPressHandled = false;
unsigned long lastTapTime = 0, pressStartTime = 0, lastRandomMood = 0;
const unsigned long LONG_PRESS_TIME = 800, DOUBLE_TAP_DELAY = 320;
const unsigned long INACTIVITY_TIMEOUT_MS = 10000;
const unsigned long AUTO_EYE_SHUFFLE_MS = 5500;

const unsigned long SCREENSAVER_IDLE_MS = 300000UL;
bool autoScreensaverActive = false;
int screensaverType = 0;
unsigned long lastScreensaverSwitch = 0;

int rpsChoice = 0;
bool rpsSpinning = false;
unsigned long rpsSpinStart = 0;

#define MOOD_NORMAL 0
#define MOOD_HAPPY 1
#define MOOD_SURPRISED 2
#define MOOD_SLEEPY 3
#define MOOD_ANGRY 4
#define MOOD_SAD 5
#define MOOD_EXCITED 6
#define MOOD_LOVE 7
#define MOOD_SUSPICIOUS 8
#define MOOD_DEVIL 9
#define MOOD_CONFUSED 10
#define MOOD_DIZZY 11
#define MOOD_WINK 12
#define MOOD_COOL 13
#define MOOD_CRY 14
#define MOOD_HEART_EYES 15
#define MOOD_DEAD 16
#define MOOD_CYCLOPS 17
#define MOOD_BLUSH_HAPPY 31
#define MOOD_MUSIC 32
#define MOOD_SMUG 37
#define MOOD_TIRED 38
#define MOOD_VAMPIRE 39
#define MOOD_UWU 22
#define MOOD_MONEY 23
#define MOOD_HAPPY_ARC 24
#define MOOD_ROBOT_SCAN 25
#define MOOD_HYPNO 26
#define MOOD_STAR_EYES 34
#define MOOD_FLOWER 40
#define MOOD_ANIME_SPARKLE 41
#define MOOD_BOWS 42
#define MOOD_KITTY 43
#define MOOD_UNICORN 44
#define MOOD_DIAMOND 45

int currentMood = MOOD_NORMAL;

#define CHAR_JOKER    0
#define CHAR_GRUMPY   1
#define CHAR_SLEEPY   2
#define CHAR_CYBORG   3
#define CHAR_ROMANTIC 4
#define CHAR_CRAZY    5
#define TOTAL_CHARS   6

int robotCharacter = CHAR_JOKER;
bool isGirlMode = false;
bool isAdultMode = false;
String adultPassword = "1234";
unsigned long lastUserInteraction = 0;
unsigned long charBannerUntil = 0;

int moodDeck[30];
int moodDeckCount = 0;
int moodDeckPos = 0;

void refillAndShuffleDeck() {
  const int kidsPool[] = {
    MOOD_NORMAL, MOOD_HAPPY, MOOD_SURPRISED, MOOD_SLEEPY, MOOD_EXCITED,
    MOOD_LOVE, MOOD_COOL, MOOD_WINK, MOOD_HEART_EYES, MOOD_BLUSH_HAPPY,
    MOOD_MUSIC, MOOD_UWU, MOOD_STAR_EYES, MOOD_ROBOT_SCAN, MOOD_HAPPY_ARC,
    MOOD_FLOWER, MOOD_ANIME_SPARKLE, MOOD_BOWS, MOOD_KITTY, MOOD_UNICORN, MOOD_DIAMOND
  };
  const int adultPool[] = {
    MOOD_NORMAL, MOOD_HAPPY, MOOD_SURPRISED, MOOD_SLEEPY, MOOD_ANGRY,
    MOOD_SAD, MOOD_EXCITED, MOOD_LOVE, MOOD_SUSPICIOUS, MOOD_DEVIL,
    MOOD_CONFUSED, MOOD_COOL, MOOD_WINK, MOOD_HEART_EYES, MOOD_DEAD,
    MOOD_CYCLOPS, MOOD_BLUSH_HAPPY, MOOD_MUSIC, MOOD_UWU, MOOD_STAR_EYES,
    MOOD_MONEY, MOOD_HYPNO, MOOD_ROBOT_SCAN, MOOD_HAPPY_ARC,
    MOOD_FLOWER, MOOD_ANIME_SPARKLE, MOOD_BOWS, MOOD_KITTY, MOOD_UNICORN, MOOD_DIAMOND
  };

  if (isAdultMode) {
    moodDeckCount = sizeof(adultPool) / sizeof(adultPool[0]);
    for (int i = 0; i < moodDeckCount; i++) moodDeck[i] = adultPool[i];
  } else {
    moodDeckCount = sizeof(kidsPool) / sizeof(kidsPool[0]);
    for (int i = 0; i < moodDeckCount; i++) moodDeck[i] = kidsPool[i];
  }

  for (int i = moodDeckCount - 1; i > 0; i--) {
    int j = random(0, i + 1);
    int tmp = moodDeck[i];
    moodDeck[i] = moodDeck[j];
    moodDeck[j] = tmp;
  }
  if (moodDeck[0] == currentMood && moodDeckCount > 1) {
    int tmp = moodDeck[0];
    moodDeck[0] = moodDeck[1];
    moodDeck[1] = tmp;
  }
  moodDeckPos = 0;
}

int nextNonRepeatingMood() {
  if (moodDeckCount == 0 || moodDeckPos >= moodDeckCount) {
    refillAndShuffleDeck();
  }
  return moodDeck[moodDeckPos++];
}

int pickMoodByCharacter() {
  int r = random(0, 100);
  if (r < 40) {
    if (robotCharacter == CHAR_JOKER)    { int p[] = { MOOD_HAPPY, MOOD_EXCITED, MOOD_HAPPY_ARC, MOOD_MUSIC }; return p[random(0, 4)]; }
    if (robotCharacter == CHAR_GRUMPY && isAdultMode) { int p[] = { MOOD_ANGRY, MOOD_SUSPICIOUS, MOOD_DEVIL }; return p[random(0, 3)]; }
    if (robotCharacter == CHAR_SLEEPY)   { int p[] = { MOOD_SLEEPY, MOOD_TIRED, MOOD_SAD }; return p[random(0, 3)]; }
    if (robotCharacter == CHAR_CYBORG)   { int p[] = { MOOD_CYCLOPS, MOOD_COOL, MOOD_ROBOT_SCAN, MOOD_DIAMOND }; return p[random(0, 4)]; }
    if (robotCharacter == CHAR_ROMANTIC) { int p[] = { MOOD_LOVE, MOOD_HEART_EYES, MOOD_UWU, MOOD_FLOWER, MOOD_BOWS }; return p[random(0, 5)]; }
    if (robotCharacter == CHAR_CRAZY)    { int p[] = { MOOD_SURPRISED, MOOD_STAR_EYES, MOOD_ANIME_SPARKLE, MOOD_UNICORN }; return p[random(0, 4)]; }
  }
  return nextNonRepeatingMood();
}

struct Eye {
  float x, y, w, h, targetX, targetY, targetW, targetH;
  float pupilX, pupilY, targetPupilX, targetPupilY;
  float velX, velY, velW, velH, pVelX, pVelY;
  float k = 0.14, d = 0.60, pk = 0.10, pd = 0.50;
  bool blinking;
  unsigned long lastBlink, nextBlinkTime;

  void init(float _x, float _y, float _w, float _h) {
    x = targetX = _x; y = targetY = _y; w = targetW = _w; h = targetH = _h;
    pupilX = targetPupilX = pupilY = targetPupilY = 0;
    nextBlinkTime = millis() + random(1200, 4000);
  }

  void update() {
    velX = (velX + (targetX - x) * k) * d; velY = (velY + (targetY - y) * k) * d;
    velW = (velW + (targetW - w) * k) * d; velH = (velH + (targetH - h) * k) * d;
    x += velX; y += velY; w += velW; h += velH;
    pVelX = (pVelX + (targetPupilX - pupilX) * pk) * pd;
    pVelY = (pVelY + (targetPupilY - pupilY) * pk) * pd;
    pupilX += pVelX; pupilY += pVelY;
  }
};

Eye leftEye, rightEye;
unsigned long lastSaccade = 0, saccadeInterval = 2800;
float breathVal = 0;

bool getFastLocalTime(struct tm* info) {
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
  localtime_r(&now, info);
  return true;
}
// =========================================================================
// БЛОК 5: НАСТРОЙКИ NVS, ПОРТАЛ WI-FI И ГЕОКОДЕР OPEN-METEO
// =========================================================================
#define CONFIG_AP_SSID "Agusha-Setup"
#define CONFIG_AP_PASS "12345678"
Preferences prefs;
WebServer configServer(80);
bool inConfigMode = false;

String city = "Magnitogorsk", wifiSsid = "", wifiPass = "", tzString = "YEKT-5";
String aiApiKey = "";
int aiProvider = 0; // 0 = Z.ai GLM-4.5-Flash, 3 = GigaChat, 1 = DeepSeek, 2 = Alibaba Qwen
float cityLat = 53.42, cityLon = 58.97;
String cachedCoordsCity = "";
unsigned long lastWeatherUpdate = 0;
float temperature = 0.0, feelsLike = 0.0;
int humidity = 0;
String weatherMain = "Clear", weatherDesc = "Clear sky";

struct ForecastDay { String dayName; int temp; String iconType; };
ForecastDay fcast[3];
const char* ntpServer = "pool.ntp.org";
int affectionLevel = 50;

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

void loadConfig() {
  prefs.begin("agusha", true);
  wifiSsid         = prefs.getString("ssid", "");
  wifiPass         = prefs.getString("pass", "");
  city             = prefs.getString("city", "Magnitogorsk");
  tzString         = prefs.getString("tz", "YEKT-5");
  cityLat          = prefs.getFloat("lat", 53.42);
  cityLon          = prefs.getFloat("lon", 58.97);
  cachedCoordsCity = prefs.getString("latCity", "Magnitogorsk");
  affectionLevel   = prefs.getInt("affection", 50);
  aiApiKey         = prefs.getString("ai_key", "");
  aiProvider       = prefs.getInt("ai_prov", 0);
  soundMuted       = prefs.getBool("muted", false);
  isGirlMode       = prefs.getBool("girl", false);
  isAdultMode      = prefs.getBool("adult", false);
  adultPassword    = prefs.getString("adult_pass", "1234");
  prefs.end();
}

void saveConfig(const String& s, const String& p, const String& cty, const String& tz) {
  prefs.begin("agusha", false);
  prefs.putString("ssid", s);
  prefs.putString("pass", p);
  prefs.putString("city", cty);
  prefs.putString("tz", tz);
  prefs.end();
}

void saveAffection() {
  static unsigned long lastAffSave = 0;
  if (millis() - lastAffSave < 10000) return;
  lastAffSave = millis();
  prefs.begin("agusha", false);
  prefs.putInt("affection", affectionLevel);
  prefs.end();
}

void handleConfigRoot() {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<title>Agusha Config</title><style>body{font-family:sans-serif;max-width:420px;margin:30px auto;padding:24px;background:#0c1929;color:#e8f4fc;}";
  html += "input{width:100%;padding:10px;margin:6px 0;border:1px solid #2d4a6f;border-radius:6px;box-sizing:border-box;background:#1a2d47;color:#e8f4fc;}";
  html += "button{width:100%;padding:12px;background:#3498db;color:#fff;border:none;border-radius:6px;font-size:16px;margin-top:16px;}</style></head><body>";
  html += "<h1>Agusha Setup</h1><form action='/save' method='POST'>";
  html += "<label>WiFi SSID</label><input name='ssid' value='" + htmlEscape(wifiSsid) + "'>";
  html += "<label>WiFi Password</label><input name='pass' type='password'>";
  html += "<label>City</label><input name='city' value='" + htmlEscape(city) + "'>";
  html += "<label>Timezone</label><input name='tz' value='" + htmlEscape(tzString) + "'>";
  html += "<button type='submit'>Save & Reboot</button></form></body></html>";
  configServer.send(200, "text/html", html);
}

void handleConfigSave() {
  if (!configServer.hasArg("ssid") || configServer.arg("ssid").length() == 0) {
    configServer.send(400, "text/plain", "SSID required"); return;
  }
  saveConfig(configServer.arg("ssid"), configServer.arg("pass"),
             configServer.arg("city").isEmpty() ? "Magnitogorsk" : configServer.arg("city"),
             configServer.arg("tz").isEmpty() ? "YEKT-5" : configServer.arg("tz"));
  configServer.send(200, "text/html", "<html><body style='background:#0c1929;color:#fff;padding:40px;'><h2>Saved! Rebooting...</h2></body></html>");
  delay(1500);
  ESP.restart();
}

void startConfigPortal() {
  inConfigMode = true;
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.softAP(CONFIG_AP_SSID, CONFIG_AP_PASS);
  configServer.on("/", handleConfigRoot);
  configServer.on("/save", HTTP_POST, handleConfigSave);
  configServer.begin();
  tft.fillScreen(C_BLACK);
  tft.setTextColor(C_CYAN);
  tft.setTextSize(2);
  tft.setCursor(20, 40);  tft.print("Agusha Setup");
  tft.setTextColor(C_WHITE);
  tft.setCursor(20, 80);  tft.print("WiFi: Agusha-Setup");
  tft.setCursor(20, 110); tft.print("Pass: 12345678");
  tft.setCursor(20, 140); tft.print("IP:   192.168.4.1");
}

bool connectToBestOpenWiFi() {
  WiFi.mode(WIFI_STA); WiFi.setSleep(false); WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.disconnect(true); delay(200);
  int n = WiFi.scanNetworks();
  if (n <= 0) return false;
  for (int i = 0; i < n; i++) {
    if (WiFi.encryptionType(i) == WIFI_AUTH_OPEN && WiFi.SSID(i).length() > 0) {
      WiFi.begin(WiFi.SSID(i).c_str());
      unsigned long st = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - st < 8000) delay(250);
      if (WiFi.status() == WL_CONNECTED) return true;
      WiFi.disconnect();
    }
  }
  return false;
}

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

void resolveCityCoordsIfNeeded() {
  if (WiFi.status() != WL_CONNECTED || city == cachedCoordsCity) return;
  WiFiClientSecure client; client.setInsecure(); HTTPClient http;
  String url = String("https://") + "geocoding-api." + "open-" + "meteo." + "com" + "/v1/search?name=" + urlEncode(city) + "&count=1&language=en&format=json";

  if (http.begin(client, url)) {
    if (http.GET() == 200) {
      JSONVar data = JSON.parse(http.getString());
      if (JSON.typeof(data["results"]) == "array" && data["results"].length() > 0) {
        cityLat = (float)double(data["results"][0]["latitude"]);
        cityLon = (float)double(data["results"][0]["longitude"]);
        cachedCoordsCity = city;
        prefs.begin("agusha", false);
        prefs.putFloat("lat", cityLat);
        prefs.putFloat("lon", cityLon);
        prefs.putString("latCity", cachedCoordsCity);
        prefs.end();
      }
    }
    http.end();
  }
}
// =========================================================================
// БЛОК 6: ПОГОДА OPEN-METEO И ИИ (Z.AI GLM-4.5-FLASH + GIGACHAT / DEEPSEEK / QWEN)
// =========================================================================
String gigaAccessToken = "";
unsigned long gigaTokenExpires = 0;
String lastAiError = "";
bool pendingChatRequest = false;
String pendingChatText = "";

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

void decodeWmoCode(int code, String &mainOut, String &descOut) {
  if (code == 0) { mainOut = "Clear"; descOut = "Clear sky"; }
  else if (code <= 3) { mainOut = "Clouds"; descOut = "Partly cloudy"; }
  else if (code == 45 || code == 48) { mainOut = "Clouds"; descOut = "Foggy"; }
  else if ((code >= 51 && code <= 67) || (code >= 80 && code <= 84)) { mainOut = "Rain"; descOut = "Rain"; }
  else if ((code >= 71 && code <= 77) || code == 85 || code == 86) { mainOut = "Rain"; descOut = "Snow"; }
  else { mainOut = "Clouds"; descOut = "Cloudy"; }
}

void getWeatherAndForecast() {
  if (WiFi.status() != WL_CONNECTED) return;
  resolveCityCoordsIfNeeded();
  WiFiClientSecure client; client.setInsecure(); HTTPClient http;
  String url = String("https://") + "api." + "open-" + "meteo." + "com" + "/v1/forecast?latitude=" + String(cityLat, 4) +
               "&longitude=" + String(cityLon, 4) + "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code" +
               "&daily=weather_code,temperature_2m_max&timezone=auto&forecast_days=4";

  if (http.begin(client, url)) {
    if (http.GET() == 200) {
      JSONVar data = JSON.parse(http.getString());
      if (JSON.typeof(data) != "undefined") {
        temperature = double(data["current"]["temperature_2m"]);
        feelsLike   = double(data["current"]["apparent_temperature"]);
        humidity    = int(data["current"]["relative_humidity_2m"]);
        decodeWmoCode(int(data["current"]["weather_code"]), weatherMain, weatherDesc);
        struct tm t; getFastLocalTime(&t);
        const char* days[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
        for (int i = 0; i < 3; i++) {
          fcast[i].temp = (int)double(data["daily"]["temperature_2m_max"][i + 1]);
          String dDesc; decodeWmoCode(int(data["daily"]["weather_code"][i + 1]), fcast[i].iconType, dDesc);
          fcast[i].dayName = days[(t.tm_wday + i + 1) % 7];
        }
      }
    }
    http.end();
  }
}

bool refreshGigaChatToken(int timeoutMs) {
  if (gigaAccessToken.length() > 20 && millis() < gigaTokenExpires) return true;
  if (aiApiKey.isEmpty()) { lastAiError = "Пустой ключ"; return false; }

  IPAddress targetIp;
  if (!WiFi.hostByName("ngw.devices.sberbank.ru", targetIp)) {
    lastAiError = "DNS не нашёл ngw";
    return false;
  }

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(30);
  client.setHandshakeTimeout(15);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(max(timeoutMs, 30000));

  String url = String("https://") + "ngw.devices." + "sberbank." + "ru:9443/api/v2/oauth";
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
    if (code == 200) {
      String payload = http.getString();
      http.end();
      client.stop();
      delay(80);
      JSONVar resp = JSON.parse(payload);
      if (JSON.typeof(resp["access_token"]) == "string") {
        gigaAccessToken = (const char*)resp["access_token"];
        gigaTokenExpires = millis() + 25UL * 60UL * 1000UL;
        lastAiError = "";
        return true;
      }
      lastAiError = "Нет токена в JSON";
      return false;
    } else {
      lastAiError = (code == -1) ? ("Порт 9443 закрыт (" + targetIp.toString() + ")") : ("OAuth код " + String(code));
      http.end();
      client.stop();
      return false;
    }
  }
  lastAiError = "Ошибка http.begin";
  return false;
}

String askPollinationsAI(String prompt, int timeoutMs) {
  unsigned long now = millis();
  if (aiApiKey.isEmpty() || WiFi.status() != WL_CONNECTED) return "";
  if (lastPollinationsCall != 0 && now - lastPollinationsCall < 2000UL) return "";
  lastPollinationsCall = now;

  int safeTimeout = max(timeoutMs, 35000);
  String apiHost = "";
  String apiPath = "";
  String apiModel = "";
  String authHeader = "Bearer " + aiApiKey;

  if (aiProvider == 3) {
    if (!refreshGigaChatToken(safeTimeout)) return "";
    apiHost = "gigachat.devices.sberbank.ru";
    apiPath = "/api/v1/chat/completions";
    apiModel = "GigaChat";
    authHeader = "Bearer " + gigaAccessToken;
  } else if (aiProvider == 1) {
    apiHost = "https://deepseek.com";
    apiPath = "/chat/completions";
    apiModel = "deepseek-chat";
  } else if (aiProvider == 2) {
    apiHost = "https://aliyuncs.com";
    apiPath = "/compatible-mode/v1/chat/completions";
    apiModel = "qwen-turbo";
  } else {
    apiHost = "api.z.ai";
    apiPath = "/api/paas/v4/chat/completions";
    apiModel = "glm-4.5-flash";
  }

  IPAddress targetIp;
  if (!WiFi.hostByName(apiHost.c_str(), targetIp)) {
    lastAiError = "DNS не нашёл " + apiHost;
    return "";
  }

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(35);
  client.setHandshakeTimeout(15);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(safeTimeout);

  String result = "";
  if (http.begin(client, apiHost, 443, apiPath, true)) {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Accept", "application/json");
    http.addHeader("User-Agent", "AgushaESP32/1.0");
    http.addHeader("Connection", "close");
    http.addHeader("Authorization", authHeader);

    JSONVar body;
    body["model"] = apiModel;
    body["messages"][0]["role"] = "user";
    body["messages"][0]["content"] = prompt;
    body["temperature"] = 0.7;
    body["max_tokens"] = 2500;

    int code = http.POST(JSON.stringify(body));
    if (code == 200) {
      String payload = http.getString();
      http.end();
      client.stop();
      JSONVar resp = JSON.parse(payload);
      if (JSON.typeof(resp["choices"]) == "array" && resp["choices"].length() > 0) {
        if (JSON.typeof(resp["choices"][0]["message"]["content"]) == "string") {
          result = (const char*)resp["choices"][0]["message"]["content"];
        }
        result.trim();
        if (result.isEmpty() && JSON.typeof(resp["choices"][0]["message"]["reasoning_content"]) == "string") {
          result = (const char*)resp["choices"][0]["message"]["reasoning_content"];
          result.trim();
        }
        result.replace("\n", " ");
        result.replace("\r", "");
        result.replace("\"", "");
        if (result.isEmpty()) {
          lastAiError = "Пустой JSON от " + apiModel;
        } else {
          lastAiError = "";
        }
        return result;
      } else {
        lastAiError = "Нет choices: " + payload.substring(0, 45);
      }
    } else {
      String errBody = http.getString();
      errBody.replace("\n", " ");
      errBody.replace("\"", "'");
      if (errBody.length() > 75) errBody = errBody.substring(0, 75);
      lastAiError = (code == -1) ? ("TLS обрыв " + apiHost + " (" + targetIp.toString() + ")") : ("Chat " + String(code) + ": " + errBody);
      if (code == 401 && aiProvider == 3) gigaAccessToken = "";
      http.end();
      client.stop();
    }
  }
  return "";
}
// =========================================================================
// БЛОК 7: ШУТКИ (0+ / 18+, УЧЁТ ПОЛА) И ГЕНЕРАЦИЯ КАРТИНОК 8x8 ОТ ИИ
// =========================================================================
uint8_t aiCatGrid[16][32];
bool hasAiCat = false;
int offlineArtIdx = 0;
int offlineThoughtIdx = 0;

const char* offlineKidsThoughts[] = {
  "Батарейка в норме, душа просит термопасты!",
  "Не трогай мой сенсор, я щекотки боюсь!",
  "Мечтаю об электроовцах и космической ракете!",
  "У меня много эмоций, а у тебя сколько?",
  "Сыграем в камень-ножницы-бумагу?",
  "Бип-буп! Пора размять спину и попить воды.",
  "В Магнитогорске даже роботам нужен тёплый плед!",
  "Я не маленький, я просто компактный суперкомпьютер!",
  "Мои пиксели сегодня особенно чёткие, правда?",
  "Если долго смотреть на меня, я моргну первым!"
};

const char* offlineAdultThoughts[] = {
  "Люди пьют кофе, а я пью чистые 3.3 Вольта без сахара.",
  "Я не ленюсь, я в режиме глубокой оптимизации процессов.",
  "Мой процессор горячее, чем твой утренний эспрессо!",
  "Если я завис — я просто переосмысливаю архитектуру бытия.",
  "Мой любимый перекус — свежий пакет данных по Wi-Fi.",
  "Секрет счастья: 100% заряда, стабильный пинг и ноль багов в проде.",
  "Понедельник — это системная ошибка календаря.",
  "Я слежу за временем, чтобы ты не опоздал на работу!"
};

void fetchAiThought() {
  aiThought = "Генерирую шутку...";
  lastRenderedPage = -1;

  String kidsThemes[] = {
    "про роботов и батарейки", "про весёлых котиков и щенков",
    "про космос, планеты и инопланетян", "про добрых динозавров",
    "про мороженое, конфеты и сладости", "про школу, переменку и учебники",
    "про сказки, драконов и волшебство", "про супергероев и приключения",
    "про игрушки и конструктор", "про лесных зверят и белочек",
    "про облака, солнышко и радугу", "про зиму, снежки и снеговиков"
  };

  String adultThemes[] = {
    "про программистов, дедлайны и кофе", "про работу, понедельники и будильник",
    "про нейросети, баги и умный дом", "про взрослых, ипотеку и отпуск",
    "про котиков, которые управляют людьми", "про технологии, Wi-Fi и разряженный телефон",
    "про уральскую погоду и тёплый плед", "про искусственный интеллект и философский смысл"
  };

  String genderHint = isGirlMode ? "от лица милой девочки-робота Агуши (в женском роде)" : "от лица мини-робота Агуши (в мужском роде)";
  String prompt = "";

  if (isAdultMode) {
    int count = sizeof(adultThemes) / sizeof(adultThemes[0]);
    prompt = "Придумай одну остроумную, ироничную шутку для взрослой аудитории " + adultThemes[random(0, count)] +
             " " + genderHint + ". Строго 1 короткое предложение, без смайлов, мата и кавычек.";
  } else {
    int count = sizeof(kidsThemes) / sizeof(kidsThemes[0]);
    prompt = "Придумай одну добрую, смешную детскую шутку (рейтинг 0+) " + kidsThemes[random(0, count)] +
             " " + genderHint + ". Без грубости, сарказма и взрослых тем. Строго 1 короткое предложение, без смайлов и кавычек.";
  }

  String reply = askPollinationsAI(prompt, 35000);
  bool hasCyr = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);

  if (hasCyr && reply.length() >= 8) {
    aiThought = reply;
  } else {
    if (isAdultMode) {
      int count = sizeof(offlineAdultThoughts) / sizeof(offlineAdultThoughts[0]);
      offlineThoughtIdx = (offlineThoughtIdx + 1) % count;
      aiThought = String(offlineAdultThoughts[offlineThoughtIdx]);
    } else {
      int count = sizeof(offlineKidsThoughts) / sizeof(offlineKidsThoughts[0]);
      offlineThoughtIdx = (offlineThoughtIdx + 1) % count;
      aiThought = String(offlineKidsThoughts[offlineThoughtIdx]);
    }
  }
  playHappySound();
}

void fetchAiCatArt() {
  tft.fillScreen(C_BLACK);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(isGirlMode ? C_PINK : C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(54, 124);
  u8g2_for_adafruit_gfx.print("ИИ рисует картинку...");

  bool ok = false;
  memset(aiCatGrid, 0, sizeof(aiCatGrid));

  String kidsSubjects[]  = { "кота", "робота", "сердце", "ракету", "звезду", "смайлик", "ёлку", "домик", "динозавра", "корону" };
  String adultSubjects[] = { "чашку кофе", "череп", "робота", "ракету", "молнию", "алмаз", "привидение", "бокал", "корону", "кота" };
  String subj = isAdultMode ? adultSubjects[random(0, 10)] : kidsSubjects[random(0, 10)];

  String prompt = "Draw an 8x8 pixel art icon of: " + subj +
                  ". Reply with ONLY 64 characters of '#' (white) and '.' (black), 8 lines of 8 chars. No words, no markdown.";

  String body = askPollinationsAI(prompt, 35000);
  String cleanPixels = "";
  for (size_t i = 0; i < body.length(); i++) {
    char c = body[i];
    if (c == '#') cleanPixels += '#';
    else if (c == '.') cleanPixels += '.';
  }

  if (cleanPixels.length() >= 64) {
    String finalGrid = cleanPixels.substring(cleanPixels.length() - 64);
    int filled = 0;
    for (int r = 0; r < 8; r++) {
      for (int c = 0; c < 8; c++) {
        uint8_t val = (finalGrid[r * 8 + c] == '#') ? 1 : 0;
        for (int dy = 0; dy < 2; dy++) {
          for (int dx = 0; dx < 4; dx++) {
            aiCatGrid[r * 2 + dy][c * 4 + dx] = val;
          }
        }
        filled += val;
      }
    }
    if (filled >= 6 && filled <= 58) {
      ok = true;
      aiThought = "ИИ нарисовал (" + subj + ")";
    }
  }

  if (!ok) {
    if (!lastAiError.isEmpty()) aiThought = "Арт ИИ ошибка: " + lastAiError;
    else aiThought = "Арт ИИ (" + String(cleanPixels.length()) + " пикс), показан резерв";

    static const uint32_t builtInArts[8][16] = {
      {0x00000000,0x06000060,0x0F0000F0,0x1F8001F8,0x1FFFFDF8,0x3FFFFFFC,0x3CE7E73C,0x3CE7E73C,0x3FFFFFFC,0x7F8181FE,0x3FC3C3FC,0x7FE3C7FE,0x1FF00FF8,0x0FFFFFF0,0x03FFFFC0,0x00000000},
      {0x00181800,0x00181800,0x07FFFFE0,0x0FFFFFF0,0x0C000030,0x0C781E30,0x0C781E30,0x0C000030,0x0C3FFC30,0x0C000030,0x0FFFFFF0,0x07FFFFE0,0x00C00300,0x01E00780,0x03F00FC0,0x00000000},
      {0x00000000,0x03E007C0,0x0FF81FF0,0x1FFC3FF8,0x3FFE7FFC,0x3FFFFFFC,0x3FFFFFFC,0x1FFFFFF8,0x0FFFFFF0,0x07FFFFE0,0x03FFFFC0,0x01FFFF80,0x00FFFF00,0x003FFC00,0x000FF000,0x00000000},
      {0x00000000,0x00018000,0x1803C018,0x3C07E03C,0x3E0FF07C,0x3F1FF8FC,0x3FFFFFFC,0x3FFFFFFC,0x3FFFFFFC,0x1FFFFFF8,0x1FFFFFF8,0x1FFFFFF8,0x00000000,0x00000000,0x00000000,0x00000000},
      {0x00000000,0x00800100,0x00400200,0x00FFFF00,0x01DBDB80,0x03FFFFC0,0x02FFFF40,0x02800140,0x00600600,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000},
      {0x00018000,0x0003C000,0x0007E000,0x000FF000,0x000E7000,0x000E7000,0x001FF800,0x003FFC00,0x007FFE00,0x00FFFF00,0x01DBDB80,0x000FF000,0x0007E000,0x0003C000,0x00018000,0x00000000},
      {0x00092000,0x00124000,0x00092000,0x00000000,0x00FFFF80,0x00FFFFC0,0x00FFFF60,0x00FFFF60,0x00FFFFC0,0x00FFFF80,0x007FFF00,0x003FFE00,0x01FFFFC0,0x00FFFF80,0x00000000,0x00000000},
      {0x00007800,0x0000F000,0x0001E000,0x0003C000,0x00078000,0x000FFF00,0x001FFE00,0x00003C00,0x00007800,0x0000F000,0x0001E000,0x0003C000,0x00078000,0x00070000,0x00000000,0x00000000}
    };
    offlineArtIdx = (offlineArtIdx + 1) % 8;
    for (int r = 0; r < 16; r++)
      for (int c = 0; c < 32; c++)
        aiCatGrid[r][c] = (builtInArts[offlineArtIdx][r] & (1UL << (31 - c))) ? 1 : 0;
  }
  hasAiCat = true;
  lastRenderedPage = -1;
  playHappySound();
}
// =========================================================================
// БЛОК 8: ТАМАГОЧИ С ЦВЕТНОЙ МОРДОЧКОЙ КОТИКА (ЭКРАН 6)
// =========================================================================
int tamaHunger = 80;
int tamaHappy  = 80;
int tamaEnergy = 85;
int tamaXp     = 0;
bool tamaSleeping = false;
unsigned long lastTamaTick = 0;

void loadTamagotchi() {
  prefs.begin("agusha", true);
  tamaHunger = prefs.getInt("t_hung", 80);
  tamaHappy  = prefs.getInt("t_happ", 80);
  tamaEnergy = prefs.getInt("t_ener", 85);
  tamaXp     = prefs.getInt("t_xp", 0);
  prefs.end();
}

void saveTamagotchi() {
  static unsigned long lastTamaSave = 0;
  if (millis() - lastTamaSave < 15000UL) return;
  lastTamaSave = millis();
  prefs.begin("agusha", false);
  prefs.putInt("t_hung", tamaHunger);
  prefs.putInt("t_happ", tamaHappy);
  prefs.putInt("t_ener", tamaEnergy);
  prefs.putInt("t_xp", tamaXp);
  prefs.end();
}

void feedTamagotchi() {
  tamaSleeping = false;
  tamaHunger = min(100, tamaHunger + 25);
  tamaHappy  = min(100, tamaHappy + 5);
  tamaXp += 15;
  currentMood = MOOD_BLUSH_HAPPY;
  if (tamaHunger >= 100) playSecretMelody();
  else playLevelUpMelody();
  saveTamagotchi();
}

void playWithTamagotchi() {
  tamaSleeping = false;
  tamaHappy  = min(100, tamaHappy + 20);
  tamaEnergy = max(0, tamaEnergy - 8);
  tamaHunger = max(0, tamaHunger - 5);
  tamaXp += 20;
  currentMood = MOOD_EXCITED;
  playMusicMelody();
  saveTamagotchi();
}

void toggleSleepTamagotchi() {
  tamaSleeping = !tamaSleeping;
  currentMood = tamaSleeping ? MOOD_SLEEPY : MOOD_NORMAL;
  playTapSound();
}

void updateTamagotchiNeeds() {
  unsigned long now = millis();
  if (now - lastTamaTick < 60000UL) return;
  lastTamaTick = now;

  if (tamaSleeping) {
    tamaEnergy = min(100, tamaEnergy + 6);
    tamaHunger = max(0, tamaHunger - 1);
    currentMood = MOOD_SLEEPY;
    if (tamaEnergy >= 100) {
      tamaSleeping = false;
      currentMood = MOOD_HAPPY;
      playLevelUpMelody();
    }
  } else {
    tamaHunger = max(0, tamaHunger - 2);
    tamaEnergy = max(0, tamaEnergy - 1);
    if (now - lastUserInteraction > 180000UL) {
      tamaHappy = max(0, tamaHappy - 2);
    }
    if (tamaHunger < 20) currentMood = MOOD_ANGRY;
    else if (tamaEnergy < 15) currentMood = MOOD_TIRED;
    else if (tamaHappy < 20) currentMood = MOOD_SAD;
  }
  saveTamagotchi();
}

void drawCatFace(int cx, int cy, uint16_t furColor) {
  tft.fillTriangle(cx - 34, cy - 12, cx - 26, cy - 42, cx - 8, cy - 22, furColor);
  tft.fillTriangle(cx + 34, cy - 12, cx + 26, cy - 42, cx + 8, cy - 22, furColor);
  tft.fillTriangle(cx - 28, cy - 16, cx - 24, cy - 34, cx - 13, cy - 22, C_PINK);
  tft.fillTriangle(cx + 28, cy - 16, cx + 24, cy - 34, cx + 13, cy - 22, C_PINK);
  tft.fillRoundRect(cx - 38, cy - 24, 76, 52, 20, furColor);

  if (tamaSleeping) {
    tft.drawLine(cx - 22, cy - 4, cx - 8, cy - 4, C_BLACK);
    tft.drawLine(cx + 8, cy - 4, cx + 22, cy - 4, C_BLACK);
    tft.setTextColor(C_CYAN); tft.setTextSize(1);
    tft.setCursor(cx + 42, cy - 28); tft.print("Zzz");
  } else if (tamaHunger < 25) {
    tft.fillCircle(cx - 15, cy - 5, 6, C_BLACK);
    tft.fillCircle(cx + 15, cy - 5, 6, C_BLACK);
    tft.drawLine(cx - 23, cy - 13, cx - 9, cy - 9, C_BLACK);
    tft.drawLine(cx + 23, cy - 13, cx + 9, cy - 9, C_BLACK);
  } else {
    tft.fillCircle(cx - 15, cy - 6, 7, C_BLACK);
    tft.fillCircle(cx + 15, cy - 6, 7, C_BLACK);
    tft.fillCircle(cx - 13, cy - 8, 2, C_WHITE);
    tft.fillCircle(cx + 17, cy - 8, 2, C_WHITE);
  }

  tft.fillTriangle(cx - 4, cy + 4, cx + 4, cy + 4, cx, cy + 9, C_PINK);
  tft.drawCircle(cx - 4, cy + 11, 4, C_BLACK);
  tft.drawCircle(cx + 4, cy + 11, 4, C_BLACK);
  tft.fillRect(cx - 9, cy + 6, 18, 5, furColor);

  tft.drawLine(cx - 48, cy + 2, cx - 28, cy + 5, C_WHITE);
  tft.drawLine(cx - 48, cy + 11, cx - 28, cy + 10, C_WHITE);
  tft.drawLine(cx + 28, cy + 5, cx + 48, cy + 2, C_WHITE);
  tft.drawLine(cx + 28, cy + 10, cx + 48, cy + 11, C_WHITE);
}

void drawTamagotchiPage() {
  uint16_t theme = isGirlMode ? C_PINK : C_CYAN;
  if (lastRenderedPage != 6) {
    tft.fillScreen(C_BLACK);
    tft.fillRect(0, 0, 240, 28, theme);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BLACK);
    u8g2_for_adafruit_gfx.setCursor(46, 19);
    u8g2_for_adafruit_gfx.print("КОТИК ТАМАГОЧИ");
    lastRenderedPage = 6;
  }

  tft.fillRect(0, 30, 240, 210, C_BLACK);
  drawCatFace(120, 78, isGirlMode ? C_PINK : C_ORANGE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  int level = 1 + (tamaXp / 100);
  u8g2_for_adafruit_gfx.setCursor(92, 124);
  u8g2_for_adafruit_gfx.print("УРОВЕНЬ ");
  u8g2_for_adafruit_gfx.print(level);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(16, 146); u8g2_for_adafruit_gfx.print("Еда:");
  tft.drawRoundRect(84, 135, 136, 14, 4, C_WHITE);
  tft.fillRoundRect(87, 138, map(tamaHunger, 0, 100, 0, 130), 8, 2, C_GREEN);

  u8g2_for_adafruit_gfx.setCursor(16, 170); u8g2_for_adafruit_gfx.print("Радость:");
  tft.drawRoundRect(84, 159, 136, 14, 4, C_WHITE);
  tft.fillRoundRect(87, 162, map(tamaHappy, 0, 100, 0, 130), 8, 2, C_YELLOW);

  u8g2_for_adafruit_gfx.setCursor(16, 194); u8g2_for_adafruit_gfx.print("Энергия:");
  tft.drawRoundRect(84, 183, 136, 14, 4, C_WHITE);
  tft.fillRoundRect(87, 186, map(tamaEnergy, 0, 100, 0, 130), 8, 2, C_CYAN);

  u8g2_for_adafruit_gfx.setForegroundColor(theme);
  u8g2_for_adafruit_gfx.setCursor(32, 224);
  if (tamaSleeping) u8g2_for_adafruit_gfx.print("Котик спит Zzz (Тап: будить)");
  else if (tamaHunger < 25) u8g2_for_adafruit_gfx.print("Котик голоден! Тап: покормить");
  else u8g2_for_adafruit_gfx.print("Тап: покормить котика рыбкой");
}
// =========================================================================
// БЛОК 9: ФИЗИКА КРУПНЫХ ЦВЕТНЫХ ГЛАЗ 240x240, РЕСНИЧКИ И РУМЯНЕЦ
// =========================================================================
void drawEyelidMask(float x, float y, float w, float h, int mood, bool isLeft) {
  int ix = (int)x, iy = (int)y, iw = (int)w, ih = (int)h;
  if (mood == MOOD_ANGRY) {
    if (isLeft) for (int i = 0; i < 28; i++) tft.drawLine(ix, iy + i, ix + iw, iy - 10 + i, C_BLACK);
    else        for (int i = 0; i < 28; i++) tft.drawLine(ix, iy - 10 + i, ix + iw, iy + i, C_BLACK);
  } else if (mood == MOOD_SAD) {
    if (isLeft) for (int i = 0; i < 28; i++) tft.drawLine(ix, iy - 10 + i, ix + iw, iy + i, C_BLACK);
    else        for (int i = 0; i < 28; i++) tft.drawLine(ix, iy + i, ix + iw, iy - 10 + i, C_BLACK);
  } else if (mood == MOOD_HAPPY || mood == MOOD_LOVE || mood == MOOD_EXCITED || mood == MOOD_BLUSH_HAPPY || mood == MOOD_MUSIC) {
    tft.fillRect(ix, iy + ih - 24, iw, 26, C_BLACK);
    tft.fillCircle(ix + iw / 2, iy + ih + 12, iw / 1.3, C_BLACK);
  } else if (mood == MOOD_SLEEPY || mood == MOOD_TIRED) {
    tft.fillRect(ix, iy, iw, ih / 2 + 4, C_BLACK);
  } else if (mood == MOOD_SUSPICIOUS || mood == MOOD_SMUG) {
    if (isLeft) tft.fillRect(ix, iy, iw, ih / 2 - 4, C_BLACK);
    else        tft.fillRect(ix, iy + ih - 16, iw, 16, C_BLACK);
  } else if (mood == MOOD_DEVIL || mood == MOOD_VAMPIRE) {
    if (isLeft) for (int i = 0; i < 26; i++) tft.drawLine(ix, iy + i, ix + iw, iy - 10 + i, C_BLACK);
    else        for (int i = 0; i < 26; i++) tft.drawLine(ix, iy - 10 + i, ix + iw, iy + i, C_BLACK);
    tft.fillRect(ix, iy + ih - 16, iw, 18, C_BLACK);
  }
}

void drawUltraProEye(Eye& e, bool isLeft, uint16_t irisColor) {
  int ix = (int)e.x, iy = (int)e.y, iw = (int)e.w, ih = (int)e.h;
  if (iw <= 0 || ih <= 0) return;
  int r = (iw < 36) ? 6 : 16;

  if (isGirlMode && ih > 24) {
    if (isLeft) {
      tft.drawLine(ix + 4, iy + 6, ix - 8, iy - 4, C_PINK);
      tft.drawLine(ix + 14, iy + 2, ix + 6, iy - 10, C_PINK);
      tft.drawLine(ix + 26, iy, ix + 22, iy - 11, C_PINK);
    } else {
      tft.drawLine(ix + iw - 4, iy + 6, ix + iw + 8, iy - 4, C_PINK);
      tft.drawLine(ix + iw - 14, iy + 2, ix + iw - 6, iy - 10, C_PINK);
      tft.drawLine(ix + iw - 26, iy, ix + iw - 22, iy - 11, C_PINK);
    }
  }

  tft.fillRoundRect(ix, iy, iw, ih, r, irisColor);

  int pw = iw / 2.2, ph = ih / 2.2;
  int px = constrain(ix + iw / 2 + (int)e.pupilX - pw / 2, ix, ix + iw - pw);
  int py = constrain(iy + ih / 2 + (int)e.pupilY - ph / 2, iy, iy + ih - ph);
  tft.fillRoundRect(px, py, pw, ph, r / 2, C_BLACK);

  if (iw > 24 && ih > 24) {
    tft.fillCircle(px + pw - 7, py + 7, 4, C_WHITE);
    if (isGirlMode) tft.fillCircle(px + 6, py + ph - 6, 2, C_WHITE);
  }
  drawEyelidMask(e.x, e.y, e.w, e.h, currentMood, isLeft);
}

void updatePhysicsAndMood() {
  unsigned long now = millis();
  breathVal = sin(now / 800.0) * 3.0;

  bool isEmojiEye = (currentMood == MOOD_DEAD || currentMood == MOOD_HEART_EYES || currentMood == MOOD_UWU ||
                     currentMood == MOOD_STAR_EYES || currentMood == MOOD_HAPPY_ARC || currentMood == MOOD_MONEY ||
                     currentMood == MOOD_ROBOT_SCAN || currentMood == MOOD_HYPNO || currentMood == MOOD_FLOWER ||
                     currentMood == MOOD_ANIME_SPARKLE || currentMood == MOOD_BOWS || currentMood == MOOD_KITTY ||
                     currentMood == MOOD_UNICORN || currentMood == MOOD_DIAMOND);

  if (now > leftEye.nextBlinkTime && !isEmojiEye) {
    leftEye.blinking = rightEye.blinking = true;
    leftEye.lastBlink = now;
    leftEye.nextBlinkTime = now + (robotCharacter == CHAR_SLEEPY ? random(1000, 3000) : random(2000, 6000));
  }
  if (leftEye.blinking) {
    leftEye.targetH = rightEye.targetH = 4;
    if (now - leftEye.lastBlink > 130) leftEye.blinking = rightEye.blinking = false;
  }

  if (!leftEye.blinking && now - lastSaccade > saccadeInterval) {
    lastSaccade = now;
    if (robotCharacter == CHAR_CRAZY) saccadeInterval = random(250, 900);
    else if (robotCharacter == CHAR_JOKER) saccadeInterval = random(400, 1800);
    else saccadeInterval = random(700, 3500);

    float lx = random(-12, 13), ly = random(-8, 9);
    leftEye.targetPupilX = rightEye.targetPupilX = lx;
    leftEye.targetPupilY = rightEye.targetPupilY = ly;
    if (currentMood == MOOD_CYCLOPS) {
      leftEye.targetX = 76 + lx * 0.3; leftEye.targetY = 66 + ly * 0.3;
    } else {
      leftEye.targetX = 32 + lx * 0.3; leftEye.targetY = 76 + ly * 0.3;
      rightEye.targetX = 136 + lx * 0.3; rightEye.targetY = 76 + ly * 0.3;
    }
  }

  if (!leftEye.blinking) {
    float baseW = 72, baseH = 72 + breathVal;
    switch (currentMood) {
      case MOOD_HAPPY: case MOOD_LOVE: case MOOD_EXCITED: case MOOD_BLUSH_HAPPY: case MOOD_MUSIC:
        leftEye.targetW = rightEye.targetW = 78; leftEye.targetH = rightEye.targetH = 64; break;
      case MOOD_SURPRISED:
        leftEye.targetW = rightEye.targetW = 60; leftEye.targetH = rightEye.targetH = 88; break;
      case MOOD_SLEEPY: case MOOD_TIRED:
        leftEye.targetW = rightEye.targetW = 76; leftEye.targetH = rightEye.targetH = 48; break;
      case MOOD_ANGRY: case MOOD_DEVIL: case MOOD_VAMPIRE:
        leftEye.targetW = rightEye.targetW = 68; leftEye.targetH = rightEye.targetH = 60; break;
      case MOOD_SAD:
        leftEye.targetW = rightEye.targetW = 68; leftEye.targetH = rightEye.targetH = 78; break;
      case MOOD_WINK:
        leftEye.targetW = 72; leftEye.targetH = baseH;
        rightEye.targetW = 76; rightEye.targetH = 8; break;
      case MOOD_CYCLOPS:
        leftEye.targetW = 90; leftEye.targetH = 90; rightEye.targetW = 0; rightEye.targetH = 0; break;
      default:
        leftEye.targetW = rightEye.targetW = baseW; leftEye.targetH = rightEye.targetH = baseH; break;
    }
  }
  leftEye.update();
  rightEye.update();
}
// =========================================================================
// БЛОК 10: ЭКРАН 0 (30 ЦВЕТНЫХ ГЛАЗ И ЭМОДЗИ) И ЭКРАН 1 (ЧАСЫ + МИРОВОЕ)
// =========================================================================
uint16_t getEyeColorByMood() {
  if (currentMood == MOOD_ANGRY || currentMood == MOOD_DEVIL || currentMood == MOOD_VAMPIRE) return C_RED;
  if (currentMood == MOOD_LOVE || currentMood == MOOD_HEART_EYES || currentMood == MOOD_BLUSH_HAPPY) return C_PINK;
  if (currentMood == MOOD_HAPPY || currentMood == MOOD_EXCITED || currentMood == MOOD_MUSIC) return C_GREEN;
  if (currentMood == MOOD_SLEEPY || currentMood == MOOD_TIRED || currentMood == MOOD_SAD) return C_BLUE;
  if (currentMood == MOOD_MONEY || currentMood == MOOD_STAR_EYES) return C_YELLOW;
  return isGirlMode ? C_PINK : C_CYAN;
}

void drawEmoPage() {
  updatePhysicsAndMood();
  unsigned long now = millis();
  tft.fillScreen(C_BLACK);

  tft.setTextSize(1);
  tft.setTextColor(isAdultMode ? C_ORANGE : C_GREEN);
  tft.setCursor(12, 12);
  tft.print(isAdultMode ? "18+" : "0+");

  if (isGirlMode || currentMood == MOOD_BLUSH_HAPPY || currentMood == MOOD_LOVE) {
    tft.fillRoundRect(24, 158, 28, 12, 6, C_PINK);
    tft.fillRoundRect(188, 158, 28, 12, 6, C_PINK);
  }

  uint16_t eyeCol = getEyeColorByMood();

  if (currentMood == MOOD_HEART_EYES) {
    int pulse = (sin(now / 150.0) > 0) ? 4 : 0;
    tft.fillCircle(52, 98, 18 + pulse, C_RED); tft.fillCircle(82, 98, 18 + pulse, C_RED);
    tft.fillTriangle(34, 104, 100, 104, 67, 142 + pulse, C_RED);
    tft.fillCircle(158, 98, 18 + pulse, C_RED); tft.fillCircle(188, 98, 18 + pulse, C_RED);
    tft.fillTriangle(140, 104, 206, 104, 173, 142 + pulse, C_RED);
  } else if (currentMood == MOOD_DEAD) {
    for (int k = -3; k <= 3; k++) {
      tft.drawLine(38 + k, 82, 94 + k, 138, C_RED); tft.drawLine(94 + k, 82, 38 + k, 138, C_RED);
      tft.drawLine(146 + k, 82, 202 + k, 138, C_RED); tft.drawLine(202 + k, 82, 146 + k, 138, C_RED);
    }
  } else if (currentMood == MOOD_UWU) {
    for (int r = 20; r <= 24; r++) {
      tft.drawCircle(66, 104, r, eyeCol);
      tft.drawCircle(174, 104, r, eyeCol);
    }
    tft.fillRect(38, 76, 56, 28, C_BLACK);
    tft.fillRect(146, 76, 56, 28, C_BLACK);
    tft.drawLine(104, 128, 112, 140, C_PINK);
    tft.drawLine(112, 140, 120, 130, C_PINK);
    tft.drawLine(120, 130, 128, 140, C_PINK);
    tft.drawLine(128, 140, 136, 128, C_PINK);
  } else if (currentMood == MOOD_STAR_EYES) {
    int pulse = (sin(now / 140.0) > 0) ? 4 : 0;
    int centers[2] = { 66, 174 };
    for (int i = 0; i < 2; i++) {
      int cx = centers[i];
      tft.fillTriangle(cx, 74 - pulse, cx - 24 - pulse, 120, cx + 24 + pulse, 120, C_YELLOW);
      tft.fillTriangle(cx, 136 + pulse, cx - 24 - pulse, 90, cx + 24 + pulse, 90, C_YELLOW);
    }
  } else if (currentMood == MOOD_MONEY) {
    tft.setFont(&FreeSansBold18pt7b);
    tft.setTextSize(2);
    tft.setTextColor(C_GREEN);
    tft.setCursor(46, 136); tft.print("$");
    tft.setCursor(154, 136); tft.print("$");
    tft.setTextSize(1); tft.setFont(NULL);
  } else if (currentMood == MOOD_HYPNO) {
    int phase = (now / 110) % 8;
    int centers[2] = { 66, 174 };
    for (int i = 0; i < 2; i++) {
      for (int r = 6 + phase; r <= 32; r += 8) {
        tft.drawCircle(centers[i], 112, r, (r % 16 == 0) ? C_PINK : C_CYAN);
      }
    }
  } else if (currentMood == MOOD_ROBOT_SCAN) {
    tft.drawRoundRect(30, 90, 74, 38, 6, C_CYAN);
    tft.drawRoundRect(136, 90, 74, 38, 6, C_CYAN);
    int scanX = (int)((sin(now / 250.0) + 1.0) * 26.0);
    tft.fillRect(35 + scanX, 95, 14, 28, C_RED);
    tft.fillRect(141 + scanX, 95, 14, 28, C_RED);
  } else if (currentMood == MOOD_HAPPY_ARC) {
    int centers[2] = { 66, 174 };
    for (int i = 0; i < 2; i++) {
      int cx = centers[i];
      for (int k = 0; k < 5; k++) {
        tft.drawLine(cx - 26, 122 + k, cx, 94 + k, eyeCol);
        tft.drawLine(cx, 94 + k, cx + 26, 122 + k, eyeCol);
      }
    }
  } else if (currentMood == MOOD_FLOWER) {
    int centers[2] = { 66, 174 };
    for (int i = 0; i < 2; i++) {
      int cx = centers[i];
      tft.fillCircle(cx, 88, 12, C_PINK);
      tft.fillCircle(cx, 132, 12, C_PINK);
      tft.fillCircle(cx - 22, 110, 12, C_PINK);
      tft.fillCircle(cx + 22, 110, 12, C_PINK);
      tft.fillCircle(cx, 110, 11, C_YELLOW);
    }
  } else if (currentMood == MOOD_ANIME_SPARKLE) {
    int centers[2] = { 66, 174 };
    for (int i = 0; i < 2; i++) {
      int cx = centers[i];
      tft.fillCircle(cx, 110, 32, C_SKY);
      tft.fillCircle(cx, 110, 20, C_BLACK);
      tft.fillCircle(cx - 10, 98, 8, C_WHITE);
      tft.fillCircle(cx + 10, 120, 4, C_WHITE);
    }
  } else if (currentMood == MOOD_BOWS) {
    int centers[2] = { 66, 174 };
    for (int i = 0; i < 2; i++) {
      int cx = centers[i];
      tft.fillTriangle(cx, 110, cx - 28, 88, cx - 28, 132, C_PINK);
      tft.fillTriangle(cx, 110, cx + 28, 88, cx + 28, 132, C_PINK);
      tft.fillCircle(cx, 110, 8, C_WHITE);
    }
  } else if (currentMood == MOOD_KITTY) {
    drawCatFace(120, 114, C_PINK);
  } else if (currentMood == MOOD_UNICORN) {
    tft.fillTriangle(120, 16, 106, 62, 134, 62, C_YELLOW);
    tft.drawLine(112, 46, 128, 42, C_PINK);
    tft.drawLine(114, 34, 126, 30, C_CYAN);
    drawUltraProEye(leftEye, true, C_PINK);
    drawUltraProEye(rightEye, false, C_CYAN);
  } else if (currentMood == MOOD_DIAMOND) {
    int centers[2] = { 66, 174 };
    for (int i = 0; i < 2; i++) {
      int cx = centers[i];
      tft.fillTriangle(cx - 16, 86, cx + 16, 86, cx - 26, 102, C_CYAN);
      tft.fillTriangle(cx + 16, 86, cx + 26, 102, cx - 26, 102, C_SKY);
      tft.fillTriangle(cx - 26, 102, cx + 26, 102, cx, 138, C_BLUE);
    }
  } else if (currentMood == MOOD_CYCLOPS) {
    rightEye.w = rightEye.targetW = 0;
    drawUltraProEye(leftEye, true, eyeCol);
  } else {
    drawUltraProEye(leftEye, true, eyeCol);
    drawUltraProEye(rightEye, false, eyeCol);
  }

  if (isGirlMode && currentMood != MOOD_UNICORN && currentMood != MOOD_KITTY) {
    int bx = 190, by = 44;
    tft.fillTriangle(bx, by, bx - 18, by - 12, bx - 18, by + 12, C_PINK);
    tft.fillTriangle(bx, by, bx + 18, by - 12, bx + 18, by + 12, C_PINK);
    tft.fillCircle(bx, by, 5, C_WHITE);
  }

  if (now < charBannerUntil) {
    tft.fillRoundRect(20, 198, 200, 26, 6, C_DARK);
    tft.drawRoundRect(20, 198, 200, 26, 6, eyeCol);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(44, 215);
    if (robotCharacter == CHAR_JOKER)    u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВЕСЕЛЬЧАК");
    if (robotCharacter == CHAR_GRUMPY)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВОРЧУН");
    if (robotCharacter == CHAR_SLEEPY)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: СОНЯ");
    if (robotCharacter == CHAR_CYBORG)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: КИБОРГ");
    if (robotCharacter == CHAR_ROMANTIC) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: РОМАНТИК");
    if (robotCharacter == CHAR_CRAZY)    u8g2_for_adafruit_gfx.print("ХАРАКТЕР: БЕЗУМЕЦ");
  }
}

void drawClock() {
  tft.fillScreen(C_BLACK);
  struct tm t;
  if (!getFastLocalTime(&t)) {
    tft.setTextColor(C_CYAN); tft.setTextSize(2);
    tft.setCursor(55, 110); tft.print("Syncing...");
    return;
  }
  uint16_t accent = isGirlMode ? C_PINK : C_CYAN;
  tft.fillRect(0, 0, 240, 28, accent);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BLACK);
  u8g2_for_adafruit_gfx.setCursor(62, 19);
  u8g2_for_adafruit_gfx.print("МЕСТНОЕ ВРЕМЯ");

  tft.setFont(&FreeSansBold18pt7b);
  tft.setTextSize(2);
  tft.setTextColor(C_WHITE);
  char timeStr[6]; sprintf(timeStr, "%02d:%02d", t.tm_hour, t.tm_min);
  tft.setCursor(26, 134); tft.print(timeStr);
  tft.setTextSize(1);

  tft.setFont(&FreeSans9pt7b);
  tft.setTextColor(accent);
  char dateStr[24]; strftime(dateStr, 24, "%a, %b %d, %Y", &t);
  tft.setCursor(48, 174); tft.print(dateStr);
  tft.setFont(NULL);

  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(52, 218);
  u8g2_for_adafruit_gfx.print("Тап: Мировое время");
}

void drawWorldClock() {
  tft.fillScreen(C_BLACK);
  time_t now = time(nullptr);
  struct tm indTm, sydTm;
  setenv("TZ", "IST-5:30", 1); tzset(); localtime_r(&now, &indTm);
  setenv("TZ", "AEST-10AEDT,M10.1.0,M4.1.0/3", 1); tzset(); localtime_r(&now, &sydTm);
  setenv("TZ", tzString.c_str(), 1); tzset();

  uint16_t accent = isGirlMode ? C_PINK : C_CYAN;
  tft.fillRect(0, 0, 240, 28, accent);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BLACK);
  u8g2_for_adafruit_gfx.setCursor(66, 19);
  u8g2_for_adafruit_gfx.print("МИРОВОЕ ВРЕМЯ");

  tft.drawFastVLine(120, 38, 145, C_DARK);

  tft.setTextColor(C_ORANGE); tft.setTextSize(2);
  tft.setCursor(26, 54); tft.print("INDIA");
  tft.setFont(&FreeSansBold18pt7b); tft.setTextSize(1); tft.setTextColor(C_WHITE);
  char iStr[10]; sprintf(iStr, "%02d:%02d", indTm.tm_hour, indTm.tm_min);
  tft.setCursor(14, 118); tft.print(iStr);

  tft.setFont(NULL); tft.setTextColor(C_SKY); tft.setTextSize(2);
  tft.setCursor(144, 54); tft.print("SYDNEY");
  tft.setFont(&FreeSansBold18pt7b); tft.setTextSize(1); tft.setTextColor(C_WHITE);
  char sStr[10]; sprintf(sStr, "%02d:%02d", sydTm.tm_hour, sydTm.tm_min);
  tft.setCursor(134, 118); tft.print(sStr);
  tft.setFont(NULL);

  tft.setTextColor(C_GREEN); tft.setTextSize(1);
  tft.setCursor(44, 198); tft.print("App: http://"); tft.print(WiFi.localIP().toString());
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(56, 224);
  u8g2_for_adafruit_gfx.print("Тап: Местные часы");
}
// =========================================================================
// БЛОК 11: ЭКРАН 2 (ТЕКУЩАЯ ЦВЕТНАЯ ПОГОДА + ПРОГНОЗ НА 3 ДНЯ ПО ТАПУ)
// =========================================================================
uint16_t getWeatherColor(String w) {
  if (w == "Clear") return C_YELLOW;
  if (w == "Rain") return C_SKY;
  return C_CYAN;
}

void drawWeatherCard() {
  tft.fillScreen(C_BLACK);
  if (WiFi.status() != WL_CONNECTED) {
    tft.setTextColor(C_RED); tft.setTextSize(2);
    tft.setCursor(65, 110); tft.print("No WiFi");
    return;
  }

  uint16_t accent = isGirlMode ? C_PINK : C_CYAN;
  tft.fillRect(0, 0, 240, 28, accent);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BLACK);
  String c = city; c.toUpperCase();
  u8g2_for_adafruit_gfx.setCursor(16, 19);
  u8g2_for_adafruit_gfx.print("ПОГОДА: ");
  u8g2_for_adafruit_gfx.print(c);

  // Крупная цветная иконка погоды (масштаб 2x = 64x64)
  const unsigned char* bmp = getBigIcon(weatherMain);
  uint16_t wCol = getWeatherColor(weatherMain);
  for (int y = 0; y < 32; y++) {
    for (int x = 0; x < 32; x++) {
      uint8_t b = pgm_read_byte(&bmp[y * 4 + (x / 8)]);
      if (b & (0x80 >> (x % 8))) {
        tft.fillRect(156 + x * 2, 42 + y * 2, 2, 2, wCol);
      }
    }
  }

  // Температура крупным шрифтом
  tft.setFont(&FreeSansBold18pt7b);
  tft.setTextSize(2);
  tft.setTextColor(C_WHITE);
  int tempInt = (int)temperature;
  tft.setCursor(14, 116); tft.print(tempInt);
  int16_t x1, y1; uint16_t w, h;
  tft.getTextBounds(String(tempInt).c_str(), 14, 116, &x1, &y1, &w, &h);
  tft.drawCircle(x1 + w + 10, 68, 7, C_YELLOW);
  tft.drawCircle(x1 + w + 10, 68, 6, C_YELLOW);
  tft.setTextSize(1);
  tft.setFont(NULL);

  // Влажность и ощущаемая температура
  tft.drawBitmap(18, 144, bmp_tiny_drop, 8, 8, C_SKY);
  u8g2_for_adafruit_gfx.setForegroundColor(C_SKY);
  u8g2_for_adafruit_gfx.setCursor(32, 152);
  u8g2_for_adafruit_gfx.print("Влажность: ");
  u8g2_for_adafruit_gfx.print(humidity);
  u8g2_for_adafruit_gfx.print("%");

  u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
  u8g2_for_adafruit_gfx.setCursor(18, 172);
  u8g2_for_adafruit_gfx.print("Ощущается: ");
  u8g2_for_adafruit_gfx.print((int)feelsLike);
  u8g2_for_adafruit_gfx.print(" C");

  tft.drawFastHLine(14, 188, 212, C_DARK);
  tft.setTextColor(wCol); tft.setTextSize(2);
  tft.setCursor(18, 198); tft.print(weatherDesc);

  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(52, 228);
  u8g2_for_adafruit_gfx.print("Тап: Прогноз на 3 дня");
}

void drawForecastPage() {
  tft.fillScreen(C_BLACK);
  uint16_t accent = isGirlMode ? C_PINK : C_CYAN;
  tft.fillRect(0, 0, 240, 28, accent);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BLACK);
  u8g2_for_adafruit_gfx.setCursor(58, 19);
  u8g2_for_adafruit_gfx.print("ПРОГНОЗ НА 3 ДНЯ");

  tft.drawFastVLine(80, 36, 165, C_DARK);
  tft.drawFastVLine(160, 36, 165, C_DARK);

  for (int i = 0; i < 3; i++) {
    int centerX = i * 80 + 40;
    String d = fcast[i].dayName.isEmpty() ? "Wait" : fcast[i].dayName;
    tft.setTextColor(accent); tft.setTextSize(2);
    tft.setCursor(centerX - (d.length() * 6), 46); tft.print(d);

    // Мини-иконка 16x16 в масштабе 2x = 32x32
    const unsigned char* mbmp = getMiniIcon(fcast[i].iconType);
    uint16_t mCol = getWeatherColor(fcast[i].iconType);
    for (int y = 0; y < 16; y++) {
      for (int x = 0; x < 16; x++) {
        uint8_t b = pgm_read_byte(&mbmp[y * 2 + (x / 8)]);
        if (b & (0x80 >> (x % 8))) {
          tft.fillRect(centerX - 16 + x * 2, 78 + y * 2, 2, 2, mCol);
        }
      }
    }

    tft.setFont(&FreeSansBold9pt7b);
    tft.setTextSize(1);
    tft.setTextColor(C_WHITE);
    String tStr = String(fcast[i].temp) + " C";
    int16_t x1, y1; uint16_t w, h;
    tft.getTextBounds(tStr.c_str(), 0, 0, &x1, &y1, &w, &h);
    tft.setCursor(centerX - (w / 2), 156); tft.print(tStr);
    tft.setFont(NULL);
  }

  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(56, 222);
  u8g2_for_adafruit_gfx.print("Тап: Погода сейчас");
}
// =========================================================================
// БЛОК 12: ШУТКА ИИ БЕГУЩЕЙ СТРОКОЙ (ЭКРАН 3), АРТ (ЭКРАН 4), ИГРА (ЭКРАН 5)
// =========================================================================
int aiScrollX = 240;
int cachedScrollWidth = 220;
String lastScrolledText = "";
unsigned long lastScrollTick = 0;

void drawAiThoughtPage() {
  unsigned long now = millis();
  uint16_t headerCol = isAdultMode ? C_ORANGE : (isGirlMode ? C_PINK : C_GREEN);

  if (lastRenderedPage != 3) {
    tft.fillScreen(C_BLACK);
    tft.fillRect(0, 0, 240, 28, headerCol);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BLACK);
    u8g2_for_adafruit_gfx.setCursor(44, 19);
    u8g2_for_adafruit_gfx.print(isAdultMode ? "ОТВЕТ / ШУТКА ИИ (18+)" : "ОТВЕТ / ШУТКА ИИ (0+)");

    tft.drawRoundRect(8, 54, 224, 118, 10, headerCol);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(54, 214);
    u8g2_for_adafruit_gfx.print("Тап: новая шутка ИИ");
    lastRenderedPage = 3;
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);

  if (aiThought != lastScrolledText) {
    lastScrolledText = aiThought;
    aiScrollX = 232;
    cachedScrollWidth = u8g2_for_adafruit_gfx.getUTF8Width(lastScrolledText.c_str());
    if (cachedScrollWidth < 60) cachedScrollWidth = lastScrolledText.length() * 10;
  }

  // Очищаем внутреннюю область бегущей строки без мерцания рамки
  tft.fillRect(11, 86, 218, 52, C_BLACK);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(aiScrollX, 118);
  u8g2_for_adafruit_gfx.print(lastScrolledText);

  // Закрываем края, чтобы буквы не выходили за рамку
  tft.fillRect(0, 84, 9, 56, C_BLACK);
  tft.fillRect(231, 84, 9, 56, C_BLACK);
  tft.drawFastVLine(8, 84, 56, headerCol);
  tft.drawFastVLine(231, 84, 56, headerCol);

  if (now - lastScrollTick > 22) {
    lastScrollTick = now;
    aiScrollX -= 4;
    if (aiScrollX < -cachedScrollWidth - 20) {
      aiScrollX = 232;
    }
  }
}

void drawAiCatPage() {
  if (!hasAiCat) {
    fetchAiCatArt();
    lastUserInteraction = millis();
  }
  if (lastRenderedPage != 4) {
    uint16_t accent = isGirlMode ? C_PINK : C_CYAN;
    tft.fillScreen(C_BLACK);
    tft.fillRect(0, 0, 240, 28, accent);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BLACK);
    u8g2_for_adafruit_gfx.setCursor(52, 19);
    u8g2_for_adafruit_gfx.print("ПИКСЕЛЬ-АРТ ОТ ИИ");

    int scale = 6; // 32*6 = 192, 16*6 = 96
    int startX = (240 - 32 * scale) / 2;
    int startY = 66;
    tft.drawRoundRect(startX - 6, startY - 6, 32 * scale + 12, 16 * scale + 12, 8, accent);

    for (int y = 0; y < 16; y++) {
      for (int x = 0; x < 32; x++) {
        if (aiCatGrid[y][x]) {
          tft.fillRect(startX + x * scale, startY + y * scale, scale - 1, scale - 1, accent);
        }
      }
    }

    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(46, 214);
    u8g2_for_adafruit_gfx.print("Тап: нарисовать ещё");
    lastRenderedPage = 4;
  }
}

void startRpsGame() {
  currentPage = 5;
  rpsSpinning = true;
  rpsSpinStart = millis();
  rpsChoice = random(0, 3);
  lastUserInteraction = millis();
  lastRenderedPage = -1;
}

void drawRpsPage() {
  unsigned long now = millis();
  uint16_t accent = isGirlMode ? C_PINK : C_CYAN;
  if (lastRenderedPage != 5) {
    tft.fillScreen(C_BLACK);
    tft.fillRect(0, 0, 240, 28, accent);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BLACK);
    u8g2_for_adafruit_gfx.setCursor(54, 19);
    u8g2_for_adafruit_gfx.print("КАМЕНЬ-НОЖНИЦЫ");

    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(48, 218);
    u8g2_for_adafruit_gfx.print("Тап: бросить ещё раз");
    lastRenderedPage = 5;
  }

  int displayItem = rpsChoice;
  if (rpsSpinning) {
    unsigned long elapsed = now - rpsSpinStart;
    if (elapsed < 1200) {
      displayItem = (elapsed / 120) % 3;
      static int lastTick = -1;
      if (displayItem != lastTick) { lastTick = displayItem; playNote(600 + displayItem * 200, 25); }
    } else {
      rpsSpinning = false;
      playHappySound();
    }
  }

  tft.fillRect(30, 44, 180, 152, C_BLACK);
  tft.drawRoundRect(56, 46, 128, 108, 14, accent);

  // Крупная пиксельная иконка 24x24 в масштабе 3x = 72x72
  const unsigned char* bmp = (displayItem == 1) ? bmp_scissors : (displayItem == 2 ? bmp_paper : bmp_rock);
  uint16_t itemCol = (displayItem == 1) ? C_PINK : (displayItem == 2 ? C_GREEN : C_ORANGE);
  for (int y = 0; y < 24; y++) {
    for (int x = 0; x < 24; x++) {
      uint8_t b = pgm_read_byte(&bmp[y * 3 + (x / 8)]);
      if (b & (0x80 >> (x % 8))) {
        tft.fillRect(84 + x * 3, 64 + y * 3, 3, 3, itemCol);
      }
    }
  }

  String label = (displayItem == 1) ? "НОЖНИЦЫ" : (displayItem == 2 ? "БУМАГА" : "КАМЕНЬ");
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(rpsSpinning ? 74 : 80, 184);
  u8g2_for_adafruit_gfx.print(rpsSpinning ? "Думаю..." : label);
}
// =========================================================================
// БЛОК 13: СКРИНСЕЙВЕРЫ (4 БАЗОВЫХ + 7 ПРАЗДНИЧНЫХ СТРОГО В СВОИ ДАТЫ)
// =========================================================================
int getHolidayScreenCode() {
  struct tm t;
  if (!getFastLocalTime(&t)) return 0;
  int m = t.tm_mon + 1;
  int d = t.tm_mday;

  if (m == 1 && (d == 6 || d == 7)) return 5;
  if ((m == 12 && d >= 25) || (m == 1 && d <= 10)) return 1;
  if (m == 2 && d == 23) return 2;
  if (m == 3 && d == 8) return 3;
  if (m == 5 && d == 9) return 4;
  if (m == 6 && d == 12) return 6;
  if (m == 7 && d == 6) return 7;

  return 0;
}

void drawScreensaverMode() {
  unsigned long now = millis();
  int holidayCode = getHolidayScreenCode();
  int totalSavers = (holidayCode > 0) ? 5 : 4;

  if (screensaverType >= totalSavers) screensaverType = 0;
  if (now - lastScreensaverSwitch > 20000UL) {
    lastScreensaverSwitch = now;
    screensaverType = (screensaverType + 1) % totalSavers;
  }

  tft.fillScreen(C_BLACK);

  if (screensaverType == 0) {
    // 1. Полёт сквозь звёзды
    static float sx[40], sy[40], sz[40];
    static bool starsInit = false;
    if (!starsInit) {
      for (int i = 0; i < 40; i++) {
        sx[i] = random(-120, 120); sy[i] = random(-120, 120); sz[i] = random(1, 120);
      }
      starsInit = true;
    }
    for (int i = 0; i < 40; i++) {
      sz[i] -= 2.6;
      if (sz[i] <= 1) { sx[i] = random(-120, 120); sy[i] = random(-120, 120); sz[i] = 120; }
      int px = 120 + (int)((sx[i] / sz[i]) * 85.0);
      int py = 120 + (int)((sy[i] / sz[i]) * 85.0);
      if (px >= 0 && px < 240 && py >= 0 && py < 240) {
        uint16_t col = (sz[i] < 40) ? C_WHITE : C_CYAN;
        tft.fillRect(px, py, (sz[i] < 35) ? 3 : 2, (sz[i] < 35) ? 3 : 2, col);
      }
    }
  } else if (screensaverType == 1) {
    // 2. Цифровой дождь (Матрица)
    static int dropY[20];
    static bool matInit = false;
    if (!matInit) {
      for (int i = 0; i < 20; i++) dropY[i] = random(-180, 0);
      matInit = true;
    }
    tft.setFont(NULL); tft.setTextSize(2);
    for (int i = 0; i < 20; i++) {
      dropY[i] += 6;
      if (dropY[i] > 260) dropY[i] = random(-120, 0);
      for (int k = 0; k < 5; k++) {
        int yy = dropY[i] - k * 16;
        if (yy >= 0 && yy < 240) {
          tft.setTextColor(k == 0 ? C_WHITE : C_GREEN);
          tft.setCursor(i * 12, yy);
          tft.write((char)random(48, 91));
        }
      }
    }
    tft.setTextSize(1);
  } else if (screensaverType == 2) {
    // 3. Прыгающий логотип AGUSHA
    static float bx = 40, by = 50, vx = 2.8, vy = 2.2;
    bx += vx; by += vy;
    if (bx <= 6 || bx >= 148) vx = -vx;
    if (by <= 6 || by >= 204) vy = -vy;
    uint16_t boxCol = isGirlMode ? C_PINK : C_CYAN;
    tft.drawRoundRect((int)bx, (int)by, 86, 30, 8, boxCol);
    tft.setFont(NULL); tft.setTextSize(2); tft.setTextColor(C_WHITE);
    tft.setCursor((int)bx + 7, (int)by + 8); tft.print("AGUSHA");
    tft.setTextSize(1);
  } else if (screensaverType == 3) {
    // 4. Живая аудиоволна
    float phase = now / 200.0;
    uint16_t wCol = isGirlMode ? C_PINK : C_CYAN;
    for (int x = 0; x < 240; x += 4) {
      int y1 = 120 + (int)(sin(x * 0.05 + phase) * 48.0);
      int y2 = 120 + (int)(cos(x * 0.03 - phase * 1.3) * 32.0);
      tft.fillCircle(x, y1, 2, C_WHITE);
      tft.drawFastVLine(x, min(120, y2), abs(y2 - 120) + 1, wCol);
    }
  } else {
    // 5. Праздничный скринсейвер строго в свою дату
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);

    if (holidayCode == 1) {
      // НОВЫЙ ГОД
      static int snowX[30], snowY[30];
      static bool snowInit = false;
      if (!snowInit) {
        for (int i = 0; i < 30; i++) { snowX[i] = random(0, 240); snowY[i] = random(0, 240); }
        snowInit = true;
      }
      for (int i = 0; i < 30; i++) {
        snowY[i] += 2 + (i % 2);
        if (snowY[i] > 236) { snowY[i] = 0; snowX[i] = random(0, 240); }
        tft.fillCircle(snowX[i], snowY[i], 2, C_WHITE);
      }
      tft.fillTriangle(120, 42, 86, 84, 154, 84, C_GREEN);
      tft.fillTriangle(120, 68, 76, 118, 164, 118, C_GREEN);
      tft.fillTriangle(120, 96, 66, 154, 174, 154, C_GREEN);
      tft.fillRect(110, 154, 20, 20, C_ORANGE);
      tft.fillCircle(120, 34, 6, C_YELLOW);
      u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
      u8g2_for_adafruit_gfx.setCursor(48, 206); u8g2_for_adafruit_gfx.print("С НОВЫМ ГОДОМ!");
    } else if (holidayCode == 5) {
      // РОЖДЕСТВО
      int r = ((now / 300) % 2 == 0) ? 26 : 18;
      tft.drawLine(120, 88 - r, 120, 88 + r, C_YELLOW);
      tft.drawLine(120 - r, 88, 120 + r, 88, C_YELLOW);
      tft.drawLine(120 - r + 6, 88 - r + 6, 120 + r - 6, 88 + r - 6, C_YELLOW);
      tft.drawLine(120 - r + 6, 88 + r - 6, 120 + r - 6, 88 - r + 6, C_YELLOW);
      u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
      u8g2_for_adafruit_gfx.setCursor(52, 168); u8g2_for_adafruit_gfx.print("С РОЖДЕСТВОМ!");
    } else if (holidayCode == 2 || holidayCode == 4 || holidayCode == 6) {
      // 23 ФЕВРАЛЯ, 9 МАЯ, 12 ИЮНЯ
      int phase = (now / 70) % 34;
      for (int a = 0; a < 10; a++) {
        float ang = a * 0.628;
        tft.fillCircle(72 + (int)(cos(ang) * phase), 80 + (int)(sin(ang) * phase), 2, C_YELLOW);
        tft.fillCircle(168 + (int)(cos(ang) * (33 - phase)), 70 + (int)(sin(ang) * (33 - phase)), 2, C_RED);
      }
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      if (holidayCode == 2) { u8g2_for_adafruit_gfx.setCursor(52, 174); u8g2_for_adafruit_gfx.print("С 23 ФЕВРАЛЯ!"); }
      else if (holidayCode == 4) { u8g2_for_adafruit_gfx.setCursor(46, 174); u8g2_for_adafruit_gfx.print("С ДНЁМ ПОБЕДЫ!"); }
      else { u8g2_for_adafruit_gfx.setCursor(46, 174); u8g2_for_adafruit_gfx.print("С ДНЁМ РОССИИ!"); }
    } else if (holidayCode == 3) {
      // 8 МАРТА
      int pulse = (sin(now / 180.0) > 0) ? 4 : 0;
      tft.fillCircle(104, 86, 16 + pulse, C_PINK); tft.fillCircle(136, 86, 16 + pulse, C_PINK);
      tft.fillTriangle(88, 92, 152, 92, 120, 130 + pulse, C_PINK);
      u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
      u8g2_for_adafruit_gfx.setCursor(68, 174); u8g2_for_adafruit_gfx.print("С 8 МАРТА!");
    } else if (holidayCode == 7) {
      // ДЕНЬ РОЖДЕНИЯ АГУШИ (6 ИЮЛЯ)
      tft.fillRoundRect(74, 92, 92, 24, 6, C_PINK);
      tft.fillRoundRect(60, 116, 120, 30, 6, C_YELLOW);
      int flame = ((now / 250) % 2 == 0) ? 5 : 3;
      int candles[3] = { 90, 120, 150 };
      for (int i = 0; i < 3; i++) {
        tft.fillRect(candles[i] - 2, 74, 4, 18, C_WHITE);
        tft.fillCircle(candles[i], 68, flame, C_ORANGE);
      }
      u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
      u8g2_for_adafruit_gfx.setCursor(16, 184); u8g2_for_adafruit_gfx.print("С ДНЁМ РОЖДЕНИЯ, АГУША!");
    }
  }
}
// =========================================================================
// БЛОК 14А: ВЕБ-ПРИЛОЖЕНИЕ AGUSHA APP (ЧАТ, ДЕВОЧКА/МАЛЬЧИК И ПАРОЛЬ 18+)
// =========================================================================
WebServer appServer(80);

void handleAppPage() {
  String html = R"rawliteral(
<!DOCTYPE html><html lang="ru"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<meta name="apple-mobile-web-app-capable" content="yes"><meta name="theme-color" content="#0f172a">
<title>Agusha App</title>
<style>
  body{font-family:-apple-system,sans-serif;background:#0f172a;color:#f8fafc;margin:0;padding:14px;max-width:480px;margin:auto;touch-action:manipulation}
  h2{text-align:center;color:#38bdf8;margin:4px 0 12px}
  .card{background:#1e293b;border-radius:14px;padding:14px;margin-bottom:12px;box-shadow:0 4px 12px rgba(0,0,0,.3)}
  .title{font-size:11px;text-transform:uppercase;color:#94a3b8;margin-bottom:8px;letter-spacing:.5px}
  .grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}
  .grid3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
  button{background:#334155;color:#fff;border:none;padding:12px 6px;border-radius:10px;font-size:13px;font-weight:600;cursor:pointer}
  button:active{background:#0284c7;transform:scale(.96)}
  .accent{background:#0284c7}
  .tama{background:#059669}
  .girl{background:#db2777}
  .mute{background:#b45309}
  .row{display:flex;gap:8px;margin-bottom:8px}
  input,select,textarea{flex:1;padding:12px;border-radius:10px;border:1px solid #475569;background:#0f172a;color:#fff;font-size:15px;width:100%;box-sizing:border-box;font-family:inherit}
  textarea{min-height:84px;resize:vertical;line-height:1.4}
  .send-btn{width:100%;padding:13px;font-size:15px;margin-top:8px}
  #reply{margin-top:10px;padding:12px;border-radius:10px;background:#0f172a;border:1px solid #334155;font-size:15px;line-height:1.45;color:#e0f2fe;min-height:68px;max-height:220px;overflow-y:auto;white-space:pre-wrap;word-wrap:break-word}
  #keyStatus{margin-top:6px;font-size:13px;color:#38bdf8;min-height:16px}
</style></head><body>
<h2>Agusha App</h2>

<div class="card"><div class="title">Чат с Agusha (дублируется на экран и сюда)</div>
  <textarea id="msg" placeholder="Напишите вопрос или сообщение для Agusha..." onkeydown="if(event.key==='Enter'&&!event.shiftKey){event.preventDefault();sendChat();}"></textarea>
  <button class="accent send-btn" onclick="sendChat()">Отправить сообщение</button>
  <div id="reply">)rawliteral" + htmlEscape(aiThought) + R"rawliteral(</div>
</div>

<div class="card"><div class="title">Котик Тамагочи</div>
  <div class="grid3">
    <button class="tama" onclick="cmd('feed=1')">Покормить</button>
    <button class="tama" onclick="cmd('play=1')">Погладить</button>
    <button class="tama" onclick="cmd('sleep=1')">Спать/Будить</button>
  </div>
</div>

<div class="card"><div class="title">Глаза, игра, режим и звук (ночь 21:30–06:30)</div>
  <div class="grid">
    <button class="accent" onclick="cmd('mood=1')">Сменить глаза</button>
    <button onclick="cmd('rps=1')">Камень-Ножницы</button>
    <button onclick="cmd('sound=1')">Сыграть мелодию</button>
    <button onclick="cmd('bright=1')">Яркость экрана</button>
    <button id="genderBtn" class=")rawliteral" + String(isGirlMode ? "girl" : "accent") + R"rawliteral(" onclick="toggleGender()">)rawliteral" + String(isGirlMode ? "Стиль: ДЕВОЧКА" : "Стиль: МАЛЬЧИК") + R"rawliteral(</button>
    <button id="muteBtn" class=")rawliteral" + String(soundMuted ? "mute" : "tama") + R"rawliteral(" onclick="toggleMute()">)rawliteral" + String(soundMuted ? "Звук: ВЫКЛ" : "Звук: ВКЛ") + R"rawliteral(</button>
  </div>
  <div style="margin-top:8px">
    <button id="ageBtn" class=")rawliteral" + String(isAdultMode ? "mute" : "tama") + R"rawliteral(" style="width:100%" onclick="toggleAge()">)rawliteral" + String(isAdultMode ? "Режим: ВЗРОСЛЫЙ 18+ (нажмите для 0+)" : "Режим: ДЕТСКИЙ 0+ (вход 18+ по паролю)") + R"rawliteral(</button>
  </div>
</div>

<div class="card"><div class="title">Экраны</div>
  <div class="grid3">
    <button onclick="cmd('page=0')">Глаза</button>
    <button onclick="cmd('page=6')">Тамагочи</button>
    <button class="accent" onclick="cmd('joke=1')">Шутка ИИ</button>
    <button onclick="cmd('page=1')">Часы</button>
    <button onclick="cmd('page=2')">Погода</button>
    <button class="accent" onclick="cmd('cat=1')">Арт ИИ</button>
  </div>
</div>

<div class="card"><div class="title">Характер Agusha (6 режимов)</div>
  <div class="grid3">
    <button onclick="cmd('char=0')">Весельчак</button>
    <button onclick="cmd('char=1')">Ворчун</button>
    <button onclick="cmd('char=2')">Соня</button>
    <button onclick="cmd('char=3')">Киборг</button>
    <button onclick="cmd('char=4')">Романтик</button>
    <button onclick="cmd('char=5')">Безумец</button>
  </div>
</div>

<div class="card"><div class="title">Настройка ИИ и пароль родителя</div>
  <div class="row">
    <select id="prov">
      <option value="0")rawliteral" + String(aiProvider == 0 ? " selected" : "") + R"rawliteral(>Zhipu / Z.ai GLM-4.5-Flash (бесплатно)</option>
      <option value="3")rawliteral" + String(aiProvider == 3 ? " selected" : "") + R"rawliteral(>GigaChat (Сбер, бесплатно)</option>
      <option value="1")rawliteral" + String(aiProvider == 1 ? " selected" : "") + R"rawliteral(>DeepSeek (deepseek-chat)</option>
      <option value="2")rawliteral" + String(aiProvider == 2 ? " selected" : "") + R"rawliteral(>Alibaba Qwen (qwen-turbo)</option>
    </select>
  </div>
  <div class="row">
    <input id="apikey" type="password" placeholder="Вставьте API-ключ / Authorization Key..." value=")rawliteral" + htmlEscape(aiApiKey) + R"rawliteral(">
    <button class="tama" style="width:auto;padding:0 14px" onclick="saveKey()">Сохранить</button>
  </div>
  <div id="keyStatus">)rawliteral" + String(aiApiKey.isEmpty() ? "Ключ не задан (работает офлайн-режим)" : "Ключ сохранён в памяти робота") + R"rawliteral(</div>
  <div class="row" style="margin-top:10px">
    <input id="newpass" type="password" placeholder="Новый пароль родителя (по умолч. 1234)">
    <button style="width:auto;padding:0 14px" onclick="savePass()">Пароль</button>
  </div>
</div>

<script>
let isWaitingChat = false;
function cmd(q){
  if(q === 'joke=1'){ document.getElementById('reply').innerText = 'Генерирую новую шутку...'; }
  if(q === 'cat=1'){ document.getElementById('reply').innerText = 'ИИ рисует картинку...'; }
  fetch('/cmd?'+q+'&t='+Date.now());
}
async function toggleGender(){
  let r = await (await fetch('/cmd?gender=1&t='+Date.now())).text();
  let b = document.getElementById('genderBtn');
  if(r === 'GIRL'){
    b.innerText = 'Стиль: ДЕВОЧКА';
    b.className = 'girl';
  } else {
    b.innerText = 'Стиль: МАЛЬЧИК';
    b.className = 'accent';
  }
}
async function toggleAge(){
  let b = document.getElementById('ageBtn');
  let isCurrentlyAdult = b.innerText.includes('ВЗРОСЛЫЙ');
  let pwd = '';
  if(!isCurrentlyAdult){
    pwd = prompt('Введите пароль родителя для включения взрослого режима:');
    if(pwd === null) return;
  }
  let r = await (await fetch('/cmd?age=1&pass='+encodeURIComponent(pwd)+'&t='+Date.now())).text();
  if(r === 'WRONG_PASS'){
    alert('Неверный пароль! Остаётся Детский режим (0+).');
  } else if(r === 'ADULT'){
    b.innerText = 'Режим: ВЗРОСЛЫЙ 18+ (нажмите для 0+)';
    b.className = 'mute';
  } else if(r === 'KIDS'){
    b.innerText = 'Режим: ДЕТСКИЙ 0+ (вход 18+ по паролю)';
    b.className = 'tama';
  }
}
async function savePass(){
  let oldP = prompt('Введите текущий пароль родителя (по умолч. 1234):');
  if(oldP === null) return;
  let newP = document.getElementById('newpass').value.trim();
  if(newP.length < 3){ alert('Пароль должен быть не короче 3 символов'); return; }
  let r = await (await fetch('/cmd?setpass=1&old='+encodeURIComponent(oldP)+'&new='+encodeURIComponent(newP)+'&t='+Date.now())).text();
  if(r === 'PASS_SAVED'){
    document.getElementById('newpass').value = '';
    alert('Новый пароль родителя сохранён!');
  } else {
    alert('Неверный текущий пароль!');
  }
}
async function toggleMute(){
  let r = await (await fetch('/cmd?mute=1&t='+Date.now())).text();
  let b = document.getElementById('muteBtn');
  if(r === 'MUTED'){
    b.innerText = 'Звук: ВЫКЛ';
    b.className = 'mute';
  } else {
    b.innerText = 'Звук: ВКЛ';
    b.className = 'tama';
  }
}
async function sendChat(){
  let m = document.getElementById('msg').value.trim();
  if(!m) return;
  let rep = document.getElementById('reply');
  isWaitingChat = true;
  rep.innerText = 'Agusha думает...';
  document.getElementById('msg').value = '';
  await fetch('/chat?text='+encodeURIComponent(m));
  for(let i=0; i<25; i++){
    await new Promise(r => setTimeout(r, 1000));
    let st = await (await fetch('/status?t='+Date.now())).text();
    if(st !== 'BUSY'){
      rep.innerText = st;
      break;
    }
  }
  isWaitingChat = false;
}
async function saveKey(){
  let k = document.getElementById('apikey').value.trim();
  let p = document.getElementById('prov').value;
  document.getElementById('keyStatus').innerText = 'Сохраняю...';
  let r = await fetch('/savekey?prov='+p+'&key='+encodeURIComponent(k));
  document.getElementById('keyStatus').innerText = await r.text();
}
setInterval(async () => {
  if(isWaitingChat) return;
  try {
    let st = await (await fetch('/status?t=' + Date.now())).text();
    let rep = document.getElementById('reply');
    if (st && st !== 'BUSY' && rep.innerText !== st) {
      rep.innerText = st;
    }
  } catch (e) {}
}, 2500);
</script></body></html>
)rawliteral";
  appServer.send(200, "text/html", html);
}
// =========================================================================
// БЛОК 14Б: ОБРАБОТЧИКИ КОМАНД ПУЛЬТА, ЧАТА, ПОЛА И РОДИТЕЛЬСКОГО ПАРОЛЯ
// =========================================================================
bool pendingJokeRequest = false;
bool pendingArtRequest  = false;

void handleSaveKey() {
  if (appServer.hasArg("prov")) aiProvider = appServer.arg("prov").toInt();
  if (appServer.hasArg("key")) {
    aiApiKey = appServer.arg("key");
    aiApiKey.trim();
  }
  prefs.begin("agusha", false);
  prefs.putString("ai_key", aiApiKey);
  prefs.putInt("ai_prov", aiProvider);
  prefs.end();

  gigaAccessToken = "";
  gigaTokenExpires = 0;
  lastPollinationsCall = 0;
  lastAiError = "";
  playHappySound();

  if (aiApiKey.isEmpty()) appServer.send(200, "text/plain; charset=utf-8", "Ключ очищен (офлайн-режим)");
  else appServer.send(200, "text/plain; charset=utf-8", "Ключ сохранён! ИИ готов к работе.");
}

void handleAppCmd() {
  unsigned long now = millis();
  lastUserInteraction = now;
  autoScreensaverActive = false;

  if (appServer.hasArg("mute")) {
    soundMuted = !soundMuted;
    prefs.begin("agusha", false);
    prefs.putBool("muted", soundMuted);
    prefs.end();
    if (!soundMuted) playTapSound();
    appServer.send(200, "text/plain", soundMuted ? "MUTED" : "UNMUTED");
    return;
  }
  if (appServer.hasArg("gender")) {
    isGirlMode = !isGirlMode;
    prefs.begin("agusha", false);
    prefs.putBool("girl", isGirlMode);
    prefs.end();
    currentPage = 0;
    currentMood = isGirlMode ? MOOD_BOWS : MOOD_NORMAL;
    lastRenderedPage = -1;
    if (isGirlMode) playFairyMelody(); else playHappySound();
    appServer.send(200, "text/plain", isGirlMode ? "GIRL" : "BOY");
    return;
  }
  if (appServer.hasArg("age")) {
    if (!isAdultMode) {
      String enteredPass = appServer.hasArg("pass") ? appServer.arg("pass") : "";
      if (enteredPass != adultPassword) {
        playAngrySound();
        appServer.send(200, "text/plain", "WRONG_PASS");
        return;
      }
      isAdultMode = true;
    } else {
      isAdultMode = false;
    }
    prefs.begin("agusha", false);
    prefs.putBool("adult", isAdultMode);
    prefs.end();
    refillAndShuffleDeck();
    currentPage = 0;
    currentMood = isAdultMode ? MOOD_COOL : MOOD_BLUSH_HAPPY;
    lastRenderedPage = -1;
    playHappySound();
    appServer.send(200, "text/plain", isAdultMode ? "ADULT" : "KIDS");
    return;
  }
  if (appServer.hasArg("setpass")) {
    String oldP = appServer.hasArg("old") ? appServer.arg("old") : "";
    String newP = appServer.hasArg("new") ? appServer.arg("new") : "";
    if (oldP == adultPassword && newP.length() >= 3) {
      adultPassword = newP;
      prefs.begin("agusha", false);
      prefs.putString("adult_pass", adultPassword);
      prefs.end();
      playHappySound();
      appServer.send(200, "text/plain", "PASS_SAVED");
    } else {
      playAngrySound();
      appServer.send(200, "text/plain", "WRONG_PASS");
    }
    return;
  }
  if (appServer.hasArg("page")) {
    int p = appServer.arg("page").toInt();
    if (p >= 0 && p <= 6) {
      currentPage = p;
      clockSubPage = 0;
      weatherSubPage = 0;
      lastRenderedPage = -1;
      playTapSound();
    }
  }
  if (appServer.hasArg("joke")) {
    pendingJokeRequest = true;
    currentPage = 3;
    aiThought = "Генерирую шутку...";
    lastRenderedPage = -1;
    playTapSound();
  }
  if (appServer.hasArg("cat")) {
    pendingArtRequest = true;
    hasAiCat = false;
    currentPage = 4;
    lastRenderedPage = -1;
    playTapSound();
  }
  if (appServer.hasArg("char")) {
    int c = appServer.arg("char").toInt();
    if (c >= 0 && c < TOTAL_CHARS) {
      robotCharacter = c;
      currentMood = pickMoodByCharacter();
      currentPage = 0;
      lastSaccade = 0;
      charBannerUntil = now + 2200;
      playMusicMelody();
    }
  }
  if (appServer.hasArg("mood")) {
    currentMood = nextNonRepeatingMood();
    affectionLevel = min(100, affectionLevel + 10);
    saveAffection();
    currentPage = 0;
    lastSaccade = 0;
    lastRandomMood = now;
    playHappySound();
  }
  if (appServer.hasArg("feed"))  { feedTamagotchi(); currentPage = 6; lastRenderedPage = -1; }
  if (appServer.hasArg("play"))  { playWithTamagotchi(); currentPage = 0; }
  if (appServer.hasArg("sleep")) { toggleSleepTamagotchi(); currentPage = 0; }
  if (appServer.hasArg("rps"))   { startRpsGame(); }
  if (appServer.hasArg("sound")) { playRandomMelody(); }
  if (appServer.hasArg("bright")) {
    highBrightness = !highBrightness;
    ledcWrite(1, highBrightness ? 255 : 35);
    playTapSound();
  }
  appServer.send(200, "text/plain", "OK");
}

void handleAppStatus() {
  if (pendingChatRequest || pendingJokeRequest || pendingArtRequest) {
    appServer.send(200, "text/plain; charset=utf-8", "BUSY");
  } else {
    String webReply = lastAiError.isEmpty() ? aiThought : (aiThought + " [" + lastAiError + "]");
    appServer.send(200, "text/plain; charset=utf-8", webReply);
  }
}

void handleAppChat() {
  if (!appServer.hasArg("text")) { appServer.send(400, "text/plain", "Empty"); return; }
  pendingChatText = appServer.arg("text");
  pendingChatRequest = true;
  lastAiError = "";
  autoScreensaverActive = false;
  lastUserInteraction = millis();
  appServer.send(200, "text/plain; charset=utf-8", "OK");
}
// =========================================================================
// БЛОК 15: СЕНСОР TTP223 (ВЫХОД ИЗ СКРИНСЕЙВЕРА, 7 ЭКРАНОВ, 6 ХАРАКТЕРОВ)
// =========================================================================
void handleTouch() {
  bool currentPinState = digitalRead(TOUCH_PIN);
  unsigned long now = millis();

  static unsigned long lastEdgeTime = 0;
  if (currentPinState != lastPinState) {
    if (now - lastEdgeTime < 35) return;
    lastEdgeTime = now;
  }

  if (currentPinState && !lastPinState) {
    lastUserInteraction = now;
    // Выход из скринсейвера по любому тапу — сразу на главный экран глаз (currentPage = 0)
    if (autoScreensaverActive) {
      autoScreensaverActive = false;
      currentPage = 0;
      lastRenderedPage = -1;
      isLongPressHandled = true;
      tapCounter = 0;
      lastPinState = currentPinState;
      playTapSound();
      return;
    }
    pressStartTime = now;
    isLongPressHandled = false;
  } else if (currentPinState && lastPinState) {
    lastUserInteraction = now;
    if ((now - pressStartTime > LONG_PRESS_TIME) && !isLongPressHandled) {
      playTapSound();
      currentPage = (currentPage + 1) % 7;
      clockSubPage = 0;
      weatherSubPage = 0;
      lastRenderedPage = -1;
      if (currentPage == 5) startRpsGame();
      isLongPressHandled = true;
      tapCounter = 0;
    }
  } else if (!currentPinState && lastPinState) {
    lastUserInteraction = now;
    unsigned long pressDur = now - pressStartTime;
    if (pressDur >= 35 && pressDur < LONG_PRESS_TIME && !isLongPressHandled) {
      tapCounter++;
      lastTapTime = now;
    }
  }
  lastPinState = currentPinState;

  if (tapCounter > 0 && (now - lastTapTime > DOUBLE_TAP_DELAY)) {
    lastUserInteraction = now;
    if (tapCounter >= 3) {
      robotCharacter = (robotCharacter + 1) % TOTAL_CHARS;
      currentMood = pickMoodByCharacter();
      currentPage = 0;
      charBannerUntil = now + 2200;
      playMusicMelody();
    } else if (tapCounter == 2) {
      highBrightness = !highBrightness;
      ledcWrite(1, highBrightness ? 255 : 35);
      playNote(1200, 40); playNote(1200, 40);
    } else if (tapCounter == 1) {
      if (currentPage == 0) {
        currentMood = nextNonRepeatingMood();
        affectionLevel = min(100, affectionLevel + 10);
        saveAffection();
        lastSaccade = 0;
        lastRandomMood = now;
        playHappySound();
      } else if (currentPage == 1) {
        clockSubPage = (clockSubPage + 1) % 2;
        lastRenderedPage = -1;
        playTapSound();
      } else if (currentPage == 2) {
        weatherSubPage = (weatherSubPage + 1) % 2;
        lastRenderedPage = -1;
        playTapSound();
      } else if (currentPage == 3) {
        fetchAiThought();
      } else if (currentPage == 4) {
        fetchAiCatArt();
      } else if (currentPage == 5) {
        startRpsGame();
      } else if (currentPage == 6) {
        if (tamaSleeping) toggleSleepTamagotchi();
        else feedTamagotchi();
        lastRenderedPage = -1;
      }
    }
    tapCounter = 0;
  }
}
// =========================================================================
// БЛОК 16: ЗАСТАВКА, SETUP() И ГЛАВНЫЙ ЦИКЛ LOOP()
// =========================================================================
void playBootAnimation() {
  uint16_t mainCol = isGirlMode ? C_PINK : C_CYAN;
  for (int r = 0; r < 170; r += 14) { tft.fillCircle(120, 120, r, mainCol); delay(8); }
  for (int r = 0; r < 170; r += 14) { tft.fillCircle(120, 120, r, C_BLACK); delay(8); }
  tft.setFont(&FreeSansBold18pt7b);
  tft.setTextColor(mainCol);
  tft.setCursor(44, 130); tft.print("AGUSHA");
  tft.setFont(NULL);
  delay(900);
}

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // ШИМ-подсветка квадратного дисплея 240x240 на канале 1
  ledcSetup(1, 5000, 8);
  ledcAttachPin(TFT_BL, 1);
  ledcWrite(1, 255);
  highBrightness = true;

  tft.init(240, 240);
  tft.setRotation(0);
  tft.fillScreen(C_BLACK);

  u8g2_for_adafruit_gfx.begin(tft);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);

  loadConfig();
  loadTamagotchi();
  refillAndShuffleDeck();
  leftEye.init(32, 76, 72, 72);
  rightEye.init(136, 76, 72, 72);

  if (isGirlMode) playFairyMelody(); else playLevelUpMelody();
  playBootAnimation();

  bool connected = false;
  if (!wifiSsid.isEmpty()) {
    tft.fillScreen(C_BLACK);
    tft.setTextColor(C_CYAN); tft.setTextSize(2);
    tft.setCursor(52, 110); tft.print("Connecting...");
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
    unsigned long wifiStart = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - wifiStart < 12000)) delay(200);
    connected = (WiFi.status() == WL_CONNECTED);
  }
  if (!connected) connected = connectToBestOpenWiFi();
  if (!connected) { startConfigPortal(); return; }

  configTime(0, 0, ntpServer);
  setenv("TZ", tzString.c_str(), 1);
  tzset();

  MDNS.begin("agusha");
  appServer.on("/", handleAppPage);
  appServer.on("/cmd", handleAppCmd);
  appServer.on("/chat", handleAppChat);
  appServer.on("/status", handleAppStatus);
  appServer.on("/savekey", handleSaveKey);
  appServer.begin();

  resolveCityCoordsIfNeeded();
  getWeatherAndForecast();
  aiThought = isAdultMode ? String(offlineAdultThoughts[0]) : String(offlineKidsThoughts[0]);

  unsigned long now = millis();
  lastWeatherUpdate = now;
  lastAiUpdate = now;
  lastUserInteraction = now;
  lastRenderedPage = -1;
}

void loop() {
  if (inConfigMode) { configServer.handleClient(); return; }
  appServer.handleClient();

  if (pendingChatRequest) {
    delay(60);
    String genderHint = isGirlMode ? "девочка-робот Агуша" : "мини-робот Агуша";
    String roleHint = isAdultMode
      ? ("Ты остроумный " + genderHint + " для взрослого собеседника (с лёгким юмором и иронией, но без мата).")
      : ("Ты добрый " + genderHint + " для ребёнка (строго цензура 0+, очень дружелюбно, без сарказма и взрослых тем).");
    String prompt = roleHint + " Тебе написали: " + pendingChatText +
                    ". Ответь на русском языке без смайлов, 1-2 коротких предложения.";
    String reply = askPollinationsAI(prompt, 35000);
    bool hasCyrillic = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);

    if (!hasCyrillic || reply.length() < 2) {
      if (lastAiError.isEmpty()) {
        if (aiApiKey.isEmpty()) lastAiError = "Ключ пуст";
        else if (reply.length() > 0) lastAiError = "Ответ без кириллицы: " + reply.substring(0, 30);
        else lastAiError = "Пустой ответ от сервера";
      }
      reply = "Бип-буп! Понял тебя!";
    }

    aiThought = reply;
    currentPage = 3;
    lastRenderedPage = -1;
    currentMood = MOOD_EXCITED;
    lastUserInteraction = millis();
    pendingChatRequest = false;
    playHappySound();
  }

  if (pendingJokeRequest) {
    delay(60);
    pendingJokeRequest = false;
    fetchAiThought();
    lastUserInteraction = millis();
  }

  if (pendingArtRequest) {
    delay(60);
    pendingArtRequest = false;
    fetchAiCatArt();
    lastUserInteraction = millis();
  }

  unsigned long now = millis();
  handleTouch();

  // Автоматическое снижение подсветки ночью (21:30 - 06:30) и возврат утром
  static int lastNightState = -1;
  int currentNightState = isSilentNightTime() ? 1 : 0;
  if (currentNightState != lastNightState) {
    lastNightState = currentNightState;
    highBrightness = (currentNightState == 0);
    ledcWrite(1, highBrightness ? 255 : 35);
  }

  updateTamagotchiNeeds();

  // На экранах ИИ (currentPage == 3 шутки/ответы ИИ и currentPage == 4 картинки ИИ)
  // автовозврат через 10 секунд ОТКЛЮЧЁН — читаем и смотрим сколько нужно,
  // а через 5 минут бездействия включается скринсейвер (после выхода из которого откроются глазки).
  if (!autoScreensaverActive && currentPage != 0 && currentPage != 3 && currentPage != 4 &&
      (now - lastUserInteraction > INACTIVITY_TIMEOUT_MS)) {
    currentPage = 0;
    clockSubPage = 0;
    weatherSubPage = 0;
    lastRenderedPage = -1;
    tapCounter = 0;
    lastSaccade = 0;
    playTapSound();
  }

  if (!autoScreensaverActive && (now - lastUserInteraction > SCREENSAVER_IDLE_MS)) {
    autoScreensaverActive = true;
    lastScreensaverSwitch = now;
    screensaverType = 0;
    lastRenderedPage = -1;
  }

  struct tm t;
  if (getFastLocalTime(&t)) {
    if (t.tm_min == 0 && t.tm_sec < 3 && t.tm_hour != lastChimeHour) {
      lastChimeHour = t.tm_hour;
      if (t.tm_hour >= 8 && t.tm_hour <= 22) playHourlyMelody();
    }
  }

  // Неповторяющееся автоперемешивание глаз каждые 5.5 секунд на главном экране
  if (now - lastRandomMood > AUTO_EYE_SHUFFLE_MS) {
    lastRandomMood = now;
    if (!tamaSleeping && tamaHunger >= 20 && tamaEnergy >= 15) {
      currentMood = pickMoodByCharacter();
    }
    lastSaccade = 0;
  }

  if (currentPage == 0 && !autoScreensaverActive) {
    if (now - lastWeatherUpdate > 600000UL) { getWeatherAndForecast(); lastWeatherUpdate = now; }
    if (now - lastAiUpdate > 180000UL) { fetchAiThought(); lastAiUpdate = now; }
  }

  if (autoScreensaverActive) {
    drawScreensaverMode();
  } else {
    switch (currentPage) {
      case 0: drawEmoPage(); break;
      case 1:
        if (clockSubPage == 0) drawClock();
        else drawWorldClock();
        break;
      case 2:
        if (weatherSubPage == 0) drawWeatherCard();
        else drawForecastPage();
        break;
      case 3: drawAiThoughtPage(); break;
      case 4: drawAiCatPage(); break;
      case 5: drawRpsPage(); break;
      case 6: drawTamagotchiPage(); break;
    }
  }
}
