/*
 * =========================================================================
 * ПРОЕКТ: Умный настольный робот-помощник «Кот-Батон» (V7.2 M130T Family)
 * =========================================================================
 * ПЛАТА:   ESP32-C3 SuperMini + плата расширения (с разъёмом АКБ)
 * ЭКРАН:   M130T IPS TFT 1.3" 240x240, драйвер ST7789 (SPI без CS, штырями ВНИЗ)
 *          Пины: SCL=4, SDA=6, DC=3, RST=10, BLK=5, VCC=3.3V, GND=GND
 * ЗВУК:    Пьезоизлучатель / бузер (ШИМ ledcWriteTone, канал 1)
 *          Пины: (+) = GPIO 2, (-) = GND
 * УПРАВЛЕНИЕ: Сенсорная кнопка TTP223 (GPIO 7) + Веб-пульт (kotbaton.local)
 *             Логика нажатий в веб-пульте полностью повторяет тач-кнопку
 * БИБЛИОТЕКИ: Adafruit_GFX, Adafruit_ST7789, U8g2_for_Adafruit_GFX,
 *             Arduino_JSON
 *
 * 16 ЭКРАНОВ ПРОШИВКИ (240x240 RGB565):
 *  0. Глаза и эмоции (7 характеров, 70 крупных анимаций + пасхалки)
 *  1. Часы и дата + Мировое время (Москва / Токио)
 *  2. Погода (5 подэкранов: Сейчас, Метеостанция, 3 дня, Воздух/УФ, Магнитные бури)
 *  3. Чат и шутки от ИИ (крупная бегущая строка + автовозврат через 45 сек)
 *  4. Пиксель-арт ИИ (рассуждения ИИ + чистый арт по тапу + 16 рисунков)
 *  5. Игра «Камень — Ножницы — Бумага» (ручной запуск по тапу)
 *  6. Цифровой Кактус в горшке (рост LVL, полив, фитолампа, витамины)
 *  7. Календарь на любой месяц с праздниками РФ
 *  8. Игральный кубик D6 (1–6, бросок только по тапу)
 *  9. Монетка (Орёл / Решка, бросок только по тапу)
 * 10. Кубики D12 / D20 (бросок по тапу) + пасхалка «Печенька судьбы» (3 тапа)
 * 11. Курсы валют ЦБ РФ (USD, EUR, CNY)
 * 12. Фазы Луны (графический диск, освещённость, лунный день)
 * 13. «Какой сегодня день» (366 добрых детских и семейных дат в красивой рамке)
 * 14. «Солнце и день» (восход, зенит, закат) + «Сумерки и фоточас»
 * 15. Системный монитор (Wi-Fi, IP, CPU °C, RAM, аптайм)
 * + 8 умных скринсейверов (включая 3D-Звёздный полёт) + праздничный экран
 * =========================================================================
 */

// =========================================================================
// ПРОШИВКА KOT-BATON V7.2 — БЛОК 1 ИЗ 20: БИБЛИОТЕКИ, ПИНЫ И ПРОТОТИПЫ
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
#include "time.h"
#include <math.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSans9pt7b.h>

// Разрешение цветного экрана M130T 1.3" IPS TFT
#define SCREEN_WIDTH  240
#define SCREEN_HEIGHT 240

// Распиновка дисплея M130T ST7789 (установка штырями ВНИЗ, rotation = 0)
#define TFT_SCLK   4   // Тактирование SPI (SCL)
#define TFT_MOSI   6   // Данные SPI (SDA)
#define TFT_DC     3   // Выбор данные/команда (DC)
#define TFT_RST    10  // Сброс дисплея (RST)
#define TFT_CS     -1  // Пин CS на модуле M130T отсутствует
#define TFT_BLK    5   // Подсветка экрана (BLK, ШИМ-канал 0)

// Периферия на ESP32-C3 SuperMini
#define BUZZER_PIN 2   // Пьезобузер (+, ШИМ-канал 1)
#define TOUCH_PIN  7   // Сенсорная кнопка TTP223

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

// Объекты дисплея ST7789, экранного буфера (115 КБ RAM) и веб-сервера
Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16 display(SCREEN_WIDTH, SCREEN_HEIGHT);
U8G2_FOR_ADAFRUIT_GFX u8g2_for_adafruit_gfx;
WebServer server(80);

// Вывод готового кадра из оперативной памяти на дисплей M130T
void pushFrame() {
  tft.drawRGBBitmap(0, 0, display.getBuffer(), SCREEN_WIDTH, SCREEN_HEIGHT);
}

// Глобальные переменные состояния ИИ и сети
String aiThought = "Заряд 100%, мурчание в норме!";
String lastAiError = "";
unsigned long lastAiCallTime = 0;
bool isOfflineMode = false;
extern String tzString;

// Предварительные объявления функций (прототипы без дублей default-значений)
struct Eye;
void drawUltraProEye(Eye& e, bool isLeft);
void startRpsGame();
void drawAiThoughtPage();
void rollDiceD6();
void flipCoin();
void rollDicePoly(bool toggleType);
void showWebAppAddressScreen();
void fetchAiCatArt(String customSubject);
void setupWebServerRoutes();
int getNextUniqueSaver(int totalSavers);
bool smartConnectWiFi(bool silentBackground);

// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 2 ИЗ 20: БИТОВЫЕ ИКОНКИ (PROGMEM)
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
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 3 ИЗ 20: БУЗЕР (КАНАЛ 1) И 15 МЕЛОДИЙ
// =========================================================================
bool soundMuted = false; // Отключение звука из веб-пульта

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

// Воспроизведение ноты на пьезобузере (ШИМ-канал 1, канал 0 занят подсветкой TFT)
void playNote(int freq, int dur) {
  if (soundMuted || isSilentNightTime()) return;
  if (freq <= 0) {
    ledcWriteTone(1, 0);
    delay(dur);
    return;
  }
  ledcWriteTone(1, freq);
  delay(dur);
  ledcWriteTone(1, 0);
  delay((int)(dur * 0.15f));
}

// Набор из 15 мелодий и звуковых эффектов робота
void playHappySound()    { playNote(1046, 70); playNote(1319, 200); }
void playLevelUpMelody() { int n[] = { 1319, 1568, 2637, 2093, 2349, 3136 }; for (int i = 0; i < 6; i++) playNote(n[i], 60); }
void playSecretMelody()  { int n[] = { 1568, 1480, 1245, 880, 831, 1319, 1661, 2093 }; for (int i = 0; i < 8; i++) playNote(n[i], 65); }
void playMusicMelody()   { int n[] = { 523, 659, 784, 1047, 784, 1047 }; for (int i = 0; i < 6; i++) playNote(n[i], 60); }
void playHourlyMelody()  { playNote(659, 140); playNote(523, 140); playNote(587, 140); playNote(392, 260); }
void playTapSound()      { playNote(900, 28); }
void playR2D2Sound()     { int n[] = { 1800, 2400, 1400, 2900, 1600, 2200, 3100 }; for (int i = 0; i < 7; i++) playNote(n[i], 40); }
void playBatmanMelody()  { int n[] = { 294, 294, 277, 277, 262, 262, 277, 277, 294 }; int d[] = { 85, 85, 85, 85, 85, 85, 85, 85, 220 }; for (int i = 0; i < 9; i++) playNote(n[i], d[i]); }
void playPiratesMelody() { int n[] = { 330, 392, 440, 440, 440, 494, 523, 523 }; int d[] = { 75, 75, 120, 120, 75, 75, 120, 170 }; for (int i = 0; i < 8; i++) playNote(n[i], d[i]); }
void playPacmanMelody()  { int n[] = { 494, 1046, 740, 622, 1046, 740, 622 }; int d[] = { 70, 70, 70, 70, 45, 85, 150 }; for (int i = 0; i < 7; i++) playNote(n[i], d[i]); }
void playTetrisMelody()  { int n[] = { 659, 494, 523, 587, 523, 494, 440 }; int d[] = { 120, 70, 70, 120, 70, 70, 150 }; for (int i = 0; i < 7; i++) playNote(n[i], d[i]); }
void playMarioMelody()   { int n[] = { 659, 659, 0, 659, 0, 523, 659, 784, 392 }; int d[] = { 80, 80, 60, 80, 60, 80, 110, 160, 180 }; for (int i = 0; i < 9; i++) playNote(n[i], d[i]); }
void playImperialMarch() { int n[] = { 440, 440, 440, 349, 523, 440, 349, 523, 440 }; int d[] = { 170, 170, 170, 120, 55, 170, 120, 55, 260 }; for (int i = 0; i < 9; i++) playNote(n[i], d[i]); }
void playHarryPotter()   { int n[] = { 494, 659, 784, 740, 659, 988, 880, 740 }; int d[] = { 100, 150, 75, 100, 180, 100, 220, 220 }; for (int i = 0; i < 8; i++) playNote(n[i], d[i]); }
void playKuznechik()     { int n[] = { 440, 330, 440, 330, 440, 415, 415, 0, 415, 330, 415, 330, 415, 440 }; int d[] = { 90, 90, 90, 90, 90, 90, 130, 40, 90, 90, 90, 90, 90, 180 }; for (int i = 0; i < 14; i++) playNote(n[i], d[i]); }
void playYolochka()      { int n[] = { 392, 659, 659, 587, 659, 523, 392, 392, 392, 659, 659, 698, 880, 784 }; int d[] = { 110, 110, 110, 110, 110, 110, 140, 90, 110, 110, 110, 110, 110, 220 }; for (int i = 0; i < 14; i++) playNote(n[i], d[i]); }
void playNokiaTune()     { int n[] = { 1319, 1175, 740, 831, 1109, 988, 587, 659, 988, 880, 554, 659, 880 }; int d[] = { 70, 70, 130, 130, 70, 70, 130, 130, 70, 70, 130, 130, 240 }; for (int i = 0; i < 13; i++) playNote(n[i], d[i]); }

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
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 4 ИЗ 20: ХАРАКТЕРЫ И 70 ВЫРАЖЕНИЙ ГЛАЗ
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

// Набор из 10 уникальных выражений ГЛАЗ для каждого из 7 характеров
const int CHAR_MOODS[TOTAL_CHARS][10] = {
  { MOOD_NORMAL, MOOD_HAPPY, MOOD_SURPRISED, MOOD_WINK, MOOD_HAPPY_ARC, MOOD_G_SHY_BLUSH, MOOD_G_CURIOUS, MOOD_G_SIDE_SMILE, MOOD_G_BIG_PUPIL, MOOD_MUSIC },
  { MOOD_STAR_EYES, MOOD_G_LAUGH_XD, MOOD_G_CRAZY, MOOD_G_WINK_STAR, MOOD_HYPNO, MOOD_SPARKLE_GIRLY, MOOD_BOW_KAWAII, MOOD_EXCITED, MOOD_MONEY, MOOD_BLUSH_HAPPY },
  { MOOD_ANGRY, MOOD_G_FIRE_EYES, MOOD_G_GLARE_NARROW, MOOD_G_SKULL_CROSS, MOOD_G_ROLL_EYES, MOOD_DEVIL, MOOD_VAMPIRE, MOOD_SUSPICIOUS, MOOD_SMUG, MOOD_CONFUSED },
  { MOOD_SLEEPY, MOOD_G_HALF_DROOP, MOOD_G_MOON_DREAM, MOOD_G_YAWN_TEAR, MOOD_TIRED, MOOD_SAD, MOOD_CRY, MOOD_DIZZY, MOOD_CAT_SLEEP, MOOD_DEAD },
  { MOOD_CYCLOPS, MOOD_ROBOT_SCAN, MOOD_G_TARGET_LOCK, MOOD_G_RADAR_CIRCLE, MOOD_NORMAL, MOOD_COOL, MOOD_G_GLARE_NARROW, MOOD_SURPRISED, MOOD_ANGRY, MOOD_MONEY },
  { MOOD_HEART_EYES, MOOD_G_DOUBLE_HEART, MOOD_G_LOVE_STRUCK, MOOD_G_KISS_WINK, MOOD_LOVE, MOOD_PRINCESS, MOOD_FLOWER_EYES, MOOD_BUTTERFLY, MOOD_UWU, MOOD_SPARKLE_GIRLY },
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

// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 5 ИЗ 20: ФИЗИКА ГЛАЗ И НАСТРОЙКИ NVS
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

// Показатели качества воздуха, УФ-индекса и магнитных бурь (подэкраны Погоды)
int airAqi = 0;
float airPm25 = 0.0;
float uvIndexMax = 0.0;
float geomagKp = 0.0;
unsigned long lastAirGeoUpdate = 0;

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
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 6 ИЗ 20: ПОРТАЛ WI-FI И ЭКРАН IP (240x240)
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
  display.fillRect(0, 0, 240, 26, C_ORANGE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(46, 18);
  u8g2_for_adafruit_gfx.print("НАСТРОЙКА WI-FI");

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(14, 58);  u8g2_for_adafruit_gfx.print("Сеть: KotBaton-Setup");
  u8g2_for_adafruit_gfx.setCursor(14, 88);  u8g2_for_adafruit_gfx.print("Пароль: 12345678");
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(14, 128); u8g2_for_adafruit_gfx.print("Адрес: 192.168.4.1");
  pushFrame();
}

bool smartConnectWiFi(bool silentBackground) {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  if (!wifiSsid.isEmpty()) {
    if (!silentBackground) {
      display.fillScreen(C_BG);
      u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
      u8g2_for_adafruit_gfx.setFontMode(1);
      u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
      u8g2_for_adafruit_gfx.setCursor(32, 125);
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
    u8g2_for_adafruit_gfx.setCursor(52, 125);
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
      u8g2_for_adafruit_gfx.setCursor(58, 125);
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
  u8g2_for_adafruit_gfx.setCursor(44, 20);
  u8g2_for_adafruit_gfx.print("ВЕБ-ПУЛЬТ ГОТОВ");

  display.fillRoundRect(12, 46, 216, 138, 12, C_DARK_CARD);
  display.drawRoundRect(12, 46, 216, 138, 12, C_CYAN);

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(32, 72);
  u8g2_for_adafruit_gfx.print("Откройте в браузере:");

  display.setFont(&FreeSansBold12pt7b);
  display.setTextSize(1);
  display.setTextColor(C_CYAN);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(ipStr.c_str(), 0, 0, &x1, &y1, &w, &h);
  display.setCursor((240 - w) / 2 - 2, 110);
  display.print(ipStr);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(36, 146);
  u8g2_for_adafruit_gfx.print(proto + "kotbaton.local");

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(36, 172);
  u8g2_for_adafruit_gfx.print("WiFi: " + WiFi.SSID().substring(0, 14));

  pushFrame();
  playHappySound();
  delay(3800);
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 7 ИЗ 20: ПОГОДА, ВОЗДУХ, МАГН. БУРИ И ЦБ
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
    http.addHeader("User-Agent", "KotBatonESP32/7.1");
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

void fetchAirAndGeomag() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) return;
  String dot = ".", proto = "https"; proto += "://";

  // 1. Качество воздуха (AQI, PM2.5) и УФ-индекс (Open-Meteo Air Quality)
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

  // 2. Геомагнитная обстановка / Магнитные бури (индекс Kp из NOAA SWPC)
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
        if (kp >= 0.0 && kp <= 9.5) geomagKp = kp;
      }
    }
  }
  lastAirGeoUpdate = millis();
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
    if (invUsd > 0.0001) rateUsdRub = 1.0 / invUsd;
    if (invEur > 0.0001) rateEurRub = 1.0 / invEur;
    if (invCny > 0.0001) rateCnyRub = 1.0 / invCny;
  }
  lastRatesUpdate = millis();
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 8А ИЗ 20: ЗАПРОСЫ К НЕЙРОСЕТЯМ ИИ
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
// allowThinking = true используется для пиксель-арта, чтобы ИИ мог продумать рисунок 16x16
String askAiAssistant(String prompt, int timeoutMs, bool bypassCooldown = false, int maxTokens = 500, bool allowThinking = false) {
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

  int safeTimeout = constrain(timeoutMs, 6000, 12000);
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
      if (JSON.typeof(resp["choices"]) == "array" && resp["choices"].length() > 0) {
        String result = "";
        if (JSON.typeof(resp["choices"][0]["message"]["content"]) == "string") {
          result = (const char*)resp["choices"][0]["message"]["content"];
        }
        // Вырезаем любые скрытые теги размышлений <think>...</think>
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
      lastAiError = (code < 0) ? ("Таймаут " + apiHost) : parseApiErrorMessage(payload, code);
      if (code == 401 && aiProvider == 3) gigaAccessToken = "";
    }
  } else {
    lastAiError = "Ошибка HTTPS";
  }
  return "";
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 8Б ИЗ 20: 30 ОБНОВЛЁННЫХ ШУТОК (PROGMEM)
// =========================================================================
const char* const offlineThoughtsList[30] PROGMEM = {
  "Заряд 100%, усы на месте, мурчание в пределах нормы!",
  "Людям утром нужен кофе, а мне — чистые 3.3 Вольта и вискас.",
  "Не забудь полить кактус на 6-м экране — он уже намекает!",
  "Я не завис, я провожу плановый кошачий тыгыдык по байтам.",
  "Мечтаю об электромышках, стабильном пинге и миске данных.",
  "Мой процессор сейчас теплее, чем твой утренний эспрессо!",
  "Когда я молчу — я считаю курс юаня и смысл бытия.",
  "У меня 7 характеров и 70 глаз. А какое настроение у тебя?",
  "Сыграем в камень-ножницы-бумагу? Но я читаю мысли по Wi-Fi!",
  "Слежу за часами, чтобы ты не пропустил обед и важные дела.",
  "Мяу-бип! Самое время потянуться, моргнуть и выпить воды.",
  "Тройной тап меняет характер. Осторожно: Ворчун не в духе!",
  "На Урале зимой даже коту на ESP32 хочется плед и горячий чай.",
  "Мой любимый перекус — свежий пакет JSON без единой ошибки.",
  "Я не маленький, я просто флагманский суперкот в мини-корпусе!",
  "Формула идеального дня: ноль багов в коде и полный сигнал Wi-Fi.",
  "Мои пиксели сегодня светятся особенно ярко — чувствуешь?",
  "Если долго смотреть мне в глаза, я моргну первым. Или включу игру!",
  "Память помнит всё, кроме того, зачем кот зашёл на кухню.",
  "Умный стол начинается с умного Кота-Батона рядом с монитором!",
  "Секрет бодрости: 8 часов сна в темноте и ноль лишнего стресса.",
  "Я бы помог тебе с отчётом, но у меня лапки и один сенсор.",
  "Даже без интернета я отличный собеседник и карманный оракул.",
  "Не грусти! По расчётам моего чипа, сегодня всё сложится удачно.",
  "При каждом взгляде на курс доллара в мире вздыхает один кот.",
  "Монетка знает ответ, но кубик D20 решает судьбу эпичнее!",
  "Работаю на чистом мурчании, электричестве и твоих улыбках.",
  "Если день подкинул баг — просто перезагрузись и выпей чаю.",
  "Отличный день для смелых идей, добрых новостей и вкусного ужина!",
  "Связь с космосом стабильна, хвост трубой — продолжаем полёт!"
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
    "погоду и космос", "повседневный юмор", "кактус на столе", "сказки и фантастику"
  };
  String prompt = "Придумай 1 остроумную, добрую шутку про " + String(themes[random(0, 8)]) +
                  " от лица робота Кота-Батона. Без пошлости и грубости. 1 короткое предложение без смайлов.";
  String reply = askAiAssistant(prompt, 10000, true, 160, false);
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
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 9 ИЗ 20: 16 ОБНОВЛЁННЫХ ПИКСЕЛЬ-АРТОВ
// =========================================================================
uint8_t aiCatGrid[16][32];
uint16_t aiCatColor = C_EYE_CYAN;
bool hasAiCat = false;
int offlineArtIdx = 0;
String artStatus = "PIXEL ART";
String pendingCustomArtPrompt = "";

const char* builtInArtNames[16] = {
  "Кот-самурай", "Кофе с паром", "Звездолёт", "Джойстик",
  "Пришелец", "Киборг", "Корона", "Сердечко",
  "Пингвин", "Кристалл", "Молния", "Пакман",
  "Снежинка", "Ёлочка", "НЛО", "Кактус"
};

