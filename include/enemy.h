#ifndef ENEMY_H
#define ENEMY_H

#include "animation.h"
#include "level.h"

typedef struct Enemy {
    Rectangle bounds;
    EnemySpawnType type;
    float direction;
    float velocityY;
    float animationTime;
    float stateTimer;
    bool active;
    bool shell;
    bool movingShell;
    bool dying;
} Enemy;

typedef struct EnemySystem {
    Enemy enemies[LEVEL_MAX_ENEMIES];
    int count;
} EnemySystem;

void EnemySystemInit(EnemySystem *system, const Level *level);
void EnemySystemUpdate(EnemySystem *system, const Level *level, float deltaTime);
void EnemySystemDraw(const EnemySystem *system);
bool EnemyCanBeStomped(const Enemy *enemy, Rectangle player, float playerVelocityY);
int EnemyStomp(Enemy *enemy);
void EnemyKickShell(Enemy *enemy, float direction);
bool EnemyIsDangerous(const Enemy *enemy);

#endif
