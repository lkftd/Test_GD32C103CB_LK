#include <stddef.h>
#include "onchipflash.h"
#include "gd32c10x.h"  /* 包含 gd32c10x.h 以使用 __disable_irq 和 __enable_irq */

static int32_t flash_program_words(uint32_t addr, uint32_t len, const uint8_t *buff);
static const uint16_t crc16Table[] =
{
    0x0000, 0xC0C1, 0xC181, 0x0140, 0xC301, 0x03C0, 0x0280, 0xC241,
    0xC601, 0x06C0, 0x0780, 0xC741, 0x0500, 0xC5C1, 0xC481, 0x0440,
    0xCC01, 0x0CC0, 0x0D80, 0xCD41, 0x0F00, 0xCFC1, 0xCE81, 0x0E40,
    0x0A00, 0xCAC1, 0xCB81, 0x0B40, 0xC901, 0x09C0, 0x0880, 0xC841,
    0xD801, 0x18C0, 0x1980, 0xD941, 0x1B00, 0xDBC1, 0xDA81, 0x1A40,
    0x1E00, 0xDEC1, 0xDF81, 0x1F40, 0xDD01, 0x1DC0, 0x1C80, 0xDC41,
    0x1400, 0xD4C1, 0xD581, 0x1540, 0xD701, 0x17C0, 0x1680, 0xD641,
    0xD201, 0x12C0, 0x1380, 0xD341, 0x1100, 0xD1C1, 0xD081, 0x1040,
    0xF001, 0x30C0, 0x3180, 0xF141, 0x3300, 0xF3C1, 0xF281, 0x3240,
    0x3600, 0xF6C1, 0xF781, 0x3740, 0xF501, 0x35C0, 0x3480, 0xF441,
    0x3C00, 0xFCC1, 0xFD81, 0x3D40, 0xFF01, 0x3FC0, 0x3E80, 0xFE41,
    0xFA01, 0x3AC0, 0x3B80, 0xFB41, 0x3900, 0xF9C1, 0xF881, 0x3840,
    0x2800, 0xE8C1, 0xE981, 0x2940, 0xEB01, 0x2BC0, 0x2A80, 0xEA41,
    0xEE01, 0x2EC0, 0x2F80, 0xEF41, 0x2D00, 0xEDC1, 0xEC81, 0x2C40,
    0xE401, 0x24C0, 0x2580, 0xE541, 0x2700, 0xE7C1, 0xE681, 0x2640,
    0x2200, 0xE2C1, 0xE381, 0x2340, 0xE101, 0x21C0, 0x2080, 0xE041,
    0xA001, 0x60C0, 0x6180, 0xA141, 0x6300, 0xA3C1, 0xA281, 0x6240,
    0x6600, 0xA6C1, 0xA781, 0x6740, 0xA501, 0x65C0, 0x6480, 0xA441,
    0x6C00, 0xACC1, 0xAD81, 0x6D40, 0xAF01, 0x6FC0, 0x6E80, 0xAE41,
    0xAA01, 0x6AC0, 0x6B80, 0xAB41, 0x6900, 0xA9C1, 0xA881, 0x6840,
    0x7800, 0xB8C1, 0xB981, 0x7940, 0xBB01, 0x7BC0, 0x7A80, 0xBA41,
    0xBE01, 0x7EC0, 0x7F80, 0xBF41, 0x7D00, 0xBDC1, 0xBC81, 0x7C40,
    0xB401, 0x74C0, 0x7580, 0xB541, 0x7700, 0xB7C1, 0xB681, 0x7640,
    0x7200, 0xB2C1, 0xB381, 0x7340, 0xB101, 0x71C0, 0x7080, 0xB041,
    0x5000, 0x90C1, 0x9181, 0x5140, 0x9301, 0x53C0, 0x5280, 0x9241,
    0x9601, 0x56C0, 0x5780, 0x9741, 0x5500, 0x95C1, 0x9481, 0x5440,
    0x9C01, 0x5CC0, 0x5D80, 0x9D41, 0x5F00, 0x9FC1, 0x9E81, 0x5E40,
    0x5A00, 0x9AC1, 0x9B81, 0x5B40, 0x9901, 0x59C0, 0x5880, 0x9841,
    0x8801, 0x48C0, 0x4980, 0x8941, 0x4B00, 0x8BC1, 0x8A81, 0x4A40,
    0x4E00, 0x8EC1, 0x8F81, 0x4F40, 0x8D01, 0x4DC0, 0x4C80, 0x8C41,
    0x4400, 0x84C1, 0x8581, 0x4540, 0x8701, 0x47C0, 0x4680, 0x8641,
    0x8201, 0x42C0, 0x4380, 0x8341, 0x4100, 0x81C1, 0x8081, 0x4040
};
Gbl_parameter gb_para;
//CRC16计算函数 查表法
uint16_t crc16ForModbus(uint8_t *buff,uint32_t bufflen)
{

    uint8_t buf;
    uint16_t crc16 = 0xFFFF;
	int i;
    for (i = 0; i < bufflen; i++ )
    {
        buf = buff[i] ^ crc16;
        crc16 >>= 8;
        crc16 ^= crc16Table[buf];
    }
   return  crc16;
}
//FLASH写入操作：
int32_t flash_opt_write(uint32_t addr,uint32_t len,uint8_t *buff)   
{
    int32_t ret = 0;

    if((NULL == buff) || (0U == len)){
        return 0;
    }

    __disable_irq();  /* 关闭中断，防止Flash操作被打断 */
    fmc_unlock();
    fmc_flag_clear(FMC_FLAG_PGERR | FMC_FLAG_WPERR | FMC_FLAG_END);

    ret = flash_program_words(addr, len, buff);

    fmc_lock();
    __enable_irq();  /* 恢复中断 */
    return ret;
}
//FLASH读取操作：
int32_t flash_opt_read(uint32_t addr,uint32_t len,uint8_t *buff)  //读数据
{                           
    uint32_t start_addr, end_addr, aligned_end;
    uint32_t word_addr;

    if((NULL == buff) || (0U == len)){
        return 0;
    }

    start_addr = addr & ~0x3U;
    end_addr = addr + len;
    aligned_end = (end_addr + 3U) & ~0x3U;

    for(word_addr = start_addr; word_addr < aligned_end; word_addr += 4U){
        uint32_t word_value = *(__IO uint32_t *)word_addr;
        for(uint32_t byte_idx = 0; byte_idx < 4U; ++byte_idx){
            uint32_t byte_addr = word_addr + byte_idx;
            if((byte_addr < addr) || (byte_addr >= end_addr)){
                continue;
            }
            buff[byte_addr - addr] = (uint8_t)((word_value >> (8U * byte_idx)) & 0xFFU);
        }
    }

    return 0;
}

  fmc_state_enum Flash_ErasePage(uint32_t StartPageAddr,uint32_t EndPageAddr)
  {
      uint32_t i;
      fmc_state_enum FLASHStatus=FMC_READY;
  
      __disable_irq();  /* 关闭中断，防止Flash擦除操作被打断 */
      fmc_unlock();
      fmc_flag_clear(FMC_FLAG_PGERR | FMC_FLAG_WPERR | FMC_FLAG_END);
  
      for(i=StartPageAddr;i<=EndPageAddr;i+=PAGE_SIZE){
          FLASHStatus = fmc_page_erase(i);
          if(FLASHStatus!=FMC_READY){
              fmc_lock();
              __enable_irq();  /* 恢复中断 */
              return    FLASHStatus;
          }
      }
      fmc_lock();
      __enable_irq();  /* 恢复中断 */
      return FLASHStatus;
  }

  /**
  * @brief  将数据烧写到指定地址的Flash中 。
  * @param  Address Flash起始地址。
  * @param  Data 数据存储区起始地址。
  * @param  DataNum 数据字节数。
  * @retval 数据烧写状态。
  */
