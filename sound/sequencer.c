#include "pico/stdlib.h"

#include "sequencer.h"

Sequencer sequencer;
repeating_timer_t sequencer_timer;

int16_t * _notes;
uint8_t num_voices;
uint16_t beat_ms = 125; // 125ms beat = 120bpm

static void noop(void *user_data) { ; }

void sequencer_load(uint8_t _num_voices, const int16_t *notes, uint16_t length) {
  sequencer.track_length = length;
  sequencer.beat_ms = beat_ms;
  sequencer.callback = noop;
  sequencer_set_tempo(120);
  num_voices = _num_voices;
  _notes = (int16_t *)notes;
}

void sequencer_start(bool loop) {
  sequencer.start_time = time_us_64();
  sequencer.loop = loop;
  sequencer.playing = true;
  add_repeating_timer_ms(10, seq_timer_callback, NULL, &sequencer_timer);
}

void sequencer_stop() {
  sequencer.playing = false;
  cancel_repeating_timer(&sequencer_timer);
}

void sequencer_task(){
  if(!sequencer.playing) { return; }
  static uint16_t prev_beat = 1;
  static uint16_t beat = 0;

  uint64_t tick_ms = (time_us_64() - sequencer.start_time) / 1000;

  beat = (tick_ms / sequencer.beat_ms);
  if(beat >= sequencer.track_length) { // We reached the end of the track
    if(sequencer.loop) { beat = beat % sequencer.track_length; }
    else {
      sequencer_stop();
      sequencer.callback(&sequencer);
      return;
    }
  }

  if (beat == prev_beat) return;
  prev_beat = beat;

  for(uint8_t i = 0; i < num_voices; i++) {
    int16_t note = _notes[i*sequencer.track_length + beat];
    if(note > 0) {
      play_note(note);
    }
  }
}

bool seq_timer_callback(repeating_timer_t *timer) {
  sequencer_task();
  return true;
}

void sequencer_set_tempo(uint16_t bpm) {
  beat_ms = 60 * 1000 / bpm / 4;
  sequencer.beat_ms = beat_ms;
}

void sequencer_set_callback(void (*callback)(void *user_data)) {
    sequencer.callback = callback;
};

void play_note(int16_t note){
  audio_play_once(samples[note], SAMPLE_LENGTH);
}