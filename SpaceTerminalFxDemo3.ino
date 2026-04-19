#include <Arduboy2.h>

Arduboy2 arduboy;

// ------------------------------------------------------------
// Space Terminal FX Demo - Version 3
// Autoplay mini-cinema demo with more scenes, more text,
// more procedural visuals, and no sound.
//
// Controls:
//   A      = replay on end screen
//   B      = next scene
//   LEFT   = previous scene
//   RIGHT  = next scene
// ------------------------------------------------------------

enum Scene {
  SCENE_BOOT,
  SCENE_SIGNAL,
  SCENE_BRIEFING,
  SCENE_CRAWL,
  SCENE_STARMAP,
  SCENE_FLYBY,
  SCENE_SCANLOCK,
  SCENE_DOGFIGHT,
  SCENE_APPROACH,
  SCENE_BATTLERUN,
  SCENE_ESCAPE,
  SCENE_VICTORY,
  SCENE_END
};

Scene currentScene = SCENE_BOOT;
uint32_t sceneStart = 0;
uint32_t lastStep = 0;
uint32_t lastEvent = 0;

struct Star {
  int16_t x;
  int16_t y;
  uint8_t speed;
};

const uint8_t STAR_COUNT = 28;
Star stars[STAR_COUNT];

struct Laser {
  int16_t x;
  int16_t y;
  int8_t vx;
  int8_t vy;
  uint8_t life;
  bool active;
};

const uint8_t LASER_COUNT = 10;
Laser lasers[LASER_COUNT];

struct Debris {
  int16_t x;
  int16_t y;
  int8_t vx;
  int8_t vy;
  uint8_t life;
  bool active;
};

const uint8_t DEBRIS_COUNT = 8;
Debris debris[DEBRIS_COUNT];

// Shared scene state
int16_t crawlY = 64;
uint8_t mapPulse = 0;
uint8_t battlePhase = 0;
int16_t scanLineY = 10;
uint8_t briefingCursor = 0;

// Object positions
int16_t heroX = 10;
int16_t heroY = 34;
int16_t enemy1X = 108;
int16_t enemy1Y = 18;
int16_t enemy2X = 100;
int16_t enemy2Y = 46;
int16_t stationX = 96;
int16_t stationY = 32;
int16_t escapeX = -18;
int16_t escortX1 = 170;
int16_t escortX2 = 205;

// Crawl text
const char line0[]  PROGMEM = "**G.L.O.A.T. port**";
const char line1[]  PROGMEM = "";
const char line2[]  PROGMEM = "A period of conflict";
const char line3[]  PROGMEM = "has spread across the";
const char line4[]  PROGMEM = "outer systems...";
const char line5[]  PROGMEM = "";
const char line6[]  PROGMEM = "A lone courier";
const char line7[]  PROGMEM = "carries stolen";
const char line8[]  PROGMEM = "station plans through";
const char line9[]  PROGMEM = "enemy space.";
const char line10[] PROGMEM = "";
const char line11[] PROGMEM = "Enemy patrols";
const char line12[] PROGMEM = "close in.";
const char line13[] PROGMEM = "One run may";
const char line14[] PROGMEM = "decide all.";
const char line15[] PROGMEM = "";
const char line16[] PROGMEM = "";
const char line17[] PROGMEM = "";
const char line18[] PROGMEM = "";
const char line19[] PROGMEM = "";
const char line20[] PROGMEM = "";

const char *const crawlLines[] PROGMEM = {
  line0,  line1,  line2,  line3,  line4,
  line5,  line6,  line7,  line8,  line9,
  line10, line11, line12, line13, line14,
  line15, line16, line17, line18, line19,
  line20
};

const uint8_t CRAWL_LINE_COUNT = sizeof(crawlLines) / sizeof(crawlLines[0]);

void resetStars() {
  for (uint8_t i = 0; i < STAR_COUNT; ++i) {
    stars[i].x = random(0, WIDTH);
    stars[i].y = random(0, HEIGHT);
    stars[i].speed = random(1, 4);
  }
}

void resetLasers() {
  for (uint8_t i = 0; i < LASER_COUNT; ++i) {
    lasers[i].active = false;
    lasers[i].life = 0;
  }
}

void resetDebris() {
  for (uint8_t i = 0; i < DEBRIS_COUNT; ++i) {
    debris[i].active = false;
    debris[i].life = 0;
  }
}

