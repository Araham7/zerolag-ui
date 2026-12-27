/* zll_int.h: the inside of zerolag-ui-lite, shared by the core and the widget files.
 * Not part of the public API. */
#ifndef ZLL_INT_H
#define ZLL_INT_H
#include "zl_lite.h"
#include <string.h>

enum { SET, CLR, XOR };
enum { ZLL_OP_DRAW, ZLL_OP_KEY, ZLL_OP_TICK };   /* what a widget's fn is asked to do */

/* state of the core */
extern zll_display *zll__D;
extern zll_screen *zll__S;
extern zll_obj *zll__focus, *zll__edit, *zll__modal;
extern uint8_t zll__pg, zll__cx0, zll__cx1;      /* page being drawn, its column clip */
extern uint8_t zll__ticks;                        /* counts 100 ms ticks, for blinking */

/* drawing into the current page (x, y are screen pixels) */
void zll__colbits(int16_t x, int16_t y, uint8_t b, uint8_t mode);
void zll__px(int16_t x, int16_t y, uint8_t mode);
void zll__rect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t mode);
void zll__box(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t mode);    /* round corner outline */
void zll__line(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
void zll__circle(int16_t cx, int16_t cy, int16_t r, uint8_t mode, bool fill);
char zll__tc(const char *s, bool pgm);
uint8_t zll__text_w(const char *s, bool pgm, char stop);
int16_t zll__text(int16_t x, int16_t y, const char *s, bool pgm, char stop, uint8_t mode, uint8_t scale);
char *zll__fmt(char *b, int16_t v, uint8_t dec);
/* point on a circle: a = angle in 1/16 of 15 degrees (0 = up, 96 = right, 384 = full turn) */
void zll__polar(int16_t a, int16_t r, int16_t *dx, int16_t *dy);
const char *zll__item(const char *s, bool pgm, uint8_t i);   /* start of item i in "a\nb\nc" */
uint8_t zll__count(const char *s, bool pgm, char sep);       /* how many items */

/* widget helpers */
void zll__init(zll_obj *o, uint8_t type, uint8_t x, uint8_t y, uint8_t w, uint8_t h, const char *t, uint8_t flags,
               uint8_t (*fn)(zll_obj *, uint8_t, uint8_t));
int16_t zll__span(const zll_obj *o);
void zll__changed(zll_obj *o);                  /* redraw + ZLL_EV_CHANGE */
/* Edit mode for widgets that use the arrows themselves (spinbox, roller...): returns
 * 0 = not ours, 1 = handled (edit started or ended), 2 = editing: handle this arrow. */
uint8_t zll__edit_key(zll_obj *o, uint8_t k);
void zll__clip(int16_t x0, int16_t x1, uint8_t *save0, uint8_t *save1);   /* narrow the clip */

#define px zll__px
#define rect zll__rect
#define box zll__box
#define line zll__line
#define txt zll__text
#define text_w zll__text_w
#define tc zll__tc
#endif
