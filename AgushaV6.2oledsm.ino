/*
 * =========================================================================
 * ПРОЕКТ: Умный настольный робот-помощник «Agusha» (V6.3 OLED Family)
 * =========================================================================
 * ПЛАТА:   ESP32-C3 SuperMini + плата расширения (с разъёмом АКБ)
 * ЭКРАН:   OLED 0.96" 128x64, драйвер SSD1306 (I2C, 400 кГц)
 *          Пины I2C: SDA=8, SCL=9, VCC=3.3V, GND=GND (адрес 0x3C)
 * ЗВУК:    Пьезоизлучатель / бузер (ШИМ ledcWriteTone, канал 0, 15 мелодий)
 *          Пины: (+) = GPIO 4, (-) = GND
 * УПРАВЛЕНИЕ: Сенсорная кнопка TTP223 (GPIO 7) + Веб-пульт (agusha.local)
 * БИБЛИОТЕКИ: Adafruit_GFX, Adafruit_SSD1306, U8g2_for_Adafruit_GFX,
 *             Arduino_JSON
 * =========================================================================
 */

// =========================================================================
// ПРОШИВКА AGUSHA V6.3 — БЛОК 1 ИЗ 20: БИБЛИОТЕКИ, ПИНЫ И ПРОТОТИПЫ
// =========================================================================
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Arduino_JSON.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "time.h"
#include <math.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64

#define OLED_SDA   8   // Линия данных I2C (SDA)
#define OLED_SCL   9   // Линия тактирования I2C (SCL)
#define OLED_ADDR  0x3C
#define BUZZER_PIN 4   // Пьезобузер (+) перенесён на GPIO 4
#define TOUCH_PIN  7   // Сенсорная кнопка TTP223

#define C_BG        SSD1306_BLACK
#define C_WHITE     SSD1306_WHITE
#define C_CYAN      SSD1306_WHITE
#define C_EYE_CYAN  SSD1306_WHITE
#define C_EYE_GOLD  SSD1306_WHITE
#define C_BLUE      SSD1306_WHITE
#define C_YELLOW    SSD1306_WHITE
#define C_ORANGE    SSD1306_WHITE
#define C_GREEN     SSD1306_WHITE
#define C_PINK      SSD1306_WHITE
#define C_RED       SSD1306_WHITE
#define C_PURPLE    SSD1306_WHITE
#define C_DARK_CARD SSD1306_BLACK
#define C_GRAY      SSD1306_WHITE
#define C_LIGHT     SSD1306_WHITE

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
U8G2_FOR_ADAFRUIT_GFX u8g2_for_adafruit_gfx;
WebServer server(80);

void pushFrame() {
  display.display();
}

String aiThought = "Привет! Я Agusha, заряд 100%!";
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
int getNextUniqueSaver(int totalSavers);
bool smartConnectWiFi(bool silentBackground);

// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 2 ИЗ 20: БИТОВЫЕ ИКОНКИ (PROGMEM)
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

// Иконки погоды (32x32 и 16x16 пикселей) и декоративные значки эмоций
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
// ПРОШИВКА AGUSHA V6.2 — БЛОК 3 ИЗ 20: БУЗЕР (КАНАЛ 0) И 15 МЕЛОДИЙ
// =========================================================================
bool soundMuted = false; // Отключение звука из веб-пульта

// Проверка ночного тихого времени (с 21:30 до 06:30 по местному времени)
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

// Воспроизведение ноты на пьезобузере (ШИМ-канал 0, пин BUZZER_PIN = 3)
void playNote(int freq, int dur) {
  if (soundMuted || isSilentNightTime()) return;
  if (freq <= 0) {
    ledcWriteTone(0, 0);
    delay(dur);
    return;
  }
  ledcWriteTone(0, freq);
  delay(dur);
  ledcWriteTone(0, 0);
  delay((int)(dur * 0.15f));
}

// Набор из 15 мелодий и звуковых эффектов робота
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
// ПРОШИВКА AGUSHA V6.4 — БЛОК 4 ИЗ 20: 7 ХАРАКТЕРОВ (70 МОРДОЧЕК)
// =========================================================================
#define TOTAL_PAGES 17

int currentPage = 0, clockSubPage = 0, weatherSubPage = 0, sunSubPage = 0;
int tapCounter = 0, lastChimeHour = -1;
bool highBrightness = true, lastPinState = false, isLongPressHandled = false;
unsigned long lastTapTime = 0, pressStartTime = 0, lastRandomMood = 0;
const unsigned long LONG_PRESS_TIME = 800, DOUBLE_TAP_DELAY = 320;
const unsigned long AUTO_EYE_SHUFFLE_MS = 7000;

const unsigned long SCREENSAVER_IDLE_MS = 90000UL;
bool autoScreensaverActive = false;
int screensaverType = 0;
unsigned long lastScreensaverSwitch = 0;

// 0. ДРУЖЕЛЮБНЫЙ (100..109)
#define F_BIG_SPARK     100
#define F_HAPPY_ARCH    101
#define F_WINK_BLEP     102
#define F_FRECKLE_SHY   103
#define F_CURIOUS_ASYM  104
#define F_LASHES_SWEET  105
#define F_SQUINT_GRIN   106
#define F_HALF_DROOP    107
#define F_RING_IRIS     108
#define F_WIDE_WONDER   109

// 1. ВЕСЕЛЬЧАК (110..119)
#define J_LAUGH_XD      110
#define J_STAR_BURST    111
#define J_DERP_CRAZY    112
#define J_BOW_KAWAII    113
#define J_MEGA_SHOCK    114
#define J_WINK_STAR     115
#define J_HYPNO_WHIRL   116
#define J_TEASE_BLEP    117
#define J_DIAMOND_JOY   118
#define J_TOOTHY_GRIN   119

// 2. ВОРЧУН (120..129)
#define G_ANGRY_SLANT   120
#define G_ONE_BROW_UP   121
#define G_SMUG_SQUINT   122
#define G_VAMPIRE_BITE  123
#define G_EYE_ROLL      124
#define G_RAZOR_SLIT    125
#define G_DEVIL_GRIN    126
#define G_CROSS_RAGE    127
#define G_PUFF_CHEEKS   128
#define G_GLARE_SHADOW  129

// 3. СОНЯ (130..139)
#define S_BUBBLE_DOZE   130
#define S_DEEP_ZZZ      131
#define S_MEGA_YAWN     132
#define S_PUPPY_SAD     133
#define S_WATERFALL_CRY 134
#define S_HEAVY_LIDS    135
#define S_CRESCENT_NAP  136
#define S_HALF_AWAKE    137
#define S_FLAT_TIRED    138
#define S_TREMBLE_TEAR  139

// 4. КИБОРГ (140..149)
#define C_VISOR_SCAN    140
#define C_CYCLOPS_OPTIC 141
#define C_BATTERY_DUO   142
#define C_CROSSHAIR     143
#define C_CYBER_SHADES  144
#define C_SQUARE_BOT    145
#define C_RADAR_DISH    146
#define C_BINARY_10     147
#define C_CRYPTO_DOLLAR 148
#define C_LASER_SLITS   149

// 5. РОМАНТИК (150..159)
#define R_HEART_PULSE   150
#define R_BLUSH_LASHES  151
#define R_KISS_BLOW     152
#define R_ROYAL_TIARA   153
#define R_UWU_BIG       154
#define R_NESTED_HEARTS 155
#define R_ARROW_HEART   156
#define R_STARRY_GAZE   157
#define R_SHY_ARCHES    158
#define R_BUTTERFLY_LUV 159

// 6. AGUSHA / КОТ-БАТОН (160..169)
#define K_CAT_CLASSIC   160
#define K_CAT_PURR      161
#define K_CAT_BEG_FISH  162
#define K_CAT_ANGRY_HIS 163
#define K_CAT_SLEEP_CUR 164
#define K_CAT_WINK_3    165
#define K_CAT_HEART_EYE 166
#define K_CAT_SPOOKED   167
#define K_CAT_YARN_BALL 168
#define K_CAT_KING      169

// Совместимость со старыми константами
#define MOOD_SURPRISED      J_MEGA_SHOCK
#define MOOD_STAR_EYES      J_STAR_BURST
#define MOOD_G_SKULL_CROSS  G_CROSS_RAGE
#define MOOD_DEVIL          G_DEVIL_GRIN

#define CHAR_FRIENDLY 0
#define CHAR_JOKER    1
#define CHAR_GRUMPY   2
#define CHAR_SLEEPY   3
#define CHAR_CYBORG   4
#define CHAR_ROMANTIC 5
#define CHAR_CAT      6
#define TOTAL_CHARS   7

int robotCharacter = CHAR_CAT;
int currentMood = K_CAT_CLASSIC;
unsigned long lastUserInteraction = 0;
unsigned long charBannerUntil = 0;
int screensaverWakeCount = 0;

const int CHAR_MOODS[TOTAL_CHARS][10] = {
  { F_BIG_SPARK, F_HAPPY_ARCH, F_WINK_BLEP, F_FRECKLE_SHY, F_CURIOUS_ASYM, F_LASHES_SWEET, F_SQUINT_GRIN, F_HALF_DROOP, F_RING_IRIS, F_WIDE_WONDER },
  { J_LAUGH_XD, J_STAR_BURST, J_DERP_CRAZY, J_BOW_KAWAII, J_MEGA_SHOCK, J_WINK_STAR, J_HYPNO_WHIRL, J_TEASE_BLEP, J_DIAMOND_JOY, J_TOOTHY_GRIN },
  { G_ANGRY_SLANT, G_ONE_BROW_UP, G_SMUG_SQUINT, G_VAMPIRE_BITE, G_EYE_ROLL, G_RAZOR_SLIT, G_DEVIL_GRIN, G_CROSS_RAGE, G_PUFF_CHEEKS, G_GLARE_SHADOW },
  { S_BUBBLE_DOZE, S_DEEP_ZZZ, S_MEGA_YAWN, S_PUPPY_SAD, S_WATERFALL_CRY, S_HEAVY_LIDS, S_CRESCENT_NAP, S_HALF_AWAKE, S_FLAT_TIRED, S_TREMBLE_TEAR },
  { C_VISOR_SCAN, C_CYCLOPS_OPTIC, C_BATTERY_DUO, C_CROSSHAIR, C_CYBER_SHADES, C_SQUARE_BOT, C_RADAR_DISH, C_BINARY_10, C_CRYPTO_DOLLAR, C_LASER_SLITS },
  { R_HEART_PULSE, R_BLUSH_LASHES, R_KISS_BLOW, R_ROYAL_TIARA, R_UWU_BIG, R_NESTED_HEARTS, R_ARROW_HEART, R_STARRY_GAZE, R_SHY_ARCHES, R_BUTTERFLY_LUV },
  { K_CAT_CLASSIC, K_CAT_PURR, K_CAT_BEG_FISH, K_CAT_ANGRY_HIS, K_CAT_SLEEP_CUR, K_CAT_WINK_3, K_CAT_HEART_EYE, K_CAT_SPOOKED, K_CAT_YARN_BALL, K_CAT_KING }
};

int charOrderBag[TOTAL_CHARS];
int charOrderPos = 99;
int lastCharacterUsed = -1;

int charMoodBag[10];
int charMoodBagPos = 99;
int lastShownCharMood = -1;

int getNextUniqueCharacter() {
  if (charOrderPos >= TOTAL_CHARS) {
    for (int i = 0; i < TOTAL_CHARS; i++) charOrderBag[i] = i;
    for (int i = TOTAL_CHARS - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = charOrderBag[i]; charOrderBag[i] = charOrderBag[j]; charOrderBag[j] = tmp;
    }
    if (charOrderBag[0] == lastCharacterUsed) {
      int tmp = charOrderBag[0]; charOrderBag[0] = charOrderBag[TOTAL_CHARS - 1]; charOrderBag[TOTAL_CHARS - 1] = tmp;
    }
    charOrderPos = 0;
  }
  int nextC = charOrderBag[charOrderPos++];
  if (nextC == robotCharacter) {
    if (charOrderPos >= TOTAL_CHARS) charOrderPos = 0;
    nextC = charOrderBag[charOrderPos++];
  }
  lastCharacterUsed = nextC;
  return nextC;
}

void reshuffleCharacterBag() {
  for (int i = 0; i < 10; i++) charMoodBag[i] = CHAR_MOODS[robotCharacter][i];
  for (int i = 9; i > 0; i--) {
    int j = random(0, i + 1);
    int tmp = charMoodBag[i]; charMoodBag[i] = charMoodBag[j]; charMoodBag[j] = tmp;
  }
  if (charMoodBag[0] == lastShownCharMood) {
    int tmp = charMoodBag[0]; charMoodBag[0] = charMoodBag[9]; charMoodBag[9] = tmp;
  }
  charMoodBagPos = 0;
}

void setRobotCharacter(int newChar) {
  robotCharacter = (newChar + TOTAL_CHARS) % TOTAL_CHARS;
  lastCharacterUsed = robotCharacter;
  charMoodBagPos = 99;
  reshuffleCharacterBag();
  currentMood = charMoodBag[charMoodBagPos++];
  lastShownCharMood = currentMood;
}

int getNextCharacterMood() {
  if (charMoodBagPos >= 10) {
    int nextChar = getNextUniqueCharacter();
    setRobotCharacter(nextChar);
    charBannerUntil = millis() + 2400UL;
    return currentMood;
  }
  int nextM = charMoodBag[charMoodBagPos++];
  lastShownCharMood = nextM;
  return nextM;
}

// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 5 ИЗ 20: ФИЗИКА ГЛАЗ И НАСТРОЙКИ NVS
// =========================================================================
struct Eye {
  float x, y, w, h, targetX, targetY, targetW, targetH;
  float pupilX, pupilY, targetPupilX, targetPupilY;
  float velX, velY, velW, velH, pVelX, pVelY;
  float k = 0.12, d = 0.60, pk = 0.08, pd = 0.50;
  bool blinking;
  unsigned long lastBlink, nextBlinkTime;

  void init(float _x, float _y, float _w, float _h) {
    x = targetX = _x; y = targetY = _y; w = targetW = _w; h = targetH = _h;
    pupilX = targetPupilX = pupilY = targetPupilY = 0;
    nextBlinkTime = millis() + random(1000, 4000);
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
unsigned long lastSaccade = 0, saccadeInterval = 3000;
float breathVal = 0;

// Получение локального времени с учётом часового пояса
bool getFastLocalTime(struct tm* info) {
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
  setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
  tzset();
  localtime_r(&now, info);
  return true;
}

#define CONFIG_AP_SSID "Agusha-Setup"
#define CONFIG_AP_PASS "12345678"
Preferences prefs;
bool inConfigMode = false;

String city = "Magnitogorsk", wifiSsid = "", wifiPass = "", tzString = "YEKT-5";
String aiApiKey = "";
int aiProvider = 0;
float cityLat = 53.41, cityLon = 58.98;
String cachedCoordsCity = "";
unsigned long lastWeatherUpdate = 0;
float temperature = 0.0, feelsLike = 0.0;
int humidity = 0;
int pressureMmHg = 750;
float windSpeedMs = 0.0;
int windDirDeg = 0;
String weatherMain = "Clear", weatherDesc = "Ясно";

// Показатели качества воздуха, УФ-индекса и магнитных бурь (подэкраны Погоды)
int airAqi = 0;
float airPm25 = 0.0;
float uvIndexMax = 0.0;
float geomagKp = 0.0;
unsigned long lastAirGeoUpdate = 0;

struct ForecastDay { String dayName; int temp; String iconType; };
ForecastDay fcast[3];
const char* ntpServer1 = "ntp1.vniiftri.ru";
const char* ntpServer2 = "ntp.msk-ix.ru";
const char* ntpServer3 = "ru.pool.ntp.org";
int affectionLevel = 50;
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

// Загрузка настроек из энергонезависимой памяти NVS
void loadConfig() {
  prefs.begin("kotbaton", true);
  wifiSsid         = prefs.getString("ssid", "");
  wifiPass         = prefs.getString("pass", "");
  city             = prefs.getString("city", "Magnitogorsk");
  tzString         = prefs.getString("tz", "YEKT-5");
  cityLat          = prefs.getFloat("lat", 53.41);
  cityLon          = prefs.getFloat("lon", 58.98);
  cachedCoordsCity = prefs.getString("latCity", "Magnitogorsk");
  affectionLevel   = prefs.getInt("affection", 50);
  aiProvider       = prefs.getInt("ai_prov", 0);
  aiApiKey         = prefs.getString(("key_" + String(aiProvider)).c_str(), prefs.getString("ai_key", ""));
  soundMuted       = prefs.getBool("muted", false);
  prefs.end();
}

void saveConfig(const String& s, const String& p, const String& cty, const String& tz) {
  prefs.begin("kotbaton", false);
  prefs.putString("ssid", s);
  prefs.putString("pass", p);
  prefs.putString("city", cty);
  prefs.putString("tz", tz);
  prefs.end();
}

void saveAffection() {
  static unsigned long lastAffSave = 0;
  static int lastSavedAff = -1;
  if (affectionLevel == lastSavedAff || millis() - lastAffSave < 10000) return;
  lastAffSave = millis();
  lastSavedAff = affectionLevel;
  prefs.begin("kotbaton", false);
  prefs.putInt("affection", affectionLevel);
  prefs.end();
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
// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 6 ИЗ 20: ПОРТАЛ WI-FI И ЭКРАН IP (128x64)
// =========================================================================
void handleConfigRoot() {
  String html = F("<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
                  "<title>Agusha Wi-Fi Setup</title><style>body{font-family:sans-serif;max-width:420px;margin:20px auto;padding:20px;background:#0c1929;color:#e8f4fc;}"
                  "input,select{width:100%;padding:11px;margin:6px 0 12px;border:1px solid #2d4a6f;border-radius:8px;box-sizing:border-box;background:#1a2d47;color:#e8f4fc;font-size:15px;}"
                  "button{width:100%;padding:13px;background:#0284c7;color:#fff;border:none;border-radius:8px;font-size:16px;font-weight:bold;margin-top:8px;cursor:pointer;}"
                  ".off{background:#475569;margin-top:14px;}</style></head><body>"
                  "<h2>Настройка Wi-Fi Agusha</h2><form action='/save' method='POST'>"
                  "<label>Выберите найденную сеть:</label><select name='ssid'>");
  html += scannedNetworksHtml;
  html += F("</select><label>Пароль от Wi-Fi:</label><input name='pass' type='password' placeholder='Введите пароль...'>"
            "<label>Город (на англ. или рус.):</label><input name='city' value='");
  html += htmlEscape(city);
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
  saveConfig(server.arg("ssid"), server.arg("pass"),
             server.arg("city").isEmpty() ? "Magnitogorsk" : server.arg("city"),
             server.arg("tz").isEmpty() ? "YEKT-5" : server.arg("tz"));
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

  display.clearDisplay();
  display.fillRect(0, 0, 128, 13, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(18, 10);
  u8g2_for_adafruit_gfx.print("НАСТРОЙКА WI-FI");

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(2, 26); u8g2_for_adafruit_gfx.print("WiFi: Agusha-Setup");
  u8g2_for_adafruit_gfx.setCursor(2, 40); u8g2_for_adafruit_gfx.print("Пароль: 12345678");
  u8g2_for_adafruit_gfx.setCursor(2, 56); u8g2_for_adafruit_gfx.print("IP: 192.168.4.1");
  pushFrame();
}

bool smartConnectWiFi(bool silentBackground) {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  if (!wifiSsid.isEmpty()) {
    if (!silentBackground) {
      display.clearDisplay();
      u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
      u8g2_for_adafruit_gfx.setFontMode(1);
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(10, 36);
      u8g2_for_adafruit_gfx.print("Подключаю Wi-Fi...");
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
    display.clearDisplay();
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(22, 36);
    u8g2_for_adafruit_gfx.print("Поиск сетей...");
    pushFrame();
  }
  int n = WiFi.scanNetworks();

  if (n <= 0) {
    isOfflineMode = true;
    WiFi.mode(WIFI_OFF);
    if (!silentBackground) {
      display.clearDisplay();
      u8g2_for_adafruit_gfx.setCursor(24, 36);
      u8g2_for_adafruit_gfx.print("Офлайн-режим");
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
  String proto = "http"; proto += "://";

  display.clearDisplay();
  display.fillRect(0, 0, 128, 13, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(18, 10);
  u8g2_for_adafruit_gfx.print("ВЕБ-ПУЛЬТ ГОТОВ");

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  int wIp = u8g2_for_adafruit_gfx.getUTF8Width(ipStr.c_str());
  u8g2_for_adafruit_gfx.setCursor(max(2, (128 - wIp) / 2), 28);
  u8g2_for_adafruit_gfx.print(ipStr);

  u8g2_for_adafruit_gfx.setCursor(4, 43);
  u8g2_for_adafruit_gfx.print(proto + "agusha.local");

  u8g2_for_adafruit_gfx.setCursor(4, 58);
  u8g2_for_adafruit_gfx.print("WiFi: " + WiFi.SSID().substring(0, 15));

  pushFrame();
  playHappySound();
  delay(3500);
}
// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 7 ИЗ 20: ПОГОДА, ВОЗДУХ, МАГН. БУРИ И ЦБ
// =========================================================================
String gigaAccessToken = "";
unsigned long gigaTokenExpires = 0;
bool pendingChatRequest = false;
String pendingChatText = "";

float rateUsdRub = 0.0;
float rateEurRub = 0.0;
float rateCnyRub = 0.0;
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
  if (kPos < 0) return 0.0;
  int colonPos = src.indexOf(':', kPos + key.length());
  if (colonPos < 0) return 0.0;
  int start = colonPos + 1;
  while (start < (int)src.length() && (src[start] == ' ' || src[start] == '"' || src[start] == '\n' || src[start] == '\r')) start++;
  int end = start;
  while (end < (int)src.length() && (isdigit(src[end]) || src[end] == '.' || src[end] == '-')) end++;
  if (end <= start) return 0.0;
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
    http.addHeader("User-Agent", "AgushaESP32/6.2");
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
  if (cachedCoordsCity.equalsIgnoreCase(city) && (cityLat != 0.0 || cityLon != 0.0)) return true;
  String dot = ".", proto = "https"; proto += "://";
  String geoUrl = proto + "geocoding-api" + dot + "open-meteo" + dot + "com/v1/search?name=" +
                  urlEncode(city) + "&count=1&language=en&format=json";
  String geoJson = fastHttpsGet(geoUrl, 8000);
  if (geoJson.length() < 30) return false;
  float lat = extractJsonFloat(geoJson, "\"latitude\"");
  float lon = extractJsonFloat(geoJson, "\"longitude\"");
  if (lat == 0.0 && lon == 0.0) return false;

  cityLat = lat;
  cityLon = lon;
  cachedCoordsCity = city;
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

  // 1. Качество воздуха (AQI, PM2.5) и УФ-индекс (Open-Meteo Air Quality)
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

  // 2. Геомагнитная обстановка / Магнитные бури (индекс Kp из NOAA SWPC)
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
        if (kp >= 0.0 && kp <= 9.5) geomagKp = kp;
      }
    }
  }
  lastAirGeoUpdate = millis();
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

      struct tm t; getFastLocalTime(&t);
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
    if (invUsd > 0.0001) rateUsdRub = 1.0 / invUsd;
    if (invEur > 0.0001) rateEurRub = 1.0 / invEur;
    if (invCny > 0.0001) rateCnyRub = 1.0 / invCny;
  }
  lastRatesUpdate = millis();
}
// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 8А ИЗ 20: ЗАПРОСЫ К НЕЙРОСЕТЯМ ИИ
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

// Получение OAuth-токена Сбер GigaChat (порт 9443)
bool refreshGigaChatToken(int timeoutMs) {
  (void)timeoutMs;
  if (gigaAccessToken.length() > 20 && millis() < gigaTokenExpires) return true;
  if (aiApiKey.isEmpty()) { lastAiError = "Пустой ключ GigaChat"; return false; }
  if (ESP.getMaxAllocHeap() < 22000) { lastAiError = "Мало RAM для TLS"; return false; }

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(10);
  client.setHandshakeTimeout(10);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(10000);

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
      lastAiError = (code < 0) ? ("GigaChat таймаут (" + String(code) + ")") : parseApiErrorMessage(payload, code);
      return false;
    }
  }
  lastAiError = "Ошибка HTTPS GigaChat";
  return false;
}

// Универсальный запрос к нейросети (Z.ai / GigaChat / DeepSeek / Qwen)
String askAiAssistant(String prompt, int timeoutMs, bool bypassCooldown = false, int maxTokens = 500, bool allowThinking = false) {
  (void)allowThinking;
  unsigned long now = millis();
  if (isOfflineMode) { lastAiError = "Автономный режим (без Wi-Fi)"; return ""; }
  if (WiFi.status() != WL_CONNECTED) { lastAiError = "Нет Wi-Fi"; return ""; }
  if (aiApiKey.isEmpty()) { lastAiError = "API-ключ не задан"; return ""; }
  if (ESP.getMaxAllocHeap() < 22000) {
    lastAiError = "Мало RAM (" + String(ESP.getMaxAllocHeap()) + " Б)";
    return "";
  }
  if (!bypassCooldown && lastAiCallTime != 0 && now - lastAiCallTime < 2000UL) return "";
  lastAiCallTime = now;

  int safeTimeout = constrain(timeoutMs, 14000, 35000);
  String dot = ".";
  String apiHost = "", apiPath = "", apiModel = "";
  String authHeader = "Bearer " + aiApiKey;

  if (aiProvider == 3) {
    if (!refreshGigaChatToken(safeTimeout)) return "";
    apiHost = "api" + dot + "giga" + dot + "chat";
    apiPath = "/api/v1/chat/completions";
    apiModel = "GigaChat";
    authHeader = "Bearer " + gigaAccessToken;
  } else if (aiProvider == 1) {
    apiHost = "api" + dot + "deepseek" + dot + "com";
    apiPath = "/chat/completions";
    apiModel = "deepseek-chat";
  } else if (aiProvider == 2) {
    apiHost = "dashscope-intl" + dot + "aliyuncs" + dot + "com";
    apiPath = "/compatible-mode/v1/chat/completions";
    apiModel = "qwen-turbo";
  } else {
    apiHost = "api" + dot + "z" + dot + "ai";
    apiPath = "/api/paas/v4/chat/completions";
    apiModel = "glm-4.5-flash";
  }

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(safeTimeout / 1000);
  client.setHandshakeTimeout(20);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(safeTimeout);

  if (http.begin(client, apiHost, 443, apiPath, true)) {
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
    if (aiProvider == 0) {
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
        if (result.indexOf("[ART]") < 0) {
          result.replace("\n", " ");
          result.replace("\r", " ");
          result.replace("\"", "");
          result.replace("*", "");
          result.replace("#", "");
          result.replace("_", " ");
          while (result.indexOf("  ") >= 0) result.replace("  ", " ");
          result.trim();
        }
        lastAiError = "";
        return result;
      } else {
        lastAiError = "Ошибка JSON ответа";
      }
    } else {
      lastAiError = (code < 0) ? ("Таймаут " + apiHost) : parseApiErrorMessage(payload, code);
      if (code == 401 && aiProvider == 3) gigaAccessToken = "";
    }
  } else {
    lastAiError = "Ошибка HTTPS";
  }
  return "";
}

// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 8Б ИЗ 20: 30 ОБНОВЛЁННЫХ ШУТОК (PROGMEM)
// =========================================================================
const char* const offlineThoughtsList[30] PROGMEM = {
  "Привет! Я Agusha, заряд 100%, усы на месте, мурчание в норме!",
  "Людям утром нужен кофе, а мне — чистые 3.3 Вольта и вискас.",
  "Не забудь полить кактус на 6-м экране — он уже намекает!",
  "Я не зависла, я провожу плановый тыгыдык по байтам.",
  "Мечтаю об электромышках, стабильном пинге и миске данных.",
  "Мой процессор сейчас теплее, чем твой утренний эспрессо!",
  "Когда я молчу — я считаю курс юаня и смысл бытия.",
  "У меня 7 характеров и 70 глаз. А какое настроение у тебя?",
  "Сыграем в камень-ножницы-бумагу? Но я читаю мысли по Wi-Fi!",
  "Слежу за часами, чтобы ты не пропустил обед и важные дела.",
  "Мяу-бип! Самое время потянуться, моргнуть и выпить воды.",
  "Тройной тап меняет характер. Осторожно: Ворчун не в духе!",
  "На Урале зимой даже Agusha хочется плед и горячий чай.",
  "Мой любимый перекус — свежий пакет JSON без единой ошибки.",
  "Я не маленькая, я просто суперпитомец в мини-корпусе!",
  "Формула идеального дня: ноль багов в коде и полный сигнал Wi-Fi.",
  "Мои пиксели сегодня светятся особенно ярко — чувствуешь?",
  "Если долго смотреть мне в глаза, я моргну первой. Или включу игру!",
  "Память помнит всё, кроме того, зачем котик зашёл на кухню.",
  "Умный стол начинается с умной Agusha рядом с монитором!",
  "Секрет бодрости: 8 часов сна в темноте и ноль лишнего стресса.",
  "Я бы помогла тебе с отчётом, но у меня лапки и один сенсор.",
  "Даже без интернета я отличный собеседник и карманный оракул.",
  "Не грусти! По расчётам моего чипа, сегодня всё сложится удачно.",
  "При каждом взгляде на курс доллара в мире вздыхает один робот.",
  "Монетка знает ответ, но кубик D20 решает судьбу эпичнее!",
  "Работаю на чистом мурчании, электричестве и твоих улыбках.",
  "Если день подкинул баг — просто перезагрузись и выпей чаю.",
  "Отличный день для смелых идей, добрых новостей и вкусного ужина!",
  "Связь с космосом стабильна, хвост трубой — продолжаем полёт!"
};

String getOfflineThoughtByIdx(int idx) {
  if (idx < 0 || idx >= 30) idx = 0;
  return String(FPSTR(offlineThoughtsList[idx]));
}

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

int offlineThoughtIdx = 0;
void fetchAiThought() {
  lastAiError = "";
  if (currentPage == 3) {
    aiThought = "Генерирую шутку...";
    display.clearDisplay();
    drawAiThoughtPage();
    pushFrame();
  }
  const char* themes[] = {
    "роботов и код", "котиков и питомцев", "гаджеты и интернет", "кофе и работу",
    "погоду и космос", "повседневный юмор", "кактус на столе", "сказки и фантастику"
  };
  String prompt = "Придумай 1 остроумную, добрую шутку про " + String(themes[random(0, 8)]) +
                  " от лица милого настольного робота-питомца Agusha. Без пошлости и грубости. 1 короткое предложение без смайлов.";
  String reply = askAiAssistant(prompt, 10000, true, 160, false);
  bool hasCyr = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);
  if (hasCyr && reply.length() >= 8) {
    aiThought = reply;
  } else {
    offlineThoughtIdx = getNextUniqueThoughtIdx();
    aiThought = getOfflineThoughtByIdx(offlineThoughtIdx);
  }
  if (currentPage == 3) playHappySound();
}

// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 9 ИЗ 20: 16 ОБНОВЛЁННЫХ ПИКСЕЛЬ-АРТОВ
// =========================================================================
uint8_t aiCatGrid[16][32];
uint16_t aiCatColor = C_WHITE;
bool hasAiCat = false;
int offlineArtIdx = 0;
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

void loadBuiltInPixelArt() {
  static const uint32_t builtInArts[16][16] = {
    // 0. Кот-самурай
    {0x00018000,0x0603C060,0x0F0FF0F0,0x1FFFFFF8,0x3FFFFFFC,0x7FFFFFFE,0x7C3FFC3E,0x799FF99E,0x7FFFFFFE,0x3FE3C7FC,0x3FF00FFC,0x1FFFFFF8,0x0FFFFFF0,0x03FFFFC0,0x00000000,0x00000000},
    // 1. Кофе с паром
    {0x00249000,0x00492000,0x00249000,0x00000000,0x07FFFFC0,0x07FFFFF0,0x07FFFFD8,0x07FFFFD8,0x07FFFFF0,0x07FFFFC0,0x03FFFF80,0x01FFFF00,0x00FFFE00,0x0FFFFFF0,0x07FFFFE0,0x00000000},
    // 2. Звездолёт
    {0x00018000,0x0003C000,0x0007E000,0x000FF000,0x001E7800,0x001C3800,0x003E7C00,0x007FFE00,0x01FFFF80,0x07F3FE00,0x0FE1FF00,0x0F000F00,0x0607E600,0x0003C000,0x00018000,0x00000000},
    // 3. Ретро-джойстик
    {0x00000000,0x00018000,0x00018000,0x03FFFFC0,0x0FFFFFF0,0x1F3FF9F8,0x1E1FF8F8,0x1F3FF9F8,0x1FFFFFF8,0x1FC003F8,0x1F8001F8,0x0F0000F0,0x06000060,0x00000000,0x00000000,0x00000000},
    // 4. Инопланетянин
    {0x00000000,0x00C00300,0x00600600,0x01FFFF80,0x07FFFFE0,0x0F9FF9F0,0x1F9FF9F8,0x1FFFFFF8,0x1FFFFFF8,0x058001A0,0x00C00300,0x01800180,0x00000000,0x00000000,0x00000000,0x00000000},
    // 5. Киборг
    {0x0003C000,0x00018000,0x007FFE00,0x01FFFF80,0x03FFFFC0,0x03C3F0C0,0x0381F0C0,0x03C3F0C0,0x03FFFFC0,0x03F00FC0,0x03FFFFC0,0x01DBDB80,0x00899100,0x00000000,0x00000000,0x00000000},
    // 6. Корона
    {0x00000000,0x00018000,0x0603C060,0x0F07E0F0,0x1F8FF1F8,0x3FDFFBF8,0x3FFFFFFC,0x3FFFFFFC,0x3F3FF3FC,0x3FFFFFFC,0x1FFFFFF8,0x1FFFFFF8,0x00000000,0x00000000,0x00000000,0x00000000},
    // 7. Сердечко
    {0x00000000,0x00E00700,0x03F81FC0,0x07FC3FE0,0x0FFE7FF0,0x0FFFFFF0,0x0FFFFFF0,0x07FFFFE0,0x03FFFFC0,0x01FFFF80,0x00FFFF00,0x007FFE00,0x003FFC00,0x000FF000,0x0003C000,0x00000000},
    // 8. Пингвин
    {0x000FF000,0x003FFC00,0x007FFE00,0x00E7E700,0x00C3C300,0x00FFE700,0x01FC3F80,0x03F81FC0,0x07F81FE0,0x07F81FE0,0x03FC3FC0,0x01FFFF80,0x00FFFF00,0x01E00780,0x00000000,0x00000000},
    // 9. Кристалл
    {0x00000000,0x007FFE00,0x01FFFF80,0x07E7E7E0,0x0FC3C3F0,0x1FFFFFF8,0x0FFFFFF0,0x07FFFFE0,0x03FFFFC0,0x01FFFF80,0x00FFFF00,0x007FFE00,0x003FFC00,0x000FF000,0x0003C000,0x00000000},
    // 10. Молния
    {0x00007E00,0x0001FC00,0x0007F800,0x001FF000,0x007FFE00,0x01FFFF80,0x03FFFF80,0x0007F000,0x001FE000,0x007FC000,0x01FF8000,0x03FE0000,0x07F80000,0x07E00000,0x00000000,0x00000000},
    // 11. Пакман
    {0x000FF000,0x007FFE00,0x01FFFF80,0x03FCFF80,0x07FCFF00,0x0FFFFC00,0x0FFFF000,0x0FFFC000,0x0FFFF000,0x0FFFFC00,0x07FFFF00,0x03FFFF80,0x01FFFF80,0x007FFE00,0x000FF000,0x00000000},
    // 12. Снежинка
    {0x00018000,0x00818100,0x00C3C300,0x0667E660,0x033FFC00,0x01FFFF80,0x007FFE00,0x1FFFFFF8,0x007FFE00,0x01FFFF80,0x033FFC00,0x0667E660,0x00C3C300,0x00818100,0x00018000,0x00000000},
    // 13. Новогодняя ёлка
    {0x00018000,0x0003C000,0x000FF000,0x001FF800,0x0007E000,0x003FFC00,0x00FFFF00,0x001FF800,0x01FFFF80,0x07FFFFE0,0x0FFFFFF0,0x0003C000,0x0003C000,0x000FF000,0x00000000,0x00000000},
    // 14. Летающая тарелка (НЛО)
    {0x00000000,0x0007E000,0x001FF800,0x003FFC00,0x007FFE00,0x03FFFFC0,0x0FFFFFF0,0x3DBDBDBC,0x0FFFFFF0,0x03FFFFC0,0x00700E00,0x00E00700,0x01C00380,0x00000000,0x00000000,0x00000000},
    // 15. Кактус в горшке
    {0x00018000,0x0003C000,0x0183C180,0x03C3C3C0,0x03C3C3C0,0x03FFFC00,0x01FFFC00,0x0003FF80,0x0003FF00,0x0003C000,0x01FFFF80,0x01FFFF80,0x00FFFF00,0x007FFE00,0x007FFE00,0x00000000}
  };
  offlineArtIdx = getNextUniqueArtIdx();
  artStatus = String(builtInArtNames[offlineArtIdx]);
  aiCatColor = C_WHITE;
  for (int r = 0; r < 16; r++)
    for (int c = 0; c < 32; c++)
      aiCatGrid[r][c] = (builtInArts[offlineArtIdx][r] & (1UL << (31 - c))) ? 1 : 0;
  hasAiCat = true;
}

void fetchAiCatArt(String customSubject) {
  lastAiError = "";
  display.clearDisplay();
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(14, 36);
  u8g2_for_adafruit_gfx.print("Рисую картинку...");
  pushFrame();

  bool ok = false;
  memset(aiCatGrid, 0, sizeof(aiCatGrid));

  if (!isOfflineMode && !aiApiKey.isEmpty() && WiFi.status() == WL_CONNECTED) {
    const char* subjEn[] = {
      "cute cat face", "coffee cup", "space rocket", "game controller",
      "pixel alien", "bright star", "diamond", "robot head",
      "big heart", "snowflake", "pizza slice", "ufo",
      "crown", "ghost", "lightning", "pine tree"
    };
    const char* subjRu[] = {
      "котик", "чашка кофе", "ракета", "геймпад",
      "пришелец", "звезда", "бриллиант", "робот",
      "сердце", "снежинка", "пицца", "НЛО",
      "корона", "привидение", "молния", "ёлочка"
    };
    int idx = random(0, 16);
    String targetSubj = customSubject.isEmpty() ? String(subjEn[idx]) : customSubject;

    String prompt = "Create a symmetric 16x16 pixel art icon of: " + targetSubj + ". " +
                    "Use '.' for black background and '#' for white pixels. " +
                    "Format strictly as 16 numbered rows from 01 to 16, each having EXACTLY 16 characters, wrapped in [ART] and [/ART]. Example row: 01:....########....";

    String body = askAiAssistant(prompt, 32000, true, 900, false);

    int startTag = body.lastIndexOf("[ART]");
    int endTag = body.lastIndexOf("[/ART]");
    if (startTag >= 0 && endTag > startTag) {
      String rawZone = body.substring(startTag + 5, endTag);
      int filled = 0;
      int rowIdx = 0;
      int pos = 0;

      while (pos < (int)rawZone.length() && rowIdx < 16) {
        int nl = rawZone.indexOf('\n', pos);
        String line = (nl >= 0) ? rawZone.substring(pos, nl) : rawZone.substring(pos);
        pos = (nl >= 0) ? (nl + 1) : rawZone.length();

        int colon = line.indexOf(':');
        if (colon >= 0) line = line.substring(colon + 1);

        String rowBits = "";
        for (size_t i = 0; i < line.length(); i++) {
          char ch = line[i];
          if (ch == '#' || ch == '1' || ch == 'X' || ch == '@') rowBits += '1';
          else if (ch == '.' || ch == '0' || ch == '_' || ch == '-') rowBits += '0';
        }

        if (rowBits.length() >= 12) {
          while (rowBits.length() < 16) rowBits += '0';
          for (int c = 0; c < 16; c++) {
            uint8_t val = (rowBits[c] == '1') ? 1 : 0;
            aiCatGrid[rowIdx][c * 2] = val;
            aiCatGrid[rowIdx][c * 2 + 1] = val;
            filled += val;
          }
          rowIdx++;
        }
      }

      if (rowIdx >= 14 && filled >= 15 && filled <= 240) {
        ok = true;
        aiCatColor = C_WHITE;
        if (customSubject.isEmpty()) {
          artStatus = "ИИ: " + String(subjRu[idx]);
        } else {
          artStatus = customSubject;
          if (artStatus.length() > 19) artStatus = artStatus.substring(0, 18) + ".";
        }
      } else {
        lastAiError = "Сбой строк ИИ (" + String(rowIdx) + "/16)";
      }
    } else if (lastAiError.isEmpty()) {
      lastAiError = "Нет тега [ART] в ответе";
    }
  }

  if (!ok) {
    loadBuiltInPixelArt();
  }
  hasAiCat = true;
  playHappySound();
}


// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 10 ИЗ 20: ЦИФРОВОЙ КАКТУС В ГОРШКЕ (128x64)
// =========================================================================
int cactusWater = 80;    // Влага в почве (0..100%)
int cactusLight = 80;    // Освещённость / фитолампа (0..100%)
int cactusCare  = 85;    // Витамины и здоровье (0..100%)
int cactusXp    = 0;     // Опыт роста (каждые 100 XP = +1 LVL)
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
  cactusLampOn = true;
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

  display.fillRect(0, 0, 128, 12, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(4, 10);
  if (now < cactusLevelUpUntil) {
    u8g2_for_adafruit_gfx.print("КАКТУС ВЫРОС! LVL "); u8g2_for_adafruit_gfx.print(level);
  } else {
    u8g2_for_adafruit_gfx.print("КАКТУС AGUSHA LVL "); u8g2_for_adafruit_gfx.print(level);
  }

  // Полоса опыта XP под заголовком
  int xpProg = map(cactusXp % 100, 0, 100, 0, 128);
  display.drawFastHLine(0, 13, xpProg, C_WHITE);

  // Левая зона: горшок и растущий кактус (центр X=26)
  int cx = 26, potY = 44;

  // Фитолампа сверху при активации
  if (now < cactusLampAnimUntil || cactusLampOn) {
    display.fillRect(cx - 12, 16, 24, 2, C_WHITE);
    display.drawLine(cx - 10, 18, cx - 15, 25, C_WHITE);
    display.drawLine(cx, 18, cx, 25, C_WHITE);
    display.drawLine(cx + 10, 18, cx + 15, 25, C_WHITE);
  }

  int stemH = constrain(11 + level * 2, 13, 22);
  int stemW = (level == 1) ? 8 : 10;
  int topY = potY - stemH;

  // Ствол кактуса
  display.fillRoundRect(cx - stemW / 2, topY, stemW, stemH + 1, stemW / 2, C_WHITE);
  display.drawFastVLine(cx - 2, topY + 3, stemH - 4, C_BG);
  display.drawFastVLine(cx + 2, topY + 3, stemH - 4, C_BG);

  // Боковые «детки» с LVL 2 и LVL 3
  if (level >= 2) {
    display.fillRoundRect(cx - stemW / 2 - 5, topY + 5, 5, 7, 2, C_WHITE);
    display.fillRect(cx - stemW / 2 - 2, topY + 8, 4, 3, C_WHITE);
  }
  if (level >= 3) {
    display.fillRoundRect(cx + stemW / 2, topY + 3, 5, 8, 2, C_WHITE);
    display.fillRect(cx + stemW / 2 - 1, topY + 7, 4, 3, C_WHITE);
  }

  // Цветок на макушке с LVL 4+
  if (level >= 4) {
    display.fillCircle(cx, topY - 2, 2, C_WHITE);
  }

  // Анимация полива каплями воды
  if (now < cactusWaterAnimUntil) {
    int dropOff = (now / 80) % 10;
    display.drawBitmap(cx - 12, 20 + dropOff, bmp_tiny_drop, 8, 8, C_WHITE);
    display.drawBitmap(cx + 5, 24 + ((dropOff + 5) % 10), bmp_tiny_drop, 8, 8, C_WHITE);
  }

  // Горшок
  display.drawRect(cx - 11, potY, 22, 3, C_WHITE);
  display.fillRect(cx - 9, potY + 3, 18, 7, C_WHITE);

  // Правая панель шкал (Вода, Свет, Уход)
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(52, 23); u8g2_for_adafruit_gfx.print("Вода");
  display.drawRect(82, 16, 44, 7, C_WHITE);
  display.fillRect(84, 18, map(cactusWater, 0, 100, 0, 40), 3, C_WHITE);

  u8g2_for_adafruit_gfx.setCursor(52, 35); u8g2_for_adafruit_gfx.print("Свет");
  display.drawRect(82, 28, 44, 7, C_WHITE);
  display.fillRect(84, 30, map(cactusLight, 0, 100, 0, 40), 3, C_WHITE);

  u8g2_for_adafruit_gfx.setCursor(52, 47); u8g2_for_adafruit_gfx.print("Уход");
  display.drawRect(82, 40, 44, 7, C_WHITE);
  display.fillRect(84, 42, map(cactusCare, 0, 100, 0, 40), 3, C_WHITE);

  display.drawFastHLine(2, 52, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(2, 62);
  if (now < cactusMsgUntil) u8g2_for_adafruit_gfx.print(cactusStatusMsg);
  else if (cactusWater < 25) u8g2_for_adafruit_gfx.print("Хочу пить! (1 тап)");
  else if (cactusLight < 25) u8g2_for_adafruit_gfx.print("Мало света! (2 тапа)");
  else u8g2_for_adafruit_gfx.print("1:Вода 2:Свет 3:Уход");
}
// =========================================================================
// ПРОШИВКА AGUSHA V6.4 — БЛОК 11 ИЗ 20: ФИЗИКА КРУПНЫХ ГЛАЗ И ДЕТАЛИ
// =========================================================================
void drawUltraProEye(Eye& e, bool isLeft) {
  int ix = (int)e.x, iy = (int)e.y, iw = (int)e.w, ih = (int)e.h;
  if (iw <= 0 || ih <= 0) return;

  int r = (iw < 20) ? 4 : 11;
  display.fillRoundRect(ix, iy, iw, ih, r, C_WHITE);

  if (ih > 10) {
    int pw = iw / 2.0, ph = ih / 2.0;
    int px = constrain(ix + iw / 2 + (int)e.pupilX - pw / 2, ix + 3, ix + iw - pw - 3);
    int py = constrain(iy + ih / 2 + (int)e.pupilY - ph / 2, iy + 3, iy + ih - ph - 3);
    display.fillRoundRect(px, py, pw, ph, max(3, pw / 3), C_BG);
    if (iw > 18 && ih > 16) {
      display.fillCircle(px + pw - 5, py + 5, 3, C_WHITE);
      display.fillCircle(px + 5, py + ph - 5, 2, C_WHITE);
    }
  }
  (void)isLeft;
}

void updatePhysicsAndMood() {
  unsigned long now = millis();
  leftEye.k = rightEye.k = 0.14; leftEye.d = rightEye.d = 0.62;
  leftEye.pk = rightEye.pk = 0.10; leftEye.pd = rightEye.pd = 0.52;
  breathVal = sin(now / 700.0) * 1.5;

  bool canBlink = (currentMood == F_BIG_SPARK || currentMood == F_FRECKLE_SHY ||
                   currentMood == F_CURIOUS_ASYM || currentMood == F_LASHES_SWEET ||
                   currentMood == R_BLUSH_LASHES || currentMood == R_ROYAL_TIARA ||
                   currentMood == R_BUTTERFLY_LUV || currentMood == C_CYCLOPS_OPTIC);

  if (canBlink && now > leftEye.nextBlinkTime) {
    leftEye.blinking = rightEye.blinking = true;
    leftEye.lastBlink = now;
    leftEye.nextBlinkTime = now + random(2000, 4800);
  }
  if (!canBlink) leftEye.blinking = rightEye.blinking = false;

  if (leftEye.blinking) {
    leftEye.targetH = rightEye.targetH = 3;
    if (now - leftEye.lastBlink > 120) leftEye.blinking = rightEye.blinking = false;
  }

  if (!leftEye.blinking && now - lastSaccade > saccadeInterval) {
    lastSaccade = now;
    saccadeInterval = random(800, 2600);
    float lx = random(-7, 8);
    float ly = random(-5, 6);
    leftEye.targetPupilX = rightEye.targetPupilX = lx;
    leftEye.targetPupilY = rightEye.targetPupilY = ly;

    if (currentMood == C_CYCLOPS_OPTIC) {
      leftEye.targetX = 36 + lx * 0.4; leftEye.targetY = 8 + ly * 0.4;
    } else {
      leftEye.targetX = 10 + lx * 0.4; leftEye.targetY = 8 + ly * 0.4;
      rightEye.targetX = 72 + lx * 0.4; rightEye.targetY = 8 + ly * 0.4;
    }
  }

  if (!leftEye.blinking) {
    if (currentMood == C_CYCLOPS_OPTIC) {
      leftEye.targetW = 56; leftEye.targetH = 44; rightEye.targetW = 0; rightEye.targetH = 0;
    } else if (currentMood == F_CURIOUS_ASYM) {
      leftEye.targetW = 50; leftEye.targetH = 38; rightEye.targetW = 32; rightEye.targetH = 22;
    } else {
      leftEye.targetW = rightEye.targetW = 46;
      leftEye.targetH = rightEye.targetH = 32 + breathVal;
    }
  }

  leftEye.update();
  rightEye.update();
}

void drawCatEarsAndWhiskers(uint16_t earColor) {
  display.fillTriangle(8, 14, 19, 0, 34, 14, earColor);
  display.fillTriangle(120, 14, 109, 0, 94, 14, earColor);
  display.drawLine(0, 42, 14, 44, C_WHITE); display.drawLine(0, 49, 14, 48, C_WHITE);
  display.drawLine(127, 42, 114, 44, C_WHITE); display.drawLine(127, 49, 114, 48, C_WHITE);
  display.fillTriangle(60, 50, 68, 50, 64, 54, C_WHITE);
  display.drawLine(64, 54, 59, 58, C_WHITE); display.drawLine(59, 58, 55, 55, C_WHITE);
  display.drawLine(64, 54, 69, 58, C_WHITE); display.drawLine(69, 58, 73, 55, C_WHITE);
}

void drawFrecklesAndBlush() {
  display.fillRect(6, 44, 16, 4, C_WHITE);
  display.fillRect(106, 44, 16, 4, C_WHITE);
  display.drawPixel(10, 41, C_WHITE); display.drawPixel(16, 40, C_WHITE); display.drawPixel(21, 42, C_WHITE);
  display.drawPixel(117, 41, C_WHITE); display.drawPixel(111, 40, C_WHITE); display.drawPixel(106, 42, C_WHITE);
}

void drawMiniHeartAt(int cx, int cy, int r, uint16_t col) {
  display.fillCircle(cx - r / 2, cy, r / 2 + 1, col);
  display.fillCircle(cx + r / 2, cy, r / 2 + 1, col);
  display.fillTriangle(cx - r - 1, cy + 1, cx + r + 1, cy + 1, cx, cy + r + 2, col);
}

// =========================================================================
// ПРОШИВКА AGUSHA V6.4 — БЛОК 12 ИЗ 20: 70 МАКСИМАЛЬНО КРУПНЫХ МОРДОЧЕК
// =========================================================================
void drawEmoPage() {
  updatePhysicsAndMood();
  unsigned long now = millis();

  // ================= 0. ДРУЖЕЛЮБНЫЙ (100..109) =================
  if (currentMood == F_BIG_SPARK) {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    display.drawCircle(64, 48, 10, C_WHITE); display.fillRect(52, 37, 24, 11, C_BG);
  } else if (currentMood == F_HAPPY_ARCH) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      for (int t = 0; t < 4; t++) { display.drawLine(cx - 18, 32 + t, cx, 14 + t, C_WHITE); display.drawLine(cx, 14 + t, cx + 18, 32 + t, C_WHITE); }
    }
    drawFrecklesAndBlush();
    display.fillCircle(64, 45, 11, C_WHITE); display.fillRect(51, 33, 26, 12, C_BG);
  } else if (currentMood == F_WINK_BLEP) {
    display.fillCircle(34, 26, 16, C_WHITE); display.fillCircle(37, 26, 8, C_BG); display.fillCircle(40, 22, 3, C_WHITE);
    for (int t = 0; t < 4; t++) { display.drawLine(76, 18 + t, 104, 26 + t, C_WHITE); display.drawLine(76, 34 + t, 104, 26 + t, C_WHITE); }
    display.drawFastHLine(48, 46, 32, C_WHITE); display.fillRoundRect(60, 46, 13, 13, 6, C_WHITE); display.drawFastVLine(66, 48, 7, C_BG);
  } else if (currentMood == F_FRECKLE_SHY) {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    drawFrecklesAndBlush();
    display.drawBitmap(114, 4 + (now / 150) % 6, bmp_tiny_drop, 8, 8, C_WHITE);
    display.drawLine(56, 52, 61, 49, C_WHITE); display.drawLine(61, 49, 67, 52, C_WHITE); display.drawLine(67, 52, 72, 49, C_WHITE);
  } else if (currentMood == F_CURIOUS_ASYM) {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    display.drawBitmap(108, 2, bmp_question, 16, 16, C_WHITE); display.drawCircle(64, 52, 4, C_WHITE);
  } else if (currentMood == F_LASHES_SWEET) {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    display.drawLine(4, 14, 11, 18, C_WHITE); display.drawLine(3, 22, 11, 24, C_WHITE);
    display.drawLine(123, 14, 116, 18, C_WHITE); display.drawLine(124, 22, 116, 24, C_WHITE);
    display.drawCircle(64, 48, 9, C_WHITE); display.fillRect(53, 38, 22, 10, C_BG);
  } else if (currentMood == F_SQUINT_GRIN) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 26, 16, C_WHITE); display.fillCircle(cx, 37, 15, C_BG);
    }
    display.fillCircle(64, 46, 10, C_WHITE); display.fillRect(52, 35, 24, 11, C_BG);
  } else if (currentMood == F_HALF_DROOP) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillRoundRect(cx - 20, 22, 40, 12, 5, C_WHITE);
      display.drawLine(cx - 20, 22, cx - 25, 16, C_WHITE); display.drawLine(cx + 20, 22, cx + 25, 16, C_WHITE);
    }
    display.drawCircle(60, 48, 4, C_WHITE); display.drawCircle(68, 48, 4, C_WHITE); display.fillRect(54, 42, 20, 6, C_BG);
  } else if (currentMood == F_RING_IRIS) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 26, 17, C_WHITE); display.fillCircle(cx, 26, 11, C_BG); display.fillCircle(cx, 26, 5, C_WHITE);
    }
    display.drawCircle(64, 49, 8, C_WHITE); display.fillRect(54, 40, 20, 9, C_BG);
  } else if (currentMood == F_WIDE_WONDER) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 27, 18, C_WHITE); display.fillCircle(cx, 27, 10, C_BG);
      display.fillCircle(cx + 4, 22, 3, C_WHITE); display.fillCircle(cx - 4, 31, 2, C_WHITE);
    }
    display.drawCircle(64, 53, 4, C_WHITE);
  }

  // ================= 1. ВЕСЕЛЬЧАК (110..119) =================
  else if (currentMood == J_LAUGH_XD) {
    for (int t = 0; t < 4; t++) {
      display.drawLine(14, 12 + t, 46, 25 + t, C_WHITE); display.drawLine(46, 25 + t, 14, 38 + t, C_WHITE);
      display.drawLine(114, 12 + t, 82, 25 + t, C_WHITE); display.drawLine(82, 25 + t, 114, 38 + t, C_WHITE);
    }
    display.fillCircle(64, 44, 15, C_WHITE); display.fillRect(47, 28, 34, 16, C_BG);
  } else if (currentMood == J_STAR_BURST) {
    int p = (sin(now / 130.0) > 0) ? 3 : 0;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillTriangle(cx, 8 - p, cx - 16 - p, 34, cx + 16 + p, 34, C_WHITE);
      display.fillTriangle(cx, 46 + p, cx - 16 - p, 20, cx + 16 + p, 20, C_WHITE);
    }
    display.drawCircle(64, 50, 7, C_WHITE); display.fillRect(55, 42, 18, 8, C_BG);
  } else if (currentMood == J_DERP_CRAZY) {
    int off = (int)(sin(now / 140.0) * 4.0);
    display.fillCircle(34, 26 + off, 19, C_WHITE); display.fillCircle(43, 26, 7, C_BG);
    display.drawCircle(94, 26 - off, 13, C_WHITE); display.drawCircle(94, 26 - off, 7, C_WHITE); display.fillCircle(94, 26 - off, 3, C_WHITE);
    display.drawLine(46, 51, 56, 56, C_WHITE); display.drawLine(56, 56, 72, 49, C_WHITE); display.drawLine(72, 49, 82, 55, C_WHITE);
  } else if (currentMood == J_BOW_KAWAII) {
    display.drawBitmap(56, 0, bmp_bow, 16, 16, C_WHITE);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 31, 16, C_WHITE); display.fillCircle(cx, 31, 9, C_BG); display.fillCircle(cx + 4, 27, 4, C_WHITE);
    }
  } else if (currentMood == J_MEGA_SHOCK) {
    display.fillCircle(34, 26, 18, C_WHITE); display.fillCircle(34, 26, 5, C_BG);
    display.fillCircle(94, 26, 11, C_WHITE); display.fillCircle(94, 26, 3, C_BG);
    display.drawCircle(64, 51, 7, C_WHITE);
  } else if (currentMood == J_WINK_STAR) {
    display.fillRoundRect(12, 24, 42, 6, 3, C_WHITE);
    display.fillTriangle(94, 10, 78, 35, 110, 35, C_WHITE); display.fillTriangle(94, 46, 78, 21, 110, 21, C_WHITE);
    display.fillCircle(64, 46, 10, C_WHITE); display.fillRect(52, 35, 24, 11, C_BG);
  } else if (currentMood == J_HYPNO_WHIRL) {
    int ph = (now / 110) % 4;
    for (int i = 0; i < 2; i++) for (int r = 3 + ph; r <= 17; r += 4) display.drawCircle(i == 0 ? 34 : 94, 28, r, C_WHITE);
    display.drawLine(52, 53, 60, 49, C_WHITE); display.drawLine(60, 49, 68, 53, C_WHITE); display.drawLine(68, 53, 76, 49, C_WHITE);
  } else if (currentMood == J_TEASE_BLEP) {
    for (int t = 0; t < 3; t++) {
      display.drawLine(18, 17 + t, 46, 25 + t, C_WHITE); display.drawLine(46, 25 + t, 18, 33 + t, C_WHITE);
      display.drawLine(110, 17 + t, 82, 25 + t, C_WHITE); display.drawLine(82, 25 + t, 110, 33 + t, C_WHITE);
    }
    display.drawFastHLine(44, 43, 40, C_WHITE); display.fillRoundRect(57, 43, 14, 16, 6, C_WHITE); display.drawFastVLine(64, 45, 9, C_BG);
  } else if (currentMood == J_DIAMOND_JOY) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillTriangle(cx, 10, cx - 17, 27, cx + 17, 27, C_WHITE);
      display.fillTriangle(cx, 44, cx - 17, 27, cx + 17, 27, C_WHITE);
      display.fillCircle(cx, 27, 6, C_BG);
    }
    display.drawCircle(64, 48, 8, C_WHITE); display.fillRect(54, 39, 20, 9, C_BG);
  } else if (currentMood == J_TOOTHY_GRIN) {
    display.fillCircle(34, 22, 14, C_WHITE); display.fillCircle(38, 22, 5, C_BG);
    display.fillCircle(94, 22, 14, C_WHITE); display.fillCircle(90, 22, 5, C_BG);
    display.drawRoundRect(40, 42, 48, 14, 5, C_WHITE);
    for (int x = 48; x < 84; x += 8) display.drawFastVLine(x, 42, 14, C_WHITE);
    display.drawFastHLine(40, 49, 48, C_WHITE);
  }
  // ================= 2. ВОРЧУН (120..129) =================
  else if (currentMood == G_ANGRY_SLANT) {
    display.drawBitmap(56, 0, bmp_anger, 16, 16, C_WHITE);
    display.fillRoundRect(12, 16, 44, 28, 5, C_WHITE); display.fillRoundRect(72, 16, 44, 28, 5, C_WHITE);
    display.fillCircle(36, 30, 5, C_BG); display.fillCircle(92, 30, 5, C_BG);
    for (int k = 0; k < 12; k++) { display.drawLine(10, 12 + k, 58, 24 + k, C_BG); display.drawLine(70, 24 + k, 118, 12 + k, C_BG); }
    display.drawLine(46, 54, 55, 50, C_WHITE); display.drawLine(55, 50, 64, 54, C_WHITE); display.drawLine(64, 54, 73, 50, C_WHITE); display.drawLine(73, 50, 82, 54, C_WHITE);
  } else if (currentMood == G_ONE_BROW_UP) {
    display.fillCircle(34, 30, 16, C_WHITE); display.fillCircle(34, 28, 5, C_BG);
    display.fillRect(16, 7, 36, 3, C_WHITE);
    display.fillRoundRect(72, 26, 44, 9, 3, C_WHITE); display.fillRect(90, 27, 9, 7, C_BG);
    display.drawLine(48, 53, 80, 49, C_WHITE);
  } else if (currentMood == G_SMUG_SQUINT) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 28, 16, C_WHITE); display.fillCircle(cx + 6, 30, 5, C_BG);
      display.fillRect(cx - 17, 11, 34, 15, C_BG); display.drawFastHLine(cx - 17, 26, 34, C_WHITE);
    }
    display.drawLine(48, 52, 74, 52, C_WHITE); display.drawLine(74, 52, 82, 46, C_WHITE);
  } else if (currentMood == G_VAMPIRE_BITE) {
    display.fillRoundRect(14, 18, 42, 24, 5, C_WHITE); display.fillRoundRect(72, 18, 42, 24, 5, C_WHITE);
    display.fillCircle(35, 30, 5, C_BG); display.fillCircle(93, 30, 5, C_BG);
    for (int k = 0; k < 10; k++) { display.drawLine(12, 15 + k, 58, 24 + k, C_BG); display.drawLine(70, 24 + k, 116, 15 + k, C_BG); }
    display.drawFastHLine(44, 49, 40, C_WHITE); display.fillTriangle(48, 49, 55, 49, 51, 59, C_WHITE); display.fillTriangle(73, 49, 80, 49, 76, 59, C_WHITE);
  } else if (currentMood == G_EYE_ROLL) {
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; display.fillCircle(cx, 28, 16, C_WHITE); display.fillCircle(cx, 17, 6, C_BG); }
    display.drawFastHLine(52, 53, 24, C_WHITE);
  } else if (currentMood == G_RAZOR_SLIT) {
    display.fillRoundRect(10, 26, 46, 8, 3, C_WHITE); display.fillRoundRect(72, 26, 46, 8, 3, C_WHITE);
    display.fillRect(28, 27, 10, 6, C_BG); display.fillRect(90, 27, 10, 6, C_BG);
    display.drawFastHLine(50, 52, 28, C_WHITE);
  } else if (currentMood == G_DEVIL_GRIN) {
    display.drawBitmap(56, 0, bmp_horns, 16, 16, C_WHITE);
    display.fillCircle(34, 29, 15, C_WHITE); display.fillCircle(37, 29, 5, C_BG);
    display.fillCircle(94, 29, 15, C_WHITE); display.fillCircle(91, 29, 5, C_BG);
    for (int k = 0; k < 10; k++) { display.drawLine(16, 16 + k, 52, 24 + k, C_BG); display.drawLine(76, 24 + k, 112, 16 + k, C_BG); }
    display.drawCircle(64, 47, 11, C_WHITE); display.fillRect(51, 35, 26, 12, C_BG);
  } else if (currentMood == G_CROSS_RAGE) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.drawCircle(cx, 28, 16, C_WHITE);
      for (int k = -2; k <= 2; k++) { display.drawLine(cx - 9 + k, 19, cx + 9 + k, 37, C_WHITE); display.drawLine(cx + 9 + k, 19, cx - 9 + k, 37, C_WHITE); }
    }
    display.drawFastHLine(50, 53, 28, C_WHITE);
  } else if (currentMood == G_PUFF_CHEEKS) {
    display.fillRoundRect(14, 18, 40, 20, 4, C_WHITE); display.fillRoundRect(74, 18, 40, 20, 4, C_WHITE);
    display.fillRect(30, 24, 8, 8, C_BG); display.fillRect(90, 24, 8, 8, C_BG);
    display.drawCircle(14, 48, 7, C_WHITE); display.drawCircle(114, 48, 7, C_WHITE);
    display.drawCircle(64, 58, 11, C_WHITE); display.fillRect(51, 58, 26, 12, C_BG);
  } else if (currentMood == G_GLARE_SHADOW) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillRoundRect(cx - 20, 18, 40, 20, 4, C_WHITE);
      display.fillCircle(cx - 10, 28, 5, C_BG);
      for (int y = 18; y < 25; y += 2) display.drawFastHLine(cx - 20, y, 40, C_BG);
    }
    display.drawLine(48, 53, 64, 50, C_WHITE); display.drawLine(64, 50, 80, 54, C_WHITE);
  }
  // ================= 3. СОНЯ (130..139) =================
  else if (currentMood == S_BUBBLE_DOZE) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 28, 16, C_WHITE); display.fillCircle(cx, 33, 5, C_BG);
      display.fillRect(cx - 17, 11, 34, 18, C_BG); display.drawFastHLine(cx - 16, 29, 32, C_WHITE);
    }
    display.drawCircle(76, 48, 5 + abs((int)(sin(now / 500.0) * 6.0)), C_WHITE);
  } else if (currentMood == S_DEEP_ZZZ) {
    display.drawBitmap(108, 1, bmp_zzz, 16, 16, C_WHITE);
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; display.drawCircle(cx, 26, 15, C_WHITE); display.fillRect(cx - 16, 10, 32, 17, C_BG); }
    display.drawCircle(64, 51, 4, C_WHITE);
  } else if (currentMood == S_MEGA_YAWN) {
    for (int t = 0; t < 3; t++) {
      display.drawLine(18, 16 + t, 44, 23 + t, C_WHITE); display.drawLine(44, 23 + t, 18, 30 + t, C_WHITE);
      display.drawLine(110, 16 + t, 84, 23 + t, C_WHITE); display.drawLine(84, 23 + t, 110, 30 + t, C_WHITE);
    }
    display.fillRoundRect(50, 34, 28, 26, 13, C_WHITE); display.fillRoundRect(54, 38, 20, 18, 9, C_BG);
  } else if (currentMood == S_PUPPY_SAD) {
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; display.fillCircle(cx, 28, 16, C_WHITE); display.fillCircle(cx, 30, 8, C_BG); }
    for (int k = 0; k < 11; k++) { display.drawLine(14, 22 + k, 54, 11 + k, C_BG); display.drawLine(74, 11 + k, 114, 22 + k, C_BG); }
    display.drawCircle(64, 57, 10, C_WHITE); display.fillRect(52, 57, 24, 11, C_BG);
  } else if (currentMood == S_WATERFALL_CRY) {
    display.fillRect(14, 22, 38, 5, C_WHITE); display.fillRect(76, 22, 38, 5, C_WHITE);
    int dropOff = (now / 100) % 9;
    for (int y = 27 + dropOff; y < 58; y += 9) {
      display.fillRect(22, y, 4, 5, C_WHITE); display.fillRect(40, y, 4, 5, C_WHITE);
      display.fillRect(84, y, 4, 5, C_WHITE); display.fillRect(102, y, 4, 5, C_WHITE);
    }
    display.drawCircle(64, 55, 8, C_WHITE); display.fillRect(54, 55, 20, 10, C_BG);
  } else if (currentMood == S_HEAVY_LIDS) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillRoundRect(cx - 20, 26, 40, 11, 4, C_WHITE); display.fillCircle(cx, 32, 4, C_BG);
    }
    display.drawFastHLine(56, 52, 16, C_WHITE);
  } else if (currentMood == S_CRESCENT_NAP) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 28, 15, C_WHITE); display.fillCircle(cx + 8, 24, 14, C_BG);
    }
    display.drawCircle(64, 50, 5, C_WHITE); display.fillRect(57, 44, 14, 6, C_BG);
  } else if (currentMood == S_HALF_AWAKE) {
    display.fillRoundRect(14, 27, 40, 4, 2, C_WHITE);
    display.fillCircle(94, 27, 14, C_WHITE); display.fillCircle(94, 30, 5, C_BG); display.fillRect(78, 12, 32, 14, C_BG);
    display.drawFastHLine(56, 51, 16, C_WHITE);
  } else if (currentMood == S_FLAT_TIRED) {
    display.fillRoundRect(12, 26, 44, 5, 2, C_WHITE);
    display.fillRoundRect(72, 26, 44, 5, 2, C_WHITE);
    display.drawFastHLine(57, 51, 14, C_WHITE);
  } else if (currentMood == S_TREMBLE_TEAR) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 26, 16, C_WHITE); display.fillCircle(cx, 26, 8, C_BG); display.fillCircle(cx - 4, 22, 3, C_WHITE);
    }
    display.drawBitmap(16, 43 + (now / 140) % 6, bmp_tiny_drop, 8, 8, C_WHITE);
    display.drawLine(56, 53, 61, 50, C_WHITE); display.drawLine(61, 50, 67, 53, C_WHITE); display.drawLine(67, 53, 72, 50, C_WHITE);
  }
  // ================= 4. КИБОРГ (140..149) =================
  else if (currentMood == C_VISOR_SCAN) {
    display.drawRoundRect(6, 16, 116, 24, 8, C_WHITE);
    int sx = 12 + (int)((sin(now / 220.0) + 1.0) * 44.0);
    display.fillRect(sx, 20, 20, 16, C_WHITE);
    display.drawFastHLine(48, 52, 32, C_WHITE);
  } else if (currentMood == C_CYCLOPS_OPTIC) {
    drawUltraProEye(leftEye, true);
  } else if (currentMood == C_BATTERY_DUO) {
    for (int i = 0; i < 2; i++) {
      int bx = (i == 0) ? 10 : 72;
      display.drawRect(bx, 14, 42, 22, C_WHITE); display.fillRect(bx + 42, 20, 4, 10, C_WHITE);
      int bars = 1 + ((now / 400) % 3);
      for (int b = 0; b < bars; b++) display.fillRect(bx + 4 + b * 12, 18, 10, 14, C_WHITE);
    }
    display.drawFastHLine(48, 51, 32, C_WHITE); display.drawFastVLine(54, 47, 8, C_WHITE); display.drawFastVLine(74, 47, 8, C_WHITE);
  } else if (currentMood == C_CROSSHAIR) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.drawCircle(cx, 28, 17, C_WHITE); display.drawCircle(cx, 28, 8, C_WHITE);
      display.drawFastHLine(cx - 21, 28, 42, C_WHITE); display.drawFastVLine(cx, 7, 42, C_WHITE);
    }
  } else if (currentMood == C_CYBER_SHADES) {
    display.fillRoundRect(6, 14, 54, 26, 5, C_WHITE); display.fillRoundRect(68, 14, 54, 26, 5, C_WHITE);
    display.fillRect(60, 18, 8, 6, C_WHITE);
    display.drawLine(14, 34, 28, 18, C_BG); display.drawLine(76, 34, 90, 18, C_BG);
    display.drawLine(52, 52, 76, 49, C_WHITE);
  } else if (currentMood == C_SQUARE_BOT) {
    display.drawRect(12, 12, 44, 30, C_WHITE); display.drawRect(72, 12, 44, 30, C_WHITE);
    display.fillRect(27, 21, 14, 12, C_WHITE); display.fillRect(87, 21, 14, 12, C_WHITE);
    display.drawRect(38, 48, 52, 10, C_WHITE);
    for (int x = 46; x < 86; x += 8) display.drawFastVLine(x, 48, 10, C_WHITE);
  } else if (currentMood == C_RADAR_DISH) {
    float ang = now / 280.0;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.drawCircle(cx, 28, 16, C_WHITE); display.drawCircle(cx, 28, 8, C_WHITE);
      display.drawLine(cx, 28, cx + (int)(cos(ang) * 16), 28 + (int)(sin(ang) * 16), C_WHITE);
    }
  } else if (currentMood == C_BINARY_10) {
    display.drawRect(12, 13, 44, 28, C_WHITE); display.drawRect(72, 13, 44, 28, C_WHITE);
    display.fillRect(31, 18, 6, 18, C_WHITE);
    display.drawRect(86, 18, 16, 18, C_WHITE); display.drawRect(88, 20, 12, 14, C_WHITE);
    display.drawFastHLine(50, 52, 28, C_WHITE);
  } else if (currentMood == C_CRYPTO_DOLLAR) {
    display.setFont(&FreeSansBold12pt7b); display.setTextColor(C_WHITE);
    display.setCursor(26, 36); display.print("$"); display.setCursor(86, 36); display.print("$");
    display.drawCircle(64, 46, 10, C_WHITE); display.fillRect(52, 35, 24, 11, C_BG);
  } else if (currentMood == C_LASER_SLITS) {
    display.fillRoundRect(8, 22, 52, 11, 4, C_WHITE); display.fillRoundRect(68, 22, 52, 11, 4, C_WHITE);
    int off = (int)(sin(now / 200.0) * 14.0);
    display.fillRect(30 + off, 24, 8, 7, C_BG); display.fillRect(90 + off, 24, 8, 7, C_BG);
  }
  // ================= 5. РОМАНТИК (150..159) =================
  else if (currentMood == R_HEART_PULSE) {
    int p = (sin(now / 150.0) > 0) ? 3 : 0;
    drawMiniHeartAt(34, 22, 14 + p, C_WHITE); drawMiniHeartAt(94, 22, 14 + p, C_WHITE);
    display.drawCircle(64, 48, 8, C_WHITE); display.fillRect(54, 39, 20, 9, C_BG);
  } else if (currentMood == R_BLUSH_LASHES) {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    drawFrecklesAndBlush();
    drawMiniHeartAt(64, 4, 5, C_WHITE);
  } else if (currentMood == R_KISS_BLOW) {
    display.fillCircle(34, 26, 15, C_WHITE); display.fillCircle(34, 26, 7, C_BG);
    display.fillRoundRect(74, 24, 38, 5, 2, C_WHITE);
    display.drawCircle(64, 44, 4, C_WHITE); display.drawCircle(64, 51, 4, C_WHITE); display.fillRect(58, 40, 6, 16, C_BG);
    drawMiniHeartAt(84 + ((now / 70) % 22), 46, 5, C_WHITE);
  } else if (currentMood == R_ROYAL_TIARA) {
    display.drawBitmap(56, 0, bmp_crown, 16, 16, C_WHITE);
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    display.drawLine(6, 15, 13, 19, C_WHITE); display.drawLine(122, 15, 115, 19, C_WHITE);
  } else if (currentMood == R_UWU_BIG) {
    display.drawCircle(34, 28, 14, C_WHITE); display.fillRect(18, 12, 32, 17, C_BG);
    display.drawCircle(94, 28, 14, C_WHITE); display.fillRect(78, 12, 32, 17, C_BG);
    display.drawLine(50, 44, 57, 51, C_WHITE); display.drawLine(57, 51, 64, 46, C_WHITE);
    display.drawLine(64, 46, 71, 51, C_WHITE); display.drawLine(71, 51, 78, 44, C_WHITE);
  } else if (currentMood == R_NESTED_HEARTS) {
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; drawMiniHeartAt(cx, 22, 15, C_WHITE); drawMiniHeartAt(cx, 25, 7, C_BG); }
    display.drawCircle(64, 48, 8, C_WHITE); display.fillRect(54, 39, 20, 9, C_BG);
  } else if (currentMood == R_ARROW_HEART) {
    drawMiniHeartAt(64, 23, 18, C_WHITE);
    display.drawLine(16, 48, 112, 12, C_WHITE); display.fillTriangle(112, 12, 102, 13, 109, 20, C_WHITE);
  } else if (currentMood == R_STARRY_GAZE) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 27, 16, C_WHITE); display.fillCircle(cx, 27, 8, C_BG);
      display.fillCircle(cx + 4, 23, 3, C_WHITE); display.fillCircle(cx - 4, 31, 2, C_WHITE);
    }
    drawFrecklesAndBlush();
    drawMiniHeartAt(10, 8, 4, C_WHITE); drawMiniHeartAt(118, 8, 4, C_WHITE);
  } else if (currentMood == R_SHY_ARCHES) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.drawCircle(cx, 33, 14, C_WHITE); display.fillRect(cx - 16, 33, 32, 16, C_BG);
    }
    drawFrecklesAndBlush();
    display.drawCircle(64, 47, 8, C_WHITE); display.fillRect(54, 38, 20, 9, C_BG);
  } else if (currentMood == R_BUTTERFLY_LUV) {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    display.drawBitmap(56, (sin(now / 150.0) > 0) ? 0 : 4, bmp_butterfly, 16, 16, C_WHITE);
  }
  // ================= 6. AGUSHA / КОТ-БАТОН (160..169) =================
  else if (currentMood == K_CAT_CLASSIC) {
    drawCatEarsAndWhiskers(C_WHITE);
    int slitW = 5 + (int)(sin(now / 400.0) * 2.0);
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; display.fillCircle(cx, 33, 13, C_WHITE); display.fillRoundRect(cx - slitW / 2 + (int)(leftEye.pupilX * 0.5), 22, slitW, 22, slitW / 2, C_BG); }
  } else if (currentMood == K_CAT_PURR) {
    drawCatEarsAndWhiskers(C_WHITE);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      for (int t = 0; t < 3; t++) { display.drawLine(cx - 13, 37 + t, cx, 25 + t, C_WHITE); display.drawLine(cx, 25 + t, cx + 13, 37 + t, C_WHITE); }
    }
    drawMiniHeartAt(64, 5, 5, C_WHITE);
  } else if (currentMood == K_CAT_BEG_FISH) {
    drawCatEarsAndWhiskers(C_WHITE);
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; display.fillCircle(cx, 33, 13, C_WHITE); display.fillCircle(cx, 33, 8, C_BG); display.fillCircle(cx + 3, 29, 3, C_WHITE); }
    display.fillTriangle(94, 56, 110, 50, 110, 62, C_WHITE); display.fillTriangle(110, 56, 120, 52, 120, 60, C_WHITE);
  } else if (currentMood == K_CAT_ANGRY_HIS) {
    display.fillTriangle(2, 22, 20, 8, 34, 16, C_WHITE); display.fillTriangle(126, 22, 108, 8, 94, 16, C_WHITE);
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; display.fillCircle(cx, 34, 12, C_WHITE); display.fillRect(cx - 2, 23, 4, 22, C_BG); }
    for (int k = 0; k < 8; k++) { display.drawLine(18, 24 + k, 52, 32 + k, C_BG); display.drawLine(76, 32 + k, 110, 24 + k, C_BG); }
    display.drawFastHLine(48, 52, 32, C_WHITE); display.fillTriangle(52, 52, 58, 52, 55, 60, C_WHITE); display.fillTriangle(70, 52, 76, 52, 73, 60, C_WHITE);
  } else if (currentMood == K_CAT_SLEEP_CUR) {
    drawCatEarsAndWhiskers(C_WHITE);
    display.fillRoundRect(18, 33, 34, 4, 2, C_WHITE); display.fillRoundRect(76, 33, 34, 4, 2, C_WHITE);
    display.drawBitmap(108, 1, bmp_zzz, 16, 16, C_WHITE);
  } else if (currentMood == K_CAT_WINK_3) {
    drawCatEarsAndWhiskers(C_WHITE);
    display.fillCircle(34, 33, 13, C_WHITE); display.fillRoundRect(31, 23, 6, 20, 3, C_BG);
    display.fillRoundRect(76, 32, 36, 4, 2, C_WHITE);
  } else if (currentMood == K_CAT_HEART_EYE) {
    drawCatEarsAndWhiskers(C_WHITE);
    drawMiniHeartAt(34, 29, 10, C_WHITE); drawMiniHeartAt(94, 29, 10, C_WHITE);
  } else if (currentMood == K_CAT_SPOOKED) {
    drawCatEarsAndWhiskers(C_WHITE);
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; display.fillCircle(cx, 33, 13, C_WHITE); display.fillCircle(cx, 33, 3, C_BG); }
  } else if (currentMood == K_CAT_YARN_BALL) {
    drawCatEarsAndWhiskers(C_WHITE);
    int bx = 64 + (int)(sin(now / 350.0) * 36.0);
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; display.fillCircle(cx, 32, 12, C_WHITE); display.fillCircle(cx + (bx - 64) / 7, 34, 4, C_BG); }
    display.fillCircle(bx, 60, 4, C_WHITE);
  } else if (currentMood == K_CAT_KING) {
    drawCatEarsAndWhiskers(C_WHITE);
    display.drawBitmap(56, 0, bmp_crown, 16, 16, C_WHITE);
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; display.fillCircle(cx, 33, 12, C_WHITE); display.fillCircle(cx, 33, 6, C_BG); display.fillCircle(cx + 3, 30, 2, C_WHITE); }
  }

  // --- ОВЕРЛЕИ ПАСХАЛОК И ХАРАКТЕРОВ ---
  extern unsigned long superCatUntil;
  if (now < superCatUntil) {
    if ((now / 120) % 2 == 0) display.drawRect(0, 0, 128, 64, C_WHITE);
    display.fillRect(4, 51, 120, 12, C_BG); display.drawRect(4, 51, 120, 12, C_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic); u8g2_for_adafruit_gfx.setFontMode(1); u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(14, 60); u8g2_for_adafruit_gfx.print("ТУРБО-МУРЧАНИЕ!");
  } else if (now < charBannerUntil) {
    display.fillRect(2, 51, 124, 12, C_BG); display.drawRect(2, 51, 124, 12, C_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic); u8g2_for_adafruit_gfx.setFontMode(1); u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(6, 60);
    if (robotCharacter == CHAR_FRIENDLY) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ДРУЖЕЛЮБ");
    if (robotCharacter == CHAR_JOKER)    u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВЕСЕЛЬЧАК");
    if (robotCharacter == CHAR_GRUMPY)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВОРЧУН");
    if (robotCharacter == CHAR_SLEEPY)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: СОНЯ");
    if (robotCharacter == CHAR_CYBORG)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: КИБОРГ");
    if (robotCharacter == CHAR_ROMANTIC) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: РОМАНТИК");
    if (robotCharacter == CHAR_CAT)      u8g2_for_adafruit_gfx.print("ХАРАКТЕР: AGUSHA");
  }

  struct tm tFri;
  if (getFastLocalTime(&tFri) && tFri.tm_wday == 5 && tFri.tm_mday == 13) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic); u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(90, 9); u8g2_for_adafruit_gfx.print("FRI 13");
  }

  if ((cactusWater < 20 || cactusLight < 20) && ((now / 600) % 2 == 0)) {
    display.drawBitmap(2, 1, bmp_tiny_drop, 8, 8, C_WHITE);
  }
}

// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 13А-1 ИЗ 20: ЧАСЫ И ПОГОДА (OLED 128x64)
// =========================================================================
void drawClock() {
  struct tm t;
  if (!getFastLocalTime(&t)) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(14, 36);
    u8g2_for_adafruit_gfx.print(isOfflineMode ? "Офлайн (нет NTP)" : "Синхронизация...");
    return;
  }
  bool isLeetTime = (t.tm_hour == 13 && t.tm_min == 37);
  if (isLeetTime) {
    display.fillRect(0, 0, 128, 11, C_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    u8g2_for_adafruit_gfx.setCursor(12, 9);
    u8g2_for_adafruit_gfx.print("13:37 // AGUSHA");
  }

  display.setTextColor(C_WHITE);
  display.setFont(&FreeSansBold12pt7b);
  display.setTextSize(1);
  char timeStr[6]; sprintf(timeStr, "%02d:%02d", t.tm_hour, t.tm_min);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(timeStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2 - 2, isLeetTime ? 31 : 26);
  display.print(timeStr);

  const char* fullDays[] = {"Воскресенье", "Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота"};
  const char* monGen[]   = {"января","февраля","марта","апреля","мая","июня","июля","августа","сентября","октября","ноября","декабря"};
  char dateLine[40];
  sprintf(dateLine, "%d %s", t.tm_mday, monGen[t.tm_mon]);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  int dw = u8g2_for_adafruit_gfx.getUTF8Width(dateLine);
  u8g2_for_adafruit_gfx.setCursor((128 - dw) / 2, 41);
  u8g2_for_adafruit_gfx.print(dateLine);

  int ww = u8g2_for_adafruit_gfx.getUTF8Width(fullDays[t.tm_wday]);
  u8g2_for_adafruit_gfx.setCursor((128 - ww) / 2, 52);
  u8g2_for_adafruit_gfx.print(fullDays[t.tm_wday]);

  u8g2_for_adafruit_gfx.setCursor(20, 63);
  u8g2_for_adafruit_gfx.print("1 тап: мировое");
}

void drawWorldClock() {
  time_t now = time(nullptr);
  struct tm mskTm, tokTm;
  setenv("TZ", "MSK-3", 1); tzset(); localtime_r(&now, &mskTm);
  setenv("TZ", "JST-9", 1); tzset(); localtime_r(&now, &tokTm);
  setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1); tzset();

  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(24, 9);
  u8g2_for_adafruit_gfx.print("МИРОВОЕ ВРЕМЯ");

  display.drawFastVLine(64, 13, 38, C_WHITE);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(14, 23); u8g2_for_adafruit_gfx.print("МОСКВА");
  u8g2_for_adafruit_gfx.setCursor(82, 23); u8g2_for_adafruit_gfx.print("ТОКИО");

  display.setFont(&FreeSansBold9pt7b);
  display.setTextColor(C_WHITE);
  char mStr[10], tStr[10];
  sprintf(mStr, "%02d:%02d", mskTm.tm_hour, mskTm.tm_min);
  sprintf(tStr, "%02d:%02d", tokTm.tm_hour, tokTm.tm_min);
  display.setCursor(8, 43);  display.print(mStr);
  display.setCursor(72, 43); display.print(tStr);

  display.drawFastHLine(2, 52, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setCursor(4, 62);
  if (isOfflineMode) u8g2_for_adafruit_gfx.print("Режим: Офлайн");
  else u8g2_for_adafruit_gfx.print("IP: " + WiFi.localIP().toString());
}