void spawnLaser(int16_t x, int16_t y, int8_t vx, int8_t vy) {
  for (uint8_t i = 0; i < LASER_COUNT; ++i) {
    if (!lasers[i].active) {
      lasers[i].x = x;
      lasers[i].y = y;
      lasers[i].vx = vx;
      lasers[i].vy = vy;
      lasers[i].life = 18;
      lasers[i].active = true;
      return;
    }
  }
}

void spawnDebris(int16_t x, int16_t y, int8_t vx, int8_t vy, uint8_t life) {
  for (uint8_t i = 0; i < DEBRIS_COUNT; ++i) {
    if (!debris[i].active) {
      debris[i].x = x;
      debris[i].y = y;
      debris[i].vx = vx;
      debris[i].vy = vy;
      debris[i].life = life;
      debris[i].active = true;
      return;
    }
  }
}

void updateLasers() {
  for (uint8_t i = 0; i < LASER_COUNT; ++i) {
    if (!lasers[i].active) continue;

    lasers[i].x += lasers[i].vx;
    lasers[i].y += lasers[i].vy;

    if (lasers[i].life > 0) lasers[i].life--;

    if (lasers[i].x < 0 || lasers[i].x >= WIDTH ||
        lasers[i].y < 0 || lasers[i].y >= HEIGHT ||
        lasers[i].life == 0) {
      lasers[i].active = false;
    }
  }
}

void drawLasers() {
  for (uint8_t i = 0; i < LASER_COUNT; ++i) {
    if (!lasers[i].active) continue;
    arduboy.drawFastHLine(lasers[i].x, lasers[i].y, 3, WHITE);
  }
}

void updateDebris() {
  for (uint8_t i = 0; i < DEBRIS_COUNT; ++i) {
    if (!debris[i].active) continue;

    debris[i].x += debris[i].vx;
    debris[i].y += debris[i].vy;

    if (debris[i].life > 0) debris[i].life--;

    if (debris[i].x < 0 || debris[i].x >= WIDTH ||
        debris[i].y < 0 || debris[i].y >= HEIGHT ||
        debris[i].life == 0) {
      debris[i].active = false;
    }
  }
}

void drawDebris() {
  for (uint8_t i = 0; i < DEBRIS_COUNT; ++i) {
    if (!debris[i].active) continue;
    arduboy.drawPixel(debris[i].x, debris[i].y, WHITE);
    if ((debris[i].life & 1) == 0) {
      if (debris[i].x + 1 < WIDTH) arduboy.drawPixel(debris[i].x + 1, debris[i].y, WHITE);
    }
  }
}

void updateStars(uint8_t extraSpeed) {
  for (uint8_t i = 0; i < STAR_COUNT; ++i) {
    stars[i].x -= (stars[i].speed + extraSpeed);
    if (stars[i].x < 0) {
      stars[i].x = WIDTH - 1;
      stars[i].y = random(0, HEIGHT);
      stars[i].speed = random(1, 4);
    }
  }
}

void drawStars(uint8_t stretch) {
  for (uint8_t i = 0; i < STAR_COUNT; ++i) {
    if (stretch > 0) {
      arduboy.drawFastHLine(stars[i].x, stars[i].y, stars[i].speed + stretch, WHITE);
    } else {
      arduboy.drawPixel(stars[i].x, stars[i].y, WHITE);
    }
  }
}

void drawShip(int16_t x, int16_t y, bool enemy) {
  if (enemy) {
    arduboy.drawPixel(x, y, WHITE);
    arduboy.drawFastHLine(x - 2, y + 1, 5, WHITE);
    arduboy.drawFastVLine(x, y - 2, 5, WHITE);
    arduboy.drawPixel(x - 3, y + 1, WHITE);
    arduboy.drawPixel(x + 3, y + 1, WHITE);
  } else {
    arduboy.drawFastHLine(x, y, 6, WHITE);
    arduboy.drawFastHLine(x + 1, y - 1, 4, WHITE);
    arduboy.drawFastHLine(x + 2, y - 2, 2, WHITE);
    arduboy.drawPixel(x + 1, y + 1, WHITE);
    arduboy.drawPixel(x + 4, y + 1, WHITE);
  }
}

void drawStation(int16_t x, int16_t y) {
  arduboy.drawCircle(x, y, 12, WHITE);
  arduboy.drawCircle(x, y, 5, WHITE);
  arduboy.drawFastHLine(x - 11, y, 22, WHITE);
  arduboy.drawFastVLine(x, y - 11, 22, WHITE);
  arduboy.drawRect(x + 2, y - 3, 5, 3, WHITE);
}

