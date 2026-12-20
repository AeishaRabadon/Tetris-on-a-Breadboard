#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/eeprom.h>
#include <avr/pgmspace.h>

#include "timerISR.h"
#include "helper.h"
#include "spiAVR.h"

unsigned char board[20][10];
unsigned char shown[20][10];

unsigned char previousSample[7];
unsigned char stableState[7];
unsigned char pressedEvent[7];

unsigned char screenRequest = 0;
unsigned char statsDirty = 0;
unsigned char gameOverFlag = 0;

unsigned long score = 0;
unsigned long highScores[5];
unsigned int lines = 0;
int level = 1;

int pieceType = 0;
int pieceRotation = 0;
int pieceX = 3;
int pieceY = 0;

int nextType = 0;
unsigned char bag[7];
unsigned char bagIndex = 7;

int fallCounter = 0;
unsigned char buzzerRequest = 0;
unsigned char musicOn = 0;
unsigned char musicRestart = 0;
unsigned char previewDirty = 0;
unsigned char newHighScoreFlag = 0;

const unsigned int colors[8] = {0x0000, 0x07FF, 0xFFE0, 0xA01F, 0x07E0, 0xF800, 0x041F, 0xFD20};

const unsigned char shapes[7][4][2] = {
  {{1, 0}, {1, 1}, {1, 2}, {1, 3}},
  {{0, 0}, {0, 1}, {1, 0}, {1, 1}},
  {{0, 1}, {1, 0}, {1, 1}, {1, 2}},
  {{0, 1}, {0, 2}, {1, 0}, {1, 1}},
  {{0, 0}, {0, 1}, {1, 1}, {1, 2}},
  {{0, 0}, {1, 0}, {1, 1}, {1, 2}},
  {{0, 2}, {1, 0}, {1, 1}, {1, 2}}
};

const unsigned char boxSizes[7] = {4, 2, 3, 3, 3, 3, 3};
const unsigned int scoreTable[5] = {0, 100, 300, 500, 800};

const unsigned int melodyNotes[] PROGMEM = {
  659, 494, 523, 587, 523, 494, 440, 440, 523, 659,
  587, 523, 494, 523, 587, 659, 523, 440, 440, 0,
  587, 698, 880, 784, 698, 659, 523, 659, 587, 523,
  494, 494, 523, 587, 659, 523, 440, 440, 0
};

const unsigned char melodyBeats[] PROGMEM = {
  2, 1, 1, 2, 1, 1, 2, 1, 1, 2,
  1, 1, 3, 1, 2, 2, 2, 2, 2, 2,
  3, 1, 2, 1, 1, 3, 1, 2, 1, 1,
  2, 1, 1, 2, 2, 2, 2, 2, 2
};

const unsigned char font[36][5] = {
  {0x3E, 0x51, 0x49, 0x45, 0x3E},
  {0x00, 0x42, 0x7F, 0x40, 0x00},
  {0x42, 0x61, 0x51, 0x49, 0x46},
  {0x21, 0x41, 0x45, 0x4B, 0x31},
  {0x18, 0x14, 0x12, 0x7F, 0x10},
  {0x27, 0x45, 0x45, 0x45, 0x39},
  {0x3C, 0x4A, 0x49, 0x49, 0x30},
  {0x01, 0x71, 0x09, 0x05, 0x03},
  {0x36, 0x49, 0x49, 0x49, 0x36},
  {0x06, 0x49, 0x49, 0x29, 0x1E},
  {0x7E, 0x11, 0x11, 0x11, 0x7E},
  {0x7F, 0x49, 0x49, 0x49, 0x36},
  {0x3E, 0x41, 0x41, 0x41, 0x22},
  {0x7F, 0x41, 0x41, 0x22, 0x1C},
  {0x7F, 0x49, 0x49, 0x49, 0x41},
  {0x7F, 0x09, 0x09, 0x09, 0x01},
  {0x3E, 0x41, 0x49, 0x49, 0x7A},
  {0x7F, 0x08, 0x08, 0x08, 0x7F},
  {0x00, 0x41, 0x7F, 0x41, 0x00},
  {0x20, 0x40, 0x41, 0x3F, 0x01},
  {0x7F, 0x08, 0x14, 0x22, 0x41},
  {0x7F, 0x40, 0x40, 0x40, 0x40},
  {0x7F, 0x02, 0x0C, 0x02, 0x7F},
  {0x7F, 0x04, 0x08, 0x10, 0x7F},
  {0x3E, 0x41, 0x41, 0x41, 0x3E},
  {0x7F, 0x09, 0x09, 0x09, 0x06},
  {0x3E, 0x41, 0x51, 0x21, 0x5E},
  {0x7F, 0x09, 0x19, 0x29, 0x46},
  {0x46, 0x49, 0x49, 0x49, 0x31},
  {0x01, 0x01, 0x7F, 0x01, 0x01},
  {0x3F, 0x40, 0x40, 0x40, 0x3F},
  {0x1F, 0x20, 0x40, 0x20, 0x1F},
  {0x3F, 0x40, 0x38, 0x40, 0x3F},
  {0x63, 0x14, 0x08, 0x14, 0x63},
  {0x07, 0x08, 0x70, 0x08, 0x07},
  {0x61, 0x51, 0x49, 0x45, 0x43}
};

