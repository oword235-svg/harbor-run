#include <math.h>
#include <stdlib.h>
#include "game.h"
#define BLOCK 320
#define ROAD 100
#define N 8
#define SIZE (BLOCK*N+ROAD)

static float cx, cy, ca, cv, dx, dy, left_s;
static int score, over;

static void new_drop(void) {
    do {
        dx = rand() % (N+1) * BLOCK + ROAD/2;
        dy = rand() % N * BLOCK + ROAD + 110;
    } while (fabsf(dx-cx) + fabsf(dy-cy) < 600);
}
void game_reset(void) {
    cx = cy = ROAD/2; ca = cv = 0; score = 0; left_s = 60; over = 0; new_drop();
}
static int solid(float x, float y) {
    if (x < 0 || y < 0 || x > SIZE || y > SIZE) return 1;
    return fmodf(x, BLOCK) > ROAD && fmodf(y, BLOCK) > ROAD;
}
void game_update(Input in, float dt) {
    if (over) { if (in.start) game_reset(); return; }
    if (in.gas) cv += 320*dt;
    if (in.brake) cv -= 420*dt;
    cv *= powf(0.45f, dt);
    if (cv > 420) cv = 420;
    if (cv < -150) cv = -150;
    float grip = cv/140;
    if (grip > 1) grip = 1;
    if (grip < -1) grip = -1;
    ca += in.turn*2.8f*dt*grip;
    float nx = cx + cosf(ca)*cv*dt, ny = cy + sinf(ca)*cv*dt;
    if (solid(nx, ny)) cv *= -0.35f; else { cx = nx; cy = ny; }
    if (fabsf(cx-dx) < 40 && fabsf(cy-dy) < 40) { score++; left_s += 12; new_drop(); }
    left_s -= dt;
    if (left_s <= 0) { left_s = 0; over = 1; }
}
static void rect(uint32_t *fb, int x, int y, int w, int h, uint32_t c) {
    int x1 = x+w > SCREEN_W ? SCREEN_W : x+w, y1 = y+h > SCREEN_H ? SCREEN_H : y+h;
    for (int j = y < 0 ? 0 : y; j < y1; j++)
        for (int i = x < 0 ? 0 : x; i < x1; i++) fb[j*SCREEN_W+i] = c;
}
/* rectangle centred on (x,y) and rotated by a; offset moves it along its own axis */
static void rot_rect(uint32_t *fb, float x, float y, float a, float off, float hw, float hh, uint32_t c) {
    float co = cosf(a), si = sinf(a);
    x += co*off; y += si*off;
    int r = (int)(hw+hh)+1;
    for (int j = -r; j <= r; j++)
        for (int i = -r; i <= r; i++)
            if (fabsf(i*co + j*si) <= hw && fabsf(j*co - i*si) <= hh)
                rect(fb, (int)x+i, (int)y+j, 1, 1, c);
}
static void number(uint32_t *fb, int x, int y, int v) {
    static const char *d[10] = {"111101101101111","010110010010111","111001111100111",
        "111001111001111","101101111001001","111100111001111","111100111101111",
        "111001001001001","111101111101111","111101111001111"};
    char s[12]; int n = 0;
    do { s[n++] = v % 10; v /= 10; } while (v);
    while (n--) {
        for (int k = 0; k < 15; k++)
            if (d[(int)s[n]][k] == '1') rect(fb, x + k%3*8, y + k/3*8, 8, 8, 0xFFFFFFFF);
        x += 32;
    }
}
void game_draw(uint32_t *fb) {
    static const uint32_t roofs[4] = {0xFFD98C5F,0xFFE8C170,0xFF7FA98A,0xFFB5789A};
    int ox = SCREEN_W/2 - (int)cx, oy = SCREEN_H/2 - (int)cy;
    rect(fb, 0, 0, SCREEN_W, SCREEN_H, 0xFF1D6F8A);
    rect(fb, ox, oy, SIZE, SIZE, 0xFF3B3F46);
    for (int i = 0; i <= N; i++)
        for (int p = 0; p < SIZE; p += 48) {
            int m = i*BLOCK + ROAD/2 - 1;
            rect(fb, ox+m, oy+p, 3, 24, 0xFFF4D35E);
            rect(fb, ox+p, oy+m, 24, 3, 0xFFF4D35E);
        }
    for (int x = 0; x < N; x++)
        for (int y = 0; y < N; y++) {
            int bx = ox + x*BLOCK + ROAD, by = oy + y*BLOCK + ROAD, s = BLOCK-ROAD;
            rect(fb, bx, by, s, s, 0xFFC9C2B4);
            rect(fb, bx+16, by+16, s-32, s-32, roofs[(x*3+y)%4]);
        }
    rect(fb, ox+(int)dx-20, oy+(int)dy-20, 40, 40, 0xFF4CF0C0);
    rot_rect(fb, SCREEN_W/2, SCREEN_H/2, ca, 0, 22, 12, 0xFFE5383B);
    rot_rect(fb, SCREEN_W/2, SCREEN_H/2, ca, 7, 5, 9, 0xFFBDE0FE);
    float a = atan2f(dy-cy, dx-cx);   /* pointer to the drop */
    rot_rect(fb, SCREEN_W/2 + cosf(a)*70, SCREEN_H/2 + sinf(a)*70, a, 0, 12, 4, 0xFF4CF0C0);
    rect(fb, 12, 12, 130, 60, 0xFF000000);
    number(fb, 24, 22, score);                  /* left: deliveries */
    rect(fb, SCREEN_W-142, 12, 130, 60, 0xFF000000);
    number(fb, SCREEN_W-130, 22, (int)ceilf(left_s));  /* right: seconds */
    if (over) {                                 /* red bar: press OPTIONS */
        rect(fb, 0, 100, SCREEN_W, 30, 0xFFE5383B);
    }
}
