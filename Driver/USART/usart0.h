/******************************************************************************
    文件名:   uart1.h
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#ifndef _USART0_H
#define _USART0_H
#include "main.h"
#define DF_UART0_BAUD_RARE   115200                  //串口1波特率
#define DF_UART0_REC_BUF_LEN 1100                     //串口1收发缓冲区长度
void Uart0Init(uint32_t u32bound);
extern void Uart0DMASendFunction(uint8_t *u8buf, uint16_t u16Len);
extern uint8_t  u8Uart0SendFinishFlag;
extern uint8_t  u8Uart0SendOverTimeCount;          //发送超时计时
extern void UART_DelaySus(int delayTimeUs);
#endif 
