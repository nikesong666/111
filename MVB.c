/*************************************************************************
**		Include Files																											**
*************************************************************************/
#include <rthw.h>
#include <string.h>
#include <stdlib.h>
#include <rtdevice.h>
#include "UserApp_Include.h"
#include "serial_mvb.h"
#include "drv_led.h"


/*************************************************************************
**		Definition,Const																									**
*************************************************************************/
#define MVB_MAX_RX_PORT_NUMBER			16
#define MVB_MAX_TX_PORT_NUMBER			16

#define MVB_RX_PORT_NUMBER			2
#define MVB_TX_PORT_NUMBER			1

	///< MVB Device Address
const WORD MvbDeviceAddress[6] =	{ 0x0071, 0x0072, 0x0073, 0x0074, 0x0075, 0x0076,};
const mvb_port MvbConfigInfo[MVB_TX_PORT_NUMBER + MVB_RX_PORT_NUMBER][6] = 
{
	///< MVB TX Port Info
	{ { 0x04, 0x09, 0x0791},	{ 0x04, 0x09, 0x0792},	{ 0x04, 0x09, 0x793},	{ 0x04, 0x09, 0x794}, { 0x04, 0x09, 0x0795},	{ 0x04, 0x09, 0x0796},},

	///< MVB RX Port Info
	{ { 0x03, 0x09, 0x700},	{ 0x03, 0x09, 0x700}, { 0x03, 0x09, 0x700}, { 0x03, 0x09, 0x700}, { 0x03, 0x09, 0x700}, { 0x03, 0x09, 0x700}},
	{ { 0x02, 0x09, 0x781},	{ 0x02, 0x09, 0x782}, { 0x02, 0x09, 0x783}, { 0x02, 0x09, 0x784}, { 0x02, 0x09, 0x785}, { 0x02, 0x09, 0x786}}
};

#define MVB_RX_MESSAGE_SIZE	24
#define MVB_TX_MESSAGE_SIZE	32

#define T_MAXIMO_SIMULACION_TREN	15000
#define T_AVERIA_SERIE 10000
#define T_MVB_DATA_TICK 100


/****************************************************************************
    Variables
****************************************************************************/
typedef struct
{
	union
	{
		fromInfo info; 
		BYTE rxBuffer[MVB_RX_MESSAGE_SIZE];
	}from;
	
	union
	{
		toInfo	info;
		BYTE txBuffer[MVB_TX_MESSAGE_SIZE];
	}to;

	struct
	{
		UCHAR card;
		UCHAR timeoutPorts;
		UCHAR reserved1;
		UCHAR reserved2;
	}status;
}mvbStruct;

typedef struct
{
	struct
	{
		fromInfo info;
		UCHAR rxBuffer[MVB_RX_MESSAGE_SIZE];
	}from;
	
	union
	{
		toInfo	info;
		UCHAR txBuffer[MVB_TX_MESSAGE_SIZE];
	}to;
	bool fromSimulationActive;
	bool toSimulationActive;

}mvbSimulStruct;

static int TcmsRxStauts[MVB_MAX_RX_PORT_NUMBER];
static BYTE TcmsRxBuffer[MVB_MAX_RX_PORT_NUMBER][32];
//static BYTE TcmsTxStatus[MVB_MAX_TX_PORT_NUMBER];
static BYTE TcmsTxBuffer[MVB_MAX_TX_PORT_NUMBER][32];
static BYTE mensaje_entrante[255]={0};
static BYTE mensaje_saliente[255]={0};
static BYTE pdummy[256];

static struct _mvb_cfg_settings_ g_mvbCfg;
mvbStruct mvb;
mvbSimulStruct mvbSimulation; 
static BYTE mvbSoftwareVersion[8];
static BYTE mvbstatus;
static WORD life_counter_sala = 0;	
static WORD previousLifeWord = 0;
static bool lifeWordOK = true;
static bool mvbConfiged = false;

static SetTimerTypeDef TimerSimulationFromMVB;
static SetTimerTypeDef TimerSimulationToMVB;
static SetTimerTypeDef TimerReceivedQueue;
static SetTimerTypeDef TimeMvbTrg[NUMBER_OF_MVBTIME];
static SetTimerTypeDef TimeMvbRec[NUMBER_OF_MVBTIME];
static SetTimerTypeDef Tmr_MvbDly_Wait;
/*************************************************************************
**		Function																													**
*************************************************************************/
void MVBInit(void);
void MVBInterfaceProcess(void);
void DecodeMessageFromMVB (BYTE *buffer_datos,BYTE info_timeouts);
void BuildMessageToMVB(BYTE *buffer_datos);
void CheckLifeWord(void);
bool GetMVBFault(void);
void MVBPeriodicTask50ms (void);
void MVBPeriodicTask (void);
BYTE* pMVBVersion(void);
BYTE MVBVersionSize(void);
fromInfo* GetMVBInformation(void);
toInfo* GetMVBtoInfo(void);
bool GetLifeWordOK(void);
bool GetMVBTrainHvacSimulation(void);
bool pcmonitor_train2hvac_proc(uint8_t* msgDataIn, int msgLenIn, uint8_t* msgDataOut, int *msgLenOut);
bool pcmonitor_hvac2train_proc(uint8_t* msgDataIn, int msgLenIn, uint8_t* msgDataOut, int *msgLenOut);
tmvbReduce GetMVBReduceMode(void);
void SynchronizationPeriodicTask (void);


