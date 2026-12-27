/* zl_ui_egl.c: headless EGL context (see zl_ui_egl.h). */
#include "zl_ui_egl.h"

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <stddef.h>

static EGLDisplay dpy = EGL_NO_DISPLAY;
static EGLContext ctx = EGL_NO_CONTEXT;
static EGLSurface surf = EGL_NO_SURFACE;

int zl_ui_egl_headless_open(void)
{
	PFNEGLGETPLATFORMDISPLAYEXTPROC gp = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
#ifdef EGL_PLATFORM_SURFACELESS_MESA
	if (gp) dpy = gp(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL);
#endif
	if (dpy == EGL_NO_DISPLAY) dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	if (dpy == EGL_NO_DISPLAY || !eglInitialize(dpy, NULL, NULL)) return -1;
	const EGLint at[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
	                      EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE };
	EGLConfig cfg; EGLint n = 0;
	if (!eglChooseConfig(dpy, at, &cfg, 1, &n) || n < 1) return -1;
	eglBindAPI(EGL_OPENGL_ES_API);
	const EGLint ca[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
	ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ca);
	if (ctx == EGL_NO_CONTEXT) return -1;
	const EGLint pa[] = { EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE };
	surf = eglCreatePbufferSurface(dpy, cfg, pa);
	if (!eglMakeCurrent(dpy, surf, surf, ctx)) return -1;
	return 0;
}

const char *zl_ui_egl_renderer(void) { return (const char *)glGetString(GL_RENDERER); }

void zl_ui_egl_close(void)
{
	if (dpy == EGL_NO_DISPLAY) return;
	eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
	if (surf != EGL_NO_SURFACE) eglDestroySurface(dpy, surf);
	if (ctx != EGL_NO_CONTEXT) eglDestroyContext(dpy, ctx);
	eglTerminate(dpy);
	dpy = EGL_NO_DISPLAY;
}