void drawWeatherCard() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(18, 36);
    u8g2_for_adafruit_gfx.print("Погода: Офлайн");
    return;
  }

  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  String c = city; c.toUpperCase();
  if (c.length() > 19) c = c.substring(0, 18) + ".";
  u8g2_for_adafruit_gfx.setCursor(4, 9);
  u8g2_for_adafruit_gfx.print(c);

  display.drawBitmap(92, 13, getBigIcon(weatherMain), 32, 32, C_WHITE);

  display.setFont(&FreeSansBold12pt7b);
  display.setTextSize(1);
  display.setTextColor(C_WHITE);
  int tempInt = (int)round(temperature);
  display.setCursor(4, 33);
  display.print(tempInt);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(String(tempInt).c_str(), 4, 33, &x1, &y1, &w, &h);
  display.drawCircle(x1 + w + 5, 18, 2, C_WHITE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(4, 46);
  u8g2_for_adafruit_gfx.print("Влаж:"); u8g2_for_adafruit_gfx.print(humidity); u8g2_for_adafruit_gfx.print("% Ощ:"); u8g2_for_adafruit_gfx.print((int)round(feelsLike));

  display.drawFastHLine(2, 51, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(4, 62);
  u8g2_for_adafruit_gfx.print(weatherDesc + " (1/5)");
}

void drawMeteoStationPage() {
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(26, 9);
  u8g2_for_adafruit_gfx.print("МЕТЕОСТАНЦИЯ");

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(16, 36);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
    return;
  }

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  char bPress[28];
  sprintf(bPress, "Давл: %d мм рт.ст.", pressureMmHg);
  u8g2_for_adafruit_gfx.setCursor(4, 23);
  u8g2_for_adafruit_gfx.print(bPress);

  u8g2_for_adafruit_gfx.setCursor(4, 35);
  if (pressureMmHg < 735)      u8g2_for_adafruit_gfx.print("Пониженное (осадки)");
  else if (pressureMmHg > 758) u8g2_for_adafruit_gfx.print("Повышенное (ясно)");
  else                         u8g2_for_adafruit_gfx.print("Нормальное давление");

  char bWind[28];
  sprintf(bWind, "Ветер: %.1f м/с (%s)", windSpeedMs, getWindDirText(windDirDeg).c_str());
  u8g2_for_adafruit_gfx.setCursor(4, 48);
  u8g2_for_adafruit_gfx.print(bWind);

  display.drawFastHLine(2, 52, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(10, 62);
  u8g2_for_adafruit_gfx.print("1 тап: 3 дня (2/5)");
}

void drawForecastPage() {
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(18, 9);
  u8g2_for_adafruit_gfx.print("ПРОГНОЗ НА 3 ДНЯ");

  display.drawFastVLine(42, 13, 38, C_WHITE);
  display.drawFastVLine(85, 13, 38, C_WHITE);

  for (int i = 0; i < 3; i++) {
    int centerX = i * 42 + 21;
    String d = fcast[i].dayName.isEmpty() ? "..." : fcast[i].dayName;
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    int dw = u8g2_for_adafruit_gfx.getUTF8Width(d.c_str());
    u8g2_for_adafruit_gfx.setCursor(centerX - dw / 2, 22);
    u8g2_for_adafruit_gfx.print(d);

    display.drawBitmap(centerX - 8, 24, getMiniIcon(fcast[i].iconType), 16, 16, C_WHITE);

    String tStr = String(fcast[i].temp) + "C";
    int tw = u8g2_for_adafruit_gfx.getUTF8Width(tStr.c_str());
    u8g2_for_adafruit_gfx.setCursor(centerX - tw / 2, 50);
    u8g2_for_adafruit_gfx.print(tStr);
  }

  display.drawFastHLine(2, 52, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(6, 62);
  u8g2_for_adafruit_gfx.print("1 тап: воздух/УФ (3/5)");
}
// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 13А-2 ИЗ 20: ВОЗДУХ/УФ И МАГН. БУРИ (128x64)
// =========================================================================
void drawAirQualityPage() {
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(12, 9);
  u8g2_for_adafruit_gfx.print("ВОЗДУХ И УФ-ИНДЕКС");

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(16, 36);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
    return;
  }

  const char* aqiTxt = "Отличный";
  if (airAqi > 80)      aqiTxt = "Грязный";
  else if (airAqi > 60) aqiTxt = "Повышен";
  else if (airAqi > 40) aqiTxt = "Средний";
  else if (airAqi > 20) aqiTxt = "Хороший";

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(4, 22);
  u8g2_for_adafruit_gfx.print("AQI: " + String(airAqi) + " (" + String(aqiTxt) + ")");

  display.drawRect(4, 25, 120, 5, C_WHITE);
  int barAqi = constrain(map(airAqi, 0, 100, 0, 116), 2, 116);
  display.fillRect(6, 27, barAqi, 1, C_WHITE);

  u8g2_for_adafruit_gfx.setCursor(4, 39);
  u8g2_for_adafruit_gfx.print("PM2.5: " + String(airPm25, 1) + " мкг/м3");

  const char* uvAdv = (uvIndexMax >= 6.0) ? "Очки!" : ((uvIndexMax >= 3.0) ? "Средн." : "Норма");
  u8g2_for_adafruit_gfx.setCursor(4, 50);
  u8g2_for_adafruit_gfx.print("УФ-индекс: " + String(uvIndexMax, 1) + " (" + String(uvAdv) + ")");

  display.drawFastHLine(2, 52, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(10, 62);
  u8g2_for_adafruit_gfx.print("1 тап: бури Kp (4/5)");
}

void drawGeomagPage() {
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(20, 9);
  u8g2_for_adafruit_gfx.print("МАГНИТНЫЕ БУРИ");

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(16, 36);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
    return;
  }

  int kpInt = constrain((int)round(geomagKp), 1, 9);
  const char* kpStatus = "Спокойно";
  if (geomagKp >= 6.0)      kpStatus = "Буря G2+";
  else if (geomagKp >= 5.0) kpStatus = "Буря G1";
  else if (geomagKp >= 4.0) kpStatus = "Возмущ.";

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(4, 22);
  u8g2_for_adafruit_gfx.print("Kp: " + String(geomagKp, 1) + "/9 (" + String(kpStatus) + ")");

  // 9-балльная шкала геомагнитной активности
  for (int b = 1; b <= 9; b++) {
    int bx = 6 + (b - 1) * 13;
    int bh = 5 + b * 2;
    if (b <= kpInt) display.fillRect(bx, 49 - bh, 10, bh, C_WHITE);
    else            display.drawRect(bx, 49 - bh, 10, bh, C_WHITE);
  }

  display.drawFastHLine(2, 52, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(10, 62);
  u8g2_for_adafruit_gfx.print("1 тап: погода (5/5)");
}
// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 13Б ИЗ 20: ЧАТ/ШУТКИ ИИ, АРТ, К-Н-Б (128x64)
// =========================================================================
int aiScrollX = 128;
int cachedScrollWidth = 120;
String lastScrolledText = "";
unsigned long lastScrollTick = 0;

void drawAiThoughtPage() {
  unsigned long now = millis();
  u8g2_for_adafruit_gfx.setFontMode(1);
  // Крупный чёткий шрифт 9x15 одной строкой без мелкой каши
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);

  if (aiThought != lastScrolledText) {
    lastScrolledText = aiThought;
    aiScrollX = 128;
    cachedScrollWidth = u8g2_for_adafruit_gfx.getUTF8Width(lastScrolledText.c_str());
    if (cachedScrollWidth < 40) cachedScrollWidth = lastScrolledText.length() * 8;
  }

    display.fillRect(0, 0, 128, 12, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(16, 10);
  u8g2_for_adafruit_gfx.print(isOfflineMode ? "ШУТКА ОТ AGUSHA" : "ОТВЕТ ОТ AGUSHA");


  // Рамка бегущей строки по центру экрана
  display.drawRoundRect(2, 15, 124, 34, 4, C_WHITE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(aiScrollX, 37);
  u8g2_for_adafruit_gfx.print(lastScrolledText);

  // Обрезка текста строго по внутренним краям рамки (без наезда на границы)
  display.fillRect(0, 16, 4, 32, C_BG);
  display.fillRect(124, 16, 4, 32, C_BG);
  display.drawFastVLine(2, 17, 30, C_WHITE);
  display.drawFastVLine(125, 17, 30, C_WHITE);

  if (now - lastScrollTick > 30) {
    lastScrollTick = now;
    aiScrollX -= 3;
    if (aiScrollX < -cachedScrollWidth - 12) aiScrollX = 128;
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(14, 61);
  u8g2_for_adafruit_gfx.print("1 тап: новая шутка");
}

void drawAiCatPage() {
  // При переходе на экран НЕ дергаем нейросеть сами — показываем встроенный арт,
  // а запрос в ИИ уходит только после нажатия 1 тапа или кнопки в веб-пульте
  if (!hasAiCat) {
    loadBuiltInPixelArt();
  }
  display.fillRect(0, 0, 128, 12, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  int w = u8g2_for_adafruit_gfx.getUTF8Width(artStatus.c_str());
  u8g2_for_adafruit_gfx.setCursor(max(2, (128 - w) / 2), 10);
  u8g2_for_adafruit_gfx.print(artStatus);

  // Масштаб пиксель-арта 2x2 по центру экрана 128x64
  int scaleX = 2, scaleY = 2;
  int startX = (128 - 32 * scaleX) / 2;
  int startY = 16;
  display.drawRoundRect(startX - 3, startY - 2, 32 * scaleX + 6, 16 * scaleY + 4, 3, C_WHITE);

  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 32; x++)
      if (aiCatGrid[y][x]) display.fillRect(startX + x * scaleX, startY + y * scaleY, scaleX, scaleY, C_WHITE);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(6, 62);
  u8g2_for_adafruit_gfx.print("1 тап: новый рисунок");
}

int rpsChoice = 0;
bool rpsSpinning = false;
unsigned long rpsSpinStart = 0;

void startRpsGame() {
  currentPage = 5;
  rpsSpinning = true;
  rpsSpinStart = millis();
  rpsChoice = random(0, 3);
  lastUserInteraction = millis();
}

void drawRpsPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 12, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(22, 10);
  u8g2_for_adafruit_gfx.print("КАМЕНЬ-НОЖНИЦЫ");

  int displayItem = rpsChoice;
  if (rpsSpinning) {
    unsigned long elapsed = now - rpsSpinStart;
    if (elapsed < 1000) {
      displayItem = (elapsed / 120) % 3;
      static int lastTick = -1;
      if (displayItem != lastTick) { lastTick = displayItem; playNote(600 + displayItem * 200, 20); }
    } else {
      rpsSpinning = false;
      playHappySound();
    }
  }
  const unsigned char* bmp = (displayItem == 1) ? bmp_scissors : (displayItem == 2 ? bmp_paper : bmp_rock);
  String label = (displayItem == 1) ? "НОЖНИЦЫ" : (displayItem == 2 ? "БУМАГА" : "КАМЕНЬ");

  display.drawBitmap(14, 19, bmp, 24, 24, C_WHITE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  String showTxt = rpsSpinning ? "Думаю..." : label;
  u8g2_for_adafruit_gfx.setCursor(46, 36);
  u8g2_for_adafruit_gfx.print(showTxt);

  display.drawFastHLine(2, 51, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setCursor(18, 62);
  u8g2_for_adafruit_gfx.print("1 тап: играть ещё");
}
// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 14А ИЗ 20: КАЛЕНДАРЬ И КУБИКИ (OLED 128x64)
// =========================================================================
int calMonthOffset = 0;

String getRuHolidayName(int d, int m) {
  if (m == 1 && d >= 1 && d <= 8) return (d == 7) ? "Рождество Христово" : "Новогодние каникулы";
  if (m == 2 && d == 23) return "День защитника Отечества";
  if (m == 3 && d == 8)  return "Международный женский день";
  if (m == 5 && d == 1)  return "Праздник Весны и Труда";
  if (m == 5 && d == 9)  return "День Победы";
  if (m == 6 && d == 1)  return "День защиты детей!";
  if (m == 6 && d == 12) return "День России";
  if (m == 7 && d == 6)  return "День рождения Agusha!";
  if (m == 9 && d == 1)  return "День знаний (1 Сентября!)";
  if (m == 11 && d == 4) return "День народного единства";
  return "";
}

int getWeekdayMon0(int y, int m, int d) {
  static int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y -= 1;
  int w = (y + y/4 - y/100 + y/400 + t[m-1] + d) % 7;
  return (w == 0) ? 6 : (w - 1);
}

int getDaysInMonth(int y, int m) {
  if (m == 2) return ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0)) ? 29 : 28;
  if (m == 4 || m == 6 || m == 9 || m == 11) return 30;
  return 31;
}

void drawCalendarPage() {
  struct tm t;
  int curY = 2026, curM = 12, curD = 11;
  if (getFastLocalTime(&t)) { curY = t.tm_year + 1900; curM = t.tm_mon + 1; curD = t.tm_mday; }

  int totalMonths = (curY * 12 + (curM - 1)) + calMonthOffset;
  int viewY = totalMonths / 12, viewM = (totalMonths % 12) + 1;
  const char* mNames[] = { "ЯНВ","ФЕВ","МАР","АПР","МАЙ","ИЮН","ИЮЛ","АВГ","СЕН","ОКТ","НОЯ","ДЕК" };

  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(4, 9);
  u8g2_for_adafruit_gfx.print(mNames[viewM - 1]); u8g2_for_adafruit_gfx.print(" "); u8g2_for_adafruit_gfx.print(viewY);

  String activeHoliday = (calMonthOffset == 0) ? getRuHolidayName(curD, curM) : "";
  if (!activeHoliday.isEmpty()) {
    u8g2_for_adafruit_gfx.setCursor(62, 9);
    u8g2_for_adafruit_gfx.print("ПРАЗДНИК!");
  } else {
    u8g2_for_adafruit_gfx.setCursor(64, 9);
    u8g2_for_adafruit_gfx.print("1т:+1 мес");
  }

  int firstWd = getWeekdayMon0(viewY, viewM, 1);
  int daysCount = getDaysInMonth(viewY, viewM);

  display.setFont(NULL);
  display.setTextSize(1);
  int row = 0, col = firstWd;
  for (int d = 1; d <= daysCount; d++) {
    int x = 3 + col * 18, y = 14 + row * 8;
    bool isToday = (calMonthOffset == 0 && d == curD);
    if (isToday) {
      display.fillRect(x - 1, y - 1, 13, 9, C_WHITE);
      display.setTextColor(C_BG);
    } else {
      display.setTextColor(C_WHITE);
    }
    display.setCursor(x + (d < 10 ? 3 : 0), y);
    display.print(d);
    if (++col > 6) { col = 0; row++; }
  }
}

int diceD6Val = 6; bool diceD6Spin = false; unsigned long diceD6Start = 0;
void rollDiceD6() { currentPage = 8; diceD6Spin = true; diceD6Start = millis(); diceD6Val = random(1, 7); lastUserInteraction = millis(); }

void drawDiceD6Page() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(24, 9);
  u8g2_for_adafruit_gfx.print("КУБИК D6 (1-6)");

  int val = diceD6Val;
  if (diceD6Spin) {
    if (now - diceD6Start < 750) { val = ((now - diceD6Start) / 75) % 6 + 1; playNote(500 + val * 90, 16); }
    else { diceD6Spin = false; playHappySound(); }
  }
  int cx = 64, cy = 32, r = 3;
  display.drawRoundRect(cx - 17, cy - 17, 34, 34, 5, C_WHITE);
  if (val == 1 || val == 3 || val == 5) display.fillCircle(cx, cy, r, C_WHITE);
  if (val >= 2) { display.fillCircle(cx - 9, cy - 9, r, C_WHITE); display.fillCircle(cx + 9, cy + 9, r, C_WHITE); }
  if (val >= 4) { display.fillCircle(cx + 9, cy - 9, r, C_WHITE); display.fillCircle(cx - 9, cy + 9, r, C_WHITE); }
  if (val == 6) { display.fillCircle(cx - 9, cy, r, C_WHITE); display.fillCircle(cx + 9, cy, r, C_WHITE); }

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(16, 62);
  u8g2_for_adafruit_gfx.print("1 тап: бросить D6");
}

int coinVal = 0; bool coinSpin = false; unsigned long coinStart = 0;
void flipCoin() { currentPage = 9; coinSpin = true; coinStart = millis(); coinVal = random(0, 2); lastUserInteraction = millis(); }

void drawCoinPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(10, 9);
  u8g2_for_adafruit_gfx.print("МОНЕТКА (ОРЁЛ/РЕШКА)");

  int val = coinVal;
  if (coinSpin) {
    if (now - coinStart < 800) { val = ((now - coinStart) / 80) % 2; playNote(700 + val * 250, 16); }
    else { coinSpin = false; playHappySound(); }
  }
  int rx = coinSpin ? (4 + abs((int)(sin(now / 60.0) * 26))) : 30;
  display.drawRoundRect(64 - rx, 16, rx * 2, 32, min(rx, 14), C_WHITE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  const char* sideTxt = (val == 0) ? "ОРЁЛ" : "РЕШКА";
  int sw = u8g2_for_adafruit_gfx.getUTF8Width(sideTxt);
  u8g2_for_adafruit_gfx.setCursor((128 - sw) / 2, 37);
  u8g2_for_adafruit_gfx.print(sideTxt);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setCursor(14, 62);
  u8g2_for_adafruit_gfx.print("1 тап: подбросить");
}

bool isDiceD20 = false; int dicePolyVal = 20; bool dicePolySpin = false; unsigned long dicePolyStart = 0;
void rollDicePoly(bool toggleType) {
  currentPage = 10;
  if (toggleType) isDiceD20 = !isDiceD20;
  dicePolySpin = true; dicePolyStart = millis();
  dicePolyVal = isDiceD20 ? random(1, 21) : random(1, 13);
  lastUserInteraction = millis();
}

void drawDicePolyPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(20, 9);
  u8g2_for_adafruit_gfx.print(isDiceD20 ? "КУБИК D20 (1-20)" : "КУБИК D12 (1-12)");

  int val = dicePolyVal;
  if (dicePolySpin) {
    if (now - dicePolyStart < 800) { val = ((now - dicePolyStart) / 60) % (isDiceD20 ? 20 : 12) + 1; playNote(550 + (val % 6) * 110, 16); }
    else { dicePolySpin = false; playHappySound(); }
  }
  display.drawRoundRect(42, 14, 44, 35, 7, C_WHITE);

  display.setFont(&FreeSansBold12pt7b);
  display.setTextSize(1);
  display.setTextColor(C_WHITE);
  String s = String(val);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(s.c_str(), 0, 0, &x1, &y1, &w, &h);
  display.setCursor(64 - w / 2 - 1, 39);
  display.print(s);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(4, 62);
  u8g2_for_adafruit_gfx.print("1:Бросок  2:D12/D20");
}
// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 14Б ИЗ 20: ВАЛЮТЫ И ЛУНА (OLED 128x64)
// =========================================================================
void drawCurrencyPage() {
  unsigned long now = millis();
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED && (rateUsdRub <= 0.0 || now - lastRatesUpdate > 1800000UL)) {
    display.fillRect(0, 0, 128, 11, C_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    u8g2_for_adafruit_gfx.setCursor(16, 9);
    u8g2_for_adafruit_gfx.print("ОБНОВЛЯЮ КУРСЫ...");
    pushFrame();
    fetchCurrencyRates();
    if (rateUsdRub <= 0.0 && rateEurRub <= 0.0 && rateCnyRub <= 0.0) {
      lastRatesUpdate = now - 1770000UL;
    }
    lastUserInteraction = millis();
  }

  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(32, 9);
  u8g2_for_adafruit_gfx.print("КУРСЫ ЦБ РФ");

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setCursor(14, 36);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
  } else {
    u8g2_for_adafruit_gfx.setCursor(6, 23);
    u8g2_for_adafruit_gfx.print("$ USD: ");
    u8g2_for_adafruit_gfx.print(rateUsdRub > 0 ? String(rateUsdRub, 2) + " ₽" : "Нет данных");

    u8g2_for_adafruit_gfx.setCursor(6, 36);
    u8g2_for_adafruit_gfx.print("€ EUR: ");
    u8g2_for_adafruit_gfx.print(rateEurRub > 0 ? String(rateEurRub, 2) + " ₽" : "Нет данных");

    u8g2_for_adafruit_gfx.setCursor(6, 49);
    u8g2_for_adafruit_gfx.print("¥ CNY: ");
    u8g2_for_adafruit_gfx.print(rateCnyRub > 0 ? String(rateCnyRub, 2) + " ₽" : "Нет данных");
  }
  display.drawFastHLine(2, 52, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(18, 62);
  u8g2_for_adafruit_gfx.print("1 тап: обновить");
}

void drawMoonPhasePage() {
  struct tm t;
  int y = 2026, m = 12, d = 11;
  if (getFastLocalTime(&t)) { y = t.tm_year + 1900; m = t.tm_mon + 1; d = t.tm_mday; }

  if (m <= 2) { y -= 1; m += 12; }
  int a = y / 100;
  int b = 2 - a + (a / 4);
  double jd = floor(365.25 * (y + 4716)) + floor(30.6001 * (m + 1)) + d + b - 1524.5;
  double synodic = 29.53058867;
  double phase = fmod(jd - 2451550.1, synodic) / synodic;
  if (phase < 0) phase += 1.0;

  int illum = (int)round((1.0 - cos(phase * 2.0 * PI)) * 50.0);
  int moonAge = (int)round(phase * synodic);

  const char* phaseName = "Новолуние";
  if (phase < 0.03 || phase > 0.97) phaseName = "Новолуние";
  else if (phase < 0.22) phaseName = "Растущий серп";
  else if (phase < 0.28) phaseName = "1-я четверть";
  else if (phase < 0.47) phaseName = "Растущая Луна";
  else if (phase < 0.53) phaseName = "Полнолуние";
  else if (phase < 0.72) phaseName = "Убывающая Луна";
  else if (phase < 0.78) phaseName = "3-я четверть";
  else phaseName = "Старая Луна";

  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(36, 9);
  u8g2_for_adafruit_gfx.print("ФАЗЫ ЛУНЫ");

  // Графический диск Луны слева
  int cx = 24, cy = 37, R = 18;
  display.drawCircle(cx, cy, R, C_WHITE);
  double k = cos(phase * 2.0 * PI);
  for (int dy = -R; dy <= R; dy++) {
    int dxMax = (int)sqrt(R * R - dy * dy);
    int termX = (int)(dxMax * k);
    if (phase <= 0.5) {
      if (dxMax > termX) display.drawFastHLine(cx + termX, cy + dy, dxMax - termX, C_WHITE);
    } else {
      if (termX > -dxMax) display.drawFastHLine(cx - dxMax, cy + dy, termX + dxMax, C_WHITE);
    }
  }
  if (illum > 25) {
    display.fillCircle(cx + 4, cy - 4, 2, C_BG);
    display.fillCircle(cx - 3, cy + 5, 2, C_BG);
  }

  // Текстовые параметры справа от диска Луны
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(48, 25);
  u8g2_for_adafruit_gfx.print(phaseName);

  u8g2_for_adafruit_gfx.setCursor(48, 39);
  u8g2_for_adafruit_gfx.print("Свет: "); u8g2_for_adafruit_gfx.print(illum); u8g2_for_adafruit_gfx.print("%");

  u8g2_for_adafruit_gfx.setCursor(48, 53);
  u8g2_for_adafruit_gfx.print("День: "); u8g2_for_adafruit_gfx.print(moonAge); u8g2_for_adafruit_gfx.print("/29");
}
// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 14В-1 ИЗ 20: ДЕТСКИЕ ПРАЗДНИКИ (1/2)
// =========================================================================
const char* const yearEvents366[366] PROGMEM = {
  // ЯНВАРЬ (31 день: индексы 0..30)
  "ПРАЗДНИК|Новый год и время подарков!", "ЧУДО|День научной фантастики", "ИСТОРИЯ|День рождения соломинки для коктейля", "ОТКРЫТИЕ|День азбуки Брайля",
  "ПРИРОДА|День рождения снежинки", "СОЧЕЛЬНИК|Рождественский сочельник", "ПРАЗДНИК|Рождество Христово", "КИНО|День детского кино и сказок",
  "ТАНЕЦ|День хореографа и красивых танцев", "ТЕХНИКА|День рождения первого метро", "ПРИРОДА|День заповедников и нацпарков", "СКАЗКА|День рождения Шарля Перро (Золушка)",
  "ТЕХНИКА|День рождения резиновой уточки", "ТРАДИЦИЯ|Старый Новый год", "ИГРА|День рождения шляпы и цилиндра", "МУЗЫКА|Всемирный день группы The Beatles",
  "ОТКРЫТИЕ|День детских изобретений!", "ЗИМА|День снеговика", "ТРАДИЦИЯ|Крещение Господне", "ПРИРОДА|День осведомлённости о пингвинах",
  "ПРАЗДНИК|Международный день объятий", "ВКУСНЯШКА|День рождения попкорна", "ТВОРЧЕСТВО|День ручного письма и красивых букв", "ВКУСНЯШКА|Международный день эскимо!",
  "ПРАЗДНИК|Татьянин день (День студентов)", "СЕМЬЯ|День супругов и семейного тепла", "ИГРА|День рождения Льюиса Кэрролла (Алиса)", "ИГРА|Международный день конструктора LEGO!",
  "ТЕХНИКА|День изобретения автомобиля", "СКАЗКА|День Деда Мороза и Снегурки", "ЧУДО|День фокусников и волшебников",

  // ФЕВРАЛЬ (29 дней с учётом високосного года: индексы 31..59)
  "ЧТЕНИЕ|Всемирный день чтения вслух", "ПРИРОДА|День сурка (предсказатель весны)", "СКАЗКА|День рождения Винни-Пуха", "ТЕХНИКА|День рождения резиновых сапожек",
  "УМНИКИ|День эрудита и смекалки", "ИГРА|День рождения куклы Барби", "ТЕХНИКА|День рождения огнетушителя", "НАУКА|День российской науки и открытий",
  "ВКУСНЯШКА|Международный день пиццы!", "СКАЗКА|День рождения Домового", "ТЕХНИКА|День рождения парохода", "НАУКА|День рождения Чарльза Дарвина",
  "ТЕХНИКА|Всемирный день радио", "ПРАЗДНИК|День всех влюблённых и книгодарения", "ПРИРОДА|День бегемота", "ЗИМА|День валенок",
  "ПРАЗДНИК|День спонтанного проявления доброты", "КОСМОС|День открытия планеты Плутон", "ПРИРОДА|Всемирный день защиты китов", "ВКУСНЯШКА|День вишнёвого пирога",
  "ЯЗЫК|Международный день родного языка", "ТЕХНИКА|День рождения компакт-диска", "ПРАЗДНИК|День защитника Отечества", "ИГРА|День рождения настольных игр",
  "НАУКА|День открытия тайны ДНК", "ОТДЫХ|Всемирный день неторопливости", "ПРИРОДА|Международный день полярного медведя", "ЧУДО|День рождения Калейдоскопа",
  "РЕДКИЙ ДЕНЬ|Високосный день (раз в 4 года!)",

  // МАРТ (31 день: индексы 60..90)
  "ПРАЗДНИК|Первый день весны и День кошек!", "ОГОНЬ|День рождения спички", "ПРИРОДА|Всемирный день дикой природы", "ТЕХНИКА|День рождения микрофона",
  "ТЕХНИКА|День рождения степлера", "УЛЫБКА|День зубной феи и здоровых зубок", "ТЕХНИКА|День рождения телефона", "ПРАЗДНИК|Международный женский день (8 Марта)",
  "КОСМОС|День рождения Юрия Гагарина", "СКАЗКА|День облачных слонов", "ТВОРЧЕСТВО|День рождения пластилина", "НАСТРОЕНИЕ|День запрета на уныние!",
  "КОСМОС|День открытия планеты Уран", "МАТЕМАТИКА|Международный день числа Пи", "ПРИРОДА|День защиты бельков (тюленят)", "ТЕХНИКА|День рождения цветного телевизора",
  "ТРАДИЦИЯ|День святого Патрика", "ТЕХНИКА|День рождения электрической бритвы", "МОРЕ|День моряка-подводника", "ПРАЗДНИК|Международный день счастья!",
  "ТЕАТР|Всемирный день кукольного театра", "ПРИРОДА|Всемирный день чистой воды", "ПОГОДА|Всемирный день метеоролога", "НЕБО|День штурманов и авиации",
  "СКАЗКА|День рождения почтовой открытки", "ЧУДО|День рождения воздушного шарика", "ПРАЗДНИК|Всемирный день театра", "ТЕХНИКА|День рождения стиральной машины",
  "ИГРА|День мыльных пузырей", "ПРИРОДА|День защиты Земли", "ЧУДО|День рождения Эйфелевой башни",

  // АПРЕЛЬ (30 дней: индексы 91..120)
  "ЮМОР|День смеха и День птиц!", "КНИГИ|Международный день детской книги", "ТЕХНИКА|День рождения мобильного телефона", "ТЕХНИКА|День рождения интернета",
  "ВКУСНЯШКА|Международный день супа", "ТЕХНИКА|День рождения трамвая", "ЗДОРОВЬЕ|Всемирный день здоровья", "МУЛЬТФИЛЬМЫ|День российской анимации (мультиков)!",
  "ПРИРОДА|День единорога и сказочных зверей", "СЕМЬЯ|День брата и сестры", "ИГРА|День рождения настольного тенниса", "КОСМОС|День космонавтики (Полёт Гагарина!)",
  "МУЗЫКА|Всемирный день рок-н-ролла", "ИГРА|День рождения игры «Скрэббл»", "ИСКУССТВО|Всемирный день искусства", "МУЗЫКА|Всемирный день голоса",
  "ЦИРК|Международный день цирка!", "ИСТОРИЯ|День памятников и древних замков", "ПРИРОДА|День подснежника", "ТЕХНИКА|День рождения велосипеда (первый заезд)",
  "ЧУДО|День рождения мультипликационного Микки", "ПРИРОДА|Международный день Матери-Земли", "КНИГИ|Всемирный день книг и сказок", "ПРИРОДА|День рождения заповедника «Кедровая падь»",
  "ПРИРОДА|Всемирный день пингвинов!", "СКАЗКА|День рождения Ганса Христиана Андерсена", "ИГРА|День рождения кубика и настолок", "ТЕХНИКА|День рождения воздушного змея",
  "ТАНЕЦ|Международный день танца", "ОГОНЬ|День пожарной охраны",

  // МАЙ (31 день: индексы 121..151)
  "ПРАЗДНИК|Праздник Весны и Труда", "СКАЗКА|День рождения доктора Айболита", "КОСМОС|Всемирный день Солнца!", "КОСМОС|День «Звёздных войн» (May the 4th)",
  "МОРЕ|День водолаза и подводных приключений", "ИГРА|День рождения игрушки «Йо-Йо»", "ТЕХНИКА|День радио и связи", "ПТИЦЫ|День перелётных птиц",
  "ПРАЗДНИК|День Великой Победы!", "ЗДОРОВЬЕ|День движения и утренней зарядки", "СКАЗКА|День рождения барона Мюнхгаузена", "ПРИРОДА|День экологического образования",
  "ПРИРОДА|День одуванчика", "ТЕХНИКА|День рождения вазелина и пластыря", "ПРАЗДНИК|Международный день семьи!", "ПРИРОДА|День биографов и историй",
  "ТЕХНИКА|День рождения интернета (WWW)", "ИСТОРИЯ|Международный день музеев", "ТРАДИЦИЯ|День русской печи и пирога", "ПРИРОДА|Всемирный день пчёл!",
  "СЕВЕР|День полярника и белых медведей", "ПРИРОДА|День рождения тюбика для зубной пасты", "ПРИРОДА|Всемирный день черепахи!", "КНИГИ|День славянской письменности и азбуки",
  "СКАЗКА|День полотенца и космических путешествий", "ПРИРОДА|День снежного барса", "КНИГИ|Общероссийский день библиотек", "ГРАНИЦА|День пограничника",
  "ТЕХНИКА|День рождения автомобиля на пару", "ПРИРОДА|День рождения божьей коровки", "ПРИРОДА|Всемирный день попугая",

  // ИЮНЬ (30 дней: индексы 152..181)
  "ПРАЗДНИК|Первый день лета и День защиты детей!", "ВКУСНЯШКА|День здорового питания и фруктов", "СПОРТ|Всемирный день велосипеда!", "ИГРА|День рождения кубика Рубика (изобретение)",
  "ПРИРОДА|Всемирный день окружающей среды", "ПРАЗДНИК|Пушкинский день (День сказок Пушкина!)", "ТЕХНИКА|День рождения видеомагнитофона", "МОРЕ|Всемирный день океанов!",
  "ПРАЗДНИК|Международный день друзей!", "МУЛЬТФИЛЬМЫ|День рождения студии «Союзмультфильм»!", "ПРИРОДА|День рождения ландыша", "ПРАЗДНИК|День России!",
  "ТЕХНИКА|День рождения булавки", "ПРИРОДА|День кофейных зёрен и какао", "ПРИРОДА|День юннатов и юных натуралистов", "ЛЕТО|День рождения лагеря «Артек»",
  "ПРИРОДА|День крокодила", "ИГРА|День рождения плюшевого мишки!", "СКАЗКА|День рождения бабочки", "ПРИРОДА|Всемирный день слонов и жирафов",
  "ЖИВОТНЫЕ|День кинолога и верных собак!", "ПАМЯТЬ|День памяти и скорби", "СПОРТ|Международный Олимпийский день", "ТЕХНИКА|День рождения тепловоза",
  "ДРУЖБА|День дружбы и улыбок", "ТЕХНИКА|День рождения зубной щётки", "ПРАЗДНИК|День молодёжи", "УМНИКИ|День изобретателя и рационализатора",
  "ИГРА|День рождения фотоаппарата", "КОСМОС|Международный день астероида",
// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 14В-2 ИЗ 20: ДЕТСКИЕ ПРАЗДНИКИ (2/2)
// =========================================================================
  // ИЮЛЬ (31 день: индексы 182..212)
  "ЛЕТО|День рождения солнечных очков", "СПОРТ|Международный день спортивного журналиста", "ТЕХНИКА|День рождения первого трактора", "ТЕХНИКА|День рождения бумажного пакетика",
  "ПРИРОДА|День рождения розового фламинго", "ПРАЗДНИК|День рождения Agusha!", "ТРАДИЦИЯ|Иван Купала (праздник лета и воды)", "ПРАЗДНИК|День семьи, любви и верности!",
  "МУЗЫКА|День рождения грампластинки", "ЛЕТО|День полевых цветов", "ВКУСНЯШКА|Всемирный день шоколада!", "ФОТО|День фотографа и красивых снимков",
  "ИГРА|День рождения кубика Рубика", "СКАЗКА|День рождения Мэри Поппинс", "ВКУСНЯШКА|День смородинового варенья", "ТВОРЧЕСТВО|День рисования на асфальте мелками!",
  "МОРЕ|День рождения морского конька", "ИГРА|День рождения игры «Тетрис»!", "ВКУСНЯШКА|День пирожков с малиновым вареньем", "ИГРА|Международный день шахмат!",
  "ЧУДО|День рождения мороженого в стаканчике", "НАУКА|Всемирный день мозга и загадок", "ПРИРОДА|Всемирный день китов и дельфинов!", "ПРИРОДА|День рождения кузнечика",
  "ПРИРОДА|День рождения стрекозы", "НЕБО|День парашютиста", "ВКУСНЯШКА|День рождения гамбургера", "ИСТОРИЯ|День Крещения Руси",
  "ПРИРОДА|Международный день тигра!", "ДРУЖБА|Международный день дружбы!", "СКАЗКА|День рождения Гарри Поттера!",

  // АВГУСТ (31 день: индексы 213..243)
  "ПРИРОДА|День рождения ёжика", "НЕБО|День воздушно-десантных войск", "ВКУСНЯШКА|День спелого арбуза!", "ТЕХНИКА|День рождения шампанского и лимонада",
  "ТЕХНИКА|Международный день светофора!", "ТЕХНИКА|День железных дорог и поездов", "ПРИРОДА|День рождения маяка", "СПОРТ|Международный день альпинизма",
  "КНИГИ|День книголюбов и интересных историй!", "ОГОНЬ|День рождения спичек", "ТЕХНИКА|День рождения телевизора", "ПРАЗДНИК|Международный день молодёжи",
  "УМНИКИ|Международный день левшей", "ВКУСНЯШКА|Медовый Спас (праздник мёда!)", "ИСТОРИЯ|День археолога и поиска кладов!", "ВКУСНЯШКА|День малинового варенья!",
  "ТРАДИЦИЯ|День рождения русского самовара", "ПУТЕШЕСТВИЯ|День географа и открытий", "ВКУСНЯШКА|Яблочный Спас и День фотографии", "МУЛЬТФИЛЬМЫ|День рождения Чебурашки!",
  "СКАЗКА|День рождения Василисы Премудрой", "ПРАЗДНИК|День Государственного флага РФ", "ПРИРОДА|День полёта божьих коровок", "ВКУСНЯШКА|День рождения картофельных чипсов",
  "ТЕХНИКА|День рождения консервной банки", "ЧУДО|День привлечения удачи!", "КИНО|День российского кино", "ВКУСНЯШКА|Ореховый Спас",
  "ТЕХНИКА|День рождения мотоцикла", "ПРИРОДА|Международный день китовой акулы", "ЖИВОТНЫЕ|День ветеринара (доктора Айболита!)",

  // СЕНТЯБРЬ (30 дней: индексы 244..273)
  "ПРАЗДНИК|День знаний (1 Сентября!)", "ТЕХНИКА|День рождения шариковой ручки", "СКАЗКА|День рождения Бременских музыкантов", "ИГРА|День рождения игры «Монополия»",
  "ДОБРОТА|Международный день благотворительности", "НЕБО|День полётов на воздушном шаре", "ИСТОРИЯ|День Бородинского сражения", "КНИГИ|Международный день грамотности",
  "КРАСОТА|Международный день красоты", "ПРИРОДА|День разноцветных букетов", "ТЕХНИКА|День граненого стакана", "СЕМЬЯ|День семейного общения",
  "ТЕХНИКА|День программиста (256-й день года!)", "НАУКА|День рождения рентгеновских лучей", "ПРИРОДА|День рождения лесных заповедников", "ПРИРОДА|День охраны озонового слоя",
  "СКАЗКА|День рождения Буратино", "КНИГИ|День рождения электронной книги", "УЛЫБКА|День рождения смайлика :-)!", "ПРИРОДА|День рождения жёлудя и дуба",
  "ИСТОРИЯ|День Куликовской битвы", "ПРИРОДА|Всемирный день без автомобиля", "ОСЕНЬ|День осеннего равноденствия", "СКАЗКА|День рождения Незнайки",
  "КНИГИ|День рождения комикса", "МОРЕ|Всемирный день моря!", "ПРАЗДНИК|День воспитателя и детского сада!", "НАУКА|День атомной энергетики",
  "ЗДОРОВЬЕ|Всемирный день сердца", "ТЕХНИКА|День интернета в России",

  // ОКТЯБРЬ (31 день: индексы 274..304)
  "ПРАЗДНИК|День пожилых людей и День музыки!", "УЛЫБКА|Всемирный день улыбки!", "ПРИРОДА|День грибников и осеннего леса", "КОСМОС|День запуска первого спутника Земли!",
  "ПРАЗДНИК|День учителя!", "ЖИВОТНЫЕ|День барсука", "ПРИРОДА|День осенних листьев", "МОРЕ|День рождения осьминога",
  "ПОЧТА|Всемирный день почты и писем", "ПРИРОДА|День шуршания листьями", "СЕМЬЯ|Международный день девочек", "КОСМОС|День открытия Америки Колумбом",
  "МУЗЫКА|День рождения группы «Битлз»", "ТРАДИЦИЯ|Покров Пресвятой Богородицы", "ЗДОРОВЬЕ|Всемирный день мытья рук!", "ВКУСНЯШКА|Всемирный день хлеба и булочек",
  "ПРИРОДА|День рождения чёрной пантеры", "ТЕХНИКА|День рождения галстука", "ШКОЛА|Всероссийский день лицеиста", "ТЕХНИКА|День рождения радиосвязи",
  "ИГРА|День лабиринта и головоломок!", "ПРИРОДА|Праздник Белых Журавлей", "ПРИРОДА|День рождения снежного барса", "ПРИРОДА|День рождения кенгуру",
  "ТВОРЧЕСТВО|Международный день художника!", "ЧУДО|Праздник приятных неожиданностей!", "МУЛЬТФИЛЬМЫ|Международный день анимации!", "СЕМЬЯ|День бабушек и дедушек!",
  "ТЕХНИКА|День рождения первых компьютеров", "СКАЗКА|День рождения Бабы-Яги", "МОРЕ|Международный день Чёрного моря",

  // НОЯБРЬ (30 дней: индексы 305..334)
  "ПРИРОДА|День рождения лисички", "ПРИРОДА|День рождения белки", "ВКУСНЯШКА|День рождения сэндвича и бутерброда!", "ПРАЗДНИК|День народного единства!",
  "СКАЗКА|День рождения Карлсона!", "ЖИВОТНЫЕ|День памяти верных питомцев", "ИСТОРИЯ|День рождения трамвая в Москве", "НАУКА|День рентгенолога",
  "ТЕХНИКА|День рождения неоновой вывески", "ИГРА|День рождения конструктора «Лего»", "ПРАЗДНИК|День рождения оригами (бумажных фигурок)!", "ПТИЦЫ|Синичкин день (кормим птичек!)",
  "ДОБРОТА|Всемирный день доброты!", "СКАЗКА|День рождения Астрид Линдгрен (Пеппи)", "ПРИРОДА|День вторичной переработки (бережем лес)", "ДРУЖБА|Международный день дружбы и мира",
  "ЖИВОТНЫЕ|День чёрного кота!", "ПРАЗДНИК|День рождения Деда Мороза!", "ТЕХНИКА|День рождения паровоза", "ПРАЗДНИК|Всемирный день ребёнка!",
  "УЛЫБКА|Всемирный день приветствий!", "СЕМЬЯ|День сыновей!", "ТВОРЧЕСТВО|Международный день акварели!", "ПРИРОДА|День моржа!",
  "ВКУСНЯШКА|День рождения овсяного печенья", "НАУКА|Всемирный день информации", "СКАЗКА|День рождения Чиполлино", "ТЕХНИКА|День рождения марсохода",
  "ЯЗЫК|День рождения буквы «Ё»!", "ЖИВОТНЫЕ|Всемирный день домашних животных!",

  // ДЕКАБРЬ (31 день: индексы 335..365)
  "ЗИМА|Первый день зимы и День хоккея!", "СКАЗКА|День рождения Снегурочки", "ТВОРЧЕСТВО|День рождения 3D-ручки и принтера", "ПРАЗДНИК|День заказов подарков Деду Морозу!",
  "ДОБРОТА|День волонтёра и добрых дел!", "ТЕХНИКА|День рождения микроволновой печи", "НЕБО|Международный день гражданской авиации", "СКАЗКА|День рождения Щелкунчика",
  "ГЕРОИ|День Героев Отечества", "СПОРТ|Всемирный день футбола!", "ПРИРОДА|Международный день гор", "ПРАЗДНИК|День Конституции России",
  "ЖИВОТНЫЕ|День медведя в России!", "ЗИМА|День катания на санках", "ВКУСНЯШКА|Международный день чая с плюшками!", "ЗИМА|День покорения снежных вершин",
  "СКАЗКА|День рождения Снежной Королевы", "ЗИМА|День рождения снежного шара", "ЧУДО|День святого Николая (подарки под подушку)", "ЗИМА|День рождения новогодней ёлки!",
  "ЗИМА|День зимнего солнцестояния (самая длинная ночь)", "СВЕТ|День энергетика (День лампочки и света!)", "СКАЗКА|День рождения Крокодила Гены", "ЗИМА|День варежек и тёплых шарфов",
  "ПРАЗДНИК|День дарения ёлочных шаров!", "ЧУДО|День подарков и сюрпризов", "ГЕРОИ|День спасателя (МЧС России)", "КИНО|Международный день кино!",
  "МУЗЫКА|День рождения виолончели", "ЗИМА|День заворачивания подарков", "ПРАЗДНИК|Канун Нового года (31 Декабря!)"
};
// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 14В-3 ИЗ 20: КАКОЙ СЕГОДНЯ ДЕНЬ (РАМКА)
// =========================================================================
int getDayOfYear366(int m, int d) {
  static const int daysBeforeMonth[12] = { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335 };
  if (m < 1 || m > 12) return 0;
  int idx = daysBeforeMonth[m - 1] + (d - 1);
  return constrain(idx, 0, 365);
}

void drawTodayInfoPage() {
  struct tm t;
  int d = 11, m = 12, wday = 5;
  if (getFastLocalTime(&t)) { d = t.tm_mday; m = t.tm_mon + 1; wday = t.tm_wday; }

  const char* shortDays[7] = {"Вс", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб"};
  const char* monGen[12]   = {"янв","фев","мар","апр","мая","июн","июл","авг","сен","окт","ноя","дек"};

  int idx = getDayOfYear366(m, d);
  char rawBuf[120];
  strncpy(rawBuf, yearEvents366[idx], sizeof(rawBuf) - 1);

  rawBuf[sizeof(rawBuf) - 1] = '\0';

  char* sep = strchr(rawBuf, '|');
  const char* evType = "СЕГОДНЯ";
  const char* evTitle = rawBuf;
  if (sep != nullptr) {
    *sep = '\0';
    evType = rawBuf;
    evTitle = sep + 1;
  }

  // Верхняя шапка с датой и типом события
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);

  char headBuf[40];
  snprintf(headBuf, sizeof(headBuf), "%d %s (%s) • %s", d, monGen[m - 1], shortDays[wday], evType);
  u8g2_for_adafruit_gfx.setCursor(3, 9);
  u8g2_for_adafruit_gfx.print(headBuf);

  // Декоративная рамка
  int rx = 1, ry = 13, rw = 126, rh = 50;
  display.drawRoundRect(rx, ry, rw, rh, 6, C_WHITE);
  display.drawRoundRect(rx + 2, ry + 2, rw - 4, rh - 4, 4, C_WHITE);
  display.fillRect(rx + 4, ry + 4, 2, 2, C_WHITE);
  display.fillRect(rx + rw - 6, ry + 4, 2, 2, C_WHITE);
  display.fillRect(rx + 4, ry + rh - 6, 2, 2, C_WHITE);
  display.fillRect(rx + rw - 6, ry + rh - 6, 2, 2, C_WHITE);
  display.drawFastHLine(44, ry + 4, 40, C_BG);
  display.fillCircle(64, ry + 4, 1, C_WHITE);

  // Лёгкая разбивка текста на 3 строки без расхода стека
  char lines[3][48] = {"", "", ""};
  int curLine = 0;
  char wordBuf[32];
  const char* p = evTitle;

  while (*p != '\0') {
    while (*p == ' ') p++;
    if (*p == '\0') break;
    int wLen = 0;
    while (*p != ' ' && *p != '\0' && wLen < (int)sizeof(wordBuf) - 1) {
      wordBuf[wLen++] = *p++;
    }
    wordBuf[wLen] = '\0';

    char testLine[48];
    if (lines[curLine][0] == '\0') {
      snprintf(testLine, sizeof(testLine), "%s", wordBuf);
    } else {
      snprintf(testLine, sizeof(testLine), "%s %s", lines[curLine], wordBuf);
    }

    if (u8g2_for_adafruit_gfx.getUTF8Width(testLine) <= 114) {
      strcpy(lines[curLine], testLine);
    } else if (curLine < 2) {
      curLine++;
      snprintf(lines[curLine], sizeof(lines[curLine]), "%s", wordBuf);
    } else {
      strncat(lines[curLine], " ", sizeof(lines[curLine]) - strlen(lines[curLine]) - 1);
      strncat(lines[curLine], wordBuf, sizeof(lines[curLine]) - strlen(lines[curLine]) - 1);
    }
  }

  int lineCount = curLine + 1;
  int totalTextH = lineCount * 12;
  int startY = ry + (rh - totalTextH) / 2 + 10;
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  for (int i = 0; i < lineCount; i++) {
    int lw = u8g2_for_adafruit_gfx.getUTF8Width(lines[i]);
    u8g2_for_adafruit_gfx.setCursor((128 - lw) / 2, startY + i * 12);
    u8g2_for_adafruit_gfx.print(lines[i]);
  }
}

// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 14Г-1 ИЗ 20: СОЛНЦЕ И ФОТОЧАС (OLED 128x64)
// =========================================================================
int calcSolarEventMin(int y, int m, int d, float lat, float lon, int tzMin, double zenithDeg, bool isRise) {
  static const int dBefore[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
  bool leap = ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0));
  int doy = dBefore[constrain(m - 1, 0, 11)] + d + ((leap && m > 2) ? 1 : 0);

  float safeLat = constrain(lat, -89.0f, 89.0f);

  double g = (2.0 * PI / (leap ? 366.0 : 365.0)) * (doy - 1);
  double eqTime = 229.18 * (0.000075 + 0.001868 * cos(g) - 0.032077 * sin(g)
                            - 0.014615 * cos(2 * g) - 0.040849 * sin(2 * g));
  double decl = 0.006918 - 0.399912 * cos(g) + 0.070257 * sin(g)
                - 0.006758 * cos(2 * g) + 0.000907 * sin(2 * g)
                - 0.002697 * cos(3 * g) + 0.001480 * sin(3 * g);

  double latRad = safeLat * PI / 180.0;
  double denom = cos(latRad) * cos(decl);
  if (fabs(denom) < 0.0001) denom = 0.0001;

  double cosHa = (cos(zenithDeg * PI / 180.0) / denom) - tan(latRad) * tan(decl);
  cosHa = constrain(cosHa, -1.0, 1.0);
  double haDeg = acos(cosHa) * 180.0 / PI;

  double utcMin = isRise ? (720.0 - 4.0 * (lon + haDeg) - eqTime) : (720.0 - 4.0 * (lon - haDeg) - eqTime);
  int res = ((int)round(utcMin) + tzMin) % 1440;
  if (res < 0) res += 1440;
  return res;
}

