// Garages: resprays, bomb shops, hideouts, crusher, collection garages
#pragma once
#include "types.h"
#include "vector.h"
#include "rgba.h"
#include "rsl.h"
#include "rgba.h"
class CObject;
class CPtrList;
class CEntity;
class CVehicle;
class CPed;
class CAutomobile;

enum {
	NUM_GARAGES = 32,
	NUM_GARAGE_STORED_CARS = 4,
	TOTAL_HIDEOUT_GARAGES = 12,
	TOTAL_COLLECTCARS_GARAGES = 4,
	TOTAL_COLLECTCARS_CARS = 16
};
enum eGarageState {
	GS_FULLYCLOSED,
	GS_OPENED,
	GS_CLOSING,
	GS_OPENING,
	GS_OPENEDCONTAINSCAR,
	GS_CLOSEDCONTAINSCAR,
	GS_AFTERDROPOFF,
	GS_ABOUTTOCRUSH  // new in LCS, name ours: the crusher waits 3 seconds with the car inside
};
enum eGarageType {
	GARAGE_NONE,
	GARAGE_MISSION,
	GARAGE_BOMBSHOP1,
	GARAGE_BOMBSHOP2,
	GARAGE_BOMBSHOP3,
	GARAGE_RESPRAY,
	GARAGE_COLLECTCARS_1,
	GARAGE_COLLECTCARS_2,
	GARAGE_COLLECTCARS_3,
	GARAGE_FORCARTOCOMEOUTOF,
	GARAGE_60SECONDS,
	GARAGE_CRUSHER,
	GARAGE_MISSION_KEEPCAR,
	GARAGE_FOR_SCRIPT_TO_OPEN,
	GARAGE_HIDEOUT_ONE,
	GARAGE_HIDEOUT_TWO,
	GARAGE_HIDEOUT_THREE,
	GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE,
	GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR,
	GARAGE_MISSION_KEEPCAR_REMAINCLOSED,
	GARAGE_COLLECTCARS_4,
	GARAGE_FOR_SCRIPT_TO_OPEN_FOR_CAR,
	GARAGE_HIDEOUT_FOUR,
	GARAGE_HIDEOUT_FIVE,
	GARAGE_HIDEOUT_SIX,
	GARAGE_HIDEOUT_SEVEN,
	GARAGE_HIDEOUT_EIGHT,
	GARAGE_HIDEOUT_NINE,
	GARAGE_HIDEOUT_TEN,
	GARAGE_HIDEOUT_ELEVEN,
	GARAGE_HIDEOUT_TWELVE
};

class CStoredCar {
public:
	enum {
		FLAG_BULLETPROOF = 0x1,
		FLAG_FIREPROOF = 0x2,
		FLAG_EXPLOSIONPROOF = 0x4,
		FLAG_COLLISIONPROOF = 0x8,
		FLAG_MELEEPROOF = 0x10,
		FLAG_TYRESDONTBURST = 0x20,
		FLAG_TAKELESSDAMAGE = 0x40,
		FLAG_HEAVY = 0x80,
		FLAG_FIXEDCOLOUR = 0x100,
		FLAG_NOTDAMAGEDUPSIDEDOWN = 0x200,
		FLAG_BOMB = 0x1C00, // the type of the bomb
		FLAG_IS_REWARD = 0x8000
	};
	int32 m_nModelIndex; // 0x0
	float m_fPosX, m_fPosY, m_fPosZ; // 0x4, single numbers: a car is copied with one float load and store each
	float m_fAngleX, m_fAngleY, m_fAngleZ; // 0x10
	float m_fTraction; // 0x1C
	uint32 m_nFlags; // 0x20
	CRGBA m_nPrimaryColor; // 0x24 ok, a number in LCS
	CRGBA m_nSecondaryColor; // 0x28 ok
	uint8 m_nRadioStation; // 0x2C ok
	int8 m_nVariationA; // 0x2D ok
	int8 m_nVariationB; // 0x2E ok
	void Init() { m_nModelIndex = 0; }
	bool HasCar() { return m_nModelIndex != 0; }
	void StoreCar(CVehicle *pVehicle);
	CVehicle *RestoreCar();
}; // size 0x30 ok

