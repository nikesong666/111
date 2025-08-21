#ifndef _REGULATION_H
#define _REGULATION_H

#include "UserApp_Type.h"

typedef enum
{
	HVAC_COOLING_UNIT = 0,           ///< HVAC compressor
	NUMBER_OF_POW_ELEMENTS          ///< Number of power elements. Always last.
} tPowerElementId;


typedef enum
{
	SDOWN_REGION = 0,
	DOWN_REGION,
	KEEP_REGION,
	UP_REGION,
	SUP_REGION 
} tRegion;


typedef struct
{
	FLOAT total;
	FLOAT proporcional;
	FLOAT integral;
	BYTE tiempo;
}tPI;

typedef struct
{
	FLOAT   Kp;
	FLOAT   Ki;
	WORD    Ti;
	FLOAT   IMax;                          
	FLOAT   IMin; 
	FLOAT 	KMax;
	FLOAT 	KMin; 
	FLOAT 	TMax; 
	FLOAT 	TMin;
	FLOAT 	accumulationUpperLimit;	///< integral accumulation, upper limit
	FLOAT 	accumulationLowerLimit;	///< integral accumulation, lower limit
	FLOAT 	integrationUpperLimit;	///< integral reset, upper limit
	FLOAT 	integrationLowerLimit;	///< integral reset, lower limit
}tPiCoolParam;

extern void RegulationInit (void);
extern void RegulationProcess (void);
extern void Process_ElementsPower (void);
extern BYTE GetElementPower(tPowerElementId id);
extern bool pcmonitor_regulation_proc(uint8_t *msgDataIn, int msgLenIn, uint8_t *msgDataOut, int * msgLenOut);
extern bool Get_forcedSetpoint_Flag(void);
extern FLOAT Get_forcedSetpoint(void);

#endif
//}    
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
