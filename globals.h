#pragma once
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <Adafruit_GFX.h>
#include <WebServer.h>

extern MatrixPanel_I2S_DMA *dma_display;
extern GFXcanvas16 canvas;
extern uint8_t brightness;
extern int menuTheme;
extern float menuPulseSpeed;
extern int menuScrollDivider;
extern int menuAnimSpeed;

enum AppState {
    STATE_MAIN_MENU,
    STATE_GAMES_MENU,
    STATE_GAME_OPTIONS,
    STATE_SETTINGS,
    STATE_PLAY_SNAKE,
    STATE_PLAY_DOOM,
    STATE_PLAY_PACMAN,
    STATE_PLAY_PONG,
    STATE_PLAY_PUYO,
    STATE_PLAY_WARLORDS,
    STATE_PLAY_TRON,
    STATE_PLAY_TANKS
};

extern AppState currentState;

extern int gameInterval;
extern int snakeSpeed;
extern int doomDifficulty;
extern int pacmanStartLevel;
extern int pongDifficulty;
extern int pongPoints;
extern int puyoDifficulty;
extern int warlordsDifficulty;
extern int tronSpeed;
extern int tronTrailMode;
extern int tanksDifficulty;

void renderToMatrix();
