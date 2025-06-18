// #include "ADC.h"
// #include "gd32c10x_rcu.h"
// #include "gd32c10x_gpio.h"
// #include "gd32c10x_dma.h"
// #include "gd32c10x_adc.h"
// #include <stdio.h> // 用于可能的调试输出
#include "main.h"
// 定义ADC采样值存储变量
// 采样结果将通过DMA存储到这个变量
volatile uint16_t adc_pa4_raw_value;
// 用于记录PB1脉冲开始的时间
volatile static uint32_t Low_start_time = 0;
volatile static uint32_t High_start_time = 0;

volatile uint32_t actual_volt_mv = 0;
/**
  * @brief  配置ADC外设、相关的GPIO和DMA，用于PA4的连续采样。
  * @param  None
  * @retval None
  */
void adc_config(void)
{
    dma_parameter_struct dma_data_parameter;
    // --- RCU配置 (参考示例代码) ---
    rcu_periph_clock_enable(RCU_ADC0);  // 使能ADC0时钟
    rcu_periph_clock_enable(RCU_GPIOA); // 使能GPIOA时钟，因为PA4是ADC采样输入口
    rcu_periph_clock_enable(RCU_GPIOB); // 使能GPIOB时钟，因为PB1是输出控制口
    rcu_periph_clock_enable(RCU_DMA0);  // 使能DMA0时钟
    // 配置ADC时钟分频器，确保ADC时钟不超过14MHz (GD32C10x APB2时钟最大72MHz)
    // 示例代码使用了 RCU_CKADC_CKAPB2_DIV4，这里也采用类似方式
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV4); // APB2/4 = 72MHz/4 = 18MHz (可能需要调整分频，查阅手册确认ADC最大时钟)
                                                // 如果72MHz APB2，推荐 DIV6 (12MHz) 或 DIV8 (9MHz)

    // --- GPIO配置 (参考示例代码) ---
    // 配置PA4为模拟输入模式
    gpio_init(GPIOA, GPIO_MODE_AIN, GPIO_OSPEED_MAX, GPIO_PIN_4);
    // 对于模拟输入，OSPEED_MAX 通常不重要，因为不是数字输出
    // 配置PB1为推挽输出模式
    gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_1);
    // 初始状态设置为低电平
    gpio_bit_reset(GPIOB, GPIO_PIN_1);
    // --- DMA配置 (参考示例代码，用于ADC0规则组) ---
    // ADC0常规组通常使用DMA0 Channel0，请查阅数据手册确认
    dma_deinit(DMA0, DMA_CH0);

    // 初始化DMA，从ADC0数据寄存器读取1个16位数据到 adc_pa4_raw_value 变量
    dma_data_parameter.periph_addr = (uint32_t)(&ADC_RDATA(ADC0)); // 外设地址：ADC0数据寄存器
    dma_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;  // 外设地址不递增
    dma_data_parameter.memory_addr = (uint32_t)(&adc_pa4_raw_value); // 内存地址：采样值存储变量
    dma_data_parameter.memory_inc = DMA_MEMORY_INCREASE_DISABLE;   // 内存地址不递增，因为只存一个值
    dma_data_parameter.periph_width = DMA_PERIPHERAL_WIDTH_16BIT; // 外设数据宽度：16位 (ADC结果是16位寄存器)
    dma_data_parameter.memory_width = DMA_MEMORY_WIDTH_16BIT;     // 内存数据宽度：16位
    dma_data_parameter.direction = DMA_PERIPHERAL_TO_MEMORY;      // 传输方向：外设到内存
    dma_data_parameter.number = 1;                                // 传输数量：1个数据单元 (uint16_t)
    dma_data_parameter.priority = DMA_PRIORITY_HIGH;              // DMA优先级
    // GD32C10x的DMA请求映射，ADC0常规组是DMA0 Channel0的请求源，不需要额外配置request字段
    // dma_data_parameter.request = ... // 对于GD32C10x这里不需要设置request，自动映射

    dma_init(DMA0, DMA_CH0, &dma_data_parameter);

    // 使能DMA循环模式，实现连续采样和传输
    dma_circulation_enable(DMA0, DMA_CH0);

    // 使能DMA通道0
    dma_channel_enable(DMA0, DMA_CH0);


    // --- ADC配置 (参考示例代码) ---
    /* reset ADC */
    adc_deinit(ADC0);

    /* ADC mode config */
    // 配置为独立模式 (非同步)
    adc_mode_config(ADC_MODE_FREE); // 或者 ADC_MODE_INDEPENDENT (取决于库版本和具体需求)

    /* ADC continuous function enable */
    // 使能连续转换模式
    adc_special_function_config(ADC0, ADC_CONTINUOUS_MODE, ENABLE);

    /* ADC scan mode disable/enable */
    // 单通道不需要扫描模式，禁用
    adc_special_function_config(ADC0, ADC_SCAN_MODE, DISABLE);

    /* ADC data alignment config */
    // 配置数据右对齐 (12位结果在16位寄存器中右对齐)
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);

    /* ADC channel length config */
    // 配置规则序列的通道数量为1
    adc_channel_length_config(ADC0, ADC_REGULAR_CHANNEL, 1);

    /* ADC regular channel config */
    // 配置规则序列的第一个转换通道为 ADC_SAMPLE_CHANNEL (PA4对应的通道)
    adc_regular_channel_config(ADC0, 0, ADC_SAMPLE_CHANNEL, ADC_SAMPLETIME_55POINT5); // 设置采样时间，需要根据信号源阻抗选择合适值

    /* ADC trigger config */
    // 配置ADC规则组由软件触发启动
    adc_external_trigger_source_config(ADC0, ADC_REGULAR_CHANNEL, ADC0_1_EXTTRIG_REGULAR_NONE); // 软件触发源 (SWDMATMP 或 SWDMAT)
    adc_external_trigger_config(ADC0, ADC_REGULAR_CHANNEL, ENABLE); // 使能外部触发 (软件触发也是一种外部触发)


    /* enable ADC interface */
    adc_enable(ADC0);

    // 等待ADC稳定 (参考示例代码)
    // 在使能ADC后，需要等待一段时间才能进行校准或开始转换
    volatile uint32_t temp_delay = 0xFFFF;
    while(temp_delay--);

    /* ADC calibration and reset calibration */
    // ADC校准 (可选但推荐，提高转换精度)
    // 必须在ADC稳定后进行
    adc_calibration_enable(ADC0);

    /* ADC DMA function enable */
    // 使能ADC的DMA请求
    adc_dma_mode_enable(ADC0);

    /* ADC software trigger enable */
    // 启动第一次ADC转换，由于连续模式已使能，后续会自动连续转换
    adc_software_trigger_enable(ADC0, ADC_REGULAR_CHANNEL);
}


