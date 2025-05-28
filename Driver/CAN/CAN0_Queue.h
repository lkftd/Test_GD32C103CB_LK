/******************************************************************************
    文件名:   CAN0_Queue.h
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#ifndef _CAN0_Queue_H
#define _CAN0_Queue_H
#include "main.h"
#define DF_CAN0_QUEUE_LEN                15 //定义CAN收发队列长度
#define DF_SEND_CAN0_QUEUE_LEN           15  //定义CAN收发队列长度

enum
{
    E_QUEUE_ERR 	= -2,	                //队列错误
    E_QUEUE_FULL 	= -1,	                //队列满
    E_QUEUE_NORMAL 	= 1,	                //队列正常
    E_QUEUE_NULL 	= 0    	                //队列空
};


#pragma pack (1)
typedef struct
{
    uint16_t    m_u16_size;                  //队列容量
    uint16_t    m_u16_front;                 //头指针
    uint16_t    m_u16_rear;                  //尾指针
    uint16_t    m_u16_counter;               //队内消息数
    can_trasnmit_message_struct    m_queue[DF_SEND_CAN0_QUEUE_LEN];   //存储空间首地址
}_StCan0TxQueueMsg;
#pragma pack ()

#pragma pack (1)
typedef struct
{
    uint16_t    m_u16_size;                  //队列容量
    uint16_t    m_u16_front;                 //头指针
    uint16_t    m_u16_rear;                  //尾指针
    uint16_t    m_u16_counter;               //队内消息数
    can_receive_message_struct    m_queue[DF_CAN0_QUEUE_LEN];   //存储空间首地址
}_StCan0RxQueueMsg;
#pragma pack ()

extern _StCan0TxQueueMsg StCan0TxQueueMsg;
extern _StCan0RxQueueMsg StCan0RxQueueMsg;
extern int16_t Can0RxInsQueue(can_receive_message_struct message);
extern can_receive_message_struct* Can0RxDelQueue(void);
extern int16_t Can0RxFlagQueue(void);
extern can_receive_message_struct GetCan0RxQueueMsg(void);

extern int16_t Can0TxInsQueue(can_trasnmit_message_struct message);
extern can_trasnmit_message_struct* Can0TxDelQueue(void);
extern int16_t Can0TxFlagQueue(void);
extern can_trasnmit_message_struct GetCan0TxQueueMsg(void);

extern void Can0RecvQueueInit(_StCan0RxQueueMsg *StMsg);
extern void Can0SendQueueInit(_StCan0TxQueueMsg *StMsg);

#endif

