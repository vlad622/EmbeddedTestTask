#include <stdint.h>

#include "debug_log.h"
#include "stm32f1xx_hal.h"

static CAN_RxHeaderTypeDef RxHeaderFIFO0; /* Header containing the information of the received frame */
static uint8_t RxDataFIFO0[8]; /* Buffer of the received data */

/* CAN callback of FIF00. It will be called each time FIF00 receives a frame.
  As a filter has been set to receive only Standard Id frames on FIFO0, This callback
  will be called only when the Standard ID frame is received */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *CanHandle)
{
    DebugLog_Printf("CAN Rx callback \n");
    /* Get RX message from FIFO0 and fill the data on the related FIFO0 user declared header
       (RxHeaderFIFO0) and table (RxDataFIFO0) */
    if (HAL_CAN_GetRxMessage(CanHandle, CAN_RX_FIFO0, &RxHeaderFIFO0, RxDataFIFO0) != HAL_OK)
    {
        DebugLog_Printf("CAN Rx error \n");
    }
    else
    {
        DebugLog_Printf("Message Received \n");
    }
    if ((RxHeaderFIFO0.StdId & 0x100) == 0x100) {
        DebugLog_Printf("ID correct \n");
        for (int i = 0; i < 8; i++)
            DebugLog_Printf("%d \n", i);
    }
}
