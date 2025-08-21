/*************************************************************************
**		Include Files																											**
*************************************************************************/
#include <rthw.h>
#include <string.h>
#include <stdlib.h>
#include "UserApp_Include.h"

/*************************************************************************
**		Definition,Const																									**
*************************************************************************/
#define MAX_MESSAGE_LEN     (MSG_HEADER_SIZE + MAX_INFO_SIZE + MSG_FOOTER_SIZE)
#define MSG_HEADER_SIZE     (2)
#define MSG_FOOTER_SIZE     (2)
#define MAX_INFO_SIZE       (250)

#define MAX_RD_MUM    (2)
#define MAX_WR_MUM    (2)
#define MAX_CUR_MUM    (2)//(6)

const unsigned char auchCRCHi[] =
{
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
    0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1,
    0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1,
    0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40,
    0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1,
    0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40,
    0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
    0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40,
    0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1,
    0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40
} ;
const unsigned char auchCRCLo[] =
{
    0x00, 0xC0, 0xC1, 0x01, 0xC3, 0x03, 0x02, 0xC2, 0xC6, 0x06,
    0x07, 0xC7, 0x05, 0xC5, 0xC4, 0x04, 0xCC, 0x0C, 0x0D, 0xCD,
    0x0F, 0xCF, 0xCE, 0x0E, 0x0A, 0xCA, 0xCB, 0x0B, 0xC9, 0x09,
    0x08, 0xC8, 0xD8, 0x18, 0x19, 0xD9, 0x1B, 0xDB, 0xDA, 0x1A,
    0x1E, 0xDE, 0xDF, 0x1F, 0xDD, 0x1D, 0x1C, 0xDC, 0x14, 0xD4,
    0xD5, 0x15, 0xD7, 0x17, 0x16, 0xD6, 0xD2, 0x12, 0x13, 0xD3,
    0x11, 0xD1, 0xD0, 0x10, 0xF0, 0x30, 0x31, 0xF1, 0x33, 0xF3,
    0xF2, 0x32, 0x36, 0xF6, 0xF7, 0x37, 0xF5, 0x35, 0x34, 0xF4,
    0x3C, 0xFC, 0xFD, 0x3D, 0xFF, 0x3F, 0x3E, 0xFE, 0xFA, 0x3A,
    0x3B, 0xFB, 0x39, 0xF9, 0xF8, 0x38, 0x28, 0xE8, 0xE9, 0x29,
    0xEB, 0x2B, 0x2A, 0xEA, 0xEE, 0x2E, 0x2F, 0xEF, 0x2D, 0xED,
    0xEC, 0x2C, 0xE4, 0x24, 0x25, 0xE5, 0x27, 0xE7, 0xE6, 0x26,
    0x22, 0xE2, 0xE3, 0x23, 0xE1, 0x21, 0x20, 0xE0, 0xA0, 0x60,
    0x61, 0xA1, 0x63, 0xA3, 0xA2, 0x62, 0x66, 0xA6, 0xA7, 0x67,
    0xA5, 0x65, 0x64, 0xA4, 0x6C, 0xAC, 0xAD, 0x6D, 0xAF, 0x6F,
    0x6E, 0xAE, 0xAA, 0x6A, 0x6B, 0xAB, 0x69, 0xA9, 0xA8, 0x68,
    0x78, 0xB8, 0xB9, 0x79, 0xBB, 0x7B, 0x7A, 0xBA, 0xBE, 0x7E,
    0x7F, 0xBF, 0x7D, 0xBD, 0xBC, 0x7C, 0xB4, 0x74, 0x75, 0xB5,
    0x77, 0xB7, 0xB6, 0x76, 0x72, 0xB2, 0xB3, 0x73, 0xB1, 0x71,
    0x70, 0xB0, 0x50, 0x90, 0x91, 0x51, 0x93, 0x53, 0x52, 0x92,
    0x96, 0x56, 0x57, 0x97, 0x55, 0x95, 0x94, 0x54, 0x9C, 0x5C,
    0x5D, 0x9D, 0x5F, 0x9F, 0x9E, 0x5E, 0x5A, 0x9A, 0x9B, 0x5B,
    0x99, 0x59, 0x58, 0x98, 0x88, 0x48, 0x49, 0x89, 0x4B, 0x8B,
    0x8A, 0x4A, 0x4E, 0x8E, 0x8F, 0x4F, 0x8D, 0x4D, 0x4C, 0x8C,
    0x44, 0x84, 0x85, 0x45, 0x87, 0x47, 0x46, 0x86, 0x82, 0x42,
    0x43, 0x83, 0x41, 0x81, 0x80, 0x40
};

