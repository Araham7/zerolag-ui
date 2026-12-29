/* shape-dump.c: print how zerolag-ui shapes each line of stdin (for tools/shape-check.py).
 * Line out: local glyph numbers and x, y positions in 1/64 px, visual order. */
#include "zl_ui_int.h"
#include <stdio.h>
#include <string.h>
#define F(x) extern const zl_ui_font zl_ui_font_##x##_16;
F(deva) F(beng) F(guru) F(gujr) F(orya) F(taml) F(telu) F(knda) F(mlym) F(arab) F(hebr) F(thai) F(sinh) F(mymr) F(khmr) F(tibt) F(lao)
#undef F
extern const zl_ui_font zl_ui_font_nast_20;
static const struct { const char *n; const zl_ui_font *f; } fonts[] = {
#define F(x) { #x, &zl_ui_font_##x##_16 },
	F(deva) F(beng) F(guru) F(gujr) F(orya) F(taml) F(telu) F(knda) F(mlym) F(arab) F(hebr) F(thai) F(sinh) F(mymr) F(khmr) F(tibt) F(lao)
#undef F
	{ "nast", &zl_ui_font_nast_20 },   /* Urdu Nastaliq, 20 px */
};
int main(int argc, char **argv)
{
	const char *w = argc > 1 ? argv[1] : "deva";
	const zl_ui_font *f = fonts[0].f;
	for (unsigned i = 0; i < sizeof fonts / sizeof fonts[0]; i++) if (!strcmp(w, fonts[i].n)) f = fonts[i].f;
	zl_ui_font_add(f);
	static zl_ui_pg out[300];
	char line[2048];
	while (fgets(line, sizeof line, stdin)) {
		line[strcspn(line, "\n")] = 0;
		int32_t wd; bool rtl;
		int n = zl_ui_layout_fn(line, (int)strlen(line), f, out, 300, &wd, &rtl);
		printf("%d", wd);
		for (int i = 0; i < n; i++) printf(" %d:%d:%d:%d", out[i].f == f ? out[i].g : -1, out[i].x, out[i].y, out[i].cl);
		printf("\n");
	}
	return 0;
}
