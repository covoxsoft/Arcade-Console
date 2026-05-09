#include "menu.h"
#include "globals.h"
#include "input.h"
#include "game_snake.h"
#include "game_pacman.h"
#include "game_pong.h"
#include "game_puyo.h"
#include "game_warlords.h"
#include "game_tron.h"
#include "game_tanks.h"
#include "game_escape.h"
#include "game_1943.h"
#include "settings.h"
#include "wifi_server.h"
#include "local_qrcode.h"
#include <Arduino.h>
#include <math.h>

int menuSelection = 0;
int gamesMenuSelection = 0;

void drawMenuBackground() {
    static int frameCount = 0;
    frameCount++;
    
    canvas.fillScreen(0);
    
    uint16_t gridColor, borderColor, borderBg;
    
    int pulse = 200 + sin(frameCount * menuPulseSpeed) * 55;

    if (menuTheme == 0) { // NEON
        gridColor = dma_display->color565(0, 20, 50);
        borderColor = dma_display->color565(0, pulse / 2, pulse);
        borderBg = dma_display->color565(0, 30, 80);
    } else if (menuTheme == 1) { // CYBER
        gridColor = dma_display->color565(40, 0, 50);
        borderColor = dma_display->color565(pulse, 0, pulse / 2);
        borderBg = dma_display->color565(80, 0, 60);
    } else if (menuTheme == 2) { // MATRIX
        gridColor = dma_display->color565(0, 30, 0);
        borderColor = dma_display->color565(0, pulse, 0);
        borderBg = dma_display->color565(0, 60, 0);
    } else { // SUNSET
        gridColor = dma_display->color565(40, 20, 0);
        borderColor = dma_display->color565(pulse, pulse / 2, 0);
        borderBg = dma_display->color565(80, 40, 0);
    }
    
    int offset = (frameCount / menuScrollDivider) % 16;
    
    for (int x = -16; x < 128; x += 16) {
        canvas.drawFastVLine(x + offset, 0, 64, gridColor);
    }
    for (int y = -16; y < 64; y += 16) {
        canvas.drawFastHLine(0, y + offset, 128, gridColor);
    }

    // Animated borders
    canvas.drawRect(0, 0, 128, 64, borderColor);
    canvas.drawRect(1, 1, 126, 62, borderBg);
}

void drawMenuTitle(const char* title, int x, int y, int divY) {
    uint16_t shadowCol, primaryCol, divCol;
    if (menuTheme == 0) { // NEON
        shadowCol = dma_display->color565(50, 0, 50);
        primaryCol = dma_display->color565(255, 100, 255);
        divCol = dma_display->color565(100, 0, 100);
    } else if (menuTheme == 1) { // CYBER
        shadowCol = dma_display->color565(50, 0, 20);
        primaryCol = dma_display->color565(255, 50, 100);
        divCol = dma_display->color565(150, 0, 50);
    } else if (menuTheme == 2) { // MATRIX
        shadowCol = dma_display->color565(0, 50, 0);
        primaryCol = dma_display->color565(50, 255, 50);
        divCol = dma_display->color565(0, 150, 0);
    } else { // SUNSET
        shadowCol = dma_display->color565(50, 20, 0);
        primaryCol = dma_display->color565(255, 200, 50);
        divCol = dma_display->color565(150, 50, 0);
    }
    
    canvas.setTextSize(1);
    canvas.setTextColor(shadowCol);
    canvas.setCursor(x + 1, y + 1); canvas.print(title);
    canvas.setTextColor(primaryCol);
    canvas.setCursor(x, y); canvas.print(title);
    
    if (divY > 0) {
        // Only draw divider if divY > 0
        canvas.drawFastHLine(10, divY, 108, divCol);
    }
}

void drawCursorRight(int x, int y, uint16_t color) {
    canvas.fillTriangle(x, y, x - 5, y - 3, x - 5, y + 3, color);
}

void drawCursorLeft(int x, int y, uint16_t color) {
    canvas.fillTriangle(x, y, x + 5, y - 3, x + 5, y + 3, color);
}

void menuInit() {
    menuSelection = 0;
}

