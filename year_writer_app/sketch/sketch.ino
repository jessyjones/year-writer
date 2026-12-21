#include <Arduino_RouterBridge.h>
#include <Arduino_LED_Matrix.h>
#include <Adafruit_NeoPixel.h>

const int DATA_PIN = D6;
const int BUTTON_PIN = D2;
const int PANEL_PIXEL_COUNT = 64;

const unsigned long SLOT_DURATION_IN_MILLISECONDS = 350;
const unsigned long FLASH_DURATION_IN_MILLISECONDS = 180;
const unsigned long GAP_DURATION_IN_MILLISECONDS = 1000;
const unsigned long COUNTDOWN_DURATION_IN_MILLISECONDS = 3000;
const unsigned long MILLISECONDS_PER_SECOND = 1000;

const int BRIGHTNESS_PERCENT = 15;
const int PERCENT_SCALE = 100;

const int MAXIMUM_DIGIT_COUNT = 8;
const int MAXIMUM_STEP_COUNT = 127;
const int ARM_REFUSED = 0;

const char STEP_KIND_LIT = 'L';
const char STEP_KIND_DARK = 'D';
const char STEP_KIND_GAP = 'G';

const char DEFAULT_YEAR_TEXT[] = "2027";
const char COLOR_MODE_CONFETTI[] = "confetti";
const int COLUMNS_PER_DIGIT = 3;
const int ROWS_PER_DIGIT = 5;

