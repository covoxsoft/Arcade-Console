#include "game_tron.h"
#include "globals.h"
#include "input.h"
#include "menu.h"
#include <Arduino.h>

struct TronPlayer {
    int x, y;
    int dir; 
    bool dead;
    bool active;
    bool isCpu;
    uint16_t color;
    uint8_t trailX[256];
    uint8_t trailY[256];
    uint8_t headIdx;
    int length;
};

TronPlayer t[4];

void tronInit() {
    for (int i=0; i<4; i++) {
        t[i].dead = false;
        t[i].active = false;
        t[i].isCpu = false;
        t[i].headIdx = 0;
        t[i].length = 0;
    }

    // P1
    t[0].x = 64; t[0].y = 16; t[0].dir = 3; t[0].active = true;
    t[0].isCpu = demoMode;
    t[0].color = dma_display->color565(0, 255, 255); 
    
    // P2 processing based on players
    t[1].x = 64; t[1].y = 48; t[1].dir = 1; t[1].active = (tronPlayers >= 2 || tronPlayers == 1);
    t[1].color = dma_display->color565(255, 128, 0); 
    t[1].isCpu = demoMode || (tronPlayers < 2);

    // P3
    t[2].x = 16; t[2].y = 32; t[2].dir = 0; t[2].active = demoMode || (tronPlayers >= 3);
    t[2].color = dma_display->color565(0, 255, 0);
    t[2].isCpu = demoMode || (tronPlayers < 3);

    // P4
    t[3].x = 112; t[3].y = 32; t[3].dir = 2; t[3].active = demoMode || (tronPlayers >= 4);
    t[3].color = dma_display->color565(255, 0, 255);
    t[3].isCpu = demoMode || (tronPlayers < 4);

    canvas.fillScreen(0);
    // Boundary wall
    canvas.drawRect(0, 0, 128, 64, dma_display->color565(50, 50, 100));
}

void tronLoop() {
    if (justPressedEsc(0)) {
        currentState = STATE_GAMES_MENU;
        gamesMenuInit();
        return;
    }

    int activeCount = 0;
    int aliveCount = 0;
    int lastAlive = -1;
    for(int i=0; i<4; i++) {
        if(t[i].active) {
            activeCount++;
            if(!t[i].dead) { aliveCount++; lastAlive = i; }
        }
    }

    if (aliveCount <= 1 && activeCount > 1) { // round over
        if (justPressedSpace(0) || justPressedEnter(0) || justPressedSpace(1) || justPressedEnter(1)) {
            tronInit();
            return;
        }
        canvas.fillRect(34, 24, 60, 16, 0);
        canvas.drawRect(34, 24, 60, 16, dma_display->color565(255,255,255));
        canvas.setCursor(38, 28);
        if (aliveCount == 0) { canvas.setTextColor(dma_display->color565(255,255,255), 0); canvas.print(" DRAW! "); }
        else { 
            canvas.setTextColor(t[lastAlive].color, 0); 
            if(lastAlive == 0) canvas.print("P1 WINS");
            else if(lastAlive == 1) canvas.print(t[1].isCpu ? "CPU WINS" : "P2 WINS");
            else if(lastAlive == 2) canvas.print("P3 WINS");
            else canvas.print("P4 WINS");
        }
        return;
    }

    // Input processing
    for (int i=0; i<4; i++) {
        if (t[i].active && !t[i].isCpu && !t[i].dead) {
            if (inputStates[i].up && t[i].dir != 2) t[i].dir = 0;
            else if (inputStates[i].right && t[i].dir != 3) t[i].dir = 1;
            else if (inputStates[i].down && t[i].dir != 0) t[i].dir = 2;
            else if (inputStates[i].left && t[i].dir != 1) t[i].dir = 3;
        }
    }

    int dx[4] = {0, 1, 0, -1};
    int dy[4] = {-1, 0, 1, 0};
    
    // Process Trail fading (Mode 1: fading trail)
    int maxM = 50; 
    uint16_t* buf = canvas.getBuffer();
    auto isSafe = [&](int checkX, int checkY) {
        if (checkX < 0 || checkX >= 128 || checkY < 0 || checkY >= 64) return false;
        return buf[checkY * 128 + checkX] == 0;
    };

    if (tronTrailMode == 1) {
        for(int i=0; i<4; i++) {
            if(t[i].active) {
                t[i].trailX[t[i].headIdx] = t[i].x; t[i].trailY[t[i].headIdx] = t[i].y;
                t[i].headIdx++; t[i].length++;
                if (t[i].length > maxM) {
                    uint8_t tail = t[i].headIdx - maxM; 
                    canvas.drawPixel(t[i].trailX[tail], t[i].trailY[tail], 0);
                }
            }
        }
    }

    for (int i=0; i<4; i++) {
        if (t[i].active && !t[i].dead) {
            // CPU logic
            if (t[i].isCpu) {
                int nxtX2 = t[i].x + dx[t[i].dir], nxtY2 = t[i].y + dy[t[i].dir];
                if (!isSafe(nxtX2, nxtY2)) {
                    int dirL = (t[i].dir + 3) % 4;
                    int dirR = (t[i].dir + 1) % 4;
                    int freeL = 0, freeR = 0;
                    
                    for(int j=1; j<=6; j++) if (isSafe(t[i].x + dx[dirL]*j, t[i].y + dy[dirL]*j)) freeL++; else break;
                    for(int j=1; j<=6; j++) if (isSafe(t[i].x + dx[dirR]*j, t[i].y + dy[dirR]*j)) freeR++; else break;
                    
                    if (freeL > freeR) t[i].dir = dirL;
                    else if (freeR > freeL) t[i].dir = dirR;
                    else if (freeL > 0) t[i].dir = (random(2) == 0) ? dirL : dirR;
                }
            }
        }
    }

    int nextX[4], nextY[4];
    for (int i=0; i<4; i++) {
        if (t[i].active && !t[i].dead) {
            t[i].x += dx[t[i].dir];
            t[i].y += dy[t[i].dir];
            nextX[i] = t[i].x;
            nextY[i] = t[i].y;
        }
    }

    // Checking Deaths
    for (int i=0; i<4; i++) {
        if (t[i].active && !t[i].dead) {
            if (!isSafe(nextX[i], nextY[i])) {
                t[i].dead = true;
            } else {
                // Head on collisions between players moving in this same frame
                for(int j=i+1; j<4; j++) {
                    if (t[j].active && !t[j].dead && nextX[i] == nextX[j] && nextY[i] == nextY[j]) {
                        t[i].dead = true;
                        t[j].dead = true;
                    }
                }
            }
        }
    }

    for (int i=0; i<4; i++) {
        if (t[i].active && !t[i].dead) {
            canvas.drawPixel(t[i].x, t[i].y, t[i].color);
        }
    }
}
