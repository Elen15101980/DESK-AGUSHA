// =========================================================================
// ПРОШИВКА KOT-BATON V8.1 — БЛОК 1 ИЗ 25: РАСПИНОВКА, БИБЛИОТЕКИ И ПРОТОТИПЫ
// =========================================================================
// ПЛАТА: ESP32-WROOM-32 (30 pin, 4MB Flash, без PSRAM) + Arduino IDE 1.8.19
// СХЕМА РАЗДЕЛОВ (Partition Scheme): Huge APP (3MB No OTA / 1MB SPIFFS)
//
// --- АППАРАТНАЯ РАСПИНОВКА ---
// 1. ДИСПЛЕЙ TFT SPI ST7735 1.8" (128x160, альбомный режим 160x128):
//    SCL = GPIO 18 | SDA = GPIO 23 | RES = GPIO 4 | DC = GPIO 2
//    CS  = GPIO 5  | BLK = GPIO 15 | VCC = 3.3V   | GND = GND
//
// 2. УСИЛИТЕЛЬ I2S MAX98357A + ДИНАМИК 8 Ом (Порт I2S_NUM_0):
//    LRC = GPIO 25 | BCLK = GPIO 26 | DIN = GPIO 27 | VIN = 3.3V-5V | GND = GND
//
// 3. СЕНСОРНАЯ КНОПКА TTP223:
//    I/O = GPIO 32 | VCC = 3.3V | GND = GND
//    (Удержание > 0.8 сек — смена экрана; 4 тапа — радио; 5 тапов — яркость)
//
// 4. МИКРОФОН I2S INMP441 (Порт I2S_NUM_1 — опционально, с авто-детектом):
//    WS  = GPIO 33 | SCK = GPIO 14 | SD  = GPIO 35
//    VDD = 3.3V    | GND = GND     | L/R = GND (строго на GND для левого канала!)
//    * Защита от багов: при старте плата проверяет наличие INMP441. Если он
//      не подключён, порт I2S_NUM_1 отключается и не тратит RAM/CPU.
//
// --- АРХИТЕКТУРА ГОЛОСА И ЗВУКА (С УЧЁТОМ 520 КБ RAM ESP32-WROOM-32) ---
// • Вариант А (Офлайн-детектор хлопков и ритма голоса, 0 КБ лишней RAM):
//   Работает всегда при подключённом INMP441 без интернета. Мгновенно ловит
//   пики громкости: 1 хлопок — эмоция/реакция, 2 хлопка — радио/экран.
// • Вариант Б (Облачное распознавание речи STT по Wi-Fi, ~24 КБ буфер 8 кГц):
//   Запись 2.5 сек речи (8-bit/16-bit PCM 8kHz в компактный буфер) и отправка
//   на сервер распознавания с выполнением русских команд («погода», «радио»,
//   «анекдот», «полей кактус», «смени характер», «оракул» и др.).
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
#include <Adafruit_ST7735.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "Audio.h"
#include "driver/i2s.h"
#include "time.h"
#include <math.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>

#define SCREEN_WIDTH  160
#define SCREEN_HEIGHT 128

#define TFT_SCLK   18
#define TFT_MOSI   23
#define TFT_DC     2
#define TFT_RST    4
#define TFT_CS     5
#define TFT_BLK    15

#define I2S_LRC    25
#define I2S_BCLK   26
#define I2S_DOUT   27
#define TOUCH_PIN  32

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

Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16 display(SCREEN_WIDTH, SCREEN_HEIGHT);
U8G2_FOR_ADAFRUIT_GFX u8g2_for_adafruit_gfx;
WebServer server(80);
Audio audio;
SemaphoreHandle_t radioMutex = NULL;

void pushFrame() {
  tft.drawRGBBitmap(0, 0, display.getBuffer(), SCREEN_WIDTH, SCREEN_HEIGHT);
}

String aiThought = "Заряд 100%, усы на месте, мурчание в норме!";
String lastAiError = "";
unsigned long lastAiCallTime = 0;
bool isOfflineMode = false;
extern String tzString;

volatile bool isRadioPlaying = false;
int currentStationIdx = 0;
int radioVolume = 14;
String radioSongTitle = "1 тап — старт эфира";
const int TOTAL_STATIONS = 6;
const char* radioNames[TOTAL_STATIONS] = {
  "Европа Плюс", "Ретро FM", "Lofi Chill",
  "Юмор FM", "Детское Радио", "Наше Радио"
};

struct Eye;
void drawUltraProEye(Eye& e, bool isLeft);
void startRpsGame();
void drawAiThoughtPage();
void rollDiceD6();
void flipCoin();
void rollDicePoly(bool toggleType);
void showWebAppAddressScreen();
void setupWebRoutes();
void drawCurrencyPage();
void drawBiorhythmsPage();
void drawOraclePage();
void castOracleReading();

void handleSingleTapAction();
void handleDoubleTapAction();
void handleTripleTapAction();
void startUniqueCharacterCycle(int forcedChar);
void triggerNextUniqueMoodAndChar();
int getNextUniqueSaver(int totalSavers);
bool smartConnectWiFi(bool silentBackground);
void toggleRadioPlayback();
void nextRadioStation();
void selectRadioStation(int idx);
void setRadioVolumeLevel(int vol);
void drawRadioPage();
void drawRadioScreensaver();
// ======================== КОНЕЦ БЛОКА 1 ИЗ 25 ========================

// =========================================================================
// НАЧАЛО БЛОКА 2 ИЗ 25: БИТОВЫЕ ИКОНКИ (PROGMEM)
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
const unsigned char mini_sun[] PROGMEM = { 0x00,0x00,0x01,0x80,0x00,0x00,0x10,0x08,0x04,0x20,0x03,0xc0,0x27,0xe4,0x07,0xe0,0x07,0xe0,0x27,0xe4,0x03,0xc0,0x04,0x20,0x10,0x08,0x00,0x00,0x01,0x80,0x00,0x00 };
const unsigned char mini_cloud[] PROGMEM = { 0x00,0x00,0x00,0x00,0x01,0xc0,0x07,0xe0,0x0f,0xf0,0x1f,0xf8,0x1f,0xf8,0x3f,0xfc,0x3f,0xfc,0x7f,0xfe,0x3f,0xfe,0x1f,0xfc,0x0f,0xf0,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char mini_rain[] PROGMEM = { 0x00,0x00,0x00,0x00,0x01,0xc0,0x07,0xe0,0x0f,0xf0,0x1f,0xf8,0x1f,0xf8,0x3f,0xfc,0x3f,0xfc,0x7f,0xfe,0x3f,0xfe,0x1f,0xfc,0x00,0x00,0x44,0x44,0x22,0x22,0x11,0x11 };
const unsigned char bmp_tiny_drop[] PROGMEM = { 0x10,0x38,0x7c,0xfe,0xfe,0x7c,0x38,0x00 };
const unsigned char bmp_heart[] PROGMEM = { 0x00,0x00,0x0c,0x60,0x1e,0xf0,0x3f,0xf8,0x7f,0xfc,0x7f,0xfc,0x7f,0xfc,0x3f,0xf8,0x1f,0xf0,0x0f,0xe0,0x07,0xc0,0x03,0x80,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char bmp_zzz[] PROGMEM = { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x3c,0x00,0x0c,0x00,0x18,0x00,0x30,0x00,0x7e,0x00,0x00,0x3c,0x00,0x0c,0x00,0x18,0x00,0x30,0x00,0x7c,0x00,0x00,0x00,0x00,0x00 };
// =========================================================================
// КОНЕЦ БЛОКА 2 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 3 ИЗ 25: НЕБЛОКИРУЮЩИЙ I2S-ПЛЕЕР БЕЗ ЗАВИСАНИЙ И 15 МЕЛОДИЙ
// =========================================================================
bool soundMuted = false;

struct SoundNote {
  uint16_t freq;
  uint16_t dur;
};

#define MAX_SOUND_QUEUE 24
SoundNote soundQueue[MAX_SOUND_QUEUE];
int sqHead = 0, sqTail = 0;
unsigned long sqNoteEndTime = 0;
bool sqIsPause = false;
int sqCurrentFreq = 0;
uint32_t sqPhase = 0;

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

void silenceI2sNow() {
  sqHead = 0;
  sqTail = 0;
  sqNoteEndTime = 0;
  sqIsPause = false;
  sqCurrentFreq = 0;
  if (!isRadioPlaying) {
    i2s_zero_dma_buffer((i2s_port_t)0);
  }
}

void playNote(int freq, int dur) {
  if (soundMuted || isRadioPlaying || isSilentNightTime()) return;
  int nextTail = (sqTail + 1) % MAX_SOUND_QUEUE;
  if (nextTail == sqHead) return;
  soundQueue[sqTail] = { (uint16_t)max(0, freq), (uint16_t)max(1, dur) };
  sqTail = nextTail;
}

void updateSoundPlayer() {
  if (isRadioPlaying) {
    sqHead = 0; sqTail = 0; sqNoteEndTime = 0; sqCurrentFreq = 0;
    return;
  }
  if (soundMuted || isSilentNightTime()) {
    if (sqHead != sqTail || sqNoteEndTime != 0) silenceI2sNow();
    return;
  }

  unsigned long now = millis();
  if (sqNoteEndTime != 0 && now >= sqNoteEndTime) {
    if (!sqIsPause) {
      sqIsPause = true;
      sqCurrentFreq = 0;
      sqNoteEndTime = now + 14;
      i2s_zero_dma_buffer((i2s_port_t)0);
      return;
    } else {
      sqIsPause = false;
      sqNoteEndTime = 0;
    }
  }

  if (sqNoteEndTime == 0) {
    if (sqHead == sqTail) {
      sqCurrentFreq = 0;
      return;
    }
    SoundNote n = soundQueue[sqHead];
    sqHead = (sqHead + 1) % MAX_SOUND_QUEUE;
    sqCurrentFreq = n.freq;
    sqNoteEndTime = now + n.dur;
    sqPhase = 0;
    if (sqCurrentFreq > 0) {
      i2s_set_sample_rates((i2s_port_t)0, 16000);
    } else {
      i2s_zero_dma_buffer((i2s_port_t)0);
    }
  }

  if (sqCurrentFreq > 0) {
    const int sampleRate = 16000;
    uint32_t period = max(2, sampleRate / sqCurrentFreq);
    int16_t buf[64];
    for (int i = 0; i < 32; i++) {
      int16_t val = ((sqPhase % period) < (period / 2)) ? 2400 : -2400;
      buf[i * 2] = val;
      buf[i * 2 + 1] = val;
      sqPhase++;
    }
    size_t written = 0;
    i2s_write((i2s_port_t)0, buf, sizeof(buf), &written, 0);
  }
}

void playMelodyArr(const int* freqs, const int* durs, int count, int defaultDur = 60) {
  silenceI2sNow();
  for (int i = 0; i < count; i++) {
    playNote(freqs[i], durs ? durs[i] : defaultDur);
  }
}

void playHappySound()    { silenceI2sNow(); playNote(1046, 70); playNote(1319, 180); }
void playHourlyMelody()  { silenceI2sNow(); playNote(659, 140); playNote(523, 140); playNote(587, 140); playNote(392, 240); }
void playTapSound()      { if (sqHead == sqTail) playNote(900, 22); }

void playLevelUpMelody() { const int n[] = { 1319, 1568, 2637, 2093, 2349, 3136 }; playMelodyArr(n, nullptr, 6, 55); }
void playSecretMelody()  { const int n[] = { 1568, 1480, 1245, 880, 831, 1319, 1661, 2093 }; playMelodyArr(n, nullptr, 8, 60); }
void playMusicMelody()   { const int n[] = { 523, 659, 784, 1047, 784, 1047 }; playMelodyArr(n, nullptr, 6, 55); }
void playR2D2Sound()     { const int n[] = { 1800, 2400, 1400, 2900, 1600, 2200, 3100 }; playMelodyArr(n, nullptr, 7, 38); }
void playBatmanMelody()  { const int n[] = { 294, 294, 277, 277, 262, 262, 277, 277, 294 }; const int d[] = { 80, 80, 80, 80, 80, 80, 80, 80, 200 }; playMelodyArr(n, d, 9); }
void playPiratesMelody() { const int n[] = { 330, 392, 440, 440, 440, 494, 523, 523 }; const int d[] = { 70, 70, 110, 110, 70, 70, 110, 160 }; playMelodyArr(n, d, 8); }
void playPacmanMelody()  { const int n[] = { 494, 1046, 740, 622, 1046, 740, 622 }; const int d[] = { 65, 65, 65, 65, 45, 80, 140 }; playMelodyArr(n, d, 7); }
void playTetrisMelody()  { const int n[] = { 659, 494, 523, 587, 523, 494, 440 }; const int d[] = { 110, 65, 65, 110, 65, 65, 140 }; playMelodyArr(n, d, 7); }
void playMarioMelody()   { const int n[] = { 659, 659, 0, 659, 0, 523, 659, 784, 392 }; const int d[] = { 75, 75, 55, 75, 55, 75, 100, 150, 170 }; playMelodyArr(n, d, 9); }
void playImperialMarch() { const int n[] = { 440, 440, 440, 349, 523, 440, 349, 523, 440 }; const int d[] = { 160, 160, 160, 110, 50, 160, 110, 50, 240 }; playMelodyArr(n, d, 9); }
void playHarryPotter()   { const int n[] = { 494, 659, 784, 740, 659, 988, 880, 740 }; const int d[] = { 95, 140, 70, 95, 170, 95, 200, 200 }; playMelodyArr(n, d, 8); }
void playKuznechik()     { const int n[] = { 440, 330, 440, 330, 440, 415, 415, 0, 415, 330, 415, 330, 415, 440 }; const int d[] = { 85, 85, 85, 85, 85, 85, 120, 40, 85, 85, 85, 85, 85, 170 }; playMelodyArr(n, d, 14); }
void playYolochka()      { const int n[] = { 392, 659, 659, 587, 659, 523, 392, 392, 392, 659, 659, 698, 880, 784 }; const int d[] = { 100, 100, 100, 100, 100, 100, 130, 85, 100, 100, 100, 100, 100, 200 }; playMelodyArr(n, d, 14); }
void playNokiaTune()     { const int n[] = { 1319, 1175, 740, 831, 1109, 988, 587, 659, 988, 880, 554, 659, 880 }; const int d[] = { 65, 65, 120, 120, 65, 65, 120, 120, 65, 65, 120, 120, 220 }; playMelodyArr(n, d, 13); }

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
// НАЧАЛО БЛОКА 4 ИЗ 25: 10 ХАРАКТЕРОВ И 100 УНИКАЛЬНЫХ ГЛАЗ / МОРДОЧЕК
// =========================================================================
#define TOTAL_PAGES 19
#define TOTAL_CHARS 10

int currentPage = 0;
bool isAsleep = false;
bool isLocked = false;
bool isNightDim = false;
unsigned long lastActivity = 0;

int currentPersonality = 0;
int currentSubMood = 0;
unsigned long charBadgeUntil = 0;

uint16_t eyeThemeColor = 0;
bool eyeThemeAuto = true;

int currentThemeIndex = 0;
const uint16_t themePalette[9] = {
  0x07FF, 0xFEA0, 0xF81F, 0x07E0, 0xFFFF, 0xF800, 0xFD20, 0x051F, 0x781F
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
  // 6: Ниндзя-Кот (60..69)
  EYE_NIN_MASK_SLIT = 60, EYE_NIN_SHARINGAN = 61, EYE_NIN_STEALTH = 62, EYE_NIN_SHURIKEN = 63, EYE_NIN_BANDANA = 64,
  EYE_NIN_FOCUS = 65, EYE_NIN_SHADOW_WINK = 66, EYE_NIN_DRAGON = 67, EYE_NIN_STRIKE = 68, EYE_NIN_ZEN = 69,
  // 7: Мультяшка (70..79)
  EYE_TOON_PIKACHU = 70, EYE_TOON_KROSH = 71, EYE_TOON_SPONGEBOB = 72, EYE_TOON_MINION = 73, EYE_TOON_STITCH = 74,
  EYE_TOON_SONIC = 75, EYE_TOON_SPIDERMAN = 76, EYE_TOON_BENDER = 77, EYE_TOON_SIMONSCAT = 78, EYE_TOON_TOTORO = 79,
  // 8: Аниме (80..89)
  EYE_ANI_KIRAKIRA = 80, EYE_ANI_NEKO = 81, EYE_ANI_TSUNDERE = 82, EYE_ANI_SAILOR = 83, EYE_ANI_STARJOY = 84,
  EYE_ANI_SLEEPY = 85, EYE_ANI_KUUDERE = 86, EYE_ANI_DOKIDOKI = 87, EYE_ANI_UWU_SHY = 88, EYE_ANI_IDOL_WINK = 89,
  // 9: Космо-Пришелец (90..99)
  EYE_ALI_CYCLOPS = 90, EYE_ALI_THREE_EYES = 91, EYE_ALI_ANTENNA = 92, EYE_ALI_GALAXY = 93, EYE_ALI_HELMET = 94,
  EYE_ALI_SUPERNOVA = 95, EYE_ALI_MARTIAN = 96, EYE_ALI_SATURN = 97, EYE_ALI_BLACKHOLE = 98, EYE_ALI_TELEPATH = 99,

  EYE_SLEEP = 100, EYE_BOOT = 101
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
  "Кот-Батон", "Учёный", "Хулиган", "Мечтатель", "Робот",
  "Принцесса", "Ниндзя-Кот", "Мультяшка", "Аниме", "Космик"
};
// =========================================================================
// КОНЕЦ БЛОКА 4 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 5 ИЗ 25: ФИЗИКА ГЛАЗ (160x128) И ПАМЯТЬ NVS
// =========================================================================
const uint16_t personalityColors[TOTAL_CHARS] = {
  C_EYE_CYAN, C_EYE_GOLD, C_RED, C_PINK, C_CYAN, 0xF8B2, C_GREEN, C_YELLOW, 0xF81F, C_GREEN
};

const float EYE_BASE_W   = 36.0f;
const float EYE_BASE_H   = 44.0f;
const int   EYE_SPACING  = 42;
const int   EYE_CENTER_Y = 66;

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
int autoScreenIntervalSec = 25;
unsigned long lastAutoScreenSwitch = 0;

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

int birthYear = 0;
int birthMonth = 0;
int birthDay = 0;

int brightnessLevel = 255;
bool highBrightness = true;

extern bool micClapEnabled;
extern int sttProvider;
extern String sttApiKey;

Preferences prefs;

Preferences prefs;

void setScreenBrightness(int val) {
  brightnessLevel = constrain(val, 20, 255);
  highBrightness = (brightnessLevel > 100);
  ledcWrite(0, brightnessLevel);
}

void cycleBrightness() {
  if (brightnessLevel > 200)      setScreenBrightness(110);
  else if (brightnessLevel > 70)  setScreenBrightness(30);
  else                            setScreenBrightness(255);
  prefs.begin("kotbaton", false);
  prefs.putInt("bright", brightnessLevel);
  prefs.end();
}

void saveThemeSettings() {
  prefs.begin("kotbaton", false);
  prefs.putInt("theme", currentThemeIndex);
  prefs.putBool("themeAuto", eyeThemeAuto);
  prefs.putUShort("themeCol", eyeThemeColor);
  prefs.end();
}

void saveBirthSettings() {
  prefs.begin("kotbaton", false);
  prefs.putInt("b_year", birthYear);
  prefs.putInt("b_month", birthMonth);
  prefs.putInt("b_day", birthDay);
  prefs.end();
}

void saveGeoSettings() {
  prefs.begin("kotbaton", false);
  prefs.putString("city", cityName);
  prefs.putString("tz", tzString);
  prefs.end();
}

void saveAiSettings() {
  prefs.begin("kotbaton", false);
  prefs.putInt("ai_prov", aiProvider);
  prefs.putString(("key_" + String(aiProvider)).c_str(), aiApiKey);
  prefs.end();
}

void saveAudioSettings() {
  prefs.begin("kotbaton", false);
  prefs.putBool("muted", soundMuted);
  prefs.putInt("radVol", radioVolume);
  prefs.end();
}

void saveAutoScreenSettings() {
  prefs.begin("kotbaton", false);
  prefs.putBool("autoScr", autoScreenEnabled);
  prefs.end();
}

void loadAllSettings() {
  prefs.begin("kotbaton", true);
  currentPersonality     = prefs.getInt("pers", 0);
  currentSubMood         = prefs.getInt("submood", 0);
  currentThemeIndex      = prefs.getInt("theme", 0);
  eyeThemeAuto           = prefs.getBool("themeAuto", true);
  eyeThemeColor          = prefs.getUShort("themeCol", 0);
  brightnessLevel        = prefs.getInt("bright", 255);
  soundMuted             = prefs.getBool("muted", false);
  autoMoodEnabled        = prefs.getBool("autoMood", true);
  autoScreenEnabled      = prefs.getBool("autoScr", false);
  autoScreenIntervalSec  = prefs.getInt("scrInt", 25);
  radioVolume            = prefs.getInt("radVol", 14);
  birthYear              = prefs.getInt("b_year", 0);
  birthMonth             = prefs.getInt("b_month", 0);
  birthDay               = prefs.getInt("b_day", 0);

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
  micClapEnabled         = prefs.getBool("micClap", true);
  sttProvider            = prefs.getInt("stt_prov", 0);
  sttApiKey              = prefs.getString("stt_key", "");
  prefs.end();


  if (currentPersonality < 0 || currentPersonality >= TOTAL_CHARS) currentPersonality = 0;
  if (currentSubMood < 0 || currentSubMood > 9) currentSubMood = 0;
  if (currentThemeIndex < 0 || currentThemeIndex > 8) currentThemeIndex = 0;
  radioVolume = constrain(radioVolume, 0, 21);

  leftEye.x = leftEye.targetX = 80 - EYE_SPACING;
  rightEye.x = rightEye.targetX = 80 + EYE_SPACING;
  leftEye.y = leftEye.targetY = EYE_CENTER_Y;
  rightEye.y = rightEye.targetY = EYE_CENTER_Y;
  leftEye.w = leftEye.targetW = EYE_BASE_W;
  rightEye.w = rightEye.targetW = EYE_BASE_W;
  leftEye.h = leftEye.targetH = EYE_BASE_H;
  rightEye.h = rightEye.targetH = EYE_BASE_H;
}

void updateEyePhysics() {
  unsigned long now = millis();

  if (now > nextLookTime) {
    int dx = random(-10, 11);
    int dy = random(-7, 8);
    leftEye.targetX  = (80 - EYE_SPACING) + dx;
    rightEye.targetX = (80 + EYE_SPACING) + dx;
    leftEye.targetY  = EYE_CENTER_Y + dy;
    rightEye.targetY = EYE_CENTER_Y + dy;
    nextLookTime = now + random(1800, 4800);
  }

  leftEye.x  += (leftEye.targetX - leftEye.x) * 0.22f;
  rightEye.x += (rightEye.targetX - rightEye.x) * 0.22f;
  leftEye.y  += (leftEye.targetY - leftEye.y) * 0.22f;
  rightEye.y += (rightEye.targetY - rightEye.y) * 0.22f;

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
      blinkProgress -= 0.25f;
      if (blinkProgress <= 0.0f) {
        blinkProgress = 0.0f;
        isBlinking = false;
        nextBlinkTime = now + random(2400, 6200);
      }
    }
  }
  leftEye.blinkFactor = blinkProgress;
  rightEye.blinkFactor = blinkProgress;
}
// =========================================================================
// КОНЕЦ БЛОКА 5 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 6.1 ИЗ 25: ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ И КОТ-БАТОН (0..9)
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
  display.fillTriangle(cx - 6, cy - 2, cx + 6, cy - 2, cx, cy + 3, C_PINK);
  display.drawFastVLine(cx, cy + 3, 4, C_WHITE);
  display.drawCircle(cx - 6, cy + 8, 6, C_WHITE);
  display.drawCircle(cx + 6, cy + 8, 6, C_WHITE);
  display.fillRect(cx - 14, cy + 1, 28, 7, C_BG);
  if (whiskers) {
    int wWave = (int)(sin(millis() / 380.0f) * 2.0f);
    display.drawLine(22, cy - 1, 3, cy - 5 + wWave, col);
    display.drawLine(22, cy + 4, 3, cy + 7 - wWave, col);
    display.drawLine(138, cy - 1, 157, cy - 5 + wWave, col);
    display.drawLine(138, cy + 4, 157, cy + 7 - wWave, col);
  }
}

void drawEyelashes(int cx, int cy, int rx, int ry, bool isLeft, uint16_t col) {
  int dir = isLeft ? -1 : 1;
  for (int k = 0; k < 3; k++) {
    int bx = cx + dir * (rx - 3 - k * 6);
    int by = cy - ry + 4 + k;
    display.drawLine(bx, by, bx + dir * 8, by - 8, col);
    display.drawLine(bx + 1, by, bx + dir * 9, by - 8, col);
  }
}

bool drawSpecialEyesPairPart1(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 0: КОТ-БАТОН (0..9, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_CAT_NORMAL) {
    display.fillRoundRect(lx - 26, ly - 30, 52, 54, 18, C_GREEN);
    display.fillRoundRect(rx - 26, ry - 30, 52, 54, 18, C_GREEN);
    display.drawRoundRect(lx - 26, ly - 30, 52, 54, 18, C_YELLOW);
    display.drawRoundRect(rx - 26, ry - 30, 52, 54, 18, C_YELLOW);
    display.fillRoundRect(lx - 8 + px, ly - 20 + py, 16, 40, 8, C_BG);
    display.fillRoundRect(rx - 8 + px, ry - 20 + py, 16, 40, 8, C_BG);
    display.fillCircle(lx - 10 + px, ly - 11 + py, 5, C_WHITE);
    display.fillCircle(rx - 10 + px, ry - 11 + py, 5, C_WHITE);
    drawCatMuzzle(80, 102, C_CYAN, true);
    return true;
  }
  if (shape == EYE_CAT_PURR) {
    int bounce = (int)(sin(t / 220.0f) * 2.0f);
    for (int i = -2; i <= 2; i++) {
      display.drawCircle(lx, ly + 8 + i + bounce, 26, C_YELLOW);
      display.drawCircle(rx, ry + 8 + i + bounce, 26, C_YELLOW);
    }
    display.fillRect(0, ly + 9 + bounce, 160, 42, C_BG);
    display.fillEllipse(lx - 11, ly + 11 + bounce, 8, 4, C_PINK);
    display.fillEllipse(rx + 11, ry + 11 + bounce, 8, 4, C_PINK);
    drawCatMuzzle(80, 98 + bounce, C_ORANGE, true);
    return true;
  }
  if (shape == EYE_CAT_BLINK_WINK) {
    display.fillRoundRect(lx - 26, ly - 28, 52, 50, 18, C_CYAN);
    display.fillCircle(lx + px, ly + py, 14, C_BG);
    display.fillCircle(lx - 6 + px, ly - 7 + py, 5, C_WHITE);
    int wOff = (int)(sin(t / 280.0f) * 2.0f);
    display.fillTriangle(rx - 26, ry - 14 + wOff, rx + 24, ry, rx - 26, ry + 14 - wOff, C_YELLOW);
    display.fillTriangle(rx - 26, ry - 7 + wOff, rx + 11, ry, rx - 26, ry + 7 - wOff, C_BG);
    drawCatMuzzle(80, 102, C_PINK, true);
    return true;
  }
  if (shape == EYE_CAT_BIG_PUPIL) {
    int pulse = (int)(sin(t / 300.0f) * 2.0f);
    display.fillCircle(lx, ly - 4, 27, C_EYE_GOLD);
    display.fillCircle(rx, ry - 4, 27, C_EYE_GOLD);
    display.fillCircle(lx + px, ly - 4 + py, 17 + pulse, C_BG);
    display.fillCircle(rx + px, ry - 4 + py, 17 + pulse, C_BG);
    display.fillCircle(lx - 8 + px, ly - 11 + py, 6, C_WHITE);
    display.fillCircle(rx - 8 + px, ry - 11 + py, 6, C_WHITE);
    display.fillCircle(lx + 7 + px, ly + 4 + py, 3, C_CYAN);
    display.fillCircle(rx + 7 + px, ry + 4 + py, 3, C_CYAN);
    drawCatMuzzle(80, 104, C_ORANGE, false);
    return true;
  }
  if (shape == EYE_CAT_HAPPY_ARC) {
    int bounce = (int)(sin(t / 200.0f) * 2.0f);
    for (int tLine = -3; tLine <= 3; tLine++) {
      display.drawLine(lx - 26, ly + 8 + tLine + bounce, lx, ly - 16 + tLine + bounce, C_GREEN);
      display.drawLine(lx, ly - 16 + tLine + bounce, lx + 26, ly + 8 + tLine + bounce, C_GREEN);
      display.drawLine(rx - 26, ry + 8 + tLine + bounce, rx, ry - 16 + tLine + bounce, C_GREEN);
      display.drawLine(rx, ry - 16 + tLine + bounce, rx + 26, ry + 8 + tLine + bounce, C_GREEN);
    }
    drawCatMuzzle(80, 98 + bounce, C_YELLOW, true);
    return true;
  }
  if (shape == EYE_CAT_SIDE_GLANCE) {
    int shift = (int)(sin(t / 650.0f) * 10.0f);
    display.fillRoundRect(lx - 26, ly - 22, 52, 42, 16, C_BLUE);
    display.fillRoundRect(rx - 26, ry - 22, 52, 42, 16, C_BLUE);
    display.fillRect(lx - 28, ly - 24, 56, 12, C_BG);
    display.fillRect(rx - 28, ry - 24, 56, 12, C_BG);
    display.fillCircle(lx + shift, ly + 2, 11, C_BG);
    display.fillCircle(rx + shift, ry + 2, 11, C_BG);
    display.fillCircle(lx - 3 + shift, ly - 2, 3, C_WHITE);
    display.fillCircle(rx - 3 + shift, ry - 2, 3, C_WHITE);
    drawCatMuzzle(80, 102, C_CYAN, true);
    return true;
  }
  if (shape == EYE_CAT_HEART_EYES) {
    int hr = 23 + (int)(sin(t / 220.0f) * 3.0f);
    drawHeartShape(lx, ly - 5, hr, C_RED);
    drawHeartShape(rx, ry - 5, hr, C_RED);
    display.fillCircle(lx - 7, ly - 11, 4, C_WHITE);
    display.fillCircle(rx - 7, ry - 11, 4, C_WHITE);
    drawCatMuzzle(80, 104, C_PINK, false);
    return true;
  }
  if (shape == EYE_CAT_SLEEPY_LID) {
    display.fillRoundRect(lx - 26, ly - 22, 52, 44, 16, C_PURPLE);
    display.fillRoundRect(rx - 26, ry - 22, 52, 44, 16, C_PURPLE);
    display.fillRect(lx - 28, ly - 24, 56, 24, C_BG);
    display.fillRect(rx - 28, ry - 24, 56, 24, C_BG);
    display.fillRoundRect(lx - 27, ly - 2, 54, 5, 2, C_CYAN);
    display.fillRoundRect(rx - 27, ry - 2, 54, 5, 2, C_CYAN);
    drawCatMuzzle(80, 102, C_LIGHT, true);
    return true;
  }
  if (shape == EYE_CAT_UWU) {
    for (int tLine = -2; tLine <= 2; tLine++) {
      display.drawCircle(lx, ly - 8 + tLine, 20, C_ORANGE);
      display.drawCircle(rx, ry - 8 + tLine, 20, C_ORANGE);
    }
    display.fillRect(0, ly - 32, 160, 26, C_BG);
    display.fillEllipse(lx - 12, ly + 15, 10, 5, C_PINK);
    display.fillEllipse(rx + 12, ry + 15, 10, 5, C_PINK);
    drawCatMuzzle(80, 96, C_YELLOW, false);
    return true;
  }
  if (shape == EYE_CAT_PLAYFUL) {
    int sr = 7 + (int)(sin(t / 180.0f) * 2.0f);
    display.fillRoundRect(lx - 26, ly - 28, 52, 50, 18, C_CYAN);
    display.fillRoundRect(rx - 26, ry - 28, 52, 50, 18, C_CYAN);
    display.fillCircle(lx + px, ly + py, 15, C_BG);
    display.fillCircle(rx + px, ry + py, 15, C_BG);
    drawStarShape(lx - 5 + px, ly - 5 + py, sr, C_YELLOW);
    drawStarShape(rx - 5 + px, ry - 5 + py, sr, C_YELLOW);
    drawCatMuzzle(80, 104, C_GREEN, true);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 6.1 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 6.2А ИЗ 25: МНОГОЦВЕТНЫЕ ГЛАЗА УЧЁНОГО (10..19)
// =========================================================================
bool drawSpecialEyesPairPart2(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 1: УЧЁНЫЙ (10..19, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_SCI_GLASSES) {
    display.fillCircle(lx, ly, 26, 0x0844);
    display.fillCircle(rx, ry, 26, 0x0844);
    for (int r = 27; r <= 29; r++) {
      display.drawCircle(lx, ly, r, C_EYE_GOLD);
      display.drawCircle(rx, ry, r, C_EYE_GOLD);
    }
    display.fillRect(65, ly - 2, 30, 5, C_EYE_GOLD);
    display.fillCircle(lx + px, ly + py, 12, C_CYAN);
    display.fillCircle(rx + px, ry + py, 12, C_CYAN);
    display.fillCircle(lx - 4 + px, ly - 4 + py, 4, C_WHITE);
    display.fillCircle(rx - 4 + px, ry - 4 + py, 4, C_WHITE);
    return true;
  }
  if (shape == EYE_SCI_MONOCLE) {
    display.fillRoundRect(lx - 24, ly - 26, 48, 52, 16, C_BLUE);
    display.fillCircle(lx + px, ly + py, 11, C_BG);
    display.fillCircle(lx - 4 + px, ly - 4 + py, 4, C_WHITE);
    for (int r = 28; r <= 30; r++) display.drawCircle(rx, ry, r, C_YELLOW);
    display.fillCircle(rx + px, ry + py, 15, C_GREEN);
    display.fillCircle(rx - 4 + px, ry - 4 + py, 5, C_WHITE);
    int swing = (int)(sin(t / 350.0f) * 2.0f);
    for (int k = 0; k < 5; k++) display.fillCircle(rx + 25 + k + swing, ry + 18 + k * 8, 2, C_ORANGE);
    return true;
  }
  if (shape == EYE_SCI_SCANNER) {
    display.drawRoundRect(lx - 27, ly - 24, 54, 48, 8, C_CYAN);
    display.drawRoundRect(rx - 27, ry - 24, 54, 48, 8, C_CYAN);
    int scanY = ly - 18 + ((t / 20) % 36);
    display.drawFastHLine(lx - 24, scanY, 48, C_GREEN);
    display.drawFastHLine(rx - 24, scanY, 48, C_GREEN);
    display.drawFastVLine(lx + px, ly - 20, 40, C_YELLOW);
    display.drawFastVLine(rx + px, ry - 20, 40, C_YELLOW);
    display.fillCircle(lx + px, ly + py, 7, C_RED);
    display.fillCircle(rx + px, ry + py, 7, C_RED);
    return true;
  }
  if (shape == EYE_SCI_SQUINT_THINK) {
    display.fillRoundRect(lx - 26, ly - 10, 52, 20, 8, C_EYE_GOLD);
    display.fillRoundRect(rx - 26, ry - 15, 52, 30, 10, C_EYE_GOLD);
    display.fillCircle(lx + px, ly + py, 8, C_BG);
    display.fillCircle(rx + px, ry + py, 10, C_BG);
    display.fillRect(lx - 26, ly - 22, 52, 5, C_WHITE);
    for (int b = 0; b < 3; b++) display.drawLine(rx - 24, ry - 23 + b, rx + 24, ry - 31 + b, C_WHITE);
    return true;
  }
  if (shape == EYE_SCI_BINARY) {
    display.drawRoundRect(lx - 26, ly - 26, 52, 52, 10, C_CYAN);
    display.drawRoundRect(rx - 26, ry - 26, 52, 52, 10, C_CYAN);
    bool flip = ((t / 450) % 2 == 0);
    display.setTextSize(1); display.setTextColor(C_GREEN);
    display.setCursor(lx - 14, ly - 14); display.print(flip ? "1 0 1" : "0 1 0");
    display.setCursor(lx - 14, ly + 6);  display.print(flip ? "0 1 0" : "1 0 1");
    display.setCursor(rx - 14, ry - 14); display.print(flip ? "0 1 0" : "1 0 1");
    display.setCursor(rx - 14, ry + 6);  display.print(flip ? "1 0 1" : "0 1 0");
    return true;
  }
  if (shape == EYE_SCI_EUREKA) {
    int pulse = (int)(sin(t / 240.0f) * 2.0f);
    display.fillCircle(lx, ly, 28, C_YELLOW);
    display.fillCircle(rx, ry, 28, C_YELLOW);
    display.fillCircle(lx + px, ly + py, 9, C_BG);
    display.fillCircle(rx + px, ry + py, 9, C_BG);
    display.drawCircle(lx + px, ly + py, 16 + pulse, C_ORANGE);
    display.drawCircle(rx + px, ry + py, 16 + pulse, C_ORANGE);
    return true;
  }
  if (shape == EYE_SCI_CALCULATE) {
    int pulse = (int)(sin(t / 260.0f) * 3.0f);
    display.fillCircle(lx, ly, 28 + pulse, C_CYAN);
    display.fillCircle(rx, ry, 18 - pulse, C_EYE_GOLD);
    display.fillCircle(lx + px, ly + py, 10, C_BG);
    display.fillCircle(rx + px, ry + py, 7, C_BG);
    display.fillCircle(lx - 4 + px, ly - 4 + py, 4, C_WHITE);
    return true;
  }
  if (shape == EYE_SCI_RETICLE) {
    int pulse = (int)(sin(t / 240.0f) * 2.0f);
    display.drawCircle(lx, ly, 27, C_CYAN); display.drawCircle(lx, ly, 15 + pulse, C_GREEN);
    display.drawCircle(rx, ry, 27, C_CYAN); display.drawCircle(rx, ry, 15 + pulse, C_GREEN);
    display.drawFastHLine(lx - 31, ly, 62, C_YELLOW); display.drawFastVLine(lx, ly - 31, 62, C_YELLOW);
    display.drawFastHLine(rx - 31, ry, 62, C_YELLOW); display.drawFastVLine(rx, ry - 31, 62, C_YELLOW);
    display.fillCircle(lx + px, ly + py, 6, C_RED);
    display.fillCircle(rx + px, ry + py, 6, C_RED);
    return true;
  }
  if (shape == EYE_SCI_WISE_BROW) {
    display.fillRoundRect(lx - 26, ly - 22, 52, 48, 16, C_EYE_GOLD);
    display.fillRoundRect(rx - 26, ry - 22, 52, 48, 16, C_EYE_GOLD);
    display.fillCircle(lx + px, ly + py, 12, C_BG);
    display.fillCircle(rx + px, ry + py, 12, C_BG);
    display.fillCircle(lx - 4 + px, ly - 4 + py, 4, C_WHITE);
    display.fillCircle(rx - 4 + px, ry - 4 + py, 4, C_WHITE);
    int browWave = (int)(sin(t / 420.0f) * 2.0f);
    for (int b = 0; b < 4; b++) {
      display.drawLine(lx - 27, ly - 30 + b + browWave, lx + 27, ly - 36 + b, C_WHITE);
      display.drawLine(rx - 27, ry - 36 + b, rx + 27, ry - 30 + b + browWave, C_WHITE);
    }
    return true;
  }
  if (shape == EYE_SCI_NERD_SQUARE) {
    display.fillRect(lx - 25, ly - 22, 50, 44, 0x0844);
    display.fillRect(rx - 25, ry - 22, 50, 44, 0x0844);
    display.drawRect(lx - 27, ly - 24, 54, 48, C_ORANGE);
    display.drawRect(lx - 25, ly - 22, 50, 44, C_YELLOW);
    display.drawRect(rx - 27, ry - 24, 54, 48, C_ORANGE);
    display.drawRect(rx - 25, ry - 22, 50, 44, C_YELLOW);
    display.fillRect(66, ly - 4, 28, 7, C_ORANGE);
    display.fillCircle(lx + px, ly + py, 11, C_CYAN);
    display.fillCircle(rx + px, ry + py, 11, C_CYAN);
    display.fillCircle(lx - 4 + px, ly - 4 + py, 4, C_WHITE);
    display.fillCircle(rx - 4 + px, ry - 4 + py, 4, C_WHITE);
    return true;
  }
// =========================================================================
// КОНЕЦ БЛОКА 6.2А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 6.2Б ИЗ 25: МНОГОЦВЕТНЫЕ ГЛАЗА ХУЛИГАНА (20..29)
// =========================================================================
  // ================= 2: ХУЛИГАН (20..29, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_HUL_SMIRK) {
    display.fillRoundRect(lx - 27, ly - 26, 54, 52, 14, C_ORANGE);
    display.fillRoundRect(rx - 27, ry - 26, 54, 52, 14, C_ORANGE);
    display.fillTriangle(lx - 30, ly - 28, lx + 30, ly - 28, lx + 30, ly - 5, C_BG);
    display.fillTriangle(rx - 30, ry - 28, rx + 30, ry - 28, rx - 30, ry - 13, C_BG);
    display.fillCircle(lx + px, ly + 6 + py, 10, C_BG);
    display.fillCircle(rx + px, ry + 6 + py, 10, C_BG);
    display.fillCircle(lx - 3 + px, ly + 3 + py, 3, C_YELLOW);
    display.fillCircle(rx - 3 + px, ry + 3 + py, 3, C_YELLOW);
    return true;
  }
  if (shape == EYE_HUL_ANGRY_V) {
    int shake = (int)(sin(t / 90.0f) * 2.0f);
    display.fillRoundRect(lx - 27 + shake, ly - 26, 54, 52, 13, C_RED);
    display.fillRoundRect(rx - 27 + shake, ry - 26, 54, 52, 13, C_RED);
    display.fillTriangle(lx - 31, ly - 29, lx + 31, ly - 29, lx + 31, ly + 6, C_BG);
    display.fillTriangle(rx - 31, ry - 29, rx + 31, ry - 29, rx - 31, ry + 6, C_BG);
    display.fillCircle(lx + px + shake, ly + 7 + py, 10, C_YELLOW);
    display.fillCircle(rx + px + shake, ry + 7 + py, 10, C_YELLOW);
    display.fillCircle(lx + px + shake, ly + 7 + py, 5, C_BG);
    display.fillCircle(rx + px + shake, ry + 7 + py, 5, C_BG);
    return true;
  }
  if (shape == EYE_HUL_WINK_GRIN) {
    display.fillRoundRect(lx - 27, ly - 27, 54, 54, 15, C_RED);
    display.fillTriangle(lx - 30, ly - 29, lx + 30, ly - 29, lx + 30, ly - 7, C_BG);
    display.fillCircle(lx + px, ly + 5 + py, 11, C_BG);
    display.fillCircle(lx - 4 + px, ly + 1 + py, 4, C_YELLOW);
    display.fillTriangle(rx - 27, ry - 14, rx + 26, ry, rx - 27, ry + 14, C_ORANGE);
    display.fillTriangle(rx - 27, ry - 7, rx + 12, ry, rx - 27, ry + 7, C_BG);
    return true;
  }
  if (shape == EYE_HUL_SUNGLASSES) {
    display.fillRoundRect(6, ly - 24, 68, 44, 8, 0x0844);
    display.fillRoundRect(86, ry - 24, 68, 44, 8, 0x0844);
    display.drawRoundRect(6, ly - 24, 68, 44, 8, C_YELLOW);
    display.drawRoundRect(86, ry - 24, 68, 44, 8, C_YELLOW);
    display.fillRect(72, ly - 17, 16, 9, C_YELLOW);
    int glint = (int)((t / 25) % 36);
    display.fillRect(14 + glint / 2, ly - 17, 9, 29, C_CYAN);
    display.fillRect(94 + glint / 2, ry - 17, 9, 29, C_CYAN);
    return true;
  }
  if (shape == EYE_HUL_DEVIL) {
    int hPulse = (int)(sin(t / 260.0f) * 2.0f);
    display.fillTriangle(lx - 20, ly - 23, lx - 8, ly - 48 - hPulse, lx + 5, ly - 23, C_RED);
    display.fillTriangle(rx - 5, ry - 23, rx + 8, ry - 48 - hPulse, rx + 20, ry - 23, C_RED);
    display.fillRoundRect(lx - 26, ly - 22, 52, 46, 14, C_ORANGE);
    display.fillRoundRect(rx - 26, ry - 22, 52, 46, 14, C_ORANGE);
    display.fillTriangle(lx - 28, ly - 24, lx + 28, ly - 24, lx + 28, ly - 1, C_BG);
    display.fillTriangle(rx - 28, ry - 24, rx + 28, ry - 24, rx - 28, ry - 1, C_BG);
    display.fillCircle(lx + px, ly + 6 + py, 10, C_BG);
    display.fillCircle(rx + px, ry + 6 + py, 10, C_BG);
    display.fillCircle(lx + px, ly + 6 + py, 4, C_YELLOW);
    display.fillCircle(rx + px, ry + 6 + py, 4, C_YELLOW);
    return true;
  }
  if (shape == EYE_HUL_SUSPICIOUS) {
    int scan = (int)(sin(t / 500.0f) * 11.0f);
    display.fillRoundRect(lx - 27, ly - 9, 54, 18, 6, C_YELLOW);
    display.fillRoundRect(rx - 27, ry - 9, 54, 18, 6, C_YELLOW);
    display.fillCircle(lx + scan, ly, 7, C_RED);
    display.fillCircle(rx + scan, ry, 7, C_RED);
    display.fillCircle(lx + scan, ly, 3, C_BG);
    display.fillCircle(rx + scan, ry, 3, C_BG);
    return true;
  }
  if (shape == EYE_HUL_CRAZY) {
    int p1 = (int)(sin(t / 180.0f) * 3.0f);
    display.fillCircle(lx, ly - 5, 28 + p1, C_YELLOW);
    display.fillCircle(rx, ry + 6, 19 - p1, C_RED);
    display.fillCircle(lx - 6, ly - 7, 8, C_BG);
    display.fillCircle(rx + 6, ry + 5, 7, C_WHITE);
    display.fillCircle(rx + 6, ry + 5, 3, C_BG);
    return true;
  }
  if (shape == EYE_HUL_CROSS_EYE) {
    int wobble = (int)(sin(t / 280.0f) * 2.0f);
    display.fillCircle(lx, ly, 27, C_ORANGE);
    display.fillCircle(rx, ry, 27, C_YELLOW);
    display.fillCircle(lx + 13, ly + 2 + wobble, 11, C_BG);
    display.fillCircle(rx - 13, ry + 2 - wobble, 11, C_BG);
    display.fillCircle(lx + 10, ly - 2 + wobble, 4, C_WHITE);
    display.fillCircle(rx - 16, ry - 2 - wobble, 4, C_WHITE);
    return true;
  }
  if (shape == EYE_HUL_LASER) {
    int beamW = (int)(sin(t / 80.0f) * 4.0f);
    display.fillRoundRect(lx - 26, ly - 16, 52, 32, 10, C_RED);
    display.fillRoundRect(rx - 26, ry - 16, 52, 32, 10, C_RED);
    display.fillCircle(lx, ly, 11, C_YELLOW);
    display.fillCircle(rx, ry, 11, C_YELLOW);
    display.fillTriangle(lx - 8, ly, lx + 8, ly, lx - 26 - beamW, 127, C_RED);
    display.fillTriangle(rx - 8, ry, rx + 8, ry, rx + 26 + beamW, 127, C_RED);
    display.fillTriangle(lx - 3, ly, lx + 3, ly, lx - 10, 127, C_YELLOW);
    display.fillTriangle(rx - 3, ry, rx + 3, ry, rx + 10, 127, C_YELLOW);
    return true;
  }
  if (shape == EYE_HUL_PIRATE) {
    display.fillRoundRect(lx - 26, ly - 27, 52, 54, 15, C_ORANGE);
    display.fillCircle(lx + px, ly + py, 12, C_BG);
    display.fillCircle(lx - 4 + px, ly - 4 + py, 4, C_WHITE);
    display.fillRoundRect(rx - 26, ry - 22, 52, 44, 16, C_GRAY);
    display.drawRoundRect(rx - 26, ry - 22, 52, 44, 16, C_YELLOW);
    for (int d = -1; d <= 1; d++) display.drawLine(0, 24 + d, 160, 84 + d, C_RED);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 6.2Б ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 7.1 ИЗ 25: МНОГОЦВЕТНЫЕ ГЛАЗА МЕЧТАТЕЛЯ (30..39)
// =========================================================================
bool drawSpecialEyesPairPart3(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 3: МЕЧТАТЕЛЬ (30..39, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_DRM_STARRY) {
    int pulse = (int)(sin(t / 220.0f) * 2.0f);
    drawStarShape(lx, ly, 27 + pulse, C_YELLOW);
    drawStarShape(rx, ry, 27 + pulse, C_YELLOW);
    drawStarShape(lx, ly, 14, C_PINK);
    drawStarShape(rx, ry, 14, C_PINK);
    drawStarShape(lx, ly, 7, C_WHITE);
    drawStarShape(rx, ry, 7, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_SPARKLE) {
    int glint = (int)(sin(t / 240.0f) * 1.5f);
    display.fillCircle(lx, ly, 27, C_PURPLE);
    display.fillCircle(rx, ry, 27, C_PURPLE);
    display.fillCircle(lx + px, ly + py, 16, C_BLUE);
    display.fillCircle(rx + px, ry + py, 16, C_BLUE);
    display.fillCircle(lx - 8 + px, ly - 9 + py, 8 + glint, C_WHITE);
    display.fillCircle(rx - 8 + px, ry - 9 + py, 8 + glint, C_WHITE);
    display.fillCircle(lx + 8 + px, ly + 8 + py, 4, C_CYAN);
    display.fillCircle(rx + 8 + px, ry + 8 + py, 4, C_CYAN);
    return true;
  }
  if (shape == EYE_DRM_MOON_LIDS) {
    int starPulse = (int)(sin(t / 280.0f) * 2.0f);
    display.fillCircle(lx, ly, 26, C_CYAN);
    display.fillCircle(rx, ry, 26, C_CYAN);
    display.fillCircle(lx, ly + 10, 23, C_BG);
    display.fillCircle(rx, ry + 10, 23, C_BG);
    drawStarShape(80, ly - 22, 8 + starPulse, C_YELLOW);
    return true;
  }
  if (shape == EYE_DRM_LOOK_UP) {
    int floatY = (int)(sin(t / 400.0f) * 2.0f);
    display.fillRoundRect(lx - 26, ly - 29, 52, 56, 20, C_PINK);
    display.fillRoundRect(rx - 26, ry - 29, 52, 56, 20, C_PINK);
    display.fillCircle(lx + 2, ly - 13 + floatY, 14, C_PURPLE);
    display.fillCircle(rx + 2, ry - 13 + floatY, 14, C_PURPLE);
    display.fillCircle(lx - 2, ly - 17 + floatY, 5, C_WHITE);
    display.fillCircle(rx - 2, ry - 17 + floatY, 5, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_SOFT_OVAL) {
    display.fillRoundRect(lx - 25, ly - 26, 50, 52, 22, C_CYAN);
    display.fillRoundRect(rx - 25, ry - 26, 50, 52, 22, C_CYAN);
    display.fillCircle(lx + px, ly + py, 12, C_BG);
    display.fillCircle(rx + px, ry + py, 12, C_BG);
    display.fillCircle(lx - 5 + px, ly - 5 + py, 5, C_WHITE);
    display.fillCircle(rx - 5 + px, ry - 5 + py, 5, C_WHITE);
    display.fillEllipse(lx - 9, ly + 34, 13, 5, C_PINK);
    display.fillEllipse(rx + 9, ry + 34, 13, 5, C_PINK);
    return true;
  }
  if (shape == EYE_DRM_CLOUD_BROW) {
    int drift = (int)(sin(t / 450.0f) * 2.0f);
    display.fillRoundRect(lx - 25, ly - 21, 50, 46, 18, C_PINK);
    display.fillRoundRect(rx - 25, ry - 21, 50, 46, 18, C_PINK);
    display.fillCircle(lx + px, ly + py, 12, C_BG);
    display.fillCircle(rx + px, ry + py, 12, C_BG);
    display.drawCircle(lx, ly - 16 + drift, 26, C_CYAN);
    display.drawCircle(rx, ry - 16 + drift, 26, C_CYAN);
    display.fillRect(0, ly - 48, 160, 15, C_BG);
    return true;
  }
  if (shape == EYE_DRM_DIZZY_SWIRL) {
    int phase = (t / 120) % 6;
    uint16_t swCols[4] = { C_PINK, C_CYAN, C_YELLOW, C_PURPLE };
    int ci = 0;
    for (int r = 26 - phase; r >= 5; r -= 6) {
      uint16_t sc = swCols[(ci++) % 4];
      display.drawCircle(lx, ly, r, sc);
      display.drawCircle(rx, ry, r, sc);
    }
    return true;
  }
  if (shape == EYE_DRM_GENTLE_WINK) {
    int starPulse = (int)(sin(t / 240.0f) * 2.0f);
    display.fillCircle(lx, ly, 27, C_PURPLE);
    display.fillCircle(lx + px, ly + py, 14, C_BG);
    display.fillCircle(lx - 5 + px, ly - 6 + py, 5, C_WHITE);
    for (int tLine = -2; tLine <= 2; tLine++) display.drawCircle(rx, ry + 8 + tLine, 22, C_PINK);
    display.fillRect(rx - 28, ry + 9, 56, 26, C_BG);
    drawStarShape(rx + 18, ry - 18, 8 + starPulse, C_YELLOW);
    return true;
  }
  if (shape == EYE_DRM_DAZZLE) {
    int pulse = (int)(sin(t / 200.0f) * 2.0f);
    display.fillTriangle(lx, ly - 29 - pulse, lx + 25 + pulse, ly, lx, ly + 29 + pulse, C_CYAN);
    display.fillTriangle(lx, ly - 29 - pulse, lx - 25 - pulse, ly, lx, ly + 29 + pulse, C_CYAN);
    display.fillTriangle(rx, ry - 29 - pulse, rx + 25 + pulse, ry, rx, ry + 29 + pulse, C_CYAN);
    display.fillTriangle(rx, ry - 29 - pulse, rx - 25 - pulse, ry, rx, ry + 29 + pulse, C_CYAN);
    display.fillCircle(lx, ly, 10, C_PINK);
    display.fillCircle(rx, ry, 10, C_PINK);
    display.fillCircle(lx, ly, 5, C_WHITE);
    display.fillCircle(rx, ry, 5, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_DAYDREAM) {
    display.fillCircle(lx, ly, 26, C_PURPLE);
    display.fillCircle(rx, ry, 26, C_PURPLE);
    display.fillRect(lx - 29, ly - 28, 58, 23, C_BG);
    display.fillRect(rx - 29, ry - 28, 58, 23, C_BG);
    display.fillCircle(lx + px, ly + 7 + py, 10, C_CYAN);
    display.fillCircle(rx + px, ry + 7 + py, 10, C_CYAN);
    return true;
  }
// =========================================================================
// КОНЕЦ БЛОКА 7.1 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 7.2 ИЗ 25: МНОГОЦВЕТНЫЕ ГЛАЗА РОБОТА (40..49)
// =========================================================================
  // ================= 4: РОБОТ (40..49, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_BOT_LED_ROUND) {
    for (int r = 27; r <= 29; r++) { display.drawCircle(lx, ly, r, C_CYAN); display.drawCircle(rx, ry, r, C_CYAN); }
    display.fillCircle(lx + px, ly + py, 15, C_GREEN);
    display.fillCircle(rx + px, ry + py, 15, C_GREEN);
    display.fillCircle(lx + px, ly + py, 6, C_BG);
    display.fillCircle(rx + px, ry + py, 6, C_BG);
    return true;
  }
  if (shape == EYE_BOT_VISOR_BAR) {
    display.drawRoundRect(6, ly - 22, 148, 44, 12, C_CYAN);
    int beamX = 80 + (int)(sin(t / 220.0f) * 50);
    display.fillRoundRect(beamX - 18, ly - 15, 36, 30, 7, C_RED);
    display.fillRect(beamX - 4, ly - 10, 8, 20, C_YELLOW);
    return true;
  }
  if (shape == EYE_BOT_PIXEL_GRID) {
    for (int gx = -2; gx <= 2; gx++) {
      for (int gy = -2; gy <= 2; gy++) {
        if (abs(gx) == 2 && abs(gy) == 2) continue;
        uint16_t c = (abs(gx + px / 5) <= 0 && abs(gy + py / 5) <= 0) ? C_YELLOW : C_CYAN;
        display.fillRect(lx + gx * 10 - 4, ly + gy * 10 - 4, 8, 8, c);
        display.fillRect(rx + gx * 10 - 4, ry + gy * 10 - 4, 8, 8, c);
      }
    }
    return true;
  }
  if (shape == EYE_BOT_TARGET) {
    int pulse = (int)(sin(t / 220.0f) * 2.0f);
    display.drawCircle(lx, ly, 27, C_GREEN); display.drawCircle(lx, ly, 17 + pulse, C_CYAN); display.fillCircle(lx + px, ly + py, 8, C_RED);
    display.drawCircle(rx, ry, 27, C_GREEN); display.drawCircle(rx, ry, 17 + pulse, C_CYAN); display.fillCircle(rx + px, ry + py, 8, C_RED);
    return true;
  }
  if (shape == EYE_BOT_HAPPY_CARET) {
    int bounce = (int)(sin(t / 210.0f) * 2.0f);
    for (int tLine = -3; tLine <= 3; tLine++) {
      display.drawLine(lx - 24, ly + 13 + tLine + bounce, lx, ly - 15 + tLine + bounce, C_GREEN);
      display.drawLine(lx, ly - 15 + tLine + bounce, lx + 24, ly + 13 + tLine + bounce, C_GREEN);
      display.drawLine(rx - 24, ry + 13 + tLine + bounce, rx, ry - 15 + tLine + bounce, C_GREEN);
      display.drawLine(rx, ry - 15 + tLine + bounce, rx + 24, ry + 13 + tLine + bounce, C_GREEN);
    }
    return true;
  }
  if (shape == EYE_BOT_LOADING) {
    display.drawCircle(lx, ly, 26, C_BLUE); display.drawCircle(rx, ry, 26, C_BLUE);
    float ang = (t / 150.0f);
    for (int k = 0; k < 8; k++) {
      float a = ang + k * 0.7854f;
      int r = (k == 0) ? 5 : 3;
      uint16_t c = (k < 3) ? C_YELLOW : C_CYAN;
      display.fillCircle(lx + cos(a) * 17, ly + sin(a) * 17, r, c);
      display.fillCircle(rx + cos(a) * 17, ry + sin(a) * 17, r, c);
    }
    return true;
  }
  if (shape == EYE_BOT_CYBORG) {
    display.fillCircle(lx, ly, 26, C_CYAN); display.fillCircle(lx + px, ly + py, 11, C_BG);
    display.fillCircle(lx - 4 + px, ly - 4 + py, 4, C_WHITE);
    display.drawRoundRect(rx - 27, ry - 18, 54, 36, 7, C_ORANGE);
    display.fillRoundRect(rx - 21, ry - 6, 42, 12, 4, C_RED);
    display.fillCircle(rx + px, ry, 4, C_YELLOW);
    return true;
  }
  if (shape == EYE_BOT_SHIELD) {
    display.fillRoundRect(lx - 26, ly - 22, 52, 44, 6, C_BLUE);
    display.fillRoundRect(rx - 26, ry - 22, 52, 44, 6, C_BLUE);
    display.fillRoundRect(lx - 18, ly - 15, 36, 30, 3, C_BG);
    display.fillRoundRect(rx - 18, ry - 15, 36, 30, 3, C_BG);
    display.fillRect(lx - 10 + px, ly - 10 + py, 20, 20, C_CYAN);
    display.fillRect(rx - 10 + px, ry - 10 + py, 20, 20, C_CYAN);
    return true;
  }
  if (shape == EYE_BOT_EQUALIZER) {
    uint16_t eqCols[5] = { C_GREEN, C_CYAN, C_YELLOW, C_ORANGE, C_RED };
    for (int b = -2; b <= 2; b++) {
      int h1 = 10 + ((int)(abs(sin(t / 150.0f + b)) * 34));
      int h2 = 10 + ((int)(abs(cos(t / 150.0f + b)) * 34));
      display.fillRect(lx + b * 10 - 4, ly + 22 - h1, 7, h1, eqCols[b + 2]);
      display.fillRect(rx + b * 10 - 4, ry + 22 - h2, 7, h2, eqCols[4 - (b + 2)]);
    }
    return true;
  }
  if (shape == EYE_BOT_STANDBY) {
    int breathe = (int)(sin(t / 400.0f) * 2.0f);
    display.fillRoundRect(lx - 27, ly - 6 - breathe / 2, 54, 12 + breathe, 6, C_BLUE);
    display.fillRoundRect(rx - 27, ry - 6 - breathe / 2, 54, 12 + breathe, 6, C_BLUE);
    display.fillRoundRect(lx - 14, ly - 2, 28, 4, 2, C_YELLOW);
    display.fillRoundRect(rx - 14, ry - 2, 28, 4, 2, C_YELLOW);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 7.2 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 8.1 ИЗ 25: МНОГОЦВЕТНЫЕ ГЛАЗА ПРИНЦЕССЫ (50..59)
// =========================================================================
bool drawSpecialEyesPairPart4(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 5: ПРИНЦЕССА (50..59, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_PRN_LASHES) {
    display.fillCircle(lx, ly, 27, 0xF8B2);
    display.fillCircle(rx, ry, 27, 0xF8B2);
    display.fillCircle(lx + px, ly + py, 14, C_PURPLE);
    display.fillCircle(rx + px, ry + py, 14, C_PURPLE);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 6, C_WHITE);
    display.fillCircle(rx - 6 + px, ry - 6 + py, 6, C_WHITE);
    display.fillCircle(lx + 5 + px, ly + 6 + py, 3, C_CYAN);
    display.fillCircle(rx + 5 + px, ry + 6 + py, 3, C_CYAN);
    drawEyelashes(lx, ly, 26, 26, true, C_PINK);
    drawEyelashes(rx, ry, 26, 26, false, C_PINK);
    return true;
  }
  if (shape == EYE_PRN_CROWN) {
    int cBob = (int)(sin(t / 320.0f) * 2.0f);
    display.fillTriangle(54, 28 + cBob, 62, 14 + cBob, 72, 28 + cBob, C_YELLOW);
    display.fillTriangle(69, 28 + cBob, 80, 12 + cBob, 91, 28 + cBob, C_YELLOW);
    display.fillTriangle(88, 28 + cBob, 98, 14 + cBob, 106, 28 + cBob, C_YELLOW);
    display.fillRoundRect(54, 26 + cBob, 52, 6, 2, C_ORANGE);
    display.fillCircle(80, 20 + cBob, 2, C_RED);
    display.fillCircle(63, 22 + cBob, 2, C_CYAN);
    display.fillCircle(97, 22 + cBob, 2, C_GREEN);

    display.fillCircle(lx, ly + 6, 26, C_CYAN);
    display.fillCircle(rx, ry + 6, 26, C_CYAN);
    display.fillCircle(lx + px, ly + 6 + py, 13, C_BG);
    display.fillCircle(rx + px, ry + 6 + py, 13, C_BG);
    display.fillCircle(lx - 5 + px, ly - 1 + py, 5, C_WHITE);
    display.fillCircle(rx - 5 + px, ry - 1 + py, 5, C_WHITE);
    return true;
  }
  if (shape == EYE_PRN_HEART_BLUSH) {
    int hr = 24 + (int)(sin(t / 230.0f) * 2.0f);
    drawHeartShape(lx, ly - 4, hr, C_RED);
    drawHeartShape(rx, ry - 4, hr, C_RED);
    display.fillCircle(lx - 6, ly - 9, 4, C_WHITE);
    display.fillCircle(rx - 6, ry - 9, 4, C_WHITE);
    display.fillEllipse(lx - 9, ly + 31, 13, 5, C_PINK);
    display.fillEllipse(rx + 9, ry + 31, 13, 5, C_PINK);
    return true;
  }
  if (shape == EYE_PRN_DIAMOND) {
    int glint = (int)(sin(t / 220.0f) * 2.0f);
    display.fillTriangle(lx, ly - 28, lx + 24, ly, lx, ly + 28, C_CYAN);
    display.fillTriangle(lx, ly - 28, lx - 24, ly, lx, ly + 28, C_BLUE);
    display.fillTriangle(rx, ry - 28, rx + 24, ry, rx, ry + 28, C_CYAN);
    display.fillTriangle(rx, ry - 28, rx - 24, ry, rx, ry + 28, C_BLUE);
    display.fillCircle(lx, ly, 10, C_BG);
    display.fillCircle(rx, ry, 10, C_BG);
    display.fillCircle(lx - 3, ly - 3, 3 + glint, C_WHITE);
    display.fillCircle(rx - 3, ry - 3, 3 + glint, C_WHITE);
    return true;
  }
  if (shape == EYE_PRN_CUTE_WINK) {
    display.fillCircle(lx, ly, 27, C_PINK);
    display.fillCircle(lx + px, ly + py, 14, C_BG);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 5, C_WHITE);
    drawEyelashes(lx, ly, 26, 26, true, C_YELLOW);
    for (int tLine = -2; tLine <= 2; tLine++) display.drawCircle(rx, ry + 9 + tLine, 23, C_PINK);
    display.fillRect(rx - 28, ry + 10, 56, 26, C_BG);
    display.drawLine(rx + 19, ry - 4, rx + 29, ry - 11, C_YELLOW);
    display.drawLine(rx + 12, ry - 9, rx + 20, ry - 17, C_YELLOW);
    return true;
  }
  if (shape == EYE_PRN_BOW_EYES) {
    int bPulse = (int)(sin(t / 300.0f) * 2.0f);
    display.fillTriangle(80, 22, 62, 13 - bPulse, 62, 31 + bPulse, C_RED);
    display.fillTriangle(80, 22, 98, 13 - bPulse, 98, 31 + bPulse, C_RED);
    display.fillCircle(80, 22, 5, C_YELLOW);
    display.fillRoundRect(lx - 24, ly - 20, 48, 50, 18, 0xF8B2);
    display.fillRoundRect(rx - 24, ry - 20, 48, 50, 18, 0xF8B2);
    display.fillCircle(lx + px, ly + 4 + py, 13, C_BG);
    display.fillCircle(rx + px, ry + 4 + py, 13, C_BG);
    display.fillCircle(lx - 5 + px, ly - 2 + py, 5, C_WHITE);
    display.fillCircle(rx - 5 + px, ry - 2 + py, 5, C_WHITE);
    return true;
  }
  if (shape == EYE_PRN_PRINCESS_ARC) {
    for (int tLine = -2; tLine <= 2; tLine++) {
      display.drawCircle(lx, ly - 8 + tLine, 23, C_YELLOW);
      display.drawCircle(rx, ry - 8 + tLine, 23, C_YELLOW);
    }
    display.fillRect(0, ly - 35, 160, 28, C_BG);
    display.drawLine(lx - 18, ly + 8, lx - 25, ly + 17, C_PINK);
    display.drawLine(lx, ly + 15, lx, ly + 24, C_PINK);
    display.drawLine(rx + 18, ry + 8, rx + 25, ry + 17, C_PINK);
    display.drawLine(rx, ry + 15, rx, ry + 24, C_PINK);
    return true;
  }
  if (shape == EYE_PRN_ROYAL_GAZE) {
    display.fillRoundRect(lx - 25, ly - 22, 50, 46, 18, C_PURPLE);
    display.fillRoundRect(rx - 25, ry - 22, 50, 46, 18, C_PURPLE);
    display.fillRect(lx - 28, ly - 24, 56, 12, C_BG);
    display.fillRect(rx - 28, ry - 24, 56, 12, C_BG);
    display.fillCircle(lx + px, ly + 3 + py, 13, C_BG);
    display.fillCircle(rx + px, ry + 3 + py, 13, C_BG);
    display.fillCircle(lx - 5 + px, ly - 2 + py, 5, C_WHITE);
    display.fillCircle(rx - 5 + px, ry - 2 + py, 5, C_WHITE);
    display.drawLine(lx - 25, ly - 11, lx - 35, ly - 18, C_YELLOW);
    display.drawLine(rx + 25, ry - 11, rx + 35, ry - 18, C_YELLOW);
    return true;
  }
  if (shape == EYE_PRN_KISS) {
    int hFloat = (int)(sin(t / 240.0f) * 3.0f);
    display.fillCircle(lx, ly - 5, 26, 0xF8B2);
    display.fillCircle(lx + px, ly - 5 + py, 13, C_BG);
    display.fillCircle(lx - 5 + px, ly - 10 + py, 5, C_WHITE);
    for (int tLine = -2; tLine <= 2; tLine++) display.drawCircle(rx, ry + 6 + tLine, 22, 0xF8B2);
    display.fillRect(rx - 26, ry + 7, 52, 26, C_BG);
    drawHeartShape(80, 102 + hFloat, 10, C_RED);
    return true;
  }
  if (shape == EYE_PRN_STAR_LASH) {
    int sp = (int)(sin(t / 210.0f) * 2.0f);
    display.fillCircle(lx, ly, 27, C_CYAN);
    display.fillCircle(rx, ry, 27, C_CYAN);
    drawStarShape(lx + px, ly + py, 13 + sp, C_YELLOW);
    drawStarShape(rx + px, ry + py, 13 + sp, C_YELLOW);
    drawEyelashes(lx, ly, 26, 26, true, C_PINK);
    drawEyelashes(rx, ry, 26, 26, false, C_PINK);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 8.1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 8.2 ИЗ 25: МНОГОЦВЕТНЫЕ ГЛАЗА НИНДЗЯ-КОТА (60..69)
// =========================================================================
bool drawSpecialEyesPairPart5(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 6: НИНДЗЯ-КОТ (60..69, МНОГОЦВЕТНЫЕ) =================
  if (shape == EYE_NIN_MASK_SLIT) {
    display.drawRoundRect(4, ly - 22, 152, 44, 14, C_GRAY);
    display.drawRoundRect(5, ly - 21, 150, 42, 13, C_GRAY);
    display.fillTriangle(lx - 24, ly - 10, lx + 23, ly + 7, lx - 17, ly + 15, C_GREEN);
    display.fillTriangle(rx + 24, ry - 10, rx - 23, ry + 7, rx + 17, ry + 15, C_GREEN);
    display.fillCircle(lx + px / 2, ly + 3, 6, C_BG);
    display.fillCircle(rx + px / 2, ry + 3, 6, C_BG);
    display.fillCircle(lx + px / 2 - 2, ly + 1, 2, C_WHITE);
    display.fillCircle(rx + px / 2 - 2, ry + 1, 2, C_WHITE);
    return true;
  }
  if (shape == EYE_NIN_SHARINGAN) {
    display.fillCircle(lx, ly, 27, C_RED);
    display.fillCircle(rx, ry, 27, C_RED);
    display.drawCircle(lx, ly, 16, C_BG);
    display.drawCircle(rx, ry, 16, C_BG);
    display.fillCircle(lx, ly, 6, C_BG);
    display.fillCircle(rx, ry, 6, C_BG);
    float a0 = t / 200.0f;
    for (int k = 0; k < 3; k++) {
      float a = a0 + k * 2.0944f;
      display.fillCircle(lx + (int)roundf(cosf(a) * 16), ly + (int)roundf(sinf(a) * 16), 4, C_BG);
      display.fillCircle(rx + (int)roundf(cosf(a) * 16), ry + (int)roundf(sinf(a) * 16), 4, C_BG);
    }
    return true;
  }
  if (shape == EYE_NIN_STEALTH) {
    int scan = (int)(sin(t / 450.0f) * 8.0f);
    display.fillRoundRect(lx - 26, ly - 7, 52, 14, 5, C_CYAN);
    display.fillRoundRect(rx - 26, ry - 7, 52, 14, 5, C_CYAN);
    display.fillRect(lx - 3 + scan, ly - 7, 6, 14, C_BG);
    display.fillRect(rx - 3 + scan, ry - 7, 6, 14, C_BG);
    return true;
  }
  if (shape == EYE_NIN_SHURIKEN) {
    int spin = (int)(sin(t / 180.0f) * 2.0f);
    display.fillCircle(lx, ly, 27, C_GREEN);
    display.fillCircle(rx, ry, 27, C_GREEN);
    display.fillTriangle(lx, ly - 18, lx + 6, ly, lx - 6, ly, C_BG);
    display.fillTriangle(lx, ly + 18, lx + 6, ly, lx - 6, ly, C_BG);
    display.fillTriangle(lx - 18, ly + spin, lx, ly - 6, lx, ly + 6, C_BG);
    display.fillTriangle(lx + 18, ly - spin, lx, ly - 6, lx, ly + 6, C_BG);
    display.fillTriangle(rx, ry - 18, rx + 6, ry, rx - 6, ry, C_BG);
    display.fillTriangle(rx, ry + 18, rx + 6, ry, rx - 6, ry, C_BG);
    display.fillTriangle(rx - 18, ry + spin, rx, ry - 6, rx, ry + 6, C_BG);
    display.fillTriangle(rx + 18, ry - spin, rx, ry - 6, rx, ry + 6, C_BG);
    display.fillCircle(lx, ly, 3, C_YELLOW);
    display.fillCircle(rx, ry, 3, C_YELLOW);
    return true;
  }
  if (shape == EYE_NIN_BANDANA) {
    display.fillRect(4, 15, 152, 15, C_BLUE);
    display.fillRoundRect(52, 16, 56, 13, 3, C_LIGHT);
    display.drawLine(62, 22, 98, 22, C_BG);
    display.fillRoundRect(lx - 24, ly - 12, 48, 38, 13, C_GREEN);
    display.fillRoundRect(rx - 24, ry - 12, 48, 38, 13, C_GREEN);
    display.fillCircle(lx + px, ly + 6 + py, 10, C_BG);
    display.fillCircle(rx + px, ry + 6 + py, 10, C_BG);
    return true;
  }
  if (shape == EYE_NIN_FOCUS) {
    int slitW = 6 + (int)(sin(t / 280.0f) * 1.5f);
    display.fillRoundRect(lx - 25, ly - 26, 50, 50, 17, C_YELLOW);
    display.fillRoundRect(rx - 25, ry - 26, 50, 50, 17, C_YELLOW);
    display.fillRoundRect(lx - slitW / 2 + px, ly - 20, slitW, 38, 3, C_BG);
    display.fillRoundRect(rx - slitW / 2 + px, ry - 20, slitW, 38, 3, C_BG);
    drawCatMuzzle(80, 104, C_GREEN, true);
    return true;
  }
  if (shape == EYE_NIN_SHADOW_WINK) {
    display.fillTriangle(lx - 25, ly - 11, lx + 24, ly + 6, lx - 18, ly + 16, C_GREEN);
    display.fillCircle(lx + 3, ly + 3, 6, C_BG);
    for (int tLine = -2; tLine <= 2; tLine++) {
      display.drawLine(rx - 24, ry + 8 + tLine, rx, ry - 9 + tLine, C_CYAN);
      display.drawLine(rx, ry - 9 + tLine, rx + 24, ry + 8 + tLine, C_CYAN);
    }
    return true;
  }
  if (shape == EYE_NIN_DRAGON) {
    int firePulse = (int)(sin(t / 220.0f) * 2.0f);
    display.fillTriangle(lx - 26, ly - 15, lx + 25, ly + 7, lx - 19, ly + 22 + firePulse, C_ORANGE);
    display.fillTriangle(rx + 26, ry - 15, rx - 25, ry + 7, rx + 19, ry + 22 + firePulse, C_ORANGE);
    display.fillRoundRect(lx - 3, ly - 11, 6, 24, 3, C_RED);
    display.fillRoundRect(rx - 3, ry - 11, 6, 24, 3, C_RED);
    return true;
  }
  if (shape == EYE_NIN_STRIKE) {
    display.fillRoundRect(lx - 25, ly - 18, 50, 36, 10, C_GREEN);
    display.fillRoundRect(rx - 25, ry - 18, 50, 36, 10, C_GREEN);
    display.fillTriangle(lx - 28, ly - 20, lx + 28, ly - 20, lx + 28, ly + 4, C_BG);
    display.fillTriangle(rx - 28, ry - 20, rx + 28, ry - 20, rx - 28, ry + 4, C_BG);
    int slashOff = (int)((t / 15) % 12) - 6;
    display.drawLine(12 + slashOff, 108, 148 + slashOff, 20, C_YELLOW);
    return true;
  }
  if (shape == EYE_NIN_ZEN) {
    int zenPulse = (int)(sin(t / 350.0f) * 2.0f);
    for (int tLine = -2; tLine <= 2; tLine++) {
      display.drawLine(lx - 25, ly + tLine, lx + 25, ly + tLine, C_CYAN);
      display.drawLine(rx - 25, ry + tLine, rx + 25, ry + tLine, C_CYAN);
    }
    display.drawCircle(80, 26, 8 + zenPulse, C_GREEN);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 8.2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 9.1 ИЗ 25: МНОГОЦВЕТНЫЕ МОРДОЧКИ МУЛЬТЯШЕК (70..74)
// =========================================================================
bool drawSpecialEyesPairPart6_CartoonsA(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.55f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.55f);
  bool blink = (leftEye.blinkFactor > 0.65f);

  // 70: ПИКАЧУ (с искрами на щёчках)
  if (shape == EYE_TOON_PIKACHU) {
    display.fillScreen(C_YELLOW);
    if (blink) {
      display.fillRoundRect(lx - 20, ly - 5, 40, 4, 2, C_BG);
      display.fillRoundRect(rx - 20, ry - 5, 40, 4, 2, C_BG);
    } else {
      display.fillCircle(lx, ly - 4, 21, C_BG);
      display.fillCircle(rx, ry - 4, 21, C_BG);
      display.fillCircle(lx - 6 + px / 2, ly - 10 + py / 2, 7, C_WHITE);
      display.fillCircle(rx - 6 + px / 2, ry - 10 + py / 2, 7, C_WHITE);
    }
    int spark = ((t / 180) % 2 == 0) ? 2 : 0;
    display.fillCircle(20, 86, 14 + spark, C_RED);
    display.fillCircle(140, 86, 14 + spark, C_RED);
    display.fillTriangle(76, 73, 84, 73, 80, 77, C_BG);
    for (int w = -1; w <= 1; w++) {
      display.drawLine(62, 87 + w, 71, 93 + w, C_BG);
      display.drawLine(71, 93 + w, 80, 86 + w, C_BG);
      display.drawLine(80, 86 + w, 89, 93 + w, C_BG);
      display.drawLine(89, 93 + w, 98, 87 + w, C_BG);
    }
    return true;
  }

  // 71: КРОШ (шевелящиеся ушки ниже 12px и зубки)
  if (shape == EYE_TOON_KROSH) {
    display.fillScreen(C_CYAN);
    int earWig = (int)(sinf(t / 280.0f) * 3.0f);
    display.fillRoundRect(52 + earWig, 13, 20, 22, 8, C_BLUE);
    display.fillRoundRect(88 - earWig, 13, 20, 22, 8, C_BLUE);
    if (blink) {
      display.fillRoundRect(lx - 21, ly - 3, 42, 4, 2, C_BG);
      display.fillRoundRect(rx - 21, ry - 3, 42, 4, 2, C_BG);
    } else {
      display.fillCircle(lx, ly - 2, 23, C_WHITE);
      display.fillCircle(rx, ry - 2, 23, C_WHITE);
      display.drawCircle(lx, ly - 2, 23, C_BG);
      display.drawCircle(rx, ry - 2, 23, C_BG);
      display.fillCircle(lx + 5 + px, ly - 2 + py, 9, C_BG);
      display.fillCircle(rx - 5 + px, ry - 2 + py, 9, C_BG);
      display.fillCircle(lx + 2 + px, ly - 5 + py, 3, C_WHITE);
      display.fillCircle(rx - 8 + px, ry - 5 + py, 3, C_WHITE);
    }
    display.fillCircle(80, 77, 7, C_PINK);
    for (int w = -1; w <= 1; w++) {
      display.drawLine(56, 87 + w, 80, 95 + w, C_BG);
      display.drawLine(80, 95 + w, 104, 87 + w, C_BG);
    }
    display.fillRect(69, 92, 10, 12, C_WHITE);
    display.fillRect(81, 92, 10, 12, C_WHITE);
    display.drawRect(69, 92, 10, 12, C_BG);
    display.drawRect(81, 92, 10, 12, C_BG);
    return true;
  }

  // 72: ГУБКА БОБ (живые реснички и румянец)
  if (shape == EYE_TOON_SPONGEBOB) {
    display.fillScreen(C_YELLOW);
    display.fillCircle(16, 24, 6, C_ORANGE);
    display.fillCircle(142, 28, 7, C_ORANGE);
    display.fillCircle(18, 110, 6, C_ORANGE);
    int lashBob = blink ? 5 : 0;
    for (int k = -1; k <= 1; k++) {
      display.fillRect(lx + k * 11 - 2, ly - 35 + lashBob, 4, 11 - lashBob, C_BG);
      display.fillRect(rx + k * 11 - 2, ry - 35 + lashBob, 4, 11 - lashBob, C_BG);
    }
    if (blink) {
      display.fillRoundRect(lx - 22, ly - 6, 44, 4, 2, C_BG);
      display.fillRoundRect(rx - 22, ry - 6, 44, 4, 2, C_BG);
    } else {
      display.fillCircle(lx, ly - 5, 23, C_WHITE);
      display.fillCircle(rx, ry - 5, 23, C_WHITE);
      display.drawCircle(lx, ly - 5, 23, C_BG);
      display.drawCircle(rx, ry - 5, 23, C_BG);
      display.fillCircle(lx + px, ly - 5 + py, 11, C_CYAN);
      display.fillCircle(rx + px, ry - 5 + py, 11, C_CYAN);
      display.fillCircle(lx + px, ly - 5 + py, 6, C_BG);
      display.fillCircle(rx + px, ry - 5 + py, 6, C_BG);
      display.fillCircle(lx - 3 + px, ly - 8 + py, 3, C_WHITE);
      display.fillCircle(rx - 3 + px, ry - 8 + py, 3, C_WHITE);
    }
    display.fillRoundRect(74, 70, 12, 15, 5, C_ORANGE);
    display.drawRoundRect(74, 70, 12, 15, 5, C_BG);
    for (int w = -1; w <= 1; w++) {
      display.drawLine(46, 89 + w, 80, 98 + w, C_BG);
      display.drawLine(80, 98 + w, 114, 89 + w, C_BG);
    }
    display.fillRect(67, 94, 11, 12, C_WHITE);
    display.fillRect(82, 94, 11, 12, C_WHITE);
    display.drawRect(67, 94, 11, 12, C_BG);
    display.drawRect(82, 94, 11, 12, C_BG);
    return true;
  }

  // 73: МИНЬОН (моноочко с живой улыбкой)
  if (shape == EYE_TOON_MINION) {
    display.fillScreen(C_YELLOW);
    int ey = (ly + ry) / 2 - 6;
    display.fillRect(0, ey - 8, 160, 16, C_BG);
    display.fillCircle(80, ey, 36, C_LIGHT);
    display.drawCircle(80, ey, 36, C_GRAY);
    if (blink) {
      display.fillCircle(80, ey, 28, C_YELLOW);
      display.fillRect(54, ey - 3, 52, 5, C_BG);
    } else {
      display.fillCircle(80, ey, 28, C_WHITE);
      display.drawCircle(80, ey, 28, C_BG);
      display.fillCircle(80 + px, ey + py, 14, 0x8A22);
      display.fillCircle(80 + px, ey + py, 7, C_BG);
      display.fillCircle(75 + px, ey - 5 + py, 4, C_WHITE);
    }
    int grin = (int)(sinf(t / 340.0f) * 2.0f);
    for (int w = -1; w <= 1; w++) {
      display.drawLine(56, 105 + w, 80, 113 + grin + w, C_BG);
      display.drawLine(80, 113 + grin + w, 104, 105 + w, C_BG);
    }
    return true;
  }

  // 74: СТИЧ (шевелящийся нос и широкая улыбка)
  if (shape == EYE_TOON_STITCH) {
    display.fillScreen(C_BLUE);
    display.fillCircle(lx, ly - 3, 27, C_CYAN);
    display.fillCircle(rx, ry - 3, 27, C_CYAN);
    if (blink) {
      display.fillRoundRect(lx - 20, ly - 5, 40, 4, 2, C_BG);
      display.fillRoundRect(rx - 20, ry - 5, 40, 4, 2, C_BG);
    } else {
      display.fillCircle(lx, ly - 3, 20, C_BG);
      display.fillCircle(rx, ry - 3, 20, C_BG);
      display.fillCircle(lx - 6 + px / 2, ly - 9 + py / 2, 6, C_WHITE);
      display.fillCircle(rx - 6 + px / 2, ry - 9 + py / 2, 6, C_WHITE);
    }
    int noseBob = (int)(sinf(t / 290.0f) * 2.0f);
    display.fillRoundRect(63, 70 + noseBob, 34, 22, 10, 0x0015);
    display.fillEllipse(75, 76 + noseBob, 6, 3, C_CYAN);
    for (int w = -1; w <= 1; w++) {
      display.drawLine(44, 101 + w, 80, 111 + w, C_BG);
      display.drawLine(80, 111 + w, 116, 101 + w, C_BG);
    }
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 9.1 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 9.2 ИЗ 25: МНОГОЦВЕТНЫЕ МОРДОЧКИ МУЛЬТЯШЕК (75..79)
// =========================================================================
bool drawSpecialEyesPairPart6_CartoonsB(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.55f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.55f);
  bool blink = (leftEye.blinkFactor > 0.65f);

  // 75: СОНИК (покачивание мордочки и ухмылка)
  if (shape == EYE_TOON_SONIC) {
    display.fillScreen(C_BLUE);
    int bob = (int)(sinf(t / 300.0f) * 2.0f);
    display.fillRoundRect(14, 30 + bob, 64, 48, 20, C_WHITE);
    display.fillRoundRect(82, 30 + bob, 64, 48, 20, C_WHITE);
    display.fillRect(64, 44 + bob, 32, 30, C_WHITE);
    display.fillTriangle(58, 28 + bob, 102, 28 + bob, 80, 46 + bob, C_BLUE);
    if (blink) {
      display.fillRoundRect(40, 52 + bob, 30, 4, 2, C_BG);
      display.fillRoundRect(90, 52 + bob, 30, 4, 2, C_BG);
    } else {
      display.fillRoundRect(50 + px / 2, 41 + py / 2 + bob, 16, 27, 7, C_GREEN);
      display.fillRoundRect(94 + px / 2, 41 + py / 2 + bob, 16, 27, 7, C_GREEN);
      display.fillRoundRect(54 + px / 2, 46 + py / 2 + bob, 9, 18, 4, C_BG);
      display.fillRoundRect(98 + px / 2, 46 + py / 2 + bob, 9, 18, 4, C_BG);
      display.fillCircle(52 + px / 2, 49 + py / 2 + bob, 3, C_WHITE);
      display.fillCircle(96 + px / 2, 49 + py / 2 + bob, 3, C_WHITE);
    }
    display.fillRoundRect(24, 78, 112, 42, 20, 0xFDB6);
    display.fillEllipse(80, 81, 10, 6, C_BG);
    int smirk = (int)(sinf(t / 280.0f) * 2.0f);
    for (int w = -1; w <= 1; w++) {
      display.drawLine(52, 98 + w, 90, 100 + w, C_BG);
      display.drawLine(90, 100 + w, 110, 92 + smirk + w, C_BG);
    }
    return true;
  }

  // 76: ЧЕЛОВЕК-ПАУК (живое прищуривание линз и паутина)
  if (shape == EYE_TOON_SPIDERMAN) {
    display.fillScreen(C_RED);
    display.drawLine(80, 12, 80, 127, C_BG);
    display.drawLine(0, 68, 160, 68, C_BG);
    display.drawLine(0, 12, 160, 127, C_BG);
    display.drawLine(160, 12, 0, 127, C_BG);
    display.drawCircle(80, 68, 34, C_BG);
    display.drawCircle(80, 68, 62, C_BG);
    int squint = blink ? 13 : (int)(sinf(t / 350.0f) * 4.0f);
    display.fillTriangle(12, 48 + squint, 71, 64, 36, 94 - squint / 2, C_BG);
    display.fillTriangle(148, 48 + squint, 89, 64, 124, 94 - squint / 2, C_BG);
    display.fillTriangle(18, 53 + squint, 64, 66, 38, 87 - squint / 2, C_WHITE);
    display.fillTriangle(142, 53 + squint, 96, 66, 122, 87 - squint / 2, C_WHITE);
    return true;
  }

  // 77: БЕНДЕР (плавающий визор и зубы)
  if (shape == EYE_TOON_BENDER) {
    display.fillScreen(C_LIGHT);
    int vy = (ly + ry) / 2 - 14;
    display.fillRoundRect(12, vy - 24, 136, 48, 20, C_BG);
    display.drawRoundRect(9, vy - 27, 142, 54, 22, C_GRAY);
    if (blink) {
      display.fillRect(lx - 19, vy - 2, 38, 4, C_YELLOW);
      display.fillRect(rx - 19, vy - 2, 38, 4, C_YELLOW);
    } else {
      display.fillCircle(lx, vy, 20, C_YELLOW);
      display.fillCircle(rx, vy, 20, C_YELLOW);
      display.fillRect(lx - 5 + px, vy - 5 + py, 10, 10, C_BG);
      display.fillRect(rx - 5 + px, vy - 5 + py, 10, 10, C_BG);
    }
    display.fillRoundRect(24, 86, 112, 30, 12, C_WHITE);
    display.drawRoundRect(24, 86, 112, 30, 12, C_BG);
    display.fillRect(24, 100, 112, 3, C_BG);
    for (int x = 46; x <= 114; x += 22) display.fillRect(x, 86, 3, 30, C_BG);
    return true;
  }

  // 78: КОТ САЙМОНА (живые усы и большие белые глаза)
  if (shape == EYE_TOON_SIMONSCAT) {
    if (blink) {
      display.fillRoundRect(lx - 26, ly - 6, 52, 4, 2, C_WHITE);
      display.fillRoundRect(rx - 26, ry - 6, 52, 4, 2, C_WHITE);
    } else {
      display.fillCircle(lx, ly - 4, 27, C_WHITE);
      display.fillCircle(rx, ry - 4, 27, C_WHITE);
      display.fillCircle(lx + px, ly - 4 + py, 5, C_BG);
      display.fillCircle(rx + px, ry - 4 + py, 5, C_BG);
    }
    drawCatMuzzle(80, 98, C_WHITE, true);
    return true;
  }

  // 79: ТОТОРО (шевелящиеся усы и улыбка)
  if (shape == EYE_TOON_TOTORO) {
    display.fillScreen(C_GRAY);
    if (blink) {
      display.fillRoundRect(lx - 18, ly - 9, 36, 4, 2, C_BG);
      display.fillRoundRect(rx - 18, ry - 9, 36, 4, 2, C_BG);
    } else {
      display.fillCircle(lx, ly - 8, 19, C_WHITE);
      display.fillCircle(rx, ry - 8, 19, C_WHITE);
      display.fillCircle(lx + px, ly - 8 + py, 7, C_BG);
      display.fillCircle(rx + px, ry - 8 + py, 7, C_BG);
      display.fillCircle(lx - 3 + px, ly - 10 + py, 3, C_WHITE);
      display.fillCircle(rx - 3 + px, ry - 10 + py, 3, C_WHITE);
    }
    int wWave = (int)(sinf(t / 360.0f) * 2.0f);
    display.drawLine(6, 66, 28, 70 + wWave, C_BG);
    display.drawLine(6, 75, 28, 74 - wWave, C_BG);
    display.drawLine(154, 66, 132, 70 + wWave, C_BG);
    display.drawLine(154, 75, 132, 74 - wWave, C_BG);
    display.fillEllipse(80, 66, 11, 5, C_BG);
    display.fillRoundRect(26, 82, 108, 28, 13, C_WHITE);
    display.drawRoundRect(26, 82, 108, 28, 13, C_BG);
    display.fillRect(26, 95, 108, 2, C_BG);
    for (int x = 44; x <= 116; x += 18) display.fillRect(x, 82, 2, 28, C_BG);
    return true;
  }

  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 9.2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 10.1 ИЗ 25: МНОГОЦВЕТНЫЕ МОРДОЧКИ АНИМЕ (80..89, РАЗНОГО ПОЛА)
// =========================================================================
void drawAnimeMuzzleAndBlush(uint16_t blushCol, uint16_t mouthCol, bool catMouth) {
  display.fillEllipse(23, 94, 14, 6, blushCol);
  display.fillEllipse(137, 94, 14, 6, blushCol);
  display.drawLine(17, 92, 22, 96, C_WHITE);
  display.drawLine(25, 92, 30, 96, C_WHITE);
  display.drawLine(130, 92, 135, 96, C_WHITE);
  display.drawLine(138, 92, 143, 96, C_WHITE);

  if (catMouth) {
    display.drawCircle(74, 103, 6, mouthCol);
    display.drawCircle(86, 103, 6, mouthCol);
    display.fillRect(67, 97, 26, 6, C_BG);
  } else {
    display.drawCircle(80, 101, 7, mouthCol);
    display.fillRect(71, 93, 18, 8, C_BG);
  }
}

bool drawSpecialEyesPairPart7_Anime(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.55f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.55f);

  // 80: КАВАЙНЫЕ ИСКОРКИ (KIRA-KIRA — мерцающие звёзды в глазах)
  if (shape == EYE_ANI_KIRAKIRA) {
    int sp = (int)(sinf(t / 220.0f) * 2.0f);
    display.fillRoundRect(lx - 26, ly - 28, 52, 52, 20, C_PURPLE);
    display.fillRoundRect(rx - 26, ry - 28, 52, 52, 20, C_PURPLE);
    display.fillRoundRect(lx - 21, ly - 21, 42, 40, 16, C_CYAN);
    display.fillRoundRect(rx - 21, ry - 21, 42, 40, 16, C_CYAN);
    display.fillCircle(lx + px, ly + py, 11, C_BG);
    display.fillCircle(rx + px, ry + py, 11, C_BG);
    drawStarShape(lx - 8 + px, ly - 9 + py, 7 + sp, C_WHITE);
    drawStarShape(rx - 8 + px, ry - 9 + py, 7 + sp, C_WHITE);
    display.fillCircle(lx + 8 + px, ly + 8 + py, 4, C_WHITE);
    display.fillCircle(rx + 8 + px, ry + 8 + py, 4, C_WHITE);
    drawEyelashes(lx, ly - 3, 25, 24, true, 0xF8B2);
    drawEyelashes(rx, ry - 3, 25, 24, false, 0xF8B2);
    drawAnimeMuzzleAndBlush(C_PINK, 0xF8B2, true);
    return true;
  }

  // 81: НЕКО-ТЯН (шевелящиеся розовые ушки ниже 12px)
  if (shape == EYE_ANI_NEKO) {
    int earBob = (int)(sinf(t / 260.0f) * 2.0f);
    display.fillTriangle(14, 34, 28 + earBob, 13, 50, 30, C_PINK);
    display.fillTriangle(20, 31, 29 + earBob, 18, 42, 29, C_YELLOW);
    display.fillTriangle(146, 34, 132 - earBob, 13, 110, 30, C_PINK);
    display.fillTriangle(140, 31, 131 - earBob, 18, 118, 29, C_YELLOW);

    display.fillRoundRect(lx - 25, ly - 23, 50, 48, 19, 0xF8B2);
    display.fillRoundRect(rx - 25, ry - 23, 50, 48, 19, 0xF8B2);
    display.fillRoundRect(lx - 7 + px, ly - 15 + py, 14, 32, 7, C_YELLOW);
    display.fillRoundRect(rx - 7 + px, ry - 15 + py, 14, 32, 7, C_YELLOW);
    display.fillCircle(lx - 8 + px, ly - 8 + py, 5, C_WHITE);
    display.fillCircle(rx - 8 + px, ry - 8 + py, 5, C_WHITE);
    drawAnimeMuzzleAndBlush(C_RED, C_PINK, true);
    return true;
  }

  // 82: ЦУНДЕРЕ (шевелящиеся хмурые бровки)
  if (shape == EYE_ANI_TSUNDERE) {
    int brow = (int)(sinf(t / 240.0f) * 2.0f);
    display.fillRoundRect(lx - 26, ly - 14, 52, 30, 11, C_PINK);
    display.fillRoundRect(rx - 26, ry - 14, 52, 30, 11, C_PINK);
    display.fillCircle(lx + px, ly + py, 10, C_PURPLE);
    display.fillCircle(rx + px, ry + py, 10, C_PURPLE);
    display.fillCircle(lx - 4 + px, ly - 4 + py, 4, C_WHITE);
    display.fillCircle(rx - 4 + px, ry - 4 + py, 4, C_WHITE);
    for (int b = 0; b < 3; b++) {
      display.drawLine(lx - 24, ly - 24 + b + brow, lx + 24, ly - 15 + b, C_YELLOW);
      display.drawLine(rx - 24, ry - 15 + b, rx + 24, ry - 24 + b + brow, C_YELLOW);
    }
    drawAnimeMuzzleAndBlush(C_RED, C_YELLOW, false);
    return true;
  }

  // 83: СЕЙЛОР-ЛУНА (мерцающий полумесяц на лбу)
  if (shape == EYE_ANI_SAILOR) {
    int moonGlow = ((t / 280) % 2 == 0) ? 1 : 0;
    display.fillCircle(80, 22, 9 + moonGlow, C_YELLOW);
    display.fillCircle(80, 19, 7 + moonGlow, C_BG);
    display.fillCircle(lx, ly + 3, 26, C_BLUE);
    display.fillCircle(rx, ry + 3, 26, C_BLUE);
    display.fillCircle(lx + px, ly + 3 + py, 15, C_CYAN);
    display.fillCircle(rx + px, ry + 3 + py, 15, C_CYAN);
    drawStarShape(lx - 6 + px, ly - 4 + py, 7, C_WHITE);
    drawStarShape(rx - 6 + px, ry - 4 + py, 7, C_WHITE);
    drawEyelashes(lx, ly + 3, 25, 24, true, C_YELLOW);
    drawEyelashes(rx, ry + 3, 25, 24, false, C_YELLOW);
    drawAnimeMuzzleAndBlush(C_PINK, C_WHITE, false);
    return true;
  }

  // 84: ЗВЁЗДНЫЙ ВОСТОРГ (пульсирующие золотые звёзды)
  if (shape == EYE_ANI_STARJOY) {
    int p = (int)(sinf(t / 190.0f) * 2.0f);
    drawStarShape(lx, ly - 3, 27 + p, C_YELLOW);
    drawStarShape(rx, ry - 3, 27 + p, C_YELLOW);
    drawStarShape(lx, ly - 3, 13, C_PINK);
    drawStarShape(rx, ry - 3, 13, C_PINK);
    drawStarShape(lx, ly - 3, 6, C_WHITE);
    drawStarShape(rx, ry - 3, 6, C_WHITE);
    drawAnimeMuzzleAndBlush(C_PINK, C_YELLOW, true);
    return true;
  }

  // 85: СОННАЯ СОНЯ (надувающийся пузырь сна)
  if (shape == EYE_ANI_SLEEPY) {
    display.fillRoundRect(lx - 26, ly - 19, 52, 38, 17, C_PURPLE);
    display.fillRoundRect(rx - 26, ry - 19, 52, 38, 17, C_PURPLE);
    display.fillRect(lx - 28, ly - 21, 56, 20, C_BG);
    display.fillRect(rx - 28, ry - 21, 56, 20, C_BG);
    display.fillRoundRect(lx - 26, ly - 2, 52, 4, 2, 0xF8B2);
    display.fillRoundRect(rx - 26, ry - 2, 52, 4, 2, 0xF8B2);
    int bubR = 7 + abs((int)(sinf(t / 450.0f) * 5.0f));
    display.drawCircle(100, 98, bubR, C_CYAN);
    display.fillCircle(98, 96, 2, C_WHITE);
    drawAnimeMuzzleAndBlush(C_PINK, 0xF8B2, false);
    return true;
  }

  // 86: КУДЕРЕ (мерцающие кристальные блики)
  if (shape == EYE_ANI_KUUDERE) {
    int glint = ((t / 300) % 2 == 0) ? 1 : 0;
    display.fillRoundRect(lx - 26, ly - 23, 52, 46, 18, C_CYAN);
    display.fillRoundRect(rx - 26, ry - 23, 52, 46, 18, C_CYAN);
    display.fillCircle(lx + px, ly + py, 13, C_BLUE);
    display.fillCircle(rx + px, ry + py, 13, C_BLUE);
    display.fillCircle(lx - 6 + px, ly - 6 + py, 6 + glint, C_WHITE);
    display.fillCircle(rx - 6 + px, ry - 6 + py, 6 + glint, C_WHITE);
    display.fillCircle(lx + 6 + px, ly + 6 + py, 3, C_WHITE);
    display.fillCircle(rx + 6 + px, ry + 6 + py, 3, C_WHITE);
    display.drawFastHLine(70, 102, 20, C_CYAN);
    display.drawFastHLine(70, 103, 20, C_CYAN);
    return true;
  }

  // 87: ДОКИ-ДОКИ (пульсирующие алые сердца)
  if (shape == EYE_ANI_DOKIDOKI) {
    int hr = 24 + (int)(sinf(t / 210.0f) * 3.0f);
    drawHeartShape(lx, ly - 4, hr, C_RED);
    drawHeartShape(rx, ry - 4, hr, C_RED);
    drawHeartShape(lx, ly - 4, 11, C_PINK);
    drawHeartShape(rx, ry - 4, 11, C_PINK);
    display.fillCircle(lx - 7, ly - 9, 4, C_WHITE);
    display.fillCircle(rx - 7, ry - 9, 4, C_WHITE);
    drawAnimeMuzzleAndBlush(C_PINK, C_RED, true);
    return true;
  }

  // 88: СМУЩЁННАЯ (УВУ >_< с бегущей капелькой)
  if (shape == EYE_ANI_UWU_SHY) {
    for (int k = -2; k <= 2; k++) {
      display.drawLine(lx - 21, ly - 13 + k, lx + 17, ly + k, 0xF8B2);
      display.drawLine(lx + 17, ly + k, lx - 21, ly + 13 + k, 0xF8B2);
      display.drawLine(rx + 21, ry - 13 + k, rx - 17, ry + k, 0xF8B2);
      display.drawLine(rx - 17, ry + k, rx + 21, ry + 13 + k, 0xF8B2);
    }
    int dropY = 26 + ((t / 40) % 14);
    display.fillCircle(144, dropY, 4, C_CYAN);
    display.fillTriangle(140, dropY, 148, dropY, 144, dropY - 8, C_CYAN);
    drawAnimeMuzzleAndBlush(C_RED, C_PINK, true);
    return true;
  }

  // 89: АЙДОЛ-ЗВЕЗДА (пульсирующая заколка-звезда)
  if (shape == EYE_ANI_IDOL_WINK) {
    int sp = (int)(sinf(t / 210.0f) * 2.0f);
    drawStarShape(22, 24, 10 + sp, C_YELLOW);
    display.fillCircle(lx, ly, 26, C_GREEN);
    display.fillCircle(lx + px, ly + py, 13, C_BG);
    drawStarShape(lx - 6 + px, ly - 6 + py, 7, C_WHITE);
    drawEyelashes(lx, ly, 25, 24, true, C_PINK);
    for (int tLine = -2; tLine <= 2; tLine++) display.drawCircle(rx, ry + 8 + tLine, 22, C_PINK);
    display.fillRect(rx - 26, ry + 9, 52, 24, C_BG);
    drawAnimeMuzzleAndBlush(C_PINK, C_YELLOW, true);
    return true;
  }

  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 10.1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 10.2А ИЗ 25: ХАРАКТЕР «КОСМИК» (90..99)
// =========================================================================
bool drawSpecialEyesPairPart8_Alien(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.55f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.55f);
  int cy = (ly + ry) / 2;

  // 90: ЗВЁЗДНЫЙ ЦИКЛОП
  if (shape == EYE_ALI_CYCLOPS) {
    display.fillCircle(80, cy + 4, 34, C_CYAN);
    display.drawCircle(80, cy + 4, 36, C_YELLOW);
    display.fillCircle(80 + px, cy + 4 + py, 16, C_BLUE);
    display.fillCircle(80 + px, cy + 4 + py, 8, C_BG);
    display.fillCircle(74 + px, cy - 2 + py, 4, C_WHITE);
    float a = t / 300.0f;
    display.fillCircle(80 + (int)roundf(cosf(a) * 44), cy + 4 + (int)roundf(sinf(a) * 14), 4, C_ORANGE);
    return true;
  }

  // 91: ТРЁХГЛАЗЫЙ ДЗЕН
  if (shape == EYE_ALI_THREE_EYES) {
    display.fillCircle(lx, ly + 8, 22, C_GREEN);
    display.fillCircle(rx, ry + 8, 22, C_GREEN);
    display.fillCircle(lx + px, ly + 8 + py, 10, C_BG);
    display.fillCircle(rx + px, ry + 8 + py, 10, C_BG);
    display.fillCircle(lx - 4 + px, ly + 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 4 + px, ry + 4 + py, 3, C_WHITE);
    int thirdOpen = 6 + (int)(sinf(t / 350.0f) * 5.0f);
    display.fillEllipse(80, 26, 15, max(2, thirdOpen), C_YELLOW);
    if (thirdOpen > 4) display.fillCircle(80 + px / 2, 26, 4, C_PURPLE);
    return true;
  }

  // 92: СВЕТЯЩИЕСЯ АНТЕННЫ-УСИКИ
  if (shape == EYE_ALI_ANTENNA) {
    int sway = (int)(sinf(t / 260.0f) * 4.0f);
    display.drawLine(lx, ly - 16, lx - 10 + sway, 17, C_GREEN);
    display.drawLine(rx, ry - 16, rx + 10 - sway, 17, C_GREEN);
    display.fillCircle(lx - 10 + sway, 17, 5, ((t / 250) % 2 == 0) ? C_PINK : C_YELLOW);
    display.fillCircle(rx + 10 - sway, 17, 5, ((t / 250) % 2 == 0) ? C_CYAN : C_ORANGE);
    display.fillRoundRect(lx - 24, ly - 14, 48, 42, 18, C_PURPLE);
    display.fillRoundRect(rx - 24, ry - 14, 48, 42, 18, C_PURPLE);
    display.fillCircle(lx + px, ly + 7 + py, 11, C_CYAN);
    display.fillCircle(rx + px, ry + 7 + py, 11, C_CYAN);
    display.fillCircle(lx - 4 + px, ly + 3 + py, 4, C_WHITE);
    display.fillCircle(rx - 4 + px, ry + 3 + py, 4, C_WHITE);
    return true;
  }

  // 93: ГАЛАКТИЧЕСКАЯ ТУМАННОСТЬ
  if (shape == EYE_ALI_GALAXY) {
    display.fillCircle(lx, ly, 27, 0x1084);
    display.fillCircle(rx, ry, 27, 0x1084);
    display.drawCircle(lx, ly, 27, C_PURPLE);
    display.drawCircle(rx, ry, 27, C_PURPLE);
    float a0 = t / 280.0f;
    uint16_t gCols[4] = { C_CYAN, C_YELLOW, C_PINK, C_WHITE };
    for (int k = 0; k < 4; k++) {
      float a = a0 + k * 1.5708f;
      display.fillCircle(lx + (int)roundf(cosf(a) * 14), ly + (int)roundf(sinf(a) * 14), 3, gCols[k]);
      display.fillCircle(rx + (int)roundf(cosf(-a) * 14), ry + (int)roundf(sinf(-a) * 14), 3, gCols[k]);
    }
    display.fillCircle(lx, ly, 5, C_ORANGE);
    display.fillCircle(rx, ry, 5, C_ORANGE);
    return true;
  }

  // 94: КОСМИЧЕСКИЙ ШЛЕМ
  if (shape == EYE_ALI_HELMET) {
    display.drawRoundRect(10, 18, 140, 98, 28, C_CYAN);
    display.drawRoundRect(12, 20, 136, 94, 26, C_BLUE);
    display.fillCircle(lx, ly + 2, 21, C_YELLOW);
    display.fillCircle(rx, ry + 2, 21, C_YELLOW);
    display.fillCircle(lx + px, ly + 2 + py, 9, C_BG);
    display.fillCircle(rx + px, ry + 2 + py, 9, C_BG);
    display.drawLine(24, 30, 44, 24, C_WHITE);
    display.fillCircle(138, 28, 3, ((t / 300) % 2 == 0) ? C_GREEN : C_RED);
    return true;
  }

  // 95: ЗВЕЗДА-СВЕРХНОВАЯ
  if (shape == EYE_ALI_SUPERNOVA) {
    int p = (int)(sinf(t / 180.0f) * 3.0f);
    drawStarShape(lx, ly, 26 + p, C_ORANGE);
    drawStarShape(rx, ry, 26 + p, C_ORANGE);
    drawStarShape(lx, ly, 15, C_YELLOW);
    drawStarShape(rx, ry, 15, C_YELLOW);
    display.fillCircle(lx + px, ly + py, 6, C_WHITE);
    display.fillCircle(rx + px, ry + py, 6, C_WHITE);
    return true;
  }

  // 96: МАРСИАНСКИЙ ХИТРЕЦ
  if (shape == EYE_ALI_MARTIAN) {
    int ear = (int)(sinf(t / 300.0f) * 2.0f);
    display.fillTriangle(8, 56 + ear, 22, 46, 22, 66, C_GREEN);
    display.fillTriangle(152, 56 - ear, 138, 46, 138, 66, C_GREEN);
    display.fillTriangle(lx - 24, ly - 14, lx + 24, ly + 6, lx - 14, ly + 22, C_GREEN);
    display.fillTriangle(rx + 24, ry - 14, rx - 24, ry + 6, rx + 14, ry + 22, C_GREEN);
    display.fillRoundRect(lx - 3 + px / 2, ly - 6, 6, 18, 3, C_RED);
    display.fillRoundRect(rx - 3 + px / 2, ry - 6, 6, 18, 3, C_RED);
    return true;
  }

  // 97: ОРБИТА САТУРНА
  if (shape == EYE_ALI_SATURN) {
    int tilt = (int)(sinf(t / 320.0f) * 4.0f);
    display.fillCircle(lx, ly, 21, C_ORANGE);
    display.fillCircle(rx, ry, 21, C_ORANGE);
    display.fillCircle(lx + px / 2, ly + py / 2, 8, C_BG);
    display.fillCircle(rx + px / 2, ry + py / 2, 8, C_BG);
    for (int w = -1; w <= 1; w++) {
      display.drawLine(lx - 32, ly + tilt + w, lx + 32, ly - tilt + w, C_YELLOW);
      display.drawLine(rx - 32, ry - tilt + w, rx + 32, ry + tilt + w, C_YELLOW);
    }
    return true;
  }

  // 98: ЧЁРНАЯ ДЫРА
  if (shape == EYE_ALI_BLACKHOLE) {
    int pulse = (int)(sinf(t / 200.0f) * 2.0f);
    display.fillCircle(lx, ly, 27 + pulse, C_ORANGE);
    display.fillCircle(rx, ry, 27 + pulse, C_ORANGE);
    display.fillCircle(lx, ly, 21, C_YELLOW);
    display.fillCircle(rx, ry, 21, C_YELLOW);
    display.fillCircle(lx + px / 2, ly + py / 2, 15, C_BG);
    display.fillCircle(rx + px / 2, ry + py / 2, 15, C_BG);
    return true;
  }

  // 99: ТЕЛЕПАТ АЛЬФА
  if (shape == EYE_ALI_TELEPATH) {
    display.fillRoundRect(lx - 24, ly - 10, 48, 20, 9, C_CYAN);
    display.fillRoundRect(rx - 24, ry - 10, 48, 20, 9, C_CYAN);
    display.fillCircle(lx + px, ly, 7, C_PURPLE);
    display.fillCircle(rx + px, ry, 7, C_PURPLE);
    int wave = (t / 120) % 10;
    display.drawCircle(10, ly, 6 + wave, C_PINK);
    display.drawCircle(150, ry, 6 + wave, C_PINK);
    return true;
  }

  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 10.2А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 10.2Б ИЗ 25: РЕНДЕР ГЛАЗ, БЕЙДЖ ХАРАКТЕРА И СЕКРЕТЫ
// =========================================================================
void drawUltraProEye(Eye& e, bool isLeft) {
  int cx = (int)e.x;
  int cy = (int)e.y;
  int w = (int)e.w;
  int h = (int)(e.h * (1.0f - e.blinkFactor));
  if (h < 3) h = 3;

  if (e.shape >= 0 && e.shape <= 99) {
    if (!isLeft) return;
    int lx = (int)leftEye.x;
    int ly = (int)leftEye.y;
    int rx = (int)rightEye.x;
    int ry = (int)rightEye.y;
    uint16_t col = leftEye.color;

    if (leftEye.blinkFactor > 0.72f && e.shape < 70) {
      display.fillRoundRect(lx - 26, ly - 3, 52, 6, 3, col);
      display.fillRoundRect(rx - 26, ry - 3, 52, 6, 3, col);
    } else {
      if (e.shape <= 9)       drawSpecialEyesPairPart1(e.shape, lx, ly, rx, ry, col);
      else if (e.shape <= 29) drawSpecialEyesPairPart2(e.shape, lx, ly, rx, ry, col);
      else if (e.shape <= 49) drawSpecialEyesPairPart3(e.shape, lx, ly, rx, ry, col);
      else if (e.shape <= 59) drawSpecialEyesPairPart4(e.shape, lx, ly, rx, ry, col);
      else if (e.shape <= 69) drawSpecialEyesPairPart5(e.shape, lx, ly, rx, ry, col);
      else if (e.shape <= 74) drawSpecialEyesPairPart6_CartoonsA(e.shape, lx, ly, rx, ry);
      else if (e.shape <= 79) drawSpecialEyesPairPart6_CartoonsB(e.shape, lx, ly, rx, ry);
      else if (e.shape <= 89) drawSpecialEyesPairPart7_Anime(e.shape, lx, ly, rx, ry);
      else                    drawSpecialEyesPairPart8_Alien(e.shape, lx, ly, rx, ry);
    }

    // Название характера в верхнем левом углу (не перекрывает мордочку, безопасная зона y = 0..12)
    if (millis() < charBadgeUntil) {
      u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
      const char* pName = personalityNames[currentPersonality];
      int bw = u8g2_for_adafruit_gfx.getUTF8Width(pName) + 6;
      display.fillRoundRect(2, 1, bw, 11, 3, C_BG);
      display.drawRoundRect(2, 1, bw, 11, 3, C_CYAN);
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(5, 10);
      u8g2_for_adafruit_gfx.print(pName);
    }

    // Мини-эквалайзер в верхнем правом углу при игре радио
    if (isRadioPlaying) {
      int eqB = 3 + ((millis() / 110) % 5);
      display.fillRect(149, 10 - eqB, 2, eqB, C_GREEN);
      display.fillRect(152, 10 - (8 - eqB), 2, 8 - eqB, C_CYAN);
      display.fillRect(155, 10 - eqB, 2, eqB, C_YELLOW);
    }
    return;
  }

  if (e.shape == EYE_SLEEP) {
    for (int tLine = -2; tLine <= 2; tLine++) display.drawCircle(cx, cy - 7 + tLine, 20, e.color);
    display.fillRect(cx - 26, cy - 30, 52, 24, C_BG);
    if (!isLeft) display.drawBitmap(cx + 12, cy - 34, bmp_zzz, 16, 16, C_LIGHT);
    return;
  }

  int x0 = cx - w / 2;
  int y0 = cy - h / 2;
  display.fillRoundRect(x0, y0, w, h, (int)e.radius, e.color);
  if (h > 16) display.fillCircle(cx - w / 5, cy - h / 5, 4, C_WHITE);
}

void applyMood(int persIndex, int subIndex) {
  if (persIndex < 0) persIndex = 0;
  if (persIndex >= TOTAL_CHARS) persIndex = TOTAL_CHARS - 1;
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
  leftEye.radius = 14.0f;
  rightEye.radius = 14.0f;
  leftEye.upperLidAngle = 0.0f;
  rightEye.upperLidAngle = 0.0f;
  leftEye.lowerLidAngle = 0.0f;
  rightEye.lowerLidAngle = 0.0f;

  charBadgeUntil = millis() + 2600UL;
  nextMoodChangeTime = millis() + random(12000, 26000);
}

void triggerSecretAnimation(int animId) {
  currentSecretAnim = animId;
  secretAnimEndTime = millis() + 4500;
  lastActivity = millis();
  isAsleep = false;
  if (animId == 1) playMusicMelody();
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
    for (int i = 0; i < 14; i++) {
      int cx = (i * 29 + (t / 12)) % 156 + 2;
      int cy = (i * 37 + (t / 8)) % 124 + 2;
      display.fillCircle(cx, cy, 2, cols[i % 5]);
    }
  } else if (currentSecretAnim == 2) {
    for (int i = 0; i < 4; i++) {
      int hx = 20 + i * 34;
      int hy = 116 - ((t / 10 + i * 35) % 110);
      display.drawBitmap(hx, hy, bmp_heart, 16, 16, C_PINK);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 10.2Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 11 ИЗ 25: ПОРТАЛ НАСТРОЙКИ WI-FI И ЭКРАН IP-АДРЕСА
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
  display.fillRoundRect(4, 4, 152, 20, 5, C_CYAN);
  display.setFont(NULL);
  display.setTextSize(1);
  display.setTextColor(C_BG, C_CYAN);
  display.setCursor(46, 10);
  display.print("WI-FI SETUP");

  display.fillRoundRect(4, 28, 152, 96, 8, C_DARK_CARD);
  display.drawRoundRect(4, 28, 152, 96, 8, C_YELLOW);

  display.setTextColor(C_LIGHT, C_DARK_CARD);
  display.setCursor(10, 36); display.print("Wi-Fi SSID:");
  display.setTextColor(C_YELLOW, C_DARK_CARD);
  display.setCursor(10, 48); display.print("KotBaton-Setup");

  display.setTextColor(C_LIGHT, C_DARK_CARD);
  display.setCursor(10, 66); display.print("Password:");
  display.setTextColor(C_WHITE, C_DARK_CARD);
  display.setCursor(10, 78); display.print("12345678");

  display.setTextColor(C_CYAN, C_DARK_CARD);
  display.setCursor(10, 102); display.print("IP: 192.168.4.1");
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
      display.setTextSize(1);
      display.setTextColor(C_CYAN, C_BG);
      display.setCursor(48, 60);
      display.print("Wi-Fi...");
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
    display.setTextSize(1);
    display.setTextColor(C_YELLOW, C_BG);
    display.setCursor(40, 60);
    display.print("Scan Wi-Fi...");
    pushFrame();
  }
  int n = WiFi.scanNetworks();

  if (n <= 0) {
    isOfflineMode = true;
    WiFi.mode(WIFI_OFF);
    if (!silentBackground) {
      display.fillScreen(C_BG);
      display.setFont(NULL);
      display.setTextSize(1);
      display.setTextColor(C_ORANGE, C_BG);
      display.setCursor(42, 60);
      display.print("Offline mode");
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
  display.fillRoundRect(4, 6, 152, 22, 6, C_CYAN);
  display.setFont(NULL);
  display.setTextSize(1);
  display.setTextColor(C_BG, C_CYAN);
  display.setCursor(50, 13);
  display.print("WEB REMOTE");

  display.fillRoundRect(6, 34, 148, 86, 8, C_DARK_CARD);
  display.drawRoundRect(6, 34, 148, 86, 8, C_YELLOW);

  display.setTextColor(C_WHITE, C_DARK_CARD);
  int xIp = max(10, (160 - (int)ipStr.length() * 6) / 2);
  display.setCursor(xIp, 48);
  display.print(ipStr);

  display.setTextColor(C_YELLOW, C_DARK_CARD);
  display.setCursor(38, 70);
  display.print("kotbaton.local");

  display.setTextColor(C_LIGHT, C_DARK_CARD);
  display.setCursor(12, 96);
  display.print("WiFi: " + WiFi.SSID().substring(0, 18));

  pushFrame();
  playHappySound();
}
// =========================================================================
// КОНЕЦ БЛОКА 11 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 12 ИЗ 25: ПОГОДА, ВОЗДУХ, БУРИ И КУРСЫ ЦБ РФ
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

struct ForecastDay { String dayName; int temp; String iconType; };
ForecastDay fcast[3];

float rateUsdRub = 0.0f;
float rateEurRub = 0.0f;
float rateCnyRub = 0.0f;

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
  if (ESP.getMaxAllocHeap() < 18000) return "";
  silenceI2sNow();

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
    http.addHeader("User-Agent", "KotBatonESP32/8.1");
    http.addHeader("Accept", "application/json");
    if (http.GET() == 200) payload = http.getString();
    http.end();
  }
  client.stop();
  return payload;
}

const unsigned char* getBigIcon(String w) {
  if (w == "Clear") return mini_sun;
  if (w == "Rain") return mini_rain;
  return mini_cloud;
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
  else { mainOut = "Clouds"; descOut = "Перем. обл."; }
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
}
// =========================================================================
// КОНЕЦ БЛОКА 12 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 13.1 ИЗ 25: ЗАПРОСЫ К ИИ (ТОЛЬКО АНЕКДОТЫ И ШУТКИ)
// =========================================================================
String parseApiErrorMessage(const String& payload, int httpCode) {
  JSONVar errObj = JSON.parse(payload);
  if (JSON.typeof(errObj) != "undefined") {
    if (JSON.typeof(errObj["error"]) == "object" && JSON.typeof(errObj["error"]["message"]) == "string") {
      String msg = (const char*)errObj["error"]["message"];
      if (msg.length() > 70) msg = msg.substring(0, 70) + "...";
      return "HTTP " + String(httpCode) + ": " + msg;
    }
    if (JSON.typeof(errObj["message"]) == "string") {
      String msg = (const char*)errObj["message"];
      if (msg.length() > 70) msg = msg.substring(0, 70) + "...";
      return "HTTP " + String(httpCode) + ": " + msg;
    }
  }
  if (httpCode == 401) return "HTTP 401: Неверный ключ";
  if (httpCode == 402) return "HTTP 402: Нет средств API";
  if (httpCode == 403) return "HTTP 403: Доступ запрещён";
  if (httpCode == 404) return "HTTP 404: Модель не найдена";
  if (httpCode == 429) return "HTTP 429: Лимит запросов";
  if (httpCode >= 500) return "HTTP " + String(httpCode) + ": Ошибка сервера";
  return "HTTP ошибка " + String(httpCode);
}

bool refreshGigaChatToken(int timeoutMs) {
  if (gigaAccessToken.length() > 20 && millis() < gigaTokenExpires) return true;
  if (aiApiKey.isEmpty()) { lastAiError = "Пустой ключ GigaChat"; return false; }
  if (ESP.getMaxAllocHeap() < 20000) { lastAiError = "Мало памяти RAM"; return false; }

  silenceI2sNow();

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

String askAiAssistant(String prompt, int timeoutMs, bool bypassCooldown = false, int maxTokens = 300) {
  unsigned long now = millis();
  if (isOfflineMode) { lastAiError = "Автономный режим"; return ""; }
  if (WiFi.status() != WL_CONNECTED) { lastAiError = "Нет Wi-Fi"; return ""; }
  if (aiApiKey.isEmpty()) { lastAiError = "API-ключ не задан"; return ""; }
  if (ESP.getMaxAllocHeap() < 20000) { lastAiError = "Мало памяти (пауза радио)"; return ""; }
  if (!bypassCooldown && lastAiCallTime != 0 && now - lastAiCallTime < 2000UL) return "";
  lastAiCallTime = now;

  silenceI2sNow();

  int safeTimeout = max(timeoutMs, 25000);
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
  client.setTimeout(25);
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
    body["temperature"] = 0.85;
    body["max_tokens"] = min(maxTokens, 450);
    if (aiProvider == 0) body["thinking"]["type"] = "disabled";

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
        if (tStart >= 0 && tEnd > tStart) result.remove(tStart, (tEnd + 8) - tStart);
        result.replace("\n", " "); result.replace("\r", " "); result.replace("\"", "");
        result.replace("*", ""); result.replace("#", ""); result.replace("_", " ");
        while (result.indexOf("  ") >= 0) result.replace("  ", " ");
        result.trim();
        if (result.isEmpty()) { lastAiError = "Пустой ответ ИИ"; return ""; }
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
// НАЧАЛО БЛОКА 13.2 ИЗ 25: 35 ОФЛАЙН-АНЕКДОТОВ И ШУТОК БЕЗ ПОВТОРОВ
// =========================================================================
const char* const offlineThoughtsList[35] PROGMEM = {
  "Заходит как-то кот в серверную, смотрит на мигающие лампочки и говорит: «О, гирлянда! Пора ронять ёлку и базу данных».",
  "Мой процессор утром просыпается только после второй кружки твоих улыбок и порции свежих байтов.",
  "Программист ставит на тумбочку два стакана: один с водой — если захочет пить, второй пустой — если не захочет.",
  "Кот-Батон не ленится, он просто перешёл в режим энергосбережения до ближайшего хруста корма на кухне.",
  "Жена говорит мужу-программисту: «Сходи в магазин, купи батон, а если будут яйца — возьми десяток». Он вернулся с десятью батонами.",
  "Самый надёжный будильник в доме — это кот, который в пять утра решил проверить, работает ли гравитация на твоей кружке.",
  "Умный дом — это когда чайник закипает сам, а Кот-Батон с умным видом контролирует процесс с края стола.",
  "Оптимист видит стакан наполовину полным, пессимист — наполовину пустым, а кот проверяет, можно ли его столкнуть лапкой.",
  "Сидят два байта в памяти. Один другому: «Мне кажется, нас сейчас перезапишут!» Второй: «Не паникуй, это просто сборщик мусора».",
  "Главный закон робототехники для Кота-Батона: никогда не работать на голодный аккумулятор и без поглаживаний.",
  "Врач спрашивает пациента: «На что жалуетесь?» — «Доктор, я постоянно разговариваю с настольным роботом!» — «И что он отвечает?» — «Просит полить кактус!»",
  "Почему коты так любят лежать на клавиатуре? Потому что там тепло, мягко и можно случайно отправить шефу сообщение «фывапролдж».",
  "Искусственный интеллект никогда не победит естественную лень кота, который спит восемнадцать часов в сутки.",
  "Мой внутренний компас всегда показывает на холодильник, даже если за окном магнитная буря пятого уровня.",
  "Настоящий друг — это тот, кто не будит тебя в субботу утром. Но если у тебя есть кот, то у тебя нет настоящего друга.",
  "Купил себе умные весы. Встал на них утром, а они мне вежливо пишут: «Пожалуйста, вставайте по одному».",
  "Секрет идеального кода: сначала выпить чаю, потом погладить кота, а баги сами испугаются и разойдутся.",
  "Если долго смотреть на курс доллара, можно услышать, как в тишине тихо вздыхает маленький настольный робот.",
  "Кот на приёме у окулиста: «Вижу миску, вижу сметану... А вот лоток в темноте — извините, не разглядел».",
  "Лучшее средство от осенней хандры — тёплый плед, горячий какао и Кот-Батон, мурчащий на столе.",
  "Ничто так не бодрит с утра, как внезапное сообщение «Обновление прошивки завершено на 99%».",
  "У меня 10 характеров и 100 мордочек, но любимая всё равно та, которая смотрит на тебя, когда ты открываешь холодильник.",
  "Понедельник — это такой день недели, когда даже у самого бодрого процессора тактовая частота падает вдвое.",
  "Кот думает: «Люди меня кормят, гладят и убирают за мной. Наверное, я — их главный начальник!»",
  "Самая короткая сказка на ночь: «И скомпилировался проект с первого раза без единого предупреждения».",
  "Если тебе кажется, что день не задался — просто подбрось монетку на 11-м экране, она всё решит за тебя!",
  "Кактус на моём 8-м экране такой неприхотливый, что согласен даже на виртуальную воду и пиксельную фитолампу.",
  "Вся жизнь делится на два этапа: до утреннего кофе, когда ты робот без прошивки, и после — когда готов покорять космос.",
  "Спрашивают у мудреца: «В чём секрет счастья?» Мудрец погладил кота и ответил: «В стабильном Wi-Fi и вкусном ужине».",
  "Когда за окном метель и минус тридцать, даже суровый Ниндзя-Кот мечтает о тёплых валенках и печке.",
  "Мой девиз по жизни: меньше стресса, больше смеха и хотя бы один тыгыдык в день для разминки.",
  "Математики подсчитали: вероятность падения бутерброда маслом вниз прямо пропорциональна стоимости ковра.",
  "Хороший анекдот продлевает жизнь на пять минут, а десяток анекдотов от Кота-Батона — на целый выходной!",
  "Даже если на улице пасмурно и дождь, на моей живой открытке всегда можно включить лето и морской бриз.",
  "Помни: после каждой чёрной полосы на зебре обязательно наступает белая, а за ней — миска с вкусняшками!"
};

int thoughtBag[35], thoughtBagPos = 99, lastShownThought = -1;

int getNextUniqueThoughtIdx() {
  if (thoughtBagPos >= 35) {
    for (int i = 0; i < 35; i++) thoughtBag[i] = i;
    for (int i = 34; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = thoughtBag[i]; thoughtBag[i] = thoughtBag[j]; thoughtBag[j] = tmp;
    }
    if (thoughtBag[0] == lastShownThought) {
      int tmp = thoughtBag[0]; thoughtBag[0] = thoughtBag[34]; thoughtBag[34] = tmp;
    }
    thoughtBagPos = 0;
  }
  lastShownThought = thoughtBag[thoughtBagPos++];
  return lastShownThought;
}

void fetchAiThought() {
  lastAiError = "";
  if (currentPage == 7) {
    aiThought = "Вспоминаю свежий анекдот...";
    display.fillScreen(C_BG);
    drawAiThoughtPage();
    pushFrame();
  }
  const char* themes[] = {
    "котиков и хозяев", "программистов и роботов", "погоду и утренний кофе",
    "гаджеты и умный дом", "школу и учёбу", "путешествия и космос", "повседневную жизнь"
  };
  String prompt = "Расскажи 1 короткий, смешной и добрый анекдот или шутку на тему: " + String(themes[random(0, 7)]) +
                  ". Без грубости и пошлости. Максимум 2-3 предложения, без смайлов и спецсимволов.";
  String reply = askAiAssistant(prompt, 12000, true, 240);
  bool hasCyr = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);
  if (hasCyr && reply.length() >= 12) {
    aiThought = reply;
  } else {
    aiThought = String(FPSTR(offlineThoughtsList[getNextUniqueThoughtIdx()]));
  }
  if (currentPage == 7) playHappySound();
}
// =========================================================================
// КОНЕЦ БЛОКА 13.2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 14 ИЗ 25: ЭКРАН 7 (АНЕКДОТЫ И ШУТКИ 160x128)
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
  drawWrappedUtf8Scrolled(text, x, y, maxWidth, lineHeight, 0, y - lineHeight, y + (maxLines - 1) * lineHeight + 2);
}

void drawAiThoughtPage() {
  unsigned long now = millis();
  if (aiPageOpenedTime == 0) aiPageOpenedTime = now;

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  if (aiThought != lastWrappedAiText) {
    lastWrappedAiText = aiThought;
    aiTotalTextLines = countWrappedLines(aiThought, 140);
    aiPageOpenedTime = now;
  }

  const int lineHeight = 13;
  const int visibleLines = 6;
  int extraLines = max(0, aiTotalTextLines - visibleLines);
  int maxScrollPx = extraLines * lineHeight;

  int scrollOffset = 0;
  unsigned long scrollDurationMs = (unsigned long)maxScrollPx * 58UL;
  if (maxScrollPx > 0) {
    unsigned long cycleMs = 2600UL + scrollDurationMs + 2600UL;
    unsigned long phase = (now - aiPageOpenedTime) % cycleMs;
    if (phase < 2600UL) scrollOffset = 0;
    else if (phase < 2600UL + scrollDurationMs) scrollOffset = (int)(((phase - 2600UL) * (unsigned long)maxScrollPx) / scrollDurationMs);
    else scrollOffset = maxScrollPx;
  }

  // Автовозврат на глаза через 90 секунд чтения
  unsigned long pageTimeout = max(90000UL, scrollDurationMs + 15000UL);
  if (now - aiPageOpenedTime > pageTimeout) {
    aiPageOpenedTime = 0;
    currentPage = 0;
    return;
  }

  display.fillScreen(C_BG);
  display.fillRoundRect(4, 3, 152, 18, 5, C_DARK_CARD);
  display.drawRoundRect(4, 3, 152, 18, 5, C_CYAN);

  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(10, 16);
  u8g2_for_adafruit_gfx.print((isOfflineMode || aiApiKey.isEmpty()) ? "АНЕКДОТЫ ОТ КОТА" : "АНЕКДОТ ОТ ИИ");

  display.fillRoundRect(4, 24, 152, 88, 6, C_DARK_CARD);
  display.drawRoundRect(4, 24, 152, 88, 6, C_BLUE);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  drawWrappedUtf8Scrolled(aiThought, 9, 37, 140, lineHeight, scrollOffset, 34, 108);

  if (maxScrollPx > 0) {
    int barTrackH = 78;
    int barH = max(10, (visibleLines * barTrackH) / aiTotalTextLines);
    int barY = 29 + (scrollOffset * (barTrackH - barH)) / maxScrollPx;
    display.fillRoundRect(151, barY, 2, barH, 1, C_CYAN);
  }

  u8g2_for_adafruit_gfx.setForegroundColor(lastAiError.length() > 0 ? C_ORANGE : C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(8, 124);
  if (lastAiError.length() > 0) u8g2_for_adafruit_gfx.print(lastAiError.substring(0, 25));
  else u8g2_for_adafruit_gfx.print("1 тап — новый анекдот");
}
// =========================================================================
// КОНЕЦ БЛОКА 14 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 15 ИЗ 25: ЭКРАН 4 (ЧАСЫ И МИР) И ЭКРАН 5 (КАЛЕНДАРЬ 160x128)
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
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(16, 60);
    u8g2_for_adafruit_gfx.print(isOfflineMode ? "Офлайн (нет NTP)" : "Синхронизация");
    if (!isOfflineMode) {
      u8g2_for_adafruit_gfx.setCursor(44, 76);
      u8g2_for_adafruit_gfx.print("времени...");
    }
    return;
  }

  if (clockSubMode == 0) {
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&now, &t);

    display.fillRoundRect(4, 3, 152, 20, 5, C_DARK_CARD);
    display.drawRoundRect(4, 3, 152, 20, 5, C_CYAN);

    char dateBuf[32];
    snprintf(dateBuf, sizeof(dateBuf), "%s, %d %s %d",
             shortWeekdays[t.tm_wday], t.tm_mday, shortMonths[t.tm_mon], t.tm_year + 1900);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    int dw = u8g2_for_adafruit_gfx.getUTF8Width(dateBuf);
    u8g2_for_adafruit_gfx.setCursor((160 - dw) / 2, 17);
    u8g2_for_adafruit_gfx.print(dateBuf);

    char timeBuf[10];
    snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", t.tm_hour, t.tm_min);
    display.setFont(&FreeSansBold18pt7b);
    display.setTextSize(1);
    display.setTextColor(C_WHITE);
    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds(timeBuf, 0, 0, &x1, &y1, &w, &h);
    display.setCursor((160 - w) / 2 - 2, 66);
    display.print(timeBuf);
    display.setFont(NULL);

    int secBarW = (t.tm_sec * 144) / 59;
    display.drawRoundRect(6, 76, 148, 8, 4, C_GRAY);
    if (secBarW > 2) display.fillRoundRect(8, 78, secBarW, 4, 2, C_EYE_CYAN);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    String shortCity = cityName;
    if (shortCity.length() > 15) shortCity = shortCity.substring(0, 15);
    u8g2_for_adafruit_gfx.setCursor(8, 102);
    u8g2_for_adafruit_gfx.print(shortCity);

    char secBuf[16];
    snprintf(secBuf, sizeof(secBuf), "%02d сек", t.tm_sec);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(112, 102);
    u8g2_for_adafruit_gfx.print(secBuf);

    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(18, 122);
    u8g2_for_adafruit_gfx.print("1 тап — мир. время");
  } else {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(38, 14);
    u8g2_for_adafruit_gfx.print("МИРОВОЕ ВРЕМЯ");

    setenv("TZ", "MSK-3", 1); tzset(); localtime_r(&now, &t);
    display.fillRoundRect(6, 20, 148, 42, 6, C_DARK_CARD);
    display.drawRoundRect(6, 20, 148, 42, 6, C_CYAN);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(12, 34);
    u8g2_for_adafruit_gfx.print("МОСКВА (UTC+3)");
    char mskBuf[16];
    snprintf(mskBuf, sizeof(mskBuf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(12, 54);
    u8g2_for_adafruit_gfx.print(mskBuf);

    setenv("TZ", "JST-9", 1); tzset(); localtime_r(&now, &t);
    display.fillRoundRect(6, 66, 148, 42, 6, C_DARK_CARD);
    display.drawRoundRect(6, 66, 148, 42, 6, C_PINK);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
    u8g2_for_adafruit_gfx.setCursor(12, 80);
    u8g2_for_adafruit_gfx.print("ТОКИО (UTC+9)");
    char tyoBuf[16];
    snprintf(tyoBuf, sizeof(tyoBuf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(12, 100);
    u8g2_for_adafruit_gfx.print(tyoBuf);

    setenv("TZ", tzString.c_str(), 1); tzset();
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(22, 123);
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

  display.fillRoundRect(4, 2, 152, 16, 4, C_DARK_CARD);
  char headBuf[24];
  snprintf(headBuf, sizeof(headBuf), "%s %d", calMonthsTitle[month], year);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  int hw = u8g2_for_adafruit_gfx.getUTF8Width(headBuf);
  u8g2_for_adafruit_gfx.setCursor((160 - hw) / 2, 14);
  u8g2_for_adafruit_gfx.print(headBuf);

  const char* dn[7] = { "ПН", "ВТ", "СР", "ЧТ", "ПТ", "СБ", "ВС" };
  for (int i = 0; i < 7; i++) {
    u8g2_for_adafruit_gfx.setForegroundColor(i >= 5 ? C_RED : C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(7 + i * 22, 28);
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

  int totalRows = (startCol + daysInMonth + 6) / 7;
  int rowStep = (totalRows >= 6) ? 13 : 14;

  int col = startCol;
  int row = 0;
  for (int d = 1; d <= daysInMonth; d++) {
    int x = 5 + col * 22;
    int y = 32 + row * rowStep;
    bool isToday = (calMonthOffset == 0 && d == tNow.tm_mday);
    bool isHoliday = (col >= 5) || isRussianHoliday(d, month + 1);

    if (isToday) {
      display.fillRoundRect(x, y - 1, 18, 11, 3, C_CYAN);
      u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    } else {
      u8g2_for_adafruit_gfx.setForegroundColor(isHoliday ? C_RED : C_WHITE);
    }

    char dayStr[4];
    snprintf(dayStr, sizeof(dayStr), "%2d", d);
    u8g2_for_adafruit_gfx.setCursor(x + 2, y + 8);
    u8g2_for_adafruit_gfx.print(dayStr);

    col++;
    if (col > 6) {
      col = 0;
      row++;
    }
  }

  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 125);
  u8g2_for_adafruit_gfx.print("1 тап — след. месяц");
}
// =========================================================================
// КОНЕЦ БЛОКА 15 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 16 ИЗ 25: ЭКРАН 3 (ПОГОДА — 5 ВКЛАДОК 160x128)
// =========================================================================
int weatherSubPage = 0;

void drawWeatherPage() {
  display.fillScreen(C_BG);

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(30, 66);
    u8g2_for_adafruit_gfx.print("Погода: Офлайн");
    return;
  }

  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  String cShort = cityName;
  if (cShort.length() > 16) cShort = cShort.substring(0, 16);
  u8g2_for_adafruit_gfx.setCursor(8, 15);
  u8g2_for_adafruit_gfx.print(cShort);

  char pgInd[10];
  snprintf(pgInd, sizeof(pgInd), "%d/5", weatherSubPage + 1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(132, 15);
  u8g2_for_adafruit_gfx.print(pgInd);

  int16_t x1, y1;
  uint16_t w, h;

  if (weatherSubPage == 0) {
    // 0: СЕЙЧАС
    display.drawBitmap(14, 31, getBigIcon(weatherMain), 16, 16,
                       weatherMain == "Clear" ? C_YELLOW : (weatherMain == "Rain" ? C_BLUE : C_LIGHT));

    char tStr[16];
    snprintf(tStr, sizeof(tStr), "%+.0f", temperature);
    display.setFont(&FreeSansBold12pt7b);
    display.setTextSize(1);
    display.setTextColor(C_WHITE);
    display.getTextBounds(tStr, 0, 0, &x1, &y1, &w, &h);
    int tx = max(38, 136 - (int)w);
    display.setCursor(tx, 49);
    display.print(tStr);
    display.setFont(NULL);

    display.drawCircle(144, 31, 3, C_CYAN);

    display.fillRoundRect(4, 56, 152, 54, 6, C_DARK_CARD);
    display.drawRoundRect(4, 56, 152, 54, 6, C_BLUE);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(10, 74);
    u8g2_for_adafruit_gfx.print(weatherDesc);

    char feelBuf[32];
    snprintf(feelBuf, sizeof(feelBuf), "Влаж: %d%%  Ощ: %+.0f°", humidity, feelsLike);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(10, 98);
    u8g2_for_adafruit_gfx.print(feelBuf);
  }
  else if (weatherSubPage == 1) {
    // 1: МЕТЕОСТАНЦИЯ (увеличенный шрифт для давления и ветра)
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(38, 32);
    u8g2_for_adafruit_gfx.print("МЕТЕОСТАНЦИЯ");

    display.fillRoundRect(6, 36, 148, 24, 5, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(10, 52);
    u8g2_for_adafruit_gfx.print("Давл.:");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(62, 53);
    u8g2_for_adafruit_gfx.print(String(pressureMmHg) + " мм");

    display.fillRoundRect(6, 63, 148, 20, 5, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(10, 77);
    if (pressureMmHg < 735)      u8g2_for_adafruit_gfx.print("Пониженное (осадки)");
    else if (pressureMmHg > 758) u8g2_for_adafruit_gfx.print("Повышенное (ясно)");
    else                         u8g2_for_adafruit_gfx.print("Нормальное давление");

    display.fillRoundRect(6, 86, 148, 24, 5, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(10, 102);
    u8g2_for_adafruit_gfx.print("Ветер:");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(56, 103);
    u8g2_for_adafruit_gfx.print(String(windSpeedMs, 1) + "м/с " + getWindDirText(windDirDeg));
  }
  else if (weatherSubPage == 2) {
    // 2: ПРОГНОЗ НА 3 ДНЯ
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(38, 32);
    u8g2_for_adafruit_gfx.print("ПРОГНОЗ 3 ДНЯ");

    for (int i = 0; i < 3; i++) {
      int y = 36 + i * 25;
      display.fillRoundRect(6, y, 148, 22, 5, C_DARK_CARD);
      u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
      u8g2_for_adafruit_gfx.setCursor(12, y + 15);
      u8g2_for_adafruit_gfx.print(fcast[i].dayName.isEmpty() ? "..." : fcast[i].dayName);

      String ic = fcast[i].iconType;
      uint16_t mc = (ic == "Clear") ? C_YELLOW : (ic == "Rain" ? C_BLUE : C_LIGHT);
      display.drawBitmap(58, y + 3, getMiniIcon(ic), 16, 16, mc);

      char rng[16];
      snprintf(rng, sizeof(rng), "%+d °C", fcast[i].temp);
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(92, y + 16);
      u8g2_for_adafruit_gfx.print(rng);
      u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    }
  }
  else if (weatherSubPage == 3) {
    // 3: ВОЗДУХ И УФ
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(44, 32);
    u8g2_for_adafruit_gfx.print("ВОЗДУХ И УФ");

    const char* aqiTxt = "Отличный";
    if (airAqi > 80)      aqiTxt = "Грязный";
    else if (airAqi > 60) aqiTxt = "Повышен";
    else if (airAqi > 40) aqiTxt = "Средний";
    else if (airAqi > 20) aqiTxt = "Хороший";

    display.fillRoundRect(6, 36, 148, 34, 6, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(10, 48);
    u8g2_for_adafruit_gfx.print("PM2.5: " + String(airPm25, 1) + " мкг/м3");

    u8g2_for_adafruit_gfx.setForegroundColor(airAqi <= 40 ? C_GREEN : C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(10, 64);
    u8g2_for_adafruit_gfx.print("AQI " + String(airAqi));

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(82, 64);
    u8g2_for_adafruit_gfx.print(aqiTxt);

    const char* uvAdv = (uvIndexMax >= 6.0f) ? "Очки!" : ((uvIndexMax >= 3.0f) ? "Средн." : "Норма");
    display.fillRoundRect(6, 74, 148, 34, 6, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(10, 86);
    u8g2_for_adafruit_gfx.print("УФ-индекс (сейчас)");

    u8g2_for_adafruit_gfx.setForegroundColor(uvIndexMax < 3.0f ? C_GREEN : C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(10, 102);
    u8g2_for_adafruit_gfx.print("UV " + String(uvIndexMax, 1));

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(82, 102);
    u8g2_for_adafruit_gfx.print(uvAdv);
  }
  else {
    // 4: МАГНИТНЫЕ БУРИ
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(34, 32);
    u8g2_for_adafruit_gfx.print("МАГНИТНЫЕ БУРИ");

    int kpInt = constrain((int)round(geomagKp), 1, 9);
    const char* kpStatus = "Спокойно";
    if (geomagKp >= 6.0f)      kpStatus = "Буря G2+";
    else if (geomagKp >= 5.0f) kpStatus = "Буря G1";
    else if (geomagKp >= 4.0f) kpStatus = "Возмущ.";

    display.fillRoundRect(6, 36, 148, 72, 6, C_DARK_CARD);
    display.drawRoundRect(6, 36, 148, 72, 6, geomagKp >= 5.0f ? C_RED : C_GREEN);

    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(12, 52);
    u8g2_for_adafruit_gfx.print("Kp " + String(geomagKp, 1));

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(80, 52);
    u8g2_for_adafruit_gfx.print(kpStatus);

    for (int b = 1; b <= 9; b++) {
      int bx = 14 + (b - 1) * 15;
      int bh = 8 + b * 4;
      uint16_t bCol = (b >= 6) ? C_RED : ((b >= 4) ? C_ORANGE : C_GREEN);
      if (b <= kpInt) display.fillRoundRect(bx, 102 - bh, 11, bh, 2, bCol);
      else            display.drawRoundRect(bx, 102 - bh, 11, bh, 2, C_GRAY);
    }
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(12, 123);
  u8g2_for_adafruit_gfx.print("1 тап — след. вкладка");
}
// =========================================================================
// КОНЕЦ БЛОКА 16 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 17 ИЗ 25: ЭКРАН 8 (КАКТУС) И ЭКРАН 9 (ИГРА КНБ 160x128)
// =========================================================================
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
    display.fillTriangle(42, 24, 8, 98, 76, 98, 0x2104);
    display.fillRoundRect(22, 22, 40, 5, 2, C_PINK);
  }

  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(10, 15);
  if (now < cactusLevelUpUntil) {
    u8g2_for_adafruit_gfx.print("КАКТУС ВЫРОС! LVL "); u8g2_for_adafruit_gfx.print(level);
  } else {
    u8g2_for_adafruit_gfx.print("КАКТУС • LVL "); u8g2_for_adafruit_gfx.print(level);
  }

  int cx = 42, potY = 86;
  display.fillTriangle(cx - 18, potY, cx + 18, potY, cx + 13, potY + 20, C_ORANGE);
  display.fillTriangle(cx - 18, potY, cx - 13, potY + 20, cx + 13, potY + 20, C_ORANGE);
  display.fillRoundRect(cx - 20, potY - 5, 40, 6, 2, 0xC300);

  // Безопасная высота ствола (до 42 px), чтобы цветок на 4+ уровне не наезжал на фитолампу и шапку
  int h = constrain(24 + level * 4, 24, 42);
  int topY = potY - 5 - h;
  display.fillRoundRect(cx - 9, topY, 18, h, 7, C_GREEN);
  if (level >= 2) {
    display.fillRoundRect(cx - 21, topY + 12, 12, 6, 2, C_GREEN);
    display.fillRoundRect(cx - 21, topY + 5, 6, 12, 2, C_GREEN);
  }
  if (level >= 3) {
    display.fillRoundRect(cx + 9, topY + 15, 12, 6, 2, C_GREEN);
    display.fillRoundRect(cx + 15, topY + 7, 6, 13, 2, C_GREEN);
  }
  if (level >= 4) {
    display.fillCircle(cx, topY - 3, 4, C_PINK);
    display.fillCircle(cx, topY - 3, 2, C_YELLOW);
  }

  if (now < cactusWaterAnimUntil) {
    int dropOff = (now / 60) % 14;
    display.drawBitmap(cx - 16, 30 + dropOff, bmp_tiny_drop, 8, 8, C_CYAN);
    display.drawBitmap(cx + 10, 36 + ((dropOff + 7) % 14), bmp_tiny_drop, 8, 8, C_CYAN);
  }

  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(84, 34); u8g2_for_adafruit_gfx.print("Вода:");
  display.drawRect(84, 37, 68, 8, C_CYAN);
  display.fillRect(85, 38, map(cactusWater, 0, 100, 0, 66), 6, C_CYAN);

  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(84, 58); u8g2_for_adafruit_gfx.print("Свет:");
  display.drawRect(84, 61, 68, 8, C_YELLOW);
  display.fillRect(85, 62, map(cactusLight, 0, 100, 0, 66), 6, C_YELLOW);

  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(84, 82); u8g2_for_adafruit_gfx.print("Уход:");
  display.drawRect(84, 85, 68, 8, C_PINK);
  display.fillRect(85, 86, map(cactusCare, 0, 100, 0, 66), 6, C_PINK);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(8, 122);
  if (now < cactusMsgUntil) u8g2_for_adafruit_gfx.print(cactusStatusMsg);
  else u8g2_for_adafruit_gfx.print("1:Вода 2:Свет 3:Уход");
}

int rpsChoice = -1;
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

  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(32, 15);
  u8g2_for_adafruit_gfx.print("КАМЕНЬ-НОЖНИЦЫ");

  if (rpsChoice < 0) {
    display.drawCircle(80, 56, 26, C_CYAN);
    display.drawCircle(80, 56, 25, C_CYAN);
    display.drawBitmap(68, 44, bmp_rock, 24, 24, C_CYAN);

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(38, 100);
    u8g2_for_adafruit_gfx.print("Готов к игре!");

    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(16, 122);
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

  display.fillCircle(80, 54, 26, C_DARK_CARD);
  display.drawCircle(80, 54, 26, itemCol);
  display.drawCircle(80, 54, 25, itemCol);
  display.drawBitmap(68, 42, bmp, 24, 24, itemCol);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(rpsSpinning ? C_YELLOW : itemCol);
  String showTxt = rpsSpinning ? "Думаю..." : label;
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(showTxt.c_str());
  u8g2_for_adafruit_gfx.setCursor((160 - tw) / 2, 98);
  u8g2_for_adafruit_gfx.print(showTxt);

  display.drawFastHLine(8, 107, 144, C_GRAY);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(22, 122);
  u8g2_for_adafruit_gfx.print("1 тап — играть ещё");
}
// =========================================================================
// КОНЕЦ БЛОКА 17 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 18 ИЗ 25: ЭКРАНЫ 10 (D6), 11 (МОНЕТКА) И 12 (D12/D20)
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

void drawPip3D(int x, int y, int r, uint16_t mainCol) {
  display.fillCircle(x, y, r, 0x4228);
  display.fillCircle(x, y + 1, r - 1, mainCol);
}

void drawDiceD6Page() {
  unsigned long now = millis();
  display.fillScreen(C_BG);
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(54, 15);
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

  int boxX = 48, boxY = 25, boxS = 62;
  display.fillRoundRect(boxX + 3, boxY + 3, boxS, boxS, 10, 0x6B4D);
  display.fillRoundRect(boxX, boxY, boxS, boxS, 10, C_WHITE);
  display.drawRoundRect(boxX, boxY, boxS, boxS, 10, C_CYAN);
  display.drawRoundRect(boxX + 3, boxY + 3, boxS - 6, boxS - 6, 7, 0xDEFB);

  int c = boxX + 31;
  int l = boxX + 15, r = boxX + 47, t = boxY + 15, b = boxY + 47, m = boxY + 31;
  int dotR = 6;

  if (val == 1 || val == 3 || val == 5) drawPip3D(c, m, dotR, C_RED);
  if (val >= 2) { drawPip3D(l, t, dotR, C_BG); drawPip3D(r, b, dotR, C_BG); }
  if (val >= 4) { drawPip3D(r, t, dotR, C_BG); drawPip3D(l, b, dotR, C_BG); }
  if (val == 6) { drawPip3D(l, m, dotR, C_BG); drawPip3D(r, m, dotR, C_BG); }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  char res[24];
  if (diceD6Spin) snprintf(res, sizeof(res), "Бросаю...");
  else snprintf(res, sizeof(res), "Выпало: %d", val);
  int rw = u8g2_for_adafruit_gfx.getUTF8Width(res);
  u8g2_for_adafruit_gfx.setCursor((160 - rw) / 2, 105);
  u8g2_for_adafruit_gfx.print(res);

  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(20, 123);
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
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(58, 15);
  u8g2_for_adafruit_gfx.print("МОНЕТКА");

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

  int cx = 80, cy = 58, r = 30;
  int rx = coinSpin ? (5 + abs((int)(sin(now / 55.0f) * 25.0f))) : r;
  uint16_t rimCol  = (val == 0) ? 0xC440 : 0x8410;
  uint16_t faceCol = (val == 0) ? C_YELLOW : 0xDEFB;
  uint16_t emboss  = (val == 0) ? 0x9B20 : 0x4228;

  display.fillRoundRect(cx - rx + 2, cy - r + 1, rx * 2, r * 2, min(rx, r), rimCol);
  display.fillRoundRect(cx - rx, cy - r, rx * 2, r * 2, min(rx, r), faceCol);
  if (rx > 10) {
    display.drawRoundRect(cx - rx + 3, cy - r + 3, (rx - 3) * 2, (r - 3) * 2, max(2, min(rx - 3, r - 3)), emboss);
  }

  if (!coinSpin || rx > 18) {
    if (val == 0) {
      display.fillTriangle(cx - 6, cy - 17, cx, cy - 22, cx + 6, cy - 17, C_ORANGE);
      display.fillTriangle(cx - 19, cy - 4, cx - 6, cy - 11, cx - 8, cy + 8, emboss);
      display.fillTriangle(cx + 19, cy - 4, cx + 6, cy - 11, cx + 8, cy + 8, emboss);
      display.fillRoundRect(cx - 6, cy - 11, 12, 19, 4, emboss);
      display.fillTriangle(cx - 9, cy + 12, cx, cy + 6, cx + 9, cy + 12, emboss);
      display.fillRoundRect(cx - 3, cy - 6, 6, 8, 2, C_RED);
    } else {
      display.fillCircle(cx, cy - 18, 2, C_ORANGE);
      display.fillRect(cx - 2, cy - 11, 5, 22, emboss);
      display.fillTriangle(cx - 7, cy - 5, cx - 2, cy - 11, cx - 2, cy - 4, emboss);
      display.fillRect(cx - 7, cy + 9, 15, 3, emboss);
      for (int k = -10; k <= 10; k += 5) {
        display.fillCircle(cx - 14 + abs(k) / 3, cy + k, 2, 0x1544);
        display.fillCircle(cx + 14 - abs(k) / 3, cy + k, 2, 0x1544);
      }
    }
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  const char* resTxt = coinSpin ? "Летит..." : ((val == 0) ? "Выпал: ОРЁЛ" : "Выпала: РЕШКА");
  u8g2_for_adafruit_gfx.setForegroundColor(coinSpin ? C_LIGHT : ((val == 0) ? C_YELLOW : C_CYAN));
  int rw = u8g2_for_adafruit_gfx.getUTF8Width(resTxt);
  u8g2_for_adafruit_gfx.setCursor((160 - rw) / 2, 105);
  u8g2_for_adafruit_gfx.print(resTxt);

  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 123);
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
    display.drawLine(ix[i], iy[i], ix[nxt], iy[nxt], C_CYAN);
    display.drawLine(vx[i], vy[i], ix[i], iy[i], edgeCol);
    if (sides == 20) display.drawLine(vx[i], vy[i], ix[nxt], iy[nxt], 0x4228);
  }
}

void drawPolyDicePage() {
  unsigned long now = millis();
  display.fillScreen(C_BG);

  if (fortuneCookieActive) {
    display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(32, 15);
    u8g2_for_adafruit_gfx.print("ПЕЧЕНЬКА СУДЬБЫ");

    display.fillRoundRect(4, 24, 152, 84, 6, C_DARK_CARD);
    display.drawRoundRect(4, 24, 152, 84, 6, C_ORANGE);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    drawWrappedUtf8(fortuneText, 10, 42, 140, 14, 4);

    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(22, 122);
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

  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PURPLE);
  char title[28];
  snprintf(title, sizeof(title), "ГРАННИК D%d", polyDiceSides);
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(title);
  u8g2_for_adafruit_gfx.setCursor((160 - tw) / 2, 15);
  u8g2_for_adafruit_gfx.print(title);

  int cx = 80, cy = 64, r = 38;
  display.fillCircle(cx, cy, r - 4, C_DARK_CARD);
  drawPolyhedronWire(cx, cy, r, (polyDiceSides == 20) ? 6 : 5, C_PURPLE);

  char vStr[8];
  snprintf(vStr, sizeof(vStr), "%d", val);
  display.setFont(&FreeSansBold12pt7b);
  display.setTextSize(1);
  display.setTextColor((!polyDiceSpin && val == polyDiceSides) ? C_YELLOW : C_WHITE);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(vStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((160 - w) / 2 - 1, 71);
  display.print(vStr);
  display.setFont(NULL);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(10, 122);
  u8g2_for_adafruit_gfx.print("1:Бросок • 2:D12/D20");
}
// =========================================================================
// КОНЕЦ БЛОКА 18 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 19.1 ИЗ 25: ЭКРАН 13 (КУРСЫ ЦБ РФ) И ЭКРАН 6 (ФАЗЫ ЛУНЫ)
// =========================================================================
bool pendingRatesRequest = false;

void drawCurrencyPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(32, 15);
  u8g2_for_adafruit_gfx.print("КУРСЫ ЦБ РФ");

  if (isOfflineMode && rateUsdRub <= 0.01f) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(26, 66);
    u8g2_for_adafruit_gfx.print("Валюты: Офлайн");
    return;
  }

  const char* codes[3]  = { "USD $", "EUR €", "CNY ¥" };
  uint16_t cols[3]      = { C_GREEN, C_CYAN, C_YELLOW };
  float vals[3]         = { rateUsdRub, rateEurRub, rateCnyRub };

  for (int i = 0; i < 3; i++) {
    int y = 24 + i * 28;
    display.fillRoundRect(6, y, 148, 24, 5, C_DARK_CARD);
    display.drawRoundRect(6, y, 148, 24, 5, cols[i]);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(cols[i]);
    u8g2_for_adafruit_gfx.setCursor(12, y + 17);
    u8g2_for_adafruit_gfx.print(codes[i]);

    char valBuf[20];
    if (vals[i] > 0.01f) snprintf(valBuf, sizeof(valBuf), "%.2f Р", vals[i]);
    else                 snprintf(valBuf, sizeof(valBuf), "---");

    int vw = u8g2_for_adafruit_gfx.getUTF8Width(valBuf);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(148 - vw, y + 17);
    u8g2_for_adafruit_gfx.print(valBuf);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 123);
  u8g2_for_adafruit_gfx.print("1 тап — обновить курс");
}

void drawMoonPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(48, 15);
  u8g2_for_adafruit_gfx.print("ФАЗЫ ЛУНЫ");

  time_t now = time(nullptr);
  struct tm t;
  int y = 2026, m = 12, d = 17;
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

  int cx = 80, cy = 54, r = 24;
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

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  int pw = u8g2_for_adafruit_gfx.getUTF8Width(phaseName);
  u8g2_for_adafruit_gfx.setCursor((160 - pw) / 2, 95);
  u8g2_for_adafruit_gfx.print(phaseName);

  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  char infoBuf[32];
  snprintf(infoBuf, sizeof(infoBuf), "Свет: %d%% • День %d", illumPct, lunarDay);
  int iw = u8g2_for_adafruit_gfx.getUTF8Width(infoBuf);
  u8g2_for_adafruit_gfx.setCursor((160 - iw) / 2, 114);
  u8g2_for_adafruit_gfx.print(infoBuf);
}
// =========================================================================
// КОНЕЦ БЛОКА 19.1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 19.2 ИЗ 25: ЭКРАН 17 (БИОРИТМЫ ДНЯ 160x128)
// =========================================================================
int bioSubPage = 0; // 0 = Шкалы Сегодня, 1 = График на 7 дней

long calcJulianDay(int y, int m, int d) {
  if (m <= 2) { y -= 1; m += 12; }
  long a = y / 100;
  long b = 2 - a + (a / 4);
  return (long)(365.25 * (y + 4716)) + (long)(30.6001 * (m + 1)) + d + b - 1524;
}

void drawBiorhythmsPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(10, 15);
  u8g2_for_adafruit_gfx.print(bioSubPage == 0 ? "БИОРИТМЫ • СЕГОДНЯ" : "БИОРИТМЫ • 7 ДНЕЙ");

  if (birthYear < 1900 || birthMonth < 1 || birthMonth > 12 || birthDay < 1 || birthDay > 31) {
    display.fillRoundRect(6, 28, 148, 76, 6, C_DARK_CARD);
    display.drawRoundRect(6, 28, 148, 76, 6, C_YELLOW);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(16, 52);
    u8g2_for_adafruit_gfx.print("Дата рождения не задана");
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(14, 72);
    u8g2_for_adafruit_gfx.print("Укажите её в веб-пульте");
    u8g2_for_adafruit_gfx.setCursor(22, 88);
    u8g2_for_adafruit_gfx.print("(вкладка Настройки)");
    return;
  }

  time_t now = time(nullptr);
  if (now < 1600000000) {
    display.fillRoundRect(6, 28, 148, 76, 6, C_DARK_CARD);
    display.drawRoundRect(6, 28, 148, 76, 6, C_ORANGE);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(18, 54);
    u8g2_for_adafruit_gfx.print("Офлайн: нет точной даты");
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(14, 74);
    u8g2_for_adafruit_gfx.print("Синхронизируйте по Wi-Fi");
    return;
  }

  struct tm t;
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  localtime_r(&now, &t);

  long jdBirth = calcJulianDay(birthYear, birthMonth, birthDay);
  long jdToday = calcJulianDay(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
  long daysAlive = max(0L, jdToday - jdBirth);

  const double periods[3] = { 23.0, 28.0, 33.0 };
  const char* names[3]    = { "Физ:", "Эмо:", "Инт:" };
  const uint16_t cols[3]  = { C_GREEN, C_PINK, C_CYAN };

  if (bioSubPage == 0) {
    for (int i = 0; i < 3; i++) {
      int y = 24 + i * 29;
      double val = sin((2.0 * PI * (double)daysAlive) / periods[i]);
      int pct = (int)round(val * 100.0);

      display.fillRoundRect(4, y, 152, 25, 5, C_DARK_CARD);
      u8g2_for_adafruit_gfx.setForegroundColor(cols[i]);
      u8g2_for_adafruit_gfx.setCursor(8, y + 16);
      u8g2_for_adafruit_gfx.print(names[i]);

      // Шкала от -100% до +100% с центральной отметкой 0%
      int barX = 36, barW = 74, barY = y + 8, barH = 9;
      int midX = barX + barW / 2;
      display.drawRect(barX, barY, barW, barH, C_GRAY);
      display.drawFastVLine(midX, barY - 1, barH + 2, C_WHITE);
      int fillPx = (abs(pct) * (barW / 2 - 2)) / 100;
      if (pct >= 0 && fillPx > 0) display.fillRect(midX + 1, barY + 1, fillPx, barH - 2, cols[i]);
      else if (pct < 0 && fillPx > 0) display.fillRect(midX - fillPx, barY + 1, fillPx, barH - 2, cols[i]);

      char pBuf[10];
      snprintf(pBuf, sizeof(pBuf), "%+d%%", pct);
      u8g2_for_adafruit_gfx.setForegroundColor(abs(pct) <= 8 ? C_YELLOW : C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(115, y + 16);
      u8g2_for_adafruit_gfx.print(pBuf);
    }
  } else {
    display.fillRoundRect(4, 23, 152, 86, 5, C_DARK_CARD);
    int gLeft = 10, gRight = 150, gTop = 30, gBot = 102, gMid = (gTop + gBot) / 2;
    display.drawFastHLine(gLeft, gMid, gRight - gLeft, C_GRAY);

    // Вертикальная линия «Сегодня» (1-й день из 7)
    int todayX = gLeft + 14;
    display.drawFastVLine(todayX, gTop, gBot - gTop, C_YELLOW);

    for (int c = 0; c < 3; c++) {
      int prevX = -1, prevY = -1;
      for (int dx = 0; dx <= (gRight - gLeft); dx += 2) {
        double dayOff = ((double)(dx - 14)) / 20.0;
        double v = sin((2.0 * PI * ((double)daysAlive + dayOff)) / periods[c]);
        int py = gMid - (int)round(v * 32.0);
        int px = gLeft + dx;
        if (prevX >= 0) display.drawLine(prevX, prevY, px, py, cols[c]);
        prevX = px; prevY = py;
      }
    }

    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);  u8g2_for_adafruit_gfx.setCursor(8, 123);  u8g2_for_adafruit_gfx.print("Физ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);   u8g2_for_adafruit_gfx.setCursor(42, 123); u8g2_for_adafruit_gfx.print("Эмо");
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);   u8g2_for_adafruit_gfx.setCursor(76, 123); u8g2_for_adafruit_gfx.print("Инт");
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);   u8g2_for_adafruit_gfx.setCursor(110, 123);u8g2_for_adafruit_gfx.print("1:Вкл");
    return;
  }

  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 123);
  u8g2_for_adafruit_gfx.print("1 тап — график 7 дней");
}
// =========================================================================
// КОНЕЦ БЛОКА 19.2 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 19.3А-1 ИЗ 25: ОРАКУЛ КОТА (БАЗЫ ТАРО И РУН ОДИНА)
// =========================================================================
int oracleMode = 0; // 0 = Карта Дня (Таро), 1 = Руна Одина, 2 = Книга Перемен (И-Цзин)
int oracleResultIdx = -1;
bool oracleSpinning = false;
unsigned long oracleSpinStart = 0;
unsigned long oracleTextStart = 0;
String oracleCurrentTitle = "Оракул Кота";
String oracleCurrentDesc  = "Нажмите 1 раз, чтобы сделать расклад и получить мудрый совет на сегодня!";

const char* const tarotCards22[22] PROGMEM = {
  "0. Шут|День лёгких шагов и новых открытий! Доверься интуиции, смело пробуй необычное — мир сегодня на твоей стороне.",
  "I. Маг|Все инструменты успеха уже в твоих руках. Действуй решительно, проявляй инициативу и воплощай задуманное.",
  "II. Жрица|Прислушайся к тихому голосу внутри себя. Не спеши с выводами — скоро откроется важная тайна или подсказка.",
  "III. Императрица|Время роста, уюта и творческого расцвета. Позаботься о себе и близких — щедрость вернётся сторицей.",
  "IV. Император|Порядок, чёткий план и твёрдая воля принесут победу. Возьми ситуацию под контроль и доведи дело до конца.",
  "V. Иерофант|Мудрый совет или проверенный опыт помогут решить сложный вопрос. Следуй своим принципам и будь честен.",
  "VI. Влюблённые|День гармонии, тёплых встреч и важного выбора по зову сердца. Выбирай то, что приносит искреннюю радость.",
  "VII. Колесница|Стремительное движение вперёд! Препятствия расступятся перед твоим напором, верой в себя и смелостью.",
  "VIII. Сила|Мягкая настойчивость и спокойствие победят любую бурю. Твоя внутренняя стойкость сегодня способна на чудеса.",
  "IX. Отшельник|Небольшая пауза в тишине подарит ясность мыслей. Отдохни от суеты, и ты найдёшь самый верный ответ.",
  "X. Колесо Фортуны|Счастливый поворот судьбы! Жди приятного сюрприза, удачного совпадения или неожиданной доброй новости.",
  "XI. Справедливость|Всё встанет на свои места честно и по заслугам. Принимай взвешенные решения и сохраняй внутренний баланс.",
  "XII. Повешенный|Посмотри на привычную задачу под новым углом. Небольшая передышка откроет решение, которого раньше не было.",
  "XIII. Смерть|Старое уступает место новому и светлому. Смело отпусти то, что отжило своё — впереди свежий старт!",
  "XIV. Умеренность|Золотая середина и плавный ритм принесут лучший результат. Не торопи события — всё сложится вовремя.",
  "XV. Дьявол|Осторожнее с соблазнами и лишней суетой. Сохраняй ясную голову и не позволяй эмоциям управлять тобой.",
  "XVI. Башня|Внезапное озарение разрушит старые преграды. Даже неожиданные перемены сегодня расчищают путь к лучшему.",
  "XVII. Звезда|Светлая надежда, вдохновение и исполнение желаний! Мечтай смело — твоя путеводная звезда сияет ярко.",
  "XVIII. Луна|День ярких снов и тонких предчувствий. Не пугайся тумана — скоро всё прояснится, а интуиция подскажет путь.",
  "XIX. Солнце|Радость, тепло, успех и полный триумф! Прекрасный день для общения, праздников и самых смелых начинаний.",
  "XX. Суд|Время подвести итоги и сделать важный шаг вперёд. Тебя ждёт обновление и заслуженная награда за труды.",
  "XXI. Мир|Гармония, завершение большого дела и чувство полного счастья. Наслаждайся победой и открывай новые горизонты!"
};

const char* const odinRunes24[24] PROGMEM = {
  "Феху|Руна достатка и удачи. Приносит прибыль, полезные приобретения и энергию для успешного старта новых дел.",
  "Уруз|Руна мощной силы и здоровья. Даёт прилив бодрости, уверенности в себе и помогает преодолеть любые преграды.",
  "Турисаз|Руна защиты и расчистки пути. Отводит неприятности и помогает отсечь всё лишнее перед важным рывком.",
  "Ансуз|Руна мудрости и добрых вестей. Жди важного разговора, удачной идеи или ценной подсказки от умного человека.",
  "Райдо|Руна счастливого пути. Благоприятствует поездкам, переменам и помогает найти самую верную дорогу к цели.",
  "Кеназ|Руна факела и вдохновения. Озаряет тёмные углы, дарит ясность ума, творческий подъём и тепло в общении.",
  "Гебо|Руна дара и партнёрства. Предвещает приятный подарок, верную дружбу, поддержку и гармонию в отношениях.",
  "Вуньо|Руна светлой радости! День принесёт улыбки, лёгкость на душе, исполнение желаний и отличное настроение.",
  "Хагалаз|Руна обновления. Внезапный ветер перемен освежит обстановку и унесёт старые сомнения прочь.",
  "Наутиз|Руна терпения и выдержки. Не торопи события: спокойный труд и собранность превратят трудность в победу.",
  "Иса|Руна тишины и паузы. Сделай передышку, накопи силы и не суетись — скоро лёд тронется в твою пользу.",
  "Йера|Руна богатого урожая! Твои прошлые усилия принесут заслуженные плоды, награду и приятный результат.",
  "Эйваз|Руна стойкости и защиты. Помогает устоять в любой ситуации и уверенно двигаться к поставленной цели.",
  "Перт|Руна тайны и счастливого случая. Готовься к приятному сюрпризу, находке или неожиданной удаче!",
  "Альгиз|Руна сильного оберега. Ты под надёжной защитой — смело действуй, интуиция вовремя предупредит об опасности.",
  "Соулу|Руна Солнца и победы! Яркий успех, признание, прилив сил и победа над любыми сомнениями.",
  "Тейваз|Руна воина и чести. Решительность, смелость и справедливость помогут одержать уверенную победу.",
  "Беркана|Руна роста и заботы. Благоприятное время для семьи, дома, новых проектов и мягкого расцвета.",
  "Эваз|Руна верного движения вперёд. Дела сдвинутся с мёртвой точки, а рядом окажутся надёжные союзники.",
  "Манназ|Руна дружбы и поддержки. Помощь придёт от людей вокруг — будь открыт к общению и сотрудничеству.",
  "Лагуз|Руна живого потока. Доверься течению жизни и своей интуиции — вода сама вынесет к нужному берегу.",
  "Ингуз|Руна плодородия и нового этапа. Успешное завершение старого дела и радостное начало следующего.",
  "Одал|Руна дома и наследия. Уют, стабильность, поддержка близких и укрепление твоего надёжного тыла.",
  "Дагаз|Руна рассвета! Ночь позади — наступает светлая полоса, ясность, прорыв и радостные перемены."
};
// =========================================================================
// КОНЕЦ БЛОКА 19.3А-1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 19.3А-2 ИЗ 25: ОРАКУЛ КОТА (64 ГЕКСАГРАММЫ И-ЦЗИН)
// =========================================================================
const char* const ichingHex64[64] PROGMEM = {
  "1. Творчество|Мощная созидательная энергия. Время смело начинать важные проекты и брать лидерство в свои руки.",
  "2. Исполнение|Мягкость, терпение и мудрая поддержка принесут успех. Следуй за ходом событий без лишней суеты.",
  "3. Начальная трудность|Первые шаги требуют терпения, но за ними скрыт большой рост. Не сдавайся на старте!",
  "4. Недоразвитость|Время учиться и задавать вопросы. Обратись за советом к опытному человеку — и путь прояснится.",
  "5. Необходимость ждать|Не торопи события: всё созревает в свой срок. Наберись терпения, удача уже в пути.",
  "6. Тяжба|Избегай споров и острых углов. Мудрый компромисс сегодня сохранит твои силы и принесёт мир.",
  "7. Войско|Дисциплина, порядок и чёткий план — залог твоей победы. Соберись и действуй организованно.",
  "8. Приближение|Время объединяться с друзьями и единомышленниками. Вместе вы легко добьётесь желаемого.",
  "9. Воспитание малым|Маленькие, но регулярные шаги приведут к большому результату. Не пренебрегай мелочами.",
  "10. Наступление|Двигайся вперёд осторожно, вежливо и уверенно. Твоя тактичность откроет любые двери.",
  "11. Расцвет|Гармония неба и земли! Прекрасный период удачи, взаимопонимания, процветания и лёгких побед.",
  "12. Упадок|Временное затишье. Сохраняй внутреннее спокойствие и береги силы — скоро ветер переменится.",
  "13. Родня|Тёплое общение, поддержка близких и командный дух принесут радость и решат любую задачу.",
  "14. Владение великим|Звёздный час успеха и изобилия! Смело реализуй масштабные планы — фортуна с тобой.",
  "15. Смирение|Скромность и доброжелательность украшают и притягивают удачу. Спокойная уверенность победит.",
  "16. Вольность|Радость, вдохновение и энтузиазм! Отличный день для творчества, праздника и смелых идей.",
  "17. Последование|Гибкость и умение подстроиться под ритм дня принесут лёгкость и неожиданные подарки судьбы.",
  "18. Исправление|Наведи порядок в делах и мыслях. Исправив старые недочёты, ты откроешь дорогу свежему успеху.",
  "19. Посещение|Приближается светлая полоса и добрые перемены. Будь открыт новым встречам и возможностям.",
  "20. Созерцание|Посмотри на ситуацию с высоты птичьего полёта. Спокойный анализ подскажет самый мудрый ход.",
  "21. Стиснутые зубы|Прояви твёрдость и решительно устрани помеху на пути. После этого дела пойдут легко.",
  "22. Убранство|Красота, эстетика и творческий подход принесут успех. Оформи свои идеи красиво и с душой.",
  "23. Разорение|Отпусти то, что устарело, и не цепляйся за прошлое. Освободив место, ты впустишь новое счастье.",
  "24. Возврат|Поворот к свету! После паузы начинается новый подъём сил, возвращаются удача и вдохновение.",
  "25. Беспорочность|Действуй искренне и от чистого сердца. Прямота и честность принесут самую верную удачу.",
  "26. Воспитание великим|Ты накопил достаточно сил и знаний. Пора применить их на практике для большого рывка.",
  "27. Питание|Позаботься о теле и душе: вкусная еда, добрые слова и хороший отдых восстановят твою энергию.",
  "28. Переразвитие|Нагрузка велика, но ты справишься, если правильно распределишь силы и найдёшь опору.",
  "29. Повторная опасность|Сохраняй хладнокровие и верность себе, как вода, спокойно обтекающая любые камни.",
  "30. Сияние|Ясность ума, свет и тепло! Твои таланты сегодня заметны всем, а интуиция работает безупречно.",
  "31. Взаимодействие|Время симпатии, притяжения и доброго отклика. Открой сердце для общения и дружбы.",
  "32. Постоянство|Верность выбранному курсу и спокойное упорство приведут к надёжному и долговечному успеху.",
  "33. Бегство|Иногда мудрее вовремя отойти в сторону от суеты, чтобы сохранить силы для главной победы.",
  "34. Мощь великого|Огромный прилив энергии! Направь свою силу в мирное и созидательное русло — всё получится.",
  "35. Восход|Быстрый прогресс, признание и движение вверх! Твои заслуги оценены по достоинству.",
  "36. Поражение света|Береги свой внутренний огонёк от лишней суеты. Скоро облака рассеются, и снова станет светло.",
  "37. Домашние|Уют, семейное тепло и забота о доме принесут мир в душу и станут источником твоей силы.",
  "38. Разлад|Разные взгляды — не повод для ссоры. Уважение к чужому мнению поможет найти золотую середину.",
  "39. Препятствие|Если дорога закрыта в лоб — обойди её с улыбкой. Помощь друга или гибкость решат задачу.",
  "40. Разрешение|Гроза прошла, напряжение спадает! Наступает время облегчения, свободы и лёгких решений.",
  "41. Убыль|Отдав немного времени или внимания другим, ты получишь взамен гораздо больше радости и пользы.",
  "42. Приумножение|Полоса везения и роста! Всё, за что ты берёшься сейчас, будет приумножаться и процветать.",
  "43. Выход|Решительный шаг вперёд принесёт ясность. Говори открыто и смело воплощай свои добрые замыслы.",
  "44. Перечение|Неожиданная встреча или новость принесут свежий ветер. Сохраняй бдительность и здравый смысл.",
  "45. Воссоединение|Отличный день для встречи с друзьями, праздника и объединения усилий ради общей цели.",
  "46. Подъём|Плавный и уверенный рост вверх! Каждый твой шаг сегодня укрепляет успех и приближает к мечте.",
  "47. Истощение|Пора отдохнуть и восполнить ресурсы. Не требуй от себя невозможного — скоро откроется второе дыхание.",
  "48. Колодец|Неиссякаемый источник мудрости и сил внутри тебя. Обратись к проверенным знаниям и традициям.",
  "49. Смена|Время смелого обновления! Старые правила меняются на новые — встречай перемены с открытым сердцем.",
  "50. Жертвенник|Гармония, созидание и духовный рост. Твои добрые дела и таланты принесут прекрасные плоды.",
  "51. Молния|Неожиданное событие взбодрит и разбудит новые силы. Сохраняй улыбку — за громом всегда свежесть!",
  "52. Сосредоточенность|Полное спокойствие и тишина ума. Остановись на миг, и правильный ответ сам придёт к тебе.",
  "53. Течение|Постепенное, надёжное развитие шаг за шагом. Не спеши — твой успех строится на прочном фундаменте.",
  "54. Невеста|Будь внимателен к деталям и не торопи события. Скромность и такт помогут избежать ошибок.",
  "55. Изобилие|Полнота жизни, яркие эмоции и щедрый успех! Наслаждайся моментом и делись радостью с близкими.",
  "56. Странствие|День новых впечатлений, лёгких дорог и свежих идей. Будь любознателен, как путешественник!",
  "57. Проникновение|Мягкая настойчивость подобна тёплому ветру — она без труда откроет любые двери.",
  "58. Радость|Смех, лёгкость, дружеское общение и отличное настроение! Поделись улыбкой с окружающими.",
  "59. Раздробление|Лёд недопонимания тает! Старые преграды растворяются, уступая место лёгкости и свободе.",
  "60. Ограничение|Разумный режим и чувство меры помогут сохранить баланс сил и добиться отличного результата.",
  "61. Внутренняя правда|Искренность и вера в добро творят чудеса. Твоя правота и открытость найдут отклик в сердцах.",
  "62. Переразвитие малого|Внимание к мелочам и аккуратность сегодня важнее громких жестов. Действуй бережно.",
  "63. Уже конец|Дело успешно завершено! Порадуйся результату, но не забывай беречь достигнутый порядок.",
  "64. Ещё не конец|Финал уже близко, но требуется последний внимательный штрих. Соберись — победа за углом!"
};
// =========================================================================
// КОНЕЦ БЛОКА 19.3А-2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 19.3Б-1 ИЗ 25: ОРАКУЛ КОТА (РАСКЛАД И ГЛИФЫ РУН)
// =========================================================================
void castOracleReading() {
  oracleSpinning = true;
  oracleSpinStart = millis();
  int maxCount = (oracleMode == 0) ? 22 : ((oracleMode == 1) ? 24 : 64);
  oracleResultIdx = random(0, maxCount);

  String raw = "";
  if (oracleMode == 0)      raw = String(FPSTR(tarotCards22[oracleResultIdx]));
  else if (oracleMode == 1) raw = String(FPSTR(odinRunes24[oracleResultIdx]));
  else                      raw = String(FPSTR(ichingHex64[oracleResultIdx]));

  int sep = raw.indexOf('|');
  oracleCurrentTitle = (sep > 0) ? raw.substring(0, sep) : "Оракул";
  oracleCurrentDesc  = (sep > 0) ? raw.substring(sep + 1) : raw;
}

void drawOdinRuneGlyph(int cx, int cy, int idx, uint16_t col) {
  int x0 = cx - 9, x1 = cx + 9, y0 = cy - 16, y1 = cy + 16;
  switch (idx % 24) {
    case 0: // Феху
      display.drawFastVLine(x0 + 3, y0, 32, col); display.drawLine(x0 + 3, cy, x1, y0, col); display.drawLine(x0 + 3, cy + 8, x1, cy - 8, col); break;
    case 1: // Уруз
      display.drawFastVLine(x0 + 2, y0, 32, col); display.drawLine(x0 + 2, y0, x1 - 2, cy - 2, col); display.drawFastVLine(x1 - 2, cy - 2, 18, col); break;
    case 2: // Турисаз
      display.drawFastVLine(x0 + 3, y0, 32, col); display.drawTriangle(x0 + 3, cy - 8, x1, cy, x0 + 3, cy + 8, col); break;
    case 3: // Ансуз
      display.drawFastVLine(x0 + 3, y0, 32, col); display.drawLine(x0 + 3, y0 + 2, x1, cy - 4, col); display.drawLine(x0 + 3, cy - 2, x1, cy + 6, col); break;
    case 4: // Райдо
      display.drawFastVLine(x0 + 3, y0, 32, col); display.drawLine(x0 + 3, y0, x1 - 1, cy - 6, col); display.drawLine(x1 - 1, cy - 6, x0 + 3, cy, col); display.drawLine(x0 + 3, cy, x1, y1, col); break;
    case 5: // Кеназ
      display.drawLine(x1 - 2, y0 + 2, x0 + 3, cy, col); display.drawLine(x0 + 3, cy, x1 - 2, y1 - 2, col); break;
    case 6: // Гебо
      display.drawLine(x0, y0 + 2, x1, y1 - 2, col); display.drawLine(x1, y0 + 2, x0, y1 - 2, col); break;
    case 7: // Вуньо
      display.drawFastVLine(x0 + 3, y0, 32, col); display.drawLine(x0 + 3, y0, x1, cy - 6, col); display.drawLine(x1, cy - 6, x0 + 3, cy + 2, col); break;
    case 8: // Хагалаз
      display.drawFastVLine(x0 + 2, y0, 32, col); display.drawFastVLine(x1 - 2, y0, 32, col); display.drawLine(x0 + 2, cy - 5, x1 - 2, cy + 5, col); break;
    case 9: // Наутиз
      display.drawFastVLine(cx, y0, 32, col); display.drawLine(x0 + 1, cy - 5, x1 - 1, cy + 5, col); break;
    case 10: // Иса
      display.fillRect(cx - 1, y0, 3, 32, col); break;
    case 11: // Йера
      display.drawLine(cx - 2, y0 + 2, x0 + 1, cy - 2, col); display.drawLine(x0 + 1, cy - 2, cx - 2, cy + 4, col);
      display.drawLine(cx + 2, cy - 4, x1 - 1, cy + 2, col); display.drawLine(x1 - 1, cy + 2, cx + 2, y1 - 2, col); break;
    case 12: // Эйваз
      display.drawFastVLine(cx, y0, 32, col); display.drawLine(cx, y0, x1, y0 + 7, col); display.drawLine(cx, y1, x0, y1 - 7, col); break;
    case 13: // Перт
      display.drawFastVLine(x0 + 2, y0, 32, col); display.drawLine(x0 + 2, y0, x1, y0 + 6, col); display.drawLine(x0 + 2, y1, x1, y1 - 6, col); break;
    case 14: // Альгиз
      display.drawFastVLine(cx, y0, 32, col); display.drawLine(cx, cy, x0, y0 + 2, col); display.drawLine(cx, cy, x1, y0 + 2, col); break;
    case 15: // Соулу
      display.drawLine(x1 - 1, y0 + 2, x0 + 1, cy, col); display.drawFastHLine(x0 + 1, cy, 16, col); display.drawLine(x1 - 1, cy, x0 + 1, y1 - 2, col); break;
    case 16: // Тейваз
      display.drawFastVLine(cx, y0, 32, col); display.drawLine(cx, y0, x0, cy - 4, col); display.drawLine(cx, y0, x1, cy - 4, col); break;
    case 17: // Беркана
      display.drawFastVLine(x0 + 3, y0, 32, col); display.drawLine(x0 + 3, y0, x1 - 1, cy - 7, col); display.drawLine(x1 - 1, cy - 7, x0 + 3, cy, col);
      display.drawLine(x0 + 3, cy, x1 - 1, cy + 7, col); display.drawLine(x1 - 1, cy + 7, x0 + 3, y1, col); break;
    case 18: // Эваз
      display.drawFastVLine(x0 + 2, y0, 32, col); display.drawFastVLine(x1 - 2, y0, 32, col); display.drawLine(x0 + 2, y0 + 3, cx, cy, col); display.drawLine(cx, cy, x1 - 2, y0 + 3, col); break;
    case 19: // Манназ
      display.drawFastVLine(x0 + 2, y0, 32, col); display.drawFastVLine(x1 - 2, y0, 32, col); display.drawLine(x0 + 2, y0 + 2, x1 - 2, cy + 2, col); display.drawLine(x1 - 2, y0 + 2, x0 + 2, cy + 2, col); break;
    case 20: // Лагуз
      display.drawFastVLine(x0 + 4, y0, 32, col); display.drawLine(x0 + 4, y0, x1, cy - 3, col); break;
    case 21: // Ингуз
      display.drawLine(cx, y0 + 4, x1 - 1, cy, col); display.drawLine(x1 - 1, cy, cx, y1 - 4, col); display.drawLine(cx, y1 - 4, x0 + 1, cy, col); display.drawLine(x0 + 1, cy, cx, y0 + 4, col); break;
    case 22: // Одал
      display.drawLine(cx, y0 + 2, x1 - 1, cy - 3, col); display.drawLine(x1 - 1, cy - 3, x0 + 1, y1, col);
      display.drawLine(cx, y0 + 2, x0 + 1, cy - 3, col); display.drawLine(x0 + 1, cy - 3, x1 - 1, y1, col); break;
    default: // Дагаз
      display.drawFastVLine(x0 + 1, y0 + 3, 26, col); display.drawFastVLine(x1 - 1, y0 + 3, 26, col);
      display.drawLine(x0 + 1, y0 + 3, x1 - 1, y1 - 3, col); display.drawLine(x1 - 1, y0 + 3, x0 + 1, y1 - 3, col); break;
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 19.3Б-1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 19.3Б-2 ИЗ 25: ОРАКУЛ КОТА (РЕНДЕР И АВТОПРОКРУТКА)
// =========================================================================
void drawOraclePage() {
  unsigned long now = millis();
  display.fillScreen(C_BG);

  const char* modeTitles[3] = { "ТАРО • КАРТА ДНЯ", "РУНЫ ОДИНА", "КНИГА ПЕРЕМЕН" };
  uint16_t modeCols[3]      = { C_PURPLE, C_ORANGE, C_CYAN };

  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  display.drawRoundRect(4, 2, 152, 18, 5, modeCols[oracleMode]);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(modeCols[oracleMode]);
  u8g2_for_adafruit_gfx.setCursor(10, 15);
  u8g2_for_adafruit_gfx.print(modeTitles[oracleMode]);

  char mInd[8];
  snprintf(mInd, sizeof(mInd), "%d/3", oracleMode + 1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(134, 15);
  u8g2_for_adafruit_gfx.print(mInd);

  int showIdx = oracleResultIdx;
  if (oracleSpinning) {
    if (now - oracleSpinStart < 850UL) {
      int maxC = (oracleMode == 0) ? 22 : ((oracleMode == 1) ? 24 : 64);
      showIdx = ((now - oracleSpinStart) / 70) % maxC;
      static int lastOrTick = -1;
      if (showIdx != lastOrTick) { lastOrTick = showIdx; playNote(520 + (showIdx % 7) * 90, 15); }
    } else {
      oracleSpinning = false;
      oracleTextStart = now;
      playSecretMelody();
    }
  }

  // ЛЕВАЯ ЗОНА (x = 6..56, y = 24..108): Визуальный артефакт (Карта / Руна / Гексаграмма)
  int artX = 6, artY = 24, artW = 50, artH = 84;
  int artCx = artX + artW / 2, artCy = artY + artH / 2;

  if (oracleMode == 0) {
    display.fillRoundRect(artX, artY, artW, artH, 6, (showIdx < 0 || oracleSpinning) ? 0x18E4 : C_DARK_CARD);
    display.drawRoundRect(artX, artY, artW, artH, 6, C_YELLOW);
    display.drawRoundRect(artX + 3, artY + 3, artW - 6, artH - 6, 4, C_PURPLE);
    if (showIdx < 0 || oracleSpinning) {
      drawStarShape(artCx, artCy, 12, C_YELLOW);
      display.drawCircle(artCx, artCy, 17, C_CYAN);
    } else {
      uint16_t symCol = (showIdx % 3 == 0) ? C_YELLOW : ((showIdx % 3 == 1) ? C_CYAN : C_PINK);
      drawStarShape(artCx, artCy - 8, 11, symCol);
      display.fillCircle(artCx, artCy + 14, 7, C_BLUE);
      display.drawCircle(artCx, artCy + 14, 9, C_YELLOW);
    }
  } else if (oracleMode == 1) {
    display.fillRoundRect(artX + 2, artY + 4, artW - 4, artH - 8, 12, 0x5A23);
    display.drawRoundRect(artX + 2, artY + 4, artW - 4, artH - 8, 12, C_ORANGE);
    display.drawRoundRect(artX + 5, artY + 7, artW - 10, artH - 14, 9, 0x7A21);
    if (showIdx < 0) {
      display.drawCircle(artCx, artCy, 12, C_YELLOW);
    } else {
      drawOdinRuneGlyph(artCx, artCy, showIdx, oracleSpinning ? C_YELLOW : C_ORANGE);
      drawOdinRuneGlyph(artCx + 1, artCy, showIdx, C_YELLOW);
    }
  } else {
    display.fillRoundRect(artX, artY, artW, artH, 6, C_DARK_CARD);
    display.drawRoundRect(artX, artY, artW, artH, 6, C_CYAN);
    int mask = (showIdx < 0) ? 0x3F : (showIdx & 0x3F);
    for (int line = 0; line < 6; line++) {
      int ly = artY + 68 - line * 11;
      bool solid = ((mask >> line) & 1) == 1;
      uint16_t lCol = oracleSpinning ? C_YELLOW : (solid ? C_CYAN : C_GREEN);
      if (solid) {
        display.fillRect(artX + 8, ly, 34, 4, lCol);
      } else {
        display.fillRect(artX + 8, ly, 14, 4, lCol);
        display.fillRect(artX + 28, ly, 14, 4, lCol);
      }
    }
  }

  // ПРАВАЯ ЗОНА (x = 60..156, y = 24..108): Название и плавная автопрокрутка расшифровки
  display.fillRoundRect(60, 24, 96, 84, 5, C_DARK_CARD);
  display.drawRoundRect(60, 24, 96, 84, 5, C_BLUE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  String tHead = oracleSpinning ? "Гадаю..." : oracleCurrentTitle;
  if (u8g2_for_adafruit_gfx.getUTF8Width(tHead.c_str()) > 88) {
    while (tHead.length() > 4 && u8g2_for_adafruit_gfx.getUTF8Width((tHead + ".").c_str()) > 88) tHead.remove(tHead.length() - 1);
    tHead += ".";
  }
  u8g2_for_adafruit_gfx.setCursor(64, 36);
  u8g2_for_adafruit_gfx.print(tHead);
  display.drawFastHLine(63, 39, 90, C_GRAY);

  if (!oracleSpinning) {
    const int boxW = 86;
    const int lineH = 12;
    const int visLines = 5;
    int totalLines = countWrappedLines(oracleCurrentDesc, boxW);
    int extraLines = max(0, totalLines - visLines);
    int maxScroll = extraLines * lineH;
    int scrollPx = 0;

    if (maxScroll > 0) {
      unsigned long durMs = (unsigned long)maxScroll * 65UL;
      unsigned long cycMs = 2200UL + durMs + 2200UL;
      unsigned long ph = (now - oracleTextStart) % cycMs;
      if (ph < 2200UL) scrollPx = 0;
      else if (ph < 2200UL + durMs) scrollPx = (int)(((ph - 2200UL) * (unsigned long)maxScroll) / durMs);
      else scrollPx = maxScroll;
    }

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    drawWrappedUtf8Scrolled(oracleCurrentDesc, 64, 51, boxW, lineH, scrollPx, 48, 104);

    if (maxScroll > 0) {
      int trackH = 58;
      int barH = max(8, (visLines * trackH) / totalLines);
      int barY = 43 + (scrollPx * (trackH - barH)) / maxScroll;
      display.fillRoundRect(152, barY, 2, barH, 1, C_CYAN);
    }
  }

  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(10, 123);
  u8g2_for_adafruit_gfx.print("1:Гадать • 2:Вид гадания");
}
// =========================================================================
// КОНЕЦ БЛОКА 19.3Б-2 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 20.1 ИЗ 25: 366 ПРАЗДНИКОВ (ЯНВ - ИЮН)
// =========================================================================
int dayInfoOffset = 0;

const char* const yearEvents366[366] PROGMEM = {
  "ПРАЗДНИК|Новый год и время подарков!", "ЧУДО|День научной фантастики", "ИСТОРИЯ|День рождения соломинки для коктейля", "ОТКРЫТИЕ|День азбуки Брайля",
  "ПРИРОДА|День рождения снежинки", "СОЧЕЛЬНИК|Рождественский сочельник", "ПРАЗДНИК|Рождество Христово", "КИНО|День детского кино и сказок",
  "ТАНЕЦ|День хореографа и красивых танцев", "ТЕХНИКА|День рождения первого метро", "ПРИРОДА|День заповедников и нацпарков", "СКАЗКА|День рождения Шарля Перро (Золушка)",
  "ТЕХНИКА|День рождения резиновой уточки", "ТРАДИЦИЯ|Старый Новый год", "ИГРА|День рождения шляпы и цилиндра", "МУЗЫКА|Всемирный день группы The Beatles",
  "ОТКРЫТИЕ|День детских изобретений!", "ЗИМА|День снеговика", "ТРАДИЦИЯ|Крещение Господне", "ПРИРОДА|День осведомлённости о пингвинах",
  "ПРАЗДНИК|Международный день объятий", "ВКУСНЯШКА|День рождения попкорна", "ТВОРЧЕСТВО|День ручного письма и красивых букв", "ВКУСНЯШКА|Международный день эскимо!",
  "ПРАЗДНИК|Татьянин день (День студентов)", "СЕМЬЯ|День супругов и семейного тепла", "ИГРА|День рождения Льюиса Кэрролла (Алиса)", "ИГРА|Международный день конструктора LEGO!",
  "ТЕХНИКА|День изобретения автомобиля", "СКАЗКА|День Деда Мороза и Снегурки", "ЧУДО|День фокусников и волшебников",

  "ЧТЕНИЕ|Всемирный день чтения вслух", "ПРИРОДА|День сурка (предсказатель весны)", "СКАЗКА|День рождения Винни-Пуха", "ТЕХНИКА|День рождения резиновых сапожек",
  "УМНИКИ|День эрудита и смекалки", "ИГРА|День рождения куклы Барби", "ТЕХНИКА|День рождения огнетушителя", "НАУКА|День российской науки и открытий",
  "ВКУСНЯШКА|Международный день пиццы!", "СКАЗКА|День рождения Домового", "ТЕХНИКА|День рождения парохода", "НАУКА|День рождения Чарльза Дарвина",
  "ТЕХНИКА|Всемирный день радио", "ПРАЗДНИК|День всех влюблённых и книгодарения", "ПРИРОДА|День бегемота", "ЗИМА|День валенок",
  "ПРАЗДНИК|День спонтанного проявления доброты", "КОСМОС|День открытия планеты Плутон", "ПРИРОДА|Всемирный день защиты китов", "ВКУСНЯШКА|День вишнёвого пирога",
  "ЯЗЫК|Международный день родного языка", "ТЕХНИКА|День рождения компакт-диска", "ПРАЗДНИК|День защитника Отечества", "ИГРА|День рождения настольных игр",
  "НАУКА|День открытия тайны ДНК", "ОТДЫХ|Всемирный день неторопливости", "ПРИРОДА|Международный день полярного медведя", "ЧУДО|День рождения Калейдоскопа",
  "РЕДКИЙ ДЕНЬ|Високосный день (раз в 4 года!)",

  "ПРАЗДНИК|Первый день весны и День кошек!", "ОГОНЬ|День рождения спички", "ПРИРОДА|Всемирный день дикой природы", "ТЕХНИКА|День рождения микрофона",
  "ТЕХНИКА|День рождения степлера", "УЛЫБКА|День зубной феи и здоровых зубок", "ТЕХНИКА|День рождения телефона", "ПРАЗДНИК|Международный женский день (8 Марта)",
  "КОСМОС|День рождения Юрия Гагарина", "СКАЗКА|День облачных слонов", "ТВОРЧЕСТВО|День рождения пластилина", "НАСТРОЕНИЕ|День запрета на уныние!",
  "КОСМОС|День открытия планеты Уран", "МАТЕМАТИКА|Международный день числа Пи", "ПРИРОДА|День защиты бельков (тюленят)", "ТЕХНИКА|День рождения цветного телевизора",
  "ТРАДИЦИЯ|День святого Патрика", "ТЕХНИКА|День рождения электрической бритвы", "МОРЕ|День моряка-подводника", "ПРАЗДНИК|Международный день счастья!",
  "ТЕАТР|Всемирный день кукольного театра", "ПРИРОДА|Всемирный день чистой воды", "ПОГОДА|Всемирный день метеоролога", "НЕБО|День штурманов и авиации",
  "СКАЗКА|День рождения почтовой открытки", "ЧУДО|День рождения воздушного шарика", "ПРАЗДНИК|Всемирный день театра", "ТЕХНИКА|День рождения стиральной машины",
  "ИГРА|День мыльных пузырей", "ПРИРОДА|День защиты Земли", "ЧУДО|День рождения Эйфелевой башни",

  "ЮМОР|День смеха и День птиц!", "КНИГИ|Международный день детской книги", "ТЕХНИКА|День рождения мобильного телефона", "ТЕХНИКА|День рождения интернета",
  "ВКУСНЯШКА|Международный день супа", "ТЕХНИКА|День рождения трамвая", "ЗДОРОВЬЕ|Всемирный день здоровья", "МУЛЬТФИЛЬМЫ|День российской анимации (мультиков)!",
  "ПРИРОДА|День единорога и сказочных зверей", "СЕМЬЯ|День брата и сестры", "ИГРА|День рождения настольного тенниса", "КОСМОС|День космонавтики (Полёт Гагарина!)",
  "МУЗЫКА|Всемирный день рок-н-ролла", "ИГРА|День рождения игры «Скрэббл»", "ИСКУССТВО|Всемирный день искусства", "МУЗЫКА|Всемирный день голоса",
  "ЦИРК|Международный день цирка!", "ИСТОРИЯ|День памятников и древних замков", "ПРИРОДА|День подснежника", "ТЕХНИКА|День рождения велосипеда (первый заезд)",
  "ЧУДО|День рождения мультипликационного Микки", "ПРИРОДА|Международный день Матери-Земли", "КНИГИ|Всемирный день книг и сказок", "ПРИРОДА|День рождения заповедника «Кедровая падь»",
  "ПРИРОДА|Всемирный день пингвинов!", "СКАЗКА|День рождения Ганса Христиана Андерсена", "ИГРА|День рождения кубика и настолок", "ТЕХНИКА|День рождения воздушного змея",
  "ТАНЕЦ|Международный день танца", "ОГОНЬ|День пожарной охраны",

  "ПРАЗДНИК|Праздник Весны и Труда", "СКАЗКА|День рождения доктора Айболита", "КОСМОС|Всемирный день Солнца!", "КОСМОС|День «Звёздных войн» (May the 4th)",
  "МОРЕ|День водолаза и подводных приключений", "ИГРА|День рождения игрушки «Йо-Йо»", "ТЕХНИКА|День радио и связи", "ПТИЦЫ|День перелётных птиц",
  "ПРАЗДНИК|День Великой Победы!", "ЗДОРОВЬЕ|День движения и утренней зарядки", "СКАЗКА|День рождения барона Мюнхгаузена", "ПРИРОДА|День экологического образования",
  "ПРИРОДА|День одуванчика", "ТЕХНИКА|День рождения вазелина и пластыря", "ПРАЗДНИК|Международный день семьи!", "ПРИРОДА|День биографов и историй",
  "ТЕХНИКА|День рождения интернета (WWW)", "ИСТОРИЯ|Международный день музеев", "ТРАДИЦИЯ|День русской печи и пирога", "ПРИРОДА|Всемирный день пчёл!",
  "СЕВЕР|День полярника и белых медведей", "ПРИРОДА|День рождения тюбика для зубной пасты", "ПРИРОДА|Всемирный день черепахи!", "КНИГИ|День славянской письменности и азбуки",
  "СКАЗКА|День полотенца и космических путешествий", "ПРИРОДА|День снежного барса", "КНИГИ|Общероссийский день библиотек", "ГРАНИЦА|День пограничника",
  "ТЕХНИКА|День рождения автомобиля на пару", "ПРИРОДА|День рождения божьей коровки", "ПРИРОДА|Всемирный день попугая",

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
// НАЧАЛО БЛОКА 20.2А ИЗ 25: 366 ПРАЗДНИКОВ (ИЮЛ - ДЕК)
// =========================================================================
  "ЛЕТО|День рождения солнечных очков", "СПОРТ|Международный день спортивного журналиста", "ТЕХНИКА|День рождения первого трактора", "ТЕХНИКА|День рождения бумажного пакетика",
  "ПРИРОДА|День рождения розового фламинго", "ПРАЗДНИК|День рождения Кота-Батона!", "ТРАДИЦИЯ|Иван Купала (праздник лета и воды)", "ПРАЗДНИК|День семьи, любви и верности!",
  "МУЗЫКА|День рождения грампластинки", "ЛЕТО|День полевых цветов", "ВКУСНЯШКА|Всемирный день шоколада!", "ФОТО|День фотографа и красивых снимков",
  "ИГРА|День рождения кубика Рубика", "СКАЗКА|День рождения Мэри Поппинс", "ВКУСНЯШКА|День смородинового варенья", "ТВОРЧЕСТВО|День рисования на асфальте мелками!",
  "МОРЕ|День рождения морского конька", "ИГРА|День рождения игры «Тетрис»!", "ВКУСНЯШКА|День пирожков с малиновым вареньем", "ИГРА|Международный день шахмат!",
  "ЧУДО|День рождения мороженого в стаканчике", "НАУКА|Всемирный день мозга и загадок", "ПРИРОДА|Всемирный день китов и дельфинов!", "ПРИРОДА|День рождения кузнечика",
  "ПРИРОДА|День рождения стрекозы", "НЕБО|День парашютиста", "ВКУСНЯШКА|День рождения гамбургера", "ИСТОРИЯ|День Крещения Руси",
  "ПРИРОДА|Международный день тигра!", "ДРУЖБА|Международный день дружбы!", "СКАЗКА|День рождения Гарри Поттера!",

  "ПРИРОДА|День рождения ёжика", "НЕБО|День воздушно-десантных войск", "ВКУСНЯШКА|День спелого арбуза!", "ТЕХНИКА|День рождения шампанского и лимонада",
  "ТЕХНИКА|Международный день светофора!", "ТЕХНИКА|День железных дорог и поездов", "ПРИРОДА|День рождения маяка", "СПОРТ|Международный день альпинизма",
  "КНИГИ|День книголюбов и интересных историй!", "ОГОНЬ|День рождения спичек", "ТЕХНИКА|День рождения телевизора", "ПРАЗДНИК|Международный день молодёжи",
  "УМНИКИ|Международный день левшей", "ВКУСНЯШКА|Медовый Спас (праздник мёда!)", "ИСТОРИЯ|День археолога и поиска кладов!", "ВКУСНЯШКА|День малинового варенья!",
  "ТРАДИЦИЯ|День рождения русского самовара", "ПУТЕШЕСТВИЯ|День географа и открытий", "ВКУСНЯШКА|Яблочный Спас и День фотографии", "МУЛЬТФИЛЬМЫ|День рождения Чебурашки!",
  "СКАЗКА|День рождения Василисы Премудрой", "ПРАЗДНИК|День Государственного флага РФ", "ПРИРОДА|День полёта божьих коровок", "ВКУСНЯШКА|День рождения картофельных чипсов",
  "ТЕХНИКА|День рождения консервной банки", "ЧУДО|День привлечения удачи!", "КИНО|День российского кино", "ВКУСНЯШКА|Ореховый Спас",
  "ТЕХНИКА|День рождения мотоцикла", "ПРИРОДА|Международный день китовой акулы", "ЖИВОТНЫЕ|День ветеринара (доктора Айболита!)",

  "ПРАЗДНИК|День знаний (1 Сентября!)", "ТЕХНИКА|День рождения шариковой ручки", "СКАЗКА|День рождения Бременских музыкантов", "ИГРА|День рождения игры «Монополия»",
  "ДОБРОТА|Международный день благотворительности", "НЕБО|День полётов на воздушном шаре", "ИСТОРИЯ|День Бородинского сражения", "КНИГИ|Международный день грамотности",
  "КРАСОТА|Международный день красоты", "ПРИРОДА|День разноцветных букетов", "ТЕХНИКА|День граненого стакана", "СЕМЬЯ|День семейного общения",
  "ТЕХНИКА|День программиста (256-й день года!)", "НАУКА|День рождения рентгеновских лучей", "ПРИРОДА|День рождения лесных заповедников", "ПРИРОДА|День охраны озонового слоя",
  "СКАЗКА|День рождения Буратино", "КНИГИ|День рождения электронной книги", "УЛЫБКА|День рождения смайлика :-)!", "ПРИРОДА|День рождения жёлудя и дуба",
  "ИСТОРИЯ|День Куликовской битвы", "ПРИРОДА|Всемирный день без автомобиля", "ОСЕНЬ|День осеннего равноденствия", "СКАЗКА|День рождения Незнайки",
  "КНИГИ|День рождения комикса", "МОРЕ|Всемирный день моря!", "ПРАЗДНИК|День воспитателя и детского сада!", "НАУКА|День атомной энергетики",
  "ЗДОРОВЬЕ|Всемирный день сердца", "ТЕХНИКА|День интернета в России",

  "ПРАЗДНИК|День пожилых людей и День музыки!", "УЛЫБКА|Всемирный день улыбки!", "ПРИРОДА|День грибников и осеннего леса", "КОСМОС|День запуска первого спутника Земли!",
  "ПРАЗДНИК|День учителя!", "ЖИВОТНЫЕ|День барсука", "ПРИРОДА|День осенних листьев", "МОРЕ|День рождения осьминога",
  "ПОЧТА|Всемирный день почты и писем", "ПРИРОДА|День шуршания листьями", "СЕМЬЯ|Международный день девочек", "КОСМОС|День открытия Америки Колумбом",
  "МУЗЫКА|День рождения группы «Битлз»", "ТРАДИЦИЯ|Покров Пресвятой Богородицы", "ЗДОРОВЬЕ|Всемирный день мытья рук!", "ВКУСНЯШКА|Всемирный день хлеба и булочек",
  "ПРИРОДА|День рождения чёрной пантеры", "ТЕХНИКА|День рождения галстука", "ШКОЛА|Всероссийский день лицеиста", "ТЕХНИКА|День рождения радиосвязи",
  "ИГРА|День лабиринта и головоломок!", "ПРИРОДА|Праздник Белых Журавлей", "ПРИРОДА|День рождения снежного барса", "ПРИРОДА|День рождения кенгуру",
  "ТВОРЧЕСТВО|Международный день художника!", "ЧУДО|Праздник приятных неожиданностей!", "МУЛЬТФИЛЬМЫ|Международный день анимации!", "СЕМЬЯ|День бабушек и дедушек!",
  "ТЕХНИКА|День рождения первых компьютеров", "СКАЗКА|День рождения Бабы-Яги", "МОРЕ|Международный день Чёрного моря",

  "ПРИРОДА|День рождения лисички", "ПРИРОДА|День рождения белки", "ВКУСНЯШКА|День рождения сэндвича и бутерброда!", "ПРАЗДНИК|День народного единства!",
  "СКАЗКА|День рождения Карлсона!", "ЖИВОТНЫЕ|День памяти верных питомцев", "ИСТОРИЯ|День рождения трамвая в Москве", "НАУКА|День рентгенолога",
  "ТЕХНИКА|День рождения неоновой вывески", "ИГРА|День рождения конструктора «Лего»", "ПРАЗДНИК|День рождения оригами (бумажных фигурок)!", "ПТИЦЫ|Синичкин день (кормим птичек!)",
  "ДОБРОТА|Всемирный день доброты!", "СКАЗКА|День рождения Астрид Линдгрен (Пеппи)", "ПРИРОДА|День вторичной переработки (бережем лес)", "ДРУЖБА|Международный день дружбы и мира",
  "ЖИВОТНЫЕ|День чёрного кота!", "ПРАЗДНИК|День рождения Деда Мороза!", "ТЕХНИКА|День рождения паровоза", "ПРАЗДНИК|Всемирный день ребёнка!",
  "УЛЫБКА|Всемирный день приветствий!", "СЕМЬЯ|День сыновей!", "ТВОРЧЕСТВО|Международный день акварели!", "ПРИРОДА|День моржа!",
  "ВКУСНЯШКА|День рождения овсяного печенья", "НАУКА|Всемирный день информации", "СКАЗКА|День рождения Чиполлино", "ТЕХНИКА|День рождения марсохода",
  "ЯЗЫК|День рождения буквы «Ё»!", "ЖИВОТНЫЕ|Всемирный день домашних животных!",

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
// КОНЕЦ БЛОКА 20.2А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 20.2Б ИЗ 25: ЭКРАН 14 (КАКОЙ СЕГОДНЯ ДЕНЬ 160x128)
// =========================================================================
int getDayOfYear366(int m, int d) {
  static const int daysBeforeMonth[12] = { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335 };
  if (m < 1 || m > 12) return 0;
  int idx = daysBeforeMonth[m - 1] + (d - 1);
  return constrain(idx, 0, 365);
}

void drawCenteredWrappedUtf8(const String& text, int cardX, int cardY, int cardW, int cardH, int lineHeight) {
  String lines[6];
  int lineCount = 0;
  String line = "", word = "";
  int maxW = cardW - 12;

  for (unsigned int i = 0; i <= text.length(); i++) {
    char c = (i < text.length()) ? text.charAt(i) : ' ';
    if (c == ' ' || c == '\n' || i == text.length()) {
      String testLine = line.length() > 0 ? (line + " " + word) : word;
      if (u8g2_for_adafruit_gfx.getUTF8Width(testLine.c_str()) > maxW && line.length() > 0) {
        if (lineCount < 6) lines[lineCount++] = line;
        line = word;
      } else {
        line = testLine;
      }
      word = "";
      if (c == '\n' && line.length() > 0) {
        if (lineCount < 6) lines[lineCount++] = line;
        line = "";
      }
    } else {
      word += c;
    }
  }
  if (line.length() > 0 && lineCount < 6) lines[lineCount++] = line;

  int totalH = lineCount * lineHeight;
  int startY = cardY + (cardH - totalH) / 2 + lineHeight - 3;
  for (int i = 0; i < lineCount; i++) {
    int lw = u8g2_for_adafruit_gfx.getUTF8Width(lines[i].c_str());
    int lx = cardX + max(6, (cardW - lw) / 2);
    u8g2_for_adafruit_gfx.setCursor(lx, startY + i * lineHeight);
    u8g2_for_adafruit_gfx.print(lines[i]);
  }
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

  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  char headBuf[36];
  snprintf(headBuf, sizeof(headBuf), "%d %s • %s", t.tm_mday, shortMonths[t.tm_mon], evType.c_str());
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  int hw = u8g2_for_adafruit_gfx.getUTF8Width(headBuf);
  u8g2_for_adafruit_gfx.setCursor(max(6, (160 - hw) / 2), 15);
  u8g2_for_adafruit_gfx.print(headBuf);

  display.fillRoundRect(4, 24, 152, 84, 6, C_DARK_CARD);
  display.drawRoundRect(4, 24, 152, 84, 6, C_PINK);
  display.drawRoundRect(6, 26, 148, 80, 4, C_CYAN);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  drawCenteredWrappedUtf8(evTitle, 6, 26, 148, 80, 14);

  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(10, 123);
  u8g2_for_adafruit_gfx.print("1 тап — завтрашний день");
}
// =========================================================================
// КОНЕЦ БЛОКА 20.2Б ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 21 ИЗ 25: ЭКРАН 15 (СОЛНЦЕ) И ЭКРАН 16 (СИСТЕМА 160x128)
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
  int y = 2026, m = 12, d = 17, tzMin = 300;
  if (now >= 1600000000) {
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&now, &t);
    y = t.tm_year + 1900; m = t.tm_mon + 1; d = t.tm_mday;
    struct tm utc; gmtime_r(&now, &utc);
    tzMin = (t.tm_hour - utc.tm_hour) * 60 + (t.tm_min - utc.tm_min);
    if (tzMin < -720) tzMin += 1440;
    if (tzMin > 720) tzMin -= 1440;
  }

  int sr = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 90.833, true);
  int ss = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 90.833, false);
  int sn = (sr + ((ss >= sr) ? (ss - sr) : (ss + 1440 - sr)) / 2) % 1440;
  int lenToday = (ss >= sr) ? (ss - sr) : (ss + 1440 - sr);

  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
  u8g2_for_adafruit_gfx.setCursor(38, 15);
  u8g2_for_adafruit_gfx.print(sunSubPage == 0 ? "СОЛНЦЕ И ДЕНЬ" : "ФОТОЧАС / СУМЕРКИ");

  if (sunSubPage == 0) {
    char bSr[8], bSn[8], bSs[8];
    sprintf(bSr, "%02d:%02d", sr / 60, sr % 60);
    sprintf(bSn, "%02d:%02d", sn / 60, sn % 60);
    sprintf(bSs, "%02d:%02d", ss / 60, ss % 60);

    display.fillRoundRect(6, 23, 148, 22, 4, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(12, 38); u8g2_for_adafruit_gfx.print("Восход:");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(102, 39); u8g2_for_adafruit_gfx.print(bSr);

    display.fillRoundRect(6, 48, 148, 22, 4, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(12, 63); u8g2_for_adafruit_gfx.print("Зенит:");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(102, 64); u8g2_for_adafruit_gfx.print(bSn);

    display.fillRoundRect(6, 73, 148, 22, 4, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
    u8g2_for_adafruit_gfx.setCursor(12, 88); u8g2_for_adafruit_gfx.print("Закат:");
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(102, 89); u8g2_for_adafruit_gfx.print(bSs);

    char lenStr[28];
    snprintf(lenStr, sizeof(lenStr), "День: %d ч %02d м", lenToday / 60, lenToday % 60);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    int lw = u8g2_for_adafruit_gfx.getUTF8Width(lenStr);
    u8g2_for_adafruit_gfx.setCursor((160 - lw) / 2, 108);
    u8g2_for_adafruit_gfx.print(lenStr);
  } else {
    int dawn = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, true);
    int dusk = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, false);
    int ghAm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, true);
    int ghPm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, false);
    char buf[32];

    display.fillRoundRect(6, 23, 148, 26, 4, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(10, 34); u8g2_for_adafruit_gfx.print("Утр. золотой час:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    sprintf(buf, "%02d:%02d - %02d:%02d", sr / 60, sr % 60, ghAm / 60, ghAm % 60);
    u8g2_for_adafruit_gfx.setCursor(10, 46); u8g2_for_adafruit_gfx.print(buf);

    display.fillRoundRect(6, 52, 148, 26, 4, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(10, 63); u8g2_for_adafruit_gfx.print("Веч. золотой час:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    sprintf(buf, "%02d:%02d - %02d:%02d", ghPm / 60, ghPm % 60, ss / 60, ss % 60);
    u8g2_for_adafruit_gfx.setCursor(10, 75); u8g2_for_adafruit_gfx.print(buf);

    display.fillRoundRect(6, 81, 148, 26, 4, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(10, 92); u8g2_for_adafruit_gfx.print("Сумерки (гражд.):");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    sprintf(buf, "%02d:%02d - %02d:%02d", dawn / 60, dawn % 60, dusk / 60, dusk % 60);
    u8g2_for_adafruit_gfx.setCursor(10, 104); u8g2_for_adafruit_gfx.print(buf);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(14, 123);
  u8g2_for_adafruit_gfx.print("1 тап — сменить режим");
}

void drawSystemPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(44, 15);
  u8g2_for_adafruit_gfx.print("СИСТЕМА V8.1");

  display.fillRoundRect(6, 23, 148, 28, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(10, 34);
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED) {
    String ssid = WiFi.SSID();
    if (ssid.length() > 14) ssid = ssid.substring(0, 14);
    u8g2_for_adafruit_gfx.print("Wi-Fi: " + ssid);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(10, 47);
    u8g2_for_adafruit_gfx.print(WiFi.localIP().toString());
  } else {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(10, 34);
    u8g2_for_adafruit_gfx.print("Режим: Офлайн");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(10, 47);
    u8g2_for_adafruit_gfx.print("192.168.4.1");
  }

  float cpuTemp = temperatureRead();
  uint32_t freeKb = ESP.getFreeHeap() / 1024;
  display.fillRoundRect(6, 54, 148, 22, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(10, 69);
  char hwBuf[32];
  snprintf(hwBuf, sizeof(hwBuf), "CPU:%.0f°C  RAM:%luK", cpuTemp, (unsigned long)freeKb);
  u8g2_for_adafruit_gfx.print(hwBuf);

  unsigned long upSec = millis() / 1000UL;
  display.fillRoundRect(6, 79, 148, 22, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(10, 94);
  char upBuf[32];
  snprintf(upBuf, sizeof(upBuf), "Аптайм: %luч %02luм", upSec / 3600UL, (upSec % 3600UL) / 60UL);
  u8g2_for_adafruit_gfx.print(upBuf);

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(16, 118);
  u8g2_for_adafruit_gfx.print("http://kotbaton.local");
}
// =========================================================================
// КОНЕЦ БЛОКА 21 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.1А ИЗ 25: ЯДРО 16-BIT ОТКРЫТОК (ПАЛИТРА, НЕБО, ОБЛАКА)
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

  if (month == 12 || (month == 1 && day <= 8 && day != 7)) return 1;
  if (month == 1 && day == 7)  return 2;
  if (month == 2 && day == 23) return 3;
  if (month == 3 && day == 8)  return 4;
  if (month == 5 && day == 1)  return 5;
  if (month == 5 && day == 9)  return 6;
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
  static const uint16_t pal[32] = {
    0x0000, 0x0841, 0xFFFF, 0xAD55, 0x39E7, 0xE041, 0xFD20, 0xFFE0,
    0x7A21, 0xC444, 0x5E7F, 0x1B5B, 0x2EE6, 0x1544, 0xFB38, 0x7A5D,
    0x8800, 0xB300, 0xFDE8, 0x5A23, 0x2965, 0x7BCF, 0xDEFB, 0x0320,
    0x6F2A, 0xFCA6, 0xF81F, 0x07FF, 0x41A1, 0x9B26, 0x1082, 0xF7BE
  };
  return pal[idx & 0x1F];
}

void drawSprite16(const uint8_t* data, int w, int h, int cx, int cy, int scale, bool flipX, uint8_t swapFrom = 0, uint16_t swapTo = 0) {
  int x0 = cx - (w * scale) / 2;
  int y0 = cy - (h * scale) / 2;
  for (int y = 0; y < h; y++) {
    int py = y0 + y * scale;
    if (py >= 128 || py + scale <= 0) continue;
    for (int x = 0; x < w; x++) {
      int sx = flipX ? (w - 1 - x) : x;
      uint8_t idx = pgm_read_byte(data + y * w + sx);
      if (idx == 0) continue;
      uint16_t col = (swapFrom > 0 && idx == swapFrom) ? swapTo : getSpritePalColor(idx);
      spr.fillRect(x0 + x * scale, py, scale, scale, col);
    }
  }
}

void fillDitherRect(int x0, int y0, int w, int h, uint16_t c1, uint16_t c2, uint8_t step = 2) {
  spr.fillRect(x0, y0, w, h, c1);
  for (int y = y0; y < y0 + h; y += step) {
    int shift = ((y / step) % 2) * step;
    for (int x = x0 + shift; x < x0 + w; x += step * 2) {
      spr.fillRect(x, y, step, step, c2);
    }
  }
}

void drawSoftGlow(int cx, int cy, int r, uint16_t glowCol, uint16_t bgCol) {
  for (int dy = -r; dy <= r; dy += 2) {
    int py = cy + dy;
    if (py < 0 || py >= 128) continue;
    int hw = (int)sqrtf((float)(r * r - dy * dy));
    uint8_t alpha = 150 - (abs(dy) * 140) / max(1, r);
    uint16_t c = blend565(alpha, bgCol, glowCol);
    spr.drawFastHLine(max(0, cx - hw), py, min(160 - max(0, cx - hw), hw * 2), c);
  }
}

void drawPixelCloud(int cx, int cy, uint16_t cLight, uint16_t cMain, uint16_t cShad) {
  static const uint8_t clMap[8][18] PROGMEM = {
    {0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0},
    {0,0,0,0,1,1,2,2,2,2,2,1,1,0,0,0,0,0},
    {0,0,1,1,2,2,2,3,3,3,2,2,2,1,1,0,0,0},
    {0,1,2,2,3,3,3,3,3,3,3,3,3,3,2,1,0,0},
    {1,2,3,3,3,3,3,3,3,3,3,3,3,3,3,3,1,0},
    {1,3,3,4,4,3,3,3,3,3,3,3,4,4,3,3,3,1},
    {0,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,1,0},
    {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0}
  };
  int x0 = cx - 9, y0 = cy - 4;
  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 18; x++) {
      uint8_t v = pgm_read_byte(&clMap[y][x]);
      if (!v) continue;
      uint16_t col = (v == 1) ? 0x18E4 : (v == 2) ? cLight : (v == 3) ? cMain : cShad;
      spr.drawPixel(x0 + x, y0 + y, col);
    }
  }
}

void drawPostcardSky(uint8_t dayPhase, bool isRain, uint8_t season) {
  uint16_t topCol, botCol;
  if (isRain) {
    if (dayPhase == 0) { topCol = 0x0822; botCol = 0x18A4; }
    else               { topCol = 0x39E7; botCol = 0x6B4D; }
  } else if (dayPhase == 1) {
    topCol = (season == 0) ? 0x4C59 : 0x3D5D;
    botCol = (season == 0) ? 0xCEBF : 0xFDE8;
  } else if (dayPhase == 2) {
    topCol = (season == 0) ? 0x3B98 : 0x1C9F;
    botCol = (season == 0) ? 0xBDFD : 0x8F1F;
  } else if (dayPhase == 3) {
    topCol = 0x28C8; botCol = 0xFB44;
  } else {
    topCol = 0x0821; botCol = 0x1084;
  }
  for (int y = 0; y < 78; y++) {
    spr.drawFastHLine(0, y, 160, blend565((y * 255) / 78, botCol, topCol));
  }

  if (!isRain) {
    if (dayPhase == 0 || dayPhase == 3) {
      int count = (dayPhase == 0) ? 24 : 8;
      for (int i = 0; i < count; i++) {
        int sx = (i * 37 + 11) % 154 + 3;
        int sy = (i * 19 + 7) % 48 + 3;
        spr.drawPixel(sx, sy, ((millis() / 350 + i) % 3 == 0) ? 0xFFE0 : 0xFFFF);
      }
    }
    if (dayPhase == 0) {
      for (int dy = -6; dy <= 6; dy++) {
        int hw = (int)sqrtf((float)(36 - dy * dy));
        spr.drawFastHLine(28 - hw, 16 + dy, hw * 2, 0xFFF0);
      }
    } else if (dayPhase == 1 || dayPhase == 2) {
      int sy = (dayPhase == 1) ? 25 : 14;
      drawSoftGlow(28, sy, 12, 0xFFE0, topCol);
      for (int dy = -5; dy <= 5; dy++) {
        int hw = (int)sqrtf((float)(25 - dy * dy));
        spr.drawFastHLine(28 - hw, sy + dy, hw * 2, 0xFFFF);
      }
    }
  }

  if (dayPhase != 0) {
    uint16_t cLight = isRain ? 0x8410 : (dayPhase == 3) ? 0xFFE0 : 0xFFFF;
    uint16_t cMain  = isRain ? 0x5AEB : (dayPhase == 3) ? 0xFDB2 : 0xEFDF;
    uint16_t cShad  = isRain ? 0x39E7 : (dayPhase == 3) ? 0xD3A6 : 0xBDF7;
    drawPixelCloud(50, 13, cLight, cMain, cShad);
    drawPixelCloud(102, 10, cLight, cMain, cShad);
    drawPixelCloud(142, 16, cLight, cMain, cShad);
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.1А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.1Б ИЗ 25: ФУНКЦИИ ЛАНДШАФТА (ГОРЫ, ДЕРЕВЬЯ, КУСТЫ, КРЫШИ)
// =========================================================================
void drawPixelMountain(int peakX, int peakY, int baseW, int baseY, uint16_t rockLight, uint16_t rockDark, uint16_t snowCol) {
  int h = baseY - peakY;
  if (h <= 0) return;
  for (int dy = 0; dy <= h; dy++) {
    int y = peakY + dy;
    int jagL = ((dy * 5) % 3) - 1;
    int jagR = ((dy * 7) % 3) - 1;
    int halfW = (dy * (baseW / 2)) / h;
    int xL = peakX - halfW + jagL;
    int xR = peakX + halfW + jagR;
    int ridgeX = peakX + ((dy * 3) % 5) - 2;
    if (xL < ridgeX) spr.drawFastHLine(xL, y, ridgeX - xL, rockLight);
    if (xR > ridgeX) spr.drawFastHLine(ridgeX, y, xR - ridgeX, rockDark);
    int snowLimit = (h * 42) / 100 + ((dy * 2) % 3);
    if (dy < snowLimit && xR > xL) {
      spr.drawFastHLine(xL + 1, y, max(1, ridgeX - xL), snowCol);
      if (xR > ridgeX) spr.drawFastHLine(ridgeX, y, xR - ridgeX, blend565(90, snowCol, rockDark));
    }
    spr.drawPixel(xL, y, 0x0841);
    spr.drawPixel(xR, y, 0x0841);
  }
}

void drawPixelTree(int cx, int bottomY, uint16_t cLight, uint16_t cMain, uint16_t cShad) {
  static const uint8_t treeMap[22][16] PROGMEM = {
    {0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0},{0,0,0,1,1,2,2,2,2,3,3,1,1,0,0,0},
    {0,0,1,2,2,2,2,2,3,3,3,3,3,1,0,0},{0,1,2,2,2,2,2,3,3,3,3,3,4,3,1,0},
    {0,1,2,2,2,2,3,3,3,3,3,4,4,4,1,0},{1,2,2,2,2,3,3,3,3,3,3,4,4,4,4,1},
    {1,2,2,2,3,3,3,3,3,3,4,4,4,4,4,1},{1,2,3,3,3,3,3,3,3,4,4,4,4,4,4,1},
    {0,1,3,3,3,3,3,3,4,4,4,4,4,4,1,0},{0,1,1,3,3,3,3,4,4,4,4,4,4,1,1,0},
    {0,0,1,3,3,4,4,4,4,4,4,4,4,1,0,0},{0,0,0,1,1,1,4,4,4,4,1,1,1,0,0,0},
    {0,0,0,0,0,1,1,5,6,1,1,0,0,0,0,0},{0,0,0,0,0,0,1,5,6,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,5,6,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,5,6,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,5,6,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,5,6,1,0,0,0,0,0,0},
    {0,0,0,0,0,1,5,5,6,6,1,0,0,0,0,0},{0,0,0,0,1,1,1,1,1,1,1,1,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  };
  int x0 = cx - 8, y0 = bottomY - 21;
  for (int y = 0; y < 22; y++) {
    for (int x = 0; x < 16; x++) {
      uint8_t v = pgm_read_byte(&treeMap[y][x]);
      if (!v) continue;
      uint16_t col = (v == 1) ? 0x0841 : (v == 2) ? cLight : (v == 3) ? cMain : (v == 4) ? cShad : (v == 5) ? 0x9B26 : 0x5A23;
      spr.drawPixel(x0 + x, y0 + y, col);
    }
  }
}

void drawPixelBush(int cx, int bottomY, uint16_t col, bool snow, uint16_t flowerCol = 0) {
  static const uint8_t bushMap[7][12] PROGMEM = {
    {0,0,0,1,1,0,0,1,1,0,0,0},{0,0,1,2,2,1,1,2,2,1,0,0},
    {0,1,2,2,2,2,2,2,2,2,1,0},{1,2,2,3,2,2,2,2,3,2,2,1},
    {1,4,2,2,2,3,2,2,2,2,4,1},{0,1,1,1,1,1,1,1,1,1,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0}
  };
  int x0 = cx - 6, y0 = bottomY - 6;
  uint16_t cShad = blend565(100, col, 0x0841);
  for (int y = 0; y < 7; y++) {
    for (int x = 0; x < 12; x++) {
      uint8_t v = pgm_read_byte(&bushMap[y][x]);
      if (!v) continue;
      uint16_t c = (v == 1) ? 0x0841 : (snow && y <= 2) ? 0xFFFF : (v == 3 && flowerCol > 0) ? flowerCol : (v == 4) ? cShad : col;
      spr.drawPixel(x0 + x, y0 + y, c);
    }
  }
}

void drawPixelRock(int x, int y, int w, int h, bool snow) {
  int hw = max(3, w / 2);
  for (int dy = 0; dy < h; dy++) {
    int inset = (dy == h - 1) ? 2 : (dy == 0 ? 1 : 0);
    int rowY = y - dy, xL = x - hw + inset, xR = x + hw - inset;
    if (xR > xL) {
      uint16_t c = (dy > h / 2) ? 0xAD55 : 0x6B4D;
      if (snow && dy >= h - 1) c = 0xFFFF;
      spr.drawFastHLine(xL, rowY, xR - xL, c);
      spr.drawPixel(xL, rowY, 0x0841);
      spr.drawPixel(xR, rowY, 0x0841);
    }
  }
  spr.drawFastHLine(x - hw + 1, y, hw * 2 - 2, 0x0841);
}

void drawPixelStump(int cx, int bottomY, bool snow) {
  spr.fillRect(cx - 4, bottomY - 5, 8, 5, 0x7A21); spr.drawRect(cx - 4, bottomY - 5, 8, 5, 0x0841);
  spr.fillRect(cx - 3, bottomY - 6, 6, 2, snow ? 0xFFFF : 0xC444);
}

void drawPixelHaystack(int cx, int bottomY, bool snow) {
  for (int dy = 0; dy < 7; dy++) {
    int hw = 6 - dy / 2;
    uint16_t c = (snow && dy >= 4) ? 0xFFFF : ((dy % 2 == 0) ? 0xFFE0 : 0xFD20);
    spr.drawFastHLine(cx - hw, bottomY - dy, hw * 2, c);
    spr.drawPixel(cx - hw, bottomY - dy, 0x0841);
    spr.drawPixel(cx + hw, bottomY - dy, 0x0841);
  }
}

void drawPixelMushroom(int x, int y, bool redCap) {
  spr.drawFastVLine(x, y - 2, 2, 0xFFFF);
  spr.fillRect(x - 2, y - 4, 5, 2, redCap ? 0xE041 : 0xC444);
}

void drawPixelRoof(int x0, int yBot, int w, int h, uint16_t col, bool snow) {
  uint16_t cShad = blend565(90, col, 0x0841);
  for (int dy = 0; dy < h; dy++) {
    int inset = (dy * (w / 3)) / max(1, h);
    int rowW = w - inset * 2;
    spr.drawFastHLine(x0 + inset, yBot - dy, rowW, (dy % 3 == 0) ? cShad : col);
    spr.drawPixel(x0 + inset, yBot - dy, 0x0841);
    spr.drawPixel(x0 + w - inset - 1, yBot - dy, 0x0841);
  }
  spr.drawFastHLine(x0, yBot, w, 0x0841);
  if (snow) spr.drawFastHLine(x0 + 1, yBot - 1, w - 2, 0xFFFF);
}

void drawRainPuddle(int cx, int cy, int rx, uint16_t waterCol, uint32_t ms) {
  for (int dy = -2; dy <= 2; dy++) {
    int hw = (int)(sqrtf((float)(4 - dy * dy)) * (rx / 2.0f));
    spr.drawFastHLine(cx - hw, cy + dy, hw * 2, waterCol);
  }
  int ripple = ((ms / 180) % max(3, rx - 1));
  spr.drawFastHLine(cx - ripple, cy, ripple * 2, 0xFFFF);
}
// =========================================================================
// КОНЕЦ БЛОКА 22.1Б ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.2А ИЗ 25: БИОМ 0 (ВОКЗАЛ — УКРУПНЁННЫЙ ПОЕЗД И ЛЮДИ)
// =========================================================================
const uint8_t spr_locomotive[26][48] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,2,2,2,2,3,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,4,4,4,4,1,0,0,0,0,0,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,5,5,1,0,0,0,0,0,0,0,0,0},
  {0,1,16,5,5,5,5,5,5,5,5,5,5,5,16,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,5,5,1,0,0,0,0,0,0,0,0,0},
  {1,16,5,5,5,5,5,5,5,5,5,5,5,5,5,16,1,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,1,5,5,1,0,0,0,0,0,0,0,0,0},
  {1,5,5,10,10,10,10,1,10,10,10,10,5,5,5,5,1,0,0,0,0,0,0,0,0,1,7,7,7,1,0,0,0,0,0,1,4,4,1,0,0,0,0,0,0,0,0,0},
  {1,5,5,10,2,10,10,1,10,2,10,10,5,5,5,5,1,1,1,1,1,1,1,1,1,1,7,7,7,1,1,1,1,1,1,1,4,4,1,1,1,0,0,0,0,0,0,0},
  {1,5,5,10,10,10,10,1,10,10,10,10,5,5,5,5,1,4,4,4,4,4,7,4,4,4,4,4,4,4,7,4,4,4,4,4,4,4,4,4,7,1,0,0,0,0,0,0},
  {1,5,5,10,10,10,10,1,10,10,10,10,5,5,5,5,1,4,3,3,3,3,7,4,3,3,3,3,3,3,7,4,3,3,3,3,3,3,3,4,7,1,0,0,0,0,0,0},
  {1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,4,4,4,4,4,7,4,4,4,4,4,4,4,7,4,4,4,4,4,4,4,4,4,4,4,1,0,0,0,0,0},
  {1,5,5,5,7,7,7,7,7,7,7,5,5,5,5,5,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,7,2,1,0,0,0,0},
  {1,16,5,5,5,5,5,5,5,5,5,5,5,5,5,16,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,7,2,1,0,0,0,0},
  {1,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,7,2,1,0,0,0,0},
  {1,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,1,0,0,0,0,0},
  {1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,1,1,0,0},
  {1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,4,4,1,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4,4,1,0},
  {0,0,1,2,2,2,1,0,0,1,2,2,2,2,2,1,0,0,1,2,2,2,2,2,1,0,0,1,2,2,2,1,0,0,1,2,2,2,1,0,0,1,1,1,1,1,0,0},
  {0,1,2,5,5,5,2,1,1,2,5,2,2,2,5,2,1,1,2,5,2,2,2,5,2,1,1,2,5,5,5,2,1,1,2,5,5,5,2,1,0,0,0,0,0,0,0,0},
  {0,1,2,5,7,5,2,1,1,2,2,7,7,7,2,2,1,1,2,2,7,7,7,2,2,1,1,2,5,7,5,2,1,1,2,5,7,5,2,1,0,0,0,0,0,0,0,0},
  {0,1,2,5,5,5,2,1,1,2,5,2,2,2,5,2,1,1,2,5,2,2,2,5,2,1,1,2,5,5,5,2,1,1,2,5,5,5,2,1,0,0,0,0,0,0,0,0},
  {0,0,1,2,2,2,1,0,0,1,2,2,2,2,2,1,0,0,1,2,2,2,2,2,1,0,0,1,2,2,2,1,0,0,1,2,2,2,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,1,1,1,0,0,0,0,1,1,1,1,1,0,0,0,0,1,1,1,1,1,0,0,0,0,1,1,1,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_person[3][20][14] PROGMEM = {
  {
    {0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,1,8,8,8,8,1,0,0,0,0,0},{0,0,1,1,1,1,1,1,1,1,0,0,0,0},
    {0,0,0,1,18,18,18,18,1,0,0,0,0,0},{0,0,0,1,18,18,1,18,1,0,0,0,0,0},{0,0,0,1,18,18,14,18,1,0,0,0,0,0},
    {0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,1,11,11,2,2,11,11,1,0,0,0,0},{0,1,11,11,11,7,2,11,11,11,1,0,0,0},
    {0,1,11,1,11,11,11,11,1,11,1,0,0,0},{0,1,18,1,11,11,11,11,1,18,1,1,1,0},{0,0,1,1,11,11,11,11,1,8,8,8,8,1},
    {0,0,0,1,4,4,4,4,1,8,7,7,8,1},{0,0,0,1,4,4,4,4,1,8,8,8,8,1},{0,0,0,1,4,4,4,4,1,8,8,8,8,1},
    {0,0,0,1,4,1,1,4,1,1,1,1,1,0},{0,0,0,1,4,1,1,4,1,0,0,0,0,0},{0,0,0,1,8,1,1,8,1,0,0,0,0,0},
    {0,0,0,1,1,1,1,1,1,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,1,8,8,8,8,1,0,0,0,0,0},{0,0,1,1,1,1,1,1,1,1,0,0,0,0},
    {0,0,0,1,18,18,18,18,1,0,0,0,0,0},{0,0,0,1,18,18,1,18,1,0,0,0,0,0},{0,0,0,1,18,18,14,18,1,0,0,0,0,0},
    {0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,1,11,11,2,2,11,11,1,0,0,0,0},{0,1,11,11,11,7,2,11,11,11,1,0,0,0},
    {0,1,18,1,11,11,11,11,1,11,1,0,0,0},{0,0,1,1,11,11,11,11,1,18,1,1,1,0},{0,0,0,1,11,11,11,11,1,8,8,8,8,1},
    {0,0,0,1,4,4,4,4,1,8,7,7,8,1},{0,0,1,4,4,1,1,4,4,8,8,8,8,1},{0,1,4,4,1,0,0,1,4,1,1,1,1,0},
    {1,4,4,1,0,0,0,0,1,4,4,1,0,0},{1,8,1,0,0,0,0,0,0,1,8,1,0,0},{1,1,1,0,0,0,0,0,0,1,1,1,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,1,1,1,1,0,0,0,1,1,0},{0,0,0,1,8,8,8,8,1,0,1,18,1,0},{0,0,1,1,1,1,1,1,1,1,1,11,1,0},
    {0,0,0,1,18,18,18,18,1,1,11,11,1,0},{0,0,0,1,18,18,1,18,1,11,11,1,0,0},{0,0,0,1,18,18,14,18,1,11,1,0,0,0},
    {0,0,0,0,1,1,1,1,1,1,0,0,0,0},{0,0,1,11,11,2,2,11,11,1,0,0,0,0},{0,1,11,11,11,7,2,11,11,1,0,0,0,0},
    {0,1,11,1,11,11,11,11,1,0,0,0,0,0},{0,1,18,1,11,11,11,11,1,0,0,0,0,0},{0,0,1,1,11,11,11,11,1,0,0,0,0,0},
    {0,0,0,1,4,4,4,4,1,0,0,0,0,0},{0,0,0,1,4,4,4,4,1,0,0,0,0,0},{0,0,0,1,4,4,4,4,1,0,0,0,0,0},
    {0,0,0,1,4,1,1,4,1,0,0,0,0,0},{0,0,0,1,4,1,1,4,1,0,0,0,0,0},{0,0,0,1,8,1,1,8,1,0,0,0,0,0},
    {0,0,0,1,1,1,1,1,1,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

void drawStationWagon(int cx, int cy, bool lightsOn, int doorOpenPx) {
  int w = 64, h = 25;
  int x0 = cx - w / 2, y0 = cy - h / 2;
  spr.fillRect(x0 + w, y0 + 18, 4, 2, 0x0841);
  spr.fillRect(x0 + 8, y0 + h - 2, 14, 4, 0x0841);
  spr.fillRect(x0 + w - 22, y0 + h - 2, 14, 4, 0x0841);

  spr.fillRect(x0 + 1, y0 - 1, w - 2, 2, 0x7BCF);
  spr.fillRect(x0, y0, w, h, 0x1544);
  spr.drawRect(x0, y0, w, h, 0x0841);
  spr.fillRect(x0 + 1, y0 + 14, w - 2, 2, 0xFFE0);

  uint16_t winCol = lightsOn ? 0xFFE0 : 0x2965;
  int wx[4] = {x0 + 5, x0 + 16, x0 + 42, x0 + 53};
  for (int i = 0; i < 4; i++) {
    spr.fillRect(wx[i], y0 + 4, 7, 8, 0x0841);
    spr.fillRect(wx[i] + 1, y0 + 5, 5, 6, winCol);
  }

  int dx = x0 + 27, dw = 10;
  spr.fillRect(dx, y0 + 4, dw, 20, 0x0841);
  if (doorOpenPx > 0) spr.fillRect(dx + 1, y0 + 5, dw - 2, 18, 0xFFE0);
  int leafW = max(1, (dw / 2) - doorOpenPx);
  spr.fillRect(dx + 1, y0 + 5, leafW, 18, 0x2EE6);
  spr.fillRect(dx + dw - 1 - leafW, y0 + 5, leafW, 18, 0x2EE6);
}
// =========================================================================
// КОНЕЦ БЛОКА 22.2А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.2Б ИЗ 25: БИОМ 0 (СЦЕНА СТАНЦИИ 160x128)
// =========================================================================
void drawBiome0_Station(uint8_t hour, uint8_t minute, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool lampsOn = (isNight || dayPhase == 3 || isRain);
  drawPostcardSky(dayPhase, isRain, season);

  uint16_t tL = (season == 0) ? 0xFFFF : (season == 1) ? 0x6F2A : (season == 2) ? 0x6F2A : 0xFFE0;
  uint16_t tM = (season == 0) ? 0xDEFB : (season == 1) ? 0x2EE6 : (season == 2) ? 0x2EE6 : 0xFD20;
  uint16_t tS = (season == 0) ? 0x7BCF : (season == 1) ? 0x1544 : (season == 2) ? 0x1544 : 0xB300;
  drawPixelTree(9, 78, tL, tM, tS);
  drawPixelTree(151, 78, tL, tM, tS);

  uint16_t wallMain = isNight ? 0x6183 : 0xB307;
  uint16_t wallBrick = isNight ? 0x4102 : 0x8800;
  fillDitherRect(18, 35, 124, 43, wallMain, wallBrick, 2);
  spr.drawRect(18, 35, 124, 43, 0x0841);

  uint16_t roofCol = (season == 0) ? 0xFFFF : 0x5183;
  drawPixelRoof(14, 35, 132, 12, roofCol, season == 0);
  spr.fillRect(66, 14, 28, 13, 0x7A21); spr.drawRect(66, 14, 28, 13, 0x0841);
  drawPixelRoof(63, 14, 34, 8, roofCol, season == 0);
  spr.fillRect(71, 24, 18, 15, 0x0841); spr.fillRect(72, 25, 16, 13, 0xFFFF);
  float angM = (minute / 60.0f) * 6.28318f - 1.5708f;
  float angH = (((hour % 12) + minute / 60.0f) / 12.0f) * 6.28318f - 1.5708f;
  spr.drawLine(80, 31, 80 + (int)roundf(cosf(angH) * 4), 31 + (int)roundf(sinf(angH) * 4), 0x0841);
  spr.drawLine(80, 31, 80 + (int)roundf(cosf(angM) * 5), 31 + (int)roundf(sinf(angM) * 5), 0xE041);

  uint16_t winCol = lampsOn ? 0xFFE0 : 0x3A6E;
  int winX[4] = {28, 46, 104, 122};
  for (int i = 0; i < 4; i++) {
    bool lit = lampsOn && (!isNight || i == 1 || i == 2);
    spr.fillRect(winX[i], 45, 9, 12, 0x0841);
    spr.fillRect(winX[i] + 1, 46, 7, 10, lit ? winCol : 0x2104);
  }
  spr.fillRect(69, 49, 22, 29, 0x18E3); spr.drawRect(69, 49, 22, 29, 0x0841);
  spr.fillRect(14, 62, 132, 4, 0x5A23); spr.drawRect(14, 62, 132, 4, 0x0841);

  uint16_t platC1 = isRain ? 0x6B4D : 0x9CF3;
  uint16_t platC2 = isRain ? 0x528A : 0x7BCF;
  fillDitherRect(0, 78, 160, 18, platC1, platC2, 2);
  spr.fillRect(0, 94, 160, 2, 0xFFE0);
  if (isRain) drawRainPuddle(36, 87, 10, 0x3A6E, ms);

  fillDitherRect(0, 96, 160, 19, (season == 0) ? 0xDEFB : 0x4A49, (season == 0) ? 0xFFFF : 0x39E7, 2);
  for (int x = 3; x < 160; x += 9) spr.fillRect(x, 102, 5, 9, 0x41A1);
  spr.fillRect(0, 103, 160, 2, 0xDEFB);
  spr.fillRect(0, 109, 160, 2, 0xDEFB);

  uint16_t groundC1 = (season == 0) ? 0xFFFF : (season == 3) ? 0xC3A2 : 0x2545;
  uint16_t groundC2 = (season == 0) ? 0xDEFB : (season == 3) ? 0x9B26 : 0x1544;
  fillDitherRect(0, 115, 160, 13, groundC1, groundC2, 2);
  drawPixelBush(16, 121, tM, season == 0, 0xFFE0);
  drawPixelBush(142, 122, tM, season == 0, 0xFB38);

  int lampX[3] = {14, 106, 146};
  for (int i = 0; i < 3; i++) {
    int lx = lampX[i];
    if (lampsOn) drawSoftGlow(lx, 56, 10, 0xFFE0, platC1);
    spr.fillRect(lx, 59, 2, 23, 0x0841);
    spr.fillRect(lx - 2, 54, 5, 6, lampsOn ? 0xFFE0 : 0x8410);
  }

  uint32_t t = ms % 16500;
  int frameWalk = (ms / 200) % 2;
  int locoX = -95;
  bool wagonLights = false;
  int doorOpen = 0;

  if (isNight) {
    int guardX = 80 + (int)(sinf(ms / 2200.0f) * 42.0f);
    bool guardLeft = cosf(ms / 2200.0f) < 0;
    int beamDir = guardLeft ? -1 : 1;
    for (int dx = 1; dx <= 16; dx++) {
      spr.drawFastVLine(guardX + beamDir * (4 + dx), 84 - dx / 4, 2 + dx / 3, 0xFFE0);
    }
    drawSprite16(&spr_person[frameWalk][0][0], 14, 20, guardX, 82, 1, guardLeft, 11, 0xFD20);
    uint32_t tn = ms % 9200;
    if (tn < 8200) locoX = -42 + (int)((tn * 285) / 8200);
  } else {
    if (t >= 3000 && t < 6000) {
      float k = (t - 3000) / 3000.0f;
      k = 1.0f - (1.0f - k) * (1.0f - k);
      locoX = -42 + (int)(k * 156);
    } else if (t >= 6000 && t < 11000) {
      locoX = 114; wagonLights = true;
      if (t < 6600) doorOpen = ((t - 6000) * 4) / 600;
      else if (t > 10400) doorOpen = ((11000 - t) * 4) / 600;
      else doorOpen = 4;
    } else if (t >= 11000 && t < 14500) {
      float k = (t - 11000) / 3500.0f;
      locoX = 114 + (int)(k * k * 170); wagonLights = true;
    }

    int guardPose = (t >= 10500 && t < 13500) ? 2 : 0;
    drawSprite16(&spr_person[guardPose][0][0], 14, 20, 134, 81, 1, true, 11, 0xE041);

    uint16_t coats[2] = {0x1B5B, 0x2EE6};
    if (t < 9800) {
      for (int p = 0; p < 2; p++) {
        int px = 76 + p * 6, py = 74, pf = 0;
        uint32_t enterT = 6800 + p * 750;
        if (t < 2800) {
          float k = t / 2800.0f;
          px = (76 + p * 6) - (int)(k * (22 - p * 5));
          py = 74 + (int)(k * 9);
          pf = (frameWalk + p) % 2;
        } else if (t < enterT) {
          px = 54 + p * 10; py = 83;
        } else if (t < enterT + 850) {
          px = 56; py = 83 + ((t - enterT) * 6) / 850;
          pf = frameWalk;
        } else px = -30;
        if (px > 0) drawSprite16(&spr_person[pf][0][0], 14, 20, px, py, 1, false, 11, coats[p]);
      }
    }
  }

  if (locoX > -90 && locoX < 255) {
    drawStationWagon(locoX - 58, 96, wagonLights, doorOpen);
    drawSprite16(&spr_locomotive[0][0], 48, 26, locoX, 94, 1, false);
    for (int s = 0; s < 3; s++) {
      uint32_t age = (ms / 18 + s * 10) % 36;
      spr.fillCircle(locoX + 14 - age / 2, 78 - age / 2, 2 + age / 13, 0xFFFF);
    }
    if (lampsOn) {
      for (int dx = 0; dx < 22; dx++) spr.drawFastVLine(locoX + 25 + dx, 94 - dx / 4, 2 + dx / 2, 0xFFE0);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.2Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.3А ИЗ 25: БИОМ 1 (МЕГАПОЛИС — СПРАЙТЫ ТРАНСПОРТА)
// =========================================================================
const uint8_t spr_car[12][24] PROGMEM = {
  {0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,1,2,2,5,5,5,5,5,5,5,5,1,0,0,0,0,0,0,0},
  {0,0,0,0,1,5,10,2,10,10,1,10,10,2,10,5,1,0,0,0,0,0,0,0},
  {0,0,0,1,5,10,10,10,10,10,1,10,10,10,10,5,1,1,1,0,0,0,0,0},
  {0,1,1,1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,1,1,0,0},
  {1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,0},
  {1,16,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,7,2,1},
  {1,16,16,1,1,1,1,1,16,16,16,16,16,16,1,1,1,1,1,5,5,7,1,0},
  {0,1,1,1,4,3,3,4,1,1,1,1,1,1,1,4,3,3,4,1,1,1,0,0},
  {0,0,0,1,4,2,2,4,1,0,0,0,0,0,0,1,4,2,2,4,1,0,0,0},
  {0,0,0,1,4,3,3,4,1,0,0,0,0,0,0,1,4,3,3,4,1,0,0,0},
  {0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0}
};

const uint8_t spr_bus[13][30] PROGMEM = {
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {1,11,10,10,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,1,0,0},
  {1,11,10,2,10,1,10,10,18,10,1,10,10,10,1,10,10,18,10,1,10,10,10,10,10,11,11,1,0,0},
  {1,11,10,10,10,1,10,11,11,10,1,10,10,10,1,10,5,5,10,1,10,10,2,10,10,11,11,1,0,0},
  {1,11,10,10,10,1,10,11,11,10,1,10,10,10,1,10,5,5,10,1,10,10,10,10,10,11,11,1,0,0},
  {1,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,1,0,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0},
  {1,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,7,2,1,0},
  {1,16,16,1,1,1,1,1,11,11,11,11,11,11,11,11,11,11,11,11,1,1,1,1,1,11,7,1,0,0},
  {0,1,1,1,4,3,3,4,1,1,1,1,1,1,1,1,1,1,1,1,1,4,3,3,4,1,1,0,0,0},
  {0,0,0,1,4,2,2,4,1,0,0,0,0,0,0,0,0,0,0,0,1,4,2,2,4,1,0,0,0,0},
  {0,0,0,1,4,3,3,4,1,0,0,0,0,0,0,0,0,0,0,0,1,4,3,3,4,1,0,0,0,0},
  {0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0}
};

const uint8_t spr_truck[13][28] PROGMEM = {
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1,1,1,0,0,0,0,0},
  {1,2,12,12,12,12,12,12,12,12,12,12,12,12,12,2,1,6,6,6,6,6,6,1,0,0,0,0},
  {1,2,12,24,24,12,12,12,12,12,12,12,12,12,12,2,1,6,10,2,10,10,6,1,0,0,0,0},
  {1,2,12,12,12,12,12,12,12,12,12,12,12,12,12,2,1,6,10,10,10,10,6,1,1,1,0,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,6,6,6,6,6,6,6,6,6,1,0},
  {1,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,1,17,6,6,6,6,6,6,6,7,2,1},
  {1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,1,17,17,6,6,6,6,6,6,7,1,0},
  {0,1,1,1,4,3,3,4,1,1,1,1,1,1,1,1,1,1,1,4,3,3,4,1,1,1,0,0},
  {0,0,0,1,4,2,2,4,1,0,0,0,0,0,0,0,0,0,1,4,2,2,4,1,0,0,0,0},
  {0,0,0,1,4,3,3,4,1,0,0,0,0,0,0,0,0,0,1,4,3,3,4,1,0,0,0,0},
  {0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_boat[12][28] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,5,5,2,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,1,2,10,2,10,1,10,10,1,10,10,1,10,10,2,1,0,0,0,0,0,0,0,0},
  {0,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1,1,1,0,0},
  {1,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,7,1,0},
  {1,11,7,11,7,11,7,11,7,11,7,11,7,11,7,11,7,11,7,11,7,11,11,11,11,11,1,0},
  {1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,0,0},
  {0,1,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,1,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_small_boat[8][18] PROGMEM = {
  {0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,1,10,2,10,10,10,1,0,0,0,0,0,0},
  {0,1,1,1,1,1,2,2,2,2,2,2,1,1,1,1,1,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,7,1},
  {1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,0},
  {0,1,11,11,11,11,11,11,11,11,11,11,11,11,11,1,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_plane[11][24] PROGMEM = {
  {0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,1,5,1,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0},
  {0,1,2,5,1,0,0,0,0,1,3,2,1,0,0,0,0,0,0,0,0,0,0,0},
  {0,1,2,2,2,1,1,1,1,2,2,2,1,1,1,1,1,1,1,0,0,0,0,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,10,10,1,1,0,0,0},
  {1,2,10,1,10,1,10,1,10,1,10,1,10,1,10,1,2,2,2,2,2,1,0,0},
  {0,1,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,1,0,0},
  {0,0,1,1,1,1,1,1,1,1,2,2,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,3,3,1,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_heli[12][24] PROGMEM = {
  {0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0},
  {0,1,1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,0,0,0,0,0,0,0},
  {1,3,2,1,0,0,0,0,0,1,11,11,11,11,11,10,10,1,0,0,0,0,0,0},
  {1,3,3,1,1,1,1,1,1,11,11,11,11,10,10,2,10,10,1,0,0,0,0,0},
  {0,1,1,11,11,11,11,11,11,11,11,11,11,10,10,10,10,10,1,0,0,0,0,0},
  {0,0,0,1,1,11,11,11,11,11,11,11,11,11,11,11,11,1,0,0,0,0,0,0},
  {0,0,0,0,0,1,1,5,5,5,5,5,5,5,5,5,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};
// =========================================================================
// КОНЕЦ БЛОКА 22.3А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.3Б ИЗ 25: БИОМ 1 (СЦЕНА МЕГАПОЛИСА 160x128)
// =========================================================================
void drawBiome1_City(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool isEve   = (dayPhase == 3);
  bool isMorn  = (dayPhase == 1);
  bool headlightsOn = (isNight || isEve || isRain);
  drawPostcardSky(dayPhase, isRain, season);

  static const uint8_t bx[7] = {1, 24, 48, 71, 95, 117, 139};
  static const uint8_t bw[7] = {21, 23, 21, 23, 21, 20, 20};
  static const uint8_t bh[7] = {40, 52, 44, 58, 47, 41, 36};
  uint16_t bldMain = isNight ? 0x18E4 : isEve ? 0x31A7 : 0x4A8B;
  uint16_t bldShad = isNight ? 0x1082 : isEve ? 0x2146 : 0x31A7;
  uint16_t winOff  = isNight ? 0x1082 : 0x6D5B;

  for (int b = 0; b < 7; b++) {
    int yTop = 76 - bh[b];
    int splitW = (bw[b] * 2) / 3;
    spr.fillRect(bx[b], yTop, splitW, bh[b], bldMain);
    spr.fillRect(bx[b] + splitW, yTop, bw[b] - splitW, bh[b], bldShad);
    spr.drawRect(bx[b], yTop, bw[b], bh[b], 0x0841);
    if (season == 0) spr.fillRect(bx[b], yTop - 1, bw[b], 2, 0xFFFF);
    if (b == 1 || b == 3 || b == 4) {
      int sx = bx[b] + bw[b] / 2;
      spr.drawFastVLine(sx, yTop - 8, 8, 0x0841);
      if ((isNight || isEve) && ((ms / 400 + b) % 2 == 0)) spr.fillRect(sx - 1, yTop - 10, 2, 2, 0xF800);
    }
    for (int wy = yTop + 4; wy < 73; wy += 5) {
      for (int wx = bx[b] + 3; wx < bx[b] + bw[b] - 4; wx += 5) {
        uint8_t h = (uint8_t)((b * 31 + wy * 17 + wx * 13) & 0xFF);
        bool lit = false;
        if (dayPhase == 2) lit = false;
        else if (isMorn)   lit = (h < 36) && ((h % 8) > ((ms / 2500) % 8));
        else if (isEve)    lit = (h < 175) && ((h % 16) <= ((ms / 900) % 16));
        else               lit = (h < 22);
        spr.fillRect(wx, wy, 2, 3, lit ? 0xFFE0 : winOff);
      }
    }
  }
  if (isNight || isEve) {
    spr.fillRect(28, 66, 16, 4, 0x07FF);
    spr.fillRect(99, 62, 15, 4, 0xF81F);
  }

  uint16_t roadC1 = isRain ? 0x2965 : 0x4A49;
  uint16_t roadC2 = isRain ? 0x18E3 : 0x39E7;
  fillDitherRect(0, 76, 160, 20, roadC1, roadC2, 2);
  for (int x = 4; x < 160; x += 15) spr.fillRect(x, 86, 8, 1, 0xDEFB);

  spr.fillRect(0, 96, 160, 6, (season == 0) ? 0xFFFF : 0x9CF3);
  spr.drawFastHLine(0, 96, 160, 0x0841);
  spr.drawFastHLine(0, 100, 160, 0x0841);

  uint16_t bushCol = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2545 : 0xD443;
  for (int tx = 16; tx < 155; tx += 42) {
    drawPixelBush(tx, 76, bushCol, season == 0, 0xFB38);
    int lx = tx + 16;
    if (headlightsOn) drawSoftGlow(lx, 67, 10, 0xFFE0, roadC1);
    spr.drawFastVLine(lx, 68, 8, 0x0841);
    spr.fillRect(lx - 1, 66, 3, 2, headlightsOn ? 0xFFE0 : 0xAD55);
  }

  uint16_t riverCol = isNight ? 0x0969 : isEve ? 0x2352 : 0x1B94;
  spr.fillRect(0, 102, 160, 26, riverCol);
  for (int y = 106; y < 126; y += 6) {
    int shift = (int)(sinf(ms / 400.0f + y) * 3);
    spr.drawFastHLine(10 + (y % 16) + shift, y, 24, isNight ? 0x1A6E : 0x5E7F);
    if (isNight || isEve) spr.drawFastHLine(28 + shift, y + 2, 10, 0xFFE0);
  }

  // Сначала дальняя полоса движения (y = 79), затем ближняя (y = 89)
  uint32_t period2 = isNight ? 7400 : 5800;
  uint32_t cyc2 = (ms + 2300) / period2;
  uint32_t t2 = (ms + 2300) % period2;
  if (t2 < 5400) {
    int bx2 = 190 - (int)((t2 * 230) / 5400);
    if (isNight) drawSprite16(&spr_car[0][0], 24, 12, bx2, 80, 1, true, 5, 0x5E7F);
    else if (cyc2 % 2 == 0) drawSprite16(&spr_bus[0][0], 30, 13, bx2, 79, 1, true);
    else drawSprite16(&spr_truck[0][0], 28, 13, bx2, 79, 1, true);
    if (headlightsOn) {
      for (int dx = 0; dx < 14; dx++) spr.drawFastVLine(bx2 - 16 - dx, 79 - dx / 5, 2 + dx / 3, 0xFFE0);
    }
  }

  uint32_t period1 = isNight ? 6200 : 4500;
  uint32_t cyc1 = ms / period1;
  uint32_t t1 = ms % period1;
  if (t1 < 4400) {
    int cx1 = -30 + (int)((t1 * 220) / 4400);
    uint16_t body1 = (cyc1 % 2 == 0) ? 0xE041 : 0xFFE0;
    drawSprite16(&spr_car[0][0], 24, 12, cx1, 89, 1, false, 5, body1);
    if (headlightsOn) {
      for (int dx = 0; dx < 14; dx++) spr.drawFastVLine(cx1 + 12 + dx, 89 - dx / 5, 2 + dx / 3, 0xFFE0);
    }
  }

  // Пешеходы разведены по глубине набережной (дальний y=89, ближний y=93)
  int walkF = (ms / 220) % 2;
  if (!isNight) {
    int p2x = 74 - (int)(sinf(ms / 3100.0f) * 45.0f);
    drawSprite16(&spr_person[1 - walkF][0][0], 14, 20, p2x, 89, 1, cosf(ms / 3100.0f) > 0, 11, 0xE041);
  }
  int p1x = 80 + (int)(sinf(ms / 2600.0f) * 50.0f);
  drawSprite16(&spr_person[walkF][0][0], 14, 20, p1x, 93, 1, cosf(ms / 2600.0f) < 0, 11, 0x1B5B);

  if (!isNight) {
    uint32_t tb = ms % 11000;
    if (tb < 10000) drawSprite16(&spr_boat[0][0], 28, 12, 185 - (int)((tb * 220) / 10000), 108, 1, true);
    uint32_t ts = (ms + 4000) % 9000;
    if (ts < 8000) {
      int smallX = -20 + (int)((ts * 200) / 8000);
      drawSprite16(&spr_small_boat[0][0], 18, 8, smallX, 120, 1, false);
      spr.drawFastHLine(smallX - 16, 124, 12, 0xFFFF);
    }
  } else {
    uint32_t tn = ms % 10500;
    if (tn < 9500) {
      int smallX = -20 + (int)((tn * 200) / 9500);
      drawSprite16(&spr_small_boat[0][0], 18, 8, smallX, 114, 1, false, 10, 0xFFE0);
      // Бортовые ходовые огни по обоим бортам (зелёный правый / красный левый)
      spr.fillRect(smallX + 5, 114, 2, 2, 0x2EE6);
      spr.fillRect(smallX - 2, 112, 2, 2, 0xE041);
    }
  }

  uint32_t ta = ms % 9200;
  if (ta < 8000) {
    int airX = -24 + (int)((ta * 210) / 8000);
    int airY = 14 + (int)(sinf(ms / 500.0f) * 2);
    if (isNight || isEve) {
      for (int dy = 0; dy < 24; dy += 2) {
        int halfW = 1 + dy / 3;
        spr.drawFastHLine(airX + 4 - halfW, airY + 5 + dy, halfW * 2, (dy % 4 == 0) ? 0xFFE0 : 0xFFF0);
      }
      drawSprite16(&spr_heli[0][0], 24, 12, airX, airY, 1, false);
    } else {
      drawSprite16(&spr_plane[0][0], 24, 11, airX, airY, 1, false);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.3Б ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.4А ИЗ 25: БИОМ 2 (СПРАЙТЫ КОМНАТЫ КОТА И КАМИНА)
// =========================================================================
const uint8_t spr_cat_sit[2][22][18] PROGMEM = {
  {
    {0,0,1,1,0,0,0,0,0,0,1,1,0,0,0,0,0,0},{0,1,6,14,1,0,0,0,0,1,14,6,1,0,0,0,0,0},
    {0,1,6,14,6,1,1,1,1,6,14,6,1,0,0,0,0,0},{0,1,6,6,8,6,8,6,8,6,6,6,1,0,0,0,0,0},
    {1,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0,0,0},{1,8,6,1,2,6,6,6,1,2,6,6,8,1,0,0,0,0},
    {1,6,6,1,11,6,6,6,1,11,6,6,6,1,0,0,0,0},{0,1,6,2,2,2,14,2,2,2,6,6,1,0,0,0,0},
    {0,0,1,1,2,2,1,2,2,1,1,1,0,0,0,0,0,0},{0,0,0,1,5,5,7,5,5,1,0,0,0,0,0,0,0,0},
    {0,0,1,6,6,2,2,2,6,6,1,0,0,0,0,1,1,0},{0,1,6,6,6,2,2,2,6,6,6,1,0,0,1,6,8,1},
    {0,1,8,6,6,2,2,2,6,6,8,1,0,1,6,6,1,0},{0,1,6,6,6,2,2,2,6,6,6,1,1,6,8,1,0,0},
    {0,1,8,6,6,2,2,2,6,6,8,1,6,6,1,0,0,0},{0,1,6,6,6,2,2,2,6,6,6,1,1,1,0,0,0,0},
    {0,1,6,6,6,2,2,2,6,6,6,1,0,0,0,0,0,0},{0,1,6,6,1,2,2,2,1,6,6,1,0,0,0,0,0,0},
    {0,0,1,2,2,1,1,1,2,2,1,0,0,0,0,0,0,0},{0,0,1,2,14,1,0,1,14,2,1,0,0,0,0,0,0,0},
    {0,0,1,1,1,0,0,0,1,1,1,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,1,1,0,0,0,0,0,0,1,1,0,0,0,0,0,0},{0,1,6,14,1,0,0,0,0,1,14,6,1,0,0,0,0,0},
    {0,1,6,14,6,1,1,1,1,6,14,6,1,0,0,0,0,0},{0,1,6,6,8,6,8,6,8,6,6,6,1,0,0,0,0,0},
    {1,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0,0,0},{1,8,6,1,1,6,6,6,1,1,6,6,8,1,0,0,0,0},
    {1,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0,0,0},{0,1,6,2,2,2,14,2,2,2,6,6,1,0,0,0,0},
    {0,0,1,1,2,2,1,2,2,1,1,1,0,0,0,0,0,0},{0,0,0,1,5,5,7,5,5,1,0,0,0,0,0,0,0,0},
    {0,0,1,6,6,2,2,2,6,6,1,0,0,0,0,1,1,0},{0,1,6,6,1,2,2,2,6,6,6,1,0,0,1,6,8,1},
    {0,1,8,1,2,2,2,2,6,6,8,1,0,1,6,6,1,0},{0,1,6,1,2,14,2,2,6,6,6,1,1,6,8,1,0,0},
    {0,1,8,6,1,1,2,2,6,6,8,1,6,6,1,0,0,0},{0,1,6,6,6,2,2,2,6,6,6,1,1,1,0,0,0,0},
    {0,1,6,6,6,2,2,2,6,6,6,1,0,0,0,0,0,0},{0,1,6,6,1,2,2,2,1,6,6,1,0,0,0,0,0,0},
    {0,0,1,2,2,1,1,1,2,2,1,0,0,0,0,0,0,0},{0,0,1,2,14,1,0,1,14,2,1,0,0,0,0,0,0,0},
    {0,0,1,1,1,0,0,0,1,1,1,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_cat_back[22][18] PROGMEM = {
  {0,0,1,1,0,0,0,0,0,0,1,1,0,0,0,0,0,0},{0,1,6,6,1,0,0,0,0,1,6,6,1,0,0,0,0,0},
  {0,1,6,8,6,1,1,1,1,6,8,6,1,0,0,0,0,0},{0,1,6,6,8,6,8,6,8,6,6,6,1,0,0,0,0,0},
  {1,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0,0,0},{1,8,6,8,6,6,6,6,6,8,6,6,8,1,0,0,0,0},
  {1,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0,0,0},{0,1,6,6,6,6,6,6,6,6,6,6,1,0,0,0,0},
  {0,0,1,1,6,6,6,6,6,6,1,1,0,0,0,0,0,0},{0,0,1,6,6,8,6,6,8,6,6,1,0,0,0,0,0},
  {0,1,6,6,6,6,6,6,6,6,6,6,1,0,0,0,0,0},{0,1,8,6,6,8,6,6,8,6,6,8,1,0,0,0,0},
  {0,1,6,6,6,6,6,6,6,6,6,6,1,0,0,0,0,0},{0,1,8,6,6,8,6,6,8,6,6,8,1,0,0,0,0},
  {0,1,6,6,6,6,6,6,6,6,6,6,1,0,0,0,0,0},{0,1,6,6,6,1,1,1,1,6,6,6,1,0,0,0,0},
  {0,1,6,6,1,6,8,6,6,1,6,6,1,0,0,0,0,0},{0,0,1,1,1,6,6,6,6,1,1,1,0,0,0,0,0},
  {0,0,0,0,0,1,6,8,6,1,0,0,0,0,0,0,0,0},{0,0,0,0,0,1,2,2,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_cat_sleep[13][22] PROGMEM = {
  {0,0,0,1,1,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0},{0,0,1,6,14,1,1,1,1,14,6,1,1,1,1,1,1,1,0,0,0,0},
  {0,1,6,6,6,6,6,6,6,6,6,6,8,6,6,8,6,6,1,0,0,0},{1,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0},
  {1,8,6,1,1,6,6,6,1,1,6,6,8,6,6,8,6,6,6,6,1,0},{1,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,1,0},
  {1,6,2,2,2,14,2,2,2,6,6,6,6,6,6,6,6,6,6,6,1,0},{0,1,1,2,2,2,2,2,1,6,6,6,6,6,6,6,6,6,6,6,1,0},
  {0,0,1,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,1,0},{0,0,1,2,2,2,1,1,2,2,2,2,2,2,2,2,2,2,2,1,0,0},
  {0,0,0,1,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_bird[8][11] PROGMEM = {
  {0,0,0,0,0,1,1,1,1,0,0},{0,0,0,0,1,11,11,1,11,1,6},{0,0,1,1,1,11,11,2,11,1,1},
  {0,1,3,11,11,11,7,7,7,1,0},{1,3,11,11,11,7,7,7,7,1,0},{0,1,1,1,11,7,7,7,1,0,0},
  {0,0,0,0,1,0,1,1,0,0,0},{0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_toy_mouse[8][12] PROGMEM = {
  {0,0,0,0,0,7,0,0,0,0,0,0},{0,0,0,0,7,7,7,1,1,1,0,0},{0,0,0,0,1,1,1,14,14,1,0,0},
  {0,0,1,1,3,3,3,3,3,3,1,0},{1,1,3,3,3,3,3,3,1,3,3,1},{0,1,3,3,3,3,3,3,3,3,14,1},
  {0,0,1,1,1,1,1,1,1,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawPixelFireplaceFire(int cx, int cy, uint32_t ms) {
  static const uint8_t fireFrames[3][11][8] PROGMEM = {
    {{0,0,0,6,0,0,0,0},{0,0,6,7,6,0,0,0},{0,0,6,7,6,0,6,0},{0,5,6,7,7,6,5,0},{0,5,6,7,2,7,6,0},{5,6,7,2,2,7,6,5},{5,6,7,2,2,2,7,5},{5,6,7,7,2,7,6,5},{5,5,6,7,7,6,5,5},{0,5,6,6,6,6,5,0},{0,0,5,5,5,5,0,0}},
    {{0,0,0,0,6,0,0,0},{0,6,0,6,7,6,0,0},{0,6,6,7,7,6,0,0},{0,5,6,7,2,7,6,0},{5,6,7,7,2,7,6,5},{5,6,7,2,2,7,6,5},{5,6,7,2,2,2,7,5},{5,6,7,7,2,7,6,5},{5,5,6,7,7,6,5,5},{0,5,6,6,6,6,5,0},{0,0,5,5,5,5,0,0}},
    {{0,0,6,0,0,6,0,0},{0,0,6,7,6,0,0,0},{0,5,6,7,7,6,5,0},{0,5,6,7,2,7,6,0},{5,6,7,2,2,7,6,5},{5,6,7,2,2,7,6,5},{5,6,7,7,2,2,7,5},{5,6,7,7,2,7,6,5},{5,5,6,7,7,6,5,5},{0,5,6,6,6,6,5,0},{0,0,5,5,5,5,0,0}}
  };
  drawSprite16(&fireFrames[(ms / 130) % 3][0][0], 8, 11, cx, cy, 2, false);
}
// =========================================================================
// КОНЕЦ БЛОКА 22.4А ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.4Б ИЗ 25: БИОМ 2 (СЦЕНА КОМНАТЫ КОТА 160x128)
// =========================================================================
void drawBiome2_CatRoom(uint8_t hour, uint8_t minute, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool isEve   = (dayPhase == 3);
  bool isMorn  = (dayPhase == 1);
  bool fireLit = (isNight || isEve || isMorn || season == 0 || isRain);

  uint16_t wallC1 = isNight ? 0x18E4 : isEve ? 0x5A23 : 0xB466;
  uint16_t wallC2 = isNight ? 0x1082 : isEve ? 0x41A1 : 0x9B26;
  fillDitherRect(0, 0, 160, 88, wallC1, wallC2, 2);
  for (int x = 14; x < 160; x += 28) spr.drawFastVLine(x, 0, 88, blend565(80, wallC2, 0x0841));

  fillDitherRect(0, 88, 160, 40, isNight ? 0x2944 : 0x7A21, isNight ? 0x18C2 : 0x5A23, 2);
  spr.drawFastHLine(0, 88, 160, 0x0841);

  for (int dy = -6; dy <= 6; dy++) {
    int hw = (int)(sqrtf((float)(36 - dy * dy)) * 2.2f);
    spr.drawFastHLine(72 - hw, 108 + dy, hw * 2, isNight ? 0x4102 : 0x9103);
    if (abs(dy) < 5) spr.drawFastHLine(72 - hw + 3, 108 + dy, max(1, hw * 2 - 6), isNight ? 0x59A5 : 0xC444);
  }

  // Окно (x = 12..54, y = 14..58)
  spr.fillRect(10, 12, 46, 48, 0x41A1); spr.drawRect(10, 12, 46, 48, 0x0841);
  uint16_t winSky = isNight ? 0x0842 : isEve ? 0xFB44 : (isRain ? 0x6B4D : 0x5E7F);
  spr.fillRect(13, 15, 40, 42, winSky);
  if (isNight) {
    spr.fillCircle(42, 24, 4, 0xFFF0);
    spr.drawPixel(22, 22, 0xFFFF); spr.drawPixel(30, 30, 0xFFFF);
  }
  uint16_t outTree = (season == 0) ? 0xFFFF : (season == 3) ? 0xFD20 : 0x2EE6;
  spr.fillCircle(24, 48, 9, outTree); spr.fillCircle(40, 46, 11, outTree);
  spr.fillRect(13, 52, 40, 5, (season == 0) ? 0xFFFF : outTree);

  if (!isNight && !isRain && ((ms / 4500) % 2 == 0)) {
    int hop = abs((int)(sinf(ms / 180.0f) * 2));
    drawSprite16(&spr_bird[0][0], 11, 8, 22, 54 - hop, 1, false);
  }
  spr.fillRect(32, 15, 2, 42, 0x41A1); spr.fillRect(13, 35, 40, 2, 0x41A1);
  spr.fillRect(8, 58, 50, 3, 0xDEFB); spr.drawRect(8, 58, 50, 3, 0x0841);
  spr.fillRect(17, 50, 6, 8, 0xC444); spr.drawRect(17, 50, 6, 8, 0x0841);
  spr.fillCircle(20, 46, 4, isNight ? 0x1544 : 0x2EE6);

  // Часы на стене (x = 76, y = 26) с округлёнными стрелками
  spr.fillCircle(76, 26, 9, 0x0841); spr.fillCircle(76, 26, 8, 0xFFFF);
  float angM = (minute / 60.0f) * 6.28318f - 1.5708f;
  float angH = (((hour % 12) + minute / 60.0f) / 12.0f) * 6.28318f - 1.5708f;
  spr.drawLine(76, 26, 76 + (int)roundf(cosf(angH) * 4), 26 + (int)roundf(sinf(angH) * 4), 0x0841);
  spr.drawLine(76, 26, 76 + (int)roundf(cosf(angM) * 6), 26 + (int)roundf(sinf(angM) * 6), 0xE041);

  // Камин справа (x = 98..154, y = 44..88)
  spr.fillRect(102, 0, 48, 44, isNight ? 0x39E7 : 0x7BCF);
  spr.fillRect(98, 44, 56, 44, isNight ? 0x5183 : 0x8800); spr.drawRect(98, 44, 56, 44, 0x0841);
  spr.fillRect(95, 41, 62, 4, 0x5A23); spr.drawRect(95, 41, 62, 4, 0x0841);
  spr.fillRect(114, 34, 16, 7, 0x1B5B); spr.drawRect(114, 34, 16, 7, 0x0841);
  spr.fillRect(118, 29, 8, 5, 0xFFE0);
  spr.fillRect(109, 58, 34, 30, 0x0841);
  spr.fillRect(114, 82, 24, 4, 0x41A1);
  if (fireLit) {
    drawSoftGlow(126, 76, 28, 0xFD20, wallC1);
    drawPixelFireplaceFire(126, 72, ms);
    int spY = 68 - ((ms / 60) % 14);
    spr.drawPixel(122 + ((ms / 200) % 7), spY, 0xFFE0);
  }

  // Миска и клубок
  spr.fillRect(28, 92, 12, 5, 0xE041); spr.drawRect(28, 92, 12, 5, 0x0841);
  spr.fillRect(30, 90, 8, 2, 0xFD20);
  spr.fillCircle(104, 114, 5, 0xFB38); spr.drawCircle(104, 114, 5, 0x0841);

  if (isNight) {
    drawSprite16(&spr_cat_sleep[0][0], 22, 13, 76, 108, 1, false);
    if ((ms / 650) % 2 == 0) spr.drawBitmap(88, 92, bmp_zzz, 16, 16, 0x5E7F);
  } else if (isEve) {
    drawSprite16(&spr_cat_sit[(ms / 900) % 2][0][0], 18, 22, 84, 96, 1, true);
  } else if (isMorn) {
    drawSprite16(&spr_cat_sit[(ms / 750) % 2][0][0], 18, 22, 34, 71, 1, true);
  } else {
    // Днём кот то смотрит на мышку, то поворачивается к миске
    bool lookBowl = ((ms / 3600) % 3 == 0);
    if (lookBowl) drawSprite16(&spr_cat_sit[0][0][0], 18, 22, 46, 94, 1, true);
    else          drawSprite16(&spr_cat_back[0][0], 18, 22, 46, 94, 1, false);

    int mx = 76 + (int)(sinf(ms / 900.0f) * 20.0f);
    drawSprite16(&spr_toy_mouse[0][0], 12, 8, mx, 112, 1, cosf(ms / 900.0f) < 0);
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.4Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.5 ИЗ 25: БИОМ 3 (ЯПОНСКИЙ ДВОРИК 160x128)
// =========================================================================
const uint8_t spr_koi_fish[7][14] PROGMEM = {
  {0,0,0,0,0,1,1,1,1,0,0,0,0,0},{0,1,0,0,1,6,2,6,6,1,1,0,0,0},
  {1,5,1,1,6,6,2,2,6,6,6,1,0,0},{1,6,6,6,2,6,6,6,6,6,1,6,1,0},
  {1,5,1,1,6,6,6,2,6,6,6,1,0,0},{0,1,0,0,1,6,2,6,6,1,1,0,0,0},
  {0,0,0,0,0,1,1,1,1,0,0,0,0,0}
};

void drawBiome3_Japan(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season);

  drawPixelMountain(122, 22, 86, 78, isNight ? 0x2965 : 0x5E7F, isNight ? 0x18E3 : 0x3A6E, isNight ? 0xDEFB : 0xFFFF);

  // Пагода слева (x = 12..44)
  int px = 14;
  for (int tier = 0; tier < 3; tier++) {
    int y = 66 - tier * 13;
    int w = 26 - tier * 4;
    int x0 = px + (26 - w) / 2;
    spr.fillRect(x0 + 3, y, w - 6, 8, isNight ? 0x6183 : 0xB307);
    spr.drawRect(x0 + 3, y, w - 6, 8, 0x0841);
    spr.fillRect(x0 + w / 2 - 2, y + 2, 4, 4, (isNight || dayPhase == 3) ? 0xFFE0 : 0x2965);
    drawPixelRoof(x0 - 2, y, w + 4, 5, (season == 0) ? 0xFFFF : 0x2965, season == 0);
  }
  spr.drawFastVLine(px + 13, 27, 8, 0xFFE0);

  uint16_t groundC1 = (season == 0) ? 0xFFFF : (season == 3) ? 0xFD20 : 0x2EE6;
  uint16_t groundC2 = (season == 0) ? 0xDEFB : (season == 3) ? 0xB300 : 0x1544;
  fillDitherRect(0, 78, 160, 50, groundC1, groundC2, 2);

  // Пруд с карпами Кои (справа снизу)
  uint16_t pondCol = (season == 0) ? 0x8F1F : (isNight ? 0x0969 : 0x1B94);
  for (int dy = -14; dy <= 14; dy++) {
    int hw = (int)(sqrtf((float)(196 - dy * dy)) * 2.5f);
    spr.drawFastHLine(112 - hw, 108 + dy, hw * 2, pondCol);
  }
  drawPixelRock(74, 102, 10, 6, season == 0);
  drawPixelRock(148, 114, 12, 7, season == 0);

  if (season != 0) {
    int k1x = 112 + (int)(sinf(ms / 1400.0f) * 20.0f);
    drawSprite16(&spr_koi_fish[0][0], 14, 7, k1x, 104, 1, cosf(ms / 1400.0f) < 0);
    int k2x = 108 - (int)(sinf(ms / 1700.0f) * 18.0f);
    drawSprite16(&spr_koi_fish[0][0], 14, 7, k2x, 115, 1, cosf(ms / 1700.0f) > 0, 6, 0xFFE0);
  }

  // Арочный мостик (x = 46..84, y = 84)
  for (int dx = -16; dx <= 16; dx++) {
    int archY = 85 - (256 - dx * dx) / 48;
    spr.fillRect(64 + dx, archY, 1, 5, 0x8800);
    spr.drawPixel(64 + dx, archY - 3, 0xE041);
    if (dx % 8 == 0) spr.drawFastVLine(64 + dx, archY - 3, 4, 0xE041);
  }

  // Каменный фонарь Торо
  int lx = 44, ly = 104;
  if (isNight || dayPhase == 3) drawSoftGlow(lx, ly - 10, 12, 0xFFE0, groundC1);
  spr.fillRect(lx - 3, ly, 6, 3, 0x7BCF);
  spr.fillRect(lx - 1, ly - 7, 3, 7, 0xAD55);
  spr.fillRect(lx - 3, ly - 12, 7, 5, (isNight || dayPhase == 3) ? 0xFFE0 : 0x5AEB);
  spr.fillTriangle(lx - 5, ly - 12, lx + 5, ly - 12, lx, ly - 16, (season == 0) ? 0xFFFF : 0x6B4D);

  // Сакура / Клён слева (x = 22, y = 96)
  uint16_t sL = (season == 0) ? 0xFFFF : (season == 1) ? 0xFFFF : (season == 2) ? 0x6F2A : 0xFFE0;
  uint16_t sM = (season == 0) ? 0xDEFB : (season == 1) ? 0xFB38 : (season == 2) ? 0x2EE6 : 0xE041;
  uint16_t sS = (season == 0) ? 0x7BCF : (season == 1) ? 0xF81F : (season == 2) ? 0x1544 : 0x8800;
  drawPixelTree(22, 96, sL, sM, sS);

  // Падающие лепестки сакуры весной или снежинки зимой
  if (season == 1 || season == 0) {
    uint16_t pCol = (season == 0) ? 0xFFFF : 0xFB38;
    for (int i = 0; i < 10; i++) {
      int px2 = 10 + ((i * 23 + (ms / 50)) % 140);
      int py2 = 24 + ((i * 19 + (ms / 40)) % 95);
      spr.drawPixel(px2, py2, pCol);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.5 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.6 ИЗ 25: БИОМ 4 (СЕВЕРНЫЙ ПОЛЮС 160x128)
// =========================================================================
const uint8_t spr_polar_bear[14][24] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,1,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,2,2,1,0},
  {0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,1},
  {0,0,0,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,2,2,1,1},
  {0,0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
  {0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,0},
  {1,3,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0},
  {0,1,0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0,0},
  {0,0,0,1,2,2,3,1,1,1,1,1,1,1,3,2,2,1,0,0,0,0,0,0},
  {0,0,0,1,2,2,1,0,0,0,0,0,0,0,1,2,2,1,0,0,0,0,0,0},
  {0,0,0,1,3,2,1,0,0,0,0,0,0,0,1,3,2,1,0,0,0,0,0,0},
  {0,0,1,2,2,2,1,0,0,0,0,0,0,0,1,2,2,2,1,0,0,0,0,0},
  {0,0,1,1,1,1,1,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawBiome4_Arctic(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, 0);

  // Полярное сияние не пропадает при снегопаде
  if (isNight || dayPhase == 3 || season == 0) {
    for (int x = 6; x < 154; x += 2) {
      int wave = (int)(sinf(x / 18.0f + ms / 700.0f) * 8.0f);
      int h = 14 + (int)(cosf(x / 24.0f - ms / 900.0f) * 6.0f);
      uint16_t aCol = ((x + ms / 100) % 24 < 12) ? 0x07E0 : 0x07FF;
      spr.drawFastVLine(x, 18 + wave, max(4, h), aCol);
    }
  }

  // Айсберги на горизонте
  drawPixelMountain(30, 44, 52, 78, 0xDEFB, 0x5E7F, 0xFFFF);
  drawPixelMountain(126, 40, 62, 78, 0xDEFB, 0x5E7F, 0xFFFF);

  // Ледяная равнина и северное море
  fillDitherRect(0, 78, 160, 26, 0xFFFF, 0xDEFB, 2);
  fillDitherRect(0, 104, 160, 24, isNight ? 0x0969 : 0x1B5B, isNight ? 0x1084 : 0x5E7F, 2);
  // Плавающая льдина справа снизу
  spr.fillRoundRect(102, 110, 48, 8, 3, 0xFFFF);
  spr.drawRoundRect(102, 110, 48, 8, 3, 0x5E7F);

  // Иглу слева (x = 14..52, y = 66..88)
  int igX = 32, igY = 86;
  for (int dy = 0; dy < 18; dy++) {
    int hw = (int)sqrtf((float)(324 - dy * dy));
    uint16_t c = (dy % 4 == 0) ? 0x7BCF : 0xDEFB;
    spr.drawFastHLine(igX - hw, igY - dy, hw * 2, c);
  }
  spr.fillRoundRect(igX - 5, igY - 9, 10, 10, 4, (isNight || dayPhase == 3) ? 0xFFE0 : 0x18E3);
  spr.drawRoundRect(igX - 5, igY - 9, 10, 10, 4, 0x0841);

  // Полынья с выпрыгивающей рыбой вместо костра на льду
  int holeX = 76, holeY = 93;
  spr.fillEllipse(holeX, holeY, 13, 5, 0x1B5B);
  spr.drawEllipse(holeX, holeY, 13, 5, 0x5E7F);
  uint32_t fishCyc = ms % 3600;
  if (fishCyc < 1100) {
    float fk = fishCyc / 1100.0f;
    int fy = holeY - (int)(sinf(fk * 3.14159f) * 14.0f);
    int fx = holeX - 5 + (int)(fk * 10.0f);
    spr.fillEllipse(fx, fy, 4, 2, 0x5E7F);
    spr.fillTriangle(fx - 4, fy, fx - 7, fy - 2, fx - 7, fy + 2, 0x5E7F);
  }

  // Белый медведь прогуливается по льду
  int bearX = 114 + (int)(sinf(ms / 2600.0f) * 24.0f);
  bool bearLeft = cosf(ms / 2600.0f) < 0;
  drawSprite16(&spr_polar_bear[0][0], 24, 14, bearX, 86, 1, bearLeft);
}
// =========================================================================
// КОНЕЦ БЛОКА 22.6 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.7 ИЗ 25: БИОМ 5 (ГОРНОЕ ОЗЕРО 160x128)
// =========================================================================
const uint8_t spr_deer[15][18] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,1,9,9,9,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,1,9,1,9,9,1,0},
  {0,0,0,0,0,0,0,0,0,0,1,9,9,9,9,9,1,0},{0,1,1,1,1,1,1,1,1,1,9,9,9,1,1,1,0,0},
  {1,9,9,9,9,9,9,9,9,9,9,9,1,0,0,0,0,0},{1,9,2,9,9,2,9,9,9,9,9,9,1,0,0,0,0,0},
  {1,9,9,9,9,9,9,9,9,9,9,9,1,0,0,0,0,0},{0,1,9,9,9,1,1,1,1,9,9,1,0,0,0,0,0,0},
  {0,0,1,9,1,0,0,0,0,1,9,1,0,0,0,0,0,0},{0,0,1,9,1,0,0,0,0,1,9,1,0,0,0,0,0,0},
  {0,0,1,8,1,0,0,0,0,1,8,1,0,0,0,0,0,0},{0,0,1,1,1,0,0,0,0,1,1,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawBiome5_MountainLake(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season);

  // Альпийские хребты
  drawPixelMountain(38, 26, 76, 82, isNight ? 0x2965 : 0x6B4D, isNight ? 0x18E3 : 0x39E7, 0xFFFF);
  drawPixelMountain(114, 22, 88, 82, isNight ? 0x2965 : 0x7BCF, isNight ? 0x18E3 : 0x4A49, 0xFFFF);
  drawPixelMountain(76, 36, 68, 82, isNight ? 0x18E3 : 0x5AEB, isNight ? 0x1082 : 0x2965, 0xDEFB);

  // Водопад по центру горы (x = 73..79, y = 52..82)
  for (int y = 52; y < 82; y++) {
    uint16_t wfCol = (((y + ms / 60) % 6) < 3) ? 0xFFFF : 0x5E7F;
    spr.drawFastHLine(74, y, 5, wfCol);
  }
  // Пена у подножия водопада
  spr.fillEllipse(76, 82, 8 + ((ms / 180) % 3), 2, 0xFFFF);

  // Озеро (y = 82..112)
  uint16_t lakeC1 = (season == 0) ? 0xDEFB : (isNight ? 0x0969 : 0x1B94);
  uint16_t lakeC2 = (season == 0) ? 0x8F1F : (isNight ? 0x1084 : 0x5E7F);
  fillDitherRect(0, 82, 160, 30, lakeC1, lakeC2, 2);

  if (season != 0) {
    for (int y = 86; y < 108; y += 6) {
      int sh = (int)(sinf(ms / 450.0f + y) * 3.0f);
      spr.drawFastHLine(24 + sh, y, 22, 0x8F1F);
      spr.drawFastHLine(96 - sh, y + 2, 26, 0x8F1F);
    }
    // Деревянная лодка на воде
    int boatX = 48 + (int)(sinf(ms / 2400.0f) * 22.0f);
    int boatY = 95 + (int)(cosf(ms / 600.0f) * 1.5f);
    drawSprite16(&spr_small_boat[0][0], 18, 8, boatX, boatY, 1, cosf(ms / 2400.0f) < 0, 11, 0x7A21);
  }

  // Ближний зелёный/осенний/снежный берег (y = 110..128)
  uint16_t shoreC1 = (season == 0) ? 0xFFFF : (season == 3) ? 0xFD20 : 0x2EE6;
  uint16_t shoreC2 = (season == 0) ? 0xDEFB : (season == 3) ? 0xB300 : 0x1544;
  fillDitherRect(0, 110, 160, 18, shoreC1, shoreC2, 2);

  uint16_t tL = (season == 0) ? 0xFFFF : (season == 3) ? 0xFFE0 : 0x6F2A;
  uint16_t tM = (season == 0) ? 0xDEFB : (season == 3) ? 0xFD20 : 0x2EE6;
  uint16_t tS = (season == 0) ? 0x7BCF : (season == 3) ? 0xB300 : 0x1544;
  drawPixelTree(14, 114, tL, tM, tS);
  drawPixelTree(146, 114, tL, tM, tS);
  drawPixelRock(34, 118, 10, 6, season == 0);

  // Благородный олень у воды
  drawSprite16(&spr_deer[0][0], 18, 15, 116, 110, 1, true);
}
// =========================================================================
// КОНЕЦ БЛОКА 22.7 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.8 ИЗ 25: БИОМ 6 (ПУСТЫНЯ) И БИОМ 7 (МАЯК 160x128)
// =========================================================================
const uint8_t spr_camel[16][22] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,1,9,1,0},
  {0,0,0,0,0,0,1,1,1,0,0,1,1,1,0,1,9,9,9,9,9,1},{0,0,0,0,0,1,9,9,9,1,1,9,9,9,1,1,9,9,9,1,1,0},
  {0,0,0,0,1,9,9,9,9,9,9,9,9,9,9,9,9,9,9,1,0,0},{0,0,1,1,9,9,9,9,9,9,9,9,9,9,9,9,9,1,0,0,0,0},
  {0,1,9,9,9,9,5,5,5,5,5,5,5,5,9,9,9,1,0,0,0,0},{1,1,9,9,9,9,11,7,11,7,11,7,11,9,9,9,1,0,0,0,0},
  {1,0,1,9,9,9,9,9,9,9,9,9,9,9,9,9,1,0,0,0,0},{0,0,1,9,9,9,1,1,1,1,1,1,9,9,9,1,0,0,0,0},
  {0,0,0,1,9,1,0,0,0,0,0,0,1,9,1,0,0,0,0,0,0},{0,0,0,1,9,1,0,0,0,0,0,0,1,9,1,0,0,0,0,0,0},
  {0,0,0,1,9,1,0,0,0,0,0,0,1,9,1,0,0,0,0,0,0},{0,0,1,8,1,0,0,0,0,0,0,1,8,1,0,0,0,0,0,0},
  {0,0,1,1,1,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_ship[15][24] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,1,5,5,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,1,2,2,2,2,1,2,2,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,1,2,2,2,2,2,1,2,2,2,1,0,0,0,0,0,0,0,0},{0,0,0,0,1,2,2,2,2,2,2,1,2,2,2,2,1,0,0,0,0,0,0,0},
  {0,0,0,1,2,2,2,2,2,2,2,1,2,2,2,2,2,1,0,0,0,0,0,0},{0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0},{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
  {0,1,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,1,0},{0,0,1,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,1,0,0,0},
  {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawBiome6_Desert(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, false, 2);

  // Пирамиды
  drawPixelMountain(44, 34, 62, 82, isNight ? 0x6B4D : 0xFFE0, isNight ? 0x41A1 : 0xC444, isNight ? 0x6B4D : 0xFFE0);
  drawPixelMountain(92, 44, 48, 82, isNight ? 0x5AEB : 0xFD20, isNight ? 0x39E7 : 0x9B26, isNight ? 0x5AEB : 0xFD20);

  // Барханы
  uint16_t sand1 = isNight ? 0x41A1 : 0xFD20;
  uint16_t sand2 = isNight ? 0x2965 : 0xC444;
  fillDitherRect(0, 82, 160, 46, sand1, sand2, 2);

  // Оазис справа снизу
  spr.fillEllipse(128, 108, 22, 7, isNight ? 0x0969 : 0x1B94);
  spr.drawEllipse(128, 108, 22, 7, 0x2EE6);
  // Пальма у оазиса
  spr.fillRect(142, 78, 3, 24, 0x7A21);
  spr.fillTriangle(143, 78, 128, 83, 134, 75, 0x2EE6);
  spr.fillTriangle(143, 78, 158, 83, 152, 75, 0x2EE6);
  spr.fillTriangle(143, 78, 132, 71, 143, 73, 0x6F2A);
  spr.fillTriangle(143, 78, 154, 71, 143, 73, 0x6F2A);

  // Кактус слева
  spr.fillRoundRect(16, 84, 5, 22, 2, 0x2EE6);
  spr.fillRoundRect(11, 90, 5, 4, 1, 0x2EE6);
  spr.fillRoundRect(11, 86, 3, 7, 1, 0x2EE6);
  spr.fillRoundRect(21, 92, 5, 4, 1, 0x2EE6);
  spr.fillRoundRect(23, 87, 3, 8, 1, 0x2EE6);

  // Идущий верблюд
  int camX = ((ms / 45) % 210) - 25;
  drawSprite16(&spr_camel[0][0], 22, 16, camX, 94, 1, false);
}

void drawBiome7_Lighthouse(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season);

  // Море (y = 76..128)
  uint16_t seaC1 = (season == 0) ? 0x5E7F : (isNight ? 0x0969 : 0x1B5B);
  uint16_t seaC2 = (season == 0) ? 0xDEFB : (isNight ? 0x1084 : 0x1B94);
  fillDitherRect(0, 76, 160, 52, seaC1, seaC2, 2);
  for (int y = 80; y < 124; y += 7) {
    int sh = (int)(sinf(ms / 420.0f + y) * 3.0f);
    spr.drawFastHLine(52 + sh, y, 26, 0x8F1F);
    spr.drawFastHLine(112 - sh, y + 3, 24, 0x8F1F);
  }

  // Скалистый утёс слева (x = 0..46, y = 66..128)
  fillDitherRect(0, 68, 44, 60, 0x4A49, 0x2965, 2);
  spr.drawFastVLine(44, 68, 60, 0x0841);
  if (season == 0) spr.fillRect(0, 66, 44, 4, 0xFFFF);

  // Лестница на скале для спуска к пирсу (x = 38..43, y = 68..96)
  spr.drawFastVLine(38, 68, 28, 0x7A21);
  spr.drawFastVLine(43, 68, 28, 0x7A21);
  for (int sy = 71; sy <= 94; sy += 4) spr.drawFastHLine(38, sy, 6, 0xC444);

  // Деревянный пирс (x = 44..78, y = 96)
  spr.fillRect(44, 96, 34, 4, 0x7A21);
  spr.drawRect(44, 96, 34, 4, 0x0841);
  spr.fillRect(52, 100, 3, 14, 0x5A23);
  spr.fillRect(70, 100, 3, 14, 0x5A23);

  // Башня маяка (x = 14..30, y = 26..68)
  for (int seg = 0; seg < 4; seg++) {
    int sy = 26 + seg * 10;
    uint16_t col = (seg % 2 == 0) ? 0xE041 : 0xFFFF;
    spr.fillRect(15 + seg / 2, sy, 14 - seg, 10, col);
    spr.drawRect(15 + seg / 2, sy, 14 - seg, 10, 0x0841);
  }
  // Фонарная рубка маяка и вращающийся луч света
  spr.fillRect(16, 18, 12, 8, (isNight || dayPhase == 3 || isRain) ? 0xFFE0 : 0x5E7F);
  spr.drawRect(16, 18, 12, 8, 0x0841);
  spr.fillTriangle(14, 18, 30, 18, 22, 11, 0xE041);

  if (isNight || dayPhase == 3 || isRain) {
    int beamLen = 56 + (int)(sinf(ms / 500.0f) * 32.0f);
    if (beamLen > 12) {
      for (int dx = 0; dx < beamLen; dx++) {
        int spread = 2 + dx / 6;
        spr.drawFastVLine(28 + dx, 22 - spread / 2, spread, 0xFFE0);
      }
    }
  }

  // Рыбак на пирсе с удочкой
  drawSprite16(&spr_person[0][0][0], 14, 20, 68, 86, 1, false, 11, 0xFD20);
  spr.drawLine(73, 86, 86, 78, 0x7A21);
  spr.drawFastVLine(86, 78, 20, 0xFFFF);

  // Парусник на горизонте
  int shipX = 148 - ((ms / 60) % 90);
  drawSprite16(&spr_ship[0][0], 24, 15, shipX, 82, 1, true);
}
// =========================================================================
// КОНЕЦ БЛОКА 22.8 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.9 ИЗ 25: БИОМ 8 (ДЕРЕВНЯ) И БИОМ 9 (ЛЕСНАЯ ПОЛЯНА)
// =========================================================================
const uint8_t spr_cow[14][22] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,1,1,2,1,0},
  {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,1},{0,1,1,2,2,2,1,1,2,2,2,2,2,2,2,2,1,2,2,1,2,1},
  {1,0,1,2,1,1,1,2,2,2,1,1,2,2,2,2,2,2,2,2,14,1},{1,0,1,2,1,1,2,2,2,1,1,1,2,2,2,2,2,14,14,14,1,0},
  {0,0,1,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1,0,0},{0,0,1,2,2,2,14,14,14,2,2,2,2,1,0,0,0,0,0,0,0,0},
  {0,0,0,1,2,1,1,1,1,1,1,1,2,1,0,0,0,0,0,0,0,0},{0,0,0,1,2,1,0,0,0,0,0,1,2,1,0,0,0,0,0,0,0,0},
  {0,0,0,1,2,1,0,0,0,0,0,1,2,1,0,0,0,0,0,0,0,0},{0,0,0,1,4,1,0,0,0,0,0,1,4,1,0,0,0,0,0,0,0,0},
  {0,0,0,1,1,1,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_ufo[11][24] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,1,10,2,10,10,10,10,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,10,2,10,10,10,10,10,10,1,0,0,0,0,0,0,0},{0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,1,1,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,1,1,0},{1,3,7,3,3,5,3,3,12,3,3,7,3,3,5,3,3,12,3,3,7,3,3,1},
  {0,1,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,1,1,0},{0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,1,7,1,0,0,1,7,1,0,0,1,7,1,0,0,0,0,0},{0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_fox_walk[2][13][20] PROGMEM = {
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,1,6,1,6,1,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,1,6,6,6,6,6,1,0,0},{0,1,1,1,0,0,0,0,0,0,0,1,6,1,6,2,2,1,1,0},
    {1,6,6,2,1,0,1,1,1,1,1,1,6,6,6,2,2,2,1,0},{1,6,2,2,1,1,6,6,6,6,6,6,6,6,1,1,1,1,0,0},
    {1,6,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0,0,0,0},{0,1,1,1,6,6,6,6,6,6,6,6,6,1,0,0,0,0,0,0},
    {0,0,0,0,1,6,1,1,1,1,1,6,1,0,0,0,0,0,0,0},{0,0,0,1,6,1,0,0,0,0,0,1,6,1,0,0,0,0,0,0},
    {0,0,1,4,1,0,0,0,0,0,0,0,1,4,1,0,0,0,0,0},{0,0,1,1,1,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,1,6,1,6,1,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,1,6,6,6,6,6,1,0,0},{0,1,1,1,0,0,0,0,0,0,0,1,6,1,6,2,2,1,1,0},
    {1,6,6,2,1,0,1,1,1,1,1,1,6,6,6,2,2,2,1,0},{1,6,2,2,1,1,6,6,6,6,6,6,6,6,1,1,1,1,0,0},
    {1,6,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0,0,0,0},{0,1,1,1,6,6,6,6,6,6,6,6,6,1,0,0,0,0,0,0},
    {0,0,0,0,1,6,1,1,1,1,1,6,1,0,0,0,0,0,0,0},{0,0,0,0,0,1,6,1,0,1,6,1,0,0,0,0,0,0,0},
    {0,0,0,0,0,1,4,1,0,1,4,1,0,0,0,0,0,0,0},{0,0,0,0,0,1,1,1,0,1,1,1,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

void drawBiome8_Village(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season);

  uint16_t g1 = (season == 0) ? 0xFFFF : (season == 3) ? 0xFD20 : 0x2EE6;
  uint16_t g2 = (season == 0) ? 0xDEFB : (season == 3) ? 0xB300 : 0x1544;
  fillDitherRect(0, 76, 160, 52, g1, g2, 2);

  // Деревенская изба слева (x = 12..54, y = 52..86)
  spr.fillRect(14, 54, 38, 30, isNight ? 0x5A23 : 0x9B26);
  spr.drawRect(14, 54, 38, 30, 0x0841);
  drawPixelRoof(10, 54, 46, 14, (season == 0) ? 0xFFFF : 0x8800, season == 0);
  // Печная труба с дымом
  spr.fillRect(40, 36, 6, 10, 0x8800);
  for (int s = 0; s < 3; s++) {
    int age = (ms / 90 + s * 8) % 24;
    spr.fillCircle(43 + age / 3, 33 - age / 2, 2 + age / 10, 0xDEFB);
  }
  // Окно с тёплым светом
  spr.fillRect(22, 62, 10, 10, 0x0841);
  spr.fillRect(23, 63, 8, 8, (isNight || dayPhase == 3) ? 0xFFE0 : 0x5E7F);
  spr.drawFastVLine(27, 63, 8, 0x5A23);
  spr.drawFastHLine(23, 67, 8, 0x5A23);
  // Дверь
  spr.fillRect(38, 64, 9, 20, 0x5A23);

  // Забор и стог сена
  for (int fx = 54; fx <= 86; fx += 5) spr.fillRect(fx, 76, 2, 10, 0x7A21);
  spr.drawFastHLine(54, 79, 34, 0x7A21);
  drawPixelHaystack(74, 86, season == 0);

  // Ночью — прилёт НЛО и похищение коровы в луч (сначала луч и корова, затем тарелка поверх!)
  if (isNight) {
    uint32_t tn = ms % 11000;
    int ufoX = 116;
    int cowY = 104;
    bool beamOn = false;

    if (tn < 2500) {
      ufoX = 185 - (int)((tn * 69) / 2500);
    } else if (tn < 5500) {
      beamOn = true;
      cowY = 104 - (int)(((tn - 2500) * 58) / 3000);
    } else if (tn < 8000) {
      beamOn = true;
      cowY = 46 + (int)(((tn - 5500) * 58) / 2500);
    } else {
      ufoX = 116 + (int)(((tn - 8000) * 70) / 3000);
    }

    if (beamOn) {
      for (int dy = 0; dy < 66; dy += 2) {
        int hw = 4 + dy / 4;
        spr.drawFastHLine(ufoX - hw, 42 + dy, hw * 2, (dy % 4 == 0) ? 0x07FF : 0x07E0);
      }
    }
    if (cowY > 44) {
      drawSprite16(&spr_cow[0][0], 22, 14, ufoX, cowY, 1, true);
    }
    drawSprite16(&spr_ufo[0][0], 24, 11, ufoX, 38, 1, false);
  } else {
    int cowX = 116 + (int)(sinf(ms / 2800.0f) * 18.0f);
    drawSprite16(&spr_cow[0][0], 22, 14, cowX, 104, 1, cosf(ms / 2800.0f) > 0);
  }
}

void drawBiome9_Forest(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season);

  uint16_t g1 = (season == 0) ? 0xFFFF : (season == 3) ? 0xFD20 : 0x2EE6;
  uint16_t g2 = (season == 0) ? 0xDEFB : (season == 3) ? 0xB300 : 0x1544;
  fillDitherRect(0, 74, 160, 54, g1, g2, 2);

  uint16_t tL = (season == 0) ? 0xFFFF : (season == 3) ? 0xFFE0 : 0x6F2A;
  uint16_t tM = (season == 0) ? 0xDEFB : (season == 3) ? 0xFD20 : 0x2EE6;
  uint16_t tS = (season == 0) ? 0x7BCF : (season == 3) ? 0xB300 : 0x1544;
  drawPixelTree(16, 82, tL, tM, tS);
  drawPixelTree(46, 78, tL, tM, tS);
  drawPixelTree(118, 78, tL, tM, tS);
  drawPixelTree(146, 84, tL, tM, tS);

  // Лесной ручей/прудик слева снизу
  spr.fillEllipse(34, 112, 24, 8, (season == 0) ? 0x8F1F : (isNight ? 0x0969 : 0x1B94));
  // Оленёнок пьёт воду с берега пруда (не заходя в воду)
  drawSprite16(&spr_deer[0][0], 18, 15, 62, 104, 1, true);

  if (isNight || dayPhase == 3) {
    // Вечером/ночью — уютный костёр в центре поляны (звери разведены без наложения)
    drawSoftGlow(92, 100, 22, 0xFD20, g1);
    drawPixelFireplaceFire(92, 98, ms);
    drawSprite16(&spr_fox_walk[0][0][0], 20, 13, 122, 104, 1, true);
  } else {
    // Днём — двухкадровая лиса плавно выходит из-за кустов справа, гуляет и уходит обратно
    uint32_t tf = ms % 11000;
    int foxX = 175;
    bool foxLeft = true;
    if (tf < 4500) {
      foxX = 172 - (int)((tf * 74) / 4500);
      foxLeft = true;
    } else if (tf < 6500) {
      foxX = 98;
      foxLeft = true;
    } else {
      foxX = 98 + (int)(((tf - 6500) * 74) / 4500);
      foxLeft = false;
    }
    int fFrame = (ms / 180) % 2;
    drawSprite16(&spr_fox_walk[fFrame][0][0], 20, 13, foxX, 100, 1, foxLeft);
  }

  // Куст справа на переднем плане (лиса прячется за него)
  drawPixelBush(148, 108, tM, season == 0, 0xE041);
  if (season == 2 || season == 3) drawPixelMushroom(82, 118, true);
}
// =========================================================================
// КОНЕЦ БЛОКА 22.9 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.10А ИЗ 25: БИОМ 10 (КОСМОС) И СПРАЙТЫ ДЕДА МОРОЗА
// =========================================================================
const uint8_t spr_astronaut[18][14] PROGMEM = {
  {0,0,0,0,1,1,1,1,1,1,0,0,0,0},{0,0,0,1,2,2,2,2,2,2,1,0,0,0},{0,0,1,2,10,10,10,10,10,2,1,0,0,0},
  {0,0,1,2,10,2,10,10,10,2,1,0,0,0},{0,0,1,2,10,10,10,10,10,2,1,0,0,0},{0,0,0,1,2,2,2,2,2,2,1,0,0,0},
  {0,1,1,1,2,2,5,5,2,2,1,1,0,0},{1,3,1,2,2,11,5,5,2,2,2,2,1,0},{1,3,1,2,2,2,2,2,2,2,1,2,1,0},
  {1,3,1,2,2,2,2,2,2,2,1,3,1,0},{0,1,1,2,2,2,2,2,2,2,1,1,0,0},{0,0,0,1,2,2,1,1,2,2,1,0,0,0},
  {0,0,0,1,2,2,1,1,2,2,1,0,0,0},{0,0,0,1,2,2,1,1,2,2,1,0,0,0},{0,0,0,1,3,3,1,1,3,3,1,0,0,0},
  {0,0,1,1,1,1,0,0,1,1,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_rover[13][22] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,10,10,1,0,0,0,0},
  {0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,1,1,0,0,0,0,0},{0,0,0,0,1,7,7,7,7,1,0,0,0,0,0,0,1,0,0,0,0,0},
  {0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,1,0,0,0,0,0},{0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,1,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,1,0,0},{1,7,11,11,7,5,7,11,11,7,7,7,7,7,7,7,7,7,7,7,1,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0},{0,1,4,3,4,1,0,0,1,4,3,4,1,0,0,1,4,3,4,1,0,0},
  {0,1,3,2,3,1,0,0,1,3,2,3,1,0,0,1,3,2,3,1,0,0},{0,0,1,1,1,0,0,0,0,1,1,1,0,0,0,0,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_santa_sleigh[16][34] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,1,0,0,0},
  {0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0},
  {0,0,0,0,0,0,0,1,5,5,5,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,9,1,0,0,0},
  {0,0,0,0,0,0,1,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,1,9,5,1,0,0},
  {0,0,0,0,0,0,1,18,1,18,18,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,9,9,1,0,0},
  {0,0,1,1,1,0,1,2,2,2,2,2,1,0,0,0,0,0,0,0,0,1,1,1,1,1,9,9,9,1,0,0,0,0},
  {0,1,12,7,12,1,1,5,5,5,5,1,0,0,0,0,0,0,0,1,9,9,9,9,9,9,9,1,0,0,0,0,0,0},
  {1,12,12,12,12,1,5,5,2,5,5,5,1,0,0,0,0,0,1,9,9,9,9,9,9,9,9,1,0,0,0,0,0,0},
  {1,5,5,5,5,5,5,5,2,5,5,5,5,1,1,1,1,1,7,7,9,9,9,9,9,9,9,1,0,0,0,0,0,0},
  {1,5,7,7,7,7,7,7,7,7,7,7,7,5,1,0,0,0,0,1,9,9,1,1,1,9,9,1,0,0,0,0,0,0},
  {0,1,5,5,5,5,5,5,5,5,5,5,5,1,0,0,0,0,0,1,9,1,0,0,0,1,9,1,0,0,0,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,1,9,1,0,0,0,0,0,1,9,1,0,0,0,0,0},
  {0,0,0,0,1,7,0,0,0,0,1,7,0,0,0,0,0,0,1,8,1,0,0,0,0,0,1,8,1,0,0,0,0,0},
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,1,1,1,0,0,0,0,0,1,1,1,0,0,0,0,0},
  {0,1,7,7,7,7,7,7,7,7,7,7,7,7,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawBiome10_Space(uint8_t hour, uint32_t ms) {
  spr.fillScreen(0x0000);
  for (int i = 0; i < 38; i++) {
    int sx = (i * 41 + 9) % 156 + 2;
    int sy = (i * 23 + 5) % 76 + 2;
    uint16_t sc = ((ms / 320 + i) % 4 == 0) ? 0xFFE0 : ((i % 3 == 0) ? 0x07FF : 0xFFFF);
    spr.drawPixel(sx, sy, sc);
  }

  // Планета Земля и Сатурн
  int ex = 132, ey = 28;
  for (int dy = -14; dy <= 14; dy++) {
    int hw = (int)sqrtf((float)(196 - dy * dy));
    spr.drawFastHLine(ex - hw, ey + dy, hw * 2, 0x1B5B);
  }
  spr.fillCircle(ex - 4, ey - 3, 5, 0x2EE6);
  spr.fillCircle(ex + 5, ey + 4, 4, 0x2EE6);
  spr.drawCircle(ex, ey, 14, 0x5E7F);

  spr.fillCircle(28, 22, 6, 0xFD20);
  spr.drawLine(16, 25, 40, 19, 0xFFE0);
  spr.drawLine(17, 26, 39, 20, 0xC444);

  // Лунная поверхность с кратерами
  fillDitherRect(0, 78, 160, 50, 0x6B4D, 0x4A49, 2);
  spr.drawEllipse(36, 112, 14, 4, 0x2965);
  spr.drawEllipse(124, 116, 16, 5, 0x2965);

  // Посадочный модуль слева (x = 12..46, y = 46..84)
  spr.fillTriangle(16, 76, 22, 64, 12, 84, 0xFFE0);
  spr.fillTriangle(42, 76, 36, 64, 46, 84, 0xFFE0);
  spr.fillRect(18, 52, 22, 20, 0xDEFB);
  spr.drawRect(18, 52, 22, 20, 0x0841);
  spr.fillRect(22, 46, 14, 8, 0xFFE0);
  // Окно модуля (горит ночью, когда космонавт спит внутри)
  bool astroSleeping = (hour >= 22 || hour < 6);
  spr.fillRect(25, 56, 8, 8, astroSleeping ? 0xFFE0 : 0x18E3);

  // Флаг на Луне (x = 56, y = 56..82)
  spr.drawFastVLine(56, 56, 26, 0xFFFF);
  spr.fillRect(57, 56, 12, 3, 0xFFFF);
  spr.fillRect(57, 59, 12, 3, 0x1B5B);
  spr.fillRect(57, 62, 12, 3, 0xE041);

  // 6-колёсный луноход (x = 122, y = 84)
  int rovX = 124 + (int)(sinf(ms / 2400.0f) * 14.0f);
  drawSprite16(&spr_rover[0][0], 22, 13, rovX, 84, 1, cosf(ms / 2400.0f) < 0);

  // Суточный цикл космонавта (22..6 спит в модуле, 6..18 работает у флага/лунохода, 18..22 приветствует пролетающий НЛО)
  if (astroSleeping) {
    if ((ms / 600) % 2 == 0) spr.drawBitmap(34, 40, bmp_zzz, 16, 16, 0x07FF);
  } else if (hour >= 18 && hour < 22) {
    int ufoX = 88 + (int)(sinf(ms / 1100.0f) * 28.0f);
    drawSprite16(&spr_ufo[0][0], 24, 11, ufoX, 42, 1, false);
    int hop = abs((int)(sinf(ms / 220.0f) * 3.0f));
    drawSprite16(&spr_astronaut[0][0], 14, 18, 74, 88 - hop, 1, false);
  } else {
    int astX = 76 + (int)(sinf(ms / 2000.0f) * 18.0f);
    int hop = abs((int)(sinf(ms / 280.0f) * 2.0f));
    drawSprite16(&spr_astronaut[0][0], 14, 18, astX, 90 - hop, 1, cosf(ms / 2000.0f) < 0);
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.10А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.10Б ИЗ 25: 6 ПРАЗДНИЧНЫХ ОТКРЫТОК И РЕНДЕР ОТКРЫТОК
// =========================================================================
void drawHoliday1_NewYear(uint32_t ms) {
  drawPostcardSky(0, false, 0);
  fillDitherRect(0, 82, 160, 46, 0xFFFF, 0xDEFB, 2);

  // Новогодняя ёлка слева (x = 34, y = 40..98)
  int tx = 34;
  spr.fillRect(tx - 3, 92, 6, 8, 0x7A21);
  spr.fillTriangle(tx, 36, tx - 18, 60, tx + 18, 60, 0x2EE6);
  spr.fillTriangle(tx, 50, tx - 22, 76, tx + 22, 76, 0x2EE6);
  spr.fillTriangle(tx, 64, tx - 26, 92, tx + 26, 92, 0x2EE6);
  // Звезда и мигающие гирлянды
  spr.fillCircle(tx, 34, 4, ((ms / 250) % 2 == 0) ? 0xFFE0 : 0xE041);
  uint16_t bCols[4] = { 0xE041, 0xFFE0, 0x07FF, 0xF81F };
  for (int i = 0; i < 9; i++) {
    int bx = tx - 12 + (i % 3) * 12;
    int by = 52 + (i / 3) * 14;
    spr.fillCircle(bx, by, 2, bCols[(i + ms / 300) % 4]);
  }
  // Подарки под ёлкой
  spr.fillRect(14, 92, 10, 8, 0xE041); spr.drawFastVLine(19, 92, 8, 0xFFE0);
  spr.fillRect(46, 93, 11, 7, 0x1B5B); spr.drawFastVLine(51, 93, 7, 0xFFE0);

  // Крупный Дед Мороз в санях с оленем (scale = 2!)
  int santaX = ((ms / 28) % 240) - 40;
  int santaY = 26 + (int)(sinf(ms / 400.0f) * 3.0f);
  drawSprite16(&spr_santa_sleigh[0][0], 34, 16, santaX, santaY, 2, false);

  // Снеговик справа (x = 128, y = 78..104)
  spr.fillCircle(128, 96, 9, 0xFFFF); spr.drawCircle(128, 96, 9, 0x5E7F);
  spr.fillCircle(128, 83, 7, 0xFFFF); spr.drawCircle(128, 83, 7, 0x5E7F);
  spr.fillCircle(128, 73, 5, 0xFFFF); spr.drawCircle(128, 73, 5, 0x5E7F);
  spr.fillRect(123, 65, 10, 4, 0xE041);
  spr.drawFastHLine(125, 73, 4, 0xFD20);

  // Снегопад
  for (int i = 0; i < 16; i++) {
    int sx = (i * 29 + (ms / 45)) % 160;
    int sy = (i * 19 + (ms / 35)) % 124;
    spr.drawPixel(sx, sy, 0xFFFF);
  }
}

void drawHoliday2_Christmas(uint32_t ms) {
  drawPostcardSky(0, false, 0);
  fillDitherRect(0, 84, 160, 44, 0xFFFF, 0xDEFB, 2);

  // Вифлеемская звезда с сиянием
  drawSoftGlow(80, 22, 18, 0xFFE0, 0x0821);
  spr.drawFastHLine(66, 22, 28, 0xFFFF);
  spr.drawFastVLine(80, 10, 24, 0xFFFF);
  spr.drawLine(72, 14, 88, 30, 0xFFE0);
  spr.drawLine(88, 14, 72, 30, 0xFFE0);

  // Храм со снежными куполами
  spr.fillRect(56, 52, 48, 34, 0xFFFF);
  spr.drawRect(56, 52, 48, 34, 0x5E7F);
  spr.fillCircle(80, 42, 10, 0xFFE0);
  spr.fillTriangle(72, 40, 88, 40, 80, 28, 0xFFE0);
  spr.fillCircle(63, 48, 6, 0x1B5B);
  spr.fillCircle(97, 48, 6, 0x1B5B);
  // Окна с тёплым светом
  spr.fillRoundRect(76, 62, 8, 14, 3, 0xFFE0);
  spr.fillRoundRect(63, 64, 6, 10, 2, 0xFFE0);
  spr.fillRoundRect(91, 64, 6, 10, 2, 0xFFE0);

  drawPixelTree(24, 88, 0xFFFF, 0xDEFB, 0x5E7F);
  drawPixelTree(136, 88, 0xFFFF, 0xDEFB, 0x5E7F);
}

void drawHoliday3_23Feb(uint32_t ms) {
  drawPostcardSky(2, false, 0);
  fillDitherRect(0, 82, 160, 46, 0xFFFF, 0xDEFB, 2);

  // 16-bit Спасская башня (x = 18..46, y = 22..84)
  spr.fillRect(20, 46, 24, 38, 0x8800);
  spr.drawRect(20, 46, 24, 38, 0x0841);
  spr.fillRect(23, 36, 18, 10, 0xB300);
  spr.fillCircle(32, 56, 7, 0x0841);
  spr.fillCircle(32, 56, 6, 0xFFFF);
  spr.drawFastVLine(32, 52, 5, 0x0841);
  spr.drawFastHLine(32, 56, 4, 0xE041);
  spr.fillTriangle(22, 36, 42, 36, 32, 18, 0x2EE6);
  // Рубиновая звезда на шпиле
  spr.fillCircle(32, 15, 3, 0xE041);

  // 16-bit Парадный танк едет по площади
  int tx = 96 + (int)(sinf(ms / 1800.0f) * 26.0f);
  int ty = 86;
  // Гусеницы с катками
  spr.fillRoundRect(tx - 24, ty + 6, 48, 8, 4, 0x2965);
  spr.drawRoundRect(tx - 24, ty + 6, 48, 8, 4, 0x0841);
  for (int w = -18; w <= 18; w += 9) spr.fillCircle(tx + w, ty + 10, 2, 0xAD55);
  // Бронекорпус и башня с пушкой
  spr.fillRoundRect(tx - 20, ty - 1, 40, 8, 2, 0x2EE6);
  spr.drawRoundRect(tx - 20, ty - 1, 40, 8, 2, 0x0841);
  spr.fillRoundRect(tx - 11, ty - 8, 22, 8, 3, 0x6F2A);
  spr.drawRoundRect(tx - 11, ty - 8, 22, 8, 3, 0x0841);
  spr.fillRect(tx + 11, ty - 6, 18, 3, 0x2EE6);
  spr.fillCircle(tx, ty - 4, 2, 0xE041);
}

void drawHoliday4_8March(uint32_t ms) {
  drawPostcardSky(1, false, 1);
  fillDitherRect(0, 80, 160, 48, 0x6F2A, 0x2EE6, 2);

  // Букет ярких тюльпанов по центру
  uint16_t tulCols[5] = { 0xE041, 0xFFE0, 0xF81F, 0xFD20, 0xFB38 };
  for (int i = 0; i < 5; i++) {
    int fx = 44 + i * 18;
    int sway = (int)(sinf(ms / 400.0f + i) * 2.0f);
    spr.drawLine(80, 106, fx + sway, 66, 0x0320);
    spr.drawLine(81, 106, fx + 1 + sway, 66, 0x2EE6);
    spr.fillRoundRect(fx - 5 + sway, 54, 11, 13, 4, tulCols[i]);
    spr.fillTriangle(fx - 5 + sway, 54, fx - 2 + sway, 49, fx + sway, 54, tulCols[i]);
    spr.fillTriangle(fx + 5 + sway, 54, fx + 2 + sway, 49, fx + sway, 54, tulCols[i]);
  }
  // Праздничная лента с бантом
  spr.fillTriangle(72, 92, 88, 92, 80, 108, 0xF81F);
  spr.fillCircle(80, 92, 4, 0xFFE0);
}

void drawHoliday5_1May(uint32_t ms) {
  drawPostcardSky(2, false, 1);
  fillDitherRect(0, 80, 160, 48, 0x6F2A, 0x2EE6, 2);

  // Цветущие весенние деревья и воздушные шары
  drawPixelTree(28, 86, 0xFFFF, 0xFB38, 0x2EE6);
  drawPixelTree(132, 86, 0xFFFF, 0xFB38, 0x2EE6);

  uint16_t bCols[4] = { 0xE041, 0xFFE0, 0x07FF, 0xF81F };
  for (int i = 0; i < 6; i++) {
    int bx = 54 + i * 11;
    int by = 64 - ((ms / 60 + i * 14) % 48);
    spr.drawFastVLine(bx, by + 6, 12, 0xFFFF);
    spr.fillCircle(bx, by, 5, bCols[i % 4]);
    spr.fillCircle(bx - 1, by - 2, 1, 0xFFFF);
  }
}

void drawHoliday6_9May(uint32_t ms) {
  drawPostcardSky(0, false, 1);
  fillDitherRect(0, 84, 160, 44, 0x2EE6, 0x1544, 2);

  // Праздничный салют в ночном небе
  int burstPhase = (ms / 90) % 18;
  uint16_t fwCols[3] = { 0xFFE0, 0xE041, 0x07FF };
  int fcx[3] = { 42, 84, 124 };
  int fcy[3] = { 26, 20, 30 };
  for (int b = 0; b < 3; b++) {
    int r = (burstPhase + b * 5) % 18;
    for (int k = 0; k < 8; k++) {
      float a = k * 0.7854f;
      int px = fcx[b] + (int)roundf(cosf(a) * r);
      int py = fcy[b] + (int)roundf(sinf(a) * r);
      spr.fillCircle(px, py, 1, fwCols[(b + k) % 3]);
    }
  }

  // Вечный огонь и звезда мемориала
  spr.fillRect(62, 86, 36, 8, 0x7BCF);
  spr.drawRect(62, 86, 36, 8, 0x0841);
  spr.fillTriangle(74, 86, 86, 86, 80, 81, 0xFFE0);
  drawPixelFireplaceFire(80, 74, ms);
}

void drawLivingPostcardPage() {
  uint32_t ms = millis();
  if (ms - lastPostcardAutoSwitch > POSTCARD_AUTO_INTERVAL_MS) {
    lastPostcardAutoSwitch = ms;
    biomeIndex = getNextUniqueBiome();
  }

  time_t now = time(nullptr);
  struct tm t;
  uint8_t hour = 14, minute = 0, month = 6;
  if (now >= 1600000000) {
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&now, &t);
    hour = t.tm_hour;
    minute = t.tm_min;
    month = t.tm_mon + 1;
  }

  bool isRain = (forcedWeather >= 0) ? (forcedWeather == 1) : (weatherMain == "Rain");
  uint8_t hol = getTodayPostcardHoliday();

  if (biomeIndex == 11 && hol > 0) {
    if (hol == 1)      drawHoliday1_NewYear(ms);
    else if (hol == 2) drawHoliday2_Christmas(ms);
    else if (hol == 3) drawHoliday3_23Feb(ms);
    else if (hol == 4) drawHoliday4_8March(ms);
    else if (hol == 5) drawHoliday5_1May(ms);
    else               drawHoliday6_9May(ms);
  } else {
    int b = biomeIndex % 11;
    if (b == 0)       drawBiome0_Station(hour, minute, month, isRain, ms);
    else if (b == 1)  drawBiome1_City(hour, month, isRain, ms);
    else if (b == 2)  drawBiome2_CatRoom(hour, minute, month, isRain, ms);
    else if (b == 3)  drawBiome3_Japan(hour, month, isRain, ms);
    else if (b == 4)  drawBiome4_Arctic(hour, month, isRain, ms);
    else if (b == 5)  drawBiome5_MountainLake(hour, month, isRain, ms);
    else if (b == 6)  drawBiome6_Desert(hour, month, isRain, ms);
    else if (b == 7)  drawBiome7_Lighthouse(hour, month, isRain, ms);
    else if (b == 8)  drawBiome8_Village(hour, month, isRain, ms);
    else if (b == 9)  drawBiome9_Forest(hour, month, isRain, ms);
    else              drawBiome10_Space(hour, ms);
  }

  // Осадки (дождь / снег) поверх сцены
  if (isRain && (biomeIndex % 11) != 6 && (biomeIndex % 11) != 10) {
    uint8_t season = getPostcardSeason(month);
    bool isSnow = (season == 0) || ((biomeIndex % 11) == 4);
    for (int i = 0; i < 18; i++) {
      int rx = (i * 23 + (ms / (isSnow ? 40 : 12))) % 160;
      int ry = (i * 17 + (ms / (isSnow ? 30 : 8))) % 126;
      if (isSnow) spr.drawPixel(rx, ry, 0xFFFF);
      else        spr.drawLine(rx, ry, rx - 1, ry + 3, 0x5E7F);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 22.10Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 23.1 ИЗ 25: СКРИНСЕЙВЕРЫ (АРКАНОИД, INVADERS, ЗМЕЙКА, ДИНО)
// =========================================================================
bool screensaverActive = false;
int screensaverType = 0;
unsigned long lastScreensaverSwitch = 0;

int saverBag[8], saverBagPos = 99, saverBagSize = 0, lastSaverShown = -1;

int getNextUniqueSaver(int totalSavers) {
  if (totalSavers <= 1) return 0;
  if (saverBagPos >= saverBagSize || saverBagSize != totalSavers) {
    saverBagSize = totalSavers;
    for (int i = 0; i < saverBagSize; i++) saverBag[i] = i;
    for (int i = saverBagSize - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = saverBag[i]; saverBag[i] = saverBag[j]; saverBag[j] = tmp;
    }
    if (saverBag[0] == lastSaverShown && saverBagSize > 1) {
      int tmp = saverBag[0]; saverBag[0] = saverBag[saverBagSize - 1]; saverBag[saverBagSize - 1] = tmp;
    }
    saverBagPos = 0;
  }
  lastSaverShown = saverBag[saverBagPos++];
  return lastSaverShown;
}

void drawSaverClockAndDate() {
  time_t now = time(nullptr);
  if (now < 1600000000) return;
  struct tm t;
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  localtime_r(&now, &t);

  char tBuf[8], dBuf[12];
  snprintf(tBuf, sizeof(tBuf), "%02d:%02d", t.tm_hour, t.tm_min);
  snprintf(dBuf, sizeof(dBuf), "%02d.%02d.%02d", t.tm_mday, t.tm_mon + 1, (t.tm_year + 1900) % 100);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  display.fillRoundRect(2, 1, 34, 11, 2, C_BG);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(4, 10);
  u8g2_for_adafruit_gfx.print(tBuf);

  display.fillRoundRect(108, 1, 50, 11, 2, C_BG);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(110, 10);
  u8g2_for_adafruit_gfx.print(dBuf);
}

// 0: АРКАНОИД (завершаемый раунд — зачищает все 24 кирпича и переходит к следующей игре)
void runSaverBreakout() {
  static bool init = false;
  static float bx = 80, by = 92, vx = 1.9f, vy = -2.1f, padX = 64;
  static bool bricks[3][8];
  static unsigned long winPauseUntil = 0;

  if (!init) {
    for (int r = 0; r < 3; r++)
      for (int c = 0; c < 8; c++) bricks[r][c] = true;
    bx = 80; by = 94; vx = 1.9f; vy = -2.1f; padX = 64;
    winPauseUntil = 0;
    init = true;
  }

  display.fillScreen(C_BG);
  drawSaverClockAndDate();

  if (winPauseUntil != 0) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(44, 66);
    u8g2_for_adafruit_gfx.print("РАУНД ПРОЙДЕН!");
    if (millis() >= winPauseUntil) {
      init = false;
      screensaverType = getNextUniqueSaver(8);
      lastScreensaverSwitch = millis();
    }
    return;
  }

  int activeBricks = 0;
  uint16_t bCols[3] = { C_RED, C_ORANGE, C_GREEN };
  for (int r = 0; r < 3; r++) {
    for (int c = 0; c < 8; c++) {
      if (!bricks[r][c]) continue;
      activeBricks++;
      int rx = 4 + c * 19, ry = 16 + r * 9;
      display.fillRoundRect(rx, ry, 17, 7, 2, bCols[r]);
      if (bx >= rx - 2 && bx <= rx + 19 && by >= ry - 2 && by <= ry + 9) {
        bricks[r][c] = false;
        vy = -vy;
      }
    }
  }

  if (activeBricks == 0) {
    winPauseUntil = millis() + 1400UL;
    return;
  }

  bx += vx; by += vy;
  if (bx < 4 || bx > 156) vx = -vx;
  if (by < 14) vy = -vy;
  if (by > 116 && bx >= padX - 4 && bx <= padX + 36) {
    vy = -fabs(vy);
    vx = ((bx - (padX + 16)) / 10.0f) + ((random(-10, 11)) * 0.03f);
    if (fabs(vx) < 0.8f) vx = (vx >= 0) ? 0.9f : -0.9f;
  }
  if (by > 126) { bx = 80; by = 92; vy = -2.1f; }

  float targetPad = bx - 16.0f;
  padX += (targetPad - padX) * 0.25f;
  padX = constrain(padX, 2.0f, 126.0f);

  display.fillRoundRect((int)padX, 118, 32, 5, 2, C_CYAN);
  display.fillCircle((int)bx, (int)by, 3, C_WHITE);
}

// 1: SPACE INVADERS (завершаемая волна из 12 пришельцев)
void runSaverInvaders() {
  static bool init = false;
  static bool alive[2][6];
  static float fleetX = 14, fleetDir = 0.8f, shipX = 72;
  static float bulX = -1, bulY = -1;
  static unsigned long winPauseUntil = 0;

  if (!init) {
    for (int r = 0; r < 2; r++)
      for (int c = 0; c < 6; c++) alive[r][c] = true;
    fleetX = 14; fleetDir = 0.8f; shipX = 72; bulY = -1;
    winPauseUntil = 0;
    init = true;
  }

  display.fillScreen(C_BG);
  drawSaverClockAndDate();

  if (winPauseUntil != 0) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(42, 66);
    u8g2_for_adafruit_gfx.print("ВОЛНА ОТБИТА!");
    if (millis() >= winPauseUntil) {
      init = false;
      screensaverType = getNextUniqueSaver(8);
      lastScreensaverSwitch = millis();
    }
    return;
  }

  int count = 0, targetX = 80;
  for (int r = 0; r < 2; r++) {
    for (int c = 0; c < 6; c++) {
      if (!alive[r][c]) continue;
      count++;
      int ax = (int)fleetX + c * 20;
      int ay = 20 + r * 16;
      targetX = ax + 6;
      uint16_t col = (r == 0) ? C_PINK : C_GREEN;
      display.fillRoundRect(ax, ay, 12, 8, 2, col);
      display.fillRect(ax + 2, ay + 2, 2, 2, C_BG);
      display.fillRect(ax + 8, ay + 2, 2, 2, C_BG);
      if (bulY > 0 && bulX >= ax - 1 && bulX <= ax + 13 && bulY >= ay && bulY <= ay + 9) {
        alive[r][c] = false;
        bulY = -1;
      }
    }
  }

  if (count == 0) {
    winPauseUntil = millis() + 1400UL;
    return;
  }

  fleetX += fleetDir;
  if (fleetX < 6 || fleetX > 36) fleetDir = -fleetDir;

  shipX += ((targetX - 8) - shipX) * 0.18f;
  shipX = constrain(shipX, 4.0f, 140.0f);

  if (bulY < 0) { bulX = shipX + 8; bulY = 112; }
  else {
    bulY -= 5.0f;
    display.fillRect((int)bulX - 1, (int)bulY, 2, 6, C_YELLOW);
  }

  int sx = (int)shipX;
  display.fillTriangle(sx + 8, 112, sx, 122, sx + 16, 122, C_CYAN);
}

// 2: УМНАЯ ЗМЕЙКА (собирает 10 яблок без самопересечения)
void runSaverSnake() {
  static bool init = false;
  static int sx[24], sy[24], len = 5;
  static int ax = 100, ay = 64;
  static unsigned long lastStep = 0;
  static int eaten = 0;

  if (!init) {
    len = 5; eaten = 0;
    for (int i = 0; i < len; i++) { sx[i] = 48 - i * 8; sy[i] = 64; }
    ax = 96; ay = 64;
    init = true;
  }

  display.fillScreen(C_BG);
  drawSaverClockAndDate();

  if (millis() - lastStep > 95UL) {
    lastStep = millis();
    int dx = 0, dy = 0;
    if (sx[0] < ax) dx = 8;
    else if (sx[0] > ax) dx = -8;
    else if (sy[0] < ay) dy = 8;
    else if (sy[0] > ay) dy = -8;

    int nx = sx[0] + dx, ny = sy[0] + dy;
    bool hit = false;
    for (int i = 1; i < len; i++) if (sx[i] == nx && sy[i] == ny) hit = true;
    if (hit || nx < 8 || nx > 144 || ny < 16 || ny > 112) {
      int dirs[4][2] = {{8,0},{-8,0},{0,8},{0,-8}};
      for (int k = 0; k < 4; k++) {
        int tx = sx[0] + dirs[k][0], ty = sy[0] + dirs[k][1];
        if (tx >= 8 && tx <= 144 && ty >= 16 && ty <= 112) {
          bool ok = true;
          for (int i = 1; i < len; i++) if (sx[i] == tx && sy[i] == ty) ok = false;
          if (ok) { nx = tx; ny = ty; break; }
        }
      }
    }

    for (int i = len - 1; i > 0; i--) { sx[i] = sx[i - 1]; sy[i] = sy[i - 1]; }
    sx[0] = nx; sy[0] = ny;

    if (abs(sx[0] - ax) < 6 && abs(sy[0] - ay) < 6) {
      eaten++;
      if (len < 20) len++;
      ax = random(2, 18) * 8;
      ay = random(3, 14) * 8;
      if (eaten >= 10) {
        init = false;
        screensaverType = getNextUniqueSaver(8);
        lastScreensaverSwitch = millis();
        return;
      }
    }
  }

  display.fillCircle(ax + 3, ay + 3, 4, C_RED);
  for (int i = 0; i < len; i++) {
    display.fillRoundRect(sx[i], sy[i], 7, 7, 2, (i == 0) ? C_YELLOW : C_GREEN);
  }
}

// 3: ДИНОЗАВРИК GOOGLE (перепрыгивает 8 кактусов)
void runSaverDino() {
  static float dinoY = 92.0f, dinoVy = 0.0f;
  static float obsX = 165.0f;
  static int jumpedCount = 0;

  display.fillScreen(C_BG);
  drawSaverClockAndDate();

  display.drawFastHLine(0, 112, 160, C_LIGHT);
  obsX -= 3.2f;
  if (obsX < -12) {
    obsX = 165 + random(0, 35);
    jumpedCount++;
    if (jumpedCount >= 8) {
      jumpedCount = 0;
      screensaverType = getNextUniqueSaver(8);
      lastScreensaverSwitch = millis();
      return;
    }
  }

  if (obsX > 26 && obsX < 58 && dinoY >= 91.5f) dinoVy = -7.2f;
  dinoY += dinoVy;
  if (dinoY < 92.0f) dinoVy += 0.55f;
  else { dinoY = 92.0f; dinoVy = 0.0f; }

  int dy = (int)dinoY;
  display.fillRoundRect(22, dy, 14, 18, 3, C_GREEN);
  display.fillRect(30, dy - 4, 10, 8, C_GREEN);
  display.fillPixel(36, dy - 2, C_BG);

  int ox = (int)obsX;
  display.fillRoundRect(ox, 96, 7, 16, 2, C_ORANGE);
  display.fillRect(ox - 3, 101, 3, 6, C_ORANGE);
  display.fillRect(ox + 7, 99, 3, 6, C_ORANGE);
}
// =========================================================================
// КОНЕЦ БЛОКА 23.1 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 23.2 ИЗ 25: СКРИНСЕЙВЕРЫ (ПОНГ, ПАКМАН, ТЕТРИС, КОСМОС)
// =========================================================================
// 4: ПИНГ-ПОНГ (матч до 5 очков со счётом по центру)
void runSaverPong() {
  static float bx = 80, by = 64, vx = 2.4f, vy = 1.7f;
  static float p1Y = 52, p2Y = 52;
  static int s1 = 0, s2 = 0;

  display.fillScreen(C_BG);
  drawSaverClockAndDate();

  for (int y = 16; y < 124; y += 8) display.drawFastVLine(80, y, 4, C_GRAY);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  char sc[12];
  snprintf(sc, sizeof(sc), "%d : %d", s1, s2);
  u8g2_for_adafruit_gfx.setCursor(66, 10);
  u8g2_for_adafruit_gfx.print(sc);

  bx += vx; by += vy;
  if (by < 16 || by > 122) vy = -vy;

  if (bx < 12) {
    if (by >= p1Y - 3 && by <= p1Y + 25) { vx = fabs(vx); vy += ((random(-10, 11)) * 0.04f); }
    else { s2++; bx = 80; by = 64; vx = 2.4f; }
  }
  if (bx > 148) {
    if (by >= p2Y - 3 && by <= p2Y + 25) { vx = -fabs(vx); vy += ((random(-10, 11)) * 0.04f); }
    else { s1++; bx = 80; by = 64; vx = -2.4f; }
  }

  if (s1 >= 5 || s2 >= 5) {
    s1 = 0; s2 = 0;
    screensaverType = getNextUniqueSaver(8);
    lastScreensaverSwitch = millis();
    return;
  }

  p1Y += ((by - 11) - p1Y) * 0.16f;
  p2Y += ((by - 11) - p2Y) * 0.16f;
  p1Y = constrain(p1Y, 15.0f, 102.0f);
  p2Y = constrain(p2Y, 15.0f, 102.0f);

  display.fillRoundRect(5, (int)p1Y, 4, 22, 2, C_CYAN);
  display.fillRoundRect(151, (int)p2Y, 4, 22, 2, C_PINK);
  display.fillCircle((int)bx, (int)by, 3, C_YELLOW);
}

// 5: ЛАБИРИНТ ПАКМАНА (собирает все 18 точек в 3 рядах и завершает уровень)
void runSaverPacman() {
  static bool init = false;
  static bool dots[3][6];
  static float px = 16, py = 32;
  static int targetRow = 0, dirX = 1;

  if (!init) {
    for (int r = 0; r < 3; r++)
      for (int c = 0; c < 6; c++) dots[r][c] = true;
    px = 14; py = 32; targetRow = 0; dirX = 1;
    init = true;
  }

  display.fillScreen(C_BG);
  drawSaverClockAndDate();

  int rowsY[3] = { 32, 66, 100 };
  for (int r = 0; r < 3; r++) {
    display.drawFastHLine(10, rowsY[r] - 12, 140, C_BLUE);
    display.drawFastHLine(10, rowsY[r] + 12, 140, C_BLUE);
  }

  int leftDots = 0;
  for (int r = 0; r < 3; r++) {
    for (int c = 0; c < 6; c++) {
      if (!dots[r][c]) continue;
      leftDots++;
      int dx = 22 + c * 23;
      int dy = rowsY[r];
      display.fillCircle(dx, dy, 2, C_WHITE);
      if (abs((int)px - dx) < 6 && abs((int)py - dy) < 6) dots[r][c] = false;
    }
  }

  if (leftDots == 0) {
    init = false;
    screensaverType = getNextUniqueSaver(8);
    lastScreensaverSwitch = millis();
    return;
  }

  px += dirX * 2.4f;
  if (px > 144) { px = 144; dirX = -1; targetRow = (targetRow + 1) % 3; }
  if (px < 16)  { px = 16;  dirX = 1;  targetRow = (targetRow + 1) % 3; }
  py += (rowsY[targetRow] - py) * 0.25f;

  int ix = (int)px, iy = (int)py;
  display.fillCircle(ix, iy, 7, C_YELLOW);
  if ((millis() / 120) % 2 == 0) {
    if (dirX > 0) display.fillTriangle(ix, iy, ix + 8, iy - 5, ix + 8, iy + 5, C_BG);
    else          display.fillTriangle(ix, iy, ix - 8, iy - 5, ix - 8, iy + 5, C_BG);
  }

  int gx = 160 - ix;
  display.fillRoundRect(gx - 6, iy - 6, 12, 12, 4, C_RED);
  display.fillCircle(gx - 2, iy - 2, 1, C_WHITE);
  display.fillCircle(gx + 2, iy - 2, 1, C_WHITE);
}

// 6: ТЕТРИС (укладывает 14 фигурок в стакан и завершает партию)
void runSaverTetris() {
  static bool init = false;
  static uint16_t grid[12][8];
  static int curX = 3, curY = 0, curW = 2, curH = 2;
  static uint16_t curCol = C_CYAN;
  static int placedCount = 0;
  static unsigned long lastFall = 0;

  if (!init) {
    memset(grid, 0, sizeof(grid));
    placedCount = 0;
    curX = 3; curY = 0; curW = 2; curH = 2; curCol = C_CYAN;
    init = true;
  }

  display.fillScreen(C_BG);
  drawSaverClockAndDate();

  int wellX = 48, wellY = 18, cell = 8;
  display.drawRect(wellX - 2, wellY - 1, 8 * cell + 4, 12 * cell + 3, C_CYAN);

  if (millis() - lastFall > 95UL) {
    lastFall = millis();
    bool canDrop = (curY + curH < 12);
    if (canDrop) {
      for (int dx = 0; dx < curW; dx++) {
        if (grid[curY + curH][curX + dx] != 0) canDrop = false;
      }
    }
    if (canDrop) {
      curY++;
    } else {
      for (int dy = 0; dy < curH; dy++)
        for (int dx = 0; dx < curW; dx++)
          if (curY + dy < 12 && curX + dx < 8) grid[curY + dy][curX + dx] = curCol;

      placedCount++;
      if (placedCount >= 14) {
        init = false;
        screensaverType = getNextUniqueSaver(8);
        lastScreensaverSwitch = millis();
        return;
      }

      uint16_t cols[5] = { C_CYAN, C_YELLOW, C_GREEN, C_PINK, C_ORANGE };
      curCol = cols[random(0, 5)];
      curW = random(2, 4);
      curH = (curW == 3) ? 1 : 2;
      curX = random(0, 9 - curW);
      curY = 0;
    }
  }

  for (int r = 0; r < 12; r++) {
    for (int c = 0; c < 8; c++) {
      if (grid[r][c] != 0) display.fillRect(wellX + c * cell, wellY + r * cell, cell - 1, cell - 1, grid[r][c]);
    }
  }
  for (int dy = 0; dy < curH; dy++)
    for (int dx = 0; dx < curW; dx++)
      display.fillRect(wellX + (curX + dx) * cell, wellY + (curY + dy) * cell, cell - 1, cell - 1, curCol);
}

// 7: КОСМИЧЕСКИЙ ПОЛЁТ (пролетает мимо 8 метеоритов и завершает сектор)
void runSaverSpaceFlight() {
  static float shipY = 64.0f;
  static float metX = 165.0f, metY = 54.0f;
  static int dodged = 0;

  display.fillScreen(C_BG);
  drawSaverClockAndDate();

  for (int i = 0; i < 16; i++) {
    int sx = 160 - ((millis() / 12 + i * 29) % 160);
    int sy = 16 + (i * 19) % 108;
    display.drawPixel(sx, sy, (i % 3 == 0) ? C_CYAN : C_WHITE);
  }

  metX -= 3.6f;
  if (metX < -16) {
    metX = 168;
    metY = random(24, 106);
    dodged++;
    if (dodged >= 8) {
      dodged = 0;
      screensaverType = getNextUniqueSaver(8);
      lastScreensaverSwitch = millis();
      return;
    }
  }

  float desiredY = (metY > 64) ? 34.0f : 94.0f;
  shipY += (desiredY - shipY) * 0.12f;

  int sy = (int)shipY;
  display.fillTriangle(32, sy, 14, sy - 7, 14, sy + 7, C_CYAN);
  display.fillTriangle(14, sy - 3, 6, sy, 14, sy + 3, C_ORANGE);

  display.fillCircle((int)metX, (int)metY, 8, C_ORANGE);
  display.fillCircle((int)metX - 2, (int)metY - 2, 3, C_YELLOW);
}

void runScreensaver() {
  unsigned long now = millis();
  if (now - lastScreensaverSwitch > 40000UL) {
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(8);
  }

  switch (screensaverType) {
    case 0: runSaverBreakout(); break;
    case 1: runSaverInvaders(); break;
    case 2: runSaverSnake(); break;
    case 3: runSaverDino(); break;
    case 4: runSaverPong(); break;
    case 5: runSaverPacman(); break;
    case 6: runSaverTetris(); break;
    default: runSaverSpaceFlight(); break;
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 23.2 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 23.3 ИЗ 25: ИНТЕРНЕТ-РАДИО (12 СТАНЦИЙ)
// =========================================================================
struct RadioStation {
  const char* name;
  const char* host;
  int port;
  const char* path;
};

#define TOTAL_RADIO_STATIONS 12
int currentRadioIndex = 0;

const RadioStation radioStations[TOTAL_RADIO_STATIONS] = {
  { "Европа Плюс",    "ep128.hostingradio.ru",   8030, "/ep128" },
  { "Русское Радио",  "rusradio.hostingradio.ru",8015, "/rusradio128.mp3" },
  { "Авторадио",      "ic7.101.ru",              8000, "/v3_1" },
  { "Ретро FM",       "retro128.hostingradio.ru",8043, "/retro128" },
  { "Дорожное Радио", "dorognoe.hostingradio.ru",8000, "/dorognoe" },
  { "Радио Рекорд",   "radiorecord.hostingradio.ru", 8050, "/rr_aac_96" },
  { "DFM Dance",      "dfm.hostingradio.ru",     8015, "/dfm96.aacp" },
  { "Relax FM",       "ic7.101.ru",              8000, "/v2_1" },
  { "Детское Радио",  "ic7.101.ru",              8000, "/v14_1" },
  { "Маяк",           "icecast-vgtrk.cdnvideo.ru", 8000, "/mayakfm_mp3_192kbps" },
  { "Вести FM",       "icecast-vgtrk.cdnvideo.ru", 8000, "/vestifm_mp3_192kbps" },
  { "Радио Дача",     "stream01.media.rambler.ru", 8000, "/radiodacha128.mp3" }
};

void stopWebRadio() {
  if (isRadioPlaying) {
    isRadioPlaying = false;
    audio.stopSong();
    delay(30);
    i2s_zero_dma_buffer((i2s_port_t)0);
  }
}

void startWebRadio(int idx) {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED || soundMuted) return;
  currentRadioIndex = constrain(idx, 0, TOTAL_RADIO_STATIONS - 1);
  silenceI2sNow();
  audio.stopSong();
  delay(40);
  audio.setVolume(radioVolume);

  String url = "http://";
  url += radioStations[currentRadioIndex].host;
  url += ":";
  url += String(radioStations[currentRadioIndex].port);
  url += radioStations[currentRadioIndex].path;

  if (audio.connecttohost(url.c_str())) {
    isRadioPlaying = true;
  } else {
    isRadioPlaying = false;
  }
  prefs.begin("kotbaton", false);
  prefs.putInt("radIdx", currentRadioIndex);
  prefs.end();
}

void nextRadioStation() {
  startWebRadio((currentRadioIndex + 1) % TOTAL_RADIO_STATIONS);
}

void prevRadioStation() {
  startWebRadio((currentRadioIndex - 1 + TOTAL_RADIO_STATIONS) % TOTAL_RADIO_STATIONS);
}

void setRadioVolume(int vol) {
  radioVolume = constrain(vol, 0, 21);
  audio.setVolume(radioVolume);
  saveAudioSettings();
}

void handleRadioLoop() {
  if (isRadioPlaying) {
    audio.loop();
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 23.3 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 23.4А ИЗ 25: МИКРОФОН INMP441 (АВТО-ДЕТЕКТ И КОМАНДЫ)
// =========================================================================
#define I2S_MIC_PORT I2S_NUM_1
#define I2S_MIC_WS   33
#define I2S_MIC_SCK  14
#define I2S_MIC_SD   35

bool hasMicrophone = false;
bool micClapEnabled = true;
String sttApiKey = "";
int sttProvider = 0;
String lastVoiceText = "";
bool pendingVoiceRecord = false;

void initMicrophoneInmp441() {
  i2s_config_t micCfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 4,
    .dma_buf_len = 256,
    .use_apll = false,
    .tx_desc_auto_clear = false,
    .fixed_mclk = 0
  };

  i2s_pin_config_t micPins = {
    .bck_io_num = I2S_MIC_SCK,
    .ws_io_num = I2S_MIC_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = I2S_MIC_SD
  };

  if (i2s_driver_install(I2S_MIC_PORT, &micCfg, 0, NULL) != ESP_OK) {
    hasMicrophone = false;
    return;
  }
  if (i2s_set_pin(I2S_MIC_PORT, &micPins) != ESP_OK) {
    i2s_driver_uninstall(I2S_MIC_PORT);
    hasMicrophone = false;
    return;
  }

  delay(40);
  int32_t probe[64];
  size_t bytesRead = 0;
  int nonZero = 0, changing = 0;
  int32_t prev = 0;

  for (int attempt = 0; attempt < 4; attempt++) {
    i2s_read(I2S_MIC_PORT, probe, sizeof(probe), &bytesRead, 30 / portTICK_PERIOD_MS);
    int samples = bytesRead / 4;
    for (int i = 0; i < samples; i++) {
      int32_t v = probe[i] >> 14;
      if (v != 0 && v != -1) nonZero++;
      if (i > 0 && abs(v - prev) > 2) changing++;
      prev = v;
    }
  }

  if (nonZero < 15 || changing < 8) {
    i2s_driver_uninstall(I2S_MIC_PORT);
    hasMicrophone = false;
    Serial.println("[MIC] INMP441 не обнаружен — голосовой модуль отключён.");
  } else {
    hasMicrophone = true;
    Serial.println("[MIC] INMP441 обнаружен и активен!");
  }
}

void executeVoiceCommand(String cmdText) {
  cmdText.toLowerCase();
  lastVoiceText = cmdText;
  lastActivity = millis();
  isAsleep = false;
  screensaverActive = false;

  if (cmdText.indexOf("погод") >= 0 || cmdText.indexOf("температур") >= 0) {
    currentPage = 2; weatherSubPage = 0; playHappySound();
  } else if (cmdText.indexOf("прогноз") >= 0) {
    currentPage = 2; weatherSubPage = 2; playHappySound();
  } else if (cmdText.indexOf("радио") >= 0 || cmdText.indexOf("музык") >= 0) {
    if (cmdText.indexOf("выкл") >= 0 || cmdText.indexOf("стоп") >= 0 || cmdText.indexOf("пауз") >= 0) {
      stopWebRadio();
    } else if (cmdText.indexOf("след") >= 0 || cmdText.indexOf("дальш") >= 0) {
      nextRadioStation();
    } else {
      startWebRadio(currentRadioIndex);
    }
  } else if (cmdText.indexOf("анекдот") >= 0 || cmdText.indexOf("шутк") >= 0 || cmdText.indexOf("рассмеш") >= 0) {
    currentPage = 6; aiPageOpenedTime = millis(); fetchAiThought();
  } else if (cmdText.indexOf("кактус") >= 0 || cmdText.indexOf("поле") >= 0 || cmdText.indexOf("полит") >= 0) {
    currentPage = 7; waterCactus();
  } else if (cmdText.indexOf("оракул") >= 0 || cmdText.indexOf("погада") >= 0 || cmdText.indexOf("таро") >= 0) {
    currentPage = 17; castOracleReading();
  } else if (cmdText.indexOf("руна") >= 0 || cmdText.indexOf("руны") >= 0) {
    currentPage = 17; oracleMode = 1; castOracleReading();
  } else if (cmdText.indexOf("кубик") >= 0) {
    currentPage = 9; rollDiceD6();
  } else if (cmdText.indexOf("монет") >= 0) {
    currentPage = 10; flipCoin();
  } else if (cmdText.indexOf("курс") >= 0 || cmdText.indexOf("доллар") >= 0 || cmdText.indexOf("валют") >= 0) {
    currentPage = 12; fetchCurrencyRates(); playHappySound();
  } else if (cmdText.indexOf("час") >= 0 || cmdText.indexOf("врем") >= 0) {
    currentPage = 3; playHappySound();
  } else if (cmdText.indexOf("открытк") >= 0 || cmdText.indexOf("локац") >= 0) {
    currentPage = 1; biomeIndex = getNextUniqueBiome(); playHappySound();
  } else if (cmdText.indexOf("биоритм") >= 0) {
    currentPage = 16; playHappySound();
  } else if (cmdText.indexOf("ниндз") >= 0) {
    currentPage = 0; applyMood(6, random(0, 10)); playHappySound();
  } else if (cmdText.indexOf("робот") >= 0) {
    currentPage = 0; applyMood(4, random(0, 10)); playHappySound();
  } else if (cmdText.indexOf("принцесс") >= 0) {
    currentPage = 0; applyMood(5, random(0, 10)); playHappySound();
  } else if (cmdText.indexOf("аниме") >= 0) {
    currentPage = 0; applyMood(8, random(0, 10)); playHappySound();
  } else if (cmdText.indexOf("глаз") >= 0 || cmdText.indexOf("кот") >= 0) {
    currentPage = 0; applyMood(0, random(0, 10)); playHappySound();
  } else if (cmdText.indexOf("поглад") >= 0 || cmdText.indexOf("молодец") >= 0) {
    currentPage = 0; triggerSecretAnimation(2);
  } else if (cmdText.indexOf("спи") >= 0 || cmdText.indexOf("сон") >= 0) {
    isAsleep = true; leftEye.shape = EYE_SLEEP; rightEye.shape = EYE_SLEEP;
  } else {
    currentPage = 0;
    applyMood(currentPersonality, random(0, 10));
    playTapSound();
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 23.4А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 23.4Б ИЗ 25: МИКРОФОН INMP441 (ЗАПИСЬ И РАСПОЗНАВАНИЕ РЕЧИ)
// =========================================================================
void recordAndRecognizeSpeech() {
  if (!hasMicrophone) return;
  if (isOfflineMode || WiFi.status() != WL_CONNECTED || sttApiKey.isEmpty()) {
    lastVoiceText = sttApiKey.isEmpty() ? "Нет STT ключа" : "Нет Wi-Fi";
    playTapSound();
    return;
  }
  if (ESP.getMaxAllocHeap() < 36000) {
    lastVoiceText = "Мало памяти RAM";
    return;
  }

  bool wasRadio = isRadioPlaying;
  if (wasRadio) stopWebRadio();
  silenceI2sNow();

  // Экран индикации записи голоса
  display.fillScreen(C_BG);
  display.fillRoundRect(10, 26, 140, 76, 10, C_DARK_CARD);
  display.drawRoundRect(10, 26, 140, 76, 10, C_RED);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(34, 52);
  u8g2_for_adafruit_gfx.print("СЛУШАЮ ВАС...");
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(26, 74);
  u8g2_for_adafruit_gfx.print("Говорите команду");
  pushFrame();

  // Запись 2.4 секунды при 8000 Гц 8-bit PCM (всего 19200 байт RAM)
  const int totalSamples = 19200;
  uint8_t* pcmBuf = (uint8_t*)malloc(totalSamples);
  if (!pcmBuf) {
    lastVoiceText = "Ошибка буфера";
    return;
  }

  int32_t rawBuf[128];
  size_t bytesRead = 0;
  int idx = 0;
  unsigned long recStart = millis();

  while (idx < totalSamples && (millis() - recStart < 2800UL)) {
    i2s_read(I2S_MIC_PORT, rawBuf, sizeof(rawBuf), &bytesRead, 25 / portTICK_PERIOD_MS);
    int n = bytesRead / 4;
    for (int i = 0; i < n && idx < totalSamples; i += 2) {
      int32_t s = (rawBuf[i] >> 15);
      s = constrain(s, -128, 127);
      pcmBuf[idx++] = (uint8_t)(s + 128);
    }
  }

  display.fillRoundRect(12, 58, 136, 36, 6, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(36, 76);
  u8g2_for_adafruit_gfx.print("Распознаю...");
  pushFrame();

  // 44-байтный WAV-заголовок (8000 Гц, 8-bit, моно)
  uint8_t wavHdr[44] = {
    'R','I','F','F', 0,0,0,0, 'W','A','V','E', 'f','m','t',' ',
    16,0,0,0, 1,0, 1,0, 0x40,0x1F,0,0, 0x40,0x1F,0,0, 1,0, 8,0,
    'd','a','t','a', 0,0,0,0
  };
  uint32_t dataSize = idx;
  uint32_t fileSize = dataSize + 36;
  memcpy(wavHdr + 4, &fileSize, 4);
  memcpy(wavHdr + 40, &dataSize, 4);

  String dot = ".";
  String host = (sttProvider == 1) ? ("api" + dot + "openai" + dot + "com") : ("api" + dot + "groq" + dot + "com");
  String path = (sttProvider == 1) ? "/v1/audio/transcriptions" : "/openai/v1/audio/transcriptions";
  String model = (sttProvider == 1) ? "whisper-1" : "whisper-large-v3-turbo";

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(15);
  if (client.connect(host.c_str(), 443)) {
    String bound = "----KotBatonBoundary7MA4YWxk";
    String head = "--" + bound + "\r\nContent-Disposition: form-data; name=\"model\"\r\n\r\n" + model + "\r\n" +
                  "--" + bound + "\r\nContent-Disposition: form-data; name=\"language\"\r\n\r\nru\r\n" +
                  "--" + bound + "\r\nContent-Disposition: form-data; name=\"file\"; filename=\"cmd.wav\"\r\nContent-Type: audio/wav\r\n\r\n";
    String tail = "\r\n--" + bound + "--\r\n";
    uint32_t totalLen = head.length() + 44 + dataSize + tail.length();

    client.print("POST " + path + " HTTP/1.1\r\nHost: " + host + "\r\nAuthorization: Bearer " + sttApiKey +
                 "\r\nContent-Type: multipart/form-data; boundary=" + bound +
                 "\r\nContent-Length: " + String(totalLen) + "\r\nConnection: close\r\n\r\n");
    client.print(head);
    client.write(wavHdr, 44);
    for (uint32_t off = 0; off < dataSize; off += 1024) {
      uint32_t chunk = min((uint32_t)1024, dataSize - off);
      client.write(pcmBuf + off, chunk);
    }
    client.print(tail);

    unsigned long wt = millis();
    while (client.connected() && !client.available() && millis() - wt < 10000UL) delay(10);
    String resp = "";
    while (client.available()) resp += client.readString();
    client.stop();

    int jsonPos = resp.indexOf('{');
    if (jsonPos >= 0) {
      JSONVar obj = JSON.parse(resp.substring(jsonPos));
      if (JSON.typeof(obj["text"]) == "string") {
        String recognized = (const char*)obj["text"];
        recognized.trim();
        free(pcmBuf);
        if (recognized.length() > 1) {
          executeVoiceCommand(recognized);
          return;
        }
      }
    }
  }

  free(pcmBuf);
  lastVoiceText = "Не расслышал";
  playTapSound();
}
// =========================================================================
// КОНЕЦ БЛОКА 23.4Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 23.4В ИЗ 25: МИКРОФОН INMP441 (ОФЛАЙН-ДЕТЕКТОР ХЛОПКОВ)
// =========================================================================
void handleMicrophoneLoop() {
  if (!hasMicrophone || !micClapEnabled || isRadioPlaying || isSilentNightTime()) return;
  if (sqNoteEndTime != 0) return;

  static unsigned long lastSampleMs = 0;
  unsigned long now = millis();
  if (now - lastSampleMs < 20UL) return;
  lastSampleMs = now;

  int32_t buf[32];
  size_t bytesRead = 0;
  i2s_read(I2S_MIC_PORT, buf, sizeof(buf), &bytesRead, 0);
  int n = bytesRead / 4;
  if (n <= 0) return;

  int32_t peak = 0;
  for (int i = 0; i < n; i++) {
    int32_t v = abs(buf[i] >> 14);
    if (v > peak) peak = v;
  }

  static int clapCount = 0;
  static unsigned long lastClapTime = 0;

  if (peak > 4200 && (now - lastClapTime > 160UL)) {
    clapCount++;
    lastClapTime = now;
  }

  if (clapCount > 0 && (now - lastClapTime > 480UL)) {
    int claps = clapCount;
    clapCount = 0;
    lastActivity = now;

    if (screensaverActive) {
      screensaverActive = false;
      playTapSound();
      return;
    }
    if (isAsleep) {
      isAsleep = false;
      applyMood(currentPersonality, currentSubMood);
      playHappySound();
      return;
    }

    if (claps == 1) {
      if (currentPage == 0) {
        applyMood(currentPersonality, random(0, 10));
        playHappySound();
      }
    } else if (claps >= 2) {
      currentPage = (currentPage + 1) % TOTAL_PAGES;
      lastAutoScreenSwitch = now;
      playTapSound();
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 23.4В ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 24.1А ИЗ 25: ВЕБ-ПУЛЬТ (1/4 — ШАПКА, CSS И ВКЛАДКИ)
// =========================================================================
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="ru"><head><meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Кот-Батон v8.1</title>
<style>
:root{--bg:#0b1523;--card:#132238;--acc:#0ea5e9;--txt:#f1f5f9;--mut:#94a3b8;--ok:#10b981;--warn:#f59e0b;}
*{box-sizing:border-box;margin:0;padding:0;font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;}
body{background:var(--bg);color:var(--txt);padding:10px;max-width:480px;margin:0 auto;padding-bottom:36px;}
.hdr{display:flex;justify-content:space-between;align-items:center;background:var(--card);padding:11px 14px;border-radius:14px;margin-bottom:10px;border:1px solid #1e3a5f;}
.hdr h1{font-size:17px;color:#38bdf8;display:flex;align-items:center;gap:8px;}
.badge{font-size:11px;background:#0f172a;padding:4px 9px;border-radius:8px;color:var(--ok);border:1px solid #1e3a5f;font-weight:600;}
.tabs{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;margin-bottom:12px;}
.tab{background:var(--card);border:1px solid #1e3a5f;color:var(--mut);padding:10px 4px;border-radius:11px;font-size:12px;font-weight:600;cursor:pointer;display:flex;flex-direction:column;align-items:center;gap:4px;transition:0.15s;}
.tab.act{background:var(--acc);color:#fff;border-color:#38bdf8;box-shadow:0 2px 10px rgba(14,165,233,0.35);}
.sec{display:none;}.sec.act{display:block;}
.card{background:var(--card);border-radius:13px;padding:12px;margin-bottom:10px;border:1px solid #1e3a5f;}
.card h3{font-size:12px;color:#7dd3fc;margin-bottom:9px;text-transform:uppercase;letter-spacing:0.5px;display:flex;align-items:center;gap:6px;}
.grid2{display:grid;grid-template-columns:1fr 1fr;gap:7px;}
.grid3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:6px;}
.grid5{display:grid;grid-template-columns:repeat(5,1fr);gap:5px;}
button{background:#1b3354;color:#fff;border:1px solid #264673;padding:10px 8px;border-radius:10px;font-size:13px;font-weight:600;cursor:pointer;display:flex;align-items:center;justify-content:center;gap:6px;transition:0.12s;}
button:active{transform:scale(0.96);background:var(--acc);}
button.ok{background:#059669;border-color:#10b981;}
button.warn{background:#d97706;border-color:#f59e0b;}
button.purp{background:#7c3aed;border-color:#8b5cf6;}
button.left{justify-content:flex-start;padding-left:10px;text-align:left;}
input,select{width:100%;padding:9px 10px;border-radius:9px;border:1px solid #2b4c7e;background:#0f172a;color:#fff;font-size:14px;margin-bottom:8px;}
label{display:block;font-size:12px;color:var(--mut);margin-bottom:4px;}
.row{display:flex;gap:6px;align-items:center;margin-bottom:8px;}
.row input,.row select{margin-bottom:0;}
.pal{display:flex;gap:7px;flex-wrap:wrap;align-items:center;}
.dot{width:28px;height:28px;border-radius:50%;border:2px solid #fff;cursor:pointer;box-shadow:0 1px 4px rgba(0,0,0,0.4);}
.ic{width:16px;height:16px;stroke:currentColor;fill:none;stroke-width:2;stroke-linecap:round;stroke-linejoin:round;flex-shrink:0;}
.ic-lg{width:18px;height:18px;}
.toast{position:fixed;bottom:16px;left:50%;transform:translateX(-50%);background:#0284c7;color:#fff;padding:8px 18px;border-radius:20px;font-size:13px;font-weight:600;display:none;z-index:99;box-shadow:0 4px 12px rgba(0,0,0,0.5);}
</style></head><body>

<div class="hdr">
  <h1>
    <svg class="ic ic-lg" viewBox="0 0 24 24"><path d="M12 5c.67 0 1.35.09 2 .26 1.78-2 5.03-2.84 6.42-2.26 1.4.58-.42 7-.42 7 .57 1.07 1 2.24 1 3.44C21 17.9 16.97 21 12 21s-9-3-9-7.56c0-1.25.5-2.4 1-3.44 0 0-1.89-6.42-.5-7 1.39-.58 4.72.23 6.5 2.23A9.04 9.04 0 0 1 12 5Z"/><path d="M8 14v.5"/><path d="M16 14v.5"/><path d="M11.25 16.25h1.5L12 17l-.75-.75Z"/></svg>
    Кот-Батон v8.1
  </h1>
  <span class="badge" id="stBadge">Онлайн</span>
</div>

<div class="tabs">
  <div class="tab act" onclick="openTab(0,this)">
    <svg class="ic ic-lg" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><path d="M8 14s1.5 2 4 2 4-2 4-2"/><line x1="9" y1="9" x2="9.01" y2="9"/><line x1="15" y1="9" x2="15.01" y2="9"/></svg>
    Питомец
  </div>
  <div class="tab" onclick="openTab(1,this)">
    <svg class="ic ic-lg" viewBox="0 0 24 24"><rect x="2" y="3" width="20" height="14" rx="2"/><line x1="8" y1="21" x2="16" y2="21"/><line x1="12" y1="17" x2="12" y2="21"/></svg>
    Экраны и Игры
  </div>
  <div class="tab" onclick="openTab(2,this)">
    <svg class="ic ic-lg" viewBox="0 0 24 24"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 0 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 0 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 0 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 0 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 0 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 0 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 0 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 0 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1Z"/></svg>
    Настройки
  </div>
</div>
// =========================================================================
// КОНЕЦ БЛОКА 24.1А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 24.1Б ИЗ 25: ВЕБ-ПУЛЬТ (2/4 — ПИТОМЕЦ, ЭКРАНЫ, ИГРЫ, РАДИО)
// =========================================================================
<!-- ВКЛАДКА 0: ПИТОМЕЦ -->
<div class="sec act" id="tab0">
  <div class="card">
    <h3><svg class="ic" viewBox="0 0 24 24"><path d="M17 21v-2a4 4 0 0 0-4-4H5a4 4 0 0 0-4 4v2"/><circle cx="9" cy="7" r="4"/><path d="M23 21v-2a4 4 0 0 0-3-3.87"/><path d="M16 3.13a4 4 0 0 1 0 7.75"/></svg> 10 Характеров</h3>
    <div class="grid2" id="persList"></div>
  </div>
  <div class="card">
    <h3><svg class="ic" viewBox="0 0 24 24"><path d="M12 2l3.09 6.26L22 9.27l-5 4.87 1.18 6.88L12 17.77l-6.18 3.25L7 14.14 2 9.27l6.91-1.01L12 2z"/></svg> 10 Эмоций характера</h3>
    <div class="grid5" id="moodList"></div>
    <div class="grid2" style="margin-top:8px;">
      <button class="ok" onclick="cmd('autoMood')"><svg class="ic" viewBox="0 0 24 24"><polyline points="23 4 23 10 17 10"/><path d="M20.49 15a9 9 0 1 1-2.12-9.36L23 10"/></svg> Авто-эмоции</button>
      <button class="purp" onclick="cmd('pet')"><svg class="ic" viewBox="0 0 24 24"><path d="M20.84 4.61a5.5 5.5 0 0 0-7.78 0L12 5.67l-1.06-1.06a5.5 5.5 0 0 0-7.78 7.78l1.06 1.06L12 21.23l7.78-7.78 1.06-1.06a5.5 5.5 0 0 0 0-7.78z"/></svg> Погладить</button>
    </div>
  </div>
  <div class="card">
    <h3><svg class="ic" viewBox="0 0 24 24"><circle cx="13.5" cy="6.5" r=".5"/><circle cx="17.5" cy="10.5" r=".5"/><circle cx="8.5" cy="7.5" r=".5"/><circle cx="6.5" cy="12.5" r=".5"/><path d="M12 2C6.5 2 2 6.5 2 12s4.5 10 10 10c.926 0 1.648-.746 1.648-1.688 0-.437-.18-.835-.437-1.125-.29-.289-.438-.652-.438-1.125a1.64 1.64 0 0 1 1.668-1.668h1.996c3.051 0 5.555-2.503 5.555-5.554C21.965 6.012 17.461 2 12 2z"/></svg> Цвет глаз</h3>
    <div class="pal">
      <button style="padding:5px 11px;font-size:12px;" onclick="cmd('themeAuto')"><svg class="ic" viewBox="0 0 24 24"><path d="M12 2v4M12 18v4M4.93 4.93l2.83 2.83M16.24 16.24l2.83 2.83M2 12h4M18 12h4"/></svg> Авто</button>
      <div class="dot" style="background:#00ffff" onclick="setCol(0)"></div>
      <div class="dot" style="background:#ffd700" onclick="setCol(1)"></div>
      <div class="dot" style="background:#ff00ff" onclick="setCol(2)"></div>
      <div class="dot" style="background:#00ff00" onclick="setCol(3)"></div>
      <div class="dot" style="background:#ffffff" onclick="setCol(4)"></div>
      <div class="dot" style="background:#ff3333" onclick="setCol(5)"></div>
      <div class="dot" style="background:#ff8800" onclick="setCol(6)"></div>
      <div class="dot" style="background:#3399ff" onclick="setCol(7)"></div>
      <div class="dot" style="background:#9933ff" onclick="setCol(8)"></div>
    </div>
  </div>
</div>

<!-- ВКЛАДКА 1: ЭКРАНЫ, ИГРЫ И РАДИО -->
<div class="sec" id="tab1">
  <div class="card">
    <h3><svg class="ic" viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="7"/><rect x="14" y="3" width="7" height="7"/><rect x="14" y="14" width="7" height="7"/><rect x="3" y="14" width="7" height="7"/></svg> Все 19 экранов</h3>
    <div class="grid2" id="pageList"></div>
  </div>
  <div class="card">
    <h3><svg class="ic" viewBox="0 0 24 24"><rect x="3" y="3" width="18" height="18" rx="2"/><circle cx="8.5" cy="8.5" r="1.5"/><polyline points="21 15 16 10 5 21"/></svg> Живая открытка (Экран 2)</h3>
    <div class="grid2">
      <button onclick="cmd('nextBiome')"><svg class="ic" viewBox="0 0 24 24"><polygon points="1 6 1 22 8 18 16 22 23 18 23 2 16 6 8 2 1 6"/></svg> Локация</button>
      <button onclick="cmd('pcPhase')"><svg class="ic" viewBox="0 0 24 24"><path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"/></svg> День/Ночь</button>
      <button onclick="cmd('pcSeason')"><svg class="ic" viewBox="0 0 24 24"><path d="M12 2v20M2 12h20M4.93 4.93l14.14 14.14M19.07 4.93L4.93 19.07"/></svg> Сезон</button>
      <button onclick="cmd('pcWeather')"><svg class="ic" viewBox="0 0 24 24"><path d="M18 10h-1.26A8 8 0 1 0 9 20h9a5 5 0 0 0 0-10z"/></svg> Осадки</button>
    </div>
  </div>
  <div class="card">
    <h3><svg class="ic" viewBox="0 0 24 24"><line x1="6" y1="12" x2="10" y2="12"/><line x1="8" y1="10" x2="8" y2="14"/><line x1="15" y1="13" x2="15.01" y2="13"/><line x1="18" y1="11" x2="18.01" y2="11"/><rect x="2" y="6" width="20" height="12" rx="2"/></svg> Игры, Оракул и Кактус</h3>
    <div class="grid2">
      <button onclick="cmd('rps')"><svg class="ic" viewBox="0 0 24 24"><circle cx="6" cy="6" r="3"/><circle cx="6" cy="18" r="3"/><line x1="20" y1="4" x2="8.12" y2="15.88"/><line x1="14.47" y1="14.48" x2="20" y2="20"/></svg> К-Н-Б</button>
      <button onclick="cmd('d6')"><svg class="ic" viewBox="0 0 24 24"><rect x="3" y="3" width="18" height="18" rx="3"/><circle cx="8.5" cy="8.5" r="1"/><circle cx="15.5" cy="15.5" r="1"/><circle cx="12" cy="12" r="1"/></svg> Кубик D6</button>
      <button onclick="cmd('coin')"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M12 7v10"/></svg> Монетка</button>
      <button onclick="cmd('d20')"><svg class="ic" viewBox="0 0 24 24"><polygon points="12 2 21 7 21 17 12 22 3 17 3 7 12 2"/></svg> Гранник D20</button>
      <button class="purp" onclick="cmd('oracle')"><svg class="ic" viewBox="0 0 24 24"><polygon points="12 2 15.09 8.26 22 9.27 17 14.14 18.18 21.02 12 17.77 5.82 21.02 7 14.14 2 9.27 8.91 8.26 12 2"/></svg> Оракул</button>
      <button class="purp" onclick="cmd('oracleMode')"><svg class="ic" viewBox="0 0 24 24"><polyline points="17 1 21 5 17 9"/><path d="M3 11V9a4 4 0 0 1 4-4h14"/><polyline points="7 23 3 19 7 15"/><path d="M21 13v2a4 4 0 0 1-4 4H3"/></svg> Вид гадания</button>
      <button class="ok" onclick="cmd('joke')"><svg class="ic" viewBox="0 0 24 24"><path d="M21 15a2 2 0 0 1-2 2H7l-4 4V5a2 2 0 0 1 2-2h14a2 2 0 0 1 2 2z"/></svg> Анекдот</button>
      <button class="warn" onclick="cmd('saver')"><svg class="ic" viewBox="0 0 24 24"><rect x="2" y="3" width="20" height="14" rx="2"/><polygon points="10 8 15 10 10 12 10 8"/></svg> Скринсейвер</button>
    </div>
    <div class="grid3" style="margin-top:7px;">
      <button class="ok" onclick="cmd('cWater')"><svg class="ic" viewBox="0 0 24 24"><path d="M12 2.69l5.66 5.66a8 8 0 1 1-11.31 0z"/></svg> Полить</button>
      <button class="warn" onclick="cmd('cLight')"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="5"/><line x1="12" y1="1" x2="12" y2="3"/><line x1="12" y1="21" x2="12" y2="23"/></svg> Лампа</button>
      <button class="purp" onclick="cmd('cCare')"><svg class="ic" viewBox="0 0 24 24"><path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z"/></svg> Уход</button>
    </div>
  </div>
  <div class="card">
    <h3><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="2"/><path d="M16.24 7.76a6 6 0 0 1 0 8.49m-8.48-.01a6 6 0 0 1 0-8.49m11.31-2.82a10 10 0 0 1 0 14.14m-14.14 0a10 10 0 0 1 0-14.14"/></svg> Интернет-радио</h3>
    <div id="radStatus" style="font-size:13px;color:#38bdf8;margin-bottom:8px;font-weight:600;">Остановлено</div>
    <div class="grid3" style="margin-bottom:8px;">
      <button onclick="cmd('radPrev')"><svg class="ic" viewBox="0 0 24 24"><polygon points="19 20 9 12 19 4 19 20"/><line x1="5" y1="19" x2="5" y2="5"/></svg> Пред.</button>
      <button class="ok" onclick="cmd('radToggle')"><svg class="ic" viewBox="0 0 24 24"><polygon points="5 3 19 12 5 21 5 3"/></svg> Пуск</button>
      <button onclick="cmd('radNext')">След. <svg class="ic" viewBox="0 0 24 24"><polygon points="5 4 15 12 5 20 5 4"/><line x1="19" y1="5" x2="19" y2="19"/></svg></button>
    </div>
    <label>Громкость (0..21):</label>
    <input type="range" min="0" max="21" value="14" id="volRange" onchange="setVol(this.value)">
    <select id="stSelect" onchange="setStation(this.value)"></select>
  </div>
</div>
// =========================================================================
// КОНЕЦ БЛОКА 24.1Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 24.1В ИЗ 25: ВЕБ-ПУЛЬТ (3/4 — ВКЛАДКА НАСТРОЙКИ С ИКОНКАМИ)
// =========================================================================
<!-- ВКЛАДКА 2: НАСТРОЙКИ -->
<div class="sec" id="tab2">
  <div class="card">
    <h3><svg class="ic" viewBox="0 0 24 24"><path d="M12 1a3 3 0 0 0-3 3v8a3 3 0 0 0 6 0V4a3 3 0 0 0-3-3z"/><path d="M19 10v2a7 7 0 0 1-14 0v-2"/><line x1="12" y1="19" x2="12" y2="23"/><line x1="8" y1="23" x2="16" y2="23"/></svg> Голос и Микрофон INMP441</h3>
    <div id="micStatus" style="font-size:12px;color:#94a3b8;margin-bottom:8px;">Статус: проверка...</div>
    <div class="grid2" style="margin-bottom:8px;">
      <button class="purp" onclick="cmd('voice')"><svg class="ic" viewBox="0 0 24 24"><path d="M12 1a3 3 0 0 0-3 3v8a3 3 0 0 0 6 0V4a3 3 0 0 0-3-3z"/><path d="M19 10v2a7 7 0 0 1-14 0v-2"/></svg> Сказать команду</button>
      <button onclick="cmd('micClap')"><svg class="ic" viewBox="0 0 24 24"><polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"/><path d="M15.54 8.46a5 5 0 0 1 0 7.07"/></svg> Хлопки Вкл/Выкл</button>
    </div>
    <label>Сервис распознавания речи (STT):</label>
    <select id="selStt">
      <option value="0">Groq Whisper Turbo (бесплатный)</option>
      <option value="1">OpenAI Whisper-1</option>
    </select>
    <input type="password" id="inpSttKey" placeholder="API-ключ для голоса (gsk_... / sk-...)">
    <button class="ok" style="width:100%" onclick="saveStt()"><svg class="ic" viewBox="0 0 24 24"><polyline points="20 6 9 17 4 12"/></svg> Сохранить настройки голоса</button>
  </div>
  <div class="card">
    <h3><svg class="ic" viewBox="0 0 24 24"><path d="M22 12h-4l-3 9L9 3l-3 9H2"/></svg> Биоритмы (Дата рождения)</h3>
    <div class="row">
      <input type="date" id="bDate" style="flex:1">
      <button class="ok" onclick="saveBirth()"><svg class="ic" viewBox="0 0 24 24"><polyline points="20 6 9 17 4 12"/></svg> Сохранить</button>
    </div>
  </div>
  <div class="card">
    <h3><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><line x1="2" y1="12" x2="22" y2="12"/><path d="M12 2a15.3 15.3 0 0 1 4 10 15.3 15.3 0 0 1-4 10 15.3 15.3 0 0 1-4-10 15.3 15.3 0 0 1 4-10z"/></svg> Город и Часовой пояс</h3>
    <label>Город (для погоды и солнца):</label>
    <input type="text" id="inpCity" placeholder="Магнитогорск">
    <label>Часовой пояс:</label>
    <select id="selTz">
      <option value="EET-2EEST,M3.5.0/3,M10.5.0/4">Калининград (UTC+2)</option>
      <option value="MSK-3">Москва / СПб (UTC+3)</option>
      <option value="SAMT-4">Самара / Ижевск (UTC+4)</option>
      <option value="YEKT-5">Екатеринбург / Челябинск (UTC+5)</option>
      <option value="OMST-6">Омск (UTC+6)</option>
      <option value="KRAT-7">Красноярск / Новосибирск (UTC+7)</option>
      <option value="IRKT-8">Иркутск (UTC+8)</option>
      <option value="YAKT-9">Якутск (UTC+9)</option>
      <option value="VLAT-10">Владивосток (UTC+10)</option>
      <option value="MAGT-11">Магадан (UTC+11)</option>
      <option value="PETT-12">Камчатка (UTC+12)</option>
    </select>
    <button class="ok" style="width:100%" onclick="saveGeo()"><svg class="ic" viewBox="0 0 24 24"><path d="M21 10c0 7-9 13-9 13s-9-6-9-13a9 9 0 0 1 18 0z"/><circle cx="12" cy="10" r="3"/></svg> Применить город и пояс</button>
  </div>
  <div class="card">
    <h3><svg class="ic" viewBox="0 0 24 24"><rect x="2" y="3" width="20" height="14" rx="2"/><line x1="8" y1="21" x2="16" y2="21"/><line x1="12" y1="17" x2="12" y2="21"/></svg> Экран и Звук</h3>
    <div class="grid2">
      <button onclick="cmd('bright')"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="5"/><line x1="12" y1="1" x2="12" y2="3"/><line x1="12" y1="21" x2="12" y2="23"/></svg> Яркость</button>
      <button onclick="cmd('mute')"><svg class="ic" viewBox="0 0 24 24"><polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"/><path d="M19.07 4.93a10 10 0 0 1 0 14.14"/></svg> Звук</button>
      <button onclick="cmd('autoScr')"><svg class="ic" viewBox="0 0 24 24"><polygon points="5 3 19 12 5 21 5 3"/></svg> Слайдшоу</button>
      <button class="warn" onclick="cmd('sleep')"><svg class="ic" viewBox="0 0 24 24"><path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"/></svg> Сон / Старт</button>
    </div>
  </div>
  <div class="card">
    <h3><svg class="ic" viewBox="0 0 24 24"><path d="M12 2a2 2 0 0 1 2 2c0 .74-.4 1.39-1 1.73V7h1a7 7 0 0 1 7 7h1a1 1 0 0 1 1 1v3a1 1 0 0 1-1 1h-1v1a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-1H2a1 1 0 0 1-1-1v-3a1 1 0 0 1 1-1h1a7 7 0 0 1 7-7h1V5.73c-.6-.34-1-.99-1-1.73a2 2 0 0 1 2-2z"/></svg> Нейросеть ИИ (анекдоты)</h3>
    <select id="selProv">
      <option value="0">Zhipu GLM-4.5-Flash</option>
      <option value="1">DeepSeek Chat</option>
      <option value="2">Qwen Turbo</option>
      <option value="3">Сбер GigaChat</option>
    </select>
    <input type="password" id="inpKey" placeholder="Введите API-ключ...">
    <button class="ok" style="width:100%" onclick="saveAi()"><svg class="ic" viewBox="0 0 24 24"><rect x="3" y="11" width="18" height="11" rx="2"/><path d="M7 11V7a5 5 0 0 1 10 0v4"/></svg> Сохранить ключ ИИ</button>
  </div>
</div>

<div class="toast" id="toast">Готово!</div>
// =========================================================================
// КОНЕЦ БЛОКА 24.1В ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 24.1Г ИЗ 25: ВЕБ-ПУЛЬТ (4/4 — JAVASCRIPT С ИКОНКАМИ)
// =========================================================================
<script>
const chars=[
  ["Кот-Батон","M12 5c.67 0 1.35.09 2 .26 1.78-2 5.03-2.84 6.42-2.26 1.4.58-.42 7-.42 7 .57 1.07 1 2.24 1 3.44C21 17.9 16.97 21 12 21s-9-3-9-7.56c0-1.25.5-2.4 1-3.44 0 0-1.89-6.42-.5-7 1.39-.58 4.72.23 6.5 2.23A9.04 9.04 0 0 1 12 5Z"],
  ["Учёный","M2 3h6a4 4 0 0 1 4 4v14a3 3 0 0 0-3-3H2zM22 3h-6a4 4 0 0 0-4 4v14a3 3 0 0 1 3-3h7z"],
  ["Хулиган","M13 2L3 14h9l-1 8 10-12h-9l1-8z"],
  ["Мечтатель","M17.5 19H9a7 7 0 1 1 6.71-9h1.79a4.5 4.5 0 1 1 0 9Z"],
  ["Робот","M12 2v4M4 8h16v12H4zM9 13v2M15 13v2"],
  ["Принцесса","M2 4l3 12h14l3-12-6 7-4-7-4 7-6-7zm3 16h14"],
  ["Ниндзя-Кот","M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z"],
  ["Мультяшка","M12 2l3.09 6.26L22 9.27l-5 4.87 1.18 6.88L12 17.77l-6.18 3.25L7 14.14 2 9.27l6.91-1.01L12 2z"],
  ["Аниме","M20.84 4.61a5.5 5.5 0 0 0-7.78 0L12 5.67l-1.06-1.06a5.5 5.5 0 0 0-7.78 7.78l1.06 1.06L12 21.23l7.78-7.78 1.06-1.06a5.5 5.5 0 0 0 0-7.78z"],
  ["Космик","M12 2a10 10 0 1 0 10 10A10 10 0 0 0 12 2zm0 6a4 4 0 1 1-4 4 4 4 0 0 1 4-4z"]
];
const pages=[
  ["1. Глаза","M1 12s4-8 11-8 11 8 11 8-4 8-11 8-11-8-11-8z"],
  ["2. Открытка","M3 3h18v18H3zM8.5 8.5h.01M21 15l-5-5L5 21"],
  ["3. Погода","M18 10h-1.26A8 8 0 1 0 9 20h9a5 5 0 0 0 0-10z"],
  ["4. Часы","M12 2a10 10 0 1 0 10 10A10 10 0 0 0 12 2zm0 5v5l3 3"],
  ["5. Календарь","M3 4h18v18H3zM16 2v4M8 2v4M3 10h18"],
  ["6. Луна","M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"],
  ["7. Анекдоты","M21 15a2 2 0 0 1-2 2H7l-4 4V5a2 2 0 0 1 2-2h14a2 2 0 0 1 2 2z"],
  ["8. Кактус","M12 2v20M7 7v6a5 5 0 0 0 5 5M17 9v4a5 5 0 0 1-5 5"],
  ["9. К-Н-Б","M6 12h4M8 10v4M2 6h20v12H2z"],
  ["10. Кубик D6","M3 3h18v18H3zM8 8h.01M16 16h.01M12 12h.01"],
  ["11. Монетка","M12 2a10 10 0 1 0 10 10A10 10 0 0 0 12 2zm0 5v10"],
  ["12. D12/D20","M12 2l9 5v10l-9 5-9-5V7l9-5z"],
  ["13. Курсы ЦБ","M12 1v22M17 5H9.5a3.5 3.5 0 0 0 0 7h5a3.5 3.5 0 0 1 0 7H6"],
  ["14. Какой день","M12 2l3 7h7l-5.5 4 2 7L12 16l-6.5 4 2-7L2 9h7z"],
  ["15. Солнце","M12 7a5 5 0 1 0 5 5 5 5 0 0 0-5-5zm0-6v2m0 18v2M1 12h2m18 0h2"],
  ["16. Система","M4 4h16v16H4zM9 9h6v6H9z"],
  ["17. Биоритмы","M22 12h-4l-3 9L9 3l-3 9H2"],
  ["18. Оракул","M12 2l2.4 7.2h7.6l-6 4.8 2.4 7.2-6-4.8-6 4.8 2.4-7.2-6-4.8h7.6z"],
  ["19. Веб-пульт","M5 12.55a11 11 0 0 1 14.08 0M8.53 16.11a6 6 0 0 1 6.95 0M12 20h.01"]
];
const stations=["Европа Плюс","Русское Радио","Авторадио","Ретро FM","Дорожное Радио","Радио Рекорд","DFM Dance","Relax FM","Детское Радио","Маяк","Вести FM","Радио Дача"];

function svgI(d){return '<svg class="ic" viewBox="0 0 24 24"><path d="'+d+'"/></svg>';}
function toast(m){let t=document.getElementById('toast');t.innerText=m;t.style.display='block';setTimeout(()=>t.style.display='none',1600);}
function openTab(i,el){document.querySelectorAll('.tab').forEach(x=>x.classList.remove('act'));document.querySelectorAll('.sec').forEach(x=>x.classList.remove('act'));el.classList.add('act');document.getElementById('tab'+i).classList.add('act');}
function api(u){fetch(u).then(r=>r.text()).then(t=>{if(t)toast(t);loadState();}).catch(()=>{});}
function cmd(c){api('/cmd?c='+c);}
function setCol(i){api('/cmd?c=col&v='+i);}
function setVol(v){api('/cmd?c=vol&v='+v);}
function setStation(v){api('/cmd?c=radSt&v='+v);}
function saveBirth(){let d=document.getElementById('bDate').value;if(!d)return;api('/cmd?c=birth&v='+d);}
function saveGeo(){let c=encodeURIComponent(document.getElementById('inpCity').value);let z=encodeURIComponent(document.getElementById('selTz').value);api('/geo?city='+c+'&tz='+z);}
function saveAi(){let p=document.getElementById('selProv').value;let k=encodeURIComponent(document.getElementById('inpKey').value);api('/ai?p='+p+'&k='+k);}
function saveStt(){let p=document.getElementById('selStt').value;let k=encodeURIComponent(document.getElementById('inpSttKey').value);api('/stt?p='+p+'&k='+k);}

let pl=document.getElementById('persList');
chars.forEach((n,i)=>{let b=document.createElement('button');b.className='left';b.innerHTML=svgI(n[1])+'<span>'+n[0]+'</span>';b.onclick=()=>api('/cmd?c=pers&v='+i);pl.appendChild(b);});
let ml=document.getElementById('moodList');
for(let i=0;i<10;i++){let b=document.createElement('button');b.innerText='#'+(i+1);b.onclick=()=>api('/cmd?c=mood&v='+i);ml.appendChild(b);}
let pgl=document.getElementById('pageList');
pages.forEach((n,i)=>{let b=document.createElement('button');b.className='left';b.style.fontSize='12px';b.innerHTML=svgI(n[1])+'<span>'+n[0]+'</span>';b.onclick=()=>api('/cmd?c=page&v='+i);pgl.appendChild(b);});
let ssl=document.getElementById('stSelect');
stations.forEach((n,i)=>{let o=document.createElement('option');o.value=i;o.innerText=(i+1)+'. '+n;ssl.appendChild(o);});

function loadState(){
  fetch('/state').then(r=>r.json()).then(d=>{
    document.getElementById('stBadge').innerText=d.offline?'Офлайн':'Wi-Fi OK';
    document.getElementById('radStatus').innerText=d.radPlay?('Играет: '+d.radName):('Пауза: '+d.radName);
    document.getElementById('volRange').value=d.radVol;
    document.getElementById('stSelect').value=d.radIdx;
    if(document.activeElement.id!=='inpCity')document.getElementById('inpCity').value=d.city;
    document.getElementById('selTz').value=d.tz;
    document.getElementById('selProv').value=d.aiProv;
    document.getElementById('selStt').value=d.sttProv||0;
    let ms=document.getElementById('micStatus');
    if(d.hasMic){
      ms.style.color='#10b981';
      ms.innerText='INMP441 подключён • Хлопки: '+(d.micClap?'ВКЛ':'ВЫКЛ')+(d.lastVoice?(' • «'+d.lastVoice+'»'):'');
    }else{
      ms.style.color='#f59e0b';
      ms.innerText='INMP441 не обнаружен (авто-режим без микрофона)';
    }
    if(d.bdate && document.activeElement.id!=='bDate')document.getElementById('bDate').value=d.bdate;
  }).catch(()=>{});
}
loadState();setInterval(loadState,4000);
</script></body></html>
)rawliteral";
// =========================================================================
// КОНЕЦ БЛОКА 24.1Г ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 24.2 ИЗ 25: ОБРАБОТЧИКИ КОМАНД ВЕБ-СЕРВЕРА
// =========================================================================
bool pendingAiJokeRequest = false;
bool pendingWeatherUpdate = false;

void handleRoot() {
  server.sendHeader("Connection", "close");
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleState() {
  JSONVar st;
  st["offline"]   = isOfflineMode;
  st["page"]      = currentPage;
  st["pers"]      = currentPersonality;
  st["mood"]      = currentSubMood;
  st["radPlay"]   = isRadioPlaying;
  st["radVol"]    = radioVolume;
  st["radIdx"]    = currentRadioIndex;
  st["radName"]   = radioStations[currentRadioIndex].name;
  st["city"]      = cityName;
  st["tz"]        = tzString;
  st["aiProv"]    = aiProvider;
  st["hasMic"]    = hasMicrophone;
  st["micClap"]   = micClapEnabled;
  st["sttProv"]   = sttProvider;
  st["lastVoice"] = lastVoiceText;

  char bBuf[16] = "";
  if (birthYear >= 1900 && birthMonth >= 1 && birthDay >= 1) {
    snprintf(bBuf, sizeof(bBuf), "%04d-%02d-%02d", birthYear, birthMonth, birthDay);
  }
  st["bdate"] = String(bBuf);

  server.sendHeader("Connection", "close");
  server.send(200, "application/json", JSON.stringify(st));
}

void handleCmd() {
  String c = server.arg("c");
  String v = server.arg("v");
  lastActivity = millis();
  if (isAsleep && c != "sleep") {
    isAsleep = false;
    applyMood(currentPersonality, currentSubMood);
  }

  String reply = "Готово";

  if (c == "pers") {
    int p = constrain(v.toInt(), 0, TOTAL_CHARS - 1);
    autoMoodEnabled = true;
    currentPage = 0;
    screensaverActive = false;
    applyMood(p, random(0, 10));
    playTapSound();
    reply = String(personalityNames[p]);
  }
  else if (c == "mood") {
    int m = constrain(v.toInt(), 0, 9);
    autoMoodEnabled = false;
    currentPage = 0;
    screensaverActive = false;
    applyMood(currentPersonality, m);
    playTapSound();
    reply = "Эмоция #" + String(m + 1);
  }
  else if (c == "autoMood") {
    autoMoodEnabled = true;
    applyMood(currentPersonality, random(0, 10));
    playHappySound();
    reply = "Авто-эмоции ВКЛ";
  }
  else if (c == "pet") {
    currentPage = 0;
    screensaverActive = false;
    triggerSecretAnimation(2);
    reply = "Мур-мур!";
  }
  else if (c == "themeAuto") {
    eyeThemeAuto = true;
    eyeThemeColor = 0;
    saveThemeSettings();
    applyMood(currentPersonality, currentSubMood);
    reply = "Цвет по характеру";
  }
  else if (c == "col") {
    eyeThemeAuto = false;
    currentThemeIndex = constrain(v.toInt(), 0, 8);
    eyeThemeColor = themePalette[currentThemeIndex];
    saveThemeSettings();
    applyMood(currentPersonality, currentSubMood);
    reply = "Цвет изменён";
  }
  else if (c == "page") {
    int pg = constrain(v.toInt(), 0, TOTAL_PAGES - 1);
    currentPage = pg;
    screensaverActive = false;
    if (pg == 1) lastPostcardAutoSwitch = millis();
    if (pg == 6) aiPageOpenedTime = millis();
    playTapSound();
    reply = "Экран " + String(pg + 1);
  }
  else if (c == "nextBiome") {
    currentPage = 1;
    screensaverActive = false;
    biomeIndex = getNextUniqueBiome();
    lastPostcardAutoSwitch = millis();
    playTapSound();
    reply = "Новая локация";
  }
  else if (c == "pcPhase") {
    currentPage = 1;
    forcedDayPhase = (forcedDayPhase < 0) ? 0 : ((forcedDayPhase >= 3) ? -1 : forcedDayPhase + 1);
    const char* phN[4] = { "Ночь", "Утро", "День", "Вечер" };
    reply = (forcedDayPhase < 0) ? "Время суток: Авто" : String(phN[forcedDayPhase]);
  }
  else if (c == "pcSeason") {
    currentPage = 1;
    forcedSeason = (forcedSeason < 0) ? 0 : ((forcedSeason >= 3) ? -1 : forcedSeason + 1);
    const char* sN[4] = { "Зима", "Весна", "Лето", "Осень" };
    reply = (forcedSeason < 0) ? "Сезон: Авто" : String(sN[forcedSeason]);
  }
  else if (c == "pcWeather") {
    currentPage = 1;
    forcedWeather = (forcedWeather < 0) ? 0 : ((forcedWeather == 0) ? 1 : -1);
    reply = (forcedWeather < 0) ? "Погода: Авто" : ((forcedWeather == 1) ? "Осадки" : "Ясно");
  }
  else if (c == "rps") {
    currentPage = 8;
    screensaverActive = false;
    startRpsGame();
    reply = "Играем в К-Н-Б!";
  }
  else if (c == "d6") {
    currentPage = 9;
    screensaverActive = false;
    rollDiceD6();
    reply = "Бросок D6";
  }
  else if (c == "coin") {
    currentPage = 10;
    screensaverActive = false;
    flipCoin();
    reply = "Бросок монетки";
  }
  else if (c == "d20") {
    currentPage = 11;
    screensaverActive = false;
    rollDicePoly(false);
    reply = "Бросок D" + String(polyDiceSides);
  }
  else if (c == "oracle") {
    currentPage = 17;
    screensaverActive = false;
    castOracleReading();
    reply = "Расклад Оракула";
  }
  else if (c == "oracleMode") {
    currentPage = 17;
    screensaverActive = false;
    oracleMode = (oracleMode + 1) % 3;
    castOracleReading();
    const char* oN[3] = { "Таро", "Руны Одина", "И-Цзин" };
    reply = String(oN[oracleMode]);
  }
  else if (c == "joke") {
    currentPage = 6;
    screensaverActive = false;
    aiPageOpenedTime = millis();
    pendingAiJokeRequest = true;
    reply = "Ищу анекдот...";
  }
  else if (c == "saver") {
    screensaverActive = true;
    screensaverType = getNextUniqueSaver(8);
    lastScreensaverSwitch = millis();
    reply = "Скринсейвер";
  }
  else if (c == "cWater") {
    currentPage = 7;
    waterCactus();
    reply = "Кактус полит";
  }
  else if (c == "cLight") {
    currentPage = 7;
    boostCactusLight();
    reply = "Фитолампа";
  }
  else if (c == "cCare") {
    currentPage = 7;
    fertilizeCactus();
    reply = "Витамины даны";
  }
  else if (c == "radToggle") {
    if (isRadioPlaying) { stopWebRadio(); reply = "Радио пауза"; }
    else { startWebRadio(currentRadioIndex); reply = "Запуск радио..."; }
  }
  else if (c == "radNext") {
    nextRadioStation();
    reply = radioStations[currentRadioIndex].name;
  }
  else if (c == "radPrev") {
    prevRadioStation();
    reply = radioStations[currentRadioIndex].name;
  }
  else if (c == "radSt") {
    startWebRadio(v.toInt());
    reply = radioStations[currentRadioIndex].name;
  }
  else if (c == "vol") {
    setRadioVolume(v.toInt());
    reply = "Громкость: " + String(radioVolume);
  }
  else if (c == "birth") {
    if (v.length() >= 10) {
      int y = v.substring(0, 4).toInt();
      int m = v.substring(5, 7).toInt();
      int d = v.substring(8, 10).toInt();
      if (y >= 1900 && y <= 2026 && m >= 1 && m <= 12 && d >= 1 && d <= 31) {
        birthYear = y; birthMonth = m; birthDay = d;
        saveBirthSettings();
        currentPage = 16;
        screensaverActive = false;
        playHappySound();
        reply = "Дата сохранена";
      }
    }
  }
  else if (c == "bright") {
    cycleBrightness();
    reply = "Яркость: " + String((brightnessLevel * 100) / 255) + "%";
  }
  else if (c == "mute") {
    soundMuted = !soundMuted;
    if (soundMuted && isRadioPlaying) stopWebRadio();
    saveAudioSettings();
    if (!soundMuted) playTapSound();
    reply = soundMuted ? "Звук ВЫКЛ" : "Звук ВКЛ";
  }
  else if (c == "autoScr") {
    autoScreenEnabled = !autoScreenEnabled;
    lastAutoScreenSwitch = millis();
    saveAutoScreenSettings();
    reply = autoScreenEnabled ? "Слайдшоу ВКЛ" : "Слайдшоу ВЫКЛ";
  }
  else if (c == "sleep") {
    isAsleep = !isAsleep;
    if (isAsleep) {
      if (isRadioPlaying) stopWebRadio();
      leftEye.shape = EYE_SLEEP;
      rightEye.shape = EYE_SLEEP;
      reply = "Спокойной ночи";
    } else {
      applyMood(currentPersonality, currentSubMood);
      playHappySound();
      reply = "Доброе утро!";
    }
  }
  else if (c == "voice") {
    if (!hasMicrophone) reply = "Микрофон не подключён";
    else { pendingVoiceRecord = true; reply = "Слушаю..."; }
  }
  else if (c == "micClap") {
    micClapEnabled = !micClapEnabled;
    prefs.begin("kotbaton", false);
    prefs.putBool("micClap", micClapEnabled);
    prefs.end();
    reply = micClapEnabled ? "Хлопки ВКЛ" : "Хлопки ВЫКЛ";
  }

  server.sendHeader("Connection", "close");
  server.send(200, "text/plain; charset=utf-8", reply);
}

void handleGeo() {
  if (server.hasArg("city") && server.arg("city").length() > 0) {
    cityName = server.arg("city");
    cityName.trim();
  }
  if (server.hasArg("tz") && server.arg("tz").length() > 0) {
    tzString = server.arg("tz");
    tzString.trim();
  }
  saveGeoSettings();
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  pendingWeatherUpdate = true;
  server.sendHeader("Connection", "close");
  server.send(200, "text/plain; charset=utf-8", "Город и пояс сохранены");
}

void handleAi() {
  if (server.hasArg("p")) aiProvider = constrain(server.arg("p").toInt(), 0, 3);
  if (server.hasArg("k") && server.arg("k").length() > 0) {
    aiApiKey = server.arg("k");
    aiApiKey.trim();
    gigaAccessToken = "";
  }
  saveAiSettings();
  server.sendHeader("Connection", "close");
  server.send(200, "text/plain; charset=utf-8", "Настройки ИИ сохранены");
}

void handleStt() {
  if (server.hasArg("p")) sttProvider = constrain(server.arg("p").toInt(), 0, 1);
  if (server.hasArg("k") && server.arg("k").length() > 0) {
    sttApiKey = server.arg("k");
    sttApiKey.trim();
  }
  prefs.begin("kotbaton", false);
  prefs.putInt("stt_prov", sttProvider);
  prefs.putString("stt_key", sttApiKey);
  prefs.end();
  server.sendHeader("Connection", "close");
  server.send(200, "text/plain; charset=utf-8", "Настройки голоса сохранены");
}

void setupWebServerRoutes() {
  server.on("/", handleRoot);
  server.on("/state", handleState);
  server.on("/cmd", handleCmd);
  server.on("/geo", handleGeo);
  server.on("/ai", handleAi);
  server.on("/stt", handleStt);
  server.onNotFound(handleRoot);
  server.begin();
}
// =========================================================================
// КОНЕЦ БЛОКА 24.2 ИЗ 25

// =========================================================================
// НАЧАЛО БЛОКА 25А ИЗ 25: ОБРАБОТКА СЕНСОРНОЙ КНОПКИ TTP223
// =========================================================================
bool lastTouchState = false;
unsigned long touchDownTime = 0;
unsigned long lastTapReleaseTime = 0;
int tapCount = 0;
bool longPressHandled = false;
unsigned long lastTouchActionTime = 0;

void handleTouchButton() {
  unsigned long now = millis();
  bool touched = (digitalRead(TOUCH_PIN) == HIGH);

  if (touched && !lastTouchState) {
    touchDownTime = now;
    longPressHandled = false;
  }

  // Удержание сенсора (> 800 мс) — смена экрана на следующий
  if (touched && !longPressHandled && (now - touchDownTime > 800UL)) {
    longPressHandled = true;
    tapCount = 0;
    lastActivity = now;

    if (screensaverActive) {
      screensaverActive = false;
      playTapSound();
      return;
    }
    if (isAsleep) {
      isAsleep = false;
      applyMood(currentPersonality, currentSubMood);
      playHappySound();
      return;
    }

    currentPage = (currentPage + 1) % TOTAL_PAGES;
    lastAutoScreenSwitch = now;
    if (currentPage == 1) lastPostcardAutoSwitch = now;
    if (currentPage == 6) aiPageOpenedTime = now;
    if (currentPage == 12 && rateUsdRub <= 0.01f) pendingRatesRequest = true;
    playTapSound();
  }

  if (!touched && lastTouchState) {
    if (!longPressHandled && (now - touchDownTime >= 35UL)) {
      tapCount++;
      lastTapReleaseTime = now;
    }
  }
  lastTouchState = touched;

  // Обработка серии касаний после паузы 360 мс
  if (tapCount > 0 && !touched && (now - lastTapReleaseTime > 360UL)) {
    int clicks = tapCount;
    tapCount = 0;
    if (now - lastTouchActionTime < 180UL) return;
    lastTouchActionTime = now;
    lastActivity = now;

    if (screensaverActive) {
      screensaverActive = false;
      playTapSound();
      return;
    }
    if (isAsleep) {
      isAsleep = false;
      applyMood(currentPersonality, currentSubMood);
      playHappySound();
      return;
    }

    // 4 касания — запуск/пауза интернет-радио на любом экране
    if (clicks == 4) {
      if (isRadioPlaying) stopWebRadio();
      else startWebRadio(currentRadioIndex);
      return;
    }

    // 5 касаний — смена яркости экрана
    if (clicks >= 5) {
      cycleBrightness();
      playTapSound();
      return;
    }

    // Действия на конкретных экранах (1, 2 или 3 касания)
    if (currentPage == 0) {
      // Экран 1: Живые глаза
      if (clicks == 1) {
        autoMoodEnabled = false;
        currentSubMood = (currentSubMood + 1) % 10;
        applyMood(currentPersonality, currentSubMood);
        playTapSound();
      } else if (clicks == 2) {
        autoMoodEnabled = true;
        currentPersonality = (currentPersonality + 1) % TOTAL_CHARS;
        applyMood(currentPersonality, random(0, 10));
        playHappySound();
      } else if (clicks == 3) {
        triggerSecretAnimation(2);
      }
    }
    else if (currentPage == 1) {
      // Экран 2: Живая открытка
      if (clicks == 1) {
        biomeIndex = getNextUniqueBiome();
        lastPostcardAutoSwitch = now;
        playTapSound();
      } else if (clicks == 2) {
        forcedDayPhase = (forcedDayPhase < 0) ? 0 : ((forcedDayPhase >= 3) ? -1 : forcedDayPhase + 1);
        playTapSound();
      } else if (clicks == 3) {
        forcedSeason = (forcedSeason < 0) ? 0 : ((forcedSeason >= 3) ? -1 : forcedSeason + 1);
        playTapSound();
      }
    }
    else if (currentPage == 2) {
      // Экран 3: Погода (5 вкладок)
      weatherSubPage = (weatherSubPage + 1) % 5;
      playTapSound();
    }
    else if (currentPage == 3) {
      // Экран 4: Часы / Мировое время
      clockSubMode = (clockSubMode + 1) % 2;
      playTapSound();
    }
    else if (currentPage == 4) {
      // Экран 5: Календарь
      if (clicks == 1) calMonthOffset++;
      else calMonthOffset = 0;
      playTapSound();
    }
    else if (currentPage == 5) {
      // Экран 6: Фазы Луны
      playTapSound();
    }
    else if (currentPage == 6) {
      // Экран 7: Анекдоты и Шутки
      aiPageOpenedTime = now;
      pendingAiJokeRequest = true;
      playTapSound();
    }
    else if (currentPage == 7) {
      // Экран 8: Тамагочи-Кактус (1: Вода, 2: Свет, 3: Витамины)
      if (clicks == 1) waterCactus();
      else if (clicks == 2) boostCactusLight();
      else fertilizeCactus();
    }
    else if (currentPage == 8) {
      // Экран 9: Игра Камень-Ножницы-Бумага
      startRpsGame();
    }
    else if (currentPage == 9) {
      // Экран 10: Кубик D6
      rollDiceD6();
    }
    else if (currentPage == 10) {
      // Экран 11: Монетка
      flipCoin();
    }
    else if (currentPage == 11) {
      // Экран 12: Гранник D12/D20 (1: Бросок, 2: Сменить D12/D20, 3: Печенька судьбы)
      if (clicks == 1) rollDicePoly(false);
      else if (clicks == 2) rollDicePoly(true);
      else triggerFortuneCookie();
    }
    else if (currentPage == 12) {
      // Экран 13: Курсы ЦБ РФ
      pendingRatesRequest = true;
      playTapSound();
    }
    else if (currentPage == 13) {
      // Экран 14: Какой сегодня день
      if (clicks == 1) dayInfoOffset++;
      else dayInfoOffset = 0;
      playTapSound();
    }
    else if (currentPage == 14) {
      // Экран 15: Солнце и Фоточас
      sunSubPage = (sunSubPage + 1) % 2;
      playTapSound();
    }
    else if (currentPage == 15) {
      // Экран 16: Система
      playTapSound();
    }
    else if (currentPage == 16) {
      // Экран 17: Биоритмы дня (1 тап — Сегодня / График 7 дней)
      bioSubPage = (bioSubPage + 1) % 2;
      playTapSound();
    }
    else if (currentPage == 17) {
      // Экран 18: Оракул Кота (1 тап — Гадать, 2 тапа — Таро / Руны / И-Цзин)
      if (clicks == 1) castOracleReading();
      else {
        oracleMode = (oracleMode + 1) % 3;
        castOracleReading();
      }
    }
    else if (currentPage == 18) {
      // Экран 19: Адрес веб-пульта IP
      playHappySound();
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 25А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 25Б ИЗ 25: SETUP() И LOOP() (ESP32-WROOM-32 + INMP441)
// =========================================================================
void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  randomSeed(esp_random());

  loadAllSettings();
  loadCactus();

  prefs.begin("kotbaton", true);
  currentRadioIndex = constrain(prefs.getInt("radIdx", 0), 0, TOTAL_RADIO_STATIONS - 1);
  prefs.end();

  // Инициализация 1.8" ST7735 160x128 (горизонтальный режим) для ESP32-WROOM-32
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  display.fillScreen(C_BG);

  // ШИМ подсветки для ESP32 Core 2.0.x (канал 0, пин TFT_BLK = 15)
  ledcSetup(0, 5000, 8);
  ledcAttachPin(TFT_BLK, 0);
  ledcWrite(0, brightnessLevel);

  u8g2_for_adafruit_gfx.begin(display);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setBackgroundColor(C_BG);

  // Инициализация I2S аудио (MAX98357A) и авто-детект микрофона INMP441
  audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  audio.setVolume(radioVolume);
  initMicrophoneInmp441();

  // Заставка при старте
  display.fillRoundRect(12, 34, 136, 60, 10, C_DARK_CARD);
  display.drawRoundRect(12, 34, 136, 60, 10, C_CYAN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(32, 60);
  u8g2_for_adafruit_gfx.print("КОТ-БАТОН");
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(46, 80);
  u8g2_for_adafruit_gfx.print("Версия 8.1");
  pushFrame();
  playLevelUpMelody();
  delay(700);

  // Подключение к Wi-Fi или запуск портала настройки
  if (smartConnectWiFi(false)) {
    isOfflineMode = false;
    configTzTime(tzString.c_str(), "pool.ntp.org", "time.nist.gov", "ru.pool.ntp.org");
    MDNS.begin("kotbaton");
    setupWebServerRoutes();

    // Показываем IP-адрес веб-пульта при успешном старте
    showWebAppAddressScreen();
    delay(2400);

    getWeatherAndForecast();
    fetchCurrencyRates();
    aiThought = String(FPSTR(offlineThoughtsList[getNextUniqueThoughtIdx()]));
  } else if (!inConfigMode) {
    isOfflineMode = true;
    aiThought = String(FPSTR(offlineThoughtsList[getNextUniqueThoughtIdx()]));
  }

  applyMood(currentPersonality, 0);
  biomeIndex = getNextUniqueBiome();
  lastActivity = millis();
  lastAutoScreenSwitch = millis();
  lastPostcardAutoSwitch = millis();
}

void loop() {
  unsigned long now = millis();

  if (inConfigMode) {
    server.handleClient();
    delay(5);
    return;
  }

  if (!isOfflineMode && WiFi.status() == WL_CONNECTED) {
    server.handleClient();
  }
  handleRadioLoop();
  updateSoundPlayer();

  // Фоновый детектор хлопков и отложенная запись голосовой команды
  handleMicrophoneLoop();
  if (pendingVoiceRecord) {
    pendingVoiceRecord = false;
    recordAndRecognizeSpeech();
  }

  if (pendingWeatherUpdate) {
    pendingWeatherUpdate = false;
    getWeatherAndForecast();
  }
  if (pendingRatesRequest) {
    pendingRatesRequest = false;
    fetchCurrencyRates();
  }
  if (pendingAiJokeRequest) {
    pendingAiJokeRequest = false;
    fetchAiThought();
  }

  handleTouchButton();
  updateCactusNeeds();

  static unsigned long lastWeatherSync = 0;
  static unsigned long lastRatesSync = 0;
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED && !isRadioPlaying) {
    if (now - lastWeatherSync > 1500000UL) {
      lastWeatherSync = now;
      getWeatherAndForecast();
    }
    if (now - lastRatesSync > 3600000UL) {
      lastRatesSync = now;
      fetchCurrencyRates();
    }
  }

  if (isSilentNightTime() && !isAsleep && (now - lastActivity > 120000UL)) {
    isAsleep = true;
    screensaverActive = false;
    if (isRadioPlaying) stopWebRadio();
    leftEye.shape = EYE_SLEEP;
    rightEye.shape = EYE_SLEEP;
  }

  if (!isAsleep && !screensaverActive && currentPage == 0 && (now - lastActivity > 240000UL)) {
    screensaverActive = true;
    screensaverType = getNextUniqueSaver(8);
    lastScreensaverSwitch = now;
  }

  if (autoScreenEnabled && !isAsleep && !screensaverActive && (now - lastAutoScreenSwitch > 25000UL)) {
    lastAutoScreenSwitch = now;
    currentPage = (currentPage + 1) % (TOTAL_PAGES - 1);
    if (currentPage == 1) lastPostcardAutoSwitch = now;
    if (currentPage == 6) aiPageOpenedTime = now;
  }

  if (currentPage == 0 && !isAsleep && !screensaverActive && autoMoodEnabled && now > nextMoodChangeTime) {
    applyMood(currentPersonality, random(0, 10));
  }

  static unsigned long lastFrameTime = 0;
  if (now - lastFrameTime >= 33UL) {
    lastFrameTime = now;

    if (screensaverActive) {
      runScreensaver();
    } else {
      switch (currentPage) {
        case 0:
          updateEyePhysics();
          display.fillScreen(C_BG);
          drawUltraProEye(leftEye, true);
          drawUltraProEye(rightEye, false);
          drawSecretOverlay();
          break;
        case 1:  drawLivingPostcardPage();  break;
        case 2:  drawWeatherPage();         break;
        case 3:  drawClockPage();           break;
        case 4:  drawCalendarPage();        break;
        case 5:  drawMoonPage();            break;
        case 6:  drawAiThoughtPage();       break;
        case 7:  drawCactusPage();          break;
        case 8:  drawRpsPage();             break;
        case 9:  drawDiceD6Page();          break;
        case 10: drawCoinPage();            break;
        case 11: drawPolyDicePage();        break;
        case 12: drawCurrencyPage();        break;
        case 13: drawKindDayPage();         break;
        case 14: drawSunPage();             break;
        case 15: drawSystemPage();          break;
        case 16: drawBiorhythmsPage();      break;
        case 17: drawOraclePage();          break;
        case 18: showWebAppAddressScreen(); break;
        default: currentPage = 0;           break;
      }
    }
    pushFrame();
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 25Б ИЗ 25 — ПРОШИВКА КОТ-БАТОН V8.1 ПОЛНОСТЬЮ ЗАВЕРШЕНА
// =========================================================================
