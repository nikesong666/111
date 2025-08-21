/*************************************************************************
**		Include Files																											**
*************************************************************************/
#include <rthw.h>
#include <string.h>
#include <stdlib.h>
#include "Rs485_Comm.h"
#include "drv_led.h"
#include "MBM_Map.h"
#include "UserApp_Include.h"
#ifdef RT_USING_LWIP
	#include <lwip/api.h>
#endif
/*************************************************************************
**		Definition,Const																									**
*************************************************************************/


/*************************************************************************
**		Variable																													**
*************************************************************************/
static tMasterInfo	    MasterInfo;
static tSlaveInfo		SalveInfo;
static bool             Rs485LifeOK = true;
static bool             Salve_Send_En = false;
static FaultTypeDef     Rs485CommLost;


/*************************************************************************
**		Function																													**
*************************************************************************/
void BulidMasterMassage(void);

void BulidSalveMassage(void);

bool GetRs485CommFlt(void);

static void Rs485CommFaults(void);


/*************************************************************************
* Function Name	:	CanCommsInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
extern int com_host_u3_set(uint8_t s);
void Rs485CommsInit(void)
{
	memset(&MasterInfo, 0, sizeof(MasterInfo));
	memset(&SalveInfo,  0, sizeof(SalveInfo));   
    if (GetEHCUType()==MASTER)
    {
        com_host_u3_set(1);
    }    
}


/*************************************************************************
* Function Name	:	GetCanTxDate
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void GetRs485TxDate(BYTE *tbuf, BYTE len)
{
    if(MASTER==GetEHCUType())
    {
        memcpy (tbuf,(&MasterInfo),len);
    }
    else
    {
        memcpy (tbuf,(&SalveInfo),len);
    }
}

/*************************************************************************
* Function Name	:	GetCanTxDate
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void SetCanRxData(BYTE * rBuf, BYTE len)
{
	static  bool Blink = false;
    if(SALVE==GetEHCUType())
    {
        memcpy((&MasterInfo), rBuf,len);
		Blink = !Blink;
		if(Blink)
		{	
			hw_drv_set_led_ctl("COM",LED_RUN_MODE_ON, 0);
		}
		else
		{
			hw_drv_set_led_ctl("COM",LED_RUN_MODE_OFF, 0);
		}
    }
    else
    {
        memcpy((&SalveInfo), rBuf, len);
    }
}

/*************************************************************************
* Function Name	:	Rs485CommsProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void Rs485CommsProcess (void)
{
    static BYTE WDt = 0;
	static WORD diff = 0;
    static bool SystemTimeSet = false;
    if(MASTER==GetEHCUType())
    {
        BulidMasterMassage();
        
        if(SalveInfo.ACnCT400_HvacAct!=WDt)
        {
            diff = 0;
            Rs485LifeOK = true;
            hw_drv_set_led_ctl("COMM2",LED_RUN_MODE_BKINK, 2);
        }
        else
        {  
            if (diff<10)
            {
               diff++;
            }
            else
            {
                Rs485LifeOK = false;
                hw_drv_set_led_ctl("COMM2",LED_RUN_MODE_OFF, 0);  
            } 
        }
        WDt = SalveInfo.ACnCT400_HvacAct;
    }
    else
    {
        BulidSalveMassage();
        if(MasterInfo.MasterAlive!=WDt)
        {
            diff = 0;
            Rs485LifeOK = true;
            hw_drv_set_led_ctl("COMM2",LED_RUN_MODE_BKINK, 2);
        }
        else
        { 
            if (diff<10)
            {
               diff++;
            }
            else
            {
                Rs485LifeOK = false;
                hw_drv_set_led_ctl("COMM2",LED_RUN_MODE_OFF, 0); 
            } 
        }
        WDt = MasterInfo.MasterAlive;

        if((SystemTimeSet == false)&&(MasterInfo.CTAC401_Time[0] > 20)&&(MasterInfo.CTAC401_Time[1] > 0)
		&&(MasterInfo.CTAC401_Time[1] < 13)&&(MasterInfo.CTAC401_Time[2] > 0)&&(MasterInfo.CTAC401_Time[2] < 32)
		&&(MasterInfo.CTAC401_Time[3] < 24)&&(MasterInfo.CTAC401_Time[4] < 60)&&(MasterInfo.CTAC401_Time[5] < 60) 
		&&(MasterInfo.Valid_Flag.bits.Time_Valid) )
        {
            set_date((MasterInfo.CTAC401_Time[0] + 2000),MasterInfo.CTAC401_Time[1], MasterInfo.CTAC401_Time[2]);
            set_time(MasterInfo.CTAC401_Time[3] ,MasterInfo.CTAC401_Time[4] ,MasterInfo.CTAC401_Time[5]);

            SystemTimeSet = true;
        }	
    }
    Rs485CommFaults();    
}

/*************************************************************************
* Function Name	:	BulidTxMassage
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void BulidMasterMassage()
{
    fromInfo *pMvb = GetMVBInformation();
    MasterInfo.SrcAddr = 0;
    MasterInfo.DestAddr = 1;
    MasterInfo.MasterAlive++;

    MasterInfo.CTAC401_Time[0] = pMvb->CTAC401_3_Time[0];
    MasterInfo.CTAC401_Time[1] = pMvb->CTAC401_3_Time[1];
    MasterInfo.CTAC401_Time[2] = pMvb->CTAC401_3_Time[2];
    MasterInfo.CTAC401_Time[3] = pMvb->CTAC401_3_Time[3];
    MasterInfo.CTAC401_Time[4] = pMvb->CTAC401_3_Time[4];
    MasterInfo.CTAC401_Time[5] = pMvb->CTAC401_3_Time[5];

    MasterInfo.Train_Cmd.bits.Power_On_Bus  = pMvb->CTAC4C1_TrainCmd.bits.Power_On_Bus;
    MasterInfo.Train_Cmd.bits.Reduce1       = pMvb->CTAC4C1_TrainCmd.bits.Reduce1;
    MasterInfo.Train_Cmd.bits.Reduce2       = pMvb->CTAC4C1_TrainCmd.bits.Reduce2;
    MasterInfo.Train_Cmd.bits.Sleep         = pMvb->CTAC4C1_TrainCmd.bits.Sleep;
    MasterInfo.Train_Cmd.bits.Force_DmpCls  = pMvb->CTAC4C1_TrainCmd.bits.Force_DmpCls;
    MasterInfo.Train_Cmd.bits.Parm_Chage    = pMvb->CTAC4C1_TrainCmd.bits.Parm_Chage;
    MasterInfo.Train_Cmd.bits.Outsied_Fire  = pMvb->CTAC4C1_TrainCmd.bits.Outsied_Fire;
    MasterInfo.Train_Cmd.bits.Mvb_Lost      = !GetLifeWordOK();;	

    MasterInfo.Valid_Flag.bits.Comp_Permit  = pMvb->CTxAC4C2.bits.Comp2_Permit;
    //MasterInfo.CM_Permit.bits.Comp2_Permit  = pMvb->CTxAC402.bits.Comp2_Permit;
    MasterInfo.Valid_Flag.bits.Emg_INV_On  = GetDigitalOutput(DO_EMG_INV_ON);
    MasterInfo.Valid_Flag.bits.ACD1         = GetDigitalInput(DI_ACD1);
    MasterInfo.Valid_Flag.bits.ACD2         = GetDigitalInput(DI_ACD2);
    MasterInfo.Valid_Flag.bits.Ext_Valid    = SensorErrorDetected(SENSOR_FAT)?false:true;
    MasterInfo.Valid_Flag.bits.Time_Valid    = pMvb->CTAC4C1_TrainCmd.bits.Time_Vaild;
    MasterInfo.Valid_Flag.bits.Parm_Chage    = pMvb->CTAC4C1_TrainCmd.bits.Parm_Chage;
    MasterInfo.Valid_Flag.bits.Sp_Valid    = pMvb->CTxAC4C2.bits.Sp_Vaild;	

    MasterInfo.VAC_Cmd.bits.Hvac_Enable = pMvb->CTAC4C1_TrainCmd.bits.Hvac_Enable;
    MasterInfo.VAC_Cmd.bits.DDU_Off    = pMvb->CTxAC4C2.bits.DDU_Off;
    MasterInfo.VAC_Cmd.bits.DDU_Auto   = pMvb->CTxAC4C2.bits.DDU_Auto;
    MasterInfo.VAC_Cmd.bits.DDU_Off    = pMvb->CTxAC4C2.bits.DDU_Off;
    MasterInfo.VAC_Cmd.bits.DDU_Manual = pMvb->CTxAC4C2.bits.DDU_Manual;
    MasterInfo.VAC_Cmd.bits.DDU_Vent   = pMvb->CTxAC4C2.bits.DDU_Vent;
    MasterInfo.VAC_Cmd.bits.CarWeight_Valid = pMvb->CTxAC4C2.bits.CarWeight_Valid;

    MasterInfo.VAC_Oft.bits.Offset_A1   = pMvb->CTxAC4C2.bits.Offset_A1;
    MasterInfo.VAC_Oft.bits.Offset_B1   = pMvb->CTxAC4C2.bits.Offset_B1;
    MasterInfo.VAC_Oft.bits.Offset_A2   = pMvb->CTxAC4C2.bits.Offset_A2;
    MasterInfo.VAC_Oft.bits.Offset_B2   = pMvb->CTxAC4C2.bits.Offset_B2;
    MasterInfo.CTAC405_Parm_DmpCls    = pMvb->CTAC405_Parm_DmpCls;

    MasterInfo.Mode_Selcetor          = GetSelectorMode();
    MasterInfo.Temp_Selcetor          = GetSelectorTemp();
    MasterInfo.CAR_ID                 = GetCarNumber();
    MasterInfo.ExtTemp = (SHORT)(SensorGetValue(SENSOR_FAT)*10);
    MasterInfo.CTAC405_Parm_DmpCls  = pMvb->CTAC405_Parm_DmpCls;
    MasterInfo.CTxAC400_CarWeight   = pMvb->CTxAC400_CarWeight;
    MasterInfo.Setpoint   = pMvb->CTxAC401_TargetTemp;    
    MasterInfo.Valid_Flag.bits.Sp_Valid   = pMvb->CTxAC4C2.bits.Sp_Vaild;

    MasterInfo.Door_Sta.bits.AllDoor_Cls   = pMvb->CTAC4C1_TrainCmd.bits.AllDoor_Cls;
    MasterInfo.Door_Sta.bits.Stand_Still   = pMvb->CTAC4C1_TrainCmd.bits.Stand_Still;
    MasterInfo.Door_Sta.bits.Door_Opn       = pMvb->CTAC4C1_TrainCmd.bits.Door_Opn;    
}

/*************************************************************************
* Function Name	:	BulidSalveMassage
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void BulidSalveMassage()
{
	FLOAT rat;
	SalveInfo.SrcAddr = 1;
	SalveInfo.DestAddr = 0;
    SalveInfo.ACnCT400_HvacAct++;
    SalveInfo.SysMode = ModesGetMode();
    SalveInfo.SalTemp = (SHORT)(SensorGetValue(SENSOR_RAT)*10);
    SalveInfo.ExtTemp = (SHORT)(SensorGetValue(SENSOR_FAT)*10);
    SalveInfo.SupTemp = (SHORT)(SensorGetValue(SENSOR_SAT)*10);

    SalveInfo.Unit2Sta1.bits.Comp1 =  GetDigitalInput(DI_CM1_FBK);
    SalveInfo.Unit2Sta1.bits.Comp2 =  GetDigitalInput(DI_CM2_FBK);
    SalveInfo.Unit2Sta1.bits.Cond  =  GetDigitalInput(DI_CFM_FBK); 
    SalveInfo.Unit2Sta1.bits.Efm   =  GetDigitalInput(DI_EFM_MAIN_FBK);
    SalveInfo.Unit2Sta1.bits.RetDmp1 =  GetDigitalInput(DI_RAD1_OPN_FBK);
    SalveInfo.Unit2Sta1.bits.RetDmp2 =  GetDigitalInput(DI_RAD2_OPN_FBK);
    SalveInfo.Unit2Sta1.bits.RetDmp3 =  GetDigitalInput(DI_RAD3_OPN_FBK);
    SalveInfo.Unit2Sta1.bits.RetDmp4 =  GetDigitalInput(DI_RAD4_OPN_FBK);

    SalveInfo.Unit2Sta2.bits.FatDmp1 = AIDamperGetDemandPosition(FA_DMP1);
    SalveInfo.Unit2Sta2.bits.FatDmp1 = AIDamperGetDemandPosition(FA_DMP2);
    SalveInfo.Unit2Sta2.bits.FatDmp1 = AIDamperGetDemandPosition(FA_DMP3);
    SalveInfo.Unit2Sta2.bits.FatDmp1 = AIDamperGetDemandPosition(FA_DMP4);
    SalveInfo.Unit2Sta2.bits.Ext_Valid = SensorErrorDetected(SENSOR_FAT)?false:true;

    SalveInfo.Unit2_Diag[0] = DiagGetAlarmByte(0);
    SalveInfo.Unit2_Diag[1] = DiagGetAlarmByte(1);
    SalveInfo.Unit2_Diag[2] = DiagGetAlarmByte(2);
    SalveInfo.Unit2_Diag[3] = DiagGetAlarmByte(3);
    SalveInfo.Unit2_Diag[4] = DiagGetAlarmByte(4);
    SalveInfo.Unit2_Diag[5] = DiagGetAlarmByte(5);   
}

/*************************************************************************
* Function Name	:	GetCanMasterInfo
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
tMasterInfo * GetMasterInfo()
{
    return &MasterInfo;
}
/*************************************************************************
* Function Name	:	GetCanSalverInfo
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
tSlaveInfo * GetSalveInfo()
{
    return &SalveInfo;
}
/*************************************************************************
* Function Name	:	Rs485LifeWorkOK
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool Rs485LifeWorkOK()
{
#if DEBUG
	return true;
#else	
	return (Rs485LifeOK);
#endif
}

/*************************************************************************
* Function Name	:	Rs485CommFaults
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void Rs485CommFaults(void)
{   
    if(Rs485LifeOK)
    {
        ResetAnalogFault(&Rs485CommLost, 10);
    }
    else
    {
        SetAnalogFault(&Rs485CommLost, 15);
    }
}

bool GetRs485CommFlt(void)
{
    return (Rs485CommLost.Event?true:false);
}

/*************************************************************************
* Function Name	:	Rs485MsgReader
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool Rs485MsgReader(uint8_t *MsgIn, int sizeIn)
{
	WORD CrcValue = 0;
	WORD CrcValue_Cal = 0;
	BYTE TargetDeviceAddr;
	SHORT RxDataLen;
	bool res = true;
	
	RxDataLen = (WORD)sizeIn;	

	if(RxDataLen > 4)
	{
        if (GetEHCUType()==MASTER )
        {
            if (MsgIn[0]==1 && MsgIn[1]==0)//Massage from Salve
            {
                memcpy(&SalveInfo, MsgIn, sizeof(SalveInfo));
            }
        }
        else if (GetEHCUType()==SALVE && MsgIn[0]==0 && MsgIn[1]==1)
        {
            Salve_Send_En = true;
            if (sizeIn>=sizeof(MasterInfo))
            {
                memcpy(&MasterInfo, MsgIn, sizeof(MasterInfo));
            }    
        }    
	}

	return res;
}

/*************************************************************************
* Function Name	:	Rs485MsgWriter
* Description	:	 500ms period
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool Rs485MsgWriter(uint8_t *MsgOut, int* sizeOut)
{
	bool res = false;
	int i;

	if((MsgOut != 0)&&(sizeOut != 0))
	{
        if (GetEHCUType()==MASTER)
        {
            memcpy(MsgOut, &MasterInfo,sizeof(SalveInfo));
            *sizeOut = sizeof(MasterInfo);
        }
        else
        {
            if (Salve_Send_En)
            {
				Salve_Send_En = false;
                memcpy(MsgOut, &SalveInfo,sizeof(SalveInfo));
                *sizeOut = sizeof(SalveInfo);
            }
            else
            {
                *sizeOut = 0;
            }
        }
	}

	if(*sizeOut)
	{
		res = true;
	}
	return res;
}

/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
