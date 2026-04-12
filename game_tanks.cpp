#include "game_tanks.h"
#include "globals.h"
#include "input.h"
#include "menu.h"
#include <Arduino.h>

struct TankBullet {
    float x, y;
    float dx, dy;
    bool active;
    int bounces;
};

struct Tank {
    float x, y;
    float angle;
    bool isDead;
    bool active;
    bool isCpu;
    unsigned long lastFire;
    TankBullet bullets[3];
    uint16_t color;
    int score;
    int avoidTicks;
    float avoidAngle;
};

Tank tk[4];

bool isTankWall(float x, float y) {
    if (x < 1 || x > 126 || y < 1 || y > 62) return true;
    if (x >= 58 && x <= 70 && y >= 20 && y <= 44) return true; 
    if (x >= 28 && x <= 36 && y >= 10 && y <= 20) return true;
    if (x >= 28 && x <= 36 && y >= 44 && y <= 54) return true;
    if (x >= 92 && x <= 100 && y >= 10 && y <= 20) return true;
    if (x >= 92 && x <= 100 && y >= 44 && y <= 54) return true;
    return false;
}

void tanksInit() {
    for(int i=0; i<4; i++) {
        tk[i].isDead = false; tk[i].lastFire = 0; tk[i].score = 0; tk[i].avoidTicks = 0;
        for(int j=0; j<3; j++) tk[i].bullets[j].active = false;
        tk[i].active = false;
        tk[i].isCpu = false;
    }
    
    // P1
    tk[0].x = 10; tk[0].y = 32; tk[0].angle = 0; tk[0].active = true;
    tk[0].isCpu = demoMode;
    tk[0].color = dma_display->color565(0, 200, 255);
    
    // CPU/P2
    tk[1].x = 118; tk[1].y = 32; tk[1].angle = PI; tk[1].active = true;
    tk[1].isCpu = demoMode || (tanksPlayers < 2);
    tk[1].color = dma_display->color565(255, 100, 100);
    
    // P3
    tk[2].x = 64; tk[2].y = 10; tk[2].angle = PI/2; tk[2].active = (tanksPlayers >= 3) || demoMode;
    tk[2].isCpu = demoMode || (tanksPlayers < 3);
    tk[2].color = dma_display->color565(0, 255, 0);

    // P4
    tk[3].x = 64; tk[3].y = 54; tk[3].angle = -PI/2; tk[3].active = (tanksPlayers >= 4) || demoMode;
    tk[3].isCpu = demoMode || (tanksPlayers < 4);
    tk[3].color = dma_display->color565(255, 0, 255);
}

void fireTank(Tank &tUser) {
    if (millis() - tUser.lastFire < 500) return;
    for(int i=0; i<3; i++) {
        if (!tUser.bullets[i].active) {
            tUser.bullets[i].x = tUser.x + cos(tUser.angle)*4.0f;
            tUser.bullets[i].y = tUser.y + sin(tUser.angle)*4.0f;
            tUser.bullets[i].dx = cos(tUser.angle)*2.0f;
            tUser.bullets[i].dy = sin(tUser.angle)*2.0f;
            if (!isTankWall(tUser.bullets[i].x, tUser.bullets[i].y)) {
                tUser.bullets[i].active = true;
                tUser.bullets[i].bounces = 0;
                tUser.lastFire = millis();
                break;
            }
        }
    }
}

