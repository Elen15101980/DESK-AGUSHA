// =========================================================================
// БЛОК 1: БИБЛИОТЕКИ, ПИНЫ OLED 128x64 И БАЗОВЫЕ ПЕРЕМЕННЫЕ (ESP32 DEVKIT)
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
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

// Безопасные пины для классической платы ESP32 (DevKit)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define SDA_PIN 21      // Стандартная линия данных I2C на ESP32
#define SCL_PIN 22      // Стандартная линия тактирования I2C на ESP32
#define TOUCH_PIN 4     // Сенсорная кнопка TTP223 (активный уровень HIGH)
#define BUZZER_PIN 18   // Пассивный пьезо-зуммер

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
U8G2_FOR_ADAFRUIT_GFX u8g2_for_adafruit_gfx;
WebServer server(80); // Веб-сервер пульта управления на 80-м порту

String aiThought = "Думаю над шуткой...";
unsigned long lastAiUpdate = 0;
unsigned long lastPollinationsCall = 0;
bool isOfflineMode = false; // Флаг работы в автономном режиме без Wi-Fi

// Предварительные объявления структур и функций
struct Eye;
void drawUltraProEye(Eye& e, bool isLeft);
void startRpsGame();
void drawAiThoughtPage();
void rollDice(bool cycleNextMode);
void flipCoin();
void waterPlant();
void fertilizePlant();
void sunPlant();
void handleAppPage();
void handleAppCmd();
void handleAppChat();
void handleAppStatus();
void handleSaveKey();
void handleSaveCity();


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
// Иконки эмоций 16x16 пикселей (в PROGMEM)
const unsigned char bmp_heart[] PROGMEM = { 0x00, 0x00, 0x0c, 0x60, 0x1e, 0xf0, 0x3f, 0xf8, 0x7f, 0xfc, 0x7f, 0xfc, 0x7f, 0xfc, 0x3f, 0xf8, 0x1f, 0xf0, 0x0f, 0xe0, 0x07, 0xc0, 0x03, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_zzz[] PROGMEM = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7e, 0x00, 0x00, 0x3c, 0x00, 0x0c, 0x00, 0x18, 0x00, 0x30, 0x00, 0x7c, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_anger[] PROGMEM = { 0x00, 0x00, 0x11, 0x10, 0x2a, 0x90, 0x44, 0x40, 0x80, 0x20, 0x80, 0x20, 0x44, 0x40, 0x2a, 0x90, 0x11, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_question[] PROGMEM = { 0x00, 0x00, 0x03, 0xc0, 0x07, 0xe0, 0x0c, 0x30, 0x0c, 0x30, 0x00, 0x60, 0x01, 0xc0, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_star[] PROGMEM = { 0x00, 0x00, 0x01, 0x80, 0x01, 0x80, 0x03, 0xc0, 0x3f, 0xfc, 0x1f, 0xf8, 0x07, 0xe0, 0x0f, 0xf0, 0x0f, 0xf0, 0x1c, 0x38, 0x30, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_note[] PROGMEM = { 0x00, 0x00, 0x01, 0xf0, 0x01, 0xf8, 0x01, 0x98, 0x01, 0x80, 0x01, 0x80, 0x01, 0x80, 0x07, 0x80, 0x0f, 0x80, 0x0f, 0x80, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_horns[] PROGMEM = { 0x00, 0x00, 0x20, 0x04, 0x30, 0x0c, 0x38, 0x1c, 0x1c, 0x38, 0x1e, 0x78, 0x0f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_crown[] PROGMEM = { 0x00, 0x00, 0x01, 0x80, 0x21, 0x84, 0x33, 0xcc, 0x3f, 0xfc, 0x3f, 0xfc, 0x1f, 0xf8, 0x1f, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_bow[] PROGMEM = { 0x00, 0x00, 0x18, 0x18, 0x3c, 0x3c, 0x3e, 0x7c, 0x3f, 0xfc, 0x3e, 0x7c, 0x3c, 0x3c, 0x18, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
const unsigned char bmp_butterfly[] PROGMEM = { 0x00, 0x00, 0x24, 0x24, 0x72, 0x4e, 0x79, 0x9e, 0x7f, 0xfe, 0x3d, 0xbc, 0x39, 0x9c, 0x18, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

// =========================================================================
// БЛОК 3: ЗВУКОВОЙ ДВИЖОК (LEDCSETUP 2.0.17), МЕЛОДИИ ХАРАКТЕРОВ И РАСТЕНИЯ
// =========================================================================
int soundVolume = 15; // Громкость по умолчанию 15% (в 2 раза тише)

// Проверка ночного тихого режима: с 21:30 до 06:30 Пиксель не пищит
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

// Генерация звука на пассивном пьезо-зуммере с учётом уровня громкости (0..100%)
void playNote(int freq, int dur) {
  if (soundVolume <= 0 || isSilentNightTime()) return;
  if (freq > 0) {
    // Преобразуем 1..100% в скважность ШИМ 1..64 (в 2 раза тише и мягче прежнего)
    int duty = map(constrain(soundVolume, 1, 100), 1, 100, 1, 64);
    ledcSetup(0, freq, 8);
    ledcAttachPin(BUZZER_PIN, 0);
    ledcWrite(0, duty);
    delay(dur);
    ledcWrite(0, 0);
    ledcDetachPin(BUZZER_PIN);
  } else {
    delay(dur);
  }
  delay(dur * 0.15);
}

void playHappySound()     { playNote(988, 70); playNote(1319, 220); }
void playLevelUpMelody()  { int n[] = { 1319, 1568, 2637, 2093, 2349, 3136 }; for (int i = 0; i < 6; i++) playNote(n[i], 65); }
void playSecretMelody()   { int n[] = { 1568, 1480, 1245, 880, 831, 1319, 1661, 2093 }; for (int i = 0; i < 8; i++) playNote(n[i], 70); }
void playAngrySound()     { playNote(440, 160); playNote(440, 160); playNote(440, 160); playNote(349, 120); playNote(523, 50); playNote(440, 200); }
void playSadSound()       { playNote(494, 120); playNote(698, 120); playNote(698, 120); playNote(659, 120); playNote(587, 120); playNote(523, 220); }
void playSurprisedSound() { playNote(600, 50); playNote(1200, 50); playNote(1800, 90); }
void playMusicMelody()    { int n[] = { 523, 659, 784, 1047, 784, 1047 }; for (int i = 0; i < 6; i++) playNote(n[i], 65); }
void playHourlyMelody()   { playNote(659, 150); playNote(523, 150); playNote(587, 150); playNote(392, 280); }
void playTapSound()       { playNote(850, 35); }
void playR2D2Sound()      { int n[] = { 1800, 2400, 1400, 2900, 1600, 2200, 3100 }; for (int i = 0; i < 7; i++) playNote(n[i], 45); }
void playBatmanMelody()   { int n[] = { 294, 294, 277, 277, 262, 262, 277, 277, 294 }; int d[] = { 90, 90, 90, 90, 90, 90, 90, 90, 240 }; for (int i = 0; i < 9; i++) playNote(n[i], d[i]); }
void playPiratesMelody()  { int n[] = { 330, 392, 440, 440, 440, 494, 523, 523 }; int d[] = { 80, 80, 130, 130, 80, 80, 130, 180 }; for (int i = 0; i < 8; i++) playNote(n[i], d[i]); }
void playPacmanMelody()   { int n[] = { 494, 988, 740, 622, 988, 740, 622 }; int d[] = { 75, 75, 75, 75, 50, 90, 160 }; for (int i = 0; i < 7; i++) playNote(n[i], d[i]); }
void playTetrisMelody()   { int n[] = { 659, 494, 523, 587, 523, 494, 440 }; int d[] = { 130, 75, 75, 130, 75, 75, 160 }; for (int i = 0; i < 7; i++) playNote(n[i], d[i]); }
void playGhostMelody()    { int n[] = { 440, 659, 587, 659, 784, 659 }; int d[] = { 130, 130, 130, 130, 130, 240 }; for (int i = 0; i < 6; i++) playNote(n[i], d[i]); }
void playLowBatSound()    { playNote(880, 90); playNote(659, 90); playNote(440, 220); }
void playSleepyMelody()   { playNote(659, 180); playNote(523, 180); playNote(587, 180); playNote(392, 340); }

// Звуки для Тамагочи-Растения (Полив, Солнце, Удобрение)
void playWaterPlantSound()     { int n[] = { 600, 800, 1050, 750, 1150, 1450 }; for (int i = 0; i < 6; i++) playNote(n[i], 45); }
void playFertilizePlantSound() { int n[] = { 523, 659, 784, 1047, 1319, 1568 }; for (int i = 0; i < 6; i++) playNote(n[i], 55); }
void playSunPlantSound()       { playNote(880, 90); playNote(1109, 90); playNote(1319, 140); playNote(1760, 220); }

// Фирменная мелодия для каждого из 6 характеров Пикселя
void playCharacterMelody(int ch) {
  switch (ch) {
    case 0: playLevelUpMelody(); break; // Весельчак
    case 1: playAngrySound();    break; // Ворчун
    case 2: playSleepyMelody();  break; // Соня
    case 3: playR2D2Sound();     break; // Киборг
    case 4: playSecretMelody();  break; // Романтик
    case 5: playPacmanMelody();  break; // Безумец
    default: playMusicMelody();  break;
  }
}

void playRandomMelody() {
  int r = random(0, 11);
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
  else playHappySound();
}

// =========================================================================
// БЛОК 4: ЭКРАНЫ (11 ШТУК), 6 ХАРАКТЕРОВ ПО 10 ГЛАЗОК И МЕШОК БЕЗ ПОВТОРОВ
// =========================================================================
#define TOTAL_PAGES 11 // 0..10 (Кубики и Монетка на отдельных экранах)

int currentPage = 0, clockSubPage = 0, weatherSubPage = 0;
int tapCounter = 0, lastChimeHour = -1;
bool highBrightness = true, lastPinState = false, isLongPressHandled = false;
unsigned long lastTapTime = 0, pressStartTime = 0, lastRandomMood = 0;

// Настройка таймеров управления и автовозврата на главный экран (мс)
const unsigned long LONG_PRESS_TIME = 800;             // Длительный тап (0.8 сек) меняет экран
const unsigned long DOUBLE_TAP_DELAY = 320;            // Окно ожидания 2x и 3x тапов
const unsigned long INACTIVITY_TIMEOUT_MS = 10000;     // Автовозврат с часов/погоды/К-Н-Б через 10 сек
const unsigned long AI_AND_GAMES_TIMEOUT_MS = 90000UL; // Автовозврат с ИИ, картинок, кубиков и монетки через 1.5 мин
const unsigned long AUTO_EYE_SHUFFLE_MS = 7000;        // Автосмена глазок внутри характера каждые 7 сек

// Настройки скринсейвера (через 5 минут полного простоя)
const unsigned long SCREENSAVER_IDLE_MS = 300000UL;
bool autoScreensaverActive = false;
int screensaverType = 0;
unsigned long lastScreensaverSwitch = 0;

// Переменные мини-игры "Камень-Ножницы-Бумага"
int rpsChoice = 0;
bool rpsSpinning = false;
unsigned long rpsSpinStart = 0;

// Коды эмоций глаз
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
#define MOOD_PRINCESS 40
#define MOOD_CAT_EYES 41
#define MOOD_FLOWER_EYES 42
#define MOOD_BUTTERFLY 43
#define MOOD_BOW_KAWAII 44
#define MOOD_SPARKLE_GIRLY 45

int currentMood = MOOD_NORMAL;

// Коды 6 характеров Пикселя
#define CHAR_JOKER    0 // Весельчак
#define CHAR_GRUMPY   1 // Ворчун
#define CHAR_SLEEPY   2 // Соня
#define CHAR_CYBORG   3 // Киборг
#define CHAR_ROMANTIC 4 // Романтик
#define CHAR_CRAZY    5 // Безумец
#define TOTAL_CHARS   6

int robotCharacter = CHAR_JOKER;
unsigned long lastUserInteraction = 0;
unsigned long charBannerUntil = 0;

// Строго по 10 тематических глазок для каждого из 6 характеров
const int CHAR_MOOD_POOLS[TOTAL_CHARS][10] = {
  // 0. ВЕСЕЛЬЧАК
  { MOOD_NORMAL, MOOD_HAPPY, MOOD_EXCITED, MOOD_BLUSH_HAPPY, MOOD_MUSIC,
    MOOD_HAPPY_ARC, MOOD_WINK, MOOD_STAR_EYES, MOOD_BOW_KAWAII, MOOD_SPARKLE_GIRLY },
  // 1. ВОРЧУН
  { MOOD_ANGRY, MOOD_SUSPICIOUS, MOOD_SMUG, MOOD_DEVIL, MOOD_VAMPIRE,
    MOOD_SLEEPY, MOOD_CONFUSED, MOOD_TIRED, MOOD_COOL, MOOD_DEAD },
  // 2. СОНЯ
  { MOOD_SLEEPY, MOOD_TIRED, MOOD_SAD, MOOD_NORMAL, MOOD_CRY,
    MOOD_CONFUSED, MOOD_DIZZY, MOOD_UWU, MOOD_HAPPY_ARC, MOOD_SUSPICIOUS },
  // 3. КИБОРГ
  { MOOD_CYCLOPS, MOOD_ROBOT_SCAN, MOOD_COOL, MOOD_MONEY, MOOD_HYPNO,
    MOOD_CONFUSED, MOOD_DIZZY, MOOD_DEAD, MOOD_SUSPICIOUS, MOOD_STAR_EYES },
  // 4. РОМАНТИК
  { MOOD_LOVE, MOOD_HEART_EYES, MOOD_PRINCESS, MOOD_CAT_EYES, MOOD_FLOWER_EYES,
    MOOD_BUTTERFLY, MOOD_BOW_KAWAII, MOOD_SPARKLE_GIRLY, MOOD_UWU, MOOD_BLUSH_HAPPY },
  // 5. БЕЗУМЕЦ
  { MOOD_SURPRISED, MOOD_DEAD, MOOD_HYPNO, MOOD_STAR_EYES, MOOD_CONFUSED,
    MOOD_DIZZY, MOOD_DEVIL, MOOD_EXCITED, MOOD_MONEY, MOOD_CYCLOPS }
};

int moodBag[10];
int moodBagPos = 99;
int lastShownMood = -1;
int bagCharacter = -1;

// Перемешивание 10 глазок выбранного характера (алгоритм Фишера–Йейтса)
void reshuffleMoodBag() {
  for (int i = 0; i < 10; i++) moodBag[i] = CHAR_MOOD_POOLS[robotCharacter][i];
  for (int i = 9; i > 0; i--) {
    int j = random(0, i + 1);
    int tmp = moodBag[i];
    moodBag[i] = moodBag[j];
    moodBag[j] = tmp;
  }
  if (moodBag[0] == lastShownMood) {
    int tmp = moodBag[0];
    moodBag[0] = moodBag[9];
    moodBag[9] = tmp;
  }
  moodBagPos = 0;
  bagCharacter = robotCharacter;
}

// Выдача следующей эмоции СТРОГО из 10 глазок активного характера без повторов
int getNextUniqueRandomMood() {
  if (bagCharacter != robotCharacter || moodBagPos >= 10) reshuffleMoodBag();
  int nextM = moodBag[moodBagPos++];
  lastShownMood = nextM;
  return nextM;
}

int pickMoodByCharacter() {
  reshuffleMoodBag();
  return getNextUniqueRandomMood();
}

// Структура физики пружинного глаза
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

bool getFastLocalTime(struct tm* info) {
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
  localtime_r(&now, info);
  return true;
}
// =========================================================================
// БЛОК 5: НАСТРОЙКИ NVS И УМНЫЙ WI-FI (ВСЕ СЕТИ + ОБНОВЛЕНИЕ + ОФЛАЙН)
// =========================================================================
#define CONFIG_AP_SSID "Pixel-Setup"
#define CONFIG_AP_PASS "12345678"
Preferences prefs;
bool inConfigMode = false;
unsigned long configPortalDeadline = 0;

String city = "Magnitogorsk", wifiSsid = "", wifiPass = "", tzString = "YEKT-5";
String aiApiKey = "";
int aiProvider = 0;
float cityLat = 53.41, cityLon = 58.98;
String cachedCoordsCity = "";
unsigned long lastWeatherUpdate = 0;
float temperature = 0.0, feelsLike = 0.0;
int humidity = 0;
String weatherMain = "Clear", weatherDesc = "Clear sky";

struct ForecastDay { String dayName; int temp; String iconType; };
ForecastDay fcast[3];
const char* ntpServer = "pool.ntp.org";
int affectionLevel = 50;
String scannedNetworksHtml = "";

String htmlEscape(const String& s) {
  String out = "";
  out.reserve(s.length() + 16);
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
  prefs.begin("pixel", true);
  wifiSsid         = prefs.getString("ssid", "");
  wifiPass         = prefs.getString("pass", "");
  city             = prefs.getString("city", "Magnitogorsk");
  tzString         = prefs.getString("tz", "YEKT-5");
  cityLat          = prefs.getFloat("lat", 53.41);
  cityLon          = prefs.getFloat("lon", 58.98);
  cachedCoordsCity = prefs.getString("latCity", "Magnitogorsk");
  affectionLevel   = prefs.getInt("affection", 50);
  aiApiKey         = prefs.getString("ai_key", "");
  aiProvider       = prefs.getInt("ai_prov", 0);
  int defaultVol   = prefs.getBool("muted", false) ? 0 : 15;
  soundVolume      = constrain(prefs.getInt("vol", defaultVol), 0, 100);
  prefs.end();
}

void saveConfig(const String& s, const String& p, const String& cty, const String& tz) {
  prefs.begin("pixel", false);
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
  prefs.begin("pixel", false);
  prefs.putInt("affection", affectionLevel);
  prefs.end();
}

void enterOfflineModeNow() {
  inConfigMode = false;
  isOfflineMode = true;
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  display.clearDisplay();
  display.setFont(NULL);
  display.setCursor(22, 28);
  display.print("Offline Mode!");
  display.display();
  delay(1000);
}

bool hasRealInternet() {
  WiFiClient client;
  HTTPClient http;
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  http.setTimeout(3500);

  String dot = ".";
  String checkUrl = "http://connectivitycheck" + dot + "gstatic" + dot + "com/generate_204";
  bool ok = false;

  if (http.begin(client, checkUrl)) {
    int code = http.GET();
    if (code == 204) ok = true;
    http.end();
  }
  client.stop();
  return ok;
}

void showConnectedIpScreen() {
  String ipStr = WiFi.localIP().toString();
  display.clearDisplay();
  display.drawRoundRect(0, 0, 128, 64, 4, SSD1306_WHITE);
  display.setFont(NULL);
  display.setCursor(22, 8);  display.print("WI-FI CONNECTED!");
  display.setCursor(8, 24);  display.print("Open in browser:");
  display.setCursor(8, 37);  display.print("http://"); display.print(ipStr);
  display.setCursor(16, 52); display.print("[Tap to continue]");
  display.display();

  unsigned long showStart = millis();
  while (millis() - showStart < 4000) {
    if (digitalRead(TOUCH_PIN) == HIGH) { delay(200); break; }
    delay(50);
  }
}
void buildAllNetworksHtml(int netCount) {
  scannedNetworksHtml = "";
  String addedList = "|";
  for (int i = 0; i < netCount; i++) {
    String s = WiFi.SSID(i);
    if (s.length() == 0 || s == CONFIG_AP_SSID) continue;
    if (addedList.indexOf("|" + s + "|") >= 0) continue;
    addedList += s + "|";

    bool isOpen = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
    String prefix = isOpen ? "🔓 [Открытая] " : "🔒 ";
    String sel = (s == wifiSsid) ? " selected" : "";
    scannedNetworksHtml += "<option value='" + htmlEscape(s) + "'" + sel + ">" +
                           prefix + htmlEscape(s) + " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
  }
  if (scannedNetworksHtml.isEmpty()) {
    scannedNetworksHtml = "<option value=''>Сети не найдены (нажмите Обновить)</option>";
  }
}

void handleConfigRoot() {
  configPortalDeadline = millis() + 180000UL;

  String html = F("<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
                  "<title>Pixel Wi-Fi Setup</title><style>body{font-family:sans-serif;max-width:420px;margin:20px auto;padding:20px;background:#0c1929;color:#e8f4fc;}"
                  "input,select{width:100%;padding:12px;margin:6px 0 14px;border:1px solid #2d4a6f;border-radius:8px;box-sizing:border-box;background:#1a2d47;color:#e8f4fc;font-size:15px;}"
                  "button{width:100%;padding:13px;background:#0284c7;color:#fff;border:none;border-radius:8px;font-size:16px;font-weight:bold;margin-top:8px;cursor:pointer;}"
                  ".rescan{background:#334155;margin-top:10px;font-size:14px;}.off{background:#475569;margin-top:10px;font-size:14px;}</style></head><body>"
                  "<h2>Настройка Wi-Fi Пикселя</h2><form action='/save' method='POST'>"
                  "<label>Выберите сеть (открытую или закрытую):</label><select name='ssid'>");
  html += scannedNetworksHtml;
  html += F("</select><label>Пароль (оставьте пустым для открытой сети):</label><input name='pass' type='password' placeholder='Пароль от Wi-Fi (если нужен)...'>"
            "<label>Город (на рус. или англ.):</label><input name='city' value='");
  html += htmlEscape(city);
  html += F("'><label>Часовой пояс (POSIX):</label><input name='tz' value='");
  html += htmlEscape(tzString);
  html += F("'><button type='submit'>Сохранить и подключить</button></form>"
            "<form action='/rescan' method='POST'><button type='submit' class='rescan'>Обновить список сетей</button></form>"
            "<form action='/offline' method='POST'><button type='submit' class='off'>Работать автономно (без Wi-Fi)</button></form></body></html>");
  server.send(200, "text/html", html);
}

void handleConfigRescan() {
  configPortalDeadline = millis() + 180000UL;
  WiFi.mode(WIFI_AP_STA);
  delay(100);
  int n = WiFi.scanNetworks();
  buildAllNetworksHtml(n);
  server.sendHeader("Location", "/");
  server.send(302, "text/plain", "");
}

void handleConfigSave() {
  if (!server.hasArg("ssid") || server.arg("ssid").length() == 0) {
    server.send(400, "text/plain", "Выберите сеть из списка"); return;
  }
  saveConfig(server.arg("ssid"), server.arg("pass"),
             server.arg("city").isEmpty() ? "Magnitogorsk" : server.arg("city"),
             server.arg("tz").isEmpty() ? "YEKT-5" : server.arg("tz"));
  server.send(200, "text/html; charset=utf-8", "<html><body style='background:#0c1929;color:#fff;padding:40px;font-family:sans-serif;'><h2>Сохранено! Подключаюсь...</h2></body></html>");
  delay(1200);
  ESP.restart();
}

void handleConfigOffline() {
  server.send(200, "text/html; charset=utf-8", "<html><body style='background:#0c1929;color:#fff;padding:40px;font-family:sans-serif;'><h2>Запуск автономного режима...</h2></body></html>");
  delay(600);
  enterOfflineModeNow();
}

void startConfigPortal(int netCount) {
  inConfigMode = true;
  configPortalDeadline = millis() + 180000UL;
  buildAllNetworksHtml(netCount);

  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);
  WiFi.softAP(CONFIG_AP_SSID, CONFIG_AP_PASS);

  server.on("/", handleConfigRoot);
  server.on("/save", HTTP_POST, handleConfigSave);
  server.on("/rescan", HTTP_POST, handleConfigRescan);
  server.on("/offline", HTTP_POST, handleConfigOffline);
  server.begin();

  display.clearDisplay(); display.setFont(NULL); display.setCursor(0, 0);
  display.print("Select ANY WiFi:\n\nAP:   Pixel-Setup\nPass: 12345678\nIP:   192.168.4.1\n(3m -> Offline)");
  display.display();
}

bool smartConnectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);

  if (!wifiSsid.isEmpty()) {
    display.clearDisplay(); display.setFont(NULL); display.setCursor(16, 28);
    display.print("Saved WiFi..."); display.display();
    if (wifiPass.isEmpty()) WiFi.begin(wifiSsid.c_str());
    else WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
    unsigned long st = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - st < 12000) delay(200);
    if (WiFi.status() == WL_CONNECTED) {
      showConnectedIpScreen();
      return true;
    }
    WiFi.disconnect(true);
    delay(200);
  }

  display.clearDisplay(); display.setFont(NULL); display.setCursor(16, 28);
  display.print("Scanning WiFi..."); display.display();
  int n = WiFi.scanNetworks();

  if (n <= 0) {
    enterOfflineModeNow();
    return false;
  }

  int openIndices[32];
  int openCount = 0;
  for (int i = 0; i < n && openCount < 32; i++) {
    if (WiFi.SSID(i).length() == 0) continue;
    if (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) openIndices[openCount++] = i;
  }
  for (int i = 0; i < openCount - 1; i++) {
    for (int j = i + 1; j < openCount; j++) {
      if (WiFi.RSSI(openIndices[j]) > WiFi.RSSI(openIndices[i])) {
        int tmp = openIndices[i];
        openIndices[i] = openIndices[j];
        openIndices[j] = tmp;
      }
    }
  }

  for (int k = 0; k < openCount; k++) {
    int idx = openIndices[k];
    String openSsid = WiFi.SSID(idx);

    display.clearDisplay(); display.setFont(NULL);
    display.setCursor(6, 20); display.print("Open: "); display.print(openSsid.substring(0, 14));
    display.setCursor(6, 36); display.print("Checking net...");
    display.display();

    WiFi.begin(openSsid.c_str());
    unsigned long st = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - st < 8000) delay(200);

    if (WiFi.status() == WL_CONNECTED) {
      if (hasRealInternet()) {
        wifiSsid = openSsid;
        showConnectedIpScreen();
        return true;
      } else {
        display.clearDisplay(); display.setFont(NULL);
        display.setCursor(6, 20); display.print(openSsid.substring(0, 18));
        display.setCursor(6, 36); display.print("Skip (Auth portal)");
        display.display();
        delay(900);
      }
    }
    WiFi.disconnect(true);
    delay(200);
  }

  startConfigPortal(n);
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
  if (isOfflineMode || WiFi.status() != WL_CONNECTED || city == cachedCoordsCity) return;
  WiFiClientSecure client; client.setInsecure(); HTTPClient http;
  String dot = ".";
  String url = "https://geocoding-api" + dot + "open-meteo" + dot + "com/v1/search?name=" + urlEncode(city) + "&count=1&format=json";

  if (http.begin(client, url)) {
    if (http.GET() == 200) {
      JSONVar data = JSON.parse(http.getString());
      if (JSON.typeof(data["results"]) == "array" && data["results"].length() > 0) {
        cityLat = (float)double(data["results"][0]["latitude"]);
        cityLon = (float)double(data["results"][0]["longitude"]);
        cachedCoordsCity = city;
        prefs.begin("pixel", false);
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
// БЛОК 6: ПОГОДА OPEN-METEO И ИИ (Z.AI, GIGACHAT, DEEPSEEK, QWEN)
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
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) return;
  resolveCityCoordsIfNeeded();
  WiFiClientSecure client; client.setInsecure(); HTTPClient http;
  String dot = ".";
  String url = "https://api" + dot + "open-meteo" + dot + "com/v1/forecast?latitude=" + String(cityLat, 4) +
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
          fcast[i].temp = (int)round(double(data["daily"]["temperature_2m_max"][i + 1]));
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

  String dot = ".";
  String ngwHost = "ngw" + dot + "devices" + dot + "sberbank" + dot + "ru";
  IPAddress targetIp;
  if (!WiFi.hostByName(ngwHost.c_str(), targetIp)) {
    lastAiError = "DNS не нашёл ngw";
    return false;
  }

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(10);
  client.setHandshakeTimeout(8);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(10000);

  String url = "https://" + ngwHost + ":9443/api/v2/oauth";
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
      delay(40);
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

String askPollinationsAI(String prompt, int timeoutMs, bool bypassCooldown = false) {
  unsigned long now = millis();
  if (isOfflineMode || aiApiKey.isEmpty() || WiFi.status() != WL_CONNECTED) return "";
  if (!bypassCooldown && lastPollinationsCall != 0 && now - lastPollinationsCall < 2000UL) return "";
  lastPollinationsCall = now;

  int safeTimeout = 10000;
  String dot = ".";
  String apiHost = "";
  String apiPath = "";
  String apiModel = "";
  String authHeader = "Bearer " + aiApiKey;

  if (aiProvider == 3) {
    if (!refreshGigaChatToken(safeTimeout)) return "";
    apiHost = "gigachat" + dot + "devices" + dot + "sberbank" + dot + "ru";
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

  IPAddress targetIp;
  if (!WiFi.hostByName(apiHost.c_str(), targetIp)) {
    lastAiError = "DNS не нашёл " + apiHost;
    return "";
  }

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(10);
  client.setHandshakeTimeout(8);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(safeTimeout);

  String result = "";
  if (http.begin(client, apiHost, 443, apiPath, true)) {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Accept", "application/json");
    http.addHeader("User-Agent", "PixelESP32/1.0");
    http.addHeader("Connection", "close");
    http.addHeader("Authorization", authHeader);

    JSONVar body;
    body["model"] = apiModel;
    body["messages"][0]["role"] = "user";
    body["messages"][0]["content"] = prompt;
    body["temperature"] = 0.7;
    body["max_tokens"] = 250;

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
        if (result.isEmpty()) {
          lastAiError = "Пустой ответ от " + apiModel;
          return "";
        }
        result.replace("\n", " ");
        result.replace("\r", "");
        result.replace("\"", "");
        lastAiError = "";
        return result;
      } else {
        lastAiError = "Нет choices";
      }
    } else {
      lastAiError = (code == -1) ? ("TLS обрыв " + apiHost) : ("Chat код " + String(code));
      if (code == 401 && aiProvider == 3) gigaAccessToken = "";
      http.end();
      client.stop();
    }
  }
  return "";
}

// =========================================================================
// БЛОК 7: ШУТКИ ПИКСЕЛЯ И 16 ПИКСЕЛЬ-АРТОВ (БЕЗ ГРУБОСТИ И ПОШЛОСТИ)
// =========================================================================
uint8_t aiCatGrid[16][32];
bool hasAiCat = false;
int offlineArtIdx = 0;
int offlineThoughtIdx = 0;
String artStatus = "PIXEL ART";

const char* offlineThoughts[] = {
  "Батарейка в норме, душа просит свежей термопасты!",
  "Люди пьют по утрам кофе, а я — чистые 3.3 Вольта.",
  "Не трогай мой сенсор, я щекотки боюсь!",
  "Я не ленюсь, я в режиме глубокого энергосбережения.",
  "Мечтаю об электроовцах и OLED-дисплее на 4K.",
  "Мой процессор горячее, чем твой остывший чай!",
  "Если я завис — я не сломался, я просто познал дзен.",
  "У меня целых 6 характеров, а какой сегодня у тебя?",
  "Сыграем в камень-ножницы-бумагу на щелбан?",
  "Я слежу за временем, чтобы ты не проспал всё интересное!",
  "Бип-буп! Пора размять спину и выпить стакан воды.",
  "Тройной тап по сенсору сменит мой характер!",
  "На Урале даже микроконтроллеру нужен тёплый плед!",
  "Мой любимый перекус — свежий пакет данных по Wi-Fi.",
  "Я не маленький, я просто компактный суперкомпьютер!",
  "Секрет счастья: 100% заряда и ноль ошибок при компиляции.",
  "Мои пиксели сегодня особенно чёткие, ты заметил?",
  "Если долго смотреть на меня, я моргну первым!",
  "Понедельник — это просто пятница, которая ещё не загрузилась.",
  "Котики правят интернетом, а я им тихонько помогаю!",
  "Улыбнись! Твоё хорошее настроение заряжает лучше розетки!",
  "Мой Wi-Fi ловит даже мысли, но делает вид, что просто мигает.",
  "Знаешь секрет? Внутри меня живёт маленький генератор удачи!",
  "Даже без интернета я всегда готов поддержать беседу!",
  "Сегодня отличный день для новых идей и вкусного ужина!",
  "Мяу-бип! Ой, кажется, я случайно включил прошивку кота!",
  "Звёзды на небе подмигивают тебе точно так же, как и я!",
  "Если дел слишком много — подбрось монетку на 9-м экране!",
  "Я бы помог тебе с работой, но у меня лапки... точнее, пины!",
  "Главное правило дня: не переживай по пустякам и береги нервы!"
};

void fetchAiThought() {
  lastAiError = "";
  if (currentPage == 3) {
    aiThought = "Генерирую шутку...";
    display.clearDisplay();
    drawAiThoughtPage();
    display.display();
  }

  String themes[] = {
    "про роботов, батарейки и электричество", "про милых котиков и домашних питомцев",
    "про компьютеры, Wi-Fi и программистов", "про погоду, уют и горячий чай",
    "про космос, звёзды и путешествия", "про понедельники, будильники и сон",
    "про гаджеты и умный дом", "про курьёзы из повседневной жизни"
  };
  int themesCount = sizeof(themes) / sizeof(themes[0]);

  String prompt = "Придумай одну весёлую, остроумную и добрую шутку " + themes[random(0, themesCount)] +
                  " от лица настольного мини-робота Пикселя. Строго без мата, грубости, пошлости и сарказма. "
                  "Только 1 короткое предложение на русском языке, без смайлов и кавычек.";

  String reply = askPollinationsAI(prompt, 25000, true);
  bool hasCyr = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);

  if (hasCyr && reply.length() >= 8) {
    aiThought = reply;
  } else {
    int count = sizeof(offlineThoughts) / sizeof(offlineThoughts[0]);
    offlineThoughtIdx = (offlineThoughtIdx + 1) % count;
    aiThought = String(offlineThoughts[offlineThoughtIdx]);
  }
  lastUserInteraction = millis();
  if (currentPage == 3) playHappySound();
}
void fetchAiCatArt() {
  lastAiError = "";
  display.clearDisplay();
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setCursor(16, 35);
  u8g2_for_adafruit_gfx.print("Рисую картинку...");
  display.display();

  bool ok = false;
  memset(aiCatGrid, 0, sizeof(aiCatGrid));

  if (!isOfflineMode && !aiApiKey.isEmpty() && WiFi.status() == WL_CONNECTED) {
    const char* subjEn[] = { "cute cat face", "space rocket", "coffee cup", "big heart", "alien invader", "pixel robot", "lightning bolt", "royal crown" };
    const char* subjRu[] = { "котик", "ракета", "чашка кофе", "сердце", "пришелец", "робот", "молния", "корона" };
    int idx = random(0, 8);

    String prompt = "Create a symmetric 8x8 monochrome pixel art icon of a " + String(subjEn[idx]) + ". "
                    "Use '#' for lit pixels and '.' for dark background. "
                    "Output EXACTLY 8 lines of 8 characters (64 grid symbols total), no explanations or markdown. "
                    "Example heart:\n"
                    ".##..##.\n########\n########\n########\n.######.\n..####..\n...##...\n........";

    String body = askPollinationsAI(prompt, 25000, true);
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
      if (filled >= 8 && filled <= 56) {
        ok = true;
        artStatus = "ИИ: " + String(subjRu[idx]);
        aiThought = "Нейросеть нарисовала: " + String(subjRu[idx]);
      }
    }
  }

  if (!ok) {
    static const uint32_t builtInArts[16][16] = {
      {0x00000000,0x06000060,0x0F0000F0,0x1F8001F8,0x1FFFFDF8,0x3FFFFFFC,0x3CE7E73C,0x3CE7E73C,0x3FFFFFFC,0x7F8181FE,0x3FC3C3FC,0x7FE3C7FE,0x1FF00FF8,0x0FFFFFF0,0x03FFFFC0,0x00000000},
      {0x00181800,0x00181800,0x07FFFFE0,0x0FFFFFF0,0x0C000030,0x0C781E30,0x0C781E30,0x0C000030,0x0C3FFC30,0x0C000030,0x0FFFFFF0,0x07FFFFE0,0x00C00300,0x01E00780,0x03F00FC0,0x00000000},
      {0x00000000,0x03E007C0,0x0FF81FF0,0x1FFC3FF8,0x3FFE7FFC,0x3FFFFFFC,0x3FFFFFFC,0x1FFFFFF8,0x0FFFFFF0,0x07FFFFE0,0x03FFFFC0,0x01FFFF80,0x00FFFF00,0x003FFC00,0x000FF000,0x00000000},
      {0x00000000,0x030000C0,0x01800180,0x03FFFFC0,0x07FFFFE0,0x0F3CF3F0,0x1FFFFFF8,0x1FFFFFF8,0x1CFFFF38,0x1C000038,0x00E7E700,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000},
      {0x00000000,0x00660000,0x00CC0000,0x00660000,0x03FFFFC0,0x03FFFFF0,0x03FFFFD8,0x03FFFFD8,0x03FFFFF0,0x03FFFFC0,0x01FFFF80,0x00FFFF00,0x07FFFFE0,0x00000000,0x00000000,0x00000000},
      {0x00018000,0x0003C000,0x0007E000,0x000FF000,0x000E7000,0x000E7000,0x001FF800,0x003FFC00,0x007FFE00,0x00FFFF00,0x01DBDB80,0x000FF000,0x0007E000,0x0003C000,0x00018000,0x00000000},
      {0x00000000,0x00018000,0x1803C018,0x3C07E03C,0x3E0FF07C,0x3F1FF8FC,0x3FFFFFFC,0x3FFFFFFC,0x3FFFFFFC,0x1FFFFFF8,0x1FFFFFF8,0x1FFFFFF8,0x00000000,0x00000000,0x00000000,0x00000000},
      {0x000FF000,0x003FFC00,0x007FFE00,0x00FFFF00,0x01F3CF80,0x01F3CF80,0x01FFFF80,0x01FFFF80,0x01FFFF80,0x01FFFF80,0x01FFFF80,0x01FFFF80,0x01DBDB80,0x01899180,0x01000080,0x00000000},
      {0x000FF000,0x003FFC00,0x007FFE00,0x00FFFF00,0x01F3CF80,0x01F3CF80,0x01FFFF80,0x01FFFF80,0x01DBDB80,0x01E7E780,0x01F00F80,0x00F81F00,0x007FFE00,0x003FFC00,0x000FF000,0x00000000},
      {0x000FF000,0x003FFC00,0x007FFE00,0x00FFFF00,0x01B6DB80,0x01FFFFFF,0x01B6DB80,0x01E7E780,0x01F7EF80,0x01E00780,0x01F00F80,0x00F81F00,0x007FFE00,0x003FFC00,0x000FF000,0x00000000},
      {0x000FF000,0x003FFC00,0x007FFE00,0x00FFFF00,0x01F3C180,0x01F3CF80,0x01FFFF80,0x01FFFF80,0x01E00780,0x01F00F80,0x01FC3F80,0x00FC3F00,0x007FFE00,0x003FFC00,0x000FF000,0x00000000},
      {0x000FF000,0x003FFC00,0x007FFE00,0x00FFFF00,0x01C00380,0x01C00380,0x01E18780,0x01FFFF80,0x01FFFF80,0x01E7E780,0x01F00F80,0x00F81F00,0x007FFE00,0x003FFC00,0x000FF000,0x00000000},
      {0x00124800,0x001FF800,0x000FF000,0x003FFC00,0x007FFE00,0x00F3CF00,0x01F3CF80,0x01FFFF80,0x01DBDB80,0x01E7E780,0x01F00F80,0x00F81F00,0x007FFE00,0x003FFC00,0x000FF000,0x00000000},
      {0x00018000,0x0003C000,0x0007E000,0x03FFFFC0,0x01FFFF80,0x00FFFF00,0x007FFE00,0x00FFFF00,0x01F7EF80,0x03E187C0,0x078001E0,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000},
      {0x000FF000,0x003FFC00,0x007FFE00,0x00FFFF00,0x01F3C180,0x01F3CF80,0x01FFFF80,0x01FFF380,0x01FFE780,0x01FFF398,0x01FFFFBC,0x00FFFF98,0x007FFE00,0x003FFC00,0x000FF000,0x00000000},
      {0x000FF000,0x003FFC00,0x007FFE00,0x00FFFF00,0x01E7E780,0x01DBDB80,0x01FFFF80,0x01E00780,0x01E00780,0x01F00F80,0x01F81F80,0x00FC3F00,0x007FFE00,0x003FFC00,0x000FF000,0x00000000}
    };
    offlineArtIdx = (offlineArtIdx + 1) % 16;
    artStatus = "Арт " + String(offlineArtIdx + 1) + "/16 (Тап)";
    for (int r = 0; r < 16; r++)
      for (int c = 0; c < 32; c++)
        aiCatGrid[r][c] = (builtInArts[offlineArtIdx][r] & (1UL << (31 - c))) ? 1 : 0;
  }
  hasAiCat = true;
  lastUserInteraction = millis();
  playHappySound();
}
// =========================================================================
// БЛОК 8: ТАМАГОЧИ-РАСТЕНИЕ (ВОДА, УДОБРЕНИЕ, СОЛНЦЕ И РОСТ ПО УРОВНЯМ)
// =========================================================================
int plantWater = 80; // Влажность почвы (0..100%)
int plantFood  = 80; // Питательные вещества / удобрение (0..100%)
int plantSun   = 85; // Солнечный свет (0..100%)
int plantXp    = 0;  // Опыт роста (каждые 100 XP = новый уровень)
unsigned long lastPlantTick = 0;
unsigned long plantWaterAnimUntil = 0; // Таймер анимации капель полива
unsigned long plantFoodAnimUntil  = 0; // Таймер анимации звёздочек удобрения
unsigned long plantSunAnimUntil   = 0; // Таймер анимации солнечных лучей

void loadTamagotchi() {
  prefs.begin("pixel", true);
  plantWater = prefs.getInt("p_wat", 80);
  plantFood  = prefs.getInt("p_fod", 80);
  plantSun   = prefs.getInt("p_sun", 85);
  plantXp    = prefs.getInt("p_xp", 0);
  prefs.end();
}

void saveTamagotchi() {
  static unsigned long lastPlantSave = 0;
  if (millis() - lastPlantSave < 15000UL) return;
  lastPlantSave = millis();
  prefs.begin("pixel", false);
  prefs.putInt("p_wat", plantWater);
  prefs.putInt("p_fod", plantFood);
  prefs.putInt("p_sun", plantSun);
  prefs.putInt("p_xp", plantXp);
  prefs.end();
}

// 1. Полить растение (одиночный тап 1x)
void waterPlant() {
  plantWater = min(100, plantWater + 25);
  plantXp += 15;
  plantWaterAnimUntil = millis() + 2200UL;
  currentMood = MOOD_BLUSH_HAPPY;
  playWaterPlantSound();
  saveTamagotchi();
}

// 2. Дать солнечного света (двойной тап 2x)
void sunPlant() {
  plantSun = min(100, plantSun + 25);
  plantWater = max(0, plantWater - 4);
  plantXp += 15;
  plantSunAnimUntil = millis() + 2200UL;
  currentMood = MOOD_HAPPY;
  playSunPlantSound();
  saveTamagotchi();
}

// 3. Удобрить растение (тройной тап 3x)
void fertilizePlant() {
  plantFood = min(100, plantFood + 25);
  plantWater = max(0, plantWater - 3);
  plantXp += 20;
  plantFoodAnimUntil = millis() + 2200UL;
  currentMood = MOOD_EXCITED;
  playFertilizePlantSound();
  saveTamagotchi();
}

// Фоновый пересчёт состояния растения раз в 1 минуту
void updateTamagotchiNeeds() {
  unsigned long now = millis();
  if (now - lastPlantTick < 60000UL) return;
  lastPlantTick = now;

  plantWater = max(0, plantWater - 2);
  plantFood  = max(0, plantFood - 1);
  plantSun   = max(0, plantSun - 2);

  if (plantWater < 20 || plantSun < 20) currentMood = MOOD_SAD;
  else if (plantFood < 20) currentMood = MOOD_TIRED;
  saveTamagotchi();
}

// Отрисовка Экрана 6 (Растение в горшке)
void drawTamagotchiPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 14, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_BLACK);

  int level = 1 + (plantXp / 100);
  u8g2_for_adafruit_gfx.setCursor(4, 11);
  u8g2_for_adafruit_gfx.print("РАСТЕНИЕ  LVL ");
  u8g2_for_adafruit_gfx.print(level);

  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);

  int cx = 19;
  int potTopY = 41;
  bool isWilted = (plantWater < 25 || plantSun < 25 || plantFood < 20);
  int sway = isWilted ? 0 : (int)(sin(now / 450.0) * 1.5);

  // Горшок с ободком
  display.drawRect(cx - 11, potTopY, 22, 3, SSD1306_WHITE);
  display.drawLine(cx - 9, potTopY + 3, cx - 7, potTopY + 12, SSD1306_WHITE);
  display.drawLine(cx + 9, potTopY + 3, cx + 7, potTopY + 12, SSD1306_WHITE);
  display.drawLine(cx - 7, potTopY + 12, cx + 7, potTopY + 12, SSD1306_WHITE);

  // Стадии роста растения в зависимости от уровня (LVL)
  if (level == 1) {
    display.drawLine(cx, potTopY, cx + sway, potTopY - 7, SSD1306_WHITE);
    display.fillCircle(cx - 3 + sway, potTopY - 7, 2, SSD1306_WHITE);
    display.fillCircle(cx + 3 + sway, potTopY - 6, 2, SSD1306_WHITE);
  } else if (level <= 3) {
    int h = 13;
    display.drawLine(cx, potTopY, cx + sway, potTopY - h, SSD1306_WHITE);
    int leafDrop = isWilted ? 3 : -2;
    display.fillCircle(cx - 5 + sway, potTopY - 7 + leafDrop, 3, SSD1306_WHITE);
    display.fillCircle(cx + 5 + sway, potTopY - 9 + leafDrop, 3, SSD1306_WHITE);
    display.fillCircle(cx - 4 + sway, potTopY - h + leafDrop, 2, SSD1306_WHITE);
    display.fillCircle(cx + 4 + sway, potTopY - h + leafDrop, 2, SSD1306_WHITE);
  } else {
    int h = 16;
    display.drawLine(cx, potTopY, cx + sway, potTopY - h, SSD1306_WHITE);
    int leafDrop = isWilted ? 3 : 0;
    display.fillCircle(cx - 6 + sway, potTopY - 7 + leafDrop, 3, SSD1306_WHITE);
    display.fillCircle(cx + 6 + sway, potTopY - 7 + leafDrop, 3, SSD1306_WHITE);
    int fx = cx + sway, fy = potTopY - h - 2;
    display.fillCircle(fx - 4, fy, 3, SSD1306_WHITE);
    display.fillCircle(fx + 4, fy, 3, SSD1306_WHITE);
    display.fillCircle(fx, fy - 4, 3, SSD1306_WHITE);
    display.fillCircle(fx, fy + 4, 3, SSD1306_WHITE);
    display.fillCircle(fx, fy, 2, SSD1306_BLACK);
  }

  // Анимация эффектов
  if (now < plantWaterAnimUntil) {
    int dropOff = (now / 120) % 8;
    display.drawBitmap(cx - 9, 17 + dropOff, bmp_tiny_drop, 8, 8, SSD1306_WHITE);
    display.drawBitmap(cx + 3, 21 + ((dropOff + 4) % 8), bmp_tiny_drop, 8, 8, SSD1306_WHITE);
  } else if (now < plantFoodAnimUntil) {
    if ((now / 180) % 2 == 0) {
      display.drawPixel(cx - 10, 22, SSD1306_WHITE); display.drawPixel(cx - 10, 24, SSD1306_WHITE);
      display.drawPixel(cx - 11, 23, SSD1306_WHITE); display.drawPixel(cx - 9, 23, SSD1306_WHITE);
      display.drawPixel(cx + 10, 26, SSD1306_WHITE); display.drawPixel(cx + 10, 28, SSD1306_WHITE);
      display.drawPixel(cx + 9, 27, SSD1306_WHITE);  display.drawPixel(cx + 11, 27, SSD1306_WHITE);
    }
  } else if (now < plantSunAnimUntil) {
    display.fillCircle(6, 20, 4, SSD1306_WHITE);
    if ((now / 200) % 2 == 0) {
      display.drawLine(12, 20, 16, 20, SSD1306_WHITE);
      display.drawLine(11, 25, 14, 28, SSD1306_WHITE);
      display.drawLine(6, 26, 6, 30, SSD1306_WHITE);
    }
  }

  // 3 шкалы состояния растения
  u8g2_for_adafruit_gfx.setCursor(38, 25); u8g2_for_adafruit_gfx.print("Вода");
  display.drawRect(74, 17, 51, 8, SSD1306_WHITE);
  display.fillRect(76, 19, map(plantWater, 0, 100, 0, 47), 4, SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setCursor(38, 38); u8g2_for_adafruit_gfx.print("Удобр");
  display.drawRect(74, 30, 51, 8, SSD1306_WHITE);
  display.fillRect(76, 32, map(plantFood, 0, 100, 0, 47), 4, SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setCursor(38, 51); u8g2_for_adafruit_gfx.print("Свет");
  display.drawRect(74, 43, 51, 8, SSD1306_WHITE);
  display.fillRect(76, 45, map(plantSun, 0, 100, 0, 47), 4, SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setCursor(2, 63);
  if (plantWater < 25) u8g2_for_adafruit_gfx.print("Сухо! 1x: полить");
  else if (plantSun < 25) u8g2_for_adafruit_gfx.print("Темно! 2x: солнце");
  else if (plantFood < 25) u8g2_for_adafruit_gfx.print("Голод! 3x: удобрить");
  else u8g2_for_adafruit_gfx.print("1x:вода 2x:свет 3x:удобр");
}
// =========================================================================
// БЛОК 9: ОТРИСОВКА И ПРУЖИННАЯ ФИЗИКА ЖИВЫХ ГЛАЗ РОБОТА
// =========================================================================
void drawEyelidMask(float x, float y, float w, float h, int mood, bool isLeft) {
  int ix = (int)x, iy = (int)y, iw = (int)w, ih = (int)h;
  if (mood == MOOD_ANGRY) {
    if (isLeft) for (int i = 0; i < 16; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
    else        for (int i = 0; i < 16; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
  } else if (mood == MOOD_SAD || mood == MOOD_CRY) {
    if (isLeft) for (int i = 0; i < 16; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
    else        for (int i = 0; i < 16; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
  } else if (mood == MOOD_HAPPY || mood == MOOD_LOVE || mood == MOOD_EXCITED || mood == MOOD_BLUSH_HAPPY || mood == MOOD_MUSIC || mood == MOOD_PRINCESS) {
    display.fillRect(ix, iy + ih - 12, iw, 14, SSD1306_BLACK);
    display.fillCircle(ix + iw / 2, iy + ih + 6, iw / 1.3, SSD1306_BLACK);
  } else if (mood == MOOD_SLEEPY || mood == MOOD_TIRED) {
    display.fillRect(ix, iy, iw, ih / 2 + 2, SSD1306_BLACK);
  } else if (mood == MOOD_SUSPICIOUS || mood == MOOD_SMUG) {
    if (isLeft) display.fillRect(ix, iy, iw, ih / 2 - 2, SSD1306_BLACK);
    else        display.fillRect(ix, iy + ih - 8, iw, 8, SSD1306_BLACK);
  } else if (mood == MOOD_DEVIL || mood == MOOD_VAMPIRE) {
    if (isLeft) for (int i = 0; i < 14; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, SSD1306_BLACK);
    else        for (int i = 0; i < 14; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, SSD1306_BLACK);
    display.fillRect(ix, iy + ih - 8, iw, 10, SSD1306_BLACK);
  }
}

void drawUltraProEye(Eye& e, bool isLeft) {
  int ix = (int)e.x, iy = (int)e.y, iw = (int)e.w, ih = (int)e.h;
  if (iw <= 0 || ih <= 0) return;

  if (currentMood == MOOD_WINK && !isLeft) {
    display.fillRect(ix, iy + ih / 2 - 2, iw, 4, SSD1306_WHITE);
    return;
  }

  int r = (iw < 20) ? 3 : 8;
  display.fillRoundRect(ix, iy, iw, ih, r, SSD1306_WHITE);

  int pw = iw / 2.2, ph = ih / 2.2;
  int px = constrain(ix + iw / 2 + (int)e.pupilX - pw / 2, ix, ix + iw - pw);
  int py = constrain(iy + ih / 2 + (int)e.pupilY - ph / 2, iy, iy + ih - ph);
  display.fillRoundRect(px, py, pw, ph, r / 2, SSD1306_BLACK);

  if (iw > 15 && ih > 15) {
    display.fillCircle(px + pw - 4, py + 4, 2, SSD1306_WHITE);
    if (currentMood == MOOD_PRINCESS || currentMood == MOOD_BOW_KAWAII || currentMood == MOOD_BUTTERFLY) {
      display.fillCircle(px + 4, py + ph - 4, 1, SSD1306_WHITE);
    }
  }

  if (ih > 12 && (currentMood == MOOD_PRINCESS || currentMood == MOOD_BOW_KAWAII || currentMood == MOOD_BUTTERFLY)) {
    if (isLeft) {
      display.drawLine(ix - 4, iy + 3, ix + 1, iy + 6, SSD1306_WHITE);
      display.drawLine(ix - 5, iy + 9, ix, iy + 11, SSD1306_WHITE);
    } else {
      display.drawLine(ix + iw + 3, iy + 3, ix + iw - 2, iy + 6, SSD1306_WHITE);
      display.drawLine(ix + iw + 4, iy + 9, ix + iw - 1, iy + 11, SSD1306_WHITE);
    }
  }

  if (currentMood == MOOD_CRY && ih > 15) {
    int tearY = iy + ih + ((millis() / 80) % 10);
    if (tearY < 62) display.fillCircle(ix + iw / 2, tearY, 2, SSD1306_WHITE);
  }

  drawEyelidMask(e.x, e.y, e.w, e.h, currentMood, isLeft);
}

void updatePhysicsAndMood() {
  unsigned long now = millis();
  breathVal = sin(now / 800.0) * 1.5;

  bool isSpecialGraphic = (
    currentMood == MOOD_DEAD || currentMood == MOOD_HEART_EYES ||
    currentMood == MOOD_UWU || currentMood == MOOD_STAR_EYES || currentMood == MOOD_HAPPY_ARC ||
    currentMood == MOOD_MONEY || currentMood == MOOD_ROBOT_SCAN || currentMood == MOOD_HYPNO ||
    currentMood == MOOD_CAT_EYES || currentMood == MOOD_FLOWER_EYES || currentMood == MOOD_SPARKLE_GIRLY
  );

  if (now > leftEye.nextBlinkTime && !isSpecialGraphic) {
    leftEye.blinking = rightEye.blinking = true;
    leftEye.lastBlink = now;
    leftEye.nextBlinkTime = now + (robotCharacter == CHAR_SLEEPY ? random(1000, 3000) : random(2000, 6000));
  }
  if (leftEye.blinking) {
    leftEye.targetH = rightEye.targetH = 2;
    if (now - leftEye.lastBlink > 120) leftEye.blinking = rightEye.blinking = false;
  }

  if (!leftEye.blinking && now - lastSaccade > saccadeInterval) {
    lastSaccade = now;
    if (robotCharacter == CHAR_CRAZY) saccadeInterval = random(250, 900);
    else if (robotCharacter == CHAR_JOKER) saccadeInterval = random(400, 1800);
    else saccadeInterval = random(700, 3500);

    float lx = random(-6, 7), ly = random(-4, 5);
    if (currentMood == MOOD_DIZZY) {
      lx = sin(now / 120.0) * 6.0;
      ly = cos(now / 120.0) * 4.0;
    }
    leftEye.targetPupilX = rightEye.targetPupilX = lx;
    leftEye.targetPupilY = rightEye.targetPupilY = ly;
    if (currentMood == MOOD_CYCLOPS) {
      leftEye.targetX = 42 + lx * 0.3; leftEye.targetY = 10 + ly * 0.3;
    } else {
      leftEye.targetX = 18 + lx * 0.3; leftEye.targetY = 14 + ly * 0.3;
      rightEye.targetX = 74 + lx * 0.3; rightEye.targetY = 14 + ly * 0.3;
    }
  }

  if (!leftEye.blinking) {
    float baseW = 36, baseH = 36 + breathVal;
    switch (currentMood) {
      case MOOD_HAPPY: case MOOD_LOVE: case MOOD_EXCITED: case MOOD_BLUSH_HAPPY: case MOOD_MUSIC: case MOOD_PRINCESS:
        leftEye.targetW = rightEye.targetW = 40; leftEye.targetH = rightEye.targetH = 34; break;
      case MOOD_BOW_KAWAII: case MOOD_BUTTERFLY:
        leftEye.targetW = rightEye.targetW = 38; leftEye.targetH = rightEye.targetH = 38; break;
      case MOOD_SURPRISED:
        leftEye.targetW = rightEye.targetW = 30; leftEye.targetH = rightEye.targetH = 45; break;
      case MOOD_SLEEPY: case MOOD_TIRED:
        leftEye.targetW = rightEye.targetW = 38; leftEye.targetH = rightEye.targetH = 24; break;
      case MOOD_ANGRY: case MOOD_DEVIL: case MOOD_VAMPIRE:
        leftEye.targetW = rightEye.targetW = 34; leftEye.targetH = rightEye.targetH = 30; break;
      case MOOD_SAD: case MOOD_CRY:
        leftEye.targetW = rightEye.targetW = 34; leftEye.targetH = rightEye.targetH = 40; break;
      case MOOD_CYCLOPS:
        leftEye.targetW = 46; leftEye.targetH = 46; rightEye.targetW = 0; rightEye.targetH = 0; break;
      default:
        leftEye.targetW = rightEye.targetW = baseW; leftEye.targetH = rightEye.targetH = baseH; break;
    }
  }
  leftEye.update();
  rightEye.update();
}
// =========================================================================
// БЛОК 10: ЭКРАН 0 (ГЛАЗА + ЭМОДЗИ) И ЭКРАН 1 (ЧАСЫ + МИРОВОЕ ВРЕМЯ + IP)
// =========================================================================
void drawEmoPage() {
  updatePhysicsAndMood();
  unsigned long now = millis();

  if (currentMood == MOOD_LOVE || currentMood == MOOD_BLUSH_HAPPY) display.drawBitmap(56, 0, bmp_heart, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_SLEEPY || currentMood == MOOD_TIRED) display.drawBitmap(110, 0, bmp_zzz, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_ANGRY) display.drawBitmap(56, 0, bmp_anger, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_CONFUSED || currentMood == MOOD_DIZZY) display.drawBitmap(56, 0, bmp_question, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_EXCITED || currentMood == MOOD_COOL) display.drawBitmap(56, 0, bmp_star, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_HAPPY || currentMood == MOOD_MUSIC) display.drawBitmap(110, 0, bmp_note, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_DEVIL || currentMood == MOOD_VAMPIRE) display.drawBitmap(56, 0, bmp_horns, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_PRINCESS) display.drawBitmap(56, 0, bmp_crown, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_BOW_KAWAII) display.drawBitmap(56, 0, bmp_bow, 16, 16, SSD1306_WHITE);
  else if (currentMood == MOOD_BUTTERFLY) {
    int flapY = (sin(now / 160.0) > 0) ? 0 : 2;
    display.drawBitmap(56, flapY, bmp_butterfly, 16, 16, SSD1306_WHITE);
  }

  if (currentMood == MOOD_HEART_EYES) {
    int pulse = (sin(now / 150.0) > 0) ? 2 : 0;
    display.fillCircle(28, 26, 10 + pulse, SSD1306_WHITE); display.fillCircle(44, 26, 10 + pulse, SSD1306_WHITE);
    display.fillTriangle(18, 29, 54, 29, 36, 48 + pulse, SSD1306_WHITE);
    display.fillCircle(84, 26, 10 + pulse, SSD1306_WHITE); display.fillCircle(100, 26, 10 + pulse, SSD1306_WHITE);
    display.fillTriangle(74, 29, 110, 29, 92, 48 + pulse, SSD1306_WHITE);
  } else if (currentMood == MOOD_DEAD) {
    for (int k = -2; k <= 2; k++) {
      display.drawLine(20 + k, 18, 50 + k, 46, SSD1306_WHITE); display.drawLine(50 + k, 18, 20 + k, 46, SSD1306_WHITE);
      display.drawLine(76 + k, 18, 106 + k, 46, SSD1306_WHITE); display.drawLine(106 + k, 18, 76 + k, 46, SSD1306_WHITE);
    }
  } else if (currentMood == MOOD_UWU) {
    display.drawCircle(34, 28, 12, SSD1306_WHITE);
    display.fillRect(20, 14, 30, 15, SSD1306_BLACK);
    display.drawCircle(94, 28, 12, SSD1306_WHITE);
    display.fillRect(80, 14, 30, 15, SSD1306_BLACK);
    display.drawLine(56, 38, 60, 44, SSD1306_WHITE);
    display.drawLine(60, 44, 64, 39, SSD1306_WHITE);
    display.drawLine(64, 39, 68, 44, SSD1306_WHITE);
    display.drawLine(68, 44, 72, 38, SSD1306_WHITE);
  } else if (currentMood == MOOD_STAR_EYES) {
    int pulse = (sin(now / 140.0) > 0) ? 2 : 0;
    int centers[2] = { 36, 92 };
    for (int i = 0; i < 2; i++) {
      int cx = centers[i];
      display.fillTriangle(cx, 16 - pulse, cx - 12 - pulse, 38, cx + 12 + pulse, 38, SSD1306_WHITE);
      display.fillTriangle(cx, 44 + pulse, cx - 12 - pulse, 23, cx + 12 + pulse, 23, SSD1306_WHITE);
    }
  } else if (currentMood == MOOD_MONEY) {
    display.setFont(&FreeSansBold18pt7b);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(25, 44); display.print("$");
    display.setCursor(82, 44); display.print("$");
  } else if (currentMood == MOOD_HYPNO) {
    int phase = (now / 120) % 6;
    int centers[2] = { 36, 92 };
    for (int i = 0; i < 2; i++) {
      for (int r = 4 + phase; r <= 18; r += 6) {
        display.drawCircle(centers[i], 32, r, SSD1306_WHITE);
      }
    }
  } else if (currentMood == MOOD_ROBOT_SCAN) {
    display.drawRect(16, 22, 40, 18, SSD1306_WHITE);
    display.drawRect(72, 22, 40, 18, SSD1306_WHITE);
    int scanX = (int)((sin(now / 250.0) + 1.0) * 14.0);
    display.fillRect(19 + scanX, 25, 8, 12, SSD1306_WHITE);
    display.fillRect(75 + scanX, 25, 8, 12, SSD1306_WHITE);
  } else if (currentMood == MOOD_HAPPY_ARC) {
    int centers[2] = { 36, 92 };
    for (int i = 0; i < 2; i++) {
      int cx = centers[i];
      for (int k = 0; k < 3; k++) {
        display.drawLine(cx - 14, 36 + k, cx, 22 + k, SSD1306_WHITE);
        display.drawLine(cx, 22 + k, cx + 14, 36 + k, SSD1306_WHITE);
      }
    }
  } else if (currentMood == MOOD_CAT_EYES) {
    display.fillTriangle(16, 14, 24, 2, 34, 14, SSD1306_WHITE);
    display.fillTriangle(112, 14, 104, 2, 94, 14, SSD1306_WHITE);
    int centers[2] = { 36, 92 };
    for (int i = 0; i < 2; i++) {
      display.fillCircle(centers[i], 32, 16, SSD1306_WHITE);
      display.fillRoundRect(centers[i] - 3 + (int)(leftEye.pupilX * 0.6), 20, 6, 24, 3, SSD1306_BLACK);
    }
    display.drawLine(4, 34, 15, 36, SSD1306_WHITE); display.drawLine(4, 41, 15, 40, SSD1306_WHITE);
    display.drawLine(123, 34, 113, 36, SSD1306_WHITE); display.drawLine(123, 41, 113, 40, SSD1306_WHITE);
  } else if (currentMood == MOOD_FLOWER_EYES) {
    float angOffset = now / 600.0;
    int centers[2] = { 36, 92 };
    for (int i = 0; i < 2; i++) {
      for (int p = 0; p < 6; p++) {
        float a = angOffset + p * 1.0472;
        int px = centers[i] + (int)(cos(a) * 11.0);
        int py = 32 + (int)(sin(a) * 11.0);
        display.fillCircle(px, py, 5, SSD1306_WHITE);
      }
      display.fillCircle(centers[i], 32, 6, SSD1306_BLACK);
      display.fillCircle(centers[i], 32, 3, SSD1306_WHITE);
    }
  } else if (currentMood == MOOD_SPARKLE_GIRLY) {
    int pulse = (int)(sin(now / 180.0) * 3.0);
    int centers[2] = { 36, 92 };
    for (int i = 0; i < 2; i++) {
      int cx = centers[i];
      int rBig = 16 + pulse;
      display.fillTriangle(cx, 32 - rBig, cx - 5, 32, cx + 5, 32, SSD1306_WHITE);
      display.fillTriangle(cx, 32 + rBig, cx - 5, 32, cx + 5, 32, SSD1306_WHITE);
      display.fillTriangle(cx - rBig, 32, cx, 27, cx, 37, SSD1306_WHITE);
      display.fillTriangle(cx + rBig, 32, cx, 27, cx, 37, SSD1306_WHITE);
      display.fillCircle(cx + 13, 18, 2, SSD1306_WHITE);
    }
  } else if (currentMood == MOOD_CYCLOPS) {
    rightEye.w = rightEye.targetW = 0;
    drawUltraProEye(leftEye, true);
  } else {
    drawUltraProEye(leftEye, true);
    drawUltraProEye(rightEye, false);
    if (currentMood == MOOD_BOW_KAWAII || currentMood == MOOD_PRINCESS) {
      display.drawLine(14, 55, 19, 51, SSD1306_WHITE); display.drawLine(19, 55, 24, 51, SSD1306_WHITE);
      display.drawLine(104, 55, 109, 51, SSD1306_WHITE); display.drawLine(109, 55, 114, 51, SSD1306_WHITE);
    }
  }

  if (now < charBannerUntil) {
    display.fillRect(0, 52, 128, 12, SSD1306_BLACK);
    display.drawRect(0, 52, 128, 12, SSD1306_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
    u8g2_for_adafruit_gfx.setCursor(6, 61);
    if (robotCharacter == CHAR_JOKER)    u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВЕСЕЛЬЧАК");
    if (robotCharacter == CHAR_GRUMPY)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВОРЧУН");
    if (robotCharacter == CHAR_SLEEPY)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: СОНЯ");
    if (robotCharacter == CHAR_CYBORG)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: КИБОРГ");
    if (robotCharacter == CHAR_ROMANTIC) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: РОМАНТИК");
    if (robotCharacter == CHAR_CRAZY)    u8g2_for_adafruit_gfx.print("ХАРАКТЕР: БЕЗУМЕЦ");
  }
}

void drawClock() {
  struct tm t;
  if (!getFastLocalTime(&t)) {
    display.setFont(NULL); display.setCursor(22, 28);
    display.print(isOfflineMode ? "Offline (No NTP)" : "Syncing...");
    return;
  }
  display.setTextColor(SSD1306_WHITE);
  display.setFont(&FreeSansBold18pt7b);
  char timeStr[6]; sprintf(timeStr, "%02d:%02d", t.tm_hour, t.tm_min);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(timeStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 31); display.print(timeStr);

  display.setFont(&FreeSans9pt7b);
  char dateStr[20]; strftime(dateStr, 20, "%a, %b %d", &t);
  display.getTextBounds(dateStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 49); display.print(dateStr);

  display.setFont(NULL);
  display.setCursor(26, 56); display.print("[Tap: World & IP]");
}

void drawWorldClock() {
  time_t now = time(nullptr);
  struct tm mskTm, tokTm;
  setenv("TZ", "MSK-3", 1); tzset(); localtime_r(&now, &mskTm);
  setenv("TZ", "JST-9", 1); tzset(); localtime_r(&now, &tokTm);
  setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1); tzset();

  display.fillRect(0, 0, 128, 14, SSD1306_WHITE);
  display.setFont(NULL); display.setTextColor(SSD1306_BLACK);
  display.setCursor(16, 3); display.print("WORLD & NETWORK");
  display.setTextColor(SSD1306_WHITE);
  display.drawLine(64, 16, 64, 48, SSD1306_WHITE);

  display.setCursor(14, 18); display.print("MOSCOW");
  display.setFont(&FreeSansBold9pt7b);
  char mStr[10]; sprintf(mStr, "%02d:%02d", mskTm.tm_hour, mskTm.tm_min);
  display.setCursor(5, 40); display.print(mStr);

  display.setFont(NULL); display.setCursor(80, 18); display.print("TOKYO");
  display.setFont(&FreeSansBold9pt7b);
  char tStr[10]; sprintf(tStr, "%02d:%02d", tokTm.tm_hour, tokTm.tm_min);
  display.setCursor(69, 40); display.print(tStr);

  display.drawLine(0, 48, 128, 48, SSD1306_WHITE);
  display.setFont(NULL); display.setCursor(2, 53);
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    display.print("Mode: Offline (No WiFi)");
  } else {
    display.print(WiFi.localIP().toString());
    display.print(" ");
    display.print(WiFi.RSSI());
    display.print("dB");
  }
}

// =========================================================================
// БЛОК 11: ЭКРАН 2 (ТЕКУЩАЯ ПОГОДА + ПРОГНОЗ НА 3 ДНЯ ПО ТАПУ)
// =========================================================================
void drawWeatherCard() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    display.setFont(NULL); display.setCursor(16, 28);
    display.print("Weather: Offline");
    return;
  }
  display.drawBitmap(96, 0, getBigIcon(weatherMain), 32, 32, SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
  String c = city;
  while (c.length() > 1 && u8g2_for_adafruit_gfx.getUTF8Width(c.c_str()) > 92) {
    c.remove(c.length() - 1);
  }
  u8g2_for_adafruit_gfx.setCursor(0, 12);
  u8g2_for_adafruit_gfx.print(c);

  display.setFont(&FreeSansBold18pt7b);
  int tempInt = (int)round(temperature);
  display.setCursor(0, 48); display.print(tempInt);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(String(tempInt).c_str(), 0, 48, &x1, &y1, &w, &h);
  display.fillCircle(x1 + w + 5, 26, 4, SSD1306_WHITE);

  display.setFont(NULL);
  display.drawBitmap(88, 32, bmp_tiny_drop, 8, 8, SSD1306_WHITE);
  display.setCursor(100, 32); display.print(humidity); display.print("%");
  display.setCursor(88, 45); display.print("~"); display.print((int)round(feelsLike));
  display.drawLine(0, 52, 128, 52, SSD1306_WHITE);
  display.setCursor(0, 55); display.print(weatherDesc);
  display.setCursor(82, 55); display.print("[Tap:3d]");
}

void drawForecastPage() {
  display.fillRect(0, 0, 128, 16, SSD1306_WHITE);
  display.setFont(NULL); display.setTextColor(SSD1306_BLACK);
  display.setCursor(12, 4); display.print("3-DAY (Tap:Now)");
  display.setTextColor(SSD1306_WHITE);
  display.drawLine(42, 16, 42, 64, SSD1306_WHITE);
  display.drawLine(85, 16, 85, 64, SSD1306_WHITE);
  for (int i = 0; i < 3; i++) {
    int centerX = i * 43 + 21;
    display.setFont(NULL);
    String d = fcast[i].dayName.isEmpty() ? "Wait" : fcast[i].dayName;
    display.setCursor(centerX - (d.length() * 3), 20); display.print(d);
    display.drawBitmap(centerX - 8, 28, getMiniIcon(fcast[i].iconType), 16, 16, SSD1306_WHITE);
    display.setFont(&FreeSansBold9pt7b);
    int16_t x1, y1; uint16_t w, h;
    display.getTextBounds(String(fcast[i].temp).c_str(), 0, 0, &x1, &y1, &w, &h);
    display.setCursor(centerX - (w / 2) - 2, 60); display.print(fcast[i].temp);
    display.fillCircle(centerX + (w / 2) + 1, 52, 2, SSD1306_WHITE);
  }
}



// =========================================================================
// БЛОК 12А: ЭКРАН 3 — ШУТКА И ОТВЕТ ИИ БЕГУЩЕЙ СТРОКОЙ (АВТОВЫХОД 1.5 МИН)
// =========================================================================
int aiScrollX = 128;
int cachedScrollWidth = 120;
String lastScrolledText = "";
unsigned long lastScrollTick = 0;

void drawAiThoughtPage() {
  unsigned long now = millis();
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);

  if (aiThought != lastScrolledText) {
    lastScrolledText = aiThought;
    aiScrollX = 128;
    cachedScrollWidth = u8g2_for_adafruit_gfx.getUTF8Width(lastScrolledText.c_str());
    if (cachedScrollWidth < 40) cachedScrollWidth = lastScrolledText.length() * 6;
  }

  display.drawRoundRect(0, 0, 128, 64, 4, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setCursor(6, 12);
  u8g2_for_adafruit_gfx.print(isOfflineMode ? "ШУТКА ОТ ПИКСЕЛЯ:" : "ОТВЕТ / ШУТКА ИИ:");
  display.drawLine(4, 15, 123, 15, SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setCursor(aiScrollX, 38);
  u8g2_for_adafruit_gfx.print(lastScrolledText);

  display.fillRect(0, 20, 4, 26, SSD1306_BLACK);
  display.fillRect(124, 20, 4, 26, SSD1306_BLACK);
  display.drawFastVLine(0, 20, 26, SSD1306_WHITE);
  display.drawFastVLine(127, 20, 26, SSD1306_WHITE);

  if (now - lastScrollTick > 25) {
    lastScrollTick = now;
    aiScrollX -= 3;
    if (aiScrollX < -cachedScrollWidth - 15) aiScrollX = 128;
  }

  display.drawLine(4, 49, 123, 49, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setCursor(16, 60);
  u8g2_for_adafruit_gfx.print("Тап: новая шутка");
}

// =========================================================================
// БЛОК 12Б: ЭКРАН 4 — ПИКСЕЛЬ-АРТ И СМАЙЛЫ (32x16, АВТОВЫХОД 1.5 МИН)
// =========================================================================
void drawAiCatPage() {
  if (!hasAiCat) {
    fetchAiCatArt();
    lastUserInteraction = millis();
  }
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
  int w = u8g2_for_adafruit_gfx.getUTF8Width(artStatus.c_str());
  u8g2_for_adafruit_gfx.setCursor((128 - w) / 2, 10);
  u8g2_for_adafruit_gfx.print(artStatus);

  int scale = 3;
  int startX = (128 - 32 * scale) / 2;
  int startY = 14;
  display.drawRect(startX - 2, startY - 2, 32 * scale + 4, 16 * scale + 4, SSD1306_WHITE);

  for (int y = 0; y < 16; y++) {
    for (int x = 0; x < 32; x++) {
      if (aiCatGrid[y][x]) {
        display.fillRect(startX + x * scale, startY + y * scale, scale, scale, SSD1306_WHITE);
      }
    }
  }
}

// =========================================================================
// БЛОК 12В: ЭКРАН 5 — МИНИ-ИГРА «КАМЕНЬ-НОЖНИЦЫ-БУМАГА»
// =========================================================================
void startRpsGame() {
  currentPage = 5;
  rpsSpinning = true;
  rpsSpinStart = millis();
  rpsChoice = random(0, 3);
  lastUserInteraction = millis();
}

void drawRpsPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 14, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_BLACK);
  u8g2_for_adafruit_gfx.setCursor(18, 11);
  u8g2_for_adafruit_gfx.print("КАМЕНЬ-НОЖНИЦЫ");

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
  const unsigned char* bmp = (displayItem == 1) ? bmp_scissors : (displayItem == 2 ? bmp_paper : bmp_rock);
  String label = (displayItem == 1) ? "НОЖНИЦЫ" : (displayItem == 2 ? "БУМАГА" : "КАМЕНЬ");
  display.drawBitmap(52, 18, bmp, 24, 24, SSD1306_WHITE);

  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setCursor(40, 52);
  u8g2_for_adafruit_gfx.print(rpsSpinning ? "Думаю..." : label);
  u8g2_for_adafruit_gfx.setCursor(14, 63);
  u8g2_for_adafruit_gfx.print("Тап: бросить ещё раз");
}
// =========================================================================
// БЛОК 12Г: ЭКРАН 7 — КАЛЕНДАРЬ ПРАЗДНИКОВ И ВЫХОДНЫХ РФ
// =========================================================================
int calMonthOffset = 0;

String getRuHolidayName(int d, int m) {
  if (m == 1 && d >= 1 && d <= 8) {
    if (d == 7) return "Рождество Христово";
    return "Новогодние каникулы";
  }
  if (m == 2 && d == 23) return "День защитника Отечества";
  if (m == 3 && d == 8)  return "Международный женский день";
  if (m == 5 && d == 1)  return "Праздник Весны и Труда";
  if (m == 5 && d == 9)  return "День Победы";
  if (m == 6 && d == 12) return "День России";
  if (m == 7 && d == 6)  return "День рождения Пикселя!";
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
  int curY = 2026, curM = 12, curD = 7;
  if (getFastLocalTime(&t)) {
    curY = t.tm_year + 1900;
    curM = t.tm_mon + 1;
    curD = t.tm_mday;
  }

  int totalMonths = (curY * 12 + (curM - 1)) + calMonthOffset;
  int viewY = totalMonths / 12;
  int viewM = (totalMonths % 12) + 1;

  const char* monthNames[] = {
    "ЯНВАРЬ", "ФЕВРАЛЬ", "МАРТ", "АПРЕЛЬ", "МАЙ", "ИЮНЬ",
    "ИЮЛЬ", "АВГУСТ", "СЕНТЯБРЬ", "ОКТЯБРЬ", "НОЯБРЬ", "ДЕКАБРЬ"
  };

  display.fillRect(0, 0, 128, 11, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_BLACK);
  u8g2_for_adafruit_gfx.setCursor(4, 9);
  u8g2_for_adafruit_gfx.print(monthNames[viewM - 1]);
  u8g2_for_adafruit_gfx.print(" ");
  u8g2_for_adafruit_gfx.print(viewY);

  display.setFont(NULL);
  display.setTextColor(SSD1306_WHITE);
  const char* wd[] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};
  for (int i = 0; i < 7; i++) {
    display.setCursor(3 + i * 18, 13);
    display.print(wd[i]);
  }

  int firstWd = getWeekdayMon0(viewY, viewM, 1);
  int daysCount = getDaysInMonth(viewY, viewM);
  String activeHoliday = "";

  if (calMonthOffset == 0) activeHoliday = getRuHolidayName(curD, curM);
  if (activeHoliday.isEmpty()) {
    for (int d = 1; d <= daysCount; d++) {
      String h = getRuHolidayName(d, viewM);
      if (!h.isEmpty()) { activeHoliday = String(d) + "." + String(viewM) + " " + h; break; }
    }
  }

  int row = 0, col = firstWd;
  for (int d = 1; d <= daysCount; d++) {
    int x = 2 + col * 18;
    int y = 22 + row * 7;
    bool isToday = (calMonthOffset == 0 && d == curD);
    bool isWeekend = (col >= 5);
    bool isHoliday = !getRuHolidayName(d, viewM).isEmpty();

    if (isToday) {
      display.fillRect(x - 1, y - 1, 14, 8, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    } else {
      display.setTextColor(SSD1306_WHITE);
    }

    display.setCursor(x + (d < 10 ? 3 : 0), y);
    display.print(d);

    if (!isToday && isWeekend) display.drawFastHLine(x + 1, y + 7, 10, SSD1306_WHITE);
    if (!isToday && isHoliday) display.fillRect(x + 12, y, 2, 2, SSD1306_WHITE);

    col++;
    if (col > 6) { col = 0; row++; }
  }

  display.setTextColor(SSD1306_WHITE);
  display.drawFastHLine(0, 54, 128, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setCursor(2, 63);
  if (!activeHoliday.isEmpty()) u8g2_for_adafruit_gfx.print(activeHoliday);
  else u8g2_for_adafruit_gfx.print("Вых: Сб/Вс (Тап: след.)");
}

// =========================================================================
// БЛОК 12Д: ЭКРАН 8 — ОТДЕЛЬНЫЙ ЭКРАН ДЛЯ КУБИКОВ (D6, D12, D20)
// =========================================================================
int diceTypeMode = 0; // 0 = D6 (1-6), 1 = D12 (1-12), 2 = D20 (1-20)
int diceVal = 6;
bool diceSpinning = false;
unsigned long diceSpinStart = 0;

void rollDice(bool cycleNextType) {
  currentPage = 8;
  if (cycleNextType) diceTypeMode = (diceTypeMode + 1) % 3;
  diceSpinning = true;
  diceSpinStart = millis();
  if (diceTypeMode == 0) diceVal = random(1, 7);
  else if (diceTypeMode == 1) diceVal = random(1, 13);
  else diceVal = random(1, 21);
  lastUserInteraction = millis();
}

void drawDiceDots(int cx, int cy, int val) {
  display.drawRoundRect(cx - 16, cy - 16, 32, 32, 5, SSD1306_WHITE);
  display.drawRoundRect(cx - 15, cy - 15, 30, 30, 4, SSD1306_WHITE);
  int r = 3;
  if (val == 1 || val == 3 || val == 5) display.fillCircle(cx, cy, r, SSD1306_WHITE);
  if (val >= 2) {
    display.fillCircle(cx - 8, cy - 8, r, SSD1306_WHITE);
    display.fillCircle(cx + 8, cy + 8, r, SSD1306_WHITE);
  }
  if (val >= 4) {
    display.fillCircle(cx + 8, cy - 8, r, SSD1306_WHITE);
    display.fillCircle(cx - 8, cy + 8, r, SSD1306_WHITE);
  }
  if (val == 6) {
    display.fillCircle(cx - 8, cy, r, SSD1306_WHITE);
    display.fillCircle(cx + 8, cy, r, SSD1306_WHITE);
  }
}

void drawDicePage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 13, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_BLACK);
  u8g2_for_adafruit_gfx.setCursor(16, 10);

  if (diceTypeMode == 0) u8g2_for_adafruit_gfx.print("КУБИК D6 (1-6)");
  else if (diceTypeMode == 1) u8g2_for_adafruit_gfx.print("КУБИК D12 (1-12)");
  else u8g2_for_adafruit_gfx.print("КУБИК D20 (1-20)");

  int showVal = diceVal;
  if (diceSpinning) {
    unsigned long el = now - diceSpinStart;
    if (el < 850) {
      if (diceTypeMode == 0) showVal = ((el / 85) % 6) + 1;
      else if (diceTypeMode == 1) showVal = ((el / 70) % 12) + 1;
      else showVal = ((el / 60) % 20) + 1;
      static int prevDiceTick = -1;
      if (showVal != prevDiceTick) { prevDiceTick = showVal; playNote(500 + (showVal % 6) * 140, 20); }
    } else {
      diceSpinning = false;
      playHappySound();
    }
  }

  display.setTextColor(SSD1306_WHITE);
  if (diceTypeMode == 0) {
    drawDiceDots(64, 33, showVal);
  } else {
    display.drawRoundRect(42, 16, 44, 34, 8, SSD1306_WHITE);
    display.setFont(&FreeSansBold18pt7b);
    String s = String(showVal);
    int16_t x1, y1; uint16_t w, h;
    display.getTextBounds(s.c_str(), 0, 0, &x1, &y1, &w, &h);
    display.setCursor(64 - w / 2, 43);
    display.print(s);
  }

  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setCursor(4, 62);
  u8g2_for_adafruit_gfx.print("Тап: бросить | 2x: D6/20");
}

// =========================================================================
// БЛОК 12Е: ЭКРАН 9 — ОТДЕЛЬНЫЙ ЭКРАН ДЛЯ МОНЕТКИ (ОРЁЛ / РЕШКА)
// =========================================================================
int coinVal = 0;
bool coinSpinning = false;
unsigned long coinSpinStart = 0;

void flipCoin() {
  currentPage = 9;
  coinSpinning = true;
  coinSpinStart = millis();
  coinVal = random(0, 2);
  lastUserInteraction = millis();
}

void drawCoinPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 13, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_BLACK);
  u8g2_for_adafruit_gfx.setCursor(10, 10);
  u8g2_for_adafruit_gfx.print("МОНЕТКА (ОРЁЛ/РЕШКА)");

  int showCoin = coinVal;
  if (coinSpinning) {
    unsigned long el = now - coinSpinStart;
    if (el < 850) {
      showCoin = (el / 85) % 2;
      static int prevCoinTick = -1;
      if (showCoin != prevCoinTick) { prevCoinTick = showCoin; playNote(650 + showCoin * 250, 20); }
    } else {
      coinSpinning = false;
      playHappySound();
    }
  }

  int rx = coinSpinning ? (4 + abs((int)(sin(now / 60.0) * 14))) : 18;
  display.drawCircle(64, 33, 17, SSD1306_WHITE);
  display.drawRoundRect(64 - rx, 17, rx * 2, 32, rx, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setCursor(49, 37);
  u8g2_for_adafruit_gfx.print(showCoin == 0 ? "ОРЁЛ" : "РЕШКА");

  u8g2_for_adafruit_gfx.setCursor(14, 62);
  u8g2_for_adafruit_gfx.print("Тап: подбросить монету");
}
// =========================================================================
// БЛОК 12Ж: ЭКРАН 10 — АВТОИНФОРМЕР КУРСОВ ВАЛЮТ (ЦБ РФ + COINGECKO)
// =========================================================================
float rateUsdRub = 0.0;
float rateEurRub = 0.0;
float rateBtcUsd = 0.0;
unsigned long lastRatesUpdate = 0;

float extractJsonFloat(const String& src, const String& key) {
  int kPos = src.indexOf(key);
  if (kPos < 0) return 0.0;
  int colonPos = src.indexOf(':', kPos + key.length());
  if (colonPos < 0) return 0.0;
  int start = colonPos + 1;
  while (start < (int)src.length() && (src[start] == ' ' || src[start] == '"' || src[start] == '\n' || src[start] == '\r')) start++;
  int end = start;
  while (end < (int)src.length() && (isdigit(src[end]) || src[end] == '.')) end++;
  if (end <= start) return 0.0;
  return src.substring(start, end).toFloat();
}

String fastHttpsGet(const String& url, int timeoutMs = 10000) {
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
    http.addHeader("User-Agent", "curl/8.0");
    http.addHeader("Accept", "*/*");
    int code = http.GET();
    if (code == 200) payload = http.getString();
    http.end();
  }
  client.stop();
  return payload;
}

void fetchCurrencyRates() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) return;
  String dot = ".";

  String cbrPayload = fastHttpsGet("https://www" + dot + "cbr-xml-daily" + dot + "ru/latest" + dot + "js", 10000);
  if (cbrPayload.length() > 20) {
    float invUsd = extractJsonFloat(cbrPayload, "\"USD\"");
    float invEur = extractJsonFloat(cbrPayload, "\"EUR\"");
    if (invUsd > 0.0001) rateUsdRub = 1.0 / invUsd;
    if (invEur > 0.0001) rateEurRub = 1.0 / invEur;
  }

  if (rateUsdRub <= 1.0) {
    String erPayload = fastHttpsGet("https://open" + dot + "er-api" + dot + "com/v6/latest/USD", 10000);
    float rub = extractJsonFloat(erPayload, "\"RUB\"");
    float eur = extractJsonFloat(erPayload, "\"EUR\"");
    if (rub > 1.0) {
      rateUsdRub = rub;
      if (eur > 0.01) rateEurRub = rub / eur;
    }
  }

  delay(40);

  String cgPayload = fastHttpsGet("https://api" + dot + "coingecko" + dot + "com/api/v3/simple/price?ids=bitcoin&vs_currencies=usd", 10000);
  float btc = extractJsonFloat(cgPayload, "\"usd\"");
  if (btc > 100.0) {
    rateBtcUsd = btc;
  } else {
    String cbPayload = fastHttpsGet("https://api" + dot + "coinbase" + dot + "com/v2/prices/BTC-USD/spot", 10000);
    float btcCb = extractJsonFloat(cbPayload, "\"amount\"");
    if (btcCb > 100.0) rateBtcUsd = btcCb;
  }

  lastRatesUpdate = millis();
}

void drawAutoInformerPage() {
  unsigned long now = millis();
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED && (rateUsdRub == 0.0 || now - lastRatesUpdate > 1800000UL)) {
    display.fillRect(0, 0, 128, 13, SSD1306_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_BLACK);
    u8g2_for_adafruit_gfx.setCursor(16, 10);
    u8g2_for_adafruit_gfx.print("ОБНОВЛЯЮ КУРСЫ...");
    display.display();

    fetchCurrencyRates();
    if (rateUsdRub == 0.0 && rateBtcUsd == 0.0) rateUsdRub = -1.0;
    lastUserInteraction = millis();
  }

  display.fillRect(0, 0, 128, 13, SSD1306_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_BLACK);
  u8g2_for_adafruit_gfx.setCursor(18, 10);
  u8g2_for_adafruit_gfx.print("КУРСЫ ВАЛЮТ");

  u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setCursor(10, 36);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
  } else {
    u8g2_for_adafruit_gfx.setCursor(4, 26);
    u8g2_for_adafruit_gfx.print("$ USD: ");
    u8g2_for_adafruit_gfx.print(rateUsdRub > 0 ? String(rateUsdRub, 2) + " ₽" : "Нет данных");

    u8g2_for_adafruit_gfx.setCursor(4, 40);
    u8g2_for_adafruit_gfx.print("€ EUR: ");
    u8g2_for_adafruit_gfx.print(rateEurRub > 0 ? String(rateEurRub, 2) + " ₽" : "Нет данных");

    u8g2_for_adafruit_gfx.setCursor(4, 54);
    u8g2_for_adafruit_gfx.print("₿ BTC: ");
    u8g2_for_adafruit_gfx.print(rateBtcUsd > 0 ? String((long)round(rateBtcUsd)) + " $" : "Нет данных");
  }

  display.drawFastHLine(0, 56, 128, SSD1306_WHITE);
  display.setFont(NULL);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(16, 57);
  display.print("[Tap: Refresh]");
}

