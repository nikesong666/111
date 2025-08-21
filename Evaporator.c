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
static SetTimerTypeDef		EmrDelay[NUMBER_OF_SFM];
static SetTimerTypeDef		NormDelay[NUMBER_OF_SFM];
static SetTimerTypeDef		EFM_StartUpTime[NUMBER_OF_SFM];
static SetTimerTypeDef		EFM_EndUpTime[NUMBER_OF_SFM];
static EvaporatorTypeDef	Evaporator[NUMBER_OF_SFM];
static tEvapSpeed 			Cmd_Req[NUMBER_OF_SFM];
static BYTE  				EvapRetryCnt[NUMBER_OF_SFM][NUMBER_OF_SPEED] = {0};
static DWORD				EvapFBKFaultTime = 0;
static DWORD				EvapCBFaultTime = 0; 
static DWORD				EvapOTFaultTime = 0; 
static DWORD				EvapFBKRetryCount = 0;
static DWORD				EvapFBKRetryTime = 0;
static DWORD				EvapFBKDisconectTime = 0;
static bool 				EFM_StartUp[NUMBER_OF_SFM] = {false};
static bool 				Pre_EFM_StartUp[NUMBER_OF_SFM] = {false};
static SetTimerTypeDef      Tmr_AllowCooling;
static SetTimerTypeDef      Tmr_FbkConfirm;

//static bool				EvapSimEn[NUMBER_OF_SFM];

/*************************************************************************
**		Function																													**
*************************************************************************/
void EvaporatorInit (void);
void ResetEvaporatorFaults(void);
void EvaporatorProcess (void);
void SetEvapSpeedRequest (tSFMId id, tEvapSpeed request);
bool EvapGetAlarms(tEvapAlarmsID id);
void EvaporatorTimeManagement(void);

/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/
static void UpdateEvaporator(void);
static void EvaporatorLoadParameters (void);
static void EvaporatorCircuitBreakerFaults(void);
static void EvaporatorThermostatFaults(void);

