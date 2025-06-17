/*
 ******************************************************************************
 * @file           : serial.c
 * @brief          : serial command handlers for system and synth settings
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
#include "midi.h"
#include "note.h"
#include "preset.h"
#include "serial.h"
#include "sequencer.h"
#include "synth.h"
#include "system.h"

void Serial_Command_Handler() {

    int error_check = 1;

    int command_byte;
    int address_byte;
    int data_byte;

    sys.value_returned = 0;

    if (sys.usb_data_present == 1) {
        sys.usb_data_present = 0;

        command_byte = sys.usb_vcp_buffer[0];
        address_byte = sys.usb_vcp_buffer[1];
        data_byte    = sys.usb_vcp_buffer[2];

        // check if USB data is a MIDI command
        if (command_byte > 0x7F) {

            // pass USB command to MIDI buffer
            sys.midi_buf[0] = sys.usb_vcp_buffer[0];
            sys.midi_buf[1] = sys.usb_vcp_buffer[1];
            sys.midi_buf[2] = sys.usb_vcp_buffer[2];

            MIDI_Decode_Handler();

            memset(sys.usb_vcp_buffer, '\0', 64); // clear buffer of old data

            return;
        }

    }

    if (sys.midi_data_present == 1) {
        sys.midi_data_present = 0;

        command_byte = sys.midi_buf[0];
        address_byte = sys.midi_buf[1];
        data_byte    = sys.midi_buf[2];

    }

    switch (command_byte) {
        case 'A': // voltage controlled amplifier command

            error_check = VCA_Command_Handler(address_byte, data_byte);

            break;
        case 'E': // envelope command

            error_check = Envelope_Command_Handler(address_byte, data_byte);

            break;
        case 'F': // low pass filter command

            error_check = Filter_Command_Handler(address_byte, data_byte);

            break;
        case 'I': // initialize preset command

            error_check = Synth_Initialize_Preset();

            break;
        case 'M': // mixer command

            error_check = Mixer_Command_Handler(address_byte, data_byte);

            break;
        case 'O': // LFO command

            error_check = LFO_Command_Handler(address_byte, data_byte);

            break;
        case 'P': // preset save/load command

            error_check = Preset_Command_Handler(address_byte, data_byte);

            break;
        case 'Q': // sequencer command

            error_check = Sequencer_Command_Handler(address_byte, data_byte);

            break;
        case 'R': // reset command

            System_Reset_Handler();

            break;
        case 'S': // system settings command

            error_check = System_Command_Handler(address_byte, data_byte);

            break;
        case 'X': // oscillator 1 command

            error_check = Oscillator_1_Command_Handler(address_byte, data_byte);

            break;
        case 'Y': // oscillator 2 command

            error_check = Oscillator_2_Command_Handler(address_byte, data_byte);

            break;
        case 'Z': // FM command

            error_check = Frequency_Modulation_Command_Handler(address_byte, data_byte);

            break;
        default:
            // do nothing on invalid command

            break;
    }

    if(!sys.suppress_response){ // suppress response/LED blink when set

        Command_Blink_Status_LED(error_check); // report error/success
        Command_Response_Handler(error_check, command_byte, address_byte, data_byte); // send response over serial bus
    }

    memset(sys.usb_vcp_buffer, '\0', 64); // clear buffer of old data

    return;
}

// ===========================================================================================================
// A - VCA functions

int VCA_Command_Handler(int address, int data) {

    int error_check = 1;

    switch (address) {
        case '1': // VCA modulation offset

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 255);

            if (error_check == 0) {
                synth.vca_offset = data;
                VCA_Digital_Pot_Control();
            }

            return error_check;
        case '2': // VCA modulation intensity

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 255);

            if (error_check == 0) {
                synth.vca_cv_intensity = data;
                VCA_Digital_Pot_Control();
            }

            return error_check;
        case '3': // VCA modulation control

            error_check = Command_Error_Check(OPTION_BOX_CHECK, data, 3);

            if (error_check == 0) {
                synth.vca_mod_source = data;
                VCA_Mod_Source_Decode(synth.vca_mod_source);
                VCA_Mod_Source_Control();
            }

            return error_check;
        case '4': // VCA signal bypass control

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 1);

            if (error_check == 0) {
                synth.vca_bypass = data;
                VCA_Bypass_Decode(synth.vca_bypass);
                VCA_Bypass_Switch_Control();
            }

            return error_check;
        case '5': // read back setting value

            error_check = Command_Error_Check(NUMBER_CHECK, data, 4);

            if (error_check == 0) {
                VCA_Value_Query(data);
                sys.value_returned = 1; // tell the serial handler a response has been sent
            }

            return error_check;
        default:
            // do nothing on invalid command

            return error_check;
    }

    return error_check;
}

void VCA_Mod_Source_Decode(int data) {

    switch (data) {
        case 1: // VCA modulation disabled
            synth.vca_cv_en = 0;
            break;
        case 2: // VCA modulation set to LFO
            synth.vca_cv_en = 1;
            synth.vca_cv_sel = 1;
            break;
        case 3: // VCA modulation set to envelope
            synth.vca_cv_en = 1;
            synth.vca_cv_sel = 0;
            break;
        default:
            // do nothing on invalid command
            break;
    }

    return;
}

void VCA_Bypass_Decode(int data) {

    if (data == 0) { // signal passes through VCA
        synth.vca_output_en = 1;
        synth.vca_output_sel = 0;
    } else if (data == 1) { // signal bypasses VCA
        synth.vca_output_en = 1;
        synth.vca_output_sel = 1;
    }

    return;
}

void VCA_Value_Query(int data) {

    uint8_t return_data[3] = { 'A', data, 0 };

    switch (data) {
        case '1': // VCA modulation offset
            return_data[2] = synth.vca_offset;
            break;
        case '2': // VCA modulation intensity
            return_data[2] = synth.vca_cv_intensity;
            break;
        case '3': // VCA modulation control
            return_data[2] = synth.vca_mod_source;
            break;
        case '4': // VCA signal bypass control
            return_data[2] = synth.vca_bypass;
            break;
        default:  // do nothing on invalid command

            break;
    }

    CDC_Transmit_FS(return_data, 3); // transmit return message

    if (sys.midi_tx_en == 1) { // send return message if enabled
        HAL_UART_Transmit(&huart2, return_data, 3, 1000);
    }

    return;
}

// ===========================================================================================================
// E - envelope functions

int Envelope_Command_Handler(int address, int data) {

    int error_check = 1;

    switch (address) {
        case '1': // envelope attack rate

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 255);

            if (error_check == 0) {
                synth.env_attack_rate = data;
                Envelope_Digital_Pot_Control();
            }

            return error_check;
        case '2': // envelope sustain level/decay rate

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 255);

            if (error_check == 0) {
                synth.env_decay_rate = data;
                Envelope_Digital_Pot_Control();
            }

            return error_check;
        case '3': // envelope release rate

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 255);

            if (error_check == 0) {
                synth.env_release_rate = data;
                Envelope_Digital_Pot_Control();
            }

            return error_check;
        case '4': // envelope output polarity

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 1);

            if (error_check == 0) {
                synth.env_invert_mode = data;
                Envelope_Output_Polarity_Decode(synth.env_invert_mode);
                Envelope_Mode_Control();
            }

            return error_check;
        case '5': // envelope loop mode control

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 1);

            if (error_check == 0) {
                synth.env_loop_mode = data;
                Envelope_Loop_Mode_Decode(synth.env_loop_mode);
                Envelope_Mode_Control();
            }

            return error_check;
        case '6': // read back setting value

            error_check = Command_Error_Check(NUMBER_CHECK, data, 5);

            if (error_check == 0) {
                Envelope_Value_Query(data);
                sys.value_returned = 1; // tell the serial handler a response has been sent
            }

            return error_check;
        default:
            // do nothing on invalid command

            return error_check;
    }

    return error_check;
}

void Envelope_Output_Polarity_Decode(int data) {

    if (data == 0) { // non-inverted envelope output
        synth.env_en = 1;
        synth.env_invert = 1;
    } else if (data == 1) { // inverted envelope output
        synth.env_en = 1;
        synth.env_invert = 0;
    }

    return;
}

void Envelope_Loop_Mode_Decode(int data) {

    if (data == 0) { // disable loop mode
        synth.env_en = 1;
        synth.env_loop = 0;
    } else if (data == 1) { // enable loop mode
        synth.env_en = 1;
        synth.env_loop = 1;
    }

    return;
}

void Envelope_Value_Query(int data) {

    uint8_t return_data[3] = { 'E', data, 0 };

    switch (data) {
        case '1': // envelope attack rate
            return_data[2] = synth.env_attack_rate;
            break;
        case '2': // envelope sustain level/decay rate
            return_data[2] = synth.env_decay_rate;
            break;
        case '3': // envelope release rate
            return_data[2] = synth.env_release_rate;
            break;
        case '4': // envelope output polarity
            return_data[2] = synth.env_invert_mode;
            break;
        case '5': // envelope loop mode control
            return_data[2] = synth.env_loop_mode;
            break;
        default:  // do nothing on invalid command

            break;
    }

    CDC_Transmit_FS(return_data, 3); // transmit return message

    if (sys.midi_tx_en == 1) { // send return message if enabled
        HAL_UART_Transmit(&huart2, return_data, 3, 1000);
    }

    return;
}

// ===========================================================================================================
// F - filter functions

int Filter_Command_Handler(int address, int data) {

    int error_check = 1;

    switch (address) {
        case '1': // filter cutoff

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 255);

            if (error_check == 0) {
                synth.vcf_cutoff = data;
                Filter_Digital_Pot_Control();
            }

            return error_check;
        case '2': // filter resonance intensity

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 255);

            if (error_check == 0) {
                synth.vcf_resonance = data;
                Filter_Digital_Pot_Control();
            }

            return error_check;
        case '3': // filter modulation intensity

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 255);

            if (error_check == 0) {
                synth.vcf_cv_intensity = data;
                Filter_Digital_Pot_Control();
            }

            return error_check;
        case '4': // filter modulation control

            error_check = Command_Error_Check(OPTION_BOX_CHECK, data, 3);

            if (error_check == 0) {
                synth.vcf_mod_source = data;
                Filter_Mod_Source_Decode(synth.vcf_mod_source);
                Filter_Mod_Source_Control();
            }

            return error_check;
        case '5': // read back setting value

            error_check = Command_Error_Check(NUMBER_CHECK, data, 4);

            if (error_check == 0) {
                Filter_Value_Query(data);
                sys.value_returned = 1; // tell the serial handler a response has been sent
            }

            return error_check;
        default:
            // do nothing on invalid command

            return error_check;
    }

    return error_check;
}

void Filter_Mod_Source_Decode(int data) {

    switch (data) {
        case 1: // filter modulation disabled
            synth.vcf_cv_en = 0;
            break;
        case 2: // filter modulation set to LFO
            synth.vcf_cv_en = 1;
            synth.vcf_cv_sel = 1;
            break;
        case 3: // filter modulation set to envelope
            synth.vcf_cv_en = 1;
            synth.vcf_cv_sel = 0;
            break;
        default:
            // do nothing on invalid command

            break;
    }

    return;
}

void Filter_Value_Query(int data) {

    uint8_t return_data[3] = { 'F', data, 0 };

    switch (data) {
        case '1': // filter cutoff
            return_data[2] = synth.vcf_cutoff;
            break;
        case '2': // filter resonance intensity
            return_data[2] = synth.vcf_resonance;
            break;
        case '3': // filter modulation intensity
            return_data[2] = synth.vcf_cv_intensity;
            break;
        case '4': // filter modulation control
            return_data[2] = synth.vcf_mod_source;
            break;
        default:  // do nothing on invalid command

            break;
    }

    CDC_Transmit_FS(return_data, 3); // transmit return message

    if (sys.midi_tx_en == 1) { // send return message if enabled
        HAL_UART_Transmit(&huart2, return_data, 3, 1000);
    }

    return;
}

// ===========================================================================================================
// M - mixer functions

int Mixer_Command_Handler(int address, int data) {

    int error_check = 1;

    switch (address) {
        case '1': // DAC output level

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 255);

            if (error_check == 0) {
                synth.dac_mixer_level = data;
                Mixer_Digital_Pot_Control();
            }

            return error_check;
        case '2': // filter output level

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 255);

            if (error_check == 0) {
                synth.filter_out_level = data;
                Mixer_Digital_Pot_Control();
            }

            return error_check;
        case '3': // enable/disable MIDI velocity

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 1);

            if (error_check == 0) {
                sys.velocity_enable = data;
            }

            return error_check;
        case '4': // read back setting value

            error_check = Command_Error_Check(NUMBER_CHECK, data, 3);

            if (error_check == 0) {
                Mixer_Value_Query(data);
                sys.value_returned = 1; // tell the serial handler a response has been sent
            }

            return error_check;
        default:
            // do nothing on invalid command

            return error_check;
    }

    return error_check;
}

void Mixer_Value_Query(int data) {

    uint8_t return_data[3] = { 'M', data, 0 };

    switch (data) {
        case '1': // DAC output level
            return_data[2] = synth.dac_mixer_level;
            break;
        case '2': // filter output level
            return_data[2] = synth.filter_out_level;
            break;
        case '3': // enable/disable MIDI velocity
            return_data[2] = sys.velocity_enable;
            break;
        default:  // do nothing on invalid command

            break;
    }

    CDC_Transmit_FS(return_data, 3); // transmit return message

    if (sys.midi_tx_en == 1) { // send return message if enabled
        HAL_UART_Transmit(&huart2, return_data, 3, 1000);
    }

    return;
}

// ===========================================================================================================
// O - LFO functions

int LFO_Command_Handler(int address, int data) {

    int error_check = 1;

    switch (address) {
        case '1': // LFO frequency/rate

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 255);

            if (error_check == 0) {
                synth.lfo_frequency = data;
                LFO_Digital_Pot_Control();
            }

            return error_check;
        case '2': // LFO output waveform

            error_check = Command_Error_Check(OPTION_BOX_CHECK, data, 3);

            if (error_check == 0) {
                synth.lfo_waveform = data;
                LFO_Waveform_Decode(synth.lfo_waveform);
                LFO_Output_Control();
            }

            return error_check;
        case '3': // read back setting value

            error_check = Command_Error_Check(NUMBER_CHECK, data, 2);

            if (error_check == 0) {
                LFO_Value_Query(data);
                sys.value_returned = 1; // tell the serial handler a response has been sent
            }

            return error_check;
        default:
            // do nothing on invalid command

            return error_check;
    }

    return error_check;
}

void LFO_Waveform_Decode(int data) {

    switch (data) {
        case 1: // LFO output disabled
            synth.lfo_output_en = 0;
            break;
        case 2: // LFO output set to square wave
            synth.lfo_output_en = 1;
            synth.lfo_output_waveform = 1;
            break;
        case 3: // LFO output set to triangle wave
            synth.lfo_output_en = 1;
            synth.lfo_output_waveform = 0;
            break;
        default:
            // do nothing on invalid command

            break;
    }

    return;
}

void LFO_Value_Query(int data) {

    uint8_t return_data[3] = { 'O', data, 0 };

    switch (data) {
        case '1': // LFO frequency/rate
            return_data[2] = synth.lfo_frequency;
            break;
        case '2': // LFO output waveform
            return_data[2] = synth.lfo_waveform;
            break;
        default:  // do nothing on invalid command

            break;
    }

    CDC_Transmit_FS(return_data, 3); // transmit return message

    if (sys.midi_tx_en == 1) { // send return message if enabled
        HAL_UART_Transmit(&huart2, return_data, 3, 1000);
    }

    return;
}

// ===========================================================================================================
// P - preset function

int Preset_Command_Handler(int address, int data) {

    int error_check = 1;

    switch (address) {
        case '1': // save current settings to specified preset slot

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 4);

            if (sys.write_protect == 1) {
                error_check = 1;
            } else {
                error_check = Preset_Write(data);
            }

            return error_check;
        case '2': // read and load specified preset slot

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 4);

            if (error_check == 0) {
                error_check = Preset_Read(data);
                Preset_Load();
            }

            return error_check;
        case '3': // initialize specified preset slot

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 4);

            if (sys.write_protect == 1) {
                error_check = 1;
            } else {
                error_check = Preset_Init(data);
            }

            return error_check;
        case '4': // clear (initialize) all stored presets

            if (sys.write_protect == 1) {
                error_check = 1;
            } else {
                error_check = Preset_Clear();
            }

            return error_check;
        case '5': // readback current synth settings

            error_check = Synth_Settings_Readback();

            if (error_check == 0) {
                sys.value_returned = 1; // tell the serial handler a response has been sent
            }

            return error_check;
        default:
            // do nothing on invalid command

            return error_check;
    }

    return error_check;
}

// ===========================================================================================================
// Q - sequencer settings functions

int Sequencer_Command_Handler(int address, int data) {

    int error_check = 1;
    uint8_t byte = data;

    switch (address) {
        case '1': // write MIDI channel (if write protect is off)

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 15);

            if (sys.write_protect == 1) {
                error_check = 1;
            } else {
                sys.midi_channel = data;
                error_check = EEPROM_Write_Byte(SYSTEM_BLOCK, MIDI_CHANNEL_ADDR, &byte);
            }

            return error_check;
        case '2': // set sequencer tempo

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 140);

            if (error_check == 0) {
                sys.seq_tempo = data + 40;
                Update_Sequencer_Tempo();
            }

            return error_check;
        case '3': // start/stop sequencer; true = start, false = stop

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 1);

            if (error_check == 0) {
                sys.seq_status = data;
                Sequencer_Control();
            }

            return error_check;
        case '4': // read back sequencer value

            error_check = Command_Error_Check(NUMBER_CHECK, data, 2);

            if (error_check == 0) {
                Sequencer_Value_Query(data);
                sys.value_returned = 1; // tell the serial handler a response has been sent
            }

            return error_check;
        default:
            // do nothing on invalid command

            return error_check;
    }

    return error_check;
}

void Sequencer_Value_Query(int data) {

    uint8_t return_data[3] = { 'Q', data, 0 };

    switch (data) {
        case '1': // return MIDI channel
            return_data[2] = sys.midi_channel;
            break;
        case '2': // return sequencer tempo
            return_data[2] = sys.seq_tempo;
            break;
        default:  // do nothing on invalid command

            break;
    }

    CDC_Transmit_FS(return_data, 3); // transmit return message

    if (sys.midi_tx_en == 1) { // send return message if enabled
        HAL_UART_Transmit(&huart2, return_data, 3, 1000);
    }

    return;
}

// ===========================================================================================================
// S - system settings functions

int System_Command_Handler(int address, int data) {

    int error_check = 1;
    uint8_t byte = data;

    switch (address) {
        case '1': // write protect enable/disable

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 1);

            if (error_check == 0) {
                sys.write_protect = data;
                Write_Protect_Control();
            }

            return error_check;
        case '2': // echo command/acknowledge response setting; true = echo, false = acknowledge

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 1);

            if (error_check == 0) {
                sys.serial_cmd_echo = data;
            }

            return error_check;
        case '3': // MIDI transmit enable setting; true = enabled, false = disabled

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 1);

            if (error_check == 0) {
                sys.midi_tx_en = data;
                MIDI_Port_Control();
            }

            return error_check;
        case '4': // MIDI transmit output polarity setting; true = inverted, false = non-inverted

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 1);

            if (error_check == 0) {
                sys.midi_tx_pol = data;
                MIDI_Port_Control();
            }

            return error_check;
        case '5': // setting to suppress ACK/ERR and LED indicators when needed (e.g. sequential commands)

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 1);

            if (error_check == 0) {
                sys.suppress_response = data;
            }

            return error_check;
        case '6': // read firmware version, hardware revision or serial number data

            error_check = Command_Error_Check(NUMBER_CHECK, data, 3);

            if (error_check == 0) {
                System_Read_Version(data);
                sys.value_returned = 1; // tell the serial handler a response has been sent
            }

            return error_check;
        case '7': // write hardware revision (if write protect is off)

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 255);

            if (sys.write_protect == 1) {
                error_check = 1;
            } else {
                error_check = EEPROM_Write_Byte(SYSTEM_BLOCK, HARDWARE_REV_ADDR, &byte);
            }

            return error_check;
        case '8': // write serial number (if write protect is off)

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 255);

            if (sys.write_protect == 1) {
                error_check = 1;
            } else {
                error_check = EEPROM_Write_Byte(SYSTEM_BLOCK, SERIAL_NUMBER_ADDR, &byte);
            }

            return error_check;
        case '9': // read back setting value

            error_check = Command_Error_Check(NUMBER_CHECK, data, 4);

            if (error_check == 0) {
                System_Value_Query(data);
                sys.value_returned = 1; // tell the serial handler a response has been sent
            }

            return error_check;
        case '0': // readback current system settings

            error_check = System_Settings_Readback();

            if (error_check == 0) {
                sys.value_returned = 1; // tell the serial handler a response has been sent
            }

            return error_check;
        default:
            // do nothing on invalid command

            return error_check;
    }

    return error_check;
}

void System_Read_Version(int value) {

    uint8_t return_data[9];
    uint8_t read_data;

    switch (value) {
        case '1': // firmware version; version data stored in system.c source file
            snprintf((char *)return_data, sizeof(return_data), "FW-%d.%d.%d",
                    sys.major_version,
                    sys.minor_version,
                    sys.revision);
            break;
        case '2': // hardware revision

            EEPROM_Read_Byte(SYSTEM_BLOCK, HARDWARE_REV_ADDR, &read_data);
            snprintf((char *)return_data, sizeof(return_data), "HW-REV-%c", read_data);

            break;
        case '3': // serial number

            EEPROM_Read_Byte(SYSTEM_BLOCK, SERIAL_NUMBER_ADDR, &read_data);
            snprintf((char *)return_data, sizeof(return_data), "INIT-%03d", read_data);

            break;
        default:  // do nothing on invalid command

            break;
    }

    CDC_Transmit_FS(return_data, 8); // transmit return message

    if (sys.midi_tx_en == 1) { // send return message if enabled
        HAL_UART_Transmit(&huart2, return_data, 8, 1000);
    }

    return;
}

void System_Value_Query(int data) {

    uint8_t return_data[3] = { 'S', data, 0 };

    switch (data) {
        case '1': // write protect enable/disable
            return_data[2] = sys.write_protect;
            break;
        case '2': // echo command/acknowledge response setting
            return_data[2] = sys.serial_cmd_echo;
            break;
        case '3': // MIDI transmit enable setting
            return_data[2] = sys.midi_tx_en;
            break;
        case '4': // MIDI transmit output polarity setting
            return_data[2] = sys.midi_tx_pol;
            break;
        default:  // do nothing on invalid command

            break;
    }

    CDC_Transmit_FS(return_data, 3); // transmit return message

    if (sys.midi_tx_en == 1) { // send return message if enabled
        HAL_UART_Transmit(&huart2, return_data, 3, 1000);
    }

    return;
}

// ===========================================================================================================
// X - oscillator 1 functions

int Oscillator_1_Command_Handler(int address, int data) {

    int error_check = 1;

    switch (address) {
        case '1': // oscillator semitone offset

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 24);

            if (error_check == 0) {
                synth.note_offset1 = data;
            }

            return error_check;
        case '2': // oscillator detune

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 200);

            if (error_check == 0) {
                synth.detune_osc1 = data;
            }

            return error_check;
        case '3': // oscillator waveform selection

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 6);

            if (error_check == 0) {
                synth.oscillator1 = data;

                int mute = synth.oscillator1 ? 0 : 1;

                DAC_Channel_Mute(0, mute);
            }

            return error_check;
        case '4': // volume setting

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 63);

            if (error_check == 0) {
                synth.volume_osc1 = data;
                DAC_Channel_Level(0, synth.volume_osc1);
            }

            return error_check;
        case '5': // duty cycle for PWM waveform (1-100%)

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 99);

            if (error_check == 0) {
                synth.duty_cycle1 = data;
            }

            return error_check;
        case '6': // phase offset for waveform (-90 to +90 degrees)

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 180);

            if (error_check == 0) {
                synth.phi_osc1 = data;
            }

            return error_check;
        case '7': // read back setting value

            error_check = Command_Error_Check(NUMBER_CHECK, data, 6);

            if (error_check == 0) {
                Oscillator_1_Value_Query(data);
                sys.value_returned = 1; // tell the serial handler a response has been sent
            }

            return error_check;
        default:
            // do nothing on invalid command

            return error_check;
    }

    return error_check;
}

void Oscillator_1_Value_Query(int data) {

    uint8_t return_data[3] = { 'X', data, 0 };

    switch (data) {
        case '1': // oscillator semitone offset
            return_data[2] = synth.note_offset1;
            break;
        case '2': // oscillator detune
            return_data[2] = synth.detune_osc1;
            break;
        case '3': // oscillator waveform selection
            return_data[2] = synth.oscillator1;
            break;
        case '4': // volume setting
            return_data[2] = synth.volume_osc1;
            break;
        case '5': // duty cycle for PWM waveform (1-100%)
            return_data[2] = synth.duty_cycle1;
            break;
        case '6': // phase offset for waveform (-90 to +90 degrees)
            return_data[2] = synth.phi_osc1;
            break;
        default:  // do nothing on invalid command

            break;
    }

    CDC_Transmit_FS(return_data, 3); // transmit return message

    if (sys.midi_tx_en == 1) { // send return message if enabled
        HAL_UART_Transmit(&huart2, return_data, 3, 1000);
    }

    return;
}

// ===========================================================================================================
// Y - oscillator 2 functions

int Oscillator_2_Command_Handler(int address, int data) {

    int error_check = 1;

    switch (address) {
        case '1': // oscillator semitone offset

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 24);

            if (error_check == 0) {
                synth.note_offset2 = data;
            }

            return error_check;
        case '2': // oscillator detune

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 200);

            if (error_check == 0) {
                synth.detune_osc2 = data;
            }

            return error_check;
        case '3': // oscillator waveform selection

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 6);

            if (error_check == 0) {
                synth.oscillator2 = data;

                int mute = synth.oscillator2 ? 0 : 1;

                DAC_Channel_Mute(1, mute);
            }

            return error_check;
        case '4': // volume setting

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 63);

            if (error_check == 0) {
                synth.volume_osc2 = data;
                DAC_Channel_Level(1, synth.volume_osc2);
            }

            return error_check;
        case '5': // duty cycle for PWM waveform (1-100%)

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 99);

            if (error_check == 0) {
                synth.duty_cycle2 = data;
            }

            return error_check;
        case '6': // phase offset for waveform (-90 to +90 degrees)

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 180);

            if (error_check == 0) {
                synth.phi_osc2 = data;
            }

            return error_check;
        case '7': // read back setting value

            error_check = Command_Error_Check(NUMBER_CHECK, data, 6);

            if (error_check == 0) {
                Oscillator_2_Value_Query(data);
                sys.value_returned = 1; // tell the serial handler a response has been sent
            }

            return error_check;
        default:
            // do nothing on invalid command

            return error_check;
    }

    return error_check;
}

void Oscillator_2_Value_Query(int data) {

    uint8_t return_data[3] = { 'Y', data, 0 };

    switch (data){
        case '1': // oscillator semitone offset
            return_data[2] = synth.note_offset2;
            break;
        case '2': // oscillator detune
            return_data[2] = synth.detune_osc2;
            break;
        case '3': // oscillator waveform selection
            return_data[2] = synth.oscillator2;
            break;
        case '4': // volume setting
            return_data[2] = synth.volume_osc2;
            break;
        case '5': // duty cycle for PWM waveform (1-100%)
            return_data[2] = synth.duty_cycle2;
            break;
        case '6': // phase offset for waveform (-90 to +90 degrees)
            return_data[2] = synth.phi_osc2;
            break;
        default:  // do nothing on invalid command

            break;
    }

    CDC_Transmit_FS(return_data, 3); // transmit return message

    if (sys.midi_tx_en == 1) { // send return message if enabled
        HAL_UART_Transmit(&huart2, return_data, 3, 1000);
    }

    return;
}

// ===========================================================================================================
// Z - frequency modulation functions

int Frequency_Modulation_Command_Handler(int address, int data) {

    int error_check = 1;

    switch (address) {
        case '1': // oscillator 1 FM enable

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 1);

            if (error_check == 0) {
                synth.fm1_enable = data;
            }

            return error_check;
        case '2': // oscillator 1 FM modulation index

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 42);

            if (error_check == 0) {
                synth.fm_mod_index1 = data;
            }

            return error_check;
        case '3': // oscillator 1 FM harmonic ratio

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 30);

            if (error_check == 0) {
                synth.fm_harmonic1 = data;
            }

            return error_check;
        case '4': // oscillator 2 FM enable

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 1);

            if (error_check == 0) {
                synth.fm2_enable = data;
            }

            return error_check;
        case '5': // oscillator 2 FM modulation index

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 42);

            if (error_check == 0) {
                synth.fm_mod_index2 = data;
            }

            return error_check;
        case '6': // oscillator 2 FM harmonic ratio

            error_check = Command_Error_Check(MAX_RANGE_CHECK, data, 30);

            if (error_check == 0) {
                synth.fm_harmonic2 = data;
            }

            return error_check;
        case '7': // read back setting value

            error_check = Command_Error_Check(NUMBER_CHECK, data, 6);

            if (error_check == 0) {
                Frequency_Modulation_Value_Query(data);
                sys.value_returned = 1; // tell the serial handler a response has been sent
            }

            return error_check;
        default:
            // do nothing on invalid command

            return error_check;
    }


    return error_check;
}

void Frequency_Modulation_Value_Query(int data) {

    uint8_t return_data[3] = { 'Z', data, 0 };

    switch (data){
        case '1': // oscillator 1 FM enable
            return_data[2] = synth.fm1_enable;
            break;
        case '2': // oscillator 1 FM modulation index
            return_data[2] = synth.fm_mod_index1;
            break;
        case '3': // oscillator 1 FM harmonic ratio
            return_data[2] = synth.fm_harmonic1;
            break;
        case '4': // oscillator 2 FM enable
            return_data[2] = synth.fm2_enable;
            break;
        case '5': // oscillator 2 FM modulation index
            return_data[2] = synth.fm_mod_index2;
            break;
        case '6': // oscillator 2 FM harmonic ratio
            return_data[2] = synth.fm_harmonic2;
            break;
        default:  // do nothing on invalid command

            break;
    }

    CDC_Transmit_FS(return_data, 3); // transmit return message

    if (sys.midi_tx_en == 1) { // send return message if enabled
        HAL_UART_Transmit(&huart2, return_data, 3, 1000);
    }

    return;
}
