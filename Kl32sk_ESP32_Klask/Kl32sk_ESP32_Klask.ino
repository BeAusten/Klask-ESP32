#include <MCUFRIEND_kbv.h>
#include <Adafruit_GFX.h>
#include <math.h>
#include <string.h>

// ============================================================================
// KLASK 3.8 - GITHUB EDITION
// Two-player arcade game for ESP32-WROOM-32 and MCUFRIEND TFT (ID 0x9487).
// All editable gameplay settings are grouped below.
// ============================================================================

// ------------------------------ DISPLAY COLORS ------------------------------
const uint16_t COLOR_BLACK = 0x0000;
const uint16_t COLOR_WHITE = 0xFFFF;
const uint16_t COLOR_BLUE = 0x07FF;
const uint16_t COLOR_ORANGE = 0xFD20;
const uint16_t COLOR_YELLOW = 0xFFE0;
const uint16_t COLOR_FIELD_GREEN = 0x1BCB;
const uint16_t COLOR_DARK_BACKGROUND = 0x0147;
const uint16_t COLOR_CENTER_LINE = 0xA71C;
const uint16_t COLOR_GRAY = 0x8410;
const uint16_t COLOR_RED = 0xF800;
const uint16_t COLOR_BRIGHT_GREEN = 0x07E0;

// ---------------------------- DISPLAY GEOMETRY ------------------------------
const int DISPLAY_WIDTH = 320;
const int DISPLAY_HEIGHT = 480;
const int FIELD_LEFT = 8;
const int FIELD_RIGHT = 254;
const int FIELD_TOP = 8;
const int FIELD_BOTTOM = 471;
const int FIELD_CENTER_Y = 240;
const int GOAL_CENTER_X = 132;
const int TOP_GOAL_CENTER_Y = 36;
const int BOTTOM_GOAL_CENTER_Y = 444;
const float GOAL_RADIUS = 15.0f;
const int SIDEBAR_LEFT = 256;

// ---------------------------- JOYSTICK SETTINGS -----------------------------
const int PLAYER_X_PINS[2] = {34, 36};
const int PLAYER_Y_PINS[2] = {35, 39};
const bool INVERT_PLAYER_X[2] = {false, false};
const bool INVERT_PLAYER_Y[2] = {true, true};
const int JOYSTICK_DEADZONE = 110;
const int READY_MOVEMENT_THRESHOLD = 550;
const float JOYSTICK_FULL_RANGE = 1850.0f;
const float JOYSTICK_LINEAR_RESPONSE = 0.65f;
const float JOYSTICK_CURVED_RESPONSE = 0.35f;
const float MENU_CENTER_THRESHOLD = 0.18f;
const float MENU_ACTION_THRESHOLD = 0.65f;
const unsigned long MENU_ACTION_COOLDOWN_MS = 250;
const int CALIBRATION_SAMPLES = 40;
const int CALIBRATION_SAMPLE_DELAY_MS = 5;

// ------------------------------- GAME PHYSICS -------------------------------
const float PLAYER_RADIUS = 11.0f;
const float BALL_RADIUS = 7.0f;
const float MAGNET_RADIUS = 5.0f;
const float PLAYER_MOVEMENT_SPEED = 390.0f;
const float MAX_BALL_SPEED = 520.0f;
const float CENTER_CONTROL_LOSS_SPEED = 320.0f;
const float PLAYER_BALL_COLLISION_MULTIPLIER = 1.38f;
const float BALL_WALL_BOUNCE = 0.88f;
const float BALL_FRICTION = 0.991f;
const float BALL_STOP_SPEED = 0.8f;
const int BALL_PHYSICS_SUBSTEPS = 3;

// ----------------------------- MAGNET PHYSICS -------------------------------
// A free magnet begins to accelerate only within 50 pixels of a player.
// The attraction is weakest at the edge and stronger at close range.
const float MAGNET_ATTRACTION_RANGE = 50.0f;
const float MAGNET_ATTRACTION_FORCE = 900.0f;
const float MAGNET_MINIMUM_PULL = 35.0f;
const float MAX_MAGNET_SPEED = 145.0f;
const float MAGNET_FRICTION = 0.975f;
const float MAGNET_BALL_IMPULSE_MULTIPLIER = 1.10f;
const float MAGNET_BALL_REACTION_MULTIPLIER = 0.45f;
const float MAGNET_WALL_BOUNCE = 0.50f;
const float MAGNET_STOP_SPEED = 1.0f;
const float MAGNET_ATTACHMENT_EXTRA_DISTANCE = 2.0f;

// ---------------------------- TIMING AND SCORING ----------------------------
const int POINTS_TO_WIN = 6;
const unsigned long FRAME_INTERVAL_MS = 33;
const unsigned long COUNTDOWN_STEP_MS = 500;
const unsigned long POINT_DISPLAY_MS = 2000;
const unsigned long POINT_SKIP_DELAY_MS = 350;
const unsigned long WIN_SCREEN_MINIMUM_MS = 1200;
const float MAX_FRAME_DELTA_SECONDS = 0.065f;

// ------------------------------ START POSITIONS -----------------------------
const float START_PLAYER_X[2] = {35.0f, 227.0f};
const float START_PLAYER_Y[2] = {44.0f, 435.0f};
const float START_BALL_X[2] = {61.0f, 201.0f};
const float START_BALL_Y[2] = {75.0f, 404.0f};
const float START_MAGNET_X[3] = {67.0f, 132.0f, 197.0f};
const float START_MAGNET_Y = 240.0f;

// ---------------------------- PLAYER COLOR PALETTE --------------------------
const uint16_t AVAILABLE_PLAYER_COLORS[8] = {
  COLOR_BLUE, COLOR_ORANGE, 0xF81F, 0x781F,
  COLOR_BRIGHT_GREEN, COLOR_RED, COLOR_YELLOW, COLOR_WHITE
};
const char* const AVAILABLE_COLOR_NAMES[8] = {
  "BLUE", "ORANGE", "PINK", "PURPLE", "GREEN", "RED", "YELLOW", "WHITE"
};
const int NUMBER_OF_PLAYER_COLORS = 8;

// ------------------------------ GAME STRUCTURES -----------------------------
struct PlayerState {
  float positionX;
  float positionY;
  float velocityX;
  float velocityY;
};

struct MagnetState {
  float positionX;
  float positionY;
  float velocityX;
  float velocityY;
  int attachedPlayer;  // -1: free, 0: top player, 1: bottom player.
};

// Explicit declarations help Arduino IDE with user-defined structure types.
void resolvePlayerBallCollision(PlayerState &player);
void resolveBallMagnetCollision(MagnetState &magnet);
void applyMagnetAttraction(MagnetState &magnet, float elapsedSeconds);

