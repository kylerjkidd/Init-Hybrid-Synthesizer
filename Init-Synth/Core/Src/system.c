/*
 ******************************************************************************
 * @file           : system.c
 * @brief          : system buffers, settings and functions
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

#include "gpio.h"
#include "stdint.h"
#include "string.h"
#include "tim.h"
#include "usart.h"
#include "usbd_cdc_if.h"

#include "audiodac.h"
#include "eeprom.h"
#include "gpioxpndr.h"
#include "sequencer.h"
#include "synth.h"
#include "system.h"

System sys;

void System_Reset_Initialize(){

    // firmware version
    sys.major_version = 9;
    sys.minor_version = 4;
    sys.revision      = 0;

	// system controls
	sys.serial_cmd_echo = SERIAL_CMD_ECHO_DEFAULT;
	sys.midi_tx_pol     = MIDI_TX_POL_DEFAULT;
	sys.midi_tx_en      = MIDI_TX_EN_DEFAULT;
	sys.value_returned = 0;
	sys.green_led_state = 0;
	sys.red_led_state = 0;
	sys.blink_counter = 0;
	sys.write_protect = 0;
	sys.reset_state = 0;

	// communication buffers
	sys.usb_vcp_buffer[64] = 0;
	sys.midi_buf[3] = 0;
	sys.temp_buf[3] = 0;
	sys.temp_buf_index = 0;
	sys.dma_rx_pos = 0;

	// communication status flags
	sys.usb_data_present = 0;
	sys.midi_data_present = 0;
	sys.suppress_response = 0;

    // step sequencer variables
	sys.seq_note_buffer[16] = 0;
    sys.seq_vel_buffer[16] = 0;
    sys.seq_tempo = 120;
    sys.seq_status = 0;
    sys.seq_index = 0;

    // read stored MIDI channel from EEPROM
    uint8_t midi_ch;
    EEPROM_Read_Byte(SYSTEM_BLOCK, MIDI_CHANNEL_ADDR, &midi_ch);

    // midi variables
    sys.midi_channel = midi_ch;
    sys.dma_status_bit = 0;
	sys.midi_note_input = 0;
	sys.midi_note_velocity = 0;

    sys.audio_out = 0;
	sys.gate = 0;
	sys.gpio_reg = 0;

    DAC_Register_Init();

    HAL_Delay(50);

	HAL_GPIO_WritePin(RED_LED_PORT, RED_LED_PIN, SET); // red

	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, SET); // enable analog power supply

    HAL_Delay(250);

	GPIO_Register_Init();

	Write_Protect_Control();
	Update_Sequencer_Tempo();
	MIDI_Port_Control();
	Gate_Control();

	return;
}

// ===========================================================================================================
// system functions

void System_Reset_Handler(){

    sys.reset_state = 1;

    HAL_TIM_Base_Start_IT(&htim6); // start LED timer

    sys.audio_out = 0;
    Audio_Output_Control();

    DAC_Shutdown();

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, RESET); // disable analog power supply

    NVIC_SystemReset();

    return;
}

void Write_Protect_Control(){

	// enable or disable write protection for EEPROM (presets)
	HAL_GPIO_WritePin(WRITE_PROTECT_PORT, WRITE_PROTECT_PIN, sys.write_protect);

	return;
}

void MIDI_Port_Control(){

	// enable or disable transmit through MIDI port
	sys.gpio_reg = GPIO_State_Change(MIDI_TX_EN_PORT, sys.gpio_reg, MIDI_TX_EN_PIN, sys.midi_tx_en == 0);

	// toggle polarity of MIDI UART output
	sys.gpio_reg = GPIO_State_Change(MIDI_TX_POL_PORT, sys.gpio_reg, MIDI_TX_POL_PIN, sys.midi_tx_pol);

	return;
}

void Gate_Control(){

	// gate control for envelope trigger and LED indicator
	sys.gpio_reg = GPIO_State_Change(GATE_PORT, sys.gpio_reg, GATE_PIN, sys.gate);

	return;
}

int System_Settings_Readback() {

    int error_check = 1;
    const uint8_t sync_byte = 0x55;
    const uint16_t data_length = 8 + 1;  // +1 for checksum byte

    // create buffer with space for sync byte, length (2 bytes), data, and checksum
    uint8_t return_data[data_length + 3];  // +3 for sync byte and 2 length bytes
    int offset = 0;

    // add sync byte
    return_data[offset++] = sync_byte;

    // add length (16-bit, big endian)
    return_data[offset++] = (data_length >> 8) & 0xFF;
    return_data[offset++] = data_length & 0xFF;

    // copy firmware version
    return_data[offset++] = sys.major_version;
    return_data[offset++] = sys.minor_version;
    return_data[offset++] = sys.revision;

    // copy system parameters into buffer
    return_data[offset++] = sys.serial_cmd_echo;
    return_data[offset++] = sys.midi_tx_pol;
    return_data[offset++] = sys.midi_tx_en;
    return_data[offset++] = sys.write_protect;

    // copy MIDI channel setting
    return_data[offset++] = sys.midi_channel;

    // calculate and add checksum
    return_data[offset] = XOR_Checksum(return_data + 3, data_length - 1);  // skip sync and length bytes

    error_check = CDC_Transmit_FS(return_data, data_length + 3); // transmit current preset values

    if (sys.midi_tx_en == 1) { // send return message if enabled
        error_check = HAL_UART_Transmit(&huart2, return_data, data_length + 3, 1000);
    }

    return error_check;
}

void Command_Response_Handler(int error_check, uint8_t command_byte, uint8_t address_byte, uint8_t data_byte){

	uint8_t return_data[3];

	if(sys.value_returned == 1){ // exit early if response already returned
        return;
	}

    if (error_check == 1) {
    	memcpy(return_data, "ERR", 3); // report error

    } else if (sys.serial_cmd_echo == 1) { // echo command

        return_data[0] = command_byte;
        return_data[1] = address_byte;
        return_data[2] = data_byte;

    } else {
    	memcpy(return_data, "ACK", 3); // acknowledge input

    }

    CDC_Transmit_FS(return_data, 3); // transmit return message

    if (sys.midi_tx_en == 1) { // send return message if enabled
        HAL_UART_Transmit(&huart2, return_data, 3, 1000);
    }

	return;
}

// check command argument to verify input is valid
int Command_Error_Check(ErrorCheckType checkType, int data, int max_value){
    switch (checkType) {
        case MAX_RANGE_CHECK:

            return (data <= max_value) ? 0 : 1;
        case OPTION_BOX_CHECK:

            return (data <= 0 || data > max_value) ? 1 : 0;
        case NUMBER_CHECK:

            return (data <= '0' || data > max_value + '0') ? 1 : 0;
        default:
            return 1; // invalid input value
    }
}

// if an error is detected, blink red LED twice, blink green LED once if no error
void Command_Blink_Status_LED(int error_check){

    if(error_check == 1){
         sys.red_led_state = 1;
    }
    else sys.green_led_state = 1;

    HAL_TIM_Base_Start_IT(&htim6); // start LED timer

    return;
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){

	if(htim == &htim6){

        // when an error is encountered, blink red LED twice
		if(sys.red_led_state == 1) {

	        if (sys.blink_counter < 4) {
	            HAL_GPIO_TogglePin(RED_LED_PORT, RED_LED_PIN);
	            sys.blink_counter++;
	        } else {
	            HAL_TIM_Base_Stop_IT(&htim6); // stop the timer
	            sys.red_led_state = 0;
	            sys.blink_counter = 0;
	        }
		}

        // when command input successful, blink green LED once
		if(sys.green_led_state == 1) {

	        if (sys.blink_counter < 2) {
	            HAL_GPIO_TogglePin(GRN_LED_PORT, GRN_LED_PIN);
	            sys.blink_counter++;
	        } else {
	            HAL_TIM_Base_Stop_IT(&htim6); // stop the timer
	            sys.green_led_state = 0;
	            sys.blink_counter = 0;
	        }
		}

		// when software reset is asserted, hold green LED on, and blink red LED 3 times
        if(sys.reset_state == 1) {

            HAL_GPIO_WritePin(GRN_LED_PORT, GRN_LED_PIN, SET);

            if (sys.blink_counter < 6) {
                HAL_GPIO_TogglePin(RED_LED_PORT, RED_LED_PIN);
                sys.blink_counter++;
            } else {
                HAL_TIM_Base_Stop_IT(&htim6); // stop the timer
                sys.reset_state = 0;
                sys.blink_counter = 0;
            }
        }



	}

    if(htim == &htim7){

        // Only process if sequencer is running
        if(sys.seq_status) {

            //uint8_t test_seq[16] = {0x45, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x52, 0x53, 0x54};

            // Stop current note
            //Stop_Synth();

            sys.seq_index++;

//            if(sys.seq_index > 15){
//                sys.seq_index = 0;
//            }

            if(sys.seq_index > 15){
                sys.seq_index = 0;
            }

            // Check if there's a note at this sequence position
            // (assuming you have a sequence array or similar)
            //sys.midi_note_input = test_seq[sys.seq_index];
            sys.midi_note_input = 0x45 + sys.seq_index;
            //Start_Synth();

            if(sys.seq_index % 2 == 0){
                Start_Synth();
                HAL_GPIO_WritePin(TP0_PORT, TP0_PIN, SET);
                HAL_GPIO_WritePin(GRN_LED_PORT, GRN_LED_PIN, SET);

            }
            else{
                //Stop_Synth();
                HAL_GPIO_WritePin(TP0_PORT, TP0_PIN, RESET);
                HAL_GPIO_WritePin(GRN_LED_PORT, GRN_LED_PIN, RESET);

            }

        }

        //HAL_GPIO_TogglePin(TP0_PORT, TP0_PIN);
        //HAL_GPIO_WritePin(TP0_PORT, TP0_PIN, SET);
        //HAL_GPIO_WritePin(TP0_PORT, TP0_PIN, RESET);

        //HAL_GPIO_WritePin(GRN_LED_PORT, GRN_LED_PIN, SET);
        //HAL_GPIO_WritePin(GRN_LED_PORT, GRN_LED_PIN, RESET);

    }

    return;
}