// =========================================================================
// БЛОК 13: СКРИНСЕЙВЕРЫ (7 ОСНОВНЫХ + ПРАЗДНИЧНЫЕ В СВОИ ДАТЫ)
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
  static unsigned long lastSaverFrame = 0;
  if (now - lastSaverFrame < 40) return;
  lastSaverFrame = now;
  yield();

  display.clearDisplay();
  int holidayCode = getHolidayScreenCode();
  int totalSavers = (holidayCode > 0) ? 8 : 7;

  if (screensaverType >= totalSavers || screensaverType < 0) screensaverType = 0;
  if (now - lastScreensaverSwitch > 20000UL) {
    lastScreensaverSwitch = now;
    screensaverType = (screensaverType + 1) % totalSavers;
  }

  if (screensaverType == 0) {
    // 1. АКВАРИУМ (Рыбки и пузырьки)
    static float fx[3] = {15, 95, 50};
    static float fy[3] = {18, 36, 50};
    static float fvx[3] = {0.9, -1.1, 0.7};
    static float bubY[5] = {60, 45, 30, 15, 52};
    static int bubX[5] = {20, 48, 76, 102, 64};

    for (int b = 0; b < 5; b++) {
      bubY[b] -= 0.8;
      if (bubY[b] < 2) { bubY[b] = 62; bubX[b] = random(10, 118); }
      int bx = bubX[b] + (int)(sin(now / 300.0 + b) * 2.0);
      display.drawCircle(constrain(bx, 2, 125), (int)bubY[b], (b % 2) + 1, SSD1306_WHITE);
    }

    for (int f = 0; f < 3; f++) {
      fx[f] += fvx[f];
      if (fx[f] > 116) { fx[f] = 116; fvx[f] = -abs(fvx[f]); }
      if (fx[f] < 12)  { fx[f] = 12;  fvx[f] = abs(fvx[f]); }
      int x = (int)fx[f];
      int y = (int)fy[f] + (int)(sin(now / 350.0 + f * 2) * 2.0);
      int dir = (fvx[f] > 0) ? 1 : -1;

      display.fillEllipse(x, y, 7, 4, SSD1306_WHITE);
      display.fillTriangle(x - 6 * dir, y, x - 11 * dir, y - 4, x - 11 * dir, y + 4, SSD1306_WHITE);
      display.drawPixel(x + 3 * dir, y - 1, SSD1306_BLACK);
    }
  } else if (screensaverType == 1) {
    // 2. ПУЛЬСИРУЮЩЕЕ СЕРДЦЕ И КАРДИОГРАММА
    int beat = ((now % 900) < 160) ? 3 : 0;
    int cx = 30, cy = 30;
    display.fillCircle(cx - 7, cy - 3, 8 + beat, SSD1306_WHITE);
    display.fillCircle(cx + 7, cy - 3, 8 + beat, SSD1306_WHITE);
    display.fillTriangle(cx - 15 - beat, cy, cx + 15 + beat, cy, cx, cy + 16 + beat, SSD1306_WHITE);

    int scanX = (now / 18) % 66;
    display.drawLine(58, 34, 124, 34, SSD1306_WHITE);
    int px = 58 + scanX;
    display.fillRect(px - 2, 16, 8, 36, SSD1306_BLACK);
    if (scanX > 20 && scanX < 36) {
      display.drawLine(px - 3, 34, px, 20, SSD1306_WHITE);
      display.drawLine(px, 20, px + 3, 46, SSD1306_WHITE);
      display.drawLine(px + 3, 46, px + 6, 34, SSD1306_WHITE);
    } else {
      display.drawLine(px - 3, 34, px + 5, 34, SSD1306_WHITE);
    }
  } else if (screensaverType == 2) {
    // 3. ПЛАВАЮЩИЕ АНАЛОГОВЫЕ ЧАСЫ СО СТРЕЛКАМИ
    static float cx = 64, cy = 32, vx = 0.45, vy = 0.35;
    cx += vx; cy += vy;
    if (cx <= 26 || cx >= 102) vx = -vx;
    if (cy <= 26 || cy >= 38)  vy = -vy;
    int ix = (int)cx, iy = (int)cy;

    display.drawCircle(ix, iy, 23, SSD1306_WHITE);
    for (int a = 0; a < 12; a++) {
      float ang = a * 0.5236;
      display.drawPixel(ix + (int)(cos(ang) * 19), iy + (int)(sin(ang) * 19), SSD1306_WHITE);
    }

    struct tm t;
    float hAng = -1.5708, mAng = 0.0;
    if (getFastLocalTime(&t)) {
      mAng = (t.tm_min * 6.0 - 90.0) * 0.017453;
      hAng = (((t.tm_hour % 12) + t.tm_min / 60.0) * 30.0 - 90.0) * 0.017453;
    } else {
      mAng = (now / 1000.0);
      hAng = (now / 12000.0);
    }
    display.drawLine(ix, iy, ix + (int)(cos(hAng) * 11), iy + (int)(sin(hAng) * 11), SSD1306_WHITE);
    display.drawLine(ix, iy, ix + (int)(cos(mAng) * 17), iy + (int)(sin(mAng) * 17), SSD1306_WHITE);
    display.fillCircle(ix, iy, 2, SSD1306_WHITE);
  } else if (screensaverType == 3) {
    // 4. БЕГУЩИЙ РОБОТ-ДИНОЗАВРИК (CHROME DINO)
    static int cactusX = 128;
    cactusX -= 3;
    if (cactusX < -10) cactusX = 128 + random(10, 40);

    int jumpY = 0;
    if (cactusX > 12 && cactusX < 52) {
      float tJump = (cactusX - 12) / 40.0;
      jumpY = (int)(sin(tJump * 3.14159) * 20.0);
    }

    display.drawFastHLine(0, 54, 128, SSD1306_WHITE);
    int dx = 22, dy = 40 - jumpY;
    display.fillRoundRect(dx, dy, 10, 12, 2, SSD1306_WHITE);
    display.fillRect(dx + 5, dy - 5, 8, 6, SSD1306_WHITE);
    display.drawPixel(dx + 10, dy - 3, SSD1306_BLACK);
    if (jumpY == 0 && ((now / 120) % 2 == 0)) {
      display.drawLine(dx + 2, dy + 12, dx + 2, dy + 14, SSD1306_WHITE);
    } else {
      display.drawLine(dx + 7, dy + 12, dx + 7, dy + 14, SSD1306_WHITE);
    }

    display.fillRect(cactusX, 42, 4, 12, SSD1306_WHITE);
    display.drawLine(cactusX - 2, 46, cactusX, 46, SSD1306_WHITE);
    display.drawLine(cactusX + 4, 45, cactusX + 6, 45, SSD1306_WHITE);
  } else if (screensaverType == 4) {
    // 5. ДОЖДЬ С МОЛНИЯМИ
    static int rx[24], ry[24];
    static bool rainInit = false;
    if (!rainInit) {
      for (int i = 0; i < 24; i++) { rx[i] = random(0, 128); ry[i] = random(-64, 64); }
      rainInit = true;
    }
    for (int i = 0; i < 24; i++) {
      ry[i] += 5; rx[i] -= 1;
      if (ry[i] > 64) { ry[i] = random(-15, 0); rx[i] = random(0, 128); }
      if (rx[i] < 0) rx[i] += 128;
      display.drawLine(rx[i], ry[i], rx[i] - 2, ry[i] + 5, SSD1306_WHITE);
    }
    if ((now % 3500) < 130) {
      int lx = 64 + (int)(sin(now / 100.0) * 30);
      display.drawLine(lx, 0, lx - 8, 24, SSD1306_WHITE);
      display.drawLine(lx - 8, 24, lx + 4, 28, SSD1306_WHITE);
      display.drawLine(lx + 4, 28, lx - 6, 56, SSD1306_WHITE);
    }
  } else if (screensaverType == 5) {
    // 6. КОСМОЛЁТ С ЛАЗЕРОМ И МЕТЕОРИТАМИ
    static int metX[4] = {120, 150, 180, 210};
    static int metY[4] = {14, 46, 26, 52};
    static int laserX = -20, laserY = 32;

    int shipY = 32 + (int)(sin(now / 420.0) * 20.0);
    display.fillTriangle(8, shipY - 6, 8, shipY + 6, 22, shipY, SSD1306_WHITE);
    display.drawLine(3, shipY - 2, 7, shipY - 2, SSD1306_WHITE);
    display.drawLine(3, shipY + 2, 7, shipY + 2, SSD1306_WHITE);

    if (laserX < 0 || laserX > 128) {
      laserX = 24;
      laserY = shipY;
    } else {
      laserX += 8;
      display.drawFastHLine(laserX, laserY, 7, SSD1306_WHITE);
    }

    for (int m = 0; m < 4; m++) {
      metX[m] -= 3;
      if (metX[m] < -8 || (abs(laserX - metX[m]) < 8 && abs(laserY - metY[m]) < 7)) {
        if (abs(laserX - metX[m]) < 8 && abs(laserY - metY[m]) < 7) {
          display.drawCircle(metX[m], metY[m], 6, SSD1306_WHITE);
          laserX = -20;
        }
        metX[m] = 128 + random(10, 50);
        metY[m] = random(8, 56);
      }
      display.drawCircle(metX[m], metY[m], 4, SSD1306_WHITE);
    }
  } else if (screensaverType == 6) {
    // 7. ИГРАЮЩИЙ С КЛУБКОМ КОТЁНОК
    display.drawFastHLine(0, 56, 128, SSD1306_WHITE);
    int ballX = 82 + (int)(sin(now / 380.0) * 22.0);
    int ballY = 50 - abs((int)(cos(now / 190.0) * 8.0));
    display.drawCircle(ballX, ballY, 5, SSD1306_WHITE);
    display.drawLine(ballX - 3, ballY - 2, ballX + 3, ballY + 2, SSD1306_WHITE);
    display.drawLine(ballX - 18, 55, ballX - 4, ballY + 3, SSD1306_WHITE);

    int cx = 36, cy = 44;
    display.fillCircle(cx, cy + 4, 8, SSD1306_WHITE);
    display.fillCircle(cx + 6, cy - 5, 6, SSD1306_WHITE);
    display.fillTriangle(cx + 2, cy - 9, cx + 4, cy - 15, cx + 6, cy - 10, SSD1306_WHITE);
    display.fillTriangle(cx + 7, cy - 10, cx + 10, cy - 15, cx + 11, cy - 9, SSD1306_WHITE);
    display.drawPixel(cx + 8, cy - 6, SSD1306_BLACK);
    int tailY = cy + (int)(sin(now / 220.0) * 5.0);
    display.drawLine(cx - 7, cy + 5, cx - 15, tailY, SSD1306_WHITE);
    int pawX = cx + 12 + ((now / 250) % 2) * 4;
    display.drawLine(cx + 8, cy + 2, pawX, cy - 1, SSD1306_WHITE);
  } else {
    // Праздничная открытка (в праздничные дни)
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(SSD1306_WHITE);
    if (holidayCode == 1) { u8g2_for_adafruit_gfx.setCursor(28, 36); u8g2_for_adafruit_gfx.print("С НОВЫМ ГОДОМ!"); }
    else if (holidayCode == 5) { u8g2_for_adafruit_gfx.setCursor(26, 36); u8g2_for_adafruit_gfx.print("С РОЖДЕСТВОМ!"); }
    else if (holidayCode == 2) { u8g2_for_adafruit_gfx.setCursor(28, 36); u8g2_for_adafruit_gfx.print("С 23 ФЕВРАЛЯ!"); }
    else if (holidayCode == 3) {
      display.drawBitmap(14, 24, bmp_heart, 16, 16, SSD1306_WHITE);
      display.drawBitmap(98, 24, bmp_heart, 16, 16, SSD1306_WHITE);
      u8g2_for_adafruit_gfx.setCursor(36, 36); u8g2_for_adafruit_gfx.print("С 8 МАРТА!");
    }
    else if (holidayCode == 4) { u8g2_for_adafruit_gfx.setCursor(24, 36); u8g2_for_adafruit_gfx.print("С ДНЁМ ПОБЕДЫ!"); }
    else if (holidayCode == 6) { u8g2_for_adafruit_gfx.setCursor(24, 36); u8g2_for_adafruit_gfx.print("С ДНЁМ РОССИИ!"); }
    else if (holidayCode == 7) { u8g2_for_adafruit_gfx.setCursor(4, 36); u8g2_for_adafruit_gfx.print("С ДНЁМ РОЖДЕНИЯ, ПИКСЕЛЬ!"); }
  }
  display.display();
}

