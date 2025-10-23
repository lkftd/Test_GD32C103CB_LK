/**
 * @file RS485_LED_Control.c
 * @brief RS485 Modbus RTU从机LED灯板控制实现
 * @author LED Driver Team
 * @date 2024
 * @version 1.0
 */

#include "RS485_Slave.h"
#include "WS2812B.h"
#include "systick.h"

/**
 * @brief RS485从机LED灯板用户初始化
 */
void RS485_Slave_User_Init(void)
{
    /* 初始化WS2812B LED */
    WS2812B_Init();
    
    /* 设置初始LED状态为关闭 */
    Color_LED(0, 0, 0);
}

/**
 * @brief RS485从机LED灯板用户处理函数
 * 处理LED闪烁和颜色控制
 */
void RS485_Slave_User_Process(void)
{
    static uint32_t last_blink_time = 0;
    static bool led_state = false;
    uint32_t current_time = get_system_tick();
    
    /* 获取LED控制参数 */
    uint8_t red = RS485_Get_LED_Red();
    uint8_t green = RS485_Get_LED_Green();
    uint8_t blue = RS485_Get_LED_Blue();
    uint16_t delay = RS485_Get_LED_Delay();
    
    /* LED闪烁逻辑 */
    if(delay > 0)
    {
        /* 有延时设置，执行闪烁 */
        if((current_time - last_blink_time) >= delay)
        {
            last_blink_time = current_time;
            led_state = !led_state;
            
            if(led_state)
            {
                /* 点亮LED */
                Color_LED(red, green, blue);
            }
            else
            {
                /* 熄灭LED */
                Color_LED(0, 0, 0);
            }
        }
    }
    else
    {
        /* 无延时设置，常亮 */
        Color_LED(red, green, blue);
    }
}

/**
 * @brief 主程序集成示例
 */
void RS485_LED_Control_Example(void)
{
    /* 系统初始化 */
    systick_config();
    
    /* 初始化RS485从机 */
    RS485_Slave_Init();
    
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
 * @brief Modbus通讯示例
 */
void RS485_Communication_Examples(void)
{
    /* 示例1: 设置LED为红色 (功能码0x06 - 写单个寄存器) */
    /* 主机发送: 01 06 00 01 00 FF 48 0B  (地址0x0001, 值0x00FF) */
    /* 从机响应: 01 06 00 01 00 FF 48 0B  (确认写入) */
    
    /* 示例2: 设置LED为绿色 (功能码0x06 - 写单个寄存器) */
    /* 主机发送: 01 06 00 02 00 FF 89 C9  (地址0x0002, 值0x00FF) */
    /* 从机响应: 01 06 06 00 02 00 FF 89 C9  (确认写入) */
    
    /* 示例3: 设置LED为蓝色 (功能码0x06 - 写单个寄存器) */
    /* 主机发送: 01 06 00 03 00 FF C9 C9  (地址0x0003, 值0x00FF) */
    /* 从机响应: 01 06 00 03 00 FF C9 C9  (确认写入) */
    
    /* 示例4: 设置闪烁延时为1000ms (功能码0x06 - 写单个寄存器) */
    /* 主机发送: 01 06 00 04 03 E8 48 0D  (地址0x0004, 值0x03E8=1000) */
    /* 从机响应: 01 06 00 04 03 E8 48 0D  (确认写入) */
    
    /* 示例5: 同时设置RGB颜色 (功能码0x10 - 写多个寄存器) */
    /* 主机发送: 01 10 00 01 00 03 06 00 FF 00 80 00 40 48 0B */
    /* 数据解析: 起始地址0x0001, 数量3, 字节数6, 数据: 0x00FF(红), 0x0080(绿), 0x0040(蓝) */
    /* 从机响应: 01 10 00 01 00 03 48 0B  (确认写入) */
    
    /* 示例6: 读取当前LED设置 (功能码0x03 - 读保持寄存器) */
    /* 主机发送: 01 03 00 01 00 04 15 C9  (读取地址0x0001-0x0004) */
    /* 从机响应: 01 03 08 00 FF 00 80 00 40 03 E8 48 0B */
    /* 数据解析: 红色0x00FF, 绿色0x0080, 蓝色0x0040, 延时0x03E8 */
}

/**
 * @brief 数据格式说明
 */
void RS485_Data_Format_Explanation(void)
{
    /* 
     * 数据格式说明:
     * 
     * 1. 所有数据使用16位对齐
     * 2. 使用大端字节序(高字节在前)
     * 3. uint8类型数据存储在16位寄存器的低8位
     * 4. uint16类型数据直接存储
     * 
     * 寄存器映射:
     * 0x0001: 红色分量 (0-255) -> 存储为 0x00XX
     * 0x0002: 绿色分量 (0-255) -> 存储为 0x00XX  
     * 0x0003: 蓝色分量 (0-255) -> 存储为 0x00XX
     * 0x0004: 延时时间 (0-65535ms) -> 存储为 0xXXXX
     * 
     * 示例数据:
     * 红色255: 0x00FF
     * 绿色128: 0x0080
     * 蓝色64:  0x0040
     * 延时1000ms: 0x03E8
     */
}

/**
 * @brief 错误处理示例
 */
void RS485_Error_Handling_Examples(void)
{
    /* 示例1: 非法地址访问 */
    /* 主机发送: 01 06 00 00 00 FF 89 C9  (地址0x0000不存在) */
    /* 从机响应: 01 86 02 48 0B  (异常响应: 非法地址) */
    
    /* 示例2: 非法数据值 */
    /* 主机发送: 01 06 00 01 01 00 48 0B  (红色值0x0100>255) */
    /* 从机响应: 01 86 03 89 C9  (异常响应: 非法数据值) */
    
    /* 示例3: CRC校验错误 */
    /* 主机发送: 01 06 00 01 00 FF 48 0C  (CRC错误) */
    /* 从机响应: 无响应 (丢弃错误帧) */
}
