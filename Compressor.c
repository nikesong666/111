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
#define MIN_VALUE(a,b) ((a)<=(b)? (a):(b))
#define MAX_VALUE(a,b) ((a)>(b)? (a):(b))

#define LPT_PROCTCTION				10
#define HPT_PROCTCTION				11
#define BYPASS_PRETECTION_LP	6
#define BYPASS_PRETECTION_HP	7


#define SALOON_CM_INIT				40

#define BYPASS_VALVE    0
#define VALVES          1
#define POWER_LEVELS    3
#define START_STEPS     1
#define STOP_1_STEPS    0
#define STOP_2_STEPS    1

#define CM_START_TO_EXPANSION		(5000)
#define FOUR_VALUE_DELAYTIME		(120000)
#define FOUR_VALUE_STARTTIME		(5000)
#ifdef DEBUG
	#define CONVERTER_CONV_TRG_TICK		(10000)		//	debug
	#define CONVERTER_CONV_REC_TICK		(60000)		//	debug
	#define CONVERTER_COMU_REC_TICK		(60000)		//	
	#define COMP_FB_CHECK_TICK        (1200)
	#define COMP_FB_CHECK_REC_TICK     (300)
#else
	#define CONVERTER_CONV_TRG_TICK		(60000)		//60s
	#define CONVERTER_CONV_REC_TICK		(600000)	//600s
	#define CONVERTER_COMU_REC_TICK		(180000)	//180s
	#define COMP_FB_CHECK_TICK        (1200)
	#define COMP_FB_CHECK_REC_TICK     (300)
#endif


/*************************************************************************
**		Variable																													**
*************************************************************************/
static SetTimerTypeDef		CM_Delay_Timer[NUMBER_OF_COMPRESSORS];
static SetTimerTypeDef		TimerCMCheckLP[NUMBER_OF_COMPRESSORS];

static CompressorTypeDef	Comp[NUMBER_OF_COMPRESSORS];
static tPowerLevel			Saloon1_Level;

static DWORD			CompCBFaultTime;
static DWORD			CompOTFaultTime;
static DWORD			CompHLRetryCount;
static DWORD			CompHLRetryTime;
static DWORD			CompHLRecTime;
static DWORD			CompFBKFaultTime;
static DWORD			CompFBKRetryCount;
static DWORD			CompRunningTime;
static DWORD			CompStopTime;

//static bool				Comp_NoRun[NUMBER_OF_COMPRESSORS] = {false, false};
//static bool				Pre_Comp_NoRun[NUMBER_OF_COMPRESSORS] = {false, false};
static bool 			CM_Out[NUMBER_OF_COMPRESSORS] = {false, false};
static bool				b_Unit1SatProtecting = false;
static bool 			Comp_Permision[NUMBER_OF_COMPRESSORS] = {false};
																						 
																						 
/*************************************************************************
**		Function																													**
*************************************************************************/
void CompressorInit (void);
void CompressorProcess (void);
bool StartCompressor(tCompressorId id);
void ShutDownCompressor(tCompressorId id);
bool StopCompressor(tCompressorId id);
bool CheckCompReadytoSart(tCompressorId Id);
bool CompressorPermProcess(void);
bool CompressorCompOff(BYTE Unit);
bool CheckCompRunning(tCompressorId Id);
bool CheckCompReadytoStop(tCompressorId Id);
bool CompressorGetAlarms(tCmAlmId Id);
void CompressorSetPowerRequest(tCompressorId Id,tCommand cmd, tPower powerLevel);
DWORD GetCompressorProtectionTime(tCompressorId Id, bool *timetype);
BYTE CompressorGetCompSta(tCompressorId Id);
void CompressorManage_Comp(BYTE Percent, BYTE Redunce);
bool CompressorInhbCheck(tCompressorId id);
bool CompressorGetCompEnable(void);
void CompressorsTimeManagement(void);
void ResetFaultsCompressors(void);

