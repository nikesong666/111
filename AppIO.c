/*************************************************************************
**		Include Files																											**
*************************************************************************/
#include <rthw.h>
#include "uApp.h"
#include <string.h>
#include <stdlib.h>
#include "UserApp_Include.h"

/*************************************************************************
**		Definition,Const																									**
*************************************************************************/

#define PCACTIVITY_TIMEOUT        30000       // 30 seconds

typedef enum
{
	///< HVAC08
	HVAC_DI_01 = 0,
	HVAC_DI_02,
	HVAC_DI_03,
	HVAC_DI_04,
	HVAC_DI_05,
	HVAC_DI_06,
	HVAC_DI_07,
	HVAC_DI_08,
	
	HVAC_DI_09,
	HVAC_DI_10,
	HVAC_DI_11,
	HVAC_DI_12,
	HVAC_DI_13,
	HVAC_DI_14,
	HVAC_DI_15,
	HVAC_DI_16,
	
	HVAC_DI_17,
	HVAC_DI_18,
	HVAC_DI_19,
	HVAC_DI_20,
	HVAC_DI_21,
	HVAC_DI_22,
	HVAC_DI_23,
	HVAC_DI_24,

	HVAC_DI_25,
	HVAC_DI_26,
	HVAC_DI_27,
	HVAC_DI_28,
	
	///< HVAC08_IO
	HVAC_IO_DI_01,
	HVAC_IO_DI_02,
	HVAC_IO_DI_03,
	HVAC_IO_DI_04,
	
	HVAC_IO_DI_05,
	HVAC_IO_DI_06,
	HVAC_IO_DI_07,
	HVAC_IO_DI_08,
	HVAC_IO_DI_09,
	HVAC_IO_DI_10,
	HVAC_IO_DI_11,
	HVAC_IO_DI_12,  //not used
	
	///< EXIO02
	EXIO02_1_DI_01,
	EXIO02_1_DI_02,
	EXIO02_1_DI_03,
	EXIO02_1_DI_04,
	EXIO02_1_DI_05,
	EXIO02_1_DI_06,
	EXIO02_1_DI_07,
	EXIO02_1_DI_08,
	
	EXIO02_1_DI_09,
	EXIO02_1_DI_10,
	EXIO02_1_DI_11,
	EXIO02_1_DI_12,
	EXIO02_1_DI_13,
	EXIO02_1_DI_14,
	EXIO02_1_DI_15,
	EXIO02_1_DI_16,
	
	NUMBER_OF_MCM_DI_ID
}tMcmDigitalInputIdDef;

typedef enum
{
	///< HVAC08
	HVAC_DO_01 = 0,
	HVAC_DO_02,
	HVAC_DO_03,
	HVAC_DO_04,
	HVAC_DO_05,
	HVAC_DO_06,
	HVAC_DO_07,
	HVAC_DO_08,
	
	HVAC_DO_09,
	HVAC_DO_10,
	HVAC_DO_11,
	HVAC_DO_12,
	HVAC_DO_13,
	HVAC_DO_14,
	HVAC_DO_15,
	HVAC_DO_16,
	
	HVAC_DO_17,	
	HVAC_DO_18,
	HVAC_DO_19,
	HVAC_DO_20,
	HVAC_DO_21,
	HVAC_DO_22,
	HVAC_DO_23,
	HVAC_DO_24,
	
	///< EXIO02
	EXIO02_1_DO_01,
	EXIO02_1_DO_02,
	EXIO02_1_DO_03,
	EXIO02_1_DO_04,
	EXIO02_1_DO_05,
	EXIO02_1_DO_06,
	EXIO02_1_DO_07,
	EXIO02_1_DO_08,
	
	NUMBER_OF_MCM_DO_ID
}tMcmDigitalOutputIdDef;

typedef enum
{
	///< HVAC08
	HVAC_ANALOG_IN_01 = 0,
	HVAC_ANALOG_IN_02,
	HVAC_ANALOG_IN_03,
	HVAC_ANALOG_IN_04,
	HVAC_ANALOG_IN_05,
	HVAC_ANALOG_IN_06,
	HVAC_ANALOG_IN_07,
	HVAC_ANALOG_IN_08,

	///< EXIO02
	EXIO02_1_ANALOG_IN_01,
	EXIO02_1_ANALOG_IN_02,
	EXIO02_1_ANALOG_IN_03,
	EXIO02_1_ANALOG_IN_04,
	EXIO02_1_ANALOG_IN_05,
	EXIO02_1_ANALOG_IN_06,
	EXIO02_1_ANALOG_IN_07,
	EXIO02_1_ANALOG_IN_08,
	EXIO02_1_ANALOG_IN_09,
	EXIO02_1_ANALOG_IN_10,
	
	///< HVAC08_IO
	HVAC_IO_ANALOG_IN_01,
	HVAC_IO_ANALOG_IN_02,
	HVAC_IO_ANALOG_IN_03,
	HVAC_IO_ANALOG_IN_04,
	NUMBER_OF_MCM_ANALOG_IN_ID,
}tMcmAnalogInputIdDef;

