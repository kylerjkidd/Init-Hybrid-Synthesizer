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

#include "dma.h"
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

// double buffer for DMA M_PIng-pong operation
// each sample needs left and right channel data
int16_t audio_buffer[BUFFER_SIZE * 2];

// Waveform state
static Oscillator DAC_L; // oscillator 1
static Oscillator DAC_R; // oscillator 2

float Calculate_Frequency(float note_number) {
    return A4_FREQ * powf(2.0, (note_number - 69.0) / 12.0); // MIDI note number for A4 is 69
}

float Calculate_Degrees_to_Radian(int degrees) {
    return M_PI * ((float)((degrees + 1) - 90) / 180.0f);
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

// initialize waveform parameters
void Set_Waveform_Parameters(Oscillator *osc, int type, float freq, float duty, float phi, float mod_index, float mod_ratio) {

    osc->type       = type;
    osc->frequency  = freq;
    osc->duty       = duty;
    osc->phi_offset = phi;
    osc->mod_index  = mod_index;
    osc->mod_ratio  = mod_ratio;
    //osc->phase_accu = 10000.0;
    //osc->phase_accu = 0.0f;  // reset to zero phase
    osc->phase_accu = 0;

    return;
}

// constants for phase calculations
#define MAX_PHASE 0x80000000  // Directly specify the value
#define PHASE_TO_FLOAT (2.0f * M_PI / (float)MAX_PHASE)

int16_t Generate_Sample(Oscillator *osc, uint32_t phase) {
    float sample = 0.0f;

    // Apply phase shift in the integer domain
    uint32_t shifted_phase;
    if (osc->phi_offset != 0.0f) {
        uint32_t offset = (uint32_t)((osc->phi_offset / (2.0f * M_PI)) * MAX_PHASE);
        shifted_phase = phase + offset;
    } else {
        shifted_phase = phase;
    }

    // For non-sine waveforms, we can work directly with the phase ratio
    float phase_ratio = (float)shifted_phase / (float)MAX_PHASE;

    switch (osc->type) {
        case 0:
            sample = 0;
            break;

        case 1: // sine wave
            // For sine, we need the angular phase
            sample = sinf((float)shifted_phase * PHASE_TO_FLOAT);
            break;

        case 2: // PWM
            //sample = (phase_ratio < osc->duty) ? 1.0f : -1.0f;
            sample = (fmodf(phase_ratio, 1.0f) < osc->duty) ? 1.0f : -1.0f;
            break;

        case 3: // triangle
            sample = 2.0f * fabsf(2.0f * (phase_ratio - floorf(phase_ratio + 0.5f))) - 1.0f;
            break;

        case 4: // sawtooth
            sample = 2.0f * (phase_ratio - floorf(phase_ratio + 0.5f));
            break;
    }

    return (int16_t)(sample * MAX_AMPLITUDE);
}

// function to generate a single sample
////int16_t Generate_Sample(Oscillator *osc, float phase) {
//int16_t Generate_Sample(Oscillator *osc, uint32_t phase) {
//
//    float sample = 0.0f;
//
//    float float_phase = (float)phase * PHASE_TO_FLOAT;
//    float phase_shifted = float_phase + osc->phi_offset;
//
//    //float phase_shifted = phase + osc->phi_offset;
//    float wrapped_phase = fmodf(phase_shifted, 2.0f * M_PI);
//    float normalized_phase = wrapped_phase * INV_TWO_PI;
//
//    switch (osc->type) {
//        case 0:
//            sample = 0;
//            break;
//
//        case 1: // sine wave
//            sample = sinf(wrapped_phase);
//            break;
//
//        case 2: // PWM with adjustable duty cycle
//            sample = (wrapped_phase < (2.0f * M_PI * osc->duty)) ? 1.0f : -1.0f;
//            break;
//
//        case 3: // triangle wave
//            sample = 2.0f * fabsf(2.0f * (normalized_phase - floorf(normalized_phase + 0.5f))) - 1.0f;
//            break;
//
//        case 4: // sawtooth wave
//            sample = 2.0f * (normalized_phase - floorf(normalized_phase + 0.5f));
//            break;
//    }
//
//    // convert to 16-bit integer
//    return (int16_t)(sample * MAX_AMPLITUDE);
//}

// load DMA buffer with audio samples
void Fill_Buffer(uint16_t *i2s_buffer, uint32_t buffer_size, Oscillator *L_osc, Oscillator *R_osc) {

    // start from last accumulated phases
    //float L_phase = L_osc->phase_accu;
    //float R_phase = R_osc->phase_accu;
    uint32_t L_phase = L_osc->phase_accu;
    uint32_t R_phase = R_osc->phase_accu;

    // calculate phase increment per cycle
//    float L_phase_increment = 2.0f * M_PI * L_osc->frequency / SAMPLE_RATE;
//    float R_phase_increment = 2.0f * M_PI * R_osc->frequency / SAMPLE_RATE;
    //uint32_t L_phase_increment = Calculate_Phase_Increment(L_osc->frequency);
    //uint32_t R_phase_increment = Calculate_Phase_Increment(R_osc->frequency);

    uint32_t L_phase_increment = (uint32_t)((L_osc->frequency * MAX_PHASE) / SAMPLE_RATE);
    uint32_t R_phase_increment = (uint32_t)((R_osc->frequency * MAX_PHASE) / SAMPLE_RATE);

    for (int i = 0; i < buffer_size/2; i++)
    {

        // add phase increment
        L_phase += L_phase_increment;
        R_phase += R_phase_increment;

        int16_t left_sample  = Generate_Sample(L_osc, L_phase);
        int16_t right_sample = Generate_Sample(R_osc, R_phase);

        // add phase increment with wraparound
        //L_phase += L_phase_increment;
        //R_phase += R_phase_increment;

        // load samples into buffer
        i2s_buffer[i*2]     = left_sample;
        i2s_buffer[i*2 + 1] = right_sample;

    }

    // store the accumulated phases for the next buffer
    //L_osc->phase_accu = fmodf(L_phase, 2.0f * M_PI);
    //R_osc->phase_accu = fmodf(R_phase, 2.0f * M_PI);
    L_osc->phase_accu = L_phase;
    R_osc->phase_accu = R_phase;

    return;
}

void Start_Synth() {

    // initialize on new input
    if (!sys.dma_status_bit) {

        int offset1 = (synth.note_offset1 - 12);
        int offset2 = (synth.note_offset2 - 12);

        float detune1 = ((float) synth.detune_osc1 - 100) / 100;
        float detune2 = ((float) synth.detune_osc2 - 100) / 100;

        float duty1 = ((float) synth.duty_cycle1 + 1) / 100;
        float duty2 = ((float) synth.duty_cycle2 + 1) / 100;

        float phase1 = Calculate_Degrees_to_Radian(synth.phi_osc1);
        float phase2 = Calculate_Degrees_to_Radian(synth.phi_osc2);

        float mod_index1 = Calculate_Modulation_Index(synth.fm_mod_index1);
        float mod_index2 = Calculate_Modulation_Index(synth.fm_mod_index2);

        float mod_ratio1 = Calculate_Modulation_Ratio(synth.fm_harmonic1);
        float mod_ratio2 = Calculate_Modulation_Ratio(synth.fm_harmonic2);

        float freq1 = Calculate_Frequency(sys.midi_note_input + offset1 + detune1);
        float freq2 = Calculate_Frequency(sys.midi_note_input + offset2 + detune2);

        // initialize both channel parameters
        Set_Waveform_Parameters(&DAC_L, synth.oscillator1, freq1, duty1, phase1, mod_index1, mod_ratio1);
        Set_Waveform_Parameters(&DAC_R, synth.oscillator2, freq2, duty2, phase2, mod_index2, mod_ratio2);

        // initialize the buffer
        Fill_Buffer((uint16_t*)&audio_buffer[0], BUFFER_SIZE, &DAC_L, &DAC_R);
        Fill_Buffer((uint16_t*)&audio_buffer[BUFFER_SIZE], BUFFER_SIZE, &DAC_L, &DAC_R);

        sys.dma_status_bit = 1;

    }

    HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)audio_buffer, BUFFER_SIZE * 2);

    return;
}

// DMA complete transfer callback
void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *hi2s) {

    // fill first half of buffer
    Fill_Buffer((uint16_t*)&audio_buffer[0], BUFFER_SIZE, &DAC_L, &DAC_R);

    return;
}

// DMA half transfer callback
void HAL_I2S_TxHalfCpltCallback(I2S_HandleTypeDef *hi2s) {

    // fill second half of buffer
    Fill_Buffer((uint16_t*)&audio_buffer[BUFFER_SIZE], BUFFER_SIZE, &DAC_L, &DAC_R);

    return;
}