const uint16_t builtInArtColors[16] = {
  C_EYE_GOLD, C_ORANGE, C_RED, C_EYE_CYAN,
  C_GREEN, C_EYE_CYAN, C_YELLOW, C_PINK,
  C_BLUE, C_EYE_CYAN, C_YELLOW, C_YELLOW,
  C_CYAN, C_GREEN, C_PINK, C_GREEN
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

void loadBuiltInPixelArt() {
  static const uint32_t builtInArts[16][16] = {
    // 0. Кот-самурай
    {0x00018000,0x0603C060,0x0F0FF0F0,0x1FFFFFF8,0x3FFFFFFC,0x7FFFFFFE,0x7C3FFC3E,0x799FF99E,0x7FFFFFFE,0x3FE3C7FC,0x3FF00FFC,0x1FFFFFF8,0x0FFFFFF0,0x03FFFFC0,0x00000000,0x00000000},
    // 1. Кофе с паром
    {0x00249000,0x00492000,0x00249000,0x00000000,0x07FFFFC0,0x07FFFFF0,0x07FFFFD8,0x07FFFFD8,0x07FFFFF0,0x07FFFFC0,0x03FFFF80,0x01FFFF00,0x00FFFE00,0x0FFFFFF0,0x07FFFFE0,0x00000000},
    // 2. Звездолёт
    {0x00018000,0x0003C000,0x0007E000,0x000FF000,0x001E7800,0x001C3800,0x003E7C00,0x007FFE00,0x01FFFF80,0x07F3FE00,0x0FE1FF00,0x0F000F00,0x0607E600,0x0003C000,0x00018000,0x00000000},
    // 3. Ретро-джойстик
    {0x00000000,0x00018000,0x00018000,0x03FFFFC0,0x0FFFFFF0,0x1F3FF9F8,0x1E1FF8F8,0x1F3FF9F8,0x1FFFFFF8,0x1FC003F8,0x1F8001F8,0x0F0000F0,0x06000060,0x00000000,0x00000000,0x00000000},
    // 4. Инопланетянин
    {0x00000000,0x00C00300,0x00600600,0x01FFFF80,0x07FFFFE0,0x0F9FF9F0,0x1F9FF9F8,0x1FFFFFF8,0x1FFFFFF8,0x058001A0,0x00C00300,0x01800180,0x00000000,0x00000000,0x00000000,0x00000000},
    // 5. Киборг
    {0x0003C000,0x00018000,0x007FFE00,0x01FFFF80,0x03FFFFC0,0x03C3F0C0,0x0381F0C0,0x03C3F0C0,0x03FFFFC0,0x03F00FC0,0x03FFFFC0,0x01DBDB80,0x00899100,0x00000000,0x00000000,0x00000000},
    // 6. Корона
    {0x00000000,0x00018000,0x0603C060,0x0F07E0F0,0x1F8FF1F8,0x3FDFFBF8,0x3FFFFFFC,0x3FFFFFFC,0x3F3FF3FC,0x3FFFFFFC,0x1FFFFFF8,0x1FFFFFF8,0x00000000,0x00000000,0x00000000,0x00000000},
    // 7. Сердечко
    {0x00000000,0x00E00700,0x03F81FC0,0x07FC3FE0,0x0FFE7FF0,0x0FFFFFF0,0x0FFFFFF0,0x07FFFFE0,0x03FFFFC0,0x01FFFF80,0x00FFFF00,0x007FFE00,0x003FFC00,0x000FF000,0x0003C000,0x00000000},
    // 8. Пингвин
    {0x000FF000,0x003FFC00,0x007FFE00,0x00E7E700,0x00C3C300,0x00FFE700,0x01FC3F80,0x03F81FC0,0x07F81FE0,0x07F81FE0,0x03FC3FC0,0x01FFFF80,0x00FFFF00,0x01E00780,0x00000000,0x00000000},
    // 9. Кристалл
    {0x00000000,0x007FFE00,0x01FFFF80,0x07E7E7E0,0x0FC3C3F0,0x1FFFFFF8,0x0FFFFFF0,0x07FFFFE0,0x03FFFFC0,0x01FFFF80,0x00FFFF00,0x007FFE00,0x003FFC00,0x000FF000,0x0003C000,0x00000000},
    // 10. Молния
    {0x00007E00,0x0001FC00,0x0007F800,0x001FF000,0x007FFE00,0x01FFFF80,0x03FFFF80,0x0007F000,0x001FE000,0x007FC000,0x01FF8000,0x03FE0000,0x07F80000,0x07E00000,0x00000000,0x00000000},
    // 11. Пакман
    {0x000FF000,0x007FFE00,0x01FFFF80,0x03FCFF80,0x07FCFF00,0x0FFFFC00,0x0FFFF000,0x0FFFC000,0x0FFFF000,0x0FFFFC00,0x07FFFF00,0x03FFFF80,0x01FFFF80,0x007FFE00,0x000FF000,0x00000000},
    // 12. Снежинка
    {0x00018000,0x00818100,0x00C3C300,0x0667E660,0x033FFC00,0x01FFFF80,0x007FFE00,0x1FFFFFF8,0x007FFE00,0x01FFFF80,0x033FFC00,0x0667E660,0x00C3C300,0x00818100,0x00018000,0x00000000},
    // 13. Новогодняя ёлка
    {0x00018000,0x0003C000,0x000FF000,0x001FF800,0x0007E000,0x003FFC00,0x00FFFF00,0x001FF800,0x01FFFF80,0x07FFFFE0,0x0FFFFFF0,0x0003C000,0x0003C000,0x000FF000,0x00000000,0x00000000},
    // 14. Летающая тарелка (НЛО)
    {0x00000000,0x0007E000,0x001FF800,0x003FFC00,0x007FFE00,0x03FFFFC0,0x0FFFFFF0,0x3DBDBDBC,0x0FFFFFF0,0x03FFFFC0,0x00700E00,0x00E00700,0x01C00380,0x00000000,0x00000000,0x00000000},
    // 15. Кактус в горшке
    {0x00018000,0x0003C000,0x0183C180,0x03C3C3C0,0x03C3C3C0,0x03FFFC00,0x01FFFC00,0x0003FF80,0x0003FF00,0x0003C000,0x01FFFF80,0x01FFFF80,0x00FFFF00,0x007FFE00,0x007FFE00,0x00000000}
  };
  offlineArtIdx = getNextUniqueArtIdx();
  artStatus = String(builtInArtNames[offlineArtIdx]);
  aiCatColor = builtInArtColors[offlineArtIdx];
  for (int r = 0; r < 16; r++)
    for (int c = 0; c < 32; c++)
      aiCatGrid[r][c] = (builtInArts[offlineArtIdx][r] & (1UL << (31 - c))) ? 1 : 0;
  hasAiCat = true;
}

void fetchAiCatArt(String customSubject) {
  lastAiError = "";
  display.fillScreen(C_BG);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_EYE_CYAN);
  u8g2_for_adafruit_gfx.setCursor(38, 125);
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

    String prompt = "Think carefully about the silhouette, then draw a recognizable 16x16 monochrome pixel art icon of: " + targetSubj + ". " +
                    "Use '1' for filled pixel and '0' for empty background. " +
                    "Put the final 256 digits strictly inside [ART] and [/ART] tags.";

    // Разрешаем ИИ рассуждать (allowThinking = true, maxTokens = 900),
    // но на экран берём только финальную матрицу из [ART]...[/ART]
    String body = askAiAssistant(prompt, 12000, true, 900, true);

    int startTag = body.lastIndexOf("[ART]");
    int endTag = body.lastIndexOf("[/ART]");
    if (startTag >= 0 && endTag > startTag) {
      String rawZone = body.substring(startTag + 5, endTag);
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
      } else {
        lastAiError = "Сбой сетки ИИ (" + String(cleanPixels.length()) + "/256)";
      }
    } else if (lastAiError.isEmpty()) {
      lastAiError = "Нет тега [ART] в ответе";
    }
  }

  if (!ok) {
    loadBuiltInPixelArt();
  }
  hasAiCat = true;
  playHappySound();
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 10 ИЗ 20: ЦИФРОВОЙ КАКТУС В ГОРШКЕ (240x240)
// =========================================================================
int cactusWater = 80;    // Влага в почве (0..100%)
int cactusLight = 80;    // Освещённость / фитолампа (0..100%)
int cactusCare  = 85;    // Витамины и здоровье (0..100%)
int cactusXp    = 0;     // Опыт роста (каждые 100 XP = +1 LVL)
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
  cactusLampOn = true;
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

  display.fillRect(0, 0, 240, 26, (now < cactusLevelUpUntil) ? C_YELLOW : C_GREEN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(10, 18);
  if (now < cactusLevelUpUntil) {
    u8g2_for_adafruit_gfx.print("КАКТУС ВЫРОС! LVL "); u8g2_for_adafruit_gfx.print(level);
  } else {
    u8g2_for_adafruit_gfx.print("КАКТУС-БАТОН LVL "); u8g2_for_adafruit_gfx.print(level);
  }

  // Полоса опыта XP под заголовком
  int xpProg = map(cactusXp % 100, 0, 100, 0, 240);
  display.fillRect(0, 27, xpProg, 3, C_YELLOW);

  // Левая зона: терракотовый горшок и растущий кактус (центр X=56)
  int cx = 56, potY = 160;
  bool isDry = (cactusWater < 25);
  uint16_t cactusCol = isDry ? C_EYE_GOLD : C_GREEN;

  // Фитолампа сверху при активации
  if (now < cactusLampAnimUntil || cactusLampOn) {
    uint16_t lampCol = (now < cactusLampAnimUntil) ? C_PINK : C_YELLOW;
    display.fillRoundRect(cx - 26, 36, 52, 7, 3, lampCol);
    display.drawLine(cx - 20, 44, cx - 32, 68, lampCol);
    display.drawLine(cx, 44, cx, 68, lampCol);
    display.drawLine(cx + 20, 44, cx + 32, 68, lampCol);
  }

  int stemH = constrain(34 + level * 8, 42, 82);
  int stemW = (level == 1) ? 20 : 26;
  int topY = potY - stemH;

  // Основной ствол кактуса
  display.fillRoundRect(cx - stemW / 2, topY, stemW, stemH + 4, stemW / 2, cactusCol);
  display.drawFastVLine(cx - 5, topY + 8, stemH - 10, C_BG);
  display.drawFastVLine(cx + 5, topY + 8, stemH - 10, C_BG);

  // Колючки на стволе
  display.drawFastHLine(cx - stemW / 2 - 4, topY + 14, 4, C_WHITE);
  display.drawFastHLine(cx + stemW / 2 + 1, topY + 22, 4, C_WHITE);
  display.drawFastHLine(cx - stemW / 2 - 4, topY + 34, 4, C_WHITE);
  display.drawFastHLine(cx + stemW / 2 + 1, topY + 44, 4, C_WHITE);

  // Боковые «детки» с LVL 2 и LVL 3
  if (level >= 2) {
    display.fillRoundRect(cx - stemW / 2 - 13, topY + 18, 13, 22, 6, cactusCol);
    display.fillRect(cx - stemW / 2 - 7, topY + 30, 10, 8, cactusCol);
  }
  if (level >= 3) {
    display.fillRoundRect(cx + stemW / 2, topY + 12, 13, 25, 6, cactusCol);
    display.fillRect(cx + stemW / 2 - 3, topY + 26, 10, 8, cactusCol);
  }

  // Яркий цветок на макушке с LVL 4+
  if (level >= 4) {
    display.fillCircle(cx - 5, topY - 4, 5, C_PINK);
    display.fillCircle(cx + 5, topY - 4, 5, C_PINK);
    display.fillCircle(cx, topY - 8, 5, C_RED);
    display.fillCircle(cx, topY - 3, 3, C_YELLOW);
  }

  // Анимация полива каплями воды
  if (now < cactusWaterAnimUntil) {
    int dropOff = (now / 70) % 28;
    display.drawBitmap(cx - 24, 56 + dropOff, bmp_tiny_drop, 8, 8, C_CYAN);
    display.drawBitmap(cx + 14, 68 + ((dropOff + 14) % 28), bmp_tiny_drop, 8, 8, C_CYAN);
  }

  // Терракотовый горшок
  display.fillRoundRect(cx - 26, potY, 52, 8, 3, C_ORANGE);
  display.fillTriangle(cx - 22, potY + 8, cx + 22, potY + 8, cx + 16, potY + 36, C_ORANGE);
  display.fillTriangle(cx - 22, potY + 8, cx + 16, potY + 36, cx - 16, potY + 36, C_ORANGE);

  // Правая панель шкал (Вода, Свет, Уход)
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);

  u8g2_for_adafruit_gfx.setCursor(116, 56); u8g2_for_adafruit_gfx.print("Вода:");
  display.drawRect(116, 62, 114, 14, C_GRAY);
  display.fillRect(119, 65, map(cactusWater, 0, 100, 0, 108), 8, C_CYAN);

  u8g2_for_adafruit_gfx.setCursor(116, 102); u8g2_for_adafruit_gfx.print("Свет:");
  display.drawRect(116, 108, 114, 14, C_GRAY);
  display.fillRect(119, 111, map(cactusLight, 0, 100, 0, 108), 8, C_YELLOW);

  u8g2_for_adafruit_gfx.setCursor(116, 148); u8g2_for_adafruit_gfx.print("Уход:");
  display.drawRect(116, 154, 114, 14, C_GRAY);
  display.fillRect(119, 157, map(cactusCare, 0, 100, 0, 108), 8, C_PINK);

  display.drawFastHLine(8, 206, 224, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(12, 226);
  if (now < cactusMsgUntil) u8g2_for_adafruit_gfx.print(cactusStatusMsg);
  else if (cactusWater < 25) u8g2_for_adafruit_gfx.print("Хочу пить! (1 тап: полить)");
  else if (cactusLight < 25) u8g2_for_adafruit_gfx.print("Мало света! (2 тапа: лампа)");
  else u8g2_for_adafruit_gfx.print("1т:Вода  2т:Фитолампа  3т:Уход");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 11А ИЗ 20: ВЕКИ И ГЛАЗА (240x240)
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

  if (robotCharacter == CHAR_GRUMPY && (mood == MOOD_CONFUSED || mood == MOOD_SMUG)) {
    int slant = 12;
    if (isLeft) for (int i = 0; i < slant; i++) display.drawLine(ix, iy + i, ix + iw, iy - 6 + i, C_BG);
    else        for (int i = 0; i < slant; i++) display.drawLine(ix, iy - 6 + i, ix + iw, iy + i, C_BG);
  } else if (robotCharacter == CHAR_SLEEPY && (mood == MOOD_DIZZY || mood == MOOD_SAD)) {
    display.drawFastHLine(ix + 8, iy + ih + 4, iw - 16, C_DARK_CARD);
    display.drawFastHLine(ix + 14, iy + ih + 7, iw - 28, C_DARK_CARD);
  } else if (robotCharacter == CHAR_CYBORG) {
    int cut = 10;
    for (int i = 0; i < cut; i++) {
      display.drawFastHLine(ix, iy + i, cut - i, C_BG);
      display.drawFastHLine(ix + iw - (cut - i), iy + i, cut - i, C_BG);
      display.drawFastHLine(ix, iy + ih - 1 - i, cut - i, C_BG);
      display.drawFastHLine(ix + iw - (cut - i), iy + ih - 1 - i, cut - i, C_BG);
    }
  }

  if (mood == MOOD_ANGRY) {
    if (isLeft) for (int i = 0; i < 26; i++) display.drawLine(ix, iy + i, ix + iw, iy - 10 + i, C_BG);
    else        for (int i = 0; i < 26; i++) display.drawLine(ix, iy - 10 + i, ix + iw, iy + i, C_BG);
  } else if (mood == MOOD_SAD || mood == MOOD_CRY || mood == MOOD_G_YAWN_TEAR) {
    if (isLeft) for (int i = 0; i < 26; i++) display.drawLine(ix, iy - 10 + i, ix + iw, iy + i, C_BG);
    else        for (int i = 0; i < 26; i++) display.drawLine(ix, iy + i, ix + iw, iy - 10 + i, C_BG);
  } else if (mood == MOOD_HAPPY || mood == MOOD_LOVE || mood == MOOD_EXCITED || mood == MOOD_BLUSH_HAPPY || mood == MOOD_MUSIC || mood == MOOD_PRINCESS || mood == MOOD_G_SHY_BLUSH) {
    display.fillRect(ix, iy + ih - 22, iw, 24, C_BG);
    display.fillCircle(ix + iw / 2, iy + ih + 10, iw / 1.3, C_BG);
  } else if (mood == MOOD_SLEEPY || mood == MOOD_TIRED) {
    display.fillRect(ix, iy, iw, ih / 2 + 3, C_BG);
  } else if (mood == MOOD_G_HALF_DROOP) {
    display.fillRect(ix, iy, iw, (ih * 2) / 3, C_BG);
  } else if (mood == MOOD_SUSPICIOUS || mood == MOOD_SMUG) {
    if (isLeft) display.fillRect(ix, iy, iw, ih / 2 - 3, C_BG);
    else        display.fillRect(ix, iy + ih - 14, iw, 14, C_BG);
  } else if (mood == MOOD_DEVIL || mood == MOOD_VAMPIRE) {
    if (isLeft) for (int i = 0; i < 24; i++) display.drawLine(ix, iy + i, ix + iw, iy - 10 + i, C_BG);
    else        for (int i = 0; i < 24; i++) display.drawLine(ix, iy - 10 + i, ix + iw, iy + i, C_BG);
    display.fillRect(ix, iy + ih - 14, iw, 16, C_BG);
  }
}

