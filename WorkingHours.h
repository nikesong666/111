#ifndef _WORKINGHOURS_H
#define _WORKINGHOURS_H

#include "UserApp_Type.h"


typedef enum 
{
	RH_EFM = 0,
	RH_EMG_INV,
	RH_CFM1,
	RH_CM1,
	RH_CM2,
	FAT_DAM,
	RAT_DAM,
	EXA_DAM,
	NUM_ID
} tId;


extern void WorkHourInit(void);
extern void WorkHourProcess(void);
extern DWORD GetWorkHourCounterTime(tId Id);
extern void RstWorkHourRunHours(bool value);
extern void SaveDamperCount(tId Id, DWORD Cnt);
extern DWORD ReadDamperCount(tId Id);
extern FLOAT ReadTotolPow(void);

#endif
//}    
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/