/**
  * @brief  获取PA4 ADC转换的原始值。
  *         这个值由DMA连续更新。
  * @param  None
  * @retval ADC转换的原始值 (0-4095 for 12-bit ADC)
  */
uint16_t get_adc_pa4_raw_value(void)
{
    // DMA 会将最新的转换结果自动存入 adc_pa4_raw_value 变量
    return adc_pa4_raw_value;
}

/**
  * @brief  获取PA4 ADC采样值并转换为实际电压 (考虑外部分压器)。
  * @param  None
  * @retval 采样电压值，单位为毫伏 (mV)
  */
uint32_t calculate_adc_pa4_voltage_mv(void)
{
    uint16_t raw_value;
    uint32_t scaled_voltage_mv;
    uint32_t actual_voltage_mv;

    // 获取ADC原始采样值
    raw_value = get_adc_pa4_raw_value(); // 从DMA存储的变量中读取

    // 将原始采样值转换为ADC输入端的电压 (单位 mV)
    // 假设ADC是12位的 (最大值为4095)
    scaled_voltage_mv = (uint32_t)((float)raw_value * ADC_REFERENCE_VOLTAGE_MV / 4095.0f);

    // 考虑外部分压器的比例，将ADC输入端的电压转换回原始采样电压 (单位 mV)
    // 假设分压器比例是 EXTERNAL_VOLTAGE_DIVIDER_RATIO = V_adc_input / V_original
    // 则 V_original = V_adc_input / EXTERNAL_VOLTAGE_DIVIDER_RATIO
    if (EXTERNAL_VOLTAGE_DIVIDER_RATIO > 0) { // 避免除以零
        actual_voltage_mv = (uint32_t)((float)scaled_voltage_mv / EXTERNAL_VOLTAGE_DIVIDER_RATIO);
    } else {
        actual_voltage_mv = 0; // 分压比例无效
    }

    return actual_voltage_mv;
}

uint32_t get_adc_pa4_voltage_mv(void)
{
    // DMA 会将最新的转换结果自动存入 adc_pa4_raw_value 变量
    return actual_volt_mv;
}

/**
  * @brief  检查PA4电压，如果超过26V则控制PB1输出20ms高电平脉冲。
  * @param  None
  * @retval None
  */
void check_voltage_and_control_pb1(void)
{
    uint32_t current_time;

    static uint32_t volt_mv;

    // 获取当前系统时间
    current_time = get_system_tick();

    // 获取当前PA4电压
    actual_volt_mv = calculate_adc_pa4_voltage_mv();
   // printf("Volt_mv--%d\r\n",actual_volt_mv);
    // 检查电压是否超过26V (26000 mV)
    if (actual_volt_mv > 26000) 
    {
        // 如果PB1当前是低电平，则设置为高电平并记录开始时间
        if (gpio_output_bit_get(GPIOB, GPIO_PIN_1) == RESET) 
		{
            if((current_time-Low_start_time)>20)
            {
                gpio_bit_set(GPIOB, GPIO_PIN_1);
                High_start_time = current_time;
            }
        }
        // 如果PB1已经是高电平，检查是否已经过了20ms
        else 
        {
            if ((current_time - High_start_time >= 20))
            {
                gpio_bit_reset(GPIOB, GPIO_PIN_1);
                Low_start_time = current_time;
            }
        }
    }
    // 如果电压低于26V，确保PB1是低电平
    else 
    {
        gpio_bit_reset(GPIOB, GPIO_PIN_1);
    }
}

