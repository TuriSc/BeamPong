#ifndef BEAMPONG_CONFIG_H
#define BEAMPONG_CONFIG_H

/* Device identifiers */
#define PROGRAM_NAME            "Beampong"
#define PROGRAM_DESC            "A tabletop arcade game for two players, with multiple play modes."
#define PROGRAM_VERSION         "1.0.0"
#define PROGRAM_URL             "https://turiscandurra.com/"

/* I/O */
#define LED_PIN                 PICO_DEFAULT_LED_PIN
#define LED_PIN_DESC            "Power-on LED"

/* I2S audio configuration */
#define DEFAULT_VOLUME 255           // 0-255 (can be controlled by holding buttons at startup)

#define PICO_AUDIO_I2S_DATA_PIN         10 // I2S DIN
#define PICO_AUDIO_I2S_CLOCK_PIN_BASE   11 // I2S BCK
                                           // 12 is LRCK
/* Pin definitions */
#define P1_R                    15
#define P1_R_DESC               "Player 1 red push switch"
#define P1_G                    14
#define P1_G_DESC               "Player 1 green push switch"
#define P1_B                    13
#define P1_B_DESC               "Player 1 blue push switch"
#define P2_R                    8
#define P2_R_DESC               "Player 2 red push switch"
#define P2_G                    7
#define P2_G_DESC               "Player 2 green push switch"
#define P2_B                    6
#define P2_B_DESC               "Player 2 blue push switch"

#define WS2812B_PIN             2
#define WS2812B_PIN_DESC        "WS2812B LED strip data pin"
#define NUM_PIXELS              16 // The number of pixels in your strip. Should be even

#define INACTIVE_TIMEOUT        5*60*1000*1000 // Five minutes, in us

/* Game-specific settings */
// Beampong
#define BP_DEFAULT_DELAY        180     // The speed the game Beampong starts with, in ms.
                                        // A higher delay means the ball will be slower. Max 255.
#define BP_MIN_DELAY            40      // The lowest delay, matching the fastest speed the ball can get, in ms.
#define BP_DELAY_INC            10      // The amount by which the ball accelerates with each bounce, in ms.
#define BP_FORGIVENESS          10      // Time window during which multiple responses are collected
                                        // and combined into secondary colors, in ms.
#define BP_SCORE_TO_WIN         NUM_PIXELS / 2 // How many points are required to win the game.

// Beamshot
#define BS_DELAY                220     // The speed of the game Beamshot, in ms.
#define BS_MAX_PIXELS           6       // No more than three simultaneous pixels per player.
#define BS_HALF_MAX_PIXELS      BS_MAX_PIXELS / 2
#define BS_SCORE_TO_WIN         8       // How many goals are required to win the game.

// Beamhop
#define BH_DELAY                600     // The speed of the game Beamhop, in ms.
#define BH_FORGIVENESS          50      // Additional time window during which a response that's too early is considered valid.
                                        // Affects the game tempo.
#define BH_SCORE_TO_WIN         NUM_PIXELS // Number of mistakes the opponent needs to make for a player to win.

#endif /* BEAMPONG_CONFIG_H */