/******************************************************************************
    文件名:   CAN0.h
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#ifndef _CAN0_H
#define _CAN0_H
#include "main.h"
/******************MCU中配置CAN寄存器格式************************************************/
#pragma pack (1)                            //使用对齐方式
typedef struct 
{
	uint32_t  res2:1;					    //保留
	uint32_t  RTR:1; 					    //帧种类
	uint32_t  IDE:1; 					    //帧格式
	uint32_t  EFID17_EFID0:18;			    //标准标识符低位
	uint32_t  SID10_SID0:11;			    //标准标识符高位	
}_StRegMCUCANIDSeg;
#pragma pack ()                             //设置成默认对齐方式

/******************32位数据中高16位、低16位格式**************************************/
#pragma pack (1)                            //使用对齐方式
typedef struct 
{
	uint16_t  RegL;					
	uint16_t  RegH;							
}_stDefin32bitCANIDMsg;
#pragma pack ()                             //设置成默认对齐方式

/******************配置MCU中CAN寄存器结构体****************************************/
typedef union 
{
	_StRegMCUCANIDSeg StRegMCUCANIDSeg;
	_stDefin32bitCANIDMsg stDefin32bitCANIDMsg;
	uint32_t all;
}_ustMCURegCANIDMsg;

/******************29位CAN顺序格式************************************************/
#pragma pack (1)                            //使用对齐方式
typedef struct 
{
	uint32_t  EFID17_EFID0:18;				//扩展标识符位
	uint32_t  SID10_SID0:11; 				//标准标识符位
	uint32_t  res2:3;	
}_StIntCANIDSeg;
#pragma pack ()                             //设置成默认对齐方式

/******************获取29位顺序CANID结构体****************************************/
typedef union 
{
	_StIntCANIDSeg StIntCANIDSeg;
	_stDefin32bitCANIDMsg stDefin32bitCANIDMsg;
	uint32_t all;
}_ustMCU_DfCANIDMsg;


/******************MCU中配置CAN寄存器格式************************************************/
#pragma pack (1)//使用对齐方式
typedef struct 
{
	uint32_t  res2:1;					//保留
	uint32_t  FT:1; 					//帧种类
	uint32_t  FF:1; 					//帧格式
	uint32_t  EFID17_EFID0:18;			//标准标识符低位
	uint32_t  SID10_SID0:11;			//标准标识符高位	
}_RegMCUCANIDSeg;
#pragma pack ()//设置成默认对齐方式

/******************32位数据中高16位、低16位格式**************************************/
#pragma pack (1)//使用对齐方式
typedef struct 
{
	uint16_t  RegL;					
	uint16_t  RegH;							
}Defin32bitCANIDMsg;
#pragma pack ()//设置成默认对齐方式

/******************配置MCU中CAN寄存器结构体****************************************/
typedef union 
{
	 _RegMCUCANIDSeg RegMCUCANIDSeg;
	Defin32bitCANIDMsg stDefin32bitCANIDMsg;
	uint32_t all;
}MCURegCANIDMsg;

/******************29位CAN顺序格式************************************************/
#pragma pack (1)//使用对齐方式
typedef struct 
{
	uint32_t  EFID17_EFID0:18;				//扩展标识符位
	uint32_t  SID10_SID0:11; 				//标准标识符位
	uint32_t  res2:3;	
}_IntCANIDSeg;
#pragma pack ()//设置成默认对齐方式

/******************获取29位顺序CANID结构体****************************************/
typedef union 
{
	 _IntCANIDSeg IntCANIDSeg;
	Defin32bitCANIDMsg stDefin32bitCANIDMsg;
	uint32_t all;
}MCUINtCANIDMsg;

extern void can0_gpio_config(void);
extern void can0_config(void);

#endif
