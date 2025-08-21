/*************************************************************************
**		Include Files																											**
*************************************************************************/
#include <rthw.h>
#include <string.h>
#include <stdlib.h>
#include "drv_bkpsram.h"
#include "app_log.h"
#include "crc.h"
#include "UserApp_Include.h"

/*************************************************************************
**		Definition,Const																									**
*************************************************************************/

/****************************************************************************
    Variables
****************************************************************************/
static DWORD 						WorkingElement[NUM_ID]  = {0,0};
static SetTimerTypeDef 	SaveFlashTimer;
static BYTE							BackRam[64];
static bool             ResetWorkHours = false;

/*************************************************************************
**		Function																													**
*************************************************************************/
void WorkHourInit(void);
void WorkHourProcess(void);
DWORD GetWorkHourCounterTime(tId Id);
void RstWorkHourRunHours(bool value);
void SaveDamperCount(tId Id, DWORD Cnt);
DWORD ReadDamperCount(tId Id);
FLOAT ReadTotolPow(void);

/*************************************************************************
* Function Name	:	WorkHourInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void WorkHourInit(void)
{
	WORD i,crc,crc1;
	
	app_bkpsram_works_info_read(BackRam, 0, sizeof(BackRam));
		
	crc1 = ((WORD)BackRam[62]<<8) + BackRam[63];
	crc = CRC16_A001(BackRam, 62, 0xFFFF);
	
	if(crc != crc1)
	{
		app_system_info_read(SYS_WORKS, BackRam, sizeof(BackRam));
		crc1 = ((WORD)BackRam[62]<<8) + BackRam[63];
		crc = CRC16_A001(BackRam, 62, 0xFFFF);
		if(crc1 == crc)
		{
			app_bkpsram_works_info_write(BackRam,0, 64);
		}
		else
		{
			for(i = 0; i< 62;i++)
			{
				BackRam[i] = 0;
			}
			crc = CRC16_A001(BackRam, 62, 0xFFFF);
			BackRam[62] = (crc & 0xFF00) >> 8;
			BackRam[63] = (crc & 0x00FF);
			app_bkpsram_works_info_write(BackRam,0, 64);
		}
	}
	
	WorkingElement[RH_EFM] = ((DWORD)BackRam[0]<<24) + ((DWORD)BackRam[1]<<16) + ((DWORD)BackRam[2]<<8) + BackRam[3];
	WorkingElement[RH_EMG_INV] = ((DWORD)BackRam[4]<<24) + ((DWORD)BackRam[5]<<16) + ((DWORD)BackRam[6]<<8) + BackRam[7];
	WorkingElement[RH_CFM1] = ((DWORD)BackRam[8]<<24) + ((DWORD)BackRam[9]<<16) + ((DWORD)BackRam[10]<<8) + BackRam[11];
	WorkingElement[RH_CM1] = ((DWORD)BackRam[12]<<24) + ((DWORD)BackRam[13]<<16) + ((DWORD)BackRam[14]<<8) + BackRam[15];
	WorkingElement[RH_CM2] = ((DWORD)BackRam[16]<<24) + ((DWORD)BackRam[17]<<16) + ((DWORD)BackRam[18]<<8) + BackRam[19];
	WorkingElement[FAT_DAM] = ((DWORD)BackRam[20]<<24) + ((DWORD)BackRam[21]<<16) + ((DWORD)BackRam[22]<<8) + BackRam[23];
	WorkingElement[RAT_DAM] = ((DWORD)BackRam[24]<<24) + ((DWORD)BackRam[25]<<16) + ((DWORD)BackRam[26]<<8) + BackRam[27];
	WorkingElement[EXA_DAM] = ((DWORD)BackRam[28]<<24) + ((DWORD)BackRam[29]<<16) + ((DWORD)BackRam[30]<<8) + BackRam[31];	
	SetTimeout(&SaveFlashTimer,3600000);
	
}

/*************************************************************************
* Function Name	:	WorkHourProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void WorkHourProcess(void)
{
	WORD crc;
	BYTE i = 0;
	//static bool prev_sta[3][2];
	
	if(ResetWorkHours)
	{
		ResetWorkHours = false;
					
		WorkingElement[RH_EFM] = 0;
		WorkingElement[RH_EMG_INV] = 0;
		WorkingElement[RH_CFM1] = 0;
		WorkingElement[RH_CM1] = 0;
		WorkingElement[RH_CM2] = 0;
		WorkingElement[FAT_DAM] = 0;
		WorkingElement[RAT_DAM] = 0;
		WorkingElement[EXA_DAM] = 0;
	}
	
	if(GetDigitalInput(DI_EFM_MAIN_FBK))
	{
		WorkingElement[RH_EFM]++; 

	}
	if(GetDigitalInput(DI_INV_FBK))
	{
		WorkingElement[RH_EMG_INV]++; 
	}

	if(GetDigitalInput(DI_CFM_FBK))
	{
		WorkingElement[RH_CFM1]++; 
	}	
	if(GetDigitalInput(DI_CM1_FBK))
	{
		WorkingElement[RH_CM1]++; 
	}
	if(GetDigitalInput(DI_CM2_FBK))
	{
		WorkingElement[RH_CM2]++; 
	}
	
	BackRam[i++] = ((WorkingElement[RH_EFM] / 0x01000000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_EFM] / 0x00010000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_EFM] / 0x00000100) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_EFM] / 0x00000001) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_EMG_INV] / 0x01000000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_EMG_INV] / 0x00010000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_EMG_INV] / 0x00000100) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_EMG_INV] / 0x00000001) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_CFM1] / 0x01000000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_CFM1] / 0x00010000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_CFM1] / 0x00000100) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_CFM1] / 0x00000001) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_CM1] / 0x01000000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_CM1] / 0x00010000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_CM1] / 0x00000100) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_CM1] / 0x00000001) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_CM2] / 0x01000000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_CM2] / 0x00010000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_CM2] / 0x00000100) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RH_CM2] / 0x00000001) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[FAT_DAM] / 0x01000000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[FAT_DAM] / 0x00010000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[FAT_DAM] / 0x00000100) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[FAT_DAM] / 0x00000001) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RAT_DAM] / 0x01000000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RAT_DAM] / 0x00010000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RAT_DAM] / 0x00000100) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[RAT_DAM] / 0x00000001) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[EXA_DAM] / 0x01000000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[EXA_DAM] / 0x00010000) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[EXA_DAM] / 0x00000100) & 0x000000FF);
	BackRam[i++] = ((WorkingElement[EXA_DAM] / 0x00000001) & 0x000000FF);
	
	crc = CRC16_A001(BackRam, 62, 0xFFFF);
	BackRam[62] = (crc & 0xFF00) >> 8;
	BackRam[63] = (crc & 0x00FF);
	app_bkpsram_works_info_write(BackRam,0, sizeof(BackRam));
	
	if(Expired(&SaveFlashTimer))
	{
		app_system_info_write(SYS_WORKS, BackRam, sizeof(BackRam));
			
		SetTimeout(&SaveFlashTimer,3600000);
	}
}

/*************************************************************************
* Function Name	:	GetWorkHourCounterTime
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
DWORD GetWorkHourCounterTime(tId Id)
{
	return WorkingElement[Id];
	
}

/*************************************************************************
* Function Name	:	RstWorkHourRunHours
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void RstWorkHourRunHours(bool value)
{
	ResetWorkHours = value;
}


/*************************************************************************
* Function Name	:	SaveDamperCount
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void SaveDamperCount(tId Id, DWORD Cnt)
{
	WorkingElement[Id] = Cnt;
}

/*************************************************************************
* Function Name	:	ReadDamperCount
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
DWORD ReadDamperCount(tId Id)
{
	DWORD aux_U32;
	
	aux_U32 = WorkingElement[Id];
	
	return aux_U32;
}

/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
