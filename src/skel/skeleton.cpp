#include "common.h"


#include <stdio.h>
#include <math.h>
#include <ctype.h>
#include <string.h>

#include "rwcore.h"

#include "skeleton.h"
#include "platform.h"
#include "main.h"
#include "MemoryHeap.h"
#include "Frontend.h"
#include "GenericGameStorage.h"
#include "startoptions.h"

static RwBool               DefaultVideoMode = TRUE;

RsGlobalType                RsGlobal;

#ifdef _WIN32
RwUInt32    
#else
double
#endif
RsTimer(void)
{
	return psTimer();
}


/*
 *****************************************************************************
 */
void
RsCameraShowRaster(RwCamera * camera)
{
	psCameraShowRaster(camera);

	return;
}

/*
 *****************************************************************************
 */
RwBool
RsCameraBeginUpdate(RwCamera * camera)
{
	return psCameraBeginUpdate(camera);
}

/*
 *****************************************************************************
 */
RwImage*
RsGrabScreen(RwCamera *camera)
{
	return psGrabScreen(camera);
}

/*
 *****************************************************************************
 */
RwBool
RsRegisterImageLoader(void)
{
	return TRUE;
}

/*
 *****************************************************************************
 */
static              RwBool
RsSetDebug(void)
{
	return TRUE;
}

/*
 *****************************************************************************
 */
void
RsMouseSetPos(RwV2d * pos)
{
	psMouseSetPos(pos);

	return;
}

/*
 *****************************************************************************
 */
RwBool
RsSelectDevice(void)
{
	return psSelectDevice();
}

/*
 *****************************************************************************
 */
RwBool
RsInputDeviceAttach(RsInputDeviceType inputDevice,
					RsInputEventHandler inputEventHandler)
{
	switch (inputDevice)
	{
		case rsKEYBOARD:
			{
				RsGlobal.keyboard.inputEventHandler = inputEventHandler;
				RsGlobal.keyboard.used = TRUE;
				break;
			}
		case rsMOUSE:
			{
				RsGlobal.mouse.inputEventHandler = inputEventHandler;
				RsGlobal.mouse.used = TRUE;
				break;
			}
		case rsPAD:
			{
				RsGlobal.pad.inputEventHandler = inputEventHandler;
				RsGlobal.pad.used = TRUE;
				break;
			}
		default:
			{
				return FALSE;
			}
	}

	return TRUE;
}


/*
 *****************************************************************************
 */
static RwBool
rsCommandLine(RwChar *arg)
{
	RsEventHandler(rsFILELOAD, arg);

	return TRUE;
}


/*
 *****************************************************************************
 */
