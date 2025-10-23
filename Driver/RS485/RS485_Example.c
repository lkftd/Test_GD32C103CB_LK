/**
 * @file RS485_Example.c
 * @brief RS485 Modbus RTU从机使用示例
 * @author LED Driver Team
 * @date 2024
 * @version 1.0
 */

#include "RS485_Slave.h"
#include "systick.h"

/**
 * @brief RS485从机用户初始化
 * 用户可以在这里初始化自己的寄存器数据
 */
void RS485_Slave_User_Init(void)
{
    /* 初始化保持寄存器示例数据 */
    holding_registers[0] = 0x1234;  // 设备ID
    holding_registers[1] = 0x0001;  // 设备版本
    holding_registers[2] = 0x0000;  // 状态寄存器
    holding_registers[3] = 0x0000;  // 控制寄存器
    
    /* 初始化输入寄存器示例数据 */
    input_registers[0] = 0x5678;    // 温度传感器值
    input_registers[1] = 0x9ABC;    // 电压值
    input_registers[2] = 0xDEF0;    // 电流值
    
    /* 初始化线圈状态 */
    coils[0] = 0;  // LED状态
    coils[1] = 0;  // 蜂鸣器状态
    coils[2] = 1;  // 系统使能
}

/**
 * @brief RS485从机用户处理函数
 * 用户可以在这里处理寄存器读写事件
 */
void RS485_Slave_User_Process(void)
{
    static uint32_t last_update = 0;
    uint32_t current_time = get_system_tick();
    
    /* 每100ms更新一次输入寄存器（模拟传感器数据） */
    if((current_time - last_update) > 100)
    {
        last_update = current_time;
        
        /* 模拟传感器数据变化 */
        input_registers[0]++;  // 温度值递增
        if(input_registers[0] > 0xFFFF)
        {
            input_registers[0] = 0x0000;
        }
        
        input_registers[1] += 2;  // 电压值递增
        if(input_registers[1] > 0xFFFF)
        {
            input_registers[1] = 0x0000;
        }
    }
    
    /* 处理保持寄存器写入事件 */
    if(holding_registers[3] & 0x0001)  // 检查控制位
    {
        /* 执行某个操作 */
        holding_registers[2] |= 0x0001;  // 设置状态位
        holding_registers[3] &= ~0x0001; // 清除控制位
    }
    
    /* 处理线圈状态变化 */
    if(coils[0])  // LED控制
    {
        /* 点亮LED */
        // LED_On();
    }
    else
    {
        /* 熄灭LED */
        // LED_Off();
    }
}

/**
 * @brief USART1接收中断处理函数
 * 需要在中断向量表中注册此函数
 */
void USART1_IRQHandler(void)
{
    if(usart_interrupt_flag_get(USART1, USART_INT_FLAG_RBNE))
    {
        uint8_t received_byte = usart_data_receive(USART1);
        RS485_Slave_Receive_Byte(received_byte);
    }
}

/**
 * @brief 主程序中的使用示例
 */
void RS485_Example_Usage(void)
{
    /* 1. 初始化RS485从机 */
    RS485_Slave_Init();
    
    /* 2. 在主循环中调用处理函数 */
    while(1)
    {
        RS485_Slave_Process();
        
        /* 其他任务 */
        delay_1ms(1);
    }
}

/**
 * @brief 寄存器读写示例
 */
void RS485_Register_Example(void)
{
    /* 读取保持寄存器示例 */
    uint16_t device_id = holding_registers[0];
    uint16_t version = holding_registers[1];
    
    /* 写入保持寄存器示例 */
    holding_registers[2] = 0x0001;  // 设置状态位
    
    /* 读取线圈状态示例 */
    bool led_status = coils[0];
    bool buzzer_status = coils[1];
    
    /* 写入线圈状态示例 */
    coils[0] = 1;  // 点亮LED
    coils[1] = 0;  // 关闭蜂鸣器
    
    /* 读取输入寄存器示例 */
    uint16_t temperature = input_registers[0];
    uint16_t voltage = input_registers[1];
    uint16_t current = input_registers[2];
}

/**
 * @brief Modbus功能码测试示例
 */
void RS485_Function_Code_Example(void)
{
    /* 测试读保持寄存器 (功能码0x03) */
    /* 主机发送: 01 03 00 00 00 02 C4 0B */
    /* 从机响应: 01 03 04 12 34 00 01 85 F9 */
    
    /* 测试写单个寄存器 (功能码0x06) */
    /* 主机发送: 01 06 00 03 00 0A 48 0A */
    /* 从机响应: 01 06 00 03 00 0A 48 0A */
    
    /* 测试读线圈状态 (功能码0x01) */
    /* 主机发送: 01 01 00 00 00 10 3D CA */
    /* 从机响应: 01 01 02 00 00 90 48 */
    
    /* 测试写单个线圈 (功能码0x05) */
    /* 主机发送: 01 05 00 00 FF 00 8C 3A */
    /* 从机响应: 01 05 00 00 FF 00 8C 3A */
}