typedef struct task {
  int state;
  unsigned long period;
  unsigned long elapsedTime;
  int (*TickFct)(int);
} task;

const unsigned long GCD_PERIOD = 5;

task tasks[4];
const unsigned short tasksNum = 4;

enum Button_States { BUTTON_SMStart, BUTTON_SCAN };
int TickFct_Button(int state);

enum Game_States { GAME_SMStart, GAME_RESET, GAME_TITLE, GAME_NEW, GAME_PLAY, GAME_PAUSE, GAME_OVER };
int TickFct_Game(int state);

enum Buzzer_States { BUZZER_SMStart, BUZZER_IDLE, BUZZER_MUSIC, BUZZER_SFX };
int TickFct_Buzzer(int state);

enum Display_States { DISPLAY_SMStart, DISPLAY_IDLE, DISPLAY_TITLE, DISPLAY_PLAYSCREEN, DISPLAY_PAUSED, DISPLAY_GAMEOVER, DISPLAY_FIELD };
int TickFct_Display(int state);

void TimerISR() {
  unsigned char i;
  for (i = 0; i < tasksNum; ++i) {
    if (tasks[i].elapsedTime >= tasks[i].period) {
      tasks[i].state = tasks[i].TickFct(tasks[i].state);
      tasks[i].elapsedTime = 0;
    }
    tasks[i].elapsedTime += GCD_PERIOD;
  }
}

void sendCommand(unsigned char command) {
  PORTB = SetBit(PORTB, 0, 0);
  PORTB = SetBit(PORTB, PIN_SS, 0);
  SPI_SEND(command);
  PORTB = SetBit(PORTB, PIN_SS, 1);
}

void sendData(unsigned char value) {
  PORTB = SetBit(PORTB, 0, 1);
  PORTB = SetBit(PORTB, PIN_SS, 0);
  SPI_SEND(value);
  PORTB = SetBit(PORTB, PIN_SS, 1);
}

void hardwareReset() {
  PORTD = SetBit(PORTD, 7, 0);
  _delay_ms(200);
  PORTD = SetBit(PORTD, 7, 1);
  _delay_ms(200);
}

void sendList(unsigned char command, const unsigned char *data, unsigned char length) {
  unsigned char index = 0;
  sendCommand(command);
  for (index = 0; index < length; index++) {
    sendData(data[index]);
  }
}

void initDisplay() {
  const unsigned char frameRate[] = {0x01, 0x2C, 0x2D};
  const unsigned char frameRateThree[] = {0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D};
  const unsigned char inversion[] = {0x07};
  const unsigned char powerOne[] = {0xA2, 0x02, 0x84};
  const unsigned char powerTwo[] = {0xC5};
  const unsigned char powerThree[] = {0x0A, 0x00};
  const unsigned char powerFour[] = {0x8A, 0x2A};
  const unsigned char powerFive[] = {0x8A, 0xEE};
  const unsigned char vcom[] = {0x0E};
  const unsigned char madctl[] = {0xC0};
  const unsigned char colorMode[] = {0x05};
  const unsigned char columns[] = {0x00, 0x00, 0x00, 0x7F};
  const unsigned char rows[] = {0x00, 0x00, 0x00, 0x9F};
  const unsigned char gammaPositive[] = {0x02, 0x1C, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2D, 0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10};
  const unsigned char gammaNegative[] = {0x03, 0x1D, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D, 0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10};

  SPI_INIT();
  PORTB = SetBit(PORTB, PIN_SS, 1);
  hardwareReset();
  sendCommand(0x01);
  _delay_ms(150);
  sendCommand(0x11);
  _delay_ms(200);
  sendList(0xB1, frameRate, 3);
  sendList(0xB2, frameRate, 3);
  sendList(0xB3, frameRateThree, 6);
  sendList(0xB4, inversion, 1);
  sendList(0xC0, powerOne, 3);
  sendList(0xC1, powerTwo, 1);
  sendList(0xC2, powerThree, 2);
  sendList(0xC3, powerFour, 2);
  sendList(0xC4, powerFive, 2);
  sendList(0xC5, vcom, 1);
  sendCommand(0x20);
  sendList(0x36, madctl, 1);
  sendList(0x3A, colorMode, 1);
  sendList(0x2A, columns, 4);
  sendList(0x2B, rows, 4);
  sendList(0xE0, gammaPositive, 16);
  sendList(0xE1, gammaNegative, 16);
  sendCommand(0x13);
  _delay_ms(10);
  sendCommand(0x29);
  _delay_ms(100);
}

