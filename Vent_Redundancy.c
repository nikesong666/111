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
static FaultTypeDef     	Redundancy_Alm;
static RednEfmTypeDef       Redundancy_Efm;
//======================================================================
static void UpdateRedundancyEvaporator(void);
static void RedundancyEvapFaultDetection(void);
/*************************************************************************
**		Function																													**
*************************************************************************/
void Redundancy_Init(void);
void Redundancy_Process(void);
bool RedundancyEvapGetAlarms(tRednEfmAlarmsID id);
/*************************************************************************
* Function Name	:	Redundancy_Init
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void Redundancy_Init(void)
{
	ClearFaultCounters(&Redundancy_Alm);
    ClearFaultCounters(&Redundancy_Efm.CircuitBreaker.Fault);
    ClearFaultCounters(&Redundancy_Efm.Thermostat.Fault);
    ClearFaultCounters(&Redundancy_Efm.Feedback.Fault);
    ClearPermanetFaultCounters(&Redundancy_Efm.Feedback.PermanetFault);
}
/*************************************************************************
* Function Name	:	Redundancy_Process
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void Redundancy_Process(void)
{
    static bool Prev_Salve_Active = false;
    static bool Out_Active = true;
    bool Salve_Active =  GetDigitalInput(DI_REDUN_ACTIVE);
    tMode CurMode = ModesGetMode();

    if(Salve_Active == Prev_Salve_Active)
    {
        SetAnalogFault(&Redundancy_Alm, 30);
    }
    else
    {
        ResetAnalogFault(&Redundancy_Alm, 10);
    }

    if(Redundancy_Alm.Event)
    {
        if (CurMode==MODE_EMER_VENT || MODE_OFF==CurMode || MODE_FIRE==CurMode)
        {
            Redundancy_Efm.Efm_On = false;
        }
        else
        {
            Redundancy_Efm.Efm_On = true;
        }
    }
    else
    {
        Redundancy_Efm.Efm_On = false;
    }
    
    Prev_Salve_Active = Salve_Active;
	Out_Active = !Out_Active;
    SetDigitalOutput(DO_ACTIVE, Out_Active);
    
    UpdateRedundancyEvaporator();
    RedundancyEvapFaultDetection();
}
/*************************************************************************
* Function Name	:	EvapGetAlarms
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool RedundancyEvapGetAlarms(tRednEfmAlarmsID id)
{  
    switch (id)
    {
    case REDN_CB:
        return(Redundancy_Efm.CircuitBreaker.Fault.Event?true:false);
    case REDN_OT:
        return(Redundancy_Efm.Thermostat.Fault.Event?true:false);
    case REDN_FBK:
        return(Redundancy_Efm.Feedback.Fault.Event?true:false);
    case REDN_FBK_LOCK:
        return(Redundancy_Efm.Feedback.PermanetFault.Event?true:false);           
    
    default:
        return (false);
    }

}
/*************************************************************************
* Function Name	:	UpdateEvaporator
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void UpdateRedundancyEvaporator(void)
{
    static bool Cmd;
	Redundancy_Efm.CircuitBreaker.Input = ((GetDigitalInput(DI_EFM_REDUN_CB)== true)?(ENABLE):(DISABLE));
	Redundancy_Efm.Thermostat.Input = ((GetDigitalInput(DI_EFM_REDUN_OT)== true)?(ENABLE):(DISABLE));
   	Redundancy_Efm.Feedback.Input = ((GetDigitalInput(DI_EFM_REDUN_FBK)== true)?(ENABLE):(DISABLE)); 
    //****SFM1 NORMAL****//
	if(Redundancy_Efm.Feedback.Fault.Event && !Redundancy_Efm.Feedback.PermanetFault.Event)
	{
        Cmd = false;
		ResetElementFault(&Redundancy_Efm.Feedback,10);	
	}
	else
	{	
		Cmd = Redundancy_Efm.Efm_On;
	}	
    SetDigitalOutput(DO_EFM_REDUN, Cmd);
    Redundancy_Efm.RealDO = GetDigitalOutput(DO_EFM_REDUN);
}

/*************************************************************************
* Function Name	:	UpdateEvaporator
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void RedundancyEvapFaultDetection(void)
{
    FBKFaultDetect(DISABLE, ENABLE, Redundancy_Efm.Efm_On, Redundancy_Efm.RealDO, &Redundancy_Efm.Feedback, NULL, 30);	
	SetElementPermanentFault(&Redundancy_Efm.Feedback, 3, 10 ,0);  
    if (!Redundancy_Efm.CircuitBreaker.Input)
    {
        SetElementFault(&Redundancy_Efm.CircuitBreaker, 10);
    }
    else
    {
        ResetElementFault(&Redundancy_Efm.CircuitBreaker, 5);
    }

    if (!Redundancy_Efm.Thermostat.Input)
    {
        SetElementFault(&Redundancy_Efm.Thermostat, 10);
    }
    else
    {
        ResetElementFault(&Redundancy_Efm.Thermostat, 5);
    }
}
//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
