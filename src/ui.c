#include "ui.h"

#include "raylib.h"

#include <math.h>

static int CenteredX(const char *text, int fontSize)
{
    return (GetScreenWidth() - MeasureText(text, fontSize))/2;
}

void UIDrawMenu(int selection, float animationTime)
{
    DrawRectangleGradientV(0, 0, GetScreenWidth(), GetScreenHeight(),
                           (Color){ 17, 26, 56, 255 },
                           (Color){ 41, 96, 123, 255 });

    for (int i = 0; i < 36; i++)
    {
        int x = (i * 193 + 37) % GetScreenWidth();
        int y = (i * 83 + 29) % 310;
        DrawCircle(x, y, (i % 3 == 0) ? 2.0f : 1.0f,
                   Fade(RAYWHITE, 0.5f));
    }

    DrawRectangle(0, 432, GetScreenWidth(), 108, (Color){ 36, 104, 73, 255 });
    DrawRectangle(0, 432, GetScreenWidth(), 9, (Color){ 118, 195, 91, 255 });
    DrawRectangle(92, 370, 168, 18, (Color){ 118, 195, 91, 255 });
    DrawRectangle(696, 350, 168, 18, (Color){ 118, 195, 91, 255 });

    float pulse = 0.5f + 0.5f*sinf(animationTime*2.7f);
    const Color shadow = (Color){ 9, 20, 38, 190 };
    const Color titleColor = (Color){ 255, 246, 216, 255 };
    DrawText("LIBRIO", CenteredX("LIBRIO", 84) + 4, 91, 84, shadow);
    DrawText("LIBRIO", CenteredX("LIBRIO", 84), 87, 84, titleColor);
    DrawText("AVENTURA DE PLATAFORMA",
             CenteredX("AVENTURA DE PLATAFORMA", 21), 186, 21,
             (Color){ 255, 207, 101, 255 });

    const char *options[] = { "JOGAR", "SAIR" };
    for (int i = 0; i < 2; i++)
    {
        int y = 266 + i*54;
        if (selection == i)
        {
            DrawRectangleRounded((Rectangle){ 350, (float)y - 7, 260, 42 },
                                 0.3f, 8, Fade((Color){ 255, 198, 83, 255 },
                                              0.72f + pulse*0.25f));
        }
        Color color = selection == i ? (Color){ 30, 45, 59, 255 } : RAYWHITE;
        DrawText(options[i], CenteredX(options[i], 25), y, 25, color);
    }

    const char *controls =
        "MENU: A/D OU SETAS, ENTER JOGA, ESC SAI  |  JOGO: A/D MOVE, ESPACO PULA, ESC PAUSA";
    DrawText(controls, CenteredX(controls, 15), 505, 15,
             (Color){ 224, 238, 230, 255 });
}

void UIDrawHud(const Player *player, const char *worldName, int timeRemaining)
{
    DrawRectangle(0, 0, GetScreenWidth(), 58, Fade((Color){ 9, 16, 29, 255 }, 0.86f));

    DrawText("LIBRIO", 22, 8, 20, (Color){ 255, 213, 104, 255 });
    DrawText(TextFormat("PONTOS %06i", player->score), 160, 12, 17, RAYWHITE);
    DrawText(TextFormat("MOEDAS %02i", player->coins % 100), 375, 12, 17,
             (Color){ 255, 223, 91, 255 });
    DrawText(TextFormat("VIDAS %i", player->lives), 550, 12, 17, RAYWHITE);
    DrawText(worldName, 690, 12, 17, (Color){ 177, 219, 255, 255 });
    DrawText(TextFormat("TEMPO %03i", timeRemaining), 826, 12, 17, RAYWHITE);
}

void UIDrawOverlay(const char *title, const char *subtitle,
                   const char *footer)
{
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  Fade((Color){ 8, 13, 26, 255 }, 0.78f));

    DrawText(title, CenteredX(title, 44), 184, 44,
             (Color){ 255, 216, 112, 255 });
    DrawText(subtitle, CenteredX(subtitle, 20), 251, 20, RAYWHITE);
    DrawText(footer, CenteredX(footer, 17), 310, 17,
             (Color){ 204, 223, 234, 255 });
}
