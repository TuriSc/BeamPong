#include "beamshot.h"
#include <ws2812b_animation.h>   // https://github.com/TuriSc/RP2040-WS2812B-Animation
#include <button.h>              // https://github.com/TuriSc/RP2040-Button
#include <stdio.h>
#include "pico/stdlib.h"
#include "game.h"
#include "config.h"

extern Game_t *game;

Pixel_t pixels[BS_MAX_PIXELS];

// Pending colors for shot combination
static uGRB32_t pending_color[3] = {0};  // Index by Player_t

// Life indicator
static const uGRB32_t life_colors[8] = {
    GRB_RED,
    GRB_RED | GRB_GREEN,            // Yellow
    GRB_RED | GRB_GREEN | GRB_BLUE, // White
    GRB_GREEN,
    GRB_GREEN | GRB_BLUE,           // Cyan
    GRB_BLUE,
    GRB_RED | GRB_GREEN | GRB_BLUE, // White
    GRB_RED | GRB_BLUE              // Magenta
};
static uint8_t indicator_frame[3] = {0, 0, 0};

static void bs_start();
static void bs_shot(button_t *button_p);
static void bs_new_pixel(Player_t player, uGRB32_t color);
static Pixel_t* bs_get_free_pixel(Player_t player);
static int64_t bs_step(alarm_id_t id, void *user_data);
static void bs_goal(Player_t player);

void bs_init(Game_t *Game_ptr) {
    game = Game_ptr;
    // Reset game state
    game->score[PLAYER_1] = 0;
    game->score[PLAYER_2] = 0;
    game->steps_num = 1;
    // Clear all pixels from previous game
    for(uint8_t i=0; i<BS_MAX_PIXELS; i++) {
        pixels[i].active = false;
    }
    disable_all_buttons();
    if (game->timer) { cancel_alarm(game->timer); }
    play_melody(BEAMSHOT);
    // Play intro animation with countdown
    start_game_intro_animation(colors_green, bs_start);
}

static void bs_start() {
    assign_all_buttons(bs_shot);

    // Start the game timer
    game->timer = add_alarm_in_ms(BS_DELAY, bs_step, NULL, true);
}

static void bs_shot(button_t *button_p) {
    button_t *button = (button_t*)button_p;
    if (!button) { return; }
    if(button->state) { return; } // Ignore release event

    Player_t player;
    uGRB32_t shot_color;

    switch(button->pin) {
        case P1_R:
            player = PLAYER_1;
            shot_color = GRB_RED;
        break;
        case P2_R:
            player = PLAYER_2;
            shot_color = GRB_RED;
        break;
        case P1_G:
            player = PLAYER_1;
            shot_color = GRB_GREEN;
        break;
        case P2_G:
            player = PLAYER_2;
            shot_color = GRB_GREEN;
        break;
        case P1_B:
            player = PLAYER_1;
            shot_color = GRB_BLUE;
        break;
        case P2_B:
            player = PLAYER_2;
            shot_color = GRB_BLUE;
        break;
        default:
            return;
    }

    // Accumulate color for this player's pending shot
    pending_color[player] |= shot_color;
    ws2812b_cancel(game->fxs[player]);

    game->last_press = time_us_64(); // Used for inactivity check
}

static void bs_new_pixel(Player_t player, uGRB32_t color) {
    Pixel_t *pixel = bs_get_free_pixel(player);

    if (pixel) {
        play_color(color, false);
        pixel->active = true;
        pixel->color = color;
        pixel->position = (player == PLAYER_1 ? PIX_MIN_1 : PIX_MAX_2);
        pixel->direction = (player == PLAYER_1 ? 1 : -1);
    } else {
        // No pixel available, play a SFX instead
        play_sfx(TICK);
    }
}

static Pixel_t* bs_get_free_pixel(Player_t player) {
    // The first half of pixels are for Player 1, the last half for Player 2
    for(uint8_t i=(player == PLAYER_1 ? 0 : BS_HALF_MAX_PIXELS); \
        i<(player == PLAYER_1 ? BS_HALF_MAX_PIXELS : BS_MAX_PIXELS); i++) {
        if(!pixels[i].active) { return &pixels[i]; }
    }
    return NULL;
}

