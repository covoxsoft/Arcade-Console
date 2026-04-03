#include "input.h"
#include <Arduino.h>


InputState inputStates[4] = {};
InputState prevInputStates[4] = {};

void savePrevInput() {
    for (int i = 0; i < 4; i++) {
        prevInputStates[i] = inputStates[i];
    }
}

bool justPressedUp(int p) { return inputStates[p].up && !prevInputStates[p].up; }
bool justPressedDown(int p) { return inputStates[p].down && !prevInputStates[p].down; }
bool justPressedLeft(int p) { return inputStates[p].left && !prevInputStates[p].left; }
bool justPressedRight(int p) { return inputStates[p].right && !prevInputStates[p].right; }
bool justPressedSpace(int p) { return inputStates[p].space && !prevInputStates[p].space; }
bool justPressedEnter(int p) { return inputStates[p].enter && !prevInputStates[p].enter; }
bool justPressedCtrl(int p) { return inputStates[p].ctrl && !prevInputStates[p].ctrl; }
bool justPressedEsc(int p) { return inputStates[p].esc && !prevInputStates[p].esc; }

bool autoRepeatUp(int p) {
    static unsigned long pressStart[4] = {0};
    static unsigned long lastTick[4] = {0};
    if (justPressedUp(p)) {
        pressStart[p] = millis();
        lastTick[p] = millis();
        return true;
    }
    if (inputStates[p].up && !justPressedUp(p)) {
        if (millis() - pressStart[p] > 400) {
            if (millis() - lastTick[p] > 100) {
                lastTick[p] = millis();
                return true;
            }
        }
    } else { pressStart[p] = 0; }
    return false;
}

bool autoRepeatDown(int p) {
    static unsigned long pressStart[4] = {0};
    static unsigned long lastTick[4] = {0};
    if (justPressedDown(p)) {
        pressStart[p] = millis();
        lastTick[p] = millis();
        return true;
    }
    if (inputStates[p].down && !justPressedDown(p)) {
        if (millis() - pressStart[p] > 400) {
            if (millis() - lastTick[p] > 100) {
                lastTick[p] = millis();
                return true;
            }
        }
    } else { pressStart[p] = 0; }
    return false;
}

bool autoRepeatLeft(int p) {
    static unsigned long pressStart[4] = {0};
    static unsigned long lastTick[4] = {0};
    if (justPressedLeft(p)) {
        pressStart[p] = millis();
        lastTick[p] = millis();
        return true;
    }
    if (inputStates[p].left && !justPressedLeft(p)) {
        if (millis() - pressStart[p] > 400) {
            if (millis() - lastTick[p] > 100) {
                lastTick[p] = millis();
                return true;
            }
        }
    } else { pressStart[p] = 0; }
    return false;
}

bool autoRepeatRight(int p) {
    static unsigned long pressStart[4] = {0};
    static unsigned long lastTick[4] = {0};
    if (justPressedRight(p)) {
        pressStart[p] = millis();
        lastTick[p] = millis();
        return true;
    }
    if (inputStates[p].right && !justPressedRight(p)) {
        if (millis() - pressStart[p] > 400) {
            if (millis() - lastTick[p] > 100) {
                lastTick[p] = millis();
                return true;
            }
        }
    } else { pressStart[p] = 0; }
    return false;
}
