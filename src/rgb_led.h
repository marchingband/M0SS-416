#ifndef RGB_LED_H
#define RGB_LED_H

#define NUM_LED 44

#include <circle/util.h>
#include "minidexed.h"

struct Pixel {
    u8 red;
    u8 green;
    u8 blue;
};
  

bool led_init(CMiniDexed *_miniDexed);
bool render_leds(void);
void set_led_bar(float *val, float min, float max);

#endif