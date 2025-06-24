  #include "gd32c10x_fmc.h"
#include "main.h"

// 写结构体到FLASH
int flash_write_struct(uint32_t addr, const void *p_struct, uint32_t struct_size)
{
    uint32_t i;
    uint32_t word;
    uint8_t buf[4];

    fmc_unlock();
    fmc_page_erase(addr);
    while(fmc_flag_get(FMC_FLAG_BUSY) == SET);

    for(i = 0; i < struct_size; i += 4) {
        memset(buf, 0xFF, 4);
        uint32_t remain = (struct_size - i >= 4) ? 4 : (struct_size - i);
        memcpy(buf, (const uint8_t*)p_struct + i, remain);
        word = ((uint32_t)buf[3] << 24) | ((uint32_t)buf[2] << 16) | ((uint32_t)buf[1] << 8) | buf[0];
        fmc_word_program(addr + i, word);
        while(fmc_flag_get(FMC_FLAG_BUSY) == SET);
    }
    fmc_lock();
    return 0;
}

// 从FLASH读取结构体
void flash_read_struct(uint32_t addr, void *p_struct, uint32_t struct_size)
{
    memcpy(p_struct, (const void*)addr, struct_size);
}

// 校验FLASH中的结构体内容
int flash_verify_struct(uint32_t addr, const void *p_struct, uint32_t struct_size)
{
    for(uint32_t i = 0; i < struct_size; i++) {
        if(*(volatile uint8_t*)(addr + i) != *((uint8_t*)p_struct + i)) {
            return -1; // 校验失败
        }
    }
    return 0; // 校验成功
} 
