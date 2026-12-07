//
// Created by vladyslav.kovalenko on 03-Dec-26.
//

#ifndef PROJECT_PWM_H
#define PROJECT_PWM_H
#include <stdbool.h>
#include <stdint.h>

#include "stm32f1xx_hal.h"

void PWM_Init(TIM_HandleTypeDef *htim);
bool Set_PWM(uint32_t channel, uint32_t pulse);

#endif //PROJECT_PWM_H
