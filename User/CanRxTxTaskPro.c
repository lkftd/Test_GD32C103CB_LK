/******************************************************************************
    文件名:   CanRxTxTaskPro.c
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"
uint8_t u8CanTxTimerFlag = 0;
//-----------------------------------------------------------
//Description    : CAN收发处理任务
//Input          : None
//Output         : None
//Author         : C7
//Note(s)        : None
//-----------------------------------------------------------
void CanRxTxMsgProTask(void)
{
    can_receive_message_struct can_receive_message;
    can_trasnmit_message_struct transmit_message;
    if(E_QUEUE_NULL != Can0RxFlagQueue())				    //获取当前队列状态
    {
        can_receive_message = GetCan0RxQueueMsg();		    //从队列中获取数
        Can0RxDelQueue();								    //获取完数据，删除	

		transmit_message.tx_efid = can_receive_message.rx_efid;
		transmit_message.fd_brs = can_receive_message.fd_brs;
		transmit_message.fd_esi = can_receive_message.fd_esi;
		transmit_message.fd_flag = can_receive_message.fd_flag;
		transmit_message.tx_dlen = can_receive_message.rx_dlen;
		transmit_message.tx_ff = can_receive_message.rx_ff;
		transmit_message.tx_ft = can_receive_message.rx_ft;
		transmit_message.tx_sfid = can_receive_message.rx_sfid;
		memcpy(transmit_message.tx_data, can_receive_message.rx_data, transmit_message.tx_dlen); 
        Can0TxInsQueue(transmit_message);
    }
	
	
    
    if(u8CanTxTimerFlag == 1)
    {
        u8CanTxTimerFlag = 0;
        if(E_QUEUE_NULL != Can0TxFlagQueue())				//获取当前队列状态
        {
            transmit_message = GetCan0TxQueueMsg();		    //从队列中获取数
            Can0TxDelQueue();								//获取完数据，删除
			can_message_transmit(CAN0, &transmit_message);
        }
		
    }    
}
