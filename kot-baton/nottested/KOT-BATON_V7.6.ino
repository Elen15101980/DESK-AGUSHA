/*
 * =========================================================================
 * ПРОЕКТ: Умный настольный робот-помощник «Кот-Батон» (Прошивка KOT-BATON V7.6)
 * =========================================================================
 * ОПИСАНИЕ:
 *   Настольный интерактивный робот-компаньон с 20 рабочими экранами, 8 характерами
 *   (80 уникальных многоцветных крупных глаз/мордочек: Кот-Батон, Учёный,
 *   Хулиган, Мечтатель, Робот, Принцесса, Мультяшка, Аниме), крупным
 *   разноцветным Тамагочи-Котом, 16-битными живыми открытками с уникальным небом,
 *   погодной метеостанцией, курсами ЦБ РФ, ИИ-анекдотами (Z.ai, GigaChat,
 *   DeepSeek, Qwen), 4 математическими/телепатическими фокусами, веб-пультом
 *   и 8 умными спрайтовыми игровыми скринсейверами (Супер-Марио, Танчики,
 *   Арканоид, Space Invaders, Змейка, Динозаврик, Тетрис, Понг).
 *
 * ПОРЯДОК 20 ЭКРАНОВ (TOTAL_PAGES = 20):
 *   0: Глаза и мордочки (8 характеров, 80 эмоций)
 *   1: Часы и Мировое время
 *   2: Погода (5 вкладок: Сейчас, Метео, 3 дня, Воздух/УФ, Бури Kp)
 *   3: Живые открытки 16-bit (11 биомов + 6 праздников)
 *   4: Тамагочи-Кот (1-Еда, 2-Игра, 3-Сон)
 *   5: Анекдот и шутка от ИИ
 *   6: Календарь с праздниками
 *   7: Какой сегодня день (366 событий)
 *   8: Фазы Луны
 *   9: Солнце и Фоточас
 *  10: Курсы валют ЦБ РФ
 *  11: Игра «Камень-Ножницы-Бумага»
 *  12: 3D-Кубик D6
 *  13: 3D-Монетка с чеканкой (Орёл / Решка)
 *  14: Многогранники D12 / D20
 *  15: Фокус «Магический квадрат»
 *  16: Фокус «Двоичный телепат» (1..31)
 *  17: Фокус «Алхимик чисел»
 *  18: Зеркальный фокус 1089
 *  19: Системный монитор V7.6
 *
 * АППАРАТНАЯ ЧАСТЬ (ЖЕЛЕЗО V7.6):
 *   - Микроконтроллер: ESP32 / ESP32-C3 (Arduino Core 2.x)
 *   - Дисплей:         TFT IPS/SPI ST7789 240x240 пикселей
 *                      SCLK = GPIO 4, MOSI = GPIO 6, DC = GPIO 3,
 *                      RST = GPIO 10, CS = -1, BLK (подсветка) = GPIO 5
 *   - Звук:            Пассивный пьезобузер на GPIO 2 (ШИМ канал 1, 15 мелодий)
 *   - Управление:      Сенсорная кнопка TTP223 на GPIO 7 + Веб-пульт
 * =========================================================================
 */

// =========================================================================
// НАЧАЛО БЛОКА 1 ИЗ 25: БИБЛИОТЕКИ, ПИНЫ, ПАЛИТРА И ПРОТОТИПЫ ФУНКЦИЙ
// =========================================================================
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Arduino_JSON.h>
#undef typeof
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
void setupWebServerRoutes();
void handleSingleTapAction();
void handleDoubleTapAction();
void handleTripleTapAction();
void startUniqueCharacterCycle(int forcedChar);
void triggerNextUniqueMoodAndChar();
int getNextUniqueSaver(int totalSavers);
bool smartConnectWiFi(bool silentBackground);
void initMagicSquare();
void initBinaryTelepath();
void initAlchemistGame();
void initCountryAnimalGame();
void feedTamagotchiCat();
void playTamagotchiCat();
void toggleSleepTamagotchiCat();
void clearSoundQueue();
bool getFastLocalTime(struct tm* info);
// =========================================================================
// КОНЕЦ БЛОКА 1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 2 ИЗ 25: БИТОВЫЕ ИКОНКИ В PROGMEM (ЭКОНОМИЯ RAM)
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
const unsigned char bmp_tiny_fish[] PROGMEM = { 0x00,0x32,0x7e,0xfe,0x7e,0x32,0x00,0x00 };
const unsigned char bmp_heart[] PROGMEM = { 0x00,0x00,0x0c,0x60,0x1e,0xf0,0x3f,0xf8,0x7f,0xfc,0x7f,0xfc,0x7f,0xfc,0x3f,0xf8,0x1f,0xf0,0x0f,0xe0,0x07,0xc0,0x03,0x80,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_zzz[] PROGMEM = { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x3c,0x00,0x0c,0x00,0x18,0x00,0x30,0x00,0x7e,0x00,0x00,0x3c,0x00,0x0c,0x00,0x18,0x00,0x30,0x00,0x7c,0x00,0x00,0x00,0x00,0x00 };

// 9 иконок 8x8 для математического фокуса «Магический квадрат»
const unsigned char magic_icons[9][8] PROGMEM = {
  { 0x18,0x18,0xff,0x7e,0x3c,0x66,0xc3,0x81 }, // 0: Звезда
  { 0x66,0xff,0xff,0xff,0x7e,0x3c,0x18,0x00 }, // 1: Сердце
  { 0x81,0xc3,0xff,0xdb,0xff,0xff,0x7e,0x3c }, // 2: Котик
  { 0x00,0x32,0x7e,0xfe,0x7e,0x32,0x00,0x00 }, // 3: Рыбка
  { 0x3c,0x42,0x99,0xa5,0xa5,0x99,0x42,0x3c }, // 4: Солнце
  { 0x18,0x3c,0x18,0x18,0x78,0x18,0x78,0x00 }, // 5: Ключ
  { 0x10,0x30,0x70,0xfe,0x1c,0x18,0x10,0x00 }, // 6: Молния
  { 0x18,0x3c,0x7e,0xff,0x18,0x18,0x18,0x00 }, // 7: Ёлка
  { 0x3c,0x7e,0xe7,0xc3,0xc3,0xe7,0x7e,0x3c }  // 8: Кольцо
};
// =========================================================================
// КОНЕЦ БЛОКА 2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 3 ИЗ 25: БУЗЕР (НЕБЛОКИРУЮЩИЙ ПЛЕЕР) И 15 МЕЛОДИЙ
// =========================================================================
bool soundMuted = false;

struct SoundNote {
  uint16_t freq;
  uint16_t dur;
};

#define MAX_SOUND_QUEUE 32
SoundNote soundQueue[MAX_SOUND_QUEUE];
int sqHead = 0, sqTail = 0;
unsigned long sqNoteEndTime = 0;
bool sqIsPause = false;

bool getFastLocalTime(struct tm* info) {
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
  localtime_r(&now, info);
  return true;
}

bool isSilentNightTime() {
  struct tm t;
  if (!getFastLocalTime(&t)) return false;
  int currentMinutes = t.tm_hour * 60 + t.tm_min;
  const int silentStart = 21 * 60 + 30;
  const int silentEnd   = 6 * 60 + 30;
  return (currentMinutes >= silentStart || currentMinutes < silentEnd);
}

void clearSoundQueue() {
  sqHead = 0;
  sqTail = 0;
  sqNoteEndTime = 0;
  sqIsPause = false;
  ledcWriteTone(1, 0);
}

void playNote(int freq, int dur) {
  if (soundMuted || isSilentNightTime()) {
    ledcWriteTone(1, 0);
    return;
  }
  int nextTail = (sqTail + 1) % MAX_SOUND_QUEUE;
  if (nextTail == sqHead) return;
  soundQueue[sqTail] = { (uint16_t)max(0, freq), (uint16_t)max(1, dur) };
  sqTail = nextTail;
}

void updateSoundPlayer() {
  if (soundMuted || isSilentNightTime()) {
    if (sqHead != sqTail || sqNoteEndTime != 0) clearSoundQueue();
    return;
  }
  unsigned long now = millis();
  if (sqNoteEndTime != 0 && now < sqNoteEndTime) return;

  if (!sqIsPause && sqNoteEndTime != 0) {
    ledcWriteTone(1, 0);
    sqIsPause = true;
    sqNoteEndTime = now + 15;
    return;
  }

  sqIsPause = false;
  if (sqHead == sqTail) {
    sqNoteEndTime = 0;
    ledcWriteTone(1, 0);
    return;
  }

  SoundNote n = soundQueue[sqHead];
  sqHead = (sqHead + 1) % MAX_SOUND_QUEUE;
  ledcWriteTone(1, n.freq);
  sqNoteEndTime = now + n.dur;
}

void playMelodyArr(const int* freqs, const int* durs, int count, int defaultDur = 60) {
  clearSoundQueue();
  for (int i = 0; i < count; i++) {
    playNote(freqs[i], durs ? durs[i] : defaultDur);
  }
}

void playHappySound()    { clearSoundQueue(); playNote(1046, 70); playNote(1319, 200); }
void playHourlyMelody()  { clearSoundQueue(); playNote(659, 140); playNote(523, 140); playNote(587, 140); playNote(392, 260); }
void playTapSound()      { if (sqHead == sqTail) playNote(900, 28); }

void playLevelUpMelody() { const int n[] = { 1319, 1568, 2637, 2093, 2349, 3136 }; playMelodyArr(n, nullptr, 6, 60); }
void playSecretMelody()  { const int n[] = { 1568, 1480, 1245, 880, 831, 1319, 1661, 2093 }; playMelodyArr(n, nullptr, 8, 65); }
void playMusicMelody()   { const int n[] = { 523, 659, 784, 1047, 784, 1047 }; playMelodyArr(n, nullptr, 6, 60); }
void playR2D2Sound()     { const int n[] = { 1800, 2400, 1400, 2900, 1600, 2200, 3100 }; playMelodyArr(n, nullptr, 7, 40); }
void playBatmanMelody()  { const int n[] = { 294, 294, 277, 277, 262, 262, 277, 277, 294 }; const int d[] = { 85, 85, 85, 85, 85, 85, 85, 85, 220 }; playMelodyArr(n, d, 9); }
void playPiratesMelody() { const int n[] = { 330, 392, 440, 440, 440, 494, 523, 523 }; const int d[] = { 75, 75, 120, 120, 75, 75, 120, 170 }; playMelodyArr(n, d, 8); }
void playPacmanMelody()  { const int n[] = { 494, 1046, 740, 622, 1046, 740, 622 }; const int d[] = { 70, 70, 70, 70, 45, 85, 150 }; playMelodyArr(n, d, 7); }
void playTetrisMelody()  { const int n[] = { 659, 494, 523, 587, 523, 494, 440 }; const int d[] = { 120, 70, 70, 120, 70, 70, 150 }; playMelodyArr(n, d, 7); }
void playMarioMelody()   { const int n[] = { 659, 659, 0, 659, 0, 523, 659, 784, 392 }; const int d[] = { 80, 80, 60, 80, 60, 80, 110, 160, 180 }; playMelodyArr(n, d, 9); }
void playImperialMarch() { const int n[] = { 440, 440, 440, 349, 523, 440, 349, 523, 440 }; const int d[] = { 170, 170, 170, 120, 55, 170, 120, 55, 260 }; playMelodyArr(n, d, 9); }
void playHarryPotter()   { const int n[] = { 494, 659, 784, 740, 659, 988, 880, 740 }; const int d[] = { 100, 150, 75, 100, 180, 100, 220, 220 }; playMelodyArr(n, d, 8); }
void playKuznechik()     { const int n[] = { 440, 330, 440, 330, 440, 415, 415, 0, 415, 330, 415, 330, 415, 440 }; const int d[] = { 90, 90, 90, 90, 90, 90, 130, 40, 90, 90, 90, 90, 90, 180 }; playMelodyArr(n, d, 14); }
void playYolochka()      { const int n[] = { 392, 659, 659, 587, 659, 523, 392, 392, 392, 659, 659, 698, 880, 784 }; const int d[] = { 110, 110, 110, 110, 110, 110, 140, 90, 110, 110, 110, 110, 110, 220 }; playMelodyArr(n, d, 14); }
void playNokiaTune()     { const int n[] = { 1319, 1175, 740, 831, 1109, 988, 587, 659, 988, 880, 554, 659, 880 }; const int d[] = { 70, 70, 130, 130, 70, 70, 130, 130, 70, 70, 130, 130, 240 }; playMelodyArr(n, d, 13); }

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
// КОНЕЦ БЛОКА 3 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 4 ИЗ 25: 8 ХАРАКТЕРОВ (80 ГЛАЗ/МОРДОЧЕК) И 20 ЭКРАНОВ
// =========================================================================
#define TOTAL_PAGES 20
#define TOTAL_CHARS 8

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

// 0..79: 80 уникальных форм глаз и мордочек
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

  // 4: Робот (40..49)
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

  // 6: Мультяшка (60..69)
  EYE_TOON_PIKACHU = 60,
  EYE_TOON_KROSH = 61,
  EYE_TOON_SPONGEBOB = 62,
  EYE_TOON_MINION = 63,
  EYE_TOON_STITCH = 64,
  EYE_TOON_SONIC = 65,
  EYE_TOON_SPIDERMAN = 66,
  EYE_TOON_BENDER = 67,
  EYE_TOON_SIMONSCAT = 68,
  EYE_TOON_TOTORO = 69,

  // 7: Аниме (70..79)
  EYE_ANI_KIRAKIRA = 70,
  EYE_ANI_NEKO = 71,
  EYE_ANI_TSUNDERE = 72,
  EYE_ANI_SAILOR = 73,
  EYE_ANI_STARJOY = 74,
  EYE_ANI_SLEEPY = 75,
  EYE_ANI_KUUDERE = 76,
  EYE_ANI_DOKIDOKI = 77,
  EYE_ANI_UWU_SHY = 78,
  EYE_ANI_IDOL_WINK = 79,

  EYE_SLEEP = 80,
  EYE_BOOT  = 81
};

const int personalityMoods[TOTAL_CHARS][10] = {
  { 0,  1,  2,  3,  4,  5,  6,  7,  8,  9 },
  { 10, 11, 12, 13, 14, 15, 16, 17, 18, 19 },
  { 20, 21, 22, 23, 24, 25, 26, 27, 28, 29 },
  { 30, 31, 32, 33, 34, 35, 36, 37, 38, 39 },
  { 40, 41, 42, 43, 44, 45, 46, 47, 48, 49 },
  { 50, 51, 52, 53, 54, 55, 56, 57, 58, 59 },
  { 60, 61, 62, 63, 64, 65, 66, 67, 68, 69 },
  { 70, 71, 72, 73, 74, 75, 76, 77, 78, 79 }
};

const char* personalityNames[TOTAL_CHARS] = {
  "Кот-Батон", "Учёный", "Хулиган", "Мечтатель", "Робот", "Принцесса", "Мультяшка", "Аниме"
};
// =========================================================================
// КОНЕЦ БЛОКА 4 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 5 ИЗ 25: ФИЗИКА ГЛАЗ, ЯРКОСТЬ ЭКРАНА И ПАМЯТЬ NVS
// =========================================================================
const uint16_t personalityColors[TOTAL_CHARS] = {
  C_EYE_CYAN, C_EYE_GOLD, C_RED, C_PINK, C_CYAN, 0xF8B2, C_YELLOW, 0xF81F
};

const float EYE_BASE_W   = 54.0f;
const float EYE_BASE_H   = 74.0f;
const int   EYE_SPACING  = 66;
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

  if (currentPersonality < 0 || currentPersonality >= TOTAL_CHARS) currentPersonality = 0;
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
  prefs.end();
}

bool highBrightness = true;

void setScreenBrightness(bool isHigh) {
  highBrightness = isHigh;
  ledcWrite(2, highBrightness ? 255 : 28);
}
// =========================================================================
// КОНЕЦ БЛОКА 5 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 6.1 ИЗ 25: ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ И КОТ-БАТОН (0..6)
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
  display.drawFastVLine(cx, cy + 5, 6, C_WHITE);
  display.drawCircle(cx - 9, cy + 12, 9, C_WHITE);
  display.drawCircle(cx + 9, cy + 12, 9, C_WHITE);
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

  // ================= 0: КОТ-БАТОН (0..6, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_CAT_NORMAL) {
    display.fillRoundRect(lx - 42, ly - 56, 84, 102, 34, C_GREEN);
    display.fillRoundRect(rx - 42, ry - 56, 84, 102, 34, C_GREEN);
    display.drawRoundRect(lx - 42, ly - 56, 84, 102, 34, C_YELLOW);
    display.drawRoundRect(rx - 42, ry - 56, 84, 102, 34, C_YELLOW);
    display.fillRoundRect(lx - 13 + px, ly - 40 + py, 26, 76, 13, C_BG);
    display.fillRoundRect(rx - 13 + px, ry - 40 + py, 26, 76, 13, C_BG);
    display.fillCircle(lx - 16 + px, ly - 22 + py, 9, C_WHITE);
    display.fillCircle(rx - 16 + px, ry - 22 + py, 9, C_WHITE);
    drawCatMuzzle(120, 186, C_CYAN, true);
    return true;
  }
  if (shape == EYE_CAT_PURR) {
    int bounce = (int)(sin(t / 220.0f) * 3.0f);
    for (int i = -4; i <= 4; i++) {
      display.drawCircle(lx, ly + 14 + i + bounce, 44, C_YELLOW);
      display.drawCircle(rx, ry + 14 + i + bounce, 44, C_YELLOW);
    }
    display.fillRect(0, ly + 16 + bounce, 240, 70, C_BG);
    display.fillEllipse(lx - 18, ly + 18 + bounce, 14, 7, C_PINK);
    display.fillEllipse(rx + 18, ry + 18 + bounce, 14, 7, C_PINK);
    drawCatMuzzle(120, 178 + bounce, C_ORANGE, true);
    return true;
  }
  if (shape == EYE_CAT_BLINK_WINK) {
    display.fillRoundRect(lx - 42, ly - 52, 84, 96, 34, C_CYAN);
    display.fillCircle(lx + px, ly + py, 24, C_BG);
    display.fillCircle(lx - 11 + px, ly - 13 + py, 9, C_WHITE);
    int wOff = (int)(sin(t / 280.0f) * 2.0f);
    display.fillTriangle(rx - 42, ry - 24 + wOff, rx + 38, ry, rx - 42, ry + 24 - wOff, C_YELLOW);
    display.fillTriangle(rx - 42, ry - 12 + wOff, rx + 18, ry, rx - 42, ry + 12 - wOff, C_BG);
    drawCatMuzzle(120, 186, C_PINK, true);
    return true;
  }
  if (shape == EYE_CAT_BIG_PUPIL) {
    int pulse = (int)(sin(t / 300.0f) * 3.0f);
    display.fillCircle(lx, ly - 8, 48, C_EYE_GOLD);
    display.fillCircle(rx, ry - 8, 48, C_EYE_GOLD);
    display.fillCircle(lx + px, ly - 8 + py, 32 + pulse, C_BG);
    display.fillCircle(rx + px, ry - 8 + py, 32 + pulse, C_BG);
    display.fillCircle(lx - 14 + px, ly - 20 + py, 11, C_WHITE);
    display.fillCircle(rx - 14 + px, ry - 20 + py, 11, C_WHITE);
    display.fillCircle(lx + 12 + px, ly + 8 + py, 6, C_CYAN);
    display.fillCircle(rx + 12 + px, ry + 8 + py, 6, C_CYAN);
    drawCatMuzzle(120, 190, C_ORANGE, false);
    return true;
  }
  if (shape == EYE_CAT_HAPPY_ARC) {
    int bounce = (int)(sin(t / 200.0f) * 3.0f);
    for (int tLine = -5; tLine <= 5; tLine++) {
      display.drawLine(lx - 42, ly + 14 + tLine + bounce, lx, ly - 30 + tLine + bounce, C_GREEN);
      display.drawLine(lx, ly - 30 + tLine + bounce, lx + 42, ly + 14 + tLine + bounce, C_GREEN);
      display.drawLine(rx - 42, ry + 14 + tLine + bounce, rx, ry - 30 + tLine + bounce, C_GREEN);
      display.drawLine(rx, ry - 30 + tLine + bounce, rx + 42, ry + 14 + tLine + bounce, C_GREEN);
    }
    drawCatMuzzle(120, 178 + bounce, C_YELLOW, true);
    return true;
  }
  if (shape == EYE_CAT_SIDE_GLANCE) {
    int shift = (int)(sin(t / 650.0f) * 16.0f);
    display.fillRoundRect(lx - 42, ly - 40, 84, 78, 28, C_BLUE);
    display.fillRoundRect(rx - 42, ry - 40, 84, 78, 28, C_BLUE);
    display.fillRect(lx - 45, ly - 44, 90, 22, C_BG);
    display.fillRect(rx - 45, ry - 44, 90, 22, C_BG);
    display.fillCircle(lx + shift, ly + 4, 18, C_BG);
    display.fillCircle(rx + shift, ry + 4, 18, C_BG);
    display.fillCircle(lx - 6 + shift, ly - 3, 6, C_WHITE);
    display.fillCircle(rx - 6 + shift, ry - 3, 6, C_WHITE);
    drawCatMuzzle(120, 186, C_CYAN, true);
    return true;
  }
  if (shape == EYE_CAT_HEART_EYES) {
    int hr = 40 + (int)(sin(t / 220.0f) * 5.0f);
    drawHeartShape(lx, ly - 10, hr, C_RED);
    drawHeartShape(rx, ry - 10, hr, C_RED);
    display.fillCircle(lx - 13, ly - 20, 7, C_WHITE);
    display.fillCircle(rx - 13, ry - 20, 7, C_WHITE);
    drawCatMuzzle(120, 188, C_PINK, false);
    return true;
  }
// =========================================================================
// КОНЕЦ БЛОКА 6.1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 6.2 ИЗ 25: КОТ-БАТОН (7..9) И УЧЁНЫЙ (10..16)
// =========================================================================
  if (shape == EYE_CAT_SLEEPY_LID) {
    display.fillRoundRect(lx - 42, ly - 42, 84, 82, 30, C_PURPLE);
    display.fillRoundRect(rx - 42, ry - 42, 84, 82, 30, C_PURPLE);
    display.fillRect(lx - 45, ly - 46, 90, 44, C_BG);
    display.fillRect(rx - 45, ry - 46, 90, 44, C_BG);
    display.fillRoundRect(lx - 43, ly - 4, 86, 8, 4, C_CYAN);
    display.fillRoundRect(rx - 43, ry - 4, 86, 8, 4, C_CYAN);
    drawCatMuzzle(120, 184, C_LIGHT, true);
    return true;
  }
  if (shape == EYE_CAT_UWU) {
    for (int tLine = -4; tLine <= 4; tLine++) {
      display.drawCircle(lx, ly - 14 + tLine, 34, C_ORANGE);
      display.drawCircle(rx, ry - 14 + tLine, 34, C_ORANGE);
    }
    display.fillRect(0, ly - 54, 240, 44, C_BG);
    display.fillEllipse(lx - 20, ly + 26, 17, 8, C_PINK);
    display.fillEllipse(rx + 20, ry + 26, 17, 8, C_PINK);
    drawCatMuzzle(120, 174, C_YELLOW, false);
    return true;
  }
  if (shape == EYE_CAT_PLAYFUL) {
    int sr = 11 + (int)(sin(t / 180.0f) * 3.0f);
    display.fillRoundRect(lx - 42, ly - 52, 84, 96, 34, C_CYAN);
    display.fillRoundRect(rx - 42, ry - 52, 84, 96, 34, C_CYAN);
    display.fillCircle(lx + px, ly + py, 26, C_BG);
    display.fillCircle(rx + px, ry + py, 26, C_BG);
    drawStarShape(lx - 8 + px, ly - 8 + py, sr, C_YELLOW);
    drawStarShape(rx - 8 + px, ry - 8 + py, sr, C_YELLOW);
    drawCatMuzzle(120, 188, C_GREEN, true);
    return true;
  }

  // ================= 1: УЧЁНЫЙ (10..16, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_SCI_GLASSES) {
    display.fillCircle(lx, ly, 44, 0x0844);
    display.fillCircle(rx, ry, 44, 0x0844);
    for (int r = 45; r <= 49; r++) {
      display.drawCircle(lx, ly, r, C_EYE_GOLD);
      display.drawCircle(rx, ry, r, C_EYE_GOLD);
    }
    display.fillRect(98, ly - 4, 44, 8, C_EYE_GOLD);
    display.fillCircle(lx + px, ly + py, 20, C_CYAN);
    display.fillCircle(rx + px, ry + py, 20, C_CYAN);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 6, C_WHITE);
    display.fillCircle(rx - 6 + px, ry - 6 + py, 6, C_WHITE);
    return true;
  }
  if (shape == EYE_SCI_MONOCLE) {
    display.fillRoundRect(lx - 38, ly - 46, 76, 92, 28, C_BLUE);
    display.fillCircle(lx + px, ly + py, 19, C_BG);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 6, C_WHITE);
    for (int r = 47; r <= 50; r++) display.drawCircle(rx, ry, r, C_YELLOW);
    display.fillCircle(rx + px, ry + py, 26, C_GREEN);
    display.fillCircle(rx - 7 + px, ry - 7 + py, 8, C_WHITE);
    int swing = (int)(sin(t / 350.0f) * 3.0f);
    for (int k = 0; k < 6; k++) display.fillCircle(rx + 42 + k + swing, ry + 32 + k * 14, 3, C_ORANGE);
    return true;
  }
  if (shape == EYE_SCI_SCANNER) {
    display.drawRoundRect(lx - 44, ly - 42, 88, 84, 14, C_CYAN);
    display.drawRoundRect(rx - 44, ry - 42, 88, 84, 14, C_CYAN);
    int scanY = ly - 32 + ((t / 20) % 64);
    display.drawFastHLine(lx - 40, scanY, 80, C_GREEN);
    display.drawFastHLine(rx - 40, scanY, 80, C_GREEN);
    display.drawFastVLine(lx + px, ly - 34, 68, C_YELLOW);
    display.drawFastVLine(rx + px, ry - 34, 68, C_YELLOW);
    display.fillCircle(lx + px, ly + py, 12, C_RED);
    display.fillCircle(rx + px, ry + py, 12, C_RED);
    return true;
  }
  if (shape == EYE_SCI_SQUINT_THINK) {
    display.fillRoundRect(lx - 42, ly - 18, 84, 36, 14, C_EYE_GOLD);
    display.fillRoundRect(rx - 42, ry - 26, 84, 52, 16, C_EYE_GOLD);
    display.fillCircle(lx + px, ly + py, 13, C_BG);
    display.fillCircle(rx + px, ry + py, 17, C_BG);
    display.fillRect(lx - 42, ly - 38, 84, 8, C_WHITE);
    for (int b = 0; b < 4; b++) display.drawLine(rx - 40, ry - 40 + b, rx + 40, ry - 54 + b, C_WHITE);
    return true;
  }
  if (shape == EYE_SCI_BINARY) {
    display.drawRoundRect(lx - 42, ly - 46, 84, 92, 16, C_CYAN);
    display.drawRoundRect(rx - 42, ry - 46, 84, 92, 16, C_CYAN);
    bool flip = ((t / 450) % 2 == 0);
    display.setTextSize(2); display.setTextColor(C_GREEN);
    display.setCursor(lx - 24, ly - 28); display.print(flip ? "1 0" : "0 1");
    display.setCursor(lx - 24, ly + 10); display.print(flip ? "0 1" : "1 0");
    display.setCursor(rx - 24, ry - 28); display.print(flip ? "0 1" : "1 0");
    display.setCursor(rx - 24, ry + 10); display.print(flip ? "1 0" : "0 1");
    display.setTextSize(1);
    return true;
  }
  if (shape == EYE_SCI_EUREKA) {
    int pulse = (int)(sin(t / 240.0f) * 3.0f);
    display.fillCircle(lx, ly, 48, C_YELLOW);
    display.fillCircle(rx, ry, 48, C_YELLOW);
    display.fillCircle(lx + px, ly + py, 16, C_BG);
    display.fillCircle(rx + px, ry + py, 16, C_BG);
    display.drawCircle(lx + px, ly + py, 28 + pulse, C_ORANGE);
    display.drawCircle(rx + px, ry + py, 28 + pulse, C_ORANGE);
    return true;
  }
  if (shape == EYE_SCI_CALCULATE) {
    int pulse = (int)(sin(t / 260.0f) * 4.0f);
    display.fillCircle(lx, ly, 48 + pulse, C_CYAN);
    display.fillCircle(rx, ry, 30 - pulse, C_EYE_GOLD);
    display.fillCircle(lx + px, ly + py, 18, C_BG);
    display.fillCircle(rx + px, ry + py, 12, C_BG);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 6, C_WHITE);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 6.2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 7 ИЗ 25: МНОГОЦВЕТНЫЕ ГЛАЗА УЧЁНОГО (17..19) И ХУЛИГАНА (20..29)
// =========================================================================
bool drawSpecialEyesPairPart2(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

  // ================= 1: УЧЁНЫЙ (17..19, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_SCI_RETICLE) {
    int pulse = (int)(sin(t / 240.0f) * 3.0f);
    display.drawCircle(lx, ly, 46, C_CYAN); display.drawCircle(lx, ly, 26 + pulse, C_GREEN);
    display.drawCircle(rx, ry, 46, C_CYAN); display.drawCircle(rx, ry, 26 + pulse, C_GREEN);
    display.drawFastHLine(lx - 52, ly, 104, C_YELLOW); display.drawFastVLine(lx, ly - 52, 104, C_YELLOW);
    display.drawFastHLine(rx - 52, ry, 104, C_YELLOW); display.drawFastVLine(rx, ry - 52, 104, C_YELLOW);
    display.fillCircle(lx + px, ly + py, 10, C_RED);
    display.fillCircle(rx + px, ry + py, 10, C_RED);
    return true;
  }
  if (shape == EYE_SCI_WISE_BROW) {
    display.fillRoundRect(lx - 42, ly - 38, 84, 82, 28, C_EYE_GOLD);
    display.fillRoundRect(rx - 42, ry - 38, 84, 82, 28, C_EYE_GOLD);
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
    display.fillRect(lx - 41, ly - 37, 82, 74, 0x0844);
    display.fillRect(rx - 41, ry - 37, 82, 74, 0x0844);
    display.drawRect(lx - 44, ly - 40, 88, 80, C_ORANGE);
    display.drawRect(lx - 41, ly - 37, 82, 74, C_YELLOW);
    display.drawRect(rx - 44, ry - 40, 88, 80, C_ORANGE);
    display.drawRect(rx - 41, ry - 37, 82, 74, C_YELLOW);
    display.fillRect(100, ly - 6, 40, 12, C_ORANGE);
    display.fillCircle(lx + px, ly + py, 18, C_CYAN);
    display.fillCircle(rx + px, ry + py, 18, C_CYAN);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 6, C_WHITE);
    display.fillCircle(rx - 6 + px, ry - 6 + py, 6, C_WHITE);
    return true;
  }

  // ================= 2: ХУЛИГАН (20..29, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_HUL_SMIRK) {
    display.fillRoundRect(lx - 44, ly - 44, 88, 88, 24, C_ORANGE);
    display.fillRoundRect(rx - 44, ry - 44, 88, 88, 24, C_ORANGE);
    display.fillTriangle(lx - 48, ly - 48, lx + 48, ly - 48, lx + 48, ly - 8, C_BG);
    display.fillTriangle(rx - 48, ry - 48, rx + 48, ry - 48, rx - 48, ry - 22, C_BG);
    display.fillCircle(lx + px, ly + 10 + py, 17, C_BG);
    display.fillCircle(rx + px, ry + 10 + py, 17, C_BG);
    display.fillCircle(lx - 5 + px, ly + 5 + py, 5, C_YELLOW);
    display.fillCircle(rx - 5 + px, ry + 5 + py, 5, C_YELLOW);
    return true;
  }
  if (shape == EYE_HUL_ANGRY_V) {
    int shake = (int)(sin(t / 90.0f) * 2.0f);
    display.fillRoundRect(lx - 44 + shake, ly - 44, 88, 88, 22, C_RED);
    display.fillRoundRect(rx - 44 + shake, ry - 44, 88, 88, 22, C_RED);
    display.fillTriangle(lx - 50, ly - 50, lx + 50, ly - 50, lx + 50, ly + 10, C_BG);
    display.fillTriangle(rx - 50, ry - 50, rx + 50, ry - 50, rx - 50, ry + 10, C_BG);
    display.fillCircle(lx + px + shake, ly + 12 + py, 16, C_YELLOW);
    display.fillCircle(rx + px + shake, ry + 12 + py, 16, C_YELLOW);
    display.fillCircle(lx + px + shake, ly + 12 + py, 8, C_BG);
    display.fillCircle(rx + px + shake, ry + 12 + py, 8, C_BG);
    return true;
  }
  if (shape == EYE_HUL_WINK_GRIN) {
    display.fillRoundRect(lx - 44, ly - 46, 88, 92, 26, C_RED);
    display.fillTriangle(lx - 48, ly - 50, lx + 48, ly - 50, lx + 48, ly - 12, C_BG);
    display.fillCircle(lx + px, ly + 8 + py, 19, C_BG);
    display.fillCircle(lx - 6 + px, ly + 2 + py, 6, C_YELLOW);
    display.fillTriangle(rx - 44, ry - 24, rx + 42, ry, rx - 44, ry + 24, C_ORANGE);
    display.fillTriangle(rx - 44, ry - 12, rx + 20, ry, rx - 44, ry + 12, C_BG);
    return true;
  }
  if (shape == EYE_HUL_SUNGLASSES) {
    display.fillRoundRect(10, ly - 42, 102, 74, 12, 0x0844);
    display.fillRoundRect(128, ry - 42, 102, 74, 12, 0x0844);
    display.drawRoundRect(10, ly - 42, 102, 74, 12, C_YELLOW);
    display.drawRoundRect(128, ry - 42, 102, 74, 12, C_YELLOW);
    display.fillRect(108, ly - 30, 24, 16, C_YELLOW);
    int glint = (int)((t / 25) % 60);
    display.fillRect(22 + glint / 2, ly - 30, 14, 50, C_CYAN);
    display.fillRect(140 + glint / 2, ry - 30, 14, 50, C_CYAN);
    return true;
  }
  if (shape == EYE_HUL_DEVIL) {
    int hPulse = (int)(sin(t / 260.0f) * 3.0f);
    display.fillTriangle(lx - 32, ly - 40, lx - 12, ly - 88 - hPulse, lx + 8, ly - 40, C_RED);
    display.fillTriangle(rx - 8, ry - 40, rx + 12, ry - 88 - hPulse, rx + 32, ry - 40, C_RED);
    display.fillRoundRect(lx - 42, ly - 38, 84, 80, 24, C_ORANGE);
    display.fillRoundRect(rx - 42, ry - 38, 84, 80, 24, C_ORANGE);
    display.fillTriangle(lx - 46, ly - 42, lx + 46, ly - 42, lx + 46, ly - 2, C_BG);
    display.fillTriangle(rx - 46, ry - 42, rx + 46, ry - 42, rx - 46, ry - 2, C_BG);
    display.fillCircle(lx + px, ly + 10 + py, 16, C_BG);
    display.fillCircle(rx + px, ry + 10 + py, 16, C_BG);
    display.fillCircle(lx + px, ly + 10 + py, 6, C_YELLOW);
    display.fillCircle(rx + px, ry + 10 + py, 6, C_YELLOW);
    return true;
  }
  if (shape == EYE_HUL_SUSPICIOUS) {
    int scan = (int)(sin(t / 500.0f) * 18.0f);
    display.fillRoundRect(lx - 44, ly - 15, 88, 30, 10, C_YELLOW);
    display.fillRoundRect(rx - 44, ry - 15, 88, 30, 10, C_YELLOW);
    display.fillCircle(lx + scan, ly, 11, C_RED);
    display.fillCircle(rx + scan, ry, 11, C_RED);
    display.fillCircle(lx + scan, ly, 5, C_BG);
    display.fillCircle(rx + scan, ry, 5, C_BG);
    return true;
  }
  if (shape == EYE_HUL_CRAZY) {
    int p1 = (int)(sin(t / 180.0f) * 5.0f);
    display.fillCircle(lx, ly - 8, 48 + p1, C_YELLOW);
    display.fillCircle(rx, ry + 10, 32 - p1, C_RED);
    display.fillCircle(lx - 10, ly - 12, 14, C_BG);
    display.fillCircle(rx + 10, ry + 8, 11, C_WHITE);
    display.fillCircle(rx + 10, ry + 8, 5, C_BG);
    return true;
  }
  if (shape == EYE_HUL_CROSS_EYE) {
    int wobble = (int)(sin(t / 280.0f) * 3.0f);
    display.fillCircle(lx, ly, 46, C_ORANGE);
    display.fillCircle(rx, ry, 46, C_YELLOW);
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
    display.fillTriangle(lx - 5, ly, lx + 5, ly, lx - 16, 239, C_YELLOW);
    display.fillTriangle(rx - 5, ry, rx + 5, ry, rx + 16, 239, C_YELLOW);
    return true;
  }
  if (shape == EYE_HUL_PIRATE) {
    display.fillRoundRect(lx - 42, ly - 46, 84, 92, 26, C_ORANGE);
    display.fillCircle(lx + px, ly + py, 21, C_BG);
    display.fillCircle(lx - 7 + px, ly - 7 + py, 7, C_WHITE);
    display.fillRoundRect(rx - 42, ry - 38, 84, 76, 28, C_GRAY);
    display.drawRoundRect(rx - 42, ry - 38, 84, 76, 28, C_YELLOW);
    for (int d = -1; d <= 1; d++) display.drawLine(0, 42 + d, 240, 148 + d, C_RED);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 7 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 8 ИЗ 25: МНОГОЦВЕТНЫЕ ГЛАЗА МЕЧТАТЕЛЯ (30..39) И РОБОТА (40..49)
// =========================================================================
bool drawSpecialEyesPairPart3(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

  // ================= 3: МЕЧТАТЕЛЬ (30..39, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_DRM_STARRY) {
    int pulse = (int)(sin(t / 220.0f) * 4.0f);
    drawStarShape(lx, ly, 48 + pulse, C_YELLOW);
    drawStarShape(rx, ry, 48 + pulse, C_YELLOW);
    drawStarShape(lx, ly, 24, C_PINK);
    drawStarShape(rx, ry, 24, C_PINK);
    drawStarShape(lx, ly, 12, C_WHITE);
    drawStarShape(rx, ry, 12, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_SPARKLE) {
    int glint = (int)(sin(t / 240.0f) * 2.0f);
    display.fillCircle(lx, ly, 48, C_PURPLE);
    display.fillCircle(rx, ry, 48, C_PURPLE);
    display.fillCircle(lx + px, ly + py, 28, C_BLUE);
    display.fillCircle(rx + px, ry + py, 28, C_BLUE);
    display.fillCircle(lx - 13 + px, ly - 15 + py, 13 + glint, C_WHITE);
    display.fillCircle(rx - 13 + px, ry - 15 + py, 13 + glint, C_WHITE);
    display.fillCircle(lx + 13 + px, ly + 13 + py, 7, C_CYAN);
    display.fillCircle(rx + 13 + px, ry + 13 + py, 7, C_CYAN);
    return true;
  }
  if (shape == EYE_DRM_MOON_LIDS) {
    int starPulse = (int)(sin(t / 280.0f) * 3.0f);
    display.fillCircle(lx, ly, 45, C_CYAN);
    display.fillCircle(rx, ry, 45, C_CYAN);
    display.fillCircle(lx, ly + 17, 40, C_BG);
    display.fillCircle(rx, ry + 17, 40, C_BG);
    drawStarShape(120, ly - 38, 16 + starPulse, C_YELLOW);
    return true;
  }
  if (shape == EYE_DRM_LOOK_UP) {
    int floatY = (int)(sin(t / 400.0f) * 3.0f);
    display.fillRoundRect(lx - 42, ly - 50, 84, 98, 36, C_PINK);
    display.fillRoundRect(rx - 42, ry - 50, 84, 98, 36, C_PINK);
    display.fillCircle(lx + 4, ly - 22 + floatY, 24, C_PURPLE);
    display.fillCircle(rx + 4, ry - 22 + floatY, 24, C_PURPLE);
    display.fillCircle(lx - 4, ly - 30 + floatY, 9, C_WHITE);
    display.fillCircle(rx - 4, ry - 30 + floatY, 9, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_SOFT_OVAL) {
    display.fillRoundRect(lx - 40, ly - 46, 80, 90, 38, C_CYAN);
    display.fillRoundRect(rx - 40, ry - 46, 80, 90, 38, C_CYAN);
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
    display.fillRoundRect(lx - 40, ly - 36, 80, 80, 32, C_PINK);
    display.fillRoundRect(rx - 40, ry - 36, 80, 80, 32, C_PINK);
    display.fillCircle(lx + px, ly + py, 21, C_BG);
    display.fillCircle(rx + px, ry + py, 21, C_BG);
    display.drawCircle(lx, ly - 28 + drift, 44, C_CYAN);
    display.drawCircle(rx, ry - 28 + drift, 44, C_CYAN);
    display.fillRect(0, ly - 82, 240, 26, C_BG);
    return true;
  }
  if (shape == EYE_DRM_DIZZY_SWIRL) {
    int phase = (t / 120) % 10;
    uint16_t swCols[4] = { C_PINK, C_CYAN, C_YELLOW, C_PURPLE };
    int ci = 0;
    for (int r = 44 - phase; r >= 8; r -= 10) {
      uint16_t sc = swCols[(ci++) % 4];
      display.drawCircle(lx, ly, r, sc);
      display.drawCircle(lx + 1, ly, r, sc);
      display.drawCircle(rx, ry, r, sc);
      display.drawCircle(rx - 1, ry, r, sc);
    }
    return true;
  }
  if (shape == EYE_DRM_GENTLE_WINK) {
    int starPulse = (int)(sin(t / 240.0f) * 3.0f);
    display.fillCircle(lx, ly, 46, C_PURPLE);
    display.fillCircle(lx + px, ly + py, 24, C_BG);
    display.fillCircle(lx - 9 + px, ly - 11 + py, 9, C_WHITE);
    for (int tLine = -4; tLine <= 4; tLine++) display.drawCircle(rx, ry + 14 + tLine, 38, C_PINK);
    display.fillRect(rx - 46, ry + 16, 92, 46, C_BG);
    drawStarShape(rx + 30, ry - 32, 14 + starPulse, C_YELLOW);
    return true;
  }
  if (shape == EYE_DRM_DAZZLE) {
    int pulse = (int)(sin(t / 200.0f) * 4.0f);
    display.fillTriangle(lx, ly - 50 - pulse, lx + 42 + pulse, ly, lx, ly + 50 + pulse, C_CYAN);
    display.fillTriangle(lx, ly - 50 - pulse, lx - 42 - pulse, ly, lx, ly + 50 + pulse, C_CYAN);
    display.fillTriangle(rx, ry - 50 - pulse, rx + 42 + pulse, ry, rx, ry + 50 + pulse, C_CYAN);
    display.fillTriangle(rx, ry - 50 - pulse, rx - 42 - pulse, ry, rx, ry + 50 + pulse, C_CYAN);
    display.fillCircle(lx, ly, 16, C_PINK);
    display.fillCircle(rx, ry, 16, C_PINK);
    display.fillCircle(lx, ly, 8, C_WHITE);
    display.fillCircle(rx, ry, 8, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_DAYDREAM) {
    display.fillCircle(lx, ly, 45, C_PURPLE);
    display.fillCircle(rx, ry, 45, C_PURPLE);
    display.fillRect(lx - 48, ly - 48, 96, 40, C_BG);
    display.fillRect(rx - 48, ry - 48, 96, 40, C_BG);
    display.fillCircle(lx + px, ly + 12 + py, 18, C_CYAN);
    display.fillCircle(rx + px, ry + 12 + py, 18, C_CYAN);
    return true;
  }

  // ================= 4: РОБОТ (40..49, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_BOT_LED_ROUND) {
    for (int r = 46; r <= 49; r++) { display.drawCircle(lx, ly, r, C_CYAN); display.drawCircle(rx, ry, r, C_CYAN); }
    display.fillCircle(lx + px, ly + py, 26, C_GREEN);
    display.fillCircle(rx + px, ry + py, 26, C_GREEN);
    display.fillCircle(lx + px, ly + py, 10, C_BG);
    display.fillCircle(rx + px, ry + py, 10, C_BG);
    return true;
  }
  if (shape == EYE_BOT_VISOR_BAR) {
    display.drawRoundRect(10, ly - 38, 220, 76, 20, C_CYAN);
    display.drawRoundRect(13, ly - 35, 214, 70, 18, C_BLUE);
    int beamX = 120 + (int)(sin(t / 220.0f) * 80);
    display.fillRoundRect(beamX - 28, ly - 26, 56, 52, 12, C_RED);
    display.fillRect(beamX - 7, ly - 18, 14, 36, C_YELLOW);
    return true;
  }
  if (shape == EYE_BOT_PIXEL_GRID) {
    for (int gx = -2; gx <= 2; gx++) {
      for (int gy = -2; gy <= 2; gy++) {
        if (abs(gx) == 2 && abs(gy) == 2) continue;
        uint16_t c = (abs(gx + px / 8) <= 0 && abs(gy + py / 8) <= 0) ? C_YELLOW : C_CYAN;
        display.fillRect(lx + gx * 16 - 6, ly + gy * 16 - 6, 13, 13, c);
        display.fillRect(rx + gx * 16 - 6, ry + gy * 16 - 6, 13, 13, c);
      }
    }
    return true;
  }
  if (shape == EYE_BOT_TARGET) {
    int pulse = (int)(sin(t / 220.0f) * 3.0f);
    display.drawCircle(lx, ly, 46, C_GREEN); display.drawCircle(lx, ly, 30 + pulse, C_CYAN); display.fillCircle(lx + px, ly + py, 14, C_RED);
    display.drawCircle(rx, ry, 46, C_GREEN); display.drawCircle(rx, ry, 30 + pulse, C_CYAN); display.fillCircle(rx + px, ry + py, 14, C_RED);
    return true;
  }
  if (shape == EYE_BOT_HAPPY_CARET) {
    int bounce = (int)(sin(t / 210.0f) * 3.0f);
    for (int tLine = -6; tLine <= 6; tLine++) {
      display.drawLine(lx - 40, ly + 22 + tLine + bounce, lx, ly - 26 + tLine + bounce, C_GREEN);
      display.drawLine(lx, ly - 26 + tLine + bounce, lx + 40, ly + 22 + tLine + bounce, C_GREEN);
      display.drawLine(rx - 40, ry + 22 + tLine + bounce, rx, ry - 26 + tLine + bounce, C_GREEN);
      display.drawLine(rx, ry - 26 + tLine + bounce, rx + 40, ry + 22 + tLine + bounce, C_GREEN);
    }
    return true;
  }
  if (shape == EYE_BOT_LOADING) {
    display.drawCircle(lx, ly, 45, C_BLUE); display.drawCircle(rx, ry, 45, C_BLUE);
    float ang = (t / 150.0f);
    for (int k = 0; k < 8; k++) {
      float a = ang + k * 0.7854f;
      int r = (k == 0) ? 9 : 6;
      uint16_t c = (k < 3) ? C_YELLOW : C_CYAN;
      display.fillCircle(lx + cos(a) * 29, ly + sin(a) * 29, r, c);
      display.fillCircle(rx + cos(a) * 29, ry + sin(a) * 29, r, c);
    }
    return true;
  }
  if (shape == EYE_BOT_CYBORG) {
    display.fillCircle(lx, ly, 45, C_CYAN); display.fillCircle(lx + px, ly + py, 19, C_BG);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 6, C_WHITE);
    display.drawRoundRect(rx - 44, ry - 32, 88, 64, 12, C_ORANGE);
    display.fillRoundRect(rx - 35, ry - 10, 70, 20, 8, C_RED);
    display.fillCircle(rx + px, ry, 7, C_YELLOW);
    return true;
  }
  if (shape == EYE_BOT_SHIELD) {
    display.fillRoundRect(lx - 42, ly - 38, 84, 76, 10, C_BLUE);
    display.fillRoundRect(rx - 42, ry - 38, 84, 76, 10, C_BLUE);
    display.fillRoundRect(lx - 30, ly - 26, 60, 52, 5, C_BG);
    display.fillRoundRect(rx - 30, ry - 26, 60, 52, 5, C_BG);
    display.fillRect(lx - 16 + px, ly - 16 + py, 32, 32, C_CYAN);
    display.fillRect(rx - 16 + px, ry - 16 + py, 32, 32, C_CYAN);
    return true;
  }
  if (shape == EYE_BOT_EQUALIZER) {
    uint16_t eqCols[5] = { C_GREEN, C_CYAN, C_YELLOW, C_ORANGE, C_RED };
    for (int b = -2; b <= 2; b++) {
      int h1 = 18 + ((int)(abs(sin(t / 150.0f + b)) * 58));
      int h2 = 18 + ((int)(abs(cos(t / 150.0f + b)) * 58));
      display.fillRect(lx + b * 16 - 6, ly + 38 - h1, 12, h1, eqCols[b + 2]);
      display.fillRect(rx + b * 16 - 6, ry + 38 - h2, 12, h2, eqCols[4 - (b + 2)]);
    }
    return true;
  }
  if (shape == EYE_BOT_STANDBY) {
    int breathe = (int)(sin(t / 400.0f) * 3.0f);
    display.fillRoundRect(lx - 44, ly - 11 - breathe / 2, 88, 22 + breathe, 10, C_BLUE);
    display.fillRoundRect(rx - 44, ry - 11 - breathe / 2, 88, 22 + breathe, 10, C_BLUE);
    display.fillRoundRect(lx - 24, ly - 4, 48, 8, 4, C_YELLOW);
    display.fillRoundRect(rx - 24, ry - 4, 48, 8, 4, C_YELLOW);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 8 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 9 ИЗ 25: МНОГОЦВЕТНЫЕ ГЛАЗА ПРИНЦЕССЫ (50..59)
// =========================================================================
bool drawSpecialEyesPairPart4(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

  // ================= 5: ПРИНЦЕССА (50..59, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_PRN_LASHES) {
    display.fillCircle(lx, ly, 46, 0xF8B2);
    display.fillCircle(rx, ry, 46, 0xF8B2);
    display.fillCircle(lx + px, ly + py, 25, C_PURPLE);
    display.fillCircle(rx + px, ry + py, 25, C_PURPLE);
    display.fillCircle(lx - 10 + px, ly - 11 + py, 10, C_WHITE);
    display.fillCircle(rx - 10 + px, ry - 11 + py, 10, C_WHITE);
    display.fillCircle(lx + 9 + px, ly + 10 + py, 5, C_CYAN);
    display.fillCircle(rx + 9 + px, ry + 10 + py, 5, C_CYAN);
    drawEyelashes(lx, ly, 44, 44, true, C_PINK);
    drawEyelashes(rx, ry, 44, 44, false, C_PINK);
    return true;
  }
  if (shape == EYE_PRN_CROWN) {
    int cBob = (int)(sin(t / 320.0f) * 2.0f);
    display.fillTriangle(82, 46 + cBob, 94, 18 + cBob, 108, 46 + cBob, C_YELLOW);
    display.fillTriangle(104, 46 + cBob, 120, 10 + cBob, 136, 46 + cBob, C_YELLOW);
    display.fillTriangle(132, 46 + cBob, 146, 18 + cBob, 158, 46 + cBob, C_YELLOW);
    display.fillRoundRect(82, 42 + cBob, 76, 11, 4, C_ORANGE);
    display.fillCircle(120, 32 + cBob, 4, C_RED);
    display.fillCircle(96, 36 + cBob, 3, C_CYAN);
    display.fillCircle(144, 36 + cBob, 3, C_GREEN);

    display.fillCircle(lx, ly + 10, 44, C_CYAN);
    display.fillCircle(rx, ry + 10, 44, C_CYAN);
    display.fillCircle(lx + px, ly + 10 + py, 23, C_BG);
    display.fillCircle(rx + px, ry + 10 + py, 23, C_BG);
    display.fillCircle(lx - 9 + px, ly - 2 + py, 9, C_WHITE);
    display.fillCircle(rx - 9 + px, ry - 2 + py, 9, C_WHITE);
    return true;
  }
  if (shape == EYE_PRN_HEART_BLUSH) {
    int hr = 40 + (int)(sin(t / 230.0f) * 4.0f);
    drawHeartShape(lx, ly - 6, hr, C_RED);
    drawHeartShape(rx, ry - 6, hr, C_RED);
    display.fillCircle(lx - 11, ly - 15, 7, C_WHITE);
    display.fillCircle(rx - 11, ry - 15, 7, C_WHITE);
    display.fillEllipse(lx - 14, ly + 54, 21, 9, C_PINK);
    display.fillEllipse(rx + 14, ry + 54, 21, 9, C_PINK);
    return true;
  }
  if (shape == EYE_PRN_DIAMOND) {
    int glint = (int)(sin(t / 220.0f) * 3.0f);
    display.fillTriangle(lx, ly - 48, lx + 40, ly, lx, ly + 48, C_CYAN);
    display.fillTriangle(lx, ly - 48, lx - 40, ly, lx, ly + 48, C_BLUE);
    display.fillTriangle(rx, ry - 48, rx + 40, ry, rx, ry + 48, C_CYAN);
    display.fillTriangle(rx, ry - 48, rx - 40, ry, rx, ry + 48, C_BLUE);
    display.fillCircle(lx, ly, 18, C_BG);
    display.fillCircle(rx, ry, 18, C_BG);
    display.fillCircle(lx - 5, ly - 5, 6 + glint, C_WHITE);
    display.fillCircle(rx - 5, ry - 5, 6 + glint, C_WHITE);
    return true;
  }
  if (shape == EYE_PRN_CUTE_WINK) {
    display.fillCircle(lx, ly, 46, C_PINK);
    display.fillCircle(lx + px, ly + py, 24, C_BG);
    display.fillCircle(lx - 10 + px, ly - 11 + py, 9, C_WHITE);
    drawEyelashes(lx, ly, 44, 44, true, C_YELLOW);
    for (int tLine = -4; tLine <= 4; tLine++) display.drawCircle(rx, ry + 16 + tLine, 40, C_PINK);
    display.fillRect(rx - 46, ry + 18, 92, 46, C_BG);
    display.drawLine(rx + 32, ry - 6, rx + 48, ry - 18, C_YELLOW);
    display.drawLine(rx + 20, ry - 16, rx + 34, ry - 30, C_YELLOW);
    return true;
  }
  if (shape == EYE_PRN_BOW_EYES) {
    int bPulse = (int)(sin(t / 300.0f) * 2.0f);
    display.fillTriangle(120, 36, 90, 18 - bPulse, 90, 54 + bPulse, C_RED);
    display.fillTriangle(120, 36, 150, 18 - bPulse, 150, 54 + bPulse, C_RED);
    display.fillCircle(120, 36, 9, C_YELLOW);
    display.fillRoundRect(lx - 40, ly - 36, 80, 88, 34, 0xF8B2);
    display.fillRoundRect(rx - 40, ry - 36, 80, 88, 34, 0xF8B2);
    display.fillCircle(lx + px, ly + 8 + py, 23, C_BG);
    display.fillCircle(rx + px, ry + 8 + py, 23, C_BG);
    display.fillCircle(lx - 9 + px, ly - 4 + py, 9, C_WHITE);
    display.fillCircle(rx - 9 + px, ry - 4 + py, 9, C_WHITE);
    return true;
  }
  if (shape == EYE_PRN_PRINCESS_ARC) {
    for (int tLine = -4; tLine <= 4; tLine++) {
      display.drawCircle(lx, ly - 14 + tLine, 40, C_YELLOW);
      display.drawCircle(rx, ry - 14 + tLine, 40, C_YELLOW);
    }
    display.fillRect(0, ly - 60, 240, 48, C_BG);
    display.drawLine(lx - 30, ly + 14, lx - 42, ly + 30, C_PINK);
    display.drawLine(lx, ly + 26, lx, ly + 42, C_PINK);
    display.drawLine(rx + 30, ry + 14, rx + 42, ry + 30, C_PINK);
    display.drawLine(rx, ry + 26, rx, ry + 42, C_PINK);
    return true;
  }
  if (shape == EYE_PRN_ROYAL_GAZE) {
    display.fillRoundRect(lx - 42, ly - 38, 84, 80, 32, C_PURPLE);
    display.fillRoundRect(rx - 42, ry - 38, 84, 80, 32, C_PURPLE);
    display.fillRect(lx - 46, ly - 42, 92, 21, C_BG);
    display.fillRect(rx - 46, ry - 42, 92, 21, C_BG);
    display.fillCircle(lx + px, ly + 5 + py, 22, C_BG);
    display.fillCircle(rx + px, ry + 5 + py, 22, C_BG);
    display.fillCircle(lx - 8 + px, ly - 4 + py, 8, C_WHITE);
    display.fillCircle(rx - 8 + px, ry - 4 + py, 8, C_WHITE);
    display.drawLine(lx - 42, ly - 20, lx - 58, ly - 32, C_YELLOW);
    display.drawLine(rx + 42, ry - 20, rx + 58, ry - 32, C_YELLOW);
    return true;
  }
  if (shape == EYE_PRN_KISS) {
    int hFloat = (int)(sin(t / 240.0f) * 4.0f);
    display.fillCircle(lx, ly - 8, 44, 0xF8B2);
    display.fillCircle(lx + px, ly - 8 + py, 22, C_BG);
    display.fillCircle(lx - 9 + px, ly - 17 + py, 8, C_WHITE);
    for (int tLine = -4; tLine <= 4; tLine++) display.drawCircle(rx, ry + 10 + tLine, 38, 0xF8B2);
    display.fillRect(rx - 44, ry + 12, 88, 44, C_BG);
    drawHeartShape(120, 186 + hFloat, 17, C_RED);
    return true;
  }
  if (shape == EYE_PRN_STAR_LASH) {
    int sp = (int)(sin(t / 210.0f) * 3.0f);
    display.fillCircle(lx, ly, 46, C_CYAN);
    display.fillCircle(rx, ry, 46, C_CYAN);
    drawStarShape(lx + px, ly + py, 23 + sp, C_YELLOW);
    drawStarShape(rx + px, ry + py, 23 + sp, C_YELLOW);
    drawEyelashes(lx, ly, 44, 44, true, C_PINK);
    drawEyelashes(rx, ry, 44, 44, false, C_PINK);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 9 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 10.1 (ЧАСТЬ 1) ИЗ 25: МОРДОЧКИ МУЛЬТЯШЕК (60..64)
// =========================================================================
bool drawSpecialEyesPairPart5_Cartoons(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);
  bool blink = (leftEye.blinkFactor > 0.65f);

  // 60: ПИКАЧУ (Жёлтый фон, крупные глаза с бликами, алые щёки, улыбка)
  if (shape == EYE_TOON_PIKACHU) {
    display.fillScreen(C_YELLOW);
    if (blink) {
      display.fillRoundRect(lx - 32, ly - 12, 64, 7, 3, C_BG);
      display.fillRoundRect(rx - 32, ry - 12, 64, 7, 3, C_BG);
    } else {
      display.fillCircle(lx, ly - 10, 34, C_BG);
      display.fillCircle(rx, ry - 10, 34, C_BG);
      display.fillCircle(lx - 10 + px / 2, ly - 20 + py / 2, 11, C_WHITE);
      display.fillCircle(rx - 10 + px / 2, ry - 20 + py / 2, 11, C_WHITE);
    }
    int spark = ((t / 180) % 2 == 0) ? 2 : 0;
    display.fillCircle(30, 158, 24 + spark, C_RED);
    display.fillCircle(210, 158, 24 + spark, C_RED);
    display.fillTriangle(113, 134, 127, 134, 120, 141, C_BG);
    for (int w = -2; w <= 2; w++) {
      display.drawLine(90, 158 + w, 106, 168 + w, C_BG);
      display.drawLine(106, 168 + w, 120, 156 + w, C_BG);
      display.drawLine(120, 156 + w, 134, 168 + w, C_BG);
      display.drawLine(134, 168 + w, 150, 158 + w, C_BG);
    }
    return true;
  }

  // 61: КРОШ (Ярко-голубой, шевелящиеся ушки, белые глаза, розовый нос, 2 зуба)
  if (shape == EYE_TOON_KROSH) {
    display.fillScreen(C_CYAN);
    int earWig = (int)(sinf(t / 280.0f) * 4.0f);
    display.fillRoundRect(74 + earWig, 0, 34, 42, 14, C_BLUE);
    display.fillRoundRect(132 - earWig, 0, 34, 42, 14, C_BLUE);
    if (blink) {
      display.fillRoundRect(lx - 34, ly - 8, 68, 7, 3, C_BG);
      display.fillRoundRect(rx - 34, ry - 8, 68, 7, 3, C_BG);
    } else {
      display.fillCircle(lx, ly - 6, 38, C_WHITE);
      display.fillCircle(rx, ry - 6, 38, C_WHITE);
      display.drawCircle(lx, ly - 6, 38, C_BG);
      display.drawCircle(rx, ry - 6, 38, C_BG);
      display.fillCircle(lx + 8 + px, ly - 6 + py, 14, C_BG);
      display.fillCircle(rx - 8 + px, ry - 6 + py, 14, C_BG);
      display.fillCircle(lx + 4 + px, ly - 11 + py, 5, C_WHITE);
      display.fillCircle(rx - 12 + px, ry - 11 + py, 5, C_WHITE);
    }
    display.fillCircle(120, 142, 11, C_PINK);
    for (int w = -2; w <= 2; w++) {
      display.drawLine(82, 160 + w, 120, 174 + w, C_BG);
      display.drawLine(120, 174 + w, 158, 160 + w, C_BG);
    }
    display.fillRect(102, 170, 16, 22, C_WHITE);
    display.fillRect(122, 170, 16, 22, C_WHITE);
    display.drawRect(102, 170, 16, 22, C_BG);
    display.drawRect(122, 170, 16, 22, C_BG);
    return true;
  }

  // 62: ГУБКА БОБ (Жёлтый фон, голубые глаза с живыми ресницами, нос и 2 зуба)
  if (shape == EYE_TOON_SPONGEBOB) {
    display.fillScreen(C_YELLOW);
    display.fillCircle(24, 34, 10, C_ORANGE);
    display.fillCircle(214, 40, 12, C_ORANGE);
    display.fillCircle(26, 204, 11, C_ORANGE);
    int lashBob = blink ? 8 : 0;
    for (int k = -1; k <= 1; k++) {
      display.fillRect(lx + k * 18 - 3, ly - 62 + lashBob, 6, 18 - lashBob, C_BG);
      display.fillRect(rx + k * 18 - 3, ry - 62 + lashBob, 6, 18 - lashBob, C_BG);
    }
    if (blink) {
      display.fillRoundRect(lx - 36, ly - 14, 72, 7, 3, C_BG);
      display.fillRoundRect(rx - 36, ry - 14, 72, 7, 3, C_BG);
    } else {
      display.fillCircle(lx, ly - 12, 38, C_WHITE);
      display.fillCircle(rx, ry - 12, 38, C_WHITE);
      display.drawCircle(lx, ly - 12, 38, C_BG);
      display.drawCircle(rx, ry - 12, 38, C_BG);
      display.fillCircle(lx + px, ly - 12 + py, 19, C_CYAN);
      display.fillCircle(rx + px, ry - 12 + py, 19, C_CYAN);
      display.fillCircle(lx + px, ly - 12 + py, 10, C_BG);
      display.fillCircle(rx + px, ry - 12 + py, 10, C_BG);
      display.fillCircle(lx - 5 + px, ly - 17 + py, 4, C_WHITE);
      display.fillCircle(rx - 5 + px, ry - 17 + py, 4, C_WHITE);
    }
    display.fillRoundRect(111, 126, 18, 26, 8, C_ORANGE);
    display.drawRoundRect(111, 126, 18, 26, 8, C_BG);
    for (int w = -2; w <= 2; w++) {
      display.drawLine(68, 162 + w, 120, 178 + w, C_BG);
      display.drawLine(120, 178 + w, 172, 162 + w, C_BG);
    }
    display.fillRect(98, 172, 18, 22, C_WHITE);
    display.fillRect(124, 172, 18, 22, C_WHITE);
    display.drawRect(98, 172, 18, 22, C_BG);
    display.drawRect(124, 172, 18, 22, C_BG);
    return true;
  }

  // 63: МИНЬОН (Жёлтый фон, очки и ремешок привязаны к плавающему ey)
  if (shape == EYE_TOON_MINION) {
    display.fillScreen(C_YELLOW);
    int ey = (ly + ry) / 2 - 14;
    display.fillRect(0, ey - 14, 240, 28, C_BG);
    display.fillCircle(120, ey, 64, C_LIGHT);
    display.drawCircle(120, ey, 64, C_GRAY);
    if (blink) {
      display.fillCircle(120, ey, 50, C_YELLOW);
      display.fillRect(72, ey - 4, 96, 8, C_BG);
    } else {
      display.fillCircle(120, ey, 50, C_WHITE);
      display.drawCircle(120, ey, 50, C_BG);
      display.fillCircle(120 + px, ey + py, 24, 0x8A22);
      display.fillCircle(120 + px, ey + py, 12, C_BG);
      display.fillCircle(112 + px, ey - 8 + py, 6, C_WHITE);
    }
    int grin = (int)(sinf(t / 340.0f) * 3.0f);
    for (int w = -2; w <= 2; w++) {
      display.drawLine(82, 192 + w, 120, 206 + grin + w, C_BG);
      display.drawLine(120, 206 + grin + w, 158, 192 + w, C_BG);
    }
    return true;
  }

  // 64: СТИЧ (Сине-голубой мех, большие глаза-капли, огромный синий нос)
  if (shape == EYE_TOON_STITCH) {
    display.fillScreen(C_BLUE);
    display.fillCircle(lx, ly - 8, 46, C_CYAN);
    display.fillCircle(rx, ry - 8, 46, C_CYAN);
    if (blink) {
      display.fillRoundRect(lx - 32, ly - 10, 64, 7, 3, C_BG);
      display.fillRoundRect(rx - 32, ry - 10, 64, 7, 3, C_BG);
    } else {
      display.fillCircle(lx, ly - 8, 34, C_BG);
      display.fillCircle(rx, ry - 8, 34, C_BG);
      display.fillCircle(lx - 10 + px / 2, ly - 18 + py / 2, 10, C_WHITE);
      display.fillCircle(rx - 10 + px / 2, ry - 18 + py / 2, 10, C_WHITE);
    }
    int noseBob = (int)(sinf(t / 290.0f) * 2.0f);
    display.fillRoundRect(92, 126 + noseBob, 56, 40, 18, 0x0015);
    display.fillEllipse(112, 138 + noseBob, 10, 5, C_CYAN);
    for (int w = -2; w <= 2; w++) {
      display.drawLine(64, 184 + w, 120, 202 + w, C_BG);
      display.drawLine(120, 202 + w, 176, 184 + w, C_BG);
    }
    return true;
  }
// =========================================================================
// НАЧАЛО БЛОКА 10.1 (ЧАСТЬ 2) ИЗ 25: МОРДОЧКИ МУЛЬТЯШЕК (65..69)
// =========================================================================
  // 65: СОНИК (Синий фон, сросшаяся белая маска глаз, изумрудная радужка)
  if (shape == EYE_TOON_SONIC) {
    display.fillScreen(C_BLUE);
    display.fillRoundRect(20, 54, 96, 86, 36, C_WHITE);
    display.fillRoundRect(124, 54, 96, 86, 36, C_WHITE);
    display.fillRect(96, 78, 48, 54, C_WHITE);
    display.fillTriangle(86, 50, 154, 50, 120, 82, C_BLUE);
    if (blink) {
      display.fillRoundRect(58, 94, 46, 7, 3, C_BG);
      display.fillRoundRect(136, 94, 46, 7, 3, C_BG);
    } else {
      display.fillRoundRect(74 + px / 2, 74 + py / 2, 26, 48, 12, C_GREEN);
      display.fillRoundRect(140 + px / 2, 74 + py / 2, 26, 48, 12, C_GREEN);
      display.fillRoundRect(80 + px / 2, 82 + py / 2, 14, 32, 7, C_BG);
      display.fillRoundRect(146 + px / 2, 82 + py / 2, 14, 32, 7, C_BG);
      display.fillCircle(78 + px / 2, 88 + py / 2, 4, C_WHITE);
      display.fillCircle(144 + px / 2, 88 + py / 2, 4, C_WHITE);
    }
    display.fillRoundRect(34, 142, 172, 78, 36, 0xFDB6);
    display.fillEllipse(120, 146, 16, 10, C_BG);
    for (int w = -2; w <= 2; w++) {
      display.drawLine(76, 178 + w, 136, 182 + w, C_BG);
      display.drawLine(136, 182 + w, 166, 168 + w, C_BG);
    }
    return true;
  }

  // 66: ЧЕЛОВЕК-ПАУК (Ярко-красная маска, паутина и живые белые линзы)
  if (shape == EYE_TOON_SPIDERMAN) {
    display.fillScreen(C_RED);
    display.drawLine(120, 0, 120, 240, C_BG);
    display.drawLine(0, 120, 240, 120, C_BG);
    display.drawLine(0, 0, 240, 240, C_BG);
    display.drawLine(240, 0, 0, 240, C_BG);
    display.drawCircle(120, 120, 56, C_BG);
    display.drawCircle(120, 120, 104, C_BG);
    int squint = (int)(sinf(t / 350.0f) * 7.0f);
    display.fillTriangle(16, 86 + squint, 106, 114, 54, 168, C_BG);
    display.fillTriangle(224, 86 + squint, 134, 114, 186, 168, C_BG);
    display.fillTriangle(26, 95 + squint, 96, 118, 56, 156, C_WHITE);
    display.fillTriangle(214, 95 + squint, 144, 118, 184, 156, C_WHITE);
    return true;
  }

  // 67: БЕНДЕР (Серый металлический экран, визор привязан к плавающему vy)
  if (shape == EYE_TOON_BENDER) {
    display.fillScreen(C_LIGHT);
    int vy = (ly + ry) / 2 - 33;
    display.fillRoundRect(16, vy - 43, 208, 86, 36, C_BG);
    display.drawRoundRect(12, vy - 47, 216, 94, 40, C_GRAY);
    if (blink) {
      display.fillRect(lx - 30, vy - 3, 60, 6, C_YELLOW);
      display.fillRect(rx - 30, vy - 3, 60, 6, C_YELLOW);
    } else {
      display.fillCircle(lx, vy, 34, C_YELLOW);
      display.fillCircle(rx, vy, 34, C_YELLOW);
      display.fillRect(lx - 8 + px, vy - 8 + py, 16, 16, C_BG);
      display.fillRect(rx - 8 + px, vy - 8 + py, 16, 16, C_BG);
    }
    display.fillRoundRect(34, 154, 172, 56, 22, C_WHITE);
    display.drawRoundRect(34, 154, 172, 56, 22, C_BG);
    display.fillRect(34, 180, 172, 4, C_BG);
    for (int x = 68; x <= 172; x += 34) display.fillRect(x, 154, 4, 56, C_BG);
    return true;
  }

  // 68: КОТ САЙМОНА (Гигантские белые глаза с точками-зрачками, розовый нос и живые усы)
  if (shape == EYE_TOON_SIMONSCAT) {
    if (blink) {
      display.fillRoundRect(lx - 42, ly - 13, 84, 7, 3, C_WHITE);
      display.fillRoundRect(rx - 42, ry - 13, 84, 7, 3, C_WHITE);
    } else {
      display.fillCircle(lx, ly - 10, 48, C_WHITE);
      display.fillCircle(rx, ry - 10, 48, C_WHITE);
      display.fillCircle(lx + px, ly - 10 + py, 8, C_BG);
      display.fillCircle(rx + px, ry - 10 + py, 8, C_BG);
    }
    drawCatMuzzle(120, 176, C_WHITE, true);
    return true;
  }

  // 69: ТОТОРО (Серый пушистый лесной дух, живые усы и широкая улыбка)
  if (shape == EYE_TOON_TOTORO) {
    display.fillScreen(C_GRAY);
    if (blink) {
      display.fillRoundRect(lx - 28, ly - 18, 56, 6, 3, C_BG);
      display.fillRoundRect(rx - 28, ry - 18, 56, 6, 3, C_BG);
    } else {
      display.fillCircle(lx, ly - 16, 32, C_WHITE);
      display.fillCircle(rx, ry - 16, 32, C_WHITE);
      display.fillCircle(lx + px, ly - 16 + py, 12, C_BG);
      display.fillCircle(rx + px, ry - 16 + py, 12, C_BG);
      display.fillCircle(lx - 4 + px, ly - 20 + py, 4, C_WHITE);
      display.fillCircle(rx - 4 + px, ry - 20 + py, 4, C_WHITE);
    }
    int wWave = (int)(sinf(t / 360.0f) * 3.0f);
    display.drawLine(8, 118, 42, 124 + wWave, C_BG);
    display.drawLine(8, 134, 42, 132 - wWave, C_BG);
    display.drawLine(232, 118, 198, 124 + wWave, C_BG);
    display.drawLine(232, 134, 198, 132 - wWave, C_BG);
    display.fillEllipse(120, 118, 18, 9, C_BG);
    display.fillRoundRect(38, 148, 164, 52, 24, C_WHITE);
    display.drawRoundRect(38, 148, 164, 52, 24, C_BG);
    display.fillRect(38, 173, 164, 3, C_BG);
    for (int x = 66; x <= 174; x += 27) display.fillRect(x, 148, 3, 52, C_BG);
    return true;
  }

  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 10.1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 10.2 ИЗ 25: ДЕВЧАЧЬИ МОРДОЧКИ АНИМЕ (70..79)
// =========================================================================
void drawAnimeMuzzleAndBlush(uint16_t blushCol, uint16_t mouthCol, bool catMouth) {
  display.fillEllipse(34, 168, 22, 10, blushCol);
  display.fillEllipse(206, 168, 22, 10, blushCol);
  display.drawLine(24, 164, 32, 172, C_WHITE);
  display.drawLine(36, 164, 44, 172, C_WHITE);
  display.drawLine(196, 164, 204, 172, C_WHITE);
  display.drawLine(208, 164, 216, 172, C_WHITE);

  if (catMouth) {
    display.drawCircle(111, 186, 9, mouthCol);
    display.drawCircle(129, 186, 9, mouthCol);
    display.fillRect(100, 175, 40, 11, C_BG);
  } else {
    display.drawCircle(120, 182, 12, mouthCol);
    display.fillRect(106, 168, 28, 14, C_BG);
  }
}

bool drawSpecialEyesPairPart6_Anime(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // 70: КАВАЙНЫЕ ИСКОРКИ (KIRA-KIRA)
  if (shape == EYE_ANI_KIRAKIRA) {
    int sp = (int)(sinf(t / 220.0f) * 2.0f);
    display.fillRoundRect(lx - 42, ly - 52, 84, 96, 38, C_PURPLE);
    display.fillRoundRect(rx - 42, ry - 52, 84, 96, 38, C_PURPLE);
    display.fillRoundRect(lx - 34, ly - 40, 68, 76, 30, C_CYAN);
    display.fillRoundRect(rx - 34, ry - 40, 68, 76, 30, C_CYAN);
    display.fillCircle(lx + px, ly + py, 20, C_BG);
    display.fillCircle(rx + px, ry + py, 20, C_BG);
    drawStarShape(lx - 14 + px, ly - 16 + py, 13 + sp, C_WHITE);
    drawStarShape(rx - 14 + px, ry - 16 + py, 13 + sp, C_WHITE);
    display.fillCircle(lx + 14 + px, ly + 14 + py, 7, C_WHITE);
    display.fillCircle(rx + 14 + px, ry + 14 + py, 7, C_WHITE);
    drawEyelashes(lx, ly - 6, 42, 44, true, 0xF8B2);
    drawEyelashes(rx, ry - 6, 42, 44, false, 0xF8B2);
    drawAnimeMuzzleAndBlush(C_PINK, 0xF8B2, true);
    return true;
  }

  // 71: НЕКО-ТЯН (Шевелящиеся розовые ушки сверху, золотисто-розовые аниме-глаза)
  if (shape == EYE_ANI_NEKO) {
    int earBob = (int)(sinf(t / 260.0f) * 3.0f);
    display.fillTriangle(18, 54, 42 + earBob, 6, 78, 46, C_PINK);
    display.fillTriangle(28, 48, 44 + earBob, 18, 66, 44, C_YELLOW);
    display.fillTriangle(222, 54, 198 - earBob, 6, 162, 46, C_PINK);
    display.fillTriangle(212, 48, 196 - earBob, 18, 174, 44, C_YELLOW);

    display.fillRoundRect(lx - 40, ly - 44, 80, 90, 36, 0xF8B2);
    display.fillRoundRect(rx - 40, ry - 44, 80, 90, 36, 0xF8B2);
    display.fillRoundRect(lx - 12 + px, ly - 28 + py, 24, 60, 12, C_YELLOW);
    display.fillRoundRect(rx - 12 + px, ry - 28 + py, 24, 60, 12, C_YELLOW);
    display.fillCircle(lx - 14 + px, ly - 14 + py, 10, C_WHITE);
    display.fillCircle(rx - 14 + px, ry - 14 + py, 10, C_WHITE);
    drawAnimeMuzzleAndBlush(C_RED, C_PINK, true);
    return true;
  }

  // 72: ЦУНДЕРЕ (Прищуренные розовые глазки, хмурые бровки, сильный румянец)
  if (shape == EYE_ANI_TSUNDERE) {
    int brow = (int)(sinf(t / 240.0f) * 2.0f);
    display.fillRoundRect(lx - 42, ly - 26, 84, 56, 20, C_PINK);
    display.fillRoundRect(rx - 42, ry - 26, 84, 56, 20, C_PINK);
    display.fillCircle(lx + px, ly + py, 18, C_PURPLE);
    display.fillCircle(rx + px, ry + py, 18, C_PURPLE);
    display.fillCircle(lx - 7 + px, ly - 7 + py, 7, C_WHITE);
    display.fillCircle(rx - 7 + px, ry - 7 + py, 7, C_WHITE);
    for (int b = 0; b < 5; b++) {
      display.drawLine(lx - 38, ly - 44 + b + brow, lx + 38, ly - 28 + b, C_YELLOW);
      display.drawLine(rx - 38, ry - 28 + b, rx + 38, ry - 44 + b + brow, C_YELLOW);
    }
    drawAnimeMuzzleAndBlush(C_RED, C_YELLOW, false);
    return true;
  }

  // 73: СЕЙЛОР-ЛУНА (Мерцающий полумесяц на лбу, сапфировые глаза со звёздами)
  if (shape == EYE_ANI_SAILOR) {
    int moonGlow = ((t / 280) % 2 == 0) ? 1 : 0;
    display.fillCircle(120, 28, 16 + moonGlow, C_YELLOW);
    display.fillCircle(120, 22, 13 + moonGlow, C_BG);
    display.fillCircle(lx, ly + 4, 46, C_BLUE);
    display.fillCircle(rx, ry + 4, 46, C_BLUE);
    display.fillCircle(lx + px, ly + 4 + py, 26, C_CYAN);
    display.fillCircle(rx + px, ry + 4 + py, 26, C_CYAN);
    drawStarShape(lx - 10 + px, ly - 8 + py, 12, C_WHITE);
    drawStarShape(rx - 10 + px, ry - 8 + py, 12, C_WHITE);
    drawEyelashes(lx, ly + 4, 44, 44, true, C_YELLOW);
    drawEyelashes(rx, ry + 4, 44, 44, false, C_YELLOW);
    drawAnimeMuzzleAndBlush(C_PINK, C_WHITE, false);
    return true;
  }

  // 74: ЗВЁЗДНЫЙ ВОСТОРГ (Гигантские золотые звёзды в глазах)
  if (shape == EYE_ANI_STARJOY) {
    int p = (int)(sinf(t / 190.0f) * 4.0f);
    drawStarShape(lx, ly - 6, 48 + p, C_YELLOW);
    drawStarShape(rx, ry - 6, 48 + p, C_YELLOW);
    drawStarShape(lx, ly - 6, 22, C_PINK);
    drawStarShape(rx, ry - 6, 22, C_PINK);
    drawStarShape(lx, ly - 6, 10, C_WHITE);
    drawStarShape(rx, ry - 6, 10, C_WHITE);
    drawAnimeMuzzleAndBlush(C_PINK, C_YELLOW, true);
    return true;
  }

  // 75: СОННАЯ СОНЯ (Лавандовые полуприкрытые веки и пузырь сна)
  if (shape == EYE_ANI_SLEEPY) {
    display.fillRoundRect(lx - 42, ly - 36, 84, 72, 32, C_PURPLE);
    display.fillRoundRect(rx - 42, ry - 36, 84, 72, 32, C_PURPLE);
    display.fillRect(lx - 46, ly - 40, 92, 38, C_BG);
    display.fillRect(rx - 46, ry - 40, 92, 38, C_BG);
    display.fillRoundRect(lx - 42, ly - 4, 84, 7, 3, 0xF8B2);
    display.fillRoundRect(rx - 42, ry - 4, 84, 7, 3, 0xF8B2);
    int bubR = 12 + abs((int)(sinf(t / 450.0f) * 8.0f));
    display.drawCircle(152, 178, bubR, C_CYAN);
    display.fillCircle(148, 174, 3, C_WHITE);
    drawAnimeMuzzleAndBlush(C_PINK, 0xF8B2, false);
    return true;
  }

  // 76: КУДЕРЕ (Ледяная принцесса: бирюзовые глаза с мерцающими бликами)
  if (shape == EYE_ANI_KUUDERE) {
    int glint = ((t / 300) % 2 == 0) ? 1 : 0;
    display.fillRoundRect(lx - 42, ly - 44, 84, 88, 34, C_CYAN);
    display.fillRoundRect(rx - 42, ry - 44, 84, 88, 34, C_CYAN);
    display.fillCircle(lx + px, ly + py, 24, C_BLUE);
    display.fillCircle(rx + px, ry + py, 24, C_BLUE);
    display.fillCircle(lx - 11 + px, ly - 12 + py, 10 + glint, C_WHITE);
    display.fillCircle(rx - 11 + px, ry - 12 + py, 10 + glint, C_WHITE);
    display.fillCircle(lx + 11 + px, ly + 11 + py, 5, C_WHITE);
    display.fillCircle(rx + 11 + px, ry + 11 + py, 5, C_WHITE);
    display.drawFastHLine(104, 184, 32, C_CYAN);
    display.drawFastHLine(104, 185, 32, C_CYAN);
    return true;
  }

  // 77: ВЛЮБЛЁННАЯ (ДОКИ-ДОКИ — пульсирующие алые сердца в глазах)
  if (shape == EYE_ANI_DOKIDOKI) {
    int hr = 42 + (int)(sinf(t / 210.0f) * 5.0f);
    drawHeartShape(lx, ly - 8, hr, C_RED);
    drawHeartShape(rx, ry - 8, hr, C_RED);
    drawHeartShape(lx, ly - 8, 20, C_PINK);
    drawHeartShape(rx, ry - 8, 20, C_PINK);
    display.fillCircle(lx - 12, ly - 18, 7, C_WHITE);
    display.fillCircle(rx - 12, ry - 18, 7, C_WHITE);
    drawAnimeMuzzleAndBlush(C_PINK, C_RED, true);
    return true;
  }

  // 78: СМУЩЁННАЯ (УВУ >_< с розовыми щёчками и капелькой)
  if (shape == EYE_ANI_UWU_SHY) {
    for (int k = -4; k <= 4; k++) {
      display.drawLine(lx - 34, ly - 24 + k, lx + 28, ly + k, 0xF8B2);
      display.drawLine(lx + 28, ly + k, lx - 34, ly + 24 + k, 0xF8B2);
      display.drawLine(rx + 34, ry - 24 + k, rx - 28, ry + k, 0xF8B2);
      display.drawLine(rx - 28, ry + k, rx + 34, ry + 24 + k, 0xF8B2);
    }
    int dropY = 44 + ((t / 40) % 24);
    display.fillCircle(216, dropY, 8, C_CYAN);
    display.fillTriangle(208, dropY, 224, dropY, 216, dropY - 14, C_CYAN);
    drawAnimeMuzzleAndBlush(C_RED, C_PINK, true);
    return true;
  }

  // 79: АЙДОЛ-ЗВЕЗДА (Игривое подмигивание, заколка-звезда и изумрудно-розовый глаз)
  if (shape == EYE_ANI_IDOL_WINK) {
    int sp = (int)(sinf(t / 210.0f) * 2.0f);
    drawStarShape(34, 34, 18 + sp, C_YELLOW);
    display.fillCircle(lx, ly, 46, C_GREEN);
    display.fillCircle(lx + px, ly + py, 24, C_BG);
    drawStarShape(lx - 10 + px, ly - 10 + py, 12, C_WHITE);
    drawEyelashes(lx, ly, 44, 44, true, C_PINK);
    for (int tLine = -4; tLine <= 4; tLine++) display.drawCircle(rx, ry + 14 + tLine, 38, C_PINK);
    display.fillRect(rx - 44, ry + 16, 88, 44, C_BG);
    drawAnimeMuzzleAndBlush(C_PINK, C_YELLOW, true);
    return true;
  }

  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 10.2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 10.3 ИЗ 25: ГЛАВНАЯ ФУНКЦИЯ ОТРИСОВКИ ГЛАЗ И ОВЕРЛЕИ
// =========================================================================
void drawUltraProEye(Eye& e, bool isLeft) {
  int cx = (int)e.x;
  int cy = (int)e.y;
  int w = (int)e.w;
  int h = (int)(e.h * (1.0f - e.blinkFactor));
  if (h < 4) h = 4;

  if (e.shape >= 0 && e.shape <= 79) {
    if (!isLeft) return;
    int lx = (int)leftEye.x;
    int ly = (int)leftEye.y;
    int rx = (int)rightEye.x;
    int ry = (int)rightEye.y;
    uint16_t col = leftEye.color;

    // Для Мультяшки (60..69) моргание обрабатывается внутри функции поверх цветного фона, без чёрной вспышки!
    if (e.shape >= 60 && e.shape <= 69) {
      drawSpecialEyesPairPart5_Cartoons(e.shape, lx, ly, rx, ry);
      return;
    }

    if (leftEye.blinkFactor > 0.72f) {
      display.fillRoundRect(lx - 42, ly - 5, 84, 10, 5, col);
      display.fillRoundRect(rx - 42, ry - 5, 84, 10, 5, col);
      return;
    }

    if (e.shape <= 16) drawSpecialEyesPairPart1(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 29) drawSpecialEyesPairPart2(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 49) drawSpecialEyesPairPart3(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 59) drawSpecialEyesPairPart4(e.shape, lx, ly, rx, ry, col);
    else drawSpecialEyesPairPart6_Anime(e.shape, lx, ly, rx, ry);
    return;
  }

  if (e.shape == EYE_SLEEP) {
    for (int tLine = -3; tLine <= 3; tLine++) display.drawCircle(cx, cy - 12 + tLine, 34, e.color);
    display.fillRect(cx - 42, cy - 52, 84, 42, C_BG);
    if (!isLeft) display.drawBitmap(cx + 22, cy - 58, bmp_zzz, 16, 16, C_LIGHT);
    return;
  }

  int x0 = cx - w / 2;
  int y0 = cy - h / 2;
  display.fillRoundRect(x0, y0, w, h, (int)e.radius, e.color);
  if (h > 26) display.fillCircle(cx - w / 5, cy - h / 5, 7, C_WHITE);
}

void applyMood(int persIndex, int subIndex) {
  if (persIndex < 0) persIndex = 0;
  if (persIndex >= TOTAL_CHARS) persIndex = 0;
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

  nextMoodChangeTime = millis() + random(12000, 24000);
}

void playPartyMelody() {
  const int n[] = { 523, 659, 784, 1047, 784, 1047, 1319 };
  const int d[] = { 70, 70, 70, 110, 70, 70, 180 };
  playMelodyArr(n, d, 7);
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
// КОНЕЦ БЛОКА 10.3 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 11 (ЧАСТЬ 1) ИЗ 25: ПОРТАЛ НАСТРОЙКИ WI-FI
// =========================================================================
#define CONFIG_AP_SSID "KotBaton-Setup"
#define CONFIG_AP_PASS "12345678"
bool inConfigMode = false;
String scannedNetworksHtml = "";
unsigned long configPortalStartTime = 0;
const unsigned long CONFIG_PORTAL_TIMEOUT_MS = 90000UL; // 1.5 минуты (90 сек)

String htmlEscape(const String& s) {
  String out;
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
  bool ok = false;
  if (http.begin(client, checkUrl)) {
    int code = http.GET();
    http.end();
    if (code == 204) ok = true;
  }
  client.stop();
  return ok;
}

void drawConfigPortalScreen(int secLeft) {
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
  display.setCursor(18, 62);
  display.print("Wi-Fi SSID:");

  display.setTextSize(2);
  display.setTextColor(C_YELLOW, C_DARK_CARD);
  display.setCursor(18, 76);
  display.print("KotBaton-Setup");

  display.setTextSize(1);
  display.setTextColor(C_LIGHT, C_DARK_CARD);
  display.setCursor(18, 106);
  display.print("Password:");

  display.setTextSize(2);
  display.setTextColor(C_WHITE, C_DARK_CARD);
  display.setCursor(18, 120);
  display.print("12345678");

  display.setTextSize(2);
  display.setTextColor(C_CYAN, C_DARK_CARD);
  display.setCursor(18, 154);
  display.print("192.168.4.1");

  display.drawFastHLine(16, 182, 208, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(18, 204);
  if (WiFi.softAPgetStationNum() > 0) {
    u8g2_for_adafruit_gfx.print("Телефон подключен...");
  } else {
    u8g2_for_adafruit_gfx.print("Офлайн через: " + String(secLeft) + " с");
  }
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(18, 222);
  u8g2_for_adafruit_gfx.print("Тап — сразу офлайн");

  display.setTextSize(1);
  pushFrame();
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
// НАЧАЛО БЛОКА 11 (ЧАСТЬ 2) ИЗ 25: ПОДКЛЮЧЕНИЕ WI-FI И ЭКРАН IP-АДРЕСА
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

  configPortalStartTime = millis();
  drawConfigPortalScreen(CONFIG_PORTAL_TIMEOUT_MS / 1000);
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
    unsigned long waitLimit = silentBackground ? 4000UL : 8500UL;
    while (WiFi.status() != WL_CONNECTED && millis() - st < waitLimit) delay(150);
    if (WiFi.status() == WL_CONNECTED) return true;
    WiFi.disconnect(true);
    delay(100);
  }

  // В фоновом режиме не запускаем тяжёлое сканирование всех сетей, чтобы интерфейс не тормозил
  if (silentBackground) {
    isOfflineMode = true;
    WiFi.mode(WIFI_OFF);
    return false;
  }

  display.fillScreen(C_BG);
  display.setFont(NULL);
  display.setTextSize(2);
  display.setTextColor(C_YELLOW, C_BG);
  display.setCursor(36, 112);
  display.print("Scan Wi-Fi...");
  display.setTextSize(1);
  pushFrame();

  int n = WiFi.scanNetworks();

  if (n <= 0) {
    isOfflineMode = true;
    WiFi.mode(WIFI_OFF);
    display.fillScreen(C_BG);
    display.setFont(NULL);
    display.setTextSize(2);
    display.setTextColor(C_ORANGE, C_BG);
    display.setCursor(44, 112);
    display.print("Offline mode");
    display.setTextSize(1);
    pushFrame();
    delay(900);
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

  if (!wifiSsid.isEmpty()) {
    isOfflineMode = true;
    WiFi.mode(WIFI_OFF);
    display.fillScreen(C_BG);
    display.setFont(NULL);
    display.setTextSize(2);
    display.setTextColor(C_ORANGE, C_BG);
    display.setCursor(44, 112);
    display.print("Offline mode");
    display.setTextSize(1);
    pushFrame();
    delay(800);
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
// КОНЕЦ БЛОКА 11 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 12 ИЗ 25: ПОГОДА, ВОЗДУХ, МАГНИТНЫЕ БУРИ КР И КУРСЫ ЦБ РФ
// =========================================================================
String gigaAccessToken = "";
unsigned long gigaTokenExpires = 0;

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
bool weatherLoadedOnce = false;

struct ForecastDay { String dayName; int temp; String iconType; };
ForecastDay fcast[3];

float rateUsdRub = 0.0f;
float rateEurRub = 0.0f;
float rateCnyRub = 0.0f;
bool ratesLoadedOnce = false;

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
  if (ESP.getMaxAllocHeap() < 12000) return "";
  clearSoundQueue();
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
    http.addHeader("User-Agent", "KotBatonESP32/7.6");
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
    if (JSON.typeof_(data) != "undefined") {
      if (JSON.typeof_(data["current"]) == "object") {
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

      struct tm t;
      getFastLocalTime(&t);
      const char* days[] = { "Вс", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб" };
      if (JSON.typeof_(data["daily"]) == "object") {
        JSONVar daily = data["daily"];
        if (JSON.typeof_(daily["temperature_2m_max"]) == "array" && JSON.typeof_(daily["weather_code"]) == "array") {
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
  weatherLoadedOnce = true;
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
  ratesLoadedOnce = true;
}
// =========================================================================
// КОНЕЦ БЛОКА 12 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 13.1 ИЗ 25: ЗАПРОСЫ К НЕЙРОСЕТЯМ ИИ (Z.AI, GIGACHAT, DEEPSEEK, QWEN)
// =========================================================================
String parseApiErrorMessage(const String& payload, int httpCode) {
  JSONVar errObj = JSON.parse(payload);
  if (JSON.typeof_(errObj) != "undefined") {
    if (JSON.typeof_(errObj["error"]) == "object" && JSON.typeof_(errObj["error"]["message"]) == "string") {
      String msg = (const char*)errObj["error"]["message"];
      if (msg.length() > 90) msg = msg.substring(0, 90) + "...";
      return "HTTP " + String(httpCode) + ": " + msg;
    }
    if (JSON.typeof_(errObj["message"]) == "string") {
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
  (void)timeoutMs;
  if (gigaAccessToken.length() > 20 && millis() < gigaTokenExpires) return true;
  if (aiApiKey.isEmpty()) { lastAiError = "Пустой ключ GigaChat"; return false; }
  if (ESP.getMaxAllocHeap() < 12000) { lastAiError = "Мало RAM (" + String(ESP.getMaxAllocHeap()) + ")"; return false; }

  clearSoundQueue();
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
      if (JSON.typeof_(resp["access_token"]) == "string") {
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
  (void)maxTokens;
  unsigned long now = millis();
  if (isOfflineMode) { lastAiError = "Автономный режим (без Wi-Fi)"; return ""; }
  if (WiFi.status() != WL_CONNECTED) { lastAiError = "Нет Wi-Fi"; return ""; }
  if (aiApiKey.isEmpty()) { lastAiError = "API-ключ не задан"; return ""; }
  if (ESP.getMaxAllocHeap() < 12000) {
    lastAiError = "Мало RAM (" + String(ESP.getMaxAllocHeap()) + " Б)";
    return "";
  }
  if (!bypassCooldown && lastAiCallTime != 0 && now - lastAiCallTime < 2000UL) return "";
  lastAiCallTime = now;

  clearSoundQueue();
  int safeTimeout = constrain(timeoutMs, 25000, 35000);
  String dot = ".";
  String apiHost = "", apiPath = "", apiModel = "";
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
    http.addHeader("User-Agent", "KotBatonESP32/7.6");
    http.addHeader("Connection", "close");
    http.addHeader("Authorization", authHeader);

    JSONVar body;
    body["model"] = apiModel;
    body["messages"][0]["role"] = "user";
    body["messages"][0]["content"] = prompt;
    body["temperature"] = 0.85;
    body["max_tokens"] = 512;
    if (aiProvider == 0 && !allowThinking) {
      body["thinking"]["type"] = "disabled";
    }

    int code = http.POST(JSON.stringify(body));
    String payload = http.getString();
    http.end();
    client.stop();

    if (code == 200) {
      JSONVar resp = JSON.parse(payload);
      if (JSON.typeof_(resp["choices"]) == "array" && resp["choices"].length() > 0) {
        String result = "";
        if (JSON.typeof_(resp["choices"][0]["message"]["content"]) == "string") {
          result = (const char*)resp["choices"][0]["message"]["content"];
        }
        result.trim();
        if (result.isEmpty() && JSON.typeof_(resp["choices"][0]["message"]["reasoning_content"]) == "string") {
          result = (const char*)resp["choices"][0]["message"]["reasoning_content"];
        }
        int tStart = result.indexOf("<think>");
        int tEnd = result.indexOf("</think>");
        if (tStart >= 0 && tEnd > tStart) {
          result.remove(tStart, (tEnd + 8) - tStart);
        }
        result.trim();
        if (result.isEmpty()) { lastAiError = "Пустой ответ ИИ"; return ""; }
        if (!allowThinking) {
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
      lastAiError = (code < 0) ? ("Таймаут " + apiHost + " (" + String(code) + ")") : parseApiErrorMessage(payload, code);
      if (code == 401 && aiProvider == 3) gigaAccessToken = "";
    }
  } else {
    lastAiError = "Ошибка HTTPS";
  }
  return "";
}
// =========================================================================
// КОНЕЦ БЛОКА 13.1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 13.2 ИЗ 25: 30 ШУТОК И ГЕНЕРАТОР АНЕКДОТОВ ИИ
// =========================================================================
const char* const offlineThoughtsList[30] PROGMEM = {
  "Заряд 100%, усы на месте, мурчание в норме!",
  "Людям утром нужен кофе, а мне — чистые 3.3 Вольта и вискас.",
  "Не забудь покормить котика на 5-м экране — он уже намекает!",
  "Я не завис, я провожу плановый тыгыдык по байтам.",
  "Мечтаю об электромышках, стабильном пинге и миске данных.",
  "Мой процессор сейчас теплее, чем твой утренний эспрессо!",
  "Когда я молчу — я считаю курс юаня и смысл бытия.",
  "У меня 8 характеров и 80 глаз. А какое настроение у тебя?",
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
  clearSoundQueue();
  lastAiError = "";
  if (currentPage == 5) {
    aiThought = "Подбираю анекдот...";
    display.fillScreen(C_BG);
    drawAiThoughtPage();
    pushFrame();
  }
  const char* themes[] = {
    "роботов и код", "котиков и питомцев", "гаджеты и интернет", "кофе и работу",
    "погоду и космос", "повседневный юмор", "вкусную рыбку", "сказки и фантастику"
  };
  String prompt = "Придумай 1 остроумный, добрый короткий анекдот или шутку про " + String(themes[random(0, 8)]) +
                  " от лица милого настольного робота Кота-Батона. Без пошлости и грубости. 1-2 коротких предложения без смайлов.";
  String reply = askAiAssistant(prompt, 25000, true, 180, false);
  clearSoundQueue();
  bool hasCyr = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);
  if (hasCyr && reply.length() >= 8) {
    aiThought = reply;
  } else {
    aiThought = String(FPSTR(offlineThoughtsList[getNextUniqueThoughtIdx()]));
  }
  if (currentPage == 5) playHappySound();
}
// =========================================================================
// КОНЕЦ БЛОКА 13.2 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 14 ИЗ 25: ЭКРАН 5 (АНЕКДОТ И ШУТКА ОТ ИИ С АВТОПРОКРУТКОЙ)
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

  int scrollOffset = 0;
  unsigned long scrollDurationMs = (unsigned long)maxScrollPx * 45UL;
  if (maxScrollPx > 0) {
    unsigned long cycleMs = 2500UL + scrollDurationMs + 2500UL;
    unsigned long phase = (now - aiPageOpenedTime) % cycleMs;
    if (phase < 2500UL) scrollOffset = 0;
    else if (phase < 2500UL + scrollDurationMs) scrollOffset = (int)(((phase - 2500UL) * (unsigned long)maxScrollPx) / scrollDurationMs);
    else scrollOffset = maxScrollPx;
  }

  unsigned long pageTimeout = max(45000UL, scrollDurationMs + 10000UL);
  if (now - aiPageOpenedTime > pageTimeout) {
    aiPageOpenedTime = 0;
    currentPage = 0;
    triggerNextUniqueMoodAndChar();
    return;
  }

  display.fillScreen(C_BG);
  display.fillRoundRect(8, 8, 224, 34, 10, C_DARK_CARD);
  display.drawRoundRect(8, 8, 224, 34, 10, C_CYAN);

  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(18, 31);
  u8g2_for_adafruit_gfx.print(isOfflineMode ? "ШУТКА ОТ КОТА" : "АНЕКДОТ ОТ ИИ");

  display.fillRoundRect(8, 48, 224, 152, 12, C_DARK_CARD);
  display.drawRoundRect(8, 48, 224, 152, 12, C_BLUE);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  drawWrappedUtf8Scrolled(aiThought, 15, 72, 204, lineHeight, scrollOffset, 66, 195);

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
    u8g2_for_adafruit_gfx.print("1 тап — новый анекдот");
  } else {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(14, 226);
    u8g2_for_adafruit_gfx.print("1 тап — новый анекдот");
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 14 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 15 ИЗ 25: ЭКРАН 1 (ЧАСЫ И МИРОВОЕ ВРЕМЯ) И ЭКРАН 6 (КАЛЕНДАРЬ)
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
  struct tm t;

  if (!getFastLocalTime(&t)) {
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
    time_t now = time(nullptr);
    struct tm utcTm;
    gmtime_r(&now, &utcTm);
    int mskH = (utcTm.tm_hour + 3) % 24;
    int tyoH = (utcTm.tm_hour + 9) % 24;

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(45, 28);
    u8g2_for_adafruit_gfx.print("МИРОВОЕ ВРЕМЯ");

    display.fillRoundRect(10, 42, 220, 76, 12, C_DARK_CARD);
    display.drawRoundRect(10, 42, 220, 76, 12, C_CYAN);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(22, 64);
    u8g2_for_adafruit_gfx.print("МОСКВА (UTC+3)");
    char mskBuf[16];
    snprintf(mskBuf, sizeof(mskBuf), "%02d:%02d:%02d", mskH, utcTm.tm_min, utcTm.tm_sec);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(22, 102);
    u8g2_for_adafruit_gfx.print(mskBuf);

    display.fillRoundRect(10, 128, 220, 76, 12, C_DARK_CARD);
    display.drawRoundRect(10, 128, 220, 76, 12, C_PINK);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
    u8g2_for_adafruit_gfx.setCursor(22, 150);
    u8g2_for_adafruit_gfx.print("ТОКИО (UTC+9)");
    char tyoBuf[16];
    snprintf(tyoBuf, sizeof(tyoBuf), "%02d:%02d:%02d", tyoH, utcTm.tm_min, utcTm.tm_sec);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(22, 188);
    u8g2_for_adafruit_gfx.print(tyoBuf);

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
  struct tm tNow;
  getFastLocalTime(&tNow);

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
// КОНЕЦ БЛОКА 15 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 16 ИЗ 25: ЭКРАН 2 (ПОГОДА — 5 ВКЛАДОК)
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
    // 0: СЕЙЧАС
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
    // 1: МЕТЕОСТАНЦИЯ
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
    // 4: МАГНИТНЫЕ БУРИ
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
  u8g2_for_adafruit_gfx.setCursor(12, 228);
  u8g2_for_adafruit_gfx.print("1т:вкладка • 2т:обнов.");
}
// =========================================================================
// КОНЕЦ БЛОКА 16 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 17.1 ИЗ 25: ЭКРАН 11 (ИГРА КАМЕНЬ-НОЖНИЦЫ-БУМАГА)
// =========================================================================
int rpsChoice = -1; // -1 = стартовая заставка ожидания (игра не начинается сама)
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
// =========================================================================
// КОНЕЦ БЛОКА 17.1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 17.2А ИЗ 25: ТАМАГОЧИ-КОТ (ЛОГИКА И ПАМЯТЬ NVS)
// =========================================================================
int catFood   = 80;   // Сытость (0..100%)
int catMood   = 80;   // Настроение / игра (0..100%)
int catEnergy = 85;   // Бодрость / сон (0..100%)
int catXp     = 0;    // Опыт дружбы (каждые 100 XP = +1 LVL)
bool catSleeping = false;

unsigned long lastCatTick = 0;
unsigned long catFeedAnimUntil  = 0;
unsigned long catPlayAnimUntil  = 0;
unsigned long catLevelUpUntil   = 0;
String catStatusMsg = "";
unsigned long catMsgUntil = 0;

void loadTamagotchiCat() {
  prefs.begin("kotbaton", true);
  catFood   = prefs.getInt("t_food", 80);
  catMood   = prefs.getInt("t_mood", 80);
  catEnergy = prefs.getInt("t_ener", 85);
  catXp     = prefs.getInt("t_xp", 0);
  prefs.end();
}

void saveTamagotchiCat(bool force = false) {
  static unsigned long lastCatSave = 0;
  static int sFood = -1, sMood = -1, sEner = -1, sXp = -1;
  if (!force && catFood == sFood && catMood == sMood && catEnergy == sEner && catXp == sXp) return;
  if (!force && millis() - lastCatSave < 15000UL) return;

  lastCatSave = millis();
  sFood = catFood; sMood = catMood; sEner = catEnergy; sXp = catXp;

  prefs.begin("kotbaton", false);
  prefs.putInt("t_food", catFood);
  prefs.putInt("t_mood", catMood);
  prefs.putInt("t_ener", catEnergy);
  prefs.putInt("t_xp", catXp);
  prefs.end();
}

void addCatXp(int pts) {
  int oldLvl = 1 + (catXp / 100);
  catXp += pts;
  int newLvl = 1 + (catXp / 100);
  if (newLvl > oldLvl) {
    catLevelUpUntil = millis() + 3000UL;
    playSecretMelody();
  }
}

void feedTamagotchiCat() {
  catSleeping = false;
  if (catFood >= 100) {
    catStatusMsg = "Мур! Я уже сытый!";
    catMsgUntil = millis() + 2000UL;
    playTapSound();
    return;
  }
  catFood   = min(100, catFood + 25);
  catMood   = min(100, catMood + 5);
  addCatXp(15);
  catFeedAnimUntil = millis() + 2400UL;
  catStatusMsg = "+25% Вкусная рыбка!";
  catMsgUntil = millis() + 2400UL;
  playLevelUpMelody();
  saveTamagotchiCat(true);
}

void playTamagotchiCat() {
  catSleeping = false;
  if (catEnergy < 15) {
    catStatusMsg = "Устал, хочу спать...";
    catMsgUntil = millis() + 2000UL;
    playTapSound();
    return;
  }
  catMood   = min(100, catMood + 25);
  catEnergy = max(0, catEnergy - 6);
  catFood   = max(0, catFood - 4);
  addCatXp(20);
  catPlayAnimUntil = millis() + 2600UL;
  catStatusMsg = "Ура! Игра с клубком!";
  catMsgUntil = millis() + 2400UL;
  playMusicMelody();
  saveTamagotchiCat(true);
}

void toggleSleepTamagotchiCat() {
  catSleeping = !catSleeping;
  if (catSleeping) {
    catEnergy = min(100, catEnergy + 20);
    addCatXp(15);
    catStatusMsg = "Котик уснул: Zzz...";
  } else {
    catEnergy = min(100, catEnergy + 10);
    catStatusMsg = "Котик бодр и весел!";
  }
  catMsgUntil = millis() + 2200UL;
  playHappySound();
  saveTamagotchiCat(true);
}

void updateTamagotchiCat() {
  unsigned long now = millis();
  if (now - lastCatTick < 300000UL) return;
  lastCatTick = now;

  if (catSleeping || isSilentNightTime()) {
    catEnergy = min(100, catEnergy + 8);
    catFood   = max(0, catFood - 1);
  } else {
    catFood   = max(0, catFood - 2);
    catMood   = max(0, catMood - 2);
    catEnergy = max(0, catEnergy - 2);
  }
  saveTamagotchiCat(false);
}
// =========================================================================
// КОНЕЦ БЛОКА 17.2А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 17.2Б ИЗ 25: ОТРИСОВКА КРУПНОЙ МОРДОЧКИ ТАМАГОЧИ-КОТА (240x240)
// =========================================================================
void drawTamagotchiCatPage() {
  unsigned long now = millis();
  int level = 1 + (catXp / 100);
  display.fillScreen(C_BG);

  // Шапка и полоса XP
  display.fillRoundRect(6, 4, 228, 24, 6, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(now < catLevelUpUntil ? C_YELLOW : C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(14, 21);
  if (now < catLevelUpUntil) {
    u8g2_for_adafruit_gfx.print("НОВЫЙ УРОВЕНЬ! LVL "); u8g2_for_adafruit_gfx.print(level);
  } else {
    u8g2_for_adafruit_gfx.print("КОТ-БАТОН • LVL "); u8g2_for_adafruit_gfx.print(level);
  }

  int xpProg = map(catXp % 100, 0, 100, 0, 228);
  display.fillRect(6, 29, xpProg, 3, C_GREEN);

  bool isHungry = (catFood < 35);
  bool isSad    = (catMood < 35);
  bool isSleepy = (catSleeping || catEnergy < 30 || isSilentNightTime());

  // Разноцветная шерсть кота в зависимости от уровня и состояния
  uint16_t furPalette[6] = { C_ORANGE, C_EYE_GOLD, C_CYAN, 0xF8B2, C_GREEN, C_PURPLE };
  uint16_t furCol = isSleepy ? C_BLUE : furPalette[(level - 1) % 6];
  uint16_t earInner = C_PINK;

  // МАКСИМАЛЬНО КРУПНАЯ МОРДОЧКА КОТА НА ВЕСЬ ЭКРАН (центр X=120, Y=124)
  int cx = 120, cy = 124;
  int bobY = (!isSleepy) ? (int)(sin(now / 420.0f) * 3.0f) : 0;
  cy += bobY;

  // Пушистые ушки с розовыми раковинами (опускаются, если грустит или хочет спать)
  if (isSad || isSleepy) {
    display.fillTriangle(26, cy - 32, 48, cy - 58, 86, cy - 42, furCol);
    display.fillTriangle(36, cy - 35, 50, cy - 50, 76, cy - 40, earInner);
    display.fillTriangle(214, cy - 32, 192, cy - 58, 154, cy - 42, furCol);
    display.fillTriangle(204, cy - 35, 190, cy - 50, 164, cy - 40, earInner);
  } else {
    display.fillTriangle(32, cy - 30, 50, cy - 78, 90, cy - 44, furCol);
    display.fillTriangle(42, cy - 34, 52, cy - 66, 78, cy - 42, earInner);
    display.fillTriangle(208, cy - 30, 190, cy - 78, 150, cy - 44, furCol);
    display.fillTriangle(198, cy - 34, 188, cy - 66, 162, cy - 42, earInner);
  }

  // Крупная голова
  display.fillRoundRect(34, cy - 44, 172, 112, 46, furCol);
  display.drawRoundRect(34, cy - 44, 172, 112, 46, C_WHITE);

  // Светлая мордочка-щёчки
  display.fillCircle(104, cy + 28, 22, C_WHITE);
  display.fillCircle(136, cy + 28, 22, C_WHITE);
  display.fillEllipse(64, cy + 16, 15, 8, C_PINK);
  display.fillEllipse(176, cy + 16, 15, 8, C_PINK);

  // Усы
  display.drawLine(10, cy + 6, 44, cy + 12, C_WHITE);
  display.drawLine(10, cy + 22, 44, cy + 20, C_WHITE);
  display.drawLine(230, cy + 6, 196, cy + 12, C_WHITE);
  display.drawLine(230, cy + 22, 196, cy + 20, C_WHITE);

  // Глаза кота
  int lx = 84, rx = 156, ey = cy - 10;
  if (now < catFeedAnimUntil || now < catPlayAnimUntil) {
    for (int t = -3; t <= 3; t++) {
      display.drawLine(lx - 18, ey + 6 + t, lx, ey - 12 + t, C_BG);
      display.drawLine(lx, ey - 12 + t, lx + 18, ey + 6 + t, C_BG);
      display.drawLine(rx - 18, ey + 6 + t, rx, ey - 12 + t, C_BG);
      display.drawLine(rx, ey - 12 + t, rx + 18, ey + 6 + t, C_BG);
    }
  } else if (isSleepy) {
    display.fillRoundRect(lx - 18, ey - 2, 36, 5, 2, C_BG);
    display.fillRoundRect(rx - 18, ey - 2, 36, 5, 2, C_BG);
    display.drawBitmap(198, cy - 58 - ((now / 350) % 10), bmp_zzz, 16, 16, C_CYAN);
  } else if (isHungry || isSad) {
    display.fillCircle(lx, ey, 20, C_WHITE);
    display.fillCircle(rx, ey, 20, C_WHITE);
    display.fillCircle(lx, ey + 4, 12, C_BLUE);
    display.fillCircle(rx, ey + 4, 12, C_BLUE);
    display.fillCircle(lx - 5, ey - 4, 5, C_WHITE);
    display.fillCircle(rx - 5, ey - 4, 5, C_WHITE);
  } else {
    bool blink = ((now % 3800) < 130);
    if (blink) {
      display.fillRoundRect(lx - 18, ey - 2, 36, 5, 2, C_BG);
      display.fillRoundRect(rx - 18, ey - 2, 36, 5, 2, C_BG);
    } else {
      int lookX = (int)(sin(now / 900.0f) * 5.0f);
      display.fillCircle(lx, ey, 20, C_WHITE);
      display.fillCircle(rx, ey, 20, C_WHITE);
      display.fillCircle(lx + lookX, ey, 11, C_BG);
      display.fillCircle(rx + lookX, ey, 11, C_BG);
      display.fillCircle(lx - 4 + lookX, ey - 5, 4, C_WHITE);
      display.fillCircle(rx - 4 + lookX, ey - 5, 4, C_WHITE);
    }
  }

  // Розовый носик и ротик
  display.fillTriangle(111, cy + 12, 129, cy + 12, 120, cy + 21, C_RED);
  if (now < catFeedAnimUntil) {
    display.fillCircle(120, cy + 32, 11, C_RED);
    display.fillCircle(120, cy + 35, 7, C_PINK);
    int fx = 186 - ((now / 40) % 34);
    display.fillEllipse(fx, cy + 28, 12, 6, C_CYAN);
    display.fillTriangle(fx + 10, cy + 28, fx + 18, cy + 22, fx + 18, cy + 34, C_CYAN);
  } else if (now < catPlayAnimUntil) {
    display.drawCircle(111, cy + 28, 9, C_BG);
    display.drawCircle(129, cy + 28, 9, C_BG);
    int by = cy + 28 - abs((int)(sin(now / 150.0f) * 24.0f));
    display.fillCircle(206, by, 12, C_PINK);
    display.drawCircle(206, by, 12, C_YELLOW);
  } else if (isHungry || isSad) {
    display.drawCircle(120, cy + 36, 10, C_BG);
  } else {
    display.drawLine(120, cy + 21, 108, cy + 31, C_BG);
    display.drawLine(120, cy + 21, 132, cy + 31, C_BG);
  }

  // Иконка просьбы сбоку, если кот чего-то хочет
  if (now >= catFeedAnimUntil && now >= catPlayAnimUntil && !catSleeping) {
    if (isHungry) {
      display.fillRoundRect(184, 38, 48, 26, 6, C_DARK_CARD);
      display.drawRoundRect(184, 38, 48, 26, 6, C_CYAN);
      display.fillEllipse(204, 51, 9, 5, C_CYAN);
      display.fillTriangle(211, 51, 218, 46, 218, 56, C_CYAN);
    } else if (isSad) {
      display.fillRoundRect(184, 38, 48, 26, 6, C_DARK_CARD);
      display.drawRoundRect(184, 38, 48, 26, 6, C_YELLOW);
      display.fillCircle(208, 51, 8, C_PINK);
      display.drawCircle(208, 51, 8, C_YELLOW);
    } else if (isSleepy) {
      display.fillRoundRect(184, 38, 48, 26, 6, C_DARK_CARD);
      display.drawRoundRect(184, 38, 48, 26, 6, C_PURPLE);
      display.fillCircle(208, 51, 7, C_YELLOW);
      display.fillCircle(211, 49, 6, C_DARK_CARD);
    }
  }

  // 3 компактные цветные шкалы внизу (Еда, Игра, Сон)
  display.drawRect(8, 198, 70, 9, C_CYAN);
  display.fillRect(10, 200, map(catFood, 0, 100, 0, 66), 5, C_CYAN);

  display.drawRect(85, 198, 70, 9, C_YELLOW);
  display.fillRect(87, 200, map(catMood, 0, 100, 0, 66), 5, C_YELLOW);

  display.drawRect(162, 198, 70, 9, C_PINK);
  display.fillRect(164, 200, map(catEnergy, 0, 100, 0, 66), 5, C_PINK);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(10, 228);
  if (now < catMsgUntil) u8g2_for_adafruit_gfx.print(catStatusMsg);
  else if (isHungry)     u8g2_for_adafruit_gfx.print("Хочу кушать! (1 тап)");
  else if (isSad)        u8g2_for_adafruit_gfx.print("Поиграй со мной! (2т)");
  else if (isSleepy)     u8g2_for_adafruit_gfx.print("Хочу спать... (3 тапа)");
  else                   u8g2_for_adafruit_gfx.print("1:Еда  2:Игра  3:Сон");
}
// =========================================================================
// КОНЕЦ БЛОКА 17.2Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 18.1 ИЗ 25: ЭКРАНЫ 12 И 13 (3D-КУБИК D6 И 3D-МОНЕТКА)
// =========================================================================
int diceD6Value = -1; // -1 = стартовая заставка ожидания
bool diceD6Spin = false;
unsigned long diceD6Start = 0;

int coinState = -1; // -1 = стартовая заставка, 0 = ОРЁЛ, 1 = РЕШКА
bool coinSpin = false;
unsigned long coinStart = 0;

void rollDiceD6() {
  diceD6Spin = true;
  diceD6Start = millis();
  diceD6Value = random(1, 7);
}

void drawPip3D(int x, int y, int r, uint16_t mainCol) {
  display.fillCircle(x, y, r, 0x4228);
  display.fillCircle(x, y + 2, r - 2, mainCol);
}

void drawDiceD6Page() {
  unsigned long now = millis();
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(76, 29);
  u8g2_for_adafruit_gfx.print("КУБИК D6");

  int boxX = 60, boxY = 50, boxS = 116;
  display.fillRoundRect(boxX + 6, boxY + 6, boxS, boxS, 18, 0x6B4D);
  display.fillRoundRect(boxX, boxY, boxS, boxS, 18, C_WHITE);
  display.drawRoundRect(boxX, boxY, boxS, boxS, 18, C_CYAN);
  display.drawRoundRect(boxX + 5, boxY + 5, boxS - 10, boxS - 10, 13, 0xDEFB);

  if (diceD6Value < 0) {
    drawPip3D(boxX + 58, boxY + 58, 13, C_CYAN);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(44, 198);
    u8g2_for_adafruit_gfx.print("Готов к броску!");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(32, 228);
    u8g2_for_adafruit_gfx.print("1 тап — бросить D6");
    return;
  }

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

  int c = boxX + 58;
  int l = boxX + 28, r = boxX + 88, t = boxY + 28, b = boxY + 88, m = boxY + 58;
  int dotR = 11;

  if (val == 1 || val == 3 || val == 5) drawPip3D(c, m, dotR, C_RED);
  if (val >= 2) { drawPip3D(l, t, dotR, C_BG); drawPip3D(r, b, dotR, C_BG); }
  if (val >= 4) { drawPip3D(r, t, dotR, C_BG); drawPip3D(l, b, dotR, C_BG); }
  if (val == 6) { drawPip3D(l, m, dotR, C_BG); drawPip3D(r, m, dotR, C_BG); }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  char res[24];
  if (diceD6Spin) snprintf(res, sizeof(res), "Бросаю...");
  else snprintf(res, sizeof(res), "Выпало: %d", val);
  int rw = u8g2_for_adafruit_gfx.getUTF8Width(res);
  u8g2_for_adafruit_gfx.setCursor((240 - rw) / 2, 198);
  u8g2_for_adafruit_gfx.print(res);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(32, 228);
  u8g2_for_adafruit_gfx.print("1 тап — бросить ещё");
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
  u8g2_for_adafruit_gfx.setCursor(80, 29);
  u8g2_for_adafruit_gfx.print("МОНЕТКА");

  int cx = 120, cy = 108, r = 56;
  if (coinState < 0) {
    display.fillRoundRect(cx - r + 4, cy - r + 2, r * 2, r * 2, r, 0xC440);
    display.fillRoundRect(cx - r, cy - r, r * 2, r * 2, r, C_YELLOW);
    display.drawRoundRect(cx - r + 5, cy - r + 5, (r - 5) * 2, (r - 5) * 2, r - 5, 0x9B20);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(0x9B20);
    u8g2_for_adafruit_gfx.setCursor(114, cy + 7);
    u8g2_for_adafruit_gfx.print("?");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(46, 198);
    u8g2_for_adafruit_gfx.print("Орёл или Решка?");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(26, 228);
    u8g2_for_adafruit_gfx.print("1 тап — подбросить");
    return;
  }

  int val = coinState;
  if (coinSpin) {
    if (now - coinStart < 850) {
      val = ((now - coinStart) / 85) % 2;
      static int lastCoinTick = -1;
      if (val != lastCoinTick) { lastCoinTick = val; playNote(700 + val * 250, 16); }
    } else {
      coinSpin = false;
      playHappySound();
    }
  }

  int rx = coinSpin ? (10 + abs((int)(sin(now / 55.0f) * 46.0f))) : r;
  uint16_t rimCol  = (val == 0) ? 0xC440 : 0x8410;
  uint16_t faceCol = (val == 0) ? C_YELLOW : 0xDEFB;
  uint16_t emboss  = (val == 0) ? 0x9B20 : 0x4228;

  display.fillRoundRect(cx - rx + 4, cy - r + 2, rx * 2, r * 2, min(rx, r), rimCol);
  display.fillRoundRect(cx - rx, cy - r, rx * 2, r * 2, min(rx, r), faceCol);
  if (rx > 18) {
    display.drawRoundRect(cx - rx + 5, cy - r + 5, (rx - 5) * 2, (r - 5) * 2, max(4, min(rx - 5, r - 5)), emboss);
  }

  if (!coinSpin || rx > 34) {
    if (val == 0) {
      display.fillTriangle(cx - 11, cy - 32, cx, cy - 42, cx + 11, cy - 32, C_ORANGE);
      display.fillTriangle(cx - 36, cy - 8, cx - 11, cy - 20, cx - 15, cy + 15, emboss);
      display.fillTriangle(cx + 36, cy - 8, cx + 11, cy - 20, cx + 15, cy + 15, emboss);
      display.fillRoundRect(cx - 11, cy - 20, 22, 36, 7, emboss);
      display.fillTriangle(cx - 17, cy + 22, cx, cy + 11, cx + 17, cy + 22, emboss);
      display.fillRoundRect(cx - 6, cy - 11, 12, 15, 3, C_RED);
    } else {
      display.fillCircle(cx, cy - 34, 4, C_ORANGE);
      display.fillRect(cx - 4, cy - 20, 9, 40, emboss);
      display.fillTriangle(cx - 13, cy - 9, cx - 4, cy - 20, cx - 4, cy - 7, emboss);
      display.fillRect(cx - 13, cy + 17, 27, 5, emboss);
      for (int k = -18; k <= 18; k += 9) {
        display.fillCircle(cx - 26 + abs(k) / 3, cy + k, 3, 0x1544);
        display.fillCircle(cx + 26 - abs(k) / 3, cy + k, 3, 0x1544);
      }
    }
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  const char* resTxt = coinSpin ? "Летит..." : ((val == 0) ? "Выпал: ОРЁЛ" : "Выпала: РЕШКА");
  u8g2_for_adafruit_gfx.setForegroundColor(coinSpin ? C_LIGHT : ((val == 0) ? C_YELLOW : C_CYAN));
  int rw = u8g2_for_adafruit_gfx.getUTF8Width(resTxt);
  u8g2_for_adafruit_gfx.setCursor((240 - rw) / 2, 198);
  u8g2_for_adafruit_gfx.print(resTxt);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(26, 228);
  u8g2_for_adafruit_gfx.print("1 тап — подбросить");
}
// =========================================================================
// КОНЕЦ БЛОКА 18.1 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 18.2 ИЗ 25: ЭКРАН 14 (МНОГОГРАННИКИ D12/D20 И ПЕЧЕНЬКА СУДЬБЫ)
// =========================================================================
int polyDiceSides = 20; // 12 или 20
int polyDiceValue = -1; // -1 = стартовая заставка ожидания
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

int fortuneBag[15], fortuneBagPos = 99, lastFortuneIdx = -1;
String getNextUniqueFortune() {
  if (fortuneBagPos >= 15) {
    for (int i = 0; i < 15; i++) fortuneBag[i] = i;
    for (int i = 14; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = fortuneBag[i]; fortuneBag[i] = fortuneBag[j]; fortuneBag[j] = tmp;
    }
    if (fortuneBag[0] == lastFortuneIdx) {
      int tmp = fortuneBag[0]; fortuneBag[0] = fortuneBag[14]; fortuneBag[14] = tmp;
    }
    fortuneBagPos = 0;
  }
  lastFortuneIdx = fortuneBag[fortuneBagPos++];
  return String(FPSTR(cookieFortunes[lastFortuneIdx]));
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
  fortuneText = getNextUniqueFortune();
  fortuneCookieActive = true;
  playSecretMelody();
}

void drawPolyhedronWire(int cx, int cy, int rOuter, int sides, uint16_t edgeCol) {
  int vx[10], vy[10], ix[10], iy[10];
  int rInner = (sides == 20) ? (rOuter * 56) / 100 : (rOuter * 62) / 100;
  for (int i = 0; i < sides; i++) {
    float a = -1.5708f + i * (6.28318f / sides);
    vx[i] = cx + (int)(cosf(a) * rOuter);
    vy[i] = cy + (int)(sinf(a) * rOuter);
    ix[i] = cx + (int)(cosf(a) * rInner);
    iy[i] = cy + (int)(sinf(a) * rInner);
  }
  for (int i = 0; i < sides; i++) {
    int nxt = (i + 1) % sides;
    display.drawLine(vx[i], vy[i], vx[nxt], vy[nxt], edgeCol);
    display.drawLine(vx[i] + 1, vy[i], vx[nxt] + 1, vy[nxt], edgeCol);
    display.drawLine(ix[i], iy[i], ix[nxt], iy[nxt], C_CYAN);
    display.drawLine(vx[i], vy[i], ix[i], iy[i], edgeCol);
    if (sides == 20) display.drawLine(vx[i], vy[i], ix[nxt], iy[nxt], 0x4228);
  }
}

void drawPolyDicePage() {
  unsigned long now = millis();
  display.fillScreen(C_BG);

  if (fortuneCookieActive) {
    display.fillRoundRect(8, 8, 224, 34, 10, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(28, 31);
    u8g2_for_adafruit_gfx.print("ПЕЧЕНЬКА СУДЬБЫ");

    display.fillRoundRect(8, 52, 224, 146, 12, C_DARK_CARD);
    display.drawRoundRect(8, 52, 224, 146, 12, C_ORANGE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    drawWrappedUtf8(fortuneText, 18, 82, 204, 24, 5);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(32, 226);
    u8g2_for_adafruit_gfx.print("1 тап — назад к D20");
    return;
  }

  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PURPLE);
  char title[24];
  snprintf(title, sizeof(title), "ГРАННИК D%d", polyDiceSides);
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(title);
  u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 29);
  u8g2_for_adafruit_gfx.print(title);

  int cx = 120, cy = 120, r = 68;
  display.fillCircle(cx, cy, r - 6, C_DARK_CARD);
  drawPolyhedronWire(cx, cy, r, (polyDiceSides == 20) ? 6 : 5, C_PURPLE);

  if (polyDiceValue < 0) {
    display.setFont(&FreeSansBold18pt7b);
    display.setTextSize(2);
    display.setTextColor(C_CYAN);
    display.setCursor(100, 140);
    display.print("?");
    display.setTextSize(1);
    display.setFont(NULL);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(16, 226);
    u8g2_for_adafruit_gfx.print("1:Бросок • 2:D12/D20");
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

  char vStr[8];
  snprintf(vStr, sizeof(vStr), "%d", val);
  display.setFont(&FreeSansBold18pt7b);
  display.setTextSize(2);
  display.setTextColor((!polyDiceSpin && val == polyDiceSides) ? C_YELLOW : C_WHITE);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(vStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((240 - w) / 2 - 4, 140);
  display.print(vStr);
  display.setTextSize(1);
  display.setFont(NULL);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 226);
  u8g2_for_adafruit_gfx.print("1:Бросок • 2:D12/D20");
}
// =========================================================================
// КОНЕЦ БЛОКА 18.2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 19 ИЗ 25: ЭКРАН 10 (КУРСЫ ВАЛЮТ ЦБ РФ) И ЭКРАН 8 (ФАЗЫ ЛУНЫ)
// =========================================================================
bool pendingRatesUpdate = false;

void drawCurrencyPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 8, 224, 34, 10, C_DARK_CARD);
  display.drawRoundRect(8, 8, 224, 34, 10, C_GREEN);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(52, 31);
  u8g2_for_adafruit_gfx.print("КУРСЫ ЦБ РФ");

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(36, 122);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
    return;
  }

  if (pendingRatesUpdate) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(34, 122);
    u8g2_for_adafruit_gfx.print("Обновляю курсы...");
    return;
  }

  struct RateItem { const char* code; const char* sym; float val; uint16_t col; };
  RateItem items[3] = {
    { "USD", "$", rateUsdRub, C_GREEN },
    { "EUR", "€", rateEurRub, C_CYAN },
    { "CNY", "¥", rateCnyRub, C_YELLOW }
  };

  for (int i = 0; i < 3; i++) {
    int y = 50 + i * 50;
    display.fillRoundRect(10, y, 220, 42, 10, C_DARK_CARD);
    display.drawRoundRect(10, y, 220, 42, 10, items[i].col);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(items[i].col);
    u8g2_for_adafruit_gfx.setCursor(20, y + 28);
    u8g2_for_adafruit_gfx.print(String(items[i].sym) + " " + String(items[i].code));

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    String valStr = (items[i].val > 0.01f) ? (String(items[i].val, 2) + " ₽") : "1т: загрузить";
    int vw = u8g2_for_adafruit_gfx.getUTF8Width(valStr.c_str());
    u8g2_for_adafruit_gfx.setCursor(220 - vw, y + 28);
    u8g2_for_adafruit_gfx.print(valStr);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(28, 226);
  u8g2_for_adafruit_gfx.print("1 тап — обновить курс");
}

void drawMoonPhasePage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 8, 224, 34, 10, C_DARK_CARD);
  display.drawRoundRect(8, 8, 224, 34, 10, C_YELLOW);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(66, 31);
  u8g2_for_adafruit_gfx.print("ФАЗЫ ЛУНЫ");

  struct tm t;
  int y = 2026, m = 12, d = 16;
  if (getFastLocalTime(&t)) {
    y = t.tm_year + 1900; m = t.tm_mon + 1; d = t.tm_mday;
  }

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
  else if (phase < 0.28) phaseName = "Первая четверть";
  else if (phase < 0.47) phaseName = "Растущая Луна";
  else if (phase < 0.53) phaseName = "Полнолуние";
  else if (phase < 0.72) phaseName = "Убывающая Луна";
  else if (phase < 0.78) phaseName = "Третья четверть";
  else phaseName = "Старая Луна";

  int cx = 120, cy = 104, R = 42;
  display.fillCircle(cx, cy, R, 0x2104);
  display.drawCircle(cx, cy, R, C_LIGHT);

  double k = cos(phase * 2.0 * PI);
  for (int dy = -R; dy <= R; dy++) {
    int dxMax = (int)sqrt(R * R - dy * dy);
    int termX = (int)(dxMax * k);
    if (phase <= 0.5) {
      if (dxMax > termX) display.drawFastHLine(cx + termX, cy + dy, dxMax - termX, C_YELLOW);
    } else {
      if (termX > -dxMax) display.drawFastHLine(cx - dxMax, cy + dy, termX + dxMax, C_YELLOW);
    }
  }
  if (illum > 35) {
    display.fillCircle(cx + 12, cy - 10, 6, 0xD5A0);
    display.fillCircle(cx - 10, cy + 12, 5, 0xD5A0);
  }

  display.fillRoundRect(10, 158, 220, 72, 12, C_DARK_CARD);
  display.drawRoundRect(10, 158, 220, 72, 12, C_BLUE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  int pw = u8g2_for_adafruit_gfx.getUTF8Width(phaseName);
  u8g2_for_adafruit_gfx.setCursor((240 - pw) / 2, 185);
  u8g2_for_adafruit_gfx.print(phaseName);

  char stats[36];
  snprintf(stats, sizeof(stats), "Свет: %d%% • День: %d/29", illum, moonAge);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  int sw = u8g2_for_adafruit_gfx.getUTF8Width(stats);
  u8g2_for_adafruit_gfx.setCursor((240 - sw) / 2, 214);
  u8g2_for_adafruit_gfx.print(stats);
}
// =========================================================================
// КОНЕЦ БЛОКА 19 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 20.1 ИЗ 25: БАЗА СОБЫТИЙ 366 ДНЕЙ (ЯНВАРЬ — ИЮНЬ, PROGMEM)
// =========================================================================
const char* const yearEvents366[366] PROGMEM = {
  // ЯНВАРЬ (0..30)
  "ПРАЗДНИК|Новый год и время подарков!", "ЧУДО|День научной фантастики", "ИСТОРИЯ|День рождения соломинки для коктейля", "ОТКРЫТИЕ|День азбуки Брайля",
  "ПРИРОДА|День рождения снежинки", "СОЧЕЛЬНИК|Рождественский сочельник", "ПРАЗДНИК|Рождество Христово", "КИНО|День детского кино и сказок",
  "ТАНЕЦ|День хореографа и красивых танцев", "ТЕХНИКА|День рождения первого метро", "ПРИРОДА|День заповедников и нацпарков", "СКАЗКА|День рождения Шарля Перро (Золушка)",
  "ТЕХНИКА|День рождения резиновой уточки", "ТРАДИЦИЯ|Старый Новый год", "ИГРА|День рождения шляпы и цилиндра", "МУЗЫКА|Всемирный день группы The Beatles",
  "ОТКРЫТИЕ|День детских изобретений!", "ЗИМА|День снеговика", "ТРАДИЦИЯ|Крещение Господне", "ПРИРОДА|День осведомлённости о пингвинах",
  "ПРАЗДНИК|Международный день объятий", "ВКУСНЯШКА|День рождения попкорна", "ТВОРЧЕСТВО|День ручного письма и красивых букв", "ВКУСНЯШКА|Международный день эскимо!",
  "ПРАЗДНИК|Татьянин день (День студентов)", "СЕМЬЯ|День супругов и семейного тепла", "ИГРА|День рождения Льюиса Кэрролла (Алиса)", "ИГРА|Международный день конструктора LEGO!",
  "ТЕХНИКА|День изобретения автомобиля", "СКАЗКА|День Деда Мороза и Снегурки", "ЧУДО|День фокусников и волшебников",

  // ФЕВРАЛЬ (31..59)
  "ЧТЕНИЕ|Всемирный день чтения вслух", "ПРИРОДА|День сурка (предсказатель весны)", "СКАЗКА|День рождения Винни-Пуха", "ТЕХНИКА|День рождения резиновых сапожек",
  "УМНИКИ|День эрудита и смекалки", "ИГРА|День рождения куклы Барби", "ТЕХНИКА|День рождения огнетушителя", "НАУКА|День российской науки и открытий",
  "ВКУСНЯШКА|Международный день пиццы!", "СКАЗКА|День рождения Домового", "ТЕХНИКА|День рождения парохода", "НАУКА|День рождения Чарльза Дарвина",
  "ТЕХНИКА|Всемирный день радио", "ПРАЗДНИК|День всех влюблённых и книгодарения", "ПРИРОДА|День бегемота", "ЗИМА|День валенок",
  "ПРАЗДНИК|День спонтанного проявления доброты", "КОСМОС|День открытия планеты Плутон", "ПРИРОДА|Всемирный день защиты китов", "ВКУСНЯШКА|День вишнёвого пирога",
  "ЯЗЫК|Международный день родного языка", "ТЕХНИКА|День рождения компакт-диска", "ПРАЗДНИК|День защитника Отечества", "ИГРА|День рождения настольных игр",
  "НАУКА|День открытия тайны ДНК", "ОТДЫХ|Всемирный день неторопливости", "ПРИРОДА|Международный день полярного медведя", "ЧУДО|День рождения Калейдоскопа",
  "РЕДКИЙ ДЕНЬ|Високосный день (раз в 4 года!)",

  // МАРТ (60..90)
  "ПРАЗДНИК|Первый день весны и День кошек!", "ОГОНЬ|День рождения спички", "ПРИРОДА|Всемирный день дикой природы", "ТЕХНИКА|День рождения микрофона",
  "ТЕХНИКА|День рождения степлера", "УЛЫБКА|День зубной феи и здоровых зубок", "ТЕХНИКА|День рождения телефона", "ПРАЗДНИК|Международный женский день (8 Марта)",
  "КОСМОС|День рождения Юрия Гагарина", "СКАЗКА|День облачных слонов", "ТВОРЧЕСТВО|День рождения пластилина", "НАСТРОЕНИЕ|День запрета на уныние!",
  "КОСМОС|День открытия планеты Уран", "МАТЕМАТИКА|Международный день числа Пи", "ПРИРОДА|День защиты бельков (тюленят)", "ТЕХНИКА|День рождения цветного телевизора",
  "ТРАДИЦИЯ|День святого Патрика", "ТЕХНИКА|День рождения электрической бритвы", "МОРЕ|День моряка-подводника", "ПРАЗДНИК|Международный день счастья!",
  "ТЕАТР|Всемирный день кукольного театра", "ПРИРОДА|Всемирный день чистой воды", "ПОГОДА|Всемирный день метеоролога", "НЕБО|День штурманов и авиации",
  "СКАЗКА|День рождения почтовой открытки", "ЧУДО|День рождения воздушного шарика", "ПРАЗДНИК|Всемирный день театра", "ТЕХНИКА|День рождения стиральной машины",
  "ИГРА|День мыльных пузырей", "ПРИРОДА|День защиты Земли", "ЧУДО|День рождения Эйфелевой башни",

  // АПРЕЛЬ (91..120)
  "ЮМОР|День смеха и День птиц!", "КНИГИ|Международный день детской книги", "ТЕХНИКА|День рождения мобильного телефона", "ТЕХНИКА|День рождения интернета",
  "ВКУСНЯШКА|Международный день супа", "ТЕХНИКА|День рождения трамвая", "ЗДОРОВЬЕ|Всемирный день здоровья", "МУЛЬТФИЛЬМЫ|День российской анимации (мультиков)!",
  "ПРИРОДА|День единорога и сказочных зверей", "СЕМЬЯ|День брата и сестры", "ИГРА|День рождения настольного тенниса", "КОСМОС|День космонавтики (Полёт Гагарина!)",
  "МУЗЫКА|Всемирный день рок-н-ролла", "ИГРА|День рождения игры «Скрэббл»", "ИСКУССТВО|Всемирный день искусства", "МУЗЫКА|Всемирный день голоса",
  "ЦИРК|Международный день цирка!", "ИСТОРИЯ|День памятников и древних замков", "ПРИРОДА|День подснежника", "ТЕХНИКА|День рождения велосипеда (первый заезд)",
  "ЧУДО|День рождения мультипликационного Микки", "ПРИРОДА|Международный день Матери-Земли", "КНИГИ|Всемирный день книг и сказок", "ПРИРОДА|День рождения заповедника «Кедровая падь»",
  "ПРИРОДА|Всемирный день пингвинов!", "СКАЗКА|День рождения Ганса Христиана Андерсена", "ИГРА|День рождения кубика и настолок", "ТЕХНИКА|День рождения воздушного змея",
  "ТАНЕЦ|Международный день танца", "ОГОНЬ|День пожарной охраны",

  // МАЙ (121..151)
  "ПРАЗДНИК|Праздник Весны и Труда", "СКАЗКА|День рождения доктора Айболита", "КОСМОС|Всемирный день Солнца!", "КОСМОС|День «Звёздных войн» (May the 4th)",
  "МОРЕ|День водолаза и подводных приключений", "ИГРА|День рождения игрушки «Йо-Йо»", "ТЕХНИКА|День радио и связи", "ПТИЦЫ|День перелётных птиц",
  "ПРАЗДНИК|День Великой Победы!", "ЗДОРОВЬЕ|День движения и утренней зарядки", "СКАЗКА|День рождения барона Мюнхгаузена", "ПРИРОДА|День экологического образования",
  "ПРИРОДА|День одуванчика", "ТЕХНИКА|День рождения вазелина и пластыря", "ПРАЗДНИК|Международный день семьи!", "ПРИРОДА|День биографов и историй",
  "ТЕХНИКА|День рождения интернета (WWW)", "ИСТОРИЯ|Международный день музеев", "ТРАДИЦИЯ|День русской печи и пирога", "ПРИРОДА|Всемирный день пчёл!",
  "СЕВЕР|День полярника и белых медведей", "ПРИРОДА|День рождения тюбика для зубной пасты", "ПРИРОДА|Всемирный день черепахи!", "КНИГИ|День славянской письменности и азбуки",
  "СКАЗКА|День полотенца и космических путешествий", "ПРИРОДА|День снежного барса", "КНИГИ|Общероссийский день библиотек", "ГРАНИЦА|День пограничника",
  "ТЕХНИКА|День рождения автомобиля на пару", "ПРИРОДА|День рождения божьей коровки", "ПРИРОДА|Всемирный день попугая",

  // ИЮНЬ (152..181)
  "ПРАЗДНИК|Первый день лета и День защиты детей!", "ВКУСНЯШКА|День здорового питания и фруктов", "СПОРТ|Всемирный день велосипеда!", "ИГРА|День рождения кубика Рубика (изобретение)",
  "ПРИРОДА|Всемирный день окружающей среды", "ПРАЗДНИК|Пушкинский день (День сказок Пушкина!)", "ТЕХНИКА|День рождения видеомагнитофона", "МОРЕ|Всемирный день океанов!",
  "ПРАЗДНИК|Международный день друзей!", "МУЛЬТФИЛЬМЫ|День рождения студии «Союзмультфильм»!", "ПРИРОДА|День рождения ландыша", "ПРАЗДНИК|День России!",
  "ТЕХНИКА|День рождения булавки", "ПРИРОДА|День кофейных зёрен и какао", "ПРИРОДА|День юннатов и юных натуралистов", "ЛЕТО|День рождения лагеря «Артек»",
  "ПРИРОДА|День крокодила", "ИГРА|День рождения плюшевого мишки!", "СКАЗКА|День рождения бабочки", "ПРИРОДА|Всемирный день слонов и жирафов",
  "ЖИВОТНЫЕ|День кинолога и верных собак!", "ПАМЯТЬ|День памяти и скорби", "СПОРТ|Международный Олимпийский день", "ТЕХНИКА|День рождения тепловоза",
  "ДРУЖБА|День дружбы и улыбок", "ТЕХНИКА|День рождения зубной щётки", "ПРАЗДНИК|День молодёжи", "УМНИКИ|День изобретателя и рационализатора",
  "ИГРА|День рождения фотоаппарата", "КОСМОС|Международный день астероида",
// =========================================================================
// КОНЕЦ БЛОКА 20.1 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 20.2 ИЗ 25: СОБЫТИЯ (ИЮЛЬ — ДЕКАБРЬ) И ЭКРАН 7
// =========================================================================
  // ИЮЛЬ (182..212)
  "ЛЕТО|День рождения солнечных очков", "СПОРТ|Международный день спортивного журналиста", "ТЕХНИКА|День рождения первого трактора", "ТЕХНИКА|День рождения бумажного пакетика",
  "ПРИРОДА|День рождения розового фламинго", "ПРАЗДНИК|День рождения Кота-Батона!", "ТРАДИЦИЯ|Иван Купала (праздник лета и воды)", "ПРАЗДНИК|День семьи, любви и верности!",
  "МУЗЫКА|День рождения грампластинки", "ЛЕТО|День полевых цветов", "ВКУСНЯШКА|Всемирный день шоколада!", "ФОТО|День фотографа и красивых снимков",
  "ИГРА|День рождения кубика Рубика", "СКАЗКА|День рождения Мэри Поппинс", "ВКУСНЯШКА|День смородинового варенья", "ТВОРЧЕСТВО|День рисования на асфальте мелками!",
  "МОРЕ|День рождения морского конька", "ИГРА|День рождения игры «Тетрис»!", "ВКУСНЯШКА|День пирожков с малиновым вареньем", "ИГРА|Международный день шахмат!",
  "ЧУДО|День рождения мороженого в стаканчике", "НАУКА|Всемирный день мозга и загадок", "ПРИРОДА|Всемирный день китов и дельфинов!", "ПРИРОДА|День рождения кузнечика",
  "ПРИРОДА|День рождения стрекозы", "НЕБО|День парашютиста", "ВКУСНЯШКА|День рождения гамбургера", "ИСТОРИЯ|День Крещения Руси",
  "ПРИРОДА|Международный день тигра!", "ДРУЖБА|Международный день дружбы!", "СКАЗКА|День рождения Гарри Поттера!",

  // АВГУСТ (213..243)
  "ПРИРОДА|День рождения ёжика", "НЕБО|День воздушно-десантных войск", "ВКУСНЯШКА|День спелого арбуза!", "ТЕХНИКА|День рождения шампанского и лимонада",
  "ТЕХНИКА|Международный день светофора!", "ТЕХНИКА|День железных дорог и поездов", "ПРИРОДА|День рождения маяка", "СПОРТ|Международный день альпинизма",
  "КНИГИ|День книголюбов и интересных историй!", "ОГОНЬ|День рождения спичек", "ТЕХНИКА|День рождения телевизора", "ПРАЗДНИК|Международный день молодёжи",
  "УМНИКИ|Международный день левшей", "ВКУСНЯШКА|Медовый Спас (праздник мёда!)", "ИСТОРИЯ|День археолога и поиска кладов!", "ВКУСНЯШКА|День малинового варенья!",
  "ТРАДИЦИЯ|День рождения русского самовара", "ПУТЕШЕСТВИЯ|День географа и открытий", "ВКУСНЯШКА|Яблочный Спас и День фотографии", "МУЛЬТФИЛЬМЫ|День рождения Чебурашки!",
  "СКАЗКА|День рождения Василисы Премудрой", "ПРАЗДНИК|День Государственного флага РФ", "ПРИРОДА|День полёта божьих коровок", "ВКУСНЯШКА|День рождения картофельных чипсов",
  "ТЕХНИКА|День рождения консервной банки", "ЧУДО|День привлечения удачи!", "КИНО|День российского кино", "ВКУСНЯШКА|Ореховый Спас",
  "ТЕХНИКА|День рождения мотоцикла", "ПРИРОДА|Международный день китовой акулы", "ЖИВОТНЫЕ|День ветеринара (доктора Айболита!)",

  // СЕНТЯБРЬ (244..273)
  "ПРАЗДНИК|День знаний (1 Сентября!)", "ТЕХНИКА|День рождения шариковой ручки", "СКАЗКА|День рождения Бременских музыкантов", "ИГРА|День рождения игры «Монополия»",
  "ДОБРОТА|Международный день благотворительности", "НЕБО|День полётов на воздушном шаре", "ИСТОРИЯ|День Бородинского сражения", "КНИГИ|Международный день грамотности",
  "КРАСОТА|Международный день красоты", "ПРИРОДА|День разноцветных букетов", "ТЕХНИКА|День граненого стакана", "СЕМЬЯ|День семейного общения",
  "ТЕХНИКА|День программиста (256-й день года!)", "НАУКА|День рождения рентгеновских лучей", "ПРИРОДА|День рождения лесных заповедников", "ПРИРОДА|День охраны озонового слоя",
  "СКАЗКА|День рождения Буратино", "КНИГИ|День рождения электронной книги", "УЛЫБКА|День рождения смайлика :-)!", "ПРИРОДА|День рождения жёлудя и дуба",
  "ИСТОРИЯ|День Куликовской битвы", "ПРИРОДА|Всемирный день без автомобиля", "ОСЕНЬ|День осеннего равноденствия", "СКАЗКА|День рождения Незнайки",
  "КНИГИ|День рождения комикса", "МОРЕ|Всемирный день моря!", "ПРАЗДНИК|День воспитателя и детского сада!", "НАУКА|День атомной энергетики",
  "ЗДОРОВЬЕ|Всемирный день сердца", "ТЕХНИКА|День интернета в России",

  // ОКТЯБРЬ (274..304)
  "ПРАЗДНИК|День пожилых людей и День музыки!", "УЛЫБКА|Всемирный день улыбки!", "ПРИРОДА|День грибников и осеннего леса", "КОСМОС|День запуска первого спутника Земли!",
  "ПРАЗДНИК|День учителя!", "ЖИВОТНЫЕ|День барсука", "ПРИРОДА|День осенних листьев", "МОРЕ|День рождения осьминога",
  "ПОЧТА|Всемирный день почты и писем", "ПРИРОДА|День шуршания листьями", "СЕМЬЯ|Международный день девочек", "КОСМОС|День открытия Америки Колумбом",
  "МУЗЫКА|День рождения группы «Битлз»", "ТРАДИЦИЯ|Покров Пресвятой Богородицы", "ЗДОРОВЬЕ|Всемирный день мытья рук!", "ВКУСНЯШКА|Всемирный день хлеба и булочек",
  "ПРИРОДА|День рождения чёрной пантеры", "ТЕХНИКА|День рождения галстука", "ШКОЛА|Всероссийский день лицеиста", "ТЕХНИКА|День рождения радиосвязи",
  "ИГРА|День лабиринта и головоломок!", "ПРИРОДА|Праздник Белых Журавлей", "ПРИРОДА|День рождения снежного барса", "ПРИРОДА|День рождения кенгуру",
  "ТВОРЧЕСТВО|Международный день художника!", "ЧУДО|Праздник приятных неожиданностей!", "МУЛЬТФИЛЬМЫ|Международный день анимации!", "СЕМЬЯ|День бабушек и дедушек!",
  "ТЕХНИКА|День рождения первых компьютеров", "СКАЗКА|День рождения Бабы-Яги", "МОРЕ|Международный день Чёрного моря",

  // НОЯБРЬ (305..334)
  "ПРИРОДА|День рождения лисички", "ПРИРОДА|День рождения белки", "ВКУСНЯШКА|День рождения сэндвича и бутерброда!", "ПРАЗДНИК|День народного единства!",
  "СКАЗКА|День рождения Карлсона!", "ЖИВОТНЫЕ|День памяти верных питомцев", "ИСТОРИЯ|День рождения трамвая в Москве", "НАУКА|День рентгенолога",
  "ТЕХНИКА|День рождения неоновой вывески", "ИГРА|День рождения конструктора «Лего»", "ПРАЗДНИК|День рождения оригами (бумажных фигурок)!", "ПТИЦЫ|Синичкин день (кормим птичек!)",
  "ДОБРОТА|Всемирный день доброты!", "СКАЗКА|День рождения Астрид Линдгрен (Пеппи)", "ПРИРОДА|День вторичной переработки (бережем лес)", "ДРУЖБА|Международный день дружбы и мира",
  "ЖИВОТНЫЕ|День чёрного кота!", "ПРАЗДНИК|День рождения Деда Мороза!", "ТЕХНИКА|День рождения паровоза", "ПРАЗДНИК|Всемирный день ребёнка!",
  "УЛЫБКА|Всемирный день приветствий!", "СЕМЬЯ|День сыновей!", "ТВОРЧЕСТВО|Международный день акварели!", "ПРИРОДА|День моржа!",
  "ВКУСНЯШКА|День рождения овсяного печенья", "НАУКА|Всемирный день информации", "СКАЗКА|День рождения Чиполлино", "ТЕХНИКА|День рождения марсохода",
  "ЯЗЫК|День рождения буквы «Ё»!", "ЖИВОТНЫЕ|Всемирный день домашних животных!",

  // ДЕКАБРЬ (335..365)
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

void drawTodayInfoPage() {
  display.fillScreen(C_BG);
  struct tm t;
  int d = 16, m = 12, wday = 3;
  if (getFastLocalTime(&t)) {
    d = t.tm_mday; m = t.tm_mon + 1; wday = t.tm_wday;
  }

  const char* monGen[12] = {"янв","фев","мар","апр","мая","июн","июл","авг","сен","окт","ноя","дек"};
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

  display.fillRoundRect(8, 8, 224, 34, 10, C_DARK_CARD);
  display.drawRoundRect(8, 8, 224, 34, 10, C_YELLOW);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(38, 31);
  u8g2_for_adafruit_gfx.print("КАКОЙ СЕГОДНЯ ДЕНЬ");

  display.fillRoundRect(10, 50, 220, 178, 12, C_DARK_CARD);
  display.drawRoundRect(10, 50, 220, 178, 12, C_CYAN);

  char headBuf[40];
  snprintf(headBuf, sizeof(headBuf), "%d %s (%s) • %s", d, monGen[m - 1], shortWeekdays[wday], evType);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  int hw = u8g2_for_adafruit_gfx.getUTF8Width(headBuf);
  u8g2_for_adafruit_gfx.setCursor((240 - hw) / 2, 74);
  u8g2_for_adafruit_gfx.print(headBuf);

  display.drawFastHLine(24, 84, 192, C_GRAY);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  drawWrappedUtf8(String(evTitle), 20, 112, 200, 24, 4);
}
// =========================================================================
// КОНЕЦ БЛОКА 20.2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 21 ИЗ 25: ЭКРАН 9 (СОЛНЦЕ И ФОТОЧАС) И ЭКРАН 19 (СИСТЕМА)
// =========================================================================
int sunSubPage = 0;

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
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 8, 224, 34, 10, C_DARK_CARD);
  display.drawRoundRect(8, 8, 224, 34, 10, C_ORANGE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
  u8g2_for_adafruit_gfx.setCursor(sunSubPage == 0 ? 52 : 24, 31);
  u8g2_for_adafruit_gfx.print(sunSubPage == 0 ? "СОЛНЦЕ И ДЕНЬ" : "СУМЕРКИ И ФОТОЧАС");

  time_t now = time(nullptr);
  struct tm t;
  int y = 2026, m = 12, d = 16, curMin = 720, tzMin = 300;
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

  if (sunSubPage == 0) {
    int prevD = (d > 1) ? (d - 1) : 28;
    int prevM = (d > 1) ? m : ((m > 1) ? m - 1 : 12);
    int srY = calcSolarEventMin(y, prevM, prevD, cityLat, cityLon, tzMin, 90.833, true);
    int ssY = calcSolarEventMin(y, prevM, prevD, cityLat, cityLon, tzMin, 90.833, false);
    int lenYesterday = (ssY >= srY) ? (ssY - srY) : (ssY + 1440 - srY);
    int diffMin = lenToday - lenYesterday;

    int cx = 120, hy = 104, rx = 86, ry = 42;
    display.drawFastHLine(20, hy, 200, C_GRAY);
    for (int a = 0; a <= 180; a += 5) {
      float rad = a * PI / 180.0;
      display.drawPixel(cx - (int)(cos(rad) * rx), hy - (int)(sin(rad) * ry), C_YELLOW);
    }

    bool isDay = (curMin >= sr && curMin <= ss && lenToday > 0);
    if (isDay) {
      float prog = (float)(curMin - sr) / (float)max(1, ss - sr);
      float ang = prog * PI;
      int sx = cx - (int)(cos(ang) * rx);
      int sy = hy - (int)(sin(ang) * ry);
      display.fillCircle(sx, sy, 7, C_YELLOW);
      display.drawCircle(sx, sy, 10, C_ORANGE);
    } else {
      display.fillCircle(cx, hy + 10, 5, C_BLUE);
    }

    char bSr[8], bSn[8], bSs[8];
    snprintf(bSr, sizeof(bSr), "%02d:%02d", sr / 60, sr % 60);
    snprintf(bSn, sizeof(bSn), "%02d:%02d", sn / 60, sn % 60);
    snprintf(bSs, sizeof(bSs), "%02d:%02d", ss / 60, ss % 60);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(14, 124);  u8g2_for_adafruit_gfx.print(bSr);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(96, 124);  u8g2_for_adafruit_gfx.print(bSn);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(178, 124); u8g2_for_adafruit_gfx.print(bSs);

    display.fillRoundRect(10, 134, 220, 72, 10, C_DARK_CARD);
    char bLen[36];
    snprintf(bLen, sizeof(bLen), "День: %02dч %02dм (%+dм)", lenToday / 60, lenToday % 60, diffMin);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(18, 158);
    u8g2_for_adafruit_gfx.print(bLen);

    int remMin = isDay ? (ss - curMin) : ((curMin < sr) ? (sr - curMin) : (1440 - curMin + sr));
    char bRem[36];
    snprintf(bRem, sizeof(bRem), "%s: %02dч %02dм", isDay ? "До заката" : "До рассвета", remMin / 60, remMin % 60);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(18, 188);
    u8g2_for_adafruit_gfx.print(bRem);

    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(32, 228);
    u8g2_for_adafruit_gfx.print("1 тап — фоточас");
  } else {
    int dawn = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, true);
    int dusk = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, false);
    int ghAm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, true);
    int ghPm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, false);
    int nightLen = 1440 - lenToday;

    display.fillRoundRect(10, 50, 220, 154, 12, C_DARK_CARD);
    display.drawRoundRect(10, 50, 220, 154, 12, C_YELLOW);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    char buf[40];
    snprintf(buf, sizeof(buf), "Сумерки: %02d:%02d - %02d:%02d", dawn / 60, dawn % 60, dusk / 60, dusk % 60);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(18, 78); u8g2_for_adafruit_gfx.print(buf);

    snprintf(buf, sizeof(buf), "Фоточас УТРО до %02d:%02d", ghAm / 60, ghAm % 60);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(18, 112); u8g2_for_adafruit_gfx.print(buf);

    snprintf(buf, sizeof(buf), "Фоточас ВЕЧ  с  %02d:%02d", ghPm / 60, ghPm % 60);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(18, 146); u8g2_for_adafruit_gfx.print(buf);

    snprintf(buf, sizeof(buf), "Длина ночи: %02dч %02dм", nightLen / 60, nightLen % 60);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(18, 180); u8g2_for_adafruit_gfx.print(buf);

    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(32, 228);
    u8g2_for_adafruit_gfx.print("1 тап — к Солнцу");
  }
}

void drawSystemMonitorPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 8, 224, 34, 10, C_DARK_CARD);
  display.drawRoundRect(8, 8, 224, 34, 10, C_CYAN);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(44, 31);
  u8g2_for_adafruit_gfx.print("СИСТЕМА V7.6");

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  char buf[40];

  display.fillRoundRect(10, 48, 220, 42, 8, C_DARK_CARD);
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(18, 74);
    u8g2_for_adafruit_gfx.print("Wi-Fi: Офлайн-режим");
  } else {
    int rssi = WiFi.RSSI();
    snprintf(buf, sizeof(buf), "Wi-Fi: %d dBm", rssi);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(18, 74);
    u8g2_for_adafruit_gfx.print(buf);

    int bars = (rssi > -55) ? 4 : ((rssi > -67) ? 3 : ((rssi > -78) ? 2 : 1));
    for (int i = 0; i < 4; i++) {
      int bh = 5 + i * 5;
      uint16_t bCol = (i < bars) ? C_GREEN : C_GRAY;
      display.fillRect(184 + i * 9, 82 - bh, 6, bh, bCol);
    }
  }

  display.fillRoundRect(10, 96, 220, 42, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(18, 122);
  u8g2_for_adafruit_gfx.print("IP: ");
  u8g2_for_adafruit_gfx.print((!isOfflineMode && WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "192.168.4.1");

  display.fillRoundRect(10, 144, 220, 42, 8, C_DARK_CARD);
  float chipTemp = temperatureRead();
  uint32_t freeKb = ESP.getFreeHeap() / 1024;
  snprintf(buf, sizeof(buf), "CPU: %.1f°C • RAM: %uКБ", chipTemp, freeKb);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(18, 170);
  u8g2_for_adafruit_gfx.print(buf);

  display.fillRoundRect(10, 192, 220, 42, 8, C_DARK_CARD);
  unsigned long upSec = millis() / 1000UL;
  snprintf(buf, sizeof(buf), "Аптайм: %luч %02luм %02lus", upSec / 3600UL, (upSec % 3600UL) / 60UL, upSec % 60UL);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(18, 218);
  u8g2_for_adafruit_gfx.print(buf);
}
// =========================================================================
// КОНЕЦ БЛОКА 21 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.1А ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (ЯДРО, ПАЛИТРА И НЕБО)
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
const unsigned long POSTCARD_AUTO_INTERVAL_MS = 90000UL;

uint8_t getTodayPostcardHoliday() {
  if (forcedHolidayCode > 0) return forcedHolidayCode;
  struct tm t;
  if (!getFastLocalTime(&t)) return 0;
  uint8_t day = t.tm_mday;
  uint8_t month = t.tm_mon + 1;

  if (month == 12 || (month == 1 && day <= 8 && day != 7)) return 1; // Новый год
  if (month == 1 && day == 7)  return 2; // Рождество
  if (month == 2 && day == 23) return 3; // 23 Февраля
  if (month == 3 && day == 8)  return 4; // 8 Марта
  if (month == 5 && day == 1)  return 5; // 1 Мая
  if (month == 5 && day == 9)  return 6; // 9 Мая
  if (month == 6 && day == 12) return 5; // День России
  if (month == 7 && day == 6)  return 1; // День рождения Кота-Батона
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

// 16-bit пиксельное солнце / луна с лучами и кратерами
void drawPixelCelestial(int cx, int cy, bool isMoon, uint32_t ms) {
  static const uint8_t sunSpr[12][12] PROGMEM = {
    {0,0,0,0,0,7,7,0,0,0,0,0},{0,7,0,0,0,0,0,0,0,0,7,0},
    {0,0,0,1,1,7,7,1,1,0,0,0},{0,0,1,7,7,7,7,7,7,1,0,0},
    {0,0,1,7,2,7,7,7,7,1,0,0},{7,0,1,7,7,7,7,7,7,1,0,7},
    {7,0,1,7,7,7,7,7,7,1,0,7},{0,0,1,7,7,7,7,7,7,1,0,0},
    {0,0,1,7,7,7,7,7,7,1,0,0},{0,0,0,1,1,7,7,1,1,0,0,0},
    {0,7,0,0,0,0,0,0,0,0,7,0},{0,0,0,0,0,7,7,0,0,0,0,0}
  };
  static const uint8_t moonSpr[10][10] PROGMEM = {
    {0,0,0,1,1,1,1,0,0,0},{0,0,1,2,2,2,3,1,0,0},
    {0,1,2,3,2,2,2,2,1,0},{1,2,3,2,2,2,3,3,2,1},
    {1,2,2,2,2,2,3,2,2,1},{1,2,2,3,2,2,2,2,2,1},
    {1,2,2,2,2,2,2,3,2,1},{0,1,2,2,3,2,2,2,1,0},
    {0,0,1,2,2,2,2,1,0,0},{0,0,0,1,1,1,1,0,0,0}
  };
  if (isMoon) {
    drawSprite16(&moonSpr[0][0], 10, 10, cx, cy, 2, false);
  } else {
    uint16_t rayC = ((ms / 400) % 2 == 0) ? 0xFFE0 : 0xFD20;
    drawSprite16(&sunSpr[0][0], 12, 12, cx, cy, 2, false, 7, rayC);
  }
}

void drawPostcardSky(uint8_t dayPhase, bool isRain, uint8_t season, uint8_t biomeId = 0) {
  uint32_t ms = millis();
  uint16_t topCol, botCol;
  if (isRain) {
    if (dayPhase == 0) { topCol = 0x0822; botCol = 0x18A4; }
    else               { topCol = 0x4A69; botCol = 0x7BCF; }
  } else if (dayPhase == 0) {
    topCol = (biomeId == 4) ? 0x0844 : 0x0821;
    botCol = (biomeId == 3) ? 0x20E5 : 0x1084;
  } else if (dayPhase == 3) {
    topCol = (biomeId == 3) ? 0x48E9 : 0x3109;
    botCol = (biomeId == 6) ? 0xFD64 : 0xFCA6;
  } else if (biomeId == 3) {
    // Японский дворик: нежно-розовое перламутровое небо сакуры
    topCol = 0x4DFD; botCol = 0xFDB6;
  } else if (biomeId == 4) {
    // Северный полюс: холодный бирюзовый лёд
    topCol = 0x1B94; botCol = 0x9F3F;
  } else if (biomeId == 6) {
    // Пустыня: жаркая золотая охра
    topCol = 0x2D9F; botCol = 0xFE68;
  } else if (dayPhase == 1) {
    topCol = (season == 0) ? 0x5D5B : 0x4DFD;
    botCol = (season == 0) ? 0xCEBF : 0xFDE8;
  } else {
    topCol = (season == 0) ? 0x4C59 : 0x2D9F;
    botCol = (season == 0) ? 0xBDFD : 0x9F3F;
  }

  for (int y = 0; y < 142; y++) {
    spr.drawFastHLine(0, y, 240, blend565((y * 255) / 142, botCol, topCol));
  }

  // Пиксельное солнце или луна (кроме биомов, где они рисуются отдельно)
  if (!isRain && biomeId != 4 && biomeId != 5) {
    if (dayPhase == 0)      drawPixelCelestial(204, 24, true, ms);
    else if (dayPhase == 1) drawPixelCelestial(36, 30, false, ms);
    else if (dayPhase == 2) drawPixelCelestial(196, 26, false, ms);
    else                    drawPixelCelestial(202, 42, false, ms);
  }

  // Плывущие облака (в Пустыне 6 облаков нет — чистое жаркое небо)
  if (!isRain && dayPhase != 0 && biomeId != 6) {
    uint16_t cMain = (dayPhase == 3) ? 0xFDB2 : (biomeId == 3 ? 0xFDDC : 0xFFFF);
    uint16_t cShad = (dayPhase == 3) ? 0xE488 : (biomeId == 3 ? 0xFB38 : 0xDEFB);
    int c1 = (38 + (int)(ms / 180UL)) % 276 - 18;
    int c2 = (146 + (int)(ms / 240UL)) % 276 - 18;
    drawPixelCloud(c1, 24 + (biomeId % 3) * 4, cMain, cShad);
    drawPixelCloud(c2, 34 - (biomeId % 2) * 6, cMain, cShad);
  }

  if (!isRain && (dayPhase == 0 || dayPhase == 3)) {
    int count = (dayPhase == 0) ? 32 : 10;
    for (int i = 0; i < count; i++) {
      int sx = (i * 53 + 17) % 234 + 3;
      int sy = (i * 29 + 11) % 88 + 4;
      spr.drawPixel(sx, sy, ((ms / 350 + i) % 3 == 0) ? 0xFFE0 : 0xFFFF);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.1А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.1Б ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (ЭЛЕМЕНТЫ ЛАНДШАФТА)
// =========================================================================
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
// КОНЕЦ БЛОКА 22.1Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.2 (ЧАСТЬ 1) ИЗ 25: СПРАЙТЫ ВОКЗАЛА И ВАГОН (V7.6)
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

// Компактный пропорциональный пассажир 14x9 (высота 28 px при scale=2 — вдвое ниже вагона)
const uint8_t spr_passenger_compact[2][14][9] PROGMEM = {
  {
    {0,0,1,1,1,1,0,0,0},{0,1,8,8,8,8,1,0,0},{0,1,9,9,1,9,1,0,0},
    {0,0,1,1,1,1,0,0,0},{0,1,11,11,2,11,1,0,0},{1,11,11,11,11,11,11,1,0},
    {1,9,1,11,11,1,9,1,0},{0,1,1,11,11,1,8,8,1},{0,0,1,4,4,1,8,7,1},
    {0,0,1,4,4,1,8,8,1},{0,0,1,4,4,1,1,1,0},{0,0,1,8,8,1,0,0,0},
    {0,0,1,1,1,1,0,0,0},{0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,1,1,1,1,0,0,0},{0,1,8,8,8,8,1,0,0},{0,1,9,9,1,9,1,0,0},
    {0,0,1,1,1,1,0,0,0},{0,1,11,11,2,11,1,0,0},{1,11,11,11,11,11,11,1,0},
    {1,9,1,11,11,1,9,1,0},{0,1,1,11,11,1,8,8,1},{0,1,4,1,1,4,8,7,1},
    {1,4,1,0,0,1,4,8,1},{1,8,1,0,0,0,1,8,1},{1,1,1,0,0,0,1,1,1},
    {0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0}
  }
};

// Высокий пропорциональный пассажирский вагон (104x44 px, двери по центру X=cx)
void drawStationWagon(int cx, int cy, bool lightsOn, int doorOpenPx) {
  int w = 104, h = 44;
  int x0 = cx - w / 2, y0 = cy - h / 2;
  spr.fillRect(x0 + w, y0 + 30, 8, 4, 0x0841);
  spr.fillRect(x0 + 12, y0 + h - 2, 12, 6, 0x0841); spr.fillRect(x0 + 15, y0 + h - 1, 6, 4, 0xAD55);
  spr.fillRect(x0 + w - 24, y0 + h - 2, 12, 6, 0x0841); spr.fillRect(x0 + w - 21, y0 + h - 1, 6, 4, 0xAD55);
  spr.fillRect(x0, y0, w, h, 0x1544); spr.drawRect(x0, y0, w, h, 0x0841);
  spr.fillRect(x0 + 2, y0 - 3, w - 4, 4, 0xAD55); spr.drawRect(x0 + 2, y0 - 3, w - 4, 4, 0x0841);
  spr.fillRect(x0 + 2, y0 + 26, w - 4, 4, 0xFFE0);
  uint16_t winCol = lightsOn ? 0xFFE0 : 0x2965;
  int wx[4] = {x0 + 8, x0 + 25, x0 + 65, x0 + 82};
  for (int i = 0; i < 4; i++) {
    spr.fillRect(wx[i], y0 + 7, 12, 15, 0x0841);
    spr.fillRect(wx[i] + 1, y0 + 8, 10, 13, winCol);
  }
  int dx = cx - 8, dw = 16;
  spr.fillRect(dx, y0 + 6, dw, 36, 0x0841);
  if (doorOpenPx > 0) spr.fillRect(dx + 1, y0 + 7, dw - 2, 34, 0xFFE0);
  int leafW = max(1, (dw / 2) - doorOpenPx);
  spr.fillRect(dx + 1, y0 + 7, leafW, 34, 0x2EE6);
  spr.fillRect(dx + dw - 1 - leafW, y0 + 7, leafW, 34, 0x2EE6);
}
// =========================================================================
// НАЧАЛО БЛОКА 22.2 (ЧАСТЬ 2) ИЗ 25: ОТРИСОВКА БИОМА 0 (ВОКЗАЛ, V7.6)
// =========================================================================
void drawBiome0_Station(uint8_t hour, uint8_t minute, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool lampsOn = (isNight || dayPhase == 3 || isRain);
  drawPostcardSky(dayPhase, isRain, season, 0);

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

  // Перрон (Y = 150..182)
  spr.fillRect(0, 150, 240, 32, 0xAD55);
  spr.drawFastHLine(0, 180, 240, 0xFFE0);
  spr.fillRect(36, 145, 22, 4, 0x7A21); spr.drawRect(36, 145, 22, 4, 0x0841);
  spr.drawFastVLine(39, 149, 5, 0x0841); spr.drawFastVLine(55, 149, 5, 0x0841);
  spr.fillRect(62, 145, 5, 8, 0x1544); spr.drawRect(62, 145, 5, 8, 0x0841);

  spr.fillRect(0, 182, 240, 58, (season == 0) ? 0xDEFB : 0x5A89);
  for (int x = 4; x < 240; x += 14) spr.fillRect(x, 198, 8, 16, 0x41A1);
  spr.fillRect(0, 200, 240, 3, 0xDEFB);
  spr.fillRect(0, 211, 240, 3, 0xDEFB);
  drawPixelBush(28, 228, t1, season == 0, 0xFFE0);
  drawPixelBush(208, 230, t1, season == 0, 0xFB38);
  drawPixelGrassTuft(64, 230, season);
  drawPixelGrassTuft(124, 232, season);
  drawPixelGrassTuft(172, 228, season);

  int lampX[3] = {24, 162, 216};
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

  const uint32_t CYCLE_MS = 16500UL;
  uint32_t tripId = ms / CYCLE_MS;
  uint32_t t = ms % CYCLE_MS;
  int frameWalk = (ms / 220) % 2;
  int locoX = -140;
  bool wagonLights = false;
  int doorOpen = 0;

  if (isNight) {
    int guardX = 120 + (int)(sinf(ms / 2200.0f) * 65.0f);
    bool guardLeft = cosf(ms / 2200.0f) < 0;
    drawSprite16(&spr_passenger_compact[frameWalk][0][0], 9, 14, guardX, 160, 2, guardLeft, 11, 0xFD20);
    int lx = guardLeft ? (guardX - 11) : (guardX + 11);
    spr.fillRect(lx - 2, 163, 4, 4, 0xFFE0);

    uint32_t tn = ms % 9200;
    if (tn < 8200) locoX = -50 + (int)((tn * 460) / 8200);
    wagonLights = true;
  } else {
    if (t >= 3000 && t < 6000) {
      float k = (t - 3000) / 3000.0f;
      k = 1.0f - (1.0f - k) * (1.0f - k);
      locoX = -50 + (int)(k * 252);
    } else if (t >= 6000 && t < 11000) {
      locoX = 202; wagonLights = true;
      if (t < 6600) doorOpen = ((t - 6000) * 6) / 600;
      else if (t > 10400) doorOpen = ((11000 - t) * 6) / 600;
      else doorOpen = 6;
    } else if (t >= 11000 && t < 15500) {
      float k = (t - 11000) / 4500.0f;
      locoX = 202 + (int)(k * k * 280); wagonLights = true;
    }

    int passCount = (dayPhase == 2) ? 3 : (dayPhase == 1) ? 2 : 1;
    uint16_t coats[4] = {0x1B5B, 0xE041, 0x2EE6, 0x7A5D};
    int doorTargetX = 114; // Центр открытых дверей вагона при locoX = 202 (202 - 88 = 114)
    for (int p = 0; p < passCount; p++) {
      uint16_t coatCol = coats[(tripId + p) % 4];
      bool faceLeft = (((tripId + p) % 2) == 1);
      uint32_t exitStart = p * 550UL;
      uint32_t enterT = 6800UL + p * 750UL;
      int waitX = 76 + p * 14;

      if (t >= exitStart && t < exitStart + 2200UL) {
        float k = (t - exitStart) / 2200.0f;
        int px = 118 - (int)(k * (118 - waitX));
        int py = 148 + (int)(k * 14);
        drawSprite16(&spr_passenger_compact[frameWalk][0][0], 9, 14, px, py, 2, true, 11, coatCol);
      } else if (t >= exitStart + 2200UL && t < enterT) {
        drawSprite16(&spr_passenger_compact[0][0][0], 9, 14, waitX, 162, 2, faceLeft, 11, coatCol);
      } else if (t >= enterT && t < enterT + 1100UL) {
        float k = (t - enterT) / 1100.0f;
        int px = waitX + (int)(k * (doorTargetX - waitX));
        int py = 162 + (int)(k * 16);
        drawSprite16(&spr_passenger_compact[frameWalk][0][0], 9, 14, px, py, 2, false, 11, coatCol);
      }
    }
  }

  if (locoX > -120 && locoX < 430) {
    drawStationWagon(locoX - 88, 186, wagonLights, doorOpen);
    drawSprite16(&spr_locomotive[0][0], 32, 18, locoX, 190, 2, false);
    if (lampsOn) {
      for (int dx = 0; dx < 28; dx++) spr.drawFastVLine(locoX + 30 + dx, 189 - dx / 4, 4 + dx / 2, 0x6300);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.3А (ЧАСТЬ 1) ИЗ 25: СПРАЙТЫ МЕГАПОЛИСА (V7.6)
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
// =========================================================================
// НАЧАЛО БЛОКА 22.3А (ЧАСТЬ 2) ИЗ 25: ОТРИСОВКА БИОМА 1 (МЕГАПОЛИС, V7.6)
// =========================================================================
void drawBiome1_City(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool isEve   = (dayPhase == 3);
  bool isMorn  = (dayPhase == 1);
  bool headlightsOn = (isNight || isEve || isRain);
  drawPostcardSky(dayPhase, isRain, season, 1);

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
// КОНЕЦ БЛОКА 22.3А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.3Б-1 (ЧАСТЬ 1) ИЗ 25: СПРАЙТЫ КОМНАТЫ КОТА (V7.6)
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
// =========================================================================
// НАЧАЛО БЛОКА 22.3Б-1 (ЧАСТЬ 2) ИЗ 25: ОТРИСОВКА БИОМА 2 (КОМНАТА КОТА)
// =========================================================================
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

  spr.fillRect(58, 194, 126, 34, isNight ? 0x60C3 : 0xB183); spr.drawRect(58, 194, 126, 34, 0x0841);
  spr.drawRect(62, 198, 118, 26, 0xFFE0);
  for (int rx = 76; rx <= 160; rx += 22) {
    spr.drawRect(rx, 206, 10, 10, 0x5E7F);
    spr.fillRect(rx + 3, 209, 4, 4, 0xFFE0);
  }
  for (int y = 196; y <= 226; y += 4) { spr.drawFastHLine(54, y, 4, 0xDEFB); spr.drawFastHLine(184, y, 4, 0xDEFB); }
  spr.fillRect(157, 214, 8, 10, 0x1B5B); spr.fillRect(156, 216, 10, 6, 0x1B5B);
  spr.drawLine(158, 217, 164, 221, 0x5E7F); spr.drawLine(166, 223, 176, 226, 0x1B5B);

  int mouseX = (dayPhase == 2) ? (116 + (int)(sinf(ms / 1100.0f) * 34.0f)) : 86;
  bool mouseLeft = (dayPhase == 2) && (cosf(ms / 1100.0f) < 0);
  drawSprite16(&spr_toy_mouse[0][0], 10, 6, mouseX, 222, 2, mouseLeft);
  if (dayPhase == 2) {
    int keyH = ((ms / 160) % 2 == 0) ? 4 : 2;
    spr.fillRect(mouseX - 1, 215 - keyH, 3, keyH, 0xFFE0);
  }

  spr.fillRect(62, 18, 108, 118, 0x39E7); spr.drawRect(62, 18, 108, 118, 0x0841);
  uint16_t winSky = isNight ? 0x0844 : isEve ? 0xFA68 : (dayPhase == 1) ? 0x8E7F : 0x5DDF;
  if (isRain) winSky = isNight ? 0x10A3 : 0x5AEB;
  spr.fillRect(67, 23, 98, 106, winSky);

  if (isNight && !isRain) {
    drawPixelCelestial(104, 48, true, ms);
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
    drawSprite16(&spr_cat_back[0][0], 16, 19, 98, 111, 2, false);
    uint32_t bt = ms % 6000;
    if (bt < 5000) {
      int bx = 158 - (int)(sinf((bt / 5000.0f) * 3.14159f) * 36);
      drawSprite16(&spr_bird[0][0], 9, 7, bx, 68, 2, true);
    }
  } else if (dayPhase == 2) {
    drawSprite16(&spr_cat_back[0][0], 16, 19, 98, 111, 2, false);
    spr.fillRect(126, 124, 12, 5, 0xE041); spr.drawRect(126, 124, 12, 5, 0x0841);
  } else if (dayPhase == 3) {
    drawSprite16(&spr_cat_sit[0][0], 16, 19, 36, 148, 2, false);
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
// КОНЕЦ БЛОКА 22.3Б-1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.3Б-2 (ЧАСТЬ 1) ИЗ 25: СПРАЙТЫ ЯПОНСКОГО ДВОРИКА (V7.6)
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
  spr.fillRect(px - 22, baseY - 6, 44, 6, 0x8410); spr.drawRect(px - 22, baseY - 6, 44, 6, 0x0841);
  for (int tier = 0; tier < 3; tier++) {
    int ty = baseY - 22 - tier * 24;
    int tw = 38 - tier * 6;
    spr.fillRect(px - tw / 2 + 4, ty, tw - 8, 16, 0xF7BE);
    spr.drawRect(px - tw / 2 + 4, ty, tw - 8, 16, 0x0841);
    spr.fillRect(px - tw / 2 + 4, ty, 3, 16, 0xB800);
    spr.fillRect(px + tw / 2 - 7, ty, 3, 16, 0xB800);
    spr.fillRect(px - 4, ty + 3, 8, 9, lampsOn ? 0xFFE0 : 0x3186);
    spr.drawRect(px - 4, ty + 3, 8, 9, 0x0841);
    spr.fillRect(px - tw / 2 + 1, ty + 14, tw - 2, 3, 0xB800);
    spr.drawRect(px - tw / 2 + 1, ty + 14, tw - 2, 3, 0x0841);
    drawPixelRoof(px - tw / 2 - 4, ty + 2, tw + 8, 10, roofCol, snow);
    spr.fillRect(px - tw / 2 - 6, ty - 1, 3, 3, roofCol);
    spr.fillRect(px + tw / 2 + 3, ty - 1, 3, 3, roofCol);
    if (tier == 0 && lampsOn) {
      spr.fillRect(px - tw / 2 - 3, ty + 3, 3, 4, 0xE041);
      spr.fillRect(px + tw / 2, ty + 3, 3, 4, 0xE041);
    }
  }
  spr.fillRect(px - 1, baseY - 94, 2, 16, 0xFFE0);
  spr.drawFastHLine(px - 3, baseY - 88, 6, 0xFFE0);
  spr.drawFastHLine(px - 2, baseY - 84, 4, 0xFFE0);
}
// =========================================================================
// НАЧАЛО БЛОКА 22.3Б-2 (ЧАСТЬ 2) ИЗ 25: ОТРИСОВКА БИОМА 3 (ЯПОНСКИЙ ДВОРИК)
// =========================================================================
void drawBiome3_JapanGarden(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool lampsOn = (dayPhase == 0 || dayPhase == 3 || isRain);
  drawPostcardSky(dayPhase, isRain, season, 3);

  uint16_t fLight = (dayPhase == 0) ? 0x2967 : 0x6C14;
  uint16_t fDark  = (dayPhase == 0) ? 0x18E4 : 0x4A8B;
  drawPixelMountain(154, 60, 144, 132, fLight, fDark, 0xFFFF);
  drawJapanPagoda(198, 134, (season == 0) ? 0xFFFF : 0x2965, lampsOn, season == 0);

  uint16_t bankCol = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2D45 : 0xC3C2;
  spr.fillRect(0, 128, 240, 22, bankCol);
  spr.drawFastHLine(0, 128, 240, 0x0841);
  for (int x = 10; x < 235; x += 26) drawPixelGrassTuft(x, 144, season);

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

  spr.fillRect(138, 114, 6, 18, 0x8410); spr.drawRect(138, 114, 6, 18, 0x0841);
  spr.fillRect(135, 108, 12, 6, lampsOn ? 0xFFE0 : 0x528A); spr.drawRect(135, 108, 12, 6, 0x0841);
  drawPixelRoof(132, 108, 18, 7, (season == 0) ? 0xFFFF : 0x632C, season == 0);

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

  for (int x = 66; x <= 146; x++) {
    float t = (x - 106) / 40.0f;
    int by = 148 - (int)((1.0f - t * t) * 18);
    spr.drawFastVLine(x, by - 8, 3, 0xE041);
    spr.drawFastVLine(x, by, 5, 0xB800);
    if ((x - 66) % 16 == 0) spr.drawFastVLine(x, by - 9, 10, 0x0841);
  }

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
      int s1x = -30 + (int)((ts * 340) / 12000);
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
// КОНЕЦ БЛОКА 22.3Б-2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.4А (ЧАСТЬ 1) ИЗ 25: СПРАЙТЫ СЕВЕРНОГО ПОЛЮСА (V7.6)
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
  spr.drawLine(x0 + w / 4, y0 + 5, x0 + w / 4 + 8, y0 + 11, iceShade);
  spr.drawLine(x0 + (w * 2) / 3, y0 + 4, x0 + (w * 2) / 3 - 6, y0 + 12, iceShade);
}

void drawArcticIgloo(int cx, int baseY, uint16_t iceLight, uint16_t iceShade, bool warmInside) {
  int r = 22;
  for (int dy = 0; dy <= r; dy++) {
    int hw = (int)sqrtf((float)(r * r - dy * dy));
    int y = baseY - dy;
    spr.drawFastHLine(cx - hw, y, hw * 2, (dy % 5 == 0) ? iceShade : iceLight);
    if (hw > 3) spr.drawFastHLine(cx + 2, y, hw - 2, iceShade);
    spr.drawPixel(cx - hw, y, 0x0841);
    spr.drawPixel(cx + hw, y, 0x0841);
  }
  spr.drawFastHLine(cx - r, baseY, r * 2, 0x0841);
  for (int dy = 0; dy <= 11; dy++) {
    int hw = (int)sqrtf((float)(121 - dy * dy));
    spr.drawFastHLine(cx - r - 4, baseY - dy, hw + 6, iceLight);
    spr.drawPixel(cx - r - 4, baseY - dy, 0x0841);
  }
  spr.fillRect(cx - r - 2, baseY - 8, 9, 8, warmInside ? 0xFFE0 : 0x2967);
  spr.drawRect(cx - r - 2, baseY - 8, 9, 8, 0x0841);
}
// =========================================================================
// НАЧАЛО БЛОКА 22.4А (ЧАСТЬ 2) ИЗ 25: ОТРИСОВКА БИОМА 4 (СЕВЕРНЫЙ ПОЛЮС)
// =========================================================================
void drawBiome4_NorthPole(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season, 4);

  if (!isRain && (isNight || dayPhase == 3)) {
    for (int x = 0; x < 240; x += 2) {
      int ay = 24 + (int)(sinf(x / 32.0f + ms / 1400.0f) * 11);
      spr.drawFastVLine(x, ay, 24, 0x07EC);
      spr.drawFastVLine(x + 1, ay + 6, 18, 0x1D9F);
      if ((x % 6) == 0) spr.drawFastVLine(x, ay - 4, 10, 0x7A5D);
    }
  } else if (!isRain) {
    drawPixelCelestial(44, 34, false, ms);
  }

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

  drawArcticFloe(6, 172, 86, 18, iceLight, iceShade);
  drawPixelRock(36, 171, 12, 5, true);
  spr.fillRect(22, 144, 3, 28, 0xE041);
  spr.fillRect(12, 146, 22, 6, 0xFFFF); spr.drawRect(12, 146, 22, 6, 0x0841);

  drawArcticFloe(110, 160, 126, 36, iceLight, iceShade);
  drawPixelRock(122, 159, 14, 6, true);
  drawArcticIgloo(202, 160, iceLight, iceShade, isNight || dayPhase == 3);

  int stepF = (ms / 240) % 2;
  if (dayPhase == 1) {
    drawSprite16(&spr_penguin[0][0], 12, 15, 64, 158, 2, false);
    spr.drawLine(76, 152, 94, 176, 0x7A21);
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
// КОНЕЦ БЛОКА 22.4А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.4Б (ЧАСТЬ 1) ИЗ 25: СПРАЙТЫ ГОРНОГО ОЗЕРА (V7.6)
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

// Летящая цапля (2 кадра взмаха крыльев, 16x11)
const uint8_t spr_heron_fly[2][11][16] PROGMEM = {
  {
    {0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0},{0,0,0,1,10,2,10,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,1,10,2,10,1,0,1,1,1,0,0,0},{0,0,0,0,0,1,10,10,1,1,10,10,10,1,1,1},
    {1,1,1,1,1,1,10,10,10,10,10,10,1,6,6,1},{0,1,8,8,1,1,1,1,1,1,1,1,1,1,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,1,1,1,0,0,0},{0,0,0,0,0,1,1,1,1,1,10,10,10,1,1,1},
    {1,1,1,1,1,1,10,10,10,10,10,10,1,6,6,1},{0,1,8,8,1,1,10,2,10,1,1,1,1,1,1,0},
    {0,0,0,0,0,1,10,2,10,1,0,0,0,0,0,0},{0,0,0,0,1,10,2,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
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

const uint8_t spr_fish_jump[6][10] PROGMEM = {
  {0,0,0,1,1,1,1,0,0,0},{1,1,1,6,6,6,6,1,1,0},{1,6,1,6,7,6,6,1,6,1},
  {1,1,1,6,6,6,6,1,1,0},{0,0,0,1,1,1,1,0,0,0},{0,0,0,0,0,0,0,0,0,0}
};
// =========================================================================
// НАЧАЛО БЛОКА 22.4Б (ЧАСТЬ 2) ИЗ 25: ОТРИСОВКА БИОМА 5 (ГОРНОЕ ОЗЕРО, V7.6)
// =========================================================================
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

extern const uint8_t spr_seagull[2][7][12];

void drawBiome5_Lake(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season, 5);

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

  // Широкий береговой мыс слева (X = 0..66, Y = 146..158)
  for (int x = 0; x < 66; x++) {
    int mH = 14 - (x / 8) + ((x * 3) % 3);
    spr.drawFastVLine(x, 144, mH, bankCol);
    spr.drawPixel(x, 144 + mH, 0x0841);
  }
  drawPixelTree(12, 150, leaf1, leaf2);
  drawPixelRock(30, 155, 16, 6, season == 0);
  drawPixelGrassTuft(20, 156, season);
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
    // Живой цикл цапли (16 сек): прилёт слева сверху -> рыбалка на мысу (X=30, Y=132) -> отлёт вправо вверх
    uint32_t th = ms % 16000UL;
    if (th < 3500UL) {
      float k = th / 3500.0f;
      int hx = -20 + (int)(k * 50);
      int hy = 52 + (int)(k * 80);
      drawSprite16(&spr_heron_fly[wingF][0][0], 16, 11, hx, hy, 2, false);
    } else if (th < 12500UL) {
      drawSprite16(&spr_heron[0][0], 14, 21, 30, 132, 2, false);
      uint32_t jt = (th - 3500UL) % 3000UL;
      if (jt < 1100UL) {
        int fy = 180 - (int)(sinf((jt / 1100.0f) * 3.14159f) * 20);
        drawSprite16(&spr_fish_jump[0][0], 10, 6, 132, fy, 2, false);
      }
    } else {
      float k = (th - 12500UL) / 3500.0f;
      int hx = 30 + (int)(k * 235);
      int hy = 132 - (int)(k * 86);
      drawSprite16(&spr_heron_fly[wingF][0][0], 16, 11, hx, hy, 2, false);
    }
  } else if (dayPhase == 2) {
    uint32_t ts = ms % 12800;
    if (ts < 12000) drawSprite16(&spr_sailboat[0][0], 22, 21, -30 + (int)((ts * 310) / 12000), 156, 2, false);
  } else if (dayPhase == 3) {
    uint32_t tb = ms % 16000;
    int bx = 116;
    if (tb < 4500)      bx = -30 + (int)((tb * 146) / 4500);
    else if (tb < 11500) bx = 116 + (int)(sinf(ms / 1800.0f) * 5);
    else                 bx = 116 + (int)(((tb - 11500) * 160) / 4500);
    drawSprite16(&spr_fisher_boat[0][0], 24, 14, bx, 172, 2, false);
    if (tb >= 4500 && tb < 11500) {
      uint32_t jt = (tb - 4500) % 3500;
      if (jt < 1100) {
        int fy = 178 - (int)(sinf((jt / 1100.0f) * 3.14159f) * 16);
        drawSprite16(&spr_fish_jump[0][0], 10, 6, bx + 26, fy, 2, true);
      }
    }
  } else {
    drawPixelCelestial(196, 30, true, ms);
    uint32_t tn = ms % 14000;
    if (tn < 13000) {
      int nx = -30 + (int)((tn * 310) / 13000);
      spr.fillRect(nx - 18, 182, 32, 6, 0x136D);
      drawSprite16(&spr_nessie[0][0], 24, 14, nx, 168, 2, false);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.4Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.5А (ЧАСТЬ 1) ИЗ 25: СПРАЙТЫ ПУСТЫНИ (V7.6)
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

const uint8_t spr_palm[22][19] PROGMEM = {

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

/// 16-bit пиксельный шатёр бедуинов для вечернего привала (22x13)
const uint8_t spr_desert_tent[13][23] PROGMEM = {

  {0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,7,7,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,1,5,5,5,5,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,5,6,6,6,6,5,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,5,5,5,5,5,5,5,5,1,0,0,0,0,0,0},
  {0,0,0,0,0,1,5,6,6,1,1,1,1,6,6,5,1,0,0,0,0,0},
  {0,0,0,0,1,5,5,5,1,7,7,7,7,1,5,5,5,1,0,0,0,0},
  {0,0,0,1,5,6,6,5,1,7,6,6,7,1,5,6,6,5,1,0,0,0},
  {0,0,1,5,5,5,5,5,1,7,7,7,7,1,5,5,5,5,5,1,0,0},
  {0,1,5,6,6,6,6,5,1,7,7,7,7,1,5,6,6,6,6,5,1,0},
  {1,5,5,5,5,5,5,1,7,7,7,7,1,5,5,5,5,5,5,5,1},

  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// =========================================================================
// НАЧАЛО БЛОКА 22.5А (ЧАСТЬ 2) ИЗ 25: ОТРИСОВКА БИОМА 6 (ПУСТЫНЯ, V7.6)
// =========================================================================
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
  drawPostcardSky(dayPhase, isRain, season, 6);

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

  uint16_t oazCol = isNight ? 0x0969 : 0x1D9B;
  for (int dy = -9; dy <= 9; dy++) {
    int w = (int)(sqrtf(81 - dy * dy) * 3.8f) + ((dy * 5) % 3);
    spr.drawFastHLine(192 - w, 163 + dy, w * 2, oazCol);
    spr.drawPixel(192 - w, 163 + dy, 0x0841);
    spr.drawPixel(192 + w, 163 + dy, 0x0841);
  }
  drawSprite16(&spr_palm[0][0], 18, 22, 164, 142, 2, false, 12, palmCol);
  drawSprite16(&spr_palm[0][0], 18, 22, 218, 144, 2, true, 12, palmCol);
  spr.drawFastVLine(158, 156, 8, 0x1544); spr.fillRect(157, 154, 3, 4, 0x7A21);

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
    drawSprite16(&spr_desert_tent[0][0], 22, 13, 66, 184, 3, false);
    drawPixelFireplaceFire(114, 186, ms);
    drawSprite16(&spr_camel_lie[0][0], 22, 12, 148, 194, 2, true);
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
// КОНЕЦ БЛОКА 22.5А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.5Б ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 7: МАЯК)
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
  drawPostcardSky(dayPhase, isRain, season, 7);

  uint16_t seaCol = isNight ? 0x0969 : (season == 0) ? 0x1B94 : (season == 1) ? 0x1D5B : (season == 2) ? 0x1C7B : 0x2B53;
  spr.fillRect(0, 136, 240, 104, seaCol);
  for (int y = 144; y < 235; y += 12) spr.drawFastHLine(10 + (y % 28), y, 44, isNight ? 0x1A6E : 0x6E9C);

  if (dayPhase == 2) {
    uint32_t ts = ms % 12600;
    if (ts < 12000) drawSprite16(&spr_ship[0][0], 26, 11, -35 + (int)((ts * 310) / 12000), 127, 2, false);
  }

  uint16_t grassCol = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2545 : 0xC3C2;
  for (int dy = 0; dy < 44; dy++) {
    int x0 = 152 - (dy * 34) / 44 + ((dy * 5) % 4);
    spr.drawFastHLine(x0, 134 + dy, 240 - x0, 0x528A);
    spr.drawPixel(x0, 134 + dy, 0x0841);
  }
  spr.drawLine(162, 144, 152, 162, 0x0841);
  spr.drawLine(184, 148, 176, 170, 0x0841);
  spr.fillRect(148, 130, 92, 6, grassCol); spr.drawRect(148, 130, 92, 6, 0x0841);
  drawPixelRock(104, 182, 16, 7, season == 0);
  spr.drawFastHLine(94, 183, 24, 0xFFFF);
  drawPixelGrassTuft(156, 130, season);
  drawPixelGrassTuft(196, 130, season);

  // Пирс (X = 66..126, Y = 158) и деревянные сходни-мостик со скалы (X = 150, Y = 132) на пирс (X = 124, Y = 158)
  spr.fillRect(66, 158, 60, 5, 0x7A21); spr.drawRect(66, 158, 60, 5, 0x0841);
  spr.drawFastVLine(74, 163, 18, 0x0841); spr.drawFastVLine(98, 163, 18, 0x0841); spr.drawFastVLine(120, 163, 18, 0x0841);
  for (int i = 0; i <= 26; i++) {
    int rx = 150 - i;
    int ry = 132 + i;
    spr.fillRect(rx - 2, ry, 5, 4, 0x7A21);
    spr.drawPixel(rx - 2, ry, 0x0841);
    if (i % 6 == 0) spr.drawFastVLine(rx, ry - 7, 7, 0x5A23);
  }
  spr.drawLine(150, 125, 124, 151, 0x9B26);
  spr.fillRect(88, 153, 4, 5, 0x39E7);
  spr.fillRect(112, 150, 7, 8, 0x8A22); spr.drawRect(112, 150, 7, 8, 0x0841);

  spr.fillRect(146, 104, 42, 26, 0xDEFB); spr.drawRect(146, 104, 42, 26, 0x0841);
  drawPixelRoof(142, 104, 50, 16, (season == 0) ? 0xFFFF : 0xB800, season == 0);
  spr.fillRect(152, 111, 9, 9, beamOn ? 0xFFE0 : 0x3A6E); spr.drawRect(152, 111, 9, 9, 0x0841);
  spr.fillRect(172, 114, 8, 16, 0x6283);
  drawPixelBush(138, 130, grassCol, season == 0, 0xFFE0);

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

  int wingF = (ms / 220) % 2;
  int walkF = (ms / 240) % 2;
  if (dayPhase == 1 || dayPhase == 2) {
    // Рыбак идёт из домика (172, 114) -> к началу сходней (150, 116) -> спускается по мостику (124, 142) -> на край пирса (74, 142)
    uint32_t tf = ms % 18000UL;
    int fx = 74, fy = 142;
    bool walking = false, faceLeft = true;
    if (tf < 1200UL) {
      float k = tf / 1200.0f;
      fx = 172 - (int)(k * 22); fy = 114 + (int)(k * 2); walking = true;
    } else if (tf < 2600UL) {
      float k = (tf - 1200UL) / 1400.0f;
      fx = 150 - (int)(k * 26); fy = 116 + (int)(k * 26); walking = true;
    } else if (tf < 4200UL) {
      float k = (tf - 2600UL) / 1600.0f;
      fx = 124 - (int)(k * 50); fy = 142; walking = true;
    } else if (tf < 13500UL) {
      fx = 74; fy = 142; walking = false;
    } else if (tf < 15100UL) {
      float k = (tf - 13500UL) / 1600.0f;
      fx = 74 + (int)(k * 50); fy = 142; walking = true; faceLeft = false;
    } else if (tf < 16600UL) {
      float k = (tf - 15100UL) / 1500.0f;
      fx = 124 + (int)(k * 26); fy = 142 - (int)(k * 26); walking = true; faceLeft = false;
    } else {
      float k = (tf - 16600UL) / 1400.0f;
      fx = 150 + (int)(k * 22); fy = 116 - (int)(k * 2); walking = true; faceLeft = false;
    }

    drawSprite16(&spr_person[walking ? walkF : 0][0][0], 12, 18, fx, fy, 2, faceLeft);
    if (!walking) {
      spr.drawLine(66, 146, 46, 136, 0x7A21);
      spr.drawFastVLine(46, 136, 28, 0xFFFF);
      if (tf > 10500UL) {
        int fishY = 162 - (int)(((tf - 10500UL) * 24UL) / 3000UL);
        drawSprite16(&spr_fish_jump[0][0], 10, 6, 46, fishY, 2, false);
      }
    }

    uint32_t tg = ms % 8600;
    if (tg < 8000) {
      int gx = (dayPhase == 1) ? (255 - (int)((tg * 280) / 8000)) : (-20 + (int)((tg * 280) / 8000));
      drawSprite16(&spr_seagull[wingF][0][0], 12, 7, gx, 44, 2, dayPhase == 1);
      if (dayPhase == 2) drawSprite16(&spr_seagull[1 - wingF][0][0], 12, 7, gx - 26, 54, 2, false);
    }
  } else if (dayPhase == 3) {
    uint32_t dt = ms % 8000;
    if (dt < 7500) {
      int dx = 260 - (int)((dt * 290) / 7500);
      int wave = (int)(sinf((dt / 7500.0f) * 12.566f) * 14);
      if (wave > 0) drawSprite16(&spr_dolphin[0][0], 18, 10, dx, 188 - wave, 2, true);
    }
    uint32_t tg = (ms + 2500) % 8500;
    if (tg < 7800) drawSprite16(&spr_seagull[wingF][0][0], 12, 7, -18 + (int)((tg * 270) / 7800), 50, 2, false);
  } else {
    uint32_t tl = ms % 12600;
    if (tl < 12000) {
      int lx = -30 + (int)((tl * 300) / 12000);
      drawSprite16(&spr_fisher_boat[0][0], 24, 14, lx, 188, 2, false);
      spr.fillRect(lx + 16, 186, 5, 5, 0xFFE0);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.5Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.6А-1 ИЗ 25: БИОМ 8 (ДЕРЕВНЯ — СПРАЙТЫ И ПОСТРОЙКИ, V7.6)
// =========================================================================
const uint8_t spr_cow[2][14][22] PROGMEM = {
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,1,2,2,1},
    {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,2,1,2,2,2,2,1},{0,0,1,2,2,4,4,4,2,2,2,4,4,2,2,2,2,2,2,14,14,1},
    {0,1,2,2,4,4,4,4,2,2,4,4,4,4,2,2,2,2,2,14,1,1},{1,8,2,2,2,4,4,2,2,2,2,4,4,2,2,2,2,1,1,1,0,0},
    {1,8,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0,0,0},{0,1,2,2,2,2,2,2,14,14,14,2,2,2,2,1,0,0,0,0,0,0},
    {0,0,1,2,2,1,1,1,14,14,14,1,1,2,2,1,0,0,0,0,0,0},{0,0,1,2,2,1,0,0,1,1,1,0,0,1,2,2,1,0,0,0,0,0},
    {0,0,1,2,2,1,0,0,0,0,0,0,0,1,2,2,1,0,0,0,0,0},{0,0,1,4,4,1,0,0,0,0,0,0,0,1,4,4,1,0,0,0,0,0},
    {0,0,1,1,1,1,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,1,2,2,1},
    {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,2,1,2,2,2,2,1},{0,0,1,2,2,4,4,4,2,2,2,4,4,2,2,2,2,2,2,14,14,1},
    {0,1,2,2,4,4,4,4,2,2,4,4,4,4,2,2,2,2,2,14,1,1},{1,8,2,2,2,4,4,2,2,2,2,4,4,2,2,2,2,1,1,1,0,0},
    {1,8,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0,0,0},{0,1,2,2,2,2,2,2,14,14,14,2,2,2,2,1,0,0,0,0,0,0},
    {0,0,1,2,2,1,1,1,14,14,14,1,1,2,2,1,0,0,0,0,0,0},{0,1,2,2,1,0,0,0,1,1,1,0,0,0,1,2,2,1,0,0,0,0,0},
    {1,2,2,1,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,0,0,0,0},{1,4,4,1,0,0,0,0,0,0,0,0,0,0,0,1,4,4,1,0,0,0,0},
    {1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }

};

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
  drawPostcardSky(dayPhase, isRain, season, 8);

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

  uint16_t grassCol = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2D85 : 0xC3C2;
  spr.fillRect(0, 144, 240, 22, grassCol);
  spr.drawFastHLine(0, 144, 240, 0x0841);

  // Огород вынесен строго левее ворот амбара (X = 4..40), чтобы тропинка от ворот (X=55) была свободна!
  spr.fillRect(4, 148, 36, 14, 0x5A23); spr.drawRect(4, 148, 36, 14, 0x0841);
  for (int gx = 9; gx <= 33; gx += 12) {
    if (season == 0) {
      spr.fillRect(gx - 2, 147, 8, 3, 0xFFFF);
    } else {
      spr.drawFastVLine(gx, 143, 6, 0x1544);
      spr.drawFastVLine(gx - 2, 145, 4, 0x2EE6);
      spr.drawFastVLine(gx + 2, 145, 4, 0x2EE6);
      if (season == 2 || season == 3) {
        spr.fillRect(gx + 2, 155, 6, 5, 0xFD20); spr.drawRect(gx + 2, 155, 6, 5, 0x0841);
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

  spr.fillRect(128, 136, 26, 24, 0xB307); spr.drawRect(128, 136, 26, 24, 0x0841);
  spr.drawFastVLine(134, 137, 22, 0x7A21);
  spr.drawFastVLine(148, 137, 22, 0x7A21);
  drawPixelRoof(125, 136, 32, 10, (season == 0) ? 0xFFFF : 0xD000, season == 0);
  spr.fillRect(135, 144, 12, 15, 0x1082); spr.drawRect(135, 144, 12, 15, 0x0841);
// =========================================================================
// КОНЕЦ БЛОКА 22.6А-1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.6А-2 ИЗ 25: БИОМ 8 (АНИМАЦИЯ ПО ВРЕМЕНИ СУТОК, V7.6)
// =========================================================================
  int stepF = (ms / 200) % 2;
  int cowStep = (ms / 240) % 2;

  if (dayPhase == 1) {
    // УТРО: НЛО нет. Корова выходит из ворот амбара (55, 144) прямо вниз на дорогу (55, 182), идёт на луг (186, 182), пасётся и возвращается
    int dogX = 104 + (int)(sinf(ms / 1800.0f) * 20);
    drawSprite16(&spr_dog[stepF][0][0], 16, 11, dogX, 174, 2, cosf(ms / 1800.0f) < 0);

    uint32_t tm = ms % 16000UL;
    if (tm < 1200UL) {
      float k = tm / 1200.0f;
      drawSprite16(&spr_cow[cowStep][0][0], 22, 14, 55, 144 + (int)(k * 38), 2, false);
    } else if (tm < 4200UL) {
      float k = (tm - 1200UL) / 3000.0f;
      drawSprite16(&spr_cow[cowStep][0][0], 22, 14, 55 + (int)(k * 131), 182, 2, false);
    } else if (tm < 11500UL) {
      drawSprite16(&spr_cow[0][0][0], 22, 14, 186, 182 + (((tm / 600) % 2 == 0) ? 1 : 0), 2, true);
    } else if (tm < 14500UL) {
      float k = (tm - 11500UL) / 3000.0f;
      drawSprite16(&spr_cow[cowStep][0][0], 22, 14, 186 - (int)(k * 131), 182, 2, true);
    } else {
      float k = (tm - 14500UL) / 1500.0f;
      drawSprite16(&spr_cow[cowStep][0][0], 22, 14, 55, 182 - (int)(k * 38), 2, true);
    }
  } else if (dayPhase == 2) {
    // ДЕНЬ: Корова выходит из ворот по дорожке (55, 144 -> 55, 182 -> 186, 182) -> прилетает НЛО -> лучом поднимает корову и улетает
    uint32_t tc = ms % 14500UL;
    int cowX = 186, cowY = 182;
    bool cowVisible = false;
    bool cowFaceLeft = false;
    bool cowMoving = false;
    int ufoX = -40, ufoY = 54;
    bool beam = false;
    bool dogBark = false;

    if (tc < 1100UL) {
      float k = tc / 1100.0f;
      cowX = 55; cowY = 144 + (int)(k * 38);
      cowVisible = true; cowMoving = true;
    } else if (tc < 3800UL) {
      float k = (tc - 1100UL) / 2700.0f;
      cowX = 55 + (int)(k * 131); cowY = 182;
      cowVisible = true; cowMoving = true;
    } else if (tc < 6500UL) {
      cowVisible = true; cowFaceLeft = true;
      float k = (tc - 3800UL) / 2700.0f;
      ufoX = -30 + (int)(k * (cowX + 30));
      dogBark = true;
    } else if (tc < 10500UL) {
      ufoX = cowX; beam = true; dogBark = true; cowFaceLeft = true;
      float k = (tc - 6500UL) / 4000.0f;
      cowY = 182 - (int)(k * 112);
      cowVisible = (cowY > 76);
    } else {
      float k = (tc - 10500UL) / 4000.0f;
      ufoX = cowX + (int)(k * 110);
      dogBark = true;
    }

    int dogX = dogBark ? (134 + (int)(sinf(ms / 120.0f) * 4)) : 112;
    int dogJump = dogBark ? abs((int)(sinf(ms / 110.0f) * 5)) : 0;
    drawSprite16(&spr_dog[dogBark ? stepF : 0][0][0], 16, 11, dogX, 174 - dogJump, 2, false);
    if (dogBark && ((ms / 180) % 2 == 0)) {
      spr.drawLine(dogX + 18, 162 - dogJump, dogX + 24, 158 - dogJump, 0xFFFF);
      spr.drawLine(dogX + 19, 167 - dogJump, dogX + 25, 167 - dogJump, 0xFFE0);
    }
    if (beam) {
      for (int dy = 0; dy < 118; dy += 2) spr.drawFastHLine(ufoX - 4 - dy / 6, ufoY + 12 + dy, 8 + dy / 3, 0x2EE6);
    }
    if (cowVisible) drawSprite16(&spr_cow[cowMoving ? cowStep : 0][0][0], 22, 14, cowX, cowY, 2, cowFaceLeft);
    if (ufoX > -35 && ufoX < 280) drawUfoAlien(ufoX, ufoY + (int)(sinf(ms / 300.0f) * 3), 2, ms);
  } else if (dayPhase == 3) {
    // ВЕЧЕР: НЛО опускает корову на луг (186, 182) и улетает -> корова по дорожке (186, 182 -> 55, 182 -> 55, 144) уходит в амбар
    uint32_t te = ms % 14500UL;
    int cowX = 186, cowY = 74;
    bool cowVisible = false;
    bool cowMoving = false;
    int ufoX = -40, ufoY = 54;
    bool beam = false;

    if (te < 2800UL) {
      float k = te / 2800.0f;
      ufoX = 270 - (int)(k * (270 - cowX));
    } else if (te < 6800UL) {
      ufoX = cowX; beam = true; cowVisible = true;
      float k = (te - 2800UL) / 4000.0f;
      cowY = 74 + (int)(k * 108);
    } else if (te < 9800UL) {
      float k = (te - 6800UL) / 3000.0f;
      ufoX = cowX - (int)(k * 225);
      cowVisible = true; cowY = 182;
    } else if (te < 13000UL) {
      float k = (te - 9800UL) / 3200.0f;
      cowX = 186 - (int)(k * 131); cowY = 182;
      cowVisible = true; cowMoving = true;
    } else {
      float k = (te - 13000UL) / 1500.0f;
      cowX = 55; cowY = 182 - (int)(k * 38);
      cowVisible = true; cowMoving = true;
    }

    int dogX = 116 + (int)(sinf(ms / 1500.0f) * 16);
    drawSprite16(&spr_dog[stepF][0][0], 16, 11, dogX, 174, 2, cosf(ms / 1500.0f) < 0);
    if (beam) {
      for (int dy = 0; dy < 118; dy += 2) spr.drawFastHLine(ufoX - 4 - dy / 6, ufoY + 12 + dy, 8 + dy / 3, 0x5E7F);
    }
    if (cowVisible) drawSprite16(&spr_cow[cowMoving ? cowStep : 0][0][0], 22, 14, cowX, cowY, 2, true);
    if (ufoX > -35 && ufoX < 280) drawUfoAlien(ufoX, ufoY + (int)(sinf(ms / 300.0f) * 3), 2, ms);
  } else {
    // НОЧЬ: пёс спит в будке, корова спит на сене у амбара
    spr.fillRect(136, 148, 10, 10, 0xFD20);
    spr.fillRect(136, 146, 3, 3, 0x7A21);
    spr.fillRect(143, 146, 3, 3, 0x7A21);
    spr.drawFastHLine(137, 151, 2, 0x0841);
    spr.drawFastHLine(142, 151, 2, 0x0841);
    spr.fillRect(140, 153, 2, 2, 0x0841);
    spr.fillRect(136, 158, 4, 2, 0xFDE8); spr.drawRect(136, 158, 4, 2, 0x0841);
    spr.fillRect(142, 158, 4, 2, 0xFDE8); spr.drawRect(142, 158, 4, 2, 0x0841);

    int zOff = (ms / 350) % 8;
    spr.drawFastHLine(148, 124 - zOff, 4, 0x5E7F);
    spr.drawLine(151, 124 - zOff, 148, 127 - zOff, 0x5E7F);
    spr.drawFastHLine(148, 127 - zOff, 4, 0x5E7F);

    drawSprite16(&spr_cow_sleep[0][0], 22, 10, 92, 142, 2, false);
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.6А-2 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.6Б (ЧАСТЬ 1) ИЗ 25: СПРАЙТЫ ЛЕСНОЙ ПОЛЯНЫ (V7.6)
// =========================================================================
const uint8_t spr_deer[2][19][20] PROGMEM = {
  {
    {0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0,1,0,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,1,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,1,9,1,9,9,9,6,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,9,1,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,1,9,9,1,0,0,0,0,0},
    {0,0,0,1,1,1,1,1,1,1,1,9,9,9,1,0,0,0,0,0},{0,0,1,9,9,9,2,9,9,2,9,9,9,1,0,0,0,0,0,0},
    {0,1,2,9,9,2,9,9,2,9,9,9,9,1,0,0,0,0,0,0},{1,2,1,9,9,9,9,9,9,9,9,9,1,0,0,0,0,0,0},
    {0,1,0,1,9,9,9,9,9,9,9,9,1,0,0,0,0,0,0,0},{0,0,0,0,1,9,9,1,1,1,9,9,1,0,0,0,0,0,0,0},
    {0,0,0,0,1,9,1,0,0,0,1,9,1,0,0,0,0,0,0,0},{0,0,0,0,1,9,1,0,0,0,1,9,1,0,0,0,0,0,0,0},
    {0,0,0,0,1,9,1,0,0,0,1,9,1,0,0,0,0,0,0,0},{0,0,0,0,1,4,1,0,0,0,1,4,1,0,0,0,0,0,0,0},
    {0,0,0,0,1,1,1,0,0,0,1,1,1,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0,1,0,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,1,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,1,9,1,9,9,9,6,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,9,1,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,1,9,9,1,0,0,0,0,0},
    {0,0,0,1,1,1,1,1,1,1,1,9,9,9,1,0,0,0,0,0},{0,0,1,9,9,9,2,9,9,2,9,9,9,1,0,0,0,0,0,0},
    {0,1,2,9,9,2,9,9,2,9,9,9,9,1,0,0,0,0,0,0},{1,2,1,9,9,9,9,9,9,9,9,9,1,0,0,0,0,0,0},
    {0,1,0,1,9,9,9,9,9,9,9,9,1,0,0,0,0,0,0,0},{0,0,0,1,9,9,1,1,1,1,9,9,1,0,0,0,0,0,0,0},
    {0,0,1,9,1,0,0,0,0,0,0,1,9,1,0,0,0,0,0,0},{0,1,9,1,0,0,0,0,0,0,0,0,1,9,1,0,0,0,0,0},
    {0,1,4,1,0,0,0,0,0,0,0,0,1,4,1,0,0,0,0,0},{0,1,1,1,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_fox[2][11][18] PROGMEM = {
  {
    {0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0,0},{0,0,0,0,0,0,0,0,0,1,6,6,1,1,6,6,1,0},
    {0,0,0,0,0,0,0,0,0,1,6,1,6,6,6,6,1,1},{0,1,1,1,0,0,0,0,0,1,6,6,6,2,2,2,6,1},
    {1,2,2,6,1,1,1,1,1,6,6,6,6,2,2,2,1,0},{1,2,6,6,6,6,6,6,6,6,6,6,6,1,1,0,0,0},
    {0,1,1,1,6,6,6,6,6,6,6,6,1,0,0,0,0,0},{0,0,0,0,1,6,1,1,1,1,6,6,1,0,0,0,0,0},
    {0,0,0,0,1,6,1,0,0,0,1,6,1,0,0,0,0,0},{0,0,0,0,1,4,1,0,0,0,1,4,1,0,0,0,0,0},{0,0,0,0,1,1,1,0,0,0,1,1,1,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0,0},{0,0,0,0,0,0,0,0,0,1,6,6,1,1,6,6,1,0},
    {0,0,0,0,0,0,0,0,0,1,6,1,6,6,6,6,1,1},{0,1,1,1,0,0,0,0,0,1,6,6,6,2,2,2,6,1},
    {1,2,2,6,1,1,1,1,1,6,6,6,6,2,2,2,1,0},{1,2,6,6,6,6,6,6,6,6,6,6,6,1,1,0,0,0},
    {0,1,1,1,6,6,6,6,6,6,6,6,1,0,0,0,0,0},{0,0,0,1,6,1,1,1,1,1,1,6,1,0,0,0,0,0},
    {0,0,1,6,1,0,0,0,0,0,0,1,6,1,0,0,0,0},{0,0,1,4,1,0,0,0,0,0,0,1,4,1,0,0,0,0},{0,0,1,1,1,0,0,0,0,0,0,1,1,1,0,0,0,0}
  }
};

const uint8_t spr_hedgehog[7][12] PROGMEM = {
  {0,0,0,1,1,1,1,1,0,0,0,0},{0,0,1,4,1,4,1,4,1,0,0,0},{0,1,4,1,4,1,4,1,4,1,0,0},
  {1,4,1,4,1,4,1,8,8,8,1,0},{1,4,4,4,4,4,8,8,1,8,8,1},{0,1,1,1,1,1,1,1,1,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_owl[12][10] PROGMEM = {
  {0,1,1,0,0,0,0,1,1,0},{0,1,8,1,1,1,1,8,1,0},{1,8,8,8,8,8,8,8,8,1},
  {1,8,7,1,8,8,1,7,8,1},{1,8,7,7,6,6,7,7,8,1},{1,8,8,8,8,8,8,8,8,1},
  {1,8,9,2,9,9,2,9,8,1},{1,8,9,9,2,2,9,9,8,1},{0,1,8,9,9,9,9,8,1,0},
  {0,0,1,1,1,1,1,1,0,0},{0,0,1,6,1,1,6,1,0,0},{0,0,0,0,0,0,0,0,0,0}
};
// =========================================================================
// НАЧАЛО БЛОКА 22.6Б (ЧАСТЬ 2) ИЗ 25: ОТРИСОВКА БИОМА 9 (ЛЕСНАЯ ПОЛЯНА, V7.6)
// =========================================================================
void drawBiome9_Forest(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season, 9);

  uint16_t hillCol = isNight ? 0x11C9 : (season == 0) ? 0xCE7F : (season == 1) ? 0x4EC7 : (season == 2) ? 0x2545 : 0xB382;
  for (int x = 0; x < 240; x++) {
    int hy = 128 - (int)(sinf(x / 52.0f) * 8) - (int)(cosf(x / 28.0f) * 4);
    spr.drawFastVLine(x, hy, 144 - hy, hillCol);
  }
  uint16_t gCol = isNight ? 0x0989 : (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2EE6 : 0xC3C2;
  spr.fillRect(0, 144, 240, 96, gCol);
  spr.drawFastHLine(0, 144, 240, 0x0841);

  uint16_t pineC = (season == 0) ? 0x1544 : 0x1C84;
  uint16_t l1 = (season == 0) ? 0xFFFF : (season == 1) ? 0x6F2A : (season == 2) ? 0x2EE6 : 0xE321;
  uint16_t l2 = (season == 0) ? 0xCE7F : (season == 1) ? 0x4EC7 : (season == 2) ? 0x4EC8 : 0xFFE0;
  drawPixelPineTree(22, 146, 52, pineC, season == 0);
  drawPixelTree(56, 148, l1, l2);
  drawPixelPineTree(186, 146, 54, pineC, season == 0);
  drawPixelTree(218, 148, l1, l2);

  spr.fillRect(102, 152, 42, 4, 0x1C84);
  for (int y = 156; y < 240; y += 6) {
    int bx = 123 + (int)(sinf(y / 14.0f) * 14);
    spr.fillRect(bx - 16, y, 32, 6, isNight ? 0x0969 : 0x1D9B);
    spr.drawPixel(bx - 16, y, 0x0841);
    spr.drawPixel(bx + 15, y, 0x0841);
  }
  spr.fillRect(94, 174, 58, 7, 0x7A21); spr.drawRect(94, 174, 58, 7, 0x0841);
  spr.drawFastVLine(98, 169, 6, 0x0841); spr.drawFastVLine(148, 169, 6, 0x0841);

  drawPixelBush(14, 154, l1, season == 0, 0xE041);
  drawPixelBush(224, 156, l1, season == 0, 0xFFE0);
  drawPixelStump(76, 158, season == 0);
  drawPixelRock(34, 212, 16, 6, season == 0);
  drawPixelRock(188, 218, 14, 5, season == 0);
  drawPixelGrassTuft(44, 172, season);
  drawPixelGrassTuft(172, 166, season);
  drawPixelGrassTuft(62, 224, season);
  drawPixelGrassTuft(204, 228, season);
  if (season != 0) {
    drawPixelMushroom(86, 160, true);
    drawPixelMushroom(162, 214, false);
    drawPixelMushroom(48, 226, true);
  }

  int stepF = (ms / 220) % 2;
  if (dayPhase == 1) {
    uint32_t td = ms % 11000;
    if (td < 9500) {
      int dx = -25 + (int)((td * 290) / 9500);
      drawSprite16(&spr_deer[stepF][0][0], 20, 19, dx, 186, 2, false);
    }
    uint32_t tb = ms % 7000;
    if (tb < 6000) {
      int bx = 250 - (int)((tb * 270) / 6000);
      int by = 78 + (int)(sinf(ms / 250.0f) * 6);
      spr.fillRect(bx - 3, by - 2, 3, 4, 0xFB38);
      spr.fillRect(bx + 1, by - 2, 3, 4, 0xFFE0);
    }
  } else if (dayPhase == 2) {
    uint32_t tf = ms % 9500;
    if (tf < 8200) {
      int fx = 260 - (int)((tf * 290) / 8200);
      drawSprite16(&spr_fox[stepF][0][0], 18, 11, fx, 194, 2, true);
    }
    uint32_t th = (ms + 3000) % 10500;
    if (th < 9000) {
      int hx = -20 + (int)((th * 280) / 9000);
      drawSprite16(&spr_hedgehog[0][0], 12, 7, hx, 218, 2, false);
    }
  } else if (dayPhase == 3) {
    drawPixelFireplaceFire(176, 186, ms);
    drawSprite16(&spr_fox[0][0][0], 18, 11, 204, 192, 2, true);
    drawSprite16(&spr_hedgehog[0][0], 12, 7, 68, 206, 2, false);
  } else {
    drawSprite16(&spr_owl[0][0], 10, 12, 208, 112, 2, true);
    for (int i = 0; i < 10; i++) {
      int fx = 20 + ((i * 23 + (int)(sinf(ms / 800.0f + i) * 16)) % 200);
      int fy = 120 + ((i * 17 + (int)(cosf(ms / 700.0f + i) * 14)) % 95);
      if (((ms / 220 + i) % 3) != 0) spr.fillRect(fx, fy, 2, 2, 0xFFE0);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.6Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.7А (ЧАСТЬ 1) ИЗ 25: СПРАЙТЫ ЗАМКА (V7.6)
// =========================================================================
const uint8_t spr_knight_horse[2][19][22] PROGMEM = {
  {
    {0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,1,3,3,3,1,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,1,3,10,3,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,1,3,3,3,3,3,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,5,5,3,3,3,5,5,1,0,0,0,0,0,1,1},{0,0,0,0,0,1,5,5,1,3,3,3,1,5,5,1,0,0,0,1,2,2},
    {0,0,0,0,1,5,5,1,1,1,1,1,1,1,1,1,1,1,1,2,1,2},{0,0,0,1,1,1,1,8,8,8,8,8,8,8,8,8,8,2,2,2,2,1},
    {0,0,1,4,4,8,8,8,8,8,8,8,8,8,8,8,8,8,2,1,1,0},{0,1,4,4,1,8,8,8,5,5,5,8,8,8,8,8,8,1,0,0,0,0},
    {0,1,4,1,0,1,8,8,8,8,8,8,8,8,8,8,1,0,0,0,0,0},{0,1,1,0,0,0,1,8,8,1,1,1,1,8,8,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,8,1,0,0,0,0,1,8,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,8,1,0,0,0,0,1,8,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,8,1,0,0,0,0,1,8,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,4,1,0,0,0,0,1,4,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,1,1,0,0,0,0,1,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,1,3,3,3,1,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,1,3,10,3,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,1,3,3,3,3,3,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,5,5,3,3,3,5,5,1,0,0,0,0,0,1,1},{0,0,0,0,0,1,5,5,1,3,3,3,1,5,5,1,0,0,0,1,2,2},
    {0,0,0,0,1,5,5,1,1,1,1,1,1,1,1,1,1,1,1,2,1,2},{0,0,0,1,1,1,1,8,8,8,8,8,8,8,8,8,8,2,2,2,2,1},
    {0,0,1,4,4,8,8,8,8,8,8,8,8,8,8,8,8,8,2,1,1,0},{0,1,4,4,1,8,8,8,5,5,5,8,8,8,8,8,8,1,0,0,0,0},
    {0,1,4,1,0,1,8,8,8,8,8,8,8,8,8,8,1,0,0,0,0,0},{0,1,1,0,0,1,8,8,1,1,1,1,1,8,8,1,0,0,0,0,0,0},
    {0,0,0,0,1,8,1,0,0,0,0,0,0,0,1,8,1,0,0,0,0,0},{0,0,0,1,8,1,0,0,0,0,0,0,0,0,0,1,8,1,0,0,0,0},
    {0,0,0,1,4,1,0,0,0,0,0,0,0,0,0,1,4,1,0,0,0,0},{0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_dragon[2][15][24] PROGMEM = {
  {
    {0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,1,1,1,1,0,0,0},{0,0,0,0,0,1,12,12,12,12,1,0,0,0,0,0,1,12,12,12,12,1,0,0},
    {0,0,0,0,1,12,12,6,12,12,12,1,0,0,0,1,12,12,7,1,12,12,1,0},{0,0,0,0,1,12,12,12,12,12,1,0,0,0,0,1,12,12,12,12,12,6,1,0},
    {0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,1,12,12,12,1,1,0,0},{1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,12,12,12,1,0,0,0,0},
    {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,12,12,12,1,0,0,0,0,0},{0,0,1,12,12,12,12,12,12,12,12,12,12,12,12,12,12,1,0,0,0,0,0,0},
    {0,0,0,1,12,12,7,7,7,7,7,7,7,7,12,12,1,0,0,0,0,0,0,0},{0,0,0,0,1,1,12,12,1,1,1,12,12,1,1,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,1,12,1,0,0,0,0,1,12,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,1,1,1,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,12,12,12,12,1,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,12,12,7,1,12,12,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,12,12,12,12,12,6,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,12,12,12,1,1,0,0},{1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,12,12,12,1,0,0,0,0},
    {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,12,12,12,1,0,0,0,0,0},{0,0,1,12,12,12,1,1,1,1,12,12,12,12,12,12,12,1,0,0,0,0,0,0},
    {0,0,0,1,12,1,12,12,12,12,1,7,7,7,12,12,1,0,0,0,0,0,0,0},{0,0,0,0,1,1,1,12,12,1,1,12,12,1,1,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,1,12,1,1,1,0,0,1,12,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,1,1,1,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_sentry[2][13][10] PROGMEM = {
  {
    {0,0,0,1,1,1,0,0,1,0},{0,0,1,3,3,3,1,0,1,0},{0,0,1,3,10,3,1,0,1,0},{0,0,0,1,1,1,0,0,1,0},
    {0,0,1,5,5,5,1,1,1,0},{0,1,3,5,7,5,3,1,1,0},{0,1,3,5,5,5,3,0,1,0},{0,0,1,4,4,4,1,0,1,0},
    {0,0,1,4,1,4,1,0,1,0},{0,0,1,4,1,4,1,0,1,0},{0,0,1,1,1,1,1,0,1,0},{0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,1,1,1,0,0,1,0},{0,0,1,3,3,3,1,0,1,0},{0,0,1,3,10,3,1,0,1,0},{0,0,0,1,1,1,0,0,1,0},
    {0,0,1,5,5,5,1,1,1,0},{0,1,3,5,7,5,3,1,1,0},{0,1,3,5,5,5,3,0,1,0},{0,0,1,4,4,4,1,0,1,0},
    {0,1,4,1,0,1,4,1,1,0},{1,4,1,0,0,0,1,4,1,0},{1,1,1,0,0,0,1,1,1,0},{0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_guard[17][12] PROGMEM = {
  {0,0,0,0,1,1,1,1,0,0,0,0},{0,0,0,1,3,3,3,3,1,0,1,0},{0,0,0,1,3,10,10,3,1,0,1,0},
  {0,0,0,1,3,3,3,3,1,0,1,0},{0,0,0,0,1,1,1,1,0,0,1,0},{0,0,1,1,5,5,5,5,1,1,1,0},
  {0,1,3,3,5,7,7,5,3,3,1,0},{0,1,3,3,5,5,5,5,3,3,1,0},{0,1,3,3,5,5,5,5,3,3,1,0},
  {0,0,1,1,4,4,4,4,1,1,1,0},{0,0,0,1,4,4,4,4,1,0,1,0},{0,0,0,1,4,1,1,4,1,0,1,0},
  {0,0,0,1,4,1,1,4,1,0,1,0},{0,0,0,1,4,1,1,4,1,0,1,0},{0,0,0,1,3,1,1,3,1,0,1,0},
  {0,0,0,1,1,1,1,1,1,0,1,0},{0,0,0,0,0,0,0,0,0,0,0,0}
};
// =========================================================================
// НАЧАЛО БЛОКА 22.7А (ЧАСТЬ 2) ИЗ 25: ОТРИСОВКА БИОМА 10 (ЗАМОК, V7.6)
// =========================================================================
void drawCastleMerlons(int x0, int y0, int w, uint16_t col, bool snow) {
  for (int x = x0; x < x0 + w; x += 6) {
    spr.fillRect(x, y0 - 4, 4, 4, col);
    spr.drawRect(x, y0 - 4, 4, 4, 0x0841);
    if (snow) spr.drawFastHLine(x, y0 - 5, 4, 0xFFFF);
  }
}

void drawCastleTorch(int tx, int ty, uint32_t ms) {
  spr.fillRect(tx - 1, ty, 3, 7, 0x5A23); spr.drawRect(tx - 1, ty, 3, 7, 0x0841);
  int f = (ms / 140) % 2;
  spr.fillRect(tx - 2, ty - 4 - f, 5, 4 + f, 0xFD20);
  spr.fillRect(tx - 1, ty - 3 - f, 3, 3, 0xFFE0);
}

void drawBiome10_Castle(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool torchesOn = (isNight || dayPhase == 3 || isRain);
  drawPostcardSky(dayPhase, isRain, season, 10);

  uint16_t hCol = isNight ? 0x11C9 : (season == 0) ? 0xCE7F : (season == 1) ? 0x4EC7 : (season == 2) ? 0x2545 : 0xB382;
  for (int x = 0; x < 240; x++) {
    int hy = 132 - (int)(sinf(x / 46.0f) * 10);
    spr.drawFastVLine(x, hy, 148 - hy, hCol);
  }
  uint16_t gCol = isNight ? 0x0989 : (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2EE6 : 0xC3C2;
  spr.fillRect(0, 148, 240, 92, gCol);
  spr.drawFastHLine(0, 148, 240, 0x0841);

  uint16_t stL = isNight ? 0x528A : 0xAD55;
  uint16_t stD = isNight ? 0x39E7 : 0x8410;
  uint16_t roofC = (season == 0) ? 0xFFFF : 0xB800;

  spr.fillRect(104, 48, 32, 98, stL); spr.drawRect(104, 48, 32, 98, 0x0841);
  drawPixelRoof(100, 48, 40, 22, roofC, season == 0);
  spr.drawFastVLine(120, 16, 12, 0x0841);
  spr.fillRect(121, 17, 10 + ((ms / 240) % 2), 6, 0xE041);

  spr.fillRect(62, 74, 116, 72, stD); spr.drawRect(62, 74, 116, 72, 0x0841);
  drawCastleMerlons(64, 74, 112, stL, season == 0);

  spr.fillRect(46, 62, 24, 84, stL);  spr.drawRect(46, 62, 24, 84, 0x0841);
  spr.fillRect(170, 62, 24, 84, stL); spr.drawRect(170, 62, 24, 84, 0x0841);
  drawPixelRoof(43, 62, 30, 18, roofC, season == 0);
  drawPixelRoof(167, 62, 30, 18, roofC, season == 0);
  spr.fillRect(56, 76, 4, 12, torchesOn ? 0xFFE0 : 0x18E3);
  spr.fillRect(180, 76, 4, 12, torchesOn ? 0xFFE0 : 0x18E3);

  spr.fillRect(104, 108, 32, 38, 0x1082); spr.drawRect(104, 108, 32, 38, 0x0841);
  for (int gx = 109; gx <= 131; gx += 5) spr.drawFastVLine(gx, 109, 36, 0x528A);
  for (int gy = 114; gy <= 140; gy += 6) spr.drawFastHLine(105, gy, 30, 0x528A);
  if (torchesOn) {
    drawCastleTorch(97, 116, ms);
    drawCastleTorch(143, 116, ms);
  }

  spr.fillRect(0, 156, 240, 26, isNight ? 0x0969 : 0x1B94);
  spr.drawFastHLine(0, 156, 240, 0x0841);
  spr.drawFastHLine(0, 182, 240, 0x0841);
  spr.fillRect(102, 146, 36, 38, 0x7A21); spr.drawRect(102, 146, 36, 38, 0x0841);
  for (int py = 150; py <= 180; py += 5) spr.drawFastHLine(103, py, 34, 0x41A1);

  spr.fillRect(98, 184, 44, 56, 0x8C71);
  spr.drawFastVLine(98, 184, 56, 0x0841); spr.drawFastVLine(142, 184, 56, 0x0841);
  drawPixelTree(22, 152, (season == 0) ? 0xFFFF : 0x2EE6, (season == 0) ? 0xCE7F : 0x1C84);
  drawPixelTree(218, 152, (season == 0) ? 0xFFFF : 0x2EE6, (season == 0) ? 0xCE7F : 0x1C84);
  drawPixelRock(36, 218, 16, 6, season == 0);
  drawPixelRock(202, 214, 14, 5, season == 0);
  drawPixelBush(58, 224, (season == 0) ? 0xFFFF : 0x2EE6, season == 0, 0xFFE0);
  drawPixelBush(182, 226, (season == 0) ? 0xFFFF : 0x2EE6, season == 0, 0xE041);

  int stepF = (ms / 200) % 2;
  int sentryX = 120 + (int)(sinf(ms / 1800.0f) * 34);
  drawSprite16(&spr_sentry[stepF][0][0], 10, 13, sentryX, 60, 2, cosf(ms / 1800.0f) < 0);

  if (dayPhase == 1) {
    drawSprite16(&spr_guard[0][0], 12, 17, 86, 130, 2, false);
    drawSprite16(&spr_guard[0][0], 12, 17, 154, 130, 2, true);
  } else if (dayPhase == 2) {
    uint32_t tk = ms % 11000;
    if (tk < 9000) drawSprite16(&spr_knight_horse[stepF][0][0], 22, 19, -30 + (int)((tk * 300) / 9000), 196, 2, false);
  } else if (dayPhase == 3) {
    drawSprite16(&spr_guard[0][0], 12, 17, 86, 130, 2, false);
    drawSprite16(&spr_guard[0][0], 12, 17, 154, 130, 2, true);
    uint32_t td = ms % 11500;
    if (td < 9500) {
      int dx = 270 - (int)((td * 310) / 9500);
      int dy = 42 + (int)(sinf(ms / 380.0f) * 5);
      drawSprite16(&spr_dragon[(ms / 240) % 2][0][0], 24, 15, dx, dy, 2, true);
      if ((ms / 450) % 3 == 0) {
        spr.fillRect(dx - 32, dy + 2, 10, 4, 0xFD20);
        spr.fillRect(dx - 28, dy + 3, 6, 2, 0xFFE0);
      }
    }
  } else {
    drawSprite16(&spr_guard[0][0], 12, 17, 86, 130, 2, false);
    drawSprite16(&spr_guard[0][0], 12, 17, 154, 130, 2, true);
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.7А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.7Б (ЧАСТЬ 1) ИЗ 25: СПРАЙТЫ ПРАЗДНИЧНЫХ ОТКРЫТОК (V7.6)
// =========================================================================
const uint8_t spr_santa_sleigh[2][16][36] PROGMEM = {
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0,0,0,0,1,0,1,0,0,0,0},
    {0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1,1,0,0,0,0},
    {0,0,0,1,5,5,5,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,1,0,0,0,0,1,9,9,1,0,0,0},
    {0,0,0,1,2,14,1,2,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,1,9,1,0,0,0,1,9,1,9,5,1,0},
    {0,0,0,1,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,1,0,0,0,0,1,9,9,1,0,0},
    {0,1,1,1,5,5,5,5,1,0,0,0,0,0,0,0,0,1,1,1,1,1,9,9,1,0,0,0,1,1,9,9,1,0,0,0},
    {1,12,12,1,5,7,5,5,1,0,0,0,0,0,0,0,1,9,9,9,9,9,9,1,0,0,0,1,9,9,9,9,1,0,0,0},
    {1,11,7,1,5,5,5,5,1,0,0,0,0,0,0,1,9,9,9,9,9,9,1,0,0,0,1,9,9,9,9,1,0,0,0,0},
    {1,5,5,1,1,1,1,1,1,1,1,1,1,1,0,1,9,9,9,9,9,9,1,1,1,1,9,9,9,9,9,1,0,0,0,0},
    {1,5,5,5,5,5,5,5,5,5,5,5,5,1,7,7,1,9,1,1,9,1,7,7,1,9,1,1,9,1,0,0,0,0,0,0},
    {0,1,5,5,5,5,5,5,5,5,5,5,1,0,0,0,1,9,1,0,1,9,1,0,1,9,1,0,1,9,1,0,0,0,0,0},
    {0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,8,1,0,1,8,1,0,1,8,1,0,1,8,1,0,0,0,0,0},
    {0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,0,1,1,1,0,1,1,1,0,1,1,1,0,1,1,1,0,0,0,0,0},
    {0,1,7,7,7,7,7,7,7,7,7,7,7,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {1,7,1,1,1,1,1,1,1,1,1,1,1,7,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0,0,0,0,1,0,1,0,0,0,0},
    {0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1,1,0,0,0,0},
    {0,0,0,1,5,5,5,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,1,0,0,0,0,1,9,9,1,0,0,0},
    {0,0,0,1,2,14,1,2,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,1,9,1,0,0,0,1,9,1,9,5,1,0},
    {0,0,0,1,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,1,0,0,0,0,1,9,9,1,0,0},
    {0,1,1,1,5,5,5,5,1,0,0,0,0,0,0,0,0,1,1,1,1,1,9,9,1,0,0,0,1,1,9,9,1,0,0,0},
    {1,12,12,1,5,7,5,5,1,0,0,0,0,0,0,0,1,9,9,9,9,9,9,1,0,0,0,1,9,9,9,9,1,0,0,0},
    {1,11,7,1,5,5,5,5,1,0,0,0,0,0,0,1,9,9,9,9,9,9,1,0,0,0,1,9,9,9,9,1,0,0,0,0},
    {1,5,5,1,1,1,1,1,1,1,1,1,1,1,0,1,9,9,9,9,9,9,1,1,1,1,9,9,9,9,9,1,0,0,0,0},
    {1,5,5,5,5,5,5,5,5,5,5,5,5,1,7,7,1,9,1,1,9,1,7,7,1,9,1,1,9,1,0,0,0,0,0,0},
    {0,1,5,5,5,5,5,5,5,5,5,5,1,0,0,1,9,1,0,0,0,1,9,1,1,9,1,0,0,0,1,9,1,0,0,0},
    {0,0,1,1,1,1,1,1,1,1,1,1,0,0,1,8,1,0,0,0,0,0,1,8,8,1,0,0,0,0,0,1,8,1,0,0},
    {0,0,0,1,0,0,0,0,0,1,0,0,0,0,1,1,1,0,0,0,0,0,1,1,1,1,0,0,0,0,0,1,1,1,0,0},
    {0,1,7,7,7,7,7,7,7,7,7,7,7,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {1,7,1,1,1,1,1,1,1,1,1,1,1,7,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

void drawHolidaySnowGlobeBase(int cx, int yBase) {
  spr.fillRect(cx - 58, yBase, 116, 14, 0x7A21); spr.drawRect(cx - 58, yBase, 116, 14, 0x0841);
  spr.fillRect(cx - 64, yBase + 14, 128, 12, 0x5A23); spr.drawRect(cx - 64, yBase + 14, 128, 12, 0x0841);
  spr.fillRect(cx - 32, yBase + 3, 64, 8, 0xFFE0); spr.drawRect(cx - 32, yBase + 3, 64, 8, 0x0841);
}

void drawHolidaySnowGlobeGlass(int cx, int cy, int R) {
  spr.drawCircle(cx, cy, R, 0x8F7F);
  spr.drawCircle(cx, cy, R - 1, 0xDEFB);
  spr.drawCircle(cx, cy, R + 1, 0x0841);
  spr.drawLine(cx - 58, cy - 32, cx - 44, cy - 52, 0xFFFF);
  spr.drawLine(cx - 57, cy - 32, cx - 43, cy - 52, 0xFFFF);
}

void drawHoliday1_NewYearGlobe(uint32_t ms) {
  spr.fillRect(0, 0, 240, 240, 0x0822);
  for (int i = 0; i < 24; i++) {
    int sx = (i * 47 + 13) % 234 + 3, sy = (i * 31 + 7) % 190 + 4;
    spr.drawPixel(sx, sy, ((ms / 320 + i) % 3 == 0) ? 0xFFE0 : 0xFFFF);
  }
  int cx = 120, cy = 112, R = 94;
  for (int dy = -R; dy <= R; dy++) {
    int hw = (int)sqrtf((float)(R * R - dy * dy));
    int y = cy + dy;
    uint16_t c = (y > 162) ? 0xFFFF : blend565(((dy + R) * 255) / (R * 2), 0x0844, 0x1B94);
    spr.drawFastHLine(cx - hw, y, hw * 2, c);
  }
  spr.drawFastHLine(cx - 78, 162, 156, 0x0841);
  drawPixelPineTree(88, 164, 62, 0x1C84, true);
  uint16_t bCol[4] = {0xE041, 0xFFE0, 0x5E7F, 0xF81F};
  for (int b = 0; b < 8; b++) {
    int bx = 88 + ((b % 3) - 1) * (5 + b), by = 112 + b * 6;
    spr.fillRect(bx - 1, by - 1, 3, 3, bCol[(b + ms / 300) % 4]);
  }
  spr.fillRect(86, 98, 4, 4, 0xFFE0);
  spr.fillRect(62, 156, 10, 8, 0xE041); spr.drawRect(62, 156, 10, 8, 0x0841);
  spr.drawFastVLine(67, 156, 8, 0xFFE0);
  spr.fillRect(106, 157, 9, 7, 0x1B5B); spr.drawRect(106, 157, 9, 7, 0x0841);
  spr.drawFastVLine(110, 157, 7, 0xFFE0);

  spr.fillCircle(148, 156, 9, 0xFFFF); spr.drawCircle(148, 156, 9, 0x0841);
  spr.fillCircle(148, 143, 7, 0xFFFF); spr.drawCircle(148, 143, 7, 0x0841);
  spr.fillCircle(148, 133, 5, 0xFFFF); spr.drawCircle(148, 133, 5, 0x0841);
  spr.fillRect(144, 124, 8, 5, 0xE041); spr.drawRect(144, 124, 8, 5, 0x0841);
  spr.fillRect(143, 138, 10, 3, 0xE041);
  spr.drawFastHLine(144, 133, 4, 0xFD20);

  for (int i = 0; i < 26; i++) {
    int sx = cx - 68 + ((i * 23 + (int)(sinf(ms / 600.0f + i) * 8)) % 136);
    int sy = cy - 68 + ((i * 19 + (ms / 45)) % 124);
    if ((sx - cx) * (sx - cx) + (sy - cy) * (sy - cy) < (R - 6) * (R - 6)) spr.fillRect(sx, sy, 2, 2, 0xFFFF);
  }
  uint32_t ts = ms % 9500;
  if (ts < 8500) {
    int sx = cx - 72 + (int)((ts * 144) / 8500);
    int sy = 56 + (int)(sinf(ms / 350.0f) * 4);
    drawSprite16(&spr_santa_sleigh[(ms / 180) % 2][0][0], 36, 16, sx, sy, 2, false);
  }
  drawHolidaySnowGlobeGlass(cx, cy, R);
  drawHolidaySnowGlobeBase(cx, 204);
}
// =========================================================================
// НАЧАЛО БЛОКА 22.7Б (ЧАСТЬ 2) ИЗ 25: ПРАЗДНИЧНЫЕ ОТКРЫТКИ 2..6 (V7.6)
// =========================================================================
void drawHoliday2_ChristmasGlobe(uint32_t ms) {
  spr.fillRect(0, 0, 240, 240, 0x0822);
  for (int i = 0; i < 20; i++) spr.drawPixel((i * 53 + 9) % 234 + 3, (i * 29 + 11) % 190 + 4, 0xFFE0);
  int cx = 120, cy = 112, R = 94;
  for (int dy = -R; dy <= R; dy++) {
    int hw = (int)sqrtf((float)(R * R - dy * dy));
    int y = cy + dy;
    uint16_t c = (y > 164) ? 0xFFFF : blend565(((dy + R) * 255) / (R * 2), 0x1084, 0x2967);
    spr.drawFastHLine(cx - hw, y, hw * 2, c);
  }
  spr.drawFastHLine(cx - 76, 164, 152, 0x0841);

  int gl = ((ms / 260) % 2 == 0) ? 2 : 0;
  spr.drawFastVLine(120, 42 - gl, 28 + gl * 2, 0xFFE0);
  spr.drawFastHLine(106 - gl, 56, 28 + gl * 2, 0xFFE0);
  spr.drawLine(112, 48, 128, 64, 0xFFE0); spr.drawLine(128, 48, 112, 64, 0xFFE0);
  spr.fillRect(118, 54, 5, 5, 0xFFFF);

  spr.fillRect(88, 118, 64, 46, 0x7A21); spr.drawRect(88, 118, 64, 46, 0x0841);
  spr.fillRect(94, 124, 52, 40, 0x39A2);
  drawPixelRoof(82, 118, 76, 22, 0xFFFF, true);
  spr.fillRect(102, 136, 7, 18, 0x1B5B); spr.fillCircle(105, 132, 4, 0xFDE8);
  spr.fillRect(131, 136, 7, 18, 0x8A22); spr.fillCircle(134, 132, 4, 0xFDE8);
  spr.fillRect(113, 148, 14, 10, 0x9B26); spr.drawRect(113, 148, 14, 10, 0x0841);
  spr.fillRect(116, 146, 8, 4, 0xFFE0);
  for (int i = 0; i < 16; i++) {
    int sx = cx - 60 + ((i * 29) % 120), sy = cy - 60 + ((i * 23 + (ms / 60)) % 115);
    if ((sx - cx) * (sx - cx) + (sy - cy) * (sy - cy) < (R - 8) * (R - 8)) spr.fillRect(sx, sy, 2, 2, 0xFFFF);
  }
  drawHolidaySnowGlobeGlass(cx, cy, R);
  drawHolidaySnowGlobeBase(cx, 204);
}

void drawHoliday3_Feb23(uint32_t ms) {
  drawPostcardSky(2, false, 0, 11);
  spr.fillRect(0, 150, 240, 90, 0xFFFF); spr.drawFastHLine(0, 150, 240, 0x0841);
  drawPixelPineTree(28, 152, 48, 0x1C84, true);
  drawPixelPineTree(212, 152, 52, 0x1C84, true);

  spr.fillRect(70, 134, 100, 16, 0x2545); spr.drawRect(70, 134, 100, 16, 0x0841);
  for (int w = 78; w <= 156; w += 18) { spr.fillCircle(w, 142, 6, 0x39E7); spr.drawCircle(w, 142, 6, 0x0841); }
  spr.fillRect(82, 118, 76, 16, 0x1C84); spr.drawRect(82, 118, 76, 16, 0x0841);
  spr.fillRect(96, 102, 48, 16, 0x2545); spr.drawRect(96, 102, 48, 16, 0x0841);
  spr.fillRect(144, 107, 56, 5, 0x1C84); spr.drawRect(144, 107, 56, 5, 0x0841);
  spr.fillRect(198, 106, 6, 7, 0x0841);
  spr.fillRect(114, 105, 10, 10, 0xE041);

  int mx = 34 + ((ms / 24) % 172);
  drawSprite16(&spr_guard[0][0], 12, 17, mx, 184, 2, false);

  uint32_t tp = ms % 8500;
  if (tp < 7200) {
    int px = -30 + (int)((tp * 300) / 7200);
    drawSprite16(&spr_plane[0][0], 22, 9, px, 42, 2, false, 2, 0x2545);
    spr.drawFastHLine(px - 36, 40, 22, 0xFFFF);
    spr.drawFastHLine(px - 36, 42, 22, 0x1B5B);
    spr.drawFastHLine(px - 36, 44, 22, 0xE041);
  }
}

void drawHoliday4_Mar8(uint32_t ms) {
  drawPostcardSky(1, false, 1, 11);
  spr.fillRect(0, 148, 240, 92, 0x5E68); spr.drawFastHLine(0, 148, 240, 0x0841);
  drawPixelTree(24, 150, 0xFB38, 0xFDDC);
  drawPixelTree(216, 150, 0xFB38, 0xFDDC);

  for (int i = 0; i < 5; i++) {
    int fx = 64 + i * 28, fy = 152 + (i % 2) * 18;
    int sway = (int)(sinf(ms / 400.0f + i) * 2);
    spr.drawLine(fx, fy + 24, fx + sway, fy, 0x1544);
    spr.drawLine(fx + 1, fy + 24, fx + 1 + sway, fy, 0x1544);
    spr.fillRect(fx - 4 + sway, fy + 10, 4, 6, 0x2EE6);
    uint16_t fc = (i % 3 == 0) ? 0xE041 : (i % 3 == 1) ? 0xFFE0 : 0xF81F;
    spr.fillRect(fx - 5 + sway, fy - 10, 11, 11, fc); spr.drawRect(fx - 5 + sway, fy - 10, 11, 11, 0x0841);
    spr.fillRect(fx - 5 + sway, fy - 13, 3, 3, fc);
    spr.fillRect(fx - 1 + sway, fy - 13, 3, 3, fc);
    spr.fillRect(fx + 3 + sway, fy - 13, 3, 3, fc);
  }
  for (int b = 0; b < 3; b++) {
    int bx = 50 + b * 65 + (int)(sinf(ms / 350.0f + b) * 18);
    int by = 92 + (int)(cosf(ms / 280.0f + b) * 12);
    spr.fillRect(bx - 4, by - 2, 4, 5, (b == 0) ? 0xFFE0 : 0x5E7F);
    spr.fillRect(bx + 1, by - 2, 4, 5, (b == 1) ? 0xFB38 : 0xFD20);
    spr.drawFastVLine(bx, by - 2, 5, 0x0841);
  }
}

void drawHoliday5_May1_Russia(uint32_t ms) {
  drawPostcardSky(2, false, 2, 11);
  spr.fillRect(0, 148, 240, 92, 0x2EE6); spr.drawFastHLine(0, 148, 240, 0x0841);
  drawPixelTree(22, 150, 0x6F2A, 0x4EC7);
  drawPixelTree(218, 150, 0x6F2A, 0x4EC7);

  spr.fillRect(118, 66, 4, 134, 0xDEFB); spr.drawRect(118, 66, 4, 134, 0x0841);
  for (int x = 0; x < 54; x++) {
    int wy = (int)(sinf(x / 10.0f - ms / 260.0f) * 3);
    spr.drawFastVLine(122 + x, 70 + wy, 10, 0xFFFF);
    spr.drawFastVLine(122 + x, 80 + wy, 10, 0x1B5B);
    spr.drawFastVLine(122 + x, 90 + wy, 10, 0xE041);
  }
  uint16_t balC[4] = {0xE041, 0xFFE0, 0x5E7F, 0x2EE6};
  for (int i = 0; i < 6; i++) {
    int bx = 36 + i * 34;
    int by = 180 - (((ms / 38) + i * 28) % 150);
    spr.drawFastVLine(bx, by + 6, 12, 0xFFFF);
    spr.fillCircle(bx, by, 6, balC[i % 4]); spr.drawCircle(bx, by, 6, 0x0841);
  }
}

void drawHoliday6_VictoryMay9(uint32_t ms) {
  drawPostcardSky(0, false, 1, 11);
  spr.fillRect(0, 166, 240, 74, 0x528A); spr.drawFastHLine(0, 166, 240, 0x0841);

  spr.fillRect(88, 72, 64, 94, 0xB800); spr.drawRect(88, 72, 64, 94, 0x0841);
  for (int x = 88; x < 152; x += 8) spr.fillRect(x, 66, 5, 6, 0xB800);
  spr.fillRect(98, 42, 44, 30, 0xB800); spr.drawRect(98, 42, 44, 30, 0x0841);
  drawPixelRoof(94, 42, 52, 24, 0x1C84, false);
  spr.fillRect(108, 48, 24, 20, 0x0841); spr.fillRect(110, 50, 20, 16, 0xFFFF);
  spr.drawFastVLine(120, 50, 8, 0x0841); spr.drawLine(120, 58, 126, 58, 0x0841);
  spr.fillRect(118, 10, 4, 8, 0xE041);

  spr.fillRect(58, 178, 124, 12, 0x39E7); spr.drawRect(58, 178, 124, 12, 0x0841);
  spr.fillCircle(120, 178, 10, 0xFFE0); spr.drawCircle(120, 178, 10, 0x0841);
  drawPixelFireplaceFire(120, 158, ms);

  uint16_t fwC[4] = {0xE041, 0xFFE0, 0x5E7F, 0xF81F};
  for (int f = 0; f < 3; f++) {
    uint32_t ft = (ms + f * 1400) % 3600;
    int fx = 42 + f * 78, fy = 36 + (f % 2) * 18;
    int r = (ft * 26) / 3600;
    uint16_t col = fwC[(f + ms / 1200) % 4];
    for (int a = 0; a < 12; a++) {
      float ang = a * 0.5236f;
      int px = fx + (int)(cosf(ang) * r), py = fy + (int)(sinf(ang) * r);
      spr.fillRect(px - 1, py - 1, 2, 2, col);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.7Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.8 ИЗ 25: ДИСПЕТЧЕР ОТКРЫТОК (11 БИОМОВ + 6 ПРАЗДНИКОВ)
// =========================================================================
void drawPostcardPage() {
  uint32_t ms = millis();
  if (lastPostcardAutoSwitch == 0) {
    lastPostcardAutoSwitch = ms;
  } else if (ms - lastPostcardAutoSwitch >= POSTCARD_AUTO_INTERVAL_MS) {
    lastPostcardAutoSwitch = ms;
    biomeIndex = getNextUniqueBiome();
  }

  struct tm t;
  uint8_t hour = 12, minute = 0, month = 6;
  if (getFastLocalTime(&t)) {
    hour = t.tm_hour;
    minute = t.tm_min;
    month = t.tm_mon + 1;
  }

  bool isRain = false;
  if (forcedWeather == 1) isRain = true;
  else if (forcedWeather == 0) isRain = false;
  else isRain = (weatherMain == "Rain" || weatherMain == "Drizzle" || weatherMain == "Thunderstorm" || weatherMain == "Snow");

  uint8_t holCode = getTodayPostcardHoliday();
  if (biomeIndex == 11 && holCode == 0) {
    biomeIndex = 0;
  }

  if (biomeIndex == 11 && holCode > 0) {
    if (holCode == 1)      drawHoliday1_NewYearGlobe(ms);
    else if (holCode == 2) drawHoliday2_ChristmasGlobe(ms);
    else if (holCode == 3) drawHoliday3_Feb23(ms);
    else if (holCode == 4) drawHoliday4_Mar8(ms);
    else if (holCode == 5) drawHoliday5_May1_Russia(ms);
    else                   drawHoliday6_VictoryMay9(ms);
    return;
  }

  switch (biomeIndex) {
    case 0:  drawBiome0_Station(hour, minute, month, isRain, ms); break;
    case 1:  drawBiome1_City(hour, month, isRain, ms); break;
    case 2:  drawBiome2_CatRoom(hour, minute, month, isRain, ms); break;
    case 3:  drawBiome3_JapanGarden(hour, month, isRain, ms); break;
    case 4:  drawBiome4_NorthPole(hour, month, isRain, ms); break;
    case 5:  drawBiome5_Lake(hour, month, isRain, ms); break;
    case 6:  drawBiome6_Desert(hour, month, isRain, ms); break;
    case 7:  drawBiome7_Lighthouse(hour, month, isRain, ms); break;
    case 8:  drawBiome8_Village(hour, month, isRain, ms); break;
    case 9:  drawBiome9_Forest(hour, month, isRain, ms); break;
    case 10: drawBiome10_Castle(hour, month, isRain, ms); break;
    default: drawBiome0_Station(hour, minute, month, isRain, ms); break;
  }

  if (isRain && biomeIndex != 2) {
    uint8_t season = getPostcardSeason(month);
    if (season == 0 || biomeIndex == 4) {
      for (int i = 0; i < 28; i++) {
        int sx = (i * 23 + (int)(sinf(ms / 500.0f + i) * 10)) % 236 + 2;
        int sy = (i * 19 + (ms / 38)) % 236 + 2;
        spr.fillRect(sx, sy, 2, 2, 0xFFFF);
      }
    } else {
      for (int i = 0; i < 32; i++) {
        int rx = (i * 29 + (ms / 18)) % 236 + 2;
        int ry = (i * 37 + (ms / 9)) % 232 + 2;
        spr.drawLine(rx, ry, rx - 2, ry + 6, 0x8F7F);
      }
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.8 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 23.1 ИЗ 25: ЭКРАНЫ 15 И 16 (МАГИЧЕСКИЙ КВАДРАТ И БИНАРНЫЙ ТЕЛЕПАТ)
// =========================================================================
int magicStep = 0;       // 0 = таблица, 1 = шар предсказания
int magicSecretIcon = 0; // Индекс иконки 0..8 на числах 9, 18, 27...
int magicTableIcons[100];

void initMagicSquare() {
  magicStep = 0;
  magicSecretIcon = random(0, 9);
  for (int i = 0; i < 100; i++) {
    if (i > 0 && i <= 81 && (i % 9 == 0)) magicTableIcons[i] = magicSecretIcon;
    else magicTableIcons[i] = random(0, 9);
  }
}

void drawMagicSquarePage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(6, 4, 228, 26, 6, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(32, 22);
  u8g2_for_adafruit_gfx.print("МАГИЧЕСКИЙ КВАДРАТ");

  if (magicStep == 0) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(10, 42);
    u8g2_for_adafruit_gfx.print("Задумай число 10..99, вычти его цифры:");

    int startIdx = ((millis() / 3500UL) % 2 == 0) ? 1 : 46;
    display.setFont(NULL);
    display.setTextSize(1);
    for (int r = 0; r < 9; r++) {
      for (int c = 0; c < 5; c++) {
        int num = startIdx + r * 5 + c;
        if (num > 90) continue;
        int x = 10 + c * 45;
        int y = 50 + r * 18;
        display.setTextColor(C_WHITE);
        display.setCursor(x, y + 2);
        if (num < 10) display.print(" ");
        display.print(num);
        display.drawBitmap(x + 16, y + 1, magic_icons[magicTableIcons[num]], 8, 8, (num % 2 == 0) ? C_PINK : C_GREEN);
      }
    }

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(16, 232);
    u8g2_for_adafruit_gfx.print("Запомни знак -> 1 тап");
  } else {
    display.fillCircle(120, 108, 52, C_DARK_CARD);
    display.drawCircle(120, 108, 52, C_PURPLE);
    display.drawCircle(120, 108, 49, C_CYAN);

    for (int by = 0; by < 8; by++) {
      for (int bx = 0; bx < 8; bx++) {
        uint8_t rowByte = pgm_read_byte(&magic_icons[magicSecretIcon][by]);
        if (rowByte & (0x80 >> bx)) {
          display.fillRect(96 + bx * 6, 84 + by * 6, 5, 5, C_YELLOW);
        }
      }
    }

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(32, 188);
    u8g2_for_adafruit_gfx.print("ЭТО ТВОЙ СИМВОЛ!");

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(32, 228);
    u8g2_for_adafruit_gfx.print("1 тап — новый фокус");
  }
}

int binStep = 0;
int binGuessSum = 0;

void initBinaryTelepath() {
  binStep = 0;
  binGuessSum = 0;
}

void drawBinaryTelepathPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(6, 4, 228, 28, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(36, 23);
  u8g2_for_adafruit_gfx.print("ДВОИЧНЫЙ ТЕЛЕПАТ");

  if (binStep == 0) {
    display.fillRoundRect(12, 48, 216, 134, 12, C_DARK_CARD);
    display.drawRoundRect(12, 48, 216, 134, 12, C_YELLOW);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(30, 84);
    u8g2_for_adafruit_gfx.print("Загадай любое");
    u8g2_for_adafruit_gfx.setCursor(28, 112);
    u8g2_for_adafruit_gfx.print("число от 1 до 31");
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(38, 152);
    u8g2_for_adafruit_gfx.print("Я угадаю его!");

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(38, 226);
    u8g2_for_adafruit_gfx.print("1 тап — начать");
  } else if (binStep >= 1 && binStep <= 5) {
    int bitMask = 1 << (binStep - 1);
    char cardHdr[32];
    snprintf(cardHdr, sizeof(cardHdr), "КАРТОЧКА %d ИЗ 5", binStep);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(54, 48);
    u8g2_for_adafruit_gfx.print(cardHdr);

    display.fillRoundRect(10, 56, 220, 122, 10, C_DARK_CARD);
    display.drawRoundRect(10, 56, 220, 122, 10, C_BLUE);

    display.setFont(&FreeSansBold9pt7b);
    display.setTextColor(C_WHITE);
    int idx = 0;
    for (int n = 1; n <= 31; n++) {
      if (n & bitMask) {
        int col = idx % 4;
        int row = idx / 4;
        int x = 22 + col * 52;
        int y = 78 + row * 28;
        display.setCursor(x, y);
        if (n < 10) display.print(" ");
        display.print(n);
        idx++;
      }
    }
    display.setFont(NULL);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(16, 202);
    u8g2_for_adafruit_gfx.print("Есть число?  1 тап = ДА");
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(16, 224);
    u8g2_for_adafruit_gfx.print("Нет числа?   2 тапа = НЕТ");
  } else {
    display.fillRoundRect(16, 48, 208, 136, 14, C_DARK_CARD);
    display.drawRoundRect(16, 48, 208, 136, 14, C_GREEN);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(46, 78);
    u8g2_for_adafruit_gfx.print("Твоё число:");

    char resBuf[12];
    snprintf(resBuf, sizeof(resBuf), "%d", binGuessSum);
    display.setFont(&FreeSansBold18pt7b);
    display.setTextSize(2);
    display.setTextColor(C_YELLOW);
    int16_t x1, y1; uint16_t w, h;
    display.getTextBounds(resBuf, 0, 0, &x1, &y1, &w, &h);
    display.setCursor((240 - w) / 2 - 4, 152);
    display.print(resBuf);
    display.setTextSize(1);
    display.setFont(NULL);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(32, 226);
    u8g2_for_adafruit_gfx.print("1 тап — сыграть ещё");
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 23.1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 23.2 ИЗ 25: ЭКРАНЫ 17 И 18 (МИКРО-ГОНКА И МОРСКОЙ БОЙ)
// =========================================================================
bool raceActive = false;
bool raceGameOver = false;
int raceLane = 1; // 0, 1, 2
int raceScore = 0;
int raceBest = 0;
int raceObsLane[2] = {0, 2};
float raceObsY[2] = {-40.0f, -150.0f};
unsigned long lastRaceStep = 0;

void initMicroRace() {
  raceActive = false;
  raceGameOver = false;
  raceLane = 1;
  raceScore = 0;
  raceObsLane[0] = random(0, 3);
  raceObsLane[1] = (raceObsLane[0] + 1) % 3;
  raceObsY[0] = -30.0f;
  raceObsY[1] = -140.0f;
  lastRaceStep = millis();
}

void drawMicroRacePage() {
  unsigned long now = millis();
  display.fillScreen(0x10A2);

  display.fillRect(36, 0, 168, 240, 0x2124);
  display.fillRect(32, 0, 4, 240, C_WHITE);
  display.fillRect(204, 0, 4, 240, C_WHITE);

  int roadShift = raceActive ? ((now / 12) % 28) : 0;
  for (int y = -28 + roadShift; y < 240; y += 28) {
    display.fillRect(90, y, 4, 14, C_YELLOW);
    display.fillRect(146, y, 4, 14, C_YELLOW);
  }

  if (raceActive && !raceGameOver) {
    float dt = (now - lastRaceStep) / 1000.0f;
    if (dt > 0.1f) dt = 0.03f;
    lastRaceStep = now;
    float speed = 115.0f + min(130.0f, raceScore * 4.5f);

    for (int i = 0; i < 2; i++) {
      raceObsY[i] += speed * dt;
      if (raceObsY[i] > 250.0f) {
        raceObsY[i] = -36.0f;
        raceObsLane[i] = random(0, 3);
        if (raceObsLane[i] == raceObsLane[1 - i] && fabs(raceObsY[i] - raceObsY[1 - i]) < 90.0f) {
          raceObsLane[i] = (raceObsLane[i] + 1) % 3;
        }
        raceScore++;
        if (raceScore > raceBest) raceBest = raceScore;
        playNote(880, 18);
      }
      if (raceObsLane[i] == raceLane && raceObsY[i] + 28 > 186 && raceObsY[i] < 224) {
        raceGameOver = true;
        raceActive = false;
        playNote(220, 220);
      }
    }
  } else {
    lastRaceStep = now;
  }

  const int laneCenters[3] = { 64, 120, 176 };
  for (int i = 0; i < 2; i++) {
    int ox = laneCenters[raceObsLane[i]];
    int oy = (int)raceObsY[i];
    display.fillRoundRect(ox - 15, oy, 30, 32, 6, C_RED);
    display.fillRect(ox - 11, oy + 6, 22, 8, C_DARK_CARD);
    display.fillRect(ox - 12, oy + 26, 6, 4, C_YELLOW);
    display.fillRect(ox + 6, oy + 26, 6, 4, C_YELLOW);
  }

  int px = laneCenters[raceLane];
  display.fillRoundRect(px - 15, 186, 30, 38, 7, C_CYAN);
  display.fillRect(px - 11, 194, 22, 9, C_BG);
  display.fillRect(px - 12, 186, 6, 4, C_WHITE);
  display.fillRect(px + 6, 186, 6, 4, C_WHITE);

  display.fillRoundRect(40, 4, 160, 22, 5, C_BG);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  char scBuf[32];
  snprintf(scBuf, sizeof(scBuf), "СЧЁТ:%d  РЕК:%d", raceScore, raceBest);
  u8g2_for_adafruit_gfx.setCursor(46, 20);
  u8g2_for_adafruit_gfx.print(scBuf);

  if (!raceActive) {
    display.fillRoundRect(24, 78, 192, 88, 10, C_DARK_CARD);
    display.drawRoundRect(24, 78, 192, 88, 10, raceGameOver ? C_RED : C_GREEN);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(raceGameOver ? C_RED : C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(raceGameOver ? 66 : 48, 110);
    u8g2_for_adafruit_gfx.print(raceGameOver ? "АВАРИЯ!" : "МИКРО-ГОНКА");

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(46, 146);
    u8g2_for_adafruit_gfx.print("1 тап — старт!");
  } else {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(52, 236);
    u8g2_for_adafruit_gfx.print("1т:ВЛЕВО • 2т:ВПРАВО");
  }
}

uint8_t sbGrid[6][6]; // 0 = пусто, 1 = корабль, 2 = мимо, 3 = ранен/потоплен
int sbCursor = 0;
int sbShots = 0;
int sbHits = 0;
const int SB_TOTAL_DECKS = 6;
bool sbVictory = false;

void initSeaBattle() {
  memset(sbGrid, 0, sizeof(sbGrid));
  sbCursor = 0;
  sbShots = 0;
  sbHits = 0;
  sbVictory = false;

  int lengths[3] = { 3, 2, 1 };
  for (int s = 0; s < 3; s++) {
    int len = lengths[s];
    bool placed = false;
    for (int tries = 0; tries < 60 && !placed; tries++) {
      bool horiz = (random(0, 2) == 0);
      int r = random(0, horiz ? 6 : (7 - len));
      int c = random(0, horiz ? (7 - len) : 6);
      bool freeArea = true;
      for (int k = 0; k < len; k++) {
        int rr = r + (horiz ? 0 : k);
        int cc = c + (horiz ? k : 0);
        for (int dr = -1; dr <= 1; dr++) {
          for (int dc = -1; dc <= 1; dc++) {
            int nr = rr + dr, nc = cc + dc;
            if (nr >= 0 && nr < 6 && nc >= 0 && nc < 6 && sbGrid[nr][nc] == 1) freeArea = false;
          }
        }
      }
      if (freeArea) {
        for (int k = 0; k < len; k++) sbGrid[r + (horiz ? 0 : k)][c + (horiz ? k : 0)] = 1;
        placed = true;
      }
    }
  }
}

void fireSeaBattle() {
  if (sbVictory) { initSeaBattle(); return; }
  int r = sbCursor / 6;
  int c = sbCursor % 6;
  if (sbGrid[r][c] == 2 || sbGrid[r][c] == 3) {
    sbCursor = (sbCursor + 1) % 36;
    playTapSound();
    return;
  }
  sbShots++;
  if (sbGrid[r][c] == 1) {
    sbGrid[r][c] = 3;
    sbHits++;
    playLevelUpMelody();
    if (sbHits >= SB_TOTAL_DECKS) sbVictory = true;
  } else {
    sbGrid[r][c] = 2;
    playNote(380, 70);
  }
  for (int i = 1; i <= 36; i++) {
    int nxt = (sbCursor + i) % 36;
    if (sbGrid[nxt / 6][nxt % 6] <= 1) { sbCursor = nxt; break; }
  }
}

void drawSeaBattlePage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(6, 4, 228, 26, 6, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  char hdr[36];
  snprintf(hdr, sizeof(hdr), "МОРСКОЙ БОЙ  %d/%d", sbHits, SB_TOTAL_DECKS);
  u8g2_for_adafruit_gfx.setCursor(18, 22);
  u8g2_for_adafruit_gfx.print(hdr);

  int x0 = 33, y0 = 34, cell = 29;
  for (int r = 0; r < 6; r++) {
    for (int c = 0; c < 6; c++) {
      int x = x0 + c * cell;
      int y = y0 + r * cell;
      uint8_t st = sbGrid[r][c];
      uint16_t bg = 0x0969;
      if (st == 2) bg = 0x2965;
      else if (st == 3) bg = C_RED;

      display.fillRect(x + 1, y + 1, cell - 2, cell - 2, bg);
      display.drawRect(x, y, cell, cell, C_BLUE);

      if (st == 2) display.fillCircle(x + cell / 2, y + cell / 2, 3, C_LIGHT);
      else if (st == 3) {
        display.drawLine(x + 5, y + 5, x + cell - 6, y + cell - 6, C_YELLOW);
        display.drawLine(x + cell - 6, y + 5, x + 5, y + cell - 6, C_YELLOW);
      }

      if (!sbVictory && (r * 6 + c == sbCursor)) {
        display.drawRect(x + 1, y + 1, cell - 2, cell - 2, C_YELLOW);
        display.drawRect(x + 2, y + 2, cell - 4, cell - 4, C_YELLOW);
      }
    }
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  if (sbVictory) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    char winBuf[36];
    snprintf(winBuf, sizeof(winBuf), "ПОБЕДА за %d выстр.! 1т:заново", sbShots);
    u8g2_for_adafruit_gfx.setCursor(10, 228);
    u8g2_for_adafruit_gfx.print(winBuf);
  } else {
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(12, 228);
    u8g2_for_adafruit_gfx.print("1т:Курсор • 2т:ОГОНЬ!");
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 23.2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 24.1 (ЧАСТЬ 1) ИЗ 25: ВЕБ-ПУЛЬТ УПРАВЛЕНИЯ (HTML/CSS)
// =========================================================================
// =========================================================================
// ПАТЧ СОВМЕСТИМОСТИ V7.6: НЕДОСТАЮЩИЕ ПЕРЕМЕННЫЕ И СЛУЖЕБНЫЕ ФУНКЦИИ
// =========================================================================

// Ключи ИИ-провайдеров
String aiKeyZai = "";
String aiKeyDeepSeek = "";
String aiKeyQwen = "";
String aiKeyGigaChat = "";

// Состояние экрана, блокировки и звука (синхронизация имён с блоками 1-23)
bool isHighBrightness = true;
bool showWebIpScreen = false;
unsigned long webIpScreenUntil = 0;

#define isMuted soundMuted
#define isTouchLocked isLocked

// Таймеры фоновых процессов
unsigned long lastWeatherUpdate = 0;
unsigned long lastReconnectAttempt = 0;
const unsigned long WEATHER_INTERVAL = 1800000UL;   // 30 минут
const unsigned long RECONNECT_INTERVAL = 60000UL;   // 1 минута
const unsigned long SLEEP_TIMEOUT_MS = 180000UL;    // 3 минуты до сна глаз

// Переменные сенсорной кнопки TTP223 и физики глаз
bool touchDown = false;
unsigned long touchPressStart = 0;
bool longPressTriggered = false;
int tapCount = 0;
unsigned long lastTapReleaseTime = 0;
const unsigned long LONG_PRESS_MS = 900UL;
const unsigned long TAP_WINDOW_MS = 320UL;

float blinkPhase = 0.0f;
unsigned long nextSaccadeTime = 0;

// Уникальный перебор характеров и эмоций (тройной тап / автосмена)
int charBag[TOTAL_CHARS];
int charBagPos = 99;
int lastCharShown = -1;

void triggerNextUniqueMoodAndChar() {
  if (charBagPos >= TOTAL_CHARS) {
    for (int i = 0; i < TOTAL_CHARS; i++) charBag[i] = i;
    for (int i = TOTAL_CHARS - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = charBag[i]; charBag[i] = charBag[j]; charBag[j] = tmp;
    }
    if (charBag[0] == lastCharShown && TOTAL_CHARS > 1) {
      int tmp = charBag[0]; charBag[0] = charBag[TOTAL_CHARS - 1]; charBag[TOTAL_CHARS - 1] = tmp;
    }
    charBagPos = 0;
  }
  lastCharShown = charBag[charBagPos++];
  applyMood(lastCharShown, random(0, 10));
}

// Подсветка (ШИМ канал 2 на TFT_BLK)
void setupBacklight() {
  ledcSetup(2, 5000, 8);
  ledcAttachPin(TFT_BLK, 2);
}

void setBacklight(uint8_t duty) {
  ledcWrite(2, duty);
}

// Чтение сенсора TTP223 (HIGH при касании)
bool isTouchActive() {
  return digitalRead(TOUCH_PIN) == HIGH;
}

// Обёртка для неблокирующего плеера и мелодия запуска
void updateSound() {
  updateSoundPlayer();
}

void playStartupMelody() {
  const int n[] = { 523, 659, 784, 1047 };
  const int d[] = { 65, 65, 65, 160 };
  playMelodyArr(n, d, 4);
}

// Применение часового пояса POSIX
void applyTimezoneNow() {
  configTzTime(tzString.c_str(), "pool.ntp.org", "time.nist.gov", "google.com");
}

// Всплывающие уведомления (Toast) поверх любого экрана
String toastText = "";
uint16_t toastColor = C_CYAN;
unsigned long toastUntil = 0;

void showToast(const String& msg, uint16_t col = C_CYAN, unsigned long durMs = 1600UL) {
  toastText = msg;
  toastColor = col;
  toastUntil = millis() + durMs;
}

void drawToastOverlay() {
  if (toastText.isEmpty() || millis() > toastUntil) return;
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(toastText.c_str());
  int boxW = constrain(tw + 20, 90, 232);
  int boxX = (240 - boxW) / 2;
  int boxY = 196;
  display.fillRoundRect(boxX, boxY, boxW, 28, 8, C_DARK_CARD);
  display.drawRoundRect(boxX, boxY, boxW, 28, 8, toastColor);
  u8g2_for_adafruit_gfx.setForegroundColor(toastColor);
  u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, boxY + 19);
  u8g2_for_adafruit_gfx.print(toastText);
}

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Кот-Батон PRO V7.6</title>
<style>
  :root { --bg:#0b132b; --card:#1c2541; --accent:#00f5d4; --text:#f8f9fa; --muted:#94a3b8; }
  * { box-sizing:border-box; margin:0; padding:0; font-family:system-ui,-apple-system,sans-serif; }
  body { background:var(--bg); color:var(--text); padding:12px; max-width:540px; margin:0 auto; }
  header { display:flex; justify-content:space-between; align-items:center; margin-bottom:12px; padding:10px 14px; background:var(--card); border-radius:14px; border:1px solid #2b3a67; }
  h1 { font-size:1.15rem; color:var(--accent); display:flex; align-items:center; gap:8px; }
  .badge { font-size:0.75rem; background:#0f172a; padding:4px 8px; border-radius:8px; color:#38bdf8; }
  .tabs { display:flex; gap:6px; overflow-x:auto; margin-bottom:12px; padding-bottom:4px; }
  .tab { flex:1; min-width:68px; padding:9px 4px; background:var(--card); border:1px solid #2b3a67; color:var(--muted); border-radius:10px; font-weight:600; font-size:0.82rem; cursor:pointer; text-align:center; }
  .tab.active { background:var(--accent); color:#0b132b; border-color:var(--accent); }
  .panel { display:none; }
  .panel.active { display:block; }
  .card { background:var(--card); border-radius:14px; padding:14px; margin-bottom:12px; border:1px solid #2b3a67; }
  .card h3 { font-size:0.95rem; margin-bottom:10px; color:#e2e8f0; }
  .grid-2 { display:grid; grid-template-columns:1fr 1fr; gap:8px; }
  .grid-3 { display:grid; grid-template-columns:1fr 1fr 1fr; gap:8px; }
  .grid-4 { display:grid; grid-template-columns:repeat(4,1fr); gap:6px; }
  .grid-5 { display:grid; grid-template-columns:repeat(5,1fr); gap:6px; }
  button.btn { padding:10px 8px; border:none; border-radius:10px; background:#2b3a67; color:#fff; font-weight:600; font-size:0.84rem; cursor:pointer; transition:0.15s; }
  button.btn:active { transform:scale(0.96); }
  button.btn.primary { background:var(--accent); color:#0b132b; }
  button.btn.warn { background:#f59e0b; color:#0b132b; }
  button.btn.danger { background:#ef4444; color:#fff; }
  button.btn.active-item { outline:2px solid var(--accent); background:#3b4f8c; }
  .palette { display:flex; gap:8px; justify-content:space-between; flex-wrap:wrap; }
  .swatch { width:28px; height:28px; border-radius:50%; border:2px solid #fff; cursor:pointer; }
  .chat-box { height:240px; overflow-y:auto; background:#0f172a; border-radius:10px; padding:10px; margin-bottom:10px; display:flex; flex-direction:column; gap:8px; }
  .msg { padding:8px 12px; border-radius:12px; max-width:85%; font-size:0.9rem; line-height:1.35; word-wrap:break-word; }
  .msg.user { background:#0284c7; align-self:flex-end; border-bottom-right-radius:2px; }
  .msg.bot { background:#1e293b; border:1px solid #334155; align-self:flex-start; border-bottom-left-radius:2px; }
  .row { display:flex; gap:8px; }
  input, select { width:100%; padding:10px; border-radius:10px; border:1px solid #334155; background:#0f172a; color:#fff; font-size:0.92rem; }
  label { display:block; font-size:0.82rem; color:var(--muted); margin:8px 0 4px; }
  .stat-bar { display:flex; justify-content:space-between; font-size:0.85rem; margin-bottom:4px; }
  .progress { height:8px; background:#0f172a; border-radius:4px; overflow:hidden; margin-bottom:10px; }
  .progress-fill { height:100%; background:var(--accent); transition:width 0.3s; }
</style>
</head>
<body>
<header>
  <h1>🐱 Кот-Батон <span class="badge">V7.6</span></h1>
  <div id="statusBadge" class="badge">Онлайн</div>
</header>

<div class="tabs">
  <div class="tab active" onclick="openTab('tabScreens',this)">📺 Экраны</div>
  <div class="tab" onclick="openTab('tabEyes',this)">👀 Глаза</div>
  <div class="tab" onclick="openTab('tabCat',this)">🐾 Кот</div>
  <div class="tab" onclick="openTab('tabAi',this)">🤖 ИИ-Чат</div>
  <div class="tab" onclick="openTab('tabCfg',this)">⚙️ Настр.</div>
</div>

<!-- ВКЛАДКА 1: ЭКРАНЫ -->
<div id="tabScreens" class="panel active">
  <div class="card">
    <h3>Выбор экрана (20 режимов)</h3>
    <div class="grid-2" id="screensGrid"></div>
  </div>
  <div class="card">
    <h3>🎨 Открытка: Биомы и Тест</h3>
    <div class="grid-3" id="biomesGrid" style="margin-bottom:8px;"></div>
    <div class="grid-4" style="margin-bottom:6px;">
      <button class="btn" onclick="cmd('pc_time=1')">🌅 Утро</button>
      <button class="btn" onclick="cmd('pc_time=2')">☀️ День</button>
      <button class="btn" onclick="cmd('pc_time=3')">🌇 Вечер</button>
      <button class="btn" onclick="cmd('pc_time=0')">🌙 Ночь</button>
    </div>
    <div class="grid-4" style="margin-bottom:6px;">
      <button class="btn" onclick="cmd('pc_season=0')">❄️ Зима</button>
      <button class="btn" onclick="cmd('pc_season=1')">🌸 Весна</button>
      <button class="btn" onclick="cmd('pc_season=2')">☀️ Лето</button>
      <button class="btn" onclick="cmd('pc_season=3')">🍂 Осень</button>
    </div>
    <div class="grid-3" style="margin-bottom:6px;">
      <button class="btn" onclick="cmd('pc_rain=0')">☀️ Ясно</button>
      <button class="btn" onclick="cmd('pc_rain=1')">🌧 Осадки</button>
      <button class="btn warn" onclick="cmd('pc_auto=1')">🔄 Авто</button>
    </div>
    <div class="grid-3">
      <button class="btn" onclick="cmd('pc_hol=1')">🎄 НГ</button>
      <button class="btn" onclick="cmd('pc_hol=2')">⭐ Рожд.</button>
      <button class="btn" onclick="cmd('pc_hol=3')">🛡 23 Фев</button>
      <button class="btn" onclick="cmd('pc_hol=4')">🌷 8 Мар</button>
      <button class="btn" onclick="cmd('pc_hol=5')">🇷🇺 1 Мая</button>
      <button class="btn" onclick="cmd('pc_hol=6')">🎖 9 Мая</button>
    </div>
  </div>
  <div class="card">
    <h3>⚡ Быстрые действия</h3>
    <div class="grid-3">
      <button class="btn" onclick="cmd('bright=toggle')">☀️ Яркость</button>
      <button class="btn" onclick="cmd('mute=toggle')">🔊 Звук</button>
      <button class="btn" onclick="cmd('sleep=toggle')">💤 Сон</button>
      <button class="btn" onclick="cmd('lock=toggle')">🔒 Замок</button>
      <button class="btn" onclick="cmd('melody=random')">🎵 Мелодия</button>
      <button class="btn primary" onclick="cmd('ai_joke=1')">😂 Шутка ИИ</button>
    </div>
  </div>
</div>

<!-- ВКЛАДКА 2: ГЛАЗА И ХАРАКТЕРЫ -->
<div id="tabEyes" class="panel">
  <div class="card">
    <h3>Характер (8 персонажей)</h3>
    <div class="grid-2" id="charsGrid"></div>
  </div>
  <div class="card">
    <h3>Эмоция / форма глаз (1..10)</h3>
    <div class="grid-5" id="moodsGrid"></div>
  </div>
  <div class="card">
    <h3>Цвет глаз и спецэффекты</h3>
    <div class="palette" id="paletteBox" style="margin-bottom:10px;"></div>
    <div class="grid-3">
      <button class="btn" onclick="cmd('anim=1')">🎉 Салют</button>
      <button class="btn" onclick="cmd('anim=2')">💖 Сердца</button>
      <button class="btn" onclick="cmd('anim=3')">👾 Матрица</button>
    </div>
  </div>
</div>

<!-- ВКЛАДКА 3: ТАМАГОЧИ-КОТ -->
<div id="tabCat" class="panel">
  <div class="card">
    <h3>Питомец Кот-Батон (Уровень <span id="catLvl">1</span>)</h3>
    <div class="stat-bar"><span>🐟 Сытость</span><span id="valFood">80%</span></div>
    <div class="progress"><div id="barFood" class="progress-fill" style="width:80%"></div></div>
    <div class="stat-bar"><span>🧶 Настроение</span><span id="valMood">80%</span></div>
    <div class="progress"><div id="barMood" class="progress-fill" style="width:80%;background:#f59e0b"></div></div>
    <div class="stat-bar"><span>💤 Бодрость</span><span id="valEnergy">85%</span></div>
    <div class="progress"><div id="barEnergy" class="progress-fill" style="width:85%;background:#ec4899"></div></div>
    <div class="grid-3">
      <button class="btn primary" onclick="cmd('cat=feed')">🐟 Покормить</button>
      <button class="btn warn" onclick="cmd('cat=play')">🧶 Поиграть</button>
      <button class="btn" onclick="cmd('cat=sleep')">💤 Сон / Подъём</button>
    </div>
  </div>
</div>

<!-- ВКЛАДКА 4: ИИ-ЧАТ -->
<div id="tabAi" class="panel">
  <div class="card">
    <h3>Чат с Котом-Батоном</h3>
    <div class="chat-box" id="chatBox">
      <div class="msg bot">Мяу! Напиши мне что-нибудь, и я отвечу!</div>
    </div>
    <div class="row">
      <input type="text" id="chatInput" placeholder="Спроси Кота-Батона..." onkeydown="if(event.key==='Enter')sendChat()">
      <button class="btn primary" style="width:90px" onclick="sendChat()">Отпр.</button>
    </div>
  </div>
</div>

<!-- ВКЛАДКА 5: НАСТРОЙКИ -->
<div id="tabCfg" class="panel">
  <div class="card">
    <h3>Настройки устройства и ИИ</h3>
    <label>Город (для погоды и солнца):</label>
    <input type="text" id="cfgCity" placeholder="Магнитогорск">
    <label>Часовой пояс (POSIX):</label>
    <input type="text" id="cfgTz" placeholder="YEKT-5">
    <label>Провайдер нейросети ИИ:</label>
    <select id="cfgAiProv" onchange="onProviderChange()">
      <option value="0">Z.AI (GLM-4.5-Flash)</option>
      <option value="1">DeepSeek (deepseek-chat)</option>
      <option value="2">Qwen (qwen-turbo)</option>
      <option value="3">GigaChat (Сбер)</option>
    </select>
    <label>API-ключ для выбранной нейросети:</label>
    <input type="password" id="cfgAiKey" placeholder="Вставьте API-ключ...">
    <div style="margin-top:12px" class="grid-2">
      <button class="btn primary" onclick="saveSettings()">💾 Сохранить</button>
      <button class="btn danger" onclick="cmd('reboot=1')">🔄 Перезагрузка</button>
    </div>
  </div>
</div>
)rawliteral";
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 24.1 (ЧАСТЬ 2) ИЗ 25: ВЕБ-ПУЛЬТ УПРАВЛЕНИЯ (JAVASCRIPT)
// =========================================================================
const char INDEX_SCRIPT[] PROGMEM = R"rawliteral(
<script>
const screens = [
  "0: 👀 Глаза", "1: 🕒 Часы", "2: 🌤 Погода", "3: 🐾 Тамагочи", "4: 🖼 Открытка",
  "5: 😂 Шутка ИИ", "6: 📅 Календарь", "7: 🎉 Событие дня", "8: 🌙 Фазы Луны",
  "9: ☀️ Солнце", "10: 💱 Валюты ЦБ", "11: ✂️ КНБ", "12: 🎲 Кубик D6",
  "13: 🪙 Монетка", "14: 🔮 Гранник D20", "15: 🪄 Маг. квадрат", "16: 🧠 Телепат",
  "17: 🏎 Микро-гонка", "18: 🚢 Морской бой", "19: ⚙️ Система"
];
const biomes = [
  "🚂 Вокзал", "🏙 Мегаполис", "🏠 Комната", "⛩ Япония",
  "🐻‍❄️ Полюс", "🏔 Озеро", "🐪 Пустыня", "🗼 Маяк",
  "🐄 Деревня", "🌲 Лес", "🏰 Замок"
];
const chars = [
  "🐱 Кот-Батон", "🤓 Учёный", "😈 Хулиган", "☁️ Мечтатель",
  "🤖 Робот", "👑 Принцесса", "📺 Мультяшка", "🌸 Аниме"
];
const colors = [
  {n:"Авто", v:"auto", c:"linear-gradient(45deg,#00f5d4,#f59e0b)"},
  {n:"Бирюза", v:"0", c:"#00f5d4"}, {n:"Золото", v:"1", c:"#facc15"},
  {n:"Красный", v:"2", c:"#ef4444"}, {n:"Розовый", v:"3", c:"#f472b6"},
  {n:"Зелёный", v:"4", c:"#22c55e"}, {n:"Синий", v:"5", c:"#3b82f6"},
  {n:"Фиолет", v:"6", c:"#a855f7"}, {n:"Белый", v:"7", c:"#ffffff"},
  {n:"Оранж", v:"8", c:"#f97316"}
];

let savedKeys = ["","","",""];
let currentState = {};
let statusTimer = null;

function initUI() {
  const sg = document.getElementById('screensGrid');
  screens.forEach((s, i) => {
    const b = document.createElement('button');
    b.className = 'btn'; b.id = 'scr_' + i; b.innerText = s;
    b.onclick = () => cmd('page=' + i);
    sg.appendChild(b);
  });
  const bg = document.getElementById('biomesGrid');
  biomes.forEach((bm, i) => {
    const b = document.createElement('button');
    b.className = 'btn'; b.id = 'bio_' + i; b.innerText = bm;
    b.onclick = () => cmd('pc_biome=' + i);
    bg.appendChild(b);
  });
  const cg = document.getElementById('charsGrid');
  chars.forEach((c, i) => {
    const b = document.createElement('button');
    b.className = 'btn'; b.id = 'chr_' + i; b.innerText = c;
    b.onclick = () => cmd('char=' + i);
    cg.appendChild(b);
  });
  const mg = document.getElementById('moodsGrid');
  for (let i = 0; i < 10; i++) {
    const b = document.createElement('button');
    b.className = 'btn'; b.id = 'md_' + i; b.innerText = (i + 1);
    b.onclick = () => cmd('mood=' + i);
    mg.appendChild(b);
  }
  const pb = document.getElementById('paletteBox');
  colors.forEach(col => {
    const d = document.createElement('div');
    d.className = 'swatch'; d.title = col.n; d.style.background = col.c;
    d.onclick = () => cmd('theme=' + col.v);
    pb.appendChild(d);
  });
}

function openTab(id, el) {
  document.querySelectorAll('.panel').forEach(p => p.classList.remove('active'));
  document.querySelectorAll('.tab').forEach(t => t.classList.remove('active'));
  document.getElementById(id).classList.add('active');
  el.classList.add('active');
}

function cmd(q) {
  fetch('/cmd?' + q).then(() => setTimeout(loadState, 180)).catch(() => {});
}

function onProviderChange() {
  const p = parseInt(document.getElementById('cfgAiProv').value);
  document.getElementById('cfgAiKey').value = savedKeys[p] || "";
}

function saveSettings() {
  const city = encodeURIComponent(document.getElementById('cfgCity').value);
  const tz = encodeURIComponent(document.getElementById('cfgTz').value);
  const prov = document.getElementById('cfgAiProv').value;
  const key = encodeURIComponent(document.getElementById('cfgAiKey').value);
  savedKeys[parseInt(prov)] = document.getElementById('cfgAiKey').value;
  fetch(`/save_cfg?city=${city}&tz=${tz}&prov=${prov}&key=${key}`)
    .then(r => r.text())
    .then(txt => { alert(txt); loadState(); });
}

function addMsg(txt, cls) {
  const box = document.getElementById('chatBox');
  const div = document.createElement('div');
  div.className = 'msg ' + cls;
  div.innerText = txt;
  box.appendChild(div);
  box.scrollTop = box.scrollHeight;
  return div;
}

function sendChat() {
  const inp = document.getElementById('chatInput');
  const txt = inp.value.trim();
  if (!txt) return;
  inp.value = '';
  addMsg(txt, 'user');
  const waitMsg = addMsg('Кот-Батон думает...', 'bot');

  if (statusTimer) { clearInterval(statusTimer); statusTimer = null; }
  const bodyData = 'msg=' + encodeURIComponent(txt);

  fetch('/ai_chat', {
    method: 'POST',
    headers: { 'Content-Type': 'application/x-www-form-urlencoded; charset=UTF-8' },
    body: bodyData
  })
  .then(r => r.text())
  .then(ans => {
    waitMsg.innerText = ans;
    statusTimer = setInterval(loadState, 3000);
  })
  .catch(() => {
    waitMsg.innerText = 'Ошибка связи с Котом-Батоном';
    statusTimer = setInterval(loadState, 3000);
  });
}

function loadState() {
  fetch('/status').then(r => r.json()).then(st => {
    currentState = st;
    document.getElementById('statusBadge').innerText = st.offline ? 'Офлайн' : ('Wi-Fi ' + st.rssi + ' dBm');
    document.querySelectorAll('#screensGrid .btn').forEach((b, i) => b.classList.toggle('active-item', i === st.page));
    document.querySelectorAll('#biomesGrid .btn').forEach((b, i) => b.classList.toggle('active-item', i === st.biome));
    document.querySelectorAll('#charsGrid .btn').forEach((b, i) => b.classList.toggle('active-item', i === st.char));
    document.querySelectorAll('#moodsGrid .btn').forEach((b, i) => b.classList.toggle('active-item', i === st.mood));

    document.getElementById('catLvl').innerText = st.catLvl;
    document.getElementById('valFood').innerText = st.catFood + '%';
    document.getElementById('barFood').style.width = st.catFood + '%';
    document.getElementById('valMood').innerText = st.catMood + '%';
    document.getElementById('barMood').style.width = st.catMood + '%';
    document.getElementById('valEnergy').innerText = st.catEnergy + '%';
    document.getElementById('barEnergy').style.width = st.catEnergy + '%';

    if (document.activeElement.tagName !== 'INPUT' && document.activeElement.tagName !== 'SELECT') {
      document.getElementById('cfgCity').value = st.city;
      document.getElementById('cfgTz').value = st.tz;
      document.getElementById('cfgAiProv').value = st.aiProv;
      savedKeys = st.keys || ["","","",""];
      document.getElementById('cfgAiKey').value = savedKeys[st.aiProv] || "";
    }
  }).catch(() => {});
}

initUI();
loadState();
statusTimer = setInterval(loadState, 3000);
</script>
</body>
</html>
)rawliteral";
// =========================================================================
// КОНЕЦ БЛОКА 24.1 (ЧАСТЬ 2) ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 24.1 (ЧАСТЬ 3) ИЗ 25: ОБРАБОТЧИКИ ВЕБ-СЕРВЕРА И API (V7.6)
// =========================================================================
void setupWebServer() {
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Connection", "close");
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html; charset=utf-8", "");
    server.sendContent_P(INDEX_HTML);
    server.sendContent_P(INDEX_SCRIPT);
  });

  server.on("/status", HTTP_GET, []() {
    JSONVar st;
    st["offline"] = isOfflineMode || (WiFi.status() != WL_CONNECTED);
    st["rssi"] = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;
    st["page"] = currentPage;
    st["biome"] = biomeIndex;
    st["char"] = currentPersonality;
    st["mood"] = currentSubMood;
    st["catLvl"] = 1 + (catXp / 100);
    st["catFood"] = catFood;
    st["catMood"] = catMood;
    st["catEnergy"] = catEnergy;
    st["city"] = cityName;
    st["tz"] = tzString;
    st["aiProv"] = aiProvider;
    st["keys"][0] = aiKeyZai;
    st["keys"][1] = aiKeyDeepSeek;
    st["keys"][2] = aiKeyQwen;
    st["keys"][3] = aiKeyGigaChat;
    server.sendHeader("Connection", "close");
    server.send(200, "application/json; charset=utf-8", JSON.stringify(st));
  });

  server.on("/cmd", HTTP_GET, []() {
    lastActivity = millis();
    isAsleep = false;
    showWebIpScreen = false;

    if (server.hasArg("page")) {
      currentPage = constrain(server.arg("page").toInt(), 0, TOTAL_PAGES - 1);
      if (currentPage == 0) applyMood(currentPersonality, currentSubMood);
      if (currentPage == 15) initMagicSquare();
      if (currentPage == 16) initBinaryTelepath();
      if (currentPage == 17) initMicroRace();
      if (currentPage == 18) initSeaBattle();
      playTapSound();
    }
    if (server.hasArg("pc_biome")) {
      currentPage = 4;
      biomeIndex = constrain(server.arg("pc_biome").toInt(), 0, 10);
      forcedHolidayCode = 0;
      lastPostcardAutoSwitch = millis();
      playTapSound();
    }
    if (server.hasArg("pc_time")) {
      currentPage = 4;
      forcedDayPhase = constrain(server.arg("pc_time").toInt(), 0, 3);
      playTapSound();
    }
    if (server.hasArg("pc_season")) {
      currentPage = 4;
      forcedSeason = constrain(server.arg("pc_season").toInt(), 0, 3);
      playTapSound();
    }
    if (server.hasArg("pc_rain")) {
      currentPage = 4;
      forcedWeather = constrain(server.arg("pc_rain").toInt(), 0, 1);
      playTapSound();
    }
    if (server.hasArg("pc_hol")) {
      currentPage = 4;
      forcedHolidayCode = constrain(server.arg("pc_hol").toInt(), 1, 6);
      biomeIndex = 11;
      lastPostcardAutoSwitch = millis();
      playHappySound();
    }
    if (server.hasArg("pc_auto")) {
      currentPage = 4;
      forcedDayPhase = -1;
      forcedSeason = -1;
      forcedWeather = -1;
      forcedHolidayCode = 0;
      lastPostcardAutoSwitch = millis();
      playTapSound();
    }
    if (server.hasArg("char")) {
      currentPage = 0;
      int ch = constrain(server.arg("char").toInt(), 0, TOTAL_CHARS - 1);
      applyMood(ch, currentSubMood);
      playHappySound();
    }
    if (server.hasArg("mood")) {
      currentPage = 0;
      int md = constrain(server.arg("mood").toInt(), 0, 9);
      applyMood(currentPersonality, md);
      playTapSound();
    }
    if (server.hasArg("theme")) {
      String th = server.arg("theme");
      if (th == "auto") {
        eyeThemeAuto = true;
      } else {
        eyeThemeAuto = false;
        currentThemeIndex = constrain(th.toInt(), 0, 8);
        eyeThemeColor = themePalette[currentThemeIndex];
      }
      applyMood(currentPersonality, currentSubMood);
      playTapSound();
    }
    if (server.hasArg("anim")) {
      currentPage = 0;
      triggerSecretAnimation(server.arg("anim").toInt());
    }
    if (server.hasArg("cat")) {
      currentPage = 3;
      String c = server.arg("cat");
      if (c == "feed") feedTamagotchiCat();
      else if (c == "play") playTamagotchiCat();
      else if (c == "sleep") toggleSleepTamagotchiCat();
    }
    if (server.hasArg("bright")) {
      isHighBrightness = !isHighBrightness;
      setBacklight(isHighBrightness ? 255 : 70);
      playTapSound();
    }
    if (server.hasArg("mute")) {
      isMuted = !isMuted;
      if (isMuted) clearSoundQueue();
      else playHappySound();
    }
    if (server.hasArg("sleep")) {
      isAsleep = !isAsleep;
      if (isAsleep) {
        currentPage = 0;
        leftEye.shape = EYE_SLEEP;
        rightEye.shape = EYE_SLEEP;
        clearSoundQueue();
      } else {
        applyMood(currentPersonality, currentSubMood);
        playHappySound();
      }
    }
    if (server.hasArg("lock")) {
      isTouchLocked = !isTouchLocked;
      playTapSound();
    }
    if (server.hasArg("melody")) {
      playRandomMelody();
    }
    if (server.hasArg("ai_joke")) {
      currentPage = 5;
      aiPageOpenedTime = millis();
      fetchAiThought();
    }
    if (server.hasArg("reboot")) {
      server.sendHeader("Connection", "close");
      server.send(200, "text/plain", "OK");
      delay(400);
      ESP.restart();
      return;
    }

    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", "OK");
  });

  server.on("/ai_chat", HTTP_POST, []() {
    lastActivity = millis();
    isAsleep = false;
    String userMsg = server.arg("msg");
    if (userMsg.isEmpty() && server.hasArg("plain")) userMsg = server.arg("plain");
    userMsg.trim();
    if (userMsg.isEmpty()) {
      server.sendHeader("Connection", "close");
      server.send(200, "text/plain; charset=utf-8", "Мяу! Напиши сообщение.");
      return;
    }

    String prompt = "Ты — милый и остроумный настольный мини-робот Кот-Батон (ESP32-S3). Отвечай дружелюбно на русском языке, кратко (1-3 предложения), без смайлов и звёздочек. Вопрос пользователя: " + userMsg;
    String reply = askAiAssistant(prompt, 30000, true, 300, false);
    if (reply.isEmpty()) {
      reply = "Мяу! Не получилось связаться с нейросетью (" + lastAiError + "). Проверь API-ключ и интернет!";
    } else {
      playHappySound();
    }
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain; charset=utf-8", reply);
  });

  server.on("/save_cfg", HTTP_GET, []() {
    bool needWeatherRefresh = false;
    bool needTzRefresh = false;
    prefs.begin("kotbaton", false);
    if (server.hasArg("city") && !server.arg("city").isEmpty()) {
      String newCity = server.arg("city");
      if (newCity != cityName) {
        cityName = newCity;
        cachedCoordsCity = "";
        needWeatherRefresh = true;
      }
      prefs.putString("city", cityName);
    }
    if (server.hasArg("tz") && !server.arg("tz").isEmpty()) {
      String newTz = server.arg("tz");
      if (newTz != tzString) {
        tzString = newTz;
        needTzRefresh = true;
      }
      prefs.putString("tz", tzString);
    }
    if (server.hasArg("prov")) {
      aiProvider = constrain(server.arg("prov").toInt(), 0, 3);
      prefs.putInt("ai_prov", aiProvider);
    }
    if (server.hasArg("key")) {
      String k = server.arg("key");
      k.trim();
      if (aiProvider == 0) { aiKeyZai = k; prefs.putString("key_zai", k); }
      else if (aiProvider == 1) { aiKeyDeepSeek = k; prefs.putString("key_ds", k); }
      else if (aiProvider == 2) { aiKeyQwen = k; prefs.putString("key_qwen", k); }
      else if (aiProvider == 3) { aiKeyGigaChat = k; prefs.putString("key_giga", k); gigaAccessToken = ""; }
      aiApiKey = k;
    }
    prefs.end();

    if (needTzRefresh) applyTimezoneNow();
    if (needWeatherRefresh && !isOfflineMode && WiFi.status() == WL_CONNECTED) {
      getWeatherAndForecast();
    }

    playHappySound();
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain; charset=utf-8", "Настройки Кота-Батона сохранены!");
  });

  server.onNotFound([]() {
    server.sendHeader("Location", "/");
    server.send(302, "text/plain", "");
  });

  server.begin();
}
// =========================================================================
// КОНЕЦ БЛОКА 24.1 (ЧАСТЬ 3) ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 25 (ЧАСТЬ 1) ИЗ 25: ОБРАБОТКА ТАЧЕЙ И ФИЗИКА ГЛАЗ (V7.6)
// =========================================================================
bool pendingWeatherUpdate = false;
bool pendingAiUpdate = false;

void handleTouchActions() {
  unsigned long now = millis();
  bool pressed = isTouchActive();

  if (pressed) {
    if (!touchDown) {
      touchDown = true;
      touchPressStart = now;
      longPressTriggered = false;
    } else if (!longPressTriggered && (now - touchPressStart >= LONG_PRESS_MS)) {
      longPressTriggered = true;
      if (inConfigMode) return;
      if (showWebIpScreen) {
        showWebIpScreen = false;
        playTapSound();
        return;
      }

      if (isTouchLocked) {
        isTouchLocked = false;
        playHappySound();
        showToast("РАЗБЛОКИРОВАНО", C_GREEN);
        return;
      }

      if (isAsleep) {
        isAsleep = false;
        lastActivity = now;
        applyMood(currentPersonality, currentSubMood);
        playHappySound();
        showToast("Я ПРОСНУЛСЯ!", C_CYAN);
        return;
      }

      isAsleep = true;
      currentPage = 0;
      leftEye.shape = EYE_SLEEP;
      rightEye.shape = EYE_SLEEP;
      clearSoundQueue();
      showToast("СЛАДКИХ СНОВ...", C_BLUE);
    }
  } else {
    if (touchDown) {
      touchDown = false;
      if (!longPressTriggered && (now - touchPressStart >= 25)) {
        if (inConfigMode) {
          inConfigMode = false;
          isOfflineMode = true;
          WiFi.softAPdisconnect(true);
          WiFi.mode(WIFI_OFF);
          playTapSound();
          return;
        }
        tapCount++;
        lastTapReleaseTime = now;
        lastActivity = now;
      }
    }
  }

  if (tapCount > 0 && !touchDown && (now - lastTapReleaseTime >= TAP_WINDOW_MS)) {
    int taps = tapCount;
    tapCount = 0;

    if (showWebIpScreen) {
      showWebIpScreen = false;
      playTapSound();
      return;
    }

    if (isTouchLocked) {
      if (taps == 5) {
        isTouchLocked = false;
        playHappySound();
        showToast("ЗАМОК СНЯТ", C_GREEN);
      } else {
        playTapSound();
        showToast("ЗАБЛОКИРОВАНО (5 тапов)", C_RED);
      }
      return;
    }

    if (isAsleep) {
      isAsleep = false;
      applyMood(currentPersonality, currentSubMood);
      playHappySound();
      return;
    }

    // 5 ТАПОВ — БЛОКИРОВКА ОТ СЛУЧАЙНЫХ КАСАНИЙ
    if (taps == 5) {
      isTouchLocked = true;
      playTapSound();
      showToast("ЗАМОК ВКЛЮЧЕН", C_ORANGE);
      return;
    }

    // 4 ТАПА — ЭКРАН АДРЕСА ВЕБ-ПРИЛОЖЕНИЯ И WI-FI
    if (taps == 4) {
      if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
        showToast("ОФЛАЙН (НЕТ WI-FI)", C_ORANGE);
        playTapSound();
      } else {
        showWebIpScreen = true;
        webIpScreenUntil = now + 20000UL;
        showWebAppAddressScreen();
      }
      return;
    }

    // 3 ТАПА — СМЕНА ХАРАКТЕРА (0..7) ИЛИ СОН ТАМАГОЧИ (НА ЭКРАНЕ 3)
    if (taps == 3) {
      if (currentPage == 3) {
        toggleSleepTamagotchiCat();
      } else {
        currentPage = 0;
        triggerNextUniqueMoodAndChar();
        playHappySound();
        showToast(personalityNames[currentPersonality], C_YELLOW);
      }
      return;
    }

    // 2 ТАПА — ДЕЙСТВИЕ ВНУТРИ ЭКРАНА ИЛИ СМЕНА ЭКРАНА (0 -> 1 -> 2 ... -> 19)
    if (taps == 2) {
      if (currentPage == 2) {
        pendingWeatherUpdate = true;
        playTapSound();
        showToast("ОБНОВЛЯЮ ПОГОДУ...", C_CYAN);
      } else if (currentPage == 3) {
        playTamagotchiCat();
      } else if (currentPage == 14) {
        rollDicePoly(true);
      } else if (currentPage == 16 && binStep >= 1 && binStep <= 5) {
        binStep++;
        playTapSound();
      } else if (currentPage == 17 && raceActive) {
        raceLane = min(2, raceLane + 1);
        playTapSound();
      } else if (currentPage == 18) {
        fireSeaBattle();
      } else {
        currentPage = (currentPage + 1) % TOTAL_PAGES;
        if (currentPage == 0) applyMood(currentPersonality, currentSubMood);
        if (currentPage == 4) lastPostcardAutoSwitch = now;
        if (currentPage == 5) {
          aiPageOpenedTime = now;
          if (aiThought.isEmpty()) pendingAiUpdate = true;
        }
        if (currentPage == 10 && !ratesLoadedOnce) pendingRatesUpdate = true;
        if (currentPage == 15) initMagicSquare();
        if (currentPage == 16) initBinaryTelepath();
        if (currentPage == 17) initMicroRace();
        if (currentPage == 18) initSeaBattle();
        playTapSound();
      }
      return;
    }

    // 1 ТАП — ИНТЕРАКТИВНОЕ ДЕЙСТВИЕ НА ТЕКУЩЕМ ЭКРАНЕ
    if (taps == 1) {
      if (currentPage == 0) {
        int nextSub = (currentSubMood + 1) % 10;
        applyMood(currentPersonality, nextSub);
        playTapSound();
      } else if (currentPage == 1) {
        clockSubMode = 1 - clockSubMode;
        playTapSound();
      } else if (currentPage == 2) {
        weatherSubPage = (weatherSubPage + 1) % 5;
        playTapSound();
      } else if (currentPage == 3) {
        feedTamagotchiCat();
      } else if (currentPage == 4) {
        biomeIndex = getNextUniqueBiome();
        lastPostcardAutoSwitch = now;
        playTapSound();
      } else if (currentPage == 5) {
        pendingAiUpdate = true;
        playTapSound();
      } else if (currentPage == 6) {
        calMonthOffset = (calMonthOffset + 1) % 12;
        playTapSound();
      } else if (currentPage == 7) {
        triggerFortuneCookie();
        currentPage = 14;
      } else if (currentPage == 8) {
        playRandomMelody();
      } else if (currentPage == 9) {
        sunSubPage = 1 - sunSubPage;
        playTapSound();
      } else if (currentPage == 10) {
        pendingRatesUpdate = true;
        playTapSound();
      } else if (currentPage == 11) {
        startRpsGame();
      } else if (currentPage == 12) {
        rollDiceD6();
      } else if (currentPage == 13) {
        rollDicePoly(false);
        currentPage = 14;
      } else if (currentPage == 14) {
        if (fortuneCookieActive) fortuneCookieActive = false;
        else rollDicePoly(false);
      } else if (currentPage == 15) {
        if (magicStep == 0) { magicStep = 1; playSecretMelody(); }
        else { initMagicSquare(); playTapSound(); }
      } else if (currentPage == 16) {
        if (binStep == 0) { binStep = 1; binGuessSum = 0; playTapSound(); }
        else if (binStep <= 5) { binGuessSum += (1 << (binStep - 1)); binStep++; playTapSound(); }
        else { initBinaryTelepath(); playTapSound(); }
      } else if (currentPage == 17) {
        if (!raceActive) { initMicroRace(); raceActive = true; playHappySound(); }
        else { raceLane = max(0, raceLane - 1); playTapSound(); }
      } else if (currentPage == 18) {
        if (sbVictory) { initSeaBattle(); playTapSound(); }
        else {
          for (int i = 1; i <= 36; i++) {
            int nxt = (sbCursor + i) % 36;
            if (sbGrid[nxt / 6][nxt % 6] <= 1) { sbCursor = nxt; break; }
          }
          playTapSound();
        }
      } else if (currentPage == 19) {
        isHighBrightness = !isHighBrightness;
        setBacklight(isHighBrightness ? 255 : 70);
        playTapSound();
        showToast(isHighBrightness ? "ЯРКОСТЬ 100%" : "НОЧНОЙ ЭКРАН", C_CYAN);
      }
    }
  }
}

void updateEyePhysics() {
  unsigned long now = millis();

  if (!isAsleep && currentPage == 0 && now > nextMoodChangeTime) {
    triggerNextUniqueMoodAndChar();
  }

  if (now > nextBlinkTime && !isBlinking) {
    isBlinking = true;
    blinkPhase = 0.0f;
    nextBlinkTime = now + random(2600, 6200);
  }
  if (isBlinking) {
    blinkPhase += 0.24f;
    if (blinkPhase <= 1.0f) {
      leftEye.blinkFactor = blinkPhase;
      rightEye.blinkFactor = blinkPhase;
    } else if (blinkPhase <= 2.0f) {
      leftEye.blinkFactor = 2.0f - blinkPhase;
      rightEye.blinkFactor = 2.0f - blinkPhase;
    } else {
      isBlinking = false;
      leftEye.blinkFactor = 0.0f;
      rightEye.blinkFactor = 0.0f;
    }
  }

  if (now > nextSaccadeTime && !isAsleep) {
    float dx = random(-12, 13);
    float dy = random(-9, 10);
    leftEye.targetX = (120 - EYE_SPACING) + dx;
    rightEye.targetX = (120 + EYE_SPACING) + dx;
    leftEye.targetY = EYE_CENTER_Y + dy;
    rightEye.targetY = EYE_CENTER_Y + dy;
    nextSaccadeTime = now + random(1400, 3800);
  }

  leftEye.x  += (leftEye.targetX - leftEye.x) * 0.16f;
  leftEye.y  += (leftEye.targetY - leftEye.y) * 0.16f;
  rightEye.x += (rightEye.targetX - rightEye.x) * 0.16f;
  rightEye.y += (rightEye.targetY - rightEye.y) * 0.16f;
}
// =========================================================================
// НАЧАЛО БЛОКА 25 (ЧАСТЬ 2) ИЗ 25: SETUP() И LOOP() (V7.6)
// =========================================================================
void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());

  pinMode(TOUCH_PIN, INPUT);
  setupBacklight();
  setBacklight(255);

    // Бузер на ШИМ-канале 1 (как в playNote из Блока 3)
  ledcSetup(1, 2000, 8);
  ledcAttachPin(BUZZER_PIN, 1);
  ledcWrite(1, 0);

  // Аппаратный SPI и инициализация физического экрана ST7789
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(240, 240, SPI_MODE3);
  tft.setRotation(0);
  tft.setSPISpeed(40000000);

  display.fillScreen(C_BG);
  u8g2_for_adafruit_gfx.begin(display);
  u8g2_for_adafruit_gfx.setFontMode(1);
  pushFrame();


  prefs.begin("kotbaton", true);
  wifiSsid      = prefs.getString("wifi_ssid", "");
  wifiPass      = prefs.getString("wifi_pass", "");
  cityName      = prefs.getString("city", "Magnitogorsk");
  tzString      = prefs.getString("tz", "YEKT-5");
  cityLat       = prefs.getFloat("lat", 53.4071f);
  cityLon       = prefs.getFloat("lon", 58.9791f);
  cachedCoordsCity = prefs.getString("latCity", "Magnitogorsk");

  aiProvider    = prefs.getInt("ai_prov", 0);
  aiKeyZai      = prefs.getString("key_zai", "");
  aiKeyDeepSeek = prefs.getString("key_ds", "");
  aiKeyQwen     = prefs.getString("key_qwen", "");
  aiKeyGigaChat = prefs.getString("key_giga", "");
  prefs.end();

  if (aiProvider == 0) aiApiKey = aiKeyZai;
  else if (aiProvider == 1) aiApiKey = aiKeyDeepSeek;
  else if (aiProvider == 2) aiApiKey = aiKeyQwen;
  else aiApiKey = aiKeyGigaChat;

  loadTamagotchiCat();

  leftEye.x = 120 - EYE_SPACING;  leftEye.y = EYE_CENTER_Y;
  rightEye.x = 120 + EYE_SPACING; rightEye.y = EYE_CENTER_Y;
  applyMood(0, 0);
  biomeIndex = getNextUniqueBiome();

  bool connected = smartConnectWiFi(false);
  if (connected) {
    isOfflineMode = false;
    configTzTime(tzString.c_str(), "pool.ntp.org", "time.nist.gov", "google.com");
    if (MDNS.begin("kotbaton")) {
      MDNS.addService("http", "tcp", 80);
    }
    setupWebServer();

    showWebIpScreen = true;
    webIpScreenUntil = millis() + 6000UL;
    showWebAppAddressScreen();

    getWeatherAndForecast();
    lastWeatherUpdate = millis();
  }

  lastActivity = millis();
  playStartupMelody();
}

void loop() {
  unsigned long now = millis();

  if (inConfigMode) {
    server.handleClient();
    handleTouchActions();
    unsigned long elapsed = now - configPortalStartTime;
    if (elapsed >= CONFIG_PORTAL_TIMEOUT_MS) {
      inConfigMode = false;
      isOfflineMode = true;
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_OFF);
    } else {
      static unsigned long lastCfgDraw = 0;
      if (now - lastCfgDraw >= 1000UL) {
        lastCfgDraw = now;
        drawConfigPortalScreen((CONFIG_PORTAL_TIMEOUT_MS - elapsed) / 1000UL);
      }
    }
    delay(15);
    return;
  }

  if (!isOfflineMode && WiFi.status() == WL_CONNECTED) {
    server.handleClient();
  }

  updateSound();
  handleTouchActions();
  updateTamagotchiCat();

  if (pendingWeatherUpdate) {
    pendingWeatherUpdate = false;
    getWeatherAndForecast();
    lastWeatherUpdate = millis();
  }
  if (pendingAiUpdate) {
    pendingAiUpdate = false;
    fetchAiThought();
  }
  if (pendingRatesUpdate) {
    pendingRatesUpdate = false;
    fetchCurrencyRates();
  }

  if (!isOfflineMode && WiFi.status() == WL_CONNECTED) {
    if (now - lastWeatherUpdate >= WEATHER_INTERVAL) {
      lastWeatherUpdate = now;
      getWeatherAndForecast();
    }
  } else if (!isOfflineMode && WiFi.status() != WL_CONNECTED) {
    if (now - lastReconnectAttempt >= RECONNECT_INTERVAL) {
      lastReconnectAttempt = now;
      if (smartConnectWiFi(true)) {
        configTzTime(tzString.c_str(), "pool.ntp.org", "time.nist.gov");
        setupWebServer();
      }
    }
  }

  if (!isAsleep && currentPage == 0 && (now - lastActivity >= SLEEP_TIMEOUT_MS)) {
    isAsleep = true;
    leftEye.shape = EYE_SLEEP;
    rightEye.shape = EYE_SLEEP;
    clearSoundQueue();
  }

  if (showWebIpScreen) {
    if (now > webIpScreenUntil) showWebIpScreen = false;
    else { delay(20); return; }
  }

  switch (currentPage) {
    case 0:
      updateEyePhysics();
      display.fillScreen(C_BG);
      drawUltraProEye(leftEye, true);
      drawUltraProEye(rightEye, false);
      drawSecretOverlay();
      break;
    case 1:  drawClockPage(); break;
    case 2:  drawWeatherPage(); break;
    case 3:  drawTamagotchiCatPage(); break;
    case 4:  drawPostcardPage(); break;
    case 5:  drawAiThoughtPage(); break;
    case 6:  drawCalendarPage(); break;
    case 7:  drawTodayInfoPage(); break;
    case 8:  drawMoonPhasePage(); break;
    case 9:  drawSunInfoPage(); break;
    case 10: drawCurrencyPage(); break;
    case 11: drawRpsPage(); break;
    case 12: drawDiceD6Page(); break;
    case 13: drawCoinPage(); break;
    case 14: drawPolyDicePage(); break;
    case 15: drawMagicSquarePage(); break;
    case 16: drawBinaryTelepathPage(); break;
    case 17: drawMicroRacePage(); break;
    case 18: drawSeaBattlePage(); break;
    case 19: drawSystemMonitorPage(); break;
  }

  drawToastOverlay();
  pushFrame();
  delay(15);
}
// =========================================================================
// КОНЕЦ БЛОКА 25 ИЗ 25 — ПРОШИВКА КОТ-БАТОН PRO V7.6 ГОТОВА!
// =========================================================================
