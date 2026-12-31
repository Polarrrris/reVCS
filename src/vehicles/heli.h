// CHeli. In VCS made from CAutomobile, so that helicopters can be flown. Offsets from the constructor (0x2E62E8) and
// ProcessControl (0x2E64B8)
#pragma once
#include "vehicle.h"
class CObject;
enum { HELI_RANDOM0, HELI_RANDOM1, HELI_SCRIPT, HELI_CATALINA, NUM_HELIS };
enum { HELI_TYPE_RANDOM, HELI_TYPE_SCRIPT, HELI_TYPE_CATALINA };
enum { HELI_STATUS_HOVER, HELI_STATUS_CHASE_PLAYER, HELI_STATUS_FLY_AWAY, HELI_STATUS_SHOT_DOWN, HELI_STATUS_HOVER2 };
// A search light in the sky, name ours as those of its members; the last three vectors are never read
struct CHeliSearchLight { // 0x60 ok
	CVector m_pos;   // 0x00
	CVector m_target;  // 0x10
	float m_fRadius;  // 0x20
	float m_fIntensity;  // 0x24
	uint32 m_nId;   // 0x28
	uint8 unk_2C, unk_2D;
	float unk_30[3][4]; // no constructor runs for it
};
enum { NUM_HELI_SEARCHLIGHTS = 4 };
class CHeli : public CAutomobile {
public: // vtable 0x490968; size at least 0x8B4, the pool element is 0x8C0
	uint8 unk_820;   // 3 after a rocket has hit it, no other use found
	uint32 unk_821_0 : 1;  // bits 8 and 9 of the word at 0x820 are cleared in the constructor
	uint32 bSearchLightOnTarget : 1; // name ours: the light follows the target of AutoPilot (mission 29)
	uint8 m_heliType;  // 0x822 compared in TestBulletCollision
	float m_fYawInput;  // 0x824, 0x828, 0x82C, 0x830: the control inputs, names ours
	float m_fPitchInput;
	float m_fRollInput;
	float m_fThrottleInput;
	float unk_834;
	float m_fRotorAngle;  // 0x838, name ours
	float m_fRearRotorAngle; // 0x83C, name ours
	float m_fTargetHeight;  // 0x840 to 0x848: 10.0 in the constructor; heights over ground and target
	float m_fFlyHeight;  // 0x844
	float m_fMinHeightAboveGround; // 0x848
	float m_fCreationHeading; // 0x84C, heading at its creation (CAirplane::DoPlaneGenerationAndRemoval)
	uint8 m_bObstacleAhead;  // 0x850
	uint8 m_numSwat;  // 0x851 ok
	uint8 m_aSwatState[4];  // 0x852 ok
	float m_aSearchLightHistoryX[6]; // 0x858 ok
	float m_aSearchLightHistoryY[6]; // 0x870 ok
	uint32 m_nSearchLightTimer; // 0x888 ok
	float m_fSearchLightX;  // 0x88C ok
	float m_fSearchLightY;  // 0x890 ok
	float m_fSearchLightZ;  // 0x894 ok, new
	float m_fSearchLightIntensity; // 0x898 ok
	uint32 m_nShootTimer;  // 0x89C ok
	uint32 m_nPoliceShoutTimer; // 0x8A0 ok
	uint8 m_nFiringMultiplier;   // 16 in the constructor
	uint8 m_bSearchLightOn;  // 0x8A5 ok, name ours; the horn switches it
	float unk_8A8;   // random, 2 to 8
	uint32 m_nExplosionTimer; // 0x8AC ok, only set
	uint32 m_nBulletDamage;  // 0x8B0 ok

	static CHeli *pHelis[NUM_HELIS];
	static int32 NumSearchLights; // 0x4CD55C, name ours
	static uint32 TestForNewRandomHelisTimer; // 0x4CD560
	static bool bPoliceHelisAllowed; // 0x488190, name ours
	static CHeliSearchLight aSearchLights[NUM_HELI_SEARCHLIGHTS]; // 0x51F580, name ours

	CHeli(int32 id, uint8 CreatedBy);
	virtual ~CHeli();
	virtual void ProcessControl();
	virtual void PreRender();
	virtual void Render();
	virtual void ProcessControlInputs(uint8 pad);
	virtual bool IsDoorMissing(eDoors door);
	virtual void BlowUpCar(CEntity *culprit, bool unk = false);
	virtual bool SetUpWheelColModel(CColModel *) { return false; } // 0x47A7B8
	virtual void BurstTyre(uint8, bool) {} // 0x47A7C0
	virtual bool CanPedJumpOutCar(); // 0x2EB9D8
	// vtable 0xDC, name ours, 0x2E7600: the rotor and flying, a part of CAutomobile::ProcessControl in LCS
	virtual void ProcessFlight();
	virtual void Fix();   // vtable 0xE0
	virtual void SetupDamageAfterLoad(); // vtable 0xE4
	void PreRenderAlways();
	bool FireGuns();   // 0x2E8368, name ours
	void OpenAllDoors();   // 0x2EB058, name ours
	CVector FindSwatPositionRelativeToHeli(int32 n);
	bool SendDownSwat();
	static void InitHelis();
	static void UpdateHelis();
	// 0x2E9FB0, name ours
	static void AddSearchLight(
		const CVector &pos, const CVector &target, float radius, float intensity, uint32 id, uint8 unk1, uint8 unk2);
	static void SpecialHeliPreRender();
	static bool TestRocketCollision(CVector *coors, CVector *speed); // 0x2EB1B8, the second parameter is new
	static bool TestBulletCollision(
		CVector *line0, CVector *line1, CVector *bulletPos, int32 damage, uint32 weapon = 0);
	static bool TestSniperCollision(CVector *line0, CVector *line1);
};
CHeli *GenerateHeli(CEntity *target, bool catalina); // 0x2EA060
extern CVector vecHunterGunPos;
extern bool gbHeliAlternativeControls; // Heli.cpp