// =========================================================================
// БЛОК 14А: ВЕБ-ПРИЛОЖЕНИЕ PIXEL APP (ПРЯМЫЕ ССЫЛКИ + АВТООБНОВЛЕНИЕ ЧАТА)
// =========================================================================
void handleAppPage() {
  String html;
  html.reserve(8200);

  html += F("<!DOCTYPE html><html lang='ru'><head>"
            "<meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>"
            "<title>Pixel App</title><style>"
            "body{font-family:-apple-system,sans-serif;background:#0f172a;color:#f8fafc;margin:0;padding:14px;max-width:480px;margin:auto}"
            "h2{text-align:center;color:#38bdf8;margin:4px 0 12px}"
            ".card{background:#1e293b;border-radius:14px;padding:14px;margin-bottom:12px;box-shadow:0 4px 12px rgba(0,0,0,.3)}"
            ".title{font-size:11px;text-transform:uppercase;color:#94a3b8;margin-bottom:8px;letter-spacing:.5px}"
            ".grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}"
            ".grid3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}"
            ".grid4{display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:6px}"
            "a.btn,button{display:block;text-align:center;text-decoration:none;background:#334155;color:#fff;border:none;padding:12px 6px;border-radius:10px;font-size:13px;font-weight:600;cursor:pointer;box-sizing:border-box}"
            "a.btn:active,button:active{background:#0284c7;transform:scale(.97)}"
            ".accent{background:#0284c7 !important}.tama{background:#059669 !important}.mute{background:#b45309 !important}.danger{background:#be123c !important}"
            ".row{display:flex;gap:8px;margin-bottom:8px;align-items:center}"
            "input,select,textarea{flex:1;padding:12px;border-radius:10px;border:1px solid #475569;background:#0f172a;color:#fff;font-size:15px;width:100%;box-sizing:border-box;font-family:inherit}"
            "textarea{min-height:68px;resize:vertical;line-height:1.4}"
            ".send-btn{width:100%;padding:13px;font-size:15px;margin-top:8px}"
            "#reply{margin-top:10px;padding:12px;border-radius:10px;background:#0f172a;border:1px solid #334155;font-size:15px;line-height:1.45;color:#e0f2fe;min-height:50px;word-wrap:break-word}"
            ".err-txt{margin-top:6px;font-size:12px;color:#fbbf24}"
            ".st-txt{margin-top:6px;font-size:13px;color:#38bdf8}"
            "</style></head><body><h2>Pixel App</h2>"
            "<div class='card'><div class='title'>Чат с Пикселем</div>"
            "<form action='/chat' method='GET'>"
            "<textarea name='text' placeholder='Напишите вопрос для Пикселя...'></textarea>"
            "<button type='submit' class='accent send-btn'>Отправить сообщение</button></form>"
            "<div id='reply'>");
  html += htmlEscape(aiThought);
  html += F("</div>");
  if (!lastAiError.isEmpty()) {
    html += "<div class='err-txt'>Статус ИИ: " + htmlEscape(lastAiError) + "</div>";
  }
  html += F("</div>"
            "<div class='card'><div class='title'>Тамагочи-Растение</div><div class='grid3'>"
            "<a class='btn tama' href='/cmd?water=1'>Полить</a>"
            "<a class='btn tama' href='/cmd?sun=1'>Солнышко</a>"
            "<a class='btn tama' href='/cmd?fert=1'>Удобрить</a>"
            "</div></div>"
            "<div class='card'><div class='title'>Глаза, игры и громкость</div><div class='grid'>"
            "<a class='btn accent' href='/cmd?mood=1'>Следующие глаза</a>"
            "<a class='btn' href='/cmd?rps=1'>Камень-Ножницы</a>"
            "<a class='btn' href='/cmd?dice=1'>Бросить кубик</a>"
            "<a class='btn' href='/cmd?coin=1'>Подбросить монетку</a>"
            "<a class='btn' href='/cmd?sound=1'>Сыграть мелодию</a>"
            "<a class='btn' href='/cmd?bright=1'>Яркость экрана</a>"
            "</div><div style='margin-top:12px;padding-top:10px;border-top:1px solid #334155'>"
            "<div class='row' style='margin-bottom:6px'><span style='font-size:13px;color:#cbd5e1'>Громкость бипера:</span>"
            "<b style='margin-left:auto;color:#38bdf8;font-size:14px'>");
  html += (soundVolume == 0) ? "0% (Без звука)" : (String(soundVolume) + "%");
  html += F("</b></div><div class='grid4'>"
            "<a class='btn mute' href='/cmd?vol=0'>Выкл</a>"
            "<a class='btn mute' href='/cmd?vol=15'>Тихо</a>"
            "<a class='btn mute' href='/cmd?vol=50'>Средне</a>"
            "<a class='btn mute' href='/cmd?vol=100'>Макс</a>"
            "</div></div></div>");
  html += F("<div class='card'><div class='title'>Все 11 экранов и скринсейверы</div><div class='grid3'>"
            "<a class='btn' href='/cmd?page=0'>0. Глаза</a>"
            "<a class='btn' href='/cmd?page=1'>1. Часы</a>"
            "<a class='btn' href='/cmd?page=2'>2. Погода</a>"
            "<a class='btn accent' href='/cmd?joke=1'>3. Шутка ИИ</a>"
            "<a class='btn accent' href='/cmd?cat=1'>4. Арт / Смайл</a>"
            "<a class='btn' href='/cmd?rps=1'>5. Игра К-Н-Б</a>"
            "<a class='btn tama' href='/cmd?page=6'>6. Тамагочи</a>"
            "<a class='btn' href='/cmd?page=7'>7. Календарь</a>"
            "<a class='btn' href='/cmd?dice=1'>8. Кубики D6/20</a>"
            "<a class='btn' href='/cmd?coin=1'>9. Монетка</a>"
            "<a class='btn accent' href='/cmd?page=10'>10. Курсы валют</a>"
            "<a class='btn accent' href='/cmd?saver=1'>Скринсейвер</a>"
            "</div></div>"
            "<div class='card'><div class='title'>Характер Пикселя</div><div class='grid3'>"
            "<a class='btn' href='/cmd?char=0'>Весельчак</a>"
            "<a class='btn' href='/cmd?char=1'>Ворчун</a>"
            "<a class='btn' href='/cmd?char=2'>Соня</a>"
            "<a class='btn' href='/cmd?char=3'>Киборг</a>"
            "<a class='btn' href='/cmd?char=4'>Романтик</a>"
            "<a class='btn' href='/cmd?char=5'>Безумец</a>"
            "</div></div>"
            "<div class='card'><div class='title'>Город и часовой пояс</div>"
            "<form action='/savecity' method='GET'><div class='row'>"
            "<input name='city' placeholder='Город (на англ. или рус.)' value='");
  html += htmlEscape(city);
  html += F("'><input name='tz' style='max-width:110px' placeholder='TZ' value='");
  html += htmlEscape(tzString);
  html += F("'></div><button type='submit' class='tama' style='width:100%'>Применить город и обновить погоду</button></form></div>"
            "<div class='card'><div class='title'>Настройка ИИ и Wi-Fi</div>"
            "<form action='/savekey' method='GET'><div class='row'><select name='prov'>");
  html += "<option value='0'" + String(aiProvider == 0 ? " selected" : "") + ">Zhipu / Z.ai GLM-4.5-Flash</option>";
  html += "<option value='3'" + String(aiProvider == 3 ? " selected" : "") + ">GigaChat (Сбер)</option>";
  html += "<option value='1'" + String(aiProvider == 1 ? " selected" : "") + ">DeepSeek (deepseek-chat)</option>";
  html += "<option value='2'" + String(aiProvider == 2 ? " selected" : "") + ">Alibaba Qwen (qwen-turbo)</option>";
  html += F("</select></div><div class='row'><input name='key' type='password' placeholder='Вставьте API-ключ...' value='");
  html += htmlEscape(aiApiKey);
  html += F("'><button type='submit' class='tama' style='width:auto;padding:0 14px'>Сохранить</button></div></form>"
            "<div class='st-txt'>");
  html += aiApiKey.isEmpty() ? "Ключ не задан (офлайн-режим)" : "Ключ сохранён в памяти";
  html += F("</div><a class='btn danger' style='width:100%;margin-top:10px' href='/cmd?resetwifi=1'>Сбросить Wi-Fi и выбрать другую сеть</a></div>"
            "<script>setInterval(function(){var x=new XMLHttpRequest();x.open('GET','/status?t='+Date.now(),true);x.onload=function(){if(x.responseText&&x.responseText!=='BUSY'){document.getElementById('reply').innerText=x.responseText;}};x.send();},3000);</script>"
            "</body></html>");

  server.send(200, "text/html; charset=utf-8", html);
}

