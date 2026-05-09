#include "globals.h"

MatrixPanel_I2S_DMA *dma_display = nullptr;
GFXcanvas16 canvas(128, 64);
uint8_t brightness = 10;
int menuTheme = 0;
AppState currentState = STATE_MAIN_MENU;

int gameInterval = 40;
int snakeSpeed = 1;
int snakePlayers = 1;
int pacmanStartLevel = 0;
int pongDifficulty = 1;
int pongPoints = 5;
int pongPlayers = 1;
int puyoDifficulty = 1;
int puyoPlayers = 1;
int warlordsDifficulty = 1;
int warlordsPlayers = 1;
int warlordsPowerups = 1;
int tronSpeed = 1;
int tronTrailMode = 0;
int tronPlayers = 1;
int tanksDifficulty = 1;
int tanksPlayers = 1;
int escapePlayers = 4;
int game1943Players = 1;
float menuPulseSpeed = 0.03f;
int menuScrollDivider = 5;
int menuAnimSpeed = 1;

bool demoMode = false;
unsigned long demoTimer = 0;

void renderToMatrix() {
  uint16_t* buffer = canvas.getBuffer();
  for (int py = 0; py < 64; py++) {
    int logicalX = 63 - py;
    int rijOffset = py << 7;
    for (int px = 0; px < 128; px++) {
      uint16_t kleur = buffer[rijOffset + px];
      int p = px >> 5;
      int logicalY = px & 31;
      int globalLogicalX = (p << 6) + logicalX;
      dma_display->drawPixel(globalLogicalX, logicalY, kleur);
    }
  }
}
