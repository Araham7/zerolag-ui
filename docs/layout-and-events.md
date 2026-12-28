# Layout and events

Two things turn widgets into an app: where they sit, and what happens when somebody touches them. Every example on this page is compiled by the website's build, so you can copy it as it is.

## A screen as a column

Give the screen (or any container) a layout, and its children place themselves. You write no coordinates, so the same code fits a 240 px and a 480 px screen.

```c
#include "zl_ui.h"

void build_form(void)
{
	zl_ui_obj *s = zl_ui_screen();
	zl_ui_set_layout(s, ZL_UI_LAYOUT_COLUMN, ZL_UI_PLACE_START, ZL_UI_PLACE_STRETCH, false);
	zl_ui_set_pad(s, 12, 8);                   /* 12 px to the edge, 8 px between children */

	zl_ui_label_create(s, "Pump 1");
	zl_ui_slider_create(s, 0, 100, 40);
	zl_ui_button_create(s, "Start");
}
```

`zl_ui_set_layout(o, layout, place, cross, wrap)`:

| Argument | Values |
|---|---|
| layout | `ZL_UI_LAYOUT_ROW`, `ZL_UI_LAYOUT_COLUMN`, `ZL_UI_LAYOUT_NONE` |
| place: along the line | `START`, `CENTER`, `END`, `BETWEEN`, `EVENLY` |
| cross: across the line | `START`, `CENTER`, `END`, `STRETCH` |
| wrap | `true` = go on in a new line when full |

## Rows in a column

A plain container with a row layout puts widgets side by side. `zl_ui_set_grow` shares the free space.

```c
#include "zl_ui.h"

static zl_ui_obj *row(zl_ui_obj *parent)
{
	zl_ui_obj *r = zl_ui_obj_create(parent);
	zl_ui_set_size(r, ZL_UI_FILL, ZL_UI_CONTENT);
	zl_ui_set_layout(r, ZL_UI_LAYOUT_ROW, ZL_UI_PLACE_START, ZL_UI_PLACE_CENTER, false);
	return r;
}

void build_buttons(zl_ui_obj *parent)
{
	zl_ui_obj *r = row(parent);
	zl_ui_set_grow(zl_ui_button_create(r, "Cancel"), 1);   /* one part */
	zl_ui_set_grow(zl_ui_button_create(r, "Save"), 2);     /* two parts: twice as wide */
}
```

## A grid

![A dashboard in a grid, and the same from right to left](../screenshots/grid.png)

```c
#include "zl_ui.h"

void screen(zl_ui_obj *parent)
{
	static const zl_coord cols[] = { ZL_UI_FR(1), ZL_UI_FR(1), 80 };       /* two equal parts, then 80 px */
	static const zl_coord rows[] = { ZL_UI_CONTENT, ZL_UI_FR(1) };
	zl_ui_set_grid(parent, cols, 3, rows, 2);
	zl_ui_label_create(parent, "Speed");                                   /* the next free cell */
	zl_ui_obj *b = zl_ui_button_create(parent, "Stop");
	zl_ui_set_cell(b, 1, 0, 2, 1);                                         /* column 1, row 0, 2 columns, 1 row */
	zl_ui_set_cell_place(b, ZL_UI_PLACE_END, ZL_UI_PLACE_CENTER);
}
```

Columns and rows are in px, `ZL_UI_PCT`, `ZL_UI_CONTENT` (as big as what is in it) or `ZL_UI_FR(n)` (n parts of what is left). Rows you do not give are as high as their content. The space between cells is the gap of `zl_ui_set_pad`.

`zl_ui_set_margin(o, left, top, right, bottom)` keeps space around one widget; `zl_ui_set_min_size`, `zl_ui_set_max_size` limit it (0 = no limit).

## Right to left

`zl_ui_set_rtl(zl_ui_screen(), true)` mirrors the places of everything inside: for Urdu, Arabic and Hebrew. It works with rows, columns, grids and fixed positions. What a widget draws itself (a slider, a chart) stays. Urdu and Arabic text runs from right to left by itself, also without this.

## Sizes

| Size | Means |
|---|---|
| `120` | pixels |
| `ZL_UI_PCT(50)` | half of the parent |
| `ZL_UI_FILL` | all of the parent |
| `ZL_UI_CONTENT` | as big as its text or children |

To place one child on its own, for example a round button over a list:

```c
#include "zl_ui.h"

void add_float(zl_ui_obj *screen)
{
	zl_ui_obj *b = zl_ui_button_create(screen, "+");
	zl_ui_button_set_kind(b, ZL_UI_BTN_ROUND);
	zl_ui_set_at(b, ZL_UI_AT_BOTTOM_RIGHT, -12, -12);
}
```

## Events

