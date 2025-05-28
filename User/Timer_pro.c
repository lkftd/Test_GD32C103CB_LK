/******************************************************************************
    文件名:   Timer_pro.c
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"

//-----------------------------------------------------------
//Description    : 定时1ms处理任务
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Timer1msProFunction(void)
{
    static uint8_t u8delayCanTxCnt = 0;
    
    
    if(++ u8delayCanTxCnt > 1)                                              //定时2ms检查CAN发送队列
    {
        u8delayCanTxCnt = 0;
        u8CanTxTimerFlag = 1;
    } 
}
//-----------------------------------------------------------
//Description    : 定时5ms处理任务
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Timer5msProFunction(void)
{
  
}
//-----------------------------------------------------------
//Description    : 定时10ms处理任务
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Timer10msProFunction(void)
{
   
}
//-----------------------------------------------------------
//Description    : 定时25ms处理任务
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Timer25msProFunction(void) 
{
  
}   
//-----------------------------------------------------------
//Description    : 定时50ms处理任务
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Timer50msProFunction(void) 
{
   static uint32_t u32SysRunCnt = 0;
   static uint8_t u8DelayCnt = 0;
    if(++ u8DelayCnt > 19)
    {
        u8DelayCnt = 0;
        printf("GD32C103_程序运行中-----------------%d\r\n",u32SysRunCnt++);
        if(gpio_input_bit_get(GPIOA,GPIO_PIN_9))
        {
            gpio_bit_reset(GPIOA,GPIO_PIN_9);
        }
        else
        {
            gpio_bit_set(GPIOA,GPIO_PIN_9);     
        } 
        CanTestMsg();		
    }     
}
//-----------------------------------------------------------
//Description    : 定时100ms处理任务
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Timer100msProFunction(void)
{
    									
}


