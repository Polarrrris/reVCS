// The mission scripts: CRunningScript, CTheScripts and the checks that belong to them. Offsets in comments; names as in
// Vice City where the code is the same
#pragma once
#include "pools.h"
#include "scriptpath.h"
#include "slist.h"
#include "text.h"
#include "ped.h"
#include "vehicle.h"
#include "object.h"
#include "rgba.h"
#include "font.h"
#include "sprite2d.h"
class CPlayerInfo;
class CBuilding;
class CRunningScript;
extern int32 ScriptParams[32];
extern uint16 gFreezeDuration;
extern uint8 gFreezeState; // Hud.cpp
enum {
	SCRIPT_TEXT_MAX_LENGTH = 64,
	USED_OBJECT_NAME_LENGTH = 24,
	MAX_CLEANUP = 50,
	MAX_UPSIDEDOWN_CAR_CHECKS = 6,
	MAX_STUCK_CAR_CHECKS = 16
};
enum { SCRIPT_HANDLE_EMPIRE = 0x800000, SCRIPT_HANDLE_BUILDING = 0x1000000 }; // names ours: the pool of a handle
enum { CLEANUP_UNUSED, CLEANUP_CAR, CLEANUP_CHAR, CLEANUP_OBJECT };

struct intro_script_rectangle { // 0x18
	struct {
		float left, bottom, right, top; // no constructor of CRect runs here
	} m_sRect;
	CRGBA m_sColor; // 0x10
	uint8 m_bIsUsed; // 0x14
	uint8 m_bBeforeFade;
	int16 m_nTextureId; // 0x16
	intro_script_rectangle() {}
};
struct intro_text_line { // 0xA8
	CRGBA m_sColor;
	CRGBA m_sBackgroundColor; // 0x4
	float m_fScaleX; // 0x8
	float m_fScaleY;
	float m_fWrapX; // 0x10
	float m_fCenterSize;
	uint8 m_nFont; // 0x18
	float m_fAtX; // 0x1C
	float m_fAtY; // 0x20
	uint8 m_bJustify : 1; // 0x24
	uint32 m_bCentered : 1;
	uint32 m_bBackground : 1;
	uint32 m_bBackgroundOnly : 1;
	uint32 m_bTextProportional : 1;
	uint32 m_bTextBeforeFade : 1;
	uint32 m_bRightJustify : 1;
	uint16 m_Text[SCRIPT_TEXT_MAX_LENGTH]; // 0x26
	void Reset()
	{
		m_fScaleX = 0.48f;
		m_fScaleY = 1.12f;
		m_sColor = CRGBA(225, 225, 225, 255);
		m_bJustify = false;
		m_bRightJustify = false;
		m_bCentered = false;
		m_bBackground = false;
		m_bBackgroundOnly = false;
		m_fWrapX = 478.0f;
		m_fCenterSize = 640.0f;
		m_sBackgroundColor = CRGBA(128, 128, 128, 128);
		m_bTextProportional = true;
		m_bTextBeforeFade = false;
		m_nFont = FONT_STANDARD;
		m_fAtX = 0.0f;
		m_fAtY = 0.0f;
	}
};
struct script_sphere_struct { // 0x20
	CVector m_vecCenter;
	uint32 m_Id; // 0x10
	float m_fRadius; // 0x14
	uint16 m_Index; // 0x18
	uint8 m_bInUse; // 0x1A
	uint8 unk_1B;
	uint8 m_nType; // 0x1C, name ours: type of the marker, 9 at the start
	script_sphere_struct() {}
};
struct cleanup_entity_struct {
	int32 id;
	uint8 type;
}; // 0x8
class CMissionCleanup {
public:
	cleanup_entity_struct m_sEntities[MAX_CLEANUP];
	uint8 m_nCount; // 0x190
	CMissionCleanup();
	void Init();
	cleanup_entity_struct *FindFree(CRunningScript *script);
	void AddEntityToList(int32 id, uint8 type, CRunningScript *script); // the script is not used
	// name of the last one ours
	void RemoveEntityFromList(int32 id, uint8 type, CRunningScript *script, bool bKeepStatic);
	void Process(CRunningScript *script, bool bKeepExtraColour); // name of the last one ours
	bool Contains(int32 id, uint8 type); // 25b8a8, new, name ours
	void CheckIfCollisionHasLoadedForMissionObjects(CRunningScript *script);
};
struct upsidedown_car_data {
	int32 m_nVehicleIndex;
	uint32 m_nUpsideDownTimer;
};
class CUpsideDownCarCheck {
public:
	upsidedown_car_data m_sCars[MAX_UPSIDEDOWN_CAR_CHECKS];
	void Init();
	bool IsCarUpsideDown(int32 id, CRunningScript *script = nil);
	void UpdateTimers(CRunningScript *script);
	void AddCarToCheck(int32 id, CRunningScript *script);
	void RemoveCarFromCheck(int32 id);
	bool HasCarBeenUpsideDownForAWhile(int32 id, CRunningScript *script);
};
struct stuck_car_data { // 0x30
	int32 m_nVehicleIndex;
	CVector m_vecPos; // 0x10
	int32 m_nLastCheck; // 0x20
	float m_fRadius;
	uint32 m_nStuckTime;
	uint8 m_bStuck; // 0x2C
	stuck_car_data() {}
	void Reset()
	{
		m_nVehicleIndex = -1;
		m_vecPos = CVector(-5000.0f, -5000.0f, -5000.0f);
		m_nLastCheck = -1;
		m_fRadius = 0.0f;
		m_nStuckTime = 0;
		m_bStuck = false;
	}
};
class CStuckCarCheck {
public:
	stuck_car_data m_sCars[MAX_STUCK_CAR_CHECKS];
	void Init();
	void Process();
	void AddCarToCheck(int32 id, float radius, uint32 time, CRunningScript *script);
	void RemoveCarFromCheck(int32 id);
	bool HasCarBeenStuckForAWhile(int32 id, CRunningScript *script);
};

