/**
 * @file RS485_Slave.c
 * @brief Modbus RTU从机通讯功能实现
 * @author LED Driver Team
 * @date 2024
 * @version 1.0
 * @note 实现完整的Modbus RTU从机功能，支持LED灯板控制
 */

#include "RS485_Slave.h"
#include "systick.h"
#include "Timer.h" 
#include "../WS2812B/WS2812B.h"  // 包含WS2812B驱动头文件
#include <string.h>
#include <stdlib.h>
#include <stddef.h>  // for NULL

/* 全局变量 */
rs485_slave_t g_rs485_slave;                                // RS485从机状态结构体
uint8_t u8RS485_Slave_Receive_0X10_CMD= 0;

/* 寄存器数据存储 */
static uint8_t coils[MODBUS_COIL_COUNT];                    // 线圈状态寄存器
static uint8_t discrete_inputs[MODBUS_DISCRETE_COUNT];      // 离散输入寄存器
static uint16_t holding_registers[MODBUS_HOLDING_COUNT];    // 保持寄存器（LED控制专用）
static uint16_t input_registers[MODBUS_INPUT_COUNT];        // 输入寄存器

/* LED控制数据 */
static uint8_t led_red = 0;                                 // 红色分量 (0-255)
static uint8_t led_green = 0;                               // 绿色分量 (0-255)
static uint8_t led_blue = 0;                                // 蓝色分量 (0-255)
static uint16_t led_delay = 0;                            // 闪烁延时时间(ms)
static uint8_t breath_flag = 0;                            // 呼吸灯标志

/* 私有函数声明 */
static void RS485_GPIO_Init(void);                          // GPIO初始化
static void RS485_USART_Init(void);                         // USART初始化
static void RS485_Timer_Init(void);                         // 定时器初始化
static void RS485_Process_Received_Frame(void);             // 处理接收到的帧
static void RS485_Reset_State(void);                        // 重置状态
static uint32_t RS485_Get_Current_Time(void);               // 获取当前时间

/**
 * @brief RS485数据接收处理函数
 * @param data 接收到的数据缓冲区
 * @param len 数据长度
 * @note 在USART0中断中调用，处理RS485 Modbus数据
 */
void RS485_Slave_Process_Received_Data(uint8_t *data, uint16_t len)
{
    /* 逐字节处理接收到的数据 */
    for(uint16_t i = 0; i < len; i++)
    {
        RS485_Slave_Receive_Byte(data[i]);
    }
    
    /* 如果接收到数据，标记帧接收完成 */
    if(len > 0 && g_rs485_slave.rx_len > 0)
    {
        g_rs485_slave.frame_received = true;
        g_rs485_slave.state = RS485_STATE_PROCESSING;
    }
}

/**
 * @brief RS485从机初始化
 * @note 初始化硬件和软件状态，配置USART1用于RS485通讯
 */
void RS485_Slave_Init(void)
{
    /* 初始化全局结构体 */
    memset(&g_rs485_slave, 0, sizeof(rs485_slave_t));
    g_rs485_slave.state = RS485_STATE_IDLE;                    // 设置初始状态为空闲
    
    /* 初始化寄存器数据 */
    memset(coils, 0, sizeof(coils));                           // 清零线圈状态
    memset(discrete_inputs, 0, sizeof(discrete_inputs));       // 清零离散输入
    memset(holding_registers, 0, sizeof(holding_registers));   // 清零保持寄存器
    memset(input_registers, 0, sizeof(input_registers));       // 清零输入寄存器
    
    /* 初始化LED控制数据 */
    led_red = 0;                                               // 红色分量初始为0
    led_green = 255;                                             // 绿色分量初始为0
    led_blue = 75;                                              // 蓝色分量初始为0
    led_delay = 0;                                           // 默认500ms延时
    
    /* 同步到保持寄存器 */
    holding_registers[0] = led_red;                            // 0x0001 - 红色分量
    holding_registers[1] = led_green;                          // 0x0002 - 绿色分量
    holding_registers[2] = led_blue;                           // 0x0003 - 蓝色分量
    holding_registers[3] = led_delay;                          // 0x0004 - 延时时间
    holding_registers[4] = breath_flag;                          // 0x0005 - 呼吸灯标志

    
    /* 初始化硬件 */
    RS485_GPIO_Init();                                         // 初始化GPIO引脚
    RS485_USART_Init();                                        // 初始化USART1
    RS485_Timer_Init();                                        // 初始化定时器
    
    /* 用户初始化 */
    RS485_Slave_User_Init();                                   // 调用用户初始化函数
}

/**
 * @brief RS485从机主处理函数
 * @note 在主循环中调用，处理Modbus帧和用户逻辑
 */