void updateTankBullets(int ownerIdx) {
    Tank &owner = tk[ownerIdx];
    for(int i=0; i<3; i++) {
        if (owner.bullets[i].active) {
            float nx = owner.bullets[i].x + owner.bullets[i].dx;
            float ny = owner.bullets[i].y + owner.bullets[i].dy;
            
            if (isTankWall(nx, ny)) {
                owner.bullets[i].bounces++;
                if (owner.bullets[i].bounces > 1) { 
                    owner.bullets[i].active = false; 
                    continue; 
                }
                
                bool bounceX = false, bounceY = false;
                if (isTankWall(nx, owner.bullets[i].y)) bounceX = true;
                if (isTankWall(owner.bullets[i].x, ny)) bounceY = true;
                
                if (!bounceX && !bounceY) { bounceX = true; bounceY = true; } // Corner hit
                
                if (bounceX) owner.bullets[i].dx *= -1;
                if (bounceY) owner.bullets[i].dy *= -1;
                
                nx = owner.bullets[i].x + owner.bullets[i].dx;
                ny = owner.bullets[i].y + owner.bullets[i].dy;
                
                if (isTankWall(nx, ny)) {
                    owner.bullets[i].active = false; continue;
                }
            }
            
            owner.bullets[i].x = nx; 
            owner.bullets[i].y = ny;
            
            for(int j=0; j<4; j++) {
                if (tk[j].active && !tk[j].isDead) {
                    if (nx >= tk[j].x-3 && nx <= tk[j].x+3 && ny >= tk[j].y-3 && ny <= tk[j].y+3) {
                        if (ownerIdx != j || owner.bullets[i].bounces > 0) {
                            tk[j].isDead = true; 
                            owner.bullets[i].active = false;
                        }
                    }
                }
            }
        }
    }
}