/*************************************************************************
* Function Name	:	EvaporatorInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void EvaporatorInit (void)
{
	BYTE EvapIndx,FbkIndx;

	EvaporatorLoadParameters();
	
	for(EvapIndx=0; EvapIndx < NUMBER_OF_SFM; EvapIndx++)
	{
		// Reset Counters
		for(FbkIndx=0;FbkIndx< NUMBER_OF_SPEED;FbkIndx++)
		{
			Evaporator[EvapIndx].Command[FbkIndx].Output = DISABLE;
			ClearFaultCounters(&Evaporator[EvapIndx].ConnectorFBK[FbkIndx].Fault);
			ClearFaultCounters(&Evaporator[EvapIndx].NoConnectorFBK[FbkIndx].Fault);
			ClearPermanetFaultCounters(&Evaporator[EvapIndx].ConnectorFBK[FbkIndx].PermanetFault);
		}
		ClearFaultCounters(&Evaporator[EvapIndx].CircuitBreaker.Fault);
		SetTimeout(&EFM_StartUpTime[EvapIndx],0);
		SetTimeout(&EFM_EndUpTime[EvapIndx],0);
	}
		
	SetTimeout(&EmrDelay[SFM1],  0);
	SetTimeout(&NormDelay[SFM1], 0);	
    SetTimeout(&Tmr_AllowCooling, 5000);
}
/*************************************************************************
* Function Name	:	ResetEvaporatorFaults
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void ResetEvaporatorFaults (void)
{
	BYTE EvapIndx,FbkIndx;

	for(EvapIndx=0;EvapIndx < NUMBER_OF_SFM; EvapIndx++)
	{
		for(FbkIndx=0;FbkIndx< NUMBER_OF_SPEED;FbkIndx++)
		{
			ClearFaultCounters(&Evaporator[EvapIndx].ConnectorFBK[FbkIndx].Fault);
			ClearFaultCounters(&Evaporator[EvapIndx].NoConnectorFBK[FbkIndx].Fault);
			
			ClearPermanetFaultCounters(&Evaporator[EvapIndx].ConnectorFBK[FbkIndx].PermanetFault);
			ClearPermanetFaultCounters(&Evaporator[EvapIndx].NoConnectorFBK[FbkIndx].PermanetFault);
			
			ResetElementFault(&Evaporator[EvapIndx].ConnectorFBK[FbkIndx],0);
			ResetElementFault(&Evaporator[EvapIndx].NoConnectorFBK[FbkIndx],0);
		}	
		ClearPermanetFaultCounters(&Evaporator[SFM1].Emg_Inv_Fbk.PermanetFault);
		ResetElementFault(&Evaporator[SFM1].Emg_Inv_Fbk,0);	
	}

}

/*************************************************************************
* Function Name	:	EvaporatorProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void EvaporatorProcess(void)
{
	EvaporatorLoadParameters();

	switch (Cmd_Req[SFM1])
	{
	case EFM_STOP:
	default:
		SetTimeout(&NormDelay[SFM1],10000);
		Evaporator[SFM1].Command[NORM].Output = DISABLE;
		Evaporator[SFM1].Command[EMER].Output = DISABLE;
		Evaporator[SFM1].Emg_On = false;
        SetTimeout(&Tmr_AllowCooling,5000);
		break;

	case EFM_EMER:
		SetTimeout(&EmrDelay[SFM1],10000);
        SetTimeout(&Tmr_AllowCooling,5000);
		
		if(Expired(&NormDelay[SFM1]))
		{
			Evaporator[SFM1].Command[NORM].Output = DISABLE;
			Evaporator[SFM1].Command[EMER].Output = ENABLE;
			Evaporator[SFM1].Emg_On = true;
		}
		else if (GetTimeout(&NormDelay[SFM1])<8000)
		{
			Evaporator[SFM1].Command[NORM].Output = DISABLE;
			Evaporator[SFM1].Command[EMER].Output = ENABLE;
			Evaporator[SFM1].Emg_On = false;
		}
		else
		{
			Evaporator[SFM1].Command[NORM].Output = DISABLE;
			Evaporator[SFM1].Command[EMER].Output = DISABLE;
			Evaporator[SFM1].Emg_On = false;
		}
		break;

	case EFM_NORMAL:
		SetTimeout(&NormDelay[SFM1],10000);
		if(Expired(&EmrDelay[SFM1]))
		{
			Evaporator[SFM1].Command[NORM].Output = ENABLE;
			Evaporator[SFM1].Command[EMER].Output = DISABLE;
		}
		else if(GetTimeout(&EmrDelay[SFM1])<2000)
		{
			Evaporator[SFM1].Command[NORM].Output = DISABLE;
			Evaporator[SFM1].Command[EMER].Output = DISABLE;
		}
		else
		{
			Evaporator[SFM1].Command[NORM].Output = DISABLE;
			Evaporator[SFM1].Command[EMER].Output = ENABLE;
		}
		Evaporator[SFM1].Emg_On = false;
		break;
	} 
}

/*************************************************************************
* Function Name	:	SetEvapSpeedRequest
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void SetEvapSpeedRequest(tSFMId id,tEvapSpeed request)
{
	if (request >= NUMBER_OF_EFM_SPEED) 
	{
		request = EFM_STOP;
	}

	if(request == EFM_STOP )
	{
		Cmd_Req[id] = EFM_STOP;
	}
	else 
	{
		if(EFM_EMER == request)
		{
			Cmd_Req[id] = EFM_EMER;
		}
		else if(EFM_NORMAL == request)
		{

			Cmd_Req[id] = EFM_NORMAL;
		}
	}
}


/*************************************************************************
* Function Name	:	EvapAllowCooling
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool EvapAllowCooling(void)
{
    return(Expired(&Tmr_AllowCooling));
}

/*************************************************************************
* Function Name	:	EvapAllowCooling
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool EvapFbkConfirmed(void)
{
    return(Expired(&Tmr_FbkConfirm));
}
/*************************************************************************
* Function Name	:	EvapGetAlarms
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool EvapGetAlarms(tEvapAlarmsID id)
{
	switch (id)
	{
		case SFM1_CB:
			return (Evaporator[SFM1].CircuitBreaker.Fault.Event?(true):(false));	
		case SFM1_OT:
			return (Evaporator[SFM1].Thermostat.Fault.Event?(true):(false));					
		case SFM1_FBK_NORM:
			return (Evaporator[SFM1].ConnectorFBK[NORM].Fault.Event?(true):(false));
		case SFM1_FBK_EMG:
			return (Evaporator[SFM1].ConnectorFBK[EMER].Fault.Event?(true):(false));		
		case SFM1_NMOR_FBK_LOCK:
			return (Evaporator[SFM1].ConnectorFBK[NORM].PermanetFault.Event?(true):(false));
		case SFM1_EMG_FBK_LOCK:
			return (Evaporator[SFM1].ConnectorFBK[EMER].PermanetFault.Event?(true):(false));	
		case INV_FLT:
			return (Evaporator[SFM1].Emg_Inv_Fbk.Fault.Event?(true):(false));
		case INV_FLT_LOCK:		
			return (Evaporator[SFM1].Emg_Inv_Fbk.PermanetFault.Event?(true):(false));
		case SFM1_ANY_FLT:
			return ((Evaporator[SFM1].CircuitBreaker.Fault.Event || Evaporator[SFM1].Thermostat.Fault.Event || Evaporator[SFM1].FBkConfirmFault.Event)?(true):(false));
		case SFM1_FBK_CONFIRM:
            return(Evaporator[SFM1].FBkConfirmFault.Event?(true):(false));
        default:
			return false;
	}
}

/*************************************************************************
* Function Name	:	EvaporatorTimeManagement
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void EvaporatorTimeManagement(void)
{	
	FunctionalState Inb;
	
	UpdateEvaporator();	
		
	if(FaultReset()!=DISABLE)
	{
		ResetEvaporatorFaults();
	}
	else
	{
		EvaporatorCircuitBreakerFaults();
		EvaporatorThermostatFaults();
		
		if(Evaporator[SFM1].CircuitBreaker.Input || Evaporator[SFM1].Thermostat.Input)
		{
			Inb = DISABLE;
		}
		else
		{
			Inb = ENABLE;
		}
		FBKFaultDetect(Inb, ENABLE, Evaporator[SFM1].Command[NORM].Output, Evaporator[SFM1].RealDO[NORM], &Evaporator[SFM1].ConnectorFBK[NORM], &Evaporator[SFM1].NoConnectorFBK[NORM], EvapFBKFaultTime);
		FBKFaultDetect(Inb, ENABLE, Evaporator[SFM1].Command[EMER].Output, Evaporator[SFM1].RealDO[EMER], &Evaporator[SFM1].ConnectorFBK[EMER], &Evaporator[SFM1].NoConnectorFBK[EMER], EvapFBKFaultTime);
		FBKFaultDetect(DISABLE, ENABLE, Evaporator[SFM1].Emg_On, Evaporator[SFM1].RealEmg_On, &Evaporator[SFM1].Emg_Inv_Fbk, NULL, 30);
		
		SetElementPermanentFault(&Evaporator[SFM1].ConnectorFBK[NORM],EvapFBKRetryCount,EvapFBKRetryTime,0);
		SetElementPermanentFault(&Evaporator[SFM1].ConnectorFBK[EMER],EvapFBKRetryCount,EvapFBKRetryTime,0);
		SetElementPermanentFault(&Evaporator[SFM1].Emg_Inv_Fbk, EvapFBKRetryCount,EvapFBKRetryTime,0);

		UpdateTimer(&Evaporator[SFM1].ConnectorFBK[NORM].PermanetFault.Timer);
		UpdateTimer(&Evaporator[SFM1].ConnectorFBK[EMER].PermanetFault.Timer);
		UpdateTimer(&Evaporator[SFM1].Emg_Inv_Fbk.PermanetFault.Timer);
	}
	
}

/*************************************************************************
* Function Name	:	UpdateEvaporator
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void UpdateEvaporator(void)
{
	static bool Cmd[1][2] = {false};
	static bool Cmd_Emg =  false;
	Evaporator[SFM1].CircuitBreaker.Input 	  = ((GetDigitalInput(DI_EFM_CB)== true)?(ENABLE):(DISABLE));
	Evaporator[SFM1].Thermostat.Input 		  = ((GetDigitalInput(DI_EFM_OT)== true)?(ENABLE):(DISABLE));
	Evaporator[SFM1].ConnectorFBK[NORM].Input = ((GetDigitalInput(DI_EFM_MAIN_FBK)== true)?(ENABLE):(DISABLE));
	Evaporator[SFM1].ConnectorFBK[EMER].Input = ((GetDigitalInput(DI_EFM_EMG_FBK)== true)?(ENABLE):(DISABLE));  
	Evaporator[SFM1].Emg_Inv_Fbk.Input 		  = ((GetDigitalInput(DI_INV_FBK)== true)?(ENABLE):(DISABLE));  
	//****SFM1 NORMAL****//
	if(Evaporator[SFM1].ConnectorFBK[NORM].Fault.Event && !Evaporator[SFM1].ConnectorFBK[NORM].PermanetFault.Event)
	{
		EvapRetryCnt[SFM1][NORM]++;
		
		if(EvapRetryCnt[SFM1][NORM]<EvapFBKDisconectTime)
		{
			Cmd[SFM1][NORM] = false;
            Cmd[SFM1][EMER] = false;
		}
        else if (EvapRetryCnt[SFM1][NORM]<(EvapFBKDisconectTime*2))
        {
            Cmd[SFM1][NORM] = false;
            Cmd[SFM1][EMER] = true;
        }
        else if (EvapRetryCnt[SFM1][NORM]<(EvapFBKDisconectTime*3))
		{
			Cmd[SFM1][NORM] = false;
            Cmd[SFM1][EMER] = false;
        }
        else
		{
			ResetElementFault(&Evaporator[SFM1].ConnectorFBK[NORM],0);	
			EvapRetryCnt[SFM1][NORM] = 0;
		}
        SetTimeout(&Tmr_FbkConfirm,10000);
	}
    else if(Evaporator[SFM1].ConnectorFBK[NORM].PermanetFault.Event && !Evaporator[SFM1].Fbk_Confirmed)
    {
        SetDigitalOutput(DO_CFM, true);
        if (GetDigitalInput(DI_CFM_FBK))
        {
            ResetAnalogFault(&Evaporator[SFM1].FBkConfirmFault,5);
        }
        else
        {
            SetAnalogFault(&Evaporator[SFM1].FBkConfirmFault,5);    
        }
        if (Expired(&Tmr_FbkConfirm) || Evaporator[SFM1].FBkConfirmFault.Counter[RESET]>5 )
        {
            Evaporator[SFM1].Fbk_Confirmed = true;
        }
    }
	else
	{	
		Cmd[SFM1][NORM] = Evaporator[SFM1].Command[NORM].Output;
        SetTimeout(&Tmr_FbkConfirm,10000);
	}	

	//****SFM1 EMER****//
	if(MODE_SELFTEST != ModesGetMode())
	{
		if(Evaporator[SFM1].ConnectorFBK[EMER].Fault.Event && !Evaporator[SFM1].ConnectorFBK[EMER].PermanetFault.Event && !Evaporator[SFM1].ConnectorFBK[NORM].Fault.Event)
		{
			EvapRetryCnt[SFM1][EMER]++;
			
			if(EvapRetryCnt[SFM1][EMER]<5)
			{
				Cmd[SFM1][EMER] = false;
                Cmd[SFM1][NORM] = false;
			}
            else if (EvapRetryCnt[SFM1][EMER]<10)
            {
                Cmd[SFM1][EMER] = false;
                Cmd[SFM1][NORM] = true;
            }
			else
			{
				ResetElementFault(&Evaporator[SFM1].ConnectorFBK[EMER],0);	
				EvapRetryCnt[SFM1][EMER] = 0;   
                Cmd[SFM1][EMER] = false;
                Cmd[SFM1][NORM] = false;  
			}
		}
		else if(Evaporator[SFM1].ConnectorFBK[NORM].Fault.Event)
		{
		}
		else
		{	
			Cmd[SFM1][EMER] = Evaporator[SFM1].Command[EMER].Output;		
		}
	}
	else
	{
		Cmd[SFM1][EMER] = Evaporator[SFM1].Command[EMER].Output;	
	}
	//****SFM1 EMER****//	
	if(MODE_SELFTEST != ModesGetMode())
	{
		if(Evaporator[SFM1].Emg_Inv_Fbk.Fault.Event && !Evaporator[SFM1].Emg_Inv_Fbk.PermanetFault.Event)
		{
			Cmd_Emg = false;
			ResetElementFault(&Evaporator[SFM1].Emg_Inv_Fbk, 10);		
		}
		else
		{	
			Cmd_Emg = Evaporator[SFM1].Emg_On;		
		}	
	}
	else
	{
		Cmd_Emg = Evaporator[SFM1].Emg_On;	
	}
		
	SetDigitalOutput(DO_EFM_MAIN,  	Cmd[SFM1][NORM]);
	SetDigitalOutput(DO_EFM_EMG,    Cmd[SFM1][EMER]);
	SetDigitalOutput(DO_EMG_INV_ON, Cmd_Emg);
	SetDigitalOutput(DO_AIRCL_ON,  	Evaporator[SFM1].Command[NORM].Output);

	Evaporator[SFM1].RealDO[NORM] = ((GetDigitalOutput(DO_EFM_MAIN)== true)? (ENABLE):(DISABLE));
	Evaporator[SFM1].RealDO[EMER] = ((GetDigitalOutput(DO_EFM_EMG)== true)? (ENABLE):(DISABLE));	
	Evaporator[SFM1].RealEmg_On = GetDigitalOutput(DO_EMG_INV_ON);		
}
/*************************************************************************
* Function Name	:	EvaporatorLoadParameters
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void EvaporatorLoadParameters(void)
{
	static bool ParmInited = false;

	if(ParamIsParamValueChange()||!ParmInited)
	{
		ParmInited = true;
	
		EvapFBKFaultTime = 4.0f;    
		EvapCBFaultTime = 10; 
		EvapOTFaultTime = 30;
		EvapFBKRetryCount = 6;
		EvapFBKRetryTime = 10;
		EvapFBKDisconectTime = 5;
	}	
}


/*************************************************************************
* Function Name	:	EvaporatorCircuitBreakerFaults
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void EvaporatorCircuitBreakerFaults(void)
{
	BYTE EvapIndx;
	
	for(EvapIndx=0; EvapIndx< NUMBER_OF_SFM; EvapIndx++)
	{
		if(Evaporator[EvapIndx].CircuitBreaker.Input == DISABLE )
		{
			SetElementFault(&Evaporator[EvapIndx].CircuitBreaker,EvapCBFaultTime);
		}
		else
		{
			ResetElementFault(&Evaporator[EvapIndx].CircuitBreaker,5);
		}
	}
}

/*************************************************************************
* Function Name	:	EvaporatorThormostorFaults
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void EvaporatorThermostatFaults(void)
{
	BYTE EvapIndx;
	
	for(EvapIndx=0; EvapIndx< NUMBER_OF_SFM; EvapIndx++)
	{
		if(Evaporator[EvapIndx].Thermostat.Input == DISABLE )
		{
			SetElementFault(&Evaporator[EvapIndx].Thermostat,EvapOTFaultTime);
		}
		else
		{
			ResetElementFault(&Evaporator[EvapIndx].Thermostat,5);
		}
	}
}
//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