void RS485_Slave_Process(void)
{
    uint32_t current_time = RS485_Get_Current_Time();          // 获取当前时间
    
    switch(g_rs485_slave.state)
    {
        case RS485_STATE_IDLE:
            /* 空闲状态，等待数据接收 */
            break;
            
        case RS485_STATE_RECEIVING:
            /* 检查接收超时 */
            if((current_time - g_rs485_slave.last_rx_time) > MODBUS_TIMEOUT_MS)
            {
                if(g_rs485_slave.rx_len > 0)
                {
                    /* 超时且有数据，标记帧接收完成 */
                    g_rs485_slave.frame_received = true;
                    g_rs485_slave.state = RS485_STATE_PROCESSING;
                }
                else
                {
                    /* 超时且无数据，重置状态 */
                    RS485_Reset_State();
                }
            }
            break;
            
        case RS485_STATE_PROCESSING:
            /* 处理接收到的Modbus帧 */
            RS485_Process_Received_Frame();
            g_rs485_slave.state = RS485_STATE_IDLE;            // 处理完成后回到空闲状态
            break;
            
        case RS485_STATE_SENDING:
            /* 发送状态，等待发送完成（在中断中处理） */
            break;
            
        case RS485_STATE_ERROR:
            /* 错误状态，重置系统 */
            RS485_Reset_State();
            break;
            
        default:
            /* 未知状态，重置系统 */
            RS485_Reset_State();
            break;
    }
    
    /* 调用用户处理函数 */
    RS485_Slave_User_Process();
}

/**
 * @brief 接收单字节数据
 * @param byte 接收到的字节
 * @note 在USART1中断中调用，处理Modbus帧的字节接收
 */
void RS485_Slave_Receive_Byte(uint8_t byte)
{
    uint32_t current_time = RS485_Get_Current_Time();          // 获取当前时间
    
    /* 检查帧间隔时间（3.5字符时间） */
    if((current_time - g_rs485_slave.last_rx_time) > 3)
    {
        /* 新帧开始，重置接收缓冲区 */
        g_rs485_slave.rx_len = 0;
    }
    
    /* 检查缓冲区溢出 */
    if(g_rs485_slave.rx_len >= MODBUS_MAX_FRAME_LEN)
    {
        /* 缓冲区溢出，重置状态 */
        RS485_Reset_State();
        return;
    }
    
    /* 存储接收到的字节到缓冲区 */
    g_rs485_slave.rx_buffer[g_rs485_slave.rx_len++] = byte;
    g_rs485_slave.last_rx_time = current_time;                 // 更新最后接收时间
    
    /* 更新状态为接收中 */
    if(g_rs485_slave.state == RS485_STATE_IDLE)
    {
        g_rs485_slave.state = RS485_STATE_RECEIVING;
    }
}

/**
 * @brief 发送响应数据
 * @param data 发送数据指针
 * @param len 数据长度
 * @note 发送Modbus响应帧，自动处理方向控制和状态管理
 */
void RS485_Slave_Send_Response(uint8_t *data, uint16_t len)
{
    /* 检查数据长度 */
    if(len > MODBUS_MAX_FRAME_LEN)
    {
        return;
    }
    
    /* 设置RS485为发送方向 */
    RS485_Slave_Set_Direction(true);
    
    /* 复制数据到发送缓冲区 */
    memcpy(g_rs485_slave.tx_buffer, data, len);
    g_rs485_slave.tx_len = len;
    
    /* 发送数据 */
    for(uint16_t i = 0; i < len; i++)
    {
        usart_data_transmit(USART0, g_rs485_slave.tx_buffer[i]);
        while(RESET == usart_flag_get(USART0, USART_FLAG_TBE));  // 等待发送缓冲区空
    }
    
    // /* 等待发送完成 */
     //while(RESET == usart_flag_get(USART0, USART_FLAG_TC));
    delay_us(150);
    /* 设置RS485为接收方向 */
    RS485_Slave_Set_Direction(false);
    
    /* 更新状态为空闲 */
    g_rs485_slave.state = RS485_STATE_IDLE;
}

/**
 * @brief 设置RS485方向控制
 * @param tx_enable true-发送模式，false-接收模式
 * @note 控制RS485收发器的工作模式
 */
void RS485_Slave_Set_Direction(bool tx_enable)
{
    if(tx_enable)
    {
        gpio_bit_set(RS485_DE_PORT, RS485_DE_PIN);    // 设置发送模式（DE=1）
    }
    else
    {
        gpio_bit_reset(RS485_DE_PORT, RS485_DE_PIN);  // 设置接收模式（DE=0）
    }
}

/**
 * @brief 计算CRC校验
 * @param data 数据指针
 * @param len 数据长度
 * @return CRC校验值
 * @note 使用Modbus标准CRC16算法计算校验值
 */
uint16_t RS485_Slave_Calculate_CRC(uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;                                   // CRC初始值
    
    for(uint16_t i = 0; i < len; i++)
    {
        crc ^= (uint16_t)data[i];                                      // 异或当前字节
        for(uint8_t j = 0; j < 8; j++)                       // 处理8位
        {
            if(crc & 0x0001)                                 // 检查最低位
            {
                crc = (crc >> 1) ^ 0xA001;                   // 右移并异或多项式
            }
            else
            {
                crc = crc >> 1;                              // 仅右移
            }
        }
    }
    
    return crc;
}

