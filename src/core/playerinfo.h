// CPlayerInfo. Offsets from CPlayerInfo::Clear; as in LCS, only the two package counters are gone and 0x164 is new
#pragma once
#include "ped.h"
#include "collision.h"
class CCivilianPed;
enum eWastedBustedState { WBSTATE_PLAYING, WBSTATE_WASTED, WBSTATE_BUSTED, WBSTATE_FAILED_CRITICAL_MISSION };
class CPlayerInfo {
public: // size 0x190
	CPlayerPed *m_pPed;  // 0x00 ok
	CVehicle *m_pRemoteVehicle; // 0x04 ok
	CColModel m_ColModel;  // 0x10 ok
	CVehicle *m_pVehicleEx;  // 0x70 ok
	char m_aPlayerName[70];  // 0x74 ok
	int32 m_nMoney;   // 0xBC ok
	int32 m_nVisibleMoney;  // 0xC0 ok
	uint32 m_nLastBumpPlayerCarTimer; // 0xC4 ok
	uint32 m_nUnusedTaxiTimer; // 0xC8 ok
	uint8 m_bUnusedTaxiThing; // 0xCC ok
	uint32 m_nNextSexFrequencyUpdateTime; // 0xD0 ok
	uint32 m_nNextSexMoneyUpdateTime; // 0xD4 ok
	uint32 m_nSexFrequency;  // 0xD8 ok, unsigned (CCivilianPed::ProcessControl)
	CCivilianPed *m_pHooker; // 0xDC ok
	uint8 m_WBState;   // 0xE0 ok
	uint32 m_nWBTime;  // 0xE4 ok
	bool m_bInRemoteMode;  // 0xE8 ok
	bool m_bBlowUpRemoteCar, m_bFadeAfterRemoteCar; // 0xEC
	uint32 m_nTimeLostRemoteCar; // 0xF4 ok
	uint32 m_nTimeLastHealthLoss; // 0xF8 ok
	uint32 m_nTimeLastArmourLoss; // 0xFC ok
	uint32 m_nTimeTankShotGun; // 0x100 ok
	uint32 m_nUpsideDownCounter; // 0x104 ok
	int32 unk_108;
	uint32 m_nTimeCarSpentOnTwoWheels; // 0x10C ok
	float m_nDistanceCarTravelledOnTwoWheels;
	uint32 m_nTimeNotFullyOnGround;
	uint32 m_nTimeSpentOnWheelie;
	float m_nDistanceTravelledOnWheelie;
	uint32 m_nTimeSpentOnStoppie;
	float m_nDistanceTravelledOnStoppie;
	uint32 m_nCancelWheelStuntTimer; // 0x128 ok
	uint32 m_nLastTimeCarSpentOnTwoWheels;
	float m_nLastDistanceCarTravelledOnTwoWheels;
	uint32 m_nLastTimeSpentOnWheelie;
	float m_nLastDistanceTravelledOnWheelie;
	uint32 m_nLastTimeSpentOnStoppie;
	float m_nLastDistanceTravelledOnStoppie; // 0x140 ok
	uint16 m_nTrafficMultiplier; // 0x144 ok
	float m_fRoadDensity;  // 0x148 ok
	uint32 m_nPreviousTimeRewardedForExplosion; // 0x14C ok
	uint32 m_nExplosionsSinceLastReward; // 0x150 ok
	int32 m_nHavocLevel;  // 0x154 ok
	float m_fMediaAttention; // 0x158 ok
	uint8 m_nCarTransferTimer; // 0x15C ok, name ours: frames in which leaving and entering a car is forced
	int32 m_nMultiplayerMissionCash; // 0x160, name of the Lua function that sets it
	int32 m_bInfiniteOxygen; // 0x164 ok, new, 0 in Clear
	bool4 m_bInfiniteSprint;  // 0x168 ok (CPlayerPed::UseSprintEnergy)
	bool4 m_bFastReload;  // 0x16C ok
	bool4 m_bFireproof;  // 0x170 ok
	uint8 m_nMaxHealth;  // 0x174 ok
	uint8 m_nMaxArmour;  // 0x175 ok
	bool4 m_bGetOutOfJailFree; // 0x178 ok
	bool4 m_bGetOutOfHospitalFree; // 0x17C ok
	bool4 m_bDriveByAllowed;  // 0x180 ok
	uint8 m_nBustedAudioStatus; // 0x184 ok
	uint16 m_nCurrentBustedAudio; // 0x186 ok
	CPlayerPed *GetPed() const { return m_pPed; }
	void MakePlayerSafe(bool);
	CVector GetPos();
	CVector GetSpeed();
	void Process();
	void KillPlayer();
	void ArrestPlayer();
	bool IsPlayerInRemoteMode();
	void PlayerFailedCriticalMission();
	void Clear();
	void BlowUpRCBuggy(bool);
	void CancelPlayerEnteringCars(CVehicle *);
	void LoadPlayerInfo(uint8 *, uint32);
	void SavePlayerInfo(uint8 *, uint32 *); // 0x249080
	bool IsRestartingAfterDeath();
	bool IsRestartingAfterArrest();
	void EvaluateCarPosition(CEntity *, CPed *, float, float *, CVehicle **);
	// the last parameter is new
	void FindClosestCarSectorList(
		CPtrList &, CPed *, float, float, float, float, float *, CVehicle **, bool checkLineOfSight);
	void StealNetVehicle(class CNetVehicle *veh); // 0x248D48, new, name ours
};
