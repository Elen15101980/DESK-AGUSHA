/*
 * =========================================================================
 *  УМНЫЙ НАСТОЛЬНЫЙ ПИТОМЕЦ «КОТ-БАТОН» — ВЕРСИЯ V8.0 ROUND PRO
 * =========================================================================
 *  ПЛАТФОРМА: ESP32-C3 SuperMini (одноядерный RISC-V, 4 МБ Flash)
 *
 *  1. КРУГЛЫЙ ДИСПЛЕЙ TFT 1.28" GC9A01 (240x240 пикселей):
 *     VCC = 3V3    | GND = GND
 *     SCL = GPIO 4 | SDA = GPIO 6 | RES = GPIO 10
 *     DC  = GPIO 3 | CS  = GPIO 1 | BLK (подсветка) = GPIO 5
 *
 *  2. ЦИФРОВОЙ I2S-УСИЛИТЕЛЬ MAX98357A (Порт I2S_NUM_0, питание VIN = 5V):
 *     DIN = GPIO 20 | BCLK = GPIO 21 | LRC = GPIO 0
 *     VIN = 5V      | GND  = GND
 *
 *  3. СЕНСОРНАЯ КНОПКА TTP223:
 *     SIG (I/O) = GPIO 7 | VCC = 3V3 | GND = GND
 *
 *  ОСНОВНЫЕ ЭКРАНЫ И ВОЗМОЖНОСТИ:
 *   • Экран 0: Детализированная «живая» мордочка с плавным, медленным
 *              морфингом 30 эмоций по S-кривой, живым морганием, двойными
 *              бликами в глазах и голосовыми интонациями (синтезатор I2S
 *              с синхронизацией артикуляции рта).
 *   • Экран 1: Инфо-хаб (4 крупных подэкрана по 1 тапу):
 *              1.1 Погода сейчас (температура, иконка, влажность, ветер)
 *              1.2 Прогноз на 3 дня
 *              1.3 Фаза Луны (графический диск, процент света, лунный день)
 *              1.4 Длина дня и Солнце (дуга, рассвет, закат, разница дня)
 *   • Экран 2: Умные циферблаты-скринсейверы (8 уникальных стилей в духе
 *              умных часов с рандомной сменой без повторов).
 *   • Экран 3: Интернет-радио (20 проверенных волн; при включении эфира
 *              кадровый буфер 115 КБ освобождается для чистой работы MP3/AAC).
 *   • Авто-ночной режим: с 21:30 до 07:00 автоматическое приглушение яркости
 *              экрана, отключение голосовых эмоций и спокойные сонные глаза.
 *   • Веб-пульт (http://kotbaton.local): 3 вкладки управления, выбор волн
 *              радио, кнопка отключения звуков эмоций, город и настройка Wi-Fi.
 *
 *  УПРАВЛЕНИЕ СЕНСОРНОЙ КНОПКОЙ TTP223:
 *   • 1 тап           — действие на экране (погладить, подэкран, смена
 *                       циферблата, следующая радиостанция)
 *   • 2 тапа          — яркость экрана / пауза радио / обновить погоду
 *   • 3 тапа          — громкость радио / возврат к живой мордочке
 *   • 4 тапа          — с любого экрана: быстрый запуск или остановка Радио
 *   • Удерж. 0.8 сек  — следующий главный экран (0..3)
 *   • Удерж. 4.0 сек  — показать IP-адрес и kotbaton.local
 * =========================================================================
 */

// =========================================================================
// НАЧАЛО БЛОКА 1 ИЗ 14: БИБЛИОТЕКИ, РАСПИНОВКА, ПАЛИТРА И ПРОТОТИПЫ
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
#include <Adafruit_GC9A01A.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "Audio.h"
#include "driver/i2s.h"
#include "time.h"
#include <math.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>

#define SCREEN_WIDTH  240
#define SCREEN_HEIGHT 240
#define TOTAL_PAGES   4

// Распиновка дисплея GC9A01 1.28" (ESP32-C3 SuperMini)
#define TFT_SCLK   4
#define TFT_MOSI   6
#define TFT_DC     3
#define TFT_RST    10
#define TFT_CS     1
#define TFT_BLK    5

// Распиновка цифрового I2S-усилителя MAX98357A
#define I2S_DIN    20
#define I2S_BCLK   21
#define I2S_LRC    0
#define I2S_PORT   I2S_NUM_0

// Распиновка сенсорной кнопки TTP223
#define TOUCH_PIN  7

// Палитра цветов RGB565
#define C_BG        0x0000
#define C_WHITE     0xFFFF
#define C_CYAN      0x07FF
#define C_BLUE      0x051F
#define C_NAVY      0x0844
#define C_YELLOW    0xFFE0
#define C_GOLD      0xFEA0
#define C_ORANGE    0xFD20
#define C_GREEN     0x07E0
#define C_PINK      0xF81F
#define C_ROSE      0xF8B2
#define C_RED       0xF800
#define C_PURPLE    0x781F
#define C_DARK_CARD 0x10A2
#define C_GRAY      0x4228
#define C_LIGHT     0x9CD3

Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16* canvasPtr = nullptr; // Динамический буфер 115 КБ (освобождается в режиме Радио!)
U8G2_FOR_ADAFRUIT_GFX u8g2;
WebServer server(80);
Audio* audioPtr = nullptr;
Preferences prefs;

// Глобальные состояния системы
int currentPage = 0;         // 0=Мордочка, 1=Инфо-хаб, 2=Циферблаты, 3=Радио
int infoSubPage = 0;         // 0=Погода, 1=Прогноз 3 дня, 2=Луна, 3=Длина дня
bool isAsleep = false;       // Авто-переход в скринсейвер циферблатов
bool touchLocked = false;
bool highBrightness = true;
bool isOfflineMode = false;
bool emotionSoundMuted = false; // Кнопка отключения звуков эмоций в веб-пульте

// Настройки города и времени
String tzString = "YEKT-5";
String cityName = "Магнитогорск";
String wifiSsid = "";
String wifiPass = "";
float cityLat = 53.4071f;
float cityLon = 58.9791f;
String cachedCoordsCity = "";

// Состояние Интернет-Радио (20 проверенных станций)
volatile bool isRadioPlaying = false;
int currentRadioIndex = 0;
int radioVolume = 16;
String radioStreamTitle = "";

#define TOTAL_RADIO_STATIONS 20
const char* const radioStationNames[TOTAL_RADIO_STATIONS] PROGMEM = {
  "Европа Плюс", "Русское Радио", "Наше Радио", "Ретро FM",
  "Радио Шансон", "Радио Рекорд", "DFM Dance", "Радио Jazz",
  "Детское FM", "Радио Маяк", "Вести FM", "Радио Ваня",
  "Хит FM", "Радио 7", "Монте-Карло", "MAXIMUM",
  "Новое Радио", "Европа Топ 40", "Радио России", "Культура FM"
};

// Прототипы функций
bool ensureCanvasAllocated();
void releaseCanvasBuffer();
void pushFrame();
void setScreenBrightness(bool isHigh);
bool isSilentNightTime();
void loadPreferences();
void savePreferences();

void initVoiceSynthI2S();
void deinitVoiceSynthI2S();
void playEmotionVoice(int emotionGroup);

void setNextEmotion(int idx, bool withVoice, unsigned long durationMs = 2000UL);
void renderFaceFrame();

void drawInfoHubPage();
void getWeatherAndForecast();
void drawWatchfacesPage(bool forceNextStyle);

void startWebRadio(int idx);
void stopWebRadio();
void nextRadioStation();
void prevRadioStation();
void setRadioVolume(int vol);
void drawRadioDirectScreen();
String getSafeStreamTitle();

bool smartConnectWiFi(bool silentBackground);
void showWebAppAddressScreen();
void setupWebServerRoutes();
void handleSingleTapAction();
void handleDoubleTapAction();
void handleTripleTapAction();
// =========================================================================
// КОНЕЦ БЛОКА 1 ИЗ 14
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 2 ИЗ 14: ПАМЯТЬ БУФЕРА ЭКРАНА, NVS, НОЧНОЙ РЕЖИМ И ИКОНКИ
// =========================================================================

// Выделение кадрового буфера 240x240 (115 КБ) для плавной анимации без мерцания
bool ensureCanvasAllocated() {
  if (canvasPtr != nullptr && canvasPtr->getBuffer() != nullptr) return true;
  if (canvasPtr != nullptr) {
    delete canvasPtr;
    canvasPtr = nullptr;
  }
  canvasPtr = new GFXcanvas16(SCREEN_WIDTH, SCREEN_HEIGHT);
  if (canvasPtr == nullptr || canvasPtr->getBuffer() == nullptr) {
    if (canvasPtr != nullptr) {
      delete canvasPtr;
      canvasPtr = nullptr;
    }
    return false;
  }
  u8g2.begin(*canvasPtr);
  u8g2.setFontMode(1);
  return true;
}

// Освобождение 115 КБ оперативной памяти перед запуском Интернет-Радио
void releaseCanvasBuffer() {
  if (canvasPtr != nullptr) {
    delete canvasPtr;
    canvasPtr = nullptr;
  }
  u8g2.begin(tft);
  u8g2.setFontMode(1);
}

// Отправка готового кадра из RAM на круглый дисплей GC9A01
void pushFrame() {
  if (canvasPtr != nullptr && canvasPtr->getBuffer() != nullptr) {
    tft.drawRGBBitmap(0, 0, canvasPtr->getBuffer(), SCREEN_WIDTH, SCREEN_HEIGHT);
  }
}

// Плавное управление подсветкой экрана (BLK)
void setScreenBrightness(bool isHigh) {
  highBrightness = isHigh;
  ledcWrite(2, highBrightness ? 245 : 26);
}

// Проверка автоматического ночного режима: строго с 21:30 до 07:00
bool isSilentNightTime() {
  struct tm t;
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
  setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
  tzset();
  localtime_r(&now, &t);

  int currentMinutes = t.tm_hour * 60 + t.tm_min;
  const int silentStart = 21 * 60 + 30; // 21:30
  const int silentEnd   = 7 * 60 + 0;   // 07:00
  return (currentMinutes >= silentStart || currentMinutes < silentEnd);
}

void loadPreferences() {
  prefs.begin("kotv8", true);
  emotionSoundMuted = prefs.getBool("emMuted", false);
  radioVolume       = prefs.getInt("radVol", 16);
  currentRadioIndex = prefs.getInt("radIdx", 0);
  wifiSsid          = prefs.getString("wifi_ssid", "");
  wifiPass          = prefs.getString("wifi_pass", "");
  cityName          = prefs.getString("city", "Магнитогорск");
  tzString          = prefs.getString("tz", "YEKT-5");
  cityLat           = prefs.getFloat("lat", 53.4071f);
  cityLon           = prefs.getFloat("lon", 58.9791f);
  cachedCoordsCity  = prefs.getString("latCity", "Магнитогорск");
  prefs.end();

  radioVolume = constrain(radioVolume, 0, 21);
  currentRadioIndex = constrain(currentRadioIndex, 0, TOTAL_RADIO_STATIONS - 1);
}

void savePreferences() {
  prefs.begin("kotv8", false);
  prefs.putBool("emMuted", emotionSoundMuted);
  prefs.putInt("radVol", radioVolume);
  prefs.putInt("radIdx", currentRadioIndex);
  prefs.end();
}

// Крупные иконки погоды 32x32 (PROGMEM)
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

// Мини-иконки погоды 16x16 для прогноза на 3 дня
const unsigned char mini_sun[] PROGMEM   = { 0x00,0x00,0x01,0x80,0x00,0x00,0x10,0x08,0x04,0x20,0x03,0xc0,0x27,0xe4,0x07,0xe0,0x07,0xe0,0x27,0xe4,0x03,0xc0,0x04,0x20,0x10,0x08,0x00,0x00,0x01,0x80,0x00,0x00 };
const unsigned char mini_cloud[] PROGMEM = { 0x00,0x00,0x00,0x00,0x01,0xc0,0x07,0xe0,0x0f,0xf0,0x1f,0xf8,0x1f,0xf8,0x3f,0xfc,0x3f,0xfc,0x7f,0xfe,0x3f,0xfe,0x1f,0xfc,0x0f,0xf0,0x00,0x00,0x00,0x00,0x00,0x00 };
const unsigned char mini_rain[] PROGMEM  = { 0x00,0x00,0x00,0x00,0x01,0xc0,0x07,0xe0,0x0f,0xf0,0x1f,0xf8,0x1f,0xf8,0x3f,0xfc,0x3f,0xfc,0x7f,0xfe,0x3f,0xfe,0x1f,0xfc,0x00,0x00,0x44,0x44,0x22,0x22,0x11,0x11 };

const unsigned char* getBigIcon(const String& w) {
  if (w == "Clear") return bmp_clear;
  if (w == "Rain")  return bmp_rain;
  return bmp_clouds;
}

const unsigned char* getMiniIcon(const String& w) {
  if (w == "Clear") return mini_sun;
  if (w == "Rain")  return mini_rain;
  return mini_cloud;
}
// =========================================================================
// КОНЕЦ БЛОКА 2 ИЗ 14
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 3 ИЗ 14: СИНТЕЗАТОР ГОЛОСОВЫХ ЭМОЦИЙ I2S (MAX98357A)
// =========================================================================
bool voiceI2sInstalled = false;
float mouthOpenTalk = 0.0f; // 0.0 .. 1.0 (степень открытия ротика в такт звуку)

void initVoiceSynthI2S() {
  if (voiceI2sInstalled || isRadioPlaying) return;

  i2s_config_t i2s_cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 4,
    .dma_buf_len = 256,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 0
  };
  i2s_pin_config_t pin_cfg = {
    .bck_io_num = I2S_BCLK,
    .ws_io_num = I2S_LRC,
    .data_out_num = I2S_DIN,
    .data_in_num = I2S_PIN_NO_CHANGE
  };

  if (i2s_driver_install(I2S_PORT, &i2s_cfg, 0, NULL) == ESP_OK) {
    i2s_set_pin(I2S_PORT, &pin_cfg);
    i2s_zero_dma_buffer(I2S_PORT);
    voiceI2sInstalled = true;
  }
}

void deinitVoiceSynthI2S() {
  if (!voiceI2sInstalled) return;
  i2s_stop(I2S_PORT);
  i2s_driver_uninstall(I2S_PORT);
  voiceI2sInstalled = false;
  mouthOpenTalk = 0.0f;
}

// Генерация плавного голосового глайда с вибрато и синхронизацией рта
void synthVoiceGlide(float fStart, float fEnd, int durationMs, float vol = 0.24f, float vibratoHz = 0.0f) {
  if (emotionSoundMuted || isSilentNightTime() || isRadioPlaying) return;
  initVoiceSynthI2S();
  if (!voiceI2sInstalled) return;

  const int sampleRate = 16000;
  int totalSamples = (sampleRate * durationMs) / 1000;
  int16_t buf[128];
  float phase = 0.0f;

  for (int i = 0; i < totalSamples; i += 128) {
    int chunk = min(128, totalSamples - i);
    float env = 0.0f;
    for (int j = 0; j < chunk; j++) {
      float t = (float)(i + j) / (float)totalSamples;
      env = sinf(t * PI); // Мягкое нарастание и затухание без щелчков
      float freq = fStart + (fEnd - fStart) * t;
      if (vibratoHz > 0.1f) {
        freq += sinf(2.0f * PI * vibratoHz * ((float)(i + j) / sampleRate)) * 22.0f;
      }
      phase += (2.0f * PI * freq) / sampleRate;
      if (phase > 2.0f * PI) phase -= 2.0f * PI;

      float wave = sinf(phase) * 0.78f + sinf(phase * 2.0f) * 0.22f;
      buf[j] = (int16_t)(wave * env * vol * 32767.0f);
    }
    size_t written = 0;
    i2s_write(I2S_PORT, buf, chunk * sizeof(int16_t), &written, portMAX_DELAY);
    mouthOpenTalk = env;
  }
  mouthOpenTalk = 0.0f;
  i2s_zero_dma_buffer(I2S_PORT);
}

