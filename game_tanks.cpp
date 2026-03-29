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
    unsigned long lastFire;
    TankBullet bullets[3];
    uint16_t color;
    int score;
    int avoidTicks;
    float avoidAngle;
};

Tank tk1, tk2;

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
    tk1.x = 10; tk1.y = 32; tk1.angle = 0; tk1.isDead = false; tk1.lastFire = 0; tk1.score = 0;
    tk1.color = dma_display->color565(0, 200, 255);
    for(int i=0; i<3; i++) tk1.bullets[i].active = false;
    tk1.avoidTicks = 0;

    tk2.x = 118; tk2.y = 32; tk2.angle = PI; tk2.isDead = false; tk2.lastFire = 0; tk2.score = 0;
    tk2.color = dma_display->color565(255, 100, 100);
    for(int i=0; i<3; i++) tk2.bullets[i].active = false;
    tk2.avoidTicks = 0;
}

void fireTank(Tank &tk) {
    if (millis() - tk.lastFire < 500) return;
    for(int i=0; i<3; i++) {
        if (!tk.bullets[i].active) {
            tk.bullets[i].x = tk.x + cos(tk.angle)*4.0f;
            tk.bullets[i].y = tk.y + sin(tk.angle)*4.0f;
            tk.bullets[i].dx = cos(tk.angle)*2.0f;
            tk.bullets[i].dy = sin(tk.angle)*2.0f;
            // Prevent spawning inside a wall
            if (!isTankWall(tk.bullets[i].x, tk.bullets[i].y)) {
                tk.bullets[i].active = true;
                tk.bullets[i].bounces = 0;
                tk.lastFire = millis();
                break;
            }
        }
    }
}

void updateTankBullets(Tank &owner, Tank &enemy) {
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
                
                // Absolute dead-reckoning fail-safe if the bounce didn't get us out
                if (isTankWall(nx, ny)) {
                    owner.bullets[i].active = false; continue;
                }
            }
            
            owner.bullets[i].x = nx; 
            owner.bullets[i].y = ny;
            
            if (nx >= enemy.x-3 && nx <= enemy.x+3 && ny >= enemy.y-3 && ny <= enemy.y+3) {
                enemy.isDead = true; 
                owner.bullets[i].active = false;
            }
            if (nx >= owner.x-3 && nx <= owner.x+3 && ny >= owner.y-3 && ny <= owner.y+3) {
                if (owner.bullets[i].bounces > 0) {
                     owner.isDead = true; 
                     owner.bullets[i].active = false;
                }
            }
        }
    }
}

