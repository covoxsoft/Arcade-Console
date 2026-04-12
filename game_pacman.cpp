#include "game_pacman.h"
#include "globals.h"
#include "input.h"
#include "menu.h"
#include <Arduino.h>

const uint8_t pacMazeInit[3][16][32] = {
  // Level 1: Classic-ish (Original)
  {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,2,2,2,2,2,2,2,1,1,2,2,2,2,2,1, 1,2,2,2,2,2,1,1,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,1,1,2,1,1,2,1,1,1,2,1, 1,2,1,1,1,2,1,1,2,1,1,1,1,1,2,1},
    {1,2,1,1,1,1,1,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,1,1,1,1,1,2,1},
    {1,2,2,2,2,2,2,2,1,1,1,1,1,2,1,1, 1,1,2,1,1,1,1,1,2,2,2,2,2,2,2,1},
    {1,1,1,1,1,1,2,1,1,0,0,0,1,2,2,1, 1,2,2,1,0,0,0,1,1,2,1,1,1,1,1,1},
    {0,0,0,0,0,1,2,1,0,0,0,0,1,1,0,1, 1,0,1,1,0,0,0,0,1,2,1,0,0,0,0,0}, 
    {1,1,1,1,1,1,2,1,0,1,1,0,0,0,0,0, 0,0,0,0,0,1,1,0,1,2,1,1,1,1,1,1},
    {0,0,0,0,0,0,2,0,0,1,1,0,1,1,1,0, 0,1,1,1,0,1,1,0,0,2,0,0,0,0,0,0}, 
    {1,1,1,1,1,1,2,1,0,1,1,0,1,0,0,0, 0,0,0,1,0,1,1,0,1,2,1,1,1,1,1,1}, 
    {0,0,0,0,0,1,2,1,0,1,1,0,1,1,1,1, 1,1,1,1,0,1,1,0,1,2,1,0,0,0,0,0},
    {1,1,1,1,1,1,2,1,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,1,2,1,1,1,1,1,1},
    {1,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1, 1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,1,1,1,1,1,2,1,1,1,1,1, 1,1,1,1,1,2,1,1,1,1,1,1,1,1,2,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
  },
  // Level 2: Long Corridors
  {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1, 1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,2,1,1,1,1,1,1,1,1,1,2,1, 1,2,1,1,1,1,1,1,1,1,2,1,1,2,1,1},
    {1,2,1,1,2,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2,2,1,1,2,1,1},
    {1,2,1,1,2,1,1,1,1,1,1,1,1,2,1,1, 1,1,2,1,1,1,1,1,1,1,2,1,1,2,1,1},
    {1,2,1,1,2,1,2,2,2,0,0,0,1,2,2,1, 1,2,2,1,0,0,0,2,2,1,2,1,1,2,1,1}, 
    {0,0,0,0,0,1,2,1,0,0,0,0,1,1,0,1, 1,0,1,1,0,0,0,0,1,2,1,0,0,0,0,0}, 
    {1,1,1,1,1,1,2,1,0,1,1,0,0,0,0,0, 0,0,0,0,0,1,1,0,1,2,1,1,1,1,1,1},
    {0,0,0,0,0,0,2,0,0,1,1,0,1,1,1,0, 0,1,1,1,0,1,1,0,0,2,0,0,0,0,0,0}, 
    {1,1,1,1,1,1,2,1,0,1,1,0,1,0,0,0, 0,0,0,1,0,1,1,0,1,2,1,1,1,1,1,1}, 
    {0,0,0,0,0,1,2,1,0,1,1,0,1,1,1,1, 1,1,1,1,0,1,1,0,1,2,1,0,0,0,0,0},
    {1,1,1,1,1,1,2,1,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,1,2,1,1,1,1,1,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1, 1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1, 1,2,1,1,1,1,1,1,1,1,1,1,1,1,2,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
  },
  // Level 3: Small Blocks Spread
  {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,2,1,1,2,1,1,2,1,1,2,1,2, 1,2,1,2,1,1,2,1,1,2,1,1,2,1,2,1},
    {1,2,1,1,2,1,1,2,1,1,2,1,1,2,1,2, 1,2,1,2,1,1,2,1,1,2,1,1,2,1,2,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,1,1,2,1,1,0,0,0,1,2,2,1, 1,2,2,1,0,0,0,1,1,2,1,1,1,1,2,1},
    {0,0,0,0,0,1,2,1,0,0,0,0,1,1,0,1, 1,0,1,1,0,0,0,0,1,2,1,0,0,0,0,0}, 
    {1,1,1,1,1,1,2,1,0,1,1,0,0,0,0,0, 0,0,0,0,0,1,1,0,1,2,1,1,1,1,1,1},
    {0,0,0,0,0,0,2,0,0,1,1,0,1,1,1,0, 0,1,1,1,0,1,1,0,0,2,0,0,0,0,0,0}, 
    {1,1,1,1,1,1,2,1,0,1,1,0,1,0,0,0, 0,0,0,1,0,1,1,0,1,2,1,1,1,1,1,1}, 
    {0,0,0,0,0,1,2,1,0,1,1,0,1,1,1,1, 1,1,1,1,0,1,1,0,1,2,1,0,0,0,0,0},
    {1,1,1,1,1,1,2,1,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,1,2,1,1,1,1,1,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,2,1,1,2,1,1,2,1,1,2,1,1,2,1,2, 1,2,1,2,1,1,2,1,1,2,1,1,2,1,2,1},
    {1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
  }
};

