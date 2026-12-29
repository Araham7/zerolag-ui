# Gallery: every zerolag-ui screen

All pictures here are made by the code itself, on the PC simulator (`make screens`), with the same small draw buffer a microcontroller would use. Nothing is drawn by hand or edited.

- **Phone size**: 480x800, 32-bit color (ZeroLag OS, Raspberry Pi)
- **ESP32 size**: 240x320, 16-bit color (ILI9341 / ST7789 screens); the theme picks smaller padding and fonts by itself
- **Lite edition**: 128x64 1-bit OLED (Arduino Uno / Nano / Mega), drawn 4 times bigger

The same widgets and themes can be laid out by drag and drop in [zerolag-ui Studio](https://github.com/Araham7/zerolag-ui-studio).

## First app (tutorial 00)

![hello](../screenshots/hello.png)

## 20 themes

The same screen in every ready theme, switched while the app runs. Details and each theme bigger: [themes.md](themes.md).

![All themes](../screenshots/themes-all.png)

## Google Fonts

Fonts made by `tools/google-font.py` from their name ([google-fonts.md](google-fonts.md)): Latin fonts, other scripts, and every widget in Poppins.

| | | |
|---|---|---|
| ![Latin fonts](../screenshots/google-fonts-1-latin.png) | ![Other scripts](../screenshots/google-fonts-2-scripts.png) | ![Widgets in Poppins](../screenshots/google-fonts-3-widgets.png) |

## Full edition: 93 widgets

### Basic widgets: label, buttons, checkbox, radio, switch, LED, badge, chip, card, icon, avatar, divider, line

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![01-basic phone](../screenshots/phone-01-basic.png) | ![01-basic esp32](../screenshots/esp32-01-basic.png) |

### Values: slider, range, bar, arc, knob, progress ring, spin box, rating, segmented, stepper, color picker, joystick, spinner, level meter

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![02-values phone](../screenshots/phone-02-values.png) | ![02-values esp32](../screenshots/esp32-02-values.png) |

### Text: text area, keyboard, button grid

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![03-text phone](../screenshots/phone-03-text.png) | ![03-text esp32](../screenshots/esp32-03-text.png) |

### Lists: list with sections, dropdown, roller, accordion

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![04-lists phone](../screenshots/phone-04-lists.png) | ![04-lists esp32](../screenshots/esp32-04-lists.png) |

### Tab view, status bar, page dots

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![05-tabs phone](../screenshots/phone-05-tabs.png) | ![05-tabs esp32](../screenshots/esp32-05-tabs.png) |

### Menu with pages, window

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![06-menu-window phone](../screenshots/phone-06-menu-window.png) | ![06-menu-window esp32](../screenshots/esp32-06-menu-window.png) |

### Popups: message box, toast, tooltip, open dropdown

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![07-popups phone](../screenshots/phone-07-popups.png) | ![07-popups esp32](../screenshots/esp32-07-popups.png) |

### Charts: line, area, bar, sparkline, pie and donut, heatmap

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![08-charts phone](../screenshots/phone-08-charts.png) | ![08-charts esp32](../screenshots/esp32-08-charts.png) |

### Gauges: gauge, scale, analog clock, 7-segment, battery, signal, thermometer, compass

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![09-gauges phone](../screenshots/phone-09-gauges.png) | ![09-gauges esp32](../screenshots/esp32-09-gauges.png) |

### Table and calendar

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![10-table-calendar phone](../screenshots/phone-10-table-calendar.png) | ![10-table-calendar esp32](../screenshots/esp32-10-table-calendar.png) |

### Readings and notices: marquee, big number, alert banner, scroll bar

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![12-notices phone](../screenshots/phone-12-notices.png) | ![12-notices esp32](../screenshots/esp32-12-notices.png) |
| ![12-notices phone dark](../screenshots/phone-12-notices-dark.png) | ![12-notices esp32 dark](../screenshots/esp32-12-notices-dark.png) |

Moving (`demos/notices.c`): the marquee in English, Hindi and Urdu, and only the changed digit of the big number is drawn again.

![Moving](../screenshots/notices.gif)

### App shell: app bar, settings rows, tiles, bottom navigation, notification shade

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![13-app-shell phone](../screenshots/phone-13-app-shell.png) | ![13-app-shell esp32](../screenshots/esp32-13-app-shell.png) |
| ![13-app-shell phone dark](../screenshots/phone-13-app-shell-dark.png) | ![13-app-shell esp32 dark](../screenshots/esp32-13-app-shell-dark.png) |
| ![14-shade phone](../screenshots/phone-14-shade.png) | ![14-shade esp32](../screenshots/esp32-14-shade.png) |
| ![14-shade phone dark](../screenshots/phone-14-shade-dark.png) | ![14-shade esp32 dark](../screenshots/esp32-14-shade-dark.png) |

### Machine and door panels: PIN entry, swipe to unlock, tanks, alarm list, log view

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![15-lock phone](../screenshots/phone-15-lock.png) | ![15-lock esp32](../screenshots/esp32-15-lock.png) |
| ![15-lock phone dark](../screenshots/phone-15-lock-dark.png) | ![15-lock esp32 dark](../screenshots/esp32-15-lock-dark.png) |
| ![16-machine phone](../screenshots/phone-16-machine.png) | ![16-machine esp32](../screenshots/esp32-16-machine.png) |
| ![16-machine phone dark](../screenshots/phone-16-machine-dark.png) | ![16-machine esp32 dark](../screenshots/esp32-16-machine-dark.png) |

### Live signals and motor drive: scope, strip chart, CiA 402 drive panel

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![17-scope phone](../screenshots/phone-17-scope.png) | ![17-scope esp32](../screenshots/esp32-17-scope.png) |
| ![17-scope phone dark](../screenshots/phone-17-scope-dark.png) | ![17-scope esp32 dark](../screenshots/esp32-17-scope-dark.png) |
| ![18-drive phone](../screenshots/phone-18-drive.png) | ![18-drive esp32](../screenshots/esp32-18-drive.png) |
| ![18-drive phone dark](../screenshots/phone-18-drive-dark.png) | ![18-drive esp32 dark](../screenshots/esp32-18-drive-dark.png) |
| ![19-codes phone](../screenshots/phone-19-codes.png) | ![19-codes esp32](../screenshots/esp32-19-codes.png) |
| ![19-codes phone dark](../screenshots/phone-19-codes-dark.png) | ![19-codes esp32 dark](../screenshots/esp32-19-codes-dark.png) |
| ![20-looks phone](../screenshots/phone-20-looks.png) | ![20-looks esp32](../screenshots/esp32-20-looks.png) |
| ![20-looks phone dark](../screenshots/phone-20-looks-dark.png) | ![20-looks esp32 dark](../screenshots/esp32-20-looks-dark.png) |
| ![21-more phone](../screenshots/phone-21-more.png) | ![21-more esp32](../screenshots/esp32-21-more.png) |
| ![21-more phone dark](../screenshots/phone-21-more-dark.png) | ![21-more esp32 dark](../screenshots/esp32-21-more-dark.png) |

Screens that move, halfway:

![Six movements, halfway](../screenshots/screen-moves.png)

### Icons made from SVG files (or React icons)

Our own drawings from `demos/svg`, made into icons by `tools/svg-icons.py` ([how](react-icons.md)).

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![SVG icons phone](../screenshots/phone-svg-icons.png) | ![SVG icons esp32](../screenshots/esp32-svg-icons.png) |
| ![SVG icons phone dark](../screenshots/phone-svg-icons-dark.png) | ![SVG icons esp32 dark](../screenshots/esp32-svg-icons-dark.png) |

### Dark theme

| Phone 480x800 | ESP32 240x320 |
|---|---|
| ![11-dark-theme phone](../screenshots/phone-11-dark-theme.png) | ![11-dark-theme esp32](../screenshots/esp32-11-dark-theme.png) |

## Icons: 194 own icons, 16 and 24 px

Made by `demos/icons.c`. All names: [icons.md](icons.md).

| Phone 480x800, 24 px | ESP32 240x320, 16 px |
|---|---|
| ![icons phone](../screenshots/phone-icons.png) | ![icons esp32](../screenshots/esp32-icons.png) |
| ![icons in use phone](../screenshots/phone-icons-in-use.png) | ![icons in use esp32](../screenshots/esp32-icons-in-use.png) |
| ![icons in use phone dark](../screenshots/phone-icons-in-use-dark.png) | ![icons in use esp32 dark](../screenshots/esp32-icons-in-use-dark.png) |

## Languages: Hindi, Bangla, Urdu and 20 more

Made by `demos/languages.c` (480x800). Hindi conjuncts and matras, Bangla, Urdu right to left with joining letters, and one page with 20 languages. More in [languages.md](languages.md).

| Hindi | Bangla |
|---|---|
| ![Hindi](../screenshots/lang-01-hindi.png) | ![Bangla](../screenshots/lang-02-bangla.png) |

| Urdu | 20 languages |
|---|---|
| ![Urdu](../screenshots/lang-03-urdu.png) | ![World](../screenshots/lang-04-world.png) |

| Urdu Nastaliq |
|---|
| ![Urdu Nastaliq](../screenshots/lang-05-nastaliq.png) |

| Chinese, Japanese, Korean |
|---|
| ![CJK](../screenshots/lang-06-cjk.png) |

| Thai, lines broken between words |
|---|
| ![Thai](../screenshots/lang-07-thai.png) | ![Sinhala, Burmese, Khmer, Lao, Tibetan](../screenshots/lang-08-southeast.png) |

## Effects and 3D

| Turned, blurred, faded, glass, blend, mask | 3D shapes |
|---|---|
| ![Effects](../screenshots/effects.png) | ![3D](../screenshots/shapes-3d.png) |

## Drawn by the GPU (OpenGL ES 2)

The same pages drawn by the OpenGL ES 2 renderer instead of the CPU (Mesa llvmpipe on a PC). They match the CPU pictures above. More in [gpu.md](gpu.md).

| Values | Charts | Gauges |
|---|---|---|
| ![GPU values](../screenshots/gpu-02-values.png) | ![GPU charts](../screenshots/gpu-08-charts.png) | ![GPU gauges](../screenshots/gpu-09-gauges.png) |

## Lite edition: Arduino Uno / Nano / Mega, 128x64 OLED

51 widgets on a 1-bit OLED, drawn 4 times bigger. Widget list and sizes: [lite.md](lite.md).

| | |
|---|---|
| ![1-menu](../screenshots/lite-1-menu.png) | ![2-controls](../screenshots/lite-2-controls.png) |
| Menu: inverted title, signal, battery, list with scroll bar | Controls: check box, toggle, radio, slider, button |
| ![3-dashboard](../screenshots/lite-3-dashboard.png) | ![4-gauge](../screenshots/lite-4-gauge.png) |
| Dashboard: icon, spinner, numbers, sparkline, bar | Gauge, big number, frame, progress text |
| ![05-navigation](../screenshots/lite-05-navigation.png) | ![06-time](../screenshots/lite-06-time.png) |
| Tabs, spin box, roller (being turned), page dots | Status bar with time, analog and digital clock, LEDs, marquee text |
| ![07-calendar](../screenshots/lite-07-calendar.png) | ![08-dials](../screenshots/lite-08-dials.png) |
| Month calendar, picking a day | Knob, compass, thermometer |
| ![09-charts](../screenshots/lite-09-charts.png) | ![10-table](../screenshots/lite-10-table.png) |
| Line chart with grid and last value, bar chart | Table with header row, scroll bar, stepper |
| ![11-text-entry](../screenshots/lite-11-text-entry.png) | ![12-message-box](../screenshots/lite-12-message-box.png) |
| Text input and key pad | Message box over a list |
| ![13-toast](../screenshots/lite-13-toast.png) | ![14-symbols-alert](../screenshots/lite-14-symbols-alert.png) |
| Toast after the delete | 20 hand drawn symbols, blinking alert banner |
| ![15-meters](../screenshots/lite-15-meters.png) | ![16-inverted](../screenshots/lite-16-inverted.png) |
| 7-segment digits, level meters with peak, vertical bar | The whole screen inverted (zll_set_inverted) |

### Lite icons: 67 of 8x8 and 192 of 16x16

![8x8 icons](../screenshots/lite-icons-8.png)

![16x16 icons](../screenshots/lite-icons-16.png)

| | |
|---|---|
| ![](../screenshots/lite-17-icons-8x8.png) | ![](../screenshots/lite-18-icons-16x16-1.png) |
| All 8x8 icons on the OLED | 16x16 icons, page 1 |
| ![](../screenshots/lite-18-icons-16x16-2.png) | ![](../screenshots/lite-18-icons-16x16-3.png) |
| page 2 | page 3 |
| ![](../screenshots/lite-18-icons-16x16-4.png) | ![](../screenshots/lite-19-big-icons.png) |
| page 4 | icons at 2x and 3x |
| ![](../screenshots/lite-20-icon-menu.png) | |
| icon menu (`Icon_Room_Menu`) | |
| ![](../screenshots/lite-21-tiles.png) | ![](../screenshots/lite-22-pin.png) |
| on / off tiles and icon bar | PIN entry |
| ![](../screenshots/lite-23-plant.png) | |
| tanks and log | |

Make them again: `make screens` (writes `screenshots/`). The widget list with functions is in [widgets.md](widgets.md) and [lite.md](lite.md).
