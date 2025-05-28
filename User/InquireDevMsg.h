/******************************************************************************
    文件名:   InquireDevMsg.h
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#ifndef _InquireDevMsg_H_
#define _InquireDevMsg_H_
#include "main.h"

#define CAN_ID_STD                  	(0x00000000U)  /*!< Standard Id */
#define CAN_ID_EXT                  	(0x00000004U)  /*!< Extended Id */

#define DF_CAN_ID_STD                  	0  //标准帧
#define DF_CAN_ID_EXT                  	1  //拓展帧

#define DF_CAN_FT_DATA                 	0  //数据帧
#define DF_CAN_FT_REMOT                	1  //远程帧
/*********************************设备信息结构体*************************************/
#pragma pack (1)                    //使用对齐方式
typedef struct 
{
    uint16_t u16DevType;            //设备类型
    uint16_t u16HardwareVersion;    //硬件版本号
    uint16_t u16SoftVersion;        //软件版本号
    uint16_t u16SysRunTime;         //运行时间
    uint16_t u16DevOnlineStatus;    //设备在线状态	
}_StDevMsg;
#pragma pack ()                     //使用对齐方式



typedef union
{
    _StDevMsg StDevMsg;
    uint8_t u8Tab[10];
}_uStDevMsg;




/*********************************查询设备信息回复结构*************************************/
#pragma pack (1)                                                //使用对齐方式
typedef struct
{
    uint8_t u8ID;                                               //ID
    uint8_t u8FunctionCode;                                     //功能码
    uint16_t u16StartAddr;
    uint16_t u16Len;
    uint16_t u16DevType;                                        //设备类型
    uint16_t u16HardVersion;                 			                 
    uint16_t u16SoftVersion;         
    uint16_t u16RuingTimer;	
    uint16_t u16DevOnlineStatus;                                //设备在线状态    
    uint16_t u16Crc16;
}_StReturnCheckDeviceMsg;
#pragma pack ()                                                //使用对齐方式

typedef union
{  
    uint8_t u8Tab[18];
    _StReturnCheckDeviceMsg StReturnCheckDeviceMsg;
}_uReturnCheckDeviceMsg;




extern void CanTestMsg(void);
#endif


