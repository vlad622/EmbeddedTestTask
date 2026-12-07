//
// Created by vladyslav.kovalenko on 03-Dec-26.
//

#include "../Inc/pwm.h"
#include <stdbool.h>
#include <stdint.h>
#include "math.h"
#include "stm32f103xb.h"
#include "stm32f1xx_hal_tim.h"

static TIM_HandleTypeDef *PWM_Timer;

void PWM_Init(TIM_HandleTypeDef *htim) {
    if (htim == NULL || htim->Instance == NULL) return;

    PWM_Timer = htim;

    HAL_TIM_PWM_Start(PWM_Timer, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(PWM_Timer, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(PWM_Timer, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(PWM_Timer, TIM_CHANNEL_4);
}

static void Clamp(uint32_t *pulse) {
    if (*pulse > 1000 ) {
        *pulse = 1000;
    } else if (*pulse < 0 ) {
        *pulse = 0;
    }
}

/**
 *
 * @param htim PWM timer
 * @param channel 1-4 PWM channels
 * @param pulse value from 0 to 1000
 * @return true if timer not null and pulse can be assigned
 */
bool Set_PWM(uint32_t channel, uint32_t pulse)
{
    if (PWM_Timer == NULL || PWM_Timer->Instance == NULL) return false;

    Clamp(&pulse);
    __HAL_TIM_SET_COMPARE(PWM_Timer, channel, pulse);

    return true;
}
