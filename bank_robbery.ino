#include "Goldelox_Serial_4DLib.h"
#include <Adafruit_NeoPixel.h>

// --- Pins ---
#define RESET_PIN   3
#define PIN_UP      5
#define PIN_CENTER  9
#define PIN_LEFT    18
#define PIN_DOWN    19
#define PIN_RIGHT   7
#define LED_PIN     8
#define PIN_CONFIRM 4

// --- Display ---
#define SCREEN_W  128
#define SCREEN_H  128

// --- Colors RGB565 ---
#define BLACK       0x0000
#define WHITE       0xFFFF
#define RED         0xF800
#define GREEN       0x07E0
#define BLUE        0x001F
#define YELLOW      0xFFE0
#define ORANGE      0xFC00
#define GOLD        0xFEA0
#define LIGHT_GREY  0xC618
#define BEIGE       0xF710
#define DARK_GREY   0x7BEF
#define DARK_GREEN  0x03E0
#define SILVER      0xD6BA

Goldelox_Serial_4DLib Display(&Serial1);
Adafruit_NeoPixel strip(1, LED_PIN, NEO_GRB + NEO_KHZ800);

// --- Game Settings ---
#define MAX_CODE 5
#define FADE_DURATION 4000

int code[MAX_CODE];
int stage = 1;
unsigned long stageStart;

#define DIR_UP    0
#define DIR_DOWN  1
#define DIR_LEFT  2
#define DIR_RIGHT 3
const char* dirNames[] = {"UP", "DOWN", "LEFT", "RIGHT"};

// Chase Phase
#define MAX_AMMO 12
#define TOTAL_POLICE 10
#define PLAYER_MAX_HP 3
#define CROSSHAIR_SPEED 12

// --- UTILITY FUNCTIONS ---

void printCentered(int row, const char* text, int fontSize) {
  int cols = (fontSize == 2) ? 8 : 16;
  int len = strlen(text);
  int col = (cols - len) / 2;
  if (col < 0) col = 0;
  Display.txt_MoveCursor(row, col);
  Display.putstr((char*)text);
}

// ==========================================
//               ROBBERY PHASE
// ==========================================

unsigned long getTimeLimit() {
  if (stage == 1) return 7000;
  if (stage == 2) return 8000;
  return 9000;
}

void updateLED(unsigned long elapsed) {
  unsigned long timeLimit = getTimeLimit();

  if (elapsed >= timeLimit) {
    if ((millis() / 300) % 2 == 0) strip.setPixelColor(0, strip.Color(255, 0, 0));
    else                            strip.setPixelColor(0, strip.Color(0, 0, 255));
    strip.show();
    return;
  }

  if (elapsed < FADE_DURATION) {
    float t = (float)elapsed / FADE_DURATION;
    strip.setPixelColor(0, strip.Color((uint8_t)(255 * t), 0, (uint8_t)(255 * (1.0f - t))));
    strip.show();
    return;
  }

  float t = (float)(elapsed - FADE_DURATION) / (timeLimit - FADE_DURATION);
  unsigned long period = (unsigned long)(800.0f * (1.0f - t)) + 250;
  if ((millis() / (period / 2)) % 2 == 0)
    strip.setPixelColor(0, strip.Color(255, 0, 0));
  else
    strip.setPixelColor(0, strip.Color(0, 0, 0));
  strip.show();
}

void generateCode(int len) {
  for (int i = 0; i < len; i++) code[i] = random(4);
}

void drawSwitches(int total, int unlocked) {
  int sw  = 18;
  int gap = (SCREEN_W - total * sw) / (total + 1);
  int y   = 50;
  for (int i = 0; i < total; i++) {
    int x = gap + i * (sw + gap);
    if (i < unlocked) {
      Display.gfx_RectangleFilled(x, y, x + sw, y + 30, GREEN);
      Display.gfx_Rectangle(x, y, x + sw, y + 30, WHITE);
    } else {
      Display.gfx_Rectangle(x, y, x + sw, y + 30, LIGHT_GREY);
      Display.gfx_Circle(x + sw / 2, y + 15, 5, LIGHT_GREY);
    }
  }
}