// ------------------------------- GAME VARIABLES -----------------------------
MCUFRIEND_kbv display;
PlayerState players[2];
MagnetState magnets[3];
float ballPositionX = 0.0f;
float ballPositionY = 0.0f;
float ballVelocityX = 0.0f;
float ballVelocityY = 0.0f;
int joystickCenterX[2] = {2048, 2048};
int joystickCenterY[2] = {2048, 2048};
int joystickReadingX[2] = {2048, 2048};
int joystickReadingY[2] = {2048, 2048};
int selectedColorIndex[2] = {0, 1};
int playerScores[2] = {0, 0};
unsigned int sessionMatchWins[2] = {0, 0};
int servingPlayer = 0;
uint16_t currentBorderColor = COLOR_WHITE;

enum GameScreen { SCREEN_MAIN_MENU, SCREEN_COUNTDOWN, SCREEN_PLAYING,
                  SCREEN_POINT_PAUSE, SCREEN_WINNER };
GameScreen currentScreen = SCREEN_MAIN_MENU;

bool menuPlayerReady[2] = {false, false};
bool menuJoystickReturnedToCenter[2] = {false, false};
unsigned long lastMenuActionMs[2] = {0, 0};
bool countdownPlayerReady[2] = {false, false};
int countdownValue = 10;
unsigned long countdownLastStepMs = 0;
unsigned long pointPauseStartMs = 0;
unsigned long winnerScreenStartMs = 0;
unsigned long previousFrameMs = 0;
unsigned long fpsMeasurementStartMs = 0;
unsigned int renderedFrames = 0;
bool winnerJoystickWasCentered = false;
int joystickXAtPoint[2] = {0, 0};
int joystickYAtPoint[2] = {0, 0};
char lastPointReason[16] = "GOAL";

// --------------------------- FAST TILE RENDERING ----------------------------
// Only changed 32x32 tiles are transferred to the TFT.
const int TILE_SIZE = 32;
const int TILE_COLUMN_COUNT = 8;
const int TILE_ROW_COUNT = 15;
GFXcanvas16 tileCanvas(TILE_SIZE, TILE_SIZE);
bool dirtyTiles[TILE_ROW_COUNT][TILE_COLUMN_COUNT];
float previousObjectX[6];
float previousObjectY[6];

// Sidebar text is rendered horizontally in RAM, then rotated 90 degrees.
const int ROTATED_TEXT_SOURCE_WIDTH = 128;
const int ROTATED_TEXT_SOURCE_HEIGHT = 52;
GFXcanvas16 sidebarTextCanvas(ROTATED_TEXT_SOURCE_WIDTH, ROTATED_TEXT_SOURCE_HEIGHT);
uint16_t rotatedTextPixels[ROTATED_TEXT_SOURCE_WIDTH * ROTATED_TEXT_SOURCE_HEIGHT];

// ============================================================================
// MATH AND INPUT HELPERS
// ============================================================================
float clampFloat(float value, float minimum, float maximum) {
  if (value < minimum) return minimum;
  if (value > maximum) return maximum;
  return value;
}

float squaredDistance(float x1, float y1, float x2, float y2) {
  float differenceX = x1 - x2;
  float differenceY = y1 - y2;
  return differenceX * differenceX + differenceY * differenceY;
}

float vectorLength(float x, float y) {
  return sqrtf(x * x + y * y);
}

uint16_t getPlayerColor(int playerIndex) {
  return AVAILABLE_PLAYER_COLORS[selectedColorIndex[playerIndex]];
}

void readBothJoysticks() {
  for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
    joystickReadingX[playerIndex] = analogRead(PLAYER_X_PINS[playerIndex]);
    joystickReadingY[playerIndex] = analogRead(PLAYER_Y_PINS[playerIndex]);
  }
}

void calibrateJoystickCenters() {
  long sumX[2] = {0, 0};
  long sumY[2] = {0, 0};

  for (int sample = 0; sample < CALIBRATION_SAMPLES; sample++) {
    readBothJoysticks();
    for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
      sumX[playerIndex] += joystickReadingX[playerIndex];
      sumY[playerIndex] += joystickReadingY[playerIndex];
    }
    delay(CALIBRATION_SAMPLE_DELAY_MS);
  }

  for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
    joystickCenterX[playerIndex] = sumX[playerIndex] / CALIBRATION_SAMPLES;
    joystickCenterY[playerIndex] = sumY[playerIndex] / CALIBRATION_SAMPLES;
  }
}

float normalizedJoystickAxis(int rawValue, int centerValue) {
  float difference = rawValue - centerValue;
  float magnitude = fabsf(difference);
  if (magnitude < JOYSTICK_DEADZONE) return 0.0f;

  float strength = (magnitude - JOYSTICK_DEADZONE) /
                   (JOYSTICK_FULL_RANGE - JOYSTICK_DEADZONE);
  strength = clampFloat(strength, 0.0f, 1.0f);
  float response = JOYSTICK_LINEAR_RESPONSE * strength +
                   JOYSTICK_CURVED_RESPONSE * strength * strength;
  return difference < 0.0f ? -response : response;
}

bool hasPlayerMovedJoystick(int playerIndex, int threshold) {
  return abs(joystickReadingX[playerIndex] - joystickCenterX[playerIndex]) > threshold ||
         abs(joystickReadingY[playerIndex] - joystickCenterY[playerIndex]) > threshold;
}

// ============================================================================
// ROTATED SIDEBAR TEXT
// ============================================================================
void drawRotatedSidebarText(const char* text, int startY, int regionLength,
                            int fontSize, uint16_t textColor) {
  regionLength = constrain(regionLength, 1, ROTATED_TEXT_SOURCE_WIDTH);
  sidebarTextCanvas.fillScreen(COLOR_DARK_BACKGROUND);
  sidebarTextCanvas.setTextWrap(false);
  sidebarTextCanvas.setTextSize(fontSize);
  sidebarTextCanvas.setTextColor(textColor);

  int textWidth = strlen(text) * 6 * fontSize;
  int textHeight = 8 * fontSize;
  int textX = (regionLength - textWidth) / 2;
  int textY = (ROTATED_TEXT_SOURCE_HEIGHT - textHeight) / 2;
  sidebarTextCanvas.setCursor(textX < 0 ? 0 : textX, textY);
  sidebarTextCanvas.print(text);

  uint16_t* originalPixels = sidebarTextCanvas.getBuffer();
  for (int row = 0; row < regionLength; row++) {
    for (int column = 0; column < ROTATED_TEXT_SOURCE_HEIGHT; column++) {
      int sourceX = row;
      int sourceY = ROTATED_TEXT_SOURCE_HEIGHT - 1 - column;
      rotatedTextPixels[row * ROTATED_TEXT_SOURCE_HEIGHT + column] =
        originalPixels[sourceY * ROTATED_TEXT_SOURCE_WIDTH + sourceX];
    }
  }

  display.setAddrWindow(263, startY,
                        263 + ROTATED_TEXT_SOURCE_HEIGHT - 1,
                        startY + regionLength - 1);
  display.pushColors(rotatedTextPixels,
                     ROTATED_TEXT_SOURCE_HEIGHT * regionLength, true);
}