void menuLoop() {
    if (autoRepeatDown()) { menuSelection++; }
    if (autoRepeatUp()) { menuSelection--; }
    if (menuSelection < 0) menuSelection = 0;
    if (menuSelection > 1) menuSelection = 1;

    if (justPressedEnter() || justPressedSpace()) {
        if (menuSelection == 0) {
            currentState = STATE_GAMES_MENU;
            gamesMenuInit();
        } else {
            currentState = STATE_SETTINGS;
            settingsInit();
        }
        return;
    }

    drawMenuBackground();
    
    drawMenuTitle("MAIN MENU", 37, 8, 20);

    uint16_t colorActive = dma_display->color565(0, 255, 100);
    uint16_t colorInactive = dma_display->color565(100, 100, 100);

    // Option 0: GAMES
    if (menuSelection == 0) canvas.setTextColor(colorActive);
    else canvas.setTextColor(colorInactive);
    canvas.setCursor(49, 30); canvas.print("GAMES");
    if (menuSelection == 0) {
        drawCursorRight(42, 33, colorActive);
        drawCursorLeft(84, 33, colorActive);
    }

    // Option 1: SETTINGS
    if (menuSelection == 1) canvas.setTextColor(colorActive);
    else canvas.setTextColor(colorInactive);
    canvas.setCursor(40, 46); canvas.print("SETTINGS");
    if (menuSelection == 1) {
        drawCursorRight(33, 49, colorActive);
        drawCursorLeft(93, 49, colorActive);
    }
}

void gamesMenuInit() {
    gamesMenuSelection = 0;
}

void gamesMenuLoop() {
    if (autoRepeatDown()) { gamesMenuSelection++; }
    if (autoRepeatUp()) { gamesMenuSelection--; }
    if (gamesMenuSelection < 0) gamesMenuSelection = 0;
    if (gamesMenuSelection > 8) gamesMenuSelection = 8;
    
    if (justPressedEsc()) {
        currentState = STATE_MAIN_MENU;
        menuInit();
        return;
    }

    if (justPressedEnter() || justPressedSpace()) {
        currentState = STATE_GAME_OPTIONS;
        gameOptionsInit(gamesMenuSelection);
        return;
    }

    static float visualScrollY = 0;
    visualScrollY += (gamesMenuSelection * 18 - visualScrollY) * 0.25f;
    int scrollOffset = (int)visualScrollY;

    drawMenuBackground();

    canvas.setTextSize(1);

    uint16_t colorActive = dma_display->color565(255, 200, 0);
    uint16_t colorInactive = dma_display->color565(80, 80, 80);

    const char* games[9] = { "SNAKE", "PACMAN", "PONG", "PUYO", "WARLORDS", "TRON", "TANKS", "ESCAPE", "1943" };
    
    // Draw Game List
    // Setup clipping by not drawing out of bounds manually (since fillScreen isn't full clear inside loop)
    for (int i=0; i<9; i++) {
        int y = 28 + i * 18 - scrollOffset;
        if (y < 16 || y > 58) continue; // Basic clipping
        
        if (gamesMenuSelection == i) canvas.setTextColor(colorActive);
        else canvas.setTextColor(colorInactive);
        
        int textWidth = strlen(games[i]) * 6 - 1; 
        int px = 64 - textWidth / 2;
        
        // Draw selection box for active item
        if (gamesMenuSelection == i) {
             canvas.fillRoundRect(px - 14, y - 4, textWidth + 28, 15, 3, dma_display->color565(50, 40, 0));
             canvas.drawRoundRect(px - 14, y - 4, textWidth + 28, 15, 3, dma_display->color565(150, 100, 0));
             drawCursorRight(px - 6, y + 3, colorActive);
             drawCursorLeft(px + textWidth + 5, y + 3, colorActive);
        }
        
        canvas.setCursor(px, y);
        canvas.print(games[i]);
    }

    // Top Header Cover
    uint16_t hdrCol = (menuTheme == 2) ? dma_display->color565(0, 20, 0) : dma_display->color565(0, 0, 20);
    canvas.fillRect(2, 2, 124, 15, hdrCol);
    
    drawMenuTitle("GAME LIST", 40, 5, 17);
}

// --------------------------------------------------------------------------
// OPTIONS MENU
// --------------------------------------------------------------------------

int optionsSelection = 0;
int selectedGameForOptions = 0;

void gameOptionsInit(int gameIndex) {
    selectedGameForOptions = gameIndex;
    optionsSelection = 0;
}

