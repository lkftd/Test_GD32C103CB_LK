/******************************************************************************
    文件名:   uart1.c
    版本 :   v1.0
    作者  :   安诺科技 
    修改日期：20290608
    淘宝店连接：https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"
uint8_t  u8Uart0TxBuffer[DF_UART0_REC_BUF_LEN];      //串口0发送缓冲区
uint8_t  u8Uart0RxBuffer[DF_UART0_REC_BUF_LEN];      //串口0接收缓冲区
void Uart0DmaRxInit(void);
void Uart0DmaTxInit(void);
uint8_t u8Uart0SendFinish = 0;
uint8_t u8Uart0SendFinishFlag=0;
uint8_t u8Uart0SendOverTimeCount=0;                       //发送超时计时

#define USART0_DATA_ADDRESS    ((uint32_t)&USART_DATA(USART0))
  uint8_t uart0_tx_flag = 0x00;
uint8_t uart0_wait_tx_flag = 0x00;
//-----------------------------------------------------------
//Description    : Uart1初始化配置
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Uart0Init(uint32_t u32bound)
{ 
    rcu_periph_clock_enable(RCU_GPIOB);    										// 使能GPIO时钟
    rcu_periph_clock_enable(RCU_USART0);   										// 使能串口时钟
	rcu_periph_clock_enable(RCU_AF);
	
	 gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6);  // 发送引脚初始化 TX
    gpio_init(GPIOB, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_7);  // 接收引脚初始化  RX
	gpio_pin_remap_config(GPIO_USART0_REMAP, ENABLE);
    
    usart_deinit(USART0);    													// 串口复位
    usart_word_length_set(USART0, USART_WL_8BIT);  								// 字长
    usart_stop_bit_set(USART0, USART_STB_1BIT);    								// 停止位
    usart_parity_config(USART0, USART_PM_NONE);
    usart_baudrate_set(USART0, u32bound);     									// 波特率

    usart_hardware_flow_rts_config(USART0, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART0, USART_CTS_DISABLE);

    usart_receive_config(USART0, USART_RECEIVE_ENABLE);     					// 接收使能
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);   					// 发送使能

    usart_dma_receive_config(USART0, USART_RECEIVE_DMA_ENABLE);
    usart_dma_transmit_config(USART0, USART_TRANSMIT_DMA_ENABLE);

    usart_enable(USART0);           											//串口使能
    nvic_irq_enable(USART0_IRQn, 6, 0);	   				 						//串口中断配置
    usart_interrupt_enable(USART0, USART_INT_IDLE);								//串口接空闲中断
	usart_interrupt_enable(USART0, USART_INT_TC);								//串口接空闲中断


    //DMA收发初始配置
    Uart0DmaRxInit();              				                                //串口1DMA接收初始化
    Uart0DmaTxInit();                                                           //串口1DMA发送初始化
	RS485A_RX_ENABLE();

}
//-----------------------------------------------------------
//Description    : Uart1 DMA接收初始化配置
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Uart0DmaRxInit(void)
{
    dma_parameter_struct dma_init_struct;
	rcu_periph_clock_enable(RCU_DMA0);
	dma_deinit(DMA0, DMA_CH4);
	dma_init_struct.direction = DMA_PERIPHERAL_TO_MEMORY;
	dma_init_struct.memory_addr = (uint32_t)u8Uart0RxBuffer;
	dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
	dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;
	dma_init_struct.number = DF_UART0_REC_BUF_LEN;
	dma_init_struct.periph_addr = USART0_DATA_ADDRESS;
	dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
	dma_init_struct.periph_width = DMA_MEMORY_WIDTH_8BIT;
	dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
	
	dma_init(DMA0, DMA_CH4, &dma_init_struct);
	dma_channel_enable(DMA0, DMA_CH4);
	
	dma_circulation_disable(DMA0, DMA_CH4);           						/* 关闭DMA循环模式 */
    dma_memory_to_memory_disable(DMA0, DMA_CH4);    						/* DMA内存到内存模式不开启 */
    usart_dma_receive_config(USART0, USART_CTL2_DENR);    
}
//-----------------------------------------------------------
//Description    : Uart1 DMA发送初始化配置
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
 void Uart0DmaTxInit(void)
{
    dma_parameter_struct dma_init_struct;
	rcu_periph_clock_enable(RCU_DMA0);
	dma_deinit(DMA0, DMA_CH3);
	dma_init_struct.direction = DMA_MEMORY_TO_PERIPHERAL;
	dma_init_struct.memory_addr = (uint32_t)u8Uart0TxBuffer;
	dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
	dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;
	dma_init_struct.number = DF_UART0_REC_BUF_LEN;
	dma_init_struct.periph_addr = USART0_DATA_ADDRESS;
	dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
	dma_init_struct.periph_width = DMA_MEMORY_WIDTH_8BIT;
	dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
	dma_init(DMA0, DMA_CH3, &dma_init_struct);
	dma_circulation_disable(DMA0, DMA_CH3);
	dma_channel_enable(DMA0, DMA_CH3);	
	
	dma_circulation_disable(DMA0, DMA_CH3);					//循环模式禁用
    dma_memory_to_memory_disable(DMA0, DMA_CH3);				//通道3   USART0_TX
	
	dma_interrupt_enable(DMA0, DMA_CH3, DMA_CHXCTL_FTFIE);		//使用全传输完成中断
	nvic_irq_enable(DMA0_Channel3_IRQn, 2, 0);            	//设置中断优先级
}