void drawSidebarMessage(const char* message, uint16_t color, int fontSize) {
  drawRotatedSidebarText(message, 205, 70, fontSize, color);
  display.fillCircle(288, 195, 5,
                     countdownPlayerReady[0] ? COLOR_BRIGHT_GREEN : COLOR_RED);
  display.fillCircle(288, 285, 5,
                     countdownPlayerReady[1] ? COLOR_BRIGHT_GREEN : COLOR_RED);
}

void drawCountdownNumber() {
  char numberText[8];
  snprintf(numberText, sizeof(numberText), "%d", countdownValue);
  drawSidebarMessage(numberText, COLOR_WHITE, 3);
}

// ============================================================================
// MAIN MENU: BOTH PLAYERS MUST SELECT START
// ============================================================================
void drawMainMenu() {
  display.setRotation(1);
  display.fillScreen(COLOR_DARK_BACKGROUND);
  display.drawRoundRect(12, 12, 456, 296, 15, COLOR_YELLOW);
  display.setTextWrap(false);
  display.setTextColor(COLOR_YELLOW);
  display.setTextSize(4);
  display.setCursor(127, 22);
  display.print("KLASK");
  display.setTextColor(COLOR_WHITE);
  display.setTextSize(2);
  display.setCursor(158, 66);
  display.print("ARCADE");

  for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
    int cardX = playerIndex == 0 ? 35 : 255;
    uint16_t playerColor = getPlayerColor(playerIndex);
    display.drawRoundRect(cardX, 103, 188, 107, 10, playerColor);
    display.setTextColor(COLOR_WHITE);
    display.setTextSize(2);
    display.setCursor(cardX + 20, 113);
    display.print(playerIndex == 0 ? "PLAYER 1" : "PLAYER 2");
    display.fillCircle(cardX + 34, 158, 14, playerColor);
    display.setTextColor(playerColor);
    display.setCursor(cardX + 58, 149);
    display.print(AVAILABLE_COLOR_NAMES[selectedColorIndex[playerIndex]]);
    display.setTextColor(menuPlayerReady[playerIndex] ? COLOR_BRIGHT_GREEN : COLOR_GRAY);
    display.setCursor(cardX + 45, 181);
    display.print(menuPlayerReady[playerIndex] ? "READY" : "WAIT");
  }

  display.setTextSize(2);
  display.setTextColor(COLOR_WHITE);
  display.setCursor(40, 230);
  display.print("P1: LEFT COLOR / RIGHT START");
  display.setCursor(40, 257);
  display.print("P2: LEFT COLOR / RIGHT START");
  display.setTextSize(1);
  display.setTextColor(COLOR_BRIGHT_GREEN);
  display.setCursor(146, 291);
  display.print("BOTH PLAYERS MUST START");
  display.setRotation(0);
}

void openMainMenu() {
  currentScreen = SCREEN_MAIN_MENU;
  playerScores[0] = 0;
  playerScores[1] = 0;
  servingPlayer = 0;
  for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
    menuPlayerReady[playerIndex] = false;
    menuJoystickReturnedToCenter[playerIndex] = false;
    lastMenuActionMs[playerIndex] = 0;
  }
  drawMainMenu();
}

void beginRoundCountdown();

void updateMainMenu(unsigned long currentTimeMs) {
  for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
    float horizontalInput = normalizedJoystickAxis(
      joystickReadingX[playerIndex], joystickCenterX[playerIndex]);
    if (INVERT_PLAYER_X[playerIndex]) horizontalInput = -horizontalInput;

    if (fabsf(horizontalInput) < MENU_CENTER_THRESHOLD) {
      menuJoystickReturnedToCenter[playerIndex] = true;
    }
    if (!menuJoystickReturnedToCenter[playerIndex]) continue;
    if (currentTimeMs - lastMenuActionMs[playerIndex] < MENU_ACTION_COOLDOWN_MS) continue;

    // Top player: left = START, right = COLOR.
    // Bottom player: right = START, left = COLOR.
    bool selectedStart = playerIndex == 0 ?
      horizontalInput < -MENU_ACTION_THRESHOLD :
      horizontalInput > MENU_ACTION_THRESHOLD;
    bool selectedColor = playerIndex == 0 ?
      horizontalInput > MENU_ACTION_THRESHOLD :
      horizontalInput < -MENU_ACTION_THRESHOLD;

    if (selectedStart) {
      menuPlayerReady[playerIndex] = true;
      menuJoystickReturnedToCenter[playerIndex] = false;
      lastMenuActionMs[playerIndex] = currentTimeMs;
      drawMainMenu();
    } else if (selectedColor) {
      selectedColorIndex[playerIndex] =
        (selectedColorIndex[playerIndex] + 1) % NUMBER_OF_PLAYER_COLORS;
      menuPlayerReady[playerIndex] = false;
      menuJoystickReturnedToCenter[playerIndex] = false;
      lastMenuActionMs[playerIndex] = currentTimeMs;
      drawMainMenu();
    }
  }

  if (menuPlayerReady[0] && menuPlayerReady[1]) beginRoundCountdown();
}

// ============================================================================
// PLAYFIELD, SCORE DOTS AND READY INDICATORS
// ============================================================================
void drawFieldBorder() {
  display.drawRect(FIELD_LEFT, FIELD_TOP,
                   FIELD_RIGHT - FIELD_LEFT + 1,
                   FIELD_BOTTOM - FIELD_TOP + 1, currentBorderColor);
}

void changeFieldBorderColor(uint16_t newColor) {
  if (currentBorderColor == newColor) return;
  currentBorderColor = newColor;
  drawFieldBorder();
}

void drawCountdownReadyIndicators() {
  drawRotatedSidebarText(countdownPlayerReady[0] ? "READY" : "WAIT",
                         142, 48, 1,
                         countdownPlayerReady[0] ? COLOR_BRIGHT_GREEN : COLOR_GRAY);
  drawRotatedSidebarText(countdownPlayerReady[1] ? "READY" : "WAIT",
                         290, 48, 1,
                         countdownPlayerReady[1] ? COLOR_BRIGHT_GREEN : COLOR_GRAY);
  display.fillCircle(288, 195, 5,
                     countdownPlayerReady[0] ? COLOR_BRIGHT_GREEN : COLOR_RED);
  display.fillCircle(288, 285, 5,
                     countdownPlayerReady[1] ? COLOR_BRIGHT_GREEN : COLOR_RED);
}

