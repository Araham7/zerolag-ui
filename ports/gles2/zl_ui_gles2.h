/* zl_ui_gles2.h: OpenGL ES 2.0 renderer for zerolag-ui (full GPU renderer).
 *
 * Every shape (rounded boxes, borders, shadows, arcs, lines), every glyph and every
 * image is drawn by the GPU with one shader, in batches (few draw calls per frame).
 * The screen lives in an FBO texture, so partial redraw still works: only the dirty
 * areas are drawn again, the rest of the frame stays.
 *
 * Use (an OpenGL ES 2 context must be current, for example from zl_ui_egl.h):
 *   zl_ui_gles2 *g = zl_ui_gles2_create(w, h);
 *   disp.gpu = zl_ui_gles2_gpu(g);           // before zl_ui_init(&disp, ...)
 *   disp.flush = zl_ui_gles2_flush;          // nothing to copy
 *   disp.frame = my_frame;                   // call zl_ui_gles2_present(g) + eglSwapBuffers
 * The CPU draw buffer is not used: disp.buf can be a tiny buffer (one line). */
#ifndef ZL_UI_GLES2_H
#define ZL_UI_GLES2_H
#include "zl_ui.h"

typedef struct zl_ui_gles2 zl_ui_gles2;

zl_ui_gles2 *zl_ui_gles2_create(int w, int h);          /* NULL if GL setup failed */
const zl_ui_gpu *zl_ui_gles2_gpu(zl_ui_gles2 *g);
void zl_ui_gles2_destroy(zl_ui_gles2 *g);
/* Draw the frame (FBO texture) to the framebuffer bound now (0 = the window / screen). */
void zl_ui_gles2_present(zl_ui_gles2 *g, int fb_w, int fb_h);
/* Copy the frame to rgba (w * h * 4 bytes, top row first), for tests and screenshots. */
void zl_ui_gles2_read(zl_ui_gles2 *g, uint8_t *rgba);
/* An image's pixels changed: upload it again on next use. */
void zl_ui_gles2_image_changed(zl_ui_gles2 *g, const void *data);
/* Draw calls and quads of the last frame (to see the batching). */
void zl_ui_gles2_stats(const zl_ui_gles2 *g, unsigned *draw_calls, unsigned *quads);
void zl_ui_gles2_flush(zl_ui_display *d, const zl_ui_area *a, const void *px);   /* no-op flush */

#endif