// =========================================================================
// БЛОК 14Б: ОБРАБОТЧИКИ КОМАНД ПУЛЬТА, ЧАТА, ГОРОДА И КЛЮЧА ИИ
// =========================================================================
bool pendingJokeRequest = false;

void handleSaveKey() {
  if (server.hasArg("prov")) aiProvider = server.arg("prov").toInt();
  if (server.hasArg("key")) {
    aiApiKey = server.arg("key");
    aiApiKey.trim();
  }
  prefs.begin("pixel", false);
  prefs.putString("ai_key", aiApiKey);
  prefs.putInt("ai_prov", aiProvider);
  prefs.end();

  gigaAccessToken = "";
  gigaTokenExpires = 0;
  lastPollinationsCall = 0;
  lastAiError = "";

  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "OK");
  playHappySound();
}

void handleSaveCity() {
  if (server.hasArg("city")) {
    String newCity = server.arg("city");
    newCity.trim();
    if (!newCity.isEmpty()) city = newCity;
  }
  if (server.hasArg("tz")) {
    String newTz = server.arg("tz");
    newTz.trim();
    if (!newTz.isEmpty()) tzString = newTz;
  }

  cachedCoordsCity = "";
  prefs.begin("pixel", false);
  prefs.putString("city", city);
  prefs.putString("tz", tzString);
  prefs.putString("latCity", "");
  prefs.end();

  setenv("TZ", tzString.c_str(), 1);
  tzset();
  getWeatherAndForecast();
  lastWeatherUpdate = millis();

  currentPage = 2;
  weatherSubPage = 0;
  autoScreensaverActive = false;
  lastUserInteraction = millis();

  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "OK");
  playHappySound();
}