void drawScoreSidebar() {
  display.fillRect(SIDEBAR_LEFT, 0, 64, DISPLAY_HEIGHT, COLOR_DARK_BACKGROUND);
  for (int pointIndex = 0; pointIndex < POINTS_TO_WIN; pointIndex++) {
    int topCircleY = 20 + pointIndex * 20;
    int bottomCircleY = 350 + pointIndex * 20;
    if (pointIndex < playerScores[0]) {
      display.fillCircle(288, topCircleY, 7, getPlayerColor(0));
    } else {
      display.drawCircle(288, topCircleY, 7, getPlayerColor(0));
    }
    if (pointIndex < playerScores[1]) {
      display.fillCircle(288, bottomCircleY, 7, getPlayerColor(1));
    } else {
      display.drawCircle(288, bottomCircleY, 7, getPlayerColor(1));
    }
  }
  drawCountdownReadyIndicators();
}

void drawStaticPlayfield() {
  display.fillScreen(COLOR_FIELD_GREEN);
  drawFieldBorder();
  display.drawFastHLine(FIELD_LEFT, FIELD_CENTER_Y,
                        FIELD_RIGHT - FIELD_LEFT + 1, COLOR_CENTER_LINE);
  display.fillCircle(GOAL_CENTER_X, TOP_GOAL_CENTER_Y,
                     GOAL_RADIUS + 1, COLOR_WHITE);
  display.fillCircle(GOAL_CENTER_X, TOP_GOAL_CENTER_Y,
                     GOAL_RADIUS, COLOR_BLACK);
  display.fillCircle(GOAL_CENTER_X, BOTTOM_GOAL_CENTER_Y,
                     GOAL_RADIUS + 1, COLOR_WHITE);
  display.fillCircle(GOAL_CENTER_X, BOTTOM_GOAL_CENTER_Y,
                     GOAL_RADIUS, COLOR_BLACK);
  drawScoreSidebar();
}

// ============================================================================
// FLICKER-REDUCED 32x32 TILE RENDERING
// ============================================================================
void paintPlayfieldTile(int tileStartX, int tileStartY) {
  tileCanvas.fillScreen(COLOR_FIELD_GREEN);
  tileCanvas.drawFastVLine(FIELD_LEFT - tileStartX, 0, TILE_SIZE, currentBorderColor);
  tileCanvas.drawFastVLine(FIELD_RIGHT - tileStartX, 0, TILE_SIZE, currentBorderColor);

  int topBorderY = FIELD_TOP - tileStartY;
  int bottomBorderY = FIELD_BOTTOM - tileStartY;
  int centerLineY = FIELD_CENTER_Y - tileStartY;
  if (topBorderY >= 0 && topBorderY < TILE_SIZE) {
    tileCanvas.drawFastHLine(0, topBorderY, TILE_SIZE, currentBorderColor);
  }
  if (bottomBorderY >= 0 && bottomBorderY < TILE_SIZE) {
    tileCanvas.drawFastHLine(0, bottomBorderY, TILE_SIZE, currentBorderColor);
  }
  if (centerLineY >= 0 && centerLineY < TILE_SIZE) {
    tileCanvas.drawFastHLine(0, centerLineY, TILE_SIZE, COLOR_CENTER_LINE);
  }

  tileCanvas.fillCircle(GOAL_CENTER_X - tileStartX,
                        TOP_GOAL_CENTER_Y - tileStartY, GOAL_RADIUS + 1, COLOR_WHITE);
  tileCanvas.fillCircle(GOAL_CENTER_X - tileStartX,
                        TOP_GOAL_CENTER_Y - tileStartY, GOAL_RADIUS, COLOR_BLACK);
  tileCanvas.fillCircle(GOAL_CENTER_X - tileStartX,
                        BOTTOM_GOAL_CENTER_Y - tileStartY, GOAL_RADIUS + 1, COLOR_WHITE);
  tileCanvas.fillCircle(GOAL_CENTER_X - tileStartX,
                        BOTTOM_GOAL_CENTER_Y - tileStartY, GOAL_RADIUS, COLOR_BLACK);

  for (int magnetIndex = 0; magnetIndex < 3; magnetIndex++) {
    int localX = (int)magnets[magnetIndex].positionX - tileStartX;
    int localY = (int)magnets[magnetIndex].positionY - tileStartY;
    tileCanvas.fillCircle(localX, localY, MAGNET_RADIUS, COLOR_WHITE);
    tileCanvas.drawCircle(localX, localY, MAGNET_RADIUS, COLOR_GRAY);
  }

  int localBallX = (int)ballPositionX - tileStartX;
  int localBallY = (int)ballPositionY - tileStartY;
  tileCanvas.fillCircle(localBallX, localBallY, BALL_RADIUS, COLOR_YELLOW);
  tileCanvas.fillCircle(localBallX - 2, localBallY - 2, 2, COLOR_WHITE);

  for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
    int localX = (int)players[playerIndex].positionX - tileStartX;
    int localY = (int)players[playerIndex].positionY - tileStartY;
    tileCanvas.fillCircle(localX, localY, PLAYER_RADIUS, getPlayerColor(playerIndex));
    tileCanvas.fillCircle(localX - 4, localY - 4, 3, COLOR_WHITE);
  }
  if (tileStartX + TILE_SIZE >= SIDEBAR_LEFT) {
    tileCanvas.drawFastVLine(SIDEBAR_LEFT - 1 - tileStartX,
                             0, TILE_SIZE, COLOR_WHITE);
  }
}

void clearDirtyTileFlags() {
  memset(dirtyTiles, 0, sizeof(dirtyTiles));
}

void markTilesAroundObject(float positionX, float positionY, int radius) {
  int left = constrain((int)positionX - radius - 2, 0, SIDEBAR_LEFT - 1);
  int right = constrain((int)positionX + radius + 2, 0, SIDEBAR_LEFT - 1);
  int top = constrain((int)positionY - radius - 2, 0, DISPLAY_HEIGHT - 1);
  int bottom = constrain((int)positionY + radius + 2, 0, DISPLAY_HEIGHT - 1);
  for (int row = top / TILE_SIZE; row <= bottom / TILE_SIZE; row++) {
    for (int column = left / TILE_SIZE; column <= right / TILE_SIZE; column++) {
      dirtyTiles[row][column] = true;
    }
  }
}

void sendDirtyTilesToDisplay() {
  for (int row = 0; row < TILE_ROW_COUNT; row++) {
    for (int column = 0; column < TILE_COLUMN_COUNT; column++) {
      if (!dirtyTiles[row][column]) continue;
      int tileX = column * TILE_SIZE;
      int tileY = row * TILE_SIZE;
      paintPlayfieldTile(tileX, tileY);
      display.setAddrWindow(tileX, tileY,
                            tileX + TILE_SIZE - 1, tileY + TILE_SIZE - 1);
      display.pushColors(tileCanvas.getBuffer(), TILE_SIZE * TILE_SIZE, true);
    }
  }
}

