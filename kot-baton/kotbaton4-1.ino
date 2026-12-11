/*
 * =========================================================================
 * ПРОЕКТ: Умный настольный робот-помощник «Кот-Батон» (V4.1 Ultra Merge)
 * =========================================================================
 * ПЛАТА:   ESP32-C3 SuperMini + плата расширения (с разъёмом АКБ)
 * ЭКРАН:   IPS TFT 1.3" 240x240, драйвер ST7789 (SPI без CS, штырями ВВЕРХ)
 *          Пины: SCL=4, SDA=6, DC=3, RST=10, BLK=5
 * ЗВУК:    Цифровой усилитель MAX98357A (I2S) + динамик 8 Ом 1 Вт (PH2.0)
 *          Пины: BCLK=0, LRC=1, DIN=20 (RX)
 * МИКРОФОН: MEMS INMP441 (I2S, реакция на хлопок + индикатор шума)
 *          Пины: SCK=0, WS=1, SD=21 (TX), L/R=GND
 * УПРАВЛЕНИЕ: Сенсорная кнопка TTP223 (GPIO 7) + Веб-пульт (kotbaton.local)
 *
 * 16 ЭКРАНОВ ПРОШИВКИ:
 *  0. Глаза и эмоции (7 характеров, 70 графических анимаций + пасхалки)
 *  1. Часы и дата + Мировое время (Москва / Токио)
 *  2. Погода + Метеостанция (давление, ветер) + Прогноз на 3 дня
 *  3. Чат и шутки от ИИ (Z.ai, GigaChat, DeepSeek, Qwen + 30 офлайн-шуток)
 *  4. Пиксель-арт ИИ (генерация по запросу + 16 встроенных рисунков)
 *  5. Игра «Камень — Ножницы — Бумага»
 *  6. Тамагочи (уровни XP, рыбка, клубок ниток, сон Zzz)
 *  7. Календарь на любой месяц с праздниками РФ
 *  8. Игральный кубик D6 (1–6)
 *  9. Монетка (Орёл / Решка)
 * 10. Кубики D12 / D20 + пасхалка «Печенька судьбы» (тройной тап)
 * 11. Курсы валют ЦБ РФ (USD, EUR, CNY)
 * 12. Фазы Луны (графический диск, освещённость, лунный день)
 * 13. «Какой сегодня день» (база праздников и событий на 366 дней)
 * 14. «Солнце и день» (восход, зенит, закат) + «Сумерки и фоточас»
 * 15. Системный монитор (Wi-Fi, IP, CPU °C, RAM, аптайм, шкала микрофона)
 * =========================================================================
 */

// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE (ESP32-C3 + TFT 1.3" 240x240 ST7789)
// ЧАСТЬ 1 ИЗ 16: БИБЛИОТЕКИ, ПИНЫ, БУФЕР ЭКРАНА И ПРОТОТИПЫ ФУНКЦИЙ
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
#include "driver/i2s.h"
#include "time.h"
#include <math.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

// Разрешение цветного экрана 1.3" IPS TFT
#define SCREEN_WIDTH  240
#define SCREEN_HEIGHT 240

// Распиновка дисплея ST7789 (установка штырями ВВЕРХ, rotation = 0)
#define TFT_SCLK   4   // Тактирование SPI (SCL)
#define TFT_MOSI   6   // Данные SPI (SDA)
#define TFT_DC     3   // Выбор данные/команда (DC)
#define TFT_RST    10  // Сброс дисплея (RST)
#define TFT_CS     -1  // Пин CS не используется
#define TFT_BLK    5   // Подсветка экрана (BLK, ШИМ-канал 0)

// Сенсорная кнопка TTP223
#define TOUCH_PIN  7

// Аудиосистема I2S (усилитель MAX98357A + микрофон INMP441 MEMS)
#define I2S_BCLK_PIN    0     // BCLK (MAX98357) + SCK (INMP441)
#define I2S_LRC_PIN     1     // LRC  (MAX98357) + WS  (INMP441)
#define I2S_DOUT_PIN    20    // DIN  (MAX98357, контакт RX на плате)
#define I2S_DIN_PIN     21    // SD   (INMP441, контакт TX на плате)
#define I2S_PORT        I2S_NUM_0
#define I2S_SAMPLE_RATE 16000

// Палитра цветов RGB565 для интерфейса
#define C_BG        0x0000 // Чёрный фон
#define C_WHITE     0xFFFF // Белый
#define C_CYAN      0x07FF // Голубой неон
#define C_EYE_CYAN  0x07FF // Голубой для глаз
#define C_EYE_GOLD  0xFEA0 // Золотой кошачий
#define C_BLUE      0x051F // Небесно-синий
#define C_YELLOW    0xFFE0 // Ярко-жёлтый
#define C_ORANGE    0xFD20 // Янтарно-оранжевый
#define C_GREEN     0x07E0 // Изумрудно-зелёный
#define C_PINK      0xF81F // Розовый
#define C_RED       0xF800 // Красный
#define C_PURPLE    0x781F // Фиолетовый
#define C_DARK_CARD 0x10A2 // Тёмная подложка карточек
#define C_GRAY      0x4228 // Тёмно-серый для рамок
#define C_LIGHT     0x9CD3 // Светло-серый для подписей

// Объекты дисплея, экранного буфера (115 КБ RAM) и веб-сервера
Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16 display(SCREEN_WIDTH, SCREEN_HEIGHT);
U8G2_FOR_ADAFRUIT_GFX u8g2_for_adafruit_gfx;
WebServer server(80);

// Вывод готового кадра из оперативной памяти на дисплей
void pushFrame() {
  tft.drawRGBBitmap(0, 0, display.getBuffer(), SCREEN_WIDTH, SCREEN_HEIGHT);
}

// Глобальные переменные состояния ИИ и сети
String aiThought = "Заряд 100%, мурчание в норме!";
String lastAiError = "";
unsigned long lastAiCallTime = 0;
bool isOfflineMode = false;
extern String tzString;

// Предварительные объявления функций (прототипы)
struct Eye;
void drawUltraProEye(Eye& e, bool isLeft);
void startRpsGame();
void drawAiThoughtPage();
void rollDiceD6();
void flipCoin();
void rollDicePoly(bool toggleType);
void showWebAppAddressScreen();
void fetchAiCatArt(String customSubject = "");
void setupWebServerRoutes();
int getNextUniqueSaver(int totalSavers);
bool smartConnectWiFi(bool silentBackground = false);

// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 2 ИЗ 16: БИТОВЫЕ ИКОНКИ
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

// Мини-иконки прогноза на 3 дня (16x16) и декоративные значки эмоций (8x8, 16x16)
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
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 3 ИЗ 16: I2S-ЗВУК И МЕЛОДИИ
// =========================================================================
bool soundMuted = false;     // Отключение звука из веб-пульта
bool micEnabled = true;      // Реакция на громкий хлопок с INMP441
int micNoiseLevel = 0;       // Текущий уровень шума в комнате (0..100%)
bool i2sReady = false;
unsigned long lastClapTime = 0;

// Проверка ночного тихого времени (с 21:30 до 06:30 по местному времени)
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

// Инициализация шины I2S для динамика MAX98357A и микрофона INMP441
void initI2SAudio() {
  pinMode(I2S_DIN_PIN, INPUT_PULLDOWN); // Защита от наводок, если микрофон отключен
  i2s_config_t i2s_cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX),
    .sample_rate = I2S_SAMPLE_RATE,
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
    .bck_io_num = I2S_BCLK_PIN,
    .ws_io_num = I2S_LRC_PIN,
    .data_out_num = I2S_DOUT_PIN,
    .data_in_num = I2S_DIN_PIN
  };
  if (i2s_driver_install(I2S_PORT, &i2s_cfg, 0, NULL) == ESP_OK) {
    i2s_set_pin(I2S_PORT, &pin_cfg);
    i2s_zero_dma_buffer(I2S_PORT);
    i2sReady = true;
  }
}

// Синтез мягкой синусоидальной ноты в MAX98357 (безопасная громкость для 8 Ом 1 Вт)
void playNote(int freq, int dur) {
  if (soundMuted || isSilentNightTime() || !i2sReady) return;
  if (freq <= 0) { delay(dur); return; }

  const int chunkSamples = 128;
  int16_t buf[chunkSamples];
  int totalSamples = (I2S_SAMPLE_RATE * dur) / 1000;
  float phase = 0.0f;
  float phaseStep = (2.0f * PI * (float)freq) / (float)I2S_SAMPLE_RATE;
  const float maxAmp = 7500.0f; // Оптимально для динамика 8 Ом 1 Вт без хрипа

  int generated = 0;
  while (generated < totalSamples) {
    int count = min(chunkSamples, totalSamples - generated);
    for (int i = 0; i < count; i++) {
      int pos = generated + i;
      float env = 1.0f;
      if (pos < 120) env = (float)pos / 120.0f;
      else if (totalSamples - pos < 160) env = (float)(totalSamples - pos) / 160.0f;
      buf[i] = (int16_t)(sinf(phase) * maxAmp * env);
      phase += phaseStep;
      if (phase >= 2.0f * PI) phase -= 2.0f * PI;
    }
    size_t written = 0;
    i2s_write(I2S_PORT, buf, count * sizeof(int16_t), &written, pdMS_TO_TICKS(50));
    generated += count;
  }
  i2s_zero_dma_buffer(I2S_PORT);
  delay((int)(dur * 0.12f));
}

// Набор из 9 мелодий и звуковых эффектов робота
void playHappySound()    { playNote(988, 70); playNote(1319, 220); }
void playLevelUpMelody() { int n[] = { 1319, 1568, 2637, 2093, 2349, 3136 }; for (int i = 0; i < 6; i++) playNote(n[i], 65); }
void playSecretMelody()  { int n[] = { 1568, 1480, 1245, 880, 831, 1319, 1661, 2093 }; for (int i = 0; i < 8; i++) playNote(n[i], 70); }
void playMusicMelody()   { int n[] = { 523, 659, 784, 1047, 784, 1047 }; for (int i = 0; i < 6; i++) playNote(n[i], 65); }
void playHourlyMelody()  { playNote(659, 150); playNote(523, 150); playNote(587, 150); playNote(392, 280); }
void playTapSound()      { playNote(850, 35); }
void playR2D2Sound()     { int n[] = { 1800, 2400, 1400, 2900, 1600, 2200, 3100 }; for (int i = 0; i < 7; i++) playNote(n[i], 45); }
void playBatmanMelody()  { int n[] = { 294, 294, 277, 277, 262, 262, 277, 277, 294 }; int d[] = { 90, 90, 90, 90, 90, 90, 90, 90, 240 }; for (int i = 0; i < 9; i++) playNote(n[i], d[i]); }
void playPiratesMelody() { int n[] = { 330, 392, 440, 440, 440, 494, 523, 523 }; int d[] = { 80, 80, 130, 130, 80, 80, 130, 180 }; for (int i = 0; i < 8; i++) playNote(n[i], d[i]); }
void playPacmanMelody()  { int n[] = { 494, 988, 740, 622, 988, 740, 622 }; int d[] = { 75, 75, 75, 75, 50, 90, 160 }; for (int i = 0; i < 7; i++) playNote(n[i], d[i]); }
void playTetrisMelody()  { int n[] = { 659, 494, 523, 587, 523, 494, 440 }; int d[] = { 130, 75, 75, 130, 75, 75, 160 }; for (int i = 0; i < 7; i++) playNote(n[i], d[i]); }

void playRandomMelody() {
  int r = random(0, 9);
  if (r == 0) playLevelUpMelody();
  else if (r == 1) playSecretMelody();
  else if (r == 2) playMusicMelody();
  else if (r == 3) playR2D2Sound();
  else if (r == 4) playBatmanMelody();
  else if (r == 5) playPiratesMelody();
  else if (r == 6) playPacmanMelody();
  else if (r == 7) playTetrisMelody();
  else playHappySound();
}

// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 4 ИЗ 16: ХАРАКТЕРЫ И МИКРОФОН
// =========================================================================
#define TOTAL_PAGES 16

int currentPage = 0, clockSubPage = 0, weatherSubPage = 0, sunSubPage = 0;
int tapCounter = 0, lastChimeHour = -1;
bool highBrightness = true, lastPinState = false, isLongPressHandled = false;
unsigned long lastTapTime = 0, pressStartTime = 0, lastRandomMood = 0;
const unsigned long LONG_PRESS_TIME = 800, DOUBLE_TAP_DELAY = 320;
const unsigned long AUTO_EYE_SHUFFLE_MS = 7000;

const unsigned long SCREENSAVER_IDLE_MS = 90000UL;
bool autoScreensaverActive = false;
int screensaverType = 0;
unsigned long lastScreensaverSwitch = 0;

// Коды всех 70 выражений глаз
#define MOOD_NORMAL         0
#define MOOD_HAPPY          1
#define MOOD_SURPRISED      2
#define MOOD_SLEEPY         3
#define MOOD_ANGRY          4
#define MOOD_SAD            5
#define MOOD_EXCITED        6
#define MOOD_LOVE           7
#define MOOD_SUSPICIOUS     8
#define MOOD_DEVIL          9
#define MOOD_CONFUSED       10
#define MOOD_DIZZY          11
#define MOOD_WINK           12
#define MOOD_COOL           13
#define MOOD_CRY            14
#define MOOD_HEART_EYES     15
#define MOOD_DEAD           16
#define MOOD_CYCLOPS        17
#define MOOD_UWU            22
#define MOOD_MONEY          23
#define MOOD_HAPPY_ARC      24
#define MOOD_ROBOT_SCAN     25
#define MOOD_HYPNO          26
#define MOOD_BLUSH_HAPPY    31
#define MOOD_MUSIC          32
#define MOOD_STAR_EYES      34
#define MOOD_SMUG           37
#define MOOD_TIRED          38
#define MOOD_VAMPIRE        39
#define MOOD_PRINCESS       40
#define MOOD_CAT_EYES       41
#define MOOD_FLOWER_EYES    42
#define MOOD_BUTTERFLY      43
#define MOOD_BOW_KAWAII     44
#define MOOD_SPARKLE_GIRLY  45
#define MOOD_CAT_PURR       46
#define MOOD_CAT_HUNGRY     47
#define MOOD_CAT_ANGRY      48
#define MOOD_CAT_SLEEP      49

#define MOOD_G_BIG_PUPIL    50
#define MOOD_G_SIDE_SMILE   51
#define MOOD_G_CURIOUS      52
#define MOOD_G_SHY_BLUSH    53
#define MOOD_G_CRAZY        54
#define MOOD_G_PARTY        55
#define MOOD_G_LAUGH_XD     56
#define MOOD_G_DANCE_BARS   57
#define MOOD_G_WINK_STAR    58
#define MOOD_G_GLARE_NARROW 59
#define MOOD_G_FIRE_EYES    60
#define MOOD_G_SKULL_CROSS  61
#define MOOD_G_ROLL_EYES    62
#define MOOD_G_HALF_DROOP   63
#define MOOD_G_MOON_DREAM   64
#define MOOD_G_YAWN_TEAR    65
#define MOOD_G_CLOUD_DREAM  66
#define MOOD_G_MATRIX_RAIN  67
#define MOOD_G_TARGET_LOCK  68
#define MOOD_G_RADAR_CIRCLE 69
#define MOOD_G_BATTERY_LOW  70
#define MOOD_G_LASER_BEAM   71
#define MOOD_G_DOUBLE_HEART 72
#define MOOD_G_LOVE_STRUCK  73
#define MOOD_G_KISS_WINK    74
#define MOOD_G_CAT_YARN     75
#define MOOD_G_CAT_NIGHT    76
#define MOOD_G_CAT_SHOCK    77
#define MOOD_G_CAT_LOVE     78
#define MOOD_G_CAT_WINK     79
#define MOOD_G_CAT_ROYAL    80

// 7 характеров робота (по умолчанию Кот-Батон)
#define CHAR_FRIENDLY 0
#define CHAR_JOKER    1
#define CHAR_GRUMPY   2
#define CHAR_SLEEPY   3
#define CHAR_CYBORG   4
#define CHAR_ROMANTIC 5
#define CHAR_CAT      6
#define TOTAL_CHARS   7

int robotCharacter = CHAR_CAT;
int currentMood = MOOD_CAT_EYES;
unsigned long lastUserInteraction = 0;
unsigned long charBannerUntil = 0;

// Набор из 10 уникальных выражений глаз для каждого из 7 характеров
const int CHAR_MOODS[TOTAL_CHARS][10] = {
  { MOOD_NORMAL, MOOD_HAPPY, MOOD_SURPRISED, MOOD_WINK, MOOD_BLUSH_HAPPY, MOOD_HAPPY_ARC, MOOD_G_BIG_PUPIL, MOOD_G_SIDE_SMILE, MOOD_G_CURIOUS, MOOD_G_SHY_BLUSH },
  { MOOD_EXCITED, MOOD_MUSIC, MOOD_STAR_EYES, MOOD_BOW_KAWAII, MOOD_SPARKLE_GIRLY, MOOD_G_CRAZY, MOOD_G_PARTY, MOOD_G_LAUGH_XD, MOOD_G_DANCE_BARS, MOOD_G_WINK_STAR },
  { MOOD_ANGRY, MOOD_SUSPICIOUS, MOOD_SMUG, MOOD_DEVIL, MOOD_VAMPIRE, MOOD_CONFUSED, MOOD_G_GLARE_NARROW, MOOD_G_FIRE_EYES, MOOD_G_SKULL_CROSS, MOOD_G_ROLL_EYES },
  { MOOD_SLEEPY, MOOD_TIRED, MOOD_SAD, MOOD_CRY, MOOD_DIZZY, MOOD_DEAD, MOOD_G_HALF_DROOP, MOOD_G_MOON_DREAM, MOOD_G_YAWN_TEAR, MOOD_G_CLOUD_DREAM },
  { MOOD_CYCLOPS, MOOD_COOL, MOOD_ROBOT_SCAN, MOOD_MONEY, MOOD_HYPNO, MOOD_G_MATRIX_RAIN, MOOD_G_TARGET_LOCK, MOOD_G_RADAR_CIRCLE, MOOD_G_BATTERY_LOW, MOOD_G_LASER_BEAM },
  { MOOD_LOVE, MOOD_HEART_EYES, MOOD_PRINCESS, MOOD_FLOWER_EYES, MOOD_BUTTERFLY, MOOD_UWU, MOOD_G_DOUBLE_HEART, MOOD_G_LOVE_STRUCK, MOOD_G_KISS_WINK, MOOD_G_CAT_ROYAL },
  { MOOD_CAT_EYES, MOOD_CAT_PURR, MOOD_CAT_HUNGRY, MOOD_CAT_ANGRY, MOOD_CAT_SLEEP, MOOD_G_CAT_YARN, MOOD_G_CAT_NIGHT, MOOD_G_CAT_SHOCK, MOOD_G_CAT_LOVE, MOOD_G_CAT_WINK }
};

int charMoodBag[10];
int charMoodBagPos = 99;
int lastShownCharMood = -1;
int charShownCount = 0;
bool charAllEyesShown = false;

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

int getNextCharacterMood() {
  if (charMoodBagPos >= 10) reshuffleCharacterBag();
  int nextM = charMoodBag[charMoodBagPos++];
  lastShownCharMood = nextM;
  charShownCount++;
  if (charShownCount >= 10) charAllEyesShown = true;
  return nextM;
}

void setRobotCharacter(int newChar) {
  robotCharacter = newChar % TOTAL_CHARS;
  charShownCount = 0;
  charAllEyesShown = false;
  charMoodBagPos = 99;
  currentMood = getNextCharacterMood();
}

