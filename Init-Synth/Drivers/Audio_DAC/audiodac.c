/*
 ******************************************************************************
 * @file           : preset.c
 * @brief          : audio DAC functions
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

#include "audiodac.h"
#include "synth.h"

void DAC_Register_Write(uint8_t register_addr, uint8_t data) {

    uint8_t i2c_buf[2];

    i2c_buf[0] = data;

    HAL_I2C_Mem_Write(&hi2c3, DAC_ADDR, register_addr, I2C_MEMADD_SIZE_8BIT, i2c_buf, 1, 10);

    return;
}

uint8_t DAC_Register_Read(uint8_t register_addr) {

    uint8_t i2c_buf[2];

    HAL_I2C_Mem_Read(&hi2c3, DAC_ADDR, register_addr, I2C_MEMADD_SIZE_8BIT, i2c_buf, 1, 10);

    return i2c_buf[0];
}

void DAC_Register_Init() {

    DAC_Register_Write(DAC_REG_RESET, 0x80); // set system reset bit (device clears after reset)

    DAC_Register_Write(DAC_REG_VOL_L, 0x27); // left channel volume -6dB
    DAC_Register_Write(DAC_REG_VOL_R, 0x27); // right channel volume -6dB

    DAC_Register_Write(DAC_REG_ATTEN_L, 0x3E); // left channel digital attenuator -1dB
    DAC_Register_Write(DAC_REG_ATTEN_R, 0x3E); // right channel digital attenuator -1dB

    DAC_Register_Write(DAC_REG_DEMP_DGC, 0x01); // de-emphasis filter off, DAC format I2S, no digital gain, over sampling enabled

    DAC_Register_Write(DAC_REG_DAC_PWR, 0xE0); // power on bias circuitry and left/right DAC and filter

    DAC_Register_Write(DAC_REG_SAMPLE_RATE, 0x21); // sample rate set to 32kHz, zero cross detection enable

    //DAC_Register_Write(DAC_REG_SAMPLE_RATE, 0x01); // zero cross detection enable

    DAC_Register_Write(DAC_REG_HPA_DETECT, 0x03); // analog left/right mixer power on

    DAC_Register_Write(DAC_REG_ANALOG_MIX_SW, 0x11); // analog mixer close switch 2 and 5

    DAC_Register_Write(DAC_REG_DAC_PWR, 0xEC); // enable headphone amplifier

    DAC_Register_Write(DAC_REG_ANALOG_CONFIG, 0x01); // VCOM power up

    DAC_Register_Write(DAC_REG_ANALOG_GAIN, 0x30); // power up analog front end

    return;
}

void DAC_Channel_Level(int ch_select, int ch_level) {

    uint8_t register_addr;

    register_addr = ch_select ? DAC_REG_VOL_R : DAC_REG_VOL_L;

    DAC_Register_Write(register_addr, ch_level);

    return;
}

void DAC_Channel_Mute(int ch_select, int ch_mute) {

    uint8_t register_addr;
    uint8_t ch_level;

    register_addr = ch_select ? DAC_REG_VOL_R : DAC_REG_VOL_L;

    // soft-mute channel if mute bit is set, else set volume level to system setting
    ch_level = ch_mute ? 0x40 : (ch_select ? synth.volume_osc2 : synth.volume_osc1);

    DAC_Register_Write(register_addr, ch_level);

    return;
}

void DAC_Shutdown() {

    DAC_Register_Write(DAC_REG_ATTEN_L, 0x7F); // left channel soft mute enable
    DAC_Register_Write(DAC_REG_ATTEN_R, 0x7F); // right channel soft mute enable

    DAC_Register_Write(DAC_REG_ANALOG_MIX_SW, 0x11); // analog mixer close switch 2 and 5

    DAC_Register_Write(DAC_REG_DAC_PWR, 0xEC); // power on bias circuitry and headphone amplifier

    DAC_Register_Write(DAC_REG_ANALOG_GAIN_EN, 0x00); // power down analog front end

    DAC_Register_Write(DAC_REG_MIC_BOOST, 0x00); // set PG1 and PG2 to 0dB gain

    DAC_Register_Write(DAC_REG_ANALOG_CONFIG, 0x00); // VCOM power down

    HAL_Delay(750); // allow time for VCOM to reach ground level

    DAC_Register_Write(DAC_REG_DAC_PWR, 0xE0); // power down headphone and speaker amplifier

    DAC_Register_Write(DAC_REG_ANALOG_MIXER, 0x00); // analog mixer power down

    DAC_Register_Write(DAC_REG_DAC_PWR, 0x00); // power down DAC and analog bias

    return;
}
