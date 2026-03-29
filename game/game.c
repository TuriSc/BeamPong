#include "game.h"
#include <ws2812b_animation.h>   // https://github.com/TuriSc/RP2040-WS2812B-Animation
#include <button.h>              // https://github.com/TuriSc/RP2040-Button
#include "config.h"              // Most configurable options are here
#include "beampong.h"
#include "beamshot.h"
#include "beamhop.h"

#include "sequencer.h"
#include "melodies.h"
#include "sound/sfx_goal.h"
#include "sound/sfx_tick.h"
#include "sound/sfx_click.h"

Game_t Game;

// Common color arrays shared across game modes
const uGRB32_t colors_white[8] = {GRB_WHITE};
const uGRB32_t colors_red[8] = {GRB_RED};
const uGRB32_t colors_green[8] = {GRB_GREEN};
const uGRB32_t colors_blue[8] = {GRB_BLUE};

static const uGRB32_t colors_rgb_offset[8] = {GRB_BLACK, GRB_BLACK, GRB_BLACK, GRB_BLACK, GRB_BLACK, GRB_RED, GRB_GREEN, GRB_BLUE};
static const uGRB32_t colors_bgr_offset[8] = {GRB_GREEN, GRB_RED, GRB_BLACK, GRB_BLACK, GRB_BLACK, GRB_BLACK, GRB_BLACK, GRB_BLUE};
static const uGRB32_t colors_rgb_ycm[8] = {GRB_RED, GRB_GREEN, GRB_BLUE, GRB_YELLOW, GRB_CYAN, GRB_MAGENTA};

int current_audio = -1;
uint8_t countdown_value;

void noop() {;}

Game_t* get_game() {
    return &Game;
}

void select_game(button_t *button_p) {
    button_t *button = (button_t*)button_p;
    if (!button) { return; }
    if(button->state) { return; } // On release
    stop_animations();
    enable_inactivity_timer();
    audio_source_stop(current_audio);
    Game.last_press = time_us_64(); // Used for inactivity check
    switch(button->pin) {
        case P1_R:
        case P2_R:
            bp_init(&Game);
        break;
        case P1_G:
        case P2_G:
            bs_init(&Game);
        break;
        case P1_B:
        case P2_B:
            bh_init(&Game);
        break;
    }
    Game.running = true;
    return;
}

static void game_selection_callback(void* user_data) {
    // Set the callback for the buttons
    assign_all_buttons(select_game);
}

void show_game_selection() {
    ws2812b_clear();
    // Stop animations from any previous game
    stop_animations();
    // Play a looping animation
    ws2812b_config_set_fps(6);
    Game.fxs[PLAYER_1] = ws2812b_animate(PIX_MIN_1, PIX_MAX_1, FX_CHASER, colors_rgb_offset, 0, 8);
    Game.fxs[PLAYER_2] = ws2812b_animate(PIX_MAX_2, PIX_MIN_2, FX_CHASER, colors_bgr_offset, 0, 8);
    ws2812b_set_fps(Game.fxs[NO_PLAYER], 6);
    disable_inactivity_timer();
    // Set the callback for the buttons
    disable_all_buttons();
    // Cleanup might be necessary if we're returning to the game selection from a game state
    if (Game.timer) { cancel_alarm(Game.timer); }

    play_melody(GAME_SEL);
    sequencer_set_callback(game_selection_callback);
}

// Inactivity check timer. If no button is pressed for the amount of time
// specified with INACTIVE_TIMEOUT, we go back to the game selection menu
static repeating_timer_t inactive_alarm;
bool inactive_check() {
    if(time_us_64() - Game.last_press > INACTIVE_TIMEOUT) {
        show_game_selection();
    }
    return true;
}

void enable_inactivity_timer() {
    cancel_repeating_timer(&inactive_alarm);
    add_repeating_timer_ms(5000, inactive_check, NULL, &inactive_alarm);
}

void disable_inactivity_timer() {
    cancel_repeating_timer(&inactive_alarm);
}

void assign_all_buttons(void (*callback)(button_t*)) {
    Game.btn_1r->onchange = callback;
    Game.btn_1g->onchange = callback;
    Game.btn_1b->onchange = callback;
    Game.btn_2r->onchange = callback;
    Game.btn_2g->onchange = callback;
    Game.btn_2b->onchange = callback;
}

void disable_all_buttons() {
    assign_all_buttons(noop);
}

void start_game_intro_animation(const uGRB32_t *color_array, void (*on_complete)()) {
    ws2812b_clear();
    ws2812b_config_set_fps(8);
    Game.fxs[PLAYER_1] = ws2812b_animate(PIX_MIN_1, PIX_MAX_1, FX_WIPE, color_array, 1, false);
    Game.fxs[PLAYER_2] = ws2812b_animate(PIX_MAX_2, PIX_MIN_2, FX_WIPE, color_array, 1, false);
    ws2812b_config_set_fps(15);
    // Set the callback to run as animation is completed
    ws2812b_set_callback(Game.fxs[PLAYER_1], countdown);
    // Set the callback for when the countdown will reach zero
    Game.onstart = on_complete;
}

void stop_animations() {
    ws2812b_cancel(Game.fxs[NO_PLAYER]);
    ws2812b_cancel(Game.fxs[PLAYER_1]);
    ws2812b_cancel(Game.fxs[PLAYER_2]);
}

void stop_all_audio() {
    // Stop the sequencer if it's playing
    sequencer_stop();
    // Stop any currently playing audio source
    if(current_audio >= 0) {
        audio_source_stop(current_audio);
        current_audio = -1;
    }
}

