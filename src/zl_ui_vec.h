/* zl_ui_vec.h: shapes with curves, filled or as lines, with soft edges: for SVG (w_svg.c) and Lottie
 * (w_lottie.c). Internal. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#ifndef ZL_UI_VEC_H
#define ZL_UI_VEC_H
#include "zl_ui_int.h"
#include <math.h>

typedef struct { float a, b, c, d, e, f; } vmat;                /* x' = a x + c y + e, y' = b x + d y + f */
typedef struct { float x, y; } vpt;
/* a path as straight pieces: points; `end`: the last point of each part, bit 31 = closed */
typedef struct { vpt *p; uint32_t *end; int n, room, parts, proom; float cx, cy, sx, sy; bool open, bad; float tol; } vpath;
#define V_STOPS 16
typedef struct { uint8_t kind, n; uint32_t c[V_STOPS]; float at[V_STOPS], x0, y0, x1, y1, r, fx, fy; vmat m; uint8_t spread; } vpaint;   /* kind 0 colour c[0] (a, r, g, b), 1 linear, 2 radial; m: space of the gradient -> pixels */
typedef struct { uint32_t *px; int w, h; bool bad; const uint8_t *mask; int x0, y0, x1, y1; } vpic;      /* pixels times their alpha; mask: w x h or NULL; x0 to y1: only here (x1 0 = everywhere) */
typedef struct { float width, miter; uint8_t cap, join; const float *dash; int ndash; float dash_at; } vline;   /* cap 0 butt 1 round 2 square; join 0 miter 1 round 2 bevel */

vmat vm_mul(vmat a, vmat b);                                    /* b first, then a */
bool vm_inv(vmat m, vmat *o);
static inline vpt vm_at(vmat m, float x, float y) { vpt p = { m.a * x + m.c * y + m.e, m.b * x + m.d * y + m.f }; return p; }
static inline float vm_scale(vmat m) { return sqrtf(fabsf(m.a * m.d - m.b * m.c)); }
#define VM_ONE ((vmat){ 1, 0, 0, 1, 0, 0 })

void vp_clear(vpath *p);                                        /* empty, keeps its memory */
void vp_free(vpath *p);
void vp_move(vpath *p, float x, float y);
void vp_to(vpath *p, float x, float y);
void vp_curve(vpath *p, float x1, float y1, float x2, float y2, float x, float y);
void vp_arc(vpath *p, float rx, float ry, float turn, bool large, bool sweep, float x, float y);     /* as in SVG */
void vp_close(vpath *p);
void vp_ellipse(vpath *p, float cx, float cy, float rx, float ry);
void vp_rect(vpath *p, float x, float y, float w, float h, float rx, float ry);
void vp_trim(const vpath *p, float from, float to, bool each, vpath *o);     /* 0..1 of its length; to may be over 1 */

void vec_fill(vpic *o, const vpath *p, vmat m, const vpaint *c, float opa, bool evenodd);
void vec_line(vpic *o, const vpath *p, vmat m, const vline *l, const vpaint *c, float opa);
void vec_straight(uint32_t *px, size_t n);                      /* alpha times colour -> colour, for zl_ui_draw_image */
#endif