void drawCuff(int cx, int cy) {
  Display.gfx_CircleFilled(cx, cy, 14, SILVER);
  Display.gfx_Circle(cx, cy, 14, DARK_GREY);
  Display.gfx_CircleFilled(cx, cy, 8, BLACK);
  Display.gfx_Circle(cx, cy, 8, DARK_GREY);
  Display.gfx_Circle(cx - 2, cy - 2, 13, WHITE);
}

void drawHandcuffs(int centerX, int centerY) {
  int leftCX  = centerX - 28;
  int rightCX = centerX + 28;
  for (int i = 0; i < 5; i++) {
    int lx = leftCX + 14 + i * 7;
    Display.gfx_CircleFilled(lx, centerY, 4, SILVER);
    Display.gfx_Circle(lx, centerY, 4, DARK_GREY);
    Display.gfx_CircleFilled(lx, centerY, 2, BLACK);
  }
  drawCuff(leftCX,  centerY);
  drawCuff(rightCX, centerY);
  Display.gfx_RectangleFilled(leftCX  - 5, centerY - 20, leftCX  + 5, centerY - 14, SILVER);
  Display.gfx_Rectangle(leftCX  - 5, centerY - 20, leftCX  + 5, centerY - 14, DARK_GREY);
  Display.gfx_RectangleFilled(rightCX - 5, centerY - 20, rightCX + 5, centerY - 14, SILVER);
  Display.gfx_Rectangle(rightCX - 5, centerY - 20, rightCX + 5, centerY - 14, DARK_GREY);
}

void showPolice() {
  Display.gfx_Cls();
  drawHandcuffs(64, 50);

  Display.txt_FontID(2);
  printCentered(11, "BUSTED!", 2);
  Display.txt_FontID(0);
  printCentered(13, "POLICE GOT YOU", 1);
  printCentered(15, "BTN: retry", 1);

  while (digitalRead(PIN_CONFIRM) == HIGH) {
    if ((millis() / 300) % 2 == 0) strip.setPixelColor(0, strip.Color(255, 0, 0));
    else strip.setPixelColor(0, strip.Color(0, 0, 255));
    strip.show();
    delay(20);
  }
  while (digitalRead(PIN_CONFIRM) == LOW);
  delay(200);
}

void drawMoneyBag() {
  Display.gfx_CircleFilled(64, 73, 28, BEIGE);
  Display.gfx_Circle(64, 73, 28, DARK_GREY);
  Display.gfx_RectangleFilled(54, 43, 74, 53, BEIGE);
  Display.gfx_Line(54, 43, 54, 53, DARK_GREY);
  Display.gfx_Line(74, 43, 74, 53, DARK_GREY);
  Display.gfx_CircleFilled(64, 42, 6, BEIGE);
  Display.gfx_Circle(64, 42, 6, DARK_GREY);
  Display.gfx_Line(60, 39, 68, 45, DARK_GREY);
  Display.gfx_Line(68, 39, 60, 45, DARK_GREY);

  Display.gfx_Line(64, 58, 64, 86, DARK_GREY);
  Display.gfx_Line(58, 61, 70, 61, DARK_GREY);
  Display.gfx_Line(58, 72, 70, 72, DARK_GREY);
  Display.gfx_Line(58, 83, 70, 83, DARK_GREY);
  Display.gfx_Line(58, 61, 56, 65, DARK_GREY);
  Display.gfx_Line(56, 65, 58, 69, DARK_GREY);
  Display.gfx_Line(58, 69, 70, 72, DARK_GREY);
  Display.gfx_Line(70, 72, 72, 76, DARK_GREY);
  Display.gfx_Line(72, 76, 70, 80, DARK_GREY);
  Display.gfx_Line(70, 80, 58, 83, DARK_GREY);

  Display.gfx_CircleFilled(46, 97, 5, GOLD); Display.gfx_Circle(46, 97, 5, YELLOW);
  Display.gfx_CircleFilled(64, 99, 5, GOLD); Display.gfx_Circle(64, 99, 5, YELLOW);
  Display.gfx_CircleFilled(82, 97, 5, GOLD); Display.gfx_Circle(82, 97, 5, YELLOW);

  Display.gfx_RectangleFilled(90, 80, 110, 98, DARK_GREEN);
  Display.gfx_Rectangle(90, 80, 110, 98, WHITE);
  Display.gfx_Line(90, 84, 110, 84, WHITE);
  Display.gfx_Line(90, 94, 110, 94, WHITE);
}