Give a widget your function with `zl_ui_set_cb`. It gets every event of that widget; look at `e->code`.

```c
#include "zl_ui.h"

static void on_start(zl_ui_obj *o, zl_ui_event *e)
{
	bool *running = o->user;                   /* what you gave to zl_ui_set_cb */
	if (e->code != ZL_UI_EV_CLICKED) return;
	*running = !*running;
	zl_ui_label_set_text(zl_ui_button_label(o), *running ? "Stop" : "Start");
	zl_ui_button_set_kind(o, *running ? ZL_UI_BTN_DANGER : ZL_UI_BTN_FILLED);
}

void add_start(zl_ui_obj *parent)
{
	static bool running;
	zl_ui_set_cb(zl_ui_button_create(parent, "Start"), on_start, &running);
}
```

| Event | When |
|---|---|
| `ZL_UI_EV_CLICKED` | pressed and let go on the widget (or ENTER on the focused one) |
| `ZL_UI_EV_VALUE_CHANGED` | the user changed a slider, switch, dropdown, tab, text... |
| `ZL_UI_EV_LONG_PRESSED` | held for half a second |
| `ZL_UI_EV_LONG_REPEAT` | then ten times a second while it is held (a + button that keeps counting) |
| `ZL_UI_EV_DOUBLE_CLICKED`, `TRIPLE_CLICKED` | the second and third click within 0.35 s, after their `CLICKED` |
| `ZL_UI_EV_SWIPE` | a quick straight stroke; `e->param` is `ZL_UI_SWIPE_LEFT`, `RIGHT`, `UP` or `DOWN`. It goes to the widget under the finger and to all around it, so one callback on the screen sees every swipe. Not sent when a list scrolled or a slider moved |
| `ZL_UI_EV_HOVER_IN`, `HOVER_OUT` | a mouse is over the widget, or left it (your port calls `zl_ui_hover(x, y)`) |
| `ZL_UI_EV_PINCH`, `ROTATE` | two fingers: `e->param` is the zoom since they came down (256 = 100 %, 0 = they came down now) or the turn in tenths of a degree. Like a swipe it goes to the widget and all around it. Your port calls `zl_ui_touch(x, y, fingers)` instead of `zl_ui_pointer` |
| `ZL_UI_EV_SCREEN_LOADED` | to a new screen when it is completely there |
| `ZL_UI_EV_PRESSED`, `PRESSING`, `RELEASED` | the finger, step by step |
| `ZL_UI_EV_READY` | input is complete: PIN typed, swipe finished, ENTER in a text area |
| `ZL_UI_EV_CANCEL` | closed or went back: app bar icon, alert banner, notification |
| `ZL_UI_EV_KEY` | a key; `e->key` |
| `ZL_UI_EV_FOCUSED`, `DEFOCUSED` | the focus came or left |

Deleting widgets inside a callback is safe, also the one that is sending the event.

## Go to another screen

`zl_ui_screen_load(scr)` changes at once. With a movement:

```c
#include "zl_ui.h"

static zl_ui_obj *settings;

static void on_swipe(zl_ui_obj *o, zl_ui_event *e)
{
	(void)o;
	if (e->code == ZL_UI_EV_SWIPE && e->param == ZL_UI_SWIPE_LEFT)
		zl_ui_screen_load_anim(settings, ZL_UI_SCR_MOVE_LEFT, 250, false);
}

void screen(zl_ui_obj *parent)
{
	settings = zl_ui_screen_create();
	zl_ui_label_create(settings, "Settings");
	zl_ui_label_create(parent, "Swipe to the left");
	zl_ui_set_cb(parent, on_swipe, NULL);
}
```

![Six movements, halfway](../screenshots/screen-moves.png)

| Movement | What you see |
|---|---|
| `ZL_UI_SCR_MOVE_LEFT` (`RIGHT`, `UP`, `DOWN`) | both screens move |
| `ZL_UI_SCR_OVER_LEFT` ... | the new screen comes over the old one |
| `ZL_UI_SCR_AWAY_LEFT` ... | the old screen leaves and shows the new one |
| `ZL_UI_SCR_FADE` | the new one appears slowly |

The last argument `true` deletes the old screen when it is gone. Until the movement is over nothing reacts to touch. Every step draws the whole screen: over a slow SPI bus use a short time (150 ms) or none.

## Several animations as one

