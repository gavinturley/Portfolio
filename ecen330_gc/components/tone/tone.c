#include "tone.h"
#include "math.h"
#include "stdlib.h"

static uint8_t *tone_waveform_buffer = NULL;
static uint32_t global_sample_hz;

#define LOWEST_VOLTAGE 0
#define MIDDLE_VOLTAGE 128.0f
#define HIGHEST_VOLTAGE 255.0f
#define AMPLITUDE 127.0f
#define QUARTER 4.0f

int32_t tone_init(uint32_t sample_hz) {
    if (sample_hz < (LOWEST_FREQ * 2)) {
      return -1;
    }

    global_sample_hz = sample_hz;
    sound_init(sample_hz);

    uint32_t size_of_buffer = sample_hz / LOWEST_FREQ;

    tone_waveform_buffer = malloc(size_of_buffer * sizeof(*tone_waveform_buffer));

    if (tone_waveform_buffer == NULL) {
        return -1;
    }

    return 0;
}

int32_t tone_deinit(void) {
    free(tone_waveform_buffer);
    tone_waveform_buffer = NULL;    
    sound_deinit();
    return 0;
}

void tone_start(tone_t tone, uint32_t freq) {
    if (tone_waveform_buffer == NULL) {
        return;
    }

    if (freq < LOWEST_FREQ) {
        return;
    }

    if (tone >= LAST_T) {
        return;
    }

    uint32_t N = global_sample_hz / freq;

    // Generating one cycle of the wave
    switch(tone) {
        case SINE_T:
            for (int i = 0; i < N; i++) {
                float v = MIDDLE_VOLTAGE + AMPLITUDE * sinf(2.0f * (float)M_PI * i / N);
                tone_waveform_buffer[i] = (uint8_t)v;
            }
            break;
        case SQUARE_T:
            for (int i = 0; i < N; i++) {
                tone_waveform_buffer[i] = (i < N / 2) ? 0xFF : 0x00;
            }
            break;
        case TRIANGLE_T:
            float quarter = N / 4.0f;
            float three_quarter = 3.0f * N / 4.0f;
            for (uint32_t i = 0; i < N; i++) {
                float y;
                if (i < quarter) {
                    float m = (HIGHEST_VOLTAGE - MIDDLE_VOLTAGE) / quarter;
                    y = m * i + MIDDLE_VOLTAGE;
                } else if (i < three_quarter) {
                    float m = (0.0f - HIGHEST_VOLTAGE) / (N / 2.0f);
                    float b = HIGHEST_VOLTAGE - m * quarter;
                    y = m * i + b;
                } else {
                    float m = MIDDLE_VOLTAGE / quarter;
                    float b = 0.0f - m * three_quarter;
                    y = m * i + b;
                }
                if (y > HIGHEST_VOLTAGE) {
                    y = HIGHEST_VOLTAGE;
                }
                if (y < 0.0f) {
                    y = 0.0f;
                }
                tone_waveform_buffer[i] = (uint8_t)y;
            }
            break;
        case SAW_T:
            float half = N / 2.0f;
            for (uint32_t i = 0; i < N; i++) {
                float y;
                if (i < half) {
                    float m = (HIGHEST_VOLTAGE - MIDDLE_VOLTAGE) / half;
                    y = m * i + MIDDLE_VOLTAGE;
                } else {
                    float m = MIDDLE_VOLTAGE / half;
                    float b = 0.0f - m * half;
                    y = m * i + b;
                }
                if (y > HIGHEST_VOLTAGE) {
                    y = HIGHEST_VOLTAGE;
                }
                if (y < 0.0f) {
                    y = 0.0f;
                }
                tone_waveform_buffer[i] = (uint8_t)y;
            }
            break;
        default:
            return;
    }
    sound_cyclic(tone_waveform_buffer, N);
}

