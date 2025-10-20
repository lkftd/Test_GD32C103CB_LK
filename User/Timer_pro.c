/******************************************************************************
    �ļ���:   Timer_pro.c
    �汾 :   v1.0
    ����  :   ��ŵ�Ƽ� 
    �޸����ڣ�20290608
    �Ա������ӣ�https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"

//-----------------------------------------------------------
//Description    : ��ʱ1ms��������
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Timer1msProFunction(void)
{
    static uint8_t u8delayCanTxCnt = 0;
    static uint32_t adc_pa4_voltage_mv = 0;
    static uint16_t ADC_PA4_value = 0;
	static uint8_t u8LedCnt = 0;  // LED指示�?计数�?
		ADC_PA4_value = get_adc_pa4_raw_value();
		adc_pa4_voltage_mv = get_adc_pa4_voltage_mv();
    //printf("Volt_mv--%d\r\n",adc_pa4_voltage_mv);
	
	  if(gpio_output_bit_get(GPIOB,GPIO_PIN_1))
		{
				 printf("pb1--%d\r\n",1);
		}	  
    if(++ u8delayCanTxCnt > 1)                                              //定时2ms检�?CAN发送队�?
    {
        u8delayCanTxCnt = 0;
        u8CanTxTimerFlag = 1;
    } 
		
		    if(++ u8LedCnt >= 1)  // 50ms * 10 = 500ms
    {
        u8LedCnt = 0;
        // 切换PB3状�?
        if(gpio_output_bit_get(GPIOB, GPIO_PIN_6))
        {
            gpio_bit_reset(GPIOB, GPIO_PIN_6);  // 熄灭
        }
        else
        {
            gpio_bit_set(GPIOB, GPIO_PIN_6);    // 点亮
        }
    } 
}
//-----------------------------------------------------------
//Description    : ��ʱ5ms��������
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Timer5msProFunction(void)
{
  
}
//-----------------------------------------------------------
//Description    : ��ʱ10ms��������
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Timer10msProFunction(void)
{
   
}
//-----------------------------------------------------------
//Description    : ��ʱ25ms��������
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Timer25msProFunction(void) 
{
  
}   
//-----------------------------------------------------------
//Description    : ��ʱ50ms��������
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Timer50msProFunction(void) 
{
   //static uint32_t u32SysRunCnt = 0;
   static uint8_t u8DelayCnt = 0;
   //static uint8_t u8LedCnt = 0;  // LED指示�?计数�?
   static uint8_t u8Buffer[8] ={0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88};
    if(++ u8DelayCnt > 59)
    {
        u8DelayCnt = 0;
        //printf("GD32C103_����������-----------------%d\r\n",u32SysRunCnt++);
        if(gpio_input_bit_get(GPIOA,GPIO_PIN_9))
        {
            gpio_bit_reset(GPIOA,GPIO_PIN_9);
        }
        else
        {
            gpio_bit_set(GPIOA,GPIO_PIN_9);     
        } 
        CanTestMsg();		
				Uart0DMASendFunction(u8Buffer,8);
    }
    
    // PB3运�?�指示灯控制 - 500ms�?�?500ms�?
    // if(++ u8LedCnt >= 10)  // 50ms * 10 = 500ms
    // {
    //     u8LedCnt = 0;
    //     // 切换PB3状�?
    //     if(gpio_output_bit_get(GPIOB, GPIO_PIN_6))
    //     {
    //         gpio_bit_reset(GPIOB, GPIO_PIN_6);  // 熄灭
    //     }
    //     else
    //     {
    //         gpio_bit_set(GPIOB, GPIO_PIN_6);    // 点亮
    //     }
    // }     
}
//-----------------------------------------------------------
//Description    : ��ʱ100ms��������
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Timer100msProFunction(void)
{
    // 设置虚拟�?�?0，并输出日志，�?�果不�?�置，默认都会用Terminal 0
      // SEGGER_RTT_SetTerminal(0);
      // SEGGER_RTT_printf(0, "Hello, SEGGER RTT Terminal 0!\r\n");
      
      // 读取并打印PB6的状�?
      // PB6������ΪTIMER1_CH1�����������Ϊ�����ȡ
      // uint8_t pb6_state = gpio_input_bit_get(GPIOB, GPIO_PIN_6);
      // SEGGER_RTT_printf(0, "PB6 State: %d\r\n", pb6_state);
      
			// 设置虚拟�?�?1，并输出日志
      // SEGGER_RTT_SetTerminal(1);
      // SEGGER_RTT_printf(0, "Hello, SEGGER RTT Terminal 1!\r\n");
    	// // 设置虚拟�?�?2，并输出日志
      // SEGGER_RTT_SetTerminal(2);
      // SEGGER_RTT_printf(0, "Hello, SEGGER RTT Terminal 2!\r\n");									
}


