#include "def.h"
#include "upt_1.h"

uint32_t pixels[NUM_PIXELS * 24];

int main(void)
{
	int ai = 0, bi = 0, ci = 0, di = 0, ei = 0, fi = 0;	// iterator
	int t_i, t_f;	// initial time and current time
	int t;		// time passed

	// initialize stdard io (we don't need this)
	stdio_init_all();

	// select pio to be pio0 (there are pio0 & pio1 in pico)
	PIO pio = pio0;

	// get a unused state machine in pio
	uint sm = pio_claim_unused_sm(pio, true);

	// initialize LED_PIN built-in on pico board
	gpio_init(LED_PIN);

	// set the LED_PIN to be OUTPUT (which can send signal and shine the light)
	gpio_set_dir(LED_PIN, GPIO_OUT);

	// load the program ws2812 needed to pio and get the offset(real starting point)
	uint offset = pio_add_program(pio, &ws2812_parallel_program);

	// init the program of ws2812 in pio for parallel output (800 * 1k is the freq ws2812 needs)
	ws2812_parallel_program_init(pio, sm, offset, START_PIN, NUM_CHANNELS, 800000);

	// do ur animation here...

	t_i = to_us_since_boot(get_absolute_time());

	while (A[ai].light.time != -1 || B[bi].light.time != -1 || C[ci].light.time != -1
			|| D[di].light.time != -1 || E[ei].light.time != -1 || F[fi].light.time != -1) {	
		t_f = to_us_since_boot(get_absolute_time());
		t = t_f - t_i;

		while (A[ai + 1].light.time != -1 && t >= A[ai + 1].light.time) {
			ai++;
		}

		while (B[bi + 1].light.time != -1 && t >= B[bi + 1].light.time) {
			bi++;
		}

		while (C[ci + 1].light.time != -1 && t >= C[ci + 1].light.time) {
			ci++;
		}

		while (D[di + 1].light.time != -1 && t >= D[di + 1].light.time) {
			di++;
		}

		while (E[ei + 1].light.time != -1 && t >= E[ei + 1].light.time) {
			ei++;
		}

		while (F[fi + 1].light.time != -1 && t >= F[fi + 1].light.time) {
			fi++;
		}

		if (A[ai + 1].light.time != -1) {
			set_pixel_color(0, 0, A[ai].light.red, A[ai].light.green, A[ai].light.blue);
			set_pixel_color(1, 0, A[ai].light.red, A[ai].light.green, A[ai].light.blue);
		}

		if (B[bi + 1].light.time != -1) {
			set_pixel_color(0, 1, B[bi].light.red, B[bi].light.green, B[bi].light.blue);
			set_pixel_color(1, 1, B[bi].light.red, B[bi].light.green, B[bi].light.blue);
		}

		if (C[ci + 1].light.time != -1) {
			set_pixel_color(0, 2, C[ci].light.red, C[ci].light.green, C[ci].light.blue);
			set_pixel_color(1, 2, C[ci].light.red, C[ci].light.green, C[ci].light.blue);
		}

		if (D[di + 1].light.time != -1) {
			set_pixel_color(0, 3, D[di].light.red, D[di].light.green, D[di].light.blue);
			set_pixel_color(1, 3, D[di].light.red, D[di].light.green, D[di].light.blue);
		}

		if (E[ei + 1].light.time != -1) {
			set_pixel_color(0, 4, E[ei].light.red, E[ei].light.green, E[ei].light.blue);
			set_pixel_color(1, 4, E[ei].light.red, E[ei].light.green, E[ei].light.blue);
		}

		if (F[fi + 1].light.time != -1) {
			// should set many ws2812
			set_pixel_color(0, 5, F[fi].light.red, F[fi].light.green, F[fi].light.blue);
		}

		// while (!pio_sm_is_tx_fifo_empty(pio, sm)) {
		// 	sleep_us(RESET_TIME_US);
		// }

		cpu2ws2812(pio, sm);
	}
}
