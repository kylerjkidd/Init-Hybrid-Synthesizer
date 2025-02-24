/*
 ******************************************************************************
 * @file           : preset.c
 * @brief          : synthesizer preset functions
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

#include "usbd_cdc_if.h"
#include "stdint.h"
#include "string.h"
#include "usart.h"

#include "eeprom.h"
#include "preset.h"
#include "system.h"
#include "synth.h"

int Synth_Settings_Readback() {

    int error_check = 1;
    const uint8_t sync_byte = 0x55;
    const uint16_t data_length = sizeof(Synth) + 2;  // +2 for velocity_en and checksum byte

    // create buffer with space for sync byte, length (2 bytes), data, and checksum
    uint8_t return_data[data_length + 3];  // +3 for sync byte and 2 length bytes
    int offset = 0;

    // add sync byte
    return_data[offset++] = sync_byte;

    // add length (16-bit, big endian)
    return_data[offset++] = (data_length >> 8) & 0xFF;
    return_data[offset++] = data_length & 0xFF;

    // copy synth parameters into buffer
    memcpy(return_data + offset, &synth, sizeof(Synth));
    offset += sizeof(Synth);

    // copy system velocity enable setting
    return_data[offset++] = sys.velocity_enable;

    // calculate and add checksum
    return_data[offset] = XOR_Checksum(return_data + 3, data_length - 1);  // skip sync and length bytes

    error_check = CDC_Transmit_FS(return_data, data_length + 3); // transmit current preset values

    if (sys.midi_tx_en == 1) { // send return message if enabled
        error_check = HAL_UART_Transmit(&huart2, return_data, data_length + 3, 1000);
    }

    return error_check;
}

int Preset_Init(int preset_slot) {

	int error_check = 1;
	uint8_t page_buf[8];
    uint8_t checksum;

	// default parameter array
	uint8_t init_preset[48] = {
	    VCA_MOD_SOURCE_DEFAULT,
	    VCA_BYPASS_DEFAULT,
	    VCF_MOD_SOURCE_DEFAULT,
	    FM1_ENABLE_DEFAULT,
	    FM2_ENABLE_DEFAULT,
	    ENV_INVERT_MODE_DEFAULT,
	    ENV_LOOP_MODE_DEFAULT,
	    LFO_WAVEFORM_DEFAULT,
	    OSCILLATOR1_DEFAULT,
	    OSCILLATOR2_DEFAULT,
	    NOTE_OFFSET1_DEFAULT,
	    NOTE_OFFSET2_DEFAULT,
	    DETUNE_OSC1_DEFAULT,
	    DETUNE_OSC2_DEFAULT,
	    PHI_OSC1_DEFAULT,
	    PHI_OSC2_DEFAULT,
	    FM_MOD_INDEX1_DEFAULT,
	    FM_MOD_INDEX2_DEFAULT,
	    FM_HARMONIC1_DEFAULT,
	    FM_HARMONIC2_DEFAULT,
	    DUTY_CYCLE1_DEFAULT,
	    DUTY_CYCLE2_DEFAULT,
	    VOLUME_OSC1_DEFAULT,
	    VOLUME_OSC2_DEFAULT,
	    DAC_MIXER_LEVEL_DEFAULT,
	    FILTER_OUT_LEVEL_DEFAULT,
	    VCF_CV_EN_DEFAULT,
	    VCF_CV_SEL_DEFAULT,
	    VCF_CV_INTENSITY_DEFAULT,
	    VCF_CUTOFF_DEFAULT,
	    VCF_RESONANCE_DEFAULT,
	    LFO_OUTPUT_EN_DEFAULT,
	    LFO_OUTPUT_WAVEFORM_DEFAULT,
	    LFO_FREQUENCY_DEFAULT,
	    VCA_CV_EN_DEFAULT,
	    VCA_CV_SEL_DEFAULT,
	    VCA_OUTPUT_EN_DEFAULT,
	    VCA_OUTPUT_SEL_DEFAULT,
	    VCA_CV_INTENSITY_DEFAULT,
	    VCA_OFFSET_DEFAULT,
	    ENV_EN_DEFAULT,
	    ENV_LOOP_DEFAULT,
	    ENV_INVERT_DEFAULT,
	    ENV_ATTACK_RATE_DEFAULT,
	    ENV_RELEASE_RATE_DEFAULT,
	    ENV_DECAY_RATE_DEFAULT,
	    MIDI_TX_EN_DEFAULT,
	    VELOCITY_EN_DEFAULT
	};

	init_preset[47] = 0; // clear out checksum position before calculation

    checksum = XOR_Checksum(init_preset, 47);
    init_preset[47] = checksum;

    // store checksum byte
    error_check = EEPROM_Write_Byte(PRESET_BLOCK, preset_slot, &checksum);

	for(int page = 0; page < 6; page++){

		memcpy(page_buf, &init_preset[8 * page], 8); // copy one page of data from buffer
		error_check = EEPROM_Write_Page(PRESET_BLOCK, PAGE_OFFSET + (preset_slot * 6) + page, page_buf);

		if(error_check != 0){
			return 1;
		}

	}

	// read checksum for EEPROM slot used and verify output
	if(checksum == Readback_Checksum(PRESET_BLOCK, preset_slot)){
		error_check = 0;
	}

    return error_check;
}

int Preset_Clear() {

	for(int i = 0; i < 5; i++){

		if(Preset_Init(i) != 0){
			return 1;
		}

	}

	return 0;
}

// load the values into their destination peripherals
void Preset_Load() {

	Mixer_Digital_Pot_Control();

	Filter_Mod_Source_Control();
	Filter_Digital_Pot_Control();

	LFO_Output_Control();
	LFO_Digital_Pot_Control();

	VCA_Mod_Source_Control();
	VCA_Bypass_Switch_Control();
	VCA_Digital_Pot_Control();

	Envelope_Mode_Control();
	Envelope_Digital_Pot_Control();

	return;
}

int Preset_Write(int preset_slot) {

	int error_check = 1;
	uint8_t page_buf[8];
	uint8_t preset_buf[48];
    uint8_t checksum;

	// copy synth parameters into buffer
    memcpy(preset_buf, &synth, sizeof(Synth));

    // copy system velocity enable setting
    preset_buf[46] = sys.velocity_enable;
    preset_buf[47] = 0; // clear out checksum position before calculation

    checksum = XOR_Checksum(preset_buf, 47);
    preset_buf[47] = checksum;

    // store checksum byte
    error_check = EEPROM_Write_Byte(PRESET_BLOCK, preset_slot, &checksum);

	for(int page = 0; page < 6; page++){

		memcpy(page_buf, &preset_buf[8 * page], 8); // copy one page of data from buffer
		error_check = EEPROM_Write_Page(PRESET_BLOCK, PAGE_OFFSET + (preset_slot * 6) + page, page_buf);

		if(error_check != 0){
			return 1;
		}

	}

	// read checksum for EEPROM slot used and verify output
	if(checksum == Readback_Checksum(PRESET_BLOCK, preset_slot)){
		error_check = 0;
	}

    return error_check;
}

int Preset_Read(int preset_slot) {

    uint8_t page_buf[8];
    uint8_t preset_buf[48];
    uint8_t checksum;

    // readback stored checksum
    if(EEPROM_Read_Byte(PRESET_BLOCK, preset_slot, &checksum) != 0){
    	return 1;
    }

    // read all pages back into the buffer
    for (int page = 0; page < 6; page++) {

        if (EEPROM_Read_Page(PRESET_BLOCK, PAGE_OFFSET + (preset_slot * 6) + page, page_buf) != 0) {
            return 1; // error during EEPROM read
        }

        memcpy(&preset_buf[8 * page], page_buf, 8); // copy page data into buffer
    }

    // validate the checksum
    if (checksum != XOR_Checksum(preset_buf, 47)) {
        return 1; // checksum mismatch
    }

    // copy buffer data into synth parameters and system structures
    memcpy(&synth, preset_buf, sizeof(Synth));

    // copy system velocity enable setting
    sys.velocity_enable = preset_buf[46];

    return 0;
}


uint8_t XOR_Checksum(uint8_t *data, int length) {

    uint8_t checksum = 0x00;

    for (int i = 0; i < length; i++) {
        checksum ^= data[i]; // XOR each byte
    }

    return checksum;
}
