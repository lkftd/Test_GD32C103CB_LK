/******************************************************************************
    ï¿½Ä¼ï¿½ï¿½ï¿½:   CAN1.c
    ï¿½æ±¾ :   v1.0
    ï¿½ï¿½ï¿½ï¿½  :   ï¿½ï¿½Åµï¿½Æ¼ï¿½ 
    ï¿½Þ¸ï¿½ï¿½ï¿½ï¿½Ú£ï¿½20290608
    ï¿½Ô±ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½Ó£ï¿½https://shop252056293.taobao.com/
******************************************************************************/
#include "main.h"
#define DEV_CAN0_ID          0xaabb
#define DEV_CAN0_MASK        0x0000
// ç§æœ‰å˜é‡
static uint8_t fd_flag = 0;  // é»˜è?¤æ ‡å‡†CANæ¨¡å¼

// è®¾ç½®fd_flag
void can0_set_fd_flag(uint8_t flag)
{
    fd_flag = flag;
    // é‡æ–°é…ç½®CAN
    //can0_config();
}

// èŽ·å–fd_flag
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
    //can_parameter.prescaler = 6;  //æ³¢ç‰¹çŽ‡è?¾ç½®   6 12 24 48
    if (strcmp(cfg->can_baudrate, "1M") == 0) {
        can_parameter.prescaler = 5;  // 100MHzÏµÍ³Ê±ÖÓÏÂµÄ1M²¨ÌØÂÊ
    } else if (strcmp(cfg->can_baudrate, "500K") == 0) {
        can_parameter.prescaler = 10; // 100MHzÏµÍ³Ê±ÖÓÏÂµÄ500K²¨ÌØÂÊ
    } else if (strcmp(cfg->can_baudrate, "250K") == 0) {
        can_parameter.prescaler = 20; // 100MHzÏµÍ³Ê±ÖÓÏÂµÄ250K²¨ÌØÂÊ
    } else if (strcmp(cfg->can_baudrate, "125K") == 0) {
        can_parameter.prescaler = 40; // 100MHzÏµÍ³Ê±ÖÓÏÂµÄ125K²¨ÌØÂÊ
    } else {
        can_parameter.prescaler = 5; // Ä¬ÈÏ1M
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
        can_fd_parameter.data_prescaler = 5;  // 100MHzÏµÍ³Ê±ÖÓÏÂµÄCAN-FDÔ¤·ÖÆµÆ÷
        can_fd_init(CAN0, &can_fd_parameter);
    }
    else
    {
        ;
    }

    /* initialize filter */
    uint32_t filter_id = 0, filter_mask = 0;
    if (strcmp(cfg->frame_type, "NDTF") == 0) {
        // æ ‡å‡†å¸?
        filter_id = cfg->filter_id & 0x7FF;
			  //filter_id =  0X12;
        filter_mask = 0x7FF;//CANçš„æ»¤æ³¢ç   maskä¸?1çš„bitï¼? è¯?bitå¿…é¡»ä¸ŽæŽ¥æ”¶IDå®Œå…¨ç›¸ç­‰ï¼Œæ‰ä¼šé€šè¿‡æ»¤æ³¢
        can_filter_mask_mode_init(filter_id, filter_mask, CAN_STANDARD_FIFO0, 0);
    } else {
        // æ‰©å±•å¸?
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