// Неблокирующая проверка звука с микрофона INMP441
void processMicrophoneClap() {
  if (!i2sReady || !micEnabled || isSilentNightTime()) {
    micNoiseLevel = 0;
    return;
  }
  int16_t samples[64];
  size_t bytesRead = 0;
  i2s_read(I2S_PORT, samples, sizeof(samples), &bytesRead, 0);
  if (bytesRead == 0) return;

  int count = bytesRead / sizeof(int16_t);
  int32_t peak = 0;
  for (int i = 0; i < count; i++) {
    int32_t v = abs((int32_t)samples[i]);
    if (v > peak) peak = v;
  }
  micNoiseLevel = constrain(map(peak, 0, 18000, 0, 100), 0, 100);

  // Реакция на громкий хлопок (порог > 14000, защита от повтора 3.5 сек)
  unsigned long now = millis();
  if (peak > 14000 && (now - lastClapTime > 3500UL)) {
    lastClapTime = now;
    lastUserInteraction = now;
    if (autoScreensaverActive) {
      autoScreensaverActive = false;
      currentPage = 0;
    }
    currentPage = 0;
    currentMood = MOOD_SURPRISED;
    lastRandomMood = now;
    playHappySound();
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 5 ИЗ 16: ФИЗИКА ГЛАЗ И NVS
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

// Получение локального времени с учётом часового пояса
bool getFastLocalTime(struct tm* info) {
  time_t now = time(nullptr);
  if (now < 1600000000) return false;
  setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
  tzset();
  localtime_r(&now, info);
  return true;
}

#define CONFIG_AP_SSID "KotBaton-Setup"
#define CONFIG_AP_PASS "12345678"
Preferences prefs;
bool inConfigMode = false;

String city = "Magnitogorsk", wifiSsid = "", wifiPass = "", tzString = "YEKT-5";
String aiApiKey = "";
int aiProvider = 0;
float cityLat = 53.41, cityLon = 58.98;
String cachedCoordsCity = "";
unsigned long lastWeatherUpdate = 0;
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

// Загрузка настроек из энергонезависимой памяти NVS
void loadConfig() {
  prefs.begin("kotbaton", true);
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
  micEnabled       = prefs.getBool("mic_en", true);
  prefs.end();
}

void saveConfig(const String& s, const String& p, const String& cty, const String& tz) {
  prefs.begin("kotbaton", false);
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
  prefs.begin("kotbaton", false);
  prefs.putInt("affection", affectionLevel);
  prefs.end();
}

// Фильтр открытых точек доступа с авторизацией через браузер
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
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 6 ИЗ 16: ПОРТАЛ WI-FI И ЭКРАН IP
// =========================================================================
void handleConfigRoot() {
  String html = F("<!DOCTYPE html><html lang='ru'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
                  "<title>KotBaton Wi-Fi Setup</title><style>body{font-family:sans-serif;max-width:420px;margin:20px auto;padding:20px;background:#0c1929;color:#e8f4fc;}"
                  "input,select{width:100%;padding:11px;margin:6px 0 12px;border:1px solid #2d4a6f;border-radius:8px;box-sizing:border-box;background:#1a2d47;color:#e8f4fc;font-size:15px;}"
                  "button{width:100%;padding:13px;background:#0284c7;color:#fff;border:none;border-radius:8px;font-size:16px;font-weight:bold;margin-top:8px;cursor:pointer;}"
                  ".off{background:#475569;margin-top:14px;}</style></head><body>"
                  "<h2>Настройка Wi-Fi Кота-Батона</h2><form action='/save' method='POST'>"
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
  display.fillRect(0, 0, 240, 28, C_ORANGE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(32, 20);
  u8g2_for_adafruit_gfx.print("НАСТРОЙКА WI-FI");

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(12, 65);  u8g2_for_adafruit_gfx.print("Сеть: KotBaton-Setup");
  u8g2_for_adafruit_gfx.setCursor(12, 100); u8g2_for_adafruit_gfx.print("Пароль: 12345678");
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(12, 145); u8g2_for_adafruit_gfx.print("Адрес: 192.168.4.1");
  pushFrame();
}

bool smartConnectWiFi(bool silentBackground = false) {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  if (!wifiSsid.isEmpty()) {
    if (!silentBackground) {
      display.fillScreen(C_BG);
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setFontMode(1);
      u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
      u8g2_for_adafruit_gfx.setCursor(24, 120);
      u8g2_for_adafruit_gfx.print("Подключаю Wi-Fi...");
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
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(32, 120);
    u8g2_for_adafruit_gfx.print("Поиск сетей...");
    pushFrame();
  }
  int n = WiFi.scanNetworks();

  if (n <= 0) {
    isOfflineMode = true;
    WiFi.mode(WIFI_OFF);
    if (!silentBackground) {
      display.fillScreen(C_BG);
      u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
      u8g2_for_adafruit_gfx.setCursor(38, 120);
      u8g2_for_adafruit_gfx.print("Офлайн-режим");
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
  String proto = "http"; proto += "://";

  display.fillScreen(C_BG);
  display.fillRect(0, 0, 240, 28, C_GREEN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(32, 20);
  u8g2_for_adafruit_gfx.print("ВЕБ-ПУЛЬТ ГОТОВ");

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  int wIp = u8g2_for_adafruit_gfx.getUTF8Width(ipStr.c_str());
  u8g2_for_adafruit_gfx.setCursor(max(4, (240 - wIp) / 2), 95);
  u8g2_for_adafruit_gfx.print(ipStr);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(16, 145);
  u8g2_for_adafruit_gfx.print(proto + "kotbaton.local");

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(16, 185);
  u8g2_for_adafruit_gfx.print("WiFi: " + WiFi.SSID().substring(0, 16));

  pushFrame();
  playHappySound();
  delay(3500);
}

// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 7 ИЗ 16: ПОГОДА И ВАЛЮТЫ
// =========================================================================
String gigaAccessToken = "";
unsigned long gigaTokenExpires = 0;
bool pendingChatRequest = false;
String pendingChatText = "";

float rateUsdRub = 0.0;
float rateEurRub = 0.0;
float rateCnyRub = 0.0;
unsigned long lastRatesUpdate = 0;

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

String fastHttpsGet(const String& url, int timeoutMs = 8000) {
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
    http.addHeader("User-Agent", "KotBatonESP32/4.1");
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
  if (cachedCoordsCity.equalsIgnoreCase(city) && (cityLat != 0.0 || cityLon != 0.0)) return true;
  String dot = ".", proto = "https"; proto += "://";
  String geoUrl = proto + "geocoding-api" + dot + "open-meteo" + dot + "com/v1/search?name=" +
                  urlEncode(city) + "&count=1&language=en&format=json";
  String geoJson = fastHttpsGet(geoUrl, 8000);
  if (geoJson.length() < 30) return false;
  float lat = extractJsonFloat(geoJson, "\"latitude\"");
  float lon = extractJsonFloat(geoJson, "\"longitude\"");
  if (lat == 0.0 && lon == 0.0) return false;

  cityLat = lat;
  cityLon = lon;
  cachedCoordsCity = city;
  prefs.begin("kotbaton", false);
  prefs.putFloat("lat", cityLat);
  prefs.putFloat("lon", cityLon);
  prefs.putString("latCity", cachedCoordsCity);
  prefs.end();
  return true;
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
  if (payload.length() < 50) return;

  JSONVar data = JSON.parse(payload);
  if (JSON.typeof(data) == "undefined") return;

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

  struct tm t; getFastLocalTime(&t);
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

void fetchCurrencyRates() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) return;
  String dot = ".", proto = "https"; proto += "://";
  String cbrPayload = fastHttpsGet(proto + "www" + dot + "cbr-xml-daily" + dot + "ru/latest" + dot + "js", 8000);
  if (cbrPayload.length() > 20) {
    float invUsd = extractJsonFloat(cbrPayload, "\"USD\"");
    float invEur = extractJsonFloat(cbrPayload, "\"EUR\"");
    float invCny = extractJsonFloat(cbrPayload, "\"CNY\"");
    if (invUsd > 0.0001) rateUsdRub = 1.0 / invUsd;
    if (invEur > 0.0001) rateEurRub = 1.0 / invEur;
    if (invCny > 0.0001) rateCnyRub = 1.0 / invCny;
  }
  lastRatesUpdate = millis();
}
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 8А ИЗ 16: ЗАПРОСЫ К ИИ
// =========================================================================
String parseApiErrorMessage(const String& payload, int httpCode) {
  JSONVar errObj = JSON.parse(payload);
  if (JSON.typeof(errObj) != "undefined") {
    if (JSON.typeof(errObj["error"]) == "object" && JSON.typeof(errObj["error"]["message"]) == "string") {
      String msg = (const char*)errObj["error"]["message"];
      if (msg.length() > 90) msg = msg.substring(0, 90) + "...";
      return "HTTP " + String(httpCode) + ": " + msg;
    }
    if (JSON.typeof(errObj["message"]) == "string") {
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

// Получение OAuth-токена Сбер GigaChat (порт 9443)
bool refreshGigaChatToken(int timeoutMs) {
  if (gigaAccessToken.length() > 20 && millis() < gigaTokenExpires) return true;
  if (aiApiKey.isEmpty()) { lastAiError = "Пустой ключ GigaChat"; return false; }
  if (ESP.getMaxAllocHeap() < 22000) { lastAiError = "Мало RAM для TLS"; return false; }

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(6);
  client.setHandshakeTimeout(6);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(6000);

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
      lastAiError = (code < 0) ? ("GigaChat таймаут (" + String(code) + ")") : parseApiErrorMessage(payload, code);
      return false;
    }
  }
  lastAiError = "Ошибка HTTPS GigaChat";
  return false;
}

// Универсальный запрос к нейросети (Z.ai / GigaChat / DeepSeek / Qwen)
String askAiAssistant(String prompt, int timeoutMs, bool bypassCooldown = false, int maxTokens = 500) {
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

  int safeTimeout = constrain(timeoutMs, 6000, 10000);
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
  client.setHandshakeTimeout(6);
  HTTPClient http;
  http.setReuse(false);
  http.setTimeout(safeTimeout);

  if (http.begin(client, apiHost, 443, apiPath, true)) {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Accept", "application/json");
    http.addHeader("Connection", "close");
    http.addHeader("Authorization", authHeader);

    JSONVar body;
    body["model"] = apiModel;
    body["messages"][0]["role"] = "user";
    body["messages"][0]["content"] = prompt;
    body["temperature"] = 0.7;
    body["max_tokens"] = min(maxTokens, 350);
    if (aiProvider == 0) {
      body["thinking"]["type"] = "disabled";
    }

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
        result.trim();
        if (result.isEmpty()) { lastAiError = "Пустой ответ ИИ"; return ""; }
        result.replace("\n", " ");
        result.replace("\r", "");
        result.replace("\"", "");
        lastAiError = "";
        return result;
      } else {
        lastAiError = "Ошибка JSON ответа";
      }
    } else {
      lastAiError = (code < 0) ? ("Таймаут " + apiHost) : parseApiErrorMessage(payload, code);
      if (code == 401 && aiProvider == 3) gigaAccessToken = "";
    }
  } else {
    lastAiError = "Ошибка HTTPS";
  }
  return "";
}
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 8Б ИЗ 16: 30 ШУТОК ИИ
// =========================================================================
const char* const offlineThoughtsList[30] PROGMEM = {
  "Заряд 100%, мурчание в норме, термопаста не подводит!",
  "Люди пьют кофе по утрам, а я предпочитаю чистые 3.3 Вольта и вискас.",
  "Не жми так часто на сенсор — у кота тоже есть личное пространство!",
  "Я не завис, я в режиме глубокого кошачьего тыгыдыка по памяти.",
  "Мечтаю об электромышках, безлимитном Wi-Fi и миске с данными.",
  "Мой процессор сейчас горячее, чем твой утренний эспрессо!",
  "Если я молчу — значит, анализирую смысл жизни и курс юаня.",
  "У меня 7 характеров и 70 выражений глаз. А какое настроение у тебя?",
  "Сыграем в камень-ножницы-бумагу? Предупреждаю: я читаю мысли по Wi-Fi!",
  "Слежу за временем, чтобы ты не опоздал на важные дела и обед.",
  "Мяу-бип! Самое время отвлечься от экрана, потянуться и выпить воды.",
  "Тройной тап сменит мой характер. Осторожно: Ворчун сегодня не в духе!",
  "На Урале даже коту-микроконтроллеру зимой хочется тёплый плед и чай.",
  "Мой любимый перекус — свежий пакет данных без потерь и пинга.",
  "Я не маленький, я просто флагманский суперкот в компактном корпусе!",
  "Формула идеального дня: ноль багов в прошивке и стабильный коннект.",
  "Мои пиксели сегодня светятся особенно чётко — чувствуешь эту харизму?",
  "Если долго смотреть мне в глаза, я моргну первым. Или включу скринсейвер!",
  "Моя оперативная память помнит всё, кроме того, зачем я зашёл на кухню.",
  "Умный дом начинается с умного Кота-Батона на твоём рабочем столе!",
  "Секрет продуктивности: 8 часов сна в режиме скринсейвера и ноль стресса.",
  "Я бы помог тебе с работой, но у меня лапки... точнее, только один сенсор.",
  "Даже без интернета я остаюсь отличным собеседником и карманным оракулом.",
  "Не грусти! По статистике моего процессора, всё обязательно наладится.",
  "Каждый раз, когда ты проверяешь курс валют, где-то улыбается один финансист.",
  "Монетка всегда знает ответ, но кубик D20 делает это гораздо драматичнее!",
  "Я работаю на чистом мурчании, электричестве и твоём хорошем настроении.",
  "Если жизнь подкидывает баги — просто перезагрузись и улыбнись.",
  "Сегодня отличный день для новых идей, смелых планов и вкусного ужина!",
  "Пинг до космоса отличный, усы торчком — продолжаем полёт!"
};

String getOfflineThoughtByIdx(int idx) {
  if (idx < 0 || idx >= 30) idx = 0;
  return String(FPSTR(offlineThoughtsList[idx]));
}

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

int offlineThoughtIdx = 0;
void fetchAiThought() {
  lastAiError = "";
  if (currentPage == 3) {
    aiThought = "Генерирую шутку...";
    display.fillScreen(C_BG);
    drawAiThoughtPage();
    pushFrame();
  }
  const char* themes[] = {
    "роботов и код", "котиков и питомцев", "гаджеты и интернет", "кофе и работу",
    "погоду и космос", "повседневный юмор", "умный дом", "кино и фантастику"
  };
  String prompt = "Придумай 1 остроумную, лёгкую шутку про " + String(themes[random(0, 8)]) +
                  " от лица робота Кота-Батона. Без пошлости, матов и грубости. 1 короткое предложение без смайлов.";
  String reply = askAiAssistant(prompt, 10000, true, 160);
  bool hasCyr = (reply.indexOf((char)0xD0) >= 0 || reply.indexOf((char)0xD1) >= 0);
  if (hasCyr && reply.length() >= 8) {
    aiThought = reply;
  } else {
    offlineThoughtIdx = getNextUniqueThoughtIdx();
    aiThought = getOfflineThoughtByIdx(offlineThoughtIdx);
  }
  if (currentPage == 3) playHappySound();
}

// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 9 ИЗ 16: ПИКСЕЛЬ-АРТ ИИ
// =========================================================================
uint8_t aiCatGrid[16][32];
uint16_t aiCatColor = C_EYE_CYAN;
bool hasAiCat = false;
int offlineArtIdx = 0;
String artStatus = "PIXEL ART";
String pendingCustomArtPrompt = "";

const char* builtInArtNames[16] = {
  "Кот в очках", "Чашка кофе", "Ракета", "Геймпад",
  "Пришелец", "Робот", "Корона", "Сердце",
  "Замок", "Бриллиант", "Молния", "Привидение",
  "Звезда", "Ёлочка", "НЛО", "Смайл"
};

const uint16_t builtInArtColors[16] = {
  C_EYE_GOLD, C_ORANGE, C_RED, C_EYE_CYAN,
  C_GREEN, C_EYE_CYAN, C_YELLOW, C_PINK,
  C_ORANGE, C_EYE_CYAN, C_YELLOW, C_WHITE,
  C_YELLOW, C_GREEN, C_PINK, C_YELLOW
};

int artBag[16], artBagPos = 99, lastShownArt = -1;
int getNextUniqueArtIdx() {
  if (artBagPos >= 16) {
    for (int i = 0; i < 16; i++) artBag[i] = i;
    for (int i = 15; i > 0; i--) {
      int j = random(0, i + 1);
      int tmp = artBag[i]; artBag[i] = artBag[j]; artBag[j] = tmp;
    }
    if (artBag[0] == lastShownArt) {
      int tmp = artBag[0]; artBag[0] = artBag[15]; artBag[15] = tmp;
    }
    artBagPos = 0;
  }
  lastShownArt = artBag[artBagPos++];
  return lastShownArt;
}

void fetchAiCatArt(String customSubject) {
  lastAiError = "";
  display.fillScreen(C_BG);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_EYE_CYAN);
  u8g2_for_adafruit_gfx.setCursor(28, 125);
  u8g2_for_adafruit_gfx.print("Рисую картинку...");
  pushFrame();

  bool ok = false;
  memset(aiCatGrid, 0, sizeof(aiCatGrid));

  if (!isOfflineMode && !aiApiKey.isEmpty() && WiFi.status() == WL_CONNECTED) {
    const char* subjEn[] = {
      "cute cat face", "coffee cup", "space rocket", "game controller",
      "pixel alien", "bright star", "diamond", "robot head",
      "big heart", "snowflake", "pizza slice", "ufo",
      "crown", "ghost", "lightning", "pine tree"
    };
    const char* subjRu[] = {
      "котик", "чашка кофе", "ракета", "геймпад",
      "пришелец", "звезда", "бриллиант", "робот",
      "сердце", "снежинка", "пицца", "НЛО",
      "корона", "привидение", "молния", "ёлочка"
    };
    int idx = random(0, 16);
    String targetSubj = customSubject.isEmpty() ? String(subjEn[idx]) : customSubject;

    String prompt = "Draw a recognizable 16x16 monochrome pixel art icon of: " + targetSubj + ". " +
                    "Use '1' for white pixel and '0' for black background. " +
                    "Wrap the 256 digits strictly between [ART] and [/ART] tags. No other digits or text.";

    String body = askAiAssistant(prompt, 10000, true, 420);

    int startTag = body.indexOf("[ART]");
    int endTag = body.indexOf("[/ART]");
    String rawZone = (startTag >= 0 && endTag > startTag) ? body.substring(startTag + 5, endTag) : body;

    String cleanPixels = "";
    for (size_t i = 0; i < rawZone.length(); i++) {
      if (rawZone[i] == '1' || rawZone[i] == '#' || rawZone[i] == 'X') cleanPixels += '1';
      else if (rawZone[i] == '0' || rawZone[i] == '.') cleanPixels += '0';
    }

    if (cleanPixels.length() >= 256) {
      String finalGrid = cleanPixels.substring(0, 256);
      int filled = 0;
      for (int r = 0; r < 16; r++) {
        for (int c = 0; c < 16; c++) {
          uint8_t val = (finalGrid[r * 16 + c] == '1') ? 1 : 0;
          aiCatGrid[r][c * 2] = val;
          aiCatGrid[r][c * 2 + 1] = val;
          filled += val;
        }
      }
      if (filled >= 15 && filled <= 240) {
        ok = true;
        uint16_t palette[6] = { C_EYE_CYAN, C_EYE_GOLD, C_PINK, C_GREEN, C_YELLOW, C_ORANGE };
        aiCatColor = customSubject.isEmpty() ? builtInArtColors[idx] : palette[random(0, 6)];
        if (customSubject.isEmpty()) {
          artStatus = "ИИ: " + String(subjRu[idx]);
        } else {
          artStatus = customSubject;
          if (artStatus.length() > 22) artStatus = artStatus.substring(0, 21) + ".";
        }
      } else {
        lastAiError = "ИИ прислал пустой фон";
      }
    } else if (lastAiError.isEmpty()) {
      lastAiError = "Сбой сетки ИИ (" + String(cleanPixels.length()) + "/256)";
    }
  }

  if (!ok) {
    static const uint32_t builtInArts[16][16] = {
      {0x00000000,0x06000060,0x0F0000F0,0x1F8001F8,0x1FFFFFF8,0x3FFFFFFC,0x7FFFFFFE,0x7C3FFC3E,0x7818181E,0x7C3FFC3E,0x3FFFFFFC,0x3FE3C7FC,0x1FF00FF8,0x0FFFFFF0,0x03FFFFC0,0x00000000},
      {0x00000000,0x00489000,0x00912000,0x00489000,0x00000000,0x03FFFF80,0x03FFFFE0,0x03FFFFB0,0x03FFFFB0,0x03FFFFE0,0x03FFFF80,0x03FFFF80,0x01FFFF00,0x00FFFE00,0x07FFFFC0,0x00000000},
      {0x00018000,0x0003C000,0x0007E000,0x000FF000,0x001FF800,0x001E7800,0x001C3800,0x001E7800,0x001FF800,0x007FFE00,0x00FFFF00,0x01DBDB80,0x01818180,0x0007E000,0x0003C000,0x00018000},
      {0x00000000,0x00000000,0x01FFFF80,0x07FFFFE0,0x0FFFFFF0,0x1F3FF9F8,0x1E1FF8F8,0x1F3FF9F8,0x1FFFFFF8,0x1FC003F8,0x1F8001F8,0x0F0000F0,0x06000060,0x00000000,0x00000000,0x00000000},
      {0x00000000,0x00800100,0x00400200,0x00FFFF00,0x01FFFF80,0x03DBDB00,0x07FFFFE0,0x07FFFFE0,0x05FFFFA0,0x058001A0,0x00600600,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000},
      {0x00000000,0x001FF800,0x007FFE00,0x00FFFF00,0x01FFFF80,0x01E7E780,0x01C3C380,0x01E7E780,0x01FFFF80,0x01FFFF80,0x01FFFF80,0x01FFFF80,0x01DBDB80,0x01899180,0x00000000,0x00000000},
      {0x00000000,0x00018000,0x0003C000,0x0007E000,0x000FE000,0x001DF000,0x003FF800,0x007F7C00,0x00FFFE00,0x01FBFF00,0x03FFFF80,0x07FFFFC0,0x0FFFFFE0,0x0FFFFFF0,0x00000000,0x00000000},
      {0x00000000,0x001FF800,0x007FFE00,0x00E00700,0x01C00380,0x01800180,0x038001C0,0x038001C0,0x078001E0,0x0F8001F0,0x0F8001F0,0x0F8001F0,0x078001E0,0x030000C0,0x00000000,0x00000000},
      {0x00018000,0x00018000,0x007FFE00,0x00FFFF00,0x00C00300,0x00CF3300,0x00CF3300,0x00C00300,0x00C7E300,0x00C00300,0x00FFFF00,0x007FFE00,0x00181800,0x003C3C00,0x00000000,0x00000000},
      {0x00000000,0x003FFC00,0x00FFFF00,0x01FFFF80,0x03DBDB00,0x07FFFFE0,0x03FFFFC0,0x01FFFF80,0x00FFFF00,0x007FFE00,0x003FFC00,0x001FF800,0x000FF000,0x0007E000,0x00018000,0x00000000},
      {0x00000000,0x0003F000,0x0007E000,0x000FC000,0x001F8000,0x003F0000,0x007FFE00,0x00FFFC00,0x0003F000,0x0007E000,0x000FC000,0x001F8000,0x003F0000,0x007E0000,0x007C0000,0x00000000},
      {0x00000000,0x001FF800,0x007FFE00,0x00FFFF00,0x01FFFF80,0x01C7E380,0x01C7E380,0x01FFFF80,0x00FE7F00,0x007FFE00,0x003FFC00,0x002AA400,0x003FFC00,0x00000000,0x00000000,0x00000000},
      {0x00000000,0x00000000,0x00018000,0x0183C180,0x03C3C3C0,0x03E7E7C0,0x03FFFFC0,0x03FFFFC0,0x03FFFFC0,0x01FFFF80,0x01FFFF80,0x01FFFF80,0x00000000,0x00000000,0x00000000,0x00000000},
      {0x00000000,0x00781E00,0x01FE7F80,0x03FFFFC0,0x07FFFFE0,0x07FFFFE0,0x07FFFFE0,0x03FFFFC0,0x01FFFF80,0x00FFFF00,0x007FFE00,0x003FFC00,0x001FF800,0x0007E000,0x00018000,0x00000000},
      {0x00000000,0x00000000,0x0007E000,0x001FF800,0x003FFC00,0x007FFE00,0x03FFFFC0,0x0FFFFFF0,0x1DBDBDB8,0x0FFFFFF0,0x03FFFFC0,0x00381C00,0x00700E00,0x00000000,0x00000000,0x00000000},
      {0x000FF000,0x003FFC00,0x007FFE00,0x00FFFF00,0x01FFFF80,0x01818180,0x0183C180,0x01FFFF80,0x01FFFF80,0x01E7E780,0x01F00F80,0x00F81F00,0x007FFE00,0x003FFC00,0x000FF000,0x00000000}
    };
    offlineArtIdx = getNextUniqueArtIdx();
    artStatus = String(builtInArtNames[offlineArtIdx]);
    aiCatColor = builtInArtColors[offlineArtIdx];
    for (int r = 0; r < 16; r++)
      for (int c = 0; c < 32; c++)
        aiCatGrid[r][c] = (builtInArts[offlineArtIdx][r] & (1UL << (31 - c))) ? 1 : 0;
  }
  hasAiCat = true;
  playHappySound();
}
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 10 ИЗ 16: ТАМАГОЧИ
// =========================================================================
int tamaHunger = 80;
int tamaHappy  = 80;
int tamaEnergy = 85;
int tamaXp     = 0;
bool tamaSleeping = false;
unsigned long lastTamaTick = 0;
unsigned long tamaEatAnimUntil = 0;
unsigned long tamaPetAnimUntil = 0;
unsigned long tamaLevelUpUntil = 0;
String tamaStatusMsg = "";
unsigned long tamaMsgUntil = 0;

void loadTamagotchi() {
  prefs.begin("kotbaton", true);
  tamaHunger = prefs.getInt("t_hung", 80);
  tamaHappy  = prefs.getInt("t_happ", 80);
  tamaEnergy = prefs.getInt("t_ener", 85);
  tamaXp     = prefs.getInt("t_xp", 0);
  prefs.end();
}

void saveTamagotchi() {
  static unsigned long lastTamaSave = 0;
  static int sHung = -1, sHapp = -1, sEner = -1, sXp = -1;
  if (tamaHunger == sHung && tamaHappy == sHapp && tamaEnergy == sEner && tamaXp == sXp) return;
  if (millis() - lastTamaSave < 15000UL) return;

  lastTamaSave = millis();
  sHung = tamaHunger; sHapp = tamaHappy; sEner = tamaEnergy; sXp = tamaXp;

  prefs.begin("kotbaton", false);
  prefs.putInt("t_hung", tamaHunger);
  prefs.putInt("t_happ", tamaHappy);
  prefs.putInt("t_ener", tamaEnergy);
  prefs.putInt("t_xp", tamaXp);
  prefs.end();
}

void addTamagotchiXp(int pts) {
  int oldLvl = 1 + (tamaXp / 100);
  tamaXp += pts;
  int newLvl = 1 + (tamaXp / 100);
  if (newLvl > oldLvl) {
    tamaLevelUpUntil = millis() + 3000UL;
    playSecretMelody();
  }
}

void feedTamagotchi() {
  tamaSleeping = false;
  if (tamaHunger >= 100) {
    tamaStatusMsg = "Я уже сыт! (100%)";
    tamaMsgUntil = millis() + 2000UL;
    playTapSound();
    return;
  }
  tamaHunger = min(100, tamaHunger + 25);
  tamaHappy  = min(100, tamaHappy + 5);
  addTamagotchiXp(15);
  tamaEatAnimUntil = millis() + 2400UL;
  tamaStatusMsg = "+25% Вкусная рыбка!";
  tamaMsgUntil = millis() + 2400UL;
  currentMood = MOOD_CAT_PURR;
  playLevelUpMelody();
  saveTamagotchi();
}

void playWithTamagotchi() {
  tamaSleeping = false;
  tamaHappy  = min(100, tamaHappy + 20);
  tamaEnergy = max(0, tamaEnergy - 5);
  tamaHunger = max(0, tamaHunger - 3);
  addTamagotchiXp(20);
  tamaPetAnimUntil = millis() + 2400UL;
  tamaStatusMsg = "Ура, клубок! +20%";
  tamaMsgUntil = millis() + 2400UL;
  currentMood = MOOD_LOVE;
  playMusicMelody();
  saveTamagotchi();
}

void toggleSleepTamagotchi() {
  tamaSleeping = !tamaSleeping;
  currentMood = tamaSleeping ? MOOD_CAT_SLEEP : MOOD_CAT_EYES;
  tamaStatusMsg = tamaSleeping ? "Улёгся спать Zzz" : "Проснулся и бодр!";
  tamaMsgUntil = millis() + 2000UL;
  playTapSound();
}

void updateTamagotchiNeeds() {
  unsigned long now = millis();
  if (now - lastTamaTick < 300000UL) return;
  lastTamaTick = now;

  if (isSilentNightTime() && !tamaSleeping) tamaSleeping = true;

  if (tamaSleeping) {
    tamaEnergy = min(100, tamaEnergy + 8);
    tamaHunger = max(0, tamaHunger - 1);
    if (tamaEnergy >= 100 && !isSilentNightTime()) {
      tamaSleeping = false;
      currentMood = MOOD_CAT_PURR;
      playLevelUpMelody();
    }
  } else {
    tamaHunger = max(0, tamaHunger - 2);
    tamaEnergy = max(0, tamaEnergy - 1);
    if (now - lastUserInteraction > 300000UL) tamaHappy = max(0, tamaHappy - 2);
  }
  saveTamagotchi();
}

void drawTamagotchiPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 240, 26, (now < tamaLevelUpUntil) ? C_YELLOW : C_GREEN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);

  int level = 1 + (tamaXp / 100);
  u8g2_for_adafruit_gfx.setCursor(10, 18);
  if (now < tamaLevelUpUntil) {
    u8g2_for_adafruit_gfx.print("НОВЫЙ УРОВЕНЬ "); u8g2_for_adafruit_gfx.print(level); u8g2_for_adafruit_gfx.print("!");
  } else {
    u8g2_for_adafruit_gfx.print("ТАМАГОЧИ  LVL "); u8g2_for_adafruit_gfx.print(level);
  }

  int xpProgress = map(tamaXp % 100, 0, 100, 0, 240);
  display.fillRect(0, 27, xpProgress, 3, C_YELLOW);

  // Мордочка Кота-Батона слева с ушками и усиками
  int bobY = (int)(sin(now / 300.0) * 2.5);
  int cx = 56, cy = 114 + bobY;

  display.drawRoundRect(cx - 36, cy - 30, 72, 60, 16, C_WHITE);
  display.fillTriangle(cx - 32, cy - 26, cx - 22, cy - 46, cx - 10, cy - 30, C_WHITE);
  display.fillTriangle(cx + 32, cy - 26, cx + 22, cy - 46, cx + 10, cy - 30, C_WHITE);
  display.fillTriangle(cx - 27, cy - 28, cx - 22, cy - 40, cx - 15, cy - 30, C_PINK);
  display.fillTriangle(cx + 27, cy - 28, cx + 22, cy - 40, cx + 15, cy - 30, C_PINK);
  display.drawLine(cx - 46, cy + 4, cx - 34, cy + 6, C_WHITE);
  display.drawLine(cx - 46, cy + 12, cx - 34, cy + 11, C_WHITE);
  display.drawLine(cx + 46, cy + 4, cx + 34, cy + 6, C_WHITE);
  display.drawLine(cx + 46, cy + 12, cx + 34, cy + 11, C_WHITE);
  display.fillTriangle(cx - 4, cy + 4, cx + 4, cy + 4, cx, cy + 9, C_PINK);

  if (tamaSleeping) {
    display.drawFastHLine(cx - 24, cy - 6, 14, C_WHITE);
    display.drawFastHLine(cx + 10, cy - 6, 14, C_WHITE);
    display.drawCircle(cx, cy + 16, 3, C_PINK);
    int zPhase = (now / 450) % 4;
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    if (zPhase >= 1) { u8g2_for_adafruit_gfx.setFont(u8g2_font_8x13_t_cyrillic); u8g2_for_adafruit_gfx.setCursor(cx + 24, cy - 34); u8g2_for_adafruit_gfx.print("z"); }
    if (zPhase >= 2) { u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic); u8g2_for_adafruit_gfx.setCursor(cx + 34, cy - 46); u8g2_for_adafruit_gfx.print("Z"); }
    if (zPhase >= 3) { u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic); u8g2_for_adafruit_gfx.setCursor(cx + 46, cy - 58); u8g2_for_adafruit_gfx.print("Z"); }
  } else if (now < tamaEatAnimUntil) {
    display.drawLine(cx - 24, cy - 4, cx - 17, cy - 11, C_WHITE); display.drawLine(cx - 17, cy - 11, cx - 10, cy - 4, C_WHITE);
    display.drawLine(cx + 10, cy - 4, cx + 17, cy - 11, C_WHITE); display.drawLine(cx + 17, cy - 11, cx + 24, cy - 4, C_WHITE);
    if ((now / 160) % 2 == 0) display.fillCircle(cx, cy + 16, 6, C_PINK);
    else { display.drawLine(cx - 7, cy + 15, cx, cy + 19, C_WHITE); display.drawLine(cx, cy + 19, cx + 7, cy + 15, C_WHITE); }
    int fx = cx + 26 + (int)(sin(now / 120.0) * 4.0), fy = cy + 28;
    display.fillRoundRect(fx - 12, fy - 6, 22, 12, 5, C_ORANGE);
    display.fillTriangle(fx + 9, fy, fx + 18, fy - 7, fx + 18, fy + 7, C_ORANGE);
    display.fillCircle(fx - 6, fy - 2, 2, C_BG);
  } else if (now < tamaPetAnimUntil) {
    display.fillCircle(cx - 20, cy - 8, 4, C_RED); display.fillCircle(cx - 14, cy - 8, 4, C_RED);
    display.fillTriangle(cx - 24, cy - 7, cx - 10, cy - 7, cx - 17, cy + 1, C_RED);
    display.fillCircle(cx + 14, cy - 8, 4, C_RED); display.fillCircle(cx + 20, cy - 8, 4, C_RED);
    display.fillTriangle(cx + 10, cy - 7, cx + 24, cy - 7, cx + 17, cy + 1, C_RED);
    display.drawLine(cx - 8, cy + 14, cx - 3, cy + 18, C_WHITE); display.drawLine(cx - 3, cy + 18, cx, cy + 14, C_WHITE);
    display.drawLine(cx, cy + 14, cx + 3, cy + 18, C_WHITE); display.drawLine(cx + 3, cy + 18, cx + 8, cy + 14, C_WHITE);
    int ballX = cx + 24 + (int)(sin(now / 180.0) * 10.0), ballY = cy + 32 - abs((int)(cos(now / 180.0) * 8.0));
    display.fillCircle(ballX, ballY, 10, C_BLUE);
    display.drawLine(ballX - 7, ballY - 4, ballX + 7, ballY + 4, C_BG);
    display.drawLine(ballX - 9, ballY + 4, cx - 10, cy + 36, C_BLUE);
  } else if (tamaHunger < 25 || tamaHappy < 25 || tamaEnergy < 20) {
    display.fillCircle(cx - 17, cy - 6, 5, C_WHITE); display.fillCircle(cx + 17, cy - 6, 5, C_WHITE);
    display.drawLine(cx - 10, cy + 19, cx, cy + 13, C_WHITE); display.drawLine(cx, cy + 13, cx + 10, cy + 19, C_WHITE);
  } else {
    if ((now % 3500) < 140) { display.drawFastHLine(cx - 24, cy - 6, 14, C_WHITE); display.drawFastHLine(cx + 10, cy - 6, 14, C_WHITE); }
    else { display.fillCircle(cx - 17, cy - 6, 5, C_WHITE); display.fillCircle(cx + 17, cy - 6, 5, C_WHITE); }
    display.drawLine(cx - 8, cy + 14, cx - 3, cy + 18, C_WHITE); display.drawLine(cx - 3, cy + 18, cx, cy + 14, C_WHITE);
    display.drawLine(cx, cy + 14, cx + 3, cy + 18, C_WHITE); display.drawLine(cx + 3, cy + 18, cx + 8, cy + 14, C_WHITE);
  }

  // Правая панель шкал
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(116, 60); u8g2_for_adafruit_gfx.print("Еда");
  display.drawRect(116, 65, 114, 15, C_GRAY); display.fillRect(119, 68, map(tamaHunger, 0, 100, 0, 108), 9, C_ORANGE);

  u8g2_for_adafruit_gfx.setCursor(116, 102); u8g2_for_adafruit_gfx.print("Игра");
  display.drawRect(116, 107, 114, 15, C_GRAY); display.fillRect(119, 110, map(tamaHappy, 0, 100, 0, 108), 9, C_BLUE);

  u8g2_for_adafruit_gfx.setCursor(116, 144); u8g2_for_adafruit_gfx.print("Сон");
  display.drawRect(116, 149, 114, 15, C_GRAY); display.fillRect(119, 152, map(tamaEnergy, 0, 100, 0, 108), 9, C_YELLOW);

  display.drawFastHLine(10, 188, 220, C_GRAY);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(10, 215);
  if (now < tamaMsgUntil) u8g2_for_adafruit_gfx.print(tamaStatusMsg);
  else if (tamaSleeping) u8g2_for_adafruit_gfx.print("Спит Zzz (1 тап: будить)");
  else if (tamaHunger < 25) u8g2_for_adafruit_gfx.print("Хочу рыбку! (1 тап)");
  else if (tamaHappy < 25) u8g2_for_adafruit_gfx.print("Хочу клубок! (2 тапа)");
  else u8g2_for_adafruit_gfx.print("1:Рыбка 2:Клубок 3:Сон");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 11А ИЗ 16: ВЕКИ И ГЛАЗА
// =========================================================================
uint16_t getMoodEyeColor(int mood) {
  if (mood == MOOD_ANGRY || mood == MOOD_DEVIL || mood == MOOD_VAMPIRE || mood == MOOD_DEAD ||
      mood == MOOD_CAT_ANGRY || mood == MOOD_G_FIRE_EYES || mood == MOOD_G_SKULL_CROSS || mood == MOOD_G_LASER_BEAM) return C_RED;
  if (mood == MOOD_LOVE || mood == MOOD_HEART_EYES || mood == MOOD_BLUSH_HAPPY || mood == MOOD_PRINCESS ||
      mood == MOOD_BOW_KAWAII || mood == MOOD_SPARKLE_GIRLY || mood == MOOD_CAT_PURR || mood == MOOD_UWU ||
      mood == MOOD_G_SHY_BLUSH || mood == MOOD_G_DOUBLE_HEART || mood == MOOD_G_LOVE_STRUCK || mood == MOOD_G_KISS_WINK || mood == MOOD_G_CAT_LOVE) return C_PINK;
  if (mood == MOOD_CAT_EYES || mood == MOOD_CAT_HUNGRY || mood == MOOD_STAR_EYES || mood == MOOD_EXCITED ||
      mood == MOOD_G_WINK_STAR || mood == MOOD_G_CAT_YARN || mood == MOOD_G_CAT_SHOCK || mood == MOOD_G_CAT_WINK || mood == MOOD_G_CAT_ROYAL) return C_EYE_GOLD;
  if (mood == MOOD_MONEY || mood == MOOD_G_MATRIX_RAIN || mood == MOOD_G_RADAR_CIRCLE || mood == MOOD_G_BATTERY_LOW || mood == MOOD_G_CAT_NIGHT) return C_GREEN;
  if (mood == MOOD_SLEEPY || mood == MOOD_TIRED || mood == MOOD_SAD || mood == MOOD_CRY || mood == MOOD_CAT_SLEEP ||
      mood == MOOD_G_HALF_DROOP || mood == MOOD_G_MOON_DREAM || mood == MOOD_G_YAWN_TEAR || mood == MOOD_G_CLOUD_DREAM) return C_BLUE;
  if (mood == MOOD_HYPNO || mood == MOOD_BUTTERFLY || mood == MOOD_FLOWER_EYES || mood == MOOD_G_PARTY || mood == MOOD_G_LAUGH_XD) return C_YELLOW;
  if (mood == MOOD_G_GLARE_NARROW || mood == MOOD_G_ROLL_EYES) return C_ORANGE;
  return C_EYE_CYAN;
}

void drawEyelidMask(float x, float y, float w, float h, int mood, bool isLeft) {
  int ix = (int)x, iy = (int)y, iw = (int)w, ih = (int)h;

  if (robotCharacter == CHAR_GRUMPY && mood != MOOD_SURPRISED) {
    int slant = 18;
    if (isLeft) for (int i = 0; i < slant; i++) display.drawLine(ix, iy + i, ix + iw, iy - 10 + i, C_BG);
    else        for (int i = 0; i < slant; i++) display.drawLine(ix, iy - 10 + i, ix + iw, iy + i, C_BG);
  } else if (robotCharacter == CHAR_SLEEPY) {
    display.fillRect(ix, iy, iw, ih / 3 + 4, C_BG);
    display.drawFastHLine(ix + 8, iy + ih + 5, iw - 16, C_DARK_CARD);
    display.drawFastHLine(ix + 14, iy + ih + 8, iw - 28, C_DARK_CARD);
  } else if (robotCharacter == CHAR_CYBORG) {
    int cut = 12;
    for (int i = 0; i < cut; i++) {
      display.drawFastHLine(ix, iy + i, cut - i, C_BG);
      display.drawFastHLine(ix + iw - (cut - i), iy + i, cut - i, C_BG);
      display.drawFastHLine(ix, iy + ih - 1 - i, cut - i, C_BG);
      display.drawFastHLine(ix + iw - (cut - i), iy + ih - 1 - i, cut - i, C_BG);
    }
  }

  if (mood == MOOD_ANGRY) {
    if (isLeft) for (int i = 0; i < 30; i++) display.drawLine(ix, iy + i, ix + iw, iy - 12 + i, C_BG);
    else        for (int i = 0; i < 30; i++) display.drawLine(ix, iy - 12 + i, ix + iw, iy + i, C_BG);
  } else if (mood == MOOD_SAD || mood == MOOD_CRY || mood == MOOD_G_YAWN_TEAR) {
    if (isLeft) for (int i = 0; i < 30; i++) display.drawLine(ix, iy - 12 + i, ix + iw, iy + i, C_BG);
    else        for (int i = 0; i < 30; i++) display.drawLine(ix, iy + i, ix + iw, iy - 12 + i, C_BG);
  } else if (mood == MOOD_HAPPY || mood == MOOD_LOVE || mood == MOOD_EXCITED || mood == MOOD_BLUSH_HAPPY || mood == MOOD_MUSIC || mood == MOOD_PRINCESS || mood == MOOD_G_SHY_BLUSH) {
    display.fillRect(ix, iy + ih - 24, iw, 28, C_BG);
    display.fillCircle(ix + iw / 2, iy + ih + 12, iw / 1.3, C_BG);
  } else if (mood == MOOD_SLEEPY || mood == MOOD_TIRED) {
    display.fillRect(ix, iy, iw, ih / 2 + 4, C_BG);
  } else if (mood == MOOD_G_HALF_DROOP) {
    display.fillRect(ix, iy, iw, (ih * 2) / 3, C_BG);
  } else if (mood == MOOD_SUSPICIOUS || mood == MOOD_SMUG) {
    if (isLeft) display.fillRect(ix, iy, iw, ih / 2 - 4, C_BG);
    else        display.fillRect(ix, iy + ih - 16, iw, 16, C_BG);
  } else if (mood == MOOD_DEVIL || mood == MOOD_VAMPIRE) {
    if (isLeft) for (int i = 0; i < 26; i++) display.drawLine(ix, iy + i, ix + iw, iy - 12 + i, C_BG);
    else        for (int i = 0; i < 26; i++) display.drawLine(ix, iy - 12 + i, ix + iw, iy + i, C_BG);
    display.fillRect(ix, iy + ih - 16, iw, 20, C_BG);
  }
}

void drawUltraProEye(Eye& e, bool isLeft) {
  int ix = (int)e.x, iy = (int)e.y, iw = (int)e.w, ih = (int)e.h;
  if (iw <= 0 || ih <= 0) return;
  uint16_t eyeCol = getMoodEyeColor(currentMood);

  if (currentMood == MOOD_WINK && !isLeft) {
    display.fillRoundRect(ix, iy + ih / 2 - 5, iw, 10, 4, eyeCol);
    return;
  }

  if (robotCharacter == CHAR_CYBORG) {
    display.fillRect(ix, iy, iw, ih, eyeCol);
    display.drawRect(ix - 3, iy - 3, iw + 6, ih + 6, eyeCol);
  } else if (robotCharacter == CHAR_ROMANTIC) {
    display.fillRoundRect(ix, iy, iw, ih, iw / 2, eyeCol);
  } else if (robotCharacter == CHAR_GRUMPY) {
    display.fillRoundRect(ix, iy, iw, ih, 6, eyeCol);
  } else {
    int r = (iw < 36) ? 6 : 18;
    display.fillRoundRect(ix, iy, iw, ih, r, eyeCol);
  }

  float div = 2.2;
  if (robotCharacter == CHAR_ROMANTIC || currentMood == MOOD_G_BIG_PUPIL) div = 1.55;
  else if (robotCharacter == CHAR_GRUMPY) div = 3.1;
  else if (robotCharacter == CHAR_JOKER) div = 1.85;

  int pw = iw / div, ph = ih / div;
  int px = constrain(ix + iw / 2 + (int)e.pupilX - pw / 2, ix + 2, ix + iw - pw - 2);
  int py = constrain(iy + ih / 2 + (int)e.pupilY - ph / 2, iy + 2, iy + ih - ph - 2);

  if (robotCharacter == CHAR_CYBORG) {
    display.fillRect(px, py, pw, ph, C_BG);
    display.drawFastHLine(ix + 4, py + ph / 2, iw - 8, C_BG);
    display.drawFastVLine(px + pw / 2, iy + 4, ih - 8, C_BG);
  } else if (robotCharacter == CHAR_ROMANTIC) {
    display.fillRoundRect(px, py, pw, ph, pw / 2, C_BG);
    if (iw > 30 && ih > 30) {
      display.fillCircle(px + pw - 9, py + 10, 6, C_WHITE);
      display.fillCircle(px + 9, py + ph - 10, 3, C_WHITE);
    }
  } else if (robotCharacter == CHAR_GRUMPY) {
    display.fillCircle(px + pw / 2, py + ph / 2, max(5, pw / 2), C_BG);
  } else {
    display.fillRoundRect(px, py, pw, ph, (iw < 36) ? 3 : 10, C_BG);
    if (iw > 30 && ih > 30) {
      display.fillCircle(px + pw - 8, py + 8, 4, C_WHITE);
      if (robotCharacter == CHAR_FRIENDLY || robotCharacter == CHAR_JOKER || currentMood == MOOD_G_BIG_PUPIL) {
        display.fillCircle(px + 8, py + ph - 8, 2, C_WHITE);
      }
    }
  }

  if (ih > 24 && (robotCharacter == CHAR_ROMANTIC || currentMood == MOOD_PRINCESS || currentMood == MOOD_BOW_KAWAII)) {
    if (isLeft) {
      display.drawLine(ix - 9, iy + 8, ix + 3, iy + 14, eyeCol);
      display.drawLine(ix - 11, iy + 20, ix + 1, iy + 24, eyeCol);
    } else {
      display.drawLine(ix + iw + 7, iy + 8, ix + iw - 5, iy + 14, eyeCol);
      display.drawLine(ix + iw + 9, iy + 20, ix + iw - 3, iy + 24, eyeCol);
    }
  }

  drawEyelidMask(e.x, e.y, e.w, e.h, currentMood, isLeft);
}
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 11Б ИЗ 16: ФИЗИКА ГЛАЗ
// =========================================================================
void updatePhysicsAndMood() {
  unsigned long now = millis();

  if (robotCharacter == CHAR_JOKER) {
    leftEye.k = rightEye.k = 0.22; leftEye.d = rightEye.d = 0.72;
    leftEye.pk = rightEye.pk = 0.18; leftEye.pd = rightEye.pd = 0.65;
    breathVal = abs(sin(now / 260.0)) * 7.0;
  } else if (robotCharacter == CHAR_SLEEPY) {
    leftEye.k = rightEye.k = 0.05; leftEye.d = rightEye.d = 0.45;
    leftEye.pk = rightEye.pk = 0.04; leftEye.pd = rightEye.pd = 0.40;
    breathVal = sin(now / 1400.0) * 2.0;
  } else if (robotCharacter == CHAR_CYBORG) {
    leftEye.k = rightEye.k = 0.35; leftEye.d = rightEye.d = 0.35;
    leftEye.pk = rightEye.pk = 0.35; leftEye.pd = rightEye.pd = 0.35;
    breathVal = 0;
  } else if (robotCharacter == CHAR_GRUMPY) {
    leftEye.k = rightEye.k = 0.25; leftEye.d = rightEye.d = 0.48;
    leftEye.pk = rightEye.pk = 0.22; leftEye.pd = rightEye.pd = 0.45;
    breathVal = sin(now / 900.0) * 1.5;
  } else {
    leftEye.k = rightEye.k = 0.12; leftEye.d = rightEye.d = 0.60;
    leftEye.pk = rightEye.pk = 0.08; leftEye.pd = rightEye.pd = 0.50;
    breathVal = sin(now / 750.0) * 3.5;
  }

  bool isCustomArtEye = (currentMood >= 54 || currentMood == MOOD_DEAD || currentMood == MOOD_HEART_EYES ||
    currentMood == MOOD_UWU || currentMood == MOOD_STAR_EYES || currentMood == MOOD_HAPPY_ARC ||
    currentMood == MOOD_MONEY || currentMood == MOOD_ROBOT_SCAN || currentMood == MOOD_HYPNO ||
    currentMood == MOOD_CAT_EYES || currentMood == MOOD_FLOWER_EYES || currentMood == MOOD_SPARKLE_GIRLY ||
    (currentMood >= MOOD_CAT_PURR && currentMood <= MOOD_CAT_SLEEP));

  if (now > leftEye.nextBlinkTime && !isCustomArtEye) {
    leftEye.blinking = rightEye.blinking = true;
    leftEye.lastBlink = now;
    if (robotCharacter == CHAR_SLEEPY) leftEye.nextBlinkTime = now + random(900, 2200);
    else if (robotCharacter == CHAR_GRUMPY) leftEye.nextBlinkTime = now + random(4500, 8000);
    else if (robotCharacter == CHAR_CYBORG) leftEye.nextBlinkTime = now + random(3000, 5000);
    else leftEye.nextBlinkTime = now + random(1800, 4800);
  }
  if (leftEye.blinking) {
    leftEye.targetH = rightEye.targetH = 4;
    int blinkDur = (robotCharacter == CHAR_SLEEPY) ? 320 : (robotCharacter == CHAR_CYBORG ? 65 : 120);
    if (now - leftEye.lastBlink > (unsigned long)blinkDur) leftEye.blinking = rightEye.blinking = false;
  }

  if (!leftEye.blinking && now - lastSaccade > saccadeInterval) {
    lastSaccade = now;
    float lx = 0, ly = 0;

    if (robotCharacter == CHAR_CYBORG) {
      saccadeInterval = random(600, 1800);
      if (random(0, 2) == 0) { lx = random(-16, 17); ly = 0; }
      else { lx = 0; ly = random(-12, 13); }
    } else if (robotCharacter == CHAR_SLEEPY) {
      saccadeInterval = random(2000, 4500);
      lx = random(-8, 9); ly = random(4, 14);
    } else if (robotCharacter == CHAR_JOKER) {
      saccadeInterval = random(350, 1200);
      lx = random(-15, 16); ly = random(-11, 12);
    } else if (robotCharacter == CHAR_ROMANTIC) {
      saccadeInterval = random(1200, 2800);
      lx = random(-12, 13); ly = random(-12, 3);
    } else {
      saccadeInterval = random(700, 2800);
      lx = random(-12, 13); ly = random(-8, 9);
    }

    if (currentMood == MOOD_G_SIDE_SMILE) { lx = 16; ly = -4; }
    leftEye.targetPupilX = rightEye.targetPupilX = lx;
    leftEye.targetPupilY = rightEye.targetPupilY = ly;

    if (currentMood == MOOD_CYCLOPS) {
      leftEye.targetX = 72 + lx * 0.4; leftEye.targetY = 66 + ly * 0.4;
    } else {
      leftEye.targetX = 32 + lx * 0.4; leftEye.targetY = 74 + ly * 0.4;
      rightEye.targetX = 136 + lx * 0.4; rightEye.targetY = 74 + ly * 0.4;
    }
  }

  if (!leftEye.blinking) {
    float baseW = 72, baseH = 76 + breathVal;
    if (robotCharacter == CHAR_ROMANTIC) { baseW = 68; baseH = 92 + breathVal; }
    else if (robotCharacter == CHAR_SLEEPY) { baseW = 78; baseH = 46 + breathVal; }
    else if (robotCharacter == CHAR_GRUMPY) { baseW = 76; baseH = 58 + breathVal; }
    else if (robotCharacter == CHAR_CYBORG) { baseW = 78; baseH = 62; }
    else if (robotCharacter == CHAR_JOKER)  { baseW = 74; baseH = 74 + breathVal; }

    if (currentMood == MOOD_CYCLOPS) { leftEye.targetW = 96; leftEye.targetH = 96; rightEye.targetW = 0; rightEye.targetH = 0; }
    else if (currentMood == MOOD_SURPRISED) { leftEye.targetW = rightEye.targetW = 62; leftEye.targetH = rightEye.targetH = 94; }
    else if (currentMood == MOOD_SLEEPY || currentMood == MOOD_TIRED) { leftEye.targetW = rightEye.targetW = 78; leftEye.targetH = rightEye.targetH = 44; }
    else if (currentMood == MOOD_G_CURIOUS) { leftEye.targetW = 84; leftEye.targetH = 88; rightEye.targetW = 54; rightEye.targetH = 56; }
    else if (robotCharacter == CHAR_JOKER && currentMood == MOOD_EXCITED) {
      leftEye.targetW = 78; leftEye.targetH = 82 + breathVal;
      rightEye.targetW = 66; rightEye.targetH = 68 - breathVal;
    } else {
      leftEye.targetW = rightEye.targetW = baseW;
      leftEye.targetH = rightEye.targetH = baseH;
    }
  }

  leftEye.update();
  rightEye.update();
}

void drawCatEarsAndWhiskers(uint16_t earColor) {
  display.fillTriangle(26, 62, 42, 24, 66, 62, earColor);
  display.fillTriangle(214, 62, 198, 24, 174, 62, earColor);
  display.drawLine(6, 124, 30, 128, C_WHITE); display.drawLine(6, 138, 30, 136, C_WHITE);
  display.drawLine(234, 124, 210, 128, C_WHITE); display.drawLine(234, 138, 210, 136, C_WHITE);
  display.fillTriangle(114, 146, 126, 146, 120, 154, C_PINK);
  display.drawLine(120, 154, 112, 162, C_WHITE); display.drawLine(112, 162, 106, 158, C_WHITE);
  display.drawLine(120, 154, 128, 162, C_WHITE); display.drawLine(128, 162, 134, 158, C_WHITE);
}

void drawMiniHeartAt(int cx, int cy, int r, uint16_t col) {
  display.fillCircle(cx - r / 2, cy, r / 2 + 1, col);
  display.fillCircle(cx + r / 2, cy, r / 2 + 1, col);
  display.fillTriangle(cx - r - 1, cy + 2, cx + r + 1, cy + 2, cx, cy + r + 4, col);
}

// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 12А ИЗ 16: ГЛАЗА И ЭМОЦИИ (1/2)
// =========================================================================
void drawEmoPage() {
  updatePhysicsAndMood();
  unsigned long now = millis();
  uint16_t col = getMoodEyeColor(currentMood);

  // Декоративные значки над глазами
  if (currentMood == MOOD_LOVE || currentMood == MOOD_BLUSH_HAPPY || currentMood == MOOD_CAT_PURR || currentMood == MOOD_G_KISS_WINK) display.drawBitmap(112, 10, bmp_heart, 16, 16, C_PINK);
  else if (currentMood == MOOD_SLEEPY || currentMood == MOOD_TIRED || currentMood == MOOD_CAT_SLEEP || currentMood == MOOD_G_HALF_DROOP) display.drawBitmap(210, 10, bmp_zzz, 16, 16, C_BLUE);
  else if (currentMood == MOOD_ANGRY || currentMood == MOOD_CAT_ANGRY || currentMood == MOOD_G_GLARE_NARROW) display.drawBitmap(112, 10, bmp_anger, 16, 16, C_RED);
  else if (currentMood == MOOD_CONFUSED || currentMood == MOOD_DIZZY || currentMood == MOOD_G_CURIOUS) display.drawBitmap(112, 10, bmp_question, 16, 16, C_YELLOW);
  else if (currentMood == MOOD_EXCITED || currentMood == MOOD_COOL || currentMood == MOOD_G_PARTY) display.drawBitmap(112, 10, bmp_star, 16, 16, C_YELLOW);
  else if (currentMood == MOOD_HAPPY || currentMood == MOOD_MUSIC || currentMood == MOOD_G_DANCE_BARS) display.drawBitmap(210, 10, bmp_note, 16, 16, C_EYE_CYAN);
  else if (currentMood == MOOD_DEVIL || currentMood == MOOD_VAMPIRE) display.drawBitmap(112, 10, bmp_horns, 16, 16, C_RED);
  else if (currentMood == MOOD_PRINCESS || currentMood == MOOD_G_CAT_ROYAL) display.drawBitmap(112, 10, bmp_crown, 16, 16, C_YELLOW);
  else if (currentMood == MOOD_BOW_KAWAII) display.drawBitmap(112, 10, bmp_bow, 16, 16, C_PINK);
  else if (currentMood == MOOD_BUTTERFLY) display.drawBitmap(112, (sin(now / 160.0) > 0) ? 8 : 14, bmp_butterfly, 16, 16, C_YELLOW);

  if (robotCharacter == CHAR_CAT && currentMood < 41) {
    drawCatEarsAndWhiskers(col);
  }

  if (currentMood == MOOD_HEART_EYES) {
    int p = (sin(now / 150.0) > 0) ? 4 : 0;
    drawMiniHeartAt(68, 96, 30 + p, C_PINK);
    drawMiniHeartAt(172, 96, 30 + p, C_PINK);
  } else if (currentMood == MOOD_DEAD) {
    for (int k = -4; k <= 4; k++) {
      display.drawLine(36 + k, 80, 96 + k, 140, C_RED); display.drawLine(96 + k, 80, 36 + k, 140, C_RED);
      display.drawLine(144 + k, 80, 204 + k, 140, C_RED); display.drawLine(204 + k, 80, 144 + k, 140, C_RED);
    }
  } else if (currentMood == MOOD_UWU) {
    display.drawCircle(66, 106, 24, C_PINK); display.fillRect(38, 78, 58, 30, C_BG);
    display.drawCircle(174, 106, 24, C_PINK); display.fillRect(146, 78, 58, 30, C_BG);
    for (int k = 0; k < 3; k++) {
      display.drawLine(104, 128 + k, 112, 140 + k, C_PINK); display.drawLine(112, 140 + k, 120, 130 + k, C_PINK);
      display.drawLine(120, 130 + k, 128, 140 + k, C_PINK); display.drawLine(128, 140 + k, 136, 128 + k, C_PINK);
    }
  } else if (currentMood == MOOD_STAR_EYES) {
    int p = (sin(now / 140.0) > 0) ? 4 : 0;
    int c[2] = { 68, 172 };
    for (int i = 0; i < 2; i++) {
      display.fillTriangle(c[i], 76 - p, c[i] - 24 - p, 120, c[i] + 24 + p, 120, C_YELLOW);
      display.fillTriangle(c[i], 136 + p, c[i] - 24 - p, 92, c[i] + 24 + p, 92, C_YELLOW);
    }
  } else if (currentMood == MOOD_MONEY) {
    display.setFont(&FreeSansBold18pt7b); display.setTextColor(C_GREEN);
    display.setCursor(54, 125); display.print("$"); display.setCursor(158, 125); display.print("$");
  } else if (currentMood == MOOD_HYPNO) {
    int ph = (now / 120) % 10;
    for (int i = 0; i < 2; i++) for (int r = 8 + ph; r <= 36; r += 10) display.drawCircle(i == 0 ? 68 : 172, 110, r, C_YELLOW);
  } else if (currentMood == MOOD_ROBOT_SCAN) {
    display.drawRect(28, 92, 76, 36, C_RED); display.drawRect(136, 92, 76, 36, C_RED);
    int sx = (int)((sin(now / 250.0) + 1.0) * 26.0);
    display.fillRect(34 + sx, 98, 16, 24, C_RED); display.fillRect(142 + sx, 98, 16, 24, C_RED);
  } else if (currentMood == MOOD_HAPPY_ARC) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      for (int k = 0; k < 5; k++) { display.drawLine(cx - 26, 120 + k, cx, 92 + k, C_EYE_CYAN); display.drawLine(cx, 92 + k, cx + 26, 120 + k, C_EYE_CYAN); }
    }
  } else if (currentMood == MOOD_CAT_EYES) {
    drawCatEarsAndWhiskers(C_EYE_GOLD);
    int slitW = 10 + (int)(sin(now / 400.0) * 4.0);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.fillCircle(cx, 110, 28, C_EYE_GOLD);
      display.fillRoundRect(cx - slitW / 2 + (int)(leftEye.pupilX * 0.8), 88, slitW, 44, slitW / 2, C_BG);
    }
  } else if (currentMood == MOOD_CAT_PURR) {
    drawCatEarsAndWhiskers(C_PINK);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      for (int k = 0; k < 5; k++) { display.drawLine(cx - 24, 118 + k, cx, 94 + k, C_PINK); display.drawLine(cx, 94 + k, cx + 24, 118 + k, C_PINK); }
    }
  } else if (currentMood == MOOD_CAT_HUNGRY) {
    drawCatEarsAndWhiskers(C_EYE_GOLD);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.fillCircle(cx, 108, 28, C_EYE_GOLD);
      display.fillCircle(cx, 108, 18, C_BG);
      display.fillCircle(cx + 6, 102, 6, C_WHITE);
    }
    display.fillTriangle(176, 188, 202, 178, 202, 198, C_EYE_CYAN);
    display.fillTriangle(202, 188, 216, 180, 216, 196, C_EYE_CYAN);
  } else if (currentMood == MOOD_CAT_ANGRY) {
    display.fillTriangle(14, 76, 44, 52, 66, 68, C_RED);
    display.fillTriangle(226, 76, 196, 52, 174, 68, C_RED);
    display.drawLine(6, 124, 30, 128, C_WHITE); display.drawLine(234, 124, 210, 128, C_WHITE);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.fillCircle(cx, 114, 26, C_RED);
      display.fillRect(cx - 4, 92, 8, 44, C_BG);
    }
    for (int k = 0; k < 20; k++) {
      display.drawLine(38, 86 + k, 102, 102 + k, C_BG);
      display.drawLine(138, 102 + k, 202, 86 + k, C_BG);
    }
  } else if (currentMood == MOOD_CAT_SLEEP) {
    drawCatEarsAndWhiskers(C_BLUE);
    display.fillRoundRect(42, 108, 52, 5, 2, C_BLUE);
    display.fillRoundRect(146, 108, 52, 5, 2, C_BLUE);
  } else if (currentMood == MOOD_FLOWER_EYES) {
    float a0 = now / 600.0;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      for (int p = 0; p < 6; p++) display.fillCircle(cx + (int)(cos(a0 + p * 1.047) * 22), 114 + (int)(sin(a0 + p * 1.047) * 22), 10, C_YELLOW);
      display.fillCircle(cx, 114, 12, C_BG); display.fillCircle(cx, 114, 6, C_ORANGE);
    }
  } else if (currentMood == MOOD_SPARKLE_GIRLY) {
    int rB = 32 + (int)(sin(now / 180.0) * 6.0);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.fillTriangle(cx, 114 - rB, cx - 10, 114, cx + 10, 114, C_PINK); display.fillTriangle(cx, 114 + rB, cx - 10, 114, cx + 10, 114, C_PINK);
      display.fillTriangle(cx - rB, 114, cx, 104, cx, 124, C_PINK); display.fillTriangle(cx + rB, 114, cx, 104, cx, 124, C_PINK);
    }
  } else if (currentMood == MOOD_G_CRAZY) {
    int off = (int)(sin(now / 130.0) * 8.0);
    display.fillCircle(68, 110 + off, 35, C_EYE_CYAN); display.fillCircle(68 - off, 110, 14, C_BG);
    display.fillCircle(172, 110 - off, 20, C_PINK); display.fillCircle(172 + off, 110, 8, C_BG);
  } else if (currentMood == MOOD_G_PARTY) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.fillCircle(cx, 112, 26, C_YELLOW); display.fillCircle(cx, 112, 12, C_BG);
    }
    uint16_t pCols[4] = { C_PINK, C_EYE_CYAN, C_GREEN, C_ORANGE };
    for (int k = 0; k < 10; k++) {
      int px = 20 + ((k * 37 + now / 12) % 200);
      int py = 30 + ((k * 53 + now / 9) % 160);
      display.fillRect(px, py, 5, 5, pCols[k % 4]);
    }
  } else if (currentMood == MOOD_G_LAUGH_XD) {
    for (int k = -2; k <= 2; k++) {
      display.drawLine(42, 86 + k, 88, 112 + k, C_YELLOW); display.drawLine(88, 112 + k, 42, 138 + k, C_YELLOW);
      display.drawLine(198, 86 + k, 152, 112 + k, C_YELLOW); display.drawLine(152, 112 + k, 198, 138 + k, C_YELLOW);
    }
  } else if (currentMood == MOOD_G_DANCE_BARS) {
    for (int b = 0; b < 8; b++) {
      int h = 16 + abs((int)(sin(now / 140.0 + b * 0.9) * 58));
      display.fillRoundRect(22 + b * 25, 150 - h, 18, h, 4, (b % 2 == 0) ? C_EYE_CYAN : C_PINK);
    }
  } else if (currentMood == MOOD_G_WINK_STAR) {
    display.fillRoundRect(34, 108, 66, 10, 4, C_EYE_GOLD);
    display.fillTriangle(172, 76, 146, 122, 198, 122, C_EYE_GOLD);
    display.fillTriangle(172, 138, 146, 92, 198, 92, C_EYE_GOLD);
  } else if (currentMood == MOOD_G_GLARE_NARROW) {
    display.fillRoundRect(28, 104, 78, 16, 4, C_ORANGE);
    display.fillRoundRect(134, 104, 78, 16, 4, C_ORANGE);
    display.fillRect(58, 106, 18, 12, C_BG);
    display.fillRect(164, 106, 18, 12, C_BG);
  }
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 12Б ИЗ 16: ГЛАЗА И ЭМОЦИИ (2/2)
// =========================================================================
  else if (currentMood == MOOD_G_FIRE_EYES) {
    int fl = (int)(sin(now / 90.0) * 6.0);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.fillCircle(cx, 122, 26, C_RED);
      display.fillTriangle(cx - 26, 122, cx + 26, 122, cx + fl, 72, C_RED);
      display.fillTriangle(cx - 14, 122, cx + 14, 122, cx - fl, 88, C_YELLOW);
    }
  } else if (currentMood == MOOD_G_SKULL_CROSS) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.drawCircle(cx, 112, 30, C_RED);
      for (int k = -2; k <= 2; k++) {
        display.drawLine(cx - 18 + k, 94, cx + 18 + k, 130, C_RED);
        display.drawLine(cx + 18 + k, 94, cx - 18 + k, 130, C_RED);
      }
    }
  } else if (currentMood == MOOD_G_ROLL_EYES) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.fillCircle(cx, 112, 32, C_ORANGE);
      display.fillCircle(cx, 88, 13, C_BG);
    }
  } else if (currentMood == MOOD_G_MOON_DREAM) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.fillCircle(cx, 112, 28, C_BLUE);
      display.fillCircle(cx + 12, 104, 24, C_BG);
    }
  } else if (currentMood == MOOD_G_CLOUD_DREAM) {
    display.drawBitmap(52, 96, bmp_clouds, 32, 32, C_BLUE);
    display.drawBitmap(156, 96, bmp_clouds, 32, 32, C_BLUE);
  } else if (currentMood == MOOD_G_MATRIX_RAIN) {
    for (int colX = 24; colX <= 216; colX += 16) {
      int yTop = 50 + ((colX * 7 + now / 10) % 110);
      display.fillRect(colX, yTop, 6, 28, C_GREEN);
      display.fillRect(colX, yTop + 22, 6, 6, C_WHITE);
    }
  } else if (currentMood == MOOD_G_TARGET_LOCK) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.drawCircle(cx, 112, 32, C_RED); display.drawCircle(cx, 112, 16, C_RED);
      display.drawLine(cx - 38, 112, cx + 38, 112, C_RED);
      display.drawLine(cx, 74, cx, 150, C_RED);
    }
  } else if (currentMood == MOOD_G_RADAR_CIRCLE) {
    float ang = now / 300.0;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.drawCircle(cx, 112, 32, C_GREEN); display.drawCircle(cx, 112, 18, C_GREEN);
      display.drawLine(cx, 112, cx + (int)(cos(ang) * 32), 112 + (int)(sin(ang) * 32), C_GREEN);
    }
  } else if (currentMood == MOOD_G_BATTERY_LOW) {
    for (int i = 0; i < 2; i++) {
      int bx = (i == 0) ? 36 : 140;
      display.drawRect(bx, 90, 62, 44, C_GREEN); display.fillRect(bx + 62, 102, 6, 20, C_GREEN);
      int bars = 1 + ((now / 400) % 3);
      for (int b = 0; b < bars; b++) display.fillRect(bx + 6 + b * 18, 96, 14, 32, C_GREEN);
    }
  } else if (currentMood == MOOD_G_LASER_BEAM) {
    display.fillRoundRect(20, 102, 200, 20, 8, C_RED);
    int lx = 26 + (int)((sin(now / 180.0) + 1.0) * 84.0);
    display.fillRect(lx, 105, 24, 14, C_WHITE);
  } else if (currentMood == MOOD_G_DOUBLE_HEART) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      drawMiniHeartAt(cx, 96, 30, C_PINK);
      drawMiniHeartAt(cx, 102, 16, C_BG);
    }
  } else if (currentMood == MOOD_G_LOVE_STRUCK) {
    drawMiniHeartAt(120, 96, 42, C_PINK);
    display.drawLine(44, 152, 196, 68, C_YELLOW);
    display.drawLine(45, 153, 197, 69, C_YELLOW);
    display.fillTriangle(196, 68, 182, 70, 192, 82, C_YELLOW);
  } else if (currentMood == MOOD_G_KISS_WINK) {
    display.fillRoundRect(34, 108, 64, 10, 4, C_PINK);
    display.fillCircle(172, 110, 28, C_PINK); display.fillCircle(172, 110, 12, C_BG);
    drawMiniHeartAt(120, 158, 12, C_RED);
  } else if (currentMood == MOOD_G_CAT_YARN) {
    drawCatEarsAndWhiskers(C_EYE_GOLD);
    int bx = 120 + (int)(sin(now / 350.0) * 65.0);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.fillCircle(cx, 108, 26, C_EYE_GOLD);
      display.fillCircle(cx + (bx - 120) / 8, 114, 11, C_BG);
    }
    display.fillCircle(bx, 186, 14, C_PINK);
    display.drawCircle(bx, 186, 14, C_WHITE);
  } else if (currentMood == MOOD_G_CAT_NIGHT) {
    drawCatEarsAndWhiskers(C_GREEN);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.fillCircle(cx, 110, 28, C_GREEN);
      display.fillRoundRect(cx - 3, 86, 6, 48, 3, C_BG);
    }
  } else if (currentMood == MOOD_G_CAT_SHOCK) {
    drawCatEarsAndWhiskers(C_EYE_GOLD);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.fillCircle(cx, 110, 30, C_EYE_GOLD);
      display.fillCircle(cx, 110, 7, C_BG);
    }
  } else if (currentMood == MOOD_G_CAT_LOVE) {
    drawCatEarsAndWhiskers(C_PINK);
    drawMiniHeartAt(68, 98, 24, C_PINK);
    drawMiniHeartAt(172, 98, 24, C_PINK);
  } else if (currentMood == MOOD_G_CAT_WINK) {
    drawCatEarsAndWhiskers(C_EYE_GOLD);
    display.fillCircle(68, 110, 28, C_EYE_GOLD);
    display.fillRoundRect(62, 88, 12, 44, 6, C_BG);
    display.fillRoundRect(144, 106, 56, 8, 4, C_EYE_GOLD);
  } else if (currentMood == MOOD_G_CAT_ROYAL) {
    drawCatEarsAndWhiskers(C_EYE_GOLD);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 68 : 172;
      display.fillCircle(cx, 110, 26, C_EYE_GOLD);
      display.fillCircle(cx, 110, 12, C_BG);
      display.fillCircle(cx + 5, 105, 4, C_WHITE);
    }
  } else if (currentMood == MOOD_CYCLOPS) {
    rightEye.w = rightEye.targetW = 0; drawUltraProEye(leftEye, true);
  } else {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    if (currentMood == MOOD_CRY || currentMood == MOOD_G_YAWN_TEAR) display.drawBitmap(50, 162 + (now / 120) % 16, bmp_tiny_drop, 8, 8, C_BLUE);
    if (currentMood == MOOD_G_SHY_BLUSH) {
      display.fillRoundRect(26, 152, 26, 10, 4, C_PINK);
      display.fillRoundRect(188, 152, 26, 10, 4, C_PINK);
    }
  }

  // Пасхалка «Режим турбо-мурчания» (5 быстрых тапов) или плашка смены характера
  extern unsigned long superCatUntil;
  if (now < superCatUntil) {
    uint16_t rainbow[6] = { C_RED, C_ORANGE, C_YELLOW, C_GREEN, C_EYE_CYAN, C_PINK };
    uint16_t rCol = rainbow[(now / 120) % 6];
    display.drawRoundRect(4, 4, 232, 232, 16, rCol);
    display.drawRoundRect(6, 6, 228, 228, 14, rainbow[((now / 120) + 2) % 6]);
    display.fillRoundRect(14, 198, 212, 30, 8, C_DARK_CARD);
    display.drawRoundRect(14, 198, 212, 30, 8, rCol);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(rCol);
    u8g2_for_adafruit_gfx.setCursor(38, 217);
    u8g2_for_adafruit_gfx.print("РЕЖИМ ТУРБО-МУРЧАНИЯ!");
  } else if (now < charBannerUntil) {
    display.fillRoundRect(10, 198, 220, 30, 8, C_DARK_CARD);
    display.drawRoundRect(10, 198, 220, 30, 8, col);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(38, 217);
    if (robotCharacter == CHAR_FRIENDLY) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ДРУЖЕЛЮБНЫЙ");
    if (robotCharacter == CHAR_JOKER)    u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВЕСЕЛЬЧАК");
    if (robotCharacter == CHAR_GRUMPY)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ВОРЧУН");
    if (robotCharacter == CHAR_SLEEPY)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: СОНЯ");
    if (robotCharacter == CHAR_CYBORG)   u8g2_for_adafruit_gfx.print("ХАРАКТЕР: КИБОРГ");
    if (robotCharacter == CHAR_ROMANTIC) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: РОМАНТИК");
    if (robotCharacter == CHAR_CAT)      u8g2_for_adafruit_gfx.print("ХАРАКТЕР: КОТ-БАТОН");
  }

  // Пасхалка пятницы 13-го
  struct tm tFri;
  if (getFastLocalTime(&tFri) && tFri.tm_wday == 5 && tFri.tm_mday == 13) {
    display.setFont(&FreeSansBold9pt7b);
    display.setTextColor(C_RED);
    display.setCursor(168, 22);
    display.print("FRI 13");
  }

  if ((tamaHunger < 20 || tamaHappy < 20) && ((now / 600) % 2 == 0)) {
    display.drawBitmap(12, 10, bmp_heart, 16, 16, C_PINK);
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 13А ИЗ 16: ЧАСЫ И МЕТЕО
// =========================================================================
void drawClock() {
  struct tm t;
  if (!getFastLocalTime(&t)) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(36, 120);
    u8g2_for_adafruit_gfx.print(isOfflineMode ? "Офлайн (нет NTP)" : "Синхронизация...");
    return;
  }
  bool isLeetTime = (t.tm_hour == 13 && t.tm_min == 37);
  if (isLeetTime) {
    display.fillRect(0, 0, 240, 26, C_GREEN);
    display.setFont(&FreeSansBold9pt7b); display.setTextColor(C_BG);
    display.setCursor(44, 19); display.print("13:37 // LEET CAT");
  }

  display.setTextColor(isLeetTime ? C_GREEN : C_CYAN);
  display.setFont(&FreeSansBold18pt7b);
  display.setTextSize(2);
  char timeStr[6]; sprintf(timeStr, "%02d:%02d", t.tm_hour, t.tm_min);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(timeStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, 118);
  display.print(timeStr);
  display.setTextSize(1);

  const char* fullDays[] = {"Воскресенье", "Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота"};
  const char* monGen[]   = {"января","февраля","марта","апреля","мая","июня","июля","августа","сентября","октября","ноября","декабря"};
  char dateLine[40];
  sprintf(dateLine, "%d %s", t.tm_mday, monGen[t.tm_mon]);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  int dw = u8g2_for_adafruit_gfx.getUTF8Width(dateLine);
  u8g2_for_adafruit_gfx.setCursor((240 - dw) / 2, 162);
  u8g2_for_adafruit_gfx.print(dateLine);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  int ww = u8g2_for_adafruit_gfx.getUTF8Width(fullDays[t.tm_wday]);
  u8g2_for_adafruit_gfx.setCursor((240 - ww) / 2, 188);
  u8g2_for_adafruit_gfx.print(fullDays[t.tm_wday]);

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(44, 224);
  u8g2_for_adafruit_gfx.print("1 тап: мировое");
}

