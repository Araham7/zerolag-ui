/* sim_drive.h: a small pretend CiA 402 drive for the demo and the test: it follows the
 * controlword through the states and ramps its speed. Part of zerolag-ui. (c) 2026 Araham Abeddin */
#ifndef SIM_DRIVE_H
#define SIM_DRIVE_H
#include <stdint.h>

typedef struct { uint16_t sw, cw; int32_t speed; } sim_drive;   /* sw starts at 0x0240: switched off, remote */

static inline void sim_ramp(sim_drive *m, int32_t to, int32_t step)
{
	if (m->speed < to) m->speed = m->speed + step < to ? m->speed + step : to;
	else m->speed = m->speed - step > to ? m->speed - step : to;
}
static inline void sim_drive_step(sim_drive *m, uint16_t cw, int32_t target)
{
	uint16_t st = m->sw & 0x6F, flags = m->sw & 0xFA80;
	if ((st & 0x4F) == 0x08) {                             /* fault: only a rising edge of bit 7 helps */
		if ((cw & 0x80) && !(m->cw & 0x80)) st = 0x40;
		sim_ramp(m, 0, 400);
	} else if (st == 0x07) {                               /* quick stop */
		sim_ramp(m, 0, 400);
		if (!m->speed) st = 0x40;
	} else if (!(cw & 2)) { st = 0x40; m->speed = 0; }     /* disable voltage */
	else if (!(cw & 4)) st = st == 0x27 ? 0x07 : 0x40;
	else switch (st) {
		case 0x40: if ((cw & 0x87) == 0x06) st = 0x21; break;
		case 0x21: if ((cw & 0x87) == 0x07) st = 0x23; break;
		case 0x23: st = (cw & 0x8F) == 0x0F ? 0x27 : (cw & 0x87) == 0x06 ? 0x21 : 0x23; break;
		case 0x27:
			sim_ramp(m, cw & 8 ? target : 0, 100);
			if (!(cw & 8) && !m->speed) st = 0x23;
			break;
	}
	if (st == 0x27 && m->speed == target) flags |= 0x0400;
	m->sw = (uint16_t)(st | flags); m->cw = cw;
}
#endif
