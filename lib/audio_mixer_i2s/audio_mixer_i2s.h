/**
 * @file audio_mixer_i2s.h
 * @brief Audio mixer wrapper for I2S audio output
 * Provides a simple PWM-audio-compatible API on top of sound_i2s
 */

#ifndef AUDIO_MIXER_I2S_H_
#define AUDIO_MIXER_I2S_H_

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @def AUDIO_MAX_SOURCES
 * @brief Maximum number of simultaneous audio sources
 */
#define AUDIO_MAX_SOURCES 6

/**
 * @brief Initialize audio mixer and I2S output
 * @param sample_freq Sample frequency (typically 22050)
 */
void audio_mixer_init(int sample_freq);

/**
 * @brief Play a single audio sample (16-bit signed format)
 * @param samples Sample data (16-bit signed PCM)
 * @param len Sample length in samples (not bytes)
 * @return Index of the played source or -1 if none available
 */
int audio_play_once(const int16_t *samples, int len);

/**
 * @brief Stop an audio source
 * @param source_id Index of the source to stop
 */
void audio_source_stop(int source_id);

/**
 * @brief Check if an audio source is currently active/playing
 * @param source_id Index of the source to check
 * @return true if the source is active, false otherwise
 */
bool audio_source_is_active(int source_id);

/**
 * @brief Perform audio mixing and buffer filling
 * This should be called regularly to fill I2S buffers
 */
void audio_mixer_step(void);

/**
 * @brief Set the global volume level
 * @param volume Volume level from 0 (mute) to 256 (full volume)
 *               Values above 256 can be used for amplification
 */
void audio_mixer_set_volume(uint16_t volume);

#ifdef __cplusplus
}
#endif

#endif /* AUDIO_MIXER_I2S_H_ */
