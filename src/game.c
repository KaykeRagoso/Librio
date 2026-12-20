#include "game.h"

#include "audio.h"
#include "camera.h"
#include "collision.h"
#include "enemy.h"
#include "level.h"
#include "player.h"
#include "ui.h"

#include <math.h>
#include <stdio.h>

typedef enum GameState {
    GAME_MENU,
    GAME_PLAYING,
    GAME_PAUSED,
    GAME_LEVEL_CLEAR,
    GAME_GAME_OVER,
    GAME_VICTORY
} GameState;

typedef struct Mushroom {
    Rectangle bounds;
    float velocityY;
    float direction;
    float popTimer;
    bool active;
} Mushroom;

typedef struct Game {
    GameState state;
    Level level;
    Player player;
    EnemySystem enemies;
    Camera2D camera;
    AudioSystem audio;
    Mushroom mushroom;
    int world;
    int menuSelection;
    float levelTimer;
    float animationTime;
    float damageFlashTimer;
    bool exitRequested;
} Game;

static bool LoadWorld(Game *game, int world, bool preserveStats)
{
    int score = game->player.score;
    int coins = game->player.coins;
    int lives = game->player.lives;
    char levelPath[512];

    if (world < 1 || world > 3)
        return false;

    snprintf(levelPath, sizeof(levelPath), "%sassets/levels/world1-%d.txt",
             GetApplicationDirectory(), world);
    if (!LevelLoad(&game->level, levelPath, world))
        return false;

    game->world = world;
    TraceLog(LOG_INFO, "Loaded %s (%d x %d tiles)", game->level.worldName,
             game->level.width, game->level.height);
    int spawnColumn = 2;
    float spawnY = (float)(game->level.height * TILE_SIZE - 2*TILE_SIZE - 30);
    for (int row = 0; row < game->level.height; row++)
    {
        if (LevelIsSolid(LevelGetTile(&game->level, spawnColumn, row)))
        {
            spawnY = (float)(row*TILE_SIZE - 30);
            break;
        }
    }

    PlayerInit(&game->player, 64.0f, spawnY);
    if (preserveStats)
    {
        game->player.score = score;
        game->player.coins = coins;
        game->player.lives = lives;
    }
    EnemySystemInit(&game->enemies, &game->level);
    game->mushroom = (Mushroom){ 0 };
    game->levelTimer = 300.0f;
    GameCameraInit(&game->camera, 960, 540);
    return true;
}

static void StartGame(Game *game)
{
    game->player.score = 0;
    game->player.coins = 0;
    game->player.lives = 3;
    if (LoadWorld(game, 1, false))
        game->state = GAME_PLAYING;
}

static void ReturnToMenu(Game *game)
{
    game->state = GAME_MENU;
    game->menuSelection = 0;
}

static void AddCoins(Game *game, int amount)
{
    int oldLives = game->player.coins/100;
    game->player.coins += amount;
    game->player.score += amount*200;
    AudioSystemPlay(&game->audio, SOUND_COIN);

    if (game->player.coins/100 > oldLives)
    {
        game->player.lives++;
        AudioSystemPlay(&game->audio, SOUND_POWERUP);
    }
}

static void SpawnMushroom(Game *game, int column, int row)
{
    game->mushroom = (Mushroom) {
        .bounds = {
            (float)(column*TILE_SIZE + 4),
            (float)(row*TILE_SIZE + 5),
            24.0f, 22.0f
        },
        .direction = 1.0f,
        .popTimer = 0.30f,
        .active = true
    };
}

