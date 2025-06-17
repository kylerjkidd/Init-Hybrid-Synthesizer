/*
 ******************************************************************************
 * @file           : eeprom.c
 * @brief          : step sequencer functions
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

#include "tim.h"

#include "system.h"
#include "sequencer.h"

void Update_Sequencer_Tempo(){

    uint16_t timer_ccr_value;

    // calculate 16th note duration in milliseconds
    float sixteenth_note_ms = 15000.0f / sys.seq_tempo;

    // round to nearest integer since timer counts in 1ms steps
    timer_ccr_value = (uint16_t)(sixteenth_note_ms + 0.5f);

    // update CCR value for next interrupt
    //__HAL_TIM_SET_COMPARE(&htim7, TIM_CHANNEL_1, timer_ccr_value);

    // update ARR value for next interrupt
    __HAL_TIM_SET_AUTORELOAD(&htim7, timer_ccr_value);

    return;
}

void Sequencer_Control(){

    sys.seq_status ? Start_Sequencer_Counter() : Stop_Sequencer_Counter();

    sys.seq_index = 0;

    return;
}

void Start_Sequencer_Counter(){

    HAL_TIM_Base_Start_IT(&htim7); // start timer for sequencer

    return;
}

void Stop_Sequencer_Counter(){

    HAL_TIM_Base_Stop_IT(&htim7); // stop timer for sequencer

    __HAL_TIM_SET_COUNTER(&htim7, 0); // reset counter to zero

    return;
}
