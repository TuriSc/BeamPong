#include "beampong.h"
#include <ws2812b_animation.h>   // https://github.com/TuriSc/RP2040-WS2812B-Animation
#include <button.h>              // https://github.com/TuriSc/RP2040-Button
#include <stdio.h>
#include "pico/stdlib.h"
#include "game.h"
#include "config.h"

Game_t *game;

int16_t ball_pos;
int8_t direction;
uint8_t bp_delay_ms;
uint16_t bounces;
bool service_delay_set;
uGRB32_t color;
uGRB32_t response;
Player_t sender;
Player_t server;  // The player who served this point

// Server indicator
static const uGRB32_t server_colors[7] = {
    GRB_RED,
    GRB_RED | GRB_GREEN,        // Yellow
    GRB_GREEN,
    GRB_GREEN | GRB_BLUE,       // Cyan
    GRB_BLUE,
    GRB_RED | GRB_GREEN | GRB_BLUE,  // White
    GRB_RED | GRB_BLUE          // Magenta
};
static uint8_t server_indicator_frame = 0;

// Forward declarations
static void bp_reset_point();
static void bp_wait_player_select();
static void bp_player_select(button_t *button_p);
static void bp_enable_sender_input();
static void bp_service(button_t *button_p);
static int64_t bp_service_commit(alarm_id_t id, void *user_data);
static int64_t bp_step(alarm_id_t id, void *user_data);
static Player_t bp_swap_players();
static bool bp_check_response();
static void bp_goal();
static void bp_rebound(button_t *button_p);
static void bp_show_score();
static int64_t bp_show_score_complete();

void bp_init(Game_t *Game_ptr) {
    game = Game_ptr;
    // Reset game state
    sender = NO_PLAYER;
    server = NO_PLAYER;
    game->score[PLAYER_1] = 0;
    game->score[PLAYER_2] = 0;
    disable_all_buttons();
    if (game->timer) { cancel_alarm(game->timer); }
    play_melody(BEAMPONG);
    // Play intro animation with countdown
    start_game_intro_animation(colors_red, bp_wait_player_select);
}

static void bp_reset_point() {
    color = GRB_BLACK;
    response = GRB_BLACK;
    bp_delay_ms = BP_DEFAULT_DELAY;
    ball_pos = ((sender == PLAYER_1) ? PIX_MIN_1 : PIX_MAX_2);
    direction = ((sender == PLAYER_1) ? 1 : -1);
}

static void bp_wait_player_select() {
    ws2812b_clear();
    assign_all_buttons(bp_player_select);
    ws2812b_config_set_fps(6);
    game->fxs[PLAYER_1] = ws2812b_animate(PIX_MIN_1, PIX_MIN_1, FX_BLINK, colors_white, 0, 6);
    game->fxs[PLAYER_2] = ws2812b_animate(PIX_MAX_2, PIX_MAX_2, FX_BLINK, colors_white, 0, 6);
}

static void bp_player_select(button_t *button_p) {
    button_t *button = (button_t*)button_p;
    if (!button) { return; }
    if(button->state) { return; } // Ignore release event
    switch(button->pin) {
        case P1_R:
        case P1_G:
        case P1_B:
            sender = PLAYER_1;
            server = PLAYER_1;
        break;
        case P2_R:
        case P2_G:
        case P2_B:
            sender = PLAYER_2;
            server = PLAYER_2;
        break;
    }
    // Turn off blinking indicator
    stop_animations();

    bp_reset_point();
    bp_enable_sender_input();
    bp_service(button); // Direct call
}

static void bp_service(button_t *button_p) {
    button_t *button = (button_t*)button_p;
    if (!button) { return; }
    if(button->state) { return; } // Ignore button release events
    // On press:
    switch(button->pin) {
        case P1_R:
        case P2_R:
            color |= GRB_RED;
        break;
        case P1_G:
        case P2_G:
            color |= GRB_GREEN;
        break;
        case P1_B:
        case P2_B:
            color |= GRB_BLUE;
        break;
    }
    // Delay so that multiple colors can be combined
    if(!service_delay_set) {
        if (game->timer) { cancel_alarm(game->timer); }
        game->timer = add_alarm_in_ms(BP_FORGIVENESS, bp_service_commit, NULL, true);
        service_delay_set = true;
    }

    stop_animations();

    game->last_press = time_us_64(); // Used for inactivity check
}

static int64_t bp_service_commit(alarm_id_t id, void *user_data) {
    disable_all_buttons();
    bounces = 0;
    play_color(color, false);
    service_delay_set = false;
    if (game->timer) { cancel_alarm(game->timer); }
    game->timer = add_alarm_in_ms(bp_delay_ms, bp_step, NULL, true);
    return 0;
}

