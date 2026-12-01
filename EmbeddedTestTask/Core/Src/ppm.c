//
// Created by vladyslav.kovalenko on 01-Dec-26.
//

#include "../Inc/ppm.h"

#include <stdint.h>

#include "stm32f1xx_hal.h"

#define PPM_MAX_CHANNELS 8
#define PPM_SYNC_US 3000

volatile uint16_t PPMChannels[] = {PPM_MAX_CHANNELS};
volatile uint8_t CurrentPPMIdex = 0;
volatile uint16_t PPMValue_Prev, PPMValue;

uint16_t PPM_Read(uint16_t chanel) {
    if (chanel < PPM_MAX_CHANNELS) {
        return PPMChannels[chanel];
    } else {
        return 0;
    }
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance != TIM4 || htim->Channel != HAL_TIM_ACTIVE_CHANNEL_1 ) {
        return;
    }

    PPMValue_Prev = PPMValue;
    PPMValue = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
    volatile uint16_t PPM = (PPMValue >= PPMValue_Prev)
                                ? (PPMValue - PPMValue_Prev)
                                : (UINT16_MAX - PPMValue_Prev + PPMValue);

    if (PPM < 3000) { // it was before 10000
        PPMChannels[CurrentPPMIdex] = PPM;
        CurrentPPMIdex++;
        if (CurrentPPMIdex > 7) {
            CurrentPPMIdex = 0;
        }
    }
    else {
        CurrentPPMIdex = 0;
    }
}
