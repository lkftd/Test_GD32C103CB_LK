/******************************************************************************
    文件名:   uart1.h
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#ifndef _USART1_H
#define _USART1_H
#include "main.h"
#define DF_UART1_BAUD_RARE   115200                  //串口1波特率
#define DF_UART1_REC_BUF_LEN 1100                     //串口1收发缓冲区长度
void Uart1Init(uint32_t u32bound);
void Uart1DMASendFunction(uint8_t *u8buf, uint16_t u16Len);
//extern uint8_t  u8Uart1SendFinishFlag;
extern uint8_t  u8Uart1SendOverTimeCount;          //发送超时计时
//extern void UART_DelaySus(int delayTimeUs);
#endif 
