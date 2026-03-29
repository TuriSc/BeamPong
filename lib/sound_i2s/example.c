#include "config.h"         // Most configurable options are here
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"   // Used for low battery detection
#include "hardware/flash.h"
#include "pico/binary_info.h"
#include "pico/multicore.h"
#include "sound_i2s.h"

/* Globals */

state_t* state;

void core1_main();


/* Audio */

static const struct sound_i2s_config sound_config = {
    .pio_num         = I2S_PIO_NUM,
    .pin_scl         = I2S_CLOCK_PIN_BASE,
    .pin_sda         = I2S_DATA_PIN,
    .pin_ws          = I2S_CLOCK_PIN_BASE + 1,
    .sample_rate     = SOUND_OUTPUT_FREQUENCY,
    .bits_per_sample = 16,
    .samples_per_buffer = AUDIO_BUFFER_LENGTH,
};

static void __not_in_flash_func(i2s_audio_task)(void) {
    static int16_t *last_buffer;
    int16_t *buffer = sound_i2s_get_next_buffer();
    int16_t right_buffer; // Necessary quirk for compatibility with
                          // the original PRA32-U code
            
    if (buffer != last_buffer) { 
        last_buffer = buffer;
        for (int i = 0; i < AUDIO_BUFFER_LENGTH; i++) {
        short sample = g_synth.process(right_buffer);
        int temp = (int)sample * get_volume();
        short output = (short)(temp >> 3);
        *buffer++ = output;
        *buffer++ = output;
        }
    }
}

// Secondary core task
void core1_main() {
    while(true) {
        g_synth.secondary_core_process();
        i2s_audio_task();
    }
}

int main() {
    // Adjust the clock speed to be an even multiplier
    // of the audio sampling frequency
    if (SOUND_OUTPUT_FREQUENCY % 11025 == 0) { // For 22.05, 44.1, 88.2 kHz
        set_sys_clock_khz(135600, false);
    } else if (SOUND_OUTPUT_FREQUENCY % 8000 == 0) { // For 8, 16, 32, 48, 96, 192 kHz
        set_sys_clock_khz(147600, false);
    }
    stdio_init_all();

    bi_decl_all();

    // Start the audio engine.
    sound_i2s_init(&sound_config);

    // Launch the routine on the second core
    multicore_launch_core1(core1_main);


    while (true) { // Main loop
        tight_loop_contents();
    }
}
