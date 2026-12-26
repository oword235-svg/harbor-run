#ifndef GAME_H
#define GAME_H
#include <stdint.h>
#define SCREEN_W 1280
#define SCREEN_H 720
typedef struct { int gas, brake, start; float turn; } Input;
void game_reset(void);
void game_update(Input in, float dt);
void game_draw(uint32_t *fb);
#endif
