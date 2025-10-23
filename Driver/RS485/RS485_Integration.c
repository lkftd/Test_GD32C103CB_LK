/**
 * @file RS485_Integration.c
 * @brief RS485 Modbus RTU从机集成示例
 * @author LED Driver Team
 * @date 2024
 * @version 1.0
 */

#include "RS485_Slave.h"
#include "systick.h"
#include "WS2812B.h"

/**
 * @brief RS485从机与WS2812B LED集成示例
 */
void RS485_Slave_User_Init(void)
{
    /* 初始化保持寄存器 - LED控制相关 */
    holding_registers[0] = 0x1234;      // 设备ID
    holding_registers[1] = 0x0001;      // 设备版本
    holding_registers[2] = 0x0000;      // 系统状态
    holding_registers[3] = 0x0000;      // 控制命令
    holding_registers[4] = 0x0000;      // LED数量
    holding_registers[5] = 0x0000;      // 亮度控制
    holding_registers[6] = 0x0000;      // 颜色模式
    holding_registers[7] = 0x0000;      // 速度控制
    
    /* 初始化输入寄存器 - 传感器数据 */
    input_registers[0] = 0x0000;        // 温度值
    input_registers[1] = 0x0000;        // 电压值
    input_registers[2] = 0x0000;        // 电流值
    input_registers[3] = 0x0000;        // 系统运行时间
    
    /* 初始化线圈状态 */
    coils[0] = 0;  // LED总开关
    coils[1] = 0;  // 自动模式
    coils[2] = 1;  // 系统使能
    coils[3] = 0;  // 错误状态
}

/**
 * @brief RS485从机用户处理函数
 * 处理Modbus命令并控制WS2812B LED
 */
void RS485_Slave_User_Process(void)
{
    static uint32_t last_update = 0;
    static uint32_t led_update_time = 0;
    uint32_t current_time = get_system_tick();
    
    /* 每100ms更新一次传感器数据 */
    if((current_time - last_update) > 100)
    {
        last_update = current_time;
        
        /* 模拟传感器数据 */
        input_registers[0] = 2500 + (current_time % 100);  // 温度 25.00°C
        input_registers[1] = 3300 + (current_time % 50);   // 电压 3.30V
        input_registers[2] = 100 + (current_time % 20);    // 电流 100mA
        input_registers[3] = current_time / 1000;          // 运行时间(秒)
    }
    
    /* 处理LED控制命令 */
    if(holding_registers[3] != 0)
    {
        uint16_t command = holding_registers[3];
        
        switch(command)
        {
            case 0x0001:  // 设置LED颜色
                {
                    uint8_t red = (holding_registers[4] >> 8) & 0xFF;
                    uint8_t green = holding_registers[4] & 0xFF;
                    uint8_t blue = (holding_registers[5] >> 8) & 0xFF;
                    Color_LED(red, green, blue);
                }
                break;
                
            case 0x0002:  // 设置LED数量
                {
                    uint8_t led_count = holding_registers[4] & 0xFF;
                    if(led_count > LED_NUM) led_count = LED_NUM;
                    
                    // 设置指定数量的LED为白色
                    for(uint8_t i = 0; i < led_count; i++)
                    {
                        Set_LED_Color(i, 255, 255, 255);
                    }
                    // 其余LED关闭
                    for(uint8_t i = led_count; i < LED_NUM; i++)
                    {
                        Set_LED_Color(i, 0, 0, 0);
                    }
                    WS2812_Update();
                }
                break;
                
            case 0x0003:  // 彩虹效果
                {
                    uint8_t speed = holding_registers[7] & 0xFF;
                    if(speed == 0) speed = 10;
                    
                    static uint8_t hue = 0;
                    for(uint8_t i = 0; i < LED_NUM; i++)
                    {
                        uint8_t r, g, b;
                        // 简单的彩虹效果
                        hue = (i * 255 / LED_NUM + current_time / speed) % 255;
                        if(hue < 85)
                        {
                            r = 255 - hue * 3;
                            g = hue * 3;
                            b = 0;
                        }
                        else if(hue < 170)
                        {
                            r = 0;
                            g = 255 - (hue - 85) * 3;
                            b = (hue - 85) * 3;
                        }
                        else
                        {
                            r = (hue - 170) * 3;
                            g = 0;
                            b = 255 - (hue - 170) * 3;
                        }
                        Set_LED_Color(i, r, g, b);
                    }
                    WS2812_Update();
                }
                break;
                
            case 0x0004:  // 流水灯效果
                {
                    uint8_t speed = holding_registers[7] & 0xFF;
                    if(speed == 0) speed = 20;
                    
                    static uint8_t pos = 0;
                    if((current_time - led_update_time) > speed)
                    {
                        led_update_time = current_time;
                        
                        // 清除所有LED
                        for(uint8_t i = 0; i < LED_NUM; i++)
                        {
                            Set_LED_Color(i, 0, 0, 0);
                        }
                        
                        // 点亮当前位置的LED
                        Set_LED_Color(pos, 0, 255, 0);
                        WS2812_Update();
                        
                        pos = (pos + 1) % LED_NUM;
                    }
                }
                break;
                
            case 0x0005:  // 呼吸灯效果
                {
                    uint8_t speed = holding_registers[7] & 0xFF;
                    if(speed == 0) speed = 10;
                    
                    static uint8_t brightness = 0;
                    static bool increasing = true;
                    
                    if((current_time - led_update_time) > speed)
                    {
                        led_update_time = current_time;
                        
                        if(increasing)
                        {
                            brightness += 5;
                            if(brightness >= 255)
                            {
                                brightness = 255;
                                increasing = false;
                            }
                        }
                        else
                        {
                            brightness -= 5;
                            if(brightness <= 0)
                            {
                                brightness = 0;
                                increasing = true;
                            }
                        }
                        
                        // 设置所有LED为相同亮度
                        for(uint8_t i = 0; i < LED_NUM; i++)
                        {
                            Set_LED_Color(i, brightness, 0, 0);
                        }
                        WS2812_Update();
                    }
                }
                break;
                
            default:
                break;
        }
        
        // 清除命令
        holding_registers[3] = 0;
    }
    
    /* 处理线圈状态变化 */
    if(coils[0])  // LED总开关
    {
        if(!coils[1])  // 非自动模式
        {
            // 手动模式，根据寄存器设置颜色
            uint8_t red = (holding_registers[6] >> 8) & 0xFF;
            uint8_t green = holding_registers[6] & 0xFF;
            uint8_t blue = (holding_registers[7] >> 8) & 0xFF;
            Color_LED(red, green, blue);
        }
    }
    else
    {
        // 关闭所有LED
        Color_LED(0, 0, 0);
    }
    
    /* 更新系统状态 */
    holding_registers[2] = 0x0000;
    if(coils[0]) holding_registers[2] |= 0x0001;  // LED开启状态
    if(coils[1]) holding_registers[2] |= 0x0002;  // 自动模式状态
    if(coils[2]) holding_registers[2] |= 0x0004;  // 系统使能状态
    if(coils[3]) holding_registers[2] |= 0x0008;  // 错误状态
}

