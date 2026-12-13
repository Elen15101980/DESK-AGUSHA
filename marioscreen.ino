// =========================================================================
// СКРИНСЕЙВЕР: SUPER MARIO AI — ПОРЦИЯ М-1 (СПРАЙТЫ И БЛОКИ 16-BIT)
// =========================================================================
const uint8_t spr_mario[3][16][14] PROGMEM = {
  { // 0: Стоит
    {0,0,0,1,1,1,1,1,1,0,0,0,0,0},{0,0,1,5,5,5,5,5,5,1,1,1,0,0},
    {0,0,1,5,5,2,5,5,5,5,5,5,1,0},{0,0,1,8,8,8,18,18,1,18,1,0,0,0},
    {0,1,8,18,8,18,18,18,1,18,18,18,1,0},{0,1,8,18,8,8,18,18,18,1,18,18,1,0},
    {0,0,1,1,18,18,18,18,1,1,1,1,0,0},{0,0,0,1,18,18,18,18,18,18,1,0,0,0},
    {0,0,1,5,5,11,5,5,5,11,5,1,0,0},{0,1,5,5,5,11,5,5,5,11,5,5,1,0},
    {1,18,18,1,11,11,7,11,11,7,11,1,18,1},{1,18,18,1,11,11,11,11,11,11,11,1,18,1},
    {0,1,1,1,11,11,11,11,11,11,11,1,1,0},{0,0,1,11,11,11,1,0,1,11,11,11,1,0},
    {0,1,8,8,8,1,0,0,0,1,8,8,8,1},{0,1,1,1,1,0,0,0,0,0,1,1,1,1}
  },
  { // 1: Бежит
    {0,0,0,1,1,1,1,1,1,0,0,0,0,0},{0,0,1,5,5,5,5,5,5,1,1,1,0,0},
    {0,0,1,5,5,2,5,5,5,5,5,5,1,0},{0,0,1,8,8,8,18,18,1,18,1,0,0,0},
    {0,1,8,18,8,18,18,18,1,18,18,18,1,0},{0,1,8,18,8,8,18,18,18,1,18,18,1,0},
    {0,0,1,1,18,18,18,18,1,1,1,1,0,0},{0,0,0,1,18,18,18,18,18,18,1,0,0,0},
    {0,1,1,5,5,11,5,5,11,5,1,1,0,0},{1,18,18,1,5,11,5,5,11,5,1,18,18,1},
    {0,1,1,1,11,11,7,11,11,7,1,1,1,0},{0,0,1,11,11,11,11,11,11,11,11,1,0,0},
    {0,1,11,11,1,11,11,11,1,11,11,1,0,0},{1,8,8,1,0,0,1,1,0,0,1,8,8,1},
    {1,1,1,0,0,0,0,0,0,0,0,1,1,1},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  { // 2: Прыжок (кулак вверх)
    {0,0,0,0,0,0,0,0,0,0,0,1,1,1},{0,0,0,1,1,1,1,1,1,0,1,18,18,1},
    {0,0,1,5,5,5,5,5,5,1,1,5,5,1},{0,0,1,5,5,2,5,5,5,5,5,5,1,0},
    {0,0,1,8,8,8,18,18,1,18,1,1,0,0},{0,1,8,18,8,18,18,18,1,18,18,18,1,0},
    {0,1,8,18,8,8,18,18,18,1,18,18,1,0},{0,0,1,1,18,18,18,18,1,1,1,1,0,0},
    {0,1,5,5,5,11,5,5,5,11,5,1,0,0},{1,18,18,1,5,11,7,11,11,7,11,1,0,0},
    {0,1,1,1,11,11,11,11,11,11,11,1,0,0},{0,0,1,11,11,11,11,11,11,11,11,11,1,0},
    {0,1,8,8,1,11,11,1,1,11,11,8,8,1},{0,1,8,1,0,1,1,0,0,1,1,1,8,1},
    {0,0,1,0,0,0,0,0,0,0,0,0,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

const uint8_t spr_goomba[2][14][14] PROGMEM = {
  {
    {0,0,0,0,1,1,1,1,1,1,0,0,0,0},{0,0,0,1,8,8,8,8,8,8,1,0,0,0},
    {0,0,1,8,8,8,8,8,8,8,8,1,0,0},{0,1,8,8,1,1,8,8,1,1,8,8,1,0},
    {1,8,8,8,2,1,8,8,1,2,8,8,8,1},{1,8,8,8,2,1,8,8,1,2,8,8,8,1},
    {1,8,8,8,8,8,8,8,8,8,8,8,8,1},{0,1,1,1,1,1,1,1,1,1,1,1,1,0},
    {0,0,0,1,18,18,18,18,18,18,1,0,0,0},{0,0,0,1,18,18,18,18,18,18,1,0,0,0},
    {0,0,1,4,4,4,1,1,4,4,4,1,0,0},{0,1,4,4,4,4,1,1,4,4,4,4,1,0},
    {0,1,1,1,1,1,0,0,1,1,1,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  },
  {
    {0,0,0,0,1,1,1,1,1,1,0,0,0,0},{0,0,0,1,8,8,8,8,8,8,1,0,0,0},
    {0,0,1,8,8,8,8,8,8,8,8,1,0,0},{0,1,8,8,1,1,8,8,1,1,8,8,1,0},
    {1,8,8,8,2,1,8,8,1,2,8,8,8,1},{1,8,8,8,2,1,8,8,1,2,8,8,8,1},
    {1,8,8,8,8,8,8,8,8,8,8,8,8,1},{0,1,1,1,1,1,1,1,1,1,1,1,1,0},
    {0,0,0,1,18,18,18,18,18,18,1,0,0,0},{0,0,0,1,18,18,18,18,18,18,1,0,0,0},
    {0,0,0,1,4,4,1,0,1,4,4,4,1,0},{0,0,1,4,4,4,1,0,1,4,4,4,4,1},
    {0,0,1,1,1,1,0,0,1,1,1,1,1,0},{0,0,0,0,0,0,0,0,0,0,0,0,0,0}
  }
};

void drawMarioBlock(int x, int y, uint8_t kind, uint32_t ms) {
  if (x < -16 || x > 240) return;
  if (kind == 1) { // Земля с травой
    display.fillRect(x, y, 16, 16, 0x9B26);
    display.fillRect(x, y, 16, 4, 0x2EE6);
    display.drawFastHLine(x, y, 16, 0x0841);
    display.drawFastHLine(x, y + 4, 16, 0x0841);
    display.drawRect(x + 2, y + 6, 5, 4, 0x5A23);
    display.drawRect(x + 9, y + 10, 5, 4, 0x5A23);
  } else if (kind == 2) { // Кирпичный блок
    display.fillRect(x, y, 16, 16, 0xB307);
    display.drawRect(x, y, 16, 16, 0x0841);
    display.drawFastHLine(x, y + 5, 16, 0x0841);
    display.drawFastHLine(x, y + 11, 16, 0x0841);
    display.drawFastVLine(x + 8, y, 5, 0x0841);
    display.drawFastVLine(x + 4, y + 5, 6, 0x0841);
    display.drawFastVLine(x + 12, y + 5, 6, 0x0841);
    display.drawFastVLine(x + 8, y + 11, 5, 0x0841);
  } else if (kind == 3) { // Блок с вопросом '?'
    uint16_t bg = ((ms / 250) % 2 == 0) ? 0xFFE0 : 0xFD20;
    display.fillRect(x, y, 16, 16, bg);
    display.drawRect(x, y, 16, 16, 0x0841);
    display.drawPixel(x + 2, y + 2, 0x0841); display.drawPixel(x + 13, y + 2, 0x0841);
    display.drawPixel(x + 2, y + 13, 0x0841); display.drawPixel(x + 13, y + 13, 0x0841);
    display.fillRect(x + 6, y + 3, 4, 2, 0x8800);
    display.fillRect(x + 9, y + 5, 2, 3, 0x8800);
    display.fillRect(x + 7, y + 8, 2, 2, 0x8800);
    display.fillRect(x + 7, y + 11, 2, 2, 0x8800);
  } else if (kind == 4) { // Выбитый пустой блок
    display.fillRect(x, y, 16, 16, 0x7A21);
    display.drawRect(x, y, 16, 16, 0x0841);
    display.drawRect(x + 2, y + 2, 12, 12, 0x5A23);
  }
}

void drawMarioPipe(int x, int topY, int groundY) {
  if (x < -28 || x > 240) return;
  int h = groundY - topY;
  display.fillRect(x + 2, topY + 10, 20, h - 10, 0x2EE6);
  display.fillRect(x + 4, topY + 10, 4, h - 10, 0x6F2A);
  display.fillRect(x + 17, topY + 10, 4, h - 10, 0x1544);
  display.drawRect(x + 2, topY + 10, 20, h - 10, 0x0841);

  display.fillRect(x, topY, 24, 10, 0x2EE6);
  display.fillRect(x + 2, topY + 1, 5, 8, 0x6F2A);
  display.fillRect(x + 18, topY + 1, 5, 8, 0x1544);
  display.drawRect(x, topY, 24, 10, 0x0841);
}
// =========================================================================
// СКРИНСЕЙВЕР: SUPER MARIO AI — ПОРЦИЯ М-2 (УРОВЕНЬ, ЗАМОК И ИИ-БОТ)
// =========================================================================
void drawMarioCastle(int x, int groundY, int flagDropY) {
  if (x < -90 || x > 260) return;
  // Флагшток слева от замка
  int poleX = x - 26;
  display.fillRect(poleX, groundY - 82, 3, 82, 0xDEFB);
  display.fillCircle(poleX + 1, groundY - 84, 3, 0xFFE0);
  int fy = groundY - 78 + flagDropY;
  display.fillTriangle(poleX, fy, poleX - 16, fy + 6, poleX, fy + 12, 0x2EE6);
  display.drawTriangle(poleX, fy, poleX - 16, fy + 6, poleX, fy + 12, 0x0841);

  // Крепостная башня замка
  int cx = x + 6;
  display.fillRect(cx, groundY - 46, 56, 46, 0xB307);
  display.drawRect(cx, groundY - 46, 56, 46, 0x0841);
  display.fillRect(cx + 10, groundY - 64, 36, 18, 0xB307);
  display.drawRect(cx + 10, groundY - 64, 36, 18, 0x0841);
  // Зубцы на башне
  for (int i = 0; i < 5; i++) display.fillRect(cx + i * 12, groundY - 51, 8, 5, 0xB307);
  for (int i = 0; i < 3; i++) display.fillRect(cx + 12 + i * 12, groundY - 69, 8, 5, 0xB307);
  // Арочные ворота и бойницы
  display.fillRect(cx + 21, groundY - 22, 14, 22, 0x0841);
  display.fillCircle(cx + 28, groundY - 22, 7, 0x0841);
  display.fillRect(cx + 16, groundY - 56, 5, 8, 0x0841);
  display.fillRect(cx + 35, groundY - 56, 5, 8, 0x0841);
}

void runColorSaverMario() {
  static bool init = false;
  static int worldNum = 1, stageNum = 1;
  static int score = 0, coins = 0;
  static float mx = 36.0f, my = 188.0f, vy = 0.0f;
  static bool onGround = true;
  static int finishState = 0; // 0 = бежит, 1 = спуск флага, 2 = заходит в замок
  static int flagDrop = 0;

  // Элементы уровня (координаты в мировых пикселях, длина уровня 1180 px)
  struct QBlock { int x, y; uint8_t kind; int bumpOffset; };
  static QBlock blocks[10];
  struct PipeObj { int x, h; };
  static PipeObj pipes[4];
  struct GapObj { int x, w; };
  static GapObj gaps[2];
  struct EnemyObj { float x; int dir; bool alive; int flatTimer; };
  static EnemyObj enemies[4];
  static float coinAnimX = -100, coinAnimY = 0, coinAnimVy = 0;

  const int groundY = 208;
  const int castleX = 1090;

  if (!init) {
    mx = 36.0f; my = groundY - 16; vy = 0.0f; onGround = true;
    finishState = 0; flagDrop = 0; coinAnimX = -100;

    int shift = ((stageNum - 1) * 18) % 40;
    blocks[0] = { 160, 146, 3, 0 };
    blocks[1] = { 210, 146, 2, 0 };
    blocks[2] = { 226, 146, 3, 0 };
    blocks[3] = { 242, 146, 2, 0 };
    blocks[4] = { 226, 98,  3, 0 };
    blocks[5] = { 510 + shift, 146, 3, 0 };
    blocks[6] = { 526 + shift, 146, 2, 0 };
    blocks[7] = { 760, 146, 2, 0 };
    blocks[8] = { 776, 146, 3, 0 };
    blocks[9] = { 792, 146, 2, 0 };

    pipes[0] = { 315, 26 };
    pipes[1] = { 440, 38 };
    pipes[2] = { 670, 32 };
    pipes[3] = { 920, 28 };

    gaps[0] = { 580, 34 };
    gaps[1] = { 845, 36 };

    enemies[0] = { 280.0f, -1, true, 0 };
    enemies[1] = { 395.0f, -1, true, 0 };
    enemies[2] = { 735.0f, -1, true, 0 };
    enemies[3] = { 995.0f, -1, true, 0 };
    init = true;
  }

  // --- 1. ЛОГИКА ИИ-БОТА МАРИО ---
  float speedX = 2.6f;
  if (finishState == 0) {
    bool wantJump = false;
    // Прыжок перед пропастью
    for (int i = 0; i < 2; i++) {
      if (mx + 14 >= gaps[i].x - 16 && mx <= gaps[i].x + 4) wantJump = true;
    }
    // Прыжок перед трубой
    for (int i = 0; i < 4; i++) {
      if (mx + 14 >= pipes[i].x - 22 && mx <= pipes[i].x + 10) wantJump = true;
    }
    // Прыжок, чтобы раздавить врага или перепрыгнуть его
    for (int i = 0; i < 4; i++) {
      if (enemies[i].alive && enemies[i].x > mx && enemies[i].x - mx < 46) wantJump = true;
    }
    // Прыжок под блоком '?' чтобы выбить монетку
    for (int i = 0; i < 10; i++) {
      if (blocks[i].kind == 3 && abs((int)(mx + 7) - (blocks[i].x + 8)) < 10) wantJump = true;
    }
    // Финальный прыжок на флагшток!
    if (mx >= castleX - 54 && mx <= castleX - 30) wantJump = true;

    if (wantJump && onGround) {
      vy = -8.6f;
      onGround = false;
    }

    mx += speedX;
    if (mx >= castleX - 28) {
      mx = castleX - 28;
      finishState = 1;
      score += 500;
    }
  } else if (finishState == 1) {
    // Спуск по флагштоку вместе с флагом
    if (flagDrop < 56) flagDrop += 3;
    if (my < groundY - 16) my += 2.5f;
    if (flagDrop >= 56 && my >= groundY - 16) {
      my = groundY - 16;
      finishState = 2;
    }
  } else if (finishState == 2) {
    // Марио заходит в ворота замка -> переход на следующий уровень
    mx += 1.8f;
    if (mx >= castleX + 24) {
      stageNum++;
      if (stageNum > 4) { stageNum = 1; worldNum++; }
      init = false;
      return;
    }
  }

  // --- 2. ФИЗИКА ПРЫЖКА И СТОЛКНОВЕНИЙ ---
  if (finishState != 1) {
    vy += 0.58f;
    my += vy;
    onGround = false;

    // Удар головой о блоки снизу
    if (vy < 0) {
      for (int i = 0; i < 10; i++) {
        if (mx + 12 > blocks[i].x && mx + 2 < blocks[i].x + 16 &&
            my <= blocks[i].y + 16 && my >= blocks[i].y + 6) {
          my = blocks[i].y + 16;
          vy = 1.2f;
          blocks[i].bumpOffset = -5;
          if (blocks[i].kind == 3) {
            blocks[i].kind = 4;
            coins = (coins + 1) % 100;
            score += 200;
            coinAnimX = blocks[i].x + 5;
            coinAnimY = blocks[i].y - 10;
            coinAnimVy = -4.5f;
          }
        }
      }
    }

    // Приземление на блоки сверху
    if (vy >= 0) {
      for (int i = 0; i < 10; i++) {
        if (mx + 11 > blocks[i].x && mx + 3 < blocks[i].x + 16 &&
            my + 16 >= blocks[i].y && my + 16 <= blocks[i].y + 10) {
          my = blocks[i].y - 16;
          vy = 0;
          onGround = true;
        }
      }
      // Приземление на трубы сверху
      for (int i = 0; i < 4; i++) {
        int pTop = groundY - pipes[i].h;
        if (mx + 11 > pipes[i].x && mx + 3 < pipes[i].x + 24 &&
            my + 16 >= pTop && my + 16 <= pTop + 10) {
          my = pTop - 16;
          vy = 0;
          onGround = true;
        }
      }
    }

    // Проверка земли (с учётом пропастей)
    bool overGap = false;
    for (int i = 0; i < 2; i++) {
      if (mx + 5 > gaps[i].x && mx + 9 < gaps[i].x + gaps[i].w) overGap = true;
    }
    if (!overGap && my >= groundY - 16) {
      my = groundY - 16;
      vy = 0;
      onGround = true;
    }
    // Страховка на случай падения в яму
    if (my > 235) { my = groundY - 16; vy = 0; onGround = true; }
  }

  // --- 3. ВРАГИ (ГУМБЫ) И АНИМАЦИЯ МОНЕТКИ ---
  for (int i = 0; i < 4; i++) {
    if (enemies[i].alive) {
      enemies[i].x += enemies[i].dir * 0.9f;
      if (enemies[i].x < 220) enemies[i].dir = 1;
      if (enemies[i].x > 1030) enemies[i].dir = -1;
      // Разворот от труб
      for (int p = 0; p < 4; p++) {
        if (enemies[i].x + 14 >= pipes[p].x && enemies[i].x <= pipes[p].x + 24) enemies[i].dir = -enemies[i].dir;
      }
      // Марио прыгнул на Гумбу сверху!
      if (vy > 0 && mx + 12 > enemies[i].x && mx + 2 < enemies[i].x + 14 &&
          my + 16 >= groundY - 14 && my + 16 <= groundY - 2) {
        enemies[i].alive = false;
        enemies[i].flatTimer = 18;
        vy = -5.5f; // Отскок вверх
        score += 100;
      }
    } else if (enemies[i].flatTimer > 0) {
      enemies[i].flatTimer--;
    }
  }

  if (coinAnimX > 0) {
    coinAnimY += coinAnimVy;
    coinAnimVy += 0.45f;
    if (coinAnimVy > 3.5f) coinAnimX = -100;
  }

  // --- 4. КАМЕРА И 3-СЛОЙНАЯ ОТРИСОВКА УРОВНЯ ---
  int camX = constrain((int)mx - 64, 0, castleX - 150);
  uint32_t ms = millis();
  bool isUnderground = (stageNum == 2);

  // Фон неба и параллакс-холмы / облака
  display.fillRect(0, 22, 240, 218, isUnderground ? 0x0821 : 0x4DFD);
  if (!isUnderground) {
    for (int h = 0; h < 6; h++) {
      int hx = (h * 220 - camX / 2 + 440) % 1100 - 80;
      display.fillTriangle(hx, groundY, hx + 42, groundY - 46, hx + 84, groundY, 0x2EE6);
      display.drawTriangle(hx, groundY, hx + 42, groundY - 46, hx + 84, groundY, 0x0841);
    }
    for (int c = 0; c < 6; c++) {
      int cx = (c * 190 - camX / 3 + 380) % 950 - 40;
      drawPixelCloud(cx, 54 + (c % 2) * 16, 0xFFFF, 0xEFDF, 0xBDF7);
    }
  }

  // Земля с учётом пропастей
  for (int gx = (camX / 16) * 16; gx < camX + 256; gx += 16) {
    bool isGap = false;
    for (int g = 0; g < 2; g++) {
      if (gx + 8 > gaps[g].x && gx + 8 < gaps[g].x + gaps[g].w) isGap = true;
    }
    if (!isGap) {
      drawMarioBlock(gx - camX, groundY, 1, ms);
      drawMarioBlock(gx - camX, groundY + 16, 1, ms);
    }
  }

  // Кирпичные блоки и '?' блоки
  for (int i = 0; i < 10; i++) {
    if (blocks[i].bumpOffset < 0) blocks[i].bumpOffset++;
    drawMarioBlock(blocks[i].x - camX, blocks[i].y + blocks[i].bumpOffset, blocks[i].kind, ms);
  }

  // Вылетающая монетка
  if (coinAnimX > 0) {
    int cx = (int)coinAnimX - camX;
    int cy = (int)coinAnimY;
    display.fillRoundRect(cx, cy, 7, 10, 3, 0xFFE0);
    display.drawRoundRect(cx, cy, 7, 10, 3, 0x0841);
    display.drawFastVLine(cx + 3, cy + 2, 6, 0xFD20);
  }

  // Зелёные трубы
  for (int i = 0; i < 4; i++) {
    drawMarioPipe(pipes[i].x - camX, groundY - pipes[i].h, groundY);
  }

  // Замок и флагшток в конце уровня
  drawMarioCastle(castleX - camX, groundY, flagDrop);

  // Враги (Гумбы)
  int gFrame = (ms / 180) % 2;
  for (int i = 0; i < 4; i++) {
    int ex = (int)enemies[i].x - camX;
    if (ex < -20 || ex > 250) continue;
    if (enemies[i].alive) {
      drawSprite16(&spr_goomba[gFrame][0][0], 14, 14, ex + 7, groundY - 7, 1, enemies[i].dir > 0);
    } else if (enemies[i].flatTimer > 0) {
      display.fillRoundRect(ex + 1, groundY - 5, 12, 5, 2, 0x7A21);
      display.drawRoundRect(ex + 1, groundY - 5, 12, 5, 2, 0x0841);
    }
  }

  // Марио (прячется в ворота в самом конце)
  if (mx < castleX + 14) {
    int mFrame = (!onGround || finishState == 1) ? 2 : ((ms / 110) % 2);
    drawSprite16(&spr_mario[mFrame][0][0], 14, 16, (int)mx - camX + 7, (int)my + 8, 1, false);
  }

  // --- 5. РЕТРО-HUD СВЕРХУ (ПОД СТРОКОЙ ЧАСОВ) ---
  char hudBuf[36];
  snprintf(hudBuf, sizeof(hudBuf), "MARIO %05d  x%02d  W%d-%d", score % 100000, coins, worldNum, stageNum);
  display.setFont(NULL);
  display.setTextSize(1);
  display.setTextColor(0x0841);
  display.setCursor(11, 28);
  display.print(hudBuf);
  display.setTextColor(0xFFFF);
  display.setCursor(10, 27);
  display.print(hudBuf);
}
