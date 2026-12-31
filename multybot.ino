// =========================================================================
// ВЫБОР МОДЕЛИ УСТРОЙСТВА (ПОМЕНЯЙТЕ ОДНУ ЦИФРУ ПЕРЕД ПРОШИВКОЙ):
// 1 = KotoBot (Кот) | 2 = FroggyBot (Лягушонок) | 3 = AquaBot (Рыбка)
// 4 = ChickyBot (Цыплёнок) | 5 = RoboBot (Мини-робот)
// =========================================================================
#define BOT_MODEL 1

// =========================================================================
// ВЫБОР МОДЕЛИ УСТРОЙСТВА (ПОМЕНЯЙТЕ ОДНУ ЦИФРУ ПЕРЕД ПРОШИВКОЙ):
// 1 = KotoBot (Кот) | 2 = FroggyBot (Лягушонок) | 3 = AquaBot (Рыбка)
// 4 = ChickyBot (Цыплёнок) | 5 = RoboBot (Мини-робот)
// =========================================================================
#define BOT_MODEL 1

// РАСПИНОВКА (ESP32-C3 SuperMini):
// OLED 0.96" 128x64 (SSD1306, 0x3C): SDA = GPIO 8, SCL = GPIO 9, VCC = 3.3V
// Бузер (пассивный): (+) = GPIO 4, (-) = GND | Сенсор TTP223: SIG = GPIO 7

#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "time.h"
#include <math.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>

#if BOT_MODEL == 1
  #define BOT_NAME_STR "KotoBot"
  #define BOT_HOST_STR "kotobot"
  #define BOT_AP_SSID  "KotoBot-Setup"
#elif BOT_MODEL == 2
  #define BOT_NAME_STR "FroggyBot"
  #define BOT_HOST_STR "froggybot"
  #define BOT_AP_SSID  "FroggyBot-Setup"
#elif BOT_MODEL == 3
  #define BOT_NAME_STR "AquaBot"
  #define BOT_HOST_STR "aquabot"
  #define BOT_AP_SSID  "AquaBot-Setup"
#elif BOT_MODEL == 4
  #define BOT_NAME_STR "ChickyBot"
  #define BOT_HOST_STR "chickybot"
  #define BOT_AP_SSID  "ChickyBot-Setup"
#else
  #define BOT_NAME_STR "RoboBot"
  #define BOT_HOST_STR "robobot"
  #define BOT_AP_SSID  "RoboBot-Setup"
#endif

struct FaceParams {
  float eyeW, eyeH, eyeR, pupilR;
  float topLid, botLid;
  float browAngle, browOffset;
  float mouthCurve, mouthWidth, mouthOpen;
  float blush, asym;
  uint8_t voiceGrp;
};

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_SDA   8
#define OLED_SCL   9
#define OLED_ADDR  0x3C
#define BUZZER_PIN 4
#define TOUCH_PIN  7
#define C_BG       SSD1306_BLACK
#define C_WHITE    SSD1306_WHITE

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
U8G2_FOR_ADAFRUIT_GFX u8g2_for_adafruit_gfx;
WebServer server(80);

void pushFrame() { display.display(); }

bool isOfflineMode = false;
bool networkBusyLock = false;
extern String tzString;

struct Eye;
void drawUltraProEye(Eye& e, bool isLeft);
void drawKawaiiMorphPage();
void setNextEmotion(int idx, bool withVoice, unsigned long durationMs = 1500UL);
void playKawaiiVoiceGroup(int voiceGrp);
void startRpsGame();
void rollDiceD6();
void flipCoin();
void initDayCard();
void showWebAppAddressScreen();
void setupWebServerRoutes();
int getNextUniqueSaver(int totalSavers);
bool smartConnectWiFi(bool silentBackground);
void initPageOnEnter(int page, unsigned long now);
// === КОНЕЦ БЛОКА 1 ===

// =========================================================================
// БЛОК 2: БИТОВЫЕ ИКОНКИ В PROGMEM (ЭКОНОМИЯ RAM)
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
// === КОНЕЦ БЛОКА 2 ===
// =========================================================================
// БЛОК 3: НЕБЛОКИРУЮЩИЙ БУЗЕР, ОТКЛИК ТАЧА, ГОЛОС СУЩЕСТВА И 8 МЕЛОДИЙ
// =========================================================================
bool soundMuted = false;

struct SoundNote {
  uint16_t freq;
  uint16_t dur;
};

#define MAX_SOUND_QUEUE 128
#ifndef PLAY_MEL
  #define COUNT(a) (sizeof(a) / sizeof((a)[0]))
  #define PLAY_MEL(n, d) do { static_assert(sizeof(n) == sizeof(d), "n/d size mismatch"); playMelodyArr(n, d, COUNT(n)); } while(0)
#endif

SoundNote soundQueue[MAX_SOUND_QUEUE];
int sqHead = 0, sqTail = 0;
unsigned long sqNoteEndTime = 0;
bool sqIsGap = false;
uint16_t sqCurrentFreq = 0;
bool sqIsLongMelody = false;

bool isSilentNightTime() {
  struct tm t;
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
  localtime_r(&now, &t);
  int currentMinutes = t.tm_hour * 60 + t.tm_min;
  return (currentMinutes >= (21 * 60 + 30) || currentMinutes < (6 * 60 + 30));
}

void clearSoundQueue() {
  sqHead = 0; sqTail = 0;
  sqNoteEndTime = 0;
  sqIsGap = false;
  sqCurrentFreq = 0;
  sqIsLongMelody = false;
  ledcWriteTone(0, 0);
}

void stopBuzzerTone() { clearSoundQueue(); }

void playNote(int freq, int dur) {
  if (soundMuted || networkBusyLock || isSilentNightTime()) return;
  int nextTail = (sqTail + 1) % MAX_SOUND_QUEUE;
  if (nextTail == sqHead) return;
  soundQueue[sqTail] = { (uint16_t)max(0, freq), (uint16_t)max(1, dur) };
  sqTail = nextTail;
}