void handleAppCmd() {
  unsigned long now = millis();
  lastUserInteraction = now;

  if (server.hasArg("resetwifi")) {
    prefs.begin("pixel", false);
    prefs.remove("ssid");
    prefs.remove("pass");
    prefs.putBool("offline", false);
    prefs.end();
    server.send(200, "text/html; charset=utf-8", "<html><body style='background:#0f172a;color:#fff;padding:40px;font-family:sans-serif;'><h2>Сброс Wi-Fi... Перезагрузка!</h2></body></html>");
    delay(400);
    ESP.restart();
    return;
  }

  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "OK");

  if (server.hasArg("saver")) {
    int totalSavers = (getHolidayScreenCode() > 0) ? 8 : 7;
    if (!autoScreensaverActive) {
      autoScreensaverActive = true;
      currentPage = 0;
      screensaverType = 0;
    } else {
      screensaverType = (screensaverType + 1) % totalSavers;
    }
    lastScreensaverSwitch = now;
    playTapSound();
    return;
  }

  if (autoScreensaverActive) {
    autoScreensaverActive = false;
  }

  if (server.hasArg("vol")) {
    soundVolume = constrain(server.arg("vol").toInt(), 0, 100);
    prefs.begin("pixel", false);
    prefs.putInt("vol", soundVolume);
    prefs.putBool("muted", soundVolume == 0);
    prefs.end();
    if (soundVolume > 0) playTapSound();
    return;
  }

  if (server.hasArg("page")) {
    int p = server.arg("page").toInt();
    if (p >= 0 && p < TOTAL_PAGES) {
      if (currentPage == 1 && p == 1) clockSubPage = (clockSubPage + 1) % 2;
      else if (currentPage == 2 && p == 2) weatherSubPage = (weatherSubPage + 1) % 2;
      else if (currentPage == 7 && p == 7) calMonthOffset = (calMonthOffset + 1) % 12;
      else if (currentPage == 8 && p == 8) rollDice(false);
      else if (currentPage == 9 && p == 9) flipCoin();
      else if (currentPage == 10 && p == 10) rateUsdRub = 0.0;
      else {
        currentPage = p;
        clockSubPage = 0;
        weatherSubPage = 0;
        calMonthOffset = 0;
        if (currentPage == 8) rollDice(false);
        else if (currentPage == 9) flipCoin();
      }
      lastUserInteraction = millis();
      playTapSound();
    }
  }
  if (server.hasArg("joke")) {
    pendingJokeRequest = true;
    currentPage = 3;
    aiThought = "Генерирую шутку...";
    playTapSound();
  }
  if (server.hasArg("cat")) {
    hasAiCat = false;
    currentPage = 4;
    playTapSound();
  }
  if (server.hasArg("dice")) {
    rollDice(currentPage == 8);
  }
  if (server.hasArg("coin")) {
    flipCoin();
  }
  if (server.hasArg("char")) {
    int c = server.arg("char").toInt();
    if (c >= 0 && c < TOTAL_CHARS) {
      robotCharacter = c;
      currentMood = pickMoodByCharacter();
      currentPage = 0;
      lastSaccade = 0;
      charBannerUntil = millis() + 2200;
      playCharacterMelody(robotCharacter);
    }
  }
  if (server.hasArg("mood")) {
    currentMood = getNextUniqueRandomMood();
    affectionLevel = min(100, affectionLevel + 10);
    saveAffection();
    currentPage = 0;
    lastSaccade = 0;
    lastRandomMood = millis();
    playHappySound();
  }
  if (server.hasArg("water")) { waterPlant(); currentPage = 6; }
  if (server.hasArg("sun"))   { sunPlant(); currentPage = 6; }
  if (server.hasArg("fert"))  { fertilizePlant(); currentPage = 6; }
  if (server.hasArg("rps"))   { startRpsGame(); }
  if (server.hasArg("sound")) { playRandomMelody(); }
  if (server.hasArg("bright")) {
    highBrightness = !highBrightness;
    display.ssd1306_command(0x81);
    display.ssd1306_command(highBrightness ? 255 : 20);
    display.display();
    playTapSound();
  }
}