/**
 * @brief 验证CRC校验
 * @param data 数据指针
 * @param len 数据长度
 * @return true-校验通过，false-校验失败
 * @note 验证Modbus帧的CRC校验是否正确
 */
bool RS485_Slave_Verify_CRC(uint8_t *data, uint16_t len)
{
    /* 检查数据长度是否足够包含CRC */
    if(len < MODBUS_CRC_LEN)
    {
        return false;
    }
    
    /* 提取接收到的CRC值（大端字节序） */
    uint16_t received_crc = (data[len-1] << 8) | data[len-2];
    
    /* 计算数据的CRC值 */
    uint16_t calculated_crc = RS485_Slave_Calculate_CRC(data, len - MODBUS_CRC_LEN);
    
    /* 比较CRC值 */
    return (received_crc == calculated_crc);
}

/**
 * @brief 处理Modbus帧
 * @note 解析接收到的Modbus帧并执行相应的功能码处理
 */
void RS485_Slave_Process_Modbus_Frame(void)
{
    /* 检查最小帧长度 */
    if(g_rs485_slave.rx_len < 4)
    {
        return;
    }
    
    /* 验证CRC校验 */
    if(!RS485_Slave_Verify_CRC(g_rs485_slave.rx_buffer, g_rs485_slave.rx_len))
    {
        return;  // CRC校验失败，丢弃帧
    }
    
    /* 检查从机地址是否匹配 */
    if(g_rs485_slave.rx_buffer[0] != MODBUS_SLAVE_ADDR)
    {
        return;  // 地址不匹配，丢弃帧
    }
    
    /* 提取功能码和起始地址 */
    uint8_t function_code = g_rs485_slave.rx_buffer[1];        // 功能码
    uint16_t start_addr = (g_rs485_slave.rx_buffer[2] << 8) | g_rs485_slave.rx_buffer[3];  // 起始地址（大端字节序）
    uint16_t quantity = 0;                                     // 数量
    
    /* 根据功能码执行相应的处理 */
    switch(function_code)
    {
        // case MODBUS_FC_READ_COILS:                             // 0x01 - 读线圈状态
        //     if(g_rs485_slave.rx_len >= 8)
        //     {
        //         quantity = (g_rs485_slave.rx_buffer[4] << 8) | g_rs485_slave.rx_buffer[5];
        //         RS485_Slave_Handle_Read_Coils(start_addr, quantity);
        //     }
        //     break;
            
        // case MODBUS_FC_READ_DISCRETE:                          // 0x02 - 读离散输入
        //     if(g_rs485_slave.rx_len >= 8)
        //     {
        //         quantity = (g_rs485_slave.rx_buffer[4] << 8) | g_rs485_slave.rx_buffer[5];
        //         RS485_Slave_Handle_Read_Discrete(start_addr, quantity);
        //     }
        //     break;
            
        case MODBUS_FC_READ_HOLDING:                           // 0x03 - 读保持寄存器
            if(g_rs485_slave.rx_len >= 8)
            {
                quantity = (g_rs485_slave.rx_buffer[4] << 8) | g_rs485_slave.rx_buffer[5];
                RS485_Slave_Handle_Read_Holding(start_addr, quantity);
            }
            break;
            
        // case MODBUS_FC_READ_INPUT:                             // 0x04 - 读输入寄存器
        //     if(g_rs485_slave.rx_len >= 8)
        //     {
        //         quantity = (g_rs485_slave.rx_buffer[4] << 8) | g_rs485_slave.rx_buffer[5];
        //         RS485_Slave_Handle_Read_Input(start_addr, quantity);
        //     }
        //     break;
            
        // case MODBUS_FC_WRITE_SINGLE_COIL:                     // 0x05 - 写单个线圈
        //     if(g_rs485_slave.rx_len >= 8)
        //     {
        //         uint16_t value = (g_rs485_slave.rx_buffer[4] << 8) | g_rs485_slave.rx_buffer[5];
        //         RS485_Slave_Handle_Write_Single_Coil(start_addr, (value == 0xFF00));
        //     }
        //     break;
            
        case MODBUS_FC_WRITE_SINGLE_REG:                       // 0x06 - 写单个寄存器
            if(g_rs485_slave.rx_len >= 8)
            {
                uint16_t value = (g_rs485_slave.rx_buffer[4] << 8) | g_rs485_slave.rx_buffer[5];
                RS485_Slave_Handle_Write_Single_Register(start_addr, value);
            }
            break;
            
        // case MODBUS_FC_WRITE_MULTIPLE_COILS:                   // 0x0F - 写多个线圈
        //     if(g_rs485_slave.rx_len >= 9)
        //     {
        //         quantity = (g_rs485_slave.rx_buffer[4] << 8) | g_rs485_slave.rx_buffer[5];
        //         uint8_t byte_count = g_rs485_slave.rx_buffer[6];
        //         if(g_rs485_slave.rx_len >= (9 + byte_count))
        //         {
        //             RS485_Slave_Handle_Write_Multiple_Coils(start_addr, quantity, &g_rs485_slave.rx_buffer[7]);
        //         }
        //     }
        //     break;
            
        case MODBUS_FC_WRITE_MULTIPLE_REGS:                    // 0x10 - 写多个寄存器
            u8RS485_Slave_Receive_0X10_CMD=1;
            if(g_rs485_slave.rx_len >= 9)
            {

                quantity = (g_rs485_slave.rx_buffer[4] << 8) | g_rs485_slave.rx_buffer[5];
                uint8_t byte_count = g_rs485_slave.rx_buffer[6];
                if(g_rs485_slave.rx_len >= (9 + byte_count))
                {   
                    // 分配内存存储多个寄存器数据
                    uint16_t *reg_data = (uint16_t*)malloc(quantity * sizeof(uint16_t));
                    if(reg_data != NULL)
                    {
                        // 大端字节序：高字节在前，低字节在后
                        for(uint16_t i = 0; i < quantity; i++)
                        {
                            reg_data[i] = (g_rs485_slave.rx_buffer[7 + i*2] << 8) | g_rs485_slave.rx_buffer[8 + i*2];
                        }
                        RS485_Slave_Handle_Write_Multiple_Registers(start_addr, quantity, reg_data);
                        free(reg_data);
                    }
                }
            }
            break;
            
        default:
            /* 不支持的功能码，发送异常响应 */
            RS485_Slave_Send_Exception(function_code, MODBUS_EXCEPTION_ILLEGAL_FUNCTION);
            break;
    }
}

