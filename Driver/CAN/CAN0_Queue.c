/******************************************************************************
    文件名:   Can0_Queue.c
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"
_StCan0TxQueueMsg StCan0TxQueueMsg;
_StCan0RxQueueMsg StCan0RxQueueMsg;
//-------------------------------------------
//Description    : Can0接收队列初始化
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-------------------------------------------
void Can0RecvQueueInit(_StCan0RxQueueMsg *StMsg)
{
    StMsg->m_u16_size = DF_CAN0_QUEUE_LEN;           //接受队列长度
    StMsg->m_u16_front = 0;                         //头指针
    StMsg->m_u16_rear = 0;                          //尾指针
    StMsg->m_u16_counter = 0;                       //队内消息数
}
//-------------------------------------------
//Description    : can0数据帧入接收队列
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-------------------------------------------
int16_t Can0RxInsQueue(can_receive_message_struct message)
{
    //如果队列的尾指针加1等于头指针对队列长度取余 == 头指针，则队列已满
    if (StCan0RxQueueMsg.m_u16_front == (StCan0RxQueueMsg.m_u16_rear + 1)%StCan0RxQueueMsg.m_u16_size)
    {
        return (E_QUEUE_FULL);
    }
    //否则将该帧消息压入队列
    else
    {
        StCan0RxQueueMsg.m_queue[StCan0RxQueueMsg.m_u16_rear] = message;//写入消息
        StCan0RxQueueMsg.m_u16_rear = (StCan0RxQueueMsg.m_u16_rear + 1) % StCan0RxQueueMsg.m_u16_size;//防止队列尾指针越界
        return(E_QUEUE_NORMAL);
    }
}
//-------------------------------------------
//Description    : 删除队列的一个元素
//Input          : None
//Output         : None
//Author         : C7
//Note(s)        : 1、如果队列头指针和尾指针相等，则返回空
//                 2、如果队列不为空，则取出该元素，头指针加1
//                 3、此处并没有删除队列元素，只是头指针+1
//-------------------------------------------
can_receive_message_struct* Can0RxDelQueue(void)
{
    can_receive_message_struct*   pMessage;

    if (StCan0RxQueueMsg.m_u16_front == StCan0RxQueueMsg.m_u16_rear)
    {
        return  0;
    }
    else
    {
        pMessage = &StCan0RxQueueMsg.m_queue[StCan0RxQueueMsg.m_u16_front];
        StCan0RxQueueMsg.m_u16_front = (StCan0RxQueueMsg.m_u16_front + 1)%StCan0RxQueueMsg.m_u16_size;//防止队列头指针越界

        return(pMessage);
    }
}
//-------------------------------------------
//Description    : 表示队列的当前状态
//Input          : None
//Output         : None
//Author         : C7
//Note(s)        : None
//-------------------------------------------
int16_t Can0RxFlagQueue(void)
{
    if (StCan0RxQueueMsg.m_u16_front == ((StCan0RxQueueMsg.m_u16_rear + 1) % StCan0RxQueueMsg.m_u16_size))
    {
        return(E_QUEUE_FULL);
    }
    if (StCan0RxQueueMsg.m_u16_front == StCan0RxQueueMsg.m_u16_rear)
    {
        return  (E_QUEUE_NULL);
    }

    return (E_QUEUE_NORMAL);
}
//-------------------------------------------
//Description    : 获得进入队列最久的元素
//Input          : None
//Output         : None
//Author         : c7
//Note(s)        : None
//-------------------------------------------
can_receive_message_struct GetCan0RxQueueMsg(void)
{
    return StCan0RxQueueMsg.m_queue[StCan0RxQueueMsg.m_u16_front];
}


//-------------------------------------------
//Description    : 循环发送队列初始化
//Input          : None
//Output         : None
//Author         : c7
//Note(s)        : None
//-------------------------------------------
void Can0SendQueueInit(_StCan0TxQueueMsg *StMsg)
{
    StMsg->m_u16_size = DF_SEND_CAN0_QUEUE_LEN;
    StMsg->m_u16_front = 0;                         //头指针
    StMsg->m_u16_rear = 0;                          //尾指针
    StMsg->m_u16_counter = 0;                       //队内消息数
    memset(StMsg->m_queue,0,sizeof(can_trasnmit_message_struct)* DF_SEND_CAN0_QUEUE_LEN);
}

//-------------------------------------------
//Description    : can数据帧入发送队列
//Input          : None
//Output         : None
//Author         : C7
//Note(s)        : None
//-------------------------------------------
int16_t Can0TxInsQueue(can_trasnmit_message_struct message)
{
    if (StCan0TxQueueMsg.m_u16_front == (StCan0TxQueueMsg.m_u16_rear + 1)%StCan0TxQueueMsg.m_u16_size)
    {
        printf("CAN发送队列已经满%d,%d,\r\n",StCan0TxQueueMsg.m_u16_front,StCan0TxQueueMsg.m_u16_rear);
        
        return (E_QUEUE_FULL);
    }
    else
    {
        StCan0TxQueueMsg.m_queue[StCan0TxQueueMsg.m_u16_rear] = message;//写入消息
        StCan0TxQueueMsg.m_u16_rear = (StCan0TxQueueMsg.m_u16_rear + 1)%StCan0TxQueueMsg.m_u16_size;//防止队列尾指针越界
        return(E_QUEUE_NORMAL);
    }
}
//-------------------------------------------
//Description    : 删除队列中的一个数据元素
//Input          : None
//Output         : None
//Author         : C7
//Note(s)        : None
//-------------------------------------------
can_trasnmit_message_struct* Can0TxDelQueue(void)
{
    can_trasnmit_message_struct*   pMessage;

    if (StCan0TxQueueMsg.m_u16_front == StCan0TxQueueMsg.m_u16_rear)
    {
        return  NULL;
    }
    else
    {
        pMessage = &StCan0TxQueueMsg.m_queue[StCan0TxQueueMsg.m_u16_front];
        StCan0TxQueueMsg.m_u16_front = (StCan0TxQueueMsg.m_u16_front + 1)%StCan0TxQueueMsg.m_u16_size;//防止队列头指针越界

        return(pMessage);
    }
}
//-------------------------------------------
//Description    : 获得此时队列的标志
//Input          : None
//Output         : None
//Author         : C7
//Note(s)        : None
//-------------------------------------------
int16_t Can0TxFlagQueue(void)
{
    if (StCan0TxQueueMsg.m_u16_front == (StCan0TxQueueMsg.m_u16_rear + 1)%StCan0TxQueueMsg.m_u16_size)
    {
        return(E_QUEUE_FULL);
    }
    if (StCan0TxQueueMsg.m_u16_front == StCan0TxQueueMsg.m_u16_rear)
    {
        return(E_QUEUE_NULL);
    }

    return (E_QUEUE_NORMAL);
}
//-------------------------------------------
//Description    : 得到最先入队列的元素
//Input          : None
//Output         : None
//Author         : C7
//Note(s)        : None
//-------------------------------------------
can_trasnmit_message_struct GetCan0TxQueueMsg(void)
{
    return StCan0TxQueueMsg.m_queue[StCan0TxQueueMsg.m_u16_front];
}

//-------------------------------------------
//Description    : 清空队列
//Input          : None
//Output         : None
//Author         : C7
//Note(s)        : None
//-------------------------------------------
void ClearCan0TxQueue(void)
{
    StCan0TxQueueMsg.m_u16_front = 0;                //头指针
    StCan0TxQueueMsg.m_u16_rear = 0;                 //尾指针
    StCan0TxQueueMsg.m_u16_counter = 0;              //队内消息数
}


