static RwBool
rsPreInitCommandLine(RwChar *arg)
{
	// These options take their value from the next argument
	static const RwChar *OPTION_LOAD_SAVE = RWSTRING("-loadsave");
	static const RwChar *OPTION_CHEAT = RWSTRING("-cheat");
	static const RwChar *OPTION_SPAWN_CAR = RWSTRING("-spawncar");
	static const RwChar *OPTION_TELEPORT = RWSTRING("-teleport");
	static const RwChar *OPTION_TIME = RWSTRING("-time");
#ifdef DEBUG
	static const RwChar *OPTION_PAD = RWSTRING("-pad");
	static const RwChar *OPTION_PLAYER_MODEL = RWSTRING("-playermodel");
	static const RwChar *OPTION_GARAGE_EXTRAS = RWSTRING("-garageextras");
	static const RwChar *OPTION_SHAKE = RWSTRING("-shake");
	static const RwChar *OPTION_JACK_CAR = RWSTRING("-jackcar");
	static const RwChar *OPTION_STALL = RWSTRING("-stall");
	static const RwChar *OPTION_TRACK_PLAYER = RWSTRING("-trackplayer");
	static const RwChar *OPTION_PLAYER_STATE = RWSTRING("-playerstate");
	static const RwChar *OPTION_GOD_MODE = RWSTRING("-godmode");
	static const RwChar *OPTION_KILL_SEEN = RWSTRING("-killseen");
	static const RwChar *OPTION_BLOW_UP_CAR = RWSTRING("-blowupcar");
	static const RwChar *OPTION_OPEN_CAR_DOOR = RWSTRING("-opencardoor");
	static const RwChar *OPTION_SWING_CAR_DOOR = RWSTRING("-swingcardoor");
	static const RwChar *OPTION_MOVE_CAR = RWSTRING("-movecar");
#endif
	static const RwChar *optionTakingValue = nil;
	if( optionTakingValue )
	{
		if( optionTakingValue == OPTION_LOAD_SAVE )
		{
			int32 slot = atoi(arg);
			if( slot >= 1 && slot <= SLOT_COUNT )
				CMenuManager::m_nStartUpSaveSlot = slot - 1;
			else
				printf("%s needs a save slot from 1 to %d, not %s\n", OPTION_LOAD_SAVE, SLOT_COUNT, arg);
		}
		else if( optionTakingValue == OPTION_CHEAT )
			StartOptions::AddCheat(arg);
		else if( optionTakingValue == OPTION_SPAWN_CAR )
			StartOptions::SetCar(arg);
		else if( optionTakingValue == OPTION_TIME )
			StartOptions::SetTime(arg);
#ifdef DEBUG
		else if( optionTakingValue == OPTION_PAD )
			StartOptions::SetPadFeed(arg);
		else if( optionTakingValue == OPTION_PLAYER_MODEL )
			StartOptions::SetPlayerModel(arg);
		else if( optionTakingValue == OPTION_GARAGE_EXTRAS )
			StartOptions::SetGarageExtrasTest(arg);
		else if( optionTakingValue == OPTION_SHAKE )
			StartOptions::SetShake(arg);
		else if( optionTakingValue == OPTION_JACK_CAR )
			StartOptions::SetCarToJack(arg);
		else if( optionTakingValue == OPTION_STALL )
			StartOptions::SetStall(arg);
		else if( optionTakingValue == OPTION_MOVE_CAR )
			StartOptions::SetStartCarPosition(arg);
#endif
		else
			StartOptions::SetTeleport(arg);

		optionTakingValue = nil;
		return TRUE;
	}
	if( !strcmp(arg, OPTION_LOAD_SAVE) )
	{
		optionTakingValue = OPTION_LOAD_SAVE;
		return TRUE;
	}
	if( !strcmp(arg, OPTION_CHEAT) )
	{
		optionTakingValue = OPTION_CHEAT;
		return TRUE;
	}
	if( !strcmp(arg, OPTION_SPAWN_CAR) )
	{
		optionTakingValue = OPTION_SPAWN_CAR;
		return TRUE;
	}
	if( !strcmp(arg, OPTION_TELEPORT) )
	{
		optionTakingValue = OPTION_TELEPORT;
		return TRUE;
	}
	if( !strcmp(arg, OPTION_TIME) )
	{
		optionTakingValue = OPTION_TIME;
		return TRUE;
	}
#ifdef DEBUG
	if( !strcmp(arg, OPTION_PAD) )
	{
		optionTakingValue = OPTION_PAD;
		return TRUE;
	}
	if( !strcmp(arg, OPTION_PLAYER_MODEL) )
	{
		optionTakingValue = OPTION_PLAYER_MODEL;
		return TRUE;
	}
	if( !strcmp(arg, OPTION_GARAGE_EXTRAS) )
	{
		optionTakingValue = OPTION_GARAGE_EXTRAS;
		return TRUE;
	}
	if( !strcmp(arg, OPTION_SHAKE) )
	{
		optionTakingValue = OPTION_SHAKE;
		return TRUE;
	}
	if( !strcmp(arg, OPTION_JACK_CAR) )
	{
		optionTakingValue = OPTION_JACK_CAR;
		return TRUE;
	}
	if( !strcmp(arg, OPTION_STALL) )
	{
		optionTakingValue = OPTION_STALL;
		return TRUE;
	}
	if( !strcmp(arg, OPTION_TRACK_PLAYER) )
	{
		StartOptions::TrackPlayer();
		return TRUE;
	}
	if( !strcmp(arg, OPTION_PLAYER_STATE) )
	{
		StartOptions::PrintPlayerState();
		return TRUE;
	}
	if( !strcmp(arg, OPTION_GOD_MODE) )
	{
		StartOptions::SetGodMode();
		return TRUE;
	}
	if( !strcmp(arg, OPTION_KILL_SEEN) )
	{
		StartOptions::KillSeenPeds();
		return TRUE;
	}
	if( !strcmp(arg, OPTION_BLOW_UP_CAR) )
	{
		StartOptions::BlowUpStartCar();
		return TRUE;
	}
	if( !strcmp(arg, OPTION_OPEN_CAR_DOOR) )
	{
		StartOptions::OpenStartCarDoor();
		return TRUE;
	}
	if( !strcmp(arg, OPTION_SWING_CAR_DOOR) )
	{
		StartOptions::SwingStartCarDoor();
		return TRUE;
	}
	if( !strcmp(arg, OPTION_MOVE_CAR) )
	{
		optionTakingValue = OPTION_MOVE_CAR;
		return TRUE;
	}
#endif

	if( !strcmp(arg, RWSTRING("-vms")) )
	{
		DefaultVideoMode = FALSE;

		return TRUE;
	}
#ifndef MASTER
	if (!strcmp(arg, RWSTRING("-animviewer")))
	{
		gbModelViewer = TRUE;

		return TRUE;
	}
#endif
	return FALSE;
}

