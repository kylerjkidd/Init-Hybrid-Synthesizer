/*
 ******************************************************************************
 * @file           : midi.c
 * @brief          : MIDI serial command handler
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

#include "dma.h"
#include "i2s.h"
#include "stdint.h"
#include "string.h"
#include "usart.h"

#include "note.h"
#include "midi.h"
#include "serial.h"
#include "system.h"

extern UART_HandleTypeDef huart2;
extern DMA_HandleTypeDef hdma_usart2_rx;

void MIDI_Decode_Handler() {

    int error_check = 1;

    int status_byte = sys.midi_buf[0];
    int data_byte1  = sys.midi_buf[1];
    int data_byte2  = sys.midi_buf[2];

    // check if the status byte is 7-bit ASCII (a system level command)
    if (status_byte < 0x80) {

        Serial_Command_Handler();

        sys.temp_buf_index = 0;
        memset(sys.midi_buf, '\0', 3); // clear buffer of old data

        return;
    }

    //sys.midi_channel;

    status_byte = (0xF0 & status_byte); // mask out MIDI channel byte

    if (status_byte == 0x80) {

        Stop_Synth();

        sys.gate = 0;
        Gate_Control();
        error_check = 0;
    } else if (status_byte == 0x90) {

        sys.midi_note_input    = data_byte1;
        sys.midi_note_velocity = data_byte2;

        Start_Synth();

        sys.gate = 1;
        Gate_Control();
        error_check = 0;
    }

    if(!sys.suppress_response){ // suppress response/LED blink when set

        Command_Blink_Status_LED(error_check); // report error status
        Command_Response_Handler(error_check, status_byte, data_byte1, data_byte2); // send response over serial bus
    }

    sys.midi_data_present = 0; // reset interrupt flag
    sys.temp_buf_index = 0;
    memset(sys.midi_buf, '\0', 3); // clear buffer of old data

    return;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {

    // load bytes into MIDI buffer
    sys.midi_buf[0] = sys.temp_buf[0];
    sys.midi_buf[1] = sys.temp_buf[1];
    sys.midi_buf[2] = sys.temp_buf[2];

    sys.midi_data_present = 1;

    HAL_UART_Receive_DMA(&huart2, sys.temp_buf, 3);

    return;
}