/****************************************************************************
    Variables
****************************************************************************/

static BYTE 							Senddata[25];
static BYTE								CommuTick[NUM_DEV] = {0};
static BYTE 							RtcSetCnt[2] = {0,0};
static bool								TimeSet[2] = {false,false};
static bool								CommuErr[NUM_DEV] = {false}; 
static bool								CommuOk[NUM_DEV] = {false}; 
static BYTE								CommuCheckTime[NUM_DEV] = {60,60};
//CRITICAL_SECTION				CritSect;                   ///< critical section to assure data integrity
static WORD								RxDataLen = 0;
static int								TxDataLen = 0;
static BYTE 							Step = 0;
static BYTE 							MaxStep = 0;
static BYTE								MbmNoActive = 0;

/*************************************************************************
**		Function																													**
*************************************************************************/
void MbmModbusInit(void);
void MbmProcess_200ms(void);
void MbmCommuTimeManagement(void);
bool IsMBM_Flt(tMBID ID);
bool IsMBM_INVFlt(UCHAR id);
bool IsMBM_Comuok(tMBID ID);
bool IsMBM_NoACD(void);
bool MbmMsgReader(uint8_t *MsgIn, int sizeIn);
bool MbmMsgWriter(uint8_t *MsgOut, int* sizeOut);
BYTE MbmGetNoActiveStatus(void);
/****************************************************************************
    Internal Functions
****************************************************************************/
static void ReadDataFromEcfan(tMBID element);
static void WriteDataToEcfan(tMBID element,WORD* value);
static WORD Calculate_CRC16(BYTE *buffer, WORD len);
static void MbmLoadParameters(void);
static void SyncToEfmInv(tMBID element);