/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/
static void CompressorLoadParameters (void); 
static void UpdateCompressors(void);
static void CompressorCircuitBreakerFaults(void);
static void CompressorKlixonFault(void);
static void CompressorPresssureSwitchFaults(void);
/*************************************************************************
* Function Name	:	CompressorInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CompressorInit (void)
{
	BYTE CompIndx;
	
	CompressorLoadParameters();

	for(CompIndx = 0; CompIndx < NUMBER_OF_COMPRESSORS; CompIndx++)
	{
		SetTimeout(&CM_Delay_Timer[CompIndx], CM_START_TO_EXPANSION);
		SetTimeout(&TimerCMCheckLP[CompIndx], 30000);

		Comp[CompIndx].PreState = ST_OFF;
		Comp[CompIndx].NewState = ST_OFF;
	}

}
/*************************************************************************
* Function Name	:	CompressorProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CompressorProcess (void)
{
	tCompressorId CompIndx;
	
	CompressorLoadParameters();
	//CompressorLpHpProction();
		
	for(CompIndx = CM1; CompIndx < NUMBER_OF_COMPRESSORS; CompIndx++)
	{	
		if(CompressorInhbCheck(CompIndx) || !CondAllowComp())
		{
			CompressorSetPowerRequest(CompIndx,CMD_STOP, CM_OFF);
		}
	}
	
	//==============CM1================	
	switch(Comp[CM1].Cmd)
	{
		default:
		case CMD_STOP:
			ShutDownCompressor(CM1);
			break;
		case CMD_OFF:
			StopCompressor(CM1);
			break;
		case CMD_RUN:
			StartCompressor(CM1);
			break;
	}		
	//==============CM2================
	switch(Comp[CM2].Cmd)
	{
		default:
		case CMD_STOP:
			ShutDownCompressor(CM2);
			break;
		case CMD_OFF:
			StopCompressor(CM2);
			break;
		case CMD_RUN:
			StartCompressor(CM2);
			break;
	}	
}


/*************************************************************************
* Function Name	:	StartCompressor
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool StartCompressor(tCompressorId id)
{
	if((Comp[id].Command.Output) || (Comp[id].Command.Timing.StandStill.State == ENABLE))
	{
		return false;
	}

	switch (Comp[id].PreState)
	{
	case ST_ON:
		Comp[id].Out_LLV = true;
		Comp[id].Command.Output = ENABLE;
		break;

	case ST_START_SEQUENCE:
		Comp[id].Out_LLV = true;
		if(Expired(&Comp[id].Tmr_holdTime))
		{
			Comp[id].NewState = ST_WAIT_PERMISSION;
		}
		break;
	case ST_WAIT_PERMISSION:
		Comp[id].Out_LLV = true;
		if (Comp[id].Start_Permit)
		{
			Comp[id].NewState = ST_ON;
			InitTimer(&Comp[id].Command.Timing.Running, 0, CompRunningTime);
		}
		break;
	
	default:
	case ST_OFF:
		Comp[id].Out_LLV = false;
		Comp[id].NewState = ST_START_SEQUENCE;
		SetTimeout(&Comp[id].Tmr_holdTime,5000);
		break;
	}

	Comp[id].PreState = Comp[id].NewState;

	return false;
}

/*************************************************************************
* Function Name	:	ShutDownCompressor
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void ShutDownCompressor(tCompressorId id)
{
	switch (Comp[id].PreState)
	{
		default:
		case ST_OFF:
			Comp[id].Command.Output = DISABLE;
			Comp[id].Out_LLV = false;
			break;
		case ST_STOP_1_SEQUENCE:
		case ST_STOP_2_SEQUENCE:
			Comp[id].Command.Output = DISABLE;
			Comp[id].Out_LLV = true;
			if (Expired(&Comp[id].Tmr_holdTime))
			{
				Comp[id].NewState = ST_OFF;
				InitTimer(&Comp[id].Command.Timing.StandStill,0,CompStopTime);
			}		
			break;

		case ST_ON:
			Comp[id].NewState = ST_STOP_1_SEQUENCE;	
			SetTimeout(&Comp[id].Tmr_holdTime,15000);	
			break;
	}
	Comp[id].PreState = Comp[id].NewState;
}

/*************************************************************************
* Function Name	:	ShutDownCompressor
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool StopCompressor(tCompressorId id)
{
	switch (Comp[id].PreState)
	{
		case ST_ON:
			Comp[id].Command.Output = ENABLE;
			Comp[id].Out_LLV = true;
			if(Comp[id].Command.Timing.Running.State == ENABLE) 
			{
			}
			else
			{
				Comp[id].NewState = ST_STOP_1_SEQUENCE;
				SetTimeout(&Comp[id].Tmr_holdTime,15000);
			}
			break;
	
		default:
		case ST_OFF:
			Comp[id].Command.Output = DISABLE;
			Comp[id].Out_LLV = false;
			break;

		case ST_STOP_1_SEQUENCE:
		case ST_STOP_2_SEQUENCE:
			Comp[id].Command.Output = DISABLE;
			Comp[id].Out_LLV = true;
			if (Expired(&Comp[id].Tmr_holdTime))
			{
				Comp[id].NewState = ST_OFF;
				InitTimer(&Comp[id].Command.Timing.StandStill,0,CompStopTime);
			}		
			break;
	}
	Comp[id].PreState = Comp[id].NewState;
	return false;
}

/*************************************************************************
* Function Name	:	CheckCompReadytoSart
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool CheckCompReadytoSart(tCompressorId Id)
{
	switch (Id)
	{
		default:
		case CM1:	
			if(CompressorGetAlarms(CM1_CBK)||CompressorGetAlarms(CM1_OT)
			 ||CompressorGetAlarms(CM1_LP_LOCK)||CompressorGetAlarms(CM1_HP_LOCK))
			{
				return false;
			}
			else if(ST_OFF == Comp[CM1].NewState )
			{
				if((0 == Comp[CM1].Command.Timing.StandStill.Minutes )&&(0 == Comp[CM1].Command.Timing.StandStill.Seconds ))
				{
					return true;
				}
				else
				{
					return false;
				}
			}
            else if (ST_START_SEQUENCE == Comp[CM1].NewState || ST_WAIT_PERMISSION == Comp[CM1].NewState )
            {
                return true;
            }
			else
			{
				return false;
			}

		case CM2:	
			if(CompressorGetAlarms(CM2_CBK)||CompressorGetAlarms(CM2_OT)
				||CompressorGetAlarms(CM2_LP_LOCK)||CompressorGetAlarms(CM2_HP_LOCK))
			{
				return false;
			}
			else if(ST_OFF == Comp[CM2].NewState)
			{
				if((0 == Comp[CM2].Command.Timing.StandStill.Minutes )&&(0 == Comp[CM2].Command.Timing.StandStill.Seconds ))
				{
					return true;
				}
				else
				{
					return false;
				}
			}
            else if (ST_START_SEQUENCE == Comp[CM2].NewState || ST_WAIT_PERMISSION == Comp[CM2].NewState )
            {
                return true;
            }
			else
			{
				return false;
			}
	}
}

/*************************************************************************
* Function Name	:	CompressorInPerm
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool CompressorPermProcess(void)
{
	bool result = false;
	static bool Permit_Set = false;

	if(GetGlobalCmd().Comp_Permision_Tms)
	{
        if (Comp[CM2].NewState==ST_WAIT_PERMISSION && !Permit_Set)
        {
            Comp[CM2].Start_Permit = true;
            Permit_Set = true;
        } 
        else if (Comp[CM1].NewState==ST_WAIT_PERMISSION && !Permit_Set)
        {
            Comp[CM1].Start_Permit = true;
            Permit_Set = true;
        }
	}
	else 
	{		
		Comp[CM1].Start_Permit = false;
        Comp[CM2].Start_Permit = false;
        Permit_Set = false;
	}

	return (result);
}

/*************************************************************************
* Function Name	:	CompressorCompOff
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool CompressorCompOff(BYTE Unit)
{
	bool result = false;

	return (result);
}

/*************************************************************************
* Function Name	:	CheckCompRunning
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool CheckCompRunning(tCompressorId Id)
{
	if(ST_ON  == Comp[Id].NewState)
	{
		return true;
	}
	else
	{
		return false;
	}
}

/*************************************************************************
* Function Name	:	CheckCompReadytoStop
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool CheckCompReadytoStop(tCompressorId Id)
{
	if(Comp[Id].NewState == ST_ON && 0 == Comp[Id].Command.Timing.Running.Minutes && 0 == Comp[Id].Command.Timing.Running.Seconds)
	{
		return true;
	}
	else
	{
		return false;
	}
}

/*************************************************************************
* Function Name	:	CompressorGetAlarms
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool CompressorGetAlarms(tCmAlmId Id)
{
	switch (Id)
	{
		case CM1_CBK:
			return (Comp[CM1].CircuitBreaker.Fault.Event?(true):(false));
		case CM1_OT:
			return (Comp[CM1].Klixon.Fault.Event?(true):(false));
		case CM1_OT_LOCK:
			return (Comp[CM1].Klixon.PermanetFault.Event?(true):(false));
		case CM1_LP_LOCK:
			return (Comp[CM1].LowPressureSwitch.PermanetFault.Event?(true):(false));
		case CM1_HP_LOCK:
			return (Comp[CM1].HighPressureSwitch.PermanetFault.Event?(true):(false));
		case CM1_LP:
			return (Comp[CM1].LowPressureSwitch.Fault.Event?(true):(false));
		case CM1_HP:
			return (Comp[CM1].HighPressureSwitch.Fault.Event?(true):(false));
		case CM1_FBK_L:
			return (Comp[CM1].ConnectorFBK.Fault.Event?(true):(false));
		case CM1_FBK_H:
			return (Comp[CM1].NoConnectorFBK.Fault.Event?(true):(false));
		case CM1_FB_SUC_LOCK:
			return (Comp[CM1].ConnectorFBK.PermanetFault.Event?(true):(false));
		case CM1_ANY_FLT:
			return (((Comp[CM1].CircuitBreaker.Fault.Event)||(Comp[CM1].Klixon.Fault.Event)
					||(Comp[CM1].HighPressureSwitch.PermanetFault.Event)||(Comp[CM1].LowPressureSwitch.PermanetFault.Event)
					||Comp[CM1].ConnectorFBK.PermanetFault.Event)?(true):(false));
		case CM2_CBK:
			return (Comp[CM2].CircuitBreaker.Fault.Event?(true):(false));
		case CM2_OT:
			return (Comp[CM2].Klixon.Fault.Event?(true):(false));
		case CM2_OT_LOCK:
			return (Comp[CM2].Klixon.PermanetFault.Event?(true):(false));
		case CM2_LP_LOCK:
			return (Comp[CM2].LowPressureSwitch.PermanetFault.Event?(true):(false));
		case CM2_HP_LOCK:
			return (Comp[CM2].HighPressureSwitch.PermanetFault.Event?(true):(false));
		case CM2_LP:
			return (Comp[CM2].LowPressureSwitch.Fault.Event?(true):(false));
		case CM2_HP:
			return (Comp[CM2].HighPressureSwitch.Fault.Event?(true):(false));
		case CM2_FBK_L:
			return (Comp[CM2].ConnectorFBK.Fault.Event?(true):(false));
		case CM2_FBK_H:
			return (Comp[CM2].NoConnectorFBK.Fault.Event?(true):(false));
		case CM2_FB_SUC_LOCK:
			return (Comp[CM2].ConnectorFBK.PermanetFault.Event?(true):(false));
		case CM2_ANY_FLT:
			return (((Comp[CM2].CircuitBreaker.Fault.Event)||(Comp[CM2].Klixon.Fault.Event)
					||(Comp[CM2].HighPressureSwitch.PermanetFault.Event)||(Comp[CM2].LowPressureSwitch.PermanetFault.Event)
					||Comp[CM2].ConnectorFBK.PermanetFault.Event)?(true):(false));
		default:
			return false;
	}
}

/*************************************************************************
* Function Name	:	CompressorSetPowerRequest
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CompressorSetPowerRequest (tCompressorId Id,tCommand cmd, tPower powerLevel)
{
	Comp[Id].Cmd = cmd;
	Comp[Id].powerLevel = (tPower)powerLevel;		
}

/*************************************************************************
* Function Name	:	GetCompressorProtectionTime
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
DWORD GetCompressorProtectionTime(tCompressorId Id, bool *TimeType)
{
	if(Comp[Id].NewState == ST_OFF)//Min Stop Time
	{
		*TimeType = false;
		return ((DWORD)Comp[Id].Command.Timing.StandStill.Minutes * 60000 + (DWORD)Comp[Id].Command.Timing.StandStill.Seconds * 1000);
	}
	else
	{
		*TimeType = true;
		return ((DWORD)Comp[Id].Command.Timing.Running.Minutes * 60000 + (DWORD)Comp[Id].Command.Timing.Running.Seconds * 1000);
	}
}

/*************************************************************************
* Function Name	:	CompressorGetCompSta
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE CompressorGetCompSta(tCompressorId Id)
{
	return (BYTE)(Comp[Id].NewState);
}

/*************************************************************************
* Function Name	:	CompressorManage_Comp
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CompressorManage_Comp(BYTE Percent, BYTE Redunce)
{
	DWORD runningTime[NUMBER_OF_COMPRESSORS] = {0};
	bool Ready2Start[NUMBER_OF_COMPRESSORS] = {false};
	bool Ready2Stop[NUMBER_OF_COMPRESSORS] = {false};
	bool Running[NUMBER_OF_COMPRESSORS] = {false};
	bool ReducePower_U1 = false;

	BYTE Cur_Unit1=0;

	runningTime[CM1] = GetWorkHourCounterTime(RH_CM1);
	runningTime[CM2] = GetWorkHourCounterTime(RH_CM2);

	Running[CM1]     = CheckCompRunning(CM1);
	Running[CM2]     = CheckCompRunning(CM2);


		if((COMP_STOP==Percent) || (2 == Redunce))
		{
			Saloon1_Level = STOP;
		}
		else if(Percent==0)
		{
			Saloon1_Level = PERCENT_0;
		}
		else
		{
			Saloon1_Level = (tPowerLevel)((Percent/25)+1);
			if((1 == Redunce) && (Saloon1_Level>PERCENT_50))
			{
				Saloon1_Level = PERCENT_50;
			}
		}
		
		if(Saloon1_Level > PERCENT_0)
		{
			if(b_Unit1SatProtecting)  
			{
				ReducePower_U1 = true;
				if(Saloon1_Level >= PERCENT_50)
				{
					Saloon1_Level = PERCENT_50;
				}				
			}			

		}
	
	/*******************************SALOON1*******************************************/

		Ready2Start[CM1] = CheckCompReadytoSart(CM1);
		Ready2Stop[CM1]  = CheckCompReadytoStop(CM1);
		if(Running[CM1])	
		{
			Cur_Unit1 += 1;
		}
		
		Ready2Start[CM2] = CheckCompReadytoSart(CM2);
		Ready2Stop[CM2]  = CheckCompReadytoStop(CM2);
		if(Running[CM2])	
		{
			Cur_Unit1 += 1;
		}
		
		switch (Saloon1_Level)
		{
			default:
			case STOP:
				CompressorSetPowerRequest(CM1, CMD_STOP , CM_OFF);
				CompressorSetPowerRequest(CM2, CMD_STOP , CM_OFF);

				break;

			case PERCENT_0:
				switch (Cur_Unit1)
				{
					case 0:
						CompressorSetPowerRequest(CM1, CMD_OFF , CM_OFF);
						CompressorSetPowerRequest(CM2, CMD_OFF , CM_OFF);
						break;
					case 1:
					case 2:
						if(Running[CM1])
						{
							if(Ready2Stop[CM1])
							{
								CompressorSetPowerRequest(CM1, CMD_OFF , CM_OFF);
							}
							else
							{
								CompressorSetPowerRequest(CM1, CMD_RUN , HALF_POWER);
							}
						}
						
						if(Running[CM2])
						{
							if(Ready2Stop[CM2])
							{
								CompressorSetPowerRequest(CM2, CMD_OFF , CM_OFF);
							}
							else
							{
								CompressorSetPowerRequest(CM2, CMD_RUN , HALF_POWER);
							}	
						}
						break;
				}
				break;

			case PERCENT_25:
			case PERCENT_50:
				switch (Cur_Unit1)
				{
					case 0:
						if(Ready2Start[CM1] && Ready2Start[CM2])
						{
							if(runningTime[CM1]<=runningTime[CM2])
							{
								CompressorSetPowerRequest(CM1, CMD_RUN , HALF_POWER);
							}
							else
							{
								CompressorSetPowerRequest(CM2, CMD_RUN , HALF_POWER);
							}
						}
						else if(Ready2Start[CM1])
						{
							CompressorSetPowerRequest(CM1, CMD_RUN , HALF_POWER);
						}
						else if(Ready2Start[CM2])
						{
							CompressorSetPowerRequest(CM2, CMD_RUN , HALF_POWER);
						}
						break;

					case 1:
						if(Running[CM1])
						{
							CompressorSetPowerRequest(CM1, CMD_RUN , HALF_POWER);
							CompressorSetPowerRequest(CM2, CMD_OFF , CM_OFF);

						}
						else if(Running[CM2])
						{
							CompressorSetPowerRequest(CM2, CMD_RUN , HALF_POWER);
							CompressorSetPowerRequest(CM1, CMD_OFF , CM_OFF);

						}
						break;

					case 2:
						if(Ready2Stop[CM1] && Ready2Stop[CM2])
						{
							if(runningTime[CM1]<=runningTime[CM2])
							{
								CompressorSetPowerRequest(CM1, CMD_RUN, HALF_POWER);
								CompressorSetPowerRequest(CM2, CMD_OFF, CM_OFF);
							}
							else
							{
								CompressorSetPowerRequest(CM2, CMD_RUN, HALF_POWER);
								CompressorSetPowerRequest(CM1, CMD_OFF, CM_OFF);
							}
						}
						else if(Ready2Stop[CM1])
						{
							CompressorSetPowerRequest(CM1, CMD_OFF, CM_OFF);
							CompressorSetPowerRequest(CM2, CMD_RUN, HALF_POWER);
						}
						else if(Ready2Stop[CM2])
						{
							CompressorSetPowerRequest(CM1, CMD_RUN, HALF_POWER);
							CompressorSetPowerRequest(CM2, CMD_OFF, CM_OFF);
						}
						else
						{
							if((1 == Redunce)||(ReducePower_U1 == true))
							{
								if(runningTime[CM1]<=runningTime[CM2])
								{
									CompressorSetPowerRequest(CM1, CMD_RUN, HALF_POWER);
									CompressorSetPowerRequest(CM2, CMD_STOP, CM_OFF);
								}
								else
								{							
									CompressorSetPowerRequest(CM1, CMD_STOP, CM_OFF);
									CompressorSetPowerRequest(CM2, CMD_RUN, HALF_POWER);
								}
							}
							else
							{
								CompressorSetPowerRequest(CM1, CMD_RUN, HALF_POWER);
								CompressorSetPowerRequest(CM2, CMD_RUN, HALF_POWER);
							}
						}
						break;
				}
				break;
			case PERCENT_75:
				switch (Cur_Unit1)
				{
					case 0:
					case 2:
						if(runningTime[CM1]<=runningTime[CM2])
						{
							CompressorSetPowerRequest(CM1, CMD_RUN, FULL_POWER);
							CompressorSetPowerRequest(CM2, CMD_RUN, HALF_POWER);
						}
						else
						{
							CompressorSetPowerRequest(CM2, CMD_RUN , FULL_POWER);
							CompressorSetPowerRequest(CM1, CMD_RUN, HALF_POWER);
						}
						break;

					case 1:
						if(Running[CM1])
						{
							CompressorSetPowerRequest(CM1, CMD_RUN , FULL_POWER);
							CompressorSetPowerRequest(CM2, CMD_RUN, HALF_POWER);
						}
						else if(Running[CM2])
						{
							CompressorSetPowerRequest(CM1, CMD_RUN , HALF_POWER);
							CompressorSetPowerRequest(CM2, CMD_RUN, FULL_POWER);
						}
						break;
				}				
				break;
			case PERCENT_100:
				CompressorSetPowerRequest(CM1, CMD_RUN , FULL_POWER);
				CompressorSetPowerRequest(CM2, CMD_RUN , FULL_POWER);
				break;

		}

}



