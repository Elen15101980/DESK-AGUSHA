#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "driver/i2s.h"
#include <mbedtls/base64.h>
#include <math.h>

#include "AudioFileSourceHTTPStream.h"
#include "AudioFileSourceBuffer.h"
#include "AudioGeneratorMP3.h"
#include "AudioOutputI2S.h"

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_SDA      8
#define OLED_SCL      9
#define OLED_ADDR     0x3C
#define TOUCH_PIN     7

#define I2S_BCLK_PIN  4
#define I2S_LRC_PIN   5
#define I2S_DOUT_PIN  6   // MAX98357A DIN
#define I2S_DIN_PIN   10  // INMP441 SD

#define C_BG          SSD1306_BLACK
#define C_WHITE       SSD1306_WHITE

#define AUDIO_SAMPLE_RATE 8000
#define MAX_ADPCM_BYTES   7000
uint8_t* adpcmBuf = nullptr;
size_t recordedAdpcmBytes = 0;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
WebServer server(80);
Preferences prefs;

AudioGeneratorMP3 *mp3 = nullptr;
AudioFileSourceHTTPStream *fileStream = nullptr;
AudioFileSourceBuffer *buffStream = nullptr;
AudioOutputI2S *audioOut = nullptr;

String wifiSsid = "";
String wifiPass = "";
String aiApiKey = "";
bool inConfigMode = false;
int botState = 0; // 0=Жду, 1=Слушаю, 2=Думаю, 3=Говорю

struct FaceParams {
  float eyeW, eyeH, eyeR, pupilR;
  float topLid, botLid;
  float browAngle, browOffset;
  float mouthCurve, mouthWidth, mouthOpen;
  float asym;
};

const FaceParams emotions[6] PROGMEM = {
  { 33, 24, 10, 7, 0.00f, 0.00f,   2, -1,  0.40f, 16, 0.00f,  0.00f }, // 0: Базовый
  { 34, 25, 11, 8, 0.00f, 0.06f,   6, -2,  0.65f, 18, 0.00f,  0.04f }, // 1: Улыбка
  { 32, 23, 10, 7, 0.12f, 0.00f,  -5,  1,  0.18f, 14, 0.00f,  0.10f }, // 2: Думаю
  { 35, 25, 11, 7, 0.00f, 0.00f,  11, -3,  0.12f, 12, 0.20f,  0.22f }, // 3: Слушаю
  { 38, 26, 12, 9, 0.00f, 0.08f,   9, -3,  1.00f, 24, 0.55f,  0.00f }, // 4: Восторг
  { 32, 23, 10, 7, 0.14f, 0.00f,  17,  1, -0.52f, 16, 0.00f,  0.00f }  // 5: Ошибка
};

FaceParams curFace, startFace, targetFace;
float morphProgress = 1.0f;
unsigned long morphStartTime = 0, morphDurationMs = 500UL, nextIdleMoodTime = 0;
float kLookX = 0, kLookY = 0, kTargetLookX = 0, kTargetLookY = 0;
unsigned long kNextLookTime = 0, kNextBlinkTime = 0;
float kBlinkVal = 0.0f;
bool kIsBlinking = false, kBlinkClosing = true;
float kSingMouth = 0.0f;
const int16_t imaStepTable[89] PROGMEM = {
  7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
  50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230,
  253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
  1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327,
  3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487,
  12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};
const int8_t imaIndexTable[16] = { -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8 };
int32_t adpcmPredictor = 0;
int8_t adpcmIndex = 0;

uint8_t encodeImaNibble(int16_t sample) {
  int32_t diff = sample - adpcmPredictor;
  uint8_t nibble = 0;
  if (diff < 0) { nibble = 8; diff = -diff; }
  int32_t step = pgm_read_word(&imaStepTable[adpcmIndex]);
  int32_t diffq = step >> 3;
  if (diff >= step) { nibble |= 4; diff -= step; diffq += step; }
  step >>= 1;
  if (diff >= step) { nibble |= 2; diff -= step; diffq += step; }
  step >>= 1;
  if (diff >= step) { nibble |= 1; diffq += step; }
  if (nibble & 8) adpcmPredictor -= diffq;
  else adpcmPredictor += diffq;
  adpcmPredictor = constrain(adpcmPredictor, -32768, 32767);
  adpcmIndex = constrain(adpcmIndex + imaIndexTable[nibble], 0, 88);
  return nibble;
}