/**
 * @brief 主程序集成示例
 */
void RS485_LED_Integration_Example(void)
{
    /* 系统初始化 */
    systick_config();
    
    /* 初始化WS2812B LED */
    WS2812B_Init();
    
    /* 初始化RS485从机 */
    RS485_Slave_Init();
    
    /* 设置初始LED状态 */
    Color_LED(0, 0, 0);  // 关闭所有LED
    
    /* 主循环 */
    while(1)
    {
        /* 处理RS485通讯 */
        RS485_Slave_Process();
        
        /* 其他任务 */
        delay_1ms(1);
    }
}

/**
 * @brief Modbus命令示例
 */
void RS485_Command_Examples(void)
{
    /* 示例1: 设置LED为红色 */
    /* 主机发送: 01 06 00 03 00 01 48 0A  (命令=0x0001) */
    /* 主机发送: 01 06 00 04 FF 00 48 0B  (红色=255, 绿色=0) */
    /* 主机发送: 01 06 00 05 00 00 89 C9  (蓝色=0) */
    
    /* 示例2: 设置LED数量为10个 */
    /* 主机发送: 01 06 00 03 00 02 89 C9  (命令=0x0002) */
    /* 主机发送: 01 06 00 04 00 0A 48 0B  (数量=10) */
    
    /* 示例3: 开启彩虹效果 */
    /* 主机发送: 01 06 00 03 00 03 C9 C9  (命令=0x0003) */
    /* 主机发送: 01 06 00 07 00 0A 48 0D  (速度=10) */
    
    /* 示例4: 开启LED总开关 */
    /* 主机发送: 01 05 00 00 FF 00 8C 3A  (线圈0=ON) */
    
    /* 示例5: 读取系统状态 */
    /* 主机发送: 01 03 00 02 00 01 25 CA  (读保持寄存器2) */
    /* 从机响应: 01 03 02 00 05 84 38    (状态=0x0005, LED开启+系统使能) */
}
