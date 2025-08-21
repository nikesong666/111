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
#define ACTIVITY_TIMEOUT    30000

/****************************************************************************
    Variables
****************************************************************************/
static BYTE             	Alarms_Calculated[DIAGNOSIS_ALARMS_ARRAY_SIZE];
static BYTE             	Alarms_Simulated[DIAGNOSIS_ALARMS_ARRAY_SIZE];
static BYTE             	SimulationActive[DIAGNOSIS_ALARMS_ARRAY_SIZE];
static bool					EXIO_ComFlt[2] = {false,false};
static SetTimerTypeDef		PcActivityTimer;
static SetTimerTypeDef		Tmr_Dly_Wait;
static SetTimerTypeDef		EXIO_ComTimer[2];
static SetTimerTypeDef		EXIO_ComTrg[2];
static SetTimerTypeDef		EXIO_ComRec[2];

/*************************************************************************
**		Function																													**
*************************************************************************/
BYTE FaultReset(void);
void DiagInit(void);
void DiagProcess(void);
bool DiagGetAlarm(tDiagAlarmId alarmId);
void DiagGetAlarmsArray(BYTE alarmsArray[DIAGNOSIS_ALARMS_ARRAY_SIZE]);
BYTE DiagGetAlarmByte(BYTE Num);
bool pcmonitor_diag_proc(uint8_t *msgDataIn, int msgLenIn, uint8_t *msgDataOut, int * msgLenOut);
bool DiagGetEXIO1Status(void);
bool DiagGetEXIO2Status(void);
bool DiagGetEXIO1ComErr(void);
bool DiagGetEXIO2ComErr(void);
void ResetEXIOFaults(void);
/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/
static void DiagLoadParameters (void);