void drawIntro() {
  Display.gfx_Cls();
  Display.txt_FontID(2);
  printCentered(0, "BANK", 2);
  printCentered(2, "ROBBERY", 2);
  Display.txt_FontID(0);

  drawMoneyBag();
  printCentered(13, "PRESS BTN", 1);
  printCentered(15, "TO START", 1);

  while (digitalRead(PIN_CONFIRM) == HIGH);
  while (digitalRead(PIN_CONFIRM) == LOW);
  delay(200);
}

void drawStageIntro(int stg) {
  Display.gfx_Cls();
  char buf[20];
  Display.txt_FontID(2);
  sprintf(buf, "STAGE %d", stg);
  printCentered(2, buf, 2);
  Display.txt_FontID(0);
  int switches = stg + 2;
  sprintf(buf, "%d SWITCHES", switches);
  printCentered(7, buf, 1);
  printCentered(11, "Memorize code!", 1);
  delay(2000);
}

void showCode(int len) {
  Display.gfx_Cls();
  Display.txt_FontID(2);
  printCentered(0, "CODE:", 2);
  Display.txt_FontID(0);

  for (int i = 0; i < len; i++) {
    printCentered(3 + i * 2, dirNames[code[i]], 1);
  }

  int countFrom = 4 - stage;
  for (int c = countFrom; c >= 1; c--) {
    char buf[8];
    sprintf(buf, "%d...", c);
    printCentered(14, buf, 1);
    delay(1000);
  }
  Display.gfx_Cls();
}

bool runStage(int stg) {
  int len = stg + 2;
  stage = stg;

  drawStageIntro(stg);
  generateCode(len);
  showCode(len);

  unsigned long timeLimit = getTimeLimit();
  stageStart = millis();

  strip.setPixelColor(0, strip.Color(0, 0, 255));
  strip.show();

  Display.txt_FontID(2);
  printCentered(0, "CRACK IT!", 2);
  Display.txt_FontID(0);
  drawSwitches(len, 0);

  for (int i = 0; i < len; i++) {
    int dir      = -2;
    int lastDir  = -2;  // tracks last displayed dir so we only redraw on change
    bool prevBtn = HIGH;

    while (true) {
      unsigned long elapsed = millis() - stageStart;
      updateLED(elapsed);
      if (elapsed > timeLimit) return false;

      // --- FIX 1: Level detection for direction (hold to select, change anytime) ---
      int newDir = -2;
      if      (digitalRead(PIN_UP)    == LOW) newDir = DIR_UP;
      else if (digitalRead(PIN_DOWN)  == LOW) newDir = DIR_DOWN;
      else if (digitalRead(PIN_LEFT)  == LOW) newDir = DIR_LEFT;
      else if (digitalRead(PIN_RIGHT) == LOW) newDir = DIR_RIGHT;

      // Only redraw the direction label when it actually changes
      if (newDir != lastDir) {
        lastDir = newDir;
        dir     = newDir;
        Display.txt_MoveCursor(11, 0); Display.putstr((char*)"                ");
        Display.txt_MoveCursor(13, 0); Display.putstr((char*)"                ");
        if (dir != -2) {
          Display.txt_FontID(2);
          printCentered(11, dirNames[dir], 2);
          Display.txt_FontID(0);
          printCentered(13, "BTN: confirm", 1);
        }
      }

      // Confirm: falling edge only, so a held confirm doesn't auto-fire
      bool curBtn = digitalRead(PIN_CONFIRM);
      if (dir != -2 && curBtn == LOW && prevBtn == HIGH) {
        prevBtn = curBtn;
        break;
      }
      prevBtn = curBtn;
    }

    if (millis() - stageStart > timeLimit) return false;
    if (dir != code[i]) return false;

    drawSwitches(len, i + 1);
    Display.txt_MoveCursor(11, 0); Display.putstr((char*)"                ");
    Display.txt_MoveCursor(13, 0); Display.putstr((char*)"                ");

    unsigned long pauseStart = millis();
    while (millis() - pauseStart < 300) {
      updateLED(millis() - stageStart);
    }
  }

  // Green flash on success
  for (int i = 0; i < 4; i++) {
    strip.setPixelColor(0, strip.Color(0, 255, 0));
    strip.show();
    delay(150);
    strip.setPixelColor(0, strip.Color(0, 0, 0));
    strip.show();
    delay(150);
  }
  return true;
}

