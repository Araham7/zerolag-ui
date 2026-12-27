/* board.c: the ESP32 side of the benchmark. app_main runs the same benchmark as on the PC
 * (bench/), the time comes from the ESP32's own esp_timer. Own code. */
#include <stdint.h>
#include <stdio.h>
#include "esp_timer.h"

int bench_main(void);
uint64_t board_ns(void) { return (uint64_t)esp_timer_get_time() * 1000u; }

void app_main(void)
{
	bench_main();
	printf("BENCH_DONE\n");
	fflush(stdout);
}
