#include "WS2812B.h"
#include "systick.h"

// DMA缓冲区:存储每个LED的24位数据(每个颜色通道8位,共GRB三个通道)
// 大小为LED数量×24,因为每个LED需要24个PWM脉冲来传输颜色数据
uint16_t dma_buffer[LED_NUM * 24] = {0}; // 初始化清零 LED_NUM为自己灯的个数

// 定时器PWM初始化:配置TIMER3产生WS2812B所需的基础时序
void TIM3_PWM_Init(void) {
    timer_parameter_struct timer_initpara;
    timer_oc_parameter_struct timer_ocintpara;
    
    // 使能相关时钟
    rcu_periph_clock_enable(RCU_GPIOB);    // 必须使能GPIOB时钟
    rcu_periph_clock_enable(RCU_TIMER3);
    rcu_periph_clock_enable(RCU_AF);       // 必须使能复用功能时钟
    
    // 配置TIMER3_CH0重映射到PB6 (TIMER3_CH0默认是PA6，需要重映射到PB6)
    gpio_pin_remap_config(GPIO_TIMER3_REMAP, ENABLE);
    
    // 配置PB6为复用推挽输出(TIMER3_CH0功能) PB6---TIMER3的通道0
    gpio_init(WS2812_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, WS2812_PIN);
    
    // 直接寄存器操作强制配置PB6为复用推挽输出
    uint32_t ctl0 = GPIO_CTL0(WS2812_PORT);
    ctl0 &= ~(0xF << 24);  // 清除PB6配置位(24-27)
    ctl0 |= (0xB << 24);   // 设置PB6为复用推挽输出，50MHz (1011)
    GPIO_CTL0(WS2812_PORT) = ctl0;
    
    // 确保重映射配置生效
    delay_1ms(1);
    
    // 定时器时基配置(决定PWM周期)
    timer_deinit(WS2812_TIM);
    timer_initpara.prescaler = 0; // 不分频,定时器时钟=100MHz
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection = TIMER_COUNTER_UP;
    timer_initpara.period = PWM_PERIOD - 1; // 周期=125个时钟周期(100MHz下约1.25?s)
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(WS2812_TIM, &timer_initpara);
    
    // PWM通道0配置(对应TIMER3_CH0)
    timer_ocintpara.ocpolarity = TIMER_OC_POLARITY_HIGH; // 高电平有效
    timer_ocintpara.outputstate = TIMER_CCX_ENABLE; // 使能输出
    timer_ocintpara.ocnpolarity = TIMER_OCN_POLARITY_HIGH;
    timer_ocintpara.outputnstate = TIMER_CCXN_DISABLE;
    timer_ocintpara.ocidlestate = TIMER_OC_IDLE_STATE_LOW;
    timer_ocintpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;
    timer_channel_output_config(WS2812_TIM, WS2812_TIM_CH, &timer_ocintpara);
    
    timer_channel_output_pulse_value_config(WS2812_TIM, WS2812_TIM_CH, PWM_PERIOD/2); // 50%占空比
    timer_channel_output_mode_config(WS2812_TIM, WS2812_TIM_CH, TIMER_OC_MODE_PWM1); // PWM模式1
    timer_channel_output_shadow_config(WS2812_TIM, WS2812_TIM_CH, TIMER_OC_SHADOW_DISABLE);
    timer_channel_output_fast_config(WS2812_TIM, WS2812_TIM_CH, TIMER_OC_FAST_DISABLE);
    
    timer_auto_reload_shadow_enable(WS2812_TIM); // 使能自动重装载
    timer_enable(WS2812_TIM); // 启动定时器
    
    // Verify timer startup status and remap configuration
    SEGGER_RTT_printf(0, "TIMER3: CTL0=0x%08X\n", (unsigned int)TIMER_CTL0(TIMER3));
    SEGGER_RTT_printf(0, "AFIO_PCF0: 0x%08X\n", (unsigned int)AFIO_PCF0);
    SEGGER_RTT_printf(0, "GPIOB_CTL0: 0x%08X\n", (unsigned int)GPIO_CTL0(GPIOB));
}