static void UpdateMushroom(Game *game, float deltaTime)
{
    Mushroom *mushroom = &game->mushroom;
    if (!mushroom->active) return;

    if (mushroom->popTimer > 0.0f)
    {
        mushroom->bounds.y -= 100.0f*deltaTime;
        mushroom->popTimer -= deltaTime;
    }
    else
    {
        mushroom->velocityY = fminf(mushroom->velocityY + 1050.0f*deltaTime,
                                    620.0f);
        float velocityX = mushroom->direction*82.0f;
        mushroom->bounds.x += velocityX*deltaTime;
        if (CollisionResolveX(&mushroom->bounds, &velocityX, &game->level))
            mushroom->direction *= -1.0f;

        float previousY = mushroom->bounds.y;
        mushroom->bounds.y += mushroom->velocityY*deltaTime;
        CollisionResolveY(&mushroom->bounds, &mushroom->velocityY,
                          &game->level, previousY);
    }

    if (game->player.alive && CheckAabb(mushroom->bounds, game->player.bounds))
    {
        PlayerGrow(&game->player);
        mushroom->active = false;
        AudioSystemPlay(&game->audio, SOUND_POWERUP);
    }
}

static void DrawMushroom(const Mushroom *mushroom)
{
    if (!mushroom->active) return;

    float x = mushroom->bounds.x;
    float y = mushroom->bounds.y;
    DrawRectangle((int)x + 7, (int)y + 11, 10, 11,
                  (Color){ 245, 227, 188, 255 });
    DrawEllipse((int)x + 12, (int)y + 10, 12, 10,
                (Color){ 218, 91, 91, 255 });
    DrawCircle((int)x + 7, (int)y + 9, 3, RAYWHITE);
    DrawCircle((int)x + 17, (int)y + 7, 3, RAYWHITE);
    DrawRectangle((int)x + 4, (int)y + 20, 16, 3,
                  (Color){ 119, 70, 56, 255 });
}

static void DamagePlayer(Game *game)
{
    int oldLives = game->player.lives;
    bool wasBig = game->player.big;
    bool wasAlive = game->player.alive;
    PlayerTakeDamage(&game->player);

    if (game->player.lives < oldLives)
    {
        game->damageFlashTimer = 0.22f;
        AudioSystemPlay(&game->audio, SOUND_DEATH);
    }
    else if (wasBig && !game->player.big)
    {
        game->damageFlashTimer = 0.22f;
        AudioSystemPlay(&game->audio, SOUND_HURT);
    }
    else if (wasAlive && !game->player.alive)
    {
        game->damageFlashTimer = 0.22f;
        AudioSystemPlay(&game->audio, SOUND_DEATH);
    }
}

static void UpdateEnemyCollisions(Game *game)
{
    Player *player = &game->player;
    if (!player->alive) return;

    for (int i = 0; i < game->enemies.count; i++)
    {
        Enemy *enemy = &game->enemies.enemies[i];
        if (!enemy->active || enemy->dying ||
            !CheckAabb(player->bounds, enemy->bounds))
            continue;

        if (EnemyCanBeStomped(enemy, player->bounds, player->velocity.y))
        {
            int points = EnemyStomp(enemy);
            player->score += points;
            PlayerStompBounce(player);
            AudioSystemPlay(&game->audio, SOUND_STOMP);
            continue;
        }

        if (enemy->shell && !enemy->movingShell)
        {
            if (fabsf(player->velocity.x) > 25.0f)
            {
                EnemyKickShell(enemy, player->facingRight ? 1.0f : -1.0f);
                AudioSystemPlay(&game->audio, SOUND_STOMP);
            }
            continue;
        }

        DamagePlayer(game);
    }

    for (int i = 0; i < game->enemies.count; i++)
    {
        Enemy *shell = &game->enemies.enemies[i];
        if (!shell->active || !shell->movingShell || shell->dying) continue;

        for (int j = 0; j < game->enemies.count; j++)
        {
            Enemy *target = &game->enemies.enemies[j];
            if (i == j || !EnemyIsDangerous(target) ||
                !CheckAabb(shell->bounds, target->bounds))
                continue;

            int points = EnemyStomp(target);
            if (points > 0)
            {
                player->score += points;
                AudioSystemPlay(&game->audio, SOUND_STOMP);
            }
        }
    }
}

