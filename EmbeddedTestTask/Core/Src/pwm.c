//
// Created by vladyslav.kovalenko on 03-Dec-26.
//

#include "../Inc/pwm.h"

#include <stdbool.h>
#include <stdint.h>

#include "debug_log.h"
#include "stm32f103xb.h"
#include "stm32f1xx_hal_tim.h"


bool Set_PWM(TIM_HandleTypeDef *htim, uint32_t channel, uint32_t value)
{
    float corrected_value = (float)value / 100.0f * (float)htim->Instance->ARR;
    if (htim != NULL && htim->Instance != NULL) {
        __HAL_TIM_SET_COMPARE(htim, channel, value*10);
        //DebugLog_Printf(" Set_PWM: value is %f, ARR is %d\n", corrected_value, htim->Instance->ARR);
        return true;
    }
    else {
        //DebugLog_Printf(" Set_PWM: ARR IS %d\n", htim->Instance->ARR);
        return false;
    }

}
