#include "game_warlords.h"
#include "globals.h"
#include "input.h"
#include "menu.h"
#include <Arduino.h>

struct Warlord {
    int id; 
    float paddlePos; 
    bool dead;
    uint16_t color;
};
Warlord wl[4];

struct WBall { float x, y, dx, dy; };
WBall wball;
unsigned long wStartMillis;

void wlDrawForts() {
    uint16_t bg = dma_display->color565(30, 30, 30);
    canvas.fillRect(32, 0, 64, 64, bg);
    canvas.drawRect(32, 0, 64, 64, dma_display->color565(255, 255, 255));
}

void warlordsInit() {
    wl[0].id = 0; wl[0].paddlePos = 32; wl[0].dead = false; wl[0].color = dma_display->color565(0, 255, 0);
    wl[1].id = 1; wl[1].paddlePos = 32; wl[1].dead = false; wl[1].color = dma_display->color565(255, 0, 0);
    wl[2].id = 2; wl[2].paddlePos = 32; wl[2].dead = false; wl[2].color = dma_display->color565(0, 0, 255);
    wl[3].id = 3; wl[3].paddlePos = 32; wl[3].dead = false; wl[3].color = dma_display->color565(255, 255, 0);

    wball.x = 64; wball.y = 32; 
    wball.dx = (random(2)==0?-1.5f:1.5f); 
    wball.dy = (random(2)==0?-1.5f:1.5f);
    wStartMillis = millis();
}

void warlordsLoop() {
    if (justPressedEsc(0)) { currentState = STATE_GAMES_MENU; gamesMenuInit(); return; }

    int aliveCount = 0;
    int lastAlive = -1;
    for(int i=0; i<4; i++) { if (!wl[i].dead) { aliveCount++; lastAlive = i; } }
    
    if (aliveCount <= 1) {
        if (justPressedSpace(0) || justPressedEnter(0) || justPressedSpace(1) || justPressedEnter(1)) { warlordsInit(); return; }
        canvas.fillRect(34, 24, 60, 16, 0);
        canvas.setCursor(38, 28);
        if (aliveCount == 0) { canvas.setTextColor(dma_display->color565(255,255,255), 0); canvas.print(" DRAW! "); }
        else { canvas.setTextColor(wl[lastAlive].color, 0); canvas.print("WINNER!"); }
        return;
    }

    float elapsed = (millis() - wStartMillis) / 1000.0f;
    float speedMulti = 0.3f + elapsed * 0.05f; 
    float maxSpeed = 1.0f + warlordsDifficulty * 0.3f;
    if (speedMulti > maxSpeed) speedMulti = maxSpeed;

    // Player & CPU Movement
    for(int i=0; i<4; i++) {
        if (wl[i].dead) continue;

        if (warlordsPlayers > i) {
            // human controlled
            if (i < 2) {
                if (inputStates[i].left && wl[i].paddlePos > 4) wl[i].paddlePos-=2;
                if (inputStates[i].right && wl[i].paddlePos < 60) wl[i].paddlePos+=2;
            } else {
                if (inputStates[i].up && wl[i].paddlePos > 4) wl[i].paddlePos-=2;
                if (inputStates[i].down && wl[i].paddlePos < 60) wl[i].paddlePos+=2;
            }
        } else {
            // CPU controlled
            float target = (i < 2) ? (wball.x - 32) : wball.y;
            float amt = (1.0f + warlordsDifficulty*0.5f) * speedMulti * 1.5f;
            if (wl[i].paddlePos < target - 2) wl[i].paddlePos += amt;
            if (wl[i].paddlePos > target + 2) wl[i].paddlePos -= amt;
        }
    }

    wball.x += wball.dx * speedMulti; 
    wball.y += wball.dy * speedMulti;

    // Collisions
    if (wball.y >= 62) {
        if (!wl[0].dead && wball.x >= 32+wl[0].paddlePos - 8 && wball.x <= 32+wl[0].paddlePos + 8) wball.dy = -abs(wball.dy) - 0.1f; 
        else { wl[0].dead = true; wball.dy *= -1; }
    }
    if (wball.y <= 2) {
        if (!wl[1].dead && wball.x >= 32+wl[1].paddlePos - 8 && wball.x <= 32+wl[1].paddlePos + 8) wball.dy = abs(wball.dy) + 0.1f;
        else { wl[1].dead = true; wball.dy *= -1; }
    }
    if (wball.x <= 34) {
        if (!wl[2].dead && wball.y >= wl[2].paddlePos - 8 && wball.y <= wl[2].paddlePos + 8) wball.dx = abs(wball.dx) + 0.1f;
        else { wl[2].dead = true; wball.dx *= -1; }
    }
    if (wball.x >= 94) {
        if (!wl[3].dead && wball.y >= wl[3].paddlePos - 8 && wball.y <= wl[3].paddlePos + 8) wball.dx = -abs(wball.dx) - 0.1f;
        else { wl[3].dead = true; wball.dx *= -1; }
    }
    
    if (wball.dx > 3.0f) wball.dx = 3.0f;
    if (wball.dx < -3.0f) wball.dx = -3.0f;
    if (wball.dy > 3.0f) wball.dy = 3.0f;
    if (wball.dy < -3.0f) wball.dy = -3.0f;

    canvas.fillScreen(0);
    wlDrawForts();
    
    auto drawPad = [](int id, float pos, uint16_t c) {
        if (id == 0) canvas.fillRect(32 + pos - 6, 62, 12, 2, c);
        if (id == 1) canvas.fillRect(32 + pos - 6, 0, 12, 2, c);
        if (id == 2) canvas.fillRect(32, pos - 6, 2, 12, c);
        if (id == 3) canvas.fillRect(94, pos - 6, 2, 12, c);
    };

    for(int i=0; i<4; i++) {
        if (!wl[i].dead) drawPad(i, wl[i].paddlePos, wl[i].color);
        else canvas.drawLine(32, (i==0)?63:0, 96, (i==0)?63:0, dma_display->color565(100,100,100));
    }

    if (wl[2].dead) canvas.drawLine(32, 0, 32, 64, dma_display->color565(100,100,100));
    if (wl[3].dead) canvas.drawLine(95, 0, 95, 64, dma_display->color565(100,100,100));

    canvas.fillCircle(wball.x, wball.y, 2, dma_display->color565(255,255,255));
}