void rememberPreviousObjectPositions() {
  previousObjectX[0] = players[0].positionX;
  previousObjectY[0] = players[0].positionY;
  previousObjectX[1] = players[1].positionX;
  previousObjectY[1] = players[1].positionY;
  previousObjectX[2] = ballPositionX;
  previousObjectY[2] = ballPositionY;
  for (int magnetIndex = 0; magnetIndex < 3; magnetIndex++) {
    previousObjectX[magnetIndex + 3] = magnets[magnetIndex].positionX;
    previousObjectY[magnetIndex + 3] = magnets[magnetIndex].positionY;
  }
}

void renderMovingObjects() {
  clearDirtyTileFlags();
  float currentX[6] = {
    players[0].positionX, players[1].positionX, ballPositionX,
    magnets[0].positionX, magnets[1].positionX, magnets[2].positionX
  };
  float currentY[6] = {
    players[0].positionY, players[1].positionY, ballPositionY,
    magnets[0].positionY, magnets[1].positionY, magnets[2].positionY
  };
  const int objectRadii[6] = {11, 11, 7, 5, 5, 5};
  for (int objectIndex = 0; objectIndex < 6; objectIndex++) {
    if ((int)currentX[objectIndex] == (int)previousObjectX[objectIndex] &&
        (int)currentY[objectIndex] == (int)previousObjectY[objectIndex]) continue;
    markTilesAroundObject(previousObjectX[objectIndex], previousObjectY[objectIndex],
                          objectRadii[objectIndex]);
    markTilesAroundObject(currentX[objectIndex], currentY[objectIndex],
                          objectRadii[objectIndex]);
  }
  sendDirtyTilesToDisplay();
}

void drawAllGameObjects() {
  clearDirtyTileFlags();
  for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
    markTilesAroundObject(players[playerIndex].positionX,
                          players[playerIndex].positionY, PLAYER_RADIUS);
  }
  markTilesAroundObject(ballPositionX, ballPositionY, BALL_RADIUS);
  for (int magnetIndex = 0; magnetIndex < 3; magnetIndex++) {
    markTilesAroundObject(magnets[magnetIndex].positionX,
                          magnets[magnetIndex].positionY, MAGNET_RADIUS);
  }
  sendDirtyTilesToDisplay();
}

// ============================================================================
// ROUND RESET AND PLAYER MOVEMENT
// ============================================================================
void resetRoundPositions() {
  for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
    players[playerIndex] = {
      START_PLAYER_X[playerIndex], START_PLAYER_Y[playerIndex], 0.0f, 0.0f
    };
  }
  ballPositionX = START_BALL_X[servingPlayer];
  ballPositionY = START_BALL_Y[servingPlayer];
  ballVelocityX = 0.0f;
  ballVelocityY = 0.0f;
  for (int magnetIndex = 0; magnetIndex < 3; magnetIndex++) {
    magnets[magnetIndex] = {
      START_MAGNET_X[magnetIndex], START_MAGNET_Y, 0.0f, 0.0f, -1
    };
  }
}

void beginRoundCountdown() {
  display.setRotation(0);
  resetRoundPositions();
  countdownPlayerReady[0] = false;
  countdownPlayerReady[1] = false;
  countdownValue = 10;
  countdownLastStepMs = millis();
  currentScreen = SCREEN_COUNTDOWN;
  currentBorderColor = COLOR_WHITE;
  drawStaticPlayfield();
  drawAllGameObjects();
  drawCountdownNumber();
  previousFrameMs = millis();
}

bool movePlayerUsingJoystick(int playerIndex, float elapsedSeconds) {
  PlayerState &player = players[playerIndex];
  float movementX = normalizedJoystickAxis(
    joystickReadingX[playerIndex], joystickCenterX[playerIndex]);
  float movementY = normalizedJoystickAxis(
    joystickReadingY[playerIndex], joystickCenterY[playerIndex]);
  if (INVERT_PLAYER_X[playerIndex]) movementX = -movementX;
  if (INVERT_PLAYER_Y[playerIndex]) movementY = -movementY;

  float targetX = player.positionX + movementX * PLAYER_MOVEMENT_SPEED * elapsedSeconds;
  float targetY = player.positionY + movementY * PLAYER_MOVEMENT_SPEED * elapsedSeconds;
  float minimumY = playerIndex == 0 ? FIELD_TOP + PLAYER_RADIUS :
                     FIELD_CENTER_Y + PLAYER_RADIUS + 3;
  float maximumY = playerIndex == 0 ? FIELD_CENTER_Y - PLAYER_RADIUS - 3 :
                     FIELD_BOTTOM - PLAYER_RADIUS;

  bool lostControl = false;
  if (playerIndex == 0 && player.positionY > maximumY - 18 &&
      targetY > maximumY + 5 &&
      movementY * PLAYER_MOVEMENT_SPEED > CENTER_CONTROL_LOSS_SPEED) {
    lostControl = true;
  }
  if (playerIndex == 1 && player.positionY < minimumY + 18 &&
      targetY < minimumY - 5 &&
      -movementY * PLAYER_MOVEMENT_SPEED > CENTER_CONTROL_LOSS_SPEED) {
    lostControl = true;
  }

  float oldX = player.positionX;
  float oldY = player.positionY;
  player.positionX = clampFloat(targetX, FIELD_LEFT + PLAYER_RADIUS,
                                FIELD_RIGHT - PLAYER_RADIUS);
  player.positionY = clampFloat(targetY, minimumY, maximumY);
  player.velocityX = (player.positionX - oldX) / elapsedSeconds;
  player.velocityY = (player.positionY - oldY) / elapsedSeconds;
  return lostControl;
}

// ============================================================================
// BALL COLLISIONS
// ============================================================================
void resolvePlayerBallCollision(PlayerState &player) {
  float differenceX = ballPositionX - player.positionX;
  float differenceY = ballPositionY - player.positionY;
  float minimumDistance = BALL_RADIUS + PLAYER_RADIUS;
  if (differenceX * differenceX + differenceY * differenceY >=
      minimumDistance * minimumDistance) return;

  float distance = vectorLength(differenceX, differenceY);
  if (distance < 0.01f) {
    distance = 1.0f;
    differenceX = 1.0f;
    differenceY = 0.0f;
  }
  float normalX = differenceX / distance;
  float normalY = differenceY / distance;
  ballPositionX = player.positionX + normalX * minimumDistance;
  ballPositionY = player.positionY + normalY * minimumDistance;

  float relativeSpeed = (ballVelocityX - player.velocityX) * normalX +
                        (ballVelocityY - player.velocityY) * normalY;
  if (relativeSpeed < 0.0f) {
    float impulse = -PLAYER_BALL_COLLISION_MULTIPLIER * relativeSpeed;
    ballVelocityX += normalX * impulse;
    ballVelocityY += normalY * impulse;
  }
}

