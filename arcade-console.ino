#include "globals.h"
#include "wifi_server.h"
#include "input.h"
#include "menu.h"
#include "settings.h"
#include "game_snake.h"
#include "game_pacman.h"
#include "game_pong.h"
#include "game_puyo.h"
#include "game_warlords.h"
#include "game_tron.h"
#include "game_tanks.h"
#include "game_escape.h"
#include "game_1943.h"
#include "local_qrcode.h"

uint8_t pinR1  = 42, pinG1  = 41, pinB1  = 40;
uint8_t pinR2  = 38, pinG2  = 39, pinB2  = 37;
uint8_t pinA   = 45, pinB   = 36, pinC   = 48, pinD   = 35;
uint8_t pinCLK = 2,  pinLAT = 47, pinOE  = 14;

unsigned long lastTick = 0;

void setup() {
  Serial.begin(115200);
  setCpuFrequencyMhz(240);
  delay(1000);

  HUB75_I2S_CFG mxconfig(256, 32, 1);
  mxconfig.gpio.r1 = pinR1; mxconfig.gpio.g1 = pinG1; mxconfig.gpio.b1 = pinB1;
  mxconfig.gpio.r2 = pinR2; mxconfig.gpio.g2 = pinG2; mxconfig.gpio.b2 = pinB2;
  mxconfig.gpio.a  = pinA;  mxconfig.gpio.b  = pinB;  mxconfig.gpio.c  = pinC; 
  mxconfig.gpio.d  = pinD;  mxconfig.gpio.e  = -1;
  mxconfig.gpio.clk = pinCLK; mxconfig.gpio.lat = pinLAT; mxconfig.gpio.oe = pinOE;

  mxconfig.i2sspeed = HUB75_I2S_CFG::HZ_20M;
  mxconfig.double_buff = false;

  dma_display = new MatrixPanel_I2S_DMA(mxconfig);
  if (!dma_display->begin()) {
    Serial.println("Matrix start mislukt!");
    while(1);
  }

  brightness = 10; 
  dma_display->setBrightness8(brightness);
  dma_display->setLatBlanking(2);

  setupWifiAndServer();

  uint32_t flashSize = ESP.getFlashChipSize();
  uint32_t sketchSize = ESP.getSketchSize();
  uint32_t freeSpace = ESP.getFreeSketchSpace();
  
  Serial.printf("Totale Flash chip grootte: %.2f MB\n", flashSize / (1024.0 * 1024.0));
  Serial.printf("Code (Sketch) gebruikt: %.2f MB\n", sketchSize / (1024.0 * 1024.0));
  Serial.printf("Vrije ruimte voor code: %.2f MB\n", freeSpace / (1024.0 * 1024.0));
  Serial.println();

  menuInit();
}

void loop() {
    handleClient();

    unsigned long currentMillis = millis();
    if (currentMillis - lastTick >= gameInterval) {
        lastTick = currentMillis;
        
        switch (currentState) {
            case STATE_MAIN_MENU: menuLoop(); break;
            case STATE_GAMES_MENU: gamesMenuLoop(); break;
            case STATE_GAME_OPTIONS: gameOptionsLoop(); break;
            case STATE_SETTINGS: settingsLoop(); break;
            case STATE_SPLASH_SCREEN: splashLoop(); break;
            case STATE_COUNTDOWN: countdownLoop(); break;
            case STATE_PLAY_SNAKE: snakeLoop(); break;
            case STATE_PLAY_PACMAN: pacmanLoop(); break;
            case STATE_PLAY_PONG: pongLoop(); break;
            case STATE_PLAY_PUYO: puyoLoop(); break;
            case STATE_PLAY_WARLORDS: warlordsLoop(); break;
            case STATE_PLAY_TRON: tronLoop(); break;
            case STATE_PLAY_TANKS: tanksLoop(); break;
            case STATE_PLAY_ESCAPE: escapeLoop(); break;
            case STATE_PLAY_1943: game1943Loop(); break;
            case STATE_DEMO_COVOX_SPLASH: demoCovoxSplashLoop(); break;
        }
        
        renderToMatrix();
        savePrevInput();

        if (demoMode && currentState >= STATE_PLAY_SNAKE && currentState < STATE_DEMO_COVOX_SPLASH) {
            if (currentMillis - demoTimer > 20000) {
                demoStartNextGame();
            }
        }
    }
    yield();
}
