/*************************************************************************
**		Include Files																											**
*************************************************************************/
#include <rthw.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "uApp.h"
#include "UserApp_Include.h"

/*************************************************************************
**		Definition,Const																									**
*************************************************************************/
#define EMER_TIME_TICK			(50*60000)
#define PRECOOLING_MAX_MS		(15*60000)
#define RETURN_DAMPER_OPEN		(50)
#define EFM_DELAY_STOP_TIME		(60000)
#define DAMPER_AUTO_AJUST		(0xAA)
#define FAD_DOOR_OPN_VAL		(15)
#define FAD_1_3_VAL				(35)
#define FAD_2_3_VAL				(40)
#define FAD_3_3_VAL				(60)
#define RAD_FULLOPN_VAL			(70)
#define EAD_FULLOPN_VAL			(100)
/****************************************************************************
    Variables
****************************************************************************/
static tMode					SystemMode = MODE_OFF;                       ///< Variable to store the system mode.
static tsSimlate  				Sim_SysMode;
static SetTimerTypeDef			PreConditioningTimer;                               ///< Timer for pre-conditioning
static SetTimerTypeDef			SelfTestTimer;                               ///< Timer for pre-conditioning
static SetTimerTypeDef			EmgVet_Timer;
static SetTimerTypeDef          Dmp_Cls_Tmr;

static SetTimerTypeDef			Reduce_Delay_Timer;
static eSubSlefTestSta 			SelfTestStep = WAIT_SELFTEST;

//static bool									PreConditioningPermission;							///< Pre-conditioning permission flag
static eSelfTestSta					SelftestSta; 
static bool							Local_Ctr = false;
static bool							CoolingCondition = false;

static tsCmd						gCommand;
static WORD                         MVB_Dmp_Cls_Tmr;                    
/*************************************************************************
**		Function																													**
*************************************************************************/
void ModesInit(void);
void ModesProcess(void);
void ModesElementManagement(void);
tMode ModesGetMode(void);
bool GetLocalControlMode(void);
eSelfTestSta GetSelfTestStatus(void);
void ResetSaloonLock(void);
bool GetCoolingCondition (void);
BYTE Fresh_Damper_Position_Process(void);
void Cmd_Update(void);
extern int GetResetReason(void);