void resolveBallMagnetCollision(MagnetState &magnet) {
  if (magnet.attachedPlayer != -1) return;
  float differenceX = magnet.positionX - ballPositionX;
  float differenceY = magnet.positionY - ballPositionY;
  float minimumDistance = BALL_RADIUS + MAGNET_RADIUS;
  if (differenceX * differenceX + differenceY * differenceY >=
      minimumDistance * minimumDistance) return;

  float distance = vectorLength(differenceX, differenceY);
  if (distance < 0.01f) {
    distance = 1.0f;
    differenceX = 1.0f;
    differenceY = 0.0f;
  }
  float normalX = differenceX / distance;
  float normalY = differenceY / distance;
  float overlap = minimumDistance - distance;
  magnet.positionX += normalX * overlap * 0.70f;
  magnet.positionY += normalY * overlap * 0.70f;
  ballPositionX -= normalX * overlap * 0.30f;
  ballPositionY -= normalY * overlap * 0.30f;

  float relativeSpeed = (ballVelocityX - magnet.velocityX) * normalX +
                        (ballVelocityY - magnet.velocityY) * normalY;
  if (relativeSpeed > 0.0f) {
    float impulse = relativeSpeed * MAGNET_BALL_IMPULSE_MULTIPLIER;
    magnet.velocityX += normalX * impulse;
    magnet.velocityY += normalY * impulse;
    ballVelocityX -= normalX * impulse * MAGNET_BALL_REACTION_MULTIPLIER;
    ballVelocityY -= normalY * impulse * MAGNET_BALL_REACTION_MULTIPLIER;
  }
}

// ============================================================================
// MAGNETIC ATTRACTION, MOVEMENT AND ATTACHMENT
// ============================================================================
void applyMagnetAttraction(MagnetState &magnet, float elapsedSeconds) {
  if (magnet.attachedPlayer != -1) return;

  int closestPlayer = -1;
  float closestDistanceSquared = MAGNET_ATTRACTION_RANGE * MAGNET_ATTRACTION_RANGE;
  for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
    float distanceSquared = squaredDistance(
      magnet.positionX, magnet.positionY,
      players[playerIndex].positionX, players[playerIndex].positionY);
    if (distanceSquared < closestDistanceSquared) {
      closestDistanceSquared = distanceSquared;
      closestPlayer = playerIndex;
    }
  }
  if (closestPlayer < 0) return;

  float differenceX = players[closestPlayer].positionX - magnet.positionX;
  float differenceY = players[closestPlayer].positionY - magnet.positionY;
  float distance = vectorLength(differenceX, differenceY);
  if (distance < 0.01f) return;

  float closeness = clampFloat(1.0f - distance / MAGNET_ATTRACTION_RANGE,
                               0.0f, 1.0f);
  float acceleration = MAGNET_ATTRACTION_FORCE * closeness * closeness +
                       MAGNET_MINIMUM_PULL * closeness;
  magnet.velocityX += (differenceX / distance) * acceleration * elapsedSeconds;
  magnet.velocityY += (differenceY / distance) * acceleration * elapsedSeconds;

  float magnetSpeed = vectorLength(magnet.velocityX, magnet.velocityY);
  if (magnetSpeed > MAX_MAGNET_SPEED) {
    float speedScale = MAX_MAGNET_SPEED / magnetSpeed;
    magnet.velocityX *= speedScale;
    magnet.velocityY *= speedScale;
  }
}

void updateFreeMagnets(float elapsedSeconds) {
  float friction = powf(MAGNET_FRICTION, elapsedSeconds * 30.0f);
  for (int magnetIndex = 0; magnetIndex < 3; magnetIndex++) {
    MagnetState &magnet = magnets[magnetIndex];
    if (magnet.attachedPlayer != -1) continue;

    applyMagnetAttraction(magnet, elapsedSeconds);
    magnet.positionX += magnet.velocityX * elapsedSeconds;
    magnet.positionY += magnet.velocityY * elapsedSeconds;
    magnet.velocityX *= friction;
    magnet.velocityY *= friction;
    if (fabsf(magnet.velocityX) < MAGNET_STOP_SPEED) magnet.velocityX = 0.0f;
    if (fabsf(magnet.velocityY) < MAGNET_STOP_SPEED) magnet.velocityY = 0.0f;

    if (magnet.positionX < FIELD_LEFT + MAGNET_RADIUS) {
      magnet.positionX = FIELD_LEFT + MAGNET_RADIUS;
      magnet.velocityX = fabsf(magnet.velocityX) * MAGNET_WALL_BOUNCE;
    }
    if (magnet.positionX > FIELD_RIGHT - MAGNET_RADIUS) {
      magnet.positionX = FIELD_RIGHT - MAGNET_RADIUS;
      magnet.velocityX = -fabsf(magnet.velocityX) * MAGNET_WALL_BOUNCE;
    }
    if (magnet.positionY < FIELD_TOP + MAGNET_RADIUS) {
      magnet.positionY = FIELD_TOP + MAGNET_RADIUS;
      magnet.velocityY = fabsf(magnet.velocityY) * MAGNET_WALL_BOUNCE;
    }
    if (magnet.positionY > FIELD_BOTTOM - MAGNET_RADIUS) {
      magnet.positionY = FIELD_BOTTOM - MAGNET_RADIUS;
      magnet.velocityY = -fabsf(magnet.velocityY) * MAGNET_WALL_BOUNCE;
    }
  }
}

void attachMagnetsToPlayers() {
  int attachedCount[2] = {0, 0};
  for (int magnetIndex = 0; magnetIndex < 3; magnetIndex++) {
    MagnetState &magnet = magnets[magnetIndex];
    if (magnet.attachedPlayer == -1) {
      float attachmentDistance = PLAYER_RADIUS + MAGNET_RADIUS +
                                 MAGNET_ATTACHMENT_EXTRA_DISTANCE;
      for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
        if (squaredDistance(magnet.positionX, magnet.positionY,
                            players[playerIndex].positionX,
                            players[playerIndex].positionY) <
            attachmentDistance * attachmentDistance) {
          magnet.attachedPlayer = playerIndex;
          break;
        }
      }
    }

    if (magnet.attachedPlayer >= 0) {
      int owner = magnet.attachedPlayer;
      attachedCount[owner]++;
      magnet.positionX = players[owner].positionX + (owner == 0 ? 11 : -11);
      magnet.positionY = players[owner].positionY +
                         (attachedCount[owner] == 1 ? -6 : 7);
      magnet.velocityX = 0.0f;
      magnet.velocityY = 0.0f;
    }
  }
}

