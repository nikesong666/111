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
#define NUMBER_OF_SUPPLY_POINTS     (10)
#define COOL_HEAT_MIN_TIME					(120000)      


/****************************************************************************
    Variables
****************************************************************************/

typedef struct sSimulationControl
{
	bool			forcedHvacSetpoint_Flag;
	FLOAT			forcedHvacSetpoint;                     ///< Value to force the supply setpoint to control the HVAC unit.
	BYTE			forcedPercentage[NUMBER_OF_POW_ELEMENTS];   ///< Value to force the power percentage of each element, 0xFF if not to force.
} tSimulationControl;
  
static tSimulationControl			Simulation;

static BYTE									PowerPercentage[NUMBER_OF_POW_ELEMENTS];    // Power percentage requested to each power element.
static BYTE									Cool_Level;
static WORD									Region_Period_Sec;
static WORD									Region_Cycle = 0;
static FLOAT								Comp_Allow_Fat,Heat_Allow_Fat;
static SetTimerTypeDef					Tmr_Dly;
static SetTimerTypeDef					CoolToHeat_Dly,HeatToCool_Dly;

static tPI PI_Coolling = {0.0f,0.0f,0.0f,0};
static tPiCoolParam CoolingPiParameter;

/*************************************************************************
**		Function																													**
*************************************************************************/
void RegulationInit(void);
void RegulationProcess(void);
void Process_ElementsPower(void);
BYTE GetElementPower(tPowerElementId id);
bool pcmonitor_regulation_proc(uint8_t *msgDataIn, int msgLenIn, uint8_t *msgDataOut, int * msgLenOut);
bool Get_forcedSetpoint_Flag(void);
FLOAT Get_forcedSetpoint(void);

/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/
static void RegulationLoadParameters (void);
void CalculateCoolingPI(void);


