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
| `ZL_UI_EV_PRESSED`, `PRESSING`, `RELEASED` | the finger, step by step |
| `ZL_UI_EV_READY` | input is complete: PIN typed, swipe finished, ENTER in a text area |
| `ZL_UI_EV_CANCEL` | closed or went back: app bar icon, alert banner, notification |
| `ZL_UI_EV_KEY` | a key; `e->key` |
| `ZL_UI_EV_FOCUSED`, `DEFOCUSED` | the focus came or left |

Deleting widgets inside a callback is safe, also the one that is sending the event.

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