void setWindow(int left, int top, int right, int bottom) {
  sendCommand(0x2A);
  sendData(0);
  sendData(left);
  sendData(0);
  sendData(right);
  sendCommand(0x2B);
  sendData(0);
  sendData(top);
  sendData(0);
  sendData(bottom);
  sendCommand(0x2C);
  PORTB = SetBit(PORTB, 0, 1);
  PORTB = SetBit(PORTB, PIN_SS, 0);
}

void fillRect(int x, int y, int width, int height, unsigned int color) {
  unsigned char high = color >> 8;
  unsigned char low = color & 0xFF;
  unsigned long count = (unsigned long)width * height;
  setWindow(x, y, x + width - 1, y + height - 1);
  while (count > 0) {
    SPI_SEND(high);
    SPI_SEND(low);
    count--;
  }
  PORTB = SetBit(PORTB, PIN_SS, 1);
}

void drawCellAt(int pixelX, int pixelY, unsigned char value) {
  unsigned int fill = 0;
  unsigned int pixel = 0;
  unsigned char edge = 0;
  int pixelRow = 0;
  int pixelColumn = 0;
  if (value < 8) {
    fill = colors[value];
  }
  setWindow(pixelX, pixelY, pixelX + 7, pixelY + 7);
  for (pixelRow = 0; pixelRow < 8; pixelRow++) {
    for (pixelColumn = 0; pixelColumn < 8; pixelColumn++) {
      if (pixelRow == 7 || pixelColumn == 7) {
        edge = 1;
      }
      else {
        edge = 0;
      }
      if (value == 8) {
        if (edge == 1) {
          pixel = 0x1082;
        }
        else if (pixelRow == 0 || pixelRow == 6 || pixelColumn == 0 || pixelColumn == 6) {
          pixel = 0xBDF7;
        }
        else {
          pixel = 0x0000;
        }
      }
      else if (value == 0) {
        if (edge == 1) {
          pixel = 0x1082;
        }
        else {
          pixel = 0x0000;
        }
      }
      else {
        if (edge == 1) {
          pixel = 0x0000;
        }
        else {
          pixel = fill;
        }
      }
      SPI_SEND(pixel >> 8);
      SPI_SEND(pixel & 0xFF);
    }
  }
  PORTB = SetBit(PORTB, PIN_SS, 1);
}

void drawCell(int column, int row, unsigned char value) {
  drawCellAt(column * 8, row * 8, value);
}

void drawGlyph(int x, int y, int glyph, unsigned int color, int scale) {
  unsigned int pixel = 0;
  unsigned char on = 0;
  int pixelRow = 0;
  int pixelColumn = 0;
  int fontRow = 0;
  int fontColumn = 0;
  setWindow(x, y, x + 6 * scale - 1, y + 8 * scale - 1);
  for (pixelRow = 0; pixelRow < 8 * scale; pixelRow++) {
    fontRow = pixelRow / scale;
    for (pixelColumn = 0; pixelColumn < 6 * scale; pixelColumn++) {
      fontColumn = pixelColumn / scale;
      on = 0;
      if (glyph >= 0 && fontColumn < 5 && fontRow < 7) {
        if ((font[glyph][fontColumn] >> fontRow) & 1) {
          on = 1;
        }
      }
      if (on == 1) {
        pixel = color;
      }
      else {
        pixel = 0x0000;
      }
      SPI_SEND(pixel >> 8);
      SPI_SEND(pixel & 0xFF);
    }
  }
  PORTB = SetBit(PORTB, PIN_SS, 1);
}

void drawText(int x, int y, const char *text, unsigned int color, int scale) {
  int offset = 0;
  int glyph = 0;
  char letter = 0;
  while (text[offset] != 0) {
    letter = text[offset];
    glyph = -1;
    if (letter >= '0' && letter <= '9') {
      glyph = letter - '0';
    }
    else if (letter >= 'A' && letter <= 'Z') {
      glyph = 10 + letter - 'A';
    }
    drawGlyph(x + offset * 6 * scale, y, glyph, color, scale);
    offset++;
  }
}

void drawNumber(int x, int y, unsigned long value, int digits, unsigned int color) {
  char text[8];
  int index = 0;
  for (index = digits - 1; index >= 0; index--) {
    text[index] = '0' + value % 10;
    value = value / 10;
  }
  text[digits] = 0;
  drawText(x, y, text, color, 1);
}

void drawStats() {
  drawNumber(84, 14, score, 6, 0x07FF);
  drawNumber(84, 44, level, 2, 0x07FF);
  drawNumber(84, 74, lines, 3, 0x07FF);
}

