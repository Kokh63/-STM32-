
// SysTick.h
#ifndef __SYSTIC_H
#define __SYSTIC_H

#include "stm32f10x.h"

void SysTick_Init(void);
uint32_t millis(void);
void delay_ms_nonblock(uint32_t ms);   // 如果需要非阻塞延时，可用此函数（但建议改用状态机）

#endif