void updateBallAndMagnetPhysics(float elapsedSeconds) {
  float stepSeconds = elapsedSeconds / BALL_PHYSICS_SUBSTEPS;
  for (int step = 0; step < BALL_PHYSICS_SUBSTEPS; step++) {
    ballPositionX += ballVelocityX * stepSeconds;
    ballPositionY += ballVelocityY * stepSeconds;

    if (ballPositionX < FIELD_LEFT + BALL_RADIUS) {
      ballPositionX = FIELD_LEFT + BALL_RADIUS;
      ballVelocityX = fabsf(ballVelocityX) * BALL_WALL_BOUNCE;
    }
    if (ballPositionX > FIELD_RIGHT - BALL_RADIUS) {
      ballPositionX = FIELD_RIGHT - BALL_RADIUS;
      ballVelocityX = -fabsf(ballVelocityX) * BALL_WALL_BOUNCE;
    }
    if (ballPositionY < FIELD_TOP + BALL_RADIUS) {
      ballPositionY = FIELD_TOP + BALL_RADIUS;
      ballVelocityY = fabsf(ballVelocityY) * BALL_WALL_BOUNCE;
    }
    if (ballPositionY > FIELD_BOTTOM - BALL_RADIUS) {
      ballPositionY = FIELD_BOTTOM - BALL_RADIUS;
      ballVelocityY = -fabsf(ballVelocityY) * BALL_WALL_BOUNCE;
    }

    resolvePlayerBallCollision(players[0]);
    resolvePlayerBallCollision(players[1]);
    for (int magnetIndex = 0; magnetIndex < 3; magnetIndex++) {
      resolveBallMagnetCollision(magnets[magnetIndex]);
    }
  }

  float friction = powf(BALL_FRICTION, elapsedSeconds * 30.0f);
  ballVelocityX *= friction;
  ballVelocityY *= friction;
  float ballSpeed = vectorLength(ballVelocityX, ballVelocityY);
  if (ballSpeed > MAX_BALL_SPEED) {
    ballVelocityX *= MAX_BALL_SPEED / ballSpeed;
    ballVelocityY *= MAX_BALL_SPEED / ballSpeed;
  }
  if (fabsf(ballVelocityX) < BALL_STOP_SPEED) ballVelocityX = 0.0f;
  if (fabsf(ballVelocityY) < BALL_STOP_SPEED) ballVelocityY = 0.0f;

  updateFreeMagnets(elapsedSeconds);
  attachMagnetsToPlayers();
}

// ============================================================================
// POINT DETECTION AND WINNER SCREEN
// ============================================================================
int checkForScoringPlayer(const char* &pointReason) {
  float scoringRadius = GOAL_RADIUS - 3.0f;
  float scoringRadiusSquared = scoringRadius * scoringRadius;
  if (squaredDistance(ballPositionX, ballPositionY,
                      GOAL_CENTER_X, TOP_GOAL_CENTER_Y) < scoringRadiusSquared) {
    pointReason = "GOAL";
    return 1;
  }
  if (squaredDistance(ballPositionX, ballPositionY,
                      GOAL_CENTER_X, BOTTOM_GOAL_CENTER_Y) < scoringRadiusSquared) {
    pointReason = "GOAL";
    return 0;
  }
  if (squaredDistance(players[0].positionX, players[0].positionY,
                      GOAL_CENTER_X, TOP_GOAL_CENTER_Y) < scoringRadiusSquared) {
    pointReason = "KLASK";
    return 1;
  }
  if (squaredDistance(players[1].positionX, players[1].positionY,
                      GOAL_CENTER_X, BOTTOM_GOAL_CENTER_Y) < scoringRadiusSquared) {
    pointReason = "KLASK";
    return 0;
  }

  int attachedMagnetCount[2] = {0, 0};
  for (int magnetIndex = 0; magnetIndex < 3; magnetIndex++) {
    int owner = magnets[magnetIndex].attachedPlayer;
    if (owner >= 0) attachedMagnetCount[owner]++;
  }
  if (attachedMagnetCount[0] >= 2) {
    pointReason = "2 MAG";
    return 1;
  }
  if (attachedMagnetCount[1] >= 2) {
    pointReason = "2 MAG";
    return 0;
  }
  return -1;
}

void drawFullScreenWinner(int winnerIndex) {
  currentScreen = SCREEN_WINNER;
  winnerScreenStartMs = millis();
  winnerJoystickWasCentered = false;
  sessionMatchWins[winnerIndex]++;
  uint16_t winnerColor = getPlayerColor(winnerIndex);

  display.setRotation(1);
  display.fillScreen(COLOR_DARK_BACKGROUND);
  display.drawRoundRect(7, 7, 466, 306, 16, winnerColor);
  display.drawRoundRect(13, 13, 454, 294, 12, COLOR_YELLOW);
  for (int decorationIndex = 0; decorationIndex < 8; decorationIndex++) {
    int decorationX = 30 + decorationIndex * 57;
    display.fillCircle(decorationX, 45, decorationIndex % 2 ? 4 : 6,
                       decorationIndex % 2 ? COLOR_YELLOW : winnerColor);
    display.fillCircle(decorationX, 276, decorationIndex % 2 ? 6 : 4,
                       decorationIndex % 2 ? winnerColor : COLOR_YELLOW);
  }
  display.setTextWrap(false);
  display.setTextColor(COLOR_WHITE);
  display.setTextSize(3);
  display.setCursor(118, 60);
  display.print("WINNER!");
  display.setTextColor(winnerColor);
  display.setTextSize(3);
  display.setCursor(150, 112);
  display.print(winnerIndex == 0 ? "PLAYER 1" : "PLAYER 2");
  display.setTextSize(2);
  display.setTextColor(COLOR_WHITE);
  display.setCursor(190, 169);
  display.print(playerScores[0]);
  display.print(" - ");
  display.print(playerScores[1]);
  display.setCursor(150, 209);
  display.print("MATCH WINS");
  display.setTextColor(getPlayerColor(0));
  display.setCursor(145, 234);
  display.print(sessionMatchWins[0]);
  display.setTextColor(COLOR_WHITE);
  display.setCursor(222, 234);
  display.print("-");
  display.setTextColor(getPlayerColor(1));
  display.setCursor(310, 234);
  display.print(sessionMatchWins[1]);
  display.setTextSize(1);
  display.setTextColor(COLOR_WHITE);
  display.setCursor(137, 291);
  display.print("MOVE STICK FOR MENU");
  display.setRotation(0);
}

