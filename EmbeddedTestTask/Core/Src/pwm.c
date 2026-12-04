//
// Created by vladyslav.kovalenko on 03-Dec-26.
//

#include "../Inc/pwm.h"

#include <stdbool.h>
#include <stdint.h>

#include "stm32f103xb.h"
#include "stm32f1xx_hal_tim.h"


bool Set_PWM(TIM_HandleTypeDef *htim, uint32_t channel, uint32_t value)
{
    if (htim != NULL && htim->Instance != NULL &&  value <= htim->Instance->ARR) {
        __HAL_TIM_SET_COMPARE(htim, channel, value);
        return true;
    }
    else
        return false;
}
