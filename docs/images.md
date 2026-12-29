# Images

An image is a `zl_ui_image_dsc`: width, height, format and the pixels, usually a `const` array in flash. zerolag-ui draws it as it is, with no decoder and no extra RAM.

```c
static const uint16_t logo_px[48 * 48] = { 0xffff, ... };
static const zl_ui_image_dsc logo = { 48, 48, ZL_UI_IMG_RGB565, logo_px };
zl_ui_obj *im = zl_ui_image_create(screen, &logo);
```

**Make the array from a picture:** open it in [zerolag-ui Studio](https://araham7.github.io/zerolag-ui-studio/) → **Images** (JPG, PNG, WebP, GIF, BMP, SVG, PDF and more). Resize, crop and turn it there, pick a format, and it comes with the exported code or as a `.h` file.

## Which format?

```mermaid
flowchart TD
    A["Picture"] --> B{"One colour?<br/>(icon, logo)"}
    B -- yes --> C["A8 smooth edges<br/>A1 smallest"]
    B -- no --> D{"See-through parts?"}
    D -- yes --> E["I4 / I8 palette with alpha<br/>ARGB8888 best"]
    D -- no --> F{"Photo?"}
    F -- yes --> G["RGB565"]
    F -- "no: drawing, few colours" --> H["I4 / I8 palette"]
```

| Format | Bits per pixel | 100 x 100 px | For |
|---|---|---|---|
| `ZL_UI_IMG_ARGB8888` | 32 | 40,000 B | colours with smooth see-through edges |
| `ZL_UI_IMG_RGB888` | 24 | 30,000 B | photos on a 24-bit screen |
| `ZL_UI_IMG_RGB565` | 16 | 20,000 B | photos on the usual SPI screens; fastest |
| `ZL_UI_IMG_I8` | 8 + 1024 B palette | 11,024 B | up to 256 colours, alpha per colour |
| `ZL_UI_IMG_RGB332` | 8 | 10,000 B | 256 fixed colours, no palette |
| `ZL_UI_IMG_L8` | 8 | 10,000 B | gray |
| `ZL_UI_IMG_A8` | 8 | 10,000 B | one colour (tint) with smooth edges |
| `ZL_UI_IMG_I4` | 4 + 64 B | 5,064 B | drawings and icons, 16 colours |
| `ZL_UI_IMG_I2` | 2 + 16 B | 2,516 B | 4 colours |
| `ZL_UI_IMG_I1` | 1 + 8 B | 1,308 B | 2 colours |
| `ZL_UI_IMG_A1` | 1 | 1,300 B | one colour (tint), no smooth edges |

- In the packed formats the left pixel is in the highest bits, and every row starts on a new byte. A palette colour is 4 bytes: blue, green, red, alpha.
- `zl_ui_image_set_tint(im, colour)`: the colour of an A8 / A1 image (else the text colour). A colour image is mixed half with it.
- `zl_ui_image_pixel(&img, x, y)` reads one pixel of any format as `0xAARRGGBB`.

## Animation

```c
static const zl_ui_image_dsc frames[8] = { { 64, 64, ZL_UI_IMG_I4, f0 }, ... };
static const uint16_t ms[8] = { 100, 100, 80, ... };      /* how long each one stays; NULL = 100 */
zl_ui_image_set_frames(im, frames, ms, 8, true);          /* true: again and again */
```

Only the picture's area is drawn again, and only when the frame changes. Each frame needs its own flash: 8 frames of 64 x 64 in I4 are about 17 KB. A GIF opened in Studio is exported this way.

## Packed pictures

`ZL_UI_IMG_RLE565`, `ZL_UI_IMG_RLE_I8` and `ZL_UI_IMG_RLE8888` hold the same pixels as RGB565, I8 and ARGB8888, with equal neighbours written once. A drawing, a logo or a screenshot gets 3 to 20 times smaller; a photo can get bigger. They are drawn directly from flash, with no memory. zerolag-ui Studio makes them (Images → Format → packed) and shows the real size.

## Picture files

PNG, JPG, GIF, BMP and WebP can also be read on the board, from an SD card or flash: [files.md](files.md).