void drawScoreRow(int rank, int y) {
  char label[2];
  unsigned int color = 0x07FF;
  label[0] = '1' + rank;
  label[1] = 0;
  if (rank == 0) {
    color = 0xFFE0;
  }
  drawText(40, y, label, 0xFFFF, 1);
  drawNumber(52, y, highScores[rank], 6, color);
}

void getCell(int type, int rotation, int index, int &row, int &column) {
  int turn = 0;
  int newRow = 0;
  int newColumn = 0;
  row = shapes[type][index][0];
  column = shapes[type][index][1];
  for (turn = 0; turn < rotation; turn++) {
    newRow = column;
    newColumn = boxSizes[type] - 1 - row;
    row = newRow;
    column = newColumn;
  }
}

void drawPreview() {
  int index = 0;
  int row = 0;
  int column = 0;
  int offsetX = (4 - boxSizes[nextType]) * 4;
  fillRect(88, 106, 32, 16, 0x0000);
  for (index = 0; index < 4; index++) {
    getCell(nextType, 0, index, row, column);
    drawCellAt(88 + offsetX + column * 8, 106 + row * 8, nextType + 1);
  }
}

unsigned char collides(int testX, int testY, int testType, int testRotation) {
  int index = 0;
  int row = 0;
  int column = 0;
  int cellX = 0;
  int cellY = 0;
  for (index = 0; index < 4; index++) {
    getCell(testType, testRotation, index, row, column);
    cellX = testX + column;
    cellY = testY + row;
    if (cellX < 0 || cellX > 9 || cellY > 19) {
      return 1;
    }
    if (cellY >= 0 && board[cellY][cellX] != 0) {
      return 1;
    }
  }
  return 0;
}

void renderSlice() {
  static int scanIndex = 0;
  int pieceCellX[4];
  int pieceCellY[4];
  int ghostCellY[4];
  int ghostY = pieceY;
  int index = 0;
  int examined = 0;
  int drawn = 0;
  int row = 0;
  int column = 0;
  int cellRow = 0;
  int cellColumn = 0;
  unsigned char value = 0;

  while (!collides(pieceX, ghostY + 1, pieceType, pieceRotation)) {
    ghostY = ghostY + 1;
  }

  for (index = 0; index < 4; index++) {
    getCell(pieceType, pieceRotation, index, cellRow, cellColumn);
    pieceCellX[index] = pieceX + cellColumn;
    pieceCellY[index] = pieceY + cellRow;
    ghostCellY[index] = ghostY + cellRow;
  }

  while (examined < 200 && drawn < 4) {
    row = scanIndex / 10;
    column = scanIndex % 10;
    value = board[row][column];
    for (index = 0; index < 4; index++) {
      if (value == 0 && pieceCellX[index] == column && ghostCellY[index] == row) {
        value = 8;
      }
    }
    for (index = 0; index < 4; index++) {
      if (pieceCellX[index] == column && pieceCellY[index] == row) {
        value = pieceType + 1;
      }
    }
    if (value != shown[row][column]) {
      drawCell(column, row, value);
      shown[row][column] = value;
      drawn++;
    }
    scanIndex++;
    if (scanIndex >= 200) {
      scanIndex = 0;
    }
    examined++;
  }
}

unsigned char readButton(unsigned char index) {
  switch (index) {
    case 0:
      return GetBit(PIND, 2) ? 1 : 0;
    case 1:
      return GetBit(PIND, 3) ? 1 : 0;
    case 2:
      return GetBit(PIND, 4) ? 1 : 0;
    case 3:
      return GetBit(PIND, 5) ? 1 : 0;
    case 4:
      return GetBit(PIND, 6) ? 1 : 0;
    case 5:
      return GetBit(PINC, 0) ? 1 : 0;
    case 6:
      return GetBit(PINC, 1) ? 1 : 0;
    default:
      return 0;
  }
}

void loadHighScores() {
  int rank = 0;
  unsigned long stored = 0;
  for (rank = 0; rank < 5; rank++) {
    stored = eeprom_read_dword((const uint32_t *)(rank * 4));
    if (stored == 0xFFFFFFFFUL) {
      highScores[rank] = 0;
    }
    else {
      highScores[rank] = stored;
    }
  }
}

void saveHighScore() {
  int position = 0;
  int rank = 0;
  newHighScoreFlag = 0;
  if (score == 0) {
    return;
  }
  while (position < 5 && score <= highScores[position]) {
    position++;
  }
  if (position >= 5) {
    return;
  }
  for (rank = 4; rank > position; rank--) {
    highScores[rank] = highScores[rank - 1];
  }
  highScores[position] = score;
  for (rank = position; rank < 5; rank++) {
    eeprom_update_dword((uint32_t *)(rank * 4), highScores[rank]);
  }
  newHighScoreFlag = 1;
}

