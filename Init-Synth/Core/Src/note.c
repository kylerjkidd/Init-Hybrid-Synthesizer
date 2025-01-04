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

int16_t Synthesize_Sine_Wave_FM(float t, float freq, float mod_index, float harmonic_ratio) {

    int16_t sample;
    sample = 32767 * arm_sin_f32( (freq * TAU * t) + (mod_index * arm_sin_f32( freq * harmonic_ratio * TAU * t))); // sine wave formula

    return sample;
}

int16_t Synthesize_Sine_Wave(float t, float freq) {

    int16_t sample;
    sample = 32767 * arm_sin_f32(freq * TAU * t); // sine wave formula

    return sample;
}

int16_t Synthesize_Pulse_Wave(float t, float freq, float duty_cycle) {

    int16_t sample;
    float phase = fmodf(t * freq, 1.0); // phase of the wave
    sample = 32767 * ((phase < duty_cycle) ? 1.0 : -1.0); // square wave formula with adjustable duty cycle

    return sample;
}

int16_t Synthesize_Triangle_Wave(float t, float freq) {

    int16_t sample;
    float phase = fmodf(t * freq, 1.0); // phase of the wave

    // triangle wave formula
    if (phase < 0.25)
        sample = 32767 * (phase * 4.0);
    else if (phase < 0.75)
        sample = 32767 * (2.0 - (phase * 4.0));
    else
        sample = 32767 * ((phase - 1.0) * 4.0);

    return sample;
}

int16_t Synthesize_Sawtooth_Wave(float t, float freq) {

    int16_t sample;
    sample = 32767 * fmodf(t * freq, 1.0) * 2.0 - 32767; // sawtooth wave formula

    return sample;
}

int Waveform_Synthesis_Handler(int midi_note, int velocity) {

    HAL_StatusTypeDef res;
    int16_t signal[sample_rate];
    const int nsamples = sample_rate;

    int offset1 = (SynthParameters.note_offset1 - 12);
    int offset2 = (SynthParameters.note_offset2 - 12);

    float detune1 = ((float) SynthParameters.detune_osc1 - 100) / 100;
    float detune2 = ((float) SynthParameters.detune_osc2 - 100) / 100;

    // duty cycle
    osc.duty1 = ((float) SynthParameters.duty_cycle1 + 1) / 100;
    osc.duty2 = ((float) SynthParameters.duty_cycle2 + 1) / 100;

    // modulation index
    osc.mod_index1 = Calculate_Modulation_Index(SynthParameters.fm_mod_index1);
    osc.mod_index2 = Calculate_Modulation_Index(SynthParameters.fm_mod_index2);

    // modulation ratio
    osc.mod_ratio1 = Calculate_Modulation_Ratio(SynthParameters.fm_harmonic1);
    osc.mod_ratio2 = Calculate_Modulation_Ratio(SynthParameters.fm_harmonic2);

    // oscillator frequency
    osc.freq1 = Calculate_Frequency(midi_note + offset1 + detune1);
    osc.freq2 = Calculate_Frequency(midi_note + offset2 + detune2);

    // even indices (signal[i]) represent the left channel of the DAC (Oscillator 1)
    // odd indices  (signal[i+1]) represent the right channel of the DAC (Oscillator 2)
    // this allows the production of two distinctly programmable waveforms with one audio DAC

    int i = 0;
    while (i < nsamples) {
        float t = ((float) i / 2.0) / ((float) nsamples);

        // oscillator 1 handler
        switch (SynthParameters.oscillator1) {
           case 0:
               signal[i] = 0; // oscillator disabled
               break;
           case 1:

               if(SynthParameters.fm1_enable){ // if FM is enabled, sine output will be modulated

                    signal[i] = Synthesize_Sine_Wave_FM(t, osc.freq1, osc.mod_index1, osc.mod_ratio1);
               }
               else signal[i] = Synthesize_Sine_Wave(t, osc.freq1);

               break;
           case 2:
               signal[i] = Synthesize_Pulse_Wave(t, osc.freq1, osc.duty1);
               break;
           case 3:
               signal[i] = Synthesize_Triangle_Wave(t, osc.freq1);
               break;
           case 4:
               signal[i] = Synthesize_Sawtooth_Wave(t, osc.freq1);
               //signal[i] = Synthesize_Sawtooth_Wave(t, 440);
               break;
           default:
               return 1;
        }

        if(sys.velocity_enable) {
            signal[i] = signal[i]*(velocity/127); // adjust intensity per velocity
        }

        // oscillator 2 handler
        switch (SynthParameters.oscillator2) {
           case 0:
               signal[i+1] = 0; // oscillator disabled
               break;
           case 1:

               if(SynthParameters.fm2_enable){ // if FM is enabled, sine output will be modulated

                    signal[i+1] = Synthesize_Sine_Wave_FM(t, osc.freq2, osc.mod_index2, osc.mod_ratio2);
               }
               else signal[i+1] = Synthesize_Sine_Wave(t, osc.freq2);

               break;
           case 2:
               signal[i+1] = Synthesize_Pulse_Wave(t, osc.freq2, osc.duty2);
               break;
           case 3:
               signal[i+1] = Synthesize_Triangle_Wave(t, osc.freq2);
               break;
           case 4:
               signal[i+1] = Synthesize_Sawtooth_Wave(t, osc.freq2);
               //signal[i+1] = Synthesize_Sawtooth_Wave(t, 440);
               break;
           default:
               return 1;
        }

        if(sys.velocity_enable) {
            signal[i+1] = signal[i+1]*(velocity/127); // adjust intensity per velocity
        }

        i += 2;
    }

    // while a key is held, the audio DAC will output the generated waveforms on loop
    while (sys.note_status_bit == 1) {

        res = HAL_I2S_Transmit(&hi2s2, (uint16_t*) signal, nsamples, 10);
        if (res != HAL_OK) {
            return 1;
        }

        // check for note off command in either MIDI or USB buffer
        if (sys.midi_data_present == 1) {
            MIDI_Decode_Handler();
            break;
        }

        if (sys.usb_data_present == 1) {
            Serial_Command_Handler();
            break;
        }

    }

    return 0;
}