void drawWorldClock() {
  time_t now = time(nullptr);
  struct tm mskTm, tokTm;
  setenv("TZ", "MSK-3", 1); tzset(); localtime_r(&now, &mskTm);
  setenv("TZ", "JST-9", 1); tzset(); localtime_r(&now, &tokTm);
  setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1); tzset();

  display.fillRect(0, 0, 240, 28, C_BLUE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(44, 20);
  u8g2_for_adafruit_gfx.print("МИРОВОЕ ВРЕМЯ");

  display.drawFastVLine(120, 36, 148, C_GRAY);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(28, 64);  u8g2_for_adafruit_gfx.print("МОСКВА");
  u8g2_for_adafruit_gfx.setCursor(154, 64); u8g2_for_adafruit_gfx.print("ТОКИО");

  display.setFont(&FreeSansBold18pt7b);
  display.setTextColor(C_WHITE);
  char mStr[10], tStr[10];
  sprintf(mStr, "%02d:%02d", mskTm.tm_hour, mskTm.tm_min);
  sprintf(tStr, "%02d:%02d", tokTm.tm_hour, tokTm.tm_min);
  display.setCursor(14, 128);  display.print(mStr);
  display.setCursor(134, 128); display.print(tStr);

  display.drawFastHLine(10, 192, 220, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(14, 218);
  if (isOfflineMode) u8g2_for_adafruit_gfx.print("Режим: Офлайн");
  else u8g2_for_adafruit_gfx.print("IP: " + WiFi.localIP().toString());
}

void drawWeatherCard() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(32, 120);
    u8g2_for_adafruit_gfx.print("Погода: Офлайн");
    return;
  }

  display.fillRect(0, 0, 240, 28, C_CYAN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  String c = city; c.toUpperCase();
  if (c.length() > 18) c = c.substring(0, 17) + ".";
  u8g2_for_adafruit_gfx.setCursor(12, 20);
  u8g2_for_adafruit_gfx.print(c);

  uint16_t iconCol = (weatherMain == "Clear") ? C_YELLOW : ((weatherMain == "Rain") ? C_BLUE : C_LIGHT);
  display.drawBitmap(186, 42, getBigIcon(weatherMain), 32, 32, iconCol);

  display.setFont(&FreeSansBold18pt7b);
  display.setTextSize(2);
  display.setTextColor(C_WHITE);
  int tempInt = (int)round(temperature);
  display.setCursor(12, 114);
  display.print(tempInt);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(String(tempInt).c_str(), 12, 114, &x1, &y1, &w, &h);
  display.drawCircle(x1 + w + 12, 68, 7, C_YELLOW);
  display.drawCircle(x1 + w + 12, 68, 6, C_YELLOW);
  display.setTextSize(1);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(12, 152);
  u8g2_for_adafruit_gfx.print("Влажность: "); u8g2_for_adafruit_gfx.print(humidity); u8g2_for_adafruit_gfx.print("%");

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(12, 176);
  u8g2_for_adafruit_gfx.print("Ощущается: "); u8g2_for_adafruit_gfx.print((int)round(feelsLike)); u8g2_for_adafruit_gfx.print(" C");

  display.drawFastHLine(10, 192, 220, C_GRAY);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(12, 218);
  u8g2_for_adafruit_gfx.print(weatherDesc + " (1 тап: Метео)");
}

