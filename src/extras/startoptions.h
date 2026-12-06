#pragma once

class CPed;
class CVehicle;
class CVector;

// Command line options such as -cheat, -spawncar, -teleport and -time, which act once the player can play
namespace StartOptions
{
	void AddCheat(const char *cheat);
	void SetCar(const char *modelName);
	void SetTeleport(const char *coordinates);
	void SetTime(const char *time);
	void Apply(void);
#ifdef DEBUG
	// -pad control=value@milliseconds,... plays pad presses through the standard pad, for tests
	void SetPadFeed(const char *events);
	void FeedPad(void);
	// -playermodel NAME gives the player a ped model, such as cop
	void SetPlayerModel(const char *modelName);
	// -garageextras STORED,NEXT stores and restores the car STORED as a save garage does, then makes the car NEXT and prints its extras
	void SetGarageExtrasTest(const char *modelNames);
	// -shake STRENGTH keeps the camera shaking, as an explosion of that strength does for a moment
	void SetShake(const char *strength);
	// -jackcar MODEL makes a car with a driver on the nearest road and sends the player to steal it
	void SetCarToJack(const char *modelName);
	// -stall MILLISECONDS holds every logical frame up, as slow loading does, so that several pass in one rendered frame
	void SetStall(const char *milliseconds);
	// -trackplayer prints where the body of the player is drawn, each time it is drawn
	void TrackPlayer(void);
	void PrintDrawnPlayer(CPed *player);
#endif
}

CVehicle *SpawnCarOnNearestRoad(int32 modelId);
// Without a height, the player lands on the ground at x and y
void TeleportPlayer(CVector position, bool hasHeight);