void tanksLoop() {
    if (justPressedEsc(0)) { currentState = STATE_GAMES_MENU; gamesMenuInit(); return; }
    
    int aliveCount = 0;
    int activeCount = 0;
    int lastAlive = -1;
    for(int i=0; i<4; i++) {
        if (tk[i].active) {
            activeCount++;
            if (!tk[i].isDead) { aliveCount++; lastAlive = i; }
        }
    }

    if (aliveCount <= 1 && activeCount > 1) {
        if (justPressedSpace(0) || justPressedEnter(0) || justPressedSpace(1) || justPressedEnter(1)) { tanksInit(); return; }
        canvas.fillRect(34, 24, 60, 16, 0);
        canvas.drawRect(34, 24, 60, 16, dma_display->color565(255,255,255));
        canvas.setCursor(38, 28);
        if (aliveCount == 0) { canvas.setTextColor(dma_display->color565(255,255,255), 0); canvas.print(" DRAW! "); }
        else { 
            canvas.setTextColor(tk[lastAlive].color, 0); 
            if(tk[lastAlive].isCpu) canvas.print("CPU WINS"); 
            else { canvas.print("P"); canvas.print(lastAlive+1); canvas.print(" WINS"); }
        }
        return;
    }

    for (int i=0; i<4; i++) {
        if (tk[i].active && !tk[i].isDead && !tk[i].isCpu) {
            if (inputStates[i].left) tk[i].angle -= 0.15f;
            if (inputStates[i].right) tk[i].angle += 0.15f;
            if (inputStates[i].up) {
                float nx = tk[i].x + cos(tk[i].angle)*1.0f;
                float ny = tk[i].y + sin(tk[i].angle)*1.0f;
                if (!isTankWall(nx, ny)) { tk[i].x = nx; tk[i].y = ny; }
            }
            if (inputStates[i].down) {
                float nx = tk[i].x - cos(tk[i].angle)*1.0f;
                float ny = tk[i].y - sin(tk[i].angle)*1.0f;
                if (!isTankWall(nx, ny)) { tk[i].x = nx; tk[i].y = ny; }
            }
            if (justPressedSpace(i) || justPressedEnter(i)) fireTank(tk[i]);
        }
    }

    // Generalized AI for any CPU tank
    for (int c=0; c<4; c++) {
        if (tk[c].active && tk[c].isCpu && !tk[c].isDead) {
            int targetEnemy = -1;
            for(int e=1; e<=3; e++) {
                int chk = (c+e)%4;
                if(tk[chk].active && !tk[chk].isDead) { targetEnemy=chk; break; }
            }
            if (targetEnemy != -1) {
                float distSq = (tk[targetEnemy].x - tk[c].x)*(tk[targetEnemy].x - tk[c].x) + (tk[targetEnemy].y - tk[c].y)*(tk[targetEnemy].y - tk[c].y);
                float targetAngle = atan2(tk[targetEnemy].y - tk[c].y, tk[targetEnemy].x - tk[c].x);
                
                if (tk[c].avoidTicks > 0) {
                    tk[c].avoidTicks--;
                    targetAngle = tk[c].avoidAngle;
                }

                float angleDiff = targetAngle - tk[c].angle;
                while(angleDiff > PI) angleDiff -= 2*PI;
                while(angleDiff < -PI) angleDiff += 2*PI;
                
                float turnSpd = 0.05f + tanksDifficulty*0.05f;
                if (angleDiff > turnSpd) tk[c].angle += turnSpd;
                else if (angleDiff < -turnSpd) tk[c].angle -= turnSpd;

                if (abs(angleDiff) < 0.3f && tk[c].avoidTicks == 0 && distSq < 4000) {
                    float sx = tk[c].x, sy = tk[c].y;
                    float ddx = cos(tk[c].angle); float ddy = sin(tk[c].angle);
                    bool hitWall = false;
                    for(int step=0; step<60; step++) {
                        sx += ddx; sy += ddy;
                        if(isTankWall(sx, sy)) { hitWall = true; break; }
                        if(abs(sx - tk[targetEnemy].x) < 4 && abs(sy - tk[targetEnemy].y) < 4) break; 
                    }
                    if (!hitWall && random((3 - tanksDifficulty)*10) == 0) fireTank(tk[c]);
                }
                
                if (abs(angleDiff) < 0.5f) { 
                    float nx = tk[c].x + cos(tk[c].angle)*0.8f;
                    float ny = tk[c].y + sin(tk[c].angle)*0.8f;
                    if (!isTankWall(nx, ny)) { 
                        tk[c].x = nx; tk[c].y = ny; 
                    } else {
                        if (tk[c].avoidTicks == 0) {
                            tk[c].avoidTicks = 60 + random(60);
                            float testAng1 = tk[c].angle + PI/2.0f;
                            float testAng2 = tk[c].angle - PI/2.0f;
                            bool ok1 = !isTankWall(tk[c].x + cos(testAng1)*6.0f, tk[c].y + sin(testAng1)*6.0f);
                            bool ok2 = !isTankWall(tk[c].x + cos(testAng2)*6.0f, tk[c].y + sin(testAng2)*6.0f);
                            if (ok1 && !ok2) tk[c].avoidAngle = testAng1;
                            else if (ok2 && !ok1) tk[c].avoidAngle = testAng2;
                            else tk[c].avoidAngle = (random(2)==0) ? testAng1 : testAng2;
                        } else {
                            if (abs(angleDiff) < 0.3f) tk[c].avoidAngle += PI/2.0f;
                        }
                    }
                }
            }
        }
    }

    for (int i=0; i<4; i++) {
        if (tk[i].active && !tk[i].isDead) {
            updateTankBullets(i);
        }
    }

    canvas.fillScreen(0);
    uint16_t wCol = dma_display->color565(100,100,100);
    canvas.drawRect(0,0,128,64,wCol);
    canvas.fillRect(58,20,13,25,wCol);
    canvas.fillRect(28,10,9,11,wCol); canvas.fillRect(28,44,9,11,wCol);
    canvas.fillRect(92,10,9,11,wCol); canvas.fillRect(92,44,9,11,wCol);
    
    auto drawTank = [](Tank &tRender) {
        if (tRender.isDead) return;
        canvas.fillRect(tRender.x-2, tRender.y-2, 5, 5, tRender.color);
        canvas.drawLine(tRender.x, tRender.y, tRender.x+cos(tRender.angle)*4, tRender.y+sin(tRender.angle)*4, dma_display->color565(255,255,0));
        for(int i=0; i<3; i++) {
            if (tRender.bullets[i].active) canvas.fillCircle(tRender.bullets[i].x, tRender.bullets[i].y, 1, dma_display->color565(255,255,255));
        }
    };
    
    for(int i=0; i<4; i++) {
        if(tk[i].active) drawTank(tk[i]);
    }
}