void writeAdpcmWavHeader(uint8_t* dst, uint32_t dataBytes, uint32_t totalSamples) {
  uint32_t riffSize = dataBytes + 52;
  memcpy(dst, "RIFF", 4); memcpy(dst + 4, &riffSize, 4); memcpy(dst + 8, "WAVEfmt ", 8);
  uint32_t fmtSize = 20; uint16_t fmtCode = 0x0011; uint16_t ch = 1;
  uint32_t sr = AUDIO_SAMPLE_RATE; uint32_t avgBytes = AUDIO_SAMPLE_RATE / 2;
  uint16_t blockAlign = 256; uint16_t bits = 4; uint16_t cbSize = 2; uint16_t samplesPerBlock = 505;
  memcpy(dst + 16, &fmtSize, 4); memcpy(dst + 20, &fmtCode, 2); memcpy(dst + 22, &ch, 2);
  memcpy(dst + 24, &sr, 4); memcpy(dst + 28, &avgBytes, 4); memcpy(dst + 32, &blockAlign, 2);
  memcpy(dst + 34, &bits, 2); memcpy(dst + 36, &cbSize, 2); memcpy(dst + 38, &samplesPerBlock, 2);
  memcpy(dst + 40, "fact", 4); uint32_t factSize = 4;
  memcpy(dst + 44, &factSize, 4); memcpy(dst + 48, &totalSamples, 4);
  memcpy(dst + 52, "data", 4); memcpy(dst + 56, &dataBytes, 4);
}

void stopTTSPlayback() {
  if (mp3) { if (mp3->isRunning()) mp3->stop(); delete mp3; mp3 = nullptr; }
  if (buffStream) { delete buffStream; buffStream = nullptr; }
  if (fileStream) { delete fileStream; fileStream = nullptr; }
  if (audioOut) { delete audioOut; audioOut = nullptr; }
  i2s_driver_uninstall(I2S_NUM_0);
}

void startMicRecording() {
  stopTTSPlayback();
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = AUDIO_SAMPLE_RATE, .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT, .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1, .dma_buf_count = 3, .dma_buf_len = 64,
    .use_apll = false, .tx_desc_auto_clear = false, .fixed_mclk = 0
  };
  i2s_pin_config_t pins = { .bck_io_num = I2S_BCLK_PIN, .ws_io_num = I2S_LRC_PIN, .data_out_num = -1, .data_in_num = I2S_DIN_PIN };
  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pins);
  adpcmPredictor = 0; adpcmIndex = 0; recordedAdpcmBytes = 0;
}

String urlEncode(const String &str) {
  String out = ""; char hex[] = "0123456789ABCDEF";
  for (size_t i = 0; i < str.length(); i++) {
    uint8_t c = (uint8_t)str[i];
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out += (char)c;
    else if (c == ' ') out += "%20";
    else { out += '%'; out += hex[c >> 4]; out += hex[c & 0x0F]; }
  }
  return out;
}

void speakTextTTS(String text) {
  stopTTSPlayback();
  if (text.length() > 160) text = text.substring(0, 160);

  String url = "http://";
  url += "kotbaton-ai.ru";
  url += "/tts?q=" + urlEncode(text);

  audioOut = new AudioOutputI2S();
  audioOut->SetPinout(I2S_BCLK_PIN, I2S_LRC_PIN, I2S_DOUT_PIN);
  audioOut->SetGain(1.5);
  fileStream = new AudioFileSourceHTTPStream(url.c_str());
  buffStream = new AudioFileSourceBuffer(fileStream, 512);
  mp3 = new AudioGeneratorMP3();
  if (mp3->begin(buffStream, audioOut)) botState = 3;
  else { stopTTSPlayback(); botState = 0; }
}

void setEmotion(int idx, unsigned long dur = 450UL) {
  startFace = curFace;
  memcpy_P(&targetFace, &emotions[constrain(idx, 0, 5)], sizeof(FaceParams));
  morphStartTime = millis(); morphDurationMs = dur; morphProgress = 0.0f;
}

