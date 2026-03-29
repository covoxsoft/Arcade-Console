#include "game_doom.h"
#include "globals.h"
#include "input.h"
#include "menu.h"
#include <math.h>

int playerHP = 100;
int playerAmmo = 50;
bool isShooting = false;
int shootTimer = 0;

float posX = 2.5f, posY = 2.5f;
float dirXD = 1.0f, dirYD = 0.0f;
float planeX = 0.0f, planeY = 0.80f;

float moveSpeed = 0.08f;
float rotSpeed  = 0.045f;

#define MAP_WIDTH 16
#define MAP_HEIGHT 16

int doomWorldMap[MAP_WIDTH][MAP_HEIGHT] = {
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
  {1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,1,0,0,0,2,2,2,0,0,1},
  {1,0,0,0,0,0,0,0,0,0,2,0,2,0,0,1},
  {1,1,0,1,1,1,1,0,0,0,2,0,2,0,0,1},
  {1,0,0,0,0,0,1,0,0,0,2,2,2,0,0,1},
  {1,0,3,3,3,0,1,0,0,0,0,0,0,0,0,1},
  {1,0,3,0,3,0,1,1,1,1,0,1,1,1,1,1},
  {1,0,3,0,3,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,3,3,3,0,0,0,0,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,4,4,4,4,4,0,0,0,0,1},
  {1,1,1,1,1,0,4,0,0,0,4,0,0,0,0,1},
  {1,0,0,0,0,0,4,0,0,0,4,0,0,0,0,1},
  {1,0,0,0,0,0,4,4,0,4,4,0,0,0,0,1},
  {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

void doomInit() {
    playerHP = 100;
    playerAmmo = 50;
    posX = 2.5f; posY = 2.5f;
    dirXD = 1.0f; dirYD = 0.0f;
    planeX = 0.0f; planeY = 0.80f;
    isShooting = false;
    shootTimer = 0;
}

void drawDoomFace(int x, int y, int hp) { 
  uint16_t skin = dma_display->color565(255, 204, 153);
  uint16_t hair = dma_display->color565(100, 60, 20);
  uint16_t black = 0;
  uint16_t red = dma_display->color565(200, 0, 0);

  canvas.fillRect(x, y, 10, 10, black);
  canvas.fillRect(x+1, y+1, 8, 8, skin);
  canvas.fillRect(x+1, y+1, 8, 2, hair);
  canvas.drawPixel(x+1, y+3, hair);
  canvas.drawPixel(x+8, y+3, hair);

  if (hp > 0) {
    canvas.drawFastHLine(x+2, y+4, 2, black);
    canvas.drawFastHLine(x+6, y+4, 2, black);
    if (hp > 60) canvas.drawFastHLine(x+4, y+7, 2, black);
    else {
      canvas.drawFastHLine(x+4, y+8, 2, black);
      canvas.drawPixel(x+2, (hp > 30 ? 6 : 5), red);
    }
  } else {
    canvas.drawFastHLine(x+4, y+8, 2, black);
  }
}

void draw3D() {
  canvas.fillScreen(0);

  int viewPortHeight = 50;
  canvas.fillRect(0, 0, 128, viewPortHeight/2, 0);
  canvas.fillRect(0, viewPortHeight/2, 128, viewPortHeight/2, dma_display->color565(40, 30, 20));

  for(int x = 0; x < 128; x++) {
    float cameraX = 2 * x / 128.0 - 1;
    float rayDirX = dirXD + planeX * cameraX;
    float rayDirY = dirYD + planeY * cameraX;

    int mapX = int(posX);
    int mapY = int(posY);

    float sideDistX, sideDistY;
    float deltaDistX = (rayDirX == 0) ? 1e30 : fabs(1 / rayDirX);
    float deltaDistY = (rayDirY == 0) ? 1e30 : fabs(1 / rayDirY);

    int stepX, stepY, hit = 0, side = 0;

    if (rayDirX < 0) { stepX = -1; sideDistX = (posX - mapX) * deltaDistX; }
    else { stepX = 1; sideDistX = (mapX + 1.0 - posX) * deltaDistX; }

    if (rayDirY < 0) { stepY = -1; sideDistY = (posY - mapY) * deltaDistY; }
    else { stepY = 1; sideDistY = (mapY + 1.0 - posY) * deltaDistY; }

    while (hit == 0) {
      if (sideDistX < sideDistY) { sideDistX += deltaDistX; mapX += stepX; side = 0; }
      else { sideDistY += deltaDistY; mapY += stepY; side = 1; }
      
      if (mapX >= 0 && mapX < MAP_WIDTH && mapY >= 0 && mapY < MAP_HEIGHT) {
         if (doomWorldMap[mapX][mapY] > 0) hit = 1;
      } else {
         hit = 1;
      }
    }

    float perpWallDist = (side == 0) ? (sideDistX - deltaDistX) : (sideDistY - deltaDistY);
    if (perpWallDist <= 0) perpWallDist = 0.01;
    
    int lineHeight = (int)(viewPortHeight / perpWallDist);
    int drawStart = max(0, -lineHeight / 2 + viewPortHeight / 2);
    int drawEnd   = min(viewPortHeight - 1, lineHeight / 2 + viewPortHeight / 2);

    uint16_t color;
    int mapVal = (mapX >= 0 && mapX < MAP_WIDTH && mapY >= 0 && mapY < MAP_HEIGHT) ? doomWorldMap[mapX][mapY] : 1;
    switch(mapVal) {
      case 1: color = dma_display->color565(160, 40, 40); break;
      case 2: color = dma_display->color565(80, 140, 80); break;
      case 3: color = dma_display->color565(150, 150, 160); break;
      case 4: color = dma_display->color565(170, 100, 30); break;
      default: color = dma_display->color565(180, 180, 180); break;
    }
    if (side == 1) color = (color >> 1) & 0x7BEF;

    canvas.drawFastVLine(x, drawStart, drawEnd - drawStart + 1, color);
  }

  // Gun
  int gunX = 60, gunY = 36;
  if (isShooting) {
    gunY += 2;
    canvas.fillCircle(gunX + 4, gunY - 4, 5, dma_display->color565(255, 220, 100));
  }
  uint16_t gunColor = dma_display->color565(200, 200, 200);
  uint16_t gunLight = dma_display->color565(255, 255, 255);
  canvas.fillRect(gunX, gunY, 8, 16, gunColor);
  canvas.fillRect(gunX + 2, gunY, 4, 16, dma_display->color565(100, 100, 100));
  canvas.fillRect(gunX - 4, gunY + 10, 16, 6, gunColor);
  canvas.drawFastVLine(gunX + 1, gunY, 16, gunLight);

  // HUD
  canvas.drawRect(0, 52, 128, 12, dma_display->color565(100, 100, 100));
  canvas.fillRect(1, 53, 126, 10, dma_display->color565(20, 20, 25));

  canvas.setTextSize(1);
  canvas.setTextColor(dma_display->color565(220, 0, 0));
  canvas.setCursor(2, 54); canvas.print("HP:"); canvas.print(playerHP);
  drawDoomFace(59, 53, playerHP);
  canvas.setCursor(75, 54); canvas.print("AMMO:"); canvas.print(playerAmmo);

  if (shootTimer > 0) shootTimer--;
  else isShooting = false;
}

void doomLoop() {
    if (justPressedEsc()) {
        currentState = STATE_GAMES_MENU;
        gamesMenuInit();
        return;
    }

    bool movingForward = inputState.up;
    bool movingBackward = inputState.down;
    bool rotatingLeft = inputState.left;
    bool rotatingRight = inputState.right;

    if (movingForward) {
        if (doomWorldMap[int(posX + dirXD * moveSpeed)][int(posY)] == 0) posX += dirXD * moveSpeed;
        if (doomWorldMap[int(posX)][int(posY + dirYD * moveSpeed)] == 0) posY += dirYD * moveSpeed;
    }
    if (movingBackward) {
        if (doomWorldMap[int(posX - dirXD * moveSpeed)][int(posY)] == 0) posX -= dirXD * moveSpeed;
        if (doomWorldMap[int(posX)][int(posY - dirYD * moveSpeed)] == 0) posY -= dirYD * moveSpeed;
    }

    if (rotatingLeft) {
        float oldDirX = dirXD;
        dirXD = dirXD * cos(-rotSpeed) - dirYD * sin(-rotSpeed);
        dirYD = oldDirX * sin(-rotSpeed) + dirYD * cos(-rotSpeed);
        float oldPlaneX = planeX;
        planeX = planeX * cos(-rotSpeed) - planeY * sin(-rotSpeed);
        planeY = oldPlaneX * sin(-rotSpeed) + planeY * cos(-rotSpeed);
    }
    if (rotatingRight) {
        float oldDirX = dirXD;
        dirXD = dirXD * cos(rotSpeed) - dirYD * sin(rotSpeed);
        dirYD = oldDirX * sin(rotSpeed) + dirYD * cos(rotSpeed);
        float oldPlaneX = planeX;
        planeX = planeX * cos(rotSpeed) - planeY * sin(rotSpeed);
        planeY = oldPlaneX * sin(rotSpeed) + planeY * cos(rotSpeed);
    }
    
    if ((justPressedSpace() || justPressedCtrl()) && playerAmmo > 0 && shootTimer == 0) {
        isShooting = true;
        shootTimer = 3;
        playerAmmo--;
    }

    draw3D();
}
