/******************************************************************************
    �ļ���:   uart2.c
    �汾 :   v1.0
    ����  :   ��ŵ�Ƽ� 
    �޸����ڣ�20290608
    �Ա������ӣ�https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"
uint8_t u8Uart0TxBuffer[DF_UART0_REC_BUF_LEN];      //����2���ͻ�����
uint8_t u8Uart0RxBuffer[DF_UART0_REC_BUF_LEN];      //����2���ջ�����
void Uart0DmaRxInit(void);
void Uart0DmaTxInit(void);
//uint8_t u8Uart1SendFinish = 0;
//uint8_t u8Uart1SendFinishFlag=0;
uint8_t u8Uart0SendOverTimeCount=0;          //���ͳ�ʱ��ʱ
#define USART0_DATA_ADDRESS    ((uint32_t)&USART_DATA(USART0))
  uint8_t uart0_tx_flag = 0x00;
uint8_t uart0_wait_tx_flag = 0x00;

// 在usart1.c中添加分段发送相关定义
#define CAN_STD_DATA_LEN    8    // 标准CAN数据长度
#define CANFD_DATA_LEN      64   // CANFD数据长度
#define SEGMENT_FLAG_BIT    7    // 分段标记位
#define SEGMENT_TYPE_BITS   5    // 分段类型起始位
#define SEGMENT_COUNT_BITS  0    // 分段计数器起始位

// 分段类型定义
#define SEGMENT_TYPE_FIRST  0x00  // 第一段
#define SEGMENT_TYPE_MIDDLE 0x01  // 中间段
#define SEGMENT_TYPE_LAST   0x02  // 最后一段
#define SEGMENT_TYPE_SINGLE 0x03  // 单独报文

//-----------------------------------------------------------
//Description    : Uart2ʼ������
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Uart0Init(uint32_t u32baud)
{
    rcu_periph_clock_enable(RCU_GPIOA);    // ʹ��GPIOʱ��
	rcu_periph_clock_enable(RCU_GPIOB); 
    rcu_periph_clock_enable(RCU_USART0);   // ʹ�ܴ���ʱ��
	rcu_periph_clock_enable(RCU_AF);
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);  			// �������ų�ʼ�� TX
    gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_10);  	// �������ų�ʼ��  RX
	gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);
	//gpio_pin_remap_config(GPIO_USART0_REMAP, ENABLE);
    usart_deinit(USART0);    												// ���ڸ�λ
    usart_word_length_set(USART0, USART_WL_8BIT);  	// �ֳ�
    usart_stop_bit_set(USART0, USART_STB_1BIT);    	// ֹͣλ
    usart_parity_config(USART0, USART_PM_NONE);
    usart_baudrate_set(USART0, u32baud);     				// ������

    usart_hardware_flow_rts_config(USART0, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART0, USART_CTS_DISABLE);

    usart_receive_config(USART0, USART_RECEIVE_ENABLE);     // ����ʹ��
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);   // ����ʹ��

    usart_dma_receive_config(USART0, USART_RECEIVE_DMA_ENABLE);
    usart_dma_transmit_config(USART0, USART_TRANSMIT_DMA_ENABLE);
	//usart_interrupt_disable(USART0, USART_INT_RBNE);

    usart_enable(USART0);           								//����ʹ��
    nvic_irq_enable(USART0_IRQn, 6, 0);	   				 	//�����ж�����
    usart_interrupt_enable(USART0, USART_INT_IDLE);	//���ڽӿ����ж�
	usart_interrupt_enable(USART0, USART_INT_TC);
	//usart_enable(USART0);       
//    //DMA�շ���ʼ����
    Uart0DmaRxInit();
    Uart0DmaTxInit();
	RS485A_RX_ENABLE();

}
//-----------------------------------------------------------
//Description    : Uart2 DMA���ճ�ʼ������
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
	
	dma_circulation_disable(DMA0, DMA_CH4);           						/* �ر�DMAѭ��ģʽ */
    dma_memory_to_memory_disable(DMA0, DMA_CH4);    						/* DMA�ڴ浽�ڴ�ģʽ������ */
    usart_dma_receive_config(USART0, USART_CTL2_DENR);    
}
//-----------------------------------------------------------
//Description    : Uart2 DMA���ͳ�ʼ������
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
	//dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;
	dma_init_struct.number = DF_UART0_REC_BUF_LEN;
	dma_init_struct.periph_addr = USART0_DATA_ADDRESS;
	dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
	dma_init_struct.periph_width = DMA_MEMORY_WIDTH_8BIT;
	dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
	dma_init(DMA0, DMA_CH3, &dma_init_struct);
	dma_circulation_disable(DMA0, DMA_CH3);
	dma_channel_enable(DMA0, DMA_CH3);	
	
	dma_circulation_disable(DMA0, DMA_CH3);					//ѭ��ģʽ����
    dma_memory_to_memory_disable(DMA0, DMA_CH3);				//ͨ��3   USART0_TX
	
	dma_interrupt_enable(DMA0, DMA_CH3, DMA_CHXCTL_FTFIE);		//ʹ��ȫ��������ж�
	nvic_irq_enable(DMA0_Channel3_IRQn, 2, 0);            	//�����ж����ȼ�
}
//-----------------------------------------------------------
//Description    : Uart2 DMA���ͺ���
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
	while(uart0_wait_tx_flag == 0x01 && wait_uart0_tx_finsh_count < 10)								//�ȴ�������ɳ�ʱ�ж�
	{
		wait_uart0_tx_finsh_count ++;
		__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();__NOP();
	}
	dma_channel_disable(DMA0, DMA_CH3);
	dma_flag_clear(DMA0, DMA_CH3, DMA_FLAG_FTF);
	memcpy(u8Uart0TxBuffer, u8buf, u16Len);      														//�����������ݿ��������ͻ�����	
	dma_memory_address_config(DMA0, DMA_CH3,(uint32_t)u8Uart0TxBuffer);	    //����Ҫ�������ݵ��ڴ��ַ
	dma_transfer_number_config(DMA0, DMA_CH3, u16Len);						//�������ݳ���
	dma_channel_enable(DMA0, DMA_CH3);
	usart_dma_transmit_config(USART0, USART_TRANSMIT_DMA_ENABLE);
	uart0_wait_tx_flag = 0x01;     	 
}
//-----------------------------------------------------------
//Description    : Uart2 DMA�����з������
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void DMA0_Channel3_IRQHandler(void)  
{  
    //uint32_t ulReturn;
	if(dma_interrupt_flag_get(DMA0, DMA_CH3, DMA_INT_FLAG_FTF))  			//��ȡ������ɱ�־λ
	{     
		dma_interrupt_flag_clear(DMA0, DMA_CH3, DMA_FLAG_FTF);   			//���жϱ�־λ
		uart0_tx_flag = 0x01;	                                     								//������ɱ�־��������ʱת��RS485����ģʽ
		uart0_wait_tx_flag = 0x00;                                 									//������ɣ��ȴ���־λ����
	}
    //�����ٴη���  
    //u8Uart1SendFinish = 0;
   // u8Uart1SendFinishFlag=1;
}
//-----------------------------------------------------------
//Description    : Uart2 �����жϷ������
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void USART0_IRQHandler(void)
{
    uint16_t u16RceLen = 0;
    uint16_t i = 0;
    can_trasnmit_message_struct transmit_message;
    uint8_t segment_count = 1;
    uint8_t segment_type;
    uint8_t max_data_len;
    
    // 处理空闲中断
    if(RESET != usart_interrupt_flag_get(USART0, USART_INT_FLAG_IDLE))
    {					
        // 清除空闲中断标志位
        usart_interrupt_flag_clear(USART0,USART_INT_FLAG_IDLE);    		
        // 清除接收完成标志位
        usart_data_receive(USART0);                                		
        // 禁用DMA接收通道
        dma_channel_disable(DMA0, DMA_CH4);  
        // 计算接收到的数据长度
        u16RceLen = DF_UART0_REC_BUF_LEN - dma_transfer_number_get(DMA0, DMA_CH4);
        u16RceLen = u16RceLen - 2 ;//2个字节的CRC16不在CAN总线上发送
        // 获取CAN模式
        if(can0_get_fd_flag() == 0)  // 标准CAN模式
        {
            max_data_len = CAN_STD_DATA_LEN;
        }
        else  // CANFD模式
        {
            max_data_len = CANFD_DATA_LEN;
        }
        
        // 计算需要发送的帧数
        uint16_t total_frames = (u16RceLen + max_data_len - 2) / (max_data_len - 1);
        
        // 分段发送数据
        for(i = 0; i < u16RceLen; i += (max_data_len - 1))
        {
            // 计算当前帧的数据长度
            uint8_t current_len = ((u16RceLen - i) >= (max_data_len - 1)) ? 
                                 (max_data_len - 1) : (u16RceLen - i);
            
            // 配置发送消息
            transmit_message.tx_ff = CAN_FF_STANDARD;  // 标准帧
            transmit_message.tx_ft = CAN_FT_DATA;      // 数据帧
            transmit_message.tx_dlen = current_len + 1;   // 使用最大数据长度8字节
            transmit_message.fd_flag = can0_get_fd_flag();
            transmit_message.fd_brs = transmit_message.fd_flag;
            transmit_message.fd_esi = 0;
            transmit_message.tx_sfid = 0x123456;
            
            // 设置分段信息
            if(total_frames == 1)  // 单独报文
            {
                segment_type = SEGMENT_TYPE_SINGLE;
                transmit_message.tx_data[0] = 0x00;  // 非分段报文
            }
            else  // 分段报文
            {
                if(i == 0)  // 第一段
                {
                    segment_type = SEGMENT_TYPE_FIRST;
                }
                else if(i + current_len >= u16RceLen)  // 最后一段
                {
                    segment_type = SEGMENT_TYPE_LAST;
                }
                else  // 中间段
                {
                    segment_type = SEGMENT_TYPE_MIDDLE;
                }
                
                // 设置分段标记和类型
                transmit_message.tx_data[0] = (1 << SEGMENT_FLAG_BIT) |  // 分段标记
                                            (segment_type << SEGMENT_TYPE_BITS) |  // 分段类型
                                            (segment_count << SEGMENT_COUNT_BITS);  // 分段计数
            }
            
            // 复制数据（从数据2开始）
            memcpy(&transmit_message.tx_data[1], &u8Uart0RxBuffer[i], current_len);
            //LK 解决CAN 发送ID经常发送变化的问题
            // transmit_message.tx_efid = 12345;											//��չIDʶ��
            // transmit_message.tx_ff= CAN_FF_EXTENDED;											//��չID����
            // transmit_message.tx_ft = CAN_FT_DATA;												//����֡
            // transmit_message.tx_dlen = FDCAN_DLC_BYTES_64;                      				 //���ݳ���
            // transmit_message.fd_esi = 0;            
            // transmit_message.fd_brs = 1;                  										//���������л�
            // transmit_message.fd_flag= 1;  

            // 将数据放入发送队列
            Can0TxInsQueue(transmit_message);
            
            // 更新分段计数器
            segment_count = (segment_count + 1) & 0x1F;  // 保持5位范围
        }
        
        // 重新配置DMA接收
        dma_memory_address_config(DMA0, DMA_CH4,(uint32_t)u8Uart0RxBuffer);
        dma_transfer_number_config(DMA0,DMA_CH4,sizeof(u8Uart0RxBuffer));
        dma_flag_clear(DMA0, DMA_CH4, DMA_FLAG_FTF);
        dma_channel_enable(DMA0, DMA_CH4);	
    }

    // 处理发送完成中断
    if(RESET != usart_interrupt_flag_get(USART0, USART_INT_FLAG_TC))									
    {
        // 切换RS485为接收模式
        RS485A_RX_ENABLE();
        // 清除发送完成中断标志位
        usart_interrupt_flag_clear(USART0,USART_INT_FLAG_TC);    										
    }
}