/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/
void SelfTestProcess(void);
/*************************************************************************
* Function Name	:	ModesInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void ModesInit(void)
{	
	SystemMode = MODE_OFF;
	SetTimeout(&PreConditioningTimer, 0);
	SetTimeout(&SelfTestTimer, 10000); 
	// if(GetResetReason()==RESET_POWR)
	// {
	 	
	// }
	// else
	// {
	// 	SetTimeout(&SelfTestTimer, 0); 
	// }
//#if DEBUG	
//	SetTimeout(&SelfTestTimer, 10000); 
//#else
//	SetTimeout(&SelfTestTimer, 110000); 
//#endif
	SetTimeout(&EmgVet_Timer, EMER_TIME_TICK);  
	SetTimeout(&Reduce_Delay_Timer, 0);

}

/*************************************************************************
* Function Name	:	Cmd_Update
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void Cmd_Update(void)
{
	fromInfo *pMvb = GetMVBInformation();
	tMasterInfo * pMasterMsg = GetMasterInfo();
	
	if(MASTER==GetEHCUType())
	{
		pMvb = GetMVBInformation();
		gCommand.Power_On_Bus   = pMvb->CTAC4C1_TrainCmd.bits.Power_On_Bus;
		gCommand.Reduce1        = pMvb->CTAC4C1_TrainCmd.bits.Reduce1;
		gCommand.Reduce2		 = pMvb->CTAC4C1_TrainCmd.bits.Reduce2;
		gCommand.Sleep      	 = pMvb->CTAC4C1_TrainCmd.bits.Sleep;
		gCommand.Force_DmpCls    = pMvb->CTAC4C1_TrainCmd.bits.Force_DmpCls;
		gCommand.Outsied_Fire    = pMvb->CTAC4C1_TrainCmd.bits.Outsied_Fire;
		gCommand.Comp_Permision_Tms = pMvb->CTxAC4C2.bits.Comp1_Permit;
		gCommand.Hvac_Enable        = pMvb->CTAC4C1_TrainCmd.bits.Hvac_Enable;
		gCommand.DDU_Off        = pMvb->CTxAC4C2.bits.DDU_Off;
		gCommand.DDU_Auto       = pMvb->CTxAC4C2.bits.DDU_Auto;
		gCommand.DDU_Manual     = pMvb->CTxAC4C2.bits.DDU_Manual;
		gCommand.DDU_Vent       = pMvb->CTxAC4C2.bits.DDU_Vent;
 		gCommand.Offset_A1       = pMvb->CTxAC4C2.bits.Offset_A1;
        gCommand.Offset_A2       = pMvb->CTxAC4C2.bits.Offset_A2;
        gCommand.Offset_B1       = pMvb->CTxAC4C2.bits.Offset_B1;
        gCommand.Offset_B2       = pMvb->CTxAC4C2.bits.Offset_B2;
        gCommand.CTxAC401_TargetTemp = pMvb->CTxAC401_TargetTemp;
        gCommand.Setpoint_Valid = pMvb->CTxAC4C2.bits.Sp_Vaild;
		gCommand.Mode_Switcher  = GetSelectorMode();
		gCommand.Temp_Switcher  = GetSelectorTemp();
        gCommand.Fat_OtherUnit  = GetSalveInfo()->ExtTemp*0.1f;
        gCommand.OtherUnit_Valid = GetSalveInfo()->Unit2Sta2.bits.Ext_Valid;
        gCommand.Parm_Chage = pMvb->CTAC4C1_TrainCmd.bits.Parm_Chage;
		gCommand.Parm_DmpCls = pMvb->CTAC405_Parm_DmpCls;
        gCommand.MvbLost = !GetLifeWordOK();
        gCommand.CarWeight_Valid = pMvb->CTxAC4C2.bits.CarWeight_Valid;
        gCommand.CarWeight = pMvb->CTxAC400_CarWeight;    
        gCommand.Door_Opn  = pMvb->CTAC4C1_TrainCmd.bits.Door_Opn;
        gCommand.Stand_Still  = pMvb->CTAC4C1_TrainCmd.bits.Stand_Still;
        gCommand.AllDoor_Cls  = pMvb->CTAC4C1_TrainCmd.bits.AllDoor_Cls;
         
	}
	else
	{
		pMasterMsg = GetMasterInfo();
		gCommand.Power_On_Bus   = pMasterMsg->Train_Cmd.bits.Power_On_Bus;
		gCommand.Reduce1        = pMasterMsg->Train_Cmd.bits.Reduce1;
		gCommand.Reduce2		 = pMasterMsg->Train_Cmd.bits.Reduce2;
		gCommand.Sleep      	 = pMasterMsg->Train_Cmd.bits.Sleep;
		gCommand.Force_DmpCls    = pMasterMsg->Train_Cmd.bits.Force_DmpCls;
		gCommand.Outsied_Fire    = pMasterMsg->Train_Cmd.bits.Outsied_Fire;
		gCommand.Comp_Permision_Tms = pMasterMsg->Valid_Flag.bits.Comp_Permit;
		gCommand.Hvac_Enable        = pMasterMsg->VAC_Cmd.bits.Hvac_Enable;
		gCommand.DDU_Off        = pMasterMsg->VAC_Cmd.bits.DDU_Off;
		gCommand.DDU_Auto       = pMasterMsg->VAC_Cmd.bits.DDU_Auto;
		gCommand.DDU_Manual     = pMasterMsg->VAC_Cmd.bits.DDU_Manual;
		gCommand.DDU_Vent       = pMasterMsg->VAC_Cmd.bits.DDU_Vent;
		gCommand.ACD_Sta      = pMasterMsg->Valid_Flag.bits.ACD1&&pMasterMsg->Valid_Flag.bits.ACD2;
		gCommand.Mode_Switcher  = (tSelectorMode)pMasterMsg->Mode_Selcetor;
		gCommand.Temp_Switcher  = (tSelectorTmp)pMasterMsg->Temp_Selcetor;
        gCommand.Fat_OtherUnit  = pMasterMsg->ExtTemp*0.1f;
        gCommand.OtherUnit_Valid = pMasterMsg->Valid_Flag.bits.Ext_Valid;
        gCommand.Parm_DmpCls = pMasterMsg->CTAC405_Parm_DmpCls;
        gCommand.Parm_Chage = pMasterMsg->Valid_Flag.bits.Parm_Chage;    
        gCommand.MvbLost    =  pMasterMsg->Train_Cmd.bits.Mvb_Lost;
        gCommand.Offset_A1       = pMasterMsg->VAC_Oft.bits.Offset_A1;
        gCommand.Offset_A2       = pMasterMsg->VAC_Oft.bits.Offset_A2;
        gCommand.Offset_B1       = pMasterMsg->VAC_Oft.bits.Offset_B1;
        gCommand.Offset_B2       = pMasterMsg->VAC_Oft.bits.Offset_B2;
        gCommand.CTxAC401_TargetTemp = pMasterMsg->Setpoint;
        gCommand.Setpoint_Valid = pMasterMsg->Valid_Flag.bits.Sp_Valid;
        gCommand.CarWeight_Valid = pMasterMsg->VAC_Cmd.bits.CarWeight_Valid;
        gCommand.CarWeight = pMasterMsg->CTxAC400_CarWeight; 

        gCommand.Door_Opn  = pMasterMsg->Door_Sta.bits.Door_Opn;
        gCommand.Stand_Still  = pMasterMsg->Door_Sta.bits.Stand_Still;
        gCommand.AllDoor_Cls  = pMasterMsg->Door_Sta.bits.AllDoor_Cls;
    }
}

/*************************************************************************
* Function Name	:	AutoMode_Transform
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
tMode AutoMode_Transform(void)
{
	static BYTE TransSta = 0;
	FLOAT fat,rat;

	switch (TransSta)
	{
	case 1://Auto
		return MODE_AUTO;

	case 2://Precooling
		if(!GetFatValue(&fat)&&!GetRatValue(&rat))
		{
			if(rat<GetTargetSetpoint(COACH_SALOON))
			{
				TransSta = 1;
			}
			else if(Expired(&PreConditioningTimer))
			{
				TransSta = 1;
			}
		}
		else
		{
			TransSta = 1;
		}	
		return MODE_PRECOOLING;

	default:
	case 0:
		if(!GetFatValue(&fat) && !GetRatValue(&rat))
		{
			if((fat>25.0f) && (rat>(GetTargetSetpoint(COACH_SALOON)+3.0f)))
			{
				TransSta = 2;
				SetTimeout(&PreConditioningTimer,PRECOOLING_MAX_MS);
			}
			else
			{
				TransSta = 1;
			}
		}
		else
		{
			TransSta = 1;
		}
		return MODE_AUTO;
	}
}

/*************************************************************************
* Function Name	:	ModesProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void ModesProcess(void)
{
	FLOAT RetAvg,faTemp;
	bool b_EmgVent;	
	//BYTE TmsMode;

	GetFatValue(&faTemp);
	GetRatValue(&RetAvg);
#if !DEBUG
	if(SelfTestStep!=SELFTEST_END)
	{
		SystemMode = MODE_SELFTEST;
		return;
	}
#endif

	if(ACDLost())
	{
		b_EmgVent = true;
	}
	else 
	{
		b_EmgVent = false;
		SetTimeout(&EmgVet_Timer, EMER_TIME_TICK);  
	}
	
	Cmd_Update();
	switch (gCommand.Mode_Switcher)
	{
	case CODE_TCMS:
		Local_Ctr =  false;
		if(!gCommand.Hvac_Enable || gCommand.Sleep)
		{
			SystemMode = MODE_OFF;
		}
		else if (gCommand.DDU_Off == true)
		{
			SystemMode = MODE_OFF;
		}
		else if (b_EmgVent && (SystemMode != MODE_OFF))
		{
			if(Expired(&EmgVet_Timer))
			{
			}
			SystemMode = MODE_EMER_VENT;
		}		
		else if(gCommand.DDU_Vent)
		{
			SystemMode = MODE_VENT;
		}
		else if(gCommand.DDU_Manual )
		{
			SystemMode = MODE_MANUAL_COOL;
		}	
		else if(gCommand.DDU_Auto)
		{
			SystemMode = AutoMode_Transform();
		}
		else
		{
			SystemMode = MODE_OFF;
		}
		break;

	case CODE_AUTO:
		SystemMode = AutoMode_Transform();
		Local_Ctr =  true;
		break;

	case CODE_VENT:
		SystemMode = MODE_VENT;
		Local_Ctr =  true;
		break;

	case CODE_MANUAL:
		SystemMode = MODE_MANUAL_COOL;
		Local_Ctr =  true;
		break;

	case CODE_OFF:
	default:
		SystemMode = MODE_OFF;
		Local_Ctr =  true;
		break;
	}
        
    if (b_EmgVent && SystemMode != MODE_OFF && SystemMode != MODE_PRECOOLING)
    {
        SystemMode = MODE_EMER_VENT;
    }
    else if (gCommand.MvbLost && (gCommand.Mode_Switcher != CODE_OFF))
    {
        SystemMode = MODE_VENT;
    }
    else if (GetRs485CommFlt()&& GetEHCUType()==SALVE)
    {
        SystemMode = MODE_VENT;
    }
    
    
    
	//================================================================
	if(Sim_SysMode.SimEn)
	{
		SystemMode = Sim_SysMode.SimVal;
	}
	else
	{
		Sim_SysMode.SimVal = SystemMode;
	}	
}

/*************************************************************************
* Function Name	:	ModesElementManagement
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void ModesElementManagement(void)
{
	BYTE Saloon_CoolAuxPwr = 0;
	BYTE CoolReduce;
	static tEvapSpeed EFM_cmd;
	static bool Test = false;
	BYTE FreshDamperPos = 35;
	BYTE ReturnDamperPos = 0;	
	BYTE ExhaustDamperPos = 0;	
	bool FastCls = false;
    static SHORT MVB_DmpCls_Sec; 
	
	if(gCommand.Reduce2)
	{
		CoolReduce = 2;
	}
	else if(gCommand.Reduce1)
	{
		CoolReduce = 1;
	}
	else
	{
		CoolReduce = 0;
	}
	
//==========Saloon ELEMENTS Management==========================================
	switch(SystemMode)
	{
		case MODE_OFF:	
		case MODE_INVALID:
		default:
			ResetSaloonLock();    //debug
		
			EFM_cmd = EFM_STOP;
			CondenserManage(COND1,CAP_OFF);
			CoolingCondition = false;
			CompressorManage_Comp(COMP_STOP, CoolReduce);	
			ReturnDamperPos = RAD_FULLOPN_VAL;
			FreshDamperPos = 0;
			ExhaustDamperPos = 0;
			break;	

		case MODE_EMER_VENT:
			EFM_cmd = EFM_EMER;
			CoolingCondition = false;
			CondenserManage(COND1, CAP_OFF);
			CompressorManage_Comp(COMP_STOP, CoolReduce);
			ReturnDamperPos = 0;
			FreshDamperPos = 100;
			ExhaustDamperPos = EAD_FULLOPN_VAL;
			break;

		case MODE_MANUAL_COOL:
			EFM_cmd = EFM_NORMAL;
			CondenserManage(COND1,CAP_AUTO);
			Saloon_CoolAuxPwr = GetElementPower(HVAC_COOLING_UNIT);
			if(Saloon_CoolAuxPwr > 0 && Saloon_CoolAuxPwr <= 110)
			{
				CoolingCondition = true;
				CompressorManage_Comp(Saloon_CoolAuxPwr, CoolReduce);
			}	
			else
			{
				CoolingCondition = false;
				CompressorManage_Comp(COMP_STOP, CoolReduce);	
			}
			ReturnDamperPos = RAD_FULLOPN_VAL;
			FreshDamperPos   = DAMPER_AUTO_AJUST;	
			ExhaustDamperPos = EAD_FULLOPN_VAL;
			break;
	
		case MODE_AUTO:
			EFM_cmd = EFM_NORMAL;
			CondenserManage(COND1,CAP_AUTO);
			Saloon_CoolAuxPwr = GetElementPower(HVAC_COOLING_UNIT);
			if(Saloon_CoolAuxPwr > 0 && Saloon_CoolAuxPwr <= 110)
			{
				CoolingCondition = true;
				CompressorManage_Comp(Saloon_CoolAuxPwr, CoolReduce);
			}
			else
			{
				CoolingCondition = false;
				CompressorManage_Comp(COMP_OFF, CoolReduce);	
			}
			ReturnDamperPos = RAD_FULLOPN_VAL;
			FreshDamperPos   = DAMPER_AUTO_AJUST;
			ExhaustDamperPos = EAD_FULLOPN_VAL;		
			break;

		case MODE_VENT:			
			CoolingCondition = false;
			EFM_cmd = EFM_NORMAL;
			CondenserManage(COND1,CAP_AUTO);
			CompressorManage_Comp(COMP_OFF, CoolReduce);
			ReturnDamperPos = RAD_FULLOPN_VAL;
			FreshDamperPos   = DAMPER_AUTO_AJUST;	
			ExhaustDamperPos = EAD_FULLOPN_VAL;	
			break;

		case MODE_PRECOOLING:
			EFM_cmd = EFM_NORMAL;
			CoolingCondition = true;
			CondenserManage(COND1,CAP_AUTO);
			CompressorManage_Comp(100, CoolReduce);
			ReturnDamperPos = RAD_FULLOPN_VAL;
			FreshDamperPos = 0;	
			ExhaustDamperPos = 0;	
			break;

		case MODE_SELFTEST:			
			EFM_cmd = EFM_STOP;
			CoolingCondition = false;
			CondenserManage(COND1, CAP_OFF);
			CompressorManage_Comp(COMP_STOP, CoolReduce);
			SelfTestProcess();
			break;
	}
	//=================================================
	if(SELFTEST!=SystemMode)
	{
		SetEvapSpeedRequest(SFM1, EFM_cmd);
	}

    if (gCommand.Parm_Chage)
    {
        MVB_DmpCls_Sec = gCommand.Parm_DmpCls;
    }

    if(false==gCommand.Force_DmpCls)
    {
        SetTimeout(&Dmp_Cls_Tmr,MVB_DmpCls_Sec*1000);
    }

	if ( true==gCommand.Outsied_Fire)
	{
		FreshDamperPos = 0;
		ExhaustDamperPos = 0;    
	}
	else if (!Expired(&Dmp_Cls_Tmr) && true==gCommand.Force_DmpCls)
	{
		FreshDamperPos = 0;
		ExhaustDamperPos = 0;
	}
	else if ((gCommand.Door_Opn && gCommand.Stand_Still)||Test)
	{
		FreshDamperPos = FAD_DOOR_OPN_VAL;
		FastCls = true;
	}
	else if (FreshDamperPos==DAMPER_AUTO_AJUST)
	{
		FreshDamperPos = Fresh_Damper_Position_Process();	
		FastCls = false;
	}
	else 
	{
		FastCls = false;
	}

	DIDamperSetPosition(RA_DMP1, ReturnDamperPos);
	DIDamperSetPosition(RA_DMP2, ReturnDamperPos);
	DIDamperSetPosition(RA_DMP3, ReturnDamperPos);
	DIDamperSetPosition(RA_DMP4, ReturnDamperPos);
	AIDamperSetPosition(FA_DMP1, FreshDamperPos, FastCls);
	AIDamperSetPosition(FA_DMP2, FreshDamperPos, FastCls);
	AIDamperSetPosition(FA_DMP3, FreshDamperPos, FastCls);
	AIDamperSetPosition(FA_DMP4, FreshDamperPos, FastCls);

	DIDamperSetPosition(EX_DMP1, ExhaustDamperPos);	
	DIDamperSetPosition(EX_DMP2, ExhaustDamperPos);	

}
/*************************************************************************
* Function Name	:	SelfTestProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void SelfTestProcess(void)
{
	static BYTE VentTestCnt = 0;
	static BYTE DmpTestCnt = 0;
	switch (SelfTestStep)
	{
	case WAIT_SELFTEST:
		if (Expired(&SelfTestTimer))
		{
			SelfTestStep = VENT_TEST;
			SetTimeout(&SelfTestTimer,30000);
		}
		//=============================================
		break;
	case VENT_TEST:
		if (Expired(&SelfTestTimer))
		{
			SelfTestStep = VENT_TEST_CHECK;
			SetTimeout(&SelfTestTimer,12000);
		}
		//=============================================
		SetEvapSpeedRequest(SFM1, EFM_EMER);
		break;
		
		case VENT_STOP:
		if (Expired(&SelfTestTimer))
		{
			SelfTestStep = VENT_TEST;
			SetTimeout(&SelfTestTimer,30000);
		}
		//=============================================
		SetEvapSpeedRequest(SFM1, EFM_STOP);
		break;

	case VENT_TEST_CHECK:
		SetEvapSpeedRequest(SFM1, EFM_STOP);
		if (EvapGetAlarms(INV_FLT) || EvapGetAlarms(SFM1_FBK_EMG))
		{
			if (VentTestCnt<2)
			{
				SelfTestStep = VENT_STOP;
				SetTimeout(&SelfTestTimer,12000);
				VentTestCnt++;
			}
			else
			{
				SelfTestStep = DMP_TEST;
				SetTimeout(&SelfTestTimer,82000);
			}
		}
		else
		{
			SelfTestStep = DMP_TEST;
			SetTimeout(&SelfTestTimer,82000);
		}	
		break;
		
		case DMP_TEST:
			DIDamperStartCalibration();
			AIDamperStartCalibration();
			if (Expired(&SelfTestTimer))
			{
				SelfTestStep = DMP_CHECK;
				SetTimeout(&SelfTestTimer,1000);
			}
		break;
		case DMP_CHECK:
			if (!Expired(&SelfTestTimer))
			{
				break;
			}
			if (AIDamperGetAlarms(FA_DMP1, CALIBRATE_FLT) || AIDamperGetAlarms(FA_DMP2, CALIBRATE_FLT) || 
			    AIDamperGetAlarms(FA_DMP3, CALIBRATE_FLT) || AIDamperGetAlarms(FA_DMP4, CALIBRATE_FLT) || 
				DIDamperGetAlarms(RD1_FT) || DIDamperGetAlarms(RD2_FT) || DIDamperGetAlarms(RD3_FT) || DIDamperGetAlarms(RD4_FT) )
			{
				if (DmpTestCnt<2)
				{
					SelfTestStep = DMP_TEST;
					SetTimeout(&SelfTestTimer,80000);
					DmpTestCnt++;
					AIDamperStartCalibration();
					DIDamperStartCalibration();
				}
				else
				{
					SelfTestStep = SELFTEST_END;
					AIDamperFinshCalibration();
					DIDamperFinshCalibration();
				}
			}
			else
			{
				SelfTestStep = SELFTEST_END;
				AIDamperFinshCalibration();
				DIDamperFinshCalibration();
			}	
		break;
	
	default:
	case SELFTEST_END:
		AIDamperFinshCalibration();
		DIDamperFinshCalibration();
		break;
	}
}
/*************************************************************************
* Function Name	:	ModesGetMode
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
tMode ModesGetMode(void)
{
	return SystemMode;	
}

/*************************************************************************
* Function Name	:	SimSysMode
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void SimSysMode(bool Enable, BYTE SimMode)
{
	Sim_SysMode.SimEn = Enable;
	Sim_SysMode.SimVal = SimMode;
}

/*************************************************************************
* Function Name	:	ResetSaloonLock
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void ResetSaloonLock(void)
{
	ResetEvaporatorFaults();
	ResetCondenserFaults();
	ResetFaultsCompressors();
}

/*************************************************************************
* Function Name	:	GetCoolingCondition
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetCoolingCondition (void)
{
	return CoolingCondition;
}

/*************************************************************************
* Function Name	:	GetLocalControlMode
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetLocalControlMode(void)
{	
	if(true == Local_Ctr)
	{
		return true;
	}
	else
	{
		return false;
	}
}

/*************************************************************************
* Function Name	:	GetSelfTestStatus
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
eSelfTestSta GetSelfTestStatus(void)
{
	return (SelftestSta);	
}

/*************************************************************************
* Function Name	:	Fresh_Damper_Position_Process
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE Fresh_Damper_Position_Process (void)
{
	BYTE pos;
	static BYTE Load_Sta = 0;
	SHORT  Load = gCommand.CarWeight;
	
	if(gCommand.CarWeight_Valid==false)
	{
		pos = FAD_3_3_VAL;
	}
	else
	{
		switch (Load_Sta)
		{
		default:
		case 1: // 1/3load
			if (Load>80)
			{
				Load_Sta = 2;
			}
			pos = FAD_1_3_VAL;
			break;

		case 2: // 2/3load
			if (Load>150)
			{
				Load_Sta = 3;
			}
			else if (Load<60)
			{
				Load_Sta = 1;
			}
			pos = FAD_2_3_VAL;	
			break;
		case 3: // 3/3load
			if (Load<130)
			{
				Load_Sta = 2;
			}
			pos = FAD_3_3_VAL;	
			break;

		}	
	}
	return pos;
}
/*************************************************************************
* Function Name	:	GetGlobalCmd
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
tsCmd GetGlobalCmd(void)
{
	return (gCommand);
}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
