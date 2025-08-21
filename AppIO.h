#ifndef _AppIO_H
#define _AppIO_H

#include "UserApp_Type.h"
#include "drv_dio.h"

#define NUMBER_OF_DIGITAL_INPUT_BYTES							7
#define NUMBER_OF_DIGITAL_OUTPUT_BYTES							4

typedef enum
{
	DI_CM1_FBK,
	DI_CM2_FBK,
	DI_CFM_FBK,
	DI_CFM_CB,
	DI_EFM_MAIN_FBK,
	DI_EFM_EMG_FBK,
	DI_EFM_REDUN_FBK,
	DI_EFM_CB,
	DI_EFM_REDUN_CB,
	DI_LPS1,
	DI_HPS1,
	DI_LPS2,
	DI_HPS2,
	DI_EFM_OT,
	DI_CFM_OT,
	DI_EFM_REDUN_OT,
	DI_RAD1_OPN_FBK,
	DI_RAD2_OPN_FBK,
	DI_RAD3_OPN_FBK,
	DI_RAD4_OPN_FBK,
	DI_REDUN_ACTIVE,
	DI_EXAD1_CLS_FBK,
	DI_EXAD2_CLS_FBK,
	DI_ACD1,
	DI_ACD2,
	DI_INV_FBK,

	DI_CAR_ID1,
	DI_CAR_ID2,
	DI_CAR_ID3,

	DI_MODE_SELECTOR_1,
	DI_MODE_SELECTOR_2,
	DI_MODE_SELECTOR_3,
	DI_TEMP_SELECTOR_1,
	DI_TEMP_SELECTOR_2,
	DI_TEMP_SELECTOR_3,

	DI_NUMBER_OF_INPUTS
}tDigitalInputs;

typedef enum
{
	DO_EFM_REDUN = 0,
	DO_EFM_MAIN,
	DO_EFM_EMG,
	DO_CFM,
	DO_CM1,
	DO_CM2,
	DO_LLV1,
	DO_LLV2,
	DO_FAD_OPN,
	DO_FAD_CLS,
	DO_RAD_OPN,
	DO_RAD_CLS,
	DO_AIRCL_ON,
	DO_ACTIVE,
	DO_EXAD_OPN,
	DO_EXAD_CLS,
	DO_EMG_INV_ON,

	DO_NUMBER_OF_OUTPUTS
}tDigitalOutputs;


//==========================================


typedef enum
{
	AI_FAT = 0,
	AI_RAT,
	AI_SAT,
	AI_FAD1_POS,
	AI_FAD2_POS,
	AI_FAD3_POS,
	AI_FAD4_POS,

	NUMBER_OF_ANALOG_INPUT
}tAnalogInputs;


typedef enum
{
	AO_RETURN_DAMPER1 = 0,
	AO_RETURN_DAMPER2,
	AO_RETURN_DAMPER3,
	AO_RETURN_DAMPER4,
	NUMBER_OF_ANALOG_OUTPUT
}tAnalogOutputs;



extern void AppIOProcess(void);
extern bool GetDigitalInput(tDigitalInputs id);
extern BYTE GetDigitalInputs(BYTE byteNum);
extern bool GetDigitalOutput(tDigitalOutputs id);
extern BYTE GetDigitalRealOutputs(BYTE byteNum);
extern void SetDigitalOutput(tDigitalOutputs id, bool value);
extern WORD GetAnalogInput(tAnalogInputs id);
extern WORD GetAnalogOutput(tAnalogOutputs id);
extern void SetAnalogOutput(tAnalogOutputs id, FLOAT value);
extern bool pcmonitor_din_proc(uint8_t *input, int size, uint8_t *output, int * sizeout);
extern bool pcmonitor_dout_proc(uint8_t *input, int size, uint8_t *output, int * sizeout);
extern bool  pcmonitor_damper_door_proc(uint8_t *input, int size, uint8_t *output, int * sizeout);
extern bool  pcmonitor_simulate_recvfromtcms_proc(uint8_t *input, int size, uint8_t *output, int * sizeout);
extern bool  pcmonitor_simulate_sendtotcms_proc(uint8_t *input, int size, uint8_t *output, int * sizeout);
extern bool  pcmonitor_tcms_info_proc(uint8_t *input, int size, uint8_t *output, int * sizeout);

#endif
/***************************************************************************/
/** @} */ /*    End of file */
/***************************************************************************/

