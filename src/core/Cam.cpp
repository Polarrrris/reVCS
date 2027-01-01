// Cam.cpp: CCam
#include "formats.h"
#include "tinyxml.h"
#include "camera.h"
#include "world.h"
#include "ped.h"
#include "vehicle.h"
#include "timer.h"
#include "general.h"
#include "render.h"
#include "sprite2d.h"
#include "game.h"
#include "hud.h"
#include "cutscenemgr.h"
#include "modelindices.h"
#include "frontend.h"
#include "mblur.h"
#include "waterlevel.h"
#include "ZoneCull.h"
#include "preferences.h"
#ifdef LCS_LIBRW
#include "../extras/mouselook.h"
#endif

#define MS(t) (uint32)((t) * 1000.0f)

#define PLAYER (CWorld::Players[CWorld::PlayerInFocus].m_pPed)
#define DEFAULT_NEAR 0.9f
#define DEFAULT_FOV 70.0f

#ifndef CAMERA_CPP
#endif

#define IsLampPost(id) \
	((id) == gpModelIndices->MI_SINGLESTREETLIGHTS1 || (id) == gpModelIndices->MI_SINGLESTREETLIGHTS2 || \
		(id) == gpModelIndices->MI_SINGLESTREETLIGHTS3 || (id) == gpModelIndices->MI_BOLLARDLIGHT || \
		(id) == gpModelIndices->MI_MLAMPPOST || (id) == gpModelIndices->MI_STREETLAMP1 || \
		(id) == gpModelIndices->MI_STREETLAMP2 || (id) == gpModelIndices->MI_TELEGRAPH_POLE || \
		(id) == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI || (id) == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL)

float BOAT_1STPERSON_R_OFFSETX = 0.3f;
float fWheelCamCarXOffset = 0.33f;
float fWheelCamBikeXOffset = 0.2f;
// The static initialiser of this file is 2a5ea0
CVector vecWheelCamBoatOffset(-0.5f, -0.8f, 0.3f); // 514a40
CVector vecWheelCamBoatOffsetAlt(0.2f, -0.2f, -0.3f); // 514a50
CVector unk_514A60(0.0f, 0.0f, 0.0f); // no reader
//! GUESS: a vector of the C++ library, of what is not known: nothing reads it, only the constructor is left
_STL::vector<CVector> unk_514A70;
enum {
	ARRESTCAM_OVERSHOULDER = 1,
	ARRESTCAM_ALONGGROUND,
	ARRESTCAM_ALONGGROUND_RIGHT,
	ARRESTCAM_ALONGGROUND_RIGHT_UP,
	ARRESTCAM_ALONGGROUND_LEFT,
	ARRESTCAM_ALONGGROUND_LEFT_UP,
	ARRESTCAM_LAMPPOST
};
// names of the next block ours, except AIMWEAPON_STICK_SENS
static const float AIMWEAPON_STICK_SENS = 0.007f;
struct AimCamData {
	float distBase, distAlpha, alphaMult, alphaStart, height, alphaMax, alphaMin;
}; // names ours
enum { AIMCAM_GUN, AIMCAM_VEHICLE, AIMCAM_MELEE };
extern float gAimWeaponMeleeZ;
extern float gAimWeaponMeleeAlpha;
extern float gAimWeaponMeleeBeta;
extern float AIMWEAPON_MELEE_TARGETZ;
extern float AIMWEAPON_STICK_DAMPING;
extern float AIMWEAPON_STICK_DAMPING_NOINPUT;
// name ours
inline bool
IsAimingFromVehicle(CPlayerPed *player)
{
	return player->m_bFreeAim && player->m_pMyVehicle && player->InVehicle();
}
inline int32
GetAimCamType(CPed *ped) // name ours
{
	int32 type = AIMCAM_GUN;
	if (ped->GetWeapon()->IsTypeMelee())
		type = AIMCAM_MELEE;
	if (ped == FindPlayerPed() && IsAimingFromVehicle(FindPlayerPed()))
		type = AIMCAM_VEHICLE;
	return type;
}
int32 nUsingWhichCamera = 0;
CPed *pStoredCopPed = nil;
struct FollowCamData // 0x3C, names ours
{
	float heightOver; // 0x00
	float distBase;  // 0x04
	float alphaOver; // 0x08
	float distMin;  // 0x0C
	float distMax;  // 0x10
	float alphaDamping; // 0x14
	float alphaMaxSpeed; // 0x18
	float unk_1C;
	float stickDamping; // 0x20
	float stickMaxSpeed; // 0x24
	float betaSpeed; // 0x28
	float betaMaxSpeed; // 0x2C
	float stickMult; // 0x30
	float alphaMax;  // 0x34
	float alphaMin;  // 0x38
};
AimCamData gAimCamData[3] = { // 487ad8
	{ 1.0f, 1.6f, 1.0f, 0.24f, 0.0f, DEGTORAD(45.0f), DEGTORAD(10.0f) },
	{ 4.0f, 1.6f, 1.0f, 0.24f, 1.25f, DEGTORAD(45.0f), DEGTORAD(10.0f) },
	{ 2.5f, 0.7f, 1.0f, 0.24f, 0.15f, DEGTORAD(45.0f), DEGTORAD(10.0f) }
};
FollowCamData gFollowPedData[3] = { // 0x487B30, [0] outside, [1] inside
	{ 0.6f, 2.0f, 0.15f, 2.0f, 4.0f, 0.8f, 0.1f, 0.5f, 0.8f, 0.1f, 0.1f, 0.02f, 1.0f, DEGTORAD(45.0f),
		DEGTORAD(85.0f) },
	{ 0.6f, 1.6f, 0.15f, 2.0f, 3.0f, 0.9f, 0.1f, 1.0f, 0.8f, 0.1f, 0.3f, 0.03f, 1.0f, DEGTORAD(45.0f),
		DEGTORAD(45.0f) },
	{ 0.6f, 2.0f, 0.15f, 2.0f, 4.0f, 0.8f, 0.1f, 0.5f, 0.8f, 0.1f, 0.1f, 0.02f, 1.0f, DEGTORAD(45.0f), DEGTORAD(85.0f) }
};
FollowCamData gFollowCarData[9] = { // 0x487BE8
	{ 1.3f, 1.0f, 0.4f, 10.0f, 15.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.8f, DEGTORAD(45.0f),
		DEGTORAD(89.0f) },
	{ 1.3f, 1.0f, 0.4f, 10.0f, 15.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.8f, -0.18f, 0.7f },
	{ 1.1f, 1.0f, 0.1f, 10.0f, 11.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.75f, DEGTORAD(45.0f),
		DEGTORAD(89.0f) },
	{ 1.1f, 1.0f, 0.2f, 10.0f, 15.0f, 0.05f, 0.05f, 0.0f, 0.9f, 0.05f, 0.01f, 0.05f, 1.0f, 0.0f, 1.52f },
	{ 1.1f, 3.5f, 0.2f, 10.0f, 25.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(89.0f),
		DEGTORAD(89.0f) },
	{ 0.9f, 1.0f, 0.1f, 10.0f, 15.0f, 0.5f, 1.0f, 0.0f, 0.9f, 0.05f, 0.005f, 0.05f, 1.0f, DEGTORAD(20.0f),
		DEGTORAD(70.0f) },
	{ 0.9f, 1.0f, 0.1f, 10.0f, 15.0f, 0.5f, 1.0f, 0.0f, 0.06f, 0.62f, 0.071f, 0.05f, 1.0f, DEGTORAD(20.0f),
		DEGTORAD(70.0f) },
	{ 1.1f, 1.0f, 0.2f, 10.0f, 5.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(45.0f),
		DEGTORAD(89.0f) },
	{ 1.1f, 1.0f, 0.2f, 10.0f, 5.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(20.0f),
		DEGTORAD(70.0f) }
};
static const float ARRESTCAM_ROTATION_SPEED = 0.1f;
static const float ARRESTCAM_ROTATION_UP = 0.05f;
static const float ARRESTCAM_S_ROTATION_UP = 0.1f;
static const float ARRESTDIST_ALONG_GROUND = 5.0f;
static const float ARRESTDIST_SIDE_GROUND = 10.0f;
static const float ARRESTDIST_ABOVE_GROUND = 0.7f;
static const float ARRESTCAM_LAMPPOST_ROTATEDIST = 10.0f;
static const float ARRESTCAM_LAMPPOST_TRANSLATE = 0.1f;
static const float ARRESTCAM_LAMP_BEST_DIST = 17.0f;
float LightHouseTimer = 0.0f; // name ours
// names ours, except gForceCamBehindPlayer
float gFollowPedLastDist = 0.0f;  // 3d6e60
float gFollowPedSourceDist = 1000.0f;  // 3d6e64
bool gFollowPedGoBehind = false;  // 3d6e9c
bool gForceCamBehindPlayer = false;  // 3d6ea0
int32 unk_487E18 = 0; // not used
int32 unk_487E1C = 0; // not used
static const float LightHouseTime = 24.0f; // name ours
static const float ARRESTDIST_BEHIND_COP = 5.0f;
static const float ARRESTDIST_RIGHTOF_COP = 3.0f;
static const float ARRESTDIST_MINFROM_PLAYER = 8.0f;
static const float CamSphereRadiusMult = 1.15f; // name ours

// 277e58
void
CCam::ClipIfPedInFrontOfPlayer()
{
	float FwdAngle, PedAngle, DeltaAngle, fDist, Near;
	int ped = 0;
	CPed *Player;
	bool found = false;

	CVector vToTarget = TheCamera.pTargetEntity->GetPosition() - TheCamera.GetGameCamPosition();
	CGeneral::GetATanOfXY(vToTarget.x, vToTarget.y);
	FwdAngle = CGeneral::GetATanOfXY(TheCamera.GetForward().x, TheCamera.GetForward().y);
	Player = PLAYER;
	while (ped < Player->m_numNearPeds && !found)
		if (Player->m_nearPeds[ped] && Player->m_nearPeds[ped]->GetPedState() != PED_DEAD)
			found = true;
		else
			ped++;
	if (found) {
		CVector vDist = Player->m_nearPeds[ped]->GetPosition() - TheCamera.GetGameCamPosition();
		PedAngle = CGeneral::GetATanOfXY(vDist.x, vDist.y);
		DeltaAngle = CGeneral::LimitRadianAngle(FwdAngle - PedAngle);

		if (Abs(DeltaAngle) < HALFPI) {
			fDist = vDist.Magnitude2D();
			if (fDist < 1.25f) {
				Near = DEFAULT_NEAR - (1.25f - fDist);
				if (Near < 0.05f)
					Near = 0.05f;
				RslCameraSetNearClipPlane(Scene.camera, Near);
			}
		}
	}
}

// 2780d0
bool
CCam::GetBoatLook_L_R_HeightOffset(float &offset)
{
	if (CamTargetEntity == nil)
		return false;

	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CamTargetEntity->GetModelIndex());
	tBoatHandlingData *handling = mi->m_pBoatHandling;
	if (handling) {
		offset = handling->fLook_L_R_BehindCamHeight;
		return true;
	}
	return false; // can't happen, we always get a boat pointer back
}

// 278148

inline float
ClampF(float v, float lo, float hi)
{
	if (v < lo)
		return lo;
	return MinF(v, hi);
}
void
CCam::GetVectorsReadyForRsl()
{
	CVector right;
	Up = CVector(0.0f, 0.0f, 1.0f);
	CVehicle *vehicle = (CVehicle *)CamTargetEntity;
	if (vehicle &&
		(vehicle->GetVehicleType() == VEHICLE_TYPE_BOAT || vehicle->GetVehicleType() == VEHICLE_TYPE_JETSKI)) {
		// on the water the camera leans with the boat, by 5.6 to 11.25 degrees
		float MaxAngle = ClampF(vehicle->GetMoveSpeed().Magnitude2D() * (PI / 16.0f / 0.3f), PI / 32.0f, PI / 16.0f);
		CVector BoatUp = vehicle->GetUp();
		if (BoatUp.z < 0.0f)
			BoatUp.z = -BoatUp.z;
		float Angle = acosf(DotProduct(Up, BoatUp));
		if (Abs(Angle) < MaxAngle)
			Up = BoatUp;
		else {
			CVector Axis = CrossProduct(Up, BoatUp);
			CQuaternion Rot;
			Rot.Set(&Axis, MaxAngle - Angle);
			RotateVector(&Rot, &BoatUp);
			Up = BoatUp;
		}
		//! GUESS: some statement without an effect was here, inferred from the order of the instructions
		Angle = MaxAngle;
	} else if (CSpecialFX::DrunkLevel) {
		right = CrossProduct(Front, Up);
		right.Normalise();
		Up += 1.0f / Abs(10.0f - CSpecialFX::DrunkLevel) * (0.5f * (CSpecialFX::DrunkSin * right));
		Up.Normalise();
	}
	Front.Normalise();
	if (Front.x == 0.0f && Front.y == 0.0f) {
		Front.x = 0.0001f;
		Front.y = 0.0001f;
	}
	right = CrossProduct(Front, Up);
	right.Normalise();
	Up = CrossProduct(right, Front);
}

// 278338
bool
CCam::GetWeaponFirstPersonOn()
{
	if (CamTargetEntity && CamTargetEntity->IsPed())
		return ((CPed *)CamTargetEntity)->GetWeapon()->m_bAddRotOffset;
	return false;
}

// 278390
void
CCam::Init()
{
	m_vecLastFreeSource = CVector(0.0f, 0.0f, 0.0f);
	Mode = MODE_FOLLOWPED;
	Front = CVector(0.0f, 0.0f, -1.0f);
	Up = CVector(0.0f, 0.0f, 1.0f);
	m_bResetAimTarget = true;
	Rotating = false;
	m_iDoCollisionCheckEveryNumOfFrames = 9;
	m_iFrameNumWereAt = 0;
	m_bCollisionChecksOn = true;
	m_fRealGroundDist = 0.0f;
	BetaSpeed = 0.0f;
	AlphaSpeed = 0.0f;
	f_max_role_angle = DEGTORAD(2.0f);
	Distance = 30.0f;
	CamTargetEntity = nil;
	ResetStatics = true;
	Beta = 0.0f;
	m_fTilt = 0.0f;
	m_fTiltSpeed = 0.0f;
	m_bFixingBeta = false;
	CA_MIN_DISTANCE = 0.0f;
	CA_MAX_DISTANCE = 0.0f;
	LookingBehind = false;
	LookingLeft = false;
	LookingRight = false;
	m_fSyphonModeTargetZOffSet = 0.5f;
	DirectionWasLooking = LOOKING_FORWARD;
	f_Roll = 0.0f;
	f_rollSpeed = 0.0f;
	m_fCloseInPedHeightOffset = 0.0f;
	m_fCloseInPedHeightOffsetSpeed = 0.0f;
	m_fCloseInCarHeightOffset = 0.0f;
	m_fCloseInCarHeightOffsetSpeed = 0.0f;
	m_fPedBetweenCameraHeightOffset = 0.0f;
	m_fTargetBeta = 0.0f;
	m_fBufferedTargetOrientation = 0.0f;
	m_fBufferedTargetOrientationSpeed = 0.0f;
	m_fDimensionOfHighestNearCar = 0.0f;
	m_fScriptFOV = 0.0f;
	m_fDistMultiplier = 1.0f;
	CVector zero(0.0f, 0.0f, 0.0f);
	for (int i = 0; i < 4; i++) {
		m_aTargetHistoryPos[i] = zero;
		m_aTargetHistoryTime[i] = 0;
	}
}

// 278558
bool
CCam::IsTargetInWater()
{
	bool inWater; // not set for anything but peds and vehicles
	if (CamTargetEntity == nil)
		inWater = false;
	else if (CamTargetEntity->IsPed()) {
		CPed *ped = (CPed *)CamTargetEntity;
		if (ped->bIsInWater && ped->DyingOrDead())
			inWater = true;
		else
			inWater = ped->GetPedState() == PED_DROWNING;
	} else if (CamTargetEntity->IsVehicle())
		inWater = ((CVehicle *)CamTargetEntity)->bIsDrowning;
	return inWater;
}

