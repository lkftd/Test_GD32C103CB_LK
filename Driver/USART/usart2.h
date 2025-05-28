/******************************************************************************
    文件名:   uart3.c
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#ifndef _USART2_H
#define _USART2_H
#include "main.h"
#define DF_UART2_BAUD_RARE   115200                   //串口3波特率
#define DF_UART2_REC_BUF_LEN 100                     //串口3收发缓冲区长度
void Uart2Init(uint32_t baud);
void Uart2DMASendFunction(uint8_t *u8buf, uint16_t u16Len);
extern uint8_t u8Uart2SendOverTimeCount;          //发送超时计
#endif 
