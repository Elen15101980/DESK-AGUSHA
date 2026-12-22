/*
 * =========================================================================
 * ПРОЕКТ: Умный настольный робот-помощник «Кот-Батон» (Прошивка KOT-BATON V7.5 PRO)
 * =========================================================================
 * ОПИСАНИЕ:
 *   Настольный интерактивный робот-компаньон с 22 рабочими экранами, 10 характерами
 *   (100 уникальных многоцветных крупных глаз/мордочек: Кот-Батон, Учёный,
 *   Хулиган, Мечтатель, Робот, Принцесса, Мультяшка, Аниме, Совёнок, Космик),
 *   крупным разноцветным Тамагочи-Котом, 16-битными живыми открытками, погодной
 *   метеостанцией, курсами ЦБ РФ со стрелками тренда и ключевой ставкой,
 *   ИИ-анекдотами (Z.ai, GigaChat, DeepSeek, Qwen), 4 фокусами, Оракулом,
 *   Биоритмами, веб-пультом управления и 8 игровыми скринсейверами.
 *
 * ПОРЯДОК 22 ЭКРАНОВ (TOTAL_PAGES = 22):
 *   0: Глаза и мордочки (10 характеров, 100 эмоций)
 *   1: Часы и Мировое время
 *   2: Погода (5 вкладок: Сейчас, Метео, 3 дня, Воздух/УФ, Бури Kp)
 *   3: Живые открытки 16-bit (11 биомов + 6 праздников)
 *   4: Тамагочи-Кот (1-Еда, 2-Игра, 3-Сон)
 *   5: Анекдот и шутка от ИИ
 *   6: Оракул Кота (Таро, Руны Одина, И-Цзин)
 *   7: Биоритмы дня (шкалы + график на 7 дней)
 *   8: Календарь с праздниками
 *   9: Какой сегодня день (366 событий)
 *  10: Курсы валют ЦБ РФ (USD, EUR, CNY + Ставка ЦБ)
 *  11: Фазы Луны
 *  12: Солнце и Фоточас
 *  13: Игра «Камень-Ножницы-Бумага»
 *  14: 3D-Кубик D6
 *  15: 3D-Монетка с чеканкой (Орёл / Решка)
 *  16: Многогранники D12 / D20 и Печенька судьбы
 *  17: Фокус «Магический квадрат»
 *  18: Фокус «Двоичный телепат» (1..31)
 *  19: Фокус «Алхимик чисел»
 *  20: Телепат «Страна и Зверь»
 *  21: Системный монитор V7.5
 *
 * АППАРАТНАЯ ЧАСТЬ (ЖЕЛЕЗО V7.4 / V7.5):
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
#include <Update.h>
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
void startNewSaverSession(bool forceResetGame);
bool smartConnectWiFi(bool silentBackground);
void initMagicSquare();
void initBinaryTelepath();
void initAlchemistGame();
void initCountryAnimalGame();
void feedTamagotchiCat();
void playTamagotchiCat();
void toggleSleepTamagotchiCat();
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

void clearSoundQueue() {
  sqHead = 0;
  sqTail = 0;
  sqNoteEndTime = 0;
  sqIsPause = false;
  ledcWriteTone(1, 0);
}

void playNote(int freq, int dur) {
  if (soundMuted || isSilentNightTime()) return;
  int nextTail = (sqTail + 1) % MAX_SOUND_QUEUE;
  if (nextTail == sqHead) return; // Очередь заполнена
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
    // Делаем короткую паузу (15% от длительности) между нотами для чёткости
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
  clearSoundQueue(); // Новая мелодия прерывает старую, чтобы звуки не наслаивались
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
// НАЧАЛО БЛОКА 4 ИЗ 25: 10 ХАРАКТЕРОВ (100 ГЛАЗ/МОРДОЧЕК) И 22 ЭКРАНА
// =========================================================================
#define TOTAL_PAGES 22
#define TOTAL_CHARS 10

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

enum EyeShape {
  // 0: Кот-Батон (0..9)
  EYE_CAT_NORMAL = 0, EYE_CAT_PURR = 1, EYE_CAT_BLINK_WINK = 2, EYE_CAT_BIG_PUPIL = 3, EYE_CAT_HAPPY_ARC = 4,
  EYE_CAT_SIDE_GLANCE = 5, EYE_CAT_HEART_EYES = 6, EYE_CAT_SLEEPY_LID = 7, EYE_CAT_UWU = 8, EYE_CAT_PLAYFUL = 9,

  // 1: Учёный (10..19)
  EYE_SCI_GLASSES = 10, EYE_SCI_MONOCLE = 11, EYE_SCI_SCANNER = 12, EYE_SCI_SQUINT_THINK = 13, EYE_SCI_BINARY = 14,
  EYE_SCI_EUREKA = 15, EYE_SCI_CALCULATE = 16, EYE_SCI_RETICLE = 17, EYE_SCI_WISE_BROW = 18, EYE_SCI_NERD_SQUARE = 19,

  // 2: Хулиган (20..29)
  EYE_HUL_SMIRK = 20, EYE_HUL_ANGRY_V = 21, EYE_HUL_WINK_GRIN = 22, EYE_HUL_SUNGLASSES = 23, EYE_HUL_DEVIL = 24,
  EYE_HUL_SUSPICIOUS = 25, EYE_HUL_CRAZY = 26, EYE_HUL_CROSS_EYE = 27, EYE_HUL_LASER = 28, EYE_HUL_PIRATE = 29,

  // 3: Мечтатель (30..39)
  EYE_DRM_STARRY = 30, EYE_DRM_SPARKLE = 31, EYE_DRM_MOON_LIDS = 32, EYE_DRM_LOOK_UP = 33, EYE_DRM_SOFT_OVAL = 34,
  EYE_DRM_CLOUD_BROW = 35, EYE_DRM_DIZZY_SWIRL = 36, EYE_DRM_GENTLE_WINK = 37, EYE_DRM_DAZZLE = 38, EYE_DRM_DAYDREAM = 39,

  // 4: Робот (40..49)
  EYE_BOT_LED_ROUND = 40, EYE_BOT_VISOR_BAR = 41, EYE_BOT_PIXEL_GRID = 42, EYE_BOT_TARGET = 43, EYE_BOT_HAPPY_CARET = 44,
  EYE_BOT_LOADING = 45, EYE_BOT_CYBORG = 46, EYE_BOT_SHIELD = 47, EYE_BOT_EQUALIZER = 48, EYE_BOT_STANDBY = 49,

  // 5: Принцесса (50..59)
  EYE_PRN_LASHES = 50, EYE_PRN_CROWN = 51, EYE_PRN_HEART_BLUSH = 52, EYE_PRN_DIAMOND = 53, EYE_PRN_CUTE_WINK = 54,
  EYE_PRN_BOW_EYES = 55, EYE_PRN_PRINCESS_ARC = 56, EYE_PRN_ROYAL_GAZE = 57, EYE_PRN_KISS = 58, EYE_PRN_STAR_LASH = 59,

  // 6: Мультяшка (60..69)
  EYE_TOON_PIKACHU = 60, EYE_TOON_KROSH = 61, EYE_TOON_SPONGEBOB = 62, EYE_TOON_MINION = 63, EYE_TOON_STITCH = 64,
  EYE_TOON_SONIC = 65, EYE_TOON_SPIDERMAN = 66, EYE_TOON_BENDER = 67, EYE_TOON_SIMONSCAT = 68, EYE_TOON_TOTORO = 69,

  // 7: Аниме (70..79)
  EYE_ANI_KIRAKIRA = 70, EYE_ANI_NEKO = 71, EYE_ANI_TSUNDERE = 72, EYE_ANI_SAILOR = 73, EYE_ANI_STARJOY = 74,
  EYE_ANI_SLEEPY = 75, EYE_ANI_KUUDERE = 76, EYE_ANI_DOKIDOKI = 77, EYE_ANI_UWU_SHY = 78, EYE_ANI_IDOL_WINK = 79,

  // 8: Совёнок (80..89)
  EYE_OWL_CURIOUS = 80, EYE_OWL_SURPRISED = 81, EYE_OWL_HAPPY = 82, EYE_OWL_WINK = 83, EYE_OWL_SLEEPY = 84,
  EYE_OWL_PROFESSOR = 85, EYE_OWL_LOVE = 86, EYE_OWL_SLY = 87, EYE_OWL_STARRY = 88, EYE_OWL_NIGHTWATCH = 89,

  // 9: Космик (90..99)
  EYE_SPC_HELMET = 90, EYE_SPC_ALIEN = 91, EYE_SPC_SATURN = 92, EYE_SPC_COSMOCAT = 93, EYE_SPC_GALAXY = 94,
  EYE_SPC_WINK = 95, EYE_SPC_STARGAZER = 96, EYE_SPC_SOLAR = 97, EYE_SPC_BLACKHOLE = 98, EYE_SPC_CAPTAIN = 99,

  EYE_SLEEP = 100,
  EYE_BOOT  = 101
};

const int personalityMoods[TOTAL_CHARS][10] = {
  { 0,  1,  2,  3,  4,  5,  6,  7,  8,  9 },
  { 10, 11, 12, 13, 14, 15, 16, 17, 18, 19 },
  { 20, 21, 22, 23, 24, 25, 26, 27, 28, 29 },
  { 30, 31, 32, 33, 34, 35, 36, 37, 38, 39 },
  { 40, 41, 42, 43, 44, 45, 46, 47, 48, 49 },
  { 50, 51, 52, 53, 54, 55, 56, 57, 58, 59 },
  { 60, 61, 62, 63, 64, 65, 66, 67, 68, 69 },
  { 70, 71, 72, 73, 74, 75, 76, 77, 78, 79 },
  { 80, 81, 82, 83, 84, 85, 86, 87, 88, 89 },
  { 90, 91, 92, 93, 94, 95, 96, 97, 98, 99 }
};

const char* personalityNames[TOTAL_CHARS] = {
  "Кот-Батон", "Учёный", "Хулиган", "Мечтатель", "Робот", "Принцесса", "Мультяшка", "Аниме", "Совёнок", "Космик"
};
// =========================================================================
// КОНЕЦ БЛОКА 4 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 5 ИЗ 25: ФИЗИКА ГЛАЗ, ЯРКОСТЬ ЭКРАНА И ПАМЯТЬ NVS
// =========================================================================
const uint16_t personalityColors[TOTAL_CHARS] = {
  C_EYE_CYAN, C_EYE_GOLD, C_RED, C_PINK, C_CYAN, 0xF8B2, C_YELLOW, 0xF81F, C_ORANGE, C_GREEN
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
// НАЧАЛО БЛОКА 8 (ЧАСТЬ 1) ИЗ 25: МОРДОЧКИ МЕЧТАТЕЛЯ (30..39) [240x240]
// =========================================================================
void drawDetailedEye(int cx, int cy, int rOuter, int rIris, int rPupil, int px, int py, uint16_t scleraCol, uint16_t irisCol) {
  display.fillCircle(cx, cy, rOuter, scleraCol);
  display.fillCircle(cx + px, cy + py, rIris, irisCol);
  display.fillCircle(cx + px, cy + py, rPupil, C_BG);
  display.fillCircle(cx + px - rPupil / 2 - 2, cy + py - rPupil / 2 - 2, max(3, rPupil / 3), C_WHITE);
  display.fillCircle(cx + px + rPupil / 2 + 1, cy + py + rPupil / 2 + 1, max(2, rPupil / 5), C_WHITE);
}

bool drawSpecialEyesPairPart3(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  (void)col;
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

  // ================= 3: МЕЧТАТЕЛЬ (30..39) =================
  if (shape == EYE_DRM_STARRY) {
    int pulse = (int)(sinf(t / 220.0f) * 3.0f);
    display.fillCircle(lx, ly - 10, 44, C_WHITE);
    display.fillCircle(rx, ry - 10, 44, C_WHITE);
    display.fillCircle(lx + px, ly - 10 + py, 32, C_PURPLE);
    display.fillCircle(rx + px, ry - 10 + py, 32, C_PURPLE);
    drawStarShape(lx + px, ly - 10 + py, 20 + pulse, C_YELLOW);
    drawStarShape(rx + px, ry - 10 + py, 20 + pulse, C_YELLOW);
    display.fillCircle(lx - 12 + px, ly - 22 + py, 6, C_WHITE);
    display.fillCircle(rx - 12 + px, ry - 22 + py, 6, C_WHITE);
    display.fillCircle(120, 188, 13 + pulse / 2, C_PINK);
    display.drawCircle(120, 188, 14 + pulse / 2, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_SPARKLE) {
    int glint = (int)(sinf(t / 240.0f) * 2.0f);
    drawDetailedEye(lx, ly - 10, 44, 32, 16, px, py, C_WHITE, C_BLUE);
    drawDetailedEye(rx, ry - 10, 44, 32, 16, px, py, C_WHITE, C_BLUE);
    display.fillCircle(lx - 14 + px, ly - 22 + py, 8 + glint, C_WHITE);
    display.fillCircle(rx - 14 + px, ry - 22 + py, 8 + glint, C_WHITE);
    display.fillEllipse(34, 162, 18, 8, C_PINK);
    display.fillEllipse(206, 162, 18, 8, C_PINK);
    display.drawCircle(111, 188, 9, C_PINK);
    display.drawCircle(129, 188, 9, C_PINK);
    display.fillRect(100, 177, 40, 11, C_BG);
    return true;
  }
  if (shape == EYE_DRM_MOON_LIDS) {
    int starPulse = (int)(sinf(t / 280.0f) * 2.0f);
    for (int w = -3; w <= 3; w++) {
      display.drawCircle(lx, ly - 24 + w, 36, C_CYAN);
      display.drawCircle(rx, ry - 24 + w, 36, C_CYAN);
    }
    display.fillRect(0, ly - 64, 240, 44, C_BG);
    display.drawLine(lx - 34, ly - 12, lx - 42, ly - 4, C_CYAN);
    display.drawLine(rx + 34, ry - 12, rx + 42, ry - 4, C_CYAN);
    display.fillCircle(120, 42, 14, C_YELLOW);
    display.fillCircle(126, 38, 12, C_BG);
    drawStarShape(94, 36, 7 + starPulse, C_WHITE);
    display.fillEllipse(120, 186, 11, 7, C_PINK);
    int drool = (t / 45) % 24;
    display.fillCircle(128, 192 + drool, 4, C_CYAN);
    return true;
  }
  if (shape == EYE_DRM_LOOK_UP) {
    int floatY = (int)(sinf(t / 400.0f) * 3.0f);
    drawDetailedEye(lx, ly - 6, 42, 28, 14, 0, -14 + floatY, C_WHITE, C_PINK);
    drawDetailedEye(rx, ry - 6, 42, 28, 14, 0, -14 + floatY, C_WHITE, C_PINK);
    display.drawLine(lx - 32, ly - 50, lx + 24, ly - 60, C_LIGHT);
    display.drawLine(rx - 24, ry - 60, rx + 32, ry - 50, C_LIGHT);
    display.drawCircle(120, 182, 15, C_YELLOW);
    display.fillRect(102, 165, 36, 17, C_BG);
    return true;
  }
  if (shape == EYE_DRM_SOFT_OVAL) {
    display.fillRoundRect(lx - 38, ly - 48, 76, 84, 36, C_WHITE);
    display.fillRoundRect(rx - 38, ry - 48, 76, 84, 36, C_WHITE);
    display.fillCircle(lx + px, ly - 6 + py, 26, C_CYAN);
    display.fillCircle(rx + px, ry - 6 + py, 26, C_CYAN);
    display.fillCircle(lx + px, ly - 6 + py, 14, C_BG);
    display.fillCircle(rx + px, ry - 6 + py, 14, C_BG);
    display.fillCircle(lx - 8 + px, ly - 15 + py, 7, C_WHITE);
    display.fillCircle(rx - 8 + px, ry - 15 + py, 7, C_WHITE);
    display.fillEllipse(34, 162, 20, 8, C_PINK);
    display.fillEllipse(206, 162, 20, 8, C_PINK);
    display.drawCircle(111, 186, 8, C_WHITE);
    display.drawCircle(129, 186, 8, C_WHITE);
    display.fillRect(100, 176, 40, 10, C_BG);
    return true;
  }
  if (shape == EYE_DRM_CLOUD_BROW) {
    int bounce = (int)(sinf(t / 180.0f) * 3.0f);
    drawDetailedEye(lx, ly - 10 + bounce, 42, 26, 13, px, py, C_WHITE, C_CYAN);
    drawDetailedEye(rx, ry - 10 - bounce, 32, 20, 10, px, py, C_WHITE, C_YELLOW);
    int dropY = 46 + ((t / 40) % 22);
    display.fillCircle(214, dropY, 7, C_CYAN);
    display.fillTriangle(207, dropY, 221, dropY, 214, dropY - 12, C_CYAN);
    for (int wx = 82; wx <= 158; wx += 4) {
      int wy = 188 + (int)(sinf(wx * 0.25f + t / 120.0f) * 5.0f);
      display.fillCircle(wx, wy, 2, C_ORANGE);
    }
    return true;
  }
  if (shape == EYE_DRM_DIZZY_SWIRL) {
    int phase = (t / 110) % 10;
    display.fillCircle(lx, ly - 10, 42, C_WHITE);
    display.fillCircle(rx, ry - 10, 42, C_WHITE);
    uint16_t swCols[3] = { C_PINK, C_PURPLE, C_BLUE };
    int ci = 0;
    for (int r = 38 - phase; r >= 6; r -= 9) {
      uint16_t sc = swCols[(ci++) % 3];
      display.drawCircle(lx, ly - 10, r, sc);
      display.drawCircle(lx + 1, ly - 10, r, sc);
      display.drawCircle(rx, ry - 10, r, sc);
      display.drawCircle(rx - 1, ry - 10, r, sc);
    }
    int sx = 120 + (int)(sinf(t / 200.0f) * 34.0f);
    drawStarShape(sx, 34, 8, C_YELLOW);
    display.fillCircle(120, 188, 11, C_PINK);
    display.drawCircle(120, 188, 12, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_GENTLE_WINK) {
    int starPulse = (int)(sinf(t / 240.0f) * 3.0f);
    drawDetailedEye(lx, ly - 8, 42, 28, 15, px, py, C_WHITE, C_PURPLE);
    for (int tLine = -4; tLine <= 4; tLine++) display.drawCircle(rx, ry + 8 + tLine, 34, C_PINK);
    display.fillRect(rx - 44, ry + 10, 88, 44, C_BG);
    drawStarShape(rx + 28, ry - 34, 13 + starPulse, C_YELLOW);
    display.drawCircle(120, 178, 18, C_PINK);
    display.fillRect(98, 158, 44, 20, C_BG);
    return true;
  }
  if (shape == EYE_DRM_DAZZLE) {
    int pulse = (int)(sinf(t / 200.0f) * 3.0f);
    display.fillCircle(lx, ly - 8, 42, C_WHITE);
    display.fillCircle(rx, ry - 8, 42, C_WHITE);
    display.fillTriangle(lx, ly - 38 - pulse, lx + 28 + pulse, ly - 8, lx, ly + 22 + pulse, C_CYAN);
    display.fillTriangle(lx, ly - 38 - pulse, lx - 28 - pulse, ly - 8, lx, ly + 22 + pulse, C_BLUE);
    display.fillTriangle(rx, ry - 38 - pulse, rx + 28 + pulse, ry - 8, rx, ry + 22 + pulse, C_CYAN);
    display.fillTriangle(rx, ry - 38 - pulse, rx - 28 - pulse, ry - 8, rx, ry + 22 + pulse, C_BLUE);
    display.fillCircle(lx - 8, ly - 16, 6, C_WHITE);
    display.fillCircle(rx - 8, ry - 16, 6, C_WHITE);
    display.fillRoundRect(92, 176, 56, 20, 10, C_PINK);
    display.fillRect(92, 172, 56, 8, C_BG);
    return true;
  }
  if (shape == EYE_DRM_DAYDREAM) {
    drawDetailedEye(lx, ly - 8, 42, 26, 13, 10, 4, C_WHITE, C_PURPLE);
    drawDetailedEye(rx, ry - 8, 42, 26, 13, 10, 4, C_WHITE, C_PURPLE);
    display.fillRect(lx - 46, ly - 52, 92, 36, C_BG);
    display.fillRect(rx - 46, ry - 52, 92, 36, C_BG);
    display.fillRoundRect(lx - 42, ly - 18, 84, 6, 3, C_PINK);
    display.fillRoundRect(rx - 42, ry - 18, 84, 6, 3, C_PINK);
    display.fillEllipse(120, 188, 10, 13, C_PINK);
    display.drawEllipse(120, 188, 11, 14, C_WHITE);
    return true;
  }
  // ================= 4: РОБОТ (40..49) =================
  if (shape == EYE_BOT_LED_ROUND) {
    display.drawCircle(lx, ly - 10, 44, C_CYAN); display.drawCircle(lx, ly - 10, 42, C_CYAN);
    display.drawCircle(rx, ry - 10, 44, C_CYAN); display.drawCircle(rx, ry - 10, 42, C_CYAN);
    display.fillCircle(lx + px, ly - 10 + py, 24, C_GREEN);
    display.fillCircle(rx + px, ry - 10 + py, 24, C_GREEN);
    display.fillCircle(lx + px, ly - 10 + py, 11, C_BG);
    display.fillCircle(rx + px, ry - 10 + py, 11, C_BG);
    display.fillCircle(lx - 7 + px, ly - 17 + py, 5, C_WHITE);
    display.fillCircle(rx - 7 + px, ry - 17 + py, 5, C_WHITE);
    for (int dx = -36; dx <= 36; dx += 12) {
      int dy = (dx * dx) / 90;
      display.fillRect(120 + dx - 4, 192 - dy, 8, 6, C_CYAN);
    }
    return true;
  }
  if (shape == EYE_BOT_VISOR_BAR) {
    display.fillRoundRect(lx - 42, ly - 32, 84, 54, 18, 0x0844);
    display.fillRoundRect(rx - 42, ry - 32, 84, 54, 18, 0x0844);
    display.drawRoundRect(lx - 42, ly - 32, 84, 54, 18, C_CYAN);
    display.drawRoundRect(rx - 42, ry - 32, 84, 54, 18, C_CYAN);
    display.fillRect(102, ly - 8, 36, 6, C_CYAN);
    int scan = (int)(sinf(t / 220.0f) * 20.0f);
    display.fillCircle(lx + scan, ly - 5, 13, C_RED);
    display.fillCircle(rx + scan, ry - 5, 13, C_RED);
    display.fillCircle(lx + scan - 4, ly - 9, 4, C_WHITE);
    display.fillCircle(rx + scan - 4, ry - 9, 4, C_WHITE);
    for (int b = -4; b <= 4; b++) {
      int vh = 6 + abs((int)(sinf(t / 110.0f + b) * 18.0f));
      display.fillRect(120 + b * 14 - 4, 188 - vh / 2, 8, vh, C_CYAN);
    }
    return true;
  }
  if (shape == EYE_BOT_PIXEL_GRID) {
    display.fillTriangle(32, 54, 50, 16, 78, 48, C_CYAN);
    display.fillTriangle(208, 54, 190, 16, 162, 48, C_CYAN);
    for (int gx = -2; gx <= 2; gx++) {
      for (int gy = -2; gy <= 2; gy++) {
        if (abs(gx) == 2 && abs(gy) == 2) continue;
        bool isPupil = (abs(gx - px / 10) <= 0 && abs(gy - py / 10) <= 0);
        uint16_t c = isPupil ? C_BG : C_YELLOW;
        if (gx == -1 && gy == -1) c = C_WHITE;
        display.fillRect(lx + gx * 15 - 6, ly - 6 + gy * 15 - 6, 13, 13, c);
        display.fillRect(rx + gx * 15 - 6, ry - 6 + gy * 15 - 6, 13, 13, c);
      }
    }
    display.fillRect(92, 184, 56, 7, C_GREEN);
    display.fillRect(84, 177, 8, 7, C_GREEN);
    display.fillRect(148, 177, 8, 7, C_GREEN);
    return true;
  }
  if (shape == EYE_BOT_TARGET) {
    int pulse = (int)(sinf(t / 220.0f) * 3.0f);
    display.drawCircle(lx, ly - 8, 44, C_GREEN); display.drawCircle(lx, ly - 8, 28 + pulse, C_CYAN);
    display.drawCircle(rx, ry - 8, 44, C_GREEN); display.drawCircle(rx, ry - 8, 28 + pulse, C_CYAN);
    display.fillCircle(lx + px, ly - 8 + py, 14, C_RED);
    display.fillCircle(rx + px, ry - 8 + py, 14, C_RED);
    display.fillCircle(lx - 4 + px, ly - 12 + py, 4, C_WHITE);
    display.fillCircle(rx - 4 + px, ry - 12 + py, 4, C_WHITE);
    display.drawFastHLine(76, 188, 88, C_GREEN);
    display.fillRect(114, 182, 12, 12, C_RED);
    return true;
  }
  if (shape == EYE_BOT_HAPPY_CARET) {
    int bounce = (int)(sinf(t / 210.0f) * 3.0f);
    for (int tLine = -5; tLine <= 5; tLine++) {
      display.drawLine(lx - 38, ly + 12 + tLine + bounce, lx, ly - 28 + tLine + bounce, C_GREEN);
      display.drawLine(lx, ly - 28 + tLine + bounce, lx + 38, ly + 12 + tLine + bounce, C_GREEN);
      display.drawLine(rx - 38, ry + 12 + tLine + bounce, rx, ry - 28 + tLine + bounce, C_GREEN);
      display.drawLine(rx, ry - 28 + tLine + bounce, rx + 38, ry + 12 + tLine + bounce, C_GREEN);
    }
    display.fillRect(22, 148 + bounce, 24, 10, C_PINK);
    display.fillRect(194, 148 + bounce, 24, 10, C_PINK);
    display.fillRoundRect(82, 174 + bounce, 76, 26, 10, C_GREEN);
    display.fillRect(82, 170 + bounce, 76, 10, C_BG);
    return true;
  }
  if (shape == EYE_BOT_LOADING) {
    display.drawCircle(lx, ly - 8, 42, C_BLUE); display.drawCircle(rx, ry - 8, 42, C_BLUE);
    display.fillCircle(lx, ly - 8, 12, C_CYAN); display.fillCircle(rx, ry - 8, 12, C_CYAN);
    display.fillCircle(lx - 4, ly - 12, 4, C_WHITE); display.fillCircle(rx - 4, ry - 12, 4, C_WHITE);
    float ang = (t / 150.0f);
    for (int k = 0; k < 8; k++) {
      float a = ang + k * 0.7854f;
      int r = (k == 0) ? 8 : 5;
      uint16_t c = (k < 3) ? C_YELLOW : C_CYAN;
      display.fillCircle(lx + cosf(a) * 28, ly - 8 + sinf(a) * 28, r, c);
      display.fillCircle(rx + cosf(a) * 28, ry - 8 + sinf(a) * 28, r, c);
    }
    display.drawRect(74, 180, 92, 16, C_CYAN);
    display.fillRect(77, 183, ((t / 25) % 86), 10, C_YELLOW);
    return true;
  }
  if (shape == EYE_BOT_CYBORG) {
    drawDetailedEye(lx, ly - 8, 42, 26, 14, px, py, C_WHITE, C_CYAN);
    display.drawRoundRect(rx - 42, ry - 36, 84, 58, 12, C_ORANGE);
    display.fillRoundRect(rx - 34, ry - 26, 68, 38, 8, 0x2000);
    display.fillCircle(rx + px, ry - 7, 14, C_RED);
    display.fillCircle(rx + px, ry - 7, 6, C_YELLOW);
    display.fillCircle(rx - 4 + px, ry - 11, 3, C_WHITE);
    display.drawLine(82, 186, 158, 180, C_ORANGE);
    display.drawLine(82, 187, 158, 181, C_ORANGE);
    return true;
  }
  if (shape == EYE_BOT_SHIELD) {
    display.fillRoundRect(lx - 42, ly - 36, 84, 64, 12, C_BLUE);
    display.fillRoundRect(rx - 42, ry - 36, 84, 64, 12, C_BLUE);
    display.fillRoundRect(lx - 32, ly - 24, 64, 40, 8, C_BG);
    display.fillRoundRect(rx - 32, ry - 24, 64, 40, 8, C_BG);
    display.fillCircle(lx + px, ly - 4 + py, 16, C_CYAN);
    display.fillCircle(rx + px, ry - 4 + py, 16, C_CYAN);
    display.fillCircle(lx - 5 + px, ly - 10 + py, 5, C_WHITE);
    display.fillCircle(rx - 5 + px, ry - 10 + py, 5, C_WHITE);
    display.fillRoundRect(88, 180, 64, 14, 5, C_CYAN);
    return true;
  }
  if (shape == EYE_BOT_EQUALIZER) {
    display.fillRoundRect(2, 68, 14, 64, 6, C_PINK);
    display.fillRoundRect(224, 68, 14, 64, 6, C_PINK);
    drawDetailedEye(lx, ly - 8, 38, 24, 12, px, py, C_CYAN, C_PURPLE);
    drawDetailedEye(rx, ry - 8, 38, 24, 12, px, py, C_CYAN, C_PURPLE);
    uint16_t eqCols[5] = { C_GREEN, C_CYAN, C_YELLOW, C_ORANGE, C_RED };
    for (int b = -4; b <= 4; b++) {
      int mh = 6 + ((int)(fabs(sinf(t / 120.0f + b * 0.7f)) * 22));
      display.fillRect(120 + b * 14 - 4, 196 - mh / 2, 8, mh, eqCols[abs(b)]);
    }
    return true;
  }
  if (shape == EYE_BOT_STANDBY) {
    int breathe = (int)(sinf(t / 400.0f) * 3.0f);
    display.fillRoundRect(lx - 42, ly - 18 - breathe / 2, 84, 24 + breathe, 10, C_BLUE);
    display.fillRoundRect(rx - 42, ry - 18 - breathe / 2, 84, 24 + breathe, 10, C_BLUE);
    display.fillRoundRect(lx - 24, ly - 10, 48, 8, 4, C_YELLOW);
    display.fillRoundRect(rx - 24, ry - 10, 48, 8, 4, C_YELLOW);
    display.fillCircle(120, 184, 8 + breathe / 2, C_CYAN);
    display.drawBitmap(192, 42 - ((t / 350) % 10), bmp_zzz, 16, 16, C_CYAN);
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
// НАЧАЛО БЛОКА 10.1 ИЗ 25: МНОГОЦВЕТНЫЕ МОРДОЧКИ МУЛЬТЯШЕК (60..69)
// =========================================================================
bool drawSpecialEyesPairPart5_Cartoons(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // 60: ПИКАЧУ (Жёлтый фон, крупные чёрные глаза с бликами, алые щёки, молнии)
  if (shape == EYE_TOON_PIKACHU) {
    display.fillScreen(C_YELLOW);
    display.fillCircle(lx, ly - 10, 34, C_BG);
    display.fillCircle(rx, ry - 10, 34, C_BG);
    display.fillCircle(lx - 10 + px / 2, ly - 20 + py / 2, 11, C_WHITE);
    display.fillCircle(rx - 10 + px / 2, ry - 20 + py / 2, 11, C_WHITE);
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

  // 61: КРОШ (Ярко-голубой, длинные ушки, белые глаза, розовый нос, 2 зуба)
  if (shape == EYE_TOON_KROSH) {
    display.fillScreen(C_CYAN);
    display.fillRoundRect(74, 0, 34, 42, 14, C_BLUE);
    display.fillRoundRect(132, 0, 34, 42, 14, C_BLUE);
    display.fillCircle(lx, ly - 6, 38, C_WHITE);
    display.fillCircle(rx, ry - 6, 38, C_WHITE);
    display.drawCircle(lx, ly - 6, 38, C_BG);
    display.drawCircle(rx, ry - 6, 38, C_BG);
    display.fillCircle(lx + 8 + px, ly - 6 + py, 14, C_BG);
    display.fillCircle(rx - 8 + px, ry - 6 + py, 14, C_BG);
    display.fillCircle(lx + 4 + px, ly - 11 + py, 5, C_WHITE);
    display.fillCircle(rx - 12 + px, ry - 11 + py, 5, C_WHITE);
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

  // 62: ГУБКА БОБ (Жёлтый фон, большие голубые глаза с ресницами, нос и 2 зуба)
  if (shape == EYE_TOON_SPONGEBOB) {
    display.fillScreen(C_YELLOW);
    display.fillCircle(24, 34, 10, C_ORANGE);
    display.fillCircle(214, 40, 12, C_ORANGE);
    display.fillCircle(26, 204, 11, C_ORANGE);
    for (int k = -1; k <= 1; k++) {
      display.fillRect(lx + k * 18 - 3, ly - 62, 6, 18, C_BG);
      display.fillRect(rx + k * 18 - 3, ry - 62, 6, 18, C_BG);
    }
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

  // 63: МИНЬОН (Жёлтый фон, гигантский глаз циклопа в серебристых очках с ремешком)
  if (shape == EYE_TOON_MINION) {
    display.fillScreen(C_YELLOW);
    display.fillRect(0, 88, 240, 28, C_BG);
    display.fillCircle(120, 102, 64, C_LIGHT);
    display.drawCircle(120, 102, 64, C_GRAY);
    display.fillCircle(120, 102, 50, C_WHITE);
    display.drawCircle(120, 102, 50, C_BG);
    display.fillCircle(120 + px, 102 + py, 24, 0x8A22);
    display.fillCircle(120 + px, 102 + py, 12, C_BG);
    display.fillCircle(112 + px, 94 + py, 6, C_WHITE);
    for (int w = -2; w <= 2; w++) {
      display.drawLine(82, 192 + w, 120, 206 + w, C_BG);
      display.drawLine(120, 206 + w, 158, 192 + w, C_BG);
    }
    return true;
  }

  // 64: СТИЧ (Сине-голубой мех, большие чёрные глаза-капли, огромный синий нос)
  if (shape == EYE_TOON_STITCH) {
    display.fillScreen(C_BLUE);
    display.fillCircle(lx, ly - 8, 46, C_CYAN);
    display.fillCircle(rx, ry - 8, 46, C_CYAN);
    display.fillCircle(lx, ly - 8, 34, C_BG);
    display.fillCircle(rx, ry - 8, 34, C_BG);
    display.fillCircle(lx - 10 + px / 2, ly - 18 + py / 2, 10, C_WHITE);
    display.fillCircle(rx - 10 + px / 2, ry - 18 + py / 2, 10, C_WHITE);
    display.fillRoundRect(92, 126, 56, 40, 18, 0x0015);
    display.fillEllipse(112, 138, 10, 5, C_CYAN);
    for (int w = -2; w <= 2; w++) {
      display.drawLine(64, 184 + w, 120, 202 + w, C_BG);
      display.drawLine(120, 202 + w, 176, 184 + w, C_BG);
    }
    return true;
  }

  // 65: СОНИК (Синий фон, сросшаяся белая маска глаз, изумрудная радужка, ухмылка)
  if (shape == EYE_TOON_SONIC) {
    display.fillScreen(C_BLUE);
    display.fillRoundRect(20, 54, 96, 86, 36, C_WHITE);
    display.fillRoundRect(124, 54, 96, 86, 36, C_WHITE);
    display.fillRect(96, 78, 48, 54, C_WHITE);
    display.fillTriangle(86, 50, 154, 50, 120, 82, C_BLUE);
    display.fillRoundRect(74 + px / 2, 74 + py / 2, 26, 48, 12, C_GREEN);
    display.fillRoundRect(140 + px / 2, 74 + py / 2, 26, 48, 12, C_GREEN);
    display.fillRoundRect(80 + px / 2, 82 + py / 2, 14, 32, 7, C_BG);
    display.fillRoundRect(146 + px / 2, 82 + py / 2, 14, 32, 7, C_BG);
    display.fillCircle(78 + px / 2, 88 + py / 2, 4, C_WHITE);
    display.fillCircle(144 + px / 2, 88 + py / 2, 4, C_WHITE);
    display.fillRoundRect(34, 142, 172, 78, 36, 0xFDB6);
    display.fillEllipse(120, 146, 16, 10, C_BG);
    for (int w = -2; w <= 2; w++) {
      display.drawLine(76, 178 + w, 136, 182 + w, C_BG);
      display.drawLine(136, 182 + w, 166, 168 + w, C_BG);
    }
    return true;
  }

  // 66: ЧЕЛОВЕК-ПАУК (Ярко-красная маска, паутина и огромные белые линзы)
  if (shape == EYE_TOON_SPIDERMAN) {
    display.fillScreen(C_RED);
    display.drawLine(120, 0, 120, 240, C_BG);
    display.drawLine(0, 120, 240, 120, C_BG);
    display.drawLine(0, 0, 240, 240, C_BG);
    display.drawLine(240, 0, 0, 240, C_BG);
    display.drawCircle(120, 120, 56, C_BG);
    display.drawCircle(120, 120, 104, C_BG);
    int squint = (int)(sin(t / 350.0f) * 6.0f);
    display.fillTriangle(16, 86 + squint, 106, 114, 54, 168, C_BG);
    display.fillTriangle(224, 86 + squint, 134, 114, 186, 168, C_BG);
    display.fillTriangle(26, 95 + squint, 96, 118, 56, 156, C_WHITE);
    display.fillTriangle(214, 95 + squint, 144, 118, 184, 156, C_WHITE);
    return true;
  }

  // 67: БЕНДЕР (Серый металлический экран, жёлтый визор и рот-решётка)
  if (shape == EYE_TOON_BENDER) {
    display.fillScreen(C_LIGHT);
    display.fillRoundRect(16, 44, 208, 86, 36, C_BG);
    display.drawRoundRect(12, 40, 216, 94, 40, C_GRAY);
    display.fillCircle(lx, 87, 34, C_YELLOW);
    display.fillCircle(rx, 87, 34, C_YELLOW);
    display.fillRect(lx - 8 + px, 79 + py, 16, 16, C_BG);
    display.fillRect(rx - 8 + px, 79 + py, 16, 16, C_BG);
    display.fillRoundRect(34, 154, 172, 56, 22, C_WHITE);
    display.drawRoundRect(34, 154, 172, 56, 22, C_BG);
    display.fillRect(34, 180, 172, 4, C_BG);
    for (int x = 68; x <= 172; x += 34) display.fillRect(x, 154, 4, 56, C_BG);
    return true;
  }

  // 68: КОТ САЙМОНА (Гигантские белые глаза с точками-зрачками, розовый нос)
  if (shape == EYE_TOON_SIMONSCAT) {
    display.fillCircle(lx, ly - 10, 48, C_WHITE);
    display.fillCircle(rx, ry - 10, 48, C_WHITE);
    display.fillCircle(lx + px, ly - 10 + py, 8, C_BG);
    display.fillCircle(rx + px, ry - 10 + py, 8, C_BG);
    drawCatMuzzle(120, 176, C_WHITE, true);
    return true;
  }

  // 69: ТОТОРО (Серый пушистый лесной дух, белые глаза, серый нос, широкая улыбка)
  if (shape == EYE_TOON_TOTORO) {
    display.fillScreen(C_GRAY);
    display.fillCircle(lx, ly - 16, 32, C_WHITE);
    display.fillCircle(rx, ry - 16, 32, C_WHITE);
    display.fillCircle(lx + px, ly - 16 + py, 12, C_BG);
    display.fillCircle(rx + px, ry - 16 + py, 12, C_BG);
    display.fillCircle(lx - 4 + px, ly - 20 + py, 4, C_WHITE);
    display.fillCircle(rx - 4 + px, ry - 20 + py, 4, C_WHITE);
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
    display.fillRoundRect(lx - 42, ly - 52, 84, 96, 38, C_PURPLE);
    display.fillRoundRect(rx - 42, ry - 52, 84, 96, 38, C_PURPLE);
    display.fillRoundRect(lx - 34, ly - 40, 68, 76, 30, C_CYAN);
    display.fillRoundRect(rx - 34, ry - 40, 68, 76, 30, C_CYAN);
    display.fillCircle(lx + px, ly + py, 20, C_BG);
    display.fillCircle(rx + px, ry + py, 20, C_BG);
    drawStarShape(lx - 14 + px, ly - 16 + py, 13, C_WHITE);
    drawStarShape(rx - 14 + px, ry - 16 + py, 13, C_WHITE);
    display.fillCircle(lx + 14 + px, ly + 14 + py, 7, C_WHITE);
    display.fillCircle(rx + 14 + px, ry + 14 + py, 7, C_WHITE);
    drawEyelashes(lx, ly - 6, 42, 44, true, 0xF8B2);
    drawEyelashes(rx, ry - 6, 42, 44, false, 0xF8B2);
    drawAnimeMuzzleAndBlush(C_PINK, 0xF8B2, true);
    return true;
  }

  // 71: НЕКО-ТЯН (Розовые кошачьи ушки сверху, золотисто-розовые аниме-глаза)
  if (shape == EYE_ANI_NEKO) {
    display.fillTriangle(18, 54, 42, 6, 78, 46, C_PINK);
    display.fillTriangle(28, 48, 44, 18, 66, 44, C_YELLOW);
    display.fillTriangle(222, 54, 198, 6, 162, 46, C_PINK);
    display.fillTriangle(212, 48, 196, 18, 174, 44, C_YELLOW);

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
    display.fillRoundRect(lx - 42, ly - 26, 84, 56, 20, C_PINK);
    display.fillRoundRect(rx - 42, ry - 26, 84, 56, 20, C_PINK);
    display.fillCircle(lx + px, ly + py, 18, C_PURPLE);
    display.fillCircle(rx + px, ry + py, 18, C_PURPLE);
    display.fillCircle(lx - 7 + px, ly - 7 + py, 7, C_WHITE);
    display.fillCircle(rx - 7 + px, ry - 7 + py, 7, C_WHITE);
    for (int b = 0; b < 5; b++) {
      display.drawLine(lx - 38, ly - 44 + b, lx + 38, ly - 28 + b, C_YELLOW);
      display.drawLine(rx - 38, ry - 28 + b, rx + 38, ry - 44 + b, C_YELLOW);
    }
    drawAnimeMuzzleAndBlush(C_RED, C_YELLOW, false);
    return true;
  }

  // 73: СЕЙЛОР-ЛУНА (Золотой полумесяц на лбу, сапфировые глаза со звёздами)
  if (shape == EYE_ANI_SAILOR) {
    display.fillCircle(120, 28, 16, C_YELLOW);
    display.fillCircle(120, 22, 13, C_BG);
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
    int p = (int)(sin(t / 190.0f) * 4.0f);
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
    int bubR = 12 + abs((int)(sin(t / 450.0f) * 8.0f));
    display.drawCircle(152, 178, bubR, C_CYAN);
    display.fillCircle(148, 174, 3, C_WHITE);
    drawAnimeMuzzleAndBlush(C_PINK, 0xF8B2, false);
    return true;
  }

  // 76: КУДЕРЕ (Ледяная принцесса: бирюзовые глаза с кристальными бликами)
  if (shape == EYE_ANI_KUUDERE) {
    display.fillRoundRect(lx - 42, ly - 44, 84, 88, 34, C_CYAN);
    display.fillRoundRect(rx - 42, ry - 44, 84, 88, 34, C_CYAN);
    display.fillCircle(lx + px, ly + py, 24, C_BLUE);
    display.fillCircle(rx + px, ry + py, 24, C_BLUE);
    display.fillCircle(lx - 11 + px, ly - 12 + py, 10, C_WHITE);
    display.fillCircle(rx - 11 + px, ry - 12 + py, 10, C_WHITE);
    display.fillCircle(lx + 11 + px, ly + 11 + py, 5, C_WHITE);
    display.fillCircle(rx + 11 + px, ry + 11 + py, 5, C_WHITE);
    display.drawFastHLine(104, 184, 32, C_CYAN);
    display.drawFastHLine(104, 185, 32, C_CYAN);
    return true;
  }

  // 77: ВЛЮБЛЁННАЯ (ДОКИ-ДОКИ — пульсирующие алые сердца в глазах)
  if (shape == EYE_ANI_DOKIDOKI) {
    int hr = 42 + (int)(sin(t / 210.0f) * 5.0f);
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
    drawStarShape(34, 34, 18, C_YELLOW);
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
// НАЧАЛО БЛОКА 10.2Б (ЧАСТЬ 1) ИЗ 25: МОРДОЧКИ СОВЁНКА (80..89) [240x240]
// =========================================================================
void drawOwlBaseFace(uint16_t featherCol, uint16_t browCol) {
  display.fillTriangle(16, 56, 36, 12, 74, 46, featherCol);
  display.fillTriangle(224, 56, 204, 12, 166, 46, featherCol);
  display.fillTriangle(54, 48, 118, 66, 78, 36, browCol);
  display.fillTriangle(186, 48, 122, 66, 162, 36, browCol);
  display.fillTriangle(108, 154, 132, 154, 120, 176, C_ORANGE);
  display.fillTriangle(112, 154, 128, 154, 120, 166, C_YELLOW);
  display.drawLine(92, 196, 102, 204, featherCol);
  display.drawLine(102, 204, 112, 196, featherCol);
  display.drawLine(128, 196, 138, 204, featherCol);
  display.drawLine(138, 204, 148, 196, featherCol);
}

bool drawSpecialEyesPairPart7_NinjaSpace(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 8: СОВЁНОК (80..89) =================
  if (shape >= 80 && shape <= 89) {
    int ey = ly - 8;
    if (shape == EYE_OWL_CURIOUS) {
      drawOwlBaseFace(C_ORANGE, C_YELLOW);
      drawDetailedEye(lx, ey, 44, 30, 16, px, py, C_YELLOW, C_ORANGE);
      drawDetailedEye(rx, ey, 44, 30, 16, px, py, C_YELLOW, C_ORANGE);
    } else if (shape == EYE_OWL_SURPRISED) {
      int p = (int)(sinf(t / 200.0f) * 2.0f);
      drawOwlBaseFace(C_CYAN, C_WHITE);
      drawDetailedEye(lx, ey, 46 + p, 24, 11, px, py, C_WHITE, C_CYAN);
      drawDetailedEye(rx, ey, 46 + p, 24, 11, px, py, C_WHITE, C_CYAN);
      display.fillCircle(120, 174, 7, C_RED);
    } else if (shape == EYE_OWL_HAPPY) {
      int bounce = (int)(sinf(t / 220.0f) * 3.0f);
      drawOwlBaseFace(C_YELLOW, C_ORANGE);
      for (int w = -4; w <= 4; w++) {
        display.drawCircle(lx, ey + 14 + w + bounce, 38, C_YELLOW);
        display.drawCircle(rx, ey + 14 + w + bounce, 38, C_YELLOW);
      }
      display.fillRect(0, ey + 16 + bounce, 240, 56, C_BG);
      display.fillEllipse(34, 152 + bounce, 16, 8, C_PINK);
      display.fillEllipse(206, 152 + bounce, 16, 8, C_PINK);
    } else if (shape == EYE_OWL_WINK) {
      drawOwlBaseFace(C_CYAN, C_YELLOW);
      drawDetailedEye(lx, ey, 44, 28, 15, px, py, C_WHITE, C_CYAN);
      display.fillTriangle(rx - 38, ey - 20, rx + 36, ey, rx - 38, ey + 20, C_YELLOW);
      display.fillTriangle(rx - 38, ey - 10, rx + 16, ey, rx - 38, ey + 10, C_BG);
    } else if (shape == EYE_OWL_SLEEPY) {
      drawOwlBaseFace(C_PURPLE, C_LIGHT);
      drawDetailedEye(lx, ey, 42, 24, 12, 0, 6, C_LIGHT, C_PURPLE);
      drawDetailedEye(rx, ey, 42, 24, 12, 0, 6, C_LIGHT, C_PURPLE);
      display.fillRect(lx - 46, ey - 46, 92, 42, C_BG);
      display.fillRect(rx - 46, ey - 46, 92, 42, C_BG);
      display.fillRoundRect(lx - 42, ey - 6, 84, 7, 3, C_PURPLE);
      display.fillRoundRect(rx - 42, ey - 6, 84, 7, 3, C_PURPLE);
      display.drawBitmap(196, 36 - ((t / 350) % 10), bmp_zzz, 16, 16, C_CYAN);
    } else if (shape == EYE_OWL_PROFESSOR) {
      drawOwlBaseFace(C_EYE_GOLD, C_WHITE);
      drawDetailedEye(lx, ey, 36, 22, 11, px, py, C_WHITE, C_BLUE);
      drawDetailedEye(rx, ey, 36, 22, 11, px, py, C_WHITE, C_BLUE);
      for (int r = 39; r <= 42; r++) {
        display.drawCircle(lx, ey, r, C_YELLOW);
        display.drawCircle(rx, ey, r, C_YELLOW);
      }
      display.fillRect(96, ey - 3, 48, 6, C_YELLOW);
    } else if (shape == EYE_OWL_LOVE) {
      int hr = 24 + (int)(sinf(t / 210.0f) * 3.0f);
      drawOwlBaseFace(C_PINK, C_RED);
      display.fillCircle(lx, ey, 44, C_WHITE);
      display.fillCircle(rx, ey, 44, C_WHITE);
      drawHeartShape(lx, ey - 2, hr, C_RED);
      drawHeartShape(rx, ey - 2, hr, C_RED);
      display.fillCircle(lx - 8, ey - 8, 5, C_WHITE);
      display.fillCircle(rx - 8, ey - 8, 5, C_WHITE);
    } else if (shape == EYE_OWL_SLY) {
      int scan = (int)(sinf(t / 550.0f) * 14.0f);
      drawOwlBaseFace(C_ORANGE, C_RED);
      display.fillRoundRect(lx - 42, ey - 20, 84, 42, 18, C_YELLOW);
      display.fillRoundRect(rx - 42, ey - 20, 84, 42, 18, C_YELLOW);
      display.fillCircle(lx + scan, ey + 2, 14, C_BG);
      display.fillCircle(rx + scan, ey + 2, 14, C_BG);
      display.fillCircle(lx + scan - 5, ey - 3, 5, C_WHITE);
      display.fillCircle(rx + scan - 5, ey - 3, 5, C_WHITE);
    } else if (shape == EYE_OWL_STARRY) {
      int sp = (int)(sinf(t / 200.0f) * 3.0f);
      drawOwlBaseFace(C_CYAN, C_YELLOW);
      display.fillCircle(lx, ey, 44, C_WHITE);
      display.fillCircle(rx, ey, 44, C_WHITE);
      display.fillCircle(lx, ey, 30, C_BLUE);
      display.fillCircle(rx, ey, 30, C_BLUE);
      drawStarShape(lx, ey, 19 + sp, C_YELLOW);
      drawStarShape(rx, ey, 19 + sp, C_YELLOW);
      display.fillCircle(lx - 10, ey - 10, 5, C_WHITE);
      display.fillCircle(rx - 10, ey - 10, 5, C_WHITE);
    } else {
      drawOwlBaseFace(C_GREEN, C_CYAN);
      drawDetailedEye(lx, ey, 44, 30, 16, px, py, C_YELLOW, C_GREEN);
      drawDetailedEye(rx, ey, 44, 30, 16, px, py, C_YELLOW, C_GREEN);
      int fx = 120 + (int)(sinf(t / 350.0f) * 85.0f);
      int fy = 185 + (int)(cosf(t / 250.0f) * 18.0f);
      display.fillCircle(fx, fy, 4, C_YELLOW);
      display.drawCircle(fx, fy, 7, C_GREEN);
    }
    return true;
  }

  // ================= 9: КОСМИК (90..99) =================
  if (shape >= 90 && shape <= 99) {
    display.drawRoundRect(8, 22, 224, 196, 44, C_CYAN);
    display.drawRoundRect(11, 25, 218, 190, 41, C_BLUE);
    display.fillRect(118, 4, 4, 18, C_LIGHT);
    display.fillCircle(120, 4, 5, ((t / 280) % 2 == 0) ? C_RED : C_YELLOW);

    int ey = ly - 8;
    if (shape == EYE_SPC_HELMET) {
      drawDetailedEye(lx, ey, 42, 28, 14, px, py, C_WHITE, C_CYAN);
      drawDetailedEye(rx, ey, 42, 28, 14, px, py, C_WHITE, C_CYAN);
      display.drawCircle(120, 174, 18, C_CYAN);
      display.fillRect(98, 154, 44, 20, C_BG);
    } else if (shape == EYE_SPC_ALIEN) {
      display.fillRoundRect(lx - 38, ey - 42, 76, 84, 36, C_GREEN);
      display.fillRoundRect(rx - 38, ey - 42, 76, 84, 36, C_GREEN);
      display.fillCircle(lx + px, ey + py, 24, C_BG);
      display.fillCircle(rx + px, ey + py, 24, C_BG);
      display.fillCircle(lx - 9 + px, ey - 10 + py, 8, C_WHITE);
      display.fillCircle(rx - 9 + px, ey - 10 + py, 8, C_WHITE);
      display.fillCircle(lx + 8 + px, ey + 8 + py, 4, C_CYAN);
      display.fillCircle(rx + 8 + px, ey + 8 + py, 4, C_CYAN);
      display.drawCircle(112, 184, 8, C_GREEN);
      display.drawCircle(128, 184, 8, C_GREEN);
      display.fillRect(100, 174, 40, 10, C_BG);
    } else if (shape == EYE_SPC_SATURN) {
      drawDetailedEye(lx, ey, 42, 28, 13, px, py, C_WHITE, C_BLUE);
      drawDetailedEye(rx, ey, 42, 28, 13, px, py, C_WHITE, C_BLUE);
      display.drawEllipse(lx + px, ey + py, 36, 9, C_YELLOW);
      display.drawEllipse(rx + px, ey + py, 36, 9, C_YELLOW);
      display.fillCircle(120, 186, 11, C_PINK);
      display.drawCircle(120, 186, 12, C_WHITE);
    } else if (shape == EYE_SPC_COSMOCAT) {
      display.fillRoundRect(lx - 38, ey - 44, 76, 86, 32, C_GREEN);
      display.fillRoundRect(rx - 38, ey - 44, 76, 86, 32, C_GREEN);
      display.fillRoundRect(lx - 10 + px, ey - 28 + py, 20, 56, 10, C_BG);
      display.fillRoundRect(rx - 10 + px, ey - 28 + py, 20, 56, 10, C_BG);
      display.fillCircle(lx - 12 + px, ey - 14 + py, 7, C_WHITE);
      display.fillCircle(rx - 12 + px, ey - 14 + py, 7, C_WHITE);
      drawCatMuzzle(120, 180, C_CYAN, true);
    } else if (shape == EYE_SPC_GALAXY) {
      int phase = (t / 110) % 10;
      display.fillCircle(lx, ey, 42, C_WHITE);
      display.fillCircle(rx, ey, 42, C_WHITE);
      for (int r = 38 - phase; r >= 14; r -= 8) {
        display.drawCircle(lx, ey, r, (r % 16 == 0) ? C_PINK : C_PURPLE);
        display.drawCircle(rx, ey, r, (r % 16 == 0) ? C_CYAN : C_PURPLE);
      }
      display.fillCircle(lx, ey, 13, C_BG);
      display.fillCircle(rx, ey, 13, C_BG);
      display.fillCircle(lx - 5, ey - 5, 5, C_WHITE);
      display.fillCircle(rx - 5, ey - 5, 5, C_WHITE);
      display.drawCircle(120, 176, 18, C_YELLOW);
      display.fillRect(98, 156, 44, 20, C_BG);
    } else if (shape == EYE_SPC_WINK) {
      drawDetailedEye(lx, ey, 42, 28, 14, px, py, C_WHITE, C_CYAN);
      for (int w = -4; w <= 4; w++) display.drawCircle(rx, ey + 10 + w, 34, C_YELLOW);
      display.fillRect(rx - 44, ey + 12, 88, 44, C_BG);
      display.drawCircle(120, 174, 18, C_YELLOW);
      display.fillRect(98, 154, 44, 20, C_BG);
    } else if (shape == EYE_SPC_STARGAZER) {
      drawDetailedEye(lx, ey, 42, 28, 14, 0, -14, C_WHITE, C_PURPLE);
      drawDetailedEye(rx, ey, 42, 28, 14, 0, -14, C_WHITE, C_PURPLE);
      drawStarShape(120, 42, 9, C_YELLOW);
      display.drawCircle(120, 176, 16, C_CYAN);
      display.fillRect(100, 158, 40, 18, C_BG);
    } else if (shape == EYE_SPC_SOLAR) {
      int pulse = (int)(sinf(t / 200.0f) * 2.0f);
      drawDetailedEye(lx, ey, 42 + pulse, 28, 14, px, py, C_YELLOW, C_ORANGE);
      drawDetailedEye(rx, ey, 42 + pulse, 28, 14, px, py, C_YELLOW, C_ORANGE);
      display.fillRoundRect(86, 174, 68, 22, 10, C_YELLOW);
      display.fillRect(86, 170, 68, 8, C_BG);
    } else if (shape == EYE_SPC_BLACKHOLE) {
      drawDetailedEye(lx, ey, 44, 34, 23, px, py, C_ORANGE, C_YELLOW);
      drawDetailedEye(rx, ey, 44, 34, 23, px, py, C_ORANGE, C_YELLOW);
      display.fillEllipse(120, 186, 12, 15, C_RED);
      display.drawEllipse(120, 186, 13, 16, C_YELLOW);
    } else {
      display.fillRoundRect(lx - 42, ey - 22, 84, 48, 18, C_WHITE);
      display.fillRoundRect(rx - 42, ey - 22, 84, 48, 18, C_WHITE);
      display.fillCircle(lx + px, ey + 2, 17, C_BLUE);
      display.fillCircle(rx + px, ey + 2, 17, C_BLUE);
      display.fillCircle(lx + px, ey + 2, 9, C_BG);
      display.fillCircle(rx + px, ey + 2, 9, C_BG);
      display.fillCircle(lx - 5 + px, ey - 4, 4, C_WHITE);
      display.fillCircle(rx - 5 + px, ey - 4, 4, C_WHITE);
      display.fillRect(lx - 42, ey - 32, 84, 6, C_YELLOW);
      display.fillRect(rx - 42, ey - 32, 84, 6, C_YELLOW);
      display.drawLine(90, 182, 126, 186, C_YELLOW);
      display.drawLine(126, 186, 152, 174, C_YELLOW);
    }
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 10.2Б ИЗ 25
// =========================================================================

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

  if (e.shape >= 0 && e.shape <= 99) {
    if (!isLeft) return;
    int lx = (int)leftEye.x;
    int ly = (int)leftEye.y;
    int rx = (int)rightEye.x;
    int ry = (int)rightEye.y;
    uint16_t col = leftEye.color;

    if (e.shape <= 16) drawSpecialEyesPairPart1(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 29) drawSpecialEyesPairPart2(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 49) drawSpecialEyesPairPart3(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 59) drawSpecialEyesPairPart4(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 69) drawSpecialEyesPairPart5_Cartoons(e.shape, lx, ly, rx, ry);
    else if (e.shape <= 79) drawSpecialEyesPairPart6_Anime(e.shape, lx, ly, rx, ry);
    else drawSpecialEyesPairPart7_NinjaSpace(e.shape, lx, ly, rx, ry);

    if (leftEye.blinkFactor > 0.72f && !(e.shape >= 60 && e.shape <= 69)) {
      display.fillRect(lx - 45, ly - 56, 90, 96, C_BG);
      display.fillRect(rx - 45, ry - 56, 90, 96, C_BG);
      display.fillRoundRect(lx - 42, ly - 5, 84, 10, 5, col);
      display.fillRoundRect(rx - 42, ry - 5, 84, 10, 5, col);
    }

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(6, 235);
    u8g2_for_adafruit_gfx.print(personalityNames[currentPersonality]);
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
// КОНЕЦ БЛОКА 10.3 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 11 ИЗ 25: ПОРТАЛ НАСТРОЙКИ WI-FI И ЭКРАН IP-АДРЕСА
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
  if (http.begin(client, checkUrl)) {
    int code = http.GET();
    http.end();
    client.stop();
    if (code == 204) return true;
  }
  return false;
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
  u8g2_for_adafruit_gfx.print("Удерж. 1с — офлайн");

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

  if (n > 0) {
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
  }

  if (silentBackground) {
    isOfflineMode = true;
    WiFi.mode(WIFI_OFF);
    return false;
  }

  startConfigPortal(max(0, n));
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

float rateUsdRub = 0.0f, prevUsdRub = 0.0f;
float rateEurRub = 0.0f, prevEurRub = 0.0f;
float rateCnyRub = 0.0f, prevCnyRub = 0.0f;
float cbrKeyRate = 14.00f, prevKeyRate = 14.00f;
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
  if (ESP.getMaxAllocHeap() < 20000) return "";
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
    http.addHeader("User-Agent", "KotBatonESP32/7.5");
    http.addHeader("Accept", "*/*");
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

      time_t now = time(nullptr);
      struct tm t;
      setenv("TZ", tzString.c_str(), 1); tzset();
      localtime_r(&now, &t);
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