void gameOptionsLoop() {
    int numOptions = 0;
    if (selectedGameForOptions == 0) numOptions = 3; // Snake
    else if (selectedGameForOptions == 1) numOptions = 2; // Pacman
    else if (selectedGameForOptions == 2) numOptions = 4; // Pong
    else if (selectedGameForOptions == 3) numOptions = 3; // Puyo
    else if (selectedGameForOptions == 4) numOptions = 4; // Warlords
    else if (selectedGameForOptions == 5) numOptions = 4; // Tron
    else if (selectedGameForOptions == 6) numOptions = 3; // Tanks
    else if (selectedGameForOptions == 7) numOptions = 2; // Escape
    else if (selectedGameForOptions == 8) numOptions = 1; // 1943

    if (autoRepeatDown()) optionsSelection++;
    if (autoRepeatUp()) optionsSelection--;
    if (optionsSelection < 0) optionsSelection = 0;
    if (optionsSelection >= numOptions) optionsSelection = numOptions - 1;

    if (justPressedEsc()) {
        currentState = STATE_GAMES_MENU;
        gamesMenuInit();
        return;
    }

    if (autoRepeatLeft()) {
        if (selectedGameForOptions == 0) {
            if (optionsSelection == 0) { snakeSpeed--; if(snakeSpeed<0) snakeSpeed=0; }
            if (optionsSelection == 1) { snakePlayers--; if(snakePlayers<1) snakePlayers=1; }
        }
        else if (selectedGameForOptions == 1 && optionsSelection == 0) { pacmanStartLevel--; if(pacmanStartLevel<0) pacmanStartLevel=0; }
        else if (selectedGameForOptions == 2) {
            if (optionsSelection == 0) { pongDifficulty--; if(pongDifficulty<0) pongDifficulty=0; }
            if (optionsSelection == 1) { pongPoints--; if(pongPoints<3) pongPoints=3; }
            if (optionsSelection == 2) { pongPlayers--; if(pongPlayers<1) pongPlayers=1; }
        }
        else if (selectedGameForOptions == 3) {
            if (optionsSelection == 0) { puyoDifficulty--; if(puyoDifficulty<0) puyoDifficulty=0; }
            if (optionsSelection == 1) { puyoPlayers--; if(puyoPlayers<1) puyoPlayers=1; }
        }
        else if (selectedGameForOptions == 4) {
            if (optionsSelection == 0) { warlordsDifficulty--; if(warlordsDifficulty<0) warlordsDifficulty=0; }
            if (optionsSelection == 1) { warlordsPlayers--; if(warlordsPlayers<1) warlordsPlayers=1; }
            if (optionsSelection == 2) { warlordsPowerups--; if(warlordsPowerups<0) warlordsPowerups=0; }
        }
        else if (selectedGameForOptions == 5) {
            if (optionsSelection == 0) { tronSpeed--; if(tronSpeed<0) tronSpeed=0; }
            if (optionsSelection == 1) { tronTrailMode--; if(tronTrailMode<0) tronTrailMode=0; }
            if (optionsSelection == 2) { tronPlayers--; if(tronPlayers<1) tronPlayers=1; }
        }
        else if (selectedGameForOptions == 6) {
            if (optionsSelection == 0) { tanksDifficulty--; if(tanksDifficulty<0) tanksDifficulty=0; }
            if (optionsSelection == 1) { tanksPlayers--; if(tanksPlayers<1) tanksPlayers=1; }
        }
        else if (selectedGameForOptions == 7) {
            if (optionsSelection == 0) { escapePlayers--; if(escapePlayers<1) escapePlayers=1; }
        }
        else if (selectedGameForOptions == 8) {
            if (optionsSelection == 0) { game1943Players--; if(game1943Players<1) game1943Players=1; }
        }
    }
    
    if (autoRepeatRight()) {
        if (selectedGameForOptions == 0) {
            if (optionsSelection == 0) { snakeSpeed++; if(snakeSpeed>2) snakeSpeed=2; }
            if (optionsSelection == 1) { snakePlayers++; if(snakePlayers>4) snakePlayers=4; }
        }
        else if (selectedGameForOptions == 1 && optionsSelection == 0) { pacmanStartLevel++; if(pacmanStartLevel>2) pacmanStartLevel=2; }
        else if (selectedGameForOptions == 2) {
            if (optionsSelection == 0) { pongDifficulty++; if(pongDifficulty>2) pongDifficulty=2; }
            if (optionsSelection == 1) { pongPoints++; if(pongPoints>15) pongPoints=15; }
            if (optionsSelection == 2) { pongPlayers++; if(pongPlayers>2) pongPlayers=2; }
        }
        else if (selectedGameForOptions == 3) {
            if (optionsSelection == 0) { puyoDifficulty++; if(puyoDifficulty>2) puyoDifficulty=2; }
            if (optionsSelection == 1) { puyoPlayers++; if(puyoPlayers>2) puyoPlayers=2; }
        }
        else if (selectedGameForOptions == 4) {
            if (optionsSelection == 0) { warlordsDifficulty++; if(warlordsDifficulty>2) warlordsDifficulty=2; }
            if (optionsSelection == 1) { warlordsPlayers++; if(warlordsPlayers>4) warlordsPlayers=4; }
        }
        else if (selectedGameForOptions == 5) {
            if (optionsSelection == 0) { tronSpeed++; if(tronSpeed>2) tronSpeed=2; }
            if (optionsSelection == 1) { tronTrailMode++; if(tronTrailMode>1) tronTrailMode=1; }
            if (optionsSelection == 2) { tronPlayers++; if(tronPlayers>4) tronPlayers=4; }
        }
        else if (selectedGameForOptions == 6) {
            if (optionsSelection == 0) { tanksDifficulty++; if(tanksDifficulty>2) tanksDifficulty=2; }
            if (optionsSelection == 1) { tanksPlayers++; if(tanksPlayers>4) tanksPlayers=4; }
        }
        else if (selectedGameForOptions == 7) {
            if (optionsSelection == 0) { escapePlayers++; if(escapePlayers>4) escapePlayers=4; }
        }
        else if (selectedGameForOptions == 8) {
            if (optionsSelection == 0) { game1943Players++; if(game1943Players>4) game1943Players=4; }
        }
    }

    if (justPressedSpace() || justPressedEnter()) {
        if (optionsSelection == numOptions - 1) {
            int pCount = 1;
            if (selectedGameForOptions == 0) pCount = snakePlayers;
            else if (selectedGameForOptions == 2) pCount = pongPlayers;
            else if (selectedGameForOptions == 3) pCount = puyoPlayers;
            else if (selectedGameForOptions == 4) pCount = warlordsPlayers;
            else if (selectedGameForOptions == 5) pCount = tronPlayers;
            else if (selectedGameForOptions == 6) pCount = tanksPlayers;
            else if (selectedGameForOptions == 7) pCount = escapePlayers;
            else if (selectedGameForOptions == 8) pCount = game1943Players;

            splashInit(selectedGameForOptions, pCount);
            return;
        }
    }

    drawMenuBackground();
    
    drawMenuTitle("OPTIONS", 43, 5, 16);

    const char* speeds[3] = {"SLOW", "NORMAL", "FAST"};
    const char* diffs[3] = {"EASY", "NORMAL", "HARD"};
    const char* levels[3] = {"1", "2", "3"};
    const char* trailModes[2] = {"LONG", "FAST"};

    auto drawOpt = [&](int idx, int y, const char* label, const char* val) {
        if (optionsSelection == idx) {
            canvas.fillRoundRect(8, y - 2, 112, 11, 2, dma_display->color565(0, 30, 30));
            canvas.setTextColor(dma_display->color565(0, 255, 255));
        } else {
            canvas.setTextColor(dma_display->color565(100, 100, 100));
        }
        
        if (optionsSelection == idx) drawCursorRight(14, y + 2, dma_display->color565(0, 255, 255));
        canvas.setCursor(18, y); canvas.print(label);
        canvas.setCursor(62, y); canvas.print(":");
        canvas.setCursor(72, y); canvas.print(val);
        if (optionsSelection == idx) drawCursorLeft(112, y + 2, dma_display->color565(0, 255, 255));
    };

    char plr[3];
    if (selectedGameForOptions == 0) {
        drawOpt(0, 20, "SPEED", speeds[snakeSpeed]);
        sprintf(plr, "%d", snakePlayers); drawOpt(1, 33, "PLAYERS", plr);
    } else if (selectedGameForOptions == 1) {
        drawOpt(0, 26, "LEVEL", levels[pacmanStartLevel]);
    } else if (selectedGameForOptions == 2) {
        drawOpt(0, 18, "AI LVL", diffs[pongDifficulty]);
        char pts[3]; sprintf(pts, "%d", pongPoints); drawOpt(1, 28, "POINTS", pts);
        sprintf(plr, "%d", pongPlayers); drawOpt(2, 38, "PLAYERS", plr);
    } else if (selectedGameForOptions == 3) {
        drawOpt(0, 20, "AI LVL", diffs[puyoDifficulty]);
        sprintf(plr, "%d", puyoPlayers); drawOpt(1, 33, "PLAYERS", plr);
    } else if (selectedGameForOptions == 4) {
        drawOpt(0, 18, "AI LVL", diffs[warlordsDifficulty]);
        sprintf(plr, "%d", warlordsPlayers); drawOpt(1, 28, "PLAYERS", plr);
        drawOpt(2, 38, "POWERUPS", warlordsPowerups ? "ON" : "OFF");
    } else if (selectedGameForOptions == 5) {
        drawOpt(0, 18, "SPEED", speeds[tronSpeed]);
        drawOpt(1, 28, "TRAIL", trailModes[tronTrailMode]);
        sprintf(plr, "%d", tronPlayers); drawOpt(2, 38, "PLAYERS", plr);
    } else if (selectedGameForOptions == 6) {
        drawOpt(0, 20, "AI LVL", diffs[tanksDifficulty]);
        sprintf(plr, "%d", tanksPlayers); drawOpt(1, 33, "PLAYERS", plr);
    } else if (selectedGameForOptions == 7) {
        sprintf(plr, "%d", escapePlayers); drawOpt(0, 26, "PLAYERS", plr);
    } else if (selectedGameForOptions == 8) {
        sprintf(plr, "%d", game1943Players); drawOpt(0, 26, "PLAYERS", plr);
    }

    int startY = (numOptions == 2) ? 46 : ((numOptions == 3) ? 48 : 50);
    if (optionsSelection == numOptions - 1) {
        canvas.fillRoundRect(40, startY - 3, 48, 13, 2, dma_display->color565(30, 30, 0));
        canvas.setTextColor(dma_display->color565(255, 255, 0));
    } else {
        canvas.setTextColor(dma_display->color565(100, 100, 100));
    }
    
    int startX = 49;
    if (optionsSelection == numOptions - 1) {
            drawCursorRight(startX - 5, startY + 3, dma_display->color565(255, 255, 0));
            drawCursorLeft(startX + 34, startY + 3, dma_display->color565(255, 255, 0));
    }
    canvas.setCursor(startX, startY); canvas.print("START");
}

