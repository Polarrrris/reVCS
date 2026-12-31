// CWorld, sectors, CPlayerInfo
#pragma once
#include "ped.h"
#include "vehicle.h"
#include "playerinfo.h"
enum {
	ENTITYLIST_BUILDINGS,
	ENTITYLIST_BUILDINGS_OVERLAP,
	ENTITYLIST_TYPE_7, // name ours, ENTITYLIST_2 of LCS (CPhysical::Add)
	ENTITYLIST_OBJECTS,
	ENTITYLIST_OBJECTS_OVERLAP,
	ENTITYLIST_TYPE_5,
	ENTITYLIST_TYPE_5_OVERLAP, // 0x14, new, for ENTITY_TYPE_5
	ENTITYLIST_VEHICLES,
	ENTITYLIST_VEHICLES_OVERLAP, // 0x1C
	ENTITYLIST_PEDS,
	ENTITYLIST_PEDS_OVERLAP, // 0x24
	ENTITYLIST_11, // 0x2C, new: entities that count as buildings only while CWorld::Process deals with one other entity
	ENTITYLIST_DUMMIES,
	ENTITYLIST_DUMMIES_OVERLAP, // 0x30
	NUMSECTORENTITYLISTS
};
class CSector {
public:
	CPtrList m_lists[NUMSECTORENTITYLISTS];
	void ShowHiddenEntity(); // 0x2AC0D8, name ours: first node of ENTITYLIST_11 to ENTITYLIST_BUILDINGS
	void HideEntityAgain(); // 0x2AC080, name ours: and back
}; // size 0x38 ok (stride in 0x472698; lists: CEntity::Add, CPhysical::Add, CWorld::ClearScanCodes)
// 80 m sectors, 50 x 50 ok; the world starts at -2400 in x and at -2000 in y (CEntity::Add). Macros: the compiler
// folded the constants into those of the argument The index is always limited to the world in VCS, also where the
// callers limit it again.
#define GetSectorIndexX(f) Max(0, Min(NUMSECTORS_X - 1, (int)((f) / 80.0f + 30.0f)))
#define GetSectorIndexY(f) Max(0, Min(NUMSECTORS_Y - 1, (int)((f) / 80.0f + 25.0f)))
#define NUMSECTORS_X 50
#define NUMSECTORS_Y 50
enum { NUMSECTORS = 50 * 50, NUMPLAYERS = 1, MAX_SIRENS = 20 };
class CWorld {
public:
	static CPtrList *ms_bigBuildingsList; // one list per level, allocated
	static CPtrList ms_listMovingEntityPtrs;
	static CSector *ms_aSectors;
	static uint16 ms_nCurrentScanCode;
	static uint8 PlayerInFocus;
	static CPlayerInfo Players[];
	static CEntity *pIgnoreEntity;
	static uint8 bDoingCarCollisions, bNoMoreCollisionTorque, bForceProcessControl, bIncludeCarTyres, bIncludeDeadPeds,
		bIncludeBikers, bProcessCutsceneOnly, bSecondShift;
	// 0x4CD2D8, new, cleared by Initialise
	static CEntity *pIgnoredFightOpponent;
	static uint8 bBuildingsBlockSniperBullets;
	static CColPoint m_aTempColPts[]; // 0x408FD0
	static int32 ms_nNumSirens; // name ours

	static CPtrList &GetBigBuildingList(int32 level) { return ms_bigBuildingsList[level]; }
	static CPtrList &GetMovingEntityList() { return ms_listMovingEntityPtrs; }
	// inline, but called out of line everywhere (0x472698): defined at the end of World.cpp
	static CSector *GetSector(int32 x, int32 y);
	// names ours (one function for both axes in LCS)
	static float SectorX(float f) { return f * (1.0f / 80.0f) + 30.0f; }
	static float SectorY(float f) { return f * (1.0f / 80.0f) + 25.0f; }
	static float GetWorldX(int32 x) { return (x - 30) * 80.0f; }
	static int32 SectorIndexX(float f) { return Max(0, Min(NUMSECTORS_X - 1, (int)SectorX(f))); }
	static int32 SectorIndexY(float f) { return Max(0, Min(NUMSECTORS_Y - 1, (int)SectorY(f))); }
	static int32 SectorIndexMidX(float a, float b)
	{
		return Max(0, Min(NUMSECTORS_X - 1, (int)((a + b) * (0.5f / 80.0f) + 30.0f)));
	}
	static int32 SectorIndexMidY(float a, float b)
	{
		return Max(0, Min(NUMSECTORS_Y - 1, (int)((a + b) * (0.5f / 80.0f) + 25.0f)));
	}
	static uint16 GetCurrentScanCode() { return ms_nCurrentScanCode; }
	static void AdvanceCurrentScanCode()
	{
		uint16 &code = ms_nCurrentScanCode;
		if (code < 65535)
			code++;
		else {
			ClearScanCodes();
			code = 1;
		}
	}

