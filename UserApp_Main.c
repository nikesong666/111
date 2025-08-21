/*************************************************************************
**		Include Files																											**
*************************************************************************/
#include <rthw.h>
#include <stdio.h>
#include "drv_led.h"
#include "UserApp_Include.h"

/*************************************************************************
**		Function																													**
*************************************************************************/
void UserApp_Main(void);
/*
extern int app_ftp_client_task_create(void);
extern void set_file_header_name(const char* name);
extern void set_file_header_name(const char* name);
extern void set_ftp_server_ip(const char* name);
extern void set_ftp_server_user(const char* name);
extern void set_ftp_server_pass(const char* name);
*/
/*************************************************************************
* Function Name	:	UserApp_Main
* Description	:	
* Input			:	
* Output		:	
* Return		:	
**************************************************************************/
void UserApp_Main(void)
{
	static bool InitOnceFlag = false;
	static WORD uappStartDelay = 300;		///<  N * 10ms 
	
	//识别DI，车辆识别码
	if(uappStartDelay > 0)
	{
		AppIOProcess();
		uappStartDelay--;
		return;
	}

	if(InitOnceFlag == false)
	{
		InitOnceFlag = true;
		
		CarTypeInit();
		AppIOProcess();		
		CarTypeProcess();
		App_Init();
        Rs485CommsInit();
        if (GetEHCUType()==MASTER)
        {
           	MVBInit();
        }    
	}
	
	// 10ms process
	AppIOProcess();
	//HMIProcess();

	if(GetTaskEvery50msActive())
	{
		ClearTaskEvery50ms();
        if (GetEHCUType()==MASTER)
        {
		    MVBPeriodicTask50ms();
        }	
	}
	
	if(GetTaskEvery100msActive())
	{
		ClearTaskEvery100ms();
        if (GetEHCUType()==MASTER)
        {
		    MVBInterfaceProcess();
        }
		App_Process_100ms();	
	}
	if(GetTaskEvery200msActive())
	{
		ClearTaskEvery200ms();
	}
	if(GetTaskEvery500msActive())
	{
		ClearTaskEvery500ms();
		hw_drv_set_led_ctl("RUN", LED_RUN_MODE_BKINK, 1);
		hw_drv_set_led_ctl("RUN1", LED_RUN_MODE_BKINK, 1);	
	}

	if(GetTaskEvery1secActive())
	{
		ClearTaskEvery1sec();
        if (GetEHCUType()==MASTER)
        {
		    MVBPeriodicTask();
        }
		App_Process_1s();
	}
	
	if(GetTaskEvery2secActive())
	{
		ClearTaskEvery2sec();
	}
}

//}
/***************************************************************************/
/** @} <--  End of file  -->                                               */
/***************************************************************************/