/**
 * @brief 处理读线圈状态
 */
void RS485_Slave_Handle_Read_Coils(uint16_t start_addr, uint16_t quantity)
{
    /* 检查地址范围 */
    if((start_addr < MODBUS_COIL_START_ADDR) || 
       (start_addr + quantity > MODBUS_COIL_START_ADDR + MODBUS_COIL_COUNT) ||
       (quantity == 0) || (quantity > 2000))
    {
        RS485_Slave_Send_Exception(MODBUS_FC_READ_COILS, MODBUS_EXCEPTION_ILLEGAL_ADDRESS);
        return;
    }
    
    uint8_t byte_count = (quantity + 7) / 8;
    uint8_t response[256];
    uint16_t response_len = 0;
    
    /* 构建响应帧 */
    response[response_len++] = MODBUS_SLAVE_ADDR;
    response[response_len++] = MODBUS_FC_READ_COILS;
    response[response_len++] = byte_count;
    
    /* 填充线圈数据 */
    for(uint16_t i = 0; i < quantity; i++)
    {
        uint16_t coil_addr = start_addr - MODBUS_COIL_START_ADDR + i;
        uint8_t byte_index = i / 8;
        uint8_t bit_index = i % 8;
        
        if(coils[coil_addr])
        {
            response[3 + byte_index] |= (1 << bit_index);
        }
        else
        {
            response[3 + byte_index] &= ~(1 << bit_index);
        }
    }
    
    response_len += byte_count;
    
    /* 计算并添加CRC */
    uint16_t crc = RS485_Slave_Calculate_CRC(response, response_len);
    response[response_len++] = crc & 0xFF;
    response[response_len++] = (crc >> 8) & 0xFF;
    
    /* 发送响应 */
    RS485_Slave_Send_Response(response, response_len);
}

/**
 * @brief 处理读离散输入
 */
void RS485_Slave_Handle_Read_Discrete(uint16_t start_addr, uint16_t quantity)
{
    /* 检查地址范围 */
    if((start_addr < MODBUS_DISCRETE_START_ADDR) || 
       (start_addr + quantity > MODBUS_DISCRETE_START_ADDR + MODBUS_DISCRETE_COUNT) ||
       (quantity == 0) || (quantity > 2000))
    {
        RS485_Slave_Send_Exception(MODBUS_FC_READ_DISCRETE, MODBUS_EXCEPTION_ILLEGAL_ADDRESS);
        return;
    }
    
    uint8_t byte_count = (quantity + 7) / 8;
    uint8_t response[256];
    uint16_t response_len = 0;
    
    /* 构建响应帧 */
    response[response_len++] = MODBUS_SLAVE_ADDR;
    response[response_len++] = MODBUS_FC_READ_DISCRETE;
    response[response_len++] = byte_count;
    
    /* 填充离散输入数据 */
    for(uint16_t i = 0; i < quantity; i++)
    {
        uint16_t input_addr = start_addr - MODBUS_DISCRETE_START_ADDR + i;
        uint8_t byte_index = i / 8;
        uint8_t bit_index = i % 8;
        
        if(discrete_inputs[input_addr])
        {
            response[3 + byte_index] |= (1 << bit_index);
        }
        else
        {
            response[3 + byte_index] &= ~(1 << bit_index);
        }
    }
    
    response_len += byte_count;
    
    /* 计算并添加CRC */
    uint16_t crc = RS485_Slave_Calculate_CRC(response, response_len);
    response[response_len++] = crc & 0xFF;
    response[response_len++] = (crc >> 8) & 0xFF;
    
    /* 发送响应 */
    RS485_Slave_Send_Response(response, response_len);
}