```c
#include "zl_ui.h"

static zl_ui_timeline intro;

void screen(zl_ui_obj *parent)
{
	static zl_ui_step s[2];
	zl_ui_obj *a = zl_ui_arctext_create(parent, "ZEROLAG", 180, false);
	uint8_t soft = zl_ui_ease_curve(0, 0.42f, 0, 0.2f, 1);                 /* as cubic-bezier() in CSS */
	s[0] = (zl_ui_step){ a, zl_ui_arctext_set_angle, 180, 270, 0, 600, soft };          /* from, to, at ms, for ms */
	s[1] = (zl_ui_step){ a, zl_ui_arctext_set_angle, 270, 260, 900, 200, ZL_UI_EASE_BACK };
	intro.steps = s; intro.n = 2;
	zl_ui_timeline_play(&intro, false, false);                             /* backwards, again and again */
}
```

`zl_ui_timeline_seek(&t, ms)` shows one moment (bind it to a slider), `zl_ui_timeline_stop` ends it; stop it before you delete its widgets.

## How fast is it

`zl_ui_monitor(true)` shows pictures a second, pixels, the time of the last picture (after `zl_ui_set_clock_us`) and the memory in use, over everything in the corner. `zl_ui_snapshot(widget, ZL_UI_FMT_RGB565, buffer, bytes)` gives you a picture of a widget with everything in it.

## Variables

Bind widgets to a variable of yours. Change it from your code and every widget shows it; when the user moves a bound widget, the variable gets the value and the others follow.

```c
#include "zl_ui.h"

static zl_ui_var speed = { 40 }, temp = { 235, 1 };   /* 235 with 1 decimal is 23.5 */

void screen(zl_ui_obj *parent)
{
	zl_ui_bind_value(zl_ui_slider_create(parent, 0, 100, 0), &speed);
	zl_ui_bind_value(zl_ui_arc_create(parent, 0, 100, 0), &speed);
	static zl_ui_var *const v[] = { &speed, &temp };
	zl_ui_bind_text(zl_ui_label_create(parent, ""), zl_ui_label_set_text, "{0} rpm, {1} °C", v, 2);
	zl_ui_bind_show(zl_ui_label_create(parent, "Too fast!"), &speed, ZL_UI_MORE, 80);
}

void new_reading(int t) { zl_ui_var_set(&temp, t); }  /* the text changes by itself */
```

`zl_ui_bind_value` works with value widgets, switches and checkboxes (0 / 1), dropdowns, rollers and tabs (the chosen item) and LEDs. `zl_ui_bind_enable` is like `zl_ui_bind_show` for enabled. A variable can hold a text: `zl_ui_var_set_text(&v, "Fan")`. `speed.changed` is a function that is called after every change. A binding goes away with its widget; the variable stays.

## Several languages

```c
#include "zl_ui.h"

static const char *const t_speed[] = { "गति", "Velocidad" }, *const t_stop[] = { "रोकें", "Alto" };
static const zl_ui_translation texts[] = { { "Speed", t_speed }, { "Stop", t_stop } };

void screen(zl_ui_obj *parent)
{
	zl_ui_tr_table(texts, 2);
	zl_ui_tr_use(1);                                   /* 0 = as in the code, 1 = Hindi, 2 = Spanish */
	zl_ui_label_create(parent, zl_ui_tr("Speed"));
	zl_ui_button_create(parent, zl_ui_tr("Stop"));
}
```

After `zl_ui_tr_use` build the screen again. A language with its own letters needs its fonts: see [languages.md](languages.md).

## Change widgets from your code

Set the value; zerolag-ui redraws only what changed. There is no "update" call.

```c
#include "zl_ui.h"

extern int read_temperature(void);             /* your sensor */
static zl_ui_obj *gauge;

static void every_second(void *user)
{
	(void)user;
	zl_ui_set_value(gauge, read_temperature(), true);      /* true = move there smoothly */
}

void build_gauge(zl_ui_obj *parent)
{
	gauge = zl_ui_gauge_create(parent, 0, 100, 20, "C");
	zl_ui_timer_add(1000, every_second, NULL);
}
```

Call zerolag-ui from **one** task or thread. From an interrupt or another task, only store the value and let a timer show it.

## Buttons and encoders instead of touch

`zl_ui_focus_group(dialog)` keeps NEXT and PREV inside one object, for example one page of an encoder menu; `NULL` ends it.

`zl_ui_key()` takes keys. `ZL_UI_KEY_NEXT` and `ZL_UI_KEY_PREV` move the focus, `LEFT` / `RIGHT` change a value, `ENTER` clicks.

```c
#include "zl_ui.h"

/* call it with the steps since the last time, and true when the knob was pushed */
void on_encoder(int steps, bool pushed)
{
	for (; steps > 0; steps--) zl_ui_key(ZL_UI_KEY_NEXT);
	for (; steps < 0; steps++) zl_ui_key(ZL_UI_KEY_PREV);
	if (pushed) zl_ui_key(ZL_UI_KEY_ENTER);
}
```

More about how this works inside: [How zerolag-ui works](design.md).
