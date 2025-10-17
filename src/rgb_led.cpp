#include <WS28XX/ws28xxstripe.h>
#include <circle/logger.h>
#include <circle/util.h>
#include <circle/timer.h>
#include "strings.h"

#include "minidexed.h"
#include "rgb_led.h"
#include "buttons.h"

CWS28XXStripe led_strip(SK6812, NUM_LED, 4000000, 0);
static CMiniDexed *minidexed = nullptr;

LOGMODULE ("rgb");

static struct Pixel Red = {
    .red = 1, 
    .green = 0,
    .blue = 0
};
static struct Pixel Green = {
    .red = 0, 
    .green = 1,
    .blue = 0
};
static struct Pixel Blue = {
    .red = 0, 
    .green = 0,
    .blue = 1
};
static struct Pixel On = {
    .red = 4, 
    .green = 3,
    .blue = 1
};
static struct Pixel Off = {
    .red = 0, 
    .green = 0,
    .blue = 0
};

static float led_bar[11] = {0};
static float *led_bar_val_p = nullptr;
static float led_bar_min = 0;
static float led_bar_max = 0;

void set_led_bar(float *val, float min, float max){
    led_bar_val_p = val;
    led_bar_min = min;
    led_bar_max = max;
}

void update_led_bar(void){
    if(led_bar_val_p == nullptr){
        return;
    }

    float val = *led_bar_val_p;
    float max = led_bar_max;

    val -= led_bar_min;
    max -= led_bar_min;
    float out = val / max * 10;
    for(int i=0; i<11; i++){
        if(out > (i + 1)){
            led_bar[i] = 1;
        } else if(out < i) {
            led_bar[i] = 0;
        } else {
            led_bar[i] = out - i; // just the fractional part
        }
    }
}

static void set_led(unsigned int idx, struct Pixel pixel){
    led_strip.SetLED(idx, pixel.red, pixel.green, pixel.blue);
}

static struct Pixel pixel_fade(float val){
    struct Pixel pixel = {
        .red = (u8)(10.0 * val),
        .green = (u8)(150.0 * val),
        .blue = (u8)(50.0 * val)
    };
    return pixel;
}

bool render_leds(void){
    
    // operator
    set_led(0, Off); // OP 8
    set_led(1, Off); // OP 7
    set_led(2, op_active == 5 ? On : Off); // OP 6
    set_led(3, op_active == 4 ? On : Off); // OP 5
    set_led(4, op_active == 3 ? On : Off); // OP 4
    set_led(5, op_active == 2 ? On : Off); // OP 3
    set_led(6, op_active == 1 ? On : Off); // OP 2
    set_led(7, op_active == 0 ? On : Off); // OP 1

    // lfo waveform
    uint8_t lfo_wav = minidexed->GetVoiceParameter(params[LFO_WAVE].idx, OP_CODE_GLOBAL, 0);
    set_led(8, lfo_wav == 0 ? On : Off);
    set_led(9, lfo_wav == 1 ? On : Off);
    set_led(10, lfo_wav == 2 ? On : Off);
    set_led(11, lfo_wav == 3 ? On : Off);
    set_led(12, lfo_wav == 4 ? On : Off);
    set_led(13, lfo_wav == 5 ? On : Off);
    
    // key-sync
    uint8_t key_sync = minidexed->GetVoiceParameter(params[KEY_SYNC].idx, OP_CODE_GLOBAL, 0);
    set_led(14, key_sync ? On : Off);
    
    // f-mode
    uint8_t f_mode = minidexed->GetVoiceParameter(params[F_MODE].idx, op_active, 0);
    set_led(15, pixel_fade(f_mode));
    
    // curves
    uint8_t l_curve = minidexed->GetVoiceParameter(params[L_CURVE].idx, op_active, 0);
    uint8_t r_curve = minidexed->GetVoiceParameter(params[R_CURVE].idx, op_active, 0);
    set_led(16, r_curve == 0 ? On : Off);
    set_led(17, l_curve == 0 ? On : Off);
    set_led(18, l_curve == 1 ? On : Off);
    set_led(19, r_curve == 1 ? On : Off);
    set_led(20, r_curve == 2 ? On : Off);
    set_led(21, l_curve == 2 ? On : Off);
    set_led(22, l_curve == 3 ? On : Off);
    set_led(23, r_curve == 3 ? On : Off);

    // led bars
    if(param_active == PARAM_NONE){
        for(unsigned i = 24; i< NUM_LED; i++){
            set_led(i, Off);
        }
    } else {
        param_t param = params[param_active];
        uint8_t val = minidexed->GetVoiceParameter(param.idx, param.is_global ? OP_CODE_GLOBAL : op_active, 0);
        uint8_t tens = val / 10;
        uint8_t ones = val % 10;
        
        set_led(24, tens >= 9 ? On : Off); // 90
        set_led(25, ones >= 9 ? On : Off); // 9
        set_led(26, ones >= 8 ? On : Off);
        set_led(27, tens >= 8 ? On : Off);
        set_led(28, tens >= 7 ? On : Off);
        set_led(29, ones >= 7 ? On : Off);
        set_led(30, ones >= 6 ? On : Off);
        set_led(31, tens >= 6 ? On : Off);
        set_led(32, tens >= 5 ? On : Off);
        set_led(33, ones >= 5 ? On : Off);
        set_led(34, ones >= 4 ? On : Off);
        set_led(35, tens >= 4 ? On : Off);
        set_led(36, tens >= 3 ? On : Off);
        set_led(37, ones >= 3 ? On : Off);
        set_led(38, ones >= 2 ? On : Off);
        set_led(39, tens >= 2 ? On : Off);
        set_led(40, tens >= 1 ? On : Off);
        set_led(41, ones >= 1 ? On : Off);
        set_led(42, ones >= 0 ? On : Off);
        set_led(43, tens >= 0 ? On : Off);
    }

    led_strip.m_SPIMaster.SetClock(6400000);
    return led_strip.Update();
}

bool led_init(CMiniDexed *_miniDexed){
    minidexed = _miniDexed;
    led_strip.Initialize();
    for(int i=0; i<NUM_LED; i++){
        set_led(i, Off);
        // set_led(i, On); // for testing LEDs
    }
    led_strip.m_SPIMaster.SetClock(6400000);
    // led_strip.m_SPIMaster.SetClock(4000000);
    return led_strip.Update();
}