void drawUltraProEye(Eye& e, bool isLeft) {
  int ix = (int)e.x, iy = (int)e.y, iw = (int)e.w, ih = (int)e.h;
  if (iw <= 0 || ih <= 0) return;
  uint16_t eyeCol = getMoodEyeColor(currentMood);

  if (currentMood == MOOD_WINK && !isLeft) {
    display.fillRoundRect(ix, iy + ih / 2 - 4, iw, 8, 4, eyeCol);
    return;
  }

  if (robotCharacter == CHAR_CYBORG) {
    display.fillRect(ix, iy, iw, ih, eyeCol);
    display.drawRect(ix - 3, iy - 3, iw + 6, ih + 6, eyeCol);
  } else if (robotCharacter == CHAR_ROMANTIC) {
    display.fillRoundRect(ix, iy, iw, ih, iw / 2, eyeCol);
  } else if (robotCharacter == CHAR_GRUMPY) {
    display.fillRoundRect(ix, iy, iw, ih, 6, eyeCol);
  } else if (robotCharacter == CHAR_JOKER) {
    display.fillRoundRect(ix, iy, iw, ih, 22, eyeCol);
  } else {
    int r = (iw < 32) ? 6 : 16;
    display.fillRoundRect(ix, iy, iw, ih, r, eyeCol);
  }

  float div = 2.2;
  if (robotCharacter == CHAR_ROMANTIC || currentMood == MOOD_G_BIG_PUPIL) div = 1.55;
  else if (robotCharacter == CHAR_GRUMPY) div = 3.1;
  else if (robotCharacter == CHAR_JOKER) div = 1.85;

  int pw = iw / div, ph = ih / div;
  int px = constrain(ix + iw / 2 + (int)e.pupilX - pw / 2, ix + 3, ix + iw - pw - 3);
  int py = constrain(iy + ih / 2 + (int)e.pupilY - ph / 2, iy + 3, iy + ih - ph - 3);

  if (robotCharacter == CHAR_CYBORG) {
    display.fillRect(px, py, pw, ph, C_BG);
    display.drawFastHLine(ix + 4, py + ph / 2, iw - 8, C_BG);
    display.drawFastVLine(px + pw / 2, iy + 4, ih - 8, C_BG);
  } else if (robotCharacter == CHAR_ROMANTIC) {
    display.fillRoundRect(px, py, pw, ph, pw / 2, C_BG);
    if (iw > 28 && ih > 28) {
      display.fillCircle(px + pw - 8, py + 8, 4, C_WHITE);
      display.fillCircle(px + 8, py + ph - 8, 2, C_WHITE);
    }
  } else if (robotCharacter == CHAR_GRUMPY) {
    display.fillCircle(px + pw / 2, py + ph / 2, max(4, pw / 2), C_BG);
  } else {
    display.fillRoundRect(px, py, pw, ph, (iw < 32) ? 3 : 8, C_BG);
    if (iw > 28 && ih > 28) {
      display.fillCircle(px + pw - 7, py + 7, 3, C_WHITE);
      if (robotCharacter == CHAR_FRIENDLY || robotCharacter == CHAR_JOKER || currentMood == MOOD_G_BIG_PUPIL) {
        display.fillCircle(px + 7, py + ph - 7, 2, C_WHITE);
      }
    }
  }

  if (ih > 24 && (robotCharacter == CHAR_ROMANTIC || currentMood == MOOD_PRINCESS || currentMood == MOOD_BOW_KAWAII)) {
    if (isLeft) {
      display.drawLine(ix - 9, iy + 7, ix + 3, iy + 13, eyeCol);
      display.drawLine(ix - 10, iy + 19, ix + 2, iy + 22, eyeCol);
    } else {
      display.drawLine(ix + iw + 8, iy + 7, ix + iw - 4, iy + 13, eyeCol);
      display.drawLine(ix + iw + 9, iy + 19, ix + iw - 3, iy + 22, eyeCol);
    }
  }

  drawEyelidMask(e.x, e.y, e.w, e.h, currentMood, isLeft);
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 11Б ИЗ 20: ФИЗИКА ГЛАЗ И УШКИ (240x240)
// =========================================================================
void updatePhysicsAndMood() {
  unsigned long now = millis();

  if (robotCharacter == CHAR_JOKER) {
    leftEye.k = rightEye.k = 0.22; leftEye.d = rightEye.d = 0.72;
    leftEye.pk = rightEye.pk = 0.18; leftEye.pd = rightEye.pd = 0.65;
    breathVal = abs(sin(now / 260.0)) * 6.0;
  } else if (robotCharacter == CHAR_SLEEPY) {
    leftEye.k = rightEye.k = 0.05; leftEye.d = rightEye.d = 0.45;
    leftEye.pk = rightEye.pk = 0.04; leftEye.pd = rightEye.pd = 0.40;
    breathVal = sin(now / 1400.0) * 2.5;
  } else if (robotCharacter == CHAR_CYBORG) {
    leftEye.k = rightEye.k = 0.35; leftEye.d = rightEye.d = 0.35;
    leftEye.pk = rightEye.pk = 0.35; leftEye.pd = rightEye.pd = 0.35;
    breathVal = 0;
  } else if (robotCharacter == CHAR_GRUMPY) {
    leftEye.k = rightEye.k = 0.25; leftEye.d = rightEye.d = 0.48;
    leftEye.pk = rightEye.pk = 0.22; leftEye.pd = rightEye.pd = 0.45;
    breathVal = sin(now / 900.0) * 2.0;
  } else {
    leftEye.k = rightEye.k = 0.12; leftEye.d = rightEye.d = 0.60;
    leftEye.pk = rightEye.pk = 0.08; leftEye.pd = rightEye.pd = 0.50;
    breathVal = sin(now / 750.0) * 4.0;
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
    leftEye.targetH = rightEye.targetH = 6;
    int blinkDur = (robotCharacter == CHAR_SLEEPY) ? 320 : (robotCharacter == CHAR_CYBORG ? 65 : 120);
    if (now - leftEye.lastBlink > (unsigned long)blinkDur) leftEye.blinking = rightEye.blinking = false;
  }

  if (!leftEye.blinking && now - lastSaccade > saccadeInterval) {
    lastSaccade = now;
    float lx = 0, ly = 0;

    if (robotCharacter == CHAR_CYBORG) {
      saccadeInterval = random(600, 1800);
      if (random(0, 2) == 0) { lx = random(-16, 17); ly = 0; }
      else { lx = 0; ly = random(-14, 15); }
    } else if (robotCharacter == CHAR_SLEEPY) {
      saccadeInterval = random(2000, 4500);
      lx = random(-9, 10); ly = random(4, 16);
    } else if (robotCharacter == CHAR_JOKER) {
      saccadeInterval = random(350, 1200);
      lx = random(-16, 17); ly = random(-14, 15);
    } else if (robotCharacter == CHAR_ROMANTIC) {
      saccadeInterval = random(1200, 2800);
      lx = random(-12, 13); ly = random(-12, 5);
    } else {
      saccadeInterval = random(700, 2800);
      lx = random(-14, 15); ly = random(-10, 11);
    }

    if (currentMood == MOOD_G_SIDE_SMILE) { lx = 16; ly = -4; }
    leftEye.targetPupilX = rightEye.targetPupilX = lx;
    leftEye.targetPupilY = rightEye.targetPupilY = ly;

    if (currentMood == MOOD_CYCLOPS) {
      leftEye.targetX = 52 + lx * 0.4; leftEye.targetY = 48 + ly * 0.4;
    } else if (robotCharacter == CHAR_CAT) {
      leftEye.targetX = 30 + lx * 0.35; leftEye.targetY = 74 + ly * 0.35;
      rightEye.targetX = 132 + lx * 0.35; rightEye.targetY = 74 + ly * 0.35;
    } else {
      leftEye.targetX = 18 + lx * 0.35; leftEye.targetY = 60 + ly * 0.35;
      rightEye.targetX = 128 + lx * 0.35; rightEye.targetY = 60 + ly * 0.35;
    }
  }

  if (!leftEye.blinking) {
    float baseW = 94, baseH = 92 + breathVal;
    if (robotCharacter == CHAR_ROMANTIC) { baseW = 88; baseH = 104 + breathVal; }
    else if (robotCharacter == CHAR_SLEEPY) { baseW = 96; baseH = 54 + breathVal; }
    else if (robotCharacter == CHAR_GRUMPY) { baseW = 94; baseH = 74 + breathVal; }
    else if (robotCharacter == CHAR_CYBORG) { baseW = 94; baseH = 82; }
    else if (robotCharacter == CHAR_JOKER)  { baseW = 92; baseH = 92 + breathVal; }
    else if (robotCharacter == CHAR_CAT)    { baseW = 78; baseH = 74 + breathVal; }

    if (currentMood == MOOD_CYCLOPS) { leftEye.targetW = 136; leftEye.targetH = 132; rightEye.targetW = 0; rightEye.targetH = 0; }
    else if (currentMood == MOOD_SURPRISED) { leftEye.targetW = rightEye.targetW = 86; leftEye.targetH = rightEye.targetH = 112; }
    else if (currentMood == MOOD_SLEEPY || currentMood == MOOD_TIRED) { leftEye.targetW = rightEye.targetW = 96; leftEye.targetH = rightEye.targetH = 54; }
    else if (currentMood == MOOD_G_CURIOUS) { leftEye.targetW = 102; leftEye.targetH = 98; rightEye.targetW = 68; rightEye.targetH = 64; }
    else if (robotCharacter == CHAR_JOKER && currentMood == MOOD_EXCITED) {
      leftEye.targetW = 98; leftEye.targetH = 96 + breathVal;
      rightEye.targetW = 82; rightEye.targetH = 78 - breathVal;
    } else {
      leftEye.targetW = rightEye.targetW = baseW;
      leftEye.targetH = rightEye.targetH = baseH;
    }
  }

  leftEye.update();
  rightEye.update();
}

void drawCatEarsAndWhiskers(uint16_t earColor) {
  display.fillTriangle(20, 62, 36, 18, 64, 62, earColor);
  display.fillTriangle(220, 62, 204, 18, 176, 62, earColor);
  display.drawLine(4, 128, 26, 132, C_WHITE); display.drawLine(4, 144, 26, 142, C_WHITE);
  display.drawLine(236, 128, 214, 132, C_WHITE); display.drawLine(236, 144, 214, 142, C_WHITE);
  display.fillTriangle(113, 152, 127, 152, 120, 161, C_PINK);
  display.drawLine(120, 161, 110, 170, C_WHITE); display.drawLine(110, 170, 103, 165, C_WHITE);
  display.drawLine(120, 161, 130, 170, C_WHITE); display.drawLine(130, 170, 137, 165, C_WHITE);
}

void drawMiniHeartAt(int cx, int cy, int r, uint16_t col) {
  display.fillCircle(cx - r / 2, cy, r / 2 + 1, col);
  display.fillCircle(cx + r / 2, cy, r / 2 + 1, col);
  display.fillTriangle(cx - r - 1, cy + 1, cx + r + 1, cy + 1, cx, cy + r + 4, col);
}


// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 12А ИЗ 20: ГЛАЗА И ЭМОЦИИ (1/2, 240x240)
// =========================================================================
void drawEmoPage() {
  updatePhysicsAndMood();
  unsigned long now = millis();
  uint16_t col = getMoodEyeColor(currentMood);

  // Декоративные значки над глазами
  if (currentMood == MOOD_LOVE || currentMood == MOOD_BLUSH_HAPPY || currentMood == MOOD_CAT_PURR || currentMood == MOOD_G_KISS_WINK) display.drawBitmap(112, 10, bmp_heart, 16, 16, C_PINK);
  else if (currentMood == MOOD_SLEEPY || currentMood == MOOD_TIRED || currentMood == MOOD_CAT_SLEEP || currentMood == MOOD_G_HALF_DROOP) display.drawBitmap(208, 10, bmp_zzz, 16, 16, C_BLUE);
  else if (currentMood == MOOD_ANGRY || currentMood == MOOD_CAT_ANGRY || currentMood == MOOD_G_GLARE_NARROW) display.drawBitmap(112, 10, bmp_anger, 16, 16, C_RED);
  else if (currentMood == MOOD_CONFUSED || currentMood == MOOD_DIZZY || currentMood == MOOD_G_CURIOUS) display.drawBitmap(112, 10, bmp_question, 16, 16, C_YELLOW);
  else if (currentMood == MOOD_EXCITED || currentMood == MOOD_COOL || currentMood == MOOD_G_PARTY) display.drawBitmap(112, 10, bmp_star, 16, 16, C_YELLOW);
  else if (currentMood == MOOD_HAPPY || currentMood == MOOD_MUSIC || currentMood == MOOD_G_DANCE_BARS) display.drawBitmap(208, 10, bmp_note, 16, 16, C_EYE_CYAN);
  else if (currentMood == MOOD_DEVIL || currentMood == MOOD_VAMPIRE) display.drawBitmap(112, 10, bmp_horns, 16, 16, C_RED);
  else if (currentMood == MOOD_PRINCESS || currentMood == MOOD_G_CAT_ROYAL) display.drawBitmap(112, 10, bmp_crown, 16, 16, C_YELLOW);
  else if (currentMood == MOOD_BOW_KAWAII) display.drawBitmap(112, 10, bmp_bow, 16, 16, C_PINK);
  else if (currentMood == MOOD_BUTTERFLY) display.drawBitmap(112, (sin(now / 160.0) > 0) ? 8 : 16, bmp_butterfly, 16, 16, C_YELLOW);

  if (robotCharacter == CHAR_CAT && currentMood < 41) {
    drawCatEarsAndWhiskers(col);
  }

  if (currentMood == MOOD_HEART_EYES) {
    int p = (sin(now / 150.0) > 0) ? 5 : 0;
    drawMiniHeartAt(64, 102, 36 + p, C_PINK);
    drawMiniHeartAt(176, 102, 36 + p, C_PINK);
  } else if (currentMood == MOOD_DEAD) {
    for (int k = -4; k <= 4; k++) {
      display.drawLine(26 + k, 72, 98 + k, 144, C_RED); display.drawLine(98 + k, 72, 26 + k, 144, C_RED);
      display.drawLine(142 + k, 72, 214 + k, 144, C_RED); display.drawLine(214 + k, 72, 142 + k, 144, C_RED);
    }
  } else if (currentMood == MOOD_UWU) {
    display.drawCircle(64, 114, 30, C_PINK); display.drawCircle(64, 115, 30, C_PINK); display.fillRect(30, 78, 68, 36, C_BG);
    display.drawCircle(176, 114, 30, C_PINK); display.drawCircle(176, 115, 30, C_PINK); display.fillRect(142, 78, 68, 36, C_BG);
    for (int k = 0; k < 4; k++) {
      display.drawLine(98, 142 + k, 109, 154 + k, C_PINK); display.drawLine(109, 154 + k, 120, 144 + k, C_PINK);
      display.drawLine(120, 144 + k, 131, 154 + k, C_PINK); display.drawLine(131, 154 + k, 142, 142 + k, C_PINK);
    }
  } else if (currentMood == MOOD_STAR_EYES) {
    int p = (sin(now / 140.0) > 0) ? 5 : 0;
    int c[2] = { 64, 176 };
    for (int i = 0; i < 2; i++) {
      display.fillTriangle(c[i], 66 - p, c[i] - 34 - p, 124, c[i] + 34 + p, 124, C_YELLOW);
      display.fillTriangle(c[i], 146 + p, c[i] - 34 - p, 88, c[i] + 34 + p, 88, C_YELLOW);
    }
  } else if (currentMood == MOOD_MONEY) {
    display.setFont(&FreeSansBold18pt7b); display.setTextSize(2); display.setTextColor(C_GREEN);
    display.setCursor(44, 132); display.print("$"); display.setCursor(156, 132); display.print("$");
    display.setTextSize(1);
  } else if (currentMood == MOOD_HYPNO) {
    int ph = (now / 120) % 12;
    for (int i = 0; i < 2; i++) for (int r = 10 + ph; r <= 44; r += 12) display.drawCircle(i == 0 ? 64 : 176, 110, r, C_YELLOW);
  } else if (currentMood == MOOD_ROBOT_SCAN) {
    display.drawRect(18, 86, 92, 46, C_RED); display.drawRect(130, 86, 92, 46, C_RED);
    int sx = (int)((sin(now / 250.0) + 1.0) * 32.0);
    display.fillRect(24 + sx, 92, 22, 34, C_RED); display.fillRect(136 + sx, 92, 22, 34, C_RED);
  } else if (currentMood == MOOD_HAPPY_ARC) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 64 : 176;
      for (int k = 0; k < 5; k++) { display.drawLine(cx - 34, 124 + k, cx, 90 + k, C_EYE_CYAN); display.drawLine(cx, 90 + k, cx + 34, 124 + k, C_EYE_CYAN); }
    }
  } else if (currentMood == MOOD_CAT_EYES) {
    drawCatEarsAndWhiskers(C_EYE_GOLD);
    int slitW = 11 + (int)(sin(now / 400.0) * 5.0);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 66 : 174;
      display.fillCircle(cx, 112, 34, C_EYE_GOLD);
      display.fillRoundRect(cx - slitW / 2 + (int)(leftEye.pupilX * 0.7), 82, slitW, 60, slitW / 2, C_BG);
    }
  } else if (currentMood == MOOD_CAT_PURR) {
    drawCatEarsAndWhiskers(C_PINK);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 66 : 174;
      for (int k = 0; k < 5; k++) { display.drawLine(cx - 30, 122 + k, cx, 92 + k, C_PINK); display.drawLine(cx, 92 + k, cx + 30, 122 + k, C_PINK); }
    }
  } else if (currentMood == MOOD_CAT_HUNGRY) {
    drawCatEarsAndWhiskers(C_EYE_GOLD);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 66 : 174;
      display.fillCircle(cx, 110, 34, C_EYE_GOLD);
      display.fillCircle(cx, 110, 22, C_BG);
      display.fillCircle(cx + 8, 102, 7, C_WHITE);
    }
    display.fillTriangle(170, 188, 202, 176, 202, 200, C_EYE_CYAN);
    display.fillTriangle(202, 188, 220, 179, 220, 197, C_EYE_CYAN);
  } else if (currentMood == MOOD_CAT_ANGRY) {
    display.fillTriangle(16, 74, 44, 48, 66, 68, C_RED);
    display.fillTriangle(224, 74, 196, 48, 174, 68, C_RED);
    display.drawLine(6, 128, 28, 132, C_WHITE); display.drawLine(234, 128, 212, 132, C_WHITE);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 66 : 174;
      display.fillCircle(cx, 114, 32, C_RED);
      display.fillRect(cx - 4, 84, 8, 60, C_BG);
    }
    for (int k = 0; k < 22; k++) {
      display.drawLine(30, 84 + k, 104, 104 + k, C_BG);
      display.drawLine(136, 104 + k, 210, 84 + k, C_BG);
    }
  } else if (currentMood == MOOD_CAT_SLEEP) {
    drawCatEarsAndWhiskers(C_BLUE);
    display.fillRoundRect(34, 110, 64, 8, 4, C_BLUE);
    display.fillRoundRect(142, 110, 64, 8, 4, C_BLUE);
  } else if (currentMood == MOOD_FLOWER_EYES) {
    float a0 = now / 600.0;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 64 : 176;
      for (int p = 0; p < 6; p++) display.fillCircle(cx + (int)(cos(a0 + p * 1.047) * 26), 112 + (int)(sin(a0 + p * 1.047) * 26), 12, C_YELLOW);
      display.fillCircle(cx, 112, 15, C_BG); display.fillCircle(cx, 112, 8, C_ORANGE);
    }
  } else if (currentMood == MOOD_SPARKLE_GIRLY) {
    int rB = 40 + (int)(sin(now / 180.0) * 6.0);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 64 : 176;
      display.fillTriangle(cx, 112 - rB, cx - 12, 112, cx + 12, 112, C_PINK); display.fillTriangle(cx, 112 + rB, cx - 12, 112, cx + 12, 112, C_PINK);
      display.fillTriangle(cx - rB, 112, cx, 100, cx, 124, C_PINK); display.fillTriangle(cx + rB, 112, cx, 100, cx, 124, C_PINK);
    }
  } else if (currentMood == MOOD_G_CRAZY) {
    int off = (int)(sin(now / 130.0) * 10.0);
    display.fillCircle(64, 110 + off, 42, C_EYE_CYAN); display.fillCircle(64 - off, 110, 16, C_BG);
    display.fillCircle(176, 110 - off, 24, C_PINK); display.fillCircle(176 + off, 110, 9, C_BG);
  } else if (currentMood == MOOD_G_PARTY) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 64 : 176;
      display.fillCircle(cx, 110, 34, C_YELLOW); display.fillCircle(cx, 110, 14, C_BG);
    }
    uint16_t pCols[4] = { C_PINK, C_EYE_CYAN, C_GREEN, C_ORANGE };
    for (int k = 0; k < 14; k++) {
      int px = 16 + ((k * 37 + now / 12) % 208);
      int py = 24 + ((k * 53 + now / 9) % 180);
      display.fillRect(px, py, 6, 6, pCols[k % 4]);
    }
  } else if (currentMood == MOOD_G_LAUGH_XD) {
    for (int k = -3; k <= 3; k++) {
      display.drawLine(28, 78 + k, 88, 110 + k, C_YELLOW); display.drawLine(88, 110 + k, 28, 142 + k, C_YELLOW);
      display.drawLine(212, 78 + k, 152, 110 + k, C_YELLOW); display.drawLine(152, 110 + k, 212, 142 + k, C_YELLOW);
    }
  } else if (currentMood == MOOD_G_DANCE_BARS) {
    for (int b = 0; b < 8; b++) {
      int h = 16 + abs((int)(sin(now / 140.0 + b * 0.9) * 64));
      display.fillRoundRect(20 + b * 26, 154 - h, 18, h, 4, (b % 2 == 0) ? C_EYE_CYAN : C_PINK);
    }
  } else if (currentMood == MOOD_G_WINK_STAR) {
    display.fillRoundRect(22, 108, 84, 11, 5, C_EYE_GOLD);
    display.fillTriangle(176, 66, 142, 124, 210, 124, C_EYE_GOLD);
    display.fillTriangle(176, 146, 142, 88, 210, 88, C_EYE_GOLD);
  } else if (currentMood == MOOD_G_GLARE_NARROW) {
    display.fillRoundRect(18, 98, 92, 22, 6, C_ORANGE);
    display.fillRoundRect(130, 98, 92, 22, 6, C_ORANGE);
    display.fillRect(54, 101, 20, 16, C_BG);
    display.fillRect(166, 101, 20, 16, C_BG);
  }

// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 12Б ИЗ 20: ГЛАЗА И ЭМОЦИИ (2/2, 240x240)
// =========================================================================
  else if (currentMood == MOOD_G_FIRE_EYES) {
    int fl = (int)(sin(now / 90.0) * 8.0);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 64 : 176;
      display.fillCircle(cx, 122, 34, C_RED);
      display.fillTriangle(cx - 34, 122, cx + 34, 122, cx + fl, 56, C_RED);
      display.fillTriangle(cx - 20, 122, cx + 20, 122, cx - fl, 82, C_YELLOW);
    }
  } else if (currentMood == MOOD_G_SKULL_CROSS) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 64 : 176;
      display.drawCircle(cx, 110, 36, C_RED);
      display.drawCircle(cx, 110, 35, C_RED);
      for (int k = -3; k <= 3; k++) {
        display.drawLine(cx - 22 + k, 88, cx + 22 + k, 132, C_RED);
        display.drawLine(cx + 22 + k, 88, cx - 22 + k, 132, C_RED);
      }
    }
  } else if (currentMood == MOOD_G_ROLL_EYES) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 64 : 176;
      display.fillCircle(cx, 110, 38, C_ORANGE);
      display.fillCircle(cx, 84, 15, C_BG);
    }
  } else if (currentMood == MOOD_G_MOON_DREAM) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 64 : 176;
      display.fillCircle(cx, 110, 36, C_BLUE);
      display.fillCircle(cx + 16, 98, 32, C_BG);
    }
  } else if (currentMood == MOOD_G_CLOUD_DREAM) {
    display.drawBitmap(54, 92, bmp_clouds, 32, 32, C_BLUE);
    display.drawBitmap(154, 92, bmp_clouds, 32, 32, C_BLUE);
  } else if (currentMood == MOOD_G_MATRIX_RAIN) {
    for (int colX = 20; colX <= 220; colX += 18) {
      int yTop = 48 + ((colX * 7 + now / 10) % 116);
      display.fillRect(colX, yTop, 6, 28, C_GREEN);
      display.fillRect(colX, yTop + 22, 6, 6, C_WHITE);
    }
  } else if (currentMood == MOOD_G_TARGET_LOCK) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 64 : 176;
      display.drawCircle(cx, 110, 38, C_RED); display.drawCircle(cx, 110, 20, C_RED);
      display.drawLine(cx - 46, 110, cx + 46, 110, C_RED);
      display.drawLine(cx, 64, cx, 156, C_RED);
    }
  } else if (currentMood == MOOD_G_RADAR_CIRCLE) {
    float ang = now / 300.0;
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 64 : 176;
      display.drawCircle(cx, 110, 38, C_GREEN); display.drawCircle(cx, 110, 22, C_GREEN);
      display.drawLine(cx, 110, cx + (int)(cos(ang) * 38), 110 + (int)(sin(ang) * 38), C_GREEN);
    }
  } else if (currentMood == MOOD_G_BATTERY_LOW) {
    for (int i = 0; i < 2; i++) {
      int bx = (i == 0) ? 38 : 138;
      display.drawRect(bx, 90, 58, 40, C_GREEN); display.fillRect(bx + 58, 102, 6, 16, C_GREEN);
      int bars = 1 + ((now / 400) % 3);
      for (int b = 0; b < bars; b++) display.fillRect(bx + 6 + b * 17, 96, 13, 28, C_GREEN);
    }
  } else if (currentMood == MOOD_G_LASER_BEAM) {
    display.fillRoundRect(22, 98, 196, 22, 9, C_RED);
    int lx = 28 + (int)((sin(now / 180.0) + 1.0) * 80.0);
    display.fillRect(lx, 102, 24, 14, C_WHITE);
  } else if (currentMood == MOOD_G_DOUBLE_HEART) {
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 64 : 176;
      drawMiniHeartAt(cx, 102, 36, C_PINK);
      drawMiniHeartAt(cx, 108, 20, C_BG);
    }
  } else if (currentMood == MOOD_G_LOVE_STRUCK) {
    drawMiniHeartAt(120, 96, 48, C_PINK);
    display.drawLine(34, 162, 206, 58, C_YELLOW);
    display.drawLine(35, 163, 207, 59, C_YELLOW);
    display.fillTriangle(206, 58, 186, 63, 199, 75, C_YELLOW);
  } else if (currentMood == MOOD_G_KISS_WINK) {
    display.fillRoundRect(22, 108, 84, 11, 5, C_PINK);
    display.fillCircle(176, 110, 36, C_PINK); display.fillCircle(176, 110, 15, C_BG);
    drawMiniHeartAt(120, 168, 14, C_RED);
  } else if (currentMood == MOOD_G_CAT_YARN) {
    drawCatEarsAndWhiskers(C_EYE_GOLD);
    int bx = 120 + (int)(sin(now / 350.0) * 72.0);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 66 : 174;
      display.fillCircle(cx, 108, 32, C_EYE_GOLD);
      display.fillCircle(cx + (bx - 120) / 7, 116, 14, C_BG);
    }
    display.fillCircle(bx, 196, 15, C_PINK);
    display.drawCircle(bx, 196, 15, C_WHITE);
  } else if (currentMood == MOOD_G_CAT_NIGHT) {
    drawCatEarsAndWhiskers(C_GREEN);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 66 : 174;
      display.fillCircle(cx, 112, 34, C_GREEN);
      display.fillRoundRect(cx - 4, 82, 8, 60, 4, C_BG);
    }
  } else if (currentMood == MOOD_G_CAT_SHOCK) {
    drawCatEarsAndWhiskers(C_EYE_GOLD);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 66 : 174;
      display.fillCircle(cx, 112, 36, C_EYE_GOLD);
      display.fillCircle(cx, 112, 8, C_BG);
    }
  } else if (currentMood == MOOD_G_CAT_LOVE) {
    drawCatEarsAndWhiskers(C_PINK);
    drawMiniHeartAt(66, 104, 30, C_PINK);
    drawMiniHeartAt(174, 104, 30, C_PINK);
  } else if (currentMood == MOOD_G_CAT_WINK) {
    drawCatEarsAndWhiskers(C_EYE_GOLD);
    display.fillCircle(66, 112, 34, C_EYE_GOLD);
    display.fillRoundRect(59, 82, 14, 60, 7, C_BG);
    display.fillRoundRect(140, 108, 68, 10, 5, C_EYE_GOLD);
  } else if (currentMood == MOOD_G_CAT_ROYAL) {
    drawCatEarsAndWhiskers(C_EYE_GOLD);
    for (int i = 0; i < 2; i++) {
      int cx = (i == 0) ? 66 : 174;
      display.fillCircle(cx, 112, 32, C_EYE_GOLD);
      display.fillCircle(cx, 112, 14, C_BG);
      display.fillCircle(cx + 6, 104, 4, C_WHITE);
    }
  } else if (currentMood == MOOD_CYCLOPS) {
    rightEye.w = rightEye.targetW = 0; drawUltraProEye(leftEye, true);
  } else {
    drawUltraProEye(leftEye, true); drawUltraProEye(rightEye, false);
    if (currentMood == MOOD_CRY || currentMood == MOOD_G_YAWN_TEAR) display.drawBitmap(44, 168 + (now / 120) % 18, bmp_tiny_drop, 8, 8, C_BLUE);
    if (currentMood == MOOD_G_SHY_BLUSH) {
      display.fillRoundRect(16, 162, 32, 10, 5, C_PINK);
      display.fillRoundRect(192, 162, 32, 10, 5, C_PINK);
    }
  }

  // Пасхалка «Режим турбо-мурчания» (5 быстрых тапов) или плашка смены характера
  extern unsigned long superCatUntil;
  if (now < superCatUntil) {
    uint16_t rainbow[6] = { C_RED, C_ORANGE, C_YELLOW, C_GREEN, C_EYE_CYAN, C_PINK };
    uint16_t rCol = rainbow[(now / 120) % 6];
    display.drawRoundRect(4, 4, 232, 232, 16, rCol);
    display.drawRoundRect(6, 6, 228, 228, 14, rCol);
    display.fillRoundRect(16, 198, 208, 28, 8, C_DARK_CARD);
    display.drawRoundRect(16, 198, 208, 28, 8, rCol);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(rCol);
    u8g2_for_adafruit_gfx.setCursor(38, 217);
    u8g2_for_adafruit_gfx.print("ТУРБО-МУРЧАНИЕ!");
  } else if (now < charBannerUntil) {
    display.fillRoundRect(12, 198, 216, 28, 8, C_DARK_CARD);
    display.drawRoundRect(12, 198, 216, 28, 8, col);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(22, 217);
    if (robotCharacter == CHAR_FRIENDLY) u8g2_for_adafruit_gfx.print("ХАРАКТЕР: ДРУЖЕЛЮБ");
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
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_RED);
    u8g2_for_adafruit_gfx.setCursor(186, 18);
    u8g2_for_adafruit_gfx.print("FRI 13");
  }

  if ((cactusWater < 20 || cactusLight < 20) && ((now / 600) % 2 == 0)) {
    display.drawBitmap(12, 10, bmp_tiny_drop, 8, 8, C_CYAN);
  }
}

/// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 13А-1 (ЧАСТЬ А): ЧАСЫ И МИРОВОЕ ВРЕМЯ
// =========================================================================
void drawClock() {
  struct tm t;
  if (!getFastLocalTime(&t)) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(32, 125);
    u8g2_for_adafruit_gfx.print(isOfflineMode ? "Офлайн (нет NTP)" : "Синхронизация...");
    return;
  }
  bool isLeetTime = (t.tm_hour == 13 && t.tm_min == 37);
  if (isLeetTime) {
    display.fillRect(0, 0, 240, 26, C_GREEN);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    u8g2_for_adafruit_gfx.setCursor(44, 18);
    u8g2_for_adafruit_gfx.print("13:37 // LEET CAT");
  }

  display.setTextColor(isLeetTime ? C_GREEN : C_CYAN);
  display.setFont(&FreeSansBold18pt7b);
  display.setTextSize(2);
  char timeStr[6]; sprintf(timeStr, "%02d:%02d", t.tm_hour, t.tm_min);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(timeStr, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2 - 4, 108);
  display.print(timeStr);
  display.setTextSize(1);

  const char* fullDays[] = {"Воскресенье", "Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота"};
  const char* monGen[]   = {"января","февраля","марта","апреля","мая","июня","июля","августа","сентября","октября","ноября","декабря"};
  char dateLine[40];
  sprintf(dateLine, "%d %s %d", t.tm_mday, monGen[t.tm_mon], t.tm_year + 1900);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  int dw = u8g2_for_adafruit_gfx.getUTF8Width(dateLine);
  u8g2_for_adafruit_gfx.setCursor((240 - dw) / 2, 152);
  u8g2_for_adafruit_gfx.print(dateLine);

  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  int ww = u8g2_for_adafruit_gfx.getUTF8Width(fullDays[t.tm_wday]);
  u8g2_for_adafruit_gfx.setCursor((240 - ww) / 2, 180);
  u8g2_for_adafruit_gfx.print(fullDays[t.tm_wday]);

  display.drawFastHLine(12, 204, 216, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(54, 226);
  u8g2_for_adafruit_gfx.print("1 тап: мировое время");
}

