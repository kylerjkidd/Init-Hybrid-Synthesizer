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

#define SAMPLE_RATE 32000 // Number of samples per second
#define SINE_FREQ 440
#define BUFFER_SIZE 256*2  // Must be a power of 2 for efficient DMA
#define MAX_AMPLITUDE   32767   // For 16-bit DAC
#define PHASE_MAX 0xFFFFFFFF // 32-bit phase accumulator
//#define PI 3.14159265359f

#define LUT_SIZE        1024    // Size of lookup table (power of 2 recommended)
#define LUT_MASK        (LUT_SIZE - 1)  // For fast modulo
#define PHASE_TO_LUT    ((float)LUT_SIZE / (2.0f * PI))  // Phase to LUT index conversion

#define TAU (2.0 * M_PI)
#define NUM_NOTES 108 // Number of keys on a piano
#define A4_FREQ 440.0 // Frequency of A4 (in Hz)

// ===========================================================================================================
// waveform synthesis struct declaration

typedef struct {

    // serial check flags
    int midi_check_needed;
    int usb_check_needed;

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

void Generate_Sine_Samples(void);

void Generate_Buffer(uint16_t* buffer);



#endif /* INC_NOTE_H_ */
