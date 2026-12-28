/*
 * =========================================================================
 * ПРОЕКТ: KotBaton_Kawaii.ino (Умный настольный питомец «Кот-Батон» V8.0)
 * =========================================================================
 * ОПИСАНИЕ:
 *   Настольный интерактивный робот-компаньон на базе ESP32-C3 SuperMini
 *   с цветным IPS-дисплеем ST7789 (240x240), 17 рабочими экранами,
 *   новым плавным Кавайным существом (30 морфинг-эмоций со звуковыми
 *   откликами на 1/2/3 тапа), 10 классическими персонажами (100 глаз),
 *   фигуркой Тамагочи-Кота в полный рост, погодной метеостанцией, курсами
 *   ЦБ РФ со стрелками тренда, ИИ-анекдотами (Z.ai, GigaChat, DeepSeek,
 *   Qwen), Оракулом, Биоритмами, 16 длинными мелодиями (включая «Бумер»),
 *   веб-пультом и 8 ретро-заставками в духе Windows / авторисования.
 *
 * ПОРЯДОК 17 ЭКРАНОВ (TOTAL_PAGES = 17):
 *   0: Персонажи (10 ролей, 100 глаз — уход в заставку после полного круга)
 *   1: Кавайное существо (30 плавных эмоций + реакции на 1/2/3 тапа, без автовыхода)
 *   2: Часы и Мировое время
 *   3: Погода (5 вкладок: Сейчас, Метео, 3 дня, Воздух/УФ, Бури Kp)
 *   4: Тамагочи-Кот (фигурка в полный рост: 1-Еда, 2-Игра, 3-Сон)
 *   5: Анекдот и шутка от ИИ
 *   6: Оракул (Таро, Руны Одина, И-Цзин)
 *   7: Биоритмы дня (шкалы + график на 7 дней)
 *   8: Календарь с праздниками
 *   9: Какой сегодня день (366 событий)
 *  10: Курсы валют ЦБ РФ (USD, EUR, CNY + Ставка ЦБ)
 *  11: Фазы Луны
 *  12: Солнце и Фоточас
 *  13: Игра «Камень-Ножницы-Бумага»
 *  14: 3D-Кубик D6
 *  15: 3D-Монетка с чеканкой (Орёл / Решка)
 *  16: Системный монитор V8.0
 *
 * АППАРАТНАЯ ЧАСТЬ:
 *   - Микроконтроллер: ESP32-C3 SuperMini (Wi-Fi AP 8.5 dBm / STA 11 dBm)
 *   - Дисплей:         TFT IPS/SPI ST7789 240x240 пикселей
 *                      SCLK = GPIO 4, MOSI = GPIO 6, DC = GPIO 3,
 *                      RST = GPIO 10, CS = -1, BLK (подсветка) = GPIO 5
 *   - Звук:            Пассивный пьезобузер на GPIO 2 (ШИМ канал 1)
 *   - Управление:      Сенсорная кнопка TTP223 на GPIO 7 + Веб-пульт
 * =========================================================================
 */

// =========================================================================
// НАЧАЛО БЛОКА 1 ИЗ 24: БИБЛИОТЕКИ, ПИНЫ, ПАЛИТРА И ПРОТОТИПЫ ФУНКЦИЙ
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

// Описание параметров лица Кавайного существа (объявлено вверху для Arduino IDE)
struct FaceParams {
  float eyeW, eyeH, eyeR, pupilR;
  float topLid, botLid;
  float browAngle, browOffset;
  float mouthCurve, mouthWidth, mouthOpen;
  float blush, asym;
  uint8_t r, g, b;
  uint8_t voiceGrp; // 0=Спокойствие, 1=Радость, 2=Восторг, 3=Любопытство, 4=Удивление, 5=Грусть, 6=Недовольство, 7=Зевок
};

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
void drawKawaiiMorphPage();
void setNextEmotion(int idx, bool withVoice, unsigned long durationMs = 1800UL);
void playKawaiiVoiceGroup(int voiceGrp);
void startRpsGame();
void drawAiThoughtPage();
void rollDiceD6();
void flipCoin();
void showWebAppAddressScreen();
void setupWebServerRoutes();
void handleSingleTapAction();
void handleDoubleTapAction();
void handleTripleTapAction();
void startUniqueCharacterCycle(int forcedChar);
void triggerNextUniqueMoodAndChar();
int getNextUniqueSaver(int totalSavers);
bool smartConnectWiFi(bool silentBackground);
void feedTamagotchiCat();
void playTamagotchiCat();
void toggleSleepTamagotchiCat();
// =========================================================================
// КОНЕЦ БЛОКА 1 ИЗ 24
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 2 ИЗ 24: БИТОВЫЕ ИКОНКИ В PROGMEM (ЭКОНОМИЯ RAM)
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

// Мини-иконки прогноза на 3 дня (16x16) и декоративные значки (16x16)
const unsigned char mini_sun[] PROGMEM = { 0x00,0x00,0x01,0x80,0x00,0x00,0x10,0x08,0x04,0x20,0x03,0xc0,0x27,0xe4,0x07,0xe0,0x07,0xe0,0x27,0xe4,0x03,0xc0,0x04,0x20,0x10,0x08,0x00,0x00,0x01,0x80,0x00,0x00 };
const unsigned char mini_cloud[] PROGMEM = { 0x00,0x00,0x00,0x00,0x01,0xc0,0x07,0xe0,0x0f,0xf0,0x1f,0xf8,0x1f,0xf8,0x3f,0xfc,0x3f,0xfc,0x7f,0xfe,0x3f,0xfe,0x1f,0xfc,0x0f,0xf0,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char mini_rain[] PROGMEM = { 0x00,0x00,0x00,0x00,0x01,0xc0,0x07,0xe0,0x0f,0xf0,0x1f,0xf8,0x1f,0xf8,0x3f,0xfc,0x3f,0xfc,0x7f,0xfe,0x3f,0xfe,0x1f,0xfc,0x00,0x00,0x44,0x44,0x22,0x22,0x11,0x11 };
const unsigned char bmp_heart[] PROGMEM = { 0x00,0x00,0x0c,0x60,0x1e,0xf0,0x3f,0xf8,0x7f,0xfc,0x7f,0xfc,0x7f,0xfc,0x3f,0xf8,0x1f,0xf0,0x0f,0xe0,0x07,0xc0,0x03,0x80,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_zzz[] PROGMEM = { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x3c,0x00,0x0c,0x00,0x18,0x00,0x30,0x00,0x7e,0x00,0x00,0x3c,0x00,0x0c,0x00,0x18,0x00,0x30,0x00,0x7c,0x00,0x00,0x00,0x00,0x00 };
// =========================================================================
// КОНЕЦ БЛОКА 2 ИЗ 24
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 3 ИЗ 24: БУЗЕР (ТОЧНЫЙ ПЛЕЕР) И 20 УЗНАВАЕМЫХ МЕЛОДИЙ
// =========================================================================
bool soundMuted = false;
uint16_t sqCurrentFreq = 0;

struct SoundNote {
  uint16_t freq;
  uint16_t dur;
};

#define MAX_SOUND_QUEUE 96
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
  sqCurrentFreq = 0;
  ledcWriteTone(1, 0);
}

void playNote(int freq, int dur) {
  if (soundMuted || isSilentNightTime()) return;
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
    sqCurrentFreq = 0;
    sqIsPause = true;
    sqNoteEndTime = now + 22;
    return;
  }

  sqIsPause = false;
  if (sqHead == sqTail) {
    sqNoteEndTime = 0;
    sqCurrentFreq = 0;
    ledcWriteTone(1, 0);
    return;
  }

  SoundNote n = soundQueue[sqHead];
  sqHead = (sqHead + 1) % MAX_SOUND_QUEUE;
  sqCurrentFreq = n.freq;
  ledcWriteTone(1, n.freq);
  sqNoteEndTime = now + n.dur;
}

void playMelodyArr(const int* freqs, const int* durs, int count, int defaultDur = 110) {
  clearSoundQueue();
  for (int i = 0; i < count; i++) {
    playNote(freqs[i], durs ? durs[i] : defaultDur);
  }
}

void playHappySound()    { clearSoundQueue(); playNote(1047, 90); playNote(1319, 220); }
void playHourlyMelody()  { clearSoundQueue(); playNote(659, 180); playNote(523, 180); playNote(587, 180); playNote(392, 340); }
void playTapSound()      { if (sqHead == sqTail && sqNoteEndTime == 0) playNote(980, 32); }

// 1. Тема из к/ф «Бумер» (Мобильник)
void playBumerMelody() {
  const int n[] = {
    659, 988, 0,
    988, 1047, 988, 784, 880, 0,
    880, 988, 880, 698, 784, 0,
    784, 880, 784, 659, 659
  };
  const int d[] = {
    160, 620, 240,
    150, 150, 150, 150, 560, 200,
    150, 150, 150, 150, 560, 200,
    150, 150, 150, 180, 650
  };
  playMelodyArr(n, d, 20);
}

// 2. Super Mario Bros
void playMarioMelody() {
  const int n[] = {
    659, 659, 0, 659, 0, 523, 659, 0, 784, 0, 392, 0,
    523, 0, 392, 0, 330, 0, 440, 494, 466, 440,
    392, 659, 784, 880, 698, 784, 0, 659, 523, 587, 494
  };
  const int d[] = {
    120, 120, 100, 120, 100, 120, 140, 100, 220, 220, 220, 220,
    180, 100, 180, 100, 180, 100, 150, 150, 110, 180,
    140, 140, 140, 180, 120, 150, 90, 160, 120, 120, 260
  };
  playMelodyArr(n, d, 33);
}

// 3. Тетрис (Коробейники)
void playTetrisMelody() {
  const int n[] = {
    659, 494, 523, 587, 523, 494, 440, 440, 523, 659, 587, 523, 494,
    494, 523, 587, 659, 523, 440, 440, 0,
    587, 698, 880, 784, 698, 659, 523, 659, 587, 523, 494, 523, 587, 659, 523, 440, 440
  };
  const int d[] = {
    240, 120, 120, 240, 120, 120, 240, 120, 120, 240, 120, 120, 280,
    120, 120, 240, 240, 240, 240, 300, 120,
    240, 120, 240, 120, 120, 280, 120, 240, 120, 120, 240, 120, 240, 240, 240, 240, 340
  };
  playMelodyArr(n, d, 38);
}

// 4. Имперский марш (Звёздные войны)
void playImperialMarch() {
  const int n[] = {
    440, 440, 440, 349, 523, 440, 349, 523, 440, 0,
    659, 659, 659, 698, 523, 415, 349, 523, 440, 0,
    880, 440, 440, 880, 831, 784, 740, 698, 740, 0,
    466, 622, 587, 554, 523, 494, 523
  };
  const int d[] = {
    280, 280, 280, 200, 90, 280, 200, 90, 440, 120,
    280, 280, 280, 200, 90, 280, 200, 90, 440, 120,
    280, 200, 90, 280, 200, 90, 90, 90, 200, 100,
    140, 280, 200, 90, 90, 90, 380
  };
  playMelodyArr(n, d, 37);
}

// 5. Гарри Поттер (Тема Хедвиг — точные ноты)
void playHarryPotter() {
  const int n[] = {
    494, 659, 784, 740, 659, 988, 880, 740,
    659, 784, 740, 622, 698, 494, 0,
    494, 659, 784, 740, 659, 988, 1175, 1109, 1047,
    831, 1047, 988, 932, 466, 784, 659
  };
  const int d[] = {
    170, 260, 100, 170, 340, 170, 480, 480,
    260, 100, 170, 340, 170, 500, 110,
    170, 260, 100, 170, 340, 170, 340, 170, 340,
    170, 260, 100, 170, 340, 170, 540
  };
  playMelodyArr(n, d, 31);
}

// 6. Пираты Карибского моря
void playPiratesMelody() {
  const int n[] = {
    440, 523, 587, 587, 587, 659, 698, 698, 698, 784, 659, 659, 587, 523, 523, 587, 0,
    440, 523, 587, 587, 587, 659, 698, 698, 698, 784, 659, 659, 587, 523, 587
  };
  const int d[] = {
    110, 110, 220, 220, 110, 110, 220, 220, 110, 110, 220, 220, 110, 110, 110, 300, 80,
    110, 110, 220, 220, 110, 110, 220, 220, 110, 110, 220, 220, 110, 110, 380
  };
  playMelodyArr(n, d, 32);
}

// 7. Mortal Kombat (Techno Syndrome — короткий законченный фрагмент)
void playBatmanMelody() {
  const int n[] = {
    440, 440, 523, 440, 587, 440, 659, 587,
    523, 523, 659, 523, 784, 523, 659, 523,
    392, 392, 494, 392, 523, 392, 587, 523,
    349, 349, 440, 349, 523, 494, 440
  };
  const int d[] = {
    115, 115, 115, 115, 115, 115, 115, 115,
    115, 115, 115, 115, 115, 115, 115, 115,
    115, 115, 115, 115, 115, 115, 115, 115,
    115, 115, 115, 115, 130, 130, 480
  };
  playMelodyArr(n, d, 31);
}

// 8. Пакман (Pac-Man)
void playPacmanMelody() {
  const int n[] = {
    494, 988, 740, 622, 988, 740, 622, 0,
    523, 1047, 784, 659, 1047, 784, 659, 0,
    494, 988, 740, 622, 988, 740, 622, 0,
    622, 659, 698, 698, 740, 784, 784, 831, 880, 988
  };
  const int d[] = {
    110, 110, 110, 110, 80, 140, 220, 60,
    110, 110, 110, 110, 80, 140, 220, 60,
    110, 110, 110, 110, 80, 140, 220, 60,
    80, 80, 120, 80, 80, 120, 80, 80, 120, 280
  };
  playMelodyArr(n, d, 34);
}

// 9. Nokia Tune
void playNokiaTune() {
  const int n[] = {
    1319, 1175, 740, 831, 1175, 1109, 659, 740, 1109, 988, 587, 659, 988
  };
  const int d[] = {
    125, 125, 250, 250, 125, 125, 250, 250, 125, 125, 250, 250, 550
  };
  playMelodyArr(n, d, 13);
}
// 10. В траве сидел кузнечик
void playKuznechik() {
  const int n[] = {
    440, 330, 440, 330, 440, 415, 415, 0,
    415, 330, 415, 330, 415, 440, 440, 0,
    440, 330, 440, 330, 440, 415, 415, 0,
    415, 330, 415, 330, 415, 440, 0,
    440, 494, 494, 494, 494, 494, 0,
    494, 523, 523, 523, 523, 523, 0,
    523, 494, 440, 415, 440
  };
  const int d[] = {
    150, 150, 150, 150, 150, 150, 280, 70,
    150, 150, 150, 150, 150, 150, 280, 70,
    150, 150, 150, 150, 150, 150, 280, 70,
    150, 150, 150, 150, 150, 300, 90,
    150, 140, 140, 140, 140, 280, 60,
    150, 140, 140, 140, 140, 280, 60,
    150, 150, 150, 150, 420
  };
  playMelodyArr(n, d, 50);
}

// 11. В лесу родилась ёлочка
void playYolochka() {
  const int n[] = {
    392, 659, 659, 587, 659, 523, 392, 392,
    392, 659, 659, 698, 880, 784, 0,
    784, 587, 587, 698, 698, 659, 587, 523,
    392, 659, 659, 587, 659, 523
  };
  const int d[] = {
    170, 320, 170, 170, 170, 320, 170, 240,
    170, 320, 170, 170, 170, 440, 90,
    170, 320, 170, 170, 170, 170, 170, 320,
    170, 320, 170, 170, 170, 480
  };
  playMelodyArr(n, d, 29);
}

void playLevelUpMelody() {
  const int n[] = { 659, 784, 1319, 1047, 1175, 1568, 0, 1319, 1568, 2637, 2093, 2349, 3136 };
  playMelodyArr(n, nullptr, 13, 95);
}
void playSecretMelody() {
  const int n[] = { 1568, 1480, 1245, 880, 831, 1319, 1661, 2093, 0, 1568, 1661, 2093, 2637 };
  playMelodyArr(n, nullptr, 13, 100);
}
void playMusicMelody() {
  const int n[] = { 523, 659, 784, 1047, 784, 1047, 1319, 1047, 784, 659, 523, 784, 1047 };
  playMelodyArr(n, nullptr, 13, 100);
}
void playR2D2Sound() {
  const int n[] = { 1800, 2400, 1400, 2900, 1600, 2200, 3100, 1500, 2600, 1900, 3300, 2100, 2800 };
  playMelodyArr(n, nullptr, 13, 65);
}

// 17. Главная тема из сериала «Бригада»
void playBrigadaMelody() {
  const int n[] = {
    440, 523, 659, 880, 831, 659, 587, 659, 0,
    440, 523, 659, 988, 880, 784, 659, 0,
    587, 698, 880, 1047, 988, 880, 784, 880
  };
  const int d[] = {
    170, 170, 170, 420, 170, 170, 170, 460, 110,
    170, 170, 170, 420, 170, 170, 460, 110,
    170, 170, 170, 380, 170, 170, 170, 540
  };
  playMelodyArr(n, d, 25);
}

// 18. Катюша
void playKatyushaMelody() {
  const int n[] = {
    440, 494, 523, 440, 523, 523, 494, 440, 494, 330, 0,
    494, 523, 587, 494, 587, 587, 523, 494, 440, 0,
    659, 880, 784, 880, 784, 698, 698, 659, 587, 659, 440, 0,
    698, 587, 659, 523, 494, 330, 523, 494, 440
  };
  const int d[] = {
    260, 130, 260, 130, 130, 130, 130, 130, 260, 260, 70,
    260, 130, 260, 130, 130, 130, 130, 130, 380, 80,
    260, 260, 260, 130, 130, 130, 130, 130, 260, 260, 260, 70,
    260, 130, 260, 130, 130, 130, 130, 130, 460
  };
  playMelodyArr(n, d, 42);
}

// 19. Миссия невыполнима (Mission: Impossible)
void playMissionImpossible() {
  const int n[] = {
    784, 0, 784, 0, 932, 1047, 784, 0, 784, 0, 698, 740,
    784, 0, 784, 0, 932, 1047, 784, 0, 784, 0, 698, 740,
    932, 784, 587, 0, 932, 784, 554, 0, 932, 784, 523, 466, 523
  };
  const int d[] = {
    170, 50, 170, 50, 150, 150, 170, 50, 170, 50, 150, 150,
    170, 50, 170, 50, 150, 150, 170, 50, 170, 50, 150, 150,
    120, 120, 360, 70, 120, 120, 360, 70, 120, 120, 340, 130, 360
  };
  playMelodyArr(n, d, 37);
}

// 20. Happy Birthday to You
void playHappyBirthday() {
  const int n[] = {
    523, 523, 587, 523, 698, 659, 0,
    523, 523, 587, 523, 784, 698, 0,
    523, 523, 1047, 880, 698, 659, 587, 0,
    932, 932, 880, 698, 784, 698
  };
  const int d[] = {
    160, 110, 280, 280, 280, 480, 80,
    160, 110, 280, 280, 280, 480, 80,
    160, 110, 280, 280, 280, 280, 440, 80,
    160, 110, 280, 280, 280, 540
  };
  playMelodyArr(n, d, 28);
}

int melodyBag[16];
int melodyBagPos = 99;
int lastPlayedMelody = -1;

void playMelodyByIndex(int r) {
  if (r == 0) playBumerMelody();
  else if (r == 1) playMarioMelody();
  else if (r == 2) playTetrisMelody();
  else if (r == 3) playImperialMarch();
  else if (r == 4) playHarryPotter();
  else if (r == 5) playPiratesMelody();
  else if (r == 6) playBatmanMelody();
  else if (r == 7) playPacmanMelody();
  else if (r == 8) playNokiaTune();
  else if (r == 9) playKuznechik();
  else if (r == 10) playYolochka();
  else if (r == 11) playBrigadaMelody();
  else if (r == 12) playKatyushaMelody();
  else if (r == 13) playMissionImpossible();
  else if (r == 14) playHappyBirthday();
  else playR2D2Sound();
}