/*************************************************************************
* Function Name	:	RegulationInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void RegulationInit(void)
{
	for (BYTE i = 0; i < NUMBER_OF_POW_ELEMENTS; i++)
	{
		PowerPercentage[i] = 0;
		Simulation.forcedPercentage[i] = 0xFF;
	}

	Cool_Level = 0;
	Region_Cycle = 0;
	Simulation.forcedHvacSetpoint = 0.0f;
	SetTimeout(&Tmr_Dly, 60000);
	RegulationLoadParameters();
}

/*************************************************************************
* Function Name	:	RegulationProcess
* Description	:	  100ms
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void RegulationProcess(void)
{
	RegulationLoadParameters();

	if(Expired(&Tmr_Dly) == false)
	{
		return;
	}

	CalculateCoolingPI();
	Process_ElementsPower();
}

/*************************************************************************
* Function Name	:	Process_ElementsPower
* Description	:	  100ms period
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void Process_ElementsPower(void)
{
	FLOAT	Fat,Rat;
	bool Fat_ft,Rat_ft;
	
	Fat_ft = GetFatValue(&Fat);
	Rat_ft = GetRatValue(&Rat);
	
	if(Rat_ft || Fat_ft)
	{
		Cool_Level = 0;
	}
	else if(Fat<19.0f)
	{
		Cool_Level = 0;
	}
	else
	{
		switch(Cool_Level)
		{
			default:
			case 0:
				if (PI_Coolling.total>1.0f)
				{
					Cool_Level = 50;
				}
				break;
			case 50:
				if (PI_Coolling.total>7.9f)
				{
					Cool_Level = 100;
				}else if (PI_Coolling.total<-1.0f)
				{
					Cool_Level = 0;
				}
				break;

			case 100:
				if (PI_Coolling.total<7.0f)
				{
					Cool_Level = 50;
				}
				break;
		}
	}	
	PowerPercentage[0] = Cool_Level;
}


/*************************************************************************
* Function Name	:	CalculateCoolingPI
* Description	:	   1s
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CalculateCoolingPI(void)
{
	static FLOAT cool_integral = 0.0f;
	FLOAT  factor_proporcional_fat;
	FLOAT Rat,T_Sp,Fat;
	bool Fat_ft,Rat_ft;

	Fat_ft = GetFatValue(&Fat);
	Rat_ft = GetRatValue(&Rat);
	
	if(Rat_ft || Fat_ft)
	{
		PI_Coolling.integral = 0.0f;
		PI_Coolling.tiempo = 0;
		PI_Coolling.total = 0.0f;
		return;
	}
	
	T_Sp = GetTargetSetpoint(COACH_SALOON);;
	
	cool_integral = Rat - T_Sp;

	PI_Coolling.tiempo++;
	
	if (Fat>=CoolingPiParameter.TMax)
	{
		factor_proporcional_fat = CoolingPiParameter.KMax;
	}
	else if (Fat<=CoolingPiParameter.TMin)
	{
		factor_proporcional_fat = CoolingPiParameter.KMin;
	}
	else
	{
		factor_proporcional_fat = (((CoolingPiParameter.KMax - CoolingPiParameter.KMin) / 
									(CoolingPiParameter.TMax - CoolingPiParameter.TMin)) * 
		 							(Fat - CoolingPiParameter.TMin)) + CoolingPiParameter.KMin;
	}
	

	PI_Coolling.proporcional = cool_integral * CoolingPiParameter.Kp * factor_proporcional_fat;

	if(cool_integral>CoolingPiParameter.integrationUpperLimit || cool_integral<CoolingPiParameter.integrationLowerLimit) 
	{
		PI_Coolling.integral = 0.0;
		PI_Coolling.tiempo = 0;
	}
	else if(cool_integral>CoolingPiParameter.accumulationUpperLimit || cool_integral<CoolingPiParameter.accumulationLowerLimit) 
	{

	}
	else 
	{
		if(PI_Coolling.tiempo >= CoolingPiParameter.Ti)
		{
			PI_Coolling.tiempo = 0; 
			PI_Coolling.integral += CoolingPiParameter.Ki * cool_integral;
			if(PI_Coolling.integral >= CoolingPiParameter.IMax)
			{
				PI_Coolling.integral = CoolingPiParameter.IMax;
			}
			if(PI_Coolling.integral <= CoolingPiParameter.IMin)
			{
				PI_Coolling.integral = CoolingPiParameter.IMin;
			}
		}
	}   
	PI_Coolling.total = PI_Coolling.proporcional + PI_Coolling.integral;
}

/*************************************************************************
* Function Name	:	GetElementPower
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE GetElementPower(tPowerElementId id)
{
	BYTE result = 0;

	if (id < NUMBER_OF_POW_ELEMENTS)
	{
		if (Simulation.forcedPercentage[id] == 0xFF)
		{
			result = PowerPercentage[id];
		}
		else
		{
			result = Simulation.forcedPercentage[id];
		}
	}
	return result;
}

/*************************************************************************
* Function Name	:	pcmonitor_regulation_proc
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool pcmonitor_regulation_proc(uint8_t *msgDataIn, int msgLenIn, uint8_t *msgDataOut, int * msgLenOut)
{
	bool result = false;
	FLOAT auxFloat;
	DWORD aux_U32;
	BYTE i;
	
	if((msgDataIn != 0) && (msgLenIn == 23))
	{
			aux_U32 = (msgDataIn[0] * 0x01000000) +
								(msgDataIn[1] * 0x00010000) +
								(msgDataIn[2] * 0x00000100) +
								(msgDataIn[3] * 0x00000001);
		if(aux_U32 == 0x7fffffff)
		{
			Simulation.forcedHvacSetpoint_Flag = false;
		}
		else
		{
			Simulation.forcedHvacSetpoint_Flag = true;
			*((DWORD*)(&auxFloat)) = aux_U32;
			Simulation.forcedHvacSetpoint = auxFloat;
		}

		for(i = 0; i < NUMBER_OF_POW_ELEMENTS; i++)
		{
			Simulation.forcedPercentage[i] = msgDataIn[12 + i];
		}
	}

	// Build response
	if ((msgDataOut != 0) && (msgLenOut != 0))
	{
		memset(msgDataOut, 0, 255);
		*msgLenOut = 255;

		//Saloon Setpoint
		if (false == Simulation.forcedHvacSetpoint_Flag)
		{
			auxFloat = GetTargetSetpoint(COACH_SALOON);
		}
		else
		{
			auxFloat = Simulation.forcedHvacSetpoint;
		}
		aux_U32 = *( (DWORD*)(&auxFloat));
		msgDataOut[0] = ((aux_U32 / 0x01000000) & 0x000000FF);
		msgDataOut[1] = ((aux_U32 / 0x00010000) & 0x000000FF);
		msgDataOut[2] = ((aux_U32 / 0x00000100) & 0x000000FF);
		msgDataOut[3] = ((aux_U32 / 0x00000001) & 0x000000FF);

		// auxFloat = (FLOAT)(Heat_Level);
		// aux_U32 = *( (DWORD*)(&auxFloat));
		// msgDataOut[4] = ((aux_U32 / 0x01000000) & 0x000000FF);
		// msgDataOut[5] = ((aux_U32 / 0x00010000) & 0x000000FF);
		// msgDataOut[6] = ((aux_U32 / 0x00000100) & 0x000000FF);
		// msgDataOut[7] = ((aux_U32 / 0x00000001) & 0x000000FF);

		auxFloat = (FLOAT)(Cool_Level);
		aux_U32 = *( (DWORD*)(&auxFloat));
		msgDataOut[8] = ((aux_U32 / 0x01000000) & 0x000000FF);
		msgDataOut[9] = ((aux_U32 / 0x00010000) & 0x000000FF);
		msgDataOut[10] = ((aux_U32 / 0x00000100) & 0x000000FF);
		msgDataOut[11] = ((aux_U32 / 0x00000001) & 0x000000FF);


		//{ Element power demand
		for (BYTE i = 0; i < NUMBER_OF_POW_ELEMENTS; i++)
		{
			msgDataOut[16 + i] = GetElementPower((tPowerElementId)(i));
		}
        auxFloat = PI_Coolling.proporcional;
        aux_U32 = *( (DWORD*)(&auxFloat));
		msgDataOut[23] = ((aux_U32 / 0x01000000) & 0x000000FF);
		msgDataOut[24] = ((aux_U32 / 0x00010000) & 0x000000FF);
		msgDataOut[25] = ((aux_U32 / 0x00000100) & 0x000000FF);
		msgDataOut[26] = ((aux_U32 / 0x00000001) & 0x000000FF);

        auxFloat = PI_Coolling.integral;
        aux_U32 = *( (DWORD*)(&auxFloat));
		msgDataOut[27] = ((aux_U32 / 0x01000000) & 0x000000FF);
		msgDataOut[28] = ((aux_U32 / 0x00010000) & 0x000000FF);
		msgDataOut[29] = ((aux_U32 / 0x00000100) & 0x000000FF);
		msgDataOut[30] = ((aux_U32 / 0x00000001) & 0x000000FF);

        auxFloat = PI_Coolling.total;
        aux_U32 = *( (DWORD*)(&auxFloat));
		msgDataOut[31] = ((aux_U32 / 0x01000000) & 0x000000FF);
		msgDataOut[32] = ((aux_U32 / 0x00010000) & 0x000000FF);
		msgDataOut[33] = ((aux_U32 / 0x00000100) & 0x000000FF);
		msgDataOut[34] = ((aux_U32 / 0x00000001) & 0x000000FF);

		//Saloon Fresh air
		GetFatValue(&auxFloat); 
		aux_U32 = *( (DWORD*)(&auxFloat));
		msgDataOut[83+0] = ((aux_U32 / 0x01000000) & 0x000000FF);
		msgDataOut[83+1] = ((aux_U32 / 0x00010000) & 0x000000FF);
		msgDataOut[83+2] = ((aux_U32 / 0x00000100) & 0x000000FF);
		msgDataOut[83+3] = ((aux_U32 / 0x00000001) & 0x000000FF);

			//Saloon Setpoint
		if (false == Simulation.forcedHvacSetpoint_Flag)
		{
			auxFloat = GetTargetSetpoint(COACH_SALOON);
		}
		else
		{
			auxFloat = Simulation.forcedHvacSetpoint;
		}
		aux_U32 = GetWorkHourCounterTime(RH_EFM);
		msgDataOut[91 + 0] = ((aux_U32 / 0x01000000) & 0x000000FF);
		msgDataOut[91 + 1] = ((aux_U32 / 0x00010000) & 0x000000FF);
		msgDataOut[91 + 2] = ((aux_U32 / 0x00000100) & 0x000000FF);
		msgDataOut[91 + 3] = ((aux_U32 / 0x00000001) & 0x000000FF);

		////{Compressor 11 working time
		aux_U32 = GetWorkHourCounterTime(RH_EMG_INV);
		msgDataOut[95 + 0] = ((aux_U32 / 0x01000000) & 0x000000FF);
		msgDataOut[95 + 1] = ((aux_U32 / 0x00010000) & 0x000000FF);
		msgDataOut[95 + 2] = ((aux_U32 / 0x00000100) & 0x000000FF);
		msgDataOut[95 + 3] = ((aux_U32 / 0x00000001) & 0x000000FF);
		//      //}
		////{Compressor 12 working time
		aux_U32 = GetWorkHourCounterTime(RH_CFM1);
		msgDataOut[99 + 0] = ((aux_U32 / 0x01000000) & 0x000000FF);
		msgDataOut[99 + 1] = ((aux_U32 / 0x00010000) & 0x000000FF);
		msgDataOut[99 + 2] = ((aux_U32 / 0x00000100) & 0x000000FF);
		msgDataOut[99 + 3] = ((aux_U32 / 0x00000001) & 0x000000FF);

		////{Compressor 21 working time
		aux_U32 = GetWorkHourCounterTime(RH_CM1);
		msgDataOut[103] = ((aux_U32 / 0x01000000) & 0x000000FF);
		msgDataOut[104] = ((aux_U32 / 0x00010000) & 0x000000FF);
		msgDataOut[105] = ((aux_U32 / 0x00000100) & 0x000000FF);
		msgDataOut[106] = ((aux_U32 / 0x00000001) & 0x000000FF);
		//      //}
		////{Compressor 22 working time
		aux_U32 = GetWorkHourCounterTime(RH_CM2);
		msgDataOut[107] = ((aux_U32 / 0x01000000) & 0x000000FF);
		msgDataOut[108] = ((aux_U32 / 0x00010000) & 0x000000FF);
		msgDataOut[109] = ((aux_U32 / 0x00000100) & 0x000000FF);
		msgDataOut[110] = ((aux_U32 / 0x00000001) & 0x000000FF);


		result = true;
	}

	return result;
}

/*************************************************************************
* Function Name	:	Get_forcedSetpoint_Flag
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool Get_forcedSetpoint_Flag(void)
{
	return Simulation.forcedHvacSetpoint_Flag;
}

/*************************************************************************
* Function Name	:	Get_forcedSetpoint
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
FLOAT Get_forcedSetpoint(void)
{
	return Simulation.forcedHvacSetpoint;
}

/*************************************************************************
* Function Name	:	RegulationLoadParameters
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void RegulationLoadParameters(void)
{
	static bool ParmInited = false;

	if(ParamIsParamValueChange() || !ParmInited)
	{
		ParmInited = true;
		
		Region_Period_Sec = (WORD)(ParamGet(PRM_REGION_PERIOD_TIME)) * 10;//140*100ms = 14s		
		Comp_Allow_Fat = ParamGet(PRM_COMPRESSOR_ALLOWED_TEMPERATURE);//19.0f;   //19度
		CoolingPiParameter.Kp = 3.0f; //3.0
		CoolingPiParameter.Ki = 0.05; //0.05
		CoolingPiParameter.Ti = 5; //5
		CoolingPiParameter.IMax = 3.0; //3.0
		CoolingPiParameter.IMin = -3.0; //-3.0
		CoolingPiParameter.KMax = 1.5f; //1.5
		CoolingPiParameter.KMin = 1.0f; //1.0
		CoolingPiParameter.TMax = 40.0f; //40.0
		CoolingPiParameter.TMin = 10.0f; //10.0
		CoolingPiParameter.integrationLowerLimit = -25.0f; //-25.0
		CoolingPiParameter.integrationUpperLimit = 25.0f; //25.0
		CoolingPiParameter.accumulationUpperLimit = 20.0f;//20.0f
		CoolingPiParameter.accumulationLowerLimit = -20.0f;//-20.0f	
		
		
		// CoolingPiParameter.Kp = ParamGet(PRM_COOLING_Kp); //3.0
		// CoolingPiParameter.Ki = ParamGet(PRM_COOLING_Ki); //0.05
		// CoolingPiParameter.Ti = ParamGet(PRM_COOLING_Ti); //5
		// CoolingPiParameter.IMax = ParamGet(PRM_COOLING_IMax); //3.0
		// CoolingPiParameter.IMin = ParamGet(PRM_COOLING_IMin); //-3.0
		// CoolingPiParameter.KMax = ParamGet(PRM_COOLING_FACTOR_P_KMax); //1.5
		// CoolingPiParameter.KMin = ParamGet(PRM_COOLING_FACTOR_P_KMin); //1.0
		// CoolingPiParameter.TMax = ParamGet(PRM_COOLING_FACTOR_P_TMax); //40.0
		// CoolingPiParameter.TMin = ParamGet(PRM_COOLING_FACTOR_P_Tmin); //10.0
		// CoolingPiParameter.integrationLowerLimit = ParamGet(PRM_COOLING_LLimit); //25.0
		// CoolingPiParameter.integrationUpperLimit = ParamGet(PRM_COOLING_ULimit); //-25.0
		// CoolingPiParameter.accumulationUpperLimit = ParamGet(PRM_COOLING_AULimit);//20.0f
		// CoolingPiParameter.accumulationLowerLimit = ParamGet(PRM_COOLING_ALLimit);//-20.0f	
	}
}


/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
