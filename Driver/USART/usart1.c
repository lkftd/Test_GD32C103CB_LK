/******************************************************************************
    ÎÄ¼þÃû:   uart1.c
    °æ±¾ :   v1.0
    ×÷Õß  :   °²Åµ¿Æ¼¼ 
    ÐÞ¸ÄÈÕÆÚ£º20290608
    ÌÔ±¦µêÁ¬½Ó£ºhttps://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"
uint8_t  u8Uart1TxBuffer[DF_UART1_REC_BUF_LEN];      //´®¿Ú0·¢ËÍ»º³åÇø
uint8_t  u8Uart1RxBuffer[DF_UART1_REC_BUF_LEN];      //´®¿Ú0½ÓÊÕ»º³åÇø
void Uart1DmaRxInit(void);
void Uart1DmaTxInit(void);
//uint8_t u8Uart0SendFinish = 0;
//uint8_t u8Uart0SendFinishFlag=0;
uint8_t u8Uart1SendOverTimeCount=0;                       //·¢ËÍ³¬Ê±¼ÆÊ±

#define USART1_DATA_ADDRESS    ((uint32_t)&USART_DATA(USART1))
  uint8_t uart1_tx_flag = 0x00;
uint8_t uart1_wait_tx_flag = 0x00;
#if 1
#pragma import(__use_no_semihosting)             
//��׼����Ҫ��֧�ֺ���                 
struct __FILE 
{ 
	int handle; 
}; 

FILE __stdout;       
//����_sys_exit()�Ա���ʹ�ð�����ģʽ    
void _sys_exit(int x) 
{ 
	x = x; 
} 
void _ttywrch(int ch)
{
	ch = ch;
} 
int fputc(int ch, FILE *f)
{
    usart_data_transmit(USART1, (uint8_t)ch);
    while(RESET == usart_flag_get(USART1, USART_FLAG_TC));
    return ch;
}
int fgetc(FILE *f)
{
	while(usart_flag_get(USART1, USART_FLAG_RBNE) == RESET);
	/* Read one byte from the receive data register */
	return (int)usart_data_receive(USART1);	
}
#endif 
//-----------------------------------------------------------
//Description    : Uart1³õÊ¼»¯ÅäÖÃ
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Uart1Init(uint32_t u32bound)
{ 
    rcu_periph_clock_enable(RCU_GPIOA);    										// Ê¹ÄÜGPIOÊ±ÖÓ
    rcu_periph_clock_enable(RCU_USART1);   										// Ê¹ÄÜ´®¿ÚÊ±ÖÓ
	//rcu_periph_clock_enable(RCU_AF);
	
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);  			// �������ų�ʼ�� TX
    gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_3);  	// �������ų�ʼ��  RX
   
    usart_deinit(USART1);    													// ´®¿Ú¸´Î»
    usart_word_length_set(USART1, USART_WL_8BIT);  								// ×Ö³¤
    usart_stop_bit_set(USART1, USART_STB_1BIT);    								// Í£Ö¹Î»
    usart_parity_config(USART1, USART_PM_NONE);
    usart_baudrate_set(USART1, u32bound);     									// ²¨ÌØÂÊ

    usart_hardware_flow_rts_config(USART1, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART1, USART_CTS_DISABLE);

    usart_receive_config(USART1, USART_RECEIVE_ENABLE);     					// ½ÓÊÕÊ¹ÄÜ
    usart_transmit_config(USART1, USART_TRANSMIT_ENABLE);   					// ·¢ËÍÊ¹ÄÜ

    usart_dma_receive_config(USART1, USART_RECEIVE_DMA_ENABLE);
    usart_dma_transmit_config(USART1, USART_TRANSMIT_DMA_ENABLE);

    usart_enable(USART1);           											//´®¿ÚÊ¹ÄÜ
    nvic_irq_enable(USART1_IRQn, 6, 0);	   				 						//´®¿ÚÖÐ¶ÏÅäÖÃ
    usart_interrupt_enable(USART1, USART_INT_IDLE);								//´®¿Ú½Ó¿ÕÏÐÖÐ¶Ï
	usart_interrupt_enable(USART1, USART_INT_TC);								//´®¿Ú½Ó¿ÕÏÐÖÐ¶Ï
	usart_interrupt_disable(USART1, USART_INT_TC);    
	usart_interrupt_disable(USART1, USART_INT_RBNE);
    //DMAÊÕ·¢³õÊ¼ÅäÖÃ
    Uart1DmaRxInit();              				                                //´®¿Ú1DMA½ÓÊÕ³õÊ¼»¯
    Uart1DmaTxInit();                                                           //´®¿Ú1DMA·¢ËÍ³õÊ¼»¯
	//RS485A_RX_ENABLE();

}
//-----------------------------------------------------------
//Description    : Uart1 DMA½ÓÊÕ³õÊ¼»¯ÅäÖÃ
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Uart1DmaRxInit(void)
{
    dma_parameter_struct dma_init_struct;
	rcu_periph_clock_enable(RCU_DMA0);
	dma_deinit(DMA0, DMA_CH5);
	dma_init_struct.direction = DMA_PERIPHERAL_TO_MEMORY;
	dma_init_struct.memory_addr = (uint32_t)u8Uart1RxBuffer;
	dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
	dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;
	dma_init_struct.number = DF_UART1_REC_BUF_LEN;
	dma_init_struct.periph_addr = USART1_DATA_ADDRESS;
	dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
	dma_init_struct.periph_width = DMA_MEMORY_WIDTH_8BIT;
	dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
	
	dma_init(DMA0, DMA_CH5, &dma_init_struct);
	dma_channel_enable(DMA0, DMA_CH5);
	
	dma_circulation_disable(DMA0, DMA_CH5);           						/* ¹Ø±ÕDMAÑ­»·Ä£Ê½ */
    dma_memory_to_memory_disable(DMA0, DMA_CH5);    						/* DMAÄÚ´æµ½ÄÚ´æÄ£Ê½²»¿ªÆô */
    usart_dma_receive_config(USART1, USART_CTL2_DENR);    
}
//-----------------------------------------------------------
//Description    : Uart1 DMA·¢ËÍ³õÊ¼»¯ÅäÖÃ
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
 void Uart1DmaTxInit(void)
{
    dma_parameter_struct dma_init_struct;
	rcu_periph_clock_enable(RCU_DMA0);
	dma_deinit(DMA0, DMA_CH6);
	dma_init_struct.direction = DMA_MEMORY_TO_PERIPHERAL;
	dma_init_struct.memory_addr = (uint32_t)u8Uart1TxBuffer;
	dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
	dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;
	dma_init_struct.number = DF_UART1_REC_BUF_LEN;
	dma_init_struct.periph_addr = USART1_DATA_ADDRESS;
	dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
	dma_init_struct.periph_width = DMA_MEMORY_WIDTH_8BIT;
	dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
	dma_init(DMA0, DMA_CH6, &dma_init_struct);
	dma_circulation_disable(DMA0, DMA_CH6);
	dma_channel_enable(DMA0, DMA_CH6);	
	
	dma_circulation_disable(DMA0, DMA_CH6);					//Ñ­»·Ä£Ê½½ûÓÃ
    dma_memory_to_memory_disable(DMA0, DMA_CH6);				//Í¨µÀ3   USART0_TX
	
	dma_interrupt_enable(DMA0, DMA_CH6, DMA_CHXCTL_FTFIE);		//Ê¹ÓÃÈ«´«ÊäÍê³ÉÖÐ¶Ï
	nvic_irq_enable(DMA0_Channel6_IRQn, 2, 0);            	//ÉèÖÃÖÐ¶ÏÓÅÏÈ¼¶
}

