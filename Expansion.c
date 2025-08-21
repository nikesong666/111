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
static WORD 				CM_Conver_HZ[NUMBER_OF_EXPANSON]={0,0,0,0};
static WORD 				CM_Conver_HZ_Set[NUMBER_OF_EXPANSON]={0,0,0,0};
static bool 				Inverter_no_HZ[NUMBER_OF_EXPANSON] = {false, false, false, false};		
static 							SetTimerTypeDef	CM_FEQ_Timer[NUMBER_OF_EXPANSON];

/*************************************************************************
**		Function																													**
*************************************************************************/
void Expansioninit(void);
void ExpansionProcess(void);
bool GetInverterNoFreq(tEXPId id);
/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/
static void ExpansionLoadParameters (void);


/*******************************************************************************
* Function Name  : ExpansionInit
* Description    : None
* Input          : None 
* Output         : None
* Return         : None
*******************************************************************************/
void ExpansionInit(void)
{  
	ExpansionLoadParameters();
}

/*******************************************************************************
* Function Name  : ExpansionProcess
* Description    : 									 
* Input          : None 
* Output         : None
* Return         : None
*******************************************************************************/
void ExpansionProcess(void)
{	
	BYTE id;
	WORD Unit_Comp_Req[NUMBER_OF_EXPANSON][2];
	bool ComFault[NUMBER_OF_EXPANSON];
	WORD Freq[NUMBER_OF_EXPANSON];
	bool CM_CB[NUMBER_OF_EXPANSON];
	bool CM_Output[NUMBER_OF_EXPANSON];
	

	ExpansionLoadParameters();
	

	CompressorGetInvCmd_Display(CM1,&Unit_Comp_Req[UNIT1_EXP1][0],&Unit_Comp_Req[UNIT1_EXP1][1]);
	CompressorGetInvCmd_Display(CM2,&Unit_Comp_Req[UNIT1_EXP2][0],&Unit_Comp_Req[UNIT1_EXP2][1]);
	CompressorGetInvCmd_Display(CM3,&Unit_Comp_Req[UNIT2_EXP1][0],&Unit_Comp_Req[UNIT2_EXP1][1]);
	CompressorGetInvCmd_Display(CM4,&Unit_Comp_Req[UNIT2_EXP2][0],&Unit_Comp_Req[UNIT2_EXP2][1]);

	Freq[UNIT1_EXP1] = (WORD)MbmMapGetCovInfo(CM1_ACTURL_HZ);
	Freq[UNIT1_EXP2] = (WORD)MbmMapGetCovInfo(CM2_ACTURL_HZ);
	Freq[UNIT2_EXP1] = (WORD)MbmMapGetCovInfo(CM3_ACTURL_HZ);
	Freq[UNIT2_EXP2] = (WORD)MbmMapGetCovInfo(CM4_ACTURL_HZ);
	
	ComFault[UNIT1_EXP1] = IsMBM_Flt(CM1_INV); 
	ComFault[UNIT1_EXP2] = IsMBM_Flt(CM2_INV);
	ComFault[UNIT2_EXP1] = IsMBM_Flt(CM3_INV);
	ComFault[UNIT2_EXP2] = IsMBM_Flt(CM4_INV);	
	
	CM_CB[UNIT1_EXP1] = GetDigitalInput(DI_UNIT1_CM1_CB);
	CM_CB[UNIT1_EXP2] = GetDigitalInput(DI_UNIT1_CM2_CB);
	CM_CB[UNIT2_EXP1] = GetDigitalInput(DI_UNIT2_CM1_CB);
	CM_CB[UNIT2_EXP2] = GetDigitalInput(DI_UNIT2_CM2_CB);
	
	CM_Output[UNIT1_EXP1] = GetDigitalOutput(DO_UNIT1_CM1_KM);
	CM_Output[UNIT1_EXP2] = GetDigitalOutput(DO_UNIT1_CM2_KM);
	CM_Output[UNIT2_EXP1] = GetDigitalOutput(DO_UNIT2_CM1_KM);
	CM_Output[UNIT2_EXP2] = GetDigitalOutput(DO_UNIT2_CM2_KM);
	

	for(id = UNIT1_EXP1; id < NUMBER_OF_EXPANSON; id++)
	{		
		CM_Conver_HZ[id] = Freq[id];
		CM_Conver_HZ_Set[id] = Unit_Comp_Req[id][0];
				
		//检测变频器是否运行频率
		if(CM_Conver_HZ_Set[id] == 0)
		{
			SetTimeout(&CM_FEQ_Timer[id], 15000);	
		}
		
		if((Expired(&CM_FEQ_Timer[id]))&&(CM_CB[id])&&(CM_Output[id])&&(ACDetectionIsNotOk() == false))
		{
			if((CM_Conver_HZ[id] == 0)&&(!ComFault[id]))
			{
				Inverter_no_HZ[id] = true;
			}
			else
			{
				Inverter_no_HZ[id] = false;
			}
		}
		else
		{
			Inverter_no_HZ[id] = false;
		}
		
	}
}

/*************************************************************************
* Function Name	:	ExpansionSimRequest
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void ExpansionSimRequest (tEXPId id,bool En, FLOAT Volt,WORD Duty)
{

	
}



/*******************************************************************************
* Function Name  : GetInverterNoFreq
* Description    : None
* Input          : None 
* Output         : None
* Return         : None
*******************************************************************************/
bool GetInverterNoFreq(tEXPId id)
{
#ifdef NDEBUG	
	return (Inverter_no_HZ[id]);
#else
	return (false);
#endif
}
/*******************************************************************************
* Function Name  : ExpansionLoadParameters
* Description    : None
* Input          : None 
* Output         : None
* Return         : None
*******************************************************************************/
static void ExpansionLoadParameters(void)
{

}
