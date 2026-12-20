#ifndef CAMERA_H
#define CAMERA_H

#include "level.h"
#include "player.h"

void GameCameraInit(Camera2D *camera, int screenWidth, int screenHeight);
void GameCameraUpdate(Camera2D *camera, const Player *player, const Level *level,
                      int screenWidth, float deltaTime);

#endif
