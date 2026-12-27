/* What to add to CubeMX's main.c (inside the USER CODE blocks). */
#include "zerolag_ui.h"
void zl_ui_stm32_start(void);
void zl_ui_stm32_loop(void);

void app_ui(void)               /* call after MX_..._Init() */
{
	zl_ui_stm32_start();
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 8, 8);
	zl_ui_label_create(s, "Motor speed");
	zl_ui_slider_create(s, 0, 3000, 1200);
	zl_ui_button_create(s, "Start");
	for (;;) zl_ui_stm32_loop();
}
