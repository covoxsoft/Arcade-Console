#include "settings.h"
#include "globals.h"
#include "input.h"
#include "menu.h"
#include <Arduino.h>

int settingsSelection = 0;

void settingsInit() {
    settingsSelection = 0;
}

void settingsLoop() {
    if (justPressedDown()) settingsSelection++;
    if (justPressedUp()) settingsSelection--;
    if (settingsSelection < 0) settingsSelection = 0;
    
    if (settingsSelection > 3) settingsSelection = 3; 

    if (justPressedEnter() || justPressedSpace()) {
        if (settingsSelection == 3) {
            demoMode = true;
            demoTimer = millis();
            currentState = STATE_DEMO_COVOX_SPLASH;
            return;
        } else {
            currentState = STATE_MAIN_MENU;
            menuInit();
            return;
        }
    }

    if (justPressedEsc()) {
        currentState = STATE_MAIN_MENU;
        menuInit();
        return;
    }

    if (justPressedLeft()) {
        if (settingsSelection == 0) {
            if (brightness > 5) brightness -= 5;
            dma_display->setBrightness8(brightness);
        } else if (settingsSelection == 1) {
            menuTheme--;
            if (menuTheme < 0) menuTheme = 3;
        } else if (settingsSelection == 2) {
            menuAnimSpeed--;
            if (menuAnimSpeed < 0) menuAnimSpeed = 0;
            
            // Pas de physics aan op basis van de gekozen snelheid
            if (menuAnimSpeed == 0) { menuPulseSpeed = 0.01f; menuScrollDivider = 10; } // SLOW
            else if (menuAnimSpeed == 1) { menuPulseSpeed = 0.03f; menuScrollDivider = 5; } // NORMAL
            else if (menuAnimSpeed == 2) { menuPulseSpeed = 0.1f; menuScrollDivider = 2; }  // FAST
        }
    }
    
    if (justPressedRight()) {
        if (settingsSelection == 0) {
            if (brightness < 50) brightness += 5;
            dma_display->setBrightness8(brightness);
        } else if (settingsSelection == 1) {
            menuTheme++;
            if (menuTheme > 3) menuTheme = 0;
        } else if (settingsSelection == 2) {
            menuAnimSpeed++;
            if (menuAnimSpeed > 2) menuAnimSpeed = 2;

            // Pas de physics aan op basis van de gekozen snelheid
            if (menuAnimSpeed == 0) { menuPulseSpeed = 0.01f; menuScrollDivider = 10; } // SLOW
            else if (menuAnimSpeed == 1) { menuPulseSpeed = 0.03f; menuScrollDivider = 5; } // NORMAL
            else if (menuAnimSpeed == 2) { menuPulseSpeed = 0.1f; menuScrollDivider = 2; }  // FAST
        }
    }

    drawMenuBackground();

    // De titel en list-items iets omhoog geschoven zodat alles mooi op 64px past
    drawMenuTitle("SETTINGS", 41, 4, 14);

    auto drawOpt = [&](int idx, int y, const char* label, const char* val) {
        if (settingsSelection == idx) {
            canvas.fillRoundRect(3, y - 3, 122, 13, 2, dma_display->color565(0, 30, 30));
            canvas.setTextColor(dma_display->color565(0, 255, 255));
        } else {
            canvas.setTextColor(dma_display->color565(100, 100, 100));
        }
        
        if (settingsSelection == idx) drawCursorRight(8, y + 3, dma_display->color565(0, 255, 255));
        canvas.setCursor(15, y); canvas.print(label);
        canvas.setCursor(77, y); canvas.print(":");
        canvas.setCursor(85, y); canvas.print(val);
        if (settingsSelection == idx) drawCursorLeft(120, y + 3, dma_display->color565(0, 255, 255));
    };

    char brStr[4];
    sprintf(brStr, "%d", brightness);
    
    drawOpt(0, 18, "BRIGHTNESS", brStr);

    const char* themes[4] = {"NEON", "CYBER", "MATRIX", "SUNSET"};
    drawOpt(1, 30, "THEME", themes[menuTheme]);

    const char* speeds[3] = {"SLOW", "NORMAL", "FAST"};
    drawOpt(2, 42, "BG SPEED", speeds[menuAnimSpeed]);

    drawOpt(3, 54, "DEMO MODE", "START");
}