static int64_t bs_step(alarm_id_t id, void *user_data) {
    // Create pixels from pending colors
    if (pending_color[PLAYER_1] != GRB_BLACK) {
        bs_new_pixel(PLAYER_1, pending_color[PLAYER_1]);
        pending_color[PLAYER_1] = GRB_BLACK;
    }
    if (pending_color[PLAYER_2] != GRB_BLACK) {
        bs_new_pixel(PLAYER_2, pending_color[PLAYER_2]);
        pending_color[PLAYER_2] = GRB_BLACK;
    }

    ws2812b_clear();
    uGRB32_t bs_buffer[NUM_PIXELS] = {0};

    for(uint8_t i=0; i<BS_MAX_PIXELS; i++) {
        if(pixels[i].active) {
            // Set the pixel color at this position
            bs_buffer[pixels[i].position] = pixels[i].color;
            // Check for same-color collisions
            for(uint8_t j=0; j<BS_MAX_PIXELS; j++) {
                if(i != j && \
                pixels[j].active && \
                pixels[i].position == pixels[j].position && \
                pixels[i].color == pixels[j].color) {
                    // Play the note of the color, one octave up
                    play_color(pixels[i].color, true);
                    pixels[i].active = false;
                    pixels[j].active = false;
                }
            }
            // Check the boundaries
            if(pixels[i].position < PIX_MIN_1) {
                bs_buffer[PIX_MIN_1] = pixels[i].color;
                bs_goal(PLAYER_2);
                pixels[i].active = false;
            } else if(pixels[i].position > PIX_MAX_2) {
                bs_buffer[PIX_MAX_2] = pixels[i].color;
                bs_goal(PLAYER_1);
                pixels[i].active = false;
            }
            // Move the pixel
            pixels[i].position += pixels[i].direction;
        }
    }

    if(!game->running) { return 0; }

    // Life indicator: color cycle shrinks as lives decrease
    uint8_t p1_lives = BS_SCORE_TO_WIN - game->score[PLAYER_2];
    uint8_t p2_lives = BS_SCORE_TO_WIN - game->score[PLAYER_1];

    // Advance frame counters
    indicator_frame[PLAYER_1]++;
    indicator_frame[PLAYER_2]++;

    // Player 1 indicator
    if (bs_buffer[PIX_MIN_1] == GRB_BLACK) {
        if (p1_lives == 1) {
            // Critical: alternate red and black
            bs_buffer[PIX_MIN_1] = (indicator_frame[PLAYER_1] % 2) ? GRB_RED : GRB_BLACK;
        } else {
            // Cycle through available colors
            uint8_t num_colors = (p1_lives > 8) ? 8 : p1_lives;
            bs_buffer[PIX_MIN_1] = life_colors[indicator_frame[PLAYER_1] % num_colors];
        }
    }

    // Player 2 indicator
    if (bs_buffer[PIX_MAX_2] == GRB_BLACK) {
        if (p2_lives == 1) {
            // Critical: alternate red and black
            bs_buffer[PIX_MAX_2] = (indicator_frame[PLAYER_2] % 2) ? GRB_RED : GRB_BLACK;
        } else {
            // Cycle through available colors
            uint8_t num_colors = (p2_lives > 8) ? 8 : p2_lives;
            bs_buffer[PIX_MAX_2] = life_colors[indicator_frame[PLAYER_2] % num_colors];
        }
    }

    // Prepare the strip for rendering
    for(uint8_t i=0; i<NUM_PIXELS; i++) {
        ws2812b_put(i, bs_buffer[i]);
    }
    ws2812b_render();

    game->steps_num++;
    return BS_DELAY * 1000;
}

static void bs_goal(Player_t player) {
    play_sfx(GOAL);
    if(++game->score[player] == BS_SCORE_TO_WIN) {
        cancel_alarm(game->timer);
        gameover(player, BS_SCORE_TO_WIN);
        return;
    }
}