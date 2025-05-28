/******************************************************************************
    文件名:   CanRxTxTaskPro.h
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#ifndef _CanRxTxTaskPro_H
#define _CanRxTxTaskPro_H
#include "main.h"
uint16_t CalculateCRC16(uint8_t *data, uint16_t length);
void ProcessCanData(can_receive_message_struct *can_msg);
extern void CanRxTxMsgProTask(void);
extern uint8_t u8CanTxTimerFlag;
#endif
