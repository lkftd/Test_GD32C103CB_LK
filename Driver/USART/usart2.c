/******************************************************************************
    文件名:   uart3.c
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"

uint8_t u8Uart2TxBuffer[DF_UART2_REC_BUF_LEN];      //串口2发送缓冲区
uint8_t u8Uart2RxBuffer[DF_UART2_REC_BUF_LEN];      //串口2接收缓冲区
void Uart2DmaRxInit(void);
void Uart2DmaTxInit(void);
uint8_t u8Uart2SendFinish = 0;
uint8_t u8Uart2SendOverTimeCount=0;                        //发送超时计时
#define USART2_DATA_ADDRESS    ((uint32_t)&USART_DATA(USART2))

uint8_t uart2_tx_flag = 0x00;
uint8_t uart2_wait_tx_flag = 0x00;

#if 1
#pragma import(__use_no_semihosting)             
//标准库需要的支持函数                 
struct __FILE 
{ 
	int handle; 
}; 

FILE __stdout;       
//定义_sys_exit()以避免使用半主机模式    
void _sys_exit(int x) 
{ 
	x = x; 
} 
void _ttywrch(int ch)
{
	ch = ch;
} 
//重定义fputc函数 
int fputc(int ch, FILE *f)
{
    usart_data_transmit(USART2, (uint8_t)ch);
    while(RESET == usart_flag_get(USART2, USART_FLAG_TC));
    return ch;
}
int fgetc(FILE *f)
{
	while(usart_flag_get(USART2, USART_FLAG_RBNE) == RESET);
	/* Read one byte from the receive data register */
	return (int)usart_data_receive(USART2);	
}
#endif 
//-----------------------------------------------------------
//Description    : Uart3初始化配置
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Uart2Init(uint32_t u32baud)
{
    rcu_periph_clock_enable(RCU_GPIOB);    // 使能GPIO时钟
    rcu_periph_clock_enable(RCU_USART2);   // 使能串口时钟
    gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_10);  // 发送引脚初始化 TX
    gpio_init(GPIOB, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_11);  // 接收引脚初始化  RX
    usart_deinit(USART2);    												// 串口复位
    usart_word_length_set(USART2, USART_WL_8BIT);  	// 字长
    usart_stop_bit_set(USART2, USART_STB_1BIT);    	// 停止位
    usart_parity_config(USART2, USART_PM_NONE);
    usart_baudrate_set(USART2, u32baud);     				// 波特率

    usart_hardware_flow_rts_config(USART2, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART2, USART_CTS_DISABLE);

    usart_receive_config(USART2, USART_RECEIVE_ENABLE);     // 接收使能
    usart_transmit_config(USART2, USART_TRANSMIT_ENABLE);   // 发送使能

    usart_dma_receive_config(USART2, USART_RECEIVE_DMA_ENABLE);
    usart_dma_transmit_config(USART2, USART_TRANSMIT_DMA_ENABLE);

    usart_enable(USART2);           											//串口使能
    nvic_irq_enable(USART2_IRQn, 6, 0);	   				 						//串口中断配置
    usart_interrupt_enable(USART2, USART_INT_IDLE);								//串口接空闲中断
    usart_interrupt_disable(USART2, USART_INT_TC);								//
    usart_interrupt_disable(USART2, USART_INT_RBNE);

    //DMA收发初始配置
    Uart2DmaRxInit();              				                                //串口1DMA接收初始化
    Uart2DmaTxInit();                                                           //串口1DMA发送初始化

}
//-----------------------------------------------------------
//Description    : Uart3 DMA接收初始化配置
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Uart2DmaRxInit(void)
{
    dma_parameter_struct dma_init_struct;
	rcu_periph_clock_enable(RCU_DMA0);
	dma_deinit(DMA0, DMA_CH2);
	dma_init_struct.direction = DMA_PERIPHERAL_TO_MEMORY;
	dma_init_struct.memory_addr = (uint32_t)u8Uart2RxBuffer;
	dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
	dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;
	dma_init_struct.number = DF_UART2_REC_BUF_LEN;
	dma_init_struct.periph_addr = USART2_DATA_ADDRESS;
	dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
	dma_init_struct.periph_width = DMA_MEMORY_WIDTH_8BIT;
	dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
	
	dma_init(DMA0, DMA_CH2, &dma_init_struct);
	dma_channel_enable(DMA0, DMA_CH2);
	
	dma_circulation_disable(DMA0, DMA_CH2);           						/* 关闭DMA循环模式 */
    dma_memory_to_memory_disable(DMA0, DMA_CH2);    						/* DMA内存到内存模式不开启 */
    usart_dma_receive_config(USART2, USART_CTL2_DENR);    
}
//-----------------------------------------------------------
//Description    : Uart3 DMA发送初始化配置
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Uart2DmaTxInit(void)
{
    dma_parameter_struct dma_init_struct;
	rcu_periph_clock_enable(RCU_DMA0);
	dma_deinit(DMA0, DMA_CH1);
	dma_init_struct.direction = DMA_MEMORY_TO_PERIPHERAL;
	dma_init_struct.memory_addr = (uint32_t)u8Uart2TxBuffer;;
	dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
	dma_init_struct.number = DF_UART2_REC_BUF_LEN;
	dma_init_struct.periph_addr = USART2_DATA_ADDRESS;
	dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
	dma_init_struct.periph_width = DMA_MEMORY_WIDTH_8BIT;
	dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
	dma_init(DMA0, DMA_CH1, &dma_init_struct);
	dma_circulation_disable(DMA0, DMA_CH1);
	dma_channel_enable(DMA0, DMA_CH1);	
	
	dma_circulation_disable(DMA0, DMA_CH1);					//循环模式禁用
    dma_memory_to_memory_disable(DMA0, DMA_CH1);				//通道3   USART0_TX
	
	dma_interrupt_enable(DMA0, DMA_CH1, DMA_CHXCTL_FTFIE);		//使用全传输完成中断
	nvic_irq_enable(DMA0_Channel1_IRQn, 2, 0);            	//设置中断优先级
}
//-----------------------------------------------------------
//Description    : Uart3 DMA发送函数
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Uart2DMASendFunction(uint8_t *u8buf, uint16_t u16Len)
{
     uint8_t wait_uart2_tx_finsh_count = 0x00;
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	while(uart2_wait_tx_flag == 0x01 && wait_uart2_tx_finsh_count < 10)								//等待发送完成超时判断
	{
		wait_uart2_tx_finsh_count ++;
		__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	}
	dma_channel_disable(DMA0, DMA_CH1);
	dma_flag_clear(DMA0, DMA_CH1, DMA_FLAG_FTF);
	memcpy(u8Uart2TxBuffer, u8buf, u16Len);      														//将待发送数据拷贝到发送缓冲区	
	dma_memory_address_config(DMA0, DMA_CH1,(uint32_t)u8Uart2TxBuffer);	    //设置要发送数据的内存地址
	dma_transfer_number_config(DMA0, DMA_CH1, u16Len);						//发送数据长度
	dma_channel_enable(DMA0, DMA_CH1);
	usart_dma_transmit_config(USART2, USART_TRANSMIT_DMA_ENABLE);
	uart2_wait_tx_flag = 0x01;     	 
			
}
//-----------------------------------------------------------
//Description    : Uart3 DMA发送中服务程序
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void DMA0_Channel1_IRQHandler(void)  
{  
                                                                            //清除标志位  
    //uint32_t ulReturn;
	if(dma_interrupt_flag_get(DMA0, DMA_CH1, DMA_INT_FLAG_FTF))  			//获取传输完成标志位
	{     
		dma_interrupt_flag_clear(DMA0, DMA_CH1, DMA_FLAG_FTF);   			//清中断标志位
		uart2_tx_flag = 0x01;	                                     								//发送完成标志，启动延时转换RS485接收模式
		uart2_wait_tx_flag = 0x00;                                 									//发送完成，等待标志位清零
	}	
}
//-----------------------------------------------------------
//Description    : Uart3 接收中断服务程序
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void USART2_IRQHandler(void)
{
    uint16_t u16RceLen = 0;
    if(RESET != usart_interrupt_flag_get(USART2, USART_INT_FLAG_IDLE))
	{					
		usart_interrupt_flag_clear(USART2,USART_INT_FLAG_IDLE);    		/* 清除空闲中断标志位 */
        usart_data_receive(USART2);                                		/* 清除接收完成标志位 */
        dma_channel_disable(DMA0, DMA_CH2);  
		u16RceLen = DF_UART2_REC_BUF_LEN - dma_transfer_number_get(DMA0, DMA_CH2);

		dma_memory_address_config(DMA0, DMA_CH2,(uint32_t)u8Uart2RxBuffer);
		dma_transfer_number_config(DMA0,DMA_CH2,sizeof(u8Uart2RxBuffer));
		dma_flag_clear(DMA0, DMA_CH2, DMA_FLAG_FTF);
		dma_channel_enable(DMA0, DMA_CH2);	
	}
    if(RESET != usart_interrupt_flag_get(USART2, USART_INT_FLAG_TC))									//发送完成中断	
	{
		usart_interrupt_flag_clear(USART2,USART_INT_FLAG_TC);    										// 清除发送完成中断标志位 */									
	}
}