fmc_state_enum Flash_Word_Program(uint32_t StartAddress,uint8_t *pData,uint32_t DataNum) 
{
    fmc_state_enum FLASHStatus = FMC_READY;

    uint32_t i;

    if(StartAddress<FMC_BOOT_END_ADDR){
        return FMC_PGERR;
    }
    
    __disable_irq();  /* 关闭中断，防止Flash写入操作被打断 */
    /* Clear All pending flags */
    fmc_flag_clear(FMC_FLAG_PGERR | FMC_FLAG_WPERR | FMC_FLAG_END);

    for(i=0;i<(DataNum>>2);i++)
    {
        FLASHStatus = fmc_word_program(StartAddress, *((uint32_t*)pData));
        if (FLASHStatus == FMC_READY){
            StartAddress += 4;
            pData += 4;
        }else{ 
            __enable_irq();  /* 恢复中断 */
            return FLASHStatus;
        }
    }
    __enable_irq();  /* 恢复中断 */
    return FLASHStatus;
}

void fmc_write_data(uint32_t write_start_addr, uint8_t *data_buf, uint16_t data_lengh)
{
	uint32_t erase_addr;
	int32_t data_earse_num;
	
	__disable_irq();  /* 关闭中断，防止Flash擦除和写入操作被打断 */
	fmc_unlock();                                                                                                        /* 解锁FMC */
	/* 清除错误标志 */
	fmc_flag_clear(FMC_FLAG_PGERR | FMC_FLAG_WPERR | FMC_FLAG_END);


	erase_addr = write_start_addr;
	data_earse_num = data_lengh;

	if(write_start_addr% PAGE_SIZE == 0)  /* 若写入地址为页起始地址 */
	{
		for(;data_earse_num>0;)
		{
			fmc_page_erase(erase_addr);
			/* 清除错误标志 */
			fmc_flag_clear(FMC_FLAG_PGERR | FMC_FLAG_WPERR | FMC_FLAG_END);
			erase_addr+=PAGE_SIZE;
			data_earse_num-=PAGE_SIZE;
		}
	}else{
	/*若写入地址不是页起始地址*/
		for(;(data_earse_num>0||erase_addr>=write_start_addr+data_lengh);)
		{
			fmc_page_erase(erase_addr);
			fmc_flag_clear(FMC_FLAG_PGERR | FMC_FLAG_WPERR | FMC_FLAG_END);                   
			erase_addr+=PAGE_SIZE;
			data_earse_num-=PAGE_SIZE;
		}
	}

	/* 写入数据 */
	if(flash_program_words(write_start_addr, data_lengh, data_buf) != 0){
        fmc_lock();
        __enable_irq();  /* 恢复中断 */
        return;
    }
	fmc_lock();
	__enable_irq();  /* 恢复中断 */
}