class CGarage {
public:
	CEntity *m_pDoor1; // 0x0 ok
	CEntity *m_pDoor2; // 0x4 ok
	CEntity *m_pDelivered; // 0x8 ok, new, name ours (type GARAGE_60SECONDS)
	struct tCarrier {
		uint8 unk_0[0x80];
		CEntity *m_pCarried;
	} *m_pCarrier; // 0xC, new, names ours: what brings it
	float m_fInfX;  // 0x10 ok
	float m_fSupX;  // 0x14 ok
	float m_fInfY;  // 0x18 ok
	float m_fSupY;  // 0x1C ok
	float m_fDoor1X, m_fDoor1Y; // 0x20 ok
	float m_fDoor2X, m_fDoor2Y; // 0x28 ok
	RslV3 m_vecCorner1; // 0x30 ok
	uint8 m_nMaxStoredCars; // 0x3C ok
	uint8 m_eGarageType; // 0x3D ok
	uint8 m_eGarageState; // 0x3E ok
	bool4 m_bClosingWithoutTargetCar; // 0x40 ok
	bool4 m_bDeactivated; // 0x44 ok
	bool4 m_bResprayHappened; // 0x48 ok
	int32 m_nTargetModelIndex; // 0x4C ok
	uint8 m_bDoor1PoolIndex; // 0x50 ok
	uint8 m_bDoor2PoolIndex; // 0x51 ok
	bool4 m_bDoor1IsDummy; // 0x54 ok
	bool4 m_bDoor2IsDummy; // 0x58 ok
	bool4 m_bRecreateDoorOnNextRefresh; // 0x5C ok
	bool4 m_bRotatedDoor; // 0x60 ok
	bool4 m_bCameraFollowsPlayer; // 0x64 ok
	RslV2 m_vDir1; // 0x68 ok
	RslV2 m_vDir2; // 0x70 ok
	float m_fSupZ;  // 0x78 ok
	uint8 unk_7C[4];
	RslV4 m_vecPos; // 0x80 ok, new, name ours: only set for the garage that is built at a given place (0x25BD10)
	float m_fDir1Len; // 0x90 ok
	float m_fDir2Len; // 0x94 ok
	uint32 m_nTimeCarEntered; // 0x98, crusher only, name ours
	float m_fDoorPos; // 0x9C ok
	float m_fDoorHeight; // 0xA0 ok
	float m_fDoor1Z; // 0xA4 ok
	float m_fDoor2Z; // 0xA8 ok
	uint32 m_nTimeToStartAction; // 0xAC ok
	uint8 m_bCollectedCarsState; // 0xB0 ok
	CVehicle *m_pTarget; // 0xB4 ok
	uint8 m_bDoorsInitialised; // 0xB8 ok, name ours
	bool4 m_bDeliveryDone; // 0xBC ok, cleared by CGarages::AddOne
	bool4 m_bLocked;  // 0xC0 ok
	uint8 m_nCarrierPlayer; // 0xC4 ok, new
	bool4 unk_C8;  // 0xC8 ok, cleared by CGarages::AddOne
	uint8 unk_CC[4];

	CGarage(); // 0x41E658
	float GetGarageCenterX() { return (m_fInfX + m_fSupX) / 2.0f; }
	float GetGarageCenterY() { return (m_fInfY + m_fSupY) / 2.0f; }

	void Update();
	void UpdateRespray(); // Update of LCS is divided into one function for each type of garage in VCS; names ours
	void UpdateBombShop();
	void UpdateMission();
	void UpdateCollectCars();
	void UpdateForCarToComeOutOf();
	void Update60Seconds();
	void UpdateCrusher();
	void UpdateMissionKeepCar();
	void UpdateForScriptToOpen();
	void UpdateForScriptToOpenAndClose();
	void UpdateHideOut();
	void UpdateKeepsOpeningForSpecificCar();
	void UpdateForScriptToOpenForCar();
	bool IsStaticPlayerCarEntirelyInside();
	bool IsEntityEntirelyInside3D(CEntity *pEntity, float fMargin);
	bool IsEntityEntirelyOutside(CEntity *pEntity, float fMargin);
	bool IsGarageEmpty();
	bool IsPlayerOutsideGarage();
	bool IsEntityTouching3D(CEntity *pEntity);
	bool EntityHasASphereWayOutsideGarage(CEntity *pEntity, float fMargin);
	bool IsAnyOtherCarTouchingGarage(CVehicle *pException);
	void ThrowCarsNearDoorOutOfGarage(CVehicle *pException);
	bool IsAnyOtherPedTouchingGarage(CPed *pException);
	bool IsAnyCarBlockingDoor();
	int32 CountCarsWithCenterPointWithinGarage(CEntity *pException);
	void RemoveCarsBlockingDoorNotInside();
	void UpdateDoorsHeight();
	void BuildRotatedDoorMatrix(CEntity *pDoor, float fPosition);
	void UpdateCrusherAngle();
	void RefreshDoorPointers(bool bCreate);
	bool HasCraigCollectedThisCar(int32 mi);
	bool MarkThisCarAsCollectedForCraig(int32 mi);
	void OpenThisGarage();
	void CloseThisGarage();
	float CalcDistToGarageRectangleSquared(float X, float Y);
	float CalcSmallestDistToGarageDoorSquared(float X, float Y);
	void FindDoorsEntities();
	void FindDoorsEntitiesSectorList(CPtrList &list, bool dummy);
	void StoreAndRemoveCarsForThisHideOut(CStoredCar *aCars, int32 nMax);
	bool RestoreCarsForThisHideOut(CStoredCar *aCars);
	void TidyUpGarage();
	void TidyUpGarageClose();
	void PlayerArrestedOrDied();
	void CenterCarInGarage(CVehicle *pVehicle);
	bool IsPointInsideGarage(CVector pos);
	bool IsPointInsideGarage(CVector pos, float fMargin);
	int32 FindMaxNumStoredCarsForGarage();
}; // size 0xD0 ok

