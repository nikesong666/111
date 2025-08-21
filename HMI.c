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
#define HMI_Addr				(0x1)

#define T232COMM_RxMaxLen			(128)
#define T232COMM_TxMaxLen			(128)

BYTE	T232COMM_TxBuffer[T232COMM_TxMaxLen]= {0};
BYTE	T232COMM_RxBuffer[T232COMM_RxMaxLen]= {0};
DWORD T232COMM_TxLen;
DWORD T232COMM_RxLen;

/****************************************************************************
    Variables
****************************************************************************/
//DI 0x1
#define DI_STA_ADDR			(96)       
#define DI_NUM				(DI_NUMBER_OF_INPUTS) 
#define MAX_DI_ADDR			(DI_STA_ADDR + DI_NUM )   
bool	DITbl[DI_NUM] ={false};

#define COIL_STA_ADDR		(192)
#define DO_NUM				(DO_NUMBER_OF_OUTPUTS)  
#define MAX_COIL_ADDR		(COIL_STA_ADDR + DO_NUM )
bool	DOTbl[DO_NUM] ={false};

//Coil 0x0
#define FORCE_STA_ADDR		(192)
#define MAX_FORCE_ADDR		(FORCE_STA_ADDR + DO_NUM )
bool ForceEnTbl[DO_NUM] = {false};

#define CMD_STA_ADDR		(96)
#define MAX_CMD_ADDR		(COIL_STA_ADDR + DO_NUM)
bool ForceCmdTbl[DO_NUM] = {false};

#define CMD_PANEL_STX		(0)
#define MAX_CMD_PANEL		(64)
#define MAX_CMD_PANEL_ADDR	(CMD_PANEL_STX+MAX_CMD_PANEL)
bool BoolTbl[MAX_CMD_PANEL] = {false};

#define MVB_RX_STA_ADDR		(800)
#define MVB_RX_BOOL_SIZE	(16)
#define MAX_RX_MVB_ADDR		(MVB_RX_STA_ADDR + MVB_RX_BOOL_SIZE)
bool MVB_RX_Bool[MVB_RX_BOOL_SIZE] = {false};

#define MVB_TX_STA_ADDR		(896)
#define MVB_TX_BOOL_SIZE	(16)
#define MAX_TX_MVB_ADDR		(MVB_TX_STA_ADDR + MVB_TX_BOOL_SIZE)
bool MVB_TX_Bool[MVB_TX_BOOL_SIZE] = {false};


#define FAULT_STX					(352)
#define FLT_NUM						(152)
#define MAX_FAULT_ADDR		(FAULT_STX+FLT_NUM + 7)   //   360¿ªÊ¼
bool FaultTbl[MAX_FAULT_ADDR - FAULT_STX] = {false};


//0x3
#define REG_STA_ADDR		(0)
#define REG_TABLE_SIZE		(32)
#define MAX_REG_ADDR		(REG_STA_ADDR + REG_TABLE_SIZE)
CPU_INT16U  AppRegTbl[REG_TABLE_SIZE] = {0};

#define MVB_RX_REG_STA_ADDR	(39)
#define MVB_RX_REG_SIZE		(16)
#define MAX_RX_REG_MVB_ADDR	(MVB_RX_REG_STA_ADDR + MVB_RX_REG_SIZE)
CPU_INT16U MVB_RX_Reg[MVB_RX_REG_SIZE] = {0};

#define MVB_TX_REG_STA_ADDR	(95)
#define MVB_TX_REG_SIZE		(16)
#define MAX_TX_REG_MVB_ADDR	(MVB_TX_REG_STA_ADDR + MVB_TX_REG_SIZE)
CPU_INT16U MVB_TX_Reg[MVB_TX_REG_SIZE] = {0};

#define FP_START_ADDR		(5000-1)
#define FPREG_TABLE_SIZE	(150)
#define MAX_FPREG_ADDR		(FP_START_ADDR + FPREG_TABLE_SIZE*2)

typedef union 
{
	CPU_FP32   FP[FPREG_TABLE_SIZE];
	CPU_INT16U U16[FPREG_TABLE_SIZE*2];
}tAppFPRegTbl;

tAppFPRegTbl  AppFPRegTbl;