unsigned char wasPressed(unsigned char index) {
  unsigned char result = pressedEvent[index];
  pressedEvent[index] = 0;
  return result;
}

unsigned int randomState = 1;

unsigned int nextRandom() {
  randomState = randomState * 25173 + 13849;
  return randomState >> 8;
}

void clearShown() {
  int row = 0;
  int column = 0;
  for (row = 0; row < 20; row++) {
    for (column = 0; column < 10; column++) {
      shown[row][column] = 255;
    }
  }
}

void clearBoard() {
  int row = 0;
  int column = 0;
  for (row = 0; row < 20; row++) {
    for (column = 0; column < 10; column++) {
      board[row][column] = 0;
    }
  }
}

int drawFromBag() {
  int index = 0;
  int swapIndex = 0;
  unsigned char held = 0;
  if (bagIndex >= 7) {
    for (index = 0; index < 7; index++) {
      bag[index] = index;
    }
    for (index = 6; index > 0; index--) {
      swapIndex = nextRandom() % (index + 1);
      held = bag[index];
      bag[index] = bag[swapIndex];
      bag[swapIndex] = held;
    }
    bagIndex = 0;
  }
  held = bag[bagIndex];
  bagIndex++;
  return held;
}

void spawnPiece() {
  pieceType = nextType;
  nextType = drawFromBag();
  previewDirty = 1;
  pieceRotation = 0;
  if (pieceType == 1) {
    pieceX = 4;
  }
  else {
    pieceX = 3;
  }
  pieceY = 0;
  if (collides(pieceX, pieceY, pieceType, pieceRotation)) {
    gameOverFlag = 1;
  }
}

void clearLines() {
  int cleared = 0;
  int row = 19;
  int column = 0;
  int moveRow = 0;
  unsigned char full = 0;
  while (row >= 0) {
    full = 1;
    for (column = 0; column < 10; column++) {
      if (board[row][column] == 0) {
        full = 0;
      }
    }
    if (full == 1) {
      for (moveRow = row; moveRow > 0; moveRow--) {
        for (column = 0; column < 10; column++) {
          board[moveRow][column] = board[moveRow - 1][column];
        }
      }
      for (column = 0; column < 10; column++) {
        board[0][column] = 0;
      }
      cleared++;
    }
    else {
      row--;
    }
  }
  if (cleared > 0) {
    score = score + scoreTable[cleared] * (unsigned long)level;
    lines = lines + cleared;
    level = 1 + lines / 4;
    statsDirty = 1;
    buzzerRequest = 4 + cleared;
  }
}

void lockPiece() {
  int index = 0;
  int row = 0;
  int column = 0;
  int cellY = 0;
  int cellX = 0;
  for (index = 0; index < 4; index++) {
    getCell(pieceType, pieceRotation, index, row, column);
    cellX = pieceX + column;
    cellY = pieceY + row;
    if (cellY >= 0) {
      board[cellY][cellX] = pieceType + 1;
    }
  }
  buzzerRequest = 3;
  clearLines();
  fallCounter = 0;
  spawnPiece();
}

void hardDrop() {
  while (!collides(pieceX, pieceY + 1, pieceType, pieceRotation)) {
    pieceY = pieceY + 1;
  }
  lockPiece();
}

void tryMove(int direction) {
  if (!collides(pieceX + direction, pieceY, pieceType, pieceRotation)) {
    pieceX = pieceX + direction;
    buzzerRequest = 1;
  }
}

void rotatePiece() {
  int newRotation = (pieceRotation + 1) % 4;
  int attempt = 0;
  int offset = 0;
  for (attempt = 0; attempt < 5; attempt++) {
    offset = (attempt + 1) / 2;
    if (attempt % 2 == 1) {
      offset = -offset;
    }
    if (!collides(pieceX + offset, pieceY, pieceType, newRotation)) {
      pieceX = pieceX + offset;
      pieceRotation = newRotation;
      buzzerRequest = 2;
      return;
    }
  }
}

int TickFct_Button(int state) {
  unsigned char index = 0;
  unsigned char sample = 0;

  switch (state) {
    case BUTTON_SMStart:
      state = BUTTON_SCAN;
      break;

    case BUTTON_SCAN:
      state = BUTTON_SCAN;
      break;

    default:
      state = BUTTON_SMStart;
      break;
  }

  switch (state) {
    case BUTTON_SCAN:
      for (index = 0; index < 7; index++) {
        sample = readButton(index);
        if (sample == previousSample[index] && sample != stableState[index]) {
          stableState[index] = sample;
          if (sample == 1) {
            pressedEvent[index] = 1;
          }
        }
        previousSample[index] = sample;
      }
      break;

    default:
      break;
  }

  return state;
}

