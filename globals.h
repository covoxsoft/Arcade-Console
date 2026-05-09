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
    STATE_SPLASH_SCREEN,
    STATE_COUNTDOWN,
    STATE_PLAY_SNAKE,
    STATE_PLAY_PACMAN,
    STATE_PLAY_PONG,
    STATE_PLAY_PUYO,
    STATE_PLAY_WARLORDS,
    STATE_PLAY_TRON,
    STATE_PLAY_TANKS,
    STATE_PLAY_ESCAPE,
    STATE_PLAY_1943,
    STATE_DEMO_COVOX_SPLASH
};

extern AppState currentState;

extern int gameInterval;
extern int snakeSpeed;
extern int snakePlayers;
extern int pacmanStartLevel;
extern int pongDifficulty;
extern int pongPoints;
extern int pongPlayers;
extern int puyoDifficulty;
extern int puyoPlayers;
extern int warlordsDifficulty;
extern int warlordsPlayers;
extern int warlordsPowerups;
extern int tronSpeed;
extern int tronTrailMode;
extern int tronPlayers;
extern int tanksDifficulty;
extern int tanksPlayers;
extern int escapePlayers;
extern int game1943Players;


extern bool demoMode;
extern unsigned long demoTimer;

void renderToMatrix();
