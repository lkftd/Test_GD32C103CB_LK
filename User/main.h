/******************************************************************************
    �ļ���:   main.h
    �汾 :   v1.0
    ����  :   ��ŵ�Ƽ� 
    �޸����ڣ�20290608
    �Ա������ӣ�https://shop252056293.taobao.com/
******************************************************************************/
#ifndef _main_H_
#define _main_H_

#include "gd32c10x.h"
#include <stdio.h>
#include "systick.h"
#include "string.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "usart0.h"
#include "usart1.h"
#include "usart2.h"
#include "Timer.h"
#include "Timer_pro.h"
#include "systick.h"
#include "extern_device_control.h"
#include "KeyScan.h"
#include "CAN0.h"
#include "CAN0_Queue.h"
#include "ADC.h"
#include "Flash.h"
#include "CanRxTxTaskPro.h"
#include "InquireDevMsg.h"
#include "gd32c10x_fmc.h"
#include "SEGGER_RTT.h"
#include "WS2812B.h"

#define DF_TASK1_TIMER      1     //1ms
#define DF_TASK2_TIMER      5    //10ms
#define DF_TASK3_TIMER      10   //25ms
#define DF_TASK4_TIMER      25   //50ms
#define DF_TASK5_TIMER      50   //100ms
#define DF_TASK6_TIMER      100  //100ms

#define DF_Task_NUM   6

//  typedef struct {
//     // 串口参数
//     uint32_t baudrate;      // 波特率，�?115200
//     float stop_bits;      // 停�??位，1�?2
//     char parity[8];         // 校验位，�?"None"�?"Odd"�?"Even"
//     // CAN参数
//     char can_baudrate[8];   // CAN波特率，�?"1M"
//     char frame_type[8];     // 帧类型，�?"标准�?"�?"扩展�?"
//     uint32_t can_id;        // �?ID
// } CommConfig_t; 
 
extern uint8_t u8WaitIntoBootUpgradeFlag;
extern uint8_t u8Gu8TaskDelayTimeTab[DF_Task_NUM];                //��������ʱ�����?
extern uint8_t u8Gu8TaskDelayRunTab[DF_Task_NUM];








#define FDCAN_DLC_BYTES_0  0
#define FDCAN_DLC_BYTES_1  1
#define FDCAN_DLC_BYTES_2  2
#define FDCAN_DLC_BYTES_3  3
#define FDCAN_DLC_BYTES_4  4
#define FDCAN_DLC_BYTES_5  5
#define FDCAN_DLC_BYTES_6  6
#define FDCAN_DLC_BYTES_7  7
#define FDCAN_DLC_BYTES_8  8
#define FDCAN_DLC_BYTES_12 12
#define FDCAN_DLC_BYTES_16 16
#define FDCAN_DLC_BYTES_20 20
#define FDCAN_DLC_BYTES_24 24
#define FDCAN_DLC_BYTES_32 32
#define FDCAN_DLC_BYTES_48 48
#define FDCAN_DLC_BYTES_64 64



#define DF_UART0_COM 0x00
#define DF_UART1_COM 0x01
#define DF_UART2_COM 0x02

#endif