void showWin() {
  Display.gfx_Cls();
  strip.setPixelColor(0, strip.Color(0, 255, 0));
  strip.show();

  Display.txt_FontID(2);
  printCentered(1, "YOU ROBBED", 2);
  printCentered(3, "THE BANK!", 2);

  Display.txt_FontID(0);
  printCentered(8,  "$$$$$$$$$", 1);
  printCentered(12, "BTN: play again", 1);

  while (digitalRead(PIN_CONFIRM) == HIGH);
  while (digitalRead(PIN_CONFIRM) == LOW);
  delay(200);
}

// ==========================================
//               CHASE PHASE
// ==========================================

void updateChaseLED(int hp) {
  if (hp >= 3) strip.setPixelColor(0, strip.Color(0, 255, 0));
  else if (hp == 2) strip.setPixelColor(0, strip.Color(255, 60, 0));
  else if (hp == 1) {
    if ((millis() / 250) % 2 == 0) strip.setPixelColor(0, strip.Color(255, 0, 0));
    else strip.setPixelColor(0, strip.Color(0, 0, 0));
  } else strip.setPixelColor(0, strip.Color(255, 0, 0));
  strip.show();
}

void drawPoliceOfficer(int x, int y, uint16_t color) {
  uint16_t outline = (color == BLACK) ? BLACK : WHITE;
  uint16_t skin    = (color == BLACK) ? BLACK : BEIGE;
  Display.gfx_RectangleFilled(x - 6, y, x + 6, y + 14, color);
  Display.gfx_Rectangle(x - 6, y, x + 6, y + 14, outline);
  Display.gfx_CircleFilled(x, y - 6, 5, skin);
  Display.gfx_RectangleFilled(x - 5, y - 11, x + 5, y - 8, color);
  Display.gfx_Line(x - 7, y - 8, x + 7, y - 8, outline);
  uint16_t gunCol = (color == BLACK) ? BLACK : DARK_GREY;
  Display.gfx_RectangleFilled(x + 6, y + 4, x + 9, y + 7, gunCol);
  Display.gfx_Line(x + 8, y + 5, x + 11, y + 5, gunCol);
}

void drawDeadPolice(int x, int y, bool erase) {
  uint16_t p_color = erase ? BLACK : BLUE;
  uint16_t b_color = erase ? BLACK : RED;
  uint16_t s_color = erase ? BLACK : BEIGE;
  Display.gfx_CircleFilled(x, y + 12, 5, b_color);
  Display.gfx_RectangleFilled(x - 10, y + 10, x + 10, y + 15, p_color);
  Display.gfx_CircleFilled(x - 12, y + 12, 3, s_color);
  Display.gfx_Line(x - 2, y + 12, x - 8, y + 18, b_color);
  Display.gfx_Line(x + 4, y + 10, x + 10, y + 14, b_color);
}

