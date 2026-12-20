#include "level.h"

#include "collision.h"

#include <stdio.h>
#include <string.h>
#include <math.h>

static TileType ParseTile(Level *level, char symbol, int column, int row)
{
    switch (symbol)
    {
        case '.':
        case ' ':
            return TILE_EMPTY;
        case '#':
            return TILE_GROUND;
        case 'B':
            return TILE_BRICK;
        case '?':
            return TILE_QUESTION_COIN;
        case '!':
            return TILE_QUESTION_POWER;
        case 'U':
            return TILE_BLOCK_USED;
        case 'P':
            return TILE_PIPE;
        case '-':
            return TILE_PLATFORM;
        case 'o':
            return TILE_COIN;
        case 'F':
            return TILE_FLAG;
        case 'g':
        case 'k':
            if (level->spawnCount >= LEVEL_MAX_ENEMIES)
            {
                fprintf(stderr, "Too many enemies in level at %d,%d\n", column, row);
                return TILE_EMPTY;
            }
            level->spawns[level->spawnCount++] = (LevelSpawn) {
                .type = symbol == 'g' ? SPAWN_GOOMBA : SPAWN_KOOPA,
                .x = (float)(column * TILE_SIZE),
                .y = (float)(row * TILE_SIZE)
            };
            return TILE_EMPTY;
        default:
            fprintf(stderr, "Unknown tile '%c' at %d,%d\n", symbol, column, row);
            return TILE_EMPTY;
    }
}

bool LevelLoad(Level *level, const char *path, int world)
{
    FILE *file = fopen(path, "r");
    if (file == NULL)
    {
        perror(path);
        return false;
    }

    *level = (Level){ 0 };
    level->theme = world;
    snprintf(level->worldName, sizeof(level->worldName), "WORLD 1-%d", world);

    char line[LEVEL_MAX_WIDTH + 3];
    int row = 0;
    bool valid = true;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        size_t length = strcspn(line, "\r\n");
        line[length] = '\0';
        if (length == 0) continue;

        if (row >= LEVEL_MAX_HEIGHT || length > LEVEL_MAX_WIDTH)
        {
            fprintf(stderr, "Level dimensions exceed limits in %s\n", path);
            valid = false;
            break;
        }

        for (size_t column = 0; column < length; column++)
        {
            if ((line[column] == 'g' || line[column] == 'k') &&
                level->spawnCount >= LEVEL_MAX_ENEMIES)
            {
                fprintf(stderr, "Too many enemies in level at %zu,%d\n",
                        column, row);
                valid = false;
            }
            TileType tile = ParseTile(level, line[column], (int)column, row);
            if (line[column] != '.' && line[column] != ' ' &&
                line[column] != '#' && line[column] != 'B' &&
                line[column] != '?' && line[column] != '!' &&
                line[column] != 'U' && line[column] != 'P' &&
                line[column] != '-' && line[column] != 'o' &&
                line[column] != 'F' && line[column] != 'g' &&
                line[column] != 'k')
            {
                valid = false;
            }
            level->tiles[row][column] = tile;
        }

        if ((int)length > level->width) level->width = (int)length;
        row++;
    }

    fclose(file);
    level->height = row;

    if (!valid || level->width == 0 || level->height == 0)
    {
        fprintf(stderr, "Invalid or empty level file: %s\n", path);
        return false;
    }

    return true;
}

TileType LevelGetTile(const Level *level, int column, int row)
{
    if (column < 0 || column >= level->width ||
        row < 0 || row >= level->height)
        return TILE_EMPTY;

    return level->tiles[row][column];
}

TileType LevelHitQuestion(Level *level, int column, int row)
{
    TileType tile = LevelGetTile(level, column, row);
    if (tile == TILE_QUESTION_COIN || tile == TILE_QUESTION_POWER)
        level->tiles[row][column] = TILE_BLOCK_USED;
    else
        return TILE_EMPTY;

    return tile;
}

int LevelCollectCoins(Level *level, Rectangle playerBounds)
{
    int collected = 0;
    int firstColumn = (int)floorf(playerBounds.x / TILE_SIZE);
    int lastColumn = (int)floorf((playerBounds.x + playerBounds.width) / TILE_SIZE);
    int firstRow = (int)floorf(playerBounds.y / TILE_SIZE);
    int lastRow = (int)floorf((playerBounds.y + playerBounds.height) / TILE_SIZE);

    for (int row = firstRow; row <= lastRow; row++)
    {
        for (int column = firstColumn; column <= lastColumn; column++)
        {
            if (LevelGetTile(level, column, row) != TILE_COIN) continue;

            Rectangle coinBounds = {
                (float)(column * TILE_SIZE + 9), (float)(row * TILE_SIZE + 5),
                14.0f, 22.0f
            };
            if (CheckAabb(playerBounds, coinBounds))
            {
                level->tiles[row][column] = TILE_EMPTY;
                collected++;
            }
        }
    }

    return collected;
}

bool LevelTouchesFlag(const Level *level, Rectangle bounds)
{
    for (int row = 0; row < level->height; row++)
    {
        for (int column = 0; column < level->width; column++)
        {
            if (LevelGetTile(level, column, row) != TILE_FLAG) continue;

            Rectangle flagBounds = {
                (float)(column * TILE_SIZE + 10), (float)(row * TILE_SIZE - 4),
                20.0f, (float)(TILE_SIZE + 8)
            };
            if (CheckAabb(bounds, flagBounds)) return true;
        }
    }

    return false;
}

