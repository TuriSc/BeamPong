#ifndef SEQUENCER_H
#define SEQUENCER_H
#include "pico/stdlib.h"
#include "audio_mixer_i2s.h"
#include "samples.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Sequencer {
  void (*callback)(void *user_data);
  uint16_t track_length;
  uint64_t start_time;
  uint16_t beat_ms;
  bool playing;
  bool loop;
} Sequencer;

void sequencer_load(uint8_t _num_voices, const int16_t *notes, uint16_t length);
void sequencer_start(bool loop);
void sequencer_stop();
void sequencer_set_callback(void (*callback)(void *user_data));
void sequencer_task();
void sequencer_set_tempo(uint16_t bpm);
bool seq_timer_callback(repeating_timer_t *timer);
void play_note(int16_t note);

#ifdef __cplusplus
}
#endif

#endif