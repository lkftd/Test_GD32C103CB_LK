#ifndef ADC_H
#define ADC_H

#include "main.h"

// 定义ADC采样通道（PA4对应的ADC通道是ADC_CHANNEL_4）
#define ADC_SAMPLE_CHANNEL    ADC_CHANNEL_4

// 定义ADC采样电压参考电压 (通常是Vref+，这里假设使用VDDA)
#define ADC_REFERENCE_VOLTAGE_MV 3300 // 假设VDDA为3.3V，单位mV

// 定义外部分压器的比例 (例如，如果将24V分压到3.3V，比例大约是 3.3/24)
// 您需要根据您的实际硬件电路来修改这个值
#define EXTERNAL_VOLTAGE_DIVIDER_RATIO (3.3f / 42.9f) // 示例比例，24V分压到3.3V

/**
  * @brief  初始化ADC外设和相关的GPIO。
  * @param  None
  * @retval None
  */
extern void adc_config(void);

/**
  * @brief  读取ADC采样值。
  * @param  channel: ADC通道号 (例如 ADC_CHANNEL_4)
  * @retval ADC转换的原始值 (0-4095 for 12-bit ADC)
  */
extern uint16_t adc_read_regular_channel(uint8_t channel);

/**
  * @brief  读取ADC采样值并转换为实际电压 (考虑外部分压器)。
  * @param  channel: ADC通道号 (例如 ADC_CHANNEL_4)
  * @retval 采样电压值，单位为毫伏 (mV)
  */
extern uint32_t adc_read_voltage_mv(uint8_t channel);
extern void check_voltage_and_control_pb1(void);
extern uint16_t get_adc_pa4_raw_value(void);
extern uint32_t calculate_adc_pa4_voltage_mv(void);
extern uint32_t get_adc_pa4_voltage_mv(void);
#endif /* GD32C10X_ADC_H */
