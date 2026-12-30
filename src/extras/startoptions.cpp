#include "common.h"

#include <ctype.h>
#include <math.h>

#include "startoptions.h"
#include "Automobile.h"
#include "Bike.h"
#include "Boat.h"
#include "Camera.h"
#include "Clock.h"
#include "Frontend.h"
#include "Game.h"
#include "Timecycle.h"
#include "Garages.h"
#include "General.h"
#include "ModelInfo.h"
#include "Pad.h"
#include "PathFind.h"
#include "PlayerPed.h"
#include "Pools.h"
#include "Radar.h"
#include "Streaming.h"
#include "Timer.h"
#include "Wanted.h"
#include "World.h"

#define CHEATS_SIZE 64
#define CAR_NAME_SIZE 32
#define MODEL_NAME_SIZE 32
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
#define KILL_SEEN_METRES 30.0f
#define KILL_SEEN_INTERVAL_MS 1000
#define KILL_SEEN_DAMAGE 1000.0f
#define MOST_DRUNK 255
#define DRUNK_SWAY_REPORT_MS 6000
// the fastest a door swings in one step, see CDoor::Process
#define DOOR_PUSH_SPEED 0.3f

static char cheats[CHEATS_SIZE];
static char carName[CAR_NAME_SIZE];
static bool isTeleportWaiting;
static bool hasTeleportHeight;
static CVector teleportPosition;
static bool isTimeWaiting;
static int timeHours;
static int timeMinutes;
#ifdef DEBUG
static char playerModelName[MODEL_NAME_SIZE];
static char garageStoredCarName[CAR_NAME_SIZE];
static char garageNextCarName[CAR_NAME_SIZE];
static float heldShakeStrength;
static bool isPrintingPlayerState;
static char carToJackName[CAR_NAME_SIZE];
static bool isTrackingPlayer;
static int printedPedState = -1;
static bool printedInVehicle;
static CVector printedPosition;
static bool isStartCarBlownUp;
static bool isStartCarMoved;
static bool isStartCarDoorOpen;
static float drawnLeftDoorAngle;
static float drawnRightDoorAngle;
static float drawnLeftDoorError;
static float drawnRightDoorError;
static bool isStartCarDoorSwung;
static float lastLeftDoorAngle;
static CVector lastLeftDoorRight;
static CVector lastLeftDoorForward;
static int leftDoorMoves;
static int leftDoorDrawnMoves;
static bool isKillingSeenPeds;
static uint32 lastSeenKillTime;
static int seenKillRounds;
static int killedPeds;
static int killedGangPeds;
static CVector startCarPosition;
static int heldDrunkenness;
static uint32 drunkSwayReportTime;
static int drunkSwayTurns;
static int drunkSwayReports;
static bool wasCameraRolledRight;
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

static bool
HasWaitingOptions(void)
{
	return cheats[0] != '\0' || carName[0] != '\0' || isTeleportWaiting || isTimeWaiting
#ifdef DEBUG
		|| playerModelName[0] != '\0' || garageStoredCarName[0] != '\0' || carToJackName[0] != '\0'
#endif
		;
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
PutPlayerInCar(CVehicle *vehicle)
{
	CPlayerPed *player = FindPlayerPed();
	// a driver's weight presses on the car from where he stands, so from far away it rolls the car over
	player->Teleport(vehicle->GetPosition());
	player->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, vehicle);
	player->WarpPedIntoCar(vehicle);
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
		PutPlayerInCar(vehicle);
#ifdef DEBUG
		if ( isStartCarMoved )
			vehicle->Teleport(startCarPosition);
		if ( isStartCarBlownUp )
			vehicle->BlowUpCar(nil);
		if ( isStartCarDoorOpen && vehicle->IsCar() ) {
			CAutomobile *car = (CAutomobile *)vehicle;
			car->OpenDoor(CAR_DOOR_LF, DOOR_FRONT_LEFT, 1.0f);
			// a door somebody opened and left swings until it is shut
			car->Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_SWINGING);
		}
		if ( isStartCarDoorSwung && vehicle->IsCar() ) {
			CAutomobile *car = (CAutomobile *)vehicle;
			CDoor &door = car->Doors[DOOR_FRONT_RIGHT];
			car->Damage.SetDoorStatus(DOOR_FRONT_RIGHT, DOOR_STATUS_SWINGING);
			door.m_fAngVel = door.RetAngleWhenOpen() > 0.0f ? DOOR_PUSH_SPEED : -DOOR_PUSH_SPEED;
		}
