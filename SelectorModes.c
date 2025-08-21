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

/****************************************************************************
    Variables
****************************************************************************/
static tSelectorMode SelectorMode;   ///< Storage for selector code
static tSelectorTmp  SelectorTemp;  
static SetTimerTypeDef Filter_Mode,Filter_SetPoint;

/*************************************************************************
**		Function																													**
*************************************************************************/
void SelectorInit(void);
void SelectorModeProcess(void);
tSelectorMode GetSelectorMode(void);

/*************************************************************************
**		Intelnal Function																									**
*************************************************************************/


/*************************************************************************
* Function Name	:	RegulationInit
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void SelectorModeInit(void)
{
    SelectorMode = CODE_INVALID;
	SelectorTemp = CODE_SP23;
}
/*************************************************************************
* Function Name	:	SelectorModeProcess
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void SelectorModeProcess(void)
{
	tSelectorMode Aux_ModeSelector;
	tSelectorTmp  Aux_TempSelector;
	Aux_ModeSelector = (tSelectorMode)((GetDigitalInput(DI_MODE_SELECTOR_1)?4:0)+(GetDigitalInput(DI_MODE_SELECTOR_2)?2:0)+(GetDigitalInput(DI_MODE_SELECTOR_3)?1:0));
	Aux_TempSelector = (tSelectorTmp)((GetDigitalInput(DI_TEMP_SELECTOR_1)?4:0)+(GetDigitalInput(DI_TEMP_SELECTOR_2)?2:0)+(GetDigitalInput(DI_TEMP_SELECTOR_3)?1:0));

	if (Aux_ModeSelector==SelectorMode)
	{
		SetTimeout(&Filter_Mode,1000);
	}
	if(Expired(&Filter_Mode))
	{
		SelectorMode = Aux_ModeSelector;
	}

	if (Aux_TempSelector==SelectorTemp)
	{
		SetTimeout(&Filter_SetPoint,1000);
	}
	if(Expired(&Filter_SetPoint))
	{
		SelectorTemp = Aux_TempSelector;
	}	
}

/*************************************************************************
* Function Name	:	GetSelectorMode
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
tSelectorMode GetSelectorMode(void)
{
    return SelectorMode;
}

/*************************************************************************
* Function Name	:	GetSelectorMode
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
tSelectorTmp GetSelectorTemp(void)
{
    return SelectorTemp;
}


/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
