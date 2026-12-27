/* zl_ui_egl.h: make an OpenGL ES 2 context with EGL, without a window (Mesa
 * "surfaceless" or a 1x1 pbuffer). For tests, screenshots and benchmarks on a PC.
 * On a real screen use your own EGL setup (GBM/DRM, Wayland, X11) and the same renderer. */
#ifndef ZL_UI_EGL_H
#define ZL_UI_EGL_H
int  zl_ui_egl_headless_open(void);      /* 0 = context is current */
const char *zl_ui_egl_renderer(void);    /* GL_RENDERER string, e.g. "llvmpipe" */
void zl_ui_egl_close(void);
#endif