// Довольное рокочущее мурлыканье кота
void synthCatPurr(int durationMs = 680) {
  if (emotionSoundMuted || isSilentNightTime() || isRadioPlaying) return;
  initVoiceSynthI2S();
  if (!voiceI2sInstalled) return;

  const int sampleRate = 16000;
  int totalSamples = (sampleRate * durationMs) / 1000;
  int16_t buf[128];
  float phase = 0.0f;

  for (int i = 0; i < totalSamples; i += 128) {
    int chunk = min(128, totalSamples - i);
    float modEnv = 0.0f;
    for (int j = 0; j < chunk; j++) {
      float sec = (float)(i + j) / sampleRate;
      float t = (float)(i + j) / (float)totalSamples;
      float env = sinf(t * PI);
      float pulse = 0.5f + 0.5f * sinf(2.0f * PI * 24.0f * sec); // Рокот 24 Гц
      float freq = 72.0f + 16.0f * sinf(2.0f * PI * 2.5f * sec);
      phase += (2.0f * PI * freq) / sampleRate;
      if (phase > 2.0f * PI) phase -= 2.0f * PI;

      float wave = sinf(phase) * 0.7f + sinf(phase * 2.0f) * 0.3f;
      modEnv = env * pulse;
      buf[j] = (int16_t)(wave * modEnv * 0.28f * 32767.0f);
    }
    size_t written = 0;
    i2s_write(I2S_PORT, buf, chunk * sizeof(int16_t), &written, portMAX_DELAY);
    mouthOpenTalk = modEnv * 0.45f;
  }
  mouthOpenTalk = 0.0f;
  i2s_zero_dma_buffer(I2S_PORT);
}

