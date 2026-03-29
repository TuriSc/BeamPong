#ifndef MELODIES_H
#define MELODIES_H

#include "notes.h"

#define MELODY_BEAMPONG_LENGTH    8
#define MELODY_BEAMPONG_BPM       160
const int16_t melody_beampong[1][MELODY_BEAMPONG_LENGTH] = {
  {
    DS5, 0,  AS4, 0,
    DS5, 0,  FS4, 0,
  },
};

#define MELODY_BEAMSHOT_LENGTH    8
#define MELODY_BEAMSHOT_BPM       160
const int16_t melody_beamshot[1][MELODY_BEAMSHOT_LENGTH] = {
  {
    FS3, 0,  CS3, 0,
    AS2, 0,  CS3, 0,
  },
};

#define MELODY_BEAMHOP_LENGTH    8
#define MELODY_BEAMHOP_BPM       160
const int16_t melody_beamhop[1][MELODY_BEAMHOP_LENGTH] = {
  {
    AS2, 0,  CS3, 0,
    DS5, 0,  AS4, 0,
  },
};

#define MELODY_GAME_SELECTION_LENGTH    20
#define MELODY_GAME_SELECTION_BPM       160
const int16_t melody_game_selection[2][MELODY_GAME_SELECTION_LENGTH] = {
  {
    FS4, 0,  DS5, 0,
    AS4, 0,  FS4, 0,
    DS4, 0,  CS4, 0,
    FS4, 0,  DS4, 0,
    CS4, 0,    0,  0,
  },
  {
    FS3, 0,  DS4, 0,
    AS3, 0,  FS3, 0,
    DS3, 0,  CS3, 0,
    0,   0,    0, 0,
    0,   0,    0, 0,
  }
};

#define MELODY_SCORE_LENGTH    32
#define MELODY_SCORE_BPM       160
const int16_t melody_score[2][MELODY_SCORE_LENGTH] = {
  {
    AS4, 0, 0, 0,   0, 0,   0, 0,
    GS4, 0, 0, 0, FS4, 0,  0, 0,
    CS4, 0, 0, 0,   0, 0,   0, 0,
    CS5, 0, 0, 0,   0, 0,   0, 0,
  },
  {
    FS4, 0, 0, 0,   0, 0, AS3, 0,
    FS3, 0, 0, 0,   0, 0,   0, 0,
    CS3, 0, 0, 0,   0, 0,   0, 0,
    CS4, 0, 0, 0,   0, 0,   0, 0,
  },
};

#define MELODY_GAMEOVER_LENGTH    32
#define MELODY_GAMEOVER_BPM       120
const int16_t melody_gameover[2][MELODY_GAMEOVER_LENGTH] = {
  {
    AS3, FS3, CS4, CS3, CS4, DS4, CS4, CS5,
    AS3, CS4, DS4, DS3, DS4, FS4, DS4, DS5,
      0, AS4,   0, FS4,   0, GS4,   0, DS4,
      0, AS3,   0, DS3,   0,   0,   0,   0,
  },
  {
    AS2,   0, AS2,   0, DS3,   0, DS3,   0,
    CS3,   0, CS3,   0, FS3,   0, GS3,   0,
    AS3,   0, FS3,   0, GS3,   0, DS3,   0,
    CS3,   0, CS3,   0, CS3,   0,   0,   0,
  },
};

#define MELODY_LOW_BATT_LENGTH    16
#define MELODY_LOW_BATT_BPM       80
const int16_t melody_low_batt[2][MELODY_LOW_BATT_LENGTH] = {
  {
    CS4, FS3, AS3, CS3,
      0,   0,   0,   0,
      0,   0,   0,   0,
      0,   0,   0,   0,
  },
  {
    AS2,   0, AS2,   0,
      0,   0,   0,   0,
      0,   0,   0,   0,
      0,   0,   0,   0,
  },
};

#endif