bool LevelIsSolid(TileType tile)
{
    return tile == TILE_GROUND || tile == TILE_BRICK ||
           tile == TILE_QUESTION_COIN || tile == TILE_QUESTION_POWER ||
           tile == TILE_BLOCK_USED || tile == TILE_PIPE;
}

bool LevelHasSupport(TileType tile)
{
    return LevelIsSolid(tile) || tile == TILE_PLATFORM;
}

int LevelPixelWidth(const Level *level)
{
    return level->width * TILE_SIZE;
}

static void DrawBlock(int x, int y, Color fill, Color outline)
{
    DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, fill);
    DrawRectangleLines(x, y, TILE_SIZE, TILE_SIZE, outline);
    DrawLine(x + 2, y + 7, x + TILE_SIZE - 3, y + 7,
             Fade(RAYWHITE, 0.18f));
}

void LevelDraw(const Level *level, float animationTime)
{
    Color ground = level->theme == 2 ? (Color){ 76, 80, 104, 255 } :
                  level->theme == 3 ? (Color){ 60, 83, 117, 255 } :
                                      (Color){ 132, 82, 47, 255 };
    Color groundEdge = level->theme == 2 ? (Color){ 125, 132, 160, 255 } :
                       level->theme == 3 ? (Color){ 129, 158, 195, 255 } :
                                           (Color){ 92, 178, 78, 255 };

    for (int row = 0; row < level->height; row++)
    {
        for (int column = 0; column < level->width; column++)
        {
            int x = column * TILE_SIZE;
            int y = row * TILE_SIZE;

            switch (LevelGetTile(level, column, row))
            {
                case TILE_GROUND:
                    DrawBlock(x, y, ground, Fade(BLACK, 0.45f));
                    DrawRectangle(x, y, TILE_SIZE, 4, groundEdge);
                    break;
                case TILE_BRICK:
                    DrawBlock(x, y, (Color){ 177, 91, 61, 255 },
                              (Color){ 91, 43, 42, 255 });
                    DrawLine(x, y + 16, x + TILE_SIZE, y + 16,
                             (Color){ 105, 50, 42, 255 });
                    DrawLine(x + 16, y, x + 16, y + 16,
                             (Color){ 105, 50, 42, 255 });
                    DrawLine(x + 8, y + 16, x + 8, y + TILE_SIZE,
                             (Color){ 105, 50, 42, 255 });
                    DrawLine(x + 24, y + 16, x + 24, y + TILE_SIZE,
                             (Color){ 105, 50, 42, 255 });
                    break;
                case TILE_QUESTION_COIN:
                case TILE_QUESTION_POWER:
                    DrawBlock(x, y, (Color){ 244, 173, 50, 255 },
                              (Color){ 133, 76, 33, 255 });
                    DrawText("?", x + 9, y + 4, 24, RAYWHITE);
                    break;
                case TILE_BLOCK_USED:
                    DrawBlock(x, y, (Color){ 127, 105, 88, 255 },
                              (Color){ 71, 61, 57, 255 });
                    break;
                case TILE_PIPE:
                    if (LevelGetTile(level, column, row - 1) != TILE_PIPE)
                        DrawRectangle(x + 1, y, TILE_SIZE - 2, 8,
                                      (Color){ 77, 201, 111, 255 });
                    DrawRectangle(x + 4, y, TILE_SIZE - 8, TILE_SIZE,
                                  (Color){ 46, 157, 91, 255 });
                    DrawRectangleLines(x + 4, y, TILE_SIZE - 8, TILE_SIZE,
                                       (Color){ 24, 99, 65, 255 });
                    break;
                case TILE_PLATFORM:
                    DrawRectangle(x + 1, y + 9, TILE_SIZE - 2, 8,
                                  (Color){ 230, 172, 103, 255 });
                    DrawRectangle(x + 1, y + 17, TILE_SIZE - 2, 4,
                                  (Color){ 142, 84, 55, 255 });
                    break;
                case TILE_COIN:
                {
                    float width = 4.0f + 3.0f * fabsf(sinf(animationTime * 5.0f));
                    DrawEllipse(x + TILE_SIZE/2, y + TILE_SIZE/2,
                                width, 11.0f, (Color){ 255, 219, 72, 255 });
                    DrawEllipseLines(x + TILE_SIZE/2, y + TILE_SIZE/2,
                                     width, 11.0f, (Color){ 255, 248, 174, 255 });
                    break;
                }
                case TILE_FLAG:
                    DrawRectangle(x + 14, y - 104, 4, 136,
                                  (Color){ 226, 232, 226, 255 });
                    DrawTriangle((Vector2){ (float)(x + 18), (float)(y - 102) },
                                 (Vector2){ (float)(x + 48), (float)(y - 90) },
                                 (Vector2){ (float)(x + 18), (float)(y - 78) },
                                 (Color){ 249, 210, 89, 255 });
                    DrawCircle(x + 16, y - 108, 6, (Color){ 249, 210, 89, 255 });
                    break;
                case TILE_EMPTY:
                default:
                    break;
            }
        }
    }
}
