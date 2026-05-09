#include "game_1943.h"
#include "globals.h"
#include "input.h"
#include "menu.h"
#include <Arduino.h>

struct Player1943 {
    float x, y;
    int hp;
    int score;
    bool active;
    int respawnTimer;
    int fireTimer;
    uint16_t color;
};

struct Bullet1943 {
    float x, y;
    float dy;
    bool active;
    bool isPlayer;
    int owner; // 0-3 for player, -1 for enemy
};

struct Enemy1943 {
    float x, y;
    float dx, dy;
    int hp;
    int type; // 0=basic, 1=shooter, 2=diver
    int fireTimer;
    bool active;
};

struct Boss1943 {
    bool active;
    float x, y;
    float dx;
    int hp;
    int maxHp;
    int state;
    int stateTimer;
    int fireTimer;
    int type;
};

struct BgIsland {
    float x, y;
    int w, h;
    bool active;
    uint16_t color;
};

Player1943 p1943[4];
Bullet1943 b1943[40];
Enemy1943 e1943[15];
Boss1943 boss1943;
BgIsland islands[8];

float bgY = 0;
int currentLevel1943 = 1;
unsigned long levelTimer1943 = 0;
unsigned long spawnTimer1943 = 0;
bool gameOver1943 = false;

void spawnIsland() {
    for (int i=0; i<8; i++) {
        if (!islands[i].active) {
            islands[i].active = true;
            islands[i].x = random(0, 100);
            islands[i].y = -20;
            islands[i].w = random(10, 30);
            islands[i].h = random(10, 40);
            islands[i].color = dma_display->color565(0, random(50, 100), 0); // Dark green islands
            break;
        }
    }
}

void fireBullet(float x, float y, float dy, bool isPlayer, int owner) {
    for (int i=0; i<40; i++) {
        if (!b1943[i].active) {
            b1943[i].active = true;
            b1943[i].x = x;
            b1943[i].y = y;
            b1943[i].dy = dy;
            b1943[i].isPlayer = isPlayer;
            b1943[i].owner = owner;
            break;
        }
    }
}

void game1943Init() {
    currentLevel1943 = 1;
    levelTimer1943 = 0;
    spawnTimer1943 = 0;
    gameOver1943 = false;
    bgY = 0;

    for (int i=0; i<4; i++) {
        p1943[i].active = (i < game1943Players);
        p1943[i].hp = 3;
        p1943[i].score = 0;
        p1943[i].respawnTimer = 0;
        p1943[i].fireTimer = 0;
        
        int spread = 128 / game1943Players;
        p1943[i].x = i * spread + (spread / 2);
        p1943[i].y = 55;
    }
    
    p1943[0].color = dma_display->color565(0, 255, 255);
    p1943[1].color = dma_display->color565(255, 0, 0);
    p1943[2].color = dma_display->color565(0, 255, 0);
    p1943[3].color = dma_display->color565(255, 0, 255);

    for (int i=0; i<40; i++) b1943[i].active = false;
    for (int i=0; i<15; i++) e1943[i].active = false;
    boss1943.active = false;
    for (int i=0; i<8; i++) islands[i].active = false;
    
    // Spawn initial islands
    for(int i=0; i<4; i++) {
        spawnIsland();
        islands[i].y = random(0, 64);
    }
}

void drawPlane(float x, float y, uint16_t col) {
    int ix = (int)x; int iy = (int)y;
    canvas.drawPixel(ix, iy-2, col);
    canvas.drawFastHLine(ix-1, iy-1, 3, col);
    canvas.drawFastHLine(ix-3, iy, 7, col);
    canvas.drawFastHLine(ix-1, iy+1, 3, col);
    canvas.drawPixel(ix, iy+2, col);
}