/**
 * @brief 处理读保持寄存器
 */
void RS485_Slave_Handle_Read_Holding(uint16_t start_addr, uint16_t quantity)
{
    /* 检查地址范围 */
    if((start_addr < MODBUS_HOLDING_START_ADDR) || 
       (start_addr + quantity > MODBUS_HOLDING_START_ADDR + MODBUS_HOLDING_COUNT) ||
       (quantity == 0) || (quantity > 125))
    {
        RS485_Slave_Send_Exception(MODBUS_FC_READ_HOLDING, MODBUS_EXCEPTION_ILLEGAL_ADDRESS);
        return;
    }
    
    uint8_t byte_count = quantity * 2;
    uint8_t response[256];
    uint16_t response_len = 0;
    
    /* 构建响应帧 */
    response[response_len++] = MODBUS_SLAVE_ADDR;
    response[response_len++] = MODBUS_FC_READ_HOLDING;
    response[response_len++] = byte_count;
    
    /* 填充寄存器数据 */
    for(uint16_t i = 0; i < quantity; i++)
    {
        uint16_t reg_addr = start_addr - MODBUS_HOLDING_START_ADDR + i;
        uint16_t value = holding_registers[reg_addr];
        response[response_len++] = (value >> 8) & 0xFF;
        response[response_len++] = value & 0xFF;
    }
    
    /* 计算并添加CRC */
    uint16_t crc = RS485_Slave_Calculate_CRC(response, response_len);
    response[response_len++] = crc & 0xFF;
    response[response_len++] = (crc >> 8) & 0xFF;
    
    /* 发送响应 */
    RS485_Slave_Send_Response(response, response_len);
}

/**
 * @brief 处理读输入寄存器
 */
void RS485_Slave_Handle_Read_Input(uint16_t start_addr, uint16_t quantity)
{
    /* 检查地址范围 */
    if((start_addr < MODBUS_INPUT_START_ADDR) || 
       (start_addr + quantity > MODBUS_INPUT_START_ADDR + MODBUS_INPUT_COUNT) ||
       (quantity == 0) || (quantity > 125))
    {
        RS485_Slave_Send_Exception(MODBUS_FC_READ_INPUT, MODBUS_EXCEPTION_ILLEGAL_ADDRESS);
        return;
    }
    
    uint8_t byte_count = quantity * 2;
    uint8_t response[256];
    uint16_t response_len = 0;
    
    /* 构建响应帧 */
    response[response_len++] = MODBUS_SLAVE_ADDR;
    response[response_len++] = MODBUS_FC_READ_INPUT;
    response[response_len++] = byte_count;
    
    /* 填充输入寄存器数据 */
    for(uint16_t i = 0; i < quantity; i++)
    {
        uint16_t reg_addr = start_addr - MODBUS_INPUT_START_ADDR + i;
        uint16_t value = input_registers[reg_addr];
        response[response_len++] = (value >> 8) & 0xFF;
        response[response_len++] = value & 0xFF;
    }
    
    /* 计算并添加CRC */
    uint16_t crc = RS485_Slave_Calculate_CRC(response, response_len);
    response[response_len++] = crc & 0xFF;
    response[response_len++] = (crc >> 8) & 0xFF;
    
    /* 发送响应 */
    RS485_Slave_Send_Response(response, response_len);
}

/**
 * @brief 处理写单个线圈
 */
void RS485_Slave_Handle_Write_Single_Coil(uint16_t addr, bool value)
{
    /* 检查地址范围 */
    if((addr < MODBUS_COIL_START_ADDR) || (addr >= MODBUS_COIL_START_ADDR + MODBUS_COIL_COUNT))
    {
        RS485_Slave_Send_Exception(MODBUS_FC_WRITE_SINGLE_COIL, MODBUS_EXCEPTION_ILLEGAL_ADDRESS);
        return;
    }
    
    /* 写入线圈状态 */
    uint16_t coil_addr = addr - MODBUS_COIL_START_ADDR;
    coils[coil_addr] = value ? 1 : 0;
    
    /* 发送确认响应 */
    uint8_t response[8];
    uint16_t response_len = 0;
    
    response[response_len++] = MODBUS_SLAVE_ADDR;
    response[response_len++] = MODBUS_FC_WRITE_SINGLE_COIL;
    response[response_len++] = (addr >> 8) & 0xFF;
    response[response_len++] = addr & 0xFF;
    response[response_len++] = value ? 0xFF : 0x00;
    response[response_len++] = 0x00;
    
    /* 计算并添加CRC */
    uint16_t crc = RS485_Slave_Calculate_CRC(response, response_len);
    response[response_len++] = crc & 0xFF;
    response[response_len++] = (crc >> 8) & 0xFF;
    
    /* 发送响应 */
    RS485_Slave_Send_Response(response, response_len);
}

