/*
 * =========================================================================
 * ПРОЕКТ: Умный настольный робот-помощник «Кот-Батон» (V7.3 M130T Family)
 * =========================================================================
 * ПЛАТА:   ESP32-C3 SuperMini + плата расширения (с разъёмом АКБ)
 * ЭКРАН:   M130T IPS TFT 1.3" 240x240, драйвер ST7789 (SPI без CS, штырями ВНИЗ)
 *          Пины: SCL=4, SDA=6, DC=3, RST=10, BLK=5, VCC=3.3V, GND=GND
 * ЗВУК:    Пьезоизлучатель / бузер (ШИМ ledcWriteTone, канал 1)
 *          Пины: (+) = GPIO 2, (-) = GND
 * УПРАВЛЕНИЕ: Сенсорная кнопка TTP223 (GPIO 7) + Веб-пульт (kotbaton.local)
 * БИБЛИОТЕКИ: Adafruit_GFX, Adafruit_ST7789, U8g2_for_Adafruit_GFX,
 *             Arduino_JSON
 *
 * ОБНОВЛЕНИЯ V7.3:
 *  - Крупные читаемые шрифты на всех экранах с сокращением названий месяцев
 *    и подписей, чтобы текст не обрезался на экране 240x240
 *  - 70 уникальных выражений глаз и кошачьих мордочек (по 10 уникальных
 *    форм глаз на каждый из 7 характеров без повторов и абстрактных картинок)
 *  - Максимально крупные глаза на весь экран 240x240 с безопасными отступами
 *
 * 16 ЭКРАНОВ ПРОШИВКИ (240x240 RGB565):
 *  0. Глаза и мордочки (7 характеров × 10 уникальных глаз + пасхалки)
 *  1. Часы и дата + Мировое время (Москва / Токио)
 *  2. Погода (5 подэкранов: Сейчас, Метеостанция, 3 дня, Воздух/УФ, Магн. бури)
 *  3. Чат и шутки от ИИ (крупная бегущая строка + автовозврат через 45 сек)
 *  4. Пиксель-арт ИИ (рассуждения ИИ + арт по тапу + 16 встроенных рисунков)
 *  5. Игра «Камень — Ножницы — Бумага» (ручной запуск по тапу)
 *  6. Цифровой Кактус в горшке (рост LVL, полив, фитолампа, витамины)
 *  7. Календарь на любой месяц с праздниками РФ
 *  8. Игральный кубик D6 (1–6, бросок только по тапу)
 *  9. Монетка (Орёл / Решка, бросок только по тапу)
 * 10. Кубики D12 / D20 (бросок по тапу) + пасхалка «Печенька судьбы» (3 тапа)
 * 11. Курсы валют ЦБ РФ (USD, EUR, CNY)
 * 12. Фазы Луны (графический диск, освещённость, лунный день)
 * 13. «Какой сегодня день» (366 добрых дат крупным шрифтом в красивой рамке)
 * 14. «Солнце и день» (восход, зенит, закат) + «Сумерки и фоточас»
 * 15. Системный монитор (Wi-Fi, IP, CPU °C, RAM, аптайм)
 * + 8 умных скринсейверов (включая 3D-Звёздный полёт) + праздничный экран
 * =========================================================================
 */

// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 1 ИЗ 20: БИБЛИОТЕКИ, ПИНЫ И ПРОТОТИПЫ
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

String aiThought = "Заряд 100%, мурчание в норме!";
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
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 2 ИЗ 20: БИТОВЫЕ ИКОНКИ (PROGMEM)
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
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 3 ИЗ 20: БУЗЕР (КАНАЛ 1) И 15 МЕЛОДИЙ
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
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 4 ИЗ 20: ГЛОБАЛЬНЫЕ СОСТОЯНИЯ И 70 УНИКАЛЬНЫХ ГЛАЗ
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

// 0..69: 70 уникальных форм глаз и кошачьих мордочек (ни одного дубля внутри характера!)
enum EyeShape {
  // 0: Кот-Батон (уютный и милый) — индексы 0..9
  EYE_CAT_NORMAL = 0,       // Классические кошачьи глаза со зрачками и носиком
  EYE_CAT_PURR = 1,         // Уютно прищуренные полумесяцы (мур-мур)
  EYE_CAT_BLINK_WINK = 2,   // Игриво подмигивающий котик
  EYE_CAT_BIG_PUPIL = 3,    // Огромные глазки «покорми меня»
  EYE_CAT_HAPPY_ARC = 4,    // Довольные дуги ^ ^ с усиками
  EYE_CAT_SIDE_GLANCE = 5,  // Хитрый взгляд вбок
  EYE_CAT_HEART_EYES = 6,   // Глаза-сердечки
  EYE_CAT_SLEEPY_LID = 7,   // Сонные прикрытые веки
  EYE_CAT_UWU = 8,          // Сладкая мордочка UwU
  EYE_CAT_PLAYFUL = 9,      // Озорной кошачий прищур с бликами

  // 1: Учёный — индексы 10..19
  EYE_SCI_GLASSES = 10,     // Круглые очки профессора со зрачками
  EYE_SCI_MONOCLE = 11,     // Монокль с цепочкой на правом глазу
  EYE_SCI_SCANNER = 12,     // Кибер-визор с лазерной сеткой анализа
  EYE_SCI_SQUINT_THINK = 13,// Сосредоточенный прищур (думает)
  EYE_SCI_BINARY = 14,      // Цифровые матричные глаза с битами 0/1
  EYE_SCI_EUREKA = 15,      // Широко распахнутые глаза «Эврика!»
  EYE_SCI_CALCULATE = 16,   // Разный размер глаз (вычисляет формулу)
  EYE_SCI_RETICLE = 17,     // Оптические прицелы-линзы
  EYE_SCI_WISE_BROW = 18,   // Мудрый взгляд с приподнятой бровью
  EYE_SCI_NERD_SQUARE = 19, // Квадратные очки ботаника

  // 2: Хулиган — индексы 20..29
  EYE_HUL_SMIRK = 20,       // Дерзкая ухмылка со скошенными веками
  EYE_HUL_ANGRY_V = 21,     // Суровые нахмуренные брови V
  EYE_HUL_WINK_GRIN = 22,   // Наглое подмигивание
  EYE_HUL_SUNGLASSES = 23,  // Чёрные пиксельные очки «Deal With It»
  EYE_HUL_DEVIL = 24,       // Чертовские глаза с рожками
  EYE_HUL_SUSPICIOUS = 25,  // Подозрительный узкий прищур
  EYE_HUL_CRAZY = 26,       // Безумные глаза разного размера
  EYE_HUL_CROSS_EYE = 27,   // Дразнится (глазки в кучку)
  EYE_HUL_LASER = 28,       // Горящие лазерные глаза
  EYE_HUL_PIRATE = 29,      // Пиратский глаз с повязкой

  // 3: Мечтатель — индексы 30..39
  EYE_DRM_STARRY = 30,      // Большие звёзды в глазах
  EYE_DRM_SPARKLE = 31,     // Аниме-глаза с двойными искрящимися бликами
  EYE_DRM_MOON_LIDS = 32,   // Лунные полумесяцы (витает в облаках)
  EYE_DRM_LOOK_UP = 33,     // Взгляд мечтательно вверх
  EYE_DRM_SOFT_OVAL = 34,   // Мягкие большие овалы с румянцем
  EYE_DRM_CLOUD_BROW = 35,  // Нежные глаза с мягкими дугами
  EYE_DRM_DIZZY_SWIRL = 36, // Закруженные спиральки в глазах
  EYE_DRM_GENTLE_WINK = 37, // Мечтательное подмигивание со звёздочкой
  EYE_DRM_DAZZLE = 38,      // Сияющие ромбики-кристаллы в глазах
  EYE_DRM_DAYDREAM = 39,    // Полуприкрытые глаза в полудрёме

  // 4: Робот-Ассистент — индексы 40..49
  EYE_BOT_LED_ROUND = 40,   // Круглые светодиодные окуляры
  EYE_BOT_VISOR_BAR = 41,   // Сплошной визор с бегающим сканером
  EYE_BOT_PIXEL_GRID = 42,  // Пиксельные квадратные глаза
  EYE_BOT_TARGET = 43,      // Кольцевые объективы автофокуса
  EYE_BOT_HAPPY_CARET = 44, // Цифровые галочки ^ ^
  EYE_BOT_LOADING = 45,     // Глаза-индикаторы с вращающимся сектором
  EYE_BOT_CYBORG = 46,      // Асимметричные кибер-глаза (круг + сканер)
  EYE_BOT_SHIELD = 47,      // Защитные шестиугольные визоры
  EYE_BOT_EQUALIZER = 48,   // Глаза в виде аудио-эквалайзера
  EYE_BOT_STANDBY = 49,     // Узкие горизонтальные светодиодные полоски

  // 5: Принцесса — индексы 50..59
  EYE_PRN_LASHES = 50,      // Большие глаза с пышными ресничками
  EYE_PRN_CROWN = 51,       // Глаза с короной наверху
  EYE_PRN_HEART_BLUSH = 52, // Влюблённые глаза с румянцем
  EYE_PRN_DIAMOND = 53,     // Сияющие глаза-бриллианты
  EYE_PRN_CUTE_WINK = 54,   // Кокетливое подмигивание с ресничками
  EYE_PRN_BOW_EYES = 55,    // Милые глазки с бантиком
  EYE_PRN_PRINCESS_ARC = 56,// Изящные закрытые глазки с ресницами вниз
  EYE_PRN_ROYAL_GAZE = 57,  // Царственный взгляд с длинными ресницами
  EYE_PRN_KISS = 58,        // Мордочка воздушный поцелуй с сердечком
  EYE_PRN_STAR_LASH = 59,   // Звёздные глаза с ресничками

  // 6: Ниндзя-Кот — индексы 60..69
  EYE_NIN_MASK_SLIT = 60,   // Узкая прорезь маски ниндзя с острыми глазами
  EYE_NIN_SHARINGAN = 61,   // Глаза с вращающимися томоэ (магический взор)
  EYE_NIN_STEALTH = 62,     // Прищур скрытности в тени
  EYE_NIN_SHURIKEN = 63,    // Зрачки-сюрикены
  EYE_NIN_BANDANA = 64,     // Острые глаза с повязкой на лбу
  EYE_NIN_FOCUS = 65,       // Максимальная концентрация (узкие вертикальные зрачки)
  EYE_NIN_SHADOW_WINK = 66, // Подмигивание из тени
  EYE_NIN_DRAGON = 67,      // Огненные драконьи глаза
  EYE_NIN_STRIKE = 68,      // Резкий боевой прищур с бликом клинка
  EYE_NIN_ZEN = 69,         // Спокойные закрытые глаза мастера дзен

  // Служебные (для снов и заставки)
  EYE_SLEEP = 70,
  EYE_BOOT  = 71
};

const int personalityMoods[7][10] = {
  { 0,  1,  2,  3,  4,  5,  6,  7,  8,  9 },  // 0: Кот-Батон
  { 10, 11, 12, 13, 14, 15, 16, 17, 18, 19 }, // 1: Учёный
  { 20, 21, 22, 23, 24, 25, 26, 27, 28, 29 }, // 2: Хулиган
  { 30, 31, 32, 33, 34, 35, 36, 37, 38, 39 }, // 3: Мечтатель
  { 40, 41, 42, 43, 44, 45, 46, 47, 48, 49 }, // 4: Робот
  { 50, 51, 52, 53, 54, 55, 56, 57, 58, 59 }, // 5: Принцесса
  { 60, 61, 62, 63, 64, 65, 66, 67, 68, 69 }  // 6: Ниндзя-Кот
};

const char* personalityNames[7] = {
  "Кот-Батон", "Учёный", "Хулиган", "Мечтатель", "Робот", "Принцесса", "Ниндзя-Кот"
};

// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 5 ИЗ 20: ФИЗИКА ГЛАЗ И ПАМЯТЬ NVS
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
int rpsSecretStep = 0;
unsigned long rpsSecretTimer = 0;

bool autoMoodEnabled = false;
bool autoScreenEnabled = false;
int autoScreenIntervalSec = 10;
unsigned long lastAutoScreenTime = 0;

bool autoAiThoughtEnabled = false;
unsigned long nextAutoAiThoughtTime = 0;
int aiAutoMode = 0;

int aiArtCounter = 0;
bool showAiArtArtMode = false;
String lastAiArtPrompt = "рыбка в аквариуме";
int lastAiArtMood = 0;
int builtinArtIndex = 0;

Preferences prefs;

void loadPreferences() {
  prefs.begin("kotbaton", true);
  currentPersonality     = prefs.getInt("pers", 0);
  currentSubMood         = prefs.getInt("submood", 0);
  currentThemeIndex      = prefs.getInt("theme", 0);
  eyeThemeAuto           = prefs.getBool("themeAuto", true);
  soundMuted             = prefs.getBool("muted", false);
  autoMoodEnabled        = prefs.getBool("autoMood", false);
  autoScreenEnabled      = prefs.getBool("autoScr", false);
  autoScreenIntervalSec  = prefs.getInt("scrInt", 10);
  autoAiThoughtEnabled   = prefs.getBool("autoAi", false);
  aiAutoMode             = prefs.getInt("aiMode", 0);
  aiArtCounter           = prefs.getInt("artCnt", 0);
  builtinArtIndex        = prefs.getInt("artIdx", 0);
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
  prefs.putBool("autoAi", autoAiThoughtEnabled);
  prefs.putInt("aiMode", aiAutoMode);
  prefs.putInt("artCnt", aiArtCounter);
  prefs.putInt("artIdx", builtinArtIndex);
  prefs.end();
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 6 (ЧАСТЬ 1/2): ГЛАЗА 0..15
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
  display.fillTriangle(cx - 8, cy - 3, cx + 8, cy - 3, cx, cy + 5, C_PINK);
  display.drawFastVLine(cx, cy + 5, 6, col);
  display.drawCircle(cx - 8, cy + 11, 8, col);
  display.drawCircle(cx + 8, cy + 11, 8, col);
  display.fillRect(cx - 18, cy + 2, 36, 10, C_BG);
  if (whiskers) {
    display.drawLine(34, cy - 4, 8, cy - 10, col);
    display.drawLine(34, cy + 4, 6, cy + 6, col);
    display.drawLine(206, cy - 4, 232, cy - 10, col);
    display.drawLine(206, cy + 4, 234, cy + 6, col);
  }
}

void drawEyelashes(int cx, int cy, int rx, int ry, bool isLeft, uint16_t col) {
  int dir = isLeft ? -1 : 1;
  for (int k = 0; k < 3; k++) {
    int bx = cx + dir * (rx - 6 - k * 8);
    int by = cy - ry + 4 + k * 2;
    display.drawLine(bx, by, bx + dir * 13, by - 12, col);
    display.drawLine(bx + 1, by, bx + dir * 14, by - 12, col);
  }
}