void drawOverlay(const __FlashStringHelper *label) {
  arduboy.setCursor(0, 0);
  arduboy.print(label);
  arduboy.setCursor(76, 0);
  arduboy.print(F("B>N"));
}

Scene nextScene(Scene s) {
  if (s == SCENE_END) return SCENE_END;
  return (Scene)(s + 1);
}

Scene prevScene(Scene s) {
  if (s == SCENE_BOOT) return SCENE_BOOT;
  return (Scene)(s - 1);
}

void startScene(Scene s) {
  currentScene = s;
  sceneStart = millis();
  lastStep = millis();
  lastEvent = millis();

  switch (s) {
    case SCENE_BOOT:
      crawlY = 64;
      mapPulse = 0;
      battlePhase = 0;
      scanLineY = 10;
      briefingCursor = 0;
      resetStars();
      resetLasers();
      resetDebris();
      heroX = 10;
      heroY = 34;
      enemy1X = 108;
      enemy1Y = 18;
      enemy2X = 100;
      enemy2Y = 46;
      stationX = 96;
      stationY = 32;
      escapeX = -18;
      escortX1 = 170;
      escortX2 = 205;
      break;

    case SCENE_SIGNAL:
      resetStars();
      break;

    case SCENE_BRIEFING:
      briefingCursor = 0;
      break;

    case SCENE_CRAWL:
      crawlY = 64;
      break;

    case SCENE_STARMAP:
      mapPulse = 0;
      break;

    case SCENE_FLYBY:
      resetStars();
      heroX = 12;
      heroY = 24;
      escortX1 = 150;
      escortX2 = 190;
      break;

    case SCENE_SCANLOCK:
      scanLineY = 12;
      break;

    case SCENE_DOGFIGHT:
      resetStars();
      resetLasers();
      heroX = 14;
      heroY = 34;
      enemy1X = 108;
      enemy1Y = 18;
      enemy2X = 104;
      enemy2Y = 46;
      battlePhase = 0;
      break;

    case SCENE_APPROACH:
      resetStars();
      heroX = 10;
      heroY = 32;
      stationX = 118;
      stationY = 32;
      break;

    case SCENE_BATTLERUN:
      resetStars();
      resetLasers();
      heroX = 16;
      heroY = 34;
      stationX = 96;
      stationY = 32;
      battlePhase = 0;
      break;

    case SCENE_ESCAPE:
      resetStars();
      escapeX = -18;
      resetDebris();
      break;

    case SCENE_VICTORY:
      resetStars();
      resetDebris();
      for (uint8_t i = 0; i < DEBRIS_COUNT; ++i) {
        spawnDebris(90 + random(0, 20), 24 + random(-10, 10), -1 - random(0, 2), random(-1, 2), 50 + random(0, 25));
      }
      escapeX = 20;
      break;

    case SCENE_END:
      break;
  }
}

void setup() {
  arduboy.begin();
  arduboy.setFrameRate(30);
  arduboy.initRandomSeed();
  arduboy.clear();
  startScene(SCENE_BOOT);
}

void updateBoot() {
  if (millis() - sceneStart > 3200) {
    startScene(SCENE_SIGNAL);
  }
}

void drawBoot() {
  uint32_t t = millis() - sceneStart;

  arduboy.setCursor(4, 10);
  arduboy.print(F("> INITIALIZING..."));

  if (t > 500) {
    arduboy.setCursor(4, 22);
    arduboy.print(F("> LOADING STAR MAP"));
  }
  if (t > 1100) {
    arduboy.setCursor(4, 34);
    arduboy.print(F("> CHECKING UPLINK"));
  }
  if (t > 1700) {
    arduboy.setCursor(4, 46);
    arduboy.print(F("> READY"));
  }

  if ((t / 250) % 2 == 0) {
    arduboy.fillRect(58, 56, 4, 4, WHITE);
  }
}

void updateSignal() {
  if (millis() - sceneStart > 3000) {
    startScene(SCENE_BRIEFING);
  }
}

