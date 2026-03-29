/* Beampong
 * By Turi Scandurra
 * https://turiscandurra.com
*/

#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/binary_info.h"
#include "hardware/pio.h"
#include "config.h"                 // Most configurable options are here
#include "game.h"
#include "hardware/adc.h"           // Used for low battery detection
#include "battery-check.h"
#include "audio_mixer_i2s.h"

static alarm_id_t power_on_alarm;
static repeating_timer_t audio_timer;

bool audio_callback() {
    audio_mixer_step();
    return true;
}

int64_t power_on_complete() {
    gpio_put(LED_PIN, 0);
    return 0;
}

void battery_low_detected() {
    battery_low_error(); // Play battery low melody and stop the game
    battery_check_stop(); // Stop the timer
}

void bi_decl_all() {
    bi_decl(bi_program_name(PROGRAM_NAME));
    bi_decl(bi_program_description(PROGRAM_DESC));
    bi_decl(bi_program_version_string(PROGRAM_VERSION));
    bi_decl(bi_program_url(PROGRAM_URL));
    bi_decl(bi_1pin_with_name(LED_PIN, LED_PIN_DESC));
    bi_decl(bi_1pin_with_name(WS2812B_PIN, WS2812B_PIN_DESC));
    bi_decl(bi_3pins_with_names(PICO_AUDIO_I2S_DATA_PIN, "I2S Data", PICO_AUDIO_I2S_CLOCK_PIN_BASE, "I2S BCK", PICO_AUDIO_I2S_CLOCK_PIN_BASE + 1, "I2S LRCK"));
    bi_decl(bi_3pins_with_names(P1_B, P1_B_DESC, P1_G, P1_G_DESC, P1_R, P1_R_DESC));
    bi_decl(bi_3pins_with_names(P2_B, P2_B_DESC, P2_G, P2_G_DESC, P2_R, P2_R_DESC));
}

static inline void __wfi(void) {
    __asm volatile ("wfi" ::: "memory");
}

int main() {
    stdio_init_all();

    // Pin and binary info declarations
    bi_decl_all();

    // Use the onboard LED as a power-on indicator
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    gpio_put(LED_PIN, 1);
    power_on_alarm = add_alarm_in_ms(500, power_on_complete, NULL, true);

    // Initialize the ADC, used for voltage sensing
    adc_init();
    // Launch the battery check timed task
    battery_check_init(5000, NULL, (void*)battery_low_detected);

    // Initialize the state machine
    ws2812b_init(pio0, WS2812B_PIN, NUM_PIXELS);

    // Clear the entire LED strip from any previous instructions
    ws2812b_clear();

    // To protect your eyes and potential damage from high current draw,
    // let's lower the maximum brightness of the LEDs.
    ws2812b_set_global_dimming(3);  // Range is 0 (full brightness)
                                    // to 7 (minimum brightness)

    Game_t *game = get_game();
    game->btn_1r = create_button(P1_R, noop);
    game->btn_1g = create_button(P1_G, noop);
    game->btn_1b = create_button(P1_B, noop);
    game->btn_2r = create_button(P2_R, noop);
    game->btn_2g = create_button(P2_G, noop);
    game->btn_2b = create_button(P2_B, noop);
    
    // Set the callback function to run when the game is finished (or abandoned)
    game->oncomplete = show_game_selection;

    // Audio setup
    audio_mixer_init(22050);
    audio_mixer_set_volume(DEFAULT_VOLUME);
    add_repeating_timer_us(500, audio_callback, NULL, &audio_timer);

    // Check for pressed buttons at startup to control volume and LED brightness
    if (!gpio_get(P1_R) || !gpio_get(P2_R)) {
        audio_mixer_set_volume(85); //~33% global volume
    } else if (!gpio_get(P1_G) || !gpio_get(P2_G)) {
        ws2812b_set_global_dimming(1); // Brighter LED strip
    } else if (!gpio_get(P1_B) || !gpio_get(P2_B)) {
        bool SET_INSANELY_HARD_DIFFICULTY_MODE = true;
    }

    // Finally, call the game selection state
    show_game_selection();

    while (true) {
        __wfi();
    }
}
