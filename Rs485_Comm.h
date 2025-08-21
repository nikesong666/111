#ifndef _RS485_COMMS_H
#define _RS485_COMMS_H

#include "UserApp_Type.h"


typedef struct										
{
	BYTE    SrcAddr;
	BYTE    DestAddr;
	BYTE 	MasterAlive; 
    union 
	{
		struct
		{
			bool Door_Opn		:1;
			bool AllDoor_Cls	:1;
			bool Stand_Still	:1;
		}bits;
		BYTE Byte;
	}Door_Sta;
	BYTE 	CTAC401_Time[6];
	union 
	{
		struct
		{
			bool Power_On_Bus	:1;
			bool Reduce1		:1;
			bool Reduce2		:1;
			bool Sleep			:1;
			bool Force_DmpCls	:1;
			bool Parm_Chage		:1;
			bool Outsied_Fire	:1;	
			bool Mvb_Lost		:1;
		}bits;
		BYTE Byte;
	}Train_Cmd;
	union 
	{
		struct
		{
			bool Comp_Permit	:1; //B0
			bool Emg_INV_On		:1;
			bool ACD1			:1;
			bool ACD2			:1;
            bool Ext_Valid      :1;
            bool Time_Valid     :1;
            bool Parm_Chage     :1;
            bool Sp_Valid       :1;
		}bits;
		BYTE Byte;
	}Valid_Flag;

	union 
	{
		struct
		{
			bool Hvac_Enable    :1;
			bool DDU_Off		:1; //B0
			bool DDU_Auto		:1; //B1
			bool DDU_Manual		:1; //B2
			bool DDU_Vent		:1; //B3
            bool CarWeight_Valid :1;
		}bits;
		BYTE Byte;
	}VAC_Cmd;

    union 
	{
		struct
		{
			bool Offset_A1      :1;
			bool Offset_A2		:1; //B0
			bool Offset_B1		:1; //B1
			bool Offset_B2		:1; //B2
		}bits;
		BYTE Byte;
	}VAC_Oft;

	SHORT CTAC405_Parm_DmpCls;
	SHORT CTxAC400_CarWeight;

	SHORT Setpoint;
	BYTE  SysMode;
	BYTE  Mode_Selcetor;
	BYTE  Temp_Selcetor;
    BYTE  CAR_ID;
    SHORT ExtTemp;
	BYTE   byte26_31[6];
} tMasterInfo;


typedef struct										
{
	BYTE  SrcAddr;
	BYTE  DestAddr;
	BYTE  ACnCT400_HvacAct;
	BYTE  SysMode;
	SHORT SalTemp;
	SHORT ExtTemp;
	SHORT SupTemp;
	union
	{
		struct		
		{
			bool Comp1		:1; //B0
			bool Comp2		:1;
			bool Cond		:1;
			bool Efm		:1;
			bool RetDmp1	:1;
			bool RetDmp2	:1;
			bool RetDmp3	:1;
			bool RetDmp4	:1;
		}bits;
		BYTE byte;
	}Unit2Sta1;
	union
	{
		struct		
		{
			bool FatDmp1	:1;
			bool FatDmp2	:1;
			bool FatDmp3	:1;
			bool FatDmp4	:1;
            bool Ext_Valid  :1;
		}bits;
		BYTE byte;
	}Unit2Sta2;//BYTE 15

	BYTE  Unit2_Diag[6];	
	WORD  byte48_55[4];
}tSlaveInfo;

void GetCanTxDate(BYTE *, BYTE len);

void SetCanRxData(BYTE *, BYTE len);

tMasterInfo * GetMasterInfo(void);

tSlaveInfo * GetSalveInfo(void);

bool Rs485LifeWorkOK(void);

bool GetRs485CommFlt(void);

bool Rs485MsgWriter(uint8_t *MsgOut, int* sizeOut);

void Rs485CommsInit(void);

void Rs485CommsProcess (void);

#endif
