#ifndef ANIMATION_H
#define ANIMATION_H

typedef enum AnimationState {
    ANIMATION_IDLE,
    ANIMATION_WALK,
    ANIMATION_JUMP,
    ANIMATION_HURT,
    ANIMATION_DEAD
} AnimationState;

typedef struct Animation {
    AnimationState state;
    float timer;
    float frameDuration;
    int frame;
    int frameCount;
} Animation;

void AnimationInit(Animation *animation, int frameCount, float frameDuration);
void AnimationSet(Animation *animation, AnimationState state, int frameCount);
void AnimationUpdate(Animation *animation, float deltaTime);

#endif
