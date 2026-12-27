/* platform.c: the little a Cortex-M4 program needs on QEMU's MPS2 AN386 board (the same
 * Cortex-M4 core as an STM32F4): reset, a UART for text, a timer for time, and an exit.
 * Own code, no vendor files. */
#include <stdint.h>
#include <stddef.h>
#include <errno.h>
#include <sys/stat.h>

#define UART0_DATA  (*(volatile uint32_t *)0x40004000u)
#define UART0_STATE (*(volatile uint32_t *)0x40004004u)
#define UART0_CTRL  (*(volatile uint32_t *)0x40004008u)
#define TIMER0_CTRL   (*(volatile uint32_t *)0x40000000u)
#define TIMER0_VALUE  (*(volatile uint32_t *)0x40000004u)
#define TIMER0_RELOAD (*(volatile uint32_t *)0x40000008u)
#define SYS_HZ 25000000u                      /* the board's clock in QEMU */

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;
extern int main(void);

/* time in ns of the board's 25 MHz clock (with -icount 0 QEMU runs one instruction per ns,
 * so these "ns" are instructions executed) */
uint64_t board_ns(void)
{
	static uint32_t last; static uint64_t hi;
	uint32_t v = ~TIMER0_VALUE;                       /* counts down */
	if (v < last) hi += 1ull << 32;
	last = v;
	return (hi | v) * (1000000000u / SYS_HZ);
}

static void semihost_exit(int code)
{
	register uint32_t r0 __asm__("r0") = 0x18;       /* SYS_EXIT */
	register uint32_t r1 __asm__("r1") = code ? 0x20024u : 0x20026u;
	__asm__ volatile ("bkpt 0xAB" : : "r"(r0), "r"(r1) : "memory");
	for (;;) {}
}

void Reset_Handler(void)
{
	uint32_t *s = &_sidata, *d = &_sdata;
	while (d < &_edata) *d++ = *s++;
	for (d = &_sbss; d < &_ebss; ) *d++ = 0;
	*(volatile uint32_t *)0xE000ED88u |= 0xFu << 20;  /* FPU on (CP10, CP11) */
	__asm__ volatile ("dsb; isb");
	UART0_CTRL = 1;                                   /* TX on */
	TIMER0_RELOAD = 0xFFFFFFFFu; TIMER0_VALUE = 0xFFFFFFFFu; TIMER0_CTRL = 1;
	semihost_exit(main());
}
void Default_Handler(void) { for (;;) {} }

__attribute__((section(".isr_vector"), used))
static const void *const vectors[16] = { &_estack, (void *)Reset_Handler, (void *)Default_Handler, (void *)Default_Handler };

/* newlib hooks */
int _write(int fd, const char *p, int n) { (void)fd; for (int i = 0; i < n; i++) { while (UART0_STATE & 1) {} UART0_DATA = (uint8_t)p[i]; } return n; }
int _read(int fd, char *p, int n) { (void)fd; (void)p; (void)n; return 0; }
int _close(int fd) { (void)fd; return -1; }
int _lseek(int fd, int o, int w) { (void)fd; (void)o; (void)w; return 0; }
int _fstat(int fd, struct stat *st) { (void)fd; st->st_mode = S_IFCHR; return 0; }
int _isatty(int fd) { (void)fd; return 1; }
int _getpid(void) { return 1; }
int _kill(int p, int s) { (void)p; (void)s; errno = EINVAL; return -1; }
void _exit(int c) { semihost_exit(c); }
void *_sbrk(ptrdiff_t n)
{
	extern uint8_t _end; static uint8_t *brk = &_end;
	uint8_t *o = brk; brk += n; return o;
}
