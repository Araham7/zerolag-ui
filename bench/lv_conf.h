/* lv_conf.h: LVGL settings for the comparison only (everything else = LVGL defaults). */
#ifndef LV_CONF_H
#define LV_CONF_H
#ifndef LV_COLOR_DEPTH
#define LV_COLOR_DEPTH 16
#endif
#define LV_USE_OS LV_OS_NONE
#ifndef LV_MEM_SIZE
#define LV_MEM_SIZE (256 * 1024)
#endif
#define LV_USE_LOG 0
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14
#define LV_BUILD_EXAMPLES 0
#define LV_BUILD_DEMOS 0
#define LV_USE_THEME_DEFAULT 1
#endif