int splashSelectedGame = 0;
int splashTotalPlayers = 1;

void splashInit(int selectedGame, int players) {
    splashSelectedGame = selectedGame;
    splashTotalPlayers = players;
    currentState = STATE_SPLASH_SCREEN;
}

void splashLoop() {
    if (justPressedEsc()) {
        demoMode = false;
        currentState = STATE_GAMES_MENU;
        gamesMenuInit();
        return;
    }

    if (!demoMode && (justPressedEnter() || justPressedSpace())) {
        startCountdown(splashSelectedGame, splashTotalPlayers);
        return;
    }

    canvas.fillScreen(0);
    canvas.setTextSize(1);
    
    const char* titles[] = {"SNAKE", "PACMAN", "PONG", "PUYO", "WARLORDS", "TRON", "TANKS", "ESCAPE", "1943"};
    int px = 64 - (strlen(titles[splashSelectedGame]) * 6) / 2;
    drawMenuTitle(titles[splashSelectedGame], px, 5, 15);

    if (demoMode) {
        canvas.setTextColor(dma_display->color565(200, 200, 200));
        canvas.setCursor(38, 30); canvas.print("DEMO");
        canvas.setCursor(38, 42); canvas.print("PLAY");

        if (millis() - demoTimer > 2000) {
            demoTimer = millis(); // reset for play duration
            startCountdown(splashSelectedGame, splashTotalPlayers);
            return;
        }
    } else {
        canvas.setTextColor(dma_display->color565(200, 200, 200));
        if (splashSelectedGame == 0) { // Snake
        canvas.setCursor(5, 20); canvas.print("Move: D-PAD");
        canvas.setCursor(5, 30); canvas.print("Eat dots, grow big.");
        canvas.setCursor(5, 40); canvas.print("Don't hit walls,");
        canvas.setCursor(5, 50); canvas.print("yourself, or others!");
    } else if (splashSelectedGame == 1) { // Pacman
        canvas.setCursor(5, 20); canvas.print("Move: D-PAD");
        canvas.setCursor(5, 30); canvas.print("Eat yellow dots.");
        canvas.setCursor(5, 40); canvas.print("Avoid the ghosts!");
    } else if (splashSelectedGame == 2) { // Pong
        canvas.setCursor(5, 20); canvas.print("Move: UP / DOWN");
        canvas.setCursor(5, 30); canvas.print("Deflect the ball");
        canvas.setCursor(5, 40); canvas.print("past opponent");
        canvas.setCursor(5, 50); canvas.print("to score points!");
    } else if (splashSelectedGame == 3) { // Puyo
        canvas.setCursor(5, 20); canvas.print("L/R: Move | UP: Rot");
        canvas.setCursor(5, 30); canvas.print("Match 4 colors to");
        canvas.setCursor(5, 40); canvas.print("clear. Send attacks");
        canvas.setCursor(5, 50); canvas.print("to opponents!");
    } else if (splashSelectedGame == 4) { // Warlords
        canvas.setCursor(5, 20); canvas.print("Move: D-PAD");
        canvas.setCursor(5, 30); canvas.print("Protect your king.");
        canvas.setCursor(5, 40); canvas.print("Catch & throw ball");
        canvas.setCursor(5, 50); canvas.print("to brake walls!");
    } else if (splashSelectedGame == 5) { // Tron
        canvas.setCursor(5, 20); canvas.print("Move: D-PAD");
        canvas.setCursor(5, 30); canvas.print("Leave deadly trail.");
        canvas.setCursor(5, 40); canvas.print("Force others to");
        canvas.setCursor(5, 50); canvas.print("crash into walls!");
    } else if (splashSelectedGame == 6) { // Tanks
        canvas.setCursor(5, 20); canvas.print("Move: PAD | Fire: A");
        canvas.setCursor(5, 30); canvas.print("Shoot opponents.");
        canvas.setCursor(5, 40); canvas.print("Bullets bounce");
        canvas.setCursor(5, 50); canvas.print("against walls once!");
    } else if (splashSelectedGame == 7) { // Escape
        canvas.setCursor(2, 20); canvas.print("Warden: L/R | Fire:A");
        canvas.setCursor(2, 28); canvas.print("Gas:B | Net:X");
        canvas.setCursor(2, 40); canvas.print("Prisoner: PAD | Move");
        canvas.setCursor(2, 48); canvas.print("Block: A (cd:20s)");
    } else if (splashSelectedGame == 8) { // 1943
        canvas.setCursor(5, 20); canvas.print("Move: D-PAD");
        canvas.setCursor(5, 30); canvas.print("Fire: A / B");
        canvas.setCursor(5, 40); canvas.print("Shoot enemies,");
        canvas.setCursor(5, 50); canvas.print("defeat bosses!");
    }

    if (!demoMode) {
        static int blink = 0; blink++;
        if (blink % 20 < 10) {
            canvas.setTextColor(dma_display->color565(255, 255, 0));
            canvas.setCursor(33, 56); canvas.print("PRESS START");
        }
    }
    } // End of else block
}