void drawMeteoStationPage() {
  display.fillRect(0, 0, 240, 28, C_BLUE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(44, 20);
  u8g2_for_adafruit_gfx.print("МЕТЕОСТАНЦИЯ");

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(32, 125);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
    return;
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(14, 54);
  u8g2_for_adafruit_gfx.print("ДАВЛЕНИЕ:");

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  char bPress[24];
  sprintf(bPress, "%d мм рт. ст.", pressureMmHg);
  u8g2_for_adafruit_gfx.setCursor(14, 80);
  u8g2_for_adafruit_gfx.print(bPress);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setCursor(14, 102);
  if (pressureMmHg < 735)      { u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE); u8g2_for_adafruit_gfx.print("Пониженное (осадки)"); }
  else if (pressureMmHg > 758) { u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);   u8g2_for_adafruit_gfx.print("Повышенное (ясно)"); }
  else                         { u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);  u8g2_for_adafruit_gfx.print("Нормальное давление"); }

  display.drawFastHLine(10, 116, 220, C_GRAY);

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(14, 140);
  u8g2_for_adafruit_gfx.print("ВЕТЕР И НАПРАВЛЕНИЕ:");

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  char bWind[24];
  sprintf(bWind, "%.1f м/с (%s)", windSpeedMs, getWindDirText(windDirDeg).c_str());
  u8g2_for_adafruit_gfx.setCursor(14, 168);
  u8g2_for_adafruit_gfx.print(bWind);

  display.drawRoundRect(10, 192, 220, 36, 7, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(24, 215);
  u8g2_for_adafruit_gfx.print("1 тап: прогноз 3 дня");
}

