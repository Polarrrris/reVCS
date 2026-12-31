// Handling data: cHandlingDataMgr, tHandlingData, cTransmission. Offsets in comments; "ok" = proven by matching code
#pragma once
#include "vector.h"
class CVehicle;
enum tVehicleType { // only the borders are known; names after the Vice City list
	HANDLING_RCBANDIT = 39,
	HANDLING_BIKE = 65,
	HANDLING_LASTBIKE = 71,
	HANDLING_FIRSTBOAT = 72,
	HANDLING_LASTBOAT = 74,
	HANDLING_FIRSTFLYING = 75,
	HANDLING_LASTFLYING = 80,
	NUMHANDLINGS = 81,
	NUMBIKEHANDLINGS = HANDLING_LASTBIKE + 1 - HANDLING_BIKE,
	NUMBOATHANDLINGS = HANDLING_LASTBOAT + 1 - HANDLING_FIRSTBOAT,
	NUMFLYINGHANDLINGS = HANDLING_LASTFLYING + 1 - HANDLING_FIRSTFLYING
};
enum { TRANSMISSION_FLAG_1 = 1, TRANSMISSION_FLAG_2 = 2 };
struct cGear {
	float fMaxVelocity, fShiftUpVelocity, fShiftDownVelocity;
};
class cTransmission {
public: // size 0x60, order as in Vice City; fCurVelocity of LCS is gone
	cGear Gears[6];  // 0x00 ok
	float fEngineAcceleration; // 0x48 ok
	float fEngineInertia; // 0x4C ok
	float fMaxVelocity; // 0x50 ok
	float fMaxCruiseVelocity; // 0x54 ok
	float fMaxReverseVelocity; // 0x58 ok
	int8 nDriveType; // 0x5C ok: '4', 'F', 'R'
	int8 nEngineType; // 0x5D ok: 'P', 'D', 'E'
	int8 nNumberOfGears; // 0x5E ok, signed now
	uint8 Flags;  // 0x5F ok
	bool HasFrontWheelDrive() { return nDriveType != 'R'; } // of the manager in LCS
	bool HasRearWheelDrive() { return nDriveType != 'F'; }
	float CalculateDriveAcceleration(const float &gasPedal, uint8 &currentGear, float &gearChangeCount,
		const float &velocity, float *acceleration1, float *acceleration2, uint8 nDriveWheels, uint8 cheat);
	void CalculateGearForSimpleCar(float speed, uint8 &currentGear);
};
// size at least 0xD4. The data comes ready from the level file: the code that computed it (HandlingMgr.cpp) is gone
struct tHandlingData {
	cTransmission Transmission; // 0x00 ok
	float fBrakeDeceleration; // 0x60 ok
	float fBrakeBias; // 0x64 ok
	float fSteeringLock; // 0x68 ok
	float fTractionLoss; // 0x6C ok
	float fTractionBias; // 0x70 ok
	float fSuspensionForceLevel; // 0x74 ok
	float fSuspensionDampingLevel; // 0x78 ok
	float fSuspensionUpperLimit; // 0x7C ok
	float fSuspensionLowerLimit; // 0x80 ok
	float fSuspensionBias; // 0x84 ok
	float fSuspensionAntidiveMultiplier; // 0x88
	float fSeatOffsetDistance; // 0x8C ok
	uint32 nMonetaryValue; // 0x90 ok
	uint8 FrontLights, RearLights; // 0x94 ok
	float fDragMult; // 0x98 ok, name ours
	CVector CentreOfMass; // 0xA0 ok
	uint8 nPercentSubmerged; // 0xB0
	float fBuoyancy; // 0xB4 ok
	float fInvMass;  // 0xB8, no use found
	float fMass;  // 0xBC ok
	float fTurnMass; // 0xC0 ok
	float fTractionMultiplier; // 0xC4 ok
	float fCollisionDamageMultiplier; // 0xC8 ok
	uint32 Flags;  // 0xCC ok, HANDLING_..
	union {
		uint32 ModelFlags;
		uint8 aModelFlags[4]; // name ours: bits 7 and 8 are always read as bytes (lbu 0xD0, 0xD1), the others as a word
	}; // 0xD0 ok, VEHICLE_..: split in two words as in San Andreas
	float GetMass() const { return fMass; }
	float GetTractionMultiplier() const { return fTractionMultiplier; }
	float GetTurnMass() const { return fTurnMass; }
	float GetCollisionDamageMultiplier() const { return fCollisionDamageMultiplier; }
};
struct tBikeHandlingData { // size 0x44, the identifier of LCS is gone (all reads in CBike::ProcessControl 0x337208)
	float fLeanFwdCOM, fLeanFwdForce; // 0x00 ok
	float fLeanBakCOM, fLeanBackForce; // 0x08 ok
	float fMaxLean, fFullAnimLean, fDesLean; // 0x10 ok
	float fSpeedSteer, fSlipSteer; // 0x1C ok
	float fNoPlayerCOMz; // 0x24 ok
	float fWheelieAng, fStoppieAng, fWheelieSteer; // 0x28 ok
	float fWheelieStabMult, fStoppieStabMult; // 0x34
	float unk_3C, unk_40;
};
// size 0x70 ok, the identifier of LCS is gone (all reads in CVehicle::FlyingControl 0x3EA6C8)
struct tFlyingHandlingData {
	float fThrust, fThrustFallOff; // 0x00 ok
	float fYaw, fYawStab; // 0x08 ok
	float fSideSlip; // 0x10 ok
	float fRoll, fRollStab; // 0x14 ok
	float fPitch, fPitchStab; // 0x1C ok
	float fFormLift, fAttackLift; // 0x24 ok
	float fMoveRes; // 0x2C ok
	CVector vecTurnRes; // 0x30 ok
	CVector vecSpeedRes; // 0x40 ok
	float fGearUpR, fGearDownL; // 0x50, the second one ok; names as in San Andreas
	float fWindMult; // 0x58 ok
	float unk_5C[5];
};
struct tBoatHandlingData { // size 0xB0
	float fThrustY, fThrustZ, fThrustAppZ; // 0x00 ok, the identifier of LCS is gone
	float fAqPlaneForce, fAqPlaneLimit, fAqPlaneOffset, fWaveAudioMult; // 0x0C ok
	float fLook_L_R_BehindCamHeight; // 0x1C ok (CCam::GetBoatLook_L_R_HeightOffset)
	CVector vecMoveRes; // 0x20 ok
	CVector vecTurnRes; // 0x30 ok
	// tables in Buoyancy.cpp in LCS
	float fVolumeDistribution[3][3]; // 0x40, stern to bow, left to right
	CVector dimMaxScale; // 0x70, z is added
	CVector dimMinScale; // 0x80
	// the splashes at the bow (0x3F29D8), constants per model in LCS; names ours
	float fSplashSize; // 0x90 ok
	float fSplashDirMult, fSplashUpMult, fSplashSideMult; // 0x94 ok
	float fSplashPosFront, fSplashPosSide, fSplashPosUp; // 0xA0 ok
};
struct tJetskiHandlingData { // new, name ours; the model info has the pointer at 0x48 (0x1A3150)
	float fLeanFwdCOM, fLeanBakCOM, fLeanSideCOM; // 0x00 ok
};
struct tAmphibiousHandlingData { // new, name ours; the model info has the pointer at 0x4C
	float fThrust, fTurnForce; // used for the wheels in water (0x153F30)
	float fCentreOfMassShiftY; // 0x08 ok
};
#define fWheelFriction 0.9f // a member of the manager in LCS, a constant in VCS (0x3E6C18)
class cHandlingDataMgr;
extern cHandlingDataMgr *pmod_HandlingManager; // only written
