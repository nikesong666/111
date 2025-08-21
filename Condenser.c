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
#define COND_DELAY_STOP_TIME  (5000)


/****************************************************************************
    Variables
****************************************************************************/
static SetTimerTypeDef				Condenser_StopDelay[NUM_OF_COND];
static CondenserTypeDef 			Condenser[NUM_OF_COND];
static DWORD									CondCBFaultTime = 0;
static DWORD									CondOTFaultTime = 0;
static DWORD									CondFBKFaultTime = 0;
static DWORD									CondFBKRetryCount = 0;
static DWORD									CondFBKRetryTime = 0;
static BYTE										CondRetryCnt[NUM_OF_COND] = {0};
static SetTimerTypeDef      Tmr_CondFbkConfirm;

/*************************************************************************
**		Function																													**
*************************************************************************/
void CondenserInit(void);
void ResetCondenserFaults(void);
void CondenserProcess(void);
void CondenserManage(tCondenserId id, tCapability request);
bool CondenserGetRunStatus(tCondenserId id);
bool CondenserGetAlarms(tCondAlarms Id);
void CondenserTimeManagement(void);

/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/
static void UpdateCondenser(void);
static void CondenserCircuitBreakerFaults(void);
static void CondenserThermostatFaults(void);
static void CondenserLoadParameters (void); 
/*************************************************************************
* Function Name	:	CondenserInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CondenserInit(void)
{
	BYTE CondIndx;
    
	for(CondIndx = COND1; CondIndx < NUM_OF_COND; CondIndx++)
	{
		Condenser[CondIndx].NewState			= DISABLE;
		Condenser[CondIndx].Command.Output = DISABLE;
		
		ClearFaultCounters(&Condenser[CondIndx].ConnectorFBK.Fault);
		ClearFaultCounters(&Condenser[CondIndx].NoConnectorFBK.Fault);
		ClearFaultCounters(&Condenser[CondIndx].CircuitBreaker.Fault);	
		ClearPermanetFaultCounters(&Condenser[CondIndx].ConnectorFBK.PermanetFault);		
		
		ResetElementFault(&Condenser[CondIndx].ConnectorFBK,0);
		ResetElementFault(&Condenser[CondIndx].NoConnectorFBK,0);
		ResetElementFault(&Condenser[CondIndx].CircuitBreaker,0);
	}

	CondenserLoadParameters();
}

/*************************************************************************
* Function Name	:	ResetCondenserFaults
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void ResetCondenserFaults(void)
{
	BYTE CondIndx;
    
	for(CondIndx = COND1; CondIndx < NUM_OF_COND; CondIndx++)
	{		
		ClearFaultCounters(&Condenser[CondIndx].ConnectorFBK.Fault);
		ClearFaultCounters(&Condenser[CondIndx].NoConnectorFBK.Fault);
		//ClearFaultCounters(&Condenser[CondIndx].CircuitBreaker.Fault);

		ClearPermanetFaultCounters(&Condenser[CondIndx].ConnectorFBK.PermanetFault);		
		ClearPermanetFaultCounters(&Condenser[CondIndx].NoConnectorFBK.PermanetFault);	
		//ClearPermanetFaultCounters(&Condenser[CondIndx].CircuitBreaker.PermanetFault);	


		Condenser[CondIndx].ConnectorFBK.Fault.Event = DISCONNECT;
		Condenser[CondIndx].NoConnectorFBK.Fault.Event = DISCONNECT;
		//Condenser[CondIndx].CircuitBreaker.Fault.Event = DISCONNECT;

	
		Condenser[CondIndx].ConnectorFBK.Fault.PreviousEvent = DISCONNECT;
		Condenser[CondIndx].NoConnectorFBK.Fault.PreviousEvent = DISCONNECT;
		//Condenser[CondIndx].CircuitBreaker.Fault.PreviousEvent = DISCONNECT;

		
		Condenser[CondIndx].ConnectorFBK.PermanetFault.Event = DISCONNECT;
		Condenser[CondIndx].NoConnectorFBK.PermanetFault.Event = DISCONNECT;
		//Condenser[CondIndx].CircuitBreaker.PermanetFault.Event = DISCONNECT;

		ResetElementFault(&Condenser[CondIndx].ConnectorFBK,0);
		ResetElementFault(&Condenser[CondIndx].NoConnectorFBK,0);
		//ResetElementFault(&Condenser[CondIndx].CircuitBreaker,0);
	}

}

/*************************************************************************
* Function Name	:	CondenserProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CondenserProcess(void)
{
	CondenserLoadParameters();
	Condenser[COND1].Command.Output = Condenser[COND1].NewState;
}

/*************************************************************************
* Function Name	:	CondenserManage
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CondenserManage(tCondenserId id, tCapability request)
{
	bool b_inhibt= false;
	static tCapability Cur = CAP_OFF;

	if(EvapGetAlarms(SFM1_ANY_FLT)||!EvapAllowCooling())
	{
		b_inhibt = true;
	}

	if (request >= NUMBER_OF_CAPABLITY_LEVELS || b_inhibt)
	{
		request = CAP_OFF;
	}

	if(request == CAP_AUTO)
	{	
		if(!CompressorGetCompEnable())
		{
			Cur = CAP_OFF;
		}
		else
		{
			Cur = FULL_CAPABLITY;						
		}
		request = Cur;
	}

	switch (request)
	{
		default:
		case CAP_OFF:
			Condenser[COND1].NewState = DISABLE;
		break;
		case FULL_CAPABLITY:
			Condenser[COND1].NewState = ENABLE;
			break;
	}
}

/*************************************************************************
* Function Name	:	CondenserGetRunStatus
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool CondenserGetRunStatus(tCondenserId id)
{
	if(id == COND1)
	{
		if(GetDigitalInput(DI_CFM_FBK))
		{
			return true;
		}
		else
		{
			return false;
		}
	}
	else
	{
		return false;
	}
}
/*************************************************************************
* Function Name	:	CondenserGetAlarms
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool CondenserGetAlarms(tCondAlarms Id)
{
	switch(Id)
	{
		default:
		case COND1_CBK:
			return (Condenser[COND1].CircuitBreaker.Fault.Event?(true):(false));
		case COND1_FBK_L:
			return (Condenser[COND1].ConnectorFBK.Fault.Event?(true):(false));
		case COND1_FBK_H:
			return (Condenser[COND1].NoConnectorFBK.Fault.Event?(true):(false));
		case COND1_FB_SUC_LOCK:
			return (Condenser[COND1].ConnectorFBK.PermanetFault.Event?(true):(false));
		case COND1_OT:
			return (Condenser[COND1].Thermostat.Fault.Event?(true):(false));
        case COND1_FBK_CONFIRM:
            return(Condenser[COND1].FBkConfirmFault.Event?(true):(false));			
		case COND1_ANY_FLT:
			return ((Condenser[COND1].CircuitBreaker.Fault.Event || Condenser[COND1].Thermostat.Fault.Event
				  ||Condenser[COND1].FBkConfirmFault.Event)?(true):(false));
	}
}

/*************************************************************************
* Function Name	:	CondenserTimeManagement
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CondenserTimeManagement(void)
{
	UpdateCondenser();

	if(FaultReset()!=DISABLE)
	{
		ResetCondenserFaults();
	}
	else
	{
		CondenserCircuitBreakerFaults();
		CondenserThermostatFaults();
		FBKFaultDetect(DISABLE,ENABLE,Condenser[COND1].Command.Output,Condenser[COND1].RealDO,&Condenser[COND1].ConnectorFBK,&Condenser[COND1].NoConnectorFBK, CondFBKFaultTime);
		SetElementPermanentFault(&Condenser[COND1].ConnectorFBK,CondFBKRetryCount,CondFBKRetryTime,0);	
		UpdateTimer(&Condenser[COND1].ConnectorFBK.PermanetFault.Timer);
	}	
}

/*************************************************************************
* Function Name	:	UpdateCondenser
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void UpdateCondenser(void)
{
	Condenser[COND1].ConnectorFBK.Input 	= ((GetDigitalInput(DI_CFM_FBK)== true)?(ENABLE):(DISABLE));
	Condenser[COND1].CircuitBreaker.Input 	= ((GetDigitalInput(DI_CFM_CB)== true)?(ENABLE):(DISABLE));
	Condenser[COND1].Thermostat.Input 		= ((GetDigitalInput(DI_CFM_OT)== true)?(ENABLE):(DISABLE));
    if (EvapGetAlarms(SFM1_NMOR_FBK_LOCK)&&!EvapFbkConfirmed())
    {
        
    }
	else if(Condenser[COND1].ConnectorFBK.Fault.Event && !Condenser[COND1].ConnectorFBK.PermanetFault.Event)
	{
		CondRetryCnt[COND1]++;
		
		if(CondRetryCnt[COND1]<10)
		{
			SetDigitalOutput(DO_CFM, false);
		}
		else if (CondRetryCnt[COND1] >= 10)
		{
			ResetElementFault(&Condenser[COND1].ConnectorFBK,0);	
			CondRetryCnt[COND1] = 0;
		}
		else
		{
			SetDigitalOutput(DO_CFM, Condenser[COND1].Command.Output);
		}
        SetTimeout(&Tmr_CondFbkConfirm,120000);
	}
	else if (Condenser[COND1].ConnectorFBK.PermanetFault.Event &&!Condenser[COND1].Fbk_Confirmed)
    {
        if (GetDigitalInput(DI_CM1_FBK) || GetDigitalInput(DI_CM2_FBK))
        {
            ResetAnalogFault(&Condenser[COND1].FBkConfirmFault,5);
        }
        else if (GetDigitalOutput(DO_CM1) || GetDigitalOutput(DO_CM2))       
        {
            SetAnalogFault(&Condenser[COND1].FBkConfirmFault,10);    
        }      

        if (Expired(&Tmr_CondFbkConfirm) || Condenser[COND1].FBkConfirmFault.Counter[RESET]>5 || Condenser[COND1].FBkConfirmFault.Event)
        {
            Condenser[COND1].Fbk_Confirmed = true;
        }   
    }
    else
	{	
		SetDigitalOutput(DO_CFM, Condenser[COND1].Command.Output);
        SetTimeout(&Tmr_CondFbkConfirm,120000);
	}	
	Condenser[COND1].RealDO = ((GetDigitalOutput(DO_CFM)== true)? ENABLE:DISABLE);	
}

/*************************************************************************
* Function Name	:	CondenserCircuitBreakerFaults
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CondenserCircuitBreakerFaults(void)
{ 
	BYTE CondIndx;
	
	for(CondIndx=0;CondIndx < NUM_OF_COND;CondIndx++)
	{
		if(Condenser[CondIndx].CircuitBreaker.Input == DISABLE)
		{
			SetElementFault(&Condenser[CondIndx].CircuitBreaker,CondCBFaultTime);
		}
		else
		{
			ResetElementFault(&Condenser[CondIndx].CircuitBreaker,5);
		}		
	}
}
/*************************************************************************
* Function Name	:	CondAllowComp
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool CondAllowComp(void)
{
    if (Condenser[COND1].ConnectorFBK.Input)
    {
        return (true);
    }
    else if (Condenser[COND1].ConnectorFBK.PermanetFault.Event)
    {
        return (true);
    }
    else
    {
        return false;
    }
}
/*************************************************************************
* Function Name	:	CondenserThermostatFaults
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CondenserThermostatFaults(void)
{ 
	BYTE CondIndx;
	
	for(CondIndx=0;CondIndx < NUM_OF_COND;CondIndx++)
	{
		if(Condenser[CondIndx].Thermostat.Input == DISABLE)
		{
			SetElementFault(&Condenser[CondIndx].Thermostat,CondOTFaultTime);
		}
		else
		{
			ResetElementFault(&Condenser[CondIndx].Thermostat,5);
		}
			
	}
}
/*************************************************************************
* Function Name	:	CondenserLoadParameters
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void CondenserLoadParameters(void)
{
	static bool ParmInited = false;

	if(ParamIsParamValueChange()||!ParmInited)
	{
		ParmInited = true;
		CondCBFaultTime = 10;
		CondOTFaultTime = 10;
#if NDEBUG
		CondFBKFaultTime = ParamGet(PRM_FEEDBACK_ALARM_ACK_TIME_MS)/1000.0f; //10 
#else	
		CondFBKFaultTime = 10.0f;
#endif
		CondFBKRetryCount = 6 /* */;
		CondFBKRetryTime = 10 /* */;

	}
}
//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
