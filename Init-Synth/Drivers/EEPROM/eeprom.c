/*
 ******************************************************************************
 * @file           : eeprom.c
 * @brief          : EEPROM functions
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

#include "i2c.h"
#include "stdint.h"
#include "string.h"

#include "eeprom.h"

uint8_t Readback_Checksum(uint8_t data_block, int data_slot) {

    uint8_t block_address = data_block ? SEQUENCER_ADDR : PRESET_ADDR;
    uint8_t i2c_buf[1];
    uint8_t checksum_address = (0x3F + (0x30 * data_slot));

    HAL_I2C_Mem_Read(&hi2c3, block_address, checksum_address, I2C_MEMADD_SIZE_8BIT, i2c_buf, 1, 10);

    return i2c_buf[0];
}

int EEPROM_Write_Page(uint8_t data_block, int page_number, uint8_t *data) {

    uint8_t block_address = data_block ? SEQUENCER_ADDR : PRESET_ADDR;

    // calculate page start address
    uint8_t start_address = page_number * PAGE_SIZE;

    // write page data
    HAL_StatusTypeDef result = HAL_I2C_Mem_Write(&hi2c3, block_address, start_address, I2C_MEMADD_SIZE_8BIT, data, PAGE_SIZE, 10);

    // wait for EEPROM write cycle to complete (typically 5ms)
    HAL_Delay(5);

    return (result == HAL_OK) ? 0 : 1;
}

int EEPROM_Read_Page(uint8_t data_block, int page_number, uint8_t *data) {

    uint8_t block_address = data_block ? SEQUENCER_ADDR : PRESET_ADDR;

    // calculate page start address
    uint8_t start_address = page_number * PAGE_SIZE;

    // read page data
    HAL_StatusTypeDef result = HAL_I2C_Mem_Read(&hi2c3, block_address, start_address, I2C_MEMADD_SIZE_8BIT, data, PAGE_SIZE, 10);

    return (result == HAL_OK) ? 0 : 1;
}

int EEPROM_Write_Byte(uint8_t data_block, uint8_t byte_address, uint8_t *data) {

    uint8_t block_address = data_block ? SEQUENCER_ADDR : PRESET_ADDR;

    // write byte data
    HAL_StatusTypeDef result = HAL_I2C_Mem_Write(&hi2c3, block_address, byte_address, I2C_MEMADD_SIZE_8BIT, data, 1, 10);

    // wait for EEPROM write cycle to complete (typically 5ms)
    HAL_Delay(5);

    return (result == HAL_OK) ? 0 : 1;
}

int EEPROM_Read_Byte(uint8_t data_block, uint8_t byte_address, uint8_t *data) {

    uint8_t block_address = data_block ? SEQUENCER_ADDR : PRESET_ADDR;

    // read byte data
    HAL_StatusTypeDef result = HAL_I2C_Mem_Read(&hi2c3, block_address, byte_address, I2C_MEMADD_SIZE_8BIT, data, 1, 10);

    return (result == HAL_OK) ? 0 : 1;
}
