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

#include "audiodac.h"
#include "midi.h"
#include "note.h"
#include "serial.h"
#include "synth.h"
#include "system.h"

// waveform parameters
Oscillator osc;

// waveform state
static Oscillator DAC_L; // oscillator 1
static Oscillator DAC_R; // oscillator 2

// double buffer for DMA ping-pong operation
// each sample needs left and right channel data
int16_t audio_buffer[BUFFER_SIZE * 2];

// constants for phase calculations
#define MAX_PHASE 0x80000000  // Directly specify the value
#define PHASE_TO_FLOAT (2.0f * M_PI / (float)MAX_PHASE)

// maximum signal intensity
float max_amplitude = MAX_COUNTS;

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

        mod_index = 0.50 * (float)intensity + 5;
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
void Set_Waveform_Parameters(Oscillator *osc, int type, float freq, float duty, uint32_t phi, float mod_index, float mod_ratio, int fm_enable) {

    osc->type       = type;
    osc->amplitude  = 0;
    osc->frequency  = freq;
    osc->duty       = duty;
    osc->phase_accu = 0 + phi; // initialize with phase offset

    osc->mod_index  = mod_index;
    osc->mod_ratio  = mod_ratio;
    osc->fm_enable  = fm_enable;
    osc->mod_phase_accu = 0; // uint32_t

    // calculate modulator frequency based on carrier frequency and modulation ratio
    osc->mod_frequency = freq * mod_ratio;

    return;
}

// generate individual samples according to the phase and waveform parameters
int16_t Generate_Sample(Oscillator *osc, uint32_t phase) {
    float sample = 0.0f;
    float osc_phase = 0.0f;
    float phase_ratio;

    // Calculate modulator phase if FM is enabled
    float fm_mod = 0.0f;
    if (osc->fm_enable) {
        // Update modulator phase accumulator
        float mod_phase = (float)osc->mod_phase_accu * PHASE_TO_FLOAT;
        fm_mod = osc->mod_index * sinf(mod_phase);

        // Advance modulator phase accumulator
        osc->mod_phase_accu += (uint32_t)((float)MAX_PHASE * osc->mod_frequency / SAMPLE_RATE);
    }

    // Apply FM modulation to the carrier phase if enabled
    float modified_phase;
    if (osc->fm_enable) {
        modified_phase = (float)phase * PHASE_TO_FLOAT + fm_mod;
    } else {
        modified_phase = (float)phase * PHASE_TO_FLOAT;
    }

    osc_phase = modified_phase;
    phase_ratio = (float)phase / (float)MAX_PHASE;

    // Rest of the switch statement remains the same
    switch (osc->type) {
        case 0: // oscillator disabled
            sample = 0;
            break;

        case 1: // sine wave with FM
            if (osc->fm_enable) {
                sample = sinf(modified_phase);
            } else {
                sample = sinf(osc_phase);
            }
            break;

        case 2: // PWM
            sample = (fmodf(phase_ratio, 1.0f) < osc->duty) ? 1.0f : -1.0f;
            break;

        case 3: // triangle
            sample = 2.0f * fabsf(2.0f * (phase_ratio - floorf(phase_ratio + 0.5f))) - 1.0f;
            break;

        case 4: // sawtooth
            sample = 2.0f * (phase_ratio - floorf(phase_ratio + 0.5f));
            break;

        case 5: // trapezoidal wave
            float trap_phase = fmodf(phase_ratio, 1.0f);
            float ramp_time = 0.25f;  // 25% for each ramp (rise/fall)
            float plateau_time = 0.25f; // 25% for each plateau (high/low)

            if (trap_phase < ramp_time) { // rising edge
                sample = -1.0f + (trap_phase / ramp_time) * 2.0f;
            } else if (trap_phase < (ramp_time + plateau_time)) { // top plateau
                sample = 1.0f;
            } else if (trap_phase < (ramp_time + plateau_time + ramp_time)) { // falling edge
                float fall_phase = trap_phase - (ramp_time + plateau_time);
                sample = 1.0f - (fall_phase / ramp_time) * 2.0f;
            } else { // bottom plateau
                sample = -1.0f;
            }
            break;

        case 6: // trisaw wave (triangle-sawtooth hybrid)
            float tri_amount = osc->duty; // blend factor between triangle (0.0) and saw (1.0)
            float triangle = 2.0f * fabsf(2.0f * (phase_ratio - floorf(phase_ratio + 0.5f))) - 1.0f;
            float saw = 2.0f * (phase_ratio - floorf(phase_ratio + 0.5f));
            sample = (triangle * (1.0f - tri_amount)) + (saw * tri_amount);
            break;
    }

    return (int16_t)(sample * max_amplitude * osc->amplitude);
}