uint8_t pacMaze[16][32];

int pacX = 64, pacY = 48; 
int pacDX = 0, pacDY = 0;
int nextPacDX = 0, nextPacDY = 0;

int pacScore = 0;
bool isGameOver = false;
int ghostMouthState = 0;
int currentPacLevel = 0;

struct Ghost {
    int x, y;
    int dx, dy;
    uint16_t color;
    int delayCounter;
};
Ghost ghosts[4];

void pacmanInit(bool fullReset) {
    if (fullReset) {
        currentPacLevel = pacmanStartLevel;
        pacScore = 0;
    }
    
    memcpy(pacMaze, pacMazeInit[currentPacLevel], sizeof(pacMazeInit[currentPacLevel]));
    
    pacX = 16 * 4; pacY = 12 * 4;
    pacDX = 0; pacDY = 0;
    nextPacDX = 0; nextPacDY = 0;
    isGameOver = false;

    ghosts[0] = { 15*4, 8*4, 1, 0, dma_display->color565(255, 0, 0), 0 };     // Blinky
    ghosts[1] = { 16*4, 8*4, -1, 0, dma_display->color565(255, 184, 255), 10 }; // Pinky 
    ghosts[2] = { 15*4, 9*4, 0, -1, dma_display->color565(0, 255, 255), 20 }; // Inky
    ghosts[3] = { 16*4, 9*4, 1, 0, dma_display->color565(255, 184, 81), 30 }; // Clyde
}

bool pacIsWall(int gx, int gy) {
    if (gx < 0 || gx >= 32) return false; 
    if (gy < 0 || gy >= 16) return true;
    return pacMaze[gy][gx] == 1;
}

