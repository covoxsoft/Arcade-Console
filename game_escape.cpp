#include "game_escape.h"
#include "globals.h"
#include "input.h"
#include "menu.h"
#include <Arduino.h>

struct Warden {
    float x;
    int shotCooldown;
    int gasCooldown;
    int netCooldown;
};

struct Prisoner {
    bool active;
    float x;
    float y;
    float health;
    int netStun;
    int blockCooldown;
    int blockActive;
};

struct Projectile {
    bool active;
    int type; // 0=shot, 1=gas, 2=net
    float x;
    float y;
};

static Warden warden;
static Prisoner prisoners[3];
static Projectile projs[20];
static bool escapeGameOver = false;
static const char* gameOverMessage = "";

void escapeInit() {
    warden.x = 64;
    warden.shotCooldown = 25; // 1 sec startup delay
    warden.gasCooldown = 25;
    warden.netCooldown = 25;
    
    for (int i = 0; i < 3; i++) {
        prisoners[i].active = true;
        prisoners[i].x = 32 + (i * 32);
        prisoners[i].y = 50; // Above danger zone
        prisoners[i].health = 100;
        prisoners[i].netStun = 0;
        prisoners[i].blockCooldown = 25; // 1 sec startup delay
        prisoners[i].blockActive = 0;
    }
    
    for (int i = 0; i < 20; i++) projs[i].active = false;
    escapeGameOver = false;
}

