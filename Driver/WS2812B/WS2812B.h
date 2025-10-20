#ifndef WS2812B_H
#define WS2812B_H

#include "gd32c10x.h"

//硬件定义 (PB6引脚配置)
#define WS2812_PIN GPIO_PIN_6        // WS2812B 数据引脚连接 PB6
#define WS2812_PORT GPIOB            // 端口为GPIOB
#define WS2812_TIM TIMER3           // 使用定时器TIMER3
#define WS2812_TIM_CH TIMER_CH_0    // 使用TIMER3的通道0
#define WS2812_DMA DMA_CH0          // 使用DMA0通道0 (TIMER3 CH0对应通道)
#define LED_NUM 81                   // 81位LED,修改为自己数量的值

// PWM时序参数(100MHz系统时钟)
#define PWM_PERIOD 1249               // 100MHz/125=800kHz
#define T0H 40                       // 0码高电平时间(~0.4?s)
#define T1H 80                       // 1码高电平时间(~0.8μs)

// 函数声明
void WS2812B_Init(void);
void WS2812B_Test_PWM(void); // 测试PWM输出函数
void WS2812B_Hardware_Test(void); // 硬件连接测试函数
void Set_LED_Color (uint8_t led_num, uint8_t red, uint8_t green, uint8_t blue); // 设置LED颜色
void WS2812_Update (void); // 更新LED数据
void Color_LED (uint8_t red, uint8_t green, uint8_t blue); //固定颜色
void Color_Wipe (uint8_t red, uint8_t green, uint8_t blue, uint32_t delay); //颜色固定流水灯效果
void Color_Wipe_DIY (uint32_t delay); // 颜色可设定流水灯效果
void Simple_Fade (uint8_t r1, uint8_t g1, uint8_t bl, uint8_t r2, uint8_t g2, uint8_t b2, uint16_t delay_ms); //颜色渐变

#endif
