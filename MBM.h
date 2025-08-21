
#ifndef _MBM_H
#define _MBM_H

#include "UserApp_Type.h"

#define  MODBUS_CFG_BUF_SIZE				255           /* Maximum outgoing message size.                     */
#define  MODBUS_CFG_RTU_EN					0          /* Modbus RTU   is supported when DEF_ENABLED         */

#define  MODBUS_FC01                1        
#define  MODBUS_FC02                2				
#define  MODBUS_FC03                3
#define  MODBUS_FC04                4
#define  MODBUS_FC05                5
#define  MODBUS_FC06                6
#define  MODBUS_FC08                8
#define  MODBUS_FC15                15
#define  MODBUS_FC16                16
#define  MODBUS_FC41                0x41


#define ECFAN1_ID						(0x11)
#define ECFAN2_ID						(0x12)
#define CUR1_ID							(0x21)
#define CUR2_ID							(0x22)

//Inverter
#define INVERTER_RD_NUM						(9)
#define INVERTER_RD_STA_ADDR			(0x0000)
#define INVERTER_WR_NUM						(1)
#define INVERTER_WR_STA_ADDR			(0x0001)

//ECFAN
#define ECFAN_RD_NUM						(30)
#define ECFAN_RD_STA_ADDR				(0x0001)
#define ECFAN_WR_NUM						(3)
#define ECFAN_WR_STA_ADDR				(0x2000)
#define FAN_INV_RTC_WR_NUM				(3)
#define FAN_INV_RTC_WR_STA_ADDR			(0x2003)
//EXV
#define EXV_RD_NUM							(15)
#define EXV_RD_STA_ADDR					(101)
//CUR
#define CUR_RD_NUM						(10)
#define CUR_RD_STA_ADDR				(0x0061)

#define CUR_POW_RD_NUM						(8)
#define CUR_POW_RD_STA_ADDR				(0x0164)

#define CUR_TOTOL_POW_RD_NUM						(2)
#define CUR_TOTOL_RD_STA_ADDR				(0x0000)

typedef enum
{
	EFM1_INV = 0,
	EFM2_INV,
	NUM_DEV
}tMBID;

extern void MbmModbusInit(void);
extern void MbmProcess_200ms(void);
extern void MbmCommuTimeManagement(void);
extern void SetInvCmd(BYTE ID, bool Cmd, SHORT Feq);
extern bool IsMBM_Flt(tMBID ID);
extern bool IsMBM_INVFlt(UCHAR id);
extern void SetMBM_Flt(tMBID ID,bool val);
extern bool IsMBM_Comuok(tMBID ID);
extern bool IsMBM_NoACD(void);
extern bool MbmMsgReader(uint8_t *MsgIn, int sizeIn);
extern bool MbmMsgWriter(uint8_t *MsgOut, int* sizeOut);
extern BYTE MbmGetNoActiveStatus(void);

#endif
/***************************************************************************/
/*    End of file */
/***************************************************************************/

