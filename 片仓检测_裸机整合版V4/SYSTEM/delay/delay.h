#ifndef __DELAY_H
#define __DELAY_H

#include "sys.h"
extern uint32_t g_tick_count;

void Systick_Init(unsigned char clk);
void delay_us(unsigned int us);
void delay_ms(unsigned int ms);
void Delay_ns(unsigned int ns);
uint32_t GetTick(void);
#endif