// 2786b8
void
CCam::LookBehind()
{
	float Dist, TargetOrientation, Angle;
	CVector TargetCoors;

	if (FindPlayerVehicle() && FindPlayerVehicle()->GetVehicleType() == VEHICLE_TYPE_TRAIN)
		return;

	TargetCoors = CamTargetEntity->GetPosition();
	Front = CamTargetEntity->GetPosition() - Source;

	if ((Mode == MODE_CAM_ON_A_STRING || Mode == MODE_BEHINDBOAT || Mode == MODE_BEHINDCAR) &&
		CamTargetEntity->IsVehicle()) {
		LookingBehind = true;
		Dist = Mode == MODE_CAM_ON_A_STRING ? CA_MAX_DISTANCE : 15.5f;
		CVector TargetFwd = CamTargetEntity->GetForward();
		TargetFwd.Normalise();
		TargetOrientation = CGeneral::GetATanOfXY(TargetFwd.x, TargetFwd.y);
		Source.x = TargetCoors.x + Dist * Cos(TargetOrientation);
		Source.y = TargetCoors.y + Dist * Sin(TargetOrientation);
		CVector OrigSource = Source;
		CVector OrigTarget = TargetCoors;
		TheCamera.AvoidTheGeometry(OrigSource, OrigTarget, Source, FOV);
		Front = CamTargetEntity->GetPosition() - Source;
		GetVectorsReadyForRsl();
	}
	if (Mode == MODE_1STPERSON && CamTargetEntity->IsVehicle()) {
		LookingBehind = true;
		float FrontDist = 0.25f;
		RslCameraSetNearClipPlane(Scene.camera, 0.03125f);
		Front = CamTargetEntity->GetForward();
		Front.Normalise();
		if (((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_BOAT ||
			((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_JETSKI) {
			FrontDist *= -1.1f;
			Source.z -= 0.6f;
			Source += FrontDist * Front;
			Front = -Front;
		} else if (((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE) {
			FrontDist = 1.1f;
			if (((CVehicle *)CamTargetEntity)->pDriver) {
				CVector ExtraFwd(0.0f, 0.0f, 0.0f);
				((CVehicle *)CamTargetEntity)->pDriver->m_pedIK.GetComponentPosition(ExtraFwd, PED_HEAD);
				ExtraFwd += CTimer::GetTimeStep() * ((CVehicle *)CamTargetEntity)->m_vecMoveSpeed -
					CamTargetEntity->GetPosition();
				FrontDist += 0.2f + MaxF(DotProduct(ExtraFwd, CamTargetEntity->GetForward()), 0.0f);
			}
			Source += FrontDist * Front;
			Front = -Front;
			Up = CamTargetEntity->GetUp();
		} else if (((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI) {
			Front = -CamTargetEntity->GetUp();
			Up = CamTargetEntity->GetForward();
			Source += FrontDist * Front;
		} else {
			Source += FrontDist * Front;
			Front = -Front;
		}
	}
	if (CamTargetEntity->IsPed()) {
		CVector Dist;
		Dist = Source - TargetCoors;
		Angle = CGeneral::GetATanOfXY(Dist.x, Dist.y) + PI;
		Source = TargetCoors + 4.5f * CVector(Cos(Angle), Sin(Angle), 0.0f);
		Source.z += 1.15f;
		CVector OrigSource = Source;
		TheCamera.AvoidTheGeometry(OrigSource, TargetCoors, Source, FOV);
		Front = TargetCoors - Source;
		GetVectorsReadyForRsl();
	}
}

// 2936b8, LookLeft and LookRight in LCS
void
CCam::LookRight(bool bRight)
{
	float Dist, TargetOrientation;

	if ((Mode == MODE_CAM_ON_A_STRING || Mode == MODE_BEHINDBOAT || Mode == MODE_BEHINDCAR) &&
		CamTargetEntity->IsVehicle()) {
		CVector TargetCoors = CamTargetEntity->GetPosition();
		float RightAngle = HALFPI;
		switch (bRight) {
		case false: LookingLeft = true; break;
		case true: LookingRight = true; break;
		}
		if (Mode == MODE_CAM_ON_A_STRING)
			Dist = CA_MAX_DISTANCE;
		else if (Mode == MODE_BEHINDBOAT) {
			Dist = 9.0f;
			float Offset = 0.0f;
			if (GetBoatLook_L_R_HeightOffset(Offset) && !CCullZones::Cam1stPersonForPlayer())
				Source.z = TargetCoors.z + Offset;
		} else
			Dist = 9.0f;
		CVector TargetFwd = CamTargetEntity->GetForward();
		TargetFwd.Normalise();
		TargetOrientation = atan2f(TargetFwd.y, TargetFwd.x);
		if (TargetOrientation < 0.0f)
			TargetOrientation += TWOPI;
		switch (bRight) {
		case false:
			TargetOrientation -= RightAngle;
			Source.x = TargetCoors.x + Dist * Cos(TargetOrientation);
			Source.y = TargetCoors.y + Dist * Sin(TargetOrientation);
			break;
		case true:
			TargetOrientation += RightAngle;
			Source.x = TargetCoors.x + Dist * Cos(TargetOrientation);
			Source.y = TargetCoors.y + Dist * Sin(TargetOrientation);
			break;
		}

		float OrigZ = Source.z;
		CColModel *colModel = CamTargetEntity->GetColModel();
		CVector OrigSource = Source;
		CVector OrigTarget = TargetCoors;
		TheCamera.AvoidTheGeometry(OrigSource, OrigTarget, Source, FOV);
		CVector Top = CamTargetEntity->GetPosition();
		switch (bRight) {
		case false: Top += colModel->boundingBox.max.x * CamTargetEntity->GetRight(); break;
		case true: Top += colModel->boundingBox.min.x * CamTargetEntity->GetRight(); break;
		}
		Top += colModel->boundingBox.max.z * CamTargetEntity->GetUp();
		float Height = MinF(MaxF(Top.z, m_cvecTargetCoorsForFudgeInter.z) + 0.1f, OrigZ);
		Source.z = MaxF(Source.z, Height);
		Front = CamTargetEntity->GetPosition() - Source;
		Front.z += 1.1f;
		if (Mode == MODE_BEHINDBOAT)
			Front.z += 1.2f;
		GetVectorsReadyForRsl();
	} else if (Mode == MODE_1STPERSON && CamTargetEntity->IsVehicle()) {
		switch (bRight) {
		case false: LookingLeft = true; break;
		case true: LookingRight = true; break;
		}
		RslCameraSetNearClipPlane(Scene.camera, 0.03125f);
		if (((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_BOAT ||
			((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_JETSKI) {
			if (((CVehicle *)CamTargetEntity)->pDriver) {
				CVector neck(0.0f, 0.0f, 0.0f);
				CPed *driver = ((CVehicle *)CamTargetEntity)->pDriver;
				driver->SetPedPositionInCar();
				driver->GetMatrix().UpdateRW();
				driver->UpdateRslNode();
				driver->UpdateRslTAnim();
				driver->m_pedIK.GetComponentPosition(neck, PED_NECK);
				switch (bRight) {
				case false: neck += 0.7f * CamTargetEntity->GetRight(); break;
				case true: neck += 0.5f * CamTargetEntity->GetRight(); break;
				}
				neck += 0.2f * CamTargetEntity->GetUp();
				Source = neck;
			} else
				Source.z -= 0.6f;
		}
		if (bRight == true && ((CVehicle *)CamTargetEntity)->GetVehicleType() != VEHICLE_TYPE_BIKE)
			Source -= 0.35f * CamTargetEntity->GetRight();
		Up = CamTargetEntity->GetUp();
		Up.Normalise();
		Front = CamTargetEntity->GetForward();
		Front.Normalise();
		switch (bRight) {
		case false: Front = -CrossProduct(Front, Up); break;
		case true: Front = CrossProduct(Front, Up); break;
		}
		Front.Normalise();
		if (((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE)
			Source -= 1.45f * Front;
	}
}

// 279fc0
void
CCam::KeepTrackOfTheSpeed(const CVector &source, const CVector &target, const CVector &up, const float &alpha,
	const float &beta, const float &fov)
{
	static CVector PreviousSource = source;
	static CVector PreviousTarget = target;
	static CVector PreviousUp = up;
	static float PreviousBeta = beta;
	static float PreviousAlpha = alpha;
	static float PreviousFov = fov;

	if (TheCamera.m_bJust_Switched) {
		PreviousSource = source;
		PreviousTarget = target;
		PreviousUp = up;
	}

	m_cvecSourceSpeedOverOneFrame = source - PreviousSource;
	m_cvecTargetSpeedOverOneFrame = target - PreviousTarget;
	m_cvecUpOverOneFrame = up - PreviousUp;
	m_fFovSpeedOverOneFrame = fov - PreviousFov;
	m_fBetaSpeedOverOneFrame = beta - PreviousBeta;
	MakeAngleLessThan180(m_fBetaSpeedOverOneFrame);
	m_fAlphaSpeedOverOneFrame = alpha - PreviousAlpha;
	MakeAngleLessThan180(m_fAlphaSpeedOverOneFrame);

	PreviousSource = source;
	PreviousTarget = target;
	PreviousUp = up;
	PreviousBeta = beta;
	PreviousAlpha = alpha;
	PreviousFov = fov;
}

// 27a380
void
CCam::Process()
{
	CVector CameraTarget;
	float TargetSpeedVar = 0.0f;
	float TargetOrientation = 0.0f;
	static CVector SmoothedPos(0.0f, 0.0f, 10000.0f);
	static CVector SmoothedSpeed(0.0f, 0.0f, 0.0f);

	if (CamTargetEntity == nil)
		CamTargetEntity = TheCamera.pTargetEntity;

	m_iFrameNumWereAt++;
	if (m_iFrameNumWereAt > m_iDoCollisionCheckEveryNumOfFrames)
		m_iFrameNumWereAt = 1;
	if (m_iFrameNumWereAt == 1)
		m_bCollisionChecksOn = true;
	else
		m_bCollisionChecksOn = false;

	if (!m_bCamLookingAtVector) {
		if (CamTargetEntity->IsVehicle()) {
			CameraTarget = CamTargetEntity->GetPosition();

			if (CamTargetEntity->fx == 0.0f && CamTargetEntity->fy == 0.0f)
				TargetOrientation = 0.0f;
			else
				TargetOrientation =
					CGeneral::GetATanOfXY(CamTargetEntity->GetForward().x, CamTargetEntity->GetForward().y);

			CVector Fwd(0.0f, 0.0f, 0.0f);
			Fwd.x = CamTargetEntity->GetForward().x;
			Fwd.y = CamTargetEntity->GetForward().y;
			Fwd.Normalise();
			float FwdLength = Fwd.Magnitude2D();
			if (FwdLength != 0.0f) {
				Fwd.x /= FwdLength;
				Fwd.y /= FwdLength;
			}

			float FwdSpeedX = Fwd.x * ((CVehicle *)CamTargetEntity)->GetMoveSpeed().x;
			float FwdSpeedY = Fwd.y * ((CVehicle *)CamTargetEntity)->GetMoveSpeed().y;

			if (FwdSpeedX + FwdSpeedY > 0.0f)
				TargetSpeedVar = Min(1.0f, Sqrt(SQR(FwdSpeedX) + SQR(FwdSpeedY)) / 0.1125f);
			else
				TargetSpeedVar = -MinF(Sqrt(SQR(FwdSpeedX) + SQR(FwdSpeedY)) / 0.225f, 0.5f);
			float last = 0.895f * SpeedVar;
			SpeedVar = (1.0f - 0.895f) * TargetSpeedVar + last;

			if (DirectionWasLooking != LOOKING_FORWARD) {
				if (!CPad::GetPad(0)->GetLookBehindForCar() || CPad::GetPad(0)->GetLookLeft() ||
					CPad::GetPad(0)->GetLookRight())
					TheCamera.m_bCamDirectlyBehind = true;
			}
		} else {
			if (CamTargetEntity->IsPed())
				CameraTarget = CamTargetEntity->GetPosition();
			else
				CameraTarget = CamTargetEntity->GetPosition();

			if (CamTargetEntity->fx == 0.0f && CamTargetEntity->fy == 0.0f)
				TargetOrientation = 0.0f;
			else
				TargetOrientation =
					CGeneral::GetATanOfXY(CamTargetEntity->GetForward().x, CamTargetEntity->GetForward().y);
			TargetSpeedVar = 0.0f;
			SpeedVar = 0.0f;
		}
	} else
		CameraTarget = m_cvecCamFixedModeVector;

	if (Mode != MODE_FOLLOWPED)
		m_vecLastFreeSource = CVector(0.0f, 0.0f, 0.0f);

	switch (Mode) {
	case MODE_TOPDOWN:
	case MODE_GTACLASSIC:
	case MODE_TOP_DOWN_PED: break;
	case MODE_BEHINDCAR: Process_BehindCar(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_FOLLOWPED: Process_FollowPed_SA(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_SNIPER:
	case MODE_ROCKETLAUNCHER:
	case MODE_M16_1STPERSON:
	case MODE_HELICANNON_1STPERSON:
	case MODE_CAMERA:
	case MODE_47: Process_M16_1stPerson(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_CAM_ON_A_STRING:
	case MODE_BEHINDBOAT: Process_FollowCar_SA(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_PLAYER_FALLEN_WATER:
		Process_Player_Fallen_Water(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_SPECIAL_FIXED_FOR_SYPHON:
		Process_SpecialFixedForSyphon(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_SYPHON:
	case MODE_SYPHON_CRIM_IN_FRONT: Process_AimWeapon(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_CIRCLE: Process_Circle(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_WHEELCAM: Process_WheelCam(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_FIXED: Process_Fixed(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_1STPERSON: Process_1stPerson(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_FLYBY: Process_FlyBy(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_FIGHT_CAM: Process_Fight_Cam(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_PED_DEAD_BABY: ProcessPedsDeadBaby(); break;
	case MODE_LIGHTHOUSE: Process_LightHouse(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_ARRESTCAM_ONE: ProcessArrestCamOne(); break;
	case MODE_ARRESTCAM_TWO: ProcessArrestCamTwo(); break;
	case MODE_DW_HELI_CHASE: Process_DW_HeliChaseCam(false); break;
	case MODE_DW_CAM_MAN: Process_DW_CamManCam(false); break;
	case MODE_DW_BIRDY: Process_DW_BirdyCam(false); break;
	case MODE_DW_PLANE_SPOTTER: Process_DW_PlaneSpotterCam(false); break;
	case MODE_DW_DOG_FIGHT: Process_DW_DogFightCam(false); break;
	case MODE_DW_FISH: Process_DW_FishCam(false); break;
	case MODE_DW_PLANECAM1: Process_DW_PlaneCam1(false); break;
	case MODE_DW_PLANECAM2: Process_DW_PlaneCam2(false); break;
	case MODE_DW_PLANECAM3: Process_DW_PlaneCam3(false); break;
	default:
		Source = CVector(0.0f, 0.0f, 0.0f);
		Front = CVector(0.0f, 1.0f, 0.0f);
		Up = CVector(0.0f, 0.0f, 1.0f);
	}
	float SightFOV = CHud::Instance()->m_fSightFOV;
	if (CHud::Instance()->m_bAlwaysDrawSight && SightFOV != 0.0f) {
		if (SightFOV < FOV) {
			FOV = FOV / ((CTimer::GetTimeStep() * 255.0f + 10000.0f) * 0.0001f);
			if (FOV < SightFOV)
				SightFOV = FOV; // not used any more
		} else if (FOV < SightFOV)
			FOV *= (CTimer::GetTimeStep() * 255.0f + 10000.0f) * 0.0001f;
	}
	if (m_fScriptFOV != 0.0f)
		FOV = m_fScriptFOV;
	if (Mode < MODE_DW_HELI_CHASE || Mode > MODE_DW_PLANECAM3)
		gDWLastModeForCineyCam = -1;
	CVector TargetToCam = Source - m_cvecTargetCoorsForFudgeInter;
	float DistOnGround = TargetToCam.Magnitude2D();
	m_fTrueBeta = CGeneral::GetATanOfXY(TargetToCam.x, TargetToCam.y);
	m_fTrueAlpha = CGeneral::GetATanOfXY(DistOnGround, TargetToCam.z);
	if (TheCamera.m_uiTransitionState == 0)
		KeepTrackOfTheSpeed(Source, m_cvecTargetCoorsForFudgeInter, Up, m_fTrueAlpha, m_fTrueBeta, FOV);
	// Look Behind, Left, Right
	LookingBehind = false;
	LookingLeft = false;
	LookingRight = false;
	SourceBeforeLookBehind = Source;
	if (&TheCamera.Cams[TheCamera.ActiveCam] == this) {
		bool bDisableLR = false;
		bool bIsPlane = false;
		if ((Mode == MODE_CAM_ON_A_STRING || Mode == MODE_1STPERSON || Mode == MODE_BEHINDBOAT ||
				Mode == MODE_BEHINDCAR) &&
			CamTargetEntity->IsVehicle()) {
			if (CamTargetEntity) {
				if (((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
					ModelIndexOf(CamTargetEntity) == (uint32)MI_RCBARON)
					bDisableLR = true;
				if (((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE)
					bIsPlane = CamTargetEntity->GetModelIndex() != MI_HOVERCR; // only this one can look left and right
			}
			if (CPad::GetPad(0)->GetLookBehindForCar()) {
				LookBehind();
				if (DirectionWasLooking != LOOKING_BEHIND)
					TheCamera.m_bJust_Switched = true;
				DirectionWasLooking = LOOKING_BEHIND;
			} else if (bDisableLR || bIsPlane) {
				if (DirectionWasLooking != LOOKING_FORWARD)
					TheCamera.m_bJust_Switched = true;
				DirectionWasLooking = LOOKING_FORWARD;
			} else if (CPad::GetPad(0)->GetLookLeft()) {
				LookRight(false);
				if (DirectionWasLooking != LOOKING_LEFT)
					TheCamera.m_bJust_Switched = true;
				DirectionWasLooking = LOOKING_LEFT;
			} else if (CPad::GetPad(0)->GetLookRight()) {
				LookRight(true);
				if (DirectionWasLooking != LOOKING_RIGHT)
					TheCamera.m_bJust_Switched = true;
				DirectionWasLooking = LOOKING_RIGHT;
			} else {
				if (DirectionWasLooking != LOOKING_FORWARD)
					TheCamera.m_bJust_Switched = true;
				DirectionWasLooking = LOOKING_FORWARD;
			}
		}
		if (Mode == MODE_FOLLOWPED && CamTargetEntity->IsPed()) {
			if (CPad::GetPad(0)->GetLookBehindForPed() && ((CPed *)CamTargetEntity)->GetPedState() != PED_FIGHT) {
				LookBehind();
				if (DirectionWasLooking != LOOKING_BEHIND)
					TheCamera.m_bJust_Switched = true;
				DirectionWasLooking = LOOKING_BEHIND;
			} else
				DirectionWasLooking = LOOKING_FORWARD;
		}
	}
	if (Mode == MODE_SNIPER || Mode == MODE_ROCKETLAUNCHER || Mode == MODE_M16_1STPERSON || Mode == MODE_1STPERSON ||
		Mode == MODE_HELICANNON_1STPERSON || Mode == MODE_CAMERA || Mode == MODE_47 || GetWeaponFirstPersonOn())
		ClipIfPedInFrontOfPlayer();
	m_fDistMultiplier = 1.0f / Tan(DEGTORAD(FOV * 0.5f)) * 0.70020652f; // tan(35 degrees)
}

void FindSplinePathPositionFloat(float *out, float *spline, uint32 time, uint32 &marker); // not in Cam.cpp
void FindSplinePathPositionVector(CVector *out, float *spline, uint32 time, uint32 &marker);

// 27aea0
void
CCam::Process_1stPerson(const CVector &cameraTarget, float targetOrientation, float, float)
{
	float MaxAlpha = DEGTORAD(60.0f);
	float MinAlpha = DEGTORAD(89.5f);
	//! MAYBE: the three as variables are needed for the match
	float HeadOffset = 0.1f, SeatForward = 0.08f, SeatHeight = 0.62f;
	float BackOffset = 0.3f;
	static float DontLookThroughWorldFixer = 0.0f;
	CVector TargetCoors;

	TargetCoors = cameraTarget;
	FOV = DEFAULT_FOV;
	float BetaInput = 0.0f, AlphaInput = 0.0f;
	float LookLeftRight, LookUpDown;
	if (CamTargetEntity->m_rslObject == nil)
		return;

	if (ResetStatics) {
		Beta = targetOrientation;
		Alpha = 0.0f;
		m_fInitialPlayerOrientation = targetOrientation;
		if (CamTargetEntity->IsPed()) {
			Beta = ((CPed *)CamTargetEntity)->m_fRotationCur + HALFPI;
			Alpha = 0.0f;
			m_fInitialPlayerOrientation = ((CPed *)CamTargetEntity)->m_fRotationCur + HALFPI;
		}
		DontLookThroughWorldFixer = 0.0f;
		TheCamera.m_fAvoidTheGeometryProbsTimer = 0.0f;
	}

	if (CamTargetEntity->IsPed()) {
		static bool FailedTestTwelveFramesAgo = false;
		CVector HeadPos;

		if (((CPed *)CamTargetEntity)->bIsDucking)
			BackOffset = 0.8f;
		TargetCoors = cameraTarget;
		if (ResetStatics) {
			Beta = ((CPed *)CamTargetEntity)->m_fRotationCur + HALFPI;
			Alpha = 0.0f;
			m_fInitialPlayerOrientation = ((CPed *)CamTargetEntity)->m_fRotationCur + HALFPI;
			ResetStatics = false;
			FailedTestTwelveFramesAgo = false;
			m_bCollisionChecksOn = true;
		}

		CamTargetEntity->GetMatrix().UpdateRW();
		CamTargetEntity->UpdateRslNode();
		CamTargetEntity->UpdateRslTAnim();
		((CPed *)CamTargetEntity)->m_pedIK.GetComponentPosition(HeadPos, PED_HEAD);
		Source = HeadPos;
		Source.z += HeadOffset;
		if (((CPed *)CamTargetEntity)->bIsDucking) {
			Source.x -= 0.5f * CamTargetEntity->GetForward().x;
			Source.y -= 0.5f * CamTargetEntity->GetForward().y;
			Source.x -= 0.18f * CamTargetEntity->GetRight().x;
			Source.y -= 0.18f * CamTargetEntity->GetRight().y;
		} else {
			Source.x -= BackOffset * CamTargetEntity->GetForward().x;
			Source.y -= BackOffset * CamTargetEntity->GetForward().y;
		}

		LookLeftRight = -CPad::GetPad(0)->LookAroundLeftRight();
		LookUpDown = CPad::GetPad(0)->LookAroundUpDown();

		float ydir = 1.0f, xdir = 1.0f;
		if (LookLeftRight < 0.0f)
			xdir = -1.0f;
		if (LookUpDown < 0.0f)
			ydir = -1.0f;
		float b2 = LookLeftRight / 100.0f;
		float a2 = LookUpDown / 150.0f;
		float b = xdir / 100.0f;
		float b3 = LookLeftRight * b2;
		float a3 = LookUpDown * a2;
		float a = ydir / 150.0f;
		b *= b3;
		a *= a3;
		b *= Quotient(Quotient(0.8f, 14.0f), 80.0f);
		a *= 1.0f / 14.0f / 80.0f;
		BetaInput = b * FOV;
		AlphaInput = a * FOV;
		Beta += BetaInput;
		Alpha += AlphaInput;
		REPLAY(MouseTurns(FOV, &Beta, &Alpha);)
		Beta = CGeneral::LimitRadianAngle(Beta);
		if (Beta < 0.0f)
			Beta += TWOPI;
		if (Alpha > MaxAlpha)
			Alpha = MaxAlpha;
		else if (Alpha < -MinAlpha)
			Alpha = -MinAlpha;

		TargetCoors = Source + 3.0f * CVector(Cos(Beta) * Cos(Alpha), Sin(Beta) * Cos(Alpha), Sin(Alpha));
		Front = TargetCoors - Source;
		Front.Normalise();
		Source += 0.4f * Front;

		if (m_bCollisionChecksOn == true) {
			if (!CWorld::GetIsLineOfSightClear(
					TargetCoors, Source, true, true, false, true, false, true, true, false)) {
				RslCameraSetNearClipPlane(Scene.camera, 0.05f);
				FailedTestTwelveFramesAgo = true;
			} else {
				CVector TestPoint;
				TestPoint = Source +
					3.0f *
						CVector(Cos(Beta + DEGTORAD(35.0f)) * Cos(Alpha - DEGTORAD(20.0f)),
							Sin(Beta + DEGTORAD(35.0f)) * Cos(Alpha - DEGTORAD(20.0f)), Sin(Alpha - DEGTORAD(20.0f)));
				if (!CWorld::GetIsLineOfSightClear(
						TestPoint, Source, true, true, false, true, false, true, true, false)) {
					RslCameraSetNearClipPlane(Scene.camera, 0.05f);
					FailedTestTwelveFramesAgo = true;
				} else {
					TestPoint = Source +
						3.0f *
							CVector(Cos(Beta - DEGTORAD(35.0f)) * Cos(Alpha - DEGTORAD(20.0f)),
								Sin(Beta - DEGTORAD(35.0f)) * Cos(Alpha - DEGTORAD(20.0f)),
								Sin(Alpha - DEGTORAD(20.0f)));
					if (!CWorld::GetIsLineOfSightClear(
							TestPoint, Source, true, true, false, true, false, true, true, false)) {
						RslCameraSetNearClipPlane(Scene.camera, 0.05f);
						FailedTestTwelveFramesAgo = true;
					} else
						FailedTestTwelveFramesAgo = false;
				}
			}
		}
		if (FailedTestTwelveFramesAgo)
			RslCameraSetNearClipPlane(Scene.camera, 0.05f);
		Source -= 0.4f * Front;

		GetVectorsReadyForRsl();
		float Rotation = CGeneral::GetATanOfXY(Front.x, Front.y) - HALFPI;
		((CPed *)TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
		((CPed *)TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
	} else {
		CMatrix *matrix = &CamTargetEntity->GetMatrix();
		if (((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_BIKE ||
			((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_BICYCLE) {
			((CBike *)CamTargetEntity)->CalculateLeanMatrix();
			matrix = &((CBike *)CamTargetEntity)->GetLeanMatrix();
		}

		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CamTargetEntity->GetModelIndex());
		CVector Right;
		CVector CamPos = mi->GetFrontSeatPosn();
		CamPos.x = 0.0f;
		CamPos.y += SeatForward;
		CamPos.z += SeatHeight;
		FOV = 60.0f;
		Source = Multiply3x3(*matrix, CamPos);
		Source += CamTargetEntity->GetPosition();
		if (((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_BOAT ||
			((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_JETSKI)
			Source.z += 0.6f;
		else if ((((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_BIKE ||
					 ((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_BICYCLE) &&
			((CVehicle *)CamTargetEntity)->pDriver) {
			CVector Neck(0.0f, 0.0f, 0.0f);
			((CVehicle *)CamTargetEntity)->pDriver->m_pedIK.GetComponentPosition(Neck, PED_NECK);
			Neck += CTimer::GetTimeStep() * ((CVehicle *)CamTargetEntity)->m_vecMoveSpeed;
			Source.z = Neck.z + 0.15f;
		}

		if (((CVehicle *)CamTargetEntity)->IsUpsideDown()) {
			if (DontLookThroughWorldFixer < 0.5f)
				DontLookThroughWorldFixer += 0.03f;
			else
				DontLookThroughWorldFixer = 0.5f;
		} else {
			if (DontLookThroughWorldFixer < 0.0f)
				DontLookThroughWorldFixer -= 0.03f;
			else
				DontLookThroughWorldFixer = 0.0f;
		}
		Source.z += DontLookThroughWorldFixer;
		Front = matrix->GetForward();
		Front.Normalise();
		Up = matrix->GetUp();
		Up.Normalise();
		Right = CrossProduct(Front, Up);
		Right.Normalise();
		Up = CrossProduct(Right, Front);
		Up.Normalise();
	}

	ResetStatics = false;
	if (((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_BIKE ||
		((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_BICYCLE) {
		Source -= 0.7f * Up;
		Source += CVector(0.0f, 0.0f, 1.0f);
		ShrinkCamUntilItFits(0.1f);
		GetVectorsReadyForRsl();
	}
}

// 27bd68
CVector
CCam::GetFreeAimPositionAbovePlayer(CPed *ped)
{
	CVector pos(0.0f, 0.0f, 0.0f);
	int32 type = GetAimCamType(ped);
	CVector pedPos = ped->GetPosition();
	pos = ped->GetPosition() + CVector(0.0f, 0.0f, 0.6f);
	pos.z += gAimCamData[type].height;
	if (FOV < DEFAULT_FOV)
		pos.z += MinF((DEFAULT_FOV - FOV) / 20.0f, 1.0f) * 0.1f;
	float dist = 0.55f;
	if (FOV < DEFAULT_FOV)
		dist += MinF((DEFAULT_FOV - FOV) / 35.0f, 1.0f) * 0.1f;
	pos += dist * ped->GetRight();
	CVector target = pos;
	CColPoint point;
	CEntity *entity = nil;
	if (CWorld::ProcessLineOfSight(
			pedPos, target, point, entity, true, false, false, false, false, false, false, false, false)) {
		pos = point.GetPoint();
		pos += 0.1f * point.GetNormal();
	}
	return pos;
}

// 27c088
void
CCam::Process_BehindCar(const CVector &cameraTarget, float targetOrientation, float, float)
{
	CVector Dist, TargetCoors;

	FOV = DEFAULT_FOV;
	if (!CamTargetEntity->IsVehicle())
		return;

	TargetCoors = cameraTarget;
	TargetCoors.z -= 0.2f;
	CA_MAX_DISTANCE = 9.95f;
	CA_MIN_DISTANCE = 8.5f;

	Dist = Source - TargetCoors;
	float Length = Dist.Magnitude2D();
	if (Length < 0.002f)
		Length = 0.002f;
	Beta = CGeneral::GetATanOfXY(TargetCoors.x - Source.x, TargetCoors.y - Source.y);
	if (Length > CA_MAX_DISTANCE) {
		Source.x = TargetCoors.x + Dist.x * (CA_MAX_DISTANCE / Length);
		Source.y = TargetCoors.y + Dist.y * (CA_MAX_DISTANCE / Length);
	} else if (Length < CA_MIN_DISTANCE) {
		Source.x = TargetCoors.x + Dist.x * (CA_MIN_DISTANCE / Length);
		Source.y = TargetCoors.y + Dist.y * (CA_MIN_DISTANCE / Length);
	}
	TargetCoors.z += 0.8f;

	Alpha = DEGTORAD(25.0f);
	Source.z = TargetCoors.z + CA_MAX_DISTANCE * Sin(Alpha);
	RotCamIfInFrontCar(TargetCoors, targetOrientation);
	m_cvecTargetCoorsForFudgeInter = TargetCoors;

	CVector OrigSource = Source;
	TheCamera.AvoidTheGeometry(OrigSource, m_cvecTargetCoorsForFudgeInter, Source, FOV);
	Front = TargetCoors - Source;
	ResetStatics = false;
	GetVectorsReadyForRsl();
}

// 27c368
void
CCam::Process_Fight_Cam(const CVector &cameraTarget, float targetOrientation, float, float)
{
	if (!CamTargetEntity->IsPed())
		return;

	FOV = DEFAULT_FOV;
	float BetaLeft, BetaRight, DeltaBetaLeft, DeltaBetaRight;
	float TargetCamHeight;
	CVector TargetCoors;

	Front = Source - cameraTarget;
	if (ResetStatics)
		Beta = CGeneral::GetATanOfXY(Front.x, Front.y);
	targetOrientation = CGeneral::LimitRadianAngle(targetOrientation);
	Beta = CGeneral::LimitRadianAngle(Beta);

	// Figure out Beta
	BetaLeft = targetOrientation - DEGTORAD(125.0f);
	BetaRight = targetOrientation + DEGTORAD(125.0f);
	DeltaBetaLeft = CGeneral::LimitRadianAngle(Beta - BetaLeft);
	DeltaBetaRight = CGeneral::LimitRadianAngle(Beta - BetaRight);

	if (ResetStatics) {
		if (Abs(DeltaBetaLeft) < Abs(DeltaBetaRight))
			m_fTargetBeta = BetaLeft;
		else
			m_fTargetBeta = BetaRight;
		m_fBufferedTargetOrientation = targetOrientation;
		m_fBufferedTargetOrientationSpeed = 0.0f;
		m_bCollisionChecksOn = true;
		BetaSpeed = 0.0f;
	} else if (CPad::GetPad(0)->WeaponJustDown()) {
		if (Abs(DeltaBetaLeft) < Abs(DeltaBetaRight))
			m_fTargetBeta = BetaLeft;
		else
			m_fTargetBeta = BetaRight;
	}

	WellBufferMe(m_fTargetBeta, &Beta, &BetaSpeed, 0.015f, 0.007f, true);
	Source = cameraTarget + 3.0f * CVector(Cos(Beta), Sin(Beta), 0.0f);
	Source.z += 1.0f;

	WellBufferMe(
		targetOrientation, &m_fBufferedTargetOrientation, &m_fBufferedTargetOrientationSpeed, 0.07f, 0.004f, true);
	TargetCoors =
		cameraTarget + 0.1f * CVector(Cos(m_fBufferedTargetOrientation), Sin(m_fBufferedTargetOrientation), 0.0f);

	TargetCamHeight =
		cameraTarget.z + MaxF(m_fPedBetweenCameraHeightOffset, m_fDimensionOfHighestNearCar) - Source.z + 1.0f;
	if (TargetCamHeight > m_fCamBufferedHeight)
		WellBufferMe(TargetCamHeight, &m_fCamBufferedHeight, &m_fCamBufferedHeightSpeed, 0.15f, 0.04f, false);
	else
		WellBufferMe(0.0f, &m_fCamBufferedHeight, &m_fCamBufferedHeightSpeed, 0.08f, 0.0175f, false);
	Source.z += m_fCamBufferedHeight;

	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	CVector OrigSource = Source;
	TheCamera.AvoidTheGeometry(OrigSource, TargetCoors, Source, FOV);
	Front = TargetCoors - Source;
	Front.Normalise();
	GetVectorsReadyForRsl();
	ResetStatics = false;
}

// 27c878
void
CCam::Process_Fixed(const CVector &cameraTarget, float, float, float)
{
	if (DirectionWasLooking != LOOKING_FORWARD)
		DirectionWasLooking = LOOKING_FORWARD;

	Source = m_cvecCamFixedModeSource;
	Front = cameraTarget - Source;
	Front.Normalise();
	m_cvecTargetCoorsForFudgeInter = cameraTarget;
	GetVectorsReadyForRsl();

	Up = CVector(0.0f, 0.0f, 1.0f);
	Up += m_cvecCamFixedModeUpOffSet;
	Up.Normalise();
	CVector Right = CrossProduct(Front, Up);
	Right.Normalise();
	Up = CrossProduct(Right, Front);

	FOV = DEFAULT_FOV;
}

// 27cb58
void
CCam::Process_FlyBy(const CVector &, float, float, float)
{
	CVector Left;
	float UpAngle = 0.0f;
	static float FirstFOVValue = 0.0f;
	static uint32 ArrayMarkerSource;
	static uint32 ArrayMarkerFront;
	static uint32 ArrayMarkerUp;
	static uint32 ArrayMarkerFOV;
	static float PsuedoFOV;

	if (TheCamera.m_bcutsceneFinished)
		return;

	Up = CVector(0.0f, 0.0f, 1.0f);
	if (!TheCamera.m_bStartingSpline) {
		m_fTimeElapsedFloat = 0.0f;
		m_uiFinishTime = TheCamera.m_arrPathArray[2]
							 .m_arr_PathData[10 * ((int)TheCamera.m_arrPathArray[2].m_arr_PathData[0] - 1) + 1] *
			1000.0f;
		TheCamera.m_bStartingSpline = true;
		ArrayMarkerSource = 11;
		ArrayMarkerFront = 11;
		ArrayMarkerUp = 5;
		ArrayMarkerFOV = 5;
		PsuedoFOV = FirstFOVValue = TheCamera.m_arrPathArray[0].m_arr_PathData[2];
	} else
		m_fTimeElapsedFloat = CCutsceneMgr::Instance()->GetCutsceneTimeInMilleseconds();

	uint32 uiTime = m_fTimeElapsedFloat;
	if (uiTime < m_uiFinishTime) {
		TheCamera.m_fPositionAlongSpline = (float)uiTime / m_uiFinishTime;

		while ((TheCamera.m_arrPathArray[2].m_arr_PathData[ArrayMarkerSource] -
				   TheCamera.m_arrPathArray[2].m_arr_PathData[1]) *
				1000.0f <=
			uiTime)
			ArrayMarkerSource += 10;
		FindSplinePathPositionVector(&Source, TheCamera.m_arrPathArray[2].m_arr_PathData, uiTime, ArrayMarkerSource);

		while ((TheCamera.m_arrPathArray[3].m_arr_PathData[ArrayMarkerFront] -
				   TheCamera.m_arrPathArray[3].m_arr_PathData[1]) *
				1000.0f <=
			uiTime)
			ArrayMarkerFront += 10;
		FindSplinePathPositionVector(&Front, TheCamera.m_arrPathArray[3].m_arr_PathData, uiTime, ArrayMarkerFront);

		while ((TheCamera.m_arrPathArray[1].m_arr_PathData[ArrayMarkerUp] -
				   TheCamera.m_arrPathArray[1].m_arr_PathData[1]) *
				1000.0f <=
			uiTime)
			ArrayMarkerUp += 4;
		FindSplinePathPositionFloat(&UpAngle, TheCamera.m_arrPathArray[1].m_arr_PathData, uiTime, ArrayMarkerUp);
		UpAngle = DEGTORAD(UpAngle) + HALFPI;
		Up.x = Cos(UpAngle);
		Up.z = Sin(UpAngle);

		while ((TheCamera.m_arrPathArray[0].m_arr_PathData[ArrayMarkerFOV] -
				   TheCamera.m_arrPathArray[0].m_arr_PathData[1]) *
				1000.0f <=
			uiTime)
			ArrayMarkerFOV += 4;
		FindSplinePathPositionFloat(&PsuedoFOV, TheCamera.m_arrPathArray[0].m_arr_PathData, uiTime, ArrayMarkerFOV);

		m_cvecTargetCoorsForFudgeInter = Front;
		Front = Front - Source;
		Front.Normalise();
		Left = CrossProduct(Up, Front);
		Up = CrossProduct(Front, Left);
		Up.Normalise();
	} else {
		// end
		ArrayMarkerSource = (TheCamera.m_arrPathArray[2].m_arr_PathData[0] - 1) * 10 + 1;
		ArrayMarkerFront = (TheCamera.m_arrPathArray[3].m_arr_PathData[0] - 1) * 10 + 1;
		ArrayMarkerUp = (TheCamera.m_arrPathArray[1].m_arr_PathData[0] - 1) * 4 + 1;
		ArrayMarkerFOV = (TheCamera.m_arrPathArray[0].m_arr_PathData[0] - 1) * 4 + 1;

		FindSplinePathPositionVector(&Source, TheCamera.m_arrPathArray[2].m_arr_PathData, uiTime, ArrayMarkerSource);
		FindSplinePathPositionVector(&Front, TheCamera.m_arrPathArray[3].m_arr_PathData, uiTime, ArrayMarkerFront);
		FindSplinePathPositionFloat(&UpAngle, TheCamera.m_arrPathArray[1].m_arr_PathData, uiTime, ArrayMarkerUp);
		UpAngle = DEGTORAD(UpAngle) + HALFPI;
		Up.x = Cos(UpAngle);
		Up.z = Sin(UpAngle);
		FindSplinePathPositionFloat(&PsuedoFOV, TheCamera.m_arrPathArray[0].m_arr_PathData, uiTime, ArrayMarkerFOV);
		TheCamera.m_fPositionAlongSpline = 1.0f;
		ArrayMarkerSource = 0;
		ArrayMarkerFront = 0;
		ArrayMarkerUp = 0;
		ArrayMarkerFOV = 0;

		m_cvecTargetCoorsForFudgeInter = Front;
		Front = Front - Source;
		Front.Normalise();
		Left = CrossProduct(Up, Front);
		Up = CrossProduct(Front, Left);
		Up.Normalise();
	}
	FOV = PsuedoFOV * 0.96f;
}

// 27d440
void
CCam::GetAlphaLimits(float *maxAlpha, float *minAlpha)
{
	CPlayerPed *player = (CPlayerPed *)CamTargetEntity;
	if (player->IsPed() && player->IsPlayer() &&
		(player->m_fAttachedCamMinAlpha != 0.0f || player->m_fAttachedCamMaxAlpha != 0.0f)) {
		*maxAlpha = player->m_fAttachedCamMaxAlpha;
		*minAlpha = player->m_fAttachedCamMinAlpha;
	} else {
		*maxAlpha = DEGTORAD(60.0f);
		*minAlpha = DEGTORAD(89.5f);
		if (Mode == MODE_HELICANNON_1STPERSON)
			*minAlpha = DEGTORAD(30.5f);
	}
}

void
CCam::Process_M16_1stPerson(const CVector &cameraTarget, float, float, float)
{
	static float TargetFOV = 0.0f;
	static float SpeedDamping = 0.9f;
	static float SpeedDampingNoInput = 0.5f;
	static float SpeedInput = 0.8f;

	if (Mode == MODE_CAMERA && CSpecialFX::bSnapShotActive) {
		RslCameraSetNearClipPlane(Scene.camera, 0.05f);
		return;
	}
	if (CamTargetEntity->IsPed()) {
		CVector TargetCoors;
		float MaxAlpha, MinAlpha;
		GetAlphaLimits(&MaxAlpha, &MinAlpha);
		float BetaInput = 0.0f, AlphaInput = 0.0f;
		float UpOffset = 0.1f;
		float BackOffset = 0.3f;
		bool isAttached = ((CPed *)CamTargetEntity)->IsPlayer() && ((CPed *)CamTargetEntity)->m_attachedTo;
		TargetCoors = cameraTarget;
		if (ResetStatics) {
			if (isAttached)
				Beta = 0.0f;
			else
				Beta = ((CPed *)CamTargetEntity)->m_fRotationCur + HALFPI;
			Alpha = 0.0f;
			REPLAY(if (!isAttached) TakeMouseView(VIEW_WALKING | VIEW_AIMING, &Beta, &Alpha);)
			m_fInitialPlayerOrientation = ((CPed *)CamTargetEntity)->m_fRotationCur + HALFPI;
			ResetStatics = false;
			m_bCollisionChecksOn = true;
			AlphaSpeed = 0.0f;
			BetaSpeed = 0.0f;
			FOVSpeed = 0.0f;
			TargetFOV = FOV;
		}

		if (Mode == MODE_SNIPER || Mode == MODE_CAMERA || Mode == MODE_47) {
			if (CPad::GetPad(0)->SniperZoomOut()) {
				FOV *= (255.0f * CTimer::GetTimeStep() + 10000.0f) / 10000.0f;
				FOVSpeed = 0.0f;
				TargetFOV = FOV;
			} else if (CPad::GetPad(0)->SniperZoomIn()) {
				FOV /= (255.0f * CTimer::GetTimeStep() + 10000.0f) / 10000.0f;
				FOVSpeed = 0.0f;
				TargetFOV = FOV;
			} else if (Abs(TargetFOV - FOV) > 0.5f)
				WellBufferMe(TargetFOV, &FOV, &FOVSpeed, 0.5f, 0.25f, false);
			else
				FOVSpeed = 0.0f;
			if (FOV > DEFAULT_FOV)
				FOV = DEFAULT_FOV;
			else if (Mode == MODE_CAMERA) {
				if (FOV < 4.8f)
					FOV = 4.8f;
			} else {
				if (FOV < 15.0f)
					FOV = 15.0f;
			}
			if (FindPlayerPed()->GetWeapon()->m_eWeaponType != WEAPONTYPE_BINOCULARS) // the binoculars
				TheCamera.m_mblur.BlurType = MOTION_BLUR_SNIPER;
		} else
			FOV = DEFAULT_FOV;

		float LookLeftRight, LookUpDown;
		LookLeftRight = -CPad::GetPad(0)->SniperModeLookLeftRight();
		LookUpDown = CPad::GetPad(0)->SniperModeLookUpDown();
		if (isAttached) {
			BetaInput = LookLeftRight / 128.0f;
			AlphaInput = LookUpDown / 128.0f;
			float b = Abs(BetaInput) * BetaInput;
			float a = Abs(AlphaInput) * AlphaInput;
			b *= Quotient(Quotient(0.56f, 14.0f), 80.0f);
			a *= Quotient(Quotient(0.48f, 14.0f), 80.0f);
			b *= FOV;
			a *= FOV;
			BetaInput = b * CTimer::GetTimeStep();
			AlphaInput = a * CTimer::GetTimeStep();
		} else {
			float ydir = 1.0f, xdir = 1.0f;
			if (LookLeftRight < 0.0f)
				xdir = -1.0f;
			if (LookUpDown < 0.0f)
				ydir = -1.0f;
			float b2 = LookLeftRight / 100.0f;
			float b = xdir / 100.0f;
			float b3 = LookLeftRight * b2;
			float a = ydir / 150.0f;
			float a2 = LookUpDown / 150.0f;
			float a3 = LookUpDown * a2;
			b *= b3;
			a *= a3;
			b *= Quotient(Quotient(0.8f, 14.0f), 80.0f);
			a *= 1.0f / 14.0f / 80.0f;
			b *= FOV;
			a *= FOV;
			BetaInput = b * CTimer::GetTimeStep();
			AlphaInput = a * CTimer::GetTimeStep();
		}
		float Damping = SpeedDamping;
		if (Abs(LookLeftRight) < 2.0f && Abs(LookUpDown) < 2.0f)
			Damping = SpeedDampingNoInput;
		Damping = Pow(Damping, CTimer::GetTimeStep());
		BetaSpeed = Damping * BetaSpeed + (1.0f - Damping) * BetaInput * SpeedInput;
		AlphaSpeed = Damping * AlphaSpeed + (1.0f - Damping) * AlphaInput * SpeedInput;
		Beta += BetaSpeed;
		Alpha += AlphaSpeed;
		REPLAY(MouseTurns(FOV, &Beta, &Alpha);)

		if (!isAttached) {
			Beta = CGeneral::LimitRadianAngle(Beta);
			if (Beta < 0.0f)
				Beta += TWOPI;
		}
		if (Alpha > MaxAlpha)
			Alpha = MaxAlpha;
		else if (Alpha < -MinAlpha)
			Alpha = -MinAlpha;

		CPed *TargetPed = (CPed *)CamTargetEntity;
		if (TargetPed->bIsDucking)
			BackOffset = 0.8f;
		if (isAttached) {
			CMatrix mat, rot;

			TargetPed->PositionAttachedPed();
			TargetPed->GetMatrix().UpdateRW();
			TargetPed->UpdateRslNode();
			TargetPed->UpdateRslTAnim();
			CVector HeadPos(0.0f, 0.0f, 0.0f);
			((CPed *)CamTargetEntity)->m_pedIK.GetComponentPosition(HeadPos, PED_HEAD);
			Source = HeadPos;
			Source += UpOffset * CamTargetEntity->GetUp();
			Source -= BackOffset * CamTargetEntity->GetForward();

			if (TargetPed->m_attachRotStep >= PI)
				Beta = CGeneral::LimitRadianAngle(Beta);
			else if (Beta > TargetPed->m_attachRotStep) {
				Beta = TargetPed->m_attachRotStep;
				CAutomobile *heli = (CAutomobile *)TargetPed->m_attachedTo;
				if (heli->IsVehicle() && heli->IsCar() && heli->IsRealHeli() && heli->m_fHeliOrientation > 0.0f) {
					float heliOrient = heli->m_fHeliOrientation + CTimer::GetTimeStep() * 0.01f;
					if (heliOrient < 0.0f)
						heliOrient += TWOPI;
					else if (heliOrient > TWOPI)
						heliOrient -= TWOPI;
					((CAutomobile *)TargetPed->m_attachedTo)->SetHeliOrientation(heliOrient);
				}
			} else if (Beta < -TargetPed->m_attachRotStep) {
				Beta = -TargetPed->m_attachRotStep;
				CAutomobile *heli = (CAutomobile *)TargetPed->m_attachedTo;
				if (heli->IsVehicle() && heli->IsCar() && heli->IsRealHeli() && heli->m_fHeliOrientation > 0.0f) {
					float heliOrient = heli->m_fHeliOrientation - CTimer::GetTimeStep() * 0.01f;
					if (heliOrient < 0.0f)
						heliOrient += TWOPI;
					else if (heliOrient > TWOPI)
						heliOrient -= TWOPI;
					((CAutomobile *)TargetPed->m_attachedTo)->SetHeliOrientation(heliOrient);
				}
			}

			mat = TargetPed->m_attachedTo->GetMatrix();
			rot.SetRotateX(Alpha);
			switch (TargetPed->m_attachType) {
			case CPed::LOCALDIR_FRONT: rot.RotateZ(Beta); break;
			case CPed::LOCALDIR_LEFT: rot.RotateZ(Beta + HALFPI); break;
			case CPed::LOCALDIR_BACK: rot.RotateZ(Beta + PI); break;
			case CPed::LOCALDIR_RIGHT: rot.RotateZ(Beta + -HALFPI); break;
			}
			mat *= rot;
			Front = mat.GetForward();
			Up = mat.GetUp();
			TargetCoors = Source + 3.0f * Front;
			RslCameraSetNearClipPlane(Scene.camera, 0.05f);
			float Rotation = CGeneral::GetATanOfXY(Front.x, Front.y) - HALFPI;
			((CPed *)TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
			((CPed *)TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
		} else {
			TargetPed->GetMatrix().UpdateRW();
			CamTargetEntity->UpdateRslNode();
			CamTargetEntity->UpdateRslTAnim();
			CVector HeadPos(0.0f, 0.0f, 0.0f);
			((CPed *)CamTargetEntity)->m_pedIK.GetComponentPosition(HeadPos, PED_HEAD);
			Source = HeadPos;
			Source.z += UpOffset;
			TargetCoors = Source + 3.0f * CVector(Cos(Beta) * Cos(Alpha), Sin(Beta) * Cos(Alpha), Sin(Alpha));
			Front = TargetCoors - Source;
			Front.Normalise();
			if (((CPed *)CamTargetEntity)->bIsDucking) {
				Source.x -= 0.5f * CamTargetEntity->GetForward().x;
				Source.y -= 0.5f * CamTargetEntity->GetForward().y;
				Source.x -= 0.18f * CamTargetEntity->GetRight().x;
				Source.y -= 0.18f * CamTargetEntity->GetRight().y;
			} else {
				Source.x -= Front.x * BackOffset;
				Source.y -= Front.y * BackOffset;
			}
		}
		float Rotation = CGeneral::GetATanOfXY(Front.x, Front.y) - HALFPI;
		((CPed *)TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
		((CPed *)TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
	}

	CPlayerPed *player = FindPlayerPed();
	if (player && player->m_attachedTo)
		Source += 0.3f * Front;
	if (CGame::currArea != AREA_MAIN_MAP && CGame::currArea != AREA_MALL)
		RslCameraSetNearClipPlane(Scene.camera, 0.05f);
	else
		RslCameraSetNearClipPlane(Scene.camera, 0.125f);

	CVector start = Source;
	Source -= 0.4f * Front;
	CColPoint point;
	CEntity *entity = nil;
	CVector target = Source + 10.0f * Front;
	int i = 0;
	do {
		if (!CWorld::ProcessLineOfSight(
				start, Source, point, entity, true, false, false, false, false, false, true, false, false))
			break;
		start = Source;
		Source = point.GetPoint();
		Source += 0.11f * point.GetNormal();
	} while (++i != 2);
	ShrinkCamUntilItFits(0.1f);
	Front = target - Source;
	Front.Normalise();
	REPLAY(SeeMouseView(VIEW_AIMING, Front);)
	GetVectorsReadyForRsl();
}

// 27e610
void
CCam::Process_Player_Fallen_Water(const CVector &cameraTarget, float, float, float)
{
	TheCamera.m_uiTransitionState = 0;
	FOV = DEFAULT_FOV;
	Source = m_vecLastAboveWaterCamPosition;
	Source.z = m_vecLastAboveWaterCamPosition.z + 4.0f;
	Front = cameraTarget - Source;
	Front.Normalise();
	GetVectorsReadyForRsl();
}

// 27e738
void
CCam::Process_SpecialFixedForSyphon(const CVector &cameraTarget, float, float, float)
{
	Source = m_cvecCamFixedModeSource;
	m_cvecTargetCoorsForFudgeInter = cameraTarget;
	m_cvecTargetCoorsForFudgeInter.z += m_fSyphonModeTargetZOffSet;
	Front = cameraTarget - Source;
	CVector OrigSource = Source;
	TheCamera.AvoidTheGeometry(OrigSource, m_cvecTargetCoorsForFudgeInter, Source, FOV);
	Front.z += m_fSyphonModeTargetZOffSet;
	GetVectorsReadyForRsl();
	Up += m_cvecCamFixedModeUpOffSet;
	Up.Normalise();
	CVector Left = CrossProduct(Up, Front);
	Left.Normalise();
	Front = CrossProduct(Left, Up);
	Front.Normalise();
	FOV = DEFAULT_FOV;
}

// 27ea40
bool
CCam::Process_WheelCam(const CVector &, float, float, float)
{
	CVector Right, NewUp, WheelPos;
	float Roll = 0.0f;

	FOV = DEFAULT_FOV;
	if (CamTargetEntity->IsPed()) {
		Source = Multiply3x3(CamTargetEntity->GetMatrix(), CVector(-0.3f, -0.5f, 0.1f));
		Source += CamTargetEntity->GetPosition();
		Front = CVector(1.0f, 0.0f, 0.0f);
	} else {
		WheelPos = CamTargetEntity->GetColModel()->boundingBox.min;
		WheelPos.x -= fWheelCamCarXOffset;
		WheelPos.y = -2.3f;
		WheelPos.z = 0.3f;
		Source = CamTargetEntity->GetMatrix() * WheelPos;
		Front = CamTargetEntity->GetForward();
	}

	if (CamTargetEntity->IsVehicle() &&
		(((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
			((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE)) {
		Right = CamTargetEntity->GetRight();
		NewUp = CamTargetEntity->GetUp();
		WheelPos.x = -1.55f;
		Source = CamTargetEntity->GetMatrix() * WheelPos;
	} else if (CamTargetEntity->IsVehicle() &&
		(((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_BOAT ||
			((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_JETSKI)) {
		NewUp = CVector(0.0f, 0.0f, 1.0f);
		Right = CrossProduct(Front, NewUp);
		Right.Normalise();
		NewUp = CrossProduct(Right, Front);
		NewUp.Normalise();
		CVector BoatCamPos(0.0f, 0.0f, 0.0f);
		if (((CVehicle *)CamTargetEntity)->pDriver) {
			((CVehicle *)CamTargetEntity)->pDriver->m_pedIK.GetComponentPosition(BoatCamPos, PED_HEAD);
			BoatCamPos += CTimer::GetTimeStep() * ((CVehicle *)CamTargetEntity)->m_vecMoveSpeed;
			BoatCamPos += vecWheelCamBoatOffset.x * Right;
			BoatCamPos += vecWheelCamBoatOffset.y * CamTargetEntity->GetForward();
			BoatCamPos.z += vecWheelCamBoatOffset.z;
			if (CamTargetEntity->GetModelIndex() == MI_PREDATOR) {
				BoatCamPos += vecWheelCamBoatOffsetAlt.x * Right;
				BoatCamPos += vecWheelCamBoatOffsetAlt.y * CamTargetEntity->GetForward();
				BoatCamPos.z += vecWheelCamBoatOffsetAlt.z;
			}
			Source = BoatCamPos;
		} else
			Source.z += 2.0f * vecWheelCamBoatOffset.z;
	} else if (CamTargetEntity->IsVehicle() && ((CVehicle *)CamTargetEntity)->GetVehicleType() == VEHICLE_TYPE_BIKE) {
		Right = CamTargetEntity->GetRight();
		NewUp = CVector(0.0f, 0.0f, 1.0f);
		Front = CrossProduct(NewUp, Right);
		Front.Normalise();
		Right = CrossProduct(Front, NewUp);
		Right.Normalise();
		WheelPos.x += fWheelCamCarXOffset - fWheelCamBikeXOffset;
		Source = CamTargetEntity->GetPosition();
		Source += WheelPos.x * CamTargetEntity->GetRight();
		Source += WheelPos.y * Front;
		Source += WheelPos.z * NewUp;
	} else {
		NewUp = CVector(0.0f, 0.0f, 1.0f);
		Right = CrossProduct(Front, NewUp);
		Right.Normalise();
		NewUp = CrossProduct(Right, Front);
		NewUp.Normalise();
	}

	Roll = Cos((CTimer::GetTimeInMilliseconds() & 0x1FFFF) / (float)0x20000 * TWOPI);
	Roll *= 0.4f;
	Up = Cos(Roll) * NewUp + Sin(Roll) * Right;

	bool Visible = true;
	CColPoint point;
	CEntity *entity = nil;
	CWorld::pIgnoreEntity = CamTargetEntity;
	if (CWorld::ProcessLineOfSight(Source, CamTargetEntity->GetPosition(), point, entity, true, false, false, true,
			false, false, true, false, false))
		Visible = false;
	CWorld::pIgnoreEntity = nil;
	return Visible;
}

// 27f698
bool
CCam::ProcessArrestCamOne()
{
	CVector CamSource, TargetPos;
	bool foundPos = false;
	CPed *cop = nil;
	int ArrestModes[5] = { -1, -1, -1, -1, -1 };

	FOV = 45.0f;
	if (ResetStatics) {
		CPed *targetPed;
		nUsingWhichCamera = 0;
		if (TheCamera.pTargetEntity->IsPed()) {
			targetPed = (CPed *)TheCamera.pTargetEntity;
			targetPed->m_pedIK.GetComponentPosition(TargetPos, PED_MID);
			if (FindPlayerPed() && FindPlayerPed()->m_pArrestingCop)
				cop = FindPlayerPed()->m_pArrestingCop;
			if (cop && CGeneral::GetRandomNumberInRange(0.0f, 1.0f) > 0.5f) {
				ArrestModes[0] = ARRESTCAM_OVERSHOULDER;
				ArrestModes[1] = ARRESTCAM_ALONGGROUND;
				ArrestModes[2] = ARRESTCAM_OVERSHOULDER;
				ArrestModes[3] = ARRESTCAM_LAMPPOST;
			} else {
				ArrestModes[0] = ARRESTCAM_ALONGGROUND;
				ArrestModes[1] = ARRESTCAM_OVERSHOULDER;
				ArrestModes[2] = ARRESTCAM_LAMPPOST;
			}
		} else if (TheCamera.pTargetEntity->IsVehicle()) {
			CVehicle *targetVehicle = (CVehicle *)TheCamera.pTargetEntity;
			if (targetVehicle->pDriver && targetVehicle->pDriver->IsPlayer()) {
				targetPed = targetVehicle->pDriver;
				targetPed->m_pedIK.GetComponentPosition(TargetPos, PED_MID);
			} else {
				targetPed = nil;
				TargetPos = targetVehicle->GetPosition();
			}
			if (FindPlayerPed() && FindPlayerPed()->m_pArrestingCop)
				cop = FindPlayerPed()->m_pArrestingCop;
			if (cop && CGeneral::GetRandomNumberInRange(0.0f, 1.0f) > 0.65f) {
				ArrestModes[0] = ARRESTCAM_OVERSHOULDER;
				ArrestModes[1] = ARRESTCAM_LAMPPOST;
				ArrestModes[2] = ARRESTCAM_ALONGGROUND;
				ArrestModes[3] = ARRESTCAM_OVERSHOULDER;
			} else {
				ArrestModes[0] = ARRESTCAM_LAMPPOST;
				ArrestModes[1] = ARRESTCAM_ALONGGROUND;
				ArrestModes[2] = ARRESTCAM_OVERSHOULDER;
			}
		} else
			return false;

		for (int i = 0; nUsingWhichCamera == 0 && i < 5 && ArrestModes[i] > 0; i++) {
			switch (ArrestModes[i]) {
			case ARRESTCAM_OVERSHOULDER:
				if (cop) {
					foundPos = GetLookOverShoulderPos(TheCamera.pTargetEntity, cop, TargetPos, CamSource);
					pStoredCopPed = cop;
					cop = nil;
				} else if (targetPed) {
					for (int j = 0; j < targetPed->m_numNearPeds; j++) {
						CPed *nearPed = targetPed->m_nearPeds[j];
						if (nearPed->GetPedState() == PED_ARREST_PLAYER)
							foundPos = GetLookOverShoulderPos(TheCamera.pTargetEntity, nearPed, TargetPos, CamSource);
						if (foundPos) {
							pStoredCopPed = targetPed->m_nearPeds[j];
							break;
						}
					}
				}
				break;
			case ARRESTCAM_ALONGGROUND:
				if (cop) {
					foundPos = GetLookAlongGroundPos(TheCamera.pTargetEntity, cop, TargetPos, CamSource);
					pStoredCopPed = cop;
					cop = nil;
				} else if (targetPed) {
					for (int j = 0; j < targetPed->m_numNearPeds; j++) {
						CPed *nearPed = targetPed->m_nearPeds[j];
						if (nearPed->GetPedState() == PED_ARREST_PLAYER)
							foundPos = GetLookAlongGroundPos(TheCamera.pTargetEntity, nearPed, TargetPos, CamSource);
						if (foundPos) {
							pStoredCopPed = targetPed->m_nearPeds[j];
							break;
						}
					}
				}
				break;
			case ARRESTCAM_LAMPPOST:
				foundPos = GetLookFromLampPostPos(TheCamera.pTargetEntity, cop, TargetPos, CamSource);
				break;
			}

			if (foundPos) {
				if (pStoredCopPed)
					pStoredCopPed->RegisterReference((CEntity **)&pStoredCopPed);
				nUsingWhichCamera = ArrestModes[i];
				if (ArrestModes[i] == ARRESTCAM_ALONGGROUND) {
					float rnd = CGeneral::GetRandomNumberInRange(0.0f, 5.0f);
					if (rnd < 1.0f)
						nUsingWhichCamera = ARRESTCAM_ALONGGROUND;
					else if (rnd < 2.0f)
						nUsingWhichCamera = ARRESTCAM_ALONGGROUND_RIGHT;
					else if (rnd < 3.0f)
						nUsingWhichCamera = ARRESTCAM_ALONGGROUND_RIGHT_UP;
					else if (rnd < 4.0f)
						nUsingWhichCamera = ARRESTCAM_ALONGGROUND_LEFT;
					else
						nUsingWhichCamera = ARRESTCAM_ALONGGROUND_LEFT_UP;
				}
			} else
				pStoredCopPed = nil;
		}

		Source = CamSource;
		CVector OrigSource = Source;
		TheCamera.AvoidTheGeometry(OrigSource, TargetPos, Source, FOV);
		Front = TargetPos - Source;
		Front.Normalise();
		Up = CVector(0.0f, 0.0f, 1.0f);
		CVector Right = CrossProduct(Front, Up);
		Right.Normalise();
		Up = CrossProduct(Right, Front);
		if (nUsingWhichCamera != 0)
			ResetStatics = false;
		return true;
	}

	if (TheCamera.pTargetEntity->IsPed()) {
		((CPed *)TheCamera.pTargetEntity)->m_pedIK.GetComponentPosition(TargetPos, PED_MID);
	} else if (TheCamera.pTargetEntity->IsVehicle()) {
		if (((CVehicle *)TheCamera.pTargetEntity)->pDriver &&
			((CVehicle *)TheCamera.pTargetEntity)->pDriver->IsPlayer())
			((CVehicle *)TheCamera.pTargetEntity)->pDriver->m_pedIK.GetComponentPosition(TargetPos, PED_MID);
		else
			TargetPos = TheCamera.pTargetEntity->GetPosition();
	} else
		return false;

	if (nUsingWhichCamera == ARRESTCAM_OVERSHOULDER && pStoredCopPed) {
		foundPos = GetLookOverShoulderPos(TheCamera.pTargetEntity, pStoredCopPed, TargetPos, CamSource);
		float newZ = Source.z + ARRESTCAM_S_ROTATION_UP * CTimer::GetTimeStep();
		if (newZ < CamSource.z)
			CamSource.z = newZ;
	} else if (nUsingWhichCamera >= ARRESTCAM_ALONGGROUND_RIGHT && nUsingWhichCamera <= ARRESTCAM_ALONGGROUND_LEFT_UP) {
		CamSource = Source;
		Front = TargetPos - Source;
		Front.Normalise();
		Up = CVector(0.0f, 0.0f, 1.0f);
		CVector Right = CrossProduct(Front, Up);
		Right.Normalise();
		if (nUsingWhichCamera == ARRESTCAM_ALONGGROUND_LEFT || nUsingWhichCamera == ARRESTCAM_ALONGGROUND_LEFT_UP)
			Right *= -1.0f;
		if (CWorld::TestSphereAgainstWorld(Source + Right * 0.5f, 0.4f, TheCamera.pTargetEntity, true, true, false,
				true, false, true, false, false) == nil) {
			foundPos = true;
			CamSource += CTimer::GetTimeStep() * (ARRESTCAM_ROTATION_SPEED * Right);
			if (nUsingWhichCamera == ARRESTCAM_ALONGGROUND_RIGHT_UP ||
				nUsingWhichCamera == ARRESTCAM_ALONGGROUND_LEFT_UP) {
				CamSource.z += ARRESTCAM_ROTATION_UP * CTimer::GetTimeStep();
			} else {
				bool found = false;
				float ground = CWorld::FindGroundZFor3DCoord(CamSource.x, CamSource.y, CamSource.z, &found);
				if (found)
					CamSource.z = ground + ARRESTDIST_ABOVE_GROUND;
			}
		}
	} else if (nUsingWhichCamera == ARRESTCAM_LAMPPOST) {
		CamSource = Source;
		Front = TargetPos - CamSource;
		Front.z = 0.0f;
		Front.Normalise();
		Up = CVector(0.0f, 0.0f, 1.0f);
		CVector Right = CrossProduct(Front, Up);
		Right.Normalise();
		Front = TargetPos - CamSource + ARRESTCAM_LAMPPOST_ROTATEDIST * Right;
		Front.z = 0.0f;
		Front.Normalise();
		if (CWorld::TestSphereAgainstWorld(CamSource + Front * 0.5f, 0.4f, TheCamera.pTargetEntity, true, true, false,
				true, false, true, false, false) == nil) {
			foundPos = true;
			CamSource += CTimer::GetTimeStep() * (ARRESTCAM_LAMPPOST_TRANSLATE * Front);
		}
	}

	if (foundPos) {
		Source = CamSource;
		CVector OrigSource = Source;
		TheCamera.AvoidTheGeometry(OrigSource, TargetPos, Source, FOV);
		Front = TargetPos - Source;
		Front.Normalise();
		Up = CVector(0.0f, 0.0f, 1.0f);
		CVector Right = CrossProduct(Front, Up);
		Right.Normalise();
		Up = CrossProduct(Right, Front);
	} else {
		CVector OrigSource = Source;
		TheCamera.AvoidTheGeometry(OrigSource, TargetPos, Source, FOV);
	}
	return true;
}

// 2809b0
bool
CCam::ProcessArrestCamTwo()
{
	CPed *player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	float Dist = 11.5f;

	if (ResetStatics) {
		ResetStatics = false;

		CVector TargetCoors, Delta, OtherSource;
		if (&TheCamera.Cams[TheCamera.ActiveCam] == this)
			OtherSource = TheCamera.Cams[(uint32)(TheCamera.ActiveCam + 1) % 2].Source;
		else
			OtherSource = TheCamera.Cams[TheCamera.ActiveCam].Source;

		for (int i = 0; i <= 1; i++) {
			FOV = 60.0f;
			int Dir = i == 0 ? 1 : -1;
			TargetCoors = player->GetPosition();
			Delta = TargetCoors - OtherSource;
			float angle = CGeneral::GetATanOfXY(Delta.x, Delta.y);
			Beta = angle;
			float BetaOffset = DEGTORAD(Dir * 80);
			Source = TargetCoors + Dist * CVector(Cos(Beta + BetaOffset), Sin(Beta + BetaOffset), 0.0f);

			CVector ToCamera = Source - TargetCoors;
			ToCamera.Normalise();
			TargetCoors.x += ToCamera.x * 0.4f;
			TargetCoors.y += ToCamera.y * 0.4f;
			if (CWorld::GetIsLineOfSightClear(Source, TargetCoors, true, true, false, true, false, true, true, false)) {
				TargetCoors.x -= ToCamera.x * 0.8f;
				TargetCoors.y -= ToCamera.y * 0.8f;
				TargetCoors.z += 2.2f;
				Source.z += 5.5f;
				m_cvecTargetCoorsForFudgeInter = TargetCoors;
				Front = TargetCoors - Source;
				ResetStatics = false;
				GetVectorsReadyForRsl();
				return true;
			}
		}
		return false;
	}
	return true;
}

// 280e28
void
CCam::Process_AimWeapon(const CVector &cameraTarget, float, float, float)
{
	static CVector LockPos(0.0f, 0.0f, 0.0f);

	if (!CamTargetEntity->IsPed() || !((CPed *)CamTargetEntity)->IsPlayer())
		return;

	CPed *player = (CPed *)CamTargetEntity;
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(player->GetWeapon()->m_eWeaponType);
	int32 type = AIMCAM_GUN;
	if (player->GetWeapon()->IsTypeMelee())
		type = AIMCAM_MELEE;
	if (player == FindPlayerPed() && IsAimingFromVehicle(FindPlayerPed()))
		type = AIMCAM_VEHICLE;
	float TargetFOV = DEFAULT_FOV;
	if (player->GetWeapon()->m_eWeaponType == WEAPONTYPE_RUGER || player->GetWeapon()->m_eWeaponType == WEAPONTYPE_M4)
		TargetFOV = 50.0f;

	if (TheCamera.m_uiTransitionState == 0) {
		if (ResetStatics)
			FOV = TargetFOV;
		else if (FOV + CTimer::GetTimeStep() < TargetFOV)
			FOV += CTimer::GetTimeStep();
		else if (FOV - CTimer::GetTimeStep() > TargetFOV)
			FOV -= CTimer::GetTimeStep();
		else
			FOV = TargetFOV;
	}

	float AlphaOffset, BetaOffset;
	if (weaponInfo->m_eWeaponFire == WEAPON_FIRE_MELEE) {
		float TargetAlpha = 3.0f;
		float TargetBeta = 20.0f;
		if (ResetStatics) {
			gAimWeaponMeleeAlpha = TargetAlpha;
			gAimWeaponMeleeBeta = TargetBeta;
			gAimWeaponMeleeZ = 0.0f;
		} else if (TheCamera.m_uiTransitionState == 0) {
			float f = Pow(0.96f, CTimer::GetTimeStep());
			gAimWeaponMeleeAlpha = f * gAimWeaponMeleeAlpha + (1.0f - f) * TargetAlpha;
			gAimWeaponMeleeBeta = f * gAimWeaponMeleeBeta + (1.0f - f) * TargetBeta;
			gAimWeaponMeleeZ = f * gAimWeaponMeleeZ;
		}
		AlphaOffset = gAimWeaponMeleeAlpha;
		BetaOffset = gAimWeaponMeleeBeta;
		AlphaOffset = DEGTORAD(AlphaOffset);
		BetaOffset = DEGTORAD(BetaOffset);
	} else {
		float HalfFOV = DEGTORAD(FOV) * 0.5f;
		float offset = (TheCamera.m_f3rdPersonCHairMultX - 0.5f) * 2.0f;
		BetaOffset = Atan(offset * Tan(HalfFOV));
		offset = (0.5f - TheCamera.m_f3rdPersonCHairMultY) * 2.0f;
#ifndef LCS_PC
		//! GUESS: written back to where it came from: leaves no instruction, only their order, from which it is
		//! inferred
		{
			float fov = FOV;
			FOV = fov;
		}
#endif
		float aspect = CDraw::GetAspectRatio();
		float tangent = Tan(HalfFOV);
		float invAspect = 1.0f / aspect;
		//! GUESS: an empty macro, inferred from the order of the instructions
		do {
		} while (0);
		AlphaOffset = Atan(offset * invAspect * tangent);
		gAimWeaponMeleeZ = 0.0f;
	}

	if (ResetStatics) {
		Rotating = false;
		m_bCollisionChecksOn = true;
		AlphaSpeed = 0.0f;
		BetaSpeed = 0.0f;
		Alpha = gAimCamData[type].alphaStart;
		if (player->m_pPointGunAt == nil)
			Beta = player->m_fRotationCur - HALFPI + BetaOffset;
	}

	CVector TargetCoors = cameraTarget;
	float HeightDiff = TargetCoors.z;
	CVector unused2(0.0f, 0.0f, 0.0f);
	TargetCoors = GetFreeAimPositionAbovePlayer(player);
	if (m_bResetAimTarget) {
		m_vecAimTarget = TargetCoors;
		m_bResetAimTarget = false;
	}
	REPLAY(GoAlongWithAim(&m_vecAimTarget);)
	if (!FindPlayerPed() || !FindPlayerPed()->bForcedFreeAim || !FindPlayerPed()->m_attachedTo) {
		float f = MinF((TargetCoors - m_vecAimTarget).Magnitude() * 0.2f, 1.0f);
		TargetCoors = (1.0f - f) * m_vecAimTarget + f * TargetCoors;
	}
	m_vecAimTarget = TargetCoors;
	HeightDiff = TargetCoors.z - HeightDiff;

	if (player->m_pPointGunAt) {
		CVector AimPos(0.0f, 0.0f, 0.0f);
		if (player->m_pPointGunAt->IsPed() && weaponInfo->m_eWeaponFire != WEAPON_FIRE_MELEE)
			((CPed *)player->m_pPointGunAt)->m_pedIK.GetComponentPosition(AimPos, PED_MID);
		else
			AimPos = player->m_pPointGunAt->GetPosition();
		if (weaponInfo->m_eWeaponFire == WEAPON_FIRE_MELEE)
			AimPos.z += AIMWEAPON_MELEE_TARGETZ * HeightDiff;

		if ((player->GetPedState() == PED_AIM_GUN || player->GetPedState() == PED_UNK_50) &&
			player->m_pPointGunAt->Is7()) {
			if (ResetStatics)
				LockPos = AimPos;
			else {
				float f = Pow(0.9f, CTimer::GetTimeStep());
				LockPos = f * LockPos + (1.0f - f) * AimPos;
			}
		} else if (ResetStatics || player->GetPedState() != PED_FIGHT)
			LockPos = AimPos;
		else {
			float f = Pow(0.9f, CTimer::GetTimeStep());
			LockPos = f * LockPos + (1.0f - f) * AimPos;
		}

		REPLAY(const bool AtOnce = IsMouseUsed() && ((CPlayerPed *)player)->GetFreeAim(); if (AtOnce) LockPos = AimPos;)
		CVector ToTarget = LockPos - TargetCoors;
		REPLAY(LookAlongAim(&ToTarget);)
		float TargetBeta = ToTarget.Heading();
		TargetBeta -= HALFPI;
		float TargetAlpha = 0.0f;
		TargetAlpha = Atan2(ToTarget.z, ToTarget.Magnitude2D());
		if (weaponInfo->m_eWeaponFire == WEAPON_FIRE_MELEE)
			TargetAlpha *= Cos(BetaOffset);
		else {
			CVector ToSource = TargetCoors - Source;
			float Dist = ToTarget.Magnitude();
			float ratio = Min(ToSource.Magnitude(), gAimCamData[type].distBase) + Dist;
			ratio /= Dist;
			AlphaOffset *= ratio;
			BetaOffset *= ratio;
		}
		if (player != FindPlayerPed() || !FindPlayerPed()->GetFreeAim()) {
			TargetBeta += BetaOffset;
			TargetAlpha -= AlphaOffset;
		}
		if (TargetAlpha < -PI)
			TargetAlpha += TWOPI;
		else if (TargetAlpha > PI)
			TargetAlpha -= TWOPI;

		float Speed = CTimer::GetTimeStep() * 0.1f;
		float Delta;
		if (ResetStatics)
			Speed = 1000.0f;
		REPLAY(if (AtOnce) Speed = 1000.0f;)

		Delta = TargetAlpha - Alpha;
		if (Abs(Delta) < Speed)
			Alpha = TargetAlpha;
		else if (Delta < 0.0f)
			Alpha -= Speed;
		else
			Alpha += Speed;

		if (TargetBeta - Beta > PI)
			TargetBeta -= TWOPI;
		else if (TargetBeta - Beta < -PI)
			TargetBeta += TWOPI;
		Delta = TargetBeta - Beta;
		if (Abs(Delta) < Speed)
			Beta = TargetBeta;
		else if (Delta < 0.0f)
			Beta -= Speed;
		else
			Beta += Speed;
		AlphaSpeed = 0.0f;
		BetaSpeed = 0.0f;
	} else {
		float LookLeftRight = -CPad::GetPad(0)->SniperModeLookLeftRight();
		float LookUpDown = CPad::GetPad(0)->SniperModeLookUpDown();
		float BetaInput = AIMWEAPON_STICK_SENS * AIMWEAPON_STICK_SENS * Abs(LookLeftRight) * LookLeftRight;
		float AlphaInput = AIMWEAPON_STICK_SENS * AIMWEAPON_STICK_SENS * Abs(LookUpDown) * LookUpDown;
		BetaInput *= 1.0f / 14.0f / 80.0f;
		AlphaInput *= Quotient(Quotient(0.6f, 14.0f), 80.0f);
		BetaInput *= FOV;
		AlphaInput *= FOV;
		float AlphaSpeedInput = AlphaInput * CTimer::GetTimeStep();
		float BetaSpeedInput = BetaInput * CTimer::GetTimeStep();
		float Damping = AIMWEAPON_STICK_DAMPING;
		if (Abs(LookLeftRight) < 2.0f && Abs(LookUpDown) < 2.0f)
			Damping = AIMWEAPON_STICK_DAMPING_NOINPUT;
		Damping = Pow(Damping, CTimer::GetTimeStep());
		BetaSpeed = Damping * BetaSpeed + (1.0f - Damping) * BetaSpeedInput;
		AlphaSpeed = Damping * AlphaSpeed + (1.0f - Damping) * AlphaSpeedInput;
		Beta += BetaSpeed;
		Alpha += AlphaSpeed;
		REPLAY(MouseTurns(FOV, &Beta, &Alpha);)
	}

	Beta = CGeneral::LimitRadianAngle(Beta);
	if (Beta < 0.0f)
		Beta += TWOPI;
	if (!FindPlayerPed()->GetFreeAim()) {
		if (Alpha > gAimCamData[type].alphaMax)
			Alpha = gAimCamData[type].alphaMax;
		else if (Alpha < -gAimCamData[type].alphaMin)
			Alpha = -gAimCamData[type].alphaMin;
	}

	float Dist = gAimCamData[type].distBase;
	if (Alpha > 0.0f) {
		float DistAlpha = gAimCamData[type].alphaMult * Alpha;
		Dist += gAimCamData[type].distAlpha * Cos(MinOp(DistAlpha, HALFPI));
	} else
		Dist += gAimCamData[type].distAlpha * Cos(Alpha);

	Front = CVector(-Cos(Beta) * Cos(Alpha), -Sin(Beta) * Cos(Alpha), Sin(Alpha));
	REPLAY(SeeMouseView(VIEW_AIMING, Front);)
	Source = TargetCoors - Dist * Front;
	m_cvecTargetCoorsForFudgeInter = TargetCoors;

	CColPoint colPoint;
	CEntity *entity = nil;
	CWorld::pIgnoreEntity = CamTargetEntity;
	if (CWorld::ProcessLineOfSight(
			TargetCoors, Source, colPoint, entity, true, true, true, true, false, false, true, false, false)) {
		if (player->GetPedState() == PED_FIGHT) {
			// something is between the camera and the player: go up, then look at a point in front of the player
			CVector Delta = Source - TargetCoors;
			float Length = Delta.Magnitude();
			int32 i = 40;
			while (i) {
				Source.z += 0.2f;
				if (i < 20)
					Source.z += 0.3f;
				if (i < 10)
					Source.z += 0.5f;
				Delta = Source - TargetCoors;
				Delta.Normalise();
				Delta *= Length + 0.5f;
				Source = TargetCoors + Delta;
				if (!CWorld::ProcessLineOfSight(TargetCoors, Source, colPoint, entity, true, true, true, true, false,
						false, true, false, false))
					break;
				if (DotProduct(colPoint.GetNormal(), CVector(0.0f, 0.0f, -1.0f)) > 0.866f) {
					Source = colPoint.GetPoint() + colPoint.GetNormal() * 0.1f;
					break;
				}
				i--;
				if (i < 10)
					Length *= 0.8f;
			}
			Delta = cameraTarget - Source;
			float Dist2 = Delta.Magnitude();
			Delta *= 1.0f / Dist2;
			CVector Right = CrossProduct(Delta, CamTargetEntity->GetForward());
			CVector Ahead = CrossProduct(Right, Delta);
			CVector ScaledAhead = Dist2 * Tan(DEGTORAD(FOV) * 0.375f) * Ahead;
			float MaxAhead = DotProduct(CamTargetEntity->GetForward(), ScaledAhead);
			float AheadDist;
			if (player->m_pPointGunAt)
				AheadDist = (LockPos - cameraTarget).Magnitude() * 0.5f;
			else
				AheadDist = 10.0f;
			float TargetDist = (TargetCoors - cameraTarget).Magnitude();
			float f = i / 40;
			float LookDist = AheadDist * (1.0f - f) + TargetDist * f;
			if (MaxAhead < LookDist)
				LookDist = MaxAhead;
			TargetCoors = cameraTarget + LookDist * Front;
		} else {
			float PointDist = (TargetCoors - colPoint.GetPoint()).Magnitude();
			float DistBehind = Dist - PointDist;
			if (entity->IsPed() && DistBehind > 0.2125f) {
				CWorld::pIgnoreEntity = entity;
				if (CWorld::ProcessLineOfSight(colPoint.GetPoint(), Source, colPoint, entity, true, true, true, true,
						false, false, true, false, false)) {
					PointDist = (TargetCoors - colPoint.GetPoint()).Magnitude();
					Source = colPoint.GetPoint();
					if (PointDist < 0.41250002f)
						RslCameraSetNearClipPlane(Scene.camera, Max(0.05f, PointDist - 0.3f));
				} else
					RslCameraSetNearClipPlane(Scene.camera, MinOp(DistBehind - 0.35f, 0.9f));
			} else {
				Source = colPoint.GetPoint();
				if (PointDist < 0.41250002f)
					RslCameraSetNearClipPlane(Scene.camera, MaxOp(0.05f, PointDist - 0.3f));
			}
			CVector Normal = colPoint.GetNormal();
			Normal.Normalise();
			if (DotProduct(Normal, colPoint.GetNormal()) < 0.0f) {
				Normal *= 0.11f;
				Source += Normal;
			}
		}
	}
	CWorld::pIgnoreEntity = nil;

	Tan(DEGTORAD(FOV * 0.5f));
	cPreferences::Instance()->GetWidescreen(); // not used, neither is the tangent
#ifndef LCS_PC
	//! GUESS: as above
	{
		float fov = FOV;
		FOV = fov;
	}
#endif
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	ClampSourceInArea();
	FixSourceAboveWaterLevel(cameraTarget);
	ShrinkCamUntilItFits(0.1f);
	Front = TargetCoors - Source;
	GetVectorsReadyForRsl();
	MakePedsCloseToCamVanish();
	ResetStatics = false;
}

const float ZmOneAlphaOffset[] = { 0.12f, 0.08f, 0.15f, 0.08f, 0.08f }; // 0x393640
const float ZmTwoAlphaOffset[] = { 0.1f, 0.08f, 0.3f, 0.08f, 0.08f }; // 0x393658
const float ZmThreeAlphaOffset[] = { 0.065f, 0.05f, 0.15f, 0.06f, 0.08f }; // 0x393670

static const float FOLLOWCAR_FOV_SPEED_START = 0.4f; // 3d6e94
float gAimWeaponMeleeZ = 0.0f; // 487e3c
float gAimWeaponMeleeAlpha = 3.0f;
float gAimWeaponMeleeBeta = 20.0f;
float AIMWEAPON_MELEE_TARGETZ = 0.75f;
float AIMWEAPON_STICK_DAMPING = 0.8f;
float AIMWEAPON_STICK_DAMPING_NOINPUT = 0.5f;
float gFollowPedAvoidBeta = 0.0f; // 3d6ea4
int32 gFollowPedAvoidTimer = 0; // 3d6ea8
float gFollowPedLastAlpha = -9999.0f; // 3d6eac
float gFollowPedLastBeta = -9999.0f; // 3d6eb0
float FOLLOWPED_BEHIND_BETASPEED = 1.0f; // 3d6eb4
float FOLLOWPED_BEHIND_BETAMAX = 2.0f; // 3d6eb8
float FOLLOWCAR_ALPHAOVER_MULT = 0.3f; // 3d6ebc
float FOLLOWCAR_BACK_MARGIN = 1.5f; // 3d6ec0
float FOLLOWCAR_SIDE_MARGIN = 1.2f; // 3d6ec4
float FOLLOWCAR_GROUND_MULT = 1.2f; // 3d6ec8
float FOLLOWCAR_BETA_EPS = 0.0001f; // 3d6ecc
float FOLLOWCAR_ALPHA_RETURN = 0.075f; // 3d6ed0
float FOLLOWCAR_ALPHA_EPS = 0.0001f; // 3d6ed4
float gFollowCarLastAlpha = -9999.0f; // 3d6ed8
float gFollowCarLastBeta = -9999.0f; // 3d6edc
float FOLLOWCAR_ALPHA_SNAP = 0.0001f; // 3d6ee0
float FOLLOWCAR_BETA_SNAP = 0.0001f; // 3d6ee4
float gFollowCarSpeed = 0.0f; // 3d6ee8
static const float FOLLOWCAR_HELI_HEIGHT = 0.6f; // 3d6d48
static const float FOLLOWCAR_VIEWPLANE_MULT = 1.1f; // 3d6dd0

// 281e90
void
CCam::Process_FollowPed_SA(const CVector &cameraTarget, float, float, float)
{
	if (!CamTargetEntity->IsPed() || !((CPed *)CamTargetEntity)->IsPlayer())
		return;

	if (CGame::currArea != AREA_MAIN_MAP && CGame::currArea != AREA_MALL) {
		RslCameraSetNearClipPlane(Scene.camera, 0.3f);
		RslCameraSetFarClipPlane(Scene.camera, 1000.0f);
	}

	CColPoint colPoint;
	CVector TargetCoors = cameraTarget;
	CPed *player = (CPed *)CamTargetEntity;
	CEntity *entity = nil;
	CPad *pad = CPad::GetPad(0);

	if (gForceCamBehindPlayer) {
		gForceCamBehindPlayer = false;
		gFollowPedAvoidBeta = 0.0f;
	}

	bool Blocked;
	bool StickMoved = false;
	if (pad->NewState.LeftShoulder1 ||
		(int16)Abs(pad->NewState.RightStickX) + (int16)Abs(pad->NewState.RightStickY) > 0)
		StickMoved = true;
	REPLAY(if (IsMouseUsed()) StickMoved = true;)
	bool Moving = player->m_vecMoveSpeed.Magnitude() > 0.0f ? true : false;

	if (!StickMoved && gFollowPedAvoidTimer == 0) {
		int hits = 0;
		CVector Point = TargetCoors;
		Point -= 0.3f * Front;
		CVector Right = CrossProduct(Up, Front);
		Right.Normalise();
		Right *= 0.17f;
		Point -= Right + Right;
		for (int i = 0; i != 5; i++) {
			if (CWorld::ProcessLineOfSight(
					Point, Source, colPoint, entity, true, false, false, false, false, false, false, false, false)) {
				CVector Dist = Source - colPoint.GetPoint();
				bool Far = Dist.Magnitude() > RslCameraGetNearClipPlane(Scene.camera) ? true : false;
				if (Far) {
					if (Moving)
						gFollowPedAvoidBeta += (i - 2) * 0.03f;
					hits++;
				}
			}
			Point += Right;
		}
		Blocked = hits == 5;
	} else
		Blocked = true;

	if (gFollowPedAvoidTimer)
		gFollowPedAvoidTimer--;
	if (Blocked)
		gFollowPedAvoidBeta = 0.0f;
	else {
		Beta += gFollowPedAvoidBeta;
		gFollowPedAvoidBeta *= 0.95f;
	}

	int area = CGame::currArea != AREA_MAIN_MAP && CGame::currArea != AREA_MALL ? 1 : 0;
	float Dist = TheCamera.m_fPedZoomValueSmooth + gFollowPedData[area].distBase;
	float DistMin = gFollowPedData[area].distMin;
	float DistMax = gFollowPedData[area].distMax;
	float AlphaMax = gFollowPedData[area].alphaMax;
	float AlphaMin = gFollowPedData[area].alphaMin;
	float BaseDist = TheCamera.m_fPedZoomValueSmooth + gFollowPedData[area].distBase;
	if (gFollowPedLastDist < Dist)
		DistMin = Dist;
	gFollowPedLastDist = Dist;
	float AlphaOver = gFollowPedData[area].alphaOver;
	if (TheCamera.PedZoomIndicator == 1.0f)
		AlphaOver += m_fTargetZoomOneZExtra;
	else if (TheCamera.PedZoomIndicator == 2.0f)
		AlphaOver += m_fTargetZoomTwoZExtra;
	else if (TheCamera.PedZoomIndicator == 3.0f)
		AlphaOver += m_fTargetZoomThreeZExtra;

	float WeaponMult = 0.0f;
	float StandMult = 0.0f; // never set
	if (TheCamera.m_uiTransitionState == 0) {
		float TargetFOV = DEFAULT_FOV;
		if (ResetStatics)
			FOV = TargetFOV;
		else if (FOV + CTimer::GetTimeStep() < TargetFOV)
			FOV += CTimer::GetTimeStep();
		else if (FOV - CTimer::GetTimeStep() > TargetFOV)
			FOV -= CTimer::GetTimeStep();
		else
			FOV = TargetFOV;
	}

	TargetCoors.z += gFollowPedData[area].heightOver;
	if (CamTargetEntity && CamTargetEntity->IsPed() && ((CPed *)CamTargetEntity)->bIsInWater) {
		float WaterZ;
		if (CWaterLevel::GetWaterLevelNoWaves(TargetCoors.x, TargetCoors.y, TargetCoors.z, &WaterZ)) {
			WaterZ += 0.5f;
			if (TargetCoors.z < WaterZ)
				TargetCoors.z = WaterZ;
		}
	}
	DistMax = Max(BaseDist, DistMax);

	if (ResetStatics || TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront) {
		Rotating = false;
		gFollowPedSourceDist = 1000.0f;
		gFollowPedGoBehind = false;
		m_bCollisionChecksOn = true;
		if (!TheCamera.m_bJustCameOutOfGarage) {
			Beta = Atan2(-player->fx, player->fy) - HALFPI;
			if (TheCamera.m_bCamDirectlyInFront)
				Beta += PI;
		}
		BetaSpeed = 0.0f;
		AlphaSpeed = 0.0f;
		Distance = 1000.0f;
		if (!TheCamera.m_bJustCameOutOfGarage)
			Alpha = 0.0f;
		Front = CVector(-Cos(Beta) * Cos(Alpha), -Sin(Beta) * Cos(Alpha), Sin(Alpha));
		m_aTargetHistoryPos[0] = TargetCoors - DistMax * Front;
		m_aTargetHistoryTime[0] = CTimer::GetTimeInMilliseconds();
		m_aTargetHistoryPos[1] = TargetCoors - BaseDist * Front;
		if (!TheCamera.m_bJustCameOutOfGarage)
			Alpha = -AlphaOver;
	}
#ifdef LCS_LIBRW
	if (ResetStatics && !TheCamera.m_bCamDirectlyBehind && !TheCamera.m_bCamDirectlyInFront &&
		TakeMouseView(VIEW_AIMING, &Beta, &Alpha))
		Beta += PI;
	const float OldBeta = Beta, OldAlpha = Alpha;
#endif

	Front = TargetCoors - m_aTargetHistoryPos[0];
	Front.Normalise();
	float Length = (TargetCoors - m_aTargetHistoryPos[1]).Magnitude();
	if (Length < BaseDist && gFollowPedData[area].distMin < BaseDist)
		Dist = MaxOp(Length, DistMin);

	float Change = 0.0f;
	float BetaRate = 0.0f;
	float Damping = 0.0f;
	float BetaMax = 0.0f;
	float TargetBeta = Atan2(-Front.x, Front.y) - HALFPI;
	if (TargetBeta < -PI)
		TargetBeta += TWOPI;
	float PlayerBeta = Atan2(-player->fx, player->fy) - HALFPI;
	if (PlayerBeta - TargetBeta > PI)
		PlayerBeta -= TWOPI;
	else if (PlayerBeta - TargetBeta < -PI)
		PlayerBeta += TWOPI;

	CPed *ped = (CPed *)CamTargetEntity;
	if (CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType)->m_eWeaponFire == WEAPON_FIRE_INSTANT_HIT ||
		ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_FLAMETHROWER) {
		if (ped->GetWeapon()->IsType2Handed() && CPad::GetPad(0)->GetWeapon()) {
			gFollowPedGoBehind = true;
			WeaponMult = 2.5f;
		}
	}

	if (pad->ForceCameraBehindPlayer() || player->m_nPedState == PED_EXIT_CAR) {
		gFollowPedGoBehind = true;
	} else {
		if (gFollowPedGoBehind) {
			if (player->m_vecMoveSpeed.MagnitudeSqr() > 0.001f || Abs(PlayerBeta - TargetBeta) < 0.01f)
				gFollowPedGoBehind = false;
		}
	}

	if (Abs(PlayerBeta - TargetBeta) < DEGTORAD(170.0f) || gFollowPedGoBehind || WeaponMult != 0.0f) {
		BetaRate = gFollowPedData[area].betaSpeed * CTimer::GetTimeStep();
		BetaMax = gFollowPedData[area].betaMaxSpeed * CTimer::GetTimeStep();
		if (gFollowPedGoBehind || WeaponMult != 0.0f) {
			BetaRate = Min(1.0f, BetaRate * FOLLOWPED_BEHIND_BETASPEED);
			BetaMax *= FOLLOWPED_BEHIND_BETAMAX;
			if (WeaponMult != 0.0f) {
				BetaRate *= WeaponMult;
				BetaMax *= WeaponMult;
			}
		} else if (player->m_pCurrentPhysSurface)
			BetaRate = MinF(
				(player->m_vecMoveSpeed - player->m_pCurrentPhysSurface->m_vecMoveSpeed).Magnitude() * BetaRate, 1.0f);
		else
			BetaRate = MinF(player->m_vecMoveSpeed.Magnitude() * BetaRate, 1.0f);
		Change = BetaRate * (PlayerBeta - TargetBeta);
		if (Change > BetaMax)
			Change = BetaMax;
		else if (Change < -BetaMax)
			Change = -BetaMax;
	}
	TargetBeta += Change;
	if (TargetBeta > Beta + PI)
		TargetBeta -= TWOPI;
	else if (TargetBeta < Beta - PI)
		TargetBeta += TWOPI;
	float TimeStep = MaxOp(CTimer::GetTimeStep(), 1.0f);
	float BetaInput = (TargetBeta - Beta) / TimeStep;

	float TargetAlpha = Asin(MaxOp(MinOp(Front.z, 1.0f), -1.0f));
	if (Abs(PlayerBeta - TargetBeta) > HALFPI && player->m_vecMoveSpeed.MagnitudeSqr() > 0.002f) {
		float Limit = Abs(PlayerBeta - TargetBeta) - HALFPI;
		Limit = MinF(Limit * (1.0f / (HALFPI - DEGTORAD(15.0f))), 1.0f);
		Limit = HALFPI - Limit * (HALFPI - DEGTORAD(20.0f));
		float f = Pow(0.9f, CTimer::GetTimeStep());
		if (TargetAlpha > Limit)
			TargetAlpha = f * TargetAlpha + (1.0f - f) * Limit;
		else if (TargetAlpha < -Limit)
			TargetAlpha = f * TargetAlpha - (1.0f - f) * Limit;
	}

	Change = 0.0f;
	if (StandMult != 0.0f || (gFollowPedGoBehind && player->bIsStanding)) {
		BetaRate = MinOp(BetaRate, 1.0f);
		BetaMax *= 4.0f;
		if (StandMult != 0.0f) {
			BetaRate *= StandMult;
			BetaMax *= StandMult;
		}
		Change = BetaRate * -TargetAlpha;
		if (Change > BetaMax)
			Change = BetaMax;
		else if (Change < -BetaMax)
			Change = -BetaMax;
	}
	TargetAlpha += Change;
	TargetAlpha -= AlphaOver;
	if (TargetAlpha > AlphaMax)
		TargetAlpha = AlphaMax;
	else if (TargetAlpha < -AlphaMin)
		TargetAlpha = -AlphaMin;

	Change = gFollowPedData[area].alphaDamping;
	BetaRate = Pow(Change, CTimer::GetTimeStep());
	Change = (1.0f - BetaRate) * (TargetAlpha - Alpha);
	BetaMax = gFollowPedData[area].alphaMaxSpeed * CTimer::GetTimeStep();
	if (Change > BetaMax)
		Change = BetaMax;
	else if (Change < -BetaMax)
		Change = -BetaMax;

	float LookLeftRight = -pad->LookAroundLeftRight();
	float LookUpDown = pad->LookAroundUpDown();
	if (FindPlayerTrain()) {
		LookUpDown = 0.0f;
		LookLeftRight = 0.0f;
	}
	float LookLeftRightInput = AIMWEAPON_STICK_SENS * AIMWEAPON_STICK_SENS * Abs(LookLeftRight) * LookLeftRight;
	float LookUpDownInput = AIMWEAPON_STICK_SENS * AIMWEAPON_STICK_SENS * Abs(LookUpDown) * LookUpDown;
	LookLeftRightInput *= 1.0f / 14.0f / 80.0f;
	LookUpDownInput *= Quotient(Quotient(0.6f, 14.0f), 80.0f);
	LookLeftRight = LookLeftRightInput * FOV;
	LookUpDown = LookUpDownInput * FOV;
	Damping = gFollowPedData[area].stickDamping;
	BetaRate = Pow(Damping, CTimer::GetTimeStep());
	BetaInput += LookLeftRight;
	BetaMax = gFollowPedData[area].stickMaxSpeed;
	if (BetaInput > BetaMax)
		BetaInput = BetaMax;
	else if (BetaInput < -BetaMax)
		BetaInput = -BetaMax;
	BetaSpeed = BetaRate * BetaSpeed + (1.0f - BetaRate) * BetaInput;
	if (Abs(BetaSpeed) < 0.0001f)
		BetaSpeed = 0.0f;
	if (!Using3rdPersonMouseCam())
		Beta += BetaSpeed * CTimer::GetTimeStep();
	Beta = CGeneral::LimitRadianAngle(Beta);
	if (Beta < 0.0f)
		Beta += TWOPI;

	AlphaSpeed = BetaRate * LookUpDown + (1.0f - BetaRate) * AlphaSpeed;
	if (AlphaSpeed > BetaMax)
		AlphaSpeed = BetaMax;
	else if (AlphaSpeed < -BetaMax)
		AlphaSpeed = -BetaMax;
	if (Abs(AlphaSpeed) < 0.0001f)
		AlphaSpeed = 0.0f;
	TargetAlpha += AlphaSpeed * CTimer::GetTimeStep();
	Alpha += Change;
	if (Alpha > AlphaMax) {
		Alpha = AlphaMax;
		AlphaSpeed = 0.0f;
	} else if (Alpha < -AlphaMin) {
		Alpha = -AlphaMin;
		AlphaSpeed = 0.0f;
	}

#ifdef LCS_LIBRW
	// with the mouse the camera stays where the player has turned it, also while he walks
	if (IsMouseUsed() && HasMouseMoved() && !pad->ForceCameraBehindPlayer())
		gFollowPedGoBehind = false;
	if (IsMouseUsed() && !gFollowPedGoBehind && pad->LookAroundLeftRight() == 0 && pad->LookAroundUpDown() == 0) {
		Beta = OldBeta;
		Alpha = OldAlpha;
		MouseTurns(FOV, &Beta, &Alpha);
		Beta = CGeneral::LimitRadianAngle(Beta);
		if (Beta < 0.0f)
			Beta += TWOPI;
		Alpha = Clamp(Alpha, -AlphaMin, AlphaMax);
		TargetAlpha = Alpha;
		AlphaSpeed = BetaSpeed = 0.0f;
	}
#endif
	if (Abs(gFollowPedLastAlpha - Alpha) < 0.0001f)
		Alpha = gFollowPedLastAlpha;
	gFollowPedLastAlpha = Alpha;
	if (Abs(gFollowPedLastBeta - Beta) < 0.0001f)
		Beta = gFollowPedLastBeta;
	gFollowPedLastBeta = Beta;

	Front = CVector(-Cos(Beta) * Cos(Alpha), -Sin(Beta) * Cos(Alpha), Sin(Alpha));
	REPLAY(SeeMouseView(VIEW_WALKING, Front);)
	GetVectorsReadyForRsl();
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	Source = TargetCoors - Dist * Front;
	TargetAlpha += AlphaOver;
	m_aTargetHistoryPos[0] =
		TargetCoors - DistMax * CVector(-Cos(Beta) * Cos(TargetAlpha), -Sin(Beta) * Cos(TargetAlpha), Sin(TargetAlpha));
	m_aTargetHistoryPos[1] =
		TargetCoors - Dist * CVector(-Cos(Beta) * Cos(TargetAlpha), -Sin(Beta) * Cos(TargetAlpha), Sin(TargetAlpha));
	m_cvecTargetCoorsForFudgeInter = TargetCoors;

	CWorld::pIgnoreEntity = CamTargetEntity;
	if (Blocked &&
		CWorld::ProcessLineOfSight(
			TargetCoors, Source, colPoint, entity, true, true, true, true, false, false, true, false, false)) {
		gFollowPedAvoidTimer = 2;
		float radius = CalculateBoundingSphereForCam();
		Source = colPoint.GetPoint();
		Source += (radius + 0.01f) * colPoint.GetNormal();
		float PointDist = (TargetCoors - colPoint.GetPoint()).Magnitude();
		float DistBehind = Dist - PointDist;
		if (entity->IsPed() && DistBehind > 0.2125f) {
			CWorld::pIgnoreEntity = entity;
			if (CWorld::ProcessLineOfSight(colPoint.GetPoint(), Source, colPoint, entity, true, true, true, true, false,
					false, true, false, false)) {
				CVector Dir = TargetCoors - colPoint.GetPoint();
				Dir.Normalise();
				float NearDist = (TargetCoors - colPoint.GetPoint()).Magnitude();
				Source = colPoint.GetPoint();
				Source += 0.004f * Dir;
				if (NearDist < 0.41250002f)
					RslCameraSetNearClipPlane(Scene.camera, MaxF(NearDist - 0.3f, 0.05f));
			} else
				RslCameraSetNearClipPlane(Scene.camera, MinF(DistBehind - 0.35f, 0.9f));
		} else {
			CVector Dir = TargetCoors - colPoint.GetPoint();
			Dir.Normalise();
			Source = colPoint.GetPoint();
			Source += 0.004f * Dir;
			if (PointDist < 0.41250002f)
				RslCameraSetNearClipPlane(Scene.camera, MaxOp(PointDist - 0.3f, 0.05f));
		}
	}

	CVector Dir = TargetCoors - Source;
	Dir.Normalise();
	float SourceDist = (TargetCoors - Source).Magnitude();
	CWorld::pIgnoreEntity = nil;
	Tan(DEGTORAD(FOV) * 0.5f);
	cPreferences::Instance()->GetWidescreen(); // not used, neither is the tangent
	RslCameraGetNearClipPlane(Scene.camera);
	ClampSourceInArea();
	FixSourceAboveWaterLevel(cameraTarget);
	Front = TargetCoors - Source;
	GetVectorsReadyForRsl();
	SourceDist = (TargetCoors - Source).Magnitude();
	float MaxChange = CTimer::GetTimeStep() * 0.01f;
	if (SourceDist > gFollowPedSourceDist + Dist * MaxChange) {
		//! GUESS: something without code in the finished game stood here, inferred from the comparison
	} else
		gFollowPedSourceDist = SourceDist;
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	ResetStatics = false;
	if (CGame::currArea != AREA_MAIN_MAP && CGame::currArea != AREA_MALL) {
		RslCameraSetNearClipPlane(Scene.camera, 0.3f);
		RslCameraSetFarClipPlane(Scene.camera, 1000.0f);
	}
	DoGeometryAvoidance(TargetCoors, (EFrontResolve)(StickMoved ? 2 : 1));
	if (!CPad::GetPad(0)->GetLookBehindForPed())
		MakePedsCloseToCamVanish();
}

// 283d00
void
CCam::MakePedsCloseToCamVanish()
{
	CEntity *entity =
		CWorld::TestSphereAgainstWorld(Source, 1.0f, nil, false, false, true, false, false, false, false, false);
	if (entity && entity->IsPed()) {
		if (entity == FindPlayerPed()) {
			float dist = (gaTempSphereColPoints[0].GetPoint() - Source).Magnitude();
			if (dist < RslCameraGetNearClipPlane(Scene.camera) + 0.1f) {
				entity->bHiddenByCamera = true;
				entity->bIsVisible = false;
			}
		} else {
			entity->bHiddenByCamera = true;
			entity->bIsVisible = false;
		}
	}
}

// 283eb8

void
CCam::Process_FollowCar_SA(const CVector &cameraTarget, float, float, float)
{
	if (!CamTargetEntity->IsVehicle())
		return;

	CVehicle *car = (CVehicle *)CamTargetEntity;
	CVector TargetCoors = cameraTarget;
	CPad *pad = CPad::GetPad(0);
	CColModel *colModel = CModelInfo::GetModelInfo(car->GetModelIndex())->GetColModel();

	int index = 0;
	if (car->GetModelIndex() == MI_RCBANDIT || car->GetModelIndex() == MI_RCBARON)
		index = 7;
	else if (car->GetModelIndex() == MI_RCRAIDER || car->GetModelIndex() == MI_RCGOBLIN)
		index = 8;
	else if (car->GetVehicleType() == VEHICLE_TYPE_BIKE || car->GetModelIndex() == MI_QUAD)
		index = 2;
	else if (car->GetVehicleType() == VEHICLE_TYPE_BOAT)
		index = 5;
	else if (car->GetModelIndex() == MI_FIRETRUCK)
		index = 1;
	else if (car->GetVehicleType() == VEHICLE_TYPE_JETSKI)
		index = 6;

	int32 appearance = 0;
	float CarDist = TheCamera.CarZoomValueSmooth + gFollowCarData[index].distBase;
	TheCamera.GetArrPosForVehicleType((eVehicleAppearance)car->GetVehicleAppearance(), appearance);
	float AlphaOver = 0.0f;
	if (car->GetStatus() == STATUS_PLAYER_REMOTE)
		AlphaOver = ZmTwoAlphaOffset[appearance];
	else if (TheCamera.CarZoomIndicator == 1.0f)
		AlphaOver = ZmOneAlphaOffset[appearance];
	else if (TheCamera.CarZoomIndicator == 2.0f)
		AlphaOver = ZmTwoAlphaOffset[appearance];
	else if (TheCamera.CarZoomIndicator == 3.0f)
		AlphaOver = ZmThreeAlphaOffset[appearance];

	float CarHeight = colModel->boundingBox.max.z;
	float CarLength = Abs(colModel->boundingBox.GetMin().y) * 2.0f;
	if (TheCamera.CarZoomIndicator == 1.0f && index == 6) {
		CarHeight *= 2.0f;
		CarLength *= 1.5f;
	}
	float DistMin = gFollowCarData[index].distMin * CarLength;
	CarDist += CarLength;
	float Dist = CarDist;
	if (car->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI && car->GetStatus() != STATUS_PLAYER_REMOTE)
		TargetCoors += CarHeight * (FOLLOWCAR_HELI_HEIGHT * car->GetUp());
	else {
		float Over = CarHeight * gFollowCarData[index].heightOver - gFollowCarData[index].alphaOver;
		if (Over > 0.0f) {
			TargetCoors.z += Over;
			Dist = CarDist + Over;
			AlphaOver += FOLLOWCAR_ALPHAOVER_MULT * Over / Dist;
		}
	}

	float DistMax = gFollowCarData[index].distMax;
	float Zoom = DistMax;
	if (TheCamera.CarZoomIndicator == 1.0f && (index == 0 || index == 2 || index == 1))
		DistMax = Zoom * 0.65f;
	CA_MIN_DISTANCE = 3.5f;
	CA_MAX_DISTANCE = Dist;
	DistMax = Max(Dist, DistMax);

	if (ResetStatics)
		FOV = DEFAULT_FOV;
	else {
		if ((car->m_vehType == VEHICLE_TYPE_CAR || car->m_vehType == VEHICLE_TYPE_BIKE) &&
			DotProduct(car->GetMoveSpeed(), car->GetForward()) > FOLLOWCAR_FOV_SPEED_START) {
			FOV += (DotProduct(car->GetMoveSpeed(), car->GetForward()) - FOLLOWCAR_FOV_SPEED_START) *
				CTimer::GetTimeStep();
		} else if (car->m_vehType == VEHICLE_TYPE_JETSKI) {
			float FwdSpeed = DotProduct(car->GetMoveSpeed(), car->GetForward());
			if (FwdSpeed > 0.1f)
				FOV += (1.1f * FwdSpeed - 0.1f) * CTimer::GetTimeStep();
		}
		if (FOV > DEFAULT_FOV)
			FOV = (FOV - DEFAULT_FOV) * Pow(0.98f, CTimer::GetTimeStep()) + DEFAULT_FOV;
		if (FOV > 100.0f)
			FOV = 100.0f;
		else if (FOV < DEFAULT_FOV)
			FOV = DEFAULT_FOV;
	}

	if (ResetStatics || TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront ||
		CPad::GetPad(0)->GetLookDownForCar()) {
		ResetStatics = false;
		Rotating = false;
		m_bCollisionChecksOn = true;
		if (!TheCamera.m_bJustCameOutOfGarage) {
			Alpha = 0.0f;
			Beta = Atan2(-car->fx, car->fy) - HALFPI;
			if (TheCamera.m_bCamDirectlyInFront)
				Beta += PI;
		}
		BetaSpeed = 0.0f;
		AlphaSpeed = 0.0f;
		Distance = 1000.0f;
		Front = CVector(-Cos(Beta) * Cos(Alpha), -Sin(Beta) * Cos(Alpha), Sin(Alpha));
		m_aTargetHistoryPos[0] = TargetCoors - DistMax * Front;
		m_aTargetHistoryTime[0] = CTimer::GetTimeInMilliseconds();
		m_aTargetHistoryPos[1] = TargetCoors - Dist * Front;
		if (!TheCamera.m_bJustCameOutOfGarage)
			Alpha = -AlphaOver;
	}
	REPLAY(const float OldBeta = Beta, OldAlpha = Alpha;)

	Front = TargetCoors - m_aTargetHistoryPos[0];
	Front.Normalise();
	float Length = (TargetCoors - m_aTargetHistoryPos[1]).Magnitude();
	float TargetBeta = Atan2(-Front.x, Front.y) - HALFPI;
	if (TargetBeta < -PI)
		TargetBeta += TWOPI;
	float CarBeta = 0.0f;
	if (car->m_vehType == VEHICLE_TYPE_HELI)
		CarBeta = Atan2(-car->fx, car->fy) - HALFPI;
	else if (car->GetMoveSpeed().Magnitude2D() > 0.02f)
		CarBeta = Atan2(-car->GetMoveSpeed().x, car->GetMoveSpeed().y) - HALFPI;
	else
		CarBeta = TargetBeta;
	if (CarBeta > TargetBeta + PI)
		CarBeta -= TWOPI;
	else if (CarBeta < TargetBeta - PI)
		CarBeta += TWOPI;

	float MaxSpeed = gFollowCarData[index].betaMaxSpeed * CTimer::GetTimeStep();
	float BetaRate = gFollowCarData[index].betaSpeed * CTimer::GetTimeStep();
	float LateralSpeed = (car->GetMoveSpeed() - DotProduct(Front, car->GetMoveSpeed()) * Front).Magnitude();
	BetaRate = MinF(LateralSpeed * BetaRate, 1.0f);
	if (car->m_vehType == VEHICLE_TYPE_HELI)
		BetaRate = MaxOp(BetaRate, 0.2f);
	float Change = BetaRate * (CarBeta - TargetBeta);
	if (Change > MaxSpeed)
		Change = MaxSpeed;
	else if (Change < -MaxSpeed)
		Change = -MaxSpeed;
	TargetBeta += Change;
	if (TargetBeta > Beta + PI)
		TargetBeta -= TWOPI;
	else if (TargetBeta < Beta - PI)
		TargetBeta += TWOPI;
	float TimeStep = MaxOp(CTimer::GetTimeStep(), 1.0f);
	float BetaInput = (TargetBeta - Beta) / TimeStep;

	float TargetAlpha = Asin(MaxOp(MinOp(Front.z, 1.0f), -1.0f));
	if (Length < Dist && DistMin < Dist)
		Dist = MaxOp(Length, DistMin);

	float AlphaMax = gFollowCarData[index].alphaMax;
	if (car->GetModelIndex() != MI_FIRETRUCK && car->GetMoveSpeed().MagnitudeSqr() < 0.2f * 0.2f &&
		(car->m_vehType != VEHICLE_TYPE_BIKE || ((CBike *)car)->m_nWheelsOnGround > 3) &&
		car->m_vehType != VEHICLE_TYPE_HELI &&
		(car->m_vehType != VEHICLE_TYPE_PLANE || ((CAutomobile *)car)->m_nWheelsOnGround != 0)) {
		CVector CarRight = CrossProduct(car->GetForward(), CVector(0.0f, 0.0f, 1.0f));
		CarRight.Normalise();
		CVector CarUp = CrossProduct(CarRight, car->GetForward());
		CarUp.Normalise();
		if (DotProduct(Front, CarUp) > 0.0f) {
			float Height = car->GetHeightAboveRoad() + (TargetCoors.z - car->GetPosition().z);
			float CornerAngle = Atan2(colModel->boundingBox.max.x, -colModel->boundingBox.GetMin().y);
			float Angle = Beta - (Atan2(-car->fx, car->fy) - HALFPI);
			Angle = Abs(Sin(Angle));
			Angle = Asin(Angle);
			float EdgeDist;
			if (Angle > CornerAngle) {
				float c = Cos(MaxOp(HALFPI - Angle, 0.0f));
				EdgeDist = (colModel->boundingBox.max.x + FOLLOWCAR_SIDE_MARGIN) / c;
			} else {
				float c = Cos(Angle);
				EdgeDist = (FOLLOWCAR_BACK_MARGIN - colModel->boundingBox.GetMin().y) / c;
			}
			EdgeDist *= FOLLOWCAR_GROUND_MULT;
			float GroundAngle = Atan2(Height, EdgeDist);
			AlphaMax = GroundAngle;
			if (car->GetVehicleAppearance() != VEHICLE_APPEARANCE_HELI) {
				float FwdCos = Cos(Beta - (Atan2(-car->fx, car->fy) - HALFPI));
				AlphaMax = GroundAngle + FwdCos * Atan2(car->GetForward().z, car->GetForward().Magnitude2D());
				if (car->m_vehType == VEHICLE_TYPE_CAR && ((CAutomobile *)car)->m_nWheelsOnGround > 1 &&
					Abs(DotProduct(car->m_vecTurnSpeed, car->GetForward())) < 0.05f) {
					float SideCos = Cos(Beta - (Atan2(-car->fx, car->fy) - HALFPI) + HALFPI);
					AlphaMax += SideCos * Atan2(car->GetRight().z, car->GetRight().Magnitude2D());
				}
			}
		}
	}

	TargetAlpha -= AlphaOver;
	if (TargetAlpha > AlphaMax)
		TargetAlpha = AlphaMax;
	else if (TargetAlpha < -gFollowCarData[index].alphaMin)
		TargetAlpha = -gFollowCarData[index].alphaMin;

	float Damping = gFollowCarData[index].alphaDamping;
	Damping = Pow(Damping, CTimer::GetTimeStep());
	Change = (1.0f - Damping) * (TargetAlpha - Alpha);
	MaxSpeed = gFollowCarData[index].alphaMaxSpeed * CTimer::GetTimeStep();
	if (Change > MaxSpeed)
		Change = MaxSpeed;
	else if (Change < -MaxSpeed)
		Change = -MaxSpeed;

	float LookLeftRight = -pad->LookAroundLeftRight();
	float LookUpDown = pad->LookAroundUpDown();
	float LookLeftRightInput = AIMWEAPON_STICK_SENS * AIMWEAPON_STICK_SENS * Abs(LookLeftRight) * LookLeftRight;
	float LookUpDownInput = AIMWEAPON_STICK_SENS * AIMWEAPON_STICK_SENS * Abs(LookUpDown) * LookUpDown;
	LookLeftRightInput *= 1.0f / 14.0f / 80.0f;
	LookUpDownInput *= Quotient(Quotient(0.6f, 14.0f), 80.0f);
	LookLeftRight = LookLeftRightInput * FOV;
	LookUpDown = LookUpDownInput * FOV;
	if (DirectionWasLooking != LOOKING_FORWARD) {
		LookUpDown = 0.0f;
		LookLeftRight = 0.0f;
	}

	if ((index == 0 || index == 1) && Abs(float(pad->GetSteeringUpDown())) > 125.0f &&
		Abs(float(pad->GetSteeringLeftRight())) < 20.0f && car->pDriver && car->pDriver->GetPedState() == PED_DRIVING) {
		float Steer = pad->GetSteeringUpDown();
		float Input = AIMWEAPON_STICK_SENS * (AIMWEAPON_STICK_SENS * 0.5f) * Abs(Steer) * Steer;
		Input *= Quotient(Quotient(0.6f, 14.0f), 80.0f);
		Steer = Input * FOV;
		LookUpDown += Steer;
	} else if (index == 7 && Abs(float(pad->GetSteeringUpDown())) > 125.0f &&
		Abs(float(pad->GetSteeringLeftRight())) < 20.0f) {
		float Steer = pad->GetSteeringUpDown();
		float Input = AIMWEAPON_STICK_SENS * (AIMWEAPON_STICK_SENS * 0.5f) * Abs(Steer) * Steer;
		Input *= Quotient(Quotient(0.6f, 14.0f), 80.0f);
		Steer = Input * FOV;
		LookUpDown += Steer;
	}
	if (car->GetModelIndex() == MI_RHINO) {
		LookUpDown = 0.0f;
		LookLeftRight = 0.0f;
	}
	if (LookUpDown > 0.0f)
		LookUpDown *= 0.5f;
	LookLeftRight *= gFollowCarData[index].stickMult;
	LookUpDown *= gFollowCarData[index].stickMult;
	Damping = Pow(gFollowCarData[index].stickDamping, CTimer::GetTimeStep());
	MaxSpeed = gFollowCarData[index].stickMaxSpeed;
	BetaInput += LookLeftRight;
	if (BetaInput > MaxSpeed)
		BetaInput = MaxSpeed;
	else if (BetaInput < -MaxSpeed)
		BetaInput = -MaxSpeed;
	BetaSpeed = Damping * BetaSpeed + (1.0f - Damping) * BetaInput;
	if (Abs(BetaSpeed) < FOLLOWCAR_BETA_EPS)
		BetaSpeed = 0.0f;
	Beta += BetaSpeed * CTimer::GetTimeStep();
	if (TheCamera.m_bJustCameOutOfGarage)
		Beta = CGeneral::GetATanOfXY(Front.x, Front.y) + PI;
	Beta = CGeneral::LimitRadianAngle(Beta);
	if (Beta < 0.0f)
		Beta += TWOPI;

	if (index < 3 && TargetAlpha < Alpha && Length >= Dist) {
		int wheels = 0;
		if (car->m_vehType == VEHICLE_TYPE_CAR)
			wheels = ((CAutomobile *)car)->m_nWheelsOnGround;
		else if (car->m_vehType == VEHICLE_TYPE_BIKE)
			wheels = ((CBike *)car)->m_nWheelsOnGround;
		if (wheels > 1)
			LookUpDown += (TargetAlpha - Alpha) * FOLLOWCAR_ALPHA_RETURN;
	}
	AlphaSpeed = Damping * AlphaSpeed + (1.0f - Damping) * LookUpDown;
	if (LookUpDown > 0.0f)
		MaxSpeed *= 0.5f;
	if (AlphaSpeed > MaxSpeed)
		AlphaSpeed = MaxSpeed;
	else if (AlphaSpeed < -MaxSpeed)
		AlphaSpeed = -MaxSpeed;
	if (Abs(AlphaSpeed) < FOLLOWCAR_ALPHA_EPS)
		AlphaSpeed = 0.0f;
	TargetAlpha += AlphaSpeed * CTimer::GetTimeStep();
	Alpha += Change;
	if (Alpha > AlphaMax) {
		Alpha = AlphaMax;
		AlphaSpeed = 0.0f;
	} else if (Alpha < -gFollowCarData[index].alphaMin) {
		Alpha = -gFollowCarData[index].alphaMin;
		AlphaSpeed = 0.0f;
	}

#ifdef LCS_LIBRW
	if (DoesMouseHoldCarCamera() && DirectionWasLooking == LOOKING_FORWARD) {
		Beta = OldBeta;
		Alpha = OldAlpha;
		MouseTurns(FOV, &Beta, &Alpha);
		Beta = CGeneral::LimitRadianAngle(Beta);
		if (Beta < 0.0f)
			Beta += TWOPI;
		Alpha = Clamp(Alpha, -gFollowCarData[index].alphaMin, AlphaMax);
		TargetAlpha = Alpha;
		AlphaSpeed = BetaSpeed = 0.0f;
	}
#endif
	if (car->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI && car->GetHeightAboveGroundOrWater() < 1.5f &&
		Alpha > 0.18f) {
		Alpha = 0.18f;
		AlphaSpeed = 0.0f;
	}

	if (Abs(gFollowCarLastAlpha - Alpha) < FOLLOWCAR_ALPHA_SNAP)
		Alpha = gFollowCarLastAlpha;
	gFollowCarLastAlpha = Alpha;
	if (Abs(gFollowCarLastBeta - Beta) < FOLLOWCAR_BETA_SNAP)
		Beta = gFollowCarLastBeta;
	gFollowCarLastBeta = Beta;

	bool CheckVehicles = false;
	Front = CVector(-Cos(Beta) * Cos(Alpha), -Sin(Beta) * Cos(Alpha), Sin(Alpha));
	GetVectorsReadyForRsl();
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	Source = TargetCoors - Dist * Front;
	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	m_aTargetHistoryPos[2] = m_aTargetHistoryPos[0];
	TargetAlpha += AlphaOver;
	m_aTargetHistoryPos[0] =
		TargetCoors - DistMax * CVector(-Cos(Beta) * Cos(TargetAlpha), -Sin(Beta) * Cos(TargetAlpha), Sin(TargetAlpha));
	m_aTargetHistoryPos[1] =
		TargetCoors - Dist * CVector(-Cos(Beta) * Cos(TargetAlpha), -Sin(Beta) * Cos(TargetAlpha), Sin(TargetAlpha));

	CColPoint colPoint;
	CEntity *entity = nil;
	float f = Pow(0.99f, CTimer::GetTimeStep());
	gFollowCarSpeed = f * gFollowCarSpeed + (1.0f - f) * car->GetMoveSpeed().Magnitude();
	if (gFollowCarSpeed < 0.1f)
		CheckVehicles = true;
	CWorld::pIgnoreEntity = CamTargetEntity;
	if (CWorld::ProcessLineOfSight(
			TargetCoors, Source, colPoint, entity, true, CheckVehicles, false, true, false, true, true, false, false)) {
		float PointDist = (TargetCoors - colPoint.GetPoint()).Magnitude();
		float DistBehind = Dist - PointDist;
		if (entity->IsPed() && DistBehind > 0.2125f) {
			if (CWorld::ProcessLineOfSight(colPoint.GetPoint(), Source, colPoint, entity, true, CheckVehicles, false,
					true, false, true, true, false, false)) {
				float NearDist = (TargetCoors - colPoint.GetPoint()).Magnitude();
				Source = colPoint.GetPoint();
				if (NearDist < 0.41250002f)
					RslCameraSetNearClipPlane(Scene.camera, MaxOp(0.05f, NearDist - 0.3f));
			} else
				RslCameraSetNearClipPlane(Scene.camera, MinOp(DistBehind - 0.35f, 0.9f));
		} else {
			Source = colPoint.GetPoint();
			if (PointDist < 0.41250002f)
				RslCameraSetNearClipPlane(Scene.camera, Max(0.05f, PointDist - 0.3f));
		}
	}
	CWorld::pIgnoreEntity = nil;

	int i = 0;
	float ViewPlaneWidth = Tan(DEGTORAD(FOV) * 0.5f);
	if (cPreferences::Instance()->GetWidescreen())
		ViewPlaneWidth *= FOLLOWCAR_VIEWPLANE_MULT * CDraw::GetAspectRatio();
	else
		ViewPlaneWidth *= FOLLOWCAR_VIEWPLANE_MULT * CDraw::GetAspectRatio();
	float Near = RslCameraGetNearClipPlane(Scene.camera);
	CVector CamToCol;
	CEntity *hit = CWorld::TestSphereAgainstWorld(
		Source + Near * Front, Near * ViewPlaneWidth, nil, true, true, false, true, false, true, false, false);
	while (hit) {
		CamToCol = gaTempSphereColPoints[0].point - Source;
		float frontDist = DotProduct(CamToCol, Front);
		CamToCol = CamToCol - frontDist * Front;
		float dist = MaxF(Min(Near, CamToCol.Magnitude() / ViewPlaneWidth), 0.1f);
		if (dist < Near)
			RslCameraSetNearClipPlane(Scene.camera, dist);
		if (dist == 0.1f)
			Source = Source + 0.3f * (TargetCoors - Source);
		Near = RslCameraGetNearClipPlane(Scene.camera);
		float radius = Near * Tan(DEGTORAD(FOV) * 0.5f);
		hit = CWorld::TestSphereAgainstWorld(
			Source + Near * Front, radius, nil, true, true, false, true, false, true, false, false);
		if (++i > 5)
			hit = nil;
	}

	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	ClampSourceInArea();
	FixSourceAboveWaterLevel(cameraTarget);
	Front = TargetCoors - Source;
	GetVectorsReadyForRsl();
}

// 286000
void
CCam::ProcessPedsDeadBaby()
{
	CVector TargetCoors, CamPos, Right;

	if (TheCamera.pTargetEntity->IsPed()) {
		if (TheCamera.pTargetEntity->m_rslObject)
			GetPedMidPosition((CPed *)TheCamera.pTargetEntity, TargetCoors);
		else
			TargetCoors = TheCamera.pTargetEntity->GetPosition();
	} else if (TheCamera.pTargetEntity->IsVehicle()) {
		TargetCoors = TheCamera.pTargetEntity->GetPosition();
		TargetCoors.z += TheCamera.pTargetEntity->GetColModel()->boundingBox.max.z;
	} else
		return;

	if (ResetStatics) {
		TheCamera.m_uiTimeLastChange = CTimer::GetTimeInMilliseconds();
		CamPos = TargetCoors;
		CamPos.z += 2.0f;
		float WaterZ = 0.0f;
		if (CWaterLevel::GetWaterLevelNoWaves(CamPos.x, CamPos.y, CamPos.z, &WaterZ)) {
			if (CamPos.z < WaterZ + 1.5f)
				CamPos.z = WaterZ + 1.5f;
		}
		Right = CrossProduct(TheCamera.pTargetEntity->GetForward(), CVector(0.0f, 0.0f, 1.0f));
		Right.z = 0.0f;
		Right.Normalise();
		Front = TargetCoors - CamPos;
		Front.Normalise();
		Up = CrossProduct(Right, Front);
		Up.Normalise();
		ResetStatics = false;
	} else {
		CamPos = Source;
		if (CWorld::TestSphereAgainstWorld(CamPos + 0.2f * CVector(0.0f, 0.0f, 1.0f), 0.3f, TheCamera.pTargetEntity,
				true, true, false, true, false, true, false, false) == nil)
			CamPos.z += 0.04f * CTimer::GetTimeStep();
		Right = CrossProduct(TheCamera.pTargetEntity->GetForward(), CVector(0.0f, 0.0f, 1.0f));
		Right.z = 0.0f;
		Right.Normalise();
		float Time = CTimer::GetTimeInMilliseconds() - TheCamera.m_uiTimeLastChange;
		CVector WaftPos;
		float Waft = MinF(Time, 1000.0f) / 1000.0f * Sin(Time / 600.0f);
		WaftPos.x = Waft * (2.0f * Right.x) + TargetCoors.x;
		WaftPos.y = Waft * (2.0f * Right.y) + TargetCoors.y;
		WaftPos.z = CamPos.z;
		CVector WaftFront = WaftPos - CamPos;
		WaftFront.Normalise();
		Front = CVector(0.0f, 0.0f, -1.0f);
		Front.Normalise();
		CMatrix rot;
		rot.SetRotateZ(Time * 0.0002f * 2.0f * PI);
		Right = rot * Right;
		Up = CrossProduct(Right, Front);
		Up.Normalise();
	}
	Source = CamPos;
	CVector OrigSource = Source;
	TheCamera.AvoidTheGeometry(OrigSource, TargetCoors, Source, FOV);
	TheCamera.m_bMoveCamToAvoidGeom = false;
}

// 286978
bool
CCam::RotCamIfInFrontCar(const CVector &targetCoors, float targetOrientation)
{
	bool MovingForward = false;
	float BetaMaxSpeed = 0.15f;
	float BetaAcceleration = 0.007f;
	float MaxDiffBeta = DEGTORAD(160.0f);
	float Length = 0.0f;
	CVector Dist, offset;
	CPhysical *phys = (CPhysical *)CamTargetEntity;

	if (DotProduct(phys->GetForward(), phys->GetSpeed()) > 0.02f)
		MovingForward = true;

	phys = (CPhysical *)CamTargetEntity;
	if (phys->IsVehicle() == true &&
		(ModelIndexOf(phys) == (uint32)MI_SPARROW_VC || ModelIndexOf(phys) == (uint32)MI_HUNTER)) {
		BetaMaxSpeed = 0.1f;
		BetaAcceleration = 0.003f;
		CVector speed = phys->GetSpeed();
		speed.z = 0.0f;
		if (50.0f * speed.Magnitude2D() > 3.13f)
			targetOrientation = CGeneral::GetATanOfXY(speed.x, speed.y);
	}

	Dist = Source - targetCoors;
	Length = Dist.Magnitude2D();

	float DeltaBeta = CGeneral::LimitRadianAngle(targetOrientation - Beta);
	if (Abs(DeltaBeta) > PI - MaxDiffBeta && MovingForward && TheCamera.m_uiTransitionState == 0)
		m_bFixingBeta = true;

	if (!(CPad::GetPad(0)->GetLookBehindForCar() || CPad::GetPad(0)->GetLookBehindForPed() ||
			CPad::GetPad(0)->GetLookLeft() || CPad::GetPad(0)->GetLookRight()))
		if (DirectionWasLooking != LOOKING_FORWARD)
			TheCamera.m_bCamDirectlyBehind = true;

	if (!m_bFixingBeta && !TheCamera.m_bUseTransitionBeta &&
		!(TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront))
		return false;

	bool SetBeta = false;
	if (TheCamera.m_bCamDirectlyBehind == true || TheCamera.m_bCamDirectlyInFront == true ||
		TheCamera.m_bUseTransitionBeta == true)
		if (&TheCamera.Cams[TheCamera.ActiveCam] == this)
			SetBeta = true;

	if (m_bFixingBeta || SetBeta) {
		WellBufferMe(targetOrientation, &Beta, &BetaSpeed, BetaMaxSpeed, BetaAcceleration, true);

		if (TheCamera.m_bCamDirectlyBehind == true && &TheCamera.Cams[TheCamera.ActiveCam] == this)
			Beta = targetOrientation;
		if (TheCamera.m_bCamDirectlyInFront == true && &TheCamera.Cams[TheCamera.ActiveCam] == this)
			Beta = targetOrientation + PI;
		if (TheCamera.m_bUseTransitionBeta && &TheCamera.Cams[TheCamera.ActiveCam] == this)
			Beta = m_fTransitionBeta;

		offset.x = Length * -Cos(Beta);
		offset.y = Length * -Sin(Beta);
		Source.x = targetCoors.x + offset.x;
		Source.y = targetCoors.y + offset.y;

		if (Abs(CGeneral::LimitRadianAngle(targetOrientation - Beta)) < DEGTORAD(2.0f))
			m_bFixingBeta = false;
	}
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	return true;
}

// 286f88
bool
CCam::Using3rdPersonMouseCam()
{
	if (CCamera::m_bUseMouse3rdPerson &&
		(Mode == MODE_FOLLOWPED ||
			TheCamera.m_bPlayerIsInGarage && FindPlayerPed() && FindPlayerPed()->GetPedState() != PED_DRIVING &&
				Mode != MODE_TOPDOWN && CamTargetEntity == FindPlayerPed()))
		return true;
	return false;
}

// 287020
void
CCam::ProcessSpecialHeightRoutines()
{
	bool StandingOnBoat = false;
	float DistOnGround, BetaAngle;
	CPed *Player;

	CVector CamToTarget = TheCamera.pTargetEntity->GetPosition() - TheCamera.GetGameCamPosition();
	DistOnGround = Sqrt(SQR(CamToTarget.x) + SQR(CamToTarget.y));
	BetaAngle = CGeneral::GetATanOfXY(CamToTarget.x, CamToTarget.y);
	float PedRadius = 2.1f;
	Player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;

	if (DistOnGround > 10.0f)
		DistOnGround = 10.0f;

	if (CamTargetEntity && CamTargetEntity->IsPed()) {
		if (FindPlayerPed()->m_pCurSurface && FindPlayerPed()->m_pCurSurface->IsVehicle())
			if (((CVehicle *)FindPlayerPed()->m_pCurSurface)->GetVehicleType() == VEHICLE_TYPE_BOAT ||
				((CVehicle *)FindPlayerPed()->m_pCurSurface)->GetVehicleType() == VEHICLE_TYPE_JETSKI)
				StandingOnBoat = true;

		float FoundPedZ = -100.0f;
		CVector CamPos = TheCamera.GetGameCamPosition();
		CamPos.z -= m_fCamBufferedHeight;

		// Move up the camera if there is a ped close to it
		if (Mode == MODE_FOLLOWPED || Mode == MODE_FIGHT_CAM || Mode == MODE_PILLOWS_PAPS) {
			for (int i = 0; i < Player->m_numNearPeds; i++) {
				CPed *nearPed = Player->m_nearPeds[i];
				if (nearPed && nearPed->GetPedState() != PED_DEAD) {
					CVector CamToPed = nearPed->GetPosition() - CamPos;
					if (Abs(CamToPed.z) < 1.0f) {
						float Dist = CamToPed.MagnitudeSqr();
						if (Dist < SQR(PedRadius)) {
							if (Player->m_nearPeds[i]->GetPosition().z > FoundPedZ)
								FoundPedZ = Player->m_nearPeds[i]->GetPosition().z;
						} else {
							Dist = Sqrt(Dist);
							CamToPed *= 1.0f / Dist;
							float SpeedDiff = DotProduct(DotProduct(Front, Player->GetMoveSpeed()) * Front -
									Player->m_nearPeds[i]->GetMoveSpeed(),
								CamToPed);
							if (SpeedDiff > 0.01f &&
								(m_fPedBetweenCameraHeightOffset > 0.0f && (Dist - PedRadius) / SpeedDiff < 75.0f ||
									m_fPedBetweenCameraHeightOffset <= 0.0f && (Dist - PedRadius) / SpeedDiff < 7.5f))
								if (Player->m_nearPeds[i]->GetPosition().z > FoundPedZ)
									FoundPedZ = Player->m_nearPeds[i]->GetPosition().z;
						}
					}
				}
			}

			if (FoundPedZ > -99.0f) {
				float Offset = 0.0f;
				float PedZDist = 0.0f;
				if (FoundPedZ > Player->GetPosition().z)
					PedZDist = FoundPedZ - Player->GetPosition().z;
				if (Mode == MODE_FOLLOWPED) {
					if (TheCamera.PedZoomIndicator == CAM_ZOOM_1 && Player->GetPedState() != PED_ENTER_CAR &&
						Player->GetPedState() != PED_CARJACK)
						Offset = 0.45f + PedZDist;
					if (TheCamera.PedZoomIndicator == CAM_ZOOM_2 || TheCamera.PedZoomIndicator == CAM_ZOOM_1)
						Offset = 0.35f + PedZDist;
					if (TheCamera.PedZoomIndicator == CAM_ZOOM_3)
						Offset = 0.25f + PedZDist;
					m_fPedBetweenCameraHeightOffset = Offset + 1.3f;
				} else if (Mode == MODE_FIGHT_CAM) {
					Offset = PedZDist + 0.5f;
					m_fPedBetweenCameraHeightOffset = Offset + 1.3f;
				} else if (Mode == MODE_PILLOWS_PAPS) {
					Offset = PedZDist + 0.45f;
					m_fPedBetweenCameraHeightOffset = Offset + 1.3f;
				}
			} else
				m_fPedBetweenCameraHeightOffset = 0.0f;
		}

		// Move camera up for vehicles in the way
		if (m_bCollisionChecksOn && (Mode == MODE_FOLLOWPED || Mode == MODE_FIGHT_CAM)) {
			bool FoundCar = false;
			float TestAngle = DEGTORAD(28.0f);
			float TestDist = DistOnGround + 1.25f;
			CEntity *vehicle = nil;
			float HighestCar = 0.0f;
			CVector TestPoint, size, TestBase;
			CColPoint colPoint;

			if (m_fDimensionOfHighestNearCar > 0.0f)
				TestDist += 0.3f;
			TestBase = CamTargetEntity->GetPosition();
			TestBase.z -= 0.15f;

			TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle), Sin(BetaAngle), 0.0f);
			if (CWorld::ProcessLineOfSight(CamTargetEntity->GetPosition(), TestPoint, colPoint, vehicle, false, true,
					false, false, false, false, false, false, false) &&
				vehicle->IsVehicle()) {
				size = vehicle->GetColModel()->boundingBox.max;
				size -= vehicle->GetColModel()->boundingBox.min;
				FoundCar = true;
				HighestCar = size.z;
			}
			TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle + TestAngle), Sin(BetaAngle + TestAngle), 0.0f);
			if (CWorld::ProcessLineOfSight(CamTargetEntity->GetPosition(), TestPoint, colPoint, vehicle, false, true,
					false, false, false, false, false, false, false) &&
				vehicle->IsVehicle()) {
				size = vehicle->GetColModel()->boundingBox.max;
				size -= vehicle->GetColModel()->boundingBox.min;
				if (FoundCar)
					HighestCar = MaxOp(size.z, HighestCar);
				else {
					HighestCar = size.z;
					FoundCar = true;
				}
			}
			TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle - TestAngle), Sin(BetaAngle - TestAngle), 0.0f);
			if (CWorld::ProcessLineOfSight(CamTargetEntity->GetPosition(), TestPoint, colPoint, vehicle, false, true,
					false, false, false, false, false, false, false) &&
				vehicle->IsVehicle()) {
				size = vehicle->GetColModel()->boundingBox.max;
				size -= vehicle->GetColModel()->boundingBox.min;
				if (FoundCar)
					HighestCar = MaxF(size.z, HighestCar);
				else {
					HighestCar = size.z;
					FoundCar = true;
				}
			}

			if (FoundCar) {
				m_fDimensionOfHighestNearCar = HighestCar + 0.1f;
				if (Mode == MODE_FIGHT_CAM)
					m_fDimensionOfHighestNearCar += 0.75f;
			} else
				m_fDimensionOfHighestNearCar = 0.0f;
		}
	}

	if (StandingOnBoat) {
		m_fDimensionOfHighestNearCar = 1.0f;
		m_fPedBetweenCameraHeightOffset = 0.0f;
	}
}

// 297a30
void
CCam::Process_LightHouse(const CVector &cameraTarget, float, float, float)
{
	int32 state;

	Source = cameraTarget;
	Source.x = 474.3f;
	Source.y = -1717.6f;
	if (cameraTarget.z > 57.0f && (cameraTarget - Source).Magnitude2D() > 3.2f) {
		if (LightHouseTimer > 0.0f) {
			LightHouseTimer -= CTimer::GetTimeStep();
			state = 1;
		} else {
			LightHouseTimer = -LightHouseTime;
			state = 2;
		}
	} else if (cameraTarget.z > 57.0f) {
		if (LightHouseTimer < 0.0f) {
			LightHouseTimer += CTimer::GetTimeStep();
			state = 2;
		} else {
			LightHouseTimer = LightHouseTime;
			state = 1;
		}
	} else {
		LightHouseTimer = 0.0f;
		state = 0;
	}

	if (state == 2) {
		Source.z = 57.5f;
		Front = Source - cameraTarget;
		Front.Normalise();
		Source.x = cameraTarget.x - 5.0f * Front.x;
		Source.y = cameraTarget.y - 5.0f * Front.y;
	} else if (state == 1) {
		Front = cameraTarget - Source;
		Front.Normalise();
		Source.x -= 2.0f * Front.x;
		Source.y -= 2.0f * Front.y;
	} else {
		Source.z += 4.0f;
		Front = cameraTarget - Source;
		Front.Normalise();
		Source -= 4.0f * Front;
		Source.z = Min(Source.z, 55.0f);
		Front = cameraTarget - Source;
	}

	m_cvecTargetCoorsForFudgeInter = cameraTarget;
	GetVectorsReadyForRsl();

	Up = CVector(0.0f, 0.0f, 1.0f);
	Up += m_cvecCamFixedModeUpOffSet;
	Up.Normalise();
	CVector right = CrossProduct(Front, Up);
	right.Normalise();
	Up = CrossProduct(right, Front);

	FOV = DEFAULT_FOV;
}

// 2980e8
bool
CCam::GetLookOverShoulderPos(CEntity *target, CPed *cop, CVector &targetCoors, CVector &sourceOut)
{
	if (target == nil || cop == nil)
		return false;

	CVector CopCoors = cop->GetPosition();
	CVector CopToTarget = targetCoors - CopCoors;
	//! MAYBE: where the shared zero comes from is not known
	float horizontal = 0.0f;
	CVector Side = CrossProduct(CopToTarget, CVector(horizontal, horizontal, 1.0f));
	Side.Normalise();
	CopCoors += ARRESTDIST_RIGHTOF_COP * Side;
	CopToTarget.Normalise();
	if (CopToTarget.z < -0.7071f) {
		CopToTarget.z = -0.7071f;
		float GroundDist = 1.4142271f * CopToTarget.Magnitude2D();
		if (GroundDist > 0.0f) {
			CopToTarget.x /= GroundDist;
			CopToTarget.y /= GroundDist;
		}
		CopToTarget.Normalise();
	} else {
		if (CopToTarget.z > 0.0f) {
			CopToTarget.z = 0.0f;
			CopToTarget.Normalise();
		}
	}
	CopCoors -= ARRESTDIST_BEHIND_COP * CopToTarget;
	CopToTarget = targetCoors - CopCoors;
	float Dist = CopToTarget.Magnitude();
	if (Dist < ARRESTDIST_MINFROM_PLAYER && Dist > 0.0f)
		CopToTarget *= ARRESTDIST_MINFROM_PLAYER / Dist;
	sourceOut = targetCoors - CopToTarget;
	return true;
}

// 298528
bool
CCam::GetLookAlongGroundPos(CEntity *target, CPed *cop, CVector &targetCoors, CVector &sourceOut)
{
	if (target == nil || cop == nil)
		return false;

	CVector CopCoors = cop->GetPosition();
	CVector CopToTarget = targetCoors - CopCoors;
	CopToTarget.z = 0.0f;
	CopToTarget.Normalise();
	sourceOut = targetCoors + ARRESTDIST_ALONG_GROUND * CopToTarget;
	sourceOut += ARRESTDIST_SIDE_GROUND * CrossProduct(CopToTarget, CVector(0.0f, 0.0f, 1.0f));
	sourceOut.z = targetCoors.z + 5.0f;
	bool found = false;
	float ground = CWorld::FindGroundZFor3DCoord(sourceOut.x, sourceOut.y, sourceOut.z, &found);
	if (found)
		sourceOut.z = ground + ARRESTDIST_ABOVE_GROUND;
	return true;
}

// 298708
bool
CCam::GetLookFromLampPostPos(CEntity *target, CPed *cop, CVector &targetCoors, CVector &sourceOut)
{
	int16 i;
	CEntity *Objects[16];
	CVector TestEnd, TestStart;
	int16 NumObjects;
	CEntity *NearestLampPost = nil;

	CWorld::FindObjectsInRange(targetCoors, 30.0f, true, &NumObjects, 15, Objects, false, false, false, true, true);
	float NearestDist = 10000.0f;
	for (i = 0; i < NumObjects; i++) {
		if (Objects[i]->GetIsStatic() && Objects[i]->GetUp().z > 0.9f && IsLampPost(Objects[i]->GetModelIndex())) {
			float Dist = (Objects[i]->GetPosition() - targetCoors).Magnitude2D();
			if (Abs(ARRESTCAM_LAMP_BEST_DIST - Dist) < NearestDist) {
				TestStart = Objects[i]->GetColModel()->boundingBox.max;
				TestStart = Objects[i]->GetMatrix() * TestStart;
				TestEnd = TestStart - targetCoors;
				TestEnd.Normalise();
				TestEnd += targetCoors;
				if (CWorld::GetIsLineOfSightClear(
						TestStart, TestEnd, true, false, false, false, false, true, true, false)) {
					NearestDist = Abs(ARRESTCAM_LAMP_BEST_DIST - Dist);
					NearestLampPost = Objects[i];
					sourceOut = TestStart;
				}
			}
		}
	}
	return NearestLampPost != nil;
}

// 298ab8
void
CCam::Process_Circle(const CVector &cameraTarget, float, float, float)
{
	FOV = DEFAULT_FOV;

	Front = CVector(Cos(0.7f) * Sin((CTimer::GetTimeInMilliseconds() & 0xFFF) * (TWOPI / 0x1000)),
		Cos(0.7f) * Cos((CTimer::GetTimeInMilliseconds() & 0xFFF) * (TWOPI / 0x1000)), -Sin(0.7f));
	Source = cameraTarget - 4.0f * Front;
	Source.z += 1.0f;
	GetVectorsReadyForRsl();
}

// 298e48
float
CCam::CalculateBoundingSphereForCam()
{
	float t = Tan(DEGTORAD(FOV * 0.5f));
	return RslCameraGetNearClipPlane(Scene.camera) * t * CamSphereRadiusMult;
}

// 298e98
void
CCam::ShrinkCamUntilItFits(float minNear)
{
	float t, nearClip;

	while (true) {
		t = Tan(DEGTORAD(FOV * 0.5f));
		nearClip = RslCameraGetNearClipPlane(Scene.camera);
		if (nearClip < minNear)
			break;
		//! GUESS: the offset is copied once more through its RslV3 part (seen in the frame), how it was written is not
		//! known
		if (!CWorld::TestSphereAgainstWorld(Source + (const RslV3 &)(nearClip * Front),
				(nearClip * t) * CamSphereRadiusMult, CamTargetEntity, true, false, false, false, false, false, false,
				false))
			break;
		RslCameraSetNearClipPlane(Scene.camera, nearClip * 0.75f);
	}
}

// 298fd8
bool
CCam::DoGeometryAvoidance(const CVector &targetCoors, EFrontResolve resolve)
{
	CEntity *entity = nil;
	bool bTooClose = false;
	float t = Tan(DEGTORAD(FOV * 0.5f));
	float nearClip = RslCameraGetNearClipPlane(Scene.camera);
	CColPoint point;
	CVector pos;
	CVector oldSource = Source;
	int32 i;
	float radius;

	while (true) {
		nearClip = RslCameraGetNearClipPlane(Scene.camera);
		radius = nearClip * t * CamSphereRadiusMult;
		pos = Source + nearClip * Front;
		i = 0;
		while (CWorld::TestSphereAgainstWorld(
			pos, radius, CamTargetEntity, true, false, false, false, false, false, false, false)) {
			pos = gaTempSphereColPoints[0].GetPoint();
			pos += (radius + 0.01f) * gaTempSphereColPoints[0].GetNormal();
			if (++i == 4)
				break;
		}

		bool bBlocked = false;
		if (i == 4 &&
			CWorld::TestSphereAgainstWorld(
				pos, radius, CamTargetEntity, true, false, false, false, false, false, false, false))
			bBlocked = true;
		else if (CWorld::ProcessLineOfSight(pos, m_vecLastFreeSource, point, entity, true, false, false, false, false,
					 false, false, false, false)) {
			if (DotProduct(point.GetPoint() - pos, point.GetNormal()) > 0.0f)
				bBlocked = true;
		}
		if (!bBlocked)
			break;
		nearClip *= 0.75f;
		if (nearClip < 0.15f) {
			bTooClose = true;
			break;
		}
		RslCameraSetNearClipPlane(Scene.camera, nearClip);
	}

	static float fLastNearClip;
	static float fLastRadius;
	bool bRestore = bTooClose && m_vecLastFreeSource != CVector(0.0f, 0.0f, 0.0f);
	if (bRestore) {
		gForceCamBehindPlayer = true;
		pos = m_vecLastFreeSource;
		radius = fLastRadius;
		nearClip = fLastNearClip;
		RslCameraSetNearClipPlane(Scene.camera, nearClip);
	} else {
		m_vecLastFreeSource = pos;
		fLastRadius = radius;
		fLastNearClip = RslCameraGetNearClipPlane(Scene.camera);
	}

	if (resolve != 0) {
		if (resolve == 1)
			Front = targetCoors - pos;
		else
			Front = targetCoors - Source;
		Front.Normalise();
		GetVectorsReadyForRsl();
	}
	pos = pos - nearClip * Front;
	Source = pos;
	CVector dist;
	dist = targetCoors - Source;
	if (dist.Magnitude() > 8.0f) {
		Source = oldSource;
		m_vecLastFreeSource = Source;
	}
	return true;
}

// 299678
void
CCam::FixSourceAboveWaterLevel(const CVector &targetCoors)
{
	if (targetCoors.z < -2.0f)
		return;
	float level = -6000.0f;
	if (CWaterLevel::GetWaterLevel(Source.x, Source.y, Source.z, &level, false))
		if (Source.z < level + 0.5f)
			Source.z = level + 0.5f;
}

void
FindSplinePathPositionVector(CVector *out, float *spline, uint32 time, uint32 &marker)
{
	// marker is at time
	uint32 numFrames = spline[0];
	bool canAdvance = true;
	if ((marker - 1) / 10 > numFrames) {
		canAdvance = false;
		marker = 10 * (numFrames - 1) + 1;
	}
	uint32 timeDelta = MS(spline[marker] - spline[marker - 10]);
	uint32 endTime = MS(spline[10 * (numFrames - 1) + 1]);
	if (time < endTime) {
		// skips short pieces
		while (timeDelta <= 75 && canAdvance == true) {
			marker += 10;
			if ((marker - 1) / 10 > numFrames) {
				canAdvance = false;
				marker = 10 * (numFrames - 1) + 1;
			}
			timeDelta = MS(spline[marker] - spline[marker - 10]);
		}
	}

	if ((marker - 1) / 10 > numFrames) {
		// here was a debug message
	}

	if (timeDelta <= 0.0f)
		timeDelta = 0;
	uint32 startTime = MS(spline[marker - 10]);
	float a = ((float)time - (float)startTime) / (float)timeDelta;
	if (a > 1.0f)
		a = 1.0f;
	if (a < 0.0f)
		a = 0.0f;
	if (time > endTime)
		a = 1.0f;
	float b = 1.0f - a;
	bool linear = false;
	float b2 = b * b;
	float b3 = b2 * b;
	CVector p1, p2;
	p1.x = spline[marker - 3];
	p1.y = spline[marker - 2];
	p1.z = spline[marker - 1];
	p2.x = spline[marker + 4];
	p2.y = spline[marker + 5];
	p2.z = spline[marker + 6];
	if (p1.x == spline[marker - 9] && p1.y == spline[marker - 8] && p1.z == spline[marker - 7]) // new in LCS
		linear = true;
	if (!linear) {
		float threeA = 3.0f * a;
		float threeB2 = 3.0f * b2;
		out->x = b3 * spline[marker - 9] + a * threeB2 * p1.x + a * threeA * p2.x * b + a * a * a * spline[marker + 1];
		out->y = b3 * spline[marker - 8] + a * threeB2 * p1.y + a * threeA * p2.y * b + a * a * a * spline[marker + 2];
		out->z = b3 * spline[marker - 7] + a * threeB2 * p1.z + a * threeA * p2.z * b + a * a * a * spline[marker + 3];
	} else {
		out->x = spline[marker - 9] + a * (spline[marker + 1] - spline[marker - 9]);
		out->y = spline[marker - 8] + a * (spline[marker + 2] - spline[marker - 8]);
		out->z = spline[marker - 7] + a * (spline[marker + 3] - spline[marker - 7]);
	}
	*out += TheCamera.m_vecCutSceneOffset;
}

void
FindSplinePathPositionFloat(float *out, float *spline, uint32 time, uint32 &marker)
{
	uint32 numFrames = spline[0];
	bool canAdvance = true;
	if ((marker - 1) / 4 > numFrames) {
		canAdvance = false;
		marker = 4 * (numFrames - 1) + 1;
	}
	float duration = (spline[marker] - spline[marker - 4]) * 1000.0f;
	uint32 timeDelta = duration;
	if (timeDelta == 0)
		timeDelta = -floorf(-duration); // round up
	uint32 endTime = MS(spline[4 * (numFrames - 1) + 1]);
	if (time < endTime) {
		while (timeDelta <= 75 && canAdvance == true) {
			marker += 4;
			if ((marker - 1) / 4 > numFrames) {
				canAdvance = false;
				marker = 4 * (numFrames - 1) + 1;
			}
			timeDelta = MS(spline[marker] - spline[marker - 4]);
		}
	}
	uint32 startTime = MS(spline[marker - 4]);
	float a = ((float)time - (float)startTime) / (float)timeDelta;
	if (a > 1.0f)
		a = 1.0f;
	if (a < 0.0f)
		a = 0.0f;
	if (time > endTime)
		a = 1.0f;
	float b = 1.0f - a;
	float b3 = b * b * b;
	float b2 = b * b;
	bool linear = false;
	float p1 = spline[marker - 1];
	float p2 = spline[marker + 2];
	if (p1 == spline[marker - 3]) // new in LCS
		linear = true;
	if (!linear) {
		b2 *= 3.0f;
		*out = b3 * spline[marker - 3] + a * b2 * p1 + 3.0f * a * a * p2 * b + a * a * a * spline[marker + 1];
	} else
		*out = spline[marker - 3] + a * (spline[marker + 1] - spline[marker - 3]);
}

// 4792c0, name ours: empty in VCS

// behind its callers, which therefore call it
inline void
CCam::ClampSourceInArea()
{
}

const CVector &
EntityPos(CEntity *entity)
{
	return entity->GetPosition();
}
