/*************************************************************************
**		Include Files																											**
*************************************************************************/
#include <rthw.h>
#include <string.h>
#include <stdlib.h>
#include "uApp.h"
#include "UserApp_Include.h"


/*************************************************************************
**		Definition,Const																									**
*************************************************************************/

/****************************************************************************
    Variables
****************************************************************************/
static tSwVersion   SwVersion =
{
	/* BYTE    x        */  0,
	/* BYTE    y        */  1,
	/* BYTE    z        */  0,
	/* BYTE    z        */  1,
	/* DWORD   buildId  */  0x00000000
};

static tProductCode SwCode =
{
	/* BYTE    X        */  'H',
	/* WORD    yyy      */  '04',
	/* DWORD   zzzzz    */  32457,
	/* BYTE    issue    */  0
};
/*************************************************************************
**		Function																													**
*************************************************************************/
bool GetSwVersion(tSwVersion * version);
bool GetSwCode(tProductCode * code);
DWORD GetFirmwareVersion(BYTE id);

/*************************************************************************
* Function Name	:	GetSwVersion
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetSwVersion (tSwVersion * version)
{
	bool result = false;
	
	if(version != NULL)
	{
		version->x          = SwVersion.x;
		version->y          = SwVersion.y;
		version->z          = SwVersion.z;
   		version->v          = SwVersion.v;     
		version->buildId    = SwVersion.buildId;
		result = true;
	}
	return result;
}
/*************************************************************************
* Function Name	:	GetSwCode
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
bool GetSwCode (tProductCode * code)
{
	bool result = false;
	
	if(code != NULL)
	{
		code->X		= SwCode.X;
		code->yyy   = SwCode.yyy;
		code->zzzzz = SwCode.zzzzz;
		code->issue = SwCode.issue;
		result = true;
	}
	return result;
}

/*************************************************************************
* Function Name	:	GetFirmwareVersion
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
DWORD GetFirmwareVersion(BYTE id)
{
	DWORD ver = 0;
	switch(id)
	{
		case 1:  //HVAC08
			ver = HVAC08.BASE.APP_VER;
			break;
		case 2: //HVAC08_IO
			ver =  HVAC_HWVER.SOFT_V_HVAC08_IO;
			break;
		case 3: //EXIO02[0]
			ver = HVAC_HWVER.SOFT_V_EXIO02[0];
			break;	
		case 4: //MVB
			ver = HVAC_HWVER.SOFT_V_MVB;
			break;	
		default:
			break;
		
	}
	return ver;
	
}

/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
