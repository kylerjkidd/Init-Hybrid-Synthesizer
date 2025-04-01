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

void Sequencer_Control(){

    sys.seq_status ? Start_Sequencer_Counter() : Stop_Sequencer_Counter();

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
