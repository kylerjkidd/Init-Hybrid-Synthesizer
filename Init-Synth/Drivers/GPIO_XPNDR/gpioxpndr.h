/*
 ******************************************************************************
 * @file           : gpioxpndr.h
 * @brief          : header for gpioxpndr.c file.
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

#ifndef GPIO_XPNDR_GPIOXPNDR_H_
#define GPIO_XPNDR_GPIOXPNDR_H_

#include "stdbool.h"

// GPIO EXPANDER ADDRESS (8bits)
#define GPIO_ADDR      0xEE // rev 05
//#define GPIO_ADDR      0xE8 // rev A

#define GPIO_IN_PORT0  0x00
#define GPIO_IN_PORT1  0x01
#define GPIO_OUT_PORT0 0x02
#define GPIO_OUT_PORT1 0x03
#define GPIO_POL_PORT0 0x04
#define GPIO_POL_PORT1 0x05
#define GPIO_CFG_PORT0 0x06
#define GPIO_CFG_PORT1 0x07

// ===========================================================================================================
// function definitions

void GPIO_Register_Write(uint8_t register_addr, uint8_t data);
uint8_t GPIO_Register_Read(uint8_t register_addr);
void GPIO_Register_Init();
uint16_t GPIO_State_Change(int reg_bank, uint16_t gpio_reg, int bit_position, bool state);

#endif /* GPIO_XPNDR_GPIOXPNDR_H_ */
