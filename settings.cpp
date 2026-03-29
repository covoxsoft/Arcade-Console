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
    if (settingsSelection > 1) settingsSelection = 1;

    if (justPressedEsc() || justPressedSpace() || justPressedEnter()) {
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
        }
    }
    
    if (justPressedRight()) {
        if (settingsSelection == 0) {
            if (brightness < 50) brightness += 5;
            dma_display->setBrightness8(brightness);
        } else if (settingsSelection == 1) {
            menuTheme++;
            if (menuTheme > 3) menuTheme = 0;
        }
    }

    drawMenuBackground();

    drawMenuTitle("SETTINGS", 41, 6, 16);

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
    drawOpt(0, 25, "BRIGHTNESS", brStr);

    const char* themes[4] = {"NEON", "CYBER", "MATRIX", "SUNSET"};
    drawOpt(1, 40, "THEME", themes[menuTheme]);
}