void updateSoundPlayer() {
  if (soundMuted || networkBusyLock || isSilentNightTime()) {
    if (sqHead != sqTail || sqNoteEndTime != 0) clearSoundQueue();
    return;
  }
  unsigned long now = millis();
  if (sqNoteEndTime != 0 && now < sqNoteEndTime) return;

  // Короткое разделение (12 мс) только если следующая нота имеет ТУ ЖЕ частоту (стаккато)
  if (!sqIsGap && sqNoteEndTime != 0 && sqCurrentFreq > 0 && sqHead != sqTail) {
    uint16_t nextF = soundQueue[sqHead].freq;
    if (nextF == sqCurrentFreq) {
      ledcWriteTone(0, 0);
      sqCurrentFreq = 0;
      sqIsGap = true;
      sqNoteEndTime = now + 14;
      return;
    }
  }

  sqIsGap = false;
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

void playMelodyArr(const int* freqs, const int* durs, int count, int defaultDur = 120) {
  clearSoundQueue();
  if (soundMuted || networkBusyLock || isSilentNightTime()) return;
  sqIsLongMelody = (count >= 10);
  for (int i = 0; i < count; i++) {
    int dur = durs ? durs[i] : defaultDur;
    playNote(freqs[i], dur);
  }
}

void playTapSound() {
  if (soundMuted || networkBusyLock || isSilentNightTime()) return;
  if (sqIsLongMelody) return;
  clearSoundQueue();
  playNote(880, 32);
  playNote(1319, 40);
}

void playPurrSound() {
  if (soundMuted || networkBusyLock || isSilentNightTime()) return;
  clearSoundQueue();
  for (int k = 0; k < 2; k++) {
    for (int i = 0; i < 6; i++) playNote((i % 2 == 0) ? 165 : 220, 30);
    playNote(0, 40);
  }
}

void playHappySound()    { clearSoundQueue(); playNote(587, 70); playNote(784, 70); playNote(1047, 130); }
void playLevelUpMelody() { const int n[] = { 1319, 1568, 2637, 2093, 2349, 3136 }; playMelodyArr(n, nullptr, 6, 90); }
void playSecretMelody()  { const int n[] = { 1568, 1480, 1245, 880, 831, 1319, 1661, 2093 }; playMelodyArr(n, nullptr, 8, 100); }
void playMusicMelody()   { const int n[] = { 523, 659, 784, 1047, 784, 1047 }; playMelodyArr(n, nullptr, 6, 95); }
void playR2D2Sound()     { const int n[] = { 1800, 2400, 1400, 2900, 1600, 2200, 3100 }; playMelodyArr(n, nullptr, 7, 65); }

// 1. Имперский марш (точные ноты и ритм)
void playImperialMarch() {
  const int n[] = {
    440, 440, 440, 349, 523, 440, 349, 523, 440, 0,
    659, 659, 659, 698, 523, 415, 349, 523, 440, 0,
    880, 440, 440, 880, 831, 784, 740, 698, 740, 0,
    466, 622, 587, 554, 523, 494, 523, 0,
    349, 415, 349, 415, 523, 440, 523, 659
  };
  const int d[] = {
    340, 340, 340, 250, 110, 340, 250, 110, 520, 120,
    340, 340, 340, 250, 110, 340, 250, 110, 520, 120,
    340, 250, 110, 340, 250, 110, 110, 110, 240, 100,
    170, 340, 250, 110, 110, 110, 260, 100,
    170, 340, 250, 110, 340, 250, 110, 540
  };
  PLAY_MEL(n, d);
}

// 2. Терминатор (главная тема)
void playTerminatorMelody() {
  const int n[] = {
    392, 440, 466, 440, 349, 262, 0,
    392, 440, 466, 440, 349, 587, 0,
    392, 440, 466, 440, 349, 262, 0,
    466, 440, 349, 392
  };
  const int d[] = {
    190, 190, 380, 190, 380, 600, 150,
    190, 190, 380, 190, 380, 620, 150,
    190, 190, 380, 190, 380, 500, 120,
    190, 190, 280, 650
  };
  PLAY_MEL(n, d);
}

// 3. Миссия невыполнима (5/4 ритм)
void playMissionImpossible() {
  const int n[] = {
    784, 0, 784, 0, 932, 1047, 784, 0, 784, 0, 698, 740,
    784, 0, 784, 0, 932, 1047, 784, 0, 784, 0, 698, 740,
    932, 784, 587, 0, 932, 784, 554, 0, 932, 784, 523, 466, 523
  };
  const int d[] = {
    200, 50, 200, 50, 170, 170, 200, 50, 200, 50, 170, 170,
    200, 50, 200, 50, 170, 170, 200, 50, 200, 50, 170, 170,
    140, 140, 420, 70, 140, 140, 420, 70, 140, 140, 380, 150, 420
  };
  PLAY_MEL(n, d);
}

// 4. Пираты Карибского моря
void playPiratesMelody() {
  const int n[] = {
    440, 523, 587, 587, 587, 659, 698, 698, 698, 784, 659, 659, 587, 523, 523, 587, 0,
    440, 523, 587, 587, 587, 659, 698, 698, 698, 784, 659, 659, 587, 523, 587
  };
  const int d[] = {
    140, 140, 270, 270, 140, 140, 270, 270, 140, 140, 270, 270, 140, 140, 140, 360, 90,
    140, 140, 270, 270, 140, 140, 270, 270, 140, 140, 270, 270, 140, 140, 440
  };
  PLAY_MEL(n, d);
}

// 5. Охотники за привидениями
void playGhostbustersMelody() {
  const int n[] = {
    494, 494, 622, 494, 554, 440, 0,
    494, 494, 494, 494, 440, 554, 494, 0,
    494, 494, 622, 494, 554, 440, 0,
    494, 494, 494, 494, 440, 554, 494
  };
  const int d[] = {
    145, 145, 260, 260, 260, 390, 150,
    145, 145, 145, 145, 260, 260, 390, 150,
    145, 145, 260, 260, 260, 390, 150,
    145, 145, 145, 145, 260, 260, 500
  };
  PLAY_MEL(n, d);
}

// 6. Розовая пантера
void playPinkPantherMelody() {
  const int n[] = {
    311, 330, 0, 370, 392, 0, 311, 330, 0, 370, 392, 0,
    523, 494, 0, 330, 392, 0, 494, 466, 0, 440, 392, 330, 294, 330
  };
  const int d[] = {
    150, 340, 120, 150, 340, 120, 150, 170, 40, 150, 170, 40,
    170, 340, 40, 150, 170, 40, 340, 580, 80, 135, 135, 135, 135, 540
  };
  PLAY_MEL(n, d);
}

// 7. Полицейский из Беверли-Хиллз (Axel F)
void playAxelFMelody() {
  const int n[] = {
    349, 415, 349, 349, 466, 349, 311, 349,
    523, 349, 349, 554, 523, 415, 349, 523,
    698, 349, 311, 311, 262, 392, 349
  };
  const int d[] = {
    270, 210, 145, 140, 210, 155, 165, 270,
    210, 145, 140, 210, 180, 180, 165, 165,
    165, 140, 165, 140, 165, 180, 540
  };
  PLAY_MEL(n, d);
}

// 8. Mortal Kombat
void playMortalKombatMelody() {
  const int n[] = {
    440, 440, 523, 440, 587, 440, 659, 587,
    523, 523, 659, 523, 784, 523, 659, 523,
    392, 392, 494, 392, 523, 392, 587, 523,
    349, 349, 440, 349, 523, 494, 440
  };
  const int d[] = {
    140, 140, 140, 140, 140, 140, 180, 140,
    140, 140, 140, 140, 140, 140, 180, 140,
    140, 140, 140, 140, 140, 140, 180, 140,
    140, 140, 140, 140, 160, 160, 520
  };
  PLAY_MEL(n, d);
}

void playRandomMelody() {
  static int melBag[8], melPos = 99, lastMel = -1;
  if (melPos >= 8) {
    for (int i = 0; i < 8; i++) melBag[i] = i;
    for (int i = 7; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = melBag[i]; melBag[i] = melBag[j]; melBag[j] = tmp;
    }
    if (melBag[0] == lastMel) {
      int tmp = melBag[0]; melBag[0] = melBag[7]; melBag[7] = tmp;
    }
    melPos = 0;
  }
  int r = melBag[melPos++];
  lastMel = r;
  if (r == 0) playImperialMarch();
  else if (r == 1) playTerminatorMelody();
  else if (r == 2) playMissionImpossible();
  else if (r == 3) playPiratesMelody();
  else if (r == 4) playGhostbustersMelody();
  else if (r == 5) playPinkPantherMelody();
  else if (r == 6) playAxelFMelody();
  else playMortalKombatMelody();
}
// === КОНЕЦ БЛОКА 3 ===



// =========================================================================
// БЛОК 4: 5 ХАРАКТЕРОВ (30 МОРДОЧЕК В ЕДИНОМ МЕШКЕ) И 13 ЭКРАНОВ (0..12)
// =========================================================================
/*
 * ПОРЯДОК ЭКРАНОВ (TOTAL_PAGES = 13):
 *  0: Глаза / Эмоции (все 30 мордочек всех характеров без повторов)
 *  1: Живое существо (крупный морфинг для BOT_MODEL 1..5, без автовыхода)
 *  2: Часы и дата (+ мировое время по 1 тапу)
 *  3: Погода (3 подэкрана: текущая / метеостанция / прогноз 3 дня)
 *  4: Фазы Луны
 *  5: Солнце и фоточас (+ сумерки по 1 тапу)
 *  6: Тамагочи (уникальный питомец для BOT_MODEL 1..5)
 *  7: Курсы валют ЦБ РФ (USD, EUR, CNY)
 *  8: Игра «Камень-Ножницы-Бумага»
 *  9: Кубик D6 (3D)
 * 10: Монетка (3D)
 * 11: Позитивная Карта дня
 * 12: Системный монитор
 */
#define TOTAL_PAGES 13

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

// 0. ДРУЖЕЛЮБНЫЙ (100..105)
#define F_BIG_SPARK     100
#define F_HAPPY_ARCH    101
#define F_WINK_BLEP     102
#define F_FRECKLE_SHY   103
#define F_CURIOUS_ASYM  104
#define F_WIDE_WONDER   105

// 1. ВЕСЕЛЬЧАК (110..115)
#define J_LAUGH_XD      110
#define J_STAR_BURST    111
#define J_DERP_CRAZY    112
#define J_MEGA_SHOCK    113
#define J_HYPNO_WHIRL   114
#define J_TOOTHY_GRIN   115

// 2. ВОРЧУН (120..125)
#define G_ANGRY_SLANT   120
#define G_ONE_BROW_UP   121
#define G_SMUG_SQUINT   122
#define G_VAMPIRE_BITE  123
#define G_DEVIL_GRIN    124
#define G_CROSS_RAGE    125

// 3. СОНЯ (130..135)
#define S_BUBBLE_DOZE   130
#define S_DEEP_ZZZ      131
#define S_MEGA_YAWN     132
#define S_PUPPY_SAD     133
#define S_WATERFALL_CRY 134
#define S_CRESCENT_NAP  135

// 4. КИБОРГ (140..145)
#define C_VISOR_SCAN    140
#define C_CYCLOPS_OPTIC 141
#define C_BATTERY_DUO   142
#define C_CROSSHAIR     143
#define C_CYBER_SHADES  144
#define C_RADAR_DISH    145

#define MOOD_STAR_EYES      J_STAR_BURST
#define MOOD_G_SKULL_CROSS  G_CROSS_RAGE
#define MOOD_DEVIL          G_DEVIL_GRIN

#define CHAR_FRIENDLY 0
#define CHAR_JOKER    1
#define CHAR_GRUMPY   2
#define CHAR_SLEEPY   3
#define CHAR_CYBORG   4
#define TOTAL_CHARS   5
#define MOODS_PER_CHAR 6
#define TOTAL_ALL_MOODS (TOTAL_CHARS * MOODS_PER_CHAR)

int robotCharacter = CHAR_FRIENDLY;
int currentMood = F_BIG_SPARK;
unsigned long lastUserInteraction = 0;
unsigned long charBannerUntil = 0;
bool fullMoodCycleDone = false;

const int CHAR_MOODS[TOTAL_CHARS][MOODS_PER_CHAR] = {
  { F_BIG_SPARK, F_HAPPY_ARCH, F_WINK_BLEP, F_FRECKLE_SHY, F_CURIOUS_ASYM, F_WIDE_WONDER },
  { J_LAUGH_XD, J_STAR_BURST, J_DERP_CRAZY, J_MEGA_SHOCK, J_HYPNO_WHIRL, J_TOOTHY_GRIN },
  { G_ANGRY_SLANT, G_ONE_BROW_UP, G_SMUG_SQUINT, G_VAMPIRE_BITE, G_DEVIL_GRIN, G_CROSS_RAGE },
  { S_BUBBLE_DOZE, S_DEEP_ZZZ, S_MEGA_YAWN, S_PUPPY_SAD, S_WATERFALL_CRY, S_CRESCENT_NAP },
  { C_VISOR_SCAN, C_CYCLOPS_OPTIC, C_BATTERY_DUO, C_CROSSHAIR, C_CYBER_SHADES, C_RADAR_DISH }
};

int allMoodsBag[TOTAL_ALL_MOODS];
int allMoodsPos = 99;
int lastShownMood = -1;

int charMoodBag[MOODS_PER_CHAR];
int charMoodBagPos = 99;
bool singleCharLocked = false;

int getCharByMood(int m) {
  int c = (m - 100) / 10;
  return constrain(c, 0, TOTAL_CHARS - 1);
}

void resetAllMoodsBag() {
  int idx = 0;
  for (int c = 0; c < TOTAL_CHARS; c++) {
    for (int m = 0; m < MOODS_PER_CHAR; m++) {
      allMoodsBag[idx++] = CHAR_MOODS[c][m];
    }
  }
  for (int i = TOTAL_ALL_MOODS - 1; i > 0; i--) {
    int j = random(0, i + 1);
    int tmp = allMoodsBag[i]; allMoodsBag[i] = allMoodsBag[j]; allMoodsBag[j] = tmp;
  }
  if (allMoodsBag[0] == lastShownMood) {
    int tmp = allMoodsBag[0]; allMoodsBag[0] = allMoodsBag[TOTAL_ALL_MOODS - 1]; allMoodsBag[TOTAL_ALL_MOODS - 1] = tmp;
  }
  allMoodsPos = 0;
  fullMoodCycleDone = false;
}

void setRobotCharacter(int newChar) {
  robotCharacter = (newChar + TOTAL_CHARS) % TOTAL_CHARS;
  singleCharLocked = true;
  for (int i = 0; i < MOODS_PER_CHAR; i++) charMoodBag[i] = CHAR_MOODS[robotCharacter][i];
  for (int i = MOODS_PER_CHAR - 1; i > 0; i--) {
    int j = random(0, i + 1);
    int tmp = charMoodBag[i]; charMoodBag[i] = charMoodBag[j]; charMoodBag[j] = tmp;
  }
  charMoodBagPos = 0;
  currentMood = charMoodBag[charMoodBagPos++];
  lastShownMood = currentMood;
}

int getNextCharacterMood() {
  if (singleCharLocked) {
    if (charMoodBagPos >= MOODS_PER_CHAR) {
      singleCharLocked = false;
      resetAllMoodsBag();
    } else {
      int nextM = charMoodBag[charMoodBagPos++];
      lastShownMood = nextM;
      return nextM;
    }
  }
  if (allMoodsPos >= TOTAL_ALL_MOODS) {
    resetAllMoodsBag();
    fullMoodCycleDone = true;
  }
  int nextM = allMoodsBag[allMoodsPos++];
  if (allMoodsPos >= TOTAL_ALL_MOODS) fullMoodCycleDone = true;
  lastShownMood = nextM;
  int newChar = getCharByMood(nextM);
  if (newChar != robotCharacter) {
    robotCharacter = newChar;
    charBannerUntil = millis() + 2000UL;
  }
  return nextM;
}
// === КОНЕЦ БЛОКА 4 ===

// =========================================================================
// БЛОК 5: ФИЗИКА ГЛАЗ И НАСТРОЙКИ В NVS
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

#define CONFIG_AP_SSID BOT_AP_SSID
#define CONFIG_AP_PASS "12345678"
Preferences prefs;
bool inConfigMode = false;

String city = "Magnitogorsk", wifiSsid = "", wifiPass = "", tzString = "YEKT-5";
float cityLat = 53.41, cityLon = 58.98;
String cachedCoordsCity = "";
float temperature = 0.0, feelsLike = 0.0;
int humidity = 0;
int pressureMmHg = 750;
float windSpeedMs = 0.0;
int windDirDeg = 0;
String weatherMain = "Clear", weatherDesc = "Ясно";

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
// БЛОК 6А: ПОРТАЛ НАСТРОЙКИ WI-FI С ПОШАГОВОЙ ИНСТРУКЦИЕЙ (128x64)
// =========================================================================
#define TX_POWER_AP  WIFI_POWER_8_5dBm
#define TX_POWER_STA WIFI_POWER_8_5dBm

unsigned long configPortalStartTime = 0;
const unsigned long CONFIG_PORTAL_TIMEOUT_MS = 120000UL;

void drawConfigPortalScreen(int secLeft) {
  unsigned long now = millis();
  int clientCount = WiFi.softAPgetStationNum();

  display.clearDisplay();
  display.fillRect(0, 0, 128, 12, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);

  if (clientCount > 0) {
    u8g2_for_adafruit_gfx.setCursor(10, 10);
    u8g2_for_adafruit_gfx.print("ТЕЛЕФОН ПОДКЛЮЧЕН!");

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(2, 24);
    u8g2_for_adafruit_gfx.print("1. Откройте браузер");
    u8g2_for_adafruit_gfx.setCursor(2, 36);
    u8g2_for_adafruit_gfx.print("2. Введите: 192.168.4.1");
    u8g2_for_adafruit_gfx.setCursor(2, 48);
    u8g2_for_adafruit_gfx.print("3. Выберите свой Wi-Fi");

    display.drawFastHLine(2, 51, 124, C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(14, 62);
    u8g2_for_adafruit_gfx.print("Жду ввода пароля...");
    pushFrame();
    return;
  }

  unsigned long slidePeriod = 3500UL;
  int step = ((now - configPortalStartTime) / slidePeriod) % 3;
  int slideProgress = ((now - configPortalStartTime) % slidePeriod) * 124 / slidePeriod;

  u8g2_for_adafruit_gfx.setCursor(14, 10);
  if (step == 0)      u8g2_for_adafruit_gfx.print("НАСТРОЙКА: ШАГ 1/3");
  else if (step == 1) u8g2_for_adafruit_gfx.print("НАСТРОЙКА: ШАГ 2/3");
  else                u8g2_for_adafruit_gfx.print("НАСТРОЙКА: ШАГ 3/3");

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  if (step == 0) {
    u8g2_for_adafruit_gfx.setCursor(2, 24);
    u8g2_for_adafruit_gfx.print("Зайдите в Wi-Fi телефона");
    u8g2_for_adafruit_gfx.setCursor(2, 36);
    u8g2_for_adafruit_gfx.print("Сеть: " BOT_AP_SSID);
    u8g2_for_adafruit_gfx.setCursor(2, 48);
    u8g2_for_adafruit_gfx.print("Пароль: 12345678");
  } else if (step == 1) {
    u8g2_for_adafruit_gfx.setCursor(2, 24);
    u8g2_for_adafruit_gfx.print("Откройте любой браузер");
    u8g2_for_adafruit_gfx.setCursor(2, 36);
    u8g2_for_adafruit_gfx.print("В адресной строке:");
    u8g2_for_adafruit_gfx.setCursor(26, 48);
    u8g2_for_adafruit_gfx.print("192.168.4.1");
  } else {
    u8g2_for_adafruit_gfx.setCursor(2, 24);
    u8g2_for_adafruit_gfx.print("На странице выберите");
    u8g2_for_adafruit_gfx.setCursor(2, 36);
    u8g2_for_adafruit_gfx.print("свой домашний Wi-Fi,");
    u8g2_for_adafruit_gfx.setCursor(2, 48);
    u8g2_for_adafruit_gfx.print("пароль и жмите Сохранить");
  }

  display.drawFastHLine(2, 51, slideProgress, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(2, 62);
  u8g2_for_adafruit_gfx.print("Офлайн: " + String(secLeft) + "с (Тап-пропуск)");
  pushFrame();
}

void handleConfigRoot() {
  String html = F("<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
                  "<title>" BOT_NAME_STR " Wi-Fi Setup</title><style>body{font-family:sans-serif;max-width:420px;margin:20px auto;padding:20px;background:#0c1929;color:#e8f4fc;}"
                  "input,select{width:100%;padding:11px;margin:6px 0 12px;border:1px solid #2d4a6f;border-radius:8px;box-sizing:border-box;background:#1a2d47;color:#e8f4fc;font-size:15px;}"
                  "button{width:100%;padding:13px;background:#0284c7;color:#fff;border:none;border-radius:8px;font-size:16px;font-weight:bold;margin-top:8px;cursor:pointer;}"
                  ".off{background:#475569;margin-top:14px;}.tip{background:#162a45;padding:10px;border-radius:8px;font-size:13px;margin-bottom:14px;border-left:4px solid #38bdf8;}</style></head><body>"
                  "<h2>Привет! Я " BOT_NAME_STR "</h2>"
                  "<div class='tip'>Выберите вашу домашнюю сеть Wi-Fi, введите от неё пароль и нажмите синюю кнопку ниже.</div>"
                  "<form action='/save' method='POST'>"
                  "<label>1. Ваша сеть Wi-Fi:</label><select name='ssid'>");
  html += scannedNetworksHtml;
  html += F("</select><label>2. Пароль от вашего Wi-Fi:</label><input name='pass' type='text' placeholder='Введите пароль...'>"
            "<label>3. Ваш город (для погоды):</label><input name='city' value='");
  html += htmlEscape(city);
  html += F("'><label>4. Часовой пояс:</label><select name='tz'>"
            "<option value='MSK-3'>Москва / СПб / Казань (UTC+3)</option>"
            "<option value='SAMT-4'>Самара / Ижевск (UTC+4)</option>"
            "<option value='YEKT-5' selected>Екатеринбург / Челябинск / Уфа (UTC+5)</option>"
            "<option value='OMST-6'>Омск (UTC+6)</option>"
            "<option value='NOVT-7'>Новосибирск / Красноярск (UTC+7)</option>"
            "<option value='IRKT-8'>Иркутск (UTC+8)</option>"
            "<option value='YAKT-9'>Якутск (UTC+9)</option>"
            "<option value='VLAT-10'>Владивосток (UTC+10)</option>"
            "</select><button type='submit'>Сохранить и подключить</button></form>"
            "<form action='/offline' method='POST'><button type='submit' class='off'>Работать без интернета (Офлайн)</button></form></body></html>");
  server.sendHeader("Connection", "close");
  server.send(200, "text/html", html);
}
// === КОНЕЦ БЛОКА 6А ===
// =========================================================================
// БЛОК 6Б: ПОДКЛЮЧЕНИЕ WI-FI И ЭКРАН АДРЕСА ПУЛЬТА (128x64)
// =========================================================================
void handleConfigSave() {
  if (!server.hasArg("ssid") || server.arg("ssid").length() == 0) {
    server.send(400, "text/plain", "Выберите сеть из списка"); return;
  }
  saveConfig(server.arg("ssid"), server.arg("pass"),
             server.arg("city").isEmpty() ? "Magnitogorsk" : server.arg("city"),
             server.arg("tz").isEmpty() ? "YEKT-5" : server.arg("tz"));
  server.sendHeader("Connection", "close");
  server.send(200, "text/html; charset=utf-8", "<html><body style='background:#0c1929;color:#fff;padding:40px;font-family:sans-serif;text-align:center;'><h2>Готово! Подключаюсь к Wi-Fi...</h2><p>Посмотрите на экранчик робота — там появится адрес пульта управления.</p></body></html>");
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
  String ssidStr = WiFi.SSID();
  if (ssidStr.length() > 15) ssidStr = ssidStr.substring(0, 14) + ".";

  display.clearDisplay();
  display.fillRect(0, 0, 128, 12, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(10, 10);
  u8g2_for_adafruit_gfx.print("ПУЛЬТ В БРАУЗЕРЕ:");

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  int wIp = u8g2_for_adafruit_gfx.getUTF8Width(ipStr.c_str());
  u8g2_for_adafruit_gfx.setCursor(max(2, (128 - wIp) / 2), 25);
  u8g2_for_adafruit_gfx.print(ipStr);

  String localUrl = "http://" BOT_HOST_STR ".local";
  int wLoc = u8g2_for_adafruit_gfx.getUTF8Width(localUrl.c_str());
  u8g2_for_adafruit_gfx.setCursor(max(2, (128 - wLoc) / 2), 38);
  u8g2_for_adafruit_gfx.print(localUrl);

  display.drawFastHLine(2, 43, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(2, 54);
  u8g2_for_adafruit_gfx.print("WiFi: " + ssidStr);

  u8g2_for_adafruit_gfx.setCursor(2, 63);
  u8g2_for_adafruit_gfx.print("Меню: зажать тач 0.8с");

  pushFrame();
  playHappySound();
  delay(5500);
}
// === КОНЕЦ БЛОКА 6Б ===



// =========================================================================
// БЛОК 7: ПОГОДА И ОФИЦИАЛЬНЫЕ КУРСЫ ЦБ РФ (ЧИСТЫЙ HTTP БЕЗ УТЕЧЕК RAM)
// =========================================================================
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

float extractJsonFloatFrom(const String& src, const String& key, int startPos = 0) {
  int kPos = src.indexOf(key, startPos);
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

// Лёгкий HTTP-запрос (тратит < 3 КБ RAM и не вызывает ребут на ESP32-C3)
String fastHttpGet(const String& url, int timeoutMs = 4500) {
  networkBusyLock = true;
  clearSoundQueue();
  yield();

  WiFiClient plainClient;
  plainClient.setTimeout(timeoutMs / 1000);

  HTTPClient http;
  http.setReuse(false);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(timeoutMs);

  String payload = "";
  if (http.begin(plainClient, url)) {
    http.addHeader("User-Agent", BOT_NAME_STR "ESP32/9.2");
    http.addHeader("Connection", "close");
    if (http.GET() == 200) {
      payload = http.getString();
    }
    http.end();
  }
  plainClient.stop();
  networkBusyLock = false;
  yield();
  return payload;
}

float parseCbrXmlRate(const String& xml, const char* charCodeTag) {
  int codePos = xml.indexOf(charCodeTag);
  if (codePos < 0) return 0.0f;

  int nomStart = xml.indexOf("<Nominal>", codePos);
  int nomEnd   = xml.indexOf("</Nominal>", nomStart);
  float nominal = 1.0f;
  if (nomStart > 0 && nomEnd > nomStart) {
    nominal = xml.substring(nomStart + 9, nomEnd).toFloat();
    if (nominal <= 0.0f) nominal = 1.0f;
  }

  int valStart = xml.indexOf("<Value>", codePos);
  int valEnd   = xml.indexOf("</Value>", valStart);
  if (valStart < 0 || valEnd <= valStart) return 0.0f;

  String valStr = xml.substring(valStart + 7, valEnd);
  valStr.replace(',', '.');
  float val = valStr.toFloat();
  return (val > 0.0f) ? (val / nominal) : 0.0f;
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
  String dot = ".", proto = "http"; proto += "://";
  String geoUrl = proto + "geocoding-api" + dot + "open-meteo" + dot + "com/v1/search?name=" +
                  urlEncode(city) + "&count=1&language=en&format=json";
  String geoJson = fastHttpGet(geoUrl, 4500);
  if (geoJson.length() < 30) return false;
  float lat = extractJsonFloatFrom(geoJson, "\"latitude\"");
  float lon = extractJsonFloatFrom(geoJson, "\"longitude\"");
  geoJson = "";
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

void getWeatherAndForecast() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) return;
  updateCityCoordinates();

  String dot = ".", proto = "http"; proto += "://";
  String url = proto + "api" + dot + "open-meteo" + dot + "com/v1/forecast?latitude=" + String(cityLat, 2) +
               "&longitude=" + String(cityLon, 2) +
               "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,pressure_msl,wind_speed_10m,wind_direction_10m" +
               "&daily=weather_code,temperature_2m_max&wind_speed_unit=ms&timezone=auto&forecast_days=3";
  String payload = fastHttpGet(url, 4500);
  if (payload.length() >= 50) {
    int curIdx = payload.indexOf("\"current\":");
    if (curIdx > 0) {
      temperature  = extractJsonFloatFrom(payload, "\"temperature_2m\"", curIdx);
      feelsLike    = extractJsonFloatFrom(payload, "\"apparent_temperature\"", curIdx);
      humidity     = (int)round(extractJsonFloatFrom(payload, "\"relative_humidity_2m\"", curIdx));
      int wCode    = (int)round(extractJsonFloatFrom(payload, "\"weather_code\"", curIdx));
      float pHpa   = extractJsonFloatFrom(payload, "\"pressure_msl\"", curIdx);
      if (pHpa > 500.0f) pressureMmHg = (int)round(pHpa * 0.750062f);
      windSpeedMs  = extractJsonFloatFrom(payload, "\"wind_speed_10m\"", curIdx);
      windDirDeg   = (int)round(extractJsonFloatFrom(payload, "\"wind_direction_10m\"", curIdx));
      decodeWmoCode(wCode, weatherMain, weatherDesc);
    }

    int dIdx = payload.indexOf("\"daily\":");
    if (dIdx > 0) {
      struct tm t; getFastLocalTime(&t);
      const char* days[] = { "Вс", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб" };
      int cPos = payload.indexOf("\"weather_code\":[", dIdx);
      int tPos = payload.indexOf("\"temperature_2m_max\":[", dIdx);
      if (cPos > 0 && tPos > 0) {
        cPos += 16; tPos += 22;
        for (int i = 0; i < 3; i++) {
          int cEnd = payload.indexOf((i < 2) ? ',' : ']', cPos);
          int tEnd = payload.indexOf((i < 2) ? ',' : ']', tPos);
          if (cEnd > cPos && tEnd > tPos) {
            int dCode = payload.substring(cPos, cEnd).toInt();
            fcast[i].temp = (int)round(payload.substring(tPos, tEnd).toFloat());
            String dDesc; decodeWmoCode(dCode, fcast[i].iconType, dDesc);
            fcast[i].dayName = days[(t.tm_wday + i) % 7];
            cPos = cEnd + 1; tPos = tEnd + 1;
          }
        }
      }
    }
  }
  payload = "";
}

void fetchCurrencyRates() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) return;
  String dot = ".", proto = "http"; proto += "://";
  String cbrXml = fastHttpGet(proto + "www" + dot + "cbr" + dot + "ru/scripts/XML_daily" + dot + "asp", 5000);
  if (cbrXml.length() > 100) {
    float usd = parseCbrXmlRate(cbrXml, "<CharCode>USD</CharCode>");
    float eur = parseCbrXmlRate(cbrXml, "<CharCode>EUR</CharCode>");
    float cny = parseCbrXmlRate(cbrXml, "<CharCode>CNY</CharCode>");
    if (usd > 0.01f) rateUsdRub = usd;
    if (eur > 0.01f) rateEurRub = eur;
    if (cny > 0.01f) rateCnyRub = cny;
  }
  cbrXml = "";
  ratesLoadedOnce = true;
}
// === КОНЕЦ БЛОКА 7 ===


// =========================================================================
// БЛОК 8А: ТАМАГОЧИ — ЛОГИКА УХОДА (РИТМ 1 РАЗ В ДЕНЬ)
// =========================================================================
int catFood   = 80;   // Шкала 1 (Сытость / Заряд)
int catMood   = 80;   // Шкала 2 (Игра / Уход / Охлаждение)
int catEnergy = 85;   // Шкала 3 (Бодрость / Сон)
int catXp     = 0;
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
  if (!force && millis() - lastCatSave < 30000UL) return;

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
  if ((1 + (catXp / 100)) > oldLvl) {
    catLevelUpUntil = millis() + 3000UL;
    playSecretMelody();
  }
}

void feedTamagotchiCat() {
  catSleeping = false;
  if (catFood >= 100) {
    #if BOT_MODEL == 1
      catStatusMsg = "Мур! Я уже сытый!";
    #elif BOT_MODEL == 2
      catStatusMsg = "Ква! Животик полон!";
    #elif BOT_MODEL == 3
      catStatusMsg = "Буль! Я уже наелся!";
    #elif BOT_MODEL == 4
      catStatusMsg = "Пи-пи! Зёрен хватит!";
    #else
      catStatusMsg = "Батарея: 100% FULL!";
    #endif
    catMsgUntil = millis() + 2000UL;
    playTapSound();
    return;
  }
  catFood = min(100, catFood + 35);
  catMood = min(100, catMood + 10);
  addCatXp(20);
  catFeedAnimUntil = millis() + 2400UL;
  #if BOT_MODEL == 1
    catStatusMsg = "+35% Вкусная рыбка!";
  #elif BOT_MODEL == 2
    catStatusMsg = "+35% Поймал мошку!";
  #elif BOT_MODEL == 3
    catStatusMsg = "+35% Вкусный корм!";
  #elif BOT_MODEL == 4
    catStatusMsg = "+35% Сладкие зёрна!";
  #else
    catStatusMsg = "+35% Заряд от сети!";
  #endif
  catMsgUntil = millis() + 2400UL;
  playLevelUpMelody();
  saveTamagotchiCat(true);
}

void playTamagotchiCat() {
  catSleeping = false;
  if (catEnergy < 15) {
    catStatusMsg = "Устал, нужен отдых...";
    catMsgUntil = millis() + 2000UL;
    playTapSound();
    return;
  }
  catMood   = min(100, catMood + 35);
  catEnergy = max(0, catEnergy - 5);
  catFood   = max(0, catFood - 3);
  addCatXp(25);
  catPlayAnimUntil = millis() + 2600UL;
  #if BOT_MODEL == 1
    catStatusMsg = "Ура! Игра с клубком!";
  #elif BOT_MODEL == 2
    catStatusMsg = "Ква! Тёплый дождик!";
  #elif BOT_MODEL == 3
    catStatusMsg = "Буль-буль! Пузырьки!";
  #elif BOT_MODEL == 4
    catStatusMsg = "Пи! Погрелся под лампой";
  #else
    catStatusMsg = "Кулер: охлаждение OK!";
  #endif
  catMsgUntil = millis() + 2400UL;
  playMusicMelody();
  saveTamagotchiCat(true);
}

void toggleSleepTamagotchiCat() {
  catSleeping = !catSleeping;
  if (catSleeping) {
    catEnergy = min(100, catEnergy + 30);
    addCatXp(15);
    #if BOT_MODEL == 5
      catStatusMsg = "Режим сна: тихий ход";
    #else
      catStatusMsg = "Уснул: Zzz...";
    #endif
  } else {
    catEnergy = min(100, catEnergy + 15);
    catStatusMsg = "Бодр и полон сил!";
  }
  catMsgUntil = millis() + 2200UL;
  playHappySound();
  saveTamagotchiCat(true);
}

// Тик раз в 30 минут (1 800 000 мс): за 24 часа уходит ~35-40% (комфортно для ухода 1 раз в день)
void updateTamagotchiCat() {
  unsigned long now = millis();
  if (now - lastCatTick < 1800000UL) return;
  lastCatTick = now;

  if (catSleeping || isSilentNightTime()) {
    catEnergy = min(100, catEnergy + 6);
    if ((now / 1800000UL) % 2 == 0) catFood = max(0, catFood - 1);
  } else {
    catFood   = max(0, catFood - 1);
    catMood   = max(0, catMood - 1);
    catEnergy = max(0, catEnergy - 1);
  }
  saveTamagotchiCat(false);
}
// === КОНЕЦ БЛОКА 8А ===
// =========================================================================
// БЛОК 8Б: ТАМАГОЧИ — ОТРИСОВКА ПИТОМЦА (ЭКРАН 6)
// =========================================================================
void drawTamagotchiCatPage() {
  unsigned long now = millis();
  int level = 1 + (catXp / 100);

  display.fillRect(0, 0, 128, 12, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(4, 10);
  if (now < catLevelUpUntil) {
    u8g2_for_adafruit_gfx.print("НОВЫЙ УРОВЕНЬ! LVL "); u8g2_for_adafruit_gfx.print(level);
  } else {
    u8g2_for_adafruit_gfx.print(BOT_NAME_STR " • LVL "); u8g2_for_adafruit_gfx.print(level);
  }
  display.drawFastHLine(0, 13, map(catXp % 100, 0, 100, 0, 128), C_WHITE);

  int cx = 42, cy = 34;
  int bobY = (!catSleeping && !isSilentNightTime()) ? (int)(sin(now / 450.0f) * 1.5f) : 0;
  cy += bobY;

  bool isHungry = (catFood < 35);
  bool isSad    = (catMood < 35);
  bool isSleepy = (catSleeping || catEnergy < 30 || isSilentNightTime());

#if BOT_MODEL == 1
  // 1. КОТИК
  if (isSad || isSleepy) {
    display.drawTriangle(cx - 26, cy - 11, cx - 18, cy - 18, cx - 9, cy - 13, C_WHITE);
    display.drawTriangle(cx + 26, cy - 11, cx + 18, cy - 18, cx + 9, cy - 13, C_WHITE);
  } else {
    display.fillTriangle(cx - 24, cy - 10, cx - 17, cy - 21, cx - 8, cy - 13, C_WHITE);
    display.fillTriangle(cx + 24, cy - 10, cx + 17, cy - 21, cx + 8, cy - 13, C_WHITE);
  }
  display.drawRoundRect(cx - 24, cy - 13, 48, 28, 11, C_WHITE);
  display.drawLine(cx - 32, cy - 2, cx - 22, cy, C_WHITE);
  display.drawLine(cx - 32, cy + 4, cx - 22, cy + 3, C_WHITE);
  display.drawLine(cx + 32, cy - 2, cx + 22, cy, C_WHITE);
  display.drawLine(cx + 32, cy + 4, cx + 22, cy + 3, C_WHITE);
  display.fillTriangle(cx - 2, cy + 3, cx + 2, cy + 3, cx, cy + 6, C_WHITE);
#elif BOT_MODEL == 2
  // 2. ЛЯГУШОНОК НА КУВШИНКЕ
  display.drawCircle(cx - 12, cy - 11, 8, C_WHITE);
  display.drawCircle(cx + 12, cy - 11, 8, C_WHITE);
  display.drawRoundRect(cx - 25, cy - 9, 50, 23, 10, C_WHITE);
  display.fillRect(cx - 19, cy - 10, 38, 5, C_BG);
  display.drawFastHLine(cx - 28, cy + 15, 56, C_WHITE);
#elif BOT_MODEL == 3
  // 3. АКВАРИУМНАЯ РЫБКА
  display.drawCircle(cx - 2, cy, 16, C_WHITE);
  display.drawTriangle(cx + 13, cy, cx + 25, cy - 10, cx + 25, cy + 10, C_WHITE);
  display.drawTriangle(cx - 6, cy - 15, cx + 4, cy - 20, cx + 6, cy - 14, C_WHITE);
  int bub = (now / 180) % 14;
  display.drawCircle(cx - 22, cy - 4 - bub, 2, C_WHITE);
#elif BOT_MODEL == 4
  // 4. ЦЫПЛЁНОК
  display.drawLine(cx, cy - 14, cx - 4, cy - 21, C_WHITE);
  display.drawLine(cx, cy - 14, cx, cy - 22, C_WHITE);
  display.drawLine(cx, cy - 14, cx + 4, cy - 21, C_WHITE);
  display.drawCircle(cx, cy, 16, C_WHITE);
  display.drawTriangle(cx - 22, cy - 1, cx - 15, cy - 6, cx - 15, cy + 4, C_WHITE);
  display.drawTriangle(cx + 22, cy - 1, cx + 15, cy - 6, cx + 15, cy + 4, C_WHITE);
  display.fillTriangle(cx - 4, cy + 3, cx + 4, cy + 3, cx, cy + 8, C_WHITE);
#else
  // 5. МИНИ-РОБОТ
  display.drawFastVLine(cx, cy - 20, 6, C_WHITE);
  display.fillCircle(cx, cy - 21, 2, C_WHITE);
  display.drawRoundRect(cx - 24, cy - 14, 48, 28, 5, C_WHITE);
  display.fillRect(cx - 27, cy - 5, 3, 10, C_WHITE);
  display.fillRect(cx + 24, cy - 5, 3, 10, C_WHITE);
  display.drawRect(cx - 10, cy + 5, 20, 4, C_WHITE);
#endif

  int eyeY = (BOT_MODEL == 2) ? (cy - 11) : (cy - 3);
  if (now < catFeedAnimUntil || now < catPlayAnimUntil) {
    for (int s = -1; s <= 1; s += 2) {
      int ex = cx + s * 11;
      display.drawLine(ex - 4, eyeY + 2, ex, eyeY - 3, C_WHITE);
      display.drawLine(ex, eyeY - 3, ex + 4, eyeY + 2, C_WHITE);
    }
    if (now < catFeedAnimUntil) {
      int fx = cx + 26 - ((now / 70) % 10);
      display.drawBitmap(fx, cy + 2, bmp_tiny_fish, 8, 8, C_WHITE);
    } else {
      int by = cy + 6 - abs((int)(sin(now / 150.0f) * 8.0f));
      display.drawCircle(cx + 30, by, 4, C_WHITE);
    }
  } else if (isSleepy) {
    display.drawFastHLine(cx - 15, eyeY, 8, C_WHITE);
    display.drawFastHLine(cx + 7, eyeY, 8, C_WHITE);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(cx + 25, cy - 10 - ((now / 400) % 4));
    u8g2_for_adafruit_gfx.print("zZ");
  } else {
    bool blink = ((now % 3800) < 130);
    if (blink) {
      display.drawFastHLine(cx - 15, eyeY, 8, C_WHITE);
      display.drawFastHLine(cx + 7, eyeY, 8, C_WHITE);
    } else {
      int lookX = (int)(sin(now / 900.0f) * 2.0f);
      display.fillCircle(cx - 11, eyeY, 4, C_WHITE);
      display.fillCircle(cx - 11 + lookX, eyeY, 2, C_BG);
      display.fillCircle(cx + 11, eyeY, 4, C_WHITE);
      display.fillCircle(cx + 11 + lookX, eyeY, 2, C_BG);
    }
  }

  #if BOT_MODEL == 1 || BOT_MODEL == 2
    if (isHungry || isSad) {
      display.drawLine(cx - 5, cy + 10, cx, cy + 7, C_WHITE);
      display.drawLine(cx, cy + 7, cx + 5, cy + 10, C_WHITE);
    } else {
      display.drawLine(cx - 6, cy + 7, cx, cy + 10, C_WHITE);
      display.drawLine(cx, cy + 10, cx + 6, cy + 7, C_WHITE);
    }
  #endif

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  #if BOT_MODEL == 5
    const char* l1 = "З"; const char* l2 = "О"; const char* l3 = "С";
  #else
    const char* l1 = "Е"; const char* l2 = "И"; const char* l3 = "С";
  #endif
  u8g2_for_adafruit_gfx.setCursor(86, 23); u8g2_for_adafruit_gfx.print(l1);
  display.drawRect(94, 16, 32, 7, C_WHITE);
  display.fillRect(96, 18, map(catFood, 0, 100, 0, 28), 3, C_WHITE);

  u8g2_for_adafruit_gfx.setCursor(86, 35); u8g2_for_adafruit_gfx.print(l2);
  display.drawRect(94, 28, 32, 7, C_WHITE);
  display.fillRect(96, 30, map(catMood, 0, 100, 0, 28), 3, C_WHITE);

  u8g2_for_adafruit_gfx.setCursor(86, 47); u8g2_for_adafruit_gfx.print(l3);
  display.drawRect(94, 40, 32, 7, C_WHITE);
  display.fillRect(96, 42, map(catEnergy, 0, 100, 0, 28), 3, C_WHITE);

  display.drawFastHLine(2, 52, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(2, 62);
  if (now < catMsgUntil) u8g2_for_adafruit_gfx.print(catStatusMsg);
  else if (isHungry)     u8g2_for_adafruit_gfx.print("Нужна подпитка! (1т)");
  else if (isSad)        u8g2_for_adafruit_gfx.print("Скучно! (2 тапа)");
  else                   u8g2_for_adafruit_gfx.print("1:Еда  2:Уход  3:Сон");
}
// === КОНЕЦ БЛОКА 8Б ===

// =========================================================================
// БЛОК 9: ФИЗИКА КРУПНЫХ ГЛАЗ И ДЕТАЛИ МОРДОЧЕК (ЭКРАН 0)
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
                   currentMood == F_CURIOUS_ASYM || currentMood == C_CYCLOPS_OPTIC);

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
// === КОНЕЦ БЛОКА 9 ===

// =========================================================================
// БЛОК 10А: ОТРИСОВКА ГЛАЗ (ДРУЖЕЛЮБНЫЙ, ВЕСЕЛЬЧАК, ВОРЧУН)
// =========================================================================
void drawEmoPage() {
  updatePhysicsAndMood();
  unsigned long now = millis();

  // ================= 0. ДРУЖЕЛЮБНЫЙ (100..105) =================
  if (currentMood == F_BIG_SPARK) {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    display.drawCircle(64, 48, 10, C_WHITE); display.fillRect(52, 37, 24, 11, C_BG);
  } else if (currentMood == F_HAPPY_ARCH) {
    int bob = (int)(sin(now / 220.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      for (int t = 0; t < 4; t++) {
        display.drawLine(cx - 18, 32 + t + bob, cx, 14 + t + bob, C_WHITE);
        display.drawLine(cx, 14 + t + bob, cx + 18, 32 + t + bob, C_WHITE);
      }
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
  } else if (currentMood == F_WIDE_WONDER) {
    int lx = (int)(sin(now / 300.0f) * 3.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 27, 18, C_WHITE); display.fillCircle(cx + lx, 27, 10, C_BG);
      display.fillCircle(cx + lx + 4, 22, 3, C_WHITE); display.fillCircle(cx + lx - 4, 31, 2, C_WHITE);
    }
    display.drawCircle(64, 53, 4 + ((now / 350) % 2), C_WHITE);
  }

  // ================= 1. ВЕСЕЛЬЧАК (110..115) =================
  else if (currentMood == J_LAUGH_XD) {
    int hop = abs((int)(sin(now / 130.0f) * 2.0f));
    for (int t = 0; t < 4; t++) {
      display.drawLine(14, 10 + t - hop, 44, 21 + t - hop, C_WHITE); display.drawLine(44, 21 + t - hop, 14, 32 + t - hop, C_WHITE);
      display.drawLine(114, 10 + t - hop, 84, 21 + t - hop, C_WHITE); display.drawLine(84, 21 + t - hop, 114, 32 + t - hop, C_WHITE);
    }
    display.fillCircle(64, 42 + hop / 2, 13, C_WHITE); display.fillRect(49, 28 + hop / 2, 30, 14, C_BG);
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
  } else if (currentMood == J_MEGA_SHOCK) {
    int vib = ((now / 70) % 2 == 0) ? -1 : 1;
    display.fillCircle(34 + vib, 26, 18, C_WHITE); display.fillCircle(34, 26, 5, C_BG);
    display.fillCircle(94 - vib, 26, 11, C_WHITE); display.fillCircle(94, 26, 3, C_BG);
    display.drawCircle(64, 51, 7 + ((now / 150) % 2), C_WHITE);
  } else if (currentMood == J_HYPNO_WHIRL) {
    int ph = (now / 110) % 4;
    for (int i = 0; i < 2; i++) for (int r = 3 + ph; r <= 17; r += 4) display.drawCircle(i == 0 ? 34 : 94, 28, r, C_WHITE);
    display.drawLine(52, 53, 60, 49, C_WHITE); display.drawLine(60, 49, 68, 53, C_WHITE); display.drawLine(68, 53, 76, 49, C_WHITE);
  } else if (currentMood == J_TOOTHY_GRIN) {
    int ch = ((now / 140) % 2 == 0) ? 0 : 2;
    display.fillCircle(34, 22, 14, C_WHITE); display.fillCircle(38, 22, 5, C_BG);
    display.fillCircle(94, 22, 14, C_WHITE); display.fillCircle(90, 22, 5, C_BG);
    display.drawRoundRect(40, 42 + ch, 48, 14 - ch, 5, C_WHITE);
    for (int x = 48; x < 84; x += 8) display.drawFastVLine(x, 42 + ch, 14 - ch, C_WHITE);
    display.drawFastHLine(40, 49, 48, C_WHITE);
  }

  // ================= 2. ВОРЧУН (120..125) =================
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
  }
// === КОНЕЦ БЛОКА 10А ===

// =========================================================================
// БЛОК 10Б: ОТРИСОВКА ГЛАЗ (СОНЯ И КИБОРГ) И ЗАВЕРШЕНИЕ drawEmoPage()
// =========================================================================
  // ================= 3. СОНЯ (130..135) =================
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
  } else if (currentMood == S_CRESCENT_NAP) {
    int br = (int)(sin(now / 480.0f) * 2.0f);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.fillCircle(cx, 28 + br, 15, C_WHITE); display.fillCircle(cx + 8, 24 + br, 14, C_BG);
    }
    display.drawCircle(64, 50, 5, C_WHITE); display.fillRect(57, 44, 14, 6, C_BG);
  }

  // ================= 4. КИБОРГ (140..145) =================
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
  } else if (currentMood == C_RADAR_DISH) {
    float ang = now / 280.0;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 34 : 94;
      display.drawCircle(cx, 28, 16, C_WHITE); display.drawCircle(cx, 28, 8, C_WHITE);
      display.drawLine(cx, 28, cx + (int)(cos(ang) * 16), 28 + (int)(sin(ang) * 16), C_WHITE);
    }
  }

  extern unsigned long superCatUntil;
  if (now < superCatUntil) {
    if ((now / 120) % 2 == 0) display.drawRect(0, 0, 128, 64, C_WHITE);
    display.fillRect(26, 56, 76, 8, C_BG);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_5x7_t_cyrillic); u8g2_for_adafruit_gfx.setFontMode(1); u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(30, 63); u8g2_for_adafruit_gfx.print("ТУРБО-РЕЖИМ!");
  } else if (now < charBannerUntil) {
    const char* cName = "ДРУЖЕЛЮБ";
    if (robotCharacter == CHAR_JOKER)       cName = "ВЕСЕЛЬЧАК";
    else if (robotCharacter == CHAR_GRUMPY) cName = "ВОРЧУН";
    else if (robotCharacter == CHAR_SLEEPY) cName = "СОНЯ";
    else if (robotCharacter == CHAR_CYBORG) cName = "КИБОРГ";

    u8g2_for_adafruit_gfx.setFont(u8g2_font_5x7_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    int nw = u8g2_for_adafruit_gfx.getUTF8Width(cName);
    int nx = (128 - nw) / 2;
    display.fillRect(nx - 2, 56, nw + 4, 8, C_BG);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(nx, 63);
    u8g2_for_adafruit_gfx.print(cName);
  }

  if ((catFood < 25 || catMood < 25) && ((now / 600) % 2 == 0)) {
    display.drawBitmap(2, 1, bmp_tiny_fish, 8, 8, C_WHITE);
  }
}
// === КОНЕЦ БЛОКА 10Б ===


