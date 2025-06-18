/******************************************************************************
    文件名:   extern_device_control.c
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
void Exterl_Dev_GPIO_Config(void)
{ 
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_GPIOD);
    rcu_periph_clock_enable(RCU_GPIOE);
    rcu_periph_clock_enable(RCU_AF);

	gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_1|GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10);
	gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_5);
    RS485A_RX_ENABLE();  
	RS485B_RX_ENABLE();  
	gpio_bit_set(GPIOA,GPIO_PIN_8);
	gpio_bit_set(GPIOA,GPIO_PIN_9);
	gpio_bit_set(GPIOA,GPIO_PIN_10);
	
	
}
/***********************************************************************
***
*** 函数功能:RS485通信接收使能
***
***********************************************************************/
void RS485A_RX_ENABLE(void)
{
	 gpio_bit_reset(GPIOB,GPIO_PIN_2);    //
   
}
/***********************************************************************
***
*** 函数功能:RS485通信发送使能
***
***********************************************************************/
void RS485A_TX_ENABLE(void)
{
	 gpio_bit_set(GPIOB,GPIO_PIN_2);    //    
}

/***********************************************************************
***
*** 函数功能:RS485通信接收使能
***
***********************************************************************/
void RS485B_RX_ENABLE(void)
{
    gpio_bit_reset(GPIOB,GPIO_PIN_2);    //

}
/***********************************************************************
***
*** 函数功能:RS485通信发送使能
***
***********************************************************************/
void RS485B_TX_ENABLE(void)
{
    gpio_bit_set(GPIOB,GPIO_PIN_2);    //
}