void drawGun(bool firing) {
  int kick = firing ? 4 : 0;
  if (!firing) Display.gfx_CircleFilled(64, 90, 13, BLACK);
  Display.gfx_RectangleFilled(56, 110 + kick, 72, 127 + kick, DARK_GREY);
  Display.gfx_RectangleFilled(63, 100 + kick, 65, 110 + kick, SILVER);
  if (firing) {
    Display.gfx_CircleFilled(64, 90, 10, YELLOW);
    Display.gfx_CircleFilled(64, 90, 5, WHITE);
  }
}

void drawCrosshair(int x, int y, uint16_t color) {
  Display.gfx_Circle(x, y, 5, color);
  uint16_t lineCol = (color == BLACK) ? BLACK : RED;
  Display.gfx_Line(x - 8, y, x + 8, y, lineCol);
  Display.gfx_Line(x, y - 8, x, y + 8, lineCol);
}

void drawYouDied() {
  Display.gfx_Cls();
  Display.gfx_Circle(64, 60, 25, WHITE);
  Display.gfx_Line(54, 50, 60, 56, WHITE);
  Display.gfx_Line(60, 50, 54, 56, WHITE);
  Display.gfx_Line(68, 50, 74, 56, WHITE);
  Display.gfx_Line(74, 50, 68, 56, WHITE);
  Display.gfx_Line(54, 75, 74, 75, WHITE);

  Display.txt_FontID(2);
  printCentered(11, "YOU DIED", 2);
  Display.txt_FontID(0);
}

void drawChaseIntro() {
  Display.gfx_Cls();
  strip.setPixelColor(0, strip.Color(255, 0, 0));
  strip.show();

  Display.txt_FontID(2);
  printCentered(1, "ALARM", 2);
  printCentered(3, "TRIPPED!", 2);
  Display.txt_FontID(0);

  printCentered(8,  "Get to the van!", 1);
  printCentered(10, "Shoot the cops!", 1);
  printCentered(14, "BTN: start chase", 1);

  while (digitalRead(PIN_CONFIRM) == HIGH) { delay(10); }
  while (digitalRead(PIN_CONFIRM) == LOW);
  delay(200);
}