// =========================================================================
// БЛОК 11А: ЖИВОЕ СУЩЕСТВО (ТАБЛИЦА ЭМОЦИЙ, ГОЛОС И УПРАВЛЕНИЕ МОРФИНГОМ)
// =========================================================================
const int TOTAL_EMOTIONS = 26;
const FaceParams emotions[TOTAL_EMOTIONS] PROGMEM = {
  { 36, 26, 12, 8, 0.00f, 0.00f,   2, -1,  0.40f, 18, 0.00f, 0.25f,  0.00f, 0 }, // 0: Базовый дружелюбный
  { 37, 27, 12, 9, 0.00f, 0.08f,   6, -2,  0.70f, 20, 0.00f, 0.55f,  0.04f, 0 }, // 1: Мягкая улыбка
  { 35, 25, 11, 8, 0.12f, 0.00f,  -5,  1,  0.18f, 16, 0.00f, 0.10f,  0.10f, 3 }, // 2: Задумчивый взгляд
  { 36, 22, 10, 6, 0.28f, 0.00f,   8,  2,  0.08f, 14, 0.00f, 0.00f,  0.00f, 7 }, // 3: Сонливость / прищур
  { 37, 16,  8, 0, 0.88f, 0.10f,  10,  3,  0.05f, 14, 0.20f, 0.15f,  0.02f, 7 }, // 4: Тихий сон (сопение)
  { 37, 16,  8, 0, 0.90f, 0.12f,  12,  3,  0.00f, 16, 0.65f, 0.20f,  0.00f, 7 }, // 5: Глубокий сон (храп)
  { 38, 26, 12, 9, 0.00f, 0.14f,   5, -2,  0.88f, 22, 0.05f, 0.80f,  0.00f, 1 }, // 6: Тёплая радость
  { 39, 23, 11, 8, 0.04f, 0.22f,   6, -2,  0.96f, 24, 0.25f, 0.95f,  0.04f, 1 }, // 7: Счастливый прищур
  { 40, 28, 13, 10, 0.00f, 0.10f,  9, -3,  1.00f, 26, 0.55f, 1.00f,  0.00f, 2 }, // 8: Сияющий восторг
  { 38, 16,  8, 0, 0.18f, 0.34f,   7, -2,  1.00f, 26, 0.65f, 1.00f,  0.00f, 1 }, // 9: Смех (^ ^)
  { 38, 27, 12, 9, 0.00f, 0.14f,   9, -2,  0.82f, 20, 0.00f, 1.00f,  0.03f, 1 }, // 10: Нежное умиление
  { 40, 28, 13, 10, 0.00f, 0.12f, 10, -3,  0.95f, 24, 0.20f, 1.00f,  0.00f, 2 }, // 11: Любовь и нежность
  { 38, 27, 12, 8, 0.00f, 0.00f,  12, -3,  0.10f, 14, 0.25f, 0.20f,  0.26f, 3 }, // 12: Интерес-вопрос (?)
  { 41, 29, 14, 6, 0.00f, 0.00f,  14, -4, -0.08f, 14, 0.68f, 0.25f,  0.00f, 4 }, // 13: Удивление «О!»
  { 42, 29, 14, 5, 0.00f, 0.00f,  16, -4, -0.26f, 16, 0.85f, 0.00f,  0.04f, 4 }, // 14: Большой шок
  { 37, 25, 11, 7, 0.14f, 0.06f,  -8, -1,  0.35f, 18, 0.00f, 0.10f, -0.22f, 3 }, // 15: Хитрый прищур
  { 36, 25, 11, 8, 0.08f, 0.00f,  15, -2, -0.20f, 16, 0.30f, 0.45f, -0.24f, 3 }, // 16: Озадаченность
  { 35, 25, 11, 8, 0.16f, 0.00f,  18,  1, -0.56f, 18, 0.00f, 0.00f,  0.00f, 5 }, // 17: Грусть
  { 36, 23, 10, 7, 0.18f, 0.06f,  12,  2,  0.00f, 18, 0.95f, 0.25f,  0.03f, 7 }, // 18: Широкий зевок
  { 38, 27, 12, 9, 0.10f, 0.04f,  22,  1, -0.54f, 16, 0.10f, 0.60f,  0.00f, 5 }, // 19: Просящие глазки
  { 36, 22, 10, 7, 0.26f, 0.10f, -16,  2, -0.22f, 18, 0.00f, 0.00f,  0.10f, 6 }, // 20: Подозрительный прищур
  { 36, 23, 10, 7, 0.20f, 0.06f, -22,  2, -0.62f, 20, 0.00f, 0.00f,  0.00f, 6 }, // 21: Обида (надутые щёки)
  { 37, 22, 10, 7, 0.22f, 0.08f, -26,  3, -0.78f, 20, 0.22f, 0.00f,  0.04f, 6 }, // 22: Сильная обида
  { 37, 24, 11, 8, 0.10f, 0.08f, -14,  1,  0.72f, 22, 0.00f, 0.45f, -0.20f, 1 }, // 23: Озорная ухмылка
  { 37, 19,  9, 0, 0.22f, 0.34f,  16, -2,  0.00f, 18, 0.78f, 0.55f,  0.00f, 4 }, // 24: Чихание («Апчхи!»)
  { 37, 25, 11, 8, 0.00f, 0.06f,   7, -2,  0.55f, 22, 0.00f, 0.70f,  0.00f, 1 }  // 25: Игривый язык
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

float kSleepAmt = 0.0f, kSnoreAmt = 0.0f, kLoveAmt = 0.0f, kQuestionAmt = 0.0f;
float kPoutAmt = 0.0f, kSneezeAmt = 0.0f, kTongueAmt = 0.0f;
float kSingMouth = 0.0f;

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
    if (pick == kLastEmotion) pick = nightPool[random(0, 4)];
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
    case 1: playNote(523, 70); playNote(659, 70); playNote(784, 80); playNote(1047, 130); break; // Радость / любовь
    case 2: playNote(784, 60); playNote(988, 60); playNote(1175, 65); playNote(1568, 120); break; // Восторг
    case 3: playNote(440, 80); playNote(554, 85); playNote(784, 130); break;                     // Вопрос «м-м?»
    case 4: playNote(659, 65); playNote(1319, 90); playNote(880, 100); break;                    // Удивление / чих
    case 5: playNote(494, 95); playNote(440, 95); playNote(370, 110); playNote(294, 160); break; // Грусть
    case 6: playNote(210, 75); playNote(175, 75); playNote(195, 75); playNote(155, 150); break;  // Обида / бурчание
    case 7: playNote(587, 100); playNote(440, 110); playNote(330, 160); break;                   // Зевок / сон
    default: playNote(494, 70); playNote(659, 105); break;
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
  nextKawaiiEmotionTime = millis() + random(9000, 13000);
  if (withVoice) playKawaiiVoiceGroup(targetFace.voiceGrp);
}

