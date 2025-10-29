/**
 * @file RS485_Slave.h
 * @brief Modbus RTU从机通讯功能
 * @author LED Driver Team
 * @date 2024
 * @version 1.0
 */

#ifndef __RS485_SLAVE_H
#define __RS485_SLAVE_H

#include "gd32c10x.h"
#include "gd32c10x_usart.h"
#include "gd32c10x_gpio.h"
#include "gd32c10x_rcu.h"
#include "gd32c10x_timer.h"
#include "gd32c10x_dma.h"
#include <stdint.h>
#include <stdbool.h>

/* RS485硬件配置 */
#define RS485_USART            USART0
#define RS485_GPIO_PORT        GPIOA
#define RS485_TX_PIN           GPIO_PIN_9
#define RS485_RX_PIN           GPIO_PIN_10
#define RS485_DE_PIN           GPIO_PIN_8          // 方向控制引脚
#define RS485_DE_PORT          GPIOA

/* RS485通讯参数 */
#define RS485_BAUDRATE         115200              // 高速通讯，适合实时控制
#define RS485_DATA_BITS        8
#define RS485_STOP_BITS        1
#define RS485_PARITY          USART_PARITY_NONE    // 无校验

/* Modbus RTU参数 */
#define MODBUS_SLAVE_ADDR      0x01                // 从机地址（灯板）
#define MODBUS_MAX_FRAME_LEN   256                 // 最大帧长度
#define MODBUS_TIMEOUT_MS      100                 // 超时时间(ms)
#define MODBUS_CRC_LEN         2                   // CRC长度

/* Modbus功能码 */
#define MODBUS_FC_READ_COILS           0x01        // 读线圈状态
#define MODBUS_FC_READ_DISCRETE        0x02        // 读离散输入
#define MODBUS_FC_READ_HOLDING        0x03        // 读保持寄存器
#define MODBUS_FC_READ_INPUT          0x04        // 读输入寄存器
#define MODBUS_FC_WRITE_SINGLE_COIL   0x05        // 写单个线圈
#define MODBUS_FC_WRITE_SINGLE_REG    0x06        // 写单个寄存器
#define MODBUS_FC_WRITE_MULTIPLE_COILS 0x0F       // 写多个线圈
#define MODBUS_FC_WRITE_MULTIPLE_REGS 0x10        // 写多个寄存器

/* Modbus异常码 */
#define MODBUS_EXCEPTION_ILLEGAL_FUNCTION    0x01   // 非法功能码
#define MODBUS_EXCEPTION_ILLEGAL_ADDRESS    0x02   // 非法数据地址
#define MODBUS_EXCEPTION_ILLEGAL_VALUE      0x03   // 非法数据值
#define MODBUS_EXCEPTION_SLAVE_FAILURE      0x04   // 从机设备故障

/* 寄存器地址定义 - LED灯板专用 */
#define MODBUS_COIL_START_ADDR        0x0000       // 线圈起始地址
#define MODBUS_COIL_COUNT             16           // 线圈数量
#define MODBUS_DISCRETE_START_ADDR    0x0000       // 离散输入起始地址
#define MODBUS_DISCRETE_COUNT         16           // 离散输入数量
#define MODBUS_HOLDING_START_ADDR     0x0001       // 保持寄存器起始地址（LED控制）
#define MODBUS_HOLDING_COUNT          80            // 保持寄存器数量
#define MODBUS_INPUT_START_ADDR       0x0000       // 输入寄存器起始地址
#define MODBUS_INPUT_COUNT            16           // 输入寄存器数量

/* LED控制寄存器地址映射 */
#define LED_REG_RED                   0x0001       // 红色分量 (R) - uint8
#define LED_REG_GREEN                 0x0002       // 绿色分量 (G) - uint8  
#define LED_REG_BLUE                  0x0003       // 蓝色分量 (B) - uint8
#define LED_REG_DELAY                 0x0004       // 灯闪烁延时时间 (ms) - uint16
#define LED_REG_BREATH_FLAG           0x0005       // 呼吸灯标志 - uint8

/* 状态定义 */
typedef enum {
    RS485_STATE_IDLE = 0,              // 空闲状态
    RS485_STATE_RECEIVING,             // 接收状态
    RS485_STATE_PROCESSING,            // 处理状态
    RS485_STATE_SENDING,               // 发送状态
    RS485_STATE_ERROR                  // 错误状态
} rs485_state_t;

/* Modbus帧结构 */
typedef struct {
    uint8_t slave_addr;                // 从机地址
    uint8_t function_code;              // 功能码
    uint16_t start_addr;               // 起始地址
    uint16_t quantity;                 // 数量
    uint8_t data[MODBUS_MAX_FRAME_LEN]; // 数据
    uint16_t data_len;                 // 数据长度
    uint16_t crc;                      // CRC校验
} modbus_frame_t;

/* RS485从机结构体 */
typedef struct {
    rs485_state_t state;               // 当前状态
    uint8_t rx_buffer[MODBUS_MAX_FRAME_LEN];  // 接收缓冲区
    uint8_t tx_buffer[MODBUS_MAX_FRAME_LEN];  // 发送缓冲区
    uint16_t rx_len;                    // 接收长度
    uint16_t tx_len;                    // 发送长度
    uint32_t last_rx_time;              // 最后接收时间
    bool frame_received;                // 帧接收完成标志
    bool frame_valid;                   // 帧有效标志
} rs485_slave_t;

/* 外部变量声明 */
extern rs485_slave_t g_rs485_slave;

/* 函数声明 */
void RS485_Slave_Init(void);
void RS485_Slave_Process(void);
void RS485_Slave_Receive_Byte(uint8_t byte);
void RS485_Slave_Process_Received_Data(uint8_t *data, uint16_t len);  // 新增：处理接收数据
void RS485_Slave_Send_Response(uint8_t *data, uint16_t len);
void RS485_Slave_Set_Direction(bool tx_enable);
uint16_t RS485_Slave_Calculate_CRC(uint8_t *data, uint16_t len);
bool RS485_Slave_Verify_CRC(uint8_t *data, uint16_t len);
void RS485_Slave_Process_Modbus_Frame(void);
void RS485_Slave_Handle_Read_Coils(uint16_t start_addr, uint16_t quantity);
void RS485_Slave_Handle_Read_Discrete(uint16_t start_addr, uint16_t quantity);
void RS485_Slave_Handle_Read_Holding(uint16_t start_addr, uint16_t quantity);
void RS485_Slave_Handle_Read_Input(uint16_t start_addr, uint16_t quantity);
void RS485_Slave_Handle_Write_Single_Coil(uint16_t addr, bool value);
void RS485_Slave_Handle_Write_Single_Register(uint16_t addr, uint16_t value);
void RS485_Slave_Handle_Write_Multiple_Coils(uint16_t start_addr, uint16_t quantity, uint8_t *data);
void RS485_Slave_Handle_Write_Multiple_Registers(uint16_t start_addr, uint16_t quantity, uint16_t *data);
void RS485_Slave_Send_Exception(uint8_t function_code, uint8_t exception_code);

/* LED控制数据获取函数声明 */
uint8_t RS485_Get_LED_Red(void);
uint8_t RS485_Get_LED_Green(void);
uint8_t RS485_Get_LED_Blue(void);
uint16_t RS485_Get_LED_Delay(void);
uint8_t RS485_Get_Breath_Flag(void);

/* 用户回调函数声明 */
void RS485_Slave_User_Init(void);
void RS485_Slave_User_Process(void);

#endif /* __RS485_SLAVE_H */
