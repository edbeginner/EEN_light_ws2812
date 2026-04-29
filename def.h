#ifndef DEF_H
#define DEF_H

#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "pico_parallel_ws2812b.pio.h"
#include "structure_of_ws2812.h"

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

#endif