/*
 *****************************************************************************
 */
RsEventStatus
RsKeyboardEventHandler(RsEvent event, void *param)
{
	if (RsGlobal.keyboard.used)
	{
		return RsGlobal.keyboard.inputEventHandler(event, param);
	}

	return rsEVENTNOTPROCESSED;
}

/*
 *****************************************************************************
 */
RsEventStatus
RsPadEventHandler(RsEvent event, void *param)
{
	if (RsGlobal.pad.used)
	{
		return RsGlobal.pad.inputEventHandler(event, param);
	}

	return rsEVENTNOTPROCESSED;
}

/*
 *****************************************************************************
 */
RsEventStatus
RsEventHandler(RsEvent event, void *param)
{
	RsEventStatus       result;
	RsEventStatus       es;
  
	/*
	 * Give the application an opportunity to override any events...
	 */
	es = AppEventHandler(event, param);

	/*
	 * We never allow the app to replace the quit behaviour,
	 * only to intercept...
	 */
	if (event == rsQUITAPP)
	{
		/*
		 * Set the flag which causes the event loop to exit...
		 */
		RsGlobal.quit = TRUE;
	}

	if (es == rsEVENTNOTPROCESSED)
	{
		switch (event)
		{
			case rsSELECTDEVICE:
				result =
					(RsSelectDevice()? rsEVENTPROCESSED : rsEVENTERROR);
				break;

			case rsCOMMANDLINE:
				result = (rsCommandLine((RwChar *) param) ?
						  rsEVENTPROCESSED : rsEVENTERROR);
				break;
			case rsPREINITCOMMANDLINE:
				result = (rsPreInitCommandLine((RwChar *) param) ?
						  rsEVENTPROCESSED : rsEVENTERROR);
				break;
			case rsINITDEBUG:
				result =
					(RsSetDebug()? rsEVENTPROCESSED : rsEVENTERROR);
				break;

			case rsREGISTERIMAGELOADER:
				result = (RsRegisterImageLoader()?
						  rsEVENTPROCESSED : rsEVENTERROR);
				break;

			case rsRWTERMINATE:
				RsRwTerminate();
				result = (rsEVENTPROCESSED);
				break;

			case rsRWINITIALIZE:
				result = (RsRwInitialize(param) ?
						  rsEVENTPROCESSED : rsEVENTERROR);
				break;

			case rsTERMINATE:
				RsTerminate();
				result = (rsEVENTPROCESSED);
				break;

			case rsINITIALIZE:
				result =
					(RsInitialize()? rsEVENTPROCESSED : rsEVENTERROR);
				break;

			default:
				result = (es);
				break;

		}
	}
	else
	{
		result = (es);
	}

	return result;
}

