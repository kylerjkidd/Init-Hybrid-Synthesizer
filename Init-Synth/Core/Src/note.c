/*
 ******************************************************************************
 * @file           : note.c
 * @brief          : waveform synthesis functions
 ******************************************************************************
 * @attention
 *
 * Copyright [2025] [Kyler J Kidd]
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 ******************************************************************************
 */

#define ARM_MATH_CM4

#include "dma.h"
#include "arm_math.h"
#include "i2s.h"
#include "math.h"
#include "stdint.h"
#include "stdbool.h"

#include "midi.h"
#include "note.h"
#include "serial.h"
#include "synth.h"
#include "system.h"

Oscillator osc;

float Calculate_Frequency(float note_number) {
    return A4_FREQ * powf(2.0, (note_number - 69.0) / 12.0); // MIDI note number for A4 is 69
}

float Calculate_Modulation_Index(int intensity) {

    float mod_index = 0;

    // 0-2  : 0.10 step size ; intensity 00-20 counts
    // 2-5  : 0.25 step size ; intensity 21-32 counts
    // 5-10 : 0.50 step size ; intensity 33-42 counts

    if(intensity < 21){

        mod_index = 0.10 * (float)intensity;

    } else if(intensity < 33) {

        mod_index = 0.25 * (float)intensity + 2;

    } else if(intensity < 43) {

        mod_index = 0.25 * (float)intensity + 2;
    }

    return mod_index;
}

float Calculate_Modulation_Ratio(int ratio) {

    float mod_ratio = 0;

    // 0.5-8 : 0.25 step size ; ratio 00-30 counts

    if(ratio < 31){

        mod_ratio = 0.25 * (float)ratio + 0.5;
    }

    return mod_ratio;
}

// Double buffer for DMA ping-pong operation
// Each sample needs left and right channel data
int16_t audio_buffer[BUFFER_SIZE * 2];  // Doubled for stereo
//ALIGN_32BYTES(int16_t audio_buffer[BUFFER_SIZE * 2]);  // Align for efficient DMA
volatile uint8_t current_buffer = 0;
volatile int current_wave = 1;

// Track which half of the buffer we're currently processing
static uint8_t current_half = 0;


typedef struct {
    int type;
    float frequency;    // Hz
    float phase_accu;   // Accumulated phase (not wrapped)
} WaveformParams;

static uint32_t current_phase = 0;
static uint32_t current_sample = 0;
int16_t direction = 1;  // 1 for increment, -1 for decrement

// Function to generate a single sample
static int16_t Generate_Sample(WaveformParams *params, float phase) {
    float sample = 0.0f;
    float wrapped_phase = fmodf(phase, 2.0f * PI);
    //float wrapped_phase = fmodf(*phase, 2.0f * PI);  // Wrap phase for trig functions
    //float wrapped_phase = phase - floorf(phase/(2.0f * PI)) * 2.0f * PI;
    //float wrapped_phase = *phase - floorf(*phase/(2.0f * PI)) * 2.0f * PI;
    //int16_t sample;

    switch (params->type) {
        case 1:
            sample = sinf(wrapped_phase);
            //sample = get_sample_from_lut(sine_lut, wrapped_phase);
            break;

        case 2:
            sample = (sinf(wrapped_phase) > 0.0f) ? 1.0f : -1.0f;
            //sample = get_sample_from_lut(square_lut, wrapped_phase);
            break;

        case 3:
            sample = 2.0f * fabsf(2.0f * (wrapped_phase/(2.0f * PI) - floorf(wrapped_phase/(2.0f * PI) + 0.5f))) - 1.0f;
            //sample = get_sample_from_lut(triangle_lut, wrapped_phase);
            break;

        case 4:
            sample = 2.0f * (wrapped_phase/(2.0f * PI) - floorf(0.5f + wrapped_phase/(2.0f * PI)));
            //sample = get_sample_from_lut(sawtooth_lut, wrapped_phase);
            break;
    }

    // convert to 16-bit integer
    return (int16_t)(sample * 32000);
}

void Fill_Buffer(uint16_t *i2s_buffer, uint32_t buffer_size, WaveformParams *left_params, WaveformParams *right_params) {

    // start from last accumulated phases
    float left_phase = left_params->phase_accu;
    float right_phase = right_params->phase_accu;

    // calculate phase increment per cycle
    float left_phase_increment = 2.0f * PI * left_params->frequency / SAMPLE_RATE;
    float right_phase_increment = 2.0f * PI * right_params->frequency / SAMPLE_RATE;

    for (int i = 0; i < buffer_size/2; i++)
    {
        int16_t left_sample = Generate_Sample(left_params, left_phase);
        int16_t right_sample = Generate_Sample(right_params, right_phase);

        // add phase increment with wraparound
        left_phase += left_phase_increment;
        right_phase += right_phase_increment;

        // load samples into buffer
        i2s_buffer[i*2] = left_sample;
        i2s_buffer[i*2 + 1] = right_sample;

    }

    // Store the accumulated phases for next buffer
    left_params->phase_accu = left_phase;
    right_params->phase_accu = right_phase;
}

// Initialize waveform parameters
void Init_Waveform_Parameters(WaveformParams *params, int type, float freq) {
    params->type = type;
    params->frequency = freq;
    params->phase_accu = 0.0f;  // Start with zero phase
}

// Waveform state
static WaveformParams left_channel;
static WaveformParams right_channel;

// DMA complete transfer callback
void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *hi2s) {

    // while a key is pressed, load the audio buffer
    if(sys.note_status_bit == 1) {

        Fill_Buffer((uint16_t*)&audio_buffer[0], BUFFER_SIZE, &left_channel, &right_channel);

    } else {
        // clear first half of buffer and stop DMA
        for(uint16_t i = 0; i < BUFFER_SIZE * 1; i++) {
            audio_buffer[i] = 0;
        }
        HAL_I2S_DMAStop(hi2s);
    }

    return;
}

// DMA half transfer callback
void HAL_I2S_TxHalfCpltCallback(I2S_HandleTypeDef *hi2s) {

    // while a key is pressed, load the audio buffer
    if(sys.note_status_bit == 1) {

        Fill_Buffer((uint16_t*)&audio_buffer[BUFFER_SIZE], BUFFER_SIZE, &left_channel, &right_channel);

    } else {
        // clear second half of buffer and stop DMA
        for(uint16_t i = BUFFER_SIZE; i < BUFFER_SIZE * 2; i++) {
            audio_buffer[i] = 0;
        }
        HAL_I2S_DMAStop(hi2s);
    }

    return;
}

void Start_Synth() {

    static int initialized = 0;  // use static

    if (!initialized) {

        // initialize both channel parameters
        Init_Waveform_Parameters(&left_channel, 4, 440.0);
        Init_Waveform_Parameters(&right_channel, 4, 440.0);

        // initialize both halves of the buffer
        Fill_Buffer((uint16_t*)&audio_buffer[0],           BUFFER_SIZE, &left_channel, &right_channel);
        //Fill_Buffer((uint16_t*)&audio_buffer[BUFFER_SIZE], BUFFER_SIZE, &left_channel, &right_channel);

        initialized = 1;

        //HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)audio_buffer, BUFFER_SIZE * 2);
    }

    HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)audio_buffer, BUFFER_SIZE * 2);

//    if(initialized) {
//        // Start DMA
//        HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)audio_buffer, BUFFER_SIZE * 2);
//    }

    return;
}

// MIDI/USB handlers need to stop DMA when note off received
void Stop_Synth() {
    sys.note_status_bit = 0;
    // DMA will stop at next callback
}