	static void Initialise();
	static void ClearForRestart();
	static void Add(CEntity *ent);
	// 1, 2 (move only, MakeSureSlotInObjectPoolIsEmpty) or 0; new parameter in VCS, name ours
	static void Remove(CEntity *ent, int32 mode = 1);
	static bool GetIsLineOfSightClear(const CVector &point1, const CVector &point2, bool checkBuildings,
		bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough,
		bool ignoreSomeObjects = false, bool ignoreFallenLights = false);
	static bool ProcessLineOfSight(const CVector &point1, const CVector &point2, CColPoint &point, CEntity *&entity,
		bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
		bool ignoreSeeThrough, bool ignoreSomeObjects = false, bool ignoreShootThrough = false, bool unk = false);
	static bool ProcessLineOfSightSector(CSector &sector, const CColLine &line, CColPoint &point, float &dist,
		CEntity *&entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
		bool ignoreSeeThrough, bool ignoreSomeObjects = false, bool ignoreShootThrough = false, bool unk = false);
	static bool ProcessLineOfSightSectorList(CPtrList &list, const CColLine &line, CColPoint &point, float &dist,
		CEntity *&entity, bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreShootThrough);
	static bool ProcessVerticalLine(const CVector &point1, float z2, CColPoint &point, CEntity *&entity,
		bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
		bool ignoreSeeThrough, CStoredCollPoly *poly, bool ignoreFallenLights = false);
	static bool ProcessVerticalLineSector(CSector &sector, const CColLine &line, CColPoint &point, CEntity *&entity,
		bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
		bool ignoreSeeThrough, CStoredCollPoly *poly, bool ignoreFallenLights);
	static bool ProcessVerticalLineSectorList(CPtrList &list, const CColLine &line, CColPoint &point, float &dist,
		CEntity *&entity, bool ignoreSeeThrough, CStoredCollPoly *poly, bool ignoreFallenLights);
	static void TriggerExplosion(const CVector &position, float radius, float power, CEntity *creator,
		bool processVehicleBombTimer, bool unk, eWeaponType weaponType = WEAPONTYPE_EXPLOSION);
	static void TriggerExplosionSectorList(CPtrList &list, const CVector &position, float radius, float power,
		CEntity *creator, bool processVehicleBombTimer, bool unk, eWeaponType weaponType);
	static void Process();
	static CVehicle *GetClosestSirenVehicle(int32 i);
	static void MakeSirenList();
	static void ClearScanCodes();
	static bool GetIsLineOfSightSectorClear(CSector &sector, const CColLine &line, bool checkBuildings,
		bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough,
		bool ignoreSomeObjects, bool ignoreFallenLights);
	static bool GetIsLineOfSightSectorListClear(
		CPtrList &list, const CColLine &line, bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreFallenLights);
	// sixth bool in the symbol table and in the call in CCam::GetLookFromLampPostPos
	static void FindObjectsInRange(const CVector &centre, float radius, bool ignoreZ, int16 *numObjects,
		int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
		bool checkDummies, bool unk = false);
	static void FindObjectsInRangeSectorList(CPtrList &list, const CVector &centre, float radius, bool ignoreZ,
		int16 *numObjects, int16 lastObject, CEntity **objects);
	// 0x194D00, new, name ours: for ENTITYLIST_TYPE_7
	static void FindBodiesInRangeSectorList(CPtrList &list, const CVector &centre, float radius, bool ignoreZ,
		int16 *numObjects, int16 lastObject, CEntity **objects, bool checkVehicles, bool checkPeds, bool checkObjects);
	static void FindObjectsOfTypeInRange(uint32 modelId, const CVector &position, float radius, bool check2DOnly,
		int16 *numObjects, int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds,
		bool checkObjects, bool checkDummies);
	static void FindObjectsOfTypeInRangeSectorList(uint32 modelId, CPtrList &list, const CVector &position,
		float radius, bool check2DOnly, int16 *numObjects, int16 lastObject, CEntity **objects);
	static void FindObjectsKindaColliding(const CVector &position, float radius, bool check2DOnly, int16 *numObjects,
		int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
		bool checkDummies);
	static void FindObjectsKindaCollidingSectorList(CPtrList &list, const CVector &position, float radius,
		bool check2DOnly, int16 *numObjects, int16 lastObject, CEntity **objects);
	static void FindObjectsIntersectingCube(const CVector &start, const CVector &end, int16 *numObjects,
		int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
		bool checkDummies);
	static void FindObjectsIntersectingCubeSectorList(CPtrList &list, const CVector &start, const CVector &end,
		int16 *numObjects, int16 lastObject, CEntity **objects);
	static void FindObjectsIntersectingAngledCollisionBox(const CBox &box, const CMatrix &matrix,
		const CVector &position, float startX, float startY, float endX, float endY, int16 *numObjects,
		int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
		bool checkDummies);
	static void FindObjectsIntersectingAngledCollisionBoxSectorList(CPtrList &list, const CBox &box,
		const CMatrix &matrix, const CVector &position, int16 *numObjects, int16 lastObject, CEntity **objects);
	static void FindMissionEntitiesIntersectingCube(const CVector &start, const CVector &end, int16 *numObjects,
		int16 lastObject, CEntity **objects, bool checkVehicles, bool checkPeds, bool checkObjects);
	static void FindMissionEntitiesIntersectingCubeSectorList(CPtrList &list, const CVector &start, const CVector &end,
		int16 *numObjects, int16 lastObject, CEntity **objects, bool isVehicleList, bool isPedList, bool isObjectList);
	static float FindGroundZForCoord(float x, float y);
	static float FindGroundZFor3DCoord(float x, float y, float z, bool *found);
	static float FindRoofZFor3DCoord(float x, float y, float z, bool *found);
	static void RemoveReferencesToDeletedObject(CEntity *deletedObject);
	static void SetPedsOnFire(float x, float y, float z, float radius, CEntity *reason);
	static void SetPedsChoking(float x, float y, float z, float radius, CEntity *reason);
	static void SetCarsOnFire(float x, float y, float z, float radius, CEntity *reason);
	static void CheckObjectsEffectedByFire(float x, float y, float z, float radius, CEntity *reason);
	static void RemoveFallenPeds();
	static void RemoveFallenCars();
	static void UseDetonator(CEntity *entity);
	static CEntity *TestSphereAgainstWorld(CVector centre, float radius, CEntity *entityToIgnore, bool checkBuildings,
		bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSomeObjects,
		bool unk = false, bool ignoreFallenLights = false);
	static CEntity *TestSphereAgainstSectorList(CPtrList &list, CVector spherePos, float radius,
		CEntity *entityToIgnore, bool ignoreSomeObjects, bool ignoreFallenLights);
	static void RemoveEntityInsteadOfProcessingIt(CEntity *ent);
	static void ClearExcitingStuffFromArea(const CVector &pos, float radius, uint8 removeProjectilesAndTidyUpShadows);
	static void ClearCarsFromArea(float x1, float y1, float z1, float x2, float y2, float z2);
	static void ClearPedsFromArea(float x1, float y1, float z1, float x2, float y2, float z2);
	static void SetAllCarsCanBeDamaged(bool toggle);
	static void ExtinguishAllCarFiresInArea(CVector point, float range);
	static void CallOffChaseForArea(float x1, float y1, float x2, float y2);
	static void CallOffChaseForAreaSectorListVehicles(
		CPtrList &list, float x1, float y1, float x2, float y2, float startX, float startY, float endX, float endY);
	static void CallOffChaseForAreaSectorListPeds(
		CPtrList &list, float x1, float y1, float x2, float y2, float startX, float startY, float endX, float endY);
	static bool IsWanderPathClear(const CVector &point1, const CVector &point2, float distance, int32 maxSteps);
	static void StopAllLawEnforcersInTheirTracks();
	static bool CameraToIgnoreThisObject(CEntity *ent);
};
CEntity *FindPlayerEntity();
extern CColPoint gaTempSphereColPoints[]; // 0x4097D0
const CVector &FindPlayerCentreOfWorld_NoSniperShift();
const CVector &FindPlayerCentreOfWorld(int32 player);
inline CPlayerInfo *
FindPlayerInfo()
{
	return &CWorld::Players[CWorld::PlayerInFocus];
} // name ours
// name ours; the world is 4000 units wide, its middle is at x = -400
inline bool
IsInWorld(float x, float y)
{
	return x > -2400.0f && x < 1600.0f && y > -2000.0f && y < 2000.0f;
}
bool unk_199b68(CPed *ped); // a ped of a mission with one of certain models
bool unk_199bb8(); // 0x199BB8: TheCamera.m_WideScreenOn, a function without this