void awardPointToPlayer(int winningPlayer, const char* reason) {
  playerScores[winningPlayer]++;
  servingPlayer = 1 - winningPlayer;
  if (playerScores[winningPlayer] >= POINTS_TO_WIN) {
    drawFullScreenWinner(winningPlayer);
    return;
  }

  strncpy(lastPointReason, reason, sizeof(lastPointReason) - 1);
  lastPointReason[sizeof(lastPointReason) - 1] = '\0';
  currentScreen = SCREEN_POINT_PAUSE;
  pointPauseStartMs = millis();
  for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
    joystickXAtPoint[playerIndex] = joystickReadingX[playerIndex];
    joystickYAtPoint[playerIndex] = joystickReadingY[playerIndex];
  }
  changeFieldBorderColor(COLOR_WHITE);
  drawScoreSidebar();
  drawSidebarMessage(lastPointReason, COLOR_YELLOW, 2);
}

// ============================================================================
// GAME SCREEN UPDATES
// ============================================================================
void updateWinnerScreen(unsigned long currentTimeMs) {
  if (currentTimeMs - winnerScreenStartMs < WIN_SCREEN_MINIMUM_MS) return;
  bool anyJoystickMoved =
    hasPlayerMovedJoystick(0, READY_MOVEMENT_THRESHOLD) ||
    hasPlayerMovedJoystick(1, READY_MOVEMENT_THRESHOLD);
  if (!anyJoystickMoved) winnerJoystickWasCentered = true;
  if (winnerJoystickWasCentered && anyJoystickMoved) openMainMenu();
}

void updatePointPause(unsigned long currentTimeMs) {
  bool skipRequested = false;
  if (currentTimeMs - pointPauseStartMs >= POINT_SKIP_DELAY_MS) {
    for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
      if (abs(joystickReadingX[playerIndex] - joystickXAtPoint[playerIndex]) > 600 ||
          abs(joystickReadingY[playerIndex] - joystickYAtPoint[playerIndex]) > 600) {
        skipRequested = true;
      }
    }
  }
  if (!skipRequested && currentTimeMs - pointPauseStartMs < POINT_DISPLAY_MS) return;
  beginRoundCountdown();
}

void updateRoundCountdown(unsigned long currentTimeMs) {
  bool readyIndicatorsChanged = false;
  for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
    if (!countdownPlayerReady[playerIndex] &&
        hasPlayerMovedJoystick(playerIndex, READY_MOVEMENT_THRESHOLD)) {
      countdownPlayerReady[playerIndex] = true;
      readyIndicatorsChanged = true;
    }
  }
  if (readyIndicatorsChanged) drawCountdownReadyIndicators();

  if (countdownPlayerReady[0] && countdownPlayerReady[1] && countdownValue > 3) {
    countdownValue = 3;
    countdownLastStepMs = currentTimeMs;
    changeFieldBorderColor(COLOR_RED);
    drawCountdownNumber();
  }

  // The serving player and ball are locked during countdown.
  // Only the player without the ball can move.
  int movingPlayer = 1 - servingPlayer;
  if (currentTimeMs - previousFrameMs >= FRAME_INTERVAL_MS) {
    float elapsedSeconds = clampFloat(
      (currentTimeMs - previousFrameMs) / 1000.0f,
      0.001f, MAX_FRAME_DELTA_SECONDS);
    previousFrameMs = currentTimeMs;
    rememberPreviousObjectPositions();
    movePlayerUsingJoystick(movingPlayer, elapsedSeconds);
    renderMovingObjects();
  }

  if (currentTimeMs - countdownLastStepMs < COUNTDOWN_STEP_MS) return;
  countdownLastStepMs = currentTimeMs;
  if (countdownValue == 0) {
    currentScreen = SCREEN_PLAYING;
    previousFrameMs = currentTimeMs;
    changeFieldBorderColor(COLOR_WHITE);
    drawSidebarMessage("PLAY", COLOR_YELLOW, 3);
    return;
  }

  countdownValue--;
  if (countdownValue >= 1 && countdownValue <= 3) {
    changeFieldBorderColor(COLOR_RED);
  } else if (countdownValue == 0) {
    changeFieldBorderColor(COLOR_BRIGHT_GREEN);
  } else {
    changeFieldBorderColor(COLOR_WHITE);
  }
  drawCountdownNumber();
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
    pinMode(PLAYER_X_PINS[playerIndex], INPUT);
    pinMode(PLAYER_Y_PINS[playerIndex], INPUT);
  }
  display.begin(0x9487);
  display.setRotation(0);
  display.fillScreen(COLOR_DARK_BACKGROUND);
  calibrateJoystickCenters();
  openMainMenu();
  previousFrameMs = millis();
  fpsMeasurementStartMs = previousFrameMs;
}

void loop() {
  unsigned long currentTimeMs = millis();
  readBothJoysticks();

  if (currentScreen == SCREEN_MAIN_MENU) {
    updateMainMenu(currentTimeMs);
    return;
  }
  if (currentScreen == SCREEN_WINNER) {
    updateWinnerScreen(currentTimeMs);
    return;
  }
  if (currentScreen == SCREEN_COUNTDOWN) {
    updateRoundCountdown(currentTimeMs);
    return;
  }
  if (currentScreen == SCREEN_POINT_PAUSE) {
    updatePointPause(currentTimeMs);
    return;
  }

  if (currentTimeMs - previousFrameMs < FRAME_INTERVAL_MS) return;
  float elapsedSeconds = clampFloat(
    (currentTimeMs - previousFrameMs) / 1000.0f,
    0.001f, MAX_FRAME_DELTA_SECONDS);
  previousFrameMs = currentTimeMs;
  rememberPreviousObjectPositions();

  bool topPlayerLostControl = movePlayerUsingJoystick(0, elapsedSeconds);
  bool bottomPlayerLostControl = movePlayerUsingJoystick(1, elapsedSeconds);
  if (topPlayerLostControl || bottomPlayerLostControl) {
    renderMovingObjects();
    awardPointToPlayer(topPlayerLostControl ? 1 : 0, "FLY");
    return;
  }

  updateBallAndMagnetPhysics(elapsedSeconds);
  renderMovingObjects();
  const char* pointReason = "GOAL";
  int scoringPlayer = checkForScoringPlayer(pointReason);
  if (scoringPlayer >= 0) {
    awardPointToPlayer(scoringPlayer, pointReason);
    return;
  }

  renderedFrames++;
  if (millis() - fpsMeasurementStartMs >= 5000) {
    float framesPerSecond = renderedFrames * 1000.0f /
                            (millis() - fpsMeasurementStartMs);
    Serial.print("KLASK 3.8 FPS: ");
    Serial.println(framesPerSecond, 1);
    fpsMeasurementStartMs = millis();
    renderedFrames = 0;
  }
}
