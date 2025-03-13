/*
 ******************************************************************************
 * @file           : eeprom.h
 * @brief          : header for eeprom.c file.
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

#ifndef EEPROM_EEPROM_H_
#define EEPROM_EEPROM_H_

#include "stdint.h"

#include "synth.h"
#include "system.h"

// EEPROM ADDRESS (8bits)
#define PRESET_ADDR 0xA0
#define SEQUENCER_ADDR 0xA2

typedef enum {
    SYSTEM_BLOCK    = 0,  // system storage
    PRESET_BLOCK    = 0,  // preset storage
    SEQUENCER_BLOCK = 1,  // sequencer storage
} EEPROM_Blocks;

// define the page size and number of pages
#define PAGE_SIZE    8     // in bytes
#define PAGE_NUM     32    // number of pages
#define PAGE_OFFSET  2     // starting index for EEPROM data

// ===========================================================================================================
// function definitions

uint8_t Readback_Checksum(uint8_t data_block, int data_slot);

int EEPROM_Write_Page(uint8_t data_block, int page_number, uint8_t *data);
int EEPROM_Read_Page(uint8_t data_block, int page_number, uint8_t *data);

int EEPROM_Write_Byte(uint8_t data_block, uint8_t byte_address, uint8_t *data);
int EEPROM_Read_Byte(uint8_t data_block, uint8_t byte_address, uint8_t *data);

#endif /* EEPROM_EEPROM_H_ */