class CGarages {
public:
	static int32 CrushedCarId; // 0x3D9D30
	static uint8 CrushedCarReward; // 0x3D9D34, name ours: the money for a crushed car is multiplied by it, always 1
	static uint32 NumGarages; // 0x3D9D38
	static uint32 MessageEndTime; // 0x3D9D3C
	static uint32 MessageStartTime; // 0x3D9D40
	static bool PlayerInGarage; // 0x3D9D44
	static bool BombsAreFree; // 0x3D9D48
	static int32 CarsCollected; // 0x3D9D4C
	static int32 BankVansCollected; // 0x3D9D50
	static int32 PoliceCarsCollected; // 0x3D9D54
	static uint32 LastTimeHelpMessage; // 0x3D9D58
	static bool bCamShouldBeOutside; // 0x3D9D5C
	static bool RespraysAreFree; // 0x3D9D60
	static int32 MessageNumberInString2; // 0x3D9D64
	static char MessageIDString[8]; // 0x3D9D68
	static int32 MessageNumberInString; // 0x3D9D70
	static int32 CarTypesCollected[TOTAL_COLLECTCARS_GARAGES]; // 0x661990
	static CStoredCar aCarsInSafeHouse[TOTAL_HIDEOUT_GARAGES][NUM_GARAGE_STORED_CARS]; // 0x6619A0
	static CGarage aGarages[NUM_GARAGES]; // 0x40A870

	static void Init();
	static void Shutdown();
	static void Update();
	static int16 AddOne(
		float X1, float Y1, float Z1, float X2, float Y2, float X3, float Y3, float Z2, uint8 type, uint32 targetId);
	static int16 CreateGarageAt(const CVector &pos, float fAngle); // new, names of these three ours
	static void SetCarrierForThisGarage(uint8 a, int16 garage, CGarage::tCarrier *pCarrier);
	static bool IsDeliveryDone(int16 garage);
	static uint8 InitDoorGubbins(uint32 garage, uint8 type);
	static void SetupAnyGaragesForThisIsland();
	static void ChangeGarageType(int16 garage, uint8 type, uint32 mi);
	static void LockGarage(int16 garage, bool bLock);
	static void PrintMessages();
	static bool IsCarSprayable(CAutomobile *pVehicle);
	static void TriggerMessage(const char *text, int16 num1, uint16 time, int16 num2);
	static void SetTargetCarForMissionGarage(int16 garage, CAutomobile *pVehicle);
	static bool HasCarBeenDroppedOffYet(int16 garage);
	static bool HasImportExportGarageCollectedThisCar(int16 garage, int32 car);
	static bool IsGarageOpen(int16 garage);
	static bool IsGarageClosed(int16 garage);
	static bool HasResprayHappened(int16 garage);
	static void SetGarageDoorToRotate(int16 garage);
	static void SetLeaveCameraForThisGarage(int16 garage);
	static bool IsThisCarWithinGarageArea(int16 garage, CEntity *pCar);
	static bool HasCarBeenCrushed(int32 handle);
	static bool IsPointInAGarageCameraZone(CVector point);
	static bool CameraShouldBeOutside();
	static void GivePlayerDetonator();
	static float FindDoorHeightForMI(uint32 mi);
	static void PlayerArrestedOrDied();
	static void CloseHideOutGaragesBeforeSave();
	static int32 CountCarsInHideoutGarage(uint8 type);
	static bool IsPointWithinHideOutGarage(CVector &point);
	static bool IsPointWithinAnyGarage(CVector &point);
	static void SetAllDoorsBackToOriginalHeight();
	static int32 FindSafeHouseIndexForGarageType(int32 type);
	static void Save(uint8 *buf, uint32 *size);
	static void Load(uint8 *buf, uint32 size);
	static bool IsModelIndexADoor(uint32 id);

	static void SetFreeBombs(bool bValue) { BombsAreFree = bValue; }
	static void SetFreeResprays(bool bValue) { RespraysAreFree = bValue; }
	static void ActivateGarage(int16 garage)
	{
		aGarages[garage].m_bDeactivated = false;
		if (aGarages[garage].m_eGarageType == GARAGE_FORCARTOCOMEOUTOF &&
			aGarages[garage].m_eGarageState == GS_FULLYCLOSED)
			aGarages[garage].m_eGarageState = GS_OPENING;
	}
	static void DeActivateGarage(int16 garage) { aGarages[garage].m_bDeactivated = true; }
};