float kSmoothstep(float t) { t = constrain(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }
float kLerp(float a, float b, float t) { return a + (b - a) * t; }
// === КОНЕЦ БЛОКА 11А ===


// =========================================================================
// БЛОК 11Б: ОТРИСОВКА ГЛАЗ И АНАТОМИИ 5 СУЩЕСТВ (ЭКРАН 1 — МОРФИНГ)
// =========================================================================
void drawKawaiiOledEye(int cx, int cy, float w, float h, float r, float pupilR,
                       float topLid, float botLid, float browAng, float browOff,
                       bool isLeft, int browStyle) {
  unsigned long now = millis();
  int iw = (int)w;
  int ih = (int)max(4.0f, h * (1.0f - kBlinkVal * 0.92f));
  int ir = min((int)r, min(iw / 2, ih / 2));

  int x0 = cx - iw / 2;
  int y0 = cy - ih / 2;

  display.fillRoundRect(x0, y0, iw, ih, ir, C_WHITE);

  int lidDrop = (int)(ih * topLid);
  int botRise = (int)(ih * botLid);

  if (pupilR > 1.8f && ih > 10) {
    int openCenterY = cy + (lidDrop - botRise) / 2;
    int maxOffX = max(2, iw / 2 - (int)pupilR - 2);
    int maxOffY = max(1, (ih - lidDrop - botRise) / 2 - (int)pupilR - 1);
    int px = cx + constrain((int)(kLookX * 0.95f), -maxOffX, maxOffX);
    int py = openCenterY + constrain((int)(kLookY * 0.85f), -maxOffY, maxOffY);
    float pulseP = 1.0f + sinf(now / 420.0f) * 0.08f;
    int pr = (int)min(pupilR * pulseP, (float)(min(iw, ih) / 2 - 2));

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
    display.fillRect(x0 - 2, max(0, y0 - 2), iw + 4, max(0, yBase - max(0, y0 - 2)), C_BG);
    if (tilt > 0) {
      display.fillTriangle(x0 - 2, yBase, x0 + iw + 2, yBase, x0 + iw + 2, yBase + tilt, C_BG);
    } else if (tilt < 0) {
      display.fillTriangle(x0 - 2, yBase, x0 + iw + 2, yBase, x0 - 2, yBase - tilt, C_BG);
    }
    display.drawLine(x0 + 1, yBase - (tilt < 0 ? tilt : 0), x0 + iw - 1, yBase + (tilt > 0 ? tilt : 0), C_WHITE);
  }

  if (botRise > 1) {
    int arcY = y0 + ih + iw / 2 - botRise;
    display.fillCircle(cx, arcY, iw / 2 + 1, C_BG);
  }

  int browBob = (int)(sinf(now / 480.0f + (isLeft ? 0.0f : 0.6f)) * 1.2f) + (int)(kLookY * 0.25f);
  int by = constrain(y0 - 5 + (int)browOff + browBob, 2, 14);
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

void drawCreatureAnatomyOverlay(int swayX, int breathY, unsigned long now) {
#if BOT_MODEL == 1
  // 1. КОТ: крупные ушки по углам, усы и носик
  int earDroop = (int)(kPoutAmt * 5.0f + kSleepAmt * 3.0f);
  display.fillTriangle(4 + swayX, 14, 15 + swayX, 0 + earDroop, 28 + swayX, 11, C_WHITE);
  display.fillTriangle(124 + swayX, 14, 113 + swayX, 0 + earDroop, 100 + swayX, 11, C_WHITE);
  display.drawLine(0, 41 + breathY / 2, 13 + swayX, 43 + breathY / 2, C_WHITE);
  display.drawLine(0, 48 + breathY / 2, 13 + swayX, 47 + breathY / 2, C_WHITE);
  display.drawLine(127, 41 + breathY / 2, 115 + swayX, 43 + breathY / 2, C_WHITE);
  display.drawLine(127, 48 + breathY / 2, 115 + swayX, 47 + breathY / 2, C_WHITE);
  display.fillTriangle(61 + swayX, 46 + breathY / 2, 67 + swayX, 46 + breathY / 2, 64 + swayX, 49 + breathY / 2, C_WHITE);

#elif BOT_MODEL == 2
  // 2. ЛЯГУШОНОК: крупные верхние дуги глазниц и ноздри
  display.drawCircle(32 + swayX, 24 + breathY, 22, C_WHITE);
  display.drawCircle(96 + swayX, 24 + breathY, 22, C_WHITE);
  display.fillRect(10 + swayX, 24 + breathY, 108, 38, C_BG);
  display.fillCircle(59 + swayX, 46 + breathY / 2, 1, C_WHITE);
  display.fillCircle(69 + swayX, 46 + breathY / 2, 1, C_WHITE);

#elif BOT_MODEL == 3
  // 3. РЫБКА / АКСОЛОТЛЬ: 3 пары крупных жабр-кисточек по бокам и пузырьки
  int gillWave = (int)(sinf(now / 320.0f) * 2.5f);
  for (int g = 0; g < 3; g++) {
    int gy = 18 + g * 12 + breathY / 2;
    display.drawLine(11 + swayX, gy, 2 + swayX, gy - 4 + gillWave, C_WHITE);
    display.drawLine(11 + swayX, gy + 1, 2 + swayX, gy - 3 + gillWave, C_WHITE);
    display.fillCircle(2 + swayX, gy - 4 + gillWave, 1, C_WHITE);

    display.drawLine(117 + swayX, gy, 126 + swayX, gy - 4 - gillWave, C_WHITE);
    display.drawLine(117 + swayX, gy + 1, 126 + swayX, gy - 3 - gillWave, C_WHITE);
    display.fillCircle(126 + swayX, gy - 4 - gillWave, 1, C_WHITE);
  }
  int bubY = 44 - ((now / 130) % 38);
  display.drawCircle(118, bubY, 2, C_WHITE);

#elif BOT_MODEL == 4
  // 4. ЦЫПЛЁНОК: крупный хохолок сверху и крылышки по бокам
  int crestTilt = (int)(sinf(now / 360.0f) * 2.0f + kPoutAmt * 3.0f);
  display.drawLine(64 + swayX, 9, 57 + swayX + crestTilt, 1, C_WHITE);
  display.drawLine(64 + swayX, 9, 64 + swayX + crestTilt, 0, C_WHITE);
  display.drawLine(64 + swayX, 9, 71 + swayX + crestTilt, 1, C_WHITE);
  int wingFlap = (int)(sinf(now / 260.0f) * 2.0f);
  display.drawTriangle(2, 42 + wingFlap, 11 + swayX, 36, 11 + swayX, 48, C_WHITE);
  display.drawTriangle(125, 42 - wingFlap, 117 + swayX, 36, 117 + swayX, 48, C_WHITE);

#else
  // 5. МИНИ-РОБОТ: крупный скруглённый визор-корпус и мигающая антенна сверху
  display.drawRoundRect(5 + swayX, 11, 118, 52, 9, C_WHITE);
  int antSway = (int)(sinf(now / 400.0f) * 2.0f);
  display.drawFastVLine(64 + swayX, 4, 7, C_WHITE);
  display.drawFastVLine(65 + swayX, 4, 7, C_WHITE);
  if ((now / 250) % 2 == 0) display.fillCircle(64 + swayX + antSway, 3, 2, C_WHITE);
  else                       display.drawCircle(64 + swayX + antSway, 3, 2, C_WHITE);
#endif
}
// === КОНЕЦ БЛОКА 11Б ===

// =========================================================================
// БЛОК 11В-1: ЖИВОЕ СУЩЕСТВО — МОРФИНГ И ОТРИСОВКА ГЛАЗ (ЭКРАН 1)
// =========================================================================
void drawKawaiiMorphPage() {
  unsigned long now = millis();
  if (!kawaiiFaceInit) {
    curFace = readEmotionProgmem(0);
    startFace = curFace;
    targetFace = curFace;
    nextKawaiiEmotionTime = now + 9000UL;
    kawaiiFaceInit = true;
  }

  extern uint16_t sqCurrentFreq;
  extern bool sqIsLongMelody;
  bool isSinging = (sqIsLongMelody && sqCurrentFreq > 0);
  float targetSing = isSinging ? constrain(0.35f + ((float)sqCurrentFreq - 300.0f) / 1100.0f, 0.35f, 1.0f) : 0.0f;
  kSingMouth += (targetSing - kSingMouth) * 0.38f;

  // Автосмена эмоций без звука (withVoice = false)
  if (!sqIsLongMelody && now > nextKawaiiEmotionTime) {
    setNextEmotion(getNextKawaiiEmotion(isSilentNightTime()), false, 1500UL);
    nextKawaiiEmotionTime = now + random(9000, 13000);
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

  kSleepAmt    += (((curEmotionIdx == 4 || curEmotionIdx == 5) ? 1.0f : 0.0f) - kSleepAmt)    * 0.12f;
  kSnoreAmt    += (((curEmotionIdx == 5)  ? 1.0f : 0.0f) - kSnoreAmt)    * 0.12f;
  kLoveAmt     += (((curEmotionIdx == 11) ? 1.0f : 0.0f) - kLoveAmt)     * 0.14f;
  kQuestionAmt += (((curEmotionIdx == 12) ? 1.0f : 0.0f) - kQuestionAmt) * 0.14f;
  kPoutAmt     += (((curEmotionIdx == 21 || curEmotionIdx == 22) ? 1.0f : 0.0f) - kPoutAmt) * 0.14f;
  kSneezeAmt   += (((curEmotionIdx == 24) ? 1.0f : 0.0f) - kSneezeAmt)   * 0.15f;
  kTongueAmt   += (((curEmotionIdx == 25) ? 1.0f : 0.0f) - kTongueAmt)   * 0.14f;

  float breathSpeed = sqIsLongMelody ? 220.0f : ((kSleepAmt > 0.3f) ? 540.0f : 640.0f);
  float breathY = sinf(now / breathSpeed) * (2.2f + kSleepAmt * 1.4f + (sqIsLongMelody ? 1.2f : 0.0f));
  float headSwayX = sinf(now / 1100.0f) * (2.5f * (1.0f - kSleepAmt)) + kLookX * 0.35f;
  int sneezeShake = (kSneezeAmt > 0.45f && ((now / 70) % 2 == 0)) ? 1 : 0;

  if (now > kNextLookTime) {
    if (kPoutAmt > 0.4f) {
      kTargetLookX = (random(0, 2) == 0) ? -9.0f : 9.0f;
      kTargetLookY = -3.0f;
    } else if (kQuestionAmt > 0.4f) {
      kTargetLookX = 7.0f;
      kTargetLookY = -4.0f;
    } else {
      kTargetLookX = random(-10, 11);
      kTargetLookY = random(-6, 7);
    }
    kNextLookTime = now + random(1100, 2400);
  }
  kLookX += (kTargetLookX - kLookX) * 0.18f;
  kLookY += (kTargetLookY - kLookY) * 0.18f;

  if (!kIsBlinking && kSleepAmt < 0.4f && kSneezeAmt < 0.4f && now > kNextBlinkTime) {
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
        if (kBlinkRepeats > 0) { kBlinkRepeats--; kBlinkClosing = true; }
        else { kIsBlinking = false; kNextBlinkTime = now + random(1600, 3400); }
      }
    }
  }

  int browStyle = 0;
  uint8_t vg = targetFace.voiceGrp;
  if (sqIsLongMelody || vg == 1 || vg == 2) browStyle = 1;
  else if (vg == 3 || vg == 4)              browStyle = 2;
  else if (vg == 5 || vg == 7)              browStyle = 3;
  else if (vg == 6)                         browStyle = 4;

  drawCreatureAnatomyOverlay((int)headSwayX + sneezeShake, (int)breathY, now);

  int baseEyeY = (BOT_MODEL == 2) ? 26 : 30;
  int eyeY = baseEyeY + (int)breathY;
  int leftEyeX  = 32 + (int)headSwayX + sneezeShake;
  int rightEyeX = 96 + (int)headSwayX + sneezeShake;

  float leftH  = curFace.eyeH * (1.0f + curFace.asym);
  float rightH = curFace.eyeH * (1.0f - curFace.asym);

  if (kSneezeAmt > 0.45f) {
    for (int t = 0; t < 3; t++) {
      display.drawLine(leftEyeX - 13, eyeY - 7 + t, leftEyeX + 9, eyeY + t, C_WHITE);
      display.drawLine(leftEyeX + 9, eyeY + t, leftEyeX - 13, eyeY + 7 + t, C_WHITE);
      display.drawLine(rightEyeX + 13, eyeY - 7 + t, rightEyeX - 9, eyeY + t, C_WHITE);
      display.drawLine(rightEyeX - 9, eyeY + t, rightEyeX + 13, eyeY + 7 + t, C_WHITE);
    }
    int sp = (now / 85) % 10;
    display.fillCircle(44 - sp, 52 + sp / 3, 1, C_WHITE);
    display.fillCircle(84 + sp, 52 + sp / 3, 1, C_WHITE);
  } else {
    drawKawaiiOledEye(leftEyeX, eyeY, curFace.eyeW, leftH, curFace.eyeR, curFace.pupilR,
                      curFace.topLid, curFace.botLid, curFace.browAngle, curFace.browOffset,
                      true, browStyle);
    drawKawaiiOledEye(rightEyeX, eyeY, curFace.eyeW, rightH, curFace.eyeR, curFace.pupilR,
                      curFace.topLid, curFace.botLid, curFace.browAngle, curFace.browOffset,
                      false, browStyle);
  }
// === КОНЕЦ БЛОКА 11В-1 ===
// =========================================================================
// БЛОК 11В-2: ЖИВОЕ СУЩЕСТВО — ЩЁКИ, РОТ, СЕРДЕЧКИ И ХРАП (ЗАВЕРШЕНИЕ)
// =========================================================================
  if (kPoutAmt > 0.35f) {
    int puff = (int)(kPoutAmt * (6.0f + sinf(now / 220.0f) * 1.5f));
    display.drawCircle(14 + (int)headSwayX, 49, puff, C_WHITE);
    display.drawCircle(114 + (int)headSwayX, 49, puff, C_WHITE);
  } else if (curFace.blush > 0.35f) {
    int blushShift = (int)(headSwayX * 0.8f);
    int blushY = 50 + (int)(breathY * 0.4f);
    for (int s = 0; s < 3; s++) {
      display.drawLine(8 + s * 4 + blushShift, blushY, 11 + s * 4 + blushShift, blushY - 3, C_WHITE);
      display.drawLine(110 + s * 4 + blushShift, blushY, 113 + s * 4 + blushShift, blushY - 3, C_WHITE);
    }
  }

  if (kLoveAmt > 0.35f) {
    int hy = (now / 150) % 10;
    drawMiniHeartAt(10, 18 - hy / 2, 3, C_WHITE);
    drawMiniHeartAt(118, 20 - ((hy + 5) % 10) / 2, 3, C_WHITE);
  }

  if (kQuestionAmt > 0.35f) {
    int qBob = (int)(sinf(now / 240.0f) * 2.0f);
    display.drawBitmap(110, 2 + qBob, bmp_question, 16, 16, C_WHITE);
  }

  int mx = 64 + (int)headSwayX + sneezeShake + (int)(kLookX * 0.35f * (1.0f - kSleepAmt));
  int my = 56 + (int)(breathY * 0.4f);
  int mw = (int)(curFace.mouthWidth + sinf(now / 520.0f) * 1.5f);
  int curve = (int)(curFace.mouthCurve * 4.5f);
  float snoreOpen = kSnoreAmt * (0.45f + 0.45f * sinf(now / 520.0f));
  float idleMurmur = (kSleepAmt < 0.2f && curFace.mouthOpen < 0.1f) ? max(0.0f, sinf(now / 380.0f) * 0.18f) : 0.0f;
  float effectiveOpen = max(curFace.mouthOpen, max(snoreOpen, max(kSingMouth, idleMurmur)));
  int openH = (int)(effectiveOpen * 8.0f);

#if BOT_MODEL == 4
  int beakOpen = max(2, openH);
  display.fillTriangle(mx - 6, my - 2, mx + 6, my - 2, mx, my - 2 - beakOpen / 2, C_WHITE);
  display.drawTriangle(mx - 5, my - 1, mx + 5, my - 1, mx, my + 2 + beakOpen / 2, C_WHITE);
#elif BOT_MODEL == 5
  if (openH > 2 || kSingMouth > 0.2f) {
    for (int x = mx - 12; x <= mx + 12; x += 4) {
      int barH = 2 + abs((int)(sinf(now / 110.0f + x) * (openH + 2)));
      display.fillRect(x, my - barH / 2, 2, barH, C_WHITE);
    }
  } else {
    display.drawFastHLine(mx - 12, my, 24, C_WHITE);
    display.drawFastHLine(mx - 12, my + 1, 24, C_WHITE);
  }
#else
  if (kTongueAmt > 0.45f && kSingMouth < 0.2f) {
    int wag = (int)(sinf(now / 160.0f) * 2.5f);
    display.drawFastHLine(mx - 10, my - 3, 20, C_WHITE);
    display.fillRoundRect(mx - 5 + wag, my - 3, 10, 9, 4, C_WHITE);
    display.drawFastVLine(mx + wag, my - 1, 5, C_BG);
  } else if (openH > 2) {
    int rw = max(7, (mw * 2) / 3);
    if (kSingMouth > 0.25f) rw = 7 + (int)(kSingMouth * 7.0f);
    display.drawRoundRect(mx - rw / 2, my - openH / 2, rw, openH, openH / 2, C_WHITE);
  } else {
    for (int dx = -mw / 2; dx <= mw / 2; dx++) {
      float norm = (float)dx / (float)max(1, mw / 2);
      float wShape = (curFace.mouthCurve > 0.35f) ? (1.0f - fabsf(norm)) * fabsf(norm) * 2.4f : (1.0f - norm * norm);
      int dy = (int)(wShape * curve);
      display.fillRect(mx + dx, my + dy, 1, 2, C_WHITE);
    }
  }
#endif

  if (sqIsLongMelody) {
    int nStep = (now / 140) % 8;
    int nx1 = 58 + (int)(sinf(now / 220.0f) * 3.0f);
    int ny1 = 11 - nStep;
    display.fillCircle(nx1, ny1, 2, C_WHITE);
    display.drawFastVLine(nx1 + 2, ny1 - 5, 5, C_WHITE);
  }

  if (kSleepAmt > 0.15f && !sqIsLongMelody) {
    float bCycle = 0.5f + 0.5f * sinf(now / 550.0f);
    int bubR = (int)(kSleepAmt * (4.0f + bCycle * 6.0f));
    if (bubR >= 2) {
      int bx = mx + 5 + bubR / 2;
      int by = my - 6;
      display.fillCircle(bx, by, bubR, C_BG);
      display.drawCircle(bx, by, bubR, C_WHITE);
    }
    display.setFont(NULL);
    display.setTextSize(1);
    display.setTextColor(C_WHITE);
    display.setCursor(112, 8 - ((now / 350) % 4));
    display.print("zZ");
  }
}
// === КОНЕЦ БЛОКА 11В-2 ===

// =========================================================================
// БЛОК 12: ЧАСЫ, МИРОВОЕ ВРЕМЯ (ЭКРАН 2) И ПОГОДА (ЭКРАН 3)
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

  display.setTextColor(C_WHITE);
  display.setFont(&FreeSansBold12pt7b);
  display.setTextSize(1);
  char timeStr[6]; sprintf(timeStr, "%02d:%02d", t.tm_hour, t.tm_min);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(timeStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2 - 2, 26);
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
  int degX = constrain(x1 + w + 5, 18, 86);
  display.drawCircle(degX, 18, 2, C_WHITE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(4, 46);
  u8g2_for_adafruit_gfx.print("Влаж:"); u8g2_for_adafruit_gfx.print(humidity); u8g2_for_adafruit_gfx.print("% Ощ:"); u8g2_for_adafruit_gfx.print((int)round(feelsLike));

  display.drawFastHLine(2, 51, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(4, 62);
  u8g2_for_adafruit_gfx.print(weatherDesc + " (1/3)");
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
  u8g2_for_adafruit_gfx.print("1 тап: 3 дня (2/3)");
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
  u8g2_for_adafruit_gfx.setCursor(4, 62);
  u8g2_for_adafruit_gfx.print("1т:погода 2т:обнов.");
}
// === КОНЕЦ БЛОКА 12 ===
// =========================================================================
// БЛОК 13: ФАЗЫ ЛУНЫ (ЭКРАН 4) И СОЛНЦЕ / ФОТОЧАС (ЭКРАН 5)
// =========================================================================
void drawMoonPhasePage() {
  struct tm t;
  int y = 2026, m = 12, d = 30;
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

void drawSunInfoPage() {
  struct tm t;
  int y = 2026, m = 12, d = 30, curMin = 720, tzMin = 300;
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
// === КОНЕЦ БЛОКА 13 ===

// =========================================================================
// БЛОК 14: КУРСЫ ЦБ РФ (7), СИСТЕМА (12), К-Н-Б (8), КУБИК D6 (9), МОНЕТКА (10)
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

int rpsChoice = 0;
bool rpsSpinning = false;
unsigned long rpsSpinStart = 0;

void startRpsGame() {
  currentPage = 8;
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
  u8g2_for_adafruit_gfx.setCursor(46, 36);
  u8g2_for_adafruit_gfx.print(rpsSpinning ? "Думаю..." : label);

  display.drawFastHLine(2, 51, 124, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setCursor(18, 62);
  u8g2_for_adafruit_gfx.print("1 тап: играть ещё");
}

int diceD6Val = 6; bool diceD6Spin = false; unsigned long diceD6Start = 0;
void rollDiceD6() { currentPage = 9; diceD6Spin = true; diceD6Start = millis(); diceD6Val = random(1, 7); lastUserInteraction = millis(); }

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
      if (tick != lastD6Tick) { lastD6Tick = tick; playNote(500 + val * 90, 16); }
    } else {
      diceD6Spin = false; lastD6Tick = -1; playHappySound();
    }
  }

  int cx = 61, cy = 35 + bounceY, r = 2;
  int x0 = cx - 14, y0 = cy - 12, sz = 28, dx = 7, dy = -6;
  display.drawLine(x0 + 2, y0, x0 + dx + 2, y0 + dy, C_WHITE);
  display.drawLine(x0 + sz - 2, y0, x0 + sz + dx - 2, y0 + dy, C_WHITE);
  display.drawLine(x0 + dx + 2, y0 + dy, x0 + sz + dx - 2, y0 + dy, C_WHITE);
  display.fillCircle(cx + 3, y0 + dy / 2, 1, C_WHITE);

  display.drawLine(x0 + sz, y0 + 2, x0 + sz + dx, y0 + dy + 2, C_WHITE);
  display.drawLine(x0 + sz, y0 + sz - 2, x0 + sz + dx, y0 + sz + dy - 2, C_WHITE);
  display.drawLine(x0 + sz + dx, y0 + dy + 2, x0 + sz + dx, y0 + sz + dy - 2, C_WHITE);
  display.fillCircle(x0 + sz + dx / 2, cy - 6, 1, C_WHITE);
  display.fillCircle(x0 + sz + dx / 2, cy + 2, 1, C_WHITE);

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
void flipCoin() { currentPage = 10; coinSpin = true; coinStart = millis(); coinVal = random(0, 2); lastUserInteraction = millis(); }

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
      if (tick != lastCoinTick) { lastCoinTick = tick; playNote(700 + val * 250, 16); }
    } else {
      coinSpin = false; lastCoinTick = -1; playHappySound();
    }
  }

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
// === КОНЕЦ БЛОКА 14 ===
// =========================================================================
// БЛОК 15: ПОЗИТИВНАЯ КАРТА ДНЯ (ЭКРАН 11) И ПРОСТЫЕ СКРИНСЕЙВЕРЫ
// =========================================================================
int dcState = 0; // 0: ожидание, 1: перемешивание, 2: карта открыта
int dcPickIdx = 0;
unsigned long dcAnimStart = 0;
int dcScrollX = 128, dcScrollW = 120, dcLastIdx = -1;
unsigned long dcLastTick = 0;

#define TOTAL_DAY_CARDS 18
const char* const dayCardsData[TOTAL_DAY_CARDS] PROGMEM = {
  "СОЛНЕЧНЫЙ ЛУЧ|День принесёт ясность, тепло и лёгкое решение важных задач!",
  "ВЕТЕР УДАЧИ|Смело берись за новое — сегодня обстоятельства на твоей стороне.",
  "ТИХАЯ ГАВАНЬ|Отличный день для спокойных дел, уюта и приятного отдыха.",
  "ВДОХНОВЕНИЕ|Тебя ждёт свежая идея, которая поможет взглянуть на всё по-новому!",
  "ДОБРАЯ ВСТРЕЧА|Сегодняшний разговор или сообщение подарят отличное настроение.",
  "ВЕРНЫЙ КУРС|Ты движешься в правильном направлении — просто продолжай шаг за шагом.",
  "МАЛЕНЬКОЕ ЧУДО|Обрати внимание на мелочи: сегодня в них скрыт приятный сюрприз!",
  "ЭНЕРГИЯ ДНЯ|Сил хватит на всё задуманное, главное — не забывать про паузы на чай.",
  "ГАРМОНИЯ|Всё сложится само собой, если не торопить события и доверять себе.",
  "ЗВЕЗДА УСПЕХА|Твои старания скоро дадут заметный и очень приятный результат!",
  "ЛЁГКИЙ ШАГ|Сложная задача окажется проще, чем казалось — стоит только начать.",
  "ТЕПЛО ДУШИ|Поделись улыбкой с близкими, и она вернётся к тебе вдвойне!",
  "СВЕЖИЙ ВЗГЛЯД|Хороший момент, чтобы навести порядок в мыслях и планах.",
  "ПРИЯТНЫЙ ПОВОД|Вечер порадует хорошими новостями или заслуженным отдыхом.",
  "СИЛА СПОКОЙСТВИЯ|Спокойная уверенность сегодня поможет блестяще справиться с любым делом.",
  "ОТКРЫТАЯ ДВЕРЬ|Перед тобой откроется удачная возможность — не упусти её!",
  "РАДОСТЬ МОМЕНТА|Сегодняшний день создан для того, чтобы порадовать себя чем-то вкусным.",
  "СВЕТЛЫЙ ГОРИЗОНТ|Впереди полоса удачи — смело строй планы на ближайшую неделю!"
};

void initDayCard() {
  dcState = 0;
  dcLastIdx = -1;
}

void triggerDayCardDraw() {
  static int lastDc = -1;
  dcState = 1;
  dcAnimStart = millis();
  dcLastIdx = -1;
  int r = random(0, TOTAL_DAY_CARDS);
  if (r == lastDc) r = (r + 1) % TOTAL_DAY_CARDS;
  dcPickIdx = r;
  lastDc = r;
}

void drawDayCardSymbol(int idx, int x, int y) {
  int cx = x + 11, cy = y + 14;
  int m = idx % 6;
  if (m == 0) {
    display.fillCircle(cx, cy, 4, C_WHITE);
    for (int a = 0; a < 8; a++) {
      float rad = a * (PI / 4.0f);
      display.drawLine(cx + (int)(cos(rad) * 6), cy + (int)(sin(rad) * 6), cx + (int)(cos(rad) * 8), cy + (int)(sin(rad) * 8), C_WHITE);
    }
  } else if (m == 1) {
    display.fillCircle(cx - 3, cy - 2, 3, C_WHITE);
    display.fillCircle(cx + 3, cy - 2, 3, C_WHITE);
    display.fillTriangle(cx - 6, cy - 1, cx + 6, cy - 1, cx, cy + 6, C_WHITE);
  } else if (m == 2) {
    display.fillTriangle(cx, cy - 8, cx - 3, cy, cx + 3, cy, C_WHITE);
    display.fillTriangle(cx, cy + 8, cx - 3, cy, cx + 3, cy, C_WHITE);
    display.fillTriangle(cx - 8, cy, cx, cy - 3, cx, cy + 3, C_WHITE);
    display.fillTriangle(cx + 8, cy, cx, cy - 3, cx, cy + 3, C_WHITE);
  } else if (m == 3) {
    display.fillCircle(cx - 1, cy, 6, C_WHITE);
    display.fillCircle(cx + 3, cy - 2, 5, C_BG);
  } else if (m == 4) {
    display.drawCircle(cx, cy, 7, C_WHITE);
    display.drawCircle(cx, cy, 3, C_WHITE);
    display.drawFastHLine(cx - 7, cy, 15, C_WHITE);
    display.drawFastVLine(cx, cy - 7, 15, C_WHITE);
  } else {
    display.drawRect(cx - 4, cy - 4, 9, 11, C_WHITE);
    display.fillTriangle(cx - 5, cy - 4, cx + 5, cy - 4, cx, cy - 9, C_WHITE);
    display.fillRect(cx - 1, cy + 2, 3, 5, C_BG);
  }
}

void drawDayCardPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 128, 11, C_WHITE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);

  if (dcState == 0) {
    u8g2_for_adafruit_gfx.setCursor(34, 9);
    u8g2_for_adafruit_gfx.print("КАРТА ДНЯ");

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    display.drawRoundRect(8, 16, 24, 30, 3, C_WHITE);
    for (int y = 19; y <= 42; y += 4)
      for (int x = 11; x <= 28; x += 4) display.drawPixel(x, y, C_WHITE);

    u8g2_for_adafruit_gfx.setCursor(38, 26); u8g2_for_adafruit_gfx.print("Совет на сегодня");
    u8g2_for_adafruit_gfx.setCursor(38, 39); u8g2_for_adafruit_gfx.print("Ждёт выбора...");
    display.drawFastHLine(2, 51, 124, C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(14, 62); u8g2_for_adafruit_gfx.print("1 тап: вытянуть");
  } else if (dcState == 1) {
    u8g2_for_adafruit_gfx.setCursor(22, 9);
    u8g2_for_adafruit_gfx.print("ВЫБИРАЮ КАРТУ...");
    unsigned long el = now - dcAnimStart;
    static int lastDcTick = -1;
    if (el < 950UL) {
      int tick = el / 100;
      int rx = 3 + abs((int)(sin(el / 65.0f) * 10.0f));
      display.drawRoundRect(64 - rx, 16, rx * 2, 30, 3, C_WHITE);
      if (rx > 7) drawDayCardSymbol(tick % 6, 53, 17);
      if (tick != lastDcTick) { lastDcTick = tick; playNote(540 + (tick % 5) * 90, 16); }
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(22, 62);
      u8g2_for_adafruit_gfx.print("Ищу добрый знак...");
    } else {
      lastDcTick = -1;
      dcState = 2;
      playSecretMelody();
    }
  } else {
    char rawBuf[150];
    strncpy_P(rawBuf, dayCardsData[dcPickIdx], sizeof(rawBuf) - 1);
    rawBuf[sizeof(rawBuf) - 1] = '\0';
    char* sep = strchr(rawBuf, '|');
    const char* titleStr = rawBuf;
    const char* descStr  = rawBuf;
    if (sep != nullptr) { *sep = '\0'; titleStr = rawBuf; descStr = sep + 1; }

    int tw = u8g2_for_adafruit_gfx.getUTF8Width(titleStr);
    u8g2_for_adafruit_gfx.setCursor(max(2, (128 - tw) / 2), 9);
    u8g2_for_adafruit_gfx.print(titleStr);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    if (dcLastIdx != dcPickIdx) {
      dcLastIdx = dcPickIdx;
      dcScrollX = 126;
      dcScrollW = u8g2_for_adafruit_gfx.getUTF8Width(descStr);
      if (dcScrollW < 40) dcScrollW = strlen(descStr) * 8;
    }

    display.drawRoundRect(32, 16, 94, 30, 4, C_WHITE);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(dcScrollX, 36);
    u8g2_for_adafruit_gfx.print(descStr);

    display.fillRect(0, 15, 32, 32, C_BG);
    display.drawRoundRect(4, 16, 24, 30, 3, C_WHITE);
    drawDayCardSymbol(dcPickIdx, 5, 17);
    display.fillRect(126, 15, 2, 32, C_BG);
    display.drawRoundRect(32, 16, 94, 30, 4, C_WHITE);

    if (now - dcLastTick > 36UL) {
      dcLastTick = now;
      dcScrollX -= 2;
      if (dcScrollX < 32 - dcScrollW - 10) dcScrollX = 126;
    }

    display.drawFastHLine(2, 51, 124, C_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setCursor(16, 62);
    u8g2_for_adafruit_gfx.print("1 тап: новая карта");
  }
}

// --- ПРОСТЫЕ МЕДИТАТИВНЫЕ СКРИНСЕЙВЕРЫ (СВОИ 3 СЦЕНЫ ДЛЯ КАЖДОЙ МОДЕЛИ) ---
bool saverRoundFinished = false;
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

int saverBag[4], saverBagPos = 99, lastShownSaver = -1, lastSaverCount = 0;
int getNextUniqueSaver(int totalSavers) {
  saverRoundFinished = false;
  saverSceneStartTime = millis();
  if (saverBagPos >= totalSavers || lastSaverCount != totalSavers) {
    lastSaverCount = totalSavers;
    for (int i = 0; i < totalSavers; i++) saverBag[i] = i;
    for (int i = totalSavers - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = saverBag[i]; saverBag[i] = saverBag[j]; saverBag[j] = tmp;
    }
    if (totalSavers > 1 && saverBag[0] == lastShownSaver) {
      int tmp = saverBag[0]; saverBag[0] = saverBag[totalSavers - 1]; saverBag[totalSavers - 1] = tmp;
    }
    saverBagPos = 0;
  }
  lastShownSaver = saverBag[saverBagPos++];
  return lastShownSaver;
}
// === КОНЕЦ БЛОКА 15 ===
// =========================================================================
// БЛОК 16: УНИКАЛЬНЫЕ МЕДИТАТИВНЫЕ СКРИНСЕЙВЕРЫ ДЛЯ 5 МОДЕЛЕЙ
// =========================================================================
void runModelSaverScene(int sceneIdx, unsigned long now) {
#if BOT_MODEL == 1
  // 1. KOTOBOT (КОТ): Рыбки, катящийся клубок, спящий кот на подоконнике
  if (sceneIdx == 0) {
    for (int i = 0; i < 6; i++) {
      int fx = 10 + i * 20 + (int)(sinf(now / 400.0f + i) * 3.0f);
      int fy = 14 + ((i * 11 + (int)(now / 95)) % 48);
      display.drawBitmap(fx, fy, bmp_tiny_fish, 8, 8, C_WHITE);
    }
  } else if (sceneIdx == 1) {
    int bx = 64 + (int)(sinf(now / 650.0f) * 44.0f);
    int by = 48 - abs((int)(sinf(now / 325.0f) * 10.0f));
    display.drawFastHLine(4, 58, 120, C_WHITE);
    display.drawLine(14, 58, bx, by + 6, C_WHITE);
    display.drawCircle(bx, by, 9, C_WHITE);
    display.drawLine(bx - 6, by - 4, bx + 6, by + 4, C_WHITE);
    display.drawLine(bx - 5, by + 5, bx + 5, by - 5, C_WHITE);
  } else {
    display.drawRect(14, 15, 42, 28, C_WHITE);
    display.drawFastVLine(35, 15, 28, C_WHITE);
    display.drawFastHLine(14, 29, 42, C_WHITE);
    for (int r = 0; r < 5; r++) {
      int rx = 18 + (r * 7) % 34;
      int ry = 18 + ((r * 6 + (int)(now / 110)) % 22);
      display.drawLine(rx, ry, rx - 1, ry + 3, C_WHITE);
    }
    display.drawFastHLine(10, 56, 108, C_WHITE);
    display.fillRoundRect(76, 44, 24, 11, 5, C_WHITE);
    display.fillCircle(74, 45, 7, C_BG);
    display.drawCircle(74, 45, 7, C_WHITE);
    display.fillTriangle(69, 40, 71, 34, 74, 39, C_WHITE);
    display.fillTriangle(75, 39, 78, 34, 80, 40, C_WHITE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(92, 38 - ((now / 450) % 5));
    u8g2_for_adafruit_gfx.print("zZ");
  }

#elif BOT_MODEL == 2
  // 2. FROGGYBOT (ЛЯГУШОНОК): Круги на воде, камыши и кувшинки, светлячки над прудом
  if (sceneIdx == 0) {
    for (int k = 0; k < 3; k++) {
      int phase = ((now / 70) + k * 14) % 42;
      int cx = 28 + k * 36, cy = 36 + (k % 2) * 8;
      if (phase < 32) {
        display.drawCircle(cx, cy, phase / 2 + 2, C_WHITE);
        if (phase > 12) display.drawCircle(cx, cy, phase / 2 - 4, C_WHITE);
      }
    }
  } else if (sceneIdx == 1) {
    int sway = (int)(sinf(now / 500.0f) * 3.0f);
    for (int i = 0; i < 4; i++) {
      int rx = 16 + i * 32;
      display.drawLine(rx, 62, rx + sway, 24 + (i % 2) * 6, C_WHITE);
      display.fillRoundRect(rx - 1 + sway, 24 + (i % 2) * 6, 3, 7, 1, C_WHITE);
    }
    display.drawFastHLine(6, 58, 116, C_WHITE);
    display.fillRoundRect(34, 55, 24, 4, 2, C_WHITE);
    display.fillRoundRect(78, 55, 20, 4, 2, C_WHITE);
  } else {
    display.drawFastHLine(4, 59, 120, C_WHITE);
    for (int i = 0; i < 7; i++) {
      int fx = 16 + i * 16 + (int)(sinf(now / 520.0f + i) * 7.0f);
      int fy = 26 + (i % 3) * 10 + (int)(cosf(now / 430.0f + i * 2) * 5.0f);
      if (((now / 300) + i) % 3 != 0) display.fillCircle(fx, fy, 1, C_WHITE);
      else display.drawPixel(fx, fy, C_WHITE);
    }
  }

#elif BOT_MODEL == 3
  // 3. AQUABOT (РЫБКА): Пузырьки воздуха, плывущие медузы, стайка рыбок
  if (sceneIdx == 0) {
    for (int i = 0; i < 9; i++) {
      int bx = 12 + i * 13 + (int)(sinf(now / 350.0f + i) * 3.0f);
      int by = 60 - ((i * 9 + (int)(now / 75)) % 48);
      int r = (i % 3) + 1;
      display.drawCircle(bx, by, r, C_WHITE);
    }
  } else if (sceneIdx == 1) {
    for (int j = 0; j < 2; j++) {
      int jx = 38 + j * 52 + (int)(sinf(now / 700.0f + j) * 6.0f);
      int jy = 36 + (int)(cosf(now / 450.0f + j * 2) * 8.0f);
      display.fillCircle(jx, jy, 10, C_WHITE);
      display.fillRect(jx - 11, jy, 22, 11, C_BG);
      display.drawFastHLine(jx - 10, jy, 20, C_WHITE);
      int leg = (int)(sinf(now / 240.0f + j) * 2.0f);
      for (int t = -6; t <= 6; t += 4) display.drawLine(jx + t, jy, jx + t + leg, jy + 11, C_WHITE);
    }
  } else {
    for (int f = 0; f < 4; f++) {
      int fx = ((int)(now / (32 + f * 5)) + f * 34) % 144 - 12;
      int fy = 20 + f * 10 + (int)(sinf(now / 300.0f + f) * 2.0f);
      display.fillCircle(fx, fy, 4, C_WHITE);
      display.fillTriangle(fx - 4, fy, fx - 9, fy - 4, fx - 9, fy + 4, C_WHITE);
      display.drawPixel(fx + 2, fy - 1, C_BG);
    }
  }

#elif BOT_MODEL == 4
  // 4. CHICKYBOT (ЦЫПЛЁНОК): Падающие пёрышки, плывущие облака и солнце, звёздное небо
  if (sceneIdx == 0) {
    for (int i = 0; i < 6; i++) {
      int px = 16 + i * 19 + (int)(sinf(now / 380.0f + i) * 6.0f);
      int py = 14 + ((i * 12 + (int)(now / 90)) % 48);
      display.drawLine(px - 3, py - 2, px + 3, py + 2, C_WHITE);
      display.drawLine(px - 1, py - 3, px + 2, py, C_WHITE);
    }
  } else if (sceneIdx == 1) {
    display.fillCircle(104, 22, 6, C_WHITE);
    for (int c = 0; c < 2; c++) {
      int cx = ((int)(now / (65 + c * 20)) + c * 68) % 150 - 20;
      int cy = 28 + c * 15;
      display.fillCircle(cx, cy, 6, C_WHITE);
      display.fillCircle(cx + 7, cy - 2, 7, C_WHITE);
      display.fillCircle(cx + 14, cy, 6, C_WHITE);
      display.fillRect(cx - 6, cy + 2, 26, 6, C_BG);
    }
  } else {
    display.fillCircle(24, 24, 7, C_WHITE);
    display.fillCircle(28, 22, 6, C_BG);
    for (int s = 0; s < 10; s++) {
      int sx = 14 + s * 11, sy = 16 + ((s * 19) % 42);
      if (((now / 350) + s) % 3 != 0) display.drawPixel(sx, sy, C_WHITE);
    }
  }

#else
  // 5. ROBOBOT (МИНИ-РОБОТ): Цифровой дождь, пульс/осциллограф, вращающийся 3D-кристалл
  if (sceneIdx == 0) {
    for (int col = 0; col < 16; col++) {
      int x = 4 + col * 8;
      int headY = 14 + ((col * 17 + (int)(now / 65)) % 48);
      for (int k = 0; k < 4; k++) {
        int y = headY - k * 4;
        if (y >= 13 && y <= 62) display.fillRect(x, y, 2, 2, C_WHITE);
      }
    }
  } else if (sceneIdx == 1) {
    display.drawFastHLine(4, 38, 120, C_WHITE);
    int phase = (now / 28) % 120;
    for (int x = 4; x < 124; x += 2) {
      int d = abs((x - 4) - phase);
      int y = 38;
      if (d < 4) y = 20;
      else if (d < 8) y = 52;
      else if (d < 14) y = 31;
      display.drawPixel(x, y, C_WHITE);
      display.drawPixel(x, y + 1, C_WHITE);
    }
  } else {
    float a = now / 650.0f;
    int topY = 16, midY = 38, botY = 60;
    int vx[4], vy[4];
    for (int i = 0; i < 4; i++) {
      float ang = a + i * (PI / 2.0f);
      vx[i] = 64 + (int)(cosf(ang) * 24.0f);
      vy[i] = midY + (int)(sinf(ang) * 7.0f);
    }
    for (int i = 0; i < 4; i++) {
      int nxt = (i + 1) % 4;
      display.drawLine(64, topY, vx[i], vy[i], C_WHITE);
      display.drawLine(64, botY, vx[i], vy[i], C_WHITE);
      display.drawLine(vx[i], vy[i], vx[nxt], vy[nxt], C_WHITE);
    }
  }
#endif

  if (now - saverSceneStartTime > 24000UL) saverRoundFinished = true;
}

void drawScreensaverMode() {
  unsigned long now = millis();
  int holidayCode = getHolidayScreenCode();
  int totalSavers = (holidayCode > 0) ? 4 : 3;

  if (screensaverType >= totalSavers || screensaverType < 0 || saverRoundFinished || (now - saverSceneStartTime > 30000UL)) {
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(totalSavers);
  }

  if (screensaverType < 3) {
    runModelSaverScene(screensaverType, now);
  } else {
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
    else if (holidayCode == 7) hTxt = "С ДР, " BOT_NAME_STR "!";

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
// === КОНЕЦ БЛОКА 16 ===


// =========================================================================
// БЛОК 17А: ВЕБ-ПУЛЬТ В PROGMEM (WEB_HEAD + WEB_TAIL)
// =========================================================================
#if BOT_MODEL == 1
  #define TAMA_B1 "Покормить рыбкой"
  #define TAMA_B2 "Игра с клубком"
  #define TAMA_B3 "Сон / Бодрость"
#elif BOT_MODEL == 2
  #define TAMA_B1 "Поймать мошку"
  #define TAMA_B2 "Тёплый дождик"
  #define TAMA_B3 "Сон на кувшинке"
#elif BOT_MODEL == 3
  #define TAMA_B1 "Дать корм"
  #define TAMA_B2 "Пузырьки воздуха"
  #define TAMA_B3 "Отдых в ракушке"
#elif BOT_MODEL == 4
  #define TAMA_B1 "Дать зёрнышки"
  #define TAMA_B2 "Погреть лампой"
  #define TAMA_B3 "Сон в гнезде"
#else
  #define TAMA_B1 "Зарядить"
  #define TAMA_B2 "Охладить кулером"
  #define TAMA_B3 "Режим сна"
#endif

const char WEB_HEAD[] PROGMEM = R"rawliteral(<!DOCTYPE html><html lang='ru'><head>
<meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>)rawliteral" BOT_NAME_STR R"rawliteral(</title><style>
*{box-sizing:border-box}body{font-family:sans-serif;background:#0f172a;color:#f8fafc;margin:0 auto;padding:10px;max-width:460px}
h2{text-align:center;color:#38bdf8;margin:4px 0 10px;font-size:20px}
.tabs{display:grid;grid-template-columns:1fr 1fr 1fr;gap:5px;margin-bottom:10px}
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
.st{margin-top:6px;font-size:12.5px;color:#38bdf8}
.pbar{width:100%;height:10px;background:#0f172a;border:1px solid #334155;border-radius:6px;overflow:hidden;margin-top:7px;display:none}
.pfill{height:100%;width:0%;background:#10b981;transition:width .15s}
</style></head><body><h2>)rawliteral" BOT_NAME_STR R"rawliteral(</h2>
<div class='tabs'>
<button id='t0' class='tab act' onclick='sw(0)'>Пульт</button>
<button id='t1' class='tab' onclick='sw(1)'>Характер</button>
<button id='t2' class='tab' onclick='sw(2)'>Настройки</button>
</div>
<div id='p0' class='pane act'>
<div class='card'><div class='title'>Тамагочи — )rawliteral" BOT_NAME_STR R"rawliteral( (Экран 6)</div><div class='grid3'>
<button class='accent' onclick="cmd('t_food=1')">)rawliteral" TAMA_B1 R"rawliteral(</button>
<button class='tama' onclick="cmd('t_play=1')">)rawliteral" TAMA_B2 R"rawliteral(</button>
<button class='tama' onclick="cmd('t_sleep=1')">)rawliteral" TAMA_B3 R"rawliteral(</button>
</div></div>
<div class='card'><div class='title'>Быстрое управление</div><div class='grid'>
<button class='accent' onclick="cmd('mood=1')">Сменить глаза</button>
<button class='accent' onclick="cmd('sound=1')">Мелодия (8)</button>
<button class='accent' onclick="cmd('bright=1')">Яркость OLED</button>
<button id='muteBtn' class='tama' onclick='tMute()'>Звук: ВКЛ</button>
<button id='touchBtn' class='tama' style='grid-column:span 2' onclick='tTouch()'>Тач-кнопка: ВКЛ</button>
</div></div>
<div class='card'><div class='title'>Все 13 экранов и заставки</div><div class='grid3'>
<button onclick="cmd('page=0')">0. Глаза</button>
<button class='purp' onclick="cmd('page=1')">1. Существо</button>
<button class='accent' onclick="cmd('page=2')">2. Часы</button>
<button class='accent' onclick="cmd('page=3')">3. Погода (3)</button>
<button class='accent' onclick="cmd('page=4')">4. Луна</button>
<button class='accent' onclick="cmd('page=5')">5. Солнце</button>
<button class='tama' onclick="cmd('page=6')">6. Тамагочи</button>
<button class='accent' onclick="cmd('page=7')">7. Валюты</button>
<button class='accent' onclick="cmd('rps=1')">8. К-Н-Б</button>
<button class='accent' onclick="cmd('d6=1')">9. Кубик D6</button>
<button class='accent' onclick="cmd('coin=1')">10. Монетка</button>
<button class='accent' onclick="cmd('daycard=1')">11. Карта дня</button>
<button class='tama' onclick="cmd('page=12')">12. Система</button>
<button class='tama' style='grid-column:span 2' onclick="cmd('saver=1')">Умная заставка (3 сцены)</button>
</div></div></div>)rawliteral";
// === КОНЕЦ БЛОКА 17А ===
// =========================================================================
// БЛОК 17Б: ВЕБ-ПУЛЬТ (WEB_TAIL — ХАРАКТЕР И НАСТРОЙКИ)
// =========================================================================
const char WEB_TAIL[] PROGMEM = R"rawliteral(<div id='p1' class='pane'>
<div class='card'><div class='title'>Характер глаз (5 режимов, Экран 0)</div><div class='grid'>
<button class='tama' onclick="cmd('char=0')">Дружелюбный</button>
<button class='tama' onclick="cmd('char=1')">Весельчак</button>
<button class='tama' onclick="cmd('char=2')">Ворчун</button>
<button class='tama' onclick="cmd('char=3')">Соня</button>
<button class='accent' style='grid-column:span 2' onclick="cmd('char=4')">Киборг</button>
</div></div>
<div class='card'><div class='title'>Реакции Живого существа (Экран 1)</div><div class='grid3'>
<button class='purp' onclick="cmd('kawaii=1')">Любовь</button>
<button class='purp' onclick="cmd('kawaii=2')">Интерес (?)</button>
<button class='purp' onclick="cmd('kawaii=3')">Обида</button>
</div></div></div>
<div id='p2' class='pane'>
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
function sw(n){for(let i=0;i<3;i++){$('t'+i).className='tab'+(i===n?' act':'');$('p'+i).className='pane'+(i===n?' act':'');}}
function cmd(q){if(otaBusy)return;fetch('/cmd?'+q+'&t='+Date.now(),{cache:'no-store'}).catch(()=>{});}
function applyBtns(m,l){let mb=$('muteBtn'),tb=$('touchBtn');mb.innerText=m?'Звук: ВЫКЛ':'Звук: ВКЛ';mb.className=m?'mute':'tama';tb.innerText=l?'Тач-кнопка: ВЫКЛ (Блок)':'Тач-кнопка: ВКЛ';tb.className=l?'mute':'tama';}
async function tMute(){let r=await(await fetch('/cmd?mute=1&t='+Date.now(),{cache:'no-store'})).text();applyBtns(r==='MUTED',$('touchBtn').className==='mute');}
async function tTouch(){let r=await(await fetch('/cmd?touch=1&t='+Date.now(),{cache:'no-store'})).text();applyBtns($('muteBtn').className==='mute',r==='LOCKED');}
async function syncSt(){if(otaBusy)return;try{let d=await(await fetch('/status?t='+Date.now(),{cache:'no-store'})).json();if(typeof d.muted==='boolean')applyBtns(d.muted,d.locked);}catch(e){}}
function pickPre(){let v=$('cPre').value;if(!v)return;let p=v.split('|');$('cityIn').value=p[0];$('tzIn').value=p[1];}
async function saveCity(){let c=$('cityIn').value.trim(),z=$('tzIn').value.trim();if(!c)return;$('citySt').innerText='Обновляю...';let r=await fetch('/savecity?city='+encodeURIComponent(c)+'&tz='+encodeURIComponent(z),{cache:'no-store'});$('citySt').innerText=await r.text();}
async function scanWifi(){$('wSt').innerText='Сканирую...';try{let r=await(await fetch('/scanwifi?t='+Date.now(),{cache:'no-store'})).json();let s=$('wList');s.innerHTML='<option value="">-- Сети ('+r.length+') --</option>';r.forEach(n=>{let o=document.createElement('option');o.value=n.s;o.text=n.s+' ('+n.r+' dBm)';s.appendChild(o);});s.style.display='block';$('wSt').innerText='Найдено: '+r.length;}catch(e){$('wSt').innerText='Ошибка поиска';}}
function pickW(){let v=$('wList').value;if(v)$('wSsid').value=v;}
async function saveWifi(){let s=$('wSsid').value.trim(),p=$('wPass').value;if(!s)return;$('wSt').innerText='Перезагрузка...';try{await fetch('/savewifi?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(p),{cache:'no-store'});}catch(e){}}
function resetWifi(){if(confirm('Сбросить Wi-Fi?'))fetch('/cmd?resetwifi=1',{cache:'no-store'});}
function uploadBin(){let f=$('otaFile').files[0];if(!f){$('otaSt').innerText='Сначала выберите .bin файл!';return;}if(!f.name.toLowerCase().endsWith('.bin')){$('otaSt').innerText='Ошибка: нужен файл с расширением .bin';return;}otaBusy=true;$('otaBtn').disabled=true;$('otaBar').style.display='block';$('otaFill').style.width='0%';$('otaSt').innerText='Подготовка к прошивке...';let fd=new FormData();fd.append('update',f,f.name);let xhr=new XMLHttpRequest();xhr.upload.onprogress=e=>{if(e.lengthComputable){let pct=Math.round((e.loaded*100)/e.total);$('otaFill').style.width=pct+'%';$('otaSt').innerText='Загрузка: '+pct+'% ('+Math.round(e.loaded/1024)+' КБ)';}};xhr.onload=()=>{otaBusy=false;$('otaBtn').disabled=false;if(xhr.status===200){$('otaFill').style.width='100%';$('otaSt').innerText=xhr.responseText||'Готово! Перезагрузка...';}else{$('otaSt').innerText='Ошибка: '+(xhr.responseText||xhr.status);}};xhr.onerror=()=>{otaBusy=false;$('otaBtn').disabled=false;$('otaSt').innerText='Файл передан, робот перезагружается...';};xhr.open('POST','/update?sz='+f.size,true);xhr.send(fd);}
window.onload=syncSt;
setInterval(syncSt,3500);
</script></body></html>)rawliteral";

void handleAppPage() {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Connection", "close");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");
  server.sendContent_P(WEB_HEAD);
  server.sendContent_P(WEB_TAIL);
  server.sendContent("");
}
// === КОНЕЦ БЛОКА 17Б ===
// =========================================================================
// БЛОК 18: ОБРАБОТЧИКИ ВЕБ-ПУЛЬТА И ПРОШИВКА OTA С ТЕЛЕФОНА
// =========================================================================
bool pendingWeatherUpdate = false;
bool touchLocked = false;

String jsonEscapeStr(const String& s) {
  String out = "";
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"') out += "\\\"";
    else if (c == '\\') out += "\\\\";
    else if (c == '\n' || c == '\r') out += ' ';
    else out += c;
  }
  return out;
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
      if (currentPage == 1 && p == 1) {
        setNextEmotion(11, true, 1200UL);
      } else if (currentPage == 2 && p == 2) clockSubPage = (clockSubPage + 1) % 2;
      else if (currentPage == 3 && p == 3) weatherSubPage = (weatherSubPage + 1) % 3;
      else if (currentPage == 5 && p == 5) sunSubPage = (sunSubPage + 1) % 2;
      else if (currentPage == 7 && p == 7) pendingRatesUpdate = true;
      else if (currentPage == 11 && p == 11) triggerDayCardDraw();
      else {
        currentPage = p; clockSubPage = 0; weatherSubPage = 0; sunSubPage = 0;
        if (currentPage == 1) setNextEmotion(0, false, 900UL);
        else if (currentPage == 11) initDayCard();
      }
      if (p != 1 && p != 11) playTapSound();
    }
  }
  if (server.hasArg("kawaii")) {
    int kAct = server.arg("kawaii").toInt();
    currentPage = 1;
    if (kAct == 1)      setNextEmotion(11, true, 1200UL); // Любовь
    else if (kAct == 2) setNextEmotion(12, true, 1200UL); // Интерес-вопрос (?)
    else if (kAct == 3) setNextEmotion(21, true, 1200UL); // Обида (надутые щёки)
    else                setNextEmotion(0, true, 1200UL);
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
    charBannerUntil = now + 2400UL;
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

  if (server.hasArg("t_food"))  { currentPage = 6; feedTamagotchiCat(); }
  if (server.hasArg("t_play"))  { currentPage = 6; playTamagotchiCat(); }
  if (server.hasArg("t_sleep")) { currentPage = 6; toggleSleepTamagotchiCat(); }

  if (server.hasArg("rps"))     { startRpsGame(); currentPage = 8; }
  if (server.hasArg("d6"))      { rollDiceD6(); currentPage = 9; }
  if (server.hasArg("coin"))    { flipCoin(); currentPage = 10; }
  if (server.hasArg("daycard")) { currentPage = 11; triggerDayCardDraw(); }
  if (server.hasArg("saver")) {
    autoScreensaverActive = true;
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(getHolidayScreenCode() > 0 ? 4 : 3);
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
  String out = "{\"muted\":" + String(soundMuted ? "true" : "false") +
               ",\"locked\":" + String(touchLocked ? "true" : "false") + "}";
  server.send(200, "application/json", out);
}

void handleSaveCity() {
  server.sendHeader("Connection", "close");
  String newCity = server.hasArg("city") ? server.arg("city") : "";
  String newTz = server.hasArg("tz") ? server.arg("tz") : "";
  newCity.trim(); newTz.trim();
  if (newCity.length() > 0) {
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
  String out = "[";
  bool first = true;
  for (int i = 0; i < n && i < 20; i++) {
    String s = WiFi.SSID(i);
    if (s.length() > 0) {
      if (!first) out += ",";
      out += "{\"s\":\"" + jsonEscapeStr(s) + "\",\"r\":" + String(WiFi.RSSI(i)) + "}";
      first = false;
    }
  }
  out += "]";
  WiFi.scanDelete();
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
// === КОНЕЦ БЛОКА 18 ===
// =========================================================================
// БЛОК 19: ДЕЙСТВИЯ ТАЧ-КНОПКИ (ЛОГИКА КОТ-БАТОН), ПАСХАЛКИ И SETUP()
// =========================================================================
unsigned long superCatUntil = 0;
unsigned long purrHeartsUntil = 0;
int petStreakCount = 0;
unsigned long lastPetTapTime = 0;

int touchIdleLevel = LOW;
bool showingWebAddress = false;
unsigned long webAddressShownTime = 0;

void initPageOnEnter(int page, unsigned long now) {
  clockSubPage = 0;
  weatherSubPage = 0;
  sunSubPage = 0;
  if (page == 0) {
    currentMood = getNextCharacterMood();
    lastRandomMood = now;
  } else if (page == 1) {
    setNextEmotion(0, false, 900UL);
  } else if (page == 8) {
    rpsSpinning = false;
  } else if (page == 9) {
    diceD6Spin = false;
  } else if (page == 10) {
    coinSpin = false;
  } else if (page == 11) {
    initDayCard();
  }
}

void wakeFromScreensaver(unsigned long now) {
  autoScreensaverActive = false;
  currentPage = 0;
  initPageOnEnter(0, now);
  lastUserInteraction = now;
  playHappySound();
}

void handleSingleTapAction() {
  if (showingWebAddress) {
    showingWebAddress = false;
    playTapSound();
    return;
  }
  if (currentPage == 0) {
    currentMood = getNextCharacterMood();
    affectionLevel = min(100, affectionLevel + 1);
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
    // 1 тап на живом существе -> Любовь и нежность
    setNextEmotion(11, true, 1200UL);
    if (millis() - lastPetTapTime < 4500UL) petStreakCount++;
    else petStreakCount = 1;
    lastPetTapTime = millis();
    if (petStreakCount >= 3) {
      petStreakCount = 0;
      purrHeartsUntil = millis() + 2800UL;
      playPurrSound();
    }
  } else if (currentPage == 2)  { clockSubPage = (clockSubPage + 1) % 2; playTapSound(); }
  else if (currentPage == 3)    { weatherSubPage = (weatherSubPage + 1) % 3; playTapSound(); }
  else if (currentPage == 5)    { sunSubPage = (sunSubPage + 1) % 2; playTapSound(); }
  else if (currentPage == 6)    feedTamagotchiCat();
  else if (currentPage == 7)    { pendingRatesUpdate = true; playTapSound(); }
  else if (currentPage == 8)    { startRpsGame(); currentPage = 8; }
  else if (currentPage == 9)    { rollDiceD6(); currentPage = 9; }
  else if (currentPage == 10)   { flipCoin(); currentPage = 10; }
  else if (currentPage == 11) {
    if (dcState == 0 || dcState == 2) triggerDayCardDraw();
  } else playTapSound();
}

void handleDoubleTapAction() {
  if (currentPage == 1) {
    // 2 тапа на живом существе -> Интерес и вопрос (?)
    setNextEmotion(12, true, 1200UL);
  } else if (currentPage == 3) {
    pendingWeatherUpdate = true;
    playTapSound();
  } else if (currentPage == 6) {
    playTamagotchiCat();
  } else {
    setOledContrast(!highBrightness);
    playTapSound();
  }
}

void handleTripleTapAction() {
  if (currentPage == 1) {
    // 3 тапа на живом существе -> Обида (надутые щёки)
    setNextEmotion(21, true, 1200UL);
  } else if (currentPage == 6) {
    toggleSleepTamagotchiCat();
  } else {
    currentPage = (currentPage - 1 + TOTAL_PAGES) % TOTAL_PAGES;
    initPageOnEnter(currentPage, millis());
    playTapSound();
  }
}

void processTouchSensor() {
  if (touchLocked) { tapCounter = 0; return; }

  unsigned long now = millis();
  static bool idleLevelKnown = false;
  static unsigned long lastDebounceTime = 0;
  static bool prevStableState = false;
  static bool isSuperLongHandled = false;

  int rawRead = digitalRead(TOUCH_PIN);
  if (!idleLevelKnown) { touchIdleLevel = rawRead; idleLevelKnown = true; }

  bool rawPressed = (rawRead != touchIdleLevel);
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
    if (!sqIsLongMelody && !isSilentNightTime()) {
      playNote(1150, 22);
    }
  }

  // Удержание 4.0 сек -> показать IP-адрес веб-пульта
  if (pinState && !isSuperLongHandled && (now - pressStartTime >= 4000UL)) {
    isSuperLongHandled = true;
    isLongPressHandled = true;
    tapCounter = 0;
    lastUserInteraction = now;
    autoScreensaverActive = false;
    if (!isOfflineMode && WiFi.status() == WL_CONNECTED) {
      showingWebAddress = true;
      webAddressShownTime = now;
      showWebAppAddressScreen();
    } else {
      playTapSound();
    }
  }

  // Срабатывание удержания (0.8 сек) СТРОГО при отпускании пальца (как в Кот-Батон)
  if (!pinState && prevStableState) {
    unsigned long holdDuration = now - pressStartTime;

    if (!isSuperLongHandled && holdDuration >= LONG_PRESS_TIME) {
      tapCounter = 0;
      lastUserInteraction = now;

      if (showingWebAddress) {
        showingWebAddress = false;
        playTapSound();
      } else if (autoScreensaverActive) {
        wakeFromScreensaver(now);
      } else {
        currentPage = (currentPage + 1) % TOTAL_PAGES;
        initPageOnEnter(currentPage, now);
        if (currentPage == 1) playKawaiiVoiceGroup(targetFace.voiceGrp);
        else playTapSound();
      }
    } else if (!isSuperLongHandled && holdDuration >= 45UL) {
      tapCounter++;
      lastTapTime = now;
      lastUserInteraction = now;
    }
  }

  if (tapCounter > 0 && !pinState && (now - lastTapTime > DOUBLE_TAP_DELAY)) {
    int count = tapCounter;
    tapCounter = 0;

    if (autoScreensaverActive) {
      wakeFromScreensaver(now);
      prevStableState = pinState;
      return;
    }

    if (count >= 5 && currentPage == 0) {
      superCatUntil = millis() + 10000UL;
      currentMood = MOOD_STAR_EYES;
      playImperialMarch();
    } else if (count == 1) {
      handleSingleTapAction();
    } else if (count == 2) {
      handleDoubleTapAction();
    } else {
      handleTripleTapAction();
    }
    lastUserInteraction = millis();
  }
  prevStableState = pinState;
}

void setup() {
  Serial.begin(115200);
  randomSeed(esp_random() ^ micros() ^ analogRead(0));

  pinMode(TOUCH_PIN, INPUT);
  delay(50);
  touchIdleLevel = digitalRead(TOUCH_PIN);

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
  resetAllMoodsBag();
  currentMood = getNextCharacterMood();
  setOledContrast(true);

  if (smartConnectWiFi(false)) {
    configTime(0, 0, ntpServer1, ntpServer2, ntpServer3);
    setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
    tzset();
    MDNS.begin(BOT_HOST_STR);
    setupWebServerRoutes();
    showWebAppAddressScreen();
    getWeatherAndForecast();
  }

  lastUserInteraction = millis();
  lastRandomMood = millis();
}
// === КОНЕЦ БЛОКА 19 ===


// =========================================================================
// БЛОК 20: ГЛАВНЫЙ ЦИКЛ LOOP() (КОНЕЦ ЕДИНОЙ ПРОШИВКИ ДЛЯ 5 МОДЕЛЕЙ)
// =========================================================================
void loop() {
  unsigned long now = millis();

  static unsigned long lastWifiRetry = 0;
  static unsigned long wifiLostSince = 0;

  if (!inConfigMode && !wifiSsid.isEmpty()) {
    if (WiFi.status() == WL_CONNECTED) {
      wifiLostSince = 0;
      if (isOfflineMode) {
        isOfflineMode = false;
        WiFi.setTxPower(WIFI_POWER_8_5dBm);
        configTime(0, 0, ntpServer1, ntpServer2, ntpServer3);
        setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
        tzset();
        MDNS.end();
        MDNS.begin(BOT_HOST_STR);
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
          WiFi.setTxPower(WIFI_POWER_8_5dBm);
        }
      }
    }
  }

  if (inConfigMode || (!isOfflineMode && WiFi.status() == WL_CONNECTED)) {
    server.handleClient();
  }
  if (inConfigMode) {
    static unsigned long lastPortalDraw = 0;
    static int lastClientCount = -1;
    static unsigned long cfgTouchSince = 0;

    unsigned long elapsed = millis() - configPortalStartTime;
    int clients = WiFi.softAPgetStationNum();
    int secLeft = (elapsed < CONFIG_PORTAL_TIMEOUT_MS) ? ((CONFIG_PORTAL_TIMEOUT_MS - elapsed) / 1000) : 0;

    if (now - lastPortalDraw >= 150UL || clients != lastClientCount) {
      lastPortalDraw = now;
      lastClientCount = clients;
      drawConfigPortalScreen(secLeft);
    }

    bool cfgTouched = false;
    if (digitalRead(TOUCH_PIN) != touchIdleLevel) {
      if (cfgTouchSince == 0) cfgTouchSince = millis();
      else if (millis() - cfgTouchSince >= 80UL) cfgTouched = true;
    } else {
      cfgTouchSince = 0;
    }

    if ((clients == 0 && elapsed >= CONFIG_PORTAL_TIMEOUT_MS) || cfgTouched) {
      cfgTouchSince = 0;
      inConfigMode = false;
      isOfflineMode = true;
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_STA);
      WiFi.setTxPower(WIFI_POWER_8_5dBm);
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

  if (showingWebAddress) {
    if (millis() - webAddressShownTime > 4500UL) {
      showingWebAddress = false;
    } else {
      delay(15);
      return;
    }
  }

  // Автоматическое приглушение экрана ночью (21:30 - 06:30)
  static int lastNightState = -1;
  int currentNightState = isSilentNightTime() ? 1 : 0;
  if (currentNightState != lastNightState) {
    lastNightState = currentNightState;
    setOledContrast(currentNightState == 0);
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

  // Ежечасный бой в ровное время (XX:00), днём при включённом звуке
  struct tm tNow;
  if (getFastLocalTime(&tNow)) {
    if (tNow.tm_min == 0 && tNow.tm_sec < 3 && tNow.tm_hour != lastChimeHour) {
      lastChimeHour = tNow.tm_hour;
      playRandomMelody();
    }
  }

  now = millis();
  unsigned long idleElapsed = (now >= lastUserInteraction) ? (now - lastUserInteraction) : 0;

  // Автовозврат на Экран 0 через 35 сек (кроме Экрана 1 с морфингом и Экрана 11 Карты дня)
  if (!autoScreensaverActive && currentPage != 1 && currentPage != 11) {
    if (idleElapsed > 35000UL) {
      if (currentPage != 0 || clockSubPage != 0 || weatherSubPage != 0 || sunSubPage != 0) {
        currentPage = 0; clockSubPage = 0; weatherSubPage = 0; sunSubPage = 0;
      }
    }
  }

  // На Экране 0: смена глаз каждые 9 сек (без повторов по всем 30 мордочкам всех 5 характеров)
  if (!autoScreensaverActive && currentPage == 0 && (now - lastRandomMood > AUTO_EYE_SHUFFLE_MS)) {
    lastRandomMood = now;
    if (fullMoodCycleDone && idleElapsed > 265000UL) {
      autoScreensaverActive = true;
      lastScreensaverSwitch = now;
      screensaverType = getNextUniqueSaver(getHolidayScreenCode() > 0 ? 4 : 3);
    } else {
      currentMood = getNextCharacterMood();
    }
  }

  // Переход в скринсейверы: с Экрана 0 после полного круга 30 глаз (~275с), с Карты дня через 180с, с остальных через 90с
  unsigned long saverThreshold = (currentPage == 0) ? 275000UL
                               : (currentPage == 11 ? 180000UL : SCREENSAVER_IDLE_MS);

  if (!autoScreensaverActive && currentPage != 1 && idleElapsed > saverThreshold) {
    autoScreensaverActive = true;
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(getHolidayScreenCode() > 0 ? 4 : 3);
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
        else drawForecastPage();
        break;
      case 4:  drawMoonPhasePage(); break;
      case 5:  drawSunInfoPage(); break;
      case 6:  drawTamagotchiCatPage(); break;
      case 7:  drawCurrencyPage(); break;
      case 8:  drawRpsPage(); break;
      case 9:  drawDiceD6Page(); break;
      case 10: drawCoinPage(); break;
      case 11: drawDayCardPage(); break;
      case 12: drawSystemMonitorPage(); break;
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

  pushFrame();
  delay(16);
}
// === КОНЕЦ БЛОКА 20 (ПРОШИВКА ПОЛНОСТЬЮ СОБРАНА) ===
