/**
 * @file OTA_485.h
 * @brief OTA升级协议头文件（基于RS485通讯）
 * @author LED Driver Team
 * @date 2025
 * @version 1.0
 * @note 实现通过RS485进行固件升级的协议定义
 */

#ifndef __OTA_485_H
#define __OTA_485_H

#include <stdint.h>
#include "onchipflash.h"

/* OTA协议命令码定义 */
#define VERSION        0x01    // 查询版本号
#define UPVERCHECK     0x02    // 版本检查
#define UPINFO         0x03    // 升级信息
#define UPDATA         0x04    // 升级数据
#define UPRESULT        0X05	//升级结果
#define UPAPPJUMP     	0X06	//升级后版本查询
#define UPEND           0X07    //升级结束
#define NOACTIVE        0X08    //停止主动上报

/* Flash页大小定义（如果未在onchipflash.h中定义） */
#ifndef FMC_PAGE_SIZE
#define FMC_PAGE_SIZE  PAGE_SIZE   // 使用PAGE_SIZE (1KB = 0x400)
#endif

/* Boot进度状态定义 */
#ifndef BOOT_TOAPP
#define BOOT_TOAPP     0x01    // 跳转到APP状态
#endif

#ifndef BOOT_END
#define BOOT_END       0x02    // 升级结束状态
#endif

/* 协议帧头定义 */
#define OTA_FRAME_HEAD1    0x5F  // 帧头字节1
#define OTA_FRAME_HEAD2    0xF5  // 帧头字节2
#define OTA_FRAME_TAIL     0xFA  // 帧尾字节

/* 响应码定义 */
#define OTA_RESPONSE_BASE  0x80  // 响应码基址（命令码 + 0x80）

/* 外部函数声明 */
/**
 * @brief Modbus CRC16计算函数
 * @param data 数据指针
 * @param len 数据长度
 * @return CRC16校验值
 */
//extern uint16_t crc16ForModbus(uint8_t *data, uint16_t len);

/**
 * @brief 通过RS485发送数据（设备2）
 * @param data 发送数据指针
 * @param len 数据长度
 */
extern void Uart0DMASendFunction(uint8_t *u8buf, uint16_t u16Len);

/**
 * @brief 保存参数到Flash
 * @return 0-成功，<0-失败
 */
extern int32_t flash_savepara(void);

/**
 * @brief Flash读取操作
 * @param addr 读取地址
 * @param len 读取长度
 * @param buff 读取缓冲区
 * @return 0-成功，<0-失败
 */
extern int32_t flash_opt_read(uint32_t addr, uint32_t len, uint8_t *buff);

/* 外部变量声明 */
/**
 * @brief 全局参数结构体
 * @note 包含运行参数和升级参数
 */




/* 全局变量声明（在OTA_485.c中定义） */
/**
 * @brief 保存页数
 */
extern uint32_t save_page_num;

/**
 * @brief 保存字节数（最后一页的字节数）
 */
extern uint32_t save_bytes_num;

/**
 * @brief 写入计数
 */
extern uint32_t Wb_count;

/**
 * @brief 升级索引
 */
extern uint32_t ug_index;

/**
 * @brief 完整页计数
 */
extern uint32_t Full_page_count;

/**
 * @brief Flash写入缓冲区
 * @note 大小为FMC_PAGE_SIZE
 */
extern uint32_t FlashWriteBuff[];

/* 函数声明 */
/**
 * @brief OTA升级处理函数
 * @param buff 接收到的数据缓冲区
 * @note 处理OTA升级协议的各种命令
 * @note 此函数为static，仅供内部调用
 */
// static void upgrade_fun(uint8_t *buff);  // 内部函数，不对外声明

#endif /* __OTA_485_H */

