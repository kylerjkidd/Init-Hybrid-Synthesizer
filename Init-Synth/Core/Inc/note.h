/*
 ******************************************************************************
 * @file           : note.h
 * @brief          : header for note.c file.
 *                   this file contains the common defines of the application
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

#ifndef INC_NOTE_H_
#define INC_NOTE_H_

#define SAMPLE_RATE     32000 // Number of samples per second
#define BUFFER_SIZE     256*2  // Must be a power of 2 for efficient DMA
#define MAX_AMPLITUDE   32767 * 0.98  // For 16-bit DAC

#define NUM_NOTES       108 // Number of keys on a piano
#define A4_FREQ         440.0 // Frequency of A4 (in Hz)

#define INV_TWO_PI (1.0f / (2.0f * M_PI))

// ===========================================================================================================
// waveform synthesis struct declaration

typedef struct {
    int type;           // waveform type
    float frequency;    // Hz
    float duty;         // duty cycle for PWM
    float phi_offset;   // phase offset (radian)
    float mod_index;    // modulation index
    float mod_ratio;    // modulation ratio
    uint32_t phase_accu;   // accumulated phase (not wrapped)
    uint32_t phase_increment;
    //float phase_accu;   // accumulated phase (not wrapped)
} Oscillator;

extern Oscillator osc;
//extern WaveformParams params;

// ===========================================================================================================
// function definitions

float Calculate_Frequency(float note_number);
float Calculate_Degrees_to_Radian(int degrees);
float Calculate_Modulation_Index(int intensity);
float Calculate_Modulation_Ratio(int ratio);

void Set_Waveform_Parameters(Oscillator *osc, int type, float freq, float duty, float phi, float mod_index, float mod_ratio);
int16_t Generate_Sample(Oscillator *osc, uint32_t phase);
//int16_t Generate_Sample(Oscillator *osc, float phase);
void Fill_Buffer(uint16_t *i2s_buffer, uint32_t buffer_size, Oscillator *L_osc, Oscillator *R_osc);

void Start_Synth();
//void Stop_Synth();

void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *hi2s);
void HAL_I2S_TxHalfCpltCallback(I2S_HandleTypeDef *hi2s);

#endif /* INC_NOTE_H_ */
