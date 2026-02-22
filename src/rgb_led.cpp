// #include <WS28XX/ws28xxstripe.h>
#include <WS28XX/ws2812oversmi.h>
#include <circle/logger.h>
#include <circle/util.h>
#include <circle/timer.h>
#include "strings.h"

#include "minidexed.h"
#include "rgb_led.h"
#include "buttons.h"

static const char FromLED[] = "LED";

// CWS28XXStripe led_strip(SK6812, NUM_LED, 4000000, 0);
static CWS2812OverSMI *led_strip = nullptr;
static CMiniDexed *minidexed = nullptr;

static uint8_t dly = 0;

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

static void set_led(unsigned int idx, struct Pixel pixel){
    assert(led_strip != nullptr);
    led_strip->SetLED(2, idx, pixel.red, pixel.green, pixel.blue);
}

static struct Pixel pixel_fade(float val){
    struct Pixel pixel = {
        .red = (u8)(10.0 * val),
        .green = (u8)(150.0 * val),
        .blue = (u8)(50.0 * val)
    };
    return pixel;
}

void set_number_display(uint8_t val){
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
    if(ui_mode == UI_MODE_PLAY){
        if(param_active == PARAM_NONE){
            for(unsigned i = 24; i< NUM_LED; i++){
                set_led(i, Off);
            }
        } else {
            param_t param = params[param_active];
            uint8_t val = minidexed->GetVoiceParameter(param.idx, param.is_global ? OP_CODE_GLOBAL : op_active, 0);
            set_number_display(val);
        }
    } else if(ui_mode == UI_MODE_LOAD){
        unsigned actual_id = minidexed->GetActualPerformanceID ();
        unsigned bank = minidexed->GetTGParameter(CMiniDexed::TGParameterVoiceBank, 0);
        unsigned program = minidexed->GetTGParameter(CMiniDexed::TGParameterProgram, 0);
        unsigned id = bank * CSysExFileLoader::VoicesPerBank + program;
        if (id > 99) id = 99;
        // if(dly++ == 0){
        //     CLogger::Get ()->Write (FromLED, LogDebug, "id is %d (bank=%d prog=%d), actual_is is %d", id, bank, program, actual_id);
        // }
        set_number_display(id);
    }

    // led_strip.m_SPIMaster.SetClock(6400000);
    led_strip->Update();
    return true;
}

bool led_init(CMiniDexed *_miniDexed){
    minidexed = _miniDexed;
    // led_strip.Initialize();
    if (led_strip == nullptr) {
        led_strip = new CWS2812OverSMI(1 << 2, NUM_LED);
        assert(led_strip != nullptr);
    }

    for(int i=0; i<NUM_LED; i++){
        set_led(i, Off);
        // set_led(i, On); // for testing LEDs
    }
    // led_strip.m_SPIMaster.SetClock(4000000);
    led_strip->Update();
    return true;
}