const int FONT_CHARACTER_COUNT = 37;
const char FONT_CHARACTERS[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ ";
const char* const FONT_CHARACTER_ROWS[FONT_CHARACTER_COUNT][ROWS_PER_DIGIT] = {
  {"###", "#.#", "#.#", "#.#", "###"},
  {".#.", "##.", ".#.", ".#.", "###"},
  {"###", "..#", "###", "#..", "###"},
  {"###", "..#", "###", "..#", "###"},
  {"#.#", "#.#", "###", "..#", "..#"},
  {"###", "#..", "###", "..#", "###"},
  {"###", "#..", "###", "#.#", "###"},
  {"###", "..#", "..#", "..#", "..#"},
  {"###", "#.#", "###", "#.#", "###"},
  {"###", "#.#", "###", "..#", "###"},
  {".#.", "#.#", "###", "#.#", "#.#"},
  {"##.", "#.#", "##.", "#.#", "##."},
  {".##", "#..", "#..", "#..", ".##"},
  {"##.", "#.#", "#.#", "#.#", "##."},
  {"###", "#..", "##.", "#..", "###"},
  {"###", "#..", "##.", "#..", "#.."},
  {".##", "#..", "#.#", "#.#", ".##"},
  {"#.#", "#.#", "###", "#.#", "#.#"},
  {"###", ".#.", ".#.", ".#.", "###"},
  {"..#", "..#", "..#", "#.#", ".#."},
  {"#.#", "#.#", "##.", "#.#", "#.#"},
  {"#..", "#..", "#..", "#..", "###"},
  {"#.#", "###", "###", "#.#", "#.#"},
  {"##.", "#.#", "#.#", "#.#", "#.#"},
  {".#.", "#.#", "#.#", "#.#", ".#."},
  {"##.", "#.#", "##.", "#..", "#.."},
  {".#.", "#.#", "#.#", "##.", ".##"},
  {"##.", "#.#", "##.", "#.#", "#.#"},
  {".##", "#..", ".#.", "..#", "##."},
  {"###", ".#.", ".#.", ".#.", ".#."},
  {"#.#", "#.#", "#.#", "#.#", "###"},
  {"#.#", "#.#", "#.#", "#.#", ".#."},
  {"#.#", "#.#", "###", "###", "#.#"},
  {"#.#", "#.#", ".#.", "#.#", "#.#"},
  {"#.#", "#.#", ".#.", ".#.", ".#."},
  {"###", "..#", ".#.", "#..", "###"},
  {"...", "...", "...", "...", "..."},
};

const int RAINBOW_LAST_HUE_IN_DEGREES = 300;
const int DEGREES_PER_HUE_SECTOR = 60;
const int HUE_UNITS_PER_DEGREE = 100;
const int RAINBOW_LAST_HUE_IN_HUE_UNITS = RAINBOW_LAST_HUE_IN_DEGREES * HUE_UNITS_PER_DEGREE;
const int HUE_UNITS_PER_HUE_SECTOR = DEGREES_PER_HUE_SECTOR * HUE_UNITS_PER_DEGREE;
const int FULL_CHANNEL_VALUE = 255;
const int DEGREES_IN_CIRCLE = 360;
const int HALF_CIRCLE_IN_DEGREES = 180;
const int MINIMUM_CONFETTI_HUE_DISTANCE_IN_DEGREES = 40;

const int MATRIX_ROW_COUNT = 8;
const int MATRIX_COLUMN_COUNT = 13;
const int MATRIX_PIXEL_COUNT = MATRIX_ROW_COUNT * MATRIX_COLUMN_COUNT;
const int MATRIX_GRAYSCALE_BITS = 3;
const uint8_t MATRIX_GLYPH_BRIGHTNESS = 7;
const uint8_t PROGRESS_BAR_BRIGHTNESS = 1;
const int PROGRESS_BAR_ROW = MATRIX_ROW_COUNT - 1;

const int GLYPH_WIDTH = 5;
const int GLYPH_HEIGHT = 7;
const int GLYPH_TOP_ROW = (MATRIX_ROW_COUNT - GLYPH_HEIGHT) / 2;
const int GLYPH_LEFT_COLUMN = (MATRIX_COLUMN_COUNT - GLYPH_WIDTH) / 2;

const char* const IDLE_READY_GLYPH[GLYPH_HEIGHT] = {
  ".#...", ".##..", ".###.", ".####", ".###.", ".##..", ".#...",
};

const int COUNTDOWN_GLYPH_COUNT = 3;
const char* const COUNTDOWN_GLYPHS_ONE_TWO_THREE[COUNTDOWN_GLYPH_COUNT][GLYPH_HEIGHT] = {
  {"..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."},
  {".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"},
  {"####.", "....#", "....#", ".###.", "....#", "....#", "####."},
};

enum PlayerState {
  PLAYER_STATE_IDLE,
  PLAYER_STATE_COUNTDOWN,
  PLAYER_STATE_RUNNING
};

struct PlayerStep {
  char kind;
  uint8_t red;
  uint8_t green;
  uint8_t blue;
};

Adafruit_NeoPixel panel(PANEL_PIXEL_COUNT, DATA_PIN, NEO_GRB + NEO_KHZ800);
Arduino_LED_Matrix matrix;
uint8_t builtInMatrixFrame[MATRIX_PIXEL_COUNT];

PlayerStep stepList[MAXIMUM_STEP_COUNT];
int stepCount = 0;

PlayerState currentPlayerState = PLAYER_STATE_IDLE;
unsigned long countdownStartTimeInMilliseconds = 0;
unsigned long currentStepStartTimeInMilliseconds = 0;
int indexOfCurrentStepInList = 0;
unsigned long secondsShownOnCountdown = 0;

uint8_t redShownOnPanel = 0;
uint8_t greenShownOnPanel = 0;
uint8_t blueShownOnPanel = 0;

int findFontIndexForCharacter(char digitCharacter) {
  for (int fontIndex = 0; fontIndex < FONT_CHARACTER_COUNT; fontIndex++) {
    if (FONT_CHARACTERS[fontIndex] == digitCharacter) {
      return fontIndex;
    }
  }
  return 0;
}

bool isCharacterInFont(char digitCharacter) {
  for (int fontIndex = 0; fontIndex < FONT_CHARACTER_COUNT; fontIndex++) {
    if (FONT_CHARACTERS[fontIndex] == digitCharacter) {
      return true;
    }
  }
  return false;
}

bool isValidYearText(const String &yearText) {
  int numberOfDigits = yearText.length();
  if (numberOfDigits < 1 || numberOfDigits > MAXIMUM_DIGIT_COUNT) {
    return false;
  }
  for (int digitIndex = 0; digitIndex < numberOfDigits; digitIndex++) {
    if (!isCharacterInFont(yearText.charAt(digitIndex))) {
      return false;
    }
  }
  return true;
}

bool isPositionLitInDigit(char digitCharacter, int column, int row) {
  int fontIndex = findFontIndexForCharacter(digitCharacter);
  return FONT_CHARACTER_ROWS[fontIndex][row][column] == '#';
}

// Vertical snake: down even columns, up odd columns.
int rowForWalkPosition(int column, int positionInColumn) {
  if (column % 2 == 0) {
    return positionInColumn;
  }
  return ROWS_PER_DIGIT - 1 - positionInColumn;
}

void setStepColorFromHue(PlayerStep &step, int hueInHueUnits) {
  int hueSector = hueInHueUnits / HUE_UNITS_PER_HUE_SECTOR;
  int hueUnitsIntoSector = hueInHueUnits % HUE_UNITS_PER_HUE_SECTOR;
  uint8_t risingValue = (hueUnitsIntoSector * FULL_CHANNEL_VALUE + HUE_UNITS_PER_HUE_SECTOR / 2) / HUE_UNITS_PER_HUE_SECTOR;
  uint8_t fallingValue = ((HUE_UNITS_PER_HUE_SECTOR - hueUnitsIntoSector) * FULL_CHANNEL_VALUE + HUE_UNITS_PER_HUE_SECTOR / 2) / HUE_UNITS_PER_HUE_SECTOR;
  step.red = 0;
  step.green = 0;
  step.blue = 0;
  if (hueSector == 0) {
    step.red = FULL_CHANNEL_VALUE;
    step.green = risingValue;
  } else if (hueSector == 1) {
    step.red = fallingValue;
    step.green = FULL_CHANNEL_VALUE;
  } else if (hueSector == 2) {
    step.green = FULL_CHANNEL_VALUE;
    step.blue = risingValue;
  } else if (hueSector == 3) {
    step.green = fallingValue;
    step.blue = FULL_CHANNEL_VALUE;
  } else if (hueSector == 4) {
    step.red = risingValue;
    step.blue = FULL_CHANNEL_VALUE;
  } else {
    step.red = FULL_CHANNEL_VALUE;
    step.blue = fallingValue;
  }
}

int countLitPositionsInYearText(const String &yearText) {
  int numberOfDigits = yearText.length();
  int numberOfLitPositions = 0;
  for (int digitIndex = 0; digitIndex < numberOfDigits; digitIndex++) {
    for (int column = 0; column < COLUMNS_PER_DIGIT; column++) {
      for (int row = 0; row < ROWS_PER_DIGIT; row++) {
        if (isPositionLitInDigit(yearText.charAt(digitIndex), column, row)) {
          numberOfLitPositions++;
        }
      }
    }
  }
  return numberOfLitPositions;
}

int rainbowHueInHueUnits(int indexOfLitPosition, int numberOfLitPositions) {
  if (numberOfLitPositions < 2) {
    return 0;
  }
  return (RAINBOW_LAST_HUE_IN_HUE_UNITS * indexOfLitPosition + (numberOfLitPositions - 1) / 2) / (numberOfLitPositions - 1);
}

int circularHueDistanceInDegrees(int firstHueInDegrees, int secondHueInDegrees) {
  int hueDistance = abs(firstHueInDegrees - secondHueInDegrees);
  if (hueDistance > HALF_CIRCLE_IN_DEGREES) {
    hueDistance = DEGREES_IN_CIRCLE - hueDistance;
  }
  return hueDistance;
}

int pickConfettiHueInDegrees(int previousHueInDegrees, bool isFirstLitPosition) {
  int hueInDegrees = random(DEGREES_IN_CIRCLE);
  if (isFirstLitPosition) {
    return hueInDegrees;
  }
  while (circularHueDistanceInDegrees(hueInDegrees, previousHueInDegrees) < MINIMUM_CONFETTI_HUE_DISTANCE_IN_DEGREES) {
    hueInDegrees = random(DEGREES_IN_CIRCLE);
  }
  return hueInDegrees;
}

int buildStepList(const String &yearText, bool useConfetti) {
  int numberOfLitPositions = countLitPositionsInYearText(yearText);
  int indexOfNextLitPosition = 0;
  int previousConfettiHueInDegrees = 0;
  int numberOfDigits = yearText.length();
  int numberOfSteps = 0;
  for (int digitIndex = 0; digitIndex < numberOfDigits; digitIndex++) {
    if (digitIndex > 0) {
      stepList[numberOfSteps] = {STEP_KIND_GAP, 0, 0, 0};
      numberOfSteps++;
    }
    for (int column = 0; column < COLUMNS_PER_DIGIT; column++) {
      for (int positionInColumn = 0; positionInColumn < ROWS_PER_DIGIT; positionInColumn++) {
        int row = rowForWalkPosition(column, positionInColumn);
        if (isPositionLitInDigit(yearText.charAt(digitIndex), column, row)) {
          int hueInHueUnits = rainbowHueInHueUnits(indexOfNextLitPosition, numberOfLitPositions);
          if (useConfetti) {
            previousConfettiHueInDegrees = pickConfettiHueInDegrees(previousConfettiHueInDegrees, indexOfNextLitPosition == 0);
            hueInHueUnits = previousConfettiHueInDegrees * HUE_UNITS_PER_DEGREE;
          }
          stepList[numberOfSteps].kind = STEP_KIND_LIT;
          setStepColorFromHue(stepList[numberOfSteps], hueInHueUnits);
          indexOfNextLitPosition++;
        } else {
          stepList[numberOfSteps] = {STEP_KIND_DARK, 0, 0, 0};
        }
        numberOfSteps++;
      }
    }
  }
  return numberOfSteps;
}

uint8_t scaleColorChannelByBrightness(uint8_t fullChannelValue) {
  return fullChannelValue * BRIGHTNESS_PERCENT / PERCENT_SCALE;
}

void showColorOnPanel(uint8_t fullRed, uint8_t fullGreen, uint8_t fullBlue) {
  uint8_t scaledRed = scaleColorChannelByBrightness(fullRed);
  uint8_t scaledGreen = scaleColorChannelByBrightness(fullGreen);
  uint8_t scaledBlue = scaleColorChannelByBrightness(fullBlue);
  if (scaledRed == redShownOnPanel && scaledGreen == greenShownOnPanel && scaledBlue == blueShownOnPanel) {
    return;
  }
  panel.fill(Adafruit_NeoPixel::Color(scaledRed, scaledGreen, scaledBlue));
  panel.show();
  redShownOnPanel = scaledRed;
  greenShownOnPanel = scaledGreen;
  blueShownOnPanel = scaledBlue;
}

void showDarkOnPanel() {
  showColorOnPanel(0, 0, 0);
}

void clearBuiltInMatrixFrame() {
  for (int pixelIndex = 0; pixelIndex < MATRIX_PIXEL_COUNT; pixelIndex++) {
    builtInMatrixFrame[pixelIndex] = 0;
  }
}

void drawGlyphIntoFrame(const char* const glyphRows[], int leftColumn) {
  for (int glyphRow = 0; glyphRow < GLYPH_HEIGHT; glyphRow++) {
    for (int glyphColumn = 0; glyphColumn < GLYPH_WIDTH; glyphColumn++) {
      if (glyphRows[glyphRow][glyphColumn] == '#') {
        int frameIndex = (GLYPH_TOP_ROW + glyphRow) * MATRIX_COLUMN_COUNT + leftColumn + glyphColumn;
        builtInMatrixFrame[frameIndex] = MATRIX_GLYPH_BRIGHTNESS;
      }
    }
  }
}

void showIdlePatternOnBuiltInMatrix() {
  clearBuiltInMatrixFrame();
  drawGlyphIntoFrame(IDLE_READY_GLYPH, GLYPH_LEFT_COLUMN);
  matrix.draw(builtInMatrixFrame);
}

void showCountdownSecondsOnBuiltInMatrix(unsigned long secondsRemaining) {
  clearBuiltInMatrixFrame();
  drawGlyphIntoFrame(COUNTDOWN_GLYPHS_ONE_TWO_THREE[secondsRemaining - 1], GLYPH_LEFT_COLUMN);
  matrix.draw(builtInMatrixFrame);
}

void showProgressBarOnBuiltInMatrix() {
  int numberOfLitColumns = (indexOfCurrentStepInList + 1) * MATRIX_COLUMN_COUNT / stepCount;
  clearBuiltInMatrixFrame();
  for (int column = 0; column < numberOfLitColumns; column++) {
    builtInMatrixFrame[PROGRESS_BAR_ROW * MATRIX_COLUMN_COUNT + column] = PROGRESS_BAR_BRIGHTNESS;
  }
  matrix.draw(builtInMatrixFrame);
}

bool buttonIsPressed() {
  return digitalRead(BUTTON_PIN) == LOW;
}

void startCountdown(unsigned long nowInMilliseconds) {
  showDarkOnPanel();
  countdownStartTimeInMilliseconds = nowInMilliseconds;
  secondsShownOnCountdown = 0;
  currentPlayerState = PLAYER_STATE_COUNTDOWN;
}

void startRun(unsigned long nowInMilliseconds) {
  indexOfCurrentStepInList = 0;
  currentStepStartTimeInMilliseconds = nowInMilliseconds;
  currentPlayerState = PLAYER_STATE_RUNNING;
  showProgressBarOnBuiltInMatrix();
}

void finishRun() {
  showDarkOnPanel();
  currentPlayerState = PLAYER_STATE_IDLE;
  showIdlePatternOnBuiltInMatrix();
}

void updateCountdown(unsigned long nowInMilliseconds) {
  unsigned long elapsedMilliseconds = nowInMilliseconds - countdownStartTimeInMilliseconds;
  if (elapsedMilliseconds >= COUNTDOWN_DURATION_IN_MILLISECONDS) {
    startRun(nowInMilliseconds);
    return;
  }
  unsigned long remainingMilliseconds = COUNTDOWN_DURATION_IN_MILLISECONDS - elapsedMilliseconds;
  unsigned long secondsRemaining = (remainingMilliseconds + MILLISECONDS_PER_SECOND - 1) / MILLISECONDS_PER_SECOND;
  if (secondsRemaining != secondsShownOnCountdown) {
    secondsShownOnCountdown = secondsRemaining;
    showCountdownSecondsOnBuiltInMatrix(secondsRemaining);
  }
}

unsigned long durationOfStepInMilliseconds(const PlayerStep &step) {
  if (step.kind == STEP_KIND_GAP) {
    return GAP_DURATION_IN_MILLISECONDS;
  }
  return SLOT_DURATION_IN_MILLISECONDS;
}

void updateRun(unsigned long nowInMilliseconds) {
  unsigned long currentStepDuration = durationOfStepInMilliseconds(stepList[indexOfCurrentStepInList]);
  if (nowInMilliseconds - currentStepStartTimeInMilliseconds >= currentStepDuration) {
    currentStepStartTimeInMilliseconds = currentStepStartTimeInMilliseconds + currentStepDuration;
    indexOfCurrentStepInList++;
    if (indexOfCurrentStepInList >= stepCount) {
      finishRun();
      return;
    }
    showProgressBarOnBuiltInMatrix();
  }
  const PlayerStep &currentStep = stepList[indexOfCurrentStepInList];
  unsigned long elapsedInCurrentStep = nowInMilliseconds - currentStepStartTimeInMilliseconds;
  if (currentStep.kind == STEP_KIND_LIT && elapsedInCurrentStep < FLASH_DURATION_IN_MILLISECONDS) {
    showColorOnPanel(currentStep.red, currentStep.green, currentStep.blue);
  } else {
    showDarkOnPanel();
  }
}

int armYearText(String yearText, String colorMode) {
  if (currentPlayerState != PLAYER_STATE_IDLE || !isValidYearText(yearText)) {
    return ARM_REFUSED;
  }
  randomSeed(millis());
  stepCount = buildStepList(yearText, colorMode == COLOR_MODE_CONFETTI);
  return stepCount;
}

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  panel.begin();
  panel.clear();
  panel.show();
  matrix.begin();
  matrix.setGrayscaleBits(MATRIX_GRAYSCALE_BITS);
  stepCount = buildStepList(DEFAULT_YEAR_TEXT, false);
  showIdlePatternOnBuiltInMatrix();
  Bridge.begin();
  Bridge.provide_safe("arm_year_text", armYearText);
}

void loop() {
  unsigned long nowInMilliseconds = millis();
  if (currentPlayerState == PLAYER_STATE_IDLE && buttonIsPressed()) {
    startCountdown(nowInMilliseconds);
  }
  if (currentPlayerState == PLAYER_STATE_COUNTDOWN) {
    updateCountdown(nowInMilliseconds);
  } else if (currentPlayerState == PLAYER_STATE_RUNNING) {
    updateRun(nowInMilliseconds);
  }
}
