/******************************************************************************
    �ļ���:   CAN0.h
    �汾 :   v1.0
    ����  :   ��ŵ�Ƽ� 
    �޸����ڣ�20290608
    �Ա������ӣ�https://shop252056293.taobao.com/
******************************************************************************/
#ifndef _CAN0_H
#define _CAN0_H
#include "main.h"
/******************MCU������CAN�Ĵ�����ʽ************************************************/
#pragma pack (1)                            //ʹ�ö��뷽ʽ
typedef struct 
{
	uint32_t  res2:1;					    //����
	uint32_t  RTR:1; 					    //֡����
	uint32_t  IDE:1; 					    //֡��ʽ
	uint32_t  EFID17_EFID0:18;			    //��׼��ʶ����λ
	uint32_t  SID10_SID0:11;			    //��׼��ʶ����λ	
}_StRegMCUCANIDSeg;
#pragma pack ()                             //���ó�Ĭ�϶��뷽ʽ

/******************32λ�����и�16λ����16λ��ʽ**************************************/
#pragma pack (1)                            //ʹ�ö��뷽ʽ
typedef struct 
{
	uint16_t  RegL;					
	uint16_t  RegH;							
}_stDefin32bitCANIDMsg;
#pragma pack ()                             //���ó�Ĭ�϶��뷽ʽ

/******************����MCU��CAN�Ĵ����ṹ��****************************************/
typedef union 
{
	_StRegMCUCANIDSeg StRegMCUCANIDSeg;
	_stDefin32bitCANIDMsg stDefin32bitCANIDMsg;
	uint32_t all;
}_ustMCURegCANIDMsg;

/******************29λCAN˳���ʽ************************************************/
#pragma pack (1)                            //ʹ�ö��뷽ʽ
typedef struct 
{
	uint32_t  EFID17_EFID0:18;				//��չ��ʶ��λ
	uint32_t  SID10_SID0:11; 				//��׼��ʶ��λ
	uint32_t  res2:3;	
}_StIntCANIDSeg;
#pragma pack ()                             //���ó�Ĭ�϶��뷽ʽ

/******************��ȡ29λ˳��CANID�ṹ��****************************************/
typedef union 
{
	_StIntCANIDSeg StIntCANIDSeg;
	_stDefin32bitCANIDMsg stDefin32bitCANIDMsg;
	uint32_t all;
}_ustMCU_DfCANIDMsg;


/******************MCU������CAN�Ĵ�����ʽ************************************************/
#pragma pack (1)//ʹ�ö��뷽ʽ
typedef struct 
{
	uint32_t  res2:1;					//����
	uint32_t  FT:1; 					//֡����
	uint32_t  FF:1; 					//֡��ʽ
	uint32_t  EFID17_EFID0:18;			//��׼��ʶ����λ
	uint32_t  SID10_SID0:11;			//��׼��ʶ����λ	
}_RegMCUCANIDSeg;
#pragma pack ()//���ó�Ĭ�϶��뷽ʽ

/******************32λ�����и�16λ����16λ��ʽ**************************************/
#pragma pack (1)//ʹ�ö��뷽ʽ
typedef struct 
{
	uint16_t  RegL;					
	uint16_t  RegH;							
}Defin32bitCANIDMsg;
#pragma pack ()//���ó�Ĭ�϶��뷽ʽ

/******************����MCU��CAN�Ĵ����ṹ��****************************************/
typedef union 
{
	 _RegMCUCANIDSeg RegMCUCANIDSeg;
	Defin32bitCANIDMsg stDefin32bitCANIDMsg;
	uint32_t all;
}MCURegCANIDMsg;

/******************29λCAN˳���ʽ************************************************/
#pragma pack (1)//ʹ�ö��뷽ʽ
typedef struct 
{
	uint32_t  EFID17_EFID0:18;				//��չ��ʶ��λ
	uint32_t  SID10_SID0:11; 				//��׼��ʶ��λ
	uint32_t  res2:3;	
}_IntCANIDSeg;
#pragma pack ()//���ó�Ĭ�϶��뷽ʽ

/******************��ȡ29λ˳��CANID�ṹ��****************************************/
typedef union 
{
	 _IntCANIDSeg IntCANIDSeg;
	Defin32bitCANIDMsg stDefin32bitCANIDMsg;
	uint32_t all;
}MCUINtCANIDMsg;

extern void can0_gpio_config(void);
extern void can0_config(const CommConfig_t* cfg);
extern void can0_set_fd_flag(uint8_t flag);
extern uint8_t can0_get_fd_flag(void);
#endif
