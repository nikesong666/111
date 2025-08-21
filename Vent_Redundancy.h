#ifndef _REDUNANCY_H
#define _REDUNANCY_H

#include "UserApp_Type.h"
#include "FaultDetection.h"

typedef struct
{
    InputTypeDef			CircuitBreaker;
	InputTypeDef			Thermostat ;
	InputTypeDef			Feedback;
	bool					Efm_On;
	FunctionalState			RealDO;
} RednEfmTypeDef;

typedef enum
{
	REDN_CB = 0,
	REDN_OT,
	REDN_FBK,
	REDN_FBK_LOCK
} tRednEfmAlarmsID;


extern void Redundancy_Init(void);
extern void Redundancy_Process(void);
extern bool RedundancyEvapGetAlarms(tRednEfmAlarmsID id);


#endif
//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