typedef enum
{
	HVAC08_ANALOG_OUT_01 = 0,
	HVAC08_ANALOG_OUT_02,
	EXIO02_1_ANALOG_OUT_01,
	EXIO02_1_ANALOG_OUT_02,
	NUMBER_OF_MCM_ANALOG_OUT_ID
}tMcmAnalogOutputIdDef;

typedef struct
{
	UCHAR Sim_Input;
	UCHAR SimEn_Input[NUMBER_OF_DIGITAL_INPUT_BYTES];	// mascaras (bit a bit) de las entradas digitales
	UCHAR SimVal_Input[NUMBER_OF_DIGITAL_INPUT_BYTES];		// valores de las entradas digitales (bit a bit)
	UCHAR Sim_Output;
	UCHAR SimEn_Output[NUMBER_OF_DIGITAL_OUTPUT_BYTES];		// mascaras (bit a bit) de las salidas digitales
	UCHAR SimVal_Output[NUMBER_OF_DIGITAL_OUTPUT_BYTES];		// valores de las salidas digitales (bit a bit)
}tSimDigtal;
typedef struct
{
	tMcmDigitalInputIdDef portId;
}tDigitalInputConfig;

typedef struct
{
	tMcmDigitalOutputIdDef portId;
}tDigitalOutputConfig;

typedef struct
{
	tMcmAnalogInputIdDef channelId;
	int16_t*						 value;
}tAnalogInputConfig;

typedef struct
{
	tMcmAnalogOutputIdDef channelId;
}tAnalogOutputConfig;


static const tDigitalInputConfig DigitalInputsConfig[DI_NUMBER_OF_INPUTS] = 
{
	/* DI_CM1_FBK						*/	{ HVAC_DI_01 },
	/* DI_CM2_FBK						*/	{ HVAC_DI_02 },
	/* DI_CFM_FBK		 				*/	{ HVAC_DI_03 },
	/* DI_CFM_CB		 				*/	{ HVAC_DI_04 },
	/* DI_EFM_MAIN_FBK		 			*/	{ HVAC_DI_05 },
	/* DI_EFM_EMG_FBK		 			*/	{ HVAC_DI_06 },
	/* DI_EFM_REDUN_FBK		 			*/	{ HVAC_DI_07 },
	/* DI_EFM_CB		 				*/	{ HVAC_DI_08 },
	
	/* DI_EFM_REDUN_CB		 				*/	{ HVAC_DI_09 },
	/* DI_LPS1		 				*/	{ HVAC_DI_10 },
	/* DI_HPS1						*/	{ HVAC_DI_11 },
	/* DI_LPS2		 				*/	{ HVAC_DI_12 },
	/* DI_HPS2		 				*/	{ HVAC_DI_13 },
	/* DI_EFM_OT	 				*/	{ HVAC_DI_14 },
	/* DI_CFM_OT		 			*/	{ HVAC_DI_15 },
	/* DI_EFM_REDUN_OT		 		*/	{ HVAC_DI_16 },
	
	/* DI_RAD1_OPN_FBK	 			*/	{ HVAC_DI_17 },
	/* DI_RAD2_OPN_FBK		 		*/	{ HVAC_DI_18 },
	/* DI_RAD3_OPN_FBK		 		*/	{ HVAC_DI_19 },
	/* DI_RAD4_OPN_FBK		 		*/	{ HVAC_DI_20 },
	/* DI_REDUN_ACTIVE		 		*/	{ HVAC_DI_21 },
	/* DI_EXAD1_CLS_FBK		 		*/	{ HVAC_DI_22 },
	/* DI_EXAD2_CLS_FBK		 		*/	{ HVAC_DI_23 },
	/* DI_ACD1		 			    */	{ HVAC_DI_24 },
	
	/* DI_ACD2		 					*/	{ HVAC_DI_25 },
	/* DI_INV_FBK		 				*/	{ HVAC_DI_26 },
	/* DI_CAR_ID1		 				*/	{ HVAC_DI_27 },
	/* DI_CAR_ID2		 				*/	{ HVAC_DI_28 },
	/* DI_CAR_ID3		 				*/	{ HVAC_IO_DI_01 },
	/* DI_MODE_SELECTOR_1		 		*/	{ HVAC_IO_DI_06 },
	/* DI_MODE_SELECTOR_2		 		*/	{ HVAC_IO_DI_07 },
	/* DI_MODE_SELECTOR_3		 		*/	{ HVAC_IO_DI_08 },
	
	/* DI_TEMP_SELECTOR_1		 		*/	{ HVAC_IO_DI_09 },
	/* DI_TEMP_SELECTOR_2		 		*/	{ HVAC_IO_DI_10 },
	/* DI_TEMP_SELECTOR_3		 		*/	{ HVAC_IO_DI_11 },	
};

