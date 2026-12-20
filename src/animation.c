#include "animation.h"

void AnimationInit(Animation *animation, int frameCount, float frameDuration)
{
    animation->state = ANIMATION_IDLE;
    animation->timer = 0.0f;
    animation->frameDuration = frameDuration;
    animation->frame = 0;
    animation->frameCount = frameCount;
}

void AnimationSet(Animation *animation, AnimationState state, int frameCount)
{
    if (animation->state == state) return;

    animation->state = state;
    animation->frame = 0;
    animation->timer = 0.0f;
    animation->frameCount = frameCount;
}

void AnimationUpdate(Animation *animation, float deltaTime)
{
    if (animation->frameCount <= 1 || animation->frameDuration <= 0.0f) return;

    animation->timer += deltaTime;
    while (animation->timer >= animation->frameDuration)
    {
        animation->timer -= animation->frameDuration;
        animation->frame = (animation->frame + 1) % animation->frameCount;
    }
}