void escapeLoop() {
    if (escapeGameOver) {
        for(int i=0; i<4; i++) {
            if (justPressedSpace(i) || justPressedEnter(i) || justPressedEsc(i)) {
                if (justPressedEsc(i)) {
                    currentState = STATE_GAMES_MENU;
                    gamesMenuInit();
                } else {
                    escapeInit();
                }
                return;
            }
        }

        canvas.fillScreen(0);
        drawMenuTitle(gameOverMessage, 15, 25, 0);
        
        static int blink = 0; blink++;
        if (blink % 20 < 10) {
            canvas.setTextSize(1);
            canvas.setTextColor(dma_display->color565(255, 255, 0));
            canvas.setCursor(40, 48); canvas.print("PRESS A");
        }
        return;
    }

    for(int i=0; i<4; i++) {
        if (justPressedEsc(i)) {
            currentState = STATE_GAMES_MENU;
            gamesMenuInit();
            return;
        }
    }

    // Warden Logic (Player 1)
    bool wShot = false, wGas = false, wNet = false;
    if (demoMode) {
        float targetX = warden.x;
        float highestY = 100;
        for (int i=0; i<3; i++) {
            if (prisoners[i].active && prisoners[i].health > 0 && prisoners[i].y < highestY) {
                highestY = prisoners[i].y;
                targetX = prisoners[i].x;
            }
        }
        if (targetX < warden.x - 2) warden.x -= 3.0;
        else if (targetX > warden.x + 2) warden.x += 3.0;
        
        if (warden.shotCooldown == 0 && abs(targetX - warden.x) < 5 && random(0, 10)==0) wShot = true;
        if (warden.gasCooldown == 0 && random(0, 30)==0) wGas = true;
        if (warden.netCooldown == 0 && random(0, 40)==0) wNet = true;
    } else {
        if (inputStates[0].left) warden.x -= 3.0;
        if (inputStates[0].right) warden.x += 3.0;
        wShot = inputStates[0].space;
        wGas = inputStates[0].enter;
        wNet = inputStates[0].ctrl;
    }

    if (warden.x < 4) warden.x = 4;
    if (warden.x > 124) warden.x = 124;

    if (warden.shotCooldown > 0) warden.shotCooldown--;
    if (warden.gasCooldown > 0) warden.gasCooldown--;
    if (warden.netCooldown > 0) warden.netCooldown--;

    if (wShot && warden.shotCooldown == 0) {
        for (int i=0; i<20; i++) {
            if (!projs[i].active) {
                projs[i].active = true;
                projs[i].type = 0;
                projs[i].x = warden.x;
                projs[i].y = 4;
                warden.shotCooldown = 8; // fast shooting
                break;
            }
        }
    }
    if (wGas && warden.gasCooldown == 0) {
        for (int i=0; i<20; i++) {
            if (!projs[i].active) {
                projs[i].active = true;
                projs[i].type = 1;
                projs[i].x = warden.x;
                projs[i].y = 4;
                warden.gasCooldown = 250; // 10 sec
                break;
            }
        }
    }
    if (wNet && warden.netCooldown == 0) {
        for (int i=0; i<20; i++) {
            if (!projs[i].active) {
                projs[i].active = true;
                projs[i].type = 2;
                projs[i].x = warden.x;
                projs[i].y = 4;
                warden.netCooldown = 1500; // 60 sec
                break;
            }
        }
    }

    for (int i=0; i<20; i++) {
        if (projs[i].active) {
            if (projs[i].type == 0) projs[i].y += 5.5; // Shot very fast
            else if (projs[i].type == 1) projs[i].y += 0.8; // Gas slow
            else if (projs[i].type == 2) projs[i].y += 1.5; // Net medium

            if (projs[i].y > 64) projs[i].active = false;
        }
    }

    int deadCount = 0;
    int escapeCount = 0;
    int numPrisoners = 3;

    for (int i = 0; i < 3; i++) {
        if (!prisoners[i].active) continue;

        if (prisoners[i].health <= 0) {
            deadCount++;
            continue;
        }
        if (prisoners[i].y <= 0) {
            escapeCount++;
            prisoners[i].health = 0; // mark as done
            continue;
        }

        if (prisoners[i].blockActive > 0) prisoners[i].blockActive--;
        else if (prisoners[i].blockCooldown > 0) prisoners[i].blockCooldown--;

        if (prisoners[i].netStun > 0) {
            prisoners[i].netStun--;
        } else {
            int pIdx = i + 1; // P2, P3, P4
            bool isCpu = demoMode || (pIdx >= escapePlayers);
            
            float moveSpeed = 0.4; // slow in neutral zone
            if (prisoners[i].y < 20) {
                moveSpeed = 1.3; // Freedom dash: fast!
            } else if (prisoners[i].y >= 54) {
                moveSpeed = 1.6; // Adrenaline boost in danger zone!
            }

            float climbSpeed = (prisoners[i].y < 20) ? 0.6 : 0.15;

            if (isCpu) {
                prisoners[i].y -= climbSpeed; // slowly climb
                float closestProjY = -1;
                float closestProjX = -1;
                for (int p=0; p<20; p++) {
                    if (projs[p].active && projs[p].y < prisoners[i].y && projs[p].y > prisoners[i].y - 25) {
                        closestProjY = projs[p].y;
                        closestProjX = projs[p].x;
                        break;
                    }
                }
                
                // CPU Block Logic
                if (closestProjY != -1 && (prisoners[i].y - closestProjY < 12) && prisoners[i].blockCooldown == 0 && prisoners[i].netStun == 0) {
                    prisoners[i].blockActive = 75; // 3 secs
                    prisoners[i].blockCooldown = 500; // 20 secs
                }
                
                if (closestProjY != -1) {
                    if (closestProjX < prisoners[i].x) prisoners[i].x += moveSpeed;
                    else prisoners[i].x -= moveSpeed;
                } else {
                     if (random(10) < 5) {
                         prisoners[i].x += (random(2)==0) ? -moveSpeed : moveSpeed;
                     }
                }
            } else {
                if (!inputStates[pIdx].down) {
                    prisoners[i].y -= climbSpeed; // auto climb
                }
                
                if (inputStates[pIdx].left) prisoners[i].x -= moveSpeed;
                if (inputStates[pIdx].right) prisoners[i].x += moveSpeed;
                
                // Player Block Logic
                if (inputStates[pIdx].space && prisoners[i].blockCooldown == 0 && prisoners[i].netStun == 0) {
                    prisoners[i].blockActive = 75;
                    prisoners[i].blockCooldown = 500;
                }
            }
        }

        if (prisoners[i].x < 2) prisoners[i].x = 2;
        if (prisoners[i].x > 126) prisoners[i].x = 126;
        if (prisoners[i].y > 60) prisoners[i].y = 60;

        for (int p=0; p<20; p++) {
            if (!projs[p].active) continue;
            float dx = projs[p].x - prisoners[i].x;
            float dy = projs[p].y - prisoners[i].y;
            float dist = sqrt(dx*dx + dy*dy);
            
            float hitRadius = (projs[p].type == 1) ? 16.0 : ((projs[p].type == 2) ? 10.0 : 6.0);
            if (dist < hitRadius) {
                if (prisoners[i].blockActive > 0) {
                    // Blocked! Only destroy physical projectiles
                     if (projs[p].type != 1) projs[p].active = false;
                } else {
                    if (projs[p].type == 0) { // Shot
                        prisoners[i].y += 12;
                        projs[p].active = false;
                    } else if (projs[p].type == 1) { // Gas
                        prisoners[i].y += 5;
                    } else if (projs[p].type == 2) { // Net
                        prisoners[i].netStun = 80;
                        projs[p].active = false;
                    }
                }
            }
        }

        // Danger Zone
        if (prisoners[i].y >= 54) {
            prisoners[i].health -= 1.0; 
        }
    }

    if (escapeCount > 0) {
        gameOverMessage = "PRISONERS ESCAPED!";
        escapeGameOver = true;
        return;
    }
    if (deadCount == numPrisoners) {
        gameOverMessage = "WARDEN WINS!";
        escapeGameOver = true;
        return;
    }

    canvas.fillScreen(0);

    static int flash = 0; flash++;
    
    // Freedom Zone (formerly Cold Turkey zone)
    int bluePulse = 10 + sin(flash * 0.15) * 10;
    canvas.fillRect(0, 0, 128, 20, dma_display->color565(0, 0, bluePulse));
    canvas.drawFastHLine(0, 20, 128, dma_display->color565(0, 50, 150));

    // Danger Zone Background (formerly Nicotine zone)
    if (flash % 4 < 2) {
        canvas.fillRect(0, 54, 128, 10, dma_display->color565(60, 0, 0));
    } else {
        canvas.fillRect(0, 54, 128, 10, dma_display->color565(100, 0, 0));
    }
    canvas.drawFastHLine(0, 54, 128, dma_display->color565(255, 0, 0));

    // Warden
    canvas.fillRect(warden.x - 4, 1, 8, 4, dma_display->color565(255, 255, 255));
    
    // Prisoners
    for (int i=0; i<3; i++) {
        if (!prisoners[i].active || prisoners[i].health <= 0) continue;
        uint16_t c;
        if (i == 0) c = dma_display->color565(0, 255, 0); // P2
        if (i == 1) c = dma_display->color565(0, 100, 255); // P3
        if (i == 2) c = dma_display->color565(255, 0, 255); // P4
        
        if (prisoners[i].netStun > 0) c = dma_display->color565(255, 255, 0);
        
        canvas.fillRect(prisoners[i].x - 2, prisoners[i].y - 2, 4, 4, c);
        
        // Block indicator
        if (prisoners[i].blockActive > 0) {
            canvas.drawCircle(prisoners[i].x, prisoners[i].y, 5, dma_display->color565(0, 255, 255));
        }

        if (prisoners[i].health < 100) {
            canvas.drawFastHLine(prisoners[i].x - 3, prisoners[i].y - 4, 6, dma_display->color565(255,0,0));
            int hpW = (prisoners[i].health / 100.0) * 6;
            if (hpW > 0) canvas.drawFastHLine(prisoners[i].x - 3, prisoners[i].y - 4, hpW, dma_display->color565(0,255,0));
        }
    }

    // Projs
    for (int i=0; i<20; i++) {
        if (projs[i].active) {
            if (projs[i].type == 0) { 
                canvas.drawFastVLine(projs[i].x, projs[i].y, 4, dma_display->color565(255, 150, 50));
            } else if (projs[i].type == 1) { 
                canvas.fillCircle(projs[i].x, projs[i].y, 6, dma_display->color565(150, 150, 255));
            } else if (projs[i].type == 2) { 
                canvas.fillRect(projs[i].x - 3, projs[i].y - 3, 6, 6, dma_display->color565(200, 200, 0));
            }
        }
    }
}
