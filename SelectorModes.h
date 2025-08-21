#ifndef _SELECTORMODES_H
#define _SELECTORMODES_H

#include "UserApp_Type.h"


typedef enum
{
	CODE_OFF = 0,  	
	CODE_TCMS = 1,
	CODE_AUTO = 2,
	CODE_VENT = 3,
	CODE_MANUAL = 4,
	CODE_INVALID
} tSelectorMode;

typedef enum
{
	CODE_SP19 = 0,  
	CODE_SP21 = 1,
	CODE_SP23 = 2,
	CODE_SP25 = 3,
	CODE_SP27 = 4,
	CODE_SP_INVALID
} tSelectorTmp;

extern void SelectorModeInit(void);
extern void SelectorModeProcess(void);
extern tSelectorMode GetSelectorMode(void);
extern tSelectorTmp  GetSelectorTemp(void);

#endif
//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/