uint8_t fmc_read_data(uint32_t write_read_addr)
{
     return *(uint8_t *)write_read_addr;
}

static int32_t flash_program_words(uint32_t addr, uint32_t len, const uint8_t *buff)
{
    uint32_t start_addr, end_addr, aligned_end;
    uint32_t word_addr;

    if((NULL == buff) || (0U == len)){
        return 0;
    }

    /* 注意：此函数由 flash_opt_write 或 fmc_write_data 调用，它们已经关闭了中断 */
    start_addr = addr & ~0x3U;
    end_addr = addr + len;
    aligned_end = (end_addr + 3U) & ~0x3U;

    for(word_addr = start_addr; word_addr < aligned_end; word_addr += 4U){
        uint32_t current_word = *(__IO uint32_t *)word_addr;
        uint32_t new_word = current_word;

        for(uint32_t byte_idx = 0; byte_idx < 4U; ++byte_idx){
            uint32_t byte_addr = word_addr + byte_idx;
            if((byte_addr < addr) || (byte_addr >= end_addr)){
                continue;
            }
            uint8_t byte_value = buff[byte_addr - addr];
            new_word &= ~(0xFFU << (8U * byte_idx));
            new_word |= ((uint32_t)byte_value) << (8U * byte_idx);
        }

        if(new_word != current_word){
            if(FMC_READY != fmc_word_program(word_addr, new_word)){
                return -1;
            }
            fmc_flag_clear(FMC_FLAG_PGERR | FMC_FLAG_WPERR | FMC_FLAG_END);
        }
    }

    return 0;
}

 int flash_savepara(void)
{
	int i = 0;
	uint16_t  crc = 0;
	Uppara_flash flashread = {0};
	Uppara_flash flashwrite = {0};
	
	flashwrite.ulDataLength = gb_para.ug_para.upbinlen;
	flashwrite.hard_version = 0x00;
	flashwrite.soft_version = gb_para.ug_para.upver;
	flashwrite.ulCRC16 = 		gb_para.ug_para.mcucrc16;
	flashwrite.usUploadResult = 0x00;
	flashwrite.Boot_Progress = BOOT_BEGIN;
	flashwrite.bootCRC16 = crc16ForModbus((uint8_t*)&flashwrite,sizeof(Uppara_flash) - 4);
	printf("flash = %04X, len = %d\r\n",flashwrite.bootCRC16,sizeof(Uppara_flash) - 4);
	for(i = 0; i< 3 ;i++)
	{
		memset(&flashread,0,sizeof(Uppara_flash));
		fmc_write_data(FMC_UPDATE_ADDR,(uint8_t *)&flashwrite,sizeof(Uppara_flash));
		
		flash_opt_read(FMC_UPDATE_ADDR,sizeof(Uppara_flash),(uint8_t *)&flashread);
		crc = crc16ForModbus((uint8_t*)&flashread,sizeof(Uppara_flash) - 4);
		printf("flashread.bootCRC16 = %04X crc = %04X\r\n",flashread.bootCRC16 , crc);
		if(flashread.bootCRC16 == crc)
		{
			//跳转到boot
			printf("Jump to boot\r\n");
			i = 0;
			//__set_FAULTMASK(1);     //升级完成后不进行boot跳转
			//NVIC_SystemReset();
			return 0;
		}
	}
	if(i > 3)
	{
		printf("flash_savepara error\r\n");
		return -1;
	}
	return 0;
}


