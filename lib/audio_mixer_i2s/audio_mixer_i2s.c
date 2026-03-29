/**
 * @file audio_mixer_i2s.c
 * @brief Audio mixer implementation for I2S audio output
 */

#include "audio_mixer_i2s.h"
#include "sound_i2s.h"
#include "config.h"
#include <string.h>

// Audio source state
typedef struct {
    const int16_t *samples;  // Sample data (16-bit signed)
    uint32_t position;       // Current playback position
    uint32_t length;         // Total length in samples
    bool active;             // Is this source playing?
} audio_source_t;

// Global state
static audio_source_t audio_sources[AUDIO_MAX_SOURCES];
static int16_t *last_buffer = NULL;
static uint16_t samples_per_buffer;
static uint16_t global_volume = 256;  // 256 = 1.0x (full volume)

void audio_mixer_init(int sample_freq) {
    // Initialize all sources as inactive
    for (int i = 0; i < AUDIO_MAX_SOURCES; i++) {
        audio_sources[i].active = false;
        audio_sources[i].samples = NULL;
        audio_sources[i].position = 0;
        audio_sources[i].length = 0;
    }

    // Configure I2S audio
    struct sound_i2s_config sound_config = {
#ifdef I2S_PIO_NUM
        .pio_num = I2S_PIO_NUM,
#else
        .pio_num = 0,  // Default to PIO 0
#endif
        .pin_scl = PICO_AUDIO_I2S_CLOCK_PIN_BASE,
        .pin_sda = PICO_AUDIO_I2S_DATA_PIN,
        .pin_ws = PICO_AUDIO_I2S_CLOCK_PIN_BASE + 1,
        .sample_rate = sample_freq,
        .bits_per_sample = 16,
#ifdef AUDIO_BUFFER_LENGTH
        .samples_per_buffer = AUDIO_BUFFER_LENGTH,
#else
        .samples_per_buffer = 256,  // Default buffer size
#endif
    };

#ifdef AUDIO_BUFFER_LENGTH
    samples_per_buffer = AUDIO_BUFFER_LENGTH;
#else
    samples_per_buffer = 256;
#endif

    // Initialize I2S audio
    sound_i2s_init(&sound_config);
    last_buffer = NULL;
}

int audio_play_once(const int16_t *samples, int len) {
    // Find an inactive source
    for (int i = 0; i < AUDIO_MAX_SOURCES; i++) {
        if (!audio_sources[i].active) {
            audio_sources[i].samples = samples;
            audio_sources[i].position = 0;
            audio_sources[i].length = len;
            audio_sources[i].active = true;
            return i;
        }
    }
    return -1;  // No available sources
}

void audio_source_stop(int source_id) {
    if (source_id >= 0 && source_id < AUDIO_MAX_SOURCES) {
        audio_sources[source_id].active = false;
    }
}

bool audio_source_is_active(int source_id) {
    if (source_id >= 0 && source_id < AUDIO_MAX_SOURCES) {
        return audio_sources[source_id].active;
    }
    return false;
}

void audio_mixer_set_volume(uint16_t volume) {
    global_volume = volume;
}

void audio_mixer_step(void) {
    // Get the next buffer to fill
    int16_t *buffer = sound_i2s_get_next_buffer();

    // Only process if we have a new buffer
    if (buffer != last_buffer) {
        last_buffer = buffer;

        // Clear the buffer (stereo, so 2 samples per frame)
        memset(buffer, 0, samples_per_buffer * 2 * sizeof(int16_t));

        // Mix all active sources
        for (int src = 0; src < AUDIO_MAX_SOURCES; src++) {
            if (!audio_sources[src].active) {
                continue;
            }

            audio_source_t *source = &audio_sources[src];

            // Mix this source into the buffer
            for (uint16_t i = 0; i < samples_per_buffer; i++) {
                if (source->position >= source->length) {
                    // Source finished playing
                    source->active = false;
                    break;
                }

                // Get 16-bit sample and apply volume (256 = 1.0x)
                int32_t sample_scaled = ((int32_t)source->samples[source->position] * global_volume) >> 8;

                // Mix into both channels (stereo output)
                // Use saturation to prevent clipping
                int32_t left = (int32_t)buffer[i * 2] + sample_scaled;
                int32_t right = (int32_t)buffer[i * 2 + 1] + sample_scaled;

                // Clamp to 16-bit range
                if (left > 32767) left = 32767;
                if (left < -32768) left = -32768;
                if (right > 32767) right = 32767;
                if (right < -32768) right = -32768;

                buffer[i * 2] = (int16_t)left;
                buffer[i * 2 + 1] = (int16_t)right;

                source->position++;
            }
        }
    }
}
