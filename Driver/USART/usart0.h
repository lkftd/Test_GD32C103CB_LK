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
 typedef struct {
    // 串口参数
    uint32_t baudrate;      // 波特率，如115200
    float stop_bits;      // 停止位，1或2
    char parity[8];         // 校验位，如"None"、"Odd"、"Even"
    // CAN参数
    char can_baudrate[8];   // CAN波特率，如"1M"
    char frame_type[8];     // 帧类型，如"标准帧"、"扩展帧"
    uint32_t can_id;        // 帧ID
    uint32_t filter_id;  //CAM的滤波ID
} CommConfig_t; 
//void Uart0Init(uint32_t baud);
void Uart0Init(uint32_t baud, const CommConfig_t* cfg);
void Uart0DMASendFunction(uint8_t *u8buf, uint16_t u16Len);
extern uint8_t  u8Uart1SendFinishFlag;
extern uint8_t  u8Uart0SendOverTimeCount;          //���ͳ�ʱ��
#endif 