int countdownSelectedGame = 0;
int countdownTotalPlayers = 1;
unsigned long countdownStartMillis = 0;

void startCountdown(int selectedGame, int players) {
    if (players <= 1) {
        if (selectedGame == 0) { gameInterval = (snakeSpeed == 0) ? 90 : ((snakeSpeed == 1) ? 50 : 30); currentState = STATE_PLAY_SNAKE; snakeInit(); }
        else if (selectedGame == 1) { gameInterval = 40; currentState = STATE_PLAY_PACMAN; pacmanInit(true); }
        else if (selectedGame == 2) { gameInterval = (pongDifficulty == 0) ? 40 : ((pongDifficulty == 1) ? 35 : 25); currentState = STATE_PLAY_PONG; pongInit(); }
        else if (selectedGame == 3) { gameInterval = 40; currentState = STATE_PLAY_PUYO; puyoInit(); }
        else if (selectedGame == 4) { gameInterval = 40; currentState = STATE_PLAY_WARLORDS; warlordsInit(); }
        else if (selectedGame == 5) { gameInterval = (tronSpeed == 0) ? 60 : ((tronSpeed == 1) ? 40 : 25); currentState = STATE_PLAY_TRON; tronInit(); }
        else if (selectedGame == 6) { gameInterval = 40; currentState = STATE_PLAY_TANKS; tanksInit(); }
        else if (selectedGame == 7) { gameInterval = 40; currentState = STATE_PLAY_ESCAPE; escapeInit(); }
        else if (selectedGame == 8) { gameInterval = 30; currentState = STATE_PLAY_1943; game1943Init(); }
        return;
    }
    
    countdownSelectedGame = selectedGame;
    countdownTotalPlayers = players;
    countdownStartMillis = millis();
    currentState = STATE_COUNTDOWN;
    gameInterval = 40; 
}

