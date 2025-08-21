#ifndef _SYSTEMMODES_H
#define _SYSTEMMODES_H

#include "UserApp_Type.h"


typedef enum 
{
	MODE_INVALID = 0,
	MODE_OFF,
	MODE_AUTO,
	MODE_MANUAL_COOL,
	MODE_VENT,
	MODE_EMER_VENT,
	MODE_PRECOOLING,
	MODE_FIRE,
	MODE_SELFTEST,
	NUMBER_OF_MODES 
} tMode;

typedef enum
{
	WAIT_SELFTEST = 0,
	VENT_TEST,
	VENT_STOP,
	VENT_TEST_CHECK,
	DMP_TEST,
	DMP_CHECK,
	SELFTEST_END,	
}eSubSlefTestSta;

typedef enum 
{
	INVALID = 0,
	AUTO,
	MANUAL_COOL,
	VENT,
	EMER_VENT,
	HVAC_OFF,
	TEST,
	COVID,
	SELFTEST,
	NUMBER_OF_TMSMODES 
} tTmsMode;

typedef struct
{
	bool  TCMS_IN_FIRE;
	bool  TCMS_OUT_FIRE;
	bool  TCMS_WASH;
	bool  AirCl_On;
	bool  Fad_Opn;
	bool  Fad_Cls;
	bool  Exad_Cls;
	bool  Exit_Precool;
	bool  Carload_Valid;
	SHORT Carload;
}tsTmsSpcCmd;

typedef struct
{
	bool  Power_On_Bus;
	bool  Reduce1;
	bool  Reduce2;
	bool  Sleep;
	bool  Force_DmpCls;
	bool  Outsied_Fire;//CLS DMP
	bool  Comp_Permision_Tms;
	bool  Door_Opn;
	bool  AllDoor_Cls;
	bool  Stand_Still;

	bool Hvac_Enable;
	bool DDU_Off	;
	bool DDU_Auto; 
	bool DDU_Manual; 
	bool DDU_Vent; 
	bool Offset_A1;
	bool Offset_B1;
	bool Offset_A2;
	bool Offset_B2;	
	bool ACD_Sta;
	bool CarWeight_Valid;
    bool Setpoint_Valid;	
    bool OtherUnit_Valid;
    bool Parm_Chage;
    bool MvbLost;
	tSelectorMode Mode_Switcher;
	tSelectorTmp  Temp_Switcher;
	SHORT		  CarWeight;
	SHORT		  Parm_DmpCls;
	SHORT         CTxAC401_TargetTemp;
	FLOAT 		  Fat_OtherUnit;

}tsCmd;

typedef enum
{
	IN_TESTING = 1,
	TEST_PASSED,
	TEST_FAILED,	
}eSelfTestSta;

typedef enum
{
	UNIT1_FP = 0,
	UNIT2_FP,
	EXHAUST11_TEMP,
	EXHAUST12_TEMP,
	EXHAUST21_TEMP,
	EXHAUST22_TEMP,
	CM1_CUR_C1,
	CM1_CUR_C2,
	CM1_CUR_C3,
	CM1_THREE_PHASE,
	CM2_CUR_C1,
	CM2_CUR_C2,
	CM2_CUR_C3,
	CM2_THREE_PHASE,
	CM3_CUR_C1,
	CM3_CUR_C2,
	CM3_CUR_C3,
	CM3_THREE_PHASE,
	CM4_CUR_C1,
	CM4_CUR_C2,
	CM4_CUR_C3,
	CM4_THREE_PHASE,
	EFM1_CUR_C1,
	EFM1_CUR_C2,
	EFM1_CUR_C3,
	EFM1_THREE_PHASE,
	EFM2_CUR_C1,
	EFM2_CUR_C2,
	EFM2_CUR_C3,
	EFM2_THREE_PHASE,
	CFM1_CUR_C1,
	CFM1_CUR_C2,
	CFM1_CUR_C3,
	CFM1_THREE_PHASE,
	CFM2_CUR_C1,
	CFM2_CUR_C2,
	CFM2_CUR_C3,
	CFM2_THREE_PHASE,
	SYS_COOL_ABNORMAL,
	SYS_SHS1_ABNORMAL,
	SYS_SHS2_ABNORMAL,
	SYS_SHS3_ABNORMAL,
	SYS_SHS4_ABNORMAL,
	UNIT1_SYS1_REFR_LEAK,
	UNIT1_SYS2_REFR_LEAK,
	UNIT2_SYS1_REFR_LEAK,
	UNIT2_SYS2_REFR_LEAK,
	SYS_VOLT_U,
	SYS_VOLT_V,
	SYS_VOLT_W,
	NUMBER_OF_SYS_ALM 
} tPHM_AlmId;


typedef enum
{
	T_VOLT_U = 0,
	T_VOLT_V,
	T_VOLT_W,
	NUMBER_OF_VOLT
}tSys_volt_id;

typedef struct
{
	bool  Modechange;
	BYTE  TmsMode;
	CHAR  UIC_Offset;
	CHAR  Setpoint;
	bool  WarmStrongSp;
	bool  Vac_On;
}tsTmsCmd;

typedef struct
{
	bool  SimEn;
	BYTE  SimVal;
}tsSimlate;


extern void ModesInit(void);
extern void ModesProcess(void);
extern void ModesElementManagement(void);
extern tMode ModesGetMode(void);
extern void SimSysMode(bool, BYTE);
extern bool GetLocalControlMode(void);
extern eSelfTestSta GetSelfTestStatus(void);
extern void ResetSaloonLock(void);
extern bool GetCoolingCondition (void);
extern BYTE Fresh_Damper_Position_Process(void);
extern tsCmd GetGlobalCmd(void);

#endif
/***************************************************************************/
/*    End of file */
/***************************************************************************/
