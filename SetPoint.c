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
//static CSetPoint						TragetPoint;
//static sSetPointCalculationParameters	Parm;
static FLOAT							f_TragetPoint;

/*************************************************************************
**		Function																													**
*************************************************************************/
void SetPointInit (void);
void SetPointProcess (void);
FLOAT GetTargetSetpoint (tSetpointId id);
bool GetFatValue(FLOAT * Fat);
bool GetRatValue(FLOAT * rat);

/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/
static void SetPointLoadParameters(void);

/*************************************************************************
* Function Name	:	SetPointInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void SetPointInit(void)
{
	SetPointLoadParameters();
}

/*************************************************************************
* Function Name	:	SetPointProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void SetPointProcess(void)
{
	FLOAT faTemp,UicOffset;
	bool Fat_ft;
	tsCmd Cmd = GetGlobalCmd();
	SetPointLoadParameters();

	if(Cmd.Offset_A2)
		UicOffset = 2.0f;
	else if (Cmd.Offset_A1)
		UicOffset = 1.0f;
	else if (Cmd.Offset_B1)
		UicOffset = -1.0f;
	else if (Cmd.Offset_B2)
		UicOffset = -2.0f;
	else
		UicOffset = 0.0f;

	Fat_ft = GetFatValue(&faTemp);

	if(faTemp < 19.0f)
	{
		f_TragetPoint = 22.0f + UicOffset ;
	}
	else
	{
		f_TragetPoint = 22.0f + (faTemp - 19.0f)*0.25f + UicOffset;		
	}

	
	if(MODE_MANUAL_COOL==ModesGetMode())
	{
		if(GetLocalControlMode())
		{
			switch (Cmd.Temp_Switcher)
			{
			case CODE_SP19:
				f_TragetPoint = 19.0f;
				break;
			case CODE_SP21:
				f_TragetPoint = 21.0f;
				break;
			default:
			case CODE_SP23:
				f_TragetPoint = 23.0f;
				break;
			case CODE_SP25:
				f_TragetPoint = 25.0f;
				break;
			case CODE_SP27:
				f_TragetPoint = 27.0f;
				break;
			}
		}
		else if (Cmd.Setpoint_Valid)
		{
			f_TragetPoint = Cmd.CTxAC401_TargetTemp *0.1f;
		}
	}
	else 
	{

	}
	
	if(f_TragetPoint>27.0f)
		f_TragetPoint = 27.0f;
	else if(f_TragetPoint<19.0f)
		f_TragetPoint = 19.0f;
	
	if(true == Get_forcedSetpoint_Flag())
	{
		f_TragetPoint = Get_forcedSetpoint();
	}

	if(true == Fat_ft)
	{
		f_TragetPoint = 23.0f;
	}
	
}

/*************************************************************************
* Function Name	:	GetTargetSetpoint
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
FLOAT GetTargetSetpoint(tSetpointId id)
{
	FLOAT sp = 0.0f;
	
	switch (id)
	{
		default:
		case COACH_SALOON:
			sp = f_TragetPoint;
			break;
	}
	
	return sp;
}

/*************************************************************************
* Function Name	:	GetRatValue
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetRatValue(FLOAT * rat)
{
	bool ErrorDetected = false;
	bool result = false;
	BYTE cnt = 0;
	FLOAT temp = 0;

	ErrorDetected = SensorErrorDetected (SENSOR_RAT);
	if(!ErrorDetected)
	{
		temp = (SensorGetValue (SENSOR_RAT));	
	}

	if(ErrorDetected)
	{
		* rat = GetTargetSetpoint(COACH_SALOON);
		result = true;
	}
	else
	{
		* rat = temp;
	}

	return (result);
}


/*************************************************************************
* Function Name	:	GetFatValue
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetFatValue(FLOAT * Fat)
{
	bool ErrorDetected[2]={false,true};
	bool result = false;
	FLOAT auxTemp;
	
	ErrorDetected[0] = SensorErrorDetected(SENSOR_FAT);
	ErrorDetected[1] = GetRs485CommFlt()||(!GetGlobalCmd().OtherUnit_Valid);

	if(ErrorDetected[0] && ErrorDetected[1])
	{
		*Fat = 25.0f;
		result = true;	
	}
	else if(ErrorDetected[0])
	{
		*Fat = GetGlobalCmd().Fat_OtherUnit;
	}
	else if(ErrorDetected[1])
	{
		*Fat = (SensorGetValue(SENSOR_FAT));
	}
	else
	{
		*Fat = (SensorGetValue(SENSOR_FAT)*0.5f)+(GetGlobalCmd().Fat_OtherUnit*0.5f);
	}	
	return (result);
}

/*************************************************************************
* Function Name	:	SetPointLoadParameters
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void SetPointLoadParameters(void)
{

	
}


/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
