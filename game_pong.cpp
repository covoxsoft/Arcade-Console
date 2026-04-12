#include "game_pong.h"
#include "globals.h"
#include "input.h"
#include "menu.h"
#include <Arduino.h>

float ballX, ballY, ballDX, ballDY;
int playerY, aiY;
int playerScore, aiScore;
bool pongGameOver = false;
unsigned long pongCooldown = 0;

void pongInit() {
    ballX = 64; ballY = 32;
    ballDX = 1.8f; ballDY = 1.0f;
    if (random(0, 2) == 0) ballDX = -ballDX;
    if (random(0, 2) == 0) ballDY = -ballDY;
    
    playerY = 32 - 8;
    aiY = 32 - 8;
    playerScore = 0;
    aiScore = 0;
    pongGameOver = false;
    pongCooldown = millis() + 1000;
}

void pongResetBall() {
    ballX = 64; ballY = 32;
    ballDX = 1.8f; ballDY = (random(5, 15) / 10.0f);
    if (random(0, 2) == 0) ballDX = -ballDX;
    if (random(0, 2) == 0) ballDY = -ballDY;
    pongCooldown = millis() + 1000;
}

void pongLoop() {
    if (justPressedEsc()) {
        currentState = STATE_GAMES_MENU;
        gamesMenuInit();
        return;
    }

    if (pongGameOver) {
        if (justPressedSpace() || justPressedEnter()) {
            pongInit();
        }
        canvas.fillScreen(0);
        canvas.setTextColor(dma_display->color565(255, 0, 0));
        canvas.setTextSize(1);
        canvas.setCursor(38, 20); canvas.print("GAME OVER");
        canvas.setTextColor(dma_display->color565(255, 255, 255));
        canvas.setCursor(32, 35); 
        if (playerScore >= pongPoints) canvas.print("YOU WIN!");
        else canvas.print("AI WINS!");
        return;
    }

    // Input Player
    if (demoMode && !pongGameOver) {
        int trackSpeed = pongDifficulty + 1;
        if (ballDX < 0) {
            float aiCenter = playerY + 8;
            if (aiCenter < ballY - 2) playerY += trackSpeed;
            else if (aiCenter > ballY + 2) playerY -= trackSpeed;
        } else {
            if (pongDifficulty > 0) {
                if (playerY + 8 < 32) playerY++;
                else if (playerY + 8 > 32) playerY--;
            }
        }
    } else {
        static int lastSlider = -1;
        if (inputState.sliderVal != lastSlider) {
            playerY = ((100 - inputState.sliderVal) * (64 - 16)) / 100;
            lastSlider = inputState.sliderVal;
        } else {
            if (inputState.up) playerY -= 2;
            if (inputState.down) playerY += 2;
        }
    }
    
    if (playerY < 0) playerY = 0;
    if (playerY > 64 - 16) playerY = 64 - 16;

    // Input Player 2
    if (pongPlayers == 2) {
        static int p2lastSlider = -1;
        if (inputStates[1].sliderVal != p2lastSlider) {
            aiY = ((100 - inputStates[1].sliderVal) * (64 - 16)) / 100;
            p2lastSlider = inputStates[1].sliderVal;
        } else {
            if (inputStates[1].up) aiY -= 2;
            if (inputStates[1].down) aiY += 2;
        }
        if (aiY < 0) aiY = 0;
        if (aiY > 64 - 16) aiY = 64 - 16;
    }


    if (millis() > pongCooldown) {
        // AI Movement (simple tracking with delay)
        if (pongPlayers == 1) {
            int trackSpeed = pongDifficulty + 1;
            if (ballDX > 0) {
                float aiCenter = aiY + 8;
                if (aiCenter < ballY - 2) aiY += trackSpeed;
                else if (aiCenter > ballY + 2) aiY -= trackSpeed;
            } else {
                if (pongDifficulty > 0) {
                    if (aiY + 8 < 32) aiY++;
                    else if (aiY + 8 > 32) aiY--;
                }
            }
            if (aiY < 0) aiY = 0;
            if (aiY > 64 - 16) aiY = 64 - 16;
        }

        // Ball movement
        ballX += ballDX;
        ballY += ballDY;

        // Wall collisions
        if (ballY <= 0 || ballY >= 62) {
            ballDY = -ballDY;
            ballY += ballDY; // Move out of wall
        }

        // Paddle collisions
        int bX = int(ballX);
        int bY = int(ballY);
        // Player
        if (ballX <= 7.0f && (ballX - ballDX) > 7.0f) {
            if (bY + 2 >= playerY && bY <= playerY + 16) {
                ballDX = abs(ballDX);
                ballDX += 0.2f; // Speed up
                ballDY = ((bY - (playerY + 8)) / 4.0f);
            }
        }
        // AI
        if (ballX >= 118.0f && (ballX - ballDX) < 118.0f) {
            if (bY + 2 >= aiY && bY <= aiY + 16) {
                ballDX = -abs(ballDX);
                ballDX -= 0.2f; // Speed up
                ballDY = ((bY - (aiY + 8)) / 4.0f);
            }
        }

        // Scoring
        if (ballX < 0) {
            aiScore++;
            pongResetBall();
            if (aiScore >= pongPoints) pongGameOver = true;
        } else if (ballX > 128) {
            playerScore++;
            pongResetBall();
            if (playerScore >= pongPoints) pongGameOver = true;
        }
        
        // Cap speed
        if (ballDX > 4.5f) ballDX = 4.5f;
        if (ballDX < -4.5f) ballDX = -4.5f;
    }

    // Drawing
    uint16_t colorWhite = dma_display->color565(255, 255, 255);
    uint16_t colorNet = dma_display->color565(100, 100, 100);
    
    canvas.fillScreen(0);
    
    // Net
    for (int y = 0; y < 64; y += 4) {
        canvas.drawPixel(64, y, colorNet);
        canvas.drawPixel(64, y+1, colorNet);
    }
    
    // Scores
    canvas.setTextSize(1);
    canvas.setTextColor(colorWhite);
    canvas.setCursor(44, 4); canvas.print(playerScore);
    canvas.setCursor(80, 4); canvas.print(aiScore);

    // Paddles
    canvas.fillRect(5, playerY, 2, 16, colorWhite);
    canvas.fillRect(120, aiY, 2, 16, colorWhite);

    // Ball (blinks during cooldown)
    if (millis() > pongCooldown || (millis() / 200) % 2 == 0) {
        canvas.fillRect(int(ballX), int(ballY), 2, 2, colorWhite);
    }
}