#endif
	}
	carName[0] = '\0';
}

#ifdef DEBUG
void
StartOptions::SetPlayerModel(const char *modelName)
{
	strncpy(playerModelName, modelName, MODEL_NAME_SIZE - 1);
	playerModelName[MODEL_NAME_SIZE - 1] = '\0';
}

static void
ChangePlayerModel(void)
{
	int32 modelId;
	CBaseModelInfo *modelInfo = CModelInfo::GetModelInfo(playerModelName, &modelId);
	if ( modelInfo == nil || modelInfo->GetModelType() != MITYPE_PED )
		debug("could not find the player model %s\n", playerModelName);
	else {
		CPlayerPed *player = FindPlayerPed();
		AssocGroupId animGroup = player->m_animGroup;
		player->DeleteRwObject();
		CStreaming::RequestModel(modelId, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_DONT_REMOVE);
		CStreaming::LoadAllRequestedModels(false);
		player->m_modelIndex = -1;
		player->SetModelIndex(modelId);
		player->m_animGroup = animGroup;
		debug("changed the player model to %s\n", playerModelName);
	}
	playerModelName[0] = '\0';
}

void
StartOptions::SetGarageExtrasTest(const char *modelNames)
{
	const char *comma = strchr(modelNames, ',');
	if ( comma == nil || comma == modelNames || comma[1] == '\0'
	    || comma - modelNames >= CAR_NAME_SIZE || strlen(comma + 1) >= CAR_NAME_SIZE ) {
		printf("-garageextras needs STORED,NEXT car names, not %s\n", modelNames);
		return;
	}
	strncpy(garageStoredCarName, modelNames, comma - modelNames);
	garageStoredCarName[comma - modelNames] = '\0';
	strcpy(garageNextCarName, comma + 1);
}

static int32
LoadCarModel(const char *name)
{
	int32 modelId;
	CBaseModelInfo *modelInfo = CModelInfo::GetModelInfo(name, &modelId);
	if ( modelInfo == nil || modelInfo->GetModelType() != MITYPE_VEHICLE )
		return -1;
	CStreaming::RequestModel(modelId, 0);
	CStreaming::LoadAllRequestedModels(false);
	return CStreaming::HasModelLoaded(modelId) ? modelId : -1;
}

static void
TestGarageExtras(void)
{
	int32 storedId = LoadCarModel(garageStoredCarName);
	int32 nextId = LoadCarModel(garageNextCarName);
	if ( storedId < 0 || nextId < 0 )
		printf("garage extras: could not load %s and %s\n", garageStoredCarName, garageNextCarName);
	else {
		// the same two steps a save garage takes when its door closes on a car and opens again
		CVehicle *parked = new CAutomobile(storedId, RANDOM_VEHICLE);
		CStoredCar storedCar;
		storedCar.StoreCar(parked);
		delete parked;
		delete storedCar.RestoreCar();

		CVehicle *next = SpawnCarOnNearestRoad(nextId);
		if ( next == nil )
			printf("garage extras: no road near the player for %s\n", garageNextCarName);
		else {
			// in the car, so the camera shows it
			PutPlayerInCar(next);
			printf("garage extras: glitch %d, stored %s has %d extras to pick from, next %s has %d and got %d,%d\n",
				CGarages::bExtralessVehicleGlitch,
				garageStoredCarName, ((CVehicleModelInfo *)CModelInfo::GetModelInfo(storedId))->m_numComps,
				garageNextCarName, ((CVehicleModelInfo *)CModelInfo::GetModelInfo(nextId))->m_numComps,
				next->m_aExtras[0], next->m_aExtras[1]);
		}
	}
	// a test waits for this line while the game still runs
	fflush(stdout);
	garageStoredCarName[0] = '\0';
}
#endif

#ifdef DEBUG
void
StartOptions::SetShake(const char *strength)
{
	heldShakeStrength = atof(strength);
	if ( heldShakeStrength <= 0.0f )
		printf("-shake needs a strength above 0, such as 0.6 for an explosion, not %s\n", strength);
}
#endif