void drawSunInfoPage() {
  struct tm t;
  int y = 2026, m = 12, d = 13, curMin = 720, tzMin = 300;
  time_t now = time(nullptr);
  if (now >= 1600000000) {
    struct tm utc;
    gmtime_r(&now, &utc);
    localtime_r(&now, &t);
    y = t.tm_year + 1900; m = t.tm_mon + 1; d = t.tm_mday;
    curMin = t.tm_hour * 60 + t.tm_min;
    tzMin = (t.tm_hour - utc.tm_hour) * 60 + (t.tm_min - utc.tm_min);
    if (tzMin < -720) tzMin += 1440;
    if (tzMin > 720) tzMin -= 1440;
  }

  int sr = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 90.833, true);
  int ss = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 90.833, false);
  int lenToday = (ss >= sr) ? (ss - sr) : (ss + 1440 - sr);
  int sn = (sr + lenToday / 2) % 1440;

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);

  if (sunSubPage == 0) {
    int prevD = (d > 1) ? (d - 1) : 28;
    int prevM = (d > 1) ? m : ((m > 1) ? m - 1 : 12);
    int srY = calcSolarEventMin(y, prevM, prevD, cityLat, cityLon, tzMin, 90.833, true);
    int ssY = calcSolarEventMin(y, prevM, prevD, cityLat, cityLon, tzMin, 90.833, false);
    int lenYesterday = (ssY >= srY) ? (ssY - srY) : (ssY + 1440 - srY);
    int diffMin = lenToday - lenYesterday;

    display.fillRect(0, 0, 128, 11, C_WHITE);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    u8g2_for_adafruit_gfx.setCursor(24, 9);
    u8g2_for_adafruit_gfx.print("СОЛНЦЕ И ДЕНЬ");

    int cx = 64, hy = 30, rx = 50, ry = 15;
    display.drawFastHLine(10, hy, 108, C_WHITE);
    for (int a = 0; a <= 180; a += 9) {
      float rad = a * PI / 180.0;
      display.drawPixel(cx - (int)(cos(rad) * rx), hy - (int)(sin(rad) * ry), C_WHITE);
    }

    bool isDay = (curMin >= sr && curMin <= ss && lenToday > 0);
    if (isDay) {
      float prog = (float)(curMin - sr) / (float)max(1, ss - sr);
      float ang = prog * PI;
      int sx = cx - (int)(cos(ang) * rx);
      int sy = hy - (int)(sin(ang) * ry);
      display.fillCircle(sx, sy, 3, C_WHITE);
    } else {
      display.drawCircle(cx, hy + 4, 2, C_WHITE);
    }

    char bSr[8], bSn[8], bSs[8];
    snprintf(bSr, sizeof(bSr), "%02d:%02d", sr / 60, sr % 60);
    snprintf(bSn, sizeof(bSn), "%02d:%02d", sn / 60, sn % 60);
    snprintf(bSs, sizeof(bSs), "%02d:%02d", ss / 60, ss % 60);

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(2, 41);  u8g2_for_adafruit_gfx.print(bSr);
    u8g2_for_adafruit_gfx.setCursor(49, 41); u8g2_for_adafruit_gfx.print(bSn);
    u8g2_for_adafruit_gfx.setCursor(96, 41); u8g2_for_adafruit_gfx.print(bSs);

    char bLen[36];
    snprintf(bLen, sizeof(bLen), "День:%02dч%02dм (%+dм)", lenToday / 60, lenToday % 60, diffMin);
    u8g2_for_adafruit_gfx.setCursor(4, 52);
    u8g2_for_adafruit_gfx.print(bLen);

    int remMin = isDay ? (ss - curMin) : ((curMin < sr) ? (sr - curMin) : (1440 - curMin + sr));
    char bRem[36];
    snprintf(bRem, sizeof(bRem), "%s: %02dч%02dм", isDay ? "До заката" : "До рассвета", remMin / 60, remMin % 60);
    u8g2_for_adafruit_gfx.setCursor(4, 63);
    u8g2_for_adafruit_gfx.print(bRem);

  } else {
    int dawn = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, true);
    int dusk = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, false);
    int ghAm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, true);
    int ghPm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, false);
    int nightLen = 1440 - lenToday;

    display.fillRect(0, 0, 128, 11, C_WHITE);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    u8g2_for_adafruit_gfx.setCursor(12, 9);
    u8g2_for_adafruit_gfx.print("СУМЕРКИ И ФОТОЧАС");

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    char buf[40];
    snprintf(buf, sizeof(buf), "Сумерки: %02d:%02d-%02d:%02d", dawn / 60, dawn % 60, dusk / 60, dusk % 60);
    u8g2_for_adafruit_gfx.setCursor(2, 23); u8g2_for_adafruit_gfx.print(buf);

    snprintf(buf, sizeof(buf), "Фоточас УТРО до %02d:%02d", ghAm / 60, ghAm % 60);
    u8g2_for_adafruit_gfx.setCursor(2, 36); u8g2_for_adafruit_gfx.print(buf);

    snprintf(buf, sizeof(buf), "Фоточас ВЕЧ  с  %02d:%02d", ghPm / 60, ghPm % 60);
    u8g2_for_adafruit_gfx.setCursor(2, 49); u8g2_for_adafruit_gfx.print(buf);

    snprintf(buf, sizeof(buf), "Ночь: %02dч %02dм (1т:назад)", nightLen / 60, nightLen % 60);
    u8g2_for_adafruit_gfx.setCursor(2, 62); u8g2_for_adafruit_gfx.print(buf);
  }
}

// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 14Г-2 ИЗ 20: СИСТЕМНЫЙ МОНИТОР (OLED 128x64)
// =========================================================================
void drawSystemMonitorPage() {
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(14, 9);
  u8g2_for_adafruit_gfx.print("СИСТЕМНЫЙ МОНИТОР");

  char buf[36];
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);

  // 1. Сигнал Wi-Fi и шкала уровня
  u8g2_for_adafruit_gfx.setCursor(2, 23);
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.print("Wi-Fi: Офлайн");
  } else {
    int rssi = WiFi.RSSI();
    sprintf(buf, "Wi-Fi: %d dBm", rssi);
    u8g2_for_adafruit_gfx.print(buf);
    int bars = (rssi > -55) ? 4 : ((rssi > -67) ? 3 : ((rssi > -78) ? 2 : 1));
    for (int i = 0; i < 4; i++) {
      int bh = 2 + i * 2;
      if (i < bars) display.fillRect(104 + i * 5, 23 - bh, 3, bh, C_WHITE);
      else          display.drawRect(104 + i * 5, 23 - bh, 3, bh, C_WHITE);
    }
  }

  // 2. IP-адрес
  u8g2_for_adafruit_gfx.setCursor(2, 36);
  u8g2_for_adafruit_gfx.print("IP: ");
  u8g2_for_adafruit_gfx.print((!isOfflineMode && WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "192.168.4.1");

  // 3. Температура чипа ESP32-C3 и RAM
  float chipTemp = temperatureRead();
  uint32_t freeKb = ESP.getFreeHeap() / 1024;
  sprintf(buf, "CPU:%.0fC  RAM:%uКБ", chipTemp, freeKb);
  u8g2_for_adafruit_gfx.setCursor(2, 49);
  u8g2_for_adafruit_gfx.print(buf);

  // 4. Аптайм работы
  unsigned long upSec = millis() / 1000UL;
  sprintf(buf, "Аптайм: %luч %02luм %02lus", upSec / 3600UL, (upSec % 3600UL) / 60UL, upSec % 60UL);
  u8g2_for_adafruit_gfx.setCursor(2, 62);
  u8g2_for_adafruit_gfx.print(buf);
}


// =========================================================================
// БЛОК 14Д-1: ЖИВАЯ ОТКРЫТКА — УПРАВЛЕНИЕ, ЗЕМЛЯ И НЕБО (V6.6)
// =========================================================================
int postcardSeason = 0;         // 0: Зима, 1: Весна, 2: Лето, 3: Осень
int postcardNightOverride = -1; // -1: авто по часам, 0: день, 1: ночь
unsigned long postcardStartTime = 0;
bool postcardInitialized = false;
bool postcardDoneSoundPlayed = false;

void startLivePostcard(int seasonIdx) {
  postcardSeason = (seasonIdx + 4) % 4;
  postcardStartTime = millis();
  postcardInitialized = true;
  postcardDoneSoundPlayed = false;
}

bool isPostcardNightNow() {
  if (postcardNightOverride == 0) return false;
  if (postcardNightOverride == 1) return true;
  struct tm t;
  if (!getFastLocalTime(&t)) return false;
  return (t.tm_hour >= 21 || t.tm_hour < 7);
}

void drawPostcardBaseAndSky(int step, bool isNight, unsigned long now) {
  // Рамка (0..15%)
  int frameW = map(min(step, 10), 0, 10, 0, 126);
  display.drawFastHLine(1, 13, frameW, C_WHITE);
  display.drawFastHLine(127 - frameW, 62, frameW, C_WHITE);
  if (step >= 5) {
    int frameH = map(min(step, 15), 5, 15, 0, 49);
    display.drawFastVLine(1, 13, frameH, C_WHITE);
    display.drawFastVLine(126, 62 - frameH, frameH, C_WHITE);
  }

  // Рельеф и земля (12..30%)
  if (step >= 12) {
    int hillLim = map(min(step, 30), 12, 30, 3, 124);
    for (int x = 3; x <= hillLim; x++) {
      int hy = 46 - (int)(sin(x * 0.05f) * 2.0f);
      if (postcardSeason == 2 && x >= 60) display.drawPixel(x, 48, C_WHITE);
      else display.drawPixel(x, hy, C_WHITE);

      if (postcardSeason == 0 && (x % 2 == 0)) {
        display.drawFastVLine(x, hy + 1, 60 - hy, C_WHITE);
      }
    }
  }

  // Небо: День / Ночь (25..45%, строго Y: 16..31)
  if (step < 25) return;

  if (isNight) {
    display.fillCircle(20, 21, 5, C_WHITE);
    if (step >= 30) display.fillCircle(23, 19, 4, C_BG);
    if (step >= 35) {
      bool tw = ((now / 400) % 2 == 0);
      display.drawPixel(48, 17, C_WHITE);
      display.drawPixel(78, 19, C_WHITE);
      display.drawPixel(115, 17, C_WHITE);
      if (tw) {
        display.drawFastHLine(62, 18, 3, C_WHITE); display.drawFastVLine(63, 17, 3, C_WHITE);
        display.drawFastHLine(98, 20, 3, C_WHITE); display.drawFastVLine(99, 19, 3, C_WHITE);
      }
    }
  } else if (postcardSeason != 3) {
    // Солнце для Зимы, Весны и Лета (X:97..118)
    int rSun = map(min(step, 35), 25, 35, 1, 5);
    display.fillCircle(108, 21, rSun, C_WHITE);
    if (step >= 36) {
      int rs = ((now / 350) % 2);
      display.drawLine(97 - rs, 21, 100, 21, C_WHITE);
      display.drawLine(108, 29, 108, 32 + rs, C_WHITE);
      display.drawLine(100, 27, 102, 25, C_WHITE);
      display.drawLine(114, 27, 116, 29, C_WHITE);
    }
    if (postcardSeason != 0 && step >= 40) {
      int cx = 42 + ((now / 320) % 18);
      display.fillCircle(cx, 21, 4, C_WHITE);
      display.fillCircle(cx + 5, 19, 5, C_WHITE);
      display.fillCircle(cx + 11, 21, 4, C_WHITE);
    }
  } else {
    // Осень днём: туча и клин птиц
    int cx = 42 + ((now / 350) % 10);
    display.fillCircle(cx, 20, 4, C_WHITE);
    display.fillCircle(cx + 5, 18, 5, C_WHITE);
    display.fillCircle(cx + 11, 20, 4, C_WHITE);
    if (step >= 38) {
      int bx = 74 + ((now / 220) % 20);
      int w = ((now / 180) % 2);
      display.drawLine(bx, 20, bx + 3, 18 + w, C_WHITE); display.drawLine(bx + 3, 18 + w, bx + 6, 20, C_WHITE);
      display.drawLine(bx + 9, 23, bx + 12, 21 + w, C_WHITE); display.drawLine(bx + 12, 21 + w, bx + 15, 23, C_WHITE);
    }
  }
}
// =========================================================================
// БЛОК 14Д-2: ЖИВАЯ ОТКРЫТКА — СЦЕНЫ ЗИМЫ И ВЕСНЫ
// =========================================================================
void drawPostcardWinterSpring(int step, bool isNight, unsigned long now) {
  if (postcardSeason == 0) {
    // --- ЗИМА: Ёлка (X:11..29), снеговик (X:45..56), домик (X:80..104) ---
    int treeH = map(min(step, 60), 45, 60, 2, 18);
    for (int l = 0; l < 3; l++) {
      int ly = 44 - l * 5;
      if (44 - ly <= treeH) {
        int w = 9 - l * 2;
        display.fillTriangle(20, ly - 6, 20 - w, ly, 20 + w, ly, C_WHITE);
      }
    }
    if (step >= 56) {
      display.fillCircle(50, 42, 4, C_WHITE);
      display.fillCircle(50, 35, 3, C_WHITE);
      display.drawPixel(49, 34, C_BG); display.drawPixel(51, 34, C_BG);
      display.drawFastHLine(51, 35, 3, C_WHITE);
      display.drawLine(45, 37, 47, 39, C_WHITE); display.drawLine(53, 39, 56, 36, C_WHITE);
    }
    if (step >= 64) {
      display.drawRect(82, 36, 20, 11, C_WHITE);
      display.fillTriangle(80, 36, 92, 27, 104, 36, C_WHITE);
      if (isNight) {
        display.fillRect(88, 40, 5, 5, C_WHITE);
        display.drawFastVLine(90, 40, 5, C_BG); display.drawFastHLine(88, 42, 5, C_BG);
      } else {
        display.drawRect(88, 40, 5, 5, C_WHITE);
      }
      display.fillRect(97, 29, 3, 5, C_WHITE);
    }
    if (step >= 72) {
      int sm = (now / 300) % 4;
      display.drawPixel(98, 27 - sm, C_WHITE);
      display.drawPixel(100, 24 - sm, C_WHITE);
    }
    if (step >= 75) {
      for (int i = 0; i < 10; i++) {
        int sx = 6 + ((i * 23 + (int)(sin(now / 400.0f + i) * 3.0f)) % 116);
        int sy = 15 + ((i * 11 + (now / 130)) % 44);
        display.drawPixel(sx, sy, C_WHITE);
      }
    }
  } else {
    // --- ВЕСНА: Дерево (X:15..39), ручей (X:44..74), подснежники (X:88..107) ---
    int trunkH = map(min(step, 56), 45, 56, 1, 14);
    display.fillRect(25, 45 - trunkH, 4, trunkH, C_WHITE);
    if (step >= 58) {
      int cr = map(min(step, 70), 58, 70, 2, 9);
      display.fillCircle(27, 29, cr, C_WHITE);
      display.fillCircle(20, 32, max(1, cr - 3), C_WHITE);
      display.fillCircle(34, 32, max(1, cr - 3), C_WHITE);
      display.drawPixel(25, 27, C_BG); display.drawPixel(30, 30, C_BG);
    }
    if (step >= 65) {
      display.drawLine(56, 46, 44, 60, C_WHITE);
      display.drawLine(74, 46, 62, 60, C_WHITE);
    }
    if (step >= 75) {
      int tBoat = (now / 260) % 8;
      int bx = 64 - tBoat, by = 49 + tBoat;
      display.drawLine(bx - 4, by, bx + 4, by, C_WHITE);
      display.drawLine(bx - 3, by + 1, bx + 3, by + 1, C_WHITE);
      display.fillTriangle(bx, by - 4, bx, by - 1, bx + 3, by - 1, C_WHITE);

      display.drawFastVLine(88, 50, 5, C_WHITE); display.fillCircle(89, 50, 2, C_WHITE);
      display.drawFastVLine(106, 49, 5, C_WHITE); display.fillCircle(107, 49, 2, C_WHITE);

      if (isNight && ((now / 280) % 2 == 0)) {
        display.drawPixel(84, 40, C_WHITE);
        display.drawPixel(98, 38, C_WHITE);
        display.drawPixel(112, 42, C_WHITE);
      }
    }
  }
}
// =========================================================================
// БЛОК 14Д-3: ЖИВАЯ ОТКРЫТКА — ЛЕТО, ОСЕНЬ И ГЛАВНЫЙ ДИСПЕТЧЕР
// =========================================================================
void drawPostcardSummerAutumn(int step, bool isNight, unsigned long now) {
  if (postcardSeason == 2) {
    // --- ЛЕТО: Дерево (X:12..36), бабочка/светлячки (X:42..54), парусник (X:72..112) ---
    int trunkH = map(min(step, 56), 45, 56, 1, 14);
    display.fillRect(22, 46 - trunkH, 4, trunkH, C_WHITE);
    if (step >= 58) {
      int cr = map(min(step, 70), 58, 70, 2, 9);
      display.fillCircle(24, 29, cr, C_WHITE);
      display.fillCircle(17, 32, max(1, cr - 3), C_WHITE);
      display.fillCircle(31, 32, max(1, cr - 3), C_WHITE);
    }
    if (step >= 64) {
      int waveOff = (now / 250) % 6;
      for (int wx = 64 + waveOff; wx < 118; wx += 14) {
        display.drawFastHLine(wx, 52, 5, C_WHITE);
        display.drawFastHLine(wx - 2, 56, 6, C_WHITE);
      }
    }
    if (step >= 75) {
      int boatX = 92 + (int)(sin(now / 700.0f) * 14.0f);
      display.fillTriangle(boatX - 6, 47, boatX + 6, 47, boatX + 4, 50, C_WHITE);
      display.fillTriangle(boatX, 39, boatX, 46, boatX + 5, 46, C_WHITE);
      display.fillTriangle(boatX - 1, 41, boatX - 1, 46, boatX - 4, 46, C_WHITE);
      if (isNight && ((now / 350) % 2 == 0)) display.drawPixel(boatX, 37, C_WHITE);

      if (isNight) {
        if ((now / 250) % 2 == 0) display.drawPixel(45, 41, C_WHITE);
        if ((now / 330) % 2 == 1) display.drawPixel(52, 39, C_WHITE);
      } else {
        int flX = 48 + (int)(sin(now / 260.0f) * 5.0f);
        int flY = 41 + (int)(cos(now / 210.0f) * 2.0f);
        bool flap = ((now / 110) % 2 == 0);
        display.drawPixel(flX, flY, C_WHITE);
        display.drawPixel(flX - 1, flap ? flY - 1 : flY, C_WHITE);
        display.drawPixel(flX + 1, flap ? flY - 1 : flY, C_WHITE);
      }
    }
  } else {
    // --- ОСЕНЬ: Дерево (X:15..39), грибок (X:44..53), ёжик (Y:55) ---
    int trunkH = map(min(step, 56), 45, 56, 1, 14);
    display.fillRect(25, 45 - trunkH, 4, trunkH, C_WHITE);
    if (step >= 58) {
      int cr = map(min(step, 70), 58, 70, 2, 9);
      display.drawCircle(27, 29, cr, C_WHITE);
      display.drawCircle(20, 32, max(1, cr - 3), C_WHITE);
      display.drawCircle(34, 32, max(1, cr - 3), C_WHITE);
    }
    if (step >= 68) {
      display.fillRect(47, 42, 3, 4, C_WHITE);
      display.fillTriangle(44, 42, 53, 42, 48, 38, C_WHITE);
    }
    if (step >= 75) {
      int hx = 58 + ((now / 150) % 52);
      int hy = 55;
      display.fillCircle(hx, hy, 4, C_WHITE);
      display.fillRect(hx - 4, hy + 1, 9, 4, C_BG);
      display.drawFastHLine(hx - 4, hy + 1, 9, C_WHITE);
      display.fillTriangle(hx + 3, hy - 1, hx + 7, hy + 1, hx + 3, hy + 1, C_WHITE);
      display.fillCircle(hx - 1, hy - 5, 2, C_WHITE);
      display.drawPixel(hx - 2, hy + 2, C_WHITE); display.drawPixel(hx + 2, hy + 2, C_WHITE);

      for (int i = 0; i < 6; i++) {
        int rx = 18 + ((i * 19 + (now / 90)) % 95);
        int ry = 24 + ((i * 11 + (now / 70)) % 24);
        display.drawLine(rx, ry, rx - 1, ry + 2, C_WHITE);
      }
    }
  }
}

void drawLivePostcardPage() {
  unsigned long now = millis();
  if (!postcardInitialized) {
    struct tm t;
    int m = 12;
    if (getFastLocalTime(&t)) m = t.tm_mon + 1;
    startLivePostcard((m == 12 || m <= 2) ? 0 : (m <= 5 ? 1 : (m <= 8 ? 2 : 3)));
  }

  bool isNight = isPostcardNightNow();
  int step = min(100, (int)((now - postcardStartTime) / 100UL));
  if (step == 100 && !postcardDoneSoundPlayed) {
    postcardDoneSoundPlayed = true;
    playNote(1318, 60);
  }

  // Шапка
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  const char* sDay[4]   = { "ЗИМА • ДЕНЬ", "ВЕСНА • ДЕНЬ", "ЛЕТО • ДЕНЬ", "ОСЕНЬ • ДЕНЬ" };
  const char* sNight[4] = { "ЗИМА • НОЧЬ", "ВЕСНА • НОЧЬ", "ЛЕТО • НОЧЬ", "ОСЕНЬ • НОЧЬ" };
  u8g2_for_adafruit_gfx.setCursor(4, 9);
  u8g2_for_adafruit_gfx.print(isNight ? sNight[postcardSeason] : sDay[postcardSeason]);
  u8g2_for_adafruit_gfx.setCursor(101, 9);
  u8g2_for_adafruit_gfx.print(String(step) + "%");

  // Поэтапная сборка сцены
  drawPostcardBaseAndSky(step, isNight, now);
  if (step >= 45) {
    if (postcardSeason <= 1) drawPostcardWinterSpring(step, isNight, now);
    else drawPostcardSummerAutumn(step, isNight, now);
  }
}



// =========================================================================
// ПРОШИВКА AGUSHA V6.3 — БЛОК 15А (ЧАСТЬ 1/2): УМНЫЙ АРКАНОИД И SPACE INVADERS
// =========================================================================
int getHolidayScreenCode() {
  struct tm t;
  if (!getFastLocalTime(&t)) return 0;
  int m = t.tm_mon + 1, d = t.tm_mday;
  if (m == 1 && (d == 6 || d == 7)) return 5;
  if ((m == 12 && d >= 25) || (m == 1 && d <= 10)) return 1;
  if (m == 2 && d == 23) return 2;
  if (m == 3 && d == 8) return 3;
  if (m == 5 && d == 9) return 4;
  if (m == 6 && d == 12) return 6;
  if (m == 7 && d == 6) return 7;
  return 0;
}

int saverBag[9];
int saverBagPos = 99;
int lastShownSaver = -1;
int lastSaverCount = 0;

int getNextUniqueSaver(int totalSavers) {
  if (saverBagPos >= totalSavers || lastSaverCount != totalSavers) {
    lastSaverCount = totalSavers;
    for (int i = 0; i < totalSavers; i++) saverBag[i] = i;
    for (int i = totalSavers - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = saverBag[i];
      saverBag[i] = saverBag[j];
      saverBag[j] = tmp;
    }
    if (totalSavers > 1 && saverBag[0] == lastShownSaver) {
      int tmp = saverBag[0];
      saverBag[0] = saverBag[totalSavers - 1];
      saverBag[totalSavers - 1] = tmp;
    }
    saverBagPos = 0;
  }
  lastShownSaver = saverBag[saverBagPos++];
  return lastShownSaver;
}

// 0. Умный Арканоид (прогноз траектории с учётом стен + прицельное добивание)
void runSaverArkanoid() {
  static uint8_t bricks[3][8];
  static float bx = 64, by = 48, vx = 2.2f, vy = -2.4f, padX = 52;
  static float aimOffset = 0.0f;
  static bool init = false;

  int left = 0;
  int lastBrickX = 64;
  for (int r = 0; r < 3; r++) {
    for (int c = 0; c < 8; c++) {
      if (bricks[r][c]) {
        left++;
        lastBrickX = 3 + c * 15 + 6;
      }
    }
  }

  if (!init || left == 0) {
    memset(bricks, 1, sizeof(bricks));
    bx = 64; by = 48;
    vx = (random(0, 2) ? 2.2f : -2.2f);
    vy = -2.4f;
    aimOffset = 0.0f;
    init = true;
  }

  // Прогноз точки прилёта мяча на уровень ракетки (Y = 58)
  float targetCenter = 64.0f;
  if (vy > 0.0f) {
    float simX = bx;
    float simY = by;
    float simVx = vx;
    while (simY < 58.0f) {
      simX += simVx;
      simY += vy;
      if (simX <= 2.0f) { simX = 2.0f; simVx = -simVx; }
      if (simX >= 125.0f) { simX = 125.0f; simVx = -simVx; }
    }
    targetCenter = simX + aimOffset;
  } else {
    targetCenter = bx * 0.65f + 64.0f * 0.35f;
  }

  float desiredPadX = constrain(targetCenter - 12.0f, 2.0f, 102.0f);
  float diff = desiredPadX - padX;
  float maxSpeed = 4.2f;
  if (fabs(diff) > maxSpeed) padX += (diff > 0 ? maxSpeed : -maxSpeed);
  else padX = desiredPadX;

  bx += vx; by += vy;
  if (bx <= 2.0f) { bx = 2.0f; vx = fabs(vx); }
  if (bx >= 125.0f) { bx = 125.0f; vx = -fabs(vx); }
  if (by <= 11.0f) { by = 11.0f; vy = fabs(vy); }

  if (by >= 56.0f && by <= 61.0f && bx >= padX - 2.0f && bx <= padX + 26.0f && vy > 0.0f) {
    vy = -fabs(vy);
    float hitNorm = (bx - (padX + 12.0f)) / 12.0f;
    vx = hitNorm * 2.8f;
    if (fabs(vx) < 1.1f) vx = (vx >= 0 ? 1.2f : -1.2f);
    // Выбираем смещение для следующего отскока в сторону оставшихся кирпичей
    aimOffset = (lastBrickX > bx) ? -5.5f : 5.5f;
  }
  if (by > 63.0f) { bx = padX + 12.0f; by = 52.0f; vy = -2.4f; }

  for (int r = 0; r < 3; r++) {
    for (int c = 0; c < 8; c++) {
      if (!bricks[r][c]) continue;
      int rx = 3 + c * 15, ry = 13 + r * 5;
      if (bx >= rx - 2 && bx <= rx + 14 && by >= ry - 2 && by <= ry + 4) {
        bricks[r][c] = 0;
        vy = -vy;
      } else {
        display.fillRect(rx, ry, 13, 3, C_WHITE);
      }
    }
  }
  display.fillRect((int)padX, 60, 24, 3, C_WHITE);
  display.fillCircle((int)bx, (int)by, 2, C_WHITE);
}

