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
#define SWAP16(a)  (((WORD)((a) & 0x00ff) << 8) | ((WORD)((a) & 0xff00) >> 8))

/****************************************************************************
    Variables
****************************************************************************/
static WORD	 Ecfan1_Reg[ECFAN_RD_NUM]		= {0};
static WORD	 Ecfan2_Reg[ECFAN_RD_NUM]		= {0};


static WORD	 ECFAN1_Weg[ECFAN_WR_NUM]		= {0};
static WORD	 ECFAN2_Weg[ECFAN_WR_NUM]		= {0};

static WORD	 ECFAN1_Cmd = 0;
static WORD	 ECFAN2_Cmd = 0;
/*************************************************************************
**		Function																													**
*************************************************************************/
FLOAT MbmMapGetECfanInfo(BYTE Id,tMBMFanInvInfTyp Info);
WORD MbmMapLogGetECfanInfo(tMBMEcInfLogTyp Info);
WORD* MbmMapGetEcfanCmdPoint(tMBID ID);
void MbmMapUpdateData(void);
bool MMbmMapReg(WORD ID, WORD Addr, BYTE Num, BYTE *pBuf);

/****************************************************************************
    Internal Functions
****************************************************************************/

/*************************************************************************
* Function Name	:	MbmMapUpdateData
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void MbmMapUpdateData(void)
{
	EvaporatorGetInvCmd(SFM1,&ECFAN1_Weg[0], &ECFAN1_Cmd);
	EvaporatorGetInvCmd(SFM2,&ECFAN2_Weg[0], &ECFAN2_Cmd);
		
//	ECFAN1_Weg[0]*=100;
//	ECFAN2_Weg[0]*=100;

}

/*************************************************************************
* Function Name	:	MbmMapGetECfanInfo
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
FLOAT MbmMapGetECfanInfo(BYTE Id,tMBMFanInvInfTyp Info)
{
	WORD  *pReg = NULL;

	if(EFM1_INV==Id)
	{
		pReg = Ecfan1_Reg;
	}
	else if(EFM2_INV==Id)

	{
		pReg = Ecfan2_Reg;
	}
	if(pReg==NULL)	return 0;

	switch(Info)
	{
		case FAN_SET_FEQ:
		case FAN_OUT_FEQ:
		case AC_IN_FEQ:
			return  (*(pReg+Info))*0.01f;

		case INV_ALM1:
		case INV_ALM2:
			return  (*(pReg+Info));

		default:
			return  (*(pReg+Info))*0.1f;
	}
}

/*************************************************************************
* Function Name	:	MbmMapLogGetECfanInfo
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
WORD MbmMapLogGetECfanInfo(tMBMEcInfLogTyp Info)
{
	switch(Info)
	{
		case ECfan1_STATUS1:
			return  (Ecfan1_Reg[0]);
		case ECfan1_STATUS2:
			return (Ecfan1_Reg[1]);
		case ECfan1_ALARM1:
			return (Ecfan1_Reg[2]);
		case ECfan1_ALARM2:
			return (Ecfan1_Reg[3]);
		case ECfan1_MODE:
			return (Ecfan1_Reg[4]);
		case ECfan1_FEQ:
			return (Ecfan1_Reg[5]);
		case ECfan1_NTC:
			return (Ecfan1_Reg[6]);
		case ECfan1_VOLT:
			return (Ecfan1_Reg[7]);
		case ECfan1_U:
			return (Ecfan1_Reg[8]);
		case ECfan1_V:
			return (Ecfan1_Reg[9]);
		case ECfan1_W:
			return (Ecfan1_Reg[10]);
		case ECfan1_X:
			return (Ecfan1_Reg[11]);
		case ECfan1_Y:
			return (Ecfan1_Reg[12]);
		case ECfan1_Z:
			return (Ecfan1_Reg[13]);
		case ECfan1_SUM:
			return (Ecfan1_Reg[14]);
		case ECfan1_TIME_H:
			return (Ecfan1_Reg[15]);
		case ECfan1_TIME_L:
			return (Ecfan1_Reg[16]);
		case ECfan1_VER_H:
			return (Ecfan1_Reg[17]);
		case ECfan1_VER_L:
			return (Ecfan1_Reg[18]);
		case ECfan2_STATUS1:
			return (Ecfan2_Reg[0]);
		case ECfan2_STATUS2:
			return (Ecfan2_Reg[1]);
		case ECfan2_ALARM1:
			return (Ecfan2_Reg[2]);
		case ECfan2_ALARM2:
			return (Ecfan2_Reg[3]);
		case ECfan2_MODE:
			return (Ecfan2_Reg[4]);
		case ECfan2_FEQ:
			return (Ecfan2_Reg[5]);
		case ECfan2_NTC:
			return (Ecfan2_Reg[6]);
		case ECfan2_VOLT:
			return (Ecfan2_Reg[7]);
		case ECfan2_U:
			return (Ecfan2_Reg[8]);
		case ECfan2_V:
			return (Ecfan2_Reg[9]);
		case ECfan2_W:
			return (Ecfan2_Reg[10]);
		case ECfan2_X:
			return (Ecfan2_Reg[11]);
		case ECfan2_Y:
			return (Ecfan2_Reg[12]);
		case ECfan2_Z:
			return (Ecfan2_Reg[13]);
		case ECfan2_SUM:
			return (Ecfan2_Reg[14]);
		case ECfan2_TIME_H:
			return (Ecfan2_Reg[15]);
		case ECfan2_TIME_L:
			return (Ecfan2_Reg[16]);
		case ECfan2_VER_H:
			return (Ecfan2_Reg[17]);
		case ECfan2_VER_L:
			return (Ecfan2_Reg[18]);

		default:
			return 0.0f;
	}
}


/*************************************************************************
* Function Name	:	MbmMapGetEcfanCmdPoint
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
WORD* MbmMapGetEcfanCmdPoint(tMBID ID)
{
	WORD* res;
	
	switch (ID)
	{
		default:
		case EFM1_INV:
			res = &ECFAN1_Weg[0];
			break;
		case EFM2_INV:
			res = &ECFAN2_Weg[0];
			break;	
	}
	return res;
}

/*************************************************************************
* Function Name	:	MMbmMapReg
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool MMbmMapReg(WORD ID, WORD Addr, BYTE Num, BYTE *pBuf)
{
	bool result = true;
	BYTE i = 0;
	switch (ID)
	{
		case ECFAN1_ID:
			if((Addr<=(ECFAN_RD_STA_ADDR+ECFAN_RD_NUM)) && ((Addr+Num) <=(ECFAN_RD_NUM+ECFAN_RD_STA_ADDR)))
			{
				for(i=0; i<Num; i++)
				{
					Ecfan1_Reg[i+(Addr-ECFAN_RD_STA_ADDR)] =  pBuf[i*2]*0x0100 + pBuf[i*2+1];
				}
			}
			else
			{
				result = false;
			}
			break;
		case ECFAN2_ID:
			if((Addr<=(ECFAN_RD_STA_ADDR+ECFAN_RD_NUM)) && ((Addr+Num) <=(ECFAN_RD_NUM+ECFAN_RD_STA_ADDR)))
			{
				for(i=0; i<Num; i++)
				{
					Ecfan2_Reg[i+(Addr-ECFAN_RD_STA_ADDR)] =  pBuf[i*2]*0x0100 + pBuf[i*2+1];
				}
			}
			else
			{
				result = false;
			}
			break;

		default:
			break;	
	}
	return (result);
}

/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/


