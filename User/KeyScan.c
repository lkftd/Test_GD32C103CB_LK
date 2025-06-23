/******************************************************************************
    文件名:   KeyScan.c
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"
/***********************************************************************
***
*** 函数功能:外设控制引脚配置
***
***********************************************************************/
void KeyInit(void)
{	
	rcu_periph_clock_enable(RCU_GPIOA);
	gpio_init(GPIOA, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_5);   			// GPIO 模式设置
}
//-----------------------------------------------------------
//Description    : KeyScan
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void KeyScan(void)
{
	static uint8_t u8Key1LockFlag = 0;
	//static uint8_t u8Key2LockFlag = 0;
	
	static uint8_t u8Key1DelayCnt = 0;
	//static uint8_t u8Key2DelayCnt = 0;

	if(gpio_input_bit_get(GPIOA, GPIO_PIN_5) == 1)
	{
		u8Key1LockFlag = 0;
		u8Key1DelayCnt = 0;
	}
	else if(u8Key1LockFlag == 0)
	{
		if(++ u8Key1DelayCnt> 25)
		{
			u8Key1DelayCnt = 0x00;
			u8Key1LockFlag = 0x01;
		//gpio_bit_reset(GPIOA,GPIO_PIN_9);
			//gpio_bit_reset(GPIOA,GPIO_PIN_10);
		}
	}
	/*
	if(gpio_input_bit_get(GPIOB, GPIO_PIN_14) == 1)
	{
		u8Key2LockFlag = 0;
		u8Key2DelayCnt = 0;
	}
	else if(u8Key2LockFlag == 0)
	{
		if(++ u8Key2DelayCnt> 25)
		{
			u8Key2DelayCnt = 0x00;
			u8Key2LockFlag = 0x01;
			gpio_bit_set(GPIOA,GPIO_PIN_9);
			gpio_bit_set(GPIOA,GPIO_PIN_10);		
		}
	}
	*/	
}