/**
 * @brief 处理写单个寄存器 (功能码0x06)
 */
void RS485_Slave_Handle_Write_Single_Register(uint16_t addr, uint16_t value)
{
    /* 检查地址范围 */
    if((addr < MODBUS_HOLDING_START_ADDR) || (addr >= MODBUS_HOLDING_START_ADDR + MODBUS_HOLDING_COUNT))
    {
        RS485_Slave_Send_Exception(MODBUS_FC_WRITE_SINGLE_REG, MODBUS_EXCEPTION_ILLEGAL_ADDRESS);
        return;
    }
    
    /* 写入寄存器值并更新LED控制数据 */
    uint16_t reg_addr = addr - MODBUS_HOLDING_START_ADDR;
    holding_registers[reg_addr] = value;
    
    /* 根据寄存器地址更新对应的LED控制数据 */
    switch(addr)
    {
        case LED_REG_RED:    // 0x0001 - 红色分量
            led_red = (uint8_t)(value & 0xFF);
            break;
            
        case LED_REG_GREEN:  // 0x0002 - 绿色分量
            led_green = (uint8_t)(value & 0xFF);
            break;
            
        case LED_REG_BLUE:   // 0x0003 - 蓝色分量
            led_blue = (uint8_t)(value & 0xFF);
            break;
            
        case LED_REG_DELAY:  // 0x0004 - 延时时间
            led_delay = value;
            break;

        case LED_REG_BREATH_FLAG:  // 0x0005 - 呼吸灯标志
            breath_flag = (uint8_t)(value & 0xFF);
            break;
        default:
            break;
    }
    
    /* 发送确认响应 */
    uint8_t response[8];
    uint16_t response_len = 0;
    
    response[response_len++] = MODBUS_SLAVE_ADDR;
    response[response_len++] = MODBUS_FC_WRITE_SINGLE_REG;
    response[response_len++] = (addr >> 8) & 0xFF;    // 大端字节序
    response[response_len++] = addr & 0xFF;
    response[response_len++] = (value >> 8) & 0xFF;   // 大端字节序
    response[response_len++] = value & 0xFF;
    
    /* 计算并添加CRC */
    uint16_t crc = RS485_Slave_Calculate_CRC(response, response_len);
    response[response_len++] = crc & 0xFF;
    response[response_len++] = (crc >> 8) & 0xFF;
    
    /* 发送响应 */
    RS485_Slave_Send_Response(response, response_len);
}

/**
 * @brief 处理写多个线圈
 */
void RS485_Slave_Handle_Write_Multiple_Coils(uint16_t start_addr, uint16_t quantity, uint8_t *data)
{
    /* 检查地址范围 */
    if((start_addr < MODBUS_COIL_START_ADDR) || 
       (start_addr + quantity > MODBUS_COIL_START_ADDR + MODBUS_COIL_COUNT) ||
       (quantity == 0) || (quantity > 1968))
    {
        RS485_Slave_Send_Exception(MODBUS_FC_WRITE_MULTIPLE_COILS, MODBUS_EXCEPTION_ILLEGAL_ADDRESS);
        return;
    }
    
    /* 写入线圈状态 */
    for(uint16_t i = 0; i < quantity; i++)
    {
        uint16_t coil_addr = start_addr - MODBUS_COIL_START_ADDR + i;
        uint8_t byte_index = i / 8;
        uint8_t bit_index = i % 8;
        
        coils[coil_addr] = (data[byte_index] & (1 << bit_index)) ? 1 : 0;
    }
    
    /* 发送确认响应 */
    uint8_t response[8];
    uint16_t response_len = 0;
    
    response[response_len++] = MODBUS_SLAVE_ADDR;
    response[response_len++] = MODBUS_FC_WRITE_MULTIPLE_COILS;
    response[response_len++] = (start_addr >> 8) & 0xFF;
    response[response_len++] = start_addr & 0xFF;
    response[response_len++] = (quantity >> 8) & 0xFF;
    response[response_len++] = quantity & 0xFF;
    
    /* 计算并添加CRC */
    uint16_t crc = RS485_Slave_Calculate_CRC(response, response_len);
    response[response_len++] = crc & 0xFF;
    response[response_len++] = (crc >> 8) & 0xFF;
    
    /* 发送响应 */
    RS485_Slave_Send_Response(response, response_len);
}

/**
 * @brief 处理写多个寄存器 (功能码0x10)
 */