bool drawSpecialEyesPairPart1(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 0: КОТ-БАТОН (0..9) =================
  if (shape == EYE_CAT_NORMAL) {
    display.fillRoundRect(lx - 34, ly - 44, 68, 88, 28, col);
    display.fillRoundRect(rx - 34, ry - 44, 68, 88, 28, col);
    display.fillRoundRect(lx - 11 + px, ly - 32 + py, 22, 64, 11, C_BG);
    display.fillRoundRect(rx - 11 + px, ry - 32 + py, 22, 64, 11, C_BG);
    display.fillCircle(lx - 14 + px, ly - 18 + py, 7, C_WHITE);
    display.fillCircle(rx - 14 + px, ry - 18 + py, 7, C_WHITE);
    drawCatMuzzle(120, 178, col, true);
    return true;
  }
  if (shape == EYE_CAT_PURR) {
    for (int i = -3; i <= 3; i++) {
      display.drawCircle(lx, ly + 14 + i, 36, col);
      display.drawCircle(rx, ry + 14 + i, 36, col);
    }
    display.fillRect(0, ly + 16, 240, 60, C_BG);
    drawCatMuzzle(120, 168, col, true);
    return true;
  }
  if (shape == EYE_CAT_BLINK_WINK) {
    display.fillRoundRect(lx - 34, ly - 42, 68, 84, 28, col);
    display.fillCircle(lx + px, ly + py, 20, C_BG);
    display.fillCircle(lx - 10 + px, ly - 12 + py, 8, C_WHITE);
    display.fillTriangle(rx - 34, ry - 20, rx + 30, ry, rx - 34, ry + 20, col);
    display.fillTriangle(rx - 34, ry - 11, rx + 14, ry, rx - 34, ry + 11, C_BG);
    drawCatMuzzle(120, 178, col, true);
    return true;
  }
  if (shape == EYE_CAT_BIG_PUPIL) {
    display.fillCircle(lx, ly - 4, 42, col);
    display.fillCircle(rx, ry - 4, 42, col);
    display.fillCircle(lx + px, ly - 4 + py, 28, C_BG);
    display.fillCircle(rx + px, ry - 4 + py, 28, C_BG);
    display.fillCircle(lx - 12 + px, ly - 16 + py, 10, C_WHITE);
    display.fillCircle(rx - 12 + px, ry - 16 + py, 10, C_WHITE);
    display.fillCircle(lx + 10 + px, ry + 8 + py, 5, C_WHITE);
    display.fillCircle(rx + 10 + px, ry + 8 + py, 5, C_WHITE);
    drawCatMuzzle(120, 182, col, false);
    return true;
  }
  if (shape == EYE_CAT_HAPPY_ARC) {
    for (int t = -4; t <= 4; t++) {
      display.drawLine(lx - 34, ly + 14 + t, lx, ly - 24 + t, col);
      display.drawLine(lx, ly - 24 + t, lx + 34, ly + 14 + t, col);
      display.drawLine(rx - 34, ry + 14 + t, rx, ry - 24 + t, col);
      display.drawLine(rx, ry - 24 + t, rx + 34, ry + 14 + t, col);
    }
    drawCatMuzzle(120, 168, col, true);
    return true;
  }
  if (shape == EYE_CAT_SIDE_GLANCE) {
    display.fillRoundRect(lx - 35, ly - 32, 70, 64, 24, col);
    display.fillRoundRect(rx - 35, ry - 32, 70, 64, 24, col);
    display.fillRect(lx - 38, ly - 36, 76, 18, C_BG);
    display.fillRect(rx - 38, ry - 36, 76, 18, C_BG);
    display.fillCircle(lx + 16, ly + 4, 15, C_BG);
    display.fillCircle(rx + 16, ry + 4, 15, C_BG);
    display.fillCircle(lx + 11, ly - 2, 5, C_WHITE);
    display.fillCircle(rx + 11, ry - 2, 5, C_WHITE);
    return true;
  }
  if (shape == EYE_CAT_HEART_EYES) {
    drawHeartShape(lx, ly - 6, 36, C_PINK);
    drawHeartShape(rx, ry - 6, 36, C_PINK);
    display.fillCircle(lx - 12, ly - 16, 6, C_WHITE);
    display.fillCircle(rx - 12, ry - 16, 6, C_WHITE);
    drawCatMuzzle(120, 178, col, false);
    return true;
  }
  if (shape == EYE_CAT_SLEEPY_LID) {
    display.fillRoundRect(lx - 35, ly - 34, 70, 68, 26, col);
    display.fillRoundRect(rx - 35, ry - 34, 70, 68, 26, col);
    display.fillRect(lx - 38, ly - 38, 76, 36, C_BG);
    display.fillRect(rx - 38, ry - 38, 76, 36, C_BG);
    display.fillRoundRect(lx - 36, ly - 4, 72, 7, 3, col);
    display.fillRoundRect(rx - 36, ry - 4, 72, 7, 3, col);
    drawCatMuzzle(120, 176, col, true);
    return true;
  }
  if (shape == EYE_CAT_UWU) {
    for (int t = -3; t <= 3; t++) {
      display.drawCircle(lx, ly - 10 + t, 28, col);
      display.drawCircle(rx, ry - 10 + t, 28, col);
    }
    display.fillRect(0, ly - 45, 240, 38, C_BG);
    display.fillEllipse(lx - 18, ly + 26, 14, 7, C_PINK);
    display.fillEllipse(rx + 18, ry + 26, 14, 7, C_PINK);
    drawCatMuzzle(120, 165, col, false);
    return true;
  }
  if (shape == EYE_CAT_PLAYFUL) {
    display.fillRoundRect(lx - 34, ly - 42, 68, 84, 30, col);
    display.fillRoundRect(rx - 34, ry - 42, 68, 84, 30, col);
    display.fillCircle(lx + px, ly + py, 22, C_BG);
    display.fillCircle(rx + px, ry + py, 22, C_BG);
    drawStarShape(lx - 8 + px, ly - 8 + py, 10, C_WHITE);
    drawStarShape(rx - 8 + px, ry - 8 + py, 10, C_WHITE);
    drawCatMuzzle(120, 180, col, true);
    return true;
  }

  // ================= 1: УЧЁНЫЙ (10..15) =================
  if (shape == EYE_SCI_GLASSES) {
    display.drawCircle(lx, ly, 40, col); display.drawCircle(lx, ly, 38, col);
    display.drawCircle(rx, ry, 40, col); display.drawCircle(rx, ry, 38, col);
    display.fillRect(100, ly - 3, 40, 6, col);
    display.fillCircle(lx + px, ly + py, 16, col);
    display.fillCircle(rx + px, ry + py, 16, col);
    display.fillCircle(lx - 5 + px, ly - 5 + py, 5, C_WHITE);
    display.fillCircle(rx - 5 + px, ry - 5 + py, 5, C_WHITE);
    return true;
  }
  if (shape == EYE_SCI_MONOCLE) {
    display.fillRoundRect(lx - 32, ly - 38, 64, 76, 24, col);
    display.fillCircle(lx + px, ly + py, 16, C_BG);
    display.drawCircle(rx, ry, 42, C_YELLOW); display.drawCircle(rx, ry, 39, C_YELLOW);
    display.fillCircle(rx + px, ry + py, 22, col);
    display.fillCircle(rx - 6 + px, ry - 6 + py, 7, C_WHITE);
    for (int k = 0; k < 5; k++) display.fillCircle(rx + 36 + k * 2, ry + 24 + k * 14, 3, C_YELLOW);
    return true;
  }
  if (shape == EYE_SCI_SCANNER) {
    display.drawRoundRect(lx - 38, ly - 34, 76, 68, 12, col);
    display.drawRoundRect(rx - 38, ry - 34, 76, 68, 12, col);
    int scanY = ly - 24 + ((millis() / 25) % 48);
    display.drawFastHLine(lx - 34, scanY, 68, C_GREEN);
    display.drawFastHLine(rx - 34, scanY, 68, C_GREEN);
    display.drawFastVLine(lx + px, ly - 28, 56, col);
    display.drawFastVLine(rx + px, ry - 28, 56, col);
    display.fillCircle(lx + px, ly + py, 10, C_GREEN);
    display.fillCircle(rx + px, ry + py, 10, C_GREEN);
    return true;
  }
  if (shape == EYE_SCI_SQUINT_THINK) {
    display.fillRoundRect(lx - 36, ly - 16, 72, 32, 12, col);
    display.fillRoundRect(rx - 36, ry - 22, 72, 44, 14, col);
    display.fillCircle(lx + px, ly + py, 11, C_BG);
    display.fillCircle(rx + px, ry + py, 14, C_BG);
    display.fillRect(lx - 36, ly - 32, 72, 7, col);
    display.drawLine(rx - 34, ry - 34, rx + 34, ry - 44, col);
    display.drawLine(rx - 34, ry - 33, rx + 34, ry - 43, col);
    return true;
  }
  if (shape == EYE_SCI_BINARY) {
    display.drawRoundRect(lx - 36, ly - 40, 72, 80, 14, col);
    display.drawRoundRect(rx - 36, ry - 40, 72, 80, 14, col);
    display.setTextSize(2); display.setTextColor(C_GREEN);
    display.setCursor(lx - 22, ly - 26); display.print("1 0");
    display.setCursor(lx - 22, ly + 8);  display.print("0 1");
    display.setCursor(rx - 22, ry - 26); display.print("0 1");
    display.setCursor(rx - 22, ry + 8);  display.print("1 0");
    return true;
  }
  if (shape == EYE_SCI_EUREKA) {
    display.fillCircle(lx, ly, 42, col);
    display.fillCircle(rx, ry, 42, col);
    display.fillCircle(lx + px, ly + py, 14, C_BG);
    display.fillCircle(rx + px, ry + py, 14, C_BG);
    display.drawCircle(lx + px, ly + py, 24, C_BG);
    display.drawCircle(rx + px, ry + py, 24, C_BG);
    return true;
  }
  if (shape == EYE_SCI_CALCULATE) {
    display.fillCircle(lx, ly, 44, col);
    display.fillCircle(rx, ry, 26, col);
    display.fillCircle(lx + px, ly + py, 16, C_BG);
    display.fillCircle(rx + px, ry + py, 10, C_BG);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 5, C_WHITE);
    return true;
  }
  return false;
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 6 (ЧАСТЬ 2/2): ГЛАЗА 17..29
// =========================================================================
bool drawSpecialEyesPairPart2(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 1: УЧЁНЫЙ (окончание: 17..19) =================
  if (shape == EYE_SCI_RETICLE) {
    display.drawCircle(lx, ly, 38, col); display.drawCircle(lx, ly, 22, col);
    display.drawCircle(rx, ry, 38, col); display.drawCircle(rx, ry, 22, col);
    display.drawFastHLine(lx - 44, ly, 88, col); display.drawFastVLine(lx, ly - 44, 88, col);
    display.drawFastHLine(rx - 44, ry, 88, col); display.drawFastVLine(rx, ry - 44, 88, col);
    display.fillCircle(lx + px, ly + py, 8, C_RED);
    display.fillCircle(rx + px, ry + py, 8, C_RED);
    return true;
  }
  if (shape == EYE_SCI_WISE_BROW) {
    display.fillRoundRect(lx - 34, ly - 32, 68, 68, 22, col);
    display.fillRoundRect(rx - 34, ry - 32, 68, 68, 22, col);
    display.fillCircle(lx + px, ly + py, 18, C_BG);
    display.fillCircle(rx + px, ry + py, 18, C_BG);
    for (int t = 0; t < 6; t++) {
      display.drawLine(lx - 36, ly - 44 + t, lx + 36, ly - 52 + t, C_WHITE);
      display.drawLine(rx - 36, ry - 52 + t, rx + 36, ry - 44 + t, C_WHITE);
    }
    return true;
  }
  if (shape == EYE_SCI_NERD_SQUARE) {
    display.drawRect(lx - 38, ly - 34, 76, 68, col);
    display.drawRect(lx - 36, ly - 32, 72, 64, col);
    display.drawRect(rx - 38, ry - 34, 76, 68, col);
    display.drawRect(rx - 36, ry - 32, 72, 64, col);
    display.fillRect(102, ly - 5, 36, 10, col);
    display.fillCircle(lx + px, ly + py, 15, col);
    display.fillCircle(rx + px, ry + py, 15, col);
    return true;
  }

  // ================= 2: ХУЛИГАН (20..29) =================
  if (shape == EYE_HUL_SMIRK) {
    display.fillRoundRect(lx - 36, ly - 36, 72, 72, 20, col);
    display.fillRoundRect(rx - 36, ry - 36, 72, 72, 20, col);
    display.fillTriangle(lx - 40, ly - 40, lx + 40, ly - 40, lx + 40, ly - 6, C_BG);
    display.fillTriangle(rx - 40, ry - 40, rx + 40, ry - 40, rx - 40, ry - 18, C_BG);
    display.fillCircle(lx + px, ly + 8 + py, 14, C_BG);
    display.fillCircle(rx + px, ry + 8 + py, 14, C_BG);
    return true;
  }
  if (shape == EYE_HUL_ANGRY_V) {
    display.fillRoundRect(lx - 36, ly - 36, 72, 72, 18, col);
    display.fillRoundRect(rx - 36, ry - 36, 72, 72, 18, col);
    display.fillTriangle(lx - 42, ly - 42, lx + 42, ly - 42, lx + 42, ly + 8, C_BG);
    display.fillTriangle(rx - 42, ry - 42, rx + 42, ry - 42, rx - 42, ry + 8, C_BG);
    display.fillCircle(lx + px, ly + 10 + py, 13, C_BG);
    display.fillCircle(rx + px, ry + 10 + py, 13, C_BG);
    return true;
  }
  if (shape == EYE_HUL_WINK_GRIN) {
    display.fillRoundRect(lx - 36, ly - 38, 72, 76, 22, col);
    display.fillTriangle(lx - 40, ly - 42, lx + 40, ly - 42, lx + 40, ly - 10, C_BG);
    display.fillCircle(lx + px, ly + 6 + py, 16, C_BG);
    display.fillTriangle(rx - 36, ry - 20, rx + 34, ry, rx - 36, ry + 20, col);
    display.fillTriangle(rx - 36, ry - 10, rx + 16, ry, rx - 36, ry + 10, C_BG);
    return true;
  }
  if (shape == EYE_HUL_SUNGLASSES) {
    display.fillRoundRect(16, ly - 34, 96, 62, 10, col);
    display.fillRoundRect(128, ry - 34, 96, 62, 10, col);
    display.fillRect(108, ly - 24, 24, 14, col);
    display.fillRect(30, ly - 24, 14, 42, C_WHITE);
    display.fillRect(52, ly - 24, 8, 42, C_WHITE);
    display.fillRect(142, ry - 24, 14, 42, C_WHITE);
    display.fillRect(164, ry - 24, 8, 42, C_WHITE);
    return true;
  }
  if (shape == EYE_HUL_DEVIL) {
    display.fillTriangle(lx - 28, ly - 34, lx - 10, ly - 74, lx + 6, ly - 34, C_RED);
    display.fillTriangle(rx - 6, ry - 34, rx + 10, ry - 74, rx + 28, ry - 34, C_RED);
    display.fillRoundRect(lx - 35, ly - 32, 70, 68, 20, col);
    display.fillRoundRect(rx - 35, ry - 32, 70, 68, 20, col);
    display.fillTriangle(lx - 38, ly - 36, lx + 38, ly - 36, lx + 38, ly - 2, C_BG);
    display.fillTriangle(rx - 38, ry - 36, rx + 38, ry - 36, rx - 38, ry - 2, C_BG);
    display.fillCircle(lx + px, ly + 8 + py, 13, C_BG);
    display.fillCircle(rx + px, ry + 8 + py, 13, C_BG);
    return true;
  }
  if (shape == EYE_HUL_SUSPICIOUS) {
    display.fillRoundRect(lx - 38, ly - 12, 76, 24, 8, col);
    display.fillRoundRect(rx - 38, ry - 12, 76, 24, 8, col);
    display.fillCircle(lx + 14, ly, 9, C_BG);
    display.fillCircle(rx + 14, ry, 9, C_BG);
    return true;
  }
  if (shape == EYE_HUL_CRAZY) {
    display.fillCircle(lx, ly - 6, 42, col);
    display.fillCircle(rx, ry + 8, 28, col);
    display.fillCircle(lx - 8, ly - 10, 12, C_BG);
    display.fillCircle(rx + 8, ry + 6, 10, C_BG);
    return true;
  }
  if (shape == EYE_HUL_CROSS_EYE) {
    display.fillCircle(lx, ly, 38, col);
    display.fillCircle(rx, ry, 38, col);
    display.fillCircle(lx + 18, ly + 4, 16, C_BG);
    display.fillCircle(rx - 18, ry + 4, 16, C_BG);
    display.fillCircle(lx + 14, ly - 2, 5, C_WHITE);
    display.fillCircle(rx - 22, ry - 2, 5, C_WHITE);
    return true;
  }
  if (shape == EYE_HUL_LASER) {
    display.fillRoundRect(lx - 36, ly - 24, 72, 48, 14, C_RED);
    display.fillRoundRect(rx - 36, ry - 24, 72, 48, 14, C_RED);
    display.fillCircle(lx, ly, 16, C_YELLOW);
    display.fillCircle(rx, ry, 16, C_YELLOW);
    display.fillTriangle(lx - 10, ly, lx + 10, ly, lx - 35, 239, C_RED);
    display.fillTriangle(rx - 10, ry, rx + 10, ry, rx + 35, 239, C_RED);
    return true;
  }
  if (shape == EYE_HUL_PIRATE) {
    display.fillRoundRect(lx - 36, ly - 38, 72, 76, 22, col);
    display.fillCircle(lx + px, ly + py, 18, C_BG);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 6, C_WHITE);
    display.fillRoundRect(rx - 36, ry - 32, 72, 64, 24, C_GRAY);
    display.drawLine(0, 48, 240, 138, C_LIGHT);
    display.drawLine(0, 49, 240, 139, C_LIGHT);
    display.drawLine(0, 50, 240, 140, C_LIGHT);
    return true;
  }
  return false;
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 7 (ЧАСТЬ 1/2): ГЛАЗА 30..49
// =========================================================================
bool drawSpecialEyesPairPart3(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 3: МЕЧТАТЕЛЬ (30..39) =================
  if (shape == EYE_DRM_STARRY) {
    drawStarShape(lx, ly, 42, col);
    drawStarShape(rx, ry, 42, col);
    drawStarShape(lx, ly, 16, C_WHITE);
    drawStarShape(rx, ry, 16, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_SPARKLE) {
    display.fillCircle(lx, ly, 42, col);
    display.fillCircle(rx, ry, 42, col);
    display.fillCircle(lx + px, ly + py, 24, C_BG);
    display.fillCircle(rx + px, ry + py, 24, C_BG);
    display.fillCircle(lx - 11 + px, ly - 13 + py, 11, C_WHITE);
    display.fillCircle(rx - 11 + px, ry - 13 + py, 11, C_WHITE);
    display.fillCircle(lx + 11 + px, ly + 11 + py, 6, C_WHITE);
    display.fillCircle(rx + 11 + px, ry + 11 + py, 6, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_MOON_LIDS) {
    display.fillCircle(lx, ly, 38, col);
    display.fillCircle(rx, ry, 38, col);
    display.fillCircle(lx, ly + 14, 34, C_BG);
    display.fillCircle(rx, ry + 14, 34, C_BG);
    drawStarShape(120, ly - 32, 11, C_YELLOW);
    return true;
  }
  if (shape == EYE_DRM_LOOK_UP) {
    display.fillRoundRect(lx - 35, ly - 42, 70, 84, 30, col);
    display.fillRoundRect(rx - 35, ry - 42, 70, 84, 30, col);
    display.fillCircle(lx + 4, ly - 18, 20, C_BG);
    display.fillCircle(rx + 4, ry - 18, 20, C_BG);
    display.fillCircle(lx - 3, ly - 25, 8, C_WHITE);
    display.fillCircle(rx - 3, ry - 25, 8, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_SOFT_OVAL) {
    display.fillRoundRect(lx - 34, ly - 38, 68, 76, 32, col);
    display.fillRoundRect(rx - 34, ry - 38, 68, 76, 32, col);
    display.fillCircle(lx + px, ly + py, 18, C_BG);
    display.fillCircle(rx + px, ry + py, 18, C_BG);
    display.fillCircle(lx - 7 + px, ly - 8 + py, 7, C_WHITE);
    display.fillCircle(rx - 7 + px, ry - 8 + py, 7, C_WHITE);
    display.fillEllipse(lx - 14, ly + 52, 18, 8, C_PINK);
    display.fillEllipse(rx + 14, ry + 52, 18, 8, C_PINK);
    return true;
  }
  if (shape == EYE_DRM_CLOUD_BROW) {
    display.fillRoundRect(lx - 34, ly - 30, 68, 68, 28, col);
    display.fillRoundRect(rx - 34, ry - 30, 68, 68, 28, col);
    display.fillCircle(lx + px, ly + py, 18, C_BG);
    display.fillCircle(rx + px, ry + py, 18, C_BG);
    display.drawCircle(lx, ly - 24, 38, col);
    display.drawCircle(rx, ry - 24, 38, col);
    display.fillRect(0, ly - 70, 240, 22, C_BG);
    return true;
  }
  if (shape == EYE_DRM_DIZZY_SWIRL) {
    for (int r = 36; r >= 8; r -= 9) {
      display.drawCircle(lx, ly, r, col);
      display.drawCircle(lx + 1, ly, r, col);
      display.drawCircle(rx, ry, r, col);
      display.drawCircle(rx - 1, ry, r, col);
    }
    return true;
  }
  if (shape == EYE_DRM_GENTLE_WINK) {
    display.fillCircle(lx, ly, 40, col);
    display.fillCircle(lx + px, ly + py, 21, C_BG);
    display.fillCircle(lx - 8 + px, ly - 10 + py, 8, C_WHITE);
    for (int t = -3; t <= 3; t++) {
      display.drawCircle(rx, ry + 12 + t, 32, col);
    }
    display.fillRect(rx - 40, ry + 14, 80, 40, C_BG);
    drawStarShape(rx + 28, ry - 26, 12, C_YELLOW);
    return true;
  }
  if (shape == EYE_DRM_DAZZLE) {
    display.fillTriangle(lx, ly - 44, lx + 36, ly, lx, ly + 44, col);
    display.fillTriangle(lx, ly - 44, lx - 36, ly, lx, ly + 44, col);
    display.fillTriangle(rx, ry - 44, rx + 36, ry, rx, ry + 44, col);
    display.fillTriangle(rx, ry - 44, rx - 36, ry, rx, ry + 44, col);
    display.fillCircle(lx, ly, 12, C_WHITE);
    display.fillCircle(rx, ry, 12, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_DAYDREAM) {
    display.fillCircle(lx, ly, 38, col);
    display.fillCircle(rx, ry, 38, col);
    display.fillRect(lx - 42, ly - 42, 84, 34, C_BG);
    display.fillRect(rx - 42, ry - 42, 84, 34, C_BG);
    display.fillCircle(lx + px, ly + 10 + py, 15, C_BG);
    display.fillCircle(rx + px, ry + 10 + py, 15, C_BG);
    return true;
  }

  // ================= 4: РОБОТ-АССИСТЕНТ (40..49) =================
  if (shape == EYE_BOT_LED_ROUND) {
    display.drawCircle(lx, ly, 40, col); display.drawCircle(lx, ly, 37, col);
    display.drawCircle(rx, ry, 40, col); display.drawCircle(rx, ry, 37, col);
    display.fillCircle(lx + px, ly + py, 22, col);
    display.fillCircle(rx + px, ry + py, 22, col);
    display.fillCircle(lx + px, ly + py, 8, C_BG);
    display.fillCircle(rx + px, ry + py, 8, C_BG);
    return true;
  }
  if (shape == EYE_BOT_VISOR_BAR) {
    display.drawRoundRect(16, ly - 32, 208, 64, 18, col);
    display.drawRoundRect(18, ly - 30, 204, 60, 16, col);
    int beamX = 120 + (int)(sin(millis() / 220.0f) * 74);
    display.fillRoundRect(beamX - 24, ly - 22, 48, 44, 10, col);
    display.fillRect(beamX - 6, ly - 16, 12, 32, C_WHITE);
    return true;
  }
  if (shape == EYE_BOT_PIXEL_GRID) {
    for (int gx = -2; gx <= 2; gx++) {
      for (int gy = -2; gy <= 2; gy++) {
        if (abs(gx) == 2 && abs(gy) == 2) continue;
        uint16_t c = (abs(gx + px / 8) <= 0 && abs(gy + py / 8) <= 0) ? C_WHITE : col;
        display.fillRect(lx + gx * 14 - 5, ly + gy * 14 - 5, 11, 11, c);
        display.fillRect(rx + gx * 14 - 5, ry + gy * 14 - 5, 11, 11, c);
      }
    }
    return true;
  }
  if (shape == EYE_BOT_TARGET) {
    display.drawCircle(lx, ly, 40, col);
    display.drawCircle(lx, ly, 26, col);
    display.fillCircle(lx + px, ly + py, 12, col);
    display.drawCircle(rx, ry, 40, col);
    display.drawCircle(rx, ry, 26, col);
    display.fillCircle(rx + px, ry + py, 12, col);
    return true;
  }
  if (shape == EYE_BOT_HAPPY_CARET) {
    for (int t = -5; t <= 5; t++) {
      display.drawLine(lx - 34, ly + 18 + t, lx, ly - 22 + t, col);
      display.drawLine(lx, ly - 22 + t, lx + 34, ly + 18 + t, col);
      display.drawLine(rx - 34, ry + 18 + t, rx, ry - 22 + t, col);
      display.drawLine(rx, ry - 22 + t, rx + 34, ry + 18 + t, col);
    }
    return true;
  }
  if (shape == EYE_BOT_LOADING) {
    display.drawCircle(lx, ly, 38, col);
    display.drawCircle(rx, ry, 38, col);
    float ang = (millis() / 160.0f);
    for (int k = 0; k < 8; k++) {
      float a = ang + k * 0.7854f;
      int r = (k == 0) ? 8 : 5;
      uint16_t c = (k < 3) ? C_WHITE : col;
      display.fillCircle(lx + cos(a) * 24, ly + sin(a) * 24, r, c);
      display.fillCircle(rx + cos(a) * 24, ry + sin(a) * 24, r, c);
    }
    return true;
  }
  if (shape == EYE_BOT_CYBORG) {
    display.fillCircle(lx, ly, 38, col);
    display.fillCircle(lx + px, ly + py, 16, C_BG);
    display.drawRoundRect(rx - 38, ry - 26, 76, 52, 10, C_RED);
    display.fillRoundRect(rx - 30, ry - 8, 60, 16, 6, C_RED);
    display.fillCircle(rx + px, ry, 6, C_WHITE);
    return true;
  }
  if (shape == EYE_BOT_SHIELD) {
    display.fillRoundRect(lx - 36, ly - 32, 72, 64, 8, col);
    display.fillRoundRect(rx - 36, ry - 32, 72, 64, 8, col);
    display.fillRoundRect(lx - 26, ly - 22, 52, 44, 4, C_BG);
    display.fillRoundRect(rx - 26, ry - 22, 52, 44, 4, C_BG);
    display.fillRect(lx - 14 + px, ly - 14 + py, 28, 28, col);
    display.fillRect(rx - 14 + px, ry - 14 + py, 28, 28, col);
    return true;
  }
  if (shape == EYE_BOT_EQUALIZER) {
    for (int b = -2; b <= 2; b++) {
      int h1 = 16 + ((int)(abs(sin(millis() / 150.0f + b)) * 48));
      int h2 = 16 + ((int)(abs(cos(millis() / 150.0f + b)) * 48));
      display.fillRect(lx + b * 14 - 5, ly + 32 - h1, 10, h1, col);
      display.fillRect(rx + b * 14 - 5, ry + 32 - h2, 10, h2, col);
    }
    return true;
  }
  if (shape == EYE_BOT_STANDBY) {
    display.fillRoundRect(lx - 38, ly - 9, 76, 18, 8, col);
    display.fillRoundRect(rx - 38, ry - 9, 76, 18, 8, col);
    display.fillRoundRect(lx - 20, ly - 3, 40, 6, 3, C_WHITE);
    display.fillRoundRect(rx - 20, ry - 3, 40, 6, 3, C_WHITE);
    return true;
  }

  return false;
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 7.2А: ГЛАЗА ПРИНЦЕССЫ (50..59)
// =========================================================================
bool drawSpecialEyesPairPart4(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 5: ПРИНЦЕССА (50..59) =================
  if (shape == EYE_PRN_LASHES) {
    display.fillCircle(lx, ly, 40, col);
    display.fillCircle(rx, ry, 40, col);
    display.fillCircle(lx + px, ly + py, 22, C_BG);
    display.fillCircle(rx + px, ry + py, 22, C_BG);
    display.fillCircle(lx - 9 + px, ly - 10 + py, 9, C_WHITE);
    display.fillCircle(rx - 9 + px, ry - 10 + py, 9, C_WHITE);
    drawEyelashes(lx, ly, 38, 38, true, col);
    drawEyelashes(rx, ry, 38, 38, false, col);
    return true;
  }
  if (shape == EYE_PRN_CROWN) {
    display.fillTriangle(88, 48, 98, 22, 110, 48, C_YELLOW);
    display.fillTriangle(106, 48, 120, 14, 134, 48, C_YELLOW);
    display.fillTriangle(130, 48, 142, 22, 152, 48, C_YELLOW);
    display.fillRoundRect(88, 44, 64, 10, 3, C_YELLOW);
    display.fillCircle(lx, ly + 8, 38, col);
    display.fillCircle(rx, ry + 8, 38, col);
    display.fillCircle(lx + px, ly + 8 + py, 20, C_BG);
    display.fillCircle(rx + px, ry + 8 + py, 20, C_BG);
    display.fillCircle(lx - 8 + px, ly - 2 + py, 8, C_WHITE);
    display.fillCircle(rx - 8 + px, ry - 2 + py, 8, C_WHITE);
    return true;
  }
  if (shape == EYE_PRN_HEART_BLUSH) {
    drawHeartShape(lx, ly - 4, 36, col);
    drawHeartShape(rx, ry - 4, 36, col);
    display.fillCircle(lx - 10, ly - 12, 6, C_WHITE);
    display.fillCircle(rx - 10, ry - 12, 6, C_WHITE);
    display.fillEllipse(lx - 14, ly + 46, 18, 8, C_PINK);
    display.fillEllipse(rx + 14, ry + 46, 18, 8, C_PINK);
    return true;
  }
  if (shape == EYE_PRN_DIAMOND) {
    display.fillTriangle(lx, ly - 42, lx + 34, ly, lx, ly + 42, col);
    display.fillTriangle(lx, ly - 42, lx - 34, ly, lx, ly + 42, col);
    display.fillTriangle(rx, ry - 42, rx + 34, ry, rx, ry + 42, col);
    display.fillTriangle(rx, ry - 42, rx - 34, ry, rx, ry + 42, col);
    display.fillCircle(lx, ly, 15, C_BG);
    display.fillCircle(rx, ry, 15, C_BG);
    display.fillCircle(lx - 4, ly - 4, 5, C_WHITE);
    display.fillCircle(rx - 4, ry - 4, 5, C_WHITE);
    return true;
  }
  if (shape == EYE_PRN_CUTE_WINK) {
    display.fillCircle(lx, ly, 40, col);
    display.fillCircle(lx + px, ly + py, 21, C_BG);
    display.fillCircle(lx - 9 + px, ly - 10 + py, 8, C_WHITE);
    drawEyelashes(lx, ly, 38, 38, true, col);
    for (int t = -3; t <= 3; t++) {
      display.drawCircle(rx, ry + 14 + t, 34, col);
    }
    display.fillRect(rx - 40, ry + 16, 80, 40, C_BG);
    display.drawLine(rx + 28, ry - 6, rx + 42, ry - 16, col);
    display.drawLine(rx + 18, ry - 14, rx + 30, ry - 26, col);
    return true;
  }
  if (shape == EYE_PRN_BOW_EYES) {
    display.fillTriangle(120, 38, 94, 22, 94, 54, C_PINK);
    display.fillTriangle(120, 38, 146, 22, 146, 54, C_PINK);
    display.fillCircle(120, 38, 8, C_WHITE);
    display.fillRoundRect(lx - 34, ly - 32, 68, 76, 30, col);
    display.fillRoundRect(rx - 34, ry - 32, 68, 76, 30, col);
    display.fillCircle(lx + px, ly + 6 + py, 20, C_BG);
    display.fillCircle(rx + px, ry + 6 + py, 20, C_BG);
    display.fillCircle(lx - 8 + px, ly - 4 + py, 8, C_WHITE);
    display.fillCircle(rx - 8 + px, ry - 4 + py, 8, C_WHITE);
    return true;
  }
  if (shape == EYE_PRN_PRINCESS_ARC) {
    for (int t = -3; t <= 3; t++) {
      display.drawCircle(lx, ly - 12 + t, 34, col);
      display.drawCircle(rx, ry - 12 + t, 34, col);
    }
    display.fillRect(0, ly - 52, 240, 42, C_BG);
    display.drawLine(lx - 26, ly + 12, lx - 36, ly + 26, col);
    display.drawLine(lx, ly + 22, lx, ly + 36, col);
    display.drawLine(rx + 26, ry + 12, rx + 36, ry + 26, col);
    display.drawLine(rx, ry + 22, rx, ry + 36, col);
    return true;
  }
  if (shape == EYE_PRN_ROYAL_GAZE) {
    display.fillRoundRect(lx - 36, ly - 32, 72, 68, 28, col);
    display.fillRoundRect(rx - 36, ry - 32, 72, 68, 28, col);
    display.fillRect(lx - 40, ly - 36, 80, 18, C_BG);
    display.fillRect(rx - 40, ry - 36, 80, 18, C_BG);
    display.fillCircle(lx + px, ly + 4 + py, 19, C_BG);
    display.fillCircle(rx + px, ry + 4 + py, 19, C_BG);
    display.fillCircle(lx - 7 + px, ly - 4 + py, 7, C_WHITE);
    display.fillCircle(rx - 7 + px, ry - 4 + py, 7, C_WHITE);
    display.drawLine(lx - 36, ly - 18, lx - 50, ly - 28, col);
    display.drawLine(rx + 36, ry - 18, rx + 50, ry - 28, col);
    return true;
  }
  if (shape == EYE_PRN_KISS) {
    display.fillCircle(lx, ly - 6, 38, col);
    display.fillCircle(lx + px, ly - 6 + py, 19, C_BG);
    display.fillCircle(lx - 8 + px, ly - 14 + py, 7, C_WHITE);
    for (int t = -3; t <= 3; t++) {
      display.drawCircle(rx, ry + 8 + t, 32, col);
    }
    display.fillRect(rx - 38, ry + 10, 76, 38, C_BG);
    drawHeartShape(120, 178, 14, C_PINK);
    return true;
  }
  if (shape == EYE_PRN_STAR_LASH) {
    display.fillCircle(lx, ly, 40, col);
    display.fillCircle(rx, ry, 40, col);
    drawStarShape(lx + px, ly + py, 20, C_BG);
    drawStarShape(rx + px, ry + py, 20, C_BG);
    drawEyelashes(lx, ly, 38, 38, true, col);
    drawEyelashes(rx, ry, 38, 38, false, col);
    return true;
  }
  return false;
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 7.2Б: ГЛАЗА НИНДЗЯ-КОТА (60..69) И РЕНДЕР
// =========================================================================
bool drawSpecialEyesPairPart5(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 6: НИНДЗЯ-КОТ (60..69) =================
  if (shape == EYE_NIN_MASK_SLIT) {
    display.drawRoundRect(10, ly - 32, 220, 64, 22, C_GRAY);
    display.fillTriangle(lx - 34, ly - 14, lx + 32, ly + 10, lx - 24, ly + 22, col);
    display.fillTriangle(rx + 34, ry - 14, rx - 32, ry + 10, rx + 24, ry + 22, col);
    display.fillCircle(lx + px / 2, ly + 4, 8, C_BG);
    display.fillCircle(rx + px / 2, ry + 4, 8, C_BG);
    return true;
  }
  if (shape == EYE_NIN_SHARINGAN) {
    display.fillCircle(lx, ly, 40, C_RED);
    display.fillCircle(rx, ry, 40, C_RED);
    display.drawCircle(lx, ly, 24, C_BG);
    display.drawCircle(rx, ry, 24, C_BG);
    display.fillCircle(lx, ly, 10, C_BG);
    display.fillCircle(rx, ry, 10, C_BG);
    float a0 = millis() / 220.0f;
    for (int k = 0; k < 3; k++) {
      float a = a0 + k * 2.0944f;
      display.fillCircle(lx + cos(a) * 24, ly + sin(a) * 24, 6, C_BG);
      display.fillCircle(rx + cos(a) * 24, ry + sin(a) * 24, 6, C_BG);
    }
    return true;
  }
  if (shape == EYE_NIN_STEALTH) {
    display.fillRoundRect(lx - 38, ly - 10, 76, 20, 8, col);
    display.fillRoundRect(rx - 38, ry - 10, 76, 20, 8, col);
    display.fillRect(lx - 4 + px, ly - 10, 8, 20, C_BG);
    display.fillRect(rx - 4 + px, ry - 10, 8, 20, C_BG);
    return true;
  }
  if (shape == EYE_NIN_SHURIKEN) {
    display.fillCircle(lx, ly, 40, col);
    display.fillCircle(rx, ry, 40, col);
    display.fillTriangle(lx, ly - 26, lx + 8, ly, lx - 8, ly, C_BG);
    display.fillTriangle(lx, ly + 26, lx + 8, ly, lx - 8, ly, C_BG);
    display.fillTriangle(lx - 26, ly, lx, ly - 8, lx, ly + 8, C_BG);
    display.fillTriangle(lx + 26, ly, lx, ly - 8, lx, ly + 8, C_BG);
    display.fillTriangle(rx, ry - 26, rx + 8, ry, rx - 8, ry, C_BG);
    display.fillTriangle(rx, ry + 26, rx + 8, ry, rx - 8, ry, C_BG);
    display.fillTriangle(rx - 26, ry, rx, ry - 8, rx, ry + 8, C_BG);
    display.fillTriangle(rx + 26, ry, rx, ry - 8, rx, ry + 8, C_BG);
    return true;
  }
  if (shape == EYE_NIN_BANDANA) {
    display.fillRect(10, 34, 220, 26, C_GRAY);
    display.fillRoundRect(86, 36, 68, 22, 4, C_LIGHT);
    display.drawLine(100, 47, 140, 47, C_BG);
    display.fillRoundRect(lx - 34, ly - 24, 68, 64, 20, col);
    display.fillRoundRect(rx - 34, ry - 24, 68, 64, 20, col);
    display.fillCircle(lx + px, ly + 8 + py, 16, C_BG);
    display.fillCircle(rx + px, ry + 8 + py, 16, C_BG);
    return true;
  }
  if (shape == EYE_NIN_FOCUS) {
    display.fillRoundRect(lx - 35, ly - 38, 70, 76, 26, col);
    display.fillRoundRect(rx - 35, ry - 38, 70, 76, 26, col);
    display.fillRoundRect(lx - 5 + px, ly - 30, 10, 60, 5, C_BG);
    display.fillRoundRect(rx - 5 + px, ry - 30, 10, 60, 5, C_BG);
    return true;
  }
  if (shape == EYE_NIN_SHADOW_WINK) {
    display.fillTriangle(lx - 36, ly - 16, lx + 34, ly + 8, lx - 26, ly + 24, col);
    display.fillCircle(lx + 4, ly + 4, 8, C_BG);
    for (int t = -3; t <= 3; t++) {
      display.drawLine(rx - 34, ry + 12 + t, rx, ry - 14 + t, col);
      display.drawLine(rx, ry - 14 + t, rx + 34, ry + 12 + t, col);
    }
    return true;
  }
  if (shape == EYE_NIN_DRAGON) {
    display.fillTriangle(lx - 38, ly - 22, lx + 36, ly + 10, lx - 28, ly + 32, C_ORANGE);
    display.fillTriangle(rx + 38, ry - 22, rx - 36, ry + 10, rx + 28, ry + 32, C_ORANGE);
    display.fillRoundRect(lx - 4, ly - 16, 8, 36, 4, C_BG);
    display.fillRoundRect(rx - 4, ry - 16, 8, 36, 4, C_BG);
    return true;
  }
  if (shape == EYE_NIN_STRIKE) {
    display.fillRoundRect(lx - 36, ly - 28, 72, 56, 16, col);
    display.fillRoundRect(rx - 36, ry - 28, 72, 56, 16, col);
    display.fillTriangle(lx - 40, ly - 32, lx + 40, ly - 32, lx + 40, ly + 6, C_BG);
    display.fillTriangle(rx - 40, ry - 32, rx + 40, ry - 32, rx - 40, ry + 6, C_BG);
    display.drawLine(24, 186, 216, 44, C_WHITE);
    display.drawLine(25, 187, 217, 45, C_WHITE);
    return true;
  }
  if (shape == EYE_NIN_ZEN) {
    for (int t = -3; t <= 3; t++) {
      display.drawLine(lx - 36, ly + t, lx + 36, ly + t, col);
      display.drawLine(rx - 36, ry + t, rx + 36, ry + t, col);
    }
    display.drawCircle(120, 46, 14, col);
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
      display.fillRoundRect(lx - 36, ly - 4, 72, 8, 4, col);
      display.fillRoundRect(rx - 36, ry - 4, 72, 8, 4, col);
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
    for (int t = -3; t <= 3; t++) {
      display.drawCircle(cx, cy - 12 + t, 34, e.color);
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
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 8 ИЗ 20: ЛОГИКА НАСТРОЕНИЙ И ПАСХАЛКИ
// =========================================================================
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
    // Вечеринка: цветные конфетти вокруг глаз
    uint16_t cols[5] = { C_PINK, C_YELLOW, C_CYAN, C_GREEN, C_ORANGE };
    for (int i = 0; i < 18; i++) {
      int cx = (i * 37 + (t / 12)) % 236 + 2;
      int cy = (i * 53 + (t / 8)) % 236 + 2;
      display.fillCircle(cx, cy, 3, cols[i % 5]);
    }
  } else if (currentSecretAnim == 2) {
    // Поглаживание: сердечки поднимаются вверх
    for (int i = 0; i < 5; i++) {
      int hx = 36 + i * 42;
      int hy = 220 - ((t / 10 + i * 45) % 210);
      display.drawBitmap(hx, hy, bmp_heart, 16, 16, C_PINK);
    }
  } else if (currentSecretAnim == 3) {
    // Режим Матрицы: зелёные символы по краям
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
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 9 ИЗ 20: ИИ-ДВИЖОК И ПИКСЕЛЬ-АРТ 16x16
// =========================================================================
uint16_t aiArtCanvas[16][16];
bool hasCustomAiArt = false;

String urlEncode(String str) {
  String encoded = "";
  char c;
  char code0;
  char code1;
  for (unsigned int i = 0; i < str.length(); i++) {
    c = str.charAt(i);
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += c;
    } else if (c == ' ') {
      encoded += "%20";
    } else {
      code1 = (c & 0xf) + '0';
      if ((c & 0xf) > 9) code1 = (c & 0xf) - 10 + 'A';
      c = (c >> 4) & 0xf;
      code0 = c + '0';
      if (c > 9) code0 = c - 10 + 'A';
      encoded += '%';
      encoded += code0;
      encoded += code1;
    }
  }
  return encoded;
}

uint16_t charToArtColor(char ch) {
  switch (ch) {
    case 'R': case 'r': return C_RED;
    case 'G': case 'g': return C_GREEN;
    case 'B': case 'b': return C_BLUE;
    case 'C': case 'c': return C_CYAN;
    case 'Y': case 'y': return C_YELLOW;
    case 'O': case 'o': return C_ORANGE;
    case 'P': case 'p': return C_PINK;
    case 'M': case 'm': return C_PURPLE;
    case 'W': case 'w': return C_WHITE;
    case 'L': case 'l': return C_LIGHT;
    case 'D': case 'd': return C_GRAY;
    default: return C_BG;
  }
}

void fetchAiThought(String promptText) {
  if (WiFi.status() != WL_CONNECTED) {
    lastAiError = "Нет Wi-Fi";
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(10000);

  String sysRole = "Ты настольный робот Кот-Батон (характер: ";
  sysRole += personalityNames[currentPersonality];
  sysRole += "). Ответь на русском очень коротко (1-2 предложения, до 95 символов), остроумно и без эмодзи.";

  String fullQuery = sysRole + " Запрос: " + promptText;
  String hostPart1 = "https://text.";
  String hostPart2 = "pollinations.ai/";
  String apiEndpoint = hostPart1 + hostPart2 + urlEncode(fullQuery);

  if (http.begin(client, apiEndpoint)) {
    int httpCode = http.GET();
    if (httpCode == 200) {
      String payload = http.getString();
      payload.trim();
      payload.replace("\n", " ");
      payload.replace("\r", "");
      if (payload.length() > 3) {
        aiThought = payload;
        lastAiError = "";
        lastAiCallTime = millis();
      }
    } else {
      lastAiError = "HTTP " + String(httpCode);
    }
    http.end();
  } else {
    lastAiError = "Ошибка сети";
  }
}

void fetchAiCatArt(String customSubject) {
  String subj = customSubject;
  if (subj.length() == 0) {
    const char* topics[8] = {
      "рыбка", "сердечко", "космос", "ракета", "кактус", "котик", "солнце", "алмаз"
    };
    subj = topics[random(0, 8)];
  }
  lastAiArtPrompt = subj;
  aiArtCounter++;
  savePreferences();

  if (WiFi.status() != WL_CONNECTED) {
    hasCustomAiArt = false;
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(12000);

  String artPrompt = "Нарисуй пиксель-арт 16x16 на тему: " + subj +
    ". Верни ТОЛЬКО 16 строк по 16 букв без пробелов и текста. "
    "Цвета: .=чёрный, R=красный, G=зелёный, B=синий, C=голубой, Y=жёлтый, O=оранжевый, P=розовый, W=белый.";
  String hostPart1 = "https://text.";
  String hostPart2 = "pollinations.ai/";
  String apiEndpoint = hostPart1 + hostPart2 + urlEncode(artPrompt);

  if (http.begin(client, apiEndpoint)) {
    int code = http.GET();
    if (code == 200) {
      String raw = http.getString();
      String clean = "";
      for (unsigned int i = 0; i < raw.length(); i++) {
        char c = raw.charAt(i);
        if (strchr(".RrGgBbCcYyOoPpMmWwLlDd", c) != nullptr) {
          clean += c;
        }
      }
      if (clean.length() >= 256) {
        for (int y = 0; y < 16; y++) {
          for (int x = 0; x < 16; x++) {
            aiArtCanvas[y][x] = charToArtColor(clean.charAt(y * 16 + x));
          }
        }
        hasCustomAiArt = true;
      }
    }
    http.end();
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 10 ИЗ 20: ЭКРАН 3 (ЧАТ ИИ) И ЭКРАН 4 (АРТ)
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
  if (millis() - aiPageOpenedTime > 45000) {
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
  u8g2_for_adafruit_gfx.print("МЫСЛИ КОТА ИИ");

  display.fillRoundRect(8, 48, 224, 152, 12, C_DARK_CARD);
  display.drawRoundRect(8, 48, 224, 152, 12, C_BLUE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  drawWrappedUtf8(aiThought, 16, 72, 208, 23, 6);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(14, 226);
  if (lastAiError.length() > 0) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.print(lastAiError);
  } else {
    u8g2_for_adafruit_gfx.print("Тап — новая мысль");
  }
}

// Встроенные 16x16 пиксель-арты (по 16 символов на строку)
const char* builtinArts[8][16] = {
  { // 0: Котик
    "..W..........W..",
    ".WPW........WPW.",
    ".WPPW......WPPW.",
    ".WWWWWWWWWWWWWW.",
    "WWWWWWWWWWWWWWWW",
    "WWCCWWWWWWWWCCWW",
    "WWCBWWWWWWWWCBWW",
    "WWWWWWWWWWWWWWWW",
    "WWWWWWWPPWWWWWWW",
    "WWWWWWPPPPWWWWWW",
    ".WWWWWWWWWWWWWW.",
    "..WWWWWWWWWWWW..",
    "...WWWWWWWWWW...",
    "....WWWWWWWW....",
    ".....WWWWWW.....",
    "................"
  },
  { // 1: Рыбка
    "................",
    "......CCCC......",
    "....CCCCCCCC....",
    "..CCCCCCCCCCCC..",
    ".CCCCWCCCCCCCCCC",
    "CCCCWBCCCCCCCCCC",
    "CCCCCCCCCCCCCCCC",
    ".CCCCCCCCCCCCCC.",
    "..CCCCCCCCCCCC..",
    "....CCCCCCCC....",
    "......CCCC......",
    ".....CC..CC.....",
    "....CC....CC....",
    "................",
    "................",
    "................"
  },
  { // 2: Сердечко
    "................",
    "..RRR......RRR..",
    ".RRRRR....RRRRR.",
    "RRRRRRR..RRRRRRR",
    "RRRRRRRRRRRRRRRR",
    "RRWWRRRRRRRRRRRR",
    "RRWRRRRRRRRRRRRR",
    "RRRRRRRRRRRRRRRR",
    ".RRRRRRRRRRRRRR.",
    "..RRRRRRRRRRRR..",
    "...RRRRRRRRRR...",
    "....RRRRRRRR....",
    ".....RRRRRR.....",
    "......RRRR......",
    ".......RR.......",
    "................"
  },
  { // 3: Кактус
    ".......GG.......",
    "......GGGG......",
    "..GG..GGGG..GG..",
    ".GGGG.GGGG.GGGG.",
    ".GGGG.GGGG.GGGG.",
    ".GGGGGGGGGGGGGG.",
    "..GGGGGGGGGGGG..",
    "......GGGG......",
    "......GGGG......",
    "....OOOOOOOO....",
    "...OOOOOOOOOO...",
    "...OOOOOOOOOO...",
    "....OOOOOOOO....",
    "....OOOOOOOO....",
    "................",
    "................"
  },
  { // 4: Ракета
    ".......RR.......",
    "......RRRR......",
    "......RRRR......",
    ".....WWWWWW.....",
    ".....WWCCWW.....",
    ".....WWCCWW.....",
    ".....WWWWWW.....",
    "....WWWWWWWW....",
    "...RRWWWWWWRR...",
    "..RRRWWWWWWRRR..",
    ".RRRRWWWWWWWRRRR",
    ".....OOOOOO.....",
    "......YYYY......",
    ".......YY.......",
    "................",
    "................"
  },
  { // 5: Солнышко
    ".......YY.......",
    "..Y....YY....Y..",
    "...Y..YYYY..Y...",
    ".....YYYYYY.....",
    "....YYYYYYYY....",
    ".YYYYYYYYYYYYYY.",
    "YYYYYYYYYYYYYYYY",
    ".YYYYYYYYYYYYYY.",
    "....YYYYYYYY....",
    ".....YYYYYY.....",
    "...Y..YYYY..Y...",
    "..Y....YY....Y..",
    ".......YY.......",
    "................",
    "................",
    "................"
  },
  { // 6: Клубничка
    "......GGGG......",
    ".....GGGGGG.....",
    "....RRRRRRRR....",
    "...RRWRRRRRRR...",
    "..RRRRRRRRWRRR..",
    "..RRRRRRRRRRRR..",
    "..RRRRWRRRRRRR..",
    "...RRRRRRRRWR...",
    "...RRRRRRRRRR...",
    "....RRRRRRRR....",
    ".....RRRRRR.....",
    "......RRRR......",
    ".......RR.......",
    "................",
    "................",
    "................"
  },
  { // 7: Алмаз
    "................",
    "....CCCCCCCC....",
    "...CCWWCCCCCC...",
    "..CCWCCCCCCCCC..",
    ".CCCCCCCCCCCCCC.",
    "CCCCCCCCCCCCCCCC",
    ".CCCCCCCCCCCCCC.",
    "..CCCCCCCCCCCC..",
    "...CCCCCCCCCC...",
    "....CCCCCCCC....",
    ".....CCCCCC.....",
    "......CCCC......",
    ".......CC.......",
    "................",
    "................",
    "................"
  }
};

void drawAiArtPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(16, 26);
  u8g2_for_adafruit_gfx.print("ПИКСЕЛЬ-АРТ #");
  u8g2_for_adafruit_gfx.print(aiArtCounter);

  int startX = 40;
  int startY = 44;
  int cell = 10;

  display.drawRect(startX - 2, startY - 2, 164, 164, C_CYAN);

  for (int y = 0; y < 16; y++) {
    for (int x = 0; x < 16; x++) {
      uint16_t c = hasCustomAiArt
        ? aiArtCanvas[y][x]
        : charToArtColor(builtinArts[builtinArtIndex % 8][y][x]);
      display.fillRect(startX + x * cell, startY + y * cell, cell - 1, cell - 1, c);
    }
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(16, 228);
  u8g2_for_adafruit_gfx.print("Тап — сменить рисунок");
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 11 ИЗ 20: ЭКРАН 1 (ЧАСЫ) И ЭКРАН 7 (КАЛЕНДАРЬ)
// =========================================================================
String tzString = "YEKT-5";
String cityName = "Магнитогорск";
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
    u8g2_for_adafruit_gfx.print("Синхронизация");
    u8g2_for_adafruit_gfx.setCursor(52, 136);
    u8g2_for_adafruit_gfx.print("времени...");
    return;
  }

  if (clockSubMode == 0) {
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&now, &t);

    // Верхняя плашка с датой и днём недели крупным шрифтом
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

    // Огромные цифры часов и минут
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

    // Секундная шкала прогресса
    int secBarW = (t.tm_sec * 216) / 59;
    display.drawRoundRect(10, 152, 220, 12, 6, C_GRAY);
    if (secBarW > 4) {
      display.fillRoundRect(12, 154, secBarW, 8, 4, C_EYE_CYAN);
    }

    // Нижняя строка: город и секунды
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    String shortCity = cityName;
    if (shortCity.length() > 26) shortCity = shortCity.substring(0, 26);
    u8g2_for_adafruit_gfx.setCursor(12, 194);
    u8g2_for_adafruit_gfx.print(shortCity);

    char secBuf[16];
    snprintf(secBuf, sizeof(secBuf), "%02d сек", t.tm_sec);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(166, 194);
    u8g2_for_adafruit_gfx.print(secBuf);

    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(22, 226);
    u8g2_for_adafruit_gfx.print("Тап — мир. время");
  } else {
    // Подэкран 1: Мировое время (Москва и Токио)
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(45, 28);
    u8g2_for_adafruit_gfx.print("МИРОВОЕ ВРЕМЯ");

    // Карточка Москва (UTC+3)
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

    // Карточка Токио (UTC+9)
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

    // Возврат часового пояса
    setenv("TZ", tzString.c_str(), 1);
    tzset();

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(28, 228);
    u8g2_for_adafruit_gfx.print("Тап — дом. часы");
  }
}

bool isRussianHoliday(int day, int month1to12) {
  if (month1to12 == 1 && day >= 1 && day <= 8) return true;
  if (month1to12 == 2 && day == 23) return true;
  if (month1to12 == 3 && day == 8) return true;
  if (month1to12 == 5 && (day == 1 || day == 9)) return true;
  if (month1to12 == 6 && day == 12) return true;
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

  // Шапка месяца крупно
  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  char headBuf[24];
  snprintf(headBuf, sizeof(headBuf), "%s %d", calMonthsTitle[month], year);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  int hw = u8g2_for_adafruit_gfx.getUTF8Width(headBuf);
  u8g2_for_adafruit_gfx.setCursor((240 - hw) / 2, 28);
  u8g2_for_adafruit_gfx.print(headBuf);

  // Дни недели ПН..ВС
  const char* dn[7] = { "ПН", "ВТ", "СР", "ЧТ", "ПТ", "СБ", "ВС" };
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  for (int i = 0; i < 7; i++) {
    u8g2_for_adafruit_gfx.setForegroundColor(i >= 5 ? C_RED : C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(12 + i * 32, 54);
    u8g2_for_adafruit_gfx.print(dn[i]);
  }

  // Первый день месяца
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
  u8g2_for_adafruit_gfx.print("Тап — след. месяц");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 12.1: ЗАГРУЗКА ПОГОДЫ И КАЧЕСТВА ВОЗДУХА
// =========================================================================
float cityLat = 53.4071f;
float cityLon = 58.9791f;

float weatherTemp = 0.0f;
float weatherFeelsLike = 0.0f;
int weatherHumidity = 55;
int weatherPressureMm = 742;
float weatherWindMs = 3.2f;
int weatherCode = 0;

float forecastMin[3] = { -5.0f, -6.0f, -4.0f };
float forecastMax[3] = { -1.0f, -2.0f,  0.0f };
int forecastCode[3]  = { 0, 2, 3 };

int airQualityAqi = 24;
float uvIndexVal = 1.2f;
float geomagKp = 2.0f;

int weatherSubPage = 0;
unsigned long lastWeatherUpdate = 0;
bool weatherLoaded = false;

String getWeatherDescRu(int code) {
  if (code == 0) return "Ясно, солнечно";
  if (code <= 3) return "Переменная облачн.";
  if (code == 45 || code == 48) return "Туман, изморозь";
  if (code >= 51 && code <= 67) return "Дождь, морось";
  if (code >= 71 && code <= 77) return "Снегопад";
  if (code >= 80 && code <= 82) return "Ливневый дождь";
  if (code >= 85 && code <= 86) return "Снежные заряды";
  if (code >= 95) return "Гроза";
  return "Облачно";
}

void fetchWeatherData() {
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(10000);

  String urlStr = "https://";
  urlStr += "api.open-";
  urlStr += "meteo";
  urlStr += ".com/v1/forecast?latitude=" + String(cityLat, 4) +
            "&longitude=" + String(cityLon, 4) +
            "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,surface_pressure,wind_speed_10m" +
            "&daily=weather_code,temperature_2m_max,temperature_2m_min,uv_index_max&wind_speed_unit=ms&timezone=auto&forecast_days=3";

  if (http.begin(client, urlStr)) {
    int code = http.GET();
    if (code == 200) {
      JSONVar doc = JSON.parse(http.getString());
      if (JSON.typeof(doc) != "undefined") {
        weatherTemp       = (double)doc["current"]["temperature_2m"];
        weatherFeelsLike  = (double)doc["current"]["apparent_temperature"];
        weatherHumidity   = (int)doc["current"]["relative_humidity_2m"];
        double hpa        = (double)doc["current"]["surface_pressure"];
        weatherPressureMm = (int)(hpa * 0.750062);
        weatherWindMs     = (double)doc["current"]["wind_speed_10m"];
        weatherCode       = (int)doc["current"]["weather_code"];

        for (int i = 0; i < 3; i++) {
          forecastMin[i]  = (double)doc["daily"]["temperature_2m_min"][i];
          forecastMax[i]  = (double)doc["daily"]["temperature_2m_max"][i];
          forecastCode[i] = (int)doc["daily"]["weather_code"][i];
        }
        uvIndexVal = (double)doc["daily"]["uv_index_max"][0];
        weatherLoaded = true;
        lastWeatherUpdate = millis();
      }
    }
    http.end();
  }

  String airStr = "https://";
  airStr += "air-quality-api.open-";
  airStr += "meteo";
  airStr += ".com/v1/air-quality?latitude=" + String(cityLat, 4) +
            "&longitude=" + String(cityLon, 4) + "&current=european_aqi";

  if (http.begin(client, airStr)) {
    if (http.GET() == 200) {
      JSONVar aDoc = JSON.parse(http.getString());
      if (JSON.typeof(aDoc) != "undefined") {
        airQualityAqi = (int)aDoc["current"]["european_aqi"];
      }
    }
    http.end();
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 12.2: ОТРИСОВКА 5 ПОДЭКРАНОВ ПОГОДЫ
// =========================================================================
void drawWeatherPage() {
  display.fillScreen(C_BG);

  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  String cShort = cityName;
  if (cShort.length() > 18) cShort = cShort.substring(0, 18);
  u8g2_for_adafruit_gfx.setCursor(14, 26);
  u8g2_for_adafruit_gfx.print(cShort);

  char pgInd[10];
  snprintf(pgInd, sizeof(pgInd), "%d/5", weatherSubPage + 1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(196, 26);
  u8g2_for_adafruit_gfx.print(pgInd);

  if (weatherSubPage == 0) {
    // 0: СЕЙЧАС
    const unsigned char* bmp = bmp_clear;
    uint16_t bmpCol = C_YELLOW;
    if (weatherCode >= 51) { bmp = bmp_rain; bmpCol = C_BLUE; }
    else if (weatherCode > 0) { bmp = bmp_clouds; bmpCol = C_LIGHT; }
    display.drawBitmap(18, 54, bmp, 32, 32, bmpCol);

    char tStr[16];
    snprintf(tStr, sizeof(tStr), "%+.0f°C", weatherTemp);
    display.setFont(&FreeSansBold18pt7b);
    display.setTextColor(C_WHITE);
    display.setCursor(64, 84);
    display.print(tStr);
    display.setFont(NULL);

    display.fillRoundRect(8, 102, 224, 96, 12, C_DARK_CARD);
    display.drawRoundRect(8, 102, 224, 96, 12, C_BLUE);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    drawWrappedUtf8(getWeatherDescRu(weatherCode), 18, 128, 204, 24, 2);

    char feelBuf[28];
    snprintf(feelBuf, sizeof(feelBuf), "Ощущ.: %+.0f°C", weatherFeelsLike);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(18, 184);
    u8g2_for_adafruit_gfx.print(feelBuf);
  }
  else if (weatherSubPage == 1) {
    // 1: МЕТЕОСТАНЦИЯ
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(44, 58);
    u8g2_for_adafruit_gfx.print("МЕТЕОСТАНЦИЯ");

    display.fillRoundRect(10, 68, 220, 40, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(18, 95);
    u8g2_for_adafruit_gfx.print("Влажн.: ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.print(String(weatherHumidity) + " %");

    display.fillRoundRect(10, 114, 220, 40, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(18, 141);
    u8g2_for_adafruit_gfx.print("Давл.: ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.print(String(weatherPressureMm) + " мм");

    display.fillRoundRect(10, 160, 220, 40, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(18, 187);
    u8g2_for_adafruit_gfx.print("Ветер: ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.print(String(weatherWindMs, 1) + " м/с");
  }
  else if (weatherSubPage == 2) {
    // 2: ПРОГНОЗ НА 3 ДНЯ
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(32, 58);
    u8g2_for_adafruit_gfx.print("ПРОГНОЗ 3 ДНЯ");

    const char* dayLabels[3] = { "Сегод.", "Завтра", "Послез." };
    for (int i = 0; i < 3; i++) {
      int y = 68 + i * 46;
      display.fillRoundRect(10, y, 220, 40, 8, C_DARK_CARD);
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
      u8g2_for_adafruit_gfx.setCursor(18, y + 25);
      u8g2_for_adafruit_gfx.print(dayLabels[i]);

      const unsigned char* mb = mini_sun;
      uint16_t mc = C_YELLOW;
      if (forecastCode[i] >= 51) { mb = mini_rain; mc = C_BLUE; }
      else if (forecastCode[i] > 0) { mb = mini_cloud; mc = C_LIGHT; }
      display.drawBitmap(96, y + 12, mb, 16, 16, mc);

      char rng[20];
      snprintf(rng, sizeof(rng), "%+.0f..%+.0f°", forecastMin[i], forecastMax[i]);
      u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(122, y + 27);
      u8g2_for_adafruit_gfx.print(rng);
    }
  }
  else if (weatherSubPage == 3) {
    // 3: ВОЗДУХ И УФ
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(45, 58);
    u8g2_for_adafruit_gfx.print("ВОЗДУХ И УФ");

    display.fillRoundRect(10, 68, 220, 62, 10, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(20, 88);
    u8g2_for_adafruit_gfx.print("Воздух (AQI)");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(airQualityAqi <= 50 ? C_GREEN : C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(20, 118);
    u8g2_for_adafruit_gfx.print(String(airQualityAqi) + (airQualityAqi <= 50 ? " — Отлично" : " — Норма"));

    display.fillRoundRect(10, 138, 220, 62, 10, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(20, 158);
    u8g2_for_adafruit_gfx.print("УФ-индекс (макс.)");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(uvIndexVal < 3.0f ? C_GREEN : C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(20, 188);
    u8g2_for_adafruit_gfx.print(String(uvIndexVal, 1) + (uvIndexVal < 3.0f ? " — Низкий" : " — Умерен."));
  }
  else {
    // 4: МАГНИТНЫЕ БУРИ
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(32, 58);
    u8g2_for_adafruit_gfx.print("МАГНИТНЫЕ БУРИ");

    display.fillRoundRect(10, 72, 220, 124, 12, C_DARK_CARD);
    display.drawRoundRect(10, 72, 220, 124, 12, geomagKp >= 5.0f ? C_RED : C_GREEN);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(22, 104);
    u8g2_for_adafruit_gfx.print("Индекс Kp: ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.print(String(geomagKp, 1));

    u8g2_for_adafruit_gfx.setForegroundColor(geomagKp >= 5.0f ? C_RED : C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(22, 142);
    u8g2_for_adafruit_gfx.print(geomagKp >= 5.0f ? "Геомагнит. буря!" : "Магнитосфера");
    u8g2_for_adafruit_gfx.setCursor(22, 170);
    u8g2_for_adafruit_gfx.print(geomagKp >= 5.0f ? "Берегите себя" : "спокойна");
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 228);
  u8g2_for_adafruit_gfx.print("Тап — след. вкладка");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 13 ИЗ 20: ЭКРАН 5 (КНБ) И ЭКРАН 6 (КАКТУС)
// =========================================================================
int rpsPlayerChoice = -1; // -1=ожидание, 0=Камень, 1=Ножницы, 2=Бумага
int rpsBotChoice = -1;
int rpsScoreYou = 0;
int rpsScoreBot = 0;
String rpsResultText = "Нажми для игры!";

void startRpsGame() {
  rpsPlayerChoice = random(0, 3);
  rpsBotChoice = random(0, 3);
  if (rpsPlayerChoice == rpsBotChoice) {
    rpsResultText = "Ничья!";
    playTapSound();
  } else if ((rpsPlayerChoice == 0 && rpsBotChoice == 1) ||
             (rpsPlayerChoice == 1 && rpsBotChoice == 2) ||
             (rpsPlayerChoice == 2 && rpsBotChoice == 0)) {
    rpsScoreYou++;
    rpsResultText = "Ты победил!";
    playHappySound();
  } else {
    rpsScoreBot++;
    rpsResultText = "Кот выиграл!";
    playNote(330, 140);
  }
}

void drawRpsIcon(int choice, int cx, int cy, uint16_t col) {
  display.drawCircle(cx, cy, 34, col);
  display.drawCircle(cx, cy, 32, col);
  const unsigned char* bmp = bmp_rock;
  if (choice == 1) bmp = bmp_scissors;
  else if (choice == 2) bmp = bmp_paper;
  display.drawBitmap(cx - 12, cy - 12, bmp, 24, 24, col);
}

void drawRpsPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  char scBuf[32];
  snprintf(scBuf, sizeof(scBuf), "СЧЁТ: ТЫ %d : %d КОТ", rpsScoreYou, rpsScoreBot);
  int sw = u8g2_for_adafruit_gfx.getUTF8Width(scBuf);
  u8g2_for_adafruit_gfx.setCursor((240 - sw) / 2, 27);
  u8g2_for_adafruit_gfx.print(scBuf);

  if (rpsPlayerChoice < 0) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(36, 98);
    u8g2_for_adafruit_gfx.print("КАМЕНЬ-НОЖН.");
    u8g2_for_adafruit_gfx.setCursor(78, 124);
    u8g2_for_adafruit_gfx.print("БУМАГА");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(28, 168);
    u8g2_for_adafruit_gfx.print("Тап — сыграть раунд");
    return;
  }

  const char* names[3] = { "Камень", "Ножн.", "Бумага" };
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(44, 58);
  u8g2_for_adafruit_gfx.print("ТЫ");
  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(164, 58);
  u8g2_for_adafruit_gfx.print("КОТ");

  drawRpsIcon(rpsPlayerChoice, 62, 102, C_CYAN);
  drawRpsIcon(rpsBotChoice, 178, 102, C_PINK);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(34, 152);
  u8g2_for_adafruit_gfx.print(names[rpsPlayerChoice]);
  u8g2_for_adafruit_gfx.setCursor(150, 152);
  u8g2_for_adafruit_gfx.print(names[rpsBotChoice]);

  display.fillRoundRect(12, 166, 216, 36, 10, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  int rw = u8g2_for_adafruit_gfx.getUTF8Width(rpsResultText.c_str());
  u8g2_for_adafruit_gfx.setCursor((240 - rw) / 2, 190);
  u8g2_for_adafruit_gfx.print(rpsResultText);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(34, 228);
  u8g2_for_adafruit_gfx.print("Тап — новый раунд");
}

// ЦИФРОВОЙ КАКТУС В ГОРШКЕ
int cactusWater = 75;
int cactusSun = 80;
int cactusLove = 60;
int cactusLevel = 1;
bool cactusLampOn = false;

void careCactus(int action) {
  if (action == 0) {
    // Полив
    cactusWater = min(100, cactusWater + 25);
    cactusLove = min(100, cactusLove + 10);
    playHappySound();
  } else if (action == 1) {
    // Фитолампа
    cactusLampOn = !cactusLampOn;
    cactusSun = min(100, cactusSun + 20);
    playTapSound();
  } else {
    // Витамины
    cactusLove = min(100, cactusLove + 30);
    cactusWater = min(100, cactusWater + 10);
    playLevelUpMelody();
  }
  int total = cactusWater + cactusSun + cactusLove;
  cactusLevel = constrain(total / 60 + 1, 1, 5);
}

void drawCactusPage() {
  display.fillScreen(C_BG);

  if (cactusLampOn) {
    display.fillTriangle(120, 8, 30, 140, 210, 140, 0x2104);
    display.fillRoundRect(84, 6, 72, 10, 4, C_PINK);
  }

  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(16, 26);
  u8g2_for_adafruit_gfx.print("КАКТУС • LVL ");
  u8g2_for_adafruit_gfx.print(cactusLevel);

  // Горшок
  display.fillTriangle(82, 144, 158, 144, 146, 188, C_ORANGE);
  display.fillTriangle(82, 144, 94, 188, 146, 188, C_ORANGE);
  display.fillRoundRect(76, 136, 88, 12, 4, 0xC300);

  // Стебель кактуса растёт с уровнем
  int h = 42 + cactusLevel * 10;
  int topY = 136 - h;
  display.fillRoundRect(104, topY, 32, h, 14, C_GREEN);
  if (cactusLevel >= 2) {
    display.fillRoundRect(82, topY + 22, 22, 12, 5, C_GREEN);
    display.fillRoundRect(82, topY + 8, 12, 24, 5, C_GREEN);
  }
  if (cactusLevel >= 3) {
    display.fillRoundRect(136, topY + 28, 22, 12, 5, C_GREEN);
    display.fillRoundRect(146, topY + 12, 12, 26, 5, C_GREEN);
  }
  if (cactusLevel >= 4) {
    // Цветок на макушке
    display.fillCircle(120, topY - 4, 8, C_PINK);
    display.fillCircle(120, topY - 4, 3, C_YELLOW);
  }

  // Показатели крупно
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(12, 212);
  u8g2_for_adafruit_gfx.print("Вода:");
  u8g2_for_adafruit_gfx.print(cactusWater);
  u8g2_for_adafruit_gfx.print("%");

  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(126, 212);
  u8g2_for_adafruit_gfx.print("Свет:");
  u8g2_for_adafruit_gfx.print(cactusSun);
  u8g2_for_adafruit_gfx.print("%");

  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(26, 232);
  u8g2_for_adafruit_gfx.print("Тап — полить кактус");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 14 ИЗ 20: ЭКРАНЫ 8, 9, 10 (КУБИКИ И МОНЕТКА)
// =========================================================================
int diceD6Value = 6;
int coinState = 0; // 0 = ОРЁЛ, 1 = РЕШКА
int polyDiceSides = 20; // 12 или 20
int polyDiceValue = 20;

bool fortuneCookieActive = false;
String fortuneText = "Сегодня тебя ждёт приятный сюрприз!";
int page10TapCount = 0;
unsigned long page10FirstTap = 0;

void rollDiceD6() {
  for (int i = 0; i < 6; i++) {
    diceD6Value = random(1, 7);
    playNote(600 + i * 90, 22);
  }
  diceD6Value = random(1, 7);
  playHappySound();
}

void drawDiceD6Page() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(58, 29);
  u8g2_for_adafruit_gfx.print("КУБИК D6");

  int boxX = 60, boxY = 56, boxS = 120;
  display.fillRoundRect(boxX, boxY, boxS, boxS, 20, C_WHITE);
  display.drawRoundRect(boxX - 2, boxY - 2, boxS + 4, boxS + 4, 22, C_CYAN);

  int c = 120;
  int l = 88, r = 152, t = 84, b = 148, m = 116;
  int dotR = 12;

  if (diceD6Value == 1 || diceD6Value == 3 || diceD6Value == 5)
    display.fillCircle(c, m, dotR, C_RED);
  if (diceD6Value >= 2) {
    display.fillCircle(l, t, dotR, C_BG);
    display.fillCircle(r, b, dotR, C_BG);
  }
  if (diceD6Value >= 4) {
    display.fillCircle(r, t, dotR, C_BG);
    display.fillCircle(l, b, dotR, C_BG);
  }
  if (diceD6Value == 6) {
    display.fillCircle(l, m, dotR, C_BG);
    display.fillCircle(r, m, dotR, C_BG);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  char res[24];
  snprintf(res, sizeof(res), "Выпало: %d", diceD6Value);
  int rw = u8g2_for_adafruit_gfx.getUTF8Width(res);
  u8g2_for_adafruit_gfx.setCursor((240 - rw) / 2, 204);
  u8g2_for_adafruit_gfx.print(res);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(32, 228);
  u8g2_for_adafruit_gfx.print("Тап — бросить кубик");
}

void flipCoin() {
  for (int i = 0; i < 6; i++) {
    coinState = i % 2;
    playNote(900 + i * 110, 25);
  }
  coinState = random(0, 2);
  playHappySound();
}

void drawCoinPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(76, 29);
  u8g2_for_adafruit_gfx.print("МОНЕТКА");

  uint16_t coinCol = (coinState == 0) ? C_YELLOW : C_CYAN;
  display.fillCircle(120, 118, 62, coinCol);
  display.drawCircle(120, 118, 54, C_BG);
  display.drawCircle(120, 118, 52, C_BG);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  const char* label = (coinState == 0) ? "ОРЁЛ" : "РЕШКА";
  int lw = u8g2_for_adafruit_gfx.getUTF8Width(label);
  u8g2_for_adafruit_gfx.setCursor((240 - lw) / 2, 125);
  u8g2_for_adafruit_gfx.print(label);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(28, 226);
  u8g2_for_adafruit_gfx.print("Тап — подбросить");
}

void rollDicePoly(bool toggleType) {
  if (toggleType) {
    polyDiceSides = (polyDiceSides == 20) ? 12 : 20;
  }
  fortuneCookieActive = false;
  for (int i = 0; i < 6; i++) {
    polyDiceValue = random(1, polyDiceSides + 1);
    playNote(700 + i * 80, 22);
  }
  polyDiceValue = random(1, polyDiceSides + 1);
  if (polyDiceValue == polyDiceSides) playLevelUpMelody();
  else playHappySound();
}

void triggerFortuneCookie() {
  const char* fortunes[10] = {
    "Удача уже стучится в твою дверь!",
    "Сегодня отличный день для новых идей!",
    "Тебя ждёт приятная встреча или новость.",
    "Доверься интуиции — она не подведёт!",
    "Маленький шаг сегодня принесёт успех.",
    "Скоро исполнится твоё давнее желание!",
    "Улыбнись — мир улыбнётся в ответ!",
    "Звёзды на твоей стороне в любом деле.",
    "Неожиданный подарок поднимет настроение!",
    "Ты на правильном пути, продолжай!"
  };
  fortuneText = fortunes[random(0, 10)];
  fortuneCookieActive = true;
  playSecretMelody();
}

void drawPolyDicePage() {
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
    u8g2_for_adafruit_gfx.print("Тап — вернуться к D20");
    return;
  }

  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PURPLE);
  char title[24];
  snprintf(title, sizeof(title), "КУБИК D%d", polyDiceSides);
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(title);
  u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 29);
  u8g2_for_adafruit_gfx.print(title);

  // Многоугольник D12/D20
  display.fillCircle(120, 118, 60, C_DARK_CARD);
  display.drawCircle(120, 118, 60, C_PURPLE);
  display.drawCircle(120, 118, 58, C_CYAN);

  char vStr[8];
  snprintf(vStr, sizeof(vStr), "%d", polyDiceValue);
  display.setFont(&FreeSansBold18pt7b);
  display.setTextSize(2);
  display.setTextColor(polyDiceValue == polyDiceSides ? C_YELLOW : C_WHITE);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(vStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((240 - w) / 2 - 4, 138);
  display.print(vStr);
  display.setTextSize(1);
  display.setFont(NULL);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 226);
  u8g2_for_adafruit_gfx.print("Тап — бросок • 3x — тайна");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 15 ИЗ 20: ЭКРАН 11 (ВАЛЮТЫ) И ЭКРАН 12 (ЛУНА)
// =========================================================================
float rateUsd = 82.77f;
float rateEur = 90.06f;
float rateCny = 12.33f;
unsigned long lastRatesUpdate = 0;

void fetchCurrencyRates() {
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(10000);

  String cbr1 = "https://www.cbr-";
  String cbr2 = "xml-daily.ru/daily_json.js";
  if (http.begin(client, cbr1 + cbr2)) {
    if (http.GET() == 200) {
      JSONVar doc = JSON.parse(http.getString());
      if (JSON.typeof(doc) != "undefined") {
        double u = (double)doc["Valute"]["USD"]["Value"];
        double e = (double)doc["Valute"]["EUR"]["Value"];
        double c = (double)doc["Valute"]["CNY"]["Value"];
        int cNom = (int)doc["Valute"]["CNY"]["Nominal"];
        if (u > 1.0) rateUsd = (float)u;
        if (e > 1.0) rateEur = (float)e;
        if (c > 1.0 && cNom > 0) rateCny = (float)(c / cNom);
        lastRatesUpdate = millis();
      }
    }
    http.end();
  }
}

void drawCurrencyPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(32, 29);
  u8g2_for_adafruit_gfx.print("КУРСЫ ЦБ РФ");

  struct CurrItem {
    const char* code;
    float val;
    uint16_t col;
  };
  CurrItem items[3] = {
    { "USD", rateUsd, C_GREEN },
    { "EUR", rateEur, C_CYAN },
    { "CNY", rateCny, C_YELLOW }
  };

  for (int i = 0; i < 3; i++) {
    int y = 46 + i * 54;
    display.fillRoundRect(10, y, 220, 46, 10, C_DARK_CARD);
    display.drawRoundRect(10, y, 220, 46, 10, items[i].col);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(items[i].col);
    u8g2_for_adafruit_gfx.setCursor(20, y + 30);
    u8g2_for_adafruit_gfx.print(items[i].code);

    char valBuf[20];
    snprintf(valBuf, sizeof(valBuf), "%.2f P", items[i].val);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(104, y + 30);
    u8g2_for_adafruit_gfx.print(valBuf);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(24, 228);
  u8g2_for_adafruit_gfx.print("Тап — обновить курс");
}

void drawMoonPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(52, 29);
  u8g2_for_adafruit_gfx.print("ФАЗЫ ЛУНЫ");

  time_t now = time(nullptr);
  if (now < 1600000000) now = 1796950000;
  double cyclePos = fmod((double)(now - 592600), 2551443.0) / 2551443.0;
  if (cyclePos < 0) cyclePos += 1.0;

  int lunarDay = (int)(cyclePos * 29.53) + 1;
  if (lunarDay > 30) lunarDay = 30;
  int illumPct = (int)((0.5 * (1.0 - cos(cyclePos * 2.0 * PI))) * 100.0 + 0.5);

  const char* phaseName = "Растущая";
  if (cyclePos < 0.04 || cyclePos >= 0.96) phaseName = "Новолуние";
  else if (cyclePos < 0.23) phaseName = "Серп";
  else if (cyclePos < 0.28) phaseName = "Первая четв.";
  else if (cyclePos < 0.47) phaseName = "Растущая";
  else if (cyclePos < 0.53) phaseName = "Полнолуние";
  else if (cyclePos < 0.72) phaseName = "Убывающая";
  else if (cyclePos < 0.77) phaseName = "Посл. четв.";
  else phaseName = "Старая луна";

  int cx = 120, cy = 106, r = 42;
  display.fillCircle(cx, cy, r, 0x2104);
  display.drawCircle(cx, cy, r, C_LIGHT);

  double k = cos(cyclePos * 2.0 * PI);
  for (int dy = -r; dy <= r; dy++) {
    int maxX = (int)sqrt((double)(r * r - dy * dy));
    for (int dx = -maxX; dx <= maxX; dx++) {
      double nx = (double)dx / (double)r;
      bool lit = (cyclePos < 0.5) ? (nx > k) : (nx < -k);
      if (lit) display.drawPixel(cx + dx, cy + dy, C_YELLOW);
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
  snprintf(infoBuf, sizeof(infoBuf), "%d лун. дн. • %d%%", lunarDay, illumPct);
  int iw = u8g2_for_adafruit_gfx.getUTF8Width(infoBuf);
  u8g2_for_adafruit_gfx.setCursor((240 - iw) / 2, 206);
  u8g2_for_adafruit_gfx.print(infoBuf);
}


/// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 16.1А: 366 ПРАЗДНИКОВ (ЯНВАРЬ — АПРЕЛЬ)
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
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 16.1Б: 366 ПРАЗДНИКОВ (МАЙ — АВГУСТ)
// =========================================================================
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
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 16.1В: 366 ПРАЗДНИКОВ (СЕНТЯБРЬ — ДЕКАБРЬ)
// =========================================================================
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

  // Верхняя шапка: дата + категория праздника
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  char headBuf[36];
  snprintf(headBuf, sizeof(headBuf), "%d %s • %s", t.tm_mday, shortMonths[t.tm_mon], evType.c_str());
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  int hw = u8g2_for_adafruit_gfx.getUTF8Width(headBuf);
  u8g2_for_adafruit_gfx.setCursor(max(12, (240 - hw) / 2), 27);
  u8g2_for_adafruit_gfx.print(headBuf);

  // Двойная декоративная цветная рамка 240x240
  display.fillRoundRect(8, 44, 224, 156, 12, C_DARK_CARD);
  display.drawRoundRect(8, 44, 224, 156, 12, C_PINK);
  display.drawRoundRect(11, 47, 218, 150, 9, C_CYAN);

  // Название праздника крупным читаемым шрифтом с переносом по словам
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  drawWrappedUtf8(evTitle, 20, 76, 200, 24, 5);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(24, 228);
  u8g2_for_adafruit_gfx.print("Тап — завтрашний день");
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 16.2: ЭКРАН 14 «СОЛНЦЕ И ДЕНЬ» + «ФОТОЧАС»
// =========================================================================
int sunSubPage = 0; // 0 = Восход/Зенит/Закат, 1 = Золотой час / Сумерки

void formatMinutesToHHMM(int totalMins, char* buf) {
  while (totalMins < 0) totalMins += 1440;
  totalMins %= 1440;
  snprintf(buf, 8, "%02d:%02d", totalMins / 60, totalMins % 60);
}

void drawSunPage() {
  display.fillScreen(C_BG);
  time_t now = time(nullptr);
  struct tm t;
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  localtime_r(&now, &t);

  int doy = t.tm_yday + 1;
  double latRad = cityLat * PI / 180.0;
  double decl = 0.4091 * sin(2.0 * PI * (doy - 81) / 365.0);
  double cosH = -tan(latRad) * tan(decl);
  if (cosH > 1.0) cosH = 1.0;
  if (cosH < -1.0) cosH = -1.0;
  double halfDayHours = acos(cosH) * 180.0 / PI / 15.0;

  int tzHours = 5;
  int dashPos = tzString.indexOf('-');
  if (dashPos >= 0) tzHours = tzString.substring(dashPos + 1).toInt();
  else {
    int plusPos = tzString.indexOf('+');
    if (plusPos >= 0) tzHours = -tzString.substring(plusPos + 1).toInt();
  }

  double solarNoon = 12.0 + tzHours - (cityLon / 15.0);
  int noonMin    = (int)(solarNoon * 60.0 + 0.5);
  int sunriseMin = (int)((solarNoon - halfDayHours) * 60.0 + 0.5);
  int sunsetMin  = (int)((solarNoon + halfDayHours) * 60.0 + 0.5);
  int dayLenMin  = sunsetMin - sunriseMin;

  char srBuf[8], nnBuf[8], ssBuf[8];
  formatMinutesToHHMM(sunriseMin, srBuf);
  formatMinutesToHHMM(noonMin, nnBuf);
  formatMinutesToHHMM(sunsetMin, ssBuf);

  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
  u8g2_for_adafruit_gfx.setCursor(24, 29);
  u8g2_for_adafruit_gfx.print(sunSubPage == 0 ? "СОЛНЦЕ И ДЕНЬ" : "ФОТОЧАС");

  if (sunSubPage == 0) {
    display.fillRoundRect(10, 46, 220, 44, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(18, 75);
    u8g2_for_adafruit_gfx.print("Восход:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(148, 75);
    u8g2_for_adafruit_gfx.print(srBuf);

    display.fillRoundRect(10, 96, 220, 44, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(18, 125);
    u8g2_for_adafruit_gfx.print("Зенит:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(148, 125);
    u8g2_for_adafruit_gfx.print(nnBuf);

    display.fillRoundRect(10, 146, 220, 44, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
    u8g2_for_adafruit_gfx.setCursor(18, 175);
    u8g2_for_adafruit_gfx.print("Закат:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(148, 175);
    u8g2_for_adafruit_gfx.print(ssBuf);

    char lenStr[28];
    snprintf(lenStr, sizeof(lenStr), "День: %d ч %02d м", dayLenMin / 60, dayLenMin % 60);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(44, 210);
    u8g2_for_adafruit_gfx.print(lenStr);
  } else {
    char ghMorn[8], ghEve[8], bhEve[8];
    formatMinutesToHHMM(sunriseMin + 45, ghMorn);
    formatMinutesToHHMM(sunsetMin - 45, ghEve);
    formatMinutesToHHMM(sunsetMin + 30, bhEve);

    display.fillRoundRect(10, 46, 220, 46, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(18, 66);
    u8g2_for_adafruit_gfx.print("Утр. золотой час");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(18, 86);
    u8g2_for_adafruit_gfx.print(String(srBuf) + " - " + String(ghMorn));

    display.fillRoundRect(10, 98, 220, 46, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(18, 118);
    u8g2_for_adafruit_gfx.print("Веч. золотой час");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(18, 138);
    u8g2_for_adafruit_gfx.print(String(ghEve) + " - " + String(ssBuf));

    display.fillRoundRect(10, 150, 220, 46, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(18, 170);
    u8g2_for_adafruit_gfx.print("Синий час (сумерки)");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(18, 190);
    u8g2_for_adafruit_gfx.print(String(ssBuf) + " - " + String(bhEve));
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(28, 230);
  u8g2_for_adafruit_gfx.print("Тап — сменить режим");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 17 ИЗ 20: ЭКРАН 15 (СИСТЕМА) И ВЕБ-АДРЕС
// =========================================================================
void drawSystemPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(32, 29);
  u8g2_for_adafruit_gfx.print("СИСТЕМА V7.3");

  // 1. Сеть и IP
  display.fillRoundRect(10, 44, 220, 46, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(18, 63);
  if (WiFi.status() == WL_CONNECTED) {
    String ssid = WiFi.SSID();
    if (ssid.length() > 16) ssid = ssid.substring(0, 16);
    u8g2_for_adafruit_gfx.print("Wi-Fi: " + ssid);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(18, 83);
    u8g2_for_adafruit_gfx.print(WiFi.localIP().toString());
  } else {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.print("Точка доступа (AP)");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(18, 83);
    u8g2_for_adafruit_gfx.print(WiFi.softAPIP().toString());
  }

  // 2. Температура CPU и RAM
  float cpuTemp = temperatureRead();
  uint32_t freeKb = ESP.getFreeHeap() / 1024;

  display.fillRoundRect(10, 96, 220, 44, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(18, 123);
  char hwBuf[32];
  snprintf(hwBuf, sizeof(hwBuf), "CPU: %.0f°C  RAM: %luK", cpuTemp, (unsigned long)freeKb);
  u8g2_for_adafruit_gfx.print(hwBuf);

  // 3. Аптайм
  unsigned long upSec = millis() / 1000;
  unsigned long upH = upSec / 3600;
  unsigned long upM = (upSec % 3600) / 60;

  display.fillRoundRect(10, 146, 220, 44, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(18, 173);
  char upBuf[32];
  snprintf(upBuf, sizeof(upBuf), "Работает: %luч %02luм", upH, upM);
  u8g2_for_adafruit_gfx.print(upBuf);

  // 4. Подсказка веб-пульта
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(24, 214);
  u8g2_for_adafruit_gfx.print("http://kotbaton.local");
}

void showWebAppAddressScreen() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 12, 224, 36, 10, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(32, 37);
  u8g2_for_adafruit_gfx.print("ВЕБ-ПУЛЬТ КОТА");

  display.fillRoundRect(10, 62, 220, 114, 12, C_DARK_CARD);
  display.drawRoundRect(10, 62, 220, 114, 12, C_YELLOW);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(22, 88);
  u8g2_for_adafruit_gfx.print("Открой в браузере:");

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(22, 118);
  u8g2_for_adafruit_gfx.print("kotbaton.local");

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(22, 152);
  if (WiFi.status() == WL_CONNECTED) {
    u8g2_for_adafruit_gfx.print(WiFi.localIP().toString());
  } else {
    u8g2_for_adafruit_gfx.print(WiFi.softAPIP().toString());
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(28, 214);
  u8g2_for_adafruit_gfx.print("Тап — закрыть окно");
  pushFrame();
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 18.1: ПРАЗДНИЧНЫЕ СКРИНСЕЙВЕРЫ (240x240)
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
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 18.2: ЦВЕТНЫЕ АРКАНОИД, INVADERS И ЗМЕЙКА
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

  // Красное яблоко с зелёным листочком
  display.fillCircle(ax * 8 + 4, ay * 8 + 4, 4, C_RED);
  display.fillRect(ax * 8 + 4, ay * 8 - 1, 3, 2, C_GREEN);

  // Зелёная змейка с жёлтой головой
  for (int i = 0; i < len; i++) {
    if (i == 0) display.fillRoundRect(sx[i] * 8, sy[i] * 8, 8, 8, 3, C_YELLOW);
    else display.fillRoundRect(sx[i] * 8 + 1, sy[i] * 8 + 1, 6, 6, 2, C_GREEN);
  }
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 18.3А: ЦВЕТНЫЕ ДИНОЗАВР И ТЕТРИС (240x240)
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
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 18.3Б: ПОНГ, 3D-КУБ И ДИСПЕТЧЕР 14 ЗАСТАВОК
// =========================================================================
// 13. Неоновый Понг двух ИИ (прогноз отскоков от бортов + угловые удары, 240x240)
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

// 14. Цветной 3D-Куб в пространстве (240x240)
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
    // 0: Спящий Кот-Батон со снами
    Eye sl = leftEye;
    Eye sr = rightEye;
    sl.shape = EYE_SLEEP;
    sr.shape = EYE_SLEEP;
    sl.x = 120 - EYE_SPACING;
    sr.x = 120 + EYE_SPACING;
    sl.y = 136 + (int)(sin(t / 750.0f) * 4.0f);
    sr.y = sl.y;
    drawUltraProEye(sl, true);
    drawUltraProEye(sr, false);

    int dreamType = (t / 6000) % 3;
    display.drawCircle(186, 60, 22, C_GRAY);
    display.fillCircle(172, 82, 4, C_GRAY);
    display.fillCircle(164, 92, 2, C_GRAY);
    if (dreamType == 0) display.drawBitmap(178, 52, bmp_heart, 16, 16, C_PINK);
    else if (dreamType == 1) display.drawBitmap(178, 52, bmp_star, 16, 16, C_YELLOW);
    else display.drawBitmap(178, 52, bmp_note, 16, 16, C_CYAN);
  }
  else if (activeSaverId == 1) {
    // 1: 3D-Звёздный полёт (Warp Speed)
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
    // 2: Кошачий Аквариум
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
    // 3: Цифровая Матрица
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
    // 4: Блуждающие ночные часы
    if (now > 1600000000) {
      struct tm tmNow;
      setenv("TZ", tzString.c_str(), 1);
      tzset();
      localtime_r(&now, &tmNow);
      int bx = 120 + (int)(sin(t / 2800.0f) * 52.0f);
      int by = 130 + (int)(cos(t / 3400.0f) * 60.0f);
      char tb[10];
      snprintf(tb, sizeof(tb), "%02d:%02d", tmNow.tm_hour, tmNow.tm_min);
      u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
      u8g2_for_adafruit_gfx.setCursor(bx - 25, by);
      u8g2_for_adafruit_gfx.print(tb);
    }
  }
  else if (activeSaverId == 5) {
    // 5: Неоновый Радар / Пульсар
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
    // 6: Ночной дождь с брызгами
    for (int i = 0; i < 24; i++) {
      int dx = (i * 29 + 11) % 236;
      int dy = 26 + (((t / 8) + i * 37) % 209);
      display.drawLine(dx, dy, dx - 2, dy + 10, C_BLUE);
      if (dy > 222) display.drawCircle(dx, 232, (dy - 222) / 2, C_CYAN);
    }
  }
  else if (activeSaverId == 7) {
    // 7: Зимний снегопад и месяц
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

  // Верхняя строка времени и даты поверх любого скринсейвера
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
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 19 (ЧАСТЬ 1/2): HTML ВЕБ-ПУЛЬТ (PROGMEM)
// =========================================================================
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Кот-Батон V7.3</title>
<style>
  body{background:#0b0f19;color:#f1f5f9;font-family:-apple-system,BlinkMacSystemFont,sans-serif;margin:0;padding:12px}
  h1{font-size:20px;text-align:center;color:#38bdf8;margin:4px 0 12px}
  .card{background:#151c2c;border:1px solid #26324d;border-radius:14px;padding:12px;margin-bottom:12px}
  .title{font-size:13px;font-weight:700;color:#94a3b8;text-transform:uppercase;margin-bottom:8px}
  .grid2{display:grid;grid-template-columns:1fr 1fr;gap:8px}
  .grid3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:6px}
  .grid5{display:grid;grid-template-columns:repeat(5,1fr);gap:6px}
  button{background:#1e293b;color:#f8fafc;border:1px solid #334155;border-radius:10px;padding:10px 6px;font-size:13px;font-weight:600;cursor:pointer}
  button:active{background:#0284c7;border-color:#38bdf8}
  .accent{background:#0369a1;border-color:#0ea5e9}
  .pink{background:#831843;border-color:#ec4899}
  .green{background:#14532d;border-color:#22c55e}
  input,select{width:100%;box-sizing:border-box;background:#0f172a;color:#fff;border:1px solid #334155;border-radius:10px;padding:10px;font-size:14px;margin-bottom:8px}
  .st{font-size:12px;color:#38bdf8;text-align:center;margin-top:6px}
</style>
</head>
<body>
<h1>🐱 Кот-Батон V7.3</h1>

<div class="card">
  <div class="title">1. Характеры (7 ролей)</div>
  <div class="grid2">
    <button onclick="cmd('/api/pers?id=0')">🐱 Кот-Батон</button>
    <button onclick="cmd('/api/pers?id=1')">🤓 Учёный</button>
    <button onclick="cmd('/api/pers?id=2')">😈 Хулиган</button>
    <button onclick="cmd('/api/pers?id=3')">✨ Мечтатель</button>
    <button onclick="cmd('/api/pers?id=4')">🤖 Робот</button>
    <button onclick="cmd('/api/pers?id=5')">👑 Принцесса</button>
    <button onclick="cmd('/api/pers?id=6')">🥷 Ниндзя-Кот</button>
    <button class="accent" onclick="cmd('/api/autoMood')">🎲 Авто-эмоции</button>
  </div>
  <div class="title" style="margin-top:10px">2. Выбор глаза (1–10 в характере)</div>
  <div class="grid5">
    <button onclick="cmd('/api/mood?id=0')">1</button>
    <button onclick="cmd('/api/mood?id=1')">2</button>
    <button onclick="cmd('/api/mood?id=2')">3</button>
    <button onclick="cmd('/api/mood?id=3')">4</button>
    <button onclick="cmd('/api/mood?id=4')">5</button>
    <button onclick="cmd('/api/mood?id=5')">6</button>
    <button onclick="cmd('/api/mood?id=6')">7</button>
    <button onclick="cmd('/api/mood?id=7')">8</button>
    <button onclick="cmd('/api/mood?id=8')">9</button>
    <button onclick="cmd('/api/mood?id=9')">10</button>
  </div>
</div>

<div class="card">
  <div class="title">3. Экраны (16 режимов)</div>
  <div class="grid2">
    <button class="accent" onclick="cmd('/api/page?id=0')">👀 0. Глаза</button>
    <button onclick="cmd('/api/page?id=1')">⏰ 1. Часы</button>
    <button onclick="cmd('/api/page?id=2')">🌤 2. Погода</button>
    <button onclick="cmd('/api/page?id=3')">💬 3. Мысли ИИ</button>
    <button onclick="cmd('/api/page?id=4')">🎨 4. Пиксель-арт</button>
    <button onclick="cmd('/api/page?id=5')">✌️ 5. Игра КНБ</button>
    <button onclick="cmd('/api/page?id=6')">🌵 6. Кактус</button>
    <button onclick="cmd('/api/page?id=7')">📅 7. Календарь</button>
    <button onclick="cmd('/api/page?id=8')">🎲 8. Кубик D6</button>
    <button onclick="cmd('/api/page?id=9')">🪙 9. Монетка</button>
    <button onclick="cmd('/api/page?id=10')">🔮 10. Кубик D20</button>
    <button onclick="cmd('/api/page?id=11')">💱 11. Валюты ЦБ</button>
    <button onclick="cmd('/api/page?id=12')">🌙 12. Фазы Луны</button>
    <button onclick="cmd('/api/page?id=13')">🎉 13. Какой день</button>
    <button onclick="cmd('/api/page?id=14')">☀️ 14. Солнце</button>
    <button onclick="cmd('/api/page?id=15')">⚙️ 15. Система</button>
  </div>
</div>

<div class="card">
  <div class="title">4. ИИ-Чат и Пиксель-арт</div>
  <input id="aiq" placeholder="Спроси Кота или задай тему арта...">
  <div class="grid2">
    <button class="accent" onclick="askAi()">💬 Спросить ИИ</button>
    <button class="pink" onclick="genArt()">🎨 Нарисовать арт</button>
  </div>
</div>

<div class="card">
  <div class="title">5. Действия, Игры, Звук и Сон</div>
  <div class="grid3">
    <button onclick="cmd('/api/secret?id=1')">🥳 Туса</button>
    <button onclick="cmd('/api/secret?id=2')">❤️ Погладить</button>
    <button onclick="cmd('/api/secret?id=3')">📟 Матрица</button>
    <button class="green" onclick="cmd('/api/cactus?act=0')">💧 Полить</button>
    <button class="pink" onclick="cmd('/api/cactus?act=1')">💡 Лампа</button>
    <button onclick="cmd('/api/cactus?act=2')">💊 Витамин</button>
    <button onclick="cmd('/api/melody')">🎵 Мелодия</button>
    <button onclick="cmd('/api/mute')">🔇 Звук</button>
    <button onclick="cmd('/api/sleep')">💤 Сон</button>
    <button onclick="cmd('/api/theme')">🎨 Цвет глаз</button>
    <button onclick="cmd('/api/autoScr')">🔄 Авто-экран</button>
    <button onclick="cmd('/api/lock')">🔒 Блок</button>
  </div>
</div>

<div class="card">
  <div class="title">6. Город и Wi-Fi</div>
  <input id="city" placeholder="Город (например: Магнитогорск)">
  <input id="lat" placeholder="Широта (например: 53.4071)">
  <input id="lon" placeholder="Долгота (например: 58.9791)">
  <input id="tz" placeholder="Часовой пояс POSIX (YEKT-5 или MSK-3)">
  <button class="green" style="width:100%;margin-bottom:10px" onclick="saveCity()">💾 Сохранить город</button>

  <input id="ssid" placeholder="Имя Wi-Fi сети (SSID)">
  <input id="pass" type="password" placeholder="Пароль Wi-Fi">
  <button class="accent" style="width:100%" onclick="saveWifi()">📡 Подключить Wi-Fi</button>
  <div class="st" id="status">Готов к работе</div>
</div>

<script>
function cmd(u){
  fetch(u).then(r=>r.text()).then(t=>{document.getElementById('status').innerText=t;}).catch(()=>{});
}
function askAi(){
  let q=encodeURIComponent(document.getElementById('aiq').value||'Расскажи короткую шутку');
  document.getElementById('status').innerText='Кот думает...';
  cmd('/api/ai?q='+q);
}
function genArt(){
  let q=encodeURIComponent(document.getElementById('aiq').value||'');
  document.getElementById('status').innerText='Кот рисует...';
  cmd('/api/art?q='+q);
}
function saveCity(){
  let c=encodeURIComponent(document.getElementById('city').value);
  let la=encodeURIComponent(document.getElementById('lat').value);
  let lo=encodeURIComponent(document.getElementById('lon').value);
  let tz=encodeURIComponent(document.getElementById('tz').value);
  cmd('/api/city?c='+c+'&lat='+la+'&lon='+lo+'&tz='+tz);
}
function saveWifi(){
  let s=encodeURIComponent(document.getElementById('ssid').value);
  let p=encodeURIComponent(document.getElementById('pass').value);
  cmd('/api/wifi?ssid='+s+'&pass='+p);
}
</script>
</body>
</html>
)rawliteral";
// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 19 (ЧАСТЬ 2/2): API-МАРШРУТЫ ВЕБ-ПУЛЬТА
// =========================================================================
void setupWebServerRoutes() {
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", INDEX_HTML);
  });

  server.on("/api/pers", HTTP_GET, []() {
    int id = server.arg("id").toInt();
    currentPage = 0;
    isAsleep = false;
    lastActivity = millis();
    applyMood(id, 0);
    savePreferences();
    playTapSound();
    server.send(200, "text/plain", String("Характер: ") + personalityNames[currentPersonality]);
  });

  server.on("/api/mood", HTTP_GET, []() {
    int id = server.arg("id").toInt();
    currentPage = 0;
    isAsleep = false;
    lastActivity = millis();
    applyMood(currentPersonality, id);
    savePreferences();
    playTapSound();
    server.send(200, "text/plain", "Глаз #" + String(id + 1));
  });

  server.on("/api/autoMood", HTTP_GET, []() {
    autoMoodEnabled = !autoMoodEnabled;
    savePreferences();
    playTapSound();
    server.send(200, "text/plain", autoMoodEnabled ? "Авто-эмоции: ВКЛ" : "Авто-эмоции: ВЫКЛ");
  });

  server.on("/api/page", HTTP_GET, []() {
    int id = constrain(server.arg("id").toInt(), 0, 15);
    currentPage = id;
    isAsleep = false;
    lastActivity = millis();
    if (id == 3) aiPageOpenedTime = millis();
    playTapSound();
    server.send(200, "text/plain", "Экран #" + String(id));
  });

  server.on("/api/ai", HTTP_GET, []() {
    String q = server.arg("q");
    if (q.length() == 0) q = "Придумай короткую шутку";
    isAsleep = false;
    lastActivity = millis();
    currentPage = 3;
    aiPageOpenedTime = millis();
    fetchAiThought(q);
    playHappySound();
    server.send(200, "text/plain", aiThought);
  });

  server.on("/api/art", HTTP_GET, []() {
    String q = server.arg("q");
    isAsleep = false;
    lastActivity = millis();
    currentPage = 4;
    fetchAiCatArt(q);
    playLevelUpMelody();
    server.send(200, "text/plain", "Арт готов: " + lastAiArtPrompt);
  });

  server.on("/api/secret", HTTP_GET, []() {
    int id = server.arg("id").toInt();
    currentPage = 0;
    triggerSecretAnimation(id);
    server.send(200, "text/plain", "Пасхалка #" + String(id));
  });

  server.on("/api/cactus", HTTP_GET, []() {
    int act = server.arg("act").toInt();
    currentPage = 6;
    isAsleep = false;
    lastActivity = millis();
    careCactus(act);
    server.send(200, "text/plain", "Кактус LVL " + String(cactusLevel));
  });

  server.on("/api/melody", HTTP_GET, []() {
    playRandomMelody();
    server.send(200, "text/plain", "Играет мелодия!");
  });

  server.on("/api/mute", HTTP_GET, []() {
    soundMuted = !soundMuted;
    savePreferences();
    if (!soundMuted) playTapSound();
    server.send(200, "text/plain", soundMuted ? "Звук: ВЫКЛ" : "Звук: ВКЛ");
  });

  server.on("/api/sleep", HTTP_GET, []() {
    isAsleep = !isAsleep;
    lastActivity = millis();
    if (isAsleep) activeSaverId = getNextUniqueSaver(15);
    playTapSound();
    server.send(200, "text/plain", isAsleep ? "Кот уснул" : "Кот проснулся!");
  });

  server.on("/api/theme", HTTP_GET, []() {
    if (eyeThemeAuto) {
      eyeThemeAuto = false;
      currentThemeIndex = 0;
    } else {
      currentThemeIndex++;
      if (currentThemeIndex > 8) {
        eyeThemeAuto = true;
        currentThemeIndex = 0;
      }
    }
    applyMood(currentPersonality, currentSubMood);
    savePreferences();
    playTapSound();
    server.send(200, "text/plain", eyeThemeAuto ? "Цвет: Авто по роли" : "Цвет #" + String(currentThemeIndex + 1));
  });

  server.on("/api/autoScr", HTTP_GET, []() {
    autoScreenEnabled = !autoScreenEnabled;
    lastAutoScreenTime = millis();
    savePreferences();
    playTapSound();
    server.send(200, "text/plain", autoScreenEnabled ? "Авто-экраны: ВКЛ" : "Авто-экраны: ВЫКЛ");
  });

  server.on("/api/lock", HTTP_GET, []() {
    isLocked = !isLocked;
    playTapSound();
    server.send(200, "text/plain", isLocked ? "Экран заблокирован" : "Экран разблокирован");
  });

  server.on("/api/city", HTTP_GET, []() {
    String c = server.arg("c");
    String la = server.arg("lat");
    String lo = server.arg("lon");
    String tz = server.arg("tz");
    prefs.begin("kotbaton", false);
    if (c.length() > 0) { cityName = c; prefs.putString("city", c); }
    if (la.length() > 0) { cityLat = la.toFloat(); prefs.putFloat("lat", cityLat); }
    if (lo.length() > 0) { cityLon = lo.toFloat(); prefs.putFloat("lon", cityLon); }
    if (tz.length() > 0) { tzString = tz; prefs.putString("tz", tz); }
    prefs.end();
    fetchWeatherData();
    playHappySound();
    server.send(200, "text/plain", "Город сохранён: " + cityName);
  });

  server.on("/api/wifi", HTTP_GET, []() {
    String s = server.arg("ssid");
    String p = server.arg("pass");
    if (s.length() > 0) {
      prefs.begin("kotbaton", false);
      prefs.putString("wifi_ssid", s);
      prefs.putString("wifi_pass", p);
      prefs.end();
      server.send(200, "text/plain", "Сохранено! Перезагрузка...");
      delay(600);
      ESP.restart();
    } else {
      server.send(400, "text/plain", "Укажи имя сети!");
    }
  });

  server.begin();
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.3 — БЛОК 20 ИЗ 20: WI-FI, КНОПКА, SETUP() И LOOP()
// =========================================================================
bool smartConnectWiFi(bool silentBackground) {
  prefs.begin("kotbaton", true);
  String savedSsid = prefs.getString("wifi_ssid", "");
  String savedPass = prefs.getString("wifi_pass", "");
  cityName = prefs.getString("city", "Магнитогорск");
  cityLat  = prefs.getFloat("lat", 53.4071f);
  cityLon  = prefs.getFloat("lon", 58.9791f);
  tzString = prefs.getString("tz", "YEKT-5");
  prefs.end();

  WiFi.disconnect(true);
  delay(100);
  WiFi.setSleep(false);

  if (savedSsid.length() > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    WiFi.begin(savedSsid.c_str(), savedPass.c_str());
    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 12000) {
      delay(250);
    }
    if (WiFi.status() == WL_CONNECTED) {
      isOfflineMode = false;
      MDNS.begin("kotbaton");
      configTime(0, 0, "pool.ntp.org", "time.nist.gov", "ru.pool.ntp.org");
      setenv("TZ", tzString.c_str(), 1);
      tzset();
      return true;
    }
    WiFi.disconnect(true);
    delay(150);
  }

  isOfflineMode = true;
  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.softAP("KotBaton-AP");
  delay(200);
  MDNS.begin("kotbaton");
  return false;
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
    int nextSub = (currentSubMood + 1) % 10;
    applyMood(currentPersonality, nextSub);
  }
}

bool lastTouchState = false;
unsigned long touchDownTime = 0;
unsigned long lastTapReleaseTime = 0;
int tapCount = 0;
bool longPressHandled = false;
bool showingWebAddress = false;

void handleTouchButton() {
  bool pressed = (digitalRead(TOUCH_PIN) == HIGH);
  unsigned long now = millis();

  if (pressed && !lastTouchState) {
    touchDownTime = now;
    longPressHandled = false;
  }

  if (pressed && !longPressHandled && (now - touchDownTime > 1500)) {
    longPressHandled = true;
    tapCount = 0;
    lastActivity = now;
    if (showingWebAddress) {
      showingWebAddress = false;
      playTapSound();
    } else {
      showingWebAddress = true;
      playHappySound();
      showWebAppAddressScreen();
    }
  }

  if (!pressed && lastTouchState) {
    if (!longPressHandled && (now - touchDownTime > 30)) {
      tapCount++;
      lastTapReleaseTime = now;
    }
  }
  lastTouchState = pressed;

  if (tapCount > 0 && (now - lastTapReleaseTime > 260)) {
    int clicks = tapCount;
    tapCount = 0;
    lastActivity = now;

    if (showingWebAddress) {
      showingWebAddress = false;
      playTapSound();
      return;
    }

    if (isAsleep) {
      isAsleep = false;
      playHappySound();
      return;
    }

    if (isLocked) {
      if (clicks >= 3) {
        isLocked = false;
        playHappySound();
      }
      return;
    }

    if (clicks == 2) {
      currentPage = (currentPage + 1) % 16;
      if (currentPage == 3) aiPageOpenedTime = now;
      playTapSound();
      return;
    }

    if (clicks >= 3) {
      if (currentPage == 10) {
        triggerFortuneCookie();
      } else {
        playRandomMelody();
      }
      return;
    }

    playTapSound();
    if (currentPage == 0) {
      int nextSub = (currentSubMood + 1) % 10;
      applyMood(currentPersonality, nextSub);
      savePreferences();
    } else if (currentPage == 1) {
      clockSubMode = (clockSubMode + 1) % 2;
    } else if (currentPage == 2) {
      weatherSubPage = (weatherSubPage + 1) % 5;
    } else if (currentPage == 3) {
      aiPageOpenedTime = now;
      fetchAiThought("Скажи что-нибудь смешное или мудрое");
    } else if (currentPage == 4) {
      hasCustomAiArt = false;
      builtinArtIndex = (builtinArtIndex + 1) % 8;
      aiArtCounter++;
    } else if (currentPage == 5) {
      startRpsGame();
    } else if (currentPage == 6) {
      careCactus(0);
    } else if (currentPage == 7) {
      calMonthOffset++;
    } else if (currentPage == 8) {
      rollDiceD6();
    } else if (currentPage == 9) {
      flipCoin();
    } else if (currentPage == 10) {
      rollDicePoly(false);
    } else if (currentPage == 11) {
      fetchCurrencyRates();
    } else if (currentPage == 12) {
      currentPage = 13;
    } else if (currentPage == 13) {
      dayInfoOffset++;
    } else if (currentPage == 14) {
      sunSubPage = (sunSubPage + 1) % 2;
    } else if (currentPage == 15) {
      currentPage = 0;
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  pinMode(TFT_BLK, OUTPUT);
  digitalWrite(TFT_BLK, HIGH);

  ledcSetup(1, 2000, 8);
  ledcAttachPin(BUZZER_PIN, 1);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(240, 240, SPI_MODE3);
  tft.setRotation(0);

  u8g2_for_adafruit_gfx.begin(display);
  u8g2_for_adafruit_gfx.setFontMode(1);

  loadPreferences();

  leftEye.x = 120 - EYE_SPACING;
  rightEye.x = 120 + EYE_SPACING;
  leftEye.y = EYE_CENTER_Y;
  rightEye.y = EYE_CENTER_Y;
  leftEye.targetX = leftEye.x;
  rightEye.targetX = rightEye.x;
  leftEye.targetY = leftEye.y;
  rightEye.targetY = rightEye.y;

  applyMood(currentPersonality, currentSubMood);

  display.fillScreen(C_BG);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(46, 108);
  u8g2_for_adafruit_gfx.print("КОТ-БАТОН V7.3");
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(44, 138);
  u8g2_for_adafruit_gfx.print("Подключение Wi-Fi...");
  pushFrame();

  bool wifiOk = smartConnectWiFi(false);
  setupWebServerRoutes();

  if (wifiOk) {
    fetchWeatherData();
    fetchCurrencyRates();
  }

  playHappySound();
  lastActivity = millis();
  lastAutoScreenTime = millis();
}

void loop() {
  server.handleClient();
  handleTouchButton();

  if (showingWebAddress) {
    delay(15);
    return;
  }

  unsigned long now = millis();

  if (autoScreenEnabled && !isAsleep && (now - lastAutoScreenTime > (unsigned long)autoScreenIntervalSec * 1000UL)) {
    lastAutoScreenTime = now;
    currentPage = (currentPage + 1) % 16;
    if (currentPage == 3) aiPageOpenedTime = now;
  }

  if (!isAsleep && (now - lastActivity > 240000UL)) {
    isAsleep = true;
    activeSaverId = getNextUniqueSaver(15);
  }

  if (WiFi.status() == WL_CONNECTED && (now - lastWeatherUpdate > 1800000UL)) {
    fetchWeatherData();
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
    default: currentPage = 0; break;
  }

  pushFrame();
  delay(20);
}