/*
 *****************************************************************************
 */
void
RsRwTerminate(void)
{
	/* Close RenderWare */

	RwEngineStop();
	RwEngineClose();
	RwEngineTerm();

	return;
}

/*
 *****************************************************************************
 */
RwBool
RsRwInitialize(void *displayID)
{
	RwEngineOpenParams  openParams;

	PUSH_MEMID(MEMID_RENDER);	// NB: not popped on failed return

	/*
	 * Start RenderWare...
	 */
	 
	if (!RwEngineInit(psGetMemoryFunctions(), 0, rsRESOURCESDEFAULTARENASIZE))
	{
		return (FALSE);
	}

	/*
	 * Install any platform specific file systems...
	 */
	psInstallFileSystem();
	
	/*
	 * Initialize debug message handling...
	 */
	RsEventHandler(rsINITDEBUG, nil);

	/*
	 * Attach all plugins...
	 */
	if (RsEventHandler(rsPLUGINATTACH, nil) == rsEVENTERROR)
	{
		return (FALSE);
	}

	/*
	 * Attach input devices...
	 */
	if (RsEventHandler(rsINPUTDEVICEATTACH, nil) == rsEVENTERROR)
	{
		return (FALSE);
	}
	
	openParams.displayID = displayID;

	if (!RwEngineOpen(&openParams))
	{
		RwEngineTerm();
		return (FALSE);
	}
	
	if (RsEventHandler(rsSELECTDEVICE, displayID) == rsEVENTERROR)
	{
		RwEngineClose();
		RwEngineTerm();
		return (FALSE);
	}
	
	if (!RwEngineStart())
	{
		RwEngineClose();
		RwEngineTerm();
		return (FALSE);
	}

	/*
	 * Register loaders for an image with a particular file extension...
	 */
	RsEventHandler(rsREGISTERIMAGELOADER, nil);

	psNativeTextureSupport();

	RwTextureSetMipmapping(FALSE);
	RwTextureSetAutoMipmapping(FALSE);

	POP_MEMID();

	return TRUE;
}

/*
 *****************************************************************************
 */
void
RsTerminate(void)
{
	psTerminate();

	return;
}

/*
 *****************************************************************************
 */
RwBool
RsInitialize(void)
{
	/*
	 * Initialize Platform independent data...
	 */
	RwBool              result;

	RsGlobal.appName = RWSTRING("GTA3");
	RsGlobal.maximumWidth = DEFAULT_SCREEN_WIDTH;
	RsGlobal.maximumHeight = DEFAULT_SCREEN_HEIGHT;
	RsGlobal.width = DEFAULT_SCREEN_WIDTH;
	RsGlobal.height = DEFAULT_SCREEN_HEIGHT;
	
	RsGlobal.maxFPS = 30;
	 
	RsGlobal.quit = FALSE;

	/* setup the keyboard */
	RsGlobal.keyboard.inputDeviceType = rsKEYBOARD;
	RsGlobal.keyboard.inputEventHandler = nil;
	RsGlobal.keyboard.used = FALSE;

	/* setup the mouse */
	RsGlobal.mouse.inputDeviceType = rsMOUSE;
	RsGlobal.mouse.inputEventHandler = nil;
	RsGlobal.mouse.used = FALSE;

	/* setup the pad */
	RsGlobal.pad.inputDeviceType = rsPAD;
	RsGlobal.pad.inputEventHandler = nil;
	RsGlobal.pad.used = FALSE;

	result = psInitialize();

	return result;
}