void RS485_Slave_Handle_Write_Multiple_Registers(uint16_t start_addr, uint16_t quantity, uint16_t *data)
{
    /* 检查地址范围 */
    if((start_addr < MODBUS_HOLDING_START_ADDR) || 
       (start_addr + quantity > MODBUS_HOLDING_START_ADDR + MODBUS_HOLDING_COUNT) ||
       (quantity == 0) || (quantity > 123))
    {
        RS485_Slave_Send_Exception(MODBUS_FC_WRITE_MULTIPLE_REGS, MODBUS_EXCEPTION_ILLEGAL_ADDRESS);
        return;
    }
    
    /* 写入寄存器值并更新LED控制数据 */
    for(uint16_t i = 0; i < quantity; i++)
    {
        uint16_t reg_addr = start_addr - MODBUS_HOLDING_START_ADDR + i;
        uint16_t addr = start_addr + i;
        uint16_t value = data[i];
        
        holding_registers[reg_addr] = value;
        
        /* 根据寄存器地址更新对应的LED控制数据 */
        switch(addr)
        {
            case LED_REG_RED:    // 0x0001 - 红色分量
                led_red = (uint8_t)(value & 0xFF);
                break;
                
            case LED_REG_GREEN:  // 0x0002 - 绿色分量
                led_green = (uint8_t)(value & 0xFF);
                break;
                
            case LED_REG_BLUE:   // 0x0003 - 蓝色分量
                led_blue = (uint8_t)(value & 0xFF);
                break;
                
            case LED_REG_DELAY:  // 0x0004 - 延时时间
                led_delay = value;
                break;

            case LED_REG_BREATH_FLAG:  // 0x0005 - 呼吸灯标志
                breath_flag = (uint8_t)(value & 0xFF);
                break;
                
            default:
                break;
        }
    }
    
    /* 发送确认响应 */
    uint8_t response[8];
    uint16_t response_len = 0;
    
    response[response_len++] = MODBUS_SLAVE_ADDR;
    response[response_len++] = MODBUS_FC_WRITE_MULTIPLE_REGS;
    response[response_len++] = (start_addr >> 8) & 0xFF;    // 大端字节序
    response[response_len++] = start_addr & 0xFF;
    response[response_len++] = (quantity >> 8) & 0xFF;      // 大端字节序
    response[response_len++] = quantity & 0xFF;
    
    /* 计算并添加CRC */
    uint16_t crc = RS485_Slave_Calculate_CRC(response, response_len);
    response[response_len++] = crc & 0xFF;
    response[response_len++] = (crc >> 8) & 0xFF;
    
    /* 发送响应 */
    RS485_Slave_Send_Response(response, response_len);
}

/**
 * @brief 发送异常响应
 */
void RS485_Slave_Send_Exception(uint8_t function_code, uint8_t exception_code)
{
    uint8_t response[5];
    uint16_t response_len = 0;
    
    response[response_len++] = MODBUS_SLAVE_ADDR;
    response[response_len++] = function_code | 0x80;  // 异常响应标志
    response[response_len++] = exception_code;
    
    /* 计算并添加CRC */
    uint16_t crc = RS485_Slave_Calculate_CRC(response, response_len);
    response[response_len++] = crc & 0xFF;
    response[response_len++] = (crc >> 8) & 0xFF;
    
    /* 发送响应 */
    RS485_Slave_Send_Response(response, response_len);
}

/* 私有函数实现 */

/**
 * @brief GPIO初始化
 * @note 配置RS485方向控制引脚，USART0引脚已在usart0.c中配置
 */
static void RS485_GPIO_Init(void)
{
    /* 使能GPIO时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    
    /* 配置RS485方向控制引脚 */
    gpio_init(RS485_DE_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, RS485_DE_PIN);
    gpio_bit_reset(RS485_DE_PORT, RS485_DE_PIN);  // 初始为接收模式
}

/**
 * @brief USART初始化
 */
