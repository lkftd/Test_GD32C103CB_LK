/******************************************************************************
    ÎÄ¼þÃû:   Timer.c
    °æ±¾ :   v1.0
    ×÷Õß  :   °²Åµ¿Æ¼¼ 
    ÐÞ¸ÄÈÕÆÚ£º20290608
    ÌÔ±¦µêÁ¬½Ó£ºhttps://shop252056293.taobao.com/
******************************************************************************/
#include "main.h" 

// 新�?�：用于存储系统运�?�的�?秒数
volatile static uint32_t system_millisecond_ticks = 0;
//-----------------------------------------------------------
//Description    : ¶¨Ê±Æ÷3³õÊ¼»¯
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
	/* ¶¨Ê±Æ÷²ÎÊýÅäÖÃ */
	timer_initpara.prescaler         = u16Arr - 1;
	timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
	timer_initpara.counterdirection  = TIMER_COUNTER_UP;
	timer_initpara.period            = u16Psc - 1;
	timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
	timer_initpara.repetitioncounter = 0;
	timer_init(TIMER3,&timer_initpara);
	nvic_irq_enable(TIMER3_IRQn, 0, 1);
	timer_interrupt_enable(TIMER3, TIMER_INT_UP);
	/* ×Ô¶¯¼ÓÔØ¶¨Ê±Æ÷²ÎÊý */
	timer_auto_reload_shadow_enable(TIMER3);
	/* Ê¹ÄÜ¶¨Ê±Æ÷ */
	timer_enable(TIMER3);			 
}

//-----------------------------------------------------------
//Description    : ¶¨Ê±Æ÷1³õÊ¼»¯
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
	/* ¶¨Ê±Æ÷²ÎÊýÅäÖÃ */
	timer_initpara.prescaler         = u16Arr - 1;
	timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
	timer_initpara.counterdirection  = TIMER_COUNTER_UP;
	timer_initpara.period            = u16Psc - 1;
	timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
	timer_initpara.repetitioncounter = 0;
	timer_init(TIMER1,&timer_initpara);
	nvic_irq_enable(TIMER1_IRQn, 0, 1);
	timer_interrupt_enable(TIMER1, TIMER_INT_UP);
	/* ×Ô¶¯¼ÓÔØ¶¨Ê±Æ÷²ÎÊý */
	timer_auto_reload_shadow_enable(TIMER1);
	/* Ê¹ÄÜ¶¨Ê±Æ÷ */
	timer_enable(TIMER1);
}
//-----------------------------------------------------------
//Description    : ¶¨Ê±Æ÷1ÖÐ¶Ï·þÎñ³ÌÐò
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void  TIMER1_IRQHandler (void)
{
	static uint8_t u8TastNumberCount=0;   
	get_system_tick();

    timer_flag_clear(TIMER1,TIMER_FLAG_UP);    // Çå³ýÖÐ¶Ï±êÖ¾	
		/****************************************************
	·ÖÊ±´¦ÀíÑÓÊ±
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

	// 递�?�系统�??秒�?�数�?
	system_millisecond_ticks++; 	
}
//-----------------------------------------------------------
//Description    : ¶¨Ê±Æ÷3ÖÐ¶Ï·þÎñ³ÌÐò
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void TIMER3_IRQHandler(void)
{
	   
	timer_flag_clear(TIMER3,TIMER_FLAG_UP);    // Çå³ýÖÐ¶Ï±êÖ¾	 

}



/**
  * @brief  获取当前系统滴答时间（�??秒）�?
  * @param  None
  * @retval 系统运�?�的�?秒数
  */
uint32_t get_system_tick(void)
{
    return system_millisecond_ticks;
}

