#ifndef GAME_H
#define GAME_H

#include <ws2812b_animation.h>
#include <button.h>
#include "config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    void (*onstart)();
    void (*oncomplete)();
    bool running;
    uint64_t last_press;
    FX_t *fxs[3];
    uint8_t score[3];
    uint16_t steps_num;
    alarm_id_t timer;
    button_t *btn_1r;
    button_t *btn_1g;
    button_t *btn_1b;
    button_t *btn_2r;
    button_t *btn_2g;
    button_t *btn_2b;
} Game_t;

typedef enum {
    NO_PLAYER = 0,
    PLAYER_1  = 1,
    PLAYER_2  = 2
} Player_t;

typedef struct {
    bool active;
    int8_t position;
    uGRB32_t color;
    int8_t direction;
} Pixel_t;

#define PIX_MIN_1   0                   // The first pixel
#define PIX_MAX_1   NUM_PIXELS / 2 -1   // The first of the two middle pixels
#define PIX_MIN_2   NUM_PIXELS / 2      // The second of the two middle pixels
#define PIX_MAX_2   NUM_PIXELS -1       // The last pixel

#define BEAMPONG    0
#define BEAMSHOT    1
#define BEAMHOP     2
#define GAME_SEL    3
#define SCORE       4
#define GAMEOVER    5
#define LOW_BATT    6

// SFX's
#define GOAL    0
#define TICK    1
#define CLICK   2

// Common color arrays used across game modes
extern const uGRB32_t colors_white[8];
extern const uGRB32_t colors_red[8];
extern const uGRB32_t colors_green[8];
extern const uGRB32_t colors_blue[8];

void noop();
void disable_all_buttons();
void assign_all_buttons(void (*callback)(button_t*));
void start_game_intro_animation(const uGRB32_t *color_array, void (*on_complete)());
void stop_animations();
void stop_all_audio();
void battery_low_error();
void select_game(button_t *button_p);
void show_game_selection();
void enable_inactivity_timer();
void disable_inactivity_timer();
void play_melody(uint8_t melody);
void melody_set_callback(void (*callback)(void *user_data));
void play_color(uGRB32_t _color, bool octave_up);
void play_sfx(uint8_t sfx);
uGRB32_t note_to_GRB(uint16_t note);
void countdown();
Game_t* get_game();
void gameover(Player_t winner, uint8_t pixel_count);

#ifdef __cplusplus
}
#endif

#endif