static const tDigitalOutputConfig DigitalOutputsConfig[DO_NUMBER_OF_OUTPUTS] = 
{
	/* DO_EFM_REDUN							*/	{ HVAC_DO_01 },
	/* DO_EFM_MAIN							*/	{ HVAC_DO_02 },
	/* DO_EFM_EMG							*/	{ HVAC_DO_03 },
	/* DO_CFM								*/	{ HVAC_DO_04 },
	/* DO_CM1								*/	{ HVAC_DO_05 },
	/* DO_CM2								*/	{ HVAC_DO_06 },
	/* DO_LLV1								*/	{ HVAC_DO_07 },
	/* DO_LLV2								*/	{ HVAC_DO_08 },
	
	/* DO_FAD_OPN							*/	{ HVAC_DO_09 },
	/* DO_FAD_CLS							*/	{ HVAC_DO_10 },
	/* DO_RAD_OPN							*/	{ HVAC_DO_11 },
	/* DO_RAD_CLS							*/	{ HVAC_DO_12 },
	/* DO_AIRCL_ON							*/	{ HVAC_DO_13 },
	/* DO_ACTIVE							*/	{ HVAC_DO_14 },
	/* DO_EXAD_OPN							*/	{ HVAC_DO_15 },
	/* DO_EXAD_CLS							*/	{ HVAC_DO_16 },
	
	/* DO_EMG_INV_ON						 */	{ HVAC_DO_17 },
};

static tAnalogInputConfig AnalogInputsConfig[NUMBER_OF_ANALOG_INPUT] = 
{
	/* AI_FAT		 			*/	{ HVAC_ANALOG_IN_01, &(HVAC08_AD_AI01)},
	/* AI_RAT					*/	{ HVAC_ANALOG_IN_02, &(HVAC08_AD_AI02)},
	/* AI_SAT					*/	{ HVAC_ANALOG_IN_03, &(HVAC08_AD_AI03)},
	/* AI_FAD1_POS				*/	{ HVAC_IO_ANALOG_IN_01, &(HVAC08_IO_AD_AI01)},
	/* AI_FAD2_POS				*/	{ HVAC_IO_ANALOG_IN_02, &(HVAC08_IO_AD_AI02)},
	/* AI_FAD3_POS		 		*/	{ HVAC_IO_ANALOG_IN_03, &(HVAC08_IO_AD_AI01)},
	/* AI_FAD4_POS		 		*/	{ HVAC_IO_ANALOG_IN_04, &(HVAC08_IO_AD_AI01)},
};

static const tAnalogOutputConfig AnalogOutputsConfig[NUMBER_OF_ANALOG_OUTPUT] = 
{
	/* AO_RETURN_DAMPER1			 */	{ HVAC08_ANALOG_OUT_01},
	/* AO_RETURN_DAMPER2			 */	{ HVAC08_ANALOG_OUT_02},
	/* AO_RETURN_DAMPER3			 */	{ EXIO02_1_ANALOG_OUT_01},
	/* AO_RETURN_DAMPER4			 */	{ EXIO02_1_ANALOG_OUT_02},
};

/*************************************************************************
**																																			**
**		Variable																													**
**																																			**
*************************************************************************/
static union
{
	BYTE byte;
	struct
	{
		BYTE		bit0:	1;
		BYTE		bit1:	1;
		BYTE		bit2:	1;
		BYTE		bit3:	1;
		BYTE		bit4:	1;
		BYTE		bit5:	1;
		BYTE		bit6:	1;
		BYTE		bit7:	1;
	}bits;
}DigitalInput[NUMBER_OF_DIGITAL_INPUT_BYTES];

static union
{
	BYTE byte;
	struct
	{
		BYTE		bit0:	1;
		BYTE		bit1:	1;
		BYTE		bit2:	1;
		BYTE		bit3:	1;
		BYTE		bit4:	1;
		BYTE		bit5:	1;
		BYTE		bit6:	1;
		BYTE		bit7:	1;
	}bits;
}DigitalOutputReal[NUMBER_OF_DIGITAL_OUTPUT_BYTES], DigitalOutputCmd[NUMBER_OF_DIGITAL_OUTPUT_BYTES];

WORD DigitalAIInput[NUMBER_OF_ANALOG_INPUT];
WORD DigitalAOInput[NUMBER_OF_ANALOG_OUTPUT];
tSimDigtal SimDigtal;

static SetTimerTypeDef TimerPcSim;

/*************************************************************************
**																																			**
**		Function																													**
**																																			**
*************************************************************************/
void AppIOProcess(void);
bool GetDigitalInput(tDigitalInputs id);
BYTE GetDigitalInputs(BYTE byteNum);
bool GetDigitalOutput(tDigitalOutputs id);
BYTE GetDigitalRealOutputs(BYTE byteNum);
void SetDigitalOutput(tDigitalOutputs id, bool value);
WORD GetAnalogInput(tAnalogInputs id);
WORD GetAnalogOutput(tAnalogOutputs id);
void SetAnalogOutput(tAnalogOutputs id, FLOAT value);
bool pcmonitor_din_proc(uint8_t *input, int size, uint8_t *output, int * sizeout);
bool pcmonitor_dout_proc(uint8_t *input, int size, uint8_t *output, int * sizeout);
bool pcmonitor_damper_door_proc(uint8_t *input, int size, uint8_t *output, int * sizeout);
bool pcmonitor_tcms_data_proc(uint8_t *input, int size, uint8_t *output, int * sizeout);
bool pcmonitor_simulate_recvfromtcms_proc(uint8_t *input, int size, uint8_t *output, int * sizeout);
bool pcmonitor_simulate_sendtotcms_proc(uint8_t *input, int size, uint8_t *output, int * sizeout);
bool pcmonitor_tcms_info_proc(uint8_t *input, int size, uint8_t *output, int * sizeout);