int16_t audio_buffer[BUFFER_SIZE];
volatile uint8_t buffer_half = 0;
volatile uint32_t sample_counter = 0;
volatile uint8_t buffer_underrun = 0;  // Flag to detect if we miss a deadline

void Generate_Waveform(int16_t* buffer, int length, int midi_note, int velocity, uint32_t start_sample) {
    int offset1 = (SynthParameters.note_offset1 - 12);
    int offset2 = (SynthParameters.note_offset2 - 12);

    float detune1 = ((float)SynthParameters.detune_osc1 - 100) / 100;
    float detune2 = ((float)SynthParameters.detune_osc2 - 100) / 100;

    // Update oscillator parameters
    osc.duty1 = ((float)SynthParameters.duty_cycle1 + 1) / 100;
    osc.duty2 = ((float)SynthParameters.duty_cycle2 + 1) / 100;

    osc.mod_index1 = Calculate_Modulation_Index(SynthParameters.fm_mod_index1);
    osc.mod_index2 = Calculate_Modulation_Index(SynthParameters.fm_mod_index2);

    osc.mod_ratio1 = Calculate_Modulation_Ratio(SynthParameters.fm_harmonic1);
    osc.mod_ratio2 = Calculate_Modulation_Ratio(SynthParameters.fm_harmonic2);

    osc.freq1 = Calculate_Frequency(midi_note + offset1 + detune1);
    osc.freq2 = Calculate_Frequency(midi_note + offset2 + detune2);

    for(int i = 0; i < length; i += 2) {
        // Calculate time based on total sample count for continuous waveform
        //float t = ((float)(start_sample + i/2)) / ((float)sample_rate);

        // Calculate time based on mono sample count
        float t = ((float)(start_sample + (i >> 1))) / ((float)sample_rate);

        // Oscillator 1 (Left Channel)
        switch (SynthParameters.oscillator1) {
            case 0:
                buffer[i] = 0;
                break;
            case 1:
                if(SynthParameters.fm1_enable) {
                    buffer[i] = Synthesize_Sine_Wave_FM(t, osc.freq1, osc.mod_index1, osc.mod_ratio1);
                } else {
                    buffer[i] = Synthesize_Sine_Wave(t, osc.freq1);
                }
                break;
            case 2:
                buffer[i] = Synthesize_Pulse_Wave(t, osc.freq1, osc.duty1);
                break;
            case 3:
                buffer[i] = Synthesize_Triangle_Wave(t, osc.freq1);
                break;
            case 4:
                buffer[i] = Synthesize_Sawtooth_Wave(t, osc.freq1);
                break;
            default:
                buffer[i] = 0;
        }

        // Apply velocity if enabled
        if(sys.velocity_enable) {
            buffer[i] = buffer[i] * (velocity / 127.0f);
        }

        // Oscillator 2 (Right Channel)
        switch (SynthParameters.oscillator2) {
            case 0:
                buffer[i + 1] = 0;
                break;
            case 1:
                if(SynthParameters.fm2_enable) {
                    buffer[i + 1] = Synthesize_Sine_Wave_FM(t, osc.freq2, osc.mod_index2, osc.mod_ratio2);
                } else {
                    buffer[i + 1] = Synthesize_Sine_Wave(t, osc.freq2);
                }
                break;
            case 2:
                buffer[i + 1] = Synthesize_Pulse_Wave(t, osc.freq2, osc.duty2);
                break;
            case 3:
                buffer[i + 1] = Synthesize_Triangle_Wave(t, osc.freq2);
                break;
            case 4:
                buffer[i + 1] = Synthesize_Sawtooth_Wave(t, osc.freq2);
                break;
            default:
                buffer[i + 1] = 0;
        }

        // Apply velocity if enabled
        if(sys.velocity_enable) {
            buffer[i + 1] = buffer[i + 1] * (velocity / 127.0f);
        }
    }
}

