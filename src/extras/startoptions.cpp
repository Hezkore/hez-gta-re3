#include "common.h"

#include <ctype.h>
#include <math.h>

#include "startoptions.h"
#include "Automobile.h"
#include "Bike.h"
#include "Boat.h"
#include "Camera.h"
#include "Clock.h"
#include "Game.h"
#include "Timecycle.h"
#include "General.h"
#include "ModelInfo.h"
#include "Pad.h"
#include "PathFind.h"
#include "PlayerPed.h"
#include "Streaming.h"
#include "World.h"

#define CHEATS_SIZE 64
#define CAR_NAME_SIZE 32
#define NEAREST_ROAD_SEARCH_RANGE 100.0f
#define SPAWN_HEIGHT 4.0f
#define SPAWN_HEADING 3.49f
#define GROUND_CLEARANCE 0.2f
#define BOAT_SPAWN_DISTANCE 15.0f
#define TELEPORT_GROUND_VALUES 2
#define TELEPORT_ALL_VALUES 3
#define HOURS_PER_DAY 24
#define MINUTES_PER_HOUR 60
// further than a player walks or drives in one frame, so only a teleport or a new start passes it
#define PRINTED_MOVE_METRES 20.0f

static char cheats[CHEATS_SIZE];
static char carName[CAR_NAME_SIZE];
static bool isTeleportWaiting;
static bool hasTeleportHeight;
static CVector teleportPosition;
static bool isTimeWaiting;
static int timeHours;
static int timeMinutes;
#ifdef DEBUG
static bool isPrintingPlayerState;
static int printedPedState = -1;
static bool printedInVehicle;
static CVector printedPosition;
static bool isStartCarBlownUp;
static bool isStartCarMoved;
static CVector startCarPosition;
#endif

void
StartOptions::AddCheat(const char *cheat)
{
	size_t length = strlen(cheats);
	for ( ; *cheat && length < CHEATS_SIZE - 1; cheat++ )
		cheats[length++] = toupper((unsigned char)*cheat);
	cheats[length] = '\0';
}

void
StartOptions::SetCar(const char *modelName)
{
	strncpy(carName, modelName, CAR_NAME_SIZE - 1);
	carName[CAR_NAME_SIZE - 1] = '\0';
}

void
StartOptions::SetTeleport(const char *coordinates)
{
	CVector position(0.0f, 0.0f, 0.0f);
	int count = sscanf(coordinates, "%f,%f,%f", &position.x, &position.y, &position.z);
	if ( count < TELEPORT_GROUND_VALUES || !isfinite(position.x) || !isfinite(position.y) || !isfinite(position.z) ) {
		printf("-teleport needs x,y or x,y,z, not %s\n", coordinates);
		return;
	}
	teleportPosition = position;
	hasTeleportHeight = count == TELEPORT_ALL_VALUES;
	isTeleportWaiting = true;
}

void
StartOptions::SetTime(const char *time)
{
	int hours, minutes;
	if ( sscanf(time, "%d:%d", &hours, &minutes) != 2 || hours < 0 || hours >= HOURS_PER_DAY || minutes < 0 || minutes >= MINUTES_PER_HOUR ) {
		printf("-time needs HH:MM, not %s\n", time);
		return;
	}
	timeHours = hours;
	timeMinutes = minutes;
	isTimeWaiting = true;
}

static bool
IsPlayerInControl(void)
{
	// Loading and fading in still change the player, so wait until both are done
	return FindPlayerPed() != nil && !CPad::GetPad(0)->ArePlayerControlsDisabled()
		&& TheCamera.GetScreenFadeStatus() == FADE_0;
}

static void
TypeCheats(void)
{
	debug("typing the start cheats %s\n", cheats);
	for ( char *c = cheats; *c; c++ )
		CPad::GetPad(0)->AddToPCCheatString(*c);
	cheats[0] = '\0';
}

static void
SpawnCarForPlayer(void)
{
	int32 modelId;
	CBaseModelInfo *modelInfo = CModelInfo::GetModelInfo(carName, &modelId);
	CVehicle *vehicle = nil;
	if ( modelInfo != nil && modelInfo->GetModelType() == MITYPE_VEHICLE )
		vehicle = SpawnCarOnNearestRoad(modelId);

	if ( vehicle == nil )
		debug("could not spawn the start car %s\n", carName);
	else {
		debug("spawned the start car %s\n", carName);
		CPlayerPed *player = FindPlayerPed();
		// a driver's weight presses on the car from where he stands, so from far away it rolls the car over
		player->Teleport(vehicle->GetPosition());
		player->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, vehicle);
		player->WarpPedIntoCar(vehicle);
#ifdef DEBUG
		if ( isStartCarMoved )
			vehicle->Teleport(startCarPosition);
		if ( isStartCarBlownUp )
			vehicle->BlowUpCar(nil);
#endif
	}
	carName[0] = '\0';
}

#ifdef DEBUG
void
StartOptions::PrintPlayerState(void)
{
	isPrintingPlayerState = true;
}

