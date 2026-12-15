//
// Created by vladyslav.kovalenko on 01-Dec-26.
//

#ifndef PROJECT_PPM_H
#define PROJECT_PPM_H
#include <stdint.h>

#include "stm32f1xx_hal.h"

void PPM_Init(TIM_HandleTypeDef *htim);
uint16_t PPM_Read(uint16_t channel);

#endif //PROJECT_PPM_H
