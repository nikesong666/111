#ifndef _CARTYPE_H
#define _CARTYPE_H

#include "UserApp_Type.h"

typedef enum sCarType
{
	CAR_INVALID = 0, 
	TC1,  
	MP1,
	M1,
	M2,
	MP2,
	TC2,
	NUMBER_OF_CAR_TYPES        
} tCarType;

typedef enum
{
	KLM1= 0,    
	KLM2,  
	KLM3,  
	KLM4,   
	KLM5,
	KLM6,
	NUMBER_OF_KLM   
} tKLM;

typedef enum 
{
	MASTER = 0, 
	SALVE,       
} eEHCUType;


extern void CarTypeInit(void);
extern void CarTypeProcess(void);
extern tCarType  GetCarNumber(void);
extern BYTE      CarTypeGetKLM(tCarType cartype);
extern eEHCUType GetEHCUType(void);

#endif
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