bool runChaseMode() {
  int hp    = PLAYER_MAX_HP;
  int ammo  = MAX_AMMO;
  int kills = 0;
  int cx = 64, cy = 64, oldCX = 64, oldCY = 64;
  int tx = random(15, 110), ty = random(25, 75);

  unsigned long lastFire        = millis();
  unsigned long enemyFlashTimer = 0;
  unsigned long playerFlashTimer = 0;
  bool enemyFlashActive  = false;
  bool playerFlashActive = false;
  bool lastBtnState = digitalRead(PIN_CONFIRM);

  Display.gfx_Cls();
  drawGun(false);
  drawPoliceOfficer(tx, ty, BLUE);
  drawCrosshair(cx, cy, RED);

  while (kills <= TOTAL_POLICE && hp > 0) {
    updateChaseLED(hp);

    oldCX = cx; oldCY = cy;
    bool moved = false;
    if (!digitalRead(PIN_UP))    { cy -= CROSSHAIR_SPEED; moved = true; }
    if (!digitalRead(PIN_DOWN))  { cy += CROSSHAIR_SPEED; moved = true; }
    if (!digitalRead(PIN_LEFT))  { cx -= CROSSHAIR_SPEED; moved = true; }
    if (!digitalRead(PIN_RIGHT)) { cx += CROSSHAIR_SPEED; moved = true; }

    if (moved) {
      cx = constrain(cx, 8, 120);
      cy = constrain(cy, 12, 95);
      drawCrosshair(oldCX, oldCY, BLACK);
      if (oldCX > tx - 12 && oldCX < tx + 12 && oldCY > ty - 12 && oldCY < ty + 18) {
        drawPoliceOfficer(tx, ty, BLUE);
      }
      drawCrosshair(cx, cy, RED);
    }

    int fireDelay = 4000 - (kills * 150);
if (fireDelay < 1500) fireDelay = 1500;

    if (millis() - lastFire > fireDelay) {
      hp--;
      Display.gfx_RectangleFilled(0, 0, 127, 10, RED);
      delay(60);
      Display.gfx_RectangleFilled(0, 0, 127, 10, BLACK);
      enemyFlashActive = true;
      enemyFlashTimer  = millis();
      lastFire         = millis();
      Display.gfx_CircleFilled(tx + 10, ty + 5, 6, YELLOW);
      if (hp <= 0) return false;
    }

    if (enemyFlashActive && (millis() - enemyFlashTimer > 100)) {
      enemyFlashActive = false;
      Display.gfx_RectangleFilled(tx + 3, ty - 2, tx + 18, ty + 12, BLACK);
      drawPoliceOfficer(tx, ty, BLUE);
      drawCrosshair(cx, cy, RED);
    }

    bool currentBtnState = digitalRead(PIN_CONFIRM);
    if (currentBtnState == LOW && lastBtnState == HIGH) {
      if (ammo > 0) {
        ammo--;
        playerFlashActive = true;
        playerFlashTimer  = millis();
        drawGun(true);

        if (cx > tx - 10 && cx < tx + 10 && cy > ty - 12 && cy < ty + 18) {
          kills++;
          drawCrosshair(cx, cy, BLACK);
          drawPoliceOfficer(tx, ty, BLACK);
          drawDeadPolice(tx, ty, false);
          delay(400);
          drawDeadPolice(tx, ty, true);

          // --- FIX 2: Only spawn next officer if there are more to kill ---
          if (kills < TOTAL_POLICE) {
            tx = random(15, 110);
            ty = random(25, 75);
            drawPoliceOfficer(tx, ty, BLUE);
            drawCrosshair(cx, cy, RED);
            lastFire = millis();
          }
        }
      }
    }
    lastBtnState = currentBtnState;

    if (playerFlashActive && (millis() - playerFlashTimer > 100)) {
      playerFlashActive = false;
      drawGun(false);
      drawCrosshair(cx, cy, RED);
    }

    Display.txt_MoveCursor(0, 0);
    char buf[22];
    sprintf(buf, "HP:%d AM:%02d K:%d/%d", hp, ammo, kills, TOTAL_POLICE);
    Display.putstr(buf);
    delay(10);
  }
  return (hp > 0);
}

// ==========================================
//     MAIN SYSTEM: START + WIN/LOSS LOOP
// ==========================================

void setup() {
  Serial.begin(115200);
  Serial1.begin(9600, SERIAL_8N1, 20, 21);

  pinMode(RESET_PIN, OUTPUT);
  digitalWrite(RESET_PIN, LOW); delay(100); digitalWrite(RESET_PIN, HIGH); delay(500);

  pinMode(PIN_UP,      INPUT_PULLUP);
  pinMode(PIN_CENTER,  INPUT_PULLUP);
  pinMode(PIN_LEFT,    INPUT_PULLUP);
  pinMode(PIN_DOWN,    INPUT_PULLUP);
  pinMode(PIN_RIGHT,   INPUT_PULLUP);
  pinMode(PIN_CONFIRM, INPUT_PULLUP);

  strip.begin();
  strip.setPixelColor(0, strip.Color(0, 0, 255));
  strip.show();

  randomSeed(analogRead(0));
}

void loop() {
  drawIntro();

  for (int stg = 1; stg <= 3; stg++) {
    if (!runStage(stg)) {
      showPolice();
      return;
    }
  }

  drawChaseIntro();

  if (runChaseMode()) {
    showWin();
  } else {
    drawYouDied();
    delay(4000);
  }
}