#ifdef DEBUG
void
StartOptions::SetDrunkenness(const char *amount)
{
	heldDrunkenness = atoi(amount);
	if ( heldDrunkenness < 1 || heldDrunkenness > MOST_DRUNK ) {
		printf("-drunk needs an amount from 1 to %d, not %s\n", MOST_DRUNK, amount);
		heldDrunkenness = 0;
	}
}

// The drunk camera rolls from side to side, so each change of side is half a sway
static void
HoldPlayerDrunk(void)
{
	FindPlayerPed()->m_nDrunkenness = heldDrunkenness;

	bool isCameraRolledRight = TheCamera.GetRight().z > 0.0f;
	if ( isCameraRolledRight != wasCameraRolledRight )
		drunkSwayTurns++;
	wasCameraRolledRight = isCameraRolledRight;

	uint32 time = CTimer::GetTimeInMilliseconds();
	if ( drunkSwayReportTime == 0 )
		drunkSwayReportTime = time + DRUNK_SWAY_REPORT_MS;
	if ( time < drunkSwayReportTime )
		return;

	printf("drunk sway report %d: the camera roll changed side %d times in %d ms\n",
		++drunkSwayReports, drunkSwayTurns, DRUNK_SWAY_REPORT_MS);
	// a test waits for these lines while the game still runs
	fflush(stdout);
	drunkSwayTurns = 0;
	drunkSwayReportTime += DRUNK_SWAY_REPORT_MS;
}
#endif

#ifdef DEBUG
void
StartOptions::SetCarToJack(const char *modelName)
{
	strncpy(carToJackName, modelName, CAR_NAME_SIZE - 1);
	carToJackName[CAR_NAME_SIZE - 1] = '\0';
}

static void
SendPlayerToJackCar(void)
{
	int32 modelId;
	CBaseModelInfo *modelInfo = CModelInfo::GetModelInfo(carToJackName, &modelId);
	CVehicle *vehicle = nil;
	if ( modelInfo != nil && modelInfo->GetModelType() == MITYPE_VEHICLE )
		vehicle = SpawnCarOnNearestRoad(modelId);

	if ( vehicle == nil || vehicle->SetUpDriver() == nil )
		printf("could not make the car to jack %s with a driver\n", carToJackName);
	else {
		printf("sending the player to jack the car %s\n", carToJackName);
		// the driver of an abandoned car leaves it, so the car waits as traffic does
		vehicle->SetStatus(STATUS_PHYSICS);
		vehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		vehicle->AutoPilot.m_nCruiseSpeed = 0;
		FindPlayerPed()->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, vehicle);
	}
	carToJackName[0] = '\0';
}

void
StartOptions::TrackPlayer(void)
{
	isTrackingPlayer = true;
}

// A rendered frame with no line has no player in it, and a body that jumps away for one line was drawn in the wrong place
void
StartOptions::PrintDrawnPlayer(CPed *player)
{
	if ( !isTrackingPlayer )
		return;

	CVector body = player->GetNodePosition(PED_MID);
	CVector fromCar(0.0f, 0.0f, 0.0f);
	if ( player->m_pMyVehicle )
		fromCar = Invert(player->m_pMyVehicle->GetMatrix()) * body;
	// one bone against another, since they move also when the body itself stands still
	CVector footFromBody = player->GetNodePosition(PED_FOOTR) - body;
	printf("player drawn in frame %u at %.3f of logical frame %u: ped state %d, in vehicle %d, body %.3f,%.3f,%.3f, from the car %.3f,%.3f,%.3f, right foot from the body %.4f,%.4f,%.4f\n",
		CTimer::GetRenderFrameCounter(), CTimer::GetLogicalFrameFraction(), CTimer::GetFrameCounter(),
		player->m_nPedState, player->bInVehicle, body.x, body.y, body.z, fromCar.x, fromCar.y, fromCar.z,
		footFromBody.x, footFromBody.y, footFromBody.z);
}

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
StartOptions::OpenStartCarDoor(void)
{
	isStartCarDoorOpen = true;
}

