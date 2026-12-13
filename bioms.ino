// =========================================================================
// РАЗДЕЛ 16: ЖИВЫЕ ОТКРЫТКИ 16-BIT (ПОРЦИЯ 1.1 — ПАЛИТРА И СВЕТ)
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
    if (py >= 240 || py + scale <= 0) continue;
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
    if (py < 0 || py >= 240) continue;
    int hw = (int)sqrtf((float)(r * r - dy * dy));
    uint8_t alpha = 150 - (abs(dy) * 140) / max(1, r);
    uint16_t c = blend565(alpha, bgCol, glowCol);
    spr.drawFastHLine(max(0, cx - hw), py, min(240 - max(0, cx - hw), hw * 2), c);
  }
}
// =========================================================================
// РАЗДЕЛ 16: ПОРЦИЯ 1.2 — НЕБО, ОБЛАКА И ГОРЫ
// =========================================================================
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
  int x0 = cx - 18, y0 = cy - 8;
  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 18; x++) {
      uint8_t v = pgm_read_byte(&clMap[y][x]);
      if (!v) continue;
      uint16_t col = (v == 1) ? 0x18E4 : (v == 2) ? cLight : (v == 3) ? cMain : cShad;
      spr.fillRect(x0 + x * 2, y0 + y * 2, 2, 2, col);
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
  for (int y = 0; y < 144; y++) {
    spr.drawFastHLine(0, y, 240, blend565((y * 255) / 144, botCol, topCol));
  }

  if (!isRain) {
    if (dayPhase == 0 || dayPhase == 3) {
      int count = (dayPhase == 0) ? 34 : 12;
      for (int i = 0; i < count; i++) {
        int sx = (i * 53 + 17) % 234 + 3;
        int sy = (i * 29 + 11) % 86 + 4;
        spr.drawPixel(sx, sy, ((millis() / 350 + i) % 3 == 0) ? 0xFFE0 : 0xFFFF);
      }
    }
    if (dayPhase == 0) {
      for (int dy = -11; dy <= 11; dy++) {
        int hw = (int)sqrtf((float)(121 - dy * dy));
        spr.drawFastHLine(42 - hw, 28 + dy, hw * 2, 0xFFF0);
      }
      spr.fillRect(38, 24, 3, 3, 0xDEFB);
      spr.fillRect(45, 31, 2, 2, 0xDEFB);
    } else if (dayPhase == 1 || dayPhase == 2) {
      int sy = (dayPhase == 1) ? 46 : 26;
      drawSoftGlow(42, sy, 20, 0xFFE0, topCol);
      for (int dy = -9; dy <= 9; dy++) {
        int hw = (int)sqrtf((float)(81 - dy * dy));
        spr.drawFastHLine(42 - hw, sy + dy, hw * 2, 0xFFFF);
      }
    }
  }

  if (dayPhase != 0) {
    uint16_t cLight = isRain ? 0x8410 : (dayPhase == 3) ? 0xFFE0 : 0xFFFF;
    uint16_t cMain  = isRain ? 0x5AEB : (dayPhase == 3) ? 0xFDB2 : 0xEFDF;
    uint16_t cShad  = isRain ? 0x39E7 : (dayPhase == 3) ? 0xD3A6 : 0xBDF7;
    drawPixelCloud(74, 24, cLight, cMain, cShad);
    drawPixelCloud(152, 18, cLight, cMain, cShad);
    drawPixelCloud(212, 30, cLight, cMain, cShad);
  }
}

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
    if (dy < snowLimit && xR > xL) {
      spr.drawFastHLine(xL + 1, y, max(1, ridgeX - xL), snowCol);
      if (xR > ridgeX) spr.drawFastHLine(ridgeX, y, xR - ridgeX, blend565(90, snowCol, rockDark));
    }
    spr.drawPixel(xL, y, 0x0841);
    spr.drawPixel(xR, y, 0x0841);
  }
}
// =========================================================================
// РАЗДЕЛ 16: ПОРЦИЯ 1.3 — ДЕРЕВЬЯ, КАМНИ, КРЫШИ И ЛУЖИ
// =========================================================================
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
  int x0 = cx - 16, y0 = bottomY - 40;
  for (int y = 0; y < 22; y++) {
    for (int x = 0; x < 16; x++) {
      uint8_t v = pgm_read_byte(&treeMap[y][x]);
      if (!v) continue;
      uint16_t col = (v == 1) ? 0x0841 : (v == 2) ? cLight : (v == 3) ? cMain : (v == 4) ? cShad : (v == 5) ? 0x9B26 : 0x5A23;
      spr.fillRect(x0 + x * 2, y0 + y * 2, 2, 2, col);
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
  int x0 = cx - 12, y0 = bottomY - 12;
  uint16_t cShad = blend565(100, col, 0x0841);
  for (int y = 0; y < 7; y++) {
    for (int x = 0; x < 12; x++) {
      uint8_t v = pgm_read_byte(&bushMap[y][x]);
      if (!v) continue;
      uint16_t c = (v == 1) ? 0x0841 : (snow && y <= 2) ? 0xFFFF : (v == 3 && flowerCol > 0) ? flowerCol : (v == 4) ? cShad : col;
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
      uint16_t c = (dy > h / 2) ? 0xAD55 : 0x6B4D;
      if (snow && dy >= h - 2) c = 0xFFFF;
      spr.drawFastHLine(xL, rowY, xR - xL, c);
      if (!snow && dy <= h / 2 && (xR - x) > 1) spr.drawFastHLine(x + 1, rowY, xR - x - 1, 0x39E7);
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
    {0,0,1,8,19,8,8,1,0,0},{0,0,1,8,8,19,8,1,0,0},{0,1,8,8,8,8,19,19,1,0},{1,1,1,1,1,1,1,1,1,1}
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
    {0,0,0,0,1,1,1,1,0,0,0,0},{0,0,1,1,7,7,7,7,1,1,0,0},{0,1,7,7,6,7,7,6,7,29,1,0},
    {1,7,6,7,7,7,6,7,7,6,29,1},{1,7,7,7,6,7,7,7,6,29,29,1},{1,6,7,6,7,7,6,7,29,29,29,1},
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
  spr.fillRect(x - 1, y - 3, 2, 3, 0xFFFF);
  spr.fillRect(x - 3, y - 6, 6, 3, redCap ? 0xE041 : 0xC444);
  spr.drawRect(x - 3, y - 6, 6, 3, 0x0841);
  if (redCap) spr.drawPixel(x - 1, y - 5, 0xFFFF);
}

void drawPixelRoof(int x0, int yBot, int w, int h, uint16_t col, bool snow) {
  uint16_t cShad = blend565(90, col, 0x0841);
  for (int dy = 0; dy < h; dy++) {
    int inset = (dy * (w / 3)) / h;
    int rowW = w - inset * 2;
    spr.drawFastHLine(x0 + inset, yBot - dy, rowW, (dy % 4 == 0) ? cShad : col);
    spr.drawPixel(x0 + inset, yBot - dy, 0x0841);
    spr.drawPixel(x0 + w - inset - 1, yBot - dy, 0x0841);
  }
  spr.drawFastHLine(x0, yBot, w, 0x0841);
  if (snow) {
    spr.drawFastHLine(x0 + 2, yBot - 1, w - 4, 0xFFFF);
    spr.drawFastHLine(x0 + 3, yBot - 2, w - 6, 0xDEFB);
  }
}

void drawRainPuddle(int cx, int cy, int rx, uint16_t waterCol, uint32_t ms) {
  for (int dy = -3; dy <= 3; dy++) {
    int hw = (int)(sqrtf((float)(9 - dy * dy)) * (rx / 3.0f));
    spr.drawFastHLine(cx - hw, cy + dy, hw * 2, waterCol);
  }
  int ripple = ((ms / 180) % max(4, rx - 2));
  spr.drawFastHLine(cx - ripple, cy, ripple * 2, 0xFFFF);
}
// =========================================================================
// БИОМ 0: ВОКЗАЛ — ПОРЦИЯ 2.1 (КРУПНЫЕ 16-BIT СПРАЙТЫ)
// =========================================================================
// Детализированный паровоз 38x22 (смотрит вправо, с латунью, тендер-кабиной и спицами)
const uint8_t spr_locomotive[22][38] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,2,2,3,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,4,4,1,0,0,0,0,0,0,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,5,5,1,0,0,0,0,0,0,0},
  {1,16,5,5,5,5,5,5,5,5,16,1,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,1,5,5,1,0,0,0,0,0,0,0},
  {1,5,10,10,10,1,10,10,10,5,5,1,0,0,0,0,0,0,0,1,7,7,1,0,0,0,0,1,4,4,1,0,0,0,0,0,0,0},
  {1,5,10,2,10,1,10,2,10,5,5,1,1,1,1,1,1,1,1,1,7,7,1,1,1,1,1,1,4,4,1,1,1,0,0,0,0,0},
  {1,5,10,10,10,1,10,10,10,5,5,1,4,4,4,4,7,4,4,4,4,4,4,7,4,4,4,4,4,4,4,4,7,1,0,0,0,0},
  {1,5,5,5,5,5,5,5,5,5,5,1,4,3,3,3,7,4,3,3,3,3,3,7,4,3,3,3,3,3,3,4,7,1,0,0,0,0},
  {1,5,5,7,7,7,7,7,5,5,5,1,4,4,4,4,7,4,4,4,4,4,4,7,4,4,4,4,4,4,4,4,4,4,1,0,0,0},
  {1,16,5,5,5,5,5,5,5,5,16,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,7,2,1,0,0},
  {1,16,16,16,16,16,16,16,16,16,16,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,7,2,1,0,0},
  {1,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,1,0,0,0},
  {1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,1,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,4,1},
  {0,0,1,2,2,1,0,0,1,2,2,2,2,1,0,0,1,2,2,2,2,1,0,0,1,2,2,1,0,0,1,2,2,1,0,0,1,1},
  {0,1,2,5,5,2,1,1,2,5,2,2,5,2,1,1,2,5,2,2,5,2,1,1,2,5,5,2,1,1,2,5,5,2,1,0,0,0},
  {0,1,2,5,5,2,1,1,2,2,7,7,2,2,1,1,2,2,7,7,2,2,1,1,2,5,5,2,1,1,2,5,5,2,1,0,0,0},
  {0,1,2,5,5,2,1,1,2,5,2,2,5,2,1,1,2,5,2,2,5,2,1,1,2,5,5,2,1,1,2,5,5,2,1,0,0,0},
  {0,0,1,2,2,1,0,0,1,2,2,2,2,1,0,0,1,2,2,2,2,1,0,0,1,2,2,1,0,0,1,2,2,1,0,0,0,0},
  {0,0,0,1,1,0,0,0,0,1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,0,1,1,0,0,0,0,1,1,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

// Персонаж 14x20: кадр 0 — стоит, кадр 1 — шаг, кадр 2 — машет рукой/жезлом
const uint8_t spr_person[3][20][14] PROGMEM = {
  { // 0: Стоит с чемоданом
    {0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,1,8,8,8,8,1,0,0,0,0,0},{0,0,1,1,1,1,1,1,1,1,0,0,0,0},
    {0,0,0,1,18,18,18,18,1,0,0,0,0,0},{0,0,0,1,18,18,1,18,1,0,0,0,0,0},{0,0,0,1,18,18,14,18,1,0,0,0,0,0},
    {0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,1,11,11,2,2,11,11,1,0,0,0,0},{0,1,11,11,11,7,2,11,11,11,1,0,0,0},
    {0,1,11,1,11,11,11,11,1,11,1,0,0,0},{0,1,18,1,11,11,11,11,1,18,1,1,1,0},{0,0,1,1,11,11,11,11,1,8,8,8,8,1},
    {0,0,0,1,4,4,4,4,1,8,7,7,8,1},{0,0,0,1,4,4,4,4,1,8,8,8,8,1},{0,0,0,1,4,4,4,4,1,8,8,8,8,1},
    {0,0,0,1,4,1,1,4,1,1,1,1,1,0},{0,0,0,1,4,1,1,4,1,0,0,0,0,0},{0,0,0,1,8,1,1,8,1,0,0,0,0,0},
    {0,0,0,1,1,1,1,1,1,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  { // 1: Шагает с чемоданом
    {0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,0,1,8,8,8,8,1,0,0,0,0,0},{0,0,1,1,1,1,1,1,1,1,0,0,0,0},
    {0,0,0,1,18,18,18,18,1,0,0,0,0,0},{0,0,0,1,18,18,1,18,1,0,0,0,0,0},{0,0,0,1,18,18,14,18,1,0,0,0,0,0},
    {0,0,0,0,1,1,1,1,0,0,0,0,0,0},{0,0,1,11,11,2,2,11,11,1,0,0,0,0},{0,1,11,11,11,7,2,11,11,11,1,0,0,0},
    {0,1,18,1,11,11,11,11,1,11,1,0,0,0},{0,0,1,1,11,11,11,11,1,18,1,1,1,0},{0,0,0,1,11,11,11,11,1,8,8,8,8,1},
    {0,0,0,1,4,4,4,4,1,8,7,7,8,1},{0,0,1,4,4,1,1,4,4,8,8,8,8,1},{0,1,4,4,1,0,0,1,4,1,1,1,1,0},
    {1,4,4,1,0,0,0,0,1,4,4,1,0,0},{1,8,1,0,0,0,0,0,0,1,8,1,0,0},{1,1,1,0,0,0,0,0,0,1,1,1,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  { // 2: Поднял руку (машет или держит фонарь/жезл)
    {0,0,0,0,1,1,1,1,0,0,0,1,1,0},{0,0,0,1,8,8,8,8,1,0,1,18,1,0},{0,0,1,1,1,1,1,1,1,1,1,11,1,0},
    {0,0,0,1,18,18,18,18,1,1,11,11,1,0},{0,0,0,1,18,18,1,18,1,11,11,1,0,0},{0,0,0,1,18,18,14,18,1,11,1,0,0,0},
    {0,0,0,0,1,1,1,1,1,1,0,0,0,0},{0,0,1,11,11,2,2,11,11,1,0,0,0,0},{0,1,11,11,11,7,2,11,11,1,0,0,0,0},
    {0,1,11,1,11,11,11,11,1,0,0,0,0,0},{0,1,18,1,11,11,11,11,1,0,0,0,0,0},{0,0,1,1,11,11,11,11,1,0,0,0,0,0},
    {0,0,0,1,4,4,4,4,1,0,0,0,0,0},{0,0,0,1,4,4,4,4,1,0,0,0,0,0},{0,0,0,1,4,4,4,4,1,0,0,0,0,0},
    {0,0,0,1,4,1,1,4,1,0,0,0,0,0},{0,0,0,1,4,1,1,4,1,0,0,0,0,0},{0,0,0,1,8,1,1,8,1,0,0,0,0,0},
    {0,0,0,1,1,1,1,1,1,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

// =========================================================================
// БИОМ 0: ВОКЗАЛ — ПОРЦИЯ 2.2 (ВАГОН И ЕДИНАЯ АРХИТЕКТУРА СТАНЦИИ)
// =========================================================================
void drawStationWagon(int cx, int cy, bool lightsOn, int doorOpenPx) {
  int w = 84, h = 36;
  int x0 = cx - w / 2, y0 = cy - h / 2;
  // Сцепка и буфер
  spr.fillRect(x0 + w, y0 + 25, 7, 4, 0x0841);
  // Тележки с колёсами
  spr.fillRect(x0 + 10, y0 + h - 3, 20, 6, 0x0841);
  spr.fillRect(x0 + 12, y0 + h - 2, 6, 5, 0xAD55);
  spr.fillRect(x0 + 22, y0 + h - 2, 6, 5, 0xAD55);
  spr.fillRect(x0 + w - 30, y0 + h - 3, 20, 6, 0x0841);
  spr.fillRect(x0 + w - 28, y0 + h - 2, 6, 5, 0xAD55);
  spr.fillRect(x0 + w - 18, y0 + h - 2, 6, 5, 0xAD55);

  // Крыша и корпус вагона с гофрами
  spr.fillRect(x0 + 2, y0 - 2, w - 4, 3, 0x7BCF);
  spr.fillRect(x0, y0, w, h, 0x1544);
  spr.drawRect(x0, y0, w, h, 0x0841);
  spr.fillRect(x0 + 1, y0 + 21, w - 2, 3, 0xFFE0);
  spr.drawFastHLine(x0 + 1, y0 + 27, w - 2, 0x0320);
  spr.drawFastHLine(x0 + 1, y0 + 31, w - 2, 0x0320);

  // Окна с рамами и занавесками
  uint16_t winCol = lightsOn ? 0xFFE0 : 0x2965;
  int wx[4] = {x0 + 7, x0 + 22, x0 + 54, x0 + 69};
  for (int i = 0; i < 4; i++) {
    spr.fillRect(wx[i], y0 + 6, 10, 12, 0x0841);
    spr.fillRect(wx[i] + 1, y0 + 7, 8, 10, winCol);
    spr.drawFastHLine(wx[i] + 1, y0 + 11, 8, 0x0841);
    if (lightsOn) spr.fillRect(wx[i] + 1, y0 + 7, 2, 6, 0xFB38);
  }

  // Раздвижные двери с тамбуром
  int dx = x0 + 36, dw = 14;
  spr.fillRect(dx, y0 + 6, dw, 28, 0x0841);
  if (doorOpenPx > 0) spr.fillRect(dx + 1, y0 + 7, dw - 2, 26, 0xFFE0);
  int leafW = max(1, (dw / 2) - doorOpenPx);
  spr.fillRect(dx + 1, y0 + 7, leafW, 26, 0x2EE6);
  spr.fillRect(dx + dw - 1 - leafW, y0 + 7, leafW, 26, 0x2EE6);
  if (leafW > 2) {
    spr.fillRect(dx + 2, y0 + 9, leafW - 2, 9, winCol);
    spr.fillRect(dx + dw - leafW, y0 + 9, leafW - 2, 9, winCol);
  }
}

void drawBiome0_Station(uint8_t hour, uint8_t minute, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool lampsOn = (isNight || dayPhase == 3 || isRain);
  drawPostcardSky(dayPhase, isRain, season);

  // Деревья по краям единого ландшафта
  uint16_t tL = (season == 0) ? 0xFFFF : (season == 1) ? 0x6F2A : (season == 2) ? 0x6F2A : 0xFFE0;
  uint16_t tM = (season == 0) ? 0xDEFB : (season == 1) ? 0x2EE6 : (season == 2) ? 0x2EE6 : 0xFD20;
  uint16_t tS = (season == 0) ? 0x7BCF : (season == 1) ? 0x1544 : (season == 2) ? 0x1544 : 0xB300;
  drawPixelTree(14, 146, tL, tM, tS);
  drawPixelTree(226, 146, tL, tM, tS);

  // Кирпичное здание вокзала крупным планом
  uint16_t wallMain = isNight ? 0x6183 : 0xB307;
  uint16_t wallBrick = isNight ? 0x4102 : 0x8800;
  fillDitherRect(28, 66, 184, 80, wallMain, wallBrick, 2);
  spr.drawRect(28, 66, 184, 80, 0x0841);
  // Карниз и пилястры
  spr.fillRect(26, 64, 188, 4, 0xDEFB); spr.drawRect(26, 64, 188, 4, 0x0841);
  spr.fillRect(94, 68, 4, 78, 0xDEFB);
  spr.fillRect(142, 68, 4, 78, 0xDEFB);

  uint16_t roofCol = (season == 0) ? 0xFFFF : 0x5183;
  drawPixelRoof(22, 64, 196, 22, roofCol, season == 0);
  // Башенка с часами
  spr.fillRect(98, 26, 44, 24, 0x7A21); spr.drawRect(98, 26, 44, 24, 0x0841);
  drawPixelRoof(94, 26, 52, 14, roofCol, season == 0);
  spr.fillRect(106, 44, 28, 26, 0x0841); spr.fillRect(108, 46, 24, 22, 0xFFFF);
  float angM = (minute / 60.0f) * 6.28318f - 1.5708f;
  float angH = (((hour % 12) + minute / 60.0f) / 12.0f) * 6.28318f - 1.5708f;
  spr.drawLine(120, 57, 120 + cosf(angH) * 6, 57 + sinf(angH) * 6, 0x0841);
  spr.drawLine(120, 57, 120 + cosf(angM) * 9, 57 + sinf(angM) * 9, 0xE041);

  // Арочные окна с наличниками и центральный портал
  uint16_t winCol = lampsOn ? 0xFFE0 : 0x3A6E;
  int winX[4] = {42, 68, 156, 182};
  for (int i = 0; i < 4; i++) {
    bool lit = lampsOn && (!isNight || i == 1 || i == 2);
    spr.fillRect(winX[i] - 2, 82, 18, 26, 0xDEFB);
    spr.fillRect(winX[i], 84, 14, 22, 0x0841);
    spr.fillRect(winX[i] + 2, 86, 10, 18, lit ? winCol : 0x2104);
    spr.drawFastHLine(winX[i] + 2, 94, 10, 0x0841);
    spr.drawFastVLine(winX[i] + 7, 86, 18, 0x0841);
  }
  // Входные двери и козырёк перрона
  spr.fillRect(104, 92, 32, 54, 0x18E3); spr.drawRect(104, 92, 32, 54, 0x0841);
  spr.fillRect(108, 96, 10, 24, lampsOn ? 0xFFE0 : 0x5E7F);
  spr.fillRect(122, 96, 10, 24, lampsOn ? 0xFFE0 : 0x5E7F);
  spr.fillRect(20, 116, 200, 6, 0x5A23); spr.drawRect(20, 116, 200, 6, 0x0841);
  if (season == 0) spr.fillRect(20, 114, 200, 2, 0xFFFF);
  // Перрон с брусчаткой и жёлтой полосой безопасности
  uint16_t platC1 = isRain ? 0x6B4D : 0x9CF3;
  uint16_t platC2 = isRain ? 0x528A : 0x7BCF;
  fillDitherRect(0, 146, 240, 34, platC1, platC2, 2);
  spr.drawFastHLine(0, 146, 240, 0x0841);
  spr.fillRect(0, 177, 240, 3, 0xFFE0);
  if (isRain) {
    drawRainPuddle(54, 162, 16, 0x3A6E, ms);
    drawRainPuddle(176, 164, 18, 0x3A6E, ms + 400);
  }

  // Скамейка и чемодан на перроне
  spr.fillRect(34, 140, 26, 5, 0x7A21); spr.drawRect(34, 140, 26, 5, 0x0841);
  spr.drawFastVLine(37, 145, 5, 0x0841); spr.drawFastVLine(57, 145, 5, 0x0841);
  spr.fillRect(65, 139, 8, 10, 0x9B26); spr.drawRect(65, 139, 8, 10, 0x0841);

  // Рельсовый путь с гравийной насыпью, шпалами и зелёной обочиной
  fillDitherRect(0, 180, 240, 36, (season == 0) ? 0xDEFB : 0x4A49, (season == 0) ? 0xFFFF : 0x39E7, 2);
  for (int x = 4; x < 240; x += 14) spr.fillRect(x, 191, 8, 18, 0x41A1);
  spr.fillRect(0, 193, 240, 3, 0xDEFB);
  spr.fillRect(0, 205, 240, 3, 0xDEFB);

  uint16_t groundC1 = (season == 0) ? 0xFFFF : (season == 3) ? 0xC3A2 : 0x2545;
  uint16_t groundC2 = (season == 0) ? 0xDEFB : (season == 3) ? 0x9B26 : 0x1544;
  fillDitherRect(0, 216, 240, 24, groundC1, groundC2, 2);
  drawPixelBush(24, 226, tM, season == 0, 0xFFE0);
  drawPixelBush(212, 228, tM, season == 0, 0xFB38);
  drawPixelGrassTuft(76, 228, season);
  drawPixelGrassTuft(154, 230, season);

  // Фонари с мягким свечением и станционные часы
  int lampX[3] = {20, 158, 220};
  for (int i = 0; i < 3; i++) {
    int lx = lampX[i];
    if (lampsOn) drawSoftGlow(lx, 104, 18, 0xFFE0, platC1);
    spr.fillRect(lx - 1, 110, 3, 44, 0x0841);
    spr.fillRect(lx - 4, 100, 8, 10, lampsOn ? 0xFFE0 : 0x8410);
    spr.drawRect(lx - 4, 100, 8, 10, 0x0841);
  }
  spr.fillRect(82, 122, 3, 32, 0x0841);
  spr.fillRect(75, 112, 16, 16, 0x0841); spr.fillRect(77, 114, 12, 12, 0xFFFF);
  spr.drawLine(83, 120, 83 + cosf(angH) * 4, 120 + sinf(angH) * 4, 0x0841);
  spr.drawLine(83, 120, 83 + cosf(angM) * 6, 120 + sinf(angM) * 6, 0xE041);

  // Сюжетная анимация по времени суток на едином перроне
  uint32_t t = ms % 16500;
  int frameWalk = (ms / 200) % 2;
  int locoX = -120;
  bool wagonLights = false;
  int doorOpen = 0;

  if (isNight) {
    // Ночь: дежурный с фонарём обходит перрон + пролетает ночной скорый
    int guardX = 120 + (int)(sinf(ms / 2200.0f) * 64.0f);
    bool guardLeft = cosf(ms / 2200.0f) < 0;
    int lx = guardLeft ? (guardX - 15) : (guardX + 15);
    drawSoftGlow(lx, 158, 14, 0xFFE0, platC1);
    drawSprite16(&spr_person[frameWalk][0][0], 14, 20, guardX, 152, 2, guardLeft, 11, 0xFD20);
    spr.fillRect(lx - 2, 156, 5, 5, 0xFFE0);

    uint32_t tn = ms % 9200;
    if (tn < 8200) locoX = -55 + (int)((tn * 400) / 8200);
  } else {
    if (t >= 3000 && t < 6000) {
      float k = (t - 3000) / 3000.0f;
      k = 1.0f - (1.0f - k) * (1.0f - k);
      locoX = -55 + (int)(k * 214);
    } else if (t >= 6000 && t < 11000) {
      locoX = 159; wagonLights = true;
      if (t < 6600) doorOpen = ((t - 6000) * 5) / 600;
      else if (t > 10400) doorOpen = ((11000 - t) * 5) / 600;
      else doorOpen = 5;
    } else if (t >= 11000 && t < 14500) {
      float k = (t - 11000) / 3500.0f;
      locoX = 159 + (int)(k * k * 240); wagonLights = true;
    }

    // Дежурный по станции встречает поезд и машет жезлом при отправлении
    int guardPose = (t >= 10500 && t < 13500) ? 2 : 0;
    drawSprite16(&spr_person[guardPose][0][0], 14, 20, 184, 150, 2, true, 11, 0xE041);
    if (guardPose == 2) spr.fillCircle(198, 128, 3, 0x2EE6);

    // Пассажиры выходят из здания вокзала и садятся в вагон
    int passCount = (dayPhase == 2) ? 3 : 2;
    uint16_t coats[3] = {0x1B5B, 0x2EE6, 0x7A5D};
    if (t < 9800) {
      for (int p = 0; p < passCount; p++) {
        int px = 114 + p * 8, py = 138, pf = 0;
        uint32_t enterT = 6800 + p * 750;
        if (t < 2800) {
          float k = t / 2800.0f;
          px = (114 + p * 8) - (int)(k * (30 - p * 6));
          py = 138 + (int)(k * 16);
          pf = (frameWalk + p) % 2;
        } else if (t < enterT) {
          px = 84 + p * 14; py = 154;
          pf = (t > 6200 && p == 0) ? 2 : 0;
        } else if (t < enterT + 850) {
          px = 86; py = 154 + ((t - enterT) * 10) / 850;
          pf = frameWalk;
        } else {
          px = -50;
        }
        if (px > 0) drawSprite16(&spr_person[pf][0][0], 14, 20, px, py, 2, (p == 2), 11, coats[p]);
      }
    }
  }

  // Поезд и клубы пара из трубы паровоза
  if (locoX > -110 && locoX < 360) {
    drawStationWagon(locoX - 80, 184, wagonLights, doorOpen);
    drawSprite16(&spr_locomotive[0][0], 38, 22, locoX, 180, 2, false);
    // Клубы пара над трубой
    for (int s = 0; s < 4; s++) {
      uint32_t age = (ms / 18 + s * 14) % 56;
      int sx = locoX + 20 - age / 2;
      int sy = 154 - age / 2;
      int sr = 3 + age / 14;
      spr.fillCircle(sx, sy, sr, (s % 2 == 0) ? 0xFFFF : 0xDEFB);
    }
    if (lampsOn) {
      for (int dx = 0; dx < 32; dx++) spr.drawFastVLine(locoX + 36 + dx, 180 - dx / 4, 4 + dx / 2, 0xFFE0);
    }
  }
}
// =========================================================================
// БИОМ 1: МЕГАПОЛИС — ПОРЦИЯ 3.1 (КРУПНЫЙ ТРАНСПОРТ 16-BIT)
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

// =========================================================================
// БИОМ 1: МЕГАПОЛИС — ПОРЦИЯ 3.2 (ВОДНЫЙ И ВОЗДУШНЫЙ ТРАНСПОРТ)
// =========================================================================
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
// БИОМ 1: МЕГАПОЛИС — ПОРЦИЯ 3.3 (ЕДИНАЯ СЦЕНА ГОРОДА И НАБЕРЕЖНОЙ)
// =========================================================================
void drawBiome1_City(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool isEve   = (dayPhase == 3);
  bool isMorn  = (dayPhase == 1);
  bool headlightsOn = (isNight || isEve || isRain);
  drawPostcardSky(dayPhase, isRain, season);

  // Небоскрёбы со светотенью (светлая левая грань, тёмная правая) и шпилями
  static const uint8_t bx[7] = {2, 36, 72, 106, 142, 176, 208};
  static const uint8_t bw[7] = {32, 34, 32, 34, 32, 30, 30};
  static const uint8_t bh[7] = {74, 96, 82, 108, 88, 76, 68};
  uint16_t bldMain = isNight ? 0x18E4 : isEve ? 0x31A7 : 0x4A8B;
  uint16_t bldShad = isNight ? 0x1082 : isEve ? 0x2146 : 0x31A7;
  uint16_t winOff  = isNight ? 0x1082 : 0x6D5B;

  for (int b = 0; b < 7; b++) {
    int yTop = 144 - bh[b];
    int splitW = (bw[b] * 2) / 3;
    spr.fillRect(bx[b], yTop, splitW, bh[b], bldMain);
    spr.fillRect(bx[b] + splitW, yTop, bw[b] - splitW, bh[b], bldShad);
    spr.drawRect(bx[b], yTop, bw[b], bh[b], 0x0841);
    if (season == 0) spr.fillRect(bx[b], yTop - 2, bw[b], 2, 0xFFFF);
    if (b == 1 || b == 3 || b == 4) {
      int sx = bx[b] + bw[b] / 2;
      spr.drawFastVLine(sx, yTop - 14, 14, 0x0841);
      if ((isNight || isEve) && ((ms / 400 + b) % 2 == 0)) spr.fillRect(sx - 1, yTop - 16, 3, 3, 0xF800);
    }
    for (int wy = yTop + 6; wy < 138; wy += 8) {
      for (int wx = bx[b] + 4; wx < bx[b] + bw[b] - 6; wx += 7) {
        uint8_t h = (uint8_t)((b * 31 + wy * 17 + wx * 13) & 0xFF);
        bool lit = false;
        if (dayPhase == 2) lit = false;
        else if (isMorn)   lit = (h < 36) && ((h % 8) > ((ms / 2500) % 8));
        else if (isEve)    lit = (h < 175) && ((h % 16) <= ((ms / 900) % 16));
        else               lit = (h < 22);
        spr.fillRect(wx, wy, 4, 5, lit ? 0xFFE0 : winOff);
      }
    }
  }
  if (isNight || isEve) {
    spr.fillRect(42, 124, 24, 6, 0x07FF);
    spr.fillRect(148, 118, 22, 6, 0xF81F);
  }

  // Проспект с фактурным асфальтом, набережной и пешеходами
  uint16_t roadC1 = isRain ? 0x2965 : 0x4A49;
  uint16_t roadC2 = isRain ? 0x18E3 : 0x39E7;
  fillDitherRect(0, 144, 240, 36, roadC1, roadC2, 2);
  for (int x = 6; x < 240; x += 22) spr.fillRect(x, 161, 12, 2, 0xDEFB);

  // Тротуар набережной с кованым парапетом
  spr.fillRect(0, 180, 240, 10, (season == 0) ? 0xFFFF : 0x9CF3);
  spr.drawFastHLine(0, 180, 240, 0x0841);
  spr.drawFastHLine(0, 187, 240, 0x0841);
  for (int rx = 4; rx < 240; rx += 8) spr.drawFastVLine(rx, 187, 3, 0x0841);

  uint16_t bushCol = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2545 : 0xD443;
  for (int tx = 24; tx < 235; tx += 64) {
    drawPixelBush(tx, 144, bushCol, season == 0, 0xFB38);
    int lx = tx + 24;
    if (headlightsOn) drawSoftGlow(lx, 126, 16, 0xFFE0, roadC1);
    spr.drawFastVLine(lx, 128, 16, 0x0841);
    spr.fillRect(lx - 2, 125, 5, 4, headlightsOn ? 0xFFE0 : 0xAD55);
  }

  // Река с бликами неба и отражениями огней
  uint16_t riverCol = isNight ? 0x0969 : isEve ? 0x2352 : 0x1B94;
  spr.fillRect(0, 190, 240, 50, riverCol);
  for (int y = 198; y < 236; y += 9) {
    int shift = (int)(sinf(ms / 400.0f + y) * 4);
    spr.drawFastHLine(16 + (y % 24) + shift, y, 36, isNight ? 0x1A6E : 0x5E7F);
    if (isNight || isEve) spr.drawFastHLine(44 + shift, y + 3, 14, 0xFFE0);
  }

  // Пешеходы гуляют по набережной (днём/вечером двое, ночью один прохожий)
  int walkF = (ms / 220) % 2;
  int p1x = 120 + (int)(sinf(ms / 2600.0f) * 76.0f);
  drawSprite16(&spr_person[walkF][0][0], 14, 20, p1x, 174, 2, cosf(ms / 2600.0f) < 0, 11, 0x1B5B);
  if (!isNight) {
    int p2x = 110 - (int)(sinf(ms / 3100.0f) * 68.0f);
    drawSprite16(&spr_person[1 - walkF][0][0], 14, 20, p2x, 174, 2, cosf(ms / 3100.0f) > 0, 11, 0xE041);
  }

  // Нижняя полоса дороги (движение вправо)
  uint32_t period1 = isNight ? 6200 : 4500;
  uint32_t cyc1 = ms / period1;
  uint32_t t1 = ms % period1;
  if (t1 < 4400) {
    int cx1 = -45 + (int)((t1 * 330) / 4400);
    uint16_t body1 = (cyc1 % 2 == 0) ? 0xE041 : 0xFFE0;
    drawSprite16(&spr_car[0][0], 24, 12, cx1, 168, 2, false, 5, body1);
    if (headlightsOn) {
      for (int dx = 0; dx < 20; dx++) spr.drawFastVLine(cx1 + 24 + dx, 168 - dx / 4, 3 + dx / 2, 0xFFE0);
    }
  }

  // Верхняя полоса дороги (движение влево)
  uint32_t period2 = isNight ? 7400 : 5800;
  uint32_t cyc2 = (ms + 2300) / period2;
  uint32_t t2 = (ms + 2300) % period2;
  if (t2 < 5400) {
    int bx2 = 290 - (int)((t2 * 350) / 5400);
    if (isNight) {
      drawSprite16(&spr_car[0][0], 24, 12, bx2, 151, 2, true, 5, 0x5E7F);
    } else if (cyc2 % 2 == 0) {
      drawSprite16(&spr_bus[0][0], 30, 13, bx2, 150, 2, true);
    } else {
      drawSprite16(&spr_truck[0][0], 28, 13, bx2, 150, 2, true);
    }
    if (headlightsOn) {
      for (int dx = 0; dx < 20; dx++) spr.drawFastVLine(bx2 - 30 - dx, 150 - dx / 4, 3 + dx / 2, 0xFFE0);
    }
  }

  // Суда на реке
  if (!isNight) {
    uint32_t tb = ms % 11000;
    if (tb < 10000) drawSprite16(&spr_boat[0][0], 28, 12, 280 - (int)((tb * 330) / 10000), 202, 2, true);
    uint32_t ts = (ms + 4000) % 9000;
    if (ts < 8000) {
      int smallX = -30 + (int)((ts * 300) / 8000);
      drawSprite16(&spr_small_boat[0][0], 18, 8, smallX, 226, 2, false);
      spr.drawFastHLine(smallX - 28, 232, 18, 0xFFFF);
    }
  } else {
    uint32_t tn = ms % 10500;
    if (tn < 9500) {
      int smallX = -30 + (int)((tn * 300) / 9500);
      drawSprite16(&spr_small_boat[0][0], 18, 8, smallX, 214, 2, false, 10, 0xFFE0);
      spr.fillRect(smallX + 16, 213, 3, 3, 0x2EE6);
      spr.fillRect(smallX - 17, 212, 3, 3, 0xE041);
    }
  }

  // Авиация в небе
  uint32_t ta = ms % 9200;
  if (ta < 8000) {
    int airX = -35 + (int)((ta * 310) / 8000);
    int airY = 26 + (int)(sinf(ms / 500.0f) * 3);
    if (isNight || isEve) {
      for (int dy = 0; dy < 44; dy += 2) {
        int halfW = 2 + dy / 3;
        spr.drawFastHLine(airX + 8 - halfW, airY + 10 + dy, halfW * 2, (dy % 4 == 0) ? 0xFFE0 : 0xFFF0);
      }
      drawSprite16(&spr_heli[0][0], 24, 12, airX, airY, 2, false);
    } else {
      drawSprite16(&spr_plane[0][0], 24, 11, airX, airY, 2, false);
    }
  }
}

// =========================================================================
// БИОМ 2: КОМНАТА КОТА — ПОРЦИЯ 4.1 (КРУПНЫЙ КОТ 16-BIT)
// =========================================================================
const uint8_t spr_cat_sit[2][22][18] PROGMEM = {
  { // 0: Сидит и смотрит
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
  { // 1: Умывается лапкой и жмурится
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
// =========================================================================
// БИОМ 2: КОМНАТА КОТА — ПОРЦИЯ 4.2 (СИНИЧКА, МЫШКА И ИНТЕРЬЕР)
// =========================================================================
const uint8_t spr_bird[8][11] PROGMEM = {
  {0,0,0,0,0,1,1,1,1,0,0},{0,0,0,0,1,11,11,1,11,1,6},{0,0,1,1,1,11,11,2,11,1,1},
  {0,1,3,11,11,11,7,7,7,1,0},{1,3,11,11,11,7,7,7,7,1,0},{0,1,1,1,11,7,7,7,1,0,0},
  {0,0,0,0,1,0,1,1,0,0,0},{0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_toy_mouse[7][12] PROGMEM = {
  {0,0,0,0,0,0,0,1,1,1,0,0},{0,0,0,0,1,1,1,14,14,1,0,0},{0,0,1,1,3,3,3,3,3,3,1,0},
  {1,1,3,3,3,3,3,3,1,3,3,1},{0,1,3,3,3,3,3,3,3,3,14,1},{0,0,1,1,1,1,1,1,1,1,1,0},
  {0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawPixelFireplaceFire(int cx, int cy, uint32_t ms) {
  static const uint8_t fireFrames[3][11][8] PROGMEM = {
    {{0,0,0,6,0,0,0,0},{0,0,6,7,6,0,0,0},{0,0,6,7,6,0,6,0},{0,5,6,7,7,6,5,0},{0,5,6,7,2,7,6,0},{5,6,7,2,2,7,6,5},{5,6,7,2,2,2,7,5},{5,6,7,7,2,7,6,5},{5,5,6,7,7,6,5,5},{0,5,6,6,6,6,5,0},{0,0,5,5,5,5,0,0}},
    {{0,0,0,0,6,0,0,0},{0,6,0,6,7,6,0,0},{0,6,6,7,7,6,0,0},{0,5,6,7,2,7,6,0},{5,6,7,7,2,7,6,5},{5,6,7,2,2,7,6,5},{5,6,7,2,2,2,7,5},{5,6,7,7,2,7,6,5},{5,5,6,7,7,6,5,5},{0,5,6,6,6,6,5,0},{0,0,5,5,5,5,0,0}},
    {{0,0,6,0,0,6,0,0},{0,0,6,7,6,0,0,0},{0,5,6,7,7,6,5,0},{0,5,6,7,2,7,6,0},{5,6,7,2,2,7,6,5},{5,6,7,2,2,7,6,5},{5,6,7,7,2,2,7,5},{5,6,7,7,2,7,6,5},{5,5,6,7,7,6,5,5},{0,5,6,6,6,6,5,0},{0,0,5,5,5,5,0,0}}
  };
  drawSprite16(&fireFrames[(ms / 130) % 3][0][0], 8, 11, cx, cy, 3, false);
}

void drawBiome2_CatRoom(uint8_t hour, uint8_t minute, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool isEve   = (dayPhase == 3);

  // Стена с кирпичной кладкой и деревянный паркет
  uint16_t wallBg = isNight ? 0x18E4 : isEve ? 0x39E7 : 0x52CB;
  uint16_t brickC = isNight ? 0x2146 : isEve ? 0x4A69 : 0x6B4D;
  spr.fillRect(0, 0, 240, 174, wallBg);
  for (int y = 6; y < 172; y += 10) {
    spr.drawFastHLine(0, y, 240, 0x0841);
    int off = ((y / 10) % 2) * 10;
    for (int x = off; x < 240; x += 20) spr.drawFastVLine(x, y, 10, brickC);
  }
  uint16_t plankCol = isNight ? 0x5A23 : isEve ? 0x7A44 : 0x9B26;
  fillDitherRect(0, 174, 240, 66, plankCol, blend565(70, plankCol, 0x0841), 2);
  for (int y = 174; y < 240; y += 11) {
    spr.drawFastHLine(0, y, 240, 0x0841);
    int off = ((y / 11) % 2) * 20;
    for (int x = off; x < 240; x += 40) spr.drawFastVLine(x, y, 11, 0x41A1);
  }

  // Узорчатый ковёр с бахромой, клубок пряжи и заводная мышка
  spr.fillRect(58, 192, 126, 36, isNight ? 0x60C3 : 0xB183); spr.drawRect(58, 192, 126, 36, 0x0841);
  spr.drawRect(62, 196, 118, 28, 0xFFE0);
  for (int rx = 76; rx <= 160; rx += 22) {
    spr.drawRect(rx, 205, 10, 10, 0x5E7F);
    spr.fillRect(rx + 3, 208, 4, 4, 0xFFE0);
  }
  for (int y = 194; y <= 226; y += 4) { spr.drawFastHLine(54, y, 4, 0xDEFB); spr.drawFastHLine(184, y, 4, 0xDEFB); }
  spr.fillRect(157, 214, 9, 10, 0x1B5B); spr.fillRect(156, 216, 11, 6, 0x1B5B);
  spr.drawLine(158, 217, 165, 221, 0x5E7F); spr.drawLine(167, 223, 177, 226, 0x1B5B);

  int mouseX = (dayPhase == 2) ? (116 + (int)(sinf(ms / 1100.0f) * 34.0f)) : 88;
  bool mouseLeft = (dayPhase == 2) && (cosf(ms / 1100.0f) < 0);
  drawSprite16(&spr_toy_mouse[0][0], 12, 7, mouseX, 222, 2, mouseLeft);
  if (dayPhase == 2) {
    int keyH = ((ms / 160) % 2 == 0) ? 4 : 2;
    spr.fillRect(mouseX - 1, 214 - keyH, 3, keyH, 0xFFE0);
  }

  // Большое окно по центру с видом на дерево, небо и погоду
  spr.fillRect(62, 16, 108, 118, 0x39E7); spr.drawRect(62, 16, 108, 118, 0x0841);
  uint16_t winSky = isNight ? 0x0844 : isEve ? 0xFA68 : (dayPhase == 1) ? 0x8E7F : 0x5DDF;
  if (isRain) winSky = isNight ? 0x10A3 : 0x5AEB;
  spr.fillRect(67, 21, 98, 106, winSky);

  if (isNight && !isRain) {
    for (int dy = -12; dy <= 12; dy++) {
      int w = (int)sqrtf(144 - dy * dy);
      spr.drawFastHLine(104 - w, 46 + dy, w * 2, 0xFFF0);
    }
    spr.drawPixel(134, 32, 0xFFFF); spr.drawPixel(146, 54, 0xFFE0); spr.drawPixel(82, 36, 0xFFFF);
  }
  uint16_t leafCol = (season == 0) ? 0xFFFF : (season == 1) ? 0xFB38 : (season == 2) ? 0x2EE6 : 0xFD20;
  spr.drawLine(67, 80, 112, 62, 0x41A1); spr.drawLine(67, 81, 112, 63, 0x41A1);
  drawPixelBush(86, 72, leafCol, season == 0, (season == 1) ? 0xFFFF : 0);
  drawPixelBush(104, 66, leafCol, season == 0, 0);
  if (season == 0) spr.fillRect(67, 121, 98, 6, 0xFFFF);
  if (isRain) {
    for (int i = 0; i < 8; i++) {
      int rx = 72 + ((i * 19 + (ms / 40)) % 88);
      int ry = 26 + ((i * 23 + (ms / 25)) % 92);
      if (season == 0) spr.fillRect(rx, ry, 2, 2, 0xFFFF);
      else spr.drawLine(rx, ry, rx - 1, ry + 4, 0x8DFD);
    }
  }

  spr.fillRect(126, 21, 4, 106, 0xDEFB);
  spr.fillRect(67, 72, 98, 4, 0xDEFB);
  spr.fillRect(54, 10, 124, 4, 0x6283); spr.drawRect(54, 10, 124, 4, 0x0841);
  spr.fillRect(51, 9, 4, 6, 0xFFE0); spr.fillRect(177, 9, 4, 6, 0xFFE0);
  spr.fillRect(60, 14, 11, 114, 0x1544); spr.drawRect(60, 14, 11, 114, 0x0841);
  spr.fillRect(161, 14, 11, 114, 0x1544); spr.drawRect(161, 14, 11, 114, 0x0841);

  spr.fillRect(58, 127, 116, 7, 0x7A21); spr.drawRect(58, 127, 116, 7, 0x0841);
  spr.fillRect(142, 117, 10, 10, 0xB283);
  drawPixelBush(147, 117, (season == 3) ? 0xFD20 : 0x2EE6, false, 0xFFE0);
  // Книжная полка слева
  spr.fillRect(6, 22, 48, 86, 0x6283); spr.drawRect(6, 22, 48, 86, 0x0841);
  for (int s = 0; s < 2; s++) {
    int sy = 60 + s * 40;
    spr.fillRect(9, sy, 42, 4, 0x39A2);
    spr.fillRect(12, sy - 18, 6, 18, 0xE041);
    spr.fillRect(20, sy - 16, 6, 16, 0x1B5B);
    spr.fillRect(28, sy - 19, 7, 19, 0xFFE0);
    spr.fillRect(37, sy - 15, 6, 15, 0x2EE6);
  }

  // Настенные часы справа с текущим временем
  spr.fillRect(194, 32, 28, 28, 0x6283); spr.drawRect(194, 32, 28, 28, 0x0841);
  spr.fillRect(198, 36, 20, 20, 0xFFFF); spr.drawRect(198, 36, 20, 20, 0x0841);
  float angM = (minute / 60.0f) * 6.28318f - 1.5708f;
  float angH = (((hour % 12) + minute / 60.0f) / 12.0f) * 6.28318f - 1.5708f;
  spr.drawLine(208, 46, 208 + cosf(angH) * 5, 46 + sinf(angH) * 5, 0x0841);
  spr.drawLine(208, 46, 208 + cosf(angM) * 7, 46 + sinf(angM) * 7, 0xE041);

  // Камин с мягким отблеском пламени на пол
  bool fireLit = (isNight || isEve || isRain || season == 0);
  spr.fillRect(178, 90, 58, 88, 0x8C71); spr.drawRect(178, 90, 58, 88, 0x0841);
  spr.fillRect(174, 84, 66, 7, 0x7A21); spr.drawRect(174, 84, 66, 7, 0x0841);
  spr.fillRect(184, 79, 16, 5, 0x1B5B); spr.drawRect(184, 79, 16, 5, 0x0841);
  spr.fillRect(216, 74, 4, 10, 0xFFFF); spr.drawPixel(218, 72, 0xFFE0);
  spr.fillRect(188, 120, 38, 58, 0x1082); spr.drawRect(188, 120, 38, 58, 0x0841);
  if (fireLit) {
    drawSoftGlow(207, 168, 28, 0xFD20, plankCol);
    drawPixelFireplaceFire(207, 160, ms);
  }
  if (season == 0) {
    spr.fillRect(188, 91, 6, 11, 0xE041);
    spr.fillRect(218, 91, 6, 11, 0x2EE6);
  }

  // Уютное кресло слева
  spr.fillRect(10, 130, 52, 32, 0x4A8B); spr.drawRect(10, 130, 52, 32, 0x0841);
  spr.fillRect(6, 148, 8, 30, 0x39E7);  spr.drawRect(6, 148, 8, 30, 0x0841);
  spr.fillRect(58, 148, 8, 30, 0x39E7); spr.drawRect(58, 148, 8, 30, 0x0841);
  spr.fillRect(14, 158, 44, 14, 0x6D5B); spr.drawRect(14, 158, 44, 14, 0x0841);
  spr.fillRect(14, 172, 44, 6, 0x4A8B);  spr.drawRect(14, 172, 44, 6, 0x0841);

  // Крупный рыжий кот (scale = 3) и его живое поведение по времени суток
  if (dayPhase == 1) {
    // Утро: кот вскочил на подоконник и следит за прилетевшей синичкой
    drawSprite16(&spr_cat_back[0][0], 18, 22, 98, 102, 3, false);
    uint32_t bt = ms % 6000;
    if (bt < 5000) {
      int bx = 158 - (int)(sinf((bt / 5000.0f) * 3.14159f) * 36);
      drawSprite16(&spr_bird[0][0], 11, 8, bx, 66, 2, true);
    }
  } else if (dayPhase == 2) {
    // День: кот смотрит в окно на подоконнике рядом с миской корма
    drawSprite16(&spr_cat_back[0][0], 18, 22, 98, 102, 3, false);
    spr.fillRect(130, 121, 14, 6, 0xE041); spr.drawRect(130, 121, 14, 6, 0x0841);
  } else if (dayPhase == 3) {
    // Вечер: кот сидит у кресла, периодически умывается лапкой и жмурится
    int washFrame = ((ms / 1800) % 3 == 0) ? 1 : 0;
    drawSprite16(&spr_cat_sit[washFrame][0][0], 18, 22, 38, 136, 3, false);
    uint32_t bt = ms % 6500;
    if (bt < 5000) {
      int bx = 76 + (int)((bt * 82) / 5000);
      drawSprite16(&spr_bird[0][0], 11, 8, bx, 44, 2, false, 11, 0xFD20);
    }
  } else {
    // Ночь: кот сладко спит калачиком в кресле
    drawSprite16(&spr_cat_sleep[0][0], 22, 13, 36, 144, 3, false);
    int zOff = (ms / 380) % 10;
    spr.drawFastHLine(46, 116 - zOff, 5, 0x5E7F);
    spr.drawLine(50, 116 - zOff, 46, 120 - zOff, 0x5E7F);
    spr.drawFastHLine(46, 120 - zOff, 5, 0x5E7F);
  }
}
// =========================================================================
// БИОМ 3: ЯПОНСКИЙ ДВОРИК — ПОРЦИЯ 5.1 (КРУПНЫЕ СПРАЙТЫ ПРУДА)
// =========================================================================
const uint8_t spr_koi[2][11][22] PROGMEM = {
  { // 0: Хвост прямо
    {0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,1,2,2,2,2,2,1,1,0,0,0,0,0,0,0},
    {0,0,1,1,1,1,2,5,5,5,2,2,5,5,2,1,1,0,0,0,0,0},
    {0,1,6,6,1,1,2,5,16,5,2,2,5,5,2,2,2,1,1,0,0,0},
    {1,6,6,6,1,2,2,2,2,2,2,2,2,2,2,2,2,2,1,2,1,0},
    {1,6,6,6,1,2,2,2,2,2,2,5,5,2,2,2,2,1,2,2,1,6},
    {1,6,6,6,1,2,2,2,2,2,2,5,16,5,2,2,2,2,2,1,1,0},
    {0,1,6,6,1,1,2,2,2,2,2,5,5,2,2,2,1,1,0,0,0,0},
    {0,0,1,1,1,1,2,2,2,2,2,2,2,2,1,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,1,2,2,2,2,1,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0}
  },
  { // 1: Взмах хвостом
    {0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0},
    {0,1,1,0,0,0,1,1,2,2,2,2,2,1,1,0,0,0,0,0,0,0},
    {1,6,6,1,1,1,2,5,5,5,2,2,5,5,2,1,1,0,0,0,0,0},
    {1,6,6,1,1,1,2,5,16,5,2,2,5,5,2,2,2,1,1,0,0,0},
    {0,1,6,6,1,2,2,2,2,2,2,2,2,2,2,2,2,2,1,2,1,0},
    {0,1,6,6,1,2,2,2,2,2,2,5,5,2,2,2,2,1,2,2,1,6},
    {1,6,6,1,1,2,2,2,2,2,2,5,16,5,2,2,2,2,2,1,1,0},
    {1,6,6,1,1,1,2,2,2,2,2,5,5,2,2,2,1,1,0,0,0,0},
    {0,1,1,0,0,1,2,2,2,2,2,2,2,2,1,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,1,2,2,2,2,1,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_swan[16][20] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,1,2,1,2,2,6,6,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,2,2,1,1,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,0,0,0},
  {0,0,0,0,0,0,1,1,1,1,1,1,0,1,2,2,1,0,0,0},
  {0,0,0,0,1,1,2,2,2,2,2,2,1,1,2,2,1,0,0,0},
  {0,0,1,1,2,2,2,3,3,3,3,2,2,2,2,2,1,0,0,0},
  {0,1,2,2,2,3,3,3,3,3,3,2,2,2,2,2,1,0,0,0},
  {1,2,2,2,2,3,3,3,3,3,2,2,2,2,2,2,1,0,0,0},
  {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0},
  {0,1,3,3,3,3,3,3,3,3,3,3,3,3,3,1,0,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_lotus[2][12][20] PROGMEM = {
  { // 0: Закрытый бутон (ночь)
    {0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,1,14,2,2,14,1,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,1,14,14,14,14,1,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,1,14,14,1,0,0,0,0,0,0,0,0},
    {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0},
    {0,1,12,12,13,12,12,12,12,12,12,12,12,13,12,12,12,12,1,0},
    {1,12,12,13,12,12,12,12,12,12,12,12,1,1,1,1,12,12,12,1},
    {0,1,12,12,12,12,13,12,12,13,12,12,12,12,12,12,12,12,1,0},
    {0,0,1,13,13,13,13,13,13,13,13,13,13,13,13,13,13,1,0,0},
    {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
    {0,0,0,0,10,10,10,10,10,10,10,10,10,10,10,10,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  { // 1: Раскрытый цветок лотоса (вечер)
    {0,0,0,0,1,1,0,0,0,1,1,0,0,0,1,1,0,0,0,0},
    {0,0,0,1,14,2,1,1,1,2,2,1,1,1,2,14,1,0,0,0},
    {0,0,1,14,14,14,14,7,7,7,7,7,7,14,14,14,14,1,0,0},
    {0,0,0,1,1,14,14,14,14,14,14,14,14,14,14,1,1,0,0,0},
    {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0},
    {0,1,12,12,13,12,12,12,12,12,12,12,12,13,12,12,12,12,1,0},
    {1,12,12,13,12,12,12,12,12,12,12,12,1,1,1,1,12,12,12,1},
    {0,1,12,12,12,12,13,12,12,13,12,12,12,12,12,12,12,12,1,0},
    {0,0,1,13,13,13,13,13,13,13,13,13,13,13,13,13,13,1,0,0},
    {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
    {0,0,0,0,10,10,10,10,10,10,10,10,10,10,10,10,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};
// =========================================================================
// БИОМ 3: ЯПОНСКИЙ ДВОРИК — ПОРЦИЯ 5.2 (ПАГОДА И БЕРЕГ САДА)
// =========================================================================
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
      drawSoftGlow(px - tw / 2 - 2, ty + 5, 8, 0xFD20, 0x2545);
      drawSoftGlow(px + tw / 2 + 1, ty + 5, 8, 0xFD20, 0x2545);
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

  // Фактурный травяной берег с дизерингом
  uint16_t bankC1 = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2D45 : 0xC3C2;
  uint16_t bankC2 = (season == 0) ? 0xDEFB : (season == 1) ? 0x4EC7 : (season == 2) ? 0x1544 : 0x9B26;
  fillDitherRect(0, 128, 240, 22, bankC1, bankC2, 2);
  spr.drawFastHLine(0, 128, 240, 0x0841);
  for (int x = 10; x < 235; x += 26) drawPixelGrassTuft(x, 144, season);

  // Бамбук, объёмная сакура/клён и кусты азалии
  spr.drawFastVLine(6, 84, 46, 0x1544); spr.drawFastVLine(10, 90, 40, 0x2EE6);
  uint16_t crL = (season == 0) ? 0xFFFF : (season == 1) ? 0xFDDC : (season == 2) ? 0x6F2A : 0xFFE0;
  uint16_t crM = (season == 0) ? 0xDEFB : (season == 1) ? 0xFB38 : (season == 2) ? 0x2EE6 : 0xFD20;
  uint16_t crS = (season == 0) ? 0x7BCF : (season == 1) ? 0xE041 : (season == 2) ? 0x1544 : 0xB300;
  drawPixelTree(30, 132, crL, crM, crS);

  uint16_t bLeaf = (season == 0) ? 0xFFFF : (season == 3) ? 0xD443 : 0x1C84;
  uint16_t bFlw  = (season == 0) ? 0 : (season == 1) ? 0xFB38 : (season == 2) ? 0xE041 : 0xFFE0;
  drawPixelBush(16, 142, bLeaf, season == 0, bFlw);
  drawPixelBush(48, 144, bLeaf, season == 0, bFlw);
  drawPixelBush(156, 143, bLeaf, season == 0, bFlw);
  drawPixelBush(224, 144, bLeaf, season == 0, bFlw);
  drawPixelRock(68, 147, 14, 6, season == 0);

  // Каменный фонарь Торо с мягким тёплым свечением
  if (lampsOn) drawSoftGlow(141, 111, 16, 0xFFE0, bankC1);
  spr.fillRect(138, 114, 6, 18, 0x8410); spr.drawRect(138, 114, 6, 18, 0x0841);
  spr.fillRect(135, 108, 12, 6, lampsOn ? 0xFFE0 : 0x528A); spr.drawRect(135, 108, 12, 6, 0x0841);
  drawPixelRoof(132, 108, 18, 7, (season == 0) ? 0xFFFF : 0x632C, season == 0);

  // Пруд с неровным берегом, живой рябью и мягким отражением огней
  uint16_t waterCol = (dayPhase == 0) ? 0x0989 : (dayPhase == 3) ? 0x2352 : 0x1B94;
  spr.fillRect(0, 148, 240, 92, waterCol);
  for (int x = 0; x < 240; x += 6) {
    int edgeH = 2 + ((x * 7) % 4);
    spr.fillRect(x, 148, 6, edgeH, bankC1);
    spr.drawFastHLine(x, 148 + edgeH, 6, 0x0841);
  }
  if (lampsOn) {
    drawSoftGlow(141, 168, 18, 0xFFE0, waterCol);
    drawSoftGlow(198, 174, 22, 0xFD20, waterCol);
  }
  for (int y = 160; y < 236; y += 11) {
    int wave = (int)(sinf(ms / 420.0f + y) * 3);
    spr.drawFastHLine(12 + (y % 18) + wave, y, 36, (dayPhase == 0) ? 0x1A6E : 0x5E7F);
    spr.drawFastHLine(130 - (y % 14) - wave, y + 4, 42, (dayPhase == 0) ? 0x1A6E : 0x5E7F);
  }

  // Красный арочный японский мостик с перилами
  for (int x = 66; x <= 146; x++) {
    float t = (x - 106) / 40.0f;
    int by = 148 - (int)((1.0f - t * t) * 18);
    spr.drawFastVLine(x, by - 8, 3, 0xE041);
    spr.drawFastVLine(x, by, 5, 0xB800);
    if ((x - 66) % 16 == 0) spr.drawFastVLine(x, by - 9, 10, 0x0841);
  }

  // Птички в небе и кружащиеся лепестки сакуры / осенние листья
  if (dayPhase == 1 || dayPhase == 2) {
    uint32_t tb = ms % 9500;
    if (tb < 8000) {
      int bx = -20 + (int)((tb * 280) / 8000);
      drawSprite16(&spr_bird[0][0], 11, 8, bx, 46 + (int)(sinf(ms / 400.0f) * 3), 2, false);
    }
  }
  if (season == 1 || season == 3) {
    uint16_t pCol = (season == 1) ? 0xFB38 : 0xFD20;
    for (int i = 0; i < 14; i++) {
      int px2 = (i * 23 + (ms / 35) + (int)(sinf(ms / 500.0f + i) * 10)) % 236;
      int py2 = 64 + ((i * 19 + (ms / 45)) % 140);
      spr.fillRect(px2, py2, 2, 2, pCol);
    }
  }

  // Живые обитатели пруда по времени суток
  int animF = (ms / 200) % 2;
  if (dayPhase == 1) {
    uint32_t tk1 = ms % 9000;
    if (tk1 < 7500) {
      int kx1 = -28 + (int)((tk1 * 300) / 7500);
      spr.drawFastHLine(kx1 - 24, 186, 16, 0x8F7F);
      drawSprite16(&spr_koi[animF][0][0], 22, 11, kx1, 184, 2, false);
    }
    uint32_t tk2 = (ms + 3800) % 10000;
    if (tk2 < 8000) {
      int kx2 = 268 - (int)((tk2 * 300) / 8000);
      spr.drawFastHLine(kx2 + 12, 214, 16, 0x8F7F);
      drawSprite16(&spr_koi[1 - animF][0][0], 22, 11, kx2, 212, 2, true);
    }
  } else if (dayPhase == 2) {
    uint32_t ts = ms % 14000;
    if (ts < 12000) {
      int s1x = -32 + (int)((ts * 310) / 12000);
      int r = 16 + ((ms / 180) % 7);
      spr.drawFastHLine(s1x - r, 198, r * 2, 0x8F7F);
      drawSprite16(&spr_swan[0][0], 20, 16, s1x, 184, 2, false);
      spr.drawFastHLine(s1x - 46 - r, 218, r * 2, 0x8F7F);
      drawSprite16(&spr_swan[0][0], 20, 16, s1x - 46, 204, 2, false);
    }
  } else if (dayPhase == 3) {
    drawSprite16(&spr_lotus[1][0][0], 20, 12, 44, 192, 2, false);
    drawSprite16(&spr_lotus[1][0][0], 20, 12, 114, 214, 2, false);
    drawSprite16(&spr_lotus[1][0][0], 20, 12, 188, 196, 2, false);
  } else {
    drawSprite16(&spr_lotus[0][0][0], 20, 12, 44, 192, 2, false);
    drawSprite16(&spr_lotus[0][0][0], 20, 12, 114, 214, 2, false);
    drawSprite16(&spr_lotus[0][0][0], 20, 12, 188, 196, 2, false);
    for (int i = 0; i < 10; i++) {
      int fx = 24 + ((i * 27 + (int)(sinf(ms / 900.0f + i) * 14)) % 196);
      int fy = 110 + ((i * 19 + (int)(cosf(ms / 750.0f + i) * 12)) % 95);
      if (((ms / 220 + i) % 3) != 0) {
        drawSoftGlow(fx, fy, 5, 0xFFE0, waterCol);
        spr.drawPixel(fx, fy, 0xFFFF);
      }
    }
  }
}

// =========================================================================
// БИОМ 4: СЕВЕРНЫЙ ПОЛЮС — ПОРЦИЯ 6.1 (БЕЛЫЙ МЕДВЕДЬ 16-BIT)
// =========================================================================
const uint8_t spr_bear_walk[2][16][28] PROGMEM = {
  { // 0: Шаг 1
    {0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,1,4,2,2,4,4,1,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,1,4,2,2,2,6,6,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,1,4,2,2,2,1,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,0,0,0,0,0,0},
    {0,0,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,0,0},
    {0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,2,2,1,1,1},
    {1,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {0,1,3,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,0},
    {0,0,1,3,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,0,0,0,0,0},
    {0,0,0,1,3,2,1,0,0,0,1,3,2,1,0,0,1,3,2,1,0,0,0,0,0,0,0,0},
    {0,0,0,1,3,2,1,0,0,0,1,3,2,1,0,0,1,3,2,1,0,0,0,0,0,0,0,0},
    {0,0,0,1,1,1,1,0,0,0,1,1,1,1,0,0,1,1,1,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  { // 1: Шаг 2
    {0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,1,4,2,2,4,4,1,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,1,4,2,2,2,6,6,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,1,4,2,2,2,1,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,0,0,0,0,0,0},
    {0,0,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,0,0},
    {0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,2,2,1,1,1},
    {1,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {0,1,3,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,0},
    {0,0,1,3,3,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,0,0,0,0,0},
    {0,0,1,3,2,1,0,0,0,0,0,1,3,2,1,0,0,1,3,2,1,0,0,0,0,0,0,0},
    {0,1,3,2,1,0,0,0,0,0,0,1,3,2,1,0,0,0,1,3,2,1,0,0,0,0,0,0},
    {0,1,1,1,1,0,0,0,0,0,0,1,1,1,1,0,0,0,1,1,1,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_bear_sleep[12][24] PROGMEM = {
  {0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0},
  {0,0,0,0,1,1,2,2,2,2,2,2,2,2,2,2,2,2,1,1,0,0,0,0},
  {0,0,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,0,0},
  {0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0},
  {1,2,2,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
  {1,2,2,2,2,2,2,1,2,2,2,2,2,2,2,2,2,2,2,2,3,2,2,1},
  {1,1,2,1,1,2,2,1,3,3,2,2,2,2,2,2,2,2,3,3,3,2,2,1},
  {1,2,2,2,2,2,1,3,3,3,3,3,3,3,3,3,3,3,3,3,3,2,1,0},
  {0,1,2,2,2,1,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,1,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};
// =========================================================================
// БИОМ 4: СЕВЕРНЫЙ ПОЛЮС — ПОРЦИЯ 6.2 (ПИНГВИН, МОРЖ И ЛЕДОКОЛ)
// =========================================================================
const uint8_t spr_penguin[2][17][14] PROGMEM = {
  { // 0: Стоит
    {0,0,0,0,0,1,1,1,1,0,0,0,0,0},{0,0,0,0,1,4,4,4,4,1,0,0,0,0},
    {0,0,0,0,1,4,2,1,4,1,6,6,0,0},{0,0,0,0,1,4,4,4,4,1,1,0,0,0},
    {0,0,0,1,4,4,4,6,6,4,1,0,0,0},{0,0,1,4,4,4,2,2,2,2,1,0,0,0},
    {0,1,4,4,4,2,2,2,2,2,2,1,0,0},{0,1,4,4,4,2,2,2,2,2,2,1,0,0},
    {0,1,4,4,4,2,2,2,2,2,2,1,0,0},{0,1,4,4,4,2,2,2,2,2,2,1,0,0},
    {0,0,1,4,4,2,2,2,2,2,1,0,0,0},{0,0,1,4,4,2,2,2,2,2,1,0,0,0},
    {0,0,0,1,4,4,2,2,2,1,0,0,0,0},{0,0,0,1,4,4,4,4,4,1,0,0,0,0},
    {0,0,1,6,6,6,1,6,6,6,1,0,0,0},{0,0,1,1,1,1,1,1,1,1,1,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  { // 1: Машет крылом
    {0,0,0,0,0,1,1,1,1,0,0,0,0,0},{0,0,0,0,1,4,4,4,4,1,0,0,0,0},
    {0,0,0,0,1,4,2,1,4,1,6,6,0,0},{0,0,0,0,1,4,4,4,4,1,1,0,0,0},
    {0,1,1,1,4,4,4,6,6,4,1,0,0,0},{1,4,4,4,4,4,2,2,2,2,1,0,0,0},
    {1,4,4,1,4,2,2,2,2,2,2,1,0,0},{0,1,1,0,1,2,2,2,2,2,2,1,0,0},
    {0,0,0,0,1,2,2,2,2,2,2,1,0,0},{0,0,0,0,1,2,2,2,2,2,2,1,0,0},
    {0,0,0,0,1,2,2,2,2,2,1,0,0,0},{0,0,0,0,1,2,2,2,2,2,1,0,0,0},
    {0,0,0,1,4,4,2,2,2,1,0,0,0,0},{0,0,0,1,4,4,4,4,4,1,0,0,0,0},
    {0,0,1,6,6,6,1,6,6,6,1,0,0,0},{0,0,1,1,1,1,1,1,1,1,1,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_walrus[15][24] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,8,8,8,8,8,1,0,0},
  {0,0,0,1,1,1,1,1,1,1,1,0,0,0,0,1,8,2,1,8,8,8,1,0},
  {0,0,1,8,8,9,8,8,9,8,8,1,1,1,1,8,8,8,8,8,9,9,1,0},
  {0,1,8,8,8,9,8,8,9,8,8,8,8,8,8,8,8,8,8,8,3,3,1,0},
  {1,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,2,8,2,1,0},
  {1,19,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,2,8,2,1,0},
  {1,19,19,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,1,2,1,2,1,0},
  {0,1,19,19,8,8,8,8,8,8,8,8,8,8,8,8,8,1,0,2,0,2,0,0},
  {0,0,1,1,1,1,8,8,8,8,1,1,1,1,1,1,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,1,19,8,8,8,1,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_icebreaker[12][28] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,1,1,1,5,1,1,1,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,1,2,2,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,2,10,1,10,1,10,1,10,2,1,0,0,0,0,0,0,0,0,0,0},
  {0,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,1,1,1,1,1,1,1,1,1,1,0},
  {1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,0},
  {1,5,5,2,5,2,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,0,0},
  {1,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,1,0,0,0},
  {0,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,1,0,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};
// =========================================================================
// БИОМ 4: СЕВЕРНЫЙ ПОЛЮС — ПОРЦИЯ 6.3 (ЛЬДИНЫ, ИГЛУ И СЦЕНА)
// =========================================================================
void drawArcticFloe(int x0, int y0, int w, int h, uint16_t iceLight, uint16_t iceShade) {
  for (int dx = 0; dx < w; dx++) {
    int topJag = ((dx * 7) % 4) - ((dx > 6 && dx < w - 6) ? 2 : 0);
    int botJag = ((dx * 11) % 5);
    int yTop = y0 + topJag;
    int yBot = y0 + h + botJag;
    spr.drawFastVLine(x0 + dx, yTop, h - topJag, iceLight);
    spr.drawFastVLine(x0 + dx, y0 + h, botJag + 6, iceShade);
    spr.drawPixel(x0 + dx, yTop, 0x0841);
    spr.drawPixel(x0 + dx, yBot + 5, 0x0841);
  }
  spr.drawFastVLine(x0, y0, h + 6, 0x0841);
  spr.drawFastVLine(x0 + w - 1, y0, h + 6, 0x0841);
  spr.drawLine(x0 + w / 4, y0 + 5, x0 + w / 4 + 8, y0 + 11, iceShade);
  spr.drawLine(x0 + (w * 2) / 3, y0 + 4, x0 + (w * 2) / 3 - 6, y0 + 12, iceShade);
}

void drawArcticIgloo(int cx, int baseY, uint16_t iceLight, uint16_t iceShade, bool warmInside) {
  int r = 24;
  for (int dy = 0; dy <= r; dy++) {
    int hw = (int)sqrtf((float)(r * r - dy * dy));
    int y = baseY - dy;
    spr.drawFastHLine(cx - hw, y, hw * 2, (dy % 5 == 0) ? iceShade : iceLight);
    if (hw > 3) spr.drawFastHLine(cx + 2, y, hw - 2, iceShade);
    spr.drawPixel(cx - hw, y, 0x0841);
    spr.drawPixel(cx + hw, y, 0x0841);
  }
  spr.drawFastHLine(cx - r, baseY, r * 2, 0x0841);
  for (int dy = 0; dy <= 12; dy++) {
    int hw = (int)sqrtf((float)(144 - dy * dy));
    spr.drawFastHLine(cx - r - 4, baseY - dy, hw + 6, iceLight);
    spr.drawPixel(cx - r - 4, baseY - dy, 0x0841);
  }
  if (warmInside) drawSoftGlow(cx - r + 2, baseY - 4, 14, 0xFFE0, iceLight);
  spr.fillRect(cx - r - 2, baseY - 9, 10, 9, warmInside ? 0xFFE0 : 0x2967);
  spr.drawRect(cx - r - 2, baseY - 9, 10, 9, 0x0841);
}

void drawBiome4_NorthPole(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season);

  if (!isRain && (isNight || dayPhase == 3)) {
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
    if (tb < 11500) drawSprite16(&spr_icebreaker[0][0], 28, 12, -32 + (int)((tb * 310) / 11500), 124, 2, false);
  }

  drawArcticFloe(6, 172, 86, 18, iceLight, iceShade);
  drawPixelRock(36, 171, 12, 5, true);
  spr.fillRect(22, 144, 3, 28, 0xE041);
  spr.fillRect(12, 146, 22, 6, 0xFFFF); spr.drawRect(12, 146, 22, 6, 0x0841);

  drawArcticFloe(108, 160, 128, 36, iceLight, iceShade);
  drawPixelRock(122, 159, 14, 6, true);
  drawArcticIgloo(202, 160, iceLight, iceShade, isNight || dayPhase == 3);

  int stepF = (ms / 240) % 2;
  int wingF = (ms / 320) % 2;
  if (dayPhase == 1) {
    drawSprite16(&spr_penguin[wingF][0][0], 14, 17, 74, 156, 2, false);
    spr.drawLine(86, 150, 102, 174, 0x7A21);
    drawSprite16(&spr_walrus[0][0], 24, 15, 148, 149, 2, true);
  } else if (dayPhase == 2) {
    int mx = 148 + (int)(sinf(ms / 2400.0f) * 14);
    drawSprite16(&spr_bear_walk[stepF][0][0], 28, 16, mx, 147, 2, cosf(ms / 2400.0f) < 0);
    drawSprite16(&spr_walrus[0][0], 24, 15, 56, 160, 2, false);
  } else if (dayPhase == 3) {
    drawSoftGlow(158, 152, 22, 0xFD20, iceLight);
    drawPixelFireplaceFire(158, 146, ms);
    drawSprite16(&spr_bear_walk[0][0][0], 28, 16, 126, 147, 2, false);
    drawSprite16(&spr_penguin[wingF][0][0], 14, 17, 178, 149, 2, true);
  } else {
    drawSprite16(&spr_bear_sleep[0][0], 24, 12, 150, 151, 2, false);
    drawSprite16(&spr_penguin[0][0][0], 14, 17, 58, 156, 2, false);
  }
}

// =========================================================================
// БИОМ 5: ГОРНОЕ ОЗЕРО — ПОРЦИЯ 7.1 (ЦАПЛЯ И ПАРУСНИК 16-BIT)
// =========================================================================
const uint8_t spr_heron[22][16] PROGMEM = {
  {0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0},{0,0,0,1,1,10,10,10,10,10,1,1,1,0,0,0},
  {0,0,1,4,4,10,2,1,7,10,6,6,6,6,1,0},{0,0,0,1,1,1,10,10,10,1,1,1,1,1,0,0},
  {0,0,0,0,0,0,0,1,10,1,0,0,0,0,0,0},{0,0,0,0,0,0,0,1,10,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,10,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,10,10,1,0,0,0,0,0,0},
  {0,0,0,0,1,1,1,10,10,10,1,0,0,0,0,0},{0,0,1,1,10,10,10,10,10,10,1,0,0,0,0,0},
  {0,1,10,10,10,3,3,3,10,10,1,0,0,0,0,0},{1,10,10,10,3,3,3,3,10,1,0,0,0,0,0,0},
  {1,10,10,10,10,10,10,10,1,0,0,0,0,0,0,0},{0,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,1,8,1,1,8,1,0,0,0,0,0},{0,0,0,0,0,1,8,1,1,8,1,0,0,0,0,0},
  {0,0,0,0,0,1,8,1,1,8,1,0,0,0,0,0},{0,0,0,0,0,1,8,1,1,8,1,0,0,0,0,0},
  {0,0,0,0,0,1,8,1,1,8,1,0,0,0,0,0},{0,0,0,0,1,1,1,0,1,1,1,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_sailboat[22][24] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,1,5,5,5,5,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,2,1,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,1,2,2,1,2,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,2,2,2,1,2,2,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,2,2,2,2,1,2,2,2,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,1,2,2,2,2,2,1,2,2,2,2,1,0,0,0,0,0,0,0},
  {0,0,0,0,1,2,2,2,2,2,2,1,2,2,2,2,2,1,0,0,0,0,0,0},
  {0,0,0,1,2,2,2,2,2,2,2,1,2,2,2,2,2,2,1,0,0,0,0,0},
  {0,0,1,2,2,2,2,2,2,2,2,1,2,2,2,2,2,2,2,1,0,0,0,0},
  {0,1,2,2,2,2,2,2,2,2,2,1,2,2,2,2,2,2,2,2,1,0,0,0},
  {1,3,3,2,2,2,2,2,2,2,2,1,2,2,2,2,2,2,2,2,2,1,0,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
  {1,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,1,0},
  {1,19,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,1,0,0},
  {0,1,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,1,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};
// =========================================================================
// БИОМ 5: ГОРНОЕ ОЗЕРО — ПОРЦИЯ 7.2 (РЫБАК, НЕССИ И СОСНА)
// =========================================================================
const uint8_t spr_fisher_boat[15][26] PROGMEM = {
  {0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0},
  {0,0,0,0,1,12,12,12,12,12,1,0,0,0,0,0,0,0,0,0,0,1,1,2,0,0},
  {0,0,0,0,0,1,18,18,1,18,1,0,0,0,0,0,0,0,0,1,1,0,0,2,0,0},
  {0,0,0,0,0,1,8,8,8,8,1,0,0,0,0,0,0,1,1,0,0,0,0,2,0,0},
  {0,0,0,0,1,5,5,5,5,5,1,0,0,0,0,1,1,0,0,0,0,0,0,2,0,0},
  {0,0,0,0,1,5,16,5,5,5,1,1,1,1,1,0,0,0,0,0,0,0,1,5,1,0},
  {0,0,0,0,1,5,16,5,5,5,1,0,0,0,0,0,0,0,0,0,0,1,5,2,5,1},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,1,5,1,0},
  {1,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,1,0,0,0,0,1,0,0},
  {1,19,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,1,0,0,0,0,0,0,0,0},
  {0,1,19,19,19,19,19,19,19,19,19,19,19,19,19,19,1,0,0,0,0,0,0,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_nessie[15][26] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,10,12,10,10,10,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,10,1,2,10,10,10,1,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,10,10,10,10,10,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,10,12,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,10,10,1,0,0,0,0},
  {0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,1,10,12,1,0,0,0,0},
  {0,0,0,0,0,1,1,10,12,10,12,10,1,1,0,0,0,1,10,10,10,1,0,0,0,0},
  {0,1,1,1,1,10,10,10,10,10,10,10,10,10,1,1,1,10,10,10,10,1,0,0,0,0},
  {1,11,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,1,0,0,0,0,0},
  {0,1,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,1,0,0,0,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_fish_jump[7][12] PROGMEM = {
  {0,0,0,0,1,1,1,1,1,0,0,0},{0,1,1,1,6,6,6,6,6,1,1,0},
  {1,6,6,1,6,2,1,6,6,1,6,1},{1,6,6,1,6,6,6,6,6,1,6,1},
  {0,1,1,1,7,7,7,7,7,1,1,0},{0,0,0,0,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawPixelPineTree(int cx, int bottomY, int height, uint16_t col, bool snowCap) {
  uint16_t cShad = blend565(90, col, 0x0841);
  spr.fillRect(cx - 2, bottomY - 8, 4, 8, 0x5A23); spr.drawRect(cx - 2, bottomY - 8, 4, 8, 0x0841);
  for (int t = 0; t < 4; t++) {
    int yBot = bottomY - 6 - t * (height / 5);
    int yTop = yBot - (height / 3);
    int halfW = 12 - t * 2;
    for (int dy = 0; dy <= (yBot - yTop); dy++) {
      int w = (dy * halfW) / max(1, (yBot - yTop));
      uint16_t cL = (snowCap && dy < (yBot - yTop) / 2) ? 0xFFFF : col;
      uint16_t cR = (snowCap && dy < (yBot - yTop) / 2) ? 0xDEFB : cShad;
      spr.drawFastHLine(cx - w, yTop + dy, w + 1, cL);
      if (w > 0) spr.drawFastHLine(cx + 1, yTop + dy, w, cR);
      spr.drawPixel(cx - w, yTop + dy, 0x0841);
      spr.drawPixel(cx + w, yTop + dy, 0x0841);
    }
  }
}
extern const uint8_t spr_seagull[2][8][14];

// =========================================================================
// БИОМ 5: ГОРНОЕ ОЗЕРО — ПОРЦИЯ 7.3 (ЕДИНАЯ СЦЕНА ОЗЕРА)
// =========================================================================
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

  uint16_t bankC1  = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2545 : 0xC3C2;
  uint16_t bankC2  = (season == 0) ? 0xDEFB : (season == 1) ? 0x4EC7 : (season == 2) ? 0x1544 : 0x9B26;
  uint16_t pineCol = (season == 0) ? 0x1544 : (season == 1) ? 0x2EE6 : (season == 2) ? 0x1C84 : 0x1544;
  uint16_t leafL   = (season == 0) ? 0xFFFF : (season == 1) ? 0xFDDC : (season == 2) ? 0x6F2A : 0xFFE0;
  uint16_t leafM   = (season == 0) ? 0xDEFB : (season == 1) ? 0xFB38 : (season == 2) ? 0x2EE6 : 0xFD20;
  uint16_t leafS   = (season == 0) ? 0x7BCF : (season == 1) ? 0xE041 : (season == 2) ? 0x1544 : 0xB300;

  fillDitherRect(0, 130, 240, 12, bankC1, bankC2, 2);
  spr.drawFastHLine(0, 130, 240, 0x0841);

  drawPixelPineTree(146, 134, 42, pineCol, season == 0);
  drawPixelTree(174, 134, leafL, leafM, leafS);
  drawPixelPineTree(202, 134, 46, pineCol, season == 0);
  drawPixelTree(226, 134, leafL, leafM, leafS);
  drawPixelBush(160, 138, leafM, season == 0, 0xFFE0);
  drawPixelRock(132, 138, 14, 6, season == 0);
  drawPixelGrassTuft(188, 139, season);

  // Озеро с зеркальным отражением всех трёх гор и рябью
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
    spr.fillRect(x, 142, 6, edgeH, bankC1);
    spr.drawFastHLine(x, 142 + edgeH, 6, 0x0841);
  }

  // Мыс слева с деревом, валуном и камышами
  for (int x = 0; x < 64; x++) {
    int mH = 12 - (x / 7) + ((x * 3) % 3);
    spr.drawFastVLine(x, 146, mH, bankC1);
    spr.drawPixel(x, 146 + mH, 0x0841);
  }
  drawPixelTree(16, 150, leafL, leafM, leafS);
  drawPixelRock(34, 154, 14, 6, season == 0);
  drawPixelGrassTuft(26, 155, season);
  spr.drawFastVLine(54, 138, 12, 0x1544); spr.fillRect(53, 136, 3, 5, 0x7A21);
  spr.drawFastVLine(58, 140, 10, 0x1544); spr.fillRect(57, 138, 3, 5, 0x7A21);

  int wingF = (ms / 220) % 2;
  if (dayPhase == 1 || dayPhase == 2) {
    uint32_t tg = ms % 9200;
    if (tg < 8500) {
      int gx = 260 - (int)((tg * 290) / 8500);
      drawSprite16(&spr_seagull[wingF][0][0], 14, 8, gx, 38, 2, true);
      drawSprite16(&spr_seagull[1 - wingF][0][0], 14, 8, gx + 28, 48, 2, true);
    }
  }

  if (dayPhase == 1) {
    drawSprite16(&spr_heron[0][0], 16, 22, 42, 128, 2, false);
    uint32_t jt = ms % 3600;
    if (jt < 1100) {
      int fy = 180 - (int)(sinf((jt / 1100.0f) * 3.14159f) * 20);
      drawSprite16(&spr_fish_jump[0][0], 12, 7, 132, fy, 2, false);
    }
  } else if (dayPhase == 2) {
    uint32_t ts = ms % 12800;
    if (ts < 12000) {
      int sx = -30 + (int)((ts * 300) / 12000);
      spr.drawFastHLine(sx - 22, 178, 44, 0x8F7F);
      drawSprite16(&spr_sailboat[0][0], 24, 22, sx, 155, 2, false);
    }
  } else if (dayPhase == 3) {
    int bx = 116 + (int)(sinf(ms / 1800.0f) * 8);
    spr.drawFastHLine(bx - 22, 186, 44, 0x8F7F);
    drawSprite16(&spr_fisher_boat[0][0], 26, 15, bx, 171, 2, false);
    uint32_t jt = ms % 4200;
    if (jt < 1100) {
      int fy = 178 - (int)(sinf((jt / 1100.0f) * 3.14159f) * 16);
      drawSprite16(&spr_fish_jump[0][0], 12, 7, bx + 28, fy, 2, true);
    }
  } else {
    int nx = 118 + (int)(sinf(ms / 2400.0f) * 14);
    spr.fillRect(nx - 20, 182, 38, 6, 0x136D);
    drawSprite16(&spr_nessie[0][0], 26, 15, nx, 167, 2, false);
  }
}

// =========================================================================
// БИОМ 6: ПУСТЫНЯ — ПОРЦИЯ 8.1 (ВЕРБЛЮДЫ 16-BIT)
// =========================================================================
const uint8_t spr_camel_walk[2][20][24] PROGMEM = {
  { // 0: Шаг 1
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,9,9,9,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,2,1,9,9,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,5,5,9,1,0,0},
    {0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,1,9,9,9,1,0,0,0},
    {0,0,0,0,0,0,1,5,7,5,7,5,5,1,0,0,1,9,9,1,0,0,0,0},
    {0,0,0,0,0,1,9,9,9,9,9,9,9,9,1,1,9,9,9,1,0,0,0,0},
    {0,0,0,0,1,9,9,5,7,9,9,5,7,9,9,9,9,9,1,0,0,0,0,0},
    {0,0,0,1,9,9,9,5,5,9,9,5,5,9,9,9,9,1,0,0,0,0,0,0},
    {0,0,1,9,9,9,9,9,9,9,9,9,9,9,9,9,1,0,0,0,0,0,0,0},
    {0,1,8,1,8,8,9,9,9,9,9,9,9,9,8,1,0,0,0,0,0,0,0,0},
    {0,1,8,1,8,1,1,1,1,1,1,1,1,1,8,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,1,9,1,0,0,0,0,0,0,1,9,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,1,9,1,0,0,0,0,0,0,1,9,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,1,9,1,0,0,0,0,0,0,1,9,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,1,9,1,0,0,0,0,0,0,1,9,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,1,8,1,0,0,0,0,0,0,1,8,1,0,0,0,0,0,0,0,0},
    {0,0,0,1,8,8,1,0,0,0,0,0,1,8,8,1,0,0,0,0,0,0,0,0},
    {0,0,0,1,1,1,1,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  { // 1: Шаг 2
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,9,9,9,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,2,1,9,9,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,5,5,9,1,0,0},
    {0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,1,9,9,9,1,0,0,0},
    {0,0,0,0,0,0,1,5,7,5,7,5,5,1,0,0,1,9,9,1,0,0,0,0},
    {0,0,0,0,0,1,9,9,9,9,9,9,9,9,1,1,9,9,9,1,0,0,0,0},
    {0,0,0,0,1,9,9,5,7,9,9,5,7,9,9,9,9,9,1,0,0,0,0,0},
    {0,0,0,1,9,9,9,5,5,9,9,5,5,9,9,9,9,1,0,0,0,0,0,0},
    {0,0,1,9,9,9,9,9,9,9,9,9,9,9,9,9,1,0,0,0,0,0,0,0},
    {0,1,8,1,8,8,9,9,9,9,9,9,9,9,8,1,0,0,0,0,0,0,0,0},
    {0,1,8,1,8,1,1,1,1,1,1,1,1,1,8,1,0,0,0,0,0,0,0,0},
    {0,0,0,1,9,1,0,0,0,0,0,0,0,0,1,9,1,0,0,0,0,0,0,0},
    {0,0,1,9,1,0,0,0,0,0,0,0,0,0,0,1,9,1,0,0,0,0,0,0},
    {0,0,1,9,1,0,0,0,0,0,0,0,0,0,0,1,9,1,0,0,0,0,0,0},
    {0,0,1,8,1,0,0,0,0,0,0,0,0,0,0,1,8,1,0,0,0,0,0,0},
    {0,1,8,8,1,0,0,0,0,0,0,0,0,0,1,8,8,1,0,0,0,0,0,0},
    {0,1,1,1,1,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_camel_lie[13][24] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,9,9,9,9,1,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,9,1,1,9,9,1,0},
  {0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,1,9,5,5,9,1,0,0},
  {0,0,0,0,0,0,1,5,7,5,7,5,5,1,0,0,1,9,9,1,0,0,0,0},
  {0,0,0,0,0,1,9,9,9,9,9,9,9,9,1,1,9,9,9,1,0,0,0,0},
  {0,0,0,1,1,9,9,5,7,9,9,5,7,9,9,9,9,9,1,0,0,0,0,0},
  {0,0,1,9,9,9,9,5,5,9,9,5,5,9,9,9,9,1,0,0,0,0,0,0},
  {0,1,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,1,0,0,0,0,0,0},
  {1,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,1,0,0,0,0,0},
  {1,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,1,0,0,0,0,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};
// =========================================================================
// БИОМ 6: ПУСТЫНЯ — ПОРЦИЯ 8.2 (ФЕНЕК, ГЕККОН, КОВЁР И ПАЛЬМА)
// =========================================================================
const uint8_t spr_fennec[12][18] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0,0},{0,0,0,0,0,0,0,0,0,1,18,14,1,1,14,18,1,0},
  {0,0,0,0,0,0,0,0,0,1,18,14,1,1,14,18,1,0},{0,0,1,1,1,1,1,0,0,1,18,18,18,18,18,18,1,0},
  {0,1,2,2,18,18,9,1,1,18,18,18,1,18,18,1,1,0},{1,2,2,18,18,9,9,18,18,18,18,18,18,18,18,1,0,0},
  {0,1,1,1,18,18,18,18,18,18,18,18,18,18,1,0,0,0},{0,0,0,0,0,1,18,18,18,18,18,18,18,1,0,0,0,0},
  {0,0,0,0,0,1,9,18,1,1,1,1,9,1,0,0,0,0},{0,0,0,0,0,1,18,1,0,0,0,1,18,1,0,0,0,0},
  {0,0,0,0,0,1,1,1,0,0,0,1,1,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_gecko[7][18] PROGMEM = {
  {0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,0,0},{1,1,0,0,0,0,1,12,6,12,6,12,12,2,1,12,1,0},
  {0,1,1,1,1,1,12,12,12,12,12,12,12,12,12,12,1,0},{0,0,1,1,1,1,13,13,13,13,13,13,13,13,13,1,0},
  {0,0,0,0,0,1,12,1,0,0,0,0,1,12,1,0,0,0},{0,0,0,0,1,1,1,0,0,0,0,0,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_carpet[10][24] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,7},
  {0,0,0,0,0,0,0,0,1,1,1,1,1,15,15,7,15,15,7,15,15,15,1,0},
  {0,0,0,1,1,1,1,1,15,15,7,15,15,15,15,15,15,15,15,1,1,1,7,0},
  {7,1,1,11,11,7,11,11,11,11,11,11,11,11,1,1,1,1,1,0,0,0,0,0},
  {0,1,11,11,5,5,11,11,11,11,1,1,1,1,0,0,0,0,0,0,0,0,0,0},
  {7,1,11,11,11,11,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_palm[22][18] PROGMEM = {
  {0,0,0,0,1,1,1,0,0,0,0,1,1,1,0,0,0,0},{0,0,1,1,12,12,12,1,1,1,1,12,12,12,1,1,0,0},
  {0,1,12,12,13,12,12,12,1,12,12,12,13,12,12,1,0,0},{1,12,13,1,1,12,12,12,12,12,12,12,1,1,13,12,1,0},
  {1,12,1,0,0,1,12,13,12,13,12,1,0,0,1,12,1,0},{0,1,0,1,1,12,12,1,6,6,1,12,12,1,1,0,1,0},
  {0,0,1,12,12,13,1,6,5,6,6,1,13,12,12,1,0,0},{0,1,12,12,1,1,0,1,8,8,1,0,1,1,12,12,1,0},
  {0,1,13,1,0,0,0,1,9,8,1,0,0,0,1,13,1,0},{0,0,1,0,0,0,1,8,8,1,0,0,0,0,0,1,0,0},
  {0,0,0,0,0,0,1,9,8,1,0,0,0,0,0,0,0,0},{0,0,0,0,0,1,8,8,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,1,9,8,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,1,8,8,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,1,9,8,1,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,1,8,8,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,1,9,8,1,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,1,8,8,1,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,1,9,8,1,0,0,0,0,0,0,0,0,0,0,0},{0,0,1,8,9,8,8,1,0,0,0,0,0,0,0,0,0,0},
  {0,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};
// =========================================================================
// БИОМ 6: ПУСТЫНЯ — ПОРЦИЯ 8.3 (ЕДИНАЯ СЦЕНА ПУСТЫНИ И ОАЗИСА)
// =========================================================================
void drawDesertCactusSmall(int x, int y, uint16_t col) {
  spr.fillRect(x - 4, y - 10, 8, 10, col); spr.drawRect(x - 4, y - 10, 8, 10, 0x0841);
  spr.fillRect(x - 8, y - 14, 5, 6, col);  spr.drawRect(x - 8, y - 14, 5, 6, 0x0841);
  spr.fillRect(x + 3, y - 13, 5, 5, col);  spr.drawRect(x + 3, y - 13, 5, 5, 0x0841);
  spr.drawPixel(x - 6, y - 16, 0xFFE0);
  spr.drawPixel(x, y - 6, 0xFFFF);
}

void drawDesertThorn(int x, int y) {
  spr.drawLine(x, y, x - 5, y - 6, 0x7A21);
  spr.drawLine(x, y, x + 5, y - 6, 0x7A21);
  spr.drawLine(x, y, x - 2, y - 8, 0x9B26);
  spr.drawLine(x, y, x + 2, y - 7, 0x9B26);
}

void drawBiome6_Desert(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  drawPostcardSky(dayPhase, isRain, season);

  // Пирамиды со светотенью
  uint16_t pyrL = isNight ? 0x39A3 : 0xE5A5;
  uint16_t pyrD = isNight ? 0x2123 : 0xB3E2;
  drawPixelMountain(62, 94, 66, 136, pyrL, pyrD, pyrL);
  drawPixelMountain(98, 108, 46, 136, pyrL, pyrD, pyrL);

  // Волнистые песчаные барханы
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

  // Пустынная растительность и камни
  uint16_t palmCol = (season == 0) ? 0x4C68 : (season == 1) ? 0x4EC7 : (season == 2) ? 0x2545 : 0x9B82;
  spr.fillRect(16, 134, 6, 30, palmCol); spr.drawRect(16, 134, 6, 30, 0x0841);
  spr.fillRect(10, 144, 6, 4, palmCol); spr.fillRect(10, 137, 4, 8, palmCol);
  spr.fillRect(22, 148, 6, 4, palmCol); spr.fillRect(25, 140, 4, 9, palmCol);
  drawDesertCactusSmall(44, 152, palmCol);
  drawDesertCactusSmall(88, 232, palmCol);
  drawDesertThorn(32, 224);
  drawDesertThorn(118, 154);
  drawDesertThorn(226, 226);
  drawPixelRock(64, 228, 10, 5, false);
  drawPixelRock(132, 234, 12, 5, false);

  // Оазис с чистой водой и двумя финиковыми пальмами
  uint16_t oazCol = isNight ? 0x0969 : 0x1D9B;
  for (int dy = -9; dy <= 9; dy++) {
    int w = (int)(sqrtf(81 - dy * dy) * 3.8f) + ((dy * 5) % 3);
    spr.drawFastHLine(192 - w, 163 + dy, w * 2, oazCol);
    spr.drawPixel(192 - w, 163 + dy, 0x0841);
    spr.drawPixel(192 + w, 163 + dy, 0x0841);
  }
  spr.drawFastHLine(176, 161, 24, isNight ? 0x1A6E : 0x5E7F);
  drawSprite16(&spr_palm[0][0], 18, 22, 164, 142, 2, false, 12, palmCol);
  drawSprite16(&spr_palm[0][0], 18, 22, 218, 144, 2, true, 12, palmCol);
  spr.drawFastVLine(158, 156, 8, 0x1544); spr.fillRect(157, 154, 3, 4, 0x7A21);

  // 4 живых сюжета дня на сухой песчаной тропе
  int stepF = (ms / 240) % 2;
  if (dayPhase == 1) {
    uint32_t tf = ms % 9000;
    if (tf < 7500) drawSprite16(&spr_fennec[0][0], 18, 12, -20 + (int)((tf * 280) / 7500), 196, 2, false);
    uint32_t tg = (ms + 2500) % 8500;
    if (tg < 7000) drawSprite16(&spr_gecko[0][0], 18, 7, 260 - (int)((tg * 280) / 7000), 218, 2, true);
  } else if (dayPhase == 2) {
    uint32_t tc = ms % 14000;
    if (tc < 12000) {
      int cx = -32 + (int)((tc * 350) / 12000);
      drawSprite16(&spr_camel_walk[stepF][0][0], 24, 20, cx, 197, 2, false);
      drawSprite16(&spr_camel_walk[1 - stepF][0][0], 24, 20, cx - 56, 203, 2, false);
    }
  } else if (dayPhase == 3) {
    drawPixelRoof(34, 196, 64, 32, 0xD465, false);
    spr.fillRect(60, 180, 12, 16, 0x4182);
    drawSoftGlow(108, 194, 24, 0xFD20, sandShade);
    drawPixelFireplaceFire(108, 186, ms);
    drawSprite16(&spr_camel_lie[0][0], 24, 13, 142, 193, 2, true);
  } else {
    uint32_t tk = ms % 11000;
    if (tk < 9000) {
      int kx = -32 + (int)((tk * 310) / 9000);
      int ky = 68 + (int)(sinf(ms / 600.0f) * 6);
      drawSoftGlow(kx, ky + 6, 16, 0xFFE0, 0x0821);
      drawSprite16(&spr_carpet[0][0], 24, 10, kx, ky, 2, false);
    }
  }
}

// =========================================================================
// БИОМ 7: МАЯК — ПОРЦИЯ 9.1 (СУХОГРУЗ, ДЕЛЬФИН И ЧАЙКА 16-BIT)
// =========================================================================
const uint8_t spr_ship[12][28] PROGMEM = {
  {0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,1,2,2,2,2,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,1,2,5,5,2,2,2,2,2,2,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,1,2,10,1,10,1,10,2,2,2,2,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0},
  {0,1,1,2,2,2,2,2,2,2,2,2,2,1,5,5,5,1,11,11,11,1,6,1,1,1,0,0},
  {0,1,3,3,3,3,3,3,3,3,3,3,3,1,16,5,5,1,10,11,11,1,7,6,6,6,1,0},
  {1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,7,1},
  {1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,1,0,0},
  {0,1,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,0,0,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_dolphin[11][20] PROGMEM = {
  {0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,1,10,10,10,10,1,1,0,0,0,0,0,0},
  {0,0,0,0,1,1,10,2,2,10,10,10,10,10,1,1,0,0,0,0},
  {0,1,1,1,10,10,10,10,10,10,10,10,10,1,2,10,1,1,1,0},
  {1,11,10,10,10,10,2,2,2,2,2,2,2,10,10,10,10,10,10,1},
  {0,1,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,1,0},
  {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_seagull[2][8][14] PROGMEM = {
  { // 0: Крылья вверх
    {0,1,1,0,0,0,0,0,0,0,0,1,1,0},{1,2,2,1,0,0,0,0,0,0,1,2,2,1},
    {0,1,3,2,1,1,1,1,1,1,2,3,1,0},{0,0,1,2,2,2,2,2,2,2,2,1,6,6},
    {0,0,0,1,3,3,3,3,3,3,1,1,0,0},{0,0,0,0,1,1,1,1,1,1,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  { // 1: Крылья вниз
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,1,1,1,1,1,0,0,0,0},
    {0,0,0,0,1,2,2,2,2,2,1,0,6,6},{0,1,1,1,2,2,2,2,2,2,2,1,1,0},
    {1,2,2,1,0,0,0,0,0,0,1,2,2,1},{0,1,1,0,0,0,0,0,0,0,0,1,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};
// =========================================================================
// БИОМ 7: МАЯК — ПОРЦИЯ 9.2 (ЕДИНАЯ СЦЕНА МАЯКА И ПИРСА)
// =========================================================================
void drawBiome7_Lighthouse(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool beamOn = (isNight || dayPhase == 3 || isRain);
  drawPostcardSky(dayPhase, isRain, season);

  uint16_t seaCol = isNight ? 0x0969 : (season == 0) ? 0x1B94 : (season == 1) ? 0x1D5B : (season == 2) ? 0x1C7B : 0x2B53;
  spr.fillRect(0, 136, 240, 104, seaCol);
  for (int y = 144; y < 235; y += 12) {
    int wave = (int)(sinf(ms / 450.0f + y) * 3);
    spr.drawFastHLine(10 + (y % 28) + wave, y, 44, isNight ? 0x1A6E : 0x6E9C);
  }

  if (dayPhase == 2) {
    uint32_t ts = ms % 12600;
    if (ts < 12000) drawSprite16(&spr_ship[0][0], 28, 12, -35 + (int)((ts * 310) / 12000), 126, 2, false);
  }

  // Скалистый утёс справа со светотенью и прибоем у камней
  uint16_t grassCol = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2545 : 0xC3C2;
  for (int dy = 0; dy < 44; dy++) {
    int x0 = 152 - (dy * 34) / 44 + ((dy * 5) % 4);
    spr.drawFastHLine(x0, 134 + dy, 240 - x0, (dy % 6 < 3) ? 0x6B4D : 0x528A);
    spr.drawPixel(x0, 134 + dy, 0x0841);
  }
  spr.drawLine(162, 144, 152, 162, 0x0841);
  spr.drawLine(184, 148, 176, 170, 0x0841);
  spr.fillRect(148, 130, 92, 6, grassCol); spr.drawRect(148, 130, 92, 6, 0x0841);
  drawPixelRock(114, 182, 16, 7, season == 0);
  spr.drawFastHLine(104, 183, 24, 0xFFFF);
  drawPixelGrassTuft(156, 130, season);
  drawPixelGrassTuft(196, 130, season);

  // Деревянный пирс с причальными тумбами и бочкой
  spr.fillRect(72, 158, 66, 5, 0x7A21); spr.drawRect(72, 158, 66, 5, 0x0841);
  spr.drawFastVLine(80, 163, 18, 0x0841); spr.drawFastVLine(104, 163, 18, 0x0841); spr.drawFastVLine(128, 163, 18, 0x0841);
  spr.fillRect(92, 153, 4, 5, 0x39E7);
  spr.fillRect(118, 150, 7, 8, 0x8A22); spr.drawRect(118, 150, 7, 8, 0x0841);

  // Домик смотрителя маяка
  spr.fillRect(146, 104, 42, 26, 0xDEFB); spr.drawRect(146, 104, 42, 26, 0x0841);
  drawPixelRoof(142, 104, 50, 16, (season == 0) ? 0xFFFF : 0xB800, season == 0);
  if (beamOn) drawSoftGlow(156, 115, 12, 0xFFE0, 0xDEFB);
  spr.fillRect(152, 111, 9, 9, beamOn ? 0xFFE0 : 0x3A6E); spr.drawRect(152, 111, 9, 9, 0x0841);
  spr.fillRect(172, 114, 8, 16, 0x6283);
  drawPixelBush(138, 130, grassCol, season == 0, 0xFFE0);
  for (int fx = 122; fx <= 144; fx += 5) spr.drawFastVLine(fx, 124, 6, 0xFFFF);

  // Полосатый маяк с мягким свечением фонаря
  int mx = 212;
  for (int s = 0; s < 5; s++) {
    int sy = 64 + s * 13, sw = 14 + s * 2;
    spr.fillRect(mx - sw / 2, sy, sw, 13, (s % 2 == 0) ? 0xE041 : 0xFFFF);
    spr.drawRect(mx - sw / 2, sy, sw, 13, 0x0841);
  }
  spr.fillRect(mx - 10, 60, 20, 4, 0x0841);
  if (beamOn) drawSoftGlow(mx, 54, 18, 0xFFE0, 0x1084);
  spr.fillRect(mx - 6, 48, 12, 12, beamOn ? 0xFFE0 : 0x8DFD); spr.drawRect(mx - 6, 48, 12, 12, 0x0841);

  if (beamOn) {
    float ang = sinf(ms / 1500.0f) * 0.45f;
    int bx2 = 10, by2 = 75 + (int)(ang * 90);
    spr.drawLine(mx - 6, 54, bx2, by2 - 12, 0xFFE0);
    spr.drawLine(mx - 6, 54, bx2, by2 + 12, 0xFFE0);
    spr.drawLine(mx - 6, 54, bx2, by2, 0xFFF0);
  }
  drawPixelRoof(mx - 8, 48, 16, 10, (season == 0) ? 0xFFFF : 0xE041, season == 0);

  // Живые сюжеты по времени суток
  int wingF = (ms / 220) % 2;
  int walkF = (ms / 240) % 2;
  if (dayPhase == 1) {
    uint32_t tf = ms % 18000;
    int fx = 78, fy = 140, ff = 0;
    if (tf < 4000) {
      float k = tf / 4000.0f;
      fx = 172 - (int)(k * 94);
      fy = 114 + (int)(k * 26);
      ff = walkF;
    }
    drawSprite16(&spr_person[ff][0][0], 14, 20, fx, fy, 2, true);
    if (tf >= 4000) {
      spr.drawLine(70, 144, 50, 134, 0x7A21);
      spr.drawFastVLine(50, 134, 28, 0xFFFF);
    }
    uint32_t tg = ms % 8200;
    if (tg < 7500) drawSprite16(&spr_seagull[wingF][0][0], 14, 8, 255 - (int)((tg * 280) / 7500), 48, 2, true);
  } else if (dayPhase == 2) {
    drawSprite16(&spr_person[0][0][0], 14, 20, 78, 140, 2, true);
    spr.drawLine(70, 144, 50, 134, 0x7A21);
    spr.drawFastVLine(50, 134, 28, 0xFFFF);

    uint32_t tg = ms % 8600;
    if (tg < 8000) {
      int gx = -20 + (int)((tg * 280) / 8000);
      drawSprite16(&spr_seagull[wingF][0][0], 14, 8, gx, 42, 2, false);
      drawSprite16(&spr_seagull[1 - wingF][0][0], 14, 8, gx - 28, 54, 2, false);
    }
  } else if (dayPhase == 3) {
    uint32_t dt = ms % 8000;
    if (dt < 7500) {
      int dx = 260 - (int)((dt * 290) / 7500);
      int wave = (int)(sinf((dt / 7500.0f) * 12.566f) * 14);
      if (wave > 0) drawSprite16(&spr_dolphin[0][0], 20, 11, dx, 188 - wave, 2, true);
    }
    uint32_t tg = (ms + 2500) % 8500;
    if (tg < 7800) drawSprite16(&spr_seagull[wingF][0][0], 14, 8, -18 + (int)((tg * 270) / 7800), 50, 2, false);
  } else {
    uint32_t tl = ms % 12600;
    if (tl < 12000) {
      int lx = -30 + (int)((tl * 300) / 12000);
      drawSoftGlow(lx + 18, 188, 14, 0xFFE0, seaCol);
      drawSprite16(&spr_fisher_boat[0][0], 26, 15, lx, 187, 2, false);
      spr.fillRect(lx + 16, 185, 5, 5, 0xFFE0);
    }
  }
}

// =========================================================================
// БИОМ 8: ДЕРЕВНЯ — ПОРЦИЯ 10.1 (КОРОВА, ПЁС И НЛО 16-BIT)
// =========================================================================
const uint8_t spr_cow[15][24] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,1,2,2,1,0},
  {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,2,1,2,2,2,2,1,0},
  {0,0,1,2,2,4,4,4,2,2,2,4,4,2,2,2,2,2,2,2,14,14,1,0},
  {0,1,2,2,4,4,4,4,2,2,4,4,4,4,2,2,2,2,2,2,14,1,1,0},
  {1,8,2,2,2,4,4,2,2,2,2,4,4,2,2,2,2,7,1,1,1,0,0,0},
  {1,8,2,2,2,2,2,2,2,2,2,2,2,2,2,2,7,1,0,0,0,0,0,0},
  {0,1,3,2,2,2,2,2,2,14,14,14,2,2,2,2,1,0,0,0,0,0,0,0},
  {0,0,1,3,3,2,2,1,1,14,14,14,1,1,2,2,1,0,0,0,0,0,0,0},
  {0,0,0,1,2,2,1,0,0,1,1,1,0,0,1,2,2,1,0,0,0,0,0,0},
  {0,0,0,1,2,2,1,0,0,0,0,0,0,0,1,2,2,1,0,0,0,0,0,0},
  {0,0,0,1,2,2,1,0,0,0,0,0,0,0,1,2,2,1,0,0,0,0,0,0},
  {0,0,0,1,4,4,1,0,0,0,0,0,0,0,1,4,4,1,0,0,0,0,0,0},
  {0,0,0,1,1,1,1,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_cow_sleep[11][24] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,1,1,2,2,1,0},
  {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,1,0},
  {0,0,1,2,2,4,4,4,2,2,2,4,4,2,2,2,1,2,2,2,14,14,1,0},
  {0,1,2,2,4,4,4,4,2,2,4,4,4,4,2,2,2,2,2,2,14,1,1,0},
  {1,8,2,2,2,4,4,2,2,2,2,4,4,2,2,2,2,7,1,1,1,0,0,0},
  {1,8,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0,0,0,0,0},
  {0,1,3,2,2,2,2,2,2,14,14,14,2,2,2,2,1,0,0,0,0,0,0,0},
  {0,0,1,3,3,3,3,3,3,3,3,3,3,3,3,3,1,0,0,0,0,0,0,0},
  {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_dog[2][12][18] PROGMEM = {
  { // 0: Бежит
    {0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0},{0,0,0,0,0,0,0,0,0,0,1,8,8,1,1,8,8,1},
    {0,0,0,0,0,0,0,0,0,0,1,8,2,1,8,8,8,1},{0,1,1,0,0,0,0,0,0,0,1,8,8,8,8,8,1,1},
    {1,8,8,1,1,1,1,1,1,1,8,8,8,8,8,8,1,0},{0,1,8,8,8,8,8,8,8,8,8,5,5,5,8,1,0,0},
    {0,0,1,8,8,8,8,8,8,8,8,8,8,8,1,0,0,0},{0,0,1,19,8,8,8,8,8,8,8,8,19,1,0,0,0,0},
    {0,0,1,8,1,1,1,1,1,1,1,1,8,1,0,0,0,0},{0,0,1,8,1,0,0,0,0,0,0,1,8,1,0,0,0,0},
    {0,0,1,1,1,0,0,0,0,0,0,1,1,1,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  { // 1: Прыгает и лает
    {0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0},{0,0,0,0,0,0,0,0,0,0,1,8,8,1,1,8,8,1},
    {0,0,0,0,0,0,0,0,0,0,1,8,2,1,8,8,8,1},{1,1,0,0,0,0,0,0,0,0,1,8,8,8,5,5,1,1},
    {1,8,1,1,1,1,1,1,1,1,8,8,8,8,8,8,1,0},{0,1,8,8,8,8,8,8,8,8,8,5,5,5,8,1,0,0},
    {0,0,1,8,8,8,8,8,8,8,8,8,8,8,1,0,0,0},{0,0,1,19,8,8,8,8,8,8,8,8,19,1,0,0,0,0},
    {0,1,8,1,1,1,1,1,1,1,1,0,1,8,1,0,0,0},{1,8,1,0,0,0,0,0,0,0,0,0,0,1,8,1,0,0},
    {1,1,1,0,0,0,0,0,0,0,0,0,0,1,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_ufo_alien[17][26] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,1,10,10,2,2,10,10,10,10,1,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,10,2,10,10,10,10,10,10,10,10,10,10,1,0,0,0,0,0,0},
  {0,0,0,0,0,1,10,2,10,10,12,12,12,12,12,12,10,10,10,10,1,0,0,0,0,0},
  {0,0,0,0,0,1,10,10,10,12,12,1,2,12,12,1,2,12,10,10,1,0,0,0,0,0},
  {0,0,0,0,0,1,10,10,10,12,12,12,12,12,12,12,12,12,10,10,1,0,0,0,0,0},
  {0,0,0,0,1,6,6,6,6,6,12,12,12,12,12,12,6,6,6,6,6,1,0,0,0,0},
  {0,0,1,1,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,1,1,0,0},
  {0,1,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,1,0},
  {1,11,11,5,5,11,11,11,5,5,11,11,11,11,11,5,5,11,11,11,5,5,11,11,11,1},
  {1,4,11,5,5,11,11,11,5,5,11,11,11,11,11,5,5,11,11,11,5,5,11,11,4,1},
  {0,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,1,0},
  {0,0,1,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,1,1,0,0},
  {0,0,0,0,1,1,1,6,6,6,1,1,1,1,1,1,6,6,6,1,1,1,0,0,0,0},
  {0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawUfoAlien(int cx, int cy, int scale, uint32_t ms) {
  bool blink = ((ms / 240) % 2) == 0;
  drawSprite16(&spr_ufo_alien[0][0], 26, 17, cx, cy, scale, false, 5, blink ? 0xE041 : 0xFFE0);
}
// =========================================================================
// БИОМ 8: ДЕРЕВНЯ — ПОРЦИЯ 10.2 (АРХИТЕКТУРА ФЕРМЫ И ОГОРОДА)
// =========================================================================
void drawBiome8_Village(uint8_t hour, uint8_t month, bool isRain, uint32_t ms) {
  uint8_t season = getPostcardSeason(month);
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0), lampsOn = (isNight || dayPhase == 3 || isRain);
  drawPostcardSky(dayPhase, isRain, season);

  // 1. Силосная башня и амбар слева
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

  // 2. Каменная ветряная мельница с крутящимися крыльями
  for (int dy = 0; dy < 68; dy++) {
    int hw = 8 + (dy * 7) / 68;
    spr.drawFastHLine(119 - hw, 76 + dy, hw * 2, (dy % 6 < 3) ? 0xAD55 : 0x9CF3);
    spr.drawPixel(119 - hw, 76 + dy, 0x0841);
    spr.drawPixel(119 + hw, 76 + dy, 0x0841);
  }
  drawPixelRoof(110, 76, 18, 9, roofCol, season == 0);
  spr.fillRect(114, 124, 10, 20, 0x18E3);
  float ang = ms / 900.0f;
  for (int b = 0; b < 4; b++) {
    float a = ang + b * 1.5708f;
    int bx = 119 + (int)(cosf(a) * 32), by = 78 + (int)(sinf(a) * 32);
    spr.drawLine(119, 78, bx, by, 0x0841);
    spr.drawLine(119 + 1, 78, bx + 1, by, 0x8A22);
  }

  // 3. Деревянный домик справа с мягким свечением окон
  spr.fillRect(160, 106, 56, 38, 0x9B26); spr.drawRect(160, 106, 56, 38, 0x0841);
  spr.fillRect(198, 84, 7, 16, 0x632C);
  drawPixelRoof(154, 106, 68, 20, (season == 0) ? 0xFFFF : 0x6283, season == 0);
  spr.fillRect(168, 120, 10, 24, 0x41A1);
  if (lampsOn) {
    drawSoftGlow(189, 121, 12, 0xFFE0, 0x9B26);
    drawSoftGlow(204, 121, 12, 0xFFE0, 0x9B26);
  }
  spr.fillRect(184, 116, 10, 10, lampsOn ? 0xFFE0 : 0x3A6E); spr.drawRect(184, 116, 10, 10, 0x0841);
  spr.fillRect(199, 116, 10, 10, lampsOn ? 0xFFE0 : 0x3A6E); spr.drawRect(199, 116, 10, 10, 0x0841);

  uint16_t tL = (season == 0) ? 0xFFFF : (season == 1) ? 0x6F2A : (season == 2) ? 0x6F2A : 0xFFE0;
  uint16_t tM = (season == 0) ? 0xDEFB : (season == 1) ? 0x2EE6 : (season == 2) ? 0x2EE6 : 0xFD20;
  uint16_t tS = (season == 0) ? 0x7BCF : (season == 1) ? 0x1544 : (season == 2) ? 0x1544 : 0xB300;
  drawPixelTree(228, 144, tL, tM, tS);
  drawPixelBush(6, 144, tM, season == 0, 0xFFE0);

  // Луг с дизерингом, огород и подсолнухи
  uint16_t grassC1 = (season == 0) ? 0xFFFF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2D85 : 0xC3C2;
  uint16_t grassC2 = (season == 0) ? 0xDEFB : (season == 1) ? 0x4EC7 : (season == 2) ? 0x1544 : 0x9B26;
  fillDitherRect(0, 144, 240, 22, grassC1, grassC2, 2);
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
        spr.fillRect(gx + 3, 155, 6, 5, 0xFD20); spr.drawRect(gx + 3, 155, 6, 5, 0x0841);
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

  fillDitherRect(0, 166, 240, 74, 0x6A22, 0x5A23, 2);
  for (int i = 0; i < 36; i++) spr.fillRect((i * 37) % 234, 172 + (i * 19) % 62, 5, 4, 0x528A);

  // Собачья будка на переднем плане
  spr.fillRect(128, 136, 26, 24, 0xB307); spr.drawRect(128, 136, 26, 24, 0x0841);
  spr.drawFastVLine(134, 137, 22, 0x7A21);
  spr.drawFastVLine(148, 137, 22, 0x7A21);
  drawPixelRoof(125, 136, 32, 10, (season == 0) ? 0xFFFF : 0xD000, season == 0);
  spr.fillRect(135, 144, 12, 15, 0x1082); spr.drawRect(135, 144, 12, 15, 0x0841);

  // 4 живых сценария по времени суток на едином фермерском дворе
  int stepF = (ms / 200) % 2;
  if (dayPhase == 1) {
    // УТРО: пёс бегает по двору, а корова пасётся рядом
    int dogX = 104 + (int)(sinf(ms / 1800.0f) * 24);
    drawSprite16(&spr_dog[stepF][0][0], 18, 12, dogX, 179, 2, cosf(ms / 1800.0f) < 0);
    drawSprite16(&spr_cow[0][0], 24, 15, 182, 177, 2, true);
  } else if (dayPhase == 2) {
    // ДЕНЬ: похищение коровы НЛО под лай собаки
    uint32_t tc = ms % 10500;
    int cowX = 182, cowY = 177;
    bool cowVisible = true;
    int ufoX = -40, ufoY = 54;
    bool beam = false;
    bool dogBark = false;

    if (tc < 1800) {
    } else if (tc < 3800) {
      float k = (tc - 1800) / 2000.0f;
      ufoX = -30 + (int)(k * (cowX + 30));
      dogBark = true;
    } else if (tc < 7300) {
      ufoX = cowX; beam = true; dogBark = true;
      float k = (tc - 3800) / 3500.0f;
      cowY = 177 - (int)(k * 108);
      if (cowY < 76) cowVisible = false;
    } else {
      float k = (tc - 7300) / 3200.0f;
      ufoX = cowX + (int)(k * 110);
      cowVisible = false; dogBark = true;
    }

    int dogX = dogBark ? (134 + (int)(sinf(ms / 120.0f) * 4)) : 112;
    int dogJump = dogBark ? abs((int)(sinf(ms / 110.0f) * 5)) : 0;
    drawSprite16(&spr_dog[dogBark ? stepF : 0][0][0], 18, 12, dogX, 179 - dogJump, 2, false);
    if (dogBark && ((ms / 180) % 2 == 0)) {
      spr.drawLine(dogX + 20, 167 - dogJump, dogX + 26, 163 - dogJump, 0xFFFF);
      spr.drawLine(dogX + 21, 172 - dogJump, dogX + 27, 172 - dogJump, 0xFFE0);
    }
    if (beam) {
      for (int dy = 0; dy < 118; dy += 2) spr.drawFastHLine(ufoX - 4 - dy / 6, ufoY + 12 + dy, 8 + dy / 3, 0x2EE6);
    }
    if (cowVisible) drawSprite16(&spr_cow[0][0], 24, 15, cowX, cowY, 2, true);
    if (ufoX > -35 && ufoX < 280) drawUfoAlien(ufoX, ufoY + (int)(sinf(ms / 300.0f) * 3), 2, ms);
  } else if (dayPhase == 3) {
    // ВЕЧЕР: прилетает НЛО, возвращает корову на двор и улетает
    uint32_t te = ms % 10500;
    int cowX = 182, cowY = 72;
    bool cowVisible = false;
    int ufoX = -40, ufoY = 54;
    bool beam = false;

    if (te < 2400) {
      float k = te / 2400.0f;
      ufoX = 270 - (int)(k * (270 - cowX));
    } else if (te < 6000) {
      ufoX = cowX; beam = true; cowVisible = true;
      float k = (te - 2400) / 3600.0f;
      cowY = 74 + (int)(k * 103);
    } else if (te < 8500) {
      float k = (te - 6000) / 2500.0f;
      ufoX = cowX - (int)(k * 220);
      cowVisible = true; cowY = 177;
    } else {
      cowVisible = true; cowY = 177;
    }

    int dogX = 116 + (int)(sinf(ms / 1500.0f) * 16);
    drawSprite16(&spr_dog[stepF][0][0], 18, 12, dogX, 179, 2, cosf(ms / 1500.0f) < 0);
    if (beam) {
      for (int dy = 0; dy < 118; dy += 2) spr.drawFastHLine(ufoX - 4 - dy / 6, ufoY + 12 + dy, 8 + dy / 3, 0x5E7F);
    }
    if (cowVisible) drawSprite16(&spr_cow[0][0], 24, 15, cowX, cowY, 2, true);
    if (ufoX > -35 && ufoX < 280) drawUfoAlien(ufoX, ufoY + (int)(sinf(ms / 300.0f) * 3), 2, ms);
  } else {
    // НОЧЬ: пёс спит в будке, а корова отдыхает у стога сена
    spr.fillRect(136, 148, 10, 10, 0xFD20);
    spr.fillRect(136, 146, 3, 3, 0x7A21);
    spr.fillRect(143, 146, 3, 3, 0x7A21);
    spr.drawFastHLine(137, 151, 2, 0x0841);
    spr.drawFastHLine(142, 151, 2, 0x0841);
    spr.fillRect(140, 153, 2, 2, 0x0841);
    spr.fillRect(136, 158, 4, 2, 0xFDE8); spr.drawRect(136, 158, 4, 2, 0x0841);
    spr.fillRect(142, 158, 4, 2, 0xFDE8); spr.drawRect(142, 158, 4, 2, 0x0841);

    int zOff = (ms / 350) % 8;
    spr.drawFastHLine(148, 124 - zOff, 4, 0x5E7F);
    spr.drawLine(151, 124 - zOff, 148, 127 - zOff, 0x5E7F);
    spr.drawFastHLine(148, 127 - zOff, 4, 0x5E7F);

    drawSprite16(&spr_cow_sleep[0][0], 24, 11, 92, 141, 2, false);
  }
}

// =========================================================================
// БИОМ 9: ЛЕСНАЯ ПОЛЯНА — ПОРЦИЯ 11.1 (ОЛЕНЁНОК И ЛИСА 16-BIT)
// =========================================================================
const uint8_t spr_deer[17][20] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,1,8,8,1,1,8,8,1,0},
  {0,0,0,0,0,0,0,0,0,0,0,1,8,14,8,8,14,8,1,0},{0,0,0,0,0,0,0,0,0,0,0,1,8,2,1,8,8,8,1,0},
  {0,0,0,0,0,0,0,0,0,0,0,1,8,8,8,8,8,1,0,0},{0,0,1,1,1,1,1,1,1,1,1,1,8,8,1,1,0,0,0,0},
  {0,1,8,8,2,8,8,2,8,8,8,8,8,1,0,0,0,0,0,0},{1,8,8,8,8,2,8,8,2,8,8,8,8,1,0,0,0,0,0,0},
  {1,2,8,8,8,8,8,8,8,8,8,8,8,1,0,0,0,0,0,0},{0,1,19,8,8,8,8,8,8,8,8,19,1,0,0,0,0,0,0,0},
  {0,0,1,19,19,1,1,1,1,1,1,19,1,0,0,0,0,0,0,0},{0,0,1,8,1,0,0,0,0,0,1,8,1,0,0,0,0,0,0,0},
  {0,0,1,8,1,0,0,0,0,0,1,8,1,0,0,0,0,0,0,0},{0,0,1,8,1,0,0,0,0,0,1,8,1,0,0,0,0,0,0,0},
  {0,0,1,4,1,0,0,0,0,0,1,4,1,0,0,0,0,0,0,0},{0,0,1,1,1,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_fox_sit[16][16] PROGMEM = {
  {0,1,1,0,0,0,0,0,0,1,1,0,0,0,0,0},{1,6,14,1,0,0,0,0,1,14,6,1,0,0,0,0},
  {1,6,6,6,1,1,1,1,6,6,6,1,0,0,0,0},{1,6,6,6,6,6,6,6,6,6,6,1,0,0,0,0},
  {1,6,6,1,2,6,6,1,2,6,6,1,0,0,0,0},{1,2,2,6,6,6,6,6,6,2,2,1,0,0,0,0},
  {0,1,1,2,2,1,1,2,2,1,1,0,0,0,0,0},{0,0,1,2,2,2,2,2,2,1,0,0,0,0,0,0},
  {0,1,6,6,2,2,2,2,6,6,1,0,0,0,1,1},{1,6,6,6,2,2,2,2,6,6,6,1,0,1,6,2},
  {1,17,6,6,2,2,2,2,6,6,17,1,1,6,6,2},{1,17,6,6,2,2,2,2,6,6,6,6,6,6,2,1},
  {1,6,6,6,2,2,2,2,6,6,6,6,6,2,2,1},{0,1,4,4,1,1,1,1,4,4,1,1,1,1,1,0},
  {0,1,1,1,0,0,0,0,1,1,1,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_fox_sleep[9][18] PROGMEM = {
  {0,0,1,1,0,0,0,1,1,0,0,0,0,0,0,0,0,0},{0,1,6,14,1,1,1,14,6,1,1,1,1,1,1,0,0,0},
  {1,6,6,6,6,6,6,6,6,6,6,6,6,6,6,1,0,0},{1,6,1,1,6,6,1,1,6,6,6,6,6,6,6,6,1,0},
  {1,2,2,2,2,2,2,6,6,6,6,6,6,6,2,2,2,1},{0,1,1,1,1,1,6,6,6,6,6,6,6,2,2,2,2,1},
  {0,0,1,17,17,17,17,17,17,17,17,17,2,2,2,1,0,0},{0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};
// =========================================================================
// БИОМ 9: ЛЕСНАЯ ПОЛЯНА — ПОРЦИЯ 11.2 (ЗАЙЧИК, ЁЖИК И ОПУШКА)
// =========================================================================
const uint8_t spr_bunny[13][12] PROGMEM = {
  {0,0,0,0,0,1,1,0,1,1,0,0},{0,0,0,0,0,1,14,1,14,1,0,0},{0,0,0,0,0,1,14,1,14,1,0,0},
  {0,0,0,0,0,1,2,2,2,1,0,0},{0,0,0,0,1,2,2,1,2,14,1,0},{0,1,1,1,1,2,2,2,2,2,1,0},
  {1,2,2,2,2,2,2,2,2,2,1,0},{1,2,2,2,2,2,2,2,2,1,0,0},{0,1,3,2,2,2,2,2,2,1,0,0},
  {0,0,1,3,3,2,2,2,2,1,0,0},{0,0,0,1,2,2,1,2,2,1,0,0},{0,0,0,1,1,1,1,1,1,1,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_hedgehog[9][13] PROGMEM = {
  {0,0,0,0,1,1,1,1,1,0,0,0,0},{0,0,0,1,4,3,4,3,4,1,0,0,0},{0,0,1,4,3,4,3,4,3,4,1,0,0},
  {0,1,4,3,4,3,4,3,4,9,9,1,0},{1,4,3,4,3,4,3,4,9,1,9,9,1},{1,4,4,4,4,4,4,4,9,9,9,1,0},
  {0,1,1,1,1,1,1,1,1,1,1,0,0},{0,0,0,1,9,1,0,0,1,9,1,0,0},{0,0,0,1,1,1,0,0,1,1,1,0,0}
};

const uint8_t spr_cattail[10][6] PROGMEM = {
  {0,1,1,0,0,0},{1,8,8,1,0,0},{1,8,8,1,1,1},{1,8,8,1,8,8},
  {0,1,1,1,8,8},{0,1,12,1,8,8},{0,1,12,1,1,1},{0,1,12,1,12,1},
  {0,1,12,1,12,1},{0,1,12,1,12,1}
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
  uint16_t leafL   = (season == 0) ? 0xFFFF : (season == 1) ? 0xFDDC : (season == 2) ? 0x6F2A : 0xFFE0;
  uint16_t leafM   = (season == 0) ? 0xDEFB : (season == 1) ? 0xFB38 : (season == 2) ? 0x2EE6 : 0xFD20;
  uint16_t leafS   = (season == 0) ? 0x7BCF : (season == 1) ? 0xE041 : (season == 2) ? 0x1544 : 0xB300;

  drawPixelPineTree(14, 138, 42, pineCol, season == 0);
  drawPixelTree(36, 138, leafL, leafM, leafS);
  drawPixelPineTree(60, 136, 36, pineCol, season == 0);
  drawPixelTree(82, 136, leafL, leafM, leafS);

  drawPixelTree(158, 136, leafL, leafM, leafS);
  drawPixelPineTree(180, 136, 36, pineCol, season == 0);
  drawPixelTree(204, 138, leafL, leafM, leafS);
  drawPixelPineTree(226, 138, 42, pineCol, season == 0);

  uint16_t meadowC1 = (season == 0) ? 0xEFDF : (season == 1) ? 0x5E68 : (season == 2) ? 0x2545 : 0xB382;
  uint16_t meadowC2 = (season == 0) ? 0xDEFB : (season == 1) ? 0x4EC7 : (season == 2) ? 0x1544 : 0x9B26;
  fillDitherRect(0, 134, 240, 106, meadowC1, meadowC2, 2);

  drawPixelBush(16, 144, leafM, season == 0, 0xFFE0);
  drawPixelBush(48, 142, pineCol, season == 0, 0);
  drawPixelBush(76, 140, leafM, season == 0, 0xFB38);
  drawPixelBush(164, 140, leafM, season == 0, 0xFFE0);
  drawPixelBush(192, 142, pineCol, season == 0, 0);
  drawPixelBush(224, 144, leafM, season == 0, 0xFB38);
  drawPixelBush(18, 182, leafM, season == 0, 0xFFE0);
  drawPixelBush(222, 198, leafM, season == 0, 0xFB38);
  // Валуны, пень, грибы и трава на поляне
  drawPixelRock(36, 166, 18, 7, season == 0);
  drawPixelRock(54, 168, 12, 5, season == 0);
  drawPixelStump(28, 196, season == 0);
  if (season != 0) {
    drawPixelMushroom(40, 196, true);
    drawPixelMushroom(48, 198, false);
    drawPixelMushroom(198, 212, true);
  }
  for (int gx = 30; gx <= 214; gx += 28) {
    drawPixelGrassTuft(gx, 222 + (gx % 12), season);
    drawPixelGrassTuft(gx + 10, 152 + (gx % 8), season);
  }

  // Лесное озеро с камышами
  uint16_t pondC = isNight ? 0x0969 : 0x2C7A;
  for (int dy = -11; dy <= 11; dy++) {
    int w = (int)(sqrtf(121 - dy * dy) * 3.1f) + ((dy * 5) % 4);
    spr.drawFastHLine(184 - w, 162 + dy, w * 2, pondC);
    spr.drawPixel(184 - w, 162 + dy, 0x0841);
    spr.drawPixel(184 + w, 162 + dy, 0x0841);
  }
  spr.drawFastHLine(170, 160, 22, 0x5E7F);
  spr.drawFastHLine(176, 166, 18, 0x5E7F);
  drawSprite16(&spr_cattail[0][0], 6, 10, 216, 154, 2, false);

  uint32_t tb = ms % 14000;
  if (tb < 7000 && !isNight) {
    int bx = -16 + (int)((tb * 270) / 7000);
    drawSprite16(&spr_bird[0][0], 11, 8, bx, 38 + (int)(sinf(ms / 400.0f) * 3), 2, false);
  }

  // Кострище с мягким тёплым свечением вечером
  drawSprite16(&spr_campfire[0][0], 12, 6, 120, 190, 2, false);
  if (dayPhase == 3) {
    drawSoftGlow(120, 182, 26, 0xFD20, meadowC1);
    drawPixelFireplaceFire(120, 172, ms);
  } else if (dayPhase == 0) {
    spr.fillRect(116, 187, 3, 3, 0xE041);
    spr.fillRect(122, 188, 3, 3, 0xFD20);
  }

  // Крупные лесные обитатели (scale = 3) по времени суток
  if (dayPhase == 1) {
    drawSprite16(&spr_deer[0][0], 20, 17, 146, 141, 3, false);
  } else if (dayPhase == 2) {
    drawSprite16(&spr_fox_sit[0][0], 16, 16, 44, 129, 3, false);
    drawSprite16(&spr_bunny[0][0], 12, 13, 112, 155, 3, false);
    int hx = 148 + (int)(sinf(ms / 1800.0f) * 16);
    drawSprite16(&spr_hedgehog[0][0], 13, 9, hx, 201, 3, cosf(ms / 1800.0f) < 0);
  } else if (dayPhase == 3) {
    drawSprite16(&spr_fox_sit[0][0], 16, 16, 80, 173, 3, false);
    drawSprite16(&spr_bunny[0][0], 12, 13, 156, 175, 3, true);
    drawSprite16(&spr_hedgehog[0][0], 13, 9, 100, 203, 3, false);
  } else {
    drawSprite16(&spr_fox_sleep[0][0], 18, 9, 82, 181, 3, false);
    drawSprite16(&spr_bunny[0][0], 12, 13, 154, 177, 3, true);
    drawSprite16(&spr_hedgehog[0][0], 13, 9, 118, 205, 3, false);
    for (int i = 0; i < 7; i++) {
      int fx = 40 + ((i * 31 + (int)(sinf(ms / 800.0f + i) * 12)) % 160);
      int fy = 90 + ((i * 23) % 70);
      drawSoftGlow(fx, fy, 4, 0xFFE0, meadowC1);
      spr.drawPixel(fx, fy, 0xFFFF);
    }
  }
}

// =========================================================================
// БИОМ 10: КОСМОС — ПОРЦИЯ 12.1 (КОСМОНАВТ И ПЛАНЕТЫ 16-BIT)
// =========================================================================
const uint8_t spr_astronaut[20][16] PROGMEM = {
  {0,0,0,0,0,1,1,1,1,1,0,0,1,1,1,0},
  {0,0,0,0,1,2,2,2,2,2,1,1,2,2,1,0},
  {0,0,0,1,2,10,2,10,10,2,1,2,2,1,0,0},
  {0,0,0,1,2,10,10,10,10,2,1,2,1,0,0,0},
  {0,0,0,1,2,10,10,10,10,2,1,2,1,0,0,0},
  {0,0,0,1,2,2,2,2,2,2,1,2,1,0,0,0},
  {0,1,1,1,1,1,1,1,1,1,1,2,1,0,0,0},
  {1,3,3,3,1,2,5,2,11,2,2,1,0,0,0,0},
  {1,3,3,3,1,2,2,2,2,2,2,1,0,0,0,0},
  {1,3,3,3,1,2,3,3,3,2,2,1,0,0,0,0},
  {0,1,1,1,1,2,2,2,2,2,2,1,0,0,0,0},
  {0,0,0,1,2,2,2,2,2,2,2,1,0,0,0,0},
  {0,0,0,1,3,2,2,2,2,2,3,1,0,0,0,0},
  {0,0,0,0,1,2,2,1,2,2,1,0,0,0,0,0},
  {0,0,0,0,1,2,2,1,2,2,1,0,0,0,0,0},
  {0,0,0,0,1,2,2,1,2,2,1,0,0,0,0,0},
  {0,0,0,0,1,3,3,1,3,3,1,0,0,0,0,0},
  {0,0,0,1,3,3,3,1,3,3,3,1,0,0,0,0},
  {0,0,0,1,1,1,1,1,1,1,1,1,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawSpacePlanet(int cx, int cy, uint8_t kind) {
  int r = 17;
  uint16_t cMain = 0xFDE8, cBand = 0xFD20, cSpot = 0xFFFF, cGlow = 0xFD20;
  if (kind == 1)      { cMain = 0x1B5B; cBand = 0x2EE6; cSpot = 0xFFFF; cGlow = 0x5E7F; }
  else if (kind == 2) { cMain = 0xD242; cBand = 0x8A22; cSpot = 0xFFFF; cGlow = 0xE041; }
  else if (kind == 3) { cMain = 0xE5A5; cBand = 0x9B26; cSpot = 0xE041; cGlow = 0xFFE0; }

  drawSoftGlow(cx, cy, r + 6, cGlow, 0x0000);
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
    for (int dx = -32; dx <= 32; dx++) {
      int ry = (int)(sqrtf(max(0.0f, 1.0f - (dx * dx) / 1024.0f)) * 5.0f);
      if (abs(dx) > r - 2 || ry > 0) {
        spr.drawPixel(cx + dx, cy + ry, 0xFFE0);
        spr.drawPixel(cx + dx, cy + ry + 1, 0xFD20);
      }
    }
  }
}
// =========================================================================
// БИОМ 10: КОСМОС — ПОРЦИЯ 12.2 (СТАНЦИЯ И СЦЕНА ПЛАНЕТЫ)
// =========================================================================
void drawSpaceStation(int x0, int baseY, bool lightsOn) {
  spr.fillRect(x0, baseY - 22, 54, 22, 0xAD55); spr.drawRect(x0, baseY - 22, 54, 22, 0x0841);
  spr.fillRect(x0 + 6, baseY - 28, 42, 6, 0xDEFB); spr.drawRect(x0 + 6, baseY - 28, 42, 6, 0x0841);
  // Солнечная панель сверху
  spr.drawFastVLine(x0 + 27, baseY - 38, 10, 0x0841);
  spr.fillRect(x0 + 6, baseY - 44, 42, 6, 0x1B5B); spr.drawRect(x0 + 6, baseY - 44, 42, 6, 0x0841);
  spr.drawFastHLine(x0 + 7, baseY - 41, 40, 0x5E7F);
  // Шлюзовая дверь
  spr.fillRect(x0 + 6, baseY - 16, 10, 16, 0x39E7); spr.drawRect(x0 + 6, baseY - 16, 10, 16, 0x0841);
  // Иллюминаторы станции с мягким свечением
  uint16_t portCol = lightsOn ? 0xFFE0 : 0x2965;
  for (int i = 0; i < 3; i++) {
    int px = x0 + 21 + i * 10;
    if (lightsOn) drawSoftGlow(px + 3, baseY - 12, 8, 0xFFE0, 0xAD55);
    spr.fillRect(px, baseY - 15, 7, 7, 0x0841);
    spr.fillRect(px + 1, baseY - 14, 5, 5, portCol);
  }
}

void drawBiome10_Space(uint8_t hour, uint32_t ms) {
  uint8_t dayPhase = getPostcardDayPhase(hour);
  bool isNight = (dayPhase == 0);
  bool lightsOn = (isNight || dayPhase == 3);

  spr.fillScreen(0x0000);
  for (int i = 0; i < 46; i++) {
    int sx = (i * 59 + 13) % 236 + 2;
    int sy = (i * 37 + 19) % 176 + 4;
    uint16_t sc = ((ms / 300 + i) % 4 == 0) ? 0xFFE0 : (i % 5 == 0) ? 0x5E7F : 0xFFFF;
    spr.drawPixel(sx, sy, sc);
  }

  // На небе сменяются 4 планеты по времени суток
  uint8_t planetKind = (dayPhase == 1) ? 0 : (dayPhase == 2) ? 1 : (dayPhase == 3) ? 2 : 3;
  drawSpacePlanet(52, 48, planetKind);

  // Поверхность планеты с фактурным дизерингом
  uint16_t surfMain = (dayPhase == 1) ? 0xC444 : (dayPhase == 2) ? 0x9CF3 : (dayPhase == 3) ? 0x9B26 : 0x39E7;
  uint16_t surfRim  = (dayPhase == 1) ? 0xFDE8 : (dayPhase == 2) ? 0xDEFB : (dayPhase == 3) ? 0xFD20 : 0x6B4D;
  fillDitherRect(0, 184, 240, 56, surfMain, blend565(65, surfMain, 0x0841), 2);
  spr.drawFastHLine(0, 184, 240, surfRim);
  spr.drawFastHLine(0, 185, 240, 0x0841);

  drawPixelRock(22, 198, 22, 8, false);
  drawPixelRock(138, 212, 18, 6, false);
  drawPixelRock(48, 226, 26, 7, false);
  for (int k = 0; k < 18; k++) {
    int kx = (k * 41 + 9) % 232 + 4;
    int ky = 190 + (k * 17) % 44;
    spr.fillRect(kx, ky, 3, 2, surfRim);
    spr.drawPixel(kx, ky + 2, 0x0841);
  }

  drawSpaceStation(178, 184, lightsOn);

  // Космонавт плавно подпрыгивает в низкой гравитации с лёгкой пылью у ботинок
  int hop = max(0, (int)(sinf(ms / 650.0f) * 7.0f));
  if (hop == 0) {
    spr.drawFastHLine(72, 186, 6, surfRim);
    spr.drawFastHLine(90, 186, 6, surfRim);
  }
  drawSprite16(&spr_astronaut[0][0], 16, 20, 84, 166 - hop, 2, false);

  // Развевающийся флаг на флагштоке
  spr.drawFastVLine(108, 148, 36, 0xDEFB);
  int wave = (int)(sinf(ms / 260.0f) * 2);
  spr.fillRect(109, 148 + wave, 16, 3, 0xFFFF);
  spr.fillRect(109, 151 + wave, 16, 3, 0x001F);
  spr.fillRect(109, 154 + wave, 16, 3, 0xF800);
  spr.drawRect(109, 148 + wave, 16, 9, 0x0841);

  // Сквозной пролёт НЛО с пришельцем
  uint32_t tu = ms % 9000;
  if (tu < 7500) {
    int ux = -32 + (int)((tu * 310) / 7500);
    int uy = 96 + (int)(sinf(ms / 600.0f) * 12);
    drawUfoAlien(ux, uy, 2, ms);
  }
}

// =========================================================================
// ПРАЗДНИЧНЫЕ ОТКРЫТКИ — ПОРЦИЯ 13.1 (СПРАЙТЫ НОВОГО ГОДА И РОЖДЕСТВА)
// =========================================================================
const uint8_t spr_xmas_tree[25][20] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,1,7,7,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,1,7,2,7,7,1,1,0,0,0,0,0,0},{0,0,0,0,0,0,0,1,7,7,7,7,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,1,12,13,1,1,0,0,0,0,0,0,0},{0,0,0,0,0,0,1,12,12,12,13,13,13,1,0,0,0,0,0,0},
  {0,0,0,0,0,1,12,5,12,12,12,10,13,13,1,0,0,0,0,0},{0,0,0,0,1,2,2,12,12,7,12,13,2,2,13,1,0,0,0,0},
  {0,0,0,0,0,1,1,12,12,12,13,13,1,1,0,0,0,0,0,0},{0,0,0,0,1,12,12,12,14,12,13,5,13,13,13,1,0,0,0,0},
  {0,0,0,1,12,12,12,12,12,12,13,13,13,13,13,13,1,0,0,0},{0,0,1,2,2,12,10,12,12,12,7,13,13,5,2,2,13,1,0,0},
  {0,0,0,1,1,12,12,12,12,12,13,13,13,13,13,1,1,0,0,0},{0,0,0,1,12,12,5,12,12,12,13,13,14,13,13,13,1,0,0,0},
  {0,0,1,12,12,12,12,12,7,12,13,13,13,13,13,13,13,1,0,0,0},{0,1,2,2,12,12,12,12,12,12,10,13,13,13,13,2,2,13,1,0},
  {0,0,1,1,12,12,12,12,12,12,13,13,13,13,13,1,1,0,0,0},{0,0,1,12,12,10,12,12,5,12,13,7,13,13,5,13,13,1,0,0},
  {0,1,12,12,12,12,12,12,12,12,13,13,13,13,13,13,13,13,1,0},{1,2,2,12,12,12,14,12,12,12,13,13,10,13,13,13,2,2,13,1},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},{0,0,0,0,0,0,0,1,8,8,19,19,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,8,8,19,19,1,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_snowman[18][13] PROGMEM = {
  {0,0,0,0,1,1,1,1,1,0,0,0,0},{0,0,0,0,1,5,16,5,1,0,0,0,0},{0,0,0,1,1,1,1,1,1,1,0,0,0},
  {0,0,0,1,2,2,2,3,2,1,0,0,0},{0,0,0,1,2,1,2,1,2,1,0,0,0},{0,0,0,1,2,2,6,6,6,1,0,0,0},
  {0,0,0,0,1,5,7,5,1,0,0,0,0},{0,0,1,1,2,2,2,3,2,1,1,0,0},{0,1,2,2,2,2,1,2,3,3,2,1,0},
  {0,1,2,2,2,2,2,2,3,3,2,1,0},{0,0,1,2,2,2,1,2,3,2,1,0,0},{0,1,2,2,2,2,2,2,3,3,2,1,0},
  {1,2,2,2,2,2,2,2,3,3,3,2,1},{1,2,2,2,2,2,2,2,3,3,3,2,1},{1,3,2,2,2,2,2,2,3,3,3,3,1},
  {0,1,3,3,3,3,3,3,3,3,3,1,0},{0,0,1,1,1,1,1,1,1,1,1,0,0},{0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_santa_sleigh[11][28] PROGMEM = {
  {0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,0},
  {0,0,0,1,5,5,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,8,1,8,1,0},
  {0,0,0,1,18,1,18,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,8,8,8,5,1},
  {0,1,0,1,5,5,5,1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,8,8,8,1,1,0},
  {1,5,1,1,5,5,5,1,1,1,7,7,7,7,7,8,8,8,8,8,8,8,8,8,1,0,0,0},
  {1,5,5,5,5,5,5,5,5,5,1,0,0,0,1,8,8,8,8,8,8,8,8,1,0,0,0,0},
  {0,1,16,5,5,5,5,5,5,1,0,0,0,0,1,8,1,0,0,0,0,1,8,1,0,0,0,0},
  {0,0,1,1,1,1,1,1,1,0,0,0,0,1,8,1,0,0,0,0,0,0,1,8,1,0,0,0},
  {1,7,7,7,7,7,7,7,7,7,1,0,0,1,1,0,0,0,0,0,0,0,0,1,1,0,0,0},
  {0,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

const uint8_t spr_sheep[9][12] PROGMEM = {
  {0,0,1,1,1,1,1,1,0,0,0,0},{0,1,2,2,2,2,2,2,1,1,1,0},{1,2,2,2,2,2,2,2,1,4,4,1},
  {1,3,2,2,2,2,2,2,1,4,1,1},{0,1,3,3,2,2,2,2,1,1,0,0},{0,0,1,1,1,1,1,1,0,0,0,0},
  {0,0,1,4,1,0,1,4,1,0,0,0},{0,0,1,1,1,0,1,1,1,0,0,0},{0,0,0,0,0,0,0,0,0,0,0,0}
};

void drawGiftBox(int x, int y, int w, int h, uint16_t boxCol, uint16_t ribCol) {
  spr.fillRect(x, y, w, h, boxCol);
  spr.drawFastHLine(x + 1, y + h - 2, w - 2, blend565(90, boxCol, 0x0841));
  spr.drawRect(x, y, w, h, 0x0841);
  spr.fillRect(x + w / 2 - 1, y + 1, 2, h - 2, ribCol);
  spr.fillRect(x + 1, y + h / 2 - 1, w - 2, 2, ribCol);
  spr.drawPixel(x + w / 2 - 2, y - 1, ribCol);
  spr.drawPixel(x + w / 2 + 1, y - 1, ribCol);
}
// =========================================================================
// ПРАЗДНИЧНЫЕ ОТКРЫТКИ — ПОРЦИЯ 13.2 (НОВЫЙ ГОД И РОЖДЕСТВО)
// =========================================================================
void drawHoliday1_NewYear(uint32_t ms) {
  for (int y = 0; y < 140; y++) spr.drawFastHLine(0, y, 240, blend565((y * 255) / 140, 0x298B, 0x0843));
  for (int i = 0; i < 26; i++) spr.drawPixel((i * 47 + 9) % 236, (i * 23 + 7) % 96, ((ms / 300 + i) % 3 == 0) ? 0xFFE0 : 0xFFFF);

  // Рельефные сугробы и поляна подарков
  spr.fillRect(116, 118, 124, 122, 0xDEFB); spr.drawRect(116, 118, 124, 122, 0x0841);
  spr.fillRect(82, 154, 158, 86, 0xFFFF);  spr.drawRect(82, 154, 158, 86, 0x0841);
  spr.fillRect(0, 198, 240, 42, 0xFFFF);
  drawPixelRock(146, 198, 16, 5, true);

  // Красный праздничный подиум слева
  spr.fillRect(10, 186, 98, 20, 0xB800); spr.drawRect(10, 186, 98, 20, 0x0841);
  spr.drawFastHLine(11, 187, 96, 0xFFE0);
  for (int gx = 18; gx <= 96; gx += 16) {
    spr.fillRect(gx - 3, 192, 7, 7, 0x1C84);
    spr.fillRect(gx - 1, 194, 3, 3, 0xE041);
  }

  // Нарядная ёлка со звездой и подарками
  bool blink = ((ms / 350) % 2) == 0;
  drawSoftGlow(58, 112, 14, 0xFFE0, 0x18E4);
  drawSprite16(&spr_xmas_tree[0][0], 20, 25, 58, 148, 3, false, 5, blink ? 0xE041 : 0xFFE0);
  drawGiftBox(16, 172, 14, 14, 0x2545, 0xFFE0);
  drawGiftBox(84, 174, 16, 12, 0xE041, 0xFFE0);

  // Пряничный домик на холме со светом в окнах
  spr.fillRect(156, 76, 56, 44, 0xB800); spr.drawRect(156, 76, 56, 44, 0x0841);
  spr.fillRect(196, 54, 7, 16, 0x7A21); spr.drawRect(196, 54, 7, 16, 0x0841);
  int smY = 48 - ((ms / 180) % 12);
  spr.fillRect(198, smY, 4, 4, 0xDEFB); spr.fillRect(200, smY - 6, 5, 4, 0xFFFF);
  drawPixelRoof(148, 76, 72, 24, 0xFFFF, true);
  spr.fillRect(178, 92, 12, 28, 0x5A23); spr.drawRect(178, 92, 12, 28, 0x0841);
  drawSoftGlow(167, 98, 11, 0xFFE0, 0xB800);
  drawSoftGlow(201, 98, 11, 0xFFE0, 0xB800);
  spr.fillRect(162, 92, 10, 12, 0xFFE0); spr.drawRect(162, 92, 10, 12, 0x0841);
  spr.fillRect(196, 92, 10, 12, 0xFFE0); spr.drawRect(196, 92, 10, 12, 0x0841);

  // Снеговик и гора подарков справа
  drawSprite16(&spr_snowman[0][0], 13, 18, 128, 180, 2, false);
  drawGiftBox(162, 186, 16, 12, 0xE041, 0xFFE0);
  drawGiftBox(180, 184, 18, 14, 0x1B5B, 0xFFFF);
  drawGiftBox(200, 186, 16, 12, 0x2EE6, 0xFFE0);
  drawGiftBox(218, 188, 14, 10, 0x7A5D, 0xFFE0);
  drawGiftBox(171, 173, 15, 11, 0xFD20, 0xFFFF);
  drawGiftBox(189, 172, 16, 12, 0xFB38, 0xFFE0);
  drawGiftBox(181, 162, 13, 10, 0xE041, 0xFFE0);

  // Упряжка Санты и сброс подарка на парашюте
  uint32_t ts = ms % 11000;
  if (ts < 9000) {
    int sx = -45 + (int)((ts * 340) / 9000);
    int sy = 32 + (int)(sinf(ms / 450.0f) * 4);
    drawSprite16(&spr_santa_sleigh[0][0], 28, 11, sx, sy, 2, false);
    if (ts >= 4200 && ts < 8200) {
      float k = (ts - 4200) / 4000.0f;
      int dropX = 156 + (int)(k * 34);
      int dropY = 44 + (int)(k * 116);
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
    spr.fillRect(sx, sy, (i % 3 == 0) ? 2 : 1, (i % 3 == 0) ? 2 : 1, 0xFFFF);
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

  drawSoftGlow(120, 166, 22, 0xFFE0, 0x39E7);
  spr.fillRect(104, 152, 32, 30, 0x6300);
  spr.fillRect(108, 174, 24, 8, 0xFD20);
  spr.fillRect(117, 170, 6, 5, 0xFFE0);
  spr.fillRect(94, 146, 10, 36, 0x3B9F); spr.fillRect(96, 138, 6, 7, 0xFDB6);
  spr.fillRect(136, 142, 10, 40, 0x7A21); spr.fillRect(138, 134, 6, 7, 0xFDB6);

  drawSprite16(&spr_sheep[0][0], 12, 9, 58, 186, 2, false);
  drawSprite16(&spr_sheep[0][0], 12, 9, 182, 188, 2, true);
  int dy = (int)(sinf(ms / 600.0f) * 3);
  drawSprite16(&spr_seagull[(ms / 250) % 2][0][0], 14, 8, 84, 72 + dy, 2, false);
  drawSprite16(&spr_seagull[(ms / 250) % 2][0][0], 14, 8, 156, 70 - dy, 2, true);

  // Вифлеемская звезда с мягким ореолом
  drawSoftGlow(120, 54, 20, 0xFFE0, 0x0821);
  int r = 14 + ((ms / 250) % 4);
  spr.drawFastVLine(120, 54 - r, r * 2, 0xFFE0);
  spr.drawFastHLine(120 - r, 54, r * 2, 0xFFE0);
  spr.drawLine(120 - 8, 54 - 8, 120 + 8, 54 + 8, 0xFFF0);
  spr.drawLine(120 + 8, 54 - 8, 120 - 8, 54 + 8, 0xFFF0);
  spr.fillRect(117, 51, 7, 7, 0xFFFF);
}
// =========================================================================
// ПРАЗДНИЧНЫЕ ОТКРЫТКИ — ПОРЦИЯ 13.3 (23 ФЕВРАЛЯ И 8 МАРТА)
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

  // Русская надпись «23 ФЕВРАЛЯ!» в рамке в стиле ретро-аркады
  spr.fillRoundRect(34, 86, 172, 32, 6, 0x1082);
  spr.drawRoundRect(34, 86, 172, 32, 6, 0xFFE0);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  const char* msg23 = "23 ФЕВРАЛЯ!";
  int w23 = u8g2_for_adafruit_gfx.getUTF8Width(msg23);
  u8g2_for_adafruit_gfx.setForegroundColor(0x0841);
  u8g2_for_adafruit_gfx.setCursor((240 - w23) / 2 + 1, 109);
  u8g2_for_adafruit_gfx.print(msg23);
  u8g2_for_adafruit_gfx.setForegroundColor(0xFFE0);
  u8g2_for_adafruit_gfx.setCursor((240 - w23) / 2, 108);
  u8g2_for_adafruit_gfx.print(msg23);

  spr.fillRect(94, 188, 8, 34, 0x9CF3); spr.fillRect(138, 188, 8, 34, 0x9CF3);
  spr.fillRect(94, 188, 52, 8, 0x9CF3); spr.fillRect(112, 200, 16, 16, 0xE041);
  drawBattleCityTank(74, 164 + (int)(sinf(ms / 600.0f) * 14), false, 0x2EE6);
  drawBattleCityTank(176 + (int)(cosf(ms / 700.0f) * 20), 168, false, 0xFFE0);
  drawBattleCityTank(58 + (int)(sinf(ms / 800.0f) * 26), 42, true, 0xAD55);
  drawBattleCityTank(182, 44 + (int)(cosf(ms / 650.0f) * 14), true, 0xDEFB);
  spr.fillRect(73, 148 - ((ms / 8) % 100), 3, 5, 0xFFE0);
  spr.fillRect(181, 58 + ((ms / 9) % 100), 3, 5, 0xE041);
  if (((ms / 350) % 4) == 0) { spr.fillRect(114, 138, 12, 12, 0xFD20); spr.fillRect(117, 141, 6, 6, 0xFFE0); }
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
  drawPixelCloud(54, 48, 0xFFFF, 0xEFDF, 0xFB38);
  drawPixelCloud(182, 42, 0xFFFF, 0xEFDF, 0xFB38);

  fillDitherRect(0, 158, 240, 82, 0x4EC7, 0x2EE6, 2);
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

  // Русская надпись «8 МАРТА!» с объёмной тенью
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  const char* msg8 = "8 МАРТА!";
  int w8 = u8g2_for_adafruit_gfx.getUTF8Width(msg8);
  u8g2_for_adafruit_gfx.setForegroundColor(0x0841);
  u8g2_for_adafruit_gfx.setCursor((240 - w8) / 2 + 2, 28);
  u8g2_for_adafruit_gfx.print(msg8);
  u8g2_for_adafruit_gfx.setForegroundColor(0xFFE0);
  u8g2_for_adafruit_gfx.setCursor((240 - w8) / 2, 26);
  u8g2_for_adafruit_gfx.print(msg8);
}

// =========================================================================
// ПРАЗДНИЧНЫЕ ОТКРЫТКИ — ПОРЦИЯ 13.4а (1 МАЯ И СПАССКАЯ БАШНЯ)
// =========================================================================
void drawHoliday5_May1(uint32_t ms) {
  spr.fillScreen(0x4DFD);
  drawPixelTree(28, 174, 0xFDDC, 0xFB38, 0xE041);
  drawPixelTree(212, 174, 0x6F2A, 0x2EE6, 0x1544);
  spr.drawLine(144, 168, 178, 36, 0x6283);
  for (int i = 0; i < 64; i++) {
    int fx = 178 - i, fy = 38 + (i / 4) + (int)(sinf(ms / 350.0f + i * 0.12f) * 3);
    spr.drawFastVLine(fx, fy, 11, 0xFFFF); spr.drawFastVLine(fx, fy + 11, 11, 0x001F); spr.drawFastVLine(fx, fy + 22, 11, 0xE041);
  }
  int by = 155 - ((ms / 45) % 175);
  int sway = (int)(sinf(ms / 320.0f) * 4);
  spr.drawLine(78 + sway, by + 6, 76 + sway, by + 18, 0xFFFF);
  spr.fillRect(74 + sway, by - 4, 9, 10, 0xE041); spr.drawRect(74 + sway, by - 4, 9, 10, 0x0841);
  spr.drawLine(92 - sway, by + 14, 90 - sway, by + 26, 0xFFFF);
  spr.fillRect(88 - sway, by + 4, 9, 10, 0x3B9F); spr.drawRect(88 - sway, by + 4, 9, 10, 0x0841);

  fillDitherRect(0, 174, 240, 66, 0x4EC7, 0x2EE6, 2);
  uint16_t coats[4] = {0x1B5B, 0xE041, 0x2EE6, 0xFB38};
  int walkF = (ms / 220) % 2;
  for (int p = 0; p < 4; p++) drawSprite16(&spr_person[walkF][0][0], 14, 20, 42 + p * 48, 168, 2, false, 11, coats[p]);

  // Транспарант с русской надписью «1 МАЯ!»
  spr.fillRect(62, 130, 66, 18, 0xE041); spr.drawRect(62, 130, 66, 18, 0x0841);
  u8g2_for_adafruit_gfx.setFont(u8g2_font_9x15_t_cyrillic);
  const char* msg1 = "1 МАЯ!";
  int w1 = u8g2_for_adafruit_gfx.getUTF8Width(msg1);
  u8g2_for_adafruit_gfx.setForegroundColor(0xFFFF);
  u8g2_for_adafruit_gfx.setCursor(62 + (66 - w1) / 2, 144);
  u8g2_for_adafruit_gfx.print(msg1);
}

const uint8_t spr_spasskaya[42][22] PROGMEM = {
  {0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,1,1,5,5,1,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,5,5,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,0,1,7,7,1,0,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,0,1,12,12,1,0,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0,1,12,12,12,12,1,0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0,1,12,13,12,12,1,0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,1,12,12,12,12,12,12,1,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,1,12,12,12,13,12,12,1,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,1,12,12,12,12,12,12,12,12,1,0,0,0,0,0,0},{0,0,0,0,0,0,1,12,13,12,12,12,12,12,12,1,0,0,0,0,0,0},
  {0,0,0,0,0,1,12,12,12,12,12,12,12,12,12,12,1,0,0,0,0,0},{0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},
  {0,0,0,0,1,2,2,2,2,2,2,2,2,2,2,2,2,1,0,0,0,0},{0,0,0,0,1,9,9,1,9,9,9,9,9,9,1,9,9,1,0,0,0,0},
  {0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},{0,0,1,2,2,2,2,2,7,7,7,7,7,7,2,2,2,2,2,1,0,0,0},
  {0,0,1,9,9,9,7,7,1,1,1,1,1,1,7,7,9,9,9,1,0,0,0},{0,0,1,9,9,7,1,1,1,1,2,2,1,1,1,1,7,9,9,1,0,0,0},
  {0,0,1,9,9,7,1,1,1,1,2,2,1,1,1,1,7,9,9,1,0,0,0},{0,0,1,9,9,7,1,1,7,7,2,2,1,1,1,1,7,9,9,1,0,0,0},
  {0,0,1,9,9,7,1,1,1,1,2,2,1,1,1,1,7,9,9,1,0,0,0},{0,0,1,9,9,7,1,1,1,1,1,1,1,1,1,1,7,9,9,1,0,0,0},
  {0,0,1,9,9,9,7,7,1,1,1,1,1,1,7,7,9,9,9,1,0,0,0},{0,0,1,2,2,2,2,2,7,7,7,7,7,7,2,2,2,2,2,1,0,0,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},{0,1,9,1,9,1,9,1,9,1,9,1,9,1,9,1,9,1,9,1,9,1},
  {0,1,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,1},{0,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
  {0,1,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,1},{0,1,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,1},
  {0,1,9,9,9,9,9,9,1,1,1,1,1,1,9,9,9,9,9,9,9,1},{0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},
  {0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},{0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},
  {0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},{0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},
  {0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},{0,1,9,9,9,9,9,1,1,1,1,1,1,1,1,9,9,9,9,9,9,1},
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};
// =========================================================================
// ПРАЗДНИЧНЫЕ ОТКРЫТКИ — ПОРЦИЯ 13.4б (ФЛАГШТОК С ТРИКОЛОРОМ)
// =========================================================================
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
// =========================================================================
// ПРАЗДНИЧНЫЕ ОТКРЫТКИ — ПОРЦИЯ 13.4в (9 МАЯ И ДИСПЕТЧЕР)
// =========================================================================
void drawHoliday6_May9(uint8_t hour, uint32_t ms) {
  drawPostcardSky(getPostcardDayPhase(hour), false, 1);

  spr.fillRect(0, 108, 240, 44, 0xB183); spr.drawRect(0, 108, 240, 44, 0x0841);
  for (int x = 2; x < 238; x += 10) spr.fillRect(x, 102, 6, 6, 0xB183);

  drawSoftGlow(120, 28, 12, 0xE041, 0x1C9F);
  drawSprite16(&spr_spasskaya[0][0], 22, 42, 120, 110, 2, false);

  int flagF = (ms / 260) % 2;
  drawSprite16(&spr_ru_flag[flagF][0][0], 18, 28, 168, 76, 2, false);

  fillDitherRect(0, 152, 240, 88, 0x632C, 0x4A49, 2);
  spr.drawFastHLine(0, 184, 240, 0xFFE0); spr.drawFastHLine(0, 214, 240, 0xFFE0);
  int shift = (ms / 40) % 90;
  for (int t = 0; t < 4; t++) drawSprite16(&spr_tank_parade[0][0], 24, 12, 260 - shift - t * 88, 174, 2, true);
  int fwX[2] = {44, 202}; uint16_t fwC[2] = {0xFFE0, 0xE041};
  int rad = 8 + ((ms / 90) % 18);
  for (int f = 0; f < 2; f++)
    for (int a = 0; a < 8; a++) spr.drawPixel(fwX[f] + cosf(a * 0.7854f) * rad, 44 + sinf(a * 0.7854f) * rad, fwC[f]);

  // Русская надпись «9 МАЯ!» с объёмной тенью
  u8g2_for_adafruit_gfx.setFont(u8g2_font_10x20_t_cyrillic);
  const char* msg9 = "9 МАЯ!";
  int w9 = u8g2_for_adafruit_gfx.getUTF8Width(msg9);
  u8g2_for_adafruit_gfx.setForegroundColor(0x0841);
  u8g2_for_adafruit_gfx.setCursor((240 - w9) / 2 + 2, 24);
  u8g2_for_adafruit_gfx.print(msg9);
  u8g2_for_adafruit_gfx.setForegroundColor(0xFFE0);
  u8g2_for_adafruit_gfx.setCursor((240 - w9) / 2, 22);
  u8g2_for_adafruit_gfx.print(msg9);
}

void drawLivePostcardScene(uint8_t mode, uint8_t hour, uint8_t minute, uint8_t day, uint8_t month, bool isRain) {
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
    for (int i = 0; i < 24; i++) {
      int rx = (i * 31 + (ms / 25)) % 240, ry = (i * 23 + (ms / 15)) % 230;
      if (season == 0) spr.fillRect(rx, ry, 2, 2, 0xFFFF);
      else             spr.drawLine(rx, ry, rx - 2, ry + 5, 0x8DFD);
    }
  }
}

void drawLivePostcardPage() {
  uint32_t ms = millis();
  if (lastPostcardAutoSwitch == 0) lastPostcardAutoSwitch = ms;

  if (forcedHolidayCode == 0 && (ms - lastPostcardAutoSwitch >= POSTCARD_AUTO_INTERVAL_MS)) {
    lastPostcardAutoSwitch = ms;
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
  bool isRain = (forcedWeather >= 0) ? (forcedWeather == 1) : (!isOfflineMode && weatherMain == "Rain");
  drawLivePostcardScene((uint8_t)biomeIndex, hour, minute, day, month, isRain);
}
#undef spr
