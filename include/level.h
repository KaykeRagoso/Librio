#ifndef LEVEL_H
#define LEVEL_H

#include "raylib.h"

#define TILE_SIZE 32
#define LEVEL_MAX_WIDTH 128
#define LEVEL_MAX_HEIGHT 20
#define LEVEL_MAX_ENEMIES 32

typedef enum TileType {
    TILE_EMPTY,
    TILE_GROUND,
    TILE_BRICK,
    TILE_QUESTION_COIN,
    TILE_QUESTION_POWER,
    TILE_BLOCK_USED,
    TILE_PIPE,
    TILE_PLATFORM,
    TILE_COIN,
    TILE_FLAG
} TileType;

typedef enum EnemySpawnType {
    SPAWN_GOOMBA,
    SPAWN_KOOPA
} EnemySpawnType;

typedef struct LevelSpawn {
    EnemySpawnType type;
    float x;
    float y;
} LevelSpawn;

typedef struct Level {
    TileType tiles[LEVEL_MAX_HEIGHT][LEVEL_MAX_WIDTH];
    int width;
    int height;
    int theme;
    int spawnCount;
    LevelSpawn spawns[LEVEL_MAX_ENEMIES];
    char worldName[16];
} Level;

bool LevelLoad(Level *level, const char *path, int world);
void LevelDraw(const Level *level, float animationTime);
TileType LevelGetTile(const Level *level, int column, int row);
TileType LevelHitQuestion(Level *level, int column, int row);
int LevelCollectCoins(Level *level, Rectangle playerBounds);
bool LevelTouchesFlag(const Level *level, Rectangle bounds);
bool LevelIsSolid(TileType tile);
bool LevelHasSupport(TileType tile);
int LevelPixelWidth(const Level *level);

#endif
