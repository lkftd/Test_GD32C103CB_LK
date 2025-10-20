/******************************************************************************
    文件�?:   main.c
    版本 :   v1.0
    作�?  :   安�?��?�技 
    �?改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"
#include "usart0.h"
#define FLASH_STRUCT_ADDR  ((uint32_t)0x08016000)

uint8_t u8Gu8TaskDelayTimeTab[DF_Task_NUM]={DF_TASK1_TIMER,DF_TASK2_TIMER,DF_TASK3_TIMER,DF_TASK4_TIMER,DF_TASK5_TIMER,DF_TASK6_TIMER};	 //分时处理定时  分成5�?任务 5ms 10ms 25ms 50ms 100ms执�?�一次的时间
uint8_t u8Gu8TaskDelayRunTab[DF_Task_NUM]={0x01,0x01,0x01,0x01,0x01}; 

const uint32_t u32TestTab[18900];
uint32_t u32GetTest = 0;

CommConfig_t config = {
    .baudrate = 115200,              // 波特�?
    .stop_bits = 1,                  // 停�??�?
    .parity = "None",                // 校验�?
    .can_baudrate = "1M",            // CAN波特�?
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
	// 初�?�化RTT
    SEGGER_RTT_Init();
	//�?动时从FLASH读取配置
	CommConfig_t flash_config;
	flash_read_struct(FLASH_STRUCT_ADDR, &flash_config, sizeof(CommConfig_t));
	// �?FLASH内�?�为主，赋值到全局config
	config = flash_config; // 如需区分串口/CAN�?分别�?

	systick_config();
	//Exterl_Dev_GPIO_Config();
	Uart0Init(config.baudrate, &config); 
	//Uart2Init(DF_UART2_BAUD_RARE); //ÕýÊ½°å µ÷ÊÔ´®¿Ú 
	Uart1Init(DF_UART1_BAUD_RARE);//ÕýÊ½°å 485Í¨Ñ¶  
	Can0RecvQueueInit(&StCan0RxQueueMsg);
    Can0SendQueueInit(&StCan0TxQueueMsg);
	can0_gpio_config();
	can0_config(&config);	
	//adc_config();
	KeyInit();
	
	// PB3运�?�指示灯初�?�化
	gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_3);
	gpio_bit_reset(GPIOB, GPIO_PIN_3);  // 初�?�状态为熄灭
	
	
	// PA8 485方向控制引脚初�?�化
	gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_8);
	gpio_bit_reset(GPIOA, GPIO_PIN_8);  // 初�?�状态为接收模式
	
	TIM1_Init(10,12500);									//定时�?3初�?�化 分�?�数10000 计数10  定时1ms (100MHz系统时钟)
	
	// WS2812B��ʼ����������󣬱��ⱻ����GPIO���ø���
	WS2812B_Init();
	
	// ����PWM��� - ��֤TIMER3 PWM�Ƿ���������
	//WS2812B_Hardware_Test(); // �Ȳ���Ӳ������
	delay_1ms(2000); // �ȴ�2��
	//WS2812B_Simple_PWM(); // Ȼ�����PWM
	

	// PB6 485方向控制引脚初�?�化
	// gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6);
	// gpio_bit_reset(GPIOB, GPIO_PIN_6);  // 初�?�状态为接收模式
		
	while(1)
	{
		// ���ԣ����TIMER3��DMA״̬
		
		// static uint32_t debug_counter = 0;
		// if(++debug_counter > 1000000) {
		// 	debug_counter = 0;
		// 	// ���TIMER3״̬
		// 	SEGGER_RTT_printf(0, "TIMER3_CTL0: 0x%08X\n", (unsigned int)TIMER_CTL0(TIMER3));
		// 	SEGGER_RTT_printf(0, "TIMER3_CH0CV: 0x%08X\n", (unsigned int)TIMER_CH0CV(TIMER3));
		// 	SEGGER_RTT_printf(0, "TIMER3_CHCTL2: 0x%08X\n", (unsigned int)TIMER_CHCTL2(TIMER3));
		// 	SEGGER_RTT_printf(0, "DMA0_CH2CTL: 0x%08X\n", (unsigned int)DMA_CH2CTL(DMA0));
		// 	SEGGER_RTT_printf(0, "DMA0_CH2CNT: 0x%08X\n", (unsigned int)DMA_CH2CNT(DMA0));
		// 	SEGGER_RTT_printf(0, "GPIOB_CTL0: 0x%08X\n", (unsigned int)GPIO_CTL0(GPIOB));
		// }
					//static uint32_t actual_volt_mv = 0;
          //static uint16_t ADC_PA4_value = 0;
					//static uint8_t PA8 =0;
        // static uint8_t test = 0;
        // if(test==0)
        // {
        //     // 写入结构�?
        //     flash_write_struct(FLASH_STRUCT_ADDR, &config, sizeof(CommConfig_t));
        //     // 读取结构�?
        //     flash_read_struct(FLASH_STRUCT_ADDR, &config, sizeof(CommConfig_t));

        // }
       
        // if(flash_verify_struct(FLASH_STRUCT_ADDR, &config, sizeof(CommConfig_t)) == 0)
        //  {
        //     test = 2;// 校验通过
        // } 
        // else 
        // {
        //     test = 3;// 校验失败
        // }
		// if(test == 0)
		// {
		// 	Color_LED(255, 0, 0);//red
		// }
        // else if(test == 1)
		// {
		// 	Color_LED(0, 255, 0);//green
		// }
        // else if(test == 2)
		// {
		// 	Color_LED(0, 0, 255);//blue
		// }
        // else if(test == 3)
		// {
		// 	Color_LED(liangdu, 0, 0);//半亮red //�?以调节亮�?
		// }
		// else if(test == 4) 
		// {
		// 	Color_Wipe(0  , 255, 0, time);//�?以调节时�?
		// 	test = 0;
		// }
        // else if(test == 5)
        // {
		// 	//�?定义颜色流水�?, Color_Wipe (Time);
		// 	//每个�?的�?�色�?以自定义,�?改Time改变流水一圈的速度
		// 	//�?改�?�色需要到WS2812B.c文件中uint8_t color_sequence [LED_NUM] [3]处修�?
		// 	Color_Wipe_DIY(250);    //
		// 	test = 0;
		// }
        // else if(test == 6)
        // {
		// 	//全亮颜色渐变
		// 	//Simple_Fade (255, 0, 0, 0, 255, 0, 20); // 红色 --- 绿色 ---20ms
			
		// 	// 红色-绿色
		// 	Simple_Fade (255, 0, 0, 0, 255, 0, 20); // 起�?�红 // �?标绿 // 每�?�延�?20ms
		// 	delay_1ms(500); //间隔时间
			
		// 	// 绿色-蓝色
		// 	Simple_Fade (0, 255, 0, 0, 0, 255, 20); // 起�?�绿 // �?标蓝 // 每�?�延�?20ms
		// 	delay_1ms(500); //间隔时间
			
		// 	// 蓝色-白色
		// 	Simple_Fade (0, 0, 255, 255, 255, 255, 20); // 起�?�蓝 // �?标白 // 每�?�延�?20ms
		// 	delay_1ms(500); //间隔时间
			
		// 	// 白色-红色
		// 	Simple_Fade (255, 255, 255, 255, 0, 0, 20); // 起�?�白 // �?标红 // 每�?�延�?20ms
		// 	delay_1ms(500); //间隔时间
			
		// 	//test = 0;
		// }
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
            u8Gu8TaskDelayTimeTab[0] = DF_TASK1_TIMER;                  //运�?�完一次，重新计时  1*1ms=5ms
        }
        if(u8Gu8TaskDelayRunTab[1])   							        //5ms
        {
			KeyScan();
            Timer5msProFunction();
            u8Gu8TaskDelayRunTab[1] = 0x00;
            u8Gu8TaskDelayTimeTab[1] = DF_TASK2_TIMER;                  //运�?�完一次，重新计时 5*1ms=5ms
        }					
        if(u8Gu8TaskDelayRunTab[2])   							        //10ms
        {
            Timer10msProFunction();
            u8Gu8TaskDelayRunTab[2] = 0x00;
            u8Gu8TaskDelayTimeTab[2] = DF_TASK3_TIMER;                  //运�?�完一次，重新计时   10*1ms=10ms		 
        }
        if(u8Gu8TaskDelayRunTab[3])   							        //25ms
        {			   
            Timer25msProFunction();
            u8Gu8TaskDelayRunTab[3] = 0x00;
            u8Gu8TaskDelayTimeTab[3] = DF_TASK4_TIMER;                  //运�?�完一次，重新计时     25*1ms=25ms		 
        }
        if(u8Gu8TaskDelayRunTab[4])   							        //50ms
        {   
            Timer50msProFunction();
            u8Gu8TaskDelayRunTab[4] = 0x00;
            u8Gu8TaskDelayTimeTab[4] = DF_TASK5_TIMER;                  //运�?�完一次，重新计时      50*1ms=50ms 
        }
        if(u8Gu8TaskDelayRunTab[5])   							        //100ms
        {   
            Timer100msProFunction();

            // 周期性变�?
            g_var1++;
            g_var2 = (g_var2 + 2) % 100; // 举例，g_var2�?100ms�?2，循�?�?100

            u8Gu8TaskDelayRunTab[5] = 0x00;
            u8Gu8TaskDelayTimeTab[5] = DF_TASK6_TIMER;                  //运�?�完一次，重新计时       100*1ms=100ms 	   
        }
	}
}


/****************************End*****************************/
