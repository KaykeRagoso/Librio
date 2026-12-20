#include "collision.h"
#include "level.h"

#include <assert.h>
#include <stdio.h>

static void TestMaps(void)
{
    const char *paths[] = {
        "assets/levels/world1-1.txt",
        "assets/levels/world1-2.txt",
        "assets/levels/world1-3.txt"
    };
    const int expectedWidths[] = { 80, 72, 76 };

    for (int world = 1; world <= 3; world++)
    {
        Level level;
        assert(LevelLoad(&level, paths[world - 1], world));
        assert(level.width == expectedWidths[world - 1]);
        assert(level.height >= 15);
        assert(level.spawnCount > 0);

        int flags = 0;
        int coins = 0;
        int platforms = 0;
        int questions = 0;
        for (int row = 0; row < level.height; row++)
        {
            for (int column = 0; column < level.width; column++)
            {
                TileType tile = LevelGetTile(&level, column, row);
                if (tile == TILE_FLAG) flags++;
                if (tile == TILE_COIN) coins++;
                if (tile == TILE_PLATFORM) platforms++;
                if (tile == TILE_QUESTION_COIN || tile == TILE_QUESTION_POWER)
                    questions++;
            }
        }

        assert(flags == 1);
        assert(!LevelIsSolid(LevelGetTile(&level, 2, level.height - 3)));
        assert(LevelIsSolid(LevelGetTile(&level, 2, level.height - 2)));
        for (int i = 0; i < level.spawnCount; i++)
        {
            int column = (int)(level.spawns[i].x / TILE_SIZE);
            int row = (int)(level.spawns[i].y / TILE_SIZE);
            assert(!LevelIsSolid(LevelGetTile(&level, column, row)));
            assert(LevelHasSupport(LevelGetTile(&level, column, row + 1)));
        }
        if (world == 2 || world == 3) assert(platforms > 0);
        if (world == 1 || world == 2) assert(coins > 0);
        assert(questions > 0);

        if (world == 1)
            assert(LevelGetTile(&level, 51, 15) == TILE_EMPTY);
        else if (world == 2)
        {
            assert(LevelGetTile(&level, 4, 0) == TILE_GROUND);
            assert(LevelGetTile(&level, 33, 15) == TILE_EMPTY);
        }
        else
            assert(LevelGetTile(&level, 16, 15) == TILE_EMPTY);
    }
}

static void TestAxisCollision(void)
{
    Level level = { 0 };
    level.width = 5;
    level.height = 5;
    level.tiles[1][2] = TILE_BRICK;
    level.tiles[2][1] = TILE_GROUND;

    Rectangle horizontal = { 32.0f, 36.0f, 24.0f, 24.0f };
    float velocityX = 250.0f;
    horizontal.x += velocityX*0.2f;
    assert(CollisionResolveX(&horizontal, &velocityX, &level));
    assert(horizontal.x == 40.0f);
    assert(velocityX == 0.0f);

    Rectangle falling = { 36.0f, 25.0f, 20.0f, 20.0f };
    float velocityY = 1000.0f;
    falling.y += velocityY*0.1f;
    assert(CollisionResolveY(&falling, &velocityY, &level, 25.0f));
    assert(falling.y == 44.0f);
    assert(velocityY == 0.0f);
}

int main(void)
{
    TestMaps();
    TestAxisCollision();
    puts("Level loading and axis collision tests passed.");
    return 0;
}