static void
PrintChangedPlayerState(void)
{
	CPlayerPed *player = FindPlayerPed();
	if ( player == nil )
		return;

	CVector position = player->GetPosition();
	if ( player->m_nPedState == printedPedState && player->bInVehicle == printedInVehicle
		&& (position - printedPosition).Magnitude() < PRINTED_MOVE_METRES )
		return;

	printedPedState = player->m_nPedState;
	printedInVehicle = player->bInVehicle;
	printedPosition = position;
	printf("player state %d, in vehicle %d, health %.0f, at %.1f,%.1f,%.1f\n",
		printedPedState, printedInVehicle, player->m_fHealth, position.x, position.y, position.z);
	// a test waits for these lines while the game still runs
	fflush(stdout);
}

void
StartOptions::SetGodMode(void)
{
	CPlayerPed::bGodMode = true;
}

void
StartOptions::BlowUpStartCar(void)
{
	isStartCarBlownUp = true;
}

void
StartOptions::SetStartCarPosition(const char *coordinates)
{
	if ( sscanf(coordinates, "%f,%f,%f", &startCarPosition.x, &startCarPosition.y, &startCarPosition.z) != TELEPORT_ALL_VALUES ) {
		printf("-movecar needs x,y,z, not %s\n", coordinates);
		return;
	}
	isStartCarMoved = true;
}
#endif

void
StartOptions::Apply(void)
{
#ifdef DEBUG
	if ( isPrintingPlayerState )
		PrintChangedPlayerState();
#endif
	if ( (cheats[0] == '\0' && carName[0] == '\0' && !isTeleportWaiting && !isTimeWaiting) || !IsPlayerInControl() )
		return;

	if ( cheats[0] != '\0' )
		TypeCheats();
	if ( isTimeWaiting ) {
		debug("setting the clock to %02d:%02d\n", timeHours, timeMinutes);
		CClock::SetGameClock(timeHours, timeMinutes);
		isTimeWaiting = false;
	}
	if ( isTeleportWaiting ) {
		debug("teleporting to %f,%f,%f\n", teleportPosition.x, teleportPosition.y, teleportPosition.z);
		TeleportPlayer(teleportPosition, hasTeleportHeight);
		isTeleportWaiting = false;
	}
	if ( carName[0] != '\0' )
		SpawnCarForPlayer();
}

// Dropping the car from above with one fixed heading flipped it onto its roof where it
// landed across a curb, so it stands on the ground and faces along the road instead
static void
PlaceCarOnRoad(CVehicle *vehicle, CPathNode &node)
{
	CVector position = node.GetPosition();
	float heading = SPAWN_HEADING;
	if ( node.numLinks > 0 ) {
		CVector along = ThePaths.m_pathNodes[ThePaths.ConnectedNode(node.firstLink)].GetPosition() - position;
		heading = CGeneral::GetATanOfXY(along.x, along.y) - HALFPI;
	}

	bool isGroundFound;
	float groundZ = CWorld::FindGroundZFor3DCoord(position.x, position.y, position.z + SPAWN_HEIGHT, &isGroundFound);
	if ( isGroundFound )
		position.z = groundZ;
	vehicle->SetPosition(position);
	vehicle->SetOrientation(0.0f, 0.0f, heading);
	vehicle->GetMatrix().GetPosition().z += vehicle->GetDistanceFromCentreOfMassToBaseOfModel() + GROUND_CLEARANCE;
}

CVehicle *
SpawnCarOnNearestRoad(int32 modelId)
{
	CStreaming::RequestModel(modelId, 0);
	CStreaming::LoadAllRequestedModels(false);
	if ( !CStreaming::HasModelLoaded(modelId) )
		return nil;

	bool isBoat = CModelInfo::IsBoatModel(modelId);
	int node = -1;
	if ( !isBoat ) {
		node = ThePaths.FindNodeClosestToCoors(FindPlayerCoors(), 0, NEAREST_ROAD_SEARCH_RANGE, false, false);
		if ( node < 0 )
			return nil;
	}

	CVehicle *vehicle;
	if ( isBoat ) {
		vehicle = new CBoat(modelId, RANDOM_VEHICLE);
		vehicle->SetPosition(TheCamera.GetPosition() + TheCamera.GetForward() * BOAT_SPAWN_DISTANCE);
		vehicle->GetMatrix().GetPosition().z += SPAWN_HEIGHT;
		vehicle->SetOrientation(0.0f, 0.0f, SPAWN_HEADING);
	} else {
		if ( CModelInfo::IsBikeModel(modelId) )
			vehicle = new CBike(modelId, RANDOM_VEHICLE);
		else
			vehicle = new CAutomobile(modelId, RANDOM_VEHICLE);
		PlaceCarOnRoad(vehicle, ThePaths.m_pathNodes[node]);
	}

	vehicle->bHasBeenOwnedByPlayer = true;
	vehicle->SetStatus(STATUS_ABANDONED);
	vehicle->m_nDoorLock = CARLOCK_UNLOCKED;
	CWorld::Add(vehicle);
	return vehicle;
}

void
TeleportPlayer(CVector position, bool hasHeight)
{
	CEntity *player = FindPlayerEntity();
	// the coordinates are on the main map, so a teleport from an interior leaves it
	CGame::currArea = AREA_MAIN_MAP;
	CTimeCycle::StopExtraColour(false);
	CStreaming::RemoveBuildingsNotInArea(AREA_MAIN_MAP);
	CStreaming::LoadScene(position);
	CStreaming::LoadSceneCollision(position);
	if ( !hasHeight )
		position.z = CWorld::FindGroundZForCoord(position.x, position.y) + player->GetDistanceFromCentreOfMassToBaseOfModel();
	player->Teleport(position);
}
