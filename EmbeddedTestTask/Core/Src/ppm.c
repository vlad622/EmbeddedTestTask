//
// Created by vladyslav.kovalenko on 01-Dec-26.
//

#include "../Inc/ppm.h"

#include <stdbool.h>
#include <stdint.h>

#include "debug_log.h"

#define PPM_MAX_CHANNELS 2
#define PPM_MIN_VALUE 900
#define PPM_MAX_VALUE 2100
#define PPM_LOW_VALUE 1000
#define PPM_HIGH_VALUE 2000

struct SignalData {
    bool Edge;
    uint16_t RisingValue;
    uint16_t FallingValue;
};

static volatile struct SignalData Signals[PPM_MAX_CHANNELS];
static volatile uint16_t RawPPMValues[PPM_MAX_CHANNELS] = {0, 0};

static void ChangeEdgeDetectionPolarity(TIM_HandleTypeDef *htim, uint16_t channel);

static uint16_t GetFilteredPPMValue(uint16_t timer_channel_index);

static void GetPPMValue(TIM_HandleTypeDef *htim, uint16_t timer_chanel);

static uint16_t ChannelToIndex(uint32_t channel);

/**
 * Set up listening for PPM signal.
 * @param htim Timer responsible for reading PPM.
 */
void PPM_Init(TIM_HandleTypeDef *htim) {
    for (uint16_t timer_chanel = 0; timer_chanel < PPM_MAX_CHANNELS; timer_chanel++) {
        Signals[timer_chanel].Edge = true;
        Signals[timer_chanel].RisingValue = 0;
        Signals[timer_chanel].FallingValue = 0;
    }

    HAL_TIM_IC_Start_IT(htim, TIM_CHANNEL_1);
    HAL_TIM_IC_Start_IT(htim, TIM_CHANNEL_2);
}

/**
 * @param channel from which PPM signal should be read from
 * @return PPM signal value in us
 */
uint16_t PPM_Read(const uint16_t channel) {
    if (channel < PPM_MAX_CHANNELS) {
        return GetFilteredPPMValue(channel);
    }

    return 0;
}

/**
 * Callback from timer read interruption
 * @param htim timer which caused interruption
 */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {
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

static uint16_t GetFilteredPPMValue(const uint16_t timer_channel_index) {
    if (timer_channel_index >= PPM_MAX_CHANNELS) {
        return 0;
    }

    uint16_t PPMValue = RawPPMValues[timer_channel_index];
    if (PPM_MIN_VALUE <= PPMValue && PPMValue <= PPM_MAX_VALUE) {
        if (PPMValue < PPM_LOW_VALUE) PPMValue = PPM_LOW_VALUE;
        if (PPMValue > PPM_HIGH_VALUE) PPMValue = PPM_HIGH_VALUE;

        return PPMValue;
    }

    return 0;
}

/**
 * Records time of captured rising signal and falling signal, calculates delta between them and stores as raw ppm value
 * @param htim Target timer
 * @param timer_chanel Target chanel where signal is captured
 */
void GetPPMValue(TIM_HandleTypeDef *htim, const uint16_t timer_chanel) {
    const uint16_t timer_channel_index = ChannelToIndex(timer_chanel);

    if (timer_channel_index >= PPM_MAX_CHANNELS) {
        return;
    }

    volatile struct SignalData *signal = &Signals[timer_channel_index];
    if (signal->Edge) {
        signal->RisingValue = HAL_TIM_ReadCapturedValue(htim, timer_chanel);
        signal->Edge = false;

        ChangeEdgeDetectionPolarity(htim, timer_chanel);
    } else {
        signal->FallingValue = HAL_TIM_ReadCapturedValue(htim, timer_chanel);
        signal->Edge = true;

        const uint16_t PPM = signal->FallingValue - signal->RisingValue;
        RawPPMValues[timer_channel_index] = PPM;

        ChangeEdgeDetectionPolarity(htim, timer_chanel);
    }
}

/**
 * Change edge detection from rising to falling or vice versa
 * @param htim target timer
 * @param channel where edge detection should be changed
 */
void ChangeEdgeDetectionPolarity(TIM_HandleTypeDef *htim, const uint16_t channel) {
    TIM_IC_InitTypeDef sConfigIC = {0};
    sConfigIC.ICSelection = TIM_ICSELECTION_DIRECTTI;
    sConfigIC.ICPrescaler = TIM_ICPSC_DIV1;
    sConfigIC.ICFilter = 0;
    sConfigIC.ICPolarity = Signals[ChannelToIndex(channel)].Edge ? TIM_ICPOLARITY_RISING : TIM_ICPOLARITY_FALLING;
    if (HAL_TIM_IC_ConfigChannel(htim, &sConfigIC, channel) != HAL_OK) {
        DebugLog_Printf("Config isn't set \n");
    }
}

/**
 * Convert timer channel id to index for array of PPM values
 */
uint16_t ChannelToIndex(const uint32_t channel) {
    switch (channel) {
        case TIM_CHANNEL_1: return 0;
        case TIM_CHANNEL_2: return 1;
        case TIM_CHANNEL_3: return 2;
        case TIM_CHANNEL_4: return 3;
        default: return 0;
    }
}