void drawEye(int cx, int cy, float w, float h, float r, float pupilR, float topLid, float botLid, float browAng, float browOff, bool isLeft) {
  int iw = (int)w, ih = (int)max(4.0f, h * (1.0f - kBlinkVal * 0.92f));
  int ir = min((int)r, min(iw / 2, ih / 2)), x0 = cx - iw / 2, y0 = cy - ih / 2;
  display.fillRoundRect(x0, y0, iw, ih, ir, C_WHITE);
  int lidDrop = (int)(ih * topLid), botRise = (int)(ih * botLid);
  if (pupilR > 1.8f && ih > 10) {
    int maxOffX = max(2, iw / 2 - (int)pupilR - 2), maxOffY = max(1, (ih - lidDrop - botRise) / 2 - (int)pupilR - 1);
    int px = cx + constrain((int)kLookX, -maxOffX, maxOffX);
    int py = cy + (lidDrop - botRise) / 2 + constrain((int)kLookY, -maxOffY, maxOffY);
    int pr = (int)min(pupilR, (float)(min(iw, ih) / 2 - 2));
    display.fillCircle(px, py, pr, C_BG);
    display.fillCircle(px - pr / 3 - 1, py - pr / 3 - 1, max(2, pr / 3), C_WHITE);
  }
  int tilt = (int)(tanf((isLeft ? browAng : -browAng) * PI / 180.0f) * (iw / 2));
  if (lidDrop > 0 || abs(tilt) > 1) {
    int yBase = y0 + lidDrop;
    display.fillRect(x0 - 2, 12, iw + 4, max(0, yBase - 12), C_BG);
    if (tilt > 0) display.fillTriangle(x0 - 2, yBase, x0 + iw + 2, yBase, x0 + iw + 2, yBase + tilt, C_BG);
    else if (tilt < 0) display.fillTriangle(x0 - 2, yBase, x0 + iw + 2, yBase, x0 - 2, yBase - tilt, C_BG);
  }
  if (botRise > 1) display.fillCircle(cx, y0 + ih + iw / 2 - botRise, iw / 2 + 1, C_BG);
  int by = constrain(8 + (int)browOff, 3, 12), bTilt = constrain(tilt / 3, -3, 3);
  display.drawLine(x0 + 2, by - bTilt, x0 + iw - 2, by + bTilt, C_WHITE);
  display.drawLine(x0 + 2, by - bTilt + 1, x0 + iw - 2, by + bTilt + 1, C_WHITE);
}

