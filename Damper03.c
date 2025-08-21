/*************************************************************************
**		Include Files																											**
*************************************************************************/
#include <rthw.h>
#include <string.h>
#include <stdlib.h>
#include "uApp.h"
#include "UserApp_Include.h"

/*************************************************************************
**		Definition,Const																									**
*************************************************************************/

/****************************************************************************
    Variables
****************************************************************************/
static tAIDamperAlarms		AIDmpAlarms[NUM_OF_AI_DMP];
static tAIDampOutputs		AIDmpOutputs[NUM_OF_AI_DMP];
static tAIDampConfig		AIDmpConfig[NUM_OF_AI_DMP];
static tAIDamperPostion		AIDmpPosition[NUM_OF_AI_DMP];
static tAIDampControl		AIDmpControl[NUM_OF_AI_DMP];
static bool					AIDmpCalibrated = false;
static bool 				AIDmpStartCalibrate = false;
static SetTimerTypeDef		AIDmpCalibrationTime;
static DWORD				AIDmpChangeCount[NUM_OF_AI_DMP] = {0,0};
static DWORD 				TimeoutSelectedMoving[NUM_OF_AI_DMP] = {0,0};
/*************************************************************************
**		Function																													**
*************************************************************************/
void AIDmperInit (void);
void AIDmperProcess (void);
void AIDmperCalibration(void);
void AIDamperUpdateActualPosition(tAIDamperTypes DamperType);
void AIDamperSetPosition (tAIDamperTypes DamperType,BYTE position, bool fastReq);
void AIDamperSetPositionSimulation (tAIDamperTypes DamperType,bool Simulate,BYTE Position);
void AIDamperCalculateActualPosition(tAIDamperTypes DamperType);
BYTE AIDamperGetActualPosition(tAIDamperTypes DamperType);	
BYTE AIDamperGetDemandPosition(tAIDamperTypes DamperType);
DWORD AIDamperGetChangeCount(tAIDamperTypes DamperType);
bool AIDamperGetAlarms(tAIDamperTypes DmpId, tAIDampAlarmId Id);
void AIDamperStartCalibration(void);
void AIDamperPeriodicTask (void);
void AIDamperFinshCalibration (void);

/*************************************************************************
**		Internal Function			 																						**
*************************************************************************/
static void AIDamperLoadParameters (void);

