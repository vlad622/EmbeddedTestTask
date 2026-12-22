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
#define INACTIVITY_THRESHOLD 100

struct CurrentSignalData {
    bool Edge;
    uint16_t RisingValue;
    uint16_t FallingValue;
};

struct CapturedSignalData {
    int8_t IsValid; // -1 not defined, 0 invalid, 1 valid
    uint16_t PPMValue;
    uint32_t FinishedSignalTick;
};

static volatile struct CurrentSignalData ProcessingSignals[PPM_MAX_CHANNELS];
static volatile struct CapturedSignalData CapturedSignals[PPM_MAX_CHANNELS];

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
        ProcessingSignals[timer_chanel].Edge = true;
        ProcessingSignals[timer_chanel].RisingValue = 0;
        ProcessingSignals[timer_chanel].FallingValue = 0;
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

/**
 * @param timer_channel_index Target timer
 * @return Correct PPM value or 0 in case of incorrect PPM signal
 */
static uint16_t GetFilteredPPMValue(const uint16_t timer_channel_index) {
    if (timer_channel_index >= PPM_MAX_CHANNELS) {
        return 0;
    }

    volatile struct CapturedSignalData *signal = &CapturedSignals[timer_channel_index];
    if (signal->IsValid == 0 || HAL_GetTick() - signal->FinishedSignalTick >= INACTIVITY_THRESHOLD) {
        signal->PPMValue = 0;
        return 0;
    }

    uint16_t PPMValue = CapturedSignals[timer_channel_index].PPMValue;
    if (PPM_MIN_VALUE <= PPMValue && PPMValue <= PPM_MAX_VALUE) {
        if (PPMValue < PPM_LOW_VALUE) PPMValue = PPM_LOW_VALUE;
        if (PPMValue > PPM_HIGH_VALUE) PPMValue = PPM_HIGH_VALUE;

        signal->IsValid = 1;
        return PPMValue;
    }

    signal->IsValid = 0;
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

    volatile struct CurrentSignalData *processing_signal = &ProcessingSignals[timer_channel_index];
    if (processing_signal->Edge) {
        processing_signal->RisingValue = HAL_TIM_ReadCapturedValue(htim, timer_chanel);
        processing_signal->Edge = false;

        ChangeEdgeDetectionPolarity(htim, timer_chanel);
    } else {
        processing_signal->FallingValue = HAL_TIM_ReadCapturedValue(htim, timer_chanel);
        processing_signal->Edge = true;

        const uint16_t PPM = processing_signal->FallingValue - processing_signal->RisingValue;
        volatile struct CapturedSignalData *captured_signal = &CapturedSignals[timer_channel_index];
        captured_signal->FinishedSignalTick = HAL_GetTick();
        captured_signal->PPMValue = PPM;
        captured_signal->IsValid = -1;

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
    sConfigIC.ICPolarity = ProcessingSignals[ChannelToIndex(channel)].Edge ? TIM_ICPOLARITY_RISING : TIM_ICPOLARITY_FALLING;
    if (HAL_TIM_IC_ConfigChannel(htim, &sConfigIC, channel) != HAL_OK) {
#ifdef DEBUG_LOG_ENABLED
        DebugLog_Printf("Config isn't set \n");
#endif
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