// load DMA buffer with audio samples
void Fill_Buffer(uint16_t *i2s_buffer, Oscillator *L_osc, Oscillator *R_osc) {

    static float ramp_increment = 1.0f / (BUFFER_SIZE * 4); // ramp up over 4 buffer fills
    static float ramp_decrement = 1.0f / (BUFFER_SIZE * 4); // ramp down over 2 buffer fills

    // start from last accumulated phases
    uint32_t L_phase = L_osc->phase_accu;
    uint32_t R_phase = R_osc->phase_accu;

    // calculate phase increment per cycle
    uint32_t L_phase_increment = (uint32_t)((L_osc->frequency * MAX_PHASE) / SAMPLE_RATE);
    uint32_t R_phase_increment = (uint32_t)((R_osc->frequency * MAX_PHASE) / SAMPLE_RATE);

    for (int i = 0; i < BUFFER_SIZE/2; i++)
    {

        if(sys.dma_status_bit == 1){
            // gradually ramp amplitude up on new note input
            L_osc->amplitude = fminf(L_osc->amplitude + ramp_increment, 1.0f);
            R_osc->amplitude = fminf(R_osc->amplitude + ramp_increment, 1.0f);
        }
        else {
            // begin to fade out on note release
            L_osc->amplitude = fmaxf(L_osc->amplitude - ramp_decrement, 0.0f);
            R_osc->amplitude = fmaxf(R_osc->amplitude - ramp_decrement, 0.0f);
        }

        int16_t left_sample  = Generate_Sample(L_osc, L_phase);
        int16_t right_sample = Generate_Sample(R_osc, R_phase);

        // add phase increment
        L_phase += L_phase_increment;
        R_phase += R_phase_increment;

        // load samples into buffer
        i2s_buffer[i*2]     = left_sample;
        i2s_buffer[i*2 + 1] = right_sample;

    }

    // store the accumulated phases for the next buffer
    L_osc->phase_accu = L_phase;
    R_osc->phase_accu = R_phase;

    return;
}

void Start_Synth() {

    // initialize on new input
    if (!sys.dma_status_bit) {

        // modify intensity per velocity input if enabled
        if(sys.velocity_enable == 1){
            max_amplitude = MAX_COUNTS * (float)sys.midi_note_velocity/127.0f;
        } else {
            max_amplitude = MAX_COUNTS;
        }

        // oscillator semitone offset (-12 to +12 steps)
        int offset1 = (synth.note_offset1 - 12);
        int offset2 = (synth.note_offset2 - 12);

        // oscillator detune (-100 to +100 cents)
        float detune1 = ((float) synth.detune_osc1 - 100) / 100;
        float detune2 = ((float) synth.detune_osc2 - 100) / 100;

        // PWM duty cycle (1-100%)
        float duty1 = ((float) synth.duty_cycle1 + 1) / 100;
        float duty2 = ((float) synth.duty_cycle2 + 1) / 100;

        // phase offset (-90 to +90 degrees)
        uint32_t phi1 = (uint32_t)((synth.phi_osc1 * M_PI / 180.0f) * MAX_PHASE / (2.0f * M_PI));
        uint32_t phi2 = (uint32_t)((synth.phi_osc2 * M_PI / 180.0f) * MAX_PHASE / (2.0f * M_PI));

        // FM modulation index (intensity)
        float mod_index1 = Calculate_Modulation_Index(synth.fm_mod_index1);
        float mod_index2 = Calculate_Modulation_Index(synth.fm_mod_index2);

        // FM carrier/modulator frequency ratio
        float mod_ratio1 = Calculate_Modulation_Ratio(synth.fm_harmonic1);
        float mod_ratio2 = Calculate_Modulation_Ratio(synth.fm_harmonic2);

        // oscillator frequency (Hz)
        float freq1 = Calculate_Frequency(sys.midi_note_input + offset1 + detune1);
        float freq2 = Calculate_Frequency(sys.midi_note_input + offset2 + detune2);

        // initialize both channel parameters
        Set_Waveform_Parameters(&DAC_L, synth.oscillator1, freq1, duty1, phi1, mod_index1, mod_ratio1, synth.fm1_enable);
        Set_Waveform_Parameters(&DAC_R, synth.oscillator2, freq2, duty2, phi2, mod_index2, mod_ratio2, synth.fm2_enable);

        // initialize the buffer
        Fill_Buffer((uint16_t*)&audio_buffer[0],           &DAC_L, &DAC_R);
        Fill_Buffer((uint16_t*)&audio_buffer[BUFFER_SIZE], &DAC_L, &DAC_R);

        sys.dma_status_bit = 1;

    }

    HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)audio_buffer, BUFFER_SIZE * 2);

    return;
}

void Stop_Synth() {

    // clear status bit to begin fade-out
    sys.dma_status_bit = 0;

    // wait for two buffers to complete playing
    HAL_Delay(BUFFER_SIZE * 4 / 32);  // assuming 32kHz sample rate

    HAL_I2S_DMAStop(&hi2s2);

    // Clear the buffer
    for(int i = 0; i < BUFFER_SIZE * 2; i++) {
        audio_buffer[i] = 0;
    }

    return;
}

// DMA complete transfer callback
void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *hi2s) {

    // fill first half of buffer
    Fill_Buffer((uint16_t*)&audio_buffer[0], &DAC_L, &DAC_R);

    return;
}

// DMA half transfer callback
void HAL_I2S_TxHalfCpltCallback(I2S_HandleTypeDef *hi2s) {

    // fill second half of buffer
    Fill_Buffer((uint16_t*)&audio_buffer[BUFFER_SIZE], &DAC_L, &DAC_R);

    return;
}