//-----------------------------------------------------------
//Description    : Uart1 DMA·¢ËÍº¯Êý
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Uart1DMASendFunction(uint8_t *u8buf, uint16_t u16Len)
{
    uint8_t wait_uart1_tx_finsh_count = 0x00;
	//RS485A_TX_ENABLE();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	while(uart1_wait_tx_flag == 0x01 && wait_uart1_tx_finsh_count < 10)								//µÈ´ý·¢ËÍÍê³É³¬Ê±ÅÐ¶Ï
	{
		wait_uart1_tx_finsh_count ++;
		__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	}
	dma_channel_disable(DMA0, DMA_CH6);
	dma_flag_clear(DMA0, DMA_CH6, DMA_FLAG_FTF);
	memcpy(u8Uart1TxBuffer, u8buf, u16Len);      														//½«´ý·¢ËÍÊý¾Ý¿½±´µ½·¢ËÍ»º³åÇø	
	dma_memory_address_config(DMA0, DMA_CH6,(uint32_t)u8Uart1TxBuffer);	    //ÉèÖÃÒª·¢ËÍÊý¾ÝµÄÄÚ´æµØÖ·
	dma_transfer_number_config(DMA0, DMA_CH6, u16Len);						//·¢ËÍÊý¾Ý³¤¶È
	dma_channel_enable(DMA0, DMA_CH6);
	usart_dma_transmit_config(USART1, USART_TRANSMIT_DMA_ENABLE);
	uart1_wait_tx_flag = 0x01;     	 
}
//------------------------------------------------------------------------------
//Description    : DMA1 CH3·¢ËÍÖÐ¶Ï
//Input          : None
//Output         : None
//Author         : any at 2023/07/20
//Note(s)        : None
//------------------------------------------------------------------------------
void DMA0_Channel6_IRQHandler(void)
{
	//uint32_t ulReturn;
	if(dma_interrupt_flag_get(DMA0, DMA_CH6, DMA_INT_FLAG_FTF))  			//»ñÈ¡´«ÊäÍê³É±êÖ¾Î»
	{     
		dma_interrupt_flag_clear(DMA0, DMA_CH6, DMA_FLAG_FTF);   			//ÇåÖÐ¶Ï±êÖ¾Î»
		uart1_tx_flag = 0x01;	                                     								//·¢ËÍÍê³É±êÖ¾£¬Æô¶¯ÑÓÊ±×ª»»RS485½ÓÊÕÄ£Ê½
		uart1_wait_tx_flag = 0x00;                                 									//·¢ËÍÍê³É£¬µÈ´ý±êÖ¾Î»ÇåÁã
	}													// ÍË³öÁÙ½ç	
}
//-----------------------------------------------------------
//Description    : Uart1 ½ÓÊÕÖÐ¶Ï·þÎñ³ÌÐò
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void USART1_IRQHandler(void)                								    //´®¿Ú1ÖÐ¶Ï·þÎñ³ÌÐò
 {
	uint16_t u16RceLen = 0;
	if(RESET != usart_interrupt_flag_get(USART1, USART_INT_FLAG_IDLE))
	{					
		usart_interrupt_flag_clear(USART1,USART_INT_FLAG_IDLE);    		/* Çå³ý¿ÕÏÐÖÐ¶Ï±êÖ¾Î» */
		usart_data_receive(USART1);                                		/* Çå³ý½ÓÊÕÍê³É±êÖ¾Î» */
		dma_channel_disable(DMA0, DMA_CH5);  
		u16RceLen = DF_UART1_REC_BUF_LEN - dma_transfer_number_get(DMA0, DMA_CH5);
		
		//Uart1DMASendFunction(u8Uart1RxBuffer,u16RceLen);

        dma_memory_address_config(DMA0, DMA_CH5,(uint32_t)u8Uart1RxBuffer);
        dma_transfer_number_config(DMA0,DMA_CH5,sizeof(u8Uart1RxBuffer));
        dma_flag_clear(DMA0, DMA_CH5, DMA_FLAG_FTF);
        dma_channel_enable(DMA0, DMA_CH5);	
    }

    // ������������ж�
    if(RESET != usart_interrupt_flag_get(USART1, USART_INT_FLAG_TC))									
    {
        // �л�RS485Ϊ����ģʽ
        //RS485B_RX_ENABLE();
        // �����������жϱ�־λ
        usart_interrupt_flag_clear(USART1,USART_INT_FLAG_TC);    										
    }
}