/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/
static void UpdateDigitalInputs(void);
static void UpdateDigitalOutputs(void);
static void UpdateAnalogInput(void);
static void UpdateAnalogOutput(void);
static tSimDigtal *GetSimDigital(void);
static UCHAR GetDigitalInputByte(UCHAR Byte);
static UCHAR GetDigitalOutputByte(UCHAR Byte);


/*************************************************************************
* Function Name	:	GetDigitalInput
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void AppIOProcess(void)
{
	UpdateDigitalInputs();
	UpdateDigitalOutputs();
	UpdateAnalogInput();
	UpdateAnalogOutput();

}

/*************************************************************************
* Function Name	:	GetDigitalInput
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetDigitalInput(tDigitalInputs id)
{
	bool result = false;
	BYTE porId;

	if(id < DI_NUMBER_OF_INPUTS)
	{
		porId = DigitalInputsConfig[id].portId;
		result = (DigitalInput[porId/8].byte & (1 << (porId % 8))) ? true : false;
	}

	return result;
}

/*************************************************************************
* Function Name	:	GetDigitalInputs
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE GetDigitalInputs(BYTE byteNum)
{
	if(byteNum < NUMBER_OF_DIGITAL_INPUT_BYTES)
	{
		return DigitalInput[byteNum].byte;
	}
	else
	{
		return 0;
	}
}
/*************************************************************************
* Function Name	:	GetDigitalOutput
* Description	:
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetDigitalOutput(tDigitalOutputs id)
{
	bool result = false;
	BYTE  portId;

	if(id < DO_NUMBER_OF_OUTPUTS)
	{
		portId = DigitalOutputsConfig[id].portId;
		result = (DigitalOutputReal[portId/8].byte & (1 << (portId % 8))) ? true : false;
	}

	return result;
}
/*************************************************************************
* Function Name	:	GetDigitalRealOutputs
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE GetDigitalRealOutputs(BYTE byteNum)
{
	if(byteNum < NUMBER_OF_DIGITAL_OUTPUT_BYTES)
	{
		return DigitalOutputReal[byteNum].byte;
	}
	else
	{
		return 0;
	}
}
/*************************************************************************
* Function Name	:	SetDigitalOutput
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void SetDigitalOutput(tDigitalOutputs id, bool value)
{
	BYTE portId;

	if(id < DO_NUMBER_OF_OUTPUTS)
	{
		portId = DigitalOutputsConfig[id].portId;

		//HMI FOECE DO
#ifdef USE_HMI`		
		if(GetForceDo(id))
		{
			value = GetForceCmdTbl(id);
		}
#endif
		//END
		
		DigitalOutputCmd[portId/8].byte &= ~(1 << (portId % 8));
		DigitalOutputCmd[portId/8].byte |= value ? (1 << (portId % 8)) : 0;
	}
}

/*************************************************************************
* Function Name	:	GetAnalogInput
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
WORD GetAnalogInput(tAnalogInputs id)
{
	WORD result = 0;

	if(id < NUMBER_OF_ANALOG_INPUT)
	{
		result = DigitalAIInput[id];
	}
	return result;
}

/*************************************************************************
* Function Name	:	GetAnalogOutput
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
WORD GetAnalogOutput(tAnalogOutputs id)
{
	WORD result = 0;
	
	if(id < NUMBER_OF_ANALOG_OUTPUT)
	{
		result = DigitalAOInput[id];
	}
	return result;
}


/*************************************************************************
* Function Name	:	SetAnalogOutput
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void SetAnalogOutput(tAnalogOutputs id, FLOAT value)
{
	SHORT *p = NULL;
	SHORT analog_output_voltage;

	analog_output_voltage = value * 100;

	if(analog_output_voltage > 1200) 
	{
		analog_output_voltage = 1200;
	}
	else if(analog_output_voltage < 0)
	{
		analog_output_voltage = 0;
	}
	
	switch(id)
	{
		case AO_RETURN_DAMPER1:
			p = (SHORT*)&HVAC08_AD_AO01;
			break;
		case AO_RETURN_DAMPER2:
			p = (SHORT*)&HVAC08_AD_AO02;
			break;
		case AO_RETURN_DAMPER3:
			p = (SHORT*)&EXIO_02_AD_AO01(0);
			break;
		case AO_RETURN_DAMPER4:
			p = (SHORT*)&EXIO_02_AD_AO02(0);
			break;
		default:
			break;
	}

	if(p != NULL)
	{
		*p = analog_output_voltage;
	}	
}

/*************************************************************************
* Function Name	:	pcmonitor_din_proc
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool pcmonitor_din_proc(uint8_t *input, int size, uint8_t *output, int * sizeout)
{
    /** @note input
        第3个byte		    第4个byte～第17个byte						第18个byte～第31个byte
        0xFF表示有强制		总共14个byte，每个bit位的状态表示			总共14个byte，每个bit位的状态
        0x00表示无强制		其对应的输入量是否被强制，1表示被强制；		表示对应的输入量的状态，1表示有输入，
                            0表示没有强制								0表示无输入
    */

    /** @note output
        总共14个byte，每个bit位的状态表示对应的输入量的状态，
        1表示有输入，0表示无输入*/
	int x;
	bool result = false;
	uint8_t *outtemp;
	tSimDigtal *pAux;

	outtemp = output;
	pAux = GetSimDigital();
	
	if(size>0)
	{
		result = true;
		pAux->Sim_Input = input[0];
		if(pAux->Sim_Input == 0xFF)
		{
			for (x = 0;x < NUMBER_OF_DIGITAL_INPUT_BYTES;x++)
			{
				pAux->SimEn_Input[x]  =  *(input + 1 + x);
				pAux->SimVal_Input[x] = *(input + 15 + x);
			}
		}			
		else // no hay ninguna simulacion, forzamos el comando de cada una a cero
		{
			for(x=0;x<NUMBER_OF_DIGITAL_INPUT_BYTES;x++)
			{
				pAux->SimEn_Input[x] = 0x00;
				pAux->SimVal_Input[x] = 0x00;
			}
		}

		for(x = 0;x < 14;x++)
		{
			*(outtemp++) = 0x00;
		}

		*sizeout = outtemp - output;
		for (x = 0;x < NUMBER_OF_DIGITAL_INPUT_BYTES;x++)
		{
			*(output++) = GetDigitalInputByte(x);
		}
	}
	if(result)
	{
		SetTimeout(&TimerPcSim, PCACTIVITY_TIMEOUT);
	}
	return result;
}

