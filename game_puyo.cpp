#include "game_puyo.h"
#include "globals.h"
#include "input.h"
#include "menu.h"
#include <Arduino.h>

uint8_t p1Grid[12][6];
uint8_t aiGrid[12][6];

struct PlayerState {
    int x, y;
    int c1, c2;
    int rot;
    
    int targetX, targetRot; 
    
    enum PuyoState { PS_FALLING, PS_GRAVITY, PS_MATCHING, PS_DEAD } state;
    unsigned long fallTimer;
    unsigned long popTimer;
    int fallSpeed;
    int score;
};

PlayerState p1, aiState;

void puyoInit() {
    memset(p1Grid, 0, sizeof(p1Grid));
    memset(aiGrid, 0, sizeof(aiGrid));
    
    p1.state = PlayerState::PS_MATCHING; p1.score = 0; p1.popTimer = 0;
    aiState.state = PlayerState::PS_MATCHING; aiState.score = 0; aiState.popTimer = 0;
}

bool puyoIsCollision(uint8_t grid[12][6], int xc, int yc, int rot) {
    if (yc >= 12 || xc < 0 || xc >= 6) return true;
    if (yc >= 0 && grid[yc][xc] > 0) return true;
    
    int sx = xc, sy = yc;
    if (rot == 0) sy--;
    else if (rot == 1) sx++;
    else if (rot == 2) sy++;
    else if (rot == 3) sx--;
    
    if (sy >= 12 || sx < 0 || sx >= 6) return true;
    if (sy >= 0 && grid[sy][sx] > 0) return true;
    
    return false;
}

void puyoLockPiece(uint8_t grid[12][6], PlayerState &ps) {
    if (ps.y >= 0) grid[ps.y][ps.x] = ps.c1;
    int sx = ps.x, sy = ps.y;
    if (ps.rot == 0) sy--;
    else if (ps.rot == 1) sx++;
    else if (ps.rot == 2) sy++;
    else if (ps.rot == 3) sx--;
    if (sy >= 0) grid[sy][sx] = ps.c2;
}

bool puyoApplyGravity(uint8_t grid[12][6]) {
    bool moved = false;
    for(int x=0; x<6; x++) {
        for(int y=10; y>=0; y--) { 
            if (grid[y][x] > 0) {
                int ty = y;
                while(ty < 11 && grid[ty+1][x] == 0) {
                    ty++;
                }
                if (ty != y) {
                    grid[ty][x] = grid[y][x];
                    grid[y][x] = 0;
                    moved = true;
                }
            }
        }
    }
    return moved;
}

bool puyoPop(uint8_t grid[12][6], int &score) {
    bool visited[12][6] = {0};
    bool toPop[12][6] = {0};
    bool poppedAny = false;
    int popScore = 0;

    for (int y=0; y<12; y++) {
        for (int x=0; x<6; x++) {
            if (grid[y][x] > 0 && !visited[y][x]) {
                int color = grid[y][x];
                int count = 0;
                int qx[72], qy[72];
                int head=0, tail=0;
                qx[tail]=x; qy[tail]=y; tail++;
                visited[y][x] = true;
                
                int grpX[72], grpY[72];
                
                while(head < tail) {
                    int cx = qx[head], cy = qy[head];
                    grpX[count] = cx; grpY[count] = cy;
                    head++;
                    count++;
                    
                    int dx[] = {0,0,-1,1}, dy[] = {-1,1,0,0};
                    for(int i=0; i<4; i++) {
                        int nx=cx+dx[i], ny=cy+dy[i];
                        if (nx>=0 && nx<6 && ny>=0 && ny<12 && !visited[ny][nx] && grid[ny][nx] == color) {
                            visited[ny][nx] = true;
                            qx[tail]=nx; qy[tail]=ny; tail++;
                        }
                    }
                }
                if (count >= 4) {
                    poppedAny = true;
                    popScore += count * 10;
                    for(int i=0; i<count; i++) toPop[grpY[i]][grpX[i]] = true;
                }
            }
        }
    }
    
    if (poppedAny) {
        for(int y=0; y<12; y++) {
            for(int x=0; x<6; x++) {
                if(toPop[y][x]) grid[y][x] = 0;
            }
        }
        score += popScore;
    }
    return poppedAny;
}