void battery_low_error() {
    // Stop the game
    Game.running = false;
    disable_all_buttons();
    if (Game.timer) { cancel_alarm(Game.timer); }

    // Stop all animations and audio
    stop_animations();
    stop_all_audio();

    // Start red flashing animation on the entire LED strip
    ws2812b_clear();
    ws2812b_config_set_fps(10);
    Game.fxs[NO_PLAYER] = ws2812b_animate(PIX_MIN_1, PIX_MAX_2, FX_BLINK, colors_red, 0, 2);

    // Play the battery low warning melody
    play_melody(LOW_BATT);
}

void play_melody(uint8_t melody) {
    bool loop = false;
    switch (melody) {
        case BEAMPONG:
            sequencer_load(1, (const int16_t *)melody_beampong, MELODY_BEAMPONG_LENGTH);
            sequencer_set_tempo(MELODY_BEAMPONG_BPM);
            break;
        case BEAMSHOT:
            sequencer_load(1, (const int16_t *)melody_beamshot, MELODY_BEAMSHOT_LENGTH);
            sequencer_set_tempo(MELODY_BEAMSHOT_BPM);
            break;
        case BEAMHOP:
            sequencer_load(1, (const int16_t *)melody_beamhop, MELODY_BEAMHOP_LENGTH);
            sequencer_set_tempo(MELODY_BEAMHOP_BPM);
            break;
        case GAME_SEL:
            sequencer_load(2, (const int16_t *)melody_game_selection, MELODY_GAME_SELECTION_LENGTH);
            sequencer_set_tempo(MELODY_GAME_SELECTION_BPM);
            break;
        case SCORE:
            sequencer_load(2, (const int16_t *)melody_score, MELODY_SCORE_LENGTH);
            sequencer_set_tempo(MELODY_SCORE_BPM);
            break;
        case GAMEOVER:
            sequencer_load(2, (const int16_t *)melody_gameover, MELODY_GAMEOVER_LENGTH);
            sequencer_set_tempo(MELODY_GAMEOVER_BPM);
            break;
        case LOW_BATT:
            sequencer_load(2, (const int16_t *)melody_low_batt, MELODY_LOW_BATT_LENGTH);
            sequencer_set_tempo(MELODY_LOW_BATT_BPM);
            loop = true;
            break;
    }
    sequencer_start(loop);
}

void melody_set_callback(void (*callback)(void *user_data)) {
    sequencer_set_callback(callback);
}

void play_color(uGRB32_t _color, bool octave_up) {
    if((_color >> 16u) & 0xffu) { // Green
        play_note((octave_up ? AS3 : AS2));
    }
    if((_color >> 8u) & 0xffu) { // Red
        play_note((octave_up ? FS3 : FS2));
    }
    if(_color & 0xffu) { // Blue
        play_note((octave_up ? CS4 : CS3));
    }
}

uGRB32_t note_to_GRB(uint16_t note) {
    switch(note) {
        case AS2:
        case AS3:
            return GRB_GREEN;
        break;
        case FS2:
        case FS3:
            return GRB_RED;
        break;
        case CS2:
        case CS3:
        case CS4:
            return GRB_BLUE;
        break;
    }
    return GRB_BLACK;
}

void play_sfx(uint8_t sfx) {
    switch(sfx) {
        case GOAL:
            current_audio = audio_play_once(sfx_goal_data, sfx_goal_length);
        break;
        case TICK:
            current_audio = audio_play_once(sfx_tick_data, sfx_tick_length);
        break;
        case CLICK:
            current_audio = audio_play_once(sfx_click_data, sfx_click_length);
        break;
    }
}

static int64_t countdown_step(alarm_id_t id, void *user_data) {
    switch (countdown_value) {
        case 3:
            ws2812b_fill_all(GRB_RED);
            play_color(GRB_RED, true);
            ws2812b_render();
        break;
        case 2:
            ws2812b_fill_all(GRB_YELLOW);
            play_color(GRB_YELLOW, true);
            ws2812b_render();
        break;
        case 1:
            ws2812b_fill_all(GRB_GREEN);
            play_color(GRB_GREEN, true);
            ws2812b_render();
        break;
        default:
            ws2812b_clear();
            Game.onstart();
            return 0;
        break;
    }
    countdown_value--;
    return 1000 * 1000;
}

void countdown() {
    ws2812b_clear();
    countdown_value = 3;
    Game.timer = add_alarm_in_ms(100, countdown_step, &Game, true);
}

void gameover(Player_t winner, uint8_t pixel_count) {
    disable_all_buttons();
    Game.running = false;
    // Just in case, remove any other animation
    stop_animations();

    ws2812b_clear();
    ws2812b_render();

    ws2812b_config_set_fps(10);

    if (winner == PLAYER_1) {
        Game.fxs[PLAYER_1] = ws2812b_animate(PIX_MIN_1, PIX_MIN_1 + pixel_count - 1, FX_BLINK, colors_white, 0, 6);
    } else if (winner == PLAYER_2) {
        Game.fxs[PLAYER_2] = ws2812b_animate(PIX_MAX_2 - pixel_count + 1, PIX_MAX_2, FX_BLINK, colors_white, 0, 6);
    } else {
        // Draw: check if both players completed
        if (pixel_count == NUM_PIXELS) {
            // No winner - flash all pixels
            Game.fxs[NO_PLAYER] = ws2812b_animate(PIX_MIN_1, PIX_MAX_2, FX_BLINK, colors_white, 0, 6);
        } else {
            // Both players completed - celebration effect. You had to scroll this far for a confirmation that, no, you never actually managed to beat the game.
            Game.fxs[NO_PLAYER] = ws2812b_animate(PIX_MIN_1, PIX_MAX_2, FX_RANDOM, colors_rgb_ycm, 0, 6);
        }
    }
    play_melody(GAMEOVER);
    melody_set_callback(Game.oncomplete);
}