void Start_Audio_DMA(int midi_note, int velocity) {
    sample_counter = 0;  // Reset sample counter
    buffer_underrun = 0;

    // Fill the entire buffer initially
    Generate_Waveform(audio_buffer, BUFFER_SIZE, midi_note, velocity, sample_counter);

    // Start DMA in circular mode
    HAL_I2S_Transmit_DMA(&hi2s2, (uint16_t*)audio_buffer, BUFFER_SIZE);
}

// Stop audio output and clear buffer
void Stop_Audio_DMA(void) {
    // Stop the DMA transfer
    HAL_I2S_DMAStop(&hi2s2);

    // Optional: Ramp down the last few samples to prevent popping
    const int RAMP_LENGTH = 32;  // Number of samples for fade out
    int16_t *end_pos = &audio_buffer[buffer_half ? BUFFER_SIZE/2 : 0];

    for(int i = 0; i < RAMP_LENGTH * 2; i += 2) {
        float ramp = 1.0f - ((float)i / (RAMP_LENGTH * 2));
        end_pos[i] = (int16_t)(end_pos[i] * ramp);
        end_pos[i + 1] = (int16_t)(end_pos[i + 1] * ramp);
    }

    // Clear the rest of the buffer
    memset(audio_buffer, 0, BUFFER_SIZE * sizeof(int16_t));
    sample_counter = 0;
}

// DMA Half Transfer Complete Callback
void HAL_I2S_TxHalfCpltCallback(I2S_HandleTypeDef *hi2s) {

//    if(buffer_half == 0) {
//        buffer_underrun = 1;  // We missed a deadline
//        HAL_GPIO_TogglePin(RED_LED_PORT, RED_LED_PIN);
//        return;
//    }
    buffer_half = 0;

    // check for note off command in either MIDI or USB buffer
    if (sys.midi_data_present == 1) {
        MIDI_Decode_Handler();
    }

    if (sys.usb_data_present == 1) {
        Serial_Command_Handler();
    }

    if(sys.note_status_bit == 1) {
        // Refill first half of buffer while DMA processes second half
        Generate_Waveform(audio_buffer, BUFFER_SIZE/2, sys.midi_note_input, sys.midi_note_velocity, sample_counter);
        //sample_counter += BUFFER_SIZE/4;  // Increment by number of stereo samples
        sample_counter += SAMPLES_PER_BUFFER;  // Increment by mono samples
    } else {
        // Note is released, stop playback
        Stop_Audio_DMA();
    }
}

// DMA Transfer Complete Callback
void HAL_I2S_TxCpltCallback(I2S_HandleTypeDef *hi2s) {

//    if(buffer_half == 1) {
//        buffer_underrun = 1;  // We missed a deadline
//        HAL_GPIO_TogglePin(RED_LED_PORT, RED_LED_PIN);
//        return;
//    }
    buffer_half = 1;

    // check for note off command in either MIDI or USB buffer
    if (sys.midi_data_present == 1) {
        MIDI_Decode_Handler();
    }

    if (sys.usb_data_present == 1) {
        Serial_Command_Handler();
    }

    if(sys.note_status_bit == 1) {
        // Refill second half of buffer while DMA processes first half
        Generate_Waveform(&audio_buffer[BUFFER_SIZE/2], BUFFER_SIZE/2, sys.midi_note_input, sys.midi_note_velocity, sample_counter);
        //sample_counter += BUFFER_SIZE/4;  // Increment by number of stereo samples
        sample_counter += SAMPLES_PER_BUFFER;  // Increment by mono samples
    } else {
        // Note is released, stop playback
        Stop_Audio_DMA();
    }
}
