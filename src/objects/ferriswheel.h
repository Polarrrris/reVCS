// CFerrisWheel: the wheel of the amusement park, new in VCS. All names ours; only the string "Ferris Wheel" is in the
// executable
#pragma once
#include "types.h"
class CEntity;
class CObject;
enum { FERRISWHEEL_STARTING, FERRISWHEEL_TURNING, FERRISWHEEL_STOPPING, FERRISWHEEL_STOPPED };
enum { NUM_FERRISWHEEL_CABINS = 12 };
class CFerrisWheel {
public:
	static CEntity *pWheel;
	static float Speed, Angle, AngleToGo;
	static uint8 State;
	static uint8 bStopRequested, bCabinsCreated, bCabinModelRequested;
	static float SwingTurning, SwingStopping, CabinDistance;
	static float SwingSpring, SwingDamping;
	static float aSwingAngle[NUM_FERRISWHEEL_CABINS], aSwingSpeed[NUM_FERRISWHEEL_CABINS];
	static CObject *aCabins[NUM_FERRISWHEEL_CABINS];
	static void Init();
	static void Shutdown();
	static void Update();
	static void FindWheel();
	static void CreateCabins();
	static void DeleteCabins();
	static void Start();
	static void Stop();
	static bool HasStopped();
	static CObject *GetCabin(int32 i);
};
