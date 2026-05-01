#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "pico_parallel_ws2812b.pio.h"
#include "structure_of_ws2812.h"
#include "upt_1.h"

// AT LEAST how many pixels each strip
#define NUM_PIXELS 64

// how many parallel channels
#define NUM_PAIRS 6
#define RESET_TIME_US 400

// the starting position for parallel output
// i.e if NUM_CHANNELS is 10 and START_PIN is 1, data outputs of pico
// are GPIO-1 ~ GPIO-10
#define START_PIN 10

// each ws2812 is controlled by 24 bits (r, g, b each occupied 8-bits)
uint32_t pixels[NUM_PIXELS * 24];

void init_pixels();

// set the color of specific channel and pixel with regular RGB ordered
void set_pixel_color(int pixel, int channel, uint32_t r, uint32_t g, uint32_t b);

// CPU-driven transmit: push all words into PIO FIFO
void cpu2ws2812(PIO pio, int sm);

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

	// load the program ws2812 needed to pio and get the offset(real starting point)
	uint offset = pio_add_program(pio, &ws2812_parallel_diff_program);

	// init the program of ws2812 in pio for parallel output (800 * 1k is the freq ws2812 needs)
	ws2812_parallel_diff_program_init(pio, sm, offset, START_PIN, NUM_PAIRS, 800000);
	
	init_pixels();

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

		cpu2ws2812(pio, sm);
	}

	while (true) {
		tight_loop_contents();
	}
}

void init_pixels() {
    for (int i = 0; i < NUM_PIXELS * 24; i++) {
        uint32_t val = 0;
        for (int pair = 0; pair < NUM_PAIRS; pair++) {
            val |= (1u << (2 * pair + 1));
        }
        pixels[i] = val;
    }
}

void set_pixel_color(int pixel, int pair, uint32_t r, uint32_t g, uint32_t b) {
    uint32_t colour_value = ((uint32_t)g << 16) | ((uint32_t)r << 8) | (uint32_t)b;

    for (int i = 0; i < 24; i++) {
        int bit_index = 23 - i;
        int plus_bit = 2 * pair;
        int minus_bit = 2 * pair + 1;

        if (colour_value & (1u << bit_index)) {
            pixels[(pixel * 24) + i] |= (1u << plus_bit);
            pixels[(pixel * 24) + i] &= ~(1u << minus_bit);
        } else {
            pixels[(pixel * 24) + i] &= ~(1u << plus_bit);
            pixels[(pixel * 24) + i] |= (1u << minus_bit);
        }
    }
}

void cpu2ws2812(PIO pio, int sm) {
    // push all pixels to PIO FIFO, don't transmit if blocking
    for (int i = 0; i < NUM_PIXELS * 24; i++)
    {
        pio_sm_put_blocking(pio, sm, pixels[i]);
    }

    // make sure to send all data
    while (!pio_sm_is_tx_fifo_empty(pio, sm)) {
        tight_loop_contents(); 
    }

    // reset time for WS2812
    sleep_us(RESET_TIME_US);
}