#include "game_snake.h"
#include "globals.h"
#include "input.h"
#include "menu.h"

struct SnakePlayer {
    int x[1000];
    int y[1000];
    int lengte;
    int dirXS, dirYS;
    bool dead;
    bool active;
    uint16_t color;
};

SnakePlayer s[4];
int voedselX, voedselY;
uint16_t kleurVoedsel, kleurRand;

void spawnVoedsel() {
  voedselX = random(1, 62);
  voedselY = random(1, 30);
}

void snakeInit() {
    for(int i=0; i<4; i++) {
        s[i].active = (snakePlayers > i);
        s[i].dead = false;
        s[i].lengte = 5;
    }
    
    // P1
    if (s[0].active) { s[0].dirXS = 1; s[0].dirYS = 0; for(int i=0; i<5; i++){ s[0].x[i]=16-i; s[0].y[i]=8; } s[0].color = dma_display->color565(0,255,0); }
    // P2
    if (s[1].active) { s[1].dirXS = -1; s[1].dirYS = 0; for(int i=0; i<5; i++){ s[1].x[i]=48+i; s[1].y[i]=24; } s[1].color = dma_display->color565(255,128,0); }
    // P3
    if (s[2].active) { s[2].dirXS = 0; s[2].dirYS = 1; for(int i=0; i<5; i++){ s[2].x[i]=16; s[2].y[i]=24-i; } s[2].color = dma_display->color565(0,100,255); }
    // P4
    if (s[3].active) { s[3].dirXS = 0; s[3].dirYS = -1; for(int i=0; i<5; i++){ s[3].x[i]=48; s[3].y[i]=8+i; } s[3].color = dma_display->color565(255,0,255); }
    
    spawnVoedsel();
    kleurVoedsel = dma_display->color565(255, 0, 0); 
    kleurRand    = dma_display->color565(0, 50, 100); 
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
    if (justPressedEsc(0)) {
        currentState = STATE_GAMES_MENU;
        gamesMenuInit();
        return;
    }

    int activeCount = 0;
    int aliveCount = 0;
    int lastAlive = -1;
    for(int i=0; i<4; i++) {
        if(s[i].active) {
            activeCount++;
            if(!s[i].dead) { aliveCount++; lastAlive = i; }
        }
    }

    if (aliveCount == 0 || (activeCount > 1 && aliveCount <= 1)) {
        if (justPressedSpace(0) || justPressedEnter(0) || justPressedSpace(1) || justPressedEnter(1)) {
            snakeInit();
        }
        canvas.fillScreen(0);
        canvas.drawRect(34, 24, 60, 16, dma_display->color565(255,255,255));
        if (aliveCount == 0) { 
            canvas.setCursor(37, 28);
            canvas.setTextColor(dma_display->color565(255,255,255), 0); 
            canvas.print("GAME OVER"); 
        } else { 
            canvas.setCursor(38, 28);
            canvas.setTextColor(s[lastAlive].color, 0); 
            canvas.print("P"); canvas.print(lastAlive+1); canvas.print(" WINS"); 
        }
        return;
    }

    for(int i=0; i<4; i++) {
        if (s[i].active && !s[i].dead) {
            bool isCpu = demoMode || (i >= snakePlayers);
            if (isCpu) {
                int dx = voedselX - s[i].x[0];
                int dy = voedselY - s[i].y[0];
                int tgtX = 0, tgtY = 0;
                
                if (abs(dx) > abs(dy)) { tgtX = (dx > 0) ? 1 : -1; } 
                else { tgtY = (dy > 0) ? 1 : -1; }
                
                if (tgtX == -s[i].dirXS && tgtY == -s[i].dirYS) {
                    if (tgtX != 0) { tgtX = 0; tgtY = 1; }
                    else { tgtX = 1; tgtY = 0; }
                }
                
                int nx = s[i].x[0] + tgtX;
                int ny = s[i].y[0] + tgtY;
                if (nx < 1 || nx > 62 || ny < 1 || ny > 30) {
                    if (tgtX != 0) { tgtX = 0; tgtY = 1; }
                    else { tgtX = 1; tgtY = 0; }
                    if (tgtX == -s[i].dirXS && tgtY == -s[i].dirYS) { tgtX = -tgtX; tgtY = -tgtY; }
                }
                s[i].dirXS = tgtX;
                s[i].dirYS = tgtY;
            } else {
                if (inputStates[i].up && s[i].dirYS != 1) { s[i].dirXS = 0; s[i].dirYS = -1; }
                else if (inputStates[i].down && s[i].dirYS != -1) { s[i].dirXS = 0; s[i].dirYS = 1; }
                else if (inputStates[i].left && s[i].dirXS != 1) { s[i].dirXS = -1; s[i].dirYS = 0; }
                else if (inputStates[i].right && s[i].dirXS != -1) { s[i].dirXS = 1; s[i].dirYS = 0; }
            }
        }
    }
    
    for(int i=0; i<4; i++) {
        if (s[i].active && !s[i].dead) {
            for (int k = s[i].lengte - 1; k > 0; k--) {
                s[i].x[k] = s[i].x[k - 1];
                s[i].y[k] = s[i].y[k - 1];
            }
            s[i].x[0] += s[i].dirXS;
            s[i].y[0] += s[i].dirYS;
            
            if (s[i].x[0] == voedselX && s[i].y[0] == voedselY) {
                if (s[i].lengte < 999) s[i].lengte++; 
                spawnVoedsel();
            }
        }
    }
    
    for(int i=0; i<4; i++) {
        if (s[i].active && !s[i].dead) {
            // wall hit
            if (s[i].x[0] < 1 || s[i].x[0] > 62 || s[i].y[0] < 1 || s[i].y[0] > 30) {
                s[i].dead = true;
            } else {
                // self and other snake hit
                bool hit = false;
                for(int j=0; j<4; j++) {
                    if (s[j].active && !s[j].dead) {
                        int startK = (i == j) ? 1 : 0;
                        for (int k = startK; k < s[j].lengte; k++) {
                            if (s[i].x[0] == s[j].x[k] && s[i].y[0] == s[j].y[k]) {
                                hit = true;
                                break;
                            }
                        }
                    }
                    if(hit) break;
                }
                if(hit) s[i].dead = true;
            }
        }
    }

    canvas.fillScreen(0);

    for (int i = 0; i < 64; i++) { tekenBlokje(i, 0, kleurRand); tekenBlokje(i, 31, kleurRand); }
    for (int i = 0; i < 32; i++) { tekenBlokje(0, i, kleurRand); tekenBlokje(63, i, kleurRand); }

    tekenBlokje(voedselX, voedselY, kleurVoedsel);
    for(int i=0; i<4; i++) {
        if (s[i].active && !s[i].dead) {
            for (int k = 0; k < s[i].lengte; k++) tekenBlokje(s[i].x[k], s[i].y[k], s[i].color);
        }
    }
}
