/* w_bind.c: variables that widgets follow, and texts in several languages.
 * Part of zerolag-ui. (c) 2026 Araham Abeddin
 *
 * A variable is yours (a static struct). Bind a widget to it and both stay the same: when
 * your code changes the variable every widget shows it, when the user moves the widget the
 * variable gets the value. A binding goes away with its widget. */
#include "zl_ui_int.h"
#include <stdio.h>

enum { BIND_VALUE, BIND_TEXT, BIND_SHOW, BIND_ENABLE };
typedef struct zl_ui_bind {
	struct zl_ui_bind *next;
	zl_ui_obj *o;
	zl_ui_var *v[ZL_UI_TEXT_VARS];
	uint8_t kind, nv, op;
	int32_t ref;
	void (*set)(zl_ui_obj *o, const char *text);
	const char *fmt;
} bind_t;

int zl_ui_var_print(const zl_ui_var *v, char *b, size_t n)
{
	if (v->text) return snprintf(b, n, "%s", v->text);
	if (!v->dec) return snprintf(b, n, "%ld", (long)v->value);
	long p = 1, x = v->value < 0 ? -(long)v->value : v->value;
	for (int i = 0; i < v->dec; i++) p *= 10;
	return snprintf(b, n, "%s%ld.%0*ld", v->value < 0 ? "-" : "", x / p, v->dec, x % p);
}

static bool holds(int32_t a, uint8_t op, int32_t b)
{
	switch (op) {
	case ZL_UI_IS: return a == b;
	case ZL_UI_IS_NOT: return a != b;
	case ZL_UI_LESS: return a < b;
	case ZL_UI_MORE: return a > b;
	case ZL_UI_AT_MOST: return a <= b;
	default: return a >= b;
	}
}

static void apply(bind_t *b)
{
	const zl_ui_var *v = b->v[0];
	if (b->kind == BIND_SHOW) zl_ui_set_hidden(b->o, !holds(v->value, b->op, b->ref));
	else if (b->kind == BIND_ENABLE) zl_ui_set_flag(b->o, ZL_UI_DISABLED, !holds(v->value, b->op, b->ref));
	else if (b->kind == BIND_VALUE) {
		if (zl_ui_is_value(b->o)) { if (zl_ui_get_value(b->o) != v->value) zl_ui_set_value(b->o, v->value, false); }
		else if (!strcmp(b->o->cls->name, "led")) zl_ui_led_set(b->o, (uint8_t)ZCLAMP(v->value, 0, 255));
		else if (zl_ui_is_choice(b->o)) { if (zl_ui_get_selected(b->o) != v->value) zl_ui_set_selected(b->o, (int)v->value, false); }
		else zl_ui_set_checked(b->o, v->value != 0);
	} else {
		char t[ZL_UI_BIND_TEXT];
		size_t n = 0;
		for (const char *f = b->fmt; *f && n < sizeof t - 1; f++) {
			if (f[0] == '{' && f[1] >= '0' && f[1] < '0' + b->nv && f[2] == '}') { int k = zl_ui_var_print(b->v[f[1] - '0'], t + n, sizeof t - n); n = ZMIN(n + (size_t)ZMAX(k, 0), sizeof t - 1); f += 2; }
			else t[n++] = *f;
		}
		while (n && n == sizeof t - 1 && ((unsigned char)t[n - 1] & 0xC0) == 0x80) n--;     /* never half a letter */
		t[n] = 0;
		b->set(b->o, t);
	}
}

static void update(zl_ui_var *v)
{
	for (bind_t *b = G.binds, *n; b; b = n) {
		n = b->next;
		for (int i = 0; i < b->nv; i++) if (b->v[i] == v) { apply(b); break; }
	}
	if (v->changed) v->changed(v);
}

void zl_ui_var_set(zl_ui_var *v, int32_t x)
{
	if (v->value == x && !v->text) return;
	v->value = x;
	if (v->own) zl_ui_free(v->own);
	v->own = NULL; v->text = NULL;
	update(v);
}
void zl_ui_var_set_text(zl_ui_var *v, const char *s)
{
	if (v->text && !strcmp(v->text, s)) return;
	char *n = zl_ui_strdup(s);
	if (!n) return;
	zl_ui_free(v->own);
	v->own = n; v->text = n;
	update(v);
}

static void hook(zl_ui_obj *o, bool gone)
{
	if (gone) {
		for (bind_t **p = &G.binds; *p; ) if ((*p)->o == o) { bind_t *b = *p; *p = b->next; zl_ui_free(b); } else p = &(*p)->next;
		return;
	}
	for (bind_t *b = G.binds; b; b = b->next) if (b->o == o && b->kind == BIND_VALUE) {      /* the user moved it */
		zl_ui_var_set(b->v[0], zl_ui_is_value(o) ? zl_ui_get_value(o) : zl_ui_is_choice(o) ? zl_ui_get_selected(o) : zl_ui_is_checked(o));
		return;
	}
}

static bind_t *bind(zl_ui_obj *o, uint8_t kind, zl_ui_var *const *v, int nv)
{
	if (!o) return NULL;
	bind_t *b = zl_ui_alloc(sizeof *b);
	if (!b) return NULL;
	memset(b, 0, sizeof *b);
	b->o = o; b->kind = kind; b->nv = (uint8_t)ZMIN(nv, ZL_UI_TEXT_VARS);
	for (int i = 0; i < b->nv; i++) b->v[i] = v[i];
	b->next = G.binds; G.binds = b; G.bind_fn = hook; o->bound = 1;
	return b;
}
void zl_ui_bind_value(zl_ui_obj *o, zl_ui_var *v) { bind_t *b = bind(o, BIND_VALUE, &v, 1); if (b) apply(b); }
void zl_ui_bind_text(zl_ui_obj *o, void (*set)(zl_ui_obj *, const char *), const char *fmt, zl_ui_var *const *v, int nv)
{
	bind_t *b = bind(o, BIND_TEXT, v, nv);
	if (b) { b->set = set; b->fmt = fmt; apply(b); }
}
void zl_ui_bind_show(zl_ui_obj *o, zl_ui_var *v, uint8_t op, int32_t ref) { bind_t *b = bind(o, BIND_SHOW, &v, 1); if (b) { b->op = op; b->ref = ref; apply(b); } }
void zl_ui_bind_enable(zl_ui_obj *o, zl_ui_var *v, uint8_t op, int32_t ref) { bind_t *b = bind(o, BIND_ENABLE, &v, 1); if (b) { b->op = op; b->ref = ref; apply(b); } }

/* ================================================================== languages */

static const zl_ui_translation *tr_t;
static int tr_n, tr_lang;
void zl_ui_tr_table(const zl_ui_translation *t, int n) { tr_t = t; tr_n = n; }
void zl_ui_tr_use(int lang) { tr_lang = lang; }
int zl_ui_tr_lang(void) { return tr_lang; }
const char *zl_ui_tr(const char *s)
{
	if (tr_lang > 0 && s) for (int i = 0; i < tr_n; i++) if (!strcmp(tr_t[i].key, s)) { const char *r = tr_t[i].text[tr_lang - 1]; return r && *r ? r : s; }
	return s;
}