/*************************************************************************
* Function Name	:	CompressorInhbCheck
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool CompressorInhbCheck(tCompressorId id)
{
	FLOAT	Fat,Rat;
	bool	result,Rat_ft;

	GetFatValue(&Fat);
	Rat_ft = GetRatValue(&Rat);
	switch (id)
	{
		default:
		case CM1:
			result = ((Fat < -10.0f) || (Fat > 55.0f) || Rat_ft || ACDPossibleLost()||!EvapAllowCooling() 
					|| CompressorGetAlarms(CM1_LP)||CompressorGetAlarms(CM1_LP_LOCK) 
					|| CompressorGetAlarms(CM1_HP)||CompressorGetAlarms(CM1_HP_LOCK) 
					|| CompressorGetAlarms(CM1_FBK_L)||CompressorGetAlarms(CM1_FB_SUC_LOCK)
					|| CondenserGetAlarms(COND1_ANY_FLT)|| EvapGetAlarms(SFM1_ANY_FLT)
					);
			break;
		case CM2:
			result = ((Fat < -10.0f) || (Fat > 55.0f) || Rat_ft || ACDPossibleLost()||!EvapAllowCooling() 
					|| CompressorGetAlarms(CM2_LP)||CompressorGetAlarms(CM2_LP_LOCK) 
					|| CompressorGetAlarms(CM2_HP)||CompressorGetAlarms(CM2_HP_LOCK) 
					|| CompressorGetAlarms(CM2_FBK_L)||CompressorGetAlarms(CM2_FB_SUC_LOCK)
					|| CondenserGetAlarms(COND1_ANY_FLT)|| EvapGetAlarms(SFM1_ANY_FLT)
							 );
			break;
	}
	return result;
}



/*************************************************************************
* Function Name	:	CompressorGetCompEnable
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool CompressorGetCompEnable(void)
{
	if (CompressorInhbCheck(CM1)&&CompressorInhbCheck(CM2))
	{
		return false;
	}
	else if(Saloon1_Level<=PERCENT_0 && Comp[CM1].NewState==ST_OFF &&Comp[CM2].NewState==ST_OFF)
	{
		return false;
	}
	else 
	{
		return true;
	}	
}

/*************************************************************************
* Function Name	:	GetUnit1SatProtecting
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetUnit1SatProtecting(void)
{
	return b_Unit1SatProtecting;
}


/*************************************************************************
* Function Name	:	CompressorsTimeManagement
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CompressorsTimeManagement(void)
{
	BYTE CompIndx;
	
	UpdateCompressors();
	
	if (FaultReset()!=DISABLE)
	{
		ResetFaultsCompressors();
	}
	else
	{
		for(CompIndx=0; CompIndx < NUMBER_OF_COMPRESSORS; CompIndx++)
		{

			FBKFaultDetect(DISABLE,ENABLE,Comp[CompIndx].Command.Output,Comp[CompIndx].RealDO,&Comp[CompIndx].ConnectorFBK,&Comp[CompIndx].NoConnectorFBK, CompFBKFaultTime);
			SetElementPermanentFault(&Comp[CompIndx].ConnectorFBK,CompFBKRetryCount,30,0);

			UpdateTimer(&Comp[CompIndx].Command.Timing.StandStill);
			UpdateTimer(&Comp[CompIndx].Command.Timing.Running);
			UpdateTimer(&Comp[CompIndx].HighPressureSwitch.PermanetFault.Timer);
			UpdateTimer(&Comp[CompIndx].LowPressureSwitch.PermanetFault.Timer);
			UpdateTimer(&Comp[CompIndx].ConnectorFBK.PermanetFault.Timer);
			UpdateTimer(&Comp[CompIndx].Klixon.PermanetFault.Timer);
		}	
		//CompressorCircuitBreakerFaults();	
		//CompressorKlixonFault();
		CompressorPresssureSwitchFaults();
		CompressorPermProcess();

	}
}
/*************************************************************************
* Function Name	:	ResetFaultsCompressors
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void ResetFaultsCompressors(void)
{
	tCompressorId CompIndx;
	
	for(CompIndx = CM1; CompIndx < NUMBER_OF_COMPRESSORS; CompIndx++)
	{
		ClearFaultCounters(&Comp[CompIndx].LowPressureSwitch.Fault);
		ClearFaultCounters(&Comp[CompIndx].HighPressureSwitch.Fault);
		ClearFaultCounters(&Comp[CompIndx].Klixon.Fault);
		ClearFaultCounters(&Comp[CompIndx].CircuitBreaker.Fault);
		
		ClearPermanetFaultCounters(&Comp[CompIndx].LowPressureSwitch.PermanetFault);
		ClearPermanetFaultCounters(&Comp[CompIndx].HighPressureSwitch.PermanetFault);
		ClearPermanetFaultCounters(&Comp[CompIndx].ConnectorFBK.PermanetFault);
		ClearPermanetFaultCounters(&Comp[CompIndx].Klixon.PermanetFault);
		ClearPermanetFaultCounters(&Comp[CompIndx].CircuitBreaker.PermanetFault);
			
		Comp[CompIndx].LowPressureSwitch.Fault.Event = DISCONNECT;
		Comp[CompIndx].HighPressureSwitch.Fault.Event = DISCONNECT;
		Comp[CompIndx].ConnectorFBK.Fault.Event = DISCONNECT;
		Comp[CompIndx].Klixon.Fault.Event = DISCONNECT;
		Comp[CompIndx].CircuitBreaker.Fault.Event = DISCONNECT;

		Comp[CompIndx].LowPressureSwitch.Fault.PreviousEvent = DISCONNECT;
		Comp[CompIndx].HighPressureSwitch.Fault.PreviousEvent = DISCONNECT;
		Comp[CompIndx].ConnectorFBK.Fault.PreviousEvent = DISCONNECT;
		Comp[CompIndx].Klixon.Fault.PreviousEvent = DISCONNECT;
		Comp[CompIndx].CircuitBreaker.Fault.PreviousEvent = DISCONNECT;
		
		Comp[CompIndx].LowPressureSwitch.PermanetFault.Event = DISCONNECT;
		Comp[CompIndx].HighPressureSwitch.PermanetFault.Event = DISCONNECT;
		Comp[CompIndx].ConnectorFBK.PermanetFault.Event = DISCONNECT;
		Comp[CompIndx].Klixon.PermanetFault.Event = DISCONNECT;
		Comp[CompIndx].CircuitBreaker.PermanetFault.Event = DISCONNECT;
		
		ResetElementFault(&Comp[CompIndx].LowPressureSwitch,0);
		ResetElementFault(&Comp[CompIndx].HighPressureSwitch,0);
		ResetElementFault(&Comp[CompIndx].ConnectorFBK,0);
		ResetElementFault(&Comp[CompIndx].Klixon,0);
		ResetElementFault(&Comp[CompIndx].CircuitBreaker,0);	
	}	
}



/*************************************************************************
* Function Name	:	CompressorLoadParameters
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void CompressorLoadParameters(void)
{
	static bool ParmInited = false;
	
	if(ParamIsParamValueChange() || !ParmInited)
	{
		ParmInited =true;
		
		CompOTFaultTime = 5;
		CompCBFaultTime = 10;
		CompHLRetryCount= 6;
		CompHLRetryTime= 60;
		CompHLRecTime = 5;
		CompFBKFaultTime = 5;
		CompFBKRetryCount = 6;
		
		CompStopTime   =  (DWORD)ParamGet(PRM_COMPRESSOR_OFF_TIME_S); //30
		CompRunningTime = (DWORD)ParamGet(PRM_COMPRESSOR_ON_TIME_S); //180
	}

}
/*************************************************************************
* Function Name	:	UpdateCompressors
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void UpdateCompressors(void)
{
	bool Aux_Lps,Aux_Hps,Aux_Fbk;
	static BYTE CompRetryCnt[2];

	Comp[CM1].CircuitBreaker.Input		=	ENABLE;
	Comp[CM1].ConnectorFBK.Input		=	((GetDigitalInput(DI_CM1_FBK) == true)?(ENABLE):(DISABLE));
	Comp[CM1].Klixon.Input				=	(ENABLE);
	if(Comp[CM1].RealDO)
	{
        Aux_Lps = GetDigitalInput(DI_LPS1);
        Aux_Hps = GetDigitalInput(DI_HPS1);
        Aux_Fbk = GetDigitalInput(DI_CM1_FBK);

		if (Aux_Lps||Aux_Hps||Aux_Fbk)
		{
			Comp[CM1].LowPressureSwitch.Input = ENABLE;
		}
		else 
		{
			Comp[CM1].LowPressureSwitch.Input = DISABLE;
		}
		
		if (Aux_Hps|| Aux_Fbk || !Aux_Lps)
		{
			Comp[CM1].HighPressureSwitch.Input = ENABLE;
		}
		else
		{
			Comp[CM1].HighPressureSwitch.Input = DISABLE;
		}
		
		if (!Aux_Hps|| Aux_Fbk ||!Aux_Lps || !GetDigitalInput(DI_CFM_FBK))
		{
			Comp[CM1].ConnectorFBK.Input = ENABLE;
		}
		else 
		{
			Comp[CM1].ConnectorFBK.Input = DISABLE;
		}
	}
	else
	{
		Comp[CM1].HighPressureSwitch.Input	= ENABLE;
		Comp[CM1].LowPressureSwitch.Input =	ENABLE;
        Comp[CM1].ConnectorFBK.Input = DISABLE;
	}
	
	Comp[CM2].CircuitBreaker.Input			=	(ENABLE);
	Comp[CM2].ConnectorFBK.Input			=	((GetDigitalInput(DI_CM2_FBK) == true)?(ENABLE):(DISABLE));
	Comp[CM2].Klixon.Input					=	(ENABLE);
	if(Comp[CM2].RealDO)
	{
        Aux_Lps = GetDigitalInput(DI_LPS2);
        Aux_Hps = GetDigitalInput(DI_HPS2);
        Aux_Fbk = GetDigitalInput(DI_CM2_FBK);

		if (Aux_Lps||Aux_Hps||Aux_Fbk)
		{
			Comp[CM2].LowPressureSwitch.Input = ENABLE;
		}
		else 
		{
			Comp[CM2].LowPressureSwitch.Input = DISABLE;
		}
		
		if (Aux_Hps|| Aux_Fbk || !Aux_Lps)
		{
			Comp[CM2].HighPressureSwitch.Input = ENABLE;
		}
		else
		{
			Comp[CM2].HighPressureSwitch.Input = DISABLE;
		}
		
		if (!Aux_Hps|| Aux_Fbk ||!Aux_Lps || !GetDigitalInput(DI_CFM_FBK))
		{
			Comp[CM2].ConnectorFBK.Input = ENABLE;
		}
		else 
		{
			Comp[CM2].ConnectorFBK.Input = DISABLE;
		}
	}
	else
	{
		Comp[CM2].HighPressureSwitch.Input	= ENABLE;
		Comp[CM2].LowPressureSwitch.Input =	ENABLE;
        Comp[CM2].ConnectorFBK.Input = DISABLE;
	}
	
	
	if(Comp[CM1].ConnectorFBK.Fault.Event && !Comp[CM1].ConnectorFBK.PermanetFault.Event)
	{
		CompRetryCnt[CM1]++;
		
		if(CompRetryCnt[CM1]<10)
		{
			CM_Out[CM1] = false;
		}
		else if (CompRetryCnt[CM1] >= 10)
		{
			ResetElementFault(&Comp[CM1].ConnectorFBK,0);	
			CompRetryCnt[CM1] = 0;
		}
	}
	else
	{
		CM_Out[CM1] = Comp[CM1].Command.Output;
        CompRetryCnt[CM1] = 0;
	}
	SetDigitalOutput(DO_CM1,  CM_Out[CM1]);
	SetDigitalOutput(DO_LLV1, Comp[CM1].Out_LLV);
	
	if(Comp[CM2].ConnectorFBK.Fault.Event && !Comp[CM2].ConnectorFBK.PermanetFault.Event)
	{
		CompRetryCnt[CM2]++;
		
		if(CompRetryCnt[CM2]<10)
		{
			CM_Out[CM2] = false;
		}
		else if (CompRetryCnt[CM2] >= 10)
		{
			ResetElementFault(&Comp[CM2].ConnectorFBK,0);	
			CompRetryCnt[CM2] = 0;
		}
	}
	else
	{
		CM_Out[CM2] = Comp[CM2].Command.Output;
        CompRetryCnt[CM2] = 0;
	}
	SetDigitalOutput(DO_CM2,  CM_Out[CM2]);
	SetDigitalOutput(DO_LLV2, Comp[CM2].Out_LLV);
	

	Comp[CM1].RealDO = ((GetDigitalOutput(DO_CM1)== true)? ENABLE:DISABLE);
	Comp[CM2].RealDO = ((GetDigitalOutput(DO_CM2)== true)? ENABLE:DISABLE);	
}

/*************************************************************************
* Function Name	:	CompressorCircuitBreakerFaults
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void CompressorCircuitBreakerFaults(void)
{
	BYTE CompIndx;

	for(CompIndx=0; CompIndx < NUMBER_OF_COMPRESSORS; CompIndx++)
	{
		if(Comp[CompIndx].CircuitBreaker.Input == DISABLE)
		{
			SetElementFault(&Comp[CompIndx].CircuitBreaker, CompCBFaultTime);
		}
		else
		{
			ResetElementFault(&Comp[CompIndx].CircuitBreaker, 5);
		}
	}
}

/*************************************************************************
* Function Name	:	CompressorKlixonFault
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void CompressorKlixonFault(void)
{ 
	BYTE CompIndx;
		
	for(CompIndx=0; CompIndx < NUMBER_OF_COMPRESSORS; CompIndx++)
	{
		if(Comp[CompIndx].Klixon.Input == DISABLE)
		{
			SetElementFault(&Comp[CompIndx].Klixon, CompOTFaultTime);
			SetElementPermanentFault(&Comp[CompIndx].Klixon,CompHLRetryTime,CompHLRetryTime,0);   // 
		}
		else
		{
			ResetElementFault(&Comp[CompIndx].Klixon,300);
		}
	}
}

/*************************************************************************
* Function Name	:	CompressorPresssureSwitchFaults
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void CompressorPresssureSwitchFaults(void)
{
	BYTE CompIndx;
	
	if(ENABLE)
	{	
		for(CompIndx=0; CompIndx < NUMBER_OF_COMPRESSORS; CompIndx++)
		{
			if(Comp[CompIndx].RealDO)
			{
				if((Comp[CompIndx].HighPressureSwitch.Input)&&(!Comp[CompIndx].LowPressureSwitch.Input))
				{
					SetElementFault(&Comp[CompIndx].LowPressureSwitch,CompHLRecTime);
					SetElementPermanentFault(&Comp[CompIndx].LowPressureSwitch,CompHLRetryCount,CompHLRetryTime,0);
				}
				else 
				{
					ResetElementFault(&Comp[CompIndx].LowPressureSwitch,20); 
				}
			}
			else if(Comp[CompIndx].LowPressureSwitch.Input)
			{
				ResetElementFault(&Comp[CompIndx].LowPressureSwitch,20); 				
			}
			
			if(Comp[CompIndx].RealDO)
			{	
				if (!Comp[CompIndx].HighPressureSwitch.Input) 
				{
					SetElementFault(&Comp[CompIndx].HighPressureSwitch,CompHLRecTime);
					SetElementPermanentFault(&Comp[CompIndx].HighPressureSwitch,CompHLRetryCount,CompHLRetryTime,0);   // 6, 60mins
				}
				else
				{
					ResetElementFault(&Comp[CompIndx].HighPressureSwitch,20);
				}
			}
			else if(Comp[CompIndx].HighPressureSwitch.Input)
			{
				ResetElementFault(&Comp[CompIndx].HighPressureSwitch,20); 
			}
		}
	}
}

//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
