
#ifndef _DAMPER02_H
#define _DAMPER02_H

#include "UserApp_Type.h"
#include "AppTimer.h"

#define DMP_OPEN_PECENT1   60
#define DMP_OPEN_PECENT2   80
#define DMP_OPEN_PECENT3   100

#define DMP_PALOAD_AW1   	24
#define DMP_PALOAD_AW2    48


typedef enum
{
	RA_DMP1 = 0,      
	RA_DMP2,    
	RA_DMP3,
	RA_DMP4,
	EX_DMP1,
	EX_DMP2,
		
	NUMBER_OF_DI_DAMPERS           ///< Number of outputs. Always last.
} tDIDamperTypes;

typedef struct
{	
	bool Opn_Fbk;
	bool Simulated;
	BYTE PreRequestDamperPosition;
	BYTE RequestDamperPosition;
	BYTE ActualPosition;
	FLOAT CurrentPosition;
} tDIDamperPostion;

typedef struct
{
	bool dmp_open_fault;
	bool dmp_close_fault;
} tDIDamperAlarms;

typedef enum
{
	RD1_FT = 0,      
	RD2_FT, 
	RD3_FT,      
	RD4_FT, 
	EXD1_FT, 
	EXD2_FT, 
	NUM_OF_DMP_FLT,
} tDIDamperAlarmId;

typedef struct
{
	DWORD   TimeoutOpen;
	DWORD   TimeoutClose;
	DWORD	TimeoutChange;	 
} tDIDamperConfig;
//typedef struct
//{

//}tAIDmpCalibrate;

typedef struct
{
	bool outputOpen;
	bool outputClose;
} tDIDamperOutputs;

typedef struct
{
	SetTimerTypeDef 	timerMoving;
	bool	   					positionChangeRequested;
} tDIDamperControl;

extern void DIDamperInit (void);
extern void DIDamperProcess (void);
extern void DIDamperCalibration(void);
extern void DIDamperUpdateDamperActualPosition(tDIDamperTypes DamperType);
extern void DIDamperSetPosition (tDIDamperTypes DamperType,BYTE position);
extern void DIDamperSetPositionSimulation (tDIDamperTypes DamperType,bool Simulate,BYTE Position);
extern void DIDamperCalculateActualPosition(tDIDamperTypes DamperType);
extern BYTE DIDamperGetActualPosition(tDIDamperTypes DamperType);	
extern BYTE DIDamperGetDemandPosition(tDIDamperTypes DamperType);
extern DWORD DIDamperGetChangeCount(tDIDamperTypes DamperType);
extern bool DIDamperGetAlarms(tDIDamperAlarmId Id);
extern void ResetDIDamperFaults(void);
extern void DIDamperStartCalibration(void);
extern void DIDamperPeriodicTask (void);
extern BYTE DIDamperGetOpenPecent(void);
extern bool DIDamperGetSimulated(tDIDamperTypes DamperType);
extern void DIDamperFinshCalibration(void);

#endif
//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
