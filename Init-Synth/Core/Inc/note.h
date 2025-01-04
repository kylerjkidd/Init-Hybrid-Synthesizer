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

#define sample_rate 16000 // Number of samples per second
#define HALF_BUFFER_SIZE (sample_rate_q / 2)
#define TAU (2.0 * M_PI)
#define NUM_NOTES 88 // Number of keys on a piano
#define A4_FREQ 440.0 // Frequency of A4 (in Hz)

//#define BUFFER_SIZE (sample_rate * 2) // Double buffer for stereo
//#define SAMPLES_PER_BUFFER (sample_rate / 2) // 8000 samples per half buffer
#define SAMPLES_PER_BUFFER 8000 // 8000 samples per half buffer
#define BUFFER_SIZE (SAMPLES_PER_BUFFER * 4) // Total buffer size for stereo (32000)
extern int16_t audio_buffer[BUFFER_SIZE];
extern volatile uint8_t buffer_half;
extern volatile uint32_t sample_counter; // Track total samples for continuous time

// ===========================================================================================================
// waveform synthesis struct declaration

typedef struct {

    // duty cycle
    float duty1;
    float duty2;

    // modulation index
    float mod_index1;
    float mod_index2;

    // modulation ratio
    float mod_ratio1;
    float mod_ratio2;

    // oscillator frequency
    float freq1;
    float freq2;

} Oscillator;

extern Oscillator osc;

// ===========================================================================================================
// function definitions

float Calculate_Frequency(float note_number);
float Calculate_Modulation_Index(int intensity);
float Calculate_Modulation_Ratio(int ratio);

int16_t Synthesize_Sine_Wave_FM(float t, float freq, float mod_index, float harmonic_ratio);
int16_t Synthesize_Sine_Wave(float t, float freq);
int16_t Synthesize_Pulse_Wave(float t, float freq, float duty_cycle);
int16_t Synthesize_Triangle_Wave(float t, float freq);
int16_t Synthesize_Sawtooth_Wave(float t, float freq);

int Waveform_Synthesis_Handler(int midi_note, int velocity);

void Start_Synth_DMA(int midi_note, int velocity);
void Stop_Synth_DMA(void);
void Fill_Audio_Buffer(uint16_t start_idx, uint16_t length);


#endif /* INC_NOTE_H_ */