void puyoSpawn(uint8_t grid[12][6], PlayerState &ps) {
    ps.x = 2; ps.y = 0; ps.rot = 0;
    ps.c1 = random(1, 5); ps.c2 = random(1, 5);
    ps.fallSpeed = 500;
    if (puyoIsCollision(grid, ps.x, ps.y, ps.rot)) {
        ps.state = PlayerState::PS_DEAD;
    } else {
        ps.state = PlayerState::PS_FALLING;
        ps.fallTimer = millis() + ps.fallSpeed;
    }
}

void updatePuyoPlayer(uint8_t grid[12][6], PlayerState &ps, bool isAI, int playerIdx = 0) {
    if (ps.state == PlayerState::PS_DEAD) return;

    if (ps.state == PlayerState::PS_GRAVITY) {
        if (millis() > ps.fallTimer) {
            if (!puyoApplyGravity(grid)) {
                ps.state = PlayerState::PS_MATCHING;
                ps.popTimer = millis() + 200;
            } else {
                ps.fallTimer = millis() + 50;
            }
        }
        return;
    }

    if (ps.state == PlayerState::PS_MATCHING) {
        if (millis() > ps.popTimer) {
            if (puyoPop(grid, ps.score)) {
                ps.state = PlayerState::PS_GRAVITY;
                ps.fallTimer = millis() + 200;
            } else {
                puyoSpawn(grid, ps);
                if (isAI && ps.state != PlayerState::PS_DEAD) {
                    int bestY = -1;
                    ps.targetX = 2; ps.targetRot = 0;
                    for (int r=0; r<4; r++) {
                        for (int x=0; x<6; x++) {
                            if (!puyoIsCollision(grid, x, 0, r)) {
                                int ty = 0;
                                while(!puyoIsCollision(grid, x, ty+1, r)) ty++;
                                if (ty > bestY) {
                                    bestY = ty;
                                    ps.targetX = x;
                                    ps.targetRot = r;
                                }
                            }
                        }
                    }
                }
            }
        }
        return;
    }

    if (ps.state == PlayerState::PS_FALLING) {
        if (isAI) {
            if (millis() > ps.popTimer) {
                int aiSpeed = 250 - puyoDifficulty * 80;
                ps.popTimer = millis() + aiSpeed;
                if (ps.rot != ps.targetRot) {
                    if (!puyoIsCollision(grid, ps.x, ps.y, (ps.rot+1)%4)) ps.rot = (ps.rot+1)%4;
                } else if (ps.x < ps.targetX) {
                    if (!puyoIsCollision(grid, ps.x+1, ps.y, ps.rot)) ps.x++;
                } else if (ps.x > ps.targetX) {
                    if (!puyoIsCollision(grid, ps.x-1, ps.y, ps.rot)) ps.x--;
                } else {
                    ps.fallSpeed = 50; // fast drop
                }
            }
        } else {
            if (justPressedLeft(playerIdx) && !puyoIsCollision(grid, ps.x-1, ps.y, ps.rot)) ps.x--;
            if (justPressedRight(playerIdx) && !puyoIsCollision(grid, ps.x+1, ps.y, ps.rot)) ps.x++;
            if (justPressedSpace(playerIdx) || justPressedEnter(playerIdx)) {
                if (!puyoIsCollision(grid, ps.x, ps.y, (ps.rot+1)%4)) ps.rot = (ps.rot+1)%4;
            }
            if (inputStates[playerIdx].down) ps.fallSpeed = 50;
            else ps.fallSpeed = 500;
        }

        if (millis() > ps.fallTimer) {
            if (puyoIsCollision(grid, ps.x, ps.y+1, ps.rot)) {
                puyoLockPiece(grid, ps);
                ps.state = PlayerState::PS_GRAVITY;
                ps.fallTimer = millis();
            } else {
                ps.y++;
                ps.fallTimer = millis() + ps.fallSpeed;
            }
        }
    }
}

