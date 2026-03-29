#include "beamhop.h"
#include <ws2812b_animation.h>   // https://github.com/TuriSc/RP2040-WS2812B-Animation
#include <button.h>              // https://github.com/TuriSc/RP2040-Button
#include <stdio.h>
#include "pico/stdlib.h"
#include "game.h"
#include "config.h"
#include "melody_hero_tune.h"
#include "sequencer.h"

extern Game_t *game;

uGRB32_t bh_response[3];
static uGRB32_t bh_buffer[NUM_PIXELS/2];
static uGRB32_t previous_color;

static void bh_start();
static void bh_onchange(button_t *button_p);
static void bh_submit(Player_t player, uGRB32_t color);
static void bh_check_response(uGRB32_t color);
static int64_t bh_render_callback(alarm_id_t id, void *user_data);
static int64_t bh_step(alarm_id_t id, void *user_data);

void bh_init(Game_t *Game_ptr) {
    game = Game_ptr;
    // Reset game state
    game->score[PLAYER_1] = 0;
    game->score[PLAYER_2] = 0;
    game->steps_num = 0;
    bh_response[PLAYER_1] = 0;
    bh_response[PLAYER_2] = 0;
    disable_all_buttons();
    if (game->timer) { cancel_alarm(game->timer); }
    play_melody(BEAMHOP);
    // Play intro animation with countdown
    start_game_intro_animation(colors_blue, bh_start);
}

static void bh_start() {
    assign_all_buttons(bh_onchange);

    // Start the game timer
    game->timer = add_alarm_in_ms(BH_DELAY, bh_step, NULL, true);
}

static void bh_onchange(button_t *button_p) {
    button_t *button = (button_t*)button_p;
    if (!button) { return; }
    if(button->state) { return; } // Ignore release event
    switch(button->pin) {
        case P1_R:
            bh_submit(PLAYER_1, GRB_RED);
        break;
        case P2_R:
            bh_submit(PLAYER_2, GRB_RED);
        break;
        case P1_G:
            bh_submit(PLAYER_1, GRB_GREEN);
        break;
        case P2_G:
            bh_submit(PLAYER_2, GRB_GREEN);
        break;
        case P1_B:
            bh_submit(PLAYER_1, GRB_BLUE);
        break;
        case P2_B:
            bh_submit(PLAYER_2, GRB_BLUE);
        break;
    }
    game->last_press = time_us_64(); // Used for inactivity check
}

static void bh_submit(Player_t player, uGRB32_t color) {
    bh_response[player] |= color;

    // Check for definite mistake (pressed color not in required note)
    if ((bh_response[player] & ~previous_color) != 0) {
        // Immediate white flash on home position
        uint16_t home_pos = (player == PLAYER_1) ? 0 : NUM_PIXELS - 1;
        ws2812b_put(home_pos, GRB_WHITE);
        ws2812b_render();
    }
}

static void bh_check_response(uGRB32_t color) {
    if(bh_response[PLAYER_1] != color) {
        game->score[PLAYER_2]++;
        ws2812b_put(0, GRB_WHITE);
    }
    if(bh_response[PLAYER_2] != color) {
        game->score[PLAYER_1]++;
        ws2812b_put(NUM_PIXELS - 1, GRB_WHITE);
    }
    if(bh_response[PLAYER_1] != color || bh_response[PLAYER_2] != color) {
        ws2812b_render();
    }

    if(game->score[PLAYER_1] == BH_SCORE_TO_WIN && game->score[PLAYER_2] == BH_SCORE_TO_WIN) {
        cancel_alarm(game->timer);
        gameover(NO_PLAYER, NUM_PIXELS);
        return;
    } else if(game->score[PLAYER_1] == BH_SCORE_TO_WIN) {
        cancel_alarm(game->timer);
        gameover(PLAYER_1, NUM_PIXELS/2);
        return;
    } else if(game->score[PLAYER_2] == BH_SCORE_TO_WIN) {
        cancel_alarm(game->timer);
        gameover(PLAYER_2, NUM_PIXELS/2);
        return;
    }
}

static int64_t bh_render_callback(alarm_id_t id, void *user_data) {
    bool note_playing = false;

    // Build the buffer with upcoming notes
    for(uint8_t pos = 0; pos < NUM_PIXELS/2; pos++) {
        bh_buffer[pos] = 0;
        for(uint8_t voice = 0; voice < MELODY_HERO_TUNE_VOICES; voice++) {
            int16_t note = melody_hero_tune[voice][game->steps_num + pos];
            if(note > 0) {
                bh_buffer[pos] |= note_to_GRB(note);
                if (pos == 0) { // On the first note of the chunk
                    note_playing = true;
                    play_note(note);
                }
            }
        }
    }

    previous_color = bh_buffer[0];

    if(!note_playing) { play_sfx(CLICK); }

    // Prepare the strip for rendering
    for(uint8_t i=0; i<NUM_PIXELS/2; i++) {
        ws2812b_put(i, bh_buffer[i]);
        ws2812b_put(NUM_PIXELS-i-1, bh_buffer[i]);
    }
    ws2812b_render();
    game->steps_num++;

    if(game->steps_num == MELODY_HERO_TUNE_LENGTH) {
        // Draw, as both players reached the end
        gameover(NO_PLAYER, 0);
        return 0;
    }
    return 0;
}

static int64_t bh_step(alarm_id_t id, void *user_data) {
    // Check response from previous step
    bh_check_response(previous_color);
    bh_response[PLAYER_1] = 0;
    bh_response[PLAYER_2] = 0;

    // Schedule render after forgiveness window
    // This gives players wiggle room, counting slightly early button presses as valid
    add_alarm_in_ms(BH_FORGIVENESS, bh_render_callback, NULL, true);

    // Return interval adjusted for forgiveness window to maintain overall timing
    return (BH_DELAY - BH_FORGIVENESS) * 1000;
}
