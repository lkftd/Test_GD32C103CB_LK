/******************************************************************************
    文件名:   Timer.c
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h" 
//-----------------------------------------------------------
//Description    : 定时器3初始化
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void TIM3_Init(uint16_t u16Arr,uint16_t u16Psc)
{
    timer_parameter_struct timer_initpara;
	rcu_periph_clock_enable(RCU_TIMER3);
	timer_deinit(TIMER3);
	/* 定时器参数配置 */
	timer_initpara.prescaler         = u16Arr - 1;
	timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
	timer_initpara.counterdirection  = TIMER_COUNTER_UP;
	timer_initpara.period            = u16Psc - 1;
	timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
	timer_initpara.repetitioncounter = 0;
	timer_init(TIMER3,&timer_initpara);
	nvic_irq_enable(TIMER3_IRQn, 0, 1);
	timer_interrupt_enable(TIMER3, TIMER_INT_UP);
	/* 自动加载定时器参数 */
	timer_auto_reload_shadow_enable(TIMER3);
	/* 使能定时器 */
	timer_enable(TIMER3);			 
}

//-----------------------------------------------------------
//Description    : 定时器1初始化
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void TIM1_Init(uint16_t u16Arr,uint16_t u16Psc)
{
    timer_parameter_struct timer_initpara;
	rcu_periph_clock_enable(RCU_TIMER1);
	timer_deinit(TIMER1);
	/* 定时器参数配置 */
	timer_initpara.prescaler         = u16Arr - 1;
	timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
	timer_initpara.counterdirection  = TIMER_COUNTER_UP;
	timer_initpara.period            = u16Psc - 1;
	timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
	timer_initpara.repetitioncounter = 0;
	timer_init(TIMER1,&timer_initpara);
	nvic_irq_enable(TIMER1_IRQn, 0, 1);
	timer_interrupt_enable(TIMER1, TIMER_INT_UP);
	/* 自动加载定时器参数 */
	timer_auto_reload_shadow_enable(TIMER1);
	/* 使能定时器 */
	timer_enable(TIMER1);
}
//-----------------------------------------------------------
//Description    : 定时器1中断服务程序
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void  TIMER1_IRQHandler (void)
{
    timer_flag_clear(TIMER1,TIMER_FLAG_UP);    // 清除中断标志	 	
}
//-----------------------------------------------------------
//Description    : 定时器3中断服务程序
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void TIMER3_IRQHandler(void)
{
	static uint8_t u8TastNumberCount=0;        
	timer_flag_clear(TIMER3,TIMER_FLAG_UP);    // 清除中断标志	 
	/****************************************************
	分时处理延时
	*****************************************************/	
	for(u8TastNumberCount=0;u8TastNumberCount<DF_Task_NUM;u8TastNumberCount++)
	{
		if(u8Gu8TaskDelayTimeTab[u8TastNumberCount])
		{
			u8Gu8TaskDelayTimeTab[u8TastNumberCount]--;
			if(u8Gu8TaskDelayTimeTab[u8TastNumberCount]==0)
			{
				u8Gu8TaskDelayRunTab[u8TastNumberCount]=0x01;
			}
		}
	}		
   
}