int TickFct_Game(int state) {
  static unsigned char heldDirection = 0;
  static unsigned char repeatCounter = 0;
  static unsigned int seedCounter = 0;
  unsigned char startPressed = wasPressed(4);
  unsigned char resetPressed = wasPressed(6);
  unsigned char rotatePressed = wasPressed(2);
  unsigned char hardDropPressed = wasPressed(5);
  unsigned char direction = 0;
  int interval = 0;

  switch (state) {
    case GAME_SMStart:
      state = GAME_RESET;
      break;

    case GAME_RESET:
      state = GAME_TITLE;
      break;

    case GAME_TITLE:
      if (startPressed) {
        state = GAME_NEW;
      }
      else {
        state = GAME_TITLE;
      }
      break;

    case GAME_NEW:
      state = GAME_PLAY;
      break;

    case GAME_PLAY:
      if (resetPressed) {
        state = GAME_RESET;
      }
      else if (gameOverFlag) {
        saveHighScore();
        screenRequest = 5;
        buzzerRequest = 4;
        musicOn = 0;
        state = GAME_OVER;
      }
      else if (startPressed) {
        screenRequest = 3;
        musicOn = 0;
        state = GAME_PAUSE;
      }
      else {
        state = GAME_PLAY;
      }
      break;

    case GAME_PAUSE:
      if (resetPressed) {
        state = GAME_RESET;
      }
      else if (startPressed) {
        fallCounter = 0;
        screenRequest = 4;
        musicOn = 1;
        state = GAME_PLAY;
      }
      else {
        state = GAME_PAUSE;
      }
      break;

    case GAME_OVER:
      if (resetPressed) {
        state = GAME_RESET;
      }
      else if (startPressed) {
        state = GAME_NEW;
      }
      else {
        state = GAME_OVER;
      }
      break;

    default:
      state = GAME_SMStart;
      break;
  }

  switch (state) {
    case GAME_RESET:
      clearBoard();
      score = 0;
      lines = 0;
      level = 1;
      gameOverFlag = 0;
      musicOn = 0;
      screenRequest = 1;
      break;

    case GAME_TITLE:
      seedCounter++;
      break;

    case GAME_NEW:
      randomState = seedCounter + 1;
      clearBoard();
      score = 0;
      lines = 0;
      level = 1;
      gameOverFlag = 0;
      heldDirection = 0;
      fallCounter = 0;
      newHighScoreFlag = 0;
      bagIndex = 7;
      nextType = drawFromBag();
      spawnPiece();
      musicOn = 1;
      musicRestart = 1;
      screenRequest = 2;
      break;

    case GAME_PLAY:
      if (stableState[0] && !stableState[1]) {
        direction = 1;
      }
      else if (stableState[1] && !stableState[0]) {
        direction = 2;
      }

      if (direction != heldDirection) {
        heldDirection = direction;
        if (direction == 1) {
          tryMove(-1);
          repeatCounter = 18;
        }
        else if (direction == 2) {
          tryMove(1);
          repeatCounter = 18;
        }
      }
      else if (direction != 0) {
        repeatCounter--;
        if (repeatCounter == 0) {
          if (direction == 1) {
            tryMove(-1);
          }
          else {
            tryMove(1);
          }
          repeatCounter = 6;
        }
      }

      if (rotatePressed) {
        rotatePiece();
      }

      if (hardDropPressed) {
        hardDrop();
      }

      interval = 80 - (level - 1) * 8;
      if (interval < 10) {
        interval = 10;
      }
      if (stableState[3] && interval > 5) {
        interval = 5;
      }
      fallCounter++;
      if (fallCounter >= interval) {
        fallCounter = 0;
        if (!collides(pieceX, pieceY + 1, pieceType, pieceRotation)) {
          pieceY = pieceY + 1;
        }
        else {
          lockPiece();
        }
      }
      break;

    default:
      break;
  }

  return state;
}

void soundOn(unsigned int frequency) {
  OCR1A = 1000000UL / frequency - 1;
  TCNT1 = 0;
  TCCR1A = (1 << COM1A0);
  TCCR1B = (1 << WGM12) | (1 << CS11);
}

void soundOff() {
  TCCR1A = 0;
  TCCR1B = 0;
  PORTB = SetBit(PORTB, 1, 0);
}