void drawSignal() {
  drawOverlay(F("SIGNAL"));

  arduboy.drawRect(8, 12, 112, 44, WHITE);
  arduboy.drawFastHLine(16, 30, 10, WHITE);
  arduboy.drawFastHLine(30, 30, 8, WHITE);
  arduboy.drawFastHLine(42, 28, 12, WHITE);
  arduboy.drawFastHLine(58, 34, 9, WHITE);
  arduboy.drawFastHLine(72, 24, 11, WHITE);
  arduboy.drawFastHLine(88, 31, 10, WHITE);
  arduboy.drawFastHLine(102, 27, 8, WHITE);

  arduboy.setCursor(18, 18);
  arduboy.print(F("INCOMING BURST"));
  arduboy.setCursor(18, 42);
  arduboy.print(F("DECODE PRIORITY 1"));
}

void updateBriefing() {
  uint32_t now = millis();
  if (now - lastStep > 350) {
    lastStep = now;
    briefingCursor++;
    if (briefingCursor > 4) briefingCursor = 4;
  }

  if (now - sceneStart > 3200) {
    startScene(SCENE_CRAWL);
  }
}

void drawBriefing() {
  drawOverlay(F("BRIEF"));

  arduboy.drawRect(8, 10, 112, 46, WHITE);
  arduboy.setCursor(14, 16);
  arduboy.print(F("MISSION PROFILE"));

  if (briefingCursor >= 1) {
    arduboy.setCursor(14, 26);
    arduboy.print(F("> ROUTE: OUTER ARC"));
  }
  if (briefingCursor >= 2) {
    arduboy.setCursor(14, 34);
    arduboy.print(F("> TARGET: STATION"));
  }
  if (briefingCursor >= 3) {
    arduboy.setCursor(14, 42);
    arduboy.print(F("> RETURN WINDOW LOW"));
  }
  if ((millis() / 250) % 2 == 0) {
    arduboy.fillRect(108, 48, 4, 4, WHITE);
  }
}

void updateCrawl() {
  uint32_t now = millis();
  if (now - lastStep >= 80) {
    crawlY--;
    lastStep = now;
  }

  if (crawlY < -220) {
    startScene(SCENE_STARMAP);
  }
}

void drawCrawl() {
  arduboy.setCursor(20, 0);
  arduboy.print(F("SPACE TERMINAL"));

  for (uint8_t i = 0; i < CRAWL_LINE_COUNT; ++i) {
    char buffer[25];
    strcpy_P(buffer, (PGM_P)pgm_read_ptr(&crawlLines[i]));
    int16_t y = crawlY + i * 10;

    if (y > -8 && y < HEIGHT) {
      int16_t x = (WIDTH - (int16_t)strlen(buffer) * 6) / 2;
      arduboy.setCursor(x, y);
      arduboy.print(buffer);
    }
  }
}

void updateStarMap() {
  uint32_t now = millis();
  if (now - lastStep >= 120) {
    mapPulse = (mapPulse + 1) % 6;
    lastStep = now;
  }

  if (now - sceneStart > 4200) {
    startScene(SCENE_FLYBY);
  }
}

void drawStarMap() {
  drawOverlay(F("STARMAP"));

  arduboy.fillCircle(20, 24, 2, WHITE);
  arduboy.fillCircle(42, 18, 2, WHITE);
  arduboy.fillCircle(64, 30, 2, WHITE);
  arduboy.fillCircle(88, 20, 2, WHITE);
  arduboy.fillCircle(102, 40, 2, WHITE);
  arduboy.fillCircle(36, 46, 2, WHITE);

  arduboy.drawLine(20, 24, 42, 18, WHITE);
  arduboy.drawLine(42, 18, 64, 30, WHITE);
  arduboy.drawLine(64, 30, 88, 20, WHITE);
  arduboy.drawLine(64, 30, 102, 40, WHITE);
  arduboy.drawLine(20, 24, 36, 46, WHITE);
  arduboy.drawLine(36, 46, 64, 30, WHITE);

  arduboy.drawCircle(102, 40, 4 + mapPulse, WHITE);

  arduboy.setCursor(6, 54);
  arduboy.print(F("TARGET: BATTLE STATION"));
}

void updateFlyby() {
  updateStars(0);

  heroX += 1;
  escortX1 -= 2;
  escortX2 -= 2;

  if (millis() - sceneStart > 4300) {
    startScene(SCENE_SCANLOCK);
  }
}

void drawFlyby() {
  drawStars(0);
  drawOverlay(F("TRACK"));

  drawShip(heroX, heroY, false);
  drawShip(escortX1, 18, true);
  drawShip(escortX2, 44, true);

  arduboy.setCursor(2, 56);
  arduboy.print(F("CONTACTS CLOSING"));
}

