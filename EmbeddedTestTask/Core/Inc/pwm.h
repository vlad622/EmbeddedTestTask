//
// Created by vladyslav.kovalenko on 03-Dec-26.
//

#ifndef PROJECT_PWM_H
#define PROJECT_PWM_H
#include <stdbool.h>
#include <stdint.h>

#include "stm32f1xx_hal.h"

bool Set_PWM(TIM_HandleTypeDef *htim, uint32_t channel, uint32_t value);

#endif //PROJECT_PWM_H
