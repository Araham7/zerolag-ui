# Recipes

Short, complete answers to things most apps need. Each block is compiled by the website's build. Copy a function and call it after `zl_ui_init()`.

## Several screens

Clean the screen and build the next one. It works from inside a callback.

```c
#include "zl_ui.h"

static void show_home(void);
static void show_settings(void);

static void go(zl_ui_obj *o, zl_ui_event *e)
{
	void (*next)(void) = o->user ? show_settings : show_home;
	if (e->code == ZL_UI_EV_CLICKED) next();
}

static zl_ui_obj *new_screen(const char *title)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_obj_clean(s);
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 12, 8);
	zl_ui_set_font(zl_ui_label_create(s, title), zl_ui_theme_get()->title);
	return s;
}

static void show_home(void)
{
	static int to_settings;
	zl_ui_set_cb(zl_ui_button_create(new_screen("Home"), "Settings"), go, &to_settings);
}

static void show_settings(void)
{
	zl_ui_set_cb(zl_ui_button_create(new_screen("Settings"), "Back"), go, NULL);
}

void start_app(void) { show_home(); }
```

## An app with a bottom bar

```c
#include "zl_ui.h"

static zl_ui_obj *body;

static void show_page(int n)
{
	static const char *const names[] = { "Home", "Charts", "Settings" };
	zl_ui_obj_clean(body);
	zl_ui_set_font(zl_ui_label_create(body, names[n]), zl_ui_theme_get()->title);
}

static void on_nav(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_VALUE_CHANGED) show_page((int)zl_ui_get_value(o));
}

void build_app(void)
{
	zl_ui_icons_add(&zl_ui_icons_16);          /* the icon set, once */
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 0, 0);

	body = zl_ui_obj_create(s);                /* takes all space above the bar */
	zl_ui_set_size(body, ZL_UI_FILL, 0);
	zl_ui_set_grow(body, 1);
	zl_ui_set_layout(body, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);

	zl_ui_obj *nav = zl_ui_bottomnav_create(s);
	zl_ui_bottomnav_add(nav, ZL_UI_ICON_HOME, "Home");
	zl_ui_bottomnav_add(nav, ZL_UI_ICON_CHART_LINE, "Charts");
	zl_ui_bottomnav_add(nav, ZL_UI_ICON_GEAR, "Settings");
	zl_ui_set_cb(nav, on_nav, NULL);
	show_page(0);
}
```

## Live chart

```c
#include "zl_ui.h"

extern int read_sensor(void);                  /* 0..100 */
static zl_ui_obj *chart;

static void sample(void *user)
{
	(void)user;
	zl_ui_chart_push(chart, 0, (int16_t)read_sensor());    /* the oldest point leaves */
}

void build_chart(zl_ui_obj *parent)
{
	chart = zl_ui_chart_create(parent, ZL_UI_CHART_AREA, 60);
	zl_ui_chart_series(chart, ZL_UI_COLOR_PRIMARY);        /* series 0 */
	zl_ui_chart_range(chart, 0, 100);
	zl_ui_timer_add(1000, sample, NULL);
}
```

For fast signals use the [scope](widgets.md): it draws only a few columns per sample.

## Ask before you delete

```c
#include "zl_ui.h"

extern void erase_everything(void);

static void on_answer(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code != ZL_UI_EV_VALUE_CHANGED) return;
	if (e->param == 1) {                       /* 0 = Cancel, 1 = Delete */
		erase_everything();
		zl_ui_toast_show("Deleted", 1500);
	}
	zl_ui_msgbox_close(o);
}

void ask_delete(void)
{
	zl_ui_set_cb(zl_ui_msgbox_create("Delete all?", "This cannot be undone.", "Cancel\nDelete"), on_answer, NULL);
}
```

## Type a Wi-Fi password

```c
#include "zl_ui.h"

extern void wifi_connect(const char *password);
static zl_ui_obj *password;

static void on_connect(zl_ui_obj *o, zl_ui_event *e)
{
	(void)o;
	if (e->code == ZL_UI_EV_CLICKED) wifi_connect(zl_ui_textarea_get_text(password));
}

void build_wifi(zl_ui_obj *parent)
{
	password = zl_ui_textarea_create(parent, "Password", true);
	zl_ui_textarea_set_password(password, true);
	zl_ui_textarea_set_max(password, 63);
	zl_ui_set_cb(zl_ui_button_create(parent, "Connect"), on_connect, NULL);
	zl_ui_keyboard_create(parent, password);
	zl_ui_focus(password);
}
```

