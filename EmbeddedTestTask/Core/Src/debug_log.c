#include "debug_log.h"

#include "stm32f1xx_hal.h"
#include <stdio.h>

#define DEBUG_LOG_SWO_BAUD 2000000U
#define DEBUG_LOG_BUFFER_SIZE 192U
#define DEBUG_LOG_WAIT_LIMIT 10000U

static uint8_t debugLogReady;

void DebugLog_Init(void)
{
  GPIO_InitTypeDef gpio = {0};

  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* JTAG is disabled and SWD retained in HAL_MspInit; PB3 can now carry SWO. */
  gpio.Pin = GPIO_PIN_3;
  gpio.Mode = GPIO_MODE_AF_PP;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &gpio);

  DBGMCU->CR = (DBGMCU->CR & ~DBGMCU_CR_TRACE_MODE) | DBGMCU_CR_TRACE_IOEN;
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

  ITM->LAR = 0xC5ACCE55UL;
  ITM->TCR = 0U;
  ITM->TER = 1U;
  TPI->SPPR = 2U; /* NRZ / UART-style SWO encoding */
  TPI->ACPR = (SystemCoreClock / DEBUG_LOG_SWO_BAUD) - 1U;
  TPI->FFCR = 0x00000100UL;
  ITM->TCR = ITM_TCR_ITMENA_Msk | ITM_TCR_SWOENA_Msk | (1UL << ITM_TCR_TraceBusID_Pos);

  debugLogReady = 1U;
}

static void writeTrace(const char *text)
{
  if (!debugLogReady || ((ITM->TCR & ITM_TCR_ITMENA_Msk) == 0U) || ((ITM->TER & 1U) == 0U))
  {
    return;
  }

  while (*text != '\0')
  {
    uint32_t wait = DEBUG_LOG_WAIT_LIMIT;
    while ((ITM->PORT[0U].u32 == 0U) && (wait > 0U))
    {
      --wait;
    }
    if (wait == 0U)
    {
      return; /* Drop the rest of a log line rather than stalling the application. */
    }
    ITM->PORT[0U].u8 = (uint8_t)*text++;
  }
}

void DebugLog_Printf(const char *format, ...)
{
  char buffer[DEBUG_LOG_BUFFER_SIZE];
  va_list args;
  va_start(args, format);
  int length = vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);

  if (length < 0)
  {
    return;
  }

  buffer[sizeof(buffer) - 1U] = '\0';
  writeTrace(buffer);
}