void
StartOptions::SwingStartCarDoor(void)
{
	isStartCarDoorSwung = true;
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

void
StartOptions::KillSeenPeds(void)
{
	isKillingSeenPeds = true;
}

// What a player on a rampage does, so the count says how fast new peds come to a player who stands still
static void
KillPedsOnScreen(void)
{
	if ( CTimer::GetTimeInMilliseconds() - lastSeenKillTime < KILL_SEEN_INTERVAL_MS )
		return;
	lastSeenKillTime = CTimer::GetTimeInMilliseconds();

	int livingPeds = 0;
	for ( int i = CPools::GetPedPool()->GetSize() - 1; i >= 0; i-- ) {
		CPed *ped = CPools::GetPedPool()->GetSlot(i);
		if ( ped == nil || ped->IsPlayer() || ped->DyingOrDead() )
			continue;

		livingPeds++;
		if ( !ped->GetIsOnScreen() || (ped->GetPosition() - FindPlayerCoors()).Magnitude() > KILL_SEEN_METRES )
			continue;

		ped->InflictDamage(nil, WEAPONTYPE_UZI, KILL_SEEN_DAMAGE, PEDPIECE_TORSO, 0);
		// a ped in a car, or one only the player may hurt, takes no damage
		if ( ped->m_fHealth > 0.0f )
			continue;

		killedPeds++;
		if ( ped->IsGangMember() )
			killedGangPeds++;
		livingPeds--;
	}
	printf("kill seen round %d: killed %d peds, %d of them gang members, %d peds live on\n",
		++seenKillRounds, killedPeds, killedGangPeds, livingPeds);
	// a test waits for these lines while the game still runs
	fflush(stdout);
}
#endif

void
StartOptions::Apply(void)
{
#ifdef DEBUG
	// a shake fades, so it starts again every frame
	if ( heldShakeStrength > 0.0f && IsPlayerInControl() )
		CamShakeNoPos(&TheCamera, heldShakeStrength);
	if ( isPrintingPlayerState )
		PrintChangedPlayerState();
	if ( isKillingSeenPeds && IsPlayerInControl() )
		KillPedsOnScreen();
	if ( heldDrunkenness > 0 && IsPlayerInControl() )
		HoldPlayerDrunk();
#endif
	if ( !HasWaitingOptions() || !IsPlayerInControl() )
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
#ifdef DEBUG
	if ( playerModelName[0] != '\0' )
		ChangePlayerModel();
	if ( carToJackName[0] != '\0' )
		SendPlayerToJackCar();
	if ( garageStoredCarName[0] != '\0' )
		TestGarageExtras();
#endif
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
	// the coordinates are on the main map, so a teleport from an interior such as the hotel leaves it
	CGame::currArea = AREA_MAIN_MAP;
	CTimeCycle::StopExtraColour(false);
	CStreaming::RemoveBuildingsNotInArea(AREA_MAIN_MAP);
	CStreaming::LoadScene(position);
	CStreaming::LoadSceneCollision(position);
	if ( !hasHeight )
		position.z = CWorld::FindGroundZForCoord(position.x, position.y) + player->GetDistanceFromCentreOfMassToBaseOfModel();
	player->Teleport(position);
}

#ifdef DEBUG
#define PAD_FEED_EVENTS 64
#define PAD_FEED_CONTROL_SIZE 8

// One timed change of a pad control, counted from the moment the player can play
struct PadFeedEvent
{
	uint32 atMilliseconds;
	char control[PAD_FEED_CONTROL_SIZE];
	float value;
};

struct PadFeedControl
{
	const char *name;
	bool CStandardPadState::*button;
	float CStandardPadState::*axis;
};

static const PadFeedControl padFeedControls[] = {
	{ "a", &CStandardPadState::A, nil }, { "b", &CStandardPadState::B, nil },
	{ "x", &CStandardPadState::X, nil }, { "y", &CStandardPadState::Y, nil },
	{ "lb", &CStandardPadState::LeftBumper, nil }, { "rb", &CStandardPadState::RightBumper, nil },
	{ "back", &CStandardPadState::Back, nil }, { "start", &CStandardPadState::Start, nil },
	{ "ls", &CStandardPadState::LeftThumb, nil }, { "rs", &CStandardPadState::RightThumb, nil },
	{ "up", &CStandardPadState::DPadUp, nil }, { "down", &CStandardPadState::DPadDown, nil },
	{ "left", &CStandardPadState::DPadLeft, nil }, { "right", &CStandardPadState::DPadRight, nil },
	{ "lt", nil, &CStandardPadState::LeftTrigger }, { "rt", nil, &CStandardPadState::RightTrigger },
	{ "lx", nil, &CStandardPadState::LeftX }, { "ly", nil, &CStandardPadState::LeftY },
	{ "rx", nil, &CStandardPadState::RightX }, { "ry", nil, &CStandardPadState::RightY },
};

static PadFeedEvent padFeedEvents[PAD_FEED_EVENTS];
static int padFeedEventCount;
static int padFeedNextEvent;
static CStandardPadState padFeedState;
static bool isPadFeedRunning;
static uint32 padFeedStartMilliseconds;

static const PadFeedControl *
FindPadFeedControl(const char *name)
{
	for ( int i = 0; i < ARRAY_SIZE(padFeedControls); i++ )
		if ( !strcmp(padFeedControls[i].name, name) )
			return &padFeedControls[i];
	return nil;
}

void
StartOptions::SetPadFeed(const char *events)
{
	const char *next = events;
	while ( *next && padFeedEventCount < PAD_FEED_EVENTS ) {
		PadFeedEvent &event = padFeedEvents[padFeedEventCount];
		int length = 0;
		if ( sscanf(next, "%7[a-z]=%f@%u%n", event.control, &event.value, &event.atMilliseconds, &length) != 3
		    || !FindPadFeedControl(event.control) ) {
			printf("-pad needs control=value@milliseconds,..., not %s\n", next);
			padFeedEventCount = 0;
			return;
		}
		padFeedEventCount++;
		next += length;
		if ( *next == ',' )
			next++;
	}
}

// -1 with no waypoint on the map
static int
GetMapMarker(void)
{
#ifdef MAP_ENHANCEMENTS
	return CRadar::TargetMarkerId;
#else
	return -1;
#endif
}

#ifdef MAP_ENHANCEMENTS
extern CVector2D mapCrosshair;
#endif

// how far the map crosshair is from the middle of the screen
static CVector2D
GetMapCrosshairOffset(void)
{
#ifdef MAP_ENHANCEMENTS
	return CVector2D(mapCrosshair.x - SCREEN_WIDTH / 2, mapCrosshair.y - SCREEN_HEIGHT / 2);
#else
	return CVector2D(0.0f, 0.0f);
#endif
}

// How many degrees a door part is turned away from the angle of its door
static float
GetDrawnDoorError(CAutomobile *car, eDoors door, int32 component)
{
	if ( car->m_aCarNodes[component] == nil )
		return 0.0f;
	float axes[3] = { 0.0f, 0.0f, 0.0f };
	axes[car->Doors[door].m_nAxis] = car->Doors[door].m_fAngle;
	CMatrix expected;
	expected.SetRotate(axes[0], axes[1], axes[2]);
	CMatrix drawn(RwFrameGetMatrix(car->m_aCarNodes[component]));
	float trace = DotProduct(expected.GetRight(), drawn.GetRight()) + DotProduct(expected.GetForward(), drawn.GetForward()) + DotProduct(expected.GetUp(), drawn.GetUp());
	return RADTODEG(acosf(Clamp((trace - 1.0f) / 2.0f, -1.0f, 1.0f)));
}

// The door parts only stand as drawn while a car is drawn, the game logic writes them too
void
StartOptions::StoreDrawnDoors(CAutomobile *car)
{
	if ( FindPlayerPed() == nil || car != FindPlayerPed()->m_pMyVehicle )
		return;
	drawnLeftDoorAngle = RADTODEG(car->Doors[DOOR_FRONT_LEFT].m_fAngle);
	drawnRightDoorAngle = RADTODEG(car->Doors[DOOR_FRONT_RIGHT].m_fAngle);
	drawnLeftDoorError = GetDrawnDoorError(car, DOOR_FRONT_LEFT, CAR_DOOR_LF);
	drawnRightDoorError = GetDrawnDoorError(car, DOOR_FRONT_RIGHT, CAR_DOOR_RF);

	if ( car->m_aCarNodes[CAR_DOOR_LF] == nil )
		return;
	CMatrix drawn(RwFrameGetMatrix(car->m_aCarNodes[CAR_DOOR_LF]));
	if ( car->Doors[DOOR_FRONT_LEFT].m_fAngle != lastLeftDoorAngle )
		leftDoorMoves++;
	if ( (drawn.GetRight() - lastLeftDoorRight).MagnitudeSqr() != 0.0f || (drawn.GetForward() - lastLeftDoorForward).MagnitudeSqr() != 0.0f )
		leftDoorDrawnMoves++;
	lastLeftDoorAngle = car->Doors[DOOR_FRONT_LEFT].m_fAngle;
	lastLeftDoorRight = drawn.GetRight();
	lastLeftDoorForward = drawn.GetForward();
}

static void
PrintPadFeedState(const PadFeedEvent &event)
{
	CPlayerPed *player = FindPlayerPed();
	CVehicle *vehicle = FindPlayerVehicle();
	CPhysical *mover = vehicle ? (CPhysical *)vehicle : (CPhysical *)player;
	float forwardSpeed = DotProduct(mover->GetMoveSpeed(), mover->GetForward());
	// how far the camera looks away from where the player or the car points
	float cameraTurn = CGeneral::LimitRadianAngle(TheCamera.GetForward().Heading() - mover->GetForward().Heading());
	printf("pad feed %s=%.2f at %u ms: ped state %d, weapon %d with %d ammo, wanted level %d, camera mode %d, camera turn %.3f, player heading %.1f, crouched %d, forward speed %.3f, setup %d, fade %d, deadzone %d, stick %d,%d, car view %d, menu page %d, map marker %d, map crosshair %.0f,%.0f, map legend %d, front doors drawn at %.2f and %.2f, off by %.2f and %.2f, driver door moved %d times and was drawn at %d places\n",
		event.control, event.value, event.atMilliseconds, player->GetPedState(), player->GetWeapon()->m_eWeaponType, player->GetWeapon()->m_nAmmoTotal,
		player->m_pWanted->m_nWantedLevel, TheCamera.Cams[TheCamera.ActiveCam].Mode, cameraTurn, RADTODEG(player->m_fRotationCur), player->bIsDucking, forwardSpeed, CPad::GetPad(0)->Mode, TheCamera.GetScreenFadeStatus(), CPad::StickDeadzone, CPad::GetPad(0)->NewState.LeftStickX, CPad::GetPad(0)->NewState.LeftStickY, (int)TheCamera.CarZoomIndicator,
		FrontEndMenuManager.m_bMenuActive ? FrontEndMenuManager.m_nCurrScreen : MENUPAGE_NONE, GetMapMarker(), GetMapCrosshairOffset().x, GetMapCrosshairOffset().y, FrontEndMenuManager.m_PrefsShowLegends,
		drawnLeftDoorAngle, drawnRightDoorAngle, drawnLeftDoorError, drawnRightDoorError, leftDoorMoves, leftDoorDrawnMoves);
	// a test waits for these lines while the game still runs
	fflush(stdout);
}

void
StartOptions::FeedPad(void)
{
	if ( padFeedEventCount == 0 )
		return;
	if ( !isPadFeedRunning ) {
		// the other options first, so the presses land on the start car or the teleported player
		if ( HasWaitingOptions() || !IsPlayerInControl() )
			return;
		isPadFeedRunning = true;
		padFeedStartMilliseconds = CTimer::GetTimeInMillisecondsPauseMode(); // runs on in the menus too
	}

	uint32 elapsed = CTimer::GetTimeInMillisecondsPauseMode() - padFeedStartMilliseconds;
	for ( ; padFeedNextEvent < padFeedEventCount && padFeedEvents[padFeedNextEvent].atMilliseconds <= elapsed; padFeedNextEvent++ ) {
		const PadFeedEvent &event = padFeedEvents[padFeedNextEvent];
		const PadFeedControl *control = FindPadFeedControl(event.control);
		if ( control->button )
			padFeedState.*control->button = event.value != 0.0f;
		else
			padFeedState.*control->axis = event.value;
		PrintPadFeedState(event);
	}
	CPad::GetPad(0)->AffectFromStandardPad(padFeedState);
}
#endif
