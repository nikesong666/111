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

/****************************************************************************
    Variables
****************************************************************************/
static tDIDamperAlarms		DIDmpAlarms[NUMBER_OF_DI_DAMPERS] = {0};
static tDIDamperOutputs		DIDmpOutputs[NUMBER_OF_DI_DAMPERS];
static tDIDamperConfig		DIDmpConfig[NUMBER_OF_DI_DAMPERS];
static tDIDamperPostion		DIDmpPosition[NUMBER_OF_DI_DAMPERS];
static tDIDamperControl		DIDmpControl[NUMBER_OF_DI_DAMPERS];
static bool					DIDmpCalibrated = false;
static bool					DIDmpStartCalibrate =  false;
static SetTimerTypeDef		DIDmpCalibrationTime;
static DWORD				DIDmpChangeCount[NUMBER_OF_DI_DAMPERS] = {0,0,0,0};
static DWORD 				TimeoutSelectedMoving[NUMBER_OF_DI_DAMPERS] = {0,0,0,0};
/*************************************************************************
**		Function																													**
*************************************************************************/
void DIDamperInit (void);
void DIDamperProcess (void);
void DIDamperCalibration(void);
void DIDamperUpdateDamperActualPosition(tDIDamperTypes DamperType);
void DIDamperSetPosition (tDIDamperTypes DamperType,BYTE position);
void DIDamperSetPositionSimulation (tDIDamperTypes DamperType,bool Simulate,BYTE Position);
void DIDamperCalculateActualPosition(tDIDamperTypes DamperType);
BYTE DIDamperGetActualPosition(tDIDamperTypes DamperType);	
BYTE DIDamperGetDemandPosition(tDIDamperTypes DamperType);
DWORD DIDamperGetChangeCount(tDIDamperTypes DamperType);
bool DIDamperGetAlarms(tDIDamperAlarmId Id);
void ResetDIDamperFaults(void);
void DIDamperStartCalibration(void);
void DIDamperPeriodicTask (void);
bool DIDamperGetSimulated(tDIDamperTypes DamperType);
void DIDamperFinshCalibration(void);
/*************************************************************************
**		Internal Function			 																						**
*************************************************************************/
static void DIDamperLoadParameters (void);