/*************************************************************************
* Function Name	:	FaultReset
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE FaultReset(void)
{
  if(Expired(&Tmr_Dly_Wait))
	{
		return (DISABLE);
	}
	else 
	{
		return (ENABLE); 
	}
}

/*************************************************************************
* Function Name	:	DiagInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DiagInit(void)
{
	memset(&Alarms_Calculated[0], 0, sizeof(Alarms_Calculated));
	memset(&Alarms_Simulated[0], 0, sizeof(Alarms_Simulated));
	memset(&SimulationActive[0], 0, sizeof(SimulationActive));

	DiagLoadParameters();
		
	SetTimeout(&PcActivityTimer, 5000);

	SetTimeout(&Tmr_Dly_Wait, 20000);
	SetTimeout(&EXIO_ComTimer[0], 3000);
	SetTimeout(&EXIO_ComTimer[1], 3000);
	SetTimeout(&EXIO_ComTrg[0], 123000);
	SetTimeout(&EXIO_ComTrg[1], 123000);
	SetTimeout(&EXIO_ComRec[0], 3000);
	SetTimeout(&EXIO_ComRec[1], 3000);
	
}

/*************************************************************************
* Function Name	:	DiagProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DiagProcess(void)
{
	BYTE mask, bitOffset, alarmId,byteOffset;

	DiagLoadParameters();

	if(Expired(&Tmr_Dly_Wait) ==false )
	{
		return;
	}

	if (Expired(&PcActivityTimer))
	{
		memset(&SimulationActive[0], 0, sizeof(SimulationActive));
	}
	
	Alarms_Calculated[0] = 0;
	Alarms_Calculated[0] |= ((EvapGetAlarms(SFM1_ANY_FLT))?0x01:0x0);
	Alarms_Calculated[0] |= ((CondenserGetAlarms(COND1_ANY_FLT))?0x02:0x0);
	Alarms_Calculated[0] |= ((CompressorGetAlarms(CM1_ANY_FLT))?0x04:0x0);
	Alarms_Calculated[0] |= ((CompressorGetAlarms(CM2_ANY_FLT))?0x08:0x0);
	Alarms_Calculated[0] |= ((AIDamperGetAlarms(FA_DMP1, CALIBRATE_FLT))?0x10:0x0);
	Alarms_Calculated[0] |= ((AIDamperGetAlarms(FA_DMP2, CALIBRATE_FLT))?0x20:0x0);
	Alarms_Calculated[0] |= ((AIDamperGetAlarms(FA_DMP3, CALIBRATE_FLT))?0x40:0x0);
	Alarms_Calculated[0] |= ((AIDamperGetAlarms(FA_DMP4, CALIBRATE_FLT))?0x80:0x0);

	Alarms_Calculated[1] = 0;
	Alarms_Calculated[1] |= ((DIDamperGetAlarms(RD1_FT))?0x01:0x0);
	Alarms_Calculated[1] |= ((DIDamperGetAlarms(RD2_FT))?0x02:0x0);
	Alarms_Calculated[1] |= ((DIDamperGetAlarms(RD3_FT))?0x04:0x0);
	Alarms_Calculated[1] |= ((DIDamperGetAlarms(RD4_FT))?0x08:0x0);
	Alarms_Calculated[1] |= ((DIDamperGetAlarms(EXD1_FT))?0x10:0x0);
	Alarms_Calculated[1] |= ((DIDamperGetAlarms(EXD2_FT))?0x20:0x0);
	Alarms_Calculated[1] |= ((false)?0x40:0x0);
	Alarms_Calculated[1] |= ((EvapGetAlarms(INV_FLT_LOCK))?0x80:0x0);

	Alarms_Calculated[2] = 0;
	Alarms_Calculated[2] |= ((CompressorGetAlarms(CM1_HP_LOCK))?0x01:0x0);
	Alarms_Calculated[2] |= ((CompressorGetAlarms(CM2_HP_LOCK))?0x02:0x0);
	Alarms_Calculated[2] |= ((CompressorGetAlarms(CM1_LP_LOCK))?0x04:0x0);
	Alarms_Calculated[2] |= ((CompressorGetAlarms(CM2_LP_LOCK))?0x08:0x0);
	Alarms_Calculated[2] |= ((CompressorGetAlarms(CM1_FB_SUC_LOCK))?0x10:0x0);
	Alarms_Calculated[2] |= ((CompressorGetAlarms(CM2_FB_SUC_LOCK))?0x20:0x0);
	Alarms_Calculated[2] |= ((CondenserGetAlarms(COND1_FBK_CONFIRM))?0x40:0x0);
	Alarms_Calculated[2] |= ((CondenserGetAlarms(COND1_OT))?0x80:0x0);

	Alarms_Calculated[3] = 0;
	Alarms_Calculated[3] |= ((CondenserGetAlarms(COND1_CBK))?0x01:0x0);
	Alarms_Calculated[3] |= ((EvapGetAlarms(SFM1_FBK_CONFIRM))?0x02:0x0);
	Alarms_Calculated[3] |= ((EvapGetAlarms(SFM1_OT))?0x04:0x0);
	Alarms_Calculated[3] |= ((EvapGetAlarms(SFM1_CB))?0x08:0x0);
	Alarms_Calculated[3] |= ((SensorErrorDetected(SENSOR_SAT))?0x10:0x0);
	Alarms_Calculated[3] |= ((SensorErrorDetected(SENSOR_RAT))?0x20:0x0);
	Alarms_Calculated[3] |= ((SensorErrorDetected(SENSOR_FAT))?0x40:0x0);
	Alarms_Calculated[3] |= ((GetRs485CommFlt())?0x80:0x0);

	Alarms_Calculated[4] = 0;
	Alarms_Calculated[4] |= ((EvapGetAlarms(SFM1_FBK_NORM))?0x01:0x0);
	Alarms_Calculated[4] |= ((EvapGetAlarms(SFM1_FBK_EMG))?0x02:0x0);
	Alarms_Calculated[4] |= ((EvapGetAlarms(SFM1_EMG_FBK_LOCK))?0x04:0x0);
	Alarms_Calculated[4] |= ((CondenserGetAlarms(COND1_FBK_L))?0x08:0x0);
	Alarms_Calculated[4] |= ((CompressorGetAlarms(CM1_FBK_L))?0x10:0x0);
	Alarms_Calculated[4] |= ((CompressorGetAlarms(CM2_FBK_L))?0x20:0x0);
	Alarms_Calculated[4] |= ((CompressorGetAlarms(CM1_LP))?0x40:0x0);
	Alarms_Calculated[4] |= ((CompressorGetAlarms(CM2_LP))?0x80:0x0);
	
	Alarms_Calculated[5] = 0;
	Alarms_Calculated[5] |= ((CompressorGetAlarms(CM1_HP))?0x01:0x0);
	Alarms_Calculated[5] |= ((CompressorGetAlarms(CM2_HP))?0x02:0x0);
	// Alarms_Calculated[5] |= ((false)?0x04:0x0);
	Alarms_Calculated[5] |= ((RedundancyEvapGetAlarms(REDN_CB))?0x08:0x0);
	Alarms_Calculated[5] |= ((RedundancyEvapGetAlarms(REDN_OT))?0x10:0x0);
	Alarms_Calculated[5] |= ((RedundancyEvapGetAlarms(REDN_FBK_LOCK))?0x20:0x0);
	Alarms_Calculated[5] |= ((EvapGetAlarms(INV_FLT))?0x40:0x0);
	Alarms_Calculated[5] |= ((RedundancyEvapGetAlarms(REDN_FBK))?0x80:0x0);
    if (GetEHCUType()==MASTER)
    {
        Alarms_Calculated[6] = GetSalveInfo()->Unit2_Diag[0];
        Alarms_Calculated[7] = GetSalveInfo()->Unit2_Diag[1];
        Alarms_Calculated[8] = GetSalveInfo()->Unit2_Diag[2];
        Alarms_Calculated[9] = GetSalveInfo()->Unit2_Diag[3];
        Alarms_Calculated[10] = GetSalveInfo()->Unit2_Diag[4];
        Alarms_Calculated[11] = GetSalveInfo()->Unit2_Diag[5];
    }
    else
    {
	    Alarms_Calculated[6] = 0;
    	Alarms_Calculated[7] = 0;
        Alarms_Calculated[8] = 0;
	    Alarms_Calculated[9] = 0;
    	Alarms_Calculated[10] = 0;
        Alarms_Calculated[11] = 0;        
    }
	Alarms_Calculated[12] = 0;
	Alarms_Calculated[13] = 0;	
	Alarms_Calculated[14] = 0;
	Alarms_Calculated[15] = 0;

	
	for (alarmId = 0; (alarmId < DIAGNOSIS_MAX_ALARM_BITS); alarmId++)
  {
		bitOffset = (alarmId%8);
		byteOffset = (alarmId/8);
		mask = (0x01 << (bitOffset));

		if(SimulationActive[byteOffset]&mask)
		{
			Alarms_Calculated[byteOffset] &= ~mask;
			Alarms_Calculated[byteOffset] |= (Alarms_Simulated[byteOffset] & mask);
		}
	}

}

/*************************************************************************
* Function Name	:	DiagGetAlarm
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool DiagGetAlarm(tDiagAlarmId alarmId)
{
	bool result = false;
	BYTE    i, mask;

	if ((NUMBER_OF_ALARMS <= DIAGNOSIS_MAX_ALARM_BITS))
    {
        i = alarmId/8;
        mask = (0x01 << (alarmId%8));
        if (SimulationActive[i] & mask)
        {
            result = (Alarms_Simulated[i] & mask) ? true : false;
        }
        else
        {
            result = (Alarms_Calculated[i] & mask) ? true : false;
        }
    }
    return result;
}

/*************************************************************************
* Function Name	:	DiagGetAlarmsArray
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DiagGetAlarmsArray(BYTE alarmsArray[DIAGNOSIS_ALARMS_ARRAY_SIZE])
{
    if (alarmsArray != NULL)
    {
        for (BYTE i = 0; i < DIAGNOSIS_ALARMS_ARRAY_SIZE; i++)
        {
            alarmsArray[i] = (SimulationActive[i] & Alarms_Simulated[i]) | ((~SimulationActive[i]) & (Alarms_Calculated[i]));
        }
    }
}

/*************************************************************************
* Function Name	:	DiagGetAlarmByte
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE DiagGetAlarmByte(BYTE Num)
{
	if(Num >= DIAGNOSIS_ALARMS_ARRAY_SIZE)
	{
		return 0;
	}
	else
	{
		return Alarms_Calculated[Num];
	}
}


/*************************************************************************
* Function Name	:	pcmonitor_diag_proc
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool pcmonitor_diag_proc(uint8_t *msgDataIn, int msgLenIn, uint8_t *msgDataOut, int * msgLenOut)
{
	bool result = false;

	if ((msgDataIn != 0) && (msgLenIn != 0))
	{
		for (BYTE i = 0; i < DIAGNOSIS_ALARMS_ARRAY_SIZE; i++)
		{
			// store simulation mask and value
			SimulationActive[i] = msgDataIn[i];
			Alarms_Simulated[i] = msgDataIn[i+DIAGNOSIS_ALARMS_ARRAY_SIZE];
		}
	}

	// Build response
	if ((msgDataOut != 0) && (msgLenOut != 0))
	{
		memset(msgDataOut, 0, (2*DIAGNOSIS_ALARMS_ARRAY_SIZE));
		*msgLenOut = (2*DIAGNOSIS_ALARMS_ARRAY_SIZE);

		for (BYTE i = 0; i < DIAGNOSIS_ALARMS_ARRAY_SIZE; i++)
		{
			// Get values calculated by the application
			msgDataOut[i] = Alarms_Calculated[i];
		}
		DiagGetAlarmsArray(&msgDataOut[DIAGNOSIS_ALARMS_ARRAY_SIZE]);
		result = true;
	}

	if (result)
	{
		SetTimeout(&PcActivityTimer, ACTIVITY_TIMEOUT);
	}
	return result;
}

/*************************************************************************
* Function Name	:	DiagGetEXIO1Status
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool DiagGetEXIO1Status(void)
{
	int res;
	
//	extern int get_uart7_decive3_com_state(void);
//	res = get_uart7_decive3_com_state();
	if(res == 1)
	{
		SetTimeout(&EXIO_ComTimer[0], 3000);
	}
	if((Expired(&EXIO_ComTimer[0]))&&(res == 0))
	{
		return (true);
	}
	else
	{
		return (false);
	}
}
/*************************************************************************
* Function Name	:	DiagGetEXIO2Status
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool DiagGetEXIO2Status(void)
{
	int res;
	
//	extern int get_uart7_decive4_com_state(void);
//	res = get_uart7_decive4_com_state();
	if(res == 1)
	{
		SetTimeout(&EXIO_ComTimer[1], 3000);
	}
	if((Expired(&EXIO_ComTimer[1]))&&(res == 0))
	{
		return (true);
	}
	else
	{
		return (false);
	}
}
/*************************************************************************
* Function Name	:	DiagGetEXIO1ComErr
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool DiagGetEXIO1ComErr(void)
{
	int res;
	
//	extern int get_uart7_decive3_com_state(void);
//	res = get_uart7_decive3_com_state();
	if(res == 1)
	{
		SetTimeout(&EXIO_ComTrg[0], 123000);
	}
	else
	{
		SetTimeout(&EXIO_ComRec[0], 3000);
	}
	if((Expired(&EXIO_ComTrg[0]))&&(res == 0))
	{
		EXIO_ComFlt[0] = true;
	}
	else if((Expired(&EXIO_ComRec[0]))&&(res == 1))
	{
		EXIO_ComFlt[0] = false;
	}
	
	return EXIO_ComFlt[0];
}


/*************************************************************************
* Function Name	:	DiagLoadParameters
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void DiagLoadParameters(void)
{

}




