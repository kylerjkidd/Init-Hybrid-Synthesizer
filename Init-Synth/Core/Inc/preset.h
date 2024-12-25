/*
 ******************************************************************************
 * @file           : preset.h
 * @brief          : header for preset.c file.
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

#ifndef INC_PRESET_H_
#define INC_PRESET_H_

#include "stdint.h"

int Synth_Settings_Readback();

int Preset_Init(int preset_slot);
int Preset_Clear();
void Preset_Load();
int Preset_Write(int preset_slot);
int Preset_Read(int preset_slot);

uint8_t XOR_Checksum(uint8_t *data, int length);
uint8_t Readback_Checksum(int preset_slot);

#endif /* INC_PRESET_H_ */