void drawFaceFrame() {
  unsigned long now = millis();
  if (morphProgress < 1.0f) {
    float rawT = (float)(now - morphStartTime) / morphDurationMs;
    if (rawT >= 1.0f) { morphProgress = 1.0f; curFace = targetFace; }
    else {
      morphProgress = rawT; float t = rawT * rawT * (3.0f - 2.0f * rawT);
      curFace.eyeW = startFace.eyeW + (targetFace.eyeW - startFace.eyeW) * t;
      curFace.eyeH = startFace.eyeH + (targetFace.eyeH - startFace.eyeH) * t;
      curFace.eyeR = startFace.eyeR + (targetFace.eyeR - startFace.eyeR) * t;
      curFace.pupilR = startFace.pupilR + (targetFace.pupilR - startFace.pupilR) * t;
      curFace.topLid = startFace.topLid + (targetFace.topLid - startFace.topLid) * t;
      curFace.botLid = startFace.botLid + (targetFace.botLid - startFace.botLid) * t;
      curFace.browAngle = startFace.browAngle + (targetFace.browAngle - startFace.browAngle) * t;
      curFace.browOffset = startFace.browOffset + (targetFace.browOffset - startFace.browOffset) * t;
      curFace.mouthCurve = startFace.mouthCurve + (targetFace.mouthCurve - startFace.mouthCurve) * t;
      curFace.mouthWidth = startFace.mouthWidth + (targetFace.mouthWidth - startFace.mouthWidth) * t;
      curFace.mouthOpen = startFace.mouthOpen + (targetFace.mouthOpen - startFace.mouthOpen) * t;
      curFace.asym = startFace.asym + (targetFace.asym - startFace.asym) * t;
    }
  }
  if (now > kNextLookTime) { kTargetLookX = random(-8, 9); kTargetLookY = random(-5, 6); kNextLookTime = now + random(1200, 2600); }
  kLookX += (kTargetLookX - kLookX) * 0.18f; kLookY += (kTargetLookY - kLookY) * 0.18f;
  if (!kIsBlinking && now > kNextBlinkTime) { kIsBlinking = true; kBlinkClosing = true; }
  if (kIsBlinking) {
    if (kBlinkClosing) { kBlinkVal += 0.3f; if (kBlinkVal >= 1.0f) { kBlinkVal = 1.0f; kBlinkClosing = false; } }
    else { kBlinkVal -= 0.25f; if (kBlinkVal <= 0.0f) { kBlinkVal = 0.0f; kIsBlinking = false; kNextBlinkTime = now + random(1800, 3800); } }
  }
  float targetSing = (botState == 3) ? (0.25f + 0.75f * fabsf(sinf(now / 85.0f) * cosf(now / 140.0f))) : 0.0f;
  kSingMouth += (targetSing - kSingMouth) * 0.42f;
  int eyeY = 30 + (int)(sinf(now / 600.0f) * 1.5f);
  drawEye(32, eyeY, curFace.eyeW, curFace.eyeH * (1.0f + curFace.asym), curFace.eyeR, curFace.pupilR, curFace.topLid, curFace.botLid, curFace.browAngle, curFace.browOffset, true);
  drawEye(96, eyeY, curFace.eyeW, curFace.eyeH * (1.0f - curFace.asym), curFace.eyeR, curFace.pupilR, curFace.topLid, curFace.botLid, curFace.browAngle, curFace.browOffset, false);
  int mx = 64 + (int)(kLookX * 0.3f), my = 56, mw = (int)curFace.mouthWidth, curve = (int)(curFace.mouthCurve * 4.5f);
  int openH = (int)(max(curFace.mouthOpen, kSingMouth) * 9.0f);
  if (openH > 2) { int rw = max(8, (mw * 2) / 3); display.drawRoundRect(mx - rw / 2, my - openH / 2, rw, openH, openH / 2, C_WHITE); }
  else { for (int dx = -mw / 2; dx <= mw / 2; dx++) { float norm = (float)dx / max(1, mw / 2); display.fillRect(mx + dx, my + (int)((1.0f - norm * norm) * curve), 1, 2, C_WHITE); } }
  if (botState == 1) display.fillCircle(64, 6, 3, ((now / 140) % 2 == 0) ? C_WHITE : C_BG);
  else if (botState == 2) display.drawCircle(64, 6, 3, C_WHITE);
}
String sendVoiceToGemini(const uint8_t* wavData, size_t wavLen) {
  if (WiFi.status() != WL_CONNECTED) return "Нет вайфай";
  if (aiApiKey.isEmpty()) return "Нет ключа";
  const char* head = "{\"model\":\"gemini-2.5-flash\",\"max_tokens\":90,\"messages\":[{\"role\":\"user\",\"content\":[{\"type\":\"text\",\"text\":\"Ответь коротко по-русски одним предложением:\"},{\"type\":\"input_audio\",\"input_audio\":{\"data\":\"";
  const char* tail = "\",\"format\":\"wav\"}}]}]}";
  size_t b64Len = 0; mbedtls_base64_encode(NULL, 0, &b64Len, wavData, wavLen);
  char* jsonBuf = (char*)malloc(strlen(head) + b64Len + strlen(tail) + 8);
  if (!jsonBuf) return "Мало памяти";
  strcpy(jsonBuf, head);
  size_t writtenB64 = 0; mbedtls_base64_encode((unsigned char*)(jsonBuf + strlen(head)), b64Len + 4, &writtenB64, wavData, wavLen);
  strcpy(jsonBuf + strlen(head) + writtenB64, tail);

  WiFiClientSecure client; client.setInsecure(); client.setTimeout(15);
  HTTPClient http; http.setTimeout(15000);
  String reply = "Ошибка сервера";
  if (http.begin(client, "kotbaton-ai.ru", 443, "/", true)) {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", "Bearer " + aiApiKey);
    int code = http.POST((uint8_t*)jsonBuf, strlen(jsonBuf));
    free(jsonBuf); jsonBuf = nullptr;
    String payload = http.getString(); http.end();
    if (code == 200) {
      int cPos = payload.indexOf("\"content\"");
      if (cPos > 0) {
        int q1 = payload.indexOf('"', cPos + 9), q2 = payload.indexOf('"', q1 + 1);
        while (q2 > 0 && payload[q2 - 1] == '\\') q2 = payload.indexOf('"', q2 + 1);
        if (q1 > 0 && q2 > q1) { reply = payload.substring(q1 + 1, q2); reply.replace("\\n", " "); reply.replace("*", ""); reply.trim(); }
      }
    } else reply = "Код " + String(code);
  }
  if (jsonBuf) free(jsonBuf);
  return reply;
}