// Types of the parameters in the script. Numbers above are variables: 11-12 the two timers, 13-108 local variables,
// 109-204 local arrays, 205-229 global variables, 230- global arrays
enum {
	ARGUMENT_END,
	ARGUMENT_INT_ZERO, // no data
	ARGUMENT_FLOAT_ZERO, // no data
	ARGUMENT_FLOAT_1BYTE, // the upper byte, the others are 0
	ARGUMENT_FLOAT_2BYTES, // the upper two bytes
	ARGUMENT_FLOAT_3BYTES, // the upper three bytes
	ARGUMENT_INT32,
	ARGUMENT_INT8,
	ARGUMENT_INT16,
	ARGUMENT_FLOAT,
	ARGUMENT_STRING, // 10, characters with a zero at the end
	ARGUMENT_TIMER, // 11
	ARGUMENT_LOCAL = 13,
	ARGUMENT_LOCAL_ARRAY = 109,
	ARGUMENT_GLOBAL = 205,
	ARGUMENT_GLOBAL_ARRAY = 230
};
struct tUsedObject {
	char name[USED_OBJECT_NAME_LENGTH];
	int32 index;
};
struct tBuildingSwap {
	CBuilding *m_pBuilding;
	int32 m_nNewModel;
	int32 m_nOldModel;
};
enum { VAR_ANY = 0, VAR_LOCAL = 1, VAR_GLOBAL = 2 }; // for GetPointerToScriptVariable, which does not use it
enum { MAX_STACK_DEPTH = 16, NUM_LOCAL_VARS = 96, LOCAL_TIMERS_START = 104, NUM_TIMERS = 2 };
// one method for each command, table in Script.cpp; name ours
typedef int32 (CRunningScript::*tScriptCommand)(int32 command);
class CRunningScript {
public: // 0x218
	enum { ANDOR_NONE, ANDS_1, ANDS_8 = 8, ORS_1 = 21, ORS_8 = 28 };
	CRunningScript *next, *prev;
	int32 m_nId; // 0x8
	int32 unk_C;
	uint32 m_nIp; // 0x10
	uint32 m_anStack[MAX_STACK_DEPTH]; // 0x14
	int32 m_anLocalVariables[LOCAL_TIMERS_START + NUM_TIMERS]; // 0x54, the timers are the last two
	int32 m_nLocalsPointer; // 0x1FC, name ours: first local variable of the running function
	uint32 m_nWakeTime; // 0x200
	uint16 m_nStackPointer; // 0x204
	uint16 m_nAndOrState; // 0x206
	uint8 m_bIsActive; // 0x208
	uint8 m_bCondResult;
	uint8 m_bIsMissionScript;
	uint8 m_bSkipWakeTime;
	uint8 m_bNotFlag; // 0x20C
	uint8 m_bDeatharrestEnabled;
	uint8 m_bDeatharrestExecuted;
	char m_abScriptName[8]; // 0x20F
	uint8 m_bMissionFlag; // 0x217