/*************************************************************************
* Function Name	:	MVBInterfaceProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void MVBInterfaceProcess(void)
{
	BYTE i,j;
	tCarType carNumber;
	BYTE klmNumber,portlen;
	BYTE baseindex = 0;
	BYTE Filter = 0;
	
	carNumber = GetCarNumber();
	
	if(!mvbConfiged)
	{
		if(CAR_INVALID != carNumber)
		{
			g_mvbCfg.car_addr = (BYTE)carNumber;
			
			g_mvbCfg.sink_bigend = 1;
			g_mvbCfg.srce_bigend = 1;
			g_mvbCfg.res1 = 0;

			klmNumber = CarTypeGetKLM(carNumber);
			
			g_mvbCfg.mvb_dev_addrh = ((MvbDeviceAddress[klmNumber] & 0xFF00) >> 8);
			g_mvbCfg.mvb_dev_addrl = ((MvbDeviceAddress[klmNumber] & 0x00FF) >> 0);

			g_mvbCfg.srce_num = MVB_TX_PORT_NUMBER;
			for( i = 0; i < MVB_TX_PORT_NUMBER; i++)
			{
				g_mvbCfg.mvbsrce[i].lport_len = MvbConfigInfo[i][klmNumber].lport_len;
				g_mvbCfg.mvbsrce[i].lport_cycle = MvbConfigInfo[i][klmNumber].lport_cycle;
				g_mvbCfg.mvbsrce[i].lport_addr = MvbConfigInfo[i][klmNumber].lport_addr;
			}
			
			g_mvbCfg.sink_num = MVB_RX_PORT_NUMBER;
			for( i = 0; i < MVB_RX_PORT_NUMBER; i++)
			{
				g_mvbCfg.mvbsink[i].lport_len = MvbConfigInfo[i + MVB_TX_PORT_NUMBER][klmNumber].lport_len;
				g_mvbCfg.mvbsink[i].lport_cycle = MvbConfigInfo[i + MVB_TX_PORT_NUMBER][klmNumber].lport_cycle;
				g_mvbCfg.mvbsink[i].lport_addr = MvbConfigInfo[i + MVB_TX_PORT_NUMBER][klmNumber].lport_addr;
			}	

			mvb_set_cfgs(g_mvbCfg);
			mvb_reset();
			
			mvbConfiged = true;
		}
	}
	
	if(mvbConfiged)
	{
		for(i = 0; i < MVB_RX_PORT_NUMBER; i++)
		{
			Filter =0;
			portlen = pow(2,(g_mvbCfg.mvbsink[i].lport_len + 1));
			TcmsRxStauts[i] = mvb_get_data(i, &TcmsRxBuffer[i][0]);	
			if(TcmsRxStauts[i] == MVB_OK)
			{
				SetTimeout(&TimerReceivedQueue, T_AVERIA_SERIE);
				for(j = 0; j < portlen; j++)
				{
					if(TcmsRxBuffer[i][j] == 0)
					{
						Filter++;     
					}
				}
				if(Filter < portlen)   // not all datas is zero
				{
					mvbstatus &= (~(0x01<<i));			

					for(j = 0; j < portlen; j++)
					{
						mensaje_entrante[baseindex + j] = TcmsRxBuffer[i][j];
					}
				}
			}
			else
			{
				mvbstatus |= (0x01<<i);	
			}
			
			baseindex += portlen;
		}
		
		DecodeMessageFromMVB(mensaje_entrante,mvbstatus);
		BuildMessageToMVB(mensaje_saliente);
		
		baseindex = 0;
		for(i = 0; i < MVB_TX_PORT_NUMBER; i++)
		{
			portlen = pow(2,(g_mvbCfg.mvbsrce[i].lport_len + 1));
			for(j = 0; j < portlen; j++)
			{
				TcmsTxBuffer[i][j] = mensaje_saliente[baseindex + j];
			}
			baseindex += portlen;
			
			/*TcmsTxStatus[i] = */mvb_set_data(i, &TcmsTxBuffer[i][0]);
		}
		
	}
}

