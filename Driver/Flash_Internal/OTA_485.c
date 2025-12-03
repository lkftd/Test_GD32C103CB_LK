/**
 * @file OTA_485.c
 * @brief OTA升级协议实现（基于RS485通讯）
 * @author LED Driver Team
 * @date 2025
 * @version 1.0
 * @note 实现通过RS485进行固件升级的协议处理
 */

#include <stdint.h>
#include <string.h>
#include "OTA_485.h"
#include "onchipflash.h"


#include <stdio.h>


/* 全局变量定义 */
uint32_t save_page_num = 0;           // 保存页数
uint32_t save_bytes_num = 0;           // 保存字节数（最后一页的字节数）
uint32_t Wb_count = 0;                 // 写入计数
uint32_t ug_index = 0;                  // 升级索引
uint32_t Full_page_count = 0;          // 完整页计数
uint32_t FlashWriteBuff[FMC_PAGE_SIZE / 4];  // Flash写入缓冲区（按32位对齐）
extern Gbl_parameter gb_para;
/* 静态函数声明 */
 void upgrade_fun(uint8_t *buff);

/* ============================================================================
 * 函数实现
 * ============================================================================ */

/**
 * @brief OTA升级处理函数
 * @param buff 接收到的数据缓冲区
 * @note 处理OTA升级协议的各种命令（VERSION, UPVERCHECK, UPINFO, UPDATA等）
 */