// 1. Умный космический бой (прицельная стрельба + уклонение от вражеских пуль)
void runSaverChess() {
  static uint8_t aliens[2][6];
  static float shipX = 56, fleetX = 10, fleetY = 14, fleetDir = 0.6f;
  static float bulletX = -1, bulletY = -1, eBulletX = -1, eBulletY = -1;
  static int boomX = -1, boomY = -1, boomTimer = 0;
  static bool init = false;

  int alive = 0;
  for (int r = 0; r < 2; r++)
    for (int c = 0; c < 6; c++) alive += aliens[r][c];

  if (!init || alive == 0) {
    memset(aliens, 1, sizeof(aliens));
    fleetX = 10; fleetY = 14; fleetDir = 0.6f;
    bulletY = -1; eBulletY = -1; boomTimer = 0;
    init = true;
  }

  fleetX += fleetDir;
  if (fleetX > 28 || fleetX < 4) {
    fleetDir = -fleetDir;
    fleetY += 2;
    if (fleetY > 26) fleetY = 14;
  }

  // Находим ближайшего по дистанции живого пришельца
  float targetX = shipX;
  float bestDist = 999.0f;
  for (int r = 1; r >= 0; r--) {
    for (int c = 0; c < 6; c++) {
      if (aliens[r][c]) {
        float axCenter = fleetX + c * 16 + 5.0f;
        float dist = fabs(axCenter - (shipX + 6.0f)) + (1 - r) * 18.0f;
        if (dist < bestDist) {
          bestDist = dist;
          targetX = axCenter - 6.0f;
        }
      }
    }
  }

  // Приоритет: уклонение от вражеского снаряда
  bool dodging = false;
  if (eBulletY > 26 && fabs(eBulletX - (shipX + 6.0f)) < 15.0f) {
    dodging = true;
    if (shipX > 64) targetX = max(4.0f, eBulletX - 24.0f);
    else targetX = min(112.0f, eBulletX + 12.0f);
  }

  float desiredX = constrain(targetX, 4.0f, 112.0f);
  float stepX = desiredX - shipX;
  float speed = dodging ? 3.2f : 2.1f;
  if (fabs(stepX) > speed) shipX += (stepX > 0 ? speed : -speed);
  else shipX = desiredX;

  if (!dodging && bulletY < 0 && fabs((shipX + 6.0f) - (desiredX + 6.0f)) < 4.5f) {
    bulletX = shipX + 6.0f;
    bulletY = 53.0f;
  }
  if (bulletY >= 0) {
    bulletY -= 3.5f;
    display.drawFastVLine((int)bulletX, (int)bulletY, 4, C_WHITE);
    if (bulletY < 11) bulletY = -1;
  }

  if (eBulletY < 0 && alive > 0 && random(0, 24) == 0) {
    int rc = random(0, 6);
    for (int r = 1; r >= 0; r--) {
      if (aliens[r][rc]) {
        eBulletX = fleetX + rc * 16 + 5;
        eBulletY = fleetY + r * 11 + 8;
        break;
      }
    }
  }
  if (eBulletY >= 0) {
    eBulletY += 1.9f;
    display.drawFastVLine((int)eBulletX, (int)eBulletY, 3, C_WHITE);
    if (eBulletY > 62) eBulletY = -1;
  }

  bool animStep = ((millis() / 300) % 2 == 0);
  for (int r = 0; r < 2; r++) {
    for (int c = 0; c < 6; c++) {
      if (!aliens[r][c]) continue;
      int ax = (int)fleetX + c * 16;
      int ay = (int)fleetY + r * 11;

      if (bulletY >= 0 && bulletX >= ax && bulletX <= ax + 10 && bulletY >= ay && bulletY <= ay + 8) {
        aliens[r][c] = 0;
        bulletY = -1;
        boomX = ax + 5; boomY = ay + 4; boomTimer = 5;
        continue;
      }

      display.fillRect(ax + 2, ay + 1, 6, 4, C_WHITE);
      display.drawPixel(ax + 3, ay, C_WHITE);
      display.drawPixel(ax + 6, ay, C_WHITE);
      display.drawPixel(ax + 3, ay + 2, C_BG);
      display.drawPixel(ax + 6, ay + 2, C_BG);
      if (animStep) {
        display.drawPixel(ax + 1, ay + 5, C_WHITE);
        display.drawPixel(ax + 8, ay + 5, C_WHITE);
      } else {
        display.drawPixel(ax + 3, ay + 5, C_WHITE);
        display.drawPixel(ax + 6, ay + 5, C_WHITE);
      }
    }
  }

  if (boomTimer > 0) {
    display.drawCircle(boomX, boomY, 6 - boomTimer, C_WHITE);
    boomTimer--;
  }

  int sx = (int)shipX, sy = 55;
  display.fillTriangle(sx + 6, sy, sx + 1, sy + 6, sx + 11, sy + 6, C_WHITE);
  display.drawFastVLine(sx + 6, sy + 2, 3, C_BG);
}
// =========================================================================
// ПРОШИВКА AGUSHA V6.3 — БЛОК 15А (ЧАСТЬ 2/2): 3D-ЗВЁЗДЫ И УМНАЯ ЗМЕЙКА
// =========================================================================
// 2. 3D-Звёздный полёт сквозь галактику (Warp Starfield для OLED 128x64)
void runSaverSolitaire() {
  static float sx[36], sy[36], sz[36];
  static bool init = false;

  if (!init) {
    for (int i = 0; i < 36; i++) {
      sx[i] = random(-64, 64);
      sy[i] = random(-32, 32);
      sz[i] = random(4, 64);
    }
    init = true;
  }

  float speed = 1.6f + sin(millis() / 2500.0f) * 0.5f;
  for (int i = 0; i < 36; i++) {
    float oldZ = sz[i];
    sz[i] -= speed;
    if (sz[i] <= 1.5f) {
      sx[i] = random(-64, 64);
      sy[i] = random(-32, 32);
      sz[i] = 64.0f;
      oldZ = 64.0f;
    }

    int x1 = 64 + (int)((sx[i] / sz[i]) * 42.0f);
    int y1 = 36 + (int)((sy[i] / sz[i]) * 42.0f);
    int x0 = 64 + (int)((sx[i] / oldZ) * 42.0f);
    int y0 = 36 + (int)((sy[i] / oldZ) * 42.0f);

    if (x1 >= 0 && x1 < 128 && y1 >= 11 && y1 < 64) {
      display.drawLine(x0, y0, x1, y1, C_WHITE);
      if (sz[i] < 18.0f) {
        display.fillCircle(x1, y1, 1, C_WHITE);
      }
    }
  }
}

// Вспомогательная проверка клетки для умной змейки
bool isSnakeCellBlocked(int x, int y, const int8_t* sx, const int8_t* sy, int len) {
  if (x < 1 || x > 30 || y < 3 || y > 14) return true;
  for (int i = 0; i < len - 1; i++) {
    if (sx[i] == x && sy[i] == y) return true;
  }
  return false;
}

// Подсчёт глубины свободного пространства через волновой обход (BFS)
int countSnakeFreeSpace(int startX, int startY, const int8_t* sx, const int8_t* sy, int len) {
  uint8_t visited[32][16] = {0};
  int8_t qx[32], qy[32];
  int head = 0, tail = 0;
  qx[tail] = startX; qy[tail] = startY; tail++;
  visited[startX][startY] = 1;
  int count = 0;
  const int dx[4] = { 1, -1, 0, 0 };
  const int dy[4] = { 0, 0, 1, -1 };

  while (head < tail && count < 28) {
    int cx = qx[head], cy = qy[head];
    head++;
    count++;
    for (int d = 0; d < 4; d++) {
      int nx = cx + dx[d], ny = cy + dy[d];
      if (nx < 1 || nx > 30 || ny < 3 || ny > 14) continue;
      if (visited[nx][ny]) continue;
      if (isSnakeCellBlocked(nx, ny, sx, sy, len)) continue;
      visited[nx][ny] = 1;
      if (tail < 32) {
        qx[tail] = nx; qy[tail] = ny; tail++;
      }
    }
  }
  return count;
}

// 3. Умная Змейка с обходом тупиков (BFS Space Evaluation)
void runSaverSnake() {
  static int8_t sx[40], sy[40];
  static int len = 5, ax = 16, ay = 8;
  static bool init = false;
  static unsigned long lastStep = 0;

  if (!init) {
    len = 5;
    for (int i = 0; i < len; i++) { sx[i] = 10 - i; sy[i] = 8; }
    ax = random(2, 29); ay = random(4, 14);
    init = true;
  }

  if (millis() - lastStep > 75) {
    lastStep = millis();
    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    int bestD = -1;
    int bestScore = -99999;

    for (int d = 0; d < 4; d++) {
      int nx = sx[0] + dx[d];
      int ny = sy[0] + dy[d];
      if (isSnakeCellBlocked(nx, ny, sx, sy, len)) continue;

      int freeCells = countSnakeFreeSpace(nx, ny, sx, sy, len);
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
      if (len < 36) len++;
      for (int attempt = 0; attempt < 25; attempt++) {
        int tx = random(2, 29), ty = random(4, 14);
        if (!isSnakeCellBlocked(tx, ty, sx, sy, len)) {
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

  display.fillCircle(ax * 4 + 2, ay * 4 + 2, 2, C_WHITE);
  display.drawPixel(ax * 4 + 2, ay * 4 - 1, C_WHITE);

  for (int i = 0; i < len; i++) {
    if (i == 0) display.fillRoundRect(sx[i] * 4, sy[i] * 4, 4, 4, 1, C_WHITE);
    else display.fillRect(sx[i] * 4, sy[i] * 4, 3, 3, C_WHITE);
  }
}

// =========================================================================
// ПРОШИВКА AGUSHA V6.3 — БЛОК 15Б (ЧАСТЬ 1/2): УМНЫЙ ДИНОЗАВР И ТЕТРИС
// =========================================================================
// 4. Умный Динозаврик Google (Dino Runner AI с расчётом скорости и птеродактилями)
void runSaverGameOfLife() {
  static float dinoY = 44.0f, vy = 0.0f;
  static float obsX = 128.0f;
  static int obsW = 6, obsH = 12, obsType = 0, score = 0;
  const int groundY = 58;

  float speed = 2.4f + min(1.4f, (float)score * 0.03f);
  // Расчёт безопасной дистанции прыжка под текущую скорость и ширину препятствия
  float jumpTriggerDist = 18.0f + speed * 8.5f + obsW * 0.6f;

  if (dinoY >= groundY - 14 && obsType == 0 && obsX > 18.0f && obsX < jumpTriggerDist) {
    vy = -5.7f;
  }

  vy += 0.44f;
  dinoY += vy;
  if (dinoY >= groundY - 14) {
    dinoY = groundY - 14;
    vy = 0.0f;
  }

  obsX -= speed;
  if (obsX < -14.0f) {
    obsX = 128.0f + random(12, 42);
    obsType = (score > 4 && random(0, 4) == 0) ? 1 : 0; // Иногда летит высокий птеродактиль
    if (obsType == 0) {
      obsW = random(5, 11);
      obsH = random(9, 15);
    } else {
      obsW = 10;
      obsH = 6;
    }
    score = (score + 1) % 999;
  }

  // Линия земли и бегущая пыль
  display.drawFastHLine(2, groundY, 124, C_WHITE);
  int dustX = 128 - ((millis() / 9) % 128);
  display.drawFastHLine(dustX, groundY + 2, 5, C_WHITE);

  int cx = (int)obsX;
  if (obsType == 0) {
    // Кактус
    display.fillRect(cx, groundY - obsH, obsW, obsH, C_WHITE);
    display.fillRect(cx - 2, groundY - obsH + 3, 2, 5, C_WHITE);
    display.fillRect(cx + obsW, groundY - obsH + 5, 2, 4, C_WHITE);
  } else {
    // Птеродактиль сверху (динозавр пробегает под ним)
    int py = 32;
    bool wingUp = ((millis() / 140) % 2 == 0);
    display.fillRect(cx + 2, py + 2, 7, 3, C_WHITE);
    display.drawPixel(cx, py + 3, C_WHITE);
    if (wingUp) display.fillTriangle(cx + 3, py + 2, cx + 7, py + 2, cx + 5, py - 3, C_WHITE);
    else        display.fillTriangle(cx + 3, py + 5, cx + 7, py + 5, cx + 5, py + 9, C_WHITE);
  }

  // Динозаврик (14x14)
  int dx = 16, dy = (int)dinoY;
  display.fillRect(dx + 4, dy, 8, 6, C_WHITE);
  display.drawPixel(dx + 9, dy + 1, C_BG);
  display.fillRect(dx + 2, dy + 5, 7, 7, C_WHITE);
  display.drawLine(dx - 1, dy + 7, dx + 2, dy + 10, C_WHITE);
  bool step = ((millis() / 100) % 2 == 0);
  if (dinoY < groundY - 15 || step) {
    display.drawFastVLine(dx + 3, dy + 12, 3, C_WHITE);
    display.drawFastVLine(dx + 7, dy + 12, 2, C_WHITE);
  } else {
    display.drawFastVLine(dx + 3, dy + 12, 2, C_WHITE);
    display.drawFastVLine(dx + 7, dy + 12, 3, C_WHITE);
  }

  display.setFont(NULL);
  display.setTextSize(1);
  display.setTextColor(C_WHITE);
  display.setCursor(104, 14);
  display.print(score);
}

// 5. Умный Тетрис (7 фигур, повороты и оценка лучшей позиции)
const uint16_t TETRIS_SHAPES[7][4] = {
  { 0x0F00, 0x2222, 0x00F0, 0x4444 }, // I
  { 0x6600, 0x6600, 0x6600, 0x6600 }, // O
  { 0x0E40, 0x4C40, 0x4E00, 0x4640 }, // T
  { 0x0E80, 0xC440, 0x2E00, 0x4460 }, // L
  { 0x0E20, 0x44C0, 0x8E00, 0x6440 }, // J
  { 0x06C0, 0x8C40, 0x06C0, 0x8C40 }, // S
  { 0x0C60, 0x4C80, 0x0C60, 0x4C80 }  // Z
};

bool tetrisCollides(const uint8_t well[12][10], int piece, int rot, int px, int py) {
  uint16_t mask = TETRIS_SHAPES[piece][rot & 3];
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (mask & (0x8000 >> (r * 4 + c))) {
        int wx = px + c;
        int wy = py + r;
        if (wx < 0 || wx >= 10 || wy >= 12) return true;
        if (wy >= 0 && well[wy][wx]) return true;
      }
    }
  }
  return false;
}

void runSaverTetris() {
  static uint8_t well[12][10];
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

    // Перебираем все 4 поворота и все горизонтальные позиции
    int bestScore = -999999;
    targetRot = 0;
    targetX = 3;

    for (int rot = 0; rot < 4; rot++) {
      for (int x = -2; x < 10; x++) {
        if (tetrisCollides(well, curPiece, rot, x, 0)) continue;
        int y = 0;
        while (!tetrisCollides(well, curPiece, rot, x, y + 1)) y++;

        uint8_t temp[12][10];
        memcpy(temp, well, sizeof(temp));
        uint16_t mask = TETRIS_SHAPES[curPiece][rot];
        for (int r = 0; r < 4; r++) {
          for (int c = 0; c < 4; c++) {
            if (mask & (0x8000 >> (r * 4 + c))) {
              int wy = y + r, wx = x + c;
              if (wy >= 0 && wy < 12 && wx >= 0 && wx < 10) temp[wy][wx] = 1;
            }
          }
        }

        int linesCleared = 0;
        for (int r = 0; r < 12; r++) {
          bool full = true;
          for (int c = 0; c < 10; c++) if (!temp[r][c]) full = false;
          if (full) linesCleared++;
        }

        int holes = 0, aggHeight = 0;
        for (int c = 0; c < 10; c++) {
          bool blockFound = false;
          for (int r = 0; r < 12; r++) {
            if (temp[r][c]) {
              if (!blockFound) { aggHeight += (12 - r); blockFound = true; }
            } else if (blockFound) {
              holes++;
            }
          }
        }

        int score = linesCleared * 120 - aggHeight * 4 - holes * 28 + y * 3;
        if (score > bestScore) {
          bestScore = score;
          targetRot = rot;
          targetX = x;
        }
      }
    }
  }

  if (millis() - lastStep > 70) {
    lastStep = millis();
    if (curRot != targetRot) {
      int nextRot = (curRot + 1) & 3;
      if (!tetrisCollides(well, curPiece, nextRot, curX, curY)) curRot = nextRot;
    }
    if (curX < targetX && !tetrisCollides(well, curPiece, curRot, curX + 1, curY)) curX++;
    else if (curX > targetX && !tetrisCollides(well, curPiece, curRot, curX - 1, curY)) curX--;

    if (!tetrisCollides(well, curPiece, curRot, curX, curY + 1)) {
      curY++;
    } else {
      uint16_t mask = TETRIS_SHAPES[curPiece][curRot];
      for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
          if (mask & (0x8000 >> (r * 4 + c))) {
            int wy = curY + r, wx = curX + c;
            if (wy >= 0 && wy < 12 && wx >= 0 && wx < 10) well[wy][wx] = 1;
          }
        }
      }
      // Удаляем заполненные линии
      for (int r = 11; r >= 0; r--) {
        bool full = true;
        for (int c = 0; c < 10; c++) if (!well[r][c]) full = false;
        if (full) {
          for (int rr = r; rr > 0; rr--) memcpy(well[rr], well[rr - 1], 10);
          memset(well[0], 0, 10);
          r++;
        }
      }
      // Очистка при достижении верха
      for (int c = 0; c < 10; c++) {
        if (well[1][c]) { memset(well, 0, sizeof(well)); break; }
      }
      needNewPiece = true;
    }
  }

  int ox = 44, oy = 14;
  display.drawRect(ox - 2, oy - 1, 44, 50, C_WHITE);
  for (int r = 0; r < 12; r++) {
    for (int c = 0; c < 10; c++) {
      if (well[r][c]) display.fillRect(ox + c * 4, oy + r * 4, 3, 3, C_WHITE);
    }
  }
  uint16_t mask = TETRIS_SHAPES[curPiece][curRot];
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (mask & (0x8000 >> (r * 4 + c))) {
        int wy = curY + r, wx = curX + c;
        if (wy >= 0 && wy < 12 && wx >= 0 && wx < 10) {
          display.fillRect(ox + wx * 4, oy + wy * 4, 3, 3, C_WHITE);
        }
      }
    }
  }
}
// =========================================================================
// ПРОШИВКА AGUSHA V6.3 — БЛОК 15Б (ЧАСТЬ 2/2): УМНЫЙ ПОНГ, 3D-КУБ И ДИСПЕТЧЕР
// =========================================================================
// 6. Умный Понг двух ИИ (прогноз отскоков от бортов + угловые удары)
void runSaverPong() {
  static float bx = 64.0f, by = 36.0f, vx = 2.1f, vy = 1.3f;
  static float p1 = 30.0f, p2 = 30.0f;
  static float aimOff1 = 0.0f, aimOff2 = 0.0f;
  static int s1 = 0, s2 = 0;

  // Прогнозируем точку прилёта мяча по оси Y для левой или правой ракетки
  float targetY1 = 30.0f;
  float targetY2 = 30.0f;

  if (vx < 0.0f) {
    float sx = bx, sy = by, svy = vy;
    while (sx > 8.0f) {
      sx += vx;
      sy += svy;
      if (sy <= 12.0f) { sy = 12.0f; svy = -svy; }
      if (sy >= 61.0f) { sy = 61.0f; svy = -svy; }
    }
    targetY1 = sy - 7.0f + aimOff1;
    targetY2 = 30.0f;
  } else {
    float sx = bx, sy = by, svy = vy;
    while (sx < 120.0f) {
      sx += vx;
      sy += svy;
      if (sy <= 12.0f) { sy = 12.0f; svy = -svy; }
      if (sy >= 61.0f) { sy = 61.0f; svy = -svy; }
    }
    targetY2 = sy - 7.0f + aimOff2;
    targetY1 = 30.0f;
  }

  float d1 = constrain(targetY1, 12.0f, 48.0f) - p1;
  float d2 = constrain(targetY2, 12.0f, 48.0f) - p2;
  float maxPadSpd = 2.6f;
  p1 += constrain(d1, -maxPadSpd, maxPadSpd);
  p2 += constrain(d2, -maxPadSpd, maxPadSpd);

  bx += vx;
  by += vy;
  if (by <= 12.0f) { by = 12.0f; vy = fabs(vy); }
  if (by >= 61.0f) { by = 61.0f; vy = -fabs(vy); }

  if (bx <= 8.0f && by >= p1 - 2.0f && by <= p1 + 16.0f && vx < 0.0f) {
    vx = fabs(vx);
    float hitNorm = (by - (p1 + 7.0f)) / 7.0f;
    vy = hitNorm * 2.1f;
    if (fabs(vy) < 0.6f) vy = (vy >= 0 ? 0.7f : -0.7f);
    aimOff1 = random(-4, 5);
  }
  if (bx >= 120.0f && by >= p2 - 2.0f && by <= p2 + 16.0f && vx > 0.0f) {
    vx = -fabs(vx);
    float hitNorm = (by - (p2 + 7.0f)) / 7.0f;
    vy = hitNorm * 2.1f;
    if (fabs(vy) < 0.6f) vy = (vy >= 0 ? 0.7f : -0.7f);
    aimOff2 = random(-4, 5);
  }

  if (bx < 2.0f)  { s2++; bx = 64.0f; by = 36.0f; vx = 2.1f; vy = (random(0, 2) ? 1.2f : -1.2f); }
  if (bx > 126.0f){ s1++; bx = 64.0f; by = 36.0f; vx = -2.1f; vy = (random(0, 2) ? 1.2f : -1.2f); }
  if (s1 > 9 || s2 > 9) { s1 = 0; s2 = 0; }

  for (int y = 12; y < 63; y += 6) display.drawFastVLine(64, y, 3, C_WHITE);
  display.fillRect(4, (int)p1, 3, 14, C_WHITE);
  display.fillRect(121, (int)p2, 3, 14, C_WHITE);
  display.fillCircle((int)bx, (int)by, 2, C_WHITE);
  display.setFont(NULL); display.setTextSize(1); display.setTextColor(C_WHITE);
  display.setCursor(52, 14); display.print(s1);
  display.setCursor(71, 14); display.print(s2);
}

