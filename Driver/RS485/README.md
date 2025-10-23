# RS485 Modbus RTU从机通讯功能

## 概述

本模块实现了完整的Modbus RTU从机通讯功能，支持标准的Modbus功能码，包括读写线圈、离散输入、保持寄存器和输入寄存器。

## 文件结构

```
Driver/RS485/
├── RS485_Slave.h      # 头文件，定义接口和数据结构
├── RS485_Slave.c      # 源文件，实现Modbus RTU从机功能
├── RS485_Example.c    # 使用示例
└── README.md          # 说明文档
```

## 硬件配置

### 引脚定义
- **USART1**: PA9(TX), PA10(RX)
- **方向控制**: PA8(DE/RE)
- **波特率**: 9600
- **数据位**: 8
- **停止位**: 1
- **校验位**: 无

### 硬件连接
```
MCU          RS485模块
PA9   -----> DI (数据输入)
PA10  -----> RO (数据输出)
PA8   -----> DE/RE (方向控制)
GND   -----> GND
3.3V  -----> VCC
```

## 功能特性

### 支持的功能码
- **0x01**: 读线圈状态
- **0x02**: 读离散输入
- **0x03**: 读保持寄存器
- **0x04**: 读输入寄存器
- **0x05**: 写单个线圈
- **0x06**: 写单个寄存器
- **0x0F**: 写多个线圈
- **0x10**: 写多个寄存器

### 寄存器映射
- **线圈**: 0x0000-0x000F (16个)
- **离散输入**: 0x0000-0x000F (16个)
- **保持寄存器**: 0x0000-0x001F (32个)
- **输入寄存器**: 0x0000-0x000F (16个)

## 使用方法

### 1. 初始化
```c
#include "RS485_Slave.h"

int main(void)
{
    // 系统初始化
    systick_config();
    
    // 初始化RS485从机
    RS485_Slave_Init();
    
    // 主循环
    while(1)
    {
        RS485_Slave_Process();
        delay_1ms(1);
    }
}
```

### 2. 中断处理
```c
// 在中断向量表中注册USART1中断处理函数
void USART1_IRQHandler(void)
{
    if(usart_interrupt_flag_get(USART1, USART_INT_FLAG_RBNE))
    {
        uint8_t received_byte = usart_data_receive(USART1);
        RS485_Slave_Receive_Byte(received_byte);
    }
}
```

### 3. 用户回调函数
```c
// 用户初始化函数
void RS485_Slave_User_Init(void)
{
    // 初始化寄存器数据
    holding_registers[0] = 0x1234;  // 设备ID
    holding_registers[1] = 0x0001;  // 设备版本
    coils[0] = 0;  // LED状态
}

// 用户处理函数
void RS485_Slave_User_Process(void)
{
    // 处理寄存器读写事件
    if(holding_registers[3] & 0x0001)
    {
        // 执行某个操作
        holding_registers[2] |= 0x0001;
        holding_registers[3] &= ~0x0001;
    }
}
```

## 通讯协议

### 帧格式
```
[从机地址][功能码][数据][CRC低字节][CRC高字节]
```

### 示例通讯

#### 读保持寄存器
```
主机发送: 01 03 00 00 00 02 C4 0B
从机响应: 01 03 04 12 34 00 01 85 F9
```

#### 写单个寄存器
```
主机发送: 01 06 00 03 00 0A 48 0A
从机响应: 01 06 00 03 00 0A 48 0A
```

#### 读线圈状态
```
主机发送: 01 01 00 00 00 10 3D CA
从机响应: 01 01 02 00 00 90 48
```

#### 写单个线圈
```
主机发送: 01 05 00 00 FF 00 8C 3A
从机响应: 01 05 00 00 FF 00 8C 3A
```

## 配置参数

### 可修改的宏定义
```c
#define MODBUS_SLAVE_ADDR      0x01    // 从机地址
#define RS485_BAUDRATE         9600    // 波特率
#define MODBUS_TIMEOUT_MS      100     // 超时时间
#define MODBUS_COIL_COUNT      16      // 线圈数量
#define MODBUS_HOLDING_COUNT   32      // 保持寄存器数量
```

### 寄存器地址范围
```c
#define MODBUS_COIL_START_ADDR        0x0000
#define MODBUS_DISCRETE_START_ADDR    0x0000
#define MODBUS_HOLDING_START_ADDR     0x0000
#define MODBUS_INPUT_START_ADDR       0x0000
```

## 错误处理

### 异常响应码
- **0x01**: 非法功能码
- **0x02**: 非法数据地址
- **0x03**: 非法数据值
- **0x04**: 从机设备故障

### 异常响应格式
```
[从机地址][功能码|0x80][异常码][CRC低字节][CRC高字节]
```

## 注意事项

1. **CRC校验**: 所有帧都包含CRC校验，确保数据完整性
2. **超时处理**: 帧间隔超过3.5字符时间视为新帧开始
3. **方向控制**: 发送前切换到发送模式，发送完成后切换回接收模式
4. **中断优先级**: 建议设置USART中断为较高优先级
5. **内存对齐**: 确保缓冲区内存对齐，提高传输效率

## 调试建议

1. **使用串口调试工具**: 如Modbus Poll、Modbus Slave等
2. **检查硬件连接**: 确保RS485模块正确连接
3. **验证CRC计算**: 使用在线CRC计算器验证
4. **监控中断**: 确认USART中断正常触发
5. **测试超时**: 验证帧间隔超时处理

## 扩展功能

### 添加新功能码
1. 在头文件中定义新的功能码
2. 在`RS485_Slave_Process_Modbus_Frame`函数中添加处理逻辑
3. 实现对应的处理函数

### 修改寄存器映射
1. 修改寄存器地址定义
2. 调整寄存器数量
3. 更新地址范围检查

### 添加自定义数据
1. 扩展数据结构
2. 实现读写接口
3. 添加数据验证

## 版本历史

- **v1.0**: 初始版本，实现基本Modbus RTU从机功能
