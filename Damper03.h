
#ifndef _DAMPER03_H
#define _DAMPER03_H

#include "UserApp_Type.h"
#include "FaultDetection.h"

typedef enum
{	
	FA_DMP1= 0,      ///< Fresh air damper  
	FA_DMP2,    
	FA_DMP3,
	FA_DMP4,		
	NUM_OF_AI_DMP           ///< Number of outputs. Always last.
} tAIDamperTypes;

typedef struct
{
	bool Simulated;
	BYTE PreRequestDamperPosition;
	BYTE PreCurPos_Vitral;
	BYTE RequestDamperPosition;
	BYTE  ActualPosition;
	FLOAT CurrentPosition;
	FLOAT calibrationOpenRes;  ///<calibration value at Open position
	FLOAT calibrationCloseRes; ///<calibration value at Close position
	FLOAT  feedbackVal;

} tAIDamperPostion;

typedef struct
{
	bool fad_open_fault;
	bool fad_close_fault;
	FaultTypeDef   fad_stick;
} tAIDamperAlarms;

typedef enum
{  
	CALIBRATE_FLT= 0, 
	POS_FLT, 
	NUM_OF_AI_DMP_ALARM,
} tAIDampAlarmId;

typedef struct
{
	DWORD TimeoutOpen;
	DWORD TimeoutClose;
	DWORD TimeoutChange;
	FLOAT feedbak_Opn_val;
	FLOAT feedbak_Cls_val;		 
} tAIDampConfig;

typedef struct
{
	bool outputOpen;
	bool outputClose;
} tAIDampOutputs;

typedef struct
{
	SetTimerTypeDef 	timerMoving;
	bool	   			positionChangeRequested;
	bool				positionFastMove;
} tAIDampControl;

extern void AIDmperInit (void);
extern void AIDmperProcess (void);
extern void AIDmperCalibration(void);
extern void AIDamperUpdateActualPosition(tAIDamperTypes DamperType);
extern void AIDamperSetPosition (tAIDamperTypes DamperType,BYTE position, bool fastReq);
extern void AIDamperSetPositionSimulation (tAIDamperTypes DamperType,bool Simulate,BYTE Position);
extern void AIDamperCalculateActualPosition(tAIDamperTypes DamperType);
extern BYTE AIDamperGetActualPosition(tAIDamperTypes DamperType);	
extern BYTE AIDamperGetDemandPosition(tAIDamperTypes DamperType);
extern DWORD AIDamperGetChangeCount(tAIDamperTypes DamperType);
extern bool AIDamperGetAlarms(tAIDamperTypes DmpId, tAIDampAlarmId Id);
extern void AIDamperStartCalibration(void);
extern void AIDamperPeriodicTask (void);
extern void AIDamperFinshCalibration (void);


#endif
//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