/*************************************************************************
**		Function																													**
*************************************************************************/
void HMIInit(void);
void HMIProcess(void);
BYTE Get_Bool_Tab(BYTE index);
WORD Get_Reg_Tab(BYTE index);
void Set_Bool_Tab(BYTE index, bool val);
bool GetForceDo (BYTE index);
bool GetForceCmdTbl(BYTE index);
void Process_DataFromT232(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut);
/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/
static void Updte_IO(void);
static void Updte_AI(void);
static void Updte_MVB_Info(void);
static void Updte_HVAC_Info(void);
static WORD T232COMM_getCRC16(volatile BYTE *ptr, BYTE len);
static BYTE MB01_CoilRd (DWORD coil);
static BYTE MB02_DIRd (WORD di);
static void MB_CoilWr (WORD coil, BYTE coil_val);
static WORD MB_HoldingRegRd (WORD reg);
static void MB_HoldingRegWr (WORD reg, WORD reg_val_16);
static void MB_HoldingRegWr (WORD reg, WORD reg_val_16);
static void T232_Function_ReadCoil01(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut);
static void T232_Function_ReadDICoil02(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut);
static void T232_Function_ReadHoldReg03(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut);
static void T232_Function_WriteCoil05(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut);
static void T232_Function_WriteCoil15(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut);
static void T232_Function_WriteReg06(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut);
static void T232_Function_WriteReg16(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut);


