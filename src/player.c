#include "player.h"

#include "animation.h"
#include "collision.h"

#include <math.h>
#include "raymath.h"

static float Approach(float value, float target, float amount)
{
    if (value < target) return fminf(value + amount, target);
    if (value > target) return fmaxf(value - amount, target);
    return target;
}

void PlayerInit(Player *player, float x, float y)
{
    *player = (Player){ 0 };
    player->bounds = (Rectangle){ x, y, 24.0f, 30.0f };
    player->spawnX = x;
    player->spawnY = y;
    player->lives = 3;
    player->alive = true;
    player->facingRight = true;
    AnimationInit(&player->animation, 1, 0.12f);
}

void PlayerUpdate(Player *player, Level *level, float deltaTime,
                  PlayerEvents *events)
{
    *events = (PlayerEvents){ 0 };

    if (!player->alive)
    {
        player->deathTimer -= deltaTime;
        player->velocity.y += 980.0f*deltaTime;
        player->bounds.x += player->velocity.x*deltaTime;
        player->bounds.y += player->velocity.y*deltaTime;
        if (player->deathTimer <= 0.0f && player->lives > 0)
        {
            player->alive = true;
            player->bounds.x = player->spawnX;
            player->bounds.y = player->spawnY;
            player->velocity = (Vector2){ 0 };
            player->invulnerableTimer = 1.4f;
        }
        return;
    }

    player->invulnerableTimer = fmaxf(0.0f, player->invulnerableTimer - deltaTime);
    player->animationTime += deltaTime;

    int direction = 0;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) direction--;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) direction++;

    const float acceleration = 1150.0f;
    const float maxSpeed = 230.0f;
    const float friction = 1450.0f;

    if (direction != 0)
    {
        player->velocity.x += (float)direction * acceleration * deltaTime;
        player->velocity.x = Clamp(player->velocity.x, -maxSpeed, maxSpeed);
        player->facingRight = direction > 0;
    }
    else
    {
        player->velocity.x = Approach(player->velocity.x, 0.0f,
                                      friction * deltaTime);
    }

    if (player->onGround && (IsKeyPressed(KEY_SPACE) ||
                             IsKeyPressed(KEY_W) ||
                             IsKeyPressed(KEY_UP)))
    {
        player->velocity.y = -430.0f;
        player->onGround = false;
        events->jumped = true;
    }

    if (!IsKeyDown(KEY_SPACE) && player->velocity.y < -100.0f)
        player->velocity.y += 1500.0f * deltaTime;

    player->velocity.y += 1120.0f * deltaTime;
    player->velocity.y = fminf(player->velocity.y, 680.0f);

    player->bounds.x += player->velocity.x * deltaTime;
    CollisionResolveX(&player->bounds, &player->velocity.x, level);

    float previousY = player->bounds.y;
    float previousVelocityY = player->velocity.y;
    player->bounds.y += player->velocity.y * deltaTime;
    bool hitVerticalSurface = CollisionResolveY(&player->bounds, &player->velocity.y,
                                                level, previousY);
    player->onGround = hitVerticalSurface && previousVelocityY > 0.0f;

    if (hitVerticalSurface && previousVelocityY < 0.0f)
    {
        int column = (int)floorf((player->bounds.x + player->bounds.width*0.5f) /
                                 TILE_SIZE);
        int row = (int)floorf((player->bounds.y - 0.1f) / TILE_SIZE);
        TileType reward = LevelHitQuestion(level, column, row);
        if (reward != TILE_EMPTY)
        {
            events->hitBlock = true;
            events->blockReward = reward;
            events->blockColumn = column;
            events->blockRow = row;
        }
    }

    if (player->bounds.y > level->height * TILE_SIZE + 96)
        PlayerTakeDamage(player);

    AnimationState state = player->alive ? ANIMATION_IDLE : ANIMATION_DEAD;
    int frames = 1;
    if (player->invulnerableTimer > 0.0f && player->alive)
    {
        state = ANIMATION_HURT;
        frames = 2;
    }
    else if (!player->onGround)
    {
        state = ANIMATION_JUMP;
        frames = 2;
    }
    else if (fabsf(player->velocity.x) > 20.0f)
    {
        state = ANIMATION_WALK;
        frames = 4;
    }
    AnimationSet(&player->animation, state, frames);
    AnimationUpdate(&player->animation, deltaTime);
}