void puyoDrawBoard(uint8_t grid[12][6], PlayerState &ps, int offsetX, int offsetY) {
    uint16_t colors[5] = { 0, 
        dma_display->color565(255, 0, 0),    // Red
        dma_display->color565(0, 255, 0),    // Green
        dma_display->color565(0, 100, 255),  // Blue
        dma_display->color565(255, 255, 0)   // Yellow
    };

    canvas.drawRect(offsetX - 1, offsetY - 1, 6*5 + 2, 12*5 + 2, dma_display->color565(100, 100, 100));

    for(int y=0; y<12; y++) {
        for(int x=0; x<6; x++) {
            if (grid[y][x] > 0) {
                canvas.fillCircle(offsetX + x*5 + 2, offsetY + y*5 + 2, 2, colors[grid[y][x]]);
            }
        }
    }

    if (ps.state == PlayerState::PS_FALLING) {
        canvas.fillCircle(offsetX + ps.x*5 + 2, offsetY + ps.y*5 + 2, 2, colors[ps.c1]);
        int sx = ps.x, sy = ps.y;
        if (ps.rot == 0) sy--;
        else if (ps.rot == 1) sx++;
        else if (ps.rot == 2) sy++;
        else if (ps.rot == 3) sx--;
        
        if (sy >= 0) {
            canvas.fillCircle(offsetX + sx*5 + 2, offsetY + sy*5 + 2, 2, colors[ps.c2]);
        }
    }
}

void puyoLoop() {
    if (justPressedEsc(0)) {
        currentState = STATE_GAMES_MENU;
        gamesMenuInit();
        return;
    }

    if (p1.state == PlayerState::PS_DEAD || aiState.state == PlayerState::PS_DEAD) {
        if (justPressedSpace() || justPressedEnter()) {
            puyoInit();
            return;
        }
        canvas.fillScreen(0);
        canvas.setTextColor(dma_display->color565(255, 0, 0), 0);
        canvas.setCursor(38, 20); canvas.print("GAME OVER");
        
        canvas.setTextColor(dma_display->color565(0, 200, 255), 0);
        canvas.setCursor(20, 35); canvas.print("P1:  "); canvas.print(p1.score);
        
        canvas.setTextColor(dma_display->color565(255, 100, 100), 0);
        canvas.setCursor(20, 45); canvas.print("CPU: "); canvas.print(aiState.score);
        return;
    }

    updatePuyoPlayer(p1Grid, p1, demoMode, 0);
    updatePuyoPlayer(aiGrid, aiState, demoMode || (puyoPlayers == 1), 1);

    canvas.fillScreen(0);
    puyoDrawBoard(p1Grid, p1, 6, 2);
    puyoDrawBoard(aiGrid, aiState, 92, 2);
    
    // Middle section
    canvas.setTextColor(dma_display->color565(150, 150, 150), 0);
    canvas.setCursor(58, 6); canvas.print("VS");

    if (puyoPlayers == 1) {
        // CPU opponent sprite (Bean Machine style)
        uint16_t cpuCol = dma_display->color565(200, 100, 50);
        uint16_t eyeCol = dma_display->color565(0, 0, 0);
        canvas.fillCircle(64, 25, 6, cpuCol);
        canvas.drawPixel(62, 23, eyeCol);
        canvas.drawPixel(66, 23, eyeCol);
        canvas.drawLine(61, 21, 63, 22, eyeCol); // eyebrow
        canvas.drawLine(67, 21, 65, 22, eyeCol); // eyebrow
        canvas.drawLine(62, 28, 66, 28, eyeCol); // mouth
    } else {
        canvas.setCursor(58, 25); canvas.print("P2");
    }
    
    // Scores
    canvas.setTextColor(dma_display->color565(0, 200, 255), 0);
    canvas.setCursor(44, 42); canvas.print("P1");
    canvas.setCursor(44, 52); canvas.print(p1.score);
    
    canvas.setTextColor(dma_display->color565(255, 100, 100), 0);
    canvas.setCursor(70, 42); 
    if(puyoPlayers == 1) canvas.print("CPU"); else canvas.print("P2");
    canvas.setCursor(70, 52); canvas.print(aiState.score);
}
