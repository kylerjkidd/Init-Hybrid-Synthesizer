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
int16_t sine_buffer[2][BUFFER_SIZE * 2];  // Doubled for stereo
volatile uint8_t current_buffer = 0;
volatile int current_wave = 1;

// Track which half of the buffer we're currently processing
static uint8_t current_half = 0;


float Phase_To_Float(uint32_t phase) {
    return (float)phase / (float)PHASE_MAX;
}

//static double current_phase = 0.0;
const double freq = 10.0;
const double sample_rate = 16000.0;
//const double phase_increment = (freq * 2.0 * M_PI) / sample_rate;

// Function to generate triangle wave
double triangle_wave(double phase) {
    // Convert phase to 0-1 range
    double normalized = phase / (2.0 * M_PI);

    // Triangle wave calculation
    double triangle;
    if (normalized < 0.25) {
        triangle = 4.0 * normalized;
    } else if (normalized < 0.75) {
        triangle = 2.0 - (4.0 * normalized);
    } else {
        triangle = -4.0 + (4.0 * normalized);
    }

    return triangle;
}

void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *hi2s)
{
    // This triggers at the end of the complete buffer
    current_half = 1;  // We're now in the second half
    // Generate samples for the first half while second half is playing
    //Generate_Buffer(&sine_buffer[0][0]);
    Generate_Buffer(&sine_buffer[0][BUFFER_SIZE]);
}

void HAL_I2S_TxHalfCpltCallback(I2S_HandleTypeDef *hi2s)
{
    // This triggers halfway through the buffer
    current_half = 0;  // We're now in the first half
    // Generate samples for the second half while first half is playing
    Generate_Buffer(&sine_buffer[0][0]);
}

static uint32_t current_phase = 0;
static uint32_t current_sample = 0;
int16_t direction = 1;  // 1 for increment, -1 for decrement

// For a 32-bit accumulator
#define PHASE_MAX 0xFFFFFFFF
// Calculate phase increment: (frequency * PHASE_MAX) / SAMPLE_RATE
const uint32_t phase_increment = (uint32_t)((freq * (double)PHASE_MAX) / 16006.0);

// Convert phase accumulator value to radians for sine calculation
double phase_to_radians(uint32_t phase) {
    return ((double)phase / (double)PHASE_MAX) * 2.0 * M_PI;
}

// Convert phase accumulator to -1 to 1 for triangle
double phase_to_triangle(uint32_t phase) {
    double normalized = (double)phase / (double)PHASE_MAX;
    if (normalized < 0.25) {
        return 4.0 * normalized;
    } else if (normalized < 0.75) {
        return 2.0 - (4.0 * normalized);
    } else {
        return -4.0 + (4.0 * normalized);
    }
}

void Generate_Buffer(uint16_t* buffer)
{
    uint32_t phase = current_phase;
    int16_t sample = current_sample;

    for (int i = 0; i < BUFFER_SIZE/2; i++)
    {
//        double value;
//        switch(current_wave) {
//            case 0:
//                value = sin(phase_to_radians(phase));
//                break;
//            case 1:
//                value = phase_to_triangle(phase);
//                break;
//            default:
//                value = sin(phase_to_radians(phase));
//                break;
//        }
//        if(current_half){
//            sample = 32767;
//        }
//        else  sample = 0;

        sample += direction; // Update sample in the current direction

        // Check for overflow or underflow and reverse direction
        if (sample == INT16_MAX) {
            direction = -1; // Start decrementing
        } else if (sample == INT16_MIN) {
            direction = 1;  // Start incrementing
        }

        //int16_t sample = (int16_t)(value * 32000.0);
        buffer[i*2] = sample;
        buffer[i*2 + 1] = sample;

        // Add phase increment with wraparound
        phase += phase_increment;
    }

    current_sample = sample;
    current_phase = phase;
}

void Start_Synth(void)
{
    // Initialize both halves of the buffer
    current_half = 0;
    Generate_Buffer(&sine_buffer[0][0]);
    current_half = 1;
    Generate_Buffer(&sine_buffer[0][BUFFER_SIZE]);

    // Start DMA
    HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)sine_buffer[0], BUFFER_SIZE * 2);
}