	void SetIP(uint32 ip) { m_nIp = ip; }
	CRunningScript *GetNext() const { return next; }
	void UpdateTimers(uint32 timeStep)
	{
		m_anLocalVariables[LOCAL_TIMERS_START] += timeStep;
		m_anLocalVariables[LOCAL_TIMERS_START + 1] += timeStep;
	}
	char *GetTextParam(); // name ours: a string in the script, 0 = none
	int32 GetScriptOffset(void *p); // name ours: a string in the script space as parameter
	int32 CollectParameters(uint32 *pIp, int count, int32 *params);
	void CollectParameters(uint32 *pIp, int count) { CollectParameters(pIp, count, ScriptParams); }
	int32 CollectNextParameterWithoutIncreasingPC(uint32 ip);
	void StoreParameters(uint32 *pIp, int16 number);
	int32 *GetPointerToScriptVariable(uint32 *pIp, uint8 type);
	void Init();
	void RemoveScriptFromList(CRunningScript **list);
	void AddScriptToList(CRunningScript **list);
	void Process();
	int32 ProcessOneCommand();
	void DoDeatharrestCheck();
	void ReturnFromGosubOrFunction();
	int16 GetPadState(uint16 pad, uint16 button);
#include "scriptmethods.h" // the commands, one method each
	uint32 CollectLocateParameters(uint32 *pIp, bool b3D);
	void LocatePlayerCommand(int32 command, uint32 *pIp);
	void LocatePlayerCharCommand(int32 command, uint32 *pIp);
	void LocatePlayerCarCommand(int32 command, uint32 *pIp);
	void CharInAngledAreaCheckCommand(int32 command, uint32 *pIp);
	bool GetDistancesToScreenEdges(const CVector &pos, float *left, float *right, float *bottom, float *top);
	void LocateCharCommand(int32 command, uint32 *pIp);
	void LocateCharCharCommand(int32 command, uint32 *pIp);
	void LocateCharCarCommand(int32 command, uint32 *pIp);
	void LocateCharObjectCommand(int32 command, uint32 *pIp);
	void LocateCarCommand(int32 command, uint32 *pIp);
	void LocateObjectCommand(int32 command, uint32 *pIp);
	void PlayerInAreaCheckCommand(int32 command, uint32 *pIp);
	void PlayerInAngledAreaCheckCommand(int32 command, uint32 *pIp);
	void CharInAreaCheckCommand(int32 command, uint32 *pIp);
	void CarInAreaCheckCommand(int32 command, uint32 *pIp);
	void ObjectInAreaCheckCommand(int32 command, uint32 *pIp);
	void LocateCollectiveCommand(int32 command, uint32 *pIp);
	void LocateCollectiveCharCommand(int32 command, uint32 *pIp);
	void LocateCollectiveCarCommand(int32 command, uint32 *pIp);
	void LocateCollectivePlayerCommand(int32 command, uint32 *pIp);
	void CollectiveInAreaCheckCommand(int32 command, uint32 *pIp);
	bool ThisIsAValidRandomCop(uint32 mi, int cop, int swat, int fbi, int army, int miami);
	bool ThisIsAValidRandomPed(uint32 pedtype, int civ, int gang, int criminal);
	bool CheckDamagedWeaponType(int32 actual, int32 type);
	float LimitAngleOnCircle(float angle) { return angle < 0.0f ? angle + 360.0f : angle; }
	inline uint16 *GetTextByKeyFromScript();
	void UpdateCompareFlag(bool flag)
	{
		if (m_bNotFlag)
			flag = flag != true;
		else
			flag = flag != false;
		if (m_nAndOrState == ANDOR_NONE) {
			m_bCondResult = flag;
			return;
		}
		if (m_nAndOrState-- <= ANDS_8)
			m_bCondResult = (m_bCondResult != false) & flag;
		else {
			m_bCondResult = (m_bCondResult != false) | flag;
			if (m_nAndOrState < ORS_1)
				m_nAndOrState = ANDOR_NONE;
		}
	}
};
enum { KEY_LENGTH_IN_SCRIPT = 8 };
// bytes of a saved game: the fixed fields, and the size that is reserved for them (more than used), names ours except
// the first two
enum { SAVE_HEADER_SIZE = 8, SCRIPT_DATA_SIZE = 1720, SCRIPT_SAVE_SIZE = 1740, MAX_COLLECTIVE_INDEX = 0x7FFFFFFE };
enum {
	MAX_NUM_SCRIPTS = 128,
	MAX_NUM_COLLECTIVES = 32,
	MAX_NUM_INTRO_TEXT_LINES = 20,
	MAX_NUM_INTRO_RECTANGLES = 16,
	MAX_NUM_SCRIPT_SRPITES = 16,
	MAX_NUM_SCRIPT_SPHERES = 16,
	MAX_NUM_USED_OBJECTS = 305,
	MAX_NUM_MISSION_SCRIPTS = 150,
	MAX_NUM_BUILDING_SWAPS = 80,
	MAX_NUM_INVISIBILITY_SETTINGS = 52
};
// a corona that a script has switched on, name ours
struct tScriptCorona : public cSListNode<tScriptCorona> { // 0x28
	int32 id;
	float x, y, z;
	float size;
	int32 type, flare;
	uint8 r, g, b; // 0x08 .. 0x24
	static int32 NextId; // 0x3D9C50, name ours
	tScriptCorona(float fx, float fy, float fz)
	{
		id = NextId++;
		x = fx;
		y = fy;
		z = fz;
	}
	~tScriptCorona() {} // delete asks for nil
};
int32 *GetPointerToScriptVariable(CRunningScript *script, uint32 *pIp);
class CTheScripts {
public:
	static uint8 *ScriptSpace; // 0x3CF0F4
	static CRunningScript ScriptsArray[MAX_NUM_SCRIPTS];
	static intro_text_line IntroTextLines[MAX_NUM_INTRO_TEXT_LINES];
	static intro_script_rectangle IntroRectangles[MAX_NUM_INTRO_RECTANGLES];
	static CSprite2d ScriptSprites[MAX_NUM_SCRIPT_SRPITES];
	static script_sphere_struct ScriptSphereArray[MAX_NUM_SCRIPT_SPHERES];
	static tUsedObject UsedObjectArray[MAX_NUM_USED_OBJECTS];
	static int32 MultiScriptArray[MAX_NUM_MISSION_SCRIPTS];
	static tBuildingSwap BuildingSwapArray[MAX_NUM_BUILDING_SWAPS];
	static CEntity *InvisibilitySettingArray[MAX_NUM_INVISIBILITY_SETTINGS];
	static CMissionCleanup MissionCleanUp;
	static CStuckCarCheck StuckCars;
	static CUpsideDownCarCheck UpsideDownCars;
	static CRunningScript *pIdleScripts, *pActiveScripts, *pCurrent;
	static int32 NextProcessId;
	static int32 StoreVehicleIndex; // 0x3D9BF8
	static uint8 StoreVehicleWasRandom, bPlayerHasMetDebbieHarry, RiotIntensity, bPlayerIsInTheStadium, DbgFlag;
	static uint16 *SavedVarIndices; // 0x3CF0F8, name ours
	static int32 NumSavedVars; // 0x3D9C08, name ours
	static uint32 FSDestroyedFlag, OnAMissionFlag, LastMissionPassedTime;
	static int32 LastRandomPedId;
	static uint16 NumberOfUsedObjects;
	// 3d9c4c, 3d9c4e, names ours: the global variables that are cleared when a mission starts
	static int16 FirstMissionVar, NumMissionVars;
	static uint32 MainScriptSize, LargestMissionScriptSize;
	static int32 MissionScriptSize; // 4cd3dc, name ours
	static uint8 bUsingAMultiScriptFile, bAlreadyRunningAMissionScript, FailCurrentMission, UseTextCommands;
	// signed: ReadMultiScriptFileOffsetsFromScript
	static int16 NumberOfMissionScripts, NumberOfExclusiveMissionScripts;
	static uint16 NumberOfIntroTextLinesThisFrame, NumberOfIntroRectanglesThisFrame;
	static uint32 CountdownToMakePlayerUnsafe; // 0x3D9C38
	static cSList<tScriptCorona> mCoronas; // 0x3D9420 (the names tables say 0x3D9424, the first member that is used)

