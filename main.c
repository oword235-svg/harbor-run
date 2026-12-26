/* PS4 layer for the OpenOrbis toolchain (SDL2 video, scePad input). */
#include <SDL2/SDL.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include "game.h"

static uint32_t fb[SCREEN_W*SCREEN_H];

int main(void) {
    int user = 0;
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    SDL_Window *win = SDL_CreateWindow("Harbor Run", 0, 0, 1920, 1080, 0);
    if (!win) return 1;
    SDL_Surface *screen = SDL_GetWindowSurface(win);
    SDL_Surface *img = SDL_CreateRGBSurfaceFrom(fb, SCREEN_W, SCREEN_H, 32, SCREEN_W*4,
        0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
    if (!screen || !img) return 1;
    sceUserServiceInitialize(NULL);
    sceUserServiceGetInitialUser(&user);
    scePadInit();
    int pad = scePadOpen(user, 0, 0, NULL);
    game_reset();
    Uint32 last = SDL_GetTicks();
    for (;;) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {}
        OrbisPadData d;
        Input in = {0};
        if (scePadReadState(pad, &d) == 0) {
            in.gas = d.buttons & (ORBIS_PAD_BUTTON_CROSS | ORBIS_PAD_BUTTON_R2);
            in.brake = d.buttons & (ORBIS_PAD_BUTTON_CIRCLE | ORBIS_PAD_BUTTON_L2);
            in.start = d.buttons & ORBIS_PAD_BUTTON_OPTIONS;
            float stick = (d.leftStick.x - 128) / 127.0f;
            if (stick > 0.2f || stick < -0.2f) in.turn = stick;
            if (d.buttons & ORBIS_PAD_BUTTON_LEFT) in.turn = -1;
            if (d.buttons & ORBIS_PAD_BUTTON_RIGHT) in.turn = 1;
        }
        Uint32 now = SDL_GetTicks();
        float dt = (now - last) / 1000.0f;
        last = now;
        game_update(in, dt > 0.05f ? 0.05f : dt);
        game_draw(fb);
        SDL_BlitScaled(img, NULL, screen, NULL);
        SDL_UpdateWindowSurface(win);
        SDL_Delay(1);
    }
}
