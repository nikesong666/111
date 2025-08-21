
#ifndef _CONDENSER_H
#define _CONDENSER_H

#include "UserApp_Type.h"
#include "FaultDetection.h"

typedef enum
{
	CAP_OFF = 0,                   ///< Command the condenser to stop immediately
	CAP_AUTO,
	//HALF_CAPABLITY,
	FULL_CAPABLITY,                ///< Command the condenser to run at low speed
	NUMBER_OF_CAPABLITY_LEVELS     ///< Number of speed levels. Always last.
} tCapability;

typedef enum
{
	COND1_CBK = 0,      ///< Breaker tripped error
	COND1_OT,
	COND1_FBK_L,
	COND1_FBK_H,      
	COND1_FB_SUC_LOCK,
    COND1_FBK_CONFIRM,
	COND1_ANY_FLT,      
	
} tCondAlarms;

typedef enum
{
	COND1 = 0,           
	NUM_OF_COND           ///< Number of heaters. Always last.
} tCondenserId;

typedef struct
{
	OutputTypeDef			Command;
	InputTypeDef			ConnectorFBK;
	InputTypeDef			NoConnectorFBK;
	InputTypeDef			CircuitBreaker;	
	InputTypeDef			Thermostat;	
	FunctionalState		    NewState;
	FunctionalState		    RealDO;
    FaultTypeDef			FBkConfirmFault;
    bool                    Fbk_Confirmed;
} CondenserTypeDef;
	
extern void CondenserInit (void);
extern void ResetCondenserFaults(void);
extern void CondenserProcess (void);
extern void CondenserManage(tCondenserId id, tCapability request);
extern bool CondenserGetRunStatus(tCondenserId id);
extern bool CondenserGetAlarms (tCondAlarms Id);
extern void CondenserTimeManagement(void);
bool CondAllowComp(void);

#endif
//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
