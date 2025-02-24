/*
 ******************************************************************************
 * @file           : audiodac.h
 * @brief          : header for audiodac.c file.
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

#ifndef AUDIO_DAC_AUDIODAC_H_
#define AUDIO_DAC_AUDIODAC_H_

// GPIO EXPANDER ADDRESS (8bits)
#define DAC_ADDR 0x8E

#define DAC_REG_VOL_L 			0x40
#define DAC_REG_VOL_R 			0x41
#define DAC_REG_ATTEN_L			0x44
#define DAC_REG_ATTEN_R 		0x45
#define DAC_REG_DEMP_DGC 		0x46
#define DAC_REG_ANALOG_MIXER 	0x48
#define DAC_REG_DAC_PWR 		0x49
#define DAC_REG_ANALOG_CONFIG 	0x4A
#define DAC_REG_HPA_DETECT 		0x4B
#define DAC_REG_SHDN_STATUS 	0x4D
#define DAC_REG_ANALOG_GAIN_EN 	0x52
#define DAC_REG_MASTER_SLAVE 	0x54
#define DAC_REG_RESET 			0x55
#define DAC_REG_SAMPLE_RATE 	0x56
#define DAC_REG_ANALOG_MUX 		0x57
#define DAC_REG_ANALOG_MIX_SW 	0x58
#define DAC_REG_ANALOG_GAIN 	0x59
#define DAC_REG_MIC_BOOST 		0x5A
#define DAC_REG_BASS_BOOST 		0x5C
#define DAC_REG_MID_BOOST 		0x5D
#define DAC_REG_TREBLE_BOOST 	0x5E
#define DAC_REG_3D_SOUND 		0x5F
#define DAC_REG_MONO_MIX		0x60

// ===========================================================================================================
// function definitions

void DAC_Register_Write(uint8_t register_addr, uint8_t data);
uint8_t DAC_Register_Read(uint8_t register_addr);
void DAC_Register_Init();
void DAC_Channel_Level(int ch_select, int ch_level);
void DAC_Channel_Mute(int ch_select, int ch_mute);
void DAC_Shutdown();

#endif /* AUDIO_DAC_AUDIODAC_H_ */