void handleAppStatus() {
  if (pendingChatRequest || pendingJokeRequest) {
    server.send(200, "text/plain; charset=utf-8", "BUSY");
  } else {
    String webReply = lastAiError.isEmpty() ? aiThought : (aiThought + " [" + lastAiError + "]");
    server.send(200, "text/plain; charset=utf-8", webReply);
  }
}

void handleAppChat() {
  if (!server.hasArg("text")) {
    server.sendHeader("Location", "/");
    server.send(303, "text/plain", "Empty");
    return;
  }
  pendingChatText = server.arg("text");
  pendingChatRequest = true;
  lastAiError = "";
  autoScreensaverActive = false;
  lastUserInteraction = millis();

  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "OK");
}


// =========================================================================
// БЛОК 15: СЕНСОР TTP223 (11 ЭКРАНОВ, ЗАЩИТА ОТ ЗАЛИПАНИЯ И ТАПЫ)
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
    if (autoScreensaverActive) {
      autoScreensaverActive = false;
      currentPage = 0;
      isLongPressHandled = true;
      tapCounter = 0;
      lastPinState = currentPinState;
      playTapSound();
      return;
    }
    pressStartTime = now;
    isLongPressHandled = false;
  } 
  else if (currentPinState && lastPinState) {
    if (now - pressStartTime > 5000UL) return;
    lastUserInteraction = now;
    if ((now - pressStartTime > LONG_PRESS_TIME) && !isLongPressHandled) {
      playTapSound();
      currentPage = (currentPage + 1) % TOTAL_PAGES;
      clockSubPage = 0;
      weatherSubPage = 0;
      calMonthOffset = 0;
      if (currentPage == 5) startRpsGame();
      else if (currentPage == 8) rollDice(false);
      else if (currentPage == 9) flipCoin();
      isLongPressHandled = true;
      tapCounter = 0;
    }
  } 
  else if (!currentPinState && lastPinState) {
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
      if (currentPage == 6) {
        fertilizePlant(); // Тройной тап на экране растения: удобрить
      } else {
        robotCharacter = (robotCharacter + 1) % TOTAL_CHARS;
        currentMood = pickMoodByCharacter();
        currentPage = 0;
        charBannerUntil = now + 2200;
        playCharacterMelody(robotCharacter);
      }
    } else if (tapCounter == 2) {
      if (currentPage == 6) {
        sunPlant(); // Двойной тап на экране растения: дать солнца
      } else if (currentPage == 8) {
        rollDice(true);
      } else {
        highBrightness = !highBrightness;
        display.ssd1306_command(0x81);
        display.ssd1306_command(highBrightness ? 255 : 20);
        display.display();
        playNote(1200, 40); playNote(1200, 40);
      }
    } else if (tapCounter == 1) {
      if (currentPage == 0) {
        currentMood = getNextUniqueRandomMood();
        affectionLevel = min(100, affectionLevel + 10);
        saveAffection();
        lastSaccade = 0;
        lastRandomMood = now;
        playHappySound();
      } else if (currentPage == 1) {
        clockSubPage = (clockSubPage + 1) % 2;
        playTapSound();
      } else if (currentPage == 2) {
        weatherSubPage = (weatherSubPage + 1) % 2;
        playTapSound();
      } else if (currentPage == 3) {
        fetchAiThought();
      } else if (currentPage == 4) {
        fetchAiCatArt();
      } else if (currentPage == 5) {
        startRpsGame();
      } else if (currentPage == 6) {
        waterPlant(); // Одиночный тап на экране растения: полить
      } else if (currentPage == 7) {
        calMonthOffset = (calMonthOffset + 1) % 12;
        playTapSound();
      } else if (currentPage == 8) {
        rollDice(false);
      } else if (currentPage == 9) {
        flipCoin();
      } else if (currentPage == 10) {
        rateUsdRub = 0.0;
        playTapSound();
      }
    }
    tapCounter = 0;
  }
}
// =========================================================================
// БЛОК 16: ПРИВЕТСТВЕННАЯ ЗАСТАВКА PIXEL, SETUP() И ГЛАВНЫЙ ЦИКЛ LOOP()
// =========================================================================
void startOnlineServices() {
  if (MDNS.begin("pixel")) {
    MDNS.addService("http", "tcp", 80);
  }
  server.on("/", handleAppPage);
  server.on("/cmd", handleAppCmd);
  server.on("/chat", handleAppChat);
  server.on("/status", handleAppStatus);
  server.on("/savekey", handleSaveKey);
  server.on("/savecity", handleSaveCity);
  server.begin();

  configTime(0, 0, ntpServer);
  setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
  tzset();

  resolveCityCoordsIfNeeded();
  getWeatherAndForecast();
  fetchCurrencyRates();
}

