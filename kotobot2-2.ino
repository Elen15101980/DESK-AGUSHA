/*
 * =========================================================================
 * ПРОЕКТ: Умный настольный робот-помощник «KotoBot» (V8.4 OLED Family)
 * =========================================================================
 * ПЛАТА:      ESP32-C3 SuperMini + плата расширения (с разъёмом АКБ)
 * ЭКРАН:      OLED 0.96" 128x64, драйвер SSD1306 (I2C, 200 кГц)
 *             Пины I2C: SDA = GPIO 8, SCL = GPIO 9, VCC = 3.3V, GND = GND (0x3C)
 * ЗВУК:       Пьезоизлучатель / бузер (ШИМ ledcWriteTone, канал 0, 18 мелодий)
 *             Пины: (+) = GPIO 4, (-) = GND (ночной тихий режим: 21:30–06:30)
 * УПРАВЛЕНИЕ: Сенсорная кнопка TTP223 (GPIO 7) + Веб-пульт (kotobot.local)
 * ЭКРАНЫ:     20 рабочих экранов (0..19) + 8 умных заставок (вкл. Спутник на орбите)
 *             Кавайное существо (Экран 1): 36 эмоций с морфингом и пением под музыку
 * БИБЛИОТЕКИ: Adafruit_GFX, Adafruit_SSD1306, U8g2_for_Adafruit_GFX, Arduino_JSON
 * =========================================================================
 */

// =========================================================================
// БЛОК 1 ИЗ 20: БИБЛИОТЕКИ, ПИНЫ И ПРОТОТИПЫ ФУНКЦИЙ
// =========================================================================
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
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
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>

// Описание параметров лица Кавайного существа (для экрана морфинга)
struct FaceParams {
  float eyeW, eyeH, eyeR, pupilR;
  float topLid, botLid;
  float browAngle, browOffset;
  float mouthCurve, mouthWidth, mouthOpen;
  float blush, asym;
  uint8_t voiceGrp; // 0=Спокойствие, 1=Радость, 2=Восторг, 3=Любопытство, 4=Удивление, 5=Грусть, 6=Недовольство, 7=Зевок
};

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64

#define OLED_SDA   8   // Линия данных I2C (SDA)
#define OLED_SCL   9   // Линия тактирования I2C (SCL)
#define OLED_ADDR  0x3C
#define BUZZER_PIN 4   // Пьезобузер (+)
#define TOUCH_PIN  7   // Сенсорная кнопка TTP223

#define C_BG        SSD1306_BLACK
#define C_WHITE     SSD1306_WHITE

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
U8G2_FOR_ADAFRUIT_GFX u8g2_for_adafruit_gfx;
WebServer server(80);

void pushFrame() {
  display.display();
}

String aiThought = "Привет! Я KotoBot, система в норме!";
String lastAiError = "";
unsigned long lastAiCallTime = 0;
unsigned long aiResponseShownAt = 0;
bool isOfflineMode = false;
extern String tzString;

struct Eye;
void drawUltraProEye(Eye& e, bool isLeft);
void drawKawaiiMorphPage();
void setNextEmotion(int idx, bool withVoice, unsigned long durationMs = 1600UL);
void playKawaiiVoiceGroup(int voiceGrp);
void startRpsGame();
void drawAiJokePage();
void rollDiceD6();
void flipCoin();
void rollDicePoly(bool toggleType);
void showWebAppAddressScreen();
void setupWebServerRoutes();
int getNextUniqueSaver(int totalSavers);
bool smartConnectWiFi(bool silentBackground);
void startLivePostcard(int seasonIdx, bool randomStory);
void exitLivePostcardCleanup();
void initRuneTarot();
void initBinaryTelepath();
void initAlchemistGame();
// === КОНЕЦ БЛОКА 1 ===

// =========================================================================
// БЛОК 2 ИЗ 20: БИТОВЫЕ ИКОНКИ В PROGMEM (ЭКОНОМИЯ RAM)
// =========================================================================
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
const unsigned char bmp_tiny_fish[] PROGMEM = { 0x00,0x32,0x7e,0xfe,0x7e,0x32,0x00,0x00 };
const unsigned char bmp_tiny_drop[] PROGMEM = { 0x10,0x38,0x7c,0xfe,0xfe,0x7c,0x38,0x00 };
const unsigned char bmp_zzz[] PROGMEM = { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x3c,0x00,0x0c,0x00,0x18,0x00,0x30,0x00,0x7e,0x00,0x00,0x3c,0x00,0x0c,0x00,0x18,0x00,0x30,0x00,0x7c,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_anger[] PROGMEM = { 0x00,0x00,0x11,0x10,0x2a,0x90,0x44,0x40,0x80,0x20,0x80,0x20,0x44,0x40,0x2a,0x90,0x11,0x10,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_question[] PROGMEM = { 0x00,0x00,0x03,0xc0,0x07,0xe0,0x0c,0x30,0x0c,0x30,0x00,0x60,0x01,0xc0,0x01,0x80,0x01,0x80,0x00,0x00,0x01,0x80,0x01,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_horns[] PROGMEM = { 0x00,0x00,0x20,0x04,0x30,0x0c,0x38,0x1c,0x1c,0x38,0x1e,0x78,0x0f,0xf0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_crown[] PROGMEM = { 0x00,0x00,0x01,0x80,0x21,0x84,0x33,0xcc,0x3f,0xfc,0x3f,0xfc,0x1f,0xf8,0x1f,0xf8,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_bow[] PROGMEM = { 0x00,0x00,0x18,0x18,0x3c,0x3c,0x3e,0x7c,0x3f,0xfc,0x3e,0x7c,0x3c,0x3c,0x18,0x18,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_butterfly[] PROGMEM = { 0x00,0x00,0x24,0x24,0x72,0x4e,0x79,0x9e,0x7f,0xfe,0x3d,0xbc,0x39,0x9c,0x18,0x18,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
// === КОНЕЦ БЛОКА 2 ===

// =========================================================================
// БЛОК 3 ИЗ 20: НЕБЛОКИРУЮЩИЙ БУЗЕР, РОБО-ЯЗЫК (WALL-E) И 18 ТОЧНЫХ МЕЛОДИЙ
// =========================================================================
bool soundMuted = false;
const float TEMPO_MUL = 1.0f; // Коэффициент темпа: 1.0 = норма, 1.15 = чуть медленнее, 0.9 = быстрее

struct SoundNote {
  uint16_t freq;
  uint16_t dur;
};

#define MAX_SOUND_QUEUE 96
#ifndef PLAY_MEL
  #define COUNT(a) (sizeof(a) / sizeof((a)[0]))
  #define PLAY_MEL(n, d) do { static_assert(sizeof(n) == sizeof(d), "n/d size mismatch"); playMelodyArr(n, d, COUNT(n)); } while(0)
#endif

SoundNote soundQueue[MAX_SOUND_QUEUE];
int sqHead = 0, sqTail = 0;
unsigned long sqNoteEndTime = 0;
bool sqIsPause = false;
uint16_t sqCurrentFreq = 0;
bool sqIsLongMelody = false;

bool isSilentNightTime() {
  struct tm t;
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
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
  sqIsLongMelody = false;
  ledcWriteTone(0, 0);
}

void stopBuzzerTone() {
  clearSoundQueue();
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

  if (!sqIsPause && sqNoteEndTime != 0 && sqCurrentFreq > 0 && sqHead != sqTail && soundQueue[sqHead].freq == sqCurrentFreq) {
    ledcWriteTone(0, 0);
    sqCurrentFreq = 0;
    sqIsPause = true;
    sqNoteEndTime = now + 14;
    return;
  }

  sqIsPause = false;
  if (sqHead == sqTail) {
    sqNoteEndTime = 0;
    sqCurrentFreq = 0;
    sqIsLongMelody = false;
    ledcWriteTone(0, 0);
    return;
  }

  SoundNote n = soundQueue[sqHead];
  sqHead = (sqHead + 1) % MAX_SOUND_QUEUE;
  sqCurrentFreq = n.freq;
  ledcWriteTone(0, n.freq);
  sqNoteEndTime = now + n.dur;
}

void playMelodyArr(const int* freqs, const int* durs, int count, int defaultDur = 110) {
  clearSoundQueue();
  sqIsLongMelody = (count >= 10);
  for (int i = 0; i < count; i++) {
    int rawDur = durs ? durs[i] : defaultDur;
    int scaledDur = (int)round(rawDur * TEMPO_MUL);
    playNote(freqs[i], scaledDur);
  }
}

void playRoboSpeech(int type = 0) {
  if (soundMuted || isSilentNightTime()) return;
  clearSoundQueue();
  int mode = (type == 0) ? random(1, 5) : type;

  if (mode == 1) {
    int base = random(460, 650);
    for (int i = 0; i < 5; i++) playNote(base + i * 125, 22);
  } else if (mode == 2) {
    int f1 = random(800, 1050);
    playNote(f1, 42);
    playNote(0, 18);
    playNote(f1 + random(240, 420), 60);
  } else if (mode == 3) {
    int f = random(680, 920);
    playNote(f, 30);
    playNote(f + 260, 30);
    playNote(f + 130, 30);
    playNote(f + 500, 70);
  } else if (mode == 4) {
    int base = random(950, 1220);
    for (int i = 0; i < 5; i++) playNote(base - i * 110, 26);
  } else if (mode == 5) {
    for (int k = 0; k < 2; k++) {
      for (int i = 0; i < 8; i++) playNote((i % 2 == 0) ? 145 : 195, 24);
      playNote(0, 30);
    }
  }
}

void playPurrSound()     { playRoboSpeech(5); }
void playHappySound()    { playRoboSpeech(3); }
void playHourlyMelody()  { clearSoundQueue(); playNote(659, 170); playNote(523, 170); playNote(587, 170); playNote(392, 320); }
void playTapSound()      { if (sqHead == sqTail) playRoboSpeech(0); }

void playLevelUpMelody() { const int n[] = { 1319, 1568, 2637, 2093, 2349, 3136 }; playMelodyArr(n, nullptr, 6, 85); }
void playSecretMelody()  { const int n[] = { 1568, 1480, 1245, 880, 831, 1319, 1661, 2093 }; playMelodyArr(n, nullptr, 8, 95); }
void playMusicMelody()   { const int n[] = { 523, 659, 784, 1047, 784, 1047 }; playMelodyArr(n, nullptr, 6, 90); }
void playR2D2Sound()     { const int n[] = { 1800, 2400, 1400, 2900, 1600, 2200, 3100 }; playMelodyArr(n, nullptr, 7, 60); }

// 1. Ленинград — «Мобильник» (два прохода вступления: E5 G5 G5 E5 A5 G5 A5 G5 A5 G5 A5 B5)
void playBumerMelody() {
  const int n[] = {
    659, 784, 784, 659, 880, 784, 880, 784, 880, 784, 880, 988, 0,
    659, 784, 784, 659, 880, 784, 880, 784, 880, 784, 880, 988
  };
  const int d[] = {
    150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 420, 120,
    150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 480
  };
  PLAY_MEL(n, d);
}

// 2. Battle City (Танчики NES — стартовая фанфара)
void playBattleCityMelody() {
  const int n[] = { 392, 440, 494, 0, 392, 440, 494, 0, 392, 440, 494, 440, 494, 587, 0, 523, 494, 440, 392 };
  const int d[] = { 130, 130, 260, 70, 130, 130, 260, 70, 130, 130, 130, 130, 130, 280, 60, 130, 130, 130, 420 };
  PLAY_MEL(n, d);
}

// 3. Super Mario Bros
void playMarioMelody() {
  const int n[] = { 659, 659, 0, 659, 0, 523, 659, 0, 784, 0, 392, 0, 523, 0, 392, 0, 330, 0, 440, 494, 466, 440, 392, 659, 784, 880, 698, 784, 0, 659, 523, 587, 494 };
  const int d[] = { 120, 120, 100, 120, 100, 120, 140, 100, 220, 220, 220, 220, 180, 100, 180, 100, 180, 100, 150, 150, 110, 180, 140, 140, 140, 180, 120, 150, 90, 160, 120, 120, 260 };
  PLAY_MEL(n, d);
}

// 4. Pac-Man
void playPacmanMelody() {
  const int n[] = { 494, 988, 740, 622, 988, 740, 622, 0, 523, 1047, 784, 659, 1047, 784, 659, 0, 494, 988, 740, 622, 988, 740, 622, 0, 622, 659, 698, 698, 740, 784, 784, 831, 880, 988 };
  const int d[] = { 115, 115, 115, 115, 85, 145, 220, 60, 115, 115, 115, 115, 85, 145, 220, 60, 115, 115, 115, 115, 85, 145, 220, 60, 85, 85, 125, 85, 85, 125, 85, 85, 125, 280 };
  PLAY_MEL(n, d);
}

// 5. Mortal Kombat
void playMortalKombatMelody() {
  const int n[] = { 440, 440, 523, 440, 587, 440, 659, 587, 523, 523, 659, 523, 784, 523, 659, 523, 392, 392, 494, 392, 523, 392, 587, 523, 349, 349, 440, 349, 523, 494, 440 };
  const int d[] = { 115, 115, 115, 115, 115, 115, 150, 115, 115, 115, 115, 115, 115, 115, 150, 115, 115, 115, 115, 115, 115, 115, 150, 115, 115, 115, 115, 115, 130, 130, 460 };
  PLAY_MEL(n, d);
}

// 6. Doom E1M1 (At Doom's Gate — басовый рифф)
void playDoomMelody() {
  const int n[] = { 165, 165, 330, 165, 165, 294, 165, 165, 262, 165, 165, 233, 165, 165, 247, 262, 165, 165, 330, 165, 165, 294, 165, 165, 262, 165, 165, 233 };
  const int d[] = { 90, 90, 175, 90, 90, 175, 90, 90, 175, 90, 90, 175, 90, 90, 175, 175, 90, 90, 175, 90, 90, 175, 90, 90, 175, 90, 90, 440 };
  PLAY_MEL(n, d);
}

// 7. The Legend of Zelda (Overworld Theme)
void playZeldaMelody() {
  const int n[] = { 466, 349, 466, 466, 523, 587, 622, 698, 0, 698, 698, 740, 831, 932, 0, 932, 932, 831, 740, 831, 740, 698 };
  const int d[] = { 340, 480, 170, 115, 115, 115, 115, 520, 90, 170, 125, 125, 125, 520, 90, 170, 125, 125, 125, 230, 140, 560 };
  PLAY_MEL(n, d);
}

// 8. Nokia Tune (Gran Vals)
void playNokiaTune() {
  const int n[] = { 1319, 1175, 740, 831, 1109, 988, 587, 659, 988, 880, 554, 659, 880 };
  const int d[] = { 125, 125, 250, 250, 125, 125, 250, 250, 125, 125, 250, 250, 560 };
  PLAY_MEL(n, d);
}

// 9. Имперский марш (Star Wars — ровная третья фраза и полный финал)
void playImperialMarch() {
  const int n[] = {
    440, 440, 440, 349, 523, 440, 349, 523, 440, 0,
    659, 659, 659, 698, 523, 415, 349, 523, 440, 0,
    880, 440, 440, 880, 831, 784, 740, 698, 740, 0,
    466, 622, 587, 554, 523, 494, 523, 0,
    349, 415, 349, 440, 523, 440, 523, 659
  };
  const int d[] = {
    270, 270, 270, 195, 85, 270, 195, 85, 420, 100,
    270, 270, 270, 195, 85, 270, 195, 85, 420, 100,
    270, 195, 85, 270, 195, 85, 85, 85, 195, 90,
    135, 270, 195, 85, 85, 85, 220, 90,
    135, 270, 195, 85, 270, 195, 85, 440
  };
  PLAY_MEL(n, d);
}
// 10. Гарри Поттер (Hedwig's Theme)
void playHarryPotter() {
  const int n[] = { 494, 659, 784, 740, 659, 988, 880, 740, 659, 784, 740, 622, 698, 494, 0, 494, 659, 784, 740, 659, 988, 1175, 1109, 1047, 831, 1047, 988, 932, 466, 784, 659 };
  const int d[] = { 170, 260, 100, 170, 340, 170, 480, 480, 260, 100, 170, 340, 170, 500, 110, 170, 260, 100, 170, 340, 170, 340, 170, 340, 170, 260, 100, 170, 340, 170, 540 };
  PLAY_MEL(n, d);
}

// 11. Пираты Карибского моря (He's a Pirate)
void playPiratesMelody() {
  const int n[] = { 440, 523, 587, 587, 587, 659, 698, 698, 698, 784, 659, 659, 587, 523, 523, 587, 0, 440, 523, 587, 587, 587, 659, 698, 698, 698, 784, 659, 659, 587, 523, 587 };
  const int d[] = { 110, 110, 220, 220, 110, 110, 220, 220, 110, 110, 220, 220, 110, 110, 110, 300, 80, 110, 110, 220, 220, 110, 110, 220, 220, 110, 110, 220, 220, 110, 110, 380 };
  PLAY_MEL(n, d);
}

// 12. Миссия невыполнима
void playMissionImpossible() {
  const int n[] = { 784, 0, 784, 0, 932, 1047, 784, 0, 784, 0, 698, 740, 784, 0, 784, 0, 932, 1047, 784, 0, 784, 0, 698, 740, 932, 784, 587, 0, 932, 784, 554, 0, 932, 784, 523, 466, 523 };
  const int d[] = { 165, 45, 165, 45, 145, 145, 165, 45, 165, 45, 145, 145, 165, 45, 165, 45, 145, 145, 165, 45, 165, 45, 145, 145, 115, 115, 350, 65, 115, 115, 350, 65, 115, 115, 330, 125, 350 };
  PLAY_MEL(n, d);
}

// 13. Терминатор (Brad Fiedel)
void playTerminatorMelody() {
  const int n[] = { 392, 440, 466, 440, 349, 262, 0, 392, 440, 466, 440, 349, 587, 0, 392, 440, 466, 440, 349, 262, 0, 466, 440, 349, 392 };
  const int d[] = { 160, 160, 320, 160, 320, 520, 140, 160, 160, 320, 160, 320, 540, 140, 160, 160, 320, 160, 320, 440, 100, 160, 160, 240, 580 };
  PLAY_MEL(n, d);
}

// 14. Axel F (Полицейский из Беверли-Хиллз)
void playAxelFMelody() {
  const int n[] = { 349, 415, 349, 349, 466, 349, 311, 349, 523, 349, 349, 554, 523, 415, 349, 523, 698, 349, 311, 311, 262, 392, 349 };
  const int d[] = { 230, 180, 120, 115, 175, 130, 140, 230, 180, 120, 115, 175, 150, 150, 140, 140, 140, 115, 140, 115, 140, 150, 480 };
  PLAY_MEL(n, d);
}

// 15. Ghostbusters (Охотники за привидениями)
void playGhostbustersMelody() {
  const int n[] = { 494, 494, 622, 494, 554, 440, 0, 494, 494, 494, 494, 440, 554, 494, 0, 494, 494, 622, 494, 554, 440, 0, 494, 494, 494, 494, 440, 554, 494 };
  const int d[] = { 120, 120, 220, 220, 220, 340, 140, 120, 120, 120, 120, 220, 220, 340, 140, 120, 120, 220, 220, 220, 340, 140, 120, 120, 120, 120, 220, 220, 440 };
  PLAY_MEL(n, d);
}

// 16. Розовая пантера (Henry Mancini)
void playPinkPantherMelody() {
  const int n[] = { 311, 330, 0, 370, 392, 0, 311, 330, 0, 370, 392, 0, 523, 494, 0, 330, 392, 0, 494, 466, 0, 440, 392, 330, 294, 330 };
  const int d[] = { 120, 290, 110, 120, 290, 110, 120, 140, 35, 120, 140, 35, 140, 290, 35, 120, 140, 35, 290, 520, 70, 110, 110, 110, 110, 480 };
  PLAY_MEL(n, d);
}

// 17. Happy Birthday
void playHappyBirthday() {
  const int n[] = { 523, 523, 587, 523, 698, 659, 0, 523, 523, 587, 523, 784, 698, 0, 523, 523, 1047, 880, 698, 659, 587, 0, 932, 932, 880, 698, 784, 698 };
  const int d[] = { 160, 110, 280, 280, 280, 480, 80, 160, 110, 280, 280, 280, 480, 80, 160, 110, 280, 280, 280, 280, 440, 80, 160, 110, 280, 280, 280, 540 };
  PLAY_MEL(n, d);
}

// 18. В лесу родилась ёлочка (точная партитура с правильной второй половиной)
void playYolochka() {
  const int n[] = {
    392, 659, 659, 587, 659, 523, 392, 392, 0,
    392, 659, 659, 698, 880, 784, 0,
    784, 587, 587, 698, 698, 659, 587, 523, 0,
    392, 659, 659, 587, 659, 523
  };
  const int d[] = {
    170, 320, 170, 170, 170, 320, 170, 260, 70,
    170, 320, 170, 170, 170, 440, 90,
    170, 320, 170, 170, 170, 170, 170, 320, 70,
    170, 320, 170, 170, 170, 480
  };
  PLAY_MEL(n, d);
}

void playRandomMelody() {
  static int melBag[18], melPos = 99, lastMel = -1;
  if (melPos >= 18) {
    for (int i = 0; i < 18; i++) melBag[i] = i;
    for (int i = 17; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = melBag[i]; melBag[i] = melBag[j]; melBag[j] = tmp;
    }
    if (melBag[0] == lastMel) {
      int tmp = melBag[0]; melBag[0] = melBag[17]; melBag[17] = tmp;
    }
    melPos = 0;
  }
  int r = melBag[melPos++];
  lastMel = r;

  if (r == 0) playBumerMelody();
  else if (r == 1) playBattleCityMelody();
  else if (r == 2) playMarioMelody();
  else if (r == 3) playPacmanMelody();
  else if (r == 4) playMortalKombatMelody();
  else if (r == 5) playDoomMelody();
  else if (r == 6) playZeldaMelody();
  else if (r == 7) playNokiaTune();
  else if (r == 8) playImperialMarch();
  else if (r == 9) playHarryPotter();
  else if (r == 10) playPiratesMelody();
  else if (r == 11) playMissionImpossible();
  else if (r == 12) playTerminatorMelody();
  else if (r == 13) playAxelFMelody();
  else if (r == 14) playGhostbustersMelody();
  else if (r == 15) playPinkPantherMelody();
  else if (r == 16) playHappyBirthday();
  else playYolochka();
}
// === КОНЕЦ БЛОКА 3 ===

// =========================================================================
// БЛОК 4 ИЗ 20: 10 ХАРАКТЕРОВ (100 МОРДОЧЕК) И НАВИГАЦИЯ ПО 20 ЭКРАНАМ
// =========================================================================
/*
 * ПОРЯДОК ЭКРАНОВ (TOTAL_PAGES = 20):
 *  0: Глаза / Эмоции KotoBot      10: Игра «Камень-Ножницы-Бумага»
 *  1: Кавайное существо (морфинг) 11: Кубик D6 (3D)
 *  2: Часы и дата                 12: Монетка (3D)
 *  3: Погода (5 подэкранов)      13: Многогранники D12 / D20
 *  4: Живые открытки (12 сцен)   14: Фазы Луны
 *  5: Тамагочи-Кот KotoBot       15: Солнце и фоточас
 *  6: Курсы валют ЦБ РФ          16: Системный монитор
 *  7: Календарь                  17: Гадание «Руны / Таро»
 *  8: Какой сегодня день         18: Фокус «Двоичный телепат»
 *  9: Шутки и анекдоты от ИИ     19: Фокус «Алхимик чисел»
 */
#define TOTAL_PAGES 20


int currentPage = 0, clockSubPage = 0, weatherSubPage = 0, sunSubPage = 0;
int tapCounter = 0, lastChimeHour = -1;
bool highBrightness = true, lastPinState = false, isLongPressHandled = false;
unsigned long lastTapTime = 0, pressStartTime = 0, lastRandomMood = 0;
const unsigned long LONG_PRESS_TIME = 800, DOUBLE_TAP_DELAY = 380;
const unsigned long AUTO_EYE_SHUFFLE_MS = 9000;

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

// 6. КОТ-ОБЖОРА (160..169)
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

// 7. МУЛЬТЯШКА (170..179)
#define M_TOON_SMILE    170
#define M_TOON_TEETH    171
#define M_TOON_DERP     172
#define M_TOON_CRY      173
#define M_TOON_BULGE    174
#define M_TOON_TIRED    175
#define M_TOON_SMUG     176
#define M_TOON_NOSE     177
#define M_TOON_ZIGZAG   178
#define M_TOON_LAUGH    179

// 8. ПРИШЕЛЕЦ (180..189)
#define A_ALIEN_GREY    180
#define A_ALIEN_3EYE    181
#define A_ALIEN_SATURN  182
#define A_ALIEN_STALK   183
#define A_ALIEN_TRIAD   184
#define A_ALIEN_DUAL    185
#define A_ALIEN_BEAM    186
#define A_ALIEN_UFO     187
#define A_ALIEN_PULSAR  188
#define A_ALIEN_WHISPER 189

// 9. АНИМЕ (190..199)
#define N_ANIME_SHOUJO  190
#define N_ANIME_TSUN    191
#define N_ANIME_SPARKLE 192
#define N_ANIME_NEKO_W  193
#define N_ANIME_DREAM   194
#define N_ANIME_FIRE    195
#define N_ANIME_GLASSES 196
#define N_ANIME_SPEED   197
#define N_ANIME_SHOCK   198
#define N_ANIME_FANG    199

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
#define CHAR_CARTOON  7
#define CHAR_ALIEN    8
#define CHAR_ANIME    9
#define TOTAL_CHARS   10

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
  { K_CAT_CLASSIC, K_CAT_PURR, K_CAT_BEG_FISH, K_CAT_ANGRY_HIS, K_CAT_SLEEP_CUR, K_CAT_WINK_3, K_CAT_HEART_EYE, K_CAT_SPOOKED, K_CAT_YARN_BALL, K_CAT_KING },
  { M_TOON_SMILE, M_TOON_TEETH, M_TOON_DERP, M_TOON_CRY, M_TOON_BULGE, M_TOON_TIRED, M_TOON_SMUG, M_TOON_NOSE, M_TOON_ZIGZAG, M_TOON_LAUGH },
  { A_ALIEN_GREY, A_ALIEN_3EYE, A_ALIEN_SATURN, A_ALIEN_STALK, A_ALIEN_TRIAD, A_ALIEN_DUAL, A_ALIEN_BEAM, A_ALIEN_UFO, A_ALIEN_PULSAR, A_ALIEN_WHISPER },
  { N_ANIME_SHOUJO, N_ANIME_TSUN, N_ANIME_SPARKLE, N_ANIME_NEKO_W, N_ANIME_DREAM, N_ANIME_FIRE, N_ANIME_GLASSES, N_ANIME_SPEED, N_ANIME_SHOCK, N_ANIME_FANG }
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
// === КОНЕЦ БЛОКА 4 ===

// =========================================================================
// БЛОК 5 ИЗ 20: ФИЗИКА ГЛАЗ И НАСТРОЙКИ В NVS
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

bool getFastLocalTime(struct tm* info) {
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
  localtime_r(&now, info);
  return true;
}

#define CONFIG_AP_SSID "KotoBot-Setup"
#define CONFIG_AP_PASS "12345678"
Preferences prefs;
bool inConfigMode = false;

String city = "Magnitogorsk", wifiSsid = "", wifiPass = "", tzString = "YEKT-5";
String aiApiKey = "";
int aiProvider = 0;
float cityLat = 53.41, cityLon = 58.98;
String cachedCoordsCity = "";
float temperature = 0.0, feelsLike = 0.0;
int humidity = 0;
int pressureMmHg = 750;
float windSpeedMs = 0.0;
int windDirDeg = 0;
String weatherMain = "Clear", weatherDesc = "Ясно";

int airAqi = 0;
float airPm25 = 0.0;
float uvIndexMax = 0.0;
float geomagKp = 0.0;

struct ForecastDay { String dayName; int temp; String iconType; };
ForecastDay fcast[3];
const char* ntpServer1 = "ntp1.vniiftri.ru";
const char* ntpServer2 = "ntp.msk-ix.ru";
const char* ntpServer3 = "ru.pool.ntp.org";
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
  prefs.begin("kotobot", true);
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
  prefs.begin("kotobot", false);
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
  prefs.begin("kotobot", false);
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
  bool ok = false;
  if (http.begin(client, checkUrl)) {
    int code = http.GET();
    http.end();
    if (code == 204) ok = true;
  }
  client.stop();
  return ok;
}
// === КОНЕЦ БЛОКА 5 ===

// =========================================================================
// БЛОК 6 ИЗ 20: ПОРТАЛ НАСТРОЙКИ WI-FI И ЭКРАН IP (128x64)
// =========================================================================
#define TX_POWER_AP  WIFI_POWER_8_5dBm  // Безопасная мощность для своей точки доступа
#define TX_POWER_STA WIFI_POWER_11dBm   // Усиленная мощность для работы с роутером

unsigned long configPortalStartTime = 0;
const unsigned long CONFIG_PORTAL_TIMEOUT_MS = 90000UL; // 1.5 минуты (90 секунд)

void drawConfigPortalScreen(int secLeft) {
  display.clearDisplay();
  display.fillRect(0, 0, 128, 12, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(18, 10);
  u8g2_for_adafruit_gfx.print("НАСТРОЙКА WI-FI");

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(2, 23); u8g2_for_adafruit_gfx.print("WiFi: KotoBot-Setup");
  u8g2_for_adafruit_gfx.setCursor(2, 34); u8g2_for_adafruit_gfx.print("Пароль: 12345678");
  u8g2_for_adafruit_gfx.setCursor(2, 45); u8g2_for_adafruit_gfx.print("IP: 192.168.4.1");

  display.drawFastHLine(2, 49, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(2, 61);
  if (WiFi.softAPgetStationNum() > 0) {
    u8g2_for_adafruit_gfx.print("Телефон подключен...");
  } else {
    u8g2_for_adafruit_gfx.print("Офлайн: " + String(secLeft) + "с (Тап-сейчас)");
  }
  pushFrame();
}

void handleConfigRoot() {
  String html = F("<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
                  "<title>KotoBot Wi-Fi Setup</title><style>body{font-family:sans-serif;max-width:420px;margin:20px auto;padding:20px;background:#0c1929;color:#e8f4fc;}"
                  "input,select{width:100%;padding:11px;margin:6px 0 12px;border:1px solid #2d4a6f;border-radius:8px;box-sizing:border-box;background:#1a2d47;color:#e8f4fc;font-size:15px;}"
                  "button{width:100%;padding:13px;background:#0284c7;color:#fff;border:none;border-radius:8px;font-size:16px;font-weight:bold;margin-top:8px;cursor:pointer;}"
                  ".off{background:#475569;margin-top:14px;}</style></head><body>"
                  "<h2>Настройка Wi-Fi KotoBot</h2><form action='/save' method='POST'>"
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
  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(TX_POWER_STA);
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
  WiFi.disconnect(false);
  delay(100);
  WiFi.mode(WIFI_AP);
  WiFi.setTxPower(TX_POWER_AP);
  WiFi.softAP(CONFIG_AP_SSID, CONFIG_AP_PASS);
  WiFi.setTxPower(TX_POWER_AP);

  server.on("/", handleConfigRoot);
  server.on("/save", HTTP_POST, handleConfigSave);
  server.on("/offline", HTTP_POST, handleConfigOffline);
  server.onNotFound(handleConfigRoot);
  server.begin();

  configPortalStartTime = millis();
  drawConfigPortalScreen(CONFIG_PORTAL_TIMEOUT_MS / 1000);
}

bool smartConnectWiFi(bool silentBackground) {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  WiFi.setTxPower(TX_POWER_STA);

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
    WiFi.setTxPower(TX_POWER_STA);

    unsigned long st = millis();
    unsigned long waitLimit = silentBackground ? 9000UL : 12000UL;
    while (WiFi.status() != WL_CONNECTED && millis() - st < waitLimit) delay(150);
    if (WiFi.status() == WL_CONNECTED) {
      WiFi.setTxPower(TX_POWER_STA);
      return true;
    }
    WiFi.disconnect(false);
    delay(100);
  }

  if (silentBackground) {
    isOfflineMode = true;
    return false;
  }

  display.clearDisplay();
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(22, 36);
  u8g2_for_adafruit_gfx.print("Поиск сетей...");
  pushFrame();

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
      WiFi.setTxPower(TX_POWER_STA);
      unsigned long st = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - st < 7000) delay(200);

      if (WiFi.status() == WL_CONNECTED && hasRealInternetAccess()) {
        WiFi.setTxPower(TX_POWER_STA);
        return true;
      }
      WiFi.disconnect(false);
      delay(150);
    }
  }

  startConfigPortal(max(0, n));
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
  u8g2_for_adafruit_gfx.print(proto + "kotobot.local");

  u8g2_for_adafruit_gfx.setCursor(4, 58);
  u8g2_for_adafruit_gfx.print("WiFi: " + WiFi.SSID().substring(0, 15));

  pushFrame();
  playHappySound();
  delay(3500);
}
// === КОНЕЦ БЛОКА 6 ===


// =========================================================================
// БЛОК 7 ИЗ 20: ПОГОДА, ВОЗДУХ, МАГНИТНЫЕ БУРИ И КУРСЫ ЦБ РФ (ПО ЗАПРОСУ)
// =========================================================================
String gigaAccessToken = "";
unsigned long gigaTokenExpires = 0;

float rateUsdRub = 0.0;
float rateEurRub = 0.0;
float rateCnyRub = 0.0;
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

String fastHttpsGet(const String& url, int timeoutMs = 4500) {
  if (ESP.getMaxAllocHeap() < 22000) return "";
  stopBuzzerTone();
  WiFiClientSecure client;
  
  client.setInsecure();
  client.setTimeout(timeoutMs / 1000);
  client.setHandshakeTimeout(5);
  HTTPClient http;
  http.setReuse(false);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(timeoutMs);
  String payload = "";
  if (http.begin(client, url)) {
    http.addHeader("User-Agent", "KotoBotESP32/8.4");
    http.addHeader("Accept", "application/json");
    if (http.GET() == 200) payload = http.getString();
    http.end();
  }
  client.stop();
  yield();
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
  String geoJson = fastHttpsGet(geoUrl, 4500);
  if (geoJson.length() < 30) return false;
  float lat = extractJsonFloat(geoJson, "\"latitude\"");
  float lon = extractJsonFloat(geoJson, "\"longitude\"");
  if (lat == 0.0 && lon == 0.0) return false;

  cityLat = lat;
  cityLon = lon;
  cachedCoordsCity = city;
  prefs.begin("kotobot", false);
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
  String aqPayload = fastHttpsGet(aqUrl, 4500);
  if (aqPayload.length() > 30) {
    int aqiVal = (int)round(extractJsonFloat(aqPayload, "\"european_aqi\""));
    float pmVal = extractJsonFloat(aqPayload, "\"pm2_5\"");
    float uvVal = extractJsonFloat(aqPayload, "\"uv_index\"");
    if (aqiVal > 0) airAqi = aqiVal;
    airPm25 = pmVal;
    uvIndexMax = uvVal;
  }

  String kpUrl = proto + "services" + dot + "swpc" + dot + "noaa" + dot + "gov/products/noaa-planetary-k-index.json";
  String kpPayload = fastHttpsGet(kpUrl, 4500);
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
}

void getWeatherAndForecast() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) return;
  updateCityCoordinates();

  String dot = ".", proto = "https"; proto += "://";
  String url = proto + "api" + dot + "open-meteo" + dot + "com/v1/forecast?latitude=" + String(cityLat, 2) +
               "&longitude=" + String(cityLon, 2) +
               "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,pressure_msl,wind_speed_10m,wind_direction_10m" +
               "&daily=weather_code,temperature_2m_max&wind_speed_unit=ms&timezone=auto&forecast_days=3";
  String payload = fastHttpsGet(url, 4500);
  if (payload.length() >= 50) {
    int curIdx = payload.indexOf("\"current\":");
    if (curIdx > 0) {
      String curPart = payload.substring(curIdx);
      temperature  = extractJsonFloat(curPart, "\"temperature_2m\"");
      feelsLike    = extractJsonFloat(curPart, "\"apparent_temperature\"");
      humidity     = (int)round(extractJsonFloat(curPart, "\"relative_humidity_2m\""));
      int wCode    = (int)round(extractJsonFloat(curPart, "\"weather_code\""));
      float pHpa   = extractJsonFloat(curPart, "\"pressure_msl\"");
      if (pHpa > 500.0f) pressureMmHg = (int)round(pHpa * 0.750062f);
      windSpeedMs  = extractJsonFloat(curPart, "\"wind_speed_10m\"");
      windDirDeg   = (int)round(extractJsonFloat(curPart, "\"wind_direction_10m\""));
      decodeWmoCode(wCode, weatherMain, weatherDesc);
    }

    int dIdx = payload.indexOf("\"daily\":");
    if (dIdx > 0) {
      String dPart = payload.substring(dIdx);
      struct tm t; getFastLocalTime(&t);
      const char* days[] = { "Вс", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб" };
      int cPos = dPart.indexOf("\"weather_code\":[");
      int tPos = dPart.indexOf("\"temperature_2m_max\":[");
      if (cPos > 0 && tPos > 0) {
        cPos += 16; tPos += 22;
        for (int i = 0; i < 3; i++) {
          int cEnd = dPart.indexOf((i < 2) ? ',' : ']', cPos);
          int tEnd = dPart.indexOf((i < 2) ? ',' : ']', tPos);
          if (cEnd > cPos && tEnd > tPos) {
            int dCode = dPart.substring(cPos, cEnd).toInt();
            fcast[i].temp = (int)round(dPart.substring(tPos, tEnd).toFloat());
            String dDesc; decodeWmoCode(dCode, fcast[i].iconType, dDesc);
            fcast[i].dayName = days[(t.tm_wday + i) % 7];
            cPos = cEnd + 1; tPos = tEnd + 1;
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
  String cbrPayload = fastHttpsGet(proto + "www" + dot + "cbr-xml-daily" + dot + "ru/latest" + dot + "js", 4500);
  if (cbrPayload.length() > 20) {
    float invUsd = extractJsonFloat(cbrPayload, "\"USD\"");
    float invEur = extractJsonFloat(cbrPayload, "\"EUR\"");
    float invCny = extractJsonFloat(cbrPayload, "\"CNY\"");
    if (invUsd > 0.0001) rateUsdRub = 1.0 / invUsd;
    if (invEur > 0.0001) rateEurRub = 1.0 / invEur;
    if (invCny > 0.0001) rateCnyRub = 1.0 / invCny;
  }
  ratesLoadedOnce = true;
}
// === КОНЕЦ БЛОКА 7 ===

// =========================================================================
// БЛОК 8А ИЗ 20: ЗАПРОСЫ К ИИ И ТЕМЫ АНЕКДОТОВ
// =========================================================================
String recentAiJokes[3] = { "", "", "" };
int recentAiJokeIdx = 0;

String parseApiErrorMessage(const String& payload, int httpCode) {
  JSONVar errObj = JSON.parse(payload);
  String resErr = "";
  if (JSON.typeof(errObj) != "undefined") {
    if (JSON.typeof(errObj["error"]) == "object" && JSON.typeof(errObj["error"]["message"]) == "string") {
      String msg = (const char*)errObj["error"]["message"];
      if (msg.length() > 90) msg = msg.substring(0, 90) + "...";
      resErr = "HTTP " + String(httpCode) + ": " + msg;
    } else if (JSON.typeof(errObj["message"]) == "string") {
      String msg = (const char*)errObj["message"];
      if (msg.length() > 90) msg = msg.substring(0, 90) + "...";
      resErr = "HTTP " + String(httpCode) + ": " + msg;
    }
  }
  errObj = undefined;
  if (!resErr.isEmpty()) return resErr;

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
  if (ESP.getMaxAllocHeap() < 22000) { lastAiError = "Мало RAM для TLS"; return false; }

  stopBuzzerTone();
  WiFiClientSecure client;
  
  client.setInsecure();
  client.setTimeout(8);
  client.setHandshakeTimeout(8);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(8000);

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
    yield();

    if (code == 200) {
      JSONVar resp = JSON.parse(payload);
      bool ok = false;
      if (JSON.typeof(resp["access_token"]) == "string") {
        gigaAccessToken = (const char*)resp["access_token"];
        gigaTokenExpires = millis() + 25UL * 60UL * 1000UL;
        lastAiError = "";
        ok = true;
      } else {
        lastAiError = "GigaChat: нет токена";
      }
      resp = undefined;
      return ok;
    } else {
      lastAiError = (code < 0) ? ("GigaChat таймаут (" + String(code) + ")") : parseApiErrorMessage(payload, code);
      return false;
    }
  }
  lastAiError = "Ошибка HTTPS GigaChat";
  return false;
}

String askAiAssistant(String prompt, int timeoutMs, bool bypassCooldown = false, int maxTokens = 320) {
  (void)maxTokens;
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

  stopBuzzerTone();
  int safeTimeout = constrain(timeoutMs, 15000, 18000);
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
  client.setHandshakeTimeout(8);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(safeTimeout);

  if (http.begin(client, apiHost, 443, apiPath, true)) {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Accept", "application/json");
    http.addHeader("User-Agent", "KotoBotESP32/8.4");
    http.addHeader("Connection", "close");
    http.addHeader("Authorization", authHeader);

    JSONVar body;
    body["model"] = apiModel;
    body["messages"][0]["role"] = "user";
    body["messages"][0]["content"] = prompt;
    body["temperature"] = 0.88;
    body["max_tokens"] = 512;
    if (aiProvider == 0) {
      body["thinking"]["type"] = "disabled";
    }
    String reqStr = JSON.stringify(body);
    body = undefined;

    int code = http.POST(reqStr);
    reqStr = "";
    String payload = http.getString();
    http.end();
    client.stop();
    yield();

    if (code == 200) {
      JSONVar resp = JSON.parse(payload);
      payload = "";
      String result = "";
      if (JSON.typeof(resp["choices"]) == "array" && resp["choices"].length() > 0) {
        if (JSON.typeof(resp["choices"][0]["message"]["content"]) == "string") {
          result = (const char*)resp["choices"][0]["message"]["content"];
        }
        result.trim();
        if (result.isEmpty() && JSON.typeof(resp["choices"][0]["message"]["reasoning_content"]) == "string") {
          result = (const char*)resp["choices"][0]["message"]["reasoning_content"];
        }
      } else {
        lastAiError = "Ошибка JSON ответа";
      }
      resp = undefined;

      if (!result.isEmpty()) {
        int tStart = result.indexOf("<think>");
        int tEnd = result.indexOf("</think>");
        if (tStart >= 0 && tEnd > tStart) {
          result.remove(tStart, (tEnd + 8) - tStart);
        }
        result.replace("\n", " ");
        result.replace("\r", " ");
        result.replace("\"", "");
        result.replace("*", "");
        result.replace("#", "");
        result.replace("_", " ");
        while (result.indexOf("  ") >= 0) result.replace("  ", " ");
        result.trim();
        if (result.length() > 360) result = result.substring(0, 357) + "...";
        if (result.isEmpty()) { lastAiError = "Пустой ответ ИИ"; return ""; }
        lastAiError = "";
        return result;
      } else if (lastAiError.isEmpty()) {
        lastAiError = "Пустой ответ ИИ";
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

#define TOTAL_JOKE_TOPICS 24
const char* const jokeTopicsList[TOTAL_JOKE_TOPICS] PROGMEM = {
  "IT, программистов и баги в коде",
  "офисные будни, работу и понедельники",
  "котов, собак и домашних питомцев",
  "бытовую технику и умный дом",
  "путешествия, отпуск и чемоданы",
  "науку, учёных и изобретения",
  "учёбу, студентов и экзамены",
  "кулинарию, диету и утренний кофе",
  "автомобилистов, пробки и навигатор",
  "спорт, фитнес и утреннюю пробежку",
  "погоду, синоптиков и прогноз дождя",
  "логику, смекалку и житейские ситуации",
  "технику, гаджеты и севшую батарейку",
  "ремонт, соседей и выходные",
  "сон, будильник и ранний подъём",
  "космос, инопланетян и будущее",
  "магазины, скидки и спонтанные покупки",
  "рыбалку, природу и походы с палаткой",
  "кино, сериалы и спойлеры",
  "чаты, мессенджеры и голосовые сообщения",
  "дачу, огород и шашлыки",
  "почту, посылки и курьеров",
  "музыку, караоке и танцы",
  "музеи, историю и древние загадки"
};

int topicBag[TOTAL_JOKE_TOPICS], topicBagPos = 99, lastJokeTopic = -1;
int getNextUniqueJokeTopic() {
  if (topicBagPos >= TOTAL_JOKE_TOPICS) {
    for (int i = 0; i < TOTAL_JOKE_TOPICS; i++) topicBag[i] = i;
    for (int i = TOTAL_JOKE_TOPICS - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = topicBag[i]; topicBag[i] = topicBag[j]; topicBag[j] = tmp;
    }
    if (topicBag[0] == lastJokeTopic) {
      int tmp = topicBag[0]; topicBag[0] = topicBag[TOTAL_JOKE_TOPICS - 1]; topicBag[TOTAL_JOKE_TOPICS - 1] = tmp;
    }
    topicBagPos = 0;
  }
  lastJokeTopic = topicBag[topicBagPos++];
  return lastJokeTopic;
}
// === КОНЕЦ БЛОКА 8А ===

// =========================================================================
// БЛОК 8Б ИЗ 20: ОФЛАЙН-АНЕКДОТЫ И ФУНКЦИЯ fetchAiJoke()
// =========================================================================
#define TOTAL_OFFLINE_JOKES 40

const char* const offlineThoughtsList[TOTAL_OFFLINE_JOKES] PROGMEM = {
  "Нейросеть научилась писать код, но пока не умеет делать вид, что так и было задумано.",
  "Робот-пылесос — единственный член семьи, который искренне радуется крошкам на полу.",
  "Голосовые сообщения длиной в три минуты придумали люди, которые в детстве не наигрались в рацию.",
  "Если долго смотреть на индикатор загрузки, он начинает стесняться и останавливается на 99 процентах.",
  "Умные часы напомнили мне размяться ровно в тот момент, когда я наконец-то удобно лёг на диван.",
  "Самый надёжный пароль — тот, который ты сам не можешь вспомнить через пять минут после создания.",
  "Режим «ещё пять минуточек» на будильнике работает в другом часовом поясе, где проходит сразу час.",
  "Кот смотрит на пустую миску с таким укором, будто я лично отменил все поставки корма в стране.",
  "Главное правило ремонта: после сборки шкафа обязательно должны остаться три загадочных винтика.",
  "Облачное хранилище — это просто чужой компьютер, который тоже может внезапно уйти на обед.",
  "Когда навигатор говорит «маршрут перестроен», в его голосе слышится лёгкое разочарование в людях.",
  "Выходные пролетают со скоростью света, зато понедельник тянется как инструкция к холодильнику.",
  "Лучший способ найти потерянную вещь — купить точно такую же новую.",
  "Батарейка в пульте от телевизора садится исключительно в тот вечер, когда ты уже укрылся пледом.",
  "Антивирус спросил, доверяю ли я этой программе. Честно говоря, я и себе по утрам не всегда доверяю.",
  "Чай остывает ровно до комнатной температуры в ту секунду, когда ты вспоминаешь, что его заварил.",
  "Если на коробке написано «открывать здесь», значит, открывать придётся с другой стороны и ножницами.",
  "В каждом из нас живёт внутренний голос, который перед сном вспоминает неловкую фразу пятилетней давности.",
  "Кот не портит мебель — он проводит авторский редизайн дивана в стиле лофт.",
  "Список покупок нужен для того, чтобы забыть его дома и купить всё, кроме нужного.",
  "Самая тихая музыка в мире играет в наушниках, когда они запутались в кармане в морской узел.",
  "Тёмная тема в телефоне экономит заряд батареи и скрывает, насколько поздно ты снова лёг спать.",
  "Фитнес-трекер считает, что я пробежал марафон, пока я просто пытался отбить комара.",
  "Опытный программист не ищет ошибку в коде — он убеждает заказчика, что это редкая фича.",
  "Холодильник ночью светит ярче, чем все уличные фонари в городе.",
  "Если инструкция начинается со слов «всё предельно просто», готовься потратить на это весь вечер.",
  "Слово «сейчас» у кота означает промежуток времени от трёх секунд до следующей среды.",
  "Микроволновка греет тарелку до температуры солнца, оставляя суп внутри приятно прохладным.",
  "Умная колонка сказала «извините, я вас не поняла» — впервые почувствовал полное взаимопонимание с техникой.",
  "Пятница — это день, когда рабочие задачи плавно превращаются в задачи на понедельник.",
  "Сон — отличная штука, жаль только, что он всегда заканчивается за пять минут до будильника.",
  "Доставка обещала приехать с девяти до шести — идеальный повод весь день бояться отойти в душ.",
  "Кот спит в самой неудобной позе, чтобы доказать законам физики, кто в доме хозяин.",
  "Кнопка «Отмена» в старых программах работает как кнопка «Задуматься ещё на десять минут».",
  "Кофе не решает проблем, но после второй чашки они хотя бы перестают так громко раздражать.",
  "Любой пакет с пакетами на кухне рано или поздно обретает собственный разум.",
  "Самый быстрый интернет бывает за секунду до того, как ты случайно нажал не на ту ссылку.",
  "Погода за окном всегда идеальна для прогулок именно в те дни, когда ты работаешь до позднего вечера.",
  "Если ты нашёл розетку в аэропорту, значит, вокруг неё уже сидят четыре человека с ноутбуками.",
  "Хороший настольный робот всегда поддержит беседу, даже если собеседник просто нажал на кнопку!"
};

String getOfflineThoughtByIdx(int idx) {
  if (idx < 0 || idx >= TOTAL_OFFLINE_JOKES) idx = 0;
  return String(FPSTR(offlineThoughtsList[idx]));
}

int thoughtBag[TOTAL_OFFLINE_JOKES];
int thoughtBagPos = 99;
int lastShownThought = -1;
int offlineJokesShownSinceSave = 0;

int getNextUniqueThoughtIdx() {
  if (thoughtBagPos >= TOTAL_OFFLINE_JOKES) {
    prefs.begin("kotobot", true);
    int savedLast = prefs.getInt("last_joke", -1);
    prefs.end();
    if (lastShownThought < 0 && savedLast >= 0 && savedLast < TOTAL_OFFLINE_JOKES) {
      lastShownThought = savedLast;
    }

    for (int i = 0; i < TOTAL_OFFLINE_JOKES; i++) thoughtBag[i] = i;
    for (int i = TOTAL_OFFLINE_JOKES - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = thoughtBag[i]; thoughtBag[i] = thoughtBag[j]; thoughtBag[j] = tmp;
    }
    if (thoughtBag[0] == lastShownThought) {
      int tmp = thoughtBag[0];
      thoughtBag[0] = thoughtBag[TOTAL_OFFLINE_JOKES - 1];
      thoughtBag[TOTAL_OFFLINE_JOKES - 1] = tmp;
    }
    thoughtBagPos = 0;
  }

  lastShownThought = thoughtBag[thoughtBagPos++];
  offlineJokesShownSinceSave++;

  if (offlineJokesShownSinceSave >= 5) {
    offlineJokesShownSinceSave = 0;
    prefs.begin("kotobot", false);
    prefs.putInt("last_joke", lastShownThought);
    prefs.end();
  }
  return lastShownThought;
}

void fetchAiJoke() {
  stopBuzzerTone();
  lastAiError = "";
  if (currentPage == 9) {
    aiThought = "Подбираю свежий анекдот...";
    display.clearDisplay();
    drawAiJokePage();
    pushFrame();
  }
  int tIdx = getNextUniqueJokeTopic();
  String topicStr = String(FPSTR(jokeTopicsList[tIdx]));

  String avoidBlock = "";
  for (int i = 0; i < 3; i++) {
    if (!recentAiJokes[i].isEmpty()) {
      String snippet = recentAiJokes[i].substring(0, min((int)recentAiJokes[i].length(), 45));
      avoidBlock += " [" + snippet + "]";
    }
  }

  String prompt = "Расскажи один остроумный, свежий короткий анекдот или шутку на тему: " + topicStr +
                  ". Обычный жизненный юмор без детского сюсюканья, строго без мата, пошлости и грубости. 1-2 коротких предложения, без смайлов и вступлений.";
  if (!avoidBlock.isEmpty()) {
    prompt += " Не повторяй сюжеты и слова из прошлых шуток:" + avoidBlock;
  }

  String reply = askAiAssistant(prompt, 25000, true, 240);
  stopBuzzerTone();
  bool hasCyr = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);
  if (hasCyr && reply.length() >= 10) {
    aiThought = reply;
    recentAiJokes[recentAiJokeIdx] = reply;
    recentAiJokeIdx = (recentAiJokeIdx + 1) % 3;
  } else {
    aiThought = getOfflineThoughtByIdx(getNextUniqueThoughtIdx());
  }
  aiResponseShownAt = millis();
  if (currentPage == 9) playHappySound();
}
// === КОНЕЦ БЛОКА 8Б ===


// =========================================================================
// БЛОК 9 ИЗ 20: ТАМАГОЧИ-КОТ KOTOBOT (ЭКРАН 4 — МОРДОЧКА И МИНИ-ШКАЛЫ)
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
  prefs.begin("kotobot", true);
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

  prefs.begin("kotobot", false);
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

void drawTamagotchiCatPage() {
  unsigned long now = millis();
  int level = 1 + (catXp / 100);

  // Шапка
  display.fillRect(0, 0, 128, 12, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(4, 10);
  if (now < catLevelUpUntil) {
    u8g2_for_adafruit_gfx.print("НОВЫЙ УРОВЕНЬ! LVL "); u8g2_for_adafruit_gfx.print(level);
  } else {
    u8g2_for_adafruit_gfx.print("КОТ KOTOBOT • LVL "); u8g2_for_adafruit_gfx.print(level);
  }

  // Полоска опыта XP под шапкой
  int xpProg = map(catXp % 100, 0, 100, 0, 128);
  display.drawFastHLine(0, 13, xpProg, C_WHITE);

  // КРУПНАЯ АНИМИРОВАННАЯ МОРДОЧКА КОТА (центр X = 42, Y = 34)
  int cx = 42, cy = 34;
  int bobY = (!catSleeping && !isSilentNightTime()) ? (int)(sin(now / 450.0f) * 1.5f) : 0;
  cy += bobY;

  bool isHungry = (catFood < 35);
  bool isSad    = (catMood < 35);
  bool isSleepy = (catSleeping || catEnergy < 30 || isSilentNightTime());

  // Ушки
  if (isSad || isSleepy) {
    display.drawTriangle(cx - 26, cy - 11, cx - 18, cy - 18, cx - 9, cy - 13, C_WHITE);
    display.drawTriangle(cx + 26, cy - 11, cx + 18, cy - 18, cx + 9, cy - 13, C_WHITE);
  } else {
    display.fillTriangle(cx - 24, cy - 10, cx - 17, cy - 21, cx - 8, cy - 13, C_WHITE);
    display.fillTriangle(cx + 24, cy - 10, cx + 17, cy - 21, cx + 8, cy - 13, C_WHITE);
  }

  // Контур головы
  display.drawRoundRect(cx - 24, cy - 13, 48, 28, 11, C_WHITE);

  // Усы по бокам
  display.drawLine(cx - 32, cy - 2, cx - 22, cy, C_WHITE);
  display.drawLine(cx - 32, cy + 4, cx - 22, cy + 3, C_WHITE);
  display.drawLine(cx + 32, cy - 2, cx + 22, cy, C_WHITE);
  display.drawLine(cx + 32, cy + 4, cx + 22, cy + 3, C_WHITE);

  // Глаза кота
  if (now < catFeedAnimUntil || now < catPlayAnimUntil) {
    for (int s = -1; s <= 1; s += 2) {
      int ex = cx + s * 11;
      display.drawLine(ex - 5, cy - 1, ex, cy - 6, C_WHITE);
      display.drawLine(ex, cy - 6, ex + 5, cy - 1, C_WHITE);
      display.drawLine(ex - 5, cy, ex, cy - 5, C_WHITE);
      display.drawLine(ex, cy - 5, ex + 5, cy, C_WHITE);
    }
  } else if (isSleepy) {
    display.drawFastHLine(cx - 16, cy - 3, 10, C_WHITE);
    display.drawFastHLine(cx + 6, cy - 3, 10, C_WHITE);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(cx + 25, cy - 10 - ((now / 400) % 4));
    u8g2_for_adafruit_gfx.print("zZ");
  } else if (isHungry || isSad) {
    display.drawCircle(cx - 11, cy - 3, 5, C_WHITE);
    display.fillCircle(cx - 10, cy - 4, 2, C_WHITE);
    display.drawCircle(cx + 11, cy - 3, 5, C_WHITE);
    display.fillCircle(cx + 10, cy - 4, 2, C_WHITE);
  } else {
    bool blink = ((now % 3800) < 130);
    if (blink) {
      display.drawFastHLine(cx - 16, cy - 3, 10, C_WHITE);
      display.drawFastHLine(cx + 6, cy - 3, 10, C_WHITE);
    } else {
      int lookX = (int)(sin(now / 900.0f) * 2.0f);
      display.fillCircle(cx - 11, cy - 3, 5, C_WHITE);
      display.fillRoundRect(cx - 12 + lookX, cy - 6, 3, 6, 1, C_BG);
      display.fillCircle(cx + 11, cy - 3, 5, C_WHITE);
      display.fillRoundRect(cx + 10 + lookX, cy - 6, 3, 6, 1, C_BG);
    }
  }

  // Носик и ротик
  display.fillTriangle(cx - 2, cy + 3, cx + 2, cy + 3, cx, cy + 6, C_WHITE);
  if (now < catFeedAnimUntil) {
    display.drawLine(cx, cy + 6, cx - 4, cy + 9, C_WHITE);
    display.drawLine(cx, cy + 6, cx + 4, cy + 9, C_WHITE);
    display.fillCircle(cx + 3, cy + 10, 2, C_WHITE);
    int fx = cx + 26 - ((now / 70) % 10);
    display.drawBitmap(fx, cy + 2, bmp_tiny_fish, 8, 8, C_WHITE);
  } else if (now < catPlayAnimUntil) {
    display.drawLine(cx, cy + 6, cx - 5, cy + 9, C_WHITE);
    display.drawLine(cx, cy + 6, cx + 5, cy + 9, C_WHITE);
    int by = cy + 6 - abs((int)(sin(now / 150.0f) * 8.0f));
    display.drawCircle(cx + 30, by, 4, C_WHITE);
    display.drawLine(cx + 27, by - 1, cx + 33, by + 2, C_WHITE);
  } else if (isHungry || isSad) {
    display.drawLine(cx - 4, cy + 10, cx, cy + 7, C_WHITE);
    display.drawLine(cx, cy + 7, cx + 4, cy + 10, C_WHITE);
  } else {
    display.drawLine(cx, cy + 6, cx - 4, cy + 9, C_WHITE);
    display.drawLine(cx - 4, cy + 9, cx - 7, cy + 7, C_WHITE);
    display.drawLine(cx, cy + 6, cx + 4, cy + 9, C_WHITE);
    display.drawLine(cx + 4, cy + 9, cx + 7, cy + 7, C_WHITE);
  }

  // КОМПАКТНЫЕ ШКАЛЫ СПРАВА (X = 86..126)
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(86, 23); u8g2_for_adafruit_gfx.print("Е");
  display.drawRect(94, 16, 32, 7, C_WHITE);
  display.fillRect(96, 18, map(catFood, 0, 100, 0, 28), 3, C_WHITE);

  u8g2_for_adafruit_gfx.setCursor(86, 35); u8g2_for_adafruit_gfx.print("И");
  display.drawRect(94, 28, 32, 7, C_WHITE);
  display.fillRect(96, 30, map(catMood, 0, 100, 0, 28), 3, C_WHITE);

  u8g2_for_adafruit_gfx.setCursor(86, 47); u8g2_for_adafruit_gfx.print("С");
  display.drawRect(94, 40, 32, 7, C_WHITE);
  display.fillRect(96, 42, map(catEnergy, 0, 100, 0, 28), 3, C_WHITE);

  // Нижняя строка состояния / подсказки
  display.drawFastHLine(2, 52, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(2, 62);
  if (now < catMsgUntil) u8g2_for_adafruit_gfx.print(catStatusMsg);
  else if (isHungry)     u8g2_for_adafruit_gfx.print("Проголодался! (1 тап)");
  else if (isSad)        u8g2_for_adafruit_gfx.print("Скучно! (2 тапа: игра)");
  else                   u8g2_for_adafruit_gfx.print("1:Еда  2:Игра  3:Сон");
}
// === КОНЕЦ БЛОКА 9 ===
// =========================================================================
// БЛОК 10 ИЗ 20: ФИЗИКА КРУПНЫХ ГЛАЗ И ДЕТАЛИ МОРДОЧЕК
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

void drawCatNoseAndMouth() {
  display.fillTriangle(60, 48, 68, 48, 64, 52, C_WHITE);
  display.drawLine(64, 52, 59, 56, C_WHITE); display.drawLine(59, 56, 55, 53, C_WHITE);
  display.drawLine(64, 52, 69, 56, C_WHITE); display.drawLine(69, 56, 73, 53, C_WHITE);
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
// === КОНЕЦ БЛОКА 10 ===
// =========================================================================
// БЛОК 11А (ЧАСТЬ 1) ИЗ 20: ХАРАКТЕРЫ 0 (ДРУЖЕЛЮБ) И 1 (ВЕСЕЛЬЧАК)
// =========================================================================
void drawEmoPage() {
  updatePhysicsAndMood();
  unsigned long now = millis();

  // ================= 0. ДРУЖЕЛЮБНЫЙ (100..109) =================
  if (currentMood == F_BIG_SPARK) {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    display.drawCircle(64, 48, 10, C_WHITE); display.fillRect(52, 37, 24, 11, C_BG);
  } else if (currentMood == F_HAPPY_ARCH) {
    int bob = (int)(sin(now / 220.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      for (int t = 0; t < 4; t++) { display.drawLine(cx - 18, 32 + t + bob, cx, 14 + t + bob, C_WHITE); display.drawLine(cx, 14 + t + bob, cx + 18, 32 + t + bob, C_WHITE); }
    }
    drawFrecklesAndBlush();
    display.fillCircle(64, 45 + bob / 2, 11, C_WHITE); display.fillRect(51, 33 + bob / 2, 26, 12, C_BG);
  } else if (currentMood == F_WINK_BLEP) {
    int lx = (int)(sin(now / 350.0f) * 2.0f);
    int blep = (int)(sin(now / 180.0f) * 2.0f);
    display.fillCircle(34, 26, 16, C_WHITE); display.fillCircle(37 + lx, 26, 8, C_BG); display.fillCircle(40 + lx, 22, 3, C_WHITE);
    for (int t = 0; t < 4; t++) { display.drawLine(76, 18 + t, 104, 26 + t, C_WHITE); display.drawLine(76, 34 + t, 104, 26 + t, C_WHITE); }
    display.drawFastHLine(48, 46, 32, C_WHITE); display.fillRoundRect(60, 46, 13, 12 + blep, 6, C_WHITE); display.drawFastVLine(66, 48, 6 + blep, C_BG);
  } else if (currentMood == F_FRECKLE_SHY) {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    drawFrecklesAndBlush();
    display.drawBitmap(114, 4 + (now / 150) % 6, bmp_tiny_drop, 8, 8, C_WHITE);
    display.drawLine(56, 52, 61, 49, C_WHITE); display.drawLine(61, 49, 67, 52, C_WHITE); display.drawLine(67, 52, 72, 49, C_WHITE);
  } else if (currentMood == F_CURIOUS_ASYM) {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    int qBob = (int)(sin(now / 260.0f) * 2.0f);
    display.drawBitmap(108, 2 + qBob, bmp_question, 16, 16, C_WHITE); display.drawCircle(64, 52, 4, C_WHITE);
  } else if (currentMood == F_LASHES_SWEET) {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    int lash = (int)(sin(now / 250.0f) * 1.5f);
    display.drawLine(4, 14 + lash, 11, 18, C_WHITE); display.drawLine(3, 22 + lash, 11, 24, C_WHITE);
    display.drawLine(123, 14 + lash, 116, 18, C_WHITE); display.drawLine(124, 22 + lash, 116, 24, C_WHITE);
    display.drawCircle(64, 48, 9, C_WHITE); display.fillRect(53, 38, 22, 10, C_BG);
  } else if (currentMood == F_SQUINT_GRIN) {
    int sq = (int)(sin(now / 240.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 26, 16, C_WHITE); display.fillCircle(cx, 37 - sq, 15, C_BG);
    }
    display.fillCircle(64, 46, 10, C_WHITE); display.fillRect(52, 35, 24, 11, C_BG);
  } else if (currentMood == F_HALF_DROOP) {
    int dr = (int)(sin(now / 400.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillRoundRect(cx - 24, 16 + dr, 48, 20, 7, C_WHITE);
      display.fillCircle(cx, 28 + dr, 6, C_BG);
      display.fillRect(cx - 25, 14 + dr, 50, 10, C_BG);
      display.drawFastHLine(cx - 24, 24 + dr, 48, C_WHITE);
    }
    display.drawCircle(64, 46, 11, C_WHITE); display.fillRect(51, 34, 26, 12, C_BG);
  } else if (currentMood == F_RING_IRIS) {
    int p = (int)(sin(now / 220.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 26, 17, C_WHITE); display.fillCircle(cx, 26, 11 + p, C_BG); display.fillCircle(cx, 26, 5, C_WHITE);
    }
    display.drawCircle(64, 49, 8, C_WHITE); display.fillRect(54, 40, 20, 9, C_BG);
  } else if (currentMood == F_WIDE_WONDER) {
    int lx = (int)(sin(now / 300.0f) * 3.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 27, 18, C_WHITE); display.fillCircle(cx + lx, 27, 10, C_BG);
      display.fillCircle(cx + lx + 4, 22, 3, C_WHITE); display.fillCircle(cx + lx - 4, 31, 2, C_WHITE);
    }
    display.drawCircle(64, 53, 4 + ((now / 350) % 2), C_WHITE);
  }

  // ================= 1. ВЕСЕЛЬЧАК (110..119) =================
  else if (currentMood == J_LAUGH_XD) {
    int hop = abs((int)(sin(now / 130.0f) * 2.0f));
    for (int t = 0; t < 4; t++) {
      display.drawLine(14, 10 + t - hop, 44, 21 + t - hop, C_WHITE); display.drawLine(44, 21 + t - hop, 14, 32 + t - hop, C_WHITE);
      display.drawLine(114, 10 + t - hop, 84, 21 + t - hop, C_WHITE); display.drawLine(84, 21 + t - hop, 114, 32 + t - hop, C_WHITE);
    }
    display.fillCircle(64, 42 + hop / 2, 13, C_WHITE);
    display.fillRect(49, 28 + hop / 2, 30, 14, C_BG);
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
    int bowY = (int)(sin(now / 220.0f) * 2.0f);
    int lx = (int)(sin(now / 360.0f) * 3.0f);
    display.drawBitmap(56, 1 + bowY, bmp_bow, 16, 16, C_WHITE);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 31, 16, C_WHITE); display.fillCircle(cx + lx, 31, 9, C_BG); display.fillCircle(cx + lx + 4, 27, 4, C_WHITE);
    }
  } else if (currentMood == J_MEGA_SHOCK) {
    int vib = ((now / 70) % 2 == 0) ? -1 : 1;
    display.fillCircle(34 + vib, 26, 18, C_WHITE); display.fillCircle(34, 26, 5, C_BG);
    display.fillCircle(94 - vib, 26, 11, C_WHITE); display.fillCircle(94, 26, 3, C_BG);
    display.drawCircle(64, 51, 7 + ((now / 150) % 2), C_WHITE);
  } else if (currentMood == J_WINK_STAR) {
    int p = (sin(now / 150.0f) > 0) ? 2 : 0;
    display.fillRoundRect(12, 24, 42, 6, 3, C_WHITE);
    display.fillTriangle(94, 10 - p, 78 - p, 35, 110 + p, 35, C_WHITE); display.fillTriangle(94, 46 + p, 78 - p, 21, 110 + p, 21, C_WHITE);
    display.fillCircle(64, 46, 10, C_WHITE); display.fillRect(52, 35, 24, 11, C_BG);
  } else if (currentMood == J_HYPNO_WHIRL) {
    int ph = (now / 110) % 4;
    for (int i = 0; i < 2; i++) for (int r = 3 + ph; r <= 17; r += 4) display.drawCircle(i == 0 ? 34 : 94, 28, r, C_WHITE);
    display.drawLine(52, 53, 60, 49, C_WHITE); display.drawLine(60, 49, 68, 53, C_WHITE); display.drawLine(68, 53, 76, 49, C_WHITE);
  } else if (currentMood == J_TEASE_BLEP) {
    int wag = (int)(sin(now / 160.0f) * 3.0f);
    for (int t = 0; t < 3; t++) {
      display.drawLine(18, 14 + t, 46, 22 + t, C_WHITE); display.drawLine(46, 22 + t, 18, 30 + t, C_WHITE);
      display.drawLine(110, 14 + t, 82, 22 + t, C_WHITE); display.drawLine(82, 22 + t, 110, 30 + t, C_WHITE);
    }
    display.drawFastHLine(44, 39, 40, C_WHITE);
    display.fillRoundRect(57 + wag, 39, 14, 14, 6, C_WHITE);
    display.drawFastVLine(64 + wag, 41, 8, C_BG);
  } else if (currentMood == J_DIAMOND_JOY) {
    int p = (int)(sin(now / 180.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillTriangle(cx, 10 - p, cx - 17 - p, 27, cx + 17 + p, 27, C_WHITE);
      display.fillTriangle(cx, 44 + p, cx - 17 - p, 27, cx + 17 + p, 27, C_WHITE);
      display.fillCircle(cx, 27, 6, C_BG);
    }
    display.drawCircle(64, 48, 8, C_WHITE); display.fillRect(54, 39, 20, 9, C_BG);
  } else if (currentMood == J_TOOTHY_GRIN) {
    int ch = ((now / 140) % 2 == 0) ? 0 : 2;
    display.fillCircle(34, 22, 14, C_WHITE); display.fillCircle(38, 22, 5, C_BG);
    display.fillCircle(94, 22, 14, C_WHITE); display.fillCircle(90, 22, 5, C_BG);
    display.drawRoundRect(40, 42 + ch, 48, 14 - ch, 5, C_WHITE);
    for (int x = 48; x < 84; x += 8) display.drawFastVLine(x, 42 + ch, 14 - ch, C_WHITE);
    display.drawFastHLine(40, 49, 48, C_WHITE);
  }


// =========================================================================
// БЛОК 11А (ЧАСТЬ 2) ИЗ 20: ХАРАКТЕРЫ 2 (ВОРЧУН) И 3 (СОНЯ)
// =========================================================================
  // ================= 2. ВОРЧУН (120..129) =================
  else if (currentMood == G_ANGRY_SLANT) {
    int vib = ((now / 75) % 2 == 0) ? -1 : 1;
    display.drawBitmap(56 + vib, 0, bmp_anger, 16, 16, C_WHITE);
    display.fillRoundRect(12, 16, 44, 28, 5, C_WHITE); display.fillRoundRect(72, 16, 44, 28, 5, C_WHITE);
    display.fillCircle(36 + vib, 30, 5, C_BG); display.fillCircle(92 + vib, 30, 5, C_BG);
    for (int k = 0; k < 12; k++) { display.drawLine(10, 12 + k, 58, 24 + k, C_BG); display.drawLine(70, 24 + k, 118, 12 + k, C_BG); }
    display.drawLine(46, 54 + vib, 55, 50 - vib, C_WHITE); display.drawLine(55, 50 - vib, 64, 54 + vib, C_WHITE); display.drawLine(64, 54 + vib, 73, 50 - vib, C_WHITE); display.drawLine(73, 50 - vib, 82, 54 + vib, C_WHITE);
  } else if (currentMood == G_ONE_BROW_UP) {
    int brow = (int)(sin(now / 260.0f) * 2.5f);
    display.fillCircle(34, 30, 16, C_WHITE); display.fillCircle(34, 28, 5, C_BG);
    display.fillRect(16, 7 - brow, 36, 3, C_WHITE);
    display.fillRoundRect(72, 26, 44, 9, 3, C_WHITE); display.fillRect(90, 27, 9, 7, C_BG);
    display.drawLine(48, 53, 80, 49, C_WHITE);
  } else if (currentMood == G_SMUG_SQUINT) {
    int lx = (int)(sin(now / 380.0f) * 4.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 28, 16, C_WHITE); display.fillCircle(cx + lx, 30, 5, C_BG);
      display.fillRect(cx - 17, 11, 34, 15, C_BG); display.drawFastHLine(cx - 17, 26, 34, C_WHITE);
    }
    display.drawLine(48, 52, 74, 52, C_WHITE); display.drawLine(74, 52, 82, 46, C_WHITE);
  } else if (currentMood == G_VAMPIRE_BITE) {
    int ch = ((now / 220) % 2 == 0) ? 0 : 2;
    display.fillRoundRect(14, 18, 42, 24, 5, C_WHITE); display.fillRoundRect(72, 18, 42, 24, 5, C_WHITE);
    display.fillCircle(35, 30, 5, C_BG); display.fillCircle(93, 30, 5, C_BG);
    for (int k = 0; k < 10; k++) { display.drawLine(12, 15 + k, 58, 24 + k, C_BG); display.drawLine(70, 24 + k, 116, 15 + k, C_BG); }
    display.drawFastHLine(44, 49, 40, C_WHITE); display.fillTriangle(48, 49, 55, 49, 51, 59 - ch, C_WHITE); display.fillTriangle(73, 49, 80, 49, 76, 59 - ch, C_WHITE);
  } else if (currentMood == G_EYE_ROLL) {
    float ang = now / 300.0f;
    int px = (int)(cos(ang) * 6.0f);
    int py = (int)(sin(ang) * 6.0f);
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; display.fillCircle(cx, 28, 16, C_WHITE); display.fillCircle(cx + px, 28 + py, 6, C_BG); }
    display.drawFastHLine(52, 53, 24, C_WHITE);
  } else if (currentMood == G_RAZOR_SLIT) {
    int scan = (int)(sin(now / 260.0f) * 12.0f);
    display.fillRoundRect(8, 20, 50, 14, 4, C_WHITE); display.fillRoundRect(70, 20, 50, 14, 4, C_WHITE);
    display.fillRect(27 + scan, 21, 12, 12, C_BG); display.fillRect(89 + scan, 21, 12, 12, C_BG);
    display.drawLine(42, 50, 56, 46, C_WHITE); display.drawLine(56, 46, 72, 51, C_WHITE); display.drawLine(72, 51, 86, 47, C_WHITE);
  } else if (currentMood == G_DEVIL_GRIN) {
    int hy = (int)(sin(now / 220.0f) * 1.5f);
    display.drawBitmap(56, 1 + hy, bmp_horns, 16, 16, C_WHITE);
    display.fillCircle(34, 29, 15, C_WHITE); display.fillCircle(37, 29, 5, C_BG);
    display.fillCircle(94, 29, 15, C_WHITE); display.fillCircle(91, 29, 5, C_BG);
    for (int k = 0; k < 10; k++) { display.drawLine(16, 16 + k, 52, 24 + k, C_BG); display.drawLine(76, 24 + k, 112, 16 + k, C_BG); }
    display.drawCircle(64, 47, 11, C_WHITE); display.fillRect(51, 35, 26, 12, C_BG);
  } else if (currentMood == G_CROSS_RAGE) {
    int vib = ((now / 70) % 2 == 0) ? -1 : 1;
    for (int i = 0; i < 2; i++) {
      int cx = ((i == 0) ? 34 : 94) + vib;
      display.drawCircle(cx, 28, 16, C_WHITE);
      for (int k = -2; k <= 2; k++) { display.drawLine(cx - 9 + k, 19, cx + 9 + k, 37, C_WHITE); display.drawLine(cx + 9 + k, 19, cx - 9 + k, 37, C_WHITE); }
    }
    display.drawFastHLine(50, 53 + vib, 28, C_WHITE);
  } else if (currentMood == G_PUFF_CHEEKS) {
    int puff = (int)(sin(now / 240.0f) * 3.0f);
    display.fillRoundRect(12, 10, 44, 22, 6, C_WHITE); display.fillRoundRect(72, 10, 44, 22, 6, C_WHITE);
    display.fillCircle(34, 21, 6, C_BG); display.fillCircle(94, 21, 6, C_BG);
    display.drawCircle(18, 46, 9 + puff, C_WHITE); display.drawCircle(110, 46, 9 + puff, C_WHITE);
    display.drawFastHLine(44, 48, 40, C_WHITE);
    display.drawFastVLine(44, 44, 8, C_WHITE); display.drawFastVLine(84, 44, 8, C_WHITE);
  } else if (currentMood == G_GLARE_SHADOW) {
    int lx = (int)(sin(now / 360.0f) * 6.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillRoundRect(cx - 20, 18, 40, 20, 4, C_WHITE);
      display.fillCircle(cx + lx, 28, 5, C_BG);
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
    int zOff = (now / 350) % 4;
    display.drawBitmap(108, 1 + zOff, bmp_zzz, 16, 16, C_WHITE);
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; display.drawCircle(cx, 26, 15, C_WHITE); display.fillRect(cx - 16, 10, 32, 17, C_BG); }
    display.drawCircle(64, 51, 3 + ((now / 500) % 2), C_WHITE);
  } else if (currentMood == S_MEGA_YAWN) {
    int yw = (int)((sin(now / 420.0f) + 1.0f) * 2.0f);
    for (int t = 0; t < 3; t++) {
      display.drawLine(18, 12 + t, 44, 19 + t, C_WHITE); display.drawLine(44, 19 + t, 18, 26 + t, C_WHITE);
      display.drawLine(110, 12 + t, 84, 19 + t, C_WHITE); display.drawLine(84, 19 + t, 110, 26 + t, C_WHITE);
    }
    display.fillRoundRect(52 - yw / 2, 33, 24 + yw, 21, 10, C_WHITE);
    display.fillRoundRect(56 - yw / 2, 37, 16 + yw, 13, 6, C_BG);
  } else if (currentMood == S_PUPPY_SAD) {
    int q = (int)(sin(now / 260.0f) * 1.5f);
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; display.fillCircle(cx, 28, 16, C_WHITE); display.fillCircle(cx + q, 30, 8, C_BG); }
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
    int dr = (int)(sin(now / 450.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillRoundRect(cx - 23, 18 + dr, 46, 18, 6, C_WHITE);
      display.fillCircle(cx, 29 + dr, 6, C_BG);
      display.fillRect(cx - 24, 16 + dr, 48, 9, C_BG);
      display.drawFastHLine(cx - 23, 25 + dr, 46, C_WHITE);
    }
    display.drawRoundRect(54, 45, 20, 10, 4, C_WHITE);
  } else if (currentMood == S_CRESCENT_NAP) {
    int br = (int)(sin(now / 480.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 28 + br, 15, C_WHITE); display.fillCircle(cx + 8, 24 + br, 14, C_BG);
    }
    display.drawCircle(64, 50, 5, C_WHITE); display.fillRect(57, 44, 14, 6, C_BG);
  } else if (currentMood == S_HALF_AWAKE) {
    int lid = (int)((sin(now / 450.0f) + 1.0f) * 3.0f);
    display.fillRoundRect(14, 27, 40, 4, 2, C_WHITE);
    display.fillCircle(94, 27, 14, C_WHITE); display.fillCircle(94, 30, 5, C_BG); display.fillRect(78, 12, 32, 12 + lid, C_BG);
    display.drawFastHLine(56, 51, 16, C_WHITE);
  } else if (currentMood == S_FLAT_TIRED) {
    int br = (int)(sin(now / 520.0f) * 2.0f);
    display.fillRoundRect(10, 23 + br, 46, 8, 3, C_WHITE);
    display.fillRoundRect(72, 23 + br, 46, 8, 3, C_WHITE);
    display.drawFastHLine(52, 49, 24, C_WHITE);
    display.drawCircle(82, 46, 4 + abs((int)(sin(now / 450.0f) * 4.0f)), C_WHITE);
  } else if (currentMood == S_TREMBLE_TEAR) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 26, 16, C_WHITE); display.fillCircle(cx, 26, 8, C_BG); display.fillCircle(cx - 4, 22, 3, C_WHITE);
    }
    display.drawBitmap(16, 43 + (now / 140) % 6, bmp_tiny_drop, 8, 8, C_WHITE);
    display.drawLine(56, 53, 61, 50, C_WHITE); display.drawLine(61, 50, 67, 53, C_WHITE); display.drawLine(67, 53, 72, 50, C_WHITE);
  }
// === КОНЕЦ БЛОКА 11А ===

// =========================================================================
// БЛОК 11Б (ЧАСТЬ 1) ИЗ 20: ХАРАКТЕРЫ 4 (КИБОРГ) И 5 (РОМАНТИК)
// =========================================================================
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
    int ox = (int)(sin(now / 240.0f) * 3.0f);
    int oy = (int)(cos(now / 300.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = ((i == 0) ? 34 : 94) + ox;
      int cy = 28 + oy;
      display.drawCircle(cx, cy, 17, C_WHITE); display.drawCircle(cx, cy, 8, C_WHITE);
      display.drawFastHLine(cx - 21, cy, 42, C_WHITE); display.drawFastVLine(cx, cy - 21, 42, C_WHITE);
    }
  } else if (currentMood == C_CYBER_SHADES) {
    int gl = (now / 80) % 28;
    display.fillRoundRect(6, 14, 54, 26, 5, C_WHITE); display.fillRoundRect(68, 14, 54, 26, 5, C_WHITE);
    display.fillRect(60, 18, 8, 6, C_WHITE);
    display.drawLine(10 + gl, 34, 22 + gl, 18, C_BG); display.drawLine(72 + gl, 34, 84 + gl, 18, C_BG);
    display.drawLine(52, 52, 76, 49, C_WHITE);
  } else if (currentMood == C_SQUARE_BOT) {
    int px = (int)(sin(now / 280.0f) * 5.0f);
    display.drawRect(12, 12, 44, 30, C_WHITE); display.drawRect(72, 12, 44, 30, C_WHITE);
    display.fillRect(27 + px, 21, 14, 12, C_WHITE); display.fillRect(87 + px, 21, 14, 12, C_WHITE);
    display.drawRect(38, 48, 52, 10, C_WHITE);
    int eq = ((now / 150) % 2 == 0) ? 2 : 0;
    for (int x = 46; x < 86; x += 8) display.drawFastVLine(x, 48 + eq, 10 - eq * 2, C_WHITE);
  } else if (currentMood == C_RADAR_DISH) {
    float ang = now / 280.0;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.drawCircle(cx, 28, 16, C_WHITE); display.drawCircle(cx, 28, 8, C_WHITE);
      display.drawLine(cx, 28, cx + (int)(cos(ang) * 16), 28 + (int)(sin(ang) * 16), C_WHITE);
    }
  } else if (currentMood == C_BINARY_10) {
    bool flip = ((now / 450) % 2 == 0);
    display.drawRect(12, 13, 44, 28, C_WHITE); display.drawRect(72, 13, 44, 28, C_WHITE);
    if (flip) {
      display.fillRect(31, 18, 6, 18, C_WHITE);
      display.drawRect(86, 18, 16, 18, C_WHITE); display.drawRect(88, 20, 12, 14, C_WHITE);
    } else {
      display.drawRect(26, 18, 16, 18, C_WHITE); display.drawRect(28, 20, 12, 14, C_WHITE);
      display.fillRect(91, 18, 6, 18, C_WHITE);
    }
    display.drawFastHLine(50, 52, 28, C_WHITE);
  } else if (currentMood == C_CRYPTO_DOLLAR) {
    int hop = abs((int)(sin(now / 160.0f) * 3.0f));
    display.setFont(&FreeSansBold12pt7b); display.setTextColor(C_WHITE);
    display.setCursor(26, 36 - hop); display.print("$"); display.setCursor(86, 36 - hop); display.print("$");
    display.drawCircle(64, 46, 10, C_WHITE); display.fillRect(52, 35, 24, 11, C_BG);
  } else if (currentMood == C_LASER_SLITS) {
    display.fillRoundRect(6, 16, 54, 18, 5, C_WHITE);
    display.fillRoundRect(68, 16, 54, 18, 5, C_WHITE);
    int off = (int)(sin(now / 200.0) * 15.0);
    display.fillRect(28 + off, 19, 10, 12, C_BG);
    display.fillRect(90 + off, 19, 10, 12, C_BG);
    display.drawRect(44, 46, 40, 8, C_WHITE);
    display.fillRect(48 + off / 2, 48, 16, 4, C_WHITE);
  }

  // ================= 5. РОМАНТИК (150..159) =================
  else if (currentMood == R_HEART_PULSE) {
    int p = (sin(now / 150.0) > 0) ? 3 : 0;
    drawMiniHeartAt(34, 22, 14 + p, C_WHITE); drawMiniHeartAt(94, 22, 14 + p, C_WHITE);
    display.drawCircle(64, 48, 8, C_WHITE); display.fillRect(54, 39, 20, 9, C_BG);
  } else if (currentMood == R_BLUSH_LASHES) {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    drawFrecklesAndBlush();
    int hy = (int)(sin(now / 220.0f) * 1.5f);
    drawMiniHeartAt(64, 5 + hy, 5, C_WHITE);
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
    int sw = (int)(sin(now / 280.0f) * 2.0f);
    display.drawCircle(34, 28 + sw, 14, C_WHITE); display.fillRect(18, 12 + sw, 32, 17, C_BG);
    display.drawCircle(94, 28 - sw, 14, C_WHITE); display.fillRect(78, 12 - sw, 32, 17, C_BG);
    display.drawLine(50, 44, 57, 51, C_WHITE); display.drawLine(57, 51, 64, 46, C_WHITE);
    display.drawLine(64, 46, 71, 51, C_WHITE); display.drawLine(71, 51, 78, 44, C_WHITE);
  } else if (currentMood == R_NESTED_HEARTS) {
    int p = (sin(now / 170.0f) > 0) ? 2 : 0;
    for (int i = 0; i < 2; i++) { int cx = (i == 0) ? 34 : 94; drawMiniHeartAt(cx, 22, 15 + p, C_WHITE); drawMiniHeartAt(cx, 25, 7 - p / 2, C_BG); }
    display.drawCircle(64, 48, 8, C_WHITE); display.fillRect(54, 39, 20, 9, C_BG);
  } else if (currentMood == R_ARROW_HEART) {
    int p = (sin(now / 160.0f) > 0) ? 2 : 0;
    int sh = (int)(sin(now / 200.0f) * 3.0f);
    drawMiniHeartAt(64, 23, 18 + p, C_WHITE);
    display.drawLine(16 + sh, 48 - sh / 2, 112 + sh, 12 - sh / 2, C_WHITE);
    display.fillTriangle(112 + sh, 12 - sh / 2, 102 + sh, 13 - sh / 2, 109 + sh, 20 - sh / 2, C_WHITE);
  } else if (currentMood == R_STARRY_GAZE) {
    int sp = ((now / 220) % 2 == 0) ? 1 : 0;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 27, 16, C_WHITE); display.fillCircle(cx, 27, 8, C_BG);
      display.fillCircle(cx + 4, 23, 3 + sp, C_WHITE); display.fillCircle(cx - 4, 31, 2, C_WHITE);
    }
    drawFrecklesAndBlush();
    drawMiniHeartAt(10, 8 - sp, 4, C_WHITE); drawMiniHeartAt(118, 8 + sp, 4, C_WHITE);
  } else if (currentMood == R_SHY_ARCHES) {
    int bob = (int)(sin(now / 260.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.drawCircle(cx, 33 + bob, 14, C_WHITE); display.fillRect(cx - 16, 33 + bob, 32, 16, C_BG);
    }
    drawFrecklesAndBlush();
    display.drawCircle(64, 47, 8, C_WHITE); display.fillRect(54, 38, 20, 9, C_BG);
  } else if (currentMood == R_BUTTERFLY_LUV) {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    int bx = 56 + (int)(sin(now / 320.0f) * 4.0f);
    display.drawBitmap(bx, (sin(now / 150.0) > 0) ? 0 : 4, bmp_butterfly, 16, 16, C_WHITE);
  }
// === КОНЕЦ ЧАСТИ 1 БЛОКА 11Б ===


// =========================================================================
// БЛОК 11Б (ЧАСТЬ 2) ИЗ 20: ХАРАКТЕР 6 (КОТ-ОБЖОРА, 160..169)
// =========================================================================
  // ================= 6. КОТ-ОБЖОРА (160..169: БЕЗ УШЕК И УСОВ, НОСИК И РОТИК) =================
  else if (currentMood == K_CAT_CLASSIC) {
    drawCatNoseAndMouth();
    int fx = 94 + (int)(sin(now / 320.0f) * 14.0f);
    int lookX = (fx - 94) / 3;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 25, 15, C_WHITE);
      display.fillCircle(cx + lookX, 29, 6, C_BG);
    }
    if ((now / 350) % 2 == 0) {
      display.fillRoundRect(68, 53, 8, 7, 3, C_WHITE);
    }
    display.drawBitmap(fx, 53, bmp_tiny_fish, 8, 8, C_WHITE);
  } else if (currentMood == K_CAT_PURR) {
    drawCatNoseAndMouth();
    int chew = (int)(sin(now / 160.0f) * 2.5f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      int ey = 25 - abs(chew) / 2;
      for (int t = 0; t < 4; t++) {
        display.drawLine(cx - 15, ey + 7 + t, cx, ey - 7 + t, C_WHITE);
        display.drawLine(cx, ey - 7 + t, cx + 15, ey + 7 + t, C_WHITE);
      }
    }
    display.fillCircle(19, 46, 8 + chew, C_WHITE);
    display.fillCircle(109, 46, 8 - chew, C_WHITE);
  } else if (currentMood == K_CAT_BEG_FISH) {
    drawCatNoseAndMouth();
    int lookDown = ((now / 700) % 2 == 0) ? 0 : 4;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 26, 16, C_WHITE);
      display.fillCircle(cx + lookDown, 25 + lookDown, 9, C_BG);
      display.fillCircle(cx + 3 + lookDown, 21 + lookDown, 3, C_WHITE);
    }
    int shake = ((now / 150) % 2 == 0 && lookDown > 0) ? 1 : 0;
    display.drawLine(90 + shake, 56, 114 + shake, 56, C_WHITE);
    display.drawLine(87 + shake, 62, 117 + shake, 62, C_WHITE);
    display.drawLine(90 + shake, 56, 87 + shake, 62, C_WHITE);
    display.drawLine(114 + shake, 56, 117 + shake, 62, C_WHITE);
  } else if (currentMood == K_CAT_ANGRY_HIS) {
    drawCatNoseAndMouth();
    int scanX = (int)(sin(now / 190.0f) * 6.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 28, 14, C_WHITE);
      display.fillRect(cx - 2 + scanX, 16, 4, 24, C_BG);
    }
    for (int k = 0; k < 9; k++) {
      display.drawLine(16, 16 + k, 52, 26 + k, C_BG);
      display.drawLine(76, 26 + k, 112, 16 + k, C_BG);
    }
    display.fillRoundRect(8, 47, 15, 6, 3, C_WHITE);
    display.fillRoundRect(25, 47, 15, 6, 3, C_WHITE);
  } else if (currentMood == K_CAT_SLEEP_CUR) {
    drawCatNoseAndMouth();
    int breath = (int)(sin(now / 500.0f) * 2.0f);
    display.fillRoundRect(16, 28 + breath, 36, 4, 2, C_WHITE);
    display.fillRoundRect(76, 28 + breath, 36, 4, 2, C_WHITE);
    display.drawBitmap(108, 2 + ((now / 400) % 4), bmp_zzz, 16, 16, C_WHITE);
  } else if (currentMood == K_CAT_WINK_3) {
    drawCatNoseAndMouth();
    bool blink = ((now % 2600) < 160);
    if (blink) {
      display.fillRoundRect(16, 26, 36, 4, 2, C_WHITE);
    } else {
      display.fillCircle(34, 26, 15, C_WHITE);
      display.fillRoundRect(31, 15, 6, 22, 3, C_BG);
    }
    display.fillRoundRect(76, 26, 36, 4, 2, C_WHITE);
    int dy = 53 + (int)(sin(now / 280.0f) * 2.0f);
    display.fillCircle(104, dy, 8, C_WHITE);
    display.fillCircle(104, dy, 3, C_BG);
  } else if (currentMood == K_CAT_HEART_EYE) {
    drawCatNoseAndMouth();
    int pulse = (sin(now / 150.0f) > 0) ? 2 : 0;
    drawMiniHeartAt(34, 23, 12 + pulse, C_WHITE);
    drawMiniHeartAt(94, 23, 12 + pulse, C_WHITE);
    display.fillTriangle(94, 61, 116, 49, 116, 62, C_WHITE);
    display.drawPixel(109, 55, C_BG); display.drawPixel(112, 58, C_BG);
    int steam = (now / 220) % 4;
    display.drawPixel(104, 48 - steam, C_WHITE);
    display.drawPixel(110, 46 - steam, C_WHITE);
  } else if (currentMood == K_CAT_SPOOKED) {
    drawCatNoseAndMouth();
    int jitter = ((now / 90) % 2 == 0) ? -1 : 1;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 26, 16, C_WHITE);
      display.fillCircle(cx + 3 + jitter, 28, 4, C_BG);
    }
    display.fillRect(92, 53, 22, 9, C_WHITE);
    display.drawFastHLine(92, 57, 22, C_BG);
    display.drawFastVLine(103, 48, 5, C_WHITE);
    int flameX = 103 + (int)(sin(now / 110.0f) * 1.5f);
    display.fillCircle(flameX, 45, ((now / 140) % 2 == 0) ? 2 : 1, C_WHITE);
  } else if (currentMood == K_CAT_YARN_BALL) {
    drawCatNoseAndMouth();
    int bx = 64 + (int)(sin(now / 320.0f) * 38.0f);
    int by = 60 - abs((int)(sin(now / 160.0f) * 4.0f));
    int lookX = (bx - 64) / 6;
    int lookY = (by - 58) / 2;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 25, 14, C_WHITE);
      display.fillCircle(cx + lookX, 28 + lookY, 5, C_BG);
    }
    display.fillRoundRect(bx - 6, by - 3, 12, 6, 3, C_WHITE);
  } else if (currentMood == K_CAT_KING) {
    drawCatNoseAndMouth();
    int hatY = (int)(sin(now / 350.0f) * 1.5f);
    display.fillRect(54, 5 + hatY, 20, 9, C_WHITE);
    display.fillCircle(55, 4 + hatY, 4, C_WHITE);
    display.fillCircle(64, 3 + hatY, 5, C_WHITE);
    display.fillCircle(73, 4 + hatY, 4, C_WHITE);
    int spark = ((now / 300) % 2 == 0) ? 1 : 0;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 28, 14, C_WHITE);
      display.fillCircle(cx, 28, 6, C_BG);
      display.fillCircle(cx + 3 + spark, 25, 2, C_WHITE);
    }
  }
// === КОНЕЦ ЧАСТИ 2 БЛОКА 11Б ===


// =========================================================================
// БЛОК 11Б (ЧАСТЬ 3) ИЗ 20: ХАРАКТЕРЫ 7 (МУЛЬТЯШКА), 8 (ПРИШЕЛЕЦ) И 9 (АНИМЕ)
// =========================================================================
  // ================= 7. МУЛЬТЯШКА (170..179: УЗНАВАЕМЫЕ СИЛУЭТЫ И ДЕТАЛИ) =================
  else if (currentMood == M_TOON_SMILE) {
    int lx = (int)(sin(now / 350.0f) * 3.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 40 : 88;
      display.fillRoundRect(cx - 13, 8, 26, 26, 13, C_WHITE);
      int px = cx + lx;
      display.fillCircle(px, 21, 5, C_BG);
      display.fillTriangle(px, 21, px + 6, 16, px + 6, 22, C_WHITE);
    }
    display.drawCircle(64, 42, 13, C_WHITE);
    display.drawCircle(64, 43, 13, C_WHITE);
    display.fillRect(48, 28, 32, 14, C_BG);
    display.drawFastVLine(49, 40, 4, C_WHITE);
    display.drawFastVLine(79, 40, 4, C_WHITE);
    display.fillRoundRect(59, 51, 10, 6, 3, C_WHITE);
  } else if (currentMood == M_TOON_TEETH) {
    int vib = ((now / 85) % 2 == 0) ? -1 : 1;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 46 : 82;
      display.fillRoundRect(cx - 15, 13, 30, 22, 9, C_WHITE);
      display.fillCircle(cx + (i == 0 ? 5 : -5), 25, 4, C_BG);
    }
    for (int k = 0; k < 7; k++) {
      display.drawLine(28, 10 + k + vib, 62, 20 + k + vib, C_BG);
      display.drawLine(66, 20 + k + vib, 100, 10 + k + vib, C_BG);
    }
    for (int t = 0; t < 3; t++) {
      display.drawLine(29, 10 + t + vib, 61, 19 + t + vib, C_WHITE);
      display.drawLine(67, 19 + t + vib, 99, 10 + t + vib, C_WHITE);
    }
    display.drawRoundRect(38 + vib, 41, 52, 17, 5, C_WHITE);
    display.drawFastHLine(38 + vib, 49, 52, C_WHITE);
    for (int x = 46; x <= 82; x += 7) display.drawFastVLine(x + vib, 41, 17, C_WHITE);
  } else if (currentMood == M_TOON_DERP) {
    int off = (int)(sin(now / 180.0f) * 3.0f);
    display.fillCircle(44, 24, 17, C_WHITE);
    display.fillCircle(49, 29 + off, 5, C_BG);
    display.fillCircle(51, 27 + off, 1, C_WHITE);
    display.fillCircle(83, 25, 13, C_WHITE);
    display.fillCircle(79, 20 - off, 4, C_BG);
    display.drawLine(40, 46, 88, 46, C_WHITE);
    display.fillRect(57, 46, 6, 7, C_WHITE);
    display.fillRect(65, 46, 6, 7, C_WHITE);
    display.drawFastVLine(64, 46, 7, C_BG);
    display.fillRoundRect(73, 47, 9, 10, 4, C_WHITE);
  } else if (currentMood == M_TOON_CRY) {
    int pulse = ((now / 140) % 2 == 0) ? 1 : 0;
    for (int t = 0; t < 3; t++) {
      display.drawLine(24, 13 + t, 46, 21 + t, C_WHITE); display.drawLine(46, 21 + t, 24, 29 + t, C_WHITE);
      display.drawLine(104, 13 + t, 82, 21 + t, C_WHITE); display.drawLine(82, 21 + t, 104, 29 + t, C_WHITE);
    }
    int stream = (now / 90) % 6;
    for (int s = 0; s < 16; s += 4) {
      int dx = s + stream;
      int dy = (dx * dx) / 14;
      display.fillCircle(22 - dx, 23 + dy, 2, C_WHITE);
      display.fillCircle(106 + dx, 23 + dy, 2, C_WHITE);
    }
    display.drawRoundRect(48 - pulse, 38, 32 + pulse * 2, 20, 9, C_WHITE);
    display.drawRoundRect(49 - pulse, 39, 30 + pulse * 2, 18, 8, C_WHITE);
    display.fillRoundRect(56, 49, 16, 7, 3, C_WHITE);
  } else if (currentMood == M_TOON_BULGE) {
    int jx = ((now / 85) % 2 == 0) ? -1 : 1;
    int jy = (int)(sin(now / 150.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 36 : 92;
      display.fillCircle(cx, 21, 17, C_WHITE);
      display.fillCircle(cx + jx * 2, 21 + jy, 6, C_BG);
      display.fillCircle(cx + jx * 2 + 2, 18 + jy, 2, C_WHITE);
    }
    display.drawBitmap(8, 8 + ((now / 180) % 7), bmp_tiny_drop, 8, 8, C_WHITE);
    display.drawBitmap(112, 12 + ((now / 210) % 7), bmp_tiny_drop, 8, 8, C_WHITE);
    display.drawRoundRect(48, 41, 32, 19, 8, C_WHITE);
    display.fillRoundRect(56, 50, 16, 6, 3, C_WHITE);
  } else if (currentMood == M_TOON_TIRED) {
    int lid = 13 + (int)((sin(now / 480.0f) + 1.0f) * 2.5f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 46 : 82;
      display.fillRoundRect(cx - 15, 11, 30, 24, 11, C_WHITE);
      display.fillCircle(cx, 27, 4, C_BG);
      display.fillRect(cx - 16, 10, 32, lid, C_BG);
      display.fillRect(cx - 15, 10 + lid, 30, 2, C_WHITE);
      display.drawLine(cx - 11, 38, cx + 11, 38, C_WHITE);
      display.drawLine(cx - 7, 41, cx + 7, 41, C_WHITE);
    }
    int yawnH = 9 + (int)((sin(now / 480.0f) + 1.0f) * 2.0f);
    display.drawRoundRect(57, 46, 14, yawnH, 6, C_WHITE);
  } else if (currentMood == M_TOON_SMUG) {
    int browUp = (int)((sin(now / 300.0f) + 1.0f) * 3.0f);
    display.fillRect(30, 11, 28, 3, C_WHITE);
    display.fillRect(70, 7 - browUp, 28, 3, C_WHITE);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 46 : 82;
      display.fillRoundRect(cx - 15, 15, 30, 20, 8, C_WHITE);
      display.fillCircle(cx + 6, 26, 4, C_BG);
      display.fillCircle(cx + 7, 24, 1, C_WHITE);
      display.fillRect(cx - 16, 14, 32, 8, C_BG);
      display.fillRect(cx - 15, 21, 30, 2, C_WHITE);
    }
    display.drawLine(46, 51, 75, 51, C_WHITE);
    display.drawLine(75, 51, 85, 43, C_WHITE);
    display.drawLine(82, 41, 87, 45, C_WHITE);
  } else if (currentMood == M_TOON_NOSE) {
    display.fillRect(31, 6, 26, 3, C_WHITE);
    display.fillRect(71, 6, 26, 3, C_WHITE);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 44 : 84;
      display.fillRoundRect(cx - 14, 12, 28, 25, 12, C_WHITE);
      display.fillCircle(cx - 4, 18, 5, C_BG);
      display.fillCircle(cx - 2, 16, 1, C_WHITE);
    }
    display.drawCircle(64, 49, 5, C_WHITE);
    display.drawCircle(64, 49, 4, C_WHITE);
    int nStep = (now / 160) % 14;
    int nx1 = 76 + nStep, ny1 = 46 - nStep / 2;
    display.fillCircle(nx1, ny1, 2, C_WHITE);
    display.drawFastVLine(nx1 + 2, ny1 - 6, 6, C_WHITE);
    display.drawLine(nx1 + 2, ny1 - 6, nx1 + 5, ny1 - 4, C_WHITE);
    int nx2 = 92 + ((nStep + 7) % 14), ny2 = 42 - ((nStep + 7) % 14) / 2;
    display.fillCircle(nx2, ny2, 2, C_WHITE);
    display.drawFastVLine(nx2 + 2, ny2 - 6, 6, C_WHITE);
  } else if (currentMood == M_TOON_ZIGZAG) {
    int j = ((now / 90) % 2 == 0) ? 0 : 2;
    display.drawLine(18, 12 + j, 12, 24, C_WHITE); display.drawLine(12, 24, 20, 24, C_WHITE); display.drawLine(20, 24, 13, 38 - j, C_WHITE);
    display.drawLine(110, 12 - j, 116, 24, C_WHITE); display.drawLine(116, 24, 108, 24, C_WHITE); display.drawLine(108, 24, 115, 38 + j, C_WHITE);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 46 : 82;
      display.fillCircle(cx, 23, 15, C_WHITE);
      display.drawCircle(cx, 23, 9, C_BG);
      display.fillCircle(cx + (i == 0 ? 3 : -3), 23, 3, C_BG);
    }
    display.drawLine(40, 50 + j, 50, 44 - j, C_WHITE);
    display.drawLine(50, 44 - j, 60, 52 + j, C_WHITE);
    display.drawLine(60, 52 + j, 70, 44 - j, C_WHITE);
    display.drawLine(70, 44 - j, 80, 52 + j, C_WHITE);
    display.drawLine(80, 52 + j, 88, 46 - j, C_WHITE);
  } else if (currentMood == M_TOON_LAUGH) {
    int hop = abs((int)(sin(now / 140.0f) * 2.0f));
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 40 : 88;
      for (int t = 0; t < 3; t++) {
        display.drawLine(cx - 12, 26 - hop + t, cx, 15 - hop + t, C_WHITE);
        display.drawLine(cx, 15 - hop + t, cx + 12, 26 - hop + t, C_WHITE);
      }
    }
    display.fillCircle(20, 29 - hop, 2, C_WHITE);
    display.fillCircle(108, 29 - hop, 2, C_WHITE);
    int my = 36 + hop;
    display.drawFastHLine(44, my, 40, C_WHITE);
    display.drawFastHLine(44, my + 1, 40, C_WHITE);
    display.drawCircle(64, my, 19, C_WHITE);
    display.drawCircle(64, my, 18, C_WHITE);
    display.fillRect(43, my - 20, 42, 20, C_BG);
    display.fillRoundRect(57, my + 10, 14, 7, 3, C_WHITE);
  }


  // ================= 8. ПРИШЕЛЕЦ (180..189) =================
  else if (currentMood == A_ALIEN_GREY) {
    int br = (int)(sin(now / 320.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      int dir = (i == 0) ? 1 : -1;
      for (int k = -4; k <= 4; k++) {
        display.fillCircle(cx + k * dir, 24 + k, 13, C_WHITE);
      }
      display.fillCircle(cx + 3 * dir, 21, 3 + (br > 0 ? 1 : 0), C_BG);
    }
    display.drawFastHLine(56, 51, 16, C_WHITE);
  } else if (currentMood == A_ALIEN_3EYE) {
    bool topBlink = ((now / 1200) % 2 == 0);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 30 : 98;
      display.fillCircle(cx, 28, 14, C_WHITE);
      display.fillCircle(cx, 28, 5, C_BG);
    }
    if (topBlink) {
      display.fillCircle(64, 15, 11, C_WHITE);
      display.fillCircle(64, 15, 4, C_BG);
    } else {
      display.fillRoundRect(53, 13, 22, 4, 2, C_WHITE);
    }
    display.drawCircle(64, 50, 5, C_WHITE);
  } else if (currentMood == A_ALIEN_SATURN) {
    float ang = now / 350.0f;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 25, 13, C_WHITE);
      display.drawLine(cx - 21, 31, cx + 21, 19, C_WHITE);
      display.drawLine(cx - 21, 32, cx + 21, 20, C_WHITE);
      int sx = cx + (int)(cos(ang) * 19.0f);
      int sy = 25 - (int)(cos(ang) * 5.0f) + (int)(sin(ang) * 4.0f);
      display.fillCircle(sx, sy, 2, C_WHITE);
    }
    display.drawFastHLine(54, 51, 20, C_WHITE);
  } else if (currentMood == A_ALIEN_STALK) {
    int sw = (int)(sin(now / 260.0f) * 6.0f);
    for (int i = 0; i < 2; i++) {
      int bx = (i == 0) ? 38 : 90;
      int tx = bx + sw;
      display.fillRect(bx - 3, 28, 6, 15, C_WHITE);
      display.drawLine(bx, 30, tx, 18, C_WHITE);
      display.drawLine(bx + 1, 30, tx + 1, 18, C_WHITE);
      display.fillCircle(tx, 16, 11, C_WHITE);
      display.fillCircle(tx + sw / 3, 16, 4, C_BG);
    }
    display.drawCircle(64, 50, 9, C_WHITE);
    display.fillRect(53, 40, 22, 10, C_BG);
  } else if (currentMood == A_ALIEN_TRIAD) {
    int activeDot = (now / 240) % 3;
    int px[3] = { 64, 38, 90 };
    int py[3] = { 13, 33, 33 };
    for (int i = 0; i < 3; i++) {
      if (i == activeDot) display.fillCircle(px[i], py[i], 8, C_WHITE);
      else display.drawCircle(px[i], py[i], 6, C_WHITE);
    }
    display.drawFastHLine(48, 51, 32, C_WHITE);
  } else if (currentMood == A_ALIEN_DUAL) {
    int sep = 4 + (int)(sin(now / 260.0f) * 3.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillRoundRect(cx - 20, 12, 40, 26, 12, C_WHITE);
      display.fillRoundRect(cx - sep - 2, 17, 4, 16, 2, C_BG);
      display.fillRoundRect(cx + sep - 2, 17, 4, 16, 2, C_BG);
    }
    display.drawCircle(64, 50, 6, C_WHITE);
  } else if (currentMood == A_ALIEN_BEAM) {
    int scanY = 10 + ((now / 70) % 28);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.drawRoundRect(cx - 19, 10, 38, 28, 10, C_WHITE);
      for (int y = 12; y <= scanY; y += 3) {
        display.drawFastHLine(cx - 16, y, 32, C_WHITE);
      }
    }
    display.drawFastHLine(52, 51, 24, C_WHITE);
  } else if (currentMood == A_ALIEN_UFO) {
    int ux = 64 + (int)(sin(now / 380.0f) * 26.0f);
    display.drawCircle(ux, 7, 5, C_WHITE);
    display.fillRoundRect(ux - 14, 7, 28, 5, 2, C_WHITE);
    int lookX = (ux - 64) / 5;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 33, 15, C_WHITE);
      display.fillCircle(cx + lookX, 27, 5, C_BG);
    }
  } else if (currentMood == A_ALIEN_PULSAR) {
    bool diag = ((now / 260) % 2 == 0);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 25, 16, C_WHITE);
      if (diag) {
        for (int k = -1; k <= 1; k++) {
          display.drawLine(cx - 8 + k, 17, cx + 8 + k, 33, C_BG);
          display.drawLine(cx + 8 + k, 17, cx - 8 + k, 33, C_BG);
        }
      } else {
        display.fillRect(cx - 9, 23, 18, 4, C_BG);
        display.fillRect(cx - 2, 16, 4, 18, C_BG);
      }
    }
    display.drawCircle(64, 51, 4, C_WHITE);
  } else if (currentMood == A_ALIEN_WHISPER) {
    int lx = (int)(sin(now / 240.0f) * 10.0f);
    display.drawLine(10, 18, 52, 26, C_WHITE); display.drawLine(10, 19, 52, 27, C_WHITE);
    display.drawLine(118, 18, 76, 26, C_WHITE); display.drawLine(118, 19, 76, 27, C_WHITE);
    display.fillCircle(31 + lx, 22 + lx / 5, 3, C_WHITE);
    display.fillCircle(97 - lx, 22 + lx / 5, 3, C_WHITE);
    for (int x = 44; x <= 84; x += 6) {
      int h = 2 + abs((int)(sin(now / 110.0f + x) * 6.0f));
      display.drawFastVLine(x, 51 - h / 2, h, C_WHITE);
    }
  }
  // ================= 9. АНИМЕ (190..199: СЁДЗЁ И СЁНЭН) =================
  else if (currentMood == N_ANIME_SHOUJO) {
    int sp = (int)(sin(now / 200.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 25, 17, C_WHITE);
      display.fillCircle(cx, 25, 11, C_BG);
      display.fillCircle(cx, 28, 7, C_WHITE);
      display.fillCircle(cx - 4, 21 + sp / 2, 3, C_WHITE);
      display.fillCircle(cx + 5, 29 - sp / 2, 2, C_BG);
      int dir = (i == 0) ? -1 : 1;
      display.drawLine(cx + 15 * dir, 16, cx + 22 * dir, 12 + sp, C_WHITE);
      display.drawLine(cx + 16 * dir, 22, cx + 23 * dir, 20 + sp, C_WHITE);
    }
    display.drawCircle(64, 49, 7, C_WHITE);
    display.fillRect(55, 41, 18, 8, C_BG);
  } else if (currentMood == N_ANIME_TSUN) {
    int lx = (sin(now / 450.0f) > 0) ? 7 : 4;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillRoundRect(cx - 20, 16, 40, 20, 6, C_WHITE);
      display.fillCircle(cx + lx, 26, 5, C_BG);
      display.fillRect(cx - 21, 15, 42, 7, C_BG);
      display.drawFastHLine(cx - 20, 22, 40, C_WHITE);
    }
    display.drawLine(54, 52, 64, 48, C_WHITE);
    display.drawLine(64, 48, 74, 52, C_WHITE);
  } else if (currentMood == N_ANIME_SPARKLE) {
    int p = (sin(now / 160.0f) > 0) ? 3 : 0;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.drawCircle(cx, 25, 17, C_WHITE);
      display.fillTriangle(cx, 12 - p, cx - 4, 25, cx + 4, 25, C_WHITE);
      display.fillTriangle(cx, 38 + p, cx - 4, 25, cx + 4, 25, C_WHITE);
      display.fillTriangle(cx - 13 - p, 25, cx, 21, cx, 29, C_WHITE);
      display.fillTriangle(cx + 13 + p, 25, cx, 21, cx, 29, C_WHITE);
    }
    display.drawCircle(64, 48, 8, C_WHITE);
    display.fillRect(54, 39, 20, 9, C_BG);
  } else if (currentMood == N_ANIME_NEKO_W) {
    int mw = (int)(sin(now / 220.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillRoundRect(cx - 20, 20, 40, 12, 5, C_WHITE);
      display.fillRect(cx - 21, 18, 42, 6, C_BG);
      display.drawFastHLine(cx - 20, 24, 40, C_WHITE);
    }
    display.drawCircle(57, 47, 7, C_WHITE);
    display.drawCircle(71, 47, 7, C_WHITE);
    display.fillRect(48, 39, 32, 9 + mw / 2, C_BG);
  } else if (currentMood == N_ANIME_DREAM) {
    int fy = (now / 140) % 10;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 27, 16, C_WHITE);
      display.fillCircle(cx + 4, 22, 7, C_BG);
      display.fillCircle(cx + 6, 19, 2, C_WHITE);
    }
    display.fillCircle(114, 16 - fy, 2, C_WHITE);
    display.drawFastVLine(116, 10 - fy, 6, C_WHITE);
    display.drawLine(116, 10 - fy, 119, 12 - fy, C_WHITE);
    display.drawCircle(64, 52, 4, C_WHITE);
  } else if (currentMood == N_ANIME_FIRE) {
    int fl = (int)(sin(now / 110.0f) * 3.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.drawRoundRect(cx - 20, 12, 40, 24, 5, C_WHITE);
      display.fillTriangle(cx - 12, 34, cx + 12, 34, cx + fl, 16, C_WHITE);
      display.fillTriangle(cx - 6, 34, cx + 6, 34, cx - fl, 24, C_BG);
    }
    display.drawRoundRect(46, 44, 36, 12, 4, C_WHITE);
    display.drawFastHLine(46, 50, 36, C_WHITE);
  } else if (currentMood == N_ANIME_GLASSES) {
    int gl = (now / 55) % 44;
    display.drawRect(8, 14, 50, 22, C_WHITE);
    display.drawRect(70, 14, 50, 22, C_WHITE);
    display.fillRect(58, 21, 12, 4, C_WHITE);
    if (gl < 28) {
      display.drawLine(12 + gl, 33, 24 + gl, 17, C_WHITE);
      display.drawLine(74 + gl, 33, 86 + gl, 17, C_WHITE);
    }
    display.drawLine(50, 52, 68, 52, C_WHITE);
    display.drawLine(68, 52, 78, 46, C_WHITE);
  } else if (currentMood == N_ANIME_SPEED) {
    int ln = (now / 50) % 16;
    display.drawFastHLine(2 + ln, 10, 14, C_WHITE);
    display.drawFastHLine(112 - ln, 14, 14, C_WHITE);
    display.drawFastHLine(4 + (15 - ln), 38, 12, C_WHITE);
    display.drawFastHLine(110 - (15 - ln), 34, 12, C_WHITE);
    display.fillRoundRect(18, 18, 38, 14, 3, C_WHITE);
    display.fillRoundRect(72, 18, 38, 14, 3, C_WHITE);
    display.fillCircle(39, 25, 4, C_BG);
    display.fillCircle(89, 25, 4, C_BG);
    display.drawTriangle(50, 53, 78, 53, 64, 44, C_WHITE);
  } else if (currentMood == N_ANIME_SHOCK) {
    int jx = ((now / 65) % 2 == 0) ? -1 : 1;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 24, 17, C_WHITE);
      display.fillCircle(cx + jx * 2, 24, 3, C_BG);
    }
    display.drawRoundRect(46, 45 + (jx > 0 ? 1 : 0), 36, 12, 3, C_WHITE);
    display.drawFastHLine(46, 51 + (jx > 0 ? 1 : 0), 36, C_WHITE);
  } else if (currentMood == N_ANIME_FANG) {
    int sp = ((now / 260) % 2 == 0) ? 2 : 0;
    display.fillCircle(34, 24, 16, C_WHITE);
    display.fillCircle(37, 24, 6, C_BG);
    display.fillRoundRect(74, 22, 40, 6, 3, C_WHITE);
    display.drawLine(46, 46, 82, 46, C_WHITE);
    display.drawCircle(64, 46, 14, C_WHITE);
    display.fillRect(48, 31, 32, 15, C_BG);
    display.fillTriangle(72, 46, 79, 46, 75, 53 + sp, C_WHITE);
  }

  // --- ОВЕРЛЕИ ПАСХАЛОК И МЕЛКАЯ НАДПИСЬ ХАРАКТЕРА ---
  extern unsigned long superCatUntil;
  if (now < superCatUntil) {
    if ((now / 120) % 2 == 0) display.drawRect(0, 0, 128, 64, C_WHITE);
    display.fillRect(26, 56, 76, 8, C_BG);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_5x7_t_cyrillic); u8g2_for_adafruit_gfx.setFontMode(1); u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(30, 63); u8g2_for_adafruit_gfx.print("ТУРБО-МУРЧАНИЕ!");
  } else if (now < charBannerUntil) {
    const char* cName = "ДРУЖЕЛЮБ";
    if (robotCharacter == CHAR_JOKER)         cName = "ВЕСЕЛЬЧАК";
    else if (robotCharacter == CHAR_GRUMPY)   cName = "ВОРЧУН";
    else if (robotCharacter == CHAR_SLEEPY)   cName = "СОНЯ";
    else if (robotCharacter == CHAR_CYBORG)   cName = "КИБОРГ";
    else if (robotCharacter == CHAR_ROMANTIC) cName = "РОМАНТИК";
    else if (robotCharacter == CHAR_CAT)      cName = "КОТ-ОБЖОРА";
    else if (robotCharacter == CHAR_CARTOON)  cName = "МУЛЬТЯШКА";
    else if (robotCharacter == CHAR_ALIEN)    cName = "ПРИШЕЛЕЦ";
    else if (robotCharacter == CHAR_ANIME)    cName = "АНИМЕ";

    u8g2_for_adafruit_gfx.setFont(u8g2_font_5x7_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    int nw = u8g2_for_adafruit_gfx.getUTF8Width(cName);
    int nx = (128 - nw) / 2;
    display.fillRect(nx - 2, 56, nw + 4, 8, C_BG);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(nx, 63);
    u8g2_for_adafruit_gfx.print(cName);
  }

  struct tm tFri;
  if (getFastLocalTime(&tFri) && tFri.tm_wday == 5 && tFri.tm_mday == 13) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_5x7_t_cyrillic); u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(96, 7); u8g2_for_adafruit_gfx.print("FRI 13");
  }

  if ((catFood < 25 || catMood < 25) && ((now / 600) % 2 == 0)) {
    display.drawBitmap(2, 1, bmp_tiny_fish, 8, 8, C_WHITE);
  }
}
// === КОНЕЦ БЛОКА 11Б ===
// =========================================================================
// БЛОК 11В ИЗ 20: ЭКРАН 1 — КАВАЙНОЕ СУЩЕСТВО (МОРФИНГ + ПЕНИЕ ПОД МУЗЫКУ)
// =========================================================================
const int TOTAL_EMOTIONS = 36;
const FaceParams emotions[TOTAL_EMOTIONS] PROGMEM = {
  { 33, 24, 10, 7, 0.00f, 0.00f,   2, -1,  0.40f, 16, 0.00f, 0.20f,  0.00f, 0 }, // 0: Базовый дружелюбный
  { 34, 25, 11, 8, 0.00f, 0.06f,   6, -2,  0.65f, 18, 0.00f, 0.50f,  0.04f, 0 }, // 1: Мягкая улыбка
  { 32, 23, 10, 7, 0.12f, 0.00f,  -5,  1,  0.18f, 14, 0.00f, 0.10f,  0.10f, 3 }, // 2: Задумчивый взгляд
  { 33, 24, 10, 7, 0.04f, 0.04f,   8, -2,  0.30f, 14, 0.00f, 0.25f, -0.08f, 0 }, // 3: Мечтательный взгляд
  { 33, 21,  9, 6, 0.22f, 0.00f,   8,  2,  0.08f, 12, 0.00f, 0.00f,  0.00f, 7 }, // 4: Сонливость
  { 34, 15,  7, 0, 0.84f, 0.10f,  10,  3,  0.05f, 12, 0.35f, 0.10f,  0.02f, 7 }, // 5: Глубокий сон с пузырём
  { 34, 24, 11, 8, 0.00f, 0.12f,   5, -2,  0.88f, 20, 0.05f, 0.75f,  0.00f, 1 }, // 6: Тёплая радость
  { 36, 22, 10, 7, 0.04f, 0.18f,   6, -2,  0.96f, 22, 0.25f, 0.90f,  0.04f, 1 }, // 7: Счастливый прищур
  { 38, 26, 12, 9, 0.00f, 0.08f,   9, -3,  1.00f, 24, 0.55f, 0.95f,  0.00f, 2 }, // 8: Сияющий восторг
  { 36, 15,  7, 0, 0.18f, 0.30f,   7, -2,  1.00f, 24, 0.65f, 1.00f,  0.00f, 1 }, // 9: Смех до слёз (^ ^)
  { 34, 25, 11, 8, 0.00f, 0.12f,   9, -2,  0.78f, 18, 0.00f, 1.00f,  0.03f, 1 }, // 10: Нежное умиление
  { 36, 26, 12, 9, 0.00f, 0.10f,  10, -3,  0.92f, 22, 0.20f, 1.00f,  0.00f, 2 }, // 11: Влюблённость
  { 35, 25, 11, 7, 0.00f, 0.00f,  11, -3,  0.12f, 12, 0.20f, 0.15f,  0.22f, 3 }, // 12: Асимметричное любопытство
  { 38, 27, 13, 6, 0.00f, 0.00f,  14, -4, -0.08f, 12, 0.65f, 0.25f,  0.00f, 4 }, // 13: Удивление «О!»
  { 39, 27, 13, 5, 0.00f, 0.00f,  16, -4, -0.26f, 14, 0.85f, 0.00f,  0.04f, 4 }, // 14: Шок
  { 34, 24, 10, 7, 0.08f, 0.04f,  -8, -1,  0.35f, 16, 0.00f, 0.10f, -0.20f, 3 }, // 15: Хитрый прищур
  { 36, 26, 12, 8, 0.00f, 0.06f,  10, -3,  0.84f, 20, 0.40f, 0.60f,  0.06f, 2 }, // 16: Озарение «Эврика!»
  { 33, 23, 10, 7, 0.08f, 0.00f,  14, -2, -0.18f, 14, 0.28f, 0.40f, -0.22f, 3 }, // 17: Озадаченность
  { 32, 23, 10, 7, 0.14f, 0.00f,  17,  1, -0.52f, 16, 0.00f, 0.00f,  0.00f, 5 }, // 18: Печаль
  { 33, 21,  9, 6, 0.14f, 0.14f,  22,  2, -0.78f, 18, 0.45f, 0.40f,  0.00f, 5 }, // 19: Плач ручьём
  { 33, 23, 10, 7, 0.16f, 0.00f,  18,  2, -0.60f, 14, 0.00f, 0.00f, -0.04f, 5 }, // 20: Вздох сожаления
  { 34, 21,  9, 6, 0.24f, 0.06f,  12,  2,  0.00f, 16, 0.95f, 0.25f,  0.03f, 7 }, // 21: Зевок
  { 36, 25, 11, 9, 0.10f, 0.04f,  22,  1, -0.54f, 14, 0.10f, 0.55f,  0.00f, 5 }, // 22: Щенячьи глазки
  { 34, 21,  9, 6, 0.20f, 0.08f, -16,  2, -0.22f, 16, 0.00f, 0.00f,  0.10f, 6 }, // 23: Подозрительный прищур
  { 33, 23, 10, 7, 0.10f, 0.00f, -12,  0,  0.14f, 16, 0.00f, 0.00f,  0.24f, 3 }, // 24: Скептическая бровь
  { 33, 22,  9, 6, 0.18f, 0.04f, -20,  2, -0.56f, 18, 0.00f, 0.00f,  0.00f, 6 }, // 25: Ворчливое недовольство
  { 34, 21,  9, 6, 0.20f, 0.06f, -25,  3, -0.75f, 18, 0.22f, 0.00f,  0.04f, 6 }, // 26: Сердитый рык
  { 34, 23, 10, 7, 0.10f, 0.08f, -14,  1,  0.72f, 20, 0.00f, 0.40f, -0.20f, 1 }, // 27: Озорная ухмылка
  { 34, 24, 10, 6, 0.00f, 0.04f,  10, -1,  0.65f, 18, 0.20f, 0.85f,  0.06f, 3 }, // 28: Косые глаза в кучку
  { 35, 25, 11, 5, 0.00f, 0.00f,  14, -3,  0.55f, 20, 0.45f, 0.40f,  0.30f, 2 }, // 29: Безумные глаза
  { 33, 22,  9, 6, 0.20f, 0.06f,  18,  2, -0.35f, 18, 0.00f, 0.15f,  0.05f, 5 }, // 30: Тошнота
  { 33, 21,  9, 6, 0.24f, 0.00f,   0,  1, -0.10f, 16, 0.00f, 0.00f,  0.00f, 7 }, // 31: Скука
  { 37, 25, 12, 0, 0.00f, 0.08f,   8, -3,  0.90f, 22, 0.35f, 0.80f,  0.00f, 2 }, // 32: Жадность ($)
  { 34, 18,  8, 0, 0.20f, 0.32f,  15, -2,  0.00f, 16, 0.75f, 0.50f,  0.00f, 4 }, // 33: Чихание
  { 34, 24, 11, 7, 0.00f, 0.06f,   7, -2,  0.55f, 20, 0.00f, 0.65f,  0.00f, 1 }, // 34: Показывание языка
  { 34, 22, 10, 7, 0.08f, 0.12f,   9, -2,  0.40f, 12, 0.00f, 1.00f,  0.00f, 1 }  // 35: Губы уточкой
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
int kBlinkRepeats = 0;
unsigned long kNextBlinkTime = 0;

float kSleepAmt = 0.0f, kLaughTearAmt = 0.0f, kCryAmt = 0.0f, kCrossAmt = 0.0f, kCrazyAmt = 0.0f;
float kSickAmt = 0.0f, kBoredAmt = 0.0f, kGreedAmt = 0.0f, kSneezeAmt = 0.0f, kTongueAmt = 0.0f, kDuckAmt = 0.0f;
float kSingMouth = 0.0f;

int kEmotionBag[TOTAL_EMOTIONS], kEmotionBagPos = 99, kLastEmotion = -1;
FaceParams readEmotionProgmem(int idx) {
  FaceParams p;
  memcpy_P(&p, &emotions[constrain(idx, 0, TOTAL_EMOTIONS - 1)], sizeof(FaceParams));
  return p;
}

int getNextKawaiiEmotion(bool nightOnly) {
  if (nightOnly) {
    const int nightPool[5] = { 0, 3, 4, 5, 31 };
    int pick = nightPool[random(0, 5)];
    if (pick == kLastEmotion) pick = nightPool[(random(1, 5)) % 5];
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
    case 1: playNote(523, 65); playNote(659, 65); playNote(784, 75); playNote(1047, 130); break;
    case 2: playNote(784, 55); playNote(988, 55); playNote(1175, 60); playNote(1568, 70); playNote(2093, 120); break;
    case 3: playNote(392, 75); playNote(523, 85); playNote(740, 120); break;
    case 4: playNote(587, 65); playNote(1319, 85); playNote(880, 95); break;
    case 5: playNote(494, 95); playNote(440, 95); playNote(370, 105); playNote(294, 160); break;
    case 6: playNote(196, 65); playNote(165, 65); playNote(185, 65); playNote(147, 140); break;
    case 7: playNote(659, 95); playNote(554, 95); playNote(440, 105); playNote(330, 115); playNote(247, 170); break;
    default: playNote(440, 70); playNote(587, 105); break;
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
  morphDurationMs = max(450UL, durationMs);
  morphProgress = 0.0f;
  nextKawaiiEmotionTime = millis() + random(10000, 14000);
  if (withVoice) playKawaiiVoiceGroup(targetFace.voiceGrp);
}

float kSmoothstep(float t) { t = constrain(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }
float kLerp(float a, float b, float t) { return a + (b - a) * t; }

void drawKawaiiOledEye(int cx, int cy, float w, float h, float r, float pupilR,
                       float topLid, float botLid, float browAng, float browOff,
                       bool isLeft, int browStyle, float scaleMul, float extraPX, float extraPY) {
  unsigned long now = millis();
  int iw = (int)(w * scaleMul);
  int ih = (int)max(4.0f, (h * scaleMul) * (1.0f - kBlinkVal * 0.92f));
  int ir = min((int)(r * scaleMul), min(iw / 2, ih / 2));

  int x0 = cx - iw / 2;
  int y0 = cy - ih / 2;

  display.fillRoundRect(x0, y0, iw, ih, ir, C_WHITE);

  int lidDrop = (int)(ih * topLid);
  int botRise = (int)(ih * botLid);

  if (pupilR > 1.8f && ih > 10) {
    int openCenterY = cy + (lidDrop - botRise) / 2;
    int maxOffX = max(2, iw / 2 - (int)(pupilR * scaleMul) - 2);
    int maxOffY = max(1, (ih - lidDrop - botRise) / 2 - (int)(pupilR * scaleMul) - 1);
    int px = cx + constrain((int)(kLookX * 0.95f + extraPX), -maxOffX, maxOffX);
    int py = openCenterY + constrain((int)(kLookY * 0.85f + extraPY), -maxOffY, maxOffY);
    float pulseP = 1.0f + sinf(now / 420.0f) * 0.08f;
    int pr = (int)min(pupilR * scaleMul * pulseP, (float)(min(iw, ih) / 2 - 2));

    display.fillCircle(px, py, pr, C_BG);
    int b1 = max(2, pr / 3);
    int glintShift = (int)(sinf(now / 360.0f) * 1.2f);
    display.fillCircle(px - pr / 3 - 1 + glintShift, py - pr / 3 - 1, b1, C_WHITE);
    if (pr >= 6) {
      display.fillCircle(px + pr / 3 + 1, py + pr / 3 + 1 - glintShift, 1, C_WHITE);
    }
  }

  float rad = (isLeft ? browAng : -browAng) * PI / 180.0f;
  int tilt = (int)(tanf(rad) * (iw / 2));

  if (lidDrop > 0 || abs(tilt) > 1) {
    int yBase = y0 + lidDrop;
    display.fillRect(x0 - 2, 16, iw + 4, max(0, yBase - 16), C_BG);
    if (tilt > 0) {
      display.fillTriangle(x0 - 2, yBase, x0 + iw + 2, yBase, x0 + iw + 2, yBase + tilt, C_BG);
    } else if (tilt < 0) {
      display.fillTriangle(x0 - 2, yBase, x0 + iw + 2, yBase, x0 - 2, yBase - tilt, C_BG);
    }
    display.drawLine(x0 + 1, yBase - (tilt < 0 ? tilt : 0), x0 + iw - 1, yBase + (tilt > 0 ? tilt : 0), C_WHITE);
  }

  // Мягкое нижнее веко без вылезающих за пределы глаза белых кругов («оправы очков»)
  if (botRise > 1) {
    int arcY = y0 + ih + iw / 2 - botRise;
    display.fillCircle(cx, arcY, iw / 2 + 1, C_BG);
  }

  int browBob = (int)(sinf(now / 480.0f + (isLeft ? 0.0f : 0.6f)) * 1.2f) + (int)(kLookY * 0.25f);
  int by = constrain(8 + (int)browOff + browBob, 3, 12);
  int bxStart = x0 + 2;
  int bxEnd   = x0 + iw - 2;
  int bw      = bxEnd - bxStart;

  if (browStyle == 1) {
    for (int dx = 0; dx <= bw; dx++) {
      float norm = (float)(dx - bw / 2) / (float)max(1, bw / 2);
      int archY = by - (int)((1.0f - norm * norm) * 4.0f);
      display.fillRect(bxStart + dx, archY, 1, 2, C_WHITE);
    }
  } else if (browStyle == 2) {
    for (int dx = 0; dx <= bw; dx++) {
      float norm = (float)dx / (float)max(1, bw);
      int waveY = by - 1 + (int)(sinf(norm * PI * (isLeft ? 1.4f : -1.4f)) * 2.5f);
      display.fillRect(bxStart + dx, waveY, 1, 2, C_WHITE);
    }
  } else if (browStyle == 3) {
    int innerHigh = isLeft ? -3 : 3;
    display.drawLine(bxStart, by - innerHigh, bxEnd, by + innerHigh, C_WHITE);
    display.drawLine(bxStart, by - innerHigh + 1, bxEnd, by + innerHigh + 1, C_WHITE);
  } else if (browStyle == 4) {
    int innerDrop = isLeft ? 4 : -4;
    display.drawLine(bxStart, by - innerDrop, bxEnd, by + innerDrop, C_WHITE);
    display.drawLine(bxStart, by - innerDrop + 1, bxEnd, by + innerDrop + 1, C_WHITE);
  } else {
    int bTilt = constrain(tilt / 3, -3, 3);
    display.drawLine(bxStart, by - bTilt, bxEnd, by + bTilt, C_WHITE);
    display.drawLine(bxStart, by - bTilt + 1, bxEnd, by + bTilt + 1, C_WHITE);
  }
}
void drawKawaiiMorphPage() {
  unsigned long now = millis();
  if (!kawaiiFaceInit) {
    curFace = readEmotionProgmem(0);
    startFace = curFace;
    targetFace = curFace;
    nextKawaiiEmotionTime = now + 10000UL;
    kawaiiFaceInit = true;
  }

  extern uint16_t sqCurrentFreq;
  extern bool sqIsLongMelody;
  bool isSinging = (sqIsLongMelody && sqCurrentFreq > 0);
  float targetSing = 0.0f;
  if (isSinging) {
    targetSing = constrain(0.35f + ((float)sqCurrentFreq - 300.0f) / 1100.0f, 0.35f, 1.0f);
  }
  kSingMouth += (targetSing - kSingMouth) * 0.38f;

  if (!sqIsLongMelody && now > nextKawaiiEmotionTime) {
    setNextEmotion(getNextKawaiiEmotion(isSilentNightTime()), false, 1500UL);
    nextKawaiiEmotionTime = now + random(10000, 14000);
  }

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
    }
  }

  kSleepAmt     += (((curEmotionIdx == 5)  ? 1.0f : 0.0f) - kSleepAmt)     * 0.12f;
  kLaughTearAmt += (((curEmotionIdx == 9)  ? 1.0f : 0.0f) - kLaughTearAmt) * 0.12f;
  kCryAmt       += (((curEmotionIdx == 19) ? 1.0f : 0.0f) - kCryAmt)       * 0.12f;
  kCrossAmt     += (((curEmotionIdx == 28) ? 1.0f : 0.0f) - kCrossAmt)     * 0.12f;
  kCrazyAmt     += (((curEmotionIdx == 29) ? 1.0f : 0.0f) - kCrazyAmt)     * 0.12f;
  kSickAmt      += (((curEmotionIdx == 30) ? 1.0f : 0.0f) - kSickAmt)      * 0.12f;
  kBoredAmt     += (((curEmotionIdx == 31) ? 1.0f : 0.0f) - kBoredAmt)     * 0.12f;
  kGreedAmt     += (((curEmotionIdx == 32) ? 1.0f : 0.0f) - kGreedAmt)     * 0.12f;
  kSneezeAmt    += (((curEmotionIdx == 33) ? 1.0f : 0.0f) - kSneezeAmt)    * 0.14f;
  kTongueAmt    += (((curEmotionIdx == 34) ? 1.0f : 0.0f) - kTongueAmt)    * 0.14f;
  kDuckAmt      += (((curEmotionIdx == 35) ? 1.0f : 0.0f) - kDuckAmt)      * 0.14f;

  float breathSpeed = sqIsLongMelody ? 220.0f : ((kSleepAmt > 0.3f) ? 550.0f : 650.0f);
  float breathY = sinf(now / breathSpeed) * (2.2f + kSleepAmt * 1.2f + (sqIsLongMelody ? 1.2f : 0.0f));
  float headSwayX = sinf(now / 1100.0f) * (2.5f * (1.0f - kSleepAmt)) + kLookX * 0.35f;
  int sickShakeX = (kSickAmt > 0.35f) ? (((now / 90) % 2 == 0) ? -1 : 1) : 0;

  if (now > kNextLookTime) {
    if (kBoredAmt > 0.4f) {
      kTargetLookX = (random(0, 2) == 0) ? -8.0f : 8.0f;
      kTargetLookY = -3.0f;
    } else {
      kTargetLookX = random(-10, 11);
      kTargetLookY = random(-6, 7);
    }
    kNextLookTime = now + random(1100, 2400);
  }
  kLookX += (kTargetLookX - kLookX) * 0.18f;
  kLookY += (kTargetLookY - kLookY) * 0.18f;

  if (!kIsBlinking && kSleepAmt < 0.4f && now > kNextBlinkTime) {
    kIsBlinking = true;
    kBlinkClosing = true;
    kBlinkRepeats = (random(0, 4) == 0) ? 1 : 0;
  }
  if (kIsBlinking) {
    if (kBlinkClosing) {
      kBlinkVal += 0.28f;
      if (kBlinkVal >= 1.0f) { kBlinkVal = 1.0f; kBlinkClosing = false; }
    } else {
      kBlinkVal -= 0.24f;
      if (kBlinkVal <= 0.0f) {
        kBlinkVal = 0.0f;
        if (kBlinkRepeats > 0) {
          kBlinkRepeats--;
          kBlinkClosing = true;
        } else {
          kIsBlinking = false;
          kNextBlinkTime = now + random(1600, 3400);
        }
      }
    }
  }
  int browStyle = 0;
  uint8_t vg = targetFace.voiceGrp;
  if (sqIsLongMelody)          browStyle = 1;
  else if (vg == 1 || vg == 2) browStyle = 1;
  else if (vg == 3 || vg == 4) browStyle = 2;
  else if (vg == 5 || vg == 7) browStyle = 3;
  else if (vg == 6)            browStyle = 4;

  int eyeY = 31 + (int)breathY;
  int leftEyeX  = 31 + (int)headSwayX + sickShakeX;
  int rightEyeX = 97 + (int)headSwayX + sickShakeX;

  float leftH  = curFace.eyeH * (1.0f + curFace.asym);
  float rightH = curFace.eyeH * (1.0f - curFace.asym);

  float leftScale  = 1.0f + kCrazyAmt * 0.18f;
  float rightScale = 1.0f - kCrazyAmt * 0.18f;
  float leftPX  =  kCrossAmt * 9.0f + kCrazyAmt * sinf(now / 150.0f) * 6.0f;
  float rightPX = -kCrossAmt * 9.0f - kCrazyAmt * cosf(now / 140.0f) * 5.0f;
  float leftPY  =  kCrossAmt * sinf(now / 230.0f) * 3.0f + kCrazyAmt * cosf(now / 130.0f) * 4.0f;
  float rightPY = -kCrossAmt * sinf(now / 230.0f) * 3.0f - kCrazyAmt * sinf(now / 160.0f) * 4.0f;

  if (kTongueAmt > 0.45f) {
    for (int t = 0; t < 3; t++) {
      display.drawLine(leftEyeX - 14, eyeY - 7 + t, leftEyeX + 10, eyeY + t, C_WHITE);
      display.drawLine(leftEyeX + 10, eyeY + t, leftEyeX - 14, eyeY + 7 + t, C_WHITE);
    }
  } else {
    drawKawaiiOledEye(leftEyeX, eyeY, curFace.eyeW, leftH, curFace.eyeR, curFace.pupilR,
                      curFace.topLid, curFace.botLid, curFace.browAngle, curFace.browOffset,
                      true, browStyle, leftScale, leftPX, leftPY);
  }

  drawKawaiiOledEye(rightEyeX, eyeY, curFace.eyeW, rightH, curFace.eyeR, curFace.pupilR,
                    curFace.topLid, curFace.botLid, curFace.browAngle, curFace.browOffset,
                    false, browStyle, rightScale, rightPX, rightPY);

  if (kGreedAmt > 0.35f) {
    int hop = abs((int)(sinf(now / 150.0f) * 2.0f));
    for (int i = 0; i < 2; i++) {
      int gx = (i == 0) ? leftEyeX : rightEyeX;
      int gy = eyeY - hop;
      display.drawFastVLine(gx, gy - 7, 15, C_BG);
      display.drawFastHLine(gx - 3, gy - 5, 7, C_BG);
      display.drawFastVLine(gx - 3, gy - 5, 5, C_BG);
      display.drawFastHLine(gx - 3, gy, 7, C_BG);
      display.drawFastVLine(gx + 3, gy, 5, C_BG);
      display.drawFastHLine(gx - 3, gy + 5, 7, C_BG);
    }
  }

  if (kSickAmt > 0.35f) {
    int puff = (int)(sinf(now / 210.0f) * 2.0f);
    display.drawCircle(11 + (int)headSwayX + sickShakeX, 49, 5 + puff, C_WHITE);
    display.drawCircle(117 + (int)headSwayX + sickShakeX, 49, 5 - puff, C_WHITE);
    int sp = (now / 180) % 4;
    display.drawPixel(58 + sp, 6, C_WHITE);
    display.drawPixel(68 - sp, 8, C_WHITE);
    display.drawPixel(63, 4 + (sp % 2), C_WHITE);
  }

  if (kSneezeAmt > 0.35f) {
    int sp = (now / 90) % 10;
    display.fillCircle(44 - sp, 52 + sp / 3, 1, C_WHITE);
    display.fillCircle(84 + sp, 52 + sp / 3, 1, C_WHITE);
    display.drawPixel(48 - sp, 47, C_WHITE);
    display.drawPixel(80 + sp, 47, C_WHITE);
  }

  if (curFace.blush > 0.35f && kSickAmt < 0.35f) {
    int blushShift = (int)(headSwayX * 0.8f);
    int blushY = 50 + (int)(breathY * 0.4f);
    for (int s = 0; s < 3; s++) {
      display.drawLine(6 + s * 4 + blushShift, blushY, 9 + s * 4 + blushShift, blushY - 3, C_WHITE);
      display.drawLine(112 + s * 4 + blushShift, blushY, 115 + s * 4 + blushShift, blushY - 3, C_WHITE);
    }
  }

  if (kCryAmt > 0.25f) {
    int dropOff = (now / 95) % 8;
    for (int y = 40 + dropOff; y < 61; y += 8) {
      display.fillRect(leftEyeX - 10, y, 2, 4, C_WHITE);
      display.fillRect(rightEyeX + 8, y, 2, 4, C_WHITE);
    }
  }
  if (kLaughTearAmt > 0.25f) {
    int sp = (now / 110) % 7;
    display.fillCircle(10 - sp, 36 + sp / 2, 1, C_WHITE);
    display.fillCircle(118 + sp, 36 + sp / 2, 1, C_WHITE);
  }

  int mx = 64 + (int)headSwayX + sickShakeX + (int)(kLookX * 0.35f * (1.0f - kSleepAmt));
  int my = 57 + (int)(breathY * 0.4f);
  int mw = (int)(curFace.mouthWidth + sinf(now / 520.0f) * 1.5f);
  int curve = (int)(curFace.mouthCurve * 4.5f);
  float snoreOpen = kSleepAmt * (0.35f + 0.35f * sinf(now / 550.0f));
  float idleMurmur = (kSleepAmt < 0.2f && curFace.mouthOpen < 0.1f) ? max(0.0f, sinf(now / 380.0f) * 0.18f) : 0.0f;
  float effectiveOpen = max(curFace.mouthOpen, max(snoreOpen, max(kSingMouth, idleMurmur)));
  int openH = (int)(effectiveOpen * 8.0f);

  if (kDuckAmt > 0.45f && kSingMouth < 0.2f) {
    display.drawCircle(mx, my - 3, 3, C_WHITE);
    display.drawCircle(mx, my + 2, 3, C_WHITE);
    display.fillRect(mx - 4, my - 6, 4, 12, C_BG);
    int hx = mx + 10 + ((now / 110) % 16);
    int hy = my - 2 - (int)(sinf(now / 180.0f) * 2.0f);
    display.fillCircle(hx - 1, hy, 1, C_WHITE);
    display.fillCircle(hx + 1, hy, 1, C_WHITE);
    display.drawPixel(hx, hy + 1, C_WHITE);
  } else if (kTongueAmt > 0.45f && kSingMouth < 0.2f) {
    int wag = (int)(sinf(now / 160.0f) * 2.5f);
    display.drawFastHLine(mx - 10, my - 3, 20, C_WHITE);
    display.fillRoundRect(mx - 5 + wag, my - 3, 10, 9, 4, C_WHITE);
    display.drawFastVLine(mx + wag, my - 1, 5, C_BG);
  } else if (openH > 2) {
    int rw = max(7, (mw * 2) / 3);
    if (kSingMouth > 0.25f) {
      rw = 7 + (int)(kSingMouth * 7.0f);
    }
    display.drawRoundRect(mx - rw / 2, my - openH / 2, rw, openH, openH / 2, C_WHITE);
  } else {
    for (int dx = -mw / 2; dx <= mw / 2; dx++) {
      float norm = (float)dx / (float)max(1, mw / 2);
      float wShape = (curFace.mouthCurve > 0.35f) ? (1.0f - fabsf(norm)) * fabsf(norm) * 2.4f : (1.0f - norm * norm);
      int dy = (int)(wShape * curve);
      if (kSickAmt > 0.35f) {
        dy += (int)(sinf(norm * 6.0f + now / 120.0f) * 2.0f);
      }
      display.fillRect(mx + dx, my + dy, 1, 2, C_WHITE);
    }
  }

  if (sqIsLongMelody) {
    int nStep = (now / 140) % 8;
    int nx1 = 58 + (int)(sinf(now / 220.0f) * 3.0f);
    int ny1 = 11 - nStep;
    display.fillCircle(nx1, ny1, 2, C_WHITE);
    display.drawFastVLine(nx1 + 2, ny1 - 5, 5, C_WHITE);
    display.drawLine(nx1 + 2, ny1 - 5, nx1 + 4, ny1 - 3, C_WHITE);

    int nx2 = 70 - (int)(cosf(now / 250.0f) * 3.0f);
    int ny2 = 11 - ((nStep + 4) % 8);
    display.fillCircle(nx2, ny2, 1, C_WHITE);
    display.drawFastVLine(nx2 + 1, ny2 - 4, 4, C_WHITE);
  }

  if (kSleepAmt > 0.15f && !sqIsLongMelody) {
    float bCycle = 0.5f + 0.5f * sinf(now / 550.0f);
    int bubR = (int)(kSleepAmt * (4.0f + bCycle * 6.0f));
    if (bubR >= 2) {
      int bx = mx + 5 + bubR / 2;
      int by = my - 6;
      display.fillCircle(bx, by, bubR, C_BG);
      display.drawCircle(bx, by, bubR, C_WHITE);
      if (bubR >= 5) display.drawPixel(bx - bubR / 2, by - bubR / 2, C_WHITE);
    }
    display.setFont(NULL);
    display.setTextSize(1);
    display.setTextColor(C_WHITE);
    int zOff = (now / 350) % 4;
    display.setCursor(112, 8 - zOff);
    display.print("zZ");
  }
}
// === КОНЕЦ БЛОКА 11В ===


// =========================================================================
// БЛОК 12А ИЗ 20: ЧАСЫ И МИРОВОЕ ВРЕМЯ (ЭКРАН 1, OLED 128x64)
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
    u8g2_for_adafruit_gfx.print("13:37 // KOTOBOT");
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
  time_t mskTime = now + 3 * 3600;
  time_t tokTime = now + 9 * 3600;
  gmtime_r(&mskTime, &mskTm);
  gmtime_r(&tokTime, &tokTm);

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
// === КОНЕЦ БЛОКА 12А ===

// =========================================================================
// БЛОК 12Б ИЗ 20: ПОГОДА (ПОДЭКРАНЫ 1-3: ТЕКУЩАЯ, МЕТЕОСТАНЦИЯ, 3 ДНЯ)
// =========================================================================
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
// === КОНЕЦ БЛОКА 12Б ===
// =========================================================================
// БЛОК 12В ИЗ 20: ПОГОДА (ПОДЭКРАНЫ 4-5: ВОЗДУХ/УФ И МАГНИТНЫЕ БУРИ)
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

  for (int b = 1; b <= 9; b++) {
    int bx = 6 + (b - 1) * 13;
    int bh = 5 + b * 2;
    if (b <= kpInt) display.fillRect(bx, 49 - bh, 10, bh, C_WHITE);
    else            display.drawRect(bx, 49 - bh, 10, bh, C_WHITE);
  }

  display.drawFastHLine(2, 52, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(4, 62);
  u8g2_for_adafruit_gfx.print("1т:погода 2т:обнов.");
}
// === КОНЕЦ БЛОКА 12В ===
// =========================================================================
// БЛОК 13А ИЗ 20: ЖИВАЯ ОТКРЫТКА — УПРАВЛЕНИЕ, НЕБО И ОСАДКИ (V8.4)
// =========================================================================
int postcardSeason = 0;         // 0: Зима, 1: Весна, 2: Лето, 3: Осень
int postcardStory  = 0;         // 0..2 внутри каждого сезона (всего 12 сцен)
int postcardNightOverride = -1; // -1: авто по часам, 0: день, 1: ночь
unsigned long postcardStartTime = 0;
bool postcardInitialized = false;
bool postcardDoneSoundPlayed = false;
int penX = 64, penY = 36;

int cardBag[12], cardBagPos = 99, lastCardId = -1;
int getNextUniquePostcardId() {
  if (cardBagPos >= 12) {
    for (int i = 0; i < 12; i++) cardBag[i] = i;
    for (int i = 11; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = cardBag[i]; cardBag[i] = cardBag[j]; cardBag[j] = tmp;
    }
    if (cardBag[0] == lastCardId) {
      int tmp = cardBag[0]; cardBag[0] = cardBag[11]; cardBag[11] = tmp;
    }
    cardBagPos = 0;
  }
  lastCardId = cardBag[cardBagPos++];
  return lastCardId;
}

bool isPostcardNightNow() {
  if (postcardNightOverride == 0) return false;
  if (postcardNightOverride == 1) return true;
  struct tm t;
  if (!getFastLocalTime(&t)) return false;
  return (t.tm_hour >= 21 || t.tm_hour < 7);
}

void startLivePostcard(int seasonIdx, bool randomStory) {
  if (randomStory) {
    int id = getNextUniquePostcardId();
    postcardSeason = id / 3;
    postcardStory  = id % 3;
  } else {
    postcardSeason = (seasonIdx + 4) % 4;
    postcardStory  = 0;
  }
  postcardNightOverride = -1;
  postcardStartTime = millis();
  postcardInitialized = true;
  postcardDoneSoundPlayed = false;
  penX = 10; penY = 20;
}

void exitLivePostcardCleanup() {
  display.invertDisplay(false);
  postcardInitialized = false;
  postcardNightOverride = -1;
}

void drawArtistPenCursor(int x, int y) {
  x = constrain(x, 3, 122);
  y = constrain(y, 18, 60);
  display.drawLine(x, y, x + 4, y - 4, C_WHITE);
  display.drawLine(x + 1, y, x + 5, y - 4, C_WHITE);
  display.drawPixel(x, y, C_WHITE);
}

// Объёмная тучка с живым снегом (mode=1) или дождём (mode=2) строго под ней
void drawWeatherCloud(int cx, int cy, int mode, unsigned long elapsed) {
  display.fillCircle(cx, cy, 3, C_WHITE);
  display.fillCircle(cx + 4, cy - 2, 4, C_WHITE);
  display.fillCircle(cx + 9, cy, 3, C_WHITE);
  display.fillRect(cx - 2, cy + 1, 14, 3, C_BG);
  display.drawFastHLine(cx - 2, cy + 1, 14, C_WHITE);

  if (mode == 1) {
    for (int i = 0; i < 4; i++) {
      int sx = cx + i * 3 + (int)(sin(elapsed / 300.0f + i) * 1.5f);
      int sy = cy + 4 + ((i * 5 + (int)(elapsed / 160)) % 17);
      display.drawPixel(sx, sy, C_WHITE);
    }
  } else if (mode == 2) {
    for (int i = 0; i < 4; i++) {
      int rx = cx + 1 + i * 3;
      int ry = cy + 4 + ((i * 6 + (int)(elapsed / 110)) % 16);
      display.drawLine(rx, ry, rx - 1, ry + 2, C_WHITE);
    }
  }
}

void drawPostcardBaseAndSky(int step, bool isNight, unsigned long now) {
  unsigned long elapsed = now - postcardStartTime;

  // Рамка холста Y = 16..63
  int fw = map(min(step, 12), 0, 12, 0, 126);
  display.drawFastHLine(1, 16, fw, C_WHITE);
  display.drawFastHLine(127 - fw, 63, fw, C_WHITE);
  penX = 1 + fw; penY = 16;

  if (step >= 6) {
    int fh = map(min(step, 18), 6, 18, 0, 47);
    display.drawFastVLine(1, 16, fh, C_WHITE);
    display.drawFastVLine(126, 63 - fh, fh, C_WHITE);
    penX = 126; penY = 63 - fh;
  }

  // Линия земли Y = 53
  if (step >= 14) {
    int lim = map(min(step, 32), 14, 32, 3, 124);
    for (int x = 3; x <= lim; x++) {
      int hy = 53 - (int)(sin(x * 0.05f) * 1.5f);
      display.drawPixel(x, hy, C_WHITE);
    }
    penX = lim; penY = 53;
  }

  // Зона неба Y = 18..24
  if (step < 20) return;
  if (isNight) {
    display.fillCircle(14, 21, 3, C_WHITE);
    if (step >= 25) display.fillCircle(16, 20, 2, C_BG);
    if (step >= 30) {
      display.drawPixel(36, 19, C_WHITE);
      display.drawPixel(78, 21, C_WHITE);
      display.drawPixel(118, 19, C_WHITE);
      int tw = ((elapsed / 450) % 2 == 0) ? 2 : 1;
      display.drawFastHLine(56 - tw, 19, tw * 2 + 1, C_WHITE);
      display.drawFastVLine(56, 19 - tw, tw * 2 + 1, C_WHITE);
    }
    penX = 56; penY = 19;
  } else {
    bool hasSun = !(postcardSeason == 3 && postcardStory == 1);
    if (hasSun) {
      int rSun = map(min(step, 32), 20, 32, 1, 3);
      display.fillCircle(114, 21, rSun, C_WHITE);
      if (step >= 32) {
        float rotAng = elapsed / 1400.0f;
        for (int a = 0; a < 8; a++) {
          float rad = rotAng + a * (PI / 4.0f);
          display.drawLine(114 + (int)(cos(rad) * 5), 21 + (int)(sin(rad) * 5),
                           114 + (int)(cos(rad) * 7), 21 + (int)(sin(rad) * 7), C_WHITE);
        }
      }
      penX = 114; penY = 21;
    }
  }
}
// === КОНЕЦ БЛОКА 13А ===
// =========================================================================
// БЛОК 13Б ИЗ 20: ЖИВАЯ ОТКРЫТКА — ЗИМА И ВЕСНА (ДЕТАЛЬНЫЕ СЦЕНЫ V8.4)
// =========================================================================
void drawPostcardWinterSpring(int step, bool isNight, unsigned long now) {
  unsigned long elapsed = now - postcardStartTime;

  if (postcardSeason == 0) {
    // --- ЗИМА ---
    if (postcardStory == 0) {
      // Сюжет 0: Сугробы, две ёлки (X=16 и X=116), тучка со снегом (X=46) и избушка с дымом (X=76..106)
      int th = map(min(step, 56), 45, 56, 2, 20);
      display.fillRect(14, 51, 4, 3, C_WHITE);
      for (int l = 0; l < 4; l++) {
        int ly = 51 - l * 5;
        if (51 - ly <= th) {
          int w = 9 - l * 2;
          display.fillTriangle(16, ly - 6, 16 - w, ly, 16 + w, ly, C_WHITE);
        }
      }
      // Сугроб у подножия и маленькая ёлочка справа (X=116)
      display.drawFastHLine(6, 56, 18, C_WHITE);
      if (step >= 54) {
        display.fillRect(115, 51, 2, 3, C_WHITE);
        display.fillTriangle(116, 42, 111, 51, 121, 51, C_WHITE);
        display.fillTriangle(116, 37, 112, 45, 120, 45, C_WHITE);
      }
      if (step >= 56) {
        int cx = 44 + (int)(sin(elapsed / 1200.0f) * 5.0f);
        drawWeatherCloud(cx, 21, 1, elapsed);
      }
      if (step >= 66) {
        display.drawRect(76, 41, 30, 13, C_WHITE);
        display.drawFastHLine(76, 46, 30, C_WHITE);
        display.drawTriangle(73, 41, 91, 30, 109, 41, C_WHITE);
        display.drawLine(74, 40, 91, 29, C_WHITE); // Шапка снега на крыше
        if (isNight) display.fillRect(81, 44, 6, 5, C_WHITE);
        else         { display.drawRect(81, 44, 6, 5, C_WHITE); display.drawFastVLine(84, 44, 5, C_WHITE); }
        display.drawRect(94, 45, 6, 9, C_WHITE);
        display.fillRect(99, 31, 4, 7, C_WHITE);
        penX = 91; penY = 34;
      }
      if (step >= 78) {
        int sm = (elapsed / 320) % 5;
        int drift = (int)(sin(elapsed / 350.0f) * 2.0f);
        display.drawCircle(101 + drift, 28 - sm, 1, C_WHITE);
        display.drawCircle(103 - drift, 24 - sm, 2, C_WHITE);
      }
    } else if (postcardStory == 1) {
      // Сюжет 1: Горы (Y=28..53), северное сияние в небе и заснеженные ели на переднем плане
      if (step >= 46) {
        display.drawTriangle(8, 53, 34, 30, 60, 53, C_WHITE);
        display.drawLine(34, 30, 38, 53, C_WHITE);
        display.fillTriangle(30, 34, 34, 30, 39, 35, C_WHITE);

        display.drawTriangle(52, 53, 86, 28, 120, 53, C_WHITE);
        display.drawLine(86, 28, 82, 53, C_WHITE);
        display.fillTriangle(80, 33, 86, 28, 92, 34, C_WHITE);
        penX = 86; penY = 28;
      }
      if (step >= 58) {
        // Силуэты двух елей на переднем плане у подножия гор (X=16 и X=108)
        display.fillTriangle(16, 43, 11, 53, 21, 53, C_WHITE);
        display.fillTriangle(16, 38, 12, 46, 20, 46, C_WHITE);
        display.fillTriangle(108, 44, 103, 53, 113, 53, C_WHITE);
        display.fillTriangle(108, 39, 104, 47, 112, 47, C_WHITE);
      }
      if (step >= 64) {
        for (int x = 28; x < 104; x += 3) {
          int wy = 18 + (int)(sin(x * 0.1f + elapsed / 380.0f) * 1.5f);
          int wh = 2 + abs((int)(cos(x * 0.14f - elapsed / 320.0f) * 3.0f));
          display.drawFastVLine(x, wy, wh, C_WHITE);
        }
        penX = 68; penY = 20;
      }
    } else {
      // Сюжет 2: Заснеженный куст (X=12), мостик над замёрзшей речкой (X=24..74), тучка и фонарь (X=98)
      if (step >= 48) {
        // Куст на левом берегу
        display.drawCircle(11, 50, 4, C_WHITE);
        display.drawCircle(16, 51, 3, C_WHITE);
        // Мостик
        for (int x = 24; x <= 74; x += 2) {
          int ay = 51 - (int)(sin((x - 24) * PI / 50.0f) * 7.0f);
          display.drawPixel(x, ay, C_WHITE);
          display.drawPixel(x, ay - 5, C_WHITE);
          if (x % 8 == 0) display.drawFastVLine(x, ay - 5, 5, C_WHITE);
        }
        // Замёрзшая речка и блики льда под мостиком
        display.drawLine(34, 53, 26, 61, C_WHITE);
        display.drawLine(64, 53, 56, 61, C_WHITE);
        display.drawFastHLine(36, 57, 12, C_WHITE);
        drawWeatherCloud(44, 21, 1, elapsed);
        penX = 50; penY = 43;
      }
      if (step >= 64) {
        display.drawFastVLine(98, 30, 23, C_WHITE);
        display.drawFastVLine(99, 30, 23, C_WHITE);
        display.drawFastHLine(94, 53, 10, C_WHITE);
        display.drawRect(94, 26, 9, 5, C_WHITE);
        display.drawTriangle(93, 26, 98, 22, 104, 26, C_WHITE);
        display.fillRect(97, 28, 3, 2, C_WHITE);
        if ((elapsed / 400) % 2 == 0) display.drawCircle(98, 28, 7, C_WHITE);
        penX = 98; penY = 28;
      }
    }
  } else {
    // --- ВЕСНА ---
    if (postcardStory == 0) {
      // Сюжет 0: Дерево (X=20), тучка с весенним дождиком (X=56), ручей с камышами, кораблик и бабочка
      int th = map(min(step, 56), 45, 56, 2, 15);
      display.fillRect(18, 53 - th, 5, th, C_WHITE);
      if (step >= 58) {
        display.drawCircle(20, 35, 8, C_WHITE);
        display.drawCircle(13, 38, 5, C_WHITE);
        display.drawCircle(27, 38, 5, C_WHITE);
        display.drawCircle(20, 30, 5, C_WHITE);
        drawWeatherCloud(56, 21, 2, elapsed);
      }
      penX = 20; penY = 35;
      if (step >= 66) {
        display.drawLine(58, 52, 44, 62, C_WHITE);
        display.drawLine(86, 52, 72, 62, C_WHITE);
        // Камыш у левого берега ручья
        display.drawFastVLine(42, 49, 6, C_WHITE);
        display.fillRect(41, 48, 3, 2, C_WHITE);

        int tb = constrain((int)((elapsed - 6600UL) / 1500UL), 0, 8);
        int bx = 71 - tb, by = 52 + tb;
        display.fillTriangle(bx - 6, by, bx + 6, by, bx + 4, by + 3, C_WHITE);
        display.drawTriangle(bx - 6, by, bx + 6, by, bx - 4, by + 3, C_WHITE);
        display.fillTriangle(bx, by - 6, bx, by - 1, bx + 5, by - 1, C_WHITE);
        penX = bx; penY = by;
      }
      if (step >= 78) {
        // Первоцветы и бабочка над ними справа
        display.drawFastVLine(100, 55, 6, C_WHITE); display.fillCircle(102, 55, 2, C_WHITE);
        display.drawFastVLine(110, 56, 5, C_WHITE); display.fillCircle(112, 56, 2, C_WHITE);
        int fx = 104 + (int)(sin(elapsed / 420.0f) * 6.0f);
        int fy = 45 + (int)(cos(elapsed / 280.0f) * 2.0f);
        int w = ((elapsed / 120) % 2 == 0) ? 3 : 1;
        display.fillTriangle(fx, fy, fx - 3, fy - w, fx - 3, fy + w, C_WHITE);
        display.fillTriangle(fx, fy, fx + 3, fy - w, fx + 3, fy + w, C_WHITE);
      }
    } else if (postcardStory == 1) {
      // Сюжет 1: Ветка с листочками (X=6..24), скворечник (X=34), травинки и стая птиц справа (X=72..106)
      if (step >= 48) {
        // Ветка с листочками слева
        display.drawLine(4, 34, 24, 38, C_WHITE);
        display.fillCircle(11, 32, 2, C_WHITE);
        display.fillCircle(18, 34, 2, C_WHITE);
        // Скворечник
        display.drawFastVLine(34, 41, 13, C_WHITE);
        display.drawFastVLine(35, 41, 13, C_WHITE);
        display.drawRect(26, 30, 17, 11, C_WHITE);
        display.drawTriangle(23, 30, 34, 24, 46, 30, C_WHITE);
        display.fillCircle(34, 35, 3, C_WHITE);
        display.drawFastHLine(34, 40, 7, C_WHITE);
        display.fillCircle(40, 37, 2, C_WHITE);
        // Весенние кустики на земле
        display.drawLine(58, 53, 56, 49, C_WHITE); display.drawLine(58, 53, 60, 49, C_WHITE);
        display.drawLine(92, 53, 90, 49, C_WHITE); display.drawLine(92, 53, 94, 49, C_WHITE);
        penX = 34; penY = 31;
      }
      if (step >= 66) {
        int px = 72 + (int)(sin(elapsed / 900.0f) * 10.0f);
        int py = (int)(cos(elapsed / 600.0f) * 2.0f);
        display.drawLine(px, 34 + py, px + 5, 31 + py, C_WHITE); display.drawLine(px + 5, 31 + py, px + 10, 34 + py, C_WHITE);
        display.drawLine(px + 14, 39 - py, px + 19, 36 - py, C_WHITE); display.drawLine(px + 19, 36 - py, px + 24, 39 - py, C_WHITE);
        penX = px; penY = 34;
      }
    } else {
      // Сюжет 2: Тучка с капелькой (X=24), радуга (Y=31..51), тюльпаны и зайчик справа (X=110)
      if (step >= 48) {
        drawWeatherCloud(24, 21, 0, elapsed);
        for (int a = 0; a <= 180; a += 6) {
          float r = a * PI / 180.0f;
          display.drawPixel(64 - (int)(cos(r) * 38), 51 - (int)(sin(r) * 20), C_WHITE);
          display.drawPixel(64 - (int)(cos(r) * 35), 51 - (int)(sin(r) * 17), C_WHITE);
          display.drawPixel(64 - (int)(cos(r) * 32), 51 - (int)(sin(r) * 14), C_WHITE);
        }
        penX = 98; penY = 48;
      }
      if (step >= 66) {
        int sway = (int)(sin(elapsed / 650.0f) * 1.5f);
        for (int k = 0; k < 4; k++) {
          int tx = 38 + k * 15;
          display.drawLine(tx, 61, tx + sway, 53, C_WHITE);
          display.fillTriangle(tx - 3 + sway, 53, tx + 3 + sway, 53, tx + sway, 49, C_WHITE);
        }
        // Маленький зайчик на поляне справа (X=110)
        int hop = ((elapsed / 400) % 2 == 0) ? 1 : 0;
        display.fillCircle(110, 56 - hop, 3, C_WHITE);
        display.fillCircle(108, 52 - hop, 2, C_WHITE);
        display.drawFastVLine(108, 48 - hop, 3, C_WHITE);
        display.drawFastVLine(110, 48 - hop, 3, C_WHITE);
        penX = 110; penY = 53;
      }
    }
  }
}
// === КОНЕЦ БЛОКА 13Б ===
// =========================================================================
// БЛОК 13В (ЧАСТЬ 1) ИЗ 20: ЖИВАЯ ОТКРЫТКА — ЛЕТО (ДЕТАЛЬНЫЕ СЦЕНЫ V8.4)
// =========================================================================
void drawPostcardSummerAutumn(int step, bool isNight, unsigned long now) {
  (void)isNight;
  unsigned long elapsed = now - postcardStartTime;

  if (postcardSeason == 2) {
    // --- ЛЕТО ---
    if (postcardStory == 0) {
      // Сюжет 0: Песчаный мыс с ракушкой и пальмой (X=16), чайка в небе (X=56), яхта на волнах (X=68..106)
      display.drawLine(15, 53, 19, 33, C_WHITE);
      display.drawLine(16, 53, 20, 33, C_WHITE);
      display.drawCircle(9, 52, 2, C_WHITE);
      display.drawFastHLine(24, 56, 8, C_WHITE);
      if (step >= 56) {
        display.drawLine(19, 33, 8, 31, C_WHITE);  display.drawLine(19, 33, 10, 38, C_WHITE);
        display.drawLine(19, 33, 30, 31, C_WHITE); display.drawLine(19, 33, 28, 38, C_WHITE);
        display.drawLine(19, 33, 19, 26, C_WHITE);
        int gx = 56 + (int)(sin(elapsed / 800.0f) * 7.0f);
        int flap = (int)(sin(elapsed / 190.0f) * 2.0f);
        display.drawLine(gx, 21 + flap, gx + 4, 19, C_WHITE);
        display.drawLine(gx + 4, 19, gx + 8, 21 + flap, C_WHITE);
      }
      if (step >= 64) {
        for (int wx = 44; wx < 120; wx += 10) {
          display.drawLine(wx, 54, wx + 5, 52, C_WHITE);
          display.drawLine(wx + 5, 52, wx + 10, 54, C_WHITE);
        }
        int bx = 86 + (int)(sin(elapsed / 950.0f) * 15.0f);
        int by = (int)(cos(elapsed / 450.0f) * 1.5f);
        display.fillTriangle(bx - 11, 49 + by, bx + 11, 49 + by, bx + 7, 53 + by, C_WHITE);
        display.drawFastVLine(bx, 34 + by, 15, C_WHITE);
        display.fillTriangle(bx + 1, 35 + by, bx + 1, 47 + by, bx + 10, 47 + by, C_WHITE);
        display.drawTriangle(bx - 1, 37 + by, bx - 1, 47 + by, bx - 8, 47 + by, C_WHITE);
        penX = bx; penY = 41;
      }
    } else if (postcardStory == 1) {
      // Сюжет 1: Палатка (X=16..52), котик (X=64), костёр с искрами (X=78..94) и лесная сосна справа (X=112)
      if (step >= 48) {
        display.drawTriangle(16, 53, 34, 32, 52, 53, C_WHITE);
        display.fillTriangle(29, 53, 34, 39, 39, 53, C_WHITE);
        display.drawFastVLine(34, 39, 14, C_BG);
        display.drawFastVLine(112, 34, 19, C_WHITE);
        display.drawFastVLine(113, 34, 19, C_WHITE);
        display.fillTriangle(112, 27, 105, 36, 119, 36, C_WHITE);
        display.fillTriangle(112, 33, 106, 42, 118, 42, C_WHITE);
        penX = 34; penY = 32;
      }
      if (step >= 64) {
        int tailWag = (int)(sin(elapsed / 260.0f) * 2.0f);
        display.fillRoundRect(61, 47, 5, 6, 2, C_WHITE);
        display.fillCircle(64, 44, 3, C_WHITE);
        display.drawPixel(62, 40, C_WHITE); display.drawPixel(65, 40, C_WHITE);
        display.drawLine(61, 52, 57, 48 + tailWag, C_WHITE);

        display.drawLine(78, 53, 94, 50, C_WHITE);
        display.drawLine(78, 50, 94, 53, C_WHITE);
        int fh = 7 + (int)(sin(elapsed / 140.0f) * 2.5f);
        display.fillTriangle(81, 50, 91, 50, 86, 50 - fh, C_WHITE);
        display.drawPixel(84, 40 - ((elapsed / 130) % 10), C_WHITE);
        display.drawPixel(89, 38 - ((elapsed / 170) % 10), C_WHITE);
        penX = 86; penY = 43;
      }
    } else {
      // Сюжет 2: Мельница слева (X=24), пологий холм по центру (X=46..74) и воздушный шар справа (X=94)
      if (step >= 48) {
        display.drawTriangle(16, 53, 32, 53, 24, 36, C_WHITE);
        display.drawRect(20, 46, 8, 7, C_WHITE);
        float mAng = elapsed / 550.0f;
        for (int b = 0; b < 4; b++) {
          float a = mAng + b * (PI / 2.0f);
          display.drawLine(24, 38, 24 + (int)(cos(a) * 11), 38 + (int)(sin(a) * 11), C_WHITE);
        }
        for (int hx = 46; hx <= 74; hx += 2) {
          int hy = 53 - (int)(sin((hx - 46) * PI / 28.0f) * 5.0f);
          display.drawPixel(hx, hy, C_WHITE);
        }
        display.drawLine(56, 33, 59, 31, C_WHITE); display.drawLine(59, 31, 62, 33, C_WHITE);
      }
      if (step >= 64) {
        int bx = 94 + (int)(sin(elapsed / 950.0f) * 11.0f);
        int by = 35 + (int)(cos(elapsed / 650.0f) * 2.0f);
        display.drawCircle(bx, by, 8, C_WHITE);
        display.drawFastVLine(bx, by - 8, 16, C_WHITE);
        display.drawCircle(bx, by, 4, C_WHITE);
        display.drawLine(bx - 3, by + 8, bx - 2, by + 12, C_WHITE);
        display.drawLine(bx + 3, by + 8, bx + 2, by + 12, C_WHITE);
        display.fillRect(bx - 3, by + 12, 7, 3, C_WHITE);
        penX = bx; penY = by;
      }
    }
  } else {
// =========================================================================
// БЛОК 13В (ЧАСТЬ 2) ИЗ 20: ЖИВАЯ ОТКРЫТКА — ОСЕНЬ И ГЛАВНЫЙ ЦИКЛ (V8.4)
// =========================================================================
    // --- ОСЕНЬ ---
    if (postcardStory == 0) {
      // Сюжет 0: Белый гриб (X=20) + маленький грибок (X=33), тучка (X=56) и ёжик с яблочком (X=96 -> 48)
      if (step >= 48) {
        display.drawRoundRect(17, 44, 6, 9, 2, C_WHITE);
        display.fillTriangle(10, 44, 30, 44, 20, 35, C_WHITE);
        display.drawFastHLine(12, 44, 16, C_BG);
        display.drawFastVLine(33, 49, 4, C_WHITE);
        display.fillTriangle(29, 49, 37, 49, 33, 45, C_WHITE);
        display.drawLine(7, 53, 5, 49, C_WHITE);
        drawWeatherCloud(54, 21, 0, elapsed);
      }
      if (step >= 64) {
        int hx = constrain(96 - (int)((elapsed - 6400UL) / 160UL), 48, 96);
        bool moving = (hx > 48);
        int bob = moving ? ((elapsed / 120) % 2) : 0;

        display.fillRoundRect(hx - 5, 47 - bob, 14, 6, 3, C_WHITE);
        display.fillTriangle(hx - 5, 48 - bob, hx - 5, 53 - bob, hx - 12, 52 - bob, C_WHITE);
        display.drawPixel(hx - 6, 49 - bob, C_BG);
        display.drawLine(hx - 2, 47 - bob, hx - 4, 43 - bob, C_WHITE);
        display.drawLine(hx + 1, 47 - bob, hx + 1, 42 - bob, C_WHITE);
        display.drawLine(hx + 4, 47 - bob, hx + 6, 42 - bob, C_WHITE);
        display.drawLine(hx + 7, 48 - bob, hx + 10, 44 - bob, C_WHITE);
        display.drawLine(hx + 8, 50 - bob, hx + 11, 48 - bob, C_WHITE);
        display.fillCircle(hx + 3, 43 - bob, 2, C_WHITE);
        display.drawPixel(hx + 4, 40 - bob, C_WHITE);
        int paw = moving ? (((elapsed / 120) % 2) * 2 - 1) : 0;
        display.drawFastVLine(hx - 3 + paw, 53 - bob, 2, C_WHITE);
        display.drawFastVLine(hx + 6 - paw, 53 - bob, 2, C_WHITE);
        penX = hx - 6; penY = 48;
      }
    } else if (postcardStory == 1) {
      // Сюжет 1: Маяк (X=22) + домик смотрителя на скале (X=34..48), тучка с дождиком (X=96) и буёк на волнах
      if (step >= 48) {
        display.fillTriangle(8, 54, 28, 46, 50, 54, C_WHITE);
        display.drawRect(18, 32, 9, 15, C_WHITE);
        display.fillRect(18, 36, 9, 3, C_WHITE);
        display.fillRect(18, 42, 9, 3, C_WHITE);
        display.drawRect(16, 28, 13, 4, C_WHITE);
        display.fillTriangle(15, 28, 22, 23, 30, 28, C_WHITE);
        display.drawRect(31, 42, 13, 8, C_WHITE);
        display.drawTriangle(30, 42, 37, 37, 45, 42, C_WHITE);
        display.fillRect(35, 44, 3, 3, C_WHITE);
        drawWeatherCloud(96, 21, 2, elapsed);
      }
      if (step >= 64) {
        int beamLen = 46 + (int)(sin(elapsed / 420.0f) * 22.0f);
        display.drawLine(30, 30, 30 + beamLen, 27, C_WHITE);
        display.drawLine(30, 30, 30 + beamLen, 38, C_WHITE);
        for (int wx = 52; wx < 118; wx += 12) {
          display.drawLine(wx, 54, wx + 6, 52, C_WHITE);
          display.drawLine(wx + 6, 52, wx + 12, 54, C_WHITE);
        }
        int buoyY = 51 + (int)(sin(elapsed / 320.0f) * 1.5f);
        display.fillTriangle(86, buoyY, 90, buoyY, 88, buoyY - 5, C_WHITE);
        penX = 30 + beamLen; penY = 30;
      }
    } else {
      // Сюжет 2: Парковый фонарь + осенний кустик (X=20), скамейка с котиком (X=46..88) и листопад справа
      if (step >= 46) {
        display.drawFastVLine(20, 31, 22, C_WHITE);
        display.drawFastVLine(21, 31, 22, C_WHITE);
        display.drawFastHLine(16, 53, 10, C_WHITE);
        display.drawFastHLine(17, 31, 7, C_WHITE);
        display.drawRect(17, 25, 7, 6, C_WHITE);
        display.drawTriangle(16, 25, 20, 22, 25, 25, C_WHITE);
        display.fillRect(19, 27, 3, 3, C_WHITE);
        if ((elapsed / 450) % 2 == 0) {
          display.drawPixel(14, 28, C_WHITE);
          display.drawPixel(26, 28, C_WHITE);
        }
        display.drawCircle(31, 50, 3, C_WHITE);
        display.drawCircle(35, 51, 2, C_WHITE);
      }
      if (step >= 54) {
        display.drawRect(46, 40, 42, 3, C_WHITE);
        display.drawRect(46, 44, 42, 3, C_WHITE);
        display.fillRect(44, 48, 46, 2, C_WHITE);
        display.drawFastVLine(48, 39, 14, C_WHITE);
        display.drawFastVLine(86, 39, 14, C_WHITE);
        int wag = (int)(sin(elapsed / 250.0f) * 2.0f);
        display.fillRoundRect(74, 34, 5, 6, 2, C_WHITE);
        display.fillCircle(76, 31, 3, C_WHITE);
        display.drawPixel(74, 27, C_WHITE); display.drawPixel(77, 27, C_WHITE);
        display.drawLine(79, 39, 83, 35 + wag, C_WHITE);
        penX = 67; penY = 43;
      }
      if (step >= 66) {
        for (int i = 0; i < 3; i++) {
          int baseX = 98 + i * 8;
          int lx = baseX + (int)(sin(elapsed / 360.0f + i * 1.4f) * 3.0f);
          int ly = 26 + ((i * 9 + (int)(elapsed / 200)) % 27);
          display.fillCircle(lx, ly, 1, C_WHITE);
          display.drawPixel(lx + 1, ly - 1, C_WHITE);
        }
      }
    }
  }
}

void drawLivePostcardPage() {
  unsigned long now = millis();
  if (!postcardInitialized) {
    startLivePostcard(0, true);
  }

  display.invertDisplay(false);
  bool isNight = isPostcardNightNow();

  unsigned long elapsed = now - postcardStartTime;
  if (elapsed >= 23000UL) {
    startLivePostcard(0, true);
    elapsed = 0;
  }

  int step = min(100, (int)(elapsed / 100UL));
  if (step == 100 && !postcardDoneSoundPlayed) {
    postcardDoneSoundPlayed = true;
    playNote(1318, 55);
  }

  display.fillRect(0, 0, 128, 14, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  const char* titles[12] = {
    "ЗИМА • ИЗБУШКА", "ЗИМА • СИЯНИЕ",  "ЗИМА • МОСТИК",
    "ВЕСНА • РУЧЕЙ",  "ВЕСНА • ПТИЦЫ", "ВЕСНА • РАДУГА",
    "ЛЕТО • ПАРУС",   "ЛЕТО • КОСТЁР", "ЛЕТО • ШАР",
    "ОСЕНЬ • ЁЖИК",   "ОСЕНЬ • МАЯК",  "ОСЕНЬ • ПАРК"
  };
  int cardIdx = postcardSeason * 3 + postcardStory;
  u8g2_for_adafruit_gfx.setCursor(4, 11);
  u8g2_for_adafruit_gfx.print(titles[cardIdx]);
  u8g2_for_adafruit_gfx.setCursor(100, 11);
  u8g2_for_adafruit_gfx.print(String(step) + "%");

  drawPostcardBaseAndSky(step, isNight, now);
  if (step >= 45) {
    if (postcardSeason <= 1) drawPostcardWinterSpring(step, isNight, now);
    else drawPostcardSummerAutumn(step, isNight, now);
  }

  if (step < 100) {
    drawArtistPenCursor(penX, penY);
  }

  if (elapsed > 21000UL) {
    int wipeW = map(elapsed - 21000UL, 0, 2000, 0, 128);
    display.fillRect(0, 15, wipeW, 49, C_BG);
    display.drawFastVLine(wipeW, 15, 49, C_WHITE);
  }
}
// === КОНЕЦ БЛОКА 13В ===

// =========================================================================
// БЛОК 14 ИЗ 20: КУРСЫ ВАЛЮТ ЦБ РФ (ЭКРАН 5) И КАЛЕНДАРЬ (ЭКРАН 6)
// =========================================================================
bool pendingRatesUpdate = false;

void drawCurrencyPage() {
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
  } else if (pendingRatesUpdate) {
    u8g2_for_adafruit_gfx.setCursor(14, 36);
    u8g2_for_adafruit_gfx.print("Обновляю курсы...");
  } else {
    u8g2_for_adafruit_gfx.setCursor(8, 23);
    u8g2_for_adafruit_gfx.print("USD: ");
    u8g2_for_adafruit_gfx.print(rateUsdRub > 0 ? String(rateUsdRub, 2) + " руб." : "Нет данных");

    u8g2_for_adafruit_gfx.setCursor(8, 36);
    u8g2_for_adafruit_gfx.print("EUR: ");
    u8g2_for_adafruit_gfx.print(rateEurRub > 0 ? String(rateEurRub, 2) + " руб." : "Нет данных");

    u8g2_for_adafruit_gfx.setCursor(8, 49);
    u8g2_for_adafruit_gfx.print("CNY: ");
    u8g2_for_adafruit_gfx.print(rateCnyRub > 0 ? String(rateCnyRub, 2) + " руб." : "Нет данных");
  }
  display.drawFastHLine(2, 52, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(18, 62);
  u8g2_for_adafruit_gfx.print("1 тап: обновить");
}

int calMonthOffset = 0;

String getRuHolidayName(int d, int m) {
  if (m == 1 && d >= 1 && d <= 8) return (d == 7) ? "Рождество Христово" : "Новогодние каникулы";
  if (m == 2 && d == 23) return "День защитника Отечества";
  if (m == 3 && d == 8)  return "Международный женский день";
  if (m == 5 && d == 1)  return "Праздник Весны и Труда";
  if (m == 5 && d == 9)  return "День Победы";
  if (m == 6 && d == 1)  return "День защиты детей!";
  if (m == 6 && d == 12) return "День России";
  if (m == 7 && d == 6)  return "День рождения KotoBot!";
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
  int curY = 2026, curM = 12, curD = 16;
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
  int totalRows = (firstWd + daysCount + 6) / 7;
  int rowStep = (totalRows > 5) ? 8 : 10;
  int startY = (totalRows > 5) ? 20 : 21;

  int row = 0, col = firstWd;
  for (int d = 1; d <= daysCount; d++) {
    int x = 2 + col * 18;
    int yBase = startY + row * rowStep;
    bool isToday = (calMonthOffset == 0 && d == curD);

    if (isToday) {
      display.fillRect(x, yBase - 8, 15, 9, C_WHITE);
      u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    } else {
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    }
    u8g2_for_adafruit_gfx.setCursor(x + (d < 10 ? 5 : 2), yBase);
    u8g2_for_adafruit_gfx.print(d);

    if (++col > 6) { col = 0; row++; }
  }
}
// === КОНЕЦ БЛОКА 14 ===

// =========================================================================
// БЛОК 15А ИЗ 20: КАЛЕНДАРЬ СОБЫТИЙ 366 ДНЕЙ (ЯНВАРЬ — ИЮНЬ, PROGMEM)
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
// === КОНЕЦ БЛОКА 15А ===
// =========================================================================
// БЛОК 15Б (ЧАСТЬ 1) ИЗ 20: КАЛЕНДАРЬ СОБЫТИЙ (ИЮЛЬ — ДЕКАБРЬ)
// =========================================================================
  // ИЮЛЬ (182..212)
  "ЛЕТО|День рождения солнечных очков", "СПОРТ|Международный день спортивного журналиста", "ТЕХНИКА|День рождения первого трактора", "ТЕХНИКА|День рождения бумажного пакетика",
  "ПРИРОДА|День рождения розового фламинго", "ПРАЗДНИК|День рождения KotoBot!", "ТРАДИЦИЯ|Иван Купала (праздник лета и воды)", "ПРАЗДНИК|День семьи, любви и верности!",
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
// =========================================================================
// БЛОК 15Б (ЧАСТЬ 2) ИЗ 20: ФУНКЦИЯ drawTodayInfoPage() (ЭКРАН 7)
// =========================================================================
int getDayOfYear366(int m, int d) {
  static const int daysBeforeMonth[12] = { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335 };
  if (m < 1 || m > 12) return 0;
  int idx = daysBeforeMonth[m - 1] + (d - 1);
  return constrain(idx, 0, 365);
}

void drawTodayInfoPage() {
  struct tm t;
  int d = 16, m = 12, wday = 3;
  if (getFastLocalTime(&t)) { d = t.tm_mday; m = t.tm_mon + 1; wday = t.tm_wday; }

  const char* shortDays[7] = {"Вс", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб"};
  const char* monGen[12]   = {"янв","фев","мар","апр","мая","июн","июл","авг","сен","окт","ноя","дек"};

  int idx = getDayOfYear366(m, d);
  char rawBuf[120];
  strncpy_P(rawBuf, yearEvents366[idx], sizeof(rawBuf) - 1);
  rawBuf[sizeof(rawBuf) - 1] = '\0';

  char* sep = strchr(rawBuf, '|');
  const char* evType = "СЕГОДНЯ";
  const char* evTitle = rawBuf;
  if (sep != nullptr) {
    *sep = '\0';
    evType = rawBuf;
    evTitle = sep + 1;
  }

  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);

  char headBuf[40];
  snprintf(headBuf, sizeof(headBuf), "%d %s (%s) • %s", d, monGen[m - 1], shortDays[wday], evType);
  u8g2_for_adafruit_gfx.setCursor(3, 9);
  u8g2_for_adafruit_gfx.print(headBuf);

  int rx = 1, ry = 13, rw = 126, rh = 50;
  display.drawRoundRect(rx, ry, rw, rh, 6, C_WHITE);
  display.drawRoundRect(rx + 2, ry + 2, rw - 4, rh - 4, 4, C_WHITE);
  display.fillRect(rx + 4, ry + 4, 2, 2, C_WHITE);
  display.fillRect(rx + rw - 6, ry + 4, 2, 2, C_WHITE);
  display.fillRect(rx + 4, ry + rh - 6, 2, 2, C_WHITE);
  display.fillRect(rx + rw - 6, ry + rh - 6, 2, 2, C_WHITE);
  display.drawFastHLine(44, ry + 4, 40, C_BG);
  display.fillCircle(64, ry + 4, 1, C_WHITE);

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
// === КОНЕЦ БЛОКА 15Б ===

// =========================================================================
// БЛОК 16 ИЗ 20: ШУТКИ И АНЕКДОТЫ ИИ (ЭКРАН 9) И К-Н-Б (ЭКРАН 10)
// =========================================================================
int aiScrollX = 128;
int cachedScrollWidth = 120;
String lastScrolledText = "";
unsigned long lastScrollTick = 0;

void drawAiJokePage() {
  unsigned long now = millis();
  u8g2_for_adafruit_gfx.setFontMode(1);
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
  u8g2_for_adafruit_gfx.print(isOfflineMode ? "АНЕКДОТ (ОФЛАЙН)" : "АНЕКДОТ ОТ ИИ");

  display.drawRoundRect(2, 15, 124, 34, 4, C_WHITE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(aiScrollX, 37);
  u8g2_for_adafruit_gfx.print(lastScrolledText);

  display.fillRect(0, 16, 4, 32, C_BG);
  display.fillRect(124, 16, 4, 32, C_BG);
  display.drawFastVLine(2, 17, 30, C_WHITE);
  display.drawFastVLine(125, 17, 30, C_WHITE);

  if (now - lastScrollTick > 36) {
    lastScrollTick = now;
    aiScrollX -= 2;
    if (aiScrollX < -cachedScrollWidth - 14) aiScrollX = 128;
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(12, 61);
  u8g2_for_adafruit_gfx.print("1 тап: новый анекдот");
}

int rpsChoice = 0;
bool rpsSpinning = false;
unsigned long rpsSpinStart = 0;

void startRpsGame() {
  currentPage = 10;
  rpsSpinning = true;
  rpsSpinStart = millis();
  int nextRps = random(0, 3);
  if (nextRps == rpsChoice && random(0, 2) == 0) nextRps = (nextRps + 1) % 3;
  rpsChoice = nextRps;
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
  static int lastRpsTick = -1;
  if (rpsSpinning) {
    unsigned long elapsed = now - rpsSpinStart;
    if (elapsed < 1000) {
      displayItem = (elapsed / 120) % 3;
      if (displayItem != lastRpsTick) { lastRpsTick = displayItem; playNote(600 + displayItem * 200, 20); }
    } else {
      rpsSpinning = false;
      lastRpsTick = -1;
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
// === КОНЕЦ БЛОКА 16 ===

// =========================================================================
// БЛОК 17 ИЗ 20: 3D-КУБИК D6 (ЭКРАН 11), МОНЕТКА (12) И D12/D20 (13)
// =========================================================================
int diceD6Val = 6; bool diceD6Spin = false; unsigned long diceD6Start = 0;
void rollDiceD6() { currentPage = 11; diceD6Spin = true; diceD6Start = millis(); diceD6Val = random(1, 7); lastUserInteraction = millis(); }

void drawDiceD6Page() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(24, 9);
  u8g2_for_adafruit_gfx.print("КУБИК D6 (1-6)");

  int val = diceD6Val;
  int bounceY = 0;
  static int lastD6Tick = -1;
  if (diceD6Spin) {
    unsigned long el = now - diceD6Start;
    if (el < 800) {
      int tick = el / 85;
      val = (tick % 6) + 1;
      bounceY = -abs((int)(sin(el / 120.0f) * 5.0f));
      if (tick != lastD6Tick) {
        lastD6Tick = tick;
        playNote(500 + val * 90, 16);
      }
    } else {
      diceD6Spin = false;
      lastD6Tick = -1;
      playHappySound();
    }
  }

  // Объёмный 3D-кубик (передняя грань + верхняя и правая боковые грани)
  int cx = 61, cy = 35 + bounceY, r = 2;
  int x0 = cx - 14, y0 = cy - 12, sz = 28;
  int dx = 7, dy = -6;

  // Верхняя 3D-грань
  display.drawLine(x0 + 2, y0, x0 + dx + 2, y0 + dy, C_WHITE);
  display.drawLine(x0 + sz - 2, y0, x0 + sz + dx - 2, y0 + dy, C_WHITE);
  display.drawLine(x0 + dx + 2, y0 + dy, x0 + sz + dx - 2, y0 + dy, C_WHITE);
  display.fillCircle(cx + 3, y0 + dy / 2, 1, C_WHITE);

  // Правая 3D-грань
  display.drawLine(x0 + sz, y0 + 2, x0 + sz + dx, y0 + dy + 2, C_WHITE);
  display.drawLine(x0 + sz, y0 + sz - 2, x0 + sz + dx, y0 + sz + dy - 2, C_WHITE);
  display.drawLine(x0 + sz + dx, y0 + dy + 2, x0 + sz + dx, y0 + sz + dy - 2, C_WHITE);
  display.fillCircle(x0 + sz + dx / 2, cy - 6, 1, C_WHITE);
  display.fillCircle(x0 + sz + dx / 2, cy + 2, 1, C_WHITE);

  // Передняя основная грань с точками
  display.fillRoundRect(x0, y0, sz, sz, 4, C_BG);
  display.drawRoundRect(x0, y0, sz, sz, 4, C_WHITE);
  int cyF = y0 + sz / 2;
  if (val == 1 || val == 3 || val == 5) display.fillCircle(cx, cyF, r, C_WHITE);
  if (val >= 2) { display.fillCircle(cx - 8, cyF - 8, r, C_WHITE); display.fillCircle(cx + 8, cyF + 8, r, C_WHITE); }
  if (val >= 4) { display.fillCircle(cx + 8, cyF - 8, r, C_WHITE); display.fillCircle(cx - 8, cyF + 8, r, C_WHITE); }
  if (val == 6) { display.fillCircle(cx - 8, cyF, r, C_WHITE); display.fillCircle(cx + 8, cyF, r, C_WHITE); }

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(16, 62);
  u8g2_for_adafruit_gfx.print("1 тап: бросить D6");
}

int coinVal = 0; bool coinSpin = false; unsigned long coinStart = 0;
void flipCoin() { currentPage = 12; coinSpin = true; coinStart = millis(); coinVal = random(0, 2); lastUserInteraction = millis(); }

void drawCoinPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(10, 9);
  u8g2_for_adafruit_gfx.print("МОНЕТКА (ОРЁЛ/РЕШКА)");

  int val = coinVal;
  int bounceY = 0;
  static int lastCoinTick = -1;
  if (coinSpin) {
    unsigned long el = now - coinStart;
    if (el < 850) {
      int tick = el / 95;
      val = tick % 2;
      bounceY = -abs((int)(sin(el / 135.0f) * 5.0f));
      if (tick != lastCoinTick) {
        lastCoinTick = tick;
        playNote(700 + val * 250, 16);
      }
    } else {
      coinSpin = false;
      lastCoinTick = -1;
      playHappySound();
    }
  }

  // Объёмная 3D-монета с толщиной гурта и двойным чеканным ободком
  int rx = coinSpin ? (3 + abs((int)(sin(now / 55.0f) * 28.0f))) : 31;
  int cy = 33 + bounceY;
  display.drawRoundRect(64 - rx + 3, cy - 16, rx * 2, 32, min(rx, 15), C_WHITE);
  display.fillRoundRect(64 - rx, cy - 16, rx * 2, 32, min(rx, 15), C_BG);
  display.drawRoundRect(64 - rx, cy - 16, rx * 2, 32, min(rx, 15), C_WHITE);

  if (rx > 10) {
    display.drawRoundRect(64 - rx + 3, cy - 13, (rx - 3) * 2, 26, max(2, min(rx - 3, 12)), C_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    const char* sideTxt = (val == 0) ? "ОРЁЛ" : "РЕШКА";
    int sw = u8g2_for_adafruit_gfx.getUTF8Width(sideTxt);
    u8g2_for_adafruit_gfx.setCursor((128 - sw) / 2, cy + 5);
    u8g2_for_adafruit_gfx.print(sideTxt);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(14, 62);
  u8g2_for_adafruit_gfx.print("1 тап: подбросить");
}

bool isDiceD20 = false; int dicePolyVal = 20; bool dicePolySpin = false; unsigned long dicePolyStart = 0;
void rollDicePoly(bool toggleType) {
  currentPage = 13;
  if (toggleType) isDiceD20 = !isDiceD20;
  dicePolySpin = true; dicePolyStart = millis();
  dicePolyVal = isDiceD20 ? random(1, 21) : random(1, 13);
  lastUserInteraction = millis();
}

void drawPolyhedronFrame(int cx, int cy, int rOut, int rIn, int sides, float rotRad) {
  int ox[8], oy[8], ix[8], iy[8];
  for (int i = 0; i < sides; i++) {
    float a = rotRad + (2.0f * PI * i) / sides - PI / 2.0f;
    ox[i] = cx + (int)(cos(a) * rOut);
    oy[i] = cy + (int)(sin(a) * rOut);
    ix[i] = cx + (int)(cos(a) * rIn);
    iy[i] = cy + (int)(sin(a) * rIn);
  }
  for (int i = 0; i < sides; i++) {
    int nxt = (i + 1) % sides;
    display.drawLine(ox[i], oy[i], ox[nxt], oy[nxt], C_WHITE);
    display.drawLine(ix[i], iy[i], ix[nxt], iy[nxt], C_WHITE);
    display.drawLine(ox[i], oy[i], ix[i], iy[i], C_WHITE);
  }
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
  float rot = 0.0f;
  static int lastPolyTick = -1;
  if (dicePolySpin) {
    unsigned long el = now - dicePolyStart;
    if (el < 800) {
      int tick = el / 80;
      val = (tick % (isDiceD20 ? 20 : 12)) + 1;
      rot = el / 90.0f;
      if (tick != lastPolyTick) {
        lastPolyTick = tick;
        playNote(550 + (val % 6) * 110, 16);
      }
    } else {
      dicePolySpin = false;
      lastPolyTick = -1;
      playHappySound();
    }
  }

  drawPolyhedronFrame(64, 32, 20, 13, isDiceD20 ? 6 : 5, rot);

  display.setFont(&FreeSansBold9pt7b);
  display.setTextSize(1);
  display.setTextColor(C_WHITE);
  String s = String(val);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(s.c_str(), 0, 0, &x1, &y1, &w, &h);
  display.setCursor(64 - w / 2 - 1, 37);
  display.print(s);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(4, 62);
  u8g2_for_adafruit_gfx.print("1:Бросок  2:D12/D20");
}
// === КОНЕЦ БЛОКА 17 ===

// =========================================================================
// БЛОК 18 (ЧАСТЬ 1) ИЗ 20: ЛУНА (ЭКРАН 13) И РАСЧЁТ СОЛНЦА
// =========================================================================
void drawMoonPhasePage() {
  struct tm t;
  int y = 2026, m = 12, d = 16;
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

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(48, 25);
  u8g2_for_adafruit_gfx.print(phaseName);
  u8g2_for_adafruit_gfx.setCursor(48, 39);
  u8g2_for_adafruit_gfx.print("Свет: "); u8g2_for_adafruit_gfx.print(illum); u8g2_for_adafruit_gfx.print("%");
  u8g2_for_adafruit_gfx.setCursor(48, 53);
  u8g2_for_adafruit_gfx.print("День: "); u8g2_for_adafruit_gfx.print(moonAge); u8g2_for_adafruit_gfx.print("/29");
}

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
// =========================================================================
// БЛОК 18 (ЧАСТЬ 2) ИЗ 20: СОЛНЦЕ (ЭКРАН 14) И СИСТЕМА (ЭКРАН 15)
// =========================================================================
void drawSunInfoPage() {
  struct tm t;
  int y = 2026, m = 12, d = 16, curMin = 720, tzMin = 300;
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
      display.fillCircle(cx - (int)(cos(ang) * rx), hy - (int)(sin(ang) * ry), 3, C_WHITE);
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

void drawSystemMonitorPage() {
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(14, 9);
  u8g2_for_adafruit_gfx.print("СИСТЕМНЫЙ МОНИТОР");

  char buf[36];
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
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

  u8g2_for_adafruit_gfx.setCursor(2, 36);
  u8g2_for_adafruit_gfx.print("IP: ");
  u8g2_for_adafruit_gfx.print((!isOfflineMode && WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "192.168.4.1");

  float chipTemp = temperatureRead();
  uint32_t freeKb = ESP.getFreeHeap() / 1024;
  int rstCode = (int)esp_reset_reason();
  sprintf(buf, "T:%.0fC RAM:%uK RST:%d", chipTemp, freeKb, rstCode);
  u8g2_for_adafruit_gfx.setCursor(2, 49);
  u8g2_for_adafruit_gfx.print(buf);

  unsigned long upSec = millis() / 1000UL;
  sprintf(buf, "Аптайм: %luч %02luм %02lus", upSec / 3600UL, (upSec % 3600UL) / 60UL, upSec % 60UL);
  u8g2_for_adafruit_gfx.setCursor(2, 62);
  u8g2_for_adafruit_gfx.print(buf);
}
// === КОНЕЦ БЛОКА 18 ===

// =========================================================================
// БЛОК 18Б (ЧАСТЬ 1) ИЗ 20: ГАДАНИЕ «РУНЫ / ТАРО» (16) И ТЕЛЕПАТ (17)
// =========================================================================
// --- ЭКРАН 16: ГАДАНИЕ «РУНЫ / ТАРО» (1 ТАП: ВЫТЯНУТЬ, 2 ТАПА: РУНЫ/ТАРО) ---
int rtMode = 0;   // 0: Руна дня (24 руны), 1: Карта Таро (22 Старших Аркана)
int rtState = 0;  // 0: ожидание (без автостарта), 1: анимация выбора, 2: итог
int rtPickIdx = 0;
unsigned long rtAnimStart = 0;
int rtScrollX = 128;
int rtScrollW = 120;
int rtLastScrollIdx = -1;
int rtLastScrollMode = -1;
unsigned long rtLastScrollTick = 0;

const char* const runesData[24] PROGMEM = {
  "ФЕХУ|Удача в делах, прибыль и заслуженная награда!",
  "УРУЗ|Прилив сил, крепкое здоровье и смелый рывок вперёд!",
  "ТУРИСАЗ|Подумай дважды, расчисти путь от лишнего.",
  "АНСУЗ|Хорошие новости, важный разговор и мудрый совет.",
  "РАЙДО|Удачная дорога, движение к цели и верный маршрут.",
  "КЕНАЗ|Вдохновение, озарение и ясность в сложной задаче.",
  "ГЕБО|Приятный подарок, гармония и надёжное партнёрство.",
  "ВУНЬО|Радость, светлая полоса и исполнение желания!",
  "ХАГАЛАЗ|Неожиданный поворот, который обновит твою жизнь.",
  "НАУТИЗ|Прояви терпение: пауза сейчас пойдёт на пользу.",
  "ИСА|Спокойствие и тишина: не торопи события сегодня.",
  "ЙЕРА|Время собирать урожай — твои труды окупятся!",
  "ЭЙВАЗ|Стойкость и защита: ты преодолеешь любые преграды.",
  "ПЕРТ|Счастливый случай, приятный сюрприз и тайный знак.",
  "АЛЬГИЗ|Надёжная защита и интуиция подскажут верный шаг.",
  "СОВУЛО|Блестящая победа, успех и солнечная энергия!",
  "ТЕЙВАЗ|Решительность, победа в споре и сила духа.",
  "БЕРКАНА|Рост, уют, обновление и тепло близких людей.",
  "ЭВАЗ|Быстрые перемены к лучшему и помощь верного друга.",
  "МАННАЗ|Поддержка окружающих и понимание себя.",
  "ЛАГУЗ|Доверься интуиции — поток сам вынесет к успеху.",
  "ИНГУЗ|Удачное завершение дела и начало нового этапа!",
  "ДАГАЗ|Рассвет после темноты: прорыв и светлые перемены!",
  "ОТАЛА|Дом, семья, стабильность и надёжный фундамент."
};

const char* const tarotData[22] PROGMEM = {
  "0. ШУТ|Лёгкий старт, спонтанность и шаг в новое приключение!",
  "I. МАГ|У тебя есть все ресурсы — смело бери инициативу!",
  "II. ЖРИЦА|Прислушайся к интуиции, ответ уже внутри тебя.",
  "III. ИМПЕРАТРИЦА|Изобилие, творческий подъём, уют и красота.",
  "IV. ИМПЕРАТОР|Порядок, чёткий план и уверенный контроль.",
  "V. ИЕРОФАНТ|Мудрый совет, обучение и следование традициям.",
  "VI. ВЛЮБЛЁННЫЕ|Выбор сердцем, гармония и тёплая встреча.",
  "VII. КОЛЕСНИЦА|Стремительный прогресс, победа и движение вперёд!",
  "VIII. СИЛА|Мягкая уверенность и внутреннее спокойствие победят.",
  "IX. ОТШЕЛЬНИК|Время отдохнуть в тишине и навести порядок в мыслях.",
  "X. КОЛЕСО ФОРТУНЫ|Удача поворачивается к тебе — лови счастливый шанс!",
  "XI. СПРАВЕДЛИВОСТЬ|Честное решение и заслуженный результат.",
  "XII. ПОВЕШЕННЫЙ|Посмотри на ситуацию под новым углом, не спеши.",
  "XIII. СМЕРТЬ|Старое уходит, освобождая место для лучшего.",
  "XIV. УМЕРЕННОСТЬ|Золотая середина, баланс и душевное равновесие.",
  "XV. ДЬЯВОЛ|Не поддавайся соблазнам и лишней суете.",
  "XVI. БАШНЯ|Внезапное обновление рушит всё устаревшее.",
  "XVII. ЗВЕЗДА|Надежда, вдохновение и исполнение заветной мечты!",
  "XVIII. ЛУНА|Доверяй предчувствиям, не верь слухам и иллюзиям.",
  "XIX. СОЛНЦЕ|Яркий успех, счастье, тепло и отличное настроение!",
  "XX. СУД|Важные перемены, обновление и правильный вывод.",
  "XXI. МИР|Полная гармония, завершение цикла и триумф!"
};
void initRuneTarot() {
  rtState = 0;
  rtLastScrollIdx = -1;
}

void triggerRuneTarotDraw() {
  static int lastRune = -1, lastTarot = -1;
  rtState = 1;
  rtAnimStart = millis();
  rtLastScrollIdx = -1;
  if (rtMode == 0) {
    int r = random(0, 24);
    if (r == lastRune) r = (r + 1) % 24;
    rtPickIdx = r;
    lastRune = r;
  } else {
    int t = random(0, 22);
    if (t == lastTarot) t = (t + 1) % 22;
    rtPickIdx = t;
    lastTarot = t;
  }
}

void drawRuneGlyph(int idx, int x, int y) {
  int cx = x + 11, top = y + 3, mid = y + 14, bot = y + 25;
  int l = x + 4, r = x + 18;
  switch (idx) {
    case 0:  display.drawFastVLine(l + 2, top, 22, C_WHITE); display.drawLine(l + 2, mid, r, top + 3, C_WHITE); display.drawLine(l + 2, top + 6, r, top, C_WHITE); break;
    case 1:  display.drawFastVLine(l + 1, top, 22, C_WHITE); display.drawLine(l + 1, top, r - 1, top + 8, C_WHITE); display.drawFastVLine(r - 1, top + 8, 14, C_WHITE); break;
    case 2:  display.drawFastVLine(l + 2, top, 22, C_WHITE); display.drawLine(l + 2, top + 5, r, mid, C_WHITE); display.drawLine(r, mid, l + 2, bot - 5, C_WHITE); break;
    case 3:  display.drawFastVLine(l + 2, top, 22, C_WHITE); display.drawLine(l + 2, top + 3, r, top + 9, C_WHITE); display.drawLine(l + 2, top + 10, r, top + 16, C_WHITE); break;
    case 4:  display.drawFastVLine(l + 2, top, 22, C_WHITE); display.drawLine(l + 2, top, r, top + 6, C_WHITE); display.drawLine(r, top + 6, l + 2, mid, C_WHITE); display.drawLine(l + 2, mid, r, bot, C_WHITE); break;
    case 5:  display.drawLine(r - 2, top + 3, l + 3, mid, C_WHITE); display.drawLine(l + 3, mid, r - 2, bot - 3, C_WHITE); break;
    case 6:  display.drawLine(l, top + 2, r, bot - 2, C_WHITE); display.drawLine(r, top + 2, l, bot - 2, C_WHITE); break;
    case 7:  display.drawFastVLine(l + 2, top, 22, C_WHITE); display.drawLine(l + 2, top, r, top + 6, C_WHITE); display.drawLine(r, top + 6, l + 2, mid + 1, C_WHITE); break;
    case 8:  display.drawFastVLine(l + 1, top, 22, C_WHITE); display.drawFastVLine(r - 1, top, 22, C_WHITE); display.drawLine(l + 1, top + 7, r - 1, bot - 7, C_WHITE); break;
    case 9:  display.drawFastVLine(cx, top, 22, C_WHITE); display.drawLine(l, top + 7, r, bot - 7, C_WHITE); break;
    case 10: display.drawFastVLine(cx, top, 22, C_WHITE); display.drawFastVLine(cx + 1, top, 22, C_WHITE); break;
    case 11: display.drawLine(cx - 1, top + 2, l, mid - 2, C_WHITE); display.drawLine(l, mid - 2, cx - 1, mid + 3, C_WHITE); display.drawLine(cx + 1, mid - 3, r, mid + 2, C_WHITE); display.drawLine(r, mid + 2, cx + 1, bot - 2, C_WHITE); break;
    case 12: display.drawFastVLine(cx, top, 22, C_WHITE); display.drawLine(cx, top, r, top + 5, C_WHITE); display.drawLine(cx, bot, l, bot - 5, C_WHITE); break;
    case 13: display.drawFastVLine(l + 1, top, 22, C_WHITE); display.drawLine(l + 1, top, r, top + 5, C_WHITE); display.drawLine(l + 1, bot, r, bot - 5, C_WHITE); break;
    case 14: display.drawFastVLine(cx, top, 22, C_WHITE); display.drawLine(cx, mid, l, top + 3, C_WHITE); display.drawLine(cx, mid, r, top + 3, C_WHITE); break;
    case 15: display.drawLine(r - 2, top, l + 2, mid - 1, C_WHITE); display.drawFastHLine(l + 2, mid - 1, 9, C_WHITE); display.drawLine(r - 2, mid - 1, l + 2, bot, C_WHITE); break;
    case 16: display.drawFastVLine(cx, top, 22, C_WHITE); display.drawLine(cx, top, l, top + 7, C_WHITE); display.drawLine(cx, top, r, top + 7, C_WHITE); break;
    case 17: display.drawFastVLine(l + 2, top, 22, C_WHITE); display.drawLine(l + 2, top, r - 1, top + 5, C_WHITE); display.drawLine(r - 1, top + 5, l + 2, mid, C_WHITE); display.drawLine(l + 2, mid, r - 1, mid + 5, C_WHITE); display.drawLine(r - 1, mid + 5, l + 2, bot, C_WHITE); break;
    case 18: display.drawFastVLine(l + 1, top, 22, C_WHITE); display.drawFastVLine(r - 1, top, 22, C_WHITE); display.drawLine(l + 1, top + 3, cx, top + 9, C_WHITE); display.drawLine(r - 1, top + 3, cx, top + 9, C_WHITE); break;
    case 19: display.drawFastVLine(l + 1, top, 22, C_WHITE); display.drawFastVLine(r - 1, top, 22, C_WHITE); display.drawLine(l + 1, top + 2, r - 1, mid + 2, C_WHITE); display.drawLine(r - 1, top + 2, l + 1, mid + 2, C_WHITE); break;
    case 20: display.drawFastVLine(l + 3, top, 22, C_WHITE); display.drawLine(l + 3, top, r - 1, top + 8, C_WHITE); break;
    case 21: display.drawLine(cx, top + 3, l + 1, mid, C_WHITE); display.drawLine(l + 1, mid, cx, bot - 3, C_WHITE); display.drawLine(cx, bot - 3, r - 1, mid, C_WHITE); display.drawLine(r - 1, mid, cx, top + 3, C_WHITE); break;
    case 22: display.drawFastVLine(l, top + 2, 18, C_WHITE); display.drawFastVLine(r, top + 2, 18, C_WHITE); display.drawLine(l, top + 2, r, bot - 2, C_WHITE); display.drawLine(r, top + 2, l, bot - 2, C_WHITE); break;
    default: display.drawLine(cx, top, l + 2, top + 7, C_WHITE); display.drawLine(l + 2, top + 7, cx, mid, C_WHITE); display.drawLine(cx, mid, r - 2, top + 7, C_WHITE); display.drawLine(r - 2, top + 7, cx, top, C_WHITE); display.drawLine(cx, mid, l + 1, bot, C_WHITE); display.drawLine(cx, mid, r - 1, bot, C_WHITE); break;
  }
}

void drawTarotSymbol(int idx, int x, int y) {
  int cx = x + 11, cy = y + 14;
  int m = idx % 6;
  if (m == 0) {
    display.fillCircle(cx, cy, 4, C_WHITE);
    for (int a = 0; a < 8; a++) {
      float rad = a * (PI / 4.0f);
      display.drawLine(cx + (int)(cos(rad) * 6), cy + (int)(sin(rad) * 6), cx + (int)(cos(rad) * 8), cy + (int)(sin(rad) * 8), C_WHITE);
    }
  } else if (m == 1) {
    display.fillCircle(cx - 1, cy, 6, C_WHITE);
    display.fillCircle(cx + 3, cy - 2, 5, C_BG);
  } else if (m == 2) {
    display.drawCircle(cx, cy, 7, C_WHITE);
    display.drawCircle(cx, cy, 3, C_WHITE);
    display.drawFastHLine(cx - 7, cy, 15, C_WHITE);
    display.drawFastVLine(cx, cy - 7, 15, C_WHITE);
  } else if (m == 3) {
    display.drawFastVLine(cx, cy - 8, 16, C_WHITE);
    display.drawFastVLine(cx + 1, cy - 8, 16, C_WHITE);
    display.drawFastHLine(cx - 4, cy + 3, 9, C_WHITE);
    display.drawTriangle(cx, cy - 9, cx - 2, cy - 6, cx + 3, cy - 6, C_WHITE);
  } else if (m == 4) {
    display.fillCircle(cx - 3, cy - 2, 3, C_WHITE);
    display.fillCircle(cx + 3, cy - 2, 3, C_WHITE);
    display.fillTriangle(cx - 6, cy - 1, cx + 6, cy - 1, cx, cy + 6, C_WHITE);
  } else {
    display.drawRect(cx - 4, cy - 4, 9, 11, C_WHITE);
    display.fillTriangle(cx - 5, cy - 4, cx + 5, cy - 4, cx, cy - 9, C_WHITE);
    display.fillRect(cx - 1, cy + 2, 3, 5, C_BG);
  }
}
void drawRuneTarotPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);

  if (rtState == 0) {
    u8g2_for_adafruit_gfx.setCursor(16, 9);
    u8g2_for_adafruit_gfx.print(rtMode == 0 ? "ГАДАНИЕ: РУНЫ (24)" : "ГАДАНИЕ: ТАРО (22)");

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    if (rtMode == 0) {
      display.drawRoundRect(8, 16, 24, 30, 6, C_WHITE);
      display.drawRoundRect(10, 18, 20, 26, 4, C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(17, 35);
      u8g2_for_adafruit_gfx.print("?");
      u8g2_for_adafruit_gfx.setCursor(38, 26);
      u8g2_for_adafruit_gfx.print("Руна дня");
      u8g2_for_adafruit_gfx.setCursor(38, 39);
      u8g2_for_adafruit_gfx.print("Ждёт выбора...");
    } else {
      display.drawRoundRect(8, 16, 24, 30, 3, C_WHITE);
      for (int y = 19; y <= 42; y += 4) {
        for (int x = 11; x <= 28; x += 4) display.drawPixel(x, y, C_WHITE);
      }
      u8g2_for_adafruit_gfx.setCursor(38, 26);
      u8g2_for_adafruit_gfx.print("Карта Таро");
      u8g2_for_adafruit_gfx.setCursor(38, 39);
      u8g2_for_adafruit_gfx.print("Ждёт выбора...");
    }

    display.drawFastHLine(2, 51, 124, C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(4, 62);
    u8g2_for_adafruit_gfx.print(rtMode == 0 ? "1:Руна  2:Таро" : "1:Карта 2:Руны");
  }
  else if (rtState == 1) {
    u8g2_for_adafruit_gfx.setCursor(22, 9);
    u8g2_for_adafruit_gfx.print(rtMode == 0 ? "ВЫБИРАЮ РУНУ..." : "ТЯНУ КАРТУ...");

    unsigned long el = now - rtAnimStart;
    static int lastRtTick = -1;
    if (el < 1050UL) {
      int tick = el / 110;
      if (rtMode == 0) {
        display.drawRoundRect(52, 16, 24, 30, 6, C_WHITE);
        drawRuneGlyph(tick % 24, 53, 17);
      } else {
        int rx = 3 + abs((int)(sin(el / 65.0f) * 10.0f));
        display.drawRoundRect(64 - rx, 16, rx * 2, 30, 3, C_WHITE);
        if (rx > 7) drawTarotSymbol(tick % 22, 53, 17);
      }
      if (tick != lastRtTick) {
        lastRtTick = tick;
        playNote(520 + (tick % 6) * 85, 16);
      }
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(24, 62);
      u8g2_for_adafruit_gfx.print("Слушаю судьбу...");
    } else {
      lastRtTick = -1;
      rtState = 2;
      playSecretMelody();
    }
  }
  else {
    char rawBuf[140];
    if (rtMode == 0) {
      strncpy_P(rawBuf, runesData[rtPickIdx], sizeof(rawBuf) - 1);
    } else {
      strncpy_P(rawBuf, tarotData[rtPickIdx], sizeof(rawBuf) - 1);
    }
    rawBuf[sizeof(rawBuf) - 1] = '\0';

    char* sep = strchr(rawBuf, '|');
    const char* titleStr = rawBuf;
    const char* descStr  = rawBuf;
    if (sep != nullptr) {
      *sep = '\0';
      titleStr = rawBuf;
      descStr  = sep + 1;
    }

    int tw = u8g2_for_adafruit_gfx.getUTF8Width(titleStr);
    u8g2_for_adafruit_gfx.setCursor(max(2, (128 - tw) / 2), 9);
    u8g2_for_adafruit_gfx.print(titleStr);

    if (rtMode == 0) {
      display.drawRoundRect(4, 16, 24, 30, 6, C_WHITE);
      drawRuneGlyph(rtPickIdx, 5, 17);
    } else {
      display.drawRoundRect(4, 16, 24, 30, 3, C_WHITE);
      drawTarotSymbol(rtPickIdx, 5, 17);
    }

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    if (rtLastScrollIdx != rtPickIdx || rtLastScrollMode != rtMode) {
      rtLastScrollIdx = rtPickIdx;
      rtLastScrollMode = rtMode;
      rtScrollX = 126;
      rtScrollW = u8g2_for_adafruit_gfx.getUTF8Width(descStr);
      if (rtScrollW < 40) rtScrollW = strlen(descStr) * 8;
    }

    display.drawRoundRect(32, 16, 94, 30, 4, C_WHITE);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(rtScrollX, 36);
    u8g2_for_adafruit_gfx.print(descStr);

    display.fillRect(0, 15, 32, 32, C_BG);
    if (rtMode == 0) {
      display.drawRoundRect(4, 16, 24, 30, 6, C_WHITE);
      drawRuneGlyph(rtPickIdx, 5, 17);
    } else {
      display.drawRoundRect(4, 16, 24, 30, 3, C_WHITE);
      drawTarotSymbol(rtPickIdx, 5, 17);
    }
    display.fillRect(126, 15, 2, 32, C_BG);
    display.drawRoundRect(32, 16, 94, 30, 4, C_WHITE);

    if (now - rtLastScrollTick > 36UL) {
      rtLastScrollTick = now;
      rtScrollX -= 2;
      if (rtScrollX < 32 - rtScrollW - 10) rtScrollX = 126;
    }

    display.drawFastHLine(2, 51, 124, C_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setCursor(4, 62);
    u8g2_for_adafruit_gfx.print(rtMode == 0 ? "1:Ещё   2:Таро" : "1:Ещё   2:Руны");
  }
}


// --- ЭКРАН 17: ДВОИЧНЫЙ ТЕЛЕПАТ (ЧИСЛО 1..31 ЗА 5 КАРТОЧЕК) ---
int btStep = 0; // 0: загадай, 1..5: карточки, 6: ответ
int btGuess = 0;
int btCardOrder[5] = { 0, 1, 2, 3, 4 };
int btGridNums[16];

void buildBinaryCardGrid(int bitIdx) {
  int mask = (1 << bitIdx);
  int cnt = 0;
  for (int n = 1; n <= 31; n++) {
    if ((n & mask) && cnt < 16) btGridNums[cnt++] = n;
  }
  for (int i = 15; i > 0; i--) {
    int j = random(0, i + 1);
    int tmp = btGridNums[i]; btGridNums[i] = btGridNums[j]; btGridNums[j] = tmp;
  }
}

void initBinaryTelepath() {
  btStep = 0;
  btGuess = 0;
  for (int i = 0; i < 5; i++) btCardOrder[i] = i;
  for (int i = 4; i > 0; i--) {
    int j = random(0, i + 1);
    int tmp = btCardOrder[i]; btCardOrder[i] = btCardOrder[j]; btCardOrder[j] = tmp;
  }
}

void drawBinaryTelepathPage() {
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(16, 9);
  if (btStep >= 1 && btStep <= 5) {
    u8g2_for_adafruit_gfx.print("КАРТОЧКА " + String(btStep) + " ИЗ 5");
  } else {
    u8g2_for_adafruit_gfx.print("ДВОИЧНЫЙ ТЕЛЕПАТ");
  }

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  if (btStep == 0) {
    u8g2_for_adafruit_gfx.setCursor(12, 25);
    u8g2_for_adafruit_gfx.print("Загадай любое");
    u8g2_for_adafruit_gfx.setCursor(12, 38);
    u8g2_for_adafruit_gfx.print("число от 1 до 31");
    display.drawFastHLine(2, 51, 124, C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(20, 62);
    u8g2_for_adafruit_gfx.print("1 тап: начать");
  } else if (btStep >= 1 && btStep <= 5) {
    display.setFont(NULL);
    display.setTextSize(1);
    display.setTextColor(C_WHITE);
    for (int i = 0; i < 16; i++) {
      int col = i % 4;
      int row = i / 4;
      int x = 10 + col * 30;
      int y = 14 + row * 9;
      display.setCursor(x + (btGridNums[i] < 10 ? 4 : 0), y);
      display.print(btGridNums[i]);
    }
    display.drawFastHLine(2, 51, 124, C_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setCursor(10, 62);
    u8g2_for_adafruit_gfx.print("1т: ЕСТЬ   2т: НЕТ");
  } else {
    if (btGuess >= 1 && btGuess <= 31) {
      u8g2_for_adafruit_gfx.setCursor(18, 23);
      u8g2_for_adafruit_gfx.print("Твоё число:");
      display.setFont(&FreeSansBold12pt7b);
      display.setTextSize(1);
      display.setTextColor(C_WHITE);
      String res = String(btGuess);
      int16_t x1, y1; uint16_t w, h;
      display.getTextBounds(res.c_str(), 0, 0, &x1, &y1, &w, &h);
      display.setCursor((128 - w) / 2 - 2, 46);
      display.print(res);
    } else {
      u8g2_for_adafruit_gfx.setCursor(10, 27);
      u8g2_for_adafruit_gfx.print("Ты не выбрал карту!");
      u8g2_for_adafruit_gfx.setCursor(16, 40);
      u8g2_for_adafruit_gfx.print("(надо от 1 до 31)");
    }
    display.drawFastHLine(2, 51, 124, C_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setCursor(18, 62);
    u8g2_for_adafruit_gfx.print("1 тап: ещё раз");
  }
}
// =========================================================================
// БЛОК 18Б (ЧАСТЬ 2) ИЗ 20: ФОКУС — АЛХИМИК ЧИСЕЛ (19)
// =========================================================================
int alchStep = 0; // 0..5: шаги расчёта, 6: ответ
int alchK = 5;    // случайное число от 3 до 11 (итог всегда alchK - 2)

void initAlchemistGame() {
  alchStep = 0;
  static int lastAlchK = -1;
  int nextK = random(3, 12);
  if (nextK == lastAlchK) nextK = (nextK == 11) ? 3 : (nextK + 1);
  alchK = nextK;
  lastAlchK = alchK;
}

void drawAlchemistPage() {
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(20, 9);
  u8g2_for_adafruit_gfx.print("АЛХИМИК ЧИСЕЛ");

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  if (alchStep == 0) {
    u8g2_for_adafruit_gfx.setCursor(10, 25);
    u8g2_for_adafruit_gfx.print("Загадай любое");
    u8g2_for_adafruit_gfx.setCursor(10, 38);
    u8g2_for_adafruit_gfx.print("число от 1 до 20");
    display.drawFastHLine(2, 51, 124, C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(20, 62);
    u8g2_for_adafruit_gfx.print("1 тап: дальше");
  } else if (alchStep >= 1 && alchStep <= 5) {
    String topTxt = "", bigFormula = "";
    if (alchStep == 1)      { topTxt = "Шаг 1: Прибавь";   bigFormula = "+ " + String(alchK); }
    else if (alchStep == 2) { topTxt = "Шаг 2: Умножь на 2"; bigFormula = "x 2"; }
    else if (alchStep == 3) { topTxt = "Шаг 3: Вычти 4";   bigFormula = "- 4"; }
    else if (alchStep == 4) { topTxt = "Шаг 4: Раздели на 2"; bigFormula = ": 2"; }
    else                    { topTxt = "Шаг 5: Вычти";     bigFormula = "- СВОЁ"; }

    int tw = u8g2_for_adafruit_gfx.getUTF8Width(topTxt.c_str());
    u8g2_for_adafruit_gfx.setCursor((128 - tw) / 2, 23);
    u8g2_for_adafruit_gfx.print(topTxt);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    int bw = u8g2_for_adafruit_gfx.getUTF8Width(bigFormula.c_str());
    u8g2_for_adafruit_gfx.setCursor((128 - bw) / 2, 42);
    u8g2_for_adafruit_gfx.print(bigFormula);

    display.drawFastHLine(2, 51, 124, C_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setCursor(16, 62);
    u8g2_for_adafruit_gfx.print("1 тап: посчитал");
  } else {
    u8g2_for_adafruit_gfx.setCursor(16, 23);
    u8g2_for_adafruit_gfx.print("У тебя вышло:");
    display.setFont(&FreeSansBold12pt7b);
    display.setTextSize(1);
    display.setTextColor(C_WHITE);
    String ans = String(alchK - 2);
    int16_t x1, y1; uint16_t w, h;
    display.getTextBounds(ans.c_str(), 0, 0, &x1, &y1, &w, &h);
    display.setCursor((128 - w) / 2 - 2, 46);
    display.print(ans);

    display.drawFastHLine(2, 51, 124, C_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setCursor(18, 62);
    u8g2_for_adafruit_gfx.print("1 тап: ещё раз");
  }
}
// === КОНЕЦ БЛОКА 18Б ===

// =========================================================================
// БЛОК 19А (ЧАСТЬ 1) ИЗ 20: УМНЫЕ СКРИНСЕЙВЕРЫ (АРКАНОИД И SPACE INVADERS)
// =========================================================================
bool saverRoundFinished = false;
bool saverForceReset = false;
unsigned long saverSceneStartTime = 0;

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

const int SAVER_BAG_SIZE = 9;
int saverBag[SAVER_BAG_SIZE];
int saverBagPos = 99;
int lastShownSaver = -1;
int lastSaverCount = 0;

int getNextUniqueSaver(int totalSavers) {
  saverRoundFinished = false;
  saverSceneStartTime = millis();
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

// 0. Умный Арканоид (прицельный расчёт угла отскока + защита от зацикливания)
void runSaverArkanoid() {
  const int ARK_ROWS = 4;
  const int ARK_COLS = 8;
  static uint8_t bricks[ARK_ROWS][ARK_COLS];
  static float bx = 64, by = 48, vx = 2.2f, vy = -2.4f, padX = 52;
  static float aimOffset = 0.0f, padMaxSpd = 5.4f, spinFactor = 3.2f;
  static unsigned long lastBrickHitTime = 0;
  static int sameSpotHits = 0;
  static float lastPadHitX = -100.0f;
  static bool init = false;
  if (saverForceReset) { init = false; saverForceReset = false; }

  int left = 0, targetBrickX = 64, lowestRow = -1;
  for (int r = 0; r < ARK_ROWS; r++) {
    for (int c = 0; c < ARK_COLS; c++) {
      if (bricks[r][c]) {
        left++;
        if (r > lowestRow || (r == lowestRow && abs((3 + c * 15 + 6) - (int)bx) < abs(targetBrickX - (int)bx))) {
          lowestRow = r;
          targetBrickX = 3 + c * 15 + 6;
        }
      }
    }
  }

  if (init && (left == 0 || (millis() - lastBrickHitTime > 12000UL))) {
    init = false;
    saverRoundFinished = true;
    return;
  }

  if (!init) {
    memset(bricks, 0, sizeof(bricks));
    int layout = random(0, 6);
    for (int r = 0; r < ARK_ROWS; r++) {
      for (int c = 0; c < ARK_COLS; c++) {
        if (layout == 0 && r < 3) bricks[r][c] = 1;
        else if (layout == 1 && ((r + c) % 2 == 0)) bricks[r][c] = 1;
        else if (layout == 2 && (c >= r && c < 8 - r)) bricks[r][c] = 1;
        else if (layout == 3 && (r == 0 || c == 0 || c == 7 || (r == 2 && c >= 2 && c <= 5))) bricks[r][c] = 1;
        else if (layout == 4 && (c <= 2 || c >= 5) && r < 3) bricks[r][c] = 1;
        else if (layout == 5 && (r == 0 || r == 2 || (r == 1 && (c == 1 || c == 6)))) bricks[r][c] = 1;
      }
    }
    padX = random(18, 86);
    bx = padX + 12.0f;
    by = 50.0f;
    float spd = 2.0f + (random(0, 10) / 10.0f);
    vx = random(0, 2) ? spd : -spd;
    vy = -2.5f - (random(0, 6) / 10.0f);
    aimOffset = 0.0f;
    sameSpotHits = 0;
    lastPadHitX = -100.0f;
    lastBrickHitTime = millis();
    init = true;
  }

  float targetCenter = 64.0f;
  if (vy > 0.0f) {
    float simX = bx, simY = by, simVx = vx;
    while (simY < 58.0f) {
      simX += simVx; simY += vy;
      if (simX <= 2.0f) { simX = 2.0f; simVx = -simVx; }
      if (simX >= 125.0f) { simX = 125.0f; simVx = -simVx; }
    }
    float desiredAngle = constrain((targetBrickX - simX) / 48.0f, -0.78f, 0.78f);
    aimOffset = -desiredAngle * 11.0f;
    targetCenter = simX + aimOffset;
  } else {
    targetCenter = bx * 0.65f + targetBrickX * 0.35f;
  }

  float desiredPadX = constrain(targetCenter - 12.0f, 2.0f, 102.0f);
  float diff = desiredPadX - padX;
  if (fabs(diff) > padMaxSpd) padX += (diff > 0 ? padMaxSpd : -padMaxSpd);
  else padX = desiredPadX;

  bx += vx; by += vy;
  if (bx <= 2.0f) { bx = 2.0f; vx = fabs(vx); }
  if (bx >= 125.0f) { bx = 125.0f; vx = -fabs(vx); }
  if (by <= 11.0f) { by = 11.0f; vy = fabs(vy); }

  if (by >= 56.0f && by <= 61.0f && bx >= padX - 2.0f && bx <= padX + 26.0f && vy > 0.0f) {
    vy = -fabs(vy);
    float hitNorm = constrain((bx - (padX + 12.0f)) / 12.0f, -0.95f, 0.95f);

    if (fabs(bx - lastPadHitX) < 3.0f) {
      sameSpotHits++;
      if (sameSpotHits >= 2) {
        hitNorm = constrain(hitNorm + (random(0, 2) ? 0.55f : -0.55f), -0.95f, 0.95f);
        sameSpotHits = 0;
      }
    } else {
      sameSpotHits = 0;
    }
    lastPadHitX = bx;

    vx = hitNorm * spinFactor;
    if (fabs(vx) < 0.85f) vx = (targetBrickX >= bx) ? 0.95f : -0.95f;
  }
  if (by > 63.0f) { bx = padX + 12.0f; by = 52.0f; vy = -2.5f; }

  for (int r = 0; r < ARK_ROWS; r++) {
    for (int c = 0; c < ARK_COLS; c++) {
      if (!bricks[r][c]) continue;
      int rx = 3 + c * 15, ry = 12 + r * 4;
      if (bx >= rx - 2 && bx <= rx + 14 && by >= ry - 2 && by <= ry + 4) {
        bricks[r][c] = 0;
        vy = -vy;
        vx = constrain(vx + (random(-25, 26) / 100.0f), -3.2f, 3.2f);
        if (fabs(vx) < 0.7f) vx = (vx >= 0 ? 0.75f : -0.75f);
        lastBrickHitTime = millis();
      } else {
        display.fillRect(rx, ry, 13, 3, C_WHITE);
      }
    }
  }
  display.fillRect((int)padX, 60, 24, 3, C_WHITE);
  display.fillCircle((int)bx, (int)by, 2, C_WHITE);
}
// 1. Умный космический бой (уклонение к центру + стрельба на опережение)
void runSaverSpaceInvaders() {
  const int SI_ROWS = 3;
  const int SI_COLS = 6;
  static uint8_t aliens[SI_ROWS][SI_COLS];
  static float shipX = 56, fleetX = 10, fleetY = 13, fleetDir = 0.7f;
  static float bulletX = -1, bulletY = -1, eBulletX = -1, eBulletY = -1;
  static int boomX = -1, boomY = -1, boomTimer = 0;
  static bool init = false;
  if (saverForceReset) { init = false; saverForceReset = false; }

  int alive = 0;
  for (int r = 0; r < SI_ROWS; r++)
    for (int c = 0; c < SI_COLS; c++) alive += aliens[r][c];

  if (init && alive == 0 && boomTimer == 0) {
    init = false;
    saverRoundFinished = true;
    return;
  }

  if (!init) {
    memset(aliens, 0, sizeof(aliens));
    int form = random(0, 6);
    for (int r = 0; r < SI_ROWS; r++) {
      for (int c = 0; c < SI_COLS; c++) {
        if (form == 0 && r < 2) aliens[r][c] = 1;
        else if (form == 1 && (r == 0 || (r == 1 && c >= 1 && c <= 4) || (r == 2 && (c == 2 || c == 3)))) aliens[r][c] = 1;
        else if (form == 2 && ((r + c) % 2 == 0)) aliens[r][c] = 1;
        else if (form == 3 && (c == 0 || c == 5 || r == 1)) aliens[r][c] = 1;
        else if (form == 4 && ((r == 1 && c >= 1 && c <= 4) || ((r == 0 || r == 2) && (c == 2 || c == 3)))) aliens[r][c] = 1;
        else if (form == 5 && ((c % 2 == 0 && r < 2) || (c % 2 == 1 && r > 0))) aliens[r][c] = 1;
      }
    }
    float baseSpd = 0.6f + (random(0, 4) * 0.1f);
    fleetX = random(6, 22);
    fleetY = 13;
    fleetDir = random(0, 2) ? baseSpd : -baseSpd;
    shipX = 58;
    bulletY = -1; eBulletY = -1; boomTimer = 0;
    init = true;
  }

  fleetX += fleetDir;
  if (fleetX > 28 || fleetX < 4) {
    fleetDir = -fleetDir; fleetY += 2;
    if (fleetY > 24) fleetY = 13;
  }

  float targetX = shipX, bestMetric = 9999.0f;
  for (int r = 2; r >= 0; r--) {
    for (int c = 0; c < SI_COLS; c++) {
      if (aliens[r][c]) {
        float ay = fleetY + r * 9.0f;
        float flightFrames = max(1.0f, (53.0f - ay) / 3.9f);
        float leadX = fleetX + c * 16.0f + 5.0f + fleetDir * flightFrames * 0.85f;
        leadX = constrain(leadX, 10.0f, 118.0f);
        float metric = fabs(leadX - (shipX + 6.0f)) + (2 - r) * 16.0f;
        if (metric < bestMetric) { bestMetric = metric; targetX = leadX - 6.0f; }
      }
    }
  }

  bool dodging = false;
  if (eBulletY > 20.0f && fabs(eBulletX - (shipX + 6.0f)) < 18.0f) {
    dodging = true;
    if (eBulletX < 64.0f) targetX = min(110.0f, eBulletX + 18.0f);
    else                  targetX = max(6.0f, eBulletX - 28.0f);
  }

  float desiredX = constrain(targetX, 4.0f, 112.0f);
  float stepX = desiredX - shipX;
  float speed = dodging ? 4.0f : 3.0f;
  if (fabs(stepX) > speed) shipX += (stepX > 0 ? speed : -speed);
  else shipX = desiredX;

  if (!dodging && bulletY < 0 && fabs(shipX - desiredX) < 3.5f) {
    bulletX = shipX + 6.0f; bulletY = 53.0f;
  }
  if (bulletY >= 0) {
    bulletY -= 4.2f;
    display.drawFastVLine((int)bulletX, (int)bulletY, 4, C_WHITE);
    if (bulletY < 11) bulletY = -1;
  }

  if (eBulletY < 0 && alive > 0 && random(0, 18) == 0) {
    int rc = random(0, 6);
    for (int r = 2; r >= 0; r--) {
      if (aliens[r][rc]) { eBulletX = fleetX + rc * 16 + 5; eBulletY = fleetY + r * 9 + 7; break; }
    }
  }
  if (eBulletY >= 0) {
    eBulletY += 2.2f;
    display.drawFastVLine((int)eBulletX, (int)eBulletY, 3, C_WHITE);
    if (eBulletY > 62) eBulletY = -1;
  }

  bool animStep = ((millis() / 260) % 2 == 0);
  for (int r = 0; r < SI_ROWS; r++) {
    for (int c = 0; c < SI_COLS; c++) {
      if (!aliens[r][c]) continue;
      int ax = (int)fleetX + c * 16, ay = (int)fleetY + r * 9;
      if (bulletY >= 0 && bulletX >= ax && bulletX <= ax + 10 && bulletY >= ay && bulletY <= ay + 7) {
        aliens[r][c] = 0; bulletY = -1;
        boomX = ax + 5; boomY = ay + 4; boomTimer = 5;
        continue;
      }
      display.fillRect(ax + 2, ay + 1, 6, 4, C_WHITE);
      display.drawPixel(ax + 3, ay, C_WHITE); display.drawPixel(ax + 6, ay, C_WHITE);
      display.drawPixel(ax + 3, ay + 2, C_BG); display.drawPixel(ax + 6, ay + 2, C_BG);
      if (animStep) { display.drawPixel(ax + 1, ay + 5, C_WHITE); display.drawPixel(ax + 8, ay + 5, C_WHITE); }
      else          { display.drawPixel(ax + 3, ay + 5, C_WHITE); display.drawPixel(ax + 6, ay + 5, C_WHITE); }
    }
  }

  if (boomTimer > 0) { display.drawCircle(boomX, boomY, 6 - boomTimer, C_WHITE); boomTimer--; }
  int sx = (int)shipX, sy = 55;
  display.fillTriangle(sx + 6, sy, sx + 1, sy + 6, sx + 11, sy + 6, C_WHITE);
  display.drawFastVLine(sx + 6, sy + 2, 3, C_BG);
}

// =========================================================================
// БЛОК 19А (ЧАСТЬ 2) ИЗ 20: 3D-ЗВЁЗДЫ И УМНАЯ ЗМЕЙКА БЕЗ ТУПИКОВ
// =========================================================================
// 2. 3D-Звёздный полёт
void runSaverStars() {
  const int STAR_CNT = 36;
  static float sx[STAR_CNT], sy[STAR_CNT], sz[STAR_CNT];
  static int warpMode = 0;
  static bool init = false;
  if (saverForceReset) { init = false; saverForceReset = false; }

  if (!init) {
    for (int i = 0; i < STAR_CNT; i++) { sx[i] = random(-64, 64); sy[i] = random(-32, 32); sz[i] = random(4, 64); }
    warpMode = random(0, 3);
    init = true;
  }
  float speed = 1.6f;
  if (warpMode == 1) speed = 2.6f;
  else if (warpMode == 2) speed = 1.4f + sin(millis() / 900.0f) * 0.9f;

  for (int i = 0; i < STAR_CNT; i++) {
    float oldZ = sz[i];
    sz[i] -= speed;
    if (sz[i] <= 1.5f) { sx[i] = random(-64, 64); sy[i] = random(-32, 32); sz[i] = 64.0f; oldZ = 64.0f; }
    int x1 = 64 + (int)((sx[i] / sz[i]) * 42.0f), y1 = 36 + (int)((sy[i] / sz[i]) * 42.0f);
    int x0 = 64 + (int)((sx[i] / oldZ) * 42.0f), y0 = 36 + (int)((sy[i] / oldZ) * 42.0f);
    if (x1 >= 0 && x1 < 128 && y1 >= 11 && y1 < 64) {
      display.drawLine(x0, y0, x1, y1, C_WHITE);
      if (sz[i] < 18.0f) display.fillCircle(x1, y1, 1, C_WHITE);
    }
  }
  if (millis() - saverSceneStartTime > 22000UL) {
    init = false;
    saverRoundFinished = true;
  }
}

bool isSnakeCellBlocked(int x, int y, const int8_t* sx, const int8_t* sy, int len) {
  if (x < 1 || x > 30 || y < 3 || y > 14) return true;
  for (int i = 0; i < len - 1; i++) {
    if (sx[i] == x && sy[i] == y) return true;
  }
  return false;
}

int countSnakeFreeSpace(int startX, int startY, const int8_t* sx, const int8_t* sy, int len) {
  const int W = 32;
  const int H = 16;
  const int QMAX = 54;
  uint8_t visited[W][H];
  memset(visited, 0, sizeof(visited));
  int8_t qx[QMAX];
  int8_t qy[QMAX];
  int head = 0, tail = 0, count = 0;

  qx[tail] = startX;
  qy[tail] = startY;
  tail++;
  visited[startX][startY] = 1;

  const int dx[4] = { 1, -1, 0, 0 };
  const int dy[4] = { 0, 0, 1, -1 };

  while (head < tail && count < 50) {
    int cx = qx[head];
    int cy = qy[head];
    head++;
    count++;
    for (int d = 0; d < 4; d++) {
      int nx = cx + dx[d];
      int ny = cy + dy[d];
      if (nx < 1 || nx > 30 || ny < 3 || ny > 14) continue;
      if (visited[nx][ny]) continue;
      if (isSnakeCellBlocked(nx, ny, sx, sy, len)) continue;
      visited[nx][ny] = 1;
      if (tail < QMAX) {
        qx[tail] = nx;
        qy[tail] = ny;
        tail++;
      }
    }
  }
  return count;
}

// 3. Умная Змейка (глубокий обход тупиков до 50 клеток + таймер против зацикливания)
void runSaverSnake() {
  const int MAX_SNAKE = 40;
  static int8_t sx[MAX_SNAKE];
  static int8_t sy[MAX_SNAKE];
  static int len = 5, ax = 16, ay = 8, eaten = 0, stepDelay = 58;
  static bool init = false;
  static unsigned long lastStep = 0;
  static unsigned long lastAppleEatTime = 0;
  if (saverForceReset) { init = false; saverForceReset = false; }

  if (!init) {
    len = 5;
    eaten = 0;
    int startX = random(8, 23);
    int startY = random(6, 12);
    int dirSign = random(0, 2) ? 1 : -1;
    for (int i = 0; i < len; i++) {
      sx[i] = startX - i * dirSign;
      sy[i] = startY;
    }
    ax = random(2, 29);
    ay = random(4, 14);
    lastAppleEatTime = millis();
    init = true;
  }

  if (millis() - lastStep > (unsigned long)stepDelay) {
    lastStep = millis();

    if (millis() - lastAppleEatTime > 18000UL) {
      init = false;
      saverRoundFinished = true;
      return;
    }

    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };
    int bestD = -1, bestScore = -99999;

    for (int d = 0; d < 4; d++) {
      int nx = sx[0] + dx[d];
      int ny = sy[0] + dy[d];
      if (isSnakeCellBlocked(nx, ny, sx, sy, len)) continue;

      int freeCells = countSnakeFreeSpace(nx, ny, sx, sy, len);
      int distToApple = abs(nx - ax) + abs(ny - ay);

      int exits = 0;
      for (int k = 0; k < 4; k++) {
        if (!isSnakeCellBlocked(nx + dx[k], ny + dy[k], sx, sy, len)) exits++;
      }
      int deadEndPenalty = (exits <= 1 && (nx != ax || ny != ay)) ? 35 : 0;
      int score = (freeCells >= len + 2)
                  ? (1200 - distToApple * 12 + freeCells * 2 + exits * 6 - deadEndPenalty)
                  : (freeCells * 28 - distToApple);
      if (score > bestScore) {
        bestScore = score;
        bestD = d;
      }
    }

    if (bestD < 0) {
      init = false;
      saverRoundFinished = true;
      return;
    }

    int nx = sx[0] + dx[bestD];
    int ny = sy[0] + dy[bestD];

    if (nx == ax && ny == ay) {
      eaten++;
      lastAppleEatTime = millis();
      if (eaten >= 14) {
        init = false;
        saverRoundFinished = true;
        return;
      }
      if (len < 36) len++;
      for (int attempt = 0; attempt < 30; attempt++) {
        int tx = random(2, 29);
        int ty = random(4, 14);
        if (!isSnakeCellBlocked(tx, ty, sx, sy, len)) {
          ax = tx;
          ay = ty;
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
// === КОНЕЦ БЛОКА 19А ===

// =========================================================================
// БЛОК 19Б ИЗ 20: СКРИНСЕЙВЕР «ЖИЗНЬ КОТА» С НОЧНЫМИ СНАМИ В ОБЛАЧКЕ
// =========================================================================
void runSaverCatLife() {
  static float catX = 64.0f;
  static int dir = 1;            // 1: вправо, -1: влево
  static int state = 0;          // 0: охота на мышку, 1: идёт к миске, 2: ест, 3: идёт к лежанке, 4: спит, 5: ловит бабочку
  static unsigned long stateTimer = 0;
  static float mouseX = 48.0f, mouseVx = 0.9f;
  static int bowlFood = 4;       // 0..4 уровень корма в миске
  const int floorY = 61;
  const float bowlX = 34.0f;
  const float bedX  = 104.0f;

  unsigned long now = millis();

  // Окошко со сменой дня и ночи
  display.drawRect(50, 14, 28, 17, C_WHITE);
  display.drawFastVLine(64, 14, 17, C_WHITE);
  display.drawFastHLine(50, 22, 28, C_WHITE);
  if (isSilentNightTime()) {
    display.fillCircle(56, 18, 2, C_WHITE);
    display.drawPixel(71, 17, C_WHITE);
  } else {
    display.fillCircle(71, 18, 2, C_WHITE);
  }

  // Линия пола
  display.drawFastHLine(2, floorY, 124, C_WHITE);

  // 1. Миска с кормом слева (X = 4..22)
  display.drawLine(6, floorY - 5, 20, floorY - 5, C_WHITE);
  display.drawLine(4, floorY, 22, floorY, C_WHITE);
  display.drawLine(6, floorY - 5, 4, floorY, C_WHITE);
  display.drawLine(20, floorY - 5, 22, floorY, C_WHITE);
  if (bowlFood > 0) {
    display.fillTriangle(8, floorY - 5, 18, floorY - 5, 13, floorY - 5 - bowlFood, C_WHITE);
  }

  // 2. Мягкая лежанка справа (X = 92..124)
  display.drawRoundRect(92, floorY - 6, 32, 6, 3, C_WHITE);
  display.drawFastHLine(96, floorY - 4, 24, C_WHITE);

  // Логика случайных занятий кота
  if (state == 0) {
    mouseX += mouseVx;
    if (mouseX < 36.0f) { mouseX = 36.0f; mouseVx = fabs(mouseVx); }
    if (mouseX > 84.0f) { mouseX = 84.0f; mouseVx = -fabs(mouseVx); }

    float diff = mouseX - catX;
    if (fabs(diff) > 16.0f) {
      dir = (diff > 0) ? 1 : -1;
      catX += dir * 1.15f;
    } else {
      mouseVx = (diff > 0 ? 1.4f : -1.4f);
    }
    if (now - stateTimer > 9500UL) {
      int nextAct = random(0, 3);
      state = (nextAct == 0) ? 1 : ((nextAct == 1) ? 3 : 5);
      stateTimer = now;
    }
  } else if (state == 1) {
    float diff = bowlX - catX;
    if (fabs(diff) > 2.0f) {
      dir = (diff > 0) ? 1 : -1;
      catX += dir * 1.0f;
    } else {
      catX = bowlX;
      dir = -1;
      state = 2;
      stateTimer = now;
    }
  } else if (state == 2) {
    if (now - stateTimer > 4200UL) {
      if (bowlFood > 0) bowlFood--;
      state = random(0, 2) ? 3 : 5;
      stateTimer = now;
    }
  } else if (state == 3) {
    float diff = bedX - catX;
    if (fabs(diff) > 2.0f) {
      dir = (diff > 0) ? 1 : -1;
      catX += dir * 0.95f;
    } else {
      catX = bedX;
      state = 4;
      stateTimer = now;
    }
  } else if (state == 4) {
    if (now - stateTimer > 8500UL) {
      if (bowlFood == 0) bowlFood = 4;
      state = random(0, 2) ? 0 : 5;
      stateTimer = now;
      saverRoundFinished = true;
    }
  } else {
    float targetX = 64.0f + sin(now / 650.0f) * 24.0f;
    float diff = targetX - catX;
    if (fabs(diff) > 2.0f) {
      dir = (diff > 0) ? 1 : -1;
      catX += dir * 0.9f;
    }
    if (now - stateTimer > 8000UL) {
      state = random(0, 2) ? 0 : 1;
      stateTimer = now;
    }
  }

  if (state == 0) {
    int mx = (int)mouseX;
    int mDir = (mouseVx >= 0) ? 1 : -1;
    display.fillRoundRect(mx - 4, floorY - 4, 9, 4, 2, C_WHITE);
    display.drawLine(mx - mDir * 4, floorY - 2, mx - mDir * 9, floorY - 4, C_WHITE);
    display.drawCircle(mx + mDir * 2, floorY - 5, 1, C_WHITE);
  }

  if (state == 5) {
    int bx = (int)(64.0f + sin(now / 650.0f) * 24.0f);
    int by = 25 + (int)(cos(now / 320.0f) * 3.0f);
    int wing = ((now / 120) % 2 == 0) ? 3 : 1;
    display.fillTriangle(bx, by, bx - 4, by - wing, bx - 4, by + wing, C_WHITE);
    display.fillTriangle(bx, by, bx + 4, by - wing, bx + 4, by + wing, C_WHITE);
  }

  int cx = (int)catX;
  if (state == 4) {
    // Спящий кот внутри лежанки
    display.fillRoundRect(cx - 4, floorY - 13, 22, 8, 4, C_WHITE);
    display.fillCircle(cx - 2, floorY - 12, 6, C_BG);
    display.drawCircle(cx - 2, floorY - 12, 6, C_WHITE);
    display.fillTriangle(cx - 7, floorY - 16, cx - 5, floorY - 22, cx - 2, floorY - 17, C_WHITE);
    display.fillTriangle(cx - 1, floorY - 17, cx + 2, floorY - 22, cx + 4, floorY - 16, C_WHITE);
    display.drawFastHLine(cx - 5, floorY - 12, 2, C_WHITE);
    display.drawFastHLine(cx, floorY - 12, 2, C_WHITE);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(cx + 8, floorY - 18 - ((now / 450) % 5));
    u8g2_for_adafruit_gfx.print("zZ");

    // Облачко ночных снов над спящим котом
    int dreamType = (now / 4200UL) % 4;
    int dx = cx - 28, dy = floorY - 34;
    display.fillRoundRect(dx - 14, dy - 9, 28, 17, 6, C_BG);
    display.drawRoundRect(dx - 14, dy - 9, 28, 17, 6, C_WHITE);
    display.fillCircle(dx + 11, dy + 10, 2, C_WHITE);
    display.fillCircle(dx + 15, dy + 13, 1, C_WHITE);

    if (dreamType == 0) {
      int fx = dx - 4 + (int)(sin(now / 300.0f) * 3.0f);
      display.fillTriangle(fx - 4, dy, fx + 4, dy - 3, fx + 4, dy + 3, C_WHITE);
      display.fillTriangle(fx + 4, dy, fx + 8, dy - 3, fx + 8, dy + 3, C_WHITE);
      display.drawPixel(fx - 1, dy - 1, C_BG);
    } else if (dreamType == 1) {
      int rx = dx - 3 + ((now / 180) % 7);
      display.fillTriangle(rx + 6, dy, rx - 2, dy - 3, rx - 2, dy + 3, C_WHITE);
      display.drawPixel(rx - 4 - ((now / 90) % 3), dy, C_WHITE);
    } else if (dreamType == 2) {
      int mx = dx - 4 + (int)(sin(now / 220.0f) * 4.0f);
      display.fillRoundRect(mx - 3, dy - 1, 7, 4, 2, C_WHITE);
      display.drawLine(mx + 4, dy + 1, mx + 7, dy - 1, C_WHITE);
    } else {
      display.fillCircle(dx - 4, dy, 3, C_WHITE);
      display.fillCircle(dx - 2, dy - 1, 2, C_BG);
      if ((now / 300) % 2 == 0) display.drawPixel(dx + 5, dy - 2, C_WHITE);
      else                       display.drawPixel(dx + 3, dy + 2, C_WHITE);
    }
  } else {
    bool isMoving = ((state == 0 && fabs(mouseX - catX) > 16.0f) || state == 1 || state == 3 || state == 5);
    int stepPhase = isMoving ? ((now / 110) % 2) : 0;
    int jumpY = (state == 5 && ((now / 260) % 2 == 0)) ? -3 : 0;
    int baseH = floorY + jumpY;
    int headY = (state == 2) ? (baseH - 11) : (baseH - 19);

    display.fillRoundRect(cx - 11, baseH - 14, 22, 9, 4, C_WHITE);

    int tailWag = (int)(sin(now / 220.0f) * 4.0f);
    int txBase = cx - dir * 10;
    display.drawLine(txBase, baseH - 12, txBase - dir * 7, baseH - 22 + tailWag, C_WHITE);
    display.drawLine(txBase, baseH - 11, txBase - dir * 7, baseH - 21 + tailWag, C_WHITE);

    int hx = cx + dir * 10;
    display.fillCircle(hx, headY, 7, C_BG);
    display.drawCircle(hx, headY, 7, C_WHITE);
    display.fillTriangle(hx - 6, headY - 5, hx - 4, headY - 12, hx - 1, headY - 6, C_WHITE);
    display.fillTriangle(hx + 1, headY - 6, hx + 4, headY - 12, hx + 6, headY - 5, C_WHITE);

    display.fillRect(hx - 3, headY - 2, 2, 2, C_WHITE);
    display.fillRect(hx + 2, headY - 2, 2, 2, C_WHITE);
    display.drawPixel(hx, headY + 1, C_WHITE);
    display.drawLine(hx - 1, headY + 3, hx + 1, headY + 3, C_WHITE);

    display.drawLine(hx - 10, headY, hx - 6, headY + 1, C_WHITE);
    display.drawLine(hx + 6, headY + 1, hx + 10, headY, C_WHITE);

    if (state == 2 && ((now / 300) % 2 == 0)) {
      drawMiniHeartAt(hx - 8, headY - 11, 2, C_WHITE);
    }

    int lOff = stepPhase ? 2 : -2;
    display.fillRect(cx - 8 + lOff, baseH - 5, 2, 5, C_WHITE);
    display.fillRect(cx - 3 - lOff, baseH - 5, 2, 5, C_WHITE);
    display.fillRect(cx + 3 + lOff, baseH - 5, 2, 5, C_WHITE);
    display.fillRect(cx + 8 - lOff, baseH - 5, 2, 5, C_WHITE);
  }
}
// === КОНЕЦ БЛОКА 19Б ===

// =========================================================================
// БЛОК 19В (ЧАСТЬ 1) ИЗ 20: ПОЛНОЭКРАННЫЙ УМНЫЙ ТЕТРИС
// =========================================================================
const int TETRO_TYPES = 7;
const int TETRO_ROTS  = 4;
const uint16_t TETRO_SHAPES[TETRO_TYPES][TETRO_ROTS] PROGMEM = {
  { 0x0F00, 0x2222, 0x00F0, 0x4444 }, // I
  { 0x6600, 0x6600, 0x6600, 0x6600 }, // O
  { 0x0E40, 0x4C40, 0x4E00, 0x4640 }, // T
  { 0x0E80, 0xC440, 0x2E00, 0x4460 }, // L
  { 0x0E20, 0x44C0, 0x8E00, 0x6440 }, // J
  { 0x06C0, 0x8C40, 0x06C0, 0x8C40 }, // S
  { 0x0C60, 0x4C80, 0x0C60, 0x4C80 }  // Z
};

bool tetroCellSet(int type, int rot, int r, int c) {
  const uint16_t* ptr = &TETRO_SHAPES[type][rot & 3];
  uint16_t mask = *ptr;
  return (mask & (0x8000 >> (r * 4 + c))) != 0;
}

bool tetroFits(const uint8_t board[10][20], int type, int rot, int px, int py) {
  for (int r = 0; r < 4; r++) {
    for (int c = 0; c < 4; c++) {
      if (!tetroCellSet(type, rot, r, c)) continue;
      int bx = px + c;
      int by = py + r;
      if (bx < 0 || bx >= 20 || by >= 10) return false;
      if (by >= 0 && board[by][bx]) return false;
    }
  }
  return true;
}

// 5. Полноэкранный умный Тетрис (с подсветкой собранных линий и защитой от колодцев)
void runSaverTetris() {
  const int T_ROWS = 10;
  const int T_COLS = 20;
  static uint8_t board[T_ROWS][T_COLS];
  static uint8_t flashRows[T_ROWS];
  static int flashTimer = 0;
  static int curType = 0, curRot = 0, curX = 8, curY = -1;
  static int targetRot = 0, targetX = 8;
  static int linesCleared = 0, targetLines = 4, stepDelay = 55;
  static unsigned long lastStep = 0;
  static bool init = false;

  if (saverForceReset) {
    init = false;
    flashTimer = 0;
    saverForceReset = false;
  }

  auto pickBestMove = [&](int type) {
    int bestScore = -999999;
    targetRot = 0; targetX = 8;
    for (int rot = 0; rot < 4; rot++) {
      for (int tx = -2; tx < T_COLS; tx++) {
        if (!tetroFits(board, type, rot, tx, -1)) continue;
        int ty = -1;
        while (tetroFits(board, type, rot, tx, ty + 1)) ty++;
        if (ty < 0) continue;

        uint8_t sim[T_ROWS][T_COLS];
        memcpy(sim, board, sizeof(sim));
        for (int r = 0; r < 4; r++) {
          for (int c = 0; c < 4; c++) {
            if (tetroCellSet(type, rot, r, c) && ty + r >= 0 && ty + r < T_ROWS) {
              sim[ty + r][tx + c] = 1;
            }
          }
        }

        int fullLines = 0, holes = 0, maxH = 0, bumpiness = 0, wells = 0;
        int colH[T_COLS];
        memset(colH, 0, sizeof(colH));

        for (int r = 0; r < T_ROWS; r++) {
          bool full = true;
          for (int c = 0; c < T_COLS; c++) if (!sim[r][c]) full = false;
          if (full) fullLines++;
        }
        for (int c = 0; c < T_COLS; c++) {
          bool blockSeen = false;
          for (int r = 0; r < T_ROWS; r++) {
            if (sim[r][c]) {
              if (!blockSeen) { colH[c] = T_ROWS - r; blockSeen = true; }
            } else if (blockSeen) {
              holes++;
            }
          }
          if (colH[c] > maxH) maxH = colH[c];
          if (c > 0) bumpiness += abs(colH[c] - colH[c - 1]);
        }

        for (int c = 0; c < T_COLS; c++) {
          int leftH = (c == 0) ? 10 : colH[c - 1];
          int rightH = (c == T_COLS - 1) ? 10 : colH[c + 1];
          int minNeighbor = min(leftH, rightH);
          if (minNeighbor - colH[c] >= 3) {
            wells += (minNeighbor - colH[c]);
          }
        }

        int score = fullLines * 180 - holes * 48 - maxH * 9 - bumpiness * 4 - wells * 16 + ty * 2;
        if (score > bestScore) {
          bestScore = score;
          targetRot = rot;
          targetX = tx;
        }
      }
    }
  };

  if (!init) {
    memset(board, 0, sizeof(board));
    memset(flashRows, 0, sizeof(flashRows));
    flashTimer = 0;
    targetLines = random(3, 6);
    int preRows = random(1, 3);
    for (int r = T_ROWS - preRows; r < T_ROWS; r++) {
      int gap1 = random(0, 10);
      int gap2 = random(10, 20);
      for (int c = 0; c < T_COLS; c++) {
        if (c != gap1 && c != gap2 && random(0, 10) < 8) board[r][c] = 1;
      }
    }
    linesCleared = 0;
    curType = random(0, 7);
    curRot = 0; curX = 8; curY = -1;
    pickBestMove(curType);
    init = true;
  }

  // Фаза мигания собранных строк перед удалением
  if (flashTimer > 0) {
    if (millis() - lastStep > 65UL) {
      lastStep = millis();
      flashTimer--;
      if (flashTimer == 0) {
        for (int r = T_ROWS - 1; r >= 0; r--) {
          if (flashRows[r]) {
            linesCleared++;
            for (int rr = r; rr > 0; rr--) {
              memcpy(board[rr], board[rr - 1], T_COLS);
              flashRows[rr] = flashRows[rr - 1];
            }
            memset(board[0], 0, T_COLS);
            flashRows[0] = 0;
            r++;
          }
        }
        if (linesCleared >= targetLines) {
          init = false;
          saverRoundFinished = true;
          return;
        }
        curType = random(0, 7);
        curRot = 0; curX = 8; curY = -1;
        pickBestMove(curType);
      }
    }
  } else if (millis() - lastStep > (unsigned long)stepDelay) {
    lastStep = millis();

    if (curRot != targetRot) {
      int nextRot = (curRot + 1) & 3;
      if (tetroFits(board, curType, nextRot, curX, curY)) curRot = nextRot;
      else curRot = targetRot;
    }
    if (curX < targetX && tetroFits(board, curType, curRot, curX + 1, curY)) curX++;
    else if (curX > targetX && tetroFits(board, curType, curRot, curX - 1, curY)) curX--;

    if (tetroFits(board, curType, curRot, curX, curY + 1)) {
      curY++;
    } else {
      bool topOut = false;
      for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
          if (!tetroCellSet(curType, curRot, r, c)) continue;
          if (curY + r < 0) topOut = true;
          else board[curY + r][curX + c] = 1;
        }
      }

      int anyFull = 0;
      memset(flashRows, 0, sizeof(flashRows));
      for (int r = 0; r < T_ROWS; r++) {
        bool full = true;
        for (int c = 0; c < T_COLS; c++) if (!board[r][c]) full = false;
        if (full) {
          flashRows[r] = 1;
          anyFull++;
        }
      }

      if (anyFull > 0) {
        flashTimer = 6; // 6 кадров мигания (~390 мс) перед схлопыванием
      } else if (topOut) {
        init = false;
        saverRoundFinished = true;
        return;
      } else {
        curType = random(0, 7);
        curRot = 0; curX = 8; curY = -1;
        pickBestMove(curType);
      }
    }
  }

  const int ox = 4, oy = 12, cw = 6, ch = 5;
  display.drawRect(ox - 1, oy - 1, T_COLS * cw + 2, T_ROWS * ch + 2, C_WHITE);

  for (int r = 0; r < T_ROWS; r++) {
    if (flashTimer > 0 && flashRows[r]) {
      // Мигающая сплошная полоса на месте собранного ряда
      if (flashTimer % 2 == 1) {
        display.fillRect(ox, oy + r * ch, T_COLS * cw - 1, ch - 1, C_WHITE);
      }
      continue;
    }
    for (int c = 0; c < T_COLS; c++) {
      if (board[r][c]) {
        display.fillRect(ox + c * cw, oy + r * ch, cw - 1, ch - 1, C_WHITE);
      }
    }
  }
  if (flashTimer == 0) {
    for (int r = 0; r < 4; r++) {
      for (int c = 0; c < 4; c++) {
        if (tetroCellSet(curType, curRot, r, c) && curY + r >= 0) {
          display.fillRect(ox + (curX + c) * cw, oy + (curY + r) * ch, cw - 1, ch - 1, C_WHITE);
        }
      }
    }
  }
}


// =========================================================================
// БЛОК 19В (ЧАСТЬ 2) ИЗ 20: СПУТНИК НА ОРБИТЕ, 3D-КУБ И ДИСПЕТЧЕР СКРИНСЕЙВЕРОВ
// =========================================================================
// 6. Неспешный спутник на орбите Земли
void runSaverPong() {
  unsigned long now = millis();
  unsigned long el = now - saverSceneStartTime;
  if (saverForceReset) {
    saverForceReset = false;
    el = 0;
  }

  // 1. Мерцающие звёзды в верхней части неба
  const uint8_t starX[12] = { 10, 24, 38, 52, 68, 82, 96, 114, 18, 46, 88, 120 };
  const uint8_t starY[12] = { 16, 28, 14, 24, 15, 29, 17, 22,  36, 33, 35, 38 };
  for (int i = 0; i < 12; i++) {
    bool bright = (((now / 450) + i * 3) % 5 != 0);
    if (bright) display.drawPixel(starX[i], starY[i], C_WHITE);
  }

  // 2. Изогнутый горизонт планеты Земля внизу экрана (центр дуги X=64, Y=128, R=82)
  const int earthCx = 64;
  const int earthCy = 128;
  const int earthR  = 82;
  display.drawCircle(earthCx, earthCy, earthR, C_WHITE);
  display.drawCircle(earthCx, earthCy, earthR - 1, C_WHITE);

  // Атмосферное свечение над горизонтом (пунктирная дуга)
  for (int a = -42; a <= 42; a += 6) {
    float rad = (a - 90.0f) * PI / 180.0f;
    int ax = earthCx + (int)(cosf(rad) * (earthR + 3));
    int ay = earthCy + (int)(sinf(rad) * (earthR + 3));
    if (ax >= 2 && ax <= 125 && ay >= 12 && ay <= 63) {
      display.drawPixel(ax, ay, C_WHITE);
    }
  }

  // Медленно плывущие облака и контуры материков на поверхности Земли
  int shift = (int)(now / 260UL);
  for (int k = 0; k < 4; k++) {
    int cx = ((k * 36 + shift) % 140) - 6;
    if (cx >= 8 && cx <= 120) {
      int dx = cx - earthCx;
      int surfY = earthCy - (int)sqrtf((float)max(0, earthR * earthR - dx * dx));
      int yPos = surfY + 4 + (k % 2) * 3;
      if (yPos < 62) {
        display.drawFastHLine(cx - 5, yPos, 11, C_WHITE);
        display.drawFastHLine(cx - 3, yPos - 1, 7, C_WHITE);
      }
    }
  }

  // 3. Неспешный пролёт спутника по высокой орбите (полный проход ~28 секунд)
  float progress = fmod((float)el / 28000.0f, 1.0f);
  int sx = -16 + (int)(progress * 160.0f);
  float arcNorm = ((float)sx - 64.0f) / 64.0f;
  int sy = 24 + (int)(arcNorm * arcNorm * 10.0f);

  // Корпус спутника
  display.fillRoundRect(sx - 4, sy - 3, 9, 7, 1, C_WHITE);
  display.drawPixel(sx - 1, sy - 1, C_BG);
  display.drawPixel(sx + 1, sy - 1, C_BG);

  // Левая и правая солнечные батареи с перемычками
  display.drawFastHLine(sx - 6, sy, 2, C_WHITE);
  display.drawRect(sx - 17, sy - 3, 11, 7, C_WHITE);
  display.drawFastVLine(sx - 13, sy - 3, 7, C_WHITE);
  display.drawFastVLine(sx - 10, sy - 3, 7, C_WHITE);
  display.drawFastHLine(sx - 17, sy, 11, C_WHITE);

  display.drawFastHLine(sx + 5, sy, 2, C_WHITE);
  display.drawRect(sx + 7, sy - 3, 11, 7, C_WHITE);
  display.drawFastVLine(sx + 11, sy - 3, 7, C_WHITE);
  display.drawFastVLine(sx + 14, sy - 3, 7, C_WHITE);
  display.drawFastHLine(sx + 7, sy, 11, C_WHITE);

  // Антенна снизу и мигающий маячок
  display.drawFastVLine(sx, sy + 4, 3, C_WHITE);
  display.drawFastHLine(sx - 2, sy + 7, 5, C_WHITE);
  if ((now / 350) % 2 == 0) {
    display.fillCircle(sx, sy - 5, 1, C_WHITE);
  }

  // Радиоволны от антенны к Земле
  int wavePhase = (now / 260) % 3;
  for (int w = 0; w < 2; w++) {
    int rWave = 4 + ((wavePhase + w * 2) % 3) * 3;
    display.drawCircleHelper(sx, sy + 7, rWave, 4, C_WHITE);
    display.drawCircleHelper(sx, sy + 7, rWave, 8, C_WHITE);
  }

  if (el > 28000UL) {
    saverRoundFinished = true;
  }
}

// 7. 3D-Куб в пространстве
void runSaver3DCube() {
  const int CUBE_VERTS = 8;
  const int CUBE_EDGES = 12;
  static float dirA = 1.0f, dirB = 1.0f, spdA = 700.0f, spdB = 1100.0f;
  static bool init = false;
  if (saverForceReset) { init = false; saverForceReset = false; }

  if (!init) {
    dirA = random(0, 2) ? 1.0f : -1.0f;
    dirB = random(0, 2) ? 1.0f : -1.0f;
    spdA = random(550, 950);
    spdB = random(850, 1400);
    init = true;
  }

  float a = dirA * (millis() / spdA), b = dirB * (millis() / spdB);
  float v[CUBE_VERTS][3] = {
    {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},
    {-1,-1, 1},{1,-1, 1},{1,1, 1},{-1,1, 1}
  };
  int px[CUBE_VERTS], py[CUBE_VERTS];
  for (int i = 0; i < CUBE_VERTS; i++) {
    float x = v[i][0], y = v[i][1], z = v[i][2];
    float x1 = x * cos(a) - z * sin(a);
    float z1 = x * sin(a) + z * cos(a);
    float y2 = y * cos(b) - z1 * sin(b);
    float z2 = y * sin(b) + z1 * cos(b) + 3.4f;
    px[i] = 64 + (int)((x1 * 64.0f) / z2);
    py[i] = 36 + (int)((y2 * 64.0f) / z2);
  }
  const int e[CUBE_EDGES][2] = {{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
  for (int i = 0; i < CUBE_EDGES; i++) {
    display.drawLine(px[e[i][0]], py[e[i][0]], px[e[i][1]], py[e[i][1]], C_WHITE);
  }
  if (millis() - saverSceneStartTime > 22000UL) {
    init = false;
    saverRoundFinished = true;
  }
}

void drawScreensaverMode() {
  unsigned long now = millis();
  int holidayCode = getHolidayScreenCode();
  int totalSavers = (holidayCode > 0) ? 9 : 8;

  if (screensaverType >= totalSavers || screensaverType < 0 || saverRoundFinished || (now - saverSceneStartTime > 60000UL)) {
    if (!saverRoundFinished) saverForceReset = true;
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(totalSavers);
  }

  if (screensaverType == 0) runSaverArkanoid();
  else if (screensaverType == 1) runSaverSpaceInvaders();
  else if (screensaverType == 2) runSaverStars();
  else if (screensaverType == 3) runSaverSnake();
  else if (screensaverType == 4) runSaverCatLife();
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
    else if (holidayCode == 7) hTxt = "С ДР, KOTOBOT!";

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
    if (now - saverSceneStartTime > 22000UL) saverRoundFinished = true;
  }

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
// === КОНЕЦ БЛОКА 19В ===


// =========================================================================
// БЛОК 20А ИЗ 20: ВЕБ-ПУЛЬТ KOTOBOT V8.5 В PROGMEM (С ВКЛАДКОЙ «ДНЕВНИК»)
// =========================================================================
const char WEB_HEAD[] PROGMEM = R"rawliteral(<!DOCTYPE html><html lang='ru'><head>
<meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>KotoBot V8.5</title><style>
*{box-sizing:border-box}body{font-family:sans-serif;background:#0f172a;color:#f8fafc;margin:0 auto;padding:10px;max-width:460px}
h2{text-align:center;color:#38bdf8;margin:4px 0 10px;font-size:20px}
.tabs{display:grid;grid-template-columns:1fr 1fr 1fr 1fr;gap:5px;margin-bottom:10px}
.tab{background:#1e293b;color:#94a3b8;padding:10px 2px;border-radius:9px;font-size:12px;font-weight:bold;border:1px solid #334155}
.tab.act{background:#0284c7;color:#fff;border-color:#38bdf8}
.pane{display:none}.pane.act{display:block}
.card{background:#1e293b;border-radius:11px;padding:11px;margin-bottom:9px}
.title{font-size:11px;text-transform:uppercase;color:#94a3b8;margin-bottom:7px;letter-spacing:.4px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:7px}
.grid3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:7px}
button{background:#334155;color:#fff;border:none;padding:10px 5px;border-radius:8px;font-size:12.5px;font-weight:bold;cursor:pointer}
button:active{opacity:.85}button:disabled{opacity:.5;cursor:not-allowed}.accent{background:#0284c7}.tama{background:#059669}.mute{background:#b45309}.danger{background:#be123c}.purp{background:#7c3aed}
.row{display:flex;gap:7px;margin-bottom:7px}
input,select{flex:1;padding:9px;border-radius:8px;border:1px solid #475569;background:#0f172a;color:#fff;font-size:13.5px;width:100%}
#reply,#diaryBox{margin-top:8px;padding:10px;border-radius:8px;background:#0f172a;border:1px solid #334155;font-size:13.5px;color:#e0f2fe;min-height:42px;white-space:pre-wrap;word-wrap:break-word;line-height:1.45}
.err{margin-top:7px;padding:8px;border-radius:8px;background:#450a0a;border:1px solid #ef4444;color:#fecaca;font-size:12.5px;display:none}
.st{margin-top:6px;font-size:12.5px;color:#38bdf8}
.pbar{width:100%;height:10px;background:#0f172a;border:1px solid #334155;border-radius:6px;overflow:hidden;margin-top:7px;display:none}
.pfill{height:100%;width:0%;background:#10b981;transition:width .15s}
</style></head><body><h2>KotoBot V8.5</h2>
<div class='tabs'>
<button id='t0' class='tab act' onclick='sw(0)'>Пульт</button>
<button id='t1' class='tab' onclick='sw(1)'>Характер</button>
<button id='t2' class='tab' onclick='sw(2)'>Дневник</button>
<button id='t3' class='tab' onclick='sw(3)'>Настройки</button>
</div>
<div id='p0' class='pane act'>
<div class='card'><div class='title'>Анекдот от ИИ (Экран 9)</div>
<button class='accent' style='width:100%;padding:11px;font-size:14px' onclick="cmd('joke=1')">Рассказать новый анекдот</button>
<div id='reply'>Загрузка...</div><div id='aiErr' class='err'></div></div>
<div class='card'><div class='title'>Тамагочи-Кот (Экран 5)</div><div class='grid3'>
<button class='accent' onclick="cmd('t_food=1')">Покормить</button>
<button class='tama' onclick="cmd('t_play=1')">Поиграть</button>
<button class='tama' onclick="cmd('t_sleep=1')">Сон / Бодрость</button>
</div></div>
<div class='card'><div class='title'>Быстрое управление</div><div class='grid'>
<button class='accent' onclick="cmd('mood=1')">Сменить глаза</button>
<button class='accent' onclick="cmd('sound=1')">Мелодия (18)</button>
<button class='accent' onclick="cmd('bright=1')">Яркость OLED</button>
<button id='muteBtn' class='tama' onclick='tMute()'>Звук: ВКЛ</button>
<button id='touchBtn' class='tama' style='grid-column:span 2' onclick='tTouch()'>Тач-кнопка: ВКЛ</button>
</div></div>
<div class='card'><div class='title'>Все 20 экранов и заставки</div><div class='grid3'>
<button onclick="cmd('page=0')">0. Глаза</button>
<button class='purp' onclick="cmd('page=1')">1. Морфинг</button>
<button onclick="cmd('page=2')">2. Часы</button>
<button class='accent' onclick="cmd('page=3')">3. Погода (5)</button>
<button class='accent' onclick="cmd('page=4')">4. Открытки</button>
<button class='tama' onclick="cmd('page=5')">5. Тамагочи</button>
<button class='accent' onclick="cmd('page=6')">6. Валюты</button>
<button class='accent' onclick="cmd('page=7')">7. Календарь</button>
<button class='accent' onclick="cmd('page=8')">8. Событие</button>
<button class='accent' onclick="cmd('joke=1')">9. Анекдот</button>
<button class='accent' onclick="cmd('rps=1')">10. К-Н-Б</button>
<button class='accent' onclick="cmd('d6=1')">11. Кубик D6</button>
<button class='accent' onclick="cmd('coin=1')">12. Монетка</button>
<button class='accent' onclick="cmd('dpoly=1')">13. D12 / D20</button>
<button class='accent' onclick="cmd('page=14')">14. Луна</button>
<button class='accent' onclick="cmd('page=15')">15. Солнце</button>
<button class='tama' onclick="cmd('page=16')">16. Система</button>
<button class='accent' onclick="cmd('page=17')">17. Руны/Таро</button>
<button class='accent' onclick="cmd('page=18')">18. Телепат</button>
<button class='accent' onclick="cmd('page=19')">19. Алхимик</button>
<button class='tama' style='grid-column:span 3' onclick="cmd('saver=1')">Умная заставка (8 режимов)</button>
</div></div></div>)rawliteral";
const char WEB_TAIL[] PROGMEM = R"rawliteral(<div id='p1' class='pane'>
<div class='card'><div class='title'>Характер KotoBot (10 режимов)</div><div class='grid'>
<button class='tama' onclick="cmd('char=0')">Дружелюбный</button>
<button class='tama' onclick="cmd('char=1')">Весельчак</button>
<button class='tama' onclick="cmd('char=2')">Ворчун</button>
<button class='tama' onclick="cmd('char=3')">Соня</button>
<button class='tama' onclick="cmd('char=4')">Киборг</button>
<button class='tama' onclick="cmd('char=5')">Романтик</button>
<button class='tama' onclick="cmd('char=6')">Кот-Обжора</button>
<button class='accent' onclick="cmd('char=7')">Мультяшка</button>
<button class='accent' onclick="cmd('char=8')">Пришелец</button>
<button class='accent' onclick="cmd('char=9')">Аниме</button>
</div></div>
<div class='card'><div class='title'>Реакции Кавай-мордочки (Экран 1)</div><div class='grid3'>
<button class='purp' onclick="cmd('kawaii=1')">Погладить</button>
<button class='purp' onclick="cmd('kawaii=2')">Удивить</button>
<button class='purp' onclick="cmd('kawaii=3')">Подразнить</button>
</div></div>
<div class='card'><div class='title'>Управление Живой открыткой (Экран 4)</div><div class='grid'>
<button class='accent' onclick="cmd('card_next=1')">Следующий сюжет</button>
<button class='tama' onclick="cmd('card_dn=1')">День / Ночь</button>
<button class='tama' style='grid-column:span 2' onclick="cmd('card_seas=1')">Сменить сезон (Зима/Весна/Лето/Осень)</button>
</div></div></div>
<div id='p2' class='pane'>
<div class='card'><div class='title'>Бортовой дневник KotoBot</div>
<button class='purp' style='width:100%;padding:11px;font-size:14px' onclick="cmd('diary=1')">Сделать запись в дневнике сейчас</button>
<div id='diaryBox'>Дневник пока пуст...</div>
<div id='diaryStat' class='st'></div></div></div>
<div id='p3' class='pane'>
<div class='card'><div class='title'>API-ключ нейросети (ИИ)</div><div class='row'><select id='prov' onchange='loadKey()'>
<option value='0'>Z.ai GLM-4.5-Flash (Бесплатно)</option>
<option value='3'>GigaChat (Сбер)</option>
<option value='1'>DeepSeek</option>
<option value='2'>Alibaba Qwen</option>
</select></div><div class='row'><input id='apikey' type='text' placeholder='Вставьте API-ключ...'>
<button class='tama' style='width:auto;padding:0 12px' onclick='saveKey()'>Сохранить</button></div><div id='keySt' class='st'></div></div>
<div class='card'><div class='title'>Город и часовой пояс</div>
<div class='row'><select id='cPre' onchange='pickPre()'>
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
<div class='row'><input id='cityIn' placeholder='Город'><input id='tzIn' style='max-width:95px' placeholder='TZ'></div>
<button class='tama' style='width:100%' onclick='saveCity()'>Применить город</button>
<div id='citySt' class='st'></div></div>
<div class='card'><div class='title'>Настройка Wi-Fi и прошивка с телефона</div>
<div class='row'><button class='tama' style='width:100%' onclick='scanWifi()'>Найти сети Wi-Fi</button></div>
<div class='row'><select id='wList' onchange='pickW()' style='display:none'></select></div>
<div class='row'><input id='wSsid' placeholder='Имя сети Wi-Fi'></div>
<div class='row'><input id='wPass' type='text' placeholder='Пароль от Wi-Fi'></div>
<button class='accent' style='width:100%' onclick='saveWifi()'>Сохранить Wi-Fi и перезагрузить</button>
<div id='wSt' class='st'></div>
<button class='danger' style='width:100%;margin-top:8px' onclick='resetWifi()'>Сбросить Wi-Fi</button>
<div style='margin-top:12px;border-top:1px solid #334155;padding-top:10px'>
<input type='file' id='otaFile' accept='.bin' style='margin-bottom:7px'>
<button id='otaBtn' class='mute' style='width:100%;padding:11px' onclick='uploadBin()'>Прошить выбранный .bin с телефона</button>
<div id='otaBar' class='pbar'><div id='otaFill' class='pfill'></div></div>
<div id='otaSt' class='st'></div></div></div></div>
<script>
const $=id=>document.getElementById(id);
let otaBusy=false;
function sw(n){for(let i=0;i<4;i++){$('t'+i).className='tab'+(i===n?' act':'');$('p'+i).className='pane'+(i===n?' act':'');}}
function cmd(q){if(otaBusy)return;if(q==='joke=1')$('reply').innerText='Подбираю свежий анекдот...';if(q==='diary=1')$('diaryBox').innerText='KotoBot задумался и пишет запись...';fetch('/cmd?'+q+'&t='+Date.now(),{cache:'no-store'}).catch(()=>{});}
function applyBtns(m,l){let mb=$('muteBtn'),tb=$('touchBtn');mb.innerText=m?'Звук: ВЫКЛ':'Звук: ВКЛ';mb.className=m?'mute':'tama';tb.innerText=l?'Тач-кнопка: ВЫКЛ (Блок)':'Тач-кнопка: ВКЛ';tb.className=l?'mute':'tama';}
async function tMute(){let r=await(await fetch('/cmd?mute=1&t='+Date.now(),{cache:'no-store'})).text();applyBtns(r==='MUTED',$('touchBtn').className==='mute');}
async function tTouch(){let r=await(await fetch('/cmd?touch=1&t='+Date.now(),{cache:'no-store'})).text();applyBtns($('muteBtn').className==='mute',r==='LOCKED');}
function updUi(d){if(d.text&&$('reply').innerText!==d.text)$('reply').innerText=d.text;if(d.diary&&$('diaryBox').innerText!==d.diary)$('diaryBox').innerText=d.diary;if(d.dstat)$('diaryStat').innerText=d.dstat;let eb=$('aiErr');if(d.error&&d.error.length>0){eb.style.display='block';eb.innerText='Ошибка ИИ: '+d.error;}else{eb.style.display='none';}if(typeof d.muted==='boolean')applyBtns(d.muted,d.locked);}
async function syncSt(){if(otaBusy)return null;try{let d=await(await fetch('/status?t='+Date.now(),{cache:'no-store'})).json();if(!d.busy)updUi(d);return d;}catch(e){return null;}}
async function loadKey(){let p=$('prov').value;$('keySt').innerText='Загружаю...';let k=await(await fetch('/getkey?prov='+p,{cache:'no-store'})).text();$('apikey').value=k;$('keySt').innerText=k?'Ключ загружен':'Ключ не задан';}
async function saveKey(){let k=$('apikey').value.trim(),p=$('prov').value;$('keySt').innerText='Сохраняю...';let r=await fetch('/savekey?prov='+p+'&key='+encodeURIComponent(k),{cache:'no-store'});$('keySt').innerText=await r.text();}
function pickPre(){let v=$('cPre').value;if(!v)return;let p=v.split('|');$('cityIn').value=p[0];$('tzIn').value=p[1];}
async function saveCity(){let c=$('cityIn').value.trim(),z=$('tzIn').value.trim();if(!c)return;$('citySt').innerText='Обновляю...';let r=await fetch('/savecity?city='+encodeURIComponent(c)+'&tz='+encodeURIComponent(z),{cache:'no-store'});$('citySt').innerText=await r.text();}
async function scanWifi(){$('wSt').innerText='Сканирую...';try{let r=await(await fetch('/scanwifi?t='+Date.now(),{cache:'no-store'})).json();let s=$('wList');s.innerHTML='<option value="">-- Сети ('+r.length+') --</option>';r.forEach(n=>{let o=document.createElement('option');o.value=n.s;o.text=n.s+' ('+n.r+' dBm)';s.appendChild(o);});s.style.display='block';$('wSt').innerText='Найдено: '+r.length;}catch(e){$('wSt').innerText='Ошибка поиска';}}
function pickW(){let v=$('wList').value;if(v)$('wSsid').value=v;}
async function saveWifi(){let s=$('wSsid').value.trim(),p=$('wPass').value;if(!s)return;$('wSt').innerText='Перезагрузка...';try{await fetch('/savewifi?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(p),{cache:'no-store'});}catch(e){}}
function resetWifi(){if(confirm('Сбросить Wi-Fi?'))fetch('/cmd?resetwifi=1',{cache:'no-store'});}
function uploadBin(){let f=$('otaFile').files[0];if(!f){$('otaSt').innerText='Сначала выберите .bin файл!';return;}if(!f.name.toLowerCase().endsWith('.bin')){$('otaSt').innerText='Ошибка: нужен файл с расширением .bin';return;}otaBusy=true;$('otaBtn').disabled=true;$('otaBar').style.display='block';$('otaFill').style.width='0%';$('otaSt').innerText='Подготовка к прошивке...';let fd=new FormData();fd.append('update',f,f.name);let xhr=new XMLHttpRequest();xhr.upload.onprogress=e=>{if(e.lengthComputable){let pct=Math.round((e.loaded*100)/e.total);$('otaFill').style.width=pct+'%';$('otaSt').innerText='Загрузка: '+pct+'% ('+Math.round(e.loaded/1024)+' КБ)';}};xhr.onload=()=>{otaBusy=false;$('otaBtn').disabled=false;if(xhr.status===200){$('otaFill').style.width='100%';$('otaSt').innerText=xhr.responseText||'Готово! Перезагрузка...';}else{$('otaSt').innerText='Ошибка: '+(xhr.responseText||xhr.status);}};xhr.onerror=()=>{otaBusy=false;$('otaBtn').disabled=false;$('otaSt').innerText='Файл передан, робот перезагружается...';};xhr.open('POST','/update?sz='+f.size,true);xhr.send(fd);}
window.onload=async()=>{let d=await syncSt();if(d&&typeof d.prov==='number')$('prov').value=d.prov;loadKey();};
setInterval(syncSt,3500);
</script></body></html>)rawliteral";

// Потоковая отдача HTML из Flash PROGMEM без фрагментации RAM
void handleAppPage() {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Connection", "close");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");
  server.sendContent_P(WEB_HEAD);
  server.sendContent_P(WEB_TAIL);
  server.sendContent("");
}
// === КОНЕЦ БЛОКА 20А ===


// =========================================================================
// БЛОК 20Б ИЗ 20: ОБРАБОТЧИКИ ВЕБ-ПУЛЬТА, ДНЕВНИК И ОБНОВЛЕНИЕ OTA
// =========================================================================
bool pendingJokeRequest = false;
bool pendingDiaryRequest = false;
bool pendingWeatherUpdate = false;
bool touchLocked = false;
extern int rtMode;
extern int rtState;

String diaryText = "Привет! Я только включился и осматриваюсь на столе.";
int todayPetsCount = 0;

void generateDiaryEntry() {
  stopBuzzerTone();
  struct tm t;
  char timePrefix[24] = "";
  if (getFastLocalTime(&t)) {
    snprintf(timePrefix, sizeof(timePrefix), "[%02d:%02d] ", t.tm_hour, t.tm_min);
  }

  String reply = "";
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED && !aiApiKey.isEmpty()) {
    String prompt = "Ты маленький настольный робот-кот KotoBot. Напиши короткую душевную запись (1-2 предложения) в свой личный дневник от первого лица о том, как проходит день. Учти факты: город " + city +
                    ", за окном " + String((int)round(temperature)) + "C (" + weatherDesc + "), хозяин погладил тебя сегодня " + String(todayPetsCount) +
                    " раз, сытость кота " + String(catFood) + "%. Без смайлов и вступлений.";
    reply = askAiAssistant(prompt, 18000, true, 200);
    stopBuzzerTone();
  }

  bool hasCyr = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);
  if (hasCyr && reply.length() >= 10) {
    diaryText = String(timePrefix) + reply;
  } else {
    String fb = String(timePrefix) + "Сижу на столе в г. " + city + ". За окном " + String((int)round(temperature)) + "C (" + weatherDesc + "). ";
    if (todayPetsCount > 0) fb += "Хозяин погладил меня " + String(todayPetsCount) + " раз — мур-мур! ";
    else fb += "Жду, когда меня погладят по сенсору. ";
    fb += "Сытость: " + String(catFood) + "%.";
    diaryText = fb;
  }
}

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
      if (currentPage == 4 && p != 4) exitLivePostcardCleanup();
      if (currentPage == 1 && p == 1) {
        const int happyPool[7] = { 6, 7, 8, 9, 10, 11, 35 };
        setNextEmotion(happyPool[random(0, 7)], true, 1200UL);
      } else if (currentPage == 2 && p == 2) clockSubPage = (clockSubPage + 1) % 2;
      else if (currentPage == 3 && p == 3) weatherSubPage = (weatherSubPage + 1) % 5;
      else if (currentPage == 6 && p == 6) pendingRatesUpdate = true;
      else if (currentPage == 7 && p == 7) calMonthOffset = (calMonthOffset + 1) % 12;
      else if (currentPage == 15 && p == 15) sunSubPage = (sunSubPage + 1) % 2;
      else if (currentPage == 17 && p == 17) {
        rtMode = (rtMode + 1) % 2;
        rtState = 0;
      } else {
        currentPage = p; clockSubPage = 0; weatherSubPage = 0; calMonthOffset = 0; sunSubPage = 0;
        if (currentPage == 1) setNextEmotion(0, false, 900UL);
        else if (currentPage == 4) postcardInitialized = false;
        else if (currentPage == 17) initRuneTarot();
        else if (currentPage == 18) initBinaryTelepath();
        else if (currentPage == 19) initAlchemistGame();
      }
      if (p != 1) playTapSound();
    }
  }
  if (server.hasArg("kawaii")) {
    int kAct = server.arg("kawaii").toInt();
    if (currentPage == 4) exitLivePostcardCleanup();
    currentPage = 1;
    if (kAct == 1) {
      const int happyPool[7] = { 6, 7, 8, 9, 10, 11, 35 };
      setNextEmotion(happyPool[random(0, 7)], true, 1200UL);
    } else if (kAct == 2) {
      const int curiousPool[8] = { 12, 13, 14, 15, 16, 17, 32, 33 };
      setNextEmotion(curiousPool[random(0, 8)], true, 1200UL);
    } else if (kAct == 3) {
      const int grumpyPool[8] = { 23, 24, 25, 26, 27, 30, 31, 34 };
      setNextEmotion(grumpyPool[random(0, 8)], true, 1200UL);
    } else {
      setNextEmotion(0, true, 1200UL);
    }
  }
  if (server.hasArg("mood")) {
    if (currentPage == 4) exitLivePostcardCleanup();
    currentPage = 0;
    currentMood = getNextCharacterMood();
    affectionLevel = min(100, affectionLevel + 5);
    todayPetsCount++;
    saveAffection();
    playTapSound();
  }
  if (server.hasArg("char")) {
    if (currentPage == 4) exitLivePostcardCleanup();
    currentPage = 0;
    setRobotCharacter(server.arg("char").toInt());
    charBannerUntil = now + 2500UL;
    playHappySound();
  }
  if (server.hasArg("sound"))  playRandomMelody();
  if (server.hasArg("bright")) { setOledContrast(!highBrightness); playTapSound(); }

  if (server.hasArg("mute")) {
    soundMuted = !soundMuted;
    prefs.begin("kotobot", false);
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

  if (server.hasArg("t_food"))  { if (currentPage == 4) exitLivePostcardCleanup(); currentPage = 5; feedTamagotchiCat(); }
  if (server.hasArg("t_play"))  { if (currentPage == 4) exitLivePostcardCleanup(); currentPage = 5; playTamagotchiCat(); }
  if (server.hasArg("t_sleep")) { if (currentPage == 4) exitLivePostcardCleanup(); currentPage = 5; toggleSleepTamagotchiCat(); }

  if (server.hasArg("card_next")) { currentPage = 4; startLivePostcard(0, true); playTapSound(); }
  if (server.hasArg("card_dn"))   { currentPage = 4; postcardNightOverride = isPostcardNightNow() ? 0 : 1; playTapSound(); }
  if (server.hasArg("card_seas")) { currentPage = 4; startLivePostcard(postcardSeason + 1, false); playTapSound(); }

  if (server.hasArg("joke"))  { if (currentPage == 4) exitLivePostcardCleanup(); currentPage = 9; pendingJokeRequest = true; aiThought = "Подбираю свежий анекдот..."; playTapSound(); }
  if (server.hasArg("diary")) { pendingDiaryRequest = true; playTapSound(); }
  if (server.hasArg("rps"))   { if (currentPage == 4) exitLivePostcardCleanup(); startRpsGame(); currentPage = 10; }
  if (server.hasArg("d6"))    { if (currentPage == 4) exitLivePostcardCleanup(); rollDiceD6(); currentPage = 11; }
  if (server.hasArg("coin"))  { if (currentPage == 4) exitLivePostcardCleanup(); flipCoin(); currentPage = 12; }
  if (server.hasArg("dpoly")) { if (currentPage == 4) exitLivePostcardCleanup(); rollDicePoly(false); currentPage = 13; }
  if (server.hasArg("saver")) {
    if (currentPage == 4) exitLivePostcardCleanup();
    autoScreensaverActive = true;
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(getHolidayScreenCode() > 0 ? 9 : 8);
    playTapSound();
  }
  if (server.hasArg("resetwifi")) {
    prefs.begin("kotobot", false);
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
void handleWebStatus() {
  server.sendHeader("Connection", "close");
  JSONVar obj;
  obj["busy"]   = (pendingJokeRequest || pendingDiaryRequest);
  obj["text"]   = aiThought;
  obj["diary"]  = diaryText;
  obj["dstat"]  = "Поглаживаний сегодня: " + String(todayPetsCount) + " | Дружба: " + String(affectionLevel) + "%";
  obj["error"]  = lastAiError;
  obj["muted"]  = soundMuted;
  obj["locked"] = touchLocked;
  obj["prov"]   = aiProvider;
  String out = JSON.stringify(obj);
  obj = undefined;
  server.send(200, "application/json", out);
}

void handleGetKey() {
  server.sendHeader("Connection", "close");
  int prov = server.hasArg("prov") ? server.arg("prov").toInt() : 0;
  prefs.begin("kotobot", true);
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
  prefs.begin("kotobot", false);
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
    if (currentPage == 4) exitLivePostcardCleanup();
    city = newCity;
    if (newTz.length() > 0) tzString = newTz;
    cachedCoordsCity = "";
    saveConfig(wifiSsid, wifiPass, city, tzString);
    setenv("TZ", tzString.c_str(), 1); tzset();
    getWeatherAndForecast();
    currentPage = 3; weatherSubPage = 0; autoScreensaverActive = false; lastUserInteraction = millis();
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
    if (s.length() > 0) { arr[idx]["s"] = s; arr[idx]["r"] = WiFi.RSSI(i); idx++; }
  }
  WiFi.scanDelete();
  String out = JSON.stringify(arr);
  arr = undefined;
  server.send(200, "application/json", out);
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

void drawOtaOledProgress(size_t written, size_t totalSize) {
  static unsigned long lastOtaDraw = 0;
  unsigned long now = millis();
  if (written > 0 && totalSize > 0 && written < totalSize && (now - lastOtaDraw < 140UL)) return;
  lastOtaDraw = now;

  display.clearDisplay();
  display.fillRect(0, 0, 128, 12, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(18, 10);
  u8g2_for_adafruit_gfx.print("ПРОШИВКА OTA...");

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  if (totalSize > 0) {
    int pct = constrain((int)((written * 100ULL) / totalSize), 0, 100);
    String pStr = String(pct) + "% (" + String(written / 1024) + " КБ)";
    int pw = u8g2_for_adafruit_gfx.getUTF8Width(pStr.c_str());
    u8g2_for_adafruit_gfx.setCursor(max(2, (128 - pw) / 2), 29);
    u8g2_for_adafruit_gfx.print(pStr);

    display.drawRoundRect(8, 36, 112, 12, 3, C_WHITE);
    int fillW = (pct * 108) / 100;
    if (fillW > 0) display.fillRect(10, 38, fillW, 8, C_WHITE);
  } else {
    String kbStr = "Принято: " + String(written / 1024) + " КБ";
    int kw = u8g2_for_adafruit_gfx.getUTF8Width(kbStr.c_str());
    u8g2_for_adafruit_gfx.setCursor(max(2, (128 - kw) / 2), 34);
    u8g2_for_adafruit_gfx.print(kbStr);
  }

  u8g2_for_adafruit_gfx.setCursor(10, 60);
  u8g2_for_adafruit_gfx.print("Не отключайте питание");
  pushFrame();
}

void setupWebServerRoutes() {
  static size_t otaExpectedSize = 0;
  static size_t otaWrittenBytes = 0;

  server.on("/", HTTP_GET, handleAppPage);
  server.on("/cmd", HTTP_GET, handleWebCmd);
  server.on("/status", HTTP_GET, handleWebStatus);
  server.on("/getkey", HTTP_GET, handleGetKey);
  server.on("/savekey", HTTP_GET, handleSaveKey);
  server.on("/savecity", HTTP_GET, handleSaveCity);
  server.on("/scanwifi", HTTP_GET, handleScanWifi);
  server.on("/savewifi", HTTP_GET, handleSaveWifi);
  server.on("/update", HTTP_POST, []() {
    server.sendHeader("Connection", "close");
    bool ok = !Update.hasError() && (otaWrittenBytes > 0);
    if (ok) {
      drawOtaOledProgress(otaWrittenBytes, otaWrittenBytes);
      playHappySound();
    }
    server.send(ok ? 200 : 500, "text/plain; charset=utf-8", ok ? "Успешно! Перезагрузка..." : "Ошибка записи .bin");
    delay(700);
    if (ok) ESP.restart();
  }, []() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      stopBuzzerTone();
      display.invertDisplay(false);
      setOledContrast(true);
      otaWrittenBytes = 0;
      otaExpectedSize = server.hasArg("sz") ? (size_t)server.arg("sz").toInt() : 0;
      drawOtaOledProgress(0, otaExpectedSize);
      Update.begin(otaExpectedSize > 0 ? otaExpectedSize : UPDATE_SIZE_UNKNOWN);
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      size_t w = Update.write(upload.buf, upload.currentSize);
      otaWrittenBytes += w;
      drawOtaOledProgress(otaWrittenBytes, otaExpectedSize);
      yield();
    } else if (upload.status == UPLOAD_FILE_END) {
      Update.end(true);
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
      Update.abort();
      otaWrittenBytes = 0;
    }
  });
  server.begin();
}
// === КОНЕЦ БЛОКА 20Б ===


// =========================================================================
// БЛОК 20В (ЧАСТЬ 1) ИЗ 20: ДЕЙСТВИЯ ТАЧ-КНОПКИ, МУРЛЫКАНЬЕ И ПАСХАЛКИ
// =========================================================================
unsigned long superCatUntil = 0;
unsigned long purrHeartsUntil = 0;
int petStreakCount = 0;
unsigned long lastPetTapTime = 0;
bool diagScreenActive = false;
String activeFortune = "";
unsigned long fortuneUntil = 0;

const char* const cookieFortunes[15] PROGMEM = {
  "Сегодня тебе крупно повезёт!",
  "Жди приятный сюрприз вечером.",
  "Самое время выпить вкусный чай!",
  "Твоя идея сработает на 100%.",
  "KotoBot одобряет твои планы, мяу!",
  "Сегодня день удачных покупок.",
  "Не забудь хорошо отдохнуть!",
  "Скоро придут отличные новости.",
  "Звёзды говорят: пора действовать!",
  "Удача сегодня на твоей стороне.",
  "Тебя ждёт весёлая встреча.",
  "Сделай паузу и улыбнись миру!",
  "Сегодня ты найдёшь то, что искал.",
  "Отличный день для новых побед!",
  "Погладь KotoBot — и всё сложится!"
};

String getNextUniqueFortune() {
  static int fBag[15], fPos = 99, lastF = -1;
  if (fPos >= 15) {
    for (int i = 0; i < 15; i++) fBag[i] = i;
    for (int i = 14; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = fBag[i]; fBag[i] = fBag[j]; fBag[j] = tmp;
    }
    if (fBag[0] == lastF) {
      int tmp = fBag[0]; fBag[0] = fBag[14]; fBag[14] = tmp;
    }
    fPos = 0;
  }
  lastF = fBag[fPos++];
  return String(FPSTR(cookieFortunes[lastF]));
}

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

  int nextChar = getNextUniqueCharacter();
  setRobotCharacter(nextChar);
  charBannerUntil = now + 2400UL;
  lastRandomMood = now;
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
    todayPetsCount++;
    saveAffection();

    if (millis() - lastPetTapTime < 4500UL) petStreakCount++;
    else petStreakCount = 1;
    lastPetTapTime = millis();

    if (petStreakCount >= 3) {
      petStreakCount = 0;
      purrHeartsUntil = millis() + 2800UL;
      playPurrSound();
    } else {
      playTapSound();
    }
  } else if (currentPage == 1) {
    const int happyPool[7] = { 6, 7, 8, 9, 10, 11, 35 };
    setNextEmotion(happyPool[random(0, 7)], false, 1200UL);
    todayPetsCount++;

    if (millis() - lastPetTapTime < 4500UL) petStreakCount++;
    else petStreakCount = 1;
    lastPetTapTime = millis();

    if (petStreakCount >= 3) {
      petStreakCount = 0;
      purrHeartsUntil = millis() + 2800UL;
      playPurrSound();
    } else {
      playRoboSpeech(3);
    }
  } else if (currentPage == 2)  { clockSubPage = (clockSubPage + 1) % 2; playTapSound(); }
  else if (currentPage == 3)    { weatherSubPage = (weatherSubPage + 1) % 5; playTapSound(); }
  else if (currentPage == 4)    { startLivePostcard(0, true); playTapSound(); }
  else if (currentPage == 5)    feedTamagotchiCat();
  else if (currentPage == 6)    { pendingRatesUpdate = true; playTapSound(); }
  else if (currentPage == 7)    { calMonthOffset = (calMonthOffset + 1) % 12; playTapSound(); }
  else if (currentPage == 9)    { pendingJokeRequest = true; playTapSound(); }
  else if (currentPage == 10)   { startRpsGame(); currentPage = 10; }
  else if (currentPage == 11)   { rollDiceD6(); currentPage = 11; }
  else if (currentPage == 12)   { flipCoin(); currentPage = 12; }
  else if (currentPage == 13)   { rollDicePoly(false); currentPage = 13; }
  else if (currentPage == 15)   { sunSubPage = (sunSubPage + 1) % 2; playTapSound(); }
  else if (currentPage == 17) {
    if (rtState == 0 || rtState == 2) triggerRuneTarotDraw();
  } else if (currentPage == 18) {
    if (btStep == 0) {
      btStep = 1;
      buildBinaryCardGrid(btCardOrder[0]);
      playTapSound();
    } else if (btStep >= 1 && btStep <= 5) {
      int bitIdx = btCardOrder[btStep - 1];
      btGuess |= (1 << bitIdx);
      if (btStep < 5) {
        btStep++;
        buildBinaryCardGrid(btCardOrder[btStep - 1]);
        playTapSound();
      } else {
        btStep = 6;
        playSecretMelody();
      }
    } else {
      initBinaryTelepath();
      playTapSound();
    }
  } else if (currentPage == 19) {
    if (alchStep < 5)       { alchStep++; playTapSound(); }
    else if (alchStep == 5) { alchStep = 6; playSecretMelody(); }
    else                    { initAlchemistGame(); playTapSound(); }
  } else playTapSound();
}
void handleDoubleTapAction() {
  if (currentPage == 1) {
    const int curiousPool[8] = { 12, 13, 14, 15, 16, 17, 32, 33 };
    setNextEmotion(curiousPool[random(0, 8)], false, 1200UL);
    playRoboSpeech(1);
  } else if (currentPage == 3) {
    pendingWeatherUpdate = true;
    playTapSound();
  } else if (currentPage == 4) {
    postcardNightOverride = isPostcardNightNow() ? 0 : 1;
    playTapSound();
  } else if (currentPage == 5) {
    playTamagotchiCat();
  } else if (currentPage == 13) {
    rollDicePoly(true);
    currentPage = 13;
  } else if (currentPage == 17) {
    rtMode = (rtMode + 1) % 2;
    initRuneTarot();
    playTapSound();
  } else if (currentPage == 18 && btStep >= 1 && btStep <= 5) {
    if (btStep < 5) {
      btStep++;
      buildBinaryCardGrid(btCardOrder[btStep - 1]);
      playTapSound();
    } else {
      btStep = 6;
      playSecretMelody();
    }
  } else {
    setOledContrast(!highBrightness);
    playTapSound();
  }
}

void handleTripleTapAction() {
  if (currentPage == 1) {
    const int grumpyPool[8] = { 23, 24, 25, 26, 27, 30, 31, 34 };
    setNextEmotion(grumpyPool[random(0, 8)], false, 1200UL);
    playRoboSpeech(4);
  } else if (currentPage == 4) {
    startLivePostcard(postcardSeason + 1, false);
    playHappySound();
  } else if (currentPage == 5) {
    toggleSleepTamagotchiCat();
  } else if (currentPage == 13) {
    activeFortune = getNextUniqueFortune();
    fortuneUntil = millis() + 4500UL;
    playSecretMelody();
  } else if (currentPage == 18) {
    initBinaryTelepath();
    playHappySound();
  } else if (currentPage == 19) {
    initAlchemistGame();
    playHappySound();
  } else {
    currentPage = (currentPage - 1 + TOTAL_PAGES) % TOTAL_PAGES;
    playTapSound();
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
  static unsigned long longReleaseCooldown = 0;
  static int pageBeforeLongPress = 0;

  int rawRead = digitalRead(TOUCH_PIN);
  if (!idleLevelKnown) { idleLevel = rawRead; idleLevelKnown = true; }

  bool rawPressed = (rawRead != idleLevel);
  if (rawPressed != lastPinState) {
    lastDebounceTime = now;
    lastPinState = rawPressed;
  }
  if ((now - lastDebounceTime) < 70) return;

  bool pinState = rawPressed;
  if (pinState && !prevStableState) {
    pressStartTime = now;
    isLongPressHandled = false;
    isSuperLongHandled = false;
    pageBeforeLongPress = currentPage;
  }

  if (pinState && !isSuperLongHandled && (now - pressStartTime >= 4000UL)) {
    isSuperLongHandled = true;
    currentPage = pageBeforeLongPress;
    diagScreenActive = true;
    autoScreensaverActive = false;
    lastUserInteraction = now;
    playR2D2Sound();
  }

  if (pinState && !isLongPressHandled && (now - pressStartTime >= LONG_PRESS_TIME)) {
    isLongPressHandled = true;
    tapCounter = 0;
    lastUserInteraction = now;

    if (autoScreensaverActive) {
      wakeFromScreensaver(now);
      prevStableState = pinState;
      return;
    }

    if (currentPage == 4) exitLivePostcardCleanup();
    currentPage = (currentPage + 1) % TOTAL_PAGES;

    if (currentPage == 1)       setNextEmotion(0, false, 900UL);
    else if (currentPage == 2) {
      clockSubPage = 0;
      struct tm tCheck;
      if (getFastLocalTime(&tCheck) && tCheck.tm_hour == 13 && tCheck.tm_min == 37) playR2D2Sound();
    } else if (currentPage == 3)  weatherSubPage = 0;
    else if (currentPage == 4)    postcardInitialized = false;
    else if (currentPage == 7)    calMonthOffset = 0;
    else if (currentPage == 10)   rpsSpinning = false;
    else if (currentPage == 11)   diceD6Spin = false;
    else if (currentPage == 12)   coinSpin = false;
    else if (currentPage == 13)   dicePolySpin = false;
    else if (currentPage == 15)   sunSubPage = 0;
    else if (currentPage == 17)   initRuneTarot();
    else if (currentPage == 18)   initBinaryTelepath();
    else if (currentPage == 19)   initAlchemistGame();

    playTapSound();
    lastUserInteraction = millis();
  }

  if (!pinState && prevStableState) {
    if (isLongPressHandled || isSuperLongHandled) {
      longReleaseCooldown = now + 150UL;
      tapCounter = 0;
    } else if (now >= longReleaseCooldown && (now - pressStartTime >= 70)) {
      if (autoScreensaverActive) {
        wakeFromScreensaver(now);
      } else {
        tapCounter++;
        lastTapTime = now;
        lastUserInteraction = now;
      }
    }
  }

  if (tapCounter > 0 && !pinState && (now - lastTapTime > DOUBLE_TAP_DELAY)) {
    int count = tapCounter;
    tapCounter = 0;
    if (count >= 5 && currentPage == 0) {
      superCatUntil = millis() + 10000UL;
      currentMood = MOOD_STAR_EYES;
      playBumerMelody();
    } else if (count == 1) handleSingleTapAction();
    else if (count == 2) handleDoubleTapAction();
    else handleTripleTapAction();
    lastUserInteraction = millis();
  }
  prevStableState = pinState;
}
// === КОНЕЦ ЧАСТИ 1 БЛОКА 20В ===

// =========================================================================
// БЛОК 20В (ЧАСТЬ 2) ИЗ 20: SETUP() И LOOP() (КОНЕЦ ПРОШИВКИ V8.5)
// =========================================================================
#ifndef TX_POWER_STA
  #define TX_POWER_STA WIFI_POWER_11dBm
#endif

void setup() {
  Serial.begin(115200);
  randomSeed(esp_random() ^ micros() ^ analogRead(0));

  pinMode(TOUCH_PIN, INPUT);
  delay(50);

  ledcSetup(0, 2000, 8);
  ledcAttachPin(BUZZER_PIN, 0);
  stopBuzzerTone();

  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setClock(200000);
  Wire.setTimeOut(50);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    for (;;) delay(100);
  }
  display.clearDisplay();
  display.display();

  u8g2_for_adafruit_gfx.begin(display);

  leftEye.init(18, 18, 38, 24);
  rightEye.init(72, 18, 38, 24);

  loadConfig();
  setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
  tzset();

  loadTamagotchiCat();
  setRobotCharacter(CHAR_CAT);
  setOledContrast(true);

  if (smartConnectWiFi(false)) {
    configTime(0, 0, ntpServer1, ntpServer2, ntpServer3);
    setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
    tzset();
    MDNS.begin("kotobot");
    setupWebServerRoutes();
    showWebAppAddressScreen();
    getWeatherAndForecast();
    generateDiaryEntry();
  } else if (isOfflineMode) {
    aiThought = getOfflineThoughtByIdx(getNextUniqueThoughtIdx());
    generateDiaryEntry();
  }

  lastUserInteraction = millis();
  lastRandomMood = millis();
}

void loop() {
  unsigned long now = millis();

  static unsigned long lastWifiRetry = 0;
  static unsigned long wifiLostSince = 0;

  if (!inConfigMode && !wifiSsid.isEmpty()) {
    if (WiFi.status() == WL_CONNECTED) {
      wifiLostSince = 0;
      if (isOfflineMode) {
        isOfflineMode = false;
        WiFi.setTxPower(TX_POWER_STA);
        configTime(0, 0, ntpServer1, ntpServer2, ntpServer3);
        setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
        tzset();
        MDNS.end();
        MDNS.begin("kotobot");
        setupWebServerRoutes();
        getWeatherAndForecast();
      }
    } else {
      if (wifiLostSince == 0) wifiLostSince = now;
      if (now - wifiLostSince > 15000UL) {
        isOfflineMode = true;
        if (now - lastWifiRetry > 20000UL) {
          lastWifiRetry = now;
          clearSoundQueue();
          WiFi.disconnect(false);
          WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
          WiFi.setTxPower(TX_POWER_STA);
        }
      }
    }
  }

  if (inConfigMode || (!isOfflineMode && WiFi.status() == WL_CONNECTED)) {
    server.handleClient();
  }
  if (inConfigMode) {
    static int lastSecShown = -1;
    static int lastClientCount = -1;
    static bool cfgTouchInit = false;
    static int cfgTouchIdle = LOW;
    static unsigned long cfgTouchSince = 0;

    if (!cfgTouchInit) {
      cfgTouchIdle = digitalRead(TOUCH_PIN);
      cfgTouchInit = true;
    }

    unsigned long elapsed = millis() - configPortalStartTime;
    int clients = WiFi.softAPgetStationNum();
    int secLeft = (elapsed < CONFIG_PORTAL_TIMEOUT_MS) ? ((CONFIG_PORTAL_TIMEOUT_MS - elapsed) / 1000) : 0;

    if (secLeft != lastSecShown || clients != lastClientCount) {
      lastSecShown = secLeft;
      lastClientCount = clients;
      drawConfigPortalScreen(secLeft);
    }

    bool cfgTouched = false;
    if (digitalRead(TOUCH_PIN) != cfgTouchIdle) {
      if (cfgTouchSince == 0) cfgTouchSince = millis();
      else if (millis() - cfgTouchSince >= 80UL) cfgTouched = true;
    } else {
      cfgTouchSince = 0;
    }

    if ((clients == 0 && elapsed >= CONFIG_PORTAL_TIMEOUT_MS) || cfgTouched) {
      cfgTouchInit = false;
      cfgTouchSince = 0;
      inConfigMode = false;
      isOfflineMode = true;
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_STA);
      WiFi.setTxPower(TX_POWER_STA);
      aiThought = getOfflineThoughtByIdx(getNextUniqueThoughtIdx());
      generateDiaryEntry();
      lastUserInteraction = millis();
      lastRandomMood = millis();
      playHappySound();
    }
    delay(5);
    return;
  }

  processTouchSensor();
  updateTamagotchiCat();
  updateSoundPlayer();

  static int lastNightState = -1;
  int currentNightState = isSilentNightTime() ? 1 : 0;
  if (currentNightState != lastNightState) {
    lastNightState = currentNightState;
    setOledContrast(currentNightState == 0);
  }

  if (pendingJokeRequest) {
    clearSoundQueue();
    fetchAiJoke();
    pendingJokeRequest = false;
    lastUserInteraction = millis();
  }
  if (pendingDiaryRequest) {
    clearSoundQueue();
    generateDiaryEntry();
    pendingDiaryRequest = false;
    playHappySound();
  }
  if (pendingRatesUpdate) {
    clearSoundQueue();
    display.clearDisplay();
    drawCurrencyPage();
    pushFrame();
    fetchCurrencyRates();
    pendingRatesUpdate = false;
    playHappySound();
    lastUserInteraction = millis();
  }
  if (pendingWeatherUpdate) {
    clearSoundQueue();
    getWeatherAndForecast();
    pendingWeatherUpdate = false;
    playHappySound();
    lastUserInteraction = millis();
  }

  // Ежечасная случайная мелодия из всех 18 без повторов + автообновление дневника
  struct tm tNow;
  if (getFastLocalTime(&tNow)) {
    if (tNow.tm_min == 0 && tNow.tm_sec < 3 && tNow.tm_hour != lastChimeHour) {
      lastChimeHour = tNow.tm_hour;
      playRandomMelody();
      if (tNow.tm_hour == 10 || tNow.tm_hour == 15 || tNow.tm_hour == 20) {
        generateDiaryEntry();
      }
    }
  }

  static unsigned long nextSurpriseMelodyTime = 2700000UL;
  if (!soundMuted && !isSilentNightTime() && !autoScreensaverActive && (currentPage == 0 || currentPage == 1) && (now >= nextSurpriseMelodyTime)) {
    nextSurpriseMelodyTime = now + (unsigned long)random(2400, 3301) * 1000UL;
    if (currentPage == 0) {
      currentMood = MOOD_STAR_EYES;
      lastRandomMood = now;
    } else if (currentPage == 1) {
      setNextEmotion(8, false, 1200UL);
    }
    playRandomMelody();
  }

  now = millis();
  unsigned long idleElapsed = (now >= lastUserInteraction) ? (now - lastUserInteraction) : 0;
  bool isMagicTrickPage = (currentPage >= 17 && currentPage <= 19);

  if (!autoScreensaverActive && currentPage != 1 && currentPage != 4 && !isMagicTrickPage) {
    if (currentPage == 9) {
      unsigned long jokeIdle = (aiResponseShownAt > 0 && now >= aiResponseShownAt) ? (now - aiResponseShownAt) : idleElapsed;
      if (jokeIdle > 90000UL) currentPage = 0;
    } else if (idleElapsed > 35000UL) {
      if (currentPage != 0 || clockSubPage != 0 || weatherSubPage != 0 || calMonthOffset != 0 || sunSubPage != 0) {
        currentPage = 0; clockSubPage = 0; weatherSubPage = 0; calMonthOffset = 0; sunSubPage = 0;
      }
    }
  }

  unsigned long saverThreshold = (currentPage == 0) ? 910000UL
                               : (currentPage == 4 ? 300000UL
                               : (isMagicTrickPage ? 180000UL : SCREENSAVER_IDLE_MS));

  if (!autoScreensaverActive && currentPage != 1 && currentPage != 9 && idleElapsed > saverThreshold) {
    if (currentPage == 4) exitLivePostcardCleanup();
    autoScreensaverActive = true;
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(getHolidayScreenCode() > 0 ? 9 : 8);
  }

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
      case 1:  drawKawaiiMorphPage(); break;
      case 2:  if (clockSubPage == 0) drawClock(); else drawWorldClock(); break;
      case 3:
        if (weatherSubPage == 0) drawWeatherCard();
        else if (weatherSubPage == 1) drawMeteoStationPage();
        else if (weatherSubPage == 2) drawForecastPage();
        else if (weatherSubPage == 3) drawAirQualityPage();
        else drawGeomagPage();
        break;
      case 4:  drawLivePostcardPage(); break;
      case 5:  drawTamagotchiCatPage(); break;
      case 6:  drawCurrencyPage(); break;
      case 7:  drawCalendarPage(); break;
      case 8:  drawTodayInfoPage(); break;
      case 9:  drawAiJokePage(); break;
      case 10: drawRpsPage(); break;
      case 11: drawDiceD6Page(); break;
      case 12: drawCoinPage(); break;
      case 13: drawDicePolyPage(); break;
      case 14: drawMoonPhasePage(); break;
      case 15: drawSunInfoPage(); break;
      case 16: drawSystemMonitorPage(); break;
      case 17: drawRuneTarotPage(); break;
      case 18: drawBinaryTelepathPage(); break;
      case 19: drawAlchemistPage(); break;
      default: currentPage = 0; drawEmoPage(); break;
    }
  }

  if (millis() < purrHeartsUntil) {
    unsigned long el = purrHeartsUntil - millis();
    int floatY = (int)((2800UL - el) / 140UL);
    drawMiniHeartAt(14, 26 - floatY, 3, C_WHITE);
    drawMiniHeartAt(114, 22 - floatY, 3, C_WHITE);
    drawMiniHeartAt(64, 14 - (floatY / 2), 2, C_WHITE);
  }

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
// === КОНЕЦ БЛОКА 20В (КОНЕЦ ПРОШИВКИ KOTOBOT V8.5) ===