static void RS485_USART_Init(void)
{
    /* 使能USART时钟 */
    rcu_periph_clock_enable(RCU_USART0);
    
    /* 配置USART参数 */
    usart_deinit(RS485_USART);
    usart_baudrate_set(RS485_USART, RS485_BAUDRATE);
    usart_receive_config(RS485_USART, USART_RECEIVE_ENABLE);
    usart_transmit_config(RS485_USART, USART_TRANSMIT_ENABLE);
    usart_parity_config(RS485_USART, USART_PM_NONE);
    usart_word_length_set(RS485_USART, USART_WL_8BIT);
    usart_stop_bit_set(RS485_USART, USART_STB_1BIT);
    usart_hardware_flow_rts_config(RS485_USART, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(RS485_USART, USART_CTS_DISABLE);
    usart_dma_receive_config(USART0, USART_RECEIVE_DMA_ENABLE);
    usart_dma_transmit_config(USART0, USART_TRANSMIT_DMA_ENABLE);
    /* 使能USART */
    usart_enable(RS485_USART);
    
    /* 使能接收中断和空闲中断 */
    nvic_irq_enable(USART0_IRQn, 6, 0);	
    usart_interrupt_enable(RS485_USART, USART_INT_RBNE);        // 接收数据中断
    usart_interrupt_enable(RS485_USART, USART_INT_IDLE);        // 空闲中断（帧结束检测）
    usart_interrupt_enable(RS485_USART, USART_INT_TC);          // 发送完成中断
}

/**
 * @brief 定时器初始化（用于超时检测）
 */
static void RS485_Timer_Init(void)
{
    /* 使用系统滴答定时器进行超时检测 */
    /* 这里可以配置一个专门的定时器，或者使用系统滴答定时器 */
}

/**
 * @brief 处理接收到的帧
 */
static void RS485_Process_Received_Frame(void)
{
    if(g_rs485_slave.frame_received)
    {
        g_rs485_slave.frame_received = false;
        RS485_Slave_Process_Modbus_Frame();
    }
}

/**
 * @brief 重置状态
 */
static void RS485_Reset_State(void)
{
    g_rs485_slave.state = RS485_STATE_IDLE;
    g_rs485_slave.rx_len = 0;
    g_rs485_slave.frame_received = false;
    g_rs485_slave.frame_valid = false;
}

/**
 * @brief 获取当前时间
 */
static uint32_t RS485_Get_Current_Time(void)
{
    return get_system_tick();
}

/* LED控制数据获取函数 */
uint8_t RS485_Get_LED_Red(void)
{
    return led_red;
}

uint8_t RS485_Get_LED_Green(void)
{
    return led_green;
}

uint8_t RS485_Get_LED_Blue(void)
{
    return led_blue;
}

uint16_t RS485_Get_LED_Delay(void)
{
    return led_delay;
}

uint8_t RS485_Get_Breath_Flag(void)
{
    return breath_flag;
}

/* 用户回调函数实现（空实现，用户可重写） */
void RS485_Slave_User_Init(void)
{
    /* 用户初始化代码 */
    /* 可以在这里初始化LED硬件 */
}

void RS485_Slave_User_Process(void)
{
    /* 用户处理代码 */
    /* 可以在这里处理LED闪烁逻辑 */
    static uint32_t last_blink_time = 0;
    uint32_t current_time = get_system_tick();
    static uint8_t first_time = 0;
    
    /* LED控制逻辑 */
    if(led_delay == 0)
    {
        if((u8RS485_Slave_Receive_0X10_CMD == 1)||(first_time == 0)||(first_time = 100)||(first_time = 200))
        {            
            Color_LED(led_green, led_red, led_blue);
            u8RS485_Slave_Receive_0X10_CMD = 0;
        }
        else
        {
            ;
        }
    }
    else if(led_delay > 0)
    {
        if(breath_flag == 0)
        {
            /* 闪烁模式：delay>0表示闪烁间隔(ms) */
            if((current_time - last_blink_time) >= led_delay)
            {
                last_blink_time = current_time;
                
                /* 闪烁逻辑：交替显示颜色和关闭 */
                static uint8_t blink_state = 0;
                if(blink_state == 0)
                {
                    /* 显示颜色 */
                    Color_LED(led_green, led_red, led_blue);
                    blink_state = 1;
                }
                else
                {
                    /* 关闭LED */
                    Color_LED(0, 0, 0);
                    blink_state = 0;
                }
            }
        }
        else if(breath_flag == 1)
        {
						Simple_Fade (led_green, led_red, led_blue, 0, 0, 0, led_delay); 
						//delay_1ms(led_delay*5); //闂撮殧鏃堕棿			
			
						//Simple_Fade (0, 0, 0, led_green, led_red, led_blue, led_delay); 
						//delay_1ms(led_delay*5); //闂撮殧鏃堕棿
        }
        else 
        {
            ;
        }
    }
    
    // else if(led_delay == 0xFFFF)
    // {
    //     /* 特殊模式：彩虹循环效果 */
    //     static uint8_t rainbow_index = 0;
    //     static uint32_t last_rainbow_time = 0;
        
    //     if((current_time - last_rainbow_time) >= 50)  // 50ms间隔
    //     {
    //         last_rainbow_time = current_time;
            
    //         /* 彩虹颜色循环 */
    //         uint8_t r, g, b;
    //         rainbow_index = (rainbow_index + 1) % 6;
            
    //         switch(rainbow_index)
    //         {
    //             case 0: r = 255; g = 0;   b = 0;   break;  // 红色
    //             case 1: r = 255; g = 127; b = 0;   break;  // 橙色
    //             case 2: r = 255; g = 255; b = 0;   break;  // 黄色
    //             case 3: r = 0;   g = 255; b = 0;   break;  // 绿色
    //             case 4: r = 0;   g = 0;   b = 255; break;  // 蓝色
    //             case 5: r = 127; g = 0;   b = 255; break;  // 紫色
    //         }
            
    //         WS2812B_Set_Color(r, g, b);
    //     }
    // }
    else
    {
        /* delay<0表示关闭LED */
        Color_LED(0, 0, 0);
    }
    if(first_time < 250)
    {
        first_time ++;
    }
        
}
