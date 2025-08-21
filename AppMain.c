/*************************************************************************
**		Include Files																											**
*************************************************************************/
#include <rthw.h>
#include <string.h>
#include <stdlib.h>
#include "UserApp_Include.h"

/*************************************************************************
**		Definition,Const																									**
*************************************************************************/
#define PCSTATUS_TIMEOUT        30000       // 30 seconds


/*************************************************************************
**		Variable																													**
*************************************************************************/
static SetTimerTypeDef TimerPcStatus;

/*************************************************************************
**		Function																													**
*************************************************************************/
void App_Init (void);
void App_Process_100ms (void);
void App_Process_1s (void);
bool pcmonitor_state_proc(uint8_t *msgDataIn, int msgLenIn, uint8_t *msgDataOut, int* msgLenOut);
bool pcmonitor_phm_proc(uint8_t *msgDataIn, int msgLenIn, uint8_t *msgDataOut, int * msgLenOut);
bool pcmonitor_about_proc(uint8_t* msgDataIn, int msgLenIn, uint8_t* msgDataOut, int *msgLenOut);
bool pcmonitor_time_proc(uint8_t *msgDataIn, int msgLenIn, uint8_t *msgDataOut, int* msgLenOut);

/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/
static void InitAppMonitor (void);
static void AppTimeManagement(void);
static void AppMainProcess(void);
/*************************************************************************
* Function Name	:	App_Init
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void App_Init (void)
{
	ParamInit();
	LogInit();
	InitAppMonitor();
	SensorInit();
	SelectorModeInit();
	ModesInit();
	EvaporatorInit();
	CondenserInit();
	CompressorInit();
	SetPointInit();
	RegulationInit();
	ACDetectionInit();
	
	DiagInit();
	WorkHourInit();
	DIDamperInit();
	AIDmperInit();
    Redundancy_Init();
	/*HMIInit();
	MbmModbusInit();
	*/
}

/*************************************************************************
* Function Name	:	App_Process_100ms
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void App_Process_100ms (void)
{
	SensorProcess_100ms();
	SelectorModeProcess();
	SetPointProcess();
	AppMainProcess();
	ModesProcess();
	RegulationProcess();
	ModesElementManagement();
	DIDamperProcess();
	AIDmperProcess();
  	ACDetectionProcess();
	EvaporatorProcess();
	CondenserProcess();
	CompressorProcess();
	ParamProcess();
	LogProcess();		

	//SynchronizationPeriodicTask();
}

/*************************************************************************
* Function Name	:	App_Process_1s
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void App_Process_1s(void)
{	
	DIDamperPeriodicTask();
	DiagProcess();
	WorkHourProcess();
	
	AppTimeManagement();
    Rs485CommsProcess();
    Redundancy_Process();
	/*
	MbmCommuTimeManagement();
	MbmMapUpdateData();
	*/
}

