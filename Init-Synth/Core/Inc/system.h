/*
 ******************************************************************************
 * @file           : system.h
 * @brief          : header for system.c file.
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

#ifndef INC_SYSTEM_H_
#define INC_SYSTEM_H_

#include "stdint.h"

#define MIDI_CHANNEL_ADDR   0x0D
#define HARDWARE_REV_ADDR   0x0E
#define SERIAL_NUMBER_ADDR  0x0F

// ===========================================================================================================
// pin definitions

// status LED
#define RED_LED_PORT GPIOA
#define RED_LED_PIN  GPIO_PIN_10

// command response LED
#define GRN_LED_PORT GPIOA
#define GRN_LED_PIN  GPIO_PIN_9

// MIDI indicator LED
#define ORG_LED_PORT 0
#define ORG_LED_PIN  0

// test point
#define TP0_PORT GPIOB
#define TP0_PIN  GPIO_PIN_5

// EEPROM write protect
#define WRITE_PROTECT_PORT GPIOC
#define WRITE_PROTECT_PIN  GPIO_PIN_7

// gate signal
#define GATE_PORT 0
#define GATE_PIN 1

// pin used to re-enumerate USB interface (for debug)
#define USB_RENUM_PORT GPIOA
#define USB_RENUM_PIN  GPIO_PIN_8

// toggle polarity of MIDI UART output
#define MIDI_TX_POL_PORT 0
#define MIDI_TX_POL_PIN 2

// enable transmit out of MIDI port
#define MIDI_TX_EN_PORT 0
#define MIDI_TX_EN_PIN 3

// ===========================================================================================================
// conditional check option declaration

typedef enum {
    MAX_RANGE_CHECK,
    OPTION_BOX_CHECK,
    NUMBER_CHECK,
    FLOAT_RANGE_CHECK
} ErrorCheckType;

// ===========================================================================================================
// default values for system settings
#define SERIAL_CMD_ECHO_DEFAULT     0
#define MIDI_TX_POL_DEFAULT         0
#define MIDI_TX_EN_DEFAULT          1
#define VELOCITY_EN_DEFAULT         0

// ===========================================================================================================
// system parameters struct declaration

typedef struct {

    // system controls
    int major_version;
    int minor_version;
    int revision;

	// system controls
	int serial_cmd_echo;
	int midi_tx_pol;
	int midi_tx_en;
	int	value_returned;
	int green_led_state;
	int	red_led_state;
	int blink_counter;
	int write_protect;
	int reset_state;

	// communication buffers
	uint8_t usb_vcp_buffer[64];
	uint8_t midi_buf[3];
	uint8_t temp_buf[3];
	int temp_buf_index;
	int dma_rx_pos;

	// communication status flags
	int usb_data_present;
	int midi_data_present;
	int suppress_response;

	// step sequencer variables
	uint8_t seq_note_buffer[16];
	uint8_t seq_vel_buffer[16];
	uint8_t seq_tempo;
	int seq_index;
	int seq_status;

	// midi variables
	int midi_channel;
	int dma_status_bit;
	int midi_note_input;
	int midi_note_velocity;

	// synth controls
	int audio_out;
	int gate;
	int velocity_enable;
	uint16_t gpio_reg;

} System;

extern System sys;

// ===========================================================================================================
// function definitions

void System_Reset_Initialize();

void System_Reset_Handler();
void Write_Protect_Control();
void MIDI_Port_Control();
void Gate_Control();

void Command_Error();
void Command_Success();

void Command_Response_Handler(int error_check, uint8_t command_byte, uint8_t address_byte, uint8_t data_byte);

int Command_Error_Check(ErrorCheckType checkType, int data, int max_value);

void Command_Blink_Status_LED(int error_check);

#endif /* INC_SYSTEM_H_ */