void countdownLoop() {
    unsigned long elapsed = millis() - countdownStartMillis;
    if (elapsed > 4000) {
        if (countdownSelectedGame == 0) { gameInterval = (snakeSpeed == 0) ? 90 : ((snakeSpeed == 1) ? 50 : 30); currentState = STATE_PLAY_SNAKE; snakeInit(); }
        else if (countdownSelectedGame == 1) { gameInterval = 40; currentState = STATE_PLAY_PACMAN; pacmanInit(true); }
        else if (countdownSelectedGame == 2) { gameInterval = (pongDifficulty == 0) ? 40 : ((pongDifficulty == 1) ? 35 : 25); currentState = STATE_PLAY_PONG; pongInit(); }
        else if (countdownSelectedGame == 3) { gameInterval = 40; currentState = STATE_PLAY_PUYO; puyoInit(); }
        else if (countdownSelectedGame == 4) { gameInterval = 40; currentState = STATE_PLAY_WARLORDS; warlordsInit(); }
        else if (countdownSelectedGame == 5) { gameInterval = (tronSpeed == 0) ? 60 : ((tronSpeed == 1) ? 40 : 25); currentState = STATE_PLAY_TRON; tronInit(); }
        else if (countdownSelectedGame == 6) { gameInterval = 40; currentState = STATE_PLAY_TANKS; tanksInit(); }
        if (countdownSelectedGame == 7) { gameInterval = 40; currentState = STATE_PLAY_ESCAPE; escapeInit(); }
        if (countdownSelectedGame == 8) { gameInterval = 30; currentState = STATE_PLAY_1943; game1943Init(); }
        if (demoMode) demoTimer = millis(); 
        return;
    }

    canvas.fillScreen(0);
    int secondsLeft = 3 - (elapsed / 1000);
    
    canvas.setTextSize(1);
    uint16_t cols[4] = {
        dma_display->color565(0, 255, 255),
        dma_display->color565(255, 0, 0),
        dma_display->color565(0, 255, 0),
        dma_display->color565(255, 0, 255)
    };
    
    if (countdownSelectedGame == 0 || countdownSelectedGame == 3 || countdownSelectedGame == 4) { // Snake, Puyo, Warlords
        cols[0] = dma_display->color565(0, 255, 0); 
        cols[1] = dma_display->color565(255, 128, 0); 
        cols[2] = dma_display->color565(0, 100, 255); 
        cols[3] = dma_display->color565(255, 0, 255); 
    } else if (countdownSelectedGame == 5) { // Tron
        cols[0] = dma_display->color565(0, 255, 255);
        cols[1] = dma_display->color565(255, 128, 0);
        cols[2] = dma_display->color565(0, 255, 0);
        cols[3] = dma_display->color565(255, 0, 255);
    } else if (countdownSelectedGame == 6) { // Tanks
        cols[0] = dma_display->color565(0, 200, 255);
        cols[1] = dma_display->color565(255, 100, 100);
        cols[2] = dma_display->color565(0, 255, 0);
        cols[3] = dma_display->color565(255, 0, 255);
    } else if (countdownSelectedGame == 7) { // Escape
        cols[0] = dma_display->color565(255, 255, 255);
        cols[1] = dma_display->color565(0, 255, 0);
        cols[2] = dma_display->color565(0, 100, 255);
        cols[3] = dma_display->color565(255, 0, 255);
    } else if (countdownSelectedGame == 8) { // 1943
        cols[0] = dma_display->color565(0, 255, 255);
        cols[1] = dma_display->color565(255, 0, 0);
        cols[2] = dma_display->color565(0, 255, 0);
        cols[3] = dma_display->color565(255, 0, 255);
    } else if (countdownSelectedGame == 2) { // Pong
        cols[0] = dma_display->color565(255, 255, 255);
        cols[1] = dma_display->color565(255, 255, 255);
        cols[2] = dma_display->color565(255, 255, 255);
        cols[3] = dma_display->color565(255, 255, 255);
    }
    
    int spread = 128 / countdownTotalPlayers;
    for(int i=0; i<countdownTotalPlayers; i++) {
        canvas.setTextColor(cols[i]);
        int px = i*spread + (spread/2) - 5; 
        canvas.setCursor(px, 16);
        canvas.print("P"); canvas.print(i+1);
    }
    
    if(secondsLeft > 0) {
        canvas.setTextColor(dma_display->color565(255, 255, 255));
        canvas.setTextSize(2);
        canvas.setCursor(58, 36);
        canvas.print(secondsLeft);
        canvas.setTextSize(1);
    } else {
        canvas.setTextColor(dma_display->color565(0, 255, 0));
        canvas.setTextSize(2);
        canvas.setCursor(34, 36);
        canvas.print("START");
        canvas.setTextSize(1);
    }
}

