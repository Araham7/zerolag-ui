/* zl_ui_ppa.c: ESP32-P4 PPA backend for zerolag-ui (see zl_ui_ppa.h). Every call waits
 * for the PPA (blocking mode), so the CPU and the PPA never draw the same pixels at once. */
#include "zl_ui_ppa.h"
#include "driver/ppa.h"

static ppa_client_handle_t fill_c, blend_c;
static uint32_t buf_size;

static bool fill(const zl_ui_gpu *g, zl_ui_draw *d, const zl_ui_area *a, zl_color c, uint8_t opa)
{
	(void)g;
	if (opa < 254 || d->fmt == ZL_UI_FMT_RGB565_SWAP) return false;
	ppa_fill_oper_config_t f = { 0 };
	f.out.buffer = d->buf;
	f.out.buffer_size = buf_size;
	f.out.pic_w = (uint32_t)(d->buf_a.x1 - d->buf_a.x0);
	f.out.pic_h = (uint32_t)(d->buf_a.y1 - d->buf_a.y0);
	f.out.block_offset_x = (uint32_t)(a->x0 - d->buf_a.x0);
	f.out.block_offset_y = (uint32_t)(a->y0 - d->buf_a.y0);
	f.out.fill_cm = d->fmt == ZL_UI_FMT_XRGB8888 ? PPA_FILL_COLOR_MODE_ARGB8888 : PPA_FILL_COLOR_MODE_RGB565;
	f.fill_block_w = (uint32_t)(a->x1 - a->x0);
	f.fill_block_h = (uint32_t)(a->y1 - a->y0);
	f.fill_argb_color.val = 0xff000000u | c;
	f.mode = PPA_TRANS_MODE_BLOCKING;
	return ppa_do_fill(fill_c, &f) == ESP_OK;
}

static bool image(const zl_ui_gpu *g, zl_ui_draw *d, int x, int y, const zl_ui_image_dsc *img, zl_color tint, uint8_t opa)
{
	(void)g;
	if (img->fmt > ZL_UI_IMG_A8 || d->fmt == ZL_UI_FMT_RGB565_SWAP || (img->fmt == ZL_UI_IMG_ARGB8888 && tint)) return false;
	zl_ui_area a = { (zl_coord)x, (zl_coord)y, (zl_coord)(x + img->w), (zl_coord)(y + img->h) }, cl;
	if (!zl_ui_area_clip(&cl, &a, &d->clip)) return true;
	uint32_t pw = (uint32_t)(d->buf_a.x1 - d->buf_a.x0), ph = (uint32_t)(d->buf_a.y1 - d->buf_a.y0);
	uint32_t bw = (uint32_t)(cl.x1 - cl.x0), bh = (uint32_t)(cl.y1 - cl.y0);
	ppa_blend_color_mode_t out_cm = d->fmt == ZL_UI_FMT_XRGB8888 ? PPA_BLEND_COLOR_MODE_ARGB8888 : PPA_BLEND_COLOR_MODE_RGB565;
	ppa_blend_oper_config_t b = { 0 };
	b.in_bg.buffer = d->buf; b.in_bg.pic_w = pw; b.in_bg.pic_h = ph;
	b.in_bg.block_w = bw; b.in_bg.block_h = bh;
	b.in_bg.block_offset_x = (uint32_t)(cl.x0 - d->buf_a.x0); b.in_bg.block_offset_y = (uint32_t)(cl.y0 - d->buf_a.y0);
	b.in_bg.blend_cm = out_cm;
	b.in_fg.buffer = img->data; b.in_fg.pic_w = img->w; b.in_fg.pic_h = img->h;
	b.in_fg.block_w = bw; b.in_fg.block_h = bh;
	b.in_fg.block_offset_x = (uint32_t)(cl.x0 - x); b.in_fg.block_offset_y = (uint32_t)(cl.y0 - y);
	b.in_fg.blend_cm = img->fmt == ZL_UI_IMG_ARGB8888 ? PPA_BLEND_COLOR_MODE_ARGB8888
	                 : img->fmt == ZL_UI_IMG_RGB565 ? PPA_BLEND_COLOR_MODE_RGB565 : PPA_BLEND_COLOR_MODE_A8;
	b.out.buffer = d->buf; b.out.buffer_size = buf_size; b.out.pic_w = pw; b.out.pic_h = ph;
	b.out.block_offset_x = b.in_bg.block_offset_x; b.out.block_offset_y = b.in_bg.block_offset_y;
	b.out.blend_cm = out_cm;
	b.bg_alpha_update_mode = PPA_ALPHA_FIX_VALUE; b.bg_alpha_fix_val = 255;    /* the buffer is opaque */
	if (img->fmt == ZL_UI_IMG_RGB565) { b.fg_alpha_update_mode = PPA_ALPHA_FIX_VALUE; b.fg_alpha_fix_val = opa; }
	else if (opa < 254) { b.fg_alpha_update_mode = PPA_ALPHA_SCALE; b.fg_alpha_scale_ratio = opa / 256.f; }   /* range (0, 1) */
	b.fg_fix_rgb_val.r = (uint8_t)(tint >> 16); b.fg_fix_rgb_val.g = (uint8_t)(tint >> 8); b.fg_fix_rgb_val.b = (uint8_t)tint;
	b.mode = PPA_TRANS_MODE_BLOCKING;
	return ppa_do_blend(blend_c, &b) == ESP_OK;
}

static zl_ui_gpu ppa = { .name = "ESP32-P4 PPA", .min_px = 256, .fill = fill, .image = image };

const zl_ui_gpu *zl_ui_ppa_gpu(size_t buf_bytes)
{
	buf_size = (uint32_t)buf_bytes;
	ppa_client_config_t c = { .oper_type = PPA_OPERATION_FILL };
	if (!fill_c && ppa_register_client(&c, &fill_c) != ESP_OK) return NULL;
	c.oper_type = PPA_OPERATION_BLEND;
	if (!blend_c && ppa_register_client(&c, &blend_c) != ESP_OK) return NULL;
	return &ppa;
}