// DMA初始化:配置DMA0_Channel0自动传输PWM比较值
void WS2812_DMA_Init(void) {
    dma_parameter_struct dma_init_struct;
    
    // 使能DMA0时钟
    rcu_periph_clock_enable(RCU_DMA0);
    
    // 复位DMA通道
    dma_deinit(DMA0, WS2812_DMA);
    
    // DMA核心配置
    dma_init_struct.direction = DMA_MEMORY_TO_PERIPHERAL; // 数据方向:内存-外设
    dma_init_struct.memory_addr = (uint32_t)dma_buffer; // 源内存地址:DMA缓冲区
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE; // 内存地址递增(依次传输下一个数据)
    dma_init_struct.memory_width = DMA_MEMORY_WIDTH_16BIT; // 内存数据宽度:16位
    dma_init_struct.number = LED_NUM * 24; // 传输数据量:所有LED的24位数据
    dma_init_struct.periph_addr = (uint32_t)&TIMER_CH0CV(WS2812_TIM); // 目标外设地址:TIMER3比较寄存器0
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE; // 外设地址不递增
    dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_16BIT; // 外设数据宽度:
    dma_init_struct.priority = DMA_PRIORITY_HIGH; // 高优先级,保证时序准确
    dma_init(DMA0, WS2812_DMA, &dma_init_struct);
    
    // 使能TIMER3_CH0的DMA请求(定时器溢出时触发DMA传输)
    timer_dma_enable(WS2812_TIM, TIMER_DMA_CH0D);
    
    // 使能DMA通道2
    dma_channel_enable(DMA0, WS2812_DMA);
}

// WS2812B初始化函数
void WS2812B_Init(void) {
    // 强制重新配置PB6为复用推挽输出（防止被其他代码覆盖）
    gpio_init(WS2812_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, WS2812_PIN);
    
    // 直接寄存器操作强制配置PB6
    uint32_t ctl0 = GPIO_CTL0(WS2812_PORT);
    ctl0 &= ~(0xF << 24);  // 清除PB6配置位(24-27)
    ctl0 |= (0xB << 24);   // 设置PB6为复用推挽输出，50MHz (1011)
    GPIO_CTL0(WS2812_PORT) = ctl0;
    
    TIM3_PWM_Init(); // 初始化PWM定时器
    //WS2812_DMA_Init(); // 初始化DMA传输
    

    // 验证GPIO配置
    SEGGER_RTT_printf(0, "WS2812B_Init GPIOB_CTL0: 0x%08X\n", (unsigned int)GPIO_CTL0(GPIOB));
}

// 测试PWM输出函数 - 用于验证TIMER3 PWM是否正常工作
void WS2812B_Test_PWM(void) {
    // 设置50%占空比进行测试
    timer_channel_output_pulse_value_config(WS2812_TIM, WS2812_TIM_CH, PWM_PERIOD/2); // 50%占空比
    delay_1ms(1000); // 保持1秒
    
    // 设置25%占空比进行测试
    timer_channel_output_pulse_value_config(WS2812_TIM, WS2812_TIM_CH, PWM_PERIOD/4); // 25%占空比
    delay_1ms(1000); // 保持1秒
    
    // 设置75%占空比进行测试
    timer_channel_output_pulse_value_config(WS2812_TIM, WS2812_TIM_CH, PWM_PERIOD*3/4); // 75%占空比
    delay_1ms(1000); // 保持1秒
    
    // 回到50%占空比
    timer_channel_output_pulse_value_config(WS2812_TIM, WS2812_TIM_CH, PWM_PERIOD/2); // 50%占空比
}

// 简单PWM测试函数：800kHz 50%占空比
void WS2812B_Simple_PWM(void) {
    // 强制重新配置PB6为复用推挽输出
    gpio_init(WS2812_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, WS2812_PIN);
    
    // 直接寄存器操作强制配置PB6
    uint32_t ctl0 = GPIO_CTL0(WS2812_PORT);
    ctl0 &= ~(0xF << 24);  // 清除PB6配置位(24-27)
    ctl0 |= (0xB << 24);   // 设置PB6为复用推挽输出，50MHz (1011)
    GPIO_CTL0(WS2812_PORT) = ctl0;
    
    // 设置50%占空比：比较值 = 周期值/2 = 125/2 = 62
    timer_channel_output_pulse_value_config(WS2812_TIM, WS2812_TIM_CH, PWM_PERIOD/2);
    
    // 输出调试信息
    //SEGGER_RTT_printf(0, "PWM配置: 频率=800kHz, 占空比=50%%\n");
    SEGGER_RTT_printf(0, "PWM_PERIOD=%d, PWM_PERIOD/2=%d\n", PWM_PERIOD, PWM_PERIOD/2);
    
    // Check TIMER3 status
    SEGGER_RTT_printf(0, "TIMER3_CTL0: 0x%08X\n", (unsigned int)TIMER_CTL0(TIMER3));
    SEGGER_RTT_printf(0, "TIMER3_CH0CV: 0x%08X\n", (unsigned int)TIMER_CH0CV(TIMER3));
    SEGGER_RTT_printf(0, "TIMER3_CHCTL2: 0x%08X\n", (unsigned int)TIMER_CHCTL2(TIMER3));
    SEGGER_RTT_printf(0, "GPIOB_CTL0: 0x%08X\n", (unsigned int)GPIO_CTL0(GPIOB));
}