int TickFct_Buzzer(int state) {
  static unsigned char activeRequest = 0;
  static unsigned int effectTick = 0;
  static unsigned int effectLength = 0;
  static unsigned int noteIndex = 0;
  static unsigned int noteTick = 0;
  static unsigned int noteLength = 0;
  static unsigned int noteFrequency = 0;
  static unsigned char resumeFlag = 0;
  unsigned int frequency = 0;
  unsigned char beats = 0;
  int eighthTicks = 0;

  switch (state) {
    case BUZZER_SMStart:
      state = BUZZER_IDLE;
      break;

    case BUZZER_IDLE:
      if (buzzerRequest != 0) {
        activeRequest = buzzerRequest;
        buzzerRequest = 0;
        effectTick = 0;
        state = BUZZER_SFX;
      }
      else if (musicOn) {
        resumeFlag = 1;
        state = BUZZER_MUSIC;
      }
      else {
        state = BUZZER_IDLE;
      }
      break;

    case BUZZER_MUSIC:
      if (buzzerRequest != 0) {
        activeRequest = buzzerRequest;
        buzzerRequest = 0;
        effectTick = 0;
        state = BUZZER_SFX;
      }
      else if (!musicOn) {
        state = BUZZER_IDLE;
      }
      else {
        state = BUZZER_MUSIC;
      }
      break;

    case BUZZER_SFX:
      if (buzzerRequest != 0) {
        activeRequest = buzzerRequest;
        buzzerRequest = 0;
        effectTick = 0;
        state = BUZZER_SFX;
      }
      else if (effectTick >= effectLength) {
        if (musicOn) {
          resumeFlag = 1;
          state = BUZZER_MUSIC;
        }
        else {
          state = BUZZER_IDLE;
        }
      }
      else {
        state = BUZZER_SFX;
      }
      break;

    default:
      state = BUZZER_SMStart;
      break;
  }

  switch (state) {
    case BUZZER_IDLE:
      soundOff();
      break;

    case BUZZER_MUSIC:
      if (musicRestart) {
        musicRestart = 0;
        noteIndex = 0;
        noteTick = 0;
        noteLength = 0;
        noteFrequency = 0;
      }
      if (resumeFlag) {
        resumeFlag = 0;
        if (noteFrequency != 0 && noteTick + 1 < noteLength) {
          soundOn(noteFrequency);
        }
        else {
          soundOff();
        }
      }
      if (noteTick >= noteLength) {
        noteFrequency = pgm_read_word(&melodyNotes[noteIndex]);
        beats = pgm_read_byte(&melodyBeats[noteIndex]);
        eighthTicks = 24 - (level - 1) * 2;
        if (eighthTicks < 8) {
          eighthTicks = 8;
        }
        noteLength = beats * eighthTicks;
        noteTick = 0;
        noteIndex++;
        if (noteIndex >= sizeof(melodyBeats)) {
          noteIndex = 0;
        }
        if (noteFrequency != 0) {
          soundOn(noteFrequency);
        }
        else {
          soundOff();
        }
      }
      else if (noteTick + 1 == noteLength) {
        soundOff();
      }
      noteTick++;
      break;

    case BUZZER_SFX:
      if (effectTick == 0) {
        switch (activeRequest) {
          case 1:
            frequency = 1000;
            effectLength = 2;
            break;

          case 2:
            frequency = 1200;
            effectLength = 3;
            break;

          case 3:
            frequency = 400;
            effectLength = 6;
            break;

          case 4:
            frequency = 150;
            effectLength = 60;
            break;

          case 5:
            frequency = 1000;
            effectLength = 12;
            break;

          case 6:
            frequency = 1250;
            effectLength = 15;
            break;

          case 7:
            frequency = 1600;
            effectLength = 18;
            break;

          default:
            frequency = 2000;
            effectLength = 25;
            break;
        }
        soundOn(frequency);
      }
      effectTick++;
      break;

    default:
      break;
  }

  return state;
}