static void UpdatePlaying(Game *game, float deltaTime)
{
    if (IsKeyPressed(KEY_ESCAPE))
    {
        game->state = GAME_PAUSED;
        return;
    }

    bool wasBig = game->player.big;
    int oldLives = game->player.lives;
    PlayerEvents events;
    PlayerUpdate(&game->player, &game->level, deltaTime, &events);
    if (events.jumped) AudioSystemPlay(&game->audio, SOUND_JUMP);
    if (events.hitBlock)
    {
        if (events.blockReward == TILE_QUESTION_COIN)
            AddCoins(game, 1);
        else if (events.blockReward == TILE_QUESTION_POWER)
            SpawnMushroom(game, events.blockColumn, events.blockRow);
    }
    if (game->player.lives < oldLives)
    {
        game->damageFlashTimer = 0.22f;
        AudioSystemPlay(&game->audio, SOUND_DEATH);
    }
    else if (wasBig && !game->player.big)
    {
        game->damageFlashTimer = 0.22f;
        AudioSystemPlay(&game->audio, SOUND_HURT);
    }

    int collected = LevelCollectCoins(&game->level, game->player.bounds);
    if (collected > 0) AddCoins(game, collected);

    EnemySystemUpdate(&game->enemies, &game->level, deltaTime);
    UpdateMushroom(game, deltaTime);
    UpdateEnemyCollisions(game);

    if (game->player.alive && LevelTouchesFlag(&game->level, game->player.bounds))
    {
        game->state = GAME_LEVEL_CLEAR;
        AudioSystemPlay(&game->audio, SOUND_LEVEL_CLEAR);
    }

    game->levelTimer -= deltaTime;
    if (game->levelTimer <= 0.0f)
    {
        game->levelTimer = 0.0f;
        DamagePlayer(game);
    }

    if (game->player.lives <= 0)
        game->state = GAME_GAME_OVER;

    GameCameraUpdate(&game->camera, &game->player, &game->level,
                     960, deltaTime);
}

static void UpdateGame(Game *game, float deltaTime)
{
    game->animationTime += deltaTime;
    game->damageFlashTimer = fmaxf(0.0f, game->damageFlashTimer - deltaTime);

    switch (game->state)
    {
        case GAME_MENU:
            if (IsKeyPressed(KEY_ESCAPE))
                game->exitRequested = true;
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) ||
                IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))
                game->menuSelection = (game->menuSelection + 1) % 2;
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) ||
                IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT))
                game->menuSelection = (game->menuSelection + 1) % 2;
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
            {
                if (game->menuSelection == 0) StartGame(game);
                else game->exitRequested = true;
            }
            break;
        case GAME_PLAYING:
            UpdatePlaying(game, deltaTime);
            break;
        case GAME_PAUSED:
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER))
                game->state = GAME_PLAYING;
            else if (IsKeyPressed(KEY_M))
                ReturnToMenu(game);
            break;
        case GAME_LEVEL_CLEAR:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
            {
                if (game->world < 3)
                {
                    if (LoadWorld(game, game->world + 1, true))
                        game->state = GAME_PLAYING;
                }
                else
                {
                    game->state = GAME_VICTORY;
                }
            }
            else if (IsKeyPressed(KEY_M))
                ReturnToMenu(game);
            break;
        case GAME_GAME_OVER:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
                StartGame(game);
            else if (IsKeyPressed(KEY_M) || IsKeyPressed(KEY_ESCAPE))
                ReturnToMenu(game);
            break;
        case GAME_VICTORY:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
                ReturnToMenu(game);
            break;
    }

    bool playMusic = game->state == GAME_MENU || game->state == GAME_PLAYING ||
                     game->state == GAME_LEVEL_CLEAR || game->state == GAME_VICTORY;
    AudioSystemUpdate(&game->audio, playMusic, deltaTime);
}

