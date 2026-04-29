#include "def.h"

// * set color and send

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