	static int32 GetSaveVarIndex(int32 var);
	static void Shutdown();
	static int32 Init(bool loading);
	static void Process();
	static CRunningScript *StartNewScript(int32 ip);
	static void StartTestScript();
	static bool IsPlayerOnAMission();
	// 255de0, new, names ours: the weapons that the player had are kept in 0x740BB8 ..
	static void StoreWeaponsAfterDeath();
	static void RestoreWeaponsAfterDeath(); // 255e70, .. and given back, see script command 0x51D and others
	static int32 GetNewUniqueScriptSphereIndex(int32 index);
	static int32 GetActualScriptSphereIndex(int32 index, CRunningScript *script);
	static void DrawScriptSpheres();
	static int32 AddScriptSphere(uint32 id, CVector pos, float radius, uint8 type, CRunningScript *script);
	static void RemoveScriptSphere(int32 index, CRunningScript *script);
	static void SwapNearestBuildingModel(
		float x, float y, float z, float radius, int32 mi1, int32 mi2, CRunningScript *script);
	static void AddToBuildingSwapArray(CBuilding *building, int32 old_model, int32 new_model, CRunningScript *script);
	static void AddToInvisibilitySwapArray(CEntity *entity, bool remove, CRunningScript *script);
	static void UndoBuildingSwaps(bool);
	static void UndoEntityInvisibilitySettings();
	static void SaveAllScripts(uint8 *buf, uint32 *size);
	static bool LoadAllScripts(uint8 *buf, uint32 size);
	static void ClearSpaceForMissionEntity(const CVector &pos, CEntity *ent, CRunningScript *script = nil);
	static void HighlightImportantArea(uint32 id, float x1, float y1, float x2, float y2, float z);
	static void HighlightImportantAngledArea(
		uint32 id, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, float z);
	// collectives: collective.h
	static bool AddPedsInAreaToCollective(int32 id, float x, float y, float z, float radius, CRunningScript *script);
	static bool AddPedsInVehicleToCollective(int32 id, int32 vehicle, CRunningScript *script);
	static bool IsPedStopped(CPed *ped, CRunningScript *script = nil);
	static bool IsVehicleStopped(CVehicle *vehicle, CRunningScript *script);
	// name ours: the same test, written out inside the other two checks
	static bool IsVehicleStopped_(CVehicle *vehicle)
	{
		if (vehicle->m_fDistanceTravelled <= CTimer::GetTimeStep() * 0.01f)
			return true;
		return false;
	}
	static void RemoveThisPed(CPed *ped);
	static void CleanUpThisPed(CPed *ped, bool bKeepPath, CRunningScript *script); // name of the second one ours
	static void CleanUpThisVehicle(CVehicle *vehicle);
	static void CleanUpThisObject(CObject *object);
	static void ReadObjectNamesFromScript(CRunningScript *script);
	static void UpdateObjectIndices(CRunningScript *script);
	static void ReadMultiScriptFileOffsetsFromScript();
	static bool IsDebugOn() { return DbgFlag; }
	static int32 Read4BytesFromScript(uint32 *pIp)
	{
		int32 v = ScriptSpace[*pIp] | ScriptSpace[*pIp + 1] << 8 | ScriptSpace[*pIp + 2] << 16 |
			(int8)ScriptSpace[*pIp + 3] << 24;
		*pIp += 4;
		return v;
	}
	static int32 GetSizeOfVariableSpace()
	{
		uint32 tmp = 3;
		return Read4BytesFromScript(&tmp);
	}
	static int32 Read2BytesFromScript(uint32 *pIp)
	{
		int32 v = ScriptSpace[*pIp] | (int8)ScriptSpace[*pIp + 1] << 8;
		*pIp += 2;
		return v;
	}
	// name ours
	static uint32 Read2UBytesFromScript(uint32 *pIp)
	{
		uint32 v = ScriptSpace[*pIp] | ScriptSpace[*pIp + 1] << 8;
		*pIp += 2;
		return v;
	}
	static int8 Read1ByteFromScript(uint32 *pIp)
	{
		int8 v = ScriptSpace[*pIp];
		*pIp += 1;
		return v;
	}
	static int32 Read1UByteFromScript(uint32 *pIp)
	{
		int32 v = ScriptSpace[*pIp];
		*pIp += 1;
		return v;
	} // name ours
	static float ReadFloatFromScript(uint32 *pIp) { return Read2BytesFromScript(pIp) / 16.0f; }
	static uint16 *GetTextByKeyFromScript(uint32 *pIp)
	{
		uint16 *text = TheText.Get((const char *)&ScriptSpace[*pIp]);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		return text;
	}
	static void ReadTextLabelFromScript(uint32 *pIp, char *buf)
	{
		strncpy(buf, (const char *)&ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
	}
	struct sStoredWeapons {
		int32 aTypes[10];
		int32 aAmmo[10];
		int32 nCount;
	};
	static sStoredWeapons StoredWeapons; // 0x740BB8, the weapons that the player had when he died; names ours
	static int32 NumberOfWeaponsToReturn; // name ours
	static int32 aIslands[2]; // 0x4CD330, name ours: set by command 3FE and cleared, nobody reads them any more
};

inline char *
CRunningScript::GetTextParam()
{
	int32 offset;
	CollectParameters(&m_nIp, 1, &offset);
	if (offset == 0)
		return nil;
	return (char *)&CTheScripts::ScriptSpace[offset];
}

inline uint16 *
CRunningScript::GetTextByKeyFromScript()
{
	return TheText.Get(GetTextParam());
}

// name ours: a player is given by the number of the ped in VCS
inline CPlayerInfo *
GetPlayerInfo(int32 player)
{
	return ((CPlayerPed *)CPools::GetPedPool()->GetAt(player))->GetPlayerInfoForThisPlayerPed();
}
inline int32
FloatAsInt(float value)
{
	union {
		float f;
		int32 i;
	} u;
	u.f = value;
	return u.i;
} // name ours
#define SET_FLOAT_PARAM(n, value) ScriptParams[n] = FloatAsInt(value)
#define GET_FLOAT_PARAM(i) (*(float *)&ScriptParams[i])
#define GET_VECTOR_PARAM(i) CVector(GET_FLOAT_PARAM(i), GET_FLOAT_PARAM((i) + 1), GET_FLOAT_PARAM((i) + 2))
// three statements: do{ }while(0) gives other code
#define SET_VECTOR_PARAM(i, v) \
	ScriptParams[i] = *(int32 *)&(v).x; \
	ScriptParams[(i) + 1] = *(int32 *)&(v).y; \
	ScriptParams[(i) + 2] = *(int32 *)&(v).z
// a macro or the plain text in the original: an inline function gives other code
#define READ_TEXT_LABEL(buf) strncpy(buf, (const char *)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT)
#define MAP_Z_NONE (-100.0f) // name ours: the script gives no height, take the ground
#define MAP_Z_LOW_LIMIT (-250.0f)
inline void
MakeLowerCase(char *str) // name ours; the loop stands in every command that reads a file name
{
	for (uint8 i = 0; i < KEY_LENGTH_IN_SCRIPT; i++) {
		if (str[i] >= 'A' && str[i] <= 'Z')
			str[i] += 'a' - 'A';
	}
}
extern int32 gScriptsFile; // 3cf0f0
extern bool gPlayerWasted; // 0x487424, name ours, read at 0x3B5160
extern int32 gUnk487414;
extern const tScriptCommand ScriptCommands[]; // ScriptTable.cpp
