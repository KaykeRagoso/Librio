#ifndef PLAYER_H
#define PLAYER_H

#include "animation.h"
#include "level.h"

typedef struct Player {
    Rectangle bounds;
    Vector2 velocity;
    float spawnX;
    float spawnY;
    float invulnerableTimer;
    float deathTimer;
    float animationTime;
    int lives;
    int score;
    int coins;
    bool big;
    bool onGround;
    bool facingRight;
    bool alive;
    Animation animation;
} Player;

typedef struct PlayerEvents {
    bool jumped;
    bool hitBlock;
    TileType blockReward;
    int blockColumn;
    int blockRow;
} PlayerEvents;

void PlayerInit(Player *player, float x, float y);
void PlayerUpdate(Player *player, Level *level, float deltaTime,
                  PlayerEvents *events);
void PlayerTakeDamage(Player *player);
void PlayerGrow(Player *player);
void PlayerStompBounce(Player *player);
void PlayerDraw(const Player *player);

#endif
