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
    unsigned long shieldUntil;
};
Warlord wl[4];
int wlLastTouch = -1;

struct WPowerup {
    bool active;
    int type; // 0=instakill, 1=shield
    float x, y;
    unsigned long spawnMillis;
};
WPowerup wpowerup;

struct WBall { float x, y, dx, dy; bool instakill; };
WBall wball;
unsigned long wStartMillis;

void wlDrawForts() {
    uint16_t bg = dma_display->color565(30, 30, 30);
    canvas.fillRect(32, 0, 64, 64, bg);
    
    uint16_t cWhite = dma_display->color565(255, 255, 255);
    uint16_t cGrey = dma_display->color565(100, 100, 100);
    uint16_t cCyan = dma_display->color565(0, 255, 255);
    
    auto wallC = [&](int i) { return (wl[i].shieldUntil > millis()) ? cCyan : (wl[i].dead ? cGrey : cWhite); };

    canvas.drawFastHLine(32, 63, 64, wallC(0));
    canvas.drawFastHLine(32, 0, 64, wallC(1));
    canvas.drawFastVLine(32, 0, 64, wallC(2));
    canvas.drawFastVLine(95, 0, 64, wallC(3));
}

void warlordsInit() {
    wl[0].id = 0; wl[0].paddlePos = 32; wl[0].dead = false; wl[0].color = dma_display->color565(0, 255, 0);
    wl[1].id = 1; wl[1].paddlePos = 32; wl[1].dead = false; wl[1].color = dma_display->color565(255, 0, 0);
    wl[2].id = 2; wl[2].paddlePos = 32; wl[2].dead = false; wl[2].color = dma_display->color565(0, 0, 255);
    wl[3].id = 3; wl[3].paddlePos = 32; wl[3].dead = false; wl[3].color = dma_display->color565(255, 255, 0);

    wball.x = 64; wball.y = 32; 
    wball.dx = (random(2)==0?-1.5f:1.5f); 
    wball.dy = (random(2)==0?-1.5f:1.5f);
    wball.instakill = false;
    wlLastTouch = -1;
    wpowerup.active = false;
    wpowerup.spawnMillis = millis() - 15000; // Spawns immediately on frame 1
    wStartMillis = millis();

    for (int i=1; i<4; i++) {
        if (warlordsPlayers > 1 && i >= warlordsPlayers) {
            wl[i].dead = true;
        }
    }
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

        if (!demoMode && warlordsPlayers > i) {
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

    auto processHit = [&](int idx, bool isPaddleHit) {
        if (wl[idx].shieldUntil > millis()) return; // Shield protects everything
        if (!wl[idx].dead) {
            if (isPaddleHit) {
                wlLastTouch = idx;
                if (wball.instakill) { wl[idx].dead = true; wball.instakill = false; }
            } else {
                wl[idx].dead = true;
                wball.instakill = false; 
            }
        }
    };

    bool bounced = false;
    // Collisions
    if (wball.y >= 62) {
        bool paddleHit = (!wl[0].dead && wball.x >= 32+wl[0].paddlePos - 8 && wball.x <= 32+wl[0].paddlePos + 8);
        processHit(0, paddleHit);
        wball.dy = -abs(wball.dy); if (paddleHit && wl[0].shieldUntil < millis()) wball.dy -= 0.1f;
        wball.y = 61; bounced = true;
    }
    if (wball.y <= 2) {
        bool paddleHit = (!wl[1].dead && wball.x >= 32+wl[1].paddlePos - 8 && wball.x <= 32+wl[1].paddlePos + 8);
        processHit(1, paddleHit);
        wball.dy = abs(wball.dy); if (paddleHit && wl[1].shieldUntil < millis()) wball.dy += 0.1f;
        wball.y = 3; bounced = true;
    }
    if (wball.x <= 34) {
        bool paddleHit = (!wl[2].dead && wball.y >= wl[2].paddlePos - 8 && wball.y <= wl[2].paddlePos + 8);
        processHit(2, paddleHit);
        wball.dx = abs(wball.dx); if (paddleHit && wl[2].shieldUntil < millis()) wball.dx += 0.1f;
        wball.x = 35; bounced = true;
    }
    if (wball.x >= 94) {
        bool paddleHit = (!wl[3].dead && wball.y >= wl[3].paddlePos - 8 && wball.y <= wl[3].paddlePos + 8);
        processHit(3, paddleHit);
        wball.dx = -abs(wball.dx); if (paddleHit && wl[3].shieldUntil < millis()) wball.dx -= 0.1f;
        wball.x = 93; bounced = true;
    }

    if (bounced) {
        wball.dx += (random(10, 40) / 100.0f) * (random(2)==0 ? -1 : 1);
        wball.dy += (random(10, 40) / 100.0f) * (random(2)==0 ? -1 : 1);
        
        if (abs(wball.dx) < 0.5f) wball.dx = (wball.dx < 0) ? -0.5f : 0.5f;
        if (abs(wball.dy) < 0.5f) wball.dy = (wball.dy < 0) ? -0.5f : 0.5f;
    }
    
    if (wball.dx > 3.0f) wball.dx = 3.0f;
    if (wball.dx < -3.0f) wball.dx = -3.0f;
    if (wball.dy > 3.0f) wball.dy = 3.0f;
    if (wball.dy < -3.0f) wball.dy = -3.0f;

    if (warlordsPowerups) {
        if (millis() - wpowerup.spawnMillis > 15000) {
             wpowerup.active = true;
             
             if (millis() - wStartMillis < 20000) {
                 wpowerup.type = 1; // Force Shield for the first 20 seconds
             } else {
                 wpowerup.type = (random(10) < 7) ? 1 : 0; // 70% shield, 30% instakill
             }
             
             wpowerup.x = 64; wpowerup.y = 32;
             wpowerup.spawnMillis = millis();
        }
        if (wpowerup.active) {
            if (abs(wball.x - wpowerup.x) <= 4 && abs(wball.y - wpowerup.y) <= 4) {
                wpowerup.active = false;
                wpowerup.spawnMillis = millis();
                
                if (wpowerup.type == 0) { // Insta-kill
                    wball.instakill = true;
                } else if (wpowerup.type == 1) { // Shield
                    if (wlLastTouch != -1) {
                        wl[wlLastTouch].shieldUntil = millis() + 10000;
                    }
                }
            }
        }
    }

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
    }

    if (warlordsPowerups && wpowerup.active) {
        if (wpowerup.type == 0) canvas.fillCircle(wpowerup.x, wpowerup.y, 3, dma_display->color565(255, 0, 0)); 
        else canvas.fillCircle(wpowerup.x, wpowerup.y, 3, dma_display->color565(50, 150, 255)); // Light Blue
    }

    uint16_t ballColor = wball.instakill ? dma_display->color565(255, 0, 0) : dma_display->color565(255,255,255);
    canvas.fillCircle(wball.x, wball.y, 2, ballColor);
}
