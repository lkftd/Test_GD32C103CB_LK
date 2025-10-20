/******************************************************************************
    æ–‡ä»¶å?:   main.c
    ç‰ˆæœ¬ :   v1.0
    ä½œè€?  :   å®‰è?ºç?‘æŠ€ 
    ä¿?æ”¹æ—¥æœŸï¼š20290608
    æ·˜å®åº—è¿æ¥ï¼šhttps://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"
#include "usart0.h"
#define FLASH_STRUCT_ADDR  ((uint32_t)0x08016000)

uint8_t u8Gu8TaskDelayTimeTab[DF_Task_NUM]={DF_TASK1_TIMER,DF_TASK2_TIMER,DF_TASK3_TIMER,DF_TASK4_TIMER,DF_TASK5_TIMER,DF_TASK6_TIMER};	 //åˆ†æ—¶å¤„ç†å®šæ—¶  åˆ†æˆ5ä¸?ä»»åŠ¡ 5ms 10ms 25ms 50ms 100msæ‰§è?Œä¸€æ¬¡çš„æ—¶é—´
uint8_t u8Gu8TaskDelayRunTab[DF_Task_NUM]={0x01,0x01,0x01,0x01,0x01}; 

const uint32_t u32TestTab[18900];
uint32_t u32GetTest = 0;

CommConfig_t config = {
    .baudrate = 115200,              // æ³¢ç‰¹ç?
    .stop_bits = 1,                  // åœæ??ä½?
    .parity = "None",                // æ ¡éªŒä½?
    .can_baudrate = "1M",            // CANæ³¢ç‰¹ç?
    .frame_type = "NDTF",                //    tx_ff 
    .can_id = 0x12,             // tx_sfid  tx_efid
    .filter_id = 0x22222222    
};

int g_var1 = 0;
int g_var2 = 0;

uint8_t test = 0;
uint8_t liangdu = 0;
uint8_t time = 0;
int main(void)
{	
	// åˆå?‹åŒ–RTT
    SEGGER_RTT_Init();
	//å?åŠ¨æ—¶ä»FLASHè¯»å–é…ç½®
	CommConfig_t flash_config;
	flash_read_struct(FLASH_STRUCT_ADDR, &flash_config, sizeof(CommConfig_t));
	// ä»?FLASHå†…å?¹ä¸ºä¸»ï¼Œèµ‹å€¼åˆ°å…¨å±€config
	config = flash_config; // å¦‚éœ€åŒºåˆ†ä¸²å£/CANå?åˆ†åˆ«ç”?

	systick_config();
	//Exterl_Dev_GPIO_Config();
	Uart0Init(config.baudrate, &config); 
	//Uart2Init(DF_UART2_BAUD_RARE); //Ã•Ã½ÃŠÂ½Â°Ã¥ ÂµÃ·ÃŠÃ”Â´Â®Â¿Ãš 
	Uart1Init(DF_UART1_BAUD_RARE);//Ã•Ã½ÃŠÂ½Â°Ã¥ 485ÃÂ¨Ã‘Â¶  
	Can0RecvQueueInit(&StCan0RxQueueMsg);
	// WS2812B³õÊ¼»¯±ØĞëÔÚ×îÇ°Ãæ£¬±ÜÃâ±»ÆäËûGPIOÅäÖÃ¸²¸Ç
	WS2812B_Init();
	
	Can0SendQueueInit(&StCan0TxQueueMsg);
	can0_gpio_config();
	can0_config(&config);	
	adc_config();
	KeyInit();
	
	// PB3è¿è?ŒæŒ‡ç¤ºç¯åˆå?‹åŒ–
	gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_3);
	gpio_bit_reset(GPIOB, GPIO_PIN_3);  // åˆå?‹çŠ¶æ€ä¸ºç†„ç­
	
	// PA8 485æ–¹å‘æ§åˆ¶å¼•è„šåˆå?‹åŒ–
	gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_8);
	gpio_bit_reset(GPIOA, GPIO_PIN_8);  // åˆå?‹çŠ¶æ€ä¸ºæ¥æ”¶æ¨¡å¼
	
	TIM1_Init(10,10000);									//å®šæ—¶å™?3åˆå?‹åŒ– åˆ†é?‘æ•°10000 è®¡æ•°10  å®šæ—¶1ms (100MHzç³»ç»Ÿæ—¶é’Ÿ)
	
	// ²âÊÔPWMÊä³ö - ÑéÖ¤TIMER3 PWMÊÇ·ñÕı³£¹¤×÷
	WS2812B_Simple_PWM(); // 800kHz 50%Õ¼¿Õ±È²âÊÔ
	
	// ÔÙ´ÎÇ¿ÖÆÅäÖÃPB6£¬È·±£²»±»ÆäËûGPIOÅäÖÃ¸²¸Ç
	gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6);
	
	// Ö±½Ó¼Ä´æÆ÷²Ù×÷Ç¿ÖÆÅäÖÃPB6
	uint32_t ctl0 = GPIO_CTL0(GPIOB);
	ctl0 &= ~(0xF << 24);  // Çå³ıPB6ÅäÖÃÎ»(24-27)
	ctl0 |= (0xB << 24);   // ÉèÖÃPB6Îª¸´ÓÃÍÆÍìÊä³ö£¬50MHz (1011)
	GPIO_CTL0(GPIOB) = ctl0;
	
	SEGGER_RTT_printf(0, "×îÖÕGPIOB_CTL0: 0x%08X\n", (unsigned int)GPIO_CTL0(GPIOB));
	
	while(1)
	{
		// µ÷ÊÔ£º¼ì²éTIMER3ºÍDMA×´Ì¬
		static uint32_t debug_counter = 0;
		if(++debug_counter > 1000000) {
			debug_counter = 0;
			// Êä³öTIMER3×´Ì¬
			SEGGER_RTT_printf(0, "TIMER3_CTL0: 0x%08X\n", (unsigned int)TIMER_CTL0(TIMER3));
			SEGGER_RTT_printf(0, "TIMER3_CH0CV: 0x%08X\n", (unsigned int)TIMER_CH0CV(TIMER3));
			SEGGER_RTT_printf(0, "TIMER3_CHCTL2: 0x%08X\n", (unsigned int)TIMER_CHCTL2(TIMER3));
			SEGGER_RTT_printf(0, "DMA0_CH0CTL: 0x%08X\n", (unsigned int)DMA_CH0CTL(DMA0));
			SEGGER_RTT_printf(0, "DMA0_CH0CNT: 0x%08X\n", (unsigned int)DMA_CH0CNT(DMA0));
			SEGGER_RTT_printf(0, "GPIOB_CTL0: 0x%08X\n", (unsigned int)GPIO_CTL0(GPIOB));
		}
					//static uint32_t actual_volt_mv = 0;
          //static uint16_t ADC_PA4_value = 0;
					//static uint8_t PA8 =0;
        // static uint8_t test = 0;
        // if(test==0)
        // {
        //     // å†™å…¥ç»“æ„ä½?
        //     flash_write_struct(FLASH_STRUCT_ADDR, &config, sizeof(CommConfig_t));
        //     // è¯»å–ç»“æ„ä½?
        //     flash_read_struct(FLASH_STRUCT_ADDR, &config, sizeof(CommConfig_t));

        // }
       
        // if(flash_verify_struct(FLASH_STRUCT_ADDR, &config, sizeof(CommConfig_t)) == 0)
        //  {
        //     test = 2;// æ ¡éªŒé€šè¿‡
        // } 
        // else 
        // {
        //     test = 3;// æ ¡éªŒå¤±è´¥
        // }
		if(test == 0)
		{
			Color_LED(255, 0, 0);//red
		}
        else if(test == 1)
		{
			Color_LED(0, 255, 0);//green
		}
        else if(test == 2)
		{
			Color_LED(0, 0, 255);//blue
		}
        else if(test == 3)
		{
			Color_LED(liangdu, 0, 0);//åŠäº®red //å?ä»¥è°ƒèŠ‚äº®åº?
		}
		else if(test == 4) 
		{
			Color_Wipe(0  , 255, 0, time);//å?ä»¥è°ƒèŠ‚æ—¶é—?
			test = 0;
		}
        else if(test == 5)
        {
			//è‡?å®šä¹‰é¢œè‰²æµæ°´ç?, Color_Wipe (Time);
			//æ¯ä¸ªç?çš„é?œè‰²å?ä»¥è‡ªå®šä¹‰,ä¿?æ”¹Timeæ”¹å˜æµæ°´ä¸€åœˆçš„é€Ÿåº¦
			//ä¿?æ”¹é?œè‰²éœ€è¦åˆ°WS2812B.cæ–‡ä»¶ä¸­uint8_t color_sequence [LED_NUM] [3]å¤„ä¿®æ”?
			Color_Wipe_DIY(250);    //
			test = 0;
		}
        else if(test == 6)
        {
			//å…¨äº®é¢œè‰²æ¸å˜
			//Simple_Fade (255, 0, 0, 0, 255, 0, 20); // çº¢è‰² --- ç»¿è‰² ---20ms
			
			// çº¢è‰²-ç»¿è‰²
			Simple_Fade (255, 0, 0, 0, 255, 0, 20); // èµ·å?‹çº¢ // ç›?æ ‡ç»¿ // æ¯æ?¥å»¶è¿?20ms
			delay_1ms(500); //é—´éš”æ—¶é—´
			
			// ç»¿è‰²-è“è‰²
			Simple_Fade (0, 255, 0, 0, 0, 255, 20); // èµ·å?‹ç»¿ // ç›?æ ‡è“ // æ¯æ?¥å»¶è¿?20ms
			delay_1ms(500); //é—´éš”æ—¶é—´
			
			// è“è‰²-ç™½è‰²
			Simple_Fade (0, 0, 255, 255, 255, 255, 20); // èµ·å?‹è“ // ç›?æ ‡ç™½ // æ¯æ?¥å»¶è¿?20ms
			delay_1ms(500); //é—´éš”æ—¶é—´
			
			// ç™½è‰²-çº¢è‰²
			Simple_Fade (255, 255, 255, 255, 0, 0, 20); // èµ·å?‹ç™½ // ç›?æ ‡çº¢ // æ¯æ?¥å»¶è¿?20ms
			delay_1ms(500); //é—´éš”æ—¶é—´
			
			//test = 0;
		}
         CanRxTxMsgProTask();
         check_voltage_and_control_pb1();
				 //PA8=gpio_output_bit_get(GPIOA,GPIO_PIN_8);
		    //printf("Volt_mv--%d\r\n",actual_volt_mv);
        /***********************************************************************************
        ***********************************************************************************/
        if(u8Gu8TaskDelayRunTab[0])  	 							    //1ms
        {
            Timer1msProFunction();	 
            u8Gu8TaskDelayRunTab[0] = 0x00;
            u8Gu8TaskDelayTimeTab[0] = DF_TASK1_TIMER;                  //è¿è?Œå®Œä¸€æ¬¡ï¼Œé‡æ–°è®¡æ—¶  1*1ms=5ms
        }
        if(u8Gu8TaskDelayRunTab[1])   							        //5ms
        {
			KeyScan();
            Timer5msProFunction();
            u8Gu8TaskDelayRunTab[1] = 0x00;
            u8Gu8TaskDelayTimeTab[1] = DF_TASK2_TIMER;                  //è¿è?Œå®Œä¸€æ¬¡ï¼Œé‡æ–°è®¡æ—¶ 5*1ms=5ms
        }					
        if(u8Gu8TaskDelayRunTab[2])   							        //10ms
        {
            Timer10msProFunction();
            u8Gu8TaskDelayRunTab[2] = 0x00;
            u8Gu8TaskDelayTimeTab[2] = DF_TASK3_TIMER;                  //è¿è?Œå®Œä¸€æ¬¡ï¼Œé‡æ–°è®¡æ—¶   10*1ms=10ms		 
        }
        if(u8Gu8TaskDelayRunTab[3])   							        //25ms
        {			   
            Timer25msProFunction();
            u8Gu8TaskDelayRunTab[3] = 0x00;
            u8Gu8TaskDelayTimeTab[3] = DF_TASK4_TIMER;                  //è¿è?Œå®Œä¸€æ¬¡ï¼Œé‡æ–°è®¡æ—¶     25*1ms=25ms		 
        }
        if(u8Gu8TaskDelayRunTab[4])   							        //50ms
        {   
            Timer50msProFunction();
            u8Gu8TaskDelayRunTab[4] = 0x00;
            u8Gu8TaskDelayTimeTab[4] = DF_TASK5_TIMER;                  //è¿è?Œå®Œä¸€æ¬¡ï¼Œé‡æ–°è®¡æ—¶      50*1ms=50ms 
        }
        if(u8Gu8TaskDelayRunTab[5])   							        //100ms
        {   
            Timer100msProFunction();

            // å‘¨æœŸæ€§å˜åŒ?
            g_var1++;
            g_var2 = (g_var2 + 2) % 100; // ä¸¾ä¾‹ï¼Œg_var2æ¯?100msåŠ?2ï¼Œå¾ªç?åˆ?100

            u8Gu8TaskDelayRunTab[5] = 0x00;
            u8Gu8TaskDelayTimeTab[5] = DF_TASK6_TIMER;                  //è¿è?Œå®Œä¸€æ¬¡ï¼Œé‡æ–°è®¡æ—¶       100*1ms=100ms 	   
        }
	}
}


/****************************End*****************************/
