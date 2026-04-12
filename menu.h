#pragma once
#include <stdint.h>

void menuInit();
void menuLoop();
void gamesMenuInit();
void gamesMenuLoop();
void gameOptionsInit(int gameIndex);
void gameOptionsLoop();

void splashInit(int selectedGame, int players);
void splashLoop();

void startCountdown(int selectedGame, int players);
void countdownLoop();

void demoCovoxSplashLoop();
void demoStartNextGame();


void drawMenuBackground();
void drawMenuTitle(const char* title, int x, int y, int divY = 16);
void drawCursorRight(int x, int y, uint16_t color);
void drawCursorLeft(int x, int y, uint16_t color);
