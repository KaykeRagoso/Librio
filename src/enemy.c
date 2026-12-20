#include "enemy.h"

#include "collision.h"

#include <math.h>

void EnemySystemInit(EnemySystem *system, const Level *level)
{
    *system = (EnemySystem){ 0 };
    for (int i = 0; i < level->spawnCount; i++)
    {
        const LevelSpawn *spawn = &level->spawns[i];
        Enemy *enemy = &system->enemies[system->count++];
        enemy->type = spawn->type;
        enemy->bounds = (Rectangle) {
            spawn->x + 2.0f, spawn->y + 3.0f,
            spawn->type == SPAWN_KOOPA ? 27.0f : 28.0f,
            spawn->type == SPAWN_KOOPA ? 29.0f : 26.0f
        };
        enemy->direction = -1.0f;
        enemy->active = true;
    }
}

static bool HasGroundAhead(const Enemy *enemy, const Level *level)
{
    int column = (int)floorf((enemy->direction > 0.0f
        ? enemy->bounds.x + enemy->bounds.width + 3.0f
        : enemy->bounds.x - 3.0f) / TILE_SIZE);
    int row = (int)floorf((enemy->bounds.y + enemy->bounds.height + 4.0f) /
                          TILE_SIZE);
    return LevelHasSupport(LevelGetTile(level, column, row));
}

void EnemySystemUpdate(EnemySystem *system, const Level *level, float deltaTime)
{
    for (int i = 0; i < system->count; i++)
    {
        Enemy *enemy = &system->enemies[i];
        if (!enemy->active) continue;

        enemy->animationTime += deltaTime;
        if (enemy->dying)
        {
            enemy->stateTimer -= deltaTime;
            if (enemy->stateTimer <= 0.0f) enemy->active = false;
            continue;
        }

        float speed = enemy->type == SPAWN_KOOPA ? 44.0f : 58.0f;
        if (enemy->shell && !enemy->movingShell)
            speed = 0.0f;
        else if (enemy->movingShell)
            speed = 370.0f;

        if (speed > 0.0f && !HasGroundAhead(enemy, level))
            enemy->direction *= -1.0f;

        float velocityX = enemy->direction * speed;
        enemy->bounds.x += velocityX * deltaTime;
        if (CollisionResolveX(&enemy->bounds, &velocityX, level) && speed > 0.0f)
            enemy->direction *= -1.0f;

        enemy->velocityY += 1050.0f * deltaTime;
        enemy->velocityY = fminf(enemy->velocityY, 650.0f);
        float previousY = enemy->bounds.y;
        enemy->bounds.y += enemy->velocityY * deltaTime;
        CollisionResolveY(&enemy->bounds, &enemy->velocityY, level, previousY);

        if (enemy->bounds.y > level->height * TILE_SIZE + 80.0f)
            enemy->active = false;
    }
}

void EnemySystemDraw(const EnemySystem *system)
{
    for (int i = 0; i < system->count; i++)
    {
        const Enemy *enemy = &system->enemies[i];
        if (!enemy->active) continue;

        float x = enemy->bounds.x;
        float y = enemy->bounds.y;
        float width = enemy->bounds.width;
        float height = enemy->bounds.height;
        bool squash = enemy->dying;
        if (squash) height = 9.0f;

        Color body = enemy->type == SPAWN_KOOPA
            ? (Color){ 92, 181, 92, 255 } : (Color){ 186, 98, 56, 255 };
        if (squash) body = (Color){ 232, 116, 87, 255 };

        if (enemy->type == SPAWN_GOOMBA)
        {
            float footShift = sinf(enemy->animationTime * 12.0f) * 2.0f;
            DrawEllipse((int)(x + width/2), (int)(y + height*0.60f),
                        width*0.48f, height*0.38f, body);
            DrawEllipse((int)(x + 6), (int)(y + height - 3),
                        6.0f, squash ? 2.0f : 4.0f + footShift,
                        (Color){ 82, 50, 42, 255 });
            DrawEllipse((int)(x + width - 6), (int)(y + height - 3),
                        6.0f, squash ? 2.0f : 4.0f - footShift,
                        (Color){ 82, 50, 42, 255 });
            if (!squash)
            {
                DrawRectangle((int)(x + 6), (int)(y + 8), 5, 8, RAYWHITE);
                DrawRectangle((int)(x + width - 11), (int)(y + 8), 5, 8, RAYWHITE);
                DrawRectangle((int)(x + 8), (int)(y + 11), 3, 5, BLACK);
                DrawRectangle((int)(x + width - 9), (int)(y + 11), 3, 5, BLACK);
                DrawLine((int)(x + 7), (int)(y + 6), (int)(x + 13),
                         (int)(y + 8), (Color){ 79, 45, 37, 255 });
                DrawLine((int)(x + width - 13), (int)(y + 8),
                         (int)(x + width - 7), (int)(y + 6),
                         (Color){ 79, 45, 37, 255 });
            }
        }
        else
        {
            DrawEllipse((int)(x + width/2), (int)(y + height - 7),
                        10.0f, 6.0f, (Color){ 93, 60, 53, 255 });
            DrawEllipse((int)(x + width/2), (int)(y + height*0.63f),
                        13.0f, 11.0f, body);
            DrawEllipse((int)(x + width/2), (int)(y + height*0.67f),
                        9.0f, 7.0f, enemy->movingShell
                            ? (Color){ 204, 131, 76, 255 }
                            : (Color){ 72, 129, 72, 255 });
            if (!enemy->shell)
            {
                DrawCircle((int)(x + width - 4), (int)(y + 7), 8,
                           (Color){ 152, 202, 107, 255 });
                DrawRectangle((int)(x + width - 6), (int)(y + 5), 3, 5, BLACK);
                DrawRectangle((int)(x + 3), (int)(y + height - 7), 6, 6,
                              (Color){ 244, 194, 125, 255 });
                DrawRectangle((int)(x + width - 9), (int)(y + height - 7),
                              6, 6, (Color){ 244, 194, 125, 255 });
            }
        }

        if (enemy->movingShell)
            DrawLine((int)x - 3, (int)(y + height/2), (int)x + 2,
                     (int)(y + height/2), (Color){ 255, 232, 139, 255 });
    }
}

bool EnemyCanBeStomped(const Enemy *enemy, Rectangle player, float playerVelocityY)
{
    return enemy->active && !enemy->dying && playerVelocityY > 0.0f &&
           player.y + player.height <= enemy->bounds.y + 20.0f &&
           CheckAabb(player, enemy->bounds);
}

int EnemyStomp(Enemy *enemy)
{
    if (!enemy->active || enemy->dying) return 0;

    if (enemy->type == SPAWN_KOOPA && enemy->shell && !enemy->movingShell)
        return 0;

    if (enemy->type == SPAWN_KOOPA && !enemy->shell)
    {
        enemy->shell = true;
        enemy->movingShell = false;
        enemy->bounds.height = 22.0f;
        enemy->bounds.y += 7.0f;
        return 200;
    }

    if (enemy->type == SPAWN_KOOPA && enemy->movingShell)
    {
        enemy->movingShell = false;
        return 100;
    }

    enemy->dying = true;
    enemy->stateTimer = 0.38f;
    return 100;
}

void EnemyKickShell(Enemy *enemy, float direction)
{
    if (enemy->active && enemy->shell && !enemy->movingShell)
    {
        enemy->movingShell = true;
        enemy->direction = direction;
    }
}

bool EnemyIsDangerous(const Enemy *enemy)
{
    return enemy->active && !enemy->dying &&
           (!enemy->shell || enemy->movingShell);
}