void pacmanLoop() {
    if (justPressedEsc()) {
        currentState = STATE_GAMES_MENU;
        gamesMenuInit();
        return;
    }

    if (isGameOver) {
        if (justPressedSpace() || justPressedEnter()) {
            pacmanInit(true);
        }
        canvas.fillScreen(0);
        canvas.setTextColor(dma_display->color565(255, 0, 0));
        canvas.setTextSize(1);
        canvas.setCursor(38, 20); canvas.print("GAME OVER");
        canvas.setTextColor(dma_display->color565(255, 255, 255));
        canvas.setCursor(44, 35); canvas.print("SCORE:");
        canvas.setCursor(50, 45); canvas.print(pacScore);
        return;
    }

    // Input
    if (demoMode && !isGameOver) {
        if (pacX % 4 == 0 && pacY % 4 == 0) {
            int gx = pacX / 4;
            int gy = pacY / 4;
            int possibleDX[4] = {0, 0, 1, -1};
            int possibleDY[4] = {1, -1, 0, 0};
            int bestScore = -9999;
            int bestDir = -1;
            
            for (int d=0; d<4; d++) {
                int nx = possibleDX[d];
                int ny = possibleDY[d];
                if (nx == -pacDX && ny == -pacDY && (pacDX!=0 || pacDY!=0)) continue; 
                
                if (!pacIsWall(gx + nx, gy + ny)) {
                    int score = 0;
                    if (pacMaze[gy+ny][gx+nx] == 2) score += 10;
                    
                    int distToGhost = 100;
                    for (int i=0; i<4; i++) {
                        int dx = (ghosts[i].x/4) - (gx+nx);
                        int dy = (ghosts[i].y/4) - (gy+ny);
                        int dist = abs(dx) + abs(dy);
                        if (dist < distToGhost) distToGhost = dist;
                    }
                    if (distToGhost <= 3) score -= 1000;
                    score += random(0, 5);
                    
                    if (score > bestScore) {
                        bestScore = score;
                        bestDir = d;
                    }
                }
            }
            if (bestDir != -1) {
                nextPacDX = possibleDX[bestDir];
                nextPacDY = possibleDY[bestDir];
            } else {
                nextPacDX = -pacDX;
                nextPacDY = -pacDY;
            }
        }
    } else {
        if (inputState.up) { nextPacDX = 0; nextPacDY = -1; }
        else if (inputState.down) { nextPacDX = 0; nextPacDY = 1; }
        else if (inputState.left) { nextPacDX = -1; nextPacDY = 0; }
        else if (inputState.right) { nextPacDX = 1; nextPacDY = 0; }
    }

    // Pacman movement
    if (pacX % 4 == 0 && pacY % 4 == 0) {
        int gx = pacX / 4;
        int gy = pacY / 4;

        if (gx >= 0 && gx < 32 && gy >= 0 && gy < 16 && pacMaze[gy][gx] == 2) {
            pacMaze[gy][gx] = 0;
            pacScore += 10;
        }

        if (!pacIsWall(gx + nextPacDX, gy + nextPacDY)) {
            pacDX = nextPacDX;
            pacDY = nextPacDY;
        }

        if (pacIsWall(gx + pacDX, gy + pacDY)) {
            pacDX = 0;
            pacDY = 0;
        }
    }

    pacX += pacDX;
    pacY += pacDY;

    if (pacX < -4) pacX = 127;
    if (pacX > 128) pacX = 0;

    // Ghosts
    ghostMouthState++;
    for (int i=0; i<4; i++) {
        if (ghosts[i].delayCounter > 0) {
            ghosts[i].delayCounter--;
            continue;
        }

        if (ghosts[i].x % 4 == 0 && ghosts[i].y % 4 == 0) {
            int gx = ghosts[i].x / 4;
            int gy = ghosts[i].y / 4;

            int possibleDX[4] = {0, 0, 1, -1};
            int possibleDY[4] = {1, -1, 0, 0};
            int validDX[4];
            int validDY[4];
            int validCount = 0;

            for (int d=0; d<4; d++) {
                int nx = possibleDX[d];
                int ny = possibleDY[d];
                if (nx == -ghosts[i].dx && ny == -ghosts[i].dy && (ghosts[i].dx!=0 || ghosts[i].dy!=0)) {
                    continue; 
                }
                if (!pacIsWall(gx + nx, gy + ny)) {
                    validDX[validCount] = nx;
                    validDY[validCount] = ny;
                    validCount++;
                }
            }

            if (validCount > 0) {
                int r = random(0, validCount);
                ghosts[i].dx = validDX[r];
                ghosts[i].dy = validDY[r];
            } else {
                ghosts[i].dx *= -1;
                ghosts[i].dy *= -1;
            }
        }
        
        ghosts[i].x += ghosts[i].dx;
        ghosts[i].y += ghosts[i].dy;

        if (ghosts[i].x < -4) ghosts[i].x = 127;
        if (ghosts[i].x > 128) ghosts[i].x = 0;

        if (abs(pacX - ghosts[i].x) <= 2 && abs(pacY - ghosts[i].y) <= 2) {
            isGameOver = true;
        }
    }

    // Checking win
    bool won = true;
    for (int gy=0; gy<16; gy++) {
        for (int gx=0; gx<32; gx++) {
            if (pacMaze[gy][gx] == 2) won = false;
        }
    }
    if (won) {
        currentPacLevel = (currentPacLevel + 1) % 3;
        pacScore += 100;
        pacmanInit(false); 
    }

    canvas.fillScreen(0);

    // Draw Map
    // Change wall colour per level to make it distinct!
    uint16_t colorWall;
    if (currentPacLevel == 0) colorWall = dma_display->color565(0, 0, 200);   // Blue
    else if (currentPacLevel == 1) colorWall = dma_display->color565(0, 180, 0); // Green
    else colorWall = dma_display->color565(150, 0, 150);                      // Purple
    
    uint16_t colorPellet = dma_display->color565(255, 255, 100);

    for (int gy=0; gy<16; gy++) {
        for (int gx=0; gx<32; gx++) {
            if (pacMaze[gy][gx] == 1) {
                canvas.drawRect(gx*4, gy*4, 4, 4, colorWall);
            } else if (pacMaze[gy][gx] == 2) {
                canvas.drawPixel(gx*4 + 1, gy*4 + 1, colorPellet);
                canvas.drawPixel(gx*4 + 2, gy*4 + 1, colorPellet);
                canvas.drawPixel(gx*4 + 1, gy*4 + 2, colorPellet);
                canvas.drawPixel(gx*4 + 2, gy*4 + 2, colorPellet);
            }
        }
    }

    // Draw Pacman
    uint16_t pColor = dma_display->color565(255, 255, 0);
    int px = pacX, py = pacY;
    if ((ghostMouthState / 4) % 2 == 0) {
        canvas.fillCircle(px+1, py+1, 2, pColor);
    } else {
        canvas.fillCircle(px+1, py+1, 2, pColor);
        if (pacDX > 0) canvas.drawPixel(px+3, py+1, 0);       
        else if (pacDX < 0) canvas.drawPixel(px, py+1, 0);   
        else if (pacDY > 0) canvas.drawPixel(px+1, py+3, 0); 
        else if (pacDY < 0) canvas.drawPixel(px+1, py, 0);   
    }

    // Draw ghosts
    for(int i=0; i<4; i++) {
        int gx = ghosts[i].x;
        int gy = ghosts[i].y;
        canvas.fillRect(gx, gy, 4, 4, ghosts[i].color);
        canvas.drawPixel(gx+1, gy+1, 0);
        canvas.drawPixel(gx+3, gy+1, 0);
    }
}