void upgrade_fun(uint8_t *buff)
{
	uint16_t data_crc16 = 0;
	uint32_t TempValue = 0;
	uint8_t send_buff[272] = {0};
	uint8_t inx = 0;
	send_buff[0] = 0X5F;
	send_buff[1] = 0XF5;
	send_buff[3] = 0X02;
	switch(buff[4])
	{
		case VERSION:    //查询版本号
			inx = 4;
			gb_para.run_para.soft_version = 0x26020117;
			send_buff[inx++] = 0X80 + VERSION;
			send_buff[inx++] = gb_para.run_para.soft_version >> 24 & 0XFF;
			send_buff[inx++] = gb_para.run_para.soft_version >> 16 & 0XFF;
			send_buff[inx++] = gb_para.run_para.soft_version >> 8 & 0XFF;
			send_buff[inx++] = gb_para.run_para.soft_version >> 0 & 0XFF;
			send_buff[2] = inx - 4;
			data_crc16 = crc16ForModbus(send_buff,inx);
			send_buff[inx++] = data_crc16 >> 8 & 0XFF;
			send_buff[inx++] = data_crc16 >> 0 & 0XFF;
			send_buff[inx++] = 0XFA;
			Uart0DMASendFunction(send_buff,inx);
		break;
		case UPVERCHECK://升级版本号校验：高3字节相同
			TempValue = (buff[5] << 24 & 0XFF000000) + (buff[6] << 16 & 0XFF0000) + (buff[7] << 8 & 0XFF00) + (buff[8] << 0 & 0XFF);
			if((gb_para.run_para.soft_version & 0XFFFFFF00) ==(TempValue & 0XFFFFFF00))
			{
				inx = 4;
				send_buff[inx++] = 0X80 + UPVERCHECK;
				send_buff[inx++] = TempValue >> 24 & 0XFF;
				send_buff[inx++] = TempValue >> 16 & 0XFF;
				send_buff[inx++] = TempValue >> 8 & 0XFF;
				send_buff[inx++] = TempValue >> 0 & 0XFF;
				gb_para.ug_para.upver = TempValue;
				send_buff[2] = inx - 4;
				data_crc16 = crc16ForModbus(send_buff,inx);
				send_buff[inx++] = data_crc16 >> 8 & 0XFF;
				send_buff[inx++] = data_crc16 >> 0 & 0XFF;
				send_buff[inx++] = 0XFA;
				Uart0DMASendFunction(send_buff,inx);
			}
		break;
		case UPINFO://升级信息：CRC16、bin长度、bin页数 重置内部状态，为接下来接收固件数据做准备
			gb_para.ug_para.upcrc16 = (buff[5] << 8 & 0xFF00) + (buff[6] & 0xFF);
			gb_para.ug_para.upbinlen = (buff[7] << 16 & 0xff0000) + (buff[8]<< 8 & 0xff00) + (buff[9] & 0xff);
			
			inx = 4;
			send_buff[inx++] = 0X80 + UPINFO;

			send_buff[inx++] = gb_para.ug_para.upcrc16 >> 8 & 0XFF;
			send_buff[inx++] = gb_para.ug_para.upcrc16 >> 0 & 0XFF;
		
			send_buff[inx++] = gb_para.ug_para.upbinlen >> 16 & 0XFF;
			send_buff[inx++] = gb_para.ug_para.upbinlen >> 8 & 0XFF;
			send_buff[inx++] = gb_para.ug_para.upbinlen >> 0 & 0XFF;

			send_buff[2] = inx - 4;
			data_crc16 = crc16ForModbus(send_buff,inx);
			send_buff[inx++] = data_crc16 >> 8 & 0XFF;
			send_buff[inx++] = data_crc16 >> 0 & 0XFF;
			send_buff[inx++] = 0XFA;
			Uart0DMASendFunction(send_buff,inx);
	
		save_page_num = gb_para.ug_para.upbinlen / FMC_PAGE_SIZE;
		save_bytes_num = gb_para.ug_para.upbinlen % FMC_PAGE_SIZE;
		gb_para.ug_para.upsequence  = 0;
		Wb_count = 0;
		ug_index =0;
		Full_page_count = 0;
		//printf("gb_para.ug_para.upbinlen = %d",gb_para.ug_para.upbinlen);
		gb_para.ug_para.upsucces = 0;
		gb_para.ug_para.upsequence_last = 0;
		break;
		case UPDATA:
		printf(" UPDATA %d %d\r\n",((buff[5] << 8 & 0xff00) + (buff[6] & 0xff)),gb_para.ug_para.upsequence);
		if( gb_para.ug_para.upsequence == ((buff[5] << 8 & 0xff00) + (buff[6] & 0xff)))
			{
				
				if(Wb_count > save_page_num *FMC_PAGE_SIZE)   //缓冲区存不满
				{
					//printf("uppara.ulDataLength = %08X  Wb_count %08X   \r\n",gb_para.ug_para.upbinlen,Wb_count);
					
					for(int i = 0;i < 240;i++ )
					{
						FlashWriteBuff[ug_index++] = buff[7 + i];
						Wb_count++;
						if(gb_para.ug_para.upbinlen == Wb_count) 
						{
							fmc_write_data(FMC_SAVE_ADDR + FMC_PAGE_SIZE*Full_page_count,(uint8_t *)FlashWriteBuff,ug_index * 4);
							memset(FlashWriteBuff,0,FMC_PAGE_SIZE);
							ug_index = 0;
							break;
						}
					}
				}
				else    //缓冲区可以存满
				{
					for(int i = 0;i < 240;i++ )
					{
						FlashWriteBuff[ug_index++] = buff[7 + i];
						//printf("uppara.ulDataLength1111 = %08X  Wb_count %08X   \r\n",gb_para.ug_para.upbinlen,Wb_count);
						Wb_count++;
						if(ug_index == FMC_PAGE_SIZE)   //缓冲区满写进flash
						{
							fmc_write_data(FMC_SAVE_ADDR + FMC_PAGE_SIZE*Full_page_count,(uint8_t *)FlashWriteBuff,FMC_PAGE_SIZE);
							Full_page_count ++;
							//printf("recv begin: \r\n");
							//hexlog_printf(FlashWriteBuff,FMC_PAGE_SIZE);
							//printf("recv end \r\n");
							memset(FlashWriteBuff,0,FMC_PAGE_SIZE);
							ug_index = 0;
						}
					}	
				}
				
				
				inx = 4;
				send_buff[inx++] = 0X80 + UPDATA;
				for(int i = 0;i < buff[2] -1 ;i++)
				{
					send_buff[inx++] = buff[i + 5];
				}
				send_buff[2] = inx - 4;
				data_crc16 = crc16ForModbus(send_buff,inx);
				//printf("crc = %04X\r\n",data_crc16);
				send_buff[inx++] = data_crc16 >> 8 & 0XFF;
				send_buff[inx++] = data_crc16 >> 0 & 0XFF;
				send_buff[inx++] = 0XFA;
				Uart0DMASendFunction(send_buff,inx);
			
			gb_para.ug_para.upsequence_last = gb_para.ug_para.upsequence;
			gb_para.ug_para.upsequence = ((buff[5] << 8 & 0xff00) + (buff[6] & 0xff)) + 1;
		}
		else if(gb_para.ug_para.upsequence_last == ((buff[5] << 8 & 0xff00) + (buff[6] & 0xff)))
			{
				inx = 4;
				send_buff[inx++] = 0X80 + UPDATA;
				for(int i = 0;i < buff[2] -1 ;i++)
				{
					send_buff[inx++] = buff[i + 5];
				}
				send_buff[2] = inx - 4;
				data_crc16 = crc16ForModbus(send_buff,inx);
				//printf("crc = %04X\r\n",data_crc16);
				send_buff[inx++] = data_crc16 >> 8 & 0XFF;
				send_buff[inx++] = data_crc16 >> 0 & 0XFF;
				send_buff[inx++] = 0XFA;
				Uart0DMASendFunction(send_buff,inx);
			}
		break;
		case UPRESULT:
			gb_para.ug_para.mcucrc16= crc16ForModbus((uint8_t *)FMC_SAVE_ADDR,gb_para.ug_para.upbinlen);
			//printf("mcucrc16 2= %04X - %04X\r\n,upbinlen = %d\r\n",gb_para.ug_para.mcucrc16,gb_para.ug_para.upcrc16,gb_para.ug_para.upbinlen);
			if(gb_para.ug_para.upcrc16 == gb_para.ug_para.mcucrc16)
			{
				inx = 4;
				send_buff[inx++] = 0X80 + UPRESULT;
				send_buff[inx++] = gb_para.ug_para.mcucrc16 >> 8 & 0XFF;
				send_buff[inx++] = gb_para.ug_para.mcucrc16 >> 0 & 0XFF;
				send_buff[2] = inx - 4;
				data_crc16 = crc16ForModbus(send_buff,inx);
				send_buff[inx++] = data_crc16 >> 8 & 0XFF;
				send_buff[inx++] = data_crc16 >> 0 & 0XFF;
				send_buff[inx++] = 0XFA;
				Uart0DMASendFunction(send_buff,inx);
				
				printf("crc32_value success\r\n");
			}
		break;
		case UPAPPJUMP:
		{
			gb_para.ug_para.mcucrc16= crc16ForModbus((uint8_t *)FMC_SAVE_ADDR,gb_para.ug_para.upbinlen);
			if(gb_para.ug_para.upcrc16 == gb_para.ug_para.mcucrc16)
			{
				gb_para.ug_para.upcrc16 = 0x0;
				//printf("flash_savepara\r\n");
				if(flash_savepara() < 0)
				{
					printf("Upgrade failed, please upgrade again\r\n");
				}
			}
//			Uppara_flash flashread = {0};
//			flash_opt_read(FMC_UPDATE_ADDR,sizeof(Uppara_flash),(uint8_t *)&flashread);
//			if(flashread.Boot_Progress == BOOT_TOAPP)
//			{
				gb_para.ug_para.mcuver = gb_para.run_para.soft_version;
				inx = 4;
				send_buff[inx++] = 0X80 + UPAPPJUMP;
				send_buff[inx++] = gb_para.run_para.soft_version >> 24 & 0XFF;
				send_buff[inx++] = gb_para.run_para.soft_version >> 16 & 0XFF;
				send_buff[inx++] = gb_para.run_para.soft_version >> 8 & 0XFF;
				send_buff[inx++] = gb_para.run_para.soft_version >> 0 & 0XFF;
				send_buff[2] = inx - 4;
				data_crc16 = crc16ForModbus(send_buff,inx);
				send_buff[inx++] = data_crc16 >> 8 & 0XFF;
				send_buff[inx++] = data_crc16 >> 0 & 0XFF;
				send_buff[inx++] = 0XFA;
				Uart0DMASendFunction(send_buff,inx);
				
//			}
		}
		break;
		case UPEND:
		{
			Uppara_flash flashread = {0};
			flash_opt_read(FMC_UPDATE_ADDR,sizeof(Uppara_flash),(uint8_t *)&flashread);
			if(flashread.Boot_Progress == BOOT_TOAPP)
			{
				flashread.Boot_Progress = BOOT_END;
				fmc_write_data(FMC_UPDATE_ADDR,(uint8_t *)&flashread,sizeof(Uppara_flash));
				gb_para.ug_para.upsucces = 1;
				gb_para.ug_para.mcuver = gb_para.run_para.soft_version;
				inx = 4;
				send_buff[inx++] = 0X80 + UPEND;
				send_buff[inx++] = gb_para.run_para.soft_version >> 24 & 0XFF;
				send_buff[inx++] = gb_para.run_para.soft_version >> 16 & 0XFF;
				send_buff[inx++] = gb_para.run_para.soft_version >> 8 & 0XFF;
				send_buff[inx++] = gb_para.run_para.soft_version >> 0 & 0XFF;
				send_buff[inx++] = gb_para.ug_para.upsucces;
				send_buff[2] = inx - 4;
				data_crc16 = crc16ForModbus(send_buff,inx);
				send_buff[inx++] = data_crc16 >> 8 & 0XFF;
				send_buff[inx++] = data_crc16 >> 0 & 0XFF;
				send_buff[inx++] = 0XFA;
				Uart0DMASendFunction(send_buff,inx);
				gb_para.ug_para.upsucces = 2;
			}
			else if(flashread.Boot_Progress == BOOT_END)
			{
				gb_para.ug_para.mcuver = gb_para.run_para.soft_version;
				inx = 4;
				send_buff[inx++] = 0X80 + UPEND;
				send_buff[inx++] = gb_para.run_para.soft_version >> 24 & 0XFF;
				send_buff[inx++] = gb_para.run_para.soft_version >> 16 & 0XFF;
				send_buff[inx++] = gb_para.run_para.soft_version >> 8 & 0XFF;
				send_buff[inx++] = gb_para.run_para.soft_version >> 0 & 0XFF;
				send_buff[inx++] = gb_para.ug_para.upsucces;
				send_buff[2] = inx - 4;
				data_crc16 = crc16ForModbus(send_buff,inx);
				send_buff[inx++] = data_crc16 >> 8 & 0XFF;
				send_buff[inx++] = data_crc16 >> 0 & 0XFF;
				send_buff[inx++] = 0XFA;
				Uart0DMASendFunction(send_buff,inx);
			}
			else
			{
				gb_para.ug_para.upsucces = 0;
				gb_para.ug_para.mcuver = gb_para.run_para.soft_version;
				inx = 4;
				send_buff[inx++] = 0X80 + UPEND;
				send_buff[inx++] = gb_para.run_para.soft_version >> 24 & 0XFF;
				send_buff[inx++] = gb_para.run_para.soft_version >> 16 & 0XFF;
				send_buff[inx++] = gb_para.run_para.soft_version >> 8 & 0XFF;
				send_buff[inx++] = gb_para.run_para.soft_version >> 0 & 0XFF;
				send_buff[inx++] = gb_para.ug_para.upsucces;
				send_buff[2] = inx - 4;
				data_crc16 = crc16ForModbus(send_buff,inx);
				send_buff[inx++] = data_crc16 >> 8 & 0XFF;
				send_buff[inx++] = data_crc16 >> 0 & 0XFF;
				send_buff[inx++] = 0XFA;
				Uart0DMASendFunction(send_buff,inx);
			}
		}
		break;
	}
}