/*************************************************************************
* Function Name	:	HMIInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void HMIInit(void)
{

}
/*************************************************************************
* Function Name	:	HMIProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void HMIProcess(void)
{
	Updte_IO();
	Updte_AI();
	Updte_MVB_Info();
	Updte_HVAC_Info();
	
}

/*************************************************************************
* Function Name	:	Get_Bool_Tab
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE Get_Bool_Tab(BYTE index)
{
	return BoolTbl[index];
}

/*************************************************************************
* Function Name	:	Get_Reg_Tab
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
WORD Get_Reg_Tab(BYTE index)
{
	return AppRegTbl[index];
}

/*************************************************************************
* Function Name	:	Set_Bool_Tab
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void Set_Bool_Tab(BYTE index, bool val)
{
	BoolTbl[index] = val;
}


/*************************************************************************
* Function Name	:	GetForceDo
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetForceDo (BYTE index)
{
	return ForceEnTbl[index];
}

/*************************************************************************
* Function Name	:	GetForceCmdTbl
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetForceCmdTbl(BYTE index)
{
	return ForceCmdTbl[index];
} 

/*************************************************************************
* Function Name	:	Updte_IO
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void Updte_IO(void)
{
	WORD index;

	//update DI and DO
	for(index=0; index<DI_NUM; index++)
	{
		DITbl[index] = GetDigitalInput((tDigitalInputs)index);
	}

	for(index=0; index<DO_NUM; index++)
	{
		DOTbl[index] = GetDigitalOutput((tDigitalOutputs)index);
		if(ForceEnTbl[index]==false)
		{
			ForceCmdTbl[index] = DOTbl[index] ;
		}
	}
	
}

/*************************************************************************
* Function Name	:	Updte_AI
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void Updte_AI(void)
{
	FLOAT RetAvg;
	BYTE i = 0;
	
	bool RetAvg_Flt = GetRatValue(&RetAvg);

// Other AI Update TODO
	AppFPRegTbl.FP[i++] = GetTargetSetpoint(COACH_SALOON);
	AppFPRegTbl.FP[i++] = RetAvg;
	AppFPRegTbl.FP[i++] = SensorGetValue(SENSOR_UNIT1_LP1);
	AppFPRegTbl.FP[i++] = SensorGetValue(SENSOR_UNIT1_LP2);
	AppFPRegTbl.FP[i++] = SensorGetValue(SENSOR_UNIT2_LP1);
	AppFPRegTbl.FP[i++] = SensorGetValue(SENSOR_UNIT2_LP2);
	AppFPRegTbl.FP[i++] = SensorGetValue(SENSOR_UNIT1_HP1);
	AppFPRegTbl.FP[i++] = SensorGetValue(SENSOR_UNIT1_HP2); 
	AppFPRegTbl.FP[i++] = SensorGetValue(SENSOR_UNIT2_HP1);
	AppFPRegTbl.FP[i++] = SensorGetValue(SENSOR_UNIT2_HP2); 
	AppFPRegTbl.FP[i++] = SensorGetValue(SENSOR_UNIT1_FAT);
	AppFPRegTbl.FP[i++] = SensorGetValue(SENSOR_UNIT1_RAT);

	





}

/*************************************************************************
* Function Name	:	Updte_MVB_Info
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void Updte_MVB_Info(void)
{
	
	fromInfo *pMvbRX = NULL;
	toInfo *pMvbTX= NULL;

	pMvbRX = GetMVBInformation();
	pMvbTX = GetMVBtoInfo();

	//MVB RX Bool TODO
	if((pMvbRX->VCU_CusDateYear > 20)&&((pMvbRX->VCU_CusDateMonth >= 1)&&(pMvbRX->VCU_CusDateMonth <= 12))
		&&(pMvbRX->VCU_CusDateDay >= 1)&&(pMvbRX->VCU_CusDateDay <= 31)&&(pMvbRX->VCU_CusTimeHour <= 23)
		&&(pMvbRX->VCU_CusTimeMinute <= 59)&&(pMvbRX->VCU_CusTimeSecond <= 59))
	{
		MVB_RX_Bool[0] = 0x01;
	}
	else
	{
		MVB_RX_Bool[0] = 0x00;
	}
	MVB_RX_Bool[1] = pMvbRX->VCU_cmd_002.bits.VCU_CxCabAct1;
	MVB_RX_Bool[2] = pMvbRX->VCU_cmd_002.bits.VCU_CxCabAct4;
	MVB_RX_Bool[3] = pMvbRX->Cx_cmd_005.bits.CxPresMV;
	MVB_RX_Bool[4] = pMvbRX->Cx_cmd_005.bits.CxSIVErrNum0;
	MVB_RX_Bool[5] = pMvbRX->Cx_cmd_005.bits.CxSIVErrNum1;
	MVB_RX_Bool[6] = pMvbRX->Cx_cmd_005.bits.CxSIVErrNum2;
	MVB_RX_Bool[7] = pMvbRX->Cx_cmd_005.bits.CxCloseFDamper;
	MVB_RX_Bool[8] = pMvbRX->Cx_cmd_005.bits.CxSIVErrNum3;

	MVB_RX_Bool[9] = pMvbRX->Cx_cmd_006.bits.CxVent;
	MVB_RX_Bool[10] = pMvbRX->Cx_cmd_006.bits.CxAuto;
	MVB_RX_Bool[11] = pMvbRX->Cx_cmd_006.bits.CxStrWind;
	MVB_RX_Bool[12] = pMvbRX->Cx_cmd_006.bits.CxManualWarm;
	MVB_RX_Bool[13] = pMvbRX->Cx_cmd_006.bits.CxManualCold;
	MVB_RX_Bool[14] = pMvbRX->Cx_cmd_006.bits.CxStop;
	MVB_RX_Bool[15] = pMvbRX->Cx_cmd_006.bits.CxSIVErrNum4;

	//MVB TX Bool TODO
	MVB_TX_Bool[0] = pMvbTX->Ix_StatusE2_000.bits.IxVentMotSts11;
	MVB_TX_Bool[1] = pMvbTX->Ix_StatusE2_000.bits.IxVentMotSts12;
	MVB_TX_Bool[2] = pMvbTX->Ix_status_012.bits.IxCondMotSts11;
	MVB_TX_Bool[3] = pMvbTX->Ix_status_012.bits.IxCondMotSts12;
	MVB_TX_Bool[4] = pMvbTX->Ix_StatusE2_001.bits.IxCmpSts11;
	MVB_TX_Bool[5] = pMvbTX->Ix_StatusE2_001.bits.IxCmpSts12;
	MVB_TX_Bool[6] = pMvbTX->Ix_StatusE2_000.bits.IxVentMotSts21;
	MVB_TX_Bool[7] = pMvbTX->Ix_StatusE2_000.bits.IxVentMotSts22;
	MVB_TX_Bool[8] = pMvbTX->Ix_status_012.bits.IxCondMotSts21;
	MVB_TX_Bool[9] = pMvbTX->Ix_status_012.bits.IxCondMotSts22;
	MVB_TX_Bool[10] = pMvbTX->Ix_StatusE2_001.bits.IxCmpSts21;
	MVB_TX_Bool[11] = pMvbTX->Ix_StatusE2_001.bits.IxCmpSts22;
	
	////MVB RX Reg TODO
	MVB_RX_Reg[0] = pMvbRX->VCU_CuiTCMSAlive;
	MVB_RX_Reg[1] = pMvbRX->VCU_CusTrainSet;
	MVB_RX_Reg[2] = (CPU_INT16U)pMvbRX->VCU_CusDateYear + 2000;
	MVB_RX_Reg[3] = pMvbRX->VCU_CusDateMonth;
	MVB_RX_Reg[4] = pMvbRX->VCU_CusDateDay;
	MVB_RX_Reg[5] = pMvbRX->VCU_CusTimeHour;
	MVB_RX_Reg[6] = pMvbRX->VCU_CusTimeMinute;
	MVB_RX_Reg[7] = pMvbRX->VCU_CusTimeSecond;
	MVB_RX_Reg[8] = pMvbRX->CusManColdTargTemp;
	MVB_RX_Reg[9] = pMvbRX->CusManWarmTargTemp;
	MVB_RX_Reg[10] = pMvbRX->CusLoadFactor;
	MVB_RX_Reg[11] = pMvbRX->CusOutsideTemp;
	MVB_RX_Reg[12] = pMvbRX->CusUICTrans;
	
	
	////MVB TX Reg TODO
	MVB_TX_Reg[0] = pMvbTX->IuiDevIsAlive;
	MVB_TX_Reg[1] = pMvbTX->IusSalTemp;
	MVB_TX_Reg[2] = pMvbTX->IusExtTemp;
	MVB_TX_Reg[3] = pMvbTX->IusTarTemp;
	MVB_TX_Reg[4] = pMvbTX->IusUnitSts1;
	MVB_TX_Reg[5] = pMvbTX->IusUnitSts2;
	MVB_TX_Reg[6] = pMvbTX->IusFADamperSts12;
	MVB_TX_Reg[7] = pMvbTX->IusFADamperSts21;
	MVB_TX_Reg[8] = pMvbTX->IusFADamperSts22;
	MVB_TX_Reg[9] = pMvbTX->IusFADamperSts22;
	
}

/*************************************************************************
* Function Name	:	Updte_HVAC_Info
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void Updte_HVAC_Info(void)
{
	BYTE index = 0;
	tSwVersion version;

	GetSwVersion(&version);
	
	AppRegTbl[0] = (CPU_INT16U)GetCarNumber();
	AppRegTbl[1] = (CPU_INT16U)version.x;
	AppRegTbl[2] = (CPU_INT16U)version.y;
	AppRegTbl[3] = (CPU_INT16U)ModesGetMode();

	if((DIDamperGetSimulated(UNIT1_RETURN_DAMPER) == false)&&(DIDamperGetDemandPosition(UNIT1_RETURN_DAMPER) == DIDamperGetOpenPecent()))
	{
		AppRegTbl[7] = 100;//(CPU_INT16U)DIDamperGetDemandPosition(UNIT1_RETURN_DAMPER);
		AppRegTbl[8] = 100;//(CPU_INT16U)DIDamperGetActualPosition(UNIT1_RETURN_DAMPER);
	}
	else
	{
		AppRegTbl[7] = (CPU_INT16U)DIDamperGetDemandPosition(UNIT1_RETURN_DAMPER);
		AppRegTbl[8] = (CPU_INT16U)DIDamperGetActualPosition(UNIT1_RETURN_DAMPER);		
	}
	if((DIDamperGetSimulated(UNIT2_RETURN_DAMPER) == false)&&(DIDamperGetDemandPosition(UNIT2_RETURN_DAMPER) == DIDamperGetOpenPecent()))
	{	
		AppRegTbl[9] = 100;//(CPU_INT16U)DIDamperGetDemandPosition(UNIT2_RETURN_DAMPER);
		AppRegTbl[10] = 100;//(CPU_INT16U)DIDamperGetActualPosition(UNIT2_RETURN_DAMPER);
	}
	else
	{
		AppRegTbl[9] = (CPU_INT16U)DIDamperGetDemandPosition(UNIT2_RETURN_DAMPER);
		AppRegTbl[10] = (CPU_INT16U)DIDamperGetActualPosition(UNIT2_RETURN_DAMPER);		
	}
	AppRegTbl[11] = (CPU_INT16U)DIDamperGetDemandPosition(UNIT1_FRESH_DAMPER);
	AppRegTbl[12] = (CPU_INT16U)DIDamperGetActualPosition(UNIT1_FRESH_DAMPER);
	AppRegTbl[13] = (CPU_INT16U)DIDamperGetActualPosition(UNIT1_FRESH_DAMPER);
	AppRegTbl[14] = (CPU_INT16U)DIDamperGetDemandPosition(UNIT2_FRESH_DAMPER);
	AppRegTbl[15] = (CPU_INT16U)DIDamperGetActualPosition(UNIT2_FRESH_DAMPER);
	AppRegTbl[16] = (CPU_INT16U)DIDamperGetActualPosition(UNIT2_FRESH_DAMPER);


	for(index=0;index<FLT_NUM;index++)
	{
		FaultTbl[7 + index] = DiagGetAlarm ((tDiagAlarmId)index);
	}
	//Special request

	
	
	
}

/*******************************************************************************
* Function Name  : T232COMM_getCRC16
* Description    : 
* Input          : None
* Output         : None
* Return         : CRC
*******************************************************************************/
static WORD T232COMM_getCRC16(volatile BYTE *ptr, BYTE len)
{
	BYTE i;
	WORD crc = 0xFFFF;
	
	if (len == 0)
	{
		len = 1;
	}
	while (len--)
	{
		crc ^= *ptr;
		for (i = 0; i < 8; i++)
		{
			if (crc & 1)
			{
				crc >>= 1;
				crc ^= 0xA001;
			}
			else
			{
				crc >>= 1;
			}
		}
		ptr++;
	}
	return(crc);
}
/*******************************************************************************
* Function Name  : MB01_CoilRd
* Description    : 
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
static BYTE MB01_CoilRd (DWORD coil)
{
	BYTE ix;

	if(coil<MAX_CMD_PANEL_ADDR)//  && coil>=CMD_PANEL_STX)
	{
		ix = coil-CMD_PANEL_STX;
		if (BoolTbl[ix]==1) 
		{
			return (1);
		}
		else
		{
			return (0);
		}
	}
	else if(coil<MAX_FORCE_ADDR && coil>=FORCE_STA_ADDR)
	{
		ix = coil-FORCE_STA_ADDR;
		if (ForceEnTbl[ix]) 
		{
			return (1);
		}
		else
		{
			return (0);
		}
	}
	else if(coil<MAX_CMD_ADDR && coil>=CMD_STA_ADDR)
	{
		ix = coil-CMD_STA_ADDR;

		if (ForceCmdTbl[ix]) 
		{
			return (1);
		}
		else
		{
			return (0);
		}
	}
	else if(coil<MAX_FAULT_ADDR && coil>=FAULT_STX)
	{
		ix = coil-FAULT_STX;
		if (FaultTbl[ix]) 
		{
			return (1);
		}
		else
		{
			return (0);
		}
	}
	else if(coil<(MAX_RX_MVB_ADDR) && coil>=MVB_RX_STA_ADDR)
	{
		ix = (coil-MVB_RX_STA_ADDR);
		if(MVB_RX_Bool[ix])
		{
			return (1);
		}
		else
		{
			return (0);
		}
	}
	else if(coil<(MAX_TX_MVB_ADDR) && coil>=MVB_TX_STA_ADDR)
	{
		ix = (coil-MVB_TX_STA_ADDR);
		if(MVB_TX_Bool[ix])
		{
			return (1);
		}
		else
		{
			return (0);
		}
	}
	else
		return (0);
	
}
/*******************************************************************************
* Function Name  : MB02_DIRd
* Description    : 
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
static BYTE MB02_DIRd (WORD di)
{
	BYTE ix;

	if (di<MAX_DI_ADDR && di>=DI_STA_ADDR) 
	{
		ix = di-DI_STA_ADDR;
		if (DITbl[ix]) 
		{
			return (1);
		}
		else
		{
			return (0);
		}
	} 
	else if (di<MAX_COIL_ADDR && di>=COIL_STA_ADDR) 
	{
		ix = di-COIL_STA_ADDR;

		if (DOTbl[ix] ) 
		{
			return (1);
		}
		else
		{
			return (0);
		}
	}
	else 
	{
		return (0);
	}
}
/*******************************************************************************
* Function Name  : MB_CoilWr
* Description    : 
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
static void MB_CoilWr (WORD coil, BYTE coil_val)
{
	BYTE ix,aa;

	if (coil<MAX_FORCE_ADDR && coil>=FORCE_STA_ADDR)
	{
		ix = coil-FORCE_STA_ADDR;
		
		if(ix == 32)
			aa++;
		if (coil_val == 1) 
		{
			ForceEnTbl[ix] = 1;
		} 
		else 
		{
			ForceEnTbl[ix] = 0;
		}
	} 
	else if (coil<MAX_CMD_ADDR && coil>=CMD_STA_ADDR)
	{
		ix = coil-CMD_STA_ADDR;
		
		if (coil_val == 1) 
		{
			ForceCmdTbl[ix] = 1;
		} 
		else 
		{
			ForceCmdTbl[ix] = 0;
		}
	} 
	else if(coil<MAX_CMD_PANEL)
	{
		ix = coil-CMD_PANEL_STX;

		if (coil_val == 1) 
		{
			BoolTbl[ix] = 1;
		} 
		else 
		{
			BoolTbl[ix] = 0;
		}
	}
}
/*******************************************************************************
* Function Name  : MB_HoldingRegRd
* Description    : 
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
static WORD MB_HoldingRegRd (WORD reg)
{
	if (reg<MAX_REG_ADDR)
	{
		return (AppRegTbl[reg]);
	} 
	else if(reg<MAX_RX_REG_MVB_ADDR && reg>=MVB_RX_REG_STA_ADDR)
	{
		return(MVB_RX_Reg[reg-MVB_RX_REG_STA_ADDR]);
	}
	else if(reg<MAX_TX_REG_MVB_ADDR && reg>=MVB_TX_REG_STA_ADDR)
	{
		return(MVB_TX_Reg[reg-MVB_TX_REG_STA_ADDR]);
	}
	else if(reg<MAX_FPREG_ADDR && reg>=FP_START_ADDR)
	{
		return(AppFPRegTbl.U16[reg-FP_START_ADDR]);
	}
	else 
	{
		return (0x0);
	}    
}
/*******************************************************************************
* Function Name  : MB_HoldingRegWr
* Description    : 
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
static void MB_HoldingRegWr (WORD reg, WORD reg_val_16)
{
	if (reg < MAX_REG_ADDR)
	{
		AppRegTbl[reg] = reg_val_16;
	} 
}
/*******************************************************************************
* Function Name  : T232_Function_ReadCoil01
* Description    : 
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
static void T232_Function_ReadCoil01(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut)
{
	WORD CoilCnt,coil,Coil_nBytes,crcresult;
	BYTE ix = 0;
	BYTE bit_mask = 0x01; 
	BYTE *presp;

	if((msgDataIn != 0) && (msgLenIn > 0) && (msgDataOut != 0))
	{
		coil = (msgDataIn[2] << 8) + msgDataIn[3];
		CoilCnt = (msgDataIn[4] << 8) + msgDataIn[5];
		presp = msgDataOut;
		Coil_nBytes = CoilCnt%8?(CoilCnt / 8) + 1:(CoilCnt / 8);
		for(ix = 0; ix < (Coil_nBytes + 3); ix++) 
		{
			*presp++ = 0x00;
		}
		ix = 0; 
		presp = msgDataOut;
		*presp++ = HMI_Addr;                                                            
		*presp++ = 0x1;
		*presp++ = (BYTE)Coil_nBytes;                           
		while(ix < CoilCnt)
		{
			if(MB01_CoilRd(coil)) 
			{              
				*presp |= bit_mask;
			}
			coil++;
			ix++;                                           
			if((ix % 8) == 0) 
			{                           
				bit_mask = 0x01;                         
				presp++;                                    
			} 
			else 
			{                                       
				bit_mask <<= 1;                           
			}			
		}
		crcresult = T232COMM_getCRC16(msgDataOut,Coil_nBytes+3);
		msgDataOut[Coil_nBytes+3] = crcresult & 0xff;
		msgDataOut[Coil_nBytes+4] = (crcresult >> 8) & 0xff;
		
		*msgLenOut = (int)(Coil_nBytes+5);
	}

}

/*******************************************************************************
* Function Name  : T232_Function_ReadDICoil02
* Description    : 
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
static void T232_Function_ReadDICoil02(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut)
{
	WORD CoilCnt,coil,Coil_nBytes,crcresult;
	BYTE ix = 0;
	BYTE bit_mask = 0x01; 
	BYTE *presp;

	if((msgDataIn != 0) && (msgLenIn > 0) && (msgDataOut != 0))
	{
		coil = (msgDataIn[2] << 8) + msgDataIn[3];
		CoilCnt = (msgDataIn[4] << 8) + msgDataIn[5];
		presp = msgDataOut;
		Coil_nBytes = CoilCnt%8?(CoilCnt / 8) + 1:(CoilCnt / 8);
		for(ix = 0; ix < (Coil_nBytes + 3); ix++) 
		{
			*presp++ = 0x00;
		}
		ix = 0; 
		presp = msgDataOut;
		*presp++ = HMI_Addr;                                                            
		*presp++ = 0x2;
		*presp++ = (BYTE)Coil_nBytes;                           
		while(ix < CoilCnt)
		{
			if(MB02_DIRd(coil)) 
			{              
				*presp |= bit_mask;
			}
			coil++;
			ix++;                                           
			if((ix % 8) == 0) 
			{                           
				bit_mask = 0x01;                         
				presp++;                                    
			} 
			else 
			{                                       
				bit_mask <<= 1;                           
			}			
		}
		crcresult = T232COMM_getCRC16(msgDataOut,Coil_nBytes+3);
		msgDataOut[Coil_nBytes+3] = crcresult & 0xff;
		msgDataOut[Coil_nBytes+4] = (crcresult >> 8) & 0xff;
		
		*msgLenOut = (int)(Coil_nBytes+5);
	
	}

}
		
/*******************************************************************************
* Function Name  : T232_Function_ReadHoldReg03
* Description    : 
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
static void T232_Function_ReadHoldReg03(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut)
{
	BYTE *presp;
	WORD reg,nbr_regs,nbr_bytes,reg_val_16,crcresult;
	
	if((msgDataIn != 0) && (msgLenIn > 0) && (msgDataOut != 0))
	{
		reg  = (msgDataIn[2] << 8) + msgDataIn[3];
		nbr_regs = (msgDataIn[4] << 8) + msgDataIn[5];
		nbr_bytes = (BYTE)(nbr_regs * sizeof(WORD));
		presp = msgDataOut;               
		*presp++ =  HMI_Addr;
		*presp++ =  0x03;
		*presp++ = (BYTE)nbr_bytes;              
		while (nbr_regs > 0) 
		{
			reg_val_16 = MB_HoldingRegRd(reg);
			*presp++ = (BYTE)((reg_val_16 >> 8) & 0x00FF);  
			*presp++ = (BYTE)(reg_val_16 & 0x00FF);  
			reg++;
			nbr_regs--;
		}
		crcresult = T232COMM_getCRC16(msgDataOut, nbr_bytes+3);
		msgDataOut[nbr_bytes+3] = crcresult & 0xff;
		msgDataOut[nbr_bytes+4] = (crcresult >> 8) & 0xff;
		
		*msgLenOut = (int)(nbr_bytes+5);
	
	}

}
/*******************************************************************************
* Function Name  : T232_Function_WriteCoil05
* Description    : 
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
static void T232_Function_WriteCoil05(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut)
{
	WORD coil,temp,crcresult;
	BYTE coil_val;
	BYTE index = 0;
	
	if((msgDataIn != 0) && (msgLenIn > 0))
	{
		coil = (msgDataIn[2] << 8) + msgDataIn[3];
		temp = (msgDataIn[4] << 8) + msgDataIn[5];

		if(temp == 0) 
		{
			coil_val = 0;
		} 
		else 
		{
			coil_val = 1;
		}
		MB_CoilWr(coil,coil_val);                       
	}
	if(msgDataOut != 0)
	{
		msgDataOut[index++] =HMI_Addr;
		msgDataOut[index++] = 0x05;
		msgDataOut[index++] =msgDataIn[2] ;
		msgDataOut[index++] =msgDataIn[3] ;
		msgDataOut[index++] =msgDataIn[4] ;
		msgDataOut[index++] =msgDataIn[5] ;
		
		crcresult = T232COMM_getCRC16(msgDataOut,index);
		msgDataOut[index++] = crcresult & 0xff;
		msgDataOut[index++] = (crcresult >> 8) & 0xff;
		
		*msgLenOut = (int)index;
	}
}
/*******************************************************************************
* Function Name  : T232_Function_WriteCoil15
* Description    : 
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
static void T232_Function_WriteCoil15(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut)
{
	WORD coil,nbr_coils,nbr_bytes,ix,crcresult;
	BYTE coil_val,data_ix,temp;
	BYTE index = 0;
	
	if((msgDataIn != 0) && (msgLenIn > 0))
	{
		coil = (msgDataIn[2] << 8) + msgDataIn[3];
		nbr_coils = (msgDataIn[4] << 8) + msgDataIn[5];
		nbr_bytes = msgDataIn[6];
		if((((nbr_coils - 1) / 8) + 1) ==  nbr_bytes)
		{
			ix = 0;
			data_ix = 7;
			while (ix < nbr_coils) 
			{
				if((ix % 8) == 0) 
				{
					temp = msgDataIn[data_ix++];
				}
				if (temp & 0x01) 
				{
					coil_val = 1;
				} 
				else
				{
					coil_val = 0;
				}
				MB_CoilWr(coil + ix,coil_val);
				
				temp >>= 1;
				ix++;
			}
		}
	}
	if(msgDataOut != 0)
	{
		msgDataOut[index++] =HMI_Addr;
		msgDataOut[index++] = 0x0F;
		msgDataOut[index++] =msgDataIn[2];
		msgDataOut[index++] =msgDataIn[3];
		msgDataOut[index++] =msgDataIn[4];
		msgDataOut[index++] =msgDataIn[5];
		
		crcresult = T232COMM_getCRC16(msgDataOut,index);
		msgDataOut[index++] = crcresult & 0xff;
		msgDataOut[index++] = (crcresult >> 8) & 0xff;
		
		*msgLenOut = (int)index;
	}
}
/*******************************************************************************
* Function Name  : T232_Function_WriteReg06
* Description    : 
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
static void T232_Function_WriteReg06(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut)
{
	BYTE index = 0;
	WORD crcresult,reg,reg_val_16;
		
	if((msgDataIn != 0) && (msgLenIn > 0))
	{
		reg = (msgDataIn[2] << 8) + msgDataIn[3];
		reg_val_16 = (msgDataIn[4] << 8) + msgDataIn[5];
		MB_HoldingRegWr(reg,reg_val_16);
	}
	if(msgDataOut != 0)
	{	
		msgDataOut[index++] =HMI_Addr;
		msgDataOut[index++] = 0x06;
		msgDataOut[index++] =msgDataIn[2];
		msgDataOut[index++] =msgDataIn[3];
		msgDataOut[index++] =msgDataIn[4];
		msgDataOut[index++] =msgDataIn[5];
		
		crcresult = T232COMM_getCRC16(msgDataOut,index);
		msgDataOut[index++] = crcresult & 0xff;
		msgDataOut[index++] = (crcresult >> 8) & 0xff;
		
		*msgLenOut = (int)index;
	}
}
/*******************************************************************************
* Function Name  : T232_Function_WriteReg16
* Description    : 
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
static void T232_Function_WriteReg16(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut)
{
	BYTE index = 0;
	BYTE *prx_data;
	
	WORD crcresult,reg,reg_val_16,nbr_regs,nbr_bytes;

	if((msgDataIn != 0) && (msgLenIn > 0))
	{	
		reg = (msgDataIn[2] << 8) + msgDataIn[3];
		nbr_regs = (msgDataIn[4] << 8) + msgDataIn[5];
		prx_data  = &msgDataIn[6]; 
		nbr_bytes = (WORD)*prx_data++;
		if((nbr_bytes / nbr_regs) == 2)
		{
			while (nbr_regs > 0) 
			{
				reg_val_16  = ((WORD)*prx_data++) << 8;
				reg_val_16 +=  (WORD)*prx_data++; 
				MB_HoldingRegWr(reg,reg_val_16);	
				reg++;
				nbr_regs--;
			}
		}
	}

	if(msgDataOut != 0)
	{	
		msgDataOut[index++] =HMI_Addr;
		msgDataOut[index++] = 0x10;
		msgDataOut[index++] =msgDataIn[2] ;
		msgDataOut[index++] =msgDataIn[3] ;
		msgDataOut[index++] =msgDataIn[4] ;
		msgDataOut[index++] =msgDataIn[5] ;
		crcresult = T232COMM_getCRC16(msgDataOut,index);
		msgDataOut[index++] = crcresult & 0xff;
		msgDataOut[index++] = (crcresult >> 8) & 0xff;
		
		*msgLenOut = (int)index;
	}
}

/*******************************************************************************
* Function Name  : Process_DataFromT232
* Description    : 
* Input          : None
* Output         : None
* Return         : None
*******************************************************************************/
void Process_DataFromT232(BYTE* msgDataIn, int msgLenIn, BYTE* msgDataOut, int* msgLenOut)
{	
	if((msgDataIn != 0) && (msgLenIn > 4)&&(msgDataOut != 0)&& (msgLenOut != 0))
	{
		if(T232COMM_getCRC16(msgDataIn,(msgLenIn-2)) == (msgDataIn[msgLenIn-1]*0x0100 + msgDataIn[msgLenIn-2]))
		{
			switch(msgDataIn[1])
			{
				case 0x01:               
					T232_Function_ReadCoil01(msgDataIn,msgLenIn,msgDataOut,msgLenOut); 
					break;  
				case 0x02:              
					T232_Function_ReadDICoil02(msgDataIn,msgLenIn,msgDataOut,msgLenOut); 
					break;
				case 0x03:             
					T232_Function_ReadHoldReg03(msgDataIn,msgLenIn,msgDataOut,msgLenOut);
					break; 
				case 0x05:                        
					T232_Function_WriteCoil05(msgDataIn,msgLenIn,msgDataOut,msgLenOut);
					break; 
				case 0x06:                       
					T232_Function_WriteReg06(msgDataIn,msgLenIn,msgDataOut,msgLenOut);
					break; 
				case 0x0F:                        
					T232_Function_WriteCoil15(msgDataIn,msgLenIn,msgDataOut,msgLenOut);
					break;	
				case 0x10:                       
					T232_Function_WriteReg16(msgDataIn,msgLenIn,msgDataOut,msgLenOut);
					break;
			}
		}
	}
}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/