void playBootAnimation() {
  display.setTextColor(SSD1306_WHITE);

  for (int i = 2; i <= 32; i += 4) {
    display.clearDisplay();
    display.drawRoundRect(64 - i * 2, 32 - i, i * 4, i * 2, 6, SSD1306_WHITE);
    display.display();
    delay(18);
  }

  const int bootNotes[] = {
    523, 659, 784, 1047, 0,
    988, 1047, 1319, 0,
    1175, 1319, 1568, 0,
    1319, 1568, 2093, 2093, 0
  };
  const int bootDurs[] = {
    60, 60, 60, 110, 40,
    60, 60, 110, 40,
    60, 60, 110, 40,
    65, 65, 90, 160, 50
  };

  bool canPlayBootSound = (soundVolume > 0 && time(nullptr) >= 1600000000 && !isSilentNightTime());

  for (int step = 0; step < 18; step++) {
    display.clearDisplay();
    display.drawRoundRect(0, 0, 128, 64, 6, SSD1306_WHITE);
    display.drawBitmap(56, 4, bmp_crown, 16, 16, SSD1306_WHITE);

    if (step % 2 == 0) {
      display.drawBitmap(8, 10, bmp_heart, 16, 16, SSD1306_WHITE);
      display.drawBitmap(104, 10, bmp_heart, 16, 16, SSD1306_WHITE);
      display.drawPixel(24, 34, SSD1306_WHITE);
      display.drawPixel(103, 34, SSD1306_WHITE);
    } else {
      display.drawBitmap(8, 10, bmp_star, 16, 16, SSD1306_WHITE);
      display.drawBitmap(104, 10, bmp_star, 16, 16, SSD1306_WHITE);
    }

    display.setFont(&FreeSansBold9pt7b);
    int16_t x1, y1; uint16_t w, h;
    display.getTextBounds("PIXEL", 0, 0, &x1, &y1, &w, &h);
    display.setCursor((SCREEN_WIDTH - w) / 2, 36);
    display.print("PIXEL");

    display.drawLine(54, 43, 58, 47, SSD1306_WHITE);
    display.drawLine(58, 47, 64, 44, SSD1306_WHITE);
    display.drawLine(64, 44, 70, 47, SSD1306_WHITE);
    display.drawLine(70, 47, 74, 43, SSD1306_WHITE);
    display.drawLine(42, 43, 45, 40, SSD1306_WHITE); display.drawLine(46, 43, 49, 40, SSD1306_WHITE);
    display.drawLine(79, 43, 82, 40, SSD1306_WHITE); display.drawLine(83, 43, 86, 40, SSD1306_WHITE);

    int barW = map(step, 0, 17, 4, 96);
    display.drawRoundRect(15, 52, 98, 6, 2, SSD1306_WHITE);
    display.fillRect(16, 53, barW, 4, SSD1306_WHITE);

    display.display();

    if (canPlayBootSound) {
      playNote(bootNotes[step], bootDurs[step]);
    } else {
      delay(65);
    }
  }
}