void extractCbrPair(const String& json, const String& codeTag, float& valOut, float& prevOut) {
  int pos = json.indexOf(codeTag);
  if (pos < 0) return;
  int endPos = json.indexOf('}', pos);
  if (endPos < 0) endPos = min((int)json.length(), pos + 350);
  String sub = json.substring(pos, endPos);
  float v = extractJsonFloat(sub, "\"Value\"");
  float p = extractJsonFloat(sub, "\"Previous\"");
  if (v > 0.01f) valOut = v;
  if (p > 0.01f) prevOut = p;
}

void fetchCurrencyRates() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) return;
  String dot = ".", proto = "https"; proto += "://";

  String cbrPayload = fastHttpsGet(proto + "www" + dot + "cbr-xml-daily" + dot + "ru/daily_json" + dot + "js", 9000);
  if (cbrPayload.length() > 100) {
    extractCbrPair(cbrPayload, "\"USD\"", rateUsdRub, prevUsdRub);
    extractCbrPair(cbrPayload, "\"EUR\"", rateEurRub, prevEurRub);
    extractCbrPair(cbrPayload, "\"CNY\"", rateCnyRub, prevCnyRub);
  }

  String krHtml = fastHttpsGet(proto + "www" + dot + "cbr" + dot + "ru/hd_base/keyrate/", 9000);
  if (krHtml.length() > 200) {
    int tblIdx = krHtml.indexOf("class=\"data\"");
    if (tblIdx > 0) {
      int td1 = krHtml.indexOf("<td>", tblIdx);
      int td2 = (td1 > 0) ? krHtml.indexOf("<td>", td1 + 4) : -1;
      int td2End = (td2 > 0) ? krHtml.indexOf("</td>", td2 + 4) : -1;
      if (td2 > 0 && td2End > td2) {
        String rStr = krHtml.substring(td2 + 4, td2End);
        rStr.replace(",", ".");
        rStr.trim();
        float parsedRate = rStr.toFloat();
        if (parsedRate > 0.5f && parsedRate < 99.0f) {
          if (cbrKeyRate > 0.5f && fabs(parsedRate - cbrKeyRate) > 0.001f) prevKeyRate = cbrKeyRate;
          cbrKeyRate = parsedRate;
        }
      }
    }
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
      if (JSON.typeof_(resp["choices"]) == "array" && resp["choices"].length() > 0) {
        String result = "";
        if (JSON.typeof_(resp["choices"][0]["message"]["content"]) == "string") {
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
      lastAiError = (code < 0) ? ("Ошибка сети (" + String(code) + ")") : parseApiErrorMessage(payload, code);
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
  String reply = askAiAssistant(prompt, 12000, true, 180, false);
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
// НАЧАЛО БЛОКА 15 ИЗ 25: ЭКРАН 1 (ЧАСЫ И МИРОВОЕ ВРЕМЯ) И ЭКРАН 8 (КАЛЕНДАРЬ)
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

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    String shortCity = cityName;
    if (shortCity.length() > 14) shortCity = shortCity.substring(0, 14);
    u8g2_for_adafruit_gfx.setCursor(12, 196);
    u8g2_for_adafruit_gfx.print(shortCity);

    char secBuf[16];
    snprintf(secBuf, sizeof(secBuf), "%02d с", t.tm_sec);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(182, 196);
    u8g2_for_adafruit_gfx.print(secBuf);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(22, 226);
    u8g2_for_adafruit_gfx.print("1 тап — мир. время");
  } else {
    // Чистое математическое вычисление без сети и без переключения setenv("TZ")
    struct tm utc;
    gmtime_r(&now, &utc);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(45, 28);
    u8g2_for_adafruit_gfx.print("МИРОВОЕ ВРЕМЯ");

    int mskH = (utc.tm_hour + 3) % 24;
    display.fillRoundRect(10, 42, 220, 76, 12, C_DARK_CARD);
    display.drawRoundRect(10, 42, 220, 76, 12, C_CYAN);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(22, 66);
    u8g2_for_adafruit_gfx.print("МОСКВА (UTC+3)");
    char mskBuf[16];
    snprintf(mskBuf, sizeof(mskBuf), "%02d:%02d:%02d", mskH, utc.tm_min, utc.tm_sec);
    display.setFont(&FreeSansBold12pt7b);
    display.setTextColor(C_WHITE);
    display.setCursor(22, 104);
    display.print(mskBuf);
    display.setFont(NULL);

    int tyoH = (utc.tm_hour + 9) % 24;
    display.fillRoundRect(10, 128, 220, 76, 12, C_DARK_CARD);
    display.drawRoundRect(10, 128, 220, 76, 12, C_PINK);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
    u8g2_for_adafruit_gfx.setCursor(22, 152);
    u8g2_for_adafruit_gfx.print("ТОКИО (UTC+9)");
    char tyoBuf[16];
    snprintf(tyoBuf, sizeof(tyoBuf), "%02d:%02d:%02d", tyoH, utc.tm_min, utc.tm_sec);
    display.setFont(&FreeSansBold12pt7b);
    display.setTextColor(C_WHITE);
    display.setCursor(22, 190);
    display.print(tyoBuf);
    display.setFont(NULL);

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

void saveTamagotchiCat() {
  static unsigned long lastCatSave = 0;
  static int sFood = -1, sMood = -1, sEner = -1, sXp = -1;
  if (catFood == sFood && catMood == sMood && catEnergy == sEner && catXp == sXp) return;
  if (millis() - lastCatSave < 15000UL) return;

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
  saveTamagotchiCat();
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
  saveTamagotchiCat();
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
  saveTamagotchiCat();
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
  saveTamagotchiCat();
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
// НАЧАЛО БЛОКА 19 ИЗ 25: ЭКРАН 10 (КУРСЫ ВАЛЮТ ЦБ РФ + СТАВКА) И ЭКРАН 11 (ЛУНА)
// =========================================================================
bool pendingRatesUpdate = false;

void drawTrendArrow(int cx, int cy, float curVal, float prevVal) {
  if (curVal <= 0.01f || prevVal <= 0.01f || fabs(curVal - prevVal) < 0.005f) {
    display.fillRect(cx - 4, cy - 1, 9, 3, C_LIGHT);
  } else if (curVal > prevVal) {
    display.fillTriangle(cx, cy - 5, cx - 5, cy + 4, cx + 5, cy + 4, C_GREEN);
  } else {
    display.fillTriangle(cx, cy + 5, cx - 5, cy - 4, cx + 5, cy - 4, C_RED);
  }
}

void drawCurrencyPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 4, 224, 30, 8, C_DARK_CARD);
  display.drawRoundRect(8, 4, 224, 30, 8, C_GREEN);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(52, 26);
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

  struct RateItem { const char* code; const char* sym; float val; float prev; uint16_t col; bool isPct; };
  RateItem items[4] = {
    { "USD", "$", rateUsdRub, prevUsdRub, C_GREEN,  false },
    { "EUR", "€", rateEurRub, prevEurRub, C_CYAN,   false },
    { "CNY", "¥", rateCnyRub, prevCnyRub, C_YELLOW, false },
    { "Ставка", "", cbrKeyRate, prevKeyRate, C_ORANGE, true }
  };

  for (int i = 0; i < 4; i++) {
    int y = 39 + i * 44;
    display.fillRoundRect(8, y, 224, 39, 8, C_DARK_CARD);
    display.drawRoundRect(8, y, 224, 39, 8, items[i].col);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(items[i].col);
    u8g2_for_adafruit_gfx.setCursor(16, y + 26);
    if (items[i].isPct) u8g2_for_adafruit_gfx.print("Ставка ЦБ");
    else                u8g2_for_adafruit_gfx.print(String(items[i].sym) + " " + String(items[i].code));

    if (items[i].val > 0.01f) {
      drawTrendArrow(116, y + 19, items[i].val, items[i].prev);

      String numStr = String(items[i].val, 2);
      display.setFont(&FreeSansBold12pt7b);
      display.setTextColor(C_WHITE);
      int16_t x1, y1; uint16_t w, h;
      display.getTextBounds(numStr.c_str(), 0, 0, &x1, &y1, &w, &h);
      display.setCursor(206 - (int)w, y + 27);
      display.print(numStr);
      display.setFont(NULL);

      u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(items[i].col);
      u8g2_for_adafruit_gfx.setCursor(211, y + 26);
      u8g2_for_adafruit_gfx.print(items[i].isPct ? "%" : "₽");
    } else {
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
      u8g2_for_adafruit_gfx.setCursor(114, y + 25);
      u8g2_for_adafruit_gfx.print("1т: загрузить");
    }
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(28, 232);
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

  time_t now = time(nullptr);
  struct tm t;
  int y = 2026, m = 12, d = 22;
  if (now >= 1600000000) {
    setenv("TZ", tzString.c_str(), 1); tzset();
    localtime_r(&now, &t);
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
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  int sw = u8g2_for_adafruit_gfx.getUTF8Width(stats);
  u8g2_for_adafruit_gfx.setCursor((240 - sw) / 2, 216);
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

/// =========================================================================
// НАЧАЛО БЛОКА 20.2 (ЧАСТЬ 1) ИЗ 25: СОБЫТИЯ (ИЮЛЬ — ДЕКАБРЬ)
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

void drawWrappedUtf8Centered(String text, int centerX, int startY, int maxWidth, int lineHeight, int maxLines) {
  String line = "";
  String word = "";
  int lineIdx = 0;

  for (unsigned int i = 0; i <= text.length(); i++) {
    char c = (i < text.length()) ? text.charAt(i) : ' ';
    if (c == ' ' || c == '\n' || i == text.length()) {
      String testLine = line.length() > 0 ? (line + " " + word) : word;
      if (u8g2_for_adafruit_gfx.getUTF8Width(testLine.c_str()) > maxWidth && line.length() > 0) {
        if (lineIdx < maxLines) {
          int lw = u8g2_for_adafruit_gfx.getUTF8Width(line.c_str());
          u8g2_for_adafruit_gfx.setCursor(centerX - lw / 2, startY + lineIdx * lineHeight);
          u8g2_for_adafruit_gfx.print(line);
          lineIdx++;
        }
        line = word;
      } else {
        line = testLine;
      }
      word = "";
      if (c == '\n' && line.length() > 0 && lineIdx < maxLines) {
        int lw = u8g2_for_adafruit_gfx.getUTF8Width(line.c_str());
        u8g2_for_adafruit_gfx.setCursor(centerX - lw / 2, startY + lineIdx * lineHeight);
        u8g2_for_adafruit_gfx.print(line);
        lineIdx++;
        line = "";
      }
    } else {
      word += c;
    }
  }
  if (line.length() > 0 && lineIdx < maxLines) {
    int lw = u8g2_for_adafruit_gfx.getUTF8Width(line.c_str());
    u8g2_for_adafruit_gfx.setCursor(centerX - lw / 2, startY + lineIdx * lineHeight);
    u8g2_for_adafruit_gfx.print(line);
  }
}

void drawTodayInfoPage() {
  display.fillScreen(C_BG);
  time_t now = time(nullptr);
  struct tm t;
  int d = 22, m = 12;
  if (now >= 1600000000) {
    setenv("TZ", tzString.c_str(), 1); tzset();
    localtime_r(&now, &t);
    d = t.tm_mday; m = t.tm_mon + 1;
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
  snprintf(headBuf, sizeof(headBuf), "%d %s • %s", d, monGen[m - 1], evType);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  int hw = u8g2_for_adafruit_gfx.getUTF8Width(headBuf);
  u8g2_for_adafruit_gfx.setCursor((240 - hw) / 2, 76);
  u8g2_for_adafruit_gfx.print(headBuf);

  display.drawFastHLine(24, 84, 192, C_GRAY);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  int lines = countWrappedLines(String(evTitle), 200);
  int blockH = lines * 26;
  int startY = 88 + max(16, (132 - blockH) / 2 + 16);
  drawWrappedUtf8Centered(String(evTitle), 120, startY, 200, 26, 4);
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
  int y = 2026, m = 12, d = 15, curMin = 720, tzMin = 300;
  if (now >= 1600000000) {
    struct tm utc;
    gmtime_r(&now, &utc);
    setenv("TZ", tzString.c_str(), 1); tzset();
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
  u8g2_for_adafruit_gfx.print("СИСТЕМА V7.5");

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
// НАЧАЛО БЛОКА 21.5А ИЗ 25: ЭКРАН 7 — БИОРИТМЫ ДНЯ (240x240)
// =========================================================================
int birthYear = 0;
int birthMonth = 0;
int birthDay = 0;
int bioSubPage = 0; // 0 = шкалы «Сегодня», 1 = график на 7 дней

void saveBirthSettings() {
  prefs.begin("kotbaton", false);
  prefs.putInt("b_year", birthYear);
  prefs.putInt("b_month", birthMonth);
  prefs.putInt("b_day", birthDay);
  prefs.end();
}

long calcJulianDayNum(int y, int m, int d) {
  if (m <= 2) { y -= 1; m += 12; }
  int a = y / 100;
  int b = 2 - a + (a / 4);
  return (long)(365.25 * (y + 4716)) + (long)(30.6001 * (m + 1)) + d + b - 1524;
}

void drawBiorhythmsPage() {
  static bool birthLoaded = false;
  if (!birthLoaded) {
    prefs.begin("kotbaton", true);
    birthYear  = prefs.getInt("b_year", 0);
    birthMonth = prefs.getInt("b_month", 0);
    birthDay   = prefs.getInt("b_day", 0);
    prefs.end();
    birthLoaded = true;
  }

  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  display.drawRoundRect(8, 6, 224, 32, 8, C_PINK);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(54, 29);
  u8g2_for_adafruit_gfx.print("БИОРИТМЫ ДНЯ");

  if (birthYear < 1900 || birthMonth < 1 || birthDay < 1) {
    display.fillRoundRect(10, 48, 220, 174, 12, C_DARK_CARD);
    display.drawRoundRect(10, 48, 220, 174, 12, C_CYAN);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(46, 82);
    u8g2_for_adafruit_gfx.print("Дата не задана!");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(22, 118);
    u8g2_for_adafruit_gfx.print("Укажите дату рождения");
    u8g2_for_adafruit_gfx.setCursor(22, 142);
    u8g2_for_adafruit_gfx.print("в веб-пульте в разделе");
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(22, 168);
    u8g2_for_adafruit_gfx.print("«Биоритмы (Дата)»");
    return;
  }

  time_t now = time(nullptr);
  struct tm t;
  int cy = 2026, cm = 12, cd = 22;
  if (now >= 1600000000) {
    setenv("TZ", tzString.c_str(), 1); tzset();
    localtime_r(&now, &t);
    cy = t.tm_year + 1900; cm = t.tm_mon + 1; cd = t.tm_mday;
  }

  long daysAlive = calcJulianDayNum(cy, cm, cd) - calcJulianDayNum(birthYear, birthMonth, birthDay);
  if (daysAlive < 0) daysAlive = 0;

  double phys = sin(2.0 * PI * (double)daysAlive / 23.0);
  double emot = sin(2.0 * PI * (double)daysAlive / 28.0);
  double intl = sin(2.0 * PI * (double)daysAlive / 33.0);

  int pPct = (int)round((phys + 1.0) * 50.0);
  int ePct = (int)round((emot + 1.0) * 50.0);
  int iPct = (int)round((intl + 1.0) * 50.0);
  int avgPct = (pPct + ePct + iPct) / 3;

  if (bioSubPage == 0) {
    struct BioBar { const char* name; int pct; uint16_t col; };
    BioBar bars[3] = {
      { "Физический (23д)", pPct, C_GREEN },
      { "Эмоционал. (28д)", ePct, C_PINK },
      { "Интеллект  (33д)", iPct, C_CYAN }
    };

    for (int i = 0; i < 3; i++) {
      int y = 44 + i * 46;
      display.fillRoundRect(10, y, 220, 41, 8, C_DARK_CARD);
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(bars[i].col);
      u8g2_for_adafruit_gfx.setCursor(16, y + 18);
      u8g2_for_adafruit_gfx.print(bars[i].name);

      char pctStr[8];
      snprintf(pctStr, sizeof(pctStr), "%d%%", bars[i].pct);
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(184, y + 18);
      u8g2_for_adafruit_gfx.print(pctStr);

      display.drawRoundRect(16, y + 24, 208, 10, 4, C_GRAY);
      int fillW = (bars[i].pct * 204) / 100;
      if (fillW > 3) display.fillRoundRect(18, y + 26, fillW, 6, 3, bars[i].col);
    }

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    char sumBuf[36];
    snprintf(sumBuf, sizeof(sumBuf), "Тонус: %d%% • Дней: %ld", avgPct, daysAlive);
    u8g2_for_adafruit_gfx.setCursor(16, 204);
    u8g2_for_adafruit_gfx.print(sumBuf);

    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(22, 228);
    u8g2_for_adafruit_gfx.print("1 тап — график на 7 дней");
  } else {
    display.fillRoundRect(10, 44, 220, 160, 10, C_DARK_CARD);
    display.drawRoundRect(10, 44, 220, 160, 10, C_BLUE);

    int midY = 122;
    display.drawFastHLine(18, midY, 204, C_GRAY);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    for (int dOff = 0; dOff <= 6; dOff++) {
      int gx = 24 + dOff * 31;
      display.drawFastVLine(gx, 52, 130, 0x2104);
      u8g2_for_adafruit_gfx.setForegroundColor(dOff == 0 ? C_YELLOW : C_LIGHT);
      char dLbl[8];
      if (dOff == 0) snprintf(dLbl, sizeof(dLbl), "Сег");
      else snprintf(dLbl, sizeof(dLbl), "+%d", dOff);
      u8g2_for_adafruit_gfx.setCursor(gx - 10, 198);
      u8g2_for_adafruit_gfx.print(dLbl);
    }

    const double periods[3] = { 23.0, 28.0, 33.0 };
    const uint16_t cols[3]   = { C_GREEN, C_PINK, C_CYAN };
    for (int c = 0; c < 3; c++) {
      int prevX = -1, prevY = -1;
      for (int step = 0; step <= 24; step++) {
        double dShift = (step * 6.0) / 24.0;
        double val = sin(2.0 * PI * ((double)daysAlive + dShift) / periods[c]);
        int px = 24 + (step * 186) / 24;
        int py = midY - (int)round(val * 58.0);
        if (prevX >= 0) {
          display.drawLine(prevX, prevY, px, py, cols[c]);
          display.drawLine(prevX, prevY + 1, px, py + 1, cols[c]);
        }
        prevX = px; prevY = py;
      }
    }

    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(22, 228);
    u8g2_for_adafruit_gfx.print("1 тап — шкалы «Сегодня»");
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 21.5А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 21.5Б ИЗ 25: ЭКРАН 6 — ОРАКУЛ КОТА (ТАРО, РУНЫ, И-ЦЗИН 240x240)
// =========================================================================
int oracleMode = 0;      // 0 = Таро (22), 1 = Руны Одина (24), 2 = И-Цзин (64)
int oracleCardIdx = -1;  // -1 = ожидание броска
bool oracleSpinning = false;
unsigned long oracleSpinStart = 0;
unsigned long oracleTextStart = 0;

const char* const tarotNames[22] PROGMEM = {
  "0. Шут", "I. Маг", "II. Жрица", "III. Императрица", "IV. Император",
  "V. Иерофант", "VI. Влюблённые", "VII. Колесница", "VIII. Сила", "IX. Отшельник",
  "X. Колесо Фортуны", "XI. Справедливость", "XII. Повешенный", "XIII. Смерть", "XIV. Умеренность",
  "XV. Дьявол", "XVI. Башня", "XVII. Звезда", "XVIII. Луна", "XIX. Солнце",
  "XX. Суд", "XXI. Мир"
};

const char* const tarotMeanings[22] PROGMEM = {
  "Новый смелый шаг! Доверься интуиции и не бойся начать с чистого листа.",
  "Все инструменты в твоих руках. Прояви инициативу и воплоти идею в жизнь!",
  "Прислушайся к внутреннему голосу и тайным знакам. Ответ уже внутри тебя.",
  "Время расцвета, уюта и творческого вдохновения. Позаботься о себе и близких.",
  "Порядок, твёрдость и чёткий план принесут сегодня надёжный результат.",
  "Обратись к проверенному опыту и мудрому совету — традиции помогут.",
  "Важный выбор сердца. Выбирай то, к чему искренне лежит душа!",
  "Уверенный рывок вперёд! Держи курс твёрдо и смело преодолевай преграды.",
  "Мягкая сила и терпение победят любые трудности без лишнего шума.",
  "Сделай паузу в суете, побудь в тишине и обдумай главный вопрос.",
  "Поворот судьбы к лучшему! Лови счастливый шанс и будь готов к переменам.",
  "Всё встанет на свои места честно и по заслугам. Сохраняй равновесие.",
  "Взгляни на ситуацию под новым углом — пауза откроет скрытый выход.",
  "Старое уходит, освобождая место для яркого обновления и свежего старта.",
  "Золотая середина и спокойствие. Не торопи события, всё идёт своим чередом.",
  "Проверь, не попал ли ты в плен привычек или суеты. Верни себе свободу!",
  "Внезапное озарение разрушит иллюзии и откроет путь к настоящему.",
  "Надежда, вдохновение и светлая мечта! Звёзды освещают твою дорогу.",
  "Не всё сейчас ясно до конца — доверяй снам, предчувствиям и не спеши.",
  "Яркий успех, радость и тепло! Отличный день для любых начинаний.",
  "Время подвести итоги и смело перейти на новый уровень жизни.",
  "Гармония, завершение важного дела и открытые двери в большой мир!"
};

const char* const runeNames[24] PROGMEM = {
  "Феху", "Уруз", "Турисаз", "Ансуз", "Райдо", "Кеназ",
  "Гебо", "Вуньо", "Хагалаз", "Наутиз", "Иса", "Йера",
  "Эйваз", "Перт", "Альгиз", "Соулу", "Тейваз", "Беркана",
  "Эваз", "Манназ", "Лагуз", "Ингуз", "Одал", "Дагаз"
};

const char* const runeMeanings[24] PROGMEM = {
  "Достаток, удача в делах и заслуженная награда за твои труды.",
  "Прилив сил, здоровья и мощной энергии для преодоления любых преград.",
  "Защита и расчистка пути. Отсекай лишнее и действуй решительно.",
  "Важная весть, мудрое слово и успех в общении или обучении.",
  "Счастливый путь, движение вперёд и верное направление в делах.",
  "Вспышка вдохновения, ясность ума и творческий огонёк.",
  "Гармоничное партнёрство, щедрый дар судьбы и верная дружба.",
  "Радость, светлое настроение и исполнение заветного желания!",
  "Неожиданные перемены освежат ситуацию и смоют всё устаревшее.",
  "Терпение и собранность помогут пройти непростой участок пути.",
  "Пауза и кристальное спокойствие. Дай событиям устояться.",
  "Добрый урожай! Твои прошлые усилия скоро принесут плоды.",
  "Стойкость, внутренняя опора и мудрое преодоление испытаний.",
  "Приятный сюрприз, раскрытие тайны и счастливый случай.",
  "Надёжная защита высших сил и чуткая интуиция вовремя предупредят.",
  "Победа, солнечная энергия и триумф! Действуй смело.",
  "Честь, целеустремлённость и победа в честном деле.",
  "Рост, обновление, забота и рождение новых прекрасных идей.",
  "Быстрый прогресс, командная работа и удачные перемены.",
  "Поддержка друзей и понимание людей помогут решить задачу.",
  "Поток интуиции и гибкость — плыви по течению, оно вынесет к цели.",
  "Плодородие, завершение цикла и зарождение нового этапа.",
  "Уют родного дома, поддержка семьи и надёжный фундамент.",
  "Прорыв к свету! Ночь сменяется ярким рассветом и удачей."
};

const uint8_t runeStrokes[24][16] PROGMEM = {
  {6,30,6,2, 6,14,16,4, 6,22,16,12, 0,0,0,0},
  {4,30,4,4, 4,4,14,10, 14,10,16,30, 0,0,0,0},
  {6,30,6,2, 6,10,16,16, 16,16,6,22, 0,0,0,0},
  {6,30,6,2, 6,6,16,12, 6,14,16,20, 0,0,0,0},
  {6,30,6,2, 6,4,16,10, 16,10,6,16, 6,16,16,30},
  {15,4,5,16, 5,16,15,28, 0,0,0,0, 0,0,0,0},
  {4,4,16,28, 16,4,4,28, 0,0,0,0, 0,0,0,0},
  {6,30,6,2, 6,4,16,11, 16,11,6,18, 0,0,0,0},
  {5,30,5,2, 15,30,15,2, 5,12,15,20, 0,0,0,0},
  {10,30,10,2, 4,12,16,20, 0,0,0,0, 0,0,0,0},
  {10,30,10,2, 0,0,0,0, 0,0,0,0, 0,0,0,0},
  {10,2,4,12, 4,12,12,16, 10,30,16,20, 16,20,8,16},
  {10,30,10,2, 10,2,16,8, 10,30,4,24, 0,0,0,0},
  {4,30,4,2, 4,2,14,8, 14,8,8,16, 8,16,14,24},
  {10,30,10,2, 10,14,3,4, 10,14,17,4, 0,0,0,0},
  {14,2,5,14, 5,14,15,18, 15,18,6,30, 0,0,0,0},
  {10,30,10,2, 10,2,3,10, 10,2,17,10, 0,0,0,0},
  {6,30,6,2, 6,4,15,10, 15,10,6,16, 6,16,15,23},
  {5,30,5,4, 15,30,15,4, 5,4,10,12, 15,4,10,12},
  {5,30,5,2, 15,30,15,2, 5,4,15,14, 15,4,5,14},
  {6,30,6,2, 6,2,16,12, 0,0,0,0, 0,0,0,0},
  {10,6,4,16, 4,16,10,26, 10,26,16,16, 16,16,10,6},
  {10,2,3,12, 3,12,16,28, 10,2,17,12, 17,12,4,28},
  {4,30,4,2, 16,30,16,2, 4,2,16,30, 16,2,4,30}
};

const char* const ichingHints[16] PROGMEM = {
  "Творчество и сила неба: время смелых начинаний!",
  "Исполнение и мягкость земли: действуй терпеливо.",
  "Начальная трудность: собери команду и не отступай.",
  "Неопытность: спроси совета у мудрого наставника.",
  "Ожидание: наберись терпения, дождь скоро пройдёт.",
  "Тяжба: уступи в малом, чтобы выиграть в главном.",
  "Войско: дисциплина и чёткий порядок приведут к цели.",
  "Единство: объединяйся с друзьями и единомышленниками.",
  "Малое воспитание: копи силы по крупицам каждый день.",
  "Наступление: ступай осторожно, но уверенно вперёд.",
  "Расцвет: гармония неба и земли, идеальный момент!",
  "Упадок: пережди бурю в покое и береги ресурсы.",
  "Единомышленники: открытый диалог принесёт успех.",
  "Обладание великим: щедрость и ясность принесут удачу.",
  "Смирение: скромность сегодня украшает и защищает.",
  "Восторг: вдохновение, музыка и радость движения!"
};
void castOracleReading() {
  oracleSpinning = true;
  oracleSpinStart = millis();
  int maxItems = (oracleMode == 0) ? 22 : (oracleMode == 1) ? 24 : 64;
  oracleCardIdx = random(0, maxItems);
}

void drawOraclePage() {
  unsigned long now = millis();
  display.fillScreen(C_BG);

  const char* modeTitles[3] = { "ОРАКУЛ: ТАРО", "РУНЫ ОДИНА", "КНИГА И-ЦЗИН" };
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  display.drawRoundRect(8, 6, 224, 32, 8, C_PURPLE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PURPLE);
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(modeTitles[oracleMode]);
  u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 29);
  u8g2_for_adafruit_gfx.print(modeTitles[oracleMode]);

  if (oracleCardIdx < 0) {
    display.fillRoundRect(64, 46, 112, 108, 12, C_DARK_CARD);
    display.drawRoundRect(64, 46, 112, 108, 12, C_YELLOW);
    drawStarShape(120, 100, 32, C_PURPLE);
    drawStarShape(120, 100, 14, C_YELLOW);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(26, 182);
    u8g2_for_adafruit_gfx.print("Загадай вопрос Коту...");
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(16, 226);
    u8g2_for_adafruit_gfx.print("1т: Гадать • 2т: Режим");
    return;
  }

  int maxItems = (oracleMode == 0) ? 22 : (oracleMode == 1) ? 24 : 64;
  int idx = oracleCardIdx;
  if (oracleSpinning) {
    if (now - oracleSpinStart < 850UL) {
      idx = ((now - oracleSpinStart) / 65) % maxItems;
      static int lastOrTick = -1;
      if (idx != lastOrTick) { lastOrTick = idx; playNote(620 + (idx % 7) * 90, 16); }
    } else {
      oracleSpinning = false;
      oracleTextStart = now;
      playSecretMelody();
    }
  }

  String cardTitle = "";
  String cardDesc = "";
  if (oracleMode == 0) {
    cardTitle = String(FPSTR(tarotNames[idx % 22]));
    cardDesc  = String(FPSTR(tarotMeanings[idx % 22]));
  } else if (oracleMode == 1) {
    cardTitle = "Руна " + String(FPSTR(runeNames[idx % 24]));
    cardDesc  = String(FPSTR(runeMeanings[idx % 24]));
  } else {
    cardTitle = "Гексаграмма #" + String((idx % 64) + 1);
    cardDesc  = String(FPSTR(ichingHints[idx % 16]));
  }

  display.fillRoundRect(8, 44, 52, 160, 8, C_DARK_CARD);
  display.drawRoundRect(8, 44, 52, 160, 8, C_YELLOW);

  if (oracleMode == 1) {
    int rIdx = idx % 24;
    for (int s = 0; s < 4; s++) {
      uint8_t x1 = pgm_read_byte(&runeStrokes[rIdx][s * 4]);
      uint8_t y1 = pgm_read_byte(&runeStrokes[rIdx][s * 4 + 1]);
      uint8_t x2 = pgm_read_byte(&runeStrokes[rIdx][s * 4 + 2]);
      uint8_t y2 = pgm_read_byte(&runeStrokes[rIdx][s * 4 + 3]);
      if (x1 == 0 && y1 == 0 && x2 == 0 && y2 == 0) continue;
      display.drawLine(18 + x1 * 1.5, 96 + y1 * 1.5, 18 + x2 * 1.5, 96 + y2 * 1.5, C_CYAN);
      display.drawLine(19 + x1 * 1.5, 96 + y1 * 1.5, 19 + x2 * 1.5, 96 + y2 * 1.5, C_CYAN);
    }
  } else if (oracleMode == 2) {
    for (int l = 0; l < 6; l++) {
      int ly = 86 + l * 13;
      bool solid = ((idx >> l) & 1) == 1;
      if (solid) {
        display.fillRect(16, ly, 36, 5, C_YELLOW);
      } else {
        display.fillRect(16, ly, 15, 5, C_CYAN);
        display.fillRect(37, ly, 15, 5, C_CYAN);
      }
    }
  } else {
    drawStarShape(34, 124, 18, C_YELLOW);
  }

  display.fillRoundRect(66, 44, 166, 160, 8, C_DARK_CARD);
  display.drawRoundRect(66, 44, 166, 160, 8, C_BLUE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(74, 64);
  u8g2_for_adafruit_gfx.print(oracleSpinning ? "Тяну знак..." : cardTitle);
  display.drawFastHLine(72, 70, 154, C_GRAY);

  if (!oracleSpinning) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    const int boxW = 152;
    const int lineH = 19;
    const int visLines = 6;
    int totalLines = countWrappedLines(cardDesc, boxW);
    int extraLines = max(0, totalLines - visLines);
    int maxScroll = extraLines * lineH;
    int scrollPx = 0;

    if (maxScroll > 0) {
      unsigned long durMs = (unsigned long)maxScroll * 55UL;
      unsigned long cycMs = 2200UL + durMs + 2200UL;
      unsigned long ph = (now - oracleTextStart) % cycMs;
      if (ph < 2200UL) scrollPx = 0;
      else if (ph < 2200UL + durMs) scrollPx = (int)(((ph - 2200UL) * (unsigned long)maxScroll) / durMs);
      else scrollPx = maxScroll;
    }

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    drawWrappedUtf8Scrolled(cardDesc, 74, 88, boxW, lineH, scrollPx, 82, 196);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 226);
  u8g2_for_adafruit_gfx.print("1т: Ещё • 2т: Таро/Руны");
}
// =========================================================================
// КОНЕЦ БЛОКА 21.5Б ИЗ 25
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
  uint32_t ms = millis();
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
    int sx = (dayPhase == 1) ? 44 : (dayPhase == 2) ? 174 : 196;
    int sy = (dayPhase == 1) ? 48 : (dayPhase == 2) ? 28  : 62;
    int sr = (dayPhase == 3) ? 14 : 11;
    uint16_t sunCore = (dayPhase == 3) ? 0xFD20 : 0xFFE0;
    uint16_t sunHalo = (dayPhase == 3) ? 0xE041 : 0xFFF0;

    int rayLen = sr + 5 + ((ms / 280) % 3);
    for (int a = 0; a < 8; a++) {
      float rad = a * 0.7854f + (ms / 4000.0f);
      spr.drawLine(sx + (int)roundf(cosf(rad) * (sr + 2)), sy + (int)roundf(sinf(rad) * (sr + 2)),
                   sx + (int)roundf(cosf(rad) * rayLen),   sy + (int)roundf(sinf(rad) * rayLen), sunHalo);
    }
    for (int dy = -sr; dy <= sr; dy++) {
      int hw = (int)sqrtf((float)(sr * sr - dy * dy));
      spr.drawFastHLine(sx - hw, sy + dy, hw * 2, sunCore);
    }
    spr.drawCircle(sx, sy, sr, 0x0841);
  }

  if (!isRain && (dayPhase == 0 || dayPhase == 3)) {
    int count = (dayPhase == 0) ? 36 : 12;
    for (int i = 0; i < count; i++) {
      int sx = (i * 53 + 17) % 234 + 3;
      int sy = (i * 29 + 11) % 88 + 4;
      spr.drawPixel(sx, sy, ((ms / 350 + i) % 3 == 0) ? 0xFFE0 : 0xFFFF);
    }
    if (dayPhase == 0) {
      int mx = 42, my = 32, mr = 11;
      for (int dy = -mr; dy <= mr; dy++) {
        int hw = (int)sqrtf((float)(mr * mr - dy * dy));
        spr.drawFastHLine(mx - hw, my + dy, hw * 2, 0xFFF0);
      }
      spr.drawCircle(mx, my, mr, 0x0841);
      spr.fillRect(mx - 4, my - 3, 3, 3, 0xDEFB);
      spr.fillRect(mx + 2, my + 2, 2, 2, 0xAD55);

      uint32_t st = ms % 9000UL;
      if (st < 1400UL) {
        int fx = 225 - (int)((st * 150UL) / 1400UL);
        int fy = 12 + (int)((st * 55UL) / 1400UL);
        spr.fillRect(fx, fy, 2, 2, 0xFFFF);
        spr.drawLine(fx + 2, fy - 1, fx + 14, fy - 6, 0xFFE0);
      }
    }
  }

  if (dayPhase != 0 || isRain) {
    uint16_t cMain = isRain ? 0x6B4D : (dayPhase == 3) ? 0xFDB2 : 0xFFFF;
    uint16_t cShad = isRain ? 0x39E7 : (dayPhase == 3) ? 0xE488 : 0xDEFB;
    int c1 = ((ms / 95UL) + 38) % 280 - 20;
    int c2 = ((ms / 130UL) + 135) % 280 - 20;
    int c3 = ((ms / 80UL) + 215) % 280 - 20;
    drawPixelCloud(c1, 24, cMain, cShad);
    drawPixelCloud(c2, 18, cMain, cShad);
    drawPixelCloud(c3, 32, cMain, cShad);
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
  spr.fillRect(x - 1, y - 4, 3, 4, 0xFFFF);
  spr.drawFastVLine(x - 2, y - 4, 4, 0x0841);
  spr.drawFastVLine(x + 2, y - 4, 4, 0x0841);
  spr.fillEllipse(x, y - 6, 5, 3, redCap ? 0xE041 : 0xC444);
  spr.drawEllipse(x, y - 6, 5, 3, 0x0841);
  if (redCap) {
    spr.drawPixel(x - 2, y - 7, 0xFFFF);
    spr.drawPixel(x + 2, y - 6, 0xFFFF);
  }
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

void drawPixelBalloon(int cx, int cy, uint16_t col) {
  spr.fillEllipse(cx, cy, 8, 11, col);
  spr.drawEllipse(cx, cy, 8, 11, 0x0841);
  spr.fillRect(cx - 4, cy - 5, 3, 4, 0xFFFF);
  spr.fillTriangle(cx - 3, cy + 11, cx + 3, cy + 11, cx, cy + 14, col);
  spr.drawLine(cx, cy + 14, cx - 2, cy + 28, 0xDEFB);
}

void drawPixelPumpkin(int cx, int cy) {
  spr.fillEllipse(cx, cy, 6, 5, 0xFD20);
  spr.drawEllipse(cx, cy, 6, 5, 0x0841);
  spr.drawFastVLine(cx - 2, cy - 4, 8, 0xB382);
  spr.drawFastVLine(cx + 2, cy - 4, 8, 0xB382);
  spr.fillRect(cx - 1, cy - 7, 2, 2, 0x1544);
}

void drawPixelReed(int x, int yBot, int h) {
  spr.drawFastVLine(x, yBot - h, h, 0x1544);
  spr.drawLine(x, yBot - h / 2, x - 5, yBot - h / 2 - 7, 0x2EE6);
  spr.drawLine(x, yBot - h / 3, x + 5, yBot - h / 3 - 6, 0x2EE6);
  spr.fillRoundRect(x - 2, yBot - h - 2, 5, 8, 2, 0x6283);
  spr.drawRoundRect(x - 2, yBot - h - 2, 5, 8, 2, 0x0841);
}
// =========================================================================
// КОНЕЦ БЛОКА 22.1Б ИЗ 25
// =========================================================================

/// =========================================================================
// НАЧАЛО БЛОКА 22.2А ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 0: ВОКЗАЛ — ЧАСТЬ 1)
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
  int w = 96, h = 42;
  int x0 = cx - w / 2, y0 = cy - h / 2;
  spr.fillRect(x0 + w, y0 + 28, 8, 4, 0x0841);
  spr.fillRect(x0 + 12, y0 + h - 3, 12, 7, 0x0841); spr.fillRect(x0 + 15, y0 + h - 2, 6, 4, 0xAD55);
  spr.fillRect(x0 + w - 24, y0 + h - 3, 12, 7, 0x0841); spr.fillRect(x0 + w - 21, y0 + h - 2, 6, 4, 0xAD55);
  spr.fillRect(x0, y0, w, h, 0x1544); spr.drawRect(x0, y0, w, h, 0x0841);
  spr.fillRect(x0 + 2, y0 + 25, w - 4, 4, 0xFFE0);
  uint16_t winCol = lightsOn ? 0xFFE0 : 0x2965;
  int wx[4] = {x0 + 8, x0 + 25, x0 + 60, x0 + 76};
  for (int i = 0; i < 4; i++) {
    spr.fillRect(wx[i], y0 + 6, 11, 14, 0x0841);
    spr.fillRect(wx[i] + 2, y0 + 8, 7, 10, winCol);
  }
  int dx = x0 + 41, dw = 14;
  spr.fillRect(dx, y0 + 6, dw, 33, 0x0841);
  if (doorOpenPx > 0) spr.fillRect(dx + 1, y0 + 7, dw - 2, 31, 0xFFE0);
  int leafW = max(1, (dw / 2) - doorOpenPx);
  spr.fillRect(dx + 1, y0 + 7, leafW, 31, 0x2EE6);
  spr.fillRect(dx + dw - 1 - leafW, y0 + 7, leafW, 31, 0x2EE6);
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
  spr.fillRect(34, 141, 172, 9, 0x6B4D); spr.drawRect(34, 141, 172, 9, 0x0841);
  int pilX[4] = { 35, 98, 138, 200 };
  for (int p = 0; p < 4; p++) {
    spr.fillRect(pilX[p], 77, 5, 64, 0xDEFB);
    spr.drawRect(pilX[p], 77, 5, 64, 0x0841);
  }
  uint16_t roofCol = (season == 0) ? 0xFFFF : 0x5183;
  drawPixelRoof(28, 76, 184, 24, roofCol, season == 0);
  spr.fillRect(102, 34, 36, 20, 0x7244); spr.drawRect(102, 34, 36, 20, 0x0841);
  drawPixelRoof(98, 34, 44, 14, roofCol, season == 0);

  spr.fillRect(108, 52, 24, 22, 0x0841); spr.fillRect(110, 54, 20, 18, 0xFFFF);
  float angM = (minute / 60.0f) * 6.28318f - 1.5708f;
  float angH = (((hour % 12) + minute / 60.0f) / 12.0f) * 6.28318f - 1.5708f;
  spr.drawLine(120, 63, 120 + (int)roundf(cosf(angH) * 6.0f), 63 + (int)roundf(sinf(angH) * 6.0f), 0x0841);
  spr.drawLine(120, 63, 120 + (int)roundf(cosf(angM) * 8.0f), 63 + (int)roundf(sinf(angM) * 8.0f), 0x0841);

  spr.fillRect(92, 79, 56, 14, 0x1B5B);
  spr.drawRect(92, 79, 56, 14, 0xFFE0);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(0xFFFF);
  int vw = u8g2_for_adafruit_gfx.getUTF8Width("ВОКЗАЛ");
  u8g2_for_adafruit_gfx.setCursor(120 - vw / 2, 90);
  u8g2_for_adafruit_gfx.print("ВОКЗАЛ");
// =========================================================================
// КОНЕЦ БЛОКА 22.2А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.2Б ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 0: ВОКЗАЛ — ЧАСТЬ 2)
// =========================================================================
  uint16_t winCol = lampsOn ? 0xFFE0 : 0x3A6E;
  for (int i = 0; i < 6; i++) {
    if (i == 2 || i == 3) continue;
    int wx = 46 + i * 25;
    spr.fillRect(wx - 2, 88, 18, 24, 0xDEFB);
    spr.fillRect(wx, 90, 14, 20, 0x0841);
    spr.fillRect(wx + 2, 92, 10, 16, (isNight && i != 1) ? 0x2104 : winCol);
    spr.drawFastVLine(wx + 7, 92, 16, 0x0841);
    spr.drawFastHLine(wx + 2, 99, 10, 0x0841);
  }
  spr.fillRect(104, 96, 32, 52, 0xDEFB);
  spr.fillRect(106, 98, 28, 48, 0x5A23); spr.drawRect(106, 98, 28, 48, 0x0841);
  spr.drawFastVLine(120, 98, 48, 0x0841);
  spr.fillRect(110, 104, 7, 16, lampsOn ? 0xFFE0 : 0x3A6E);
  spr.fillRect(123, 104, 7, 16, lampsOn ? 0xFFE0 : 0x3A6E);
  spr.fillRect(102, 146, 36, 4, 0x9CF3); spr.drawRect(102, 146, 36, 4, 0x0841);
  spr.fillRect(24, 121, 192, 6, 0x6283); spr.drawRect(24, 121, 192, 6, 0x0841);
  if (season == 0) spr.fillRect(24, 119, 192, 2, 0xFFFF);

  spr.fillRect(0, 150, 240, 32, 0xAD55);
  spr.drawFastHLine(0, 180, 240, 0xFFE0);
  spr.fillRect(36, 140, 22, 3, 0x7A21); spr.drawRect(36, 140, 22, 3, 0x0841);
  spr.fillRect(36, 145, 22, 4, 0x7A21); spr.drawRect(36, 145, 22, 4, 0x0841);
  spr.drawFastVLine(39, 143, 11, 0x0841); spr.drawFastVLine(55, 143, 11, 0x0841);
  spr.fillRect(62, 145, 5, 8, 0x1544); spr.drawRect(62, 145, 5, 8, 0x0841);

  int poleX[3] = { 12, 120, 228 };
  for (int i = 0; i < 3; i++) {
    spr.fillRect(poleX[i] - 1, 126, 3, 56, 0x4A49);
    spr.drawFastHLine(poleX[i] - 4, 132, 9, 0x0841);
  }
  spr.drawFastHLine(0, 133, 240, 0x2965);
  spr.drawFastHLine(0, 138, 240, 0x39E7);

  spr.fillRect(194, 134, 3, 46, 0xDEFB);
  spr.fillRect(192, 126, 7, 13, 0x0841);
  bool greenSig = ((ms % 16500UL) >= 3000UL && (ms % 16500UL) < 15500UL);
  spr.fillCircle(195, 130, 2, greenSig ? 0x2EE6 : 0x39E7);
  spr.fillCircle(195, 135, 2, greenSig ? 0x39E7 : 0xE041);

  spr.fillRect(0, 182, 240, 58, (season == 0) ? 0xDEFB : 0x5A89);
  for (int x = 4; x < 240; x += 14) spr.fillRect(x, 198, 8, 18, 0x41A1);
  spr.fillRect(0, 200, 240, 3, 0xDEFB);
  spr.fillRect(0, 212, 240, 3, 0xDEFB);
  drawPixelBush(28, 232, t1, season == 0, 0xFFE0);
  drawPixelBush(208, 234, t1, season == 0, 0xFB38);
  drawPixelGrassTuft(64, 234, season);
  drawPixelGrassTuft(124, 236, season);
  drawPixelGrassTuft(172, 232, season);

  int lampX[3] = {24, 156, 216};
  for (int i = 0; i < 3; i++) {
    int lx = lampX[i];
    spr.fillRect(lx - 1, 114, 3, 44, 0x0841);
    if (lampsOn) spr.fillRect(lx - 7, 102, 14, 14, 0x6300);
    spr.fillRect(lx - 4, 105, 8, 9, lampsOn ? 0xFFE0 : 0x8410); spr.drawRect(lx - 4, 105, 8, 9, 0x0841);
  }
  spr.fillRect(80, 126, 3, 32, 0x0841);
  spr.fillRect(74, 117, 14, 14, 0x0841); spr.fillRect(76, 119, 10, 10, 0xFFFF);
  spr.drawLine(81, 124, 81 + (int)roundf(cosf(angH) * 4.0f), 124 + (int)roundf(sinf(angH) * 4.0f), 0x0841);
  spr.drawLine(81, 124, 81 + (int)roundf(cosf(angM) * 5.0f), 124 + (int)roundf(sinf(angM) * 5.0f), 0x0841);

  const uint32_t CYCLE_MS = 16500UL;
  uint32_t tripId = ms / CYCLE_MS;
  uint32_t t = ms % CYCLE_MS;
  int frameWalk = (ms / 220) % 2;
  int locoX = -150;
  bool wagonLights = false;
  int doorOpen = 0;

  if (isNight) {
    int guardX = 144 + (int)(sinf(ms / 2000.0f) * 52.0f);
    bool guardLeft = cosf(ms / 2000.0f) < 0;
    drawSprite16(&spr_person[frameWalk][0][0], 12, 18, guardX, 158, 2, guardLeft, 11, 0xFD20);
    int lx = guardLeft ? (guardX - 15) : (guardX + 15);
    spr.fillRect(lx - 2, 162, 5, 5, 0xFFE0);

    uint32_t tn = ms % 9200;
    if (tn < 8200) locoX = -70 + (int)((tn * 460) / 8200);
    wagonLights = true;
  } else {
    if (t >= 3000 && t < 6000) {
      float k = (t - 3000) / 3000.0f;
      k = 1.0f - (1.0f - k) * (1.0f - k);
      locoX = -70 + (int)(k * 234);
    } else if (t >= 6000 && t < 11000) {
      locoX = 164; wagonLights = true;
      if (t < 6600) doorOpen = ((t - 6000) * 5) / 600;
      else if (t > 10400) doorOpen = ((11000 - t) * 5) / 600;
      else doorOpen = 5;
    } else if (t >= 11000 && t < 15500) {
      float k = (t - 11000) / 4500.0f;
      locoX = 164 + (int)(k * k * 280); wagonLights = true;
    }

    int passCount = (dayPhase == 2) ? 5 : (dayPhase == 1) ? 2 : 1;
    uint16_t coats[5] = { 0x1B5B, 0xE041, 0x2EE6, 0x7A5D, 0xFD20 };
    int waitSpots[5]  = { 68, 92, 112, 134, 168 };
    const int wagonDoorX = 66;

    for (int p = 0; p < passCount; p++) {
      uint16_t coatCol = coats[(tripId + p * 2) % 5];
      bool faceLeft = (((tripId + p) % 2) == 1);
      uint32_t exitStart = p * 380UL;
      uint32_t enterT = 6600UL + p * 620UL;
      int waitX = waitSpots[p];

      if (t >= exitStart && t < exitStart + 1800UL) {
        float k = (t - exitStart) / 1800.0f;
        int px = 118 + (int)(k * (waitX - 118));
        int py = 144 + (int)(k * 14);
        drawSprite16(&spr_person[frameWalk][0][0], 12, 18, px, py, 2, (waitX < 118), 11, coatCol);
      } else if (t >= exitStart + 1800UL && t < enterT) {
        drawSprite16(&spr_person[0][0][0], 12, 18, waitX, 158, 2, faceLeft, 11, coatCol);
      } else if (t >= enterT && t < enterT + 800UL) {
        float k = (t - enterT) / 800.0f;
        int px = waitX + (int)(k * (wagonDoorX - waitX));
        int py = 158 + (int)(k * 10);
        drawSprite16(&spr_person[frameWalk][0][0], 12, 18, px, py, 2, (wagonDoorX < waitX), 11, coatCol);
      }
    }
  }

  if (locoX > -140 && locoX < 420) {
    drawStationWagon(locoX - 98, 192, wagonLights, doorOpen);
    drawSprite16(&spr_locomotive[0][0], 32, 18, locoX, 188, 3, false);

    int pipeX = locoX + 24;
    for (int s = 0; s < 4; s++) {
      uint32_t age = (ms + s * 450UL) % 1800UL;
      int sy = 156 - (int)((age * 46UL) / 1800UL);
      int sx = pipeX - (int)((age * 38UL) / 1800UL) + (int)(sinf(age / 220.0f) * 3.0f);
      int sr = 3 + (int)((age * 5UL) / 1800UL);
      uint16_t sCol = (age < 900UL) ? 0xFFFF : 0xDEFB;
      spr.fillCircle(sx, sy, sr, sCol);
      spr.drawCircle(sx, sy, sr, 0xAD55);
    }

    if (lampsOn) {
      for (int dx = 0; dx < 36; dx++) spr.drawFastVLine(locoX + 46 + dx, 186 - dx / 4, 5 + dx / 2, 0x6300);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.2Б ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 22.3А (ЧАСТЬ 1) ИЗ 25: СПРАЙТЫ БИОМА 1 (МЕГАПОЛИС)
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
  uint16_t nightShades[3] = { 0x2968, 0x31A9, 0x2147 };
  uint16_t winOff = isNight ? 0x18E4 : 0x6D5B;

  for (int b = 0; b < 7; b++) {
    int yTop = 148 - bh[b];
    uint16_t bldCol = isNight ? nightShades[b % 3] : (isEve ? 0x31A7 : 0x4A8B);
    spr.fillRect(bx[b], yTop, bw[b], bh[b], bldCol);
    spr.drawRect(bx[b], yTop, bw[b], bh[b], 0x0841);
    spr.fillRect(bx[b] - 1, yTop, bw[b] + 2, 3, isNight ? 0x5AEB : 0x6B4D);
    if (isNight) {
      spr.drawFastVLine(bx[b] + 1, yTop + 3, bh[b] - 4, 0x4A69);
    }
    if (season == 0) spr.fillRect(bx[b], yTop - 2, bw[b], 2, 0xFFFF);

    if (b == 1 || b == 3 || b == 4) {
      int sx = bx[b] + bw[b] / 2;
      spr.drawFastVLine(sx, yTop - 14, 14, isNight ? 0x9CF3 : 0x0841);
      if ((isNight || isEve) && ((ms / 400 + b) % 2 == 0)) spr.fillRect(sx - 1, yTop - 16, 3, 3, 0xF800);
    }
    for (int wy = yTop + 6; wy < 136; wy += 8) {
      for (int wx = bx[b] + 4; wx < bx[b] + bw[b] - 6; wx += 7) {
        uint8_t h = (uint8_t)((b * 31 + wy * 17 + wx * 13) & 0xFF);
        bool lit = false;
        if (dayPhase == 2) lit = false;
        else if (isMorn)   lit = (h < 36) && ((h % 8) > ((ms / 2500) % 8));
        else if (isEve)    lit = (h < 175) && ((h % 16) <= ((ms / 900) % 16));
        else               lit = (h < 42);
        spr.fillRect(wx, wy, 4, 5, lit ? 0xFFE0 : winOff);
      }
    }
    spr.fillRect(bx[b] + bw[b] / 2 - 3, 138, 6, 10, 0x0841);
    spr.fillRect(bx[b] + bw[b] / 2 - 2, 139, 4, 9, headlightsOn ? 0xFFE0 : 0x5E7F);
  }
  if (isNight || isEve) {
    spr.fillRect(42, 126, 26, 9, 0x0841);
    spr.drawRect(42, 126, 26, 9, 0x07FF);
    spr.drawFastHLine(45, 129, 6, 0x07FF);
    spr.drawFastHLine(54, 131, 10, 0xFFE0);

    spr.fillRect(148, 120, 24, 9, 0x0841);
    spr.drawRect(148, 120, 24, 9, 0xF81F);
    spr.drawFastHLine(151, 124, 8, 0xF81F);
    spr.fillRect(162, 123, 6, 3, 0x07FF);
  }

  uint16_t bushCol = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2545 : 0xD443;
  spr.fillRect(0, 148, 240, 34, 0x4A49);
  for (int x = 6; x < 240; x += 22) spr.fillRect(x, 164, 12, 2, 0xDEFB);
  spr.fillRect(0, 182, 240, 8, (season == 0) ? 0xFFFF : 0x9CF3);

  for (int tx = 24; tx < 235; tx += 64) {
    drawPixelBush(tx, 148, bushCol, season == 0, 0xFB38);
    int lx = tx + 24;
    spr.drawFastVLine(lx, 166, 16, 0x0841);
    spr.fillRect(lx - 2, 164, 5, 3, headlightsOn ? 0xFFE0 : 0xAD55);
  }
  spr.fillRect(88, 179, 18, 3, 0x7A21); spr.drawRect(88, 179, 18, 3, 0x0841);
  spr.fillRect(172, 179, 18, 3, 0x7A21); spr.drawRect(172, 179, 18, 3, 0x0841);

  uint16_t riverCol = isNight ? 0x0969 : isEve ? 0x2352 : 0x1B94;
  spr.fillRect(0, 190, 240, 50, riverCol);
  for (int y = 198; y < 236; y += 10) spr.drawFastHLine(16 + (y % 24), y, 38, isNight ? 0x1A6E : 0x5E7F);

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
      spr.fillRect(bx2 + 18, 154, 2, 3, 0xE041);
    }
  }

  uint32_t period1 = isNight ? 6200 : 4500;
  uint32_t cyc1 = ms / period1;
  uint32_t t1 = ms % period1;
  if (t1 < 4400) {
    int cx1 = -40 + (int)((t1 * 320) / 4400);
    uint16_t body1 = (cyc1 % 2 == 0) ? 0xE041 : 0xFFE0;
    drawSprite16(&spr_car[0][0], 20, 10, cx1, 171, 2, false, 5, body1);
    if (headlightsOn) {
      for (int dx = 0; dx < 18; dx++) spr.drawFastVLine(cx1 + 20 + dx, 171 - dx / 4, 3 + dx / 2, 0xFFE0);
      spr.fillRect(cx1 - 20, 170, 2, 3, 0xE041);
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
      spr.fillRect(smallX - 4, 210, 3, 2, 0xE041);
      spr.fillRect(smallX - 4, 216, 3, 2, 0x2EE6);
      spr.fillRect(smallX + 13, 213, 3, 3, 0xFFFF);
    }
  }

  uint32_t ta = ms % 9200;
  if (ta < 8000) {
    int airX = -35 + (int)((ta * 310) / 8000);
    int airY = 26 + (int)(sinf(ms / 500.0f) * 3);
    if (isNight || isEve) {
      spr.fillTriangle(airX + 8, airY + 10, airX - 8, airY + 52, airX + 24, airY + 52, 0x6300);
      spr.drawLine(airX + 8, airY + 10, airX + 8, airY + 52, 0xFFE0);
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
// НАЧАЛО БЛОКА 22.3Б-1 ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 2: КОМНАТА КОТА — СПРАЙТЫ)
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
// НАЧАЛО БЛОКА 22.3Б-2 ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 2: КОМНАТА КОТА)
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

  // Ковёр и детализированный клубок ниток
  spr.fillRect(58, 194, 126, 34, isNight ? 0x60C3 : 0xB183); spr.drawRect(58, 194, 126, 34, 0x0841);
  spr.drawRect(62, 198, 118, 26, 0xFFE0);
  for (int rx = 76; rx <= 160; rx += 22) {
    spr.drawRect(rx, 206, 10, 10, 0x5E7F);
    spr.fillRect(rx + 3, 209, 4, 4, 0xFFE0);
  }
  for (int y = 196; y <= 226; y += 4) { spr.drawFastHLine(54, y, 4, 0xDEFB); spr.drawFastHLine(184, y, 4, 0xDEFB); }
  spr.fillCircle(161, 219, 5, 0x1B5B);
  spr.drawCircle(161, 219, 5, 0x0841);
  spr.drawLine(158, 217, 164, 221, 0x5E7F);
  spr.drawLine(165, 223, 176, 226, 0x1B5B);

  int mouseX = (dayPhase == 2) ? (111 + (int)(sinf(ms / 1100.0f) * 31.0f)) : 84;
  bool mouseLeft = (dayPhase == 2) && (cosf(ms / 1100.0f) < 0);
  drawSprite16(&spr_toy_mouse[0][0], 10, 6, mouseX, 222, 2, mouseLeft);
  if (dayPhase == 2) {
    int keyH = ((ms / 160) % 2 == 0) ? 4 : 2;
    spr.fillRect(mouseX - 1, 215 - keyH, 3, keyH, 0xFFE0);
  }

  // Окно (67..165, 23..129)
  spr.fillRect(62, 18, 108, 118, 0x39E7); spr.drawRect(62, 18, 108, 118, 0x0841);
  uint16_t winSky = isNight ? 0x0844 : isEve ? 0xFA68 : (dayPhase == 1) ? 0x8E7F : 0x5DDF;
  if (isRain) winSky = isNight ? 0x10A3 : 0x5AEB;
  spr.fillRect(67, 23, 98, 106, winSky);

  if (!isRain) {
    if (isNight) {
      for (int dy = -10; dy <= 10; dy++) {
        int w = (int)sqrtf(100 - dy * dy);
        spr.drawFastHLine(104 - w, 46 + dy, w * 2, 0xFFF0);
      }
      spr.drawCircle(104, 46, 10, 0x0841);
      spr.fillRect(101, 43, 3, 3, 0xDEFB);
      spr.drawPixel(138, 34, 0xFFFF);
      spr.drawPixel(150, 56, 0xFFE0);
      spr.drawPixel(80, 38, 0xFFFF);
    } else {
      int sunX = (dayPhase == 1) ? 86 : 146;
      int sunY = (dayPhase == 1) ? 44 : 38;
      spr.fillCircle(sunX, sunY, 8, isEve ? 0xFD20 : 0xFFE0);
      spr.drawCircle(sunX, sunY, 8, 0x0841);
      int rayR = 11 + ((ms / 300) % 2);
      spr.drawFastHLine(sunX - rayR, sunY, 3, 0xFFF0);
      spr.drawFastHLine(sunX + rayR - 2, sunY, 3, 0xFFF0);
      spr.drawFastVLine(sunX, sunY - rayR, 3, 0xFFF0);
      spr.drawFastVLine(sunX, sunY + rayR - 2, 3, 0xFFF0);
    }
    int clX = 76 + ((ms / 140) % 66);
    uint16_t clC = isNight ? 0x2968 : (isEve ? 0xFDB2 : 0xFFFF);
    spr.fillRoundRect(clX, 32, 18, 6, 3, clC);
    spr.fillCircle(clX + 6, 31, 4, clC);
    spr.fillCircle(clX + 12, 32, 3, clC);
  }

  uint16_t leafCol = (season == 0) ? 0xFFFF : (season == 1) ? 0xFB38 : (season == 2) ? 0x2EE6 : 0xFD20;
  spr.drawLine(67, 82, 112, 64, 0x41A1); spr.drawLine(67, 83, 112, 65, 0x41A1);
  drawPixelBush(86, 74, leafCol, season == 0, (season == 1) ? 0xFFFF : 0);
  drawPixelBush(104, 68, leafCol, season == 0, 0);
  if (season == 0) spr.fillRect(67, 123, 98, 6, 0xFFFF);

  if (isRain) {
    for (int i = 0; i < 14; i++) {
      int rx = 70 + ((i * 19 + (ms / 35)) % 90);
      int ry = 26 + ((i * 23 + (ms / 22)) % 96);
      if (season == 0) spr.fillRect(rx, ry, 2, 2, 0xFFFF);
      else             spr.drawLine(rx, ry, rx - 2, ry + 4, 0x8DFD);
    }
  }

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
    spr.fillRect(12, sy - 18, 6, 18, 0xE041); spr.drawFastHLine(13, sy - 14, 4, 0xFFE0);
    spr.fillRect(20, sy - 16, 6, 16, 0x1B5B); spr.drawFastHLine(21, sy - 12, 4, 0xFFFF);
    spr.fillRect(28, sy - 19, 7, 19, 0xFFE0); spr.drawFastHLine(29, sy - 15, 5, 0xE041);
    spr.fillRect(37, sy - 15, 6, 15, 0x2EE6); spr.drawFastHLine(38, sy - 11, 4, 0xFFFF);
  }

  spr.fillRect(194, 34, 28, 28, 0x6283); spr.drawRect(194, 34, 28, 28, 0x0841);
  spr.fillRect(198, 38, 20, 20, 0xFFFF); spr.drawRect(198, 38, 20, 20, 0x0841);
  float angM = (minute / 60.0f) * 6.28318f - 1.5708f;
  float angH = (((hour % 12) + minute / 60.0f) / 12.0f) * 6.28318f - 1.5708f;
  spr.drawLine(208, 48, 208 + (int)roundf(cosf(angH) * 5.0f), 48 + (int)roundf(sinf(angH) * 5.0f), 0x0841);
  spr.drawLine(208, 48, 208 + (int)roundf(cosf(angM) * 7.0f), 48 + (int)roundf(sinf(angM) * 7.0f), 0xE041);

  spr.fillRect(180, 92, 56, 88, 0x8C71); spr.drawRect(180, 92, 56, 88, 0x0841);
  spr.fillRect(176, 86, 64, 7, 0x7A21); spr.drawRect(176, 86, 64, 7, 0x0841);
  spr.fillRect(184, 81, 16, 5, 0x1B5B); spr.drawRect(184, 81, 16, 5, 0x0841);
  spr.fillRect(214, 83, 8, 3, 0xFFE0);
  spr.fillRect(216, 75, 4, 8, 0xFFFF);
  spr.fillCircle(218, 72, 3, 0x6300);
  spr.drawPixel(218, 72, ((ms / 180) % 2 == 0) ? 0xFFE0 : 0xFD20);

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
      bool flyLeft = (bt < 2500);
      int bx = 158 - (int)(sinf((bt / 5000.0f) * 3.14159f) * 36);
      int by = 68 + (int)(sinf(ms / 160.0f) * 2);
      drawSprite16(&spr_bird[0][0], 9, 7, bx, by, 2, flyLeft);
      int wingY = ((ms / 140) % 2 == 0) ? -3 : 2;
      spr.drawLine(bx, by, bx + (flyLeft ? 4 : -4), by + wingY, 0xFFFF);
    }
  } else if (dayPhase == 2) {
    bool lookAtBowl = ((ms / 3200UL) % 2 == 1);
    if (lookAtBowl) {
      drawSprite16(&spr_cat_sit[0][0], 16, 19, 96, 110, 2, false);
    } else {
      drawSprite16(&spr_cat_back[0][0], 16, 19, 98, 110, 2, false);
    }
    spr.fillRect(126, 124, 12, 5, 0xE041); spr.drawRect(126, 124, 12, 5, 0x0841);
  } else if (dayPhase == 3) {
    drawSprite16(&spr_cat_sit[0][0], 16, 19, 36, 144, 2, false);
    uint32_t bt = ms % 6500;
    if (bt < 5000) {
      int bx = 76 + (int)((bt * 82) / 5000);
      int by = 46 + (int)(sinf(ms / 160.0f) * 2);
      drawSprite16(&spr_bird[0][0], 9, 7, bx, by, 2, false, 11, 0xFD20);
      int wingY = ((ms / 140) % 2 == 0) ? -3 : 2;
      spr.drawLine(bx, by, bx - 4, by + wingY, 0xFFE0);
    }
  } else {
    spr.fillRect(18, 158, 36, 5, 0xFD20);
    drawSprite16(&spr_cat_sleep[0][0], 20, 11, 36, 152, 2, false);
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.3Б-2 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.3Б-2 ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 3: ЯПОНСКИЙ ДВОРИК)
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

void drawBiome3_JapanGarden(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool lampsOn = (dayPhase == 0 || dayPhase == 3 || isRain);
  drawPostcardSky(dayPhase, isRain, season);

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
    spr.drawFastVLine(x, by - 9, 3, 0xE041);
    spr.drawFastVLine(x, by - 1, 6, 0x8A22);
    spr.drawPixel(x, by - 10, 0x0841);
    spr.drawPixel(x, by + 5, 0x0841);
    if ((x - 66) % 10 == 0) {
      spr.drawFastVLine(x, by - 9, 10, 0xB800);
      spr.drawFastVLine(x + 1, by - 9, 10, 0x0841);
    }
  }
  spr.fillRect(64, 135, 4, 15, 0xE041); spr.drawRect(64, 135, 4, 15, 0x0841);
  spr.fillRect(145, 135, 4, 15, 0xE041); spr.drawRect(145, 135, 4, 15, 0x0841);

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
    if (tk1 < 7500) {
      int kx1 = -25 + (int)((tk1 * 290) / 7500);
      int ky1 = 184 + (int)(sinf(ms / 420.0f) * 3.0f);
      int rip = 10 + ((ms / 180) % 6);
      spr.drawEllipse(kx1, ky1 + 4, rip, 3, 0x5E7F);
      drawSprite16(&spr_koi[animF][0][0], 18, 9, kx1, ky1, 2, false);
    }
    uint32_t tk2 = (ms + 3800) % 10000;
    if (tk2 < 8000) {
      int kx2 = 265 - (int)((tk2 * 290) / 8000);
      int ky2 = 212 + (int)(cosf(ms / 460.0f) * 3.0f);
      drawSprite16(&spr_koi[1 - animF][0][0], 18, 9, kx2, ky2, 2, true);
    }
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
      if (((ms / 220 + i) % 3) != 0) {
        spr.fillCircle(fx, fy, 2, 0x6300);
        spr.drawPixel(fx, fy, 0xFFE0);
      }
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.3Б-2 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 22.4А ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 4: СЕВЕРНЫЙ ПОЛЮС)
// =========================================================================
const uint8_t spr_bear_walk[2][15][26] PROGMEM = {
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0},{0,0,0,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,0,0,0,0,0},
    {0,0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,0},{0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {0,1,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,2,2,1,1},{0,0,1,3,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0},
    {0,0,0,1,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,0,0},{0,0,0,1,3,2,1,0,0,1,3,2,1,0,0,1,3,2,1,0,0,0,0,0,0,0},
    {0,0,0,1,3,2,1,0,0,1,3,2,1,0,0,1,3,2,1,0,0,0,0,0,0,0},{0,0,0,1,1,1,1,0,0,1,1,1,1,0,0,1,1,1,1,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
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

extern const uint8_t spr_fish_jump[6][10];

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

void drawBiome4_NorthPole(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season);

  if ((!isRain || season == 0) && (isNight || dayPhase == 3)) {
    for (int x = 0; x < 240; x += 2) {
      int ay = 24 + (int)(sinf(x / 32.0f + ms / 1400.0f) * 11);
      spr.drawFastVLine(x, ay, 24, 0x07EC);
      spr.drawFastVLine(x + 1, ay + 6, 18, 0x1D9F);
      if ((x % 6) == 0) spr.drawFastVLine(x, ay - 4, 10, 0x7A5D);
    }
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
    drawSprite16(&spr_penguin[0][0], 12, 15, 76, 158, 2, false);
    spr.drawLine(86, 152, 102, 174, 0x7A21);
    drawSprite16(&spr_walrus[0][0], 22, 14, 148, 150, 2, true);
  } else if (dayPhase == 2) {
    int mx = 148 + (int)(sinf(ms / 2400.0f) * 14);
    drawSprite16(&spr_bear_walk[stepF][0][0], 26, 15, mx, 148, 2, cosf(ms / 2400.0f) < 0);
    drawSprite16(&spr_walrus[0][0], 22, 14, 56, 162, 2, false);
  } else if (dayPhase == 3) {
    spr.fillEllipse(156, 167, 13, 4, seaCol);
    spr.drawEllipse(156, 167, 13, 4, 0x0841);
    uint32_t jt = ms % 3600UL;
    if (jt < 1200UL) {
      int fy = 166 - (int)(sinf((jt / 1200.0f) * 3.14159f) * 20.0f);
      drawSprite16(&spr_fish_jump[0][0], 10, 6, 156, fy, 2, true);
    }
    drawSprite16(&spr_bear_walk[0][0][0], 26, 15, 126, 148, 2, false);
    drawSprite16(&spr_penguin[0][0], 12, 15, 178, 150, 2, true);
  } else {
    drawSprite16(&spr_bear_sleep[0][0], 22, 10, 152, 152, 2, false);
    drawSprite16(&spr_penguin[0][0], 12, 15, 58, 158, 2, false);
    spr.drawFastHLine(56, 148, 4, 0xFFFF);
    int zOff = (ms / 380) % 8;
    spr.drawFastHLine(68, 142 - zOff, 4, 0x5E7F);
    spr.drawLine(71, 142 - zOff, 68, 145 - zOff, 0x5E7F);
    spr.drawFastHLine(68, 145 - zOff, 4, 0x5E7F);
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.4А ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.4Б ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 5: ГОРЫ С ОЗЕРОМ)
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

extern const uint8_t spr_seagull[2][7][12];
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
  // Пушистые камыши с листьями у берега
  drawPixelReed(53, 150, 14);
  drawPixelReed(59, 152, 12);

  // Мягкие блики на водной глади
  for (int w = 0; w < 4; w++) {
    int wx = 82 + ((w * 43 + (ms / 90)) % 130);
    int wy = 196 + w * 10;
    spr.drawFastHLine(wx, wy, 14, isNight ? 0x1A6E : 0x5E7F);
  }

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
    uint32_t th = ms % 16000UL;
    if (th < 3500UL) {
      float k = th / 3500.0f;
      int hx = -24 + (int)(k * 70);
      int hy = 62 + (int)(k * 68);
      drawSprite16(&spr_heron[0][0], 14, 21, hx, hy, 2, false);
      int wingOff = ((th / 140) % 2 == 0) ? -6 : 5;
      spr.drawLine(hx - 4, hy - 2, hx - 16, hy + wingOff, 0xFFFF);
      spr.drawLine(hx - 4, hy - 1, hx - 16, hy + wingOff + 1, 0x0841);
    } else if (th < 12000UL) {
      uint32_t jt = (th - 3500UL) % 4200UL;
      int bow = (jt < 1200UL) ? 2 : (((th / 700) % 2 == 0) ? 1 : 0);
      drawSprite16(&spr_heron[0][0], 14, 21, 46, 130 + bow, 2, false);
      if (jt < 1200UL) {
        int fy = 178 - (int)(sinf((jt / 1200.0f) * 3.14159f) * 28);
        drawSprite16(&spr_fish_jump[0][0], 10, 6, 78, fy, 2, true);
      }
    } else {
      float k = (th - 12000UL) / 4000.0f;
      int hx = 46 + (int)(k * 224);
      int hy = 130 - (int)(k * 76);
      drawSprite16(&spr_heron[0][0], 14, 21, hx, hy, 2, false);
      int wingOff = ((th / 140) % 2 == 0) ? -6 : 5;
      spr.drawLine(hx - 4, hy - 2, hx - 16, hy + wingOff, 0xFFFF);
      spr.drawLine(hx - 4, hy - 1, hx - 16, hy + wingOff + 1, 0x0841);
    }
  } else if (dayPhase == 2) {
    uint32_t ts = ms % 12800;
    if (ts < 12000) drawSprite16(&spr_sailboat[0][0], 22, 21, -30 + (int)((ts * 310) / 12000), 156, 2, false);
  } else if (dayPhase == 3) {
    uint32_t tb = ms % 16000;
    int bx = 116;
    if (tb < 4500) {
      bx = -30 + (int)((tb * 146) / 4500);
    } else if (tb < 11500) {
      bx = 116 + (int)(sinf(ms / 1800.0f) * 5);
    } else {
      bx = 116 + (int)(((tb - 11500) * 160) / 4500);
    }
    drawSprite16(&spr_fisher_boat[0][0], 24, 14, bx, 172, 2, false);
    if (tb >= 4500 && tb < 11500) {
      uint32_t jt = (tb - 4500) % 3500;
      if (jt < 1100) {
        int fy = 178 - (int)(sinf((jt / 1100.0f) * 3.14159f) * 16);
        drawSprite16(&spr_fish_jump[0][0], 10, 6, bx + 26, fy, 2, true);
      }
    }
  } else {
    uint32_t tn = ms % 14000;
    if (tn < 13000) {
      int nx = -30 + (int)((tn * 310) / 13000);
      drawSprite16(&spr_nessie[0][0], 24, 14, nx, 168, 2, false);
      spr.fillRect(nx - 22, 188, 38, 4, 0x136D);
      spr.drawFastHLine(nx - 18, 189, 30, 0x5E7F);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.4Б ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.5А ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 6: ПУСТЫНЯ)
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

const uint8_t spr_desert_tent[13][22] PROGMEM = {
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
  {1,5,5,5,5,5,5,1,7,7,7,7,1,5,5,5,5,5,5,5,1,0},
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawDesertCactusSmall(int x, int y, uint16_t col) {
  spr.fillRoundRect(x - 5, y - 20, 10, 20, 4, col);
  spr.drawRoundRect(x - 5, y - 20, 10, 20, 4, 0x0841);
  spr.drawFastVLine(x, y - 17, 15, 0x1544);
  spr.fillRoundRect(x - 12, y - 15, 7, 5, 2, col);
  spr.fillRoundRect(x - 12, y - 22, 5, 9, 2, col);
  spr.drawRoundRect(x - 12, y - 22, 5, 9, 2, 0x0841);
  spr.fillRoundRect(x + 5, y - 13, 7, 5, 2, col);
  spr.fillRoundRect(x + 7, y - 20, 5, 9, 2, col);
  spr.drawRoundRect(x + 7, y - 20, 5, 9, 2, 0x0841);
  spr.fillRect(x - 2, y - 23, 4, 3, 0xE041);
}

void drawDesertThorn(int x, int y) {
  spr.fillCircle(x, y - 5, 5, 0x9B26);
  spr.drawCircle(x, y - 5, 5, 0x5A23);
  spr.drawPixel(x - 2, y - 6, 0xC444);
  spr.drawPixel(x + 2, y - 4, 0x7A21);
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
  for (int py = 104; py < 134; py += 6) {
    int hw = ((py - 94) * 33) / 42;
    spr.drawFastHLine(62 - hw + 2, py, hw * 2 - 4, pyrD);
  }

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
  drawDesertCactusSmall(18, 164, palmCol);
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
  drawPixelReed(158, 164, 12);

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

/// =========================================================================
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
  drawPostcardSky(dayPhase, isRain, season);

  uint16_t seaCol = isNight ? 0x0969 : (season == 0) ? 0x1B94 : (season == 1) ? 0x1D5B : (season == 2) ? 0x1C7B : 0x2B53;
  spr.fillRect(0, 134, 240, 106, seaCol);
  for (int y = 144; y < 235; y += 14) spr.drawFastHLine(10 + (y % 28), y, 44, isNight ? 0x1A6E : 0x6E9C);

  if (dayPhase == 2) {
    uint32_t ts = ms % 12600;
    if (ts < 12000) {
      int shipX = -35 + (int)((ts * 310) / 12000);
      drawSprite16(&spr_ship[0][0], 26, 11, shipX, 128, 2, false);
    }
  }

  uint16_t grassCol = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2545 : 0xC3C2;
  for (int dy = 0; dy < 44; dy++) {
    int x0 = 152 - (dy * 34) / 44 + ((dy * 5) % 4);
    spr.drawFastHLine(x0, 134 + dy, 240 - x0, 0x528A);
    spr.drawPixel(x0, 134 + dy, 0x0841);
  }
  spr.fillRect(148, 130, 92, 6, grassCol); spr.drawRect(148, 130, 92, 6, 0x0841);
  drawPixelRock(114, 182, 16, 7, season == 0);
  spr.drawFastHLine(104, 184, 24, 0xFFFF);
  drawPixelRock(194, 178, 12, 5, season == 0);
  spr.drawFastHLine(186, 180, 18, 0xFFFF);

  spr.fillRect(72, 158, 66, 5, 0x7A21); spr.drawRect(72, 158, 66, 5, 0x0841);
  spr.fillRect(80, 163, 4, 18, 0x0841);
  spr.fillRect(104, 163, 4, 18, 0x0841);
  spr.fillRect(128, 163, 4, 18, 0x0841);
  spr.drawLine(148, 130, 134, 158, 0x7A21); spr.drawLine(149, 130, 135, 158, 0x0841);
  spr.drawLine(154, 130, 140, 158, 0x7A21); spr.drawLine(155, 130, 141, 158, 0x0841);
  for (int st = 1; st <= 5; st++) {
    int sy = 130 + st * 4, sx = 148 - st * 2;
    spr.drawFastHLine(sx, sy, 6, 0x0841);
  }

  uint32_t tf = ms % 18000UL;
  bool doorOpen = ((dayPhase == 1 || dayPhase == 2) && (tf < 1800UL || tf > 16200UL));

  spr.fillRect(154, 86, 6, 10, 0x8800); spr.drawRect(154, 86, 6, 10, 0x0841);
  int sm = (ms / 180) % 10;
  spr.fillRect(156, 81 - sm, 3, 3, 0xDEFB);
  spr.fillRect(159, 75 - sm, 4, 3, 0xFFFF);

  spr.drawLine(188, 104, 206, 92, 0x2965);
  spr.drawLine(188, 105, 206, 93, 0x0841);

  spr.fillRect(146, 104, 42, 26, 0xDEFB); spr.drawRect(146, 104, 42, 26, 0x0841);
  drawPixelRoof(142, 104, 50, 16, (season == 0) ? 0xFFFF : 0xB800, season == 0);
  spr.fillRect(152, 111, 9, 10, beamOn ? 0xFFE0 : 0x3A6E); spr.drawRect(152, 111, 9, 10, 0x0841);
  spr.fillRect(172, 113, 9, 17, doorOpen ? 0xFFE0 : 0x6283); spr.drawRect(172, 113, 9, 17, 0x0841);
  spr.drawCircle(166, 118, 3, 0xE041);

  int mx = 212;
  for (int s = 0; s < 5; s++) {
    int sy = 64 + s * 13, sw = 15 + s;
    spr.fillRect(mx - sw / 2, sy, sw, 13, (s % 2 == 0) ? 0xE041 : 0xFFFF);
    spr.drawRect(mx - sw / 2, sy, sw, 13, 0x0841);
  }
  spr.fillRect(mx - 10, 61, 20, 3, 0x0841);
  spr.fillRect(mx - 6, 48, 12, 13, beamOn ? 0xFFE0 : 0x8DFD); spr.drawRect(mx - 6, 48, 12, 13, 0x0841);

  if (beamOn) {
    float ang = sinf(ms / 1500.0f) * 0.45f;
    int bx2 = 10, by2 = 76 + (int)(ang * 90);
    spr.drawLine(mx - 6, 54, bx2, by2 - 14, 0xFFE0);
    spr.drawLine(mx - 6, 54, bx2, by2 + 14, 0xFFE0);
    spr.drawLine(mx - 6, 54, bx2, by2, 0xFFF0);
  }
  drawPixelRoof(mx - 8, 48, 16, 10, (season == 0) ? 0xFFFF : 0xE041, season == 0);

  int wingF = (ms / 220) % 2;
  int walkF = (ms / 240) % 2;
  if (dayPhase == 1 || dayPhase == 2) {
    if (tf < 1500UL) {
      float k = tf / 1500.0f;
      int px = 176 - (int)(k * 28);
      drawSprite16(&spr_person[walkF][0][0], 12, 18, px, 114, 2, true);
    } else if (tf < 3000UL) {
      float k = (tf - 1500UL) / 1500.0f;
      int px = 148 - (int)(k * 16);
      int py = 114 + (int)(k * 28);
      drawSprite16(&spr_person[walkF][0][0], 12, 18, px, py, 2, true);
    } else if (tf < 4200UL) {
      float k = (tf - 3000UL) / 1200.0f;
      int px = 132 - (int)(k * 54);
      drawSprite16(&spr_person[walkF][0][0], 12, 18, px, 142, 2, true);
    } else if (tf < 13800UL) {
      drawSprite16(&spr_person[0][0][0], 12, 18, 78, 142, 2, true);
      spr.drawLine(69, 146, 50, 134, 0x7A21);
      if (tf < 10800UL) {
        spr.drawFastVLine(50, 134, 30, 0xFFFF);
      } else {
        float pull = (tf - 10800UL) / 3000.0f;
        int fishY = 164 - (int)(pull * 28);
        spr.drawFastVLine(50, 134, max(2, fishY - 134), 0xFFFF);
        drawSprite16(&spr_fish_jump[0][0], 10, 6, 50, fishY, 2, false);
      }
    } else if (tf < 15000UL) {
      float k = (tf - 13800UL) / 1200.0f;
      int px = 78 + (int)(k * 54);
      drawSprite16(&spr_person[walkF][0][0], 12, 18, px, 142, 2, false);
    } else if (tf < 16500UL) {
      float k = (tf - 15000UL) / 1500.0f;
      int px = 132 + (int)(k * 16);
      int py = 142 - (int)(k * 28);
      drawSprite16(&spr_person[walkF][0][0], 12, 18, px, py, 2, false);
    } else {
      float k = (tf - 16500UL) / 1500.0f;
      int px = 148 + (int)(k * 28);
      drawSprite16(&spr_person[walkF][0][0], 12, 18, px, 114, 2, false);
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
      spr.fillRect(lx + 16, 186, 4, 4, 0xFFE0);
      for (int dx = 0; dx < 12; dx++) spr.drawFastVLine(lx + 20 + dx, 187 - dx / 4, 3 + dx / 2, 0xFFE0);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.5Б ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.6А-1 ИЗ 25: БИОМ 8 (ДЕРЕВНЯ — СПРАЙТЫ И ПОСТРОЙКИ)
// =========================================================================
const uint8_t spr_cow[2][15][24] PROGMEM = {
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,7,1,0,1,7,1,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,2,2,1,0,0},
    {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,2,1,2,2,2,2,1,0},
    {0,0,1,2,2,4,4,4,2,2,2,4,4,2,2,2,2,2,2,14,14,1,0,0},
    {0,1,2,2,4,4,4,4,2,2,4,4,4,4,2,2,2,2,2,14,1,1,0,0},
    {1,8,2,2,2,4,4,2,2,2,2,4,4,2,2,2,2,1,1,1,0,0,0,0},
    {1,8,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0,0,0,0,0},
    {1,4,1,2,2,2,2,2,14,14,14,2,2,2,2,1,0,0,0,0,0,0,0,0},
    {1,4,1,2,2,1,1,1,14,14,14,1,1,2,2,1,0,0,0,0,0,0,0,0},
    {0,1,0,1,2,2,1,0,0,1,1,1,0,0,1,2,2,1,0,0,0,0,0,0},
    {0,0,0,1,2,2,1,0,0,0,0,0,0,0,1,2,2,1,0,0,0,0,0,0},
    {0,0,0,1,4,4,1,0,0,0,0,0,0,0,1,4,4,1,0,0,0,0,0,0},
    {0,0,0,1,1,1,1,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,7,1,0,1,7,1,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,2,2,1,0,0},
    {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,2,1,2,2,2,2,1,0},
    {0,0,1,2,2,4,4,4,2,2,2,4,4,2,2,2,2,2,2,14,14,1,0,0},
    {0,1,2,2,4,4,4,4,2,2,4,4,4,4,2,2,2,2,2,14,1,1,0,0},
    {1,8,2,2,2,4,4,2,2,2,2,4,4,2,2,2,2,1,1,1,0,0,0,0},
    {1,8,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0,0,0,0,0},
    {0,1,8,2,2,2,2,2,14,14,14,2,2,2,2,1,0,0,0,0,0,0,0,0},
    {0,1,4,1,2,1,1,1,14,14,14,1,1,2,1,0,0,0,0,0,0,0,0,0},
    {0,1,4,1,2,2,1,0,0,1,1,1,0,1,2,2,1,0,0,0,0,0,0,0},
    {0,0,1,1,2,2,1,0,0,0,0,0,0,1,2,2,1,0,0,0,0,0,0,0},
    {0,0,1,4,4,1,0,0,0,0,0,0,0,0,1,4,4,1,0,0,0,0,0,0},
    {0,0,1,1,1,1,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_cow_sleep[11][24] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,7,1,0,1,7,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,2,2,1,0,0},
  {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,1,0},
  {0,0,1,2,2,4,4,4,2,2,2,4,4,2,2,2,1,2,2,14,14,1,0,0},
  {0,1,2,2,4,4,4,4,2,2,4,4,4,4,2,2,2,2,2,14,1,1,0,0},
  {1,8,2,2,2,4,4,2,2,2,2,4,4,2,2,2,2,1,1,1,0,0,0,0},
  {1,8,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0,0,0,0,0},
  {0,1,4,1,2,2,2,2,14,14,14,2,2,2,2,1,0,0,0,0,0,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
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

  spr.fillRect(88, 94, 2, 50, 0x5A23);
  spr.fillRect(150, 94, 2, 50, 0x5A23);
  spr.drawLine(88, 96, 150, 96, 0x2965);
  spr.drawLine(150, 96, 174, 106, 0x2965);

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
    int bx = 119 + (int)roundf(cosf(a) * 32.0f), by = 78 + (int)roundf(sinf(a) * 32.0f);
    spr.drawLine(119, 78, bx, by, 0x0841);
    spr.drawLine(119 + 1, 78, bx + 1, by, 0x8A22);
  }

  spr.fillRect(160, 106, 56, 38, 0x9B26); spr.drawRect(160, 106, 56, 38, 0x0841);
  spr.fillRect(198, 84, 7, 16, 0x632C); spr.drawRect(198, 84, 7, 16, 0x0841);
  int vSm = (ms / 190) % 10;
  spr.fillRect(200, 79 - vSm, 3, 3, 0xDEFB);
  drawPixelRoof(154, 106, 68, 20, (season == 0) ? 0xFFFF : 0x6283, season == 0);
  spr.fillRect(166, 118, 14, 26, 0xDEFB);
  spr.fillRect(168, 120, 10, 24, 0x41A1);
  spr.fillRect(165, 142, 16, 3, 0x7A21);
  spr.fillRect(182, 114, 14, 14, 0xDEFB);
  spr.fillRect(184, 116, 10, 10, lampsOn ? 0xFFE0 : 0x3A6E); spr.drawRect(184, 116, 10, 10, 0x0841);
  spr.fillRect(197, 114, 14, 14, 0xDEFB);
  spr.fillRect(199, 116, 10, 10, lampsOn ? 0xFFE0 : 0x3A6E); spr.drawRect(199, 116, 10, 10, 0x0841);

  uint16_t t1 = (season == 0) ? 0xFFFF : (season == 1) ? 0x6F2A : (season == 2) ? 0x2545 : 0xE3C2;
  uint16_t t2 = (season == 0) ? 0xCE7F : (season == 1) ? 0x4EC7 : (season == 2) ? 0x1C84 : 0xB382;
  drawPixelTree(228, 144, t1, t2);
  drawPixelBush(6, 144, t1, season == 0, 0xFFE0);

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
      if (season == 2 || season == 3) drawPixelPumpkin(gx + 6, 157);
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
// НАЧАЛО БЛОКА 22.6А-2 ИЗ 25: БИОМ 8 (АНИМАЦИЯ КОРОВЫ, СОБАКИ И НЛО)
// =========================================================================
const uint8_t spr_dog_sleep[8][14] PROGMEM = {
  {0,0,0,0,0,0,0,0,1,1,0,1,1,0},
  {0,0,1,1,1,1,1,1,8,8,1,8,8,1},
  {0,1,8,8,9,8,8,8,8,8,8,8,8,1},
  {1,8,8,9,8,8,8,8,1,1,8,8,1,0},
  {1,8,8,8,8,8,8,8,8,8,8,1,1,0},
  {1,8,8,8,8,8,1,1,1,2,2,2,1,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

  int stepF = (ms / 200) % 2;
  if (dayPhase == 1) {
    // УТРО: Корова выходит из открытых ворот амбара на луг, пасётся и возвращается обратно
    int dogX = 104 + (int)(sinf(ms / 1800.0f) * 24);
    drawSprite16(&spr_dog[stepF][0][0], 16, 11, dogX, 180, 2, cosf(ms / 1800.0f) < 0);

    uint32_t tm = ms % 16000UL;
    if (tm < 4000UL) {
      float k = tm / 4000.0f;
      int cx = 55 + (int)(k * 127);
      if (cx < 78) spr.fillRect(46, 115, 18, 28, 0x1082);
      drawSprite16(&spr_cow[stepF][0][0], 24, 15, cx, 144 + (int)(k * 34), 2, false);
    } else if (tm < 11500UL) {
      drawSprite16(&spr_cow[0][0][0], 24, 15, 182, 178 + (((tm / 600) % 2 == 0) ? 1 : 0), 2, true);
    } else if (tm < 15500UL) {
      float k = (tm - 11500UL) / 4000.0f;
      int cx = 182 - (int)(k * 127);
      if (cx < 78) spr.fillRect(46, 115, 18, 28, 0x1082);
      drawSprite16(&spr_cow[stepF][0][0], 24, 15, cx, 178 - (int)(k * 34), 2, true);
    }
  } else if (dayPhase == 2) {
    // ДЕНЬ: Корова выходит из ворот на луг -> прилетает НЛО -> луч затягивает корову внутрь тарелки
    uint32_t tc = ms % 15000UL;
    int cowX = 182, cowY = 178;
    bool cowVisible = false;
    bool cowWalking = false;
    bool cowFaceLeft = false;
    int ufoX = -40, ufoY = 54;
    bool beam = false;
    bool dogBark = false;

    if (tc < 3500UL) {
      float k = tc / 3500.0f;
      cowX = 55 + (int)(k * 127);
      cowY = 144 + (int)(k * 34);
      if (cowX < 78) spr.fillRect(46, 115, 18, 28, 0x1082);
      cowVisible = true;
      cowWalking = true;
    } else if (tc < 5200UL) {
      cowVisible = true;
    } else if (tc < 7700UL) {
      cowVisible = true; cowFaceLeft = true;
      float k = (tc - 5200UL) / 2500.0f;
      ufoX = -30 + (int)(k * (cowX + 30));
      dogBark = true;
    } else if (tc < 11500UL) {
      ufoX = cowX; beam = true; dogBark = true; cowFaceLeft = true;
      float k = (tc - 7700UL) / 3800.0f;
      cowY = 178 - (int)(k * 116);
      cowVisible = (cowY > 64);
    } else {
      float k = (tc - 11500UL) / 3500.0f;
      ufoX = cowX + (int)(k * 110);
      dogBark = true;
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
    if (cowVisible) drawSprite16(&spr_cow[cowWalking ? stepF : 0][0][0], 24, 15, cowX, cowY, 2, cowFaceLeft);
    if (ufoX > -35 && ufoX < 280) drawUfoAlien(ufoX, ufoY + (int)(sinf(ms / 300.0f) * 3), 2, ms);
  } else if (dayPhase == 3) {
    // ВЕЧЕР: Прилетает НЛО -> возвращает корову на луг -> улетает -> корова уходит в амбар
    uint32_t te = ms % 15000UL;
    int cowX = 182, cowY = 66;
    bool cowVisible = false;
    bool cowWalking = false;
    int ufoX = -40, ufoY = 54;
    bool beam = false;
    bool dogBark = false;

    if (te < 1200UL) {
    } else if (te < 3800UL) {
      float k = (te - 1200UL) / 2600.0f;
      ufoX = 270 - (int)(k * (270 - cowX));
      dogBark = true;
    } else if (te < 7600UL) {
      ufoX = cowX; beam = true; cowVisible = true; dogBark = true;
      float k = (te - 3800UL) / 3800.0f;
      cowY = 66 + (int)(k * 112);
    } else if (te < 10500UL) {
      float k = (te - 7600UL) / 2900.0f;
      ufoX = cowX - (int)(k * 225);
      cowVisible = true; cowY = 178; dogBark = true;
    } else if (te < 14200UL) {
      float k = (te - 10500UL) / 3700.0f;
      cowX = 182 - (int)(k * 127);
      cowY = 178 - (int)(k * 34);
      if (cowX < 78) spr.fillRect(46, 115, 18, 28, 0x1082);
      cowVisible = true;
      cowWalking = true;
    }

    int dogX = dogBark ? (126 + (int)(sinf(ms / 120.0f) * 4)) : (116 + (int)(sinf(ms / 1500.0f) * 16));
    int dogJump = dogBark ? abs((int)(sinf(ms / 110.0f) * 5)) : 0;
    bool dogFaceLeft = dogBark ? false : (cosf(ms / 1500.0f) < 0);
    bool dogMoving = (dogBark || fabsf(cosf(ms / 1500.0f)) > 0.12f);
    drawSprite16(&spr_dog[dogMoving ? stepF : 0][0][0], 16, 11, dogX, 180 - dogJump, 2, dogFaceLeft);
    if (dogBark && ((ms / 180) % 2 == 0)) {
      spr.drawLine(dogX + 18, 168 - dogJump, dogX + 24, 164 - dogJump, 0xFFFF);
      spr.drawLine(dogX + 19, 173 - dogJump, dogX + 25, 173 - dogJump, 0xFFE0);
    }
    if (beam) {
      for (int dy = 0; dy < 118; dy += 2) spr.drawFastHLine(ufoX - 4 - dy / 6, ufoY + 12 + dy, 8 + dy / 3, 0x5E7F);
    }
    if (cowVisible) drawSprite16(&spr_cow[cowWalking ? stepF : 0][0][0], 24, 15, cowX, cowY, 2, true);
    if (ufoX > -35 && ufoX < 280) drawUfoAlien(ufoX, ufoY + (int)(sinf(ms / 300.0f) * 3), 2, ms);
  } else {
    // НОЧЬ: будка со спящим пиксельным псом и спящая корова
    spr.fillRect(131, 142, 20, 18, 0x5A23);
    spr.drawRect(131, 142, 20, 18, 0xFFE0);
    drawSprite16(&spr_dog_sleep[0][0], 14, 8, 141, 153, 1, false);

    int zOff = (ms / 350) % 7;
    spr.drawFastHLine(154, 139 - zOff, 4, 0x5E7F);
    spr.drawLine(157, 139 - zOff, 154, 142 - zOff, 0x5E7F);
    spr.drawFastHLine(154, 142 - zOff, 4, 0x5E7F);

    drawSprite16(&spr_cow_sleep[0][0], 24, 11, 92, 142, 2, false);
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.6А-2 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 22.6Б-1 ИЗ 25: БИОМ 9 (ЛЕСНАЯ ПОЛЯНА — СПРАЙТЫ И ФОН)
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

const uint8_t spr_fox_walk[2][12][18] PROGMEM = {
  {
    {0,0,0,0,0,0,0,0,0,0,0,1,1,0,1,1,0,0},
    {0,0,0,0,0,0,0,0,0,0,1,6,6,1,6,6,1,0},
    {0,0,0,0,0,0,0,0,0,0,1,6,6,6,6,6,1,0},
    {0,1,1,1,0,0,0,0,0,0,1,6,1,6,6,2,1,1},
    {1,2,2,6,1,1,1,1,1,1,1,6,6,6,2,2,2,1},
    {1,2,6,6,6,6,6,6,6,6,6,6,6,2,2,1,1,0},
    {0,1,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0,0},
    {0,0,1,1,6,6,6,6,6,6,6,6,6,1,0,0,0,0},
    {0,0,0,0,1,6,1,0,0,0,1,6,1,0,0,0,0,0},
    {0,0,0,0,1,6,1,0,0,0,1,6,1,0,0,0,0,0},
    {0,0,0,0,1,4,1,0,0,0,1,4,1,0,0,0,0,0},
    {0,0,0,0,1,1,1,0,0,0,1,1,1,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,0,1,1,0,1,1,0,0},
    {0,0,0,0,0,0,0,0,0,0,1,6,6,1,6,6,1,0},
    {0,0,0,0,0,0,0,0,0,0,1,6,6,6,6,6,1,0},
    {1,1,1,0,0,0,0,0,0,0,1,6,1,6,6,2,1,1},
    {1,2,6,1,1,1,1,1,1,1,1,6,6,6,2,2,2,1},
    {1,2,6,6,6,6,6,6,6,6,6,6,6,2,2,1,1,0},
    {0,1,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0,0},
    {0,0,1,1,6,6,6,6,6,6,6,6,6,1,0,0,0,0},
    {0,0,0,1,6,1,0,0,0,0,0,1,6,1,0,0,0,0},
    {0,0,1,6,1,0,0,0,0,0,0,0,1,6,1,0,0,0},
    {0,0,1,4,1,0,0,0,0,0,0,0,1,4,1,0,0,0},
    {0,0,1,1,1,0,0,0,0,0,0,0,1,1,1,0,0,0}
  }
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

  uint16_t mLight = isNight ? 0x2967 : 0x6C14;
  uint16_t mDark  = isNight ? 0x18E4 : 0x4A8B;
  uint16_t mSnow  = isNight ? 0x8C7B : 0xFFFF;
  drawPixelMountain(56, 76, 98, 134, mLight, mDark, mSnow);
  drawPixelMountain(184, 72, 104, 134, mLight, mDark, mSnow);
  drawPixelMountain(120, 56, 128, 134, mLight, mDark, mSnow);

  uint16_t pineCol = (season == 0) ? 0x1544 : 0x1C84;
  uint16_t leaf1   = (season == 0) ? 0xEFDF : (season == 1) ? 0x6F2A : (season == 2) ? 0x2EE6 : 0xE321;
  uint16_t leaf2   = (season == 0) ? 0xCE7F : (season == 1) ? 0xFB38 : (season == 2) ? 0x4EC7 : 0xFFE0;

  drawPixelPineTree(14, 138, 42, pineCol, season == 0);
  drawPixelTree(36, 138, leaf1, leaf2);
  drawPixelPineTree(60, 136, 36, pineCol, season == 0);
  drawPixelTree(82, 136, leaf1, leaf2);

  drawPixelTree(158, 136, leaf1, leaf2);
  drawPixelPineTree(180, 136, 36, pineCol, season == 0);
  drawPixelTree(204, 138, leaf1, leaf2);
  drawPixelPineTree(226, 138, 42, pineCol, season == 0);

  uint16_t meadowCol = (season == 0) ? 0xEFDF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2545 : 0xB382;
  spr.fillRect(0, 134, 240, 106, meadowCol);

  drawPixelBush(16, 144, leaf1, season == 0, 0xFFE0);
  drawPixelBush(48, 142, pineCol, season == 0, 0);
  drawPixelBush(76, 140, leaf1, season == 0, 0xFB38);
  drawPixelBush(164, 140, leaf1, season == 0, 0xFFE0);
  drawPixelBush(192, 142, pineCol, season == 0, 0);
  drawPixelBush(224, 144, leaf1, season == 0, 0xFB38);
  drawPixelBush(222, 198, leaf1, season == 0, 0xFB38);

  drawPixelRock(36, 166, 18, 7, season == 0);
  drawPixelRock(54, 168, 12, 5, season == 0);

  drawPixelStump(28, 196, season == 0);
  if (season != 0) {
    drawPixelMushroom(40, 196, true);
    drawPixelMushroom(48, 198, false);
    drawPixelMushroom(198, 212, true);
  }
  for (int gx = 30; gx <= 214; gx += 28) {
    drawPixelGrassTuft(gx, 226 + (gx % 10), season);
    drawPixelGrassTuft(gx + 10, 152 + (gx % 8), season);
  }

  uint16_t pondC = isNight ? 0x0969 : 0x2C7A;
  for (int dy = -11; dy <= 11; dy++) {
    int w = (int)(sqrtf(121 - dy * dy) * 3.1f) + ((dy * 5) % 4);
    spr.drawFastHLine(184 - w, 162 + dy, w * 2, pondC);
    spr.drawPixel(184 - w, 162 + dy, 0x0841);
    spr.drawPixel(184 + w, 162 + dy, 0x0841);
  }
  spr.drawFastHLine(170, 160, 22, 0x5E7F);
  spr.drawFastHLine(176, 166, 18, 0x5E7F);
  drawPixelReed(215, 163, 14);
  drawPixelReed(221, 165, 11);

  uint32_t tb = ms % 14000;
  if (tb < 7000 && !isNight) {
    int bx = -16 + (int)((tb * 270) / 7000);
    drawSprite16(&spr_bird[0][0], 9, 7, bx, 38 + (int)(sinf(ms / 400.0f) * 3), 2, false);
  }

  drawSprite16(&spr_campfire[0][0], 12, 6, 120, 192, 2, false);
  if (dayPhase == 3) drawPixelFireplaceFire(120, 174, ms);
  else if (dayPhase == 0) {
    spr.fillRect(116, 189, 3, 3, 0xE041); spr.fillRect(122, 190, 3, 3, 0xFD20);
  }
// =========================================================================
// КОНЕЦ БЛОКА 22.6Б-1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.6Б-2 ИЗ 25: БИОМ 9 (ЛЕСНАЯ ПОЛЯНА — АНИМАЦИЯ ЗВЕРЕЙ)
// =========================================================================
  int walkF = (ms / 180) % 2;
  if (dayPhase == 1) {
    uint32_t td = ms % 16000UL;
    if (td < 4500UL) {
      int dx = -28 + (int)((td * 150UL) / 4500UL);
      drawSprite16(&spr_deer[0][0], 18, 16, dx, 146 + (((td / 200) % 2 == 0) ? 1 : 0), 3, false);
    } else if (td < 11000UL) {
      int drinkBow = ((td / 900) % 2 == 0) ? 2 : 0;
      drawSprite16(&spr_deer[0][0], 18, 16, 122, 146 + drinkBow, 3, false);
    } else {
      int dx = 122 - (int)(((td - 11000UL) * 150UL) / 5000UL);
      drawSprite16(&spr_deer[0][0], 18, 16, dx, 146 + (((td / 200) % 2 == 0) ? 1 : 0), 3, true);
    }
  } else if (dayPhase == 2) {
    uint32_t tf = ms % 15000UL;
    if (tf < 4000UL) {
      int fx = -26 + (int)((tf * 90UL) / 4000UL);
      drawSprite16(&spr_fox_walk[walkF][0][0], 18, 12, fx, 152, 3, false);
    } else if (tf < 10500UL) {
      drawSprite16(&spr_fox_sit[0][0], 14, 15, 64, 148, 3, false);
    } else if (tf < 14500UL) {
      int fx = 64 - (int)(((tf - 10500UL) * 90UL) / 4000UL);
      drawSprite16(&spr_fox_walk[walkF][0][0], 18, 12, fx, 152, 3, true);
    }
    drawPixelBush(16, 174, leaf1, season == 0, 0xFFE0);

    uint32_t tr = (ms + 2000UL) % 14000UL;
    if (tr < 3500UL) {
      int bx = 262 - (int)((tr * 120UL) / 3500UL);
      int hop = abs((int)(sinf(ms / 140.0f) * 4));
      drawSprite16(&spr_bunny[0][0], 11, 12, bx, 164 - hop, 3, true);
    } else if (tr < 10000UL) {
      drawSprite16(&spr_bunny[0][0], 11, 12, 142, 164, 3, true);
    } else if (tr < 13500UL) {
      int bx = 142 + (int)(((tr - 10000UL) * 120UL) / 3500UL);
      int hop = abs((int)(sinf(ms / 140.0f) * 4));
      drawSprite16(&spr_bunny[0][0], 11, 12, bx, 164 - hop, 3, false);
    }

    uint32_t th = ms % 13000UL;
    if (th < 12000UL) {
      int hx = -20 + (int)((th * 280UL) / 12000UL);
      drawSprite16(&spr_hedgehog[0][0], 12, 8, hx, 216, 3, false);
    }
  } else if (dayPhase == 3) {
    drawPixelBush(18, 182, leaf1, season == 0, 0xFFE0);
    drawSprite16(&spr_fox_sit[0][0], 14, 15, 68, 176, 3, false);
    drawSprite16(&spr_bunny[0][0], 11, 12, 172, 178, 3, true);
    drawSprite16(&spr_hedgehog[0][0], 12, 8, 156, 216, 3, false);
  } else {
    drawPixelBush(18, 182, leaf1, season == 0, 0xFFE0);
    drawSprite16(&spr_fox_sleep[0][0], 16, 8, 72, 184, 3, false);

    // Спящий зайчик клубочком у куста
    spr.fillCircle(172, 193, 6, 0xFFFF);
    spr.drawCircle(172, 193, 6, 0x0841);
    spr.fillRect(174, 187, 7, 3, 0xFFFF); spr.drawRect(174, 187, 7, 3, 0x0841);
    spr.drawFastHLine(169, 192, 2, 0x0841);
    spr.drawPixel(167, 193, 0xFB38);

    drawSprite16(&spr_hedgehog[0][0], 12, 8, 156, 216, 3, false, 4, 0x9CF3);
    spr.fillRect(165, 213, 4, 3, 0xC444);

    int zOff = (ms / 380) % 8;
    spr.drawFastHLine(176, 170 - zOff, 4, 0x5E7F);
    spr.drawLine(179, 170 - zOff, 176, 173 - zOff, 0x5E7F);
    spr.drawFastHLine(176, 173 - zOff, 4, 0x5E7F);

    for (int i = 0; i < 6; i++) {
      int fx = 40 + ((i * 31 + (int)(sinf(ms / 800.0f + i) * 12)) % 160);
      int fy = 90 + ((i * 23) % 70);
      spr.fillCircle(fx, fy, 1, 0x6300);
      spr.drawPixel(fx, fy, 0xFFE0);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.6Б-2 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.7А ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 10: КОСМОС — ЧАСТЬ 1)
// =========================================================================
const uint8_t spr_astronaut[2][18][14] PROGMEM = {
  {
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
  },
  {
    {0,1,1,0,1,1,1,1,1,0,0,1,1,0},
    {1,2,2,1,2,2,2,2,2,1,1,2,1,0},
    {1,2,2,1,10,10,10,2,2,1,2,1,0,0},
    {1,2,1,2,10,10,10,2,2,1,2,1,0,0},
    {1,2,1,2,2,2,2,2,2,1,2,1,0,0},
    {0,1,1,1,1,1,1,1,1,1,2,1,0,0},
    {0,0,1,2,2,5,2,11,2,2,1,0,0,0},
    {0,0,1,2,2,2,2,2,2,1,0,0,0,0},
    {0,0,1,2,2,2,2,2,2,1,0,0,0,0},
    {0,0,1,2,2,2,2,2,2,1,0,0,0,0},
    {0,0,1,2,2,2,2,2,2,1,0,0,0,0},
    {0,0,0,1,2,2,1,2,2,1,0,0,0,0},
    {0,0,0,1,2,2,1,2,2,1,0,0,0,0},
    {0,0,0,1,2,2,1,2,2,1,0,0,0,0},
    {0,0,0,1,3,3,1,3,3,1,0,0,0,0},
    {0,0,1,3,3,3,1,3,3,3,1,0,0,0},
    {0,0,1,1,1,1,1,1,1,1,1,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_lunar_rover[12][22] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,5,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0},
  {0,0,0,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,0,0,0},
  {0,0,1,11,10,11,10,11,10,1,0,0,0,1,10,10,10,2,1,0,0,0},
  {0,0,1,11,10,11,10,11,10,1,1,1,1,1,10,10,10,2,1,1,0,0},
  {0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,7,1,0},
  {1,2,2,7,7,2,2,2,2,2,2,2,2,2,2,2,2,2,2,7,1,0},
  {1,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,1,0},
  {0,1,1,1,1,0,0,0,1,1,1,1,0,0,0,1,1,1,1,0,0,0},
  {0,1,4,2,4,1,0,1,4,2,4,1,0,1,4,2,4,1,0,0,0,0},
  {0,1,4,4,4,1,0,1,4,4,4,1,0,1,4,4,4,1,0,0,0,0},
  {0,0,1,1,1,0,0,0,1,1,1,0,0,0,1,1,1,0,0,0,0,0}
};

const uint8_t spr_satellite[9][18] PROGMEM = {
  {0,1,1,1,1,1,0,0,1,1,0,0,1,1,1,1,1,0},
  {1,11,10,11,10,11,1,1,2,2,1,1,11,10,11,10,11,1},
  {1,11,10,11,10,11,1,3,7,7,3,1,11,10,11,10,11,1},
  {1,11,10,11,10,11,1,3,2,2,3,1,11,10,11,10,11,1},
  {0,1,1,1,1,1,0,0,1,5,1,0,1,1,1,1,1,0},
  {0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,1,5,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawSpacePlanet(int cx, int cy, uint8_t kind) {
  int r = 16;
  uint16_t cMain = 0xFDE8, cBand = 0xFD20, cSpot = 0xFFFF;
  if (kind == 1)      { cMain = 0x1B5B; cBand = 0x2EE6; cSpot = 0xFFFF; }
  else if (kind == 2) { cMain = 0xD242; cBand = 0x8A22; cSpot = 0xFFFF; }
  else if (kind == 3) { cMain = 0xE5A5; cBand = 0x9B26; cSpot = 0xE041; }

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
  if (kind == 0) {
    for (int dx = -30; dx <= 30; dx++) {
      int ry = (int)(sqrtf(max(0.0f, 1.0f - (dx * dx) / 900.0f)) * 5.0f);
      if (abs(dx) > r - 2 || ry > 0) {
        spr.drawPixel(cx + dx, cy + ry, 0xFFE0);
        spr.drawPixel(cx + dx, cy + ry + 1, 0xFD20);
      }
    }
  }
}

void drawSpaceDistantMoon(int cx, int cy) {
  int r = 9;
  for (int dy = -r; dy <= r; dy++) {
    int hw = (int)sqrtf((float)(r * r - dy * dy));
    spr.drawFastHLine(cx - hw, cy + dy, hw * 2, 0xDEFB);
    if (hw > 2) spr.drawFastHLine(cx + 1, cy + dy, hw - 1, 0xAD55);
    spr.drawPixel(cx - hw, cy + dy, 0x0841);
    spr.drawPixel(cx + hw, cy + dy, 0x0841);
  }
  spr.fillRect(cx - 4, cy - 3, 3, 3, 0x9CF3);
  spr.fillRect(cx + 2, cy + 2, 2, 2, 0x6B4D);
}

void drawSpaceStation(int x0, int baseY, bool lightsOn, bool airlockOpen) {
  spr.fillRect(x0, baseY - 22, 54, 22, 0xAD55); spr.drawRect(x0, baseY - 22, 54, 22, 0x0841);
  spr.fillRect(x0 + 6, baseY - 28, 42, 6, 0xDEFB); spr.drawRect(x0 + 6, baseY - 28, 42, 6, 0x0841);
  spr.drawFastVLine(x0 + 27, baseY - 38, 10, 0x0841);
  spr.fillRect(x0 + 6, baseY - 44, 42, 6, 0x1B5B); spr.drawRect(x0 + 6, baseY - 44, 42, 6, 0x0841);
  spr.drawFastHLine(x0 + 7, baseY - 41, 40, 0x5E7F);
  spr.fillRect(x0 + 6, baseY - 16, 10, 16, airlockOpen ? 0xFFE0 : 0x39E7);
  spr.drawRect(x0 + 6, baseY - 16, 10, 16, 0x0841);
  uint16_t portCol = lightsOn ? 0xFFE0 : 0x2965;
  for (int i = 0; i < 3; i++) {
    int px = x0 + 21 + i * 10;
    spr.fillRect(px, baseY - 15, 7, 7, 0x0841);
    spr.fillRect(px + 1, baseY - 14, 5, 5, portCol);
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.7А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.7Б ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 10: КОСМОС — ЧАСТЬ 2)
// =========================================================================
void drawBiome10_Space(uint8_t hour, uint32_t ms) {
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool lightsOn = (isNight || dayPhase == 3);

  spr.fillScreen(0x0000);

  for (int i = 0; i < 64; i++) {
    int mx = (i * 19 + 8) % 236 + 2;
    int my = 155 - (mx * 135) / 240 + (((i * 13) % 28) - 14);
    if (my > 4 && my < 176) {
      uint16_t nebCol = (i % 3 == 0) ? 0x38C8 : ((i % 3 == 1) ? 0x1147 : 0x4A69);
      spr.drawPixel(mx, my, nebCol);
      if (i % 4 == 0) spr.drawPixel(mx + 1, my + 1, 0x5E7F);
    }
  }

  for (int i = 0; i < 56; i++) {
    int sx = (i * 59 + 13) % 236 + 2;
    int sy = (i * 37 + 19) % 176 + 4;
    uint16_t sc = ((ms / 300 + i) % 4 == 0) ? 0xFFE0 : (i % 5 == 0) ? 0x5E7F : 0xFFFF;
    spr.drawPixel(sx, sy, sc);
  }
  for (int k = 0; k < 10; k++) {
    int bx = (k * 67 + 28) % 224 + 8;
    int by = (k * 43 + 16) % 158 + 8;
    bool bright = ((ms / 420 + k) % 2 == 0);
    uint16_t sc = bright ? 0xFFFF : 0x5E7F;
    spr.drawPixel(bx, by, 0xFFE0);
    spr.drawPixel(bx - 1, by, sc); spr.drawPixel(bx + 1, by, sc);
    spr.drawPixel(bx, by - 1, sc); spr.drawPixel(bx, by + 1, sc);
  }

  uint32_t tComet = ms % 11000UL;
  if (tComet < 2600UL) {
    int cx = 250 - (int)((tComet * 280UL) / 2600UL);
    int cy = 18 + (int)((tComet * 95UL) / 2600UL);
    spr.fillRect(cx, cy, 2, 2, 0xFFFF);
    for (int t = 1; t <= 12; t++) {
      spr.drawPixel(cx + t * 2, cy - t, (t < 5) ? 0xFFE0 : ((t < 9) ? 0x5E7F : 0x38C8));
    }
  }

  uint8_t planetKind = (dayPhase == 1) ? 0 : (dayPhase == 2) ? 1 : (dayPhase == 3) ? 2 : 3;
  drawSpacePlanet(52, 48, planetKind);
  drawSpaceDistantMoon(196, 36);

  uint32_t tSat = (ms + 4500UL) % 14000UL;
  if (tSat < 12000UL) {
    int satX = 264 - (int)((tSat * 290UL) / 12000UL);
    int satY = 66 + (int)(sinf(ms / 800.0f) * 4);
    uint16_t ledC = ((ms / 250) % 2 == 0) ? 0xE041 : 0xFFE0;
    drawSprite16(&spr_satellite[0][0], 18, 9, satX, satY, 2, false, 5, ledC);
  }

  uint16_t surfMain = (dayPhase == 1) ? 0xC444 : (dayPhase == 2) ? 0x9CF3 : (dayPhase == 3) ? 0x9B26 : 0x39E7;
  uint16_t surfRim  = (dayPhase == 1) ? 0xFDE8 : (dayPhase == 2) ? 0xDEFB : (dayPhase == 3) ? 0xFD20 : 0x6B4D;
  spr.fillRect(0, 184, 240, 56, surfMain);
  spr.drawFastHLine(0, 184, 240, surfRim);
  spr.drawFastHLine(0, 185, 240, 0x0841);

  drawPixelRock(138, 212, 18, 6, false);
  drawPixelRock(48, 226, 26, 7, false);
  for (int k = 0; k < 18; k++) {
    int kx = (k * 41 + 9) % 232 + 4;
    int ky = 190 + (k * 17) % 44;
    spr.fillRect(kx, ky, 3, 2, surfRim);
    spr.drawPixel(kx, ky + 2, 0x0841);
  }

  uint16_t roverLed = isNight ? 0x1B5B : (((ms / 300) % 2 == 0) ? 0xE041 : 0xFFE0);
  drawSprite16(&spr_lunar_rover[0][0], 22, 12, 34, 174, 2, false, 5, roverLed);
  if (dayPhase == 3) {
    for (int dx = 0; dx < 18; dx++) spr.drawFastVLine(54 + dx, 173 - dx / 5, 2 + dx / 3, 0xFFE0);
  }

  spr.drawFastVLine(96, 148, 36, 0xDEFB);
  int wave = (int)(sinf(ms / 260.0f) * 2);
  spr.fillRect(97, 148 + wave, 16, 3, 0xFFFF);
  spr.fillRect(97, 151 + wave, 16, 3, 0x001F);
  spr.fillRect(97, 154 + wave, 16, 3, 0xF800);
  spr.drawRect(97, 148 + wave, 16, 9, 0x0841);

  bool airlockOpen = false;
  int astroX = 118, astroY = 168;
  int astroFrame = 0;
  bool astroFlip = false;
  bool astroVisible = false;
  int ufoX = -40, ufoY = 96;

  if (dayPhase == 1) {
    uint32_t tm = ms % 16000UL;
    int hop = (((ms / 180) % 2 == 0) ? 1 : 0);
    if (tm < 1500UL) {
      airlockOpen = true;
      float k = tm / 1500.0f;
      astroX = 188 - (int)(k * 64);
      astroY = 168 - hop;
      astroFlip = true;
      astroVisible = true;
    } else if (tm < 6000UL) {
      astroX = 124; astroY = 168; astroFlip = true; astroVisible = true;
      if (((ms / 260) % 2) == 0) spr.fillCircle(110, 164, 2, 0x5E7F);
    } else if (tm < 8500UL) {
      float k = (tm - 6000UL) / 2500.0f;
      astroX = 124 - (int)(k * 60);
      astroY = 168 - hop;
      astroFlip = true;
      astroVisible = true;
    } else if (tm < 12500UL) {
      astroX = 64; astroY = 168; astroFlip = true; astroVisible = true;
      if (((ms / 140) % 2) == 0) {
        spr.drawPixel(54, 174, 0xFFE0);
        spr.drawPixel(52, 171, 0xFD20);
        spr.drawPixel(56, 172, 0xFFFF);
      }
    } else if (tm < 15500UL) {
      float k = (tm - 12500UL) / 3000.0f;
      astroX = 64 + (int)(k * 124);
      astroY = 168 - hop;
      astroFlip = false;
      astroVisible = true;
      if (tm > 14200UL) airlockOpen = true;
    }
  } else if (dayPhase == 2) {
    uint32_t td = ms % 15000UL;
    int hop = (((ms / 180) % 2 == 0) ? 1 : 0);
    if (td < 2200UL) {
      if (td < 1200UL) airlockOpen = true;
      float k = td / 2200.0f;
      astroX = 188 - (int)(k * 64);
      astroY = 168 - hop;
      astroFlip = true;
      astroVisible = true;
    } else if (td < 5200UL) {
      astroX = 124; astroY = 168; astroFlip = true; astroVisible = true;
      float k = (td - 2200UL) / 3000.0f;
      ufoX = -30 + (int)(k * 154);
    } else if (td < 9800UL) {
      astroX = 124; astroY = 168; astroFlip = true; astroVisible = true;
      astroFrame = ((ms / 240) % 2);
      ufoX = 124;
    } else if (td < 12600UL) {
      astroX = 124; astroY = 168; astroFlip = false; astroVisible = true;
      float k = (td - 9800UL) / 2800.0f;
      ufoX = 124 + (int)(k * 150);
    } else if (td < 14600UL) {
      float k = (td - 12600UL) / 2000.0f;
      astroX = 124 + (int)(k * 64);
      astroY = 168 - hop;
      astroFlip = false;
      astroVisible = true;
      if (td > 13400UL) airlockOpen = true;
    }
  } else if (dayPhase == 3) {
    astroX = 124; astroY = 168; astroFlip = true; astroVisible = true;
  }

  drawSpaceStation(178, 184, lightsOn, airlockOpen);
  if (astroVisible) {
    drawSprite16(&spr_astronaut[astroFrame][0][0], 14, 18, astroX, astroY, 2, astroFlip);
  }
  if (isNight) {
    int zOff = (ms / 380) % 10;
    spr.drawFastHLine(204, 134 - zOff, 5, 0x5E7F);
    spr.drawLine(208, 134 - zOff, 204, 138 - zOff, 0x5E7F);
    spr.drawFastHLine(204, 138 - zOff, 5, 0x5E7F);
  }
  if (ufoX > -35 && ufoX < 280) {
    drawUfoAlien(ufoX, ufoY + (int)(sinf(ms / 300.0f) * 3), 2, ms);
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.7Б ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.8А ИЗ 25: ПРАЗДНИЧНЫЕ ОТКРЫТКИ 16-BIT (НОВЫЙ ГОД И РОЖДЕСТВО)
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

  spr.fillRect(116, 118, 124, 122, 0xDEFB); spr.drawRect(116, 118, 124, 122, 0x0841);
  spr.fillRect(82, 154, 158, 86, 0xFFFF);  spr.drawRect(82, 154, 158, 86, 0x0841);
  spr.fillRect(0, 198, 240, 42, 0xFFFF);
  drawPixelRock(146, 198, 16, 5, true);

  spr.fillRect(10, 186, 98, 20, 0xB800); spr.drawRect(10, 186, 98, 20, 0x0841);
  spr.drawFastHLine(11, 187, 96, 0xFFE0);
  for (int gx = 18; gx <= 96; gx += 16) {
    spr.fillRect(gx - 3, 192, 7, 7, 0x1C84);
    spr.fillRect(gx - 1, 194, 3, 3, 0xE041);
  }

  bool blink = ((ms / 350) % 2) == 0;
  drawSprite16(&spr_xmas_tree[0][0], 20, 25, 58, 148, 3, false, 5, blink ? 0xE041 : 0xFFE0);
  drawGiftBox(11, 172, 14, 14, 0x2545, 0xFFE0);
  drawGiftBox(84, 174, 16, 12, 0xE041, 0xFFE0);

  spr.fillRect(156, 76, 56, 44, 0x9B26); spr.drawRect(156, 76, 56, 44, 0x0841);
  for (int ly = 82; ly < 118; ly += 6) {
    spr.drawFastHLine(157, ly, 54, 0x6283);
    spr.fillRect(156, ly - 2, 3, 4, 0xC444);
    spr.fillRect(209, ly - 2, 3, 4, 0xC444);
  }
  spr.fillRect(196, 54, 7, 16, 0xB800); spr.drawRect(196, 54, 7, 16, 0x0841);
  spr.drawFastHLine(197, 59, 5, 0x6283); spr.drawFastHLine(197, 64, 5, 0x6283);
  int smY = 48 - ((ms / 180) % 12);
  spr.fillRect(198, smY, 4, 4, 0xDEFB); spr.fillRect(200, smY - 6, 5, 4, 0xFFFF);

  drawPixelRoof(148, 76, 72, 24, 0xFFFF, true);
  spr.fillRect(180, 62, 8, 8, 0xFFE0); spr.drawRect(180, 62, 8, 8, 0x6283);
  uint16_t garCols[3] = { 0xE041, 0xFFE0, 0x2EE6 };
  for (int gx = 152; gx <= 214; gx += 7) {
    uint16_t gc = garCols[((gx / 7) + (blink ? 1 : 0)) % 3];
    spr.fillRect(gx, 77, 3, 3, gc);
  }

  spr.fillRect(176, 90, 16, 30, 0xDEFB);
  spr.fillRect(178, 92, 12, 28, 0x5A23); spr.drawRect(178, 92, 12, 28, 0x0841);
  spr.drawCircle(184, 102, 3, 0x2EE6); spr.drawPixel(184, 99, 0xE041);
  spr.fillRect(182, 85, 4, 4, 0xFFE0);
  spr.fillRect(175, 119, 18, 3, 0x9CF3); spr.drawRect(175, 119, 18, 3, 0x0841);

  int winX[2] = { 162, 196 };
  for (int w = 0; w < 2; w++) {
    int wx = winX[w];
    spr.fillRect(wx - 2, 90, 14, 16, 0xDEFB);
    spr.fillRect(wx, 92, 10, 12, 0xFFE0); spr.drawRect(wx, 92, 10, 12, 0x0841);
    spr.drawFastVLine(wx + 5, 92, 12, 0x6283);
    spr.drawFastHLine(wx, 98, 10, 0x6283);
  }

  drawSprite16(&spr_snowman[0][0], 13, 18, 126, 180, 2, false);
  drawGiftBox(162, 186, 16, 12, 0xE041, 0xFFE0);
  drawGiftBox(180, 184, 18, 14, 0x1B5B, 0xFFFF);
  drawGiftBox(200, 186, 16, 12, 0x2EE6, 0xFFE0);
  drawGiftBox(218, 188, 14, 10, 0x7A5D, 0xFFE0);
  drawGiftBox(171, 173, 15, 11, 0xFD20, 0xFFFF);
  drawGiftBox(189, 172, 16, 12, 0xFB38, 0xFFE0);
  drawGiftBox(181, 162, 13, 10, 0xE041, 0xFFE0);

  uint32_t ts = ms % 11000;
  if (ts < 9000) {
    int sx = -55 + (int)((ts * 360) / 9000);
    int sy = 30 + (int)(sinf(ms / 450.0f) * 4);
    drawSprite16(&spr_santa_sleigh[0][0], 28, 11, sx, sy, 3, false);
    if (ts >= 4200 && ts < 8200) {
      float k = (ts - 4200) / 4000.0f;
      int dropX = 142 + (int)(k * 5);
      int dropY = 44 + (int)(k * 140);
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
    if (sx >= 154 && sx <= 214 && sy >= 74 && sy <= 122) continue;
    spr.fillRect(sx, sy, (i % 3 == 0) ? 2 : 1, (i % 3 == 0) ? 2 : 1, 0xFFFF);
  }
}

void drawNativityPerson(int cx, int yBot, int h, uint16_t robeCol, uint16_t trimCol, bool hasStaff) {
  int yHead = yBot - h;
  spr.drawCircle(cx, yHead + 4, 7, 0xFFE0);
  spr.fillTriangle(cx, yHead + 8, cx - 10, yBot, cx + 10, yBot, robeCol);
  spr.fillRect(cx - 6, yHead + 10, 12, h - 10, robeCol);
  spr.drawRect(cx - 6, yHead + 10, 12, h - 10, 0x0841);
  spr.drawFastVLine(cx - 2, yHead + 12, h - 13, trimCol);
  spr.drawFastVLine(cx + 2, yHead + 12, h - 13, trimCol);
  spr.fillCircle(cx, yHead + 5, 5, 0xFB38);
  spr.drawCircle(cx, yHead + 5, 5, 0x0841);
  spr.drawPixel(cx + 2, yHead + 4, 0x0841);
  if (hasStaff) {
    spr.drawFastVLine(cx + 11, yHead - 4, h + 4, 0x7A21);
    spr.drawFastVLine(cx + 12, yHead - 4, h + 4, 0x0841);
  }
}

void drawHoliday2_Christmas(uint8_t hour, uint32_t ms) {
  uint8_t dayPhase = getPostcardDayPhase(hour);
  drawPostcardSky(dayPhase, false, 0);

  spr.fillRect(0, 184, 240, 56, 0xFFFF); spr.drawFastHLine(0, 184, 240, 0x0841);

  int ex[4] = {20, 46, 194, 220};
  for (int i = 0; i < 4; i++) drawPixelPineTree(ex[i], 184, 62 - (i % 2) * 12, 0x1C84, true);

  spr.fillRect(72, 118, 6, 66, 0x6283); spr.drawRect(72, 118, 6, 66, 0x0841);
  spr.fillRect(162, 118, 6, 66, 0x6283); spr.drawRect(162, 118, 6, 66, 0x0841);
  drawPixelRoof(62, 120, 116, 38, 0x8A22, true);

  drawNativityPerson(92, 184, 34, 0x1B5B, 0x5E7F, false);
  drawNativityPerson(148, 184, 38, 0x7A21, 0xC444, true);

  spr.drawLine(109, 173, 131, 184, 0x7A21);
  spr.drawLine(131, 173, 109, 184, 0x7A21);
  spr.fillRect(108, 169, 24, 9, 0x7A21); spr.drawRect(108, 169, 24, 9, 0x0841);
  spr.fillRect(110, 166, 20, 4, 0xFFE0);
  spr.drawCircle(115, 164, 4, 0xFFE0);
  spr.fillCircle(115, 165, 3, 0xFB38);
  spr.fillRect(118, 164, 9, 4, 0xFFFF);

  drawSprite16(&spr_sheep[0][0], 12, 9, 58, 186, 2, false);
  drawSprite16(&spr_sheep[0][0], 12, 9, 182, 188, 2, true);

  int dy = (int)(sinf(ms / 600.0f) * 3);
  drawSprite16(&spr_seagull[(ms / 250) % 2][0][0], 12, 7, 84, 82 + dy, 2, false);
  drawSprite16(&spr_seagull[(ms / 250) % 2][0][0], 12, 7, 156, 80 - dy, 2, true);

  int r = 14 + ((ms / 250) % 4);
  spr.drawFastVLine(120, 40 - r, r * 2, 0xFFE0);
  spr.drawFastHLine(120 - r, 40, r * 2, 0xFFE0);
  spr.drawLine(120 - 8, 40 - 8, 120 + 8, 40 + 8, 0xFFF0);
  spr.drawLine(120 + 8, 40 - 8, 120 - 8, 40 + 8, 0xFFF0);
  spr.fillRect(117, 37, 7, 7, 0xFFFF);
}
// =========================================================================
// КОНЕЦ БЛОКА 22.8А ИЗ 25

// =========================================================================
// НАЧАЛО БЛОКА 22.8Б-1 ИЗ 25: ПРАЗДНИЧНЫЕ ОТКРЫТКИ (23 ФЕВ, 8 МАРТА, 1 МАЯ)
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
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(0xDEFB);
  u8g2_for_adafruit_gfx.setCursor(44, 114);
  u8g2_for_adafruit_gfx.print("23");
  u8g2_for_adafruit_gfx.setForegroundColor(0xD242);
  u8g2_for_adafruit_gfx.setCursor(74, 114);
  u8g2_for_adafruit_gfx.print("ФЕВРАЛЯ!");

  spr.fillRect(94, 188, 8, 34, 0x9CF3); spr.drawRect(94, 188, 8, 34, 0x0841);
  spr.fillRect(138, 188, 8, 34, 0x9CF3); spr.drawRect(138, 188, 8, 34, 0x0841);
  spr.fillRect(94, 188, 52, 8, 0x9CF3); spr.drawRect(94, 188, 52, 8, 0x0841);

  // Орёл-герб штаба Battle City
  spr.fillTriangle(120, 200, 108, 208, 132, 208, 0xFFE0);
  spr.fillRect(116, 204, 8, 12, 0xAD55);
  spr.fillRect(118, 207, 4, 5, 0xE041);
  spr.drawFastHLine(115, 217, 10, 0xFFE0);

  drawBattleCityTank(74, 164 + (int)(sinf(ms / 600.0f) * 14), false, 0x2EE6);
  drawBattleCityTank(176 + (int)(cosf(ms / 700.0f) * 20), 168, false, 0xFFE0);
  drawBattleCityTank(58 + (int)(sinf(ms / 800.0f) * 26), 42, true, 0xAD55);
  drawBattleCityTank(182, 44 + (int)(cosf(ms / 650.0f) * 14), true, 0xDEFB);

  spr.fillRect(73, 148 - ((ms / 18) % 26), 3, 5, 0xFFE0);
  spr.fillRect(181, 58 + ((ms / 18) % 26), 3, 5, 0xE041);
  if (((ms / 350) % 4) == 0) { spr.fillRect(114, 134, 12, 12, 0xFD20); spr.fillRect(117, 137, 6, 6, 0xFFE0); }
}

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

const uint8_t spr_cute_heart[11][17] PROGMEM = {
  {0,0,0,0,0,1,1,0,0,0,1,1,0,0,0,0,0},{0,1,1,0,1,14,14,1,0,1,14,14,1,0,1,1,0},
  {1,2,2,1,14,2,14,14,1,14,14,14,14,1,2,2,1},{1,2,10,1,14,14,14,14,14,14,14,14,14,1,10,2,1},
  {0,1,1,1,14,14,1,14,14,14,1,14,14,1,1,1,0},{0,0,0,1,14,14,14,14,5,14,14,14,14,1,0,0,0},
  {0,0,0,0,1,14,14,14,14,14,14,14,1,0,0,0,0},{0,0,0,0,0,1,14,14,14,14,14,1,0,0,0,0,0},
  {0,0,0,0,0,0,1,14,14,14,1,0,0,0,0,0,0},{0,0,0,0,0,0,0,1,14,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0}
};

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
  drawPixelCloud(54, 48, 0xFFFF, 0xFB38);
  drawPixelCloud(182, 42, 0xFFFF, 0xFB38);

  spr.fillRect(0, 158, 240, 82, 0x4EC7);
  spr.drawFastHLine(0, 158, 240, 0x0841);
  for (int x = 8; x < 236; x += 18) drawPixelGrassTuft(x, 224 - (x % 14), 1);

  int sway1 = (int)(sinf(ms / 480.0f) * 5);
  int sway2 = (int)(cosf(ms / 520.0f) * 5);
  drawSprite16(&spr_cute_flower[0][0], 15, 18, 46 + sway1, 166, 3, false, 14, 0xFB38);
  drawSprite16(&spr_cute_flower[0][0], 15, 18, 194 + sway2, 168, 3, true, 14, 0xFFFF);

  drawSprite16(&spr_big_gift[0][0], 16, 15, 106, 182, 2, false, 14, 0xFB38);
  drawSprite16(&spr_big_gift[0][0], 16, 15, 136, 186, 2, true, 14, 0x5E7F);

  int h1x = 84 + (int)(sinf(ms / 750.0f) * 22);
  int h1y = 66 + (int)(cosf(ms / 450.0f) * 6);
  int h2x = 158 + (int)(cosf(ms / 820.0f) * 22);
  int h2y = 54 + (int)(sinf(ms / 490.0f) * 6);
  drawSprite16(&spr_cute_heart[0][0], 17, 11, h1x, h1y, 2, false);
  drawSprite16(&spr_cute_heart[0][0], 17, 11, h2x, h2y, 2, true, 14, 0xE041);

  // Летящая весенняя бабочка
  int bx = 120 + (int)(sinf(ms / 600.0f) * 44);
  int by = 116 + (int)(cosf(ms / 400.0f) * 8);
  int flap = ((ms / 110) % 2 == 0) ? 5 : 2;
  spr.fillEllipse(bx - flap, by - 2, flap, 4, 0xFFE0);
  spr.fillEllipse(bx + flap, by - 2, flap, 4, 0xFFE0);
  spr.drawFastVLine(bx, by - 5, 8, 0x0841);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(0x0841);
  u8g2_for_adafruit_gfx.setCursor(77, 29); u8g2_for_adafruit_gfx.print("С 8 МАРТА!");
  u8g2_for_adafruit_gfx.setForegroundColor(0xFFE0);
  u8g2_for_adafruit_gfx.setCursor(75, 27); u8g2_for_adafruit_gfx.print("С 8 МАРТА!");
}

void drawHoliday5_May1(uint32_t ms) {
  spr.fillScreen(0x4DFD);
  drawPixelTree(28, 174, 0xFB38, 0xFDDC); drawPixelTree(212, 174, 0x35C6, 0x4EC7);
  spr.drawLine(144, 168, 178, 36, 0x6283);
  for (int i = 0; i < 64; i++) {
    int fx = 178 - i, fy = 38 + (i / 4) + (int)(sinf(ms / 350.0f + i * 0.12f) * 3);
    spr.drawFastVLine(fx, fy, 11, 0xFFFF); spr.drawFastVLine(fx, fy + 11, 11, 0x001F); spr.drawFastVLine(fx, fy + 22, 11, 0xE041);
  }
  int by = 155 - ((ms / 45) % 175);
  int sway = (int)(sinf(ms / 320.0f) * 4);
  drawPixelBalloon(78 + sway, by, 0xE041);
  drawPixelBalloon(96 - sway, by + 12, 0x3B9F);
  drawPixelBalloon(114 + sway, by + 4, 0xFFE0);

  spr.fillRect(0, 174, 240, 66, 0x4EC7);
  uint16_t coats[4] = {0x1B5B, 0xE041, 0x2EE6, 0xFB38};
  int walkF = (ms / 220) % 2;
  for (int p = 0; p < 4; p++) drawSprite16(&spr_person[walkF][0][0], 12, 18, 42 + p * 48, 170, 2, false, 11, coats[p]);

  spr.fillRect(62, 132, 66, 18, 0xE041); spr.drawRect(62, 132, 66, 18, 0x0841);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(0xFFFF);
  u8g2_for_adafruit_gfx.setCursor(70, 146);
  u8g2_for_adafruit_gfx.print("1 МАЯ!");
}
// =========================================================================
// КОНЕЦ БЛОКА 22.8Б-1 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.8Б-2 ИЗ 25: ПРАЗДНИЧНАЯ ОТКРЫТКА 9 МАЯ И ДИСПЕТЧЕР ОТКРЫТОК
// =========================================================================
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
void drawParadeSoldier(int cx, int yBot, bool stepPhase) {
  spr.fillRect(cx - 4, yBot - 28, 8, 3, 0x2EE6);
  spr.fillRect(cx - 5, yBot - 25, 9, 2, 0xFFE0);
  spr.fillRect(cx - 3, yBot - 23, 6, 5, 0xFB38);
  spr.fillRect(cx - 4, yBot - 18, 8, 9, 0x2EE6);
  spr.drawRect(cx - 4, yBot - 18, 8, 9, 0x0841);
  spr.drawFastHLine(cx - 3, yBot - 12, 6, 0xFFE0);
  if (stepPhase) {
    spr.fillRect(cx - 7, yBot - 16, 4, 3, 0x2EE6);
    spr.fillRect(cx - 9, yBot - 16, 2, 3, 0xFFFF);
  } else {
    spr.fillRect(cx - 2, yBot - 16, 3, 6, 0x1544);
    spr.fillRect(cx - 2, yBot - 10, 3, 2, 0xFFFF);
  }
  if (stepPhase) {
    spr.drawLine(cx - 1, yBot - 9, cx - 6, yBot - 2, 0x1544);
    spr.drawLine(cx - 2, yBot - 9, cx - 7, yBot - 2, 0x0841);
    spr.drawLine(cx + 1, yBot - 9, cx + 4, yBot, 0x0841);
  } else {
    spr.fillRect(cx - 3, yBot - 9, 6, 9, 0x0841);
  }
}

void drawHoliday6_May9(uint8_t hour, uint32_t ms) {
  drawPostcardSky(getPostcardDayPhase(hour), false, 1);

  spr.fillRect(0, 106, 240, 46, 0xB183);
  spr.drawRect(0, 106, 240, 46, 0x0841);
  spr.drawFastHLine(0, 108, 240, 0xDEFB);
  spr.drawFastHLine(0, 134, 240, 0xDEFB);
  for (int x = 6; x < 236; x += 18) {
    spr.fillRect(x, 138, 8, 13, 0x7000);
    spr.drawRect(x, 138, 8, 13, 0x0841);
  }
  for (int x = 2; x < 238; x += 12) {
    spr.fillRect(x, 99, 8, 7, 0xB183);
    spr.fillRect(x, 97, 3, 2, 0xB183);
    spr.fillRect(x + 5, 97, 3, 2, 0xB183);
    spr.drawFastVLine(x + 3, 101, 4, 0x0841);
  }

  drawPixelPineTree(28, 152, 46, 0x1544, false);
  drawPixelPineTree(62, 152, 42, 0x1C84, false);
  drawPixelPineTree(192, 152, 44, 0x1544, false);
  drawPixelPineTree(222, 152, 46, 0x1C84, false);

  drawSprite16(&spr_spasskaya[0][0], 22, 42, 120, 110, 2, false);
  int flagF = (ms / 260) % 2;
  drawSprite16(&spr_ru_flag[flagF][0][0], 18, 28, 168, 76, 2, false);

  spr.fillRect(0, 152, 240, 88, 0x632C);
  spr.drawFastHLine(0, 152, 240, 0x0841);
  spr.drawFastHLine(0, 184, 240, 0xFFE0);
  spr.drawFastHLine(0, 224, 240, 0xFFE0);

  bool marchStep = ((ms / 220) % 2) == 1;
  int marchShift = (ms / 55) % 44;
  for (int s = 0; s < 7; s++) {
    drawParadeSoldier(256 - marchShift - s * 44, 180, marchStep);
  }

  int tankShift = (ms / 40) % 90;
  for (int t = 0; t < 4; t++) {
    drawSprite16(&spr_tank_parade[0][0], 24, 12, 260 - tankShift - t * 88, 202, 2, true);
  }

  int fwX[3] = { 34, 198, 74 };
  int fwY[3] = { 42, 36, 28 };
  uint16_t fwC[3] = { 0xFFE0, 0xE041, 0x07FF };
  int rad = 6 + ((ms / 85) % 18);
  for (int f = 0; f < 3; f++) {
    int rCur = (rad + f * 6) % 22 + 4;
    for (int a = 0; a < 12; a++) {
      float ang = a * 0.5236f;
      int px1 = fwX[f] + (int)roundf(cosf(ang) * (rCur * 0.5f));
      int py1 = fwY[f] + (int)roundf(sinf(ang) * (rCur * 0.5f));
      int px2 = fwX[f] + (int)roundf(cosf(ang) * rCur);
      int py2 = fwY[f] + (int)roundf(sinf(ang) * rCur);
      spr.drawLine(px1, py1, px2, py2, fwC[f]);
      spr.fillRect(px2, py2, 2, 2, 0xFFFF);
    }
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(0x0841);
  u8g2_for_adafruit_gfx.setCursor(77, 29); u8g2_for_adafruit_gfx.print("С 9 МАЯ!");
  u8g2_for_adafruit_gfx.setForegroundColor(0xFFE0);
  u8g2_for_adafruit_gfx.setCursor(75, 27); u8g2_for_adafruit_gfx.print("С 9 МАЯ!");
}

void drawLivePostcardScene(uint8_t mode, uint8_t hour, uint8_t minute, uint8_t day, uint8_t month, bool isRain) {
  (void)day;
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

  if (isRain && biome != 2 && biome != 10) {
    if (biome == 6) {
      for (int i = 0; i < 20; i++) {
        int sx = (i * 37 + (ms / 18)) % 240;
        int sy = 110 + ((i * 29 + (ms / 60)) % 120);
        spr.drawFastHLine(sx, sy, 6, 0xFE68);
      }
    } else {
      uint8_t season = getPostcardSeason(month);
      for (int i = 0; i < 22; i++) {
        int rx = (i * 31 + (ms / 25)) % 240, ry = (i * 23 + (ms / 15)) % 230;
        if (season == 0) spr.fillRect(rx, ry, 2, 2, 0xFFFF);
        else             spr.drawLine(rx, ry, rx - 2, ry + 5, 0x8DFD);
      }
    }
  }
}

void drawLivePostcardPage() {
  uint32_t ms = millis();
  if (lastPostcardAutoSwitch == 0) lastPostcardAutoSwitch = ms;

  if (forcedHolidayCode == 0 && (ms - lastPostcardAutoSwitch >= POSTCARD_AUTO_INTERVAL_MS)) {
    lastPostcardAutoSwitch = ms;
    forcedDayPhase = -1;
    forcedSeason = -1;
    forcedWeather = -1;
    biomeIndex = getNextUniqueBiome();
  }

  uint8_t hour = 12, minute = 0, day = 22, month = 12;
  time_t now = time(nullptr);
  if (now >= 1600000000) {
    struct tm t; setenv("TZ", tzString.c_str(), 1); tzset(); localtime_r(&now, &t);
    hour = t.tm_hour; minute = t.tm_min; day = t.tm_mday; month = t.tm_mon + 1;
  } else {
    hour = ((ms / 3333UL) % 24); minute = (ms / 55UL) % 60;
  }
  bool isRain = (forcedWeather >= 0) ? (forcedWeather == 1) : (!isOfflineMode && (weatherMain == "Rain" || weatherMain == "Snow"));
  drawLivePostcardScene((uint8_t)biomeIndex, hour, minute, day, month, isRain);
}
#undef spr
// =========================================================================
// КОНЕЦ БЛОКА 22.8Б-2 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 23.1 ИЗ 25: ИГРОВЫЕ СКРИНСЕЙВЕРЫ (МЕШОК, АРКАНОИД, INVADERS)
// =========================================================================
const int TOTAL_GAME_SAVERS = 8;
int activeSaverId = 0;
int lastSaverId = -1;
int saverBag[TOTAL_GAME_SAVERS], saverBagPos = 99;
bool saverRoundFinished = false;

int getNextUniqueSaver(int totalSavers) {
  if (totalSavers <= 1) return 0;
  if (saverBagPos >= totalSavers || totalSavers != TOTAL_GAME_SAVERS) {
    for (int i = 0; i < totalSavers; i++) saverBag[i] = i;
    for (int i = totalSavers - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = saverBag[i]; saverBag[i] = saverBag[j]; saverBag[j] = tmp;
    }
    if (saverBag[0] == lastSaverId && totalSavers > 1) {
      int tmp = saverBag[0]; saverBag[0] = saverBag[totalSavers - 1]; saverBag[totalSavers - 1] = tmp;
    }
    saverBagPos = 0;
  }
  lastSaverId = saverBag[saverBagPos++];
  return lastSaverId;
}

// -------------------------------------------------------------------------
// 1. АРКАНОИД (ПОЛНАЯ ЗАЧИСТКА УРОВНЯ -> СМЕНА ИГРЫ)
// -------------------------------------------------------------------------
void runColorSaverArkanoid() {
  static uint8_t bricks[5][8];
  static float bx = 120.0f, by = 180.0f, vx = 3.8f, vy = -4.2f, padX = 96.0f;
  static float aimOffset = 0.0f;
  static int level = 1;
  static uint32_t clearPauseUntil = 0;
  static bool init = false;

  int left = 0, lastBrickX = 120;
  for (int r = 0; r < 5; r++) {
    for (int c = 0; c < 8; c++) {
      if (bricks[r][c]) { left++; lastBrickX = 8 + c * 28 + 13; }
    }
  }

  if (init && left == 0 && clearPauseUntil == 0) {
    clearPauseUntil = millis() + 1400UL;
  }

  if (clearPauseUntil > 0) {
    if (millis() < clearPauseUntil) {
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
      char buf[28];
      snprintf(buf, sizeof(buf), "УРОВЕНЬ %d ПРОЙДЕН!", level);
      int tw = u8g2_for_adafruit_gfx.getUTF8Width(buf);
      u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 125);
      u8g2_for_adafruit_gfx.print(buf);
      return;
    }
    clearPauseUntil = 0;
    level++;
    init = false;
    saverRoundFinished = true;
    return;
  }

  if (!init) {
    memset(bricks, 0, sizeof(bricks));
    int rows = min(5, 3 + (level - 1) % 3);
    for (int r = 0; r < rows; r++) {
      for (int c = 0; c < 8; c++) {
        if (level % 3 == 2 && (r + c) % 2 == 1) continue;
        if (level % 3 == 0 && (c == 0 || c == 7) && r == rows - 1) continue;
        bricks[r][c] = 1;
      }
    }
    bx = 120.0f; by = 186.0f;
    float spd = min(5.4f, 3.8f + (level - 1) * 0.25f);
    vx = (random(0, 2) ? spd : -spd);
    vy = -spd - 0.3f;
    aimOffset = 0.0f;
    init = true;
  }

  float targetCenter = 120.0f;
  if (vy > 0.0f) {
    float simX = bx, simY = by, simVx = vx;
    while (simY < 216.0f) {
      simX += simVx; simY += vy;
      if (simX <= 5.0f) { simX = 5.0f; simVx = -simVx; }
      if (simX >= 234.0f) { simX = 234.0f; simVx = -simVx; }
    }
    targetCenter = simX + aimOffset;
  } else {
    targetCenter = bx * 0.65f + 120.0f * 0.35f;
  }

  float desiredPadX = constrain(targetCenter - 24.0f, 4.0f, 188.0f);
  float diff = desiredPadX - padX;
  if (fabs(diff) > 8.0f) padX += (diff > 0 ? 8.0f : -8.0f);
  else padX = desiredPadX;

  bx += vx; by += vy;
  if (bx <= 5.0f) { bx = 5.0f; vx = fabs(vx); }
  if (bx >= 234.0f) { bx = 234.0f; vx = -fabs(vx); }
  if (by <= 28.0f) { by = 28.0f; vy = fabs(vy); }

  if (by >= 214.0f && by <= 224.0f && bx >= padX - 4.0f && bx <= padX + 52.0f && vy > 0.0f) {
    vy = -fabs(vy);
    float hitNorm = (bx - (padX + 24.0f)) / 24.0f;
    vx = hitNorm * 5.0f;
    if (fabs(vx) < 1.8f) vx = (vx >= 0 ? 2.1f : -2.1f);
    aimOffset = (lastBrickX > bx) ? -12.0f : 12.0f;
  }
  if (by > 238.0f) { bx = padX + 24.0f; by = 195.0f; vy = -4.2f; }

  uint16_t rowCols[5] = { C_RED, C_ORANGE, C_YELLOW, C_GREEN, C_PURPLE };
  for (int r = 0; r < 5; r++) {
    for (int c = 0; c < 8; c++) {
      if (!bricks[r][c]) continue;
      int rx = 8 + c * 28, ry = 32 + r * 13;
      if (bx >= rx - 4 && bx <= rx + 29 && by >= ry - 4 && by <= ry + 12) {
        bricks[r][c] = 0;
        vy = -vy;
      } else {
        display.fillRoundRect(rx, ry, 25, 9, 3, rowCols[r]);
      }
    }
  }
  display.fillRoundRect((int)padX, 220, 48, 8, 4, C_CYAN);
  display.fillCircle((int)bx, (int)by, 4, C_WHITE);
}

// -------------------------------------------------------------------------
// 2. SPACE INVADERS (ПОЛНАЯ ЗАЧИСТКА ВОЛНЫ -> СМЕНА ИГРЫ)
// -------------------------------------------------------------------------
void runColorSaverInvaders() {
  static uint8_t aliens[3][6];
  static float shipX = 108.0f, fleetX = 18.0f, fleetY = 34.0f, fleetDir = 1.2f;
  static float bulletX = -1.0f, bulletY = -1.0f, eBulletX = -1.0f, eBulletY = -1.0f;
  static int boomX = -1, boomY = -1, boomTimer = 0, wave = 1;
  static uint32_t wavePauseUntil = 0;
  static bool init = false;

  int alive = 0;
  for (int r = 0; r < 3; r++)
    for (int c = 0; c < 6; c++) alive += aliens[r][c];

  if (init && alive == 0 && wavePauseUntil == 0) {
    wavePauseUntil = millis() + 1400UL;
  }

  if (wavePauseUntil > 0) {
    if (millis() < wavePauseUntil) {
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
      char buf[28];
      snprintf(buf, sizeof(buf), "ВОЛНА %d ОТБИТА!", wave);
      int tw = u8g2_for_adafruit_gfx.getUTF8Width(buf);
      u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 125);
      u8g2_for_adafruit_gfx.print(buf);
      return;
    }
    wavePauseUntil = 0;
    wave++;
    init = false;
    saverRoundFinished = true;
    return;
  }

  if (!init) {
    memset(aliens, 1, sizeof(aliens));
    fleetX = 18.0f; fleetY = 34.0f;
    fleetDir = min(2.4f, 1.2f + (wave - 1) * 0.2f);
    bulletY = -1.0f; eBulletY = -1.0f; boomTimer = 0;
    init = true;
  }

  fleetX += fleetDir;
  if (fleetX > 52.0f || fleetX < 8.0f) {
    fleetDir = -fleetDir;
    fleetY += 5.0f;
    if (fleetY > 82.0f) fleetY = 34.0f;
  }

  float targetX = shipX, bestDist = 999.0f;
  for (int r = 2; r >= 0; r--) {
    for (int c = 0; c < 6; c++) {
      if (aliens[r][c]) {
        float axCenter = fleetX + c * 30.0f + 10.0f;
        float dist = fabs(axCenter - (shipX + 12.0f)) + (2 - r) * 32.0f;
        if (dist < bestDist) { bestDist = dist; targetX = axCenter - 12.0f; }
      }
    }
  }

  bool dodging = false;
  if (eBulletY > 110.0f && fabs(eBulletX - (shipX + 12.0f)) < 28.0f) {
    dodging = true;
    targetX = (shipX > 120.0f) ? max(8.0f, eBulletX - 44.0f) : min(208.0f, eBulletX + 22.0f);
  }

  float desiredX = constrain(targetX, 8.0f, 208.0f);
  float stepX = desiredX - shipX;
  float speed = dodging ? 6.0f : 4.2f;
  if (fabs(stepX) > speed) shipX += (stepX > 0 ? speed : -speed);
  else shipX = desiredX;

  if (!dodging && bulletY < 0.0f && fabs((shipX + 12.0f) - (desiredX + 12.0f)) < 8.0f) {
    bulletX = shipX + 12.0f; bulletY = 204.0f;
  }
  if (bulletY >= 0.0f) {
    bulletY -= 7.0f;
    display.fillRect((int)bulletX - 1, (int)bulletY, 3, 10, C_YELLOW);
    if (bulletY < 26.0f) bulletY = -1.0f;
  }

  if (eBulletY < 0.0f && alive > 0 && random(0, 20) == 0) {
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
    eBulletY += 3.8f;
    display.fillRect((int)eBulletX - 1, (int)eBulletY, 3, 8, C_RED);
    if (eBulletY > 236.0f) eBulletY = -1.0f;
  }

  uint16_t alienCols[3] = { C_PINK, C_PURPLE, C_GREEN };
  bool animStep = ((millis() / 300) % 2 == 0);
  for (int r = 0; r < 3; r++) {
    for (int c = 0; c < 6; c++) {
      if (!aliens[r][c]) continue;
      int ax = (int)fleetX + c * 30, ay = (int)fleetY + r * 22;
      if (bulletY >= 0.0f && bulletX >= ax && bulletX <= ax + 20 && bulletY >= ay && bulletY <= ay + 15) {
        aliens[r][c] = 0; bulletY = -1.0f;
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
// =========================================================================
// КОНЕЦ БЛОКА 23.1 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 23.2 ИЗ 25: ИГРОВЫЕ СКРИНСЕЙВЕРЫ (ЗМЕЙКА И ДИНОЗАВРИК)
// =========================================================================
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

  while (head < tail && count < 46) {
    int cx = qx[head], cy = qy[head];
    head++;
    count++;
    for (int d = 0; d < 4; d++) {
      int nx = cx + dx[d], ny = cy + dy[d];
      if (nx < 1 || nx > 28 || ny < 4 || ny > 28) continue;
      if (visited[nx][ny]) continue;
      if (isColorSnakeBlocked(nx, ny, sx, sy, len)) continue;
      visited[nx][ny] = 1;
      if (tail < 48) { qx[tail] = nx; qy[tail] = ny; tail++; }
    }
  }
  return count;
}

void runColorSaverSnake() {
  static int8_t sx[50], sy[50];
  static int len = 6, ax = 15, ay = 15, roundNum = 1;
  static uint32_t winPauseUntil = 0;
  static bool init = false;
  static unsigned long lastStep = 0;

  if (winPauseUntil > 0) {
    if (millis() < winPauseUntil) {
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
      char buf[28];
      snprintf(buf, sizeof(buf), "РАУНД %d: ПОБЕДА!", roundNum);
      int tw = u8g2_for_adafruit_gfx.getUTF8Width(buf);
      u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 125);
      u8g2_for_adafruit_gfx.print(buf);
      return;
    }
    winPauseUntil = 0;
    roundNum++;
    init = false;
    saverRoundFinished = true;
    return;
  }

  if (!init) {
    len = 6;
    for (int i = 0; i < len; i++) { sx[i] = 12 - i; sy[i] = 14; }
    ax = random(2, 27); ay = random(5, 27);
    init = true;
  }

  if (millis() - lastStep > 60) {
    lastStep = millis();
    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    int bestD = -1, bestScore = -99999;
    for (int d = 0; d < 4; d++) {
      int nx = sx[0] + dx[d], ny = sy[0] + dy[d];
      if (isColorSnakeBlocked(nx, ny, sx, sy, len)) continue;
      int freeCells = countColorSnakeSpace(nx, ny, sx, sy, len);
      int distToApple = abs(nx - ax) + abs(ny - ay);
      int score = (freeCells >= len) ? (1000 - distToApple * 10 + freeCells) : (freeCells * 20 - distToApple);
      if (score > bestScore) { bestScore = score; bestD = d; }
    }

    if (bestD < 0) { init = false; saverRoundFinished = true; return; }

    int nx = sx[0] + dx[bestD], ny = sy[0] + dy[bestD];
    if (nx == ax && ny == ay) {
      len++;
      if (len >= 26) {
        winPauseUntil = millis() + 1400UL;
        return;
      }
      for (int attempt = 0; attempt < 30; attempt++) {
        int tx = random(2, 27), ty = random(5, 27);
        if (!isColorSnakeBlocked(tx, ty, sx, sy, len)) { ax = tx; ay = ty; break; }
      }
    }

    for (int i = len - 1; i > 0; i--) { sx[i] = sx[i - 1]; sy[i] = sy[i - 1]; }
    sx[0] = nx; sy[0] = ny;
  }

  display.fillCircle(ax * 8 + 4, ay * 8 + 4, 4, C_RED);
  display.fillRect(ax * 8 + 4, ay * 8 - 1, 3, 2, C_GREEN);

  for (int i = 0; i < len; i++) {
    if (i == 0) display.fillRoundRect(sx[i] * 8, sy[i] * 8, 8, 8, 3, C_YELLOW);
    else display.fillRoundRect(sx[i] * 8 + 1, sy[i] * 8 + 1, 6, 6, 2, C_GREEN);
  }
}

void runColorSaverDino() {
  static float dinoY = 192.0f, dinoVy = 0.0f;
  static float obsX = 250.0f;
  static int obsType = 0;
  static int passed = 0, stage = 1;
  static uint32_t stagePauseUntil = 0;
  static bool ducking = false, init = false;

  if (stagePauseUntil > 0) {
    if (millis() < stagePauseUntil) {
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
      char buf[28];
      snprintf(buf, sizeof(buf), "ЭТАП %d ПРОЙДЕН!", stage);
      int tw = u8g2_for_adafruit_gfx.getUTF8Width(buf);
      u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 125);
      u8g2_for_adafruit_gfx.print(buf);
      return;
    }
    stagePauseUntil = 0;
    stage++;
    init = false;
    saverRoundFinished = true;
    return;
  }

  if (!init) {
    dinoY = 192.0f; dinoVy = 0.0f;
    obsX = 248.0f; obsType = 0; passed = 0; ducking = false;
    init = true;
  }

  float speed = min(7.2f, 4.4f + (stage - 1) * 0.45f);
  obsX -= speed;
  if (obsX < -24.0f) {
    passed++;
    if (passed >= 10) {
      stagePauseUntil = millis() + 1400UL;
      return;
    }
    obsX = 246.0f + random(0, 45);
    obsType = random(0, 3);
  }

  ducking = (obsType == 2 && obsX > 18.0f && obsX < 92.0f && dinoY >= 191.0f);
  if (obsType != 2 && obsX > 36.0f && obsX < 88.0f && dinoY >= 191.0f) {
    dinoVy = -11.2f;
  }

  dinoY += dinoVy;
  if (dinoY < 192.0f) dinoVy += 0.85f;
  else { dinoY = 192.0f; dinoVy = 0.0f; }

  display.drawFastHLine(0, 212, 240, C_ORANGE);
  for (int k = 0; k < 8; k++) {
    int gx = (240 - (((millis() / 12) + k * 33) % 240));
    display.drawFastHLine(gx, 216 + (k % 3) * 4, 8, C_YELLOW);
  }

  int ox = (int)obsX;
  if (obsType == 0) {
    display.fillRoundRect(ox + 4, 188, 6, 24, 2, C_GREEN);
    display.fillRect(ox, 194, 4, 8, C_GREEN);
    display.fillRect(ox + 10, 192, 4, 8, C_GREEN);
  } else if (obsType == 1) {
    display.fillRoundRect(ox + 2, 186, 6, 26, 2, C_GREEN);
    display.fillRoundRect(ox + 12, 190, 6, 22, 2, C_GREEN);
    display.fillRect(ox + 8, 195, 4, 6, C_GREEN);
  } else {
    int wing = ((millis() / 140) % 2 == 0) ? -5 : 5;
    display.fillTriangle(ox, 180, ox + 16, 176, ox + 22, 182, C_PINK);
    display.drawLine(ox + 8, 178, ox + 14, 178 + wing, C_YELLOW);
  }

  int dy = (int)dinoY;
  bool step = ((millis() / 110) % 2 == 0);
  if (ducking) {
    display.fillRoundRect(26, 198, 28, 12, 4, C_CYAN);
    display.fillRect(48, 200, 3, 3, C_BG);
    display.fillRect(30, 210, 4, 2, C_CYAN);
    display.fillRect(40, 210, 4, 2, C_CYAN);
  } else {
    display.fillRoundRect(34, dy - 16, 14, 12, 3, C_CYAN);
    display.fillRect(42, dy - 13, 3, 3, C_BG);
    display.fillRoundRect(28, dy - 4, 14, 16, 3, C_CYAN);
    display.fillTriangle(22, dy + 4, 28, dy, 28, dy + 10, C_CYAN);
    if (step) {
      display.fillRect(31, dy + 12, 4, 8, C_CYAN);
      display.fillRect(38, dy + 12, 4, 5, C_CYAN);
    } else {
      display.fillRect(31, dy + 12, 4, 5, C_CYAN);
      display.fillRect(38, dy + 12, 4, 8, C_CYAN);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 23.2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 24.1 ИЗ 25: ИГРОВЫЕ СКРИНСЕЙВЕРЫ (УМНЫЙ ТЕТРИС И ПОНГ)
// =========================================================================

// -------------------------------------------------------------------------
// 5. УМНЫЙ ТЕТРИС (ПРОСЧЁТ ПОВОРОТОВ И ПОЗИЦИЙ, СЖИГАНИЕ ЛИНИЙ ДО ПОБЕДЫ)
// -------------------------------------------------------------------------
const uint16_t TETRIS_SHAPES[7][4] PROGMEM = {
  {0x0F00, 0x2222, 0x00F0, 0x4444}, // I
  {0x8E00, 0x6440, 0x0E20, 0x44C0}, // J
  {0x2E00, 0x4460, 0x0E80, 0xC440}, // L
  {0x6600, 0x6600, 0x6600, 0x6600}, // O
  {0x6C00, 0x4620, 0x06C0, 0x8C40}, // S
  {0x4E00, 0x4640, 0x0E40, 0x4C40}, // T
  {0xC600, 0x2640, 0x0C60, 0x4C80}  // Z
};

bool tetrisCollides(const uint8_t board[18][10], int type, int rot, int px, int py) {
  uint16_t mask = pgm_read_word(&TETRIS_SHAPES[type][rot & 3]);
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (mask & (0x8000 >> (r * 4 + c))) {
        int bx = px + c, by = py + r;
        if (bx < 0 || bx >= 10 || by >= 18) return true;
        if (by >= 0 && board[by][bx] != 0) return true;
      }
    }
  }
  return false;
}

void runColorSaverTetris() {
  static uint8_t board[18][10];
  static int curType = 0, curRot = 0, curX = 3, curY = 0;
  static int targetRot = 0, targetX = 3;
  static int linesCleared = 0, roundNum = 1;
  static uint32_t lastDrop = 0, winPauseUntil = 0;
  static bool init = false, needPlan = true;

  const uint16_t pCols[8] = { 0, C_CYAN, C_BLUE, C_ORANGE, C_YELLOW, C_GREEN, C_PURPLE, C_RED };

  if (winPauseUntil > 0) {
    if (millis() < winPauseUntil) {
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
      char buf[28];
      snprintf(buf, sizeof(buf), "ТЕТРИС: РАУНД %d!", roundNum);
      int tw = u8g2_for_adafruit_gfx.getUTF8Width(buf);
      u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 125);
      u8g2_for_adafruit_gfx.print(buf);
      return;
    }
    winPauseUntil = 0;
    roundNum++;
    init = false;
    saverRoundFinished = true;
    return;
  }

  if (!init) {
    memset(board, 0, sizeof(board));
    linesCleared = 0;
    curType = random(0, 7);
    curRot = 0; curX = 3; curY = -1;
    needPlan = true;
    init = true;
  }

  if (needPlan) {
    int bestScore = -999999;
    targetRot = 0; targetX = 3;
    for (int rot = 0; rot < 4; rot++) {
      for (int x = -2; x < 10; x++) {
        if (tetrisCollides(board, curType, rot, x, 0)) continue;
        int y = 0;
        while (!tetrisCollides(board, curType, rot, x, y + 1)) y++;

        uint8_t sim[18][10];
        memcpy(sim, board, sizeof(sim));
        uint16_t mask = pgm_read_word(&TETRIS_SHAPES[curType][rot]);
        int maxH = 0;
        for (int r = 0; r < 4; r++) {
          for (int c = 0; c < 4; c++) {
            if (mask & (0x8000 >> (r * 4 + c))) {
              int bx = x + c, by = y + r;
              if (by >= 0 && by < 18 && bx >= 0 && bx < 10) sim[by][bx] = curType + 1;
            }
          }
        }

        int fullLines = 0;
        for (int r = 0; r < 18; r++) {
          bool full = true;
          for (int c = 0; c < 10; c++) if (!sim[r][c]) { full = false; break; }
          if (full) fullLines++;
        }

        int holes = 0, aggH = 0;
        for (int c = 0; c < 10; c++) {
          bool blockFound = false;
          for (int r = 0; r < 18; r++) {
            if (sim[r][c]) {
              if (!blockFound) { aggH += (18 - r); maxH = max(maxH, 18 - r); blockFound = true; }
            } else if (blockFound) {
              holes++;
            }
          }
        }
        int score = fullLines * 120 - holes * 36 - aggH * 4 - maxH * 6;
        if (score > bestScore) { bestScore = score; targetRot = rot; targetX = x; }
      }
    }
    needPlan = false;
  }

  if (millis() - lastDrop > 55UL) {
    lastDrop = millis();
    if (curRot != targetRot) {
      int nextRot = (curRot + 1) & 3;
      if (!tetrisCollides(board, curType, nextRot, curX, curY)) curRot = nextRot;
    }
    if (curX < targetX && !tetrisCollides(board, curType, curRot, curX + 1, curY)) curX++;
    else if (curX > targetX && !tetrisCollides(board, curType, curRot, curX - 1, curY)) curX--;

    if (!tetrisCollides(board, curType, curRot, curX, curY + 1)) {
      curY++;
    } else {
      uint16_t mask = pgm_read_word(&TETRIS_SHAPES[curType][curRot]);
      for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
          if (mask & (0x8000 >> (r * 4 + c))) {
            int bx = curX + c, by = curY + r;
            if (by < 0) { init = false; saverRoundFinished = true; return; }
            board[by][bx] = curType + 1;
          }
        }
      }
      for (int r = 17; r >= 0; r--) {
        bool full = true;
        for (int c = 0; c < 10; c++) if (!board[r][c]) { full = false; break; }
        if (full) {
          linesCleared++;
          for (int rr = r; rr > 0; rr--) memcpy(board[rr], board[rr - 1], 10);
          memset(board[0], 0, 10);
          r++;
        }
      }
      if (linesCleared >= 8) {
        winPauseUntil = millis() + 1400UL;
        return;
      }
      curType = random(0, 7);
      curRot = 0; curX = 3; curY = -1;
      needPlan = true;
    }
  }

  int x0 = 60, y0 = 28, cs = 11;
  display.drawRect(x0 - 2, y0 - 2, 10 * cs + 4, 18 * cs + 4, C_CYAN);
  for (int r = 0; r < 18; r++) {
    for (int c = 0; c < 10; c++) {
      if (board[r][c]) display.fillRoundRect(x0 + c * cs, y0 + r * cs, cs - 1, cs - 1, 2, pCols[board[r][c]]);
    }
  }
  uint16_t mask = pgm_read_word(&TETRIS_SHAPES[curType][curRot]);
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (mask & (0x8000 >> (r * 4 + c))) {
        int by = curY + r;
        if (by >= 0) display.fillRoundRect(x0 + (curX + c) * cs, y0 + by * cs, cs - 1, cs - 1, 2, pCols[curType + 1]);
      }
    }
  }
}

// -------------------------------------------------------------------------
// 6. ПОНГ (МАТЧ ДО 5 ОЧКОВ С ПЕРЕЗАПУСКОМ РАУНДА)
// -------------------------------------------------------------------------
void runColorSaverPong() {
  static float bx = 120.0f, by = 130.0f, vx = 4.4f, vy = 3.1f;
  static float p1Y = 110.0f, p2Y = 110.0f;
  static int scoreL = 0, scoreR = 0;
  static uint32_t matchPauseUntil = 0;

  if (matchPauseUntil > 0) {
    if (millis() < matchPauseUntil) {
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
      char buf[28];
      snprintf(buf, sizeof(buf), "МАТЧ ОКОНЧЕН %d : %d", scoreL, scoreR);
      int tw = u8g2_for_adafruit_gfx.getUTF8Width(buf);
      u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 125);
      u8g2_for_adafruit_gfx.print(buf);
      return;
    }
    matchPauseUntil = 0;
    scoreL = 0; scoreR = 0;
    bx = 120.0f; by = 130.0f;
    saverRoundFinished = true;
    return;
  }

  bx += vx; by += vy;
  if (by <= 32.0f) { by = 32.0f; vy = fabs(vy); }
  if (by >= 230.0f) { by = 230.0f; vy = -fabs(vy); }

  float target1 = (vx < 0) ? (by - 18.0f + sinf(millis() / 420.0f) * 8.0f) : 112.0f;
  float target2 = (vx > 0) ? (by - 18.0f + cosf(millis() / 390.0f) * 8.0f) : 112.0f;
  p1Y += constrain(target1 - p1Y, -5.2f, 5.2f);
  p2Y += constrain(target2 - p2Y, -5.2f, 5.2f);
  p1Y = constrain(p1Y, 32.0f, 198.0f);
  p2Y = constrain(p2Y, 32.0f, 198.0f);

  if (bx <= 18.0f && vx < 0) {
    if (by >= p1Y - 4.0f && by <= p1Y + 40.0f) {
      bx = 18.0f; vx = fabs(vx) * 1.03f;
      vy += ((by - (p1Y + 18.0f)) / 18.0f) * 1.6f;
    } else {
      scoreR++; bx = 120.0f; by = 130.0f; vx = 4.4f; vy = (random(0, 2) ? 3.0f : -3.0f);
    }
  }
  if (bx >= 220.0f && vx > 0) {
    if (by >= p2Y - 4.0f && by <= p2Y + 40.0f) {
      bx = 220.0f; vx = -fabs(vx) * 1.03f;
      vy += ((by - (p2Y + 18.0f)) / 18.0f) * 1.6f;
    } else {
      scoreL++; bx = 120.0f; by = 130.0f; vx = -4.4f; vy = (random(0, 2) ? 3.0f : -3.0f);
    }
  }
  vx = constrain(vx, -6.8f, 6.8f);
  vy = constrain(vy, -5.2f, 5.2f);

  if (scoreL >= 5 || scoreR >= 5) {
    matchPauseUntil = millis() + 1400UL;
    return;
  }

  for (int y = 32; y < 234; y += 12) display.drawFastVLine(120, y, 6, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(92, 52); u8g2_for_adafruit_gfx.print(scoreL);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(138, 52); u8g2_for_adafruit_gfx.print(scoreR);

  display.fillRoundRect(8, (int)p1Y, 7, 36, 3, C_CYAN);
  display.fillRoundRect(225, (int)p2Y, 7, 36, 3, C_PINK);
  display.fillCircle((int)bx, (int)by, 5, C_YELLOW);
}
// =========================================================================
// КОНЕЦ БЛОКА 24.1 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 24.2 ИЗ 25: ИГРОВЫЕ СКРИНСЕЙВЕРЫ (СУПЕР МАРИО С РАУНДАМИ)
// =========================================================================
struct MarioEntity {
  float x, y, vx;
  uint8_t type;  // 1 = Гумба, 2 = Черепашка, 3 = Зелёная труба с цветком-поедателем, 4 = Блок '?'
  uint8_t state; // 0 = активен, 1 = сплющен/панцирь, 2 = убран
};

void runColorSaverMario() {
  static float camX = 0.0f, mX = 42.0f, mY = 186.0f, mVy = 0.0f;
  static int worldStage = 1; // 1 = 1-1 Наземный, 2 = 1-2 Подземный, 3 = 1-3 Замок/Мост
  static MarioEntity ents[10];
  static int entCount = 0;
  static float flagGoalX = 760.0f;
  static uint32_t roundPauseUntil = 0;
  static bool init = false;

  if (roundPauseUntil > 0) {
    if (millis() < roundPauseUntil) {
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
      char buf[28];
      snprintf(buf, sizeof(buf), "УРОВЕНЬ 1-%d ПРОЙДЕН!", worldStage);
      int tw = u8g2_for_adafruit_gfx.getUTF8Width(buf);
      u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 125);
      u8g2_for_adafruit_gfx.print(buf);
      return;
    }
    roundPauseUntil = 0;
    worldStage = (worldStage % 3) + 1;
    init = false;
    saverRoundFinished = true;
    return;
  }

  if (!init) {
    camX = 0.0f; mX = 42.0f; mY = 186.0f; mVy = 0.0f;
    flagGoalX = 740.0f;
    entCount = 8;
    uint8_t pattern1[8] = { 1, 3, 2, 4, 1, 3, 2, 1 };
    uint8_t pattern2[8] = { 2, 4, 3, 1, 2, 3, 1, 2 };
    uint8_t pattern3[8] = { 3, 1, 2, 3, 4, 2, 1, 3 };
    const uint8_t* pat = (worldStage == 1) ? pattern1 : (worldStage == 2) ? pattern2 : pattern3;

    for (int i = 0; i < entCount; i++) {
      ents[i].type = pat[i];
      ents[i].x = 155.0f + i * 72.0f;
      ents[i].y = (ents[i].type == 4) ? 144.0f : 186.0f;
      ents[i].vx = (ents[i].type == 1) ? -0.9f : (ents[i].type == 2) ? -1.1f : 0.0f;
      ents[i].state = 0;
    }
    init = true;
  }

  uint16_t groundCol = (worldStage == 1) ? C_ORANGE : (worldStage == 2) ? C_CYAN : C_RED;
  uint16_t grassCol  = (worldStage == 1) ? C_GREEN  : (worldStage == 2) ? C_BLUE : C_ORANGE;

  float runSpd = 2.7f;
  camX += runSpd;
  float worldMarioX = camX + mX;

  bool onGround = (mY >= 185.5f);
  if (onGround) {
    for (int i = 0; i < entCount; i++) {
      if (ents[i].state == 2) continue;
      float dx = ents[i].x - worldMarioX;
      if (dx > 12.0f && dx < 54.0f) {
        if (ents[i].type == 3) {
          float plantPhase = sinf((millis() / 380.0f) + i * 1.4f);
          if (plantPhase < 0.35f || dx < 32.0f) { mVy = -11.4f; break; }
        } else if (ents[i].type == 4 && dx < 28.0f) {
          mVy = -10.8f; break;
        } else if ((ents[i].type == 1 || ents[i].type == 2) && dx < 46.0f) {
          mVy = -10.6f; break;
        }
      }
    }
    if (flagGoalX - worldMarioX > 14.0f && flagGoalX - worldMarioX < 42.0f) {
      mVy = -11.6f;
    }
  }

  mY += mVy;
  if (mY < 186.0f) mVy += 0.82f;
  else { mY = 186.0f; mVy = 0.0f; }

  display.fillRect(0, 206, 240, 34, groundCol);
  display.fillRect(0, 206, 240, 5, grassCol);
  for (int x = -(((int)camX) % 24); x < 240; x += 24) {
    display.drawRect(x, 211, 24, 14, C_BG);
    display.drawRect(x + 12, 225, 24, 15, C_BG);
  }

  for (int c = 0; c < 3; c++) {
    int cx = 240 - ((((int)(camX * 0.4f)) + c * 95) % 280);
    if (worldStage == 1) {
      display.fillRoundRect(cx, 44 + (c % 2) * 14, 34, 12, 6, C_WHITE);
    } else if (worldStage == 2) {
      display.fillRect(cx, 28, 28, 8, C_BLUE);
    } else {
      display.fillCircle(cx + 8, 52, 4, C_ORANGE);
      display.fillCircle(cx + 8, 48, 2, C_YELLOW);
    }
  }

  for (int i = 0; i < entCount; i++) {
    if (ents[i].state == 2) continue;
    if (ents[i].type == 1 || ents[i].type == 2) {
      ents[i].x += ents[i].vx;
    }
    int sx = (int)(ents[i].x - camX);
    if (sx < -32 || sx > 260) continue;

    if (abs(sx - (int)mX) < 15) {
      if (ents[i].type == 4 && mVy < 0 && mY < 168.0f) {
        ents[i].state = 1;
        mVy = 2.0f;
      } else if ((ents[i].type == 1 || ents[i].type == 2) && mVy > 0 && mY < 182.0f) {
        if (ents[i].type == 1) {
          ents[i].state = 2;
        } else {
          ents[i].state = 1;
          ents[i].vx = 4.2f;
        }
        mVy = -7.5f;
      }
    }

    if (ents[i].type == 1) {
      display.fillRoundRect(sx, 190, 16, 10, 4, C_ORANGE);
      display.fillRect(sx + 3, 200, 10, 6, C_YELLOW);
      display.drawPixel(sx + 5, 194, C_BG);
      display.drawPixel(sx + 10, 194, C_BG);
    } else if (ents[i].type == 2) {
      if (ents[i].state == 0) {
        display.fillRoundRect(sx + 8, 182, 8, 8, 3, C_YELLOW);
        display.drawPixel(sx + 10, 184, C_BG);
      }
      display.fillRoundRect(sx, 190, 16, 12, 4, C_GREEN);
      display.drawFastHLine(sx + 2, 196, 12, C_WHITE);
      display.fillRect(sx + 2, 202, 4, 4, C_YELLOW);
      display.fillRect(sx + 10, 202, 4, 4, C_YELLOW);
    } else if (ents[i].type == 3) {
      float plantPhase = sinf((millis() / 380.0f) + i * 1.4f);
      int plantH = (plantPhase > 0) ? (int)(plantPhase * 15.0f) : 0;
      if (plantH > 2) {
        int py = 180 - plantH;
        display.fillRect(sx + 9, py + 6, 4, plantH, C_GREEN);
        display.fillRoundRect(sx + 4, py, 14, 10, 4, C_RED);
        display.drawPixel(sx + 7, py + 3, C_WHITE);
        display.drawPixel(sx + 13, py + 4, C_WHITE);
        display.drawFastHLine(sx + 5, py + 5, 12, C_WHITE);
      }
      display.fillRect(sx + 2, 186, 18, 20, C_GREEN);
      display.drawRect(sx + 2, 186, 18, 20, C_BG);
      display.fillRect(sx, 180, 22, 7, C_GREEN);
      display.drawRect(sx, 180, 22, 7, C_BG);
    } else if (ents[i].type == 4) {
      uint16_t bCol = (ents[i].state == 1) ? C_GRAY : C_YELLOW;
      display.fillRoundRect(sx, 144, 16, 16, 2, bCol);
      display.drawRect(sx, 144, 16, 16, C_ORANGE);
      if (ents[i].state == 0) {
        display.fillRect(sx + 6, 147, 4, 2, C_RED);
        display.fillRect(sx + 8, 149, 2, 3, C_RED);
        display.fillRect(sx + 7, 154, 2, 2, C_RED);
      }
    }
  }

  int fx = (int)(flagGoalX - camX);
  if (fx < 250) {
    display.fillRect(fx, 114, 3, 92, C_WHITE);
    display.fillCircle(fx + 1, 112, 4, C_YELLOW);
    display.fillTriangle(fx + 3, 118, fx + 22, 125, fx + 3, 132, C_GREEN);
    display.fillRect(fx + 34, 158, 38, 48, C_ORANGE);
    display.fillRect(fx + 46, 182, 14, 24, C_BG);
    for (int b = 0; b < 4; b++) display.fillRect(fx + 34 + b * 10, 152, 6, 6, C_ORANGE);
  }

  int my = (int)mY;
  bool step = ((millis() / 95) % 2 == 0);
  display.fillRect((int)mX + 2, my - 2, 12, 4, C_RED);
  display.fillRect((int)mX + 3, my + 2, 10, 6, C_YELLOW);
  display.fillRect((int)mX + 2, my + 8, 12, 7, C_BLUE);
  display.fillRect((int)mX + 4, my + 8, 8, 3, C_RED);
  if (step || !onGround) {
    display.fillRect((int)mX + 1, my + 15, 5, 5, C_ORANGE);
    display.fillRect((int)mX + 10, my + 15, 5, 5, C_ORANGE);
  } else {
    display.fillRect((int)mX + 3, my + 15, 4, 5, C_ORANGE);
    display.fillRect((int)mX + 9, my + 15, 4, 5, C_ORANGE);
  }

  if (worldMarioX >= flagGoalX + 12.0f) {
    roundPauseUntil = millis() + 1400UL;
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 24.2 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 24.3А ИЗ 25: УМНЫЕ ТАНЧИКИ (BATTLE CITY — ЛОГИКА И ИИ)
// =========================================================================
struct EnemyTank {
  float x, y;
  uint8_t dir; // 0=вверх, 1=вправо, 2=вниз, 3=влево
  uint8_t hp;
  uint8_t type; // 0=обычный, 1=быстрый, 2=бронированный
  bool alive;
};

struct TankBullet {
  float x, y, vx, vy;
  bool active, fromPlayer;
};

void drawMiniTank(int cx, int cy, uint8_t dir, uint16_t bodyCol, uint16_t trackCol) {
  display.fillRoundRect(cx - 7, cy - 7, 14, 14, 2, bodyCol);
  if (dir == 0 || dir == 2) {
    display.fillRect(cx - 8, cy - 7, 3, 14, trackCol);
    display.fillRect(cx + 5, cy - 7, 3, 14, trackCol);
    if (dir == 0) display.fillRect(cx - 1, cy - 10, 3, 6, C_WHITE);
    else          display.fillRect(cx - 1, cy + 4, 3, 6, C_WHITE);
  } else {
    display.fillRect(cx - 7, cy - 8, 14, 3, trackCol);
    display.fillRect(cx - 7, cy + 5, 14, 3, trackCol);
    if (dir == 1) display.fillRect(cx + 4, cy - 1, 6, 3, C_WHITE);
    else          display.fillRect(cx - 10, cy - 1, 6, 3, C_WHITE);
  }
  display.fillRect(cx - 3, cy - 3, 6, 6, C_YELLOW);
}

bool tankMapBlocked(const uint8_t grid[12][13], float x, float y) {
  if (x < 12.0f || x > 226.0f || y < 34.0f || y > 226.0f) return true;
  int cols[2] = { (int)((x - 6.0f) / 18.0f), (int)((x + 5.0f) / 18.0f) };
  int rows[2] = { (int)((y - 28.0f) / 18.0f), (int)((y + 5.0f) / 18.0f) };
  for (int r = 0; r < 2; r++) {
    for (int c = 0; c < 2; c++) {
      int gr = constrain(rows[r], 0, 11);
      int gc = constrain(cols[c], 0, 12);
      uint8_t cell = grid[gr][gc];
      if (cell == 1 || cell == 2 || cell == 3 || cell == 5) return true;
    }
  }
  return false;
}

void runColorSaverTanks() {
  static uint8_t grid[12][13];
  static float pX = 82.0f, pY = 218.0f;
  static uint8_t pDir = 0;
  static EnemyTank enemies[4];
  static TankBullet bullets[8];
  static int level = 1, enemiesLeftToSpawn = 4;
  static uint32_t stagePauseUntil = 0, lastSpawn = 0, lastShot = 0;
  static bool init = false;

  if (stagePauseUntil > 0) {
    if (millis() < stagePauseUntil) {
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
      char buf[28];
      snprintf(buf, sizeof(buf), "ЭТАП %d ЗАЧИЩЕН!", level);
      int tw = u8g2_for_adafruit_gfx.getUTF8Width(buf);
      u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 125);
      u8g2_for_adafruit_gfx.print(buf);
      return;
    }
    stagePauseUntil = 0;
    level++;
    init = false;
    saverRoundFinished = true;
    return;
  }

  if (!init) {
    memset(grid, 0, sizeof(grid));
    memset(enemies, 0, sizeof(enemies));
    memset(bullets, 0, sizeof(bullets));

    for (int r = 1; r < 10; r++) {
      for (int c = 1; c < 12; c++) {
        if (r >= 9 && c >= 4 && c <= 8) continue;
        if (level % 3 == 1) {
          if ((c == 2 || c == 4 || c == 8 || c == 10) && r >= 2 && r <= 7) grid[r][c] = 1;
          if (r == 5 && (c == 5 || c == 7)) grid[r][c] = 2;
          if (r == 4 && c == 6) grid[r][c] = 4;
        } else if (level % 3 == 2) {
          if (r == 4 && ((c >= 2 && c <= 4) || (c >= 8 && c <= 10))) grid[r][c] = 3;
          if ((r == 2 || r == 7) && (c % 2 == 1)) grid[r][c] = 1;
          if (r == 6 && c == 6) grid[r][c] = 2;
        } else {
          if ((r + c) % 3 == 0 && r < 8) grid[r][c] = 1;
          if (r == 3 && (c == 3 || c == 9)) grid[r][c] = 2;
          if (r == 6 && (c == 2 || c == 10)) grid[r][c] = 4;
        }
      }
    }
    grid[11][6] = 5;
    grid[11][5] = 1; grid[11][7] = 1;
    grid[10][5] = 1; grid[10][6] = 1; grid[10][7] = 1;

    pX = 82.0f; pY = 218.0f; pDir = 0;
    enemiesLeftToSpawn = 4 + (level % 3);
    lastSpawn = 0;
    init = true;
  }

  int activeEnemies = 0;
  for (int i = 0; i < 4; i++) if (enemies[i].alive) activeEnemies++;

  if (enemiesLeftToSpawn > 0 && activeEnemies < 3 && (millis() - lastSpawn > 1600UL || activeEnemies == 0)) {
    for (int i = 0; i < 4; i++) {
      if (!enemies[i].alive) {
        const float spawnX[3] = { 18.0f, 117.0f, 216.0f };
        enemies[i].x = spawnX[(enemiesLeftToSpawn + level) % 3];
        enemies[i].y = 36.0f;
        enemies[i].dir = 2;
        enemies[i].type = (enemiesLeftToSpawn == 1) ? 2 : (enemiesLeftToSpawn % 2);
        enemies[i].hp = (enemies[i].type == 2) ? 2 : 1;
        enemies[i].alive = true;
        enemiesLeftToSpawn--;
        lastSpawn = millis();
        break;
      }
    }
  }

  if (enemiesLeftToSpawn == 0 && activeEnemies == 0) {
    stagePauseUntil = millis() + 1400UL;
    return;
  }

  int targetIdx = -1;
  float bestScore = 99999.0f;
  for (int i = 0; i < 4; i++) {
    if (!enemies[i].alive) continue;
    float d = fabs(enemies[i].x - pX) + fabs(enemies[i].y - pY) - (enemies[i].y * 0.4f);
    if (d < bestScore) { bestScore = d; targetIdx = i; }
  }

  const float dx[4] = { 0.0f, 1.0f, 0.0f, -1.0f };
  const float dy[4] = { -1.0f, 0.0f, 1.0f, 0.0f };

  if (targetIdx >= 0) {
    float tx = enemies[targetIdx].x, ty = enemies[targetIdx].y;
    float diffX = tx - pX, diffY = ty - pY;
    uint8_t desiredDir = pDir;

    if (fabs(diffX) < 10.0f)      desiredDir = (diffY < 0) ? 0 : 2;
    else if (fabs(diffY) < 10.0f) desiredDir = (diffX > 0) ? 1 : 3;
    else if (fabs(diffX) < fabs(diffY)) desiredDir = (diffX > 0) ? 1 : 3;
    else desiredDir = (diffY < 0) ? 0 : 2;

    pDir = desiredDir;
    float nx = pX + dx[pDir] * 1.9f;
    float ny = pY + dy[pDir] * 1.9f;
    if (!tankMapBlocked(grid, nx, ny)) {
      pX = nx; pY = ny;
    } else {
      int aheadC = constrain((int)((pX + dx[pDir] * 14.0f) / 18.0f), 0, 12);
      int aheadR = constrain((int)((pY + dy[pDir] * 14.0f - 24.0f) / 18.0f), 0, 11);
      if (grid[aheadR][aheadC] != 1) {
        pDir = (pDir + 1) & 3;
        float altX = pX + dx[pDir] * 1.9f, altY = pY + dy[pDir] * 1.9f;
        if (!tankMapBlocked(grid, altX, altY)) { pX = altX; pY = altY; }
      }
    }

    if (millis() - lastShot > 420UL) {
      for (int b = 0; b < 8; b++) {
        if (!bullets[b].active) {
          bullets[b].active = true;
          bullets[b].fromPlayer = true;
          bullets[b].x = pX + dx[pDir] * 10.0f;
          bullets[b].y = pY + dy[pDir] * 10.0f;
          bullets[b].vx = dx[pDir] * 4.8f;
          bullets[b].vy = dy[pDir] * 4.8f;
          lastShot = millis();
          break;
        }
      }
    }
  }
// =========================================================================
// КОНЕЦ БЛОКА 24.3А ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 24.3Б ИЗ 25: ТАНЧИКИ (ОКОНЧАНИЕ) И ДИСПЕТЧЕР СКРИНСЕЙВЕРОВ
// =========================================================================
  for (int i = 0; i < 4; i++) {
    if (!enemies[i].alive) continue;
    float spd = (enemies[i].type == 1) ? 1.7f : 1.15f;
    float nx = enemies[i].x + dx[enemies[i].dir] * spd;
    float ny = enemies[i].y + dy[enemies[i].dir] * spd;
    if (!tankMapBlocked(grid, nx, ny) && random(0, 48) != 0) {
      enemies[i].x = nx; enemies[i].y = ny;
    } else {
      enemies[i].dir = (random(0, 3) == 0) ? 2 : random(0, 4);
    }
    if (random(0, 42) == 0) {
      for (int b = 0; b < 8; b++) {
        if (!bullets[b].active) {
          bullets[b].active = true;
          bullets[b].fromPlayer = false;
          bullets[b].x = enemies[i].x + dx[enemies[i].dir] * 10.0f;
          bullets[b].y = enemies[i].y + dy[enemies[i].dir] * 10.0f;
          bullets[b].vx = dx[enemies[i].dir] * 3.8f;
          bullets[b].vy = dy[enemies[i].dir] * 3.8f;
          break;
        }
      }
    }
  }

  for (int b = 0; b < 8; b++) {
    if (!bullets[b].active) continue;
    bullets[b].x += bullets[b].vx;
    bullets[b].y += bullets[b].vy;
    if (bullets[b].x < 6 || bullets[b].x > 234 || bullets[b].y < 26 || bullets[b].y > 234) {
      bullets[b].active = false; continue;
    }
    int gc = constrain((int)(bullets[b].x / 18.0f), 0, 12);
    int gr = constrain((int)((bullets[b].y - 24.0f) / 18.0f), 0, 11);
    uint8_t cell = grid[gr][gc];
    if (cell == 1) {
      if (!(bullets[b].fromPlayer && gr >= 10 && gc >= 5 && gc <= 7)) grid[gr][gc] = 0;
      bullets[b].active = false; continue;
    } else if (cell == 2) {
      bullets[b].active = false; continue;
    }

    if (bullets[b].fromPlayer) {
      for (int i = 0; i < 4; i++) {
        if (enemies[i].alive && fabs(bullets[b].x - enemies[i].x) < 11.0f && fabs(bullets[b].y - enemies[i].y) < 11.0f) {
          bullets[b].active = false;
          if (enemies[i].hp > 1) enemies[i].hp--;
          else enemies[i].alive = false;
          break;
        }
      }
    }
    if (bullets[b].active) {
      display.fillCircle((int)bullets[b].x, (int)bullets[b].y, 2, bullets[b].fromPlayer ? C_YELLOW : C_RED);
    }
  }

  for (int r = 0; r < 12; r++) {
    for (int c = 0; c < 13; c++) {
      uint8_t cell = grid[r][c];
      if (cell == 0) continue;
      int rx = c * 18 + 3, ry = r * 18 + 24;
      if (cell == 1) {
        display.fillRect(rx, ry, 17, 17, C_ORANGE);
        display.drawFastHLine(rx, ry + 8, 17, C_BG);
        display.drawFastVLine(rx + 8, ry, 8, C_BG);
        display.drawFastVLine(rx + 4, ry + 9, 8, C_BG);
      } else if (cell == 2) {
        display.fillRect(rx, ry, 17, 17, C_WHITE);
        display.drawRect(rx + 3, ry + 3, 11, 11, C_GRAY);
      } else if (cell == 3) {
        display.fillRect(rx, ry, 17, 17, C_BLUE);
        display.drawFastHLine(rx + 2, ry + 5 + ((millis() / 300) % 4), 12, C_CYAN);
      } else if (cell == 4) {
        display.fillRoundRect(rx, ry, 17, 17, 4, C_GREEN);
      } else if (cell == 5) {
        display.fillTriangle(rx + 8, ry + 1, rx + 1, ry + 11, rx + 15, ry + 11, C_CYAN);
        display.fillRect(rx + 5, ry + 11, 7, 5, C_YELLOW);
      }
    }
  }

  drawMiniTank((int)pX, (int)pY, pDir, C_YELLOW, C_ORANGE);
  for (int i = 0; i < 4; i++) {
    if (!enemies[i].alive) continue;
    uint16_t eCol = (enemies[i].type == 2) ? C_PURPLE : (enemies[i].type == 1) ? C_PINK : C_RED;
    drawMiniTank((int)enemies[i].x, (int)enemies[i].y, enemies[i].dir, eCol, C_GRAY);
  }
}

// -------------------------------------------------------------------------
// ДИСПЕТЧЕР ИГРОВЫХ СКРИНСЕЙВЕРОВ (8 ИГР БЕЗ ПОВТОРОВ, СМЕНА ПОСЛЕ УРОВНЯ)
// -------------------------------------------------------------------------
void drawColorScreensaverPage() {
  if (saverRoundFinished) {
    saverRoundFinished = false;
    activeSaverId = getNextUniqueSaver(TOTAL_GAME_SAVERS);
  }

  display.fillScreen(C_BG);

  time_t now = time(nullptr);
  if (now >= 1600000000) {
    struct tm t;
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&now, &t);
    char tBuf[16];
    snprintf(tBuf, sizeof(tBuf), "%02d:%02d", t.tm_hour, t.tm_min);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    int tw = u8g2_for_adafruit_gfx.getUTF8Width(tBuf);
    u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 18);
    u8g2_for_adafruit_gfx.print(tBuf);
  }

  switch (activeSaverId % TOTAL_GAME_SAVERS) {
    case 0:  runColorSaverArkanoid(); break;
    case 1:  runColorSaverInvaders(); break;
    case 2:  runColorSaverSnake(); break;
    case 3:  runColorSaverDino(); break;
    case 4:  runColorSaverTetris(); break;
    case 5:  runColorSaverPong(); break;
    case 6:  runColorSaverMario(); break;
    default: runColorSaverTanks(); break;
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 24.3Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 24.4 ИЗ 25: 4 МАТЕМАТИЧЕСКИХ И ТЕЛЕПАТИЧЕСКИХ ФОКУСА (15..18)
// =========================================================================

// --- ЭКРАН 15: МАГИЧЕСКИЙ КВАДРАТ (9, 18, 27... -> ОДИНАКОВАЯ ИКОНКА) ---
int magicTargetIcon = 0;
int magicGridIcons[100];
bool magicRevealed = false;

void initMagicSquare() {
  magicTargetIcon = random(0, 9);
  magicRevealed = false;
  for (int i = 0; i < 100; i++) {
    if (i > 0 && i % 9 == 0 && i <= 81) {
      magicGridIcons[i] = magicTargetIcon;
    } else {
      int r = random(0, 9);
      if (r == magicTargetIcon) r = (r + 1) % 9;
      magicGridIcons[i] = r;
    }
  }
}

void drawMagicSquarePage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 4, 224, 26, 7, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(34, 22);
  u8g2_for_adafruit_gfx.print("МАГИЧЕСКИЙ КВАДРАТ");

  if (!magicRevealed) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(10, 41);
    u8g2_for_adafruit_gfx.print("Загадай 10..99, вычти сумму цифр:");

    const uint16_t icCols[9] = { C_YELLOW, C_RED, C_CYAN, C_BLUE, C_ORANGE, C_GREEN, C_PINK, C_GREEN, C_PURPLE };
    display.setFont(NULL);
    display.setTextSize(1);
    for (int idx = 0; idx < 25; idx++) {
      int num = 1 + idx * 4;
      int col = idx % 5;
      int row = idx / 5;
      int x = 8 + col * 46;
      int y = 47 + row * 32;
      display.fillRoundRect(x, y, 42, 28, 4, C_DARK_CARD);
      display.setTextColor(C_WHITE);
      display.setCursor(x + 4, y + 10);
      display.print(num);
      int ic = magicGridIcons[num];
      display.drawBitmap(x + 28, y + 10, magic_icons[ic], 8, 8, icCols[ic]);
    }
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(18, 229);
    u8g2_for_adafruit_gfx.print("1 тап — угадать символ!");
  } else {
    display.fillRoundRect(20, 44, 200, 144, 14, C_DARK_CARD);
    display.drawRoundRect(20, 44, 200, 144, 14, C_PINK);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(44, 72);
    u8g2_for_adafruit_gfx.print("Твой символ:");

    for (int r = 0; r < 8; r++) {
      uint8_t rowByte = pgm_read_byte(&magic_icons[magicTargetIcon][r]);
      for (int c = 0; c < 8; c++) {
        if (rowByte & (0x80 >> c)) {
          display.fillRect(96 + c * 6, 96 + r * 6, 5, 5, C_YELLOW);
        }
      }
    }
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(32, 226);
    u8g2_for_adafruit_gfx.print("1 тап — новый фокус");
  }
}

// --- ЭКРАН 16: ДВОИЧНЫЙ ТЕЛЕПАТ (УГАДЫВАНИЕ ЧИСЛА 1..31 ЗА 5 КАРТОЧЕК) ---
int binStep = 0;
int binAccum = 0;

void initBinaryTelepath() {
  binStep = 0;
  binAccum = 0;
}

void answerBinaryTelepath(bool hasNumber) {
  if (binStep < 5) {
    if (hasNumber) binAccum += (1 << binStep);
    binStep++;
    if (binStep == 5) playLevelUpMelody();
    else playTapSound();
  } else {
    initBinaryTelepath();
    playTapSound();
  }
}

void drawBinaryTelepathPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(34, 28);
  u8g2_for_adafruit_gfx.print("ДВОИЧНЫЙ ТЕЛЕПАТ");

  if (binStep < 5) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    char hBuf[36];
    snprintf(hBuf, sizeof(hBuf), "Карта %d/5 (загадай 1..31)", binStep + 1);
    u8g2_for_adafruit_gfx.setCursor(16, 54);
    u8g2_for_adafruit_gfx.print(hBuf);

    display.fillRoundRect(10, 62, 220, 128, 10, C_DARK_CARD);
    display.drawRoundRect(10, 62, 220, 128, 10, C_BLUE);

    int bitMask = (1 << binStep);
    int idx = 0;
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    for (int n = 1; n <= 31; n++) {
      if (n & bitMask) {
        int col = idx % 4;
        int row = idx / 4;
        char nBuf[6];
        snprintf(nBuf, sizeof(nBuf), "%2d", n);
        u8g2_for_adafruit_gfx.setCursor(24 + col * 52, 86 + row * 28);
        u8g2_for_adafruit_gfx.print(nBuf);
        idx++;
      }
    }

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(14, 212);
    u8g2_for_adafruit_gfx.print("1 тап: ЕСТЬ  •  2 тапа: НЕТ");
  } else {
    display.fillRoundRect(14, 52, 212, 140, 14, C_DARK_CARD);
    display.drawRoundRect(14, 52, 212, 140, 14, C_GREEN);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(38, 84);
    u8g2_for_adafruit_gfx.print("Ты загадал число:");

    display.setFont(&FreeSansBold18pt7b);
    display.setTextSize(2);
    display.setTextColor(C_YELLOW);
    String res = String(binAccum);
    int16_t x1, y1; uint16_t w, h;
    display.getTextBounds(res.c_str(), 0, 0, &x1, &y1, &w, &h);
    display.setCursor((240 - w) / 2 - 4, 158);
    display.print(res);
    display.setTextSize(1);
    display.setFont(NULL);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(36, 226);
    u8g2_for_adafruit_gfx.print("1 тап — сыграть ещё");
  }
}

// --- ЭКРАН 17: АЛХИМИК ЧИСЕЛ ---
int alchStep = 0;
int alchAddNum = 6;

void initAlchemistGame() {
  alchStep = 0;
  alchAddNum = random(2, 11) * 2;
}

void drawAlchemistPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
  u8g2_for_adafruit_gfx.setCursor(42, 29);
  u8g2_for_adafruit_gfx.print("АЛХИМИК ЧИСЕЛ");

  display.fillRoundRect(10, 48, 220, 146, 12, C_DARK_CARD);
  display.drawRoundRect(10, 48, 220, 146, 12, C_YELLOW);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);

  if (alchStep == 0) {
    drawWrappedUtf8("1. Загадай любое число от 1 до 50 в уме.", 20, 84, 200, 25, 4);
  } else if (alchStep == 1) {
    drawWrappedUtf8("2. Умножь его на 2 и прибавь " + String(alchAddNum) + ".", 20, 84, 200, 25, 4);
  } else if (alchStep == 2) {
    drawWrappedUtf8("3. Раздели результат на 2 и вычти задуманное число.", 20, 84, 200, 25, 4);
  } else {
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(44, 82);
    u8g2_for_adafruit_gfx.print("В уме осталось:");
    display.setFont(&FreeSansBold18pt7b);
    display.setTextSize(2);
    display.setTextColor(C_YELLOW);
    String ans = String(alchAddNum / 2);
    int16_t x1, y1; uint16_t w, h;
    display.getTextBounds(ans.c_str(), 0, 0, &x1, &y1, &w, &h);
    display.setCursor((240 - w) / 2 - 4, 158);
    display.print(ans);
    display.setTextSize(1);
    display.setFont(NULL);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(32, 226);
  u8g2_for_adafruit_gfx.print(alchStep < 3 ? "1 тап — следующий шаг" : "1 тап — начать заново");
}

// --- ЭКРАН 18: ТЕЛЕПАТ «СТРАНА И ЗВЕРЬ» ---
int caStep = 0;

void initCountryAnimalGame() {
  caStep = 0;
}

void drawCountryAnimalPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 32, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(44, 29);
  u8g2_for_adafruit_gfx.print("СТРАНА И ЗВЕРЬ");

  display.fillRoundRect(10, 48, 220, 146, 12, C_DARK_CARD);
  display.drawRoundRect(10, 48, 220, 146, 12, C_PURPLE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);

  if (caStep == 0) {
    drawWrappedUtf8("1. Загадай число от 1 до 9 и умножь его на 9.", 20, 84, 200, 25, 4);
  } else if (caStep == 1) {
    drawWrappedUtf8("2. Сложи цифры числа (напр. 18 -> 1+8=9) и вычти 5.", 20, 84, 200, 25, 4);
  } else if (caStep == 2) {
    drawWrappedUtf8("3. Возьми букву алфавита по номеру (1=А, 2=Б...) и загадай страну.", 20, 78, 200, 24, 4);
  } else if (caStep == 3) {
    drawWrappedUtf8("4. На третью букву этой страны загадай животное!", 20, 84, 200, 25, 4);
  } else {
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    drawWrappedUtf8("В Дании не водятся носороги, мяу!", 22, 92, 196, 26, 4);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(32, 226);
  u8g2_for_adafruit_gfx.print(caStep < 4 ? "1 тап — далее" : "1 тап — сначала");
}
// =========================================================================
// КОНЕЦ БЛОКА 24.4 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 25.1 ИЗ 25: ВЕБ-ПУЛЬТ В PROGMEM (ЧАСТЬ 1: ЭКРАНЫ 0..21)
// =========================================================================
const char WEB_HEAD[] PROGMEM = R"rawliteral(<!DOCTYPE html><html lang='ru'><head>
<meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>Кот-Батон Пульт V7.5 PRO</title><style>
body{font-family:sans-serif;background:#0f172a;color:#f8fafc;margin:0;padding:12px;max-width:480px;margin:auto}
h2{text-align:center;color:#38bdf8;margin:4px 0 12px}
.card{background:#1e293b;border-radius:12px;padding:12px;margin-bottom:10px}
.title{font-size:11px;text-transform:uppercase;color:#94a3b8;margin-bottom:8px;letter-spacing:0.5px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.grid3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
button{background:#334155;color:#fff;border:none;padding:11px 6px;border-radius:9px;font-size:13px;font-weight:bold;cursor:pointer}
button:active{background:#0284c7}
.accent{background:#0284c7}.tama{background:#059669}.mute{background:#b45309}.danger{background:#be123c}.purp{background:#7c3aed}
.row{display:flex;gap:8px;margin-bottom:8px}
input,select{flex:1;padding:10px;border-radius:9px;border:1px solid #475569;background:#0f172a;color:#fff;font-size:14px;width:100%;box-sizing:border-box}
.send-btn{width:100%;padding:12px;font-size:15px;margin-top:4px}
#reply{margin-top:8px;padding:10px;border-radius:9px;background:#0f172a;border:1px solid #334155;font-size:14px;color:#e0f2fe;min-height:40px;white-space:pre-wrap;word-wrap:break-word}
.err-box{margin-top:8px;padding:9px;border-radius:9px;background:#450a0a;border:1px solid #ef4444;color:#fecaca;font-size:13px;display:none}
.st-txt{margin-top:6px;font-size:13px;color:#38bdf8}
</style></head><body><h2>🐱 Кот-Батон V7.5 PRO</h2>

<div class='card'><div class='title'>😂 1. Анекдот / Шутка от ИИ</div>
<button class='accent send-btn' onclick="cmd('joke=1')">🎲 Новый анекдот ИИ</button>
<div id='reply'>)rawliteral";

const char WEB_MID[] PROGMEM = R"rawliteral(</div><div id='aiErrBox' class='err-box'></div></div>

<div class='card'><div class='title'>📱 2. Экраны (22 шт, повтор = 1 тап)</div>
<div class='grid' style='margin-bottom:8px'>
<button class='accent' onclick="cmd('page=0')">👀 0. Глаза (Домой)</button>
<button class='tama' onclick="cmd('nextpage=1')">➡️ След. экран</button>
</div>
<div class='grid3'>
<button onclick="cmd('page=1')">🕒 1. Часы</button>
<button onclick="cmd('page=2')">🌤 2. Погода (5)</button>
<button onclick="cmd('page=3')">🖼 3. Открытки</button>
<button class='tama' onclick="cmd('page=4')">🐱 4. Тамагочи</button>
<button onclick="cmd('page=5')">😂 5. Анекдот</button>
<button class='purp' onclick="cmd('page=6')">🔮 6. Оракул</button>
<button class='purp' onclick="cmd('page=7')">📈 7. Биоритмы</button>
<button onclick="cmd('page=8')">📅 8. Календарь</button>
<button onclick="cmd('page=9')">🎉 9. Какой день</button>
<button onclick="cmd('page=10')">💱 10. Валюты</button>
<button onclick="cmd('page=11')">🌙 11. Луна</button>
<button onclick="cmd('page=12')">☀️ 12. Солнце</button>
<button onclick="cmd('page=13')">✌️ 13. Игра К-Н-Б</button>
<button onclick="cmd('page=14')">🎲 14. Кубик D6</button>
<button onclick="cmd('page=15')">🪙 15. Монетка</button>
<button onclick="cmd('page=16')">🎯 16. D12 / D20</button>
<button onclick="cmd('page=17')">✨ 17. Квадрат</button>
<button onclick="cmd('page=18')">🧠 18. Телепат</button>
<button onclick="cmd('page=19')">⚗️ 19. Алхимик</button>
<button onclick="cmd('page=20')">🦏 20. Дания</button>
<button onclick="cmd('page=21')">⚙️ 21. Система</button>
</div>
<button class='mute send-btn' style='margin-top:8px' onclick="cmd('saver=1')">🎮 Игровая заставка (8 игр)</button>

<div class='title' style='margin-top:10px'>🐱 Уход за Тамагочи-Котом и Праздники</div>
<div class='grid3' style='margin-bottom:8px'>
<button class='tama' onclick="cmd('cat_feed=1')">🐟 Покормить</button>
<button class='tama' onclick="cmd('cat_play=1')">🧶 Поиграть</button>
<button class='tama' onclick="cmd('cat_sleep=1')">💤 Сон / Подъём</button>
</div>
<div class='grid3'>
<button onclick="cmd('hol=1')">🎄 Новый год</button>
<button onclick="cmd('hol=2')">⭐ Рождество</button>
<button onclick="cmd('hol=3')">🎖 23 Февраля</button>
<button onclick="cmd('hol=4')">🌷 8 Марта</button>
<button onclick="cmd('hol=5')">🎈 1 Мая</button>
<button onclick="cmd('hol=6')">🎆 9 Мая</button>
<button onclick="cmd('p_time=1')">🌅 Утро</button>
<button onclick="cmd('p_time=2')">☀️ День</button>
<button onclick="cmd('p_time=3')">🌇 Вечер</button>
<button onclick="cmd('p_time=0')">🌌 Ночь</button>
<button onclick="cmd('p_wth=1')">🌧 Осадки</button>
<button class='accent' onclick="cmd('p_auto=1')">🔄 Авто-откр.</button>
</div></div>

<div class='card'><div class='title'>👆 3. Действия тач-кнопки на текущем экране</div>
<div class='grid3' style='margin-bottom:8px'>
<button class='accent' onclick="cmd('tap=1')">☝️ 1 тап</button>
<button class='tama' onclick="cmd('tap=2')">✌️ 2 тапа</button>
<button class='tama' onclick="cmd('tap=3')">🤟 3 тапа</button>
</div>
<div class='grid3'>
<button onclick="cmd('joke=1')">😂 Анекдот</button>
<button onclick="cmd('rps=1')">✊ К-Н-Б</button>
<button onclick="cmd('d6=1')">🎲 Бросок D6</button>
<button onclick="cmd('coin=1')">🪙 Монетка</button>
<button onclick="cmd('dpoly=1')">🎯 D12/D20</button>
<button onclick="cmd('saver=1')">🕹 След. игра</button>
</div></div>)rawliteral";
// =========================================================================
// КОНЕЦ БЛОКА 25.1 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 25.2 ИЗ 25: ВЕБ-ПУЛЬТ В PROGMEM (ЧАСТЬ 2: 10 РОЛЕЙ И НАСТРОЙКИ)
// =========================================================================
const char WEB_TAIL[] PROGMEM = R"rawliteral(<div class='card'><div class='title'>🎭 4. Характер Кота-Батона (10 ролей / 100 глаз)</div><div class='grid'>
<button class='tama' onclick="cmd('char=0')">🐱 Кот-Батон</button>
<button class='tama' onclick="cmd('char=1')">🤓 Учёный</button>
<button class='tama' onclick="cmd('char=2')">😈 Хулиган</button>
<button class='tama' onclick="cmd('char=3')">✨ Мечтатель</button>
<button class='tama' onclick="cmd('char=4')">🤖 Робот</button>
<button class='tama' onclick="cmd('char=5')">👑 Принцесса</button>
<button class='tama' onclick="cmd('char=6')">🎬 Мультяшка</button>
<button class='tama' onclick="cmd('char=7')">🌸 Аниме</button>
<button class='purp' onclick="cmd('char=8')">🦉 Совёнок</button>
<button class='purp' onclick="cmd('char=9')">🚀 Космик</button>
</div><div style='margin-top:8px'>
<button id='autoMoodBtn' class='accent' style='width:100%' onclick='toggleAutoMood()'>🔄 Автосмена ролей: ВКЛ/ВЫКЛ</button>
</div></div>

<div class='card'><div class='title'>📈 5. Биоритмы (Дата рождения для Экрана 7)</div>
<div class='row'><input type='date' id='bDate'><button class='tama' style='width:auto;padding:0 14px' onclick='saveBirth()'>💾 Сохранить</button></div>
<div id='birthStatus' class='st-txt'></div></div>

<div class='card'><div class='title'>🔊 6. Звук, яркость и сенсор</div><div class='grid'>
<button class='accent' onclick="cmd('bright=1')">💡 Яркость экрана</button>
<button class='accent' onclick="cmd('sound=1')">🎵 Мелодия (15 шт)</button>
<button id='muteBtn' class='tama' onclick='toggleMute()'>🔔 Звук: ВКЛ/ВЫКЛ</button>
<button id='touchBtn' class='tama' onclick='toggleTouch()'>👆 Тач-кнопка: ВКЛ/ВЫКЛ</button>
</div></div>

<div class='card'><div class='title'>🌍 7. Город и часовой пояс</div>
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
<button class='tama' style='width:100%' onclick='saveCity()'>📍 Применить город</button>
<div id='cityStatus' class='st-txt'></div></div>

<div class='card'><div class='title'>🔑 8. API-ключ нейросети (для анекдотов ИИ)</div><div class='row'><select id='prov' onchange='loadProvKey()'>
<option value='0'>Z.ai GLM-4.5-Flash (Бесплатно)</option>
<option value='3'>GigaChat (Сбер)</option>
<option value='1'>DeepSeek</option>
<option value='2'>Alibaba Qwen</option>
</select></div><div class='row'><input id='apikey' type='text' placeholder='Вставьте API-ключ...'>
<button class='tama' style='width:auto;padding:0 14px' onclick='saveKey()'>💾 Сохранить</button></div><div id='keyStatus' class='st-txt'></div></div>

<div class='card'><div class='title'>📡 9. Настройка Wi-Fi</div>
<div class='row'><select id='wifiScanSel' onchange="if(this.value)document.getElementById('wifiSsidIn').value=this.value;"><option value=''>-- Нажмите «Найти» --</option></select>
<button class='tama' style='width:auto;padding:0 12px' onclick='scanWifi()'>🔍 Найти</button></div>
<div class='row'><input id='wifiSsidIn' placeholder='Или введите имя сети Wi-Fi'></div>
<div class='row'><input id='wifiPassIn' type='text' placeholder='Пароль от Wi-Fi'></div>
<button class='accent' style='width:100%' onclick='saveWifi()'>📶 Сохранить Wi-Fi и перезагрузить</button>
<div id='wifiStatus' class='st-txt'></div>
<button class='danger' style='width:100%;margin-top:8px' onclick='resetWifi()'>🗑 Сбросить Wi-Fi</button></div>

<script>
function cmd(q){if(q==='joke=1')document.getElementById('reply').innerText='Генерирую анекдот...';fetch('/cmd?'+q+'&t='+Date.now(),{cache:'no-store'}).catch(()=>{});}
async function saveBirth(){let d=document.getElementById('bDate').value;if(!d)return;document.getElementById('birthStatus').innerText='Сохраняю...';let r=await fetch('/savebirth?d='+encodeURIComponent(d),{cache:'no-store'});document.getElementById('birthStatus').innerText=await r.text();}
function pickPreset(){let v=document.getElementById('cityPreset').value;if(!v)return;let p=v.split('|');document.getElementById('cityIn').value=p[0];document.getElementById('tzIn').value=p[1];}
async function saveCity(){let c=document.getElementById('cityIn').value.trim();let z=document.getElementById('tzIn').value.trim();if(!c)return;document.getElementById('cityStatus').innerText='Обновляю...';let r=await fetch('/savecity?city='+encodeURIComponent(c)+'&tz='+encodeURIComponent(z),{cache:'no-store'});document.getElementById('cityStatus').innerText=await r.text();}
async function toggleMute(){let r=await(await fetch('/cmd?mute=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('muteBtn');b.innerText=(r==='MUTED')?'🔇 Звук: ВЫКЛ':'🔔 Звук: ВКЛ';b.className=(r==='MUTED')?'mute':'tama';}
async function toggleTouch(){let r=await(await fetch('/cmd?touch=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('touchBtn');b.innerText=(r==='LOCKED')?'🔒 Тач-кнопка: ВЫКЛ':'👆 Тач-кнопка: ВКЛ';b.className=(r==='LOCKED')?'mute':'tama';}
async function toggleAutoMood(){let r=await(await fetch('/cmd?automood=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('autoMoodBtn');b.innerText=(r==='ON')?'🔄 Автороли: ВКЛ':'⏸ Автороли: ВЫКЛ';b.className=(r==='ON')?'accent':'mute';}
function updateAiUi(d){let rep=document.getElementById('reply');let eb=document.getElementById('aiErrBox');if(d.text&&rep.innerText!==d.text)rep.innerText=d.text;if(d.error&&d.error.length>0){eb.style.display='block';eb.innerText='Ошибка ИИ: '+d.error;}else{eb.style.display='none';eb.innerText='';}}
async function loadProvKey(){let p=document.getElementById('prov').value;document.getElementById('keyStatus').innerText='Загружаю...';let k=await(await fetch('/getkey?prov='+p,{cache:'no-store'})).text();document.getElementById('apikey').value=k;document.getElementById('keyStatus').innerText=k?'Ключ загружен':'Ключ не задан';}
async function saveKey(){let k=document.getElementById('apikey').value.trim();let p=document.getElementById('prov').value;document.getElementById('keyStatus').innerText='Сохраняю...';let r=await fetch('/savekey?prov='+p+'&key='+encodeURIComponent(k),{cache:'no-store'});document.getElementById('keyStatus').innerText=await r.text();}
async function scanWifi(){let sel=document.getElementById('wifiScanSel');document.getElementById('wifiStatus').innerText='Сканирую сети...';try{let r=await(await fetch('/scanwifi?t='+Date.now(),{cache:'no-store'})).text();sel.innerHTML=r;document.getElementById('wifiStatus').innerText='Выберите сеть из списка';}catch(e){document.getElementById('wifiStatus').innerText='Ошибка поиска';}}
async function saveWifi(){let s=document.getElementById('wifiSsidIn').value.trim();let p=document.getElementById('wifiPassIn').value;if(!s)return;document.getElementById('wifiStatus').innerText='Сохранено! Перезагрузка...';try{await fetch('/savewifi?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(p),{cache:'no-store'});}catch(e){}}
function resetWifi(){if(confirm('Сбросить Wi-Fi?'))fetch('/cmd?resetwifi=1',{cache:'no-store'});}
window.onload=async()=>{document.getElementById('prov').value=')rawliteral";

void handleAppPage() {
  String thoughtEsc = htmlEscape(aiThought);
  String provStr = String(aiProvider);
  const char* tailEnd = "';loadProvKey();};setInterval(async()=>{try{let d=await(await fetch('/status?t='+Date.now(),{cache:'no-store'})).json();if(!d.busy)updateAiUi(d);}catch(e){}},3500);</script></body></html>";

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
// КОНЕЦ БЛОКА 25.2 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 25.3 (ЧАСТЬ 1) ИЗ 25: API-ОБРАБОТЧИКИ ВЕБ-ПУЛЬТА (ЭКРАНЫ 0..21)
// =========================================================================
bool pendingJokeRequest = false;
bool touchLocked = false;
unsigned long lastUserInteraction = 0;
unsigned long lastWeatherUpdate = 0;
unsigned long lastRatesUpdate = 0;

void initPageOnEnter(int page, unsigned long now) {
  clockSubMode = 0;
  weatherSubPage = 0;
  calMonthOffset = 0;
  sunSubPage = 0;
  bioSubPage = 0;
  if (page == 0)       triggerNextUniqueMoodAndChar();
  else if (page == 3)  {
    forcedHolidayCode = 0;
    forcedDayPhase = -1;
    forcedSeason = -1;
    forcedWeather = -1;
    biomeIndex = (getTodayPostcardHoliday() > 0) ? 11 : getNextUniqueBiome();
    lastPostcardAutoSwitch = now;
  }
  else if (page == 5)  aiPageOpenedTime = now;
  else if (page == 6)  { oracleCardIdx = -1; oracleSpinning = false; }
  else if (page == 13) { rpsChoice = -1; rpsSpinning = false; }
  else if (page == 14) { diceD6Value = -1; diceD6Spin = false; }
  else if (page == 15) { coinState = -1; coinSpin = false; }
  else if (page == 16) { polyDiceValue = -1; polyDiceSpin = false; fortuneCookieActive = false; }
  else if (page == 17) initMagicSquare();
  else if (page == 18) initBinaryTelepath();
  else if (page == 19) initAlchemistGame();
  else if (page == 20) initCountryAnimalGame();
}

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
    currentPage = (currentPage + 1) % TOTAL_PAGES;
    initPageOnEnter(currentPage, now);
    playTapSound();
  }
  if (server.hasArg("page")) {
    int p = server.arg("page").toInt();
    if (p >= 0 && p < TOTAL_PAGES) {
      if (currentPage == p) {
        handleSingleTapAction();
      } else {
        currentPage = p;
        initPageOnEnter(currentPage, now);
        playTapSound();
      }
    }
  }
  if (server.hasArg("hol")) {
    forcedHolidayCode = (uint8_t)constrain(server.arg("hol").toInt(), 1, 6);
    currentPage = 3; playHappySound();
  }
  if (server.hasArg("p_time")) {
    forcedDayPhase = constrain(server.arg("p_time").toInt(), 0, 3);
    currentPage = 3; playTapSound();
  }
  if (server.hasArg("p_sea")) {
    forcedSeason = constrain(server.arg("p_sea").toInt(), 0, 3);
    currentPage = 3; playTapSound();
  }
  if (server.hasArg("p_wth")) {
    forcedWeather = constrain(server.arg("p_wth").toInt(), 0, 1);
    currentPage = 3; playTapSound();
  }
  if (server.hasArg("p_auto")) {
    forcedHolidayCode = 0;
    forcedDayPhase = -1;
    forcedSeason = -1;
    forcedWeather = -1;
    biomeIndex = (getTodayPostcardHoliday() > 0) ? 11 : getNextUniqueBiome();
    lastPostcardAutoSwitch = now;
    currentPage = 3;
    playHappySound();
  }
  if (server.hasArg("mood")) {
    currentPage = 0; triggerNextUniqueMoodAndChar();
    affectionLevel = min(100, affectionLevel + 5); savePreferences(); playTapSound();
  }
  if (server.hasArg("char")) {
    currentPage = 0; startUniqueCharacterCycle(constrain(server.arg("char").toInt(), 0, TOTAL_CHARS - 1));
    savePreferences(); playHappySound();
  }
  if (server.hasArg("automood")) {
    autoMoodEnabled = !autoMoodEnabled; savePreferences();
    if (autoMoodEnabled) triggerNextUniqueMoodAndChar();
    playTapSound(); server.send(200, "text/plain", autoMoodEnabled ? "ON" : "OFF"); return;
  }
  if (server.hasArg("sound"))     { playRandomMelody(); }
  if (server.hasArg("bright"))    { setScreenBrightness(!highBrightness); playTapSound(); }
  if (server.hasArg("mute")) {
    soundMuted = !soundMuted; savePreferences(); if (!soundMuted) playTapSound();
    server.send(200, "text/plain", soundMuted ? "MUTED" : "UNMUTED"); return;
  }
  if (server.hasArg("touch")) {
    touchLocked = !touchLocked; playTapSound();
    server.send(200, "text/plain", touchLocked ? "LOCKED" : "UNLOCKED"); return;
  }
  if (server.hasArg("cat_feed"))  { currentPage = 4; feedTamagotchiCat(); }
  if (server.hasArg("cat_play"))  { currentPage = 4; playTamagotchiCat(); }
  if (server.hasArg("cat_sleep")) { currentPage = 4; toggleSleepTamagotchiCat(); }
  if (server.hasArg("joke"))      { currentPage = 5; aiPageOpenedTime = now; pendingJokeRequest = true; aiThought = "Подбираю анекдот..."; playTapSound(); }
  if (server.hasArg("rps"))       { currentPage = 13; startRpsGame(); }
  if (server.hasArg("d6"))        { currentPage = 14; rollDiceD6(); }
  if (server.hasArg("coin"))      { currentPage = 15; flipCoin(); }
  if (server.hasArg("dpoly"))     { currentPage = 16; rollDicePoly(false); }
  if (server.hasArg("dpoly_sw"))  { currentPage = 16; rollDicePoly(true); }
  if (server.hasArg("saver"))     { isAsleep = true; saverRoundFinished = false; activeSaverId = getNextUniqueSaver(TOTAL_GAME_SAVERS); playTapSound(); }
  if (server.hasArg("resetwifi")) {
    prefs.begin("kotbaton", false); prefs.remove("wifi_ssid"); prefs.remove("wifi_pass"); prefs.end();
    server.send(200, "text/plain", "OK"); delay(500); ESP.restart(); return;
  }
  server.send(200, "text/plain", "OK");
}
void handleWebStatus() {
  server.sendHeader("Connection", "close");
  JSONVar obj; obj["busy"] = pendingJokeRequest; obj["text"] = aiThought; obj["error"] = lastAiError;
  server.send(200, "application/json", JSON.stringify(obj));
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

void handleSaveBirth() {
  server.sendHeader("Connection", "close");
  String d = server.hasArg("d") ? server.arg("d") : "";
  if (d.length() >= 10) {
    int y = d.substring(0, 4).toInt();
    int m = d.substring(5, 7).toInt();
    int day = d.substring(8, 10).toInt();
    if (y >= 1900 && y <= 2026 && m >= 1 && m <= 12 && day >= 1 && day <= 31) {
      birthYear = y; birthMonth = m; birthDay = day;
      saveBirthSettings();
      currentPage = 7; bioSubPage = 0; isAsleep = false;
      lastUserInteraction = millis(); lastActivity = millis();
      playHappySound();
      server.send(200, "text/plain; charset=utf-8", "Дата сохранена!");
      return;
    }
  }
  server.send(400, "text/plain; charset=utf-8", "Неверный формат даты");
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
  String opts;
  opts.reserve(max(1, n) * 64 + 64);
  opts = "<option value=''>-- Выберите сеть (" + String(max(0, n)) + ") --</option>";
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
  server.on("/status", HTTP_GET, handleWebStatus);
  server.on("/getkey", HTTP_GET, handleGetKey);
  server.on("/savekey", HTTP_GET, handleSaveKey);
  server.on("/savebirth", HTTP_GET, handleSaveBirth);
  server.on("/savecity", HTTP_GET, handleSaveCity);
  server.on("/scanwifi", HTTP_GET, handleScanWifi);
  server.on("/savewifi", HTTP_GET, handleSaveWifi);
  server.on("/update", HTTP_POST, []() {
    server.sendHeader("Connection", "close");
    bool ok = !Update.hasError();
    server.send(200, "text/plain; charset=utf-8", ok ? "Успешно! Перезагрузка..." : "Ошибка OTA");
    delay(600);
    if (ok) ESP.restart();
  }, []() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      clearSoundQueue();
      display.fillScreen(C_BG);
      display.setFont(NULL);
      display.setTextSize(2);
      display.setTextColor(C_YELLOW, C_BG);
      display.setCursor(32, 112);
      display.print("OTA UPDATE...");
      display.setTextSize(1);
      pushFrame();
      Update.begin(UPDATE_SIZE_UNKNOWN);
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      Update.write(upload.buf, upload.currentSize);
    } else if (upload.status == UPLOAD_FILE_END) {
      Update.end(true);
    }
  });
  server.begin();
}
// =========================================================================
// КОНЕЦ БЛОКА 25.3 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 25.4А ИЗ 25: ФИЗИКА ГЛАЗ И ТАЧ-КНОПКА (ЭКРАНЫ 0..21)
// =========================================================================
int charBag[TOTAL_CHARS], charBagPos = 99, lastShownChar = -1;
int moodBag[10], moodBagPos = 99, lastShownMood = -1;
int shownMoodsInCycle = 0;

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
  if (charBagPos >= TOTAL_CHARS) {
    for (int i = 0; i < TOTAL_CHARS; i++) charBag[i] = i;
    for (int i = TOTAL_CHARS - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = charBag[i]; charBag[i] = charBag[j]; charBag[j] = tmp;
    }
    if (charBag[0] == lastShownChar) {
      int tmp = charBag[0]; charBag[0] = charBag[TOTAL_CHARS - 1]; charBag[TOTAL_CHARS - 1] = tmp;
    }
    charBagPos = 0;
  }
  lastShownChar = charBag[charBagPos++];
  return lastShownChar;
}

void startUniqueCharacterCycle(int forcedChar = -1) {
  int nextChar = (forcedChar >= 0 && forcedChar < TOTAL_CHARS) ? forcedChar : getNextUniqueCharacter();
  lastShownChar = nextChar;
  refillMoodBagForCurrentChar();
  lastShownMood = moodBag[moodBagPos++];
  applyMood(nextChar, lastShownMood);
}

void triggerNextUniqueMoodAndChar() {
  shownMoodsInCycle++;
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
  else if (currentPage == 3)    {
    forcedHolidayCode = 0;
    forcedDayPhase = -1;
    forcedSeason = -1;
    forcedWeather = -1;
    biomeIndex = getNextUniqueBiome();
    lastPostcardAutoSwitch = millis();
    playTapSound();
  }
  else if (currentPage == 4)    { feedTamagotchiCat(); }
  else if (currentPage == 5)    { aiPageOpenedTime = millis(); pendingJokeRequest = true; playTapSound(); }
  else if (currentPage == 6)    { castOracleReading(); }
  else if (currentPage == 7)    { bioSubPage = (bioSubPage + 1) % 2; playTapSound(); }
  else if (currentPage == 8)    { calMonthOffset = (calMonthOffset + 1) % 12; playTapSound(); }
  else if (currentPage == 10)   { pendingRatesUpdate = true; playTapSound(); }
  else if (currentPage == 12)   { sunSubPage = (sunSubPage + 1) % 2; playTapSound(); }
  else if (currentPage == 13)   { startRpsGame(); }
  else if (currentPage == 14)   { rollDiceD6(); }
  else if (currentPage == 15)   { flipCoin(); }
  else if (currentPage == 16)   { rollDicePoly(false); }
  else if (currentPage == 17) {
    if (!magicRevealed) { magicRevealed = true; playSecretMelody(); }
    else { initMagicSquare(); playTapSound(); }
  }
  else if (currentPage == 18)   { answerBinaryTelepath(true); }
  else if (currentPage == 19) {
    alchStep = (alchStep + 1) % 4;
    if (alchStep == 0) initAlchemistGame();
    if (alchStep == 3) playLevelUpMelody(); else playTapSound();
  }
  else if (currentPage == 20) {
    caStep = (caStep + 1) % 5;
    if (caStep == 4) playSecretMelody(); else playTapSound();
  }
  else playTapSound();
}

void handleDoubleTapAction() {
  if (currentPage == 2) {
    getWeatherAndForecast();
    lastWeatherUpdate = millis();
    playHappySound();
  } else if (currentPage == 4) {
    playTamagotchiCat();
  } else if (currentPage == 6) {
    oracleMode = (oracleMode + 1) % 3;
    castOracleReading();
  } else if (currentPage == 16) {
    rollDicePoly(true);
  } else if (currentPage == 18) {
    answerBinaryTelepath(false);
  } else {
    setScreenBrightness(!highBrightness);
    playTapSound();
  }
}

void handleTripleTapAction() {
  if (currentPage == 4) {
    toggleSleepTamagotchiCat();
  } else if (currentPage == 16) {
    triggerFortuneCookie();
  } else {
    currentPage = 0;
    startUniqueCharacterCycle(-1);
    savePreferences();
    playHappySound();
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 25.4А ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 25.4Б ИЗ 25: СЕНСОР, SETUP() И ГЛАВНЫЙ ЦИКЛ LOOP() (22 ЭКРАНА)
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
    longPressHandled = true;
    tapCount = 0;
    lastActivity = now;
    lastUserInteraction = now;
    isAsleep = false;
    showingWebAddress = true;
    webAddressShownTime = now;
    showWebAppAddressScreen();
  }

  if (!pinState && prevStableState) {
    unsigned long holdDuration = now - touchDownTime;

    if (!isSuperLongHandled && holdDuration >= 800UL) {
      tapCount = 0;
      lastActivity = now;
      lastUserInteraction = now;

      if (showingWebAddress) {
        showingWebAddress = false;
        playTapSound();
      } else if (isAsleep) {
        isAsleep = false;
        shownMoodsInCycle = 0;
        currentPage = 0;
        triggerNextUniqueMoodAndChar();
        playHappySound();
      } else {
        currentPage = (currentPage + 1) % TOTAL_PAGES;
        initPageOnEnter(currentPage, now);
        playTapSound();
      }
    } else if (!isSuperLongHandled && holdDuration >= 45UL) {
      if (isAsleep) {
        isAsleep = false;
        shownMoodsInCycle = 0;
        currentPage = 0;
        triggerNextUniqueMoodAndChar();
        lastActivity = now;
        lastUserInteraction = now;
        playTapSound();
      } else {
        tapCount++;
        lastTapReleaseTime = now;
        lastActivity = now;
        lastUserInteraction = now;
      }
    }
  }

  if (tapCount > 0 && !pinState && (now - lastTapReleaseTime > 320UL)) {
    int count = tapCount;
    tapCount = 0;
    if (count >= 5 && currentPage == 0) {
      triggerSecretAnimation(1);
      playBatmanMelody();
    } else if (count == 4 && currentPage == 0) {
      playRandomMelody();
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
  loadTamagotchiCat();

  leftEye.x = 120 - EYE_SPACING;
  rightEye.x = 120 + EYE_SPACING;
  leftEye.y = EYE_CENTER_Y;
  rightEye.y = EYE_CENTER_Y;
  leftEye.targetX = leftEye.x;
  rightEye.targetX = rightEye.x;
  leftEye.targetY = leftEye.y;
  rightEye.targetY = rightEye.y;

  startUniqueCharacterCycle(currentPersonality);
  shownMoodsInCycle = 1;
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
  } else if (isOfflineMode) {
    aiThought = String(FPSTR(offlineThoughtsList[getNextUniqueThoughtIdx()]));
  }

  lastActivity = millis();
  lastUserInteraction = millis();
  lastAutoScreenTime = millis();
}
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
    }
  }

  if (inConfigMode || (!isOfflineMode && WiFi.status() == WL_CONNECTED)) {
    server.handleClient();
  }
  if (inConfigMode) {
    static int lastSecShown = -1;
    static int lastClientCount = -1;
    static int portalIdlePin = -1;
    static unsigned long portalPressStart = 0;

    if (portalIdlePin == -1) portalIdlePin = digitalRead(TOUCH_PIN);
    bool portalTapExit = false;
    if (digitalRead(TOUCH_PIN) != portalIdlePin) {
      if (portalPressStart == 0) portalPressStart = millis();
      else if (millis() - portalPressStart > 800UL) portalTapExit = true;
    } else {
      portalPressStart = 0;
    }

    unsigned long elapsed = millis() - configPortalStartTime;
    int clients = WiFi.softAPgetStationNum();
    int secLeft = (elapsed < CONFIG_PORTAL_TIMEOUT_MS) ? ((CONFIG_PORTAL_TIMEOUT_MS - elapsed) / 1000) : 0;

    if (secLeft != lastSecShown || clients != lastClientCount) {
      lastSecShown = secLeft;
      lastClientCount = clients;
      drawConfigPortalScreen(secLeft);
    }

    if ((clients == 0 && elapsed >= CONFIG_PORTAL_TIMEOUT_MS) || portalTapExit) {
      portalIdlePin = -1;
      portalPressStart = 0;
      inConfigMode = false;
      isOfflineMode = true;
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_OFF);
      aiThought = String(FPSTR(offlineThoughtsList[getNextUniqueThoughtIdx()]));
      lastActivity = millis();
      lastUserInteraction = millis();
      playHappySound();
    }
    delay(5);
    return;
  }

  handleTouchButton();
  updateTamagotchiCat();
  updateSoundPlayer();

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

  if (pendingJokeRequest) {
    fetchAiThought();
    pendingJokeRequest = false;
    lastActivity = millis();
    lastUserInteraction = millis();
  }

  if (pendingRatesUpdate) {
    display.fillScreen(C_BG);
    drawCurrencyPage();
    pushFrame();
    fetchCurrencyRates();
    pendingRatesUpdate = false;
    lastRatesUpdate = millis();
    playHappySound();
  }

  time_t nowSec = time(nullptr);
  if (nowSec >= 1600000000) {
    struct tm tNow;
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&nowSec, &tNow);
    if (tNow.tm_min == 0 && tNow.tm_sec < 3 && tNow.tm_hour != lastChimeHour) {
      lastChimeHour = tNow.tm_hour;
      playHourlyMelody();
    }
  }

  now = millis();
  unsigned long idleElapsed = (now >= lastUserInteraction) ? (now - lastUserInteraction) : 0;

  if (!isAsleep && currentPage != 3 && idleElapsed > 35000UL) {
    if (currentPage != 0 || clockSubMode != 0 || weatherSubPage != 0 || calMonthOffset != 0 || sunSubPage != 0 || bioSubPage != 0) {
      if (currentPage != 0) triggerNextUniqueMoodAndChar();
      currentPage = 0;
      clockSubMode = 0;
      weatherSubPage = 0;
      calMonthOffset = 0;
      sunSubPage = 0;
      bioSubPage = 0;
    }
  }

  bool readyForSaver = (currentPage == 0) ? (shownMoodsInCycle >= 100 && idleElapsed > 8000UL) : (idleElapsed > 90000UL);
  if (!isAsleep && currentPage != 3 && readyForSaver) {
    shownMoodsInCycle = 0;
    isAsleep = true;
    saverRoundFinished = false;
    activeSaverId = getNextUniqueSaver(TOTAL_GAME_SAVERS);
  }

  if (isAsleep) {
    drawColorScreensaverPage();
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
    case 3:  drawLivePostcardPage(); break;
    case 4:  drawTamagotchiCatPage(); break;
    case 5:  drawAiThoughtPage(); break;
    case 6:  drawOraclePage(); break;
    case 7:  drawBiorhythmsPage(); break;
    case 8:  drawCalendarPage(); break;
    case 9:  drawTodayInfoPage(); break;
    case 10: drawCurrencyPage(); break;
    case 11: drawMoonPhasePage(); break;
    case 12: drawSunInfoPage(); break;
    case 13: drawRpsPage(); break;
    case 14: drawDiceD6Page(); break;
    case 15: drawCoinPage(); break;
    case 16: drawPolyDicePage(); break;
    case 17: drawMagicSquarePage(); break;
    case 18: drawBinaryTelepathPage(); break;
    case 19: drawAlchemistPage(); break;
    case 20: drawCountryAnimalPage(); break;
    case 21: drawSystemMonitorPage(); break;
    default: currentPage = 0; break;
  }

  pushFrame();
  delay(20);
}
// =========================================================================
// КОНЕЦ БЛОКА 25.4Б ИЗ 25 — ВСЯ ПРОШИВКА СОБРАНА!
// =========================================================================
