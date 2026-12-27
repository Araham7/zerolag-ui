/* zll_icons.h: zerolag-ui-lite icons, drawn by hand for this project (tools/icons.py).
 * 67 icons of 8x8 and 76 icons of 16x16. Each icon is its own array in flash, so a sketch
 * only pays for the icons it uses (8 bytes for 8x8, 32 bytes for 16x16).
 *   zll_icon(&o, x, y, ZLL_ICON16(home));        16x16
 *   zll_icon(&o, x, y, ZLL_ICON8(wifi));         8x8
 *   zll_icon_big(&o, x, y, ZLL_ICON16(smile), 2); 32x32 (scale 2, 3 or 4) */
#ifndef ZLL_ICONS_H
#define ZLL_ICONS_H
#include "zl_lite.h"
#ifdef __cplusplus
extern "C" {
#endif

#define ZLL_ICON8(name) zll_i8_##name, 8, 8
#define ZLL_ICON16(name) zll_i16_##name, 16, 16

extern const uint8_t zll_i8_wifi[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_bt[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_bell[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_home[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_gear[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_lock[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_heart[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_sun[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_drop[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_temp[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_bolt[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_alarm[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_mail[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_ok[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_no[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_warn[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_play[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_pause[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_music[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_fan[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_up[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_down[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_left[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_right[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_back[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_menu[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_search[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_plus[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_minus[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_power[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_batt_full[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_batt_low[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_plug[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_cloud[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_rain[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_snow[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_moon[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_wind[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_bulb[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_motor[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_key[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_unlock[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_user[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_camera[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_mic[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_speaker[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_mute[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_phone[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_star[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_flag[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_folder[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_file[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_trash[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_edit[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_save[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_refresh[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_download[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_upload[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_calendar[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_smile[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_sad[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_game[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_car[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_leaf[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_fire[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_pin[8] ZLL_PROGMEM;
extern const uint8_t zll_i8_hourglass[8] ZLL_PROGMEM;

extern const uint8_t zll_i16_home[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_menu[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_gear[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_back[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_forward[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_search[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_user[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_users[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_wifi[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_bt[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_signal[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_battery_full[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_battery_half[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_battery_low[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_charging[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_plug[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_power[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_bulb[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_bulb_on[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_fan[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_motor[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_lock[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_unlock[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_key[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_bell[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_mail[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_chat[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_phone[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_camera[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_music[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_play[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_pause[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_stop[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_next[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_volume[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_sun[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_cloud[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_rain[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_snow[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_storm[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_moon[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_thermometer[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_humidity[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_plant[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_fire[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_clock[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_alarm[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_calendar[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_heart[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_star[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_smile[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_laugh[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_sad[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_wink[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_love[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_angry[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_robot[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_car[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_rocket[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_game[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_trophy[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_gift[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_folder[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_file[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_trash[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_check[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_cross[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_warning[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_info[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_question[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_location[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_settings[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_refresh[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_download[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_upload[32] ZLL_PROGMEM;
extern const uint8_t zll_i16_cpu[32] ZLL_PROGMEM;

#ifdef __cplusplus
}
#endif
#endif