/*************************************************************************
* Function Name	:	pcmonitor_state_proc
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool pcmonitor_state_proc(uint8_t *msgDataIn, int msgLenIn, uint8_t *msgDataOut, int* msgLenOut)
{	
	bool result = false;
	bool TimeType = false;
	DWORD PretectionTime;
	FLOAT auxFloat;
	DWORD aux_U32;
	WORD aux_U16;
	WORD sim;
	WORD i;

	//Input message use to simulate damper,Freq,exv.
	//msgDataIn[0]-[1]  msgDataIn[2]- [11]   msgDataIn[12]-[13]  msgDataIn[14]- [21]
	// simulate flag				simulate Value   simulate flag				simulate Value 
	if ((msgDataIn != 0) && (msgLenIn >= 10))
	{
		SimSysMode(msgDataIn[0]?true:false, msgDataIn[1]);
		sim = msgDataIn[2];
		AIDamperSetPositionSimulation(FA_DMP1,sim&0x1,msgDataIn[4]);
		AIDamperSetPositionSimulation(FA_DMP2,sim&0x1,msgDataIn[4]);
		AIDamperSetPositionSimulation(FA_DMP3,sim&0x1,msgDataIn[4]);
		AIDamperSetPositionSimulation(FA_DMP4,sim&0x1,msgDataIn[4]);
		DIDamperSetPositionSimulation(RA_DMP1,sim&0x10,msgDataIn[8]);
		DIDamperSetPositionSimulation(RA_DMP2,sim&0x10,msgDataIn[8]);
		DIDamperSetPositionSimulation(RA_DMP3,sim&0x10,msgDataIn[8]);
		DIDamperSetPositionSimulation(RA_DMP4,sim&0x10,msgDataIn[8]);

	}
	
	// Input message is not processed
	if((msgDataOut != 0) && (msgLenOut != 0))
	{
		memset(msgDataOut, 0, 255);
		*msgLenOut = 255;

		//{ Build response
		msgDataOut[0] = GetCarNumber();							// CarType
		msgDataOut[1] = ModesGetMode();									//Saloon Modes value
		msgDataOut[2] = GetEHCUType();
		
		msgDataOut[6] = AIDamperGetActualPosition(FA_DMP1);
		msgDataOut[7] = AIDamperGetActualPosition(FA_DMP2);
		msgDataOut[8] = AIDamperGetActualPosition(FA_DMP3);
		msgDataOut[9] = AIDamperGetActualPosition(FA_DMP4);		
		msgDataOut[10] = DIDamperGetActualPosition(RA_DMP1);
		msgDataOut[11] = DIDamperGetActualPosition(RA_DMP2);
		msgDataOut[12] = DIDamperGetActualPosition(RA_DMP3); // 
		msgDataOut[13] = DIDamperGetActualPosition(RA_DMP4); // 
		
		msgDataOut[14] = AIDamperGetDemandPosition(FA_DMP1); // 
		msgDataOut[15] = AIDamperGetDemandPosition(FA_DMP2); // 
		
		msgDataOut[16] = AIDamperGetDemandPosition(FA_DMP3);
		msgDataOut[17] = AIDamperGetDemandPosition(FA_DMP4);
		msgDataOut[18] = DIDamperGetDemandPosition(RA_DMP1);
		msgDataOut[19] = DIDamperGetDemandPosition(RA_DMP2);		
		msgDataOut[20] = DIDamperGetDemandPosition(RA_DMP3);
		msgDataOut[21] = DIDamperGetDemandPosition(RA_DMP4);
		msgDataOut[22] = 0; // 
		msgDataOut[23] = 0; // 
		msgDataOut[24] = 0; // 
		msgDataOut[25] = 0; // 

//		aux_U16 = GetEvaporatorCmdFreq(SFM1);
//		msgDataOut[26] = (BYTE)(aux_U16/256);
//		msgDataOut[27] = (BYTE)(aux_U16&0xff);
//		aux_U16 = GetEvaporatorCmdFreq(SFM2);
//		msgDataOut[28] = (BYTE)(aux_U16/256);
//		msgDataOut[29] = (BYTE)(aux_U16&0xff);

		PretectionTime = GetCompressorProtectionTime(CM1, &TimeType);
		msgDataOut[194] = TimeType?0xFF:0x0;
		PretectionTime = PretectionTime / 1000;
		msgDataOut[195 + 0] = ((PretectionTime / 0x01000000) & 0x000000FF);
		msgDataOut[195 + 1] = ((PretectionTime / 0x00010000) & 0x000000FF);
		msgDataOut[195 + 2] = ((PretectionTime / 0x00000100) & 0x000000FF);
		msgDataOut[195 + 3] = ((PretectionTime / 0x00000001) & 0x000000FF);

		PretectionTime = GetCompressorProtectionTime(CM2, &TimeType);
		msgDataOut[199] = TimeType?0xFF:0x0;
		PretectionTime = PretectionTime / 1000;
		msgDataOut[200 + 0] = ((PretectionTime / 0x01000000) & 0x000000FF);
		msgDataOut[200 + 1] = ((PretectionTime / 0x00010000) & 0x000000FF);
		msgDataOut[200 + 2] = ((PretectionTime / 0x00000100) & 0x000000FF);
		msgDataOut[200 + 3] = ((PretectionTime / 0x00000001) & 0x000000FF);

//		PretectionTime = GetCompressorProtectionTime(CM3, &TimeType);
//		msgDataOut[204] = TimeType?0xFF:0x0;
//		PretectionTime = PretectionTime / 1000;
//		msgDataOut[205 + 0] = ((PretectionTime / 0x01000000) & 0x000000FF);
//		msgDataOut[205 + 1] = ((PretectionTime / 0x00010000) & 0x000000FF);
//		msgDataOut[205 + 2] = ((PretectionTime / 0x00000100) & 0x000000FF);
//		msgDataOut[205 + 3] = ((PretectionTime / 0x00000001) & 0x000000FF);

//		PretectionTime = GetCompressorProtectionTime(CM4, &TimeType);
//		msgDataOut[209] = TimeType?0xFF:0x0;
//		PretectionTime = PretectionTime / 1000;
//		msgDataOut[210 + 0] = ((PretectionTime / 0x01000000) & 0x000000FF);
//		msgDataOut[210 + 1] = ((PretectionTime / 0x00010000) & 0x000000FF);
//		msgDataOut[210 + 2] = ((PretectionTime / 0x00000100) & 0x000000FF);
//		msgDataOut[210 + 3] = ((PretectionTime / 0x00000001) & 0x000000FF);


		msgDataOut[214] = (CompressorGetAlarms(CM1_LP_LOCK) || CompressorGetAlarms(CM1_HP_LOCK))?0xFF:0x0;
		msgDataOut[215] = (CompressorGetAlarms(CM2_LP_LOCK) || CompressorGetAlarms(CM2_HP_LOCK))?0xFF:0x0;
//		msgDataOut[216] = (CompressorGetAlarms(CM3_LP_LOCK) || CompressorGetAlarms(CM3_HP_LOCK))?0xFF:0x0;
//		msgDataOut[217] = (CompressorGetAlarms(CM4_LP_LOCK) || CompressorGetAlarms(CM4_HP_LOCK))?0xFF:0x0;
		
//		msgDataOut[218] = (IsMBM_Flt(EFM1_INV) == true)?0xFF:0x0;
//		msgDataOut[219] = (IsMBM_Flt(EFM2_INV) == true)?0xFF:0x0;
		msgDataOut[220] = 0x0;
		msgDataOut[221] = 0x0;
		msgDataOut[222] = 0x0;
		msgDataOut[223] = 0x0;
		msgDataOut[224] = 0x0;
		msgDataOut[225] = 0x0;
		//aux_U16 = (WORD)MbmMapGetECfanInfo(EFM1_INV,FAN_OUT_FEQ);
		msgDataOut[226] = (BYTE)(aux_U16/256);
		msgDataOut[227] = (BYTE)(aux_U16&0xff);
		//aux_U16 = (WORD)MbmMapGetECfanInfo(EFM2_INV,FAN_OUT_FEQ);
		msgDataOut[228] = (BYTE)(aux_U16/256);
		msgDataOut[229] = (BYTE)(aux_U16&0xff);

		msgDataOut[230] = 0;
		msgDataOut[231] = 0;
		msgDataOut[232] = 0;
		msgDataOut[233] = 0;
		msgDataOut[234] = 0;
		msgDataOut[235] = 0;
		msgDataOut[236] = 0;
		msgDataOut[237] = 0;
		msgDataOut[238] = 0x0;
		msgDataOut[239] = 0x0;
		msgDataOut[240] = 0x0;
		msgDataOut[241] = 0x0;
		msgDataOut[242] = 0x0;
		msgDataOut[243] = 0x0;
		msgDataOut[244] = 0x0;
		msgDataOut[245] = 0x0;
		result = true;
	}
	
	if(result)
	{
		SetTimeout(&TimerPcStatus, PCSTATUS_TIMEOUT);
	}
	
	return result;	
}

/*************************************************************************
* Function Name	:	pcmonitor_phm_proc
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool pcmonitor_phm_proc(uint8_t *msgDataIn, int msgLenIn, uint8_t *msgDataOut, int* msgLenOut)
{	
	bool result = false;
	FLOAT auxFloat;
	DWORD aux_U32;
	WORD aux_U16;
	BYTE  i = 0;

	
	// Input message is not processed
	if((msgDataOut != 0) && (msgLenOut != 0))
	{
		memset(msgDataOut, 0, 250);
		*msgLenOut = 250;

		//{ Build response
		//MB总线信息，可以直接memcpy
//		for(i= 0;i < NUMBER_OF_CONV_MAP; i++)
//		{
//			auxFloat = MbmMapGetCovInfo((tMBMCovInfTyp)(CM1_CW + i));
//			aux_U32 = *((DWORD*)(&auxFloat));
//			msgDataOut[i*4 + 0] = ((aux_U32 / 0x01000000) & 0x000000FF);
//			msgDataOut[i*4 + 1] = ((aux_U32 / 0x00010000) & 0x000000FF);
//			msgDataOut[i*4 + 2] = ((aux_U32 / 0x00000100) & 0x000000FF);
//			msgDataOut[i*4 + 3] = ((aux_U32 / 0x00000001) & 0x000000FF);
//		}
		
//		msgDataOut[144] = (BYTE)MbmMapGetECfanInfo(ECFAN1_STATUS1);
//		msgDataOut[145] = (BYTE)MbmMapGetECfanInfo(ECFAN1_STATUS2);
//		msgDataOut[146] = (BYTE)MbmMapGetECfanInfo(ECFAN1_ALARM1);
//		msgDataOut[147] = (BYTE)MbmMapGetECfanInfo(ECFAN1_MODE);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN1_FEQ);
//		msgDataOut[148] = (BYTE)(aux_U16/256);
//		msgDataOut[149] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN1_NTC);
//		msgDataOut[150] = (BYTE)(aux_U16/256);
//		msgDataOut[151] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN1_VOLT);
//		msgDataOut[152] = (BYTE)(aux_U16/256);
//		msgDataOut[153] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN1_U);
//		msgDataOut[154] = (BYTE)(aux_U16/256);
//		msgDataOut[155] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN1_V);
//		msgDataOut[156] = (BYTE)(aux_U16/256);
//		msgDataOut[157] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN1_W);
//		msgDataOut[158] = (BYTE)(aux_U16/256);
//		msgDataOut[159] = (BYTE)(aux_U16&0xff);
//		
//		msgDataOut[160] = (BYTE)MbmMapGetECfanInfo(ECFAN2_STATUS1);
//		msgDataOut[161] = (BYTE)MbmMapGetECfanInfo(ECFAN2_STATUS2);
//		msgDataOut[162] = (BYTE)MbmMapGetECfanInfo(ECFAN2_ALARM1);
//		msgDataOut[163] = (BYTE)MbmMapGetECfanInfo(ECFAN2_MODE);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN2_FEQ);
//		msgDataOut[164] = (BYTE)(aux_U16/256);
//		msgDataOut[165] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN2_NTC);
//		msgDataOut[166] = (BYTE)(aux_U16/256);
//		msgDataOut[167] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN2_VOLT);
//		msgDataOut[168] = (BYTE)(aux_U16/256);
//		msgDataOut[169] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN2_U);
//		msgDataOut[170] = (BYTE)(aux_U16/256);
//		msgDataOut[171] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN2_V);
//		msgDataOut[172] = (BYTE)(aux_U16/256);
//		msgDataOut[173] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN2_W);
//		msgDataOut[174] = (BYTE)(aux_U16/256);
//		msgDataOut[175] = (BYTE)(aux_U16&0xff);		
//		
//		msgDataOut[176] = (BYTE)MbmMapGetECfanInfo(ECFAN3_STATUS1);
//		msgDataOut[177] = (BYTE)MbmMapGetECfanInfo(ECFAN3_STATUS2);
//		msgDataOut[178] = (BYTE)MbmMapGetECfanInfo(ECFAN3_ALARM1);
//		msgDataOut[179] = (BYTE)MbmMapGetECfanInfo(ECFAN3_MODE);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN3_FEQ);
//		msgDataOut[180] = (BYTE)(aux_U16/256);
//		msgDataOut[181] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN3_NTC);
//		msgDataOut[182] = (BYTE)(aux_U16/256);
//		msgDataOut[183] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN3_VOLT);
//		msgDataOut[184] = (BYTE)(aux_U16/256);
//		msgDataOut[185] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN3_U);
//		msgDataOut[186] = (BYTE)(aux_U16/256);
//		msgDataOut[187] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN3_V);
//		msgDataOut[188] = (BYTE)(aux_U16/256);
//		msgDataOut[189] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN3_W);
//		msgDataOut[190] = (BYTE)(aux_U16/256);
//		msgDataOut[191] = (BYTE)(aux_U16&0xff);
//		
//		msgDataOut[192] = (BYTE)MbmMapGetECfanInfo(ECFAN4_STATUS1);
//		msgDataOut[193] = (BYTE)MbmMapGetECfanInfo(ECFAN4_STATUS2);
//		msgDataOut[194] = (BYTE)MbmMapGetECfanInfo(ECFAN4_ALARM1);
//		msgDataOut[195] = (BYTE)MbmMapGetECfanInfo(ECFAN4_MODE);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN4_FEQ);
//		msgDataOut[196] = (BYTE)(aux_U16/256);
//		msgDataOut[197] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN4_NTC);
//		msgDataOut[198] = (BYTE)(aux_U16/256);
//		msgDataOut[199] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN4_VOLT);
//		msgDataOut[200] = (BYTE)(aux_U16/256);
//		msgDataOut[201] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN4_U);
//		msgDataOut[202] = (BYTE)(aux_U16/256);
//		msgDataOut[203] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN4_V);
//		msgDataOut[204] = (BYTE)(aux_U16/256);
//		msgDataOut[205] = (BYTE)(aux_U16&0xff);
//		aux_U16 = MbmMapGetECfanInfo(ECFAN4_W);
//		msgDataOut[206] = (BYTE)(aux_U16/256);
//		msgDataOut[207] = (BYTE)(aux_U16&0xff);				
//		
//		aux_U32 = ((DWORD)MbmMapGetECfanInfo(ECFAN1_TIME_H)<<16) + (DWORD)MbmMapGetECfanInfo(ECFAN1_TIME_L);
//		msgDataOut[208 + 0] = ((aux_U32 / 0x01000000) & 0x000000FF);
//		msgDataOut[208 + 1] = ((aux_U32 / 0x00010000) & 0x000000FF);
//		msgDataOut[208 + 2] = ((aux_U32 / 0x00000100) & 0x000000FF);
//		msgDataOut[208 + 3] = ((aux_U32 / 0x00000001) & 0x000000FF);		
//		aux_U32 = ((DWORD)MbmMapGetECfanInfo(ECFAN1_VER_H)<<16) + (DWORD)MbmMapGetECfanInfo(ECFAN1_VER_L);
//		msgDataOut[212 + 0] = ((aux_U32 / 0x01000000) & 0x000000FF);
//		msgDataOut[212 + 1] = ((aux_U32 / 0x00010000) & 0x000000FF);
//		msgDataOut[212 + 2] = ((aux_U32 / 0x00000100) & 0x000000FF);
//		msgDataOut[212 + 3] = ((aux_U32 / 0x00000001) & 0x000000FF);
//		
//		aux_U32 = ((DWORD)MbmMapGetECfanInfo(ECFAN2_TIME_H)<<16) + (DWORD)MbmMapGetECfanInfo(ECFAN2_TIME_L);
//		msgDataOut[216 + 0] = ((aux_U32 / 0x01000000) & 0x000000FF);
//		msgDataOut[216 + 1] = ((aux_U32 / 0x00010000) & 0x000000FF);
//		msgDataOut[216 + 2] = ((aux_U32 / 0x00000100) & 0x000000FF);
//		msgDataOut[216 + 3] = ((aux_U32 / 0x00000001) & 0x000000FF);		
//		aux_U32 = ((DWORD)MbmMapGetECfanInfo(ECFAN2_VER_H)<<16) + (DWORD)MbmMapGetECfanInfo(ECFAN2_VER_L);
//		msgDataOut[220 + 0] = ((aux_U32 / 0x01000000) & 0x000000FF);
//		msgDataOut[220 + 1] = ((aux_U32 / 0x00010000) & 0x000000FF);
//		msgDataOut[220 + 2] = ((aux_U32 / 0x00000100) & 0x000000FF);
//		msgDataOut[220 + 3] = ((aux_U32 / 0x00000001) & 0x000000FF);
//		
//		aux_U32 = ((DWORD)MbmMapGetECfanInfo(ECFAN3_TIME_H)<<16) + (DWORD)MbmMapGetECfanInfo(ECFAN3_TIME_L);
//		msgDataOut[224 + 0] = ((aux_U32 / 0x01000000) & 0x000000FF);
//		msgDataOut[224 + 1] = ((aux_U32 / 0x00010000) & 0x000000FF);
//		msgDataOut[224 + 2] = ((aux_U32 / 0x00000100) & 0x000000FF);
//		msgDataOut[224 + 3] = ((aux_U32 / 0x00000001) & 0x000000FF);		
//		aux_U32 = ((DWORD)MbmMapGetECfanInfo(ECFAN3_VER_H)<<16) + (DWORD)MbmMapGetECfanInfo(ECFAN3_VER_L);
//		msgDataOut[228 + 0] = ((aux_U32 / 0x01000000) & 0x000000FF);
//		msgDataOut[228 + 1] = ((aux_U32 / 0x00010000) & 0x000000FF);
//		msgDataOut[228 + 2] = ((aux_U32 / 0x00000100) & 0x000000FF);
//		msgDataOut[228 + 3] = ((aux_U32 / 0x00000001) & 0x000000FF);
//		
//		aux_U32 = ((DWORD)MbmMapGetECfanInfo(ECFAN4_TIME_H)<<16) + (DWORD)MbmMapGetECfanInfo(ECFAN4_TIME_L);
//		msgDataOut[232 + 0] = ((aux_U32 / 0x01000000) & 0x000000FF);
//		msgDataOut[232 + 1] = ((aux_U32 / 0x00010000) & 0x000000FF);
//		msgDataOut[232 + 2] = ((aux_U32 / 0x00000100) & 0x000000FF);
//		msgDataOut[232 + 3] = ((aux_U32 / 0x00000001) & 0x000000FF);		
//		aux_U32 = ((DWORD)MbmMapGetECfanInfo(ECFAN4_VER_H)<<16) + (DWORD)MbmMapGetECfanInfo(ECFAN4_VER_L);
//		msgDataOut[236 + 0] = ((aux_U32 / 0x01000000) & 0x000000FF);
//		msgDataOut[236 + 1] = ((aux_U32 / 0x00010000) & 0x000000FF);
//		msgDataOut[236 + 2] = ((aux_U32 / 0x00000100) & 0x000000FF);
//		msgDataOut[236 + 3] = ((aux_U32 / 0x00000001) & 0x000000FF);		
		
		
		result = true;
	}
	
	
	return result;	
}
/*************************************************************************
* Function Name	:	pcmonitor_about_proc
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool pcmonitor_about_proc(uint8_t *msgDataIn, int msgLenIn, uint8_t *msgDataOut, int* msgLenOut)
{
	bool result = false;
	DWORD aux = 0;
	tSwVersion version;
	tProductCode code;
	
	// Input message is not processed
	if((msgDataOut != 0) && (msgLenOut != 0))
	{
		memset(msgDataOut, 0, 39);
		*msgLenOut = 39;
		
	/**@note output
			第1个byte  第2-8个byte         第10-16个byte    第17-20个byte    			第21-24个byte        第25-28个byte       第29-32个byte
			0x10，     7bytes,SW Version   7bytes,SW Code   4bytes,K1 Version			4bytes,K2 Version    4bytes,K3 Version   4bytes,K4 Version
	*/
		
		memset (&version, 0, sizeof(version));
		memset (&code, 0, sizeof(code));
		GetSwVersion(&version);
		GetSwCode(&code);
		
		msgDataOut[0] = 0x10;       // MCM id
		msgDataOut[1] = version.x;
		msgDataOut[2] = version.y;
		msgDataOut[3] = version.z;
		msgDataOut[4] = (BYTE)((version.buildId / 0x01000000) & 0x000000FF);
		msgDataOut[5] = (BYTE)((version.buildId / 0x00010000) & 0x000000FF);
		msgDataOut[6] = (BYTE)((version.buildId / 0x00000100) & 0x000000FF);
		msgDataOut[7] = (BYTE)((version.buildId / 0x00000001) & 0x000000FF);
		msgDataOut[8] = version.v;
		msgDataOut[9] = code.X;
		msgDataOut[10] = (BYTE)((code.yyy / 0x0100) & 0x00FF);
		msgDataOut[11] = (BYTE)((code.yyy / 0x0001) & 0x00FF);
		msgDataOut[12] = (BYTE)((code.zzzzz / 0x01000000) & 0x000000FF);
		msgDataOut[13] = (BYTE)((code.zzzzz / 0x00010000) & 0x000000FF);
		msgDataOut[14] = (BYTE)((code.zzzzz / 0x00000100) & 0x000000FF);
		msgDataOut[15] = (BYTE)((code.zzzzz / 0x00000001) & 0x000000FF);
		
		aux = GetFirmwareVersion(1);
		msgDataOut[16+0] = (BYTE)((aux / 0x01000000) & 0x000000FF);
		msgDataOut[16+1] = (BYTE)((aux / 0x00010000) & 0x000000FF);
		msgDataOut[16+2] = (BYTE)((aux / 0x00000100) & 0x000000FF);
		msgDataOut[16+3] = (BYTE)((aux / 0x00000001) & 0x000000FF);

		aux = GetFirmwareVersion(2);
		msgDataOut[20+0] = (BYTE)((aux / 0x01000000) & 0x000000FF);
		msgDataOut[20+1] = (BYTE)((aux / 0x00010000) & 0x000000FF);
		msgDataOut[20+2] = (BYTE)((aux / 0x00000100) & 0x000000FF);
		msgDataOut[20+3] = (BYTE)((aux / 0x00000001) & 0x000000FF);
		
		aux = GetFirmwareVersion(3);
		msgDataOut[24+0] = (BYTE)((aux / 0x01000000) & 0x000000FF);
		msgDataOut[24+1] = (BYTE)((aux / 0x00010000) & 0x000000FF);
		msgDataOut[24+2] = (BYTE)((aux / 0x00000100) & 0x000000FF);
		msgDataOut[24+3] = (BYTE)((aux / 0x00000001) & 0x000000FF);

		aux = GetFirmwareVersion(4);
		msgDataOut[28+0] = (BYTE)((aux / 0x01000000) & 0x000000FF);
		msgDataOut[28+1] = (BYTE)((aux / 0x00010000) & 0x000000FF);
		msgDataOut[28+2] = (BYTE)((aux / 0x00000100) & 0x000000FF);
		msgDataOut[28+3] = (BYTE)((aux / 0x00000001) & 0x000000FF);

		result = true;	
	}

	return result;
}

