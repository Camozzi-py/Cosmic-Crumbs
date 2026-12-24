#ifndef COSMIC_SCREEN_H
#define COSMIC_SCREEN_H
#include "game.h"
enum { WIDTH=1080, HEIGHT=650, BAKE=1, SOUND, SAVE, STATS, PRODUCER_TAB, UPGRADE_TAB,
       Q_ONE, Q_TEN, Q_MAX, ROW_0=20, ROW_LAST=ROW_0+PRODUCERS-1 };
typedef struct {
    int upgrades, quantity, hover, focus, auto_ok;
    double pulse_until, notice_until;
    char notice[160];
} Screen;
extern unsigned int pixels[HEIGHT][WIDTH];
int hit_test(const Screen *s,int x,int y);
void draw_screen(const Game *g,const Screen *s,double now);
const void *sound_data(int purchase);
#endif
