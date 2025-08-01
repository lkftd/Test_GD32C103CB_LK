/******************************************************************************
    �ļ���:   CAN1.c
    �汾 :   v1.0
    ����  :   ��ŵ�Ƽ� 
    �޸����ڣ�20290608
    �Ա������ӣ�https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"
#define DEV_CAN0_ID          0xaabb
#define DEV_CAN0_MASK        0x0000
// 私有变量
static uint8_t fd_flag = 0;  // 默认标准CAN模式

// 设置fd_flag
void can0_set_fd_flag(uint8_t flag)
{
    fd_flag = flag;
    // 重新配置CAN
    //can0_config();
}

// 获取fd_flag
uint8_t can0_get_fd_flag(void)
{
    return fd_flag;
}

void can0_gpio_config(void)
{
    /* enable CAN clock */
    rcu_periph_clock_enable(RCU_CAN0);
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_AF);

    /* configure CAN0 GPIO */
    gpio_init(GPIOA, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_11);
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_12);
	//gpio_pin_remap_config(GPIO_CAN0_PARTIAL_REMAP, ENABLE);
}
/*!
    \brief      initialize CAN function
    \param[in]  none
    \param[out] none
    \retval     none
*/
void can0_config(const CommConfig_t* cfg)
{
    can_parameter_struct can_parameter;
    can_struct_para_init(CAN_INIT_STRUCT, &can_parameter);
    /* initialize CAN register */
    can_deinit(CAN0);

    /* initialize CAN parameters */
    can_parameter.time_triggered = DISABLE;
    can_parameter.auto_bus_off_recovery = ENABLE;
    can_parameter.auto_wake_up = ENABLE;
    can_parameter.auto_retrans = ENABLE;
    can_parameter.rec_fifo_overwrite = ENABLE;
    can_parameter.trans_fifo_order = ENABLE;
    can_parameter.working_mode = CAN_NORMAL_MODE;
    /* baudrate 1Mbps, sample piont at 80% */
    can_parameter.resync_jump_width = CAN_BT_SJW_1TQ;
    can_parameter.time_segment_1 = CAN_BT_BS1_7TQ;
    can_parameter.time_segment_2 = CAN_BT_BS2_2TQ;
    //can_parameter.prescaler = 6;  //波特率设置   6 12 24 48
    if (strcmp(cfg->can_baudrate, "1M") == 0) {
        can_parameter.prescaler = 6;
    } else if (strcmp(cfg->can_baudrate, "500K") == 0) {
        can_parameter.prescaler = 12;
    } else if (strcmp(cfg->can_baudrate, "250K") == 0) {
        can_parameter.prescaler = 24;
    } else if (strcmp(cfg->can_baudrate, "125K") == 0) {
        can_parameter.prescaler = 48;
    } else {
        can_parameter.prescaler = 6; // 默认1M
    }
    /* initialize CAN */
    can_init(CAN0, &can_parameter);


    if(fd_flag == 1)
	{		
		can_fdframe_struct can_fd_parameter;
        can_fd_tdc_struct can_fd_tdc_parameter;
        can_struct_para_init(CAN_FD_FRAME_STRUCT, &can_fd_parameter);
        can_fd_parameter.fd_frame = ENABLE;
        can_fd_parameter.excp_event_detect = ENABLE;
        can_fd_parameter.delay_compensation = ENABLE;
        can_fd_tdc_parameter.tdc_filter = 0x04;
        can_fd_tdc_parameter.tdc_mode = CAN_TDCMOD_CALC_AND_OFFSET;
        can_fd_tdc_parameter.tdc_offset = 0x04;
        can_fd_parameter.p_delay_compensation = &can_fd_tdc_parameter;
        can_fd_parameter.iso_bosch = CAN_FDMOD_ISO;
        can_fd_parameter.esi_mode = CAN_ESIMOD_HARDWARE;
        /* FD mode data baudrate 2Mbps, sample piont at 80% */
        can_fd_parameter.data_resync_jump_width = CAN_BT_SJW_1TQ;
        can_fd_parameter.data_time_segment_1 = CAN_BT_BS1_3TQ;
        can_fd_parameter.data_time_segment_2 = CAN_BT_BS2_1TQ;
        /* CAN-FD data segement prescaler should be the same as non-data segement prescaler */
        can_fd_parameter.data_prescaler = 6;
        can_fd_init(CAN0, &can_fd_parameter);
    }
    else
    {
        ;
    }

    /* initialize filter */
    uint32_t filter_id = 0, filter_mask = 0;
    if (strcmp(cfg->frame_type, "NDTF") == 0) {
        // 标准帧
        filter_id = cfg->filter_id & 0x7FF;
			  //filter_id =  0X12;
        filter_mask = 0x7FF;//CAN的滤波码  mask为1的bit： 该bit必须与接收ID完全相等，才会通过滤波
        can_filter_mask_mode_init(filter_id, filter_mask, CAN_STANDARD_FIFO0, 0);
    } else {
        // 扩展帧
        filter_id = cfg->filter_id & 0x1FFFFFFF;
			  //filter_id =  0X12;
        filter_mask = 0x7FF;
        can_filter_mask_mode_init(filter_id, filter_mask, CAN_STANDARD_FIFO0, 0);
    }
    /* configure CAN0 NVIC */
    nvic_irq_enable(CAN0_RX0_IRQn, 0, 0);
    /* enable can receive FIFO0 not empty interrupt */
    can_interrupt_enable(CAN0, CAN_INTEN_RFNEIE0);

}
void CAN0_RX0_IRQHandler(void)
{
	can_receive_message_struct receive_message;
	
    /* check the receive message */
    can_message_receive(CAN0, CAN_FIFO0, &receive_message);
	Can0RxInsQueue(receive_message);

}