/*************************************************************************
* Function Name	:	MbmModbusInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void MbmModbusInit(void)
{
	for(int i =0;i< NUM_DEV;i++)
	{
		CommuTick[i] = 0;
		CommuErr[i] = false;
	}
	
	Step = 0;
	MbmNoActive = 0;
	MbmLoadParameters();
}

/*************************************************************************
* Function Name	:	MbmProcess_200ms
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void MbmProcess_200ms(void)
{
	fromInfo *fromInfoMvb = NULL;
	
	fromInfoMvb = GetMVBInformation();

	MbmLoadParameters();

	switch(Step)
	{
		case 0:
 			ReadDataFromEcfan(EFM1_INV);
			break;
		case 1:
 			ReadDataFromEcfan(EFM2_INV);
			break;
		case 2:
			WriteDataToEcfan(EFM1_INV, MbmMapGetEcfanCmdPoint(EFM1_INV));
			break;
		case 3:
			WriteDataToEcfan(EFM2_INV, MbmMapGetEcfanCmdPoint(EFM2_INV));
			break;
		case 4:
			SyncToEfmInv(EFM1_INV);
			if(RtcSetCnt[0]<150)
			{
				RtcSetCnt[0]++;
			}		
			else
			{
				TimeSet[0] = true;
			}
			break;	
			
		case 5:
			SyncToEfmInv(EFM2_INV);
			if(RtcSetCnt[1]<150)
			{
				RtcSetCnt[1]++;
			}		
			else
			{
				TimeSet[1] = true;
			}
			break;			
		default:
			break;	
		
	}
		

	Step++;
	if(fromInfoMvb->VCU_CusDateYear && fromInfoMvb->VCU_CusDateMonth &&fromInfoMvb->VCU_CusDateDay)
	{
		if(TimeSet[0] && TimeSet[1])
		{
			MaxStep = (MAX_RD_MUM + MAX_WR_MUM );
		}
		else
		{
			MaxStep = (MAX_RD_MUM + MAX_WR_MUM + 2);
		}
	}
	else
	{
		MaxStep = (MAX_RD_MUM + MAX_WR_MUM );
	}	
	if(Step >= MaxStep)
	{
		Step = 0;
	}
	
}
/*************************************************************************
* Function Name	:	MbmCommuTimeManagement
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void MbmCommuTimeManagement(void)
{
	BYTE id;
	
	for(id = 0; id < NUM_DEV; id++)
	{
		if(CommuTick[id] < 250)
		{
			CommuTick[id]++;
		}
		if(CommuTick[id] > CommuCheckTime[id]) // N s
		{
			CommuErr[id] = true;
		}
		else
		{
			CommuErr[id] = false;
		}	
	}
		

	
	if(MbmGetNoActiveStatus())
	{
		for(int i =0;i< NUM_DEV;i++)
		{
			CommuTick[i] = 0;
			CommuErr[i] = false;
		}	
	}

}

/*************************************************************************
* Function Name	:	IsMBM_Flt
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool IsMBM_Flt(tMBID ID)
{
#if NDEBUG	
	return (CommuErr[ID]);
#else
	return (false);
#endif
}

bool IsMBM_INVFlt(UCHAR id)
{
	return (false);
}

void SetMBM_Flt(tMBID ID,bool val)
{
	if(ID > NUM_DEV)
		return;
	
	CommuErr[ID] = val;
}
/*************************************************************************
* Function Name	:	IsMBM_Comuok
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool IsMBM_Comuok(tMBID ID)
{
	return (CommuOk[ID]);

}
/*************************************************************************
* Function Name	:	IsMBM_NoACD
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool IsMBM_NoACD(void)
{
	return (false);
}


/*************************************************************************
* Function Name	:	MbmMsgReader
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool MbmMsgReader(uint8_t *MsgIn, int sizeIn)
{
	WORD CrcValue = 0;
	WORD CrcValue_Cal = 0;
	BYTE TargetDeviceAddr;

	bool res = true;
	
	RxDataLen = (WORD)sizeIn;	
//	EnterCriticalSection(&CritSect);
	
	if(RxDataLen > 4)
	{
		if((RxDataLen < (MSG_HEADER_SIZE + MSG_FOOTER_SIZE)) || (RxDataLen > MAX_MESSAGE_LEN))
		{
			res = false;
		}
		else
		{
			CrcValue_Cal = Calculate_CRC16(&MsgIn[0],RxDataLen-2);
			CrcValue = MsgIn[RxDataLen-2]*0x0100 + MsgIn[RxDataLen-1];
			if(CrcValue_Cal != CrcValue)
			{
				res = false;
			}
		}

		if(res)        // Valid CRC and length
		{
			TargetDeviceAddr = MsgIn[0];
			
			switch(TargetDeviceAddr)
			{
				case ECFAN1_ID:
					if(MsgIn[1] == 0x03)
					{
						MMbmMapReg(ECFAN1_ID,ECFAN_RD_STA_ADDR,ECFAN_RD_NUM, &MsgIn[3]);
					}
					else if((MsgIn[1] == 0x06)||(MsgIn[1] == 0x10))
					{
					
					}
					CommuTick[EFM1_INV] = 0;
					CommuOk[EFM1_INV] = true;
					break;
				case ECFAN2_ID:
					if(MsgIn[1] == 0x03)
					{
						MMbmMapReg(ECFAN2_ID,ECFAN_RD_STA_ADDR,ECFAN_RD_NUM, &MsgIn[3]);
					}
					else if((MsgIn[1] == 0x06)||(MsgIn[1] == 0x10))
					{
					
					}
					CommuTick[EFM2_INV] = 0;
					CommuOk[EFM2_INV] = true;
					break;

				case CUR1_ID:
					break;
				case CUR2_ID:
					break;
			}
		}
	}
	//	LeaveCriticalSection(&CritSect);
	return res;
}

/*************************************************************************
* Function Name	:	MbmMsgWriter
* Description	:	 200ms period
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool MbmMsgWriter(uint8_t *MsgOut, int* sizeOut)
{
	bool res = false;
	int i;
	
	MbmProcess_200ms();
	
	if((MsgOut != 0)&&(sizeOut != 0))
	{
		if(MbmGetNoActiveStatus())
		{
			*sizeOut = 0;
		}
		else
		{
			for(i = 0; i < TxDataLen; i++)
			{
				MsgOut[i] = Senddata[i];
			}
			*sizeOut = TxDataLen;
		}

		if(*sizeOut)
		{
			res = true;
		}
	}

	return res;
}

/*************************************************************************
* Function Name	:	MbmGetNoActiveStatus
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE MbmGetNoActiveStatus(void)
{
	return (MbmNoActive);
}


/*************************************************************************
* Function Name	:	ReadDataFromEcfan
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void ReadDataFromEcfan(tMBID element)
{
	BYTE index;
	WORD CrcValue;

	index = 0;

	switch(element)
	{
		default:
		case EFM1_INV: 
			Senddata[index++] = ECFAN1_ID;
			break;
		case EFM2_INV: 
			Senddata[index++] = ECFAN2_ID;
			break;
	}
	
	Senddata[index++] = 0x03;
	Senddata[index++] = ECFAN_RD_STA_ADDR/0x100;
	Senddata[index++] = ECFAN_RD_STA_ADDR%0x100;
	Senddata[index++] = ECFAN_RD_NUM/0x100;
	Senddata[index++] = ECFAN_RD_NUM%0x100;
	CrcValue = Calculate_CRC16(Senddata, index);
	Senddata[index++] =CrcValue/0x100;
	Senddata[index++] =CrcValue%0x100;
	
	TxDataLen = (int)index;
}



/*************************************************************************
* Function Name	:	WriteDataToEcfan
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void WriteDataToEcfan(tMBID element,WORD *value)
{
	BYTE index,i;
	WORD CrcValue;
	
	index = 0;
	switch(element)
	{
		default:
		case EFM1_INV: 
			Senddata[index++] = ECFAN1_ID;
			break;	
		case EFM2_INV: 
			Senddata[index++] = ECFAN2_ID;
			break;	
	}
	Senddata[index++] = 0x10;
	Senddata[index++] = ECFAN_WR_STA_ADDR/0x100;
	Senddata[index++] = ECFAN_WR_STA_ADDR%0x100;
	Senddata[index++] = ECFAN_WR_NUM/0x100;
	Senddata[index++] = ECFAN_WR_NUM%0x100;
	Senddata[index++] = (BYTE)(ECFAN_WR_NUM*2);	
	for(i = 0; i < ECFAN_WR_NUM; i++)
	{
		Senddata[index++] = value[i]/0x100;
		Senddata[index++] = value[i]%0x100;
	}
	CrcValue = Calculate_CRC16(Senddata, index);
	Senddata[index++] =CrcValue/0x100;
	Senddata[index++] =CrcValue%0x100;
	TxDataLen = (int)index;
	
	
}

/*************************************************************************
* Function Name	:	SyncToEfmInv
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void SyncToEfmInv(tMBID element)
{
	BYTE index;
	WORD CrcValue;
	fromInfo *pMvbIn =NULL;
	
	pMvbIn = GetMVBInformation();
	
	index = 0;
	switch(element)
	{
		default:
		case EFM1_INV: 
			Senddata[index++] = ECFAN1_ID;
			break;	
		case EFM2_INV: 
			Senddata[index++] = ECFAN2_ID;
			break;		
	}

	Senddata[index++] = 0x10;
	Senddata[index++] = FAN_INV_RTC_WR_STA_ADDR/0x100;
	Senddata[index++] = FAN_INV_RTC_WR_STA_ADDR%0x100;
	Senddata[index++] = FAN_INV_RTC_WR_NUM/0x100;
	Senddata[index++] = FAN_INV_RTC_WR_NUM%0x100;
	Senddata[index++] = (BYTE)(FAN_INV_RTC_WR_NUM*2);	
	
	Senddata[index++] = (BYTE)pMvbIn->VCU_CusDateYear;
	Senddata[index++] = (BYTE)pMvbIn->VCU_CusDateMonth;
	Senddata[index++] = (BYTE)pMvbIn->VCU_CusDateDay;
	Senddata[index++] = (BYTE)pMvbIn->VCU_CusTimeHour;
	Senddata[index++] = (BYTE)pMvbIn->VCU_CusTimeMinute;
	Senddata[index++] = (BYTE)pMvbIn->VCU_CusTimeSecond;

	CrcValue = Calculate_CRC16(Senddata, index);
	Senddata[index++] =CrcValue/0x100;
	Senddata[index++] =CrcValue%0x100;
	TxDataLen = (int)index;	
}

/*************************************************************************
* Function Name	:	Calculate_CRC16
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static WORD Calculate_CRC16(unsigned char *buffer, WORD len)
{
	unsigned char uchCRCHi = 0xFF ;
	unsigned char uchCRCLo = 0xFF ;
	WORD   uIndex, i ;
	WORD   Crc;

    i = 0 ;               
    while ( len-- ) 
    {
        uIndex = uchCRCHi ^ buffer[i++] ; 
        uchCRCHi = uchCRCLo ^ auchCRCHi[uIndex] ;
        uchCRCLo = auchCRCLo[uIndex] ;
    }
	Crc = uchCRCHi<<8 | uchCRCLo;
	return Crc;
}

/*************************************************************************
* Function Name	:	MbmLoadParameters
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void MbmLoadParameters(void)
{
	static bool ParmInited = false;

	if(ParamIsParamValueChange() || !ParmInited)
	{
		ParmInited = true;
		
		MbmNoActive = ParamGet(PRM_RS485_DISABLE);//0 = 485 not active; 1 = 485 active
		
	}	
}

//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
