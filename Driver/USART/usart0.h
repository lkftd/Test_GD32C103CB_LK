/******************************************************************************
    �ļ���:   uart2.c
    �汾 :   v1.0
    ����  :   ��ŵ�Ƽ� 
    �޸����ڣ�20290608
    �Ա������ӣ�https://shop252056293.taobao.com/
******************************************************************************/
#ifndef _USART0_H
#define _USART0_H
#include "main.h"
#define DF_UART0_BAUD_RARE   115200                  //����2������
#define DF_UART0_REC_BUF_LEN 1048                     //����2�շ�����������
void Uart0Init(uint32_t baud);
void Uart0DMASendFunction(uint8_t *u8buf, uint16_t u16Len);
extern uint8_t  u8Uart1SendFinishFlag;
extern uint8_t  u8Uart0SendOverTimeCount;          //���ͳ�ʱ��
#endif 