void demoStartNextGame() {
    int randomAction = random(0, 11);
    if (randomAction >= 9) {
        demoTimer = millis();
        currentState = STATE_DEMO_COVOX_SPLASH;
        return;
    }

    int randomGame = randomAction; // 0 to 7
    int players = 1;
    if (randomGame == 0 || randomGame == 4 || randomGame == 5 || randomGame == 6 || randomGame == 7 || randomGame == 8) {
        players = 4;
    } else if (randomGame == 2 || randomGame == 3) {
        players = 2;
    } else {
        players = 1;
    }
    demoTimer = millis();
    splashInit(randomGame, players);
}

void drawDemoQRCode() {
    canvas.setTextSize(1);
    canvas.setTextColor(dma_display->color565(0, 255, 255));
    int len = wifiIP.length();
    canvas.setCursor(64 - (len*3), 2); // moved up slightly
    canvas.print(wifiIP);

    String url = "http://" + wifiIP;
    QRCode qrcode;
    uint8_t qrcodeData[qrcode_getBufferSize(3)];
    qrcode_initText(&qrcode, qrcodeData, 3, 0, url.c_str());
    
    int scale = 2;
    int scaledSize = qrcode.size * scale;
    int offsetX = 64 - scaledSize / 2;
    int offsetY = 36 - scaledSize / 2;
    
    // draw subtle background to prevent bloom
    canvas.fillRect(offsetX - 2, offsetY - 2, scaledSize + 4, scaledSize + 4, dma_display->color565(180, 180, 180));
    
    for (int y = 0; y < qrcode.size; y++) {
        for (int x = 0; x < qrcode.size; x++) {
            if (qrcode_getModule(&qrcode, x, y)) {
                canvas.fillRect(offsetX + x * scale, offsetY + y * scale, scale, scale, dma_display->color565(0, 0, 0));
            }
        }
    }
}

void demoCovoxSplashLoop() {
    canvas.fillScreen(0);
    drawMenuBackground();
    
    unsigned long elapsed = millis() - demoTimer;
    
    if (elapsed < 3000) {
        canvas.setTextSize(2);
        canvas.setTextColor(dma_display->color565(176, 38, 255)); 
        canvas.setCursor(34, 16); canvas.print("COVOX");
        
        canvas.setTextColor(dma_display->color565(0, 255, 255)); 
        canvas.setTextSize(1);
        canvas.setCursor(46, 36); canvas.print("ARCADE");
    } else if (elapsed < 8000) {
        drawDemoQRCode();
    } else {
        demoStartNextGame();
    }
    
    if (justPressedEsc(0) || justPressedEsc(1) || justPressedEsc(2) || justPressedEsc(3)) {
        demoMode = false;
        currentState = STATE_MAIN_MENU;
        menuInit();
    }
}
