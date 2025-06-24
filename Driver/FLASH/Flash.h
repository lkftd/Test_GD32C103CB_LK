#ifndef __FLASH_H__
#define __FLASH_H__

#include "main.h"

// 结构体写入FLASH
extern int flash_write_struct(uint32_t addr, const void *p_struct, uint32_t struct_size);
// 结构体从FLASH读取
extern void flash_read_struct(uint32_t addr, void *p_struct, uint32_t struct_size);
// 结构体FLASH校验
extern int flash_verify_struct(uint32_t addr, const void *p_struct, uint32_t struct_size);

#endif // __FLASH_H__ 