/*************************************************************************
* Function Name	:	CondenserInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DIDamperInit(void)
{
	DIDamperLoadParameters();
	
	for(BYTE i = 0; i < NUMBER_OF_DI_DAMPERS; i++)
	{
		DIDmpPosition[i].Simulated = false;
		DIDmpPosition[i].PreRequestDamperPosition = 0xAA;
		DIDmpPosition[i].RequestDamperPosition = 0;
		DIDmpPosition[i].ActualPosition = 0;
		SetTimeout(&DIDmpControl[i].timerMoving, 0);
		DIDmpControl[i].positionChangeRequested = false;

		DIDmpAlarms[i].dmp_open_fault = false;
		DIDmpAlarms[i].dmp_open_fault = false;
	}
	SetTimeout(&DIDmpCalibrationTime, 130000);
}

/*************************************************************************
* Function Name	:	DIDamperProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DIDamperProcess(void)
{
	DIDamperLoadParameters();

	if(DIDmpCalibrated == false && (MODE_SELFTEST==ModesGetMode()))
	{
		DIDamperCalibration();
	}
	else
	{
		DIDamperUpdateDamperActualPosition(RA_DMP1);
		DIDamperUpdateDamperActualPosition(RA_DMP2);
		DIDamperUpdateDamperActualPosition(RA_DMP3);
		DIDamperUpdateDamperActualPosition(RA_DMP4);
		DIDamperUpdateDamperActualPosition(EX_DMP1);		
		DIDamperUpdateDamperActualPosition(EX_DMP2);		
		
		SetDigitalOutput(DO_RAD_OPN, DIDmpOutputs[RA_DMP1].outputOpen);
		SetDigitalOutput(DO_RAD_CLS, DIDmpOutputs[RA_DMP1].outputClose);
		SetDigitalOutput(DO_EXAD_OPN, DIDmpOutputs[EX_DMP1].outputOpen);
		SetDigitalOutput(DO_EXAD_CLS, DIDmpOutputs[EX_DMP1].outputClose);
	}
}

/*************************************************************************
* Function Name	:	DIDamperCalibration
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DIDamperCalibration(void)
{
	int i = 0;
	if (!DIDmpStartCalibrate)
	{
		SetTimeout(&DIDmpCalibrationTime, 80000);
		return;
	}
	
	if(45000 < GetTimeout(&DIDmpCalibrationTime))
	{
		SetDigitalOutput(DO_RAD_OPN, true);
		SetDigitalOutput(DO_RAD_CLS, false);
	}
	else if(40000 < GetTimeout(&DIDmpCalibrationTime))
	{
		SetDigitalOutput(DO_RAD_OPN, false);
		SetDigitalOutput(DO_RAD_CLS, false);

		for (i = RA_DMP1; i < NUMBER_OF_DI_DAMPERS; i++)
		{
			if(DIDmpPosition[i].Opn_Fbk)
			{
				DIDmpAlarms[i].dmp_close_fault = true;
			}
			else
			{
				DIDmpAlarms[i].dmp_close_fault = false;
			}
		}
	}
	else if(5000 < GetTimeout(&DIDmpCalibrationTime))
	{
		SetDigitalOutput(DO_RAD_OPN, false);
		SetDigitalOutput(DO_RAD_CLS, true);
	}
	else
	{
		SetDigitalOutput(DO_RAD_OPN, false);
		SetDigitalOutput(DO_RAD_CLS, false);
		for (i = RA_DMP1; i < NUMBER_OF_DI_DAMPERS; i++)
		{
			if(!DIDmpPosition[i].Opn_Fbk)
			{
				DIDmpAlarms[i].dmp_open_fault = true;
			}
			else
			{
				DIDmpAlarms[i].dmp_open_fault = false;
			}
		}
	}
	if(Expired(&DIDmpCalibrationTime))
	{
		SetDigitalOutput(DO_RAD_OPN, false);
		SetDigitalOutput(DO_RAD_CLS, false);

		DIDmpStartCalibrate = false;
	}
}

/*************************************************************************
* Function Name	:	DIDamperUpdateDamperActualPosition
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DIDamperUpdateDamperActualPosition(tDIDamperTypes DamperType)
{
	if(100 == DIDmpPosition[DamperType].RequestDamperPosition)
	{
		if(true == DIDmpControl[DamperType].positionChangeRequested)
		{
			SetTimeout(&DIDmpControl[DamperType].timerMoving, (DIDmpConfig[DamperType].TimeoutOpen + 3000));

			DIDmpControl[DamperType].positionChangeRequested = false;
		}

		if(Expired(&DIDmpControl[DamperType].timerMoving))
		{
			DIDmpOutputs[DamperType].outputOpen = false;
			DIDmpOutputs[DamperType].outputClose = false;
		}
		else
		{
			DIDmpOutputs[DamperType].outputOpen = true;
			DIDmpOutputs[DamperType].outputClose = false;
		}
	}
	else if(0 == DIDmpPosition[DamperType].RequestDamperPosition)
	{
		if(true == DIDmpControl[DamperType].positionChangeRequested)
		{
			SetTimeout(&DIDmpControl[DamperType].timerMoving, (DIDmpConfig[DamperType].TimeoutClose + 3000.0));

			DIDmpControl[DamperType].positionChangeRequested = false;
		}

		if(Expired(&DIDmpControl[DamperType].timerMoving))
		{
			DIDmpOutputs[DamperType].outputOpen = false;
			DIDmpOutputs[DamperType].outputClose = false;
		}
		else
		{
			DIDmpOutputs[DamperType].outputOpen = false;
			DIDmpOutputs[DamperType].outputClose = true;
		}
	}
	else
	{
		if(true == DIDmpControl[DamperType].positionChangeRequested)
		{
			TimeoutSelectedMoving[DamperType] = (DWORD)((1.0 - DIDmpPosition[DamperType].RequestDamperPosition / 100.0) *DIDmpConfig[DamperType].TimeoutClose  
                                                + (DIDmpConfig[DamperType].TimeoutOpen + 3000.0) + DIDmpConfig[DamperType].TimeoutChange);
			SetTimeout(&DIDmpControl[DamperType].timerMoving, TimeoutSelectedMoving[DamperType]);
			DIDmpControl[DamperType].positionChangeRequested = false;
		}

		if(Expired(&DIDmpControl[DamperType].timerMoving))
		{
			DIDmpOutputs[DamperType].outputOpen = false;
			DIDmpOutputs[DamperType].outputClose = false;
		}
		else if(GetTimeout(&DIDmpControl[DamperType].timerMoving) > (TimeoutSelectedMoving[DamperType] - (DIDmpConfig[DamperType].TimeoutOpen + 3000.0)))
		{
			DIDmpOutputs[DamperType].outputOpen = true;
			DIDmpOutputs[DamperType].outputClose = false;
		}
		else if(GetTimeout(&DIDmpControl[DamperType].timerMoving) > (TimeoutSelectedMoving[DamperType] - (DIDmpConfig[DamperType].TimeoutOpen + 3000.0) - DIDmpConfig[DamperType].TimeoutChange))
		{
			DIDmpOutputs[DamperType].outputOpen = false;
			DIDmpOutputs[DamperType].outputClose = false;
		}
		else
		{
			DIDmpOutputs[DamperType].outputOpen = false;
			DIDmpOutputs[DamperType].outputClose = true;
		}
	}
}

/*************************************************************************
* Function Name	:	DIDamperSetPosition
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DIDamperSetPosition(tDIDamperTypes DamperType,BYTE position)
{
	if(DIDmpCalibrated ==true)
	{
		if(DIDmpPosition[DamperType].Simulated == false)
		{
			if (position >= 100)
			{
				position = 100;
			}

			DIDmpPosition[DamperType].RequestDamperPosition = position;
		}

		if(DIDmpPosition[DamperType].PreRequestDamperPosition != DIDmpPosition[DamperType].RequestDamperPosition)
		{
			DIDmpControl[DamperType].positionChangeRequested = true;
			DIDmpPosition[DamperType].PreRequestDamperPosition = DIDmpPosition[DamperType].RequestDamperPosition;		
		}
	}
}

/*************************************************************************
* Function Name	:	DIDamperSetPositionSimulation
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DIDamperSetPositionSimulation(tDIDamperTypes DamperType,bool Simulate,BYTE Position)
{
	DIDmpPosition[DamperType].Simulated = Simulate;
	if(true == DIDmpPosition[DamperType].Simulated)
	{
		DIDmpPosition[DamperType].RequestDamperPosition = Position;
	}

	if(DIDmpPosition[DamperType].PreRequestDamperPosition != DIDmpPosition[DamperType].RequestDamperPosition)
	{
		DIDmpControl[DamperType].positionChangeRequested = true;

		DIDmpPosition[DamperType].PreRequestDamperPosition = DIDmpPosition[DamperType].RequestDamperPosition;
	}
}

/*************************************************************************
* Function Name	:	DIDamperCalculateActualPosition
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DIDamperCalculateActualPosition(tDIDamperTypes DamperType)
{
	if(DIDmpCalibrated ==true)
	{
		if(true == DIDmpOutputs[DamperType].outputClose)
		{
			DIDmpPosition[DamperType].CurrentPosition -= (FLOAT)((1.0 / DIDmpConfig[DamperType].TimeoutClose) * 100000.0);
		}
		else if(true == DIDmpOutputs[DamperType].outputOpen)
		{
			DIDmpPosition[DamperType].CurrentPosition += (FLOAT)((1.0 / DIDmpConfig[DamperType].TimeoutOpen ) * 100000.0);
		}

		if(DIDmpPosition[DamperType].CurrentPosition > 100.0f)
		{
			DIDmpPosition[DamperType].CurrentPosition = 100.0f;
		}
		else if(DIDmpPosition[DamperType].CurrentPosition < 0.0f)
		{
			DIDmpPosition[DamperType].CurrentPosition = 0.0f;
		}
		else
		{
			if((DIDmpOutputs[DamperType].outputClose == false)&&(DIDmpOutputs[DamperType].outputOpen == false)&&(DIDmpPosition[DamperType].CurrentPosition >= DIDmpPosition[DamperType].RequestDamperPosition)&&(DIDmpPosition[DamperType].CurrentPosition <= (DIDmpPosition[DamperType].RequestDamperPosition + 3.0f)))
			{
				DIDmpPosition[DamperType].CurrentPosition = DIDmpPosition[DamperType].RequestDamperPosition;
			}
			if((DIDmpOutputs[DamperType].outputClose == false)&&(DIDmpOutputs[DamperType].outputOpen == false)&&(DIDmpPosition[DamperType].CurrentPosition > (DIDmpPosition[DamperType].RequestDamperPosition - 3.0f))&&(DIDmpPosition[DamperType].CurrentPosition <= DIDmpPosition[DamperType].RequestDamperPosition))
			{
				DIDmpPosition[DamperType].CurrentPosition = DIDmpPosition[DamperType].RequestDamperPosition;
			}
		}

		DIDmpPosition[DamperType].ActualPosition = (BYTE)DIDmpPosition[DamperType].CurrentPosition;
	}
}
/*************************************************************************
* Function Name	:	DIDamperGetActualPosition
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE DIDamperGetActualPosition(tDIDamperTypes DamperType)
{
	return DIDmpPosition[DamperType].ActualPosition;
}

/*************************************************************************
* Function Name	:	DIDamperGetDemandPosition
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE DIDamperGetDemandPosition(tDIDamperTypes DamperType)
{
	return DIDmpPosition[DamperType].RequestDamperPosition;
}

/*************************************************************************
* Function Name	:	DIDamperGetChangeCount
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
DWORD DIDamperGetChangeCount(tDIDamperTypes DamperType)
{
	return (DIDmpChangeCount[DamperType]);
}

/*************************************************************************
* Function Name	:	DIDamperGetAlarms
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool DIDamperGetAlarms(tDIDamperAlarmId Id)
{
	switch(Id)
	{
		case RD1_FT:
			return (DIDmpAlarms[RA_DMP1].dmp_open_fault || DIDmpAlarms[RA_DMP1].dmp_close_fault);
		case RD2_FT:
			return (DIDmpAlarms[RA_DMP2].dmp_open_fault || DIDmpAlarms[RA_DMP2].dmp_close_fault);
		case RD3_FT:
			return (DIDmpAlarms[RA_DMP3].dmp_open_fault || DIDmpAlarms[RA_DMP3].dmp_close_fault);
		case RD4_FT:
			return (DIDmpAlarms[RA_DMP4].dmp_open_fault || DIDmpAlarms[RA_DMP4].dmp_close_fault);
		case EX_DMP1:
			return (DIDmpAlarms[EX_DMP1].dmp_open_fault || DIDmpAlarms[EX_DMP1].dmp_close_fault);
		case EX_DMP2:
			return (DIDmpAlarms[EX_DMP2].dmp_open_fault || DIDmpAlarms[EX_DMP2].dmp_close_fault);
		default:
			return false;
	}
}
/*************************************************************************
* Function Name	:	ResetDIDamperFaults
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void ResetDIDamperFaults(void)
{
	int i;
	for (i = RA_DMP1; i < NUMBER_OF_DI_DAMPERS; i++)
	{
		DIDmpAlarms[i].dmp_open_fault = false;
		DIDmpAlarms[i].dmp_close_fault = false;
	}
}
/*************************************************************************
* Function Name	:	DIDamperStartCalibration
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DIDamperStartCalibration(void)
{
	DIDmpStartCalibrate = true; 
}

/*************************************************************************
* Function Name	:	DIDamperStartCalibration
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DIDamperFinshCalibration(void)
{
	DIDmpCalibrated = true; 
}

/*************************************************************************
* Function Name	:	DIDamperPeriodicTask
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DIDamperPeriodicTask(void)
{

	DIDmpPosition[RA_DMP1].Opn_Fbk = GetDigitalInput(DI_RAD1_OPN_FBK)?true:false;
	DIDmpPosition[RA_DMP2].Opn_Fbk = GetDigitalInput(DI_RAD2_OPN_FBK)?true:false;
	DIDmpPosition[RA_DMP3].Opn_Fbk = GetDigitalInput(DI_RAD3_OPN_FBK)?true:false;
	DIDmpPosition[RA_DMP4].Opn_Fbk = GetDigitalInput(DI_RAD4_OPN_FBK)?true:false;
	DIDmpPosition[EX_DMP1].Opn_Fbk = GetDigitalInput(DI_EXAD1_CLS_FBK)?false:true;
	DIDmpPosition[EX_DMP2].Opn_Fbk = GetDigitalInput(DI_EXAD1_CLS_FBK)?false:true;	
	
	DIDamperCalculateActualPosition(RA_DMP1);
	DIDamperCalculateActualPosition(RA_DMP2);
	DIDamperCalculateActualPosition(RA_DMP3);
	DIDamperCalculateActualPosition(RA_DMP4);
	DIDamperCalculateActualPosition(EX_DMP1);
	DIDamperCalculateActualPosition(EX_DMP2);
}

/*************************************************************************
* Function Name	:	DIDamperGetOpenPecent
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool DIDamperGetSimulated(tDIDamperTypes DamperType)
{
	return (DIDmpPosition[DamperType].Simulated);
}
/*************************************************************************
* Function Name	:	DIDamperLoadParameters
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void DIDamperLoadParameters(void)
{
	static bool ParmInited = false;
	
	if(ParamIsParamValueChange() || !ParmInited)
	{
		ParmInited = true;
		DIDmpConfig[RA_DMP1].TimeoutOpen = 35000;//35 seconds
		DIDmpConfig[RA_DMP1].TimeoutClose= 35000;//35 seconds
		DIDmpConfig[RA_DMP1].TimeoutChange= 2000;//0 minutes

		DIDmpConfig[RA_DMP2].TimeoutOpen = 35000;//35 seconds
		DIDmpConfig[RA_DMP2].TimeoutClose= 35000;//35 seconds
		DIDmpConfig[RA_DMP2].TimeoutChange= 2000;//0 minutes

		DIDmpConfig[RA_DMP3].TimeoutOpen = 35000;//35 seconds
		DIDmpConfig[RA_DMP3].TimeoutClose= 35000;//35 seconds
		DIDmpConfig[RA_DMP3].TimeoutChange= 2000;//0 minutes

		DIDmpConfig[RA_DMP4].TimeoutOpen = 35000;//35 seconds
		DIDmpConfig[RA_DMP4].TimeoutClose = 35000;//35 seconds
		DIDmpConfig[RA_DMP4].TimeoutChange= 2000;//0 minutes

		DIDmpConfig[EX_DMP1].TimeoutOpen = 35000;//35 seconds
		DIDmpConfig[EX_DMP1].TimeoutClose = 35000;//35 seconds
		DIDmpConfig[EX_DMP1].TimeoutChange= 2000;//0 minutes

		DIDmpConfig[EX_DMP2].TimeoutOpen = 35000;//35 seconds
		DIDmpConfig[EX_DMP2].TimeoutClose = 35000;//35 seconds
		DIDmpConfig[EX_DMP2].TimeoutChange= 2000;//0 minutes

	}
}

//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
