/******************************************************************************
    �ļ���:   InquireDevMsg.c
    �汾 :   v1.0
    ����  :   ��ŵ�Ƽ� 
    �޸����ڣ�20290608
    �Ա������ӣ�https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"

_uStDevMsg StMasterDevMsg;                          //����������Ϣ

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

	transmit_message.tx_efid = 12345;											//��չIDʶ��
	transmit_message.tx_ff= CAN_FF_STANDARD;											//��չID����
	transmit_message.tx_ft = CAN_FT_DATA;												//����֡
	transmit_message.tx_dlen = FDCAN_DLC_BYTES_8;                      				 //���ݳ���
    transmit_message.fd_esi = 0;            
    transmit_message.fd_brs = 0;                  										//���������л�
    transmit_message.fd_flag= 0;                   										//CANFDģʽ
    memcpy(transmit_message.tx_data,u8TestTab,10);
	Can0TxInsQueue(transmit_message);
}