void drawForecastPage() {
  display.fillRect(0, 0, 240, 28, C_CYAN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(32, 20);
  u8g2_for_adafruit_gfx.print("ПРОГНОЗ НА 3 ДНЯ");

  display.drawFastVLine(80, 34, 152, C_GRAY);
  display.drawFastVLine(160, 34, 152, C_GRAY);

  for (int i = 0; i < 3; i++) {
    int centerX = i * 80 + 40;
    String d = fcast[i].dayName.isEmpty() ? "..." : fcast[i].dayName;
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    int dw = u8g2_for_adafruit_gfx.getUTF8Width(d.c_str());
    u8g2_for_adafruit_gfx.setCursor(centerX - dw / 2, 62);
    u8g2_for_adafruit_gfx.print(d);

    uint16_t ic = (fcast[i].iconType == "Clear") ? C_YELLOW : ((fcast[i].iconType == "Rain") ? C_BLUE : C_LIGHT);
    display.drawBitmap(centerX - 8, 84, getMiniIcon(fcast[i].iconType), 16, 16, ic);

    display.setFont(&FreeSansBold12pt7b);
    display.setTextColor(C_WHITE);
    int16_t x1, y1; uint16_t w, h;
    display.getTextBounds(String(fcast[i].temp).c_str(), 0, 0, &x1, &y1, &w, &h);
    display.setCursor(centerX - (w / 2) - 4, 154);
    display.print(fcast[i].temp);
    display.drawCircle(centerX + (w / 2) + 4, 138, 3, C_YELLOW);
  }

  display.drawFastHLine(10, 192, 220, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(36, 218);
  u8g2_for_adafruit_gfx.print("1 тап: погода сейчас");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 13Б ИЗ 16: ШУТКИ, АРТ И К-Н-Б
// =========================================================================
int aiScrollX = 240;
int cachedScrollWidth = 220;
String lastScrolledText = "";
unsigned long lastScrollTick = 0;

void drawAiThoughtPage() {
  unsigned long now = millis();
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);

  if (aiThought != lastScrolledText) {
    lastScrolledText = aiThought;
    aiScrollX = 240;
    cachedScrollWidth = u8g2_for_adafruit_gfx.getUTF8Width(lastScrolledText.c_str());
    if (cachedScrollWidth < 60) cachedScrollWidth = lastScrolledText.length() * 10;
  }

  display.fillRect(0, 0, 240, 28, isOfflineMode ? C_ORANGE : C_PURPLE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(22, 20);
  u8g2_for_adafruit_gfx.print(isOfflineMode ? "ШУТКА КОТА-БАТОНА" : "ОТВЕТ / ШУТКА ИИ");

  display.fillRoundRect(6, 44, 228, 126, 8, C_DARK_CARD);
  display.drawRoundRect(6, 44, 228, 126, 8, C_PURPLE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(aiScrollX, 114);
  u8g2_for_adafruit_gfx.print(lastScrolledText);

  display.fillRect(0, 50, 8, 114, C_BG);
  display.fillRect(232, 50, 8, 114, C_BG);
  display.drawFastVLine(6, 50, 114, C_PURPLE);
  display.drawFastVLine(233, 50, 114, C_PURPLE);

  if (now - lastScrollTick > 22) {
    lastScrollTick = now;
    aiScrollX -= 4;
    if (aiScrollX < -cachedScrollWidth - 20) aiScrollX = 240;
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(36, 212);
  u8g2_for_adafruit_gfx.print("1 тап: новая шутка");
}

void drawAiCatPage() {
  if (!hasAiCat) {
    fetchAiCatArt("");
    lastUserInteraction = millis();
  }
  display.fillRect(0, 0, 240, 28, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(aiCatColor);
  int w = u8g2_for_adafruit_gfx.getUTF8Width(artStatus.c_str());
  u8g2_for_adafruit_gfx.setCursor(max(4, (240 - w) / 2), 20);
  u8g2_for_adafruit_gfx.print(artStatus);

  int scaleX = 6, scaleY = 8;
  int startX = (240 - 32 * scaleX) / 2;
  int startY = 48;
  display.drawRoundRect(startX - 6, startY - 6, 32 * scaleX + 12, 16 * scaleY + 12, 8, aiCatColor);

  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 32; x++)
      if (aiCatGrid[y][x]) display.fillRect(startX + x * scaleX, startY + y * scaleY, scaleX - 1, scaleY - 1, aiCatColor);

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(32, 218);
  u8g2_for_adafruit_gfx.print("1 тап: другой рисунок");
}

int rpsChoice = 0;
bool rpsSpinning = false;
unsigned long rpsSpinStart = 0;

void startRpsGame() {
  currentPage = 5;
  rpsSpinning = true;
  rpsSpinStart = millis();
  rpsChoice = random(0, 3);
  lastUserInteraction = millis();
}

void drawRpsPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 240, 28, C_ORANGE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(44, 20);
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
  uint16_t itemCol = (displayItem == 1) ? C_CYAN : (displayItem == 2 ? C_GREEN : C_YELLOW);

  int sc = 3, ox = 84, oy = 46;
  for (int r = 0; r < 24; r++) {
    for (int c = 0; c < 24; c++) {
      uint8_t byteVal = pgm_read_byte(&bmp[r * 3 + (c / 8)]);
      if (byteVal & (0x80 >> (c % 8))) {
        display.fillRect(ox + c * sc, oy + r * sc, sc, sc, itemCol);
      }
    }
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(itemCol);
  String showTxt = rpsSpinning ? "Думаю..." : label;
  int lw = u8g2_for_adafruit_gfx.getUTF8Width(showTxt.c_str());
  u8g2_for_adafruit_gfx.setCursor((240 - lw) / 2, 162);
  u8g2_for_adafruit_gfx.print(showTxt);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(32, 214);
  u8g2_for_adafruit_gfx.print("1 тап: сыграть ещё");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 14А ИЗ 16: КАЛЕНДАРЬ И КУБИКИ
// =========================================================================
int calMonthOffset = 0;

String getRuHolidayName(int d, int m) {
  if (m == 1 && d >= 1 && d <= 8) return (d == 7) ? "Рождество Христово" : "Новогодние каникулы";
  if (m == 2 && d == 23) return "День защитника Отечества";
  if (m == 3 && d == 8)  return "Международный женский день";
  if (m == 5 && d == 1)  return "Праздник Весны и Труда";
  if (m == 5 && d == 9)  return "День Победы";
  if (m == 6 && d == 12) return "День России";
  if (m == 7 && d == 6)  return "День рождения Кота-Батона!";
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
  int curY = 2026, curM = 12, curD = 11;
  if (getFastLocalTime(&t)) { curY = t.tm_year + 1900; curM = t.tm_mon + 1; curD = t.tm_mday; }

  int totalMonths = (curY * 12 + (curM - 1)) + calMonthOffset;
  int viewY = totalMonths / 12, viewM = (totalMonths % 12) + 1;
  const char* mNames[] = { "ЯНВАРЬ","ФЕВРАЛЬ","МАРТ","АПРЕЛЬ","МАЙ","ИЮНЬ","ИЮЛЬ","АВГУСТ","СЕНТЯБРЬ","ОКТЯБРЬ","НОЯБРЬ","ДЕКАБРЬ" };

  display.fillRect(0, 0, 240, 28, C_CYAN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(16, 20);
  u8g2_for_adafruit_gfx.print(mNames[viewM - 1]); u8g2_for_adafruit_gfx.print(" "); u8g2_for_adafruit_gfx.print(viewY);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_8x13_t_cyrillic);
  const char* wd[] = {"Пн", "Вт", "Ср", "Чт", "Пт", "Сб", "Вс"};
  for (int i = 0; i < 7; i++) {
    u8g2_for_adafruit_gfx.setForegroundColor(i >= 5 ? C_RED : C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(10 + i * 33, 46);
    u8g2_for_adafruit_gfx.print(wd[i]);
  }

  int firstWd = getWeekdayMon0(viewY, viewM, 1);
  int daysCount = getDaysInMonth(viewY, viewM);
  String activeHoliday = (calMonthOffset == 0) ? getRuHolidayName(curD, curM) : "";
  if (activeHoliday.isEmpty()) {
    for (int d = 1; d <= daysCount; d++) {
      String h = getRuHolidayName(d, viewM);
      if (!h.isEmpty()) { activeHoliday = String(d) + "." + String(viewM) + " " + h; break; }
    }
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  int row = 0, col = firstWd;
  for (int d = 1; d <= daysCount; d++) {
    int x = 8 + col * 33, y = 70 + row * 22;
    bool isToday = (calMonthOffset == 0 && d == curD);
    bool isHol = !getRuHolidayName(d, viewM).isEmpty();
    if (isToday) {
      display.fillRoundRect(x - 3, y - 14, 24, 18, 4, C_YELLOW);
      u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    } else {
      u8g2_for_adafruit_gfx.setForegroundColor((col >= 5 || isHol) ? C_RED : C_WHITE);
    }
    u8g2_for_adafruit_gfx.setCursor(x + (d < 10 ? 4 : 0), y);
    u8g2_for_adafruit_gfx.print(d);
    if (!isToday && isHol) display.fillCircle(x + 20, y - 10, 2, C_ORANGE);
    if (++col > 6) { col = 0; row++; }
  }

  display.drawFastHLine(10, 198, 220, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_8x13_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(!activeHoliday.isEmpty() ? C_YELLOW : C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(10, 220);
  u8g2_for_adafruit_gfx.print(!activeHoliday.isEmpty() ? activeHoliday : "1 тап: следующий месяц");
}

int diceD6Val = 6; bool diceD6Spin = false; unsigned long diceD6Start = 0;
void rollDiceD6() { currentPage = 8; diceD6Spin = true; diceD6Start = millis(); diceD6Val = random(1, 7); lastUserInteraction = millis(); }

void drawDiceD6Page() {
  unsigned long now = millis();
  display.fillRect(0, 0, 240, 28, C_GREEN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(52, 20);
  u8g2_for_adafruit_gfx.print("КУБИК D6 (1-6)");

  int val = diceD6Val;
  if (diceD6Spin) {
    if (now - diceD6Start < 800) { val = ((now - diceD6Start) / 80) % 6 + 1; playNote(500 + val * 90, 18); }
    else { diceD6Spin = false; playHappySound(); }
  }
  int cx = 120, cy = 114, r = 9;
  display.drawRoundRect(cx - 48, cy - 48, 96, 96, 14, C_WHITE);
  display.drawRoundRect(cx - 47, cy - 47, 94, 94, 13, C_WHITE);
  uint16_t dotCol = (val == 6) ? C_YELLOW : C_CYAN;
  if (val == 1 || val == 3 || val == 5) display.fillCircle(cx, cy, r, dotCol);
  if (val >= 2) { display.fillCircle(cx - 24, cy - 24, r, dotCol); display.fillCircle(cx + 24, cy + 24, r, dotCol); }
  if (val >= 4) { display.fillCircle(cx + 24, cy - 24, r, dotCol); display.fillCircle(cx - 24, cy + 24, r, dotCol); }
  if (val == 6) { display.fillCircle(cx - 24, cy, r, dotCol); display.fillCircle(cx + 24, cy, r, dotCol); }

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(44, 214);
  u8g2_for_adafruit_gfx.print("1 тап: бросить D6");
}

int coinVal = 0; bool coinSpin = false; unsigned long coinStart = 0;
void flipCoin() { currentPage = 9; coinSpin = true; coinStart = millis(); coinVal = random(0, 2); lastUserInteraction = millis(); }

void drawCoinPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 240, 28, C_YELLOW);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(28, 20);
  u8g2_for_adafruit_gfx.print("МОНЕТКА (ОРЁЛ/РЕШКА)");

  int val = coinVal;
  if (coinSpin) {
    if (now - coinStart < 850) { val = ((now - coinStart) / 85) % 2; playNote(700 + val * 250, 18); }
    else { coinSpin = false; playHappySound(); }
  }
  int rx = coinSpin ? (10 + abs((int)(sin(now / 60.0) * 42))) : 52;
  uint16_t cCol = (val == 0) ? C_YELLOW : C_ORANGE;
  display.drawCircle(120, 114, 54, cCol);
  display.drawRoundRect(120 - rx, 62, rx * 2, 104, rx, cCol);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(cCol);
  const char* sideTxt = (val == 0) ? "ОРЁЛ" : "РЕШКА";
  int sw = u8g2_for_adafruit_gfx.getUTF8Width(sideTxt);
  u8g2_for_adafruit_gfx.setCursor((240 - sw) / 2, 121);
  u8g2_for_adafruit_gfx.print(sideTxt);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(36, 214);
  u8g2_for_adafruit_gfx.print("1 тап: подбросить");
}

bool isDiceD20 = false; int dicePolyVal = 20; bool dicePolySpin = false; unsigned long dicePolyStart = 0;
void rollDicePoly(bool toggleType) {
  currentPage = 10;
  if (toggleType) isDiceD20 = !isDiceD20;
  dicePolySpin = true; dicePolyStart = millis();
  dicePolyVal = isDiceD20 ? random(1, 21) : random(1, 13);
  lastUserInteraction = millis();
}

void drawDicePolyPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 240, 28, C_ORANGE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(44, 20);
  u8g2_for_adafruit_gfx.print(isDiceD20 ? "КУБИК D20 (1-20)" : "КУБИК D12 (1-12)");

  int val = dicePolyVal;
  if (dicePolySpin) {
    if (now - dicePolyStart < 850) { val = ((now - dicePolyStart) / 60) % (isDiceD20 ? 20 : 12) + 1; playNote(550 + (val % 6) * 110, 18); }
    else { dicePolySpin = false; playHappySound(); }
  }
  display.drawRoundRect(66, 56, 108, 108, 20, C_ORANGE);
  display.drawRoundRect(67, 57, 106, 106, 19, C_ORANGE);

  display.setFont(&FreeSansBold18pt7b);
  display.setTextSize(2);
  display.setTextColor(val == (isDiceD20 ? 20 : 12) ? C_GREEN : C_WHITE);
  String s = String(val);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(s.c_str(), 0, 0, &x1, &y1, &w, &h);
  display.setCursor(120 - w / 2, 136);
  display.print(s);
  display.setTextSize(1);

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(24, 214);
  u8g2_for_adafruit_gfx.print("1:Бросок  2:D12/D20");
}

// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 14Б ИЗ 16: ВАЛЮТЫ И ЛУНА
// =========================================================================
void drawCurrencyPage() {
  unsigned long now = millis();
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED && (rateUsdRub <= 0.0 || now - lastRatesUpdate > 1800000UL)) {
    display.fillRect(0, 0, 240, 28, C_GREEN);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    u8g2_for_adafruit_gfx.setCursor(32, 20);
    u8g2_for_adafruit_gfx.print("ОБНОВЛЯЮ КУРСЫ...");
    pushFrame();
    fetchCurrencyRates();
    if (rateUsdRub <= 0.0 && rateEurRub <= 0.0 && rateCnyRub <= 0.0) {
      lastRatesUpdate = now - 1770000UL;
    }
    lastUserInteraction = millis();
  }

  display.fillRect(0, 0, 240, 28, C_GREEN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(56, 20);
  u8g2_for_adafruit_gfx.print("КУРСЫ ЦБ РФ");

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(32, 125);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
  } else {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(16, 74);
    u8g2_for_adafruit_gfx.print("$ USD: ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.print(rateUsdRub > 0 ? String(rateUsdRub, 2) + " ₽" : "Нет данных");

    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(16, 118);
    u8g2_for_adafruit_gfx.print("€ EUR: ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.print(rateEurRub > 0 ? String(rateEurRub, 2) + " ₽" : "Нет данных");

    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(16, 162);
    u8g2_for_adafruit_gfx.print("¥ CNY: ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.print(rateCnyRub > 0 ? String(rateCnyRub, 2) + " ₽" : "Нет данных");
  }
  display.drawFastHLine(10, 192, 220, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(44, 218);
  u8g2_for_adafruit_gfx.print("1 тап: обновить");
}

void drawMoonPhasePage() {
  struct tm t;
  int y = 2026, m = 12, d = 11;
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
  else if (phase < 0.28) phaseName = "Первая четверть";
  else if (phase < 0.47) phaseName = "Растущая Луна";
  else if (phase < 0.53) phaseName = "Полнолуние";
  else if (phase < 0.72) phaseName = "Убывающая Луна";
  else if (phase < 0.78) phaseName = "Послед. четверть";
  else phaseName = "Старая Луна";

  display.fillRect(0, 0, 240, 28, C_PURPLE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(64, 20);
  u8g2_for_adafruit_gfx.print("ФАЗЫ ЛУНЫ");

  // Графический диск Луны слева с фазовой тенью
  int cx = 56, cy = 114, R = 38;
  display.fillCircle(cx, cy, R, C_DARK_CARD);
  display.drawCircle(cx, cy, R, C_EYE_GOLD);
  double k = cos(phase * 2.0 * PI);
  for (int dy = -R; dy <= R; dy++) {
    int dxMax = (int)sqrt(R * R - dy * dy);
    int termX = (int)(dxMax * k);
    if (phase <= 0.5) {
      if (dxMax > termX) display.drawFastHLine(cx + termX, cy + dy, dxMax - termX, C_EYE_GOLD);
    } else {
      if (termX > -dxMax) display.drawFastHLine(cx - dxMax, cy + dy, termX + dxMax, C_EYE_GOLD);
    }
  }
  if (illum > 25) {
    display.fillCircle(cx + 10, cy - 8, 4, C_ORANGE);
    display.fillCircle(cx - 8, cy + 10, 3, C_ORANGE);
  }

  // Текстовые параметры справа от диска Луны
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(104, 86);
  u8g2_for_adafruit_gfx.print(phaseName);

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(104, 118);
  u8g2_for_adafruit_gfx.print("Свет: "); u8g2_for_adafruit_gfx.print(illum); u8g2_for_adafruit_gfx.print("%");

  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(104, 150);
  u8g2_for_adafruit_gfx.print("День: "); u8g2_for_adafruit_gfx.print(moonAge); u8g2_for_adafruit_gfx.print("/29");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 14В-1 ИЗ 16: ПРАЗДНИКИ (1/2)
// =========================================================================
const char* const yearEvents366[366] PROGMEM = {
  // ЯНВАРЬ (31 день: индексы 0..30)
  "ПРАЗДНИК|Новый год!", "ДАТА|День научной фантастики", "ДАТА|День рождения соломинки", "ДАТА|Всемирный день азбуки Брайля",
  "ДАТА|Междунар. разгрузочный день", "СОЧЕЛЬНИК|Рождественский сочельник", "ПРАЗДНИК|Рождество Христово", "ДАТА|День детского кино",
  "ДАТА|День хореографа", "ДАТА|День открытия метро в Лондоне", "ДАТА|День заповедников и нацпарков", "ДАТА|День работника прокуратуры РФ",
  "ПРАЗДНИК|День российской печати", "ТРАДИЦИЯ|Старый Новый год", "ДАТА|День образования Следств. комитета", "ДАТА|Всемирный день группы The Beatles",
  "ДАТА|День детских изобретений", "ДАТА|День прорыва блокады Ленинграда", "ТРАДИЦИЯ|Крещение Господне", "ДАТА|День Республики Крым",
  "ПРАЗДНИК|Международный день объятий", "ДАТА|День рождения воздушной кукурузы", "ДАТА|День ручного письма (почерка)", "ДАТА|Международный день эскимо",
  "ПРАЗДНИК|Татьянин день (День студентов)", "ДАТА|Международный день таможенника", "ПАМЯТЬ|Снятие блокады Ленинграда", "ДАТА|Международный день защиты данных",
  "ДАТА|День изобретения автомобиля", "ДАТА|День Деда Мороза и Снегурки", "ДАТА|Международный день ювелира",

  // ФЕВРАЛЬ (29 дней с учётом високосного года: индексы 31..59)
  "ДАТА|День лифтового хозяйства", "ПАМЯТЬ|День победы в Сталинградской битве", "ДАТА|Всемирный день борьбы с ненормат. лексикой", "ДАТА|День рождения резиновых калош",
  "ДАТА|День эрудита", "ДАТА|Международный день бармена", "ДАТА|День рождения огнетушителя", "ПРАЗДНИК|День российской науки",
  "ПРАЗДНИК|Международный день пиццы", "ПАМЯТЬ|День памяти А.С. Пушкина", "ДАТА|Всемирный день больного", "ДАТА|День рождения Дарвина",
  "ДАТА|Всемирный день радио", "ПРАЗДНИК|День всех влюблённых и книгодарения", "ПАМЯТЬ|День памяти воинов-интернационалистов", "ДАТА|День разведки ВМФ России",
  "ПРАЗДНИК|День спонтанного проявления доброты", "ДАТА|День транспортной полиции РФ", "ДАТА|Всемирный день защиты китов", "ДАТА|Всемирный день соц. справедливости",
  "ДАТА|Международный день родного языка", "ДАТА|День рождения компакт-диска", "ПРАЗДНИК|День защитника Отечества", "ДАТА|День рождения лотереи",
  "ДАТА|День открытия ДНК", "ДАТА|Всемирный день неторопливости", "ПРАЗДНИК|Международный день полярного медведя", "ДАТА|День рождения Калейдоскопа",
  "РЕДКИЙ ДЕНЬ|Високосный день (раз в 4 года!)",

  // МАРТ (31 день: индексы 60..90)
  "ПРАЗДНИК|Первый день весны и День кошек!", "ДАТА|Международный день спички", "ДАТА|Всемирный день дикой природы", "ДАТА|День рождения микрофона",
  "ДАТА|День рождения степлера", "ДАТА|Международный день зубного врача", "ДАТА|День рождения телефонного аппарата", "ПРАЗДНИК|Международный женский день",
  "ДАТА|День рождения Юрия Гагарина", "ДАТА|День архивов в России", "ДАТА|День работника органов наркоконтроля", "ДАТА|День запрета на уныние",
  "ДАТА|День открытия планеты Уран", "ДАТА|Международный день числа Пи", "ДАТА|Всемирный день защиты прав потребителей", "ДАТА|День рождения цветного ТВ",
  "ТРАДИЦИЯ|День святого Патрика", "ДАТА|День воссоединения Крыма с РФ", "ДАТА|День моряка-подводника РФ", "ПРАЗДНИК|Международный день счастья",
  "ДАТА|Всемирный день поэзии", "ДАТА|Всемирный день водных ресурсов", "ДАТА|Всемирный метеорологический день", "ДАТА|День штурманской службы ВВС",
  "ПРАЗДНИК|День работника культуры России", "ДАТА|Фиолетовый день (День поддержки)", "ПРАЗДНИК|Всемирный день театра", "ДАТА|День рождения стиральной машины",
  "ДАТА|День специалиста юридической службы", "ДАТА|День защиты Земли", "ДАТА|День рождения Эйфелевой башни",

  // АПРЕЛЬ (30 дней: индексы 91..120)
  "ЮМОР|День смеха и День птиц!", "ДАТА|Международный день детской книги", "ДАТА|День рождения мобильного телефона", "ДАТА|День веб-мастера (404)",
  "ДАТА|Международный день супа", "ДАТА|День рождения трамвая", "ДАТА|Всемирный день здоровья", "ДАТА|День российской анимации",
  "ДАТА|День рождения финского языка", "ДАТА|День брата и сестры", "ПАМЯТЬ|День освобождения узников концлагерей", "ПРАЗДНИК|День космонавтики (Полёт Гагарина!)",
  "ДАТА|Всемирный день рок-н-ролла", "ДАТА|День рождения Госавтоинспекции", "ДАТА|День специалиста по РЭБ России", "ДАТА|Всемирный день голоса",
  "ДАТА|День ветеранов органов внутр. дел", "ДАТА|Международный день памятников", "ДАТА|День российской полиграфии", "ДАТА|Национальный день донора в России",
  "ДАТА|День местного самоуправления РФ", "ДАТА|Международный день Матери-Земли", "ДАТА|Всемирный день книг и авторского права", "ДАТА|Международный день солидарности молодёжи",
  "ДАТА|Всемирный день пингвинов", "ПАМЯТЬ|День памяти погибших в радиац. авариях", "ДАТА|День российского парламентаризма", "ДАТА|День работников скорой помощи",
  "ДАТА|Международный день танца", "ПРАЗДНИК|День пожарной охраны России",

  // МАЙ (31 день: индексы 121..151)
  "ПРАЗДНИК|Праздник Весны и Труда", "ДАТА|День рождения Склифосовского", "ДАТА|Всемирный день солнца", "ДАТА|Международный день пожарных",
  "ДАТА|День водолаза в России", "ДАТА|День рождения В.А. Этуша", "ПРАЗДНИК|День радио и работников связи", "ДАТА|День оперативного работника УИС",
  "ПРАЗДНИК|День Великой Победы!", "ДАТА|Всемирный день движения для здоровья", "ДАТА|День рождения барона Мюнхгаузена", "ПРАЗДНИК|Международный день медицинских сестёр",
  "ДАТА|День Черноморского флота ВМФ РФ", "ДАТА|День фрилансера в России", "ПРАЗДНИК|Международный день семей", "ДАТА|День биографов",
  "ДАТА|Всемирный день электросвязи", "ДАТА|Международный день музеев", "ДАТА|День пионерии и русской печи", "ДАТА|Всемирный день метрологии и пчёл",
  "ДАТА|День полярника в России", "ДАТА|Международный день биоразнообразия", "ДАТА|Всемирный день черепахи", "ПРАЗДНИК|День славянской письменности и культуры",
  "ДАТА|День филолога в России", "ПРАЗДНИК|День российского предпринимательства", "ДАТА|Общероссийский день библиотек", "ПРАЗДНИК|День пограничника России",
  "ДАТА|День военного автомобилиста РФ", "ДАТА|Всемирный день борьбы с астмой", "ДАТА|День российской адвокатуры",

  // ИЮНЬ (30 дней: индексы 152..181)
  "ПРАЗДНИК|Первый день лета и День защиты детей!", "ДАТА|День здорового питания", "ДАТА|Всемирный день велосипеда", "ДАТА|День крановщика в России",
  "ДАТА|Всемирный день окружающей среды", "ПРАЗДНИК|Пушкинский день России (День рус. языка)", "ДАТА|День рождения видеомагнитофона", "ПРАЗДНИК|День социального работника РФ",
  "ПРАЗДНИК|Международный день друзей", "ДАТА|День рождения киностудии Союзмультфильм", "ДАТА|Общероссийский день рассеянного склероза", "ПРАЗДНИК|День России!",
  "ДАТА|День рождения булавки", "ДАТА|Всемирный день донора крови", "ДАТА|День создания юннатского движения", "ДАТА|День рождения Артека",
  "ДАТА|Всемирный день борьбы с опустыниванием", "ДАТА|День рождения службы военных сообщений", "ДАТА|День медицинского работника (трад.)", "ДАТА|Всемирный день беженцев",
  "ДАТА|День кинологических подразделений МВД", "ПАМЯТЬ|День памяти и скорби (Начало ВОВ)", "ДАТА|Международный Олимпийский день", "ДАТА|День рождения тепловоза",
  "ДАТА|День дружбы и единения славян", "ДАТА|Международный день борьбы с наркоманией", "ПРАЗДНИК|День молодёжи России", "ДАТА|День изобретателя и рационализатора",
  "ПАМЯТЬ|День партизан и подпольщиков", "ДАТА|День сотрудника службы охраны УИС",
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 14В-2А ИЗ 16: ПРАЗДНИКИ (2/2)
// =========================================================================
  // ИЮЛЬ (31 день: индексы 182..212)
  "ДАТА|День ветеранов боевых действий", "ДАТА|Международный день спортивного журналиста", "ПРАЗДНИК|День ГИБДД (ГАИ) МВД РФ", "ДАТА|День рождения бумажного пакетика",
  "ДАТА|День рождения бикини", "ПРАЗДНИК|День рождения Кота-Батона и День поцелуев!", "ДАТА|Иван Купала", "ПРАЗДНИК|День семьи, любви и верности",
  "ДАТА|День рождения грампластинки", "ДАТА|День воинской славы (Полтавская битва)", "ПРАЗДНИК|Всемирный день шоколада", "ДАТА|День фотографа и бортпроводника",
  "ДАТА|День рождения кубика Рубика", "ДАТА|День взятия Бастилии", "ДАТА|День гинеколога и смородины", "ДАТА|День рисования на асфальте",
  "ДАТА|День основания морской авиации ВМФ", "ДАТА|День рождения тетриса", "ДАТА|День пирожков с малиновым вареньем", "ПРАЗДНИК|Международный день шахмат",
  "ДАТА|День переучёта", "ДАТА|Всемирный день мозга", "ДАТА|Всемирный день китов и дельфинов", "ДАТА|День кадастрового инженера",
  "ДАТА|День сотрудника органов следствия РФ", "ДАТА|День парашютиста в России", "ДАТА|День рождения гамбургера", "ПРАЗДНИК|День Крещения Руси и День PR-специалиста",
  "ПРАЗДНИК|Международный день тигра", "ПРАЗДНИК|Международный день дружбы", "ДАТА|День рождения Гарри Поттера",

  // АВГУСТ (31 день: индексы 213..243)
  "ДАТА|День тыла Вооружённых Сил РФ", "ПРАЗДНИК|День Воздушно-десантных войск (ВДВ)", "ДАТА|День арбуза", "ДАТА|День рождения шампанского",
  "ПРАЗДНИК|Международный день светофора", "ДАТА|День Железнодорожных войск РФ", "ДАТА|День холостяка", "ПРАЗДНИК|Международный день альпинизма",
  "ДАТА|День воинской славы (Гангутское сражение)", "ДАТА|День рождения спичек", "ДАТА|День рождения телевизора", "ПРАЗДНИК|Международный день молодёжи",
  "ПРАЗДНИК|Международный день левшей", "ДАТА|Медовый Спас", "ПРАЗДНИК|День археолога", "ДАТА|День малинового варенья",
  "ДАТА|День рождения самовара", "ДАТА|День географа в России", "ДАТА|Яблочный Спас и Всемирный день фотографии", "ДАТА|День рождения Чебурашки",
  "ДАТА|День офицера России", "ПРАЗДНИК|День Государственного флага РФ", "ДАТА|День воинской славы (Курская битва)", "ДАТА|День рождения картофельных чипсов",
  "ДАТА|День рождения консервной банки", "ДАТА|День привлечения удачи", "ПРАЗДНИК|День российского кино", "ДАТА|Ореховый Спас",
  "ДАТА|День рождения мотоцикла", "ДАТА|Международный день китовой акулы", "ДАТА|День ветеринарного работника РФ",

  // СЕНТЯБРЬ (30 дней: индексы 244..273)
  "ПРАЗДНИК|День знаний (1 Сентября!)", "ДАТА|День российской гвардии", "ПАМЯТЬ|День солидарности в борьбе с терроризмом", "ДАТА|День специалиста по ядерному обеспечению",
  "ПРАЗДНИК|Международный день благотворительности", "ДАТА|День полётов над землёй", "ДАТА|День воинской славы (Бородинское сражение)", "ДАТА|Международный день грамотности",
  "ПРАЗДНИК|Международный день красоты", "ДАТА|Всемирный день предотвращения самоубийств", "ДАТА|День граненого стакана", "ДАТА|День семейного общения",
  "ПРАЗДНИК|День программиста (256-й день года!)", "ДАТА|День рождения рентгеновских лучей", "ДАТА|День рождения Гринпис", "ДАТА|Международный день охраны озонового слоя",
  "ДАТА|День секретаря в России", "ДАТА|День рождения электронной книги", "ПРАЗДНИК|День рождения смайлика :-)", "ДАТА|День рекрутера в России",
  "ДАТА|День воинской славы (Куликовская битва)", "ДАТА|Всемирный день без автомобиля", "ДАТА|День осеннего равноденствия", "ДАТА|Международный день караванщика",
  "ДАТА|День рождения комикса", "ДАТА|Всемирный день моря", "ПРАЗДНИК|День воспитателя и дошкольного работника", "ПРАЗДНИК|День работника атомной промышленности",
  "ДАТА|Всемирный день сердца", "ПРАЗДНИК|День интернета в России и День переводчика",

  // ОКТЯБРЬ (31 день: индексы 274..304)
  "ПРАЗДНИК|Международный день пожилых людей и музыки", "ПРАЗДНИК|День среднего профобразования РФ", "ДАТА|День отрядов мобильных особого назначения (ОМОН)", "ПРАЗДНИК|День космических войск и запуск 1-го спутника",
  "ПРАЗДНИК|День учителя!", "ДАТА|День российского страховщика", "ДАТА|День образования штабных подразделений МВД", "ДАТА|День командира надводного и подводного корабля",
  "ДАТА|Всемирный день почты", "ДАТА|Всемирный день психического здоровья", "ДАТА|Международный день девочек", "ДАТА|День кадрового работника в России",
  "ДАТА|День рождения Битлов и День без бюстгальтера", "ДАТА|Покров Пресвятой Богородицы", "ДАТА|Всемирный день мытья рук", "ПРАЗДНИК|Всемирный день хлеба и День шефа (Босса)",
  "ДАТА|Международный день борьбы за ликвидацию нищеты", "ДАТА|День рождения галстука", "ПРАЗДНИК|Всероссийский день лицеиста", "ДАТА|День военного связиста РФ",
  "ДАТА|День лабиринта", "ДАТА|Праздник Белых Журавлей", "ПРАЗДНИК|День работников рекламы в России", "ДАТА|День подразделений спецназа ВС РФ",
  "ПРАЗДНИК|День таможенника Российской Федерации", "ДАТА|Праздник приятных неожиданностей", "ДАТА|Всемирный день аудиовизуального наследия", "ПРАЗДНИК|День бабушек и дедушек в России",
  "ДАТА|День рождения комсомола и вневедомств. охраны", "ПРАЗДНИК|День тренера и День инженера-механика", "ПРАЗДНИК|Международный день Чёрного моря",

  // НОЯБРЬ (30 дней: индексы 305..334)
  "ДАТА|День судебного пристава РФ", "ДАТА|Международный день прекращения безнаказанности", "ДАТА|День рождения сэндвича", "ПРАЗДНИК|День народного единства!",
  "ДАТА|День военного разведчика в России", "ДАТА|Международный день памяти животных", "ДАТА|День Октябрьской революции 1917 года", "ДАТА|День рентгенолога и День Сибири",
  "ДАТА|Всемирный день качества", "ПРАЗДНИК|День сотрудника органов внутренних дел РФ", "ПРАЗДНИК|Всемирный день шопинга (11.11) и День экономиста", "ДАТА|Синичкин день",
  "ПРАЗДНИК|Всемирный день доброты", "ДАТА|День социолога в России", "ДАТА|Всероссийский день призывника", "ДАТА|Международный день толерантности",
  "ДАТА|День участковых уполномоченных полиции РФ", "ПРАЗДНИК|День рождения Деда Мороза!", "ПРАЗДНИК|День ракетных войск и артиллерии РФ", "ДАТА|Всемирный день ребёнка",
  "ПРАЗДНИК|Всемирный день телевидения и приветствий", "ДАТА|День психолога в России", "ДАТА|Международный день акварели", "ДАТА|День моржа",
  "ДАТА|Международный день борьбы за ликвидацию насилия", "ДАТА|Всемирный день информации", "ПРАЗДНИК|День морской пехоты России", "ДАТА|День рождения шариковой ручки",
  "ДАТА|День буквы «Ё»", "ПРАЗДНИК|Всемирный день домашних животных",

  // ДЕКАБРЬ (31 день: индексы 335..365)
  "ДАТА|Первый день зимы и Всерос. день хоккея", "ДАТА|День банковского работника России", "ПРАЗДНИК|День юриста и День Неизвестного Солдата", "ПРАЗДНИК|День заказов подарков Деду Морозу",
  "ПРАЗДНИК|День добровольца (волонтёра) в России", "ДАТА|День рождения микроволновой печи", "ДАТА|Международный день гражданской авиации", "ДАТА|День образования российского казначейства",
  "ПРАЗДНИК|День Героев Отечества в России", "ПРАЗДНИК|Всемирный день футбола", "ПРАЗДНИК|Международный день гор и танго", "ПРАЗДНИК|День Конституции Российской Федерации",
  "ДАТА|День медведя в России", "ДАТА|День чествования участников ликвидации на ЧАЭС", "ПРАЗДНИК|Международный день чая", "ДАТА|День покорения вершин",
  "ПРАЗДНИК|День Ракетных войск стратегического назначения", "ДАТА|День работников органов ЗАГС России", "ДАТА|День военной контрразведки РФ", "ПРАЗДНИК|День работника органов безопасности (ФСБ)",
  "ДАТА|День зимнего солнцестояния", "ПРАЗДНИК|День энергетика в России!", "ДАТА|День дальней авиации ВКС России", "ДАТА|День воинской славы (Взятие Измаила)",
  "ДАТА|День дарения ёлочных праздничных шаров", "ДАТА|День подарков (Boxing Day)", "ПРАЗДНИК|День спасателя Российской Федерации", "ПРАЗДНИК|Международный день кино",
  "ДАТА|День рождения виолончели", "ДАТА|День образования СССР (1922 год)", "ПРАЗДНИК|Канун Нового года (31 Декабря!)"
};
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 14В-2Б ИЗ 16: КАКОЙ ДЕНЬ
// =========================================================================
int getDayOfYear366(int m, int d) {
  static const int daysBeforeMonth[12] = { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335 };
  if (m < 1 || m > 12) return 0;
  int idx = daysBeforeMonth[m - 1] + (d - 1);
  return constrain(idx, 0, 365);
}

void drawTodayInfoPage() {
  struct tm t;
  int d = 11, m = 12, wday = 5;
  if (getFastLocalTime(&t)) { d = t.tm_mday; m = t.tm_mon + 1; wday = t.tm_wday; }

  const char* fullDays[7] = {"Воскресенье", "Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота"};
  const char* monGen[12]  = {"января","февраля","марта","апреля","мая","июня","июля","августа","сентября","октября","ноября","декабря"};

  int idx = getDayOfYear366(m, d);
  String rawEntry = String(FPSTR(yearEvents366[idx]));
  int sep = rawEntry.indexOf('|');
  String evType = (sep > 0) ? rawEntry.substring(0, sep) : "СЕГОДНЯ";
  String evTitle = (sep > 0) ? rawEntry.substring(sep + 1) : rawEntry;

  uint16_t hdrCol = (evType == "ПРАЗДНИК") ? C_ORANGE : ((evType == "ПАМЯТЬ") ? C_BLUE : C_CYAN);
  display.fillRect(0, 0, 240, 28, hdrCol);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(evType.c_str());
  u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 20);
  u8g2_for_adafruit_gfx.print(evType);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  String dateLine = String(d) + " " + String(monGen[m - 1]);
  int dw = u8g2_for_adafruit_gfx.getUTF8Width(dateLine.c_str());
  u8g2_for_adafruit_gfx.setCursor((240 - dw) / 2, 58);
  u8g2_for_adafruit_gfx.print(dateLine);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  int ww = u8g2_for_adafruit_gfx.getUTF8Width(fullDays[wday]);
  u8g2_for_adafruit_gfx.setCursor((240 - ww) / 2, 82);
  u8g2_for_adafruit_gfx.print(fullDays[wday]);

  display.drawFastHLine(12, 96, 216, C_GRAY);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  String words[12];
  int wCount = 0, start = 0;
  for (int i = 0; i <= (int)evTitle.length() && wCount < 12; i++) {
    if (i == (int)evTitle.length() || evTitle[i] == ' ') {
      if (i > start) words[wCount++] = evTitle.substring(start, i);
      start = i + 1;
    }
  }

  String lines[3] = {"", "", ""};
  int curLine = 0;
  for (int i = 0; i < wCount; i++) {
    String test = lines[curLine].isEmpty() ? words[i] : (lines[curLine] + " " + words[i]);
    if (u8g2_for_adafruit_gfx.getUTF8Width(test.c_str()) <= 224) lines[curLine] = test;
    else if (curLine < 2) { curLine++; lines[curLine] = words[i]; }
    else lines[curLine] += " " + words[i];
  }

  int lineCount = curLine + 1;
  int startY = (lineCount == 1) ? 156 : ((lineCount == 2) ? 142 : 128);
  for (int i = 0; i < lineCount; i++) {
    int lw = u8g2_for_adafruit_gfx.getUTF8Width(lines[i].c_str());
    u8g2_for_adafruit_gfx.setCursor(max(6, (240 - lw) / 2), startY + i * 28);
    u8g2_for_adafruit_gfx.print(lines[i]);
  }
}
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 14Г-1 ИЗ 16: СОЛНЦЕ И ФОТОЧАС
// =========================================================================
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

void drawSunInfoPage() {
  struct tm t;
  int y = 2026, m = 12, d = 11, curMin = 720, tzMin = 300;
  if (getFastLocalTime(&t)) {
    y = t.tm_year + 1900; m = t.tm_mon + 1; d = t.tm_mday;
    curMin = t.tm_hour * 60 + t.tm_min;
    time_t now = time(nullptr);
    struct tm utc; gmtime_r(&now, &utc);
    tzMin = (t.tm_hour - utc.tm_hour) * 60 + (t.tm_min - utc.tm_min);
    if (tzMin < -720) tzMin += 1440;
    if (tzMin > 720) tzMin -= 1440;
  }

  int sr = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 90.833, true);
  int ss = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 90.833, false);
  int sn = (sr + ((ss >= sr) ? (ss - sr) : (ss + 1440 - sr)) / 2) % 1440;
  int lenToday = (ss >= sr) ? (ss - sr) : (ss + 1440 - sr);

  u8g2_for_adafruit_gfx.setFontMode(1);

  if (sunSubPage == 0) {
    int prevD = (d > 1) ? (d - 1) : 28;
    int prevM = (d > 1) ? m : ((m > 1) ? m - 1 : 12);
    int srY = calcSolarEventMin(y, prevM, prevD, cityLat, cityLon, tzMin, 90.833, true);
    int ssY = calcSolarEventMin(y, prevM, prevD, cityLat, cityLon, tzMin, 90.833, false);
    int lenYesterday = (ssY >= srY) ? (ssY - srY) : (ssY + 1440 - srY);
    int diffMin = lenToday - lenYesterday;

    display.fillRect(0, 0, 240, 28, C_ORANGE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    u8g2_for_adafruit_gfx.setCursor(44, 20);
    u8g2_for_adafruit_gfx.print("СОЛНЦЕ И ДЕНЬ");

    int cx = 120, hy = 76, rx = 90, ry = 38;
    display.drawFastHLine(16, hy, 208, C_BLUE);
    for (int a = 0; a <= 180; a += 6) {
      float rad = a * PI / 180.0;
      display.fillCircle(cx - (int)(cos(rad) * rx), hy - (int)(sin(rad) * ry), 1, C_GRAY);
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
      display.fillCircle(cx, hy + 8, 4, C_BLUE);
    }

    char bSr[8], bSn[8], bSs[8];
    sprintf(bSr, "%02d:%02d", sr / 60, sr % 60);
    sprintf(bSn, "%02d:%02d", sn / 60, sn % 60);
    sprintf(bSs, "%02d:%02d", ss / 60, ss % 60);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_8x13_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(12, 102);  u8g2_for_adafruit_gfx.print("Восход");
    u8g2_for_adafruit_gfx.setCursor(98, 102);  u8g2_for_adafruit_gfx.print("Зенит");
    u8g2_for_adafruit_gfx.setCursor(180, 102); u8g2_for_adafruit_gfx.print("Закат");

    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(10, 124);  u8g2_for_adafruit_gfx.print(bSr);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(95, 124);  u8g2_for_adafruit_gfx.print(bSn);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(178, 124); u8g2_for_adafruit_gfx.print(bSs);

    display.drawFastHLine(10, 134, 220, C_GRAY);

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    char bLen[32];
    sprintf(bLen, "День: %02d ч %02d мин", lenToday / 60, lenToday % 60);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(14, 156);
    u8g2_for_adafruit_gfx.print(bLen);

    u8g2_for_adafruit_gfx.setForegroundColor(diffMin >= 0 ? C_GREEN : C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(14, 178);
    if (diffMin > 0)      { u8g2_for_adafruit_gfx.print("Вчера: +"); u8g2_for_adafruit_gfx.print(diffMin); u8g2_for_adafruit_gfx.print(" мин"); }
    else if (diffMin < 0) { u8g2_for_adafruit_gfx.print("Вчера: ");  u8g2_for_adafruit_gfx.print(diffMin); u8g2_for_adafruit_gfx.print(" мин"); }
    else                  { u8g2_for_adafruit_gfx.print("Солнцестояние"); }

    int remMin = isDay ? (ss - curMin) : ((curMin < sr) ? (sr - curMin) : (1440 - curMin + sr));
    char bRem[36];
    sprintf(bRem, "%s: %02dч %02dм", isDay ? "До заката" : "Рассвет", remMin / 60, remMin % 60);
    display.drawRoundRect(10, 192, 220, 36, 7, C_BLUE);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(24, 215);
    u8g2_for_adafruit_gfx.print(bRem);

  } else {
    int dawn = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, true);
    int dusk = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, false);
    int ghAm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, true);
    int ghPm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, false);
    int nightLen = 1440 - lenToday;

    display.fillRect(0, 0, 240, 28, C_PURPLE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(28, 20);
    u8g2_for_adafruit_gfx.print("СУМЕРКИ И ФОТОЧАС");

    char buf[36];
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(14, 52); u8g2_for_adafruit_gfx.print("УТРО:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    sprintf(buf, "Рассвет:      %02d:%02d", dawn / 60, dawn % 60);
    u8g2_for_adafruit_gfx.setCursor(14, 74); u8g2_for_adafruit_gfx.print(buf);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    sprintf(buf, "Фоточас:   до %02d:%02d", ghAm / 60, ghAm % 60);
    u8g2_for_adafruit_gfx.setCursor(14, 96); u8g2_for_adafruit_gfx.print(buf);

    display.drawFastHLine(10, 108, 220, C_GRAY);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(14, 130); u8g2_for_adafruit_gfx.print("ВЕЧЕР:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    sprintf(buf, "Фоточас:    с %02d:%02d", ghPm / 60, ghPm % 60);
    u8g2_for_adafruit_gfx.setCursor(14, 152); u8g2_for_adafruit_gfx.print(buf);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    sprintf(buf, "Темнота:      %02d:%02d", dusk / 60, dusk % 60);
    u8g2_for_adafruit_gfx.setCursor(14, 174); u8g2_for_adafruit_gfx.print(buf);

    sprintf(buf, "Ночь: %02d ч %02d мин", nightLen / 60, nightLen % 60);
    display.drawRoundRect(10, 192, 220, 36, 7, C_PURPLE);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(28, 215);
    u8g2_for_adafruit_gfx.print(buf);
  }
}
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 14Г-2 ИЗ 16: СИСТЕМНЫЙ МОНИТОР
// =========================================================================
void drawSystemMonitorPage() {
  display.fillRect(0, 0, 240, 28, C_GREEN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(32, 20);
  u8g2_for_adafruit_gfx.print("СИСТЕМНЫЙ МОНИТОР");

  char buf[40];

  // 1. Сигнал Wi-Fi
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(12, 50);
  u8g2_for_adafruit_gfx.print("WI-FI:");
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setCursor(74, 50);
    u8g2_for_adafruit_gfx.print("Офлайн");
  } else {
    int rssi = WiFi.RSSI();
    sprintf(buf, "%d dBm", rssi);
    u8g2_for_adafruit_gfx.setCursor(74, 50);
    u8g2_for_adafruit_gfx.print(buf);
    int bars = (rssi > -55) ? 4 : ((rssi > -67) ? 3 : ((rssi > -78) ? 2 : 1));
    for (int i = 0; i < 4; i++) {
      int bh = 5 + i * 4;
      display.fillRect(182 + i * 11, 52 - bh, 7, bh, (i < bars) ? C_GREEN : C_GRAY);
    }
  }

  // 2. IP-адрес
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(12, 74);
  u8g2_for_adafruit_gfx.print("IP:");
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(48, 74);
  u8g2_for_adafruit_gfx.print((!isOfflineMode && WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "192.168.4.1");

  display.drawFastHLine(10, 84, 220, C_GRAY);

  // 3. Температура чипа ESP32-C3
  float chipTemp = temperatureRead();
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(12, 106);
  u8g2_for_adafruit_gfx.print("CPU Темп.:");
  u8g2_for_adafruit_gfx.setForegroundColor(chipTemp > 65.0 ? C_RED : C_YELLOW);
  sprintf(buf, "%.1f C", chipTemp);
  u8g2_for_adafruit_gfx.setCursor(124, 106);
  u8g2_for_adafruit_gfx.print(buf);

  // 4. Свободная RAM
  uint32_t freeKb = ESP.getFreeHeap() / 1024;
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(12, 130);
  u8g2_for_adafruit_gfx.print("Своб. RAM:");
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  sprintf(buf, "%u КБ", freeKb);
  u8g2_for_adafruit_gfx.setCursor(124, 130);
  u8g2_for_adafruit_gfx.print(buf);

  // 5. Аптайм
  unsigned long upSec = millis() / 1000UL;
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(12, 154);
  u8g2_for_adafruit_gfx.print("Аптайм:");
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  sprintf(buf, "%lu ч %02lu мин", upSec / 3600UL, (upSec % 3600UL) / 60UL);
  u8g2_for_adafruit_gfx.setCursor(124, 154);
  u8g2_for_adafruit_gfx.print(buf);

  // 6. Индикатор микрофона INMP441
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(12, 178);
  u8g2_for_adafruit_gfx.print(micEnabled ? "Микрофон:" : "Микр. ВЫКЛ:");
  display.drawRect(114, 166, 114, 14, C_GRAY);
  int barW = map(micNoiseLevel, 0, 100, 0, 110);
  uint16_t micCol = (micNoiseLevel > 75) ? C_RED : ((micNoiseLevel > 40) ? C_YELLOW : C_CYAN);
  if (barW > 0) display.fillRect(116, 168, barW, 10, micCol);

  display.drawRoundRect(10, 192, 220, 36, 7, C_GREEN);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(28, 215);
  u8g2_for_adafruit_gfx.print("ESP32-C3 | I2S AUDIO");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 15А ИЗ 16: СКРИНСЕЙВЕРЫ (1/2)
// =========================================================================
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

int saverBag[9];
int saverBagPos = 99;
int lastShownSaver = -1;
int lastSaverCount = 0;

int getNextUniqueSaver(int totalSavers) {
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

void drawScreensaverMode() {
  unsigned long now = millis();
  int holidayCode = getHolidayScreenCode();
  int totalSavers = (holidayCode > 0) ? 9 : 8;

  if (screensaverType >= totalSavers || screensaverType < 0) {
    screensaverType = getNextUniqueSaver(totalSavers);
  }
  if (now - lastScreensaverSwitch > 30000UL) {
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(totalSavers);
  }

  // 0. Звёздный полёт (варп-прыжок)
  if (screensaverType == 0) {
    static int sx[36], sy[36], sz[36];
    static bool starsInit = false;
    if (!starsInit) {
      for (int i = 0; i < 36; i++) { sx[i] = random(-110, 111); sy[i] = random(-110, 111); sz[i] = random(10, 120); }
      starsInit = true;
    }
    for (int i = 0; i < 36; i++) {
      sz[i] -= 3;
      if (sz[i] < 8) { sx[i] = random(-110, 111); sy[i] = random(-110, 111); sz[i] = 120; }
      int px = 120 + (sx[i] * 70) / sz[i], py = 120 + (sy[i] * 70) / sz[i];
      if (px >= 2 && px < 236 && py >= 22 && py < 236) {
        uint16_t starCol = (sz[i] < 45) ? C_WHITE : ((sz[i] < 85) ? C_EYE_CYAN : C_GRAY);
        display.fillCircle(px, py, (sz[i] < 35) ? 2 : 1, starCol);
      } else { sx[i] = random(-110, 111); sy[i] = random(-110, 111); sz[i] = 120; }
    }
  // 1. Зелёная Матрица
  } else if (screensaverType == 1) {
    static int dropY[24];
    static bool matInit = false;
    if (!matInit) { for (int i = 0; i < 24; i++) dropY[i] = random(-200, 0); matInit = true; }
    display.setFont(NULL); display.setTextWrap(false);
    for (int i = 0; i < 24; i++) {
      dropY[i] += 5;
      if (dropY[i] > 250) dropY[i] = random(-100, 0);
      for (int k = 0; k < 6; k++) {
        int yy = dropY[i] - k * 12;
        if (yy >= 22 && yy < 230) {
          display.setTextColor(k == 0 ? C_WHITE : C_GREEN);
          display.setCursor(i * 10, yy);
          display.write((char)random(48, 91));
        }
      }
    }
  // 2. Летающий логотип KOT-BATON
  } else if (screensaverType == 2) {
    static float bx = 40, by = 50, vx = 2.6, vy = 2.1;
    static uint16_t dvdCol = C_EYE_CYAN;
    uint16_t cols[5] = { C_EYE_CYAN, C_PINK, C_YELLOW, C_GREEN, C_ORANGE };
    const int boxW = 128, boxH = 28;
    bx += vx; by += vy;
    if (bx <= 4 || bx >= (240 - boxW - 4)) { vx = -vx; dvdCol = cols[random(0, 5)]; }
    if (by <= 24 || by >= (240 - boxH - 4)) { vy = -vy; dvdCol = cols[random(0, 5)]; }
    display.fillRoundRect((int)bx, (int)by, boxW, boxH, 6, C_DARK_CARD);
    display.drawRoundRect((int)bx, (int)by, boxW, boxH, 6, dvdCol);
    display.setFont(&FreeSansBold9pt7b); display.setTextColor(dvdCol);
    int16_t x1, y1; uint16_t tw, th;
    display.getTextBounds("KOT-BATON", 0, 0, &x1, &y1, &tw, &th);
    display.setCursor((int)bx + (boxW - (int)tw) / 2 - x1, (int)by + 20);
    display.print("KOT-BATON");
  // 3. Неоновый эквалайзер
  } else if (screensaverType == 3) {
    float phase = now / 220.0;
    for (int x = 0; x < 240; x += 3) {
      int y1 = 120 + (int)(sin(x * 0.045 + phase) * 48.0);
      int y2 = 120 + (int)(cos(x * 0.035 - phase * 1.3) * 32.0);
      display.fillCircle(x, y1, 2, C_EYE_CYAN);
      display.drawLine(x, y2, x, 120, C_PINK);
    }
  // 4. Радар Кота-Батона
  } else if (screensaverType == 4) {
    int cx = 120, cy = 126;
    display.drawCircle(cx, cy, 88, C_GREEN);
    display.drawCircle(cx, cy, 56, C_GREEN);
    display.drawCircle(cx, cy, 24, C_GREEN);
    float ang = now / 450.0;
    display.drawLine(cx, cy, cx + (int)(cos(ang) * 88), cy + (int)(sin(ang) * 88), C_GREEN);
    if ((now / 300) % 2 == 0) display.fillCircle(cx + 38, cy - 32, 5, C_RED);
  // 5. Снегопад
  } else if (screensaverType == 5) {
    static int16_t snowX[30], snowY[30];
    static bool snowInit = false;
    if (!snowInit) {
      for (int i = 0; i < 30; i++) { snowX[i] = random(4, 236); snowY[i] = random(24, 240); }
      snowInit = true;
    }
    for (int i = 0; i < 30; i++) {
      snowY[i] += (i % 2) + 2;
      int drift = (int)(sin((now / 400.0) + i) * 2.5);
      if (snowY[i] > 238) { snowY[i] = 24; snowX[i] = random(4, 236); }
      int px = constrain(snowX[i] + drift, 2, 236);
      display.fillCircle(px, snowY[i], (i % 3 == 0) ? 2 : 1, (i % 2 == 0) ? C_WHITE : C_EYE_CYAN);
    }
  // 6. Кардиограмма пульса
  } else if (screensaverType == 6) {
    int scanX = (now / 10) % 240;
    for (int x = 0; x < 240; x++) {
      int dist = (scanX - x + 240) % 240;
      if (dist > 130) continue;
      int y = 128;
      int mod = x % 60;
      if (mod == 18) y = 114;
      else if (mod == 24) y = 140;
      else if (mod == 28) y = 64;
      else if (mod == 32) y = 178;
      else if (mod == 40) y = 108;
      display.drawPixel(x, y, C_RED);
      if (dist < 6) display.fillCircle(x, y, 3, C_RED);
    }
  // 7. Неоновый шарик
  } else if (screensaverType == 7) {
    static float px = 60, py = 60, pvx = 3.8, pvy = 3.1;
    float oldX = px, oldY = py;
    px += pvx; py += pvy;
    if (px <= 10 || px >= 228) pvx = -pvx;
    if (py <= 26 || py >= 228) pvy = -pvy;
    display.drawLine((int)oldX, (int)oldY, (int)px, (int)py, C_ORANGE);
    display.fillCircle((int)px, (int)py, 8, C_YELLOW);
  }
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 15Б ИЗ 16: СКРИНСЕЙВЕРЫ (2/2)
// =========================================================================
  else {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);

    if (holidayCode == 1) {
      for (int s = 0; s < 18; s++) {
        int sx = (s * 43 + now / 35) % 236 + 2;
        int sy = (s * 29 + now / 18) % 210 + 24;
        display.fillCircle(sx, sy, (s % 3 == 0) ? 2 : 1, C_WHITE);
      }
      int fwPhase = (now / 40) % 32;
      uint16_t fwCols[3] = { C_YELLOW, C_PINK, C_EYE_CYAN };
      for (int b = 0; b < 3; b++) {
        int fx = 46 + b * 74, fy = 54 + (b % 2) * 18;
        uint16_t fc = fwCols[(b + (now / 1280)) % 3];
        for (int a = 0; a < 8; a++) {
          float ang = a * 0.785;
          display.drawLine(fx, fy, fx + (int)(cos(ang) * fwPhase), fy + (int)(sin(ang) * fwPhase), fc);
        }
      }
      display.fillRoundRect(14, 114, 212, 52, 12, C_DARK_CARD);
      display.drawRoundRect(14, 114, 212, 52, 12, C_YELLOW);
      u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
      u8g2_for_adafruit_gfx.setCursor(46, 146);
      u8g2_for_adafruit_gfx.print("С НОВЫМ ГОДОМ!");

    } else if (holidayCode == 5) {
      int pulse = 18 + (int)(sin(now / 180.0) * 5.0);
      display.drawLine(120 - pulse, 58, 120 + pulse, 58, C_YELLOW);
      display.drawLine(120, 58 - pulse - 6, 120, 58 + pulse + 6, C_YELLOW);
      display.drawLine(120 - pulse / 2, 58 - pulse / 2, 120 + pulse / 2, 58 + pulse / 2, C_EYE_GOLD);
      display.drawLine(120 + pulse / 2, 58 - pulse / 2, 120 - pulse / 2, 58 + pulse / 2, C_EYE_GOLD);
      display.fillCircle(120, 58, 5, C_WHITE);
      for (int s = 0; s < 16; s++) {
        int sx = (s * 51) % 232 + 4;
        int sy = (s * 37 + now / 22) % 200 + 28;
        display.drawPixel(sx, sy, C_EYE_CYAN);
      }
      display.fillRoundRect(14, 114, 212, 52, 12, C_DARK_CARD);
      display.drawRoundRect(14, 114, 212, 52, 12, C_EYE_CYAN);
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(52, 146);
      u8g2_for_adafruit_gfx.print("С РОЖДЕСТВОМ!");

    } else if (holidayCode == 2) {
      int r = 24 + (int)(sin(now / 200.0) * 3.0);
      display.fillTriangle(120, 42 - r / 3, 120 - r, 78, 120 + r, 78, C_RED);
      display.fillTriangle(120, 90 + r / 3, 120 - r, 54, 120 + r, 54, C_RED);
      display.fillRoundRect(14, 114, 212, 52, 12, C_DARK_CARD);
      display.drawRoundRect(14, 114, 212, 52, 12, C_RED);
      u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
      u8g2_for_adafruit_gfx.setCursor(52, 146);
      u8g2_for_adafruit_gfx.print("С 23 ФЕВРАЛЯ!");

    } else if (holidayCode == 3) {
      for (int h = 0; h < 7; h++) {
        int hx = 24 + h * 32;
        int hy = 220 - ((h * 39 + now / 16) % 190);
        uint16_t hc = (h % 2 == 0) ? C_PINK : C_RED;
        display.fillCircle(hx - 4, hy, 4, hc);
        display.fillCircle(hx + 4, hy, 4, hc);
        display.fillTriangle(hx - 8, hy + 1, hx + 8, hy + 1, hx, hy + 10, hc);
      }
      display.fillRoundRect(20, 110, 200, 54, 12, C_DARK_CARD);
      display.drawRoundRect(20, 110, 200, 54, 12, C_PINK);
      u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
      u8g2_for_adafruit_gfx.setCursor(70, 143);
      u8g2_for_adafruit_gfx.print("С 8 МАРТА!");

    } else if (holidayCode == 4) {
      int rS = (now / 35) % 34;
      uint16_t sCol[3] = { C_RED, C_YELLOW, C_ORANGE };
      for (int k = 0; k < 12; k++) {
        float a = k * 0.523;
        display.fillCircle(120 + (int)(cos(a) * rS), 64 + (int)(sin(a) * rS), 2, sCol[k % 3]);
      }
      display.fillRoundRect(14, 110, 212, 52, 12, C_DARK_CARD);
      display.drawRoundRect(14, 110, 212, 52, 12, C_ORANGE);
      u8g2_for_adafruit_gfx.setForegroundColor(C_RED);
      u8g2_for_adafruit_gfx.setCursor(46, 142);
      u8g2_for_adafruit_gfx.print("С ДНЁМ ПОБЕДЫ!");
      display.fillRect(20, 184, 200, 22, C_ORANGE);
      display.fillRect(20, 188, 200, 3, C_BG);
      display.fillRect(20, 194, 200, 3, C_BG);
      display.fillRect(20, 200, 200, 3, C_BG);

    } else if (holidayCode == 6) {
      for (int x = 30; x < 210; x++) {
        int wave = (int)(sin(x * 0.06 + now / 180.0) * 5.0);
        display.drawFastVLine(x, 42 + wave, 14, C_WHITE);
        display.drawFastVLine(x, 56 + wave, 14, C_BLUE);
        display.drawFastVLine(x, 70 + wave, 14, C_RED);
      }
      display.fillRoundRect(14, 114, 212, 52, 12, C_DARK_CARD);
      display.drawRoundRect(14, 114, 212, 52, 12, C_EYE_CYAN);
      u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
      u8g2_for_adafruit_gfx.setCursor(46, 146);
      u8g2_for_adafruit_gfx.print("С ДНЁМ РОССИИ!");

    } else if (holidayCode == 7) {
      uint16_t cCols[4] = { C_YELLOW, C_PINK, C_EYE_CYAN, C_GREEN };
      for (int c = 0; c < 14; c++) {
        int cx = (c * 47 + now / 20) % 230 + 5;
        int cy = (c * 31 + now / 14) % 200 + 25;
        display.fillRect(cx, cy, 5, 5, cCols[c % 4]);
      }
      display.fillTriangle(86, 68, 96, 44, 108, 68, C_EYE_GOLD);
      display.fillTriangle(154, 68, 144, 44, 132, 68, C_EYE_GOLD);
      display.drawBitmap(112, 42, bmp_crown, 16, 16, C_YELLOW);
      display.fillRoundRect(10, 104, 220, 68, 12, C_DARK_CARD);
      display.drawRoundRect(10, 104, 220, 68, 12, C_EYE_GOLD);
      u8g2_for_adafruit_gfx.setForegroundColor(C_EYE_GOLD);
      u8g2_for_adafruit_gfx.setCursor(42, 132);
      u8g2_for_adafruit_gfx.print("С ДНЁМ РОЖДЕНИЯ,");
      u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
      u8g2_for_adafruit_gfx.setCursor(62, 158);
      u8g2_for_adafruit_gfx.print("КОТ-БАТОН!");
    }
  }

  // Верхняя строка времени и даты поверх любого скринсейвера
  struct tm tSaver;
  if (getFastLocalTime(&tSaver)) {
    char saverTimeStr[6], saverDateStr[12];
    sprintf(saverTimeStr, "%02d:%02d", tSaver.tm_hour, tSaver.tm_min);
    sprintf(saverDateStr, "%02d.%02d.%02d", tSaver.tm_mday, tSaver.tm_mon + 1, tSaver.tm_year % 100);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(8, 17);   u8g2_for_adafruit_gfx.print(saverTimeStr);
    u8g2_for_adafruit_gfx.setCursor(154, 17); u8g2_for_adafruit_gfx.print(saverDateStr);
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 16.1 ИЗ 16: ВЕБ-ПУЛЬТ (1/2)
// =========================================================================
const char WEB_HEAD[] PROGMEM = R"rawliteral(<!DOCTYPE html><html lang='ru'><head>
<meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>Kot-Baton App</title><style>
body{font-family:sans-serif;background:#0f172a;color:#f8fafc;margin:0;padding:12px;max-width:480px;margin:auto}
h2{text-align:center;color:#38bdf8;margin:4px 0 12px}
.card{background:#1e293b;border-radius:12px;padding:12px;margin-bottom:10px}
.title{font-size:11px;text-transform:uppercase;color:#94a3b8;margin-bottom:8px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.grid3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
button{background:#334155;color:#fff;border:none;padding:11px 6px;border-radius:9px;font-size:13px;font-weight:bold;cursor:pointer}
button:active{background:#0284c7}
.accent{background:#0284c7}.tama{background:#059669}.mute{background:#b45309}.danger{background:#be123c}
.row{display:flex;gap:8px;margin-bottom:8px}
input,select,textarea{flex:1;padding:10px;border-radius:9px;border:1px solid #475569;background:#0f172a;color:#fff;font-size:14px;width:100%;box-sizing:border-box}
textarea{min-height:60px;resize:vertical}
.send-btn{width:100%;padding:12px;font-size:15px;margin-top:6px}
#reply{margin-top:8px;padding:10px;border-radius:9px;background:#0f172a;border:1px solid #334155;font-size:14px;color:#e0f2fe;min-height:44px;white-space:pre-wrap;word-wrap:break-word}
.err-box{margin-top:8px;padding:9px;border-radius:9px;background:#450a0a;border:1px solid #ef4444;color:#fecaca;font-size:13px;display:none}
.st-txt{margin-top:6px;font-size:13px;color:#38bdf8}
</style></head><body><h2>Kot-Baton App</h2>
<div class='card'><div class='title'>Чат с Котом-Батоном</div>
<textarea id='msg' placeholder='Напишите вопрос...' onkeydown="if(event.key==='Enter'&&!event.shiftKey){event.preventDefault();sendChat();}"></textarea>
<button class='accent send-btn' onclick='sendChat()'>Отправить сообщение</button>
<div id='reply'>)rawliteral";

const char WEB_MID[] PROGMEM = R"rawliteral(</div><div id='aiErrBox' class='err-box'></div></div>
<div class='card'><div class='title'>API-ключ нейросети (ИИ)</div><div class='row'><select id='prov' onchange='loadProvKey()'>
<option value='0'>Z.ai GLM-4.5-Flash (Бесплатно)</option>
<option value='3'>GigaChat (Сбер)</option>
<option value='1'>DeepSeek</option>
<option value='2'>Alibaba Qwen</option>
</select></div><div class='row'><input id='apikey' type='text' placeholder='Вставьте API-ключ...'>
<button class='tama' style='width:auto;padding:0 14px' onclick='saveKey()'>Сохранить</button></div><div id='keyStatus' class='st-txt'></div></div>
<div class='card'><div class='title'>Тамагочи Кот-Батон</div><div class='grid3'>
<button class='tama' onclick="cmd('feed=1')">Рыбка (Еда)</button>
<button class='tama' onclick="cmd('play=1')">Клубок (Игра)</button>
<button class='tama' onclick="cmd('sleep=1')">Спать/Будить</button>
</div></div>
<div class='card'><div class='title'>Глаза, звук, тач и микрофон</div><div class='grid'>
<button class='accent' onclick="cmd('mood=1')">Сменить глаза</button>
<button class='accent' onclick="cmd('sound=1')">Мелодия</button>
<button class='accent' onclick="cmd('bright=1')">Яркость TFT</button>
<button id='muteBtn' class='tama' onclick='toggleMute()'>Звук: ВКЛ/ВЫКЛ</button>
<button id='touchBtn' class='tama' onclick='toggleTouch()'>Тач: ВКЛ/ВЫКЛ</button>
<button id='micBtn' class='tama' onclick='toggleMic()'>Микрофон: ВКЛ/ВЫКЛ</button>
</div></div>
<div class='card'><div class='title'>Все 16 экранов и скринсейвер</div><div class='grid3'>
<button onclick="cmd('page=0')">0. Глаза</button>
<button onclick="cmd('page=1')">1. Часы</button>
<button onclick="cmd('page=2')">2. Погода</button>
<button class='accent' onclick="cmd('joke=1')">3. Шутка ИИ</button>
<button class='accent' onclick="cmd('cat=1')">4. Пиксель-арт</button>
<button class='accent' onclick="cmd('rps=1')">5. Игра К-Н-Б</button>
<button class='tama' onclick="cmd('page=6')">6. Тамагочи</button>
<button onclick="cmd('page=7')">7. Календарь</button>
<button onclick="cmd('d6=1')">8. Кубик D6</button>
<button onclick="cmd('coin=1')">9. Монетка</button>
<button onclick="cmd('dpoly=1')">10. D12 / D20</button>
<button class='accent' onclick="cmd('page=11')">11. Валюты</button>
<button class='accent' onclick="cmd('page=12')">12. Фазы Луны</button>
<button class='accent' onclick="cmd('page=13')">13. Какой день</button>
<button class='accent' onclick="cmd('page=14')">14. Солнце</button>
<button class='tama' onclick="cmd('page=15')">15. Система</button>
<button onclick="cmd('dpoly_sw=1')">Смена D12/20</button>
<button class='accent' onclick="cmd('saver=1')">Скринсейвер</button>
</div></div>)rawliteral";
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 16.2 ИЗ 16: ВЕБ-ПУЛЬТ (2/2)
// =========================================================================
const char WEB_TAIL[] PROGMEM = R"rawliteral(<div class='card'><div class='title'>Свой рисунок для ИИ</div>
<div class='row'><input id='artPromptIn' placeholder='Что нарисовать? (сова, меч, череп)'></div>
<button class='accent' style='width:100%' onclick='genCustomArt()'>Нарисовать на экране</button></div>
<div class='card'><div class='title'>Характер Кота-Батона (7 режимов)</div><div class='grid3'>
<button class='tama' onclick="cmd('char=0')">Дружелюбный</button>
<button class='tama' onclick="cmd('char=1')">Весельчак</button>
<button class='tama' onclick="cmd('char=2')">Ворчун</button>
<button class='tama' onclick="cmd('char=3')">Соня</button>
<button class='tama' onclick="cmd('char=4')">Киборг</button>
<button class='tama' onclick="cmd('char=5')">Романтик</button>
</div><div style='margin-top:8px'>
<button class='tama' style='width:100%' onclick="cmd('char=6')">Кот-Батон (10 мордочек)</button>
</div></div>
<div class='card'><div class='title'>Город и погода</div>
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
<button class='tama' style='width:100%' onclick='saveCity()'>Применить город</button>
<div id='cityStatus' class='st-txt'></div></div>
<div class='card'><div class='title'>Настройка Wi-Fi</div>
<div class='row'><input id='wifiSsidIn' placeholder='Имя сети Wi-Fi'></div>
<div class='row'><input id='wifiPassIn' type='text' placeholder='Пароль от Wi-Fi'></div>
<button class='accent' style='width:100%' onclick='saveWifi()'>Сохранить Wi-Fi и перезагрузить</button>
<div id='wifiStatus' class='st-txt'></div>
<button class='danger' style='width:100%;margin-top:8px' onclick='resetWifi()'>Сбросить Wi-Fi</button></div>
<script>
let isWaitingChat=false;
function cmd(q){if(q==='joke=1')document.getElementById('reply').innerText='Генерирую шутку...';fetch('/cmd?'+q+'&t='+Date.now(),{cache:'no-store'}).catch(()=>{});}
async function genCustomArt(){let p=document.getElementById('artPromptIn').value.trim();if(!p)return;document.getElementById('artPromptIn').value='';await fetch('/customart?prompt='+encodeURIComponent(p),{cache:'no-store'});}
function pickPreset(){let v=document.getElementById('cityPreset').value;if(!v)return;let p=v.split('|');document.getElementById('cityIn').value=p[0];document.getElementById('tzIn').value=p[1];}
async function saveCity(){let c=document.getElementById('cityIn').value.trim();let z=document.getElementById('tzIn').value.trim();if(!c)return;document.getElementById('cityStatus').innerText='Обновляю...';let r=await fetch('/savecity?city='+encodeURIComponent(c)+'&tz='+encodeURIComponent(z),{cache:'no-store'});document.getElementById('cityStatus').innerText=await r.text();}
async function toggleMute(){let r=await(await fetch('/cmd?mute=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('muteBtn');b.innerText=(r==='MUTED')?'Звук: ВЫКЛ':'Звук: ВКЛ';b.className=(r==='MUTED')?'mute':'tama';}
async function toggleTouch(){let r=await(await fetch('/cmd?touch=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('touchBtn');b.innerText=(r==='LOCKED')?'Тач: ВЫКЛ (Блок)':'Тач: ВКЛ';b.className=(r==='LOCKED')?'mute':'tama';}
async function toggleMic(){let r=await(await fetch('/cmd?mic=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('micBtn');b.innerText=(r==='MIC_OFF')?'Микрофон: ВЫКЛ':'Микрофон: ВКЛ';b.className=(r==='MIC_OFF')?'mute':'tama';}
function updateAiUi(d){let rep=document.getElementById('reply');let eb=document.getElementById('aiErrBox');if(d.text&&rep.innerText!==d.text)rep.innerText=d.text;if(d.error&&d.error.length>0){eb.style.display='block';eb.innerText='Ошибка ИИ: '+d.error;}else{eb.style.display='none';eb.innerText='';}}
async function sendChat(){let m=document.getElementById('msg').value.trim();if(!m)return;let rep=document.getElementById('reply');let eb=document.getElementById('aiErrBox');isWaitingChat=true;rep.innerText='Кот-Батон думает...';eb.style.display='none';document.getElementById('msg').value='';await fetch('/chat?text='+encodeURIComponent(m),{cache:'no-store'});for(let i=0;i<15;i++){await new Promise(r=>setTimeout(r,1000));let d=await(await fetch('/status?t='+Date.now(),{cache:'no-store'})).json();if(!d.busy){updateAiUi(d);break;}}isWaitingChat=false;}
async function loadProvKey(){let p=document.getElementById('prov').value;document.getElementById('keyStatus').innerText='Загружаю...';let k=await(await fetch('/getkey?prov='+p,{cache:'no-store'})).text();document.getElementById('apikey').value=k;document.getElementById('keyStatus').innerText=k?'Ключ загружен':'Ключ не задан';}
async function saveKey(){let k=document.getElementById('apikey').value.trim();let p=document.getElementById('prov').value;document.getElementById('keyStatus').innerText='Сохраняю...';let r=await fetch('/savekey?prov='+p+'&key='+encodeURIComponent(k),{cache:'no-store'});document.getElementById('keyStatus').innerText=await r.text();}
async function saveWifi(){let s=document.getElementById('wifiSsidIn').value.trim();let p=document.getElementById('wifiPassIn').value;if(!s)return;document.getElementById('wifiStatus').innerText='Сохранено! Перезагрузка...';try{await fetch('/savewifi?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(p),{cache:'no-store'});}catch(e){}}
function resetWifi(){if(confirm('Сбросить Wi-Fi?'))fetch('/cmd?resetwifi=1',{cache:'no-store'});}
window.onload=async()=>{document.getElementById('prov').value=')rawliteral";

// Отдача веб-пульта напрямую из Flash PROGMEM с точным Content-Length (0 байт фрагментации RAM)
void handleAppPage() {
  String thoughtEsc = htmlEscape(aiThought);
  String provStr = String(aiProvider);
  const char* tailEnd = "';loadProvKey();};setInterval(async()=>{if(isWaitingChat)return;try{let d=await(await fetch('/status?t='+Date.now(),{cache:'no-store'})).json();if(!d.busy)updateAiUi(d);}catch(e){}},3500);</script></body></html>";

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
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 16.3 ИЗ 16: ОБРАБОТЧИКИ ВЕБ
// =========================================================================
bool pendingJokeRequest = false;
bool pendingCatArtRequest = false;
bool touchLocked = false;

void handleWebCmd() {
  unsigned long now = millis();
  lastUserInteraction = now;
  autoScreensaverActive = false;
  server.sendHeader("Connection", "close");

  if (server.hasArg("page")) {
    int p = server.arg("page").toInt();
    if (p >= 0 && p < TOTAL_PAGES) {
      if (currentPage == 1 && p == 1) clockSubPage = (clockSubPage + 1) % 2;
      else if (currentPage == 2 && p == 2) weatherSubPage = (weatherSubPage + 1) % 3;
      else if (currentPage == 7 && p == 7) calMonthOffset = (calMonthOffset + 1) % 12;
      else if (currentPage == 11 && p == 11) rateUsdRub = 0.0;
      else if (currentPage == 14 && p == 14) sunSubPage = (sunSubPage + 1) % 2;
      else { currentPage = p; clockSubPage = 0; weatherSubPage = 0; calMonthOffset = 0; sunSubPage = 0; }
      playTapSound();
    }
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
    charBannerUntil = now + 2500UL;
    playHappySound();
  }
  if (server.hasArg("sound")) {
    playRandomMelody();
  }
  if (server.hasArg("bright")) {
    highBrightness = !highBrightness;
    ledcWrite(0, highBrightness ? 255 : 65);
    playTapSound();
  }
  if (server.hasArg("mute")) {
    soundMuted = !soundMuted;
    prefs.begin("kotbaton", false);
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
  if (server.hasArg("mic")) {
    micEnabled = !micEnabled;
    prefs.begin("kotbaton", false);
    prefs.putBool("mic_en", micEnabled);
    prefs.end();
    playTapSound();
    server.send(200, "text/plain", micEnabled ? "MIC_ON" : "MIC_OFF");
    return;
  }
  if (server.hasArg("feed"))  { currentPage = 6; feedTamagotchi(); }
  if (server.hasArg("play"))  { currentPage = 6; playWithTamagotchi(); }
  if (server.hasArg("sleep")) { currentPage = 6; toggleSleepTamagotchi(); }
  if (server.hasArg("joke"))  { currentPage = 3; pendingJokeRequest = true; aiThought = "Генерирую шутку..."; playTapSound(); }
  if (server.hasArg("cat"))   { currentPage = 4; hasAiCat = false; pendingCustomArtPrompt = ""; pendingCatArtRequest = true; playTapSound(); }
  if (server.hasArg("rps"))   { startRpsGame(); }
  if (server.hasArg("d6"))    { rollDiceD6(); }
  if (server.hasArg("coin"))  { flipCoin(); }
  if (server.hasArg("dpoly")) { rollDicePoly(false); }
  if (server.hasArg("dpoly_sw")) rollDicePoly(true);
  if (server.hasArg("saver")) {
    autoScreensaverActive = true;
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(getHolidayScreenCode() > 0 ? 9 : 8);
    playTapSound();
  }
  if (server.hasArg("resetwifi")) {
    prefs.begin("kotbaton", false);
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

void handleWebChat() {
  lastUserInteraction = millis();
  autoScreensaverActive = false;
  server.sendHeader("Connection", "close");
  if (server.hasArg("text")) {
    pendingChatText = server.arg("text");
    pendingChatText.trim();
    if (pendingChatText.length() > 0) {
      pendingChatRequest = true;
      currentPage = 3;
      aiThought = "Думаю над ответом...";
    }
  }
  server.send(200, "text/plain", "OK");
}

void handleWebStatus() {
  server.sendHeader("Connection", "close");
  bool busy = pendingChatRequest || pendingJokeRequest || pendingCatArtRequest;
  JSONVar obj;
  obj["busy"] = busy;
  obj["text"] = aiThought;
  obj["error"] = lastAiError;
  server.send(200, "application/json", JSON.stringify(obj));
}

void handleCustomArt() {
  lastUserInteraction = millis();
  autoScreensaverActive = false;
  server.sendHeader("Connection", "close");
  if (server.hasArg("prompt")) {
    pendingCustomArtPrompt = server.arg("prompt");
    pendingCustomArtPrompt.trim();
    currentPage = 4;
    pendingCatArtRequest = true;
  }
  server.send(200, "text/plain", "OK");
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

void handleSaveCity() {
  server.sendHeader("Connection", "close");
  String newCity = server.hasArg("city") ? server.arg("city") : "";
  String newTz = server.hasArg("tz") ? server.arg("tz") : "";
  newCity.trim();
  newTz.trim();
  if (newCity.length() > 0) {
    city = newCity;
    if (newTz.length() > 0) tzString = newTz;
    cachedCoordsCity = "";
    saveConfig(wifiSsid, wifiPass, city, tzString);
    setenv("TZ", tzString.c_str(), 1); tzset();
    getWeatherAndForecast();
    lastWeatherUpdate = millis();
    currentPage = 2; weatherSubPage = 0; autoScreensaverActive = false; lastUserInteraction = millis();
    playHappySound();
    server.send(200, "text/plain; charset=utf-8", "Город: " + city + " (" + tzString + ")");
  } else {
    server.send(400, "text/plain; charset=utf-8", "Пустой город");
  }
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

void setupWebServerRoutes() {
  server.on("/", HTTP_GET, handleAppPage);
  server.on("/cmd", HTTP_GET, handleWebCmd);
  server.on("/chat", HTTP_GET, handleWebChat);
  server.on("/status", HTTP_GET, handleWebStatus);
  server.on("/customart", HTTP_GET, handleCustomArt);
  server.on("/getkey", HTTP_GET, handleGetKey);
  server.on("/savekey", HTTP_GET, handleSaveKey);
  server.on("/savecity", HTTP_GET, handleSaveCity);
  server.on("/savewifi", HTTP_GET, handleSaveWifi);
  server.begin();
}

// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 16.4 ИЗ 16: СЕНСОР И ПАСХАЛКИ
// =========================================================================
unsigned long superCatUntil = 0;
bool diagScreenActive = false;
String activeFortune = "";
unsigned long fortuneUntil = 0;

const char* const cookieFortunes[15] PROGMEM = {
  "Сегодня тебе крупно повезёт!",
  "Жди приятный сюрприз вечером.",
  "Самое время выпить вкусный чай!",
  "Твоя идея сработает на 100%.",
  "Кот одобряет твои планы, мяу!",
  "Сегодня день удачных покупок.",
  "Не забудь хорошо отдохнуть!",
  "Скоро придут отличные новости.",
  "Звёзды говорят: пора действовать!",
  "Удача сегодня на твоей стороне.",
  "Тебя ждёт весёлая встреча.",
  "Сделай паузу и улыбнись миру!",
  "Сегодня ты найдёшь то, что искал.",
  "Отличный день для новых побед!",
  "Погладь кота — и всё сложится!"
};

void drawDiagnosticsOverlay() {
  display.fillScreen(C_BG);
  display.fillRect(0, 0, 240, 28, C_GREEN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(34, 19);
  u8g2_for_adafruit_gfx.print("РЕНТГЕН ESP32-C3");

  display.fillRoundRect(10, 38, 220, 154, 10, C_DARK_CARD);
  display.drawRoundRect(10, 38, 220, 154, 10, C_GREEN);

  float chipTemp = temperatureRead();
  unsigned long upSec = millis() / 1000UL;
  int rssi = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;

  u8g2_for_adafruit_gfx.setForegroundColor(C_EYE_CYAN);
  u8g2_for_adafruit_gfx.setCursor(20, 64);
  u8g2_for_adafruit_gfx.print("Чип: ");
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.print(String(chipTemp, 1) + " °C");

  u8g2_for_adafruit_gfx.setForegroundColor(C_EYE_CYAN);
  u8g2_for_adafruit_gfx.setCursor(20, 92);
  u8g2_for_adafruit_gfx.print("RAM: ");
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.print(String(ESP.getFreeHeap() / 1024) + " КБ свободно");

  u8g2_for_adafruit_gfx.setForegroundColor(C_EYE_CYAN);
  u8g2_for_adafruit_gfx.setCursor(20, 120);
  u8g2_for_adafruit_gfx.print("Wi-Fi: ");
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.print(rssi != 0 ? (String(rssi) + " dBm") : "Офлайн");

  u8g2_for_adafruit_gfx.setForegroundColor(C_EYE_CYAN);
  u8g2_for_adafruit_gfx.setCursor(20, 148);
  u8g2_for_adafruit_gfx.print("Аптайм: ");
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.print(String(upSec / 60) + " мин " + String(upSec % 60) + " с");

  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(20, 176);
  u8g2_for_adafruit_gfx.print("Дружба с котом: " + String(affectionLevel) + "%");

  u8g2_for_adafruit_gfx.setForegroundColor(C_GRAY);
  u8g2_for_adafruit_gfx.setCursor(44, 220);
  u8g2_for_adafruit_gfx.print("Тап: закрыть рентген");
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
    saveAffection();
    playTapSound();
  } else if (currentPage == 1)  { clockSubPage = (clockSubPage + 1) % 2; playTapSound(); }
  else if (currentPage == 2)    { weatherSubPage = (weatherSubPage + 1) % 3; playTapSound(); }
  else if (currentPage == 3)    { pendingJokeRequest = true; playTapSound(); }
  else if (currentPage == 4)    { pendingCustomArtPrompt = ""; pendingCatArtRequest = true; playTapSound(); }
  else if (currentPage == 5)    startRpsGame();
  else if (currentPage == 6)    { if (tamaSleeping) toggleSleepTamagotchi(); else feedTamagotchi(); }
  else if (currentPage == 7)    { calMonthOffset = (calMonthOffset + 1) % 12; playTapSound(); }
  else if (currentPage == 8)    rollDiceD6();
  else if (currentPage == 9)    flipCoin();
  else if (currentPage == 10)   rollDicePoly(false);
  else if (currentPage == 11)   { rateUsdRub = 0.0; lastRatesUpdate = 0; playTapSound(); }
  else if (currentPage == 14)   { sunSubPage = (sunSubPage + 1) % 2; playTapSound(); }
  else playTapSound();
}

void handleDoubleTapAction() {
  if (currentPage == 6) playWithTamagotchi();
  else if (currentPage == 10) rollDicePoly(true);
  else {
    highBrightness = !highBrightness;
    ledcWrite(0, highBrightness ? 255 : 65);
    playTapSound();
  }
}

void handleTripleTapAction() {
  if (currentPage == 6) toggleSleepTamagotchi();
  else if (currentPage == 10) {
    activeFortune = String(FPSTR(cookieFortunes[random(0, 15)]));
    fortuneUntil = millis() + 4500UL;
    playSecretMelody();
  } else {
    currentPage = 0;
    setRobotCharacter(robotCharacter + 1);
    charBannerUntil = millis() + 2500UL;
    playHappySound();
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

  int rawRead = digitalRead(TOUCH_PIN);
  if (!idleLevelKnown) { idleLevel = rawRead; idleLevelKnown = true; }

  bool rawPressed = (rawRead != idleLevel);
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
  }

  // Удержание 4 сек: секретный оверлей «Рентген ESP32-C3»
  if (pinState && !isSuperLongHandled && (now - pressStartTime >= 4000UL)) {
    isSuperLongHandled = true;
    diagScreenActive = true;
    autoScreensaverActive = false;
    playR2D2Sound();
  }

  // Удержание 0.8 сек: переключение 16 экранов по кругу
  if (pinState && !isLongPressHandled && (now - pressStartTime >= LONG_PRESS_TIME)) {
    isLongPressHandled = true;
    tapCounter = 0;
    lastUserInteraction = now;

    if (autoScreensaverActive) {
      autoScreensaverActive = false;
      currentPage = 0;
      playHappySound();
      prevStableState = pinState;
      return;
    }

    currentPage = (currentPage + 1) % TOTAL_PAGES;
    if (currentPage == 1) {
      clockSubPage = 0;
      struct tm tCheck;
      if (getFastLocalTime(&tCheck) && tCheck.tm_hour == 13 && tCheck.tm_min == 37) playR2D2Sound();
    } else if (currentPage == 2) weatherSubPage = 0;
    else if (currentPage == 7) calMonthOffset = 0;
    else if (currentPage == 14) sunSubPage = 0;
    playTapSound();
  }

  if (!pinState && prevStableState) {
    bool wasTap = !isLongPressHandled && (now - pressStartTime >= 45);
    if (autoScreensaverActive) {
      if (wasTap) { autoScreensaverActive = false; lastUserInteraction = now; playTapSound(); }
    } else if (wasTap) {
      tapCounter++;
      lastTapTime = now;
      lastUserInteraction = now;
    }
  }

  if (tapCounter > 0 && !pinState && (now - lastTapTime > DOUBLE_TAP_DELAY)) {
    int count = tapCounter;
    tapCounter = 0;
    if (count >= 5 && currentPage == 0) {
      superCatUntil = millis() + 10000UL;
      currentMood = MOOD_STAR_EYES;
      playBatmanMelody();
    } else if (count == 1) handleSingleTapAction();
    else if (count == 2) handleDoubleTapAction();
    else handleTripleTapAction();
  }
  prevStableState = pinState;
}
// =========================================================================
// ПРОШИВКА KOT-BATON V4.1 ULTRA MERGE — ЧАСТЬ 16.5 ИЗ 16: SETUP() И LOOP()
// =========================================================================
void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());

  pinMode(TOUCH_PIN, INPUT);
  delay(50);

  // ШИМ-канал 0 для подсветки TFT_BLK (пин 5)
  ledcSetup(0, 5000, 8);
  ledcAttachPin(TFT_BLK, 0);
  ledcWrite(0, 255);

  // Инициализация I2S-аудио (MAX98357A + микрофон INMP441)
  initI2SAudio();

  // Инициализация цветного экрана ST7789 (поворот 0 = штырями ВВЕРХ)
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(SCREEN_WIDTH, SCREEN_HEIGHT, SPI_MODE3);
  tft.setRotation(0);
  tft.fillScreen(C_BG);

  u8g2_for_adafruit_gfx.begin(display);

  leftEye.init(32, 74, 72, 76);
  rightEye.init(136, 74, 72, 76);

  loadConfig();
  loadTamagotchi();
  setRobotCharacter(CHAR_CAT);

  if (smartConnectWiFi(false)) {
    configTime(0, 0, ntpServer1, ntpServer2, ntpServer3);
    setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
    tzset();
    MDNS.begin("kotbaton");
    setupWebServerRoutes();
    showWebAppAddressScreen();
    getWeatherAndForecast();
    lastWeatherUpdate = millis();
  } else if (isOfflineMode) {
    offlineThoughtIdx = getNextUniqueThoughtIdx();
    aiThought = getOfflineThoughtByIdx(offlineThoughtIdx);
  }

  lastUserInteraction = millis();
  lastRandomMood = millis();
}

void loop() {
  unsigned long now = millis();

  // Фоновая попытка переподключения к сохранённому Wi-Fi раз в 10 минут
  static unsigned long lastWifiRetry = 0;
  if (!inConfigMode && isOfflineMode && !wifiSsid.isEmpty() && (now - lastWifiRetry > 600000UL)) {
    lastWifiRetry = now;
    if (smartConnectWiFi(true)) {
      isOfflineMode = false;
      configTime(0, 0, ntpServer1, ntpServer2, ntpServer3);
      setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1);
      tzset();
      MDNS.begin("kotbaton");
      setupWebServerRoutes();
      getWeatherAndForecast();
      lastWeatherUpdate = millis();
    }
  }

  if (inConfigMode || (!isOfflineMode && WiFi.status() == WL_CONNECTED)) {
    server.handleClient();
  }
  if (inConfigMode) {
    delay(5);
    return;
  }

  processTouchSensor();
  processMicrophoneClap();
  updateTamagotchiNeeds();

  // Ночное приглушение подсветки экрана (21:30 - 06:30)
  static int lastNightState = -1;
  int currentNightState = isSilentNightTime() ? 1 : 0;
  if (currentNightState != lastNightState) {
    lastNightState = currentNightState;
    highBrightness = (currentNightState == 0);
    ledcWrite(0, highBrightness ? 255 : 25);
  }

  // Обработка фоновых запросов к нейросети (чат, шутка, пиксель-арт)
  if (pendingChatRequest) {
    String q = pendingChatText;
    pendingChatText = "";
    String prompt = "Ты милый и остроумный робот Кот-Батон. Ответь коротко (1-2 предложения, без смайлов и разметки) на сообщение: " + q;
    String ans = askAiAssistant(prompt, 10000, true, 260);
    if (ans.length() > 0) {
      aiThought = ans;
      currentPage = 3;
      playHappySound();
    } else if (lastAiError.length() > 0) {
      aiThought = "Ошибка ИИ: " + lastAiError;
    }
    pendingChatRequest = false;
    lastUserInteraction = millis();
  }

  if (pendingJokeRequest) {
    fetchAiThought();
    pendingJokeRequest = false;
    lastUserInteraction = millis();
  }

  if (pendingCatArtRequest) {
    String subj = pendingCustomArtPrompt;
    pendingCustomArtPrompt = "";
    fetchAiCatArt(subj);
    pendingCatArtRequest = false;
    lastUserInteraction = millis();
  }

  // Автообновление погоды каждые 30 минут
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED && (now - lastWeatherUpdate > 1800000UL)) {
    lastWeatherUpdate = now;
    getWeatherAndForecast();
  }

  // Почасовой мелодичный сигнал (днём)
  struct tm tNow;
  if (getFastLocalTime(&tNow)) {
    if (tNow.tm_min == 0 && tNow.tm_sec < 3 && tNow.tm_hour != lastChimeHour) {
      lastChimeHour = tNow.tm_hour;
      playHourlyMelody();
    }
  }

  now = millis();
  unsigned long idleElapsed = (now >= lastUserInteraction) ? (now - lastUserInteraction) : 0;

  // Автовозврат с любых экранов на мордочку кота через 35 сек бездействия
  if (!autoScreensaverActive && idleElapsed > 35000UL) {
    if (currentPage != 0 || clockSubPage != 0 || weatherSubPage != 0 || calMonthOffset != 0 || sunSubPage != 0) {
      currentPage = 0;
      clockSubPage = 0;
      weatherSubPage = 0;
      calMonthOffset = 0;
      sunSubPage = 0;
    }
  }

  // Запуск цветного скринсейвера через 90 сек бездействия
  if (!autoScreensaverActive && idleElapsed > SCREENSAVER_IDLE_MS) {
    autoScreensaverActive = true;
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(getHolidayScreenCode() > 0 ? 9 : 8);
  }

  // Автосмена выражения глаз на главном экране
  if (!autoScreensaverActive && currentPage == 0 && (now - lastRandomMood > AUTO_EYE_SHUFFLE_MS)) {
    lastRandomMood = now;
    currentMood = getNextCharacterMood();
  }

  display.fillScreen(C_BG);

  if (autoScreensaverActive) {
    drawScreensaverMode();
  } else {
    switch (currentPage) {
      case 0:  drawEmoPage(); break;
      case 1:  if (clockSubPage == 0) drawClock(); else drawWorldClock(); break;
      case 2:
        if (weatherSubPage == 0) drawWeatherCard();
        else if (weatherSubPage == 1) drawMeteoStationPage();
        else drawForecastPage();
        break;
      case 3:  drawAiThoughtPage(); break;
      case 4:  drawAiCatPage(); break;
      case 5:  drawRpsPage(); break;
      case 6:  drawTamagotchiPage(); break;
      case 7:  drawCalendarPage(); break;
      case 8:  drawDiceD6Page(); break;
      case 9:  drawCoinPage(); break;
      case 10: drawDicePolyPage(); break;
      case 11: drawCurrencyPage(); break;
      case 12: drawMoonPhasePage(); break;
      case 13: drawTodayInfoPage(); break;
      case 14: drawSunInfoPage(); break;
      case 15: drawSystemMonitorPage(); break;
      default: currentPage = 0; drawEmoPage(); break;
    }
  }

  // Оверлеи «Рентген ESP32-C3» или «Печенька судьбы»
  if (diagScreenActive) {
    drawDiagnosticsOverlay();
  } else if (millis() < fortuneUntil && activeFortune.length() > 0) {
    display.fillRoundRect(10, 74, 220, 92, 12, C_DARK_CARD);
    display.drawRoundRect(10, 74, 220, 92, 12, C_YELLOW);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(32, 98);
    u8g2_for_adafruit_gfx.print("ПЕЧЕНЬКА СУДЬБЫ:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    int fw = u8g2_for_adafruit_gfx.getUTF8Width(activeFortune.c_str());
    if (fw <= 204) {
      u8g2_for_adafruit_gfx.setCursor((240 - fw) / 2, 134);
      u8g2_for_adafruit_gfx.print(activeFortune);
    } else {
      int mid = activeFortune.indexOf(' ', activeFortune.length() / 2 - 3);
      if (mid < 0) mid = activeFortune.length() / 2;
      String l1 = activeFortune.substring(0, mid);
      String l2 = activeFortune.substring(mid + 1);
      u8g2_for_adafruit_gfx.setCursor(max(14, (240 - u8g2_for_adafruit_gfx.getUTF8Width(l1.c_str())) / 2), 124);
      u8g2_for_adafruit_gfx.print(l1);
      u8g2_for_adafruit_gfx.setCursor(max(14, (240 - u8g2_for_adafruit_gfx.getUTF8Width(l2.c_str())) / 2), 146);
      u8g2_for_adafruit_gfx.print(l2);
    }
  }

  pushFrame();
  delay(16);
}