// 设置LED颜色:将RGB转换为GRB格式并生成PWM占空比数据
void Set_LED_Color (uint8_t led_num, uint8_t red, uint8_t green, uint8_t blue) {
    if (led_num >= LED_NUM) return; // 边界检查
    
    // WS2812B需要GRB格式:绿色在前,红色在中,蓝色在后
    // 例如:显示红色(RGB:255,0,0),WS2812B需要GRB:0,255,0
    uint32_t color = (green << 16) | (red << 8) | blue; // 组合成24位GRB数据
    
    // 为每个位生成对应的PWM占空比数据
    for (int i = 0; i < 24; i++) {
        if (color & (1 << (23 - i))) {
            dma_buffer[led_num * 24 + i] = T1H; // 位1:高电平持续T1H(约0.7?s)
        } else {
            dma_buffer[led_num * 24 + i] = T0H; // 位0:高电平持续T0H(约0.3us)
        }
    }
}

// 更新LED显示:启动DMA传输并发送复位信号
void WS2812_Update (void) {
    // 禁用DMA - 设置传输数据量 - 清除残留标志 - 使能DMA,启动时序数据传输
    dma_channel_disable(DMA0, WS2812_DMA);
    dma_transfer_number_config(DMA0, WS2812_DMA, LED_NUM * 24);
    dma_flag_clear(DMA0, WS2812_DMA, DMA_FLAG_FTF);
    dma_channel_enable(DMA0, WS2812_DMA);
    
    // 阻塞等待 DMA 传完所有数据,确保 WS2812B 接收完整
    uint32_t timeout = 0xFFFF;
    while (!dma_flag_get(DMA0, WS2812_DMA, DMA_FLAG_FTF) && timeout--);
    dma_flag_clear(DMA0, WS2812_DMA, DMA_FLAG_FTF);
    
    // 生效阶段:停止定时器+强制拉低引脚,发送 ≥50?s 复位信号,让 LED 显示目标颜色
    timer_disable(WS2812_TIM);
    gpio_bit_reset(WS2812_PORT, WS2812_PIN);
    delay_us(200);
    
    // 重置定时器参数,为下一次颜色更新做准备
    timer_channel_output_pulse_value_config(WS2812_TIM, WS2812_TIM_CH, 0);
    timer_enable(WS2812_TIM);
}

// 固定颜色效果:所有LED显示相同颜色(RGB全0即是全灭)
void Color_LED (uint8_t red, uint8_t green, uint8_t blue) {
    // 为每个LED设置相同颜色
    for (uint8_t i = 0; i < LED_NUM; i++) {
        Set_LED_Color (i, red, green, blue);
    }
    // 刷新显示
    WS2812_Update();
}

// 单色流水灯效果:所有LED颜色一致,依次点亮后全灭
// 参数: red/green/blue-流水灯颜色;delay-每步停留时间(ms)
void Color_Wipe (uint8_t red, uint8_t green, uint8_t blue, uint32_t delay) {
    // 逐个点亮LED
    for (uint8_t i = 0; i < LED_NUM; i++) {
        Set_LED_Color(i, red, green, blue); // 点亮当前LED
        WS2812_Update(); // 刷新显示
        delay_1ms(delay); // 停留指定时间
    }
    
    // 流水完成后全灭
    for (uint8_t i = 0; i < LED_NUM; i++) {
        Set_LED_Color(i, 0, 0, 0); // 熄灭所有LED
    }
    WS2812_Update();
    delay_1ms(delay);
}

// 自定义颜色序列: 存储每个LED的独立颜色
// 结构: [LED编号][0=红,1=绿,2=蓝],值范围0~255
const uint8_t color_sequence [LED_NUM] [3] = {
    {255, 0, 0}, // 灯0: 红色
    {255, 165, 0}, // 灯1: 橙色
    {255, 255, 0}, // 灯2: 黄色
    {0, 255, 0}, // 灯3: 绿色
    {0, 255, 255}, // 灯4: 青色
    {0, 0, 255}, // 灯5: 蓝色
    {75, 0, 130}, // 灯6: 靛蓝色
    {238, 130, 238}, // 灯7: 紫色
    {255, 255, 255} // 灯8: 白色
};