void playRandomMelody() {
  if (melodyBagPos >= 16) {
    for (int i = 0; i < 16; i++) melodyBag[i] = i;
    for (int i = 15; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = melodyBag[i]; melodyBag[i] = melodyBag[j]; melodyBag[j] = tmp;
    }
    if (melodyBag[0] == lastPlayedMelody) {
      int tmp = melodyBag[0]; melodyBag[0] = melodyBag[15]; melodyBag[15] = tmp;
    }
    melodyBagPos = 0;
  }
  lastPlayedMelody = melodyBag[melodyBagPos++];
  playMelodyByIndex(lastPlayedMelody);
}
// =========================================================================
// КОНЕЦ БЛОКА 3 ИЗ 24
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 4 ИЗ 24: 10 ХАРАКТЕРОВ (100 ГЛАЗ) И 17 РАБОЧИХ ЭКРАНОВ
// =========================================================================
#define TOTAL_PAGES 17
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

  // 8: Стихии (80..89)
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
  "Кот-Батон", "Учёный", "Хулиган", "Мечтатель", "Робот", "Принцесса", "Мультяшка", "Аниме", "Стихии", "Космик"
};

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
  autoScreenEnabled      = false; // Всегда выключено при старте, включается только вручную в пульте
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
// КОНЕЦ БЛОКА 4 ИЗ 24
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 5 ИЗ 25: ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ И КОТ-БАТОН (0..9)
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
  (void)col;
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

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
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 5 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 6 ИЗ 25: ГЛАЗА УЧЁНОГО (10..16)
// =========================================================================
bool drawSpecialEyesPairPart1B(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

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
// КОНЕЦ БЛОКА 6 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 7 ИЗ 25: ГЛАЗА УЧЁНОГО (17..19) И ХУЛИГАНА (20..29)
// =========================================================================
bool drawSpecialEyesPairPart2(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  (void)col;
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

  // ================= 1: УЧЁНЫЙ (17..19) =================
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

  // ================= 2: ХУЛИГАН (20..29) =================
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
// НАЧАЛО БЛОКА 8 ИЗ 25: МОРДОЧКИ МЕЧТАТЕЛЯ (30..39)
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
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 8 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 9 ИЗ 25: МОРДОЧКИ РОБОТА (40..49)
// =========================================================================
bool drawSpecialEyesPairPart3B(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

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
// КОНЕЦ БЛОКА 9 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 10 ИЗ 25: МОРДОЧКИ ПРИНЦЕССЫ (50..59)
// =========================================================================
bool drawSpecialEyesPairPart4(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  (void)col;
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.72f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.72f);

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
// КОНЕЦ БЛОКА 10 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 11 ИЗ 25: МОРДОЧКИ МУЛЬТЯШЕК (60..69)
// =========================================================================
bool drawSpecialEyesPairPart5_Cartoons(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // 60: ПИКАЧУ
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

  // 61: КРОШ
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

  // 62: ГУБКА БОБ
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

  // 63: МИНЬОН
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

  // 64: СТИЧ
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

  // 65: СОНИК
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

  // 66: ЧЕЛОВЕК-ПАУК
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

  // 67: БЕНДЕР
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

  // 68: КОТ САЙМОНА
  if (shape == EYE_TOON_SIMONSCAT) {
    display.fillCircle(lx, ly - 10, 48, C_WHITE);
    display.fillCircle(rx, ry - 10, 48, C_WHITE);
    display.fillCircle(lx + px, ly - 10 + py, 8, C_BG);
    display.fillCircle(rx + px, ry - 10 + py, 8, C_BG);
    drawCatMuzzle(120, 176, C_WHITE, true);
    return true;
  }

  // 69: ТОТОРО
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
// КОНЕЦ БЛОКА 11 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 12 ИЗ 25: МОРДОЧКИ АНИМЕ (70..79)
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

  // 71: НЕКО-ТЯН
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

  // 72: ЦУНДЕРЕ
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

  // 73: СЕЙЛОР-ЛУНА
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

  // 74: ЗВЁЗДНЫЙ ВОСТОРГ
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

  // 75: СОННАЯ СОНЯ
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

  // 76: КУДЕРЕ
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

  // 77: ВЛЮБЛЁННАЯ (ДОКИ-ДОКИ)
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

  // 78: СМУЩЁННАЯ (УВУ)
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

  // 79: АЙДОЛ-ЗВЕЗДА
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
// КОНЕЦ БЛОКА 12 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 13 ИЗ 26: СТИХИИ (80..89)
// =========================================================================
bool drawSpecialEyesPairPart7_Elements(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  if (shape < 80 || shape > 89) return false;

  int ey = ly - 4;
  if (shape == EYE_OWL_CURIOUS) {
    // 80: ОГОНЬ (Пылающие глаза с языками пламени)
    int fl = (int)(sinf(t / 130.0f) * 6.0f);
    display.fillTriangle(lx - 40, ey + 10, lx + 40, ey + 10, lx, ey - 58 - fl, C_RED);
    display.fillTriangle(rx - 40, ey + 10, rx + 40, ey + 10, rx, ey - 58 + fl, C_RED);
    display.fillCircle(lx, ey + 10, 40, C_ORANGE);
    display.fillCircle(rx, ey + 10, 40, C_ORANGE);
    display.fillCircle(lx + px, ey + 10 + py, 20, C_YELLOW);
    display.fillCircle(rx + px, ey + 10 + py, 20, C_YELLOW);
    display.fillCircle(lx + px, ey + 10 + py, 9, C_WHITE);
    display.fillCircle(rx + px, ey + 10 + py, 9, C_WHITE);
  } else if (shape == EYE_OWL_SURPRISED) {
    // 81: ЛЁД (Острые морозные кристаллы)
    display.fillTriangle(lx, ey - 48, lx + 38, ey, lx, ey + 48, C_CYAN);
    display.fillTriangle(lx, ey - 48, lx - 38, ey, lx, ey + 48, C_BLUE);
    display.fillTriangle(rx, ey - 48, rx + 38, ey, rx, ey + 48, C_CYAN);
    display.fillTriangle(rx, ey - 48, rx - 38, ey, rx, ey + 48, C_BLUE);
    display.drawLine(lx - 44, ey, lx + 44, ey, C_WHITE);
    display.drawLine(rx - 44, ey, rx + 44, ey, C_WHITE);
    display.fillCircle(lx + px, ey + py, 12, C_WHITE);
    display.fillCircle(rx + px, ey + py, 12, C_WHITE);
  } else if (shape == EYE_OWL_HAPPY) {
    // 82: МОЛНИЯ (Грозовые разряды и электрические дуги)
    display.fillCircle(lx, ey, 42, 0x1084);
    display.fillCircle(rx, ey, 42, 0x1084);
    display.drawCircle(lx, ey, 42, C_YELLOW);
    display.drawCircle(rx, ey, 42, C_YELLOW);
    int z = ((t / 90) % 2 == 0) ? 4 : -4;
    display.fillTriangle(lx - 6, ey - 32, lx + 14, ey - 2, lx - 4, ey + 2, C_YELLOW);
    display.fillTriangle(lx + 4, ey - 2, lx - 14, ey + 32, lx + 6, ey - 2, C_WHITE);
    display.fillTriangle(rx - 6, ey - 32, rx + 14, ey - 2, rx - 4, ey + 2, C_YELLOW);
    display.fillTriangle(rx + 4, ey - 2, rx - 14, ey + 32, rx + 6, ey - 2, C_WHITE);
    display.drawLine(lx + 42, ey, rx - 42, ey + z, C_CYAN);
  } else if (shape == EYE_OWL_WINK) {
    // 83: ВОДА (Океанские волны и капли)
    display.fillCircle(lx, ey, 42, C_BLUE);
    display.fillCircle(rx, ey, 42, C_BLUE);
    for (int w = -34; w <= 34; w += 6) {
      int wy = ey + (int)(sinf(w * 0.15f + t / 180.0f) * 10.0f);
      display.fillCircle(lx + w, wy, 4, C_CYAN);
      display.fillCircle(rx + w, wy, 4, C_CYAN);
    }
    display.fillCircle(lx - 12, ey - 14, 7, C_WHITE);
    display.fillCircle(rx - 12, ey - 14, 7, C_WHITE);
  } else if (shape == EYE_OWL_SLEEPY) {
    // 84: ВЕТЕР (Небесные воздушные вихри)
    int spin = (t / 120) % 12;
    for (int r = 42 - spin; r >= 8; r -= 10) {
      display.drawCircle(lx, ey, r, C_WHITE);
      display.drawCircle(rx, ey, r, C_CYAN);
    }
    display.drawFastHLine(20, ey + 48, 80, C_LIGHT);
    display.drawFastHLine(140, ey - 48, 80, C_LIGHT);
  } else if (shape == EYE_OWL_PROFESSOR) {
    // 85: ЗЕМЛЯ И ИЗУМРУДЫ (Кристаллы природы)
    display.fillRoundRect(lx - 40, ey - 40, 80, 80, 14, C_GREEN);
    display.fillRoundRect(rx - 40, ey - 40, 80, 80, 14, C_GREEN);
    display.drawRect(lx - 26, ey - 26, 52, 52, C_YELLOW);
    display.drawRect(rx - 26, ey - 26, 52, 52, C_YELLOW);
    display.fillCircle(lx + px, ey + py, 14, C_BG);
    display.fillCircle(rx + px, ey + py, 14, C_BG);
    display.fillCircle(lx - 5 + px, ey - 5 + py, 5, C_WHITE);
    display.fillCircle(rx - 5 + px, ey - 5 + py, 5, C_WHITE);
  } else if (shape == EYE_OWL_LOVE) {
    // 86: СОЛНЦЕ (Сияющие солнечные диски с лучами)
    int pulse = (int)(sinf(t / 200.0f) * 3.0f);
    for (int a = 0; a < 8; a++) {
      float ang = a * 0.7854f + (t / 1200.0f);
      display.drawLine(lx, ey, lx + cosf(ang) * (50 + pulse), ey + sinf(ang) * (50 + pulse), C_ORANGE);
      display.drawLine(rx, ey, rx + cosf(ang) * (50 + pulse), ey + sinf(ang) * (50 + pulse), C_ORANGE);
    }
    display.fillCircle(lx, ey, 34, C_YELLOW);
    display.fillCircle(rx, ey, 34, C_YELLOW);
    display.fillCircle(lx + px, ey + py, 14, C_WHITE);
    display.fillCircle(rx + px, ey + py, 14, C_WHITE);
  } else if (shape == EYE_OWL_SLY) {
    // 87: ЛАВА (Вулканические трещины на тёмном камне)
    display.fillCircle(lx, ey, 42, 0x2104);
    display.fillCircle(rx, ey, 42, 0x2104);
    display.drawCircle(lx, ey, 42, C_RED);
    display.drawCircle(rx, ey, 42, C_RED);
    display.fillCircle(lx + px, ey + py, 18, C_RED);
    display.fillCircle(rx + px, ey + py, 18, C_RED);
    display.fillCircle(lx + px, ey + py, 9, C_YELLOW);
    display.fillCircle(rx + px, ey + py, 9, C_YELLOW);
  } else if (shape == EYE_OWL_STARRY) {
    // 88: СЕВЕРНОЕ СИЯНИЕ (Переливающиеся полярные ленты)
    display.fillCircle(lx, ey, 42, 0x0844);
    display.fillCircle(rx, ey, 42, 0x0844);
    uint16_t aurCols[3] = { C_GREEN, C_CYAN, C_PINK };
    for (int b = -1; b <= 1; b++) {
      int ay = ey + b * 14 + (int)(sinf(t / 260.0f + b) * 5.0f);
      display.fillRoundRect(lx - 32, ay - 4, 64, 8, 4, aurCols[b + 1]);
      display.fillRoundRect(rx - 32, ay - 4, 64, 8, 4, aurCols[b + 1]);
    }
  } else {
    // 89: ЭФИР / МАГИЯ (Светящиеся рунические кольца)
    int p = (int)(sinf(t / 220.0f) * 3.0f);
    display.drawCircle(lx, ey, 44, C_PURPLE);
    display.drawCircle(lx, ey, 32 + p, C_PINK);
    display.drawCircle(rx, ey, 44, C_PURPLE);
    display.drawCircle(rx, ey, 32 + p, C_PINK);
    drawStarShape(lx + px, ey + py, 18, C_CYAN);
    drawStarShape(rx + px, ey + py, 18, C_CYAN);
  }
  return true;
}
// =========================================================================
// КОНЕЦ БЛОКА 13 ИЗ 26
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 14 ИЗ 26: КОСМИК (90..99) И ГЛАВНАЯ ОТРИСОВКА ЭКРАНА 0
// =========================================================================
bool drawSpecialEyesPairPart8_Space(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (120 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  if (shape < 90 || shape > 99) return false;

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

    if (e.shape <= 9)       drawSpecialEyesPairPart1(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 16) drawSpecialEyesPairPart1B(e.shape, lx, ly, rx, ry);
    else if (e.shape <= 29) drawSpecialEyesPairPart2(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 39) drawSpecialEyesPairPart3(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 49) drawSpecialEyesPairPart3B(e.shape, lx, ly, rx, ry);
    else if (e.shape <= 59) drawSpecialEyesPairPart4(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 69) drawSpecialEyesPairPart5_Cartoons(e.shape, lx, ly, rx, ry);
    else if (e.shape <= 79) drawSpecialEyesPairPart6_Anime(e.shape, lx, ly, rx, ry);
    else if (e.shape <= 89) drawSpecialEyesPairPart7_Elements(e.shape, lx, ly, rx, ry);
    else                    drawSpecialEyesPairPart8_Space(e.shape, lx, ly, rx, ry);

    if (leftEye.blinkFactor > 0.72f && !(e.shape >= 60 && e.shape <= 69)) {
      display.fillRect(lx - 45, ly - 56, 90, 96, C_BG);
      display.fillRect(rx - 45, ry - 56, 90, 96, C_BG);
      display.fillRoundRect(lx - 42, ly - 5, 84, 10, 5, col);
      display.fillRoundRect(rx - 42, ry - 5, 84, 10, 5, col);
    }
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
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 14 ИЗ 26
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 15 ИЗ 27: КАВАЙНОЕ СУЩЕСТВО — ТАБЛИЦА 38 ЭМОЦИЙ И ЗВУК
// =========================================================================
const int TOTAL_EMOTIONS = 38;
const FaceParams emotions[TOTAL_EMOTIONS] PROGMEM = {
  // 0..5: Спокойствие, нежность, тихий сон (4) и богатырский сон с храпом басом (5)
  { 50, 58, 25, 18, 0.00f, 0.05f,   2, -1,  0.40f, 24, 0.00f, 0.20f,  0.00f,   0, 235, 255, 0 }, // 0: Базовый дружелюбный
  { 52, 62, 26, 20, 0.00f, 0.14f,   6, -3,  0.65f, 28, 0.00f, 0.50f,  0.04f,   0, 255, 220, 0 }, // 1: Мягкая улыбка
  { 48, 54, 23, 15, 0.16f, 0.04f,  -5,  2,  0.18f, 22, 0.00f, 0.10f,  0.10f,  60, 210, 255, 3 }, // 2: Задумчивый прищур
  { 50, 56, 24, 17, 0.08f, 0.10f,   8, -3,  0.30f, 20, 0.00f, 0.25f, -0.08f, 110, 195, 255, 0 }, // 3: Мечтательный взгляд
  { 50, 36, 17,  0, 0.84f, 0.24f,   8,  5,  0.22f, 16, 0.00f, 0.20f,  0.00f,  65, 165, 245, 7 }, // 4: Тихий сладкий сон (без храпа)
  { 52, 34, 16,  0, 0.86f, 0.22f,  10,  6,  0.05f, 14, 0.18f, 0.15f,  0.02f,  45, 130, 235, 8 }, // 5: Богатырский сон с храпом басом

  // 6..11: Радость, восторг, влюблённость и поглаживание (1 тап)
  { 52, 58, 26, 19, 0.00f, 0.34f,   5, -4,  0.88f, 32, 0.05f, 0.75f,  0.00f,   0, 255, 175, 1 }, // 6: Тёплая радость
  { 54, 42, 21, 14, 0.12f, 0.56f,   6, -3,  0.96f, 36, 0.18f, 0.90f,  0.04f,  60, 255, 140, 1 }, // 7: Счастливый прищур
  { 58, 64, 29, 21, 0.00f, 0.20f,   9, -6,  1.00f, 38, 0.42f, 0.95f,  0.00f, 255, 215,  30, 2 }, // 8: Сияющий восторг
  { 54, 34, 17,  0, 0.18f, 0.76f,   7, -4,  1.00f, 34, 0.25f, 1.00f,  0.00f, 255, 190,  50, 1 }, // 9: Улыбка глазами (^ ^)
  { 52, 60, 27, 20, 0.04f, 0.28f,   9, -3,  0.78f, 30, 0.00f, 1.00f,  0.03f, 255, 115, 190, 1 }, // 10: Нежное умиление
  { 56, 62, 28, 22, 0.00f, 0.22f,  10, -5,  0.92f, 34, 0.15f, 1.00f,  0.00f, 255,  70, 155, 2 }, // 11: Влюблённость

  // 12..17: Любопытство, хитрость и удивление (2 тапа)
  { 54, 62, 27, 17, 0.00f, 0.00f,  11, -5,  0.12f, 18, 0.14f, 0.15f,  0.22f,   0, 245, 255, 3 }, // 12: Асимметричное любопытство
  { 58, 66, 29, 11, 0.00f, 0.00f,  14, -7, -0.08f, 16, 0.55f, 0.25f,  0.00f, 120, 255, 255, 4 }, // 13: Удивление «О!»
  { 60, 68, 30,  8, 0.00f, 0.00f,  16, -9, -0.26f, 18, 0.78f, 0.00f,  0.04f, 255, 255, 255, 4 }, // 14: Шок и широко раскрытые глаза
  { 52, 58, 25, 18, 0.08f, 0.12f,  -8, -2,  0.35f, 24, 0.00f, 0.10f, -0.20f,   0, 255, 210, 3 }, // 15: Хитрый прищур с ухмылкой
  { 56, 64, 28, 19, 0.00f, 0.16f,  10, -6,  0.84f, 32, 0.34f, 0.60f,  0.06f, 255, 225,  65, 2 }, // 16: Озарение «Эврика!»
  { 50, 56, 24, 14, 0.12f, 0.08f,  14, -4, -0.18f, 20, 0.22f, 0.40f, -0.22f, 140, 200, 255, 3 }, // 17: Озадаченность

  // 18..22: Грусть, зевок и слёзы
  { 48, 54, 23, 17, 0.22f, 0.08f,  17,  3, -0.52f, 24, 0.00f, 0.00f,  0.00f,  60, 150, 255, 5 }, // 18: Печаль
  { 46, 50, 21, 16, 0.28f, 0.14f,  20,  5, -0.72f, 26, 0.00f, 0.30f,  0.05f,  70, 115, 255, 5 }, // 19: Обиженная грусть
  { 50, 56, 24, 18, 0.24f, 0.10f,  18,  4, -0.60f, 22, 0.00f, 0.00f, -0.04f,  90, 130, 245, 5 }, // 20: Вздох сожаления
  { 52, 42, 19, 13, 0.60f, 0.20f,  12,  5,  0.00f, 22, 0.92f, 0.25f,  0.03f,  80, 165, 215, 7 }, // 21: Широкий сонный зевок
  { 56, 62, 28, 23, 0.16f, 0.14f,  22,  3, -0.54f, 22, 0.08f, 0.55f,  0.00f, 110, 190, 255, 5 }, // 22: Щенячьи глазки

  // 23..27: Недовольство, дерзость и озорство (3 тапа)
  { 52, 34, 14, 12, 0.42f, 0.30f, -16,  4, -0.22f, 24, 0.00f, 0.00f,  0.10f, 255, 185,   0, 6 }, // 23: Подозрительный прищур
  { 50, 52, 22, 14, 0.18f, 0.12f, -12,  0,  0.14f, 24, 0.00f, 0.00f,  0.24f, 255, 165,  25, 3 }, // 24: Скептическая бровь
  { 50, 46, 19, 13, 0.32f, 0.20f, -20,  5, -0.56f, 26, 0.00f, 0.00f,  0.00f, 255,  95,  25, 6 }, // 25: Ворчливое недовольство
  { 52, 44, 18, 12, 0.40f, 0.26f, -25,  6, -0.75f, 28, 0.16f, 0.00f,  0.04f, 255,  45,  35, 6 }, // 26: Сердитый рык
  { 52, 52, 22, 17, 0.16f, 0.26f, -14,  1,  0.72f, 30, 0.00f, 0.40f, -0.20f, 255, 135,   0, 1 }, // 27: Озорная ухмылка

  // 28..37: Новые эмоции (безумные/смешные рожи, плач, смех, болезнь)
  { 52, 58, 25, 16, 0.00f, 0.12f,  12, -3,  0.55f, 28, 0.26f, 0.85f,  0.06f, 255, 170,  40, 3 }, // 28: Косые глаза в кучку + язык
  { 56, 62, 28, 10, 0.00f, 0.00f,  15, -6,  0.48f, 30, 0.38f, 0.40f,  0.34f, 190, 110, 255, 2 }, // 29: Безумные вращающиеся глаза
  { 54, 34, 17,  0, 0.22f, 0.78f,   8, -4,  1.00f, 38, 0.72f, 1.00f,  0.00f, 255, 210,  45, 9 }, // 30: Заливистый смех «Ха-ха-ха!»
  { 50, 44, 20, 15, 0.14f, 0.52f,  -6, -2,  0.86f, 28, 0.28f, 0.90f,  0.14f, 110, 255, 165, 9 }, // 31: Озорное хихиканье
  { 50, 56, 24, 19, 0.26f, 0.22f,  24,  5, -0.78f, 26, 0.34f, 0.30f,  0.00f,  75, 155, 255, 10}, // 32: Горький плач со слезами
  { 48, 38, 18,  0, 0.56f, 0.56f,  25,  6, -0.84f, 28, 0.52f, 0.40f,  0.03f,  60, 130, 255, 10}, // 33: Всхлипывание и слёзы ручьём
  { 48, 44, 19, 13, 0.44f, 0.24f,  19,  5, -0.45f, 24, 0.16f, 0.00f, -0.10f, 135, 225, 125, 11}, // 34: Болезнь / Озноб / Температура
  { 52, 36, 17,  0, 0.62f, 0.62f,  21,  4, -0.25f, 22, 0.46f, 0.65f,  0.05f, 155, 235, 145, 11}, // 35: Простуда и «Апчхи!»
  { 56, 60, 26, 15, 0.00f, 0.18f, -12, -2,  0.62f, 30, 0.34f, 0.70f,  0.42f, 255, 115, 210, 3 }, // 36: Рожица-дразнилка «Бе-е-е!»
  { 58, 64, 28,  9, 0.04f, 0.08f,  18, -5, -0.35f, 34, 0.66f, 0.35f, -0.36f, 255, 145,  55, 4 }  // 37: Смешной перекос / Клоунская гримаса
};

FaceParams curFace, startFace, targetFace;
int curEmotionIdx = 0;
bool kawaiiFaceInit = false;
float morphProgress = 1.0f;
unsigned long morphStartTime = 0;
unsigned long morphDurationMs = 1500UL;
unsigned long nextKawaiiEmotionTime = 0;

float kLookX = 0.0f, kLookY = 0.0f, kTargetLookX = 0.0f, kTargetLookY = 0.0f;
unsigned long kNextLookTime = 0;
float kBlinkVal = 0.0f;
bool kIsBlinking = false, kBlinkClosing = true;
unsigned long kNextBlinkTime = 0;

// Плавные коэффициенты спецэффектов Кавайного существа
float kQuietSleepAmt = 0.0f, kSnoreSleepAmt = 0.0f;
float kCrossAmt = 0.0f, kCrazyAmt = 0.0f;
float kCryAmt = 0.0f, kLaughAmt = 0.0f, kSickAmt = 0.0f, kTongueAmt = 0.0f;

int kEmotionBag[TOTAL_EMOTIONS], kEmotionBagPos = 99, kLastEmotion = -1;

FaceParams readEmotionProgmem(int idx) {
  FaceParams p;
  memcpy_P(&p, &emotions[constrain(idx, 0, TOTAL_EMOTIONS - 1)], sizeof(FaceParams));
  return p;
}

int getNextKawaiiEmotion(bool nightOnly) {
  if (nightOnly) {
    const int nightPool[4] = { 0, 3, 4, 5 };
    int pick = nightPool[random(0, 4)];
    if (pick == kLastEmotion) pick = nightPool[(random(1, 4)) % 4];
    kLastEmotion = pick;
    return pick;
  }
  if (kEmotionBagPos >= TOTAL_EMOTIONS) {
    for (int i = 0; i < TOTAL_EMOTIONS; i++) kEmotionBag[i] = i;
    for (int i = TOTAL_EMOTIONS - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = kEmotionBag[i]; kEmotionBag[i] = kEmotionBag[j]; kEmotionBag[j] = tmp;
    }
    if (kEmotionBag[0] == kLastEmotion) {
      int tmp = kEmotionBag[0]; kEmotionBag[0] = kEmotionBag[TOTAL_EMOTIONS - 1]; kEmotionBag[TOTAL_EMOTIONS - 1] = tmp;
    }
    kEmotionBagPos = 0;
  }
  kLastEmotion = kEmotionBag[kEmotionBagPos++];
  return kLastEmotion;
}

void playKawaiiVoiceGroup(int voiceGrp) {
  clearSoundQueue();
  switch (voiceGrp) {
    case 1: // 1 тап: ласковая трель радости
      playNote(523, 75); playNote(659, 75); playNote(784, 85); playNote(1047, 150);
      break;
    case 2: // Восторг: звонкий колокольчик
      playNote(784, 60); playNote(988, 60); playNote(1175, 65); playNote(1568, 75); playNote(2093, 140);
      break;
    case 3: // 2 тапа: вопросительное «Хм-м?»
      playNote(392, 85); playNote(523, 95); playNote(740, 140);
      break;
    case 4: // 2 тапа: удивлённое «Ой!»
      playNote(587, 70); playNote(1319, 95); playNote(880, 110);
      break;
    case 5: // Грустный вздох
      playNote(494, 110); playNote(440, 110); playNote(370, 120); playNote(294, 190);
      break;
    case 6: // 3 тапа: недовольный «рык»
      playNote(196, 75); playNote(165, 75); playNote(185, 75); playNote(147, 160);
      break;
    case 7: // Тихий сон / зевок (мягко)
      playNote(523, 120); playNote(440, 140); playNote(392, 180);
      break;
    case 8: // Богатырский храп басом!
      playNote(130, 160); playNote(98, 220); playNote(82, 260); playNote(0, 120);
      playNote(110, 150); playNote(82, 240); playNote(73, 280);
      break;
    case 9: // Заливистый смех «Ха-ха-ха!»
      playNote(880, 65); playNote(1047, 65); playNote(784, 65); playNote(988, 65);
      playNote(698, 65); playNote(880, 65); playNote(1047, 130);
      break;
    case 10: // Жалобный плач / всхлип
      playNote(659, 90); playNote(587, 90); playNote(622, 80); playNote(523, 110);
      playNote(494, 110); playNote(440, 180);
      break;
    case 11: // Болезненный чих «Апчхи!» / озноб
      playNote(440, 90); playNote(523, 90); playNote(659, 90); playNote(0, 80);
      playNote(1175, 55); playNote(330, 160);
      break;
    default: // Спокойный отклик
      playNote(440, 80); playNote(587, 120);
      break;
  }
}

void setNextEmotion(int idx, bool withVoice, unsigned long durationMs) {
  if (!kawaiiFaceInit) {
    curFace = readEmotionProgmem(0);
    kawaiiFaceInit = true;
  }
  curEmotionIdx = constrain(idx, 0, TOTAL_EMOTIONS - 1);
  startFace = curFace;
  targetFace = readEmotionProgmem(curEmotionIdx);
  morphStartTime = millis();
  morphDurationMs = max(600UL, durationMs);
  morphProgress = 0.0f;
  nextKawaiiEmotionTime = millis() + random(10000, 15000);
  if (withVoice) playKawaiiVoiceGroup(targetFace.voiceGrp);
}
// =========================================================================
// КОНЕЦ БЛОКА 15 ИЗ 27
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 16 ИЗ 27: КАВАЙНОЕ СУЩЕСТВО — ВЫРАЗИТЕЛЬНЫЙ МОРФИНГ
// =========================================================================
extern uint16_t sqCurrentFreq;

uint16_t kRgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

float kSmoothstep(float t) {
  t = constrain(t, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

float kLerp(float a, float b, float t) {
  return a + (b - a) * t;
}

void drawKawaiiSingleEye(int cx, int cy, float w, float h, float r, float pupilR,
                         float topLid, float botLid, float browAng, float browOff,
                         uint16_t mainCol, uint16_t deepCol, uint16_t glowCol,
                         bool isLeft, int browStyle, float eyeScaleMul, float extraPupilX, float extraPupilY) {
  const float scale = 1.70f * eyeScaleMul;
  int iw = (int)(w * scale);
  int ih = (int)max(8.0f, (h * scale) * (1.0f - kBlinkVal * 0.92f));
  int ir = min((int)(r * scale), min(iw / 2, ih / 2));

  int x0 = cx - iw / 2;
  int y0 = cy - ih / 2;

  display.fillRoundRect(x0, y0, iw, ih, ir, mainCol);
  if (iw > 18 && ih > 18) {
    display.drawRoundRect(x0, y0, iw, ih, ir, glowCol);
    display.drawRoundRect(x0 + 1, y0 + 1, iw - 2, ih - 2, max(2, ir - 1), glowCol);
    display.fillRoundRect(x0 + 6, y0 + 6, iw - 12, ih - 12, max(2, ir - 6), deepCol);
    if (ih > 32) {
      display.fillRoundRect(x0 + 12, y0 + ih - 16, iw - 24, 7, 3, mainCol);
    }
  }

  if (pupilR > 2.5f && ih > 20) {
    int maxOffX = max(4, iw / 2 - (int)(pupilR * scale) - 3);
    int maxOffY = max(4, ih / 2 - (int)(pupilR * scale) - 3);
    int px = cx + constrain((int)(kLookX * 0.90f + extraPupilX), -maxOffX, maxOffX);
    int py = cy + constrain((int)(kLookY * 0.90f + extraPupilY), -maxOffY, maxOffY);
    int pr = (int)min(pupilR * scale, (float)(min(iw, ih) / 2 - 4));

    display.fillCircle(px, py, pr, C_BG);
    int b1 = max(3, pr / 3);
    display.fillCircle(px - pr / 3 - 2, py - pr / 3 - 2, b1, C_WHITE);
    if (pr >= 8) {
      display.fillCircle(px + pr / 3 + 2, py + pr / 3 + 2, max(2, b1 / 2), C_WHITE);
    }
    if (pr >= 14) {
      display.fillCircle(px + pr / 3 + 1, py - pr / 3 - 1, 2, glowCol);
    }
  }

  int lidDrop = (int)(ih * topLid);
  float rad = (isLeft ? browAng : -browAng) * PI / 180.0f;
  int tilt = (int)(tanf(rad) * (iw / 2));

  if (lidDrop > 0 || abs(tilt) > 1) {
    int yBase = y0 + lidDrop;
    display.fillRect(x0 - 4, y0 - 38, iw + 8, lidDrop + 38, C_BG);
    if (tilt > 0) {
      display.fillTriangle(x0 - 4, yBase, x0 + iw + 4, yBase, x0 + iw + 4, yBase + tilt, C_BG);
    } else if (tilt < 0) {
      display.fillTriangle(x0 - 4, yBase, x0 + iw + 4, yBase, x0 - 4, yBase - tilt, C_BG);
    }
    for (int lw = 0; lw < 3; lw++) {
      display.drawLine(x0 + 3, yBase - (tilt < 0 ? tilt : 0) + lw,
                       x0 + iw - 3, yBase + (tilt > 0 ? tilt : 0) + lw, glowCol);
    }
  }

  int botRise = (int)(ih * botLid);
  if (botRise > 1) {
    int arcY = y0 + ih + iw / 2 - botRise;
    display.fillCircle(cx, arcY, iw / 2 + 8, C_BG);
    if (botLid > 0.35f) {
      display.drawCircle(cx, arcY, iw / 2 + 7, glowCol);
      display.drawCircle(cx, arcY, iw / 2 + 6, glowCol);
    }
  }

  int by = max(14, y0 - 18 + (int)(browOff * 1.4f) + lidDrop / 2);
  int bxStart = x0 + 6;
  int bxEnd   = x0 + iw - 6;
  int bw      = bxEnd - bxStart;

  if (browStyle == 1) {
    for (int dx = 0; dx <= bw; dx += 2) {
      float norm = (float)(dx - bw / 2) / (float)max(1, bw / 2);
      int archY = by - (int)((1.0f - norm * norm) * 9.0f);
      display.fillCircle(bxStart + dx, archY, 2, glowCol);
    }
  } else if (browStyle == 2) {
    for (int dx = 0; dx <= bw; dx += 2) {
      float norm = (float)dx / (float)max(1, bw);
      int waveY = by - 4 + (int)(sinf(norm * PI * (isLeft ? 1.4f : -1.4f)) * 5.0f);
      display.fillCircle(bxStart + dx, waveY, 2, glowCol);
    }
  } else if (browStyle == 3) {
    int innerHigh = isLeft ? -8 : 8;
    for (int t = -2; t <= 2; t++) {
      display.drawLine(bxStart, by - innerHigh + t, bxEnd, by + innerHigh + t, glowCol);
    }
  } else if (browStyle == 4) {
    int innerDrop = isLeft ? 11 : -11;
    for (int t = -3; t <= 3; t++) {
      display.drawLine(bxStart, by - innerDrop + t, bxEnd, by + innerDrop + t, glowCol);
    }
  } else {
    for (int t = -2; t <= 2; t++) {
      display.drawLine(bxStart, by - tilt / 2 + t, bxEnd, by + tilt / 2 + t, glowCol);
    }
  }
}
void drawKawaiiMorphPage() {
  unsigned long now = millis();
  if (!kawaiiFaceInit) {
    curFace = readEmotionProgmem(0);
    startFace = curFace;
    targetFace = curFace;
    nextKawaiiEmotionTime = now + 11000UL;
    kawaiiFaceInit = true;
  }

  // Автосмена эмоций каждые 10-15 сек СТРОГО БЕЗ ЗВУКА
  if (now > nextKawaiiEmotionTime) {
    setNextEmotion(getNextKawaiiEmotion(isSilentNightTime()), false, 1600UL);
    nextKawaiiEmotionTime = now + random(10000, 15000);
  }

  display.fillScreen(C_BG);

  if (morphProgress < 1.0f) {
    float rawT = (float)(now - morphStartTime) / (float)morphDurationMs;
    if (rawT >= 1.0f) {
      morphProgress = 1.0f;
      curFace = targetFace;
    } else {
      morphProgress = rawT;
      float t = kSmoothstep(rawT);
      curFace.eyeW       = kLerp(startFace.eyeW, targetFace.eyeW, t);
      curFace.eyeH       = kLerp(startFace.eyeH, targetFace.eyeH, t);
      curFace.eyeR       = kLerp(startFace.eyeR, targetFace.eyeR, t);
      curFace.pupilR     = kLerp(startFace.pupilR, targetFace.pupilR, t);
      curFace.topLid     = kLerp(startFace.topLid, targetFace.topLid, t);
      curFace.botLid     = kLerp(startFace.botLid, targetFace.botLid, t);
      curFace.browAngle  = kLerp(startFace.browAngle, targetFace.browAngle, t);
      curFace.browOffset = kLerp(startFace.browOffset, targetFace.browOffset, t);
      curFace.mouthCurve = kLerp(startFace.mouthCurve, targetFace.mouthCurve, t);
      curFace.mouthWidth = kLerp(startFace.mouthWidth, targetFace.mouthWidth, t);
      curFace.mouthOpen  = kLerp(startFace.mouthOpen, targetFace.mouthOpen, t);
      curFace.blush      = kLerp(startFace.blush, targetFace.blush, t);
      curFace.asym       = kLerp(startFace.asym, targetFace.asym, t);
      curFace.r          = (uint8_t)kLerp(startFace.r, targetFace.r, t);
      curFace.g          = (uint8_t)kLerp(startFace.g, targetFace.g, t);
      curFace.b          = (uint8_t)kLerp(startFace.b, targetFace.b, t);
    }
  }

  // Плавные коэффициенты спецэффектов
  kQuietSleepAmt += (((curEmotionIdx == 4) ? 1.0f : 0.0f) - kQuietSleepAmt) * 0.08f;
  kSnoreSleepAmt += (((curEmotionIdx == 5) ? 1.0f : 0.0f) - kSnoreSleepAmt) * 0.08f;
  kCrossAmt      += (((curEmotionIdx == 28 || curEmotionIdx == 37) ? 1.0f : 0.0f) - kCrossAmt) * 0.10f;
  kCrazyAmt      += (((curEmotionIdx == 29 || curEmotionIdx == 37) ? 1.0f : 0.0f) - kCrazyAmt) * 0.10f;
  kCryAmt        += (((curEmotionIdx == 32 || curEmotionIdx == 33) ? 1.0f : 0.0f) - kCryAmt) * 0.10f;
  kLaughAmt      += (((curEmotionIdx == 30 || curEmotionIdx == 31) ? 1.0f : 0.0f) - kLaughAmt) * 0.10f;
  kSickAmt       += (((curEmotionIdx == 34 || curEmotionIdx == 35) ? 1.0f : 0.0f) - kSickAmt) * 0.10f;
  kTongueAmt     += (((curEmotionIdx == 28 || curEmotionIdx == 36) ? 1.0f : 0.0f) - kTongueAmt) * 0.10f;

  float anySleep = max(kQuietSleepAmt, kSnoreSleepAmt);
  float breathSpeed = (kSnoreSleepAmt > 0.3f) ? 620.0f : 1200.0f;
  float breathY = sinf(now / breathSpeed) * (3.5f + kSnoreSleepAmt * 2.8f)
                - kLaughAmt * fabsf(sinf(now / 95.0f)) * 5.0f;
  float shiverX = kSickAmt * sinf(now / 38.0f) * 3.2f
                + kSnoreSleepAmt * sinf(now / 65.0f) * 1.4f;

  if (now > kNextLookTime) {
    kTargetLookX = random(-15, 16);
    kTargetLookY = random(-10, 11);
    kNextLookTime = now + random(2600, 5600);
  }
  kLookX += (kTargetLookX - kLookX) * 0.08f;
  kLookY += (kTargetLookY - kLookY) * 0.08f;

  if (!kIsBlinking && anySleep < 0.4f && now > kNextBlinkTime) {
    kIsBlinking = true;
    kBlinkClosing = true;
  }
  if (kIsBlinking) {
    if (kBlinkClosing) {
      kBlinkVal += 0.22f;
      if (kBlinkVal >= 1.0f) { kBlinkVal = 1.0f; kBlinkClosing = false; }
    } else {
      kBlinkVal -= 0.18f;
      if (kBlinkVal <= 0.0f) {
        kBlinkVal = 0.0f;
        kIsBlinking = false;
        kNextBlinkTime = now + random(3200, 6800);
      }
    }
  }

  uint16_t mainCol = kRgb565(curFace.r, curFace.g, curFace.b);
  uint16_t deepCol = kRgb565((curFace.r * 3) / 4, (curFace.g * 3) / 4, (curFace.b * 3) / 4);
  uint16_t glowCol = kRgb565(min(255, curFace.r + 50), min(255, curFace.g + 50), min(255, curFace.b + 50));

  int browStyle = 0;
  uint8_t vg = targetFace.voiceGrp;
  if (vg == 1 || vg == 2 || vg == 9)      browStyle = 1;
  else if (vg == 3 || vg == 4)            browStyle = 2;
  else if (vg == 5 || vg == 7 || vg == 8 || vg == 10 || vg == 11) browStyle = 3;
  else if (vg == 6)                       browStyle = 4;

  int eyeY = 98 + (int)breathY;
  float leftH  = curFace.eyeH * (1.0f + curFace.asym);
  float rightH = curFace.eyeH * (1.0f - curFace.asym);

  float leftScaleMul  = 1.0f + kCrazyAmt * 0.22f;
  float rightScaleMul = 1.0f - kCrazyAmt * 0.22f;

  float leftExtraX  = kCrossAmt * 22.0f + kCrazyAmt * sinf(now / 150.0f) * 14.0f;
  float rightExtraX = -kCrossAmt * 22.0f - kCrazyAmt * cosf(now / 140.0f) * 12.0f;
  float leftExtraY  = kCrossAmt * sinf(now / 240.0f) * 8.0f + kCrazyAmt * cosf(now / 130.0f) * 10.0f;
  float rightExtraY = -kCrossAmt * sinf(now / 240.0f) * 8.0f - kCrazyAmt * sinf(now / 160.0f) * 10.0f;

  drawKawaiiSingleEye(58 + (int)shiverX,  eyeY, curFace.eyeW, leftH,  curFace.eyeR, curFace.pupilR,
                      curFace.topLid, curFace.botLid, curFace.browAngle, curFace.browOffset,
                      mainCol, deepCol, glowCol, true, browStyle, leftScaleMul, leftExtraX, leftExtraY);
  drawKawaiiSingleEye(182 + (int)shiverX, eyeY, curFace.eyeW, rightH, curFace.eyeR, curFace.pupilR,
                      curFace.topLid, curFace.botLid, curFace.browAngle, curFace.browOffset,
                      mainCol, deepCol, glowCol, false, browStyle, rightScaleMul, rightExtraX, rightExtraY);

  // Капелька пота на лбу при болезни / ознобе
  if (kSickAmt > 0.25f) {
    int dropY = 34 + ((now / 55) % 24);
    int dx = 212 + (int)shiverX;
    display.fillCircle(dx, dropY, 5, C_CYAN);
    display.fillTriangle(dx - 5, dropY, dx + 5, dropY, dx, dropY - 10, C_CYAN);
  }

  // Бегущие слёзы из уголков глаз при плаче
  if (kCryAmt > 0.20f) {
    for (int side = 0; side < 2; side++) {
      int tx = (side == 0 ? 32 : 208) + (int)shiverX;
      for (int d = 0; d < 2; d++) {
        int ty = eyeY + 26 + (((now / 18) + d * 36 + side * 18) % 72);
        display.fillCircle(tx, ty, 4, C_CYAN);
        display.fillTriangle(tx - 4, ty, tx + 4, ty, tx, ty - 7, C_CYAN);
      }
    }
  }

  // Румянец на щёчках
  if (curFace.blush > 0.05f) {
    uint16_t blushCol = kRgb565((uint8_t)(245 * curFace.blush), (uint8_t)(65 * curFace.blush), (uint8_t)(130 * curFace.blush));
    display.fillEllipse(34 + (int)shiverX,  eyeY + 60, 24, 10, blushCol);
    display.fillEllipse(206 + (int)shiverX, eyeY + 60, 24, 10, blushCol);
    if (curFace.blush > 0.75f) {
      display.drawLine(26 + (int)shiverX, eyeY + 56, 32 + (int)shiverX, eyeY + 64, glowCol);
      display.drawLine(38 + (int)shiverX, eyeY + 56, 44 + (int)shiverX, eyeY + 64, glowCol);
      display.drawLine(196 + (int)shiverX, eyeY + 56, 202 + (int)shiverX, eyeY + 64, glowCol);
      display.drawLine(208 + (int)shiverX, eyeY + 56, 214 + (int)shiverX, eyeY + 64, glowCol);
    }
  }

  // Маленький носик-пуговка (краснеет при болезни)
  int mx = 120 + (int)(kLookX * 0.45f * (1.0f - anySleep)) + (int)shiverX;
  int my = 182 + (int)breathY;
  uint16_t noseCol = (kSickAmt > 0.3f) ? C_RED : glowCol;
  display.fillTriangle(mx - 4, my - 16, mx + 4, my - 16, mx, my - 12, noseCol);

  // Живой ротик: синхронизация с ЛЮБОЙ мелодией + смех + храп + озноб
  int mw = (int)(curFace.mouthWidth * 1.52f);
  int curve = (int)(curFace.mouthCurve * 15.0f);

  float musicSing = 0.0f;
  if (sqCurrentFreq > 0) {
    float pitchNorm = constrain((float)(sqCurrentFreq - 120) / 1400.0f, 0.25f, 1.0f);
    musicSing = 0.42f + 0.55f * pitchNorm * (0.7f + 0.3f * sinf(now / 38.0f));
  } else if (sqHead != sqTail || sqNoteEndTime > now) {
    musicSing = 0.22f;
  }

  float laughOpen = kLaughAmt * (0.35f + 0.55f * fabsf(sinf(now / 95.0f)));
  float snoreOpen = kSnoreSleepAmt * (0.28f + 0.28f * sinf(now / 620.0f));
  float totalOpen = max(max(curFace.mouthOpen, musicSing), max(laughOpen, snoreOpen));
  int openH = (int)(totalOpen * 25.0f);

  if (openH > 4) {
    int rw = max(18, (mw * 2) / 3);
    if (sqCurrentFreq > 900) rw = max(16, rw - 5);
    display.fillRoundRect(mx - rw / 2, my - openH / 2 + 2, rw, openH, openH / 2, C_RED);
    display.drawRoundRect(mx - rw / 2, my - openH / 2 + 2, rw, openH, openH / 2, glowCol);
    if (openH >= 9 && rw >= 16) {
      display.fillEllipse(mx, my + openH / 5 + 2, rw / 3, max(3, openH / 4), 0xF8B2);
    }
  } else {
    for (int dx = -mw / 2; dx <= mw / 2; dx++) {
      float norm = (float)dx / (float)max(1, mw / 2);
      float wShape = (curFace.mouthCurve > 0.35f) ? (1.0f - fabsf(norm)) * fabsf(norm) * 2.4f : (1.0f - norm * norm);
      int dy = (int)(wShape * curve) + (int)(kSickAmt * sinf(dx * 0.28f + now / 90.0f) * 3.0f);
      display.fillCircle(mx + dx, my + dy, 3, glowCol);
    }
  }

  // Высунутый озорной язычок на смешных рожицах (28 и 36)
  if (kTongueAmt > 0.25f) {
    int tLen = (int)(kTongueAmt * 15.0f);
    int tx = mx + 5;
    int ty = my + max(2, openH / 2);
    display.fillRoundRect(tx - 8, ty, 16, tLen, 7, 0xF8B2);
    display.drawRoundRect(tx - 8, ty, 16, tLen, 7, C_RED);
    display.drawFastVLine(tx, ty + 2, max(2, tLen - 5), C_RED);
  }

  // Пузырь из носа при богатырском храпе (5) + летающие «z Z z» для обоих видов сна
  if (kSnoreSleepAmt > 0.12f) {
    float breatheCycle = 0.5f + 0.5f * sinf(now / 620.0f);
    int bubR = (int)(kSnoreSleepAmt * (12.0f + breatheCycle * 18.0f));
    if (bubR >= 4) {
      int bx = mx + 6 + bubR / 2;
      int by = my - 13 + bubR / 3;
      display.fillCircle(bx, by, bubR, 0x0339);
      display.drawCircle(bx, by, bubR, C_CYAN);
      display.drawCircle(bx, by, max(1, bubR - 1), C_WHITE);
      if (bubR >= 10) {
        display.fillCircle(bx - bubR / 3, by - bubR / 3, max(2, bubR / 5), C_WHITE);
      }
    }
  }

  if (anySleep > 0.15f) {
    display.setFont(NULL);
    for (int z = 0; z < 3; z++) {
      unsigned long phase = (now + z * 850UL) % 2550UL;
      float prog = (float)phase / 2550.0f;
      int zx = 192 + (int)(sinf(prog * PI * 2.0f + z) * 7.0f) + z * 8;
      int zy = 54 - (int)(prog * 44.0f * anySleep);
      if (zy >= 4 && zy <= 56) {
        display.setTextSize(z == 1 ? 3 : 2);
        display.setTextColor(z == 0 ? C_LIGHT : (z == 1 ? C_CYAN : C_YELLOW));
        display.setCursor(zx, zy);
        display.print(z == 1 ? "Z" : "z");
      }
    }
    display.setTextSize(1);
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 16 ИЗ 27
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 17 ИЗ 28: ПОРТАЛ НАСТРОЙКИ WI-FI (WIFI_POWER_8_5dBm)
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
// =========================================================================
// КОНЕЦ БЛОКА 17 ИЗ 28
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 18 ИЗ 28: ПОДКЛЮЧЕНИЕ К WI-FI (11 dBm) И ЭКРАН IP-АДРЕСА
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
  // Строго 8.5 dBm для стабильного запуска AP на ESP32-C3 SuperMini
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
  WiFi.setSleep(false); // Запрет сна радиомодуля
  // Золотая середина 11 dBm: двойной радиус без просадки стабилизатора 3.3 В
  WiFi.setTxPower(WIFI_POWER_11dBm);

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
// КОНЕЦ БЛОКА 18 ИЗ 28
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 19 ИЗ 29: ЭКРАН 4 — ТАМАГОЧИ-КОТ (ЛОГИКА И ПАМЯТЬ NVS)
// =========================================================================
int catFood   = 80;
int catMood   = 80;
int catEnergy = 85;
int catXp     = 0;
bool catSleeping = false;

unsigned long lastCatTick = 0;
unsigned long catFeedAnimUntil  = 0;
unsigned long catPlayAnimUntil  = 0;
unsigned long catLevelUpUntil   = 0;
String catStatusMsg = "";
unsigned long catMsgUntil = 0;
bool catDirtySave = false;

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
  if (!catDirtySave) return;
  if (millis() - lastCatSave < 30000UL) return;

  lastCatSave = millis();
  catDirtySave = false;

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
  catDirtySave = true;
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
  catDirtySave = true;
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
  catDirtySave = true;
}

void updateTamagotchiCat() {
  unsigned long now = millis();
  saveTamagotchiCat(); // Фоновое сохранение без блокировки HTTP-ответов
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
  catDirtySave = true;
}
// =========================================================================
// КОНЕЦ БЛОКА 19 ИЗ 29
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 20 ИЗ 29: ЭКРАН 4 — ОТРИСОВКА ФИГУРКИ КОТИКА В ПОЛНЫЙ РОСТ
// =========================================================================
void drawTamagotchiCatPage() {
  unsigned long now = millis();
  int level = 1 + (catXp / 100);
  display.fillScreen(C_BG);

  // Шапка и полоса опыта LVL
  display.fillRoundRect(6, 4, 228, 24, 6, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(now < catLevelUpUntil ? C_YELLOW : C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(14, 21);
  if (now < catLevelUpUntil) {
    u8g2_for_adafruit_gfx.print("НОВЫЙ УРОВЕНЬ! LVL "); u8g2_for_adafruit_gfx.print(level);
  } else {
    u8g2_for_adafruit_gfx.print("КОТИК-БАТОН • LVL "); u8g2_for_adafruit_gfx.print(level);
  }
  display.fillRect(6, 29, map(catXp % 100, 0, 100, 0, 228), 3, C_GREEN);

  bool isHungry = (catFood < 35);
  bool isSad    = (catMood < 35);
  bool isSleepy = (catSleeping || catEnergy < 30 || isSilentNightTime());

  uint16_t furPalette[6] = { C_ORANGE, C_EYE_GOLD, C_CYAN, 0xF8B2, C_GREEN, C_PURPLE };
  uint16_t furCol = isSleepy ? C_BLUE : furPalette[(level - 1) % 6];

  // Тёплый коврик под фигуркой котика
  display.fillEllipse(120, 182, 68, 12, C_DARK_CARD);
  display.drawEllipse(120, 182, 68, 12, C_GRAY);

  // --- ПОЗА 1: СПИТ СВЕРНУВШИСЬ КЛУБОЧКОМ ---
  if (isSleepy && now >= catFeedAnimUntil && now >= catPlayAnimUntil) {
    int breathe = (int)(sinf(now / 500.0f) * 2.0f);
    display.fillEllipse(120, 162 - breathe / 2, 48, 24 + breathe, furCol);
    display.drawEllipse(120, 162 - breathe / 2, 48, 24 + breathe, C_WHITE);
    display.fillCircle(94, 154, 24, furCol);
    display.drawCircle(94, 154, 24, C_WHITE);
    display.fillTriangle(74, 140, 78, 122, 90, 134, furCol);
    display.fillTriangle(102, 134, 114, 122, 116, 140, furCol);
    display.drawFastHLine(80, 154, 10, C_BG);
    display.drawFastHLine(98, 154, 10, C_BG);
    display.fillCircle(94, 160, 3, C_PINK);
    display.fillRoundRect(114, 172, 46, 10, 5, furCol);
    display.drawRoundRect(114, 172, 46, 10, 5, C_WHITE);
    display.drawBitmap(164, 114 - ((now / 350) % 12), bmp_zzz, 16, 16, C_CYAN);
  } else {
    // --- ПОЗА 2: МИЛАЯ ФИГУРКА СИДЯЩЕГО КОТИКА В ПОЛНЫЙ РОСТ ---
    int jumpY = (now < catPlayAnimUntil) ? abs((int)(sinf(now / 140.0f) * 14.0f)) : (int)(sinf(now / 420.0f) * 2.0f);
    int cx = 120;
    int bodyY = 148 - jumpY;

    // Покачивающийся хвостик справа
    int tailWag = (int)(sinf(now / 260.0f) * 10.0f);
    display.drawLine(cx + 28, bodyY + 20, cx + 52, bodyY + 6 + tailWag, furCol);
    display.drawLine(cx + 28, bodyY + 21, cx + 52, bodyY + 7 + tailWag, furCol);
    display.drawLine(cx + 28, bodyY + 22, cx + 52, bodyY + 8 + tailWag, furCol);
    display.fillCircle(cx + 52, bodyY + 6 + tailWag, 5, C_WHITE);

    // Пухленькое грушевидное туловище + белый животик
    display.fillRoundRect(cx - 34, bodyY - 22, 68, 54, 28, furCol);
    display.drawRoundRect(cx - 34, bodyY - 22, 68, 54, 28, C_WHITE);
    display.fillEllipse(cx, bodyY + 6, 20, 18, C_WHITE);

    // Задние лапки по бокам
    display.fillEllipse(cx - 34, bodyY + 26, 12, 8, furCol);
    display.drawEllipse(cx - 34, bodyY + 26, 12, 8, C_WHITE);
    display.fillEllipse(cx + 34, bodyY + 26, 12, 8, furCol);
    display.drawEllipse(cx + 34, bodyY + 26, 12, 8, C_WHITE);

    // Передние лапки (при игре левая лапка тянется вверх за клубком)
    if (now < catPlayAnimUntil) {
      display.fillRoundRect(cx - 36, bodyY - 22, 12, 22, 6, C_WHITE);
      display.drawRoundRect(cx - 36, bodyY - 22, 12, 22, 6, C_BG);
    } else {
      display.fillRoundRect(cx - 18, bodyY + 14, 12, 20, 6, C_WHITE);
      display.drawRoundRect(cx - 18, bodyY + 14, 12, 20, 6, C_BG);
    }
    display.fillRoundRect(cx + 6, bodyY + 14, 12, 20, 6, C_WHITE);
    display.drawRoundRect(cx + 6, bodyY + 14, 12, 20, 6, C_BG);

    // Красный ошейник с золотым бубенчиком
    display.fillRoundRect(cx - 24, bodyY - 24, 48, 7, 3, C_RED);
    display.fillCircle(cx, bodyY - 19, 5, C_YELLOW);
    display.drawCircle(cx, bodyY - 19, 5, C_BG);

    // Милая голова с ушками
    int headY = bodyY - 52;
    if (isSad) {
      display.fillTriangle(cx - 38, headY - 10, cx - 26, headY - 30, cx - 10, headY - 22, furCol);
      display.fillTriangle(cx + 38, headY - 10, cx + 26, headY - 30, cx + 10, headY - 22, furCol);
    } else {
      display.fillTriangle(cx - 34, headY - 12, cx - 22, headY - 40, cx - 8, headY - 22, furCol);
      display.fillTriangle(cx - 28, headY - 16, cx - 22, headY - 32, cx - 13, headY - 21, C_PINK);
      display.fillTriangle(cx + 34, headY - 12, cx + 22, headY - 40, cx + 8, headY - 22, furCol);
      display.fillTriangle(cx + 28, headY - 16, cx + 22, headY - 32, cx + 13, headY - 21, C_PINK);
    }

    display.fillRoundRect(cx - 42, headY - 24, 84, 56, 26, furCol);
    display.drawRoundRect(cx - 42, headY - 24, 84, 56, 26, C_WHITE);

    // Румянец на щёчках
    display.fillEllipse(cx - 26, headY + 12, 8, 4, C_PINK);
    display.fillEllipse(cx + 26, headY + 12, 8, 4, C_PINK);

    // Большие блестящие глаза
    int lx = cx - 18, rx = cx + 18, ey = headY - 2;
    if (now < catFeedAnimUntil || now < catPlayAnimUntil) {
      for (int t = -1; t <= 1; t++) {
        display.drawLine(lx - 8, ey + 3 + t, lx, ey - 5 + t, C_BG);
        display.drawLine(lx, ey - 5 + t, lx + 8, ey + 3 + t, C_BG);
        display.drawLine(rx - 8, ey + 3 + t, rx, ey - 5 + t, C_BG);
        display.drawLine(rx, ey - 5 + t, rx + 8, ey + 3 + t, C_BG);
      }
    } else {
      bool blink = ((now % 3800) < 130);
      if (blink) {
        display.fillRect(lx - 8, ey, 16, 3, C_BG);
        display.fillRect(rx - 8, ey, 16, 3, C_BG);
      } else {
        display.fillCircle(lx, ey, 10, C_WHITE);
        display.fillCircle(rx, ey, 10, C_WHITE);
        display.fillCircle(lx, ey, 6, C_BG);
        display.fillCircle(rx, ey, 6, C_BG);
        display.fillCircle(lx - 3, ey - 3, 3, C_WHITE);
        display.fillCircle(rx - 3, ey - 3, 3, C_WHITE);
      }
    }

    // Розовый носик-пуговка и ротик
    display.fillCircle(cx, headY + 10, 3, C_RED);
    display.drawLine(cx, headY + 13, cx - 6, headY + 18, C_BG);
    display.drawLine(cx, headY + 13, cx + 6, headY + 18, C_BG);

    // Миска или клубок рядом с котиком
    if (now < catFeedAnimUntil) {
      display.fillRoundRect(34, 170, 32, 12, 4, C_CYAN);
      display.fillEllipse(50, 168, 11, 4, C_YELLOW);
    } else if (now < catPlayAnimUntil) {
      int by = 110 - abs((int)(sinf(now / 150.0f) * 26.0f));
      display.fillCircle(52, by, 11, C_PINK);
      display.drawCircle(52, by, 11, C_YELLOW);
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
// КОНЕЦ БЛОКА 20 ИЗ 29
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 21 ИЗ 29: ПОГОДА, ВОЗДУХ, МАГНИТНЫЕ БУРИ КР И КУРСЫ ЦБ РФ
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
    http.addHeader("User-Agent", "KotBatonESP32/8.0");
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
// КОНЕЦ БЛОКА 21 ИЗ 29
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22 ИЗ 30: ЗАПРОСЫ К НЕЙРОСЕТЯМ ИИ (Z.AI, GIGACHAT, DEEPSEEK)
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
// КОНЕЦ БЛОКА 22 ИЗ 30
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 23 ИЗ 30: ЭКРАН 5 — АНЕКДОТЫ ИИ И 30 ОФЛАЙН-ШУТОК
// =========================================================================
const char* const offlineThoughtsList[30] PROGMEM = {
  "Заряд 100%, усы на месте, мурчание в норме!",
  "Людям утром нужен кофе, а мне — чистые 3.3 Вольта и вискас.",
  "Не забудь покормить котика на 5-м экране — он уже намекает!",
  "Я не завис, я провожу плановый тыгыдык по байтам.",
  "Мечтаю об электромышках, стабильном пинге и миске данных.",
  "Мой процессор сейчас теплее, чем твой утренний эспрессо!",
  "Когда я молчу — я считаю курс юаня и смысл бытия.",
  "У меня 10 характеров и 100 глаз. А какое настроение у тебя?",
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
  "Монетка знает ответ, но кубик D6 решает судьбу эпичнее!",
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
// КОНЕЦ БЛОКА 23 ИЗ 30
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 24 ИЗ 31: ЭКРАН 2 (ЧАСЫ) И ЭКРАН 8 (КАЛЕНДАРЬ)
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
  if (month1to12 == 7 && day == 6) return true;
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
// КОНЕЦ БЛОКА 24 ИЗ 31
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 25 ИЗ 31: ЭКРАН 3 — ПОГОДА (5 ВКЛАДОК, КРУПНЫЕ ШРИФТЫ)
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
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  String cShort = cityName;
  if (cShort.length() > 15) cShort = cShort.substring(0, 15);
  u8g2_for_adafruit_gfx.setCursor(14, 28);
  u8g2_for_adafruit_gfx.print(cShort);

  char pgInd[10];
  snprintf(pgInd, sizeof(pgInd), "%d/5", weatherSubPage + 1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(192, 28);
  u8g2_for_adafruit_gfx.print(pgInd);

  int16_t x1, y1;
  uint16_t w, h;

  if (weatherSubPage == 0) {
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
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(18, 141);
    if (pressureMmHg < 735)      u8g2_for_adafruit_gfx.print("Низкое (осадки)");
    else if (pressureMmHg > 758) u8g2_for_adafruit_gfx.print("Высокое (ясно)");
    else                         u8g2_for_adafruit_gfx.print("Давл.: Норма");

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
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(45, 58);
    u8g2_for_adafruit_gfx.print("ВОЗДУХ И УФ");

    const char* aqiTxt = "Отличный";
    if (airAqi > 80)      aqiTxt = "Грязный";
    else if (airAqi > 60) aqiTxt = "Повышен";
    else if (airAqi > 40) aqiTxt = "Средний";
    else if (airAqi > 20) aqiTxt = "Хороший";

    display.fillRoundRect(10, 68, 220, 64, 10, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(18, 91);
    u8g2_for_adafruit_gfx.print("PM2.5: " + String(airPm25, 1) + " мкг");

    display.setFont(&FreeSansBold12pt7b);
    display.setTextColor(airAqi <= 40 ? C_GREEN : C_ORANGE);
    display.setCursor(18, 123);
    display.print("AQI " + String(airAqi));
    display.setFont(NULL);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(132, 122);
    u8g2_for_adafruit_gfx.print(aqiTxt);

    const char* uvAdv = (uvIndexMax >= 6.0f) ? "Очки!" : ((uvIndexMax >= 3.0f) ? "Средн." : "Норма");
    display.fillRoundRect(10, 138, 220, 64, 10, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(18, 161);
    u8g2_for_adafruit_gfx.print("УФ-индекс:");

    display.setFont(&FreeSansBold12pt7b);
    display.setTextColor(uvIndexMax < 3.0f ? C_GREEN : C_YELLOW);
    display.setCursor(18, 193);
    display.print("UV " + String(uvIndexMax, 1));
    display.setFont(NULL);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(132, 192);
    u8g2_for_adafruit_gfx.print(uvAdv);
  }
  else {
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
// КОНЕЦ БЛОКА 25 ИЗ 31
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 26А: ЭКРАНЫ 13 И 14 (К-Н-Б И ОБЪЁМНЫЙ 3D-КУБИК D6)
// =========================================================================
int rpsChoice = -1;
bool rpsSpinning = false;
unsigned long rpsSpinStart = 0;

void startRpsGame() {
  rpsSpinning = true;
  rpsSpinStart = millis();
  rpsChoice = random(0, 3);
  playTapSound();
}

void drawRpsGamePage() {
  unsigned long now = millis();
  display.fillScreen(C_BG);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(28, 32);
  u8g2_for_adafruit_gfx.print("КАМЕНЬ-НОЖН-БУМ");

  int showItem = rpsChoice;
  if (rpsSpinning) {
    showItem = (now / 85) % 3;
    if (now - rpsSpinStart > 1100) {
      rpsSpinning = false;
      playHappySound();
    }
  }

  display.fillRoundRect(34, 48, 172, 136, 18, C_DARK_CARD);
  display.drawRoundRect(34, 48, 172, 136, 18, rpsSpinning ? C_CYAN : C_GREEN);

  if (showItem == -1) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(74, 110);
    u8g2_for_adafruit_gfx.print("ЖМИ ТАП");
    u8g2_for_adafruit_gfx.setCursor(62, 136);
    u8g2_for_adafruit_gfx.print("ДЛЯ ИГРЫ!");
  } else {
    const unsigned char* bmp = (showItem == 0) ? bmp_rock : ((showItem == 1) ? bmp_scissors : bmp_paper);
    uint16_t col = (showItem == 0) ? C_ORANGE : ((showItem == 1) ? C_CYAN : C_YELLOW);
    display.drawBitmap(96, 68, bmp, 24, 24, col);
    display.drawBitmap(120, 68, bmp, 24, 24, col);

    const char* names[3] = { "КАМЕНЬ", "НОЖНИЦЫ", "БУМАГА" };
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(col);
    int nw = u8g2_for_adafruit_gfx.getUTF8Width(names[showItem]);
    u8g2_for_adafruit_gfx.setCursor((240 - nw) / 2, 154);
    u8g2_for_adafruit_gfx.print(names[showItem]);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(28, 218);
  u8g2_for_adafruit_gfx.print("1 тап — бросить снова");
}

// -------------------------------------------------------------------------
// ЭКРАН 14: ОБЪЁМНЫЙ 3D-КУБИК D6
// -------------------------------------------------------------------------
int diceD6Value = -1;
bool diceD6Spin = false;
unsigned long diceD6Start = 0;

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

  int shakeX = 0, shakeY = 0;
  if (diceD6Spin && now - diceD6Start < 750) {
    shakeX = (int)(sinf(now / 35.0f) * 6.0f);
    shakeY = (int)(cosf(now / 42.0f) * 5.0f);
  }

  int boxX = 56 + shakeX, boxY = 58 + shakeY, boxS = 108;
  int d3 = 14;

  // Верхняя 3D-грань
  display.fillTriangle(boxX + 6, boxY, boxX + boxS - 6, boxY, boxX + boxS + d3 - 6, boxY - d3, 0xBDF7);
  display.fillTriangle(boxX + 6, boxY, boxX + d3 + 6, boxY - d3, boxX + boxS + d3 - 6, boxY - d3, 0xCE79);
  display.drawLine(boxX + 6, boxY, boxX + d3 + 6, boxY - d3, C_CYAN);
  display.drawLine(boxX + boxS - 4, boxY + 2, boxX + boxS + d3 - 4, boxY - d3 + 2, C_CYAN);
  display.drawLine(boxX + d3 + 6, boxY - d3, boxX + boxS + d3 - 4, boxY - d3, C_CYAN);

  // Правая 3D-грань
  display.fillTriangle(boxX + boxS, boxY + 6, boxX + boxS, boxY + boxS - 6, boxX + boxS + d3, boxY + boxS - d3 - 4, 0x7BCF);
  display.fillTriangle(boxX + boxS, boxY + 6, boxX + boxS + d3, boxY - d3 + 4, boxX + boxS + d3, boxY + boxS - d3 - 4, 0x8C71);
  display.drawLine(boxX + boxS - 2, boxY + boxS - 4, boxX + boxS + d3 - 2, boxY + boxS - d3 - 4, C_CYAN);
  display.drawLine(boxX + boxS + d3, boxY - d3 + 4, boxX + boxS + d3, boxY + boxS - d3 - 4, C_CYAN);

  // Точки на боковых 3D-гранях
  display.fillEllipse(boxX + boxS / 2 + 8, boxY - d3 / 2, 6, 3, 0x528A);
  display.fillEllipse(boxX + boxS + d3 / 2, boxY + boxS / 3 - 4, 3, 5, 0x4208);
  display.fillEllipse(boxX + boxS + d3 / 2, boxY + (boxS * 2) / 3 - 4, 3, 5, 0x4208);

  // Лицевая 3D-грань с фаской
  display.fillRoundRect(boxX, boxY, boxS, boxS, 16, C_WHITE);
  display.drawRoundRect(boxX, boxY, boxS, boxS, 16, C_CYAN);
  display.drawRoundRect(boxX + 4, boxY + 4, boxS - 8, boxS - 8, 12, 0xDEFB);

  if (diceD6Value < 0) {
    drawPip3D(boxX + boxS / 2, boxY + boxS / 2, 13, C_CYAN);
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

  int c = boxX + boxS / 2;
  int l = boxX + 26, r = boxX + boxS - 26, t = boxY + 26, b = boxY + boxS - 26, m = boxY + boxS / 2;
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
// =========================================================================
// КОНЕЦ БЛОКА 26А
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 26Б: ЭКРАН 15 (ОБЪЁМНАЯ 3D-МОНЕТКА С ЧЕКАНКОЙ)
// =========================================================================
int coinState = -1;
bool coinSpin = false;
unsigned long coinStart = 0;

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
    display.fillRoundRect(cx - r + 5, cy - r + 3, r * 2, r * 2, r, 0xC440);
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

  // Толстый металлический гурт и аверс/реверс
  display.fillRoundRect(cx - rx + 5, cy - r + 3, rx * 2, r * 2, min(rx, r), rimCol);
  display.fillRoundRect(cx - rx, cy - r, rx * 2, r * 2, min(rx, r), faceCol);
  if (rx > 18) {
    display.drawRoundRect(cx - rx + 5, cy - r + 5, (rx - 5) * 2, (r - 5) * 2, max(4, min(rx - 5, r - 5)), emboss);
  }

  if (!coinSpin || rx > 34) {
    if (val == 0) {
      // ОРЁЛ (рельефный гербовый орёл с короной и щитом)
      display.fillTriangle(cx - 11, cy - 32, cx, cy - 42, cx + 11, cy - 32, C_ORANGE);
      display.fillTriangle(cx - 36, cy - 8, cx - 11, cy - 20, cx - 15, cy + 15, emboss);
      display.fillTriangle(cx + 36, cy - 8, cx + 11, cy - 20, cx + 15, cy + 15, emboss);
      display.fillRoundRect(cx - 11, cy - 20, 22, 36, 7, emboss);
      display.fillTriangle(cx - 17, cy + 22, cx, cy + 11, cx + 17, cy + 22, emboss);
      display.fillRoundRect(cx - 6, cy - 11, 12, 15, 3, C_RED);
    } else {
      // РЕШКА (рельефная единица «1» и лавровые ветви)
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
// КОНЕЦ БЛОКА 26Б
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 27 ИЗ 32: ЭКРАНЫ 10, 11 И 12 (КРУПНЫЕ ШРИФТЫ ВАЛЮТ, ЛУНЫ, СОЛНЦА)
// =========================================================================
void drawTrendArrow(int x, int y, float cur, float prev) {
  if (prev <= 0.01f || fabs(cur - prev) < 0.005f) {
    display.fillRect(x, y - 2, 10, 4, C_GRAY);
  } else if (cur > prev) {
    display.fillTriangle(x + 5, y - 7, x, y + 4, x + 10, y + 4, C_GREEN);
  } else {
    display.fillTriangle(x + 5, y + 7, x, y - 4, x + 10, y - 4, C_RED);
  }
}

void drawCurrencyRatesPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(44, 28);
  u8g2_for_adafruit_gfx.print("КУРСЫ ЦБ РФ");

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(32, 120);
    u8g2_for_adafruit_gfx.print("Курсы: Офлайн");
    return;
  }

  struct RowData { const char* name; float val; float prev; uint16_t col; };
  RowData rows[4] = {
    { "USD $",  rateUsdRub, prevUsdRub, C_GREEN },
    { "EUR €",  rateEurRub, prevEurRub, C_CYAN },
    { "CNY ¥",  rateCnyRub, prevCnyRub, C_ORANGE },
    { "СТАВКА", cbrKeyRate, prevKeyRate, C_PINK }
  };

  for (int i = 0; i < 4; i++) {
    int y = 42 + i * 43;
    display.fillRoundRect(8, y, 224, 37, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(rows[i].col);
    u8g2_for_adafruit_gfx.setCursor(16, y + 25);
    u8g2_for_adafruit_gfx.print(rows[i].name);

    char valBuf[20];
    if (rows[i].val <= 0.01f) snprintf(valBuf, sizeof(valBuf), "...");
    else if (i == 3)          snprintf(valBuf, sizeof(valBuf), "%.2f%%", rows[i].val);
    else                      snprintf(valBuf, sizeof(valBuf), "%.2f р", rows[i].val);

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    int vw = u8g2_for_adafruit_gfx.getUTF8Width(valBuf);
    u8g2_for_adafruit_gfx.setCursor(204 - vw, y + 25);
    u8g2_for_adafruit_gfx.print(valBuf);

    if (rows[i].val > 0.01f) drawTrendArrow(212, y + 18, rows[i].val, rows[i].prev);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(28, 232);
  u8g2_for_adafruit_gfx.print("1 тап — обновить курс");
}

void drawMoonPhasePage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(58, 28);
  u8g2_for_adafruit_gfx.print("ФАЗЫ ЛУНЫ");

  time_t now = time(nullptr);
  if (now < 1600000000) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(44, 120);
    u8g2_for_adafruit_gfx.print("Жду время NTP...");
    return;
  }

  double synodic = 29.530588853;
  double age = fmod((double)(now - 947182440L) / 86400.0, synodic);
  if (age < 0) age += synodic;
  double phase = age / synodic;
  int illum = (int)round((1.0 - cos(phase * 2.0 * PI)) * 50.0);

  int cx = 120, cy = 98, r = 46;
  display.fillCircle(cx, cy, r, 0x18E3);
  display.drawCircle(cx, cy, r, C_GRAY);

  for (int dy = -r; dy <= r; dy++) {
    int dxMax = (int)sqrt((double)(r * r - dy * dy));
    int termX = (int)(cos(phase * 2.0 * PI) * dxMax);
    if (phase <= 0.5) {
      if (dxMax > termX) display.drawFastHLine(cx + termX, cy + dy, dxMax - termX, C_YELLOW);
    } else {
      if (-termX > -dxMax) display.drawFastHLine(cx - dxMax, cy + dy, -termX + dxMax, C_YELLOW);
    }
  }

  const char* pName = "Новолуние";
  if (phase > 0.03 && phase < 0.22)      pName = "Растущий серп";
  else if (phase >= 0.22 && phase <= 0.28) pName = "Первая четверть";
  else if (phase > 0.28 && phase < 0.47) pName = "Растущая Луна";
  else if (phase >= 0.47 && phase <= 0.53) pName = "Полнолуние";
  else if (phase > 0.53 && phase < 0.72) pName = "Убывающая Луна";
  else if (phase >= 0.72 && phase <= 0.78) pName = "Последняя четв.";
  else if (phase > 0.78 && phase <= 0.97) pName = "Старая Луна";

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  int pw = u8g2_for_adafruit_gfx.getUTF8Width(pName);
  u8g2_for_adafruit_gfx.setCursor((240 - pw) / 2, 178);
  u8g2_for_adafruit_gfx.print(pName);

  char infoBuf[32];
  snprintf(infoBuf, sizeof(infoBuf), "Свет %d%% • %.1f дн", illum, age);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  int iw = u8g2_for_adafruit_gfx.getUTF8Width(infoBuf);
  u8g2_for_adafruit_gfx.setCursor((240 - iw) / 2, 210);
  u8g2_for_adafruit_gfx.print(infoBuf);
}

int parseTzOffsetHours(const String& tz) {
  int pos = -1;
  for (unsigned int i = 0; i < tz.length(); i++) {
    char c = tz.charAt(i);
    if (c == '+' || c == '-' || isdigit(c)) { pos = i; break; }
  }
  if (pos < 0) return 5;
  int val = tz.substring(pos).toInt();
  return -val;
}

void drawSunPhotoHourPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(32, 28);
  u8g2_for_adafruit_gfx.print("СОЛНЦЕ И ФОТОЧАС");

  time_t now = time(nullptr);
  if (now < 1600000000) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(44, 120);
    u8g2_for_adafruit_gfx.print("Жду время NTP...");
    return;
  }

  struct tm t;
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  localtime_r(&now, &t);

  int doy = t.tm_yday + 1;
  double latRad = cityLat * PI / 180.0;
  double decl = 23.44 * sin((2.0 * PI / 365.0) * (doy - 81)) * PI / 180.0;
  double cosH = -tan(latRad) * tan(decl);

  if (cosH < -1.0 || cosH > 1.0) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(34, 118);
    u8g2_for_adafruit_gfx.print(cosH < -1.0 ? "Полярный день!" : "Полярная ночь!");
    return;
  }

  double halfDayHrs = acos(cosH) * 180.0 / PI / 15.0;
  int tzHrs = parseTzOffsetHours(tzString);
  double solarNoon = 12.0 + tzHrs - (cityLon / 15.0);

  double riseH = solarNoon - halfDayHrs;
  double setH  = solarNoon + halfDayHrs;
  while (riseH < 0) riseH += 24.0;
  while (setH >= 24.0) setH -= 24.0;

  int rHr = (int)riseH, rMn = (int)((riseH - rHr) * 60);
  int sHr = (int)setH,  sMn = (int)((setH - sHr) * 60);
  int dHr = (int)(halfDayHrs * 2.0), dMn = (int)(((halfDayHrs * 2.0) - dHr) * 60);

  double goldH = setH - 0.85;
  if (goldH < 0) goldH += 24.0;
  int gHr = (int)goldH, gMn = (int)((goldH - gHr) * 60);

  int16_t x1, y1;
  uint16_t w, h;
  char valStr[16];

  // 1. Восход
  display.fillRoundRect(10, 42, 220, 42, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
  u8g2_for_adafruit_gfx.setCursor(18, 70);
  u8g2_for_adafruit_gfx.print("Восход:");
  snprintf(valStr, sizeof(valStr), "%02d:%02d", rHr, rMn);
  display.setFont(&FreeSansBold12pt7b);
  display.setTextColor(C_WHITE);
  display.getTextBounds(valStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(220 - (int)w, 71);
  display.print(valStr);
  display.setFont(NULL);

  // 2. Закат
  display.fillRoundRect(10, 89, 220, 42, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(18, 117);
  u8g2_for_adafruit_gfx.print("Закат:");
  snprintf(valStr, sizeof(valStr), "%02d:%02d", sHr, sMn);
  display.setFont(&FreeSansBold12pt7b);
  display.setTextColor(C_WHITE);
  display.getTextBounds(valStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(220 - (int)w, 118);
  display.print(valStr);
  display.setFont(NULL);

  // 3. Световой день
  display.fillRoundRect(10, 136, 220, 42, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(18, 164);
  u8g2_for_adafruit_gfx.print("День:");
  snprintf(valStr, sizeof(valStr), "%d:%02d", dHr, dMn);
  display.setFont(&FreeSansBold12pt7b);
  display.setTextColor(C_WHITE);
  display.getTextBounds(valStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(220 - (int)w, 165);
  display.print(valStr);
  display.setFont(NULL);

  // 4. Золотой час
  display.fillRoundRect(10, 183, 220, 44, 8, C_DARK_CARD);
  display.drawRoundRect(10, 183, 220, 44, 8, C_YELLOW);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(18, 212);
  u8g2_for_adafruit_gfx.print("Фоточас:");
  snprintf(valStr, sizeof(valStr), "%02d:%02d", gHr, gMn);
  display.setFont(&FreeSansBold12pt7b);
  display.setTextColor(C_YELLOW);
  display.getTextBounds(valStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(220 - (int)w, 213);
  display.print(valStr);
  display.setFont(NULL);
}
// =========================================================================
// КОНЕЦ БЛОКА 27 ИЗ 32
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 28 ИЗ 36: ЭКРАН 7 — БИОРИТМЫ ДНЯ (КРУПНЫЕ ШРИФТЫ)
// =========================================================================
int bioSubMode = 0; // 0 = Шкалы дня, 1 = График на 7 дней
int bioBirthYear  = 1995;
int bioBirthMonth = 1;
int bioBirthDay   = 1;

void loadBiorhythmPrefs() {
  prefs.begin("kotbaton", true);
  bioBirthYear  = prefs.getInt("bio_y", 1995);
  bioBirthMonth = prefs.getInt("bio_m", 1);
  bioBirthDay   = prefs.getInt("bio_d", 1);
  prefs.end();
}

long daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097L + (long)doe - 719468L;
}

void drawBiorhythmPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(18, 28);
  u8g2_for_adafruit_gfx.print(bioSubMode == 0 ? "БИОРИТМЫ ДНЯ" : "ГРАФИК 7 ДНЕЙ");

  time_t now = time(nullptr);
  if (now < 1600000000) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(44, 120);
    u8g2_for_adafruit_gfx.print("Жду время NTP...");
    return;
  }

  struct tm t;
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  localtime_r(&now, &t);

  long todayDays = daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
  long birthDays = daysFromCivil(bioBirthYear, bioBirthMonth, bioBirthDay);
  long ageDays   = max(1L, todayDays - birthDays);

  if (bioSubMode == 0) {
    int phys = (int)round(sin(2.0 * PI * ageDays / 23.0) * 100.0);
    int emot = (int)round(sin(2.0 * PI * ageDays / 28.0) * 100.0);
    int intl = (int)round(sin(2.0 * PI * ageDays / 33.0) * 100.0);

    struct BioRow { const char* name; int val; uint16_t col; };
    BioRow rows[3] = {
      { "Физика",    phys, C_GREEN },
      { "Эмоции",    emot, C_PINK },
      { "Интеллект", intl, C_CYAN }
    };

    for (int i = 0; i < 3; i++) {
      int y = 42 + i * 56;
      display.fillRoundRect(10, y, 220, 50, 8, C_DARK_CARD);
      u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(rows[i].col);
      u8g2_for_adafruit_gfx.setCursor(18, y + 22);
      u8g2_for_adafruit_gfx.print(rows[i].name);

      char pBuf[12];
      snprintf(pBuf, sizeof(pBuf), "%+d%%", rows[i].val);
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      int pw = u8g2_for_adafruit_gfx.getUTF8Width(pBuf);
      u8g2_for_adafruit_gfx.setCursor(220 - pw, y + 22);
      u8g2_for_adafruit_gfx.print(pBuf);

      display.drawRect(18, y + 30, 204, 11, C_GRAY);
      display.drawFastVLine(120, y + 28, 15, C_WHITE);
      int barLen = (abs(rows[i].val) * 100) / 100;
      if (rows[i].val >= 0) display.fillRect(120, y + 32, barLen, 7, rows[i].col);
      else                  display.fillRect(120 - barLen, y + 32, barLen, 7, rows[i].col);
    }
  } else {
    display.fillRoundRect(10, 42, 220, 148, 10, C_DARK_CARD);
    display.drawFastHLine(16, 116, 208, C_GRAY);
    display.drawFastVLine(120, 48, 136, C_YELLOW);

    for (int x = 0; x < 204; x += 2) {
      double dOff = -3.0 + (x / 204.0) * 6.0;
      double dVal = (double)ageDays + dOff;
      int yP = 116 - (int)(sin(2.0 * PI * dVal / 23.0) * 60.0);
      int yE = 116 - (int)(sin(2.0 * PI * dVal / 28.0) * 60.0);
      int yI = 116 - (int)(sin(2.0 * PI * dVal / 33.0) * 60.0);
      display.fillCircle(18 + x, yP, 1, C_GREEN);
      display.fillCircle(18 + x, yE, 1, C_PINK);
      display.fillCircle(18 + x, yI, 1, C_CYAN);
    }

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN); u8g2_for_adafruit_gfx.setCursor(14, 208); u8g2_for_adafruit_gfx.print("Физ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);  u8g2_for_adafruit_gfx.setCursor(54, 208); u8g2_for_adafruit_gfx.print("Эмоц");
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);  u8g2_for_adafruit_gfx.setCursor(104, 208); u8g2_for_adafruit_gfx.print("Инт");
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);u8g2_for_adafruit_gfx.setCursor(148, 208); u8g2_for_adafruit_gfx.print("|Сегодня");
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(28, 232);
  u8g2_for_adafruit_gfx.print("1 тап — сменить вид");
}
// =========================================================================
// КОНЕЦ БЛОКА 28 ИЗ 36
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 29 ИЗ 36: ЭКРАН 6 — ОРАКУЛ (ТАБЛИЦЫ ТАРО И РУН ОДИНА)
// =========================================================================
int oracleMode = 0; // 0 = Таро (22), 1 = Руны (24), 2 = И-Цзин (64)
int oracleCardIdx = -1; // -1 = экран ожидания до нажатия
unsigned long oracleAnimStart = 0;
bool oracleFlipping = false;
unsigned long oracleTextStart = 0;

const char* const tarotNames[22] PROGMEM = {
  "0. Шут", "I. Маг", "II. Жрица", "III. Императрица", "IV. Император",
  "V. Иерофант", "VI. Влюблённые", "VII. Колесница", "VIII. Сила", "IX. Отшельник",
  "X. Колесо Фортуны", "XI. Справедливость", "XII. Повешенный", "XIII. Смерть", "XIV. Умеренность",
  "XV. Дьявол", "XVI. Башня", "XVII. Звезда", "XVIII. Луна", "XIX. Солнце",
  "XX. Суд", "XXI. Мир"
};
const char* const tarotMeaning[22] PROGMEM = {
  "Смелый шаг в новое и лёгкость бытия", "Все инструменты и сила в твоих руках",
  "Доверься тихому голосу интуиции", "Время расцвета, заботы и изобилия",
  "Порядок, твёрдая воля и надёжность", "Мудрый совет и верность традициям",
  "Выбор сердцем и гармония союза", "Стремительный рывок к заветной цели",
  "Мягкая внутренняя мощь победит всё", "Пауза для поиска истины внутри себя",
  "Удачный поворот судьбы в твою пользу", "Честный итог: каждый получит по делам",
  "Взгляни на ситуацию под новым углом", "Старое уходит, расчищая путь новому",
  "Золотая середина и спокойный баланс", "Не поддавайся искушениям и страхам",
  "Внезапные перемены разрушат иллюзии", "Свет надежды и вдохновение впереди",
  "Тайное скоро станет явным, не спеши", "Ясный успех, радость и тепло жизни",
  "Время обновления и важного решения", "Гармония, завершение цикла и победа"
};

const char* const runeNames[24] PROGMEM = {
  "Феху", "Уруз", "Турисаз", "Ансуз", "Райдо", "Кеназ", "Гебо", "Вуньо",
  "Хагалаз", "Наутиз", "Иса", "Йера", "Эйваз", "Перт", "Альгиз", "Соулу",
  "Тейваз", "Беркана", "Эваз", "Манназ", "Лагуз", "Ингуз", "Одал", "Дагаз"
};
const char* const runeMeaning[24] PROGMEM = {
  "Прибыль, ресурс и новый достаток", "Прилив сил, здоровье и прорыв",
  "Защита границ и расчистка пути", "Весть, мудрое слово и вдохновение",
  "Удачная дорога и верное направление", "Озарение, ясность и творческий огонь",
  "Щедрый дар, партнёрство и баланс", "Светлая радость и исполнение желаний",
  "Очищающая буря перед обновлением", "Терпение и стойкость в испытании",
  "Пауза и заморозка: время копить силы", "Заслуженный урожай за прошлые труды",
  "Защита, гибкость и преодоление преград", "Счастливый случай и раскрытие тайны",
  "Надёжный щит и поддержка высших сил", "Победа, энергия солнца и триумф",
  "Честь, смелость и воля к победе", "Рост, обновление и мягкая забота",
  "Быстрый прогресс и верный союзник", "Помощь людей и ясность ума",
  "Поток удачи и тонкое чутьё", "Плодородие, завершение и новый старт",
  "Дом, корни и укрепление наследия", "Рассвет: резкий поворот к лучшему"
};
// =========================================================================
// КОНЕЦ БЛОКА 29 ИЗ 36
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 30 ИЗ 36: ЭКРАН 6 — КНИГА ПЕРЕМЕН (И-ЦЗИН) И ОТРИСОВКА ОРАКУЛА
// =========================================================================
const char* const ichingNames[64] PROGMEM = {
  "1. Творчество", "2. Исполнение", "3. Начальная трудность", "4. Недоразвитость",
  "5. Необходимость ждать", "6. Тяжба", "7. Войско", "8. Приближение",
  "9. Воспитание малым", "10. Наступление", "11. Расцвет", "12. Упадок",
  "13. Родня", "14. Обладание великим", "15. Смирение", "16. Вольность",
  "17. Последование", "18. Исправление", "19. Посещение", "20. Созерцание",
  "21. Стиснутые зубы", "22. Убранство", "23. Разорение", "24. Возврат",
  "25. Беспорочность", "26. Воспитание великим", "27. Питание", "28. Переразвитие",
  "29. Повторная опасность", "30. Сияние", "31. Взаимодействие", "32. Постоянство",
  "33. Бегство", "34. Мощь великого", "35. Восход", "36. Поражение света",
  "37. Домашние", "38. Разлад", "39. Препятствие", "40. Разрешение",
  "41. Убыль", "42. Приумножение", "43. Выход", "44. Перечение",
  "45. Воссоединение", "46. Подъём", "47. Истощение", "48. Колодец",
  "49. Смена", "50. Жертвенник", "51. Молния", "52. Сосредоточенность",
  "53. Течение", "54. Невеста", "55. Изобилие", "56. Странствие",
  "57. Проникновение", "58. Радость", "59. Раздробление", "60. Ограничение",
  "61. Внутренняя правда", "62. Переразвитие малого", "63. Уже конец", "64. Ещё не конец"
};
const char* const ichingMeaning[64] PROGMEM = {
  "Время смелых инициатив и созидания", "Прими поток событий с мягкой силой",
  "Не спеши: фундамент требует терпения", "Учись у жизни и ищи мудрый совет",
  "Спокойное ожидание принесёт плоды", "Избегай споров, ищи мирный компромисс",
  "Дисциплина и чёткий план ведут к цели", "Объединяйся с единомышленниками",
  "Малые шаги сейчас важнее рывков", "Действуй смело, но соблюдай такт",
  "Гармония неба и земли: время удачи", "Застой временный — береги ресурсы",
  "Открытость людям принесёт поддержку", "Большой успех и щедрость судьбы",
  "Скромность откроет любые двери", "Вдохновение и радостный подъём",
  "Гибко следуй за ходом обстоятельств", "Время навести порядок в старых делах",
  "Благоприятный момент для роста", "Остановись и оцени картину целиком",
  "Решительно устрани главное препятствие", "Красота и форма украсят твоё дело",
  "Отпусти то, что уже отжило свой срок", "Свет возвращается: новый добрый цикл",
  "Искренность и чистые намерения защитят", "Накопленный опыт готов к применению",
  "Следи за тем, чем питаешь ум и тело", "Сбавь нагрузку, чтобы не перегореть",
  "Сохраняй хладнокровие в сложный час", "Ясность ума осветит верную дорогу",
  "Тёплый отклик и притяжение сердец", "Верность курсу принесёт стабильность",
  "Мудрое отступление сохранит силы", "Великая энергия требует мудрости",
  "Стремительный рост и признание", "Сбереги внутренний свет в тени",
  "Уют, семья и порядок в близком кругу", "Разные взгляды — повод понять другого",
  "Обойди преграду с помощью друзей", "Напряжение спадает, путь свободен",
  "Уступи в малом, чтобы выиграть в большом", "Время роста, щедрости и прибавления",
  "Смело заяви о своём решении миру", "Будь внимателен к неожиданным встречам",
  "Сбор сил и единство вокруг общей цели", "Плавный и верный подъём в гору",
  "Отдохни: силы скоро восстановятся", "Неиссякаемый источник мудрости рядом",
  "Решительное обновление старых правил", "Новый уровень и преобразование судьбы",
  "Встряска принесёт ясность и бодрость", "Тишина ума и внутренний покой",
  "Постепенное, но надёжное развитие", "Терпение и такт в новых начинаниях",
  "Пик расцвета, яркости и изобилия", "Лёгкость в пути и новые горизонты",
  "Мягкая настойчивость пробьёт любую стену", "Искренняя радость и добрые вести",
  "Рассей сомнения и объедини усилия", "Разумные рамки помогут сохранить силу",
  "Искренность сердца творит чудеса", "Внимание к мелочам принесёт успех",
  "Дело завершено — сохраняй бдительность", "Финал близко, но нужен последний шаг"
};

int oracleBagTarot[22], oracleBagTarotPos = 99, lastTarotCard = -1;
int oracleBagRune[24],  oracleBagRunePos  = 99, lastRuneCard  = -1;
int oracleBagIching[64],oracleBagIchingPos= 99, lastIchingCard= -1;

int pickUniqueFromBag(int* bag, int size, int& pos, int& lastVal) {
  if (pos >= size) {
    for (int i = 0; i < size; i++) bag[i] = i;
    for (int i = size - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = bag[i]; bag[i] = bag[j]; bag[j] = tmp;
    }
    if (bag[0] == lastVal && size > 1) {
      int tmp = bag[0]; bag[0] = bag[size - 1]; bag[size - 1] = tmp;
    }
    pos = 0;
  }
  lastVal = bag[pos++];
  return lastVal;
}

void drawNewOracleCard() {
  oracleFlipping = true;
  oracleAnimStart = millis();
  oracleTextStart = millis();
  if (oracleMode == 0) oracleCardIdx = pickUniqueFromBag(oracleBagTarot, 22, oracleBagTarotPos, lastTarotCard);
  else if (oracleMode == 1) oracleCardIdx = pickUniqueFromBag(oracleBagRune, 24, oracleBagRunePos, lastRuneCard);
  else oracleCardIdx = pickUniqueFromBag(oracleBagIching, 64, oracleBagIchingPos, lastIchingCard);
  playSecretMelody();
}

void drawOraclePage() {
  unsigned long now = millis();
  display.fillScreen(C_BG);

  const char* titles[3] = { "КАРТА ТАРО", "РУНА ОДИНА", "КНИГА ПЕРЕМЕН" };
  uint16_t modeCols[3] = { C_PINK, C_CYAN, C_YELLOW };

  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(modeCols[oracleMode]);
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(titles[oracleMode]);
  u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 28);
  u8g2_for_adafruit_gfx.print(titles[oracleMode]);

  // Экран ожидания при входе (расклад не выдаётся до нажатия)
  if (oracleCardIdx < 0) {
    display.fillRoundRect(16, 44, 208, 156, 14, C_DARK_CARD);
    display.drawRoundRect(16, 44, 208, 156, 14, modeCols[oracleMode]);
    drawStarShape(120, 96, 26, modeCols[oracleMode]);
    drawStarShape(120, 96, 11, C_YELLOW);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(32, 152);
    u8g2_for_adafruit_gfx.print("Загадай вопрос");
    u8g2_for_adafruit_gfx.setCursor(52, 178);
    u8g2_for_adafruit_gfx.print("и жми тап!");

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(10, 226);
    u8g2_for_adafruit_gfx.print("1т:вытянуть • 2т:режим");
    return;
  }

  int cardW = 216;
  if (oracleFlipping) {
    float p = (now - oracleAnimStart) / 650.0f;
    if (p >= 1.0f) oracleFlipping = false;
    else cardW = max(16, (int)(fabs(cos(p * PI)) * 216.0f));
  }

  int cx = 120 - cardW / 2;
  display.fillRoundRect(cx, 44, cardW, 156, 14, C_DARK_CARD);
  display.drawRoundRect(cx, 44, cardW, 156, 14, modeCols[oracleMode]);

  if (!oracleFlipping && cardW > 140) {
    String cName = "", cMean = "";
    if (oracleMode == 0) {
      int idx = constrain(oracleCardIdx, 0, 21);
      cName = String(FPSTR(tarotNames[idx]));
      cMean = String(FPSTR(tarotMeaning[idx]));
    } else if (oracleMode == 1) {
      int idx = constrain(oracleCardIdx, 0, 23);
      cName = String(FPSTR(runeNames[idx]));
      cMean = String(FPSTR(runeMeaning[idx]));
    } else {
      int idx = constrain(oracleCardIdx, 0, 63);
      cName = String(FPSTR(ichingNames[idx]));
      cMean = String(FPSTR(ichingMeaning[idx]));
    }

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    int nw = u8g2_for_adafruit_gfx.getUTF8Width(cName.c_str());
    u8g2_for_adafruit_gfx.setCursor(max(18, (240 - nw) / 2), 74);
    u8g2_for_adafruit_gfx.print(cName);

    display.drawFastHLine(24, 84, 192, C_GRAY);

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    int totalLines = countWrappedLines(cMean, 196);
    int maxScroll = max(0, (totalLines - 4) * 22);
    int scrollPx = 0;
    if (maxScroll > 0 && oracleTextStart > 0) {
      unsigned long dur = (unsigned long)maxScroll * 45UL;
      unsigned long cyc = 2000UL + dur + 2000UL;
      unsigned long ph = (now - oracleTextStart) % cyc;
      if (ph < 2000UL) scrollPx = 0;
      else if (ph < 2000UL + dur) scrollPx = (int)(((ph - 2000UL) * (unsigned long)maxScroll) / dur);
      else scrollPx = maxScroll;
    }
    drawWrappedUtf8Scrolled(cMean, 20, 110, 196, 22, scrollPx, 92, 192);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(10, 226);
  u8g2_for_adafruit_gfx.print("1т:вытянуть • 2т:режим");
}
// =========================================================================
// КОНЕЦ БЛОКА 30 ИЗ 36
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 31 ИЗ 36: ЭКРАН 9 — КАКОЙ СЕГОДНЯ ДЕНЬ (ЯНВАРЬ — ИЮНЬ)
// =========================================================================
const char* const dailyEvents366[366] PROGMEM = {
  "Новый год и начало календаря!", "День научной фантастики", "День рождения соломинки", "Всемирный день азбуки Брайля", "День скаутов и следопытов",
  "Рождественский сочельник", "Рождество Христово", "День детского кино", "День путешествий на воздушном шаре", "День открытия метро в Лондоне",
  "Международный день спасибо", "День работника прокуратуры РФ", "День российской печати", "Старый Новый год", "День рождения Википедии",
  "Всемирный день группы The Beatles", "День детских изобретений", "День рождения снеговика", "Крещение Господне", "День пингвинов",
  "Международный день объятий", "День рождения воздушной кукурузы", "День ручного письма (почерка)", "Международный день эскимо", "Татьянин день (День студентов)",
  "Международный день таможенника", "День снятия блокады Ленинграда", "Международный день защиты данных", "День рождения автомобиля", "День Деда Мороза и Снегурочки",
  "День рождения русской водки (Менделеев)", "День ежа в США и Канаде", "День рождения резиновых калош", "Всемирный день борьбы с раком", "День эрудита",
  "Международный день бармена", "День рождения огнетушителя", "День российской науки", "Международный день стоматолога", "День памяти А.С. Пушкина",
  "Всемирный день больного", "День рождения Дарвина", "Всемирный день радио", "День святого Валентина и День книгодарения", "День памяти воинов-интернационалистов",
  "День поиска запахов", "День спонтанного проявления доброты", "День рождения батарейки", "Всемирный день китов", "День леденцовых петушков",
  "Международный день родного языка", "День приманивания хорошего настроения", "День защитника Отечества", "День рождения лотереи", "День составления географических карт",
  "День неторопливости", "Международный день полярного медведя", "День рождения грампластинки", "День сказочных персонажей (29 февраля)", "Первый день весны и День кошек в РФ!",
  "Международный день спички", "Всемирный день писателя", "Всемирный день дикой природы", "День рождения микрофона", "День выключенных гаджетов",
  "День рождения тюбика зубной пасты", "Международный женский день 8 Марта!", "День диджея", "День архивов в России", "День сотрудников наркоконтроля",
  "День рождения ананаса", "День рождения булавки", "Международный день числа Пи", "Всемирный день защиты прав потребителей", "День цветных карандашей",
  "День святого Патрика", "День воссоединения Крыма с Россией", "День моряка-подводника", "Международный день счастья", "Всемирный день поэзии",
  "Всемирный день воды", "День таксиста", "Всемирный метеорологический день", "День рождения паровоза", "День работника культуры России",
  "Фиолетовый день (День поддержки людей с эпилепсией)", "Всемирный день театра", "День рождения стиральной машины", "День специалиста юридической службы", "День защиты Земли",
  "День Эйфелевой башни", "День смеха и День птиц", "День единения народов России и Беларуси", "День веб-мастера (4.04)", "День рождения супа",
  "Международный день спорта", "Всемирный день здоровья", "День российской анимации", "День рождения джинсов", "День брата и сестры",
  "Международный день освобождения узников фашистских концлагерей", "День космонавтики (Полёт Ю. Гагарина!)", "Всемирный день рок-н-ролла", "День рождения троллейбуса", "Международный день культуры",
  "Всемирный день голоса", "День пожарной охраны (советской)", "День независимости Зимбабве", "День подснежника", "День рождения цирка",
  "День местного самоуправления в РФ", "Международный день Земли", "Всемирный день книг и авторского права", "День рождения шашлыка", "Всемирный день пингвинов",
  "День памяти жертв радиационных аварий (Чернобыль)", "День нотариата в России", "День рождения застёжки-молнии", "Международный день танца", "День пожарной охраны России",
  "Праздник Весны и Труда (1 Мая)", "День рождения почтовой марки", "Всемирный день свободы печати", "День звёздных войн (May the 4th)", "Международный день акушерки",
  "День святого Георгия Победоносца", "День радио (Изобретение А.С. Попова)", "Всемирный день Красного Креста", "День Великой Победы (9 Мая!)", "День рождения микроволновки",
  "День рождения Шрёдингера (кота)", "День экологического образования", "День Черноморского флота", "День фрилансера в России", "Международный день семей",
  "День биографов", "День рождения Интернета (WWW)", "Международный день музеев", "День пионерии", "Всемирный день метрологии",
  "День полярника в России", "Международный день биологического разнообразия", "День рождения пластилина", "День славянской письменности и культуры", "День филолога в России",
  "День российского предпринимательства", "Общероссийский день библиотек", "День пограничника", "День рождения скрепки", "День рождения фена",
  "Всемирный день без табака", "Международный день защиты детей", "День здорового питания", "День рождения крана", "Всемирный день охраны окружающей среды",
  "Пушкинский день России (День русского языка)", "День рождения видеомагнитофона", "Всемирный день океанов", "Международный день друзей", "День рождения киностудии Союзмультфильм",
  "День рождения шариковой ручки", "День России (12 Июня!)", "День рождения булавки", "Всемирный день донора крови", "День рождения фотографии",
  "День рождения холодильника", "Всемирный день борьбы с опустыниванием", "День рождения детской коляски", "День рождения бабочки", "Всемирный день беженцев",
  "Международный день йоги и День кинолога", "День памяти и скорби (22 июня 1941)", "Международный Олимпийский день", "День рождения эскалатора", "День дружбы и единения славян",
  "Международный день борьбы с наркоманией", "Всемирный день рыболовства", "День изобретателя и рационализатора", "День партизан и подпольщиков", "День рождения астероида",
  "День работников морского и речного флота", "Международный день собак",
// =========================================================================
// КОНЕЦ БЛОКА 31 ИЗ 36
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 32 ИЗ 36: КАКОЙ СЕГОДНЯ ДЕНЬ (ИЮЛЬ — ДЕКАБРЬ) И СИСТЕМА
// =========================================================================
  "День ГИБДД (ГАИ) России", "День рождения доллара", "День рождения бикини",
  "Всемирный день поцелуя", "День Ивана Купалы", "День семьи, любви и верности", "День рождения грампластинки", "День воинской славы (Полтавская битва)",
  "Всемирный день шоколада", "День фотографа", "День рождения кубика Рубика", "День взятия Бастилии", "День рождения маргарина",
  "День рисования на асфальте", "День рождения Диснейленда", "День рождения тетриса", "День рождения пирожков", "Международный день шахмат",
  "День металлурга и День рождения спички", "День находок", "Всемирный день китов и дельфинов", "День рождения растворимого кофе", "День рождения телефона",
  "День парашютиста в России", "День рождения гамбургера", "День PR-специалиста в России", "Международный день тигра", "Международный день дружбы",
  "День рождения Гарри Поттера", "День ВДВ (Воздушно-десантных войск)", "День арбуза", "День рождения шампанского", "День рождения светофора",
  "Международный день врачей мира за мир", "День рождения холодильника", "Всемирный день кошек (8 августа!)", "День книголюбов", "День рождения спички",
  "День рождения телевизора", "Международный день молодёжи", "Международный день левшей", "День рождения мессенджера Telegram", "День археолога",
  "День малинового варенья", "День рождения самовара", "День Воздушного Флота России", "Всемирный день фотографии", "День рождения Чебурашки",
  "День офицера России", "День Государственного флага РФ", "День воинской славы (Курская битва)", "День рождения чипсов", "День рождения консервной банки",
  "День рождения туалетной бумаги", "День российского кино", "День рождения галстука-бабочки", "День рождения мотоцикла", "День рождения пылесоса",
  "День блога", "День знаний (1 Сентября!)", "День российской гвардии", "День рождения телеигры Что? Где? Когда?", "Международный день благотворительности",
  "День рождения электрической лампочки", "День Бородинского сражения", "Международный день грамотности", "Всемирный день красоты", "День рождения плюшевого мишки",
  "День гранёного стакана", "День программиста (256-й день года!)", "День рождения пенициллина", "День рождения смайлика в Рунете", "День рождения Гринпис",
  "День рождения микроволновки", "День рождения GPS", "День рождения смайлика :-)", "День рождения Смайлика и оружейника", "День рождения смайла",
  "Международный день мира", "День осеннего равноденствия", "День рождения жевательной резинки", "День системного аналитика", "День рождения комиксов",
  "Всемирный день контрацепции", "Всемирный день туризма", "День воспитателя в России", "Всемирный день сердца", "День интернета в России",
  "Международный день музыки и пожилых людей", "Международный день улыбки", "День рождения Сергея Есенина", "День космических войск России (Первый спутник!)", "День учителя",
  "День рождения инстаграма", "День рождения вежливости", "День рождения пиццы", "Всемирный день почты", "Всемирный день психического здоровья",
  "Международный день девочек", "День рождения открытия Америки", "День рождения винни-пуха", "День рождения заповедников", "Всемирный день мытья рук",
  "День босса (Шефа)", "Международный день борьбы за ликвидацию нищеты", "День рождения конфет", "День лицеиста", "Международный день повара",
  "День рождения цемента", "День рождения ксерокса", "День работников рекламы", "День рождения нейлона", "День рождения кабельного ТВ",
  "Праздник белых журавлей", "День рождения швейной машинки", "Всемирный день аудиовизуального наследия", "День рождения комсомола", "День тренера в России",
  "Хэллоуин и День рождения Кот-Батон кода!", "День судебного пристава РФ", "День рождения балета", "День рождения кассового аппарата", "День народного единства (4 Ноября!)",
  "День военного разведчика", "День рождения цветного телевизора", "День рождения рентгена", "День рождения неоновой рекламы", "Всемирный день науки",
  "Всемирный день шопинга (11.11)", "День рождения Сбербанка России", "Всемирный день доброты", "День социолога", "Всероссийский день призывника",
  "Международный день толерантности", "День рождения Деда Мороза в России!", "День рождения Микки Мауса", "День ракетных войск и артиллерии", "Всемирный день ребёнка",
  "Всемирный день телевидения", "День сыновей", "День рождения эскимо на палочке", "День рождения эволюции Дарвина", "День рождения оперы",
  "Всемирный день информации", "День морской пехоты России", "День рождения буквы Ё", "День рождения телеграфа", "День рождения компьютера",
  "Всемирный день борьбы со СПИДом", "День банковского работника России", "Международный день инвалидов", "День заказов подарков Деду Морозу", "День добровольца (волонтёра) в РФ",
  "День рождения микроволновки", "Международный день гражданской авиации", "День рождения компьютерной мыши", "День героев Отечества", "Всемирный день футбола",
  "Международный день танго", "День Конституции Российской Федерации", "День медведя в России", "День рождения магнолии", "Международный день чая",
  "День рождения Бетховена", "День рождения ракетных войск стратегического назначения", "День рождения Снегурочки", "День снабженца в России", "День рождения сангрии",
  "День рождения кроссворда", "День энергетика (самый короткий день)", "День дальневосточной авиации", "День рождения елочного шара", "Католическое Рождество",
  "День подарков (Boxing Day)", "День спасателя Российской Федерации", "Международный день кино", "День рождения виолончели", "День образования СССР",
  "С Новым Годом, с Наступающим!"
};

void drawTodayHolidayPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(32, 28);
  u8g2_for_adafruit_gfx.print("КАКОЙ СЕГОДНЯ ДЕНЬ");

  time_t now = time(nullptr);
  struct tm t;
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  localtime_r(&now, &t);

  int idx = constrain(t.tm_yday, 0, 365);
  String evText = String(FPSTR(dailyEvents366[idx]));

  char dStr[32];
  snprintf(dStr, sizeof(dStr), "%d %s", t.tm_mday, shortMonths[t.tm_mon]);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  int dw = u8g2_for_adafruit_gfx.getUTF8Width(dStr);
  u8g2_for_adafruit_gfx.setCursor((240 - dw) / 2, 62);
  u8g2_for_adafruit_gfx.print(dStr);

  display.fillRoundRect(10, 74, 220, 134, 12, C_DARK_CARD);
  display.drawRoundRect(10, 74, 220, 134, 12, C_PINK);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  drawWrappedUtf8(evText, 20, 104, 198, 24, 4);
}

void drawSystemPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(8, 6, 224, 30, 8, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(44, 28);
  u8g2_for_adafruit_gfx.print("СИСТЕМА V8.0");

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(12, 60);
  u8g2_for_adafruit_gfx.print("RAM: " + String(ESP.getFreeHeap() / 1024) + " КБ");

  u8g2_for_adafruit_gfx.setCursor(12, 86);
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.print("Wi-Fi: Офлайн");
  } else {
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.print("IP:" + WiFi.localIP().toString());
  }

  unsigned long upSec = millis() / 1000UL;
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(12, 112);
  u8g2_for_adafruit_gfx.print("Работа: " + String(upSec / 3600) + "ч " + String((upSec % 3600) / 60) + "м");

  u8g2_for_adafruit_gfx.setCursor(12, 138);
  u8g2_for_adafruit_gfx.print("Роль: " + String(personalityNames[currentPersonality]));

  u8g2_for_adafruit_gfx.setCursor(12, 164);
  u8g2_for_adafruit_gfx.print("Звук: " + String(soundMuted ? "Выкл" : "Вкл"));

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(12, 196);
  u8g2_for_adafruit_gfx.print("1 тап — IP веб-пульта");
  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(12, 220);
  u8g2_for_adafruit_gfx.print("2 тапа — перезагрузка");
}
// =========================================================================
// КОНЕЦ БЛОКА 32 ИЗ 36
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 33 ИЗ 36: 8 КЛАССИЧЕСКИХ РЕТРО-СКРИНСЕЙВЕРОВ
// =========================================================================
bool screenSaverActive = false;
int screenSaverType = 0; // 0..7
unsigned long screenSaverStartTime = 0;
unsigned long nextSaverSwitchTime = 0;

struct Star3D { float x, y, z; };
Star3D stars[28];
bool starsInit = false;

struct MystPoint { float x, y, vx, vy; };
MystPoint mystPts[4];
bool mystInit = false;

struct BubbleItem { float x, y, r, vx, vy; uint16_t col; };
BubbleItem bubbles[12];
bool bubblesInit = false;

struct PipeWalker { int x, y, dir; uint16_t col; int steps; };
PipeWalker pipeW;
bool pipeInit = false;

uint8_t matrixCols[24];
bool matrixInit = false;

int spiroPrevX = -1, spiroPrevY = -1;
unsigned long spiroStartTime = 0;

void resetSaverBuffers(int sType) {
  display.fillScreen(C_BG);
  if (sType == 0) {
    for (int i = 0; i < 28; i++) {
      stars[i] = { (float)random(-110, 111), (float)random(-110, 111), (float)random(15, 240) };
    }
    starsInit = true;
  } else if (sType == 1) {
    for (int i = 0; i < 4; i++) {
      mystPts[i] = { (float)random(20, 220), (float)random(20, 220),
                     (random(0, 2) ? 2.5f : -2.5f), (random(0, 2) ? 2.1f : -2.1f) };
    }
    mystInit = true;
  } else if (sType == 2) {
    uint16_t bCols[4] = { C_CYAN, C_PINK, C_YELLOW, C_GREEN };
    for (int i = 0; i < 12; i++) {
      bubbles[i] = { (float)random(25, 215), (float)random(25, 215), (float)random(10, 24),
                     (random(-22, 23)) / 10.0f, (random(-22, 23)) / 10.0f, bCols[i % 4] };
      if (fabs(bubbles[i].vx) < 0.5f) bubbles[i].vx = 0.9f;
      if (fabs(bubbles[i].vy) < 0.5f) bubbles[i].vy = -0.9f;
    }
    bubblesInit = true;
  } else if (sType == 3) {
    spiroPrevX = -1;
    spiroPrevY = -1;
    spiroStartTime = millis();
  } else if (sType == 4) {
    pipeW = { 120, 120, random(0, 4), C_CYAN, 0 };
    pipeInit = true;
  } else if (sType == 5) {
    for (int i = 0; i < 24; i++) matrixCols[i] = random(0, 240);
    matrixInit = true;
  }
}

void drawClassicScreenSaver() {
  unsigned long now = millis();
  if (now > nextSaverSwitchTime) {
    screenSaverType = getNextUniqueSaver(8);
    resetSaverBuffers(screenSaverType);
    nextSaverSwitchTime = now + 22000UL;
  }

  // 0: ЗВЁЗДНЫЙ ПОЛЁТ (STARFIELD)
  if (screenSaverType == 0) {
    if (!starsInit) resetSaverBuffers(0);
    display.fillScreen(C_BG);
    for (int i = 0; i < 28; i++) {
      stars[i].z -= 6.5f;
      if (stars[i].z <= 2.0f) {
        stars[i] = { (float)random(-110, 111), (float)random(-110, 111), 235.0f };
      }
      int sx = 120 + (int)((stars[i].x / stars[i].z) * 140.0f);
      int sy = 120 + (int)((stars[i].y / stars[i].z) * 140.0f);
      if (sx >= 2 && sx < 238 && sy >= 2 && sy < 238) {
        int r = (stars[i].z < 85.0f) ? 2 : 1;
        uint16_t c = (stars[i].z < 75.0f) ? C_WHITE : ((stars[i].z < 150.0f) ? C_CYAN : C_GRAY);
        display.fillCircle(sx, sy, r, c);
      }
    }
  }
  // 1: МИСТИЧЕСКИЕ ПОЛИГОНЫ (MYSTIFY)
  else if (screenSaverType == 1) {
    if (!mystInit) resetSaverBuffers(1);
    display.fillScreen(C_BG);
    for (int i = 0; i < 4; i++) {
      mystPts[i].x += mystPts[i].vx;
      mystPts[i].y += mystPts[i].vy;
      if (mystPts[i].x < 8 || mystPts[i].x > 232) mystPts[i].vx = -mystPts[i].vx;
      if (mystPts[i].y < 8 || mystPts[i].y > 232) mystPts[i].vy = -mystPts[i].vy;
    }
    uint16_t cols[3] = { C_CYAN, C_PINK, C_YELLOW };
    for (int echo = 0; echo < 3; echo++) {
      float off = echo * 4.2f;
      for (int i = 0; i < 4; i++) {
        int j = (i + 1) % 4;
        display.drawLine((int)(mystPts[i].x - mystPts[i].vx * off), (int)(mystPts[i].y - mystPts[i].vy * off),
                         (int)(mystPts[j].x - mystPts[j].vx * off), (int)(mystPts[j].y - mystPts[j].vy * off), cols[echo]);
      }
    }
  }
  // 2: МЫЛЬНЫЕ ПУЗЫРИ (BUBBLES)
  else if (screenSaverType == 2) {
    if (!bubblesInit) resetSaverBuffers(2);
    display.fillScreen(C_BG);
    for (int i = 0; i < 12; i++) {
      bubbles[i].x += bubbles[i].vx;
      bubbles[i].y += bubbles[i].vy;
      if (bubbles[i].x - bubbles[i].r < 2 || bubbles[i].x + bubbles[i].r > 238) bubbles[i].vx = -bubbles[i].vx;
      if (bubbles[i].y - bubbles[i].r < 2 || bubbles[i].y + bubbles[i].r > 238) bubbles[i].vy = -bubbles[i].vy;
      int bx = (int)bubbles[i].x, by = (int)bubbles[i].y, br = (int)bubbles[i].r;
      display.drawCircle(bx, by, br, bubbles[i].col);
      display.fillCircle(bx - br / 3, by - br / 3, max(2, br / 5), C_WHITE);
    }
  }
  // 3: АВТОРИСОВАНИЕ: ТОНКИЙ АЖУРНЫЙ СПИРОГРАФ (1 ПИКСЕЛЬ)
  else if (screenSaverType == 3) {
    if (now - spiroStartTime > 11000UL) {
      display.fillScreen(C_BG);
      spiroPrevX = -1;
      spiroStartTime = now;
    }
    float t = now / 210.0f;
    int x = 120 + (int)(62.0f * cosf(t) + 42.0f * cosf(t * 2.35f));
    int y = 120 + (int)(62.0f * sinf(t) - 42.0f * sinf(t * 2.35f));
    uint16_t c = themePalette[(now / 1100) % 9];
    if (spiroPrevX >= 0 && abs(x - spiroPrevX) < 35 && abs(y - spiroPrevY) < 35) {
      display.drawLine(spiroPrevX, spiroPrevY, x, y, c);
    } else {
      display.drawPixel(x, y, c);
    }
    spiroPrevX = x;
    spiroPrevY = y;
  }
  // 4: 3D-ТРУБОПРОВОД (PIPES)
  else if (screenSaverType == 4) {
    if (!pipeInit) resetSaverBuffers(4);
    const int dx[4] = { 10, -10, 0, 0 };
    const int dy[4] = { 0, 0, 10, -10 };
    for (int step = 0; step < 2; step++) {
      if (random(0, 5) == 0) pipeW.dir = random(0, 4);
      int nx = pipeW.x + dx[pipeW.dir];
      int ny = pipeW.y + dy[pipeW.dir];
      if (nx < 12 || nx > 228 || ny < 12 || ny > 228 || pipeW.steps > 55) {
        pipeW.x = random(3, 21) * 10;
        pipeW.y = random(3, 21) * 10;
        pipeW.col = themePalette[random(0, 9)];
        pipeW.steps = 0;
      } else {
        display.fillCircle(nx, ny, 4, pipeW.col);
        display.fillCircle(nx - 1, ny - 1, 1, C_WHITE);
        pipeW.x = nx; pipeW.y = ny; pipeW.steps++;
      }
    }
  }
  // 5: МАТРИЦА (ЦИФРОВОЙ ДОЖДЬ)
  else if (screenSaverType == 5) {
    if (!matrixInit) resetSaverBuffers(5);
    display.fillScreen(C_BG);
    display.setFont(NULL);
    display.setTextSize(1);
    for (int i = 0; i < 24; i++) {
      int x = i * 10 + 2;
      int headY = matrixCols[i];
      for (int k = 0; k < 8; k++) {
        int y = headY - k * 10;
        if (y >= 0 && y < 232) {
          display.setTextColor(k == 0 ? C_WHITE : (k < 3 ? C_GREEN : 0x0320));
          display.setCursor(x, y);
          display.print((char)('0' + ((i + k + now / 90) % 10)));
        }
      }
      matrixCols[i] += 7;
      if (matrixCols[i] > 320) matrixCols[i] = 0;
    }
  }
  // 6: ДЕТСКИЙ КАЛЕЙДОСКОП (12-ЛУЧЕВАЯ ЗЕРКАЛЬНАЯ СИММЕТРИЯ И ЦВЕТНЫЕ СТЁКЛЫШКИ)
  else if (screenSaverType == 6) {
    display.fillScreen(C_BG);
    float t = now / 950.0f;
    const uint16_t glassCols[7] = { C_CYAN, C_PINK, C_YELLOW, C_GREEN, C_ORANGE, C_PURPLE, C_RED };

    // 5 групп пересыпающихся цветных «стёклышек»
    for (int p = 0; p < 5; p++) {
      float r = 18.0f + 78.0f * (0.5f + 0.5f * sinf(t * (0.65f + p * 0.17f) + p * 1.3f));
      float baseA = t * (0.55f - p * 0.12f) + p * 0.9f;
      int sz = 5 + (p % 3) * 3;
      uint16_t col1 = glassCols[(p + (now / 2600)) % 7];
      uint16_t col2 = glassCols[(p + 3 + (now / 2600)) % 7];

      // 6 секторов × 2 зеркальных отражения = 12 лучей настоящей трубки-калейдоскопа
      for (int k = 0; k < 6; k++) {
        float sec = k * 1.047197f;
        for (int mir = 0; mir < 2; mir++) {
          float ang = sec + (mir == 0 ? baseA : -baseA);
          int x = 120 + (int)(cosf(ang) * r);
          int y = 120 + (int)(sinf(ang) * r);

          if (p == 0) {
            display.drawCircle(x, y, sz, col1);
            display.drawPixel(x, y, C_WHITE);
          } else if (p == 1) {
            display.drawLine(x - sz, y, x, y - sz, col1);
            display.drawLine(x, y - sz, x + sz, y, col2);
            display.drawLine(x + sz, y, x, y + sz, col1);
            display.drawLine(x, y + sz, x - sz, y, col2);
          } else if (p == 2) {
            display.drawTriangle(x, y - sz, x - sz, y + sz, x + sz, y + sz, col1);
          } else if (p == 3) {
            display.drawLine(120 + (int)(cosf(ang) * (r * 0.45f)), 120 + (int)(sinf(ang) * (r * 0.45f)), x, y, col2);
            display.fillCircle(x, y, 2, col1);
          } else {
            display.drawCircle(x, y, sz - 2, col2);
            display.drawCircle(x, y, sz + 2, col1);
          }
        }
      }
    }
    display.drawCircle(120, 120, 114, C_GRAY);
    display.drawCircle(120, 120, 6, C_YELLOW);
  }
  // 7: НОЧНЫЕ СВЕТЛЯЧКИ
  else {
    display.fillScreen(C_BG);
    for (int i = 0; i < 14; i++) {
      float t = now / (420.0f + i * 40.0f) + i * 1.7f;
      int x = 120 + (int)(sinf(t) * 96.0f);
      int y = 120 + (int)(cosf(t * 0.83f + i) * 96.0f);
      uint16_t c = (i % 2 == 0) ? C_YELLOW : C_GREEN;
      display.fillCircle(x, y, 3, c);
      display.drawCircle(x, y, 6, C_GRAY);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 33 ИЗ 36
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 34 ИЗ 39: API-ОБРАБОТЧИКИ ЭТАЛОННОГО ВЕБ-ПУЛЬТА V7.5 PRO
// =========================================================================
volatile int pendingWebAction = 0; // 1=AI анекдот, 2=Погода, 3=Reboot, 4=Курсы ЦБ
extern int shownMoodsInCycle;

String jsonEscape(const String& s) {
  String out;
  out.reserve(s.length() + 16);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '\\') out += "\\\\";
    else if (c == '"') out += "\\\"";
    else if (c == '\n') out += "\\n";
    else if (c == '\r') {}
    else out += c;
  }
  return out;
}

void sendNoCacheHeaders() {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Connection", "close");
}

void initPageOnEnter(int page, unsigned long now) {
  (void)now;
  clockSubMode = 0;
  weatherSubPage = 0;
  calMonthOffset = 0;
  bioSubMode = 0;
  if (page == 0) {
    shownMoodsInCycle = 0;
    applyMood(currentPersonality, currentSubMood);
  } else if (page == 1) {
    setNextEmotion(0, false, 900UL);
  } else if (page == 3 && !weatherLoadedOnce) {
    pendingWebAction = 2;
  } else if (page == 5) {
    aiPageOpenedTime = millis();
  } else if (page == 6) {
    oracleCardIdx = -1; // При переходе на экран Оракула ждём тапа или команды из пульта
    oracleFlipping = false;
  } else if (page == 10 && !ratesLoadedOnce) {
    pendingWebAction = 4;
  } else if (page == 13) {
    rpsChoice = -1;
    rpsSpinning = false;
  } else if (page == 14) {
    diceD6Value = -1;
    diceD6Spin = false;
  } else if (page == 15) {
    coinState = -1;
    coinSpin = false;
  }
}

void handleWebCmd() {
  unsigned long now = millis();
  lastActivity = now;
  if (screenSaverActive) {
    screenSaverActive = false;
    isAsleep = false;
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
  if (server.hasArg("kawaii")) {
    int kAct = server.arg("kawaii").toInt();
    currentPage = 1;
    if (kAct == 1)      handleSingleTapAction();
    else if (kAct == 2) handleDoubleTapAction();
    else if (kAct == 3) handleTripleTapAction();
    else                setNextEmotion(getNextKawaiiEmotion(false), true, 1400UL);
  }
  if (server.hasArg("oracle")) {
    currentPage = 6;
    drawNewOracleCard();
  }
  if (server.hasArg("omode")) {
    currentPage = 6;
    oracleMode = constrain(server.arg("omode").toInt(), 0, 2);
    oracleCardIdx = -1;
    oracleFlipping = false;
    playTapSound();
  }
  if (server.hasArg("char")) {
    currentPage = 0;
    startUniqueCharacterCycle(constrain(server.arg("char").toInt(), 0, TOTAL_CHARS - 1));
    playHappySound();
  }
  if (server.hasArg("automood")) {
    currentPage = 0;
    autoMoodEnabled = !autoMoodEnabled;
    savePreferences();
    if (autoMoodEnabled) triggerNextUniqueMoodAndChar();
    playTapSound();
    server.send(200, "text/plain", autoMoodEnabled ? "ON" : "OFF");
    return;
  }
  if (server.hasArg("sound"))     { playRandomMelody(); }
  if (server.hasArg("bumer"))     { playBumerMelody(); }
  if (server.hasArg("bright"))    { setScreenBrightness(!highBrightness); playTapSound(); }
  if (server.hasArg("mute")) {
    soundMuted = !soundMuted;
    savePreferences();
    if (!soundMuted) playTapSound();
    server.send(200, "text/plain", soundMuted ? "MUTED" : "UNMUTED");
    return;
  }
  if (server.hasArg("touch")) {
    isLocked = !isLocked;
    playTapSound();
    server.send(200, "text/plain", isLocked ? "LOCKED" : "UNLOCKED");
    return;
  }
  if (server.hasArg("cat_feed"))  { currentPage = 4; feedTamagotchiCat(); }
  if (server.hasArg("cat_play"))  { currentPage = 4; playTamagotchiCat(); }
  if (server.hasArg("cat_sleep")) { currentPage = 4; toggleSleepTamagotchiCat(); }
  if (server.hasArg("joke"))      { currentPage = 5; aiPageOpenedTime = now; pendingWebAction = 1; aiThought = "Подбираю анекдот..."; playTapSound(); }
  if (server.hasArg("wupd"))      { currentPage = 3; pendingWebAction = 2; playTapSound(); }
  if (server.hasArg("rupd"))      { currentPage = 10; pendingWebAction = 4; playTapSound(); }
  if (server.hasArg("rps"))       { currentPage = 13; startRpsGame(); }
  if (server.hasArg("d6"))        { currentPage = 14; rollDiceD6(); }
  if (server.hasArg("coin"))      { currentPage = 15; flipCoin(); }
  if (server.hasArg("saver"))     {
    screenSaverActive = true;
    screenSaverType = getNextUniqueSaver(8);
    resetSaverBuffers(screenSaverType);
    nextSaverSwitchTime = now + 22000UL;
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

void handleWebStatus() {
  server.sendHeader("Connection", "close");
  JSONVar obj;
  obj["busy"] = (pendingWebAction == 1);
  obj["text"] = aiThought;
  obj["error"] = lastAiError;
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

void handleSaveBirth() {
  server.sendHeader("Connection", "close");
  String d = server.hasArg("d") ? server.arg("d") : "";
  if (d.length() >= 10) {
    int y = d.substring(0, 4).toInt();
    int m = d.substring(5, 7).toInt();
    int day = d.substring(8, 10).toInt();
    if (y >= 1900 && y <= 2026 && m >= 1 && m <= 12 && day >= 1 && day <= 31) {
      bioBirthYear = y;
      bioBirthMonth = m;
      bioBirthDay = day;
      prefs.begin("kotbaton", false);
      prefs.putInt("bio_y", bioBirthYear);
      prefs.putInt("bio_m", bioBirthMonth);
      prefs.putInt("bio_d", bioBirthDay);
      prefs.end();
      currentPage = 7;
      bioSubMode = 0;
      screenSaverActive = false;
      lastActivity = millis();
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
  newCity.trim();
  newTz.trim();
  if (newCity.length() > 0) {
    cityName = newCity;
    if (newTz.length() > 0) tzString = newTz;
    cachedCoordsCity = "";
    weatherLoadedOnce = false;
    prefs.begin("kotbaton", false);
    prefs.putString("city", cityName);
    prefs.putString("tz", tzString);
    prefs.end();
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    currentPage = 3;
    weatherSubPage = 0;
    screenSaverActive = false;
    lastActivity = millis();
    pendingWebAction = 2;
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
// =========================================================================
// КОНЕЦ БЛОКА 34 ИЗ 39
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 35 ИЗ 39: ЭТАЛОННЫЙ ВЕБ-ПУЛЬТ V7.5 PRO (HTML ЧАСТЬ 1)
// =========================================================================
const char WEB_HEAD[] PROGMEM = R"rawliteral(<!DOCTYPE html><html lang='ru'><head>
<meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>Кот-Батон Пульт V8.0</title><style>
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
</style></head><body><h2>🐱 Кот-Батон V8.0</h2>

<div class='card'><div class='title'>😂 1. Анекдот / Шутка от ИИ</div>
<button class='accent send-btn' onclick="cmd('joke=1')">🎲 Новый анекдот ИИ</button>
<div id='reply'>)rawliteral";

const char WEB_MID[] PROGMEM = R"rawliteral(</div><div id='aiErrBox' class='err-box'></div></div>

<div class='card'><div class='title'>📱 2. Экраны (17 шт, повтор = 1 тап)</div>
<div class='grid' style='margin-bottom:8px'>
<button class='accent' onclick="cmd('page=0')">👀 0. Персонажи</button>
<button class='tama' onclick="cmd('nextpage=1')">➡️ След. экран</button>
</div>
<div class='grid3'>
<button class='purp' onclick="cmd('page=1')">✨ 1. Кавай-мордочка</button>
<button onclick="cmd('page=2')">🕒 2. Часы</button>
<button onclick="cmd('page=3')">🌤 3. Погода (5)</button>
<button class='tama' onclick="cmd('page=4')">🐱 4. Тамагочи</button>
<button onclick="cmd('page=5')">😂 5. Анекдот ИИ</button>
<button class='purp' onclick="cmd('page=6')">🔮 6. Оракул</button>
<button class='purp' onclick="cmd('page=7')">📈 7. Биоритмы</button>
<button onclick="cmd('page=8')">📅 8. Календарь</button>
<button onclick="cmd('page=9')">🎉 9. Какой день</button>
<button onclick="cmd('page=10')">💱 10. Валюты ЦБ</button>
<button onclick="cmd('page=11')">🌙 11. Луна</button>
<button onclick="cmd('page=12')">☀️ 12. Солнце</button>
<button onclick="cmd('page=13')">✌️ 13. Игра К-Н-Б</button>
<button onclick="cmd('page=14')">🎲 14. Кубик D6</button>
<button onclick="cmd('page=15')">🪙 15. Монетка</button>
<button onclick="cmd('page=16')">⚙️ 16. Система</button>
<button onclick="cmd('wupd=1')">🌤 Обн. погоду</button>
<button onclick="cmd('rupd=1')">💱 Обн. валюты</button>
</div>
<button class='mute send-btn' style='margin-top:8px' onclick="cmd('saver=1')">🌌 Скринсейвер (8 заставок)</button>

<div class='title' style='margin-top:10px'>🔮 Оракул (Таро • Руны • И-Цзин)</div>
<button class='purp send-btn' style='margin-bottom:8px' onclick="cmd('oracle=1')">🔮 Вытянуть знак</button>
<div class='grid3' style='margin-bottom:8px'>
<button onclick="cmd('omode=0')">🃏 Таро</button>
<button onclick="cmd('omode=1')">ᚦ Руны</button>
<button onclick="cmd('omode=2')">☯ И-Цзин</button>
</div>

<div class='title' style='margin-top:10px'>🐱 Уход за Тамагочи-Котом и Кавай-мордочка</div>
<div class='grid3' style='margin-bottom:8px'>
<button class='tama' onclick="cmd('cat_feed=1')">🐟 Покормить</button>
<button class='tama' onclick="cmd('cat_play=1')">🧶 Поиграть</button>
<button class='tama' onclick="cmd('cat_sleep=1')">💤 Сон / Подъём</button>
</div>
<div class='grid3'>
<button class='purp' onclick="cmd('kawaii=1')">🥰 Погладить</button>
<button class='purp' onclick="cmd('kawaii=2')">😮 Удивить</button>
<button class='purp' onclick="cmd('kawaii=3')">😤 Подразнить</button>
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
<button onclick="cmd('oracle=1')">🔮 Оракул</button>
<button onclick="cmd('saver=1')">🌌 Заставка</button>
</div></div>)rawliteral";
// =========================================================================
// КОНЕЦ БЛОКА 35 ИЗ 39
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 36А: ЭТАЛОННЫЙ ВЕБ-ПУЛЬТ V7.5 PRO (HTML НАСТРОЙКИ)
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
<button class='purp' onclick="cmd('char=8')">🔥 Стихии</button>
<button class='purp' onclick="cmd('char=9')">🚀 Космик</button>
</div><div style='margin-top:8px'>
<button id='autoMoodBtn' class='accent' style='width:100%' onclick='toggleAutoMood()'>🔄 Автосмена ролей: ВКЛ/ВЫКЛ</button>
</div></div>

<div class='card'><div class='title'>📈 5. Биоритмы (Дата рождения для Экрана 7)</div>
<div class='row'><input type='date' id='bDate'><button class='tama' style='width:auto;padding:0 14px' onclick='saveBirth()'>💾 Сохранить</button></div>
<div id='birthStatus' class='st-txt'></div></div>

<div class='card'><div class='title'>🔊 6. Звук, яркость и сенсор</div><div class='grid'>
<button class='accent' onclick="cmd('bright=1')">💡 Яркость экрана</button>
<button class='accent' onclick="cmd('sound=1')">🎵 Мелодия (16 шт)</button>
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

<div class='card'><div class='title'>📡 9. Настройка Wi-Fi и OTA</div>
<div class='row'><select id='wifiScanSel' onchange="if(this.value)document.getElementById('wifiSsidIn').value=this.value;"><option value=''>-- Нажмите «Найти» --</option></select>
<button class='tama' style='width:auto;padding:0 12px' onclick='scanWifi()'>🔍 Найти</button></div>
<div class='row'><input id='wifiSsidIn' placeholder='Или введите имя сети Wi-Fi'></div>
<div class='row'><input id='wifiPassIn' type='text' placeholder='Пароль от Wi-Fi'></div>
<button class='accent' style='width:100%' onclick='saveWifi()'>📶 Сохранить Wi-Fi и перезагрузить</button>
<div id='wifiStatus' class='st-txt'></div>
<button class='danger' style='width:100%;margin-top:8px' onclick='resetWifi()'>🗑 Сбросить Wi-Fi</button>
<form method='POST' action='/update' enctype='multipart/form-data' style='margin-top:10px'>
<input type='file' name='update' accept='.bin'>
<button type='submit' class='mute send-btn'>⬆️ Обновить прошивку (.bin)</button>
</form></div>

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
// =========================================================================
// КОНЕЦ БЛОКА 36А
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 36Б: ОТПРАВКА СТРАНИЦЫ ПУЛЬТА, МАРШРУТЫ И OTA
// =========================================================================
void handleAppPage() {
  String thoughtEsc = htmlEscape(aiThought);
  String provStr = String(aiProvider);
  const char* tailEnd = "';loadProvKey();};setInterval(async()=>{try{let d=await(await fetch('/status?t='+Date.now(),{cache:'no-store'})).json();if(!d.busy)updateAiUi(d);}catch(e){}},3500);</script></body></html>";

  size_t totalLen = strlen_P(WEB_HEAD) + thoughtEsc.length() + strlen_P(WEB_MID) +
                    strlen_P(WEB_TAIL) + provStr.length() + strlen(tailEnd);

  sendNoCacheHeaders();
  server.setContentLength(totalLen);
  server.send(200, "text/html; charset=utf-8", "");

  server.sendContent_P(WEB_HEAD);
  server.sendContent(thoughtEsc);
  server.sendContent_P(WEB_MID);
  server.sendContent_P(WEB_TAIL);
  server.sendContent(provStr);
  server.sendContent(tailEnd);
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
    sendNoCacheHeaders();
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
// КОНЕЦ БЛОКА 36Б
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 37 ИЗ 39: ЦИКЛ 100 ГЛАЗ (ПО ХАРАКТЕРАМ) И ОБРАБОТЧИКИ ТАПОВ
// =========================================================================
int touchTapCount = 0;
unsigned long lastTouchReleaseTime = 0;
unsigned long touchPressStartTime = 0;
bool touchWasPressed = false;
bool longPressHandled = false;

int charOrderBag[TOTAL_CHARS];
int charOrderPos = 10;
int moodOrderBag[10];
int moodOrderPos = 10;
int lastShownChar = -1;
int lastShownMood = -1;
int shownMoodsInCycle = 0;

int saverOrderBag[8];
int saverOrderPos = 99;
int lastShownSaver = -1;

int getNextUniqueSaver(int totalSavers) {
  if (saverOrderPos >= totalSavers) {
    for (int i = 0; i < totalSavers; i++) saverOrderBag[i] = i;
    for (int i = totalSavers - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = saverOrderBag[i]; saverOrderBag[i] = saverOrderBag[j]; saverOrderBag[j] = tmp;
    }
    if (saverOrderBag[0] == lastShownSaver && totalSavers > 1) {
      int tmp = saverOrderBag[0]; saverOrderBag[0] = saverOrderBag[totalSavers - 1]; saverOrderBag[totalSavers - 1] = tmp;
    }
    saverOrderPos = 0;
  }
  lastShownSaver = saverOrderBag[saverOrderPos++];
  return lastShownSaver;
}

void refillCharBag(int excludeChar) {
  for (int i = 0; i < TOTAL_CHARS; i++) charOrderBag[i] = i;
  for (int i = TOTAL_CHARS - 1; i > 0; i--) {
    int j = random(0, i + 1);
    int tmp = charOrderBag[i]; charOrderBag[i] = charOrderBag[j]; charOrderBag[j] = tmp;
  }
  if (charOrderBag[0] == excludeChar) {
    int tmp = charOrderBag[0]; charOrderBag[0] = charOrderBag[TOTAL_CHARS - 1]; charOrderBag[TOTAL_CHARS - 1] = tmp;
  }
  charOrderPos = 0;
}

void refillMoodBag(int excludeMood) {
  for (int i = 0; i < 10; i++) moodOrderBag[i] = i;
  for (int i = 9; i > 0; i--) {
    int j = random(0, i + 1);
    int tmp = moodOrderBag[i]; moodOrderBag[i] = moodOrderBag[j]; moodOrderBag[j] = tmp;
  }
  if (moodOrderBag[0] == excludeMood) {
    int tmp = moodOrderBag[0]; moodOrderBag[0] = moodOrderBag[9]; moodOrderBag[9] = tmp;
  }
  moodOrderPos = 0;
}

void startUniqueCharacterCycle(int forcedChar) {
  autoMoodEnabled = true;
  int startChar = constrain(forcedChar, 0, TOTAL_CHARS - 1);
  refillCharBag(startChar);
  for (int i = 0; i < TOTAL_CHARS; i++) {
    if (charOrderBag[i] == startChar) {
      int tmp = charOrderBag[0]; charOrderBag[0] = charOrderBag[i]; charOrderBag[i] = tmp;
      break;
    }
  }
  currentPersonality = charOrderBag[0];
  charOrderPos = 1;
  lastShownChar = currentPersonality;

  refillMoodBag(lastShownMood);
  currentSubMood = moodOrderBag[0];
  moodOrderPos = 1;
  lastShownMood = currentSubMood;

  shownMoodsInCycle = 1;
  applyMood(currentPersonality, currentSubMood);
  nextMoodChangeTime = millis() + 6000UL;
  savePreferences();
}

void triggerNextUniqueMoodAndChar() {
  if (moodOrderPos >= 10) {
    if (charOrderPos >= TOTAL_CHARS) {
      refillCharBag(lastShownChar);
    }
    currentPersonality = charOrderBag[charOrderPos++];
    lastShownChar = currentPersonality;
    refillMoodBag(lastShownMood);
  }
  currentSubMood = moodOrderBag[moodOrderPos++];
  lastShownMood = currentSubMood;
  shownMoodsInCycle++;

  applyMood(currentPersonality, currentSubMood);
  nextMoodChangeTime = millis() + random(5500, 8000);
}
void handleSingleTapAction() {
  if (currentPage == 0) {
    triggerNextUniqueMoodAndChar();
    playTapSound();
  } else if (currentPage == 1) {
    const int happyPool[8] = { 6, 7, 8, 9, 10, 11, 30, 31 };
    setNextEmotion(happyPool[random(0, 8)], true, 1200UL);
  } else if (currentPage == 2) {
    clockSubMode = (clockSubMode + 1) % 2;
    playTapSound();
  } else if (currentPage == 3) {
    weatherSubPage = (weatherSubPage + 1) % 5;
    playTapSound();
  } else if (currentPage == 4) {
    feedTamagotchiCat();
  } else if (currentPage == 5) {
    pendingWebAction = 1;
    playTapSound();
  } else if (currentPage == 6) {
    drawNewOracleCard();
  } else if (currentPage == 7) {
    bioSubMode = (bioSubMode + 1) % 2;
    playTapSound();
  } else if (currentPage == 8) {
    calMonthOffset = (calMonthOffset + 1) % 12;
    playTapSound();
  } else if (currentPage == 10) {
    pendingWebAction = 4;
    playTapSound();
  } else if (currentPage == 13) {
    startRpsGame();
  } else if (currentPage == 14) {
    rollDiceD6();
  } else if (currentPage == 15) {
    flipCoin();
  } else if (currentPage == 16) {
    showWebAppAddressScreen();
    delay(2800);
  } else {
    playTapSound();
  }
}

void handleDoubleTapAction() {
  if (currentPage == 0) {
    eyeThemeAuto = false;
    currentThemeIndex = (currentThemeIndex + 1) % 9;
    applyMood(currentPersonality, currentSubMood);
    savePreferences();
    playTapSound();
  } else if (currentPage == 1) {
    const int funnyPool[10] = { 12, 13, 14, 15, 16, 17, 28, 29, 36, 37 };
    setNextEmotion(funnyPool[random(0, 10)], true, 1200UL);
  } else if (currentPage == 3) {
    pendingWebAction = 2;
    playHappySound();
  } else if (currentPage == 10) {
    pendingWebAction = 4;
    playHappySound();
  } else if (currentPage == 4) {
    playTamagotchiCat();
  } else if (currentPage == 6) {
    oracleMode = (oracleMode + 1) % 3;
    drawNewOracleCard();
  } else if (currentPage == 16) {
    ESP.restart();
  } else {
    playTapSound();
  }
}

void handleTripleTapAction() {
  if (currentPage == 0) {
    int nextChar = (currentPersonality + 1) % TOTAL_CHARS;
    startUniqueCharacterCycle(nextChar);
    playHappySound();
  } else if (currentPage == 1) {
    const int dramaPool[8] = { 23, 24, 25, 26, 27, 32, 33, 34 };
    setNextEmotion(dramaPool[random(0, 8)], true, 1200UL);
  } else if (currentPage == 4) {
    toggleSleepTamagotchiCat();
  } else {
    currentPage = 0;
    applyMood(currentPersonality, currentSubMood);
    playTapSound();
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 37 ИЗ 39
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 38 ИЗ 39: СЕНСОР С АНТИДРЕБЕЗГОМ, ФИЗИКА ГЛАЗ И SETUP()
// =========================================================================
bool showingWebAddress = false;
unsigned long webAddressShownTime = 0;

void handleTouchSensor() {
  if (isLocked) { touchTapCount = 0; return; }

  unsigned long now = millis();
  static bool idleLevelKnown = false;
  static int idleLevel = LOW;
  static unsigned long lastDebounceTime = 0;
  static bool prevStableState = false;
  static bool isSuperLongHandled = false;

  int rawRead = digitalRead(TOUCH_PIN);
  if (!idleLevelKnown) { idleLevel = rawRead; idleLevelKnown = true; }

  bool rawPressed = (rawRead != idleLevel);
  if (rawPressed != touchWasPressed) {
    lastDebounceTime = now;
    touchWasPressed = rawPressed;
  }
  if ((now - lastDebounceTime) < 45UL) return;

  bool pinState = rawPressed;
  if (pinState && !prevStableState) {
    touchPressStartTime = now;
    longPressHandled = false;
    isSuperLongHandled = false;
    playTapSound();
    updateSoundPlayer();
  }

  // Сверхдолгое удержание (4 сек) — показать IP-адрес веб-пульта
  if (pinState && !isSuperLongHandled && (now - touchPressStartTime >= 4000UL)) {
    isSuperLongHandled = true;
    longPressHandled = true;
    touchTapCount = 0;
    lastActivity = now;
    screenSaverActive = false;
    showingWebAddress = true;
    webAddressShownTime = now;
    showWebAppAddressScreen();
  }

  if (!pinState && prevStableState) {
    unsigned long holdDuration = now - touchPressStartTime;

    if (!isSuperLongHandled && holdDuration >= 800UL) {
      touchTapCount = 0;
      lastActivity = now;

      if (showingWebAddress) {
        showingWebAddress = false;
        playTapSound();
      } else if (screenSaverActive) {
        screenSaverActive = false;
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
      if (showingWebAddress) {
        showingWebAddress = false;
        playTapSound();
      } else if (screenSaverActive) {
        screenSaverActive = false;
        shownMoodsInCycle = 0;
        currentPage = 0;
        triggerNextUniqueMoodAndChar();
        lastActivity = now;
        playTapSound();
      } else {
        touchTapCount++;
        lastTouchReleaseTime = now;
        lastActivity = now;
      }
    }
  }

  // Окно 450 мс для уверенного распознавания двойных и тройных тапов
  if (touchTapCount > 0 && !pinState && (now - lastTouchReleaseTime > 450UL)) {
    int count = touchTapCount;
    touchTapCount = 0;
    if (count >= 5 && currentPage == 0) {
      triggerSecretAnimation(1);
      playBumerMelody();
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

void updateEyesPhysics() {
  unsigned long now = millis();
  if (now > nextLookTime) {
    leftEye.targetX  = (120 - EYE_SPACING) + random(-14, 15);
    leftEye.targetY  = EYE_CENTER_Y + random(-10, 11);
    rightEye.targetX = (120 + EYE_SPACING) + random(-14, 15);
    rightEye.targetY = EYE_CENTER_Y + random(-10, 11);
    nextLookTime = now + random(2200, 5200);
  }
  leftEye.x  += (leftEye.targetX - leftEye.x) * 0.14f;
  leftEye.y  += (leftEye.targetY - leftEye.y) * 0.14f;
  rightEye.x += (rightEye.targetX - rightEye.x) * 0.14f;
  rightEye.y += (rightEye.targetY - rightEye.y) * 0.14f;

  if (!isBlinking && now > nextBlinkTime) {
    isBlinking = true;
    blinkClosing = true;
  }
  if (isBlinking) {
    if (blinkClosing) {
      blinkProgress += 0.24f;
      if (blinkProgress >= 1.0f) { blinkProgress = 1.0f; blinkClosing = false; }
    } else {
      blinkProgress -= 0.20f;
      if (blinkProgress <= 0.0f) {
        blinkProgress = 0.0f;
        isBlinking = false;
        nextBlinkTime = now + random(2800, 6800);
      }
    }
  }
  leftEye.blinkFactor = blinkProgress;
  rightEye.blinkFactor = blinkProgress;

  if (autoMoodEnabled && currentPage == 0 && !screenSaverActive && now > nextMoodChangeTime) {
    triggerNextUniqueMoodAndChar();
  }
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

  u8g2_for_adafruit_gfx.begin(display);
  u8g2_for_adafruit_gfx.setFontMode(1);

  loadPreferences();
  loadTamagotchiCat();
  loadBiorhythmPrefs();

  leftEye.x = 120 - EYE_SPACING; leftEye.y = EYE_CENTER_Y;
  rightEye.x = 120 + EYE_SPACING; rightEye.y = EYE_CENTER_Y;
  leftEye.targetX = leftEye.x; leftEye.targetY = leftEye.y;
  rightEye.targetX = rightEye.x; rightEye.targetY = rightEye.y;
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
  } else if (isOfflineMode) {
    aiThought = String(FPSTR(offlineThoughtsList[getNextUniqueThoughtIdx()]));
  }

  lastActivity = millis();
  lastAutoScreenTime = millis();
}
// =========================================================================
// КОНЕЦ БЛОКА 38 ИЗ 39
// =========================================================================



// =========================================================================
// НАЧАЛО БЛОКА 39 ИЗ 39: ГЛАВНЫЙ ЦИКЛ LOOP() (С ЗАЩИТОЙ БУЗЕРА И СЕНСОРА)
// =========================================================================
unsigned long lastHourlyChimeHour = 99;

void loop() {
  unsigned long now = millis();

  // 1. Фоновое автопереподключение к домашнему Wi-Fi раз в 10 минут
  static unsigned long lastWifiRetry = 0;
  if (!inConfigMode && isOfflineMode && !wifiSsid.isEmpty() && (now - lastWifiRetry > 600000UL)) {
    lastWifiRetry = now;
    clearSoundQueue();
    if (smartConnectWiFi(true)) {
      isOfflineMode = false;
      configTime(0, 0, "ntp1.vniiftri.ru", "ntp.msk-ix.ru", "ru.pool.ntp.org");
      setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
      tzset();
      MDNS.begin("kotbaton");
      setupWebServerRoutes();
    }
  }

  // 2. Веб-сервер пульта обрабатывается первым в цикле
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
      playHappySound();
    }
    delay(5);
    return;
  }

  handleTouchSensor();
  updateTamagotchiCat();
  updateSoundPlayer();

  // Экран показа IP-адреса веб-пульта (4 сек после удержания сенсора)
  if (showingWebAddress) {
    if (millis() - webAddressShownTime > 4000UL) {
      showingWebAddress = false;
    } else {
      delay(15);
      return;
    }
  }

  // 3. Автоматическая ночная яркость экрана (21:30 - 06:30)
  static int lastNightState = -1;
  int currentNightState = isSilentNightTime() ? 1 : 0;
  if (currentNightState != lastNightState) {
    lastNightState = currentNightState;
    setScreenBrightness(currentNightState == 0);
  }

  // 4. Сетевые задачи СТРОГО ПО ЗАПРОСУ + принудительное выключение бузера до старта HTTPS
  //    1=Анекдот ИИ, 2=Погода, 3=Reboot, 4=Курсы ЦБ РФ
  if (pendingWebAction != 0) {
    int act = pendingWebAction;
    pendingWebAction = 0;
    clearSoundQueue(); // Защита от долгого писка бузера во время ожидания ответа по сети

    if (act == 1) {
      fetchAiThought();
      aiPageOpenedTime = millis();
    } else if (act == 2) {
      if (currentPage == 3) { drawWeatherPage(); pushFrame(); }
      getWeatherAndForecast();
      playHappySound();
    } else if (act == 3) {
      delay(300);
      ESP.restart();
    } else if (act == 4) {
      if (currentPage == 10) { drawCurrencyRatesPage(); pushFrame(); }
      fetchCurrencyRates();
      playHappySound();
    }

    // Сброс состояния сенсора и таймера активности после сетевой паузы
    touchTapCount = 0;
    lastActivity = millis();
  }

  // 5. Ежечасный музыкальный сюрприз без повторов (вместо коротких курантов, только днём)
  time_t tNow = time(nullptr);
  if (tNow >= 1600000000) {
    struct tm tmNow;
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&tNow, &tmNow);
    if (tmNow.tm_min == 0 && tmNow.tm_sec <= 2 && lastHourlyChimeHour != (unsigned long)tmNow.tm_hour) {
      lastHourlyChimeHour = tmNow.tm_hour;
      if (!soundMuted && !isSilentNightTime()) {
        if (!screenSaverActive) {
          if (currentPage == 0) {
            applyMood(currentPersonality, 6); // Глазки-сердечки / праздник
            nextMoodChangeTime = now + 7000UL;
          } else if (currentPage == 1) {
            setNextEmotion(8, false, 1200UL); // Сияющий восторг
          }
        }
        playRandomMelody();
      }
    }
  }

  now = millis();
  unsigned long idleElapsed = (now >= lastActivity) ? (now - lastActivity) : 0;

  // Автопереключение экранов (только если включено вручную; Экран 1 пропускается)
  if (autoScreenEnabled && !screenSaverActive && (now - lastAutoScreenTime >= (unsigned long)autoScreenIntervalSec * 1000UL)) {
    lastAutoScreenTime = now;
    currentPage = (currentPage + 1) % TOTAL_PAGES;
    if (currentPage == 1) currentPage = 2;
  }

  // 6. СТРОГАЯ ЛОГИКА АВТОВОЗВРАТА И ЗАПУСКА СКРИНСЕЙВЕРА:
  //    - Экран 0 (Персонажи): уход в скринсейвер ТОЛЬКО после показа всех 10 ролей и 100 глаз
  if (currentPage == 0 && !screenSaverActive && shownMoodsInCycle >= 100 && idleElapsed > 8000UL) {
    clearSoundQueue();
    screenSaverActive = true;
    screenSaverType = getNextUniqueSaver(8);
    resetSaverBuffers(screenSaverType);
    nextSaverSwitchTime = now + 22000UL;
  }
  //    - Экран 1 (Кавайное существо): постоянный режим без автовозврата и без скринсейвера
  //    - Временные экраны 2..16: автовозврат на Экран 0 через 35 сек (или 50 сек для текста ИИ/Оракула)
  unsigned long returnTimeout = (currentPage == 5 || currentPage == 6) ? 50000UL : 35000UL;
  if (currentPage >= 2 && !screenSaverActive && !autoScreenEnabled && idleElapsed > returnTimeout) {
    currentPage = 0;
    shownMoodsInCycle = 0;
    applyMood(currentPersonality, currentSubMood);
  }

  // 7. Отрисовка текущего кадра
  if (screenSaverActive) {
    drawClassicScreenSaver();
  } else {
    if (currentPage == 0) {
      display.fillScreen(C_BG);
      updateEyesPhysics();
      drawUltraProEye(leftEye, true);
      drawUltraProEye(rightEye, false);
      drawSecretOverlay();
    } else if (currentPage == 1) {
      drawKawaiiMorphPage();
    } else if (currentPage == 2) {
      drawClockPage();
    } else if (currentPage == 3) {
      drawWeatherPage();
    } else if (currentPage == 4) {
      drawTamagotchiCatPage();
    } else if (currentPage == 5) {
      drawAiThoughtPage();
    } else if (currentPage == 6) {
      drawOraclePage();
    } else if (currentPage == 7) {
      drawBiorhythmPage();
    } else if (currentPage == 8) {
      drawCalendarPage();
    } else if (currentPage == 9) {
      drawTodayHolidayPage();
    } else if (currentPage == 10) {
      drawCurrencyRatesPage();
    } else if (currentPage == 11) {
      drawMoonPhasePage();
    } else if (currentPage == 12) {
      drawSunPhotoHourPage();
    } else if (currentPage == 13) {
      drawRpsGamePage();
    } else if (currentPage == 14) {
      drawDiceD6Page();
    } else if (currentPage == 15) {
      drawCoinPage();
    } else if (currentPage == 16) {
      drawSystemPage();
    }
  }

  pushFrame();
  delay(20);
}
// =========================================================================
// КОНЕЦ БЛОКА 39 ИЗ 39 — ПРОШИВКА KotBaton_Kawaii.ino ПОЛНОСТЬЮ ЗАВЕРШЕНА
// =========================================================================
