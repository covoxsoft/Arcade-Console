#include "game_snake.h"
#include "globals.h"
#include "input.h"
#include "menu.h"

int snakeX[1000];
int snakeY[1000]; 
int lengte = 5;               
int dirXS = 1, dirYS = 0;      
int voedselX, voedselY;       
uint16_t kleurSlang, kleurVoedsel, kleurRand, kleurTekst;

void spawnVoedsel() {
  voedselX = random(1, 62);
  voedselY = random(1, 30);
}

void snakeInit() {
    lengte = 5;
    dirXS = 1; dirYS = 0;
    for (int i = 0; i < lengte; i++) {
        snakeX[i] = 32 - i; 
        snakeY[i] = 16;     
    }
    spawnVoedsel();
    kleurSlang   = dma_display->color565(0, 255, 0); 
    kleurVoedsel = dma_display->color565(255, 0, 0); 
    kleurRand    = dma_display->color565(0, 100, 255); 
    kleurTekst   = dma_display->color565(255, 255, 255);
}

void tekenBlokje(int gridX, int gridY, uint16_t kleur) {
  int px = gridX * 2;
  int py = gridY * 2;
  canvas.drawPixel(px, py, kleur);
  canvas.drawPixel(px + 1, py, kleur);
  canvas.drawPixel(px, py + 1, kleur);
  canvas.drawPixel(px + 1, py + 1, kleur);
}

void snakeLoop() {
    if (justPressedEsc()) {
        currentState = STATE_GAMES_MENU;
        gamesMenuInit();
        return;
    }

    if (inputState.up && dirYS != 1) { dirXS = 0; dirYS = -1; }
    else if (inputState.down && dirYS != -1) { dirXS = 0; dirYS = 1; }
    else if (inputState.left && dirXS != 1) { dirXS = -1; dirYS = 0; }
    else if (inputState.right && dirXS != -1) { dirXS = 1; dirYS = 0; }
    
    // Beweeg het lichaam
    for (int i = lengte - 1; i > 0; i--) {
        snakeX[i] = snakeX[i - 1];
        snakeY[i] = snakeY[i - 1];
    }
    
    snakeX[0] += dirXS;
    snakeY[0] += dirYS;
    
    if (snakeX[0] == voedselX && snakeY[0] == voedselY) {
        if (lengte < 999) lengte++; 
        spawnVoedsel();
    }
    
    // Botsing met randen
    if (snakeX[0] < 1 || snakeX[0] > 62 || snakeY[0] < 1 || snakeY[0] > 30) {
        snakeInit(); 
    } else {
        // Botsing met zichzelf
        for (int i = 1; i < lengte; i++) {
            if (snakeX[0] == snakeX[i] && snakeY[0] == snakeY[i]) {
                snakeInit();
            }
        }
    }

    canvas.fillScreen(0);

    // Teken randen
    for (int i = 0; i < 64; i++) { 
        tekenBlokje(i, 0, kleurRand);   
        tekenBlokje(i, 31, kleurRand);  
    }
    for (int i = 0; i < 32; i++) { 
        tekenBlokje(0, i, kleurRand);   
        tekenBlokje(63, i, kleurRand);  
    }

    // Teken voedsel en slang
    tekenBlokje(voedselX, voedselY, kleurVoedsel);
    for (int i = 0; i < lengte; i++) {
        tekenBlokje(snakeX[i], snakeY[i], kleurSlang);
    }
}