/*************************************************************************
* Function Name	:	MVBInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void MVBInit(void)
{	
	BYTE i,j;

	for(i = 0; i < 16; i++)
	{
		for(j = 0; j < 32; j++)
		{
			TcmsRxBuffer[i][j] = 0;
		}
		TcmsRxStauts[i] = 0xFF;
	}
	
	for(i = 0; i < 16; i++)
	{
		for(j = 0; j < 32; j++)
		{
			TcmsTxBuffer[i][j] = 0;
		}		
//		TcmsTxStatus[i] = 0xFF;
	}
	mvbstatus = 0x00;
	for(i = 0; i < MVB_RX_PORT_NUMBER; i++)
	{
		mvbstatus |= (0x01<<i);	
	}
	
	SetTimeout(&Tmr_MvbDly_Wait, 45000);

}

/*************************************************************************
* Function Name	:	DecodeMessageFromMVB
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void DecodeMessageFromMVB(BYTE *buffer_datos,BYTE info_timeouts)
{
	BYTE indice=0x00;

	for(indice=0;indice<sizeof(mvb.from.rxBuffer); indice++)
	{
		if (mvbSimulation.fromSimulationActive)
		{
			mvb.from.rxBuffer[indice] = mvbSimulation.from.rxBuffer[indice];
		}
		else if(Expired(&TimerReceivedQueue) == false)
		{
			mvb.from.rxBuffer[indice] = buffer_datos[indice];
		}
	}

	if(((info_timeouts & 0x01) == 0x00) || mvbSimulation.fromSimulationActive == true )
	{
//			largo16.b[1] = mvb.from.rxBuffer[0];
//			largo16.b[0] = mvb.from.rxBuffer[1];
//			mvb.from.info.VCU_CuiTCMSAlive = largo16.Word;
//			mvb.from.info.VCU_cmd_002.byte = mvb.from.rxBuffer[2];
//			mvb.from.info.VCU_CusTrainSet = mvb.from.rxBuffer[3];
//			largo16.b[1] = mvb.from.rxBuffer[4];
//			largo16.b[0] = mvb.from.rxBuffer[5];
//			mvb.from.info.VCU_CuiSpare004 = largo16.Word;
//			mvb.from.info.VCU_CusDateYear = mvb.from.rxBuffer[6];
//			mvb.from.info.VCU_CusDateMonth = mvb.from.rxBuffer[7];
//			mvb.from.info.VCU_CusDateDay = mvb.from.rxBuffer[8];
//			mvb.from.info.VCU_CusTimeHour = mvb.from.rxBuffer[9];
//			mvb.from.info.VCU_CusTimeMinute = mvb.from.rxBuffer[10];
//			mvb.from.info.VCU_CusTimeSecond = mvb.from.rxBuffer[11];
//			largo16.b[1] = mvb.from.rxBuffer[12];
//			largo16.b[0] = mvb.from.rxBuffer[13];
//			mvb.from.info.VCU_CuiSpare012 = largo16.Word;
//			largo16.b[1] = mvb.from.rxBuffer[14];
//			largo16.b[0] = mvb.from.rxBuffer[15];
//			mvb.from.info.VCU_CuiSpare014 = largo16.Word;
				
	}
	if(((info_timeouts & 0x02) == 0x00) || mvbSimulation.fromSimulationActive == true )
	{
//		largo16.b[1] = mvb.from.rxBuffer[16];
//		largo16.b[0] = mvb.from.rxBuffer[17];
//		mvb.from.info.SCU_CuiSCUAlive = largo16.Word;
//		mvb.from.info.SCU_Cx_002.byte = mvb.from.rxBuffer[18];
//		mvb.from.info.SCU_CusSpare003 = mvb.from.rxBuffer[19];
//		
//		mvb.from.info.SCU_CusSpare004 = mvb.from.rxBuffer[20];
//		mvb.from.info.SCU_CusSpare005 = mvb.from.rxBuffer[21];
//		
//		mvb.from.info.SCU_CusSpare006 = mvb.from.rxBuffer[22];
//		mvb.from.info.SCU_CusSpare007 = mvb.from.rxBuffer[23];
//		
//		largo16.b[1] = mvb.from.rxBuffer[24];
//		largo16.b[0] = mvb.from.rxBuffer[25];
//		mvb.from.info.VCU_CuiiEffDmd = largo16.Word;
//	
//		mvb.from.info.SCU_CxDorA010 = mvb.from.rxBuffer[26];
//		mvb.from.info.SCU_CxDorA011 = mvb.from.rxBuffer[27];
//		
//		mvb.from.info.SCU_CusSpare012 = mvb.from.rxBuffer[28];
//		mvb.from.info.SCU_CusSpare013 = mvb.from.rxBuffer[29];
//		
//		mvb.from.info.SCU_CxDorB014 = mvb.from.rxBuffer[30];
//		mvb.from.info.SCU_CxDorB015 = mvb.from.rxBuffer[31];
//		
//		largo32.b[3] = mvbSimulation.to.txBuffer[32];
//		largo32.b[2] = mvbSimulation.to.txBuffer[33];
//		largo32.b[1] = mvbSimulation.to.txBuffer[34];
//		largo32.b[0] = mvbSimulation.to.txBuffer[35];
//		mvb.from.info.SCU_CuDSpare016 = largo32.dWord;
//		
//		largo32.b[3] = mvbSimulation.to.txBuffer[36];
//		largo32.b[2] = mvbSimulation.to.txBuffer[37];
//		largo32.b[1] = mvbSimulation.to.txBuffer[38];
//		largo32.b[0] = mvbSimulation.to.txBuffer[39];
//		mvb.from.info.SCU_CuDSpare020 = largo32.dWord;

//		largo32.b[3] = mvbSimulation.to.txBuffer[40];
//		largo32.b[2] = mvbSimulation.to.txBuffer[41];
//		largo32.b[1] = mvbSimulation.to.txBuffer[42];
//		largo32.b[0] = mvbSimulation.to.txBuffer[43];
//		mvb.from.info.SCU_CuDSpare024 = largo32.dWord;

//		largo32.b[3] = mvbSimulation.to.txBuffer[44];
//		largo32.b[2] = mvbSimulation.to.txBuffer[45];
//		largo32.b[1] = mvbSimulation.to.txBuffer[46];
//		largo32.b[0] = mvbSimulation.to.txBuffer[47];
//		mvb.from.info.SCU_CuDSpare028 = largo32.dWord;

	}
}

/*************************************************************************
* Function Name	:	BuildMessageToMVB
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void BuildMessageToMVB(BYTE *buffer_datos)
{
	BYTE indice = 0;
	FLOAT fat,rat,td;

	tSlaveInfo  * pSalveMsg = GetSalveInfo();

	tSwVersion Version;
	GetSwVersion (&Version);
	
	GetFatValue(&fat);
	GetRatValue(&rat);
	td = GetTargetSetpoint(COACH_SALOON);

	mvb.to.info.ACxCT400_HvacAlive = life_counter_sala;
	mvb.to.info.ACxCT401_VER_V = Version.x;
	mvb.to.info.ACxCT402_VER_R = Version.y;
	mvb.to.info.ACxCT403_VER_U = Version.z;
	mvb.to.info.ACxCT404_VER_E = Version.v;

	mvb.to.info.ACxCT405_SP = (SHORT)(td*10);
	mvb.to.info.ACxCT406_AVE_Room = (SHORT)(rat*10);
	mvb.to.info.ACxCT407_AVE_Fresh = (SHORT)(fat*10);

	//Unit1 Sta
	mvb.to.info.ACxCT4C1.bits.Evap_U1_Sta = GetDigitalInput(DI_EFM_MAIN_FBK);
	mvb.to.info.ACxCT4C1.bits.Cond_U1_Sta = GetDigitalInput(DI_CFM_FBK);
	mvb.to.info.ACxCT4C1.bits.Comp1_U1_Sta = GetDigitalInput(DI_CM1_FBK);
	mvb.to.info.ACxCT4C1.bits.Comp2_U1_Sta = GetDigitalInput(DI_CM2_FBK);
	mvb.to.info.ACxCT4C8.bits.FAD1_U1_Sta = ((AIDamperGetDemandPosition(FA_DMP1)>0)?true:false);
	mvb.to.info.ACxCT4C8.bits.FAD2_U1_Sta = ((AIDamperGetDemandPosition(FA_DMP2)>0)?true:false);
	mvb.to.info.ACxCT4C8.bits.FAD3_U1_Sta = ((AIDamperGetDemandPosition(FA_DMP3)>0)?true:false);
	mvb.to.info.ACxCT4C8.bits.FAD4_U1_Sta = ((AIDamperGetDemandPosition(FA_DMP4)>0)?true:false);
	mvb.to.info.ACxCT4C8.bits.RAD1_U1_Sta = GetDigitalInput(DI_RAD1_OPN_FBK);
	mvb.to.info.ACxCT4C8.bits.RAD2_U1_Sta = GetDigitalInput(DI_RAD2_OPN_FBK);
	mvb.to.info.ACxCT4C8.bits.RAD3_U1_Sta = GetDigitalInput(DI_RAD3_OPN_FBK);
	mvb.to.info.ACxCT4C8.bits.RAD4_U1_Sta = GetDigitalInput(DI_RAD4_OPN_FBK);
	mvb.to.info.ACxCT4C3.bits.EXAD1_Sta = GetDigitalInput(DI_EXAD1_CLS_FBK)?false:true;
	mvb.to.info.ACxCT4C3.bits.EXAD2_Sta = GetDigitalInput(DI_EXAD1_CLS_FBK)?false:true;

	//Unit2 Sta
	mvb.to.info.ACxCT4C1.bits.Evap_U2_Sta = pSalveMsg->Unit2Sta1.bits.Efm;
	mvb.to.info.ACxCT4C1.bits.Cond_U2_Sta = pSalveMsg->Unit2Sta1.bits.Cond;
	mvb.to.info.ACxCT4C1.bits.Comp1_U1_Sta = pSalveMsg->Unit2Sta1.bits.Comp1;
	mvb.to.info.ACxCT4C1.bits.Comp2_U1_Sta = pSalveMsg->Unit2Sta1.bits.Comp2;
	mvb.to.info.ACxCT4C8.bits.FAD1_U2_Sta = pSalveMsg->Unit2Sta2.bits.FatDmp1;
	mvb.to.info.ACxCT4C8.bits.FAD2_U2_Sta = pSalveMsg->Unit2Sta2.bits.FatDmp2;
	mvb.to.info.ACxCT4C8.bits.FAD3_U2_Sta = pSalveMsg->Unit2Sta2.bits.FatDmp3;
	mvb.to.info.ACxCT4C8.bits.FAD4_U2_Sta = pSalveMsg->Unit2Sta2.bits.FatDmp4;
	mvb.to.info.ACxCT4C8.bits.RAD1_U2_Sta = pSalveMsg->Unit2Sta1.bits.RetDmp1;
	mvb.to.info.ACxCT4C8.bits.RAD2_U2_Sta = pSalveMsg->Unit2Sta1.bits.RetDmp2;	
	mvb.to.info.ACxCT4C8.bits.RAD3_U2_Sta = pSalveMsg->Unit2Sta1.bits.RetDmp3;
	mvb.to.info.ACxCT4C8.bits.RAD4_U2_Sta = pSalveMsg->Unit2Sta1.bits.RetDmp4;	
	
	mvb.to.info.ACxCT4C1.bits.Evap_U1_Flt = DiagGetAlarm(UNIT1_EFM_FT);
	mvb.to.info.ACxCT4C1.bits.Evap_U2_Flt = DiagGetAlarm(UNIT2_EFM_FT);
	mvb.to.info.ACxCT4C1.bits.Cond_U1_Flt = DiagGetAlarm(UNIT1_COND_FT);
	mvb.to.info.ACxCT4C1.bits.Cond_U2_Flt = DiagGetAlarm(UNIT2_COND_FT);
	mvb.to.info.ACxCT4C1.bits.Comp1_U1_Flt = DiagGetAlarm(UNIT1_COMP1_FT);
	mvb.to.info.ACxCT4C1.bits.Comp2_U1_Flt = DiagGetAlarm(UNIT1_COMP2_FT);
	mvb.to.info.ACxCT4C1.bits.Comp1_U2_Flt = DiagGetAlarm(UNIT2_COMP1_FT);
	mvb.to.info.ACxCT4C1.bits.Comp2_U2_Flt = DiagGetAlarm(UNIT2_COMP2_FT);
	mvb.to.info.ACxCT4C2.bits.FAD1_U1_Flt = DiagGetAlarm(UNIT1_FAD1_FT);
	mvb.to.info.ACxCT4C2.bits.FAD2_U1_Flt = DiagGetAlarm(UNIT1_FAD2_FT);
	mvb.to.info.ACxCT4C2.bits.FAD3_U1_Flt = DiagGetAlarm(UNIT1_FAD3_FT);
	mvb.to.info.ACxCT4C2.bits.FAD4_U1_Flt = DiagGetAlarm(UNIT1_FAD4_FT);
	mvb.to.info.ACxCT4C2.bits.FAD1_U2_Flt = DiagGetAlarm(UNIT2_FAD1_FT);
	mvb.to.info.ACxCT4C2.bits.FAD2_U2_Flt = DiagGetAlarm(UNIT2_FAD2_FT);
	mvb.to.info.ACxCT4C2.bits.FAD3_U2_Flt = DiagGetAlarm(UNIT2_FAD3_FT);
	mvb.to.info.ACxCT4C2.bits.FAD4_U2_Flt = DiagGetAlarm(UNIT2_FAD4_FT);
	
	mvb.to.info.ACxCT4C2.bits.RAD1_U1_Flt = DiagGetAlarm(UNIT1_RAD1_FT);
	mvb.to.info.ACxCT4C2.bits.RAD2_U1_Flt = DiagGetAlarm(UNIT1_RAD2_FT);	
	mvb.to.info.ACxCT4C2.bits.RAD3_U1_Flt = DiagGetAlarm(UNIT1_RAD3_FT);
	mvb.to.info.ACxCT4C2.bits.RAD4_U1_Flt = DiagGetAlarm(UNIT1_RAD4_FT);
	mvb.to.info.ACxCT4C2.bits.RAD1_U2_Flt = DiagGetAlarm(UNIT2_RAD1_FT);
	mvb.to.info.ACxCT4C2.bits.RAD2_U2_Flt = DiagGetAlarm(UNIT2_RAD2_FT);	
	mvb.to.info.ACxCT4C2.bits.RAD3_U2_Flt = DiagGetAlarm(UNIT2_RAD3_FT);
	mvb.to.info.ACxCT4C2.bits.RAD4_U2_Flt = DiagGetAlarm(UNIT2_RAD4_FT);
	mvb.to.info.ACxCT4C3.bits.EXAD1_Flt = DiagGetAlarm(UNIT1_EAD1_FT);
	mvb.to.info.ACxCT4C3.bits.EXAD2_Flt = DiagGetAlarm(UNIT1_EAD2_FT);	

    mvb.to.info.ACxCT4C3.bits.Vent_Ative = (ModesGetMode()==MODE_VENT);
    mvb.to.info.ACxCT4C3.bits.Auto_Ative = (ModesGetMode()==MODE_AUTO);  
    mvb.to.info.ACxCT4C3.bits.Manual_Ative = (ModesGetMode()==MODE_MANUAL_COOL); 
    mvb.to.info.ACxCT4C3.bits.Off_Ative =  (ModesGetMode()==MODE_OFF);

    mvb.to.info.ACxCT4C3.bits.Precooling_Ative = (ModesGetMode()==MODE_PRECOOLING);
    mvb.to.info.ACxCT4C3.bits.Fire_Ative = (ModesGetMode()==MODE_FIRE);  
    mvb.to.info.ACxCT4C3.bits.Manual_Ative = (ModesGetMode()==MODE_MANUAL_COOL);
    mvb.to.info.ACxCT4C3.bits.Local_Ctr =   GetLocalControlMode();
    mvb.to.info.ACxCT4C3.bits.Centra_Ctr =  !GetLocalControlMode();    
    mvb.to.info.ACxCT4C3.bits.EmgInv_On =  (ModesGetMode()==MODE_EMER_VENT);

    mvb.to.info.ACxCT4C4_Diag0 = 0;
    mvb.to.info.ACxCT4C4_Diag0 |= DiagGetAlarm(UNIT1_HPS1_FT)?0x01:0;
    mvb.to.info.ACxCT4C4_Diag0 |= DiagGetAlarm(UNIT1_HPS2_FT)?0x02:0;
    mvb.to.info.ACxCT4C4_Diag0 |= DiagGetAlarm(UNIT2_HPS1_FT)?0x04:0;   
    mvb.to.info.ACxCT4C4_Diag0 |= DiagGetAlarm(UNIT2_HPS2_FT)?0x08:0;   
    mvb.to.info.ACxCT4C4_Diag0 |= DiagGetAlarm(UNIT1_LPS1_FT)?0x10:0;
    mvb.to.info.ACxCT4C4_Diag0 |= DiagGetAlarm(UNIT1_LPS2_FT)?0x20:0;
    mvb.to.info.ACxCT4C4_Diag0 |= DiagGetAlarm(UNIT2_LPS1_FT)?0x40:0;   
    mvb.to.info.ACxCT4C4_Diag0 |= DiagGetAlarm(UNIT2_LPS2_FT)?0x80:0;
    mvb.to.info.ACxCT4C4_Diag0 |= DiagGetAlarm(UNIT1_CM1_FBK_FT)?0x0100:0;
    mvb.to.info.ACxCT4C4_Diag0 |= DiagGetAlarm(UNIT1_CM2_FBK_FT)?0x0200:0;
    mvb.to.info.ACxCT4C4_Diag0 |= DiagGetAlarm(UNIT2_CM1_FBK_FT)?0x0400:0;   
    mvb.to.info.ACxCT4C4_Diag0 |= DiagGetAlarm(UNIT2_CM2_FBK_FT)?0x0800:0;   

    mvb.to.info.ACxCT4C5_Diag1 = 0;
    mvb.to.info.ACxCT4C5_Diag1 |= DiagGetAlarm(UNIT1_COND_FBK_FT)?0x01:0;
    mvb.to.info.ACxCT4C5_Diag1 |= DiagGetAlarm(UNIT2_COND_FBK_FT)?0x02:0;
    mvb.to.info.ACxCT4C5_Diag1 |= DiagGetAlarm(UNIT1_COND_OT_FT)?0x04:0;   
    mvb.to.info.ACxCT4C5_Diag1 |= DiagGetAlarm(UNIT2_COND_OT_FT)?0x08:0;   
    mvb.to.info.ACxCT4C5_Diag1 |= DiagGetAlarm(UNIT1_COND_CBK_FT)?0x10:0;
    mvb.to.info.ACxCT4C5_Diag1 |= DiagGetAlarm(UNIT2_COND_CBK_FT)?0x20:0;
    mvb.to.info.ACxCT4C5_Diag1 |= DiagGetAlarm(UNIT1_EVAP_FBK_FT)?0x40:0;   
    mvb.to.info.ACxCT4C5_Diag1 |= DiagGetAlarm(UNIT2_EVAP_FBK_FT)?0x80:0;
    mvb.to.info.ACxCT4C5_Diag1 |= DiagGetAlarm(UNIT1_EVAP_OT_FT)?0x0100:0;
    mvb.to.info.ACxCT4C5_Diag1 |= DiagGetAlarm(UNIT2_EVAP_OT_FT)?0x0200:0;
    mvb.to.info.ACxCT4C5_Diag1 |= DiagGetAlarm(UNIT1_EVAP_CBK_FT)?0x0400:0;   
    mvb.to.info.ACxCT4C5_Diag1 |= DiagGetAlarm(UNIT2_EVAP_CBK_FT)?0x0800:0; 

    mvb.to.info.ACxCT4C6_Diag2 = 0;
    mvb.to.info.ACxCT4C6_Diag2 |= DiagGetAlarm(UNIT1_EMGINV_FT)?0x01:0;
    mvb.to.info.ACxCT4C6_Diag2 |= DiagGetAlarm(UNIT1_EAD1_FT)?0x02:0;
    mvb.to.info.ACxCT4C6_Diag2 |= DiagGetAlarm(UNIT1_EAD2_FT)?0x04:0;   
    mvb.to.info.ACxCT4C6_Diag2 |= DiagGetAlarm(UNIT1_SAT_FT)?0x08:0;   
    mvb.to.info.ACxCT4C6_Diag2 |= DiagGetAlarm(UNIT2_SAT_FT)?0x10:0;
    mvb.to.info.ACxCT4C6_Diag2 |= DiagGetAlarm(UNIT1_RAT_FT)?0x20:0;
    mvb.to.info.ACxCT4C6_Diag2 |= DiagGetAlarm(UNIT2_RAT_FT)?0x40:0;   
    mvb.to.info.ACxCT4C6_Diag2 |= DiagGetAlarm(UNIT1_FAT_FT)?0x80:0;
    mvb.to.info.ACxCT4C6_Diag2 |= DiagGetAlarm(UNIT2_FAT_FT)?0x0100:0;

	// filtro de simulacion... Si esta activado el temporizador de simulacion
	// del puerto solicitado... entonces lo que se actualiza es la simulacion
	if (mvbSimulation.toSimulationActive)
	{
		for(indice=0;indice<MVB_TX_MESSAGE_SIZE; indice++)
		{
			buffer_datos[indice] = mvbSimulation.to.txBuffer[indice];
		}		
	}
	else
	{
		for(indice=0;indice<MVB_TX_MESSAGE_SIZE; indice++)
		{
			buffer_datos[indice] = mvb.to.txBuffer[indice];
		}
	}
}

/*************************************************************************
* Function Name	:	pcmonitor_train2hvac_proc
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool pcmonitor_train2hvac_proc(uint8_t* msgDataIn, int msgLenIn, uint8_t* msgDataOut, int *msgLenOut)
{
	bool result = false;
	BYTE x=0;
	BYTE indice_salida = 0;
	char *paux = NULL;

	if((msgDataIn != NULL) &&(msgDataOut != NULL))
	{
		if(*msgDataIn++ == 0xFF)
		{
			mvbSimulation.fromSimulationActive = true;

			SetTimeout(&TimerSimulationFromMVB, T_MAXIMO_SIMULACION_TREN);
			
			for (x=0;x<sizeof(mvbSimulation.from.rxBuffer);x++)
			{
				mvbSimulation.from.rxBuffer[x]=*msgDataIn++;
			}
			if(Expired(&TimerReceivedQueue))
			{	
				DecodeMessageFromMVB (mvbSimulation.from.rxBuffer, 0xFF);
			}
		}
		else
		{
			mvbSimulation.fromSimulationActive = false;
		}

		msgDataOut[indice_salida++] = mvb.status.card;
		msgDataOut[indice_salida++] = mvb.status.timeoutPorts;
		msgDataOut[indice_salida++] = mvb.status.reserved1;
		msgDataOut[indice_salida++] = mvbstatus;

		paux = (char *)(&mvb.from.rxBuffer);	
											
		for (x=0 ; x< MVB_RX_MESSAGE_SIZE; x++)
		{
			msgDataOut[indice_salida++] = *paux;
			paux++;
		}
		*msgLenOut = indice_salida;
		result = true;
	}
	return result;
}

/*************************************************************************
* Function Name	:	pcmonitor_hvac2train_proc
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool pcmonitor_hvac2train_proc(uint8_t* msgDataIn, int msgLenIn, uint8_t* msgDataOut, int *msgLenOut)
{
	BYTE x=0;
	bool result = false;
	BYTE indice_salida = 0;
	BYTE i = 0;
	char *paux = NULL;

	if ((msgDataIn != NULL) &&(msgDataOut != NULL))
	{
		if (*msgDataIn++ == 0xFF)
		{								
			mvbSimulation.toSimulationActive = true;
			
			SetTimeout(&TimerSimulationToMVB, T_MAXIMO_SIMULACION_TREN);
			
			for (i=0; i < MVB_TX_MESSAGE_SIZE; i++)
			{
				mvbSimulation.to.txBuffer[i]=*msgDataIn++;
			}
		}
		else
		{
			mvbSimulation.toSimulationActive = false;
		}
		if(Expired(&TimerReceivedQueue))
		{	
			BuildMessageToMVB(&pdummy[0]);
		}

		if (mvbSimulation.toSimulationActive)
		{	
			paux = (char *)(&mvbSimulation.to.txBuffer);
		}
		else
		{
			paux = (char *)(&mvb.to.txBuffer);
		}

		for (x=0 ; x< MVB_TX_MESSAGE_SIZE; x++)
		{
			msgDataOut[indice_salida++] = *paux;
			paux++;
		}
		*msgLenOut = indice_salida;
		result = true;
	}
	
	return result;
}

/*************************************************************************
* Function Name	:	GetMVBFault
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetMVBFault(void)
{
	return false; 
}

/*************************************************************************
* Function Name	:	pMVBVersion
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE* pMVBVersion(void)
{
	return ((BYTE*)(&mvbSoftwareVersion));
}

/*************************************************************************
* Function Name	:	MVBVersionSize
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE MVBVersionSize(void)
{
	return ((BYTE)(sizeof(mvbSoftwareVersion)));
}

/*************************************************************************
* Function Name	:	GetMVBInformation
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
fromInfo* GetMVBInformation(void)
{
	return(&mvb.from.info);
}

/*************************************************************************
* Function Name	:	GetMVBtoInfo
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
toInfo* GetMVBtoInfo(void)
{
	if(mvbSimulation.toSimulationActive)
	{
		return(&mvbSimulation.to.info);
	}
	else
	{
		return(&mvb.to.info);
	}
}

/*************************************************************************
* Function Name	:	MVBPeriodicTask50ms
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void MVBPeriodicTask50ms (void)
{
	static BYTE Count = 0;

	Count++;

	if(Count >= 10)
	{
		Count = 0;
		life_counter_sala++;
	}
}

/*************************************************************************
* Function Name	:	MVBPeriodicTask
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void MVBPeriodicTask (void)
{
	static bool startupInit = false;
	static bool SystemTimeSet = false;
	fromInfo *fromInfoMvb = NULL;

	if(startupInit == false)
	{
		SetTimeout(&TimerReceivedQueue, T_AVERIA_SERIE);
		for (BYTE i = 0; i < NUMBER_OF_MVBTIME; i++)
		{
			SetTimeout(&TimeMvbTrg[i],T_MVB_DATA_TICK);
			SetTimeout(&TimeMvbRec[i],T_MVB_DATA_TICK);
		}

		mvb.status.card = ON;
		mvb.status.timeoutPorts = ON;
		startupInit = true;
	}

	if(Expired(&TimerSimulationFromMVB))
	{
		mvbSimulation.fromSimulationActive = false;
	}
	if(Expired(&TimerSimulationToMVB))
	{
		mvbSimulation.toSimulationActive = false;
	}

	fromInfoMvb = GetMVBInformation();

	if((SystemTimeSet == false)&&(fromInfoMvb->CTAC401_3_Time[0] > 20)&&(fromInfoMvb->CTAC401_3_Time[1] > 0)
		&&(fromInfoMvb->CTAC401_3_Time[1] < 13)&&(fromInfoMvb->CTAC401_3_Time[2] > 0)&&(fromInfoMvb->CTAC401_3_Time[2] < 32)
		&&(fromInfoMvb->CTAC401_3_Time[3] < 24)&&(fromInfoMvb->CTAC401_3_Time[4] < 60)&&(fromInfoMvb->CTAC401_3_Time[5] < 60) 
		&&(fromInfoMvb->CTAC4C1_TrainCmd.bits.Time_Vaild) )
	{
		set_date((fromInfoMvb->CTAC401_3_Time[0] + 2000),fromInfoMvb->CTAC401_3_Time[1], fromInfoMvb->CTAC401_3_Time[2]);
		set_time(fromInfoMvb->CTAC401_3_Time[3] ,fromInfoMvb->CTAC401_3_Time[4] ,fromInfoMvb->CTAC401_3_Time[5]);

		SystemTimeSet = true;
	}	
	CheckLifeWord();
	if(mvbstatus == 0x00)
	{
		hw_drv_set_led_ctl("COMM1",LED_RUN_MODE_BKINK, 4);
	}
	else if(mvbstatus != 0x03)
	{
		hw_drv_set_led_ctl("COMM1",LED_RUN_MODE_BKINK, 2);
	}
	else
	{
		hw_drv_set_led_ctl("COMM1",LED_RUN_MODE_OFF, 0);
	}
}

/*************************************************************************
* Function Name	:	CheckLifeWord
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CheckLifeWord(void)
{
	static WORD diff = 0;

	if(Expired(&Tmr_MvbDly_Wait) == false )
	{
		return;
	}
	
	if (mvbSimulation.fromSimulationActive) 
	{
		diff = 0;
		lifeWordOK = true;
	}
	else 
	{
		if(mvb.from.info.CTAC400_TCMSAlive == previousLifeWord)
			diff++;
		else
			diff = 0;
		
		previousLifeWord = mvb.from.info.CTAC400_TCMSAlive;
		if(diff < 15)   //15
			lifeWordOK = true;
		else
			lifeWordOK = false;
	}
}

/*************************************************************************
* Function Name	:	GetLifeWordOK
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetLifeWordOK(void)
{
	return(lifeWordOK);
}

/*************************************************************************
* Function Name	:	GetMVBTrainHvacSimulation
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetMVBTrainHvacSimulation(void)
{
	return mvbSimulation.fromSimulationActive;
}

/*************************************************************************
* Function Name	:	GetMVBReduceMode
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
tmvbReduce GetMVBReduceMode(void)
{
	tmvbReduce num = REDUCE_NONE;
	
	return((tmvbReduce)num);
}



/*************************************************************************
* Function Name	:	GetCompressorEnable
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE GetMVBStatus(void)
{
	return mvbstatus;
}


//}
/** @} */
