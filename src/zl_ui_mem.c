/* zl_ui_mem.c: small first-fit allocator over the pool given to zl_ui_init().
 * Each block has an 8-byte header; free blocks next to each other are joined. */
#include "zl_ui_int.h"

#if ZL_UI_USE_MALLOC
#include <stdlib.h>
#endif

typedef struct { uint32_t size; uint32_t used; } blk;   /* size includes the header */

static uint8_t *pool;
static size_t pool_n, used_n, max_used;

void zl_ui_mem_init(void *p, size_t n)
{
	uintptr_t a = ((uintptr_t)p + 7) & ~(uintptr_t)7;
	n -= a - (uintptr_t)p;
	n &= ~(size_t)7;
	pool = (uint8_t *)a; pool_n = n; used_n = max_used = 0;
	if (n >= sizeof(blk)) { blk *b = (blk *)pool; b->size = (uint32_t)n; b->used = 0; }
}

static void join(blk *b)
{
	for (;;) {
		blk *nx = (blk *)((uint8_t *)b + b->size);
		if ((uint8_t *)nx >= pool + pool_n || nx->used) return;
		b->size += nx->size;
	}
}

void *zl_ui_alloc(size_t n)
{
	if (!pool) {
#if ZL_UI_USE_MALLOC
		void *p = calloc(1, n);
		return p;
#else
		return NULL;
#endif
	}
	uint32_t need = (uint32_t)((n + sizeof(blk) + 7) & ~(size_t)7);
	for (uint8_t *p = pool; p < pool + pool_n;) {
		blk *b = (blk *)p;
		if (!b->used) {
			join(b);
			if (b->size >= need) {
				if (b->size - need >= sizeof(blk) + 8) {      /* split */
					blk *r = (blk *)(p + need);
					r->size = b->size - need; r->used = 0;
					b->size = need;
				}
				b->used = 1;
				used_n += b->size;
				if (used_n > max_used) max_used = used_n;
				memset(b + 1, 0, b->size - sizeof(blk));
				return b + 1;
			}
		}
		p += b->size;
	}
	return NULL;
}

void zl_ui_free(void *ptr)
{
	if (!ptr) return;
	if (!pool) {
#if ZL_UI_USE_MALLOC
		free(ptr);
#endif
		return;
	}
	blk *b = (blk *)ptr - 1;
	if (!b->used) return;
	b->used = 0;
	used_n -= b->size;
	join(b);
}

char *zl_ui_strdup(const char *s)
{
	size_t n = strlen(s ? s : "") + 1;
	char *d = zl_ui_alloc(n);
	if (d) memcpy(d, s ? s : "", n);
	return d;
}

void zl_ui_mem_get(zl_ui_mem_info *m)
{
	m->total = pool_n; m->used = used_n; m->max_used = max_used; m->free_big = 0;
	for (uint8_t *p = pool; p && p < pool + pool_n;) {
		blk *b = (blk *)p;
		if (!b->used) { join(b); if (b->size > m->free_big) m->free_big = b->size - sizeof(blk); }
		p += b->size;
	}
}

/* what a context keeps: where the pool is and how full */
typedef struct { uint8_t *pool; size_t pool_n, used_n, max_used; } mem_state;
size_t zl_ui_mem_state(void *save, const void *load)
{
	if (save) *(mem_state *)save = (mem_state){ pool, pool_n, used_n, max_used };
	if (load) { const mem_state *m = load; pool = m->pool; pool_n = m->pool_n; used_n = m->used_n; max_used = m->max_used; }
	return sizeof(mem_state);
}