// 多彩流水灯效果: 每个LED按预设颜色依次点亮
// 参数: delay-每步停留时间(ms)
void Color_Wipe_DIY (uint32_t delay) {
    // 先熄灭所有灯, 确保起始状态一致
    for (uint8_t i = 0; i < LED_NUM; i++) {
        Set_LED_Color(i, 0, 0, 0);
    }
    WS2812_Update();
    delay_1ms(delay / 2); // 短暂停顿
    
    // 逐个点亮预设颜色的LED
    for (uint8_t i = 0; i < LED_NUM; i++) {
        // 从颜色序列中获取当前LED的颜色
        Set_LED_Color (i,
            color_sequence[i][0], // 红色分量
            color_sequence[i][1], // 绿色分量
            color_sequence[i][2]); // 蓝色分量
        WS2812_Update(); // 刷新显示
        delay_1ms(delay); // 停留指定时间
    }
    
    // 流水完成后全灭
    for (uint8_t i = 0; i < LED_NUM; i++) {
        Set_LED_Color(i, 0, 0, 0);
    }
    WS2812_Update();
    delay_1ms(delay);
}

// 颜色渐变效果:所有LED同步从起始色渐变到目标色
// 参数: r1,gl,bl-起始颜色:r2,g2,b2-目标颜色: delay_ms-每步延迟(ms)
void Simple_Fade (uint8_t r1, uint8_t g1, uint8_t bl, uint8_t r2, uint8_t g2, uint8_t b2, uint16_t delay_ms) {
    uint8_t curr_r = r1; // 当前红色值 (从起始色开始)
    uint8_t curr_g = g1; // 当前绿色值
    uint8_t curr_b = bl; // 当前蓝色值
    
    // 循环直到所有颜色通道都达到目标值
    while (curr_r != r2 || curr_g != g2 || curr_b != b2) {
        // 红色通道逐步接近目标 (每次±1)
        if (curr_r < r2) curr_r++;
        else if (curr_r > r2) curr_r--;
        
        // 绿色通道逐步接近目标
        if (curr_g < g2) curr_g++;
        else if (curr_g > g2) curr_g--;
        
        // 蓝色通道逐步接近目标
        if (curr_b < b2) curr_b++;
        else if (curr_b > b2) curr_b--;
        
        // 所有LED同步更新为当前颜色
        for (uint8_t led = 0; led < LED_NUM; led++) {
            Set_LED_Color (led, curr_r, curr_g, curr_b);
        }
        WS2812_Update(); // 刷新显示
        delay_1ms(30); // 每步延迟
    }
}

// 硬件连接测试：直接控制PB6输出
void WS2812B_Hardware_Test(void) {
    // 停止定时器
    timer_disable(WS2812_TIM);
    
    // 配置PB6为普通GPIO输出
    gpio_init(WS2812_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, WS2812_PIN);
    
    SEGGER_RTT_printf(0, "Starting hardware connection test...\n");
    
    // Test high level
    gpio_bit_set(WS2812_PORT, WS2812_PIN);
    SEGGER_RTT_printf(0, "PB6 set to HIGH\n");
    delay_1ms(1000); // Hold for 1 second
    
    // Test low level
    gpio_bit_reset(WS2812_PORT, WS2812_PIN);
    SEGGER_RTT_printf(0, "PB6 set to LOW\n");
    delay_1ms(1000); // Hold for 1 second
    
    // Fast switching test
    for(int i = 0; i < 10; i++) {
        gpio_bit_set(WS2812_PORT, WS2812_PIN);
        delay_us(500); // 500us high level
        gpio_bit_reset(WS2812_PORT, WS2812_PIN);
        delay_us(500); // 500us low level
    }
    
    SEGGER_RTT_printf(0, "Hardware connection test completed\n");
    
    // 重新配置为TIMER3_CH0
    gpio_init(WS2812_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, WS2812_PIN);
    uint32_t ctl0 = GPIO_CTL0(WS2812_PORT);
    ctl0 &= ~(0xF << 24);
    ctl0 |= (0xB << 24);
    GPIO_CTL0(WS2812_PORT) = ctl0;
    
    // 重新启动定时器
    timer_enable(WS2812_TIM);
}