void PlayerTakeDamage(Player *player)
{
    if (!player->alive || player->invulnerableTimer > 0.0f) return;

    if (player->big)
    {
        player->bounds.y += player->bounds.height - 30.0f;
        player->bounds.height = 30.0f;
        player->big = false;
        player->invulnerableTimer = 1.6f;
        player->velocity.x = player->facingRight ? -190.0f : 190.0f;
        player->velocity.y = -270.0f;
        AnimationSet(&player->animation, ANIMATION_HURT, 2);
        return;
    }

    player->lives--;
    player->alive = false;
    player->deathTimer = 1.0f;
    player->velocity.x = player->facingRight ? -140.0f : 140.0f;
    player->velocity.y = -360.0f;
    AnimationSet(&player->animation, ANIMATION_DEAD, 2);
}

void PlayerGrow(Player *player)
{
    if (player->big)
    {
        player->lives++;
        player->score += 1000;
        return;
    }

    player->bounds.y -= 24.0f;
    player->bounds.height = 54.0f;
    player->big = true;
    player->score += 1000;
}

void PlayerStompBounce(Player *player)
{
    player->velocity.y = -340.0f;
    player->onGround = false;
}

void PlayerDraw(const Player *player)
{
    if (!player->alive)
    {
        float spin = (1.0f - player->deathTimer)*270.0f;
        Rectangle body = {
            player->bounds.x, player->bounds.y,
            player->bounds.width, player->bounds.height
        };
        DrawCircleV((Vector2){ player->bounds.x + player->bounds.width/2.0f,
                               player->bounds.y + player->bounds.height/2.0f },
                    17.0f, Fade((Color){ 255, 112, 82, 255 }, 0.35f));
        DrawRectanglePro(body, (Vector2){ body.width/2.0f, body.height/2.0f },
                         spin, (Color){ 241, 150, 100, 255 });
        return;
    }
    if (player->invulnerableTimer > 0.0f &&
        ((int)(player->invulnerableTimer * 14.0f) % 2) == 0)
        return;

    float x = player->bounds.x;
    float y = player->bounds.y;
    float width = player->bounds.width;
    float height = player->bounds.height;
    float bob = player->onGround && player->animation.state == ANIMATION_WALK
                    ? sinf(player->animationTime * 17.0f) * 2.0f : 0.0f;
    int eyeX = player->facingRight ? (int)(x + width - 8) : (int)(x + 3);
    int footOffset = player->animation.state == ANIMATION_WALK &&
                     player->animation.frame % 2 == 0 ? 3 : 0;
    Color coat = player->big ? (Color){ 74, 173, 219, 255 } :
                               (Color){ 67, 144, 196, 255 };
    Color cap = player->big ? (Color){ 240, 108, 78, 255 } :
                              (Color){ 238, 145, 73, 255 };

    DrawRectangle((int)x + 2, (int)(y + height - 8 + bob),
                  (int)(width/2) - footOffset, 8, (Color){ 71, 54, 72, 255 });
    DrawRectangle((int)(x + width/2), (int)(y + height - 8 - bob),
                  (int)(width/2) + footOffset, 8, (Color){ 71, 54, 72, 255 });
    DrawRectangle((int)x + 1, (int)(y + height*0.48f + bob),
                  (int)width - 2, (int)(height*0.34f), coat);
    if (player->animation.state == ANIMATION_JUMP)
    {
        DrawRectangle((int)x - 3, (int)(y + height*0.45f + bob), 7, 5, cap);
        DrawRectangle((int)(x + width - 4),
                      (int)(y + height*0.45f + bob), 7, 5, cap);
    }
    else
    {
        int armSwing = player->animation.state == ANIMATION_WALK
                           ? (player->animation.frame % 2 == 0 ? 3 : -2) : 0;
        DrawRectangle((int)x - 2, (int)(y + height*0.55f + bob + armSwing),
                      5, 9, cap);
        DrawRectangle((int)(x + width - 3),
                      (int)(y + height*0.55f + bob - armSwing),
                      5, 9, cap);
    }
    DrawRectangle((int)x + 2, (int)(y + 3 + bob),
                  (int)width - 4, (int)(height*0.44f),
                  (Color){ 246, 190, 133, 255 });
    DrawRectangle((int)x, (int)(y + 2 + bob), (int)width, 8, cap);
    DrawRectangle((int)x + (player->facingRight ? 7 : 0),
                  (int)(y - 1 + bob), (int)width - 7, 5, cap);
    DrawRectangle(eyeX, (int)(y + height*0.27f + bob), 3, 5,
                  (Color){ 38, 42, 63, 255 });
    DrawRectangle((int)x + 1, (int)(y + height*0.47f + bob),
                  (int)width - 2, 4, (Color){ 253, 231, 173, 255 });
}