static void bp_enable_sender_input() {
    ws2812b_config_set_fps(6);
    if(sender == PLAYER_1) {
        game->btn_1r->onchange = bp_service;
        game->btn_1g->onchange = bp_service;
        game->btn_1b->onchange = bp_service;
        game->btn_2r->onchange = noop;
        game->btn_2g->onchange = noop;
        game->btn_2b->onchange = noop;
        game->fxs[PLAYER_1] = ws2812b_animate(PIX_MIN_1, PIX_MIN_1, FX_BLINK, colors_white, 0, 6);
    } else {
        game->btn_1r->onchange = noop;
        game->btn_1g->onchange = noop;
        game->btn_1b->onchange = noop;
        game->btn_2r->onchange = bp_service;
        game->btn_2g->onchange = bp_service;
        game->btn_2b->onchange = bp_service;
        game->fxs[PLAYER_2] = ws2812b_animate(PIX_MAX_2, PIX_MAX_2, FX_BLINK, colors_white, 0, 6);
    }
    ws2812b_render();
}

static Player_t bp_swap_players() {
    if(sender == NO_PLAYER) { return NO_PLAYER; }   // This condition will never be met. 
                                                    // However, this is C software, and we have to take into account the possibility
                                                    // of quantum leaks creeping into procedural aberrations. 
    if(sender == PLAYER_1) { return PLAYER_2; }
    return PLAYER_1;
}

static int64_t bp_step(alarm_id_t id, void *user_data) {
    ws2812b_clear();
    bool at_home = (sender == PLAYER_1 && ball_pos == PIX_MAX_2) ||
                   (sender == PLAYER_2 && ball_pos == PIX_MIN_1);
    if (sender == PLAYER_1 && ball_pos == PIX_MAX_2) {
        // Ball reaching PLAYER_2 home LED
        game->btn_2r->onchange = bp_rebound;
        game->btn_2g->onchange = bp_rebound;
        game->btn_2b->onchange = bp_rebound;
    } else if (sender == PLAYER_2 && ball_pos == PIX_MIN_1) {
        // Ball reaching PLAYER_1 home LED
        game->btn_1r->onchange = bp_rebound;
        game->btn_1g->onchange = bp_rebound;
        game->btn_1b->onchange = bp_rebound;
    } else if ((sender == PLAYER_1 && ball_pos > PIX_MAX_2) ||
        (sender == PLAYER_2 && ball_pos < PIX_MIN_1) ) {
            // Ball is past the home LED, time to check the response
            if (!bp_check_response()) {
                disable_all_buttons();
                bp_goal();
                // Cancel the repeating timer
                return 0;
            }
            // The response was correct, bounce back
            direction *= -1;
            color = response;
            ball_pos += direction * 2;
            sender = bp_swap_players();
            // Increase the game speed
            bp_delay_ms -= BP_DELAY_INC;
            if(bp_delay_ms < BP_MIN_DELAY) { bp_delay_ms = BP_MIN_DELAY; }
            // Play the corresponding note
            play_color(color, (++bounces % 2));
    }

    // Server indicator
    int16_t server_home = (server == PLAYER_1) ? PIX_MIN_1 : PIX_MAX_2;
    if (ball_pos != server_home) {
        ws2812b_put(server_home, server_colors[server_indicator_frame]);
        if (++server_indicator_frame >= 7) {
            server_indicator_frame = 0;
        }
    }

    ws2812b_put(ball_pos, color);
    ws2812b_render();

    // Only clear response if not at home position
    if (!at_home) {
        response = GRB_BLACK;
    }
    ball_pos += direction;

    return bp_delay_ms * 1000;
}

static void bp_rebound(button_t *button_p) {
    button_t *button = (button_t*)button_p;
    if (!button) { return; }
    if(!button->state) { // On press
        switch(button->pin) {
            case P1_R:
            case P2_R:
                response |= GRB_RED;
            break;
            case P1_G:
            case P2_G:
                response |= GRB_GREEN;
            break;
            case P1_B:
            case P2_B:
                response |= GRB_BLUE;
            break;
        }
    }
    game->last_press = time_us_64(); // Used for inactivity check
}

static bool bp_check_response() {
    Player_t responding_player = bp_swap_players();

    // Miss - no response at all
    if(response == GRB_BLACK) { return false; }

    if(responding_player == server) {
        // The point server can choose any of the seven valid colors
        return true;
    } else {
        // The receiver must match the color exactly
        return (color == response);
    }
}

static void bp_goal() {
    if (game->timer) { cancel_alarm(game->timer); }
    if(++game->score[sender] >= BP_SCORE_TO_WIN) {
        gameover(sender, BP_SCORE_TO_WIN);
        return;
    }
    bp_show_score();
}

static void bp_show_score() {
    ws2812b_clear();
    play_melody(SCORE);
    if(game->score[PLAYER_1] > 0 ) {
        game->fxs[PLAYER_1] = ws2812b_animate(PIX_MIN_1, game->score[PLAYER_1] -1,
                                            FX_WIPE, colors_white, 1, 50);
    }
    if(game->score[PLAYER_2] > 0 ) {
        game->fxs[PLAYER_2] = ws2812b_animate(PIX_MAX_2, PIX_MAX_2 - (game->score[PLAYER_2] -1),
                                            FX_WIPE, colors_white, 1, 50);
    }
    if (game->timer) { cancel_alarm(game->timer); }
    game->timer = add_alarm_in_ms(3000, bp_show_score_complete, NULL, true);
}

static int64_t bp_show_score_complete() {
    sender = bp_swap_players(); // The player who just lost the point will serve next
    server = sender; // New point, new server
    bp_reset_point();
    ws2812b_clear();
    bp_enable_sender_input();
    return 0;
}