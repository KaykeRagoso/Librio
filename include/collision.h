#ifndef COLLISION_H
#define COLLISION_H

#include "level.h"

bool CheckAabb(Rectangle first, Rectangle second);
bool CollisionResolveX(Rectangle *bounds, float *velocityX, const Level *level);
bool CollisionResolveY(Rectangle *bounds, float *velocityY, const Level *level,
                       float previousY);

#endif
