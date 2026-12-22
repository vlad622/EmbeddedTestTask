#include <stdbool.h>
#include <stdint.h>

#include "debug_log.h"
#include "stm32f1xx_hal.h"

#define CAN_MESSAGE_ID 0x100

volatile uint32_t CanRXTick = 0;

static volatile bool NewMessageAvailable;
static volatile uint8_t ReceivedData[8];

static CAN_RxHeaderTypeDef RxHeaderFIFO0;

/* CAN callback of FIF00. It will be called each time FIF00 receives a frame.
  As a filter has been set to receive only Standard Id frames on FIFO0,*/
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *CanHandle)
{
    static uint8_t data[8];

    if (HAL_CAN_GetRxMessage(CanHandle, CAN_RX_FIFO0, &RxHeaderFIFO0, data) != HAL_OK)
    {
#ifdef DEBUG_LOG_ENABLED
        DebugLog_Printf("CAN Rx error \n");
#endif
    }

    if (RxHeaderFIFO0.IDE == CAN_ID_STD &&
        RxHeaderFIFO0.RTR == CAN_RTR_DATA &&
        RxHeaderFIFO0.StdId == CAN_MESSAGE_ID &&
        RxHeaderFIFO0.DLC == 1){

        for (int i = 0; i < 8; i++) {
            ReceivedData[i] = data[i];
        }

        CanRXTick = HAL_GetTick();
        NewMessageAvailable = true;
    }
}

bool CanGetMessage(uint8_t *message)
{
    if (NewMessageAvailable) {
        *message = ReceivedData[0];
        NewMessageAvailable = false;
        return true;
    }

    return false;
}
