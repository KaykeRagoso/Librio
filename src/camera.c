#include "camera.h"

#include <math.h>
#include "raymath.h"

void GameCameraInit(Camera2D *camera, int screenWidth, int screenHeight)
{
    *camera = (Camera2D){ 0 };
    camera->offset = (Vector2){ screenWidth/2.0f, screenHeight/2.0f };
    camera->target = camera->offset;
    camera->rotation = 0.0f;
    camera->zoom = 1.0f;
}

void GameCameraUpdate(Camera2D *camera, const Player *player, const Level *level,
                      int screenWidth, float deltaTime)
{
    float targetX = player->bounds.x + player->bounds.width/2.0f;
    float smooth = fminf(1.0f, deltaTime * 6.0f);
    camera->target.x += (targetX - camera->target.x) * smooth;

    float mapWidth = (float)LevelPixelWidth(level);
    float halfScreen = screenWidth/2.0f;
    if (mapWidth <= (float)screenWidth)
    {
        camera->target.x = mapWidth/2.0f;
    }
    else
    {
        camera->target.x = Clamp(camera->target.x, halfScreen,
                                 mapWidth - halfScreen);
    }
}
