 /*
 * =========================================================================
 *  УМНЫЙ НАСТОЛЬНЫЙ ПИТОМЕЦ «КОТ-БАТОН» — ВЕРСИЯ V7.6 PRO (24 ЭКРАНА)
 * =========================================================================
 *  ПЛАТФОРМА: ESP32-WROOM-32 (чёрный шилд расширения, джампер питания на 3.3V)
 *
 *  1. ДИСПЛЕЙ TFT 1.8" ST7735 (160x128, горизонтальная ориентация):
 *     SCLK = GPIO 18 | MOSI = GPIO 23 | DC = GPIO 2
 *     RST  = GPIO 4  | CS   = GPIO 5  | BLK (подсветка) = GPIO 13
 *
 *  2. I2S-УСИЛИТЕЛЬ MAX98357A (Порт I2S_NUM_0, питание VIN = 5V):
 *     LRC  = GPIO 25 | BCLK = GPIO 26 | DIN (DOUT) = GPIO 27
 *     * Используется и для Интернет-Радио, и для встроенного I2S-синтезатора
 *       системных звуков (без буззера, когда радио на паузе).
 *
 *  3. СЕНСОРНАЯ КНОПКА TTP223:
 *     SIG (I/O) = GPIO 32 | VCC = 3.3V | GND = GND
 *
 *  4. I2S-МИКРОФОН INMP441 (Порт I2S_NUM_1, авто-детект при старте):
 *     WS  = GPIO 33 | SCK = GPIO 22 | SD = GPIO 35
 *     VDD = 3.3V    | GND = GND     | L/R = GND (строго на GND для левого канала)
 *     * Если микрофон не подключён — порт I2S_NUM_1 отключается и не тратит RAM.
 *
 *  УПРАВЛЕНИЕ ТАЧ-КНОПКОЙ (со звуковым I2S-откликом при паузе радио):
 *   • 1 тап           — действие на экране (смена глаз/эмоции, игра, след. волна)
 *   • 2 тапа          — яркость экрана / пауза радио / смена режима (в играх)
 *   • 3 тапа          — смена персонажа (из 10) / громкость радио / сон кота
 *   • 4 тапа          — с любого экрана: вход в Радио (Экран 2) или его остановка
 *   • Удерж. 0.8 сек  — переключение на следующий экран (0..23)
 *   • Удерж. 4.0 сек  — показать IP-адрес веб-пульта (kotbaton.local)
 *
 *  УПРАВЛЕНИЕ ГОЛОСОМ / ХЛОПКАМИ (когда радио на паузе):
 *   • 1 хлопок / «Мяу!»    — смена глаз (Экран 0), эмоции (Экран 1) или игра (Экран 6)
 *   • 2 хлопка / «Кис-кис» — переключение на следующий экран (0..23)
 *   • В скринсейвере       — 7-я сцена: живой 12-полосный эквалайзер на звук в комнате
 *
 *  ЛОГИКА ГЛАВНЫХ РЕЖИМОВ (ЭКРАНЫ 0..23):
 *   • Экран 0 (Глазки)    — базовый режим (10 ролей / 100 глаз), уходит в скринсейвер
 *   • Экран 1 (Существо)  — постоянный режим (49 плавных эмоций + озвучка по тапу)
 *   • Экран 2 (Радио)     — постоянный режим (20 волн; автовозврат при эфире идёт
 *                           в Радио, а при простое включается музыкальный эквалайзер)
 *   • Экран 5 (Открытки)  — постоянный режим (12 живых 16-bit сцен), не засыпает
 * =========================================================================
 */

// =========================================================================
// НАЧАЛО БЛОКА 1 ИЗ 25: БИБЛИОТЕКИ, ПИНЫ, ПАЛИТРА И ПРОТОПЫ ФУНКЦИЙ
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
#include <Adafruit_ST7735.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "Audio.h"
#include "driver/i2s.h"
#include "time.h"
#include <math.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

struct FaceParams {
  float eyeW, eyeH, eyeR, pupilR;
  float topLid, botLid;
  float browAngle, browOffset;
  float mouthCurve, mouthWidth, mouthOpen;
  float blush, asym;
  uint8_t r, g, b;
  uint8_t gagType;
};

struct SynthCmd {
  uint16_t f1;
  uint16_t f2;
  uint16_t durMs;
  uint8_t wave;
};

#define SCREEN_WIDTH  160
#define SCREEN_HEIGHT 128
#define TOTAL_PAGES   24

// Распиновка под чёрный шилд ESP32-WROOM-32 (джампер на 3.3V) + TFT 1.8" ST7735
#define TFT_SCLK   18
#define TFT_MOSI   23
#define TFT_DC     2
#define TFT_RST    4
#define TFT_CS     5
#define TFT_BLK    13

// Усилитель I2S MAX98357A (порт I2S_NUM_0, питание VIN = 5V)
#define I2S_LRC    25
#define I2S_BCLK   26
#define I2S_DOUT   27

// Микрофон I2S INMP441 (порт I2S_NUM_1: WS=33, SCK=22, SD=35)
#define I2S_MIC_WS   33
#define I2S_MIC_SCK  22
#define I2S_MIC_SD   35

// Сенсорная кнопка TTP223 (пин 32)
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
Audio* audioPtr = nullptr;

void pushFrame() {
  tft.drawRGBBitmap(0, 0, display.getBuffer(), SCREEN_WIDTH, SCREEN_HEIGHT);
}

String aiThought = "Заряд 100%, усы на месте, мурчание в норме!";
String lastAiError = "";
unsigned long lastAiCallTime = 0;
bool isOfflineMode = false;
extern String tzString;
extern int curEmotionIdx;

// Будильник
bool alarmEnabled = false;
int alarmHour = 7;
int alarmMinute = 30;
bool isAlarmRinging = false;
unsigned long alarmRingStartMs = 0;
int lastTriggeredAlarmDay = -1;
void stopAlarmRinging(bool disableAfter);
void drawAlarmRingingPage();

// Демонстрация любви Кавайного существа
unsigned long kawaiiLoveBurstUntil = 0;
void registerKawaiiTouch();

// Интернет-Радио (Экран 2 — 20 волн)
volatile bool isRadioPlaying = false;
int currentRadioIndex = 3;  // [v6] Ретро FM как станция по умолчанию
int radioVolume = 19;
String radioStreamTitle = "";

// Состояние микрофона INMP441
bool micDetected = false;
bool micEnabled = true;
int micLevelPct = 0;
uint8_t micSpectrum[12] = {0};

#define TOTAL_RADIO_STATIONS 20
const char* const radioStationNames[TOTAL_RADIO_STATIONS] PROGMEM = {
  "Европа Плюс", "Русское Радио", "Наше Радио", "Ретро FM",
  "Relax FM", "Радио Рекорд", "DFM Dance", "Радио Jazz",
  "Детское FM", "Радио Маяк", "Вести FM", "Радио Ваня",
  "Хит FM", "Радио 7", "Монте-Карло", "MAXIMUM",
  "Новое Радио", "Европа Топ 40", "Радио России", "Культура FM"
};

struct Eye;
void drawUltraProEye(Eye& e, bool isLeft);
void drawKawaiiMorphPage();
void setNextEmotion(int idx, unsigned long durationMs = 1500UL, bool playSound = false);
int getNextKawaiiEmotion(bool nightOnly);
void playKawaiiEmotionVoice(int idx);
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
void startWebRadio(int idx);
void stopWebRadio();
void nextRadioStation();
void prevRadioStation();
void setRadioVolume(int vol);
void drawRadioPage();
String getSafeStreamTitle();
void initI2SMicDriver();
void updateI2SMic();
void initPageOnEnter(int page, unsigned long now);
void queueSynthTone(uint16_t freq1, uint16_t freq2, uint16_t durMs, uint8_t waveType = 0);
bool isSilentNightTime();
extern volatile bool isSynthPlaying;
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
// НАЧАЛО БЛОКА 3А ИЗ 25: МНОГОПОТОЧНЫЙ I2S-ПЛЕЕР И СИНТЕЗАТОР ЗВУКОВ
// =========================================================================
bool soundMuted = false;
volatile bool pendingRadioStart = false;
volatile bool pendingRadioStop = false;
volatile int pendingRadioVol = -1;
volatile bool isNetBusy = false;
volatile bool isSynthPlaying = false;
volatile unsigned long radioReconnectAtMs = 0;
bool synthModeActive = false;

#define SYNTH_QUEUE_LEN 128
SynthCmd synthQueue[SYNTH_QUEUE_LEN];
volatile uint8_t synthHead = 0;
volatile uint8_t synthTail = 0;

TaskHandle_t radioAudioTaskHandle = nullptr;
portMUX_TYPE radioMux = portMUX_INITIALIZER_UNLOCKED;
SemaphoreHandle_t radioTitleMutex = nullptr;

// =========================================================================
// [v6] ЖУРНАЛ СОБЫТИЙ /log: кольцевой буфер последних 64 сообщений в RAM.
// Смотреть: http://kotbaton.local/log или http://<IP>/log — "чёрный ящик".
// =========================================================================
#include <stdarg.h>

#define LOG_MAX 64
char     logBuf[LOG_MAX][64];              // RAM: пустая строка = пустая ячейка
uint16_t logStamp[LOG_MAX];                // секунда от старта устройства
uint8_t  logHead = 0;
portMUX_TYPE logMux = portMUX_INITIALIZER_UNLOCKED;

const char* OTA_WEB_USER = "admin";        // [v6] логин для /update — поменяй на свой
const char* OTA_WEB_PASS = "kotbaton";     // [v6] ПАРОЛЬ для /update — поменяй на свой!

void logMsg(const char* fmt, ...) {
  char tmp[64];
  va_list args;
  va_start(args, fmt);
  vsnprintf(tmp, sizeof(tmp), fmt, args);
  va_end(args);
  portENTER_CRITICAL(&logMux);
  strlcpy(logBuf[logHead], tmp, sizeof(logBuf[0]));
  logStamp[logHead] = (uint16_t)((millis() / 1000UL) & 0xFFFF);
  logHead = (logHead + 1) % LOG_MAX;
  portEXIT_CRITICAL(&logMux);
  Serial.println(tmp);
}

void setSafeStreamTitle(const String& title) {
  logMsg("TITLE: %s", title.c_str());  // [v6]
  if (radioTitleMutex == nullptr) return;
  if (xSemaphoreTake(radioTitleMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    radioStreamTitle = title;
    xSemaphoreGive(radioTitleMutex);
  }
}

String getSafeStreamTitle() {
  String copy = "";
  if (radioTitleMutex != nullptr && xSemaphoreTake(radioTitleMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    copy = radioStreamTitle;
    xSemaphoreGive(radioTitleMutex);
  }
  return copy;
}

void queueSynthTone(uint16_t freq1, uint16_t freq2, uint16_t durMs, uint8_t waveType) {
  if (soundMuted || isRadioPlaying || pendingRadioStart || pendingRadioStop || isNetBusy) return;
  if (isSilentNightTime() && !isAlarmRinging) return;
  portENTER_CRITICAL(&radioMux);
  uint8_t next = (synthHead + 1) % SYNTH_QUEUE_LEN;
  if (next != synthTail) {
    synthQueue[synthHead] = { freq1, freq2, durMs, waveType };
    synthHead = next;
  }
  portEXIT_CRITICAL(&radioMux);
}

// [v2] Флаг перенесён сюда: сброс DMA теперь выполняет ТОЛЬКО аудио-таск.
// Раньше i2s_zero_dma_buffer() вызывался из loop() в 12 местах параллельно
// с i2s_write() аудио-таска — источник спонтанных Guru Meditation.
volatile bool pendingI2sZero = false;
int radioFailCount = 0;  // [v6] счётчик неудачных подключений станции

void clearSoundQueue() {
  portENTER_CRITICAL(&radioMux);
  synthHead = 0;
  synthTail = 0;
  portEXIT_CRITICAL(&radioMux);
  isSynthPlaying = false;
  pendingI2sZero = true;  // [v2] ноль DMA сделает аудио-таск в безопасный момент
}

void installBaseI2STx(uint32_t rate) {
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = rate,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 6,
    .dma_buf_len = 256,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 0
  };
  i2s_pin_config_t pins = {
    .bck_io_num = I2S_BCLK,
    .ws_io_num = I2S_LRC,
    .data_out_num = I2S_DOUT,
    .data_in_num = I2S_PIN_NO_CHANGE
  };
  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pins);
  i2s_zero_dma_buffer(I2S_NUM_0);
}

void ensureSynthMode() {
  if (synthModeActive) return;
  if (audioPtr != nullptr) {
    audioPtr->stopSong();
    delete audioPtr;
    audioPtr = nullptr;
  }
  i2s_stop(I2S_NUM_0);
  i2s_driver_uninstall(I2S_NUM_0);
  installBaseI2STx(16000);
  synthModeActive = true;
}

void renderSynthToneI2S(const SynthCmd& cmd) {
  if (cmd.durMs == 0) return;
  if (cmd.f1 == 0 && cmd.f2 == 0) {
    vTaskDelay(pdMS_TO_TICKS(cmd.durMs));
    return;
  }
  ensureSynthMode();

  uint32_t totalSamples = (16000UL * (uint32_t)cmd.durMs) / 1000UL;
  if (totalSamples < 64U) totalSamples = 64U;

  int32_t peakAmp = 3600;
  int16_t stereoBuf[128];
  float phase = 0.0f;
  uint32_t attSamples = (cmd.durMs <= 60) ? 32 : min((uint32_t)120, totalSamples / 6);
  uint32_t relSamples = (cmd.durMs <= 60) ? 64 : min((uint32_t)240, totalSamples / 4);

  uint32_t done = 0;
  while (done < totalSamples) {
    if (isRadioPlaying || pendingRadioStart || soundMuted || isNetBusy) break;
    uint32_t chunk = min((uint32_t)64, totalSamples - done);
    for (uint32_t i = 0; i < chunk; i++) {
      uint32_t idx = done + i;
      float prog = (float)idx / (float)totalSamples;
      float freq = (float)cmd.f1 + ((float)cmd.f2 - (float)cmd.f1) * prog;
      phase += (2.0f * 3.1415926f * freq) / 16000.0f;
      if (phase > 6.2831853f) phase -= 6.2831853f;

      float raw = sinf(phase);
      if (cmd.wave == 1) raw = 0.78f * raw + 0.22f * sinf(phase * 2.0f);
      else if (cmd.wave == 2) raw = 0.70f * raw + 0.30f * sinf(phase * 3.0f) * (1.0f - prog * 0.6f);

      float env = 1.0f;
      if (attSamples > 0 && idx < attSamples) env = (float)idx / (float)attSamples;
      else if (relSamples > 0 && idx > totalSamples - relSamples) env = (float)(totalSamples - idx) / (float)relSamples;

      int16_t sample = (int16_t)(raw * env * (float)peakAmp);
      stereoBuf[i * 2] = sample;
      stereoBuf[i * 2 + 1] = sample;
    }
    size_t written = 0;
    i2s_write(I2S_NUM_0, stereoBuf, chunk * 4, &written, pdMS_TO_TICKS(50));
    done += chunk;
    taskYIELD();
  }
  memset(stereoBuf, 0, sizeof(stereoBuf));
  size_t written = 0;
  i2s_write(I2S_NUM_0, stereoBuf, 64, &written, pdMS_TO_TICKS(20));
}
void audio_process_i2s(int16_t* outBuff, int32_t validSamples, bool *continueI2S) {
  *continueI2S = true;
  if (outBuff == nullptr || validSamples <= 0) return;
  for (int32_t i = 0; i < validSamples * 2; i++) {
    int32_t s = constrain((int32_t)outBuff[i] * 2, -32768, 32767);
    outBuff[i] = (int16_t)s;
  }
}

void audio_showstreamtitle(const char *info) {
  if (info && strlen(info) > 0) {
    String t = String(info);
    t.trim();
    if (t.length() > 64) t = t.substring(0, 64);
    setSafeStreamTitle(t);
  }
}

void audio_info(const char *info) {
  if (!info) return;
  if (strstr(info, "failed") || strstr(info, "refused") || strstr(info, "timeout") ||
      strstr(info, "404") || strstr(info, "403") || strstr(info, "400") ||
      strstr(info, "Stream lost") || strstr(info, "Closing")) {
    setSafeStreamTitle("Обрыв, реконнект...");
    isRadioPlaying = false;
    radioReconnectAtMs = millis() + 3000UL;
    logMsg("AUDIO: %s", info);  // [v6]
  } else if (strstr(info, "BitRate")) {
    radioReconnectAtMs = 0;
    setSafeStreamTitle("В эфире (поток ОК)");
    logMsg("Эфир ОК: %s", info);  // [v6]
  }
}

void applyAudioBoostSettings() {
  if (audioPtr == nullptr) return;
  audioPtr->forceMono(true);
  audioPtr->setTone(1, 1, 2);
  audioPtr->setVolume(constrain(radioVolume, 0, 21));
}

String getRadioStationUrl(int idx) {
  String h = "http"; h += "://";
  String d = ".";
  switch (idx) {
    case 0:  return h + "ep128" + d + "hostingradio" + d + "ru:8030/ep128";
    case 1:  return h + "rusradio" + d + "hostingradio" + d + "ru/rusradio128" + d + "mp3";
    case 2:  return h + "nashe1" + d + "hostingradio" + d + "ru/nashe-128" + d + "mp3";
    case 3:  return h + "retroserver" + d + "streamr" + d + "ru:8043/retro128";  // [v4] старый адрес retro.hostingradio.ru:8014 умер, ЕМГ переехал на streamr
    case 4:  return h + "pub0101" + d + "101" + d + "ru/stream/air/aac/64/200";  // [v6] Relax FM (101.ru), AAC 64 — ночное лёгкое радио
    case 5:  return h + "radiorecord" + d + "hostingradio" + d + "ru/rr_main96" + d + "aacp";
    case 6:  return h + "dfm" + d + "hostingradio" + d + "ru/dfm128" + d + "mp3";
    case 7:  return h + "nashe1" + d + "hostingradio" + d + "ru/jazz-128" + d + "mp3";
    case 8:  return h + "radiorecord" + d + "hostingradio" + d + "ru/deti96" + d + "aacp";
    case 9:  return h + "icecast-vgtrk" + d + "cdnvideo" + d + "ru/mayakfm_mp3_128kbps";
    case 10: return h + "icecast-vgtrk" + d + "cdnvideo" + d + "ru/vestifm_mp3_128kbps";
    case 11: return h + "icecast-radiovanya" + d + "cdnvideo" + d + "ru/radiovanya";
    case 12: return h + "hitfm" + d + "hostingradio" + d + "ru/hitfm128" + d + "mp3";
    case 13: return h + "radio7" + d + "hostingradio" + d + "ru:8040/radio7128" + d + "mp3";
    case 14: return h + "montecarlo" + d + "hostingradio" + d + "ru/montecarlo128" + d + "mp3";
    case 15: return h + "maximum" + d + "hostingradio" + d + "ru/maximum128" + d + "mp3";
    case 16: return h + "icecast-newradio" + d + "cdnvideo" + d + "ru/newradio3";
    case 17: return h + "eptop128server" + d + "streamr" + d + "ru:8033/eptop128";
    case 18: return h + "icecast-vgtrk" + d + "cdnvideo" + d + "ru/rrzonam_mp3_128kbps";
    default: return h + "icecast-vgtrk" + d + "cdnvideo" + d + "ru/kulturafm_mp3_128kbps";
  }
}

void radioAudioTask(void* param) {
  (void)param;
  for (;;) {
    if (pendingRadioStop) {
      pendingRadioStop = false;
      pendingRadioStart = false;
      isRadioPlaying = false;
      if (audioPtr != nullptr) {
        audioPtr->stopSong();
      }
      // [v2] Обнуляем ПОСЛЕ stopSong(): при штатной остановке библиотека шлёт
      // в audio_info строку "Closing..." — если обнулить раньше, обработчик
      // воспринимает её как обрыв и ставит radioReconnectAtMs заново.
      radioReconnectAtMs = 0;
      i2s_zero_dma_buffer(I2S_NUM_0);
      setSafeStreamTitle("Эфир на паузе");
    }
    if (pendingI2sZero) {  // [v2] сброс DMA выполняется только здесь, из аудио-таска
      pendingI2sZero = false;
      if (!isRadioPlaying && synthModeActive) i2s_zero_dma_buffer(I2S_NUM_0);
    }
    static int fadeApplied = 0, fadeTarget = 0;  // [v6] текущая и целевая громкость
    static unsigned long lastVolStep = 0;
    if (pendingRadioVol >= 0) {
      int v = pendingRadioVol;
      pendingRadioVol = -1;
      fadeTarget = constrain(v, 0, 21);  // [v6] громкость меняется плавно
      if (audioPtr != nullptr && !isRadioPlaying) {  // радио не играет — ставим сразу
        fadeApplied = fadeTarget;
        audioPtr->setVolume(fadeApplied);
      }
    }
    // [v6] Фейд громкости: шаг 1 за 300 мс (весь диапазон ~6 секунд)
    if (isRadioPlaying && audioPtr != nullptr && fadeApplied != fadeTarget &&
        millis() - lastVolStep >= 300) {
      lastVolStep = millis();
      fadeApplied += (fadeTarget > fadeApplied) ? 1 : -1;
      audioPtr->setVolume(fadeApplied);
    }

    if (pendingRadioStart) {
      clearSoundQueue();
      pendingRadioStart = false;
      radioReconnectAtMs = 0;
      isRadioPlaying = false;

      if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
        setSafeStreamTitle("Нет Wi-Fi для радио");
        radioReconnectAtMs = millis() + 60000UL;  // [v6] повторим через минуту
      } else {
        if (synthModeActive) {
          i2s_stop(I2S_NUM_0);
          i2s_driver_uninstall(I2S_NUM_0);
          synthModeActive = false;
        }
        if (audioPtr == nullptr) {
          if (ESP.getMaxAllocHeap() < 34000) {
            setSafeStreamTitle("Мало RAM: " + String(ESP.getMaxAllocHeap() / 1024) + "K");
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
          }
          audioPtr = new Audio();
          if (audioPtr != nullptr) audioPtr->setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
        }
        if (audioPtr != nullptr) {
          audioPtr->stopSong();
          vTaskDelay(pdMS_TO_TICKS(50));
          applyAudioBoostSettings();
          String url = getRadioStationUrl(currentRadioIndex);
          setSafeStreamTitle("Подключение к эфиру...");
          if (audioPtr->connecttohost(url.c_str())) {
            isRadioPlaying = true;
            audioPtr->setVolume(0);   // [v6] фейд-ин: старт без резкого звука
            fadeApplied = 0;
            fadeTarget = constrain(radioVolume, 0, 21);
            logMsg("Радио: поток пошёл");  // [v6]
          } else {
            isRadioPlaying = false;
            radioFailCount++;  // [v6]
            if (radioFailCount <= 3) {
              setSafeStreamTitle("Станция недоступна, повтор...");
              radioReconnectAtMs = millis() + 120000UL;  // [v6] автоповтор через 2 мин
              logMsg("Радио: не подключился (попытка %d)", radioFailCount);  // [v6]
            } else {
              setSafeStreamTitle("Станция недоступна");
              logMsg("Радио: сдался после 3 попыток");  // [v6]
            }
          }
        }
      }
    }

    if (isRadioPlaying && audioPtr != nullptr) {
      audioPtr->loop();
      vTaskDelay(1);
    } else {
      if (radioReconnectAtMs > 0 && millis() >= radioReconnectAtMs) {
        radioReconnectAtMs = 0;
        pendingRadioStart = true;
      }
      bool hasTone = false;
      SynthCmd cmd;
      portENTER_CRITICAL(&radioMux);
      if (synthTail != synthHead) {
        cmd = synthQueue[synthTail];
        synthTail = (synthTail + 1) % SYNTH_QUEUE_LEN;
        hasTone = true;
      }
      portEXIT_CRITICAL(&radioMux);

      if (hasTone) {
        isSynthPlaying = true;
        renderSynthToneI2S(cmd);
      } else {
        isSynthPlaying = false;
        vTaskDelay(pdMS_TO_TICKS(15));
      }
    }
  }
}

void initI2SNoteDriver() {
  if (radioTitleMutex == nullptr) radioTitleMutex = xSemaphoreCreateMutex();
  radioVolume = constrain(radioVolume, 0, 21);
  installBaseI2STx(16000);
  synthModeActive = true;
  if (radioAudioTaskHandle == nullptr) {
    xTaskCreatePinnedToCore(radioAudioTask, "RadioI2S", 12288, nullptr, 1, &radioAudioTaskHandle, 1);
  }
}

// =========================================================================
// [v2] ЖУРНАЛ КРАХОВ: живёт в RTC-памяти, переживает panic/watchdog/soft-резет.
// Пропадает только при полном снятии питания. Смотреть: /diag в веб-пульте.
// =========================================================================
#include <esp_system.h>
#include <esp_heap_caps.h>

#define CJ_MAGIC   0xC0DE1234UL
#define CJ_MAX     8

struct CJEntry {
  uint32_t stamp;              // millis() в момент события
  char     tag[20];
};

RTC_NOINIT_ATTR uint32_t cjMagic;
RTC_NOINIT_ATTR uint32_t cjBoots;        // ребутов подряд без снятия питания
RTC_NOINIT_ATTR uint32_t cjResetCause;   // причина текущего ребута
RTC_NOINIT_ATTR uint32_t cjUptime;       // сек непрерывной работы сеанса
RTC_NOINIT_ATTR uint32_t cjMinHeap;      // минимум кучи за сеанс
RTC_NOINIT_ATTR uint32_t cjMaxAlloc;     // минимум непрерывного блока за сеанс
RTC_NOINIT_ATTR CJEntry  cjLog[CJ_MAX];
RTC_NOINIT_ATTR uint8_t  cjHead;

struct LastRun {                         // сводка о прошлом сеансе
  uint32_t cause, uptime, minHeap, maxAlloc;
  char     lastTag[20];
};
LastRun lastRun;

const char* resetReasonName(uint32_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "POWERON (подали питание)";
    case ESP_RST_SW:        return "SW (софт: OTA / restart)";
    case ESP_RST_PANIC:     return "PANIC (исключение!)";
    case ESP_RST_INT_WDT:   return "INT_WDT (interrupt watchdog!)";
    case ESP_RST_TASK_WDT:  return "TASK_WDT (task watchdog!)";
    case ESP_RST_WDT:       return "WDT (другой watchdog)";
    case ESP_RST_BROWNOUT:  return "BROWNOUT (просадка питания!)";
    case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
    default:                return "UNKNOWN";
  }
}

void cjNote(const char* tag) {           // метка события, ~2 микросекунды
  if (cjMagic != CJ_MAGIC) return;
  CJEntry& e = cjLog[cjHead];
  e.stamp = millis();
  strlcpy(e.tag, tag, sizeof(e.tag));
  cjHead = (cjHead + 1) % CJ_MAX;
}

void cjBoot() {                          // ПЕРВАЯ строка setup()
  uint32_t rr = (uint32_t)esp_reset_reason();
  if (cjMagic == CJ_MAGIC) {             // питание не пропадало — данные честные
    cjBoots++;
    lastRun.cause    = cjResetCause;
    lastRun.uptime   = cjUptime;
    lastRun.minHeap  = cjMinHeap;
    lastRun.maxAlloc = cjMaxAlloc;
    strlcpy(lastRun.lastTag, cjLog[(cjHead + CJ_MAX - 1) % CJ_MAX].tag, sizeof(lastRun.lastTag));
  } else {                               // питание срывалось целиком (или холодный старт)
    cjBoots = 0;
    cjHead  = 0;
    memset(cjLog, 0, sizeof(cjLog));
    strlcpy(lastRun.lastTag, "-", sizeof(lastRun.lastTag));
  }
  lastRun.cause    = rr;
  lastRun.uptime   = 0;
  lastRun.minHeap  = 0;
  lastRun.maxAlloc = 0;
  cjMagic      = CJ_MAGIC;
  cjResetCause = rr;
  cjMinHeap    = ESP.getFreeHeap();
  cjMaxAlloc   = ESP.getMaxAllocHeap();
  cjUptime     = 0;
  logMsg("BOOT: %s", resetReasonName(rr));  // [v6]
}

void cjTick() {                          // вызывать из loop(): обновляет статистику
  static uint32_t last = 0;
  if (millis() - last < 5000) return;
  last = millis();
  if (cjMagic != CJ_MAGIC) return;
  uint32_t h = ESP.getFreeHeap();
  if (h < cjMinHeap) cjMinHeap = h;
  uint32_t a = ESP.getMaxAllocHeap();
  if (a < cjMaxAlloc) cjMaxAlloc = a;
  cjUptime = millis() / 1000;
}

void onOOM(size_t sz, uint32_t caps, const char* func) {  // [v3] сигнатура под esp_alloc_failed_hook_t
  (void)caps;
  char buf[24];
  snprintf(buf, sizeof(buf), "OOM %u %s", (unsigned)sz, func ? func : "?");
  cjNote(buf);                 // в колбэке память выделять НЕЛЬЗЯ — только пишем
  logMsg("%s", buf);  // [v6]
}
// =========================================================================
// [v2] КОНЕЦ ЖУРНАЛА КРАХОВ
// =========================================================================
// =========================================================================
// КОНЕЦ БЛОКА 3А ИЗ 25
// =========================================================================



// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 3Б ИЗ 25: МИКРОФОН INMP441 (DC-ФИЛЬТР) И ЗВУКОВЫЕ РЕАКЦИИ
// =========================================================================
void initI2SMicDriver() {
  delay(120);
  i2s_config_t mic_cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 2,
    .dma_buf_len = 64,
    .use_apll = false,
    .tx_desc_auto_clear = false,
    .fixed_mclk = 0
  };
  i2s_pin_config_t mic_pins = {
    .bck_io_num = I2S_MIC_SCK,
    .ws_io_num = I2S_MIC_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = I2S_MIC_SD
  };

  if (i2s_driver_install(I2S_NUM_1, &mic_cfg, 0, NULL) != ESP_OK) { micDetected = false; return; }
  if (i2s_set_pin(I2S_NUM_1, &mic_pins) != ESP_OK) {
    i2s_stop(I2S_NUM_1); i2s_driver_uninstall(I2S_NUM_1); micDetected = false; return;
  }

  int32_t testBuf[64];
  size_t bytesRead = 0;
  delay(30);
  i2s_read(I2S_NUM_1, testBuf, sizeof(testBuf), &bytesRead, pdMS_TO_TICKS(50));

  int validCount = 0;
  for (int i = 0; i < (int)(bytesRead / 4); i++) {
    int32_t s = testBuf[i] >> 14;
    if (s != 0 && s != -1 && abs(s) < 130000) validCount++;
  }

  if (validCount < 10) {
    i2s_stop(I2S_NUM_1);
    i2s_driver_uninstall(I2S_NUM_1);
    micDetected = false;
  } else {
    micDetected = true;
  }
}

void updateI2SMic() {
  if (!micDetected || !micEnabled) { micLevelPct = 0; return; }

  int32_t rawBuf[64];
  size_t bytesRead = 0;
  if (i2s_read(I2S_NUM_1, rawBuf, sizeof(rawBuf), &bytesRead, 0) != ESP_OK || bytesRead < 32) return;

  int count = bytesRead / 4;
  int32_t dcSum = 0;
  int activeSamples = 0;
  for (int i = 0; i < count; i++) {
    int32_t s = rawBuf[i] >> 14;
    if (s == 0 || s == -1) continue;
    dcSum += s; activeSamples++;
  }
  int32_t dcOffset = (activeSamples > 0) ? (dcSum / activeSamples) : 0;

  int32_t sumAbs = 0, prevS = 0, bandAccum[12] = {0};
  for (int i = 0; i < count; i++) {
    int32_t raw = rawBuf[i] >> 14;
    if (raw == 0 || raw == -1) continue;
    int32_t s = raw - dcOffset;
    int32_t amp = abs(s);
    if (amp > 90) sumAbs += amp;
    int band = (i * 12) / count;
    bandAccum[band] += (amp + abs(s - prevS)) / 2;
    prevS = s;
  }

  int avgAmp = (activeSamples > 0) ? (sumAbs / activeSamples) : 0;
  int newPct = constrain(map(avgAmp, 0, 8800, 0, 100), 0, 100);
  micLevelPct = (micLevelPct * 6 + newPct * 4) / 10;

  for (int b = 0; b < 12; b++) {
    int bVal = constrain(map(bandAccum[b] / max(1, count / 12), 0, 4000, 2, 54), 2, 54);
    micSpectrum[b] = (bVal >= micSpectrum[b]) ? bVal : max(2, (int)micSpectrum[b] - 4);
  }

  static int voiceClapCount = 0;
  static unsigned long lastPeakTime = 0;
  static bool aboveThresh = false;
  unsigned long now = millis();

  if (isRadioPlaying) { voiceClapCount = 0; aboveThresh = false; return; }

  if (newPct >= 80 && !aboveThresh) {
    aboveThresh = true;
    if (now - lastPeakTime > 160UL) { voiceClapCount++; lastPeakTime = now; }
  } else if (newPct < 52) aboveThresh = false;

  if (voiceClapCount > 0 && (now - lastPeakTime > 900UL)) {
    int claps = voiceClapCount; voiceClapCount = 0;
    extern int currentPage; extern bool isAsleep;
    extern unsigned long lastUserInteraction; extern unsigned long lastActivity;
    lastUserInteraction = now; lastActivity = now;

    if (isAsleep) {
      isAsleep = false; currentPage = 0; triggerNextUniqueMoodAndChar();
    } else if (claps >= 2) {
      currentPage = (currentPage + 1) % TOTAL_PAGES;
      initPageOnEnter(currentPage, now);
      if (currentPage == 1) playKawaiiEmotionVoice(curEmotionIdx);
      else queueSynthTone(780, 1180, 55, 0);
    } else {
      if (currentPage == 0) { triggerNextUniqueMoodAndChar(); queueSynthTone(620, 920, 55, 0); }
      else if (currentPage == 1) { registerKawaiiTouch(); setNextEmotion(getNextKawaiiEmotion(false), 1100UL, true); }
      else if (currentPage == 6) { playTamagotchiCat(); }
    }
  }
}

bool isSilentNightTime() {
  struct tm t; time_t now = time(nullptr);
  if (now < 1600000000) return false;
  localtime_r(&now, &t);
  int m = t.tm_hour * 60 + t.tm_min;
  return (m >= (22 * 60 + 30) || m < (6 * 60 + 30));
}

void playNote(int freq, int dur) { if (freq > 0 && dur > 0) queueSynthTone(freq, freq, dur, 0); }
void updateSoundPlayer() {}
void setRadioVolume(int vol) { radioVolume = constrain(vol, 0, 21); pendingRadioVol = radioVolume; }
void startWebRadio(int idx) {
  cjNote("RADIO_START");  // [v2]
  radioFailCount = 0;  // [v6] новая попытка — сбрасываем счётчик неудач
  if (idx >= 0 && idx < TOTAL_RADIO_STATIONS) currentRadioIndex = idx;
  logMsg("Радио: старт %s", radioStationNames[currentRadioIndex]);  // [v6]
  setSafeStreamTitle("Подключение...");
  pendingRadioStop = false;
  pendingRadioStart = true;
}
void stopWebRadio() {
  cjNote("RADIO_STOP");  // [v2]
  logMsg("Радио: пауза");  // [v6]
  pendingRadioStart = false;
  pendingRadioStop = true;
}
void nextRadioStation() { currentRadioIndex = (currentRadioIndex + 1) % TOTAL_RADIO_STATIONS; startWebRadio(currentRadioIndex); }
void prevRadioStation() { currentRadioIndex = (currentRadioIndex - 1 + TOTAL_RADIO_STATIONS) % TOTAL_RADIO_STATIONS; startWebRadio(currentRadioIndex); }

void playTapSound() { queueSynthTone(880, 1320, 42, 1); }
void playHappySound() { queueSynthTone(660, 880, 130, 1); queueSynthTone(0, 0, 30, 0); queueSynthTone(880, 1320, 190, 1); }

void playHourlyMelody() {
  if (isSilentNightTime()) return;
  cjNote("HMELODY");  // [v2]
  clearSoundQueue();
  int pick = random(0, 8);
  switch (pick) {
    case 0: // 1. Куранты Биг-Бена (полный перезвон)
      queueSynthTone(659, 659, 340, 2); queueSynthTone(0, 0, 50, 0);
      queueSynthTone(523, 523, 340, 2); queueSynthTone(0, 0, 50, 0);
      queueSynthTone(587, 587, 340, 2); queueSynthTone(0, 0, 50, 0);
      queueSynthTone(392, 392, 560, 2); queueSynthTone(0, 0, 120, 0);
      queueSynthTone(392, 392, 340, 2); queueSynthTone(0, 0, 50, 0);
      queueSynthTone(587, 587, 340, 2); queueSynthTone(0, 0, 50, 0);
      queueSynthTone(659, 659, 340, 2); queueSynthTone(0, 0, 50, 0);
      queueSynthTone(523, 523, 620, 2);
      break;
    case 1: // 2. В лесу родилась ёлочка (полный куплет: 27 нот)
      queueSynthTone(392, 392, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(659, 659, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(659, 659, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(587, 587, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(659, 659, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(523, 523, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(392, 392, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(392, 392, 320, 1); queueSynthTone(0, 0, 75, 0);
      queueSynthTone(392, 392, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(659, 659, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(659, 659, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(698, 698, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(587, 587, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(784, 784, 420, 1); queueSynthTone(0, 0, 90, 0);
      queueSynthTone(784, 784, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(440, 440, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(440, 440, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(698, 698, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(698, 698, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(659, 659, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(587, 587, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(523, 523, 320, 1); queueSynthTone(0, 0, 75, 0);
      queueSynthTone(392, 392, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(659, 659, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(659, 659, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(587, 587, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(659, 659, 230, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(523, 523, 460, 1);
      break;
    case 2: // 3. Super Mario (главная тема)
      queueSynthTone(659, 659, 150, 2); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(659, 659, 150, 2); queueSynthTone(0, 0, 150, 0);
      queueSynthTone(659, 659, 150, 2); queueSynthTone(0, 0, 150, 0);
      queueSynthTone(523, 523, 150, 2); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(659, 659, 180, 2); queueSynthTone(0, 0, 120, 0);
      queueSynthTone(784, 784, 260, 2); queueSynthTone(0, 0, 260, 0);
      queueSynthTone(392, 392, 260, 2);
      break;
    case 3: // 4. Nokia Tune (полная фраза)
      queueSynthTone(1318, 1318, 170, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(1175, 1175, 170, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(740,  740,  310, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(831,  831,  310, 2); queueSynthTone(0, 0, 45, 0);
      queueSynthTone(1108, 1108, 170, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(988,  988,  170, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(587,  587,  310, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(659,  659,  310, 2); queueSynthTone(0, 0, 45, 0);
      queueSynthTone(988,  988,  170, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(880,  880,  170, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(554,  554,  310, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(659,  659,  310, 2); queueSynthTone(0, 0, 45, 0);
      queueSynthTone(880,  880,  480, 2);
      break;
    case 4: // 5. В траве сидел кузнечик (полный запев)
      queueSynthTone(587, 587, 210, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(440, 440, 210, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(587, 587, 210, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(440, 440, 210, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(587, 587, 210, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(554, 554, 210, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(554, 554, 340, 1); queueSynthTone(0, 0, 75, 0);
      queueSynthTone(554, 554, 210, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(440, 440, 210, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(554, 554, 210, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(440, 440, 210, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(554, 554, 210, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(587, 587, 210, 1); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(587, 587, 380, 1);
      break;
    case 5: // 6. Pac-Man (тема начала игры)
      queueSynthTone(494, 494, 130, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(988, 988, 130, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(740, 740, 130, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(622, 622, 130, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(988, 988, 90,  2); queueSynthTone(740, 740, 170, 2); queueSynthTone(0, 0, 30, 0);
      queueSynthTone(622, 622, 240, 2); queueSynthTone(0, 0, 45, 0);
      queueSynthTone(523, 523, 130, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(1046,1046,130, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(784, 784, 130, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(659, 659, 130, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(1046,1046,90,  2); queueSynthTone(784, 784, 170, 2); queueSynthTone(0, 0, 30, 0);
      queueSynthTone(659, 659, 260, 2);
      break;
    case 6: // 7. Mortal Kombat (Techno Syndrome)
      queueSynthTone(440, 440, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(440, 440, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(523, 523, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(440, 440, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(587, 587, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(440, 440, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(659, 659, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(587, 587, 140, 2); queueSynthTone(0, 0, 40, 0);
      queueSynthTone(523, 523, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(523, 523, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(659, 659, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(523, 523, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(784, 784, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(523, 523, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(659, 659, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(523, 523, 240, 2);
      break;
    default: // 8. Axel F (Полицейский из Беверли-Хиллз)
      queueSynthTone(659, 659, 220, 2); queueSynthTone(0, 0, 45, 0);
      queueSynthTone(784, 784, 170, 2); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(659, 659, 130, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(659, 659, 110, 2); queueSynthTone(0, 0, 20, 0);
      queueSynthTone(880, 880, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(659, 659, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(587, 587, 140, 2); queueSynthTone(0, 0, 45, 0);
      queueSynthTone(659, 659, 220, 2); queueSynthTone(0, 0, 45, 0);
      queueSynthTone(988, 988, 170, 2); queueSynthTone(0, 0, 35, 0);
      queueSynthTone(659, 659, 130, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(659, 659, 110, 2); queueSynthTone(0, 0, 20, 0);
      queueSynthTone(1046,1046,140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(988, 988, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(784, 784, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(659, 659, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(988, 988, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(1318,1318,140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(659, 659, 130, 2); queueSynthTone(0, 0, 20, 0);
      queueSynthTone(587, 587, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(587, 587, 110, 2); queueSynthTone(0, 0, 20, 0);
      queueSynthTone(494, 494, 140, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(740, 740, 160, 2); queueSynthTone(0, 0, 25, 0);
      queueSynthTone(659, 659, 340, 2);
      break;
  }
}
void playLevelUpMelody() {
  queueSynthTone(523, 659, 140, 1); queueSynthTone(0, 0, 30, 0);
  queueSynthTone(659, 784, 140, 1); queueSynthTone(0, 0, 30, 0);
  queueSynthTone(784, 1046, 240, 1);
}
void playSecretMelody() {
  queueSynthTone(587, 880, 160, 2); queueSynthTone(0, 0, 35, 0);
  queueSynthTone(740, 1175, 240, 2);
}
void playMusicMelody() {
  queueSynthTone(523, 784, 150, 1); queueSynthTone(0, 0, 35, 0);
  queueSynthTone(659, 988, 200, 1);
}

void playKawaiiEmotionVoice(int idx) {
  if (isSilentNightTime()) return;
  clearSoundQueue();

  // 1. Влюблённость и сердечки (10, 11, 44) -> певучее «мур-мур!»
  if (idx == 10 || idx == 11 || idx == 44) {
    queueSynthTone(560, 760, 170, 1);
    queueSynthTone(0, 0, 45, 0);
    queueSynthTone(740, 1120, 250, 1);
  }
  // 2. Смех и хохот (8, 9, 33, 40) -> весёлое «хи-хи-хи!»
  else if (idx == 8 || idx == 9 || idx == 33 || idx == 40) {
    queueSynthTone(820, 1160, 115, 1);
    queueSynthTone(0, 0, 45, 0);
    queueSynthTone(920, 1300, 115, 1);
    queueSynthTone(0, 0, 45, 0);
    queueSynthTone(1040, 1480, 185, 1);
  }
  // 3. Чих (38) -> «а-а-апчхи!»
  else if (idx == 38) {
    queueSynthTone(420, 720, 210, 0);
    queueSynthTone(0, 0, 70, 0);
    queueSynthTone(1480, 480, 240, 2);
  }
  // 4. Удивление, испуг, шок (13, 14, 45) -> «о-о-о! вау!»
  else if (idx == 13 || idx == 14 || idx == 45) {
    queueSynthTone(500, 1420, 260, 0);
    queueSynthTone(0, 0, 30, 0);
    queueSynthTone(1380, 1150, 160, 0);
  }
  // 5. Зевок и дремота (4, 5, 21) -> долгий мягкий «у-у-уа-а-а...»
  else if (idx == 4 || idx == 5 || idx == 21) {
    queueSynthTone(480, 660, 280, 0);
    queueSynthTone(660, 290, 420, 0);
  }
  // 6. Плач и сильная грусть (18, 19, 20, 22, 39) -> жалобное «мяу-у-у...»
  else if ((idx >= 18 && idx <= 22) || idx == 39) {
    queueSynthTone(640, 460, 230, 0);
    queueSynthTone(0, 0, 40, 0);
    queueSynthTone(460, 280, 340, 0);
  }
  // 7. Злость, ворчание, обида (23..27, 48) -> сердитое «р-р-мяу!»
  else if ((idx >= 23 && idx <= 27) || idx == 48) {
    queueSynthTone(340, 230, 210, 2);
    queueSynthTone(0, 0, 45, 0);
    queueSynthTone(430, 250, 260, 2);
  }
  // 8. Болезнь, озноб, головокружение (41, 43) -> дрожащее «уи-уи-у...»
  else if (idx == 41 || idx == 43) {
    queueSynthTone(540, 700, 140, 0);
    queueSynthTone(700, 470, 140, 0);
    queueSynthTone(470, 640, 170, 0);
  }
  // 9. Смешные рожицы, язык, надутые щёки (28..32, 34..37) -> игривое «бип-буп!»
  else if (idx >= 28 && idx <= 37) {
    queueSynthTone(720, 1100, 140, 2);
    queueSynthTone(0, 0, 40, 0);
    queueSynthTone(1180, 760, 180, 2);
  }
  // 10. Остальные спокойные и любопытные эмоции -> дружелюбное певучее «мяу-у!»
  else {
    queueSynthTone(560, 860, 170, 1);
    queueSynthTone(860, 1020, 210, 1);
  }
}

void playR2D2Sound() { playKawaiiEmotionVoice(14); }
void playBatmanMelody() { playSecretMelody(); }
void playPiratesMelody() { playHappySound(); }
void playPacmanMelody() { playHappySound(); }
void playTetrisMelody() { playHappySound(); }
void playMarioMelody() { playLevelUpMelody(); }
void playImperialMarch() { playSecretMelody(); }
void playHarryPotter() { playSecretMelody(); }
void playKuznechik() { playHappySound(); }
void playYolochka() { playHappySound(); }
void playNokiaTune() { playHappySound(); }
void playRandomMelody() { playHappySound(); }
// =========================================================================
// КОНЕЦ БЛОКА 3Б ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 4 ИЗ 25: 10 ХАРАКТЕРОВ (100 ГЛАЗ/МОРДОЧЕК) И 23 ЭКРАНА
// =========================================================================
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

// 0..99: 100 уникальных форм глаз и мордочек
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

  // 8: Волшебник (80..89)
  EYE_NIN_MASK = 80, EYE_NIN_SHARINGAN = 81, EYE_NIN_STEALTH = 82, EYE_NIN_FIRE = 83, EYE_NIN_SHURIKEN = 84,
  EYE_NIN_SHADOW = 85, EYE_NIN_FOCUS = 86, EYE_NIN_SENSEI = 87, EYE_NIN_LIGHTNING = 88, EYE_NIN_VICTORY = 89,

  // 9: Космик (90..99)
  EYE_SPC_HELMET = 90, EYE_SPC_ALIEN = 91, EYE_SPC_SATURN = 92, EYE_SPC_COMET = 93, EYE_SPC_GALAXY = 94,
  EYE_SPC_UFO = 95, EYE_SPC_CONSTELL = 96, EYE_SPC_SOLAR = 97, EYE_SPC_BLACKHOLE = 98, EYE_SPC_STARSHIP = 99,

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
  "Кот-Батон", "Учёный", "Хулиган", "Мечтатель", "Робот", "Принцесса", "Мультяшка", "Аниме", "Волшебник", "Космик"
};
// =========================================================================
// КОНЕЦ БЛОКА 4 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 5 ИЗ 25: ФИЗИКА ГЛАЗ (160x128), ЯРКОСТЬ И ПАМЯТЬ NVS
// =========================================================================
const uint16_t personalityColors[TOTAL_CHARS] = {
  C_EYE_CYAN, C_EYE_GOLD, C_RED, C_PINK, C_CYAN, 0xF8B2, C_YELLOW, 0xF81F, C_RED, C_GREEN
};

const float EYE_BASE_W   = 34.0f;
const float EYE_BASE_H   = 40.0f;
const int   EYE_SPACING  = 40;
const int   EYE_CENTER_Y = 48;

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

int birthYear = 0;
int birthMonth = 0;
int birthDay = 0;

Preferences prefs;

void saveBirthSettings() {
  prefs.begin("kotbaton", false);
  prefs.putInt("b_year", birthYear);
  prefs.putInt("b_month", birthMonth);
  prefs.putInt("b_day", birthDay);
  prefs.end();
}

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
  birthYear              = prefs.getInt("b_year", 0);
  birthMonth             = prefs.getInt("b_month", 0);
  birthDay               = prefs.getInt("b_day", 0);
  radioVolume            = prefs.getInt("radVol", 14);
  currentRadioIndex      = prefs.getInt("radIdx", 3);  // [v6] по умолчанию Ретро FM
  alarmEnabled           = prefs.getBool("alarm_en", false);
  alarmHour              = constrain(prefs.getInt("alarm_h", 7), 0, 23);
  alarmMinute            = constrain(prefs.getInt("alarm_m", 30), 0, 59);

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

  if (cityName.isEmpty()) cityName = "Магнитогорск";
  if (tzString.isEmpty()) tzString = "YEKT-5";
  if (currentPersonality < 0 || currentPersonality >= TOTAL_CHARS) currentPersonality = 0;
  if (currentSubMood < 0 || currentSubMood > 9) currentSubMood = 0;
  if (currentThemeIndex < 0 || currentThemeIndex > 8) currentThemeIndex = 0;
  if (autoScreenIntervalSec < 5) autoScreenIntervalSec = 10;
  radioVolume = constrain(radioVolume, 0, 21);
  currentRadioIndex = constrain(currentRadioIndex, 0, TOTAL_RADIO_STATIONS - 1);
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
  prefs.putInt("radVol", radioVolume);
  prefs.putInt("radIdx", currentRadioIndex);
  prefs.putBool("alarm_en", alarmEnabled);
  prefs.putInt("alarm_h", alarmHour);
  prefs.putInt("alarm_m", alarmMinute);
  prefs.end();
}

bool highBrightness = true;

void setScreenBrightness(bool isHigh) {
  if (isHigh && isSilentNightTime()) isHigh = false;
  highBrightness = isHigh;
  ledcWrite(2, highBrightness ? 255 : 14);
}
// =========================================================================
// КОНЕЦ БЛОКА 5 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 6.1 ИЗ 25: ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ И КОТ-БАТОН (0..6) [160x128]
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
    int x1 = cx + cosf(a1) * r, y1 = cy + sinf(a1) * r;
    int x2 = cx + cosf(a2) * (r * 0.42f), y2 = cy + sinf(a2) * (r * 0.42f);
    int x3 = cx + cosf(a3) * r, y3 = cy + sinf(a3) * r;
    display.fillTriangle(cx, cy, x1, y1, x2, y2, col);
    display.fillTriangle(cx, cy, x2, y2, x3, y3, col);
  }
}

void drawCatMuzzle(int cx, int cy, uint16_t col, bool whiskers = true) {
  display.fillTriangle(cx - 5, cy - 3, cx + 5, cy - 3, cx, cy + 2, C_PINK);
  display.drawFastVLine(cx, cy + 2, 4, C_WHITE);
  display.drawCircle(cx - 6, cy + 6, 5, C_WHITE);
  display.drawCircle(cx + 6, cy + 6, 5, C_WHITE);
  display.fillRect(cx - 13, cy, 26, 6, C_BG);
  if (whiskers) {
    int wWave = (int)(sinf(millis() / 380.0f) * 2.0f);
    display.drawLine(24, cy - 1, 4, cy - 5 + wWave, col);
    display.drawLine(24, cy + 3, 4, cy + 6 - wWave, col);
    display.drawLine(136, cy - 1, 156, cy - 5 + wWave, col);
    display.drawLine(136, cy + 3, 156, cy + 6 - wWave, col);
  }
}

void drawEyelashes(int cx, int cy, int rx, int ry, bool isLeft, uint16_t col) {
  int dir = isLeft ? -1 : 1;
  for (int k = 0; k < 3; k++) {
    int bx = cx + dir * (rx - 3 - k * 5);
    int by = cy - ry + 3 + k;
    display.drawLine(bx, by, bx + dir * 7, by - 6, col);
    display.drawLine(bx + 1, by, bx + dir * 8, by - 6, col);
  }
}

bool drawSpecialEyesPairPart1(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  (void)col;
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 0: КОТ-БАТОН (0..6) =================
  if (shape == EYE_CAT_NORMAL) {
    display.fillRoundRect(lx - 24, ly - 24, 48, 46, 17, C_GREEN);
    display.fillRoundRect(rx - 24, ry - 24, 48, 46, 17, C_GREEN);
    display.drawRoundRect(lx - 24, ly - 24, 48, 46, 17, C_YELLOW);
    display.drawRoundRect(rx - 24, ry - 24, 48, 46, 17, C_YELLOW);
    display.fillRoundRect(lx - 7 + px, ly - 16 + py, 14, 32, 7, C_BG);
    display.fillRoundRect(rx - 7 + px, ry - 16 + py, 14, 32, 7, C_BG);
    display.fillCircle(lx - 8 + px, ly - 8 + py, 4, C_WHITE);
    display.fillCircle(rx - 8 + px, ry - 8 + py, 4, C_WHITE);
    drawCatMuzzle(80, 104, C_CYAN, true);
    return true;
  }
  if (shape == EYE_CAT_PURR) {
    int bounce = (int)(sinf(t / 220.0f) * 2.0f);
    for (int i = -2; i <= 2; i++) {
      display.drawCircle(lx, ly + 8 + i + bounce, 22, C_YELLOW);
      display.drawCircle(rx, ry + 8 + i + bounce, 22, C_YELLOW);
    }
    display.fillRect(0, ly + 9 + bounce, 160, 28, C_BG);
    display.fillEllipse(20, 86, 10, 4, C_PINK);
    display.fillEllipse(140, 86, 10, 4, C_PINK);
    drawCatMuzzle(80, 104 + bounce, C_ORANGE, true);
    return true;
  }
  if (shape == EYE_CAT_BLINK_WINK) {
    display.fillRoundRect(lx - 24, ly - 23, 48, 44, 17, C_CYAN);
    display.fillCircle(lx + px, ly + py, 12, C_BG);
    display.fillCircle(lx - 5 + px, ly - 6 + py, 4, C_WHITE);
    int wOff = (int)(sinf(t / 280.0f) * 2.0f);
    display.fillTriangle(rx - 22, ry - 11 + wOff, rx + 22, ry, rx - 22, ry + 11 - wOff, C_YELLOW);
    display.fillTriangle(rx - 22, ry - 5 + wOff, rx + 10, ry, rx - 22, ry + 5 - wOff, C_BG);
    drawCatMuzzle(80, 104, C_PINK, true);
    return true;
  }
  if (shape == EYE_CAT_BIG_PUPIL) {
    int pulse = (int)(sinf(t / 300.0f) * 2.0f);
    display.fillCircle(lx, ly, 23, C_EYE_GOLD);
    display.fillCircle(rx, ry, 23, C_EYE_GOLD);
    display.fillCircle(lx + px, ly + py, 15 + pulse, C_BG);
    display.fillCircle(rx + px, ry + py, 15 + pulse, C_BG);
    display.fillCircle(lx - 7 + px, ly - 7 + py, 5, C_WHITE);
    display.fillCircle(rx - 7 + px, ry - 7 + py, 5, C_WHITE);
    display.fillCircle(lx + 6 + px, ly + 5 + py, 2, C_CYAN);
    display.fillCircle(rx + 6 + px, ry + 5 + py, 2, C_CYAN);
    drawCatMuzzle(80, 104, C_ORANGE, false);
    return true;
  }
  if (shape == EYE_CAT_HAPPY_ARC) {
    int bounce = (int)(sinf(t / 200.0f) * 2.0f);
    for (int tLine = -2; tLine <= 2; tLine++) {
      display.drawLine(lx - 22, ly + 8 + tLine + bounce, lx, ly - 13 + tLine + bounce, C_GREEN);
      display.drawLine(lx, ly - 13 + tLine + bounce, lx + 22, ly + 8 + tLine + bounce, C_GREEN);
      display.drawLine(rx - 22, ry + 8 + tLine + bounce, rx, ry - 13 + tLine + bounce, C_GREEN);
      display.drawLine(rx, ry - 13 + tLine + bounce, rx + 22, ry + 8 + tLine + bounce, C_GREEN);
    }
    display.fillEllipse(20, 86, 10, 4, C_PINK);
    display.fillEllipse(140, 86, 10, 4, C_PINK);
    drawCatMuzzle(80, 104 + bounce, C_YELLOW, true);
    return true;
  }
  if (shape == EYE_CAT_SIDE_GLANCE) {
    int shift = (int)(sinf(t / 650.0f) * 9.0f);
    display.fillRoundRect(lx - 24, ly - 18, 48, 36, 14, C_BLUE);
    display.fillRoundRect(rx - 24, ry - 18, 48, 36, 14, C_BLUE);
    display.fillRect(lx - 26, ly - 20, 52, 10, C_BG);
    display.fillRect(rx - 26, ry - 20, 52, 10, C_BG);
    display.drawFastHLine(lx - 22, ly - 10, 44, C_CYAN);
    display.drawFastHLine(rx - 22, ry - 10, 44, C_CYAN);
    display.fillCircle(lx + shift, ly + 3, 9, C_BG);
    display.fillCircle(rx + shift, ry + 3, 9, C_BG);
    display.fillCircle(lx - 3 + shift, ly, 3, C_WHITE);
    display.fillCircle(rx - 3 + shift, ry, 3, C_WHITE);
    drawCatMuzzle(80, 104, C_CYAN, true);
    return true;
  }
  if (shape == EYE_CAT_HEART_EYES) {
    int hr = 20 + (int)(sinf(t / 220.0f) * 2.0f);
    drawHeartShape(lx, ly - 2, hr, C_RED);
    drawHeartShape(rx, ry - 2, hr, C_RED);
    display.fillCircle(lx - 6, ly - 7, 3, C_WHITE);
    display.fillCircle(rx - 6, ry - 7, 3, C_WHITE);
    display.fillEllipse(20, 86, 10, 4, C_PINK);
    display.fillEllipse(140, 86, 10, 4, C_PINK);
    drawCatMuzzle(80, 104, C_PINK, false);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 6.1 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 6.2 ИЗ 25: КОТ-БАТОН (7..9) И УЧЁНЫЙ (10..16) [160x128]
// =========================================================================
bool drawSpecialEyesPairPart1B(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  if (shape == EYE_CAT_SLEEPY_LID) {
    display.fillRoundRect(lx - 24, ly - 18, 48, 38, 15, C_PURPLE);
    display.fillRoundRect(rx - 24, ry - 18, 48, 38, 15, C_PURPLE);
    display.fillCircle(lx + px, ly + 5, 7, C_BG);
    display.fillCircle(rx + px, ry + 5, 7, C_BG);
    display.fillRect(lx - 26, ly - 20, 52, 20, C_BG);
    display.fillRect(rx - 26, ry - 20, 52, 20, C_BG);
    display.fillRoundRect(lx - 25, ly - 1, 50, 4, 2, C_CYAN);
    display.fillRoundRect(rx - 25, ry - 1, 50, 4, 2, C_CYAN);
    drawCatMuzzle(80, 104, C_LIGHT, true);
    return true;
  }
  if (shape == EYE_CAT_UWU) {
    for (int tLine = -2; tLine <= 2; tLine++) {
      display.drawCircle(lx, ly - 6 + tLine, 17, C_ORANGE);
      display.drawCircle(rx, ry - 6 + tLine, 17, C_ORANGE);
    }
    display.fillRect(0, ly - 26, 160, 21, C_BG);
    display.fillEllipse(20, 86, 10, 4, C_PINK);
    display.fillEllipse(140, 86, 10, 4, C_PINK);
    drawCatMuzzle(80, 104, C_YELLOW, false);
    return true;
  }
  if (shape == EYE_CAT_PLAYFUL) {
    int sr = 6 + (int)(sinf(t / 180.0f) * 2.0f);
    display.fillRoundRect(lx - 24, ly - 23, 48, 44, 17, C_CYAN);
    display.fillRoundRect(rx - 24, ry - 23, 48, 44, 17, C_CYAN);
    display.drawRoundRect(lx - 24, ly - 23, 48, 44, 17, C_BLUE);
    display.drawRoundRect(rx - 24, ry - 23, 48, 44, 17, C_BLUE);
    display.fillCircle(lx + px, ly + py, 13, C_BG);
    display.fillCircle(rx + px, ry + py, 13, C_BG);
    drawStarShape(lx - 3 + px, ly - 3 + py, sr, C_YELLOW);
    drawStarShape(rx - 3 + px, ry - 3 + py, sr, C_YELLOW);
    drawCatMuzzle(80, 104, C_GREEN, true);
    return true;
  }

  // ================= 1: УЧЁНЫЙ — ВЕЛИКИЕ УМЫ (10..16) =================
  if (shape == EYE_SCI_GLASSES) {
    // №10: АЛЬБЕРТ ЭЙНШТЕЙН
    int hairWave = (int)(sinf(t / 280.0f) * 2.0f);
    for (int i = 0; i < 4; i++) {
      display.fillCircle(12 + i * 3, 28 + i * 9 + hairWave, 8, C_WHITE);
      display.fillCircle(148 - i * 3, 28 + i * 9 - hairWave, 8, C_WHITE);
    }
    display.fillRoundRect(lx - 17, ly - 26, 34, 4, 2, C_WHITE);
    display.fillRoundRect(rx - 17, ry - 26, 34, 4, 2, C_WHITE);
    display.fillCircle(lx, ly, 19, C_WHITE);
    display.fillCircle(rx, ry, 19, C_WHITE);
    display.fillCircle(lx + px, ly + py, 10, C_BLUE);
    display.fillCircle(rx + px, ry + py, 10, C_BLUE);
    display.fillCircle(lx + px, ly + py, 5, C_BG);
    display.fillCircle(rx + px, ry + py, 5, C_BG);
    display.fillCircle(lx - 3 + px, ly - 3 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 3 + py, 3, C_WHITE);
    int wag = (int)(sinf(t / 170.0f) * 4.0f);
    display.fillRoundRect(66 + wag, 102, 28, 22, 11, C_PINK);
    display.drawFastVLine(80 + wag, 105, 16, C_RED);
    int stacheW = (int)(sinf(t / 220.0f) * 1.5f);
    display.fillTriangle(80, 92, 44, 104 + stacheW, 79, 104, C_WHITE);
    display.fillTriangle(80, 92, 116, 104 - stacheW, 81, 104, C_WHITE);
    return true;
  }
  if (shape == EYE_SCI_MONOCLE) {
    // №11: НИКОЛА ТЕСЛА
    display.fillRect(5, 30, 9, 42, C_GRAY);
    display.fillRect(146, 30, 9, 42, C_GRAY);
    for (int c = 0; c < 5; c++) {
      display.drawFastHLine(4, 33 + c * 8, 11, C_ORANGE);
      display.drawFastHLine(145, 33 + c * 8, 11, C_ORANGE);
    }
    int spark = ((t / 90) % 2 == 0) ? 1 : -1;
    display.drawLine(14, 34, 26, 26 + spark * 4, C_CYAN);
    display.drawLine(26, 26 + spark * 4, 38, 33 - spark * 3, C_WHITE);
    display.drawLine(146, 34, 134, 26 - spark * 4, C_CYAN);
    display.drawLine(134, 26 - spark * 4, 122, 33 + spark * 3, C_WHITE);
    display.fillRoundRect(lx - 20, ly - 15, 40, 30, 12, C_CYAN);
    display.fillRoundRect(rx - 20, ry - 15, 40, 30, 12, C_CYAN);
    display.fillCircle(lx + px, ly + py, 9, C_BLUE);
    display.fillCircle(rx + px, ry + py, 9, C_BLUE);
    display.fillCircle(lx + px, ly + py, 4, C_BG);
    display.fillCircle(rx + px, ry + py, 4, C_BG);
    display.fillCircle(lx - 3 + px, ly - 3 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 3 + py, 3, C_WHITE);
    display.fillTriangle(80, 98, 56, 105, 80, 105, C_LIGHT);
    display.fillTriangle(80, 98, 104, 105, 80, 105, C_LIGHT);
    display.drawCircle(53, 102, 3, C_LIGHT);
    display.drawCircle(107, 102, 3, C_LIGHT);
    return true;
  }
  if (shape == EYE_SCI_SCANNER) {
    // №12: МАРИЯ СКЛОДОВСКАЯ-КЮРИ
    display.drawRoundRect(lx - 23, ly - 19, 46, 38, 10, C_CYAN);
    display.drawRoundRect(rx - 23, ry - 19, 46, 38, 10, C_CYAN);
    display.fillRect(63, ly - 2, 34, 4, C_CYAN);
    display.fillCircle(lx, ly, 15, C_GREEN);
    display.fillCircle(rx, ry, 15, C_GREEN);
    display.fillCircle(lx + px, ly + py, 8, C_BG);
    display.fillCircle(rx + px, ry + py, 8, C_BG);
    display.fillCircle(lx - 3 + px, ly - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 4 + py, 3, C_WHITE);
    display.fillCircle(lx + 4 + px, ly + 3 + py, 2, C_YELLOW);
    display.fillCircle(rx + 4 + px, ry + 3 + py, 2, C_YELLOW);
    display.fillEllipse(20, 86, 9, 4, C_PINK);
    display.fillEllipse(140, 86, 9, 4, C_PINK);
    display.drawCircle(80, 102, 9, C_PINK);
    display.fillRect(68, 92, 24, 10, C_BG);
    return true;
  }
  if (shape == EYE_SCI_SQUINT_THINK) {
    // №13: ИСААК НЬЮТОН
    for (int k = 0; k < 4; k++) {
      display.fillCircle(11, 38 + k * 12, 7, C_LIGHT);
      display.fillCircle(149, 38 + k * 12, 7, C_LIGHT);
    }
    display.fillCircle(lx, ly, 19, C_EYE_GOLD);
    display.fillCircle(rx, ry, 19, C_EYE_GOLD);
    display.fillCircle(lx, ly - 6, 9, C_BG);
    display.fillCircle(rx, ry - 6, 9, C_BG);
    display.fillCircle(lx - 3, ly - 9, 3, C_WHITE);
    display.fillCircle(rx - 3, ry - 9, 3, C_WHITE);
    uint32_t cycle = t % 2400UL;
    int appleY = (cycle < 1100UL) ? (6 + (int)((cycle * 24UL) / 1100UL)) : (30 - (int)(((cycle - 1100UL) * 8UL) / 1300UL));
    display.fillCircle(80, appleY, 6, C_RED);
    display.fillRect(79, appleY - 8, 2, 4, C_GREEN);
    if (cycle >= 1000UL && cycle <= 1450UL) {
      drawStarShape(65, 22, 4, C_YELLOW);
      drawStarShape(95, 22, 4, C_YELLOW);
    }
    display.drawCircle(80, 104, 8, C_WHITE);
    display.fillRect(69, 95, 22, 9, C_BG);
    return true;
  }
  if (shape == EYE_SCI_BINARY) {
    // №14: СТИВЕН ХОКИНГ
    for (int r = 21; r <= 22; r++) {
      display.drawCircle(lx, ly, r, C_LIGHT);
      display.drawCircle(rx, ry, r, C_LIGHT);
    }
    display.fillRect(62, ly - 2, 36, 4, C_LIGHT);
    display.fillCircle(lx, ly, 16, C_BLUE);
    display.fillCircle(rx, ry, 16, C_BLUE);
    display.drawCircle(lx, ly, 11, C_ORANGE);
    display.drawCircle(rx, ry, 11, C_ORANGE);
    display.fillCircle(lx + px, ly + py, 7, C_BG);
    display.fillCircle(rx + px, ry + py, 7, C_BG);
    display.fillCircle(lx - 3 + px, ly - 3 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 3 + py, 3, C_WHITE);
    display.drawLine(64, 105, 84, 107, C_CYAN);
    display.drawLine(84, 107, 96, 101, C_CYAN);
    return true;
  }
  if (shape == EYE_SCI_EUREKA) {
    // №15: ЛЕОНАРДО ДА ВИНЧИ
    float gearAng = t / 300.0f;
    for (int g = 0; g < 6; g++) {
      float a = gearAng + g * 1.047f;
      display.fillCircle(18 + (int)(cosf(a) * 9), 20 + (int)(sinf(a) * 9), 2, C_EYE_GOLD);
      display.fillCircle(142 + (int)(cosf(-a) * 9), 20 + (int)(sinf(-a) * 9), 2, C_EYE_GOLD);
    }
    display.drawCircle(18, 20, 7, C_ORANGE);
    display.drawCircle(142, 20, 7, C_ORANGE);
    display.fillRoundRect(lx - 19, ly - 22, 38, 4, 2, C_WHITE);
    display.fillRoundRect(rx - 19, ry - 22, 38, 4, 2, C_WHITE);
    display.fillRoundRect(lx - 20, ly - 16, 40, 32, 12, C_EYE_GOLD);
    display.fillRoundRect(rx - 20, ry - 16, 40, 32, 12, C_EYE_GOLD);
    display.fillCircle(lx + px, ly + py, 9, C_BG);
    display.fillCircle(rx + px, ry + py, 9, C_BG);
    display.fillCircle(lx - 3 + px, ly - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 4 + py, 3, C_WHITE);
    display.fillTriangle(52, 92, 108, 92, 80, 125, C_WHITE);
    display.fillTriangle(60, 92, 100, 92, 80, 114, C_LIGHT);
    return true;
  }
  if (shape == EYE_SCI_CALCULATE) {
    // №16: ДМИТРИЙ МЕНДЕЛЕЕВ
    const char* elems[4] = { "H", "O", "Fe", "Au" };
    uint16_t elCols[4] = { C_CYAN, C_GREEN, C_ORANGE, C_YELLOW };
    int idx = (t / 700) % 4;
    display.drawRect(8, 10, 22, 17, elCols[idx]);
    display.setTextSize(1); display.setTextColor(elCols[idx]);
    display.setCursor(12, 15); display.print(elems[idx]);
    int idx2 = (idx + 2) % 4;
    display.drawRect(130, 10, 22, 17, elCols[idx2]);
    display.setTextColor(elCols[idx2]);
    display.setCursor(134, 15); display.print(elems[idx2]);
    display.fillCircle(lx, ly, 18, C_CYAN);
    display.fillCircle(rx, ry, 18, C_CYAN);
    display.drawCircle(lx, ly, 20, C_YELLOW);
    display.drawCircle(rx, ry, 20, C_YELLOW);
    display.fillRect(60, ly - 2, 40, 4, C_YELLOW);
    display.fillCircle(lx + px, ly + py, 8, C_BG);
    display.fillCircle(rx + px, ry + py, 8, C_BG);
    display.fillCircle(lx - 3 + px, ly - 3 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 3 + py, 3, C_WHITE);
    display.fillTriangle(48, 90, 112, 90, 80, 125, C_LIGHT);
    display.fillTriangle(58, 90, 102, 90, 80, 102, C_WHITE);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 6.2 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 7.1 ИЗ 25: УЧЁНЫЙ (17..19) И ХУЛИГАН (20..23) [160x128]
// =========================================================================
bool drawSpecialEyesPairPart2(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  (void)col;
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 1: УЧЁНЫЙ — ВЕЛИКИЕ УМЫ (17..19) =================
  if (shape == EYE_SCI_RETICLE) {
    // №17: АЛАН ТЬЮРИНГ
    display.drawRoundRect(lx - 22, ly - 18, 44, 36, 9, C_GREEN);
    display.drawRoundRect(rx - 22, ry - 18, 44, 36, 9, C_GREEN);
    display.fillRect(62, ly - 2, 36, 4, C_GREEN);

    display.fillCircle(lx, ly, 15, C_CYAN);
    display.fillCircle(rx, ry, 15, C_CYAN);
    display.fillCircle(lx + px, ly + py, 8, C_BG);
    display.fillCircle(rx + px, ry + py, 8, C_BG);
    display.fillCircle(lx - 3 + px, ly - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 4 + py, 3, C_WHITE);

    bool flip = ((t / 350) % 2 == 0);
    display.setTextSize(1);
    display.setTextColor(C_GREEN);
    display.setCursor(lx + 5, ly - 13); display.print(flip ? "1" : "0");
    display.setCursor(rx + 5, ry - 13); display.print(flip ? "0" : "1");

    for (int dx = -18; dx <= 18; dx += 9) {
      int dy = (dx * dx) / 65;
      display.fillRect(80 + dx - 2, 108 - dy, 5, 4, C_GREEN);
    }
    return true;
  }
  if (shape == EYE_SCI_WISE_BROW) {
    // №18: ГАЛИЛЕО ГАЛИЛЕЙ
    display.fillRoundRect(lx - 21, ly - 9, 42, 18, 8, C_EYE_GOLD);
    display.fillCircle(lx + px, ly, 7, C_BG);
    display.fillCircle(lx - 2 + px, ly - 3, 2, C_WHITE);
    display.fillRect(lx - 21, ly - 16, 42, 4, C_WHITE);

    int tilt = (int)(sinf(t / 400.0f) * 2.0f);
    display.fillRoundRect(rx - 19, ry - 14 + tilt, 38, 28, 10, C_ORANGE);
    display.drawRoundRect(rx - 20, ry - 15 + tilt, 40, 30, 11, C_YELLOW);
    display.fillCircle(rx, ry + tilt, 11, C_BLUE);
    display.fillCircle(rx, ry + tilt, 5, C_YELLOW);
    display.drawEllipse(rx, ry + tilt, 10, 2 + (tilt / 2), C_WHITE);

    display.fillTriangle(58, 96, 102, 96, 80, 124, C_LIGHT);
    display.drawCircle(80, 100, 7, C_BG);
    return true;
  }
  if (shape == EYE_SCI_NERD_SQUARE) {
    // №19: КОТ ШРЁДИНГЕРА
    bool quantumState = ((t / 900) % 2 == 0);
    int bob = (int)(sinf(t / 280.0f) * 2.0f);

    if (quantumState) {
      display.fillTriangle(20, 26 + bob, 32, 5 + bob, 54, 22 + bob, C_ORANGE);
      display.fillTriangle(140, 26 + bob, 128, 5 + bob, 106, 22 + bob, C_ORANGE);
      display.fillRoundRect(lx - 22, ly - 20 + bob, 44, 42, 15, C_GREEN);
      display.fillRoundRect(rx - 22, ry - 20 + bob, 44, 42, 15, C_GREEN);
      display.fillRoundRect(lx - 6 + px, ly - 12 + py + bob, 12, 26, 6, C_BG);
      display.fillRoundRect(rx - 6 + px, ry - 12 + py + bob, 12, 26, 6, C_BG);
      display.fillCircle(lx - 6 + px, ly - 6 + py + bob, 3, C_WHITE);
      display.fillCircle(rx - 6 + px, ry - 6 + py + bob, 3, C_WHITE);
      drawCatMuzzle(80, 104 + bob, C_CYAN, true);
    } else {
      display.drawTriangle(20, 26 - bob, 32, 5 - bob, 54, 22 - bob, C_PURPLE);
      display.drawTriangle(140, 26 - bob, 128, 5 - bob, 106, 22 - bob, C_PURPLE);
      display.drawRoundRect(lx - 22, ly - 20 - bob, 44, 42, 15, C_CYAN);
      display.drawRoundRect(rx - 22, ry - 20 - bob, 44, 42, 15, C_CYAN);
      display.fillCircle(lx + px, ly + py - bob, 10, C_PURPLE);
      display.fillCircle(rx + px, ry + py - bob, 10, C_PURPLE);
      display.fillCircle(lx + px, ly + py - bob, 5, C_BG);
      display.fillCircle(rx + px, ry + py - bob, 5, C_BG);
      display.fillCircle(lx - 3 + px, ly - 4 + py - bob, 3, C_WHITE);
      display.fillCircle(rx - 3 + px, ry - 4 + py - bob, 3, C_WHITE);
      drawCatMuzzle(80, 104 - bob, C_PURPLE, false);

      display.drawFastVLine(80, 10 - bob, 14, C_YELLOW);
      display.drawFastHLine(76, 23 - bob, 8, C_YELLOW);
      display.drawCircle(80, 16 - bob, 5, C_YELLOW);
      display.fillRect(73, 9 - bob, 14, 6, C_BG);
      display.drawFastVLine(80, 10 - bob, 7, C_YELLOW);
    }
    return true;
  }

  // ================= 2: ХУЛИГАН (20..23) =================
  if (shape == EYE_HUL_SMIRK) {
    // №20: Безудержный хохот
    int shake = (int)(sinf(t / 70.0f) * 2.0f);
    display.drawLine(lx - 18, ly - 20 + shake, lx + 12, ly - 12 + shake, C_ORANGE);
    display.drawLine(rx + 18, ry - 20 - shake, rx - 12, ry - 12 - shake, C_ORANGE);
    for (int k = -3; k <= 3; k++) {
      display.drawLine(lx - 20, ly - 13 + k + shake, lx + 16, ly + k + shake, C_YELLOW);
      display.drawLine(lx + 16, ly + k + shake, lx - 20, ly + 13 + k + shake, C_YELLOW);
      display.drawLine(rx + 20, ry - 13 + k - shake, rx - 16, ry + k - shake, C_YELLOW);
      display.drawLine(rx - 16, ry + k - shake, rx + 20, ry + 13 + k - shake, C_YELLOW);
    }
    int tearDrop = (t / 35) % 16;
    display.fillCircle(14 - tearDrop / 2, ly + 6 + tearDrop, 4, C_CYAN);
    display.fillCircle(146 + tearDrop / 2, ry + 6 + tearDrop, 4, C_CYAN);
    display.fillRoundRect(48, 92 + shake, 64, 24, 12, C_RED);
    display.fillRect(48, 89 + shake, 64, 9, C_BG);
    display.fillEllipse(80, 110 + shake, 16, 5, C_PINK);
    return true;
  }
  if (shape == EYE_HUL_ANGRY_V) {
    // №21: Грозный злюка
    int shake = (int)(sinf(t / 90.0f) * 2.0f);
    display.fillRoundRect(lx - 23 + shake, ly - 21, 46, 38, 12, C_RED);
    display.fillRoundRect(rx - 23 + shake, ry - 21, 46, 38, 12, C_RED);
    display.fillTriangle(lx - 26, ly - 23, lx + 26, ly - 23, lx + 26, ly + 3, C_BG);
    display.fillTriangle(rx - 26, ry - 23, rx + 26, ry - 23, rx - 26, ry + 3, C_BG);
    display.fillCircle(lx + px + shake, ly + 5 + py, 8, C_YELLOW);
    display.fillCircle(rx + px + shake, ry + 5 + py, 8, C_YELLOW);
    display.fillCircle(lx - 2 + px + shake, ly + 2 + py, 3, C_WHITE);
    display.fillCircle(rx - 2 + px + shake, ry + 2 + py, 3, C_WHITE);
    display.fillRoundRect(50, 98, 60, 15, 6, C_WHITE);
    display.drawFastHLine(52, 105, 56, C_BG);
    for (int tx = 58; tx <= 100; tx += 10) display.drawFastVLine(tx, 98, 15, C_BG);
    return true;
  }
  if (shape == EYE_HUL_WINK_GRIN) {
    // №22: Дерзкий подмигиватель с языком
    display.fillCircle(lx, ly, 21, C_ORANGE);
    display.fillCircle(lx + px, ly + py, 9, C_BG);
    display.fillCircle(lx - 3 + px, ly - 4 + py, 3, C_WHITE);
    display.fillTriangle(rx - 21, ry - 12, rx + 21, ry, rx - 21, ry + 12, C_YELLOW);
    display.fillTriangle(rx - 21, ry - 6, rx + 10, ry, rx - 21, ry + 6, C_BG);
    int wag = (int)(sinf(t / 160.0f) * 5.0f);
    display.fillRoundRect(52, 93, 56, 9, 4, C_RED);
    display.fillRoundRect(67 + wag, 97, 26, 24, 11, C_PINK);
    display.drawFastVLine(80 + wag, 99, 17, C_RED);
    return true;
  }
  if (shape == EYE_HUL_SUNGLASSES) {
    // №23: Стильные тёмные очки
    display.fillRoundRect(6, ly - 19, 68, 36, 7, 0x0844);
    display.fillRoundRect(86, ry - 19, 68, 36, 7, 0x0844);
    display.fillCircle(lx + px / 2, ly + py / 2, 10, C_BLUE);
    display.fillCircle(rx + px / 2, ry + py / 2, 10, C_BLUE);
    display.fillCircle(lx + px / 2, ly + py / 2, 5, C_BG);
    display.fillCircle(rx + px / 2, ry + py / 2, 5, C_BG);
    display.drawRoundRect(6, ly - 19, 68, 36, 7, C_YELLOW);
    display.drawRoundRect(86, ry - 19, 68, 36, 7, C_YELLOW);
    display.fillRect(72, ly - 13, 16, 7, C_YELLOW);
    int glint = (int)((t / 25) % 40);
    display.fillRect(14 + glint / 2, ly - 13, 7, 22, C_CYAN);
    display.fillRect(94 + glint / 2, ry - 13, 7, 22, C_CYAN);
    display.drawLine(56, 105, 88, 108, C_YELLOW);
    display.drawLine(88, 108, 108, 99, C_YELLOW);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 7.1 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 7.2 ИЗ 25: ХУЛИГАН — 6 ОЗОРНЫХ ОБРАЗОВ (24..29) [160x128]
// =========================================================================
bool drawSpecialEyesPairPart2B(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  if (shape == EYE_HUL_DEVIL) {
    // №24: Чертёнок
    int hPulse = (int)(sinf(t / 260.0f) * 2.0f);
    display.fillTriangle(lx - 18, ly - 18, lx - 7, ly - 38 - hPulse, lx + 4, ly - 18, C_RED);
    display.fillTriangle(rx - 4, ry - 18, rx + 7, ry - 38 - hPulse, rx + 18, ry - 18, C_RED);
    display.fillRoundRect(lx - 22, ly - 17, 44, 36, 13, C_ORANGE);
    display.fillRoundRect(rx - 22, ry - 17, 44, 36, 13, C_ORANGE);
    display.fillTriangle(lx - 24, ly - 19, lx + 24, ly - 19, lx + 24, ly - 6, C_BG);
    display.fillTriangle(rx - 24, ry - 19, rx + 24, ry - 19, rx - 24, ry - 6, C_BG);
    display.fillCircle(lx + px, ly + 4 + py, 9, C_RED);
    display.fillCircle(rx + px, ry + 4 + py, 9, C_RED);
    display.fillCircle(lx + px, ly + 4 + py, 4, C_BG);
    display.fillCircle(rx + px, ry + 4 + py, 4, C_BG);
    display.fillCircle(lx - 3 + px, ly + 1 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry + 1 + py, 3, C_WHITE);
    display.drawLine(56, 102, 80, 109, C_RED);
    display.drawLine(80, 109, 104, 102, C_RED);
    display.fillTriangle(62, 104, 68, 106, 65, 112, C_WHITE);
    display.fillTriangle(92, 106, 98, 104, 95, 112, C_WHITE);
    return true;
  }
  if (shape == EYE_HUL_SUSPICIOUS) {
    // №25: Подозрительный прищур
    int scan = (int)(sinf(t / 500.0f) * 10.0f);
    display.fillRoundRect(lx - 23, ly - 12, 46, 22, 8, C_YELLOW);
    display.fillRoundRect(rx - 23, ry - 12, 46, 22, 8, C_YELLOW);
    display.fillCircle(lx + scan, ly, 8, C_BG);
    display.fillCircle(rx + scan, ry, 8, C_BG);
    display.fillCircle(lx - 3 + scan, ly - 3, 3, C_WHITE);
    display.fillCircle(rx - 3 + scan, ry - 3, 3, C_WHITE);
    display.fillRect(lx - 24, ly - 14, 48, 7, C_BG);
    display.fillRect(rx - 24, ry - 14, 48, 7, C_BG);
    display.fillRect(lx - 24, ly + 6, 48, 6, C_BG);
    display.fillRect(rx - 24, ry + 6, 48, 6, C_BG);
    display.drawFastHLine(lx - 22, ly - 7, 44, C_ORANGE);
    display.drawFastHLine(rx - 22, ry - 7, 44, C_ORANGE);
    display.drawLine(60, 106, 86, 106, C_ORANGE);
    display.drawLine(86, 106, 102, 101, C_ORANGE);
    return true;
  }
  if (shape == EYE_HUL_CRAZY) {
    // №26: Безумный взгляд
    int p1 = (int)(sinf(t / 140.0f) * 3.0f);
    float spin = t / 120.0f;
    display.fillCircle(lx, ly - 2, 22 + p1, C_YELLOW);
    display.fillCircle(rx, ry + 2, 17 - p1, C_CYAN);
    display.drawCircle(lx, ly - 2, 15, C_ORANGE);
    display.drawCircle(rx, ry + 2, 11, C_BLUE);
    int z1x = lx + (int)(cosf(spin) * 6), z1y = ly - 2 + (int)(sinf(spin) * 6);
    int z2x = rx - (int)(cosf(spin) * 4), z2y = ry + 2 - (int)(sinf(spin) * 4);
    display.fillCircle(z1x, z1y, 7, C_BG);
    display.fillCircle(z2x, z2y, 5, C_BG);
    display.fillCircle(z1x - 2, z1y - 2, 2, C_WHITE);
    display.fillCircle(z2x - 2, z2y - 2, 2, C_WHITE);
    display.fillRoundRect(38, 97, 84, 20, 9, C_WHITE);
    display.drawRoundRect(38, 97, 84, 20, 9, C_RED);
    for (int zx = 45; zx <= 108; zx += 13) {
      display.drawLine(zx, 98, zx + 6, 116, C_BG);
      display.drawLine(zx + 6, 116, zx + 13, 98, C_BG);
    }
    return true;
  }
  if (shape == EYE_HUL_CROSS_EYE) {
    // №27: Смешное косоглазие
    int wobble = (int)(sinf(t / 280.0f) * 2.0f);
    display.fillCircle(lx, ly, 21, C_ORANGE);
    display.fillCircle(rx, ry, 21, C_YELLOW);
    display.fillCircle(lx + 9, ly + 2 + wobble, 9, C_BG);
    display.fillCircle(rx - 9, ry + 2 - wobble, 9, C_BG);
    display.fillCircle(lx + 6, ly - 1 + wobble, 3, C_WHITE);
    display.fillCircle(rx - 12, ry - 1 - wobble, 3, C_WHITE);
    display.fillRoundRect(68, 99, 24, 17, 8, C_PINK);
    display.drawFastVLine(80, 101, 12, C_RED);
    return true;
  }
  if (shape == EYE_HUL_LASER) {
    // №28: Лазерный взгляд
    int beamW = (int)(sinf(t / 80.0f) * 4.0f);
    display.fillRoundRect(lx - 22, ly - 14, 44, 28, 10, C_RED);
    display.fillRoundRect(rx - 22, ry - 14, 44, 28, 10, C_RED);
    display.drawLine(lx - 20, ly - 19, lx + 15, ly - 13, C_YELLOW);
    display.drawLine(rx + 20, ry - 19, rx - 15, ry - 13, C_YELLOW);
    display.fillCircle(lx, ly, 10, C_ORANGE);
    display.fillCircle(rx, ry, 10, C_ORANGE);
    display.fillCircle(lx, ly, 5, C_YELLOW);
    display.fillCircle(rx, ry, 5, C_YELLOW);
    display.fillTriangle(lx - 6, ly + 2, lx + 6, ly + 2, lx - 24 - beamW, 127, C_RED);
    display.fillTriangle(rx - 6, ry + 2, rx + 6, ry + 2, rx + 24 + beamW, 127, C_RED);
    display.fillTriangle(lx - 3, ly + 2, lx + 3, ly + 2, lx - 10, 127, C_YELLOW);
    display.fillTriangle(rx - 3, ry + 2, rx + 3, ry + 2, rx + 10, 127, C_YELLOW);
    return true;
  }
  if (shape == EYE_HUL_PIRATE) {
    // №29: Озорной пират
    display.fillRoundRect(lx - 22, ly - 21, 44, 40, 15, C_ORANGE);
    display.fillCircle(lx + px, ly + py, 10, C_BG);
    display.fillCircle(lx - 3 + px, ly - 4 + py, 3, C_WHITE);
    display.fillRoundRect(rx - 22, ry - 18, 44, 36, 14, C_GRAY);
    display.drawRoundRect(rx - 22, ry - 18, 44, 36, 14, C_YELLOW);
    display.drawLine(rx - 7, ry - 6, rx + 7, ry + 6, C_WHITE);
    display.drawLine(rx + 7, ry - 6, rx - 7, ry + 6, C_WHITE);
    for (int d = -1; d <= 1; d++) display.drawLine(0, 12 + d, 160, 62 + d, C_RED);
    display.fillRoundRect(54, 100, 52, 12, 5, C_WHITE);
    display.fillRect(84, 101, 8, 10, C_YELLOW);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 7.2 ИЗ 25
// =========================================================================



// =========================================================================
// НАЧАЛО БЛОКА 8.1 ИЗ 25: МОРДОЧКИ МЕЧТАТЕЛЯ — 10 НЕЖНЫХ ОБРАЗОВ (30..39) [160x128]
// =========================================================================
bool drawSpecialEyesPairPart3(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  (void)col;
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 3: МЕЧТАТЕЛЬ (30..39) =================
  if (shape == EYE_DRM_STARRY) {
    // 30: Звёздный восторг
    int pulse = (int)(sinf(t / 220.0f) * 2.0f);
    display.drawLine(lx - 14, ly - 26, lx + 12, ly - 29, C_YELLOW);
    display.drawLine(rx + 14, ry - 26, rx - 12, ry - 29, C_YELLOW);
    display.fillCircle(lx, ly, 21, C_BLUE);
    display.fillCircle(rx, ry, 21, C_BLUE);
    display.drawCircle(lx, ly, 21, C_CYAN);
    display.drawCircle(rx, ry, 21, C_CYAN);
    drawStarShape(lx + px, ly + py, 13 + pulse, C_YELLOW);
    drawStarShape(rx + px, ry + py, 13 + pulse, C_YELLOW);
    display.fillCircle(lx - 4 + px, ly - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 4 + px, ry - 4 + py, 3, C_WHITE);
    display.fillEllipse(20, 85, 10, 4, C_PINK);
    display.fillEllipse(140, 85, 10, 4, C_PINK);
    display.fillCircle(80, 105, 7 + pulse / 2, C_PINK);
    display.drawCircle(80, 105, 7 + pulse / 2, C_WHITE);
    return true;
  }
  if (shape == EYE_DRM_SPARKLE) {
    // 31: Искрящиеся глаза с ресничками
    int glint = (int)(sinf(t / 240.0f) * 1.5f);
    display.fillCircle(lx, ly, 22, C_PURPLE);
    display.fillCircle(rx, ry, 22, C_PURPLE);
    display.fillCircle(lx + px, ly + py, 13, C_BLUE);
    display.fillCircle(rx + px, ry + py, 13, C_BLUE);
    display.fillCircle(lx + px, ly + py, 7, C_BG);
    display.fillCircle(rx + px, ry + py, 7, C_BG);
    display.fillCircle(lx - 5 + px, ly - 5 + py, 4 + glint, C_WHITE);
    display.fillCircle(rx - 5 + px, ry - 5 + py, 4 + glint, C_WHITE);
    display.fillCircle(lx + 4 + px, ly + 4 + py, 2, C_CYAN);
    display.fillCircle(rx + 4 + px, ry + 4 + py, 2, C_CYAN);
    drawEyelashes(lx, ly, 21, 20, true, C_CYAN);
    drawEyelashes(rx, ry, 21, 20, false, C_CYAN);
    display.fillEllipse(20, 85, 10, 4, C_PINK);
    display.fillEllipse(140, 85, 10, 4, C_PINK);
    display.drawCircle(74, 105, 5, C_PINK);
    display.drawCircle(86, 105, 5, C_PINK);
    display.fillRect(67, 99, 26, 6, C_BG);
    return true;
  }
  if (shape == EYE_DRM_MOON_LIDS) {
    // 32: Полумесяцы и звёздочка
    int starPulse = (int)(sinf(t / 280.0f) * 2.0f);
    display.fillCircle(lx, ly, 20, C_YELLOW);
    display.fillCircle(rx, ry, 20, C_YELLOW);
    display.fillCircle(lx, ly + 7, 18, C_BG);
    display.fillCircle(rx, ry + 7, 18, C_BG);
    drawStarShape(80, ly - 16, 7 + starPulse, C_CYAN);
    display.fillEllipse(20, 85, 10, 4, C_PINK);
    display.fillEllipse(140, 85, 10, 4, C_PINK);
    display.fillEllipse(80, 105, 7, 4, C_PINK);
    return true;
  }
  if (shape == EYE_DRM_LOOK_UP) {
    // 33: Взгляд в облака
    int floatY = (int)(sinf(t / 400.0f) * 2.0f);
    display.drawLine(lx - 15, ly - 24, lx + 14, ly - 28, C_PINK);
    display.drawLine(rx + 15, ry - 24, rx - 14, ry - 28, C_PINK);
    display.fillRoundRect(lx - 21, ly - 20, 42, 40, 17, C_PINK);
    display.fillRoundRect(rx - 21, ry - 20, 42, 40, 17, C_PINK);
    display.fillCircle(lx + 2, ly - 8 + floatY, 11, C_PURPLE);
    display.fillCircle(rx + 2, ry - 8 + floatY, 11, C_PURPLE);
    display.fillCircle(lx + 2, ly - 8 + floatY, 5, C_BG);
    display.fillCircle(rx + 2, ry - 8 + floatY, 5, C_BG);
    display.fillCircle(lx - 2, ly - 12 + floatY, 3, C_WHITE);
    display.fillCircle(rx - 2, ry - 12 + floatY, 3, C_WHITE);
    display.drawCircle(80, 103, 8, C_YELLOW);
    display.fillRect(70, 94, 20, 9, C_BG);
    return true;
  }
  if (shape == EYE_DRM_SOFT_OVAL) {
    // 34: Нежный взгляд с нижним сиянием радужки
    display.fillRoundRect(lx - 21, ly - 20, 42, 38, 18, C_CYAN);
    display.fillRoundRect(rx - 21, ry - 20, 42, 38, 18, C_CYAN);
    display.drawLine(lx - 15, ly - 24, lx + 14, ly - 24, C_PINK);
    display.drawLine(rx - 14, ry - 24, rx + 15, ry - 24, C_PINK);
    display.fillCircle(lx + px, ly + py, 11, C_BLUE);
    display.fillCircle(rx + px, ry + py, 11, C_BLUE);
    display.fillCircle(lx + px, ly + py, 6, C_BG);
    display.fillCircle(rx + px, ry + py, 6, C_BG);
    display.fillCircle(lx - 4 + px, ly - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 4 + px, ry - 4 + py, 3, C_WHITE);
    display.fillEllipse(20, 85, 11, 4, C_PINK);
    display.fillEllipse(140, 85, 11, 4, C_PINK);
    display.drawCircle(74, 104, 5, C_WHITE);
    display.drawCircle(86, 104, 5, C_WHITE);
    display.fillRect(67, 98, 26, 6, C_BG);
    return true;
  }
  if (shape == EYE_DRM_CLOUD_BROW) {
    // 35: Игривый мечтатель со звёздочками
    int bounce = (int)(sinf(t / 180.0f) * 2.0f);
    display.fillRoundRect(lx - 21, ly - 19 + bounce, 42, 38, 16, C_EYE_GOLD);
    display.fillRoundRect(rx - 21, ry - 19 - bounce, 42, 38, 16, C_EYE_GOLD);
    display.fillCircle(lx + px, ly + py + bounce, 10, C_BG);
    display.fillCircle(rx + px, ry + py - bounce, 10, C_BG);
    display.fillCircle(lx - 4 + px, ly - 4 + py + bounce, 4, C_WHITE);
    display.fillCircle(rx - 4 + px, ry - 4 + py - bounce, 4, C_WHITE);
    drawStarShape(16, 16 - bounce, 5, C_YELLOW);
    drawStarShape(144, 16 + bounce, 5, C_CYAN);
    display.drawCircle(80, 102, 10, C_YELLOW);
    display.fillRect(68, 91, 24, 11, C_BG);
    return true;
  }
  if (shape == EYE_DRM_DIZZY_SWIRL) {
    // 36: Головокружение от мечты
    int phase = (t / 110) % 5;
    display.drawCircle(lx, ly, 21, C_PINK);
    display.drawCircle(rx, ry, 21, C_CYAN);
    for (int r = 17 - phase; r >= 4; r -= 5) {
      display.drawCircle(lx, ly, r, (r % 2 == 0) ? C_YELLOW : C_PINK);
      display.drawCircle(rx, ry, r, (r % 2 == 0) ? C_YELLOW : C_CYAN);
    }
    for (int wx = 58; wx <= 102; wx += 3) {
      int wy = 105 + (int)(cosf(wx * 0.32f + t / 120.0f) * 2.5f);
      display.fillCircle(wx, wy, 1, C_PINK);
    }
    return true;
  }
  if (shape == EYE_DRM_GENTLE_WINK) {
    // 37: Нежное подмигивание
    int starPulse = (int)(sinf(t / 240.0f) * 2.0f);
    display.fillCircle(lx, ly, 21, C_PURPLE);
    display.fillCircle(lx + px, ly + py, 11, C_BG);
    display.fillCircle(lx - 4 + px, ly - 5 + py, 4, C_WHITE);
    display.fillCircle(lx + 4 + px, ly + 4 + py, 2, C_CYAN);
    drawEyelashes(lx, ly, 20, 19, true, C_PINK);
    for (int tLine = -2; tLine <= 2; tLine++) display.drawCircle(rx, ry + 6 + tLine, 19, C_PINK);
    display.fillRect(rx - 24, ry + 7, 48, 22, C_BG);
    drawStarShape(rx + 18, ry - 16, 6 + starPulse, C_YELLOW);
    display.fillEllipse(20, 85, 10, 4, C_PINK);
    display.fillEllipse(140, 85, 10, 4, C_PINK);
    display.drawCircle(80, 102, 9, C_PINK);
    display.fillRect(68, 92, 24, 10, C_BG);
    return true;
  }
  if (shape == EYE_DRM_DAZZLE) {
    // 38: Сияющие кристальные глаза
    int pulse = (int)(sinf(t / 220.0f) * 1.5f);
    display.fillRoundRect(lx - 20, ly - 20, 40, 40, 13, C_CYAN);
    display.fillRoundRect(rx - 20, ry - 20, 40, 40, 13, C_CYAN);
    display.drawRoundRect(lx - 16, ly - 16, 32, 32, 9, C_BLUE);
    display.drawRoundRect(rx - 16, ry - 16, 32, 32, 9, C_BLUE);
    display.fillCircle(lx + px, ly + py, 9 + pulse / 2, C_BG);
    display.fillCircle(rx + px, ry + py, 9 + pulse / 2, C_BG);
    display.fillCircle(lx - 3 + px, ly - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 4 + py, 3, C_WHITE);
    display.drawCircle(80, 102, 9, C_YELLOW);
    display.fillRect(68, 92, 24, 10, C_BG);
    return true;
  }
  if (shape == EYE_DRM_DAYDREAM) {
    // 39: Сладкая дрёма с веками
    display.fillCircle(lx, ly, 20, C_PURPLE);
    display.fillCircle(rx, ry, 20, C_PURPLE);
    display.fillCircle(lx + px, ly + 4 + py, 9, C_BG);
    display.fillCircle(rx + px, ry + 4 + py, 9, C_BG);
    display.fillCircle(lx - 3 + px, ly + 1 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry + 1 + py, 3, C_WHITE);
    display.fillRect(lx - 22, ly - 22, 44, 18, C_BG);
    display.fillRect(rx - 22, ry - 22, 44, 18, C_BG);
    display.fillRoundRect(lx - 21, ly - 5, 42, 3, 1, C_PINK);
    display.fillRoundRect(rx - 21, ry - 5, 42, 3, 1, C_PINK);
    display.fillEllipse(20, 85, 10, 4, C_PINK);
    display.fillEllipse(140, 85, 10, 4, C_PINK);
    display.drawCircle(80, 103, 8, C_LIGHT);
    display.fillRect(70, 94, 20, 9, C_BG);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 8.1 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 8.2 ИЗ 25: МОРДОЧКИ РОБОТА — 10 ТЕХНО-СТИЛЕЙ (40..49) [160x128]
// =========================================================================
bool drawSpecialEyesPairPart3B(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 4: РОБОТ (40..49) =================
  if (shape == EYE_BOT_LED_ROUND) {
    // 40: Стиль ВАЛЛ-И
    display.fillRoundRect(lx - 24, ly - 19, 48, 38, 15, C_GRAY);
    display.fillRoundRect(rx - 24, ry - 19, 48, 38, 15, C_GRAY);
    display.fillRect(lx + 21, ly - 4, (rx - lx) - 42, 7, C_LIGHT);
    display.fillCircle(lx, ly, 16, C_BG);
    display.fillCircle(rx, ry, 16, C_BG);
    display.drawCircle(lx, ly, 14, C_CYAN);
    display.drawCircle(rx, ry, 14, C_CYAN);
    display.fillCircle(lx + px, ly + py, 9, C_BLUE);
    display.fillCircle(rx + px, ry + py, 9, C_BLUE);
    display.fillCircle(lx + px, ly + py, 4, C_BG);
    display.fillCircle(rx + px, ry + py, 4, C_BG);
    display.fillCircle(lx - 3 + px, ly - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 4 + py, 3, C_WHITE);
    for (int dx = -20; dx <= 20; dx += 8) {
      int dy = (dx * dx) / 65;
      display.fillRoundRect(80 + dx - 3, 108 - dy, 6, 4, 2, C_CYAN);
    }
    return true;
  }
  if (shape == EYE_BOT_VISOR_BAR) {
    // 41: Стиль ЕВА
    display.drawRoundRect(6, ly - 20, 148, 40, 16, C_BLUE);
    display.fillRoundRect(lx - 21 + px / 2, ly - 13 + py / 2, 42, 24, 11, C_CYAN);
    display.fillRoundRect(rx - 21 + px / 2, ry - 13 + py / 2, 42, 24, 11, C_CYAN);
    for (int sy = -9; sy <= 7; sy += 4) {
      display.drawFastHLine(lx - 17 + px / 2, ly - 1 + sy + py / 2, 34, C_BLUE);
      display.drawFastHLine(rx - 17 + px / 2, ry - 1 + sy + py / 2, 34, C_BLUE);
    }
    display.fillCircle(lx - 7 + px / 2, ly - 6 + py / 2, 3, C_WHITE);
    display.fillCircle(rx - 7 + px / 2, ry - 6 + py / 2, 3, C_WHITE);
    display.fillRoundRect(64, 104, 32, 6, 3, C_CYAN);
    return true;
  }
  if (shape == EYE_BOT_PIXEL_GRID) {
    // 42: Стиль EMO / Vector
    display.drawRoundRect(lx - 23, ly - 18, 46, 36, 9, C_DARK_CARD);
    display.drawRoundRect(rx - 23, ry - 18, 46, 36, 9, C_DARK_CARD);
    display.fillRoundRect(lx - 18, ly - 24, 36, 4, 2, C_GREEN);
    display.fillRoundRect(rx - 18, ry - 24, 36, 4, 2, C_GREEN);
    display.fillRoundRect(lx - 16 + px, ly - 12 + py, 32, 24, 6, C_GREEN);
    display.fillRoundRect(rx - 16 + px, ry - 12 + py, 32, 24, 6, C_GREEN);
    display.fillRect(lx - 8 + px, ly - 7 + py, 5, 5, C_WHITE);
    display.fillRect(rx - 8 + px, ry - 7 + py, 5, 5, C_WHITE);
    for (int b = -3; b <= 3; b++) {
      int vh = 4 + abs((int)(sinf(t / 120.0f + b) * 7.0f));
      display.fillRect(80 + b * 8 - 2, 106 - vh / 2, 5, vh, C_GREEN);
    }
    return true;
  }
  if (shape == EYE_BOT_TARGET) {
    // 43: Оптический прицел-сканер
    int pulse = (int)(sinf(t / 220.0f) * 2.0f);
    display.drawCircle(lx, ly, 21, C_CYAN);
    display.drawCircle(rx, ry, 21, C_CYAN);
    display.drawCircle(lx, ly, 15 + pulse, C_BLUE);
    display.drawCircle(rx, ry, 15 + pulse, C_BLUE);
    display.drawFastHLine(lx - 24, ly, 7, C_YELLOW);
    display.drawFastHLine(lx + 17, ly, 7, C_YELLOW);
    display.drawFastHLine(rx - 24, ry, 7, C_YELLOW);
    display.drawFastHLine(rx + 17, ry, 7, C_YELLOW);
    display.fillCircle(lx + px, ly + py, 8, C_RED);
    display.fillCircle(rx + px, ry + py, 8, C_RED);
    display.fillCircle(lx - 3 + px, ly - 3 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 3 + py, 3, C_WHITE);
    display.drawFastHLine(54, 106, 52, C_CYAN);
    display.fillCircle(80, 106, 4, C_RED);
    return true;
  }
  if (shape == EYE_BOT_HAPPY_CARET) {
    // 44: Счастливые неоновые дуги ^_^
    int bounce = (int)(sinf(t / 210.0f) * 2.0f);
    for (int tLine = -3; tLine <= 3; tLine++) {
      display.drawLine(lx - 20, ly + 8 + tLine + bounce, lx, ly - 12 + tLine + bounce, C_CYAN);
      display.drawLine(lx, ly - 12 + tLine + bounce, lx + 20, ly + 8 + tLine + bounce, C_CYAN);
      display.drawLine(rx - 20, ry + 8 + tLine + bounce, rx, ry - 12 + tLine + bounce, C_CYAN);
      display.drawLine(rx, ry - 12 + tLine + bounce, rx + 20, ry + 8 + tLine + bounce, C_CYAN);
    }
    display.fillEllipse(20, 86 + bounce, 9, 4, C_PINK);
    display.fillEllipse(140, 86 + bounce, 9, 4, C_PINK);
    display.fillRoundRect(56, 100 + bounce, 48, 13, 6, C_GREEN);
    display.fillRect(56, 97 + bounce, 48, 6, C_BG);
    return true;
  }
  if (shape == EYE_BOT_LOADING) {
    // 45: Био-андроид с вращающейся диафрагмой
    display.fillCircle(lx, ly, 20, 0x0844);
    display.fillCircle(rx, ry, 20, 0x0844);
    display.drawCircle(lx, ly, 20, C_CYAN);
    display.drawCircle(rx, ry, 20, C_CYAN);
    float ang = (t / 180.0f);
    for (int k = 0; k < 6; k++) {
      float a = ang + k * 1.0472f;
      display.fillCircle(lx + cosf(a) * 14, ly + sinf(a) * 14, 2, (k == 0) ? C_YELLOW : C_BLUE);
      display.fillCircle(rx + cosf(a) * 14, ry + sinf(a) * 14, 2, (k == 0) ? C_YELLOW : C_BLUE);
    }
    display.fillCircle(lx + px, ly + py, 8, C_CYAN);
    display.fillCircle(rx + px, ry + py, 8, C_CYAN);
    display.fillCircle(lx - 3 + px, ly - 3 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 3 + py, 3, C_WHITE);
    display.drawRoundRect(56, 102, 48, 8, 4, C_CYAN);
    display.fillRoundRect(58, 104, 14 + abs((int)(sinf(t / 300.0f) * 30)), 4, 2, C_YELLOW);
    return true;
  }
  if (shape == EYE_BOT_CYBORG) {
    // 46: Асимметричный Киборг
    display.fillCircle(lx, ly, 20, C_CYAN);
    display.fillCircle(lx + px, ly + py, 10, C_BLUE);
    display.fillCircle(lx + px, ly + py, 5, C_BG);
    display.fillCircle(lx - 4 + px, ly - 5 + py, 3, C_WHITE);
    display.fillRoundRect(rx - 22, ry - 18, 44, 34, 9, C_GRAY);
    display.drawRoundRect(rx - 22, ry - 18, 44, 34, 9, C_ORANGE);
    display.fillCircle(rx, ry, 13, C_BG);
    display.drawCircle(rx, ry, 11, C_RED);
    display.fillCircle(rx + px, ry + py, 5, C_RED);
    display.fillCircle(rx - 2 + px, ry - 2 + py, 2, C_YELLOW);
    display.drawLine(54, 106, 82, 106, C_CYAN);
    display.drawLine(82, 106, 106, 101, C_ORANGE);
    return true;
  }
  if (shape == EYE_BOT_SHIELD) {
    // 47: Тактический броне-визор
    display.fillRoundRect(lx - 22, ly - 15, 44, 30, 8, C_BLUE);
    display.fillRoundRect(rx - 22, ry - 15, 44, 30, 8, C_BLUE);
    display.fillTriangle(lx - 24, ly - 18, lx + 24, ly - 18, lx + 24, ly - 3, C_BG);
    display.fillTriangle(rx - 24, ry - 18, rx + 24, ry - 18, rx - 24, ry - 3, C_BG);
    display.drawLine(lx - 22, ly - 15, lx + 22, ly - 3, C_CYAN);
    display.drawLine(rx + 22, ry - 15, rx - 22, ry - 3, C_CYAN);
    display.fillCircle(lx + px, ly + 3 + py, 7, C_YELLOW);
    display.fillCircle(rx + px, ry + 3 + py, 7, C_YELLOW);
    display.fillCircle(lx - 2 + px, ly + py, 3, C_WHITE);
    display.fillCircle(rx - 2 + px, ry + py, 3, C_WHITE);
    display.fillRoundRect(58, 104, 44, 7, 3, C_CYAN);
    return true;
  }
  if (shape == EYE_BOT_EQUALIZER) {
    // 48: Музыкальный DJ-робот
    display.drawRoundRect(lx - 22, ly - 18, 44, 36, 11, C_PURPLE);
    display.drawRoundRect(rx - 22, ry - 18, 44, 36, 11, C_PURPLE);
    uint16_t eqCols[5] = { C_GREEN, C_CYAN, C_YELLOW, C_ORANGE, C_PINK };
    for (int b = -2; b <= 2; b++) {
      int h1 = 8 + ((int)(abs(sinf(t / 140.0f + b)) * 20));
      int h2 = 8 + ((int)(abs(cosf(t / 140.0f + b)) * 20));
      display.fillRect(lx + b * 7 - 2, ly + 14 - h1, 5, h1, eqCols[b + 2]);
      display.fillRect(rx + b * 7 - 2, ry + 14 - h2, 5, h2, eqCols[4 - (b + 2)]);
    }
    display.drawCircle(73, 105, 6, C_CYAN);
    display.drawCircle(87, 105, 6, C_CYAN);
    display.fillRect(65, 98, 30, 7, C_BG);
    return true;
  }
  if (shape == EYE_BOT_STANDBY) {
    // 49: Сонный робот
    int breathe = (int)(sinf(t / 420.0f) * 1.5f);
    display.fillRoundRect(lx - 21, ly - 14, 42, 30, 13, C_EYE_GOLD);
    display.fillRoundRect(rx - 21, ry - 14, 42, 30, 13, C_EYE_GOLD);
    display.fillCircle(lx + px, ly + 4, 7, C_BG);
    display.fillCircle(rx + px, ry + 4, 7, C_BG);
    display.fillCircle(lx - 3 + px, ly + 1, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry + 1, 3, C_WHITE);
    display.fillRect(lx - 23, ly - 16, 46, 14 - breathe, C_BG);
    display.fillRect(rx - 23, ry - 16, 46, 14 - breathe, C_BG);
    display.fillRoundRect(lx - 22, ly - 2 - breathe, 44, 3, 1, C_CYAN);
    display.fillRoundRect(rx - 22, ry - 2 - breathe, 44, 3, 1, C_CYAN);
    display.fillRoundRect(68, 105, 24, 5, 2, C_BLUE);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 8.2 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 9 ИЗ 25: МОРДОЧКИ ПРИНЦЕССЫ — 10 НЕЖНЫХ ОБРАЗОВ (50..59) [160x128]
// =========================================================================
void drawPrincessMouthAndBlush(uint16_t mouthCol, bool kissMode = false) {
  display.fillEllipse(20, 85, 11, 4, C_PINK);
  display.fillEllipse(140, 85, 11, 4, C_PINK);
  if (kissMode) {
    display.fillCircle(77, 105, 4, mouthCol);
    display.fillCircle(83, 105, 4, mouthCol);
    display.fillTriangle(73, 107, 87, 107, 80, 112, mouthCol);
  } else {
    display.drawCircle(80, 101, 9, mouthCol);
    display.drawCircle(80, 102, 9, mouthCol);
    display.fillRect(67, 91, 26, 11, C_BG);
  }
}

bool drawSpecialEyesPairPart4(int shape, int lx, int ly, int rx, int ry, uint16_t col) {
  (void)col;
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.65f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.65f);

  // ================= 5: ПРИНЦЕССА (50..59) =================
  if (shape == EYE_PRN_LASHES) {
    // 50: Пышные реснички и глубокая радужка
    display.fillCircle(lx, ly, 21, 0xF8B2);
    display.fillCircle(rx, ry, 21, 0xF8B2);
    display.fillCircle(lx + px, ly + py, 12, C_PURPLE);
    display.fillCircle(rx + px, ry + py, 12, C_PURPLE);
    display.fillCircle(lx + px, ly + py, 6, C_BG);
    display.fillCircle(rx + px, ry + py, 6, C_BG);
    display.fillCircle(lx - 4 + px, ly - 5 + py, 4, C_WHITE);
    display.fillCircle(rx - 4 + px, ry - 5 + py, 4, C_WHITE);
    display.fillCircle(lx + 4 + px, ly + 4 + py, 2, C_CYAN);
    display.fillCircle(rx + 4 + px, ry + 4 + py, 2, C_CYAN);
    drawEyelashes(lx, ly, 20, 19, true, C_PINK);
    drawEyelashes(rx, ry, 20, 19, false, C_PINK);
    drawPrincessMouthAndBlush(C_RED, false);
    return true;
  }
  if (shape == EYE_PRN_CROWN) {
    // 51: Золотая корона и сапфировые глаза
    int cBob = (int)(sinf(t / 320.0f) * 2.0f);
    display.fillTriangle(56, 19 + cBob, 63, 7 + cBob, 72, 19 + cBob, C_YELLOW);
    display.fillTriangle(70, 19 + cBob, 80, 4 + cBob, 90, 19 + cBob, C_YELLOW);
    display.fillTriangle(88, 19 + cBob, 97, 7 + cBob, 104, 19 + cBob, C_YELLOW);
    display.fillRoundRect(56, 18 + cBob, 48, 5, 2, C_ORANGE);
    display.fillCircle(80, 13 + cBob, 2, C_RED);

    display.fillCircle(lx, ly + 4, 20, C_CYAN);
    display.fillCircle(rx, ry + 4, 20, C_CYAN);
    display.fillCircle(lx + px, ly + 4 + py, 11, C_BLUE);
    display.fillCircle(rx + px, ry + 4 + py, 11, C_BLUE);
    display.fillCircle(lx + px, ly + 4 + py, 5, C_BG);
    display.fillCircle(rx + px, ry + 4 + py, 5, C_BG);
    display.fillCircle(lx - 4 + px, ly - 1 + py, 3, C_WHITE);
    display.fillCircle(rx - 4 + px, ry - 1 + py, 3, C_WHITE);
    drawEyelashes(lx, ly + 4, 19, 18, true, C_YELLOW);
    drawEyelashes(rx, ry + 4, 19, 18, false, C_YELLOW);
    drawPrincessMouthAndBlush(C_PINK, false);
    return true;
  }
  if (shape == EYE_PRN_HEART_BLUSH) {
    // 52: Влюблённые сердечки с внутренним сиянием
    int hr = 20 + (int)(sinf(t / 230.0f) * 2.0f);
    drawHeartShape(lx, ly, hr, C_RED);
    drawHeartShape(rx, ry, hr, C_RED);
    drawHeartShape(lx, ly, 9, C_PINK);
    drawHeartShape(rx, ry, 9, C_PINK);
    display.fillCircle(lx - 5, ly - 5, 3, C_WHITE);
    display.fillCircle(rx - 5, ry - 5, 3, C_WHITE);
    drawPrincessMouthAndBlush(C_RED, false);
    return true;
  }
  if (shape == EYE_PRN_DIAMOND) {
    // 53: Глаза-самоцветы
    int glint = (int)(sinf(t / 220.0f) * 1.5f);
    display.fillRoundRect(lx - 20, ly - 20, 40, 38, 15, C_CYAN);
    display.fillRoundRect(rx - 20, ry - 20, 40, 38, 15, C_CYAN);
    display.drawTriangle(lx, ly - 19, lx + 18, ly - 1, lx, ly + 16, C_BLUE);
    display.drawTriangle(lx, ly - 19, lx - 18, ly - 1, lx, ly + 16, C_BLUE);
    display.drawTriangle(rx, ry - 19, rx + 18, ry - 1, rx, ry + 16, C_BLUE);
    display.drawTriangle(rx, ry - 19, rx - 18, ry - 1, rx, ry + 16, C_BLUE);
    display.fillCircle(lx + px, ly - 1 + py, 9, C_BG);
    display.fillCircle(rx + px, ry - 1 + py, 9, C_BG);
    display.fillCircle(lx - 3 + px, ly - 5 + py, 3 + glint, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 5 + py, 3 + glint, C_WHITE);
    drawEyelashes(lx, ly - 1, 19, 19, true, C_CYAN);
    drawEyelashes(rx, ry - 1, 19, 19, false, C_CYAN);
    drawPrincessMouthAndBlush(C_YELLOW, false);
    return true;
  }
  if (shape == EYE_PRN_CUTE_WINK) {
    // 54: Кокетливое подмигивание
    display.fillCircle(lx, ly, 21, C_PINK);
    display.fillCircle(lx + px, ly + py, 11, C_BG);
    display.fillCircle(lx - 4 + px, ly - 5 + py, 4, C_WHITE);
    display.fillCircle(lx + 4 + px, ly + 4 + py, 2, C_CYAN);
    drawEyelashes(lx, ly, 20, 19, true, C_YELLOW);
    for (int tLine = -3; tLine <= 3; tLine++) display.drawCircle(rx, ry + 6 + tLine, 19, C_PINK);
    display.fillRect(rx - 24, ry + 7, 48, 22, C_BG);
    drawPrincessMouthAndBlush(C_RED, true);
    return true;
  }
  if (shape == EYE_PRN_BOW_EYES) {
    // 55: Красный бантик и большие глаза с ресничками
    int bPulse = (int)(sinf(t / 300.0f) * 2.0f);
    display.fillTriangle(80, 13, 62, 5 - bPulse, 62, 21 + bPulse, C_RED);
    display.fillTriangle(80, 13, 98, 5 - bPulse, 98, 21 + bPulse, C_RED);
    display.fillCircle(80, 13, 4, C_YELLOW);
    display.fillRoundRect(lx - 20, ly - 16, 40, 38, 16, 0xF8B2);
    display.fillRoundRect(rx - 20, ry - 16, 40, 38, 16, 0xF8B2);
    display.fillCircle(lx + px, ly + 3 + py, 11, C_PURPLE);
    display.fillCircle(rx + px, ry + 3 + py, 11, C_PURPLE);
    display.fillCircle(lx + px, ly + 3 + py, 6, C_BG);
    display.fillCircle(rx + px, ry + 3 + py, 6, C_BG);
    display.fillCircle(lx - 4 + px, ly - 2 + py, 4, C_WHITE);
    display.fillCircle(rx - 4 + px, ry - 2 + py, 4, C_WHITE);
    drawEyelashes(lx, ly + 3, 19, 18, true, C_PINK);
    drawEyelashes(rx, ry + 3, 19, 18, false, C_PINK);
    drawPrincessMouthAndBlush(C_PINK, false);
    return true;
  }
  if (shape == EYE_PRN_PRINCESS_ARC) {
    // 56: Золотые дуги радости с ресничками
    for (int tLine = -3; tLine <= 3; tLine++) {
      display.drawCircle(lx, ly - 6 + tLine, 20, C_YELLOW);
      display.drawCircle(rx, ry - 6 + tLine, 20, C_YELLOW);
    }
    display.fillRect(0, ly - 28, 160, 22, C_BG);
    display.drawLine(lx - 20, ly - 4, lx - 26, ly - 9, C_PINK);
    display.drawLine(rx + 20, ry - 4, rx + 26, ry - 9, C_PINK);
    drawPrincessMouthAndBlush(C_RED, false);
    return true;
  }
  if (shape == EYE_PRN_ROYAL_GAZE) {
    // 57: Царственный томный прищур
    display.fillRoundRect(lx - 21, ly - 18, 42, 36, 15, C_PURPLE);
    display.fillRoundRect(rx - 21, ry - 18, 42, 36, 15, C_PURPLE);
    display.fillCircle(lx + px, ly + 2 + py, 10, C_BG);
    display.fillCircle(rx + px, ry + 2 + py, 10, C_BG);
    display.fillCircle(lx - 3 + px, ly - 2 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 2 + py, 3, C_WHITE);
    display.fillRect(lx - 23, ly - 20, 46, 10, C_BG);
    display.fillRect(rx - 23, ry - 20, 46, 10, C_BG);
    display.fillRoundRect(lx - 22, ly - 11, 44, 3, 1, C_PINK);
    display.fillRoundRect(rx - 22, ry - 11, 44, 3, 1, C_PINK);
    drawPrincessMouthAndBlush(C_YELLOW, true);
    return true;
  }
  if (shape == EYE_PRN_KISS) {
    // 58: Воздушный поцелуй с летящим сердечком
    int hFloat = (int)(sinf(t / 240.0f) * 2.0f);
    display.fillCircle(lx, ly, 20, 0xF8B2);
    display.fillCircle(lx + px, ly + py, 10, C_BG);
    display.fillCircle(lx - 4 + px, ly - 4 + py, 4, C_WHITE);
    drawEyelashes(lx, ly, 19, 18, true, C_PINK);
    for (int tLine = -3; tLine <= 3; tLine++) display.drawCircle(rx, ry + 6 + tLine, 19, 0xF8B2);
    display.fillRect(rx - 24, ry + 7, 48, 22, C_BG);
    drawPrincessMouthAndBlush(C_RED, true);
    drawHeartShape(114, 102 + hFloat, 7, C_RED);
    return true;
  }
  if (shape == EYE_PRN_STAR_LASH) {
    // 59: Звёздная принцесса
    int sp = (int)(sinf(t / 210.0f) * 1.5f);
    display.fillCircle(lx, ly, 21, C_CYAN);
    display.fillCircle(rx, ry, 21, C_CYAN);
    display.fillCircle(lx + px, ly + py, 12, C_BLUE);
    display.fillCircle(rx + px, ry + py, 12, C_BLUE);
    drawStarShape(lx + px, ly + py, 9 + sp, C_YELLOW);
    drawStarShape(rx + px, ry + py, 9 + sp, C_YELLOW);
    display.fillCircle(lx - 3 + px, ly - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 4 + py, 3, C_WHITE);
    drawEyelashes(lx, ly, 20, 19, true, C_PINK);
    drawEyelashes(rx, ry, 20, 19, false, C_PINK);
    drawPrincessMouthAndBlush(C_PINK, false);
    return true;
  }
  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 9 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 10.1А ИЗ 25: МОРДОЧКИ МУЛЬТЯШЕК (60..64) [160x128]
// =========================================================================
bool drawSpecialEyesPairPart5_CartoonsA(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.55f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.55f);
  bool blink = (leftEye.blinkFactor > 0.65f);

  // 60: ПИКАЧУ
  if (shape == EYE_TOON_PIKACHU) {
    display.fillScreen(C_YELLOW);
    if (blink) {
      display.fillRoundRect(lx - 18, ly - 2, 36, 4, 2, C_BG);
      display.fillRoundRect(rx - 18, ry - 2, 36, 4, 2, C_BG);
    } else {
      display.fillCircle(lx, ly, 18, C_BG);
      display.fillCircle(rx, ry, 18, C_BG);
      display.fillCircle(lx - 5 + px / 2, ly - 5 + py / 2, 6, C_WHITE);
      display.fillCircle(rx - 5 + px / 2, ry - 5 + py / 2, 6, C_WHITE);
    }
    int spark = ((t / 180) % 2 == 0) ? 2 : 0;
    display.fillCircle(18, 86, 12 + spark, C_RED);
    display.fillCircle(142, 86, 12 + spark, C_RED);
    display.fillTriangle(76, 78, 84, 78, 80, 82, C_BG);
    for (int w = -1; w <= 1; w++) {
      display.drawLine(60, 92 + w, 71, 98 + w, C_BG);
      display.drawLine(71, 98 + w, 80, 91 + w, C_BG);
      display.drawLine(80, 91 + w, 89, 98 + w, C_BG);
      display.drawLine(89, 98 + w, 100, 92 + w, C_BG);
    }
    return true;
  }

  // 61: КРОШ
  if (shape == EYE_TOON_KROSH) {
    display.fillScreen(C_CYAN);
    int earWig = (int)(sinf(t / 280.0f) * 3.0f);
    display.fillRoundRect(50 + earWig, 0, 22, 18, 7, C_BLUE);
    display.fillRoundRect(88 - earWig, 0, 22, 18, 7, C_BLUE);
    if (blink) {
      display.fillRoundRect(lx - 19, ly - 2, 38, 4, 2, C_BG);
      display.fillRoundRect(rx - 19, ry - 2, 38, 4, 2, C_BG);
    } else {
      display.fillCircle(lx, ly, 20, C_WHITE);
      display.fillCircle(rx, ry, 20, C_WHITE);
      display.drawCircle(lx, ly, 20, C_BG);
      display.drawCircle(rx, ry, 20, C_BG);
      display.fillCircle(lx + 4 + px, ly + py, 8, C_BG);
      display.fillCircle(rx - 4 + px, ry + py, 8, C_BG);
      display.fillCircle(lx + 1 + px, ly - 3 + py, 3, C_WHITE);
      display.fillCircle(rx - 7 + px, ry - 3 + py, 3, C_WHITE);
    }
    display.fillCircle(80, 79, 6, C_PINK);
    for (int w = -1; w <= 1; w++) {
      display.drawLine(55, 89 + w, 80, 97 + w, C_BG);
      display.drawLine(80, 97 + w, 105, 89 + w, C_BG);
    }
    display.fillRect(68, 94, 10, 12, C_WHITE);
    display.fillRect(82, 94, 10, 12, C_WHITE);
    display.drawRect(68, 94, 10, 12, C_BG);
    display.drawRect(82, 94, 10, 12, C_BG);
    return true;
  }

  // 62: ГУБКА БОБ
  if (shape == EYE_TOON_SPONGEBOB) {
    display.fillScreen(C_YELLOW);
    display.fillCircle(14, 16, 6, C_ORANGE);
    display.fillCircle(144, 18, 7, C_ORANGE);
    display.fillCircle(16, 110, 6, C_ORANGE);
    int lashBob = blink ? 4 : 0;
    for (int k = -1; k <= 1; k++) {
      display.fillRect(lx + k * 9 - 2, ly - 29 + lashBob, 4, 9 - lashBob, C_BG);
      display.fillRect(rx + k * 9 - 2, ry - 29 + lashBob, 4, 9 - lashBob, C_BG);
    }
    if (blink) {
      display.fillRoundRect(lx - 20, ly - 2, 40, 4, 2, C_BG);
      display.fillRoundRect(rx - 20, ry - 2, 40, 4, 2, C_BG);
    } else {
      display.fillCircle(lx, ly, 20, C_WHITE);
      display.fillCircle(rx, ry, 20, C_WHITE);
      display.drawCircle(lx, ly, 20, C_BG);
      display.drawCircle(rx, ry, 20, C_BG);
      display.fillCircle(lx + px, ly + py, 9, C_CYAN);
      display.fillCircle(rx + px, ry + py, 9, C_CYAN);
      display.fillCircle(lx + px, ly + py, 5, C_BG);
      display.fillCircle(rx + px, ry + py, 5, C_BG);
      display.fillCircle(lx - 3 + px, ly - 3 + py, 2, C_WHITE);
      display.fillCircle(rx - 3 + px, ry - 3 + py, 2, C_WHITE);
    }
    display.fillRoundRect(74, 71, 12, 13, 5, C_ORANGE);
    display.drawRoundRect(74, 71, 12, 13, 5, C_BG);
    for (int w = -1; w <= 1; w++) {
      display.drawLine(46, 90 + w, 80, 99 + w, C_BG);
      display.drawLine(80, 99 + w, 114, 90 + w, C_BG);
    }
    display.fillRect(66, 95, 11, 12, C_WHITE);
    display.fillRect(83, 95, 11, 12, C_WHITE);
    display.drawRect(66, 95, 11, 12, C_BG);
    display.drawRect(83, 95, 11, 12, C_BG);
    return true;
  }

  // 63: МИНЬОН
  if (shape == EYE_TOON_MINION) {
    display.fillScreen(C_YELLOW);
    int ey = (ly + ry) / 2;
    display.fillRect(0, ey - 8, 160, 16, C_BG);
    display.fillCircle(80, ey, 33, C_LIGHT);
    display.drawCircle(80, ey, 33, C_GRAY);
    if (blink) {
      display.fillCircle(80, ey, 25, C_YELLOW);
      display.fillRect(56, ey - 2, 48, 5, C_BG);
    } else {
      display.fillCircle(80, ey, 25, C_WHITE);
      display.drawCircle(80, ey, 25, C_BG);
      display.fillCircle(80 + px, ey + py, 12, 0x8A22);
      display.fillCircle(80 + px, ey + py, 6, C_BG);
      display.fillCircle(75 + px, ey - 4 + py, 3, C_WHITE);
    }
    int grin = (int)(sinf(t / 340.0f) * 2.0f);
    for (int w = -1; w <= 1; w++) {
      display.drawLine(55, 102 + w, 80, 110 + grin + w, C_BG);
      display.drawLine(80, 110 + grin + w, 105, 102 + w, C_BG);
    }
    return true;
  }

  // 64: СТИЧ
  if (shape == EYE_TOON_STITCH) {
    display.fillScreen(C_BLUE);
    display.fillCircle(lx, ly, 23, C_CYAN);
    display.fillCircle(rx, ry, 23, C_CYAN);
    if (blink) {
      display.fillRoundRect(lx - 18, ly - 2, 36, 4, 2, C_BG);
      display.fillRoundRect(rx - 18, ry - 2, 36, 4, 2, C_BG);
    } else {
      display.fillCircle(lx, ly, 17, C_BG);
      display.fillCircle(rx, ry, 17, C_BG);
      display.fillCircle(lx - 5 + px / 2, ly - 5 + py / 2, 5, C_WHITE);
      display.fillCircle(rx - 5 + px / 2, ry - 5 + py / 2, 5, C_WHITE);
    }
    int noseBob = (int)(sinf(t / 290.0f) * 2.0f);
    display.fillRoundRect(62, 72 + noseBob, 36, 20, 9, 0x0015);
    display.fillEllipse(75, 78 + noseBob, 6, 3, C_CYAN);
    for (int w = -1; w <= 1; w++) {
      display.drawLine(43, 101 + w, 80, 111 + w, C_BG);
      display.drawLine(80, 111 + w, 117, 101 + w, C_BG);
    }
    return true;
  }

  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 10.1А ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 10.1Б ИЗ 25: МОРДОЧКИ МУЛЬТЯШЕК (65..69) [160x128]
// =========================================================================
bool drawSpecialEyesPairPart5_CartoonsB(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.55f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.55f);
  bool blink = (leftEye.blinkFactor > 0.65f);

  // 65: СОНИК
  if (shape == EYE_TOON_SONIC) {
    display.fillScreen(C_BLUE);
    int bob = (int)(sinf(t / 300.0f) * 2.0f);
    display.fillRoundRect(14, 24 + bob, 64, 46, 19, C_WHITE);
    display.fillRoundRect(82, 24 + bob, 64, 46, 19, C_WHITE);
    display.fillRect(64, 37 + bob, 32, 29, C_WHITE);
    display.fillTriangle(58, 22 + bob, 102, 22 + bob, 80, 40 + bob, C_BLUE);
    if (blink) {
      display.fillRoundRect(39, 46 + bob, 30, 4, 2, C_BG);
      display.fillRoundRect(91, 46 + bob, 30, 4, 2, C_BG);
    } else {
      display.fillRoundRect(50 + px / 2, 35 + py / 2 + bob, 15, 25, 6, C_GREEN);
      display.fillRoundRect(95 + px / 2, 35 + py / 2 + bob, 15, 25, 6, C_GREEN);
      display.fillRoundRect(53 + px / 2, 40 + py / 2 + bob, 9, 17, 4, C_BG);
      display.fillRoundRect(98 + px / 2, 40 + py / 2 + bob, 9, 17, 4, C_BG);
      display.fillCircle(52 + px / 2, 43 + py / 2 + bob, 2, C_WHITE);
      display.fillCircle(97 + px / 2, 43 + py / 2 + bob, 2, C_WHITE);
    }
    display.fillRoundRect(23, 73, 114, 44, 19, 0xFDB6);
    display.fillEllipse(80, 77, 10, 5, C_BG);
    int smirk = (int)(sinf(t / 280.0f) * 2.0f);
    for (int w = -1; w <= 1; w++) {
      display.drawLine(51, 95 + w, 90, 97 + w, C_BG);
      display.drawLine(90, 97 + w, 110, 89 + smirk + w, C_BG);
    }
    return true;
  }

  // 66: ЧЕЛОВЕК-ПАУК
  if (shape == EYE_TOON_SPIDERMAN) {
    display.fillScreen(C_RED);
    display.drawLine(80, 0, 80, 128, C_BG);
    display.drawLine(0, 64, 160, 64, C_BG);
    display.drawLine(0, 0, 160, 128, C_BG);
    display.drawLine(160, 0, 0, 128, C_BG);
    display.drawCircle(80, 64, 32, C_BG);
    display.drawCircle(80, 64, 60, C_BG);
    int squint = blink ? 12 : (int)(sinf(t / 350.0f) * 4.0f);
    display.fillTriangle(11, 45 + squint, 70, 60, 36, 90 - squint / 2, C_BG);
    display.fillTriangle(149, 45 + squint, 90, 60, 124, 90 - squint / 2, C_BG);
    display.fillTriangle(17, 50 + squint, 64, 63, 38, 83 - squint / 2, C_WHITE);
    display.fillTriangle(143, 50 + squint, 96, 63, 122, 83 - squint / 2, C_WHITE);
    return true;
  }

  // 67: БЕНДЕР
  if (shape == EYE_TOON_BENDER) {
    display.fillScreen(C_LIGHT);
    int vy = (ly + ry) / 2;
    display.fillRoundRect(11, vy - 23, 138, 46, 19, C_BG);
    display.drawRoundRect(8, vy - 25, 144, 50, 21, C_GRAY);
    if (blink) {
      display.fillRect(lx - 18, vy - 2, 36, 4, C_YELLOW);
      display.fillRect(rx - 18, vy - 2, 36, 4, C_YELLOW);
    } else {
      display.fillCircle(lx, vy, 19, C_YELLOW);
      display.fillCircle(rx, vy, 19, C_YELLOW);
      display.fillRect(lx - 5 + px, vy - 5 + py, 10, 10, C_BG);
      display.fillRect(rx - 5 + px, vy - 5 + py, 10, 10, C_BG);
    }
    display.fillRoundRect(23, 84, 114, 30, 12, C_WHITE);
    display.drawRoundRect(23, 84, 114, 30, 12, C_BG);
    display.fillRect(23, 98, 114, 3, C_BG);
    for (int x = 45; x <= 115; x += 22) display.fillRect(x, 84, 3, 30, C_BG);
    return true;
  }

  // 68: КОТ САЙМОНА
  if (shape == EYE_TOON_SIMONSCAT) {
    if (blink) {
      display.fillRoundRect(lx - 24, ly - 2, 48, 4, 2, C_WHITE);
      display.fillRoundRect(rx - 24, ry - 2, 48, 4, 2, C_WHITE);
    } else {
      display.fillCircle(lx, ly, 24, C_WHITE);
      display.fillCircle(rx, ry, 24, C_WHITE);
      display.fillCircle(lx + px, ly + py, 5, C_BG);
      display.fillCircle(rx + px, ry + py, 5, C_BG);
    }
    drawCatMuzzle(80, 104, C_WHITE, true);
    return true;
  }

  // 69: ТОТОРО
  if (shape == EYE_TOON_TOTORO) {
    display.fillScreen(C_GRAY);
    if (blink) {
      display.fillRoundRect(lx - 18, ly - 2, 36, 4, 2, C_BG);
      display.fillRoundRect(rx - 18, ry - 2, 36, 4, 2, C_BG);
    } else {
      display.fillCircle(lx, ly, 18, C_WHITE);
      display.fillCircle(rx, ry, 18, C_WHITE);
      display.fillCircle(lx + px, ly + py, 7, C_BG);
      display.fillCircle(rx + px, ry + py, 7, C_BG);
      display.fillCircle(lx - 3 + px, ly - 3 + py, 2, C_WHITE);
      display.fillCircle(rx - 3 + px, ry - 3 + py, 2, C_WHITE);
    }
    int wWave = (int)(sinf(t / 360.0f) * 2.0f);
    display.drawLine(6, 65, 28, 68 + wWave, C_BG);
    display.drawLine(6, 73, 28, 72 - wWave, C_BG);
    display.drawLine(154, 65, 132, 68 + wWave, C_BG);
    display.drawLine(154, 73, 132, 72 - wWave, C_BG);
    display.fillEllipse(80, 68, 11, 5, C_BG);
    display.fillRoundRect(25, 83, 110, 28, 13, C_WHITE);
    display.drawRoundRect(25, 83, 110, 28, 13, C_BG);
    display.fillRect(25, 96, 110, 2, C_BG);
    for (int x = 44; x <= 116; x += 18) display.fillRect(x, 83, 2, 28, C_BG);
    return true;
  }

  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 10.1Б ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 10.2А ИЗ 25: МОРДОЧКИ АНИМЕ (70..74) [160x128]
// =========================================================================
void drawAnimeMuzzleAndBlush(uint16_t blushCol, uint16_t mouthCol, bool catMouth) {
  display.fillEllipse(21, 88, 12, 4, blushCol);
  display.fillEllipse(139, 88, 12, 4, blushCol);
  display.drawLine(15, 86, 19, 90, C_WHITE);
  display.drawLine(23, 86, 27, 90, C_WHITE);
  display.drawLine(133, 86, 137, 90, C_WHITE);
  display.drawLine(141, 86, 145, 90, C_WHITE);

  if (catMouth) {
    display.drawCircle(74, 105, 6, mouthCol);
    display.drawCircle(86, 105, 6, mouthCol);
    display.fillRect(67, 99, 26, 6, C_BG);
  } else {
    display.drawCircle(80, 103, 7, mouthCol);
    display.fillRect(71, 95, 18, 8, C_BG);
  }
}

bool drawSpecialEyesPairPart6_AnimeA(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.55f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.55f);

  // 70: КАВАЙНЫЕ ИСКОРКИ (KIRA-KIRA)
  if (shape == EYE_ANI_KIRAKIRA) {
    int sp = (int)(sinf(t / 220.0f) * 2.0f);
    display.fillRoundRect(lx - 23, ly - 22, 46, 44, 18, C_PURPLE);
    display.fillRoundRect(rx - 23, ry - 22, 46, 44, 18, C_PURPLE);
    display.fillRoundRect(lx - 18, ly - 17, 36, 34, 14, C_CYAN);
    display.fillRoundRect(rx - 18, ry - 17, 36, 34, 14, C_CYAN);
    display.fillCircle(lx + px, ly + py, 10, C_BG);
    display.fillCircle(rx + px, ry + py, 10, C_BG);
    drawStarShape(lx - 7 + px, ly - 7 + py, 6 + sp, C_WHITE);
    drawStarShape(rx - 7 + px, ry - 7 + py, 6 + sp, C_WHITE);
    display.fillCircle(lx + 7 + px, ly + 7 + py, 3, C_WHITE);
    display.fillCircle(rx + 7 + px, ry + 7 + py, 3, C_WHITE);
    drawEyelashes(lx, ly, 22, 20, true, 0xF8B2);
    drawEyelashes(rx, ry, 22, 20, false, 0xF8B2);
    drawAnimeMuzzleAndBlush(C_PINK, 0xF8B2, true);
    return true;
  }

  // 71: НЕКО-ТЯН
  if (shape == EYE_ANI_NEKO) {
    int earBob = (int)(sinf(t / 260.0f) * 2.0f);
    display.fillTriangle(12, 23, 28 + earBob, 2, 50, 20, C_PINK);
    display.fillTriangle(19, 21, 29 + earBob, 8, 43, 19, C_YELLOW);
    display.fillTriangle(148, 23, 132 - earBob, 2, 110, 20, C_PINK);
    display.fillTriangle(141, 21, 131 - earBob, 8, 117, 19, C_YELLOW);

    display.fillRoundRect(lx - 22, ly - 19, 44, 42, 17, 0xF8B2);
    display.fillRoundRect(rx - 22, ry - 19, 44, 42, 17, 0xF8B2);
    display.fillRoundRect(lx - 6 + px, ly - 12 + py, 12, 28, 6, C_YELLOW);
    display.fillRoundRect(rx - 6 + px, ry - 12 + py, 12, 28, 6, C_YELLOW);
    display.fillCircle(lx - 7 + px, ly - 6 + py, 4, C_WHITE);
    display.fillCircle(rx - 7 + px, ry - 6 + py, 4, C_WHITE);
    drawAnimeMuzzleAndBlush(C_RED, C_PINK, true);
    return true;
  }

  // 72: ЦУНДЕРЕ
  if (shape == EYE_ANI_TSUNDERE) {
    int brow = (int)(sinf(t / 240.0f) * 2.0f);
    display.fillRoundRect(lx - 23, ly - 12, 46, 28, 10, C_PINK);
    display.fillRoundRect(rx - 23, ry - 12, 46, 28, 10, C_PINK);
    display.fillCircle(lx + px, ly + 2 + py, 9, C_PURPLE);
    display.fillCircle(rx + px, ry + 2 + py, 9, C_PURPLE);
    display.fillCircle(lx - 3 + px, ly - 2 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ry - 2 + py, 3, C_WHITE);
    for (int b = 0; b < 3; b++) {
      display.drawLine(lx - 22, ly - 20 + b + brow, lx + 22, ly - 13 + b, C_YELLOW);
      display.drawLine(rx - 22, ry - 13 + b, rx + 22, ry - 20 + b + brow, C_YELLOW);
    }
    drawAnimeMuzzleAndBlush(C_RED, C_YELLOW, false);
    return true;
  }

  // 73: СЕЙЛОР-ЛУНА
  if (shape == EYE_ANI_SAILOR) {
    int moonGlow = ((t / 280) % 2 == 0) ? 1 : 0;
    display.fillCircle(80, 12, 8 + moonGlow, C_YELLOW);
    display.fillCircle(80, 9, 6 + moonGlow, C_BG);
    display.fillCircle(lx, ly + 3, 22, C_BLUE);
    display.fillCircle(rx, ry + 3, 22, C_BLUE);
    display.fillCircle(lx + px, ly + 3 + py, 13, C_CYAN);
    display.fillCircle(rx + px, ry + 3 + py, 13, C_CYAN);
    drawStarShape(lx - 5 + px, ly - 2 + py, 6, C_WHITE);
    drawStarShape(rx - 5 + px, ry - 2 + py, 6, C_WHITE);
    drawEyelashes(lx, ly + 3, 21, 20, true, C_YELLOW);
    drawEyelashes(rx, ry + 3, 21, 20, false, C_YELLOW);
    drawAnimeMuzzleAndBlush(C_PINK, C_WHITE, false);
    return true;
  }

  // 74: ЗВЁЗДНЫЙ ВОСТОРГ
  if (shape == EYE_ANI_STARJOY) {
    int p = (int)(sinf(t / 190.0f) * 2.0f);
    drawStarShape(lx, ly, 23 + p, C_YELLOW);
    drawStarShape(rx, ry, 23 + p, C_YELLOW);
    drawStarShape(lx, ly, 11, C_PINK);
    drawStarShape(rx, ry, 11, C_PINK);
    drawStarShape(lx, ly, 5, C_WHITE);
    drawStarShape(rx, ry, 5, C_WHITE);
    drawAnimeMuzzleAndBlush(C_PINK, C_YELLOW, true);
    return true;
  }

  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 10.2А ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 10.2Б ИЗ 25: МОРДОЧКИ АНИМЕ (75..79) [160x128]
// =========================================================================
bool drawSpecialEyesPairPart6_AnimeB(int shape, int lx, int ly, int rx, int ry) {
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.55f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.55f);

  // 75: СОННАЯ СОНЯ
  if (shape == EYE_ANI_SLEEPY) {
    display.fillRoundRect(lx - 23, ly - 17, 46, 34, 15, C_PURPLE);
    display.fillRoundRect(rx - 23, ry - 17, 46, 34, 15, C_PURPLE);
    display.fillRect(lx - 25, ly - 19, 50, 18, C_BG);
    display.fillRect(rx - 25, ry - 19, 50, 18, C_BG);
    display.fillRoundRect(lx - 23, ly - 2, 46, 4, 2, 0xF8B2);
    display.fillRoundRect(rx - 23, ry - 2, 46, 4, 2, 0xF8B2);
    int bubR = 6 + abs((int)(sinf(t / 450.0f) * 4.0f));
    display.drawCircle(102, 101, bubR, C_CYAN);
    display.fillCircle(100, 99, 2, C_WHITE);
    drawAnimeMuzzleAndBlush(C_PINK, 0xF8B2, false);
    return true;
  }

  // 76: КУДЕРЕ
  if (shape == EYE_ANI_KUUDERE) {
    int glint = ((t / 300) % 2 == 0) ? 1 : 0;
    display.fillRoundRect(lx - 23, ly - 19, 46, 40, 16, C_CYAN);
    display.fillRoundRect(rx - 23, ry - 19, 46, 40, 16, C_CYAN);
    display.fillCircle(lx + px, ly + py, 11, C_BLUE);
    display.fillCircle(rx + px, ry + py, 11, C_BLUE);
    display.fillCircle(lx - 5 + px, ly - 5 + py, 5 + glint, C_WHITE);
    display.fillCircle(rx - 5 + px, ry - 5 + py, 5 + glint, C_WHITE);
    display.fillCircle(lx + 5 + px, ly + 5 + py, 2, C_WHITE);
    display.fillCircle(rx + 5 + px, ry + 5 + py, 2, C_WHITE);
    display.drawFastHLine(69, 105, 22, C_CYAN);
    display.drawFastHLine(69, 106, 22, C_CYAN);
    return true;
  }

  // 77: ВЛЮБЛЁННАЯ (ДОКИ-ДОКИ)
  if (shape == EYE_ANI_DOKIDOKI) {
    int hr = 21 + (int)(sinf(t / 210.0f) * 2.0f);
    drawHeartShape(lx, ly, hr, C_RED);
    drawHeartShape(rx, ry, hr, C_RED);
    drawHeartShape(lx, ly, 10, C_PINK);
    drawHeartShape(rx, ry, 10, C_PINK);
    display.fillCircle(lx - 6, ly - 5, 3, C_WHITE);
    display.fillCircle(rx - 6, ry - 5, 3, C_WHITE);
    drawAnimeMuzzleAndBlush(C_PINK, C_RED, true);
    return true;
  }

  // 78: СМУЩЁННАЯ (УВУ >_<)
  if (shape == EYE_ANI_UWU_SHY) {
    for (int k = -2; k <= 2; k++) {
      display.drawLine(lx - 20, ly - 11 + k, lx + 16, ly + k, 0xF8B2);
      display.drawLine(lx + 16, ly + k, lx - 20, ly + 11 + k, 0xF8B2);
      display.drawLine(rx + 20, ry - 11 + k, rx - 16, ry + k, 0xF8B2);
      display.drawLine(rx - 16, ry + k, rx + 20, ry + 11 + k, 0xF8B2);
    }
    int dropY = 18 + ((t / 40) % 12);
    display.fillCircle(144, dropY, 4, C_CYAN);
    display.fillTriangle(139, dropY, 149, dropY, 144, dropY - 7, C_CYAN);
    drawAnimeMuzzleAndBlush(C_RED, C_PINK, true);
    return true;
  }

  // 79: АЙДОЛ-ЗВЕЗДА
  if (shape == EYE_ANI_IDOL_WINK) {
    int sp = (int)(sinf(t / 210.0f) * 2.0f);
    drawStarShape(20, 14, 8 + sp, C_YELLOW);
    display.fillCircle(lx, ly, 21, C_GREEN);
    display.fillCircle(lx + px, ly + py, 11, C_BG);
    drawStarShape(lx - 5 + px, ly - 5 + py, 6, C_WHITE);
    drawEyelashes(lx, ly, 20, 19, true, C_PINK);
    for (int tLine = -2; tLine <= 2; tLine++) display.drawCircle(rx, ry + 7 + tLine, 19, C_PINK);
    display.fillRect(rx - 24, ry + 8, 48, 22, C_BG);
    drawAnimeMuzzleAndBlush(C_PINK, C_YELLOW, true);
    return true;
  }

  return false;
}
// =========================================================================
// КОНЕЦ БЛОКА 10.2Б ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 10.3А ИЗ 25: МОРДОЧКИ ВОЛШЕБНИКА — 10 МАГОВ (80..89) [160x128]
// =========================================================================
bool drawSpecialEyesPairPart7_Ninja(int shape, int lx, int ly, int rx, int ry) {
  if (shape < 80 || shape > 89) return false;
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.55f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.55f);
  int ey = ly;

  if (shape == EYE_NIN_MASK) {
    // 80: Юный чародей в золотых очках со шрамом-молнией
    display.drawLine(78, 12, 83, 18, C_YELLOW);
    display.drawLine(83, 18, 78, 23, C_YELLOW);
    display.drawLine(78, 23, 83, 29, C_YELLOW);
    display.drawCircle(lx, ey, 21, C_YELLOW);
    display.drawCircle(lx, ey, 20, C_YELLOW);
    display.drawCircle(rx, ey, 21, C_YELLOW);
    display.drawCircle(rx, ey, 20, C_YELLOW);
    display.fillRect(lx + 20, ey - 2, (rx - lx) - 40, 3, C_YELLOW);
    display.fillCircle(lx + px, ey + py, 11, C_GREEN);
    display.fillCircle(rx + px, ey + py, 11, C_GREEN);
    display.fillCircle(lx + px, ey + py, 5, C_BG);
    display.fillCircle(rx + px, ey + py, 5, C_BG);
    display.fillCircle(lx - 4 + px, ey - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 4 + px, ey - 4 + py, 3, C_WHITE);
    display.drawCircle(80, 102, 9, C_WHITE);
    display.fillRect(68, 92, 24, 10, C_BG);
  } else if (shape == EYE_NIN_SHARINGAN) {
    // 81: Звёздный маг (синие глаза со звёздочками и белой бородой)
    display.fillCircle(lx, ey, 21, C_BLUE);
    display.fillCircle(rx, ey, 21, C_BLUE);
    display.drawCircle(lx, ey, 21, C_CYAN);
    display.drawCircle(rx, ey, 21, C_CYAN);
    display.fillCircle(lx + px, ey + py, 10, C_BG);
    display.fillCircle(rx + px, ey + py, 10, C_BG);
    drawStarShape(lx - 3 + px, ey - 3 + py, 5, C_YELLOW);
    drawStarShape(rx - 3 + px, ey - 3 + py, 5, C_YELLOW);
    display.fillCircle(lx + 4 + px, ey + 4 + py, 2, C_WHITE);
    display.fillCircle(rx + 4 + px, ey + 4 + py, 2, C_WHITE);
    display.fillTriangle(58, 94, 102, 94, 80, 125, C_WHITE);
    display.drawFastHLine(71, 100, 18, C_PINK);
  } else if (shape == EYE_NIN_STEALTH) {
    // 82: Прорицатель (магические бирюзовые глаза с приподнятыми бровями)
    display.drawLine(lx - 18, ey - 23, lx + 16, ey - 26, C_CYAN);
    display.drawLine(rx - 16, ey - 26, rx + 18, ey - 23, C_CYAN);
    display.fillCircle(lx, ey, 20, C_CYAN);
    display.fillCircle(rx, ey, 20, C_CYAN);
    display.fillCircle(lx + px, ey + py, 10, C_PURPLE);
    display.fillCircle(rx + px, ey + py, 10, C_PURPLE);
    display.fillCircle(lx + px, ey + py, 5, C_BG);
    display.fillCircle(rx + px, ey + py, 5, C_BG);
    display.fillCircle(lx - 3 + px, ey - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ey - 4 + py, 3, C_WHITE);
    display.drawCircle(80, 104, 6, C_CYAN);
  } else if (shape == EYE_NIN_FIRE) {
    // 83: Пиромант (огненные глаза с языками пламени над бровями)
    int fl = (int)(sinf(t / 120.0f) * 3.0f);
    display.fillCircle(lx, ey, 20, C_RED);
    display.fillCircle(rx, ey, 20, C_RED);
    display.fillCircle(lx, ey, 14, C_ORANGE);
    display.fillCircle(rx, ey, 14, C_ORANGE);
    display.fillCircle(lx + px, ey + 1 + py, 7, C_BG);
    display.fillCircle(rx + px, ey + 1 + py, 7, C_BG);
    display.fillCircle(lx - 2 + px, ey - 2 + py, 3, C_YELLOW);
    display.fillCircle(rx - 2 + px, ey - 2 + py, 3, C_YELLOW);
    display.fillTriangle(lx - 13, ey - 19, lx - 3, ey - 32 - fl, lx + 7, ey - 19, C_YELLOW);
    display.fillTriangle(rx - 7, ey - 19, rx + 3, ey - 32 - fl, rx + 13, ey - 19, C_YELLOW);
    display.fillRoundRect(68, 102, 24, 8, 4, C_ORANGE);
  } else if (shape == EYE_NIN_SHURIKEN) {
    // 84: Ледяной чародей (холодные голубые глаза с белыми бровями)
    display.fillRoundRect(lx - 20, ey - 17, 40, 34, 13, C_CYAN);
    display.fillRoundRect(rx - 20, ey - 17, 40, 34, 13, C_CYAN);
    display.fillCircle(lx + px, ey + py, 10, C_BLUE);
    display.fillCircle(rx + px, ey + py, 10, C_BLUE);
    display.fillCircle(lx + px, ey + py, 5, C_BG);
    display.fillCircle(rx + px, ey + py, 5, C_BG);
    display.fillCircle(lx - 3 + px, ey - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ey - 4 + py, 3, C_WHITE);
    display.fillRoundRect(lx - 19, ey - 23, 38, 3, 1, C_WHITE);
    display.fillRoundRect(rx - 19, ey - 23, 38, 3, 1, C_WHITE);
    display.drawCircle(80, 101, 9, C_CYAN);
    display.fillRect(69, 91, 22, 10, C_BG);
  } else if (shape == EYE_NIN_SHADOW) {
    // 85: Маг-алхимик (разноцветные глаза — изумруд и аметист + усы)
    display.fillCircle(lx, ey, 20, C_GREEN);
    display.fillCircle(rx, ey, 20, C_PURPLE);
    display.drawCircle(lx, ey, 20, C_YELLOW);
    display.drawCircle(rx, ey, 20, C_YELLOW);
    display.fillCircle(lx + px, ey + py, 9, C_BG);
    display.fillCircle(rx + px, ey + py, 9, C_BG);
    display.fillCircle(lx - 3 + px, ey - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ey - 4 + py, 3, C_WHITE);
    display.fillTriangle(80, 96, 56, 105, 80, 105, C_LIGHT);
    display.fillTriangle(80, 96, 104, 105, 80, 105, C_LIGHT);
  } else if (shape == EYE_NIN_FOCUS) {
    // 86: Мудрый филин (золотые глаза со строгими бровями и клювиком)
    display.fillCircle(lx, ey, 21, C_EYE_GOLD);
    display.fillCircle(rx, ey, 21, C_EYE_GOLD);
    display.drawCircle(lx, ey, 21, C_ORANGE);
    display.drawCircle(rx, ey, 21, C_ORANGE);
    display.drawLine(lx - 19, ey - 23, lx + 12, ey - 17, C_ORANGE);
    display.drawLine(rx + 19, ey - 23, rx - 12, ey - 17, C_ORANGE);
    display.fillCircle(lx + px, ey + py, 9, C_BG);
    display.fillCircle(rx + px, ey + py, 9, C_BG);
    display.fillCircle(lx - 3 + px, ey - 3 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ey - 3 + py, 3, C_WHITE);
    display.fillTriangle(75, 96, 85, 96, 80, 107, C_ORANGE);
  } else if (shape == EYE_NIN_SENSEI) {
    // 87: Чары любви (розовые глаза с сердечками и румянцем ниже глаз)
    int hr = 7 + ((t / 240) % 2);
    display.fillCircle(lx, ey, 21, 0xF8B2);
    display.fillCircle(rx, ey, 21, 0xF8B2);
    display.fillCircle(lx + px, ey + py, 10, C_BG);
    display.fillCircle(rx + px, ey + py, 10, C_BG);
    drawHeartShape(lx - 2 + px, ey - 2 + py, hr, C_RED);
    drawHeartShape(rx - 2 + px, ey - 2 + py, hr, C_RED);
    display.fillEllipse(20, 86, 10, 4, C_RED);
    display.fillEllipse(140, 86, 10, 4, C_RED);
    display.drawCircle(80, 102, 8, C_PINK);
    display.fillRect(70, 93, 20, 9, C_BG);
  } else if (shape == EYE_NIN_LIGHTNING) {
    // 88: Повелитель грозы (сапфировые глаза с молниями внутри)
    display.fillRoundRect(lx - 21, ey - 15, 42, 30, 10, C_BLUE);
    display.fillRoundRect(rx - 21, ey - 15, 42, 30, 10, C_BLUE);
    display.fillCircle(lx + px, ey + py, 9, C_BG);
    display.fillCircle(rx + px, ey + py, 9, C_BG);
    display.drawLine(lx - 3 + px, ey - 7 + py, lx + 3 + px, ey - 1 + py, C_YELLOW);
    display.drawLine(lx + 3 + px, ey - 1 + py, lx - 2 + px, ey + 5 + py, C_YELLOW);
    display.drawLine(rx - 3 + px, ey - 7 + py, rx + 3 + px, ey - 1 + py, C_YELLOW);
    display.drawLine(rx + 3 + px, ey - 1 + py, rx - 2 + px, ey + 5 + py, C_YELLOW);
    display.fillRoundRect(66, 102, 28, 7, 3, C_CYAN);
  } else {
    // 89: Верховный архимаг (фиолетово-золотые сияющие глаза)
    uint16_t ringCol = ((t / 220) % 2 == 0) ? C_YELLOW : C_CYAN;
    display.fillCircle(lx, ey, 21, C_PURPLE);
    display.fillCircle(rx, ey, 21, C_PURPLE);
    display.drawCircle(lx, ey, 17, ringCol);
    display.drawCircle(rx, ey, 17, ringCol);
    display.fillCircle(lx + px, ey + py, 10, C_BG);
    display.fillCircle(rx + px, ey + py, 10, C_BG);
    display.fillCircle(lx - 3 + px, ey - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ey - 4 + py, 3, C_WHITE);
    display.fillRoundRect(62, 99, 36, 12, 6, C_WHITE);
    display.fillRect(62, 97, 36, 5, C_BG);
  }
  return true;
}
// =========================================================================
// КОНЕЦ БЛОКА 10.3А ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 10.3Б-1 ИЗ 25: КОСМИК — 10 ЖИВЫХ КОСМО-ОБРАЗОВ (90..99) [160x128]
// =========================================================================
bool drawSpecialEyesPairPart8_Space(int shape, int lx, int ly, int rx, int ry) {
  if (shape < 90 || shape > 99) return false;
  unsigned long t = millis();
  int px = (int)((leftEye.x - (80 - EYE_SPACING)) * 0.55f);
  int py = (int)((leftEye.y - EYE_CENTER_Y) * 0.55f);

  // Скафандр, блик на стекле и мигающая антенна
  display.drawRoundRect(5, 11, 150, 110, 24, C_CYAN);
  display.drawRoundRect(7, 13, 146, 106, 22, C_BLUE);
  display.drawLine(16, 20, 32, 16, C_WHITE);
  display.fillRect(79, 2, 2, 9, C_LIGHT);
  display.fillCircle(80, 2, 3, ((t / 280) % 2 == 0) ? C_RED : C_YELLOW);

  int ey = ly;

  if (shape == EYE_SPC_HELMET) {
    // 90: Космонавт-исследователь
    display.drawLine(lx - 15, ey - 23, lx + 14, ey - 25, C_CYAN);
    display.drawLine(rx - 14, ey - 25, rx + 15, ey - 23, C_CYAN);
    display.fillCircle(lx, ey, 20, C_CYAN);
    display.fillCircle(rx, ey, 20, C_CYAN);
    display.fillCircle(lx + px, ey + py, 11, C_BLUE);
    display.fillCircle(rx + px, ey + py, 11, C_BLUE);
    display.fillCircle(lx + px, ey + py, 5, C_BG);
    display.fillCircle(rx + px, ey + py, 5, C_BG);
    display.fillCircle(lx - 4 + px, ey - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 4 + px, ry - 4 + py, 3, C_WHITE);
    display.fillEllipse(22, 85, 9, 4, C_BLUE);
    display.fillEllipse(138, 85, 9, 4, C_BLUE);
    display.drawCircle(80, 100, 9, C_CYAN);
    display.fillRect(68, 90, 24, 10, C_BG);
  } else if (shape == EYE_SPC_ALIEN) {
    // 91: Милый Пришелец
    display.fillRoundRect(lx - 20, ey - 19, 40, 42, 18, C_GREEN);
    display.fillRoundRect(rx - 20, ey - 19, 40, 42, 18, C_GREEN);
    display.fillRoundRect(lx - 12 + px, ey - 11 + py, 24, 26, 11, C_BG);
    display.fillRoundRect(rx - 12 + px, ey - 11 + py, 24, 26, 11, C_BG);
    display.fillCircle(lx - 4 + px, ey - 5 + py, 4, C_WHITE);
    display.fillCircle(rx - 4 + px, ey - 5 + py, 4, C_WHITE);
    display.fillCircle(lx + 4 + px, ey + 5 + py, 2, C_CYAN);
    display.fillCircle(rx + 4 + px, ey + 5 + py, 2, C_CYAN);
    display.fillEllipse(24, 85, 8, 4, C_GREEN);
    display.fillEllipse(136, 85, 8, 4, C_GREEN);
    display.drawCircle(75, 102, 5, C_GREEN);
    display.drawCircle(85, 102, 5, C_GREEN);
    display.fillRect(68, 96, 24, 6, C_BG);
  } else if (shape == EYE_SPC_SATURN) {
    // 92: Глаза-Сатурны
    display.fillCircle(lx, ey, 17, C_ORANGE);
    display.fillCircle(rx, ey, 17, C_ORANGE);
    display.fillCircle(lx + px, ey + py, 8, C_BG);
    display.fillCircle(rx + px, ey + py, 8, C_BG);
    display.fillCircle(lx - 3 + px, ey - 3 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ey - 3 + py, 3, C_WHITE);
    display.drawEllipse(lx, ey + 2, 25, 5, C_YELLOW);
    display.drawEllipse(rx, ey + 2, 25, 5, C_YELLOW);
    display.drawFastHLine(70, 102, 20, C_YELLOW);
  } else if (shape == EYE_SPC_COMET) {
    // 93: Звёздный восторг
    int pulse = (int)(sinf(t / 220.0f) * 2.0f);
    display.fillCircle(lx, ey, 20, C_BLUE);
    display.fillCircle(rx, ey, 20, C_BLUE);
    display.fillCircle(lx + px, ey + py, 11, C_BG);
    display.fillCircle(rx + px, ey + py, 11, C_BG);
    drawStarShape(lx - 4 + px, ey - 4 + py, 5 + pulse / 2, C_YELLOW);
    drawStarShape(rx - 4 + px, ey - 4 + py, 5 + pulse / 2, C_YELLOW);
    display.fillEllipse(22, 85, 9, 4, C_PINK);
    display.fillEllipse(138, 85, 9, 4, C_PINK);
    display.fillCircle(80, 102, 6 + pulse / 2, C_PINK);
    display.drawCircle(80, 102, 6 + pulse / 2, C_WHITE);
  } else if (shape == EYE_SPC_GALAXY) {
    // 94: Туманность
    display.fillCircle(lx, ey, 20, C_PURPLE);
    display.fillCircle(rx, ey, 20, C_PURPLE);
    display.drawCircle(lx, ey, 15, C_PINK);
    display.drawCircle(rx, ey, 15, C_CYAN);
    display.fillCircle(lx + px, ey + py, 9, C_BG);
    display.fillCircle(rx + px, ey + py, 9, C_BG);
    display.fillCircle(lx - 3 + px, ey - 4 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ey - 4 + py, 3, C_WHITE);
    display.fillCircle(lx + 4 + px, ey + 4 + py, 2, C_YELLOW);
    display.fillCircle(rx + 4 + px, ey + 4 + py, 2, C_YELLOW);
    display.drawCircle(80, 99, 8, C_PINK);
    display.fillRect(69, 90, 22, 9, C_BG);
  } else if (shape == EYE_SPC_UFO) {
    // 95: Хитрый прищур пилота НЛО с переливающимися огнями
    display.fillRoundRect(lx - 21, ey - 13, 42, 26, 11, C_CYAN);
    display.fillRoundRect(rx - 21, ey - 13, 42, 26, 11, C_CYAN);
    display.fillCircle(lx + px, ey + py, 8, C_BG);
    display.fillCircle(rx + px, ey + py, 8, C_BG);
    display.fillCircle(lx - 3 + px, ey - 3 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ey - 3 + py, 3, C_WHITE);
    uint16_t uCol = ((t / 200) % 2 == 0) ? C_YELLOW : C_GREEN;
    display.fillCircle(lx - 9, ey + 21, 2, uCol);
    display.fillCircle(lx + 9, ey + 21, 2, C_RED);
    display.fillCircle(rx - 9, ey + 21, 2, C_RED);
    display.fillCircle(rx + 9, ey + 21, 2, uCol);
    display.drawLine(66, 102, 84, 104, C_GREEN);
    display.drawLine(84, 104, 96, 98, C_GREEN);
  } else if (shape == EYE_SPC_CONSTELL) {
    // 96: Звездочёт
    display.fillCircle(lx, ey, 20, 0x0844);
    display.fillCircle(rx, ey, 20, 0x0844);
    display.drawCircle(lx, ey, 20, C_CYAN);
    display.drawCircle(rx, ey, 20, C_CYAN);
    display.fillCircle(lx + px, ey + py, 8, C_BLUE);
    display.fillCircle(rx + px, ey + py, 8, C_BLUE);
    drawStarShape(lx - 5 + px, ey - 5 + py, 5, C_WHITE);
    drawStarShape(rx - 5 + px, ey - 5 + py, 5, C_WHITE);
    display.fillCircle(lx + 6, ey + 5, 2, C_YELLOW);
    display.fillCircle(rx + 6, ey + 5, 2, C_YELLOW);
    display.drawCircle(80, 100, 8, C_YELLOW);
    display.fillRect(70, 91, 20, 9, C_BG);
  } else if (shape == EYE_SPC_SOLAR) {
    // 97: Солнечный зайчик
    int pulse = (int)(sinf(t / 200.0f) * 2.0f);
    display.fillCircle(lx, ey, 19 + pulse, C_ORANGE);
    display.fillCircle(rx, ey, 19 + pulse, C_ORANGE);
    display.fillCircle(lx, ey, 14, C_YELLOW);
    display.fillCircle(rx, ey, 14, C_YELLOW);
    display.fillCircle(lx + px, ey + py, 7, C_BG);
    display.fillCircle(rx + px, ey + py, 7, C_BG);
    display.fillCircle(lx - 3 + px, ey - 3 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ey - 3 + py, 3, C_WHITE);
    display.fillRoundRect(64, 98, 32, 10, 5, C_YELLOW);
    display.fillRect(64, 96, 32, 4, C_BG);
  } else if (shape == EYE_SPC_BLACKHOLE) {
    // 98: Неоновый горизонт
    display.fillCircle(lx, ey, 20, C_ORANGE);
    display.fillCircle(rx, ey, 20, C_ORANGE);
    display.fillCircle(lx, ey, 15, C_YELLOW);
    display.fillCircle(rx, ey, 15, C_YELLOW);
    display.fillCircle(lx + px, ey + py, 10, C_BG);
    display.fillCircle(rx + px, ey + py, 10, C_BG);
    display.fillCircle(lx - 3 + px, ey - 3 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ey - 3 + py, 3, C_WHITE);
    display.drawCircle(80, 102, 5, C_ORANGE);
  } else {
    // 99: Капитан Звездолёта
    display.fillRoundRect(lx - 20, ey - 16, 40, 32, 11, C_CYAN);
    display.fillRoundRect(rx - 20, ey - 16, 40, 32, 11, C_CYAN);
    display.fillTriangle(lx - 22, ey - 18, lx + 22, ey - 18, lx + 22, ey - 6, C_BG);
    display.fillTriangle(rx - 22, ey - 18, rx + 22, ey - 18, rx - 22, ey - 6, C_BG);
    display.fillCircle(lx + px, ey + 2 + py, 8, C_BG);
    display.fillCircle(rx + px, ey + 2 + py, 8, C_BG);
    display.fillCircle(lx - 3 + px, ey - 1 + py, 3, C_WHITE);
    display.fillCircle(rx - 3 + px, ey - 1 + py, 3, C_WHITE);
    display.fillRoundRect(62, 98, 36, 11, 5, C_WHITE);
    display.fillRect(62, 96, 36, 4, C_BG);
  }
  return true;
}
// =========================================================================
// КОНЕЦ БЛОКА 10.3Б-1 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 10.3Б-2 ИЗ 25: РЕНДЕР ГЛАЗ (БЕЗ ЧЕРНОГО ЭКРАНА ПРИ МОРГАНИИ) И ОВЕРЛЕИ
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

    // Сначала рисуем всю мордочку целиком (носик, усы, рот, щёчки, скафандр, повязку)
    if (e.shape <= 6)       drawSpecialEyesPairPart1(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 16) drawSpecialEyesPairPart1B(e.shape, lx, ly, rx, ry);
    else if (e.shape <= 23) drawSpecialEyesPairPart2(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 29) drawSpecialEyesPairPart2B(e.shape, lx, ly, rx, ry);
    else if (e.shape <= 39) drawSpecialEyesPairPart3(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 49) drawSpecialEyesPairPart3B(e.shape, lx, ly, rx, ry);
    else if (e.shape <= 59) drawSpecialEyesPairPart4(e.shape, lx, ly, rx, ry, col);
    else if (e.shape <= 64) drawSpecialEyesPairPart5_CartoonsA(e.shape, lx, ly, rx, ry);
    else if (e.shape <= 69) drawSpecialEyesPairPart5_CartoonsB(e.shape, lx, ly, rx, ry);
    else if (e.shape <= 74) drawSpecialEyesPairPart6_AnimeA(e.shape, lx, ly, rx, ry);
    else if (e.shape <= 79) drawSpecialEyesPairPart6_AnimeB(e.shape, lx, ly, rx, ry);
    else if (e.shape <= 89) drawSpecialEyesPairPart7_Ninja(e.shape, lx, ly, rx, ry);
    else                    drawSpecialEyesPairPart8_Space(e.shape, lx, ly, rx, ry);

    // А затем при моргании закрываем ТОЛЬКО область самих глаз, оставляя остальное лицо!
    if (leftEye.blinkFactor > 0.65f && !(e.shape >= 60 && e.shape <= 69)) {
      display.fillRect(lx - 29, ly - 34, 58, 60, C_BG);
      display.fillRect(rx - 29, ry - 34, 58, 60, C_BG);
      display.fillRoundRect(lx - 25, ly - 4, 50, 5, 2, col);
      display.fillRoundRect(rx - 25, ry - 4, 50, 5, 2, col);
    }

    // Мини-индикатор радио в правом верхнем углу, если играет музыка
    if (isRadioPlaying) {
      int eqB = 3 + ((millis() / 110) % 5);
      display.fillRect(149, 10 - eqB, 2, eqB, C_GREEN);
      display.fillRect(152, 10 - (8 - eqB), 2, 8 - eqB, C_CYAN);
      display.fillRect(155, 10 - eqB, 2, eqB, C_YELLOW);
    }
    return;
  }

  if (e.shape == EYE_SLEEP) {
    for (int tLine = -2; tLine <= 2; tLine++) display.drawCircle(cx, cy - 6 + tLine, 20, e.color);
    display.fillRect(cx - 26, cy - 28, 52, 23, C_BG);
    if (!isLeft) display.drawBitmap(cx + 12, cy - 32, bmp_zzz, 16, 16, C_LIGHT);
    return;
  }

  int x0 = cx - w / 2;
  int y0 = cy - h / 2;
  display.fillRoundRect(x0, y0, w, h, (int)e.radius, e.color);
  if (h > 16) display.fillCircle(cx - w / 5, cy - h / 5, 4, C_WHITE);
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
  leftEye.radius = 14.0f;
  rightEye.radius = 14.0f;
  leftEye.upperLidAngle = 0.0f;
  rightEye.upperLidAngle = 0.0f;
  leftEye.lowerLidAngle = 0.0f;
  rightEye.lowerLidAngle = 0.0f;

  nextMoodChangeTime = millis() + random(12000, 24000);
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
  } else if (currentSecretAnim == 3) {
    display.setTextSize(1);
    display.setTextColor(C_GREEN);
    for (int colIdx = 0; colIdx < 6; colIdx++) {
      int mx = (colIdx < 3) ? (4 + colIdx * 7) : (134 + (colIdx - 3) * 7);
      int my = ((t / 15) + colIdx * 23) % 120;
      display.setCursor(mx, my);
      display.print((t + colIdx) % 2 == 0 ? "1" : "0");
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 10.3Б-2 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 11А ИЗ 25: ПОРТАЛ НАСТРОЙКИ WI-FI (90 СЕК ТАЙМЕР) [160x128]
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
    http.addHeader("Connection", "close");
    int code = http.GET();
    if (code > 0 && code != 204) {
      http.getString();
    }
    http.end();
    client.stop();
    if (code == 204) return true;
  }
  return false;
}

void drawConfigPortalScreen(int secLeft) {
  display.fillScreen(C_BG);
  display.fillRoundRect(4, 2, 152, 18, 5, C_CYAN);
  display.setFont(NULL);
  display.setTextSize(1);
  display.setTextColor(C_BG, C_CYAN);
  display.setCursor(46, 7);
  display.print("WI-FI SETUP");

  display.fillRoundRect(4, 23, 152, 102, 7, C_DARK_CARD);
  display.drawRoundRect(4, 23, 152, 102, 7, C_YELLOW);

  display.setTextColor(C_LIGHT, C_DARK_CARD);
  display.setCursor(10, 29); display.print("Wi-Fi: ");
  display.setTextColor(C_YELLOW, C_DARK_CARD);
  display.print("KotBaton-Setup");

  display.setTextColor(C_LIGHT, C_DARK_CARD);
  display.setCursor(10, 43); display.print("Pass:  ");
  display.setTextColor(C_WHITE, C_DARK_CARD);
  display.print("12345678");

  display.setTextColor(C_CYAN, C_DARK_CARD);
  display.setCursor(10, 58); display.print("IP:    192.168.4.1");

  display.drawFastHLine(10, 72, 140, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(10, 88);
  if (WiFi.softAPgetStationNum() > 0) {
    u8g2_for_adafruit_gfx.print("Телефон подключен...");
  } else {
    u8g2_for_adafruit_gfx.print("Офлайн через: " + String(secLeft) + " сек");
  }
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(10, 104);
  u8g2_for_adafruit_gfx.print("Тап — сразу в офлайн");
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
  prefs.putString("city", server.arg("city").isEmpty() ? "Магнитогорск" : server.arg("city"));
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
// КОНЕЦ БЛОКА 11А ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 11Б ИЗ 25: АВТОПОДКЛЮЧЕНИЕ WI-FI И ЭКРАН IP-АДРЕСА [160x128]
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
  WiFi.setTxPower(WIFI_POWER_15dBm);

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
    if (WiFi.status() == WL_CONNECTED) { logMsg("Wi-Fi: подключён (%s)", wifiSsid.c_str()); return true; }  // [v6]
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

  if (silentBackground || !wifiSsid.isEmpty()) {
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
      delay(800);
    }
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
// КОНЕЦ БЛОКА 11Б ИЗ 25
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
  // [v2] Порог поднят с 20000: рукопожатию TLS по умолчанию нужно ~45 КБ
  // непрерывной кучи — при 20 КБ mbedTLS падал и валил всю прошивку.
  if (ESP.getMaxAllocHeap() < 30000) return "";
  clearSoundQueue();
  cjNote("TLS_GET");  // [v2]

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(timeoutMs / 1000);
  client.setHandshakeTimeout(timeoutMs / 1000);
  HTTPClient http;
  http.setReuse(false);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(timeoutMs);
  String payload = "";
  payload.reserve(4096);  // [v2] меньше реаллокаций — меньше фрагментации кучи
  if (http.begin(client, url)) {
    http.addHeader("User-Agent", "KotBatonESP32/7.6Pro");
    http.addHeader("Accept", "application/json");
    http.addHeader("Connection", "close");
    int httpCode = http.GET();
    if (httpCode == 200) payload = http.getString();
    else logMsg("HTTP %d: %s", httpCode, url.c_str());  // [v6]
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
  cjNote("WEATHER");  // [v2]
  updateCityCoordinates();

  String dot = ".", proto = "https"; proto += "://";
  String url = proto + "api" + dot + "open-meteo" + dot + "com/v1/forecast?latitude=" + String(cityLat, 2) +
               "&longitude=" + String(cityLon, 2) +
               "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,pressure_msl,wind_speed_10m,wind_direction_10m" +
               "&daily=weather_code,temperature_2m_max&wind_speed_unit=ms&timezone=auto&forecast_days=3";
  String payload = fastHttpsGet(url, 8000);
  int curPos = payload.indexOf("\"current\":");
  if (curPos > 0) {
    String curSub = payload.substring(curPos);
    temperature  = extractJsonFloat(curSub, "\"temperature_2m\"");
    feelsLike    = extractJsonFloat(curSub, "\"apparent_temperature\"");
    humidity     = (int)round(extractJsonFloat(curSub, "\"relative_humidity_2m\""));
    int wCode    = (int)round(extractJsonFloat(curSub, "\"weather_code\""));
    float pHpa   = extractJsonFloat(curSub, "\"pressure_msl\"");
    if (pHpa > 500.0f) pressureMmHg = (int)round(pHpa * 0.750062f);
    windSpeedMs  = extractJsonFloat(curSub, "\"wind_speed_10m\"");
    windDirDeg   = (int)round(extractJsonFloat(curSub, "\"wind_direction_10m\""));
    decodeWmoCode(wCode, weatherMain, weatherDesc);
  }

  int dailyPos = payload.indexOf("\"daily\":");
  if (dailyPos > 0) {
    String dailySub = payload.substring(dailyPos);
    time_t now = time(nullptr);
    struct tm t;
    setenv("TZ", tzString.c_str(), 1); tzset();
    localtime_r(&now, &t);
    const char* days[] = { "Вс", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб" };

    int tArrPos = dailySub.indexOf("\"temperature_2m_max\":[");
    int wArrPos = dailySub.indexOf("\"weather_code\":[");
    if (tArrPos > 0 && wArrPos > 0) {
      String tStr = dailySub.substring(tArrPos + 22, dailySub.indexOf(']', tArrPos));
      String wStr = dailySub.substring(wArrPos + 16, dailySub.indexOf(']', wArrPos));
      for (int i = 0; i < 3; i++) {
        fcast[i].temp = (int)round(tStr.toFloat());
        int dCode = wStr.toInt();
        String dDesc; decodeWmoCode(dCode, fcast[i].iconType, dDesc);
        fcast[i].dayName = days[(t.tm_wday + i) % 7];
        int c1 = tStr.indexOf(',');
        int c2 = wStr.indexOf(',');
        if (c1 > 0) tStr = tStr.substring(c1 + 1);
        if (c2 > 0) wStr = wStr.substring(c2 + 1);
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
// НАЧАЛО БЛОКА 13.1 ИЗ 25: ЗАПРОСЫ К НЕЙРОСЕТЯМ ИИ (Z.AI, GIGACHAT, DEEPSEEK, QWEN, GEMINI)
// =========================================================================
String parseApiErrorMessage(int httpCode) {
  if (httpCode == 401) return "HTTP 401: Неверный API-ключ";
  if (httpCode == 402) return "HTTP 402: Недостаточно средств на API";
  if (httpCode == 403) return "HTTP 403: Доступ запрещён";
  if (httpCode == 404) return "HTTP 404: Модель не найдена";
  if (httpCode == 429) return "HTTP 429: Лимит запросов ИИ";
  if (httpCode == 503) return "HTTP 503: Сервер ИИ перегружен";
  if (httpCode >= 500) return "HTTP " + String(httpCode) + ": Сбой сервера ИИ";
  return "HTTP ошибка " + String(httpCode);
}

bool refreshGigaChatToken(int timeoutMs) {
  int safeT = constrain(timeoutMs, 10000, 15000);
  if (gigaAccessToken.length() > 20 && millis() < gigaTokenExpires) return true;
  if (aiApiKey.isEmpty()) { lastAiError = "Пустой ключ GigaChat"; return false; }
  if (ESP.getMaxAllocHeap() < 30000) { lastAiError = "Мало RAM (" + String(ESP.getMaxAllocHeap()) + ")"; return false; }  // [v2] порог 24000 -> 30000

  clearSoundQueue();
  cjNote("AI_TOKEN");  // [v2]
  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(safeT / 1000);
  client.setHandshakeTimeout(safeT / 1000);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(safeT);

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
    String payload = (code == 200) ? http.getString() : "";
    http.end();
    client.stop();

    if (code == 200 && payload.length() > 20) {
      int tokPos = payload.indexOf("\"access_token\"");
      if (tokPos >= 0) {
        int q1 = payload.indexOf('"', tokPos + 14);
        int q2 = payload.indexOf('"', q1 + 1);
        if (q1 > 0 && q2 > q1) {
          gigaAccessToken = payload.substring(q1 + 1, q2);
          gigaTokenExpires = millis() + 25UL * 60UL * 1000UL;
          lastAiError = "";
          return true;
        }
      }
      lastAiError = "GigaChat: нет токена";
      return false;
    } else {
      lastAiError = (code < 0) ? ("GigaChat сеть (" + String(code) + ")") : parseApiErrorMessage(code);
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
  if (ESP.getMaxAllocHeap() < 30000) {  // [v2] порог 24000 -> 30000
    lastAiError = "Мало RAM (" + String(ESP.getMaxAllocHeap()) + " Б)";
    return "";
  }
  if (!bypassCooldown && lastAiCallTime != 0 && now - lastAiCallTime < 2000UL) return "";
  lastAiCallTime = now;

  clearSoundQueue();
  cjNote("AI_CALL");  // [v2]
  int safeTimeout = constrain(timeoutMs, 10000, 15000);
  String dot = ".";
  String apiHost = "", apiPath = "", apiModel = "";
  String authHeader = "Bearer " + aiApiKey;

  if (aiProvider == 4) {
    apiHost = "kotbaton-ai" + dot + "ru";
    apiPath = "/";
    apiModel = "gemini-2.5-flash";
  } else if (aiProvider == 3) {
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

  JSONVar body;
  body["model"] = apiModel;
  body["messages"][0]["role"] = "user";
  body["messages"][0]["content"] = prompt;
  body["temperature"] = 0.85;
  body["max_tokens"] = 300;
  if (aiProvider == 0 && !allowThinking) {
    body["thinking"]["type"] = "disabled";
  }
  String jsonReq = JSON.stringify(body);

  for (int attempt = 0; attempt < 2; attempt++) {
    if (attempt > 0) delay(1200);

    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(safeTimeout / 1000);
    client.setHandshakeTimeout(safeTimeout / 1000);
    HTTPClient http;
    http.setReuse(false);
    http.setTimeout(safeTimeout);

    if (http.begin(client, apiHost, 443, apiPath, true)) {
      http.addHeader("Content-Type", "application/json");
      http.addHeader("Accept", "application/json");
      http.addHeader("User-Agent", "KotBatonESP32/7.6Pro");
      http.addHeader("Connection", "close");
      http.addHeader("Authorization", authHeader);

      int code = http.POST(jsonReq);
      String payload = (code == 200) ? http.getString() : "";
      http.end();
      client.stop();

      if (code == 200 && payload.length() > 10) {
        JSONVar resp = JSON.parse(payload);
        payload = "";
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
          return "";
        }
      } else {
        lastAiError = (code < 0) ? ("Таймаут ИИ (" + String(code) + ")") : parseApiErrorMessage(code);
        if (code == 401 && aiProvider == 3) gigaAccessToken = "";
        if (code != 503 && code != 429) return "";
      }
    } else {
      lastAiError = "Ошибка HTTPS";
      return "";
    }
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
  "Не забудь покормить котика на экране Тамагочи — он уже намекает!",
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
  isNetBusy = true;
  clearSoundQueue();
  if (currentPage == 7) {
    aiThought = "Подбираю анекдот...";
    display.fillScreen(C_BG);
    drawAiThoughtPage();
    pushFrame();
  }
  const char* themes[] = {
    "путешествия и отпуск", "кулинарию и еду", "школу и учёбу", "спорт и зарядку",
    "кино и супергероев", "животных в зоопарке", "космос и инопланетян", "историю и древний мир",
    "автомобили и дороги", "музыку и танцы", "рыбалку и природу", "науку и изобретения",
    "магазины и покупки", "погоду и времена года", "сказки и волшебство", "семью и друзей"
  };
  String prompt = "Расскажи 1 короткий, свежий и по-настоящему смешной анекдот или забавную историю на тему: " +
                  String(themes[random(0, 16)]) +
                  "   Без пошлости и грубости. 1-2 коротких предложения без смайлов.";
  String reply = askAiAssistant(prompt, 22000, true, 180, false);
  clearSoundQueue();
  isNetBusy = false;

  bool hasCyr = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);
  if (hasCyr && reply.length() >= 8) {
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
// НАЧАЛО БЛОКА 14 ИЗ 25: ЭКРАН 5 (АНЕКДОТ И ШУТКА ОТ ИИ С АВТОПРОКРУТКОЙ) [160x128]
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
    aiTotalTextLines = countWrappedLines(aiThought, 138);
    aiPageOpenedTime = now;
  }

  const int lineHeight = 13;
  const int visibleLines = 6;
  int extraLines = max(0, aiTotalTextLines - visibleLines);
  int maxScrollPx = extraLines * lineHeight;

  int scrollOffset = 0;
  unsigned long scrollDurationMs = (unsigned long)maxScrollPx * 55UL;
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
  display.fillRoundRect(4, 3, 152, 18, 5, C_DARK_CARD);
  display.drawRoundRect(4, 3, 152, 18, 5, C_CYAN);

  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(10, 16);
  u8g2_for_adafruit_gfx.print(isOfflineMode ? "ШУТКА ОТ КОТА" : "АНЕКДОТ ОТ ИИ");

  display.fillRoundRect(4, 24, 152, 86, 6, C_DARK_CARD);
  display.drawRoundRect(4, 24, 152, 86, 6, C_BLUE);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  drawWrappedUtf8Scrolled(aiThought, 9, 37, 138, lineHeight, scrollOffset, 34, 106);

  if (maxScrollPx > 0) {
    int barTrackH = 76;
    int barH = max(10, (visibleLines * barTrackH) / aiTotalTextLines);
    int barY = 29 + (scrollOffset * (barTrackH - barH)) / maxScrollPx;
    display.fillRoundRect(151, barY, 2, barH, 1, C_CYAN);
  }

  u8g2_for_adafruit_gfx.setForegroundColor(lastAiError.length() > 0 ? C_ORANGE : C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(8, 123);
  if (lastAiError.length() > 0) u8g2_for_adafruit_gfx.print(lastAiError.substring(0, 24));
  else u8g2_for_adafruit_gfx.print("1 тап — новый анекдот");
}
// =========================================================================
// КОНЕЦ БЛОКА 14 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 15 ИЗ 25: ЭКРАН 1 (ЧАСЫ И МИРОВОЕ ВРЕМЯ) И ЭКРАН 8 (КАЛЕНДАРЬ) [160x128]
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
// НАЧАЛО БЛОКА 16 ИЗ 25: ЭКРАН 2 (ПОГОДА — 5 ВКЛАДОК) [160x128]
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
    display.drawBitmap(10, 23, getBigIcon(weatherMain), 32, 32,
                       weatherMain == "Clear" ? C_YELLOW : (weatherMain == "Rain" ? C_BLUE : C_LIGHT));

    char tStr[16];
    snprintf(tStr, sizeof(tStr), "%+.0f", temperature);
    display.setFont(&FreeSansBold12pt7b);
    display.setTextSize(1);
    display.setTextColor(C_WHITE);
    display.getTextBounds(tStr, 0, 0, &x1, &y1, &w, &h);
    int tx = max(48, 138 - (int)w);
    display.setCursor(tx, 48);
    display.print(tStr);
    display.setFont(NULL);

    display.drawCircle(145, 30, 3, C_CYAN);

    display.fillRoundRect(4, 58, 152, 52, 6, C_DARK_CARD);
    display.drawRoundRect(4, 58, 152, 52, 6, C_BLUE);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(10, 75);
    u8g2_for_adafruit_gfx.print(weatherDesc);

    char feelBuf[32];
    snprintf(feelBuf, sizeof(feelBuf), "Влаж: %d%%  Ощ: %+.0f°", humidity, feelsLike);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(10, 98);
    u8g2_for_adafruit_gfx.print(feelBuf);
  }
  else if (weatherSubPage == 1) {
    // 1: МЕТЕОСТАНЦИЯ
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
  u8g2_for_adafruit_gfx.setCursor(8, 123);
  u8g2_for_adafruit_gfx.print("1т:вкладка • 2т:обнов.");
}
// =========================================================================
// КОНЕЦ БЛОКА 16 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 17.1 ИЗ 25: ЭКРАН 13 (ИГРА КАМЕНЬ-НОЖНИЦЫ-БУМАГА) [160x128]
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
// КОНЕЦ БЛОКА 17.1 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 17.2А ИЗ 25: ТАМАГОЧИ-КОТ (ЛОГИКА И ПАМЯТЬ NVS)
// =========================================================================
int catFood   = 85;   // Сытость (0..100%)
int catMood   = 85;   // Настроение / игра (0..100%)
int catEnergy = 90;   // Бодрость / сон (0..100%)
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
  catFood   = prefs.getInt("t_food", 85);
  catMood   = prefs.getInt("t_mood", 85);
  catEnergy = prefs.getInt("t_ener", 90);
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
  catFood   = min(100, catFood + 30);
  catMood   = min(100, catMood + 10);
  addCatXp(15);
  catFeedAnimUntil = millis() + 2400UL;
  catStatusMsg = "+30% Вкусная рыбка!";
  catMsgUntil = millis() + 2400UL;
  playLevelUpMelody();
  saveTamagotchiCat();
}

void playTamagotchiCat() {
  catSleeping = false;
  if (catEnergy < 10) {
    catStatusMsg = "Немного устал, давай спать...";
    catMsgUntil = millis() + 2000UL;
    playTapSound();
    return;
  }
  catMood   = min(100, catMood + 30);
  catEnergy = max(0, catEnergy - 3);
  catFood   = max(0, catFood - 2);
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
    catEnergy = min(100, catEnergy + 35);
    addCatXp(15);
    catStatusMsg = "Котик сладко спит: Zzz...";
  } else {
    catEnergy = min(100, catEnergy + 15);
    catStatusMsg = "Мяу! Я выспался!";
  }
  catMsgUntil = millis() + 2200UL;
  playHappySound();
  saveTamagotchiCat();
}

void updateTamagotchiCat() {
  unsigned long now = millis();
  if (now - lastCatTick < 1800000UL) return; // Раз в 30 минут (в 6 раз медленнее)
  lastCatTick = now;

  if (catSleeping || isSilentNightTime()) {
    catEnergy = min(100, catEnergy + 10);
    catFood   = max(15, catFood - 1);
  } else {
    catFood   = max(0, catFood - 1);
    catMood   = max(0, catMood - 1);
    catEnergy = max(0, catEnergy - 1);
  }
  saveTamagotchiCat();
}
// =========================================================================
// КОНЕЦ БЛОКА 17.2А ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 17.2Б ИЗ 25: ОТРИСОВКА МОРДОЧКИ ТАМАГОЧИ-КОТА [160x128]
// =========================================================================
void drawTamagotchiCatPage() {
  unsigned long now = millis();
  int level = 1 + (catXp / 100);
  display.fillScreen(C_BG);

  // Шапка и полоса XP
  display.fillRoundRect(4, 2, 152, 16, 4, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(now < catLevelUpUntil ? C_YELLOW : C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(8, 14);
  if (now < catLevelUpUntil) {
    u8g2_for_adafruit_gfx.print("НОВЫЙ УРОВЕНЬ! LVL "); u8g2_for_adafruit_gfx.print(level);
  } else {
    u8g2_for_adafruit_gfx.print("КОТ-БАТОН • LVL "); u8g2_for_adafruit_gfx.print(level);
  }

  int xpProg = map(catXp % 100, 0, 100, 0, 152);
  display.fillRect(4, 19, xpProg, 2, C_GREEN);

  bool isHungry = (catFood < 30);
  bool isSad    = (catMood < 30);
  bool isSleepy = (catSleeping || catEnergy < 20);

  // Мягкая пастельно-тёплая шерстка
  uint16_t furPalette[6] = { 0xFD88, 0xFEA0, 0x87FF, 0xFCD6, 0x87F0, 0xC4DF };
  uint16_t furCol = isSleepy ? 0x64DF : furPalette[(level - 1) % 6];
  uint16_t earInner = 0xFB56;

  int cx = 80, cy = 66;
  int bobY = (!isSleepy) ? (int)(sinf(now / 450.0f) * 2.0f) : 0;
  cy += bobY;

  // Аккуратные пушистые ушки с розовыми раковинами
  if (isSad || isSleepy) {
    display.fillTriangle(26, cy - 12, 34, cy - 28, 56, cy - 18, furCol);
    display.fillTriangle(31, cy - 14, 36, cy - 24, 50, cy - 18, earInner);
    display.fillTriangle(134, cy - 12, 126, cy - 28, 104, cy - 18, furCol);
    display.fillTriangle(129, cy - 14, 124, cy - 24, 110, cy - 18, earInner);
  } else {
    display.fillTriangle(28, cy - 10, 38, cy - 36, 60, cy - 18, furCol);
    display.fillTriangle(33, cy - 12, 40, cy - 30, 54, cy - 18, earInner);
    display.fillTriangle(132, cy - 10, 122, cy - 36, 100, cy - 18, furCol);
    display.fillTriangle(127, cy - 12, 120, cy - 30, 106, cy - 18, earInner);
  }

  // Мягкая округлая голова котика
  display.fillRoundRect(28, cy - 21, 104, 54, 26, furCol);
  display.drawRoundRect(28, cy - 21, 104, 54, 26, C_WHITE);

  // Мягкий розовый румянец на щёчках
  display.fillEllipse(44, cy + 8, 8, 4, 0xF9B4);
  display.fillEllipse(116, cy + 8, 8, 4, 0xF9B4);

  // Тонкие аккуратные усики
  display.drawLine(14, cy + 3, 30, cy + 5, C_WHITE);
  display.drawLine(14, cy + 10, 30, cy + 10, C_WHITE);
  display.drawLine(146, cy + 3, 130, cy + 5, C_WHITE);
  display.drawLine(146, cy + 10, 130, cy + 10, C_WHITE);

  // Кавайные большие блестящие глаза
  int lx = 57, rx = 103, ey = cy - 4;
  if (now < catFeedAnimUntil || now < catPlayAnimUntil) {
    // Счастливые дуги ^_^
    for (int t = -1; t <= 1; t++) {
      display.drawLine(lx - 10, ey + 3 + t, lx, ey - 5 + t, C_BG);
      display.drawLine(lx, ey - 5 + t, lx + 10, ey + 3 + t, C_BG);
      display.drawLine(rx - 10, ey + 3 + t, rx, ey - 5 + t, C_BG);
      display.drawLine(rx, ey - 5 + t, rx + 10, ey + 3 + t, C_BG);
    }
  } else if (isSleepy) {
    // Сладкие спящие глазки с ресничками
    display.drawFastHLine(lx - 9, ey, 18, C_BG);
    display.drawFastHLine(lx - 8, ey + 1, 16, C_BG);
    display.drawLine(lx - 9, ey, lx - 12, ey - 3, C_BG);
    display.drawFastHLine(rx - 9, ey, 18, C_BG);
    display.drawFastHLine(rx - 8, ey + 1, 16, C_BG);
    display.drawLine(rx + 9, ey, rx + 12, ey - 3, C_BG);
    display.drawBitmap(130, cy - 30 - ((now / 350) % 6), bmp_zzz, 16, 16, C_CYAN);
  } else if (isHungry || isSad) {
    // Милый жалобный взгляд с большими зрачками и бликами
    display.fillCircle(lx, ey, 11, C_BG);
    display.fillCircle(rx, ey, 11, C_BG);
    display.fillCircle(lx, ey + 1, 8, C_BLUE);
    display.fillCircle(rx, ey + 1, 8, C_BLUE);
    display.fillCircle(lx - 3, ey - 3, 4, C_WHITE);
    display.fillCircle(rx - 3, ey - 3, 4, C_WHITE);
    display.fillCircle(lx + 4, ey + 3, 2, C_CYAN);
    display.fillCircle(rx + 4, ey + 3, 2, C_CYAN);
    // Слегка опущенные бровки «домиком»
    display.drawLine(lx - 9, ey - 13, lx + 4, ey - 15, C_BG);
    display.drawLine(rx + 9, ey - 13, rx - 4, ey - 15, C_BG);
  } else {
    bool blink = ((now % 3800) < 130);
    if (blink) {
      display.fillRoundRect(lx - 10, ey - 1, 20, 3, 1, C_BG);
      display.fillRoundRect(rx - 10, ey - 1, 20, 3, 1, C_BG);
    } else {
      int lookX = (int)(sinf(now / 900.0f) * 2.5f);
      display.fillCircle(lx, ey, 11, C_BG);
      display.fillCircle(rx, ey, 11, C_BG);
      display.fillCircle(lx + lookX, ey + 1, 7, 0x051F);
      display.fillCircle(rx + lookX, ey + 1, 7, 0x051F);
      display.fillCircle(lx - 3 + lookX, ey - 3, 4, C_WHITE);
      display.fillCircle(rx - 3 + lookX, ey - 3, 4, C_WHITE);
      display.fillCircle(lx + 4 + lookX, ey + 4, 2, C_WHITE);
      display.fillCircle(rx + 4 + lookX, ey + 4, 2, C_WHITE);
    }
  }

  // Маленький аккуратный розовый носик-сердечко
  display.fillTriangle(76, cy + 7, 84, cy + 7, 80, cy + 11, 0xF8B2);

  // Милый ротик котика (ω) и анимации рыбки / клубка
  if (now < catFeedAnimUntil) {
    display.fillEllipse(80, cy + 16, 5, 4, 0xF8B2);
    display.drawEllipse(80, cy + 16, 5, 4, C_BG);
    int fx = 122 - ((now / 40) % 20);
    display.fillEllipse(fx, cy + 14, 7, 3, C_CYAN);
    display.fillTriangle(fx + 5, cy + 14, fx + 10, cy + 10, fx + 10, cy + 18, C_CYAN);
  } else if (now < catPlayAnimUntil) {
    display.drawCircle(75, cy + 14, 4, C_BG);
    display.drawCircle(85, cy + 14, 4, C_BG);
    display.fillRect(70, cy + 9, 20, 5, furCol);
    int by = cy + 14 - abs((int)(sinf(now / 150.0f) * 13.0f));
    display.fillCircle(138, by, 6, C_PINK);
    display.drawCircle(138, by, 6, C_YELLOW);
  } else if (isHungry || isSad) {
    display.drawLine(74, cy + 17, 80, cy + 14, C_BG);
    display.drawLine(80, cy + 14, 86, cy + 17, C_BG);
  } else {
    // Мягкая кошачья улыбка ω
    display.drawCircle(75, cy + 13, 4, C_BG);
    display.drawCircle(85, cy + 13, 4, C_BG);
    display.fillRect(70, cy + 8, 20, 5, furCol);
  }

  // Облачко-подсказка желания (появляется только если показатель < 30%)
  if (now >= catFeedAnimUntil && now >= catPlayAnimUntil && !catSleeping) {
    if (isHungry) {
      display.fillRoundRect(124, 23, 30, 15, 4, C_DARK_CARD);
      display.drawRoundRect(124, 23, 30, 15, 4, C_CYAN);
      display.fillEllipse(137, 30, 6, 3, C_CYAN);
      display.fillTriangle(142, 30, 146, 27, 146, 33, C_CYAN);
    } else if (isSad) {
      display.fillRoundRect(124, 23, 30, 15, 4, C_DARK_CARD);
      display.drawRoundRect(124, 23, 30, 15, 4, C_YELLOW);
      display.fillCircle(139, 30, 5, C_PINK);
      display.drawCircle(139, 30, 5, C_YELLOW);
    } else if (isSleepy) {
      display.fillRoundRect(124, 23, 30, 15, 4, C_DARK_CARD);
      display.drawRoundRect(124, 23, 30, 15, 4, C_PURPLE);
      display.fillCircle(139, 30, 4, C_YELLOW);
      display.fillCircle(141, 29, 3, C_DARK_CARD);
    }
  }

  // 3 цветные шкалы (Еда, Игра, Сон)
  display.drawRect(5, 106, 46, 6, C_CYAN);
  display.fillRect(6, 107, map(catFood, 0, 100, 0, 44), 4, C_CYAN);

  display.drawRect(57, 106, 46, 6, C_YELLOW);
  display.fillRect(58, 107, map(catMood, 0, 100, 0, 44), 4, C_YELLOW);

  display.drawRect(109, 106, 46, 6, C_PINK);
  display.fillRect(110, 107, map(catEnergy, 0, 100, 0, 44), 4, C_PINK);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(6, 124);
  if (now < catMsgUntil) u8g2_for_adafruit_gfx.print(catStatusMsg);
  else if (isHungry)     u8g2_for_adafruit_gfx.print("Хочу рыбку! (1 тап)");
  else if (isSad)        u8g2_for_adafruit_gfx.print("Поиграй со мной! (2т)");
  else if (isSleepy)     u8g2_for_adafruit_gfx.print("Хочу спать... (3 тапа)");
  else                   u8g2_for_adafruit_gfx.print("1:Еда  2:Игра  3:Сон");
}
// =========================================================================
// КОНЕЦ БЛОКА 17.2Б ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 18.1 ИЗ 25: ЭКРАНЫ 14 И 15 (3D-КУБИК D6 И 3D-МОНЕТКА) [160x128]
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

  int boxX = 48, boxY = 25, boxS = 62;
  display.fillRoundRect(boxX + 3, boxY + 3, boxS, boxS, 10, 0x6B4D);
  display.fillRoundRect(boxX, boxY, boxS, boxS, 10, C_WHITE);
  display.drawRoundRect(boxX, boxY, boxS, boxS, 10, C_CYAN);
  display.drawRoundRect(boxX + 3, boxY + 3, boxS - 6, boxS - 6, 7, 0xDEFB);

  if (diceD6Value < 0) {
    drawPip3D(boxX + 31, boxY + 31, 7, C_CYAN);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(34, 105);
    u8g2_for_adafruit_gfx.print("Готов к броску!");
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(20, 123);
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
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(58, 15);
  u8g2_for_adafruit_gfx.print("МОНЕТКА");

  int cx = 80, cy = 58, r = 30;
  if (coinState < 0) {
    display.fillRoundRect(cx - r + 2, cy - r + 1, r * 2, r * 2, r, 0xC440);
    display.fillRoundRect(cx - r, cy - r, r * 2, r * 2, r, C_YELLOW);
    display.drawRoundRect(cx - r + 3, cy - r + 3, (r - 3) * 2, (r - 3) * 2, r - 3, 0x9B20);
    u8g2_for_adafruit_gfx.setForegroundColor(0x9B20);
    u8g2_for_adafruit_gfx.setCursor(77, cy + 4);
    u8g2_for_adafruit_gfx.print("?");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(32, 105);
    u8g2_for_adafruit_gfx.print("Орёл или Решка?");
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(16, 123);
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

  int rx = coinSpin ? (5 + abs((int)(sinf(now / 55.0f) * 25.0f))) : r;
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
// =========================================================================
// КОНЕЦ БЛОКА 18.1 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 18.2 ИЗ 25: ЭКРАН 16 (МНОГОГРАННИКИ D12/D20 И ПЕЧЕНЬКА СУДЬБЫ) [160x128]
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

  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PURPLE);
  char title[24];
  snprintf(title, sizeof(title), "ГРАННИК D%d", polyDiceSides);
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(title);
  u8g2_for_adafruit_gfx.setCursor((160 - tw) / 2, 15);
  u8g2_for_adafruit_gfx.print(title);

  int cx = 80, cy = 64, r = 38;
  display.fillCircle(cx, cy, r - 4, C_DARK_CARD);
  drawPolyhedronWire(cx, cy, r, (polyDiceSides == 20) ? 6 : 5, C_PURPLE);

  if (polyDiceValue < 0) {
    display.setFont(&FreeSansBold12pt7b);
    display.setTextSize(1);
    display.setTextColor(C_CYAN);
    display.setCursor(74, 71);
    display.print("?");
    display.setFont(NULL);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(10, 122);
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
// КОНЕЦ БЛОКА 18.2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 19 ИЗ 25: ЭКРАН 10 (КУРСЫ ВАЛЮТ ЦБ РФ) И ЭКРАН 11 (ФАЗЫ ЛУНЫ) [160x128]
// =========================================================================
bool pendingRatesUpdate = false;

void drawCurrencyPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  display.drawRoundRect(4, 2, 152, 18, 5, C_GREEN);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(44, 15);
  u8g2_for_adafruit_gfx.print("КУРСЫ ЦБ РФ");

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(26, 66);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
    return;
  }

  if (pendingRatesUpdate) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(28, 66);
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
    int y = 24 + i * 28;
    display.fillRoundRect(6, y, 148, 24, 5, C_DARK_CARD);
    display.drawRoundRect(6, y, 148, 24, 5, items[i].col);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(items[i].col);
    u8g2_for_adafruit_gfx.setCursor(12, y + 17);
    u8g2_for_adafruit_gfx.print(String(items[i].sym) + " " + String(items[i].code));

    if (items[i].val > 0.01f) {
      String numStr = String(items[i].val, 2) + " ₽";
      int vw = u8g2_for_adafruit_gfx.getUTF8Width(numStr.c_str());
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(148 - vw, y + 17);
      u8g2_for_adafruit_gfx.print(numStr);
    } else {
      u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
      u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
      u8g2_for_adafruit_gfx.setCursor(68, y + 16);
      u8g2_for_adafruit_gfx.print("1т: загрузить");
    }
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 123);
  u8g2_for_adafruit_gfx.print("1 тап — обновить курс");
}

void drawMoonPhasePage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  display.drawRoundRect(4, 2, 152, 18, 5, C_YELLOW);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(48, 15);
  u8g2_for_adafruit_gfx.print("ФАЗЫ ЛУНЫ");

  time_t now = time(nullptr);
  struct tm t;
  int y = 2026, m = 12, d = 18;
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

  int cx = 80, cy = 50, R = 22;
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
    display.fillCircle(cx + 6, cy - 5, 3, 0xD5A0);
    display.fillCircle(cx - 5, cy + 6, 3, 0xD5A0);
  }

  display.fillRoundRect(6, 78, 148, 44, 6, C_DARK_CARD);
  display.drawRoundRect(6, 78, 148, 44, 6, C_BLUE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  int pw = u8g2_for_adafruit_gfx.getUTF8Width(phaseName);
  u8g2_for_adafruit_gfx.setCursor((160 - pw) / 2, 95);
  u8g2_for_adafruit_gfx.print(phaseName);

  char stats[36];
  snprintf(stats, sizeof(stats), "Свет: %d%% • День %d/29", illum, moonAge);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  int sw = u8g2_for_adafruit_gfx.getUTF8Width(stats);
  u8g2_for_adafruit_gfx.setCursor((160 - sw) / 2, 114);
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
// НАЧАЛО БЛОКА 20.2 ИЗ 25: СОБЫТИЯ (ИЮЛЬ — ДЕКАБРЬ) И ЭКРАН 9 [160x128]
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
  time_t now = time(nullptr);
  struct tm t;
  int d = 18, m = 12;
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

  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  display.drawRoundRect(4, 2, 152, 18, 5, C_YELLOW);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(26, 15);
  u8g2_for_adafruit_gfx.print("КАКОЙ СЕГОДНЯ ДЕНЬ");

  display.fillRoundRect(6, 24, 148, 98, 6, C_DARK_CARD);
  display.drawRoundRect(6, 24, 148, 98, 6, C_CYAN);

  char headBuf[40];
  snprintf(headBuf, sizeof(headBuf), "%d %s • %s", d, monGen[m - 1], evType);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  int hw = u8g2_for_adafruit_gfx.getUTF8Width(headBuf);
  u8g2_for_adafruit_gfx.setCursor(max(8, (160 - hw) / 2), 38);
  u8g2_for_adafruit_gfx.print(headBuf);

  display.drawFastHLine(12, 43, 136, C_GRAY);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  drawWrappedUtf8(String(evTitle), 12, 58, 136, 14, 4);
}
// =========================================================================
// КОНЕЦ БЛОКА 20.2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 21 ИЗ 25: ЭКРАН 12 (СОЛНЦЕ И ФОТОЧАС) И ЭКРАН 21 (СИСТЕМА) [160x128]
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
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  display.drawRoundRect(4, 2, 152, 18, 5, C_ORANGE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
  u8g2_for_adafruit_gfx.setCursor(sunSubPage == 0 ? 38 : 22, 15);
  u8g2_for_adafruit_gfx.print(sunSubPage == 0 ? "СОЛНЦЕ И ДЕНЬ" : "СУМЕРКИ И ФОТОЧАС");

  time_t now = time(nullptr);
  struct tm t;
  int y = 2026, m = 12, d = 18, curMin = 720, tzMin = 300;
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

    int cx = 80, hy = 55, rx = 56, ry = 23;
    display.drawFastHLine(14, hy, 132, C_GRAY);
    for (int a = 0; a <= 180; a += 6) {
      float rad = a * PI / 180.0;
      display.drawPixel(cx - (int)(cos(rad) * rx), hy - (int)(sin(rad) * ry), C_YELLOW);
    }

    bool isDay = (curMin >= sr && curMin <= ss && lenToday > 0);
    if (isDay) {
      float prog = (float)(curMin - sr) / (float)max(1, ss - sr);
      float ang = prog * PI;
      int sx = cx - (int)(cos(ang) * rx);
      int sy = hy - (int)(sin(ang) * ry);
      display.fillCircle(sx, sy, 4, C_YELLOW);
      display.drawCircle(sx, sy, 6, C_ORANGE);
    } else {
      display.fillCircle(cx, hy + 6, 3, C_BLUE);
    }

    char bSr[8], bSn[8], bSs[8];
    snprintf(bSr, sizeof(bSr), "%02d:%02d", sr / 60, sr % 60);
    snprintf(bSn, sizeof(bSn), "%02d:%02d", sn / 60, sn % 60);
    snprintf(bSs, sizeof(bSs), "%02d:%02d", ss / 60, ss % 60);

    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(10, 68);  u8g2_for_adafruit_gfx.print(bSr);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(65, 68);  u8g2_for_adafruit_gfx.print(bSn);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(120, 68); u8g2_for_adafruit_gfx.print(bSs);

    display.fillRoundRect(6, 73, 148, 37, 6, C_DARK_CARD);
    char bLen[36];
    snprintf(bLen, sizeof(bLen), "День: %02dч %02dм (%+dм)", lenToday / 60, lenToday % 60, diffMin);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(12, 87);
    u8g2_for_adafruit_gfx.print(bLen);

    int remMin = isDay ? (ss - curMin) : ((curMin < sr) ? (sr - curMin) : (1440 - curMin + sr));
    char bRem[36];
    snprintf(bRem, sizeof(bRem), "%s: %02dч %02dм", isDay ? "До заката" : "До рассвета", remMin / 60, remMin % 60);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(12, 103);
    u8g2_for_adafruit_gfx.print(bRem);

    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(28, 123);
    u8g2_for_adafruit_gfx.print("1 тап — фоточас");
  } else {
    int dawn = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, true);
    int dusk = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, false);
    int ghAm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, true);
    int ghPm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, false);
    int nightLen = 1440 - lenToday;

    display.fillRoundRect(6, 24, 148, 86, 6, C_DARK_CARD);
    display.drawRoundRect(6, 24, 148, 86, 6, C_YELLOW);

    char buf[40];
    snprintf(buf, sizeof(buf), "Сумерки: %02d:%02d-%02d:%02d", dawn / 60, dawn % 60, dusk / 60, dusk % 60);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(10, 41); u8g2_for_adafruit_gfx.print(buf);

    snprintf(buf, sizeof(buf), "Фоточас УТРО до %02d:%02d", ghAm / 60, ghAm % 60);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(10, 60); u8g2_for_adafruit_gfx.print(buf);

    snprintf(buf, sizeof(buf), "Фоточас ВЕЧ  с  %02d:%02d", ghPm / 60, ghPm % 60);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(10, 79); u8g2_for_adafruit_gfx.print(buf);

    snprintf(buf, sizeof(buf), "Длина ночи: %02dч %02dм", nightLen / 60, nightLen % 60);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(10, 98); u8g2_for_adafruit_gfx.print(buf);

    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(28, 123);
    u8g2_for_adafruit_gfx.print("1 тап — к Солнцу");
  }
}

void drawSystemMonitorPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  display.drawRoundRect(4, 2, 152, 18, 5, C_CYAN);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(38, 15);
  u8g2_for_adafruit_gfx.print("СИСТЕМА V7.6 PRO");

  char buf[40];
  display.fillRoundRect(6, 23, 148, 20, 5, C_DARK_CARD);
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(10, 37);
    u8g2_for_adafruit_gfx.print("Wi-Fi: Офлайн-режим");
  } else {
    int rssi = WiFi.RSSI();
    snprintf(buf, sizeof(buf), "Wi-Fi: %d dBm", rssi);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(10, 37);
    u8g2_for_adafruit_gfx.print(buf);

    int bars = (rssi > -55) ? 4 : ((rssi > -67) ? 3 : ((rssi > -78) ? 2 : 1));
    for (int i = 0; i < 4; i++) {
      int bh = 3 + i * 3;
      uint16_t bCol = (i < bars) ? C_GREEN : C_GRAY;
      display.fillRect(122 + i * 6, 40 - bh, 4, bh, bCol);
    }
  }

  display.fillRoundRect(6, 46, 148, 20, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(10, 60);
  u8g2_for_adafruit_gfx.print("IP: ");
  u8g2_for_adafruit_gfx.print((!isOfflineMode && WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "192.168.4.1");

  display.fillRoundRect(6, 69, 148, 20, 5, C_DARK_CARD);
  float chipTemp = temperatureRead();
  uint32_t freeKb = ESP.getFreeHeap() / 1024;
  snprintf(buf, sizeof(buf), "CPU: %.0f°C • RAM: %uK", chipTemp, freeKb);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(10, 83);
  u8g2_for_adafruit_gfx.print(buf);

  display.fillRoundRect(6, 92, 148, 20, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setForegroundColor(micDetected ? C_GREEN : C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(10, 106);
  u8g2_for_adafruit_gfx.print(micDetected ? "Мик: OK" : "Мик: Нет");
  if (micDetected) {
    display.drawRect(68, 98, 80, 8, C_GRAY);
    int mW = (constrain(micLevelPct, 0, 100) * 78) / 100;
    if (mW > 0) {
      uint16_t mCol = (micLevelPct > 70) ? C_RED : ((micLevelPct > 40) ? C_YELLOW : C_GREEN);
      display.fillRect(69, 99, mW, 6, mCol);
    }
  }

  unsigned long upSec = millis() / 1000UL;
  snprintf(buf, sizeof(buf), "Аптайм: %luч %02luм %02lus", upSec / 3600UL, (upSec % 3600UL) / 60UL, upSec % 60UL);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(10, 125);
  u8g2_for_adafruit_gfx.print(buf);
}
// =========================================================================
// КОНЕЦ БЛОКА 21 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 21.5А ИЗ 25: ЭКРАН 7 — БИОРИТМЫ ДНЯ [160x128]
// =========================================================================
int bioSubPage = 0; // 0 = шкалы «Сегодня», 1 = график на 7 дней

long calcJulianDayNum(int y, int m, int d) {
  if (m <= 2) { y -= 1; m += 12; }
  int a = y / 100;
  int b = 2 - a + (a / 4);
  return (long)(365.25 * (y + 4716)) + (long)(30.6001 * (m + 1)) + d + b - 1524;
}

void drawBiorhythmsPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  display.drawRoundRect(4, 2, 152, 18, 5, C_PINK);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(44, 15);
  u8g2_for_adafruit_gfx.print("БИОРИТМЫ ДНЯ");

  if (birthYear < 1900 || birthMonth < 1 || birthDay < 1) {
    display.fillRoundRect(6, 26, 148, 86, 6, C_DARK_CARD);
    display.drawRoundRect(6, 26, 148, 86, 6, C_CYAN);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(26, 46);
    u8g2_for_adafruit_gfx.print("Дата не задана!");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(12, 66);
    u8g2_for_adafruit_gfx.print("Укажите дату рождения");
    u8g2_for_adafruit_gfx.setCursor(12, 82);
    u8g2_for_adafruit_gfx.print("в веб-пульте на вкладке");
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(12, 98);
    u8g2_for_adafruit_gfx.print("«Настройки» -> Биоритмы");
    return;
  }

  time_t now = time(nullptr);
  struct tm t;
  int cy = 2026, cm = 12, cd = 18;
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
      int y = 23 + i * 25;
      display.fillRoundRect(6, y, 148, 22, 4, C_DARK_CARD);
      u8g2_for_adafruit_gfx.setForegroundColor(bars[i].col);
      u8g2_for_adafruit_gfx.setCursor(10, y + 11);
      u8g2_for_adafruit_gfx.print(bars[i].name);

      char pctStr[8];
      snprintf(pctStr, sizeof(pctStr), "%d%%", bars[i].pct);
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(124, y + 11);
      u8g2_for_adafruit_gfx.print(pctStr);

      display.drawRoundRect(10, y + 14, 140, 6, 2, C_GRAY);
      int fillW = (bars[i].pct * 136) / 100;
      if (fillW > 2) display.fillRoundRect(12, y + 15, fillW, 4, 1, bars[i].col);
    }

    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    char sumBuf[36];
    snprintf(sumBuf, sizeof(sumBuf), "Тонус: %d%% (Дней: %ld)", avgPct, daysAlive);
    u8g2_for_adafruit_gfx.setCursor(10, 110);
    u8g2_for_adafruit_gfx.print(sumBuf);

    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(16, 124);
    u8g2_for_adafruit_gfx.print("1 тап — график на 7 дней");
  } else {
    display.fillRoundRect(6, 23, 148, 86, 5, C_DARK_CARD);
    display.drawRoundRect(6, 23, 148, 86, 5, C_BLUE);

    int midY = 66;
    display.drawFastHLine(12, midY, 136, C_GRAY);
    for (int dOff = 0; dOff <= 6; dOff++) {
      int gx = 16 + dOff * 21;
      display.drawFastVLine(gx, 28, 70, 0x2104);
      u8g2_for_adafruit_gfx.setForegroundColor(dOff == 0 ? C_YELLOW : C_LIGHT);
      char dLbl[8];
      if (dOff == 0) snprintf(dLbl, sizeof(dLbl), "Сег");
      else snprintf(dLbl, sizeof(dLbl), "+%d", dOff);
      u8g2_for_adafruit_gfx.setCursor(gx - 6, 106);
      u8g2_for_adafruit_gfx.print(dLbl);
    }

    const double periods[3] = { 23.0, 28.0, 33.0 };
    const uint16_t cols[3]   = { C_GREEN, C_PINK, C_CYAN };
    for (int c = 0; c < 3; c++) {
      int prevX = -1, prevY = -1;
      for (int step = 0; step <= 24; step++) {
        double dShift = (step * 6.0) / 24.0;
        double val = sin(2.0 * PI * ((double)daysAlive + dShift) / periods[c]);
        int px = 16 + (step * 126) / 24;
        int py = midY - (int)round(val * 32.0);
        if (prevX >= 0) {
          display.drawLine(prevX, prevY, px, py, cols[c]);
        }
        prevX = px; prevY = py;
      }
    }

    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(16, 124);
    u8g2_for_adafruit_gfx.print("1 тап — шкалы «Сегодня»");
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 21.5А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 21.5Б-1 ИЗ 25: ОРАКУЛ КОТА — БАЗЫ ТАРО И РУН ОДИНА (PROGMEM)
// =========================================================================
int oracleMode = 0;      // 0 = Таро (22), 1 = Руны Одина (24), 2 = И-Цзин (64)
int oracleCardIdx = -1;  // -1 = ожидание броска
bool oracleSpinning = false;
unsigned long oracleSpinStart = 0;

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
// =========================================================================
// КОНЕЦ БЛОКА 21.5Б-1 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 21.5Б-2 ИЗ 25: ОРАКУЛ КОТА — РЕНДЕР И АВТОПРОКРУТКА [160x128]
// =========================================================================
const uint8_t runeStrokes[24][16] PROGMEM = {
  {6,30,6,2, 6,14,16,4, 6,22,16,12, 0,0,0,0},      // Феху
  {4,30,4,4, 4,4,14,10, 14,10,16,30, 0,0,0,0},     // Уруз
  {6,30,6,2, 6,10,16,16, 16,16,6,22, 0,0,0,0},     // Турисаз
  {6,30,6,2, 6,6,16,12, 6,14,16,20, 0,0,0,0},      // Ансуз
  {6,30,6,2, 6,4,16,10, 16,10,6,16, 6,16,16,30},   // Райдо
  {15,4,5,16, 5,16,15,28, 0,0,0,0, 0,0,0,0},       // Кеназ
  {4,4,16,28, 16,4,4,28, 0,0,0,0, 0,0,0,0},        // Гебо
  {6,30,6,2, 6,4,16,11, 16,11,6,18, 0,0,0,0},      // Вуньо
  {5,30,5,2, 15,30,15,2, 5,12,15,20, 0,0,0,0},     // Хагалаз
  {10,30,10,2, 4,12,16,20, 0,0,0,0, 0,0,0,0},      // Наутиз
  {10,30,10,2, 0,0,0,0, 0,0,0,0, 0,0,0,0},         // Иса
  {10,2,4,12, 4,12,12,16, 10,30,16,20, 16,20,8,16}, // Йера
  {10,30,10,2, 10,2,16,8, 10,30,4,24, 0,0,0,0},    // Эйваз
  {4,30,4,2, 4,2,14,8, 14,8,8,16, 8,16,14,24},     // Перт
  {10,30,10,2, 10,14,3,4, 10,14,17,4, 0,0,0,0},    // Альгиз
  {14,2,5,14, 5,14,15,18, 15,18,6,30, 0,0,0,0},    // Соулу
  {10,30,10,2, 10,2,3,10, 10,2,17,10, 0,0,0,0},    // Тейваз
  {6,30,6,2, 6,4,15,10, 15,10,6,16, 6,16,15,23},   // Беркана
  {5,30,5,4, 15,30,15,4, 5,4,10,12, 15,4,10,12},   // Эваз
  {5,30,5,2, 15,30,15,2, 5,4,15,14, 15,4,5,14},    // Манназ
  {6,30,6,2, 6,2,16,12, 0,0,0,0, 0,0,0,0},        // Лагуз
  {10,6,4,16, 4,16,10,26, 10,26,16,16, 16,16,10,6}, // Ингуз
  {10,2,3,12, 3,12,16,28, 10,2,17,12, 17,12,4,28}, // Одал
  {4,30,4,2, 16,30,16,2, 4,2,16,30, 16,2,4,30}     // Дагаз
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

unsigned long oracleTextStart = 0;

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
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  display.drawRoundRect(4, 2, 152, 18, 5, C_PURPLE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PURPLE);
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(modeTitles[oracleMode]);
  u8g2_for_adafruit_gfx.setCursor((160 - tw) / 2, 15);
  u8g2_for_adafruit_gfx.print(modeTitles[oracleMode]);

  if (oracleCardIdx < 0) {
    display.fillRoundRect(42, 26, 76, 66, 8, C_DARK_CARD);
    display.drawRoundRect(42, 26, 76, 66, 8, C_YELLOW);
    drawStarShape(80, 59, 20, C_PURPLE);
    drawStarShape(80, 59, 9, C_YELLOW);

    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(16, 106);
    u8g2_for_adafruit_gfx.print("Загадай вопрос Коту...");
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(10, 123);
    u8g2_for_adafruit_gfx.print("1т: Гадать • 2т: Сменить");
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

  // Левая зона: знак / руна / гексаграмма
  display.fillRoundRect(6, 24, 34, 86, 5, C_DARK_CARD);
  display.drawRoundRect(6, 24, 34, 86, 5, C_YELLOW);

  if (oracleMode == 1) {
    int rIdx = idx % 24;
    for (int s = 0; s < 4; s++) {
      uint8_t x1 = pgm_read_byte(&runeStrokes[rIdx][s * 4]);
      uint8_t y1 = pgm_read_byte(&runeStrokes[rIdx][s * 4 + 1]);
      uint8_t x2 = pgm_read_byte(&runeStrokes[rIdx][s * 4 + 2]);
      uint8_t y2 = pgm_read_byte(&runeStrokes[rIdx][s * 4 + 3]);
      if (x1 == 0 && y1 == 0 && x2 == 0 && y2 == 0) continue;
      display.drawLine(13 + x1, 50 + y1, 13 + x2, 50 + y2, C_CYAN);
      display.drawLine(14 + x1, 50 + y1, 14 + x2, 50 + y2, C_CYAN);
    }
  } else if (oracleMode == 2) {
    for (int l = 0; l < 6; l++) {
      int ly = 44 + l * 8;
      bool solid = ((idx >> l) & 1) == 1;
      if (solid) {
        display.fillRect(11, ly, 24, 3, C_YELLOW);
      } else {
        display.fillRect(11, ly, 10, 3, C_CYAN);
        display.fillRect(25, ly, 10, 3, C_CYAN);
      }
    }
  } else {
    drawStarShape(23, 67, 11, C_YELLOW);
  }

  // Правая зона: название и плавная прокрутка толкования
  display.fillRoundRect(44, 24, 110, 86, 5, C_DARK_CARD);
  display.drawRoundRect(44, 24, 110, 86, 5, C_BLUE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(49, 36);
  u8g2_for_adafruit_gfx.print(oracleSpinning ? "Тяну знак..." : cardTitle);
  display.drawFastHLine(48, 39, 102, C_GRAY);

  if (!oracleSpinning) {
    const int boxW = 98;
    const int lineH = 12;
    const int visLines = 5;
    int totalLines = countWrappedLines(cardDesc, boxW);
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
    drawWrappedUtf8Scrolled(cardDesc, 49, 51, boxW, lineH, scrollPx, 48, 105);
  }

  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(10, 123);
  u8g2_for_adafruit_gfx.print("1т: Ещё • 2т: Таро/Руны");
}
// =========================================================================
// КОНЕЦ БЛОКА 21.5Б-2 ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.1А ИЗ 25: ОРИГИНАЛЬНЫЕ ЖИВЫЕ ОБОИ (АДАПТЕР 240->160x128 И НЕБО)
// =========================================================================
struct PostcardScaler240 {
  inline int sx(int x) const { return (x * 160) / 240; }
  inline int sy(int y) const { return (y * 128) / 240; }
  inline int sw(int x, int w) const { int x1 = sx(x), x2 = sx(x + w); return max(1, x2 - x1); }
  inline int sh(int y, int h) const { int y1 = sy(y), y2 = sy(y + h); return max(1, y2 - y1); }

  void fillScreen(uint16_t c) { display.fillScreen(c); }
  void drawPixel(int x, int y, uint16_t c) { display.drawPixel(sx(x), sy(y), c); }
  void drawFastHLine(int x, int y, int w, uint16_t c) { display.drawFastHLine(sx(x), sy(y), sw(x, w), c); }
  void drawFastVLine(int x, int y, int h, uint16_t c) { display.drawFastVLine(sx(x), sy(y), sh(y, h), c); }
  void drawLine(int x0, int y0, int x1, int y1, uint16_t c) { display.drawLine(sx(x0), sy(y0), sx(x1), sy(y1), c); }
  void drawRect(int x, int y, int w, int h, uint16_t c) { display.drawRect(sx(x), sy(y), sw(x, w), sh(y, h), c); }
  void fillRect(int x, int y, int w, int h, uint16_t c) { display.fillRect(sx(x), sy(y), sw(x, w), sh(y, h), c); }
  void drawRoundRect(int x, int y, int w, int h, int r, uint16_t c) { display.drawRoundRect(sx(x), sy(y), sw(x, w), sh(y, h), max(1, (r * 140) / 240), c); }
  void fillRoundRect(int x, int y, int w, int h, int r, uint16_t c) { display.fillRoundRect(sx(x), sy(y), sw(x, w), sh(y, h), max(1, (r * 140) / 240), c); }
  void drawCircle(int x, int y, int r, uint16_t c) { display.drawCircle(sx(x), sy(y), max(1, (r * 140) / 240), c); }
  void fillCircle(int x, int y, int r, uint16_t c) { display.fillCircle(sx(x), sy(y), max(1, (r * 140) / 240), c); }
  void drawEllipse(int x, int y, int rx, int ry, uint16_t c) { display.drawEllipse(sx(x), sy(y), max(1, (rx * 160) / 240), max(1, (ry * 128) / 240), c); }
  void fillEllipse(int x, int y, int rx, int ry, uint16_t c) { display.fillEllipse(sx(x), sy(y), max(1, (rx * 160) / 240), max(1, (ry * 128) / 240), c); }
  void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
    display.fillTriangle(sx(x0), sy(y0), sx(x1), sy(y1), sx(x2), sy(y2), c);
  }
};
PostcardScaler240 spr;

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
// НАЧАЛО БЛОКА 22.1Б ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (ДЕТАЛЬНЫЕ ЭЛЕМЕНТЫ ЛАНДШАФТА)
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

// Объёмный воздушный шарик (вместо прямоугольников)
void drawPixelBalloon(int cx, int cy, uint16_t col) {
  spr.fillEllipse(cx, cy, 6, 8, col);
  spr.drawEllipse(cx, cy, 6, 8, 0x0841);
  spr.fillRect(cx - 3, cy - 4, 2, 3, 0xFFFF);
  spr.fillTriangle(cx - 2, cy + 8, cx + 2, cy + 8, cx, cy + 10, col);
  spr.drawLine(cx, cy + 10, cx - 2, cy + 22, 0xDEFB);
}

// Детализированная тыква для огорода
void drawPixelPumpkin(int cx, int cy) {
  spr.fillEllipse(cx, cy, 6, 5, 0xFD20);
  spr.drawEllipse(cx, cy, 6, 5, 0x0841);
  spr.drawFastVLine(cx - 2, cy - 4, 8, 0xB382);
  spr.drawFastVLine(cx + 2, cy - 4, 8, 0xB382);
  spr.fillRect(cx - 1, cy - 7, 2, 2, 0x1544);
}

// Пушистый камыш с листьями
void drawPixelReed(int x, int yBot, int h) {
  spr.drawFastVLine(x, yBot - h, h, 0x1544);
  spr.drawLine(x, yBot - h / 2, x - 4, yBot - h / 2 - 6, 0x2EE6);
  spr.drawLine(x, yBot - h / 3, x + 4, yBot - h / 3 - 5, 0x2EE6);
  spr.fillRoundRect(x - 2, yBot - h - 2, 5, 7, 2, 0x6283);
  spr.drawRoundRect(x - 2, yBot - h - 2, 5, 7, 2, 0x0841);
}
// =========================================================================
// КОНЕЦ БЛОКА 22.1Б ИЗ 25
// =========================================================================

// =========================================================================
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

  spr.fillRect(96, 81, 48, 11, 0x1B5B);
  spr.drawRect(96, 81, 48, 11, 0xFFE0);
  
// =========================================================================
// КОНЕЦ БЛОКА 22.2А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 22.2Б ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 0: ВОКЗАЛ — ЧАСТЬ 2)
// =========================================================================
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(0xFFFF);
  u8g2_for_adafruit_gfx.setCursor(62, 48);
  u8g2_for_adafruit_gfx.print("ВОКЗАЛ");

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
  // Скамейка со спинкой и урна на перроне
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
    const int wagonDoorX = 66; // Координата открытых дверей вагона при остановке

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
// НАЧАЛО БЛОКА 22.3А ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 1: МЕГАПОЛИС)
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
// КОНЕЦ БЛОКА 22.3Б-1 ИЗ 25
// =========================================================================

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
      // Луна и звёзды ночью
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
      // Солнце с лучами утром и днём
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
    // Плывущие облака строго внутри стекла окна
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

  // Дождь или снег за окном (строго внутри рамы 68..162, 25..124)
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

  // Книжная полка с корешками и полосками на книгах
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

  // Камин со свечой в подсвечнике и мерцающим ореолом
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
// НАЧАЛО БЛОКА 22.4А ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 3: ЯПОНСКИЙ ДВОРИК)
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

  // Детализированный горбатый мостик с настилом, перилами и балясинами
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
// КОНЕЦ БЛОКА 22.4А ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 22.4Б-1 ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 4: СЕВЕРНЫЙ ПОЛЮС)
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
// КОНЕЦ БЛОКА 22.4Б-1 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 22.4Б-2 ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 5: ГОРНОЕ ОЗЕРО)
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
  {0,0,0,1,1,1,0,1,1,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0},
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
// КОНЕЦ БЛОКА 22.4Б-2 ИЗ 25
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
// Ребристый кактус сагуаро с цветком
void drawDesertCactusSmall(int x, int y, uint16_t col) {
  spr.fillRoundRect(x - 4, y - 15, 8, 15, 3, col);
  spr.drawRoundRect(x - 4, y - 15, 8, 15, 3, 0x0841);
  spr.drawFastVLine(x, y - 13, 11, 0x1544);
  spr.fillRoundRect(x - 9, y - 12, 5, 4, 2, col);
  spr.fillRoundRect(x - 9, y - 17, 4, 7, 2, col);
  spr.drawRoundRect(x - 9, y - 17, 4, 7, 2, 0x0841);
  spr.fillRoundRect(x + 4, y - 10, 5, 4, 2, col);
  spr.fillRoundRect(x + 5, y - 15, 4, 7, 2, col);
  spr.drawRoundRect(x + 5, y - 15, 4, 7, 2, 0x0841);
  spr.fillRect(x - 1, y - 17, 3, 2, 0xE041);
}

// Округлый кустик перекати-поле (вместо веера из прямых линий)
void drawDesertThorn(int x, int y) {
  spr.fillCircle(x, y - 4, 4, 0x9B26);
  spr.drawCircle(x, y - 4, 4, 0x5A23);
  spr.drawPixel(x - 1, y - 5, 0xC444);
  spr.drawPixel(x + 2, y - 3, 0x7A21);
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
  // Ступени кладки на пирамидах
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
  drawPixelReed(158, 164, 10);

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
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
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
      if (season == 2 || season == 3) {
        drawPixelPumpkin(gx + 6, 157);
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
// НАЧАЛО БЛОКА 22.6Б ИЗ 25: ЖИВЫЕ ОТКРЫТКИ 16-BIT (БИОМ 9: ЛЕСНАЯ ПОЛЯНА)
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
// КОНЕЦ БЛОКА 22.6Б ИЗ 25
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

const uint8_t spr_sheep[9][12] PROGMEM = {
  {0,0,1,1,1,1,1,1,0,0,0,0},{0,1,2,2,2,2,2,2,1,1,1,0},{1,2,2,2,2,2,2,2,1,4,4,1},
  {1,2,2,2,2,2,2,2,1,4,1,1},{0,1,2,2,2,2,2,2,1,1,0,0},{0,0,1,1,1,1,1,1,0,0,0,0},
  {0,0,1,4,1,0,1,4,1,0,0,0},{0,0,1,1,1,0,1,1,1,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0}
};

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
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(0xDEFB);
  u8g2_for_adafruit_gfx.setCursor(44, 62);
  u8g2_for_adafruit_gfx.print("23");
  u8g2_for_adafruit_gfx.setForegroundColor(0xD242);
  u8g2_for_adafruit_gfx.setCursor(62, 62);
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
  int h1y = 78 + (int)(cosf(ms / 450.0f) * 6);
  int h2x = 158 + (int)(cosf(ms / 820.0f) * 22);
  int h2y = 72 + (int)(sinf(ms / 490.0f) * 6);
  drawSprite16(&spr_cute_heart[0][0], 17, 11, h1x, h1y, 2, false);
  drawSprite16(&spr_cute_heart[0][0], 17, 11, h2x, h2y, 2, true, 14, 0xE041);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(0x0841);
  u8g2_for_adafruit_gfx.setCursor(52, 17); u8g2_for_adafruit_gfx.print("С 8 МАРТА!");
  u8g2_for_adafruit_gfx.setForegroundColor(0xFFE0);
  u8g2_for_adafruit_gfx.setCursor(51, 16); u8g2_for_adafruit_gfx.print("С 8 МАРТА!");
}

void drawHoliday5_May1(uint32_t ms) {
  spr.fillScreen(0x4DFD);
  drawPixelTree(28, 174, 0xFB38, 0xFDDC); drawPixelTree(212, 174, 0x35C6, 0x4EC7);
  spr.drawLine(126, 168, 152, 36, 0x6283);
  for (int i = 0; i < 64; i++) {
    int fx = 152 + i, fy = 38 + (i / 6) + (int)(sinf(ms / 350.0f + i * 0.12f) * 3);
    spr.drawFastVLine(fx, fy, 11, 0xFFFF); spr.drawFastVLine(fx, fy + 11, 11, 0x001F); spr.drawFastVLine(fx, fy + 22, 11, 0xE041);
  }

  int by = 148 - ((ms / 45) % 170);
  int sway = (int)(sinf(ms / 320.0f) * 4);
  drawPixelBalloon(118 + sway, by, 0xE041);
  drawPixelBalloon(136 - sway, by + 10, 0x3B9F);
  drawPixelBalloon(152 + sway, by - 4, 0xFFE0);

  spr.fillRect(0, 174, 240, 66, 0x4EC7);
  uint16_t coats[4] = {0x1B5B, 0xE041, 0x2EE6, 0xFB38};
  int walkF = (ms / 220) % 2;
  for (int p = 0; p < 4; p++) drawSprite16(&spr_person[walkF][0][0], 12, 18, 42 + p * 48, 170, 2, false, 11, coats[p]);

  spr.fillRect(46, 128, 76, 22, 0xE041);
  spr.drawRect(46, 128, 76, 22, 0xFFE0);
  spr.drawFastVLine(48, 150, 20, 0x7A21);
  spr.drawFastVLine(119, 150, 20, 0x7A21);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(0xFFFF);
  u8g2_for_adafruit_gfx.setCursor(38, 78);
  u8g2_for_adafruit_gfx.print("1 МАЯ!");
}
// =========================================================================
// КОНЕЦ БЛОКА 22.8Б-1 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 22.8Б-2А ИЗ 25: ПРАЗДНИЧНАЯ ОТКРЫТКА 9 МАЯ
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

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(0x0841);
  u8g2_for_adafruit_gfx.setCursor(54, 17); u8g2_for_adafruit_gfx.print("С 9 МАЯ!");
  u8g2_for_adafruit_gfx.setForegroundColor(0xFFE0);
  u8g2_for_adafruit_gfx.setCursor(53, 16); u8g2_for_adafruit_gfx.print("С 9 МАЯ!");
}
// =========================================================================
// КОНЕЦ БЛОКА 22.8Б-2А ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 22.8Б-2Б ИЗ 25: ДИСПЕТЧЕР ЖИВЫХ ОТКРЫТОК (ЧИСТЫЙ ЭКРАН БЕЗ НАДПИСЕЙ)
// =========================================================================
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

  if (isRain && biome != 2 && biome != 6 && biome != 10) {
    uint8_t season = getPostcardSeason(month);
    for (int i = 0; i < 22; i++) {
      int rx = (i * 31 + (ms / 25)) % 240, ry = (i * 23 + (ms / 15)) % 230;
      if (season == 0) spr.fillRect(rx, ry, 2, 2, 0xFFFF);
      else             spr.drawLine(rx, ry, rx - 2, ry + 5, 0x8DFD);
    }
  }
}

void drawPostcardBiome() {
  uint32_t ms = millis();
  if (lastPostcardAutoSwitch == 0) lastPostcardAutoSwitch = ms;

  if (forcedHolidayCode == 0 && (ms - lastPostcardAutoSwitch >= POSTCARD_AUTO_INTERVAL_MS)) {
    lastPostcardAutoSwitch = ms;
    forcedDayPhase = -1;
    forcedSeason = -1;
    forcedWeather = -1;
    biomeIndex = getNextUniqueBiome();
  }

  uint8_t hour = 12, minute = 0, day = 13, month = 12;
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
// =========================================================================
// КОНЕЦ БЛОКА 22.8Б-2Б ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 23.1А ИЗ 25: МАГИЧЕСКИЙ КВАДРАТ (17) И ТЕЛЕПАТ (18) [160x128]
// =========================================================================

// ------------------- ЭКРАН 17: МАГИЧЕСКИЙ КВАДРАТ -------------------
int magicStep = -1; // -1 = заставка ожидания
int magicChosenSym = 0;

void resetMagicSquareGame() {
  magicStep = -1;
  magicChosenSym = random(0, 6);
}

void drawMagicSymbol(int idx, int cx, int cy, int r, uint16_t col) {
  idx = idx % 6;
  if (idx == 0) drawStarShape(cx, cy, r, col);
  else if (idx == 1) drawHeartShape(cx, cy, r, col);
  else if (idx == 2) {
    display.fillTriangle(cx, cy - r, cx + r, cy, cx, cy + r, col);
    display.fillTriangle(cx, cy - r, cx - r, cy, cx, cy + r, col);
  } else if (idx == 3) {
    display.fillCircle(cx, cy, r, col);
    display.fillCircle(cx + r / 2, cy - r / 3, (r * 3) / 4, C_DARK_CARD);
  } else if (idx == 4) {
    display.fillTriangle(cx, cy - r, cx - r, cy + r, cx + r, cy + r, col);
    display.fillTriangle(cx, cy + r, cx - r, cy - r / 2, cx + r, cy - r / 2, col);
  } else {
    display.drawCircle(cx, cy, r, col);
    display.drawCircle(cx, cy, r - 2, col);
    display.fillCircle(cx, cy, r / 3, C_YELLOW);
  }
}

void drawMagicSquarePage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(28, 15);
  u8g2_for_adafruit_gfx.print("МАГИЧЕСКИЙ КВАДРАТ");

  uint16_t symCols[6] = { C_YELLOW, C_RED, C_CYAN, C_GREEN, C_PINK, C_ORANGE };

  if (magicStep == -1) {
    display.fillRoundRect(6, 24, 148, 86, 6, C_DARK_CARD);
    display.drawRoundRect(6, 24, 148, 86, 6, C_PINK);
    drawMagicSymbol(0, 80, 50, 12, C_YELLOW);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(16, 78);
    u8g2_for_adafruit_gfx.print("Угадаю твой символ!");
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(26, 94);
    u8g2_for_adafruit_gfx.print("1 тап — начать");
    return;
  }

  if (magicStep == 0) {
    display.fillRoundRect(6, 24, 148, 86, 6, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(12, 42);
    u8g2_for_adafruit_gfx.print("1. Задумай число 10..99");
    u8g2_for_adafruit_gfx.setCursor(12, 58);
    u8g2_for_adafruit_gfx.print("2. Вычти из него сумму");
    u8g2_for_adafruit_gfx.setCursor(12, 72);
    u8g2_for_adafruit_gfx.print("   его цифр (напр. 23-5)");
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(12, 92);
    u8g2_for_adafruit_gfx.print("Запомни результат!");
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(22, 123);
    u8g2_for_adafruit_gfx.print("1 тап — к таблице");
  } else if (magicStep >= 1 && magicStep <= 3) {
    int startNum = (magicStep - 1) * 30;
    for (int i = 0; i < 30; i++) {
      int num = startNum + i;
      int col = i % 5;
      int row = i / 5;
      int x = 5 + col * 30;
      int y = 23 + row * 14;
      int sym = (num % 9 == 0 && num > 0 && num <= 81) ? magicChosenSym : ((num * 7 + 3) % 6);
      if (sym == magicChosenSym && !(num % 9 == 0 && num > 0 && num <= 81)) sym = (sym + 1) % 6;

      char nb[6];
      snprintf(nb, sizeof(nb), "%2d", num);
      u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
      u8g2_for_adafruit_gfx.setCursor(x, y + 10);
      u8g2_for_adafruit_gfx.print(nb);
      drawMagicSymbol(sym, x + 20, y + 6, 4, symCols[sym]);
    }
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    char foot[32];
    snprintf(foot, sizeof(foot), "Стр %d/3 • 1 тап: далее", magicStep);
    u8g2_for_adafruit_gfx.setCursor(14, 123);
    u8g2_for_adafruit_gfx.print(foot);
  } else {
    display.fillRoundRect(22, 26, 116, 78, 8, C_DARK_CARD);
    display.drawRoundRect(22, 26, 116, 78, 8, C_YELLOW);
    drawMagicSymbol(magicChosenSym, 80, 62, 18, symCols[magicChosenSym]);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(38, 96);
    u8g2_for_adafruit_gfx.print("ЭТО ОН! МЯУ!");
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(22, 123);
    u8g2_for_adafruit_gfx.print("1 тап — сыграть ещё");
  }
}

// ------------------- ЭКРАН 18: ДВОИЧНЫЙ ТЕЛЕПАТ (1..63) -------------------
int telepathStep = -1; // -1 = заставка ожидания
int telepathSum = 0;

void resetTelepathGame() {
  telepathStep = -1;
  telepathSum = 0;
}

void drawTelepathPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(30, 15);
  u8g2_for_adafruit_gfx.print("КОТ-ТЕЛЕПАТ 1..63");

  if (telepathStep == -1) {
    display.fillRoundRect(6, 24, 148, 86, 6, C_DARK_CARD);
    display.drawRoundRect(6, 24, 148, 86, 6, C_CYAN);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(14, 46);
    u8g2_for_adafruit_gfx.print("Загадай число от 1 до 63");
    u8g2_for_adafruit_gfx.setCursor(14, 64);
    u8g2_for_adafruit_gfx.print("Отвечай по карточкам:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(14, 80);
    u8g2_for_adafruit_gfx.print("1 тап = ДА • 2 тапа = НЕТ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(26, 98);
    u8g2_for_adafruit_gfx.print("1 тап — начать");
    return;
  }

  if (telepathStep < 6) {
    int bitMask = (1 << telepathStep);
    display.fillRoundRect(4, 23, 152, 86, 6, C_DARK_CARD);
    display.drawRoundRect(4, 23, 152, 86, 6, C_BLUE);

    int idx = 0;
    for (int n = 1; n <= 63; n++) {
      if (n & bitMask) {
        int col = idx % 8;
        int row = idx / 8;
        char b[4];
        snprintf(b, sizeof(b), "%2d", n);
        u8g2_for_adafruit_gfx.setForegroundColor((row % 2 == 0) ? C_WHITE : C_CYAN);
        u8g2_for_adafruit_gfx.setCursor(8 + col * 18, 37 + row * 18);
        u8g2_for_adafruit_gfx.print(b);
        idx++;
      }
    }

    char foot[36];
    snprintf(foot, sizeof(foot), "Карта %d/6 • 1:ДА 2:НЕТ", telepathStep + 1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(10, 123);
    u8g2_for_adafruit_gfx.print(foot);
  } else {
    display.fillRoundRect(16, 26, 128, 78, 8, C_DARK_CARD);
    display.drawRoundRect(16, 26, 128, 78, 8, C_GREEN);

    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(44, 44);
    u8g2_for_adafruit_gfx.print("Твоё число:");

    char res[8];
    snprintf(res, sizeof(res), "%d", telepathSum == 0 ? 63 : telepathSum);
    display.setFont(&FreeSansBold18pt7b);
    display.setTextSize(1);
    display.setTextColor(C_YELLOW);
    int16_t x1, y1; uint16_t w, h;
    display.getTextBounds(res, 0, 0, &x1, &y1, &w, &h);
    display.setCursor((160 - w) / 2 - 2, 86);
    display.print(res);
    display.setFont(NULL);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    u8g2_for_adafruit_gfx.setCursor(22, 123);
    u8g2_for_adafruit_gfx.print("1 тап — сыграть ещё");
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 23.1А ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 23.1Б ИЗ 25: АЛХИМИК (19) И СТРАНА — ЖИВОТНОЕ (20) [160x128]
// =========================================================================

// ------------------- ЭКРАН 19: АЛХИМИК 32 ЭЛЕМЕНТА -------------------
const char* const alchNames[32] PROGMEM = {
  "Вода", "Огонь", "Земля", "Воздух",
  "Пар", "Лава", "Пыль", "Дождь",
  "Грязь", "Энергия", "Камень", "Облако",
  "Болото", "Растение", "Дерево", "Песок",
  "Стекло", "Металл", "Инструмент", "Человек",
  "Дом", "Кот", "Рыба", "Дракон",
  "Робот", "Космос", "Звезда", "Солнце",
  "Молния", "Шторм", "Жизнь", "Золото"
};

struct AlchRecipe { uint8_t a, b, res; };
const AlchRecipe alchRecipes[28] PROGMEM = {
  {0, 1, 4},  {1, 2, 5},  {2, 3, 6},  {0, 3, 7},
  {0, 2, 8},  {1, 3, 9},  {5, 0, 10}, {4, 3, 11},
  {8, 7, 12}, {2, 7, 13}, {13, 2, 14},{10, 3, 15},
  {15, 1, 16},{10, 1, 17},{17, 14, 18},{12, 9, 30},
  {30, 2, 19},{19, 14, 20},{30, 0, 22},{22, 19, 21},
  {5, 30, 23},{17, 9, 24},{11, 9, 28},{28, 7, 29},
  {3, 9, 25}, {25, 1, 26},{26, 9, 27},{17, 27, 31}
};

uint32_t alchUnlockedMask = 0x0F;
int alchSlotA = 0, alchSlotB = 1;
int alchCursor = 0; // 0 = слот A, 1 = слот B
String alchLastMsg = "Смешай стихии!";

int nextUnlockedElem(int cur) {
  for (int step = 1; step <= 32; step++) {
    int cand = (cur + step) % 32;
    if (alchUnlockedMask & (1UL << cand)) return cand;
  }
  return 0;
}

void alchMixSlots() {
  for (int i = 0; i < 28; i++) {
    uint8_t a = pgm_read_byte(&alchRecipes[i].a);
    uint8_t b = pgm_read_byte(&alchRecipes[i].b);
    uint8_t r = pgm_read_byte(&alchRecipes[i].res);
    if ((a == alchSlotA && b == alchSlotB) || (a == alchSlotB && b == alchSlotA)) {
      bool isNew = !(alchUnlockedMask & (1UL << r));
      alchUnlockedMask |= (1UL << r);
      alchLastMsg = (isNew ? "+ " : "= ") + String(FPSTR(alchNames[r]));
      if (isNew) playLevelUpMelody();
      else playHappySound();
      return;
    }
  }
  alchLastMsg = "Не сработало...";
  playNote(240, 90);
}

void drawAlchemyPage() {
  display.fillScreen(C_BG);
  int unlockedCount = 0;
  for (int i = 0; i < 32; i++) if (alchUnlockedMask & (1UL << i)) unlockedCount++;

  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  char head[28];
  snprintf(head, sizeof(head), "АЛХИМИК • %d/32", unlockedCount);
  u8g2_for_adafruit_gfx.setCursor(32, 15);
  u8g2_for_adafruit_gfx.print(head);

  // Два слота синтеза
  display.fillRoundRect(6, 26, 66, 36, 6, C_DARK_CARD);
  display.drawRoundRect(6, 26, 66, 36, 6, alchCursor == 0 ? C_YELLOW : C_GRAY);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(10, 48);
  u8g2_for_adafruit_gfx.print(String(FPSTR(alchNames[alchSlotA])));

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(77, 48);
  u8g2_for_adafruit_gfx.print("+");

  display.fillRoundRect(88, 26, 66, 36, 6, C_DARK_CARD);
  display.drawRoundRect(88, 26, 66, 36, 6, alchCursor == 1 ? C_YELLOW : C_GRAY);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(92, 48);
  u8g2_for_adafruit_gfx.print(String(FPSTR(alchNames[alchSlotB])));

  // Результат
  display.fillRoundRect(6, 68, 148, 26, 5, C_DARK_CARD);
  display.drawRoundRect(6, 68, 148, 26, 5, C_GREEN);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  int mw = u8g2_for_adafruit_gfx.getUTF8Width(alchLastMsg.c_str());
  u8g2_for_adafruit_gfx.setCursor(max(10, (160 - mw) / 2), 85);
  u8g2_for_adafruit_gfx.print(alchLastMsg);

  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(8, 108);
  u8g2_for_adafruit_gfx.print("1т:Листать • 2т:Слот A/B");
  u8g2_for_adafruit_gfx.setCursor(32, 122);
  u8g2_for_adafruit_gfx.print("3 тапа: Смешать!");
}

// ------------------- ЭКРАН 20: СТРАНА — ЖИВОТНОЕ -------------------
const char* const geoAnimals[18] PROGMEM = {
  "Россия|Бурый медведь", "Китай|Большая панда", "Австралия|Рыжий кенгуру",
  "Канада|Канадский бобр", "Япония|Японский макак", "Индия|Бенгальский тигр",
  "Бразилия|Ягуар", "Египет|Верблюд", "Норвегия|Северный олень",
  "Перу|Лама и альпака", "Новая Зеландия|Птица киви", "Мадагаскар|Кошачий лемур",
  "США|Белоголовый орлан", "Франция|Галльский петух", "Мексика|Аксолотль",
  "Танзания|Африканский слон", "Исландия|Тупик", "Антарктида|Император. пингвин"
};

int geoQuizIdx = -1; // -1 = заставка ожидания
bool geoQuizRevealed = false;

void nextGeoAnimalRound() {
  geoQuizIdx = random(0, 18);
  geoQuizRevealed = false;
}

void drawGeoAnimalPage() {
  display.fillScreen(C_BG);
  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(28, 15);
  u8g2_for_adafruit_gfx.print("СТРАНА — ЖИВОТНОЕ");

  if (geoQuizIdx < 0) {
    display.fillRoundRect(6, 24, 148, 86, 6, C_DARK_CARD);
    display.drawRoundRect(6, 24, 148, 86, 6, C_GREEN);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(16, 52);
    u8g2_for_adafruit_gfx.print("Угадай символ страны!");
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(26, 82);
    u8g2_for_adafruit_gfx.print("1 тап — начать");
    return;
  }

  char raw[64];
  strncpy(raw, geoAnimals[geoQuizIdx], sizeof(raw) - 1);
  raw[sizeof(raw) - 1] = '\0';
  char* sep = strchr(raw, '|');
  const char* country = raw;
  const char* animal = "";
  if (sep) { *sep = '\0'; animal = sep + 1; }

  display.fillRoundRect(6, 24, 148, 38, 6, C_DARK_CARD);
  display.drawRoundRect(6, 24, 148, 38, 6, C_CYAN);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(12, 37);
  u8g2_for_adafruit_gfx.print("Страна:");
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(12, 54);
  u8g2_for_adafruit_gfx.print(country);

  display.fillRoundRect(6, 66, 148, 42, 6, C_DARK_CARD);
  display.drawRoundRect(6, 66, 148, 42, 6, geoQuizRevealed ? C_GREEN : C_GRAY);
  if (geoQuizRevealed) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(12, 81);
    u8g2_for_adafruit_gfx.print("Символ:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(12, 98);
    u8g2_for_adafruit_gfx.print(animal);
  } else {
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(32, 91);
    u8g2_for_adafruit_gfx.print("Кто здесь живёт?");
  }

  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 123);
  u8g2_for_adafruit_gfx.print(geoQuizRevealed ? "1 тап — след. страна" : "1 тап — открыть ответ");
}
// =========================================================================
// КОНЕЦ БЛОКА 23.1Б ИЗ 25
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 23.2А ИЗ 25: ВИЗУАЛЬНЫЕ СКРИНСЕЙВЕРЫ (ЗВЁЗДЫ, 3D-КУБ, МАТРИЦА)
// =========================================================================
const int TOTAL_GAME_SAVERS = 6;
int activeSaverId = 0;
int lastSaverId = -1;
int saverBag[TOTAL_GAME_SAVERS], saverBagPos = 99;
bool saverRoundFinished = false;
unsigned long saverSceneStartMs = 0;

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
  saverSceneStartMs = millis();
  return lastSaverId;
}

void runSaverStarfield() {
  struct Star3D { float x, y, z, pz; uint16_t col; };
  static Star3D stars[48];
  static bool init = false;
  const uint16_t pal[5] = { C_WHITE, C_CYAN, C_YELLOW, C_BLUE, C_PINK };

  if (!init) {
    for (int i = 0; i < 48; i++) {
      stars[i].x = random(-120, 121);
      stars[i].y = random(-100, 101);
      stars[i].z = random(10, 140);
      stars[i].pz = stars[i].z;
      stars[i].col = pal[i % 5];
    }
    init = true;
  }

  for (int i = 0; i < 48; i++) {
    stars[i].pz = stars[i].z;
    stars[i].z -= 1.05f;
    if (stars[i].z <= 2.0f) {
      stars[i].x = random(-120, 121);
      stars[i].y = random(-100, 101);
      stars[i].z = 135.0f;
      stars[i].pz = 135.0f;
      stars[i].col = pal[random(0, 5)];
      continue;
    }

    int sx = 80 + (int)((stars[i].x / stars[i].z) * 75.0f);
    int sy = 66 + (int)((stars[i].y / stars[i].z) * 75.0f);
    int px = 80 + (int)((stars[i].x / stars[i].pz) * 75.0f);
    int py = 66 + (int)((stars[i].y / stars[i].pz) * 75.0f);

    if (sx < 0 || sx >= 160 || sy < 14 || sy >= 128) {
      stars[i].z = 1.0f;
      continue;
    }

    display.drawLine(px, py, sx, sy, stars[i].col);
    if (stars[i].z < 45.0f) display.fillCircle(sx, sy, 1, C_WHITE);
  }
}

void runSaver3DCube() {
  unsigned long t = millis();
  float ax = t * 0.00055f;
  float ay = t * 0.00075f;
  float az = t * 0.00035f;

  const float v[8][3] = {
    {-1,-1,-1}, {1,-1,-1}, {1,1,-1}, {-1,1,-1},
    {-1,-1, 1}, {1,-1, 1}, {1,1, 1}, {-1,1, 1}
  };
  const uint8_t edges[12][2] = {
    {0,1},{1,2},{2,3},{3,0},
    {4,5},{5,6},{6,7},{7,4},
    {0,4},{1,5},{2,6},{3,7}
  };

  int px[8], py[8];
  float scale = 34.0f + sinf(t * 0.0008f) * 4.0f;

  for (int i = 0; i < 8; i++) {
    float x = v[i][0], y = v[i][1], z = v[i][2];
    float y1 = y * cosf(ax) - z * sinf(ax);
    float z1 = y * sinf(ax) + z * cosf(ax);
    float x2 = x * cosf(ay) + z1 * sinf(ay);
    float z2 = -x * sinf(ay) + z1 * cosf(ay);
    float x3 = x2 * cosf(az) - y1 * sinf(az);
    float y3 = x2 * sinf(az) + y1 * cosf(az);

    float fov = 3.2f / (3.2f + z2 * 0.45f);
    px[i] = 80 + (int)(x3 * scale * fov);
    py[i] = 68 + (int)(y3 * scale * fov);
  }

  uint16_t edgeCols[3] = { C_CYAN, C_PINK, C_YELLOW };
  for (int e = 0; e < 12; e++) {
    uint16_t col = edgeCols[e / 4];
    display.drawLine(px[edges[e][0]], py[edges[e][0]], px[edges[e][1]], py[edges[e][1]], col);
  }
}

void runSaverMatrix() {
  static float dropY[20];
  static float dropSpd[20];
  static bool init = false;

  if (!init) {
    for (int c = 0; c < 20; c++) {
      dropY[c] = random(-15, 16);
      dropSpd[c] = 0.08f + random(0, 10) * 0.012f;
    }
    init = true;
  }

  display.setFont(NULL);
  display.setTextSize(1);
  for (int c = 0; c < 20; c++) {
    int x = c * 8 + 1;
    int headRow = (int)dropY[c];
    for (int k = 0; k < 7; k++) {
      int r = headRow - k;
      int y = 15 + r * 9;
      if (y < 14 || y > 120) continue;
      uint16_t col = (k == 0) ? C_WHITE : ((k < 3) ? C_GREEN : 0x03E0);
      display.setTextColor(col);
      display.setCursor(x, y);
      char ch = (char)(33 + ((c * 17 + r * 13 + (millis() / 420)) % 60));
      display.print(ch);
    }
    dropY[c] += dropSpd[c];
    if (dropY[c] > 20.0f) {
      dropY[c] = random(-8, 0);
      dropSpd[c] = 0.08f + random(0, 10) * 0.012f;
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 23.2А ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 23.2Б ИЗ 25: СКРИНСЕЙВЕРЫ (КАЛЕЙДОСКОП, ПУЗЫРИ, СПИРОГРАФ, МИКРОФОН)
// =========================================================================

// 3. ЗЕРКАЛЬНЫЙ НЕОНОВЫЙ КАЛЕЙДОСКОП (ПЛАВНЫЙ)
void runSaverKaleidoscope() {
  unsigned long t = millis();
  int cx = 80, cy = 68;
  float baseRot = t * 0.00038f;
  const int sectors = 8;
  const uint16_t pal[6] = { C_CYAN, C_PINK, C_YELLOW, C_GREEN, C_PURPLE, C_ORANGE };

  for (int k = 0; k < 5; k++) {
    float ph = t * (0.00055f + k * 0.00012f) + k * 1.2f;
    float r1 = 12.0f + sinf(ph) * 16.0f + k * 5.0f;
    float r2 = 22.0f + cosf(ph * 1.2f) * 20.0f + k * 4.0f;
    float aOff1 = sinf(ph * 0.8f) * 0.30f;
    float aOff2 = cosf(ph * 0.9f) * 0.30f;
    uint16_t col = pal[(k + (t / 4500)) % 6];

    for (int s = 0; s < sectors; s++) {
      float sAng = baseRot + s * (2.0f * PI / sectors);
      int x1 = cx + (int)(cosf(sAng + aOff1) * r1);
      int y1 = cy + (int)(sinf(sAng + aOff1) * r1);
      int x2 = cx + (int)(cosf(sAng + aOff2) * r2);
      int y2 = cy + (int)(sinf(sAng + aOff2) * r2);
      int mx1 = cx + (int)(cosf(sAng - aOff1) * r1);
      int my1 = cy + (int)(sinf(sAng - aOff1) * r1);
      int mx2 = cx + (int)(cosf(sAng - aOff2) * r2);
      int my2 = cy + (int)(sinf(sAng - aOff2) * r2);

      display.drawLine(x1, y1, x2, y2, col);
      display.drawLine(mx1, my1, mx2, my2, col);
      display.drawLine(x2, y2, mx2, my2, C_WHITE);
      if (k % 2 == 0) {
        display.fillCircle(x2, y2, 2, col);
        display.fillCircle(mx2, my2, 2, col);
      }
    }
  }
}

// 4. МЫЛЬНЫЕ ПУЗЫРИ С БЛИКАМИ (МЕДЛЕННОЕ ПАРЕНИЕ)
void runSaverBubbles() {
  struct Bubble { float x, y, vy, phase; int r; uint16_t col; };
  static Bubble bubs[14];
  static bool init = false;
  const uint16_t pal[5] = { C_CYAN, C_PINK, C_BLUE, C_GREEN, C_YELLOW };

  if (!init) {
    for (int i = 0; i < 14; i++) {
      bubs[i].r = random(5, 15);
      bubs[i].x = random(16, 144);
      bubs[i].y = random(20, 128);
      bubs[i].vy = 0.16f + random(0, 10) * 0.025f;
      bubs[i].phase = random(0, 628) * 0.01f;
      bubs[i].col = pal[i % 5];
    }
    init = true;
  }

  unsigned long t = millis();
  for (int i = 0; i < 14; i++) {
    bubs[i].y -= bubs[i].vy;
    int r = bubs[i].r;
    if (bubs[i].y < 14 - r) {
      bubs[i].r = random(5, 15);
      bubs[i].x = random(18, 142);
      bubs[i].y = 128 + bubs[i].r;
      bubs[i].vy = 0.16f + random(0, 10) * 0.025f;
      bubs[i].col = pal[random(0, 5)];
    }

    int bx = (int)(bubs[i].x + sinf(t * 0.00085f + bubs[i].phase) * 6.0f);
    int by = (int)bubs[i].y;

    display.drawCircle(bx, by, r, bubs[i].col);
    if (r >= 9) display.drawCircle(bx, by, r - 1, 0x2104);
    int glR = max(1, r / 4);
    display.fillCircle(bx - r / 3, by - r / 3, glR, C_WHITE);
    if (r >= 8) display.drawPixel(bx + r / 3, by + r / 3, C_CYAN);
  }
}

// 5. НЕОНОВЫЙ СПИРОГРАФ (ПЛАВНОЕ ПЕРЕТЕКАНИЕ УЗОРА)
void runSaverSpirograph() {
  unsigned long t = millis();
  int cx = 80, cy = 68;
  float rot = t * 0.00026f;

  float R = 36.0f;
  float r = 11.0f + sinf(t * 0.00018f) * 5.5f;
  float d = 18.0f + cosf(t * 0.00024f) * 8.0f;
  float kDiff = R - r;
  float kRatio = kDiff / max(1.0f, r);

  const uint16_t pal[6] = { C_CYAN, C_PINK, C_YELLOW, C_GREEN, C_ORANGE, C_PURPLE };
  const int steps = 110;
  int prevX = -1, prevY = -1;

  for (int i = 0; i <= steps; i++) {
    float theta = i * 0.14f + rot;
    float lx = kDiff * cosf(theta) + d * cosf(kRatio * theta);
    float ly = kDiff * sinf(theta) - d * sinf(kRatio * theta);

    int px = cx + (int)(lx * cosf(rot * 0.6f) - ly * sinf(rot * 0.6f));
    int py = cy + (int)(lx * sinf(rot * 0.6f) + ly * cosf(rot * 0.6f));

    if (prevX >= 0) {
      uint16_t col = pal[(i / 18 + (t / 3200)) % 6];
      display.drawLine(prevX, prevY, px, py, col);
    }
    prevX = px;
    prevY = py;
  }
}

// 6. ЖИВОЙ АУДИО-ВИЗУАЛИЗАТОР МИКРОФОНА INMP441
void runSaverMicEqualizer() {
  uint16_t barCols[6] = { C_GREEN, C_CYAN, C_BLUE, C_PURPLE, C_PINK, C_YELLOW };
  for (int b = 0; b < 12; b++) {
    int bh = constrain((int)micSpectrum[b] * 2, 4, 102);
    int bx = 5 + b * 13;
    uint16_t col = barCols[b % 6];
    display.fillRoundRect(bx, 124 - bh, 10, bh, 2, col);
    display.fillRect(bx, 121 - bh, 10, 2, C_WHITE);
  }
}

void drawRadioScreensaver();

void drawColorScreensaverPage() {
  if (isRadioPlaying) {
    drawRadioScreensaver();
    return;
  }

  int totalScenes = micDetected ? (TOTAL_GAME_SAVERS + 1) : TOTAL_GAME_SAVERS;
  unsigned long now = millis();
  if (saverSceneStartMs == 0) saverSceneStartMs = now;
  if (saverRoundFinished || (now - saverSceneStartMs > 25000UL)) {
    saverRoundFinished = false;
    activeSaverId = getNextUniqueSaver(totalScenes);
  }

  display.fillScreen(C_BG);

  time_t nowSec = time(nullptr);
  if (nowSec >= 1600000000) {
    struct tm t;
    setenv("TZ", tzString.c_str(), 1);
    tzset();
    localtime_r(&nowSec, &t);
    char tBuf[16];
    snprintf(tBuf, sizeof(tBuf), "%02d:%02d", t.tm_hour, t.tm_min);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
    int tw = u8g2_for_adafruit_gfx.getUTF8Width(tBuf);
    u8g2_for_adafruit_gfx.setCursor((160 - tw) / 2, 11);
    u8g2_for_adafruit_gfx.print(tBuf);
  }

  switch (activeSaverId % totalScenes) {
    case 0:  runSaverStarfield(); break;
    case 1:  runSaver3DCube(); break;
    case 2:  runSaverMatrix(); break;
    case 3:  runSaverKaleidoscope(); break;
    case 4:  runSaverBubbles(); break;
    case 5:  runSaverSpirograph(); break;
    default: runSaverMicEqualizer(); break;
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 23.2Б ИЗ 25
// =========================================================================

// =========================================================================
// ЭКРАН 1: КАВАЙНОЕ СУЩЕСТВО (49 ЭМОЦИЙ И ПЛАВНЫЙ МОРФИНГ)
// =========================================================================
const int TOTAL_EMOTIONS = 49;
const FaceParams emotions[TOTAL_EMOTIONS] PROGMEM = {
  // 0..5: Спокойствие, нежность, дремота и глубокий сон
  { 50, 58, 25, 18, 0.00f, 0.05f,   2, -1,  0.40f, 24, 0.00f, 0.20f,  0.00f,   0, 235, 255, 0 },
  { 52, 62, 26, 20, 0.00f, 0.14f,   6, -3,  0.65f, 28, 0.00f, 0.50f,  0.04f,   0, 255, 220, 0 },
  { 48, 54, 23, 15, 0.16f, 0.04f,  -5,  2,  0.18f, 22, 0.00f, 0.10f,  0.10f,  60, 210, 255, 0 },
  { 50, 56, 24, 17, 0.08f, 0.10f,   8, -3,  0.30f, 20, 0.00f, 0.25f, -0.08f, 110, 195, 255, 0 },
  { 50, 44, 19, 13, 0.46f, 0.16f,   8,  4,  0.08f, 18, 0.00f, 0.00f,  0.00f,  60, 160, 240, 0 },
  { 52, 34, 16,  0, 0.86f, 0.22f,  10,  6,  0.05f, 14, 0.18f, 0.15f,  0.02f,  45, 130, 235, 1 },

  // 6..11: Радость, восторг и влюблённость
  { 52, 58, 26, 19, 0.00f, 0.34f,   5, -4,  0.88f, 32, 0.05f, 0.75f,  0.00f,   0, 255, 175, 0 },
  { 54, 42, 21, 14, 0.12f, 0.56f,   6, -3,  0.96f, 36, 0.18f, 0.90f,  0.04f,  60, 255, 140, 0 },
  { 58, 64, 29, 21, 0.00f, 0.20f,   9, -6,  1.00f, 38, 0.42f, 0.95f,  0.00f, 255, 215,  30, 0 },
  { 54, 34, 17,  0, 0.18f, 0.76f,   7, -4,  1.00f, 34, 0.25f, 1.00f,  0.00f, 255, 190,  50, 0 },
  { 52, 60, 27, 20, 0.04f, 0.28f,   9, -3,  0.78f, 30, 0.00f, 1.00f,  0.03f, 255, 115, 190, 0 },
  { 56, 62, 28, 22, 0.00f, 0.22f,  10, -5,  0.92f, 34, 0.15f, 1.00f,  0.00f, 255,  70, 155, 0 },

  // 12..17: Любопытство, хитрость и удивление
  { 54, 62, 27, 17, 0.00f, 0.00f,  11, -5,  0.12f, 18, 0.14f, 0.15f,  0.22f,   0, 245, 255, 0 },
  { 58, 66, 29, 11, 0.00f, 0.00f,  14, -7, -0.08f, 16, 0.55f, 0.25f,  0.00f, 120, 255, 255, 0 },
  { 60, 68, 30,  8, 0.00f, 0.00f,  16, -9, -0.26f, 18, 0.85f, 0.00f,  0.04f, 255, 255, 255, 0 },
  { 52, 58, 25, 18, 0.08f, 0.12f,  -8, -2,  0.35f, 24, 0.00f, 0.10f, -0.20f,   0, 255, 210, 0 },
  { 56, 64, 28, 19, 0.00f, 0.16f,  10, -6,  0.84f, 32, 0.34f, 0.60f,  0.06f, 255, 225,  65, 0 },
  { 50, 56, 24, 14, 0.12f, 0.08f,  14, -4, -0.18f, 20, 0.22f, 0.40f, -0.22f, 140, 200, 255, 0 },

  // 18..22: Грусть, жалобный взгляд и зевок
  { 48, 54, 23, 17, 0.22f, 0.08f,  17,  3, -0.52f, 24, 0.00f, 0.00f,  0.00f,  60, 150, 255, 0 },
  { 46, 50, 21, 16, 0.28f, 0.14f,  20,  5, -0.72f, 26, 0.00f, 0.30f,  0.05f,  70, 115, 255, 0 },
  { 50, 56, 24, 18, 0.24f, 0.10f,  18,  4, -0.60f, 22, 0.00f, 0.00f, -0.04f,  90, 130, 245, 0 },
  { 52, 42, 19, 13, 0.60f, 0.20f,  12,  5,  0.00f, 22, 0.92f, 0.25f,  0.03f,  80, 165, 215, 0 },
  { 56, 62, 28, 23, 0.16f, 0.14f,  22,  3, -0.54f, 22, 0.08f, 0.55f,  0.00f, 110, 190, 255, 0 },

  // 23..27: Недовольство, дерзость и озорство
  { 52, 34, 14, 12, 0.42f, 0.30f, -16,  4, -0.22f, 24, 0.00f, 0.00f,  0.10f, 255, 185,   0, 0 },
  { 50, 52, 22, 14, 0.18f, 0.12f, -12,  0,  0.14f, 24, 0.00f, 0.00f,  0.24f, 255, 165,  25, 0 },
  { 50, 46, 19, 13, 0.32f, 0.20f, -20,  5, -0.56f, 26, 0.00f, 0.00f,  0.00f, 255,  95,  25, 0 },
  { 52, 44, 18, 12, 0.40f, 0.26f, -25,  6, -0.75f, 28, 0.16f, 0.00f,  0.04f, 255,  45,  35, 0 },
  { 52, 52, 22, 17, 0.16f, 0.26f, -14,  1,  0.72f, 30, 0.00f, 0.40f, -0.20f, 255, 135,   0, 0 },

  // 28..37: Смешные гримасы (плавный морфинг)
  { 52, 58, 25, 16, 0.00f, 0.12f,  12, -3,  0.55f, 28, 0.12f, 0.85f,  0.06f, 255, 170,  40, 2 },
  { 56, 62, 28, 10, 0.00f, 0.00f,  15, -6,  0.48f, 30, 0.35f, 0.40f,  0.34f, 190, 110, 255, 3 },
  { 54, 56, 26, 18, 0.08f, 0.22f, -10,  2, -0.35f, 14, 0.00f, 1.00f,  0.00f, 255, 125, 165, 4 },
  { 54, 50, 23, 17, 0.10f, 0.30f,   8, -3,  0.82f, 30, 0.10f, 0.80f, -0.14f,  80, 255, 190, 5 },
  { 56, 60, 28, 14, 0.00f, 0.04f,  14, -5,  0.60f, 34, 0.45f, 0.50f, -0.18f,  90, 230, 255, 6 },
  { 56, 36, 18,  0, 0.20f, 0.72f,   9, -4,  1.00f, 38, 0.65f, 1.00f,  0.00f, 255, 225,  40, 5 },
  { 48, 48, 22, 15, 0.14f, 0.18f,  16,  2, -0.25f, 16, 0.00f, 0.95f,  0.18f, 255, 150, 110, 4 },
  { 54, 62, 27, 13, 0.04f, 0.08f, -14, -2,  0.76f, 32, 0.20f, 0.65f,  0.26f, 255, 100, 220, 2 },
  { 58, 64, 29, 11, 0.00f, 0.10f,  18, -7,  0.20f, 26, 0.70f, 0.30f, -0.32f, 130, 255, 120, 3 },
  { 50, 44, 20, 14, 0.24f, 0.36f,   6,  1,  0.50f, 22, 0.05f, 0.90f,  0.10f, 255, 180, 210, 5 },

  // 38..48: Новые живые эмоции
  { 52, 34, 15,  0, 0.44f, 0.46f,  18, -2, -0.15f, 20, 0.48f, 0.60f,  0.00f, 255, 210,  90, 7 }, // 38: Чихание
  { 48, 52, 22, 18, 0.24f, 0.24f,  24,  4, -0.78f, 26, 0.36f, 0.45f,  0.00f,  75, 165, 255, 8 }, // 39: Плач со слезами
  { 56, 32, 16,  0, 0.22f, 0.78f,   8, -4,  1.00f, 38, 0.62f, 1.00f,  0.00f, 255, 225,  40, 9 }, // 40: Смех / хохот
  { 46, 44, 19, 13, 0.46f, 0.22f,  20,  5, -0.45f, 20, 0.08f, 0.15f,  0.08f, 125, 225,  95, 10 }, // 41: Болезнь / озноб
  { 50, 42, 18, 13, 0.56f, 0.14f,   4,  3, -0.18f, 20, 0.00f, 0.00f,  0.04f, 120, 175, 220, 11 }, // 42: Скука
  { 58, 62, 28, 12, 0.04f, 0.08f,  16, -5,  0.10f, 24, 0.28f, 0.35f,  0.12f, 195, 145, 255, 12 }, // 43: Головокружение
  { 56, 62, 28, 21, 0.00f, 0.22f,   9, -5,  0.90f, 32, 0.12f, 1.00f,  0.00f, 255,  85, 170, 13 }, // 44: Влюблённость
  { 60, 70, 30,  7, 0.00f, 0.00f,  22, -9, -0.40f, 18, 0.90f, 0.00f,  0.00f, 210, 245, 255, 14 }, // 45: Испуг / шок
  { 52, 58, 25, 16, 0.14f, 0.10f,  12, -4,  0.26f, 20, 0.00f, 0.30f,  0.24f, 130, 215, 255, 0 }, // 46: Задумчивость
  { 48, 50, 22, 16, 0.26f, 0.24f,  15,  2,  0.34f, 16, 0.00f, 1.00f, -0.10f, 255, 135, 185, 0 }, // 47: Смущение
  { 48, 40, 17, 13, 0.34f, 0.26f, -20,  4, -0.46f, 16, 0.00f, 0.95f,  0.06f, 255, 130,  75, 4 }  // 48: Обида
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

float kSleepAmt = 0.0f, kCrossAmt = 0.0f, kCrazyAmt = 0.0f;
float kPuffAmt  = 0.0f, kTongueAmt = 0.0f, kDerpAmt  = 0.0f;
float kSneezeAmt = 0.0f, kCryAmt = 0.0f, kLaughAmt = 0.0f;
float kSickAmt = 0.0f, kBoredAmt = 0.0f, kDizzyAmt = 0.0f;
float kLoveAmt = 0.0f, kShockAmt = 0.0f;
unsigned long kEmotionSetTime = 0;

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

void setNextEmotion(int idx, unsigned long durationMs, bool playSound) {
  if (!kawaiiFaceInit) { curFace = readEmotionProgmem(0); kawaiiFaceInit = true; }
  curEmotionIdx = constrain(idx, 0, TOTAL_EMOTIONS - 1);
  startFace = curFace;
  targetFace = readEmotionProgmem(curEmotionIdx);
  morphStartTime = millis();
  kEmotionSetTime = morphStartTime;
  morphDurationMs = max(600UL, durationMs);
  morphProgress = 0.0f;
  nextKawaiiEmotionTime = millis() + random(8500, 14000);
  if (playSound) playKawaiiEmotionVoice(curEmotionIdx);
}

void registerKawaiiTouch() {
  static unsigned long touchTimes[4] = { 0, 0, 0, 0 };
  unsigned long now = millis();
  touchTimes[0] = touchTimes[1];
  touchTimes[1] = touchTimes[2];
  touchTimes[2] = touchTimes[3];
  touchTimes[3] = now;
  if (touchTimes[0] > 0 && (now - touchTimes[0]) <= 8000UL) {
    touchTimes[0] = touchTimes[1] = touchTimes[2] = touchTimes[3] = 0;
    kawaiiLoveBurstUntil = now + 4800UL;
    setNextEmotion(44, 900UL, false);
    if (!isSilentNightTime()) {
      queueSynthTone(620, 880, 65, 1);
      queueSynthTone(880, 1240, 85, 1);
      queueSynthTone(1040, 1420, 110, 1);
    }
  }
}

uint16_t kRgb565(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
float kSmoothstep(float t) { t = constrain(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }
float kLerp(float a, float b, float t) { return a + (b - a) * t; }

// =========================================================================
// ОТРИСОВКА ОДНОГО ГЛАЗА КАВАЙНОГО СУЩЕСТВА
// =========================================================================
void drawKawaiiSingleEye(int cx, int cy, float w, float h, float r, float pupilR,
                         float topLid, float botLid, float browAng, float browOff,
                         uint16_t mainCol, uint16_t deepCol, uint16_t glowCol,
                         bool isLeft, int browStyle, float eyeScaleMul, float extraPupilX, float extraPupilY) {
  const float scale = 1.02f * eyeScaleMul;
  int iw = (int)(w * scale);
  int ih = (int)max(5.0f, (h * scale) * (1.0f - kBlinkVal * 0.92f));
  int ir = min((int)(r * scale), min(iw / 2, ih / 2));

  int x0 = cx - iw / 2;
  int y0 = cy - ih / 2;

  display.fillRoundRect(x0, y0, iw, ih, ir, mainCol);
  if (iw > 12 && ih > 12) {
    display.fillRoundRect(x0 + 4, y0 + 4, iw - 8, ih - 8, max(2, ir - 4), deepCol);
    if (ih > 20) display.fillRoundRect(x0 + 8, y0 + ih - 10, iw - 16, 4, 2, mainCol);
  }

  if (pupilR > 2.5f && ih > 13) {
    int maxOffX = max(3, iw / 2 - (int)(pupilR * scale) - 2);
    int maxOffY = max(3, ih / 2 - (int)(pupilR * scale) - 2);
    int px = cx + constrain((int)(kLookX * 0.65f + extraPupilX), -maxOffX, maxOffX);
    int py = cy + constrain((int)(kLookY * 0.65f + extraPupilY), -maxOffY, maxOffY);
    int pr = (int)min(pupilR * scale, (float)(min(iw, ih) / 2 - 3));

    display.fillCircle(px, py, pr, C_BG);
    int b1 = max(2, pr / 3);
    display.fillCircle(px - pr / 3 - 1, py - pr / 3 - 1, b1, C_WHITE);
    if (pr >= 6) display.fillCircle(px + pr / 3 + 1, py + pr / 3 + 1, max(1, b1 / 2), C_WHITE);
  }

  int lidDrop = (int)(ih * topLid);
  float rad = (isLeft ? browAng : -browAng) * PI / 180.0f;
  int tilt = (int)(tanf(rad) * (iw / 2));

  if (lidDrop > 0 || abs(tilt) > 1) {
    int yBase = y0 + lidDrop;
    display.fillRect(x0 - 3, y0 - 24, iw + 6, lidDrop + 24, C_BG);
    if (tilt > 0) display.fillTriangle(x0 - 3, yBase, x0 + iw + 3, yBase, x0 + iw + 3, yBase + tilt, C_BG);
    else if (tilt < 0) display.fillTriangle(x0 - 3, yBase, x0 + iw + 3, yBase, x0 - 3, yBase - tilt, C_BG);
  }

  int botRise = (int)(ih * botLid);
  if (botRise > 1) {
    int arcY = y0 + ih + iw / 2 - botRise;
    display.fillCircle(cx, arcY, iw / 2 + 5, C_BG);
  }

  int by = max(8, y0 - 11 + (int)(browOff * 0.9f) + lidDrop / 2);
  int bxStart = x0 + 4, bxEnd = x0 + iw - 4, bw = bxEnd - bxStart;

  if (browStyle == 1) {
    for (int dx = 0; dx <= bw; dx += 2) {
      float norm = (float)(dx - bw / 2) / (float)max(1, bw / 2);
      display.fillCircle(bxStart + dx, by - (int)((1.0f - norm * norm) * 6.0f), 1, glowCol);
    }
  } else if (browStyle == 2) {
    for (int dx = 0; dx <= bw; dx += 2) {
      float norm = (float)dx / (float)max(1, bw);
      display.fillCircle(bxStart + dx, by - 2 + (int)(sinf(norm * PI * (isLeft ? 1.4f : -1.4f)) * 3.0f), 1, glowCol);
    }
  } else if (browStyle == 3) {
    int innerHigh = isLeft ? -5 : 5;
    display.drawLine(bxStart, by - innerHigh, bxEnd, by + innerHigh, glowCol);
    display.drawLine(bxStart, by - innerHigh + 1, bxEnd, by + innerHigh + 1, glowCol);
  } else if (browStyle == 4) {
    int innerDrop = isLeft ? 7 : -7;
    display.drawLine(bxStart, by - innerDrop, bxEnd, by + innerDrop, glowCol);
    display.drawLine(bxStart, by - innerDrop + 1, bxEnd, by + innerDrop + 1, glowCol);
  } else {
    display.drawLine(bxStart, by - tilt / 2, bxEnd, by + tilt / 2, glowCol);
    display.drawLine(bxStart, by - tilt / 2 + 1, bxEnd, by + tilt / 2 + 1, glowCol);
  }
}
// =========================================================================

void drawKawaiiMorphPage() {
  unsigned long now = millis();
  if (!kawaiiFaceInit) {
    curFace = readEmotionProgmem(0);
    startFace = curFace; targetFace = curFace;
    nextKawaiiEmotionTime = now + 10000UL;
    kawaiiFaceInit = true;
  }

  if (now > nextKawaiiEmotionTime) {
    setNextEmotion(getNextKawaiiEmotion(isSilentNightTime()), 1600UL, false);
  }

  display.fillScreen(C_BG);

  if (morphProgress < 1.0f) {
    float rawT = (float)(now - morphStartTime) / (float)morphDurationMs;
    if (rawT >= 1.0f) { morphProgress = 1.0f; curFace = targetFace; }
    else {
      morphProgress = rawT;
      float t = kSmoothstep(rawT);
      curFace.eyeW = kLerp(startFace.eyeW, targetFace.eyeW, t);
      curFace.eyeH = kLerp(startFace.eyeH, targetFace.eyeH, t);
      curFace.eyeR = kLerp(startFace.eyeR, targetFace.eyeR, t);
      curFace.pupilR = kLerp(startFace.pupilR, targetFace.pupilR, t);
      curFace.topLid = kLerp(startFace.topLid, targetFace.topLid, t);
      curFace.botLid = kLerp(startFace.botLid, targetFace.botLid, t);
      curFace.browAngle = kLerp(startFace.browAngle, targetFace.browAngle, t);
      curFace.browOffset = kLerp(startFace.browOffset, targetFace.browOffset, t);
      curFace.mouthCurve = kLerp(startFace.mouthCurve, targetFace.mouthCurve, t);
      curFace.mouthWidth = kLerp(startFace.mouthWidth, targetFace.mouthWidth, t);
      curFace.mouthOpen = kLerp(startFace.mouthOpen, targetFace.mouthOpen, t);
      curFace.blush = kLerp(startFace.blush, targetFace.blush, t);
      curFace.asym = kLerp(startFace.asym, targetFace.asym, t);
      curFace.r = (uint8_t)kLerp(startFace.r, targetFace.r, t);
      curFace.g = (uint8_t)kLerp(startFace.g, targetFace.g, t);
      curFace.b = (uint8_t)kLerp(startFace.b, targetFace.b, t);
    }
  }

  uint8_t gType = targetFace.gagType;
  kSleepAmt  += (((gType == 1)  ? 1.0f : 0.0f) - kSleepAmt)  * 0.08f;
  kCrossAmt  += (((gType == 2)  ? 1.0f : 0.0f) - kCrossAmt)  * 0.10f;
  kCrazyAmt  += (((gType == 3)  ? 1.0f : 0.0f) - kCrazyAmt)  * 0.10f;
  kPuffAmt   += (((gType == 4)  ? 1.0f : 0.0f) - kPuffAmt)   * 0.10f;
  kTongueAmt += (((gType == 5)  ? 1.0f : 0.0f) - kTongueAmt) * 0.10f;
  kDerpAmt   += (((gType == 6)  ? 1.0f : 0.0f) - kDerpAmt)   * 0.10f;
  kSneezeAmt += (((gType == 7)  ? 1.0f : 0.0f) - kSneezeAmt) * 0.12f;
  kCryAmt    += (((gType == 8)  ? 1.0f : 0.0f) - kCryAmt)    * 0.10f;
  kLaughAmt  += (((gType == 9)  ? 1.0f : 0.0f) - kLaughAmt)  * 0.12f;
  kSickAmt   += (((gType == 10) ? 1.0f : 0.0f) - kSickAmt)   * 0.10f;
  kBoredAmt  += (((gType == 11) ? 1.0f : 0.0f) - kBoredAmt)  * 0.10f;
  kDizzyAmt  += (((gType == 12) ? 1.0f : 0.0f) - kDizzyAmt)  * 0.10f;
  kLoveAmt   += (((gType == 13) ? 1.0f : 0.0f) - kLoveAmt)   * 0.10f;
  kShockAmt  += (((gType == 14) ? 1.0f : 0.0f) - kShockAmt)  * 0.12f;

  float radioSwayX = isRadioPlaying ? (sinf(now / 240.0f) * 4.5f) : 0.0f;
  float radioBobY  = isRadioPlaying ? (fabs(sinf(now / 120.0f)) * 2.5f) : 0.0f;

  unsigned long sneezeAge = now - kEmotionSetTime;
  float sneezeOffsetY = 0.0f;
  if (kSneezeAmt > 0.2f) {
    if (sneezeAge < 650UL) sneezeOffsetY = -5.0f * sinf((sneezeAge / 650.0f) * 1.5708f) * kSneezeAmt;
    else if (sneezeAge < 1250UL) sneezeOffsetY = 7.0f * sinf(((sneezeAge - 650UL) / 600.0f) * 3.14159f) * kSneezeAmt;
  }

  float shiverX = (kSickAmt * 1.8f + kShockAmt * 2.2f) * sinf(now / 38.0f);
  float laughY  = kLaughAmt * sinf(now / 65.0f) * 3.5f;
  float breathY = sinf(now / ((kSleepAmt > 0.3f) ? 650.0f : 1150.0f)) * (2.0f + kSleepAmt * 1.5f) - radioBobY + sneezeOffsetY + laughY;

  if (now > kNextLookTime) { kTargetLookX = random(-10, 11); kTargetLookY = random(-7, 8); kNextLookTime = now + random(2400, 5200); }
  kLookX += (kTargetLookX - kLookX) * 0.08f; kLookY += (kTargetLookY - kLookY) * 0.08f;

  if (!kIsBlinking && kSleepAmt < 0.4f && kSneezeAmt < 0.3f && now > kNextBlinkTime) { kIsBlinking = true; kBlinkClosing = true; }
  if (kIsBlinking) {
    if (kBlinkClosing) { kBlinkVal += 0.22f; if (kBlinkVal >= 1.0f) { kBlinkVal = 1.0f; kBlinkClosing = false; } }
    else { kBlinkVal -= 0.18f; if (kBlinkVal <= 0.0f) { kBlinkVal = 0.0f; kIsBlinking = false; kNextBlinkTime = now + random(3000, 6400); } }
  }
  uint16_t mainCol = kRgb565(curFace.r, curFace.g, curFace.b);
  uint16_t deepCol = kRgb565((curFace.r * 3) / 4, (curFace.g * 3) / 4, (curFace.b * 3) / 4);
  uint16_t glowCol = kRgb565(min(255, curFace.r + 50), min(255, curFace.g + 50), min(255, curFace.b + 50));

  int browStyle = 0;
  if ((curEmotionIdx >= 6 && curEmotionIdx <= 11) || curEmotionIdx == 40 || curEmotionIdx == 44) browStyle = 1;
  else if ((curEmotionIdx >= 12 && curEmotionIdx <= 17) || curEmotionIdx == 43 || curEmotionIdx == 46) browStyle = 2;
  else if ((curEmotionIdx >= 18 && curEmotionIdx <= 22) || curEmotionIdx == 39 || curEmotionIdx == 41 || curEmotionIdx == 45) browStyle = 3;
  else if ((curEmotionIdx >= 23 && curEmotionIdx <= 27) || curEmotionIdx == 48) browStyle = 4;

  int eyeY = 53 + (int)breathY, lx = 40 + (int)(radioSwayX + shiverX), rx = 120 + (int)(radioSwayX + shiverX);
  float heartBeat = kLoveAmt * fabs(sinf(now / 170.0f)) * 0.12f;
  float leftH = curFace.eyeH * (1.0f + curFace.asym + heartBeat), rightH = curFace.eyeH * (1.0f - curFace.asym + heartBeat);
  float leftScaleMul = 1.0f + kCrazyAmt * 0.22f + heartBeat, rightScaleMul = 1.0f - kCrazyAmt * 0.22f + heartBeat;

  float leftExtraX  = kCrossAmt * 14.0f - kDerpAmt * 14.0f + kCrazyAmt * sinf(now / 160.0f) * 9.0f + kDizzyAmt * cosf(now / 130.0f) * 10.0f;
  float rightExtraX = -kCrossAmt * 14.0f + kDerpAmt * 14.0f - kCrazyAmt * cosf(now / 150.0f) * 8.0f - kDizzyAmt * cosf(now / 130.0f) * 10.0f;
  float leftExtraY  = kCrossAmt * sinf(now / 240.0f) * 5.0f + kCrazyAmt * cosf(now / 140.0f) * 6.0f + kDizzyAmt * sinf(now / 130.0f) * 9.0f - kBoredAmt * 8.0f;
  float rightExtraY = -kCrossAmt * sinf(now / 240.0f) * 5.0f - kCrazyAmt * sinf(now / 170.0f) * 6.0f - kDizzyAmt * sinf(now / 130.0f) * 9.0f - kBoredAmt * 8.0f;

  drawKawaiiSingleEye(lx, eyeY, curFace.eyeW, leftH, curFace.eyeR, curFace.pupilR, curFace.topLid, curFace.botLid, curFace.browAngle, curFace.browOffset, mainCol, deepCol, glowCol, true, browStyle, leftScaleMul, leftExtraX, leftExtraY);
  drawKawaiiSingleEye(rx, eyeY, curFace.eyeW, rightH, curFace.eyeR, curFace.pupilR, curFace.topLid, curFace.botLid, curFace.browAngle, curFace.browOffset, mainCol, deepCol, glowCol, false, browStyle, rightScaleMul, rightExtraX, rightExtraY);

  if (curFace.blush > 0.05f || kPuffAmt > 0.05f) {
    float bLevel = max(curFace.blush, kPuffAmt);
    uint16_t blushCol = kRgb565((uint8_t)(245 * bLevel), (uint8_t)(65 * bLevel), (uint8_t)(130 * bLevel));
    int cheekRx = 15 + (int)(kPuffAmt * 9.0f), cheekRy = 6 + (int)(kPuffAmt * 7.0f), cheekY = eyeY + 34 - (int)(kPuffAmt * 3.0f);
    display.fillEllipse(lx - 14, cheekY, cheekRx, cheekRy, blushCol);
    display.fillEllipse(rx + 14, cheekY, cheekRx, cheekRy, blushCol);
    if (kPuffAmt > 0.25f) { display.drawEllipse(lx - 14, cheekY, cheekRx, cheekRy, glowCol); display.drawEllipse(rx + 14, cheekY, cheekRx, cheekRy, glowCol); }
    else if (curFace.blush > 0.75f) { display.drawLine(lx - 18, cheekY - 2, lx - 14, cheekY + 2, glowCol); display.drawLine(rx + 14, cheekY - 2, rx + 18, cheekY + 2, glowCol); }
  }

  if (kCryAmt > 0.15f) {
    for (int tDrop = 0; tDrop < 2; tDrop++) {
      int ty = eyeY + 14 + (int)((now / 18UL + (unsigned long)tDrop * 18UL) % 36UL);
      if (ty < 122) {
        display.fillCircle(lx - 22, ty, 3, C_CYAN); display.fillTriangle(lx - 25, ty, lx - 19, ty, lx - 22, ty - 5, C_CYAN);
        display.fillCircle(rx + 22, ty, 3, C_CYAN); display.fillTriangle(rx + 19, ty, rx + 25, ty, rx + 22, ty - 5, C_CYAN);
      }
    }
  }
  if (kDizzyAmt > 0.2f) {
    for (int s = 0; s < 3; s++) { float ang = (now / 320.0f) + s * 2.094f; drawStarShape(80 + (int)(cosf(ang) * 44.0f), 14 + (int)(sinf(ang) * 5.0f), 4, (s == 1) ? C_CYAN : C_YELLOW); }
  }
  if (kLoveAmt > 0.2f) drawHeartShape(146, 34 - (int)((now / 35UL) % 22UL), 5 + (int)(heartBeat * 15.0f), C_PINK);

  if (now < kawaiiLoveBurstUntil) {
    const uint16_t hCol0 = C_RED, hCol1 = C_PINK, hCol2 = 0xF8B2;
    for (int h = 0; h < 6; h++) {
      int hx = 14 + h * 26 + (int)(sinf(now / 180.0f + h * 1.1f) * 6.0f);
      int hy = 118 - (int)(((now / 14UL) + (unsigned long)h * 19UL) % 108UL);
      int hr = 4 + (h % 3) + (int)(fabs(sinf(now / 140.0f + h)) * 2.0f);
      uint16_t hc = (h % 3 == 0) ? hCol0 : ((h % 3 == 1) ? hCol1 : hCol2);
      drawHeartShape(hx, hy, hr, hc);
    }
  }

  int mx = 80 + (int)(radioSwayX + shiverX + kLookX * 0.35f * (1.0f - kSleepAmt)), my = 98 + (int)breathY;
  display.fillTriangle(mx - 3, my - 9, mx + 3, my - 9, mx, my - 6, glowCol);

  int mw = (int)(curFace.mouthWidth * 0.96f), curve = (int)(curFace.mouthCurve * 9.0f);
  float radioSing = isRadioPlaying ? (0.35f + 0.55f * fabs(sinf(now / 115.0f) * cosf(now / 190.0f))) : 0.0f;
  int openH = (int)(max(max(curFace.mouthOpen, radioSing), kSleepAmt * (0.25f + 0.25f * sinf(now / 650.0f))) * 15.0f);

  if (openH > 3) {
    int rw = max(12, (mw * 2) / 3);
    display.fillRoundRect(mx - rw / 2, my - openH / 2 + 1, rw, openH, openH / 2, C_RED);
    display.drawRoundRect(mx - rw / 2, my - openH / 2 + 1, rw, openH, openH / 2, glowCol);
    if (openH >= 6 && rw >= 10) display.fillEllipse(mx, my + openH / 5 + 1, rw / 3, max(2, openH / 4), 0xF8B2);
  } else {
    for (int dx = -mw / 2; dx <= mw / 2; dx++) {
      float norm = (float)dx / (float)max(1, mw / 2);
      float wShape = (curFace.mouthCurve > 0.35f) ? (1.0f - fabsf(norm)) * fabsf(norm) * 2.4f : (1.0f - norm * norm);
      display.fillCircle(mx + dx, my + (int)(wShape * curve), 2, glowCol);
    }
  }

  if (kSneezeAmt > 0.2f && sneezeAge >= 650UL && sneezeAge < 1250UL) {
    int dS = (int)((sneezeAge - 650UL) / 25UL);
    display.fillCircle(mx - 14 - dS, my + 4 + dS / 2, 2, C_CYAN);
    display.fillCircle(mx + 14 + dS, my + 4 + dS / 2, 2, C_CYAN);
  }
  if (kSickAmt > 0.25f) { display.drawLine(mx + 4, my + 2, mx + 26, my - 10, C_WHITE); display.drawLine(mx + 4, my + 3, mx + 26, my - 9, C_WHITE); display.fillCircle(mx + 4, my + 3, 3, C_RED); display.drawLine(mx + 6, my + 1, mx + 17, my - 5, C_RED); }
  if (kTongueAmt > 0.15f) { int tL = (int)(kTongueAmt * 11.0f), tW = (int)(sinf(now / 180.0f) * 2.0f * kTongueAmt); display.fillRoundRect(mx + 2 + tW, my + 2, 10, tL, 4, C_PINK); display.drawRoundRect(mx + 2 + tW, my + 2, 10, tL, 4, C_RED); display.drawFastVLine(mx + 7 + tW, my + 3, max(1, tL - 3), C_RED); }

  if (kSleepAmt > 0.12f) {
    int bubR = (int)(kSleepAmt * (7.0f + (0.5f + 0.5f * sinf(now / 650.0f)) * 10.0f));
    if (bubR >= 3) { int bx = mx + 4 + bubR / 2, by = my - 7 + bubR / 3; display.fillCircle(bx, by, bubR, 0x0339); display.drawCircle(bx, by, bubR, C_CYAN); display.drawCircle(bx, by, max(1, bubR - 1), C_WHITE); if (bubR >= 6) display.fillCircle(bx - bubR / 3, by - bubR / 3, max(1, bubR / 5), C_WHITE); }
    display.setFont(NULL); display.setTextSize(1);
    for (int z = 0; z < 3; z++) { float prog = (float)((now + (unsigned long)z * 850UL) % 2550UL) / 2550.0f; int zy = 30 - (int)(prog * 24.0f * kSleepAmt); if (zy >= 2 && zy <= 32) { display.setTextColor(z == 0 ? C_LIGHT : (z == 1 ? C_CYAN : C_YELLOW)); display.setCursor(132 + (int)(sinf(prog * PI * 2.0f + z) * 4.0f) + z * 5, zy); display.print(z == 1 ? "Z" : "z"); } }
  }

  if (isRadioPlaying) { int eqB = 3 + (int)((now / 110UL) % 5UL); display.fillRect(149, 10 - eqB, 2, eqB, C_GREEN); display.fillRect(152, 10 - (8 - eqB), 2, 8 - eqB, C_CYAN); display.fillRect(155, 10 - eqB, 2, eqB, C_YELLOW); }
}


// =========================================================================
// НАЧАЛО БЛОКА 23.3 ИЗ 25: ЭКРАН 2 (ИНТЕРНЕТ-РАДИО — 20 ВОЛН)
// =========================================================================
void drawScrollingRadioTitle(const String& txt, int x, int y, int maxWidth, uint16_t col, uint16_t frameCol = C_DARK_CARD) {
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(col);
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(txt.c_str());
  if (tw <= maxWidth) {
    u8g2_for_adafruit_gfx.setCursor(x + (maxWidth - tw) / 2, y);
    u8g2_for_adafruit_gfx.print(txt);
    return;
  }
  int overflow = tw - maxWidth + 16;
  unsigned long scrollMs = (unsigned long)overflow * 45UL;
  unsigned long cycle = 2000UL + scrollMs + 2000UL;
  unsigned long ph = millis() % cycle;
  int offset = 0;
  if (ph > 2000UL && ph < 2000UL + scrollMs) {
    offset = (int)(((ph - 2000UL) * (unsigned long)overflow) / scrollMs);
  } else if (ph >= 2000UL + scrollMs) {
    offset = overflow;
  }

  u8g2_for_adafruit_gfx.setCursor(x - offset, y);
  u8g2_for_adafruit_gfx.print(txt);

  int cardLeft = x - 4;
  int cardRight = x + maxWidth + 3;
  display.fillRect(0, y - 11, x, 14, C_DARK_CARD);
  display.fillRect(x + maxWidth, y - 11, 160 - (x + maxWidth), 14, C_DARK_CARD);
  display.fillRect(0, y - 11, cardLeft, 14, C_BG);
  display.fillRect(cardRight + 1, y - 11, 160 - (cardRight + 1), 14, C_BG);
  display.drawFastVLine(cardLeft, y - 11, 14, frameCol);
  display.drawFastVLine(cardRight, y - 11, 14, frameCol);
}

void drawRadioPage() {
  unsigned long now = millis();
  display.fillScreen(C_BG);

  display.fillRoundRect(4, 2, 152, 18, 5, C_DARK_CARD);
  display.drawRoundRect(4, 2, 152, 18, 5, isRadioPlaying ? C_GREEN : C_CYAN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(isRadioPlaying ? C_GREEN : C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(10, 15);
  u8g2_for_adafruit_gfx.print(isRadioPlaying ? "РАДИО • В ЭФИРЕ" : "РАДИО • ПАУЗА");

  char stNum[12];
  snprintf(stNum, sizeof(stNum), "%d/%d", currentRadioIndex + 1, TOTAL_RADIO_STATIONS);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(124, 15);
  u8g2_for_adafruit_gfx.print(stNum);

  uint16_t cardBorder = isRadioPlaying ? C_YELLOW : C_BLUE;
  display.fillRoundRect(6, 23, 148, 42, 6, C_DARK_CARD);
  display.drawRoundRect(6, 23, 148, 42, 6, cardBorder);

  String stName = String(FPSTR(radioStationNames[currentRadioIndex]));
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  int sw = u8g2_for_adafruit_gfx.getUTF8Width(stName.c_str());
  u8g2_for_adafruit_gfx.setCursor(max(10, (160 - sw) / 2), 40);
  u8g2_for_adafruit_gfx.print(stName);

  String safeTitle = getSafeStreamTitle();
  String trackTxt = isRadioPlaying ? (safeTitle.length() > 0 ? safeTitle : "Поток подключен...") : "1 тап — включить эфир";
  drawScrollingRadioTitle(trackTxt, 10, 58, 140, isRadioPlaying ? C_CYAN : C_LIGHT, cardBorder);

  display.fillRoundRect(6, 68, 148, 30, 5, C_DARK_CARD);
  uint16_t eqPal[6] = { C_GREEN, C_CYAN, C_YELLOW, C_ORANGE, C_PINK, C_PURPLE };
  for (int b = 0; b < 12; b++) {
    int bh = 3;
    if (isRadioPlaying) {
      float wave = fabs(sinf(now / 130.0f + b * 0.65f) * cosf(now / 210.0f - b * 0.4f));
      bh = 3 + (int)(wave * 15.0f);
    }
    int bx = 12 + b * 7;
    display.fillRoundRect(bx, 88 - bh, 5, bh, 1, isRadioPlaying ? eqPal[b % 6] : C_GRAY);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  char volBuf[12];
  snprintf(volBuf, sizeof(volBuf), "Гр:%d", radioVolume);
  u8g2_for_adafruit_gfx.setCursor(104, 80);
  u8g2_for_adafruit_gfx.print(volBuf);

  display.drawRect(102, 84, 46, 6, C_GRAY);
  int vFill = map(constrain(radioVolume, 0, 21), 0, 21, 0, 44);
  if (vFill > 0) display.fillRect(103, 85, vFill, 4, C_GREEN);

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(6, 111);
  u8g2_for_adafruit_gfx.print(isRadioPlaying ? "1т:Волна • 2т:Пауза" : "1т:Пуск • Удерж:Экран");
  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(16, 124);
  u8g2_for_adafruit_gfx.print("3т:Громк • 4т:Стоп/Выход");
}

void drawRadioScreensaver() {
  unsigned long now = millis();
  display.fillScreen(C_BG);

  for (int i = 0; i < 8; i++) {
    int nx = (i * 23 + (now / 45)) % 154 + 3;
    int ny = 24 + ((i * 17 + (int)(sinf(now / 600.0f + i) * 10)) % 75);
    display.fillCircle(nx, ny, 2, (i % 2 == 0) ? C_PURPLE : C_BLUE);
    display.drawFastVLine(nx + 2, ny - 6, 6, (i % 2 == 0) ? C_PURPLE : C_BLUE);
  }

  time_t tNow = time(nullptr);
  char timeStr[16] = "LIVE FM";
  if (tNow >= 1600000000) {
    struct tm t;
    localtime_r(&tNow, &t);
    snprintf(timeStr, sizeof(timeStr), "%02d:%02d", t.tm_hour, t.tm_min);
  }
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(8, 13);
  u8g2_for_adafruit_gfx.print(timeStr);

  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(98, 13);
  u8g2_for_adafruit_gfx.print("● ON AIR");

  String stName = String(FPSTR(radioStationNames[currentRadioIndex]));
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  int sw = u8g2_for_adafruit_gfx.getUTF8Width(stName.c_str());
  u8g2_for_adafruit_gfx.setCursor(max(4, (160 - sw) / 2), 34);
  u8g2_for_adafruit_gfx.print(stName);

  String safeTitle = getSafeStreamTitle();
  String trackTxt = (safeTitle.length() > 0) ? safeTitle : "Музыкальный эфир Кота-Батона";
  display.fillRoundRect(4, 40, 152, 18, 4, C_DARK_CARD);
  drawScrollingRadioTitle(trackTxt, 8, 53, 144, C_WHITE, C_DARK_CARD);

  uint16_t barCols[8] = { C_GREEN, C_CYAN, C_BLUE, C_PURPLE, C_PINK, C_RED, C_ORANGE, C_YELLOW };
  for (int b = 0; b < 16; b++) {
    float wave1 = sinf(now / 115.0f + b * 0.55f);
    float wave2 = cosf(now / 185.0f - b * 0.35f);
    int bh = 8 + (int)(fabs(wave1 * wave2) * 44.0f) + ((b % 3) * 3);
    bh = constrain(bh, 6, 56);
    int bx = 5 + b * 9 + (b / 2);
    uint16_t col = barCols[(b + (now / 600)) % 8];
    display.fillRoundRect(bx, 122 - bh, 7, bh, 2, col);
    display.fillRect(bx, 119 - bh, 7, 2, C_WHITE);
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 23.3 ИЗ 25
// =========================================================================



// =========================================================================
// НАЧАЛО БЛОКА 24.1 ИЗ 25: 3-ВКЛАДОЧНЫЙ SVG ВЕБ-ПУЛЬТ (ЧАСТЬ 1: ПИТОМЕЦ + 20 РАДИО)
// =========================================================================
const char WEB_HEAD[] PROGMEM = R"rawliteral(<!DOCTYPE html><html lang='ru'><head>
<meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>Кот-Батон Пульт V7.6 PRO</title><style>
:root{--bg:#0b1523;--card:#132238;--acc:#0ea5e9;--txt:#f1f5f9;--mut:#94a3b8;--ok:#10b981;--warn:#f59e0b;}
*{box-sizing:border-box;margin:0;padding:0;font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;}
body{background:var(--bg);color:var(--txt);padding:10px;max-width:480px;margin:0 auto;padding-bottom:32px;}
.hdr{display:flex;justify-content:space-between;align-items:center;background:var(--card);padding:11px 14px;border-radius:14px;margin-bottom:10px;border:1px solid #1e3a5f;}
.hdr h2{font-size:17px;color:#38bdf8;display:flex;align-items:center;gap:8px;}
.tabs{display:grid;grid-template-columns:repeat(3,1fr);gap:6px;margin-bottom:10px;}
.tab{background:var(--card);border:1px solid #1e3a5f;color:var(--mut);padding:9px 4px;border-radius:11px;font-size:12px;font-weight:700;cursor:pointer;display:flex;flex-direction:column;align-items:center;gap:4px;}
.tab.act{background:var(--acc);color:#fff;border-color:#38bdf8;}
.sec{display:none;}.sec.act{display:block;}
.card{background:var(--card);border-radius:12px;padding:12px;margin-bottom:10px;border:1px solid #1e3a5f;}
.title{font-size:11px;text-transform:uppercase;color:#7dd3fc;margin-bottom:8px;letter-spacing:0.5px;display:flex;align-items:center;gap:6px;font-weight:700;}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:7px;}
.grid3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:6px;}
button{background:#1b3354;color:#fff;border:1px solid #264673;padding:10px 6px;border-radius:9px;font-size:12px;font-weight:700;cursor:pointer;display:flex;align-items:center;justify-content:center;gap:5px;}
button:active{background:#0284c7;transform:scale(0.97);}
.accent{background:#0284c7;border-color:#38bdf8;}.tama{background:#059669;border-color:#10b981;}.mute{background:#b45309;border-color:#f59e0b;}.danger{background:#be123c;border-color:#f43f5e;}.purp{background:#7c3aed;border-color:#8b5cf6;}
.row{display:flex;gap:7px;margin-bottom:8px;align-items:center;}
input,select{flex:1;padding:9px 10px;border-radius:9px;border:1px solid #2b4c7e;background:#0f172a;color:#fff;font-size:14px;width:100%;}
.send-btn{width:100%;padding:11px;font-size:14px;margin-top:4px;}
#reply,.rad-box{margin-top:8px;padding:10px;border-radius:9px;background:#0f172a;border:1px solid #1e3a5f;font-size:13px;color:#e0f2fe;min-height:38px;white-space:pre-wrap;word-wrap:break-word;}
.rad-box{margin-top:0;margin-bottom:8px;min-height:34px;color:#38bdf8;font-weight:600;}
.err-box{margin-top:8px;padding:9px;border-radius:9px;background:#450a0a;border:1px solid #ef4444;color:#fecaca;font-size:12px;display:none;}
.st-txt{margin-top:6px;font-size:12px;color:#38bdf8;}
.ic{width:15px;height:15px;stroke:currentColor;fill:none;stroke-width:2;stroke-linecap:round;stroke-linejoin:round;flex-shrink:0;}
</style></head><body>

<div class="hdr">
  <h2><svg class="ic" viewBox="0 0 24 24"><path d="M12 5c.67 0 1.35.09 2 .26 1.78-2 5.03-2.84 6.42-2.26 1.4.58-.42 7-.42 7 .57 1.07 1 2.24 1 3.44C21 17.9 16.97 21 12 21s-9-3-9-7.56c0-1.25.5-2.4 1-3.44 0 0-1.89-6.42-.5-7 1.39-.58 4.72.23 6.5 2.23A9.04 9.04 0 0 1 12 5Z"/></svg> Кот-Батон V7.6</h2>
  <span style="font-size:11px;color:#10b981;font-weight:700;">24 экрана</span>
</div>

<div class="tabs">
  <div class="tab act" onclick="openTab(0,this)"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><path d="M8 14s1.5 2 4 2 4-2 4-2"/><line x1="9" y1="9" x2="9.01" y2="9"/><line x1="15" y1="9" x2="15.01" y2="9"/></svg>Питомец</div>
  <div class="tab" onclick="openTab(1,this)"><svg class="ic" viewBox="0 0 24 24"><rect x="2" y="3" width="20" height="14" rx="2"/><line x1="8" y1="21" x2="16" y2="21"/><line x1="12" y1="17" x2="12" y2="21"/></svg>Экраны (24)</div>
  <div class="tab" onclick="openTab(2,this)"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 0 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 0 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 0 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 0 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 0 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 0 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 0 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 0 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1Z"/></svg>Настройки</div>
</div>

<!-- ВКЛАДКА 0: ПИТОМЕЦ, РАДИО И ИИ-АНЕКДОТ -->
<div class="sec act" id="tab0">
  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><path d="M4.9 19.1C1 15.2 1 8.8 4.9 4.9"/><path d="M7.8 16.2c-2.3-2.3-2.3-6.1 0-8.5"/><circle cx="12" cy="12" r="2"/><path d="M16.2 7.8c2.3 2.3 2.3 6.1 0 8.5"/><path d="M19.1 4.9C23 8.8 23 15.1 19.1 19"/></svg> Интернет-Радио (Экран 2 — 20 волн)</div>
  <div class="rad-box" id="radTrack">Эфир на паузе</div>
  <div class="row"><select id="radSel" onchange="cmd('rad_st='+this.value)">
    <option value="0">1. Европа Плюс</option>
    <option value="1">2. Русское Радио</option>
    <option value="2">3. Наше Радио</option>
    <option value="3">4. Ретро FM</option>
    <option value="4">5. Радио Классик</option>
    <option value="5">6. Радио Рекорд</option>
    <option value="6">7. DFM Dance</option>
    <option value="7">8. Радио Jazz</option>
    <option value="8">9. Детское FM</option>
    <option value="9">10. Радио Маяк</option>
    <option value="10">11. Вести FM</option>
    <option value="11">12. Радио Ваня</option>
    <option value="12">13. Хит FM</option>
    <option value="13">14. Радио 7</option>
    <option value="14">15. Монте-Карло</option>
    <option value="15">16. MAXIMUM</option>
    <option value="16">17. Новое Радио</option>
    <option value="17">18. Европа Топ 40</option>
    <option value="18">19. Радио России</option>
    <option value="19">20. Культура FM</option>
  </select></div>
  <div class="grid3" style="margin-bottom:8px;">
    <button onclick="cmd('rad_prev=1')">Пред.</button>
    <button id="radBtn" class="tama" onclick="cmd('rad_tog=1')">Пуск / Стоп</button>
    <button onclick="cmd('rad_next=1')">След.</button>
  </div>
  <div class="row" style="margin-bottom:0;">
    <span style="font-size:12px;color:#94a3b8;">Громкость:</span>
    <input type="range" id="radVol" min="0" max="21" value="19" oninput="document.getElementById('rvVal').innerText=this.value" onchange="cmd('rad_vol='+this.value)">
    <span id="rvVal" style="font-size:12px;font-weight:700;width:22px;">19</span>
  </div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><path d="M21 15a2 2 0 0 1-2 2H7l-4 4V5a2 2 0 0 1 2-2h14a2 2 0 0 1 2 2z"/></svg> Анекдот / Шутка от ИИ</div>
  <button class="accent send-btn" onclick="cmd('joke=1')"><svg class="ic" viewBox="0 0 24 24"><polyline points="23 4 23 10 17 10"/><path d="M20.49 15a9 9 0 1 1-2.12-9.36L23 10"/></svg> Новый анекдот ИИ</button>
  <div id="reply">)rawliteral";
// =========================================================================
// КОНЕЦ БЛОКА 24.1 ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 24.2А ИЗ 25: SVG ВЕБ-ПУЛЬТ (ЧАСТЬ 2А: ХАРАКТЕРЫ И ЭКРАНЫ)
// =========================================================================
const char WEB_MID[] PROGMEM = R"rawliteral(</div><div id="aiErrBox" class="err-box"></div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><path d="M17 21v-2a4 4 0 0 0-4-4H5a4 4 0 0 0-4 4v2"/><circle cx="9" cy="7" r="4"/></svg> 10 Характеров (100 мордочек)</div>
  <div class="grid">
    <button class="tama" onclick="cmd('char=0')">Кот-Батон</button>
    <button class="tama" onclick="cmd('char=1')">Учёный</button>
    <button class="tama" onclick="cmd('char=2')">Хулиган</button>
    <button class="tama" onclick="cmd('char=3')">Мечтатель</button>
    <button class="tama" onclick="cmd('char=4')">Робот</button>
    <button class="tama" onclick="cmd('char=5')">Принцесса</button>
    <button class="tama" onclick="cmd('char=6')">Мультяшка</button>
    <button class="tama" onclick="cmd('char=7')">Аниме</button>
    <button class="purp" onclick="cmd('char=8')">Волшебник</button>
    <button class="purp" onclick="cmd('char=9')">Космик</button>
  </div>
  <div class="grid" style="margin-top:7px;">
    <button class="accent" onclick="cmd('mood=1')"><svg class="ic" viewBox="0 0 24 24"><polygon points="5 3 19 12 5 21 5 3"/></svg> След. эмоция</button>
    <button id="autoMoodBtn" class="accent" onclick="toggleAutoMood()">Автороли</button>
  </div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><path d="M20.84 4.61a5.5 5.5 0 0 0-7.78 0L12 5.67l-1.06-1.06a5.5 5.5 0 0 0-7.78 7.78l1.06 1.06L12 21.23l7.78-7.78 1.06-1.06a5.5 5.5 0 0 0 0-7.78z"/></svg> Уход за Тамагочи-Котом (Экран 6)</div>
  <div class="grid3">
    <button class="tama" onclick="cmd('cat_feed=1')">Покормить</button>
    <button class="tama" onclick="cmd('cat_play=1')">Поиграть</button>
    <button class="purp" onclick="cmd('cat_sleep=1')">Сон / Старт</button>
  </div></div>
</div>

<!-- ВКЛАДКА 1: ВСЕ 24 ЭКРАНА И ОТКРЫТКИ -->
<div class="sec" id="tab1">
  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="7"/><rect x="14" y="3" width="7" height="7"/><rect x="14" y="14" width="7" height="7"/><rect x="3" y="14" width="7" height="7"/></svg> Основные экраны (повтор = 1 тап)</div>
  <div class="grid3" style="margin-bottom:7px;">
    <button class="accent" onclick="cmd('page=0')">0. Глаза</button>
    <button class="purp" onclick="cmd('page=1')">1. Существо</button>
    <button class="tama" onclick="cmd('page=2')">2. Радио (20)</button>
  </div>
  <div class="grid">
    <button onclick="cmd('page=3')">3. Часы и Мир</button>
    <button onclick="cmd('page=4')">4. Погода (5)</button>
    <button onclick="cmd('page=5')">5. Открытки</button>
    <button class="tama" onclick="cmd('page=6')">6. Тамагочи</button>
    <button onclick="cmd('page=7')">7. Анекдот ИИ</button>
    <button class="purp" onclick="cmd('page=8')">8. Оракул Кота</button>
    <button class="purp" onclick="cmd('page=9')">9. Биоритмы</button>
    <button onclick="cmd('page=10')">10. Календарь</button>
    <button onclick="cmd('page=11')">11. Какой день</button>
    <button onclick="cmd('page=12')">12. Курсы ЦБ</button>
    <button onclick="cmd('page=13')">13. Луна</button>
    <button onclick="cmd('page=14')">14. Солнце</button>
  </div>
  <div class="grid" style="margin-top:7px;">
    <button class="accent" onclick="cmd('upd_wth=1')">Обновить погоду</button>
    <button class="accent" onclick="cmd('upd_rates=1')">Обновить курсы ЦБ</button>
  </div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><rect x="2" y="6" width="20" height="12" rx="2"/><line x1="6" y1="12" x2="10" y2="12"/><line x1="8" y1="10" x2="8" y2="14"/></svg> Игры, Фокусы и Система</div>
  <div class="grid3">
    <button onclick="cmd('page=15')">15. К-Н-Б</button>
    <button onclick="cmd('page=16')">16. Кубик D6</button>
    <button onclick="cmd('page=17')">17. Монетка</button>
    <button onclick="cmd('page=18')">18. D12/D20</button>
    <button onclick="cmd('page=19')">19. Квадрат</button>
    <button onclick="cmd('page=20')">20. Телепат</button>
    <button onclick="cmd('page=21')">21. Алхимик</button>
    <button onclick="cmd('page=22')">22. Страна</button>
    <button onclick="cmd('page=23')">23. Система</button>
  </div>
  <button class="tama send-btn" style="margin-top:7px;" onclick="cmd('nextpage=1')">Следующий экран (0..23)</button>

  <div class="grid3" style="margin-top:7px;">
    <button class="accent" onclick="cmd('tap=1')">1 тап</button>
    <button class="tama" onclick="cmd('tap=2')">2 тапа</button>
    <button class="tama" onclick="cmd('tap=3')">3 тапа</button>
  </div>
  <button class="mute send-btn" style="margin-top:7px;" onclick="cmd('saver=1')">Запустить визуальную заставку (6 сцен)</button></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><rect x="3" y="3" width="18" height="18" rx="2"/><circle cx="8.5" cy="8.5" r="1.5"/><polyline points="21 15 16 10 5 21"/></svg> Живая открытка (Экран 5)</div>
  <div class="grid3">
    <button onclick="cmd('hol=1')">Новый год</button>
    <button onclick="cmd('hol=2')">Рождество</button>
    <button onclick="cmd('hol=3')">23 Февраля</button>
    <button onclick="cmd('hol=4')">8 Марта</button>
    <button onclick="cmd('hol=5')">1 Мая</button>
    <button onclick="cmd('hol=6')">9 Мая</button>
    <button onclick="cmd('p_time=1')">Утро</button>
    <button onclick="cmd('p_time=2')">День</button>
    <button onclick="cmd('p_time=3')">Вечер</button>
    <button onclick="cmd('p_time=0')">Ночь</button>
    <button onclick="cmd('p_wth=1')">Осадки</button>
    <button class="accent" onclick="cmd('p_auto=1')">Авто-откр.</button>
  </div></div>
</div>
)rawliteral";
// =========================================================================
// КОНЕЦ БЛОКА 24.2А ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 24.2Б ИЗ 25: SVG ВЕБ-ПУЛЬТ (ЧАСТЬ 2Б: НАСТРОЙКИ И JS)
// =========================================================================
const char WEB_TAIL[] PROGMEM = R"rawliteral(<!-- ВКЛАДКА 2: НАСТРОЙКИ -->
<div class="sec" id="tab2">
  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><path d="M22 12h-4l-3 9L9 3l-3 9H2"/></svg> Биоритмы (Дата рождения для Экрана 9)</div>
  <div class="row"><input type="date" id="bDate"><button class="tama" style="width:auto;padding:0 14px;" onclick="saveBirth()">Сохранить</button></div>
  <div id="birthStatus" class="st-txt"></div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="13" r="8"/><path d="M12 9v4l2 2"/><path d="M5 3 2 6"/><path d="m22 6-3-3"/></svg> Будильник (1 мин, автовыключение)</div>
  <div class="row"><input type="time" id="alTime" value="07:30"><button id="alBtn" class="mute" style="width:auto;padding:0 12px;" onclick="saveAlarm(1)">ВЫКЛ</button><button class="danger" style="width:auto;padding:0 10px;" onclick="cmd('al_stop=1')">Стоп</button></div>
  <div id="alarmStatus" class="st-txt"></div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"/><path d="M19.07 4.93a10 10 0 0 1 0 14.14"/></svg> Звук, яркость, сенсор и микрофон</div>
  <div class="grid">
    <button class="accent" onclick="cmd('bright=1')">Яркость экрана</button>
    <button id="micBtn" class="tama" onclick="toggleMic()">Микрофон: ВКЛ/ВЫКЛ</button>
    <button id="muteBtn" class="tama" onclick="toggleMute()">Звук: ВКЛ/ВЫКЛ</button>
    <button id="touchBtn" class="tama" onclick="toggleTouch()">Тач-кнопка</button>
  </div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><line x1="2" y1="12" x2="22" y2="12"/><path d="M12 2a15.3 15.3 0 0 1 4 10 15.3 15.3 0 0 1-4 10 15.3 15.3 0 0 1-4-10 15.3 15.3 0 0 1 4-10z"/></svg> Город и часовой пояс</div>
  <div class="row"><select id="cityPreset" onchange="pickPreset()">
    <option value="">-- Быстрый выбор города --</option>
    <option value="Magnitogorsk|YEKT-5">Магнитогорск (UTC+5)</option>
    <option value="Chelyabinsk|YEKT-5">Челябинск (UTC+5)</option>
    <option value="Yekaterinburg|YEKT-5">Екатеринбург (UTC+5)</option>
    <option value="Ufa|YEKT-5">Уфа (UTC+5)</option>
    <option value="Moscow|MSK-3">Москва (UTC+3)</option>
    <option value="Saint Petersburg|MSK-3">Санкт-Петербург (UTC+3)</option>
    <option value="Kazan|MSK-3">Казань (UTC+3)</option>
    <option value="Samara|SAMT-4">Самара (UTC+4)</option>
    <option value="Novosibirsk|NOVT-7">Новосибирск (UTC+7)</option>
  </select></div>
  <div class="row"><input id="cityIn" placeholder="Город"><input id="tzIn" style="max-width:100px" placeholder="TZ"></div>
  <button class="tama" style="width:100%" onclick="saveCity()">Применить город</button>
  <div id="cityStatus" class="st-txt"></div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><rect x="3" y="11" width="18" height="11" rx="2"/><path d="M7 11V7a5 5 0 0 1 10 0v4"/></svg> API-ключ нейросети (для анекдотов ИИ)</div>
  <div class="row"><select id="prov" onchange="loadProvKey()">
    <option value="0">Z.ai GLM-4.5-Flash (Бесплатно)</option>
    <option value="4">Google Gemini (через шлюз)</option>
    <option value="3">GigaChat (Сбер)</option>
    <option value="1">DeepSeek</option>
    <option value="2">Alibaba Qwen</option>
  </select></div>
  <div class="row"><input id="apikey" type="text" placeholder="Вставьте API-ключ...">
  <button class="tama" style="width:auto;padding:0 14px" onclick="saveKey()">Сохранить</button></div>
  <div id="keyStatus" class="st-txt"></div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><path d="M5 12.55a11 11 0 0 1 14.08 0"/><path d="M8.53 16.11a6 6 0 0 1 6.95 0"/><line x1="12" y1="20" x2="12.01" y2="20"/></svg> Настройка Wi-Fi</div>
  <div class="row"><select id="wifiScanSel" onchange="if(this.value)document.getElementById('wifiSsidIn').value=this.value;"><option value="">-- Нажмите «Найти» --</option></select>
  <button class="tama" style="width:auto;padding:0 12px" onclick="scanWifi()">Найти</button></div>
  <div class="row"><input id="wifiSsidIn" placeholder="Или введите имя сети Wi-Fi"></div>
  <div class="row"><input id="wifiPassIn" type="text" placeholder="Пароль от Wi-Fi"></div>
  <button class="accent" style="width:100%" onclick="saveWifi()">Сохранить Wi-Fi и перезагрузить</button>
  <div id="wifiStatus" class="st-txt"></div>
  <button class="danger" style="width:100%;margin-top:8px" onclick="resetWifi()">Сбросить Wi-Fi</button></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4"/><polyline points="17 8 12 3 7 8"/><line x1="12" y1="3" x2="12" y2="15"/></svg> Обновление прошивки по воздуху (OTA)</div>
  <div class="row"><input type="file" id="otaFile" accept=".bin"></div>
  <button class="purp" style="width:100%" onclick="uploadOta()">Прошить .bin по Wi-Fi</button>
  <div id="otaStatus" class="st-txt"></div></div>
</div>
<script>
const openTab=(i,el)=>{document.querySelectorAll('.tab').forEach(x=>x.classList.remove('act'));document.querySelectorAll('.sec').forEach(x=>x.classList.remove('act'));el.classList.add('act');document.getElementById('tab'+i).classList.add('act');};
const cmd=(q)=>{if(q==='joke=1')document.getElementById('reply').innerText='Генерирую анекдот...';fetch('/cmd?'+q+'&t='+Date.now(),{cache:'no-store'}).catch(()=>{});};
const saveBirth=async()=>{let d=document.getElementById('bDate').value;if(!d)return;document.getElementById('birthStatus').innerText='Сохраняю...';let r=await fetch('/savebirth?d='+encodeURIComponent(d),{cache:'no-store'});document.getElementById('birthStatus').innerText=await r.text();};
const saveAlarm=async(tog)=>{let t=document.getElementById('alTime').value||'07:30';let r=await(await fetch('/savealarm?t='+encodeURIComponent(t)+'&tog='+(tog?1:0),{cache:'no-store'})).text();document.getElementById('alarmStatus').innerText=r;};
const pickPreset=()=>{let v=document.getElementById('cityPreset').value;if(!v)return;let p=v.split('|');document.getElementById('cityIn').value=p[0];document.getElementById('tzIn').value=p[1];};
const saveCity=async()=>{let c=document.getElementById('cityIn').value.trim();let z=document.getElementById('tzIn').value.trim();if(!c)return;document.getElementById('cityStatus').innerText='Обновляю...';let r=await fetch('/savecity?city='+encodeURIComponent(c)+'&tz='+encodeURIComponent(z),{cache:'no-store'});document.getElementById('cityStatus').innerText=await r.text();};
const toggleMic=async()=>{let r=await(await fetch('/cmd?mic=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('micBtn');b.innerText=(r==='OFF')?'Микрофон: ВЫКЛ':'Микрофон: ВКЛ';b.className=(r==='OFF')?'mute':'tama';};
const toggleMute=async()=>{let r=await(await fetch('/cmd?mute=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('muteBtn');b.innerText=(r==='MUTED')?'Звук: ВЫКЛ':'Звук: ВКЛ';b.className=(r==='MUTED')?'mute':'tama';};
const toggleTouch=async()=>{let r=await(await fetch('/cmd?touch=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('touchBtn');b.innerText=(r==='LOCKED')?'Тач: ВЫКЛ':'Тач: ВКЛ';b.className=(r==='LOCKED')?'mute':'tama';};
const toggleAutoMood=async()=>{let r=await(await fetch('/cmd?automood=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('autoMoodBtn');b.innerText=(r==='ON')?'Автороли: ВКЛ':'Автороли: ВЫКЛ';b.className=(r==='ON')?'accent':'mute';};
const updateAiUi=(d)=>{let rep=document.getElementById('reply');let eb=document.getElementById('aiErrBox');if(d.text&&rep.innerText!==d.text)rep.innerText=d.text;if(d.error&&d.error.length>0){eb.style.display='block';eb.innerText='Ошибка ИИ: '+d.error;}else{eb.style.display='none';eb.innerText='';}if(typeof d.rad_play!=='undefined'){document.getElementById('radSel').value=d.rad_st;document.getElementById('radVol').value=d.rad_vol;document.getElementById('rvVal').innerText=d.rad_vol;let rb=document.getElementById('radBtn');rb.innerText=d.rad_play?'Стоп':'Пуск';rb.className=d.rad_play?'mute':'tama';document.getElementById('radTrack').innerText=d.rad_play?(d.rad_title||'Эфир подключен...'):'Эфир на паузе';}if(typeof d.al_en!=='undefined'){let ab=document.getElementById('alBtn');ab.innerText=d.al_ring?'ЗВОНИТ!':(d.al_en?'ВКЛ':'ВЫКЛ');ab.className=(d.al_en||d.al_ring)?'tama':'mute';if(document.activeElement!==document.getElementById('alTime')&&d.al_time)document.getElementById('alTime').value=d.al_time;}};
const loadProvKey=async()=>{let p=document.getElementById('prov').value;document.getElementById('keyStatus').innerText='Загружаю...';let k=await(await fetch('/getkey?prov='+p,{cache:'no-store'})).text();document.getElementById('apikey').value=k;document.getElementById('keyStatus').innerText=k?'Ключ загружен':'Ключ не задан';};
const saveKey=async()=>{let k=document.getElementById('apikey').value.trim();let p=document.getElementById('prov').value;document.getElementById('keyStatus').innerText='Сохраняю...';let r=await fetch('/savekey?prov='+p+'&key='+encodeURIComponent(k),{cache:'no-store'});document.getElementById('keyStatus').innerText=await r.text();};
const scanWifi=async()=>{let sel=document.getElementById('wifiScanSel');document.getElementById('wifiStatus').innerText='Сканирую сети...';try{let r=await(await fetch('/scanwifi?t='+Date.now(),{cache:'no-store'})).text();sel.innerHTML=r;document.getElementById('wifiStatus').innerText='Выберите сеть из списка';}catch(e){document.getElementById('wifiStatus').innerText='Ошибка поиска';}};
const saveWifi=async()=>{let s=document.getElementById('wifiSsidIn').value.trim();let p=document.getElementById('wifiPassIn').value;if(!s)return;document.getElementById('wifiStatus').innerText='Сохранено! Перезагрузка...';try{await fetch('/savewifi?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(p),{cache:'no-store'});}catch(e){}};
const resetWifi=()=>{if(confirm('Сбросить Wi-Fi?'))fetch('/cmd?resetwifi=1',{cache:'no-store'});};
const uploadOta=()=>{let f=document.getElementById('otaFile').files[0];if(!f){alert('Выберите .bin файл!');return;}let st=document.getElementById('otaStatus');let fd=new FormData();fd.append('update',f);let xhr=new XMLHttpRequest();xhr.upload.onprogress=(e)=>{if(e.lengthComputable)st.innerText='Загрузка: '+Math.round(e.loaded*100/e.total)+'%';};xhr.onload=()=>{st.innerText=(xhr.status===200)?'Готово! Перезагрузка...':'Ошибка прошивки!';};xhr.onerror=()=>{st.innerText='Сбой соединения';};xhr.open('POST','/update');xhr.send(fd);};
window.onload=async()=>{document.getElementById('prov').value=')rawliteral";
// =========================================================================
// КОНЕЦ БЛОКА 24.2Б ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 24.3А ИЗ 25: API-ОБРАБОТЧИКИ SVG ВЕБ-ПУЛЬТА (ЧАСТЬ 1)
// =========================================================================
bool pendingJokeRequest = false;
bool pendingWeatherUpdate = false;
bool touchLocked = false;
unsigned long lastUserInteraction = 0;
unsigned long lastWeatherUpdate = 0;
unsigned long lastRatesUpdate = 0;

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

void initPageOnEnter(int page, unsigned long now) {
  clockSubMode = 0;
  weatherSubPage = 0;
  calMonthOffset = 0;
  sunSubPage = 0;
  bioSubPage = 0;
  if (page == 0)       triggerNextUniqueMoodAndChar();
  else if (page == 5)  {
    forcedHolidayCode = 0;
    forcedDayPhase = -1;
    forcedSeason = -1;
    forcedWeather = -1;
    biomeIndex = (getTodayPostcardHoliday() > 0) ? 11 : getNextUniqueBiome();
    lastPostcardAutoSwitch = now;
  }
  else if (page == 7)  aiPageOpenedTime = now;
  else if (page == 8)  oracleSpinning = false;
  else if (page == 12 && (!ratesLoadedOnce || now - lastRatesUpdate > 3600000UL)) pendingRatesUpdate = true;
  else if (page == 15) { rpsChoice = -1; rpsSpinning = false; }
  else if (page == 16) diceD6Spin = false;
  else if (page == 17) coinSpin = false;
  else if (page == 18) { polyDiceSpin = false; fortuneCookieActive = false; }
  else if (page == 19) resetMagicSquareGame();
  else if (page == 20) resetTelepathGame();
  else if (page == 22 && geoQuizIdx < 0) nextGeoAnimalRound();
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

  if (server.hasArg("al_stop")) {
    stopAlarmRinging(true);
  }

  if (server.hasArg("tap")) {
    int tCount = server.arg("tap").toInt();
    if (tCount == 1)      handleSingleTapAction();
    else if (tCount == 2) handleDoubleTapAction();
    else if (tCount == 3) handleTripleTapAction();
  }

  if (server.hasArg("nextpage")) {
    currentPage = (currentPage + 1) % TOTAL_PAGES;
    initPageOnEnter(currentPage, now);
    if (currentPage == 1) playKawaiiEmotionVoice(curEmotionIdx);
    else playTapSound();
  }
  if (server.hasArg("page")) {
    int p = server.arg("page").toInt();
    if (p >= 0 && p < TOTAL_PAGES) {
      if (currentPage == p) {
        handleSingleTapAction();
      } else {
        currentPage = p;
        initPageOnEnter(currentPage, now);
        if (currentPage == 1) playKawaiiEmotionVoice(curEmotionIdx);
        else playTapSound();
      }
    }
  }

  if (server.hasArg("upd_wth")) {
    currentPage = 4;
    weatherSubPage = 0;
    pendingWeatherUpdate = true;
    playTapSound();
  }
  if (server.hasArg("upd_rates")) {
    currentPage = 12;
    pendingRatesUpdate = true;
    playTapSound();
  }

  // Команды Интернет-Радио (Экран 2)
  if (server.hasArg("rad_st")) {
    int st = constrain(server.arg("rad_st").toInt(), 0, TOTAL_RADIO_STATIONS - 1);
    currentPage = 2;
    startWebRadio(st);
  }
  if (server.hasArg("rad_tog")) {
    if (isRadioPlaying) stopWebRadio();
    else { currentPage = 2; startWebRadio(currentRadioIndex); }
  }
  if (server.hasArg("rad_next")) { currentPage = 2; nextRadioStation(); }
  if (server.hasArg("rad_prev")) { currentPage = 2; prevRadioStation(); }
  if (server.hasArg("rad_vol"))  { setRadioVolume(server.arg("rad_vol").toInt()); savePreferences(); }

  if (server.hasArg("hol")) {
    forcedHolidayCode = (uint8_t)constrain(server.arg("hol").toInt(), 1, 6);
    currentPage = 5; playHappySound();
  }
  if (server.hasArg("p_time")) {
    forcedDayPhase = constrain(server.arg("p_time").toInt(), 0, 3);
    currentPage = 5; playTapSound();
  }
  if (server.hasArg("p_sea")) {
    forcedSeason = constrain(server.arg("p_sea").toInt(), 0, 3);
    currentPage = 5; playTapSound();
  }
  if (server.hasArg("p_wth")) {
    forcedWeather = constrain(server.arg("p_wth").toInt(), 0, 1);
    currentPage = 5; playTapSound();
  }
  if (server.hasArg("p_auto")) {
    forcedHolidayCode = 0;
    forcedDayPhase = -1;
    forcedSeason = -1;
    forcedWeather = -1;
    biomeIndex = (getTodayPostcardHoliday() > 0) ? 11 : getNextUniqueBiome();
    lastPostcardAutoSwitch = now;
    currentPage = 5;
    playHappySound();
  }
  if (server.hasArg("mood")) {
    if (currentPage == 1) {
      registerKawaiiTouch();
      setNextEmotion(getNextKawaiiEmotion(false), 1100UL, true);
    } else {
      currentPage = 0; triggerNextUniqueMoodAndChar();
      affectionLevel = min(100, affectionLevel + 5); savePreferences(); playTapSound();
    }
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
  if (server.hasArg("mic")) {
    micEnabled = !micEnabled;
    playTapSound();
    server.send(200, "text/plain", micEnabled ? "ON" : "OFF");
    return;
  }
  if (server.hasArg("sound"))     { playRandomMelody(); }
  if (server.hasArg("bright"))    { setScreenBrightness(!highBrightness); playTapSound(); }
  if (server.hasArg("mute")) {
    soundMuted = !soundMuted;
    if (soundMuted) clearSoundQueue();
    savePreferences();
    if (!soundMuted) playTapSound();
    server.send(200, "text/plain", soundMuted ? "MUTED" : "UNMUTED"); return;
  }
  if (server.hasArg("touch")) {
    touchLocked = !touchLocked; playTapSound();
    server.send(200, "text/plain", touchLocked ? "LOCKED" : "UNLOCKED"); return;
  }
  if (server.hasArg("cat_feed"))  { currentPage = 6; feedTamagotchiCat(); }
  if (server.hasArg("cat_play"))  { currentPage = 6; playTamagotchiCat(); }
  if (server.hasArg("cat_sleep")) { currentPage = 6; toggleSleepTamagotchiCat(); }
  if (server.hasArg("joke"))      { currentPage = 7; aiPageOpenedTime = now; pendingJokeRequest = true; aiThought = "Подбираю анекдот..."; playTapSound(); }
  if (server.hasArg("saver"))     {
    isAsleep = true;
    saverRoundFinished = false;
    int totalScenes = micDetected ? (TOTAL_GAME_SAVERS + 1) : TOTAL_GAME_SAVERS;
    activeSaverId = getNextUniqueSaver(totalScenes);
    playTapSound();
  }
  if (server.hasArg("resetwifi")) {
    prefs.begin("kotbaton", false); prefs.remove("wifi_ssid"); prefs.remove("wifi_pass"); prefs.end();
    server.send(200, "text/plain", "OK"); delay(500); ESP.restart(); return;
  }
  server.send(200, "text/plain", "OK");
}
// =========================================================================
// КОНЕЦ БЛОКА 24.3А ИЗ 25
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 24.3Б ИЗ 25: API-ОБРАБОТЧИКИ SVG ВЕБ-ПУЛЬТА (ЧАСТЬ 2)
// =========================================================================
void handleWebStatus() {
  server.sendHeader("Connection", "close");
  JSONVar obj;
  obj["busy"]      = pendingJokeRequest || pendingWeatherUpdate;
  obj["text"]      = aiThought;
  obj["error"]     = lastAiError;
  obj["rad_play"]  = isRadioPlaying;
  obj["rad_st"]    = currentRadioIndex;
  obj["rad_vol"]   = radioVolume;
  obj["rad_title"] = getSafeStreamTitle();

  char alBuf[8];
  snprintf(alBuf, sizeof(alBuf), "%02d:%02d", alarmHour, alarmMinute);
  obj["al_en"]   = alarmEnabled;
  obj["al_ring"] = isAlarmRinging;
  obj["al_time"] = String(alBuf);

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
      currentPage = 9; bioSubPage = 0; isAsleep = false;
      lastUserInteraction = millis(); lastActivity = millis();
      playHappySound();
      server.send(200, "text/plain; charset=utf-8", "Дата сохранена!");
      return;
    }
  }
  server.send(400, "text/plain; charset=utf-8", "Неверный формат даты");
}

void handleSaveAlarm() {
  server.sendHeader("Connection", "close");
  String tStr = server.hasArg("t") ? server.arg("t") : "";
  if (tStr.length() >= 5) {
    alarmHour   = constrain(tStr.substring(0, 2).toInt(), 0, 23);
    alarmMinute = constrain(tStr.substring(3, 5).toInt(), 0, 59);
  }
  if (server.hasArg("tog") && server.arg("tog").toInt() == 1) {
    alarmEnabled = !alarmEnabled;
    if (!alarmEnabled && isAlarmRinging) stopAlarmRinging(true);
  }
  lastTriggeredAlarmDay = -1;
  savePreferences();
  playTapSound();
  char buf[40];
  snprintf(buf, sizeof(buf), "Будильник %s на %02d:%02d", alarmEnabled ? "ВКЛ" : "ВЫКЛ", alarmHour, alarmMinute);
  server.send(200, "text/plain; charset=utf-8", buf);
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
    pendingWeatherUpdate = true;
    currentPage = 4; weatherSubPage = 0; isAsleep = false; lastUserInteraction = millis(); lastActivity = millis();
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
  server.on("/savealarm", HTTP_GET, handleSaveAlarm);
  server.on("/savecity", HTTP_GET, handleSaveCity);
  server.on("/scanwifi", HTTP_GET, handleScanWifi);
  server.on("/savewifi", HTTP_GET, handleSaveWifi);
  server.on("/update", HTTP_POST, []() {
    if (!server.authenticate(OTA_WEB_USER, OTA_WEB_PASS)) {  // [v6] защита OTA паролем
      return server.requestAuthentication();
    }
    server.sendHeader("Connection", "close");
    server.send(Update.hasError() ? 500 : 200, "text/plain", Update.hasError() ? "FAIL" : "OK");
    delay(600);
    if (!Update.hasError()) ESP.restart();
  }, []() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      if (isRadioPlaying) stopWebRadio();
      Update.begin(UPDATE_SIZE_UNKNOWN);
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      Update.write(upload.buf, upload.currentSize);
    } else if (upload.status == UPLOAD_FILE_END) {
      Update.end(true);
    }
  });
  // [v2] Диагностика крахов: http://kotbaton.local/diag или http://<IP>/diag
  server.on("/diag", HTTP_GET, []() {
    String s = "=== КОТ-БАТОН: ДИАГНОСТИКА ===\n";
    s += "Heap сейчас:     " + String((unsigned int)ESP.getFreeHeap()) + " Б\n";
    s += "MaxAlloc сейчас: " + String((unsigned int)ESP.getMaxAllocHeap()) + " Б\n";
    s += "Причина ребута:  " + String(resetReasonName(cjResetCause)) + "\n";
    s += "Ребутов подряд:  " + String((unsigned int)cjBoots) + "\n";
    s += "--- Прошлый сеанс ---\n";
    s += "Проработал: " + String((unsigned int)lastRun.uptime) + " c";
    s += ", минимум heap: " + String((unsigned int)lastRun.minHeap);
    s += ", maxAlloc: " + String((unsigned int)lastRun.maxAlloc);
    s += ", метка: " + String(lastRun.lastTag) + "\n";
    s += "--- Журнал последних событий ---\n";
    for (uint8_t i = 0; i < CJ_MAX; i++) {
      CJEntry& e = cjLog[(cjHead + i) % CJ_MAX];
      if (e.stamp) s += String(e.stamp / 1000) + " c: " + e.tag + "\n";
    }
    server.send(200, "text/plain; charset=utf-8", s);
  });
  // [v6] Журнал событий: http://kotbaton.local/log или http://<IP>/log
  server.on("/log", HTTP_GET, []() {
    String s = "=== КОТ-БАТОН: ЖУРНАЛ СОБЫТИЙ ===\n";
    uint32_t nowSec = millis() / 1000UL;
    for (uint8_t i = 0; i < LOG_MAX; i++) {
      uint8_t li = (logHead + i) % LOG_MAX;
      if (logStamp[li] == 0 && logBuf[li][0] == 0) continue;
      char line[84];
      snprintf(line, sizeof(line), "[%6u c] %s\n", (unsigned)logStamp[li], logBuf[li]);
      s += line;
    }
    s += "Сейчас: " + String((unsigned int)nowSec) + " c\n";
    server.send(200, "text/plain; charset=utf-8", s);
  });
  server.begin();
}
// =========================================================================
// КОНЕЦ БЛОКА 24.3Б ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 25А ИЗ 25: ФИЗИКА ГЛАЗ И ДЕЙСТВИЯ ТАЧ-КНОПКИ (ЭКРАНЫ 0..23) [160x128]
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
    float dx = random(-10, 11);
    float dy = random(-6, 7);
    leftEye.targetX = (80 - EYE_SPACING) + dx;
    rightEye.targetX = (80 + EYE_SPACING) + dx;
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
      if (blinkProgress >= 1.0f) { blinkProgress = 1.0f; blinkClosing = false; }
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
  } else if (currentPage == 1) {
    registerKawaiiTouch();
    if (millis() >= kawaiiLoveBurstUntil) {
      const int nicePool[14] = { 1, 6, 7, 8, 9, 10, 11, 28, 30, 31, 33, 40, 44, 47 };
      setNextEmotion(nicePool[random(0, 14)], 1100UL, true);
    }
  } else if (currentPage == 2) {
    if (!isRadioPlaying && getSafeStreamTitle().length() == 0) startWebRadio(currentRadioIndex);
    else nextRadioStation();
  }
  else if (currentPage == 3)  { clockSubMode = (clockSubMode + 1) % 2; playTapSound(); }
  else if (currentPage == 4)  { weatherSubPage = (weatherSubPage + 1) % 5; playTapSound(); }
  else if (currentPage == 5)  { forcedHolidayCode = 0; biomeIndex = getNextUniqueBiome(); lastPostcardAutoSwitch = millis(); playTapSound(); }
  else if (currentPage == 6)  { feedTamagotchiCat(); }
  else if (currentPage == 7)  { aiPageOpenedTime = millis(); pendingJokeRequest = true; playTapSound(); }
  else if (currentPage == 8)  { castOracleReading(); }
  else if (currentPage == 9)  { bioSubPage = (bioSubPage + 1) % 2; playTapSound(); }
  else if (currentPage == 10) { calMonthOffset = (calMonthOffset + 1) % 12; playTapSound(); }
  else if (currentPage == 12) { pendingRatesUpdate = true; playTapSound(); }
  else if (currentPage == 14) { sunSubPage = (sunSubPage + 1) % 2; playTapSound(); }
  else if (currentPage == 15) { startRpsGame(); }
  else if (currentPage == 16) { rollDiceD6(); }
  else if (currentPage == 17) { flipCoin(); }
  else if (currentPage == 18) { rollDicePoly(false); }
  else if (currentPage == 19) {
    if (magicStep < 0) { magicStep = 0; playTapSound(); }
    else if (magicStep < 4) { magicStep++; if (magicStep == 4) playSecretMelody(); else playTapSound(); }
    else { resetMagicSquareGame(); playTapSound(); }
  }
  else if (currentPage == 20) {
    if (telepathStep < 0) { telepathStep = 0; playTapSound(); }
    else if (telepathStep < 6) { telepathSum |= (1 << telepathStep); telepathStep++; if (telepathStep == 6) playSecretMelody(); else playTapSound(); }
    else { resetTelepathGame(); playTapSound(); }
  }
  else if (currentPage == 21) {
    if (alchCursor == 0) alchSlotA = nextUnlockedElem(alchSlotA);
    else alchSlotB = nextUnlockedElem(alchSlotB);
    playTapSound();
  }
  else if (currentPage == 22) {
    if (geoQuizIdx < 0 || geoQuizRevealed) { nextGeoAnimalRound(); playTapSound(); }
    else { geoQuizRevealed = true; playHappySound(); }
  }
  else playTapSound();
}

void handleDoubleTapAction() {
  if (currentPage == 1) {
    registerKawaiiTouch();
    if (millis() >= kawaiiLoveBurstUntil) {
      const int wowPool[13] = { 12, 13, 14, 15, 16, 17, 29, 32, 35, 36, 38, 43, 45 };
      setNextEmotion(wowPool[random(0, 13)], 1000UL, true);
    }
  } else if (currentPage == 2) {
    if (isRadioPlaying) stopWebRadio();
    else startWebRadio(currentRadioIndex);
  } else if (currentPage == 4) {
    pendingWeatherUpdate = true;
    playTapSound();
  } else if (currentPage == 6) {
    playTamagotchiCat();
  } else if (currentPage == 8) {
    oracleMode = (oracleMode + 1) % 3;
    castOracleReading();
  } else if (currentPage == 18) {
    rollDicePoly(true);
  } else if (currentPage == 20) {
    if (telepathStep >= 0 && telepathStep < 6) {
      telepathStep++;
      if (telepathStep == 6) playSecretMelody();
      else playTapSound();
    }
  } else if (currentPage == 21) {
    alchCursor = (alchCursor + 1) % 2;
    playTapSound();
  } else {
    setScreenBrightness(!highBrightness);
    playTapSound();
  }
}

void handleTripleTapAction() {
  if (currentPage == 1) {
    registerKawaiiTouch();
    if (millis() >= kawaiiLoveBurstUntil) {
      const int teasePool[13] = { 18, 19, 23, 24, 25, 26, 27, 34, 37, 39, 41, 42, 48 };
      setNextEmotion(teasePool[random(0, 13)], 1100UL, true);
    }
  } else if (currentPage == 2) {
    int nextVol = (radioVolume < 11) ? 14 : ((radioVolume < 18) ? 20 : 8);
    setRadioVolume(nextVol);
    savePreferences();
    playTapSound();
  } else if (currentPage == 6) {
    toggleSleepTamagotchiCat();
  } else if (currentPage == 18) {
    triggerFortuneCookie();
  } else if (currentPage == 21) {
    alchMixSlots();
  } else {
    currentPage = 0;
    startUniqueCharacterCycle(-1);
    savePreferences();
    playHappySound();
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 25А ИЗ 25
// =========================================================================

/// =========================================================================
/// =========================================================================
// НАЧАЛО БЛОКА 25Б-1 ИЗ 25: СЕНСОРНАЯ КНОПКА И SETUP() [160x128]
// =========================================================================
int touchIdleLevel = LOW;

void handleTouchButton() {
  if (touchLocked) { tapCount = 0; return; }

  unsigned long now = millis();
  static bool idleLevelKnown = false;
  static unsigned long lastDebounceTime = 0;
  static bool prevStableState = false;
  static bool isSuperLongHandled = false;

  int rawRead = digitalRead(TOUCH_PIN);
  if (!idleLevelKnown) { touchIdleLevel = rawRead; idleLevelKnown = true; }

  bool rawPressed = (rawRead != touchIdleLevel);
  if (rawPressed != lastTouchState) {
    lastDebounceTime = now;
    lastTouchState = rawPressed;
  }
  if ((now - lastDebounceTime) < 45) return;

  bool pinState = rawPressed;

  // Выключение звонящего будильника по касанию сенсорной кнопки корпуса
  if (isAlarmRinging) {
    if (pinState && !prevStableState) {
      stopAlarmRinging(true);
      tapCount = 0;
      longPressHandled = true;
      isSuperLongHandled = true;
      lastActivity = now;
      lastUserInteraction = now;
    }
    prevStableState = pinState;
    return;
  }

  if (pinState && !prevStableState) {
    touchDownTime = now;
    longPressHandled = false;
    isSuperLongHandled = false;
    if (!isRadioPlaying && !isSilentNightTime()) {
      queueSynthTone(1150, 1450, 24, 0);
    }
  }

  // Удержание 4.0 сек -> показать IP-адрес веб-пульта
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

    // Удержание 0.8 сек -> переключение на следующий экран (0..23)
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
        if (isRadioPlaying) {
          currentPage = 2;
        } else {
          currentPage = 0;
          triggerNextUniqueMoodAndChar();
        }
        playHappySound();
      } else {
        currentPage = (currentPage + 1) % TOTAL_PAGES;
        initPageOnEnter(currentPage, now);
        if (currentPage == 1) playKawaiiEmotionVoice(curEmotionIdx);
        else playTapSound();
      }
    } else if (!isSuperLongHandled && holdDuration >= 45UL) {
      tapCount++;
      lastTapReleaseTime = now;
      lastActivity = now;
      lastUserInteraction = now;
    }
  }

  if (tapCount > 0 && !pinState && (now - lastTapReleaseTime > 400UL)) {
    int count = tapCount;
    tapCount = 0;

    // 4 тапа с ЛЮБОГО экрана (и из заставки): переход в Радио (Экран 2) или его остановка
    if (count == 4) {
      isAsleep = false;
      showingWebAddress = false;
      if (currentPage == 2 && isRadioPlaying) {
        stopWebRadio();
      } else {
        currentPage = 2;
        if (!isRadioPlaying) startWebRadio(currentRadioIndex);
      }
      playTapSound();
      prevStableState = pinState;
      return;
    }

    // Выход из спящего режима / музыкального эквалайзера по 1..3 тапам
    if (isAsleep) {
      isAsleep = false;
      shownMoodsInCycle = 0;
      if (isRadioPlaying) {
        currentPage = 2;
        if (count == 1) nextRadioStation();
        else if (count == 2) stopWebRadio();
      } else {
        currentPage = 0;
        triggerNextUniqueMoodAndChar();
      }
      playTapSound();
      prevStableState = pinState;
      return;
    }

    if (count >= 5 && currentPage == 0) {
      triggerSecretAnimation(1);
      playBatmanMelody();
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
  cjBoot();  // [v2] ПЕРВОЕ действие: фиксируем причину ребута
  heap_caps_register_failed_alloc_callback(onOOM);  // [v2] хук нехватки памяти
  cjNote("BOOT");
  Serial.begin(115200);
  randomSeed(esp_random());

  loadPreferences();
  loadTamagotchiCat();
  cjNote("NVS_OK");  // [v2]

  // Выделяем буфер I2S Audio в самом начале, пока память не фрагментирована
  initI2SNoteDriver();
  initI2SMicDriver();
  cjNote("I2S_INIT");  // [v2]

  pinMode(TOUCH_PIN, INPUT);
  delay(20);
  touchIdleLevel = digitalRead(TOUCH_PIN);

  // Включаем подсветку TFT 1.8" ST7735 (пин 13)
  pinMode(TFT_BLK, OUTPUT);
  digitalWrite(TFT_BLK, HIGH);
  ledcSetup(2, 5000, 8);
  ledcAttachPin(TFT_BLK, 2);
  setScreenBrightness(true);

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(3); // разворот на 180
  tft.fillScreen(C_BG);

  u8g2_for_adafruit_gfx.begin(display);
  u8g2_for_adafruit_gfx.setFontMode(1);

  leftEye.x = 80 - EYE_SPACING;
  rightEye.x = 80 + EYE_SPACING;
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
  playHappySound();

  if (smartConnectWiFi(false)) {
    cjNote("WIFI_OK");  // [v2]
    WiFi.hostname("kotbaton");
    configTime(0, 0, "ntp1.vniiftri.ru", "ntp.msk-ix.ru", "ru.pool.ntp.org");
    setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
    tzset();
    MDNS.begin("kotbaton");
    setupWebServerRoutes();
    showWebAppAddressScreen();
    delay(5000);
    display.fillScreen(C_BG);
    drawUltraProEye(leftEye, true);
    drawUltraProEye(rightEye, false);
    pushFrame();

    // Ставим сетевые обновления в очередь, чтобы не замораживать главный экран
    pendingWeatherUpdate = true;
    pendingRatesUpdate = true;
    if (!aiApiKey.isEmpty()) {
      pendingJokeRequest = true;
    } else {
      aiThought = String(FPSTR(offlineThoughtsList[getNextUniqueThoughtIdx()]));
    }
  } else if (isOfflineMode) {
    aiThought = String(FPSTR(offlineThoughtsList[getNextUniqueThoughtIdx()]));
  }

  lastActivity = millis();
  lastUserInteraction = millis();
  lastAutoScreenTime = millis();
  cjNote("READY");  // [v2]
}
// =========================================================================
// КОНЕЦ БЛОКА 25Б-1 ИЗ 25
// =========================================================================


// =========================================================================
// НАЧАЛО БЛОКА 25Б-2 ИЗ 25: ГЛАВНЫЙ ЦИКЛ LOOP() (24 ЭКРАНА + РАДИО + МИК) [160x128]
// =========================================================================
void stopAlarmRinging(bool disableAfter) {
  isAlarmRinging = false;
  clearSoundQueue();
  if (disableAfter) {
    alarmEnabled = false;
    savePreferences();
  }
}

void drawAlarmRingingPage() {
  unsigned long now = millis();
  bool flash = ((now / 350UL) % 2 == 0);
  display.fillScreen(C_BG);
  display.drawRoundRect(3, 3, 154, 122, 8, flash ? C_YELLOW : C_RED);
  display.drawRoundRect(4, 4, 152, 120, 7, flash ? C_YELLOW : C_RED);

  int shake = (int)(sinf(now / 45.0f) * 4.0f);
  display.fillCircle(80 + shake, 32, 12, C_YELLOW);
  display.fillRect(66 + shake, 32, 28, 8, C_YELLOW);
  display.fillCircle(80 + shake, 43, 4, C_ORANGE);

  char tBuf[10];
  snprintf(tBuf, sizeof(tBuf), "%02d:%02d", alarmHour, alarmMinute);
  display.setFont(&FreeSansBold18pt7b);
  display.setTextSize(1);
  display.setTextColor(C_WHITE);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(tBuf, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((160 - w) / 2 - 2, 78);
  display.print(tBuf);
  display.setFont(NULL);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(44, 98);
  u8g2_for_adafruit_gfx.print("ПОРА ВСТАВАТЬ!");

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(22, 115);
  u8g2_for_adafruit_gfx.print("Тап — выключить");
}

void loop() {
  unsigned long now = millis();
  cjTick();  // [v2] статистика кучи/аптайма для журнала
  static unsigned long lastWifiRetry = 0;
  if (!inConfigMode && isOfflineMode && !wifiSsid.isEmpty() && (now - lastWifiRetry > 600000UL)) {
    lastWifiRetry = now;
    if (smartConnectWiFi(true)) {
      isOfflineMode = false;
      WiFi.hostname("kotbaton");
      configTime(0, 0, "ntp1.vniiftri.ru", "ntp.msk-ix.ru", "ru.pool.ntp.org");
      setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
      tzset();
      MDNS.begin("kotbaton");
      setupWebServerRoutes();
      pendingWeatherUpdate = true;
      pendingRatesUpdate = true;
      if (!aiApiKey.isEmpty()) pendingJokeRequest = true;
    }
  }

  if (inConfigMode || (!isOfflineMode && WiFi.status() == WL_CONNECTED)) {
    server.handleClient();
  }
  if (inConfigMode) {
    static int lastSecShown = -1;
    static int lastClientCount = -1;
    unsigned long elapsed = millis() - configPortalStartTime;
    int clients = WiFi.softAPgetStationNum();
    int secLeft = (elapsed < CONFIG_PORTAL_TIMEOUT_MS) ? ((CONFIG_PORTAL_TIMEOUT_MS - elapsed) / 1000) : 0;

    if (secLeft != lastSecShown || clients != lastClientCount) {
      lastSecShown = secLeft;
      lastClientCount = clients;
      drawConfigPortalScreen(secLeft);
    }

    if ((clients == 0 && elapsed >= CONFIG_PORTAL_TIMEOUT_MS) || (digitalRead(TOUCH_PIN) != touchIdleLevel)) {
      inConfigMode = false;
      isOfflineMode = true;
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_OFF);
      aiThought = String(FPSTR(offlineThoughtsList[getNextUniqueThoughtIdx()]));
      lastActivity = millis();
      lastUserInteraction = millis();
    }
    delay(5);
    return;
  }

  handleTouchButton();
  updateI2SMic();
  updateTamagotchiCat();

  if (showingWebAddress) {
    if (millis() - webAddressShownTime > 4000UL) {
      showingWebAddress = false;
    } else {
      delay(15);
      return;
    }
  }

  static int lastNightState = -1;
  static unsigned long lastTimeCheck = 0;
  if (now - lastTimeCheck > 5000UL) {
    lastTimeCheck = now;
    int currentNightState = isSilentNightTime() ? 1 : 0;
    if (currentNightState != lastNightState) {
      lastNightState = currentNightState;
      setScreenBrightness(currentNightState == 0);
      if (currentNightState == 1) clearSoundQueue();
    }

    time_t nowSec = time(nullptr);
    if (nowSec >= 1600000000) {
      struct tm t;
      localtime_r(&nowSec, &t);
      if (t.tm_min == 0 && t.tm_sec < 10 && lastChimeHour != t.tm_hour) {
        lastChimeHour = t.tm_hour;
        playHourlyMelody();
      }
      if (alarmEnabled && !isAlarmRinging && t.tm_hour == alarmHour && t.tm_min == alarmMinute && lastTriggeredAlarmDay != t.tm_yday) {
        lastTriggeredAlarmDay = t.tm_yday;
        isAlarmRinging = true;
        logMsg("Будильник: звонит");  // [v6]
        cjNote("ALARM_ON");  // [v2]
        alarmRingStartMs = now;
        isAsleep = false;
        setScreenBrightness(true);
        if (isRadioPlaying) stopWebRadio();
        clearSoundQueue();
      }
    }
  }

  if (!isRadioPlaying && !pendingRadioStart && !isSynthPlaying) {
    if (pendingWeatherUpdate) {
      isNetBusy = true;
      clearSoundQueue();
      getWeatherAndForecast();
      isNetBusy = false;
      pendingWeatherUpdate = false;
      lastWeatherUpdate = millis();
    } else if (pendingRatesUpdate) {
      isNetBusy = true;
      clearSoundQueue();
      if (currentPage == 12) {
        display.fillScreen(C_BG);
        drawCurrencyPage();
        pushFrame();
      }
      fetchCurrencyRates();
      isNetBusy = false;
      pendingRatesUpdate = false;
      lastRatesUpdate = millis();
    } else if (pendingJokeRequest) {
      fetchAiThought();
      pendingJokeRequest = false;
    }
  }

  now = millis();
  unsigned long idleElapsed = (now >= lastUserInteraction) ? (now - lastUserInteraction) : 0;

  if (!isAsleep && currentPage != 0 && currentPage != 1 && currentPage != 2 && currentPage != 5 && idleElapsed > 35000UL) {
    if (isRadioPlaying) {
      currentPage = 2;
    } else {
      triggerNextUniqueMoodAndChar();
      currentPage = 0;
      clockSubMode = 0;
      weatherSubPage = 0;
      calMonthOffset = 0;
      sunSubPage = 0;
      bioSubPage = 0;
    }
  }

  bool readyForSaver = false;
  if (currentPage == 1 || currentPage == 5) {
    readyForSaver = false;
  } else if (isRadioPlaying) {
    readyForSaver = (currentPage == 2 && idleElapsed > 60000UL);
  } else if (currentPage == 0) {
    readyForSaver = (shownMoodsInCycle >= 100 && idleElapsed > 8000UL);
  } else {
    readyForSaver = (idleElapsed > 90000UL);
  }

  if (!isAsleep && readyForSaver) {
    shownMoodsInCycle = 0;
    isAsleep = true;
    saverRoundFinished = false;
    int totalScenes = micDetected ? (TOTAL_GAME_SAVERS + 1) : TOTAL_GAME_SAVERS;
    activeSaverId = getNextUniqueSaver(totalScenes);
  }

  static unsigned long lastFrameTime = 0;
  unsigned long minFrameInterval = isRadioPlaying ? 70UL : 20UL;
  if (now - lastFrameTime < minFrameInterval) {
    delay(5);
    return;
  }
  lastFrameTime = now;

  if (isAlarmRinging) {
    static unsigned long lastAlarmBeepMs = 0;
    if (now - alarmRingStartMs >= 60000UL) {
      stopAlarmRinging(true);
    } else {
      if (now - lastAlarmBeepMs >= 2200UL) {
        lastAlarmBeepMs = now;
        queueSynthTone(1046, 1046, 130, 2);
        queueSynthTone(0, 0, 45, 0);
        queueSynthTone(784, 784, 210, 2);
      }
      drawAlarmRingingPage();
      pushFrame();
      return;
    }
  }

  if (isAsleep) {
    drawColorScreensaverPage();
    pushFrame();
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
    case 1:  drawKawaiiMorphPage(); break;
    case 2:  drawRadioPage(); break;
    case 3:  drawClockPage(); break;
    case 4:  drawWeatherPage(); break;
    case 5:  drawPostcardBiome(); break;
    case 6:  drawTamagotchiCatPage(); break;
    case 7:  drawAiThoughtPage(); break;
    case 8:  drawOraclePage(); break;
    case 9:  drawBiorhythmsPage(); break;
    case 10: drawCalendarPage(); break;
    case 11: drawTodayInfoPage(); break;
    case 12: drawCurrencyPage(); break;
    case 13: drawMoonPhasePage(); break;
    case 14: drawSunInfoPage(); break;
    case 15: drawRpsPage(); break;
    case 16: drawDiceD6Page(); break;
    case 17: drawCoinPage(); break;
    case 18: drawPolyDicePage(); break;
    case 19: drawMagicSquarePage(); break;
    case 20: drawTelepathPage(); break;
    case 21: drawAlchemyPage(); break;
    case 22: drawGeoAnimalPage(); break;
    case 23: drawSystemMonitorPage(); break;
    default: currentPage = 0; break;
  }
  pushFrame();
}
// =========================================================================
// КОНЕЦ БЛОКА 25Б-2 ИЗ 25 — ПРОШИВКА КОТ-БАТОН V7.6 PRO ПОЛНОСТЬЮ ЗАВЕРШЕНА!
// =========================================================================
