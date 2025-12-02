#ifndef ONCHIP_FLASH_H
#define ONCHIP_FLASH_H
#include "gd32c10x_fmc.h"

#define PAGE_SIZE               ((uint16_t)0x400)       /* 1K Bytes */

#define Jump_app                  2 //1:跳转到APP1  2:跳转到APP2

#define FMC_BOOT_ADDR         	0x08000000     //boot程序10K
#define FMC_BOOT_END_ADDR     	0x080027FF

#define FMC_APP_ADDR          	0x08002800     //应用程序 55K
#define FMC_APP_END_ADDR      	0x080103FF

#define FMC_SAVE_ADDR         	0x08010400     //升级程序缓存区55K
#define FMC_SAVE_END_ADDR     	0x0801DFFF

#define FMC_UPDATE_ADDR         0x0801E000     //升级参数2K
#define FMC_UPDATE_END_ADDR     0x0801E7FF

#define FMC_LOG_BEGIN  	 		  0x0801E800     //log存储开始
#define FMC_LOG_END         	0x0801FFFF	   //log存储结束

#define PAGES_MAX       		(SAVE_LOG_BUFF / PAGE_SIZE)           //页数
typedef struct
{
	uint32_t hard_version;          //硬件版本
	uint32_t soft_version;          //软件件版本
	uint32_t usUploadResult;        //升级状态
	uint16_t ulCRC16;				//CRC校验
    uint32_t ulDataLength;          //升级数据长度
	uint32_t Boot_Progress;         //boot升级进度
	uint16_t bootCRC16;				//bootCRC校验必须放在结构体最后
	
}Uppara_flash;   //远程升级参数

typedef struct {
    struct {
        uint32_t soft_version;  // 软件版本号
    } run_para;
    struct {
        uint32_t upver;         // 升级版本号
        uint16_t upcrc16;       // 升级文件CRC16
        uint32_t upbinlen;      // 升级文件长度
        uint16_t upsequence;    // 升级序列号
        uint16_t upsequence_last; // 上次升级序列号
        uint16_t mcucrc16;      // MCU计算的CRC16
        uint8_t upsucces;        // 升级成功标志
        uint32_t mcuver;        // MCU版本号
    } ug_para;
} Gbl_parameter;
#define BOOT_END    0   //APP不需要升级
#define BOOT_BEGIN  1   //APP需要升级且开始升级
#define BOOT_TOAPP  2   //boot程序搬运完成跳到app

int32_t flash_opt_write(uint32_t addr,uint32_t len,uint8_t *buff);
int32_t flash_opt_read(uint32_t addr,uint32_t len,uint8_t *buff);
fmc_state_enum Flash_ErasePage(uint32_t StartPageAddr,uint32_t EndPageAddr);
fmc_state_enum Flash_Word_Program(uint32_t StartAddress,uint8_t *pData,uint32_t DataNum);
void fmc_write_data(uint32_t write_start_addr, uint8_t *data_buf, uint16_t data_lengh);
uint8_t fmc_read_data(uint32_t write_read_addr);
uint16_t crc16ForModbus(uint8_t *buff,uint32_t bufflen);
int flash_savepara(void);



#endif