void startConfigPortal() {
  inConfigMode = true; WiFi.mode(WIFI_AP); WiFi.softAP("KotoBot-Setup", "12345678");
  server.on("/", HTTP_GET, []() {
    String h = "<form action='/save' method='POST' style='font-family:sans-serif;padding:20px'>SSID:<br><input name='s'><br>Pass:<br><input name='p'><br>Key:<br><input name='k'><br><button>Save</button></form>";
    server.send(200, "text/html", h);
  });
  server.on("/save", HTTP_POST, []() {
    prefs.begin("kotovoice", false); prefs.putString("ssid", server.arg("s")); prefs.putString("pass", server.arg("p")); prefs.putString("key", server.arg("k")); prefs.end();
    server.send(200, "text/plain", "OK! Rebooting..."); delay(800); ESP.restart();
  });
  server.begin();
  display.clearDisplay(); display.setTextSize(1); display.setTextColor(C_WHITE);
  display.setCursor(6, 12); display.print("WiFi: KotoBot-Setup");
  display.setCursor(6, 28); display.print("Pass: 12345678");
  display.setCursor(6, 44); display.print("IP:   192.168.4.1"); display.display();
}

void setup() {
  pinMode(TOUCH_PIN, INPUT);
  Wire.begin(OLED_SDA, OLED_SCL); Wire.setClock(200000);
  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  memcpy_P(&curFace, &emotions[0], sizeof(FaceParams)); startFace = targetFace = curFace;
  prefs.begin("kotovoice", true);
  wifiSsid = prefs.getString("ssid", ""); wifiPass = prefs.getString("pass", ""); aiApiKey = prefs.getString("key", "");
  prefs.end();
  adpcmBuf = (uint8_t*)malloc(MAX_ADPCM_BYTES + 60);
  if (wifiSsid.isEmpty() || digitalRead(TOUCH_PIN) == HIGH) { startConfigPortal(); return; }
  WiFi.mode(WIFI_STA); WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
  unsigned long st = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - st < 12000) { display.clearDisplay(); drawFaceFrame(); display.display(); delay(50); }
  if (WiFi.status() != WL_CONNECTED) { startConfigPortal(); return; }
  setEmotion(1, 500); speakTextTTS("Привет! Я готов.");
}

void loop() {
  if (inConfigMode) { server.handleClient(); delay(10); return; }
  if (botState == 3 && mp3 != nullptr) {
    if (mp3->isRunning()) { if (!mp3->loop()) { stopTTSPlayback(); botState = 0; setEmotion(0, 500); } }
    else { stopTTSPlayback(); botState = 0; setEmotion(0, 500); }
  }
  unsigned long now = millis();
  bool pressed = (digitalRead(TOUCH_PIN) == HIGH);
  if (pressed && botState != 1 && adpcmBuf != nullptr) { botState = 1; setEmotion(3, 300); startMicRecording(); }
  if (botState == 1) {
    if (pressed && recordedAdpcmBytes < MAX_ADPCM_BYTES) {
      int32_t raw32[32]; size_t bytesRead = 0;
      if (i2s_read(I2S_NUM_0, raw32, sizeof(raw32), &bytesRead, 10) == ESP_OK && bytesRead >= 8) {
        int samples = bytesRead / 4;
        for (int i = 0; i + 1 < samples && recordedAdpcmBytes < MAX_ADPCM_BYTES; i += 2) {
          int16_t s1 = constrain(raw32[i] >> 13, -32768, 32767), s2 = constrain(raw32[i + 1] >> 13, -32768, 32767);
          adpcmBuf[60 + recordedAdpcmBytes] = encodeImaNibble(s1) | (encodeImaNibble(s2) << 4);
          recordedAdpcmBytes++;
        }
      }
    } else {
      i2s_driver_uninstall(I2S_NUM_0);
      if (recordedAdpcmBytes > 1000) {
        botState = 2; setEmotion(2, 300); display.clearDisplay(); drawFaceFrame(); display.display();
        writeAdpcmWavHeader(adpcmBuf, recordedAdpcmBytes, recordedAdpcmBytes * 2);
        String answer = sendVoiceToGemini(adpcmBuf, recordedAdpcmBytes + 60);
        setEmotion(4, 400); speakTextTTS(answer);
      } else { botState = 0; setEmotion(0, 400); }
    }
  }
  if (botState == 0 && now > nextIdleMoodTime) { nextIdleMoodTime = now + random(6000, 11000); setEmotion(random(0, 5), 700); }
  display.clearDisplay(); drawFaceFrame(); display.display(); delay(15);
}
