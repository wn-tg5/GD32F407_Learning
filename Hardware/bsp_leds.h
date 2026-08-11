#ifndef __BSP_LEDS__
#define __BSP_LEDS__

#include "gd32f4xx.h"
#include <stdint.h>

void bsp_leds_init();

void bsp_leds_turn_on(uint8_t led_index);

void bsp_leds_turn_off(uint8_t led_index);

#endif