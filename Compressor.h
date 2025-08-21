
#ifndef _COMPRESSOR_H
#define _COMPRESSOR_H

#include "UserApp_Type.h"
#include "FaultDetection.h"

#define COMP_STOP	0xAA
#define COMP_OFF	0x00

#define CM_COOL_C1						40
#define CM_COOL_C2						45
#define CM_COOL_C3						48
#define CM_COOL_C4						52
#define CM_COOL_C5						55
#define CM_COOL_C6						40
#define CM_COOL_C7						45
#define CM_COOL_C8						48
#define CM_COOL_C9						52
#define CM_COOL_C10						55


#define CM_HEAT_C1						30
#define CM_HEAT_C2						34
#define CM_HEAT_C3						37
#define CM_HEAT_C4						37
#define CM_HEAT_C5						40
#define CM_HEAT_C6						30
#define CM_HEAT_C7						30
#define CM_HEAT_C8						35
#define CM_HEAT_C9						35
#define CM_HEAT_C10						40


typedef enum
{
	CM1 = 0,             
	CM2,
	NUMBER_OF_COMPRESSORS 
}tCompressorId;

typedef enum
{
	ST_OFF = 0,                 ///< Idle state.
	ST_START_SEQUENCE,          ///< Executing the start sequence.
	ST_WAIT_PERMISSION,         ///< Waiting for the \ref tInputs::startEnable input.
	ST_STOP_1_SEQUENCE,         ///< Executing the stop 1 sequence.
	ST_STOP_2_SEQUENCE,         ///< Executing the stop 1 sequence.
	ST_ON                       ///< Active state (working at the appropriate power level).
} tState;
		
typedef enum
{
	CM_OFF = 0,                       ///< Command the compressor to stop
	HALF_POWER,                 ///< Command the compressor to run at low power (using bypass valve)
	FULL_POWER,                 ///< Command the compressor to run at full power
	NUMBER_OF_LEVELS            ///< Number of levels. Always last.
} tPower;
		
typedef enum
{
	CMD_STOP = 0,                   ///< Command to immediately stop the compressor.
	CMD_OFF,                        ///< Command to soft-stop the compressor (following the stop sequences).
	CMD_RUN,                        ///< Command to run the compressor (at the any power level).
}tCommand;

typedef enum
{
	STOP = 0,
	PERCENT_0, 
	PERCENT_25,
	PERCENT_50,
	PERCENT_75,
	PERCENT_100
} tPowerLevel;

typedef enum
{
	CM1_CBK = 0,
	CM1_OT,
	CM1_OT_LOCK,
	CM1_LP_LOCK,
	CM1_HP_LOCK,
	CM1_LP,
	CM1_HP,
	CM1_FBK_L,
	CM1_FBK_H,      
	CM1_FB_SUC_LOCK,
	CM1_ANY_FLT,
	CM2_CBK,
	CM2_OT,
	CM2_OT_LOCK,
	CM2_LP_LOCK,
	CM2_HP_LOCK,
	CM2_LP,
	CM2_HP,
	CM2_FBK_L,
	CM2_FBK_H,      
	CM2_FB_SUC_LOCK,
	CM2_ANY_FLT,
	NUMBER_OF_CM_ALM 
} tCmAlmId;


typedef enum
{
	UNKNOWN = 0,                ///< Not stopped or never stopped
	OFF_REQUESTED,              ///< Application requested to stopped
	STOP_BREAKER,               ///< Stopped because of breaker tripped
	STOP_PRESSURE_SWITCH,       ///< Stopped because of pressure switch activation
	STOP_PRESSURE_HIGH,         ///< Stopped because of too high pressure
	STOP_PRESSURE_LOW,          ///< Stopped because of too low pressure
	STOP_AIRFLOW,               ///< Stopped because no airflow detected
	STOP_POWER,                 ///< Stopped because no power detected
} tStopReason;
	
	
typedef struct
{
	OutputTypeDef					Command;
	bool							Out_LLV;	
	bool							Start_Permit;					
	InputTypeDef					ConnectorFBK;
	InputTypeDef					NoConnectorFBK;
	InputTypeDef					CircuitBreaker;	
	InputTypeDef					Klixon;
	InputTypeDef					HighPressureSwitch;	
	InputTypeDef					LowPressureSwitch;
	tCommand						Cmd;
	tPower							powerLevel;
	tState							PreState;
	tState							NewState;
	tState							state;
	FunctionalState					RealDO;
	SetTimerTypeDef					Tmr_holdTime;
	
}CompressorTypeDef;


typedef struct
{
	FLOAT   Bypass_LPT_TrigeVal; 
	FLOAT   Bypass_LPT_RestVal; 
	FLOAT   Bypass_HPT_TrigeVal; 
	FLOAT   Bypass_HPT_RestVal; 
	FLOAT   Cutoff_LPT_TrigeVal; 
	FLOAT   Cutoff_LPT_RestVal; 
	FLOAT   Cutoff_HPT_TrigeVal; 
	FLOAT   Cutoff_HPT_RestVal; 
} tPressurePretectParm;

typedef struct
{        
	bool   FeqUpShedding_HPT;    
	bool   FeqDnShedding_HPT;  
	bool   ReturnOil;
	int8_t	FeqAj;        
} stPressurePretect;
		
extern void CompressorInit (void);
extern void CompressorProcess (void);
extern bool StartCompressor(tCompressorId id);
extern void ShutDownCompressor(tCompressorId id);
extern bool StopCompressor(tCompressorId id);
extern bool CheckCompReadytoSart(tCompressorId Id);
extern bool CompressorInPerm(BYTE Unit);
extern bool CompressorCompOff(BYTE Unit);
extern bool CheckCompRunning(tCompressorId Id);
extern bool CheckCompReadytoStop(tCompressorId Id);
extern bool CompressorGetAlarms(tCmAlmId Id);
extern void CompressorSetPowerRequest (tCompressorId Id,tCommand cmd, tPower powerLevel);
extern DWORD GetCompressorProtectionTime(tCompressorId Id, bool *timetype);
extern BYTE CompressorGetCompSta(tCompressorId Id);
extern void CompressorManage_Comp(BYTE Percent, BYTE Redunce);
extern void AnalogValAboveLimite(bool * pTrige, FLOAT In, FLOAT Limt_Trg, FLOAT Limt_Rst,bool Rst);
extern void AnalogValBlowLimite(bool * pTrige,FLOAT In, FLOAT Limt_Trg, FLOAT Limt_Rst, bool Rst);
extern void CompressorLpHpProction(void);
extern bool CompressorInhbCheck (tCompressorId id);
extern void CompressorSimRequest (tCompressorId id,bool En, WORD Freq,WORD speed);
extern void CompressorGetInvCmd(tCompressorId id,WORD * Freq, WORD *speed);
extern WORD GetComp_Freq(tCompressorId Id);
extern void CompressorGetInvCmd_Display(tCompressorId id,WORD * Freq1, WORD * speed1);
extern bool CompressorGetCompEnable(void);
extern bool GetUnit1SatProtecting(void);
extern bool GetUnit2SatProtecting(void);
extern void CompressorsTimeManagement(void);
extern void ResetFaultsCompressors(void);

#endif
//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