/*************************************************************************
* Function Name	:	pcmonitor_time_proc
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool pcmonitor_time_proc(uint8_t *msgDataIn, int msgLenIn, uint8_t *msgDataOut, int* msgLenOut)
{
	bool result = false;
	DWORD aux_U32;

	// Input message is not processed
	if ((msgDataOut != 0) && (msgLenOut != 0))
	{
	memset(msgDataOut, 0, 4);
	*msgLenOut = 4;

	//{ Build response
	aux_U32 = (DWORD)time(NULL);
	msgDataOut[0] = ((aux_U32 / 0x01000000) & 0x000000FF);
	msgDataOut[1] = ((aux_U32 / 0x00010000) & 0x000000FF);
	msgDataOut[2] = ((aux_U32 / 0x00000100) & 0x000000FF);
	msgDataOut[3] = ((aux_U32 / 0x00000001) & 0x000000FF);

	result = true;
	}

	return result;
}
/*************************************************************************
* Function Name	:	InitAppMonitor
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void InitAppMonitor(void)
{
	SetTimeout(&TimerPcStatus, PCSTATUS_TIMEOUT);
	
}


/*************************************************************************
* Function Name	:	AppTimeManagement
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void AppTimeManagement(void)
{
	ACDetectionTimeManagement();
	EvaporatorTimeManagement();
	CondenserTimeManagement();
	CompressorsTimeManagement();	
}
/*************************************************************************
* Function Name	:	AppMainProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static void AppMainProcess(void)
{
	WORD i;
	
	if(Expired(&TimerPcStatus))
	{	
		for(i = 0; i < NUMBER_OF_DI_DAMPERS; i++)
		{
			DIDamperSetPositionSimulation((tDIDamperTypes)i,false,0);
		}
		for(i = 0; i < NUMBER_OF_SFM; i++)
		{
			//EvaporatorSimRequest((tSFMId)(i),false,0);
		}

	}
}
//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