void updateScanLock() {
  uint32_t now = millis();

  if (now - lastStep > 70) {
    lastStep = now;
    scanLineY += 2;
    if (scanLineY > 50) scanLineY = 12;
  }

  if (now - sceneStart > 2600) {
    startScene(SCENE_DOGFIGHT);
  }
}

void drawScanLock() {
  drawOverlay(F("LOCK"));

  arduboy.drawRect(16, 10, 96, 44, WHITE);
  arduboy.drawRect(54, 20, 22, 16, WHITE);
  arduboy.drawFastHLine(24, scanLineY, 80, WHITE);
  arduboy.drawFastHLine(60, 28, 10, WHITE);
  arduboy.drawFastVLine(65, 23, 10, WHITE);
  arduboy.drawCircle(65, 28, 10, WHITE);

  arduboy.setCursor(18, 42);
  arduboy.print(F("LOCK STABLE"));
}

void updateDogfight() {
  updateStars(1);
  updateLasers();

  uint32_t now = millis();

  if (now - lastEvent > 240) {
    lastEvent = now;
    battlePhase++;

    switch (battlePhase % 6) {
      case 0:
        spawnLaser(heroX + 8, heroY - 1, 3, -1);
        break;
      case 1:
        spawnLaser(enemy1X - 4, enemy1Y + 1, -3, 1);
        break;
      case 2:
        spawnLaser(heroX + 8, heroY + 1, 3, 1);
        break;
      case 3:
        spawnLaser(enemy2X - 4, enemy2Y + 1, -3, -1);
        break;
      case 4:
        enemy1Y += (enemy1Y < 24) ? 2 : -2;
        break;
      case 5:
        enemy2Y += (enemy2Y > 38) ? -2 : 2;
        break;
    }
  }

  if (now - sceneStart > 5200) {
    startScene(SCENE_APPROACH);
  }
}

void drawDogfight() {
  drawStars(1);
  drawOverlay(F("DOGFIGHT"));

  drawShip(heroX, heroY, false);
  drawShip(enemy1X, enemy1Y, true);
  drawShip(enemy2X, enemy2Y, true);

  drawLasers();
  arduboy.drawRect(94, 12, 20, 14, WHITE);
}

void updateApproach() {
  updateStars(2);

  if (stationX > 80) stationX--;
  if (heroX < 26) heroX++;

  if (millis() - sceneStart > 4200) {
    startScene(SCENE_BATTLERUN);
  }
}

void drawApproach() {
  drawStars(2);
  drawOverlay(F("APPROACH"));

  drawShip(heroX, heroY, false);
  drawStation(stationX, stationY);

  arduboy.setCursor(4, 56);
  arduboy.print(F("VECTOR TO EXHAUST PORT"));
}

void updateBattleRun() {
  updateStars(2);
  updateLasers();

  uint32_t now = millis();

  if (now - lastEvent > 220) {
    lastEvent = now;
    battlePhase++;

    switch (battlePhase % 7) {
      case 0:
        spawnLaser(heroX + 8, heroY, 3, 0);
        break;
      case 1:
        spawnLaser(heroX + 8, heroY - 1, 3, -1);
        break;
      case 2:
        spawnLaser(heroX + 8, heroY + 1, 3, 1);
        break;
      case 3:
        spawnLaser(stationX - 10, stationY - 6, -3, -1);
        break;
      case 4:
        spawnLaser(stationX - 10, stationY + 6, -3, 1);
        break;
      case 5:
        if (heroY > 24) heroY--;
        break;
      case 6:
        if (heroY < 38) heroY++;
        break;
    }
  }

  if (now - sceneStart > 5200) {
    startScene(SCENE_ESCAPE);
  }
}

void drawBattleRun() {
  drawStars(2);
  drawOverlay(F("RUN"));

  drawShip(heroX, heroY, false);
  drawStation(stationX, stationY);
  drawLasers();

  if (((millis() - sceneStart) / 180) % 2 == 0) {
    arduboy.drawCircle(stationX + 2, stationY - 1, 4, WHITE);
  }

  arduboy.setCursor(2, 56);
  arduboy.print(F("PAYLOAD AWAY"));
}

void updateEscape() {
  updateStars(3);

  escapeX += 2;
  if (escapeX > 34) escapeX = 34;

  if (millis() - sceneStart > 3400) {
    startScene(SCENE_VICTORY);
  }
}

