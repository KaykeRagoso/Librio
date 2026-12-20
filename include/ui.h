#ifndef UI_H
#define UI_H

#include "player.h"

void UIDrawMenu(int selection, float animationTime);
void UIDrawHud(const Player *player, const char *worldName, int timeRemaining);
void UIDrawOverlay(const char *title, const char *subtitle,
                   const char *footer);

#endif