void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());

  delay(250);
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  pinMode(TOUCH_PIN, INPUT_PULLDOWN);
  pinMode(BUZZER_PIN, OUTPUT);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    delay(200);
    display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  }
  display.ssd1306_command(0x81);
  display.ssd1306_command(255);
  highBrightness = true;
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);

  u8g2_for_adafruit_gfx.begin(display);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);

  loadConfig();
  loadTamagotchi();
  reshuffleMoodBag();
  leftEye.init(18, 14, 36, 36);
  rightEye.init(74, 14, 36, 36);

  bool connected = smartConnectWiFi();
  if (inConfigMode) return;

  if (connected && !isOfflineMode) {
    startOnlineServices();
    unsigned long ntpWait = millis();
    while (time(nullptr) < 1600000000 && millis() - ntpWait < 2000) {
      delay(100);
    }
  }

  if (isSilentNightTime()) {
    highBrightness = false;
    display.ssd1306_command(0x81);
    display.ssd1306_command(20);
  }

  playBootAnimation();

  int thoughtsCount = sizeof(offlineThoughts) / sizeof(offlineThoughts[0]);
  offlineThoughtIdx = random(0, thoughtsCount);
  aiThought = String(offlineThoughts[offlineThoughtIdx]);

  unsigned long now = millis();
  lastWeatherUpdate = now;
  lastAiUpdate = now;
  lastRandomMood = now;
  lastUserInteraction = now;
}
void loop() {
  if (inConfigMode) {
    server.handleClient();
    if (millis() > configPortalDeadline) {
      enterOfflineModeNow();
    }
    delay(2);
    return;
  }

  if (!isOfflineMode && WiFi.status() == WL_CONNECTED) {
    server.handleClient();
  }

  static unsigned long lastWifiCheck = 0;
  static int wifiFailCount = 0;
  if (!isOfflineMode && !wifiSsid.isEmpty() && (millis() - lastWifiCheck > 15000UL)) {
    lastWifiCheck = millis();
    if (WiFi.status() != WL_CONNECTED) {
      wifiFailCount++;
      WiFi.reconnect();
      if (wifiFailCount >= 8) {
        wifiFailCount = 0;
        enterOfflineModeNow();
      }
    } else {
      wifiFailCount = 0;
    }
  }

  static unsigned long lastOfflineScan = 0;
  static bool bgScanning = false;
  if (isOfflineMode) {
    if (!bgScanning && (millis() - lastOfflineScan > 180000UL)) {
      lastOfflineScan = millis();
      WiFi.mode(WIFI_STA);
      WiFi.setSleep(false);
      WiFi.setTxPower(WIFI_POWER_19_5dBm);
      WiFi.scanNetworks(true);
      bgScanning = true;
    } else if (bgScanning) {
      int n = WiFi.scanComplete();
      if (n >= 0) {
        bgScanning = false;
        bool foundSaved = false;
        String foundOpen = "";

        for (int i = 0; i < n; i++) {
          String s = WiFi.SSID(i);
          if (s.isEmpty()) continue;
          if (!wifiSsid.isEmpty() && s == wifiSsid) {
            foundSaved = true;
            break;
          }
          if (WiFi.encryptionType(i) == WIFI_AUTH_OPEN && foundOpen.isEmpty()) {
            foundOpen = s;
          }
        }
        WiFi.scanDelete();

        if (foundSaved || !foundOpen.isEmpty()) {
          if (foundSaved) {
            if (wifiPass.isEmpty()) WiFi.begin(wifiSsid.c_str());
            else WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
          } else {
            WiFi.begin(foundOpen.c_str());
          }

          unsigned long st = millis();
          while (WiFi.status() != WL_CONNECTED && millis() - st < 8000) delay(150);

          if (WiFi.status() == WL_CONNECTED && (foundSaved || hasRealInternet())) {
            if (!foundSaved) wifiSsid = foundOpen;
            isOfflineMode = false;
            showConnectedIpScreen();
            startOnlineServices();
            lastWeatherUpdate = millis();
          } else {
            WiFi.disconnect(true);
            WiFi.mode(WIFI_OFF);
          }
        } else {
          WiFi.mode(WIFI_OFF);
        }
      } else if (n == -2) {
        bgScanning = false;
        WiFi.mode(WIFI_OFF);
      }
    }
  }

  if (pendingChatRequest) {
    delay(60);
    String prompt = "Ты дружелюбный и остроумный настольный мини-робот Пиксель. Тебе написали: " + pendingChatText +
                    ". Ответь вежливо, с лёгким юмором и по делу, строго без мата, грубости и пошлости. "
                    "1-2 коротких предложения на русском языке без смайлов.";
    String reply = askPollinationsAI(prompt, 10000, true);
    bool hasCyrillic = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);

    if (!hasCyrillic || reply.length() < 2) {
      if (lastAiError.isEmpty()) {
        if (isOfflineMode) lastAiError = "Автономный режим";
        else if (aiApiKey.isEmpty()) lastAiError = "Ключ пуст";
        else lastAiError = "Пустой ответ от сервера";
      }
      reply = "Бип-буп! Понял тебя, хозяин!";
    }

    aiThought = reply;
    currentPage = 3;
    currentMood = MOOD_EXCITED;
    autoScreensaverActive = false;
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

  unsigned long now = millis();
  handleTouch();

  static int lastNightState = -1;
  int currentNightState = isSilentNightTime() ? 1 : 0;
  if (currentNightState != lastNightState) {
    lastNightState = currentNightState;
    highBrightness = (currentNightState == 0);
    display.ssd1306_command(0x81);
    display.ssd1306_command(highBrightness ? 255 : 20);
  }

  updateTamagotchiNeeds();

  now = millis();
  unsigned long idleElapsed = (now >= lastUserInteraction) ? (now - lastUserInteraction) : 0;

  if (!autoScreensaverActive && currentPage != 0) {
    unsigned long returnTimeout = INACTIVITY_TIMEOUT_MS;
    if (currentPage == 3 || currentPage == 4 || currentPage == 8 || currentPage == 9) {
      returnTimeout = AI_AND_GAMES_TIMEOUT_MS;
    } else if (currentPage == 6 || currentPage == 7 || currentPage == 10) {
      returnTimeout = 60000UL;
    }

    if (idleElapsed > returnTimeout) {
      currentPage = 0;
      clockSubPage = 0;
      weatherSubPage = 0;
      calMonthOffset = 0;
      tapCounter = 0;
      lastSaccade = 0;
      playTapSound();
    }
  }

  if (!autoScreensaverActive && (idleElapsed > SCREENSAVER_IDLE_MS)) {
    autoScreensaverActive = true;
    currentPage = 0;
    lastScreensaverSwitch = now;
    screensaverType = 0;
  }

  struct tm t;
  if (getFastLocalTime(&t)) {
    if (t.tm_min == 0 && t.tm_sec < 3 && t.tm_hour != lastChimeHour) {
      lastChimeHour = t.tm_hour;
      if (t.tm_hour >= 8 && t.tm_hour <= 22) playHourlyMelody();
    }
  }

  if (now - lastRandomMood > AUTO_EYE_SHUFFLE_MS) {
    lastRandomMood = now;
    currentMood = getNextUniqueRandomMood();
    lastSaccade = 0;
  }

  if (!isOfflineMode && currentPage == 0 && !autoScreensaverActive) {
    if (now - lastWeatherUpdate > 600000UL) {
      getWeatherAndForecast();
      lastWeatherUpdate = now;
    }
  }

  static unsigned long lastFrameTime = 0;
  if (millis() - lastFrameTime >= 40) {
    lastFrameTime = millis();
    if (autoScreensaverActive) {
      drawScreensaverMode();
    } else {
      display.clearDisplay();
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
        case 7: drawCalendarPage(); break;
        case 8: drawDicePage(); break;
        case 9: drawCoinPage(); break;
        case 10: drawAutoInformerPage(); break;
      }
      display.display();
    }
  }
  delay(2);
}