void game1943Loop() {
    if (justPressedEsc()) {
        currentState = STATE_GAMES_MENU;
        gamesMenuInit();
        return;
    }

    if (gameOver1943) {
        if (justPressedSpace() || justPressedEnter()) {
            game1943Init();
        }
        canvas.fillScreen(0);
        canvas.setTextColor(dma_display->color565(255, 0, 0));
        canvas.setTextSize(1);
        canvas.setCursor(38, 20); canvas.print("GAME OVER");
        canvas.setTextColor(dma_display->color565(255, 255, 255));
        canvas.setCursor(20, 35); canvas.print("PRESS A TO RESTART");
        return;
    }
    
    levelTimer1943++;
    
    // BG logic
    bgY += 0.2f;
    if (bgY > 64) bgY -= 64;
    
    if (random(0, 100) < 2) spawnIsland();
    for (int i=0; i<8; i++) {
        if (islands[i].active) {
            islands[i].y += 0.2f;
            if (islands[i].y > 64) islands[i].active = false;
        }
    }

    // Boss spawn logic
    if (levelTimer1943 == 1000) {
        boss1943.active = true;
        boss1943.x = 64; boss1943.y = -20;
        boss1943.type = currentLevel1943;
        boss1943.maxHp = currentLevel1943 * 50;
        boss1943.hp = boss1943.maxHp;
        boss1943.state = 0;
        boss1943.stateTimer = 0;
        boss1943.dx = 1.0f;
    }

    // Spawn regular enemies
    if (!boss1943.active) {
        spawnTimer1943++;
        int spawnRate = 50 - (currentLevel1943 * 10);
        if (spawnRate < 10) spawnRate = 10;
        
        if (spawnTimer1943 > spawnRate) {
            spawnTimer1943 = 0;
            for (int i=0; i<15; i++) {
                if (!e1943[i].active) {
                    e1943[i].active = true;
                    e1943[i].x = random(10, 118);
                    e1943[i].y = -10;
                    e1943[i].hp = currentLevel1943;
                    e1943[i].type = random(0, 3);
                    e1943[i].fireTimer = 0;
                    if (e1943[i].type == 0) {
                        e1943[i].dx = 0; e1943[i].dy = 1.0f + (currentLevel1943*0.2f);
                    } else if (e1943[i].type == 1) {
                        e1943[i].dx = (random(0, 2)==0 ? 0.5f : -0.5f); e1943[i].dy = 0.5f;
                    } else {
                        e1943[i].dx = 0; e1943[i].dy = 1.5f + (currentLevel1943*0.2f);
                    }
                    break;
                }
            }
        }
    }

    // Players logic
    int totalAlive = 0;
    for (int i=0; i<4; i++) {
        if (!p1943[i].active) continue;
        if (p1943[i].hp > 0) totalAlive++;
        
        if (p1943[i].respawnTimer > 0) {
            p1943[i].respawnTimer--;
            continue;
        }

        if (p1943[i].hp <= 0) continue;

        // Input
        float speed = 1.5f;
        if (demoMode) {
            // simple AI tracking
            if (p1943[i].fireTimer == 0) {
                fireBullet(p1943[i].x, p1943[i].y - 4, -2.5f, true, i);
                p1943[i].fireTimer = 10;
            }
            if (boss1943.active) {
                if (p1943[i].x < boss1943.x - 5) p1943[i].x += speed;
                else if (p1943[i].x > boss1943.x + 5) p1943[i].x -= speed;
            } else {
                p1943[i].x += (random(0, 3) - 1) * speed;
            }
        } else {
            if (inputStates[i].left) p1943[i].x -= speed;
            if (inputStates[i].right) p1943[i].x += speed;
            if (inputStates[i].up) p1943[i].y -= speed;
            if (inputStates[i].down) p1943[i].y += speed;

            if ((inputStates[i].enter || inputStates[i].space) && p1943[i].fireTimer == 0) {
                fireBullet(p1943[i].x, p1943[i].y - 4, -2.5f, true, i);
                p1943[i].fireTimer = 8;
            }
        }

        if (p1943[i].x < 4) p1943[i].x = 4;
        if (p1943[i].x > 123) p1943[i].x = 123;
        if (p1943[i].y < 10) p1943[i].y = 10;
        if (p1943[i].y > 60) p1943[i].y = 60;

        if (p1943[i].fireTimer > 0) p1943[i].fireTimer--;
    }
    
    if (totalAlive == 0 && game1943Players > 0) {
        gameOver1943 = true;
    }

    // Bullets logic
    for (int i=0; i<40; i++) {
        if (!b1943[i].active) continue;
        b1943[i].y += b1943[i].dy;
        
        if (b1943[i].y < -5 || b1943[i].y > 70) {
            b1943[i].active = false;
            continue;
        }

        if (b1943[i].isPlayer) {
            // Hit boss?
            if (boss1943.active && b1943[i].y < boss1943.y + 10 && b1943[i].y > boss1943.y - 10 && 
                b1943[i].x > boss1943.x - 20 && b1943[i].x < boss1943.x + 20) {
                b1943[i].active = false;
                boss1943.hp--;
                p1943[b1943[i].owner].score += 10;
                if (boss1943.hp <= 0) {
                    boss1943.active = false;
                    currentLevel1943++;
                    levelTimer1943 = 0;
                    p1943[b1943[i].owner].score += 1000;
                    // Heal players a bit
                    for(int p=0; p<4; p++) if(p1943[p].active && p1943[p].hp < 5) p1943[p].hp++;
                }
                continue;
            }

            // Hit enemy?
            for (int e=0; e<15; e++) {
                if (e1943[e].active && abs(b1943[i].x - e1943[e].x) < 5 && abs(b1943[i].y - e1943[e].y) < 5) {
                    e1943[e].hp--;
                    b1943[i].active = false;
                    if (e1943[e].hp <= 0) {
                        e1943[e].active = false;
                        p1943[b1943[i].owner].score += 100;
                    }
                    break;
                }
            }
        } else {
            // Hit player?
            for (int p=0; p<4; p++) {
                if (p1943[p].active && p1943[p].hp > 0 && p1943[p].respawnTimer == 0) {
                    if (abs(b1943[i].x - p1943[p].x) < 4 && abs(b1943[i].y - p1943[p].y) < 4) {
                        b1943[i].active = false;
                        p1943[p].hp--;
                        if (p1943[p].hp > 0) p1943[p].respawnTimer = 60; // iframe
                    }
                }
            }
        }
    }

    // Enemies logic
    for (int e=0; e<15; e++) {
        if (!e1943[e].active) continue;
        e1943[e].x += e1943[e].dx;
        e1943[e].y += e1943[e].dy;

        if (e1943[e].x < 5 || e1943[e].x > 123) e1943[e].dx = -e1943[e].dx;

        if (e1943[e].y > 70) {
            e1943[e].active = false;
            continue;
        }

        // Shoot
        if (e1943[e].type == 1) {
            e1943[e].fireTimer++;
            if (e1943[e].fireTimer > 40) {
                e1943[e].fireTimer = 0;
                fireBullet(e1943[e].x, e1943[e].y + 4, 1.5f, false, -1);
            }
        }

        // Crash into player
        for (int p=0; p<4; p++) {
            if (p1943[p].active && p1943[p].hp > 0 && p1943[p].respawnTimer == 0) {
                if (abs(e1943[e].x - p1943[p].x) < 6 && abs(e1943[e].y - p1943[p].y) < 6) {
                    p1943[p].hp--;
                    e1943[e].active = false;
                    if (p1943[p].hp > 0) p1943[p].respawnTimer = 60;
                }
            }
        }
    }

    // Boss logic
    if (boss1943.active) {
        if (boss1943.y < 15) boss1943.y += 0.5f;
        else {
            boss1943.x += boss1943.dx;
            if (boss1943.x < 30 || boss1943.x > 98) boss1943.dx = -boss1943.dx;

            boss1943.fireTimer++;
            int bRate = 30 - (currentLevel1943 * 5);
            if (bRate < 10) bRate = 10;
            
            if (boss1943.fireTimer > bRate) {
                boss1943.fireTimer = 0;
                fireBullet(boss1943.x - 10, boss1943.y + 10, 2.0f, false, -1);
                fireBullet(boss1943.x + 10, boss1943.y + 10, 2.0f, false, -1);
                if (currentLevel1943 >= 2) {
                    fireBullet(boss1943.x, boss1943.y + 10, 2.5f, false, -1);
                }
            }
        }
        
        // Crash into boss
        for (int p=0; p<4; p++) {
            if (p1943[p].active && p1943[p].hp > 0 && p1943[p].respawnTimer == 0) {
                if (abs(boss1943.x - p1943[p].x) < 20 && abs(boss1943.y - p1943[p].y) < 10) {
                    p1943[p].hp--;
                    if (p1943[p].hp > 0) p1943[p].respawnTimer = 60;
                }
            }
        }
    }

    // DRAWING
    canvas.fillScreen(dma_display->color565(0, 0, 50)); // Dark blue ocean

    // BG Islands
    for (int i=0; i<8; i++) {
        if (islands[i].active) {
            canvas.fillRoundRect(islands[i].x, islands[i].y, islands[i].w, islands[i].h, 3, islands[i].color);
        }
    }

    // Bullets
    for (int i=0; i<40; i++) {
        if (!b1943[i].active) continue;
        uint16_t bCol = b1943[i].isPlayer ? dma_display->color565(255, 255, 0) : dma_display->color565(255, 100, 0);
        canvas.fillRect(b1943[i].x, b1943[i].y, 2, 2, bCol);
    }

    // Enemies
    for (int e=0; e<15; e++) {
        if (!e1943[e].active) continue;
        int ix = (int)e1943[e].x;
        int iy = (int)e1943[e].y;
        uint16_t eCol = dma_display->color565(255, 0, 0);
        if (e1943[e].type == 1) eCol = dma_display->color565(255, 100, 0);
        
        canvas.drawPixel(ix, iy+2, eCol);
        canvas.drawFastHLine(ix-1, iy+1, 3, eCol);
        canvas.drawFastHLine(ix-3, iy, 7, eCol);
        canvas.drawFastHLine(ix-1, iy-1, 3, eCol);
    }

    // Boss
    if (boss1943.active) {
        int ix = (int)boss1943.x;
        int iy = (int)boss1943.y;
        uint16_t bossCol = dma_display->color565(150, 0, 0);
        if (boss1943.hp < boss1943.maxHp / 3 && (millis() / 100) % 2 == 0) {
            bossCol = dma_display->color565(255, 50, 50); // flashing when low
        }
        canvas.fillRect(ix - 20, iy - 5, 40, 10, bossCol);
        canvas.fillRect(ix - 10, iy + 5, 20, 5, bossCol);
        canvas.fillRect(ix - 5, iy + 10, 10, 5, bossCol);
        
        // HP Bar
        canvas.fillRect(0, 0, 128, 2, dma_display->color565(50, 0, 0));
        int hpW = (boss1943.hp * 128) / boss1943.maxHp;
        canvas.fillRect(0, 0, hpW, 2, dma_display->color565(255, 0, 0));
    }

    // Players
    for (int p=0; p<4; p++) {
        if (p1943[p].active && p1943[p].hp > 0) {
            if (p1943[p].respawnTimer == 0 || (p1943[p].respawnTimer / 4) % 2 == 0) {
                drawPlane(p1943[p].x, p1943[p].y, p1943[p].color);
            }
        }
    }
    
    // UI
    for (int p=0; p<4; p++) {
        if (p1943[p].active) {
            int uiX = p * 32;
            for(int h=0; h<p1943[p].hp; h++) {
                canvas.fillRect(uiX + h*4, 62, 3, 2, p1943[p].color);
            }
        }
    }
}