/*************************************************************************
* Function Name	:	CondenserInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void AIDmperInit(void)
{
	AIDamperLoadParameters();
	
	for(BYTE i = 0; i < NUM_OF_AI_DMP; i++)
	{
		AIDmpPosition[i].Simulated = false;
		AIDmpPosition[i].PreRequestDamperPosition = 0xAA;
		AIDmpPosition[i].RequestDamperPosition = 0;
		AIDmpPosition[i].ActualPosition = 0;
		SetTimeout(&AIDmpControl[i].timerMoving, 0);
		AIDmpControl[i].positionChangeRequested = false;
	}
	SetTimeout(&AIDmpCalibrationTime, 110000);
	// AIDmpChangeCount[FA_DMP1] = ReadDamperCount(FA_DMP);
	// AIDmpChangeCount[FA_DMP3] = ReadDamperCount(RA_DMP);
}

/*************************************************************************
* Function Name	:	AIDmperProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void AIDmperProcess(void)
{
	AIDamperLoadParameters();
	AIDamperPeriodicTask();
	if(AIDmpCalibrated == false && (MODE_SELFTEST==ModesGetMode()))
	{
		AIDmperCalibration();
	}
	else
	{
		AIDamperUpdateActualPosition(FA_DMP1);
		AIDamperUpdateActualPosition(FA_DMP2);
		AIDamperUpdateActualPosition(FA_DMP3);
		AIDamperUpdateActualPosition(FA_DMP4);

		SetDigitalOutput(DO_FAD_OPN, AIDmpOutputs[FA_DMP1].outputOpen);
		SetDigitalOutput(DO_FAD_CLS, AIDmpOutputs[FA_DMP1].outputClose);
	}
}

/*************************************************************************
* Function Name	:	AIDmperCalibration
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void AIDmperCalibration(void)
{
	int i;
	if (!AIDmpStartCalibrate)
	{
		SetTimeout(&AIDmpCalibrationTime,80000);
		return;
	}
	
	if(45000 < GetTimeout(&AIDmpCalibrationTime))
	{
		SetDigitalOutput(DO_FAD_OPN,  true);
		SetDigitalOutput(DO_FAD_CLS,  false);
	}
	else if(40000 < GetTimeout(&AIDmpCalibrationTime))
	{
		SetDigitalOutput(DO_FAD_OPN,  false);
		SetDigitalOutput(DO_FAD_CLS,  false);
		for (i = 0; i < NUM_OF_AI_DMP; i++)
		{
			if (AIDmpPosition[i].feedbackVal>AIDmpConfig[i].feedbak_Opn_val)
			{
				AIDmpAlarms[i].fad_open_fault = true;
			}
			else
			{
				AIDmpPosition[i].calibrationOpenRes = AIDmpPosition[i].feedbackVal;
			}
		}	
	}
	else if (5000 < GetTimeout(&AIDmpCalibrationTime))
	{
		SetDigitalOutput(DO_FAD_OPN,  false);
		SetDigitalOutput(DO_FAD_CLS,  true);
	}
	else
	{
		SetDigitalOutput(DO_FAD_OPN,  false);
		SetDigitalOutput(DO_FAD_CLS,  false);
		for (i = 0; i < NUM_OF_AI_DMP; i++)
		{
			if (AIDmpPosition[i].feedbackVal<AIDmpConfig[i].feedbak_Cls_val)
			{
				AIDmpAlarms[i].fad_close_fault = true;
			}
			else
			{
				AIDmpPosition[i].calibrationCloseRes = AIDmpPosition[i].feedbackVal;
			}
		}
	}

	if(Expired(&AIDmpCalibrationTime))
	{
		for (i = 0; i < NUM_OF_AI_DMP; i++)
		{
			if ((AIDmpPosition[i].calibrationOpenRes - AIDmpPosition[i].calibrationCloseRes )<2000.0f)
			{
				AIDmpAlarms[i].fad_close_fault = true;
				AIDmpAlarms[i].fad_open_fault = true; 
			}
		}
		
		SetDigitalOutput(DO_FAD_OPN,  false);
		SetDigitalOutput(DO_FAD_CLS,  false);
		
		AIDmpStartCalibrate = false;	
		//AIDmpCalibrated = true;
	}
}


/*************************************************************************
* Function Name	:	AIDamperUpdateActualPosition
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void AIDamperUpdateActualPosition(tAIDamperTypes DamperType)
{
	if(100 == AIDmpPosition[DamperType].RequestDamperPosition)
	{
		if(true == AIDmpControl[DamperType].positionChangeRequested)
		{
			SetTimeout(&AIDmpControl[DamperType].timerMoving, (AIDmpConfig[DamperType].TimeoutOpen + 3000));

			AIDmpControl[DamperType].positionChangeRequested = false;
		}

		if(Expired(&AIDmpControl[DamperType].timerMoving))
		{
			AIDmpOutputs[DamperType].outputOpen = false;
			AIDmpOutputs[DamperType].outputClose = false;
		}
		else
		{
			AIDmpOutputs[DamperType].outputOpen = true;
			AIDmpOutputs[DamperType].outputClose = false;
		}
	}
	else if(0 == AIDmpPosition[DamperType].RequestDamperPosition)
	{
		if(true == AIDmpControl[DamperType].positionChangeRequested)
		{
			SetTimeout(&AIDmpControl[DamperType].timerMoving, (AIDmpConfig[DamperType].TimeoutClose + 3000.0));

			AIDmpControl[DamperType].positionChangeRequested = false;
		}

		if(Expired(&AIDmpControl[DamperType].timerMoving))
		{
			AIDmpOutputs[DamperType].outputOpen = false;
			AIDmpOutputs[DamperType].outputClose = false;
		}
		else
		{
			AIDmpOutputs[DamperType].outputOpen = false;
			AIDmpOutputs[DamperType].outputClose = true;
		}
	}
	else
	{
		if(true == AIDmpControl[DamperType].positionChangeRequested)
		{
			if(AIDmpControl[DamperType].positionFastMove)
			{
				if ((AIDmpPosition[DamperType].PreCurPos_Vitral>AIDmpPosition[DamperType].RequestDamperPosition))
				{
					TimeoutSelectedMoving[DamperType] = (AIDmpPosition[DamperType].PreCurPos_Vitral-AIDmpPosition[DamperType].RequestDamperPosition)/100.0f*AIDmpConfig[DamperType].TimeoutClose;
				}
				else
				{
					TimeoutSelectedMoving[DamperType] = (AIDmpPosition[DamperType].RequestDamperPosition - AIDmpPosition[DamperType].PreCurPos_Vitral)/100.0f*AIDmpConfig[DamperType].TimeoutClose;
				}
			}
			else
			{
				TimeoutSelectedMoving[DamperType] = (DWORD)((1.0 - AIDmpPosition[DamperType].RequestDamperPosition / 100.0) *AIDmpConfig[DamperType].TimeoutClose  
                                                	+ (AIDmpConfig[DamperType].TimeoutOpen + 3000.0) + AIDmpConfig[DamperType].TimeoutChange);
			}
			SetTimeout(&AIDmpControl[DamperType].timerMoving, TimeoutSelectedMoving[DamperType]);
			AIDmpControl[DamperType].positionChangeRequested = false;
		}
		if(AIDmpControl[DamperType].positionFastMove)
		{
			if(Expired(&AIDmpControl[DamperType].timerMoving))
			{
				AIDmpOutputs[DamperType].outputOpen = false;
				AIDmpOutputs[DamperType].outputClose = false;
			}
			else if ((AIDmpPosition[DamperType].PreCurPos_Vitral>AIDmpPosition[DamperType].RequestDamperPosition))
			{
				AIDmpOutputs[DamperType].outputOpen = false;
				AIDmpOutputs[DamperType].outputClose = true;
			}
			else
			{
				AIDmpOutputs[DamperType].outputOpen = true;
				AIDmpOutputs[DamperType].outputClose = false;
			}
		}
		else
		{
			if(Expired(&AIDmpControl[DamperType].timerMoving))
			{
				AIDmpOutputs[DamperType].outputOpen = false;
				AIDmpOutputs[DamperType].outputClose = false;
			}
			else if(GetTimeout(&AIDmpControl[DamperType].timerMoving) > (TimeoutSelectedMoving[DamperType] - (AIDmpConfig[DamperType].TimeoutOpen + 3000.0)))
			{
				AIDmpOutputs[DamperType].outputOpen = true;
				AIDmpOutputs[DamperType].outputClose = false;
			}
			else if(GetTimeout(&AIDmpControl[DamperType].timerMoving) > (TimeoutSelectedMoving[DamperType] - (AIDmpConfig[DamperType].TimeoutOpen + 3000.0) - AIDmpConfig[DamperType].TimeoutChange))
			{
				AIDmpOutputs[DamperType].outputOpen = false;
				AIDmpOutputs[DamperType].outputClose = false;
			}
			else
			{
				AIDmpOutputs[DamperType].outputOpen = false;
				AIDmpOutputs[DamperType].outputClose = true;
			}
		}
	}
}

/*************************************************************************
* Function Name	:	AIDamperSetPosition
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void AIDamperSetPosition(tAIDamperTypes DamperType,BYTE position, bool fastReq)
{
	if(AIDmpCalibrated ==true)
	{
		if(AIDmpPosition[DamperType].Simulated == false)
		{
			if (position >= 100)
			{
				position = 100;
			}

			AIDmpPosition[DamperType].RequestDamperPosition = position;
			AIDmpControl[DamperType].positionFastMove = fastReq;
		}

		if(AIDmpPosition[DamperType].PreRequestDamperPosition != AIDmpPosition[DamperType].RequestDamperPosition)
		{
			AIDmpControl[DamperType].positionChangeRequested = true;
			AIDmpPosition[DamperType].PreCurPos_Vitral = AIDmpPosition[DamperType].PreRequestDamperPosition;
			AIDmpPosition[DamperType].PreRequestDamperPosition = AIDmpPosition[DamperType].RequestDamperPosition;

		}
	}
}

/*************************************************************************
* Function Name	:	AIDamperSetPositionSimulation
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void AIDamperSetPositionSimulation(tAIDamperTypes DamperType,bool Simulate,BYTE Position)
{
	AIDmpPosition[DamperType].Simulated = Simulate;
	if(true == AIDmpPosition[DamperType].Simulated)
	{
		AIDmpPosition[DamperType].RequestDamperPosition = Position;
	}

	if(AIDmpPosition[DamperType].PreRequestDamperPosition != AIDmpPosition[DamperType].RequestDamperPosition)
	{
		AIDmpControl[DamperType].positionChangeRequested = true;

		AIDmpPosition[DamperType].PreRequestDamperPosition = AIDmpPosition[DamperType].RequestDamperPosition;
	}
}

/*************************************************************************
* Function Name	:	AIDamperCalculateActualPosition
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void AIDamperCalculateActualPosition(tAIDamperTypes DamperType)
{
	if(AIDmpCalibrated ==true)
	{
		if(0!=(AIDmpPosition[DamperType].calibrationOpenRes-AIDmpPosition[DamperType].calibrationCloseRes))
		{
			AIDmpPosition[DamperType].CurrentPosition = (AIDmpPosition[DamperType].feedbackVal-AIDmpPosition[DamperType].calibrationCloseRes)/(AIDmpPosition[DamperType].calibrationOpenRes-AIDmpPosition[DamperType].calibrationCloseRes)*100;
		}
		else if(0!=(AIDmpConfig[DamperType].feedbak_Opn_val-AIDmpConfig[DamperType].feedbak_Cls_val))
		{
				AIDmpPosition[DamperType].CurrentPosition = (AIDmpPosition[DamperType].feedbackVal-AIDmpConfig[DamperType].feedbak_Cls_val)/(AIDmpConfig[DamperType].feedbak_Opn_val-AIDmpConfig[DamperType].feedbak_Cls_val)*100;	
		}
		else 
		{
			AIDmpPosition[DamperType].CurrentPosition = 0xAA;
		}

		AIDmpPosition[DamperType].ActualPosition = (BYTE)AIDmpPosition[DamperType].CurrentPosition;
	}
}

/*************************************************************************
* Function Name	:	AIDamperGetActualPosition
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE AIDamperGetActualPosition(tAIDamperTypes DamperType)
{
	return AIDmpPosition[DamperType].ActualPosition;
}

/*************************************************************************
* Function Name	:	AIDamperGetDemandPosition
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE AIDamperGetDemandPosition(tAIDamperTypes DamperType)
{
	return AIDmpPosition[DamperType].RequestDamperPosition;
}

/*************************************************************************
* Function Name	:	AIDamperGetChangeCount
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
DWORD AIDamperGetChangeCount(tAIDamperTypes DamperType)
{
	return (AIDmpChangeCount[DamperType]);
}

/*************************************************************************
* Function Name	:	AIDamperGetAlarms
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool AIDamperGetAlarms(tAIDamperTypes DmpId, tAIDampAlarmId Id)
{
	switch(Id)
	{
		case CALIBRATE_FLT:
			return (AIDmpAlarms[DmpId].fad_close_fault || AIDmpAlarms[DmpId].fad_open_fault);
		
		case POS_FLT:
			return ((AIDmpAlarms[DmpId].fad_stick.Event==ENABLE)?true:false);
		
		default:
			return false;
	}
}

/*************************************************************************
* Function Name	:	AIDamperStartCalibration
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void AIDamperStartCalibration(void)
{
	AIDmpStartCalibrate = true;
}

/*************************************************************************
* Function Name	:	AIDamperFinshCalibration
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void AIDamperFinshCalibration(void)
{
	AIDmpCalibrated = true;
}

/*************************************************************************
* Function Name	:	AIDmperFaultDectetion
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void AIDmperFaultDectetion(void)
{
	BYTE i = 0;
	static WORD prevFeedback[NUM_OF_AI_DMP] = {0};
	if(AIDmpOutputs[FA_DMP1].outputOpen || AIDmpOutputs[FA_DMP1].outputClose)
	{
		for (i = 0; i < NUM_OF_AI_DMP; i++)
		{
			if(AIDmpPosition[i].ActualPosition == prevFeedback[i])
			{
				SetAnalogFault(&AIDmpAlarms[i].fad_stick, 30);
			}
			else
			{
				ResetAnalogFault(&AIDmpAlarms[i].fad_stick, 5);
			}
		}		
	}
	else
	{
	}
}

/*************************************************************************
* Function Name	:	AIDamperPeriodicTask
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void AIDamperPeriodicTask(void)
{
	AIDmpPosition[FA_DMP1].feedbackVal = SensorGetValue(R_FAD1_POS);
	AIDmpPosition[FA_DMP2].feedbackVal = SensorGetValue(R_FAD2_POS);
	AIDmpPosition[FA_DMP3].feedbackVal = SensorGetValue(R_FAD3_POS);
	AIDmpPosition[FA_DMP4].feedbackVal = SensorGetValue(R_FAD4_POS);
	AIDamperCalculateActualPosition(FA_DMP1);
	AIDamperCalculateActualPosition(FA_DMP2);
	AIDamperCalculateActualPosition(FA_DMP3);
	AIDamperCalculateActualPosition(FA_DMP4);
}

/*************************************************************************
* Function Name	:	AIDamperLoadParameters
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void AIDamperLoadParameters(void)
{
	static bool ParmInited = false;
	
	if(ParamIsParamValueChange() || !ParmInited)
	{
		ParmInited = true;
		for (int i = FA_DMP1; i < NUM_OF_AI_DMP; i++)
		{
			AIDmpConfig[i].TimeoutOpen = 35000;//35 seconds
			AIDmpConfig[i].TimeoutClose= 35000;//35 seconds
			AIDmpConfig[i].TimeoutChange= 2000;//0 minutes
			AIDmpConfig[i].feedbak_Opn_val = 6000.0f;//open feedback
			AIDmpConfig[i].feedbak_Cls_val = 0.0f;//Cls feedback
		}		
	}
}

//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