void drawEscape() {
  drawStars(3);
  drawOverlay(F("ESCAPE"));

  drawShip(escapeX, 28, false);

  uint8_t r = 6 + ((millis() - sceneStart) / 120) % 10;
  arduboy.drawCircle(98, 32, r, WHITE);
  arduboy.drawCircle(98, 32, r / 2, WHITE);

  arduboy.setCursor(6, 56);
  arduboy.print(F("TARGET DESTABILIZING"));
}

void updateVictory() {
  updateStars(1);
  updateDebris();

  uint32_t now = millis();

  if (now - lastEvent > 260) {
    lastEvent = now;
    spawnDebris(92 + random(0, 12), 28 + random(-8, 8), -1 - random(0, 2), random(-1, 2), 30 + random(0, 20));
  }

  if (now - sceneStart > 3400) {
    startScene(SCENE_END);
  }
}

void drawVictory() {
  drawStars(1);
  drawOverlay(F("VICTORY"));

  drawShip(escapeX, 20, false);
  drawDebris();

  arduboy.setCursor(8, 42);
  arduboy.print(F("UPLINK RESTORED"));
  arduboy.setCursor(8, 52);
  arduboy.print(F("ENEMY SIGNAL FADING"));
}

void updateEnd() {
  if (arduboy.justPressed(A_BUTTON)) {
    startScene(SCENE_BOOT);
  }
}

void drawEnd() {
  arduboy.setCursor(22, 10);
  arduboy.print(F("TRANSMISSION"));

  arduboy.setCursor(34, 20);
  arduboy.print(F("COMPLETE"));

  arduboy.setCursor(12, 36);
  arduboy.print(F("RIGHT/LEFT = SCENES"));

  arduboy.setCursor(26, 48);
  arduboy.print(F("A = REPLAY"));
}

void handleSceneControls() {
  if (arduboy.justPressed(B_BUTTON) && currentScene != SCENE_END) {
    startScene(nextScene(currentScene));
    return;
  }

  if (arduboy.justPressed(RIGHT_BUTTON) && currentScene != SCENE_END) {
    startScene(nextScene(currentScene));
    return;
  }

  if (arduboy.justPressed(LEFT_BUTTON) && currentScene != SCENE_BOOT) {
    startScene(prevScene(currentScene));
    return;
  }
}

void updateScene() {
  switch (currentScene) {
    case SCENE_BOOT:
      updateBoot();
      break;
    case SCENE_SIGNAL:
      updateSignal();
      break;
    case SCENE_BRIEFING:
      updateBriefing();
      break;
    case SCENE_CRAWL:
      updateCrawl();
      break;
    case SCENE_STARMAP:
      updateStarMap();
      break;
    case SCENE_FLYBY:
      updateFlyby();
      break;
    case SCENE_SCANLOCK:
      updateScanLock();
      break;
    case SCENE_DOGFIGHT:
      updateDogfight();
      break;
    case SCENE_APPROACH:
      updateApproach();
      break;
    case SCENE_BATTLERUN:
      updateBattleRun();
      break;
    case SCENE_ESCAPE:
      updateEscape();
      break;
    case SCENE_VICTORY:
      updateVictory();
      break;
    case SCENE_END:
      updateEnd();
      break;
  }
}

void drawScene() {
  switch (currentScene) {
    case SCENE_BOOT:
      drawBoot();
      break;
    case SCENE_SIGNAL:
      drawSignal();
      break;
    case SCENE_BRIEFING:
      drawBriefing();
      break;
    case SCENE_CRAWL:
      drawCrawl();
      break;
    case SCENE_STARMAP:
      drawStarMap();
      break;
    case SCENE_FLYBY:
      drawFlyby();
      break;
    case SCENE_SCANLOCK:
      drawScanLock();
      break;
    case SCENE_DOGFIGHT:
      drawDogfight();
      break;
    case SCENE_APPROACH:
      drawApproach();
      break;
    case SCENE_BATTLERUN:
      drawBattleRun();
      break;
    case SCENE_ESCAPE:
      drawEscape();
      break;
    case SCENE_VICTORY:
      drawVictory();
      break;
    case SCENE_END:
      drawEnd();
      break;
  }
}

void loop() {
  if (!arduboy.nextFrame()) return;

  arduboy.pollButtons();
  handleSceneControls();
  updateScene();

  arduboy.clear();
  drawScene();
  arduboy.display();
}