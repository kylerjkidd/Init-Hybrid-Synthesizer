/*
 ******************************************************************************
 * @file           : serial.h
 * @brief          : header for serial.c file.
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

#ifndef INC_SERIAL_H_
#define INC_SERIAL_H_

#define MIDI_CHANNEL_ADDR   0x0D
#define HARDWARE_REV_ADDR   0x0E
#define SERIAL_NUMBER_ADDR  0x0F

// ===========================================================================================================
// function definitions

void Serial_Command_Handler();

// A - VCA functions
int VCA_Command_Handler(int address, int data);
void VCA_Mod_Source_Decode(int data);
void VCA_Bypass_Decode(int data);
void VCA_Value_Query(int data);

// E - envelope functions
int Envelope_Command_Handler(int address, int data);
void Envelope_Output_Polarity_Decode(int data);
void Envelope_Loop_Mode_Decode(int data);
void Envelope_Value_Query(int data);

// F - filter functions
int Filter_Command_Handler(int address, int data);
void Filter_Mod_Source_Decode(int data);
void Filter_Value_Query(int data);

// M - mixer functions
int Mixer_Command_Handler(int address, int data);
void Mixer_Value_Query(int data);

// O - mixer functions
int LFO_Command_Handler(int address, int data);
void LFO_Waveform_Decode(int data);
void LFO_Value_Query(int data);

// P - preset function
int Preset_Command_Handler(int address, int data);

// Q - sequencer functions
int Sequencer_Command_Handler(int address, int data);
void Sequencer_Value_Query(int data);

// S - system functions
int System_Command_Handler(int address, int data);
void System_Read_Version(int value);
void System_Value_Query(int data);

// X - oscillator 1 functions
int Oscillator_1_Command_Handler(int address, int data);
void Oscillator_1_Value_Query(int data);

// X - oscillator 2 functions
int Oscillator_2_Command_Handler(int address, int data);
void Oscillator_2_Value_Query(int data);

// Z - frequency modulation functions
int Frequency_Modulation_Command_Handler(int address, int data);
void Frequency_Modulation_Value_Query(int data);

#endif /* INC_SERIAL_H_ */
