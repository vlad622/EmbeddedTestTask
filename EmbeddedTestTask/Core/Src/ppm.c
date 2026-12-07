//
// Created by vladyslav.kovalenko on 01-Dec-26.
//

#include "../Inc/ppm.h"

#include <stdbool.h>
#include <stdint.h>

#include "debug_log.h"

#define PPM_MAX_CHANNELS 2
const uint16_t PPM_Channels[] = {TIM_CHANNEL_1, TIM_CHANNEL_2};
const uint16_t PPMMin = 900;
const uint16_t PPMMax = 2100;
const uint16_t PPMLow = 1000;
const uint16_t PPMHigh = 2000;

volatile bool Edges[PPM_MAX_CHANNELS];
volatile uint16_t RisingValues[PPM_MAX_CHANNELS];
volatile uint16_t FallingValues[PPM_MAX_CHANNELS];

volatile uint16_t PPMValues[PPM_MAX_CHANNELS];

void ChangeEdgeDetectionPolarity(TIM_HandleTypeDef *htim, uint16_t channel);
void GetPPMValue(TIM_HandleTypeDef *htim, uint16_t timer_chanel);
uint16_t ChannelToIndex(uint32_t channel);

void PPM_Init(TIM_HandleTypeDef *htim) {
    for (uint16_t timer_chanel = 0; timer_chanel < PPM_MAX_CHANNELS; timer_chanel++) {
        Edges[timer_chanel] = true;
        RisingValues[timer_chanel] = 0;
        FallingValues[timer_chanel] = 0;
    }

    if (HAL_TIM_IC_Start_IT(htim, TIM_CHANNEL_1)) {
        DebugLog_Printf("Timer 1 ok");
    }
    if (HAL_TIM_IC_Start_IT(htim, TIM_CHANNEL_2)) {
        DebugLog_Printf("Timer 2 ok");
    }
}

uint16_t PPM_Read(uint16_t chanel) {
    if (chanel < PPM_MAX_CHANNELS) {
        return PPMValues[chanel];
    } else {
        return 0;
    }
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {

    //DebugLog_Printf("Timer instance is TIM4 %d, channel 1: %d, channel 2: %d \n", htim->Instance == TIM4, htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1, htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2);
    if (htim->Instance != TIM4) {
         return;
    }

    if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {
        GetPPMValue(htim, TIM_CHANNEL_1);
    }
    if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2) {
        GetPPMValue(htim, TIM_CHANNEL_2);
    }
}

void GetPPMValue(TIM_HandleTypeDef *htim, uint16_t timer_chanel) {
    uint16_t timer_channel_index = ChannelToIndex(timer_chanel);
    if (timer_channel_index >= PPM_MAX_CHANNELS) {
        return;
    }

    if (Edges[timer_channel_index]) {
        RisingValues[timer_channel_index] = HAL_TIM_ReadCapturedValue(htim, timer_chanel) * 10;
        Edges[timer_channel_index] = false;
        //DebugLog_Printf("Polarity is: %d, channel is: %d, Rising value is: %d\n", Edge, timer_chanel, RisingValue);
        ChangeEdgeDetectionPolarity(htim, timer_chanel);
    } else {
        FallingValues[timer_channel_index] = HAL_TIM_ReadCapturedValue(htim, timer_chanel) * 10;
        Edges[timer_channel_index] = true;

        uint16_t PPM = FallingValues[timer_channel_index] - RisingValues[timer_channel_index];

        DebugLog_Printf("PPM %d \n", PPM);

        if (PPMMin < PPM && PPM < PPMMax) {
            if (PPM < PPMLow) PPM = PPMLow;
            if (PPM > PPMHigh) PPM = PPMHigh;

            DebugLog_Printf( "Channel: %d, PPM: %d: \n",timer_chanel, PPM);

            PPMValues[timer_channel_index] = PPM;
        }

        ChangeEdgeDetectionPolarity(htim, timer_chanel);
    }
}

void ChangeEdgeDetectionPolarity(TIM_HandleTypeDef *htim, uint16_t channel) {
    TIM_IC_InitTypeDef sConfigIC = {0};
    sConfigIC.ICSelection = TIM_ICSELECTION_DIRECTTI;
    sConfigIC.ICPrescaler = TIM_ICPSC_DIV1;
    sConfigIC.ICFilter = 0;
    sConfigIC.ICPolarity = Edges[ChannelToIndex(channel)] ? TIM_ICPOLARITY_RISING : TIM_ICPOLARITY_FALLING;
    if (HAL_TIM_IC_ConfigChannel(htim, &sConfigIC, channel) != HAL_OK)
    {
        DebugLog_Printf("Config isnt set \n");
    }

    //DebugLog_Printf("CR1 %d, CCER %d \n", htim->Instance->CR1, htim->Instance->CCER);
}

uint16_t ChannelToIndex(uint32_t channel)
{
    switch (channel)
    {
        case TIM_CHANNEL_1: return 0;
        case TIM_CHANNEL_2: return 1;
        case TIM_CHANNEL_3: return 2;
        case TIM_CHANNEL_4: return 3;
        default:
    }
}
