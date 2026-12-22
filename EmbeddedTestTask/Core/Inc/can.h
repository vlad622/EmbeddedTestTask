//
// Created by vladyslav.kovalenko on 21-Dec-26.
//

#ifndef PROJECT_CAN_H
#define PROJECT_CAN_H
#include <stdbool.h>
#include <stdint.h>

#ifdef DEBUG_LOG_ENABLED
extern volatile uint32_t CanRXTick;
#endif

bool CanGetMessage(uint8_t *message);
#endif //PROJECT_CAN_H