void tanksLoop() {
    if (justPressedEsc()) { currentState = STATE_GAMES_MENU; gamesMenuInit(); return; }
    
    if (tk1.isDead || tk2.isDead) {
        if (justPressedSpace() || justPressedEnter()) { tanksInit(); return; }
        canvas.fillRect(34, 24, 60, 16, 0);
        canvas.drawRect(34, 24, 60, 16, dma_display->color565(255,255,255));
        canvas.setCursor(38, 28);
        if (tk1.isDead && tk2.isDead) { canvas.setTextColor(dma_display->color565(255,255,255), 0); canvas.print(" DRAW! "); }
        else if (tk2.isDead) { canvas.setTextColor(tk1.color, 0); canvas.print("P1 WINS"); }
        else { canvas.setTextColor(tk2.color, 0); canvas.print("CPU WINS"); }
        return;
    }

    if (inputState.left) tk1.angle -= 0.15f;
    if (inputState.right) tk1.angle += 0.15f;
    if (inputState.up) {
        float nx = tk1.x + cos(tk1.angle)*1.0f;
        float ny = tk1.y + sin(tk1.angle)*1.0f;
        if (!isTankWall(nx, ny)) { tk1.x = nx; tk1.y = ny; }
    }
    if (inputState.down) {
        float nx = tk1.x - cos(tk1.angle)*1.0f;
        float ny = tk1.y - sin(tk1.angle)*1.0f;
        if (!isTankWall(nx, ny)) { tk1.x = nx; tk1.y = ny; }
    }
    if (justPressedSpace() || justPressedEnter()) fireTank(tk1);

    // AI Tank
    float distSq = (tk1.x - tk2.x)*(tk1.x - tk2.x) + (tk1.y - tk2.y)*(tk1.y - tk2.y);
    float targetAngle = atan2(tk1.y - tk2.y, tk1.x - tk2.x);
    
    // Override target angle if we are in avoid mode
    if (tk2.avoidTicks > 0) {
        tk2.avoidTicks--;
        targetAngle = tk2.avoidAngle;
    }

    float angleDiff = targetAngle - tk2.angle;
    while(angleDiff > PI) angleDiff -= 2*PI;
    while(angleDiff < -PI) angleDiff += 2*PI;
    
    float turnSpd = 0.05f + tanksDifficulty*0.05f;
    if (angleDiff > turnSpd) tk2.angle += turnSpd;
    else if (angleDiff < -turnSpd) tk2.angle -= turnSpd;

    // Shoot logic (only fire if looking roughly at player, and NOT trying to avoid a wall, and has Line of Sight)
    if (abs(angleDiff) < 0.3f && tk2.avoidTicks == 0 && distSq < 4000) {
        float sx = tk2.x, sy = tk2.y;
        float ddx = cos(tk2.angle); float ddy = sin(tk2.angle);
        bool hitWall = false;
        // Raycast to verify LOS to player, preventing shooting into the center block pointlessly
        for(int step=0; step<60; step++) {
            sx += ddx; sy += ddy;
            if(isTankWall(sx, sy)) { hitWall = true; break; }
            if(abs(sx - tk1.x) < 4 && abs(sy - tk1.y) < 4) break; 
        }
        if (!hitWall && random((3 - tanksDifficulty)*10) == 0) fireTank(tk2);
    }
    
    // Move logic
    if (abs(angleDiff) < 0.5f) { 
        float nx = tk2.x + cos(tk2.angle)*0.8f;
        float ny = tk2.y + sin(tk2.angle)*0.8f;
        if (!isTankWall(nx, ny)) { 
            tk2.x = nx; tk2.y = ny; 
        } else {
            // Hit a wall! Start evasive maneuver instead of getting stuck
            if (tk2.avoidTicks == 0) {
                tk2.avoidTicks = 60 + random(60); // Commit to avoidance for ~2 to 4 seconds
                
                float testAng1 = tk2.angle + PI/2.0f;
                float testAng2 = tk2.angle - PI/2.0f;
                bool ok1 = !isTankWall(tk2.x + cos(testAng1)*6.0f, tk2.y + sin(testAng1)*6.0f);
                bool ok2 = !isTankWall(tk2.x + cos(testAng2)*6.0f, tk2.y + sin(testAng2)*6.0f);
                
                if (ok1 && !ok2) tk2.avoidAngle = testAng1;
                else if (ok2 && !ok1) tk2.avoidAngle = testAng2;
                else tk2.avoidAngle = (random(2)==0) ? testAng1 : testAng2;
            } else {
                // If we hit a wall WHILE already in avoid mode, we ONLY pick a new bounce angle 
                // if we have actually finished turning towards our current avoidAngle.
                // Otherwise we would spam avoidAngle rotation every frame because we haven't turned yet!
                if (abs(angleDiff) < 0.3f) {
                    tk2.avoidAngle += PI/2.0f;
                }
            }
        }
    }

    updateTankBullets(tk1, tk2);
    updateTankBullets(tk2, tk1);

    canvas.fillScreen(0);
    uint16_t wCol = dma_display->color565(100,100,100);
    canvas.drawRect(0,0,128,64,wCol);
    canvas.fillRect(58,20,13,25,wCol);
    canvas.fillRect(28,10,9,11,wCol); canvas.fillRect(28,44,9,11,wCol);
    canvas.fillRect(92,10,9,11,wCol); canvas.fillRect(92,44,9,11,wCol);
    
    auto drawTank = [](Tank &tk, uint16_t col) {
        if (tk.isDead) return;
        canvas.fillRect(tk.x-2, tk.y-2, 5, 5, col);
        canvas.drawLine(tk.x, tk.y, tk.x+cos(tk.angle)*4, tk.y+sin(tk.angle)*4, dma_display->color565(255,255,0));
        for(int i=0; i<3; i++) {
            if (tk.bullets[i].active) canvas.fillCircle(tk.bullets[i].x, tk.bullets[i].y, 1, dma_display->color565(255,255,255));
        }
    };
    
    drawTank(tk1, tk1.color);
    drawTank(tk2, tk2.color);
}
