/*************************************************************************
**		Include Files																											**
*************************************************************************/
#include <rthw.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include "crc.h"
#include "app_log.h"
#include "UserApp_Include.h"

/*************************************************************************
**		Definition,Const																									**
*************************************************************************/
#define LOG_RECORD_PERIOD							1000

#define LOG_FRAME_LENGTH1							256
#define LOG_FRAME_LENGTH2							512
	
/****************************************************************************
    Variables
****************************************************************************/
typedef struct
{
	DWORD						DateAndTime;	//4
	DWORD						Ticks;			//4
	WORD						Log_Type;       //2
    WORD                        Flt_Code;		//2
	WORD						CarType;	    //2			
	WORD						SystemMode;		//2		
	WORD						SetPoint[NUMBER_OF_SETPOINTS];	//2
	WORD						PowReq[NUMBER_OF_POW_ELEMENTS]; //4
	SHORT						Sensors[NUMBER_OF_SENSORS];     //60
	BYTE						DigInputs[6]; //6               ///< Digital inputs
	BYTE						DigOutputs[NUMBER_OF_DIGITAL_OUTPUT_BYTES]; //4   //< Digital outputs
	BYTE						Fault[6];				//6
    SHORT                       PI_VAL;                 //2
	SHORT						DMP_REQ[10];            //20
	SHORT						DMP_POS[10];            //20
	WORD						TMS_CarWeight;			//2						
	WORD						TMS_TargetTemp;			//2			
	WORD						TMS_TrainCmd;			//2
	WORD						TMS_CTxAC4C2;			//2																											//2
	WORD						MVBStatus;				//2
} tLogRecord;


static tLogRecord				LogRecord;                          
static SetTimerTypeDef			LogTimer;            
static SetTimerTypeDef			LogConfigTimer;
static bool						alarmsPre[NUMBER_OF_ALARMS];
static bool						auxLogConfiged = false;
static BYTE 					auxLogConfig[32];
static BYTE						LogDate[LOG_FRAME_LENGTH2] = {0};
static tMode					PreSysMode = MODE_OFF;


/*************************************************************************
**		Function																													**
*************************************************************************/
void LogInit(void);
void LogProcess(void);

extern void app_log_push(void *p, int size);
extern int app_errs_flip_flopp(uint32_t err_code, int b);

/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/


/*************************************************************************
* Function Name	:	LogInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void LogInit(void)
{
	SetTimeout(&LogTimer, LOG_RECORD_PERIOD);
	SetTimeout(&LogConfigTimer, 60000);
	memset(alarmsPre, 0, sizeof(alarmsPre));
}

/*************************************************************************
* Function Name	:	LogProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void LogProcess(void)
{
	bool		createEntry = false;
	tLogType	Aux_Log_Type = CYCLE;
	fromInfo	*fromInfoMvb = NULL;
	tSwVersion Version;
	static   WORD  Flt_Code = 0;
	bool			AuxFlt;
    WORD            Flt_Num = 0;
	WORD			index=0;
	WORD 			z_crc;
	WORD            i;
	
	fromInfoMvb = GetMVBInformation();
    GetSwVersion(&Version);
	if(Expired(&LogConfigTimer))
	{
		if(auxLogConfiged == false)
		{
			GetSwVersion(&Version);
			auxLogConfiged = true;
			auxLogConfig[0] = LOG_FRAME_LENGTH2>>8;
			auxLogConfig[1] = LOG_FRAME_LENGTH2;
            auxLogConfig[2] = GetCarNumber();
            auxLogConfig[3] = (GetEHCUType()==MASTER)?1:2;
			auxLogConfig[4] = Version.x;
            auxLogConfig[5] = Version.y;
            auxLogConfig[6] = Version.z;
            auxLogConfig[7] = Version.v;
         
			app_system_info_write(LOG_CONFIG, auxLogConfig, sizeof(auxLogConfig));
		}
	}
	if (Expired(&LogTimer))
	{
		createEntry = true;
		Aux_Log_Type = CYCLE;
	}

    for (index = 0; index < DIAGNOSIS_MAX_ALARM_BITS; index++)
    {
        AuxFlt = DiagGetAlarm(index);
        if (alarmsPre[index] != AuxFlt)
        {
            createEntry = true;
            Flt_Num = index;
            if (AuxFlt)
            {
                Aux_Log_Type = ALM_TRIP;
            }
            else
            {
                Aux_Log_Type = ALM_RSEST;
            }
            alarmsPre[index] = AuxFlt;
            break;
        }
    }

	if(PreSysMode!=ModesGetMode())
	{
		PreSysMode = ModesGetMode();
		createEntry = true;
		Aux_Log_Type = MODE_CHANGE;
	}

	
	if(createEntry)
	{
		createEntry = false;
		SetTimeout(&LogTimer,LOG_RECORD_PERIOD);

		//{ Get values
		LogRecord.DateAndTime = (uint32_t)time(NULL);
		LogRecord.Ticks    = rt_tick_get();
		LogRecord.Log_Type = (WORD)Aux_Log_Type;
        LogRecord.Flt_Code = Flt_Code;
		LogRecord.CarType  = (WORD)GetCarNumber();
		LogRecord.SystemMode = (WORD)ModesGetMode();
		
		///<SETPOINTs
		for( i = 0; i < NUMBER_OF_SETPOINTS; i++)
		{
			LogRecord.SetPoint[i] = (WORD)(GetTargetSetpoint((tSetpointId)(i))*10);
		}

		///<PowerElement
		for( i = 0; i < NUMBER_OF_POW_ELEMENTS; i++)
		{
			LogRecord.PowReq[i] = (WORD)(GetElementPower((tPowerElementId)(i))*10);
		}
		///<Sensors
		for( i = 0; i < NUMBER_OF_SENSORS; i++)
		{
			LogRecord.Sensors[i] = (SHORT)(SensorGetValue((tSensorId)(i))*10);
		}

		for( i = 0; i < 6; i++)
		{
			LogRecord.DigInputs[i] = GetDigitalInputs(i);
		}

		for( i = 0; i < NUMBER_OF_DIGITAL_OUTPUT_BYTES; i++)
		{
			LogRecord.DigOutputs[i] = GetDigitalRealOutputs(i);
		}
	
		for( i = 0; i < 6; i++)
		{
			LogRecord.Fault[i] = DiagGetAlarmByte(i);
		}
		 
		
		memcpy(LogDate, (BYTE *)&LogRecord.DateAndTime, sizeof(LogRecord));
		z_crc = CRC16_A001(LogDate, 510, 0xFFFF);
		LogDate[510] = (z_crc & 0xFF00) >> 8;
		LogDate[511] = (z_crc & 0x00FF) >> 0;

		app_log_push(LogDate, 512);
	}
	
}



/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
