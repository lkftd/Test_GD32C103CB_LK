/******************************************************************************
    �ļ���:   CanRxTxTaskPro.c
    �汾 :   v1.0
    ����  :   ��ŵ�Ƽ� 
    �޸����ڣ�20290608
    �Ա������ӣ�https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"
uint8_t u8CanTxTimerFlag = 0;

// 在CanRxTxTaskPro.c中添加相关定义
#define CAN_STD_DATA_LEN    8    // 标准CAN数据长度
#define CANFD_DATA_LEN      63   // CANFD数据长度
#define SEGMENT_FLAG_BIT    7    // 分段标记位
#define SEGMENT_TYPE_BITS   5    // 分段类型起始位
#define SEGMENT_COUNT_BITS  0    // 分段计数器起始位

// 分段类型定义
#define SEGMENT_TYPE_FIRST  0x00  // 第一段
#define SEGMENT_TYPE_MIDDLE 0x01  // 中间段
#define SEGMENT_TYPE_LAST   0x02  // 最后一段
#define SEGMENT_TYPE_SINGLE 0x03  // 单独报文

// 定义接收缓冲区
#define MAX_RECEIVE_LEN     256   // 最大接收长度
static uint8_t u8ReceiveBuffer[MAX_RECEIVE_LEN];  // 接收缓冲区
static uint16_t u16ReceiveIndex = 1;              // 接收索引
static uint8_t u8LastSegmentCount = 0;            // 上一段的分段计数
static uint8_t u8ExpectSegmentCount = 1;          // 期望的分段计数

// CRC16计算函数
uint16_t CalculateCRC16(uint8_t *data, uint16_t length)
{
    uint16_t crc = 0xFFFF;
    uint16_t i, j;
    
    for(i = 0; i < length; i++)
    {
        crc ^= data[i];
        for(j = 0; j < 8; j++)
        {
            if(crc & 0x0001)
            {
                crc = (crc >> 1) ^ 0xA001;
            }
            else
            {
                crc = crc >> 1;
            }
        }
    }
    return crc;
}

// 处理接收到的CAN数据
void ProcessCanData(can_receive_message_struct *can_msg)
{
    uint8_t segment_flag = (can_msg->rx_data[0] >> SEGMENT_FLAG_BIT) & 0x01;
    uint8_t segment_type = (can_msg->rx_data[0] >> SEGMENT_TYPE_BITS) & 0x03;
    uint8_t segment_count = can_msg->rx_data[0] & 0x1F;
    uint8_t data_len = can_msg->rx_dlen - 1;  // 减去分段信息字节
    
    // 检查分段计数是否连续

		if(segment_flag && (segment_count != u8ExpectSegmentCount))
		{
				// 分段计数不连续，重置接收
				u16ReceiveIndex = 1;
				u8LastSegmentCount = 0;
				u8ExpectSegmentCount = 1;
				return;
		}

        u8ReceiveBuffer[0] = can_msg->rx_sfid & 0xFF;
    // 复制有效数据到接收缓冲区
    if(u16ReceiveIndex + data_len <= MAX_RECEIVE_LEN)
    {
        memcpy(&u8ReceiveBuffer[u16ReceiveIndex], &can_msg->rx_data[1], data_len);
        u16ReceiveIndex += data_len;
    }
    
    // 更新分段计数
    u8LastSegmentCount = segment_count;
    u8ExpectSegmentCount = (segment_count + 1) & 0x1F;

      // 检查是否是最后一段或单独报文
    if(!segment_flag || (segment_type == SEGMENT_TYPE_LAST))
    {
        // 计算CRC16
        uint16_t crc = CalculateCRC16(u8ReceiveBuffer, u16ReceiveIndex);
        
        // 将CRC添加到发送缓冲区
        u8ReceiveBuffer[u16ReceiveIndex++] = crc & 0xFF;
        u8ReceiveBuffer[u16ReceiveIndex++] = (crc >> 8) & 0xFF;
        
        // 通过UART0发送数据
        Uart0DMASendFunction(u8ReceiveBuffer, u16ReceiveIndex);
        
        // 重置接收状态
        u16ReceiveIndex = 1;
        u8LastSegmentCount = 0;
        u8ExpectSegmentCount = 1;
    }
}
  
//-----------------------------------------------------------
//Description    : CAN�շ���������
//Input          : None
//Output         : None
//Author         : C7
//Note(s)        : None
//-----------------------------------------------------------
void CanRxTxMsgProTask(void)
{
    can_receive_message_struct can_receive_message;
    can_trasnmit_message_struct transmit_message;
	uint8_t mailbox_status; // 用于存储can_message_transmit的返回值
    if(E_QUEUE_NULL != Can0RxFlagQueue())				    //��ȡ��ǰ����״̬
    {
        can_receive_message = GetCan0RxQueueMsg();		    //�Ӷ����л�ȡ��
        Can0RxDelQueue();								    //��ȡ�����ݣ�ɾ��	
        // 处理接收到的CAN数据
        ProcessCanData(&can_receive_message);
    }
	
	
    
    // if(u8CanTxTimerFlag == 1)
    // {
    //     u8CanTxTimerFlag = 0;
        if(E_QUEUE_NULL != Can0TxFlagQueue())				//��ȡ��ǰ����״̬
        {
            transmit_message = GetCan0TxQueueMsg();		    //�Ӷ����л�ȡ����
            mailbox_status = can_message_transmit(CAN0, &transmit_message);

            // === 优化：发送成功（进入硬件邮箱）后才从发送队列中删除该消息 ===
            if (mailbox_status != CAN_NOMAILBOX)
            {
                // 消息成功进入硬件发送邮箱，此时从软件队列中删除
                Can0TxDelQueue();
                // TODO: 如果需要更严格的“发送到总线成功”判断，
                // 需要在CAN发送完成中断中根据 mailbox_status 进一步判断。
                // 并在中断中标记该消息已发送成功，或者在中断中调用 Can0TxDelQueue()。
                // 在中断中删除队列元素需要队列实现是线程安全的。
            }								
						
        }
		
    // }    
}
