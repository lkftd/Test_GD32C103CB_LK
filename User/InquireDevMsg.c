/******************************************************************************
    文件名:   InquireDevMsg.c
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"

_uStDevMsg StMasterDevMsg;                          //定义主机信息

/*****************************************************************
//Description    : 
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
******************************************************************/
void CanTestMsg(void)
{
	uint8_t u8TestTab[64] = {0,1,2,3,4,5,6,7};
      can_trasnmit_message_struct transmit_message;

	transmit_message.tx_efid = 12345;											//拓展ID识符
	transmit_message.tx_ff= CAN_FF_EXTENDED;											//拓展ID类型
	transmit_message.tx_ft = CAN_FT_DATA;												//数据帧
	transmit_message.tx_dlen = FDCAN_DLC_BYTES_64;                      				 //数据长度
    transmit_message.fd_esi = 0;            
    transmit_message.fd_brs = 1;                  										//开启速率切换
    transmit_message.fd_flag= 1;                   										//CANFD模式
    memcpy(transmit_message.tx_data,u8TestTab,10);
	Can0TxInsQueue(transmit_message);
}


