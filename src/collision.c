#include "collision.h"

#include <math.h>

bool CheckAabb(Rectangle first, Rectangle second)
{
    return CheckCollisionRecs(first, second);
}

static int ClampTile(int value, int maximum)
{
    if (value < 0) return 0;
    if (value >= maximum) return maximum - 1;
    return value;
}

bool CollisionResolveX(Rectangle *bounds, float *velocityX, const Level *level)
{
    bool collided = false;
    const float epsilon = 0.001f;

    if (bounds->x < 0.0f)
    {
        bounds->x = 0.0f;
        *velocityX = 0.0f;
        collided = true;
    }

    const float mapRight = (float)LevelPixelWidth(level);
    if (bounds->x + bounds->width > mapRight)
    {
        bounds->x = mapRight - bounds->width;
        *velocityX = 0.0f;
        collided = true;
    }

    int firstColumn = ClampTile((int)floorf(bounds->x / TILE_SIZE), level->width);
    int lastColumn = ClampTile((int)floorf((bounds->x + bounds->width - epsilon) /
                                           TILE_SIZE), level->width);
    int firstRow = ClampTile((int)floorf(bounds->y / TILE_SIZE), level->height);
    int lastRow = ClampTile((int)floorf((bounds->y + bounds->height - epsilon) /
                                        TILE_SIZE), level->height);

    for (int row = firstRow; row <= lastRow; row++)
    {
        for (int column = firstColumn; column <= lastColumn; column++)
        {
            if (!LevelIsSolid(LevelGetTile(level, column, row))) continue;

            Rectangle tileBounds = {
                (float)(column * TILE_SIZE), (float)(row * TILE_SIZE),
                (float)TILE_SIZE, (float)TILE_SIZE
            };
            if (!CheckAabb(*bounds, tileBounds)) continue;

            if (*velocityX > 0.0f)
                bounds->x = tileBounds.x - bounds->width;
            else if (*velocityX < 0.0f)
                bounds->x = tileBounds.x + tileBounds.width;

            *velocityX = 0.0f;
            collided = true;
        }
    }

    return collided;
}

bool CollisionResolveY(Rectangle *bounds, float *velocityY, const Level *level,
                       float previousY)
{
    const float epsilon = 0.001f;
    int firstColumn = ClampTile((int)floorf(bounds->x / TILE_SIZE), level->width);
    int lastColumn = ClampTile((int)floorf((bounds->x + bounds->width - epsilon) /
                                           TILE_SIZE), level->width);
    float minY = fminf(previousY, bounds->y);
    float maxY = fmaxf(previousY, bounds->y) + bounds->height;
    int firstRow = ClampTile((int)floorf(minY / TILE_SIZE), level->height);
    int lastRow = ClampTile((int)floorf((maxY - epsilon) / TILE_SIZE),
                            level->height);
    float previousBottom = previousY + bounds->height;
    float currentBottom = bounds->y + bounds->height;

    if (*velocityY >= 0.0f)
    {
        for (int row = firstRow; row <= lastRow; row++)
        {
            for (int column = firstColumn; column <= lastColumn; column++)
            {
                TileType tile = LevelGetTile(level, column, row);
                if (!LevelIsSolid(tile) && tile != TILE_PLATFORM) continue;

                float tileX = (float)(column * TILE_SIZE);
                float tileY = (float)(row * TILE_SIZE);
                bool overlapsHorizontally = bounds->x < tileX + TILE_SIZE &&
                    bounds->x + bounds->width > tileX;
                bool crossedTop = previousBottom <= tileY + 1.0f &&
                                  currentBottom >= tileY;
                if (!overlapsHorizontally || !crossedTop) continue;

                bounds->y = tileY - bounds->height;
                *velocityY = 0.0f;
                return true;
            }
        }
    }
    else
    {
        for (int row = lastRow; row >= firstRow; row--)
        {
            for (int column = firstColumn; column <= lastColumn; column++)
            {
                if (!LevelIsSolid(LevelGetTile(level, column, row))) continue;

                float tileX = (float)(column * TILE_SIZE);
                float tileBottom = (float)((row + 1) * TILE_SIZE);
                bool overlapsHorizontally = bounds->x < tileX + TILE_SIZE &&
                    bounds->x + bounds->width > tileX;
                bool crossedBottom = previousY >= tileBottom - 1.0f &&
                                     bounds->y <= tileBottom;
                if (!overlapsHorizontally || !crossedBottom) continue;

                bounds->y = tileBottom;
                *velocityY = 0.0f;
                return true;
            }
        }
    }

    return false;
}