// 7. 3D-Куб в пространстве (Wireframe 3D Cube для 128x64)
void runSaver3DCube() {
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
    px[i] = 64 + (int)((x1 * 64.0f) / z2);
    py[i] = 36 + (int)((y2 * 64.0f) / z2);
  }
  const int e[12][2] = {{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
  for (int i = 0; i < 12; i++) {
    display.drawLine(px[e[i][0]], py[e[i][0]], px[e[i][1]], py[e[i][1]], C_WHITE);
  }
}

void drawScreensaverMode() {
  unsigned long now = millis();
  int holidayCode = getHolidayScreenCode();
  int totalSavers = (holidayCode > 0) ? 9 : 8;

  if (screensaverType >= totalSavers || screensaverType < 0) {
    screensaverType = getNextUniqueSaver(totalSavers);
  }
  if (now - lastScreensaverSwitch > 120000UL) {
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(totalSavers);
  }

  if (screensaverType == 0) runSaverArkanoid();
  else if (screensaverType == 1) runSaverChess();
  else if (screensaverType == 2) runSaverSolitaire();
  else if (screensaverType == 3) runSaverSnake();
  else if (screensaverType == 4) runSaverGameOfLife();
  else if (screensaverType == 5) runSaverTetris();
  else if (screensaverType == 6) runSaverPong();
  else if (screensaverType == 7) runSaver3DCube();
  else {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    const char* hTxt = "С ПРАЗДНИКОМ!";
    if (holidayCode == 1)      hTxt = "С НОВЫМ ГОДОМ!";
    else if (holidayCode == 5) hTxt = "С РОЖДЕСТВОМ!";
    else if (holidayCode == 2) hTxt = "С 23 ФЕВРАЛЯ!";
    else if (holidayCode == 3) hTxt = "С 8 МАРТА!";
    else if (holidayCode == 4) hTxt = "С ДНЁМ ПОБЕДЫ!";
    else if (holidayCode == 6) hTxt = "С ДНЁМ РОССИИ!";
    else if (holidayCode == 7) hTxt = "С ДР, AGUSHA!";

    int fwPhase = (now / 45) % 16;
    for (int b = 0; b < 3; b++) {
      int fx = 24 + b * 40, fy = 22 + (b % 2) * 5;
      for (int a = 0; a < 8; a++) {
        float ang = a * 0.785f;
        display.drawPixel(fx + (int)(cos(ang) * fwPhase), fy + (int)(sin(ang) * fwPhase), C_WHITE);
      }
    }
    int tw = u8g2_for_adafruit_gfx.getUTF8Width(hTxt);
    u8g2_for_adafruit_gfx.setCursor((128 - tw) / 2, 52);
    u8g2_for_adafruit_gfx.print(hTxt);
  }

  // Верхняя строка времени и даты поверх любого скринсейвера
  struct tm tSaver;
  if (getFastLocalTime(&tSaver)) {
    char saverTimeStr[6], saverDateStr[12];
    sprintf(saverTimeStr, "%02d:%02d", tSaver.tm_hour, tSaver.tm_min);
    sprintf(saverDateStr, "%02d.%02d.%04d", tSaver.tm_mday, tSaver.tm_mon + 1, tSaver.tm_year + 1900);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(2, 9);  u8g2_for_adafruit_gfx.print(saverTimeStr);
    u8g2_for_adafruit_gfx.setCursor(66, 9); u8g2_for_adafruit_gfx.print(saverDateStr);
  }

}

// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 16.1 ИЗ 20: ВЕБ-ПУЛЬТ В PROGMEM (1/2)
// =========================================================================
const char WEB_HEAD[] PROGMEM = R"rawliteral(<!DOCTYPE html><html lang='ru'><head>
<meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>Agusha V6.2 App</title><style>
body{font-family:sans-serif;background:#0f172a;color:#f8fafc;margin:0;padding:12px;max-width:480px;margin:auto}
h2{text-align:center;color:#38bdf8;margin:4px 0 12px}
.card{background:#1e293b;border-radius:12px;padding:12px;margin-bottom:10px}
.title{font-size:11px;text-transform:uppercase;color:#94a3b8;margin-bottom:8px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.grid3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
button{background:#334155;color:#fff;border:none;padding:11px 6px;border-radius:9px;font-size:13px;font-weight:bold;cursor:pointer}
button:active{background:#0284c7}
.accent{background:#0284c7}.tama{background:#059669}.mute{background:#b45309}.danger{background:#be123c}
.row{display:flex;gap:8px;margin-bottom:8px}
input,select,textarea{flex:1;padding:10px;border-radius:9px;border:1px solid #475569;background:#0f172a;color:#fff;font-size:14px;width:100%;box-sizing:border-box}
textarea{min-height:56px;resize:vertical}
.send-btn{width:100%;padding:12px;font-size:15px;margin-top:6px}
#reply{margin-top:8px;padding:10px;border-radius:9px;background:#0f172a;border:1px solid #334155;font-size:14px;color:#e0f2fe;min-height:42px;white-space:pre-wrap;word-wrap:break-word}
.err-box{margin-top:8px;padding:9px;border-radius:9px;background:#450a0a;border:1px solid #ef4444;color:#fecaca;font-size:13px;display:none}
.st-txt{margin-top:6px;font-size:13px;color:#38bdf8}
</style></head><body><h2>Agusha V6.2</h2>
<div class='card'><div class='title'>Чат с Agusha</div>
<textarea id='msg' placeholder='Напишите вопрос для Agusha...' onkeydown="if(event.key==='Enter'&&!event.shiftKey){event.preventDefault();sendChat();}"></textarea>
<button class='accent send-btn' onclick='sendChat()'>Отправить сообщение</button>
<div id='reply'>)rawliteral";

const char WEB_MID[] PROGMEM = R"rawliteral(</div><div id='aiErrBox' class='err-box'></div></div>
<div class='card'><div class='title'>Цифровой Кактус Agusha (Экран 6)</div><div class='grid3'>
<button class='accent' onclick="cmd('c_wat=1')">Полить (Вода)</button>
<button class='tama' onclick="cmd('c_lgt=1')">Фитолампа</button>
<button class='tama' onclick="cmd('c_car=1')">Витамины</button>
</div></div>
<div class='card'><div class='title'>API-ключ нейросети (ИИ)</div><div class='row'><select id='prov' onchange='loadProvKey()'>
<option value='0'>Z.ai GLM-4.5-Flash (Бесплатно)</option>
<option value='3'>GigaChat (Сбер)</option>
<option value='1'>DeepSeek</option>
<option value='2'>Alibaba Qwen</option>
</select></div><div class='row'><input id='apikey' type='text' placeholder='Вставьте API-ключ...'>
<button class='tama' style='width:auto;padding:0 14px' onclick='saveKey()'>Сохранить</button></div><div id='keyStatus' class='st-txt'></div></div>
<div class='card'><div class='title'>Глаза, бузер, яркость и тач</div><div class='grid'>
<button class='accent' onclick="cmd('mood=1')">Сменить глаза</button>
<button class='accent' onclick="cmd('sound=1')">Мелодия (15 шт)</button>
<button class='accent' onclick="cmd('bright=1')">Яркость экрана</button>
<button id='muteBtn' class='tama' onclick='toggleMute()'>Звук: ВКЛ/ВЫКЛ</button>
<button id='touchBtn' class='tama' style='grid-column:span 2' onclick='toggleTouch()'>Тач-кнопка: ВКЛ/ВЫКЛ</button>
</div></div>)rawliteral";
// =========================================================================
// ПРОШИВКА AGUSHA V6.4 — БЛОК 16.2 ИЗ 20: ВЕБ-ПУЛЬТ В PROGMEM (2/2)
// =========================================================================
const char WEB_TAIL[] PROGMEM = R"rawliteral(<div class='card'><div class='title'>Все 16 экранов и умные скринсейверы</div><div class='grid3'>
<button onclick="cmd('page=0')">0. Глаза</button>
<button onclick="cmd('page=1')">1. Часы</button>
<button onclick="cmd('page=2')">2. Погода (5)</button>
<button class='accent' onclick="cmd('joke=1')">3. Шутка ИИ</button>
<button class='accent' onclick="cmd('cat=1')">4. Пиксель-арт</button>
<button class='accent' onclick="cmd('rps=1')">5. Игра К-Н-Б</button>
<button class='tama' onclick="cmd('page=6')">6. Кактус</button>
<button onclick="cmd('page=7')">7. Календарь</button>
<button onclick="cmd('d6=1')">8. Кубик D6</button>
<button onclick="cmd('coin=1')">9. Монетка</button>
<button onclick="cmd('dpoly=1')">10. D12 / D20</button>
<button class='accent' onclick="cmd('page=11')">11. Валюты</button>
<button class='accent' onclick="cmd('page=12')">12. Фазы Луны</button>
<button class='accent' onclick="cmd('page=13')">13. Какой день</button>
<button class='accent' onclick="cmd('page=14')">14. Солнце</button>
<button class='tama' onclick="cmd('page=15')">15. Система</button>
<button class='accent' onclick="cmd('page=16')">16. Открытка</button>

<button class='tama' style='grid-column:span 2' onclick="cmd('saver=1')">Умная заставка (8 игр)</button>
</div></div>
<div class='card'><div class='title'>Свой рисунок для ИИ</div>
<div class='row'><input id='artPromptIn' placeholder='Что нарисовать? (сова, меч, череп)'></div>
<button class='accent' style='width:100%' onclick='genCustomArt()'>Нарисовать на экране</button></div>
<div class='card'><div class='title'>Характер Agusha (7 режимов)</div><div class='grid3'>
<button class='tama' onclick="cmd('char=0')">Дружелюбный</button>
<button class='tama' onclick="cmd('char=1')">Весельчак</button>
<button class='tama' onclick="cmd('char=2')">Ворчун</button>
<button class='tama' onclick="cmd('char=3')">Соня</button>
<button class='tama' onclick="cmd('char=4')">Киборг</button>
<button class='tama' onclick="cmd('char=5')">Романтик</button>
</div><div style='margin-top:8px'>
<button class='tama' style='width:100%' onclick="cmd('char=6')">Agusha (10 фирменных мордочек)</button>
</div></div>
<div class='card'><div class='title'>Город и погода</div>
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
<div class='card'><div class='title'>Настройка Wi-Fi</div>
<div class='row'><button class='tama' style='width:100%' onclick='scanWifi()'>Найти сети Wi-Fi</button></div>
<div class='row'><select id='wifiList' onchange='pickWifi()' style='display:none'></select></div>
<div class='row'><input id='wifiSsidIn' placeholder='Имя сети Wi-Fi (или выберите выше)'></div>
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
function updateAiUi(d){let rep=document.getElementById('reply');let eb=document.getElementById('aiErrBox');if(d.text&&rep.innerText!==d.text)rep.innerText=d.text;if(d.error&&d.error.length>0){eb.style.display='block';eb.innerText='Ошибка ИИ: '+d.error;}else{eb.style.display='none';eb.innerText='';}}
async function sendChat(){let m=document.getElementById('msg').value.trim();if(!m)return;let rep=document.getElementById('reply');let eb=document.getElementById('aiErrBox');isWaitingChat=true;rep.innerText='Agusha думает...';eb.style.display='none';document.getElementById('msg').value='';await fetch('/chat?text='+encodeURIComponent(m),{cache:'no-store'});for(let i=0;i<22;i++){await new Promise(r=>setTimeout(r,1000));let d=await(await fetch('/status?t='+Date.now(),{cache:'no-store'})).json();if(!d.busy){updateAiUi(d);break;}}isWaitingChat=false;}
async function loadProvKey(){let p=document.getElementById('prov').value;document.getElementById('keyStatus').innerText='Загружаю...';let k=await(await fetch('/getkey?prov='+p,{cache:'no-store'})).text();document.getElementById('apikey').value=k;document.getElementById('keyStatus').innerText=k?'Ключ загружен':'Ключ не задан';}
async function saveKey(){let k=document.getElementById('apikey').value.trim();let p=document.getElementById('prov').value;document.getElementById('keyStatus').innerText='Сохраняю...';let r=await fetch('/savekey?prov='+p+'&key='+encodeURIComponent(k),{cache:'no-store'});document.getElementById('keyStatus').innerText=await r.text();}
async function scanWifi(){document.getElementById('wifiStatus').innerText='Сканирую эфир (3 сек)...';try{let r=await(await fetch('/scanwifi?t='+Date.now(),{cache:'no-store'})).json();let sel=document.getElementById('wifiList');sel.innerHTML='<option value="">-- Выберите сеть ('+r.length+') --</option>';r.forEach(n=>{let o=document.createElement('option');o.value=n.s;o.text=n.s+' ('+n.r+' dBm)';sel.appendChild(o);});sel.style.display='block';document.getElementById('wifiStatus').innerText='Найдено сетей: '+r.length;}catch(e){document.getElementById('wifiStatus').innerText='Ошибка поиска сетей';}}
function pickWifi(){let v=document.getElementById('wifiList').value;if(v)document.getElementById('wifiSsidIn').value=v;}
async function saveWifi(){let s=document.getElementById('wifiSsidIn').value.trim();let p=document.getElementById('wifiPassIn').value;if(!s)return;document.getElementById('wifiStatus').innerText='Сохранено! Перезагрузка...';try{await fetch('/savewifi?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(p),{cache:'no-store'});}catch(e){}}
function resetWifi(){if(confirm('Сбросить Wi-Fi?'))fetch('/cmd?resetwifi=1',{cache:'no-store'});}
window.onload=async()=>{document.getElementById('prov').value=')rawliteral";

// Отдача веб-пульта напрямую из Flash PROGMEM (0 байт фрагментации RAM)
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
// ПРОШИВКА AGUSHA V6.4 — БЛОК 16.3 ИЗ 20: ОБРАБОТЧИКИ ВЕБ-ПУЛЬТА
// =========================================================================
bool pendingJokeRequest = false;
bool pendingCatArtRequest = false;
bool touchLocked = false;

void setOledContrast(bool isHigh) {
  highBrightness = isHigh;
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(highBrightness ? 0xCF : 0x05);
}

void handleWebCmd() {
  unsigned long now = millis();
  lastUserInteraction = now;
  autoScreensaverActive = false;
  server.sendHeader("Connection", "close");

  if (server.hasArg("page")) {
    int p = server.arg("page").toInt();
    if (p >= 0 && p < TOTAL_PAGES) {
      if (currentPage == 1 && p == 1) clockSubPage = (clockSubPage + 1) % 2;
      else if (currentPage == 2 && p == 2) weatherSubPage = (weatherSubPage + 1) % 5;
      else if (currentPage == 7 && p == 7) calMonthOffset = (calMonthOffset + 1) % 12;
      else if (currentPage == 11 && p == 11) rateUsdRub = 0.0;
      else if (currentPage == 14 && p == 14) sunSubPage = (sunSubPage + 1) % 2;
      else { currentPage = p; clockSubPage = 0; weatherSubPage = 0; calMonthOffset = 0; sunSubPage = 0; }
      playTapSound();
    }
  }
  if (server.hasArg("mood")) {
    currentPage = 0;
    currentMood = getNextCharacterMood();
    affectionLevel = min(100, affectionLevel + 5);
    saveAffection();
    playTapSound();
  }
  if (server.hasArg("char")) {
    currentPage = 0;
    setRobotCharacter(server.arg("char").toInt());
    charBannerUntil = now + 2500UL;
    playHappySound();
  }
  if (server.hasArg("sound")) {
    playRandomMelody();
  }
  if (server.hasArg("bright")) {
    setOledContrast(!highBrightness);
    playTapSound();
  }
  if (server.hasArg("mute")) {
    soundMuted = !soundMuted;
    prefs.begin("kotbaton", false);
    prefs.putBool("muted", soundMuted);
    prefs.end();
    if (!soundMuted) playTapSound();
    server.send(200, "text/plain", soundMuted ? "MUTED" : "UNMUTED");
    return;
  }
  if (server.hasArg("touch")) {
    touchLocked = !touchLocked;
    tapCounter = 0;
    playTapSound();
    server.send(200, "text/plain", touchLocked ? "LOCKED" : "UNLOCKED");
    return;
  }
  if (server.hasArg("c_wat")) { currentPage = 6; waterCactus(); }
  if (server.hasArg("c_lgt")) { currentPage = 6; boostCactusLight(); }
  if (server.hasArg("c_car")) { currentPage = 6; fertilizeCactus(); }

  if (server.hasArg("joke"))  { currentPage = 3; pendingJokeRequest = true; aiThought = "Генерирую шутку..."; playTapSound(); }
  if (server.hasArg("cat"))   { currentPage = 4; pendingCustomArtPrompt = ""; pendingCatArtRequest = true; playTapSound(); }
  if (server.hasArg("rps"))   { startRpsGame(); }
  if (server.hasArg("d6"))    { rollDiceD6(); }
  if (server.hasArg("coin"))  { flipCoin(); }
  if (server.hasArg("dpoly")) { rollDicePoly(false); }
  if (server.hasArg("dpoly_sw")) rollDicePoly(true);
  if (server.hasArg("saver")) {
    autoScreensaverActive = true;
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(getHolidayScreenCode() > 0 ? 9 : 8);
    playTapSound();
  }
  if (server.hasArg("resetwifi")) {
    prefs.begin("kotbaton", false);
    prefs.remove("ssid");
    prefs.remove("pass");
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
  autoScreensaverActive = false;
  server.sendHeader("Connection", "close");
  if (server.hasArg("text")) {
    pendingChatText = server.arg("text");
    pendingChatText.trim();
    if (pendingChatText.length() > 0) {
      pendingChatRequest = true;
      currentPage = 3;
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
  autoScreensaverActive = false;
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
    city = newCity;
    if (newTz.length() > 0) tzString = newTz;
    cachedCoordsCity = "";
    saveConfig(wifiSsid, wifiPass, city, tzString);
    setenv("TZ", tzString.c_str(), 1); tzset();
    getWeatherAndForecast();
    lastWeatherUpdate = millis();
    currentPage = 2; weatherSubPage = 0; autoScreensaverActive = false; lastUserInteraction = millis();
    playHappySound();
    server.send(200, "text/plain; charset=utf-8", "Город: " + city + " (" + tzString + ")");
  } else {
    server.send(400, "text/plain; charset=utf-8", "Пустой город");
  }
}

void handleScanWifi() {
  server.sendHeader("Connection", "close");
  int n = WiFi.scanNetworks(false, false);
  JSONVar arr;
  int idx = 0;
  for (int i = 0; i < n && idx < 20; i++) {
    String s = WiFi.SSID(i);
    if (s.length() > 0) {
      arr[idx]["s"] = s;
      arr[idx]["r"] = WiFi.RSSI(i);
      idx++;
    }
  }
  WiFi.scanDelete();
  server.send(200, "application/json", JSON.stringify(arr));
}

void handleSaveWifi() {
  server.sendHeader("Connection", "close");
  String s = server.hasArg("ssid") ? server.arg("ssid") : "";
  String p = server.hasArg("pass") ? server.arg("pass") : "";
  s.trim();
  if (s.length() > 0) {
    saveConfig(s, p, city, tzString);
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

// =========================================================================
// ПРОШИВКА AGUSHA V6.6 — БЛОК 16.4 ИЗ 20: СЕНСОР, ПАСХАЛКИ И ПРОБУЖДЕНИЕ
// =========================================================================
unsigned long superCatUntil = 0;
bool diagScreenActive = false;
String activeFortune = "";
unsigned long fortuneUntil = 0;

const char* const cookieFortunes[15] PROGMEM = {
  "Сегодня тебе крупно повезёт!",
  "Жди приятный сюрприз вечером.",
  "Самое время выпить вкусный чай!",
  "Твоя идея сработает на 100%.",
  "Agusha одобряет твои планы, мяу!",
  "Сегодня день удачных покупок.",
  "Не забудь хорошо отдохнуть!",
  "Скоро придут отличные новости.",
  "Звёзды говорят: пора действовать!",
  "Удача сегодня на твоей стороне.",
  "Тебя ждёт весёлая встреча.",
  "Сделай паузу и улыбнись миру!",
  "Сегодня ты найдёшь то, что искал.",
  "Отличный день для новых побед!",
  "Погладь Agusha — и всё сложится!"
};

void drawDiagnosticsOverlay() {
  display.fillRect(2, 2, 124, 60, C_BG);
  display.drawRoundRect(2, 2, 124, 60, 4, C_WHITE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(16, 12);
  u8g2_for_adafruit_gfx.print("РЕНТГЕН ESP32-C3");

  float chipTemp = temperatureRead();
  unsigned long upSec = millis() / 1000UL;
  int rssi = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;

  u8g2_for_adafruit_gfx.setCursor(6, 24); u8g2_for_adafruit_gfx.print("CPU: " + String(chipTemp, 1) + "C  160МГц");
  u8g2_for_adafruit_gfx.setCursor(6, 36); u8g2_for_adafruit_gfx.print("RAM: " + String(ESP.getFreeHeap() / 1024) + "КБ  Др:" + String(affectionLevel) + "%");
  u8g2_for_adafruit_gfx.setCursor(6, 48); u8g2_for_adafruit_gfx.print("WiFi:" + (rssi != 0 ? (String(rssi) + "dBm") : "Офл") + " " + String(upSec / 60) + "м");
  u8g2_for_adafruit_gfx.setCursor(18, 59); u8g2_for_adafruit_gfx.print("1 тап: закрыть");
}

void wakeFromScreensaver(unsigned long now) {
  autoScreensaverActive = false;
  currentPage = 0;
  clockSubPage = 0;
  weatherSubPage = 0;
  calMonthOffset = 0;
  sunSubPage = 0;
  lastUserInteraction = now;
  screensaverWakeCount++;

  if (screensaverWakeCount == 1) {
    setRobotCharacter(CHAR_CAT);
  } else {
    int nextChar = getNextUniqueCharacter();
    setRobotCharacter(nextChar);
    charBannerUntil = now + 2400UL;
  }
  playHappySound();
}

void handleSingleTapAction() {
  if (diagScreenActive) {
    diagScreenActive = false;
    playTapSound();
    return;
  }
  if (currentPage == 0) {
    struct tm t;
    if (getFastLocalTime(&t) && t.tm_wday == 5 && t.tm_mday == 13 && random(0, 3) == 0) {
      currentMood = (random(0, 2) == 0) ? MOOD_G_SKULL_CROSS : MOOD_DEVIL;
    } else {
      currentMood = getNextCharacterMood();
    }
    affectionLevel = min(100, affectionLevel + 1);
    saveAffection();
    playTapSound();
  } else if (currentPage == 1)  { clockSubPage = (clockSubPage + 1) % 2; playTapSound(); }
  else if (currentPage == 2)    { weatherSubPage = (weatherSubPage + 1) % 5; playTapSound(); }
  else if (currentPage == 3)    { pendingJokeRequest = true; playTapSound(); }
  else if (currentPage == 4)    { pendingCustomArtPrompt = ""; pendingCatArtRequest = true; playTapSound(); }
  else if (currentPage == 5)    startRpsGame();
  else if (currentPage == 6)    waterCactus();
  else if (currentPage == 7)    { calMonthOffset = (calMonthOffset + 1) % 12; playTapSound(); }
  else if (currentPage == 8)    rollDiceD6();
  else if (currentPage == 9)    flipCoin();
  else if (currentPage == 10)   rollDicePoly(false);
  else if (currentPage == 11)   { rateUsdRub = 0.0; lastRatesUpdate = 0; playTapSound(); }
  else if (currentPage == 14)   { sunSubPage = (sunSubPage + 1) % 2; playTapSound(); }
  else if (currentPage == 16)   { startLivePostcard(postcardSeason + 1); playTapSound(); }
  else playTapSound();
}

void handleDoubleTapAction() {
  if (currentPage == 6) boostCactusLight();
  else if (currentPage == 10) rollDicePoly(true);
  else if (currentPage == 16) {
    postcardNightOverride = isPostcardNightNow() ? 0 : 1;
    playTapSound();
  } else {
    setOledContrast(!highBrightness);
    playTapSound();
  }
}

void handleTripleTapAction() {
  if (currentPage == 6) fertilizeCactus();
  else if (currentPage == 10) {
    activeFortune = String(FPSTR(cookieFortunes[random(0, 15)]));
    fortuneUntil = millis() + 4500UL;
    playSecretMelody();
  } else if (currentPage == 16) {
    postcardNightOverride = -1;
    startLivePostcard(postcardSeason);
    playHappySound();
  } else {
    currentPage = 0;
    setRobotCharacter(robotCharacter + 1);
    charBannerUntil = millis() + 2500UL;
    playHappySound();
  }
}

void processTouchSensor() {
  if (touchLocked) { tapCounter = 0; return; }

  unsigned long now = millis();
  static bool idleLevelKnown = false;
  static int idleLevel = LOW;
  static unsigned long lastDebounceTime = 0;
  static bool prevStableState = false;
  static bool isSuperLongHandled = false;

  int rawRead = digitalRead(TOUCH_PIN);
  if (!idleLevelKnown) { idleLevel = rawRead; idleLevelKnown = true; }

  bool rawPressed = (rawRead != idleLevel);
  if (rawPressed != lastPinState) {
    lastDebounceTime = now;
    lastPinState = rawPressed;
  }
  if ((now - lastDebounceTime) < 45) return;

  bool pinState = rawPressed;
  if (pinState && !prevStableState) {
    pressStartTime = now;
    isLongPressHandled = false;
    isSuperLongHandled = false;
  }

  // Удержание 4 сек: секретный оверлей «Рентген ESP32-C3»
  if (pinState && !isSuperLongHandled && (now - pressStartTime >= 4000UL)) {
    isSuperLongHandled = true;
    diagScreenActive = true;
    autoScreensaverActive = false;
    playR2D2Sound();
  }

  // Удержание 0.8 сек: переключение 17 экранов по кругу
  if (pinState && !isLongPressHandled && (now - pressStartTime >= LONG_PRESS_TIME)) {
    isLongPressHandled = true;
    tapCounter = 0;
    lastUserInteraction = now;

    if (autoScreensaverActive) {
      wakeFromScreensaver(now);
      prevStableState = pinState;
      return;
    }

    currentPage = (currentPage + 1) % TOTAL_PAGES;
    if (currentPage == 1) {
      clockSubPage = 0;
      struct tm tCheck;
      if (getFastLocalTime(&tCheck) && tCheck.tm_hour == 13 && tCheck.tm_min == 37) playR2D2Sound();
    } else if (currentPage == 2)  weatherSubPage = 0;
    else if (currentPage == 5)    rpsSpinning = false;
    else if (currentPage == 7)    calMonthOffset = 0;
    else if (currentPage == 8)    diceD6Spin = false;
    else if (currentPage == 9)    coinSpin = false;
    else if (currentPage == 10)   dicePolySpin = false;
    else if (currentPage == 14)   sunSubPage = 0;
    else if (currentPage == 16)   postcardInitialized = false;

    playTapSound();
  }

  if (!pinState && prevStableState) {
    bool wasTap = !isLongPressHandled && (now - pressStartTime >= 45);
    if (autoScreensaverActive) {
      if (wasTap) wakeFromScreensaver(now);
    } else if (wasTap) {
      tapCounter++;
      lastTapTime = now;
      lastUserInteraction = now;
    }
  }

  if (tapCounter > 0 && !pinState && (now - lastTapTime > DOUBLE_TAP_DELAY)) {
    int count = tapCounter;
    tapCounter = 0;
    if (count >= 5 && currentPage == 0) {
      superCatUntil = millis() + 10000UL;
      currentMood = MOOD_STAR_EYES;
      playBatmanMelody();
    } else if (count == 1) handleSingleTapAction();
    else if (count == 2) handleDoubleTapAction();
    else handleTripleTapAction();
  }
  prevStableState = pinState;
}

}

// =========================================================================
// ПРОШИВКА AGUSHA V6.2 — БЛОК 16.5 ИЗ 20: SETUP() И LOOP()
// =========================================================================
void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());

  pinMode(TOUCH_PIN, INPUT);
  delay(50);

  // ШИМ-канал 0 для пьезобузера (GPIO 3)
  ledcSetup(0, 2000, 8);
  ledcAttachPin(BUZZER_PIN, 0);
  ledcWriteTone(0, 0);

  // Инициализация шины I2C (400 кГц) и OLED-экрана 0.96" 128x64
  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setClock(400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    for (;;) delay(100);
  }
  display.clearDisplay();
  display.display();

  u8g2_for_adafruit_gfx.begin(display);

  leftEye.init(18, 18, 38, 24);
  rightEye.init(72, 18, 38, 24);

  loadConfig();
  loadCactus();
  setRobotCharacter(CHAR_CAT);
  setOledContrast(true);

  if (smartConnectWiFi(false)) {
    configTime(0, 0, ntpServer1, ntpServer2, ntpServer3);
    setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
    tzset();
    MDNS.begin("agusha");
    setupWebServerRoutes();
    showWebAppAddressScreen();
    getWeatherAndForecast();
    lastWeatherUpdate = millis();
  } else if (isOfflineMode) {
    offlineThoughtIdx = getNextUniqueThoughtIdx();
    aiThought = getOfflineThoughtByIdx(offlineThoughtIdx);
  }

  lastUserInteraction = millis();
  lastRandomMood = millis();
}

void loop() {
  unsigned long now = millis();

  // Фоновая попытка переподключения к сохранённому Wi-Fi раз в 10 минут
  static unsigned long lastWifiRetry = 0;
  if (!inConfigMode && isOfflineMode && !wifiSsid.isEmpty() && (now - lastWifiRetry > 600000UL)) {
    lastWifiRetry = now;
    if (smartConnectWiFi(true)) {
      isOfflineMode = false;
      configTime(0, 0, ntpServer1, ntpServer2, ntpServer3);
      setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
      tzset();
      MDNS.begin("agusha");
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

  processTouchSensor();
  updateCactusNeeds();

  // Ночное приглушение яркости OLED-дисплея (21:30 - 06:30)
  static int lastNightState = -1;
  int currentNightState = isSilentNightTime() ? 1 : 0;
  if (currentNightState != lastNightState) {
    lastNightState = currentNightState;
    setOledContrast(currentNightState == 0);
  }

  // Обработка фоновых запросов к нейросети (строго по запросу из чата или по 1 тапу)
  if (pendingChatRequest) {
    String q = pendingChatText;
    pendingChatText = "";
    String prompt = "Ты милый и остроумный настольный робот-питомец Agusha. Ответь коротко (1-2 предложения, без смайлов и разметки) на сообщение: " + q;
    String ans = askAiAssistant(prompt, 10000, true, 260, false);
    if (ans.length() > 0) {
      aiThought = ans;
      currentPage = 3;
      playHappySound();
    } else if (lastAiError.length() > 0) {
      aiThought = "Ошибка ИИ: " + lastAiError;
    }
    pendingChatRequest = false;
    lastUserInteraction = millis();
  }

  if (pendingJokeRequest) {
    fetchAiThought();
    pendingJokeRequest = false;
    lastUserInteraction = millis();
  }

  if (pendingCatArtRequest) {
    String subj = pendingCustomArtPrompt;
    pendingCustomArtPrompt = "";
    fetchAiCatArt(subj);
    pendingCatArtRequest = false;
    lastUserInteraction = millis();
  }

  // Автообновление погоды, воздуха AQI/УФ и магнитных бурь Kp каждые 30 минут
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED && (now - lastWeatherUpdate > 1800000UL)) {
    lastWeatherUpdate = now;
    getWeatherAndForecast();
  }

  // Почасовой мелодичный сигнал в дневное время (в новогодние дни играет «Ёлочка»)
  struct tm tNow;
  if (getFastLocalTime(&tNow)) {
    if (tNow.tm_min == 0 && tNow.tm_sec < 3 && tNow.tm_hour != lastChimeHour) {
      lastChimeHour = tNow.tm_hour;
      int hCode = getHolidayScreenCode();
      if (hCode == 1) playYolochka();
      else playHourlyMelody();
    }
  }

  now = millis();
  unsigned long idleElapsed = (now >= lastUserInteraction) ? (now - lastUserInteraction) : 0;

  // Автовозврат с любых экранов на мордочку Agusha через 35 сек бездействия
  if (!autoScreensaverActive && idleElapsed > 35000UL) {
    if (currentPage != 0 || clockSubPage != 0 || weatherSubPage != 0 || calMonthOffset != 0 || sunSubPage != 0) {
      currentPage = 0;
      clockSubPage = 0;
      weatherSubPage = 0;
      calMonthOffset = 0;
      sunSubPage = 0;
    }
  }

  // Запуск умного скринсейвера через 90 сек бездействия
  if (!autoScreensaverActive && idleElapsed > SCREENSAVER_IDLE_MS) {
    autoScreensaverActive = true;
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(getHolidayScreenCode() > 0 ? 9 : 8);
  }

  // Автосмена выражения глаз на главном экране
  if (!autoScreensaverActive && currentPage == 0 && (now - lastRandomMood > AUTO_EYE_SHUFFLE_MS)) {
    lastRandomMood = now;
    currentMood = getNextCharacterMood();
  }

  display.clearDisplay();

  if (autoScreensaverActive) {
    drawScreensaverMode();
  } else {
    switch (currentPage) {
      case 0:  drawEmoPage(); break;
      case 1:  if (clockSubPage == 0) drawClock(); else drawWorldClock(); break;
      case 2:
        if (weatherSubPage == 0) drawWeatherCard();
        else if (weatherSubPage == 1) drawMeteoStationPage();
        else if (weatherSubPage == 2) drawForecastPage();
        else if (weatherSubPage == 3) drawAirQualityPage();
        else drawGeomagPage();
        break;
      case 3:  drawAiThoughtPage(); break;
      case 4:  drawAiCatPage(); break;
      case 5:  drawRpsPage(); break;
      case 6:  drawCactusPage(); break;
      case 7:  drawCalendarPage(); break;
      case 8:  drawDiceD6Page(); break;
      case 9:  drawCoinPage(); break;
      case 10: drawDicePolyPage(); break;
      case 11: drawCurrencyPage(); break;
      case 12: drawMoonPhasePage(); break;
      case 13: drawTodayInfoPage(); break;
      case 14: drawSunInfoPage(); break;
      case 15: drawSystemMonitorPage(); break;
      case 16: drawLivePostcardPage(); break;

      default: currentPage = 0; drawEmoPage(); break;
    }
  }

  // Оверлеи «Рентген ESP32-C3» или «Печенька судьбы»
  if (diagScreenActive) {
    drawDiagnosticsOverlay();
  } else if (millis() < fortuneUntil && activeFortune.length() > 0) {
    display.fillRect(4, 12, 120, 42, C_BG);
    display.drawRoundRect(4, 12, 120, 42, 4, C_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(16, 23);
    u8g2_for_adafruit_gfx.print("ПЕЧЕНЬКА СУДЬБЫ:");
    int fw = u8g2_for_adafruit_gfx.getUTF8Width(activeFortune.c_str());
    if (fw <= 112) {
      u8g2_for_adafruit_gfx.setCursor((128 - fw) / 2, 39);
      u8g2_for_adafruit_gfx.print(activeFortune);
    } else {
      int mid = activeFortune.indexOf(' ', activeFortune.length() / 2 - 3);
      if (mid < 0) mid = activeFortune.length() / 2;
      String l1 = activeFortune.substring(0, mid);
      String l2 = activeFortune.substring(mid + 1);
      u8g2_for_adafruit_gfx.setCursor((128 - u8g2_for_adafruit_gfx.getUTF8Width(l1.c_str())) / 2, 35);
      u8g2_for_adafruit_gfx.print(l1);
      u8g2_for_adafruit_gfx.setCursor((128 - u8g2_for_adafruit_gfx.getUTF8Width(l2.c_str())) / 2, 47);
      u8g2_for_adafruit_gfx.print(l2);
    }
  }

  pushFrame();
  delay(16);
}