//-----------------------------------------------------------
//Description    : Uart1 DMA发送函数
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Uart0DMASendFunction(uint8_t *u8buf, uint16_t u16Len)
{
    uint8_t wait_uart0_tx_finsh_count = 0x00;
	RS485A_TX_ENABLE();
	__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	while(uart0_wait_tx_flag == 0x01 && wait_uart0_tx_finsh_count < 10)								//等待发送完成超时判断
	{
		wait_uart0_tx_finsh_count ++;
		__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	}
	dma_channel_disable(DMA0, DMA_CH3);
	dma_flag_clear(DMA0, DMA_CH3, DMA_FLAG_FTF);
	memcpy(u8Uart0TxBuffer, u8buf, u16Len);      														//将待发送数据拷贝到发送缓冲区	
	dma_memory_address_config(DMA0, DMA_CH3,(uint32_t)u8Uart0TxBuffer);	    //设置要发送数据的内存地址
	dma_transfer_number_config(DMA0, DMA_CH3, u16Len);						//发送数据长度
	dma_channel_enable(DMA0, DMA_CH3);
	usart_dma_transmit_config(USART0, USART_TRANSMIT_DMA_ENABLE);
	uart0_wait_tx_flag = 0x01;     	 
}
//------------------------------------------------------------------------------
//Description    : DMA1 CH3发送中断
//Input          : None
//Output         : None
//Author         : any at 2023/07/20
//Note(s)        : None
//------------------------------------------------------------------------------
void DMA0_Channel3_IRQHandler(void)
{
	//uint32_t ulReturn;
	if(dma_interrupt_flag_get(DMA0, DMA_CH3, DMA_INT_FLAG_FTF))  			//获取传输完成标志位
	{     
		dma_interrupt_flag_clear(DMA0, DMA_CH3, DMA_FLAG_FTF);   			//清中断标志位
		uart0_tx_flag = 0x01;	                                     								//发送完成标志，启动延时转换RS485接收模式
		uart0_wait_tx_flag = 0x00;                                 									//发送完成，等待标志位清零
	}													// 退出临界	
}
//-----------------------------------------------------------
//Description    : Uart1 接收中断服务程序
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void USART0_IRQHandler(void)                								    //串口1中断服务程序
 {
	uint16_t u16RceLen = 0;
	if(RESET != usart_interrupt_flag_get(USART0, USART_INT_FLAG_IDLE))
	{					
		usart_interrupt_flag_clear(USART0,USART_INT_FLAG_IDLE);    		/* 清除空闲中断标志位 */
		usart_data_receive(USART0);                                		/* 清除接收完成标志位 */
		dma_channel_disable(DMA0, DMA_CH4);  
		u16RceLen = DF_UART0_REC_BUF_LEN - dma_transfer_number_get(DMA0, DMA_CH4);
		
		Uart0DMASendFunction(u8Uart0RxBuffer,u16RceLen);

		
		dma_memory_address_config(DMA0, DMA_CH4,(uint32_t)u8Uart0RxBuffer);
		dma_transfer_number_config(DMA0,DMA_CH4,sizeof(u8Uart0RxBuffer));
		dma_flag_clear(DMA0, DMA_CH4, DMA_FLAG_FTF);
		dma_channel_enable(DMA0, DMA_CH4);	
	}
	if(RESET != usart_interrupt_flag_get(USART0, USART_INT_FLAG_TC))									//发送完成中断	
	{
		RS485A_RX_ENABLE();
		usart_interrupt_flag_clear(USART0,USART_INT_FLAG_TC);    										// 清除发送完成中断标志位 */									
	}
}
