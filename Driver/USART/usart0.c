/******************************************************************************
    �ļ���:   uart2.c
    �汾 :   v1.0
    ����  :   ��ŵ�Ƽ� 
    �޸����ڣ�20290608
    �Ա������ӣ�https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"
#include <stdio.h>
uint8_t u8Uart0TxBuffer[DF_UART0_REC_BUF_LEN];      //����2���ͻ�����
uint8_t u8Uart0RxBuffer[DF_UART0_REC_BUF_LEN];      //����2���ջ�����
static uint8_t at_mode_step = 0; // 0:未收到+++，1:已收到+++等待AT
void Uart0DmaRxInit(void);
void Uart0DmaTxInit(void);
//uint8_t u8Uart1SendFinish = 0;
//uint8_t u8Uart1SendFinishFlag=0;
uint8_t u8Uart0SendOverTimeCount=0;          //���ͳ�ʱ��ʱ

uint8_t uart0_tx_flag = 0x00;
uint8_t uart0_wait_tx_flag = 0x00;

extern CommConfig_t config;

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

#define USART0_DATA_ADDRESS    ((uint32_t)&USART_DATA(USART0))
#define FLASH_STRUCT_ADDR  ((uint32_t)0x08016000)
//-----------------------------------------------------------
//Description    : Uart2ʼ������
//Input          : None
//Output         : None
//Author         : C7 20190612
//Note(s)        : None
//-----------------------------------------------------------
void Uart0Init(uint32_t baud,const CommConfig_t* cfg)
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
    //usart_stop_bit_set(USART0, USART_STB_1BIT);    	// ֹͣ停止位设置
    //usart_parity_config(USART0, USART_PM_NONE);     //奇偶校验位
    //usart_baudrate_set(USART0, u32baud);     				// 波特率设置


    // 停止位
    if (cfg->stop_bits == 1.0f) {
        usart_stop_bit_set(USART0, USART_STB_1BIT);
    } else if (cfg->stop_bits == 2.0f) {
        usart_stop_bit_set(USART0, USART_STB_2BIT);
    } else {
        usart_stop_bit_set(USART0, USART_STB_1BIT); // 默认
    }

    // 校验位
    if (strcmp(cfg->parity, "None") == 0 ) 
    {
        usart_parity_config(USART0, USART_PM_NONE);
    } else if (strcmp(cfg->parity, "Odd") == 0 ) 
    {
        usart_parity_config(USART0, USART_PM_ODD);
    } else if (strcmp(cfg->parity, "Even") == 0 ) 
    {
        usart_parity_config(USART0, USART_PM_EVEN);
    } else {
        usart_parity_config(USART0, USART_PM_NONE);
    }
    if ((cfg->baudrate == 9600)||(cfg->baudrate == 19200)||(cfg->baudrate == 38400)||
    (cfg->baudrate == 57600)||(cfg->baudrate == 115200)) {
    usart_baudrate_set(USART0, cfg->baudrate);
    }else{usart_baudrate_set(USART0, 115200);}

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
// 配置模式下串口指令处理函数
static void handle_config_mode_command(const uint8_t *rx_buf, uint16_t rx_len)
{
    //
    if (rx_len == 10 && memcmp(rx_buf, "AT+UART?\r\n", 10) == 0)
    {
        char uart_reply[64];
        snprintf(uart_reply, sizeof(uart_reply), "OK+UART=%d,%.1f,%s\r\n", 
            config.baudrate, config.stop_bits, config.parity);
        Uart0DMASendFunction((uint8_t*)uart_reply, strlen(uart_reply));
        return;
    }
    // AT+CAN? 查询
    if (rx_len == 9 && memcmp(rx_buf, "AT+CAN?\r\n", 9) == 0)
    {
        char can_reply[64];
        snprintf(can_reply, sizeof(can_reply), "OK+CAN=%s,%s,%08lX,%08lX\r\n", 
            config.can_baudrate, config.frame_type, config.can_id, config.filter_id);
        Uart0DMASendFunction((uint8_t*)can_reply, strlen(can_reply));
        return;
    }
    // SetUART= 配置
    if (rx_len >= 13 && memcmp(rx_buf, "SetUART=", 8) == 0)
    {
        const char *param = (const char *)rx_buf + 8;
        uint32_t baud = 0;
        float stop = 0.0f;
        char parity[8] = {0};
        if (sscanf(param, "%lu,%f,%7[^\r\n]", &baud, &stop, parity) == 3) {
            config.baudrate = baud;
            config.stop_bits = stop;
            strncpy(config.parity, parity, sizeof(config.parity) - 1);
            config.parity[sizeof(config.parity) - 1] = 0;
            char uart_reply[64];
            snprintf(uart_reply, sizeof(uart_reply), "OK+SetUART=%lu,%.1f,%s\r\n", 
            (unsigned long)config.baudrate, stop, config.parity);
             Uart0DMASendFunction((uint8_t*)uart_reply, strlen(uart_reply));

        } else {
            Uart0DMASendFunction((uint8_t*)"ERR+SetUART\r\n", 13);
        }
        //return;
    }
    // SetCAN= 配置
    if (rx_len >= 14 && memcmp(rx_buf, "SetCAN=", 7) == 0)
    {
        const char *param = (const char *)rx_buf + 7;
        char baud[8] = {0};
        char frame[8] = {0};
        uint32_t canid = 0;
        uint32_t filterid = 0;
        int parsed = sscanf(param, "%7[^,],%7[^,],%lx,%lx", baud, frame, &canid, &filterid);
        if (parsed == 4) {
            strncpy(config.can_baudrate, baud, sizeof(config.can_baudrate) - 1);
            config.can_baudrate[sizeof(config.can_baudrate) - 1] = 0;
            strncpy(config.frame_type, frame, sizeof(config.frame_type) - 1);
            config.frame_type[sizeof(config.frame_type) - 1] = 0;
            if (strcmp(config.frame_type, "NDTF") == 0) {
                canid &= 0x7FF;
            }
            config.can_id = canid;
            config.filter_id = filterid;
            
            // 写入FLASH并校验
            if (flash_write_struct(FLASH_STRUCT_ADDR, &config, sizeof(config)) == 0 &&
                flash_verify_struct(FLASH_STRUCT_ADDR, &config, sizeof(config)) == 0) {
                char can_reply[64];
                snprintf(can_reply, sizeof(can_reply), "OK+SetCAN=%s,%s,%08lX,%08lX\r\n",
                    config.can_baudrate, config.frame_type, config.can_id, config.filter_id);
                Uart0DMASendFunction((uint8_t*)can_reply, strlen(can_reply));
            } else {
                Uart0DMASendFunction((uint8_t*)"ERR+SetCAN\r\n", 13);
            }
        } else {
            Uart0DMASendFunction((uint8_t*)"ERR+SetCAN\r\n", 13);
        }
        return;
    }
    // 重启设备
    if (rx_len == 8 && memcmp(rx_buf, "REBOOT\r\n", 8) == 0)
    {
            Uart0DMASendFunction((uint8_t*)"OK+REBOOT\r\n", 11); // 可选：先回复
            delay_1ms(50); // 可选：延时确保数据发出
            NVIC_SystemReset();     
    }
}
// 新增：分段发送CAN/CANFD数据函数
void Uart0_SegmentCanSend(uint8_t *rx_buf, uint16_t rx_len, can_trasnmit_message_struct *transmit_message)
{
    uint16_t i = 0;
    uint8_t segment_count = 1;
    uint8_t segment_type;
    uint8_t max_data_len;
    if(rx_len>=2)
    {
        rx_len = rx_len -2;
    }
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
    uint16_t total_frames = (rx_len + max_data_len - 2) / (max_data_len - 1);
    // 分段发送数据
    for(i = 0; i < rx_len; i += (max_data_len - 1))
    {
        uint8_t current_len = ((rx_len - i) >= (max_data_len - 1)) ? (max_data_len - 1) : (rx_len - i);
        // 根据config.frame_type设置帧类型
        if (strcmp(config.frame_type, "NDTF") == 0) {
            transmit_message->tx_ff = CAN_FF_STANDARD;
            transmit_message->tx_sfid = config.can_id & 0x7FF; // 标准帧ID 11位
        }  else if (strcmp(config.frame_type, "EDTF") == 0) {
            transmit_message->tx_ff = CAN_FF_EXTENDED;
            transmit_message->tx_efid = config.can_id & 0x1FFFFFFF; // 标准帧ID 11位
        } else  {
            transmit_message->tx_ff = CAN_FF_EXTENDED;
            transmit_message->tx_efid = config.can_id & 0x1FFFFFFF; // 扩展帧ID 29位
        }
        transmit_message->tx_ft = CAN_FT_DATA;
        transmit_message->tx_dlen = current_len + 1;
        transmit_message->fd_flag = can0_get_fd_flag();
        transmit_message->fd_brs = transmit_message->fd_flag;
        transmit_message->fd_esi = 0;
        if(total_frames == 1)
        {
            segment_type = SEGMENT_TYPE_SINGLE;
            transmit_message->tx_data[0] = 0x00;
        }
        else
        {
            if(i == 0)
            {
                segment_type = SEGMENT_TYPE_FIRST;
            }
            else if(i + current_len >= rx_len)
            {
                segment_type = SEGMENT_TYPE_LAST;
            }
            else
            {
                segment_type = SEGMENT_TYPE_MIDDLE;
            }
            transmit_message->tx_data[0] = (1 << SEGMENT_FLAG_BIT) |
                                          (segment_type << SEGMENT_TYPE_BITS) |
                                          (segment_count << SEGMENT_COUNT_BITS);
        }
        memcpy(&transmit_message->tx_data[1], &rx_buf[i], current_len);
        Can0TxInsQueue(*transmit_message);
        segment_count = (segment_count + 1) & 0x1F;
    }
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
    can_trasnmit_message_struct transmit_message;
   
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

        // AT指令检测与回复
        if (u16RceLen == 13 && memcmp(u8Uart0RxBuffer, "EnterConfig\r\n", 13) == 0) {
             Uart0DMASendFunction((uint8_t*)"OK+EnterConfig\r\n", 16);
            at_mode_step = 1;
        } 
        else if (u16RceLen == 12 && memcmp(u8Uart0RxBuffer, "ExitConfig\r\n", 12) == 0) {
             Uart0DMASendFunction((uint8_t*)"OK+ExitConfig\r\n", 15);
             at_mode_step = 0;
        } 

        else
        {
            ;
        }

        if(at_mode_step == 1 )
        {
            // 配置模式下串口指令处理函数
            handle_config_mode_command(u8Uart0RxBuffer, u16RceLen);
        }
        else 
        {
            Uart0_SegmentCanSend(u8Uart0RxBuffer, u16RceLen, &transmit_message);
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








