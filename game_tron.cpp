#include "game_tron.h"
#include "globals.h"
#include "input.h"
#include "menu.h"
#include <Arduino.h>

struct TronPlayer {
    int x, y;
    int dir; 
    bool dead;
    uint16_t color;
    uint8_t trailX[256];
    uint8_t trailY[256];
    uint8_t headIdx;
    int length;
};

TronPlayer t1, t2;

void tronInit() {
    // Start slightly off-center vertically, moving horizontally AWAY from each other
    t1.x = 64; t1.y = 16; t1.dir = 3; t1.dead = false; // Left
    t1.color = dma_display->color565(0, 255, 255); 
    t1.headIdx = 0; t1.length = 0;
    
    t2.x = 64; t2.y = 48; t2.dir = 1; t2.dead = false; // Right
    t2.color = dma_display->color565(255, 128, 0); 
    t2.headIdx = 0; t2.length = 0;
    
    canvas.fillScreen(0);
    // Boundary wall
    canvas.drawRect(0, 0, 128, 64, dma_display->color565(50, 50, 100));
}

void tronLoop() {
    if (justPressedEsc()) {
        currentState = STATE_GAMES_MENU;
        gamesMenuInit();
        return;
    }

    if (t1.dead || t2.dead) {
        if (justPressedSpace() || justPressedEnter()) {
            tronInit();
            return;
        }
        canvas.fillRect(34, 24, 60, 16, 0);
        canvas.drawRect(34, 24, 60, 16, dma_display->color565(255,255,255));
        canvas.setCursor(38, 28);
        if (t1.dead && t2.dead) { canvas.setTextColor(dma_display->color565(255,255,255), 0); canvas.print(" DRAW! "); }
        else if (t2.dead) { canvas.setTextColor(t1.color, 0); canvas.print("P1 WINS"); }
        else { canvas.setTextColor(t2.color, 0); canvas.print("CPU WINS"); }
        return;
    }

    if (inputState.up && t1.dir != 2) t1.dir = 0;
    else if (inputState.right && t1.dir != 3) t1.dir = 1;
    else if (inputState.down && t1.dir != 0) t1.dir = 2;
    else if (inputState.left && t1.dir != 1) t1.dir = 3;

    int dx[4] = {0, 1, 0, -1};
    int dy[4] = {-1, 0, 1, 0};
    
    // Process Trail fading (Mode 1: fading trail)
    int maxM = 50; 
    if (tronTrailMode == 1) {
        t1.trailX[t1.headIdx] = t1.x; t1.trailY[t1.headIdx] = t1.y;
        t1.headIdx++; t1.length++;
        if (t1.length > maxM) {
            uint8_t tail = t1.headIdx - maxM; 
            canvas.drawPixel(t1.trailX[tail], t1.trailY[tail], 0);
        }

        t2.trailX[t2.headIdx] = t2.x; t2.trailY[t2.headIdx] = t2.y;
        t2.headIdx++; t2.length++;
        if (t2.length > maxM) {
            uint8_t tail = t2.headIdx - maxM; 
            canvas.drawPixel(t2.trailX[tail], t2.trailY[tail], 0);
        }
    }

    // CPU logic
    int nxtX2 = t2.x + dx[t2.dir], nxtY2 = t2.y + dy[t2.dir];
    uint16_t* buf = canvas.getBuffer();
    
    auto isSafe = [&](int checkX, int checkY) {
        if (checkX < 0 || checkX >= 128 || checkY < 0 || checkY >= 64) return false;
        return buf[checkY * 128 + checkX] == 0;
    };

    if (!isSafe(nxtX2, nxtY2)) {
        int dirL = (t2.dir + 3) % 4;
        int dirR = (t2.dir + 1) % 4;
        int freeL = 0, freeR = 0;
        
        // Scan ahead to see which path is better
        for(int i=1; i<=6; i++) {
            if (isSafe(t2.x + dx[dirL]*i, t2.y + dy[dirL]*i)) freeL++; else break;
        }
        for(int i=1; i<=6; i++) {
            if (isSafe(t2.x + dx[dirR]*i, t2.y + dy[dirR]*i)) freeR++; else break;
        }
        
        if (freeL > freeR) t2.dir = dirL;
        else if (freeR > freeL) t2.dir = dirR;
        else if (freeL > 0) t2.dir = (random(2) == 0) ? dirL : dirR;
    }

    t1.x += dx[t1.dir]; t1.y += dy[t1.dir];
    t2.x += dx[t2.dir]; t2.y += dy[t2.dir];

    bool d1 = !isSafe(t1.x, t1.y);
    bool d2 = !isSafe(t2.x, t2.y);
    
    if (t1.x == t2.x && t1.y == t2.y) { d1 = true; d2 = true; }

    if (d1) t1.dead = true;
    if (d2) t2.dead = true;

    if (!t1.dead) canvas.drawPixel(t1.x, t1.y, t1.color);
    if (!t2.dead) canvas.drawPixel(t2.x, t2.y, t2.color);
}
