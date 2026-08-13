# EEN Light WS2812

Firmware for controlling WS2812 LED strips with a Raspberry Pi Pico, originally developed for an EE night light show.

## Motivation

Directly driving WS2812 signals over the wiring used in our setup was not sufficiently reliable.
To improve signal robustness, the Pico generates paired complementary signals that can be used with the differential-signal hardware design.

## Implementation

- Raspberry Pi Pico / RP2040
- Pico SDK
- Multiple WS2812 channels driven in parallel
- Paired complementary outputs for each channel

The firmware converts RGB data into WS2812 bitstreams and uses the RP2040 PIO to generate the timing-critical output signals.

## Notes

"pico_parallel_ws2812.c:7" will include the time information converting by "EEN_light_midi2struct".
