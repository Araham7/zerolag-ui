/* shape-trace.c: used by tools/make-script-font.py --text. Shapes each line of stdin with one
 * font and prints either every glyph the shaper used on the way (mode "trace"), or the final
 * glyphs and positions per line (mode "dump", to check a cut-down font against the full one).
 * Built with -DZL_UI_SHAPE_TRACE -DFONT=zl_ui_font_..., never part of the library. */
#include "zl_ui_int.h"
#include <stdio.h>
#include <string.h>

extern const zl_ui_font FONT;
static unsigned char used[65536];
void zl_ui_shape_trace(uint16_t g) { used[g] = 1; }

int main(int argc, char **argv)
{
	bool dump = argc > 1 && !strcmp(argv[1], "dump");
	zl_ui_font_add(&FONT);
	static zl_ui_pg out[ZL_UI_SHAPE_MAX + 32];
	static char line[8192];
	while (fgets(line, sizeof line, stdin)) {
		line[strcspn(line, "\n")] = 0;
		/* shape it in pieces like the library does (one line at a time, at most ZL_UI_SHAPE_MAX) */
		int32_t w; bool rtl;
		int n = zl_ui_layout_fn(line, (int)strlen(line), &FONT, out, ZL_UI_SHAPE_MAX + 32, &w, &rtl);
		for (int i = 0; i < n; i++) if (out[i].f == &FONT) used[out[i].g] = 1;
		if (dump) {
			printf("%d", (int)w);
			for (int i = 0; i < n; i++) if (out[i].f == &FONT) printf(" %d:%d:%d", out[i].g, (int)out[i].x, (int)out[i].y);
			printf("\n");
		}
	}
	if (!dump) for (int g = 0; g < 65536; g++) if (used[g]) printf("%d\n", g);
	return 0;
}
