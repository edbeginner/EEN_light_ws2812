#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "pico_parallel_ws2812b.pio.h"
#include "structure_of_ws2812.h"
#include "upt_1.h"

// AT LEAST how many pixels each strip
#define NUM_PIXELS 30

// LED built-in pico board
#define LED_PIN 25

// how many parallel channels
#define NUM_CHANNELS 6

#define RESET_TIME_US 400

// the starting position for parallel output
// i.e if NUM_CHANNELS is 10 and START_PIN is 1, data outputs of pico
// are GPIO-1 ~ GPIO-10
#define START_PIN 1

// each ws2812 is controlled by 24 bits (r, g, b each occupied 8-bits)
extern uint32_t pixels[NUM_PIXELS * 24];

// clear all btis to 0
void clear_pixels(void);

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

void clear_pixels(void) {
    memset(pixels, 0, sizeof(pixels));
}

void set_pixel_color(int pixel, int channel, uint32_t r, uint32_t g, uint32_t b) {
    // WS2812 expects GRB order (green, red, blue)
    uint32_t colour_value = ((uint32_t)g << 16) | ((uint32_t)r << 8) | (uint32_t)b;

    // Store bitplanes MSB-first so the PIO (which shifts out LSB-first)
    // will transmit the correct MSB-first WS2812 bit order.
    for (int i = 0; i < 24; i++)
    {
        int bit_index = 23 - i;
        if (colour_value & (1u << bit_index))
        {
            pixels[(pixel * 24) + i] |= 1u << channel;
        }
        else
        {
            pixels[(pixel * 24) + i] &= ~(1u << channel);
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