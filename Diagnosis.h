
#ifndef _DIAGNOSIS_H
#define _DIAGNOSIS_H

#include "UserApp_Type.h"

#define DIAGNOSIS_MAX_ALARM_BITS        (21*8)
#define DIAGNOSIS_ALARMS_ARRAY_SIZE     ((DIAGNOSIS_MAX_ALARM_BITS + 7)/8)

typedef enum
{	
    //0~7
    UNIT1_EFM_FT = 0,
	UNIT1_COND_FT,
	UNIT1_COMP1_FT,
	UNIT1_COMP2_FT,
	UNIT1_FAD1_FT,
	UNIT1_FAD2_FT,
	UNIT1_FAD3_FT,
	UNIT1_FAD4_FT,
    //8~15
    UNIT1_RAD1_FT,
	UNIT1_RAD2_FT,
	UNIT1_RAD3_FT,
	UNIT1_RAD4_FT,
	UNIT1_EAD1_FT,
	UNIT1_EAD2_FT,
    UNIT1_AP_FT,
    UNIT1_EMGINV_FT,
    //16~23
	UNIT1_HPS1_FT,
	UNIT1_HPS2_FT,
	UNIT1_LPS1_FT,
	UNIT1_LPS2_FT,
	UNIT1_CM1_FBK_FT,
	UNIT1_CM2_FBK_FT,
	UNIT1_COND_FBK_FT,
	UNIT1_COND_OT_FT,
	//24~31
	UNIT1_COND_CBK_FT,
	UNIT1_EVAP_FBK_FT,
	UNIT1_EVAP_OT_FT,
	UNIT1_EVAP_CBK_FT,
	UNIT1_SAT_FT,
	UNIT1_RAT_FT,
	UNIT1_FAT_FT,
	UNIT1_RS485_FT,

	//32-39
	Reserved32,
	Reserved33,
	Reserved34,
	Reserved35,
	Reserved36,
	Reserved37,
	Reserved38,
	Reserved39,
	//40-47
	Reserved40,
	Reserved41,
	Reserved42,
	Reserved43,
	Reserved44,
	Reserved45,
	Reserved46,
	Reserved47,
	//48-55
    UNIT2_EFM_FT,
	UNIT2_COND_FT,
	UNIT2_COMP1_FT,
	UNIT2_COMP2_FT,
	UNIT2_FAD1_FT,
	UNIT2_FAD2_FT,
	UNIT2_FAD3_FT,
	UNIT2_FAD4_FT,
    //56~63
    UNIT2_RAD1_FT,
	UNIT2_RAD2_FT,
	UNIT2_RAD3_FT,
	UNIT2_RAD4_FT,
	UNIT2_EAD1_FT,
	UNIT2_EAD2_FT,
    UNIT2_AP_FT,
    UNIT2_EMGINV_FT,
    //64~72
	UNIT2_HPS1_FT,
	UNIT2_HPS2_FT,
	UNIT2_LPS1_FT,
	UNIT2_LPS2_FT,
	UNIT2_CM1_FBK_FT,
	UNIT2_CM2_FBK_FT,
	UNIT2_COND_FBK_FT,
	UNIT2_COND_OT_FT,
	//73~79
	UNIT2_COND_CBK_FT,
	UNIT2_EVAP_FBK_FT,
	UNIT2_EVAP_OT_FT,
	UNIT2_EVAP_CBK_FT,
	UNIT2_SAT_FT,
	UNIT2_RAT_FT,
	UNIT2_FAT_FT,
	UNIT2_RS485_FT,

	//80-87
	Reserved80,
	Reserved81,
	Reserved82,
	Reserved83,
	Reserved84,
	Reserved85,
	Reserved86,
	Reserved87,
	//88-95
	Reserved88,
	Reserved89,
	Reserved90,
	Reserved91,
	Reserved92,
	Reserved93,
	Reserved94,
	Reserved95,
	//96-103
	Reserved96,
	Reserved97,
	Reserved98,
	Reserved99,
	Reserved100,
	Reserved101,
	Reserved102,
	Reserved103,
	//104-111
	Reserved104,
	Reserved105,
	Reserved106,
	Reserved107,
	Reserved108,
	Reserved109,
	Reserved110,
	Reserved111,
	//112-119
	Reserved112,
	Reserved113,
	Reserved114,
	Reserved115,
	Reserved116,
	Reserved117,
	Reserved118,
	Reserved119,
	//120-127
	Reserved120,
	Reserved121,
	Reserved122,
	Reserved123,
	Reserved124,
	Reserved125,
	Reserved126,
	Reserved127,
	//128-135
	Reserved128,
	Reserved129,
	Reserved130,
	Reserved131,
	Reserved132,
	Reserved133,
	Reserved134,
	Reserved135,
	//136-143
	Reserved136,
	Reserved137,
	Reserved138,
	Reserved139,
	Reserved140,
	Reserved141,
	Reserved142,
	Reserved143,
	//144-151
	Reserved144,
	Reserved145,
	Reserved146,
	Reserved147,
	Reserved148,
	Reserved149,
	Reserved150,
	Reserved151,
	NUMBER_OF_ALARMS    ///< Number of alarms. Always last.
} tDiagAlarmId;

extern BYTE FaultReset(void);
extern void DiagInit (void);
extern void DiagProcess(void);
extern bool DiagGetAlarm (tDiagAlarmId alarmId);
extern void DiagGetAlarmsArray (BYTE alarmsArray[DIAGNOSIS_ALARMS_ARRAY_SIZE]);
extern BYTE DiagGetAlarmByte (BYTE Num);
extern bool pcmonitor_diag_proc(uint8_t *msgDataIn, int msgLenIn, uint8_t *msgDataOut, int * msgLenOut);
extern bool DiagGetEXIO1Status(void);
extern bool DiagGetEXIO2Status(void);
extern bool DiagGetEXIO1ComErr(void);
extern bool DiagGetEXIO2ComErr(void);
extern void ResetEXIOFaults(void);




#endif
//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