int TickFct_Display(int state) {
  static unsigned char displayStep = 0;
  static unsigned char displayDone = 0;
  unsigned char request = screenRequest;
  screenRequest = 0;

  if (request != 0) {
    displayStep = 0;
    displayDone = 0;
    switch (request) {
      case 1:
        state = DISPLAY_TITLE;
        break;

      case 2:
        state = DISPLAY_PLAYSCREEN;
        break;

      case 3:
        state = DISPLAY_PAUSED;
        break;

      case 4:
        clearShown();
        state = DISPLAY_FIELD;
        break;

      default:
        state = DISPLAY_GAMEOVER;
        break;
    }
  }
  else {
    switch (state) {
      case DISPLAY_SMStart:
        state = DISPLAY_IDLE;
        break;

      case DISPLAY_IDLE:
        state = DISPLAY_IDLE;
        break;

      case DISPLAY_TITLE:
      case DISPLAY_PAUSED:
      case DISPLAY_GAMEOVER:
        if (displayDone) {
          state = DISPLAY_IDLE;
        }
        break;

      case DISPLAY_PLAYSCREEN:
        if (displayDone) {
          state = DISPLAY_FIELD;
        }
        break;

      case DISPLAY_FIELD:
        state = DISPLAY_FIELD;
        break;

      default:
        state = DISPLAY_SMStart;
        break;
    }
  }

  switch (state) {
    case DISPLAY_TITLE:
      if (displayStep < 40) {
        fillRect(0, displayStep * 4, 128, 4, 0x0000);
      }
      else if (displayStep == 40) {
        drawText(10, 10, "TETRIS", 0x07FF, 3);
      }
      else if (displayStep == 41) {
        drawText(31, 48, "HIGH SCORES", 0xFFFF, 1);
      }
      else if (displayStep < 47) {
        drawScoreRow(displayStep - 42, 62 + (displayStep - 42) * 12);
      }
      else {
        drawText(31, 134, "PRESS START", 0xFFFF, 1);
        displayDone = 1;
      }
      displayStep++;
      break;

    case DISPLAY_PLAYSCREEN:
      if (displayStep < 40) {
        fillRect(0, displayStep * 4, 128, 4, 0x0000);
      }
      else if (displayStep == 40) {
        fillRect(80, 0, 1, 160, 0x7BEF);
      }
      else if (displayStep == 41) {
        drawText(84, 4, "SCORE", 0xFFFF, 1);
      }
      else if (displayStep == 42) {
        drawText(84, 34, "LEVEL", 0xFFFF, 1);
      }
      else if (displayStep == 43) {
        drawText(84, 64, "LINES", 0xFFFF, 1);
      }
      else if (displayStep == 44) {
        clearShown();
        drawNumber(84, 14, score, 6, 0x07FF);
      }
      else if (displayStep == 45) {
        drawNumber(84, 44, level, 2, 0x07FF);
      }
      else if (displayStep == 46) {
        drawNumber(84, 74, lines, 3, 0x07FF);
      }
      else if (displayStep == 47) {
        drawText(84, 94, "NEXT", 0xFFFF, 1);
      }
      else {
        drawPreview();
        statsDirty = 0;
        previewDirty = 0;
        displayDone = 1;
      }
      displayStep++;
      break;

    case DISPLAY_PAUSED:
      if (displayStep == 0) {
        fillRect(4, 72, 72, 24, 0x0000);
      }
      else {
        drawText(4, 76, "PAUSED", 0xFFFF, 2);
        displayDone = 1;
      }
      displayStep++;
      break;

    case DISPLAY_GAMEOVER:
      if (displayStep < 40) {
        fillRect(0, displayStep * 4, 128, 4, 0x0000);
      }
      else if (displayStep == 40) {
        drawText(10, 8, "GAME OVER", 0xF800, 2);
      }
      else if (displayStep == 41) {
        drawText(49, 32, "SCORE", 0xFFFF, 1);
      }
      else if (displayStep == 42) {
        drawNumber(46, 42, score, 6, 0x07FF);
      }
      else if (displayStep == 43) {
        if (newHighScoreFlag) {
          drawText(22, 56, "NEW HIGH SCORE", 0xFFE0, 1);
        }
      }
      else if (displayStep == 44) {
        drawText(31, 72, "HIGH SCORES", 0xFFFF, 1);
      }
      else if (displayStep < 50) {
        drawScoreRow(displayStep - 45, 84 + (displayStep - 45) * 12);
      }
      else {
        drawText(31, 148, "PRESS START", 0xFFFF, 1);
        displayDone = 1;
      }
      displayStep++;
      break;

    case DISPLAY_FIELD:
      if (statsDirty) {
        statsDirty = 0;
        drawStats();
      }
      else if (previewDirty) {
        previewDirty = 0;
        drawPreview();
      }
      else {
        renderSlice();
      }
      break;

    default:
      break;
  }

  return state;
}

int main(void) {
  unsigned char i = 0;

  DDRB = 0b00000011;
  PORTB = 0x00;

  DDRC = 0b00000000;
  PORTC = 0x00;

  DDRD = 0b10000000;
  PORTD = 0x00;

  initDisplay();
  loadHighScores();

  i = 0;
  tasks[i].state = BUTTON_SMStart;
  tasks[i].period = 10;
  tasks[i].elapsedTime = tasks[i].period;
  tasks[i].TickFct = &TickFct_Button;
  i++;
  tasks[i].state = GAME_SMStart;
  tasks[i].period = 10;
  tasks[i].elapsedTime = tasks[i].period;
  tasks[i].TickFct = &TickFct_Game;
  i++;
  tasks[i].state = BUZZER_SMStart;
  tasks[i].period = 10;
  tasks[i].elapsedTime = tasks[i].period;
  tasks[i].TickFct = &TickFct_Buzzer;
  i++;
  tasks[i].state = DISPLAY_SMStart;
  tasks[i].period = 5;
  tasks[i].elapsedTime = tasks[i].period;
  tasks[i].TickFct = &TickFct_Display;

  TimerSet(5);
  TimerOn();

  while (1) {}

  return 0;
}