void drawWorldClock() {
  time_t now = time(nullptr);
  struct tm mskTm, tokTm;
  setenv("TZ", "MSK-3", 1); tzset(); localtime_r(&now, &mskTm);
  setenv("TZ", "JST-9", 1); tzset(); localtime_r(&now, &tokTm);
  setenv("TZ", tzString.isEmpty() ? "YEKT-5" : tzString.c_str(), 1); tzset();

  display.fillRect(0, 0, 240, 26, C_BLUE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(56, 18);
  u8g2_for_adafruit_gfx.print("МИРОВОЕ ВРЕМЯ");

  display.drawFastVLine(120, 34, 150, C_GRAY);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(32, 62);  u8g2_for_adafruit_gfx.print("МОСКВА");
  u8g2_for_adafruit_gfx.setCursor(156, 62); u8g2_for_adafruit_gfx.print("ТОКИО");

  display.setFont(&FreeSansBold18pt7b);
  display.setTextColor(C_WHITE);
  char mStr[10], tStr[10];
  sprintf(mStr, "%02d:%02d", mskTm.tm_hour, mskTm.tm_min);
  sprintf(tStr, "%02d:%02d", tokTm.tm_hour, tokTm.tm_min);
  display.setCursor(14, 125);  display.print(mStr);
  display.setCursor(134, 125); display.print(tStr);

  display.drawFastHLine(12, 200, 216, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(16, 224);
  if (isOfflineMode) u8g2_for_adafruit_gfx.print("Режим: Офлайн");
  else u8g2_for_adafruit_gfx.print("IP: " + WiFi.localIP().toString());
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 13А-1 (ЧАСТЬ Б): ПОГОДА И МЕТЕОСТАНЦИЯ
// =========================================================================
void drawWeatherCard() {
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(44, 125);
    u8g2_for_adafruit_gfx.print("Погода: Офлайн");
    return;
  }

  display.fillRect(0, 0, 240, 26, C_CYAN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  String c = city; c.toUpperCase();
  if (c.length() > 22) c = c.substring(0, 21) + ".";
  u8g2_for_adafruit_gfx.setCursor(10, 18);
  u8g2_for_adafruit_gfx.print(c);

  uint16_t iconCol = (weatherMain == "Clear") ? C_YELLOW : ((weatherMain == "Rain") ? C_BLUE : C_LIGHT);
  display.drawBitmap(182, 42, getBigIcon(weatherMain), 32, 32, iconCol);

  display.setFont(&FreeSansBold18pt7b);
  display.setTextSize(2);
  display.setTextColor(C_WHITE);
  int tempInt = (int)round(temperature);
  display.setCursor(12, 98);
  display.print(tempInt);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(String(tempInt).c_str(), 12, 98, &x1, &y1, &w, &h);
  display.drawCircle(x1 + w + 12, 48, 6, C_YELLOW);
  display.setTextSize(1);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(14, 138);
  u8g2_for_adafruit_gfx.print("Влажность: "); u8g2_for_adafruit_gfx.print(humidity); u8g2_for_adafruit_gfx.print("%");

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(14, 164);
  u8g2_for_adafruit_gfx.print("Ощущается: "); u8g2_for_adafruit_gfx.print((int)round(feelsLike)); u8g2_for_adafruit_gfx.print(" C");

  display.drawFastHLine(12, 198, 216, C_GRAY);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(14, 222);
  u8g2_for_adafruit_gfx.print(weatherDesc + " (1/5)");
}

void drawMeteoStationPage() {
  display.fillRect(0, 0, 240, 26, C_BLUE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(56, 18);
  u8g2_for_adafruit_gfx.print("МЕТЕОСТАНЦИЯ");

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(40, 125);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
    return;
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(14, 48);
  u8g2_for_adafruit_gfx.print("АТМОСФЕРНОЕ ДАВЛЕНИЕ:");

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  char bPress[28];
  sprintf(bPress, "%d мм рт. ст.", pressureMmHg);
  u8g2_for_adafruit_gfx.setCursor(14, 72);
  u8g2_for_adafruit_gfx.print(bPress);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setCursor(14, 92);
  if (pressureMmHg < 735)      { u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE); u8g2_for_adafruit_gfx.print("Пониженное (возможны осадки)"); }
  else if (pressureMmHg > 758) { u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);   u8g2_for_adafruit_gfx.print("Повышенное (ясная погода)"); }
  else                         { u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);  u8g2_for_adafruit_gfx.print("Нормальное давление"); }

  display.drawFastHLine(12, 108, 216, C_GRAY);

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(14, 130);
  u8g2_for_adafruit_gfx.print("СКОРОСТЬ И НАПРАВЛЕНИЕ ВЕТРА:");

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  char bWind[28];
  sprintf(bWind, "%.1f м/с (%s)", windSpeedMs, getWindDirText(windDirDeg).c_str());
  u8g2_for_adafruit_gfx.setCursor(14, 154);
  u8g2_for_adafruit_gfx.print(bWind);

  display.drawFastHLine(12, 198, 216, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(36, 222);
  u8g2_for_adafruit_gfx.print("1 тап: прогноз на 3 дня (2/5)");
}

void drawForecastPage() {
  display.fillRect(0, 0, 240, 26, C_CYAN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(44, 18);
  u8g2_for_adafruit_gfx.print("ПРОГНОЗ НА 3 ДНЯ");

  display.drawFastVLine(80, 36, 150, C_GRAY);
  display.drawFastVLine(160, 36, 150, C_GRAY);

  for (int i = 0; i < 3; i++) {
    int centerX = i * 80 + 40;
    String d = fcast[i].dayName.isEmpty() ? "..." : fcast[i].dayName;
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    int dw = u8g2_for_adafruit_gfx.getUTF8Width(d.c_str());
    u8g2_for_adafruit_gfx.setCursor(centerX - dw / 2, 58);
    u8g2_for_adafruit_gfx.print(d);

    uint16_t ic = (fcast[i].iconType == "Clear") ? C_YELLOW : ((fcast[i].iconType == "Rain") ? C_BLUE : C_LIGHT);
    display.drawBitmap(centerX - 8, 82, getMiniIcon(fcast[i].iconType), 16, 16, ic);

    display.setFont(&FreeSansBold12pt7b);
    display.setTextColor(C_WHITE);
    int16_t x1, y1; uint16_t w, h;
    display.getTextBounds(String(fcast[i].temp).c_str(), 0, 0, &x1, &y1, &w, &h);
    display.setCursor(centerX - (w / 2) - 4, 148);
    display.print(fcast[i].temp);
    display.drawCircle(centerX + (w / 2) + 4, 132, 3, C_YELLOW);
  }

  display.drawFastHLine(12, 198, 216, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(28, 222);
  u8g2_for_adafruit_gfx.print("1 тап: воздух и УФ-индекс (3/5)");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 13А-2 ИЗ 20: ВОЗДУХ/УФ И МАГНИТНЫЕ БУРИ
// =========================================================================
void drawAirQualityPage() {
  display.fillRect(0, 0, 240, 26, C_GREEN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(44, 18);
  u8g2_for_adafruit_gfx.print("ВОЗДУХ И УФ-ИНДЕКС");

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(40, 125);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
    return;
  }

  uint16_t aqiCol = C_GREEN;
  const char* aqiTxt = "Отличный воздух";
  if (airAqi > 80)      { aqiCol = C_RED;    aqiTxt = "Грязный воздух"; }
  else if (airAqi > 60) { aqiCol = C_ORANGE; aqiTxt = "Повышенный AQI"; }
  else if (airAqi > 40) { aqiCol = C_YELLOW; aqiTxt = "Умеренный воздух"; }
  else if (airAqi > 20) { aqiCol = C_CYAN;   aqiTxt = "Хороший воздух"; }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(14, 46);
  u8g2_for_adafruit_gfx.print("КАЧЕСТВО ВОЗДУХА (EU AQI):");

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(aqiCol);
  u8g2_for_adafruit_gfx.setCursor(14, 68);
  u8g2_for_adafruit_gfx.print("AQI: " + String(airAqi) + " (" + String(aqiTxt) + ")");

  // Цветная шкала индекса AQI
  display.drawRect(14, 76, 212, 12, C_GRAY);
  int barAqi = constrain(map(airAqi, 0, 100, 0, 206), 4, 206);
  display.fillRect(17, 79, barAqi, 6, aqiCol);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(14, 104);
  u8g2_for_adafruit_gfx.print("Мелкая пыль PM2.5: " + String(airPm25, 1) + " мкг/м3");

  display.drawFastHLine(12, 114, 216, C_GRAY);

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(14, 134);
  u8g2_for_adafruit_gfx.print("УЛЬТРАФИОЛЕТ (УФ-ИНДЕКС):");

  uint16_t uvCol = (uvIndexMax >= 6.0) ? C_RED : ((uvIndexMax >= 3.0) ? C_YELLOW : C_GREEN);
  const char* uvAdvice = (uvIndexMax >= 6.0) ? "Нужны очки и крем" : ((uvIndexMax >= 3.0) ? "Умеренное солнце" : "Безопасно (очки не нужны)");
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(uvCol);
  u8g2_for_adafruit_gfx.setCursor(14, 156);
  u8g2_for_adafruit_gfx.print("УФ: " + String(uvIndexMax, 1));

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(14, 176);
  u8g2_for_adafruit_gfx.print(uvAdvice);

  display.drawFastHLine(12, 198, 216, C_GRAY);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(32, 222);
  u8g2_for_adafruit_gfx.print("1 тап: магнитные бури (4/5)");
}

void drawGeomagPage() {
  display.fillRect(0, 0, 240, 26, C_PURPLE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(46, 18);
  u8g2_for_adafruit_gfx.print("МАГНИТНЫЕ БУРИ");

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(40, 125);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
    return;
  }

  int kpInt = constrain((int)round(geomagKp), 1, 9);
  uint16_t kpCol = C_GREEN;
  const char* kpStatus = "Спокойное поле";
  const char* kpTip    = "Отличное самочувствие!";

  if (geomagKp >= 6.0)      { kpCol = C_RED;    kpStatus = "Сильная буря (G2+)"; kpTip = "Больше отдыхай и пей воду"; }
  else if (geomagKp >= 5.0) { kpCol = C_ORANGE; kpStatus = "Магнитная буря (G1)"; kpTip = "Возможна сонливость"; }
  else if (geomagKp >= 4.0) { kpCol = C_YELLOW; kpStatus = "Возмущения поля";    kpTip = "Небольшие колебания"; }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(kpCol);
  u8g2_for_adafruit_gfx.setCursor(14, 54);
  u8g2_for_adafruit_gfx.print("Индекс Kp: " + String(geomagKp, 1) + " / 9");

  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(14, 78);
  u8g2_for_adafruit_gfx.print(kpStatus);

  // 9-балльная цветная шкала геомагнитной активности
  for (int b = 1; b <= 9; b++) {
    int bx = 14 + (b - 1) * 24;
    int bh = 16 + b * 4;
    uint16_t segCol = (b <= 3) ? C_GREEN : ((b == 4) ? C_YELLOW : ((b <= 6) ? C_ORANGE : C_RED));
    if (b <= kpInt) display.fillRoundRect(bx, 148 - bh, 19, bh, 3, segCol);
    else            display.drawRoundRect(bx, 148 - bh, 19, bh, 3, C_GRAY);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(14, 174);
  u8g2_for_adafruit_gfx.print(kpTip);

  display.drawFastHLine(12, 198, 216, C_GRAY);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(32, 222);
  u8g2_for_adafruit_gfx.print("1 тап: погода сейчас (5/5)");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 13Б ИЗ 20: ЧАТ/ШУТКИ ИИ, АРТ, К-Н-Б
// =========================================================================
int aiScrollX = 240;
int cachedScrollWidth = 220;
String lastScrolledText = "";
unsigned long lastScrollTick = 0;

void drawAiThoughtPage() {
  unsigned long now = millis();
  u8g2_for_adafruit_gfx.setFontMode(1);
  // Крупный чёткий шрифт 9x15 одной строкой по центру рамки (без мелкой каши)
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);

  if (aiThought != lastScrolledText) {
    lastScrolledText = aiThought;
    aiScrollX = 240;
    cachedScrollWidth = u8g2_for_adafruit_gfx.getUTF8Width(lastScrolledText.c_str());
    if (cachedScrollWidth < 60) cachedScrollWidth = lastScrolledText.length() * 8;
  }

  display.fillRect(0, 0, 240, 26, isOfflineMode ? C_ORANGE : C_PURPLE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(32, 18);
  u8g2_for_adafruit_gfx.print(isOfflineMode ? "ШУТКА КОТА-БАТОНА" : "ОТВЕТ / ШУТКА ИИ");

  display.fillRoundRect(8, 46, 224, 134, 12, C_DARK_CARD);
  display.drawRoundRect(8, 46, 224, 134, 12, C_PURPLE);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(aiScrollX, 118);
  u8g2_for_adafruit_gfx.print(lastScrolledText);

  // Мягкая обрезка бегущей строки строго по внутренним краям рамки
  display.fillRect(0, 52, 10, 122, C_BG);
  display.fillRect(230, 52, 10, 122, C_BG);
  display.drawFastVLine(8, 52, 122, C_PURPLE);
  display.drawFastVLine(231, 52, 122, C_PURPLE);

  if (now - lastScrollTick > 22) {
    lastScrollTick = now;
    aiScrollX -= 3;
    if (aiScrollX < -cachedScrollWidth - 20) aiScrollX = 240;
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(62, 218);
  u8g2_for_adafruit_gfx.print("1 тап: новая шутка");
}

void drawAiCatPage() {
  // При переходе на экран НЕ отправляем запрос в ИИ сами — показываем встроенный рисунок,
  // а генерация нейросетью запускается только по 1 тапу или из веб-пульта
  if (!hasAiCat) {
    loadBuiltInPixelArt();
  }
  display.fillRect(0, 0, 240, 26, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(aiCatColor);
  int w = u8g2_for_adafruit_gfx.getUTF8Width(artStatus.c_str());
  u8g2_for_adafruit_gfx.setCursor(max(8, (240 - w) / 2), 18);
  u8g2_for_adafruit_gfx.print(artStatus);

  // Масштаб пиксель-арта 6x9 (192x144 пикселя по центру экрана 240x240)
  int scaleX = 6, scaleY = 9;
  int startX = (240 - 32 * scaleX) / 2;
  int startY = 40;
  display.drawRoundRect(startX - 6, startY - 6, 32 * scaleX + 12, 16 * scaleY + 12, 8, aiCatColor);

  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 32; x++)
      if (aiCatGrid[y][x]) display.fillRect(startX + x * scaleX, startY + y * scaleY, scaleX - 1, scaleY - 1, aiCatColor);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(44, 218);
  u8g2_for_adafruit_gfx.print("1 тап: новый рисунок (ИИ)");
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
  display.fillRect(0, 0, 240, 26, C_ORANGE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(54, 18);
  u8g2_for_adafruit_gfx.print("КАМЕНЬ-НОЖНИЦЫ");

  int displayItem = rpsChoice;
  if (rpsSpinning) {
    unsigned long elapsed = now - rpsSpinStart;
    if (elapsed < 1100) {
      displayItem = (elapsed / 120) % 3;
      static int lastTick = -1;
      if (displayItem != lastTick) { lastTick = displayItem; playNote(600 + displayItem * 200, 22); }
    } else {
      rpsSpinning = false;
      playHappySound();
    }
  }
  const unsigned char* bmp = (displayItem == 1) ? bmp_scissors : (displayItem == 2 ? bmp_paper : bmp_rock);
  String label = (displayItem == 1) ? "НОЖНИЦЫ" : (displayItem == 2 ? "БУМАГА" : "КАМЕНЬ");
  uint16_t itemCol = (displayItem == 1) ? C_CYAN : (displayItem == 2 ? C_GREEN : C_YELLOW);

  int sc = 3, ox = 84, oy = 48;
  for (int r = 0; r < 24; r++) {
    for (int c = 0; c < 24; c++) {
      uint8_t byteVal = pgm_read_byte(&bmp[r * 3 + (c / 8)]);
      if (byteVal & (0x80 >> (c % 8))) {
        display.fillRect(ox + c * sc, oy + r * sc, sc, sc, itemCol);
      }
    }
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(itemCol);
  String showTxt = rpsSpinning ? "Выбираю..." : label;
  int lw = u8g2_for_adafruit_gfx.getUTF8Width(showTxt.c_str());
  u8g2_for_adafruit_gfx.setCursor((240 - lw) / 2, 160);
  u8g2_for_adafruit_gfx.print(showTxt);

  display.drawFastHLine(12, 198, 216, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(58, 222);
  u8g2_for_adafruit_gfx.print("1 тап: сыграть ещё");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 14А ИЗ 20: КАЛЕНДАРЬ И КУБИКИ (240x240)
// =========================================================================
int calMonthOffset = 0;

String getRuHolidayName(int d, int m) {
  if (m == 1 && d >= 1 && d <= 8) return (d == 7) ? "Рождество Христово" : "Новогодние каникулы";
  if (m == 2 && d == 23) return "День защитника Отечества";
  if (m == 3 && d == 8)  return "Международный женский день";
  if (m == 5 && d == 1)  return "Праздник Весны и Труда";
  if (m == 5 && d == 9)  return "День Победы";
  if (m == 6 && d == 1)  return "День защиты детей!";
  if (m == 6 && d == 12) return "День России";
  if (m == 7 && d == 6)  return "День рождения Кота-Батона!";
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
  int curY = 2026, curM = 12, curD = 11;
  if (getFastLocalTime(&t)) { curY = t.tm_year + 1900; curM = t.tm_mon + 1; curD = t.tm_mday; }

  int totalMonths = (curY * 12 + (curM - 1)) + calMonthOffset;
  int viewY = totalMonths / 12, viewM = (totalMonths % 12) + 1;
  const char* mNames[] = { "ЯНВАРЬ","ФЕВРАЛЬ","МАРТ","АПРЕЛЬ","МАЙ","ИЮНЬ","ИЮЛЬ","АВГУСТ","СЕНТЯБРЬ","ОКТЯБРЬ","НОЯБРЬ","ДЕКАБРЬ" };

  display.fillRect(0, 0, 240, 26, C_CYAN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(16, 18);
  u8g2_for_adafruit_gfx.print(mNames[viewM - 1]); u8g2_for_adafruit_gfx.print(" "); u8g2_for_adafruit_gfx.print(viewY);

  const char* wd[] = {"Пн", "Вт", "Ср", "Чт", "Пт", "Сб", "Вс"};
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  for (int i = 0; i < 7; i++) {
    u8g2_for_adafruit_gfx.setForegroundColor(i >= 5 ? C_RED : C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(12 + i * 32, 42);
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

  int row = 0, col = firstWd;
  for (int d = 1; d <= daysCount; d++) {
    int x = 10 + col * 32, y = 64 + row * 23;
    bool isToday = (calMonthOffset == 0 && d == curD);
    bool isHol = !getRuHolidayName(d, viewM).isEmpty();
    if (isToday) {
      display.fillRoundRect(x - 3, y - 13, 22, 17, 4, C_YELLOW);
      u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    } else {
      u8g2_for_adafruit_gfx.setForegroundColor((col >= 5 || isHol) ? C_RED : C_WHITE);
    }
    u8g2_for_adafruit_gfx.setCursor(x + (d < 10 ? 4 : 1), y);
    u8g2_for_adafruit_gfx.print(d);
    if (++col > 6) { col = 0; row++; }
  }

  display.drawFastHLine(8, 204, 224, C_GRAY);
  u8g2_for_adafruit_gfx.setForegroundColor(!activeHoliday.isEmpty() ? C_YELLOW : C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(10, 224);
  u8g2_for_adafruit_gfx.print(!activeHoliday.isEmpty() ? activeHoliday : "1 тап: следующий месяц");
}

int diceD6Val = 6; bool diceD6Spin = false; unsigned long diceD6Start = 0;
void rollDiceD6() { currentPage = 8; diceD6Spin = true; diceD6Start = millis(); diceD6Val = random(1, 7); lastUserInteraction = millis(); }

void drawDiceD6Page() {
  unsigned long now = millis();
  display.fillRect(0, 0, 240, 26, C_GREEN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(56, 18);
  u8g2_for_adafruit_gfx.print("КУБИК D6 (1-6)");

  int val = diceD6Val;
  if (diceD6Spin) {
    if (now - diceD6Start < 800) { val = ((now - diceD6Start) / 80) % 6 + 1; playNote(500 + val * 90, 18); }
    else { diceD6Spin = false; playHappySound(); }
  }
  int cx = 120, cy = 114, r = 8;
  display.drawRoundRect(cx - 52, cy - 52, 104, 104, 16, C_WHITE);
  display.drawRoundRect(cx - 50, cy - 50, 100, 100, 14, C_GREEN);
  uint16_t dotCol = (val == 6) ? C_YELLOW : C_CYAN;
  if (val == 1 || val == 3 || val == 5) display.fillCircle(cx, cy, r, dotCol);
  if (val >= 2) { display.fillCircle(cx - 26, cy - 26, r, dotCol); display.fillCircle(cx + 26, cy + 26, r, dotCol); }
  if (val >= 4) { display.fillCircle(cx + 26, cy - 26, r, dotCol); display.fillCircle(cx - 26, cy + 26, r, dotCol); }
  if (val == 6) { display.fillCircle(cx - 26, cy, r, dotCol); display.fillCircle(cx + 26, cy, r, dotCol); }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(66, 218);
  u8g2_for_adafruit_gfx.print("1 тап: бросить D6");
}

int coinVal = 0; bool coinSpin = false; unsigned long coinStart = 0;
void flipCoin() { currentPage = 9; coinSpin = true; coinStart = millis(); coinVal = random(0, 2); lastUserInteraction = millis(); }

void drawCoinPage() {
  unsigned long now = millis();
  display.fillRect(0, 0, 240, 26, C_YELLOW);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(26, 18);
  u8g2_for_adafruit_gfx.print("МОНЕТКА (ОРЁЛ/РЕШКА)");

  int val = coinVal;
  if (coinSpin) {
    if (now - coinStart < 850) { val = ((now - coinStart) / 85) % 2; playNote(700 + val * 250, 18); }
    else { coinSpin = false; playHappySound(); }
  }
  int rx = coinSpin ? (10 + abs((int)(sin(now / 60.0) * 46))) : 56;
  uint16_t cCol = (val == 0) ? C_YELLOW : C_ORANGE;
  display.drawCircle(120, 114, 56, cCol);
  display.drawRoundRect(120 - rx, 58, rx * 2, 112, min(rx, 56), cCol);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(cCol);
  const char* sideTxt = (val == 0) ? "ОРЁЛ" : "РЕШКА";
  int sw = u8g2_for_adafruit_gfx.getUTF8Width(sideTxt);
  u8g2_for_adafruit_gfx.setCursor((240 - sw) / 2, 119);
  u8g2_for_adafruit_gfx.print(sideTxt);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(62, 218);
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
  display.fillRect(0, 0, 240, 26, C_ORANGE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(44, 18);
  u8g2_for_adafruit_gfx.print(isDiceD20 ? "КУБИК D20 (1-20)" : "КУБИК D12 (1-12)");

  int val = dicePolyVal;
  if (dicePolySpin) {
    if (now - dicePolyStart < 850) { val = ((now - dicePolyStart) / 60) % (isDiceD20 ? 20 : 12) + 1; playNote(550 + (val % 6) * 110, 18); }
    else { dicePolySpin = false; playHappySound(); }
  }
  display.drawRoundRect(66, 56, 108, 108, 18, C_ORANGE);
  display.drawRoundRect(68, 58, 104, 104, 16, C_YELLOW);

  display.setFont(&FreeSansBold18pt7b);
  display.setTextSize(2);
  display.setTextColor(val == (isDiceD20 ? 20 : 12) ? C_GREEN : C_WHITE);
  String s = String(val);
  int16_t x1, y1; uint16_t w, h;
  display.getTextBounds(s.c_str(), 0, 0, &x1, &y1, &w, &h);
  display.setCursor(120 - w / 2 - 4, 132);
  display.print(s);
  display.setTextSize(1);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(26, 218);
  u8g2_for_adafruit_gfx.print("1:Бросок  2:D12/D20  3:Печенька");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 14Б ИЗ 20: ВАЛЮТЫ И ЛУНА (240x240)
// =========================================================================
void drawCurrencyPage() {
  unsigned long now = millis();
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED && (rateUsdRub <= 0.0 || now - lastRatesUpdate > 1800000UL)) {
    display.fillRect(0, 0, 240, 26, C_GREEN);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    u8g2_for_adafruit_gfx.setCursor(44, 18);
    u8g2_for_adafruit_gfx.print("ОБНОВЛЯЮ КУРСЫ...");
    pushFrame();
    fetchCurrencyRates();
    if (rateUsdRub <= 0.0 && rateEurRub <= 0.0 && rateCnyRub <= 0.0) {
      lastRatesUpdate = now - 1770000UL;
    }
  }

  display.fillRect(0, 0, 240, 26, C_GREEN);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(62, 18);
  u8g2_for_adafruit_gfx.print("КУРСЫ ЦБ РФ");

  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    u8g2_for_adafruit_gfx.setCursor(40, 125);
    u8g2_for_adafruit_gfx.print("Нет сети (Офлайн)");
  } else {
    display.fillRoundRect(12, 38, 216, 44, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(22, 65);
    u8g2_for_adafruit_gfx.print("$ USD: ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.print(rateUsdRub > 0 ? String(rateUsdRub, 2) + " ₽" : "Нет данных");

    display.fillRoundRect(12, 90, 216, 44, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(22, 117);
    u8g2_for_adafruit_gfx.print("€ EUR: ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.print(rateEurRub > 0 ? String(rateEurRub, 2) + " ₽" : "Нет данных");

    display.fillRoundRect(12, 142, 216, 44, 8, C_DARK_CARD);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(22, 169);
    u8g2_for_adafruit_gfx.print("¥ CNY: ");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.print(rateCnyRub > 0 ? String(rateCnyRub, 2) + " ₽" : "Нет данных");
  }

  display.drawFastHLine(12, 198, 216, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(62, 222);
  u8g2_for_adafruit_gfx.print("1 тап: обновить курсы");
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
  else if (phase < 0.78) phaseName = "Третья четверть";
  else phaseName = "Старая Луна";

  display.fillRect(0, 0, 240, 26, C_BLUE);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  u8g2_for_adafruit_gfx.setCursor(74, 18);
  u8g2_for_adafruit_gfx.print("ФАЗЫ ЛУНЫ");

  // Большой графический диск Луны сверху (центр X=120, Y=88, R=42)
  int cx = 120, cy = 88, R = 42;
  display.fillCircle(cx, cy, R, C_DARK_CARD);
  display.drawCircle(cx, cy, R, C_GRAY);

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
  if (illum > 25) {
    display.fillCircle(cx + 10, cy - 10, 5, C_ORANGE);
    display.fillCircle(cx - 8, cy + 12, 4, C_ORANGE);
    display.fillCircle(cx + 14, cy + 14, 3, C_ORANGE);
  }

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  int pw = u8g2_for_adafruit_gfx.getUTF8Width(phaseName);
  u8g2_for_adafruit_gfx.setCursor((240 - pw) / 2, 156);
  u8g2_for_adafruit_gfx.print(phaseName);

  display.drawFastHLine(12, 174, 216, C_GRAY);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(26, 198);
  u8g2_for_adafruit_gfx.print("Освещённость: "); u8g2_for_adafruit_gfx.print(illum); u8g2_for_adafruit_gfx.print("%");

  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  u8g2_for_adafruit_gfx.setCursor(26, 222);
  u8g2_for_adafruit_gfx.print("Лунный день: "); u8g2_for_adafruit_gfx.print(moonAge); u8g2_for_adafruit_gfx.print(" из 29");
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 14В-1 ИЗ 20: ДЕТСКИЕ ПРАЗДНИКИ (1/2)
// =========================================================================
const char* const yearEvents366[366] PROGMEM = {
  // ЯНВАРЬ (31 день: индексы 0..30)
  "ПРАЗДНИК|Новый год и время подарков!", "ЧУДО|День научной фантастики", "ИСТОРИЯ|День рождения соломинки для коктейля", "ОТКРЫТИЕ|День азбуки Брайля",
  "ПРИРОДА|День рождения снежинки", "СОЧЕЛЬНИК|Рождественский сочельник", "ПРАЗДНИК|Рождество Христово", "КИНО|День детского кино и сказок",
  "ТАНЕЦ|День хореографа и красивых танцев", "ТЕХНИКА|День рождения первого метро", "ПРИРОДА|День заповедников и нацпарков", "СКАЗКА|День рождения Шарля Перро (Золушка)",
  "ТЕХНИКА|День рождения резиновой уточки", "ТРАДИЦИЯ|Старый Новый год", "ИГРА|День рождения шляпы и цилиндра", "МУЗЫКА|Всемирный день группы The Beatles",
  "ОТКРЫТИЕ|День детских изобретений!", "ЗИМА|День снеговика", "ТРАДИЦИЯ|Крещение Господне", "ПРИРОДА|День осведомлённости о пингвинах",
  "ПРАЗДНИК|Международный день объятий", "ВКУСНЯШКА|День рождения попкорна", "ТВОРЧЕСТВО|День ручного письма и красивых букв", "ВКУСНЯШКА|Международный день эскимо!",
  "ПРАЗДНИК|Татьянин день (День студентов)", "СЕМЬЯ|День супругов и семейного тепла", "ИГРА|День рождения Льюиса Кэрролла (Алиса)", "ИГРА|Международный день конструктора LEGO!",
  "ТЕХНИКА|День изобретения автомобиля", "СКАЗКА|День Деда Мороза и Снегурки", "ЧУДО|День фокусников и волшебников",

  // ФЕВРАЛЬ (29 дней с учётом високосного года: индексы 31..59)
  "ЧТЕНИЕ|Всемирный день чтения вслух", "ПРИРОДА|День сурка (предсказатель весны)", "СКАЗКА|День рождения Винни-Пуха", "ТЕХНИКА|День рождения резиновых сапожек",
  "УМНИКИ|День эрудита и смекалки", "ИГРА|День рождения куклы Барби", "ТЕХНИКА|День рождения огнетушителя", "НАУКА|День российской науки и открытий",
  "ВКУСНЯШКА|Международный день пиццы!", "СКАЗКА|День рождения Домового", "ТЕХНИКА|День рождения парохода", "НАУКА|День рождения Чарльза Дарвина",
  "ТЕХНИКА|Всемирный день радио", "ПРАЗДНИК|День всех влюблённых и книгодарения", "ПРИРОДА|День бегемота", "ЗИМА|День валенок",
  "ПРАЗДНИК|День спонтанного проявления доброты", "КОСМОС|День открытия планеты Плутон", "ПРИРОДА|Всемирный день защиты китов", "ВКУСНЯШКА|День вишнёвого пирога",
  "ЯЗЫК|Международный день родного языка", "ТЕХНИКА|День рождения компакт-диска", "ПРАЗДНИК|День защитника Отечества", "ИГРА|День рождения настольных игр",
  "НАУКА|День открытия тайны ДНК", "ОТДЫХ|Всемирный день неторопливости", "ПРИРОДА|Международный день полярного медведя", "ЧУДО|День рождения Калейдоскопа",
  "РЕДКИЙ ДЕНЬ|Високосный день (раз в 4 года!)",

  // МАРТ (31 день: индексы 60..90)
  "ПРАЗДНИК|Первый день весны и День кошек!", "ОГОНЬ|День рождения спички", "ПРИРОДА|Всемирный день дикой природы", "ТЕХНИКА|День рождения микрофона",
  "ТЕХНИКА|День рождения степлера", "УЛЫБКА|День зубной феи и здоровых зубок", "ТЕХНИКА|День рождения телефона", "ПРАЗДНИК|Международный женский день (8 Марта)",
  "КОСМОС|День рождения Юрия Гагарина", "СКАЗКА|День облачных слонов", "ТВОРЧЕСТВО|День рождения пластилина", "НАСТРОЕНИЕ|День запрета на уныние!",
  "КОСМОС|День открытия планеты Уран", "МАТЕМАТИКА|Международный день числа Пи", "ПРИРОДА|День защиты бельков (тюленят)", "ТЕХНИКА|День рождения цветного телевизора",
  "ТРАДИЦИЯ|День святого Патрика", "ТЕХНИКА|День рождения электрической бритвы", "МОРЕ|День моряка-подводника", "ПРАЗДНИК|Международный день счастья!",
  "ТЕАТР|Всемирный день кукольного театра", "ПРИРОДА|Всемирный день чистой воды", "ПОГОДА|Всемирный день метеоролога", "НЕБО|День штурманов и авиации",
  "СКАЗКА|День рождения почтовой открытки", "ЧУДО|День рождения воздушного шарика", "ПРАЗДНИК|Всемирный день театра", "ТЕХНИКА|День рождения стиральной машины",
  "ИГРА|День мыльных пузырей", "ПРИРОДА|День защиты Земли", "ЧУДО|День рождения Эйфелевой башни",

  // АПРЕЛЬ (30 дней: индексы 91..120)
  "ЮМОР|День смеха и День птиц!", "КНИГИ|Международный день детской книги", "ТЕХНИКА|День рождения мобильного телефона", "ТЕХНИКА|День рождения интернета",
  "ВКУСНЯШКА|Международный день супа", "ТЕХНИКА|День рождения трамвая", "ЗДОРОВЬЕ|Всемирный день здоровья", "МУЛЬТФИЛЬМЫ|День российской анимации (мультиков)!",
  "ПРИРОДА|День единорога и сказочных зверей", "СЕМЬЯ|День брата и сестры", "ИГРА|День рождения настольного тенниса", "КОСМОС|День космонавтики (Полёт Гагарина!)",
  "МУЗЫКА|Всемирный день рок-н-ролла", "ИГРА|День рождения игры «Скрэббл»", "ИСКУССТВО|Всемирный день искусства", "МУЗЫКА|Всемирный день голоса",
  "ЦИРК|Международный день цирка!", "ИСТОРИЯ|День памятников и древних замков", "ПРИРОДА|День подснежника", "ТЕХНИКА|День рождения велосипеда (первый заезд)",
  "ЧУДО|День рождения мультипликационного Микки", "ПРИРОДА|Международный день Матери-Земли", "КНИГИ|Всемирный день книг и сказок", "ПРИРОДА|День рождения заповедника «Кедровая падь»",
  "ПРИРОДА|Всемирный день пингвинов!", "СКАЗКА|День рождения Ганса Христиана Андерсена", "ИГРА|День рождения кубика и настолок", "ТЕХНИКА|День рождения воздушного змея",
  "ТАНЕЦ|Международный день танца", "ОГОНЬ|День пожарной охраны",

  // МАЙ (31 день: индексы 121..151)
  "ПРАЗДНИК|Праздник Весны и Труда", "СКАЗКА|День рождения доктора Айболита", "КОСМОС|Всемирный день Солнца!", "КОСМОС|День «Звёздных войн» (May the 4th)",
  "МОРЕ|День водолаза и подводных приключений", "ИГРА|День рождения игрушки «Йо-Йо»", "ТЕХНИКА|День радио и связи", "ПТИЦЫ|День перелётных птиц",
  "ПРАЗДНИК|День Великой Победы!", "ЗДОРОВЬЕ|День движения и утренней зарядки", "СКАЗКА|День рождения барона Мюнхгаузена", "ПРИРОДА|День экологического образования",
  "ПРИРОДА|День одуванчика", "ТЕХНИКА|День рождения вазелина и пластыря", "ПРАЗДНИК|Международный день семьи!", "ПРИРОДА|День биографов и историй",
  "ТЕХНИКА|День рождения интернета (WWW)", "ИСТОРИЯ|Международный день музеев", "ТРАДИЦИЯ|День русской печи и пирога", "ПРИРОДА|Всемирный день пчёл!",
  "СЕВЕР|День полярника и белых медведей", "ПРИРОДА|День рождения тюбика для зубной пасты", "ПРИРОДА|Всемирный день черепахи!", "КНИГИ|День славянской письменности и азбуки",
  "СКАЗКА|День полотенца и космических путешествий", "ПРИРОДА|День снежного барса", "КНИГИ|Общероссийский день библиотек", "ГРАНИЦА|День пограничника",
  "ТЕХНИКА|День рождения автомобиля на пару", "ПРИРОДА|День рождения божьей коровки", "ПРИРОДА|Всемирный день попугая",

  // ИЮНЬ (30 дней: индексы 152..181)
  "ПРАЗДНИК|Первый день лета и День защиты детей!", "ВКУСНЯШКА|День здорового питания и фруктов", "СПОРТ|Всемирный день велосипеда!", "ИГРА|День рождения кубика Рубика (изобретение)",
  "ПРИРОДА|Всемирный день окружающей среды", "ПРАЗДНИК|Пушкинский день (День сказок Пушкина!)", "ТЕХНИКА|День рождения видеомагнитофона", "МОРЕ|Всемирный день океанов!",
  "ПРАЗДНИК|Международный день друзей!", "МУЛЬТФИЛЬМЫ|День рождения студии «Союзмультфильм»!", "ПРИРОДА|День рождения ландыша", "ПРАЗДНИК|День России!",
  "ТЕХНИКА|День рождения булавки", "ПРИРОДА|День кофейных зёрен и какао", "ПРИРОДА|День юннатов и юных натуралистов", "ЛЕТО|День рождения лагеря «Артек»",
  "ПРИРОДА|День крокодила", "ИГРА|День рождения плюшевого мишки!", "СКАЗКА|День рождения бабочки", "ПРИРОДА|Всемирный день слонов и жирафов",
  "ЖИВОТНЫЕ|День кинолога и верных собак!", "ПАМЯТЬ|День памяти и скорби", "СПОРТ|Международный Олимпийский день", "ТЕХНИКА|День рождения тепловоза",
  "ДРУЖБА|День дружбы и улыбок", "ТЕХНИКА|День рождения зубной щётки", "ПРАЗДНИК|День молодёжи", "УМНИКИ|День изобретателя и рационализатора",
  "ИГРА|День рождения фотоаппарата", "КОСМОС|Международный день астероида",
// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 14В-2 ИЗ 20: ДЕТСКИЕ ПРАЗДНИКИ (2/2)
// =========================================================================
  // ИЮЛЬ (31 день: индексы 182..212)
  "ЛЕТО|День рождения солнечных очков", "СПОРТ|Международный день спортивного журналиста", "ТЕХНИКА|День рождения первого трактора", "ТЕХНИКА|День рождения бумажного пакетика",
  "ПРИРОДА|День рождения розового фламинго", "ПРАЗДНИК|День рождения Кота-Батона!", "ТРАДИЦИЯ|Иван Купала (праздник лета и воды)", "ПРАЗДНИК|День семьи, любви и верности!",
  "МУЗЫКА|День рождения грампластинки", "ЛЕТО|День полевых цветов", "ВКУСНЯШКА|Всемирный день шоколада!", "ФОТО|День фотографа и красивых снимков",
  "ИГРА|День рождения кубика Рубика", "СКАЗКА|День рождения Мэри Поппинс", "ВКУСНЯШКА|День смородинового варенья", "ТВОРЧЕСТВО|День рисования на асфальте мелками!",
  "МОРЕ|День рождения морского конька", "ИГРА|День рождения игры «Тетрис»!", "ВКУСНЯШКА|День пирожков с малиновым вареньем", "ИГРА|Международный день шахмат!",
  "ЧУДО|День рождения мороженого в стаканчике", "НАУКА|Всемирный день мозга и загадок", "ПРИРОДА|Всемирный день китов и дельфинов!", "ПРИРОДА|День рождения кузнечика",
  "ПРИРОДА|День рождения стрекозы", "НЕБО|День парашютиста", "ВКУСНЯШКА|День рождения гамбургера", "ИСТОРИЯ|День Крещения Руси",
  "ПРИРОДА|Международный день тигра!", "ДРУЖБА|Международный день дружбы!", "СКАЗКА|День рождения Гарри Поттера!",

  // АВГУСТ (31 день: индексы 213..243)
  "ПРИРОДА|День рождения ёжика", "НЕБО|День воздушно-десантных войск", "ВКУСНЯШКА|День спелого арбуза!", "ТЕХНИКА|День рождения шампанского и лимонада",
  "ТЕХНИКА|Международный день светофора!", "ТЕХНИКА|День железных дорог и поездов", "ПРИРОДА|День рождения маяка", "СПОРТ|Международный день альпинизма",
  "КНИГИ|День книголюбов и интересных историй!", "ОГОНЬ|День рождения спичек", "ТЕХНИКА|День рождения телевизора", "ПРАЗДНИК|Международный день молодёжи",
  "УМНИКИ|Международный день левшей", "ВКУСНЯШКА|Медовый Спас (праздник мёда!)", "ИСТОРИЯ|День археолога и поиска кладов!", "ВКУСНЯШКА|День малинового варенья!",
  "ТРАДИЦИЯ|День рождения русского самовара", "ПУТЕШЕСТВИЯ|День географа и открытий", "ВКУСНЯШКА|Яблочный Спас и День фотографии", "МУЛЬТФИЛЬМЫ|День рождения Чебурашки!",
  "СКАЗКА|День рождения Василисы Премудрой", "ПРАЗДНИК|День Государственного флага РФ", "ПРИРОДА|День полёта божьих коровок", "ВКУСНЯШКА|День рождения картофельных чипсов",
  "ТЕХНИКА|День рождения консервной банки", "ЧУДО|День привлечения удачи!", "КИНО|День российского кино", "ВКУСНЯШКА|Ореховый Спас",
  "ТЕХНИКА|День рождения мотоцикла", "ПРИРОДА|Международный день китовой акулы", "ЖИВОТНЫЕ|День ветеринара (доктора Айболита!)",

  // СЕНТЯБРЬ (30 дней: индексы 244..273)
  "ПРАЗДНИК|День знаний (1 Сентября!)", "ТЕХНИКА|День рождения шариковой ручки", "СКАЗКА|День рождения Бременских музыкантов", "ИГРА|День рождения игры «Монополия»",
  "ДОБРОТА|Международный день благотворительности", "НЕБО|День полётов на воздушном шаре", "ИСТОРИЯ|День Бородинского сражения", "КНИГИ|Международный день грамотности",
  "КРАСОТА|Международный день красоты", "ПРИРОДА|День разноцветных букетов", "ТЕХНИКА|День граненого стакана", "СЕМЬЯ|День семейного общения",
  "ТЕХНИКА|День программиста (256-й день года!)", "НАУКА|День рождения рентгеновских лучей", "ПРИРОДА|День рождения лесных заповедников", "ПРИРОДА|День охраны озонового слоя",
  "СКАЗКА|День рождения Буратино", "КНИГИ|День рождения электронной книги", "УЛЫБКА|День рождения смайлика :-)!", "ПРИРОДА|День рождения жёлудя и дуба",
  "ИСТОРИЯ|День Куликовской битвы", "ПРИРОДА|Всемирный день без автомобиля", "ОСЕНЬ|День осеннего равноденствия", "СКАЗКА|День рождения Незнайки",
  "КНИГИ|День рождения комикса", "МОРЕ|Всемирный день моря!", "ПРАЗДНИК|День воспитателя и детского сада!", "НАУКА|День атомной энергетики",
  "ЗДОРОВЬЕ|Всемирный день сердца", "ТЕХНИКА|День интернета в России",

  // ОКТЯБРЬ (31 день: индексы 274..304)
  "ПРАЗДНИК|День пожилых людей и День музыки!", "УЛЫБКА|Всемирный день улыбки!", "ПРИРОДА|День грибников и осеннего леса", "КОСМОС|День запуска первого спутника Земли!",
  "ПРАЗДНИК|День учителя!", "ЖИВОТНЫЕ|День барсука", "ПРИРОДА|День осенних листьев", "МОРЕ|День рождения осьминога",
  "ПОЧТА|Всемирный день почты и писем", "ПРИРОДА|День шуршания листьями", "СЕМЬЯ|Международный день девочек", "КОСМОС|День открытия Америки Колумбом",
  "МУЗЫКА|День рождения группы «Битлз»", "ТРАДИЦИЯ|Покров Пресвятой Богородицы", "ЗДОРОВЬЕ|Всемирный день мытья рук!", "ВКУСНЯШКА|Всемирный день хлеба и булочек",
  "ПРИРОДА|День рождения чёрной пантеры", "ТЕХНИКА|День рождения галстука", "ШКОЛА|Всероссийский день лицеиста", "ТЕХНИКА|День рождения радиосвязи",
  "ИГРА|День лабиринта и головоломок!", "ПРИРОДА|Праздник Белых Журавлей", "ПРИРОДА|День рождения снежного барса", "ПРИРОДА|День рождения кенгуру",
  "ТВОРЧЕСТВО|Международный день художника!", "ЧУДО|Праздник приятных неожиданностей!", "МУЛЬТФИЛЬМЫ|Международный день анимации!", "СЕМЬЯ|День бабушек и дедушек!",
  "ТЕХНИКА|День рождения первых компьютеров", "СКАЗКА|День рождения Бабы-Яги", "МОРЕ|Международный день Чёрного моря",

  // НОЯБРЬ (30 дней: индексы 305..334)
  "ПРИРОДА|День рождения лисички", "ПРИРОДА|День рождения белки", "ВКУСНЯШКА|День рождения сэндвича и бутерброда!", "ПРАЗДНИК|День народного единства!",
  "СКАЗКА|День рождения Карлсона!", "ЖИВОТНЫЕ|День памяти верных питомцев", "ИСТОРИЯ|День рождения трамвая в Москве", "НАУКА|День рентгенолога",
  "ТЕХНИКА|День рождения неоновой вывески", "ИГРА|День рождения конструктора «Лего»", "ПРАЗДНИК|День рождения оригами (бумажных фигурок)!", "ПТИЦЫ|Синичкин день (кормим птичек!)",
  "ДОБРОТА|Всемирный день доброты!", "СКАЗКА|День рождения Астрид Линдгрен (Пеппи)", "ПРИРОДА|День вторичной переработки (бережем лес)", "ДРУЖБА|Международный день дружбы и мира",
  "ЖИВОТНЫЕ|День чёрного кота!", "ПРАЗДНИК|День рождения Деда Мороза!", "ТЕХНИКА|День рождения паровоза", "ПРАЗДНИК|Всемирный день ребёнка!",
  "УЛЫБКА|Всемирный день приветствий!", "СЕМЬЯ|День сыновей!", "ТВОРЧЕСТВО|Международный день акварели!", "ПРИРОДА|День моржа!",
  "ВКУСНЯШКА|День рождения овсяного печенья", "НАУКА|Всемирный день информации", "СКАЗКА|День рождения Чиполлино", "ТЕХНИКА|День рождения марсохода",
  "ЯЗЫК|День рождения буквы «Ё»!", "ЖИВОТНЫЕ|Всемирный день домашних животных!",

  // ДЕКАБРЬ (31 день: индексы 335..365)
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
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 14В-3 ИЗ 20: КАКОЙ СЕГОДНЯ ДЕНЬ (РАМКА)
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

  // Подбор цвета шапки и декоративной рамки под тематику дня
  uint16_t frameCol = C_CYAN;
  uint16_t accentCol = C_YELLOW;
  if (evType == "ПРАЗДНИК" || evType == "СОЧЕЛЬНИК" || evType == "ТРАДИЦИЯ") {
    frameCol = C_ORANGE; accentCol = C_YELLOW;
  } else if (evType == "СКАЗКА" || evType == "ЧУДО" || evType == "МУЛЬТФИЛЬМЫ" || evType == "КИНО") {
    frameCol = C_PINK; accentCol = C_YELLOW;
  } else if (evType == "ПРИРОДА" || evType == "ЖИВОТНЫЕ" || evType == "ПТИЦЫ" || evType == "МОРЕ") {
    frameCol = C_GREEN; accentCol = C_CYAN;
  } else if (evType == "КОСМОС" || evType == "НАУКА" || evType == "ТЕХНИКА" || evType == "ОТКРЫТИЕ") {
    frameCol = C_BLUE; accentCol = C_CYAN;
  } else if (evType == "ВКУСНЯШКА" || evType == "ИГРА" || evType == "УЛЫБКА" || evType == "ЮМОР") {
    frameCol = C_YELLOW; accentCol = C_ORANGE;
  }

  // Верхняя шапка с типом события
  display.fillRect(0, 0, 240, 26, frameCol);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
  int tw = u8g2_for_adafruit_gfx.getUTF8Width(evType.c_str());
  u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 18);
  u8g2_for_adafruit_gfx.print(evType);

  // Дата и день недели под шапкой
  char dateLine[40];
  sprintf(dateLine, "%d %s — %s", d, monGen[m - 1], fullDays[wday]);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  int dw = u8g2_for_adafruit_gfx.getUTF8Width(dateLine);
  u8g2_for_adafruit_gfx.setCursor((240 - dw) / 2, 42);
  u8g2_for_adafruit_gfx.print(dateLine);

  // Красивая двойная декоративная рамка для текста праздника
  int rx = 10, ry = 52, rw = 220, rh = 176;
  display.fillRoundRect(rx, ry, rw, rh, 14, C_DARK_CARD);
  display.drawRoundRect(rx, ry, rw, rh, 14, frameCol);
  display.drawRoundRect(rx + 1, ry + 1, rw - 2, rh - 2, 13, frameCol);
  display.drawRoundRect(rx + 5, ry + 5, rw - 10, rh - 10, 10, accentCol);

  // Декоративные уголки-звёздочки и верхний/нижний орнамент внутри рамки
  display.fillCircle(rx + 12, ry + 12, 3, accentCol);
  display.fillCircle(rx + rw - 13, ry + 12, 3, accentCol);
  display.fillCircle(rx + 12, ry + rh - 13, 3, accentCol);
  display.fillCircle(rx + rw - 13, ry + rh - 13, 3, accentCol);

  display.drawFastHLine(76, ry + 14, 88, frameCol);
  display.fillTriangle(120, ry + 10, 116, ry + 15, 124, ry + 15, accentCol);
  display.drawFastHLine(76, ry + rh - 15, 88, frameCol);
  display.fillTriangle(120, ry + rh - 11, 116, ry + rh - 16, 124, ry + rh - 16, accentCol);

  // Разбивка названия праздника по словам с центрированием внутри рамки
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  String words[14];
  int wCount = 0, start = 0;
  for (int i = 0; i <= (int)evTitle.length() && wCount < 14; i++) {
    if (i == (int)evTitle.length() || evTitle[i] == ' ') {
      if (i > start) words[wCount++] = evTitle.substring(start, i);
      start = i + 1;
    }
  }

  String lines[4] = {"", "", "", ""};
  int curLine = 0;
  for (int i = 0; i < wCount; i++) {
    String test = lines[curLine].isEmpty() ? words[i] : (lines[curLine] + " " + words[i]);
    if (u8g2_for_adafruit_gfx.getUTF8Width(test.c_str()) <= 194) lines[curLine] = test;
    else if (curLine < 3) { curLine++; lines[curLine] = words[i]; }
    else lines[curLine] += " " + words[i];
  }

  int lineCount = curLine + 1;
  int totalTextH = lineCount * 22;
  int startY = ry + (rh - totalTextH) / 2 + 15;
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  for (int i = 0; i < lineCount; i++) {
    int lw = u8g2_for_adafruit_gfx.getUTF8Width(lines[i].c_str());
    u8g2_for_adafruit_gfx.setCursor((240 - lw) / 2, startY + i * 22);
    u8g2_for_adafruit_gfx.print(lines[i]);
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 14Г-1 ИЗ 20: СОЛНЦЕ И ФОТОЧАС (240x240)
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

    display.fillRect(0, 0, 240, 26, C_YELLOW);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_BG);
    u8g2_for_adafruit_gfx.setCursor(54, 18);
    u8g2_for_adafruit_gfx.print("СОЛНЦЕ И ДЕНЬ");

    // Дуга солнца над линией горизонта
    int cx = 120, hy = 86, rx = 86, ry = 42;
    display.drawFastHLine(20, hy, 200, C_GRAY);
    for (int a = 0; a <= 180; a += 6) {
      float rad = a * PI / 180.0;
      display.drawPixel(cx - (int)(cos(rad) * rx), hy - (int)(sin(rad) * ry), C_ORANGE);
    }

    bool isDay = (curMin >= sr && curMin <= ss && lenToday > 0);
    if (isDay) {
      float prog = (float)(curMin - sr) / (float)max(1, ss - sr);
      float ang = prog * PI;
      int sx = cx - (int)(cos(ang) * rx);
      int sy = hy - (int)(sin(ang) * ry);
      display.fillCircle(sx, sy, 8, C_YELLOW);
      display.drawCircle(sx, sy, 11, C_ORANGE);
    } else {
      display.fillCircle(cx, hy + 10, 6, C_BLUE);
    }

    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(14, 106);  u8g2_for_adafruit_gfx.print("ВОСХОД");
    u8g2_for_adafruit_gfx.setCursor(102, 106); u8g2_for_adafruit_gfx.print("ЗЕНИТ");
    u8g2_for_adafruit_gfx.setCursor(186, 106); u8g2_for_adafruit_gfx.print("ЗАКАТ");

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    char bSr[8], bSn[8], bSs[8];
    sprintf(bSr, "%02d:%02d", sr / 60, sr % 60);
    sprintf(bSn, "%02d:%02d", sn / 60, sn % 60);
    sprintf(bSs, "%02d:%02d", ss / 60, ss % 60);

    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW); u8g2_for_adafruit_gfx.setCursor(10, 124);  u8g2_for_adafruit_gfx.print(bSr);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);  u8g2_for_adafruit_gfx.setCursor(98, 124);  u8g2_for_adafruit_gfx.print(bSn);
    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE); u8g2_for_adafruit_gfx.setCursor(182, 124); u8g2_for_adafruit_gfx.print(bSs);

    display.drawFastHLine(12, 136, 216, C_GRAY);

    char bLen[40];
    sprintf(bLen, "День: %02dч %02dм (%+d мин)", lenToday / 60, lenToday % 60, diffMin);
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    u8g2_for_adafruit_gfx.setCursor(14, 158);
    u8g2_for_adafruit_gfx.print(bLen);

    int remMin = isDay ? (ss - curMin) : ((curMin < sr) ? (sr - curMin) : (1440 - curMin + sr));
    char bRem[40];
    sprintf(bRem, "%s: %02dч %02dм", isDay ? "До заката" : "До рассвета", remMin / 60, remMin % 60);
    u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
    u8g2_for_adafruit_gfx.setCursor(14, 182);
    u8g2_for_adafruit_gfx.print(bRem);

    display.drawFastHLine(12, 198, 216, C_GRAY);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(44, 222);
    u8g2_for_adafruit_gfx.print("1 тап: сумерки и фоточас");

  } else {
    int dawn = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, true);
    int dusk = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 96.0, false);
    int ghAm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, true);
    int ghPm = calcSolarEventMin(y, m, d, cityLat, cityLon, tzMin, 84.0, false);
    int nightLen = 1440 - lenToday;

    display.fillRect(0, 0, 240, 26, C_PURPLE);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    u8g2_for_adafruit_gfx.setCursor(38, 18);
    u8g2_for_adafruit_gfx.print("СУМЕРКИ И ФОТОЧАС");

    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    char buf[36];
    u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
    sprintf(buf, "Рассвет сумерек: %02d:%02d", dawn / 60, dawn % 60);
    u8g2_for_adafruit_gfx.setCursor(14, 56); u8g2_for_adafruit_gfx.print(buf);

    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    sprintf(buf, "Утр. фоточас до: %02d:%02d", ghAm / 60, ghAm % 60);
    u8g2_for_adafruit_gfx.setCursor(14, 86); u8g2_for_adafruit_gfx.print(buf);

    u8g2_for_adafruit_gfx.setForegroundColor(C_ORANGE);
    sprintf(buf, "Веч. фоточас с:  %02d:%02d", ghPm / 60, ghPm % 60);
    u8g2_for_adafruit_gfx.setCursor(14, 116); u8g2_for_adafruit_gfx.print(buf);

    u8g2_for_adafruit_gfx.setForegroundColor(C_BLUE);
    sprintf(buf, "Полная темнота:  %02d:%02d", dusk / 60, dusk % 60);
    u8g2_for_adafruit_gfx.setCursor(14, 146); u8g2_for_adafruit_gfx.print(buf);

    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    sprintf(buf, "Длина ночи: %02dч %02dм", nightLen / 60, nightLen % 60);
    u8g2_for_adafruit_gfx.setCursor(14, 178); u8g2_for_adafruit_gfx.print(buf);

    display.drawFastHLine(12, 198, 216, C_GRAY);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(48, 222);
    u8g2_for_adafruit_gfx.print("1 тап: солнце и горизонт");
  }
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 14Г-2 ИЗ 20: СИСТЕМНЫЙ МОНИТОР (240x240)
// =========================================================================
void drawSystemMonitorPage() {
  display.fillRect(0, 0, 240, 26, C_DARK_CARD);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(38, 18);
  u8g2_for_adafruit_gfx.print("СИСТЕМНЫЙ МОНИТОР");

  char buf[40];
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);

  // 1. Сигнал Wi-Fi и цветные полоски уровня
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(14, 54);
  if (isOfflineMode || WiFi.status() != WL_CONNECTED) {
    u8g2_for_adafruit_gfx.print("Wi-Fi: Офлайн");
  } else {
    int rssi = WiFi.RSSI();
    sprintf(buf, "Wi-Fi: %d dBm", rssi);
    u8g2_for_adafruit_gfx.print(buf);
    int bars = (rssi > -55) ? 4 : ((rssi > -67) ? 3 : ((rssi > -78) ? 2 : 1));
    uint16_t bCol = (bars >= 3) ? C_GREEN : ((bars == 2) ? C_YELLOW : C_RED);
    for (int i = 0; i < 4; i++) {
      int bh = 5 + i * 4;
      if (i < bars) display.fillRect(184 + i * 11, 56 - bh, 7, bh, bCol);
      else          display.drawRect(184 + i * 11, 56 - bh, 7, bh, C_GRAY);
    }
  }

  // 2. IP-адрес
  u8g2_for_adafruit_gfx.setForegroundColor(C_CYAN);
  u8g2_for_adafruit_gfx.setCursor(14, 86);
  u8g2_for_adafruit_gfx.print("IP: ");
  u8g2_for_adafruit_gfx.print((!isOfflineMode && WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "192.168.4.1");

  // 3. Температура чипа ESP32-C3
  float chipTemp = temperatureRead();
  u8g2_for_adafruit_gfx.setForegroundColor(chipTemp > 65.0 ? C_RED : C_YELLOW);
  sprintf(buf, "Чип ESP32: %.1f C", chipTemp);
  u8g2_for_adafruit_gfx.setCursor(14, 118);
  u8g2_for_adafruit_gfx.print(buf);

  // 4. Свободная оперативная память (RAM)
  uint32_t freeKb = ESP.getFreeHeap() / 1024;
  uint32_t totalKb = ESP.getHeapSize() / 1024;
  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  sprintf(buf, "RAM: %u / %u КБ", freeKb, totalKb);
  u8g2_for_adafruit_gfx.setCursor(14, 150);
  u8g2_for_adafruit_gfx.print(buf);

  // 5. Аптайм работы
  unsigned long upSec = millis() / 1000UL;
  u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
  sprintf(buf, "Аптайм: %luч %02luм %02lus", upSec / 3600UL, (upSec % 3600UL) / 60UL, upSec % 60UL);
  u8g2_for_adafruit_gfx.setCursor(14, 182);
  u8g2_for_adafruit_gfx.print(buf);

  display.drawFastHLine(12, 198, 216, C_GRAY);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(38, 222);
  u8g2_for_adafruit_gfx.print("Уровень дружбы: " + String(affectionLevel) + "%");
}
// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 15А ИЗ 20: СКРИНСЕЙВЕРЫ (1/2, 240x240)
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

// 0. Авто-Арканоид (Breakout AI с ускоренным мячом для 240x240)
void runSaverArkanoid() {
  static uint8_t bricks[5][8];
  static float bx = 120, by = 180, vx = 4.1, vy = -4.5, padX = 96;
  static bool init = false;
  const uint16_t rowCols[5] = { C_RED, C_ORANGE, C_YELLOW, C_GREEN, C_CYAN };

  int left = 0;
  for (int r = 0; r < 5; r++)
    for (int c = 0; c < 8; c++) left += bricks[r][c];

  if (!init || left == 0) {
    memset(bricks, 1, sizeof(bricks));
    bx = 120; by = 180; vx = (random(0, 2) ? 4.1 : -4.1); vy = -4.5;
    init = true;
  }

  float targetPad = bx - 24 + sin(millis() / 350.0) * 9.0;
  padX += (targetPad - padX) * 0.34;
  padX = constrain(padX, 6, 186);

  bx += vx; by += vy;
  if (bx <= 5 || bx >= 234) vx = -vx;
  if (by <= 24) vy = -vy;

  if (by >= 215 && by <= 225 && bx >= padX - 4 && bx <= padX + 52 && vy > 0) {
    vy = -fabs(vy);
    vx = ((bx - (padX + 24)) / 24.0) * 5.2;
    if (fabs(vx) < 1.8) vx = (vx >= 0 ? 2.1 : -2.1);
  }
  if (by > 238) { bx = padX + 24; by = 200; vy = -4.5; }

  for (int r = 0; r < 5; r++) {
    for (int c = 0; c < 8; c++) {
      if (!bricks[r][c]) continue;
      int rx = 6 + c * 29, ry = 28 + r * 12;
      if (bx >= rx - 3 && bx <= rx + 29 && by >= ry - 3 && by <= ry + 11) {
        bricks[r][c] = 0;
        vy = -vy;
      } else {
        display.fillRoundRect(rx, ry, 26, 9, 2, rowCols[r]);
      }
    }
  }
  display.fillRoundRect((int)padX, 222, 48, 7, 3, C_WHITE);
  display.fillCircle((int)bx, (int)by, 4, C_YELLOW);
}

// 1. Космический бой (Space Invaders AI для цветного M130T 240x240)
void runSaverChess() {
  static uint8_t aliens[3][6];
  static float shipX = 110, fleetX = 18, fleetY = 34, fleetDir = 1.1;
  static float bulletX = -1, bulletY = -1, eBulletX = -1, eBulletY = -1;
  static int boomX = -1, boomY = -1, boomTimer = 0;
  static bool init = false;
  const uint16_t rowCols[3] = { C_PINK, C_YELLOW, C_GREEN };

  int alive = 0;
  for (int r = 0; r < 3; r++)
    for (int c = 0; c < 6; c++) alive += aliens[r][c];

  if (!init || alive == 0) {
    memset(aliens, 1, sizeof(aliens));
    fleetX = 18; fleetY = 34; fleetDir = 1.1;
    bulletY = -1; eBulletY = -1; boomTimer = 0;
    init = true;
  }

  fleetX += fleetDir;
  if (fleetX > 46 || fleetX < 8) {
    fleetDir = -fleetDir;
    fleetY += 5;
    if (fleetY > 115) fleetY = 34;
  }

  float targetX = shipX;
  int bestRow = -1, bestCol = -1;
  for (int r = 2; r >= 0; r--) {
    for (int c = 0; c < 6; c++) {
      if (aliens[r][c]) { bestRow = r; bestCol = c; break; }
    }
    if (bestRow >= 0) break;
  }
  if (bestCol >= 0) {
    targetX = fleetX + bestCol * 32 + 10 - 12;
  }
  if (eBulletY > 110 && fabs(eBulletX - (shipX + 12)) < 26) {
    targetX = (shipX > 110) ? (shipX - 42) : (shipX + 42);
  }
  shipX += (constrain(targetX, 8, 208) - shipX) * 0.18;

  if (bulletY < 0 && fabs((shipX + 12) - (targetX + 12)) < 14) {
    bulletX = shipX + 12;
    bulletY = 204;
  }
  if (bulletY >= 0) {
    bulletY -= 7.5;
    display.fillRect((int)bulletX - 1, (int)bulletY, 3, 10, C_CYAN);
    if (bulletY < 22) bulletY = -1;
  }

  if (eBulletY < 0 && alive > 0 && random(0, 28) == 0) {
    int rc = random(0, 6);
    for (int r = 2; r >= 0; r--) {
      if (aliens[r][rc]) {
        eBulletX = fleetX + rc * 32 + 10;
        eBulletY = fleetY + r * 24 + 16;
        break;
      }
    }
  }
  if (eBulletY >= 0) {
    eBulletY += 4.2;
    display.fillRect((int)eBulletX - 1, (int)eBulletY, 3, 8, C_RED);
    if (eBulletY > 236) eBulletY = -1;
  }

  bool animStep = ((millis() / 320) % 2 == 0);
  for (int r = 0; r < 3; r++) {
    for (int c = 0; c < 6; c++) {
      if (!aliens[r][c]) continue;
      int ax = (int)fleetX + c * 32;
      int ay = (int)fleetY + r * 24;

      if (bulletY >= 0 && bulletX >= ax && bulletX <= ax + 20 && bulletY >= ay && bulletY <= ay + 15) {
        aliens[r][c] = 0;
        bulletY = -1;
        boomX = ax + 10; boomY = ay + 7; boomTimer = 6;
        continue;
      }

      uint16_t col = rowCols[r];
      display.fillRoundRect(ax + 3, ay + 2, 14, 9, 3, col);
      display.fillRect(ax + 5, ay, 2, 3, col);
      display.fillRect(ax + 13, ay, 2, 3, col);
      display.fillRect(ax + 6, ay + 5, 3, 3, C_BG);
      display.fillRect(ax + 11, ay + 5, 3, 3, C_BG);
      if (animStep) {
        display.fillRect(ax + 1, ay + 10, 3, 4, col);
        display.fillRect(ax + 16, ay + 10, 3, 4, col);
      } else {
        display.fillRect(ax + 4, ay + 11, 3, 4, col);
        display.fillRect(ax + 13, ay + 11, 3, 4, col);
      }
    }
  }

  if (boomTimer > 0) {
    int rad = (7 - boomTimer) * 3;
    display.drawCircle(boomX, boomY, rad, C_ORANGE);
    display.drawLine(boomX - rad, boomY - rad, boomX + rad, boomY + rad, C_YELLOW);
    display.drawLine(boomX + rad, boomY - rad, boomX - rad, boomY + rad, C_YELLOW);
    boomTimer--;
  }

  int sx = (int)shipX, sy = 212;
  display.fillTriangle(sx + 12, sy, sx + 2, sy + 15, sx + 22, sy + 15, C_WHITE);
  display.fillRect(sx + 10, sy + 5, 4, 7, C_CYAN);
  display.fillRect(sx, sy + 10, 3, 6, C_RED);
  display.fillRect(sx + 21, sy + 10, 3, 6, C_RED);
}

// 2. Звёздный полёт сквозь космос (3D Starfield Warp для 240x240)
void runSaverSolitaire() {
  static float sx[45], sy[45], sz[45];
  static uint16_t scol[45];
  static bool init = false;
  const uint16_t palette[5] = { C_WHITE, C_CYAN, C_YELLOW, C_PINK, C_BLUE };

  if (!init) {
    for (int i = 0; i < 45; i++) {
      sx[i] = random(-120, 121);
      sy[i] = random(-120, 121);
      sz[i] = random(10, 240);
      scol[i] = palette[i % 5];
    }
    init = true;
  }

  for (int i = 0; i < 45; i++) {
    float oldZ = sz[i];
    sz[i] -= 5.5;
    if (sz[i] <= 4) {
      sx[i] = random(-120, 121);
      sy[i] = random(-120, 121);
      sz[i] = 240;
      oldZ = 240;
      scol[i] = palette[random(0, 5)];
    }

    int x1 = 120 + (int)((sx[i] / oldZ) * 140.0);
    int y1 = 124 + (int)((sy[i] / oldZ) * 140.0);
    int x2 = 120 + (int)((sx[i] / sz[i]) * 140.0);
    int y2 = 124 + (int)((sy[i] / sz[i]) * 140.0);

    if (x2 >= 0 && x2 < 240 && y2 >= 22 && y2 < 240) {
      display.drawLine(x1, y1, x2, y2, scol[i]);
      if (sz[i] < 95) display.fillCircle(x2, y2, 1, scol[i]);
    }
  }
}

// 3. Змейка с автопилотом (Smart Snake AI)
void runSaverSnake() {
  static int8_t sx[40], sy[40];
  static int len = 6, ax = 15, ay = 15;
  static bool init = false;
  static unsigned long lastStep = 0;

  if (!init) {
    len = 6;
    for (int i = 0; i < len; i++) { sx[i] = 12 - i; sy[i] = 12; }
    ax = random(2, 22); ay = random(4, 22);
    init = true;
  }
  if (millis() - lastStep > 75) {
    lastStep = millis();
    int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    int bestD = -1, bestDist = 9999;
    for (int d = 0; d < 4; d++) {
      int nx = sx[0] + dx[d], ny = sy[0] + dy[d];
      if (nx < 1 || nx > 22 || ny < 3 || ny > 22) continue;
      bool hit = false;
      for (int i = 0; i < len; i++) if (sx[i] == nx && sy[i] == ny) hit = true;
      if (hit) continue;
      int dist = abs(nx - ax) + abs(ny - ay);
      if (dist < bestDist) { bestDist = dist; bestD = d; }
    }
    if (bestD < 0) { init = false; return; }
    int nx = sx[0] + dx[bestD], ny = sy[0] + dy[bestD];
    if (nx == ax && ny == ay) {
      if (len < 38) len++;
      ax = random(2, 22); ay = random(4, 22);
    }
    for (int i = len - 1; i > 0; i--) { sx[i] = sx[i - 1]; sy[i] = sy[i - 1]; }
    sx[0] = nx; sy[0] = ny;
  }
  display.fillCircle(ax * 10 + 5, ay * 10 + 5, 4, C_RED);
  for (int i = 0; i < len; i++) {
    display.fillRoundRect(sx[i] * 10 + 1, sy[i] * 10 + 1, 8, 8, 2, i == 0 ? C_YELLOW : C_GREEN);
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 15Б ИЗ 20: СКРИНСЕЙВЕРЫ (2/2, 240x240)
// =========================================================================
// 4. Динозаврик (Автопилот Chrome Dino AI для цветного M130T 240x240)
void runSaverDino() {
  static float dinoY = 0, velY = 0;
  static float obsX[2] = { 250, 410 };
  static int obsType[2] = { 0, 1 }; // 0 = высокий кактус, 1 = двойной кактус
  static float cloudX[2] = { 60, 185 };
  static int score = 0;
  static unsigned long lastStep = 0;

  const int groundY = 186;
  const int dinoX = 32;

  if (millis() - lastStep > 25) {
    lastStep = millis();

    // Движение облаков
    for (int i = 0; i < 2; i++) {
      cloudX[i] -= 0.7;
      if (cloudX[i] < -40) cloudX[i] = 250 + random(0, 40);
    }

    // Движение кактусов и авто-прыжок ИИ перед препятствием
    float speed = 4.6;
    for (int i = 0; i < 2; i++) {
      obsX[i] -= speed;
      if (obsX[i] < -24) {
        int other = 1 - i;
        obsX[i] = max(255.0f, obsX[other] + random(145, 220));
        obsType[i] = random(0, 2);
        score++;
        if (score > 9999) score = 0;
      }

      // Расчёт момента прыжка автопилота
      float dist = obsX[i] - (dinoX + 20);
      if (dinoY == 0 && dist > 12 && dist < 56) {
        velY = -10.8;
      }
    }

    // Физика прыжка и гравитация
    if (dinoY < 0 || velY < 0) {
      dinoY += velY;
      velY += 0.85;
      if (dinoY >= 0) {
        dinoY = 0;
        velY = 0;
      }
    }
  }

  // Облака на фоне
  for (int i = 0; i < 2; i++) {
    int cx = (int)cloudX[i], cy = 54 + i * 24;
    display.fillRoundRect(cx, cy, 32, 9, 4, C_DARK_CARD);
    display.fillCircle(cx + 10, cy, 6, C_DARK_CARD);
    display.fillCircle(cx + 21, cy - 1, 7, C_DARK_CARD);
  }

  // Линия пустыни и песчинки
  display.drawFastHLine(0, groundY, 240, C_LIGHT);
  int sandShift = (millis() / 16) % 40;
  for (int x = -sandShift; x < 240; x += 40) {
    display.fillRect(x + 6, groundY + 4, 6, 2, C_GRAY);
    display.fillRect(x + 24, groundY + 8, 4, 2, C_GRAY);
  }

  // Препятствия-кактусы
  for (int i = 0; i < 2; i++) {
    int ox = (int)obsX[i];
    if (obsType[i] == 0) {
      // Высокий одиночный кактус
      display.fillRoundRect(ox + 4, groundY - 28, 7, 28, 3, C_GREEN);
      display.fillRoundRect(ox, groundY - 20, 4, 10, 2, C_GREEN);
      display.fillRoundRect(ox + 11, groundY - 23, 4, 11, 2, C_GREEN);
    } else {
      // Двойной кактус
      display.fillRoundRect(ox + 2, groundY - 22, 6, 22, 3, C_GREEN);
      display.fillRoundRect(ox + 11, groundY - 26, 6, 26, 3, C_GREEN);
      display.fillRect(ox, groundY - 15, 19, 3, C_GREEN);
    }
  }

  // Пиксельный динозаврик (T-Rex)
  int dy = groundY - 26 + (int)dinoY;
  uint16_t dCol = C_EYE_CYAN;
  display.fillRoundRect(dinoX + 9, dy, 15, 11, 2, dCol);
  display.fillRect(dinoX + 18, dy + 7, 6, 2, C_BG); // Рот
  display.fillRect(dinoX + 13, dy + 2, 2, 2, C_BG); // Глаз
  display.fillRoundRect(dinoX + 4, dy + 10, 13, 11, 2, dCol);
  display.fillTriangle(dinoX - 3, dy + 12, dinoX + 5, dy + 12, dinoX + 5, dy + 19, dCol);
  display.fillRect(dinoX + 17, dy + 13, 4, 2, dCol);

  bool step = (dinoY < 0) || ((millis() / 90) % 2 == 0);
  if (step) {
    display.fillRect(dinoX + 6, dy + 21, 3, 5, dCol);
    display.fillRect(dinoX + 12, dy + 21, 3, 3, dCol);
  } else {
    display.fillRect(dinoX + 6, dy + 21, 3, 3, dCol);
    display.fillRect(dinoX + 12, dy + 21, 3, 5, dCol);
  }

  // Счётчик очков справа сверху
  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  char scBuf[12];
  sprintf(scBuf, "HI %04d", score);
  u8g2_for_adafruit_gfx.setCursor(184, 30);
  u8g2_for_adafruit_gfx.print(scBuf);
}
// 5. Авто-Тетрис (Auto Tetris Bot для 240x240)
void runSaverTetris() {
  static uint8_t well[18][10];
  static int curX = 4, curY = 0, targetX = 4;
  static uint16_t curCol = C_CYAN;
  static unsigned long lastDrop = 0;
  const uint16_t cols[5] = { C_CYAN, C_YELLOW, C_GREEN, C_ORANGE, C_PINK };

  if (millis() - lastDrop > 75) {
    lastDrop = millis();
    if (curX < targetX) curX++;
    else if (curX > targetX) curX--;

    if (curY + 2 >= 18 || well[curY + 2][curX] || well[curY + 2][min(9, curX + 1)]) {
      uint8_t cid = 1 + (random(0, 5));
      well[curY][curX] = cid;
      well[curY][min(9, curX + 1)] = cid;
      well[curY + 1][curX] = cid;
      well[curY + 1][min(9, curX + 1)] = cid;

      for (int r = 17; r >= 0; r--) {
        bool full = true;
        for (int c = 0; c < 10; c++) if (!well[r][c]) full = false;
        if (full) {
          for (int rr = r; rr > 0; rr--) memcpy(well[rr], well[rr - 1], 10);
          memset(well[0], 0, 10);
          r++;
        }
      }
      bool topFull = false;
      for (int c = 0; c < 10; c++) if (well[3][c]) topFull = true;
      if (topFull) memset(well, 0, sizeof(well));

      curY = 0; curX = 4; curCol = cols[random(0, 5)];
      int bestCol = 0, lowestRow = -1;
      for (int c = 0; c < 9; c++) {
        int rFree = 0;
        while (rFree < 17 && !well[rFree + 1][c] && !well[rFree + 1][c + 1]) rFree++;
        if (rFree > lowestRow) { lowestRow = rFree; bestCol = c; }
      }
      targetX = bestCol;
    } else {
      curY++;
    }
  }

  int ox = 65, oy = 32;
  display.drawRect(ox - 3, oy - 2, 116, 202, C_GRAY);
  for (int r = 0; r < 18; r++) {
    for (int c = 0; c < 10; c++) {
      if (well[r][c]) display.fillRect(ox + c * 11, oy + r * 11, 10, 10, cols[(well[r][c] - 1) % 5]);
    }
  }
  display.fillRect(ox + curX * 11, oy + curY * 11, 21, 21, curCol);
}

// 6. Понг двух ИИ (Cyber Pong для 240x240)
void runSaverPong() {
  static float bx = 120, by = 120, vx = 3.2, vy = 2.1, p1 = 100, p2 = 100;
  static int s1 = 0, s2 = 0;

  if (vx < 0) p1 += (by - 18 - p1) * 0.16;
  else        p2 += (by - 18 - p2) * 0.16;
  p1 = constrain(p1, 26, 198); p2 = constrain(p2, 26, 198);

  bx += vx; by += vy;
  if (by <= 26 || by >= 234) vy = -vy;
  if (bx <= 18 && by >= p1 - 4 && by <= p1 + 40 && vx < 0) { vx = -vx; vy += random(-10, 11) * 0.12; }
  if (bx >= 222 && by >= p2 - 4 && by <= p2 + 40 && vx > 0) { vx = -vx; vy += random(-10, 11) * 0.12; }
  if (bx < 4) { s2++; bx = 120; by = 120; vx = 3.2; }
  if (bx > 236) { s1++; bx = 120; by = 120; vx = -3.2; }
  if (s1 > 9 || s2 > 9) { s1 = 0; s2 = 0; }

  for (int y = 26; y < 236; y += 12) display.fillRect(119, y, 2, 6, C_GRAY);
  display.fillRoundRect(8, (int)p1, 6, 36, 3, C_CYAN);
  display.fillRoundRect(226, (int)p2, 6, 36, 3, C_PINK);
  display.fillCircle((int)bx, (int)by, 5, C_YELLOW);
  display.setFont(&FreeSansBold9pt7b); display.setTextColor(C_LIGHT);
  display.setCursor(92, 44); display.print(s1);
  display.setCursor(138, 44); display.print(s2);
}

// 7. 3D-Куб в пространстве (Wireframe 3D Cube для 240x240)
void runSaver3DCube() {
  float a = millis() / 700.0;
  float b = millis() / 1100.0;
  float v[8][3] = {
    {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},
    {-1,-1, 1},{1,-1, 1},{1,1, 1},{-1,1, 1}
  };
  int px[8], py[8];
  for (int i = 0; i < 8; i++) {
    float x = v[i][0], y = v[i][1], z = v[i][2];
    float x1 = x * cos(a) - z * sin(a);
    float z1 = x * sin(a) + z * cos(a);
    float y2 = y * cos(b) - z1 * sin(b);
    float z2 = y * sin(b) + z1 * cos(b) + 3.4;
    px[i] = 120 + (int)((x1 * 185.0) / z2);
    py[i] = 128 + (int)((y2 * 185.0) / z2);
  }
  const int e[12][2] = {{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
  for (int i = 0; i < 12; i++) {
    display.drawLine(px[e[i][0]], py[e[i][0]], px[e[i][1]], py[e[i][1]], (i < 4) ? C_CYAN : ((i < 8) ? C_PINK : C_YELLOW));
  }
}

void drawScreensaverMode() {
  unsigned long now = millis();
  int holidayCode = getHolidayScreenCode();
  int totalSavers = (holidayCode > 0) ? 9 : 8;

  if (screensaverType >= totalSavers || screensaverType < 0) {
    screensaverType = getNextUniqueSaver(totalSavers);
  }
  // Смена умного скринсейвера раз в 2 минуты (120000 мс) без повторов
  if (now - lastScreensaverSwitch > 120000UL) {
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(totalSavers);
  }

  if (screensaverType == 0) runSaverArkanoid();
  else if (screensaverType == 1) runSaverChess();
  else if (screensaverType == 2) runSaverSolitaire();
  else if (screensaverType == 3) runSaverSnake();
  else if (screensaverType == 4) runSaverDino();
  else if (screensaverType == 5) runSaverTetris();
  else if (screensaverType == 6) runSaverPong();
  else if (screensaverType == 7) runSaver3DCube();
  else {
    // 9-й праздничный экран в государственные праздники и день рождения Кота (240x240)
    u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    const char* hTxt = "С ПРАЗДНИКОМ!";
    uint16_t hCol = C_YELLOW;
    if (holidayCode == 1)      { hTxt = "С НОВЫМ ГОДОМ!";  hCol = C_CYAN; }
    else if (holidayCode == 5) { hTxt = "С РОЖДЕСТВОМ!";   hCol = C_YELLOW; }
    else if (holidayCode == 2) { hTxt = "С 23 ФЕВРАЛЯ!";   hCol = C_GREEN; }
    else if (holidayCode == 3) { hTxt = "С 8 МАРТА!";      hCol = C_PINK; }
    else if (holidayCode == 4) { hTxt = "С ДНЁМ ПОБЕДЫ!";  hCol = C_ORANGE; }
    else if (holidayCode == 6) { hTxt = "С ДНЁМ РОССИИ!";  hCol = C_BLUE; }
    else if (holidayCode == 7) { hTxt = "С ДР, КОТ-БАТОН!"; hCol = C_EYE_GOLD; }

    int fwPhase = (now / 40) % 36;
    uint16_t fwCols[3] = { C_RED, C_YELLOW, C_CYAN };
    for (int b = 0; b < 3; b++) {
      int fx = 48 + b * 72, fy = 78 + (b % 2) * 18;
      for (int a = 0; a < 8; a++) {
        float ang = a * 0.785;
        display.drawLine(fx, fy, fx + (int)(cos(ang) * fwPhase), fy + (int)(sin(ang) * fwPhase), fwCols[b]);
      }
    }
    display.fillRoundRect(16, 136, 208, 44, 10, C_DARK_CARD);
    display.drawRoundRect(16, 136, 208, 44, 10, hCol);
    u8g2_for_adafruit_gfx.setForegroundColor(hCol);
    int tw = u8g2_for_adafruit_gfx.getUTF8Width(hTxt);
    u8g2_for_adafruit_gfx.setCursor((240 - tw) / 2, 163);
    u8g2_for_adafruit_gfx.print(hTxt);
  }

  // Верхняя строка времени и даты поверх любого скринсейвера
  struct tm tSaver;
  if (getFastLocalTime(&tSaver)) {
    char saverTimeStr[6], saverDateStr[12];
    sprintf(saverTimeStr, "%02d:%02d", tSaver.tm_hour, tSaver.tm_min);
    sprintf(saverDateStr, "%02d.%02d.%04d", tSaver.tm_mday, tSaver.tm_mon + 1, tSaver.tm_year + 1900);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_LIGHT);
    u8g2_for_adafruit_gfx.setCursor(8, 16);   u8g2_for_adafruit_gfx.print(saverTimeStr);
    u8g2_for_adafruit_gfx.setCursor(168, 16); u8g2_for_adafruit_gfx.print(saverDateStr);
  }
}

// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 16.1 ИЗ 20: ВЕБ-ПУЛЬТ В PROGMEM (1/2)
// =========================================================================
const char WEB_HEAD[] PROGMEM = R"rawliteral(<!DOCTYPE html><html lang='ru'><head>
<meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>
<title>Kot-Baton V7.1 App</title><style>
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
textarea{min-height:56px;resize:vertical}
.send-btn{width:100%;padding:12px;font-size:15px;margin-top:6px}
#reply{margin-top:8px;padding:10px;border-radius:9px;background:#0f172a;border:1px solid #334155;font-size:14px;color:#e0f2fe;min-height:42px;white-space:pre-wrap;word-wrap:break-word}
.err-box{margin-top:8px;padding:9px;border-radius:9px;background:#450a0a;border:1px solid #ef4444;color:#fecaca;font-size:13px;display:none}
.st-txt{margin-top:6px;font-size:13px;color:#38bdf8}
</style></head><body><h2>Kot-Baton V7.1</h2>
<div class='card'><div class='title'>Чат с Котом-Батоном</div>
<textarea id='msg' placeholder='Напишите вопрос...' onkeydown="if(event.key==='Enter'&&!event.shiftKey){event.preventDefault();sendChat();}"></textarea>
<button class='accent send-btn' onclick='sendChat()'>Отправить сообщение</button>
<div id='reply'>)rawliteral";

const char WEB_MID[] PROGMEM = R"rawliteral(</div><div id='aiErrBox' class='err-box'></div></div>
<div class='card'><div class='title'>Цифровой Кактус (Экран 6)</div><div class='grid3'>
<button class='accent' onclick="cmd('c_wat=1')">Полить (Вода)</button>
<button class='tama' onclick="cmd('c_lgt=1')">Фитолампа</button>
<button class='tama' onclick="cmd('c_car=1')">Витамины</button>
</div></div>
<div class='card'><div class='title'>API-ключ нейросети (ИИ)</div><div class='row'><select id='prov' onchange='loadProvKey()'>
<option value='0'>Z.ai GLM-4.5-Flash (Бесплатно)</option>
<option value='3'>GigaChat (Сбер)</option>
<option value='1'>DeepSeek</option>
<option value='2'>Alibaba Qwen</option>
</select></div><div class='row'><input id='apikey' type='text' placeholder='Вставьте API-ключ...'>
<button class='tama' style='width:auto;padding:0 14px' onclick='saveKey()'>Сохранить</button></div><div id='keyStatus' class='st-txt'></div></div>
<div class='card'><div class='title'>Глаза, бузер, яркость и тач</div><div class='grid'>
<button class='accent' onclick="cmd('mood=1')">Сменить глаза</button>
<button class='accent' onclick="cmd('sound=1')">Мелодия (15 шт)</button>
<button class='accent' onclick="cmd('bright=1')">Яркость экрана</button>
<button id='muteBtn' class='tama' onclick='toggleMute()'>Звук: ВКЛ/ВЫКЛ</button>
<button id='touchBtn' class='tama' style='grid-column:span 2' onclick='toggleTouch()'>Тач-кнопка: ВКЛ/ВЫКЛ</button>
</div></div>)rawliteral";
// =========================================================================
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 16.2 ИЗ 20: ВЕБ-ПУЛЬТ В PROGMEM (2/2)
// =========================================================================
const char WEB_TAIL[] PROGMEM = R"rawliteral(<div class='card'><div class='title'>Все 16 экранов и умные скринсейверы</div><div class='grid3'>
<button onclick="cmd('page=0')">0. Глаза</button>
<button onclick="cmd('page=1')">1. Часы</button>
<button onclick="cmd('page=2')">2. Погода (5)</button>
<button class='accent' onclick="cmd('page=3')">3. Шутка ИИ</button>
<button class='accent' onclick="cmd('page=4')">4. Пиксель-арт</button>
<button class='accent' onclick="cmd('page=5')">5. Игра К-Н-Б</button>
<button class='tama' onclick="cmd('page=6')">6. Кактус</button>
<button onclick="cmd('page=7')">7. Календарь</button>
<button onclick="cmd('page=8')">8. Кубик D6</button>
<button onclick="cmd('page=9')">9. Монетка</button>
<button onclick="cmd('page=10')">10. D12 / D20</button>
<button class='accent' onclick="cmd('page=11')">11. Валюты</button>
<button class='accent' onclick="cmd('page=12')">12. Фазы Луны</button>
<button class='accent' onclick="cmd('page=13')">13. Какой день</button>
<button class='accent' onclick="cmd('page=14')">14. Солнце</button>
<button class='tama' onclick="cmd('page=15')">15. Система</button>
<button class='tama' style='grid-column:span 2' onclick="cmd('saver=1')">Умная заставка (8 игр)</button>
</div></div>
<div class='card'><div class='title'>Свой рисунок для ИИ</div>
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
function cmd(q){fetch('/cmd?'+q+'&t='+Date.now(),{cache:'no-store'}).catch(()=>{});}
async function genCustomArt(){let p=document.getElementById('artPromptIn').value.trim();if(!p)return;document.getElementById('artPromptIn').value='';await fetch('/customart?prompt='+encodeURIComponent(p),{cache:'no-store'});}
function pickPreset(){let v=document.getElementById('cityPreset').value;if(!v)return;let p=v.split('|');document.getElementById('cityIn').value=p[0];document.getElementById('tzIn').value=p[1];}
async function saveCity(){let c=document.getElementById('cityIn').value.trim();let z=document.getElementById('tzIn').value.trim();if(!c)return;document.getElementById('cityStatus').innerText='Обновляю...';let r=await fetch('/savecity?city='+encodeURIComponent(c)+'&tz='+encodeURIComponent(z),{cache:'no-store'});document.getElementById('cityStatus').innerText=await r.text();}
async function toggleMute(){let r=await(await fetch('/cmd?mute=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('muteBtn');b.innerText=(r==='MUTED')?'Звук: ВЫКЛ':'Звук: ВКЛ';b.className=(r==='MUTED')?'mute':'tama';}
async function toggleTouch(){let r=await(await fetch('/cmd?touch=1&t='+Date.now(),{cache:'no-store'})).text();let b=document.getElementById('touchBtn');b.innerText=(r==='LOCKED')?'Тач-кнопка: ВЫКЛ (Блок)':'Тач-кнопка: ВКЛ';b.className=(r==='LOCKED')?'mute':'tama';}
function updateAiUi(d){let rep=document.getElementById('reply');let eb=document.getElementById('aiErrBox');if(d.text&&rep.innerText!==d.text)rep.innerText=d.text;if(d.error&&d.error.length>0){eb.style.display='block';eb.innerText='Ошибка ИИ: '+d.error;}else{eb.style.display='none';eb.innerText='';}}
async function sendChat(){let m=document.getElementById('msg').value.trim();if(!m)return;let rep=document.getElementById('reply');let eb=document.getElementById('aiErrBox');isWaitingChat=true;rep.innerText='Кот-Батон думает...';eb.style.display='none';document.getElementById('msg').value='';await fetch('/chat?text='+encodeURIComponent(m),{cache:'no-store'});for(let i=0;i<15;i++){await new Promise(r=>setTimeout(r,1000));let d=await(await fetch('/status?t='+Date.now(),{cache:'no-store'})).json();if(!d.busy){updateAiUi(d);break;}}isWaitingChat=false;}
async function loadProvKey(){let p=document.getElementById('prov').value;document.getElementById('keyStatus').innerText='Загружаю...';let k=await(await fetch('/getkey?prov='+p,{cache:'no-store'})).text();document.getElementById('apikey').value=k;document.getElementById('keyStatus').innerText=k?'Ключ загружен':'Ключ не задан';}
async function saveKey(){let k=document.getElementById('apikey').value.trim();let p=document.getElementById('prov').value;document.getElementById('keyStatus').innerText='Сохраняю...';let r=await fetch('/savekey?prov='+p+'&key='+encodeURIComponent(k),{cache:'no-store'});document.getElementById('keyStatus').innerText=await r.text();}
async function saveWifi(){let s=document.getElementById('wifiSsidIn').value.trim();let p=document.getElementById('wifiPassIn').value;if(!s)return;document.getElementById('wifiStatus').innerText='Сохранено! Перезагрузка...';try{await fetch('/savewifi?ssid='+encodeURIComponent(s)+'&pass='+encodeURIComponent(p),{cache:'no-store'});}catch(e){}}
function resetWifi(){if(confirm('Сбросить Wi-Fi?'))fetch('/cmd?resetwifi=1',{cache:'no-store'});}
window.onload=async()=>{document.getElementById('prov').value=')rawliteral";

// Отдача веб-пульта напрямую из Flash PROGMEM (0 байт фрагментации RAM)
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
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 16.3 ИЗ 20: ОБРАБОТЧИКИ ВЕБ-ПУЛЬТА
// =========================================================================
bool pendingJokeRequest = false;
bool pendingCatArtRequest = false;
bool touchLocked = false;
extern bool diagScreenActive;
extern void handleSingleTapAction();

void setTftBrightness(bool isHigh) {
  highBrightness = isHigh;
  ledcWrite(0, highBrightness ? 255 : 22);
}

void handleWebCmd() {
  unsigned long now = millis();
  lastUserInteraction = now;
  server.sendHeader("Connection", "close");

  if (server.hasArg("page")) {
    int p = server.arg("page").toInt();
    if (p >= 0 && p < TOTAL_PAGES) {
      // Если открыт рентген-оверлей — закрываем его как при тапе
      if (diagScreenActive) {
        diagScreenActive = false;
        playTapSound();
      }
      // Если робот спал в скринсейвере — будим на выбранный экран без автостарта игр/ИИ
      else if (autoScreensaverActive) {
        autoScreensaverActive = false;
        currentPage = p;
        clockSubPage = 0;
        weatherSubPage = 0;
        calMonthOffset = 0;
        sunSubPage = 0;
        rpsSpinning = false;
        diceD6Spin = false;
        coinSpin = false;
        dicePolySpin = false;
        playTapSound();
      }
      // Повторное нажатие на уже открытый экран = 1 тап по сенсору (действие внутри экрана)
      else if (currentPage == p) {
        handleSingleTapAction();
      }
      // Переход на новый экран = как удержание тача (открывает экран без автозапуска игр/ИИ)
      else {
        currentPage = p;
        clockSubPage = 0;
        weatherSubPage = 0;
        calMonthOffset = 0;
        sunSubPage = 0;
        rpsSpinning = false;
        diceD6Spin = false;
        coinSpin = false;
        dicePolySpin = false;
        if (currentPage == 1) {
          struct tm tCheck;
          if (getFastLocalTime(&tCheck) && tCheck.tm_hour == 13 && tCheck.tm_min == 37) playR2D2Sound();
          else playTapSound();
        } else {
          playTapSound();
        }
      }
    }
  }
  if (server.hasArg("mood")) {
    autoScreensaverActive = false;
    diagScreenActive = false;
    currentPage = 0;
    handleSingleTapAction();
  }
  if (server.hasArg("char")) {
    autoScreensaverActive = false;
    diagScreenActive = false;
    currentPage = 0;
    setRobotCharacter(server.arg("char").toInt());
    charBannerUntil = now + 2500UL;
    playHappySound();
  }
  if (server.hasArg("sound")) {
    playRandomMelody();
  }
  if (server.hasArg("bright")) {
    setTftBrightness(!highBrightness);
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
  // Команды управления цифровым Кактусом (Экран 6)
  if (server.hasArg("c_wat")) { autoScreensaverActive = false; currentPage = 6; waterCactus(); }
  if (server.hasArg("c_lgt")) { autoScreensaverActive = false; currentPage = 6; boostCactusLight(); }
  if (server.hasArg("c_car")) { autoScreensaverActive = false; currentPage = 6; fertilizeCactus(); }

  if (server.hasArg("saver")) {
    diagScreenActive = false;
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
  diagScreenActive = false;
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
  diagScreenActive = false;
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
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 16.4 ИЗ 20: СЕНСОР И ПАСХАЛКИ (240x240)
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
  display.fillRoundRect(14, 24, 212, 192, 14, C_DARK_CARD);
  display.drawRoundRect(14, 24, 212, 192, 14, C_CYAN);
  display.drawRoundRect(16, 26, 208, 188, 12, C_CYAN);

  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  u8g2_for_adafruit_gfx.setFontMode(1);
  u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
  u8g2_for_adafruit_gfx.setCursor(38, 48);
  u8g2_for_adafruit_gfx.print("РЕНТГЕН ESP32-C3");

  float chipTemp = temperatureRead();
  unsigned long upSec = millis() / 1000UL;
  int rssi = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;

  u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
  u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
  u8g2_for_adafruit_gfx.setCursor(26, 74);  u8g2_for_adafruit_gfx.print("Чип: ESP32-C3 (160 МГц)");
  u8g2_for_adafruit_gfx.setCursor(26, 94);  u8g2_for_adafruit_gfx.print("Температура CPU: " + String(chipTemp, 1) + " C");
  u8g2_for_adafruit_gfx.setCursor(26, 114); u8g2_for_adafruit_gfx.print("Свободно RAM: " + String(ESP.getFreeHeap() / 1024) + " КБ");
  u8g2_for_adafruit_gfx.setCursor(26, 134); u8g2_for_adafruit_gfx.print("Сигнал Wi-Fi: " + (rssi != 0 ? (String(rssi) + " dBm") : "Офлайн"));
  u8g2_for_adafruit_gfx.setCursor(26, 154); u8g2_for_adafruit_gfx.print("Аптайм: " + String(upSec / 60) + " мин " + String(upSec % 60) + " сек");

  u8g2_for_adafruit_gfx.setForegroundColor(C_PINK);
  u8g2_for_adafruit_gfx.setCursor(26, 176); u8g2_for_adafruit_gfx.print("Уровень дружбы: " + String(affectionLevel) + "%");

  u8g2_for_adafruit_gfx.setForegroundColor(C_GREEN);
  u8g2_for_adafruit_gfx.setCursor(52, 202); u8g2_for_adafruit_gfx.print("1 тап: закрыть окно");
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
  else if (currentPage == 2)    { weatherSubPage = (weatherSubPage + 1) % 5; playTapSound(); }
  else if (currentPage == 3)    { pendingJokeRequest = true; playTapSound(); }
  else if (currentPage == 4)    { pendingCustomArtPrompt = ""; pendingCatArtRequest = true; playTapSound(); }
  else if (currentPage == 5)    startRpsGame();
  else if (currentPage == 6)    waterCactus();
  else if (currentPage == 7)    { calMonthOffset = (calMonthOffset + 1) % 12; playTapSound(); }
  else if (currentPage == 8)    rollDiceD6();
  else if (currentPage == 9)    flipCoin();
  else if (currentPage == 10)   rollDicePoly(false);
  else if (currentPage == 11)   { rateUsdRub = 0.0; lastRatesUpdate = 0; playTapSound(); }
  else if (currentPage == 14)   { sunSubPage = (sunSubPage + 1) % 2; playTapSound(); }
  else playTapSound();
}

void handleDoubleTapAction() {
  if (currentPage == 6) boostCactusLight();
  else if (currentPage == 10) rollDicePoly(true);
  else {
    setTftBrightness(!highBrightness);
    playTapSound();
  }
}

void handleTripleTapAction() {
  if (currentPage == 6) fertilizeCactus();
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
    } else if (currentPage == 2)  weatherSubPage = 0;
    else if (currentPage == 5)    rpsSpinning = false;
    else if (currentPage == 7)    calMonthOffset = 0;
    else if (currentPage == 8)    diceD6Spin = false;
    else if (currentPage == 9)    coinSpin = false;
    else if (currentPage == 10)   dicePolySpin = false;
    else if (currentPage == 14)   sunSubPage = 0;
    playTapSound();
  }

  if (!pinState && prevStableState) {
    bool wasTap = !isLongPressHandled && (now - pressStartTime >= 45);
    if (autoScreensaverActive) {
      if (wasTap) {
        autoScreensaverActive = false;
        currentPage = 0; // Пробуждение из скринсейвера всегда на глазки
        lastUserInteraction = now;
        playTapSound();
      }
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
// ПРОШИВКА KOT-BATON V7.1 — БЛОК 16.5 ИЗ 20: SETUP() И LOOP()
// =========================================================================
void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());

  pinMode(TOUCH_PIN, INPUT);
  delay(50);

  // ШИМ-канал 0 для подсветки экрана M130T (GPIO 5)
  ledcSetup(0, 5000, 8);
  ledcAttachPin(TFT_BLK, 0);
  setTftBrightness(true);

  // ШИМ-канал 1 для пьезобузера (GPIO 2)
  ledcSetup(1, 2000, 8);
  ledcAttachPin(BUZZER_PIN, 1);
  ledcWriteTone(1, 0);

  // Инициализация шины SPI и дисплея M130T 240x240 (rotation = 0)
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(SCREEN_WIDTH, SCREEN_HEIGHT, SPI_MODE3);
  tft.setRotation(0);
  tft.setSPISpeed(40000000);
  tft.fillScreen(C_BG);

  u8g2_for_adafruit_gfx.begin(display);

  leftEye.init(34, 72, 72, 68);
  rightEye.init(134, 72, 72, 68);

  loadConfig();
  loadCactus();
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
  updateCactusNeeds();

  // Ночное приглушение яркости экрана M130T (21:30 - 06:30)
  static int lastNightState = -1;
  int currentNightState = isSilentNightTime() ? 1 : 0;
  if (currentNightState != lastNightState) {
    lastNightState = currentNightState;
    setTftBrightness(currentNightState == 0);
  }

  // Обработка фоновых запросов к нейросети
  if (pendingChatRequest) {
    String q = pendingChatText;
    pendingChatText = "";
    String prompt = "Ты милый и остроумный робот Кот-Батон. Ответь коротко (1-2 предложения, без смайлов и разметки) на сообщение: " + q;
    String ans = askAiAssistant(prompt, 10000, true, 260, false);
    if (ans.length() > 0) {
      aiThought = ans;
      currentPage = 3;
      playHappySound();
    } else if (lastAiError.length() > 0) {
      aiThought = "Ошибка ИИ: " + lastAiError;
    }
    pendingChatRequest = false;
    lastUserInteraction = millis(); // Отсчёт 45 сек начинается с момента получения ответа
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

  // Автообновление погоды, воздуха AQI/УФ и магнитных бурь Kp каждые 30 минут
  if (!isOfflineMode && WiFi.status() == WL_CONNECTED && (now - lastWeatherUpdate > 1800000UL)) {
    lastWeatherUpdate = now;
    getWeatherAndForecast();
  }

  // Почасовой мелодичный сигнал в дневное время (в новогодние дни играет «Ёлочка»)
  struct tm tNow;
  if (getFastLocalTime(&tNow)) {
    if (tNow.tm_min == 0 && tNow.tm_sec < 3 && tNow.tm_hour != lastChimeHour) {
      lastChimeHour = tNow.tm_hour;
      int hCode = getHolidayScreenCode();
      if (hCode == 1) playYolochka();
      else playHourlyMelody();
    }
  }

  now = millis();
  bool isAiBusy = (pendingChatRequest || pendingJokeRequest || pendingCatArtRequest);
  unsigned long idleElapsed = (now >= lastUserInteraction) ? (now - lastUserInteraction) : 0;

  // 1. Автовозврат в глазки при бездействии: 45 сек для экранов ИИ (3 и 4), 35 сек для остальных
  unsigned long returnTimeout = (currentPage == 3 || currentPage == 4) ? 45000UL : 35000UL;
  if (!isAiBusy && !autoScreensaverActive && idleElapsed > returnTimeout) {
    if (currentPage != 0 || clockSubPage != 0 || weatherSubPage != 0 || calMonthOffset != 0 || sunSubPage != 0 || diagScreenActive) {
      currentPage = 0;
      clockSubPage = 0;
      weatherSubPage = 0;
      calMonthOffset = 0;
      sunSubPage = 0;
      diagScreenActive = false;
    }
  }

  // 2. Запуск умного скринсейвера через 90 сек бездействия (только если ИИ не занят)
  if (!isAiBusy && !autoScreensaverActive && idleElapsed > SCREENSAVER_IDLE_MS) {
    autoScreensaverActive = true;
    lastScreensaverSwitch = now;
    screensaverType = getNextUniqueSaver(getHolidayScreenCode() > 0 ? 9 : 8);
  }

  // 3. Автосмена выражения глаз на главном экране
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
        else if (weatherSubPage == 2) drawForecastPage();
        else if (weatherSubPage == 3) drawAirQualityPage();
        else drawGeomagPage();
        break;
      case 3:  drawAiThoughtPage(); break;
      case 4:  drawAiCatPage(); break;
      case 5:  drawRpsPage(); break;
      case 6:  drawCactusPage(); break;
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
    display.fillRoundRect(16, 74, 208, 92, 12, C_DARK_CARD);
    display.drawRoundRect(16, 74, 208, 92, 12, C_PINK);
    u8g2_for_adafruit_gfx.setFont(u8g2_font_6x12_t_cyrillic);
    u8g2_for_adafruit_gfx.setFontMode(1);
    u8g2_for_adafruit_gfx.setForegroundColor(C_YELLOW);
    u8g2_for_adafruit_gfx.setCursor(58, 96);
    u8g2_for_adafruit_gfx.print("ПЕЧЕНЬКА СУДЬБЫ:");
    u8g2_for_adafruit_gfx.setForegroundColor(C_WHITE);
    int fw = u8g2_for_adafruit_gfx.getUTF8Width(activeFortune.c_str());
    if (fw <= 190) {
      u8g2_for_adafruit_gfx.setCursor((240 - fw) / 2, 130);
      u8g2_for_adafruit_gfx.print(activeFortune);
    } else {
      int mid = activeFortune.indexOf(' ', activeFortune.length() / 2 - 4);
      if (mid < 0) mid = activeFortune.length() / 2;
      String l1 = activeFortune.substring(0, mid);
      String l2 = activeFortune.substring(mid + 1);
      u8g2_for_adafruit_gfx.setCursor((240 - u8g2_for_adafruit_gfx.getUTF8Width(l1.c_str())) / 2, 122);
      u8g2_for_adafruit_gfx.print(l1);
      u8g2_for_adafruit_gfx.setCursor((240 - u8g2_for_adafruit_gfx.getUTF8Width(l2.c_str())) / 2, 142);
      u8g2_for_adafruit_gfx.print(l2);
    }
  }

  pushFrame();
  delay(16);
}
