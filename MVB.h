
#ifndef _MVB_H
#define _MVB_H

#include "UserApp_Type.h"

typedef enum
{
	MVB_OFF_MODE = 0,    
	MVB_AUTO,
	MVB_VENT_MODE,
	MVB_MANUAL_COOL,
	MVB_MANUAL_HEAT,
	MVB_AUTO_HIGHVENT,
	MVB_SIV0,
	MVB_SIV1,
	MVB_SIV2,
	MVB_SIV3,
	MVB_SIV4,
	MVB_CLOSEFD,
	MVB_WASHCAR,
	MVB_PRESMV,
	NUMBER_OF_MVBTIME
} tmvbTime;

typedef enum
{
	REDUCE_NONE = 0,      
	REDUCE_NOT,
	REDUCE_HALF,
	REDUCE_FULL,
	REDUCE_ALL
} tmvbReduce;

typedef enum
{
	MVB_UNIT1 = 0,      
	MVB_UNIT2,
	NUMBER_OF_MVBUNIT
} tmvbUnit;

typedef struct										
{
	//date from port 0x700，发送周期512ms，端口尺寸16Byte
	WORD CTAC400_TCMSAlive;
	BYTE CTAC401_3_Time[6];

	union
	{
		struct		
		{
			bool Time_Vaild		:1;//B0
			bool Power_On_Bus	:1;
			bool Reduce1		:1;
			bool Reduce2		:1;
			bool Sleep			:1;
			bool Hvac_Enable    :1;
			bool Force_DmpCls	:1;
			bool Parm_Chage		:1;
			bool Outsied_Fire	:1;//B8
			bool Door_Opn		:1;
			bool AllDoor_Cls	:1;
			bool Stand_Still	:1;
			bool Spare9_15		:4;
		}bits;
		WORD word;
	}CTAC4C1_TrainCmd;
	SHORT CTAC405_Parm_DmpCls;
	WORD  CTAC406;
	WORD  CTAC407;
	//date from port 0x78x，发送周期512ms，端口尺寸8Byte

	SHORT CTxAC400_CarWeight;
	SHORT CTxAC401_TargetTemp;
	union
	{
		struct		
		{
			bool DDU_Off						:1; //B0
			bool DDU_Auto						:1; //B1
			bool DDU_Manual						:1; //B2
			bool DDU_Vent						:1; //B3
			bool Sp_Vaild						:1; //B4
			bool Comp1_Permit					:1; //B5
			bool Comp2_Permit					:1; //B6
			bool Offset_A1						:1; //B7
			bool Offset_B1						:1; //B8
			bool Offset_A2						:1; //B9
			bool Offset_B2						:1; //B10	
			bool CarWeight_Valid			    :1; //B11
			bool Spare_12_15					:4;
		}bits;
		WORD word;
	}CTxAC4C2;	
	WORD  CTxAC402;
} fromInfo;
//Message HVAC -> MVB
typedef struct										
{
	//date to port 0xiE0，发送周期256ms，端口尺寸32Byte
	BYTE ACxCT400_HvacAlive;
	BYTE Spare_1;

	BYTE ACxCT401_VER_V;
	BYTE ACxCT402_VER_R;
	BYTE ACxCT403_VER_U;
	BYTE ACxCT404_VER_E;
	SHORT ACxCT405_SP;
	SHORT ACxCT406_AVE_Room;
	SHORT ACxCT407_AVE_Fresh;
	union
	{
		struct		
		{	
			bool Evap_U1_Sta					:1; //B0
			bool Evap_U1_Flt					:1; //B1
			bool Evap_U2_Sta					:1; //B2
			bool Evap_U2_Flt					:1; //B3
			bool Cond_U1_Sta					:1; //B4
			bool Cond_U1_Flt					:1; //B5
			bool Cond_U2_Sta					:1; //B6
			bool Cond_U2_Flt					:1; //B7
			bool Comp1_U1_Sta					:1; //B8
			bool Comp1_U1_Flt					:1; //B9
			bool Comp2_U1_Sta					:1; //B10	
			bool Comp2_U1_Flt					:1; //B11
			bool Comp1_U2_Sta					:1; //B12
			bool Comp1_U2_Flt					:1; //B13
			bool Comp2_U2_Sta					:1; //B14	
			bool Comp2_U2_Flt					:1; //B15
		}bits;
		WORD word;
	}ACxCT4C1;

	union
	{
		struct		
		{	
			bool FAD1_U1_Flt					:1; //B0
			bool FAD2_U1_Flt					:1; //B1
			bool FAD3_U1_Flt					:1; //B2
			bool FAD4_U1_Flt					:1; //B3
			bool FAD1_U2_Flt					:1; //B4
			bool FAD2_U2_Flt					:1; //B5
			bool FAD3_U2_Flt					:1; //B6
			bool FAD4_U2_Flt					:1; //B7
			bool RAD1_U1_Flt					:1; //B0
			bool RAD2_U1_Flt					:1; //B1
			bool RAD3_U1_Flt					:1; //B2
			bool RAD4_U1_Flt					:1; //B3
			bool RAD1_U2_Flt					:1; //B4
			bool RAD2_U2_Flt					:1; //B5
			bool RAD3_U2_Flt					:1; //B6
			bool RAD4_U2_Flt					:1; //B7
		}bits;
		WORD word;
	}ACxCT4C2;
	
	union
	{
		struct		
		{	
			bool EXAD1_Flt					:1; //B0
			bool EXAD2_Flt					:1; //B1
			bool AirCL1_Flt					:1; //B2
			bool AirCL2_Flt					:1; //B3
			bool Vent_Ative					:1; //B4
			bool Auto_Ative					:1; //B5
			bool Manual_Ative				:1; //B6		
			bool Off_Ative					:1; //B7
			bool Precooling_Ative			:1; //B8
			bool Fire_Ative					:1; //B9
			bool Local_Ctr					:1; //B10
			bool Centra_Ctr					:1; //B11
			bool EmgInv_On					:1; //B12
			bool EXAD1_Sta					:1; //B13
			bool EXAD2_Sta					:1; //B14
			bool Spare_15					:1; //B15
		}bits;
		WORD word;
	}ACxCT4C3;
	WORD ACxCT4C4_Diag0;
	WORD ACxCT4C5_Diag1;
	WORD ACxCT4C6_Diag2;
	WORD ACxCT4C7_Diag_Cab;
	union
	{
		struct				
		{	
			bool FAD1_U1_Sta					:1; //B0
			bool FAD2_U1_Sta					:1; //B1
			bool FAD3_U1_Sta					:1; //B2
			bool FAD4_U1_Sta					:1; //B3
			bool FAD1_U2_Sta					:1; //B4
			bool FAD2_U2_Sta					:1; //B5
			bool FAD3_U2_Sta					:1; //B6
			bool FAD4_U2_Sta					:1; //B7
			bool RAD1_U1_Sta					:1; //B0
			bool RAD2_U1_Sta					:1; //B1
			bool RAD3_U1_Sta					:1; //B2
			bool RAD4_U1_Sta					:1; //B3
			bool RAD1_U2_Sta					:1; //B4
			bool RAD2_U2_Sta					:1; //B5
			bool RAD3_U2_Sta					:1; //B6
			bool RAD4_U2_Sta					:1; //B7
		}bits;
		WORD word;
	}ACxCT4C8;	
	SHORT ACxCT409;
	SHORT ACxCT410;	
}toInfo;



extern void MVBInit(void);
extern void MVBInterfaceProcess(void);
extern void DecodeMessageFromMVB (BYTE *buffer_datos,BYTE info_timeouts);
extern void BuildMessageToMVB(BYTE *buffer_datos);
extern void CheckLifeWord(void);
extern bool GetMVBFault(void);
extern void MVBPeriodicTask50ms (void);
extern void MVBPeriodicTask (void);
extern BYTE* pMVBVersion(void);
extern BYTE MVBVersionSize(void);
extern fromInfo* GetMVBInformation(void);
extern toInfo* GetMVBtoInfo(void);
extern bool GetLifeWordOK(void);
extern bool GetMVBTrainHvacSimulation(void);
extern bool pcmonitor_train2hvac_proc(uint8_t* msgDataIn, int msgLenIn, uint8_t* msgDataOut, int *msgLenOut);
extern bool pcmonitor_hvac2train_proc(uint8_t* msgDataIn, int msgLenIn, uint8_t* msgDataOut, int *msgLenOut);
extern tmvbReduce GetMVBReduceMode(void);
extern void SynchronizationPeriodicTask (void);
extern BYTE GetMVBStatus(void);





#endif
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
