#include "SysTick.h"

static __IO uint32_t uwTick = 0;

void SysTick_Init(void)
{
    if (SysTick_Config(SystemCoreClock / 1000))
    {
        while (1);
    }
}

uint32_t millis(void)
{
    return uwTick;
}