## A PIN before the settings open

```c
#include "zl_ui.h"
#include <string.h>

extern void open_settings(void);

static void on_pin(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code != ZL_UI_EV_READY) return;     /* the check mark button or Enter */
	bool ok = !strcmp(zl_ui_pin_get(o), "2580");   /* keep yours somewhere safer */
	zl_ui_pin_result(o, ok);                   /* wrong: shakes; both empty it */
	if (ok) open_settings();
}

void ask_pin(zl_ui_obj *parent) { zl_ui_set_cb(zl_ui_pin_create(parent, 4), on_pin, NULL); }
```

## Let the user pick a theme

```c
#include "zl_ui.h"

static void on_theme(zl_ui_obj *o, zl_ui_event *e)
{
	if (e->code == ZL_UI_EV_VALUE_CHANGED) zl_ui_use_theme((uint8_t)zl_ui_get_selected(o));
}

void add_theme_picker(zl_ui_obj *parent)
{
	zl_ui_set_cb(zl_ui_dropdown_create(parent, zl_ui_theme_names(), ZL_UI_THEME_DARK), on_theme, NULL);
}
```

## Hindi, Urdu and Bangla

```c
#include "zl_ui.h"

void build_languages(zl_ui_obj *parent)
{
	zl_ui_font_add(&zl_ui_font_deva_16);       /* Hindi */
	zl_ui_font_add(&zl_ui_font_arab_16);       /* Urdu, right to left */
	zl_ui_font_add(&zl_ui_font_beng_16);       /* Bangla */
	zl_ui_label_create(parent, "मोटर चालू है");
	zl_ui_label_create(parent, "موٹر چل رہی ہے");
	zl_ui_label_create(parent, "মোটর চালু আছে");
}
```

These fonts are big. [languages.md](languages.md#a-font-with-only-your-apps-text-the-big-saving) shows how to make a small one with only the letters your app uses.

## A CiA 402 motor drive

The faceplate knows the states of the drive. You carry the words between it and your fieldbus (EtherCAT, CANopen).

```c
#include "zl_ui.h"

extern uint16_t bus_statusword(void);          /* object 0x6041 */
extern int32_t bus_actual_speed(void);
extern void bus_send(uint16_t controlword, int32_t target);   /* 0x6040 and the target */
static zl_ui_obj *drive;

void build_drive(zl_ui_obj *parent) { drive = zl_ui_drive_create(parent, "Conveyor", 0, 3000, "rpm"); }

/* in every cycle of your bus task's data exchange (the same thread as the UI) */
void drive_cycle(void)
{
	zl_ui_drive_update(drive, bus_statusword(), bus_actual_speed());
	bus_send(zl_ui_drive_control(drive), zl_ui_get_value(drive));
}
```

This is an operating panel, **not a safety function**. An emergency stop needs its own hardware.

## Make your own widget

```c
#include "zl_ui.h"

typedef struct { zl_ui_obj o; uint8_t level; } bars_t;     /* starts with zl_ui_obj */

static void bars_draw(zl_ui_obj *o, zl_ui_draw *d)
{
	const bars_t *b = (const bars_t *)o;
	const zl_ui_theme *t = zl_ui_theme_get();
	int w = zl_ui_width(o) / 5;
	for (int i = 0; i < 5; i++) {
		zl_ui_area a = { (zl_coord)(o->a.x0 + i * w), (zl_coord)(o->a.y1 - (i + 1) * zl_ui_height(o) / 5),
		                 (zl_coord)(o->a.x0 + i * w + w - 2), o->a.y1 };
		zl_ui_draw_rect(d, &a, i < b->level ? t->primary : t->surface2, 255, 2);
	}
}
static void bars_init(zl_ui_obj *o) { o->w = 60; o->h = 30; }

static const zl_ui_class bars_class = { .name = "bars", .size = sizeof(bars_t), .init = bars_init, .draw = bars_draw };

zl_ui_obj *bars_create(zl_ui_obj *parent) { return zl_ui_obj_make(&bars_class, parent); }
void bars_set(zl_ui_obj *o, uint8_t level) { ((bars_t *)o)->level = level; zl_ui_invalidate(o); }
```
