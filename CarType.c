/*************************************************************************
**		Include Files																											**
*************************************************************************/
#include <rthw.h>
#include <string.h>
#include <stdlib.h>
#include "ipv4_config.h"
#include "UserApp_Include.h"

/*************************************************************************
**		Definition,Const																									**
*************************************************************************/

/****************************************************************************
    Variables
****************************************************************************/
static tCarType CarTypeValue = CAR_INVALID;
static eEHCUType EHCP_Type  = MASTER;

/*************************************************************************
**		Function																													**
*************************************************************************/
void CarTypeInit(void);
void CarTypeProcess(void);
tCarType GetCarNumber(void);
BYTE CarTypeGetKLM(tCarType cartype);
eEHCUType GetEHCUType(void);

/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/
static tCarType DecodeFromInputs (void);
static int IpSetConifg(eEHCUType type);

/*************************************************************************
* Function Name	:	CarTypeInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CarTypeInit(void)
{
	CarTypeValue = CAR_INVALID;
	EHCP_Type  = MASTER;
}

/*************************************************************************
* Function Name	:	CarTypeProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void CarTypeProcess(void)
{
	CarTypeValue = DecodeFromInputs();
#if DEBUG
	CarTypeValue = MP1;
	EHCP_Type  = SALVE;	
	//EHCP_Type  = MASTER;
#endif
	IpSetConifg(EHCP_Type);  
}

/*************************************************************************
* Function Name	:	GetCarNumber
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
tCarType GetCarNumber(void)
{
	return CarTypeValue;
}

/*************************************************************************
* Function Name	:	GetEHCUType
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
eEHCUType GetEHCUType(void)
{
#if DEBUG
	//return (MASTER);
	return (SALVE);
#else
	return EHCP_Type;
#endif
}

/*************************************************************************
* Function Name	:	CarTypeGetKLM
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
BYTE CarTypeGetKLM(tCarType cartype)
{
	tKLM nKLM = KLM1;

	switch(cartype)
	{
		case TC1:
		default:
			nKLM = KLM1;
			break;
		case MP1:
			nKLM = KLM2;
			break;
		case M1:
			nKLM = KLM3;
			break;
		case M2:
			nKLM = KLM4;
			break;
		case MP2:
			nKLM = KLM5;
			break;
		case TC2:
			nKLM = KLM6;
			break;
	}
	return (BYTE)nKLM;
}


/*************************************************************************
* Function Name	:	DecodeFromInputs
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static tCarType DecodeFromInputs (void)
{
	tCarType result = CAR_INVALID;

	bool in_CarId_0;
	bool in_CarId_1;
	bool in_CarId_2;
	BYTE aux;

	in_CarId_0 = GetDigitalInput(DI_CAR_ID1);
	in_CarId_1 = GetDigitalInput(DI_CAR_ID2);
	in_CarId_2 = GetDigitalInput(DI_CAR_ID3);

	aux = ((in_CarId_0) ? 4 : 0) + ((in_CarId_1) ? 2 : 0) + ((in_CarId_2) ? 1 : 0) + 1;

	if (aux == 0)
	{
		EHCP_Type  = SALVE;
	}	
	else if(aux <= 6)
	{
		EHCP_Type  = MASTER;
		result = (tCarType)aux;
	}

    return result;
}


/*************************************************************************
* Function Name	:	IpSetConifg
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
static int IpSetConifg(eEHCUType type)
{
	int res = 1;
	
	switch(type)
	{
		default:
		case MASTER:
			res = ipv4_netif_deploy(NULL, "210.0.0.1", "0.0.0.0", "255.255.255.0");
			break;
		case SALVE:
			res = ipv4_netif_deploy(NULL, "210.0.0.2", "0.0.0.0", "255.255.255.0");
			break;
	}

	return res;
}
//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