static void DrawWorldBackground(const Level *level)
{
    int width = LevelPixelWidth(level);
    if (level->theme == 2)
    {
        DrawRectangleGradientV(0, 0, width, 560,
                               (Color){ 19, 24, 50, 255 },
                               (Color){ 52, 48, 77, 255 });
        for (int x = 70; x < width; x += 240)
        {
            DrawTriangle((Vector2){ (float)x, 0 },
                         (Vector2){ (float)(x + 25), 0 },
                         (Vector2){ (float)(x + 12), 72 },
                         (Color){ 83, 82, 108, 255 });
        }
    }
    else if (level->theme == 3)
    {
        DrawRectangleGradientV(0, 0, width, 560,
                               (Color){ 62, 92, 151, 255 },
                               (Color){ 227, 139, 112, 255 });
        for (int x = 0; x < width; x += 360)
        {
            DrawTriangle((Vector2){ (float)x, 460 },
                         (Vector2){ (float)(x + 180), 300 },
                         (Vector2){ (float)(x + 360), 460 },
                         (Color){ 102, 119, 162, 255 });
        }
    }
    else
    {
        DrawRectangleGradientV(0, 0, width, 560,
                               (Color){ 68, 173, 235, 255 },
                               (Color){ 199, 231, 244, 255 });
        for (int x = 80; x < width; x += 500)
        {
            DrawEllipse(x + 170, 449, 200, 104,
                        (Color){ 119, 199, 117, 255 });
            DrawEllipse(x + 170, 461, 150, 73,
                        (Color){ 80, 162, 102, 255 });
            DrawCircle(x + 70, 92, 18, RAYWHITE);
            DrawCircle(x + 94, 85, 24, RAYWHITE);
            DrawCircle(x + 124, 94, 17, RAYWHITE);
            DrawRectangle(x + 70, 91, 54, 18, RAYWHITE);
        }
    }
}

static void DrawPlaying(Game *game)
{
    Color clear = game->level.theme == 2 ? (Color){ 19, 24, 50, 255 } :
                  game->level.theme == 3 ? (Color){ 62, 92, 151, 255 } :
                                           (Color){ 68, 173, 235, 255 };
    ClearBackground(clear);
    BeginMode2D(game->camera);
    DrawWorldBackground(&game->level);
    LevelDraw(&game->level, game->animationTime);
    DrawMushroom(&game->mushroom);
    EnemySystemDraw(&game->enemies);
    PlayerDraw(&game->player);
    EndMode2D();

    if (game->damageFlashTimer > 0.0f)
        DrawRectangle(0, 0, 960, 540,
                      Fade(RED, game->damageFlashTimer*0.55f));
    int timeRemaining = (int)ceilf(game->levelTimer);
    UIDrawHud(&game->player, game->level.worldName, timeRemaining);

    switch (game->state)
    {
        case GAME_PAUSED:
            UIDrawOverlay("PAUSADO", "Pressione ESC ou ENTER para continuar",
                          "M - voltar ao menu principal");
            break;
        case GAME_LEVEL_CLEAR:
            UIDrawOverlay("FASE CONCLUIDA",
                          TextFormat("%s completa!", game->level.worldName),
                          game->world < 3 ? "ENTER - proxima fase   |   M - menu"
                                          : "ENTER - ver resultado final");
            break;
        case GAME_GAME_OVER:
            UIDrawOverlay("FIM DE JOGO", "Suas vidas acabaram",
                          "ENTER - tentar novamente   |   M - menu");
            break;
        default:
            break;
    }
}

void GameRun(void)
{
    const int screenWidth = 960;
    const int screenHeight = 540;
    Game game = { 0 };

    InitWindow(screenWidth, screenHeight, "Librio");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    AudioSystemInit(&game.audio);
    game.state = GAME_MENU;

    while (!WindowShouldClose() && !game.exitRequested)
    {
        float deltaTime = fminf(GetFrameTime(), 0.05f);
        UpdateGame(&game, deltaTime);

        BeginDrawing();
        if (game.state == GAME_MENU)
        {
            UIDrawMenu(game.menuSelection, game.animationTime);
        }
        else if (game.state == GAME_VICTORY)
        {
            ClearBackground((Color){ 21, 43, 61, 255 });
            UIDrawOverlay("LIBRIO COMPLETO",
                          "Voce venceu as tres fases!",
                          "ENTER - voltar ao menu principal");
        }
        else
        {
            DrawPlaying(&game);
        }
        EndDrawing();
    }

    AudioSystemShutdown(&game.audio);
    CloseWindow();
}
