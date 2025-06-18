/******************************************************************************
    文件名:   Timer.h
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#ifndef _TIMER_H_
#define _TIMER_H_
#include "main.h"
extern void TIM1_Init(uint16_t u16Arr,uint16_t u16Psc);
extern void TIM3_Init(uint16_t u16Arr,uint16_t u16Psc);
 void Timer_1000ms_pro(void);
 void Timer_1ms_pro(void);
extern uint32_t get_system_tick(void);
#endif