/*************************************************************************
* Function Name	:	pcmonitor_dout_proc
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool pcmonitor_dout_proc(uint8_t *input, int size, uint8_t *output, int * sizeout)
{
	/**@note input
 第3个byte		第4个byte～第11个byte						第12个byte～第19个byte
	0xFF表示有强制		总共8个byte，每个bit位的状态表示			总共8个byte，每个bit位的状态表示
	0x00表示无强制		其对应的输出量是否被强制，1表示被强制；		对应的输出量的状态，1表示有输入，0表示无输入
											0表示没有强制
	*/

	/**@note output
			第3个byte～第10个byte
			总共8个byte，每个bit位的状态表示对应的输出量的状态，1表示有输入，0表示无输入
	*/
	bool result = false;
	int  x;
	uint8_t *outtemp;
	tSimDigtal *pAux; 

	outtemp = output;
	pAux = GetSimDigital();
	if(size>0)
	{
		result = true;
		pAux->Sim_Output = input[0];
		if ( pAux->Sim_Output == 0xFF )
		{
			for (x = 0;x < NUMBER_OF_DIGITAL_OUTPUT_BYTES; x++)
			{
				pAux->SimEn_Output[x]  =  *(input +1+ x);
				pAux->SimVal_Output[x] = *(input + 9 + x);
			}
		}			
		else // no hay ninguna simulacion, forzamos el comando de cada una a cero
		{
			for (x = 0;x < NUMBER_OF_DIGITAL_OUTPUT_BYTES; x++)
			{
				pAux->SimEn_Output[x] = 0x00;
				pAux->SimVal_Output[x] = 0x00;
			}
		}

		for (x=0;x<8;x++)
		{
			*(outtemp++) = 0x00;
		}
		*sizeout = outtemp - output;
		for (x = 0;x < NUMBER_OF_DIGITAL_OUTPUT_BYTES;x++)
		{
			*(output++) = GetDigitalOutputByte(x);
		}

		
	}

	if(result)
	{
		SetTimeout(&TimerPcSim, PCACTIVITY_TIMEOUT);
	}
	return result;
}
/*************************************************************************
* Function Name	:	UpdateDigitalInputs
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void UpdateDigitalInputs(void)
{
	BYTE i,j;
	BYTE bitmask[8] ={1,2,4,8,0x10,0x20,0x40,0x80};
	
	///< Buffer Update
	for(i = 0; i < NUMBER_OF_DIGITAL_INPUT_BYTES; i++)
	{
		DigitalInput[i].byte = 0;
	}
	
	if(Expired(&TimerPcSim))
	{
		SimDigtal.Sim_Input = 0x00;
	}
	
	///< Inputs Message
	DigitalInput[0].bits.bit0 = HVAC08_I01;
	DigitalInput[0].bits.bit1 = HVAC08_I02;
	DigitalInput[0].bits.bit2 = HVAC08_I03;
	DigitalInput[0].bits.bit3 = HVAC08_I04;
	DigitalInput[0].bits.bit4 = HVAC08_I05;
	DigitalInput[0].bits.bit5 = HVAC08_I06;
	DigitalInput[0].bits.bit6 = HVAC08_I07;
	DigitalInput[0].bits.bit7 = HVAC08_I08;

	DigitalInput[1].bits.bit0 = HVAC08_I09;
	DigitalInput[1].bits.bit1 = HVAC08_I10;
	DigitalInput[1].bits.bit2 = HVAC08_I11;
	DigitalInput[1].bits.bit3 = HVAC08_I12;
	DigitalInput[1].bits.bit4 = HVAC08_I13;
	DigitalInput[1].bits.bit5 = HVAC08_I14;
	DigitalInput[1].bits.bit6 = HVAC08_I15;
	DigitalInput[1].bits.bit7 = HVAC08_I16;

	DigitalInput[2].bits.bit0 = HVAC08_I17;
	DigitalInput[2].bits.bit1 = HVAC08_I18;
	DigitalInput[2].bits.bit2 = HVAC08_I19;
	DigitalInput[2].bits.bit3 = HVAC08_I20;
	DigitalInput[2].bits.bit4 = HVAC08_I21;
	DigitalInput[2].bits.bit5 = HVAC08_I22;
	DigitalInput[2].bits.bit6 = HVAC08_I23;
	DigitalInput[2].bits.bit7 = HVAC08_I21;

	DigitalInput[3].bits.bit0 = HVAC08_I22;
	DigitalInput[3].bits.bit1 = HVAC08_I23;
	DigitalInput[3].bits.bit2 = HVAC08_I27;
	DigitalInput[3].bits.bit3 = HVAC08_I28;
	DigitalInput[3].bits.bit4 = HVAC08_IO_I01;
	DigitalInput[3].bits.bit5 = HVAC08_IO_I02;
	DigitalInput[3].bits.bit6 = HVAC08_IO_I03;
	DigitalInput[3].bits.bit7 = HVAC08_IO_I04;

	DigitalInput[4].bits.bit0 = HVAC08_IO_I05;
	DigitalInput[4].bits.bit1 = HVAC08_IO_I06;
	DigitalInput[4].bits.bit2 = HVAC08_IO_I07;
	DigitalInput[4].bits.bit3 = HVAC08_IO_I08;
	DigitalInput[4].bits.bit4 = HVAC08_IO_I09;
	DigitalInput[4].bits.bit5 = HVAC08_IO_I10;
	DigitalInput[4].bits.bit6 = HVAC08_IO_I11;
	DigitalInput[4].bits.bit7 = 0;

	DigitalInput[5].bits.bit0 = EXIO_02_I01(0);
	DigitalInput[5].bits.bit1 = EXIO_02_I02(0);
	DigitalInput[5].bits.bit2 = EXIO_02_I03(0);
	DigitalInput[5].bits.bit3 = EXIO_02_I04(0);
	DigitalInput[5].bits.bit4 = EXIO_02_I05(0);
	DigitalInput[5].bits.bit5 = EXIO_02_I06(0);
	DigitalInput[5].bits.bit6 = EXIO_02_I07(0);
	DigitalInput[5].bits.bit7 = EXIO_02_I08(0);

	DigitalInput[6].bits.bit0 = EXIO_02_I09(0);
	DigitalInput[6].bits.bit1 = EXIO_02_I10(0);
	DigitalInput[6].bits.bit2 = EXIO_02_I11(0);
	DigitalInput[6].bits.bit3 = EXIO_02_I12(0);
	DigitalInput[6].bits.bit4 = EXIO_02_I13(0);
	DigitalInput[6].bits.bit5 = EXIO_02_I14(0);
	DigitalInput[6].bits.bit6 = EXIO_02_I15(0);
	DigitalInput[6].bits.bit7 = EXIO_02_I16(0);
	
	if(SimDigtal.Sim_Input==0xff)
	{
		for(i = 0; i < NUMBER_OF_DIGITAL_INPUT_BYTES; i++)
		{
			for(j = 0; j < 8; j++)
			{
				if(SimDigtal.SimEn_Input[i]& bitmask[j])
				{
					DigitalInput[i].byte &= ~bitmask[j];
					DigitalInput[i].byte |= (SimDigtal.SimVal_Input[i]& bitmask[j]);
				}
				else
				{
					SimDigtal.SimVal_Input[i] &= ~bitmask[j];
					SimDigtal.SimVal_Input[i] |= (DigitalInput[i].byte & bitmask[j]);
				}
			}
		}
	}
	else
	{
		for(i = 0; i < NUMBER_OF_DIGITAL_INPUT_BYTES; i++)
		{
			SimDigtal.SimVal_Input[i] = DigitalInput[i].byte;
		}
	}
}

/*************************************************************************
* Function Name	:	UpdateDigitalOutputs
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void UpdateDigitalOutputs(void)
{
	BYTE i,j;
	BYTE bitmask[8] ={1,2,4,8,0x10,0x20,0x40,0x80};
	for(i = 0; i < NUMBER_OF_DIGITAL_OUTPUT_BYTES; i++)
	{
		DigitalOutputReal[i].byte = 0;
	}
		
	if(Expired(&TimerPcSim))
	{
		SimDigtal.Sim_Output = 0x00;
	}
	///< Real Outputs Message
	DigitalOutputReal[0].bits.bit0 = HVAC08_O01_R;
	DigitalOutputReal[0].bits.bit1 = HVAC08_O02_R;
	DigitalOutputReal[0].bits.bit2 = HVAC08_O03_R;
	DigitalOutputReal[0].bits.bit3 = HVAC08_O04_R;
	DigitalOutputReal[0].bits.bit4 = HVAC08_O05_R;
	DigitalOutputReal[0].bits.bit5 = HVAC08_O06_R;
	DigitalOutputReal[0].bits.bit6 = HVAC08_O07_R;
	DigitalOutputReal[0].bits.bit7 = HVAC08_O08_R;
	
	DigitalOutputReal[1].bits.bit0 = HVAC08_O09_R;
	DigitalOutputReal[1].bits.bit1 = HVAC08_O10_R;
	DigitalOutputReal[1].bits.bit2 = HVAC08_O11_R;
	DigitalOutputReal[1].bits.bit3 = HVAC08_O12_R;
	DigitalOutputReal[1].bits.bit4 = HVAC08_O13_R;
	DigitalOutputReal[1].bits.bit5 = HVAC08_O14_R;
	DigitalOutputReal[1].bits.bit6 = HVAC08_O15_R;
	DigitalOutputReal[1].bits.bit7 = HVAC08_O16_R;

	DigitalOutputReal[2].bits.bit0 = HVAC08_O17_R;
	DigitalOutputReal[2].bits.bit1 = HVAC08_O18_R;
	DigitalOutputReal[2].bits.bit2 = HVAC08_O19_R;
	DigitalOutputReal[2].bits.bit3 = HVAC08_O20_R;
	DigitalOutputReal[2].bits.bit4 = HVAC08_O21_R;
	DigitalOutputReal[2].bits.bit5 = HVAC08_O22_R;
	DigitalOutputReal[2].bits.bit6 = HVAC08_O23_R;
	DigitalOutputReal[2].bits.bit7 = HVAC08_O24_R;
	
	DigitalOutputReal[3].bits.bit0 = EXIO_02_O01_R(0);
	DigitalOutputReal[3].bits.bit1 = EXIO_02_O02_R(0);
	DigitalOutputReal[3].bits.bit2 = EXIO_02_O03_R(0);
	DigitalOutputReal[3].bits.bit3 = EXIO_02_O04_R(0);
	DigitalOutputReal[3].bits.bit4 = EXIO_02_O05_R(0);
	DigitalOutputReal[3].bits.bit5 = EXIO_02_O06_R(0);
	DigitalOutputReal[3].bits.bit6 = EXIO_02_O07_R(0);
	DigitalOutputReal[3].bits.bit7 = EXIO_02_O08_R(0);
	
	//=====================================================================
	if(SimDigtal.Sim_Output==0xff)
	{
		for(i = 0; i < NUMBER_OF_DIGITAL_OUTPUT_BYTES; i++)
		{
			for(j = 0; j < 8; j++)
			{
				if(SimDigtal.SimEn_Output[i]& bitmask[j])
				{
					DigitalOutputCmd[i].byte &= ~bitmask[j];
					DigitalOutputCmd[i].byte |= (SimDigtal.SimVal_Output[i]& bitmask[j]);
				}
				else
				{
					SimDigtal.SimVal_Output[i] &= ~bitmask[j];
					SimDigtal.SimVal_Output[i] |= (DigitalOutputCmd[i].byte & bitmask[j]);
				}			
			}
		}
	}
	else
	{
		for(i = 0; i < NUMBER_OF_DIGITAL_OUTPUT_BYTES; i++)
		{
			SimDigtal.SimVal_Output[i] = DigitalOutputCmd[i].byte;
		}
	}
	
	//=====================================================================
	///< Update Outputs Command
	HVAC08_O01_W = DigitalOutputCmd[0].bits.bit0;
	HVAC08_O02_W = DigitalOutputCmd[0].bits.bit1;
	HVAC08_O03_W = DigitalOutputCmd[0].bits.bit2;
	HVAC08_O04_W = DigitalOutputCmd[0].bits.bit3;
	HVAC08_O05_W = DigitalOutputCmd[0].bits.bit4;
	HVAC08_O06_W = DigitalOutputCmd[0].bits.bit5;
	HVAC08_O07_W = DigitalOutputCmd[0].bits.bit6;
	HVAC08_O08_W = DigitalOutputCmd[0].bits.bit7;
	
	HVAC08_O09_W = DigitalOutputCmd[1].bits.bit0;
	HVAC08_O10_W = DigitalOutputCmd[1].bits.bit1;
	HVAC08_O11_W = DigitalOutputCmd[1].bits.bit2;
	HVAC08_O12_W = DigitalOutputCmd[1].bits.bit3;
	HVAC08_O13_W = DigitalOutputCmd[1].bits.bit4;
	HVAC08_O14_W = DigitalOutputCmd[1].bits.bit5;
	HVAC08_O15_W = DigitalOutputCmd[1].bits.bit6;
	HVAC08_O16_W = DigitalOutputCmd[1].bits.bit7;
	
	HVAC08_O17_W = DigitalOutputCmd[2].bits.bit0;
	HVAC08_O18_W = DigitalOutputCmd[2].bits.bit1;
	HVAC08_O19_W = DigitalOutputCmd[2].bits.bit2;
	HVAC08_O20_W = DigitalOutputCmd[2].bits.bit3;
	HVAC08_O21_W = DigitalOutputCmd[2].bits.bit4;
	HVAC08_O22_W = DigitalOutputCmd[2].bits.bit5;
	HVAC08_O23_W = DigitalOutputCmd[2].bits.bit6;
	HVAC08_O24_W = DigitalOutputCmd[2].bits.bit7;
	
	EXIO_02_O01_W(0) = DigitalOutputCmd[3].bits.bit0;
	EXIO_02_O02_W(0) = DigitalOutputCmd[3].bits.bit1;
	EXIO_02_O03_W(0) = DigitalOutputCmd[3].bits.bit2;
	EXIO_02_O04_W(0) = DigitalOutputCmd[3].bits.bit3;
	EXIO_02_O05_W(0) = DigitalOutputCmd[3].bits.bit4;
	EXIO_02_O06_W(0) = DigitalOutputCmd[3].bits.bit5;
	EXIO_02_O07_W(0) = DigitalOutputCmd[3].bits.bit6;
	EXIO_02_O08_W(0) = DigitalOutputCmd[3].bits.bit7;
	
}

/*************************************************************************
* Function Name	:	UpdateAnalogInput
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void UpdateAnalogInput(void)
{
	BYTE id;
	
	for(id = 0; id < NUMBER_OF_ANALOG_INPUT; id++)
	{
		DigitalAIInput[id] = (WORD)(*AnalogInputsConfig[id].value);
	}	
}
/*************************************************************************
* Function Name	:	UpdateAnalogOutput
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void UpdateAnalogOutput(void)
{
	BYTE id;
	
	for(id = 0; id < NUMBER_OF_ANALOG_OUTPUT; id++)
	{
		switch(AnalogOutputsConfig[id].channelId)
		{
			case AO_RETURN_DAMPER1:
				DigitalAOInput[id] = HVAC08_AORD_AO01;
				break;
			case AO_RETURN_DAMPER2:
				DigitalAOInput[id] = HVAC08_AORD_AO02;
				break;					
			case AO_RETURN_DAMPER3:
				DigitalAOInput[id] = EXIO_02_AORD_AO01(0);
				break;
			case AO_RETURN_DAMPER4:
				DigitalAOInput[id] = EXIO_02_AORD_AO02(0);
				break;	
			default:
				break;
			
		}
	}	
}


/*************************************************************************
* Function Name	:	GetSimDigital
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
tSimDigtal *GetSimDigital(void)
{
	return (&SimDigtal);
}

/*************************************************************************
* Function Name	:	GetDigitalInputByte
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
UCHAR GetDigitalInputByte(UCHAR Byte)
{
	return(DigitalInput[Byte].byte);
}

/*************************************************************************
* Function Name	:	GetDigitalOutputByte
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
UCHAR GetDigitalOutputByte(UCHAR Byte)
{
	return(DigitalOutputReal[Byte].byte);
}







bool pcmonitor_damper_door_proc(uint8_t *input, int sizein, uint8_t *output, int* sizeout)
{
    /** @note input
        第3个byte		第4个byte～第5个byte					第6个byte～第37个byte
        0xFF表示有强制	总共2个byte，每个bit位的状态表示		总共32个byte，每四个byte表示对应的风门的需求开度
        0x00表示无强制	其对应的风门是否被强制，1表示被强制；	第6个byte～第29个byte：备用
                        0表示没有强制（第5个byte备用）			第30个byte～第33个byte：强制废排风门需求开度
    */

    /** @note output
        第3个byte～第n个byte
        总共n个byte，前32个byte每四个byte表示对应的风门的需求开度（浮点型数据），
                     后32个byte表示对应风门的实际开度（浮点型数据）
        第3个byte～第26个byte：备用
        第27个byte～第30个byte：废排风门需求开度
        第31个byte～第58个byte：备用
        第59个byte～第62个byte：废排风门当前开度
        第63个byte～第69个byte：备用
    */
    return 70;
}


bool pcmonitor_tcms_data_proc(uint8_t *input, int sizein, uint8_t *output, int* sizeout)
{
    /** @note output
        第4个byte～第51个byte
        总共48个byte(此处可变),数据结构见附件1
        第4个byte～第51个byte
        总共48个byte(此处可变),数据结构见附件2
    */
    return 52;
}


bool pcmonitor_tcms_info_proc(uint8_t *input, int sizein, uint8_t *output, int* sizeout)
{
    /** @note  output
        第3个byte～第14个byte(长度不固定)
        总共12个byte，第3个Byte表示车型
    */
    return 15;
}



/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/