// Воспроизведение голосовой эмоции по группе настроения:
// 0=Спокойствие, 1=Радость/Мур, 2=Восторг, 3=Любопытство, 4=Удивление, 5=Грусть, 6=Ворчание, 7=Зевок
void playEmotionVoice(int emotionGroup) {
  if (emotionSoundMuted || isSilentNightTime() || isRadioPlaying) return;

  switch (emotionGroup) {
    case 1: // Ласковое "Мур-бип!" и мурчание
      synthVoiceGlide(390, 690, 160, 0.22f);
      delay(35);
      synthVoiceGlide(540, 880, 190, 0.24f);
      delay(40);
      synthCatPurr(520);
      break;
    case 2: // Восторженная трель / смешок
      synthVoiceGlide(560, 860, 110, 0.23f);
      delay(20);
      synthVoiceGlide(680, 1040, 120, 0.24f);
      delay(20);
      synthVoiceGlide(780, 1180, 150, 0.24f, 12.0f);
      break;
    case 3: // Вопросительное "Хм-м?"
      synthVoiceGlide(410, 750, 260, 0.21f, 6.0f);
      break;
    case 4: // Удивлённое "Ой!"
      synthVoiceGlide(480, 1080, 110, 0.24f);
      synthVoiceGlide(1080, 620, 130, 0.20f);
      break;
    case 5: // Тихий грустный вздох
      synthVoiceGlide(450, 230, 380, 0.19f);
      break;
    case 6: // Недовольное ворчание
      synthVoiceGlide(165, 115, 290, 0.25f, 18.0f);
      break;
    case 7: // Сонный тягучий зевок
      synthVoiceGlide(560, 220, 640, 0.20f);
      break;
    default: // Мягкий спокойный отклик
      synthVoiceGlide(380, 520, 180, 0.19f);
      break;
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 3 ИЗ 14
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 4 ИЗ 14: ПАРАМЕТРЫ ЖИВОЙ МОРДОЧКИ И 30 ПЛАВНЫХ ЭМОЦИЙ
// =========================================================================
struct FaceParams {
  float eyeW;        // Ширина глаза (26..50)
  float eyeH;        // Высота глаза (22..60)
  float eyeR;        // Скругление углов глаза (8..26)
  float pupilR;      // Радиус чёрного зрачка (0..18)
  float topLid;      // Опускание верхнего века (0.0 .. 1.0)
  float botLid;      // Подъём нижнего века / прищур улыбки (0.0 .. 0.85)
  float browAngle;   // Наклон бровей (-24 = злость, +24 = грусть)
  float browOffset;  // Смещение бровей по высоте (-8 .. +8)
  float mouthCurve;  // Изгиб рта (-1.0 грусть .. +1.0 широкая улыбка)
  float mouthWidth;  // Ширина ротика (18..48)
  float mouthOpen;   // Базовое приоткрытие рта (0.0 .. 1.0, напр. при зевке)
  float blush;       // Яркость розового румянца на щёчках (0.0 .. 1.0)
  float asym;        // Микро-асимметрия левого и правого глаза (-0.18 .. +0.18)
  uint8_t r, g, b;   // Основной цвет радужки и свечения (RGB)
  uint8_t voiceGrp;  // Группа голосовой эмоции (0..7)
};

// 30 ПЛАВНЫХ ЭМОЦИЙ ДЛЯ КРУГЛОГО ЭКРАНА 240x240 (ВПИСАНЫ В РАДИУС 108 PX)
const int TOTAL_EMOTIONS = 30;
const FaceParams emotions[TOTAL_EMOTIONS] = {
  // --- 0..5: СПОКОЙСТВИЕ, НАБЛЮДЕНИЕ И СОН ---
  { 40, 48, 18, 13, 0.02f, 0.04f,   0,  0,  0.30f, 26, 0.00f, 0.00f,  0.00f,   0, 235, 255, 0 }, // 0: Спокойный базовый
  { 42, 52, 20, 15, 0.00f, 0.08f,   4, -2,  0.45f, 30, 0.00f, 0.15f,  0.04f,   0, 245, 235, 0 }, // 1: Мягкий интерес
  { 38, 44, 16, 11, 0.14f, 0.02f,  -4,  2,  0.12f, 22, 0.00f, 0.00f,  0.06f,  40, 210, 255, 3 }, // 2: Внимательный взгляд
  { 40, 46, 18, 12, 0.08f, 0.06f,   6, -3,  0.20f, 22, 0.00f, 0.00f, -0.05f,  90, 200, 255, 0 }, // 3: Задумчивость
  { 42, 42, 16, 12, 0.38f, 0.12f,   6,  3,  0.10f, 22, 0.00f, 0.00f,  0.00f,  60, 165, 240, 7 }, // 4: Лёгкая дремота
  { 44, 38, 15,  9, 0.72f, 0.16f,   8,  5,  0.05f, 18, 0.00f, 0.00f,  0.02f,  40, 125, 215, 7 }, // 5: Сонный покой (и ночь)

  // --- 6..11: РАДОСТЬ, НЕЖНОСТЬ И УМИЛЕНИЕ ---
  { 42, 48, 20, 14, 0.00f, 0.28f,   4, -3,  0.78f, 36, 0.05f, 0.45f,  0.00f,   0, 255, 185, 1 }, // 6: Тёплая улыбка
  { 44, 40, 18, 13, 0.10f, 0.48f,   5, -2,  0.90f, 40, 0.15f, 0.65f,  0.03f,  50, 255, 145, 1 }, // 7: Игривый прищур
  { 48, 54, 22, 17, 0.00f, 0.18f,   7, -5,  0.95f, 42, 0.35f, 0.75f,  0.00f, 255, 215,  40, 2 }, // 8: Восторг
  { 44, 34, 16,  0, 0.16f, 0.68f,   6, -3,  1.00f, 38, 0.20f, 0.85f,  0.00f, 255, 195,  60, 1 }, // 9: Умиление (глаза-дуги)
  { 42, 50, 21, 16, 0.04f, 0.22f,   8, -2,  0.68f, 32, 0.00f, 0.90f,  0.02f, 255, 125, 195, 1 }, // 10: Нежность
  { 46, 52, 22, 18, 0.00f, 0.20f,   8, -4,  0.85f, 36, 0.10f, 1.00f,  0.00f, 255,  85, 165, 2 }, // 11: Влюблённость

  // --- 12..17: ЛЮБОПЫТСТВО И УДИВЛЕНИЕ ---
  { 44, 52, 21, 14, 0.00f, 0.00f,   9, -4,  0.08f, 20, 0.10f, 0.00f,  0.14f,   0, 245, 255, 3 }, // 12: Любопытство
  { 48, 56, 23, 10, 0.00f, 0.00f,  11, -6, -0.05f, 18, 0.45f, 0.15f,  0.00f, 120, 255, 255, 4 }, // 13: Искреннее удивление
  { 50, 58, 24,  8, 0.00f, 0.00f,  14, -8, -0.25f, 20, 0.65f, 0.00f,  0.03f, 255, 255, 255, 4 }, // 14: Изумление
  { 42, 50, 20, 15, 0.06f, 0.10f,  -5, -2,  0.22f, 22, 0.00f, 0.00f, -0.12f,   0, 255, 215, 3 }, // 15: Изучение
  { 46, 54, 22, 15, 0.00f, 0.14f,   9, -5,  0.75f, 34, 0.25f, 0.35f,  0.05f, 255, 225,  75, 2 }, // 16: Озарение!
  { 40, 46, 18, 11, 0.10f, 0.06f,  12, -3, -0.18f, 22, 0.15f, 0.25f, -0.15f, 140, 200, 255, 3 }, // 17: Растерянность

  // --- 18..22: ПЕЧАЛЬ, ОБИДА И ЗЕВОТА ---
  { 38, 44, 17, 13, 0.20f, 0.06f,  15,  2, -0.45f, 26, 0.00f, 0.00f,  0.00f,  60, 150, 255, 5 }, // 18: Лёгкая грусть
  { 36, 40, 16, 12, 0.26f, 0.12f,  18,  4, -0.65f, 28, 0.00f, 0.15f,  0.04f,  70, 120, 255, 5 }, // 19: Обида
  { 40, 46, 18, 14, 0.22f, 0.08f,  16,  3, -0.55f, 24, 0.00f, 0.00f, -0.03f,  90, 130, 240, 5 }, // 20: Тоска
  { 42, 36, 15, 10, 0.56f, 0.18f,  10,  4,  0.00f, 22, 0.85f, 0.10f,  0.02f,  80, 165, 215, 7 }, // 21: Сладкий зевок
  { 46, 52, 22, 18, 0.14f, 0.12f,  20,  2, -0.48f, 22, 0.05f, 0.35f,  0.00f, 110, 190, 255, 5 }, // 22: Жалобный взгляд

  // --- 23..27: ПОДОЗРИТЕЛЬНОСТЬ И ХИТРОСТЬ ---
  { 42, 30, 11, 10, 0.38f, 0.26f, -12,  3, -0.12f, 26, 0.00f, 0.00f,  0.08f, 255, 190,   0, 6 }, // 23: Подозрительность
  { 40, 42, 16, 11, 0.16f, 0.10f,  -9,  0,  0.12f, 24, 0.00f, 0.00f,  0.18f, 255, 170,  30, 3 }, // 24: Скепсис
  { 40, 38, 14, 10, 0.28f, 0.16f, -15,  4, -0.45f, 28, 0.00f, 0.00f,  0.00f, 255, 110,  30, 6 }, // 25: Досада
  { 42, 36, 13,  9, 0.34f, 0.22f, -20,  5, -0.60f, 30, 0.00f, 0.00f,  0.03f, 255,  60,  40, 6 }, // 26: Сердитость
  { 42, 42, 16, 13, 0.15f, 0.24f, -11,  1,  0.65f, 32, 0.00f, 0.25f, -0.16f, 255, 140,   0, 1 }, // 27: Хитрая ухмылка

  // --- 28..29: СМУЩЕНИЕ И МЕЧТАТЕЛЬНОСТЬ ---
  { 42, 46, 20, 15, 0.12f, 0.20f,   8, -2,  0.48f, 24, 0.00f, 0.85f,  0.05f, 255, 145, 215, 1 }, // 28: Смущение
  { 44, 50, 21, 16, 0.08f, 0.14f,   7, -4,  0.58f, 28, 0.00f, 0.45f, -0.04f, 180, 130, 255, 0 }  // 29: Мечтательность
};

FaceParams curFace, startFace, targetFace;
int currentEmotionIdx = 0;
float morphProgress = 1.0f;
unsigned long morphStartTime = 0;
unsigned long morphDurationMs = 2000UL; // Плавный медленный переход (1.8..2.4 сек)
unsigned long nextEmotionTime = 0;

// Живой взгляд, моргание и мешок случайных эмоций без повторов
float lookX = 0.0f, lookY = 0.0f, targetLookX = 0.0f, targetLookY = 0.0f;
unsigned long nextLookTime = 0;
float blinkVal = 0.0f;
bool isBlinking = false, blinkClosing = true;
unsigned long nextBlinkTime = 0;

int emotionBag[TOTAL_EMOTIONS];
int emotionBagPos = 99;
int lastEmotionShown = -1;

int getNextUniqueEmotionIdx(bool nightOnly) {
  if (nightOnly) {
    const int nightPool[4] = { 0, 3, 4, 5 }; // Ночью только спокойные и сонные состояния
    int pick = nightPool[random(0, 4)];
    if (pick == lastEmotionShown) pick = nightPool[(random(1, 4)) % 4];
    lastEmotionShown = pick;
    return pick;
  }
  if (emotionBagPos >= TOTAL_EMOTIONS) {
    for (int i = 0; i < TOTAL_EMOTIONS; i++) emotionBag[i] = i;
    for (int i = TOTAL_EMOTIONS - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = emotionBag[i]; emotionBag[i] = emotionBag[j]; emotionBag[j] = tmp;
    }
    if (emotionBag[0] == lastEmotionShown) {
      int tmp = emotionBag[0]; emotionBag[0] = emotionBag[TOTAL_EMOTIONS - 1]; emotionBag[TOTAL_EMOTIONS - 1] = tmp;
    }
    emotionBagPos = 0;
  }
  lastEmotionShown = emotionBag[emotionBagPos++];
  return lastEmotionShown;
}
// =========================================================================
// КОНЕЦ БЛОКА 4 ИЗ 14
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 5 ИЗ 14: РЕНДЕРИНГ ДЕТАЛИЗИРОВАННОЙ ЖИВОЙ МОРДОЧКИ (240x240)
// =========================================================================
uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

float smoothstep(float t) {
  t = constrain(t, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

float lerpF(float a, float b, float t) {
  return a + (b - a) * t;
}

void setNextEmotion(int idx, bool withVoice, unsigned long durationMs) {
  startFace = curFace;
  currentEmotionIdx = constrain(idx, 0, TOTAL_EMOTIONS - 1);
  targetFace = emotions[currentEmotionIdx];
  morphStartTime = millis();
  morphDurationMs = max(600UL, durationMs);
  morphProgress = 0.0f;
  nextEmotionTime = millis() + random(18000, 34000); // Спокойное удержание эмоции 18..34 сек

  if (withVoice && !emotionSoundMuted && !isSilentNightTime() && !isRadioPlaying) {
    playEmotionVoice(targetFace.voiceGrp);
  }
}

void drawDetailedSingleEye(int cx, int cy, float w, float h, float r, float pupilR,
                           float topLid, float botLid, float browAng, float browOff,
                           uint16_t mainCol, uint16_t deepCol, uint16_t glowCol, bool isLeft) {
  if (canvasPtr == nullptr) return;
  GFXcanvas16& c = *canvasPtr;

  int iw = (int)w;
  int ih = (int)max(6.0f, h * (1.0f - blinkVal * 0.92f));
  int ir = min((int)r, min(iw / 2, ih / 2));

  int x0 = cx - iw / 2;
  int y0 = cy - ih / 2;

  // 1. Многослойная радужка (окантовка -> основное тело -> внутреннее свечение)
  c.fillRoundRect(x0, y0, iw, ih, ir, mainCol);
  if (iw > 14 && ih > 14) {
    c.drawRoundRect(x0, y0, iw, ih, ir, glowCol);
    c.fillRoundRect(x0 + 4, y0 + 4, iw - 8, ih - 8, max(2, ir - 4), deepCol);
  }

  // 2. Живой зрачок с двойными бликами (если глаз не закрыт в дугу умиления)
  if (pupilR > 2.5f && ih > 18) {
    int px = cx + (int)(lookX * 0.65f);
    int py = cy + (int)(lookY * 0.65f);
    int pr = (int)min(pupilR, (float)(min(iw, ih) / 2 - 4));

    c.fillCircle(px, py, pr, C_BG);
    // Главный крупный блик сверху слева
    int b1 = max(2, pr / 3);
    c.fillCircle(px - pr / 3 - 1, py - pr / 3 - 1, b1, C_WHITE);
    // Маленький встречный блик снизу справа
    if (pr >= 7) {
      c.fillCircle(px + pr / 3 + 1, py + pr / 3 + 1, max(1, b1 / 2), C_WHITE);
    }
  }

  // 3. Верхнее веко с плавным наклоном брови
  int lidDrop = (int)(ih * topLid);
  float rad = (isLeft ? browAng : -browAng) * PI / 180.0f;
  int tilt = (int)(tanf(rad) * (iw / 2));

  if (lidDrop > 0 || abs(tilt) > 1) {
    int yBase = y0 + lidDrop;
    c.fillRect(x0 - 3, y0 - 22, iw + 6, lidDrop + 22, C_BG);
    if (tilt > 0) {
      c.fillTriangle(x0 - 3, yBase, x0 + iw + 3, yBase, x0 + iw + 3, yBase + tilt, C_BG);
    } else if (tilt < 0) {
      c.fillTriangle(x0 - 3, yBase, x0 + iw + 3, yBase, x0 - 3, yBase - tilt, C_BG);
    }
    // Мягкая световая кромка верхнего века
    c.drawLine(x0 + 2, yBase - (tilt < 0 ? tilt : 0), x0 + iw - 2, yBase + (tilt > 0 ? tilt : 0), glowCol);
  }

  // 4. Нижнее веко (естественный прищур при улыбке и умилении)
  int botRise = (int)(ih * botLid);
  if (botRise > 1) {
    c.fillCircle(cx, y0 + ih + iw / 2 - botRise, iw / 2 + 5, C_BG);
  }

  // 5. Подвижная выразительная бровь над глазом
  int by = y0 - 8 + (int)browOff + lidDrop / 2;
  for (int t = -1; t <= 1; t++) {
    c.drawLine(x0 + 4, by - tilt / 2 + t, x0 + iw - 4, by + tilt / 2 + t, glowCol);
  }
}

void renderFaceFrame() {
  if (!ensureCanvasAllocated()) return;
  GFXcanvas16& c = *canvasPtr;
  unsigned long now = millis();
  c.fillScreen(C_BG);

  // 1. Медленный плавный морфинг параметров по S-кривой (Smoothstep)
  if (morphProgress < 1.0f) {
    float rawT = (float)(now - morphStartTime) / (float)morphDurationMs;
    if (rawT >= 1.0f) {
      morphProgress = 1.0f;
      curFace = targetFace;
    } else {
      morphProgress = rawT;
      float t = smoothstep(rawT);
      curFace.eyeW       = lerpF(startFace.eyeW, targetFace.eyeW, t);
      curFace.eyeH       = lerpF(startFace.eyeH, targetFace.eyeH, t);
      curFace.eyeR       = lerpF(startFace.eyeR, targetFace.eyeR, t);
      curFace.pupilR     = lerpF(startFace.pupilR, targetFace.pupilR, t);
      curFace.topLid     = lerpF(startFace.topLid, targetFace.topLid, t);
      curFace.botLid     = lerpF(startFace.botLid, targetFace.botLid, t);
      curFace.browAngle  = lerpF(startFace.browAngle, targetFace.browAngle, t);
      curFace.browOffset = lerpF(startFace.browOffset, targetFace.browOffset, t);
      curFace.mouthCurve = lerpF(startFace.mouthCurve, targetFace.mouthCurve, t);
      curFace.mouthWidth = lerpF(startFace.mouthWidth, targetFace.mouthWidth, t);
      curFace.mouthOpen  = lerpF(startFace.mouthOpen, targetFace.mouthOpen, t);
      curFace.blush      = lerpF(startFace.blush, targetFace.blush, t);
      curFace.asym       = lerpF(startFace.asym, targetFace.asym, t);
      curFace.r          = (uint8_t)lerpF(startFace.r, targetFace.r, t);
      curFace.g          = (uint8_t)lerpF(startFace.g, targetFace.g, t);
      curFace.b          = (uint8_t)lerpF(startFace.b, targetFace.b, t);
    }
  }

  // 2. Спокойное «дыхание» и плавные движения взгляда
  float breathY = sinf(now / 1150.0f) * 2.2f;
  if (now > nextLookTime) {
    targetLookX = random(-10, 11);
    targetLookY = random(-7, 8);
    nextLookTime = now + random(2600, 6200);
  }
  lookX += (targetLookX - lookX) * 0.07f;
  lookY += (targetLookY - lookY) * 0.07f;

  // 3. Естественное моргание
  if (!isBlinking && now > nextBlinkTime) {
    isBlinking = true;
    blinkClosing = true;
  }
  if (isBlinking) {
    if (blinkClosing) {
      blinkVal += 0.20f;
      if (blinkVal >= 1.0f) { blinkVal = 1.0f; blinkClosing = false; }
    } else {
      blinkVal -= 0.16f;
      if (blinkVal <= 0.0f) {
        blinkVal = 0.0f;
        isBlinking = false;
        nextBlinkTime = now + random(3600, 7600);
      }
    }
  }

  uint16_t mainCol = rgb565(curFace.r, curFace.g, curFace.b);
  uint16_t deepCol = rgb565((curFace.r * 3) / 4, (curFace.g * 3) / 4, (curFace.b * 3) / 4);
  uint16_t glowCol = rgb565(min(255, curFace.r + 45), min(255, curFace.g + 45), min(255, curFace.b + 45));
  uint16_t rimCol  = rgb565(curFace.r / 5, curFace.g / 5, curFace.b / 5);

  // Тонкий неоновый ободок по краю круглого экрана GC9A01
  c.drawCircle(120, 120, 118, rimCol);
  c.drawCircle(120, 120, 117, rimCol);

  // 4. Отрисовка левого и правого глаза (вписаны в круг, X=76 и X=164)
  int eyeY = 102 + (int)breathY;
  float leftH  = curFace.eyeH * (1.0f + curFace.asym);
  float rightH = curFace.eyeH * (1.0f - curFace.asym);

  drawDetailedSingleEye(76,  eyeY, curFace.eyeW, leftH,  curFace.eyeR, curFace.pupilR,
                        curFace.topLid, curFace.botLid, curFace.browAngle, curFace.browOffset,
                        mainCol, deepCol, glowCol, true);
  drawDetailedSingleEye(164, eyeY, curFace.eyeW, rightH, curFace.eyeR, curFace.pupilR,
                        curFace.topLid, curFace.botLid, curFace.browAngle, curFace.browOffset,
                        mainCol, deepCol, glowCol, false);

  // 5. Нежный румянец на щёчках
  if (curFace.blush > 0.05f) {
    uint16_t blushCol = rgb565((uint8_t)(240 * curFace.blush), (uint8_t)(65 * curFace.blush), (uint8_t)(125 * curFace.blush));
    c.fillEllipse(56,  eyeY + 34, 12, 5, blushCol);
    c.fillEllipse(184, eyeY + 34, 12, 5, blushCol);
  }

  // 6. Аккуратный носик по центру
  int nx = 120 + (int)(lookX * 0.35f);
  int ny = 136 + (int)breathY;
  c.fillTriangle(nx - 5, ny - 2, nx + 5, ny - 2, nx, ny + 3, C_ROSE);

  // 7. Детализированный ротик с язычком и синхронизацией со звуком
  int mx = 120 + (int)(lookX * 0.35f);
  int my = 158 + (int)breathY;
  int mw = (int)curFace.mouthWidth;
  int curve = (int)(curFace.mouthCurve * 11.0f);
  float totalOpen = max(curFace.mouthOpen, mouthOpenTalk);
  int openH = (int)(totalOpen * 16.0f);

  if (openH > 3) {
    // Открытый ротик (при зевке, восторге или разговоре) с розовым язычком внутри
    int rw = max(14, (mw * 2) / 3);
    c.fillRoundRect(mx - rw / 2, my - openH / 2, rw, openH, openH / 2, C_RED);
    c.drawRoundRect(mx - rw / 2, my - openH / 2, rw, openH, openH / 2, glowCol);
    if (openH >= 7 && rw >= 12) {
      c.fillEllipse(mx, my + openH / 5, rw / 3, max(2, openH / 4), C_ROSE);
    }
  } else {
    // Плавная дуга улыбки или грусти
    for (int dx = -mw / 2; dx <= mw / 2; dx++) {
      float norm = (float)dx / (float)max(1, mw / 2);
      int dy = (int)((1.0f - norm * norm) * curve);
      c.fillCircle(mx + dx, my + dy, 2, glowCol);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 5 ИЗ 14
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 6 ИЗ 14: ПОГОДА И ПРОГНОЗ НА 3 ДНЯ (КОНКАТЕНАЦИЯ URL)
// =========================================================================
float temperature = 0.0f;
float feelsLike = 0.0f;
int humidity = 55;
float windSpeedMs = 0.0f;
int windDirDeg = 0;
String weatherMain = "Clear";
String weatherDesc = "Ясно";
bool weatherLoadedOnce = false;
unsigned long lastWeatherUpdate = 0;

struct ForecastDay {
  String dayName;
  int tempMax;
  int tempMin;
  String iconType;
};
ForecastDay fcast[3];

String urlEncode(const String& str) {
  String encoded = "";
  char hex[] = "0123456789ABCDEF";
  for (size_t i = 0; i < str.length(); i++) {
    uint8_t c = (uint8_t)str[i];
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += (char)c;
    } else if (c == ' ') {
      encoded += "%20";
    } else {
      encoded += '%';
      encoded += hex[c >> 4];
      encoded += hex[c & 0x0F];
    }
  }
  return encoded;
}

float extractJsonFloat(const String& src, const String& key) {
  int kPos = src.indexOf(key);
  if (kPos < 0) return 0.0f;
  int colonPos = src.indexOf(':', kPos + key.length());
  if (colonPos < 0) return 0.0f;
  int start = colonPos + 1;
  while (start < (int)src.length() && (src[start] == ' ' || src[start] == '"' || src[start] == '\n' || src[start] == '\r')) {
    start++;
  }
  int end = start;
  while (end < (int)src.length() && (isdigit(src[end]) || src[end] == '.' || src[end] == '-')) {
    end++;
  }
  if (end <= start) return 0.0f;
  return src.substring(start, end).toFloat();
}

String fastHttpsGet(const String& url, int timeoutMs = 8000) {
  if (isRadioPlaying) return ""; // Не мешаем потоковому радио
  if (ESP.getMaxAllocHeap() < 18000) return "";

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
    http.addHeader("User-Agent", "KotBatonESP32C3/8.0");
    http.addHeader("Accept", "application/json");
    if (http.GET() == 200) {
      payload = http.getString();
    }
    http.end();
  }
  client.stop();
  return payload;
}

String getWindDirText(int deg) {
  const char* dirs[] = { "С", "СВ", "В", "ЮВ", "Ю", "ЮЗ", "З", "СЗ" };
  int idx = ((deg + 22) % 360) / 45;
  return String(dirs[idx]);
}

void decodeWmoCode(int code, String& mainOut, String& descOut) {
  if (code == 0 || code == 1) {
    mainOut = "Clear";
    descOut = "Ясно";
  } else if (code == 2 || code == 3) {
    mainOut = "Clouds";
    descOut = "Облачно";
  } else if (code == 45 || code == 48) {
    mainOut = "Clouds";
    descOut = "Туман";
  } else if (code >= 71 && code <= 86) {
    mainOut = "Rain";
    descOut = "Снег";
  } else if (code >= 51 && code <= 99) {
    mainOut = "Rain";
    descOut = "Дождь";
  } else {
    mainOut = "Clouds";
    descOut = "Перем. обл.";
  }
}

bool updateCityCoordinates() {
  if (cachedCoordsCity.equalsIgnoreCase(cityName) && (cityLat != 0.0f || cityLon != 0.0f)) {
    return true;
  }
  String proto = "https";
  proto += "://";
  String dot = ".";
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

  prefs.begin("kotv8", false);
  prefs.putFloat("lat", cityLat);
  prefs.putFloat("lon", cityLon);
  prefs.putString("latCity", cachedCoordsCity);
  prefs.end();
  return true;
}

void getWeatherAndForecast() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED || isRadioPlaying) return;
  updateCityCoordinates();

  String proto = "https";
  proto += "://";
  String dot = ".";
  String url = proto + "api" + dot + "open-meteo" + dot + "com/v1/forecast?latitude=" +
               String(cityLat, 2) + "&longitude=" + String(cityLon, 2) +
               "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,wind_speed_10m,wind_direction_10m" +
               "&daily=weather_code,temperature_2m_max,temperature_2m_min&wind_speed_unit=ms&timezone=auto&forecast_days=3";

  String payload = fastHttpsGet(url, 8000);
  if (payload.length() >= 50) {
    JSONVar data = JSON.parse(payload);
    if (JSON.typeof_(data) != "undefined") {
      if (JSON.typeof_(data["current"]) == "object") {
        JSONVar cur  = data["current"];
        temperature  = (double)cur["temperature_2m"];
        feelsLike    = (double)cur["apparent_temperature"];
        humidity     = (int)cur["relative_humidity_2m"];
        int wCode    = (int)cur["weather_code"];
        windSpeedMs  = (double)cur["wind_speed_10m"];
        windDirDeg   = (int)cur["wind_direction_10m"];
        decodeWmoCode(wCode, weatherMain, weatherDesc);
      }

      time_t now = time(nullptr);
      struct tm t;
      setenv("TZ", tzString.c_str(), 1);
      tzset();
      localtime_r(&now, &t);
      const char* days[] = { "Вс", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб" };

      if (JSON.typeof_(data["daily"]) == "object") {
        JSONVar daily = data["daily"];
        if (JSON.typeof_(daily["temperature_2m_max"]) == "array" &&
            JSON.typeof_(daily["temperature_2m_min"]) == "array" &&
            JSON.typeof_(daily["weather_code"]) == "array") {
          int maxDays = min(3, daily["temperature_2m_max"].length());
          for (int i = 0; i < maxDays; i++) {
            fcast[i].tempMax = (int)round((double)daily["temperature_2m_max"][i]);
            fcast[i].tempMin = (int)round((double)daily["temperature_2m_min"][i]);
            int dCode = (int)daily["weather_code"][i];
            String dDesc;
            decodeWmoCode(dCode, fcast[i].iconType, dDesc);
            fcast[i].dayName = days[(t.tm_wday + i) % 7];
          }
        }
      }
    }
  }
  weatherLoadedOnce = true;
}
// =========================================================================
// КОНЕЦ БЛОКА 6 ИЗ 14
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 7 ИЗ 16: ИНФО-ХАБ — ПОДЭКРАНЫ 0 И 1 (ПОГОДА И ПРОГНОЗ 3 ДНЯ)
// =========================================================================

// Расчёт солнечных событий (рассвет, закат) в минутах от начала суток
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

// Индикатор 4 вкладок в верхней части круглого экрана
void drawRoundHubHeader(GFXcanvas16& c, const char* title, uint16_t accentCol) {
  c.drawCircle(120, 120, 118, C_DARK_CARD);
  for (int i = 0; i < 4; i++) {
    int dx = 96 + i * 16;
    if (i == infoSubPage) c.fillRoundRect(dx - 5, 14, 10, 5, 2, accentCol);
    else                  c.fillCircle(dx, 16, 2, C_GRAY);
  }
  u8g2.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2.setForegroundColor(accentCol);
  int tw = u8g2.getUTF8Width(title);
  u8g2.setCursor((240 - tw) / 2, 42);
  u8g2.print(title);
}

void drawInfoHubWeatherAndForecast(GFXcanvas16& c) {
  int16_t x1, y1;
  uint16_t w, h;

  if (infoSubPage == 0) {
    // ПОДЭКРАН 0: ПОГОДА СЕЙЧАС
    String cShort = cityName;
    if (cShort.length() > 14) cShort = cShort.substring(0, 14);
    drawRoundHubHeader(c, cShort.c_str(), C_CYAN);

    if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
      u8g2.setFont(u8g2_font_10x20_t_cyrillic);
      u8g2.setForegroundColor(C_ORANGE);
      u8g2.setCursor(46, 126);
      u8g2.print("Погода: Офлайн");
      return;
    }

    uint16_t icCol = (weatherMain == "Clear") ? C_YELLOW : (weatherMain == "Rain" ? C_BLUE : C_LIGHT);
    c.drawBitmap(34, 62, getBigIcon(weatherMain), 32, 32, icCol);

    char tStr[16];
    snprintf(tStr, sizeof(tStr), "%+.0f", temperature);
    c.setFont(&FreeSansBold18pt7b);
    c.setTextSize(2);
    c.setTextColor(C_WHITE);
    c.getTextBounds(tStr, 0, 0, &x1, &y1, &w, &h);
    int tx = max(72, 194 - (int)w);
    c.setCursor(tx, 102);
    c.print(tStr);
    c.setTextSize(1);
    c.setFont(NULL);

    c.drawCircle(203, 62, 5, C_CYAN);
    c.drawCircle(203, 62, 4, C_CYAN);

    u8g2.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2.setForegroundColor(C_WHITE);
    int dw = u8g2.getUTF8Width(weatherDesc.c_str());
    u8g2.setCursor((240 - dw) / 2, 134);
    u8g2.print(weatherDesc);

    c.drawFastHLine(32, 144, 176, C_GRAY);

    char feelBuf[32];
    snprintf(feelBuf, sizeof(feelBuf), "Ощ: %+.0f°  Вл: %d%%", feelsLike, humidity);
    u8g2.setForegroundColor(C_YELLOW);
    int fw = u8g2.getUTF8Width(feelBuf);
    u8g2.setCursor((240 - fw) / 2, 168);
    u8g2.print(feelBuf);

    char windBuf[32];
    snprintf(windBuf, sizeof(windBuf), "Ветер: %.1f м/с %s", windSpeedMs, getWindDirText(windDirDeg).c_str());
    u8g2.setForegroundColor(C_GREEN);
    int ww = u8g2.getUTF8Width(windBuf);
    u8g2.setCursor((240 - ww) / 2, 194);
    u8g2.print(windBuf);
  } else {
    // ПОДЭКРАН 1: ПРОГНОЗ НА 3 ДНЯ
    drawRoundHubHeader(c, "ПРОГНОЗ 3 ДНЯ", C_YELLOW);

    if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
      u8g2.setFont(u8g2_font_10x20_t_cyrillic);
      u8g2.setForegroundColor(C_ORANGE);
      u8g2.setCursor(46, 126);
      u8g2.print("Прогноз: Офлайн");
      return;
    }

    for (int i = 0; i < 3; i++) {
      int y = 56 + i * 48;
      int inset = (i == 1) ? 18 : 28;
      c.fillRoundRect(inset, y, 240 - inset * 2, 42, 10, C_DARK_CARD);
      c.drawRoundRect(inset, y, 240 - inset * 2, 42, 10, (i == 0) ? C_CYAN : C_GRAY);

      u8g2.setFont(u8g2_font_10x20_t_cyrillic);
      u8g2.setForegroundColor((i == 0) ? C_CYAN : C_WHITE);
      u8g2.setCursor(inset + 12, y + 28);
      u8g2.print(fcast[i].dayName.isEmpty() ? "..." : fcast[i].dayName);

      String ic = fcast[i].iconType;
      uint16_t mc = (ic == "Clear") ? C_YELLOW : (ic == "Rain" ? C_BLUE : C_LIGHT);
      c.drawBitmap(inset + 54, y + 13, getMiniIcon(ic), 16, 16, mc);

      char tPair[20];
      snprintf(tPair, sizeof(tPair), "%+d/%+d°", fcast[i].tempMax, fcast[i].tempMin);
      u8g2.setForegroundColor(C_YELLOW);
      int tw = u8g2.getUTF8Width(tPair);
      u8g2.setCursor(240 - inset - 10 - tw, y + 28);
      u8g2.print(tPair);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 7 ИЗ 16
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 9 ИЗ 16: УМНЫЕ ЦИФЕРБЛАТЫ — МЕШОК БЕЗ ПОВТОРОВ И СТИЛИ 0..3
// =========================================================================
const int TOTAL_WATCHFACES = 8;
int activeWatchface = 0;
int lastWatchfaceShown = -1;
int watchfaceBag[TOTAL_WATCHFACES];
int watchfaceBagPos = 99;
unsigned long watchfaceSwitchTime = 0;
const unsigned long WATCHFACE_INTERVAL_MS = 60000UL; // Автосмена циферблата раз в 60 сек

int getNextUniqueWatchface() {
  if (watchfaceBagPos >= TOTAL_WATCHFACES) {
    for (int i = 0; i < TOTAL_WATCHFACES; i++) watchfaceBag[i] = i;
    for (int i = TOTAL_WATCHFACES - 1; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = watchfaceBag[i];
      watchfaceBag[i] = watchfaceBag[j];
      watchfaceBag[j] = tmp;
    }
    if (watchfaceBag[0] == lastWatchfaceShown && TOTAL_WATCHFACES > 1) {
      int tmp = watchfaceBag[0];
      watchfaceBag[0] = watchfaceBag[TOTAL_WATCHFACES - 1];
      watchfaceBag[TOTAL_WATCHFACES - 1] = tmp;
    }
    watchfaceBagPos = 0;
  }
  lastWatchfaceShown = watchfaceBag[watchfaceBagPos++];
  watchfaceSwitchTime = millis();
  return lastWatchfaceShown;
}

void drawWatchface0_ClassicAnalog(GFXcanvas16& c, const struct tm& t, bool night) {
  uint16_t ringCol = night ? C_GOLD : C_CYAN;
  uint16_t minCol  = night ? C_ORANGE : C_WHITE;
  uint16_t secCol  = night ? C_RED : C_YELLOW;

  c.drawCircle(120, 120, 117, ringCol);
  c.drawCircle(120, 120, 115, C_DARK_CARD);

  for (int m = 0; m < 60; m++) {
    float a = m * 6.0f * PI / 180.0f - PI / 2.0f;
    bool isHour = (m % 5 == 0);
    int r1 = isHour ? 100 : 108;
    int r2 = 113;
    int x1 = 120 + (int)(cosf(a) * r1), y1 = 120 + (int)(sinf(a) * r1);
    int x2 = 120 + (int)(cosf(a) * r2), y2 = 120 + (int)(sinf(a) * r2);
    c.drawLine(x1, y1, x2, y2, isHour ? ringCol : C_GRAY);
    if (isHour) c.drawLine(x1 + 1, y1, x2 + 1, y2, ringCol);
  }

  // Окошко числа месяца справа
  c.fillRoundRect(156, 108, 34, 24, 5, C_DARK_CARD);
  c.drawRoundRect(156, 108, 34, 24, 5, ringCol);
  char dStr[6];
  snprintf(dStr, sizeof(dStr), "%02d", t.tm_mday);
  u8g2.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2.setForegroundColor(C_WHITE);
  u8g2.setCursor(163, 127);
  u8g2.print(dStr);

  // Часовая стрелка
  float hAng = (((t.tm_hour % 12) + t.tm_min / 60.0f) * 30.0f) * PI / 180.0f - PI / 2.0f;
  int hx = 120 + (int)(cosf(hAng) * 58.0f), hy = 120 + (int)(sinf(hAng) * 58.0f);
  for (int o = -2; o <= 2; o++) {
    c.drawLine(120 + o, 120, hx + o, hy, ringCol);
    c.drawLine(120, 120 + o, hx, hy + o, ringCol);
  }

  // Минутная стрелка
  float mAng = ((t.tm_min + t.tm_sec / 60.0f) * 6.0f) * PI / 180.0f - PI / 2.0f;
  int mx = 120 + (int)(cosf(mAng) * 86.0f), my = 120 + (int)(sinf(mAng) * 86.0f);
  for (int o = -1; o <= 1; o++) {
    c.drawLine(120 + o, 120, mx + o, my, minCol);
    c.drawLine(120, 120 + o, mx, my + o, minCol);
  }

  // Секундная стрелка
  float sAng = (t.tm_sec * 6.0f) * PI / 180.0f - PI / 2.0f;
  c.drawLine(120 - (int)(cosf(sAng) * 18.0f), 120 - (int)(sinf(sAng) * 18.0f),
             120 + (int)(cosf(sAng) * 98.0f), 120 + (int)(sinf(sAng) * 98.0f), secCol);
  c.fillCircle(120, 120, 6, secCol);
  c.fillCircle(120, 120, 2, C_BG);
}

void drawWatchface1_NeonRings(GFXcanvas16& c, const struct tm& t, bool night) {
  uint16_t cSec = night ? C_ORANGE : C_CYAN;
  uint16_t cMin = night ? C_GOLD   : C_PINK;
  uint16_t cHr  = night ? C_RED    : C_GREEN;

  c.drawCircle(120, 120, 114, C_DARK_CARD);
  c.drawCircle(120, 120, 102, C_DARK_CARD);
  c.drawCircle(120, 120, 90, C_DARK_CARD);

  int secDeg = (t.tm_sec * 360) / 60;
  int minDeg = (t.tm_min * 360) / 60;
  int hrDeg  = ((t.tm_hour % 12) * 360) / 12 + (t.tm_min / 2);

  for (int a = 0; a < secDeg; a += 2) {
    float r = (a - 90) * PI / 180.0f;
    c.fillCircle(120 + (int)(cosf(r) * 114), 120 + (int)(sinf(r) * 114), 2, cSec);
  }
  for (int a = 0; a < minDeg; a += 3) {
    float r = (a - 90) * PI / 180.0f;
    c.fillCircle(120 + (int)(cosf(r) * 102), 120 + (int)(sinf(r) * 102), 2, cMin);
  }
  for (int a = 0; a < hrDeg; a += 3) {
    float r = (a - 90) * PI / 180.0f;
    c.fillCircle(120 + (int)(cosf(r) * 90), 120 + (int)(sinf(r) * 90), 2, cHr);
  }

  char timeBuf[10];
  snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", t.tm_hour, t.tm_min);
  c.setFont(&FreeSansBold18pt7b);
  c.setTextSize(1);
  c.setTextColor(night ? C_GOLD : C_WHITE);
  int16_t x1, y1;
  uint16_t w, h;
  c.getTextBounds(timeBuf, 0, 0, &x1, &y1, &w, &h);
  c.setCursor((240 - w) / 2 - 2, 128);
  c.print(timeBuf);
  c.setFont(NULL);

  const char* wd[7] = { "ВС", "ПН", "ВТ", "СР", "ЧТ", "ПТ", "СБ" };
  char dBuf[20];
  snprintf(dBuf, sizeof(dBuf), "%s %02d.%02d", wd[t.tm_wday], t.tm_mday, t.tm_mon + 1);
  u8g2.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2.setForegroundColor(cSec);
  int dw = u8g2.getUTF8Width(dBuf);
  u8g2.setCursor((240 - dw) / 2, 158);
  u8g2.print(dBuf);
}

void drawWatchface2_CyberBig(GFXcanvas16& c, const struct tm& t, bool night) {
  uint16_t mainCol = night ? C_ORANGE : C_CYAN;
  uint16_t subCol  = night ? C_GOLD   : C_YELLOW;

  c.drawCircle(120, 120, 117, mainCol);
  for (int i = 0; i < 12; i++) {
    float a = i * 30.0f * PI / 180.0f - PI / 2.0f;
    c.fillCircle(120 + (int)(cosf(a) * 108), 120 + (int)(sinf(a) * 108), 3, (i * 5 <= t.tm_sec) ? subCol : C_GRAY);
  }

  char hBuf[6], mBuf[6];
  snprintf(hBuf, sizeof(hBuf), "%02d", t.tm_hour);
  snprintf(mBuf, sizeof(mBuf), "%02d", t.tm_min);

  c.setFont(&FreeSansBold18pt7b);
  c.setTextSize(2);
  c.setTextColor(mainCol);
  c.setCursor(44, 108);
  c.print(hBuf);

  c.setTextColor(C_WHITE);
  c.setCursor(44, 174);
  c.print(mBuf);
  c.setTextSize(1);
  c.setFont(NULL);

  char sBuf[8];
  snprintf(sBuf, sizeof(sBuf), ":%02d", t.tm_sec);
  u8g2.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2.setForegroundColor(subCol);
  u8g2.setCursor(154, 170);
  u8g2.print(sBuf);
}

void drawWatchface3_AstroOrbit(GFXcanvas16& c, const struct tm& t, bool night) {
  for (int i = 0; i < 24; i++) {
    int sx = 24 + ((i * 53) % 192);
    int sy = 24 + ((i * 37) % 192);
    if ((sx - 120) * (sx - 120) + (sy - 120) * (sy - 120) < 110 * 110) {
      c.drawPixel(sx, sy, ((millis() / 350 + i) % 3 == 0) ? C_WHITE : C_GRAY);
    }
  }

  c.drawCircle(120, 120, 52, C_DARK_CARD);
  c.drawCircle(120, 120, 82, C_DARK_CARD);
  c.drawCircle(120, 120, 106, C_DARK_CARD);

  // Солнце в центре
  c.fillCircle(120, 120, 18, night ? C_ORANGE : C_YELLOW);
  c.drawCircle(120, 120, 22, C_ORANGE);

  // Планета Часов (орбита 52)
  float hAng = (((t.tm_hour % 12) + t.tm_min / 60.0f) * 30.0f) * PI / 180.0f - PI / 2.0f;
  c.fillCircle(120 + (int)(cosf(hAng) * 52), 120 + (int)(sinf(hAng) * 52), 9, C_PINK);

  // Планета Минут (орбита 82)
  float mAng = (t.tm_min * 6.0f) * PI / 180.0f - PI / 2.0f;
  c.fillCircle(120 + (int)(cosf(mAng) * 82), 120 + (int)(sinf(mAng) * 82), 7, C_CYAN);

  // Спутник Секунд (орбита 106)
  float sAng = (t.tm_sec * 6.0f) * PI / 180.0f - PI / 2.0f;
  c.fillCircle(120 + (int)(cosf(sAng) * 106), 120 + (int)(sinf(sAng) * 106), 4, C_GREEN);

  char tStr[10];
  snprintf(tStr, sizeof(tStr), "%02d:%02d", t.tm_hour, t.tm_min);
  u8g2.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2.setForegroundColor(C_WHITE);
  int tw = u8g2.getUTF8Width(tStr);
  u8g2.setCursor((240 - tw) / 2, 214);
  u8g2.print(tStr);
}
// =========================================================================
// КОНЕЦ БЛОКА 9 ИЗ 16
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 10 ИЗ 16: УМНЫЕ ЦИФЕРБЛАТЫ — СТИЛИ 4..7 И ДИСПЕТЧЕР
// =========================================================================
void drawWatchface4_NixieTubes(GFXcanvas16& c, const struct tm& t, bool night) {
  (void)night;
  c.drawCircle(120, 120, 117, C_ORANGE);
  c.drawCircle(120, 120, 114, 0x4100);

  u8g2.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2.setForegroundColor(C_ORANGE);
  u8g2.setCursor(74, 48);
  u8g2.print("ИН-14 PRO");

  // 4 стеклянные колбы газоразрядных ламп
  int digits[4] = { t.tm_hour / 10, t.tm_hour % 10, t.tm_min / 10, t.tm_min % 10 };
  int tubeX[4]  = { 24, 68, 128, 172 };

  for (int i = 0; i < 4; i++) {
    int x = tubeX[i];
    c.fillRoundRect(x, 76, 40, 68, 12, 0x1880);
    c.drawRoundRect(x, 76, 40, 68, 12, C_ORANGE);
    for (int gy = 84; gy < 138; gy += 6) {
      c.drawFastHLine(x + 4, gy, 32, 0x3100);
    }

    char dBuf[4];
    snprintf(dBuf, sizeof(dBuf), "%d", digits[i]);
    c.setFont(&FreeSansBold18pt7b);
    c.setTextSize(1);
    c.setTextColor(C_YELLOW);
    c.setCursor(x + 10, 122);
    c.print(dBuf);
    c.setFont(NULL);
  }

  // Двоеточие из неоновых точек
  bool dotOn = (t.tm_sec % 2 == 0);
  c.fillCircle(120, 98, 4, dotOn ? C_YELLOW : 0x4100);
  c.fillCircle(120, 122, 4, dotOn ? C_YELLOW : 0x4100);

  char secStr[16];
  snprintf(secStr, sizeof(secStr), "СЕК: %02d", t.tm_sec);
  u8g2.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2.setForegroundColor(C_GOLD);
  int sw = u8g2.getUTF8Width(secStr);
  u8g2.setCursor((240 - sw) / 2, 182);
  u8g2.print(secStr);
}

void drawWatchface5_AviationHud(GFXcanvas16& c, const struct tm& t, bool night) {
  uint16_t hudCol = night ? C_ORANGE : C_GREEN;
  c.drawCircle(120, 120, 117, hudCol);
  c.drawCircle(120, 120, 92, C_DARK_CARD);

  // Вращающийся компасный лимб по краю
  for (int deg = 0; deg < 360; deg += 15) {
    float a = (deg - t.tm_sec * 6) * PI / 180.0f;
    int r1 = (deg % 45 == 0) ? 100 : 108;
    c.drawLine(120 + (int)(cosf(a) * r1), 120 + (int)(sinf(a) * r1),
               120 + (int)(cosf(a) * 115), 120 + (int)(sinf(a) * 115), hudCol);
  }

  // Линия авиагоризонта
  float roll = sinf(millis() / 1800.0f) * 0.18f;
  int dy = (int)(sinf(roll) * 65.0f);
  c.drawLine(45, 120 - dy, 195, 120 + dy, hudCol);
  c.fillTriangle(120, 114, 112, 126, 128, 126, C_YELLOW);

  // Рамка времени сверху и даты снизу
  c.fillRoundRect(54, 52, 132, 36, 6, C_BG);
  c.drawRoundRect(54, 52, 132, 36, 6, hudCol);

  char tBuf[12];
  snprintf(tBuf, sizeof(tBuf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
  u8g2.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2.setForegroundColor(C_WHITE);
  int tw = u8g2.getUTF8Width(tBuf);
  u8g2.setCursor((240 - tw) / 2, 77);
  u8g2.print(tBuf);

  char dBuf[20];
  snprintf(dBuf, sizeof(dBuf), "%02d.%02d.%04d", t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
  u8g2.setForegroundColor(hudCol);
  int dw = u8g2.getUTF8Width(dBuf);
  u8g2.setCursor((240 - dw) / 2, 174);
  u8g2.print(dBuf);
}

void drawWatchface6_BinaryMatrix(GFXcanvas16& c, const struct tm& t, bool night) {
  uint16_t onCol = night ? C_ORANGE : C_CYAN;
  c.drawCircle(120, 120, 117, onCol);

  u8g2.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2.setForegroundColor(onCol);
  u8g2.setCursor(74, 42);
  u8g2.print("BINARY");

  // 6 столбцов BCD: H1 H0 : M1 M0 : S1 S0
  int cols[6] = {
    t.tm_hour / 10, t.tm_hour % 10,
    t.tm_min / 10,  t.tm_min % 10,
    t.tm_sec / 10,  t.tm_sec % 10
  };
  int colX[6] = { 42, 68, 106, 132, 170, 196 };

  for (int col = 0; col < 6; col++) {
    for (int bit = 0; bit < 4; bit++) {
      int y = 146 - bit * 24;
      bool isOn = (cols[col] >> bit) & 1;
      if (isOn) c.fillCircle(colX[col], y, 8, (col < 2) ? C_PINK : ((col < 4) ? onCol : C_GREEN));
      else      c.drawCircle(colX[col], y, 8, C_GRAY);
    }
  }

  // Крупная цифровая расшифровка внизу круга
  char tBuf[12];
  snprintf(tBuf, sizeof(tBuf), "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
  u8g2.setForegroundColor(C_WHITE);
  int tw = u8g2.getUTF8Width(tBuf);
  u8g2.setCursor((240 - tw) / 2, 194);
  u8g2.print(tBuf);
}

void drawWatchface7_ZenWave(GFXcanvas16& c, const struct tm& t, bool night) {
  uint16_t w1 = night ? C_NAVY   : C_BLUE;
  uint16_t w2 = night ? C_PURPLE : C_CYAN;
  float ph = millis() / 900.0f;

  // Плавные волны в нижней половине круга
  for (int x = 14; x < 226; x += 2) {
    int yWave = 152 + (int)(sinf(x * 0.045f + ph) * 10.0f + cosf(x * 0.025f - ph) * 6.0f);
    int maxDy = (int)sqrtf(max(0.0f, 116.0f * 116.0f - (x - 120) * (x - 120)));
    int yBot = 120 + maxDy;
    if (yBot > yWave) {
      c.drawFastVLine(x, yWave, yBot - yWave, w1);
      c.drawPixel(x, yWave, w2);
      c.drawPixel(x, yWave + 1, w2);
    }
  }
  c.drawCircle(120, 120, 117, w2);

  char timeBuf[10];
  snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", t.tm_hour, t.tm_min);
  c.setFont(&FreeSansBold18pt7b);
  c.setTextSize(2);
  c.setTextColor(night ? C_GOLD : C_WHITE);
  int16_t x1, y1;
  uint16_t w, h;
  c.getTextBounds(timeBuf, 0, 0, &x1, &y1, &w, &h);
  c.setCursor((240 - w) / 2 - 4, 118);
  c.print(timeBuf);
  c.setTextSize(1);
  c.setFont(NULL);

  const char* mon[12] = { "янв","фев","мар","апр","мая","июн","июл","авг","сен","окт","ноя","дек" };
  char dStr[24];
  snprintf(dStr, sizeof(dStr), "%d %s", t.tm_mday, mon[t.tm_mon]);
  u8g2.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2.setForegroundColor(C_YELLOW);
  int dw = u8g2.getUTF8Width(dStr);
  u8g2.setCursor((240 - dw) / 2, 198);
  u8g2.print(dStr);
}

void drawWatchfacesPage(bool forceNextStyle) {
  if (!ensureCanvasAllocated()) return;
  GFXcanvas16& c = *canvasPtr;
  unsigned long now = millis();

  if (forceNextStyle || watchfaceSwitchTime == 0 || (now - watchfaceSwitchTime >= WATCHFACE_INTERVAL_MS)) {
    activeWatchface = getNextUniqueWatchface();
  }

  c.fillScreen(C_BG);
  time_t nowSec = time(nullptr);
  if (nowSec < 1600000000) {
    u8g2.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2.setForegroundColor(C_YELLOW);
    u8g2.setCursor(44, 116);
    u8g2.print(isOfflineMode ? "Офлайн (нет NTP)" : "Жду время...");
    return;
  }

  struct tm t;
  setenv("TZ", tzString.c_str(), 1);
  tzset();
  localtime_r(&nowSec, &t);
  bool night = isSilentNightTime();

  switch (activeWatchface % TOTAL_WATCHFACES) {
    case 0:  drawWatchface0_ClassicAnalog(c, t, night); break;
    case 1:  drawWatchface1_NeonRings(c, t, night); break;
    case 2:  drawWatchface2_CyberBig(c, t, night); break;
    case 3:  drawWatchface3_AstroOrbit(c, t, night); break;
    case 4:  drawWatchface4_NixieTubes(c, t, night); break;
    case 5:  drawWatchface5_AviationHud(c, t, night); break;
    case 6:  drawWatchface6_BinaryMatrix(c, t, night); break;
    default: drawWatchface7_ZenWave(c, t, night); break;
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 10 ИЗ 16
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 11 ИЗ 16: ИНТЕРНЕТ-РАДИО (20 ПРОВЕРЕННЫХ ВОЛН + ПРЯМОЙ ЭКРАН)
// =========================================================================
bool radioScreenNeedsFullRedraw = true;
String lastDrawnRadioTitle = "";
int lastDrawnRadioIdx = -1;
int lastDrawnRadioVol = -1;
bool lastDrawnRadioPlaying = false;

String getSafeStreamTitle() {
  return radioStreamTitle;
}

void audio_process_i2s(int16_t* outBuff, int32_t validSamples, bool* continueI2S) {
  *continueI2S = true;
  if (outBuff == nullptr || validSamples <= 0) return;
  for (int32_t i = 0; i < validSamples * 2; i++) {
    int32_t s = (int32_t)outBuff[i] * 3;
    if (s > 32767) s = 32767;
    else if (s < -32768) s = -32768;
    outBuff[i] = (int16_t)s;
  }
}

void audio_showstreamtitle(const char* info) {
  if (info && strlen(info) > 0) {
    String t = String(info);
    t.trim();
    if (t.length() > 64) t = t.substring(0, 64);
    radioStreamTitle = t;
  }
}

void audio_info(const char* info) {
  if (!info) return;
  String s = String(info);
  if (s.indexOf("failed") >= 0 || s.indexOf("refused") >= 0 || s.indexOf("timeout") >= 0 ||
      s.indexOf("404") >= 0 || s.indexOf("403") >= 0 || s.indexOf("400") >= 0) {
    radioStreamTitle = "Ошибка потока";
    isRadioPlaying = false;
  } else if (s.indexOf("BitRate") >= 0) {
    if (radioStreamTitle.startsWith("Подключение") || radioStreamTitle.isEmpty()) {
      radioStreamTitle = "В эфире (MP3 поток)";
    }
  }
}

void applyAudioBoostSettings() {
  if (audioPtr == nullptr) return;
  audioPtr->forceMono(true);
  audioPtr->setTone(5, 3, 3);
  audioPtr->setVolume(constrain(radioVolume, 0, 21));
}

// 20 проверенных рабочих радиостанций (строгая конкатенация URL)
String getRadioStationUrl(int idx) {
  String h = "http";
  h += "://";
  String d = ".";
  switch (idx) {
    case 0:  return h + "ep128" + d + "hostingradio" + d + "ru:8030/ep128";
    case 1:  return h + "rusradio" + d + "hostingradio" + d + "ru/rusradio128" + d + "mp3";
    case 2:  return h + "nashe1" + d + "hostingradio" + d + "ru/nashe-128" + d + "mp3";
    case 3:  return h + "retroserver" + d + "streamr" + d + "ru:8043/retro128";
    case 4:  return h + "chanson" + d + "hostingradio" + d + "ru:8041/chanson128" + d + "mp3";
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

void setRadioVolume(int vol) {
  radioVolume = constrain(vol, 0, 21);
  if (audioPtr != nullptr) {
    audioPtr->setVolume(radioVolume);
  }
  radioScreenNeedsFullRedraw = true;
}

void startWebRadio(int idx) {
  if (idx >= 0 && idx < TOTAL_RADIO_STATIONS) currentRadioIndex = idx;
  radioScreenNeedsFullRedraw = true;

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    isRadioPlaying = false;
    radioStreamTitle = "Нет сети Wi-Fi";
    return;
  }

  // 1. Освобождаем 115 КБ буфер экрана и останавливаем синтезатор голоса
  releaseCanvasBuffer();
  deinitVoiceSynthI2S();

  if (audioPtr == nullptr) {
    audioPtr = new Audio();
    if (audioPtr != nullptr) {
      audioPtr->setPinout(I2S_BCLK, I2S_LRC, I2S_DIN);
    }
  }

  if (audioPtr == nullptr) {
    isRadioPlaying = false;
    radioStreamTitle = "Не хватило RAM";
    return;
  }

  audioPtr->stopSong();
  delay(30);
  applyAudioBoostSettings();

  String url = getRadioStationUrl(currentRadioIndex);
  radioStreamTitle = "Подключение...";
  drawRadioDirectScreen();

  bool ok = audioPtr->connecttohost(url.c_str());
  if (ok) {
    isRadioPlaying = true;
  } else {
    isRadioPlaying = false;
    radioStreamTitle = "Станция недоступна";
  }
  radioScreenNeedsFullRedraw = true;
}

void stopWebRadio() {
  isRadioPlaying = false;
  if (audioPtr != nullptr) {
    audioPtr->stopSong();
    delete audioPtr;
    audioPtr = nullptr;
  }
  i2s_zero_dma_buffer(I2S_PORT);
  radioStreamTitle = "Эфир на паузе";
  radioScreenNeedsFullRedraw = true;
}

void nextRadioStation() {
  currentRadioIndex = (currentRadioIndex + 1) % TOTAL_RADIO_STATIONS;
  savePreferences();
  startWebRadio(currentRadioIndex);
}

void prevRadioStation() {
  currentRadioIndex = (currentRadioIndex - 1 + TOTAL_RADIO_STATIONS) % TOTAL_RADIO_STATIONS;
  savePreferences();
  startWebRadio(currentRadioIndex);
}

// Прямая лёгкая отрисовка экрана Радио без 115 КБ буфера (экономия RAM на ESP32-C3)
void drawRadioDirectScreen() {
  bool stateChanged = radioScreenNeedsFullRedraw ||
                      (lastDrawnRadioIdx != currentRadioIndex) ||
                      (lastDrawnRadioVol != radioVolume) ||
                      (lastDrawnRadioPlaying != isRadioPlaying) ||
                      (lastDrawnRadioTitle != radioStreamTitle);

  if (stateChanged) {
    radioScreenNeedsFullRedraw = false;
    lastDrawnRadioIdx = currentRadioIndex;
    lastDrawnRadioVol = radioVolume;
    lastDrawnRadioPlaying = isRadioPlaying;
    lastDrawnRadioTitle = radioStreamTitle;

    tft.fillScreen(C_BG);
    uint16_t ringCol = isRadioPlaying ? C_GREEN : C_CYAN;
    tft.drawCircle(120, 120, 118, ringCol);
    tft.drawCircle(120, 120, 116, ringCol);

    u8g2.begin(tft);
    u8g2.setFontMode(1);
    u8g2.setFont(u8g2_font_10x20_t_cyrillic);

    // Номер станции сверху
    char numBuf[16];
    snprintf(numBuf, sizeof(numBuf), "ВОЛНА %d/%d", currentRadioIndex + 1, TOTAL_RADIO_STATIONS);
    u8g2.setForegroundColor(ringCol);
    int nw = u8g2.getUTF8Width(numBuf);
    u8g2.setCursor((240 - nw) / 2, 42);
    u8g2.print(numBuf);

    // Крупное название радиостанции по центру
    String stName = String(FPSTR(radioStationNames[currentRadioIndex]));
    u8g2.setForegroundColor(C_WHITE);
    int sw = u8g2.getUTF8Width(stName.c_str());
    u8g2.setCursor(max(14, (240 - sw) / 2), 82);
    u8g2.print(stName);

    // Статус / название трека
    String trackShort = radioStreamTitle.isEmpty() ? "1 тап — старт" : radioStreamTitle;
    if (trackShort.length() > 21) trackShort = trackShort.substring(0, 21);
    u8g2.setForegroundColor(isRadioPlaying ? C_YELLOW : C_LIGHT);
    int tw = u8g2.getUTF8Width(trackShort.c_str());
    u8g2.setCursor(max(14, (240 - tw) / 2), 112);
    u8g2.print(trackShort);

    // Шкала громкости
    tft.drawRoundRect(46, 174, 148, 14, 6, C_GRAY);
    int vW = map(constrain(radioVolume, 0, 21), 0, 21, 0, 144);
    if (vW > 2) tft.fillRoundRect(48, 176, vW, 10, 4, C_GREEN);

    char vBuf[20];
    snprintf(vBuf, sizeof(vBuf), "Громкость: %d", radioVolume);
    u8g2.setForegroundColor(C_CYAN);
    int vw = u8g2.getUTF8Width(vBuf);
    u8g2.setCursor((240 - vw) / 2, 210);
    u8g2.print(vBuf);
  }

  // Лёгкий 8-полосный эквалайзер в центре (обновляется плавно без перерисовки всего экрана)
  static unsigned long lastEqDraw = 0;
  unsigned long now = millis();
  if (now - lastEqDraw >= 90UL) {
    lastEqDraw = now;
    uint16_t eqCols[4] = { C_GREEN, C_CYAN, C_YELLOW, C_PINK };
    for (int b = 0; b < 8; b++) {
      int bx = 56 + b * 17;
      int bh = 4;
      if (isRadioPlaying) {
        float w = fabs(sinf(now / 140.0f + b * 0.7f) * cosf(now / 210.0f - b * 0.4f));
        bh = 4 + (int)(w * 34.0f);
      }
      tft.fillRect(bx, 124, 11, 40 - bh, C_BG);
      tft.fillRoundRect(bx, 164 - bh, 11, bh, 2, isRadioPlaying ? eqCols[b % 4] : C_GRAY);
    }
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 11 ИЗ 16
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 12 ИЗ 16: ПОРТАЛ WI-FI (90 СЕК ТАЙМЕР) И АВТОПОДКЛЮЧЕНИЕ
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
  String proto = "http";
  proto += "://";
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
  tft.fillScreen(C_BG);
  tft.drawCircle(120, 120, 118, C_YELLOW);
  u8g2.begin(tft);
  u8g2.setFontMode(1);
  u8g2.setFont(u8g2_font_10x20_t_cyrillic);

  u8g2.setForegroundColor(C_CYAN);
  u8g2.setCursor(64, 42);
  u8g2.print("WI-FI SETUP");

  u8g2.setForegroundColor(C_YELLOW);
  u8g2.setCursor(50, 74);
  u8g2.print("KotBaton-Setup");

  u8g2.setForegroundColor(C_WHITE);
  u8g2.setCursor(54, 102);
  u8g2.print("Пароль: 12345678");

  u8g2.setForegroundColor(C_CYAN);
  u8g2.setCursor(65, 132);
  u8g2.print("192.168.4.1");

  tft.drawFastHLine(34, 146, 172, C_GRAY);

  u8g2.setForegroundColor(C_GREEN);
  if (WiFi.softAPgetStationNum() > 0) {
    u8g2.setCursor(32, 174);
    u8g2.print("Телефон подключен");
  } else {
    char buf[28];
    snprintf(buf, sizeof(buf), "Офлайн через: %d с", secLeft);
    int bw = u8g2.getUTF8Width(buf);
    u8g2.setCursor((240 - bw) / 2, 174);
    u8g2.print(buf);
  }

  u8g2.setForegroundColor(C_LIGHT);
  u8g2.setCursor(34, 200);
  u8g2.print("Тап — сразу в офлайн");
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
    server.send(400, "text/plain", "Выберите сеть из списка");
    return;
  }
  prefs.begin("kotv8", false);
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
      tft.fillScreen(C_BG);
      u8g2.begin(tft);
      u8g2.setFontMode(1);
      u8g2.setFont(u8g2_font_10x20_t_cyrillic);
      u8g2.setForegroundColor(C_CYAN);
      u8g2.setCursor(54, 126);
      u8g2.print("Подключаю Wi-Fi");
    }
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
    unsigned long st = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - st < 8500) delay(200);
    if (WiFi.status() == WL_CONNECTED) return true;
    WiFi.disconnect(true);
    delay(150);
  }

  if (!silentBackground) {
    tft.fillScreen(C_BG);
    u8g2.begin(tft);
    u8g2.setFontMode(1);
    u8g2.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2.setForegroundColor(C_YELLOW);
    u8g2.setCursor(56, 126);
    u8g2.print("Поиск сетей...");
  }
  int n = WiFi.scanNetworks();

  if (n <= 0) {
    isOfflineMode = true;
    WiFi.mode(WIFI_OFF);
    if (!silentBackground) {
      tft.fillScreen(C_BG);
      u8g2.begin(tft);
      u8g2.setFontMode(1);
      u8g2.setFont(u8g2_font_10x20_t_cyrillic);
      u8g2.setForegroundColor(C_ORANGE);
      u8g2.setCursor(52, 126);
      u8g2.print("Офлайн-режим");
      delay(900);
    }
    return false;
  }

  bool tested[32] = { false };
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
      tft.fillScreen(C_BG);
      u8g2.begin(tft);
      u8g2.setFontMode(1);
      u8g2.setFont(u8g2_font_10x20_t_cyrillic);
      u8g2.setForegroundColor(C_ORANGE);
      u8g2.setCursor(52, 126);
      u8g2.print("Офлайн-режим");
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

  tft.fillScreen(C_BG);
  tft.drawCircle(120, 120, 118, C_CYAN);
  tft.drawCircle(120, 120, 116, C_CYAN);

  u8g2.begin(tft);
  u8g2.setFontMode(1);
  u8g2.setFont(u8g2_font_10x20_t_cyrillic);

  u8g2.setForegroundColor(C_CYAN);
  u8g2.setCursor(66, 54);
  u8g2.print("ВЕБ-ПУЛЬТ");

  u8g2.setForegroundColor(C_WHITE);
  int xIp = max(24, (240 - u8g2.getUTF8Width(ipStr.c_str())) / 2);
  u8g2.setCursor(xIp, 98);
  u8g2.print(ipStr);

  u8g2.setForegroundColor(C_YELLOW);
  u8g2.setCursor(50, 134);
  u8g2.print("kotbaton.local");

  String ssidShort = WiFi.SSID();
  if (ssidShort.length() > 16) ssidShort = ssidShort.substring(0, 16);
  u8g2.setForegroundColor(C_LIGHT);
  int xs = max(24, (240 - u8g2.getUTF8Width(ssidShort.c_str())) / 2);
  u8g2.setCursor(xs, 174);
  u8g2.print(ssidShort);
}
// =========================================================================
// КОНЕЦ БЛОКА 12 ИЗ 16
// =========================================================================

// =========================================================================
// НАЧАЛО БЛОКА 13 ИЗ 17: ВЕБ-ПУЛЬТ С SVG МИНИ-ИКОНКАМИ — ВКЛАДКА 0 (РАДИО И ГЛАЗА)
// =========================================================================
const char WEB_PART1[] PROGMEM = R"rawliteral(<!DOCTYPE html><html lang='ru'><head>
<meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>Кот-Батон V8.0 Round</title><style>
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
button{background:#1b3354;color:#fff;border:1px solid #264673;padding:10px 6px;border-radius:9px;font-size:12px;font-weight:700;cursor:pointer;display:flex;align-items:center;justify-content:center;gap:6px;}
button:active{background:#0284c7;transform:scale(0.97);}
.accent{background:#0284c7;border-color:#38bdf8;}.tama{background:#059669;border-color:#10b981;}.mute{background:#b45309;border-color:#f59e0b;}.danger{background:#be123c;border-color:#f43f5e;}.purp{background:#7c3aed;border-color:#8b5cf6;}
.row{display:flex;gap:7px;margin-bottom:8px;align-items:center;}
input,select{flex:1;padding:9px 10px;border-radius:9px;border:1px solid #2b4c7e;background:#0f172a;color:#fff;font-size:14px;width:100%;}
.send-btn{width:100%;padding:11px;font-size:14px;margin-top:4px;}
.rad-box{margin-bottom:8px;padding:9px 10px;border-radius:9px;background:#0f172a;border:1px solid #1e3a5f;font-size:13px;color:#38bdf8;font-weight:600;min-height:36px;}
.st-txt{margin-top:6px;font-size:12px;color:#38bdf8;}
.ic{width:15px;height:15px;stroke:currentColor;fill:none;stroke-width:2;stroke-linecap:round;stroke-linejoin:round;flex-shrink:0;}
</style></head><body>

<div class="hdr">
  <h2><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><path d="M8 14s1.5 2 4 2 4-2 4-2"/><line x1="9" y1="9" x2="9.01" y2="9"/><line x1="15" y1="9" x2="15.01" y2="9"/></svg> Кот-Батон V8.0</h2>
  <span style="font-size:11px;color:#10b981;font-weight:700;">GC9A01 Round</span>
</div>

<div class="tabs">
  <div class="tab act" onclick="openTab(0,this)"><svg class="ic" viewBox="0 0 24 24"><path d="M4.9 19.1C1 15.2 1 8.8 4.9 4.9"/><circle cx="12" cy="12" r="2"/><path d="M19.1 4.9C23 8.8 23 15.1 19.1 19"/></svg>Радио и Глаза</div>
  <div class="tab" onclick="openTab(1,this)"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><polyline points="12 6 12 12 16 14"/></svg>Экраны и Часы</div>
  <div class="tab" onclick="openTab(2,this)"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 0 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 0 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 0 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 0 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 0 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 0 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 0 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 0 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1Z"/></svg>Настройки</div>
</div>

<!-- ВКЛАДКА 0: РАДИО И ЖИВАЯ МОРДОЧКА -->
<div class="sec act" id="tab0">
  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><path d="M9 18V5l12-2v13"/><circle cx="6" cy="18" r="3"/><circle cx="18" cy="16" r="3"/></svg> Интернет-Радио (20 проверенных волн)</div>
  <div class="rad-box" id="radTrack">Эфир на паузе</div>
  <div class="row"><select id="radSel" onchange="cmd('rad_st='+this.value)">
    <option value="0">1. Европа Плюс</option>
    <option value="1">2. Русское Радио</option>
    <option value="2">3. Наше Радио</option>
    <option value="3">4. Ретро FM</option>
    <option value="4">5. Радио Шансон</option>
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
    <button onclick="cmd('rad_prev=1')"><svg class="ic" viewBox="0 0 24 24"><polygon points="19 20 9 12 19 4 19 20"/><line x1="5" y1="19" x2="5" y2="5"/></svg> Пред.</button>
    <button id="radBtn" class="tama" onclick="cmd('rad_tog=1')"><svg class="ic" viewBox="0 0 24 24"><polygon points="5 3 19 12 5 21 5 3"/></svg> Пуск / Стоп</button>
    <button onclick="cmd('rad_next=1')">След. <svg class="ic" viewBox="0 0 24 24"><polygon points="5 4 15 12 5 20 5 4"/><line x1="19" y1="5" x2="19" y2="19"/></svg></button>
  </div>
  <div class="row" style="margin-bottom:0;">
    <span style="font-size:12px;color:#94a3b8;">Громкость:</span>
    <input type="range" id="radVol" min="0" max="21" value="16" oninput="document.getElementById('rvVal').innerText=this.value" onchange="cmd('rad_vol='+this.value)">
    <span id="rvVal" style="font-size:12px;font-weight:700;width:22px;">16</span>
  </div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><path d="M20.84 4.61a5.5 5.5 0 0 0-7.78 0L12 5.67l-1.06-1.06a5.5 5.5 0 0 0-7.78 7.78l1.06 1.06L12 21.23l7.78-7.78 1.06-1.06a5.5 5.5 0 0 0 0-7.78z"/></svg> Живая мордочка (плавный морфинг 30 эмоций)</div>
  <button class="accent send-btn" style="margin-bottom:8px;" onclick="cmd('pet=1')"><svg class="ic" viewBox="0 0 24 24"><path d="M20.84 4.61a5.5 5.5 0 0 0-7.78 0L12 5.67l-1.06-1.06a5.5 5.5 0 0 0-7.78 7.78l1.06 1.06L12 21.23l7.78-7.78 1.06-1.06a5.5 5.5 0 0 0 0-7.78z"/></svg> Погладить питомца</button>
  <div class="grid">
    <button class="tama" onclick="cmd('em_grp=0')"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><line x1="8" y1="15" x2="16" y2="15"/></svg> Спокойствие</button>
    <button class="tama" onclick="cmd('em_grp=1')"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><path d="M8 14s1.5 2 4 2 4-2 4-2"/></svg> Радость</button>
    <button class="purp" onclick="cmd('em_grp=2')"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><circle cx="12" cy="15" r="2"/></svg> Удивление</button>
    <button onclick="cmd('em_grp=3')"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><path d="M16 16s-1.5-2-4-2-4 2-4 2"/></svg> Грусть</button>
    <button class="mute" onclick="cmd('em_grp=4')"><svg class="ic" viewBox="0 0 24 24"><path d="M10.29 3.86L1.82 18a2 2 0 0 0 1.71 3h16.94a2 2 0 0 0 1.71-3L13.71 3.86a2 2 0 0 0-3.42 0z"/></svg> Хитрость</button>
    <button class="purp" onclick="cmd('em_grp=5')"><svg class="ic" viewBox="0 0 24 24"><path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"/></svg> Сон / Зевок</button>
  </div></div>
</div>)rawliteral";
// =========================================================================
// КОНЕЦ БЛОКА 13 ИЗ 17
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 14 ИЗ 17: ВЕБ-ПУЛЬТ С SVG МИНИ-ИКОНКАМИ — ВКЛАДКИ 1 И 2
// =========================================================================
const char WEB_PART2[] PROGMEM = R"rawliteral(
<!-- ВКЛАДКА 1: ЭКРАНЫ, ИНФО-ХАБ И ЦИФЕРБЛАТЫ -->
<div class="sec" id="tab1">
  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="7"/><rect x="14" y="3" width="7" height="7"/><rect x="14" y="14" width="7" height="7"/><rect x="3" y="14" width="7" height="7"/></svg> Главные экраны</div>
  <div class="grid">
    <button class="accent" onclick="cmd('page=0')"><svg class="ic" viewBox="0 0 24 24"><path d="M3 9l9-7 9 7v11a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z"/></svg> 0. Мордочка</button>
    <button class="tama" onclick="cmd('page=1')"><svg class="ic" viewBox="0 0 24 24"><path d="M18 10h-1.26A8 8 0 1 0 9 20h9a5 5 0 0 0 0-10z"/></svg> 1. Инфо-хаб</button>
    <button class="purp" onclick="cmd('page=2')"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><polyline points="12 6 12 12 16 14"/></svg> 2. Циферблаты</button>
    <button class="tama" onclick="cmd('page=3')"><svg class="ic" viewBox="0 0 24 24"><path d="M9 18V5l12-2v13"/></svg> 3. Радио</button>
  </div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="5"/><line x1="12" y1="1" x2="12" y2="3"/><line x1="12" y1="21" x2="12" y2="23"/></svg> Вкладки Инфо-хаба (Экран 1)</div>
  <div class="grid">
    <button onclick="cmd('sub=0')"><svg class="ic" viewBox="0 0 24 24"><path d="M17.5 19H9a7 7 0 1 1 6.71-9h1.79a4.5 4.5 0 1 1 0 9Z"/></svg> Погода сейчас</button>
    <button onclick="cmd('sub=1')"><svg class="ic" viewBox="0 0 24 24"><rect x="3" y="4" width="18" height="18" rx="2"/><line x1="16" y1="2" x2="16" y2="6"/><line x1="8" y1="2" x2="8" y2="6"/></svg> Прогноз 3 дня</button>
    <button onclick="cmd('sub=2')"><svg class="ic" viewBox="0 0 24 24"><path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"/></svg> Фаза Луны</button>
    <button onclick="cmd('sub=3')"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="5"/><line x1="12" y1="1" x2="12" y2="3"/><line x1="4.22" y1="4.22" x2="5.64" y2="5.64"/></svg> Длина дня</button>
  </div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><polyline points="12 6 12 12 16 14"/></svg> Стили циферблатов (Экран 2)</div>
  <div class="grid">
    <button onclick="cmd('wf=0')">Хронограф</button>
    <button onclick="cmd('wf=1')">Неон-кольца</button>
    <button onclick="cmd('wf=2')">Кибер-цифры</button>
    <button onclick="cmd('wf=3')">Космо-орбита</button>
    <button onclick="cmd('wf=4')">Лампы Никси</button>
    <button onclick="cmd('wf=5')">Авиагоризонт</button>
    <button onclick="cmd('wf=6')">Бинарные</button>
    <button onclick="cmd('wf=7')">Дзен-волна</button>
  </div>
  <button class="accent send-btn" style="margin-top:8px;" onclick="cmd('wf_rnd=1')"><svg class="ic" viewBox="0 0 24 24"><polyline points="16 3 21 3 21 8"/><line x1="4" y1="20" x2="21" y2="3"/><polyline points="21 16 21 21 16 21"/><line x1="15" y1="15" x2="21" y2="21"/></svg> Случайный циферблат (без повтора)</button></div>
</div>

<!-- ВКЛАДКА 2: НАСТРОЙКИ -->
<div class="sec" id="tab2">
  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"/><path d="M19.07 4.93a10 10 0 0 1 0 14.14"/></svg> Звуки эмоций, яркость и тач</div>
  <div class="grid">
    <button id="emMuteBtn" class="tama" onclick="toggleEmMute()"><svg class="ic" viewBox="0 0 24 24"><polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"/><path d="M15.54 8.46a5 5 0 0 1 0 7.07"/></svg> Звуки эмоций</button>
    <button class="accent" onclick="cmd('bright=1')"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="5"/><line x1="12" y1="1" x2="12" y2="3"/><line x1="12" y1="21" x2="12" y2="23"/></svg> Яркость экрана</button>
    <button id="touchBtn" class="tama" onclick="toggleTouch()"><svg class="ic" viewBox="0 0 24 24"><path d="M18 11V6a2 2 0 0 0-2-2v0a2 2 0 0 0-2 2v0"/><path d="M14 10V4a2 2 0 0 0-2-2v0a2 2 0 0 0-2 2v2"/><path d="M10 10.5V6a2 2 0 0 0-2-2v0a2 2 0 0 0-2 2v8"/></svg> Тач-кнопка</button>
    <button onclick="cmd('wth_upd=1')"><svg class="ic" viewBox="0 0 24 24"><polyline points="23 4 23 10 17 10"/><path d="M20.49 15a9 9 0 1 1-2.12-9.36L23 10"/></svg> Обновить погоду</button>
  </div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><line x1="2" y1="12" x2="22" y2="12"/></svg> Город и часовой пояс</div>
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
  <button class="tama send-btn" onclick="saveCity()"><svg class="ic" viewBox="0 0 24 24"><polyline points="20 6 9 17 4 12"/></svg> Применить город</button>
  <div id="cityStatus" class="st-txt"></div></div>

  <div class="card"><div class="title"><svg class="ic" viewBox="0 0 24 24"><path d="M5 12.55a11 11 0 0 1 14.08 0"/><path d="M8.53 16.11a6 6 0 0 1 6.95 0"/><line x1="12" y1="20" x2="12.01" y2="20"/></svg> Настройка Wi-Fi</div>
  <div class="row"><select id="wifiScanSel" onchange="if(this.value)document.getElementById('wifiSsidIn').value=this.value;"><option value="">-- Нажмите «Найти» --</option></select>
  <button class="tama" style="width:auto;padding:0 12px" onclick="scanWifi()"><svg class="ic" viewBox="0 0 24 24"><circle cx="11" cy="11" r="8"/><line x1="21" y1="21" x2="16.65" y2="16.65"/></svg> Найти</button></div>
  <div class="row"><input id="wifiSsidIn" placeholder="Или введите имя сети Wi-Fi"></div>
  <div class="row"><input id="wifiPassIn" type="text" placeholder="Пароль от Wi-Fi"></div>
  <button class="accent send-btn" onclick="saveWifi()">Сохранить Wi-Fi и перезагрузить</button>
  <div id="wifiStatus" class="st-txt"></div>
  <button class="danger send-btn" style="margin-top:8px" onclick="resetWifi()">Сбросить Wi-Fi</button></div>
</div>

<script>
const openTab=(i,el)=>{document.querySelectorAll('.tab').forEach(x=>x.classList.remove('act'));document.querySelectorAll('.sec').forEach(x=>x.classList.remove('act'));el.classList.add('act');document.getElementById('tab'+i).classList.add('act');};
const cmd=(q)=>{fetch('/cmd?'+q+'&t='+Date.now(),{cache:'no-store'}).catch(()=>{});};
const pickPreset=()=>{let v=document.getElementById('cityPreset').value;if(!v)return;let p=v.split('|');document.getElementById('cityIn').value=p[0];document.getElementById('tzIn').value=p[1];};
const saveCity=async()=>{let c=document.getElementById('cityIn').value.trim();let z=document.getElementById('tzIn').value.trim();if(!c)return;document.getElementById('cityStatus').innerText='Обновляю...';let r=await fetch('/savecity?city='+encodeURIComponent(c)+'&tz='+encodeURIComponent(z),{cache:'no-store'});document.getElementById('cityStatus').innerText=await r.text();};
const toggleEmMute=async()=>{let r=await(await fetch('/cmd?em_mute=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('emMuteBtn');b.innerText=(r==='MUTED')?'Звуки эмоций: ВЫКЛ':'Звуки эмоций: ВКЛ';b.className=(r==='MUTED')?'mute':'tama';};
const toggleTouch=async()=>{let r=await(await fetch('/cmd?touch=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('touchBtn');b.innerText=(r==='LOCKED')?'Тач: ВЫКЛ':'Тач: ВКЛ';b.className=(r==='LOCKED')?'mute':'tama';};
const scanWifi=async()=>{let sel=document.getElementById('wifiScanSel');document.getElementById('wifiStatus').innerText='Сканирую сети...';try{let r=await(await fetch('/scanwifi?t='+Date.now(),{cache:'no-store'})).text();sel.innerHTML=r;document.getElementById('wifiStatus').innerText='Выберите сеть из списка';}catch(e){document.getElementById('wifiStatus').innerText='Ошибка поиска';}};
const saveWifi=async()=>{let s=document.getElementById('wifiSsidIn').value.trim();let p=document.getElementById('wifiPassIn').value;if(!s)return;document.getElementById('wifiStatus').innerText='Сохранено! Перезагрузка...';try{await fetch('/savewifi?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(p),{cache:'no-store'});}catch(e){}};
const resetWifi=()=>{if(confirm('Сбросить Wi-Fi?'))fetch('/cmd?resetwifi=1',{cache:'no-store'});};
setInterval(async()=>{try{let d=await(await fetch('/status?t='+Date.now(),{cache:'no-store'})).json();document.getElementById('radSel').value=d.rad_st;document.getElementById('radVol').value=d.rad_vol;document.getElementById('rvVal').innerText=d.rad_vol;let rb=document.getElementById('radBtn');rb.innerText=d.rad_play?'Стоп':'Пуск';rb.className=d.rad_play?'mute':'tama';document.getElementById('radTrack').innerText=d.rad_play?(d.rad_title||'Эфир подключен...'):'Эфир на паузе';let eb=document.getElementById('emMuteBtn');eb.innerText=d.em_muted?'Звуки эмоций: ВЫКЛ':'Звуки эмоций: ВКЛ';eb.className=d.em_muted?'mute':'tama';}catch(e){}},3000);
</script></body></html>)rawliteral";
// =========================================================================
// КОНЕЦ БЛОКА 14 ИЗ 17
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 15 ИЗ 17: API-ОБРАБОТЧИКИ ВЕБ-ПУЛЬТА И МАРШРУТЫ СЕРВЕРА
// =========================================================================
unsigned long lastUserInteraction = 0;

void handleAppPage() {
  size_t totalLen = strlen_P(WEB_PART1) + strlen_P(WEB_PART2);
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Connection", "close");
  server.setContentLength(totalLen);
  server.send(200, "text/html; charset=utf-8", "");
  server.sendContent_P(WEB_PART1);
  server.sendContent_P(WEB_PART2);
}

void triggerGroupEmotion(int grp) {
  int idx = 0;
  if (grp == 0)      idx = random(0, 4);    // Спокойствие
  else if (grp == 1) idx = random(6, 12);   // Радость / Нежность
  else if (grp == 2) idx = random(12, 18);  // Удивление / Любопытство
  else if (grp == 3) idx = random(18, 23);  // Грусть / Обида
  else if (grp == 4) idx = random(23, 28);  // Хитрость / Подозрительность
  else               idx = (random(0, 2) == 0) ? 5 : 21; // Сон или сладкий зевок
  setNextEmotion(idx, true, 1800UL);
}

void handleWebCmd() {
  unsigned long now = millis();
  lastUserInteraction = now;
  isAsleep = false;
  server.sendHeader("Connection", "close");

  // 1. Управление Интернет-Радио
  if (server.hasArg("rad_st")) {
    int st = constrain(server.arg("rad_st").toInt(), 0, TOTAL_RADIO_STATIONS - 1);
    currentPage = 3;
    savePreferences();
    startWebRadio(st);
  }
  if (server.hasArg("rad_tog")) {
    if (isRadioPlaying) {
      stopWebRadio();
    } else {
      currentPage = 3;
      startWebRadio(currentRadioIndex);
    }
  }
  if (server.hasArg("rad_next")) {
    currentPage = 3;
    nextRadioStation();
  }
  if (server.hasArg("rad_prev")) {
    currentPage = 3;
    prevRadioStation();
  }
  if (server.hasArg("rad_vol")) {
    setRadioVolume(server.arg("rad_vol").toInt());
    savePreferences();
  }

  // 2. Управление живой мордочкой и звуками эмоций
  if (server.hasArg("pet")) {
    if (isRadioPlaying) stopWebRadio();
    currentPage = 0;
    int happyPool[] = { 1, 6, 7, 8, 9, 10, 11, 16, 28, 29 };
    setNextEmotion(happyPool[random(0, 10)], true, 1600UL);
  }
  if (server.hasArg("em_grp")) {
    if (isRadioPlaying) stopWebRadio();
    currentPage = 0;
    triggerGroupEmotion(server.arg("em_grp").toInt());
  }
  if (server.hasArg("em_mute")) {
    emotionSoundMuted = !emotionSoundMuted;
    savePreferences();
    if (!emotionSoundMuted && !isRadioPlaying && !isSilentNightTime()) {
      playEmotionVoice(1);
    }
    server.send(200, "text/plain", emotionSoundMuted ? "MUTED" : "UNMUTED");
    return;
  }

  // 3. Переключение главных экранов, вкладок Инфо-хаба и циферблатов
  if (server.hasArg("page")) {
    int p = server.arg("page").toInt();
    if (p >= 0 && p < TOTAL_PAGES) {
      if (p != 3 && isRadioPlaying) stopWebRadio();
      currentPage = p;
      if (currentPage == 3) radioScreenNeedsFullRedraw = true;
    }
  }
  if (server.hasArg("sub")) {
    if (isRadioPlaying) stopWebRadio();
    currentPage = 1;
    infoSubPage = constrain(server.arg("sub").toInt(), 0, 3);
  }
  if (server.hasArg("wf")) {
    if (isRadioPlaying) stopWebRadio();
    currentPage = 2;
    activeWatchface = constrain(server.arg("wf").toInt(), 0, TOTAL_WATCHFACES - 1);
    watchfaceSwitchTime = now;
  }
  if (server.hasArg("wf_rnd")) {
    if (isRadioPlaying) stopWebRadio();
    currentPage = 2;
    activeWatchface = getNextUniqueWatchface();
  }

  // 4. Яркость, тач-кнопка, обновление погоды и сброс Wi-Fi
  if (server.hasArg("bright")) {
    setScreenBrightness(!highBrightness);
  }
  if (server.hasArg("touch")) {
    touchLocked = !touchLocked;
    server.send(200, "text/plain", touchLocked ? "LOCKED" : "UNLOCKED");
    return;
  }
  if (server.hasArg("wth_upd")) {
    if (!isRadioPlaying) {
      getWeatherAndForecast();
      lastWeatherUpdate = now;
      currentPage = 1;
      infoSubPage = 0;
    }
  }
  if (server.hasArg("resetwifi")) {
    prefs.begin("kotv8", false);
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
  obj["rad_play"]  = isRadioPlaying;
  obj["rad_st"]    = currentRadioIndex;
  obj["rad_vol"]   = radioVolume;
  obj["rad_title"] = getSafeStreamTitle();
  obj["em_muted"]  = emotionSoundMuted;
  server.send(200, "application/json", JSON.stringify(obj));
}

void handleSaveCity() {
  server.sendHeader("Connection", "close");
  String newCity = server.hasArg("city") ? server.arg("city") : "";
  String newTz   = server.hasArg("tz")   ? server.arg("tz")   : "";
  newCity.trim();
  newTz.trim();

  if (newCity.length() > 0) {
    cityName = newCity;
    if (newTz.length() > 0) tzString = newTz;
    cachedCoordsCity = "";
    prefs.begin("kotv8", false);
    prefs.putString("city", cityName);
    prefs.putString("tz", tzString);
    prefs.end();

    setenv("TZ", tzString.c_str(), 1);
    tzset();

    if (!isRadioPlaying) {
      getWeatherAndForecast();
      lastWeatherUpdate = millis();
      currentPage = 1;
      infoSubPage = 0;
    }
    server.send(200, "text/plain; charset=utf-8", "Город: " + cityName + " (" + tzString + ")");
  } else {
    server.send(400, "text/plain; charset=utf-8", "Пустой город");
  }
}

void handleScanWifi() {
  server.sendHeader("Connection", "close");
  if (isRadioPlaying) {
    server.send(200, "text/html; charset=utf-8", "<option value=''>-- Остановите радио для поиска --</option>");
    return;
  }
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
    prefs.begin("kotv8", false);
    prefs.putString("wifi_ssid", s);
    prefs.putString("wifi_pass", p);
    prefs.end();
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
  server.on("/status", HTTP_GET, handleWebStatus);
  server.on("/savecity", HTTP_GET, handleSaveCity);
  server.on("/scanwifi", HTTP_GET, handleScanWifi);
  server.on("/savewifi", HTTP_GET, handleSaveWifi);
  server.begin();
}
// =========================================================================
// КОНЕЦ БЛОКА 15 ИЗ 17
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 16 ИЗ 17: ЛОГИКА СЕНСОРНОЙ КНОПКИ TTP223 (ТАПЫ И УДЕРЖАНИЯ)
// =========================================================================
bool lastTouchState = false;
unsigned long touchDownTime = 0;
unsigned long lastTapReleaseTime = 0;
int tapCount = 0;
bool showingWebAddress = false;
unsigned long webAddressShownTime = 0;

void handleSingleTapAction() {
  if (showingWebAddress) {
    showingWebAddress = false;
    return;
  }

  if (currentPage == 0) {
    // Поглаживание живой мордочки -> плавный переход в тёплую/игривую эмоцию
    int happyPool[] = { 1, 6, 7, 8, 9, 10, 11, 16, 28, 29 };
    setNextEmotion(happyPool[random(0, 10)], true, 1700UL);
  } else if (currentPage == 1) {
    // Переключение 4 подэкранов Инфо-хаба (Погода -> Прогноз 3 дня -> Луна -> Длина дня)
    infoSubPage = (infoSubPage + 1) % 4;
  } else if (currentPage == 2) {
    // Мгновенная смена умного циферблата без повторов
    activeWatchface = getNextUniqueWatchface();
  } else if (currentPage == 3) {
    // На экране Радио: старт эфира или следующая волна (1..20)
    if (!isRadioPlaying && getSafeStreamTitle().length() == 0) {
      startWebRadio(currentRadioIndex);
    } else {
      nextRadioStation();
    }
  }
}

void handleDoubleTapAction() {
  if (currentPage == 3) {
    // На Радио: Пауза / Возобновление эфира
    if (isRadioPlaying) stopWebRadio();
    else startWebRadio(currentRadioIndex);
  } else if (currentPage == 1 && infoSubPage <= 1) {
    // На вкладках Погоды: принудительное обновление данных из интернета
    getWeatherAndForecast();
    lastWeatherUpdate = millis();
  } else {
    // На остальных экранах: переключение дневной / ночной яркости
    setScreenBrightness(!highBrightness);
  }
}

void handleTripleTapAction() {
  if (currentPage == 3) {
    // На Радио: циклическая регулировка громкости (8 -> 14 -> 20)
    int nextVol = (radioVolume < 11) ? 14 : ((radioVolume < 18) ? 20 : 8);
    setRadioVolume(nextVol);
    savePreferences();
  } else {
    // Возврат на главный экран к живой мордочке
    currentPage = 0;
    setNextEmotion(getNextUniqueEmotionIdx(isSilentNightTime()), false, 1800UL);
  }
}

void handleTouchButton() {
  if (touchLocked) {
    tapCount = 0;
    return;
  }

  unsigned long now = millis();
  static bool idleLevelKnown = false;
  static int idleLevel = LOW;
  static unsigned long lastDebounceTime = 0;
  static bool prevStableState = false;
  static bool isSuperLongHandled = false;

  int rawRead = digitalRead(TOUCH_PIN);
  if (!idleLevelKnown) {
    idleLevel = rawRead;
    idleLevelKnown = true;
  }

  bool rawPressed = (rawRead != idleLevel);
  if (rawPressed != lastTouchState) {
    lastDebounceTime = now;
    lastTouchState = rawPressed;
  }
  if ((now - lastDebounceTime) < 45UL) return;

  bool pinState = rawPressed;
  if (pinState && !prevStableState) {
    touchDownTime = now;
    isSuperLongHandled = false;
  }

  // Удержание 4.0 сек -> показать IP-адрес и kotbaton.local
  if (pinState && !isSuperLongHandled && (now - touchDownTime >= 4000UL)) {
    isSuperLongHandled = true;
    tapCount = 0;
    lastUserInteraction = now;
    isAsleep = false;
    showingWebAddress = true;
    webAddressShownTime = now;
    showWebAppAddressScreen();
  }

  if (!pinState && prevStableState) {
    unsigned long holdDuration = now - touchDownTime;

    // Удержание 0.8 сек -> переключение на следующий главный экран (0..3)
    if (!isSuperLongHandled && holdDuration >= 800UL) {
      tapCount = 0;
      lastUserInteraction = now;

      if (showingWebAddress) {
        showingWebAddress = false;
      } else if (isAsleep) {
        isAsleep = false;
        currentPage = isRadioPlaying ? 3 : 0;
        if (currentPage == 3) radioScreenNeedsFullRedraw = true;
      } else {
        int nextPage = (currentPage + 1) % TOTAL_PAGES;
        // Если уходим с экрана Радио на другой экран — останавливаем радио для освобождения RAM
        if (currentPage == 3 && nextPage != 3 && isRadioPlaying) {
          stopWebRadio();
        }
        currentPage = nextPage;
        infoSubPage = 0;
        if (currentPage == 2) activeWatchface = getNextUniqueWatchface();
        if (currentPage == 3) radioScreenNeedsFullRedraw = true;
      }
    } else if (!isSuperLongHandled && holdDuration >= 45UL) {
      tapCount++;
      lastTapReleaseTime = now;
      lastUserInteraction = now;
    }
  }

  if (tapCount > 0 && !pinState && (now - lastTapReleaseTime > 380UL)) {
    int count = tapCount;
    tapCount = 0;

    // 4 тапа с любого экрана -> быстрый вход в Радио или его полная остановка
    if (count == 4) {
      isAsleep = false;
      showingWebAddress = false;
      if (currentPage == 3 && isRadioPlaying) {
        stopWebRadio();
      } else {
        currentPage = 3;
        radioScreenNeedsFullRedraw = true;
        if (!isRadioPlaying) startWebRadio(currentRadioIndex);
      }
      prevStableState = pinState;
      return;
    }

    // Выход из ночного/часового скринсейвера по тапу
    if (isAsleep) {
      isAsleep = false;
      currentPage = isRadioPlaying ? 3 : 0;
      if (currentPage == 3) radioScreenNeedsFullRedraw = true;
      else setNextEmotion(getNextUniqueEmotionIdx(isSilentNightTime()), false, 1800UL);
      prevStableState = pinState;
      return;
    }

    if (count == 1)      handleSingleTapAction();
    else if (count == 2) handleDoubleTapAction();
    else                 handleTripleTapAction();
  }

  prevStableState = pinState;
}
// =========================================================================
// КОНЕЦ БЛОКА 16 ИЗ 17
// =========================================================================
// =========================================================================
// НАЧАЛО БЛОКА 17 ИЗ 17: ИНИЦИАЛИЗАЦИЯ SETUP() И ГЛАВНЫЙ ЦИКЛ LOOP()
// =========================================================================
void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());
  pinMode(TOUCH_PIN, INPUT);

  // 1. Настройка ШИМ подсветки круглого дисплея GC9A01 (BLK = GPIO 5)
  pinMode(TFT_BLK, OUTPUT);
  digitalWrite(TFT_BLK, HIGH);
  ledcSetup(2, 5000, 8);
  ledcAttachPin(TFT_BLK, 2);
  setScreenBrightness(true);

  // 2. Инициализация шины SPI и дисплея GC9A01 1.28" (240x240)
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.begin();
  tft.setRotation(0); // При необходимости разворота поменяйте на 2
  tft.fillScreen(C_BG);

  loadPreferences();

  // 3. Запуск живой мордочки в базовом спокойном состоянии
  curFace = emotions[0];
  startFace = emotions[0];
  targetFace = emotions[0];
  nextEmotionTime = millis() + 12000UL;
  activeWatchface = getNextUniqueWatchface();

  renderFaceFrame();
  pushFrame();

  // 4. Подключение к Wi-Fi (сохранённая сеть -> открытые -> портал KotBaton-Setup)
  if (smartConnectWiFi(false)) {
    WiFi.hostname("kotbaton");
    configTime(0, 0, "ntp1.vniiftri.ru", "ntp.msk-ix.ru", "ru.pool.ntp.org");
    setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
    tzset();
    MDNS.begin("kotbaton");
    setupWebServerRoutes();

    // Показываем IP-адрес и kotbaton.local на 3 секунды при старте
    showWebAppAddressScreen();
    delay(3000);

    // Первый запрос погоды и возврат к мордочке
    getWeatherAndForecast();
    lastWeatherUpdate = millis();
    renderFaceFrame();
    pushFrame();
  }

  lastUserInteraction = millis();
}

void loop() {
  unsigned long now = millis();

  // 1. ПРИОРИТЕТНОЕ ОБСЛУЖИВАНИЕ ИНТЕРНЕТ-РАДИО (без задержек и тяжёлых задач)
  if (isRadioPlaying && audioPtr != nullptr) {
    audioPtr->loop();
    handleTouchButton();
    if (!isOfflineMode && WiFi.status() == WL_CONNECTED) {
      server.handleClient();
    }
    if (currentPage == 3) {
      drawRadioDirectScreen();
    }
    yield();
    return;
  }

  // 2. Фоновая попытка переподключения к домашней Wi-Fi раз в 10 минут (в офлайне)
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
      getWeatherAndForecast();
      lastWeatherUpdate = millis();
    }
  }

  // 3. Обслуживание веб-пульта или портала настройки Wi-Fi (90 сек таймер)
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
      else if (millis() - portalPressStart > 600UL) portalTapExit = true;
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
      lastUserInteraction = millis();
    }
    delay(5);
    return;
  }

  // 4. Опрос сенсорной кнопки TTP223
  handleTouchButton();

  if (showingWebAddress) {
    if (millis() - webAddressShownTime > 4000UL) {
      showingWebAddress = false;
      if (currentPage == 3) radioScreenNeedsFullRedraw = true;
    } else {
      delay(15);
      return;
    }
  }

  // 5. Автоматический ночной режим строго с 21:30 до 07:00
  static int lastNightState = -1;
  bool nightNow = isSilentNightTime();
  int curNightState = nightNow ? 1 : 0;
  if (curNightState != lastNightState) {
    lastNightState = curNightState;
    setScreenBrightness(!nightNow); // Ночью яркость снижается, утром восстанавливается
    if (nightNow) {
      setNextEmotion(5, false, 2400UL); // Плавный переход в сонный покой
    } else {
      setNextEmotion(1, false, 2000UL); // Утреннее пробуждение
    }
  }

  // 6. Фоновое обновление погоды раз в 30 минут (когда радио выключено)
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED && (now - lastWeatherUpdate > 1800000UL)) {
    lastWeatherUpdate = now;
    getWeatherAndForecast();
  }

  // 7. Автовозврат с временных экранов и авто-переход в скринсейвер циферблатов
  unsigned long idleElapsed = (now >= lastUserInteraction) ? (now - lastUserInteraction) : 0;

  // Возврат с Инфо-хаба или остановленного Радио на Живую мордочку через 40 сек простоя
  if (!isAsleep && currentPage != 0 && currentPage != 2 && idleElapsed > 40000UL) {
    currentPage = 0;
    infoSubPage = 0;
  }

  // Переход в скринсейвер умных циферблатов после 2.5 минут покоя
  if (!isAsleep && currentPage == 0 && idleElapsed > 150000UL) {
    isAsleep = true;
    activeWatchface = getNextUniqueWatchface();
  }

  // 8. Отрисовка активного экрана
  if (isAsleep) {
    drawWatchfacesPage(false);
    pushFrame();
    delay(35);
    return;
  }

  switch (currentPage) {
    case 0:
      // Медленная естественная смена эмоций раз в 18..34 сек
      if (now > nextEmotionTime) {
        int nextEm = getNextUniqueEmotionIdx(nightNow);
        setNextEmotion(nextEm, false, 2200UL);
      }
      renderFaceFrame();
      pushFrame();
      delay(20); // ~45-50 FPS для плавного морфинга
      break;

    case 1:
      drawInfoHubPage();
      pushFrame();
      delay(60);
      break;

    case 2:
      drawWatchfacesPage(false);
      pushFrame();
      delay(35);
      break;

    case 3:
      drawRadioDirectScreen();
      delay(30);
      break;

    default:
      currentPage = 0;
      break;
  }
}
// =========================================================================
// КОНЕЦ БЛОКА 17 ИЗ 17 — ВСЯ ПРОШИВКА V8.0 ROUND PRO СОБРАНА!
// =========================================================================
