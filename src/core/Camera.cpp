// Camera.cpp: CCamera, CCamPathSplines
#include "formats.h"
#include "tinyxml.h"
#include "vu0.h"
#include "camera.h"
#include "garages.h"
#include "world.h"
#include "ped.h"
#include "vehicle.h"
#include "timer.h"
#include "general.h"
#include "render.h"
#include "renderer.h"
#include "sprite2d.h"
#include "game.h"
#include "hud.h"
#include "dmaudio.h"
#include "streaming.h"
#include "heap.h"
#include "filemgr.h"
#include "frontend.h"
#include "mblur.h"
#include "entityext.h"
#include "waterlevel.h"
#include "ZoneCull.h"
#include "particle.h"
#include "timecycle.h"

extern bool gbModelViewer; // 48A658
extern bool gbWantToRestart; // 48A654 (Frontend)
// TransformPointBreak of vu0.h without the break instruction
#ifndef LCS_PC
static inline void
TransformPointUnaligned(CVector &out, const CMatrix &m, const CVector &in)
{
	__asm__ volatile(
		"ldr $8,0(%2)\n\tldl $8,7(%2)\n\tlw $9,8(%2)\n\tpcpyld $10,$9,$8\n\tqmtc2 $10,vf01\n\tlqc2 vf02,0(%1)\n\tlqc2 vf03,16(%1)\n\tlqc2 vf04,32(%1)\n\tlqc2 vf05,48(%1)\n\t"
		"vmulax.xyz ACC,vf02,vf01x\n\tvmadday.xyz ACC,vf03,vf01y\n\tvmaddaz.xyz ACC,vf04,vf01z\n\tvmaddw.xyz vf06,vf05,vf00w\n\tsqc2 vf06,0(%0)"
		:
		: "r"(&out), "r"(&m), "r"(&in)
		: "$8", "$9", "$10");
}
#else
static inline void
TransformPointUnaligned(CVector &out, const CMatrix &m, const CVector &in)
{
	VuTransform(out, m, in, 1.0f);
}
#endif

const char *GetLevelSplashScreen(int level);
void LoadSplash(const char *name);
extern bool gbLoadingSplash; // 0x486de4, Main.cpp

// the comparisons need the index as an int32; CPhysical::ProcessShiftSectorList needs GetModelIndex() as an int16
// abbreviate a few things
#define PLAYER (CWorld::Players[CWorld::PlayerInFocus].m_pPed)

enum {
	OBBE_WHEEL,
	OBBE_1,
	OBBE_2,
	OBBE_3,
	OBBE_1STPERSON,
	OBBE_5,
	OBBE_ONSTRING,
	OBBE_COPCAR,
	OBBE_COPCAR_WHEEL,
	OBBE_9,
	OBBE_10,
	OBBE_11,
	OBBE_12,
	OBBE_13,
	OBBE_14,
	OBBE_15,
	OBBE_16,
	OBBE_17,
	OBBE_18,
	OBBE_19,
	OBBE_20,
	OBBE_21,
	OBBE_22,
	OBBE_23,
	OBBE_24,
	OBBE_25,
	OBBE_26,
	OBBE_27,
	OBBE_28,
	OBBE_ONSTRING_HELI,
	OBBE_INVALID
};

static const float fRangePlayerRadius = 0.5f;
static const float fCloseNearClipLimit = 0.15f;
// the three are used in UpdatePlayerVehicleSpeedBlur, names ours
float fSpeedBlurStart = 0.65f;
int32 nSpeedBlurAlpha = 75;
int32 nSpeedBlurShakeDivisor = 200;
// Camera.cpp and Cam.cpp were one file (one static initialiser, 299710); Camera.cpp includes this one.
// These are defined in Camera.cpp; here only for a build of this file alone
bool CCamera::m_bUseMouse3rdPerson = false;
extern float FixedSyphonStopMoving;
extern float FixedSyphonStopCatchUp;
extern uint32 FixedSyphonDuration;
extern float SyphonStopMoving;
extern float SyphonStopCatchUp;
extern uint32 SyphonDuration;
#define DEFAULT_NEAR 0.9f
#define CAM_DEFAULT_NEAR 0.1125f // name ours

const float ZOOM_ONE_DISTANCE[] = { -1.0f, -0.2f, -3.2f, 0.05f, -2.41f };
const float ZOOM_TWO_DISTANCE[] = { 2.0f, 2.2f, 1.65f, 2.9f, 6.49f };
const float ZOOM_THREE_DISTANCE[] = { 6.0f, 6.0f, 15.9f, 15.9f, 15.0f };

void EnsureAsMuchOfStreamingMemIsAsMovableAsPossible();

// 277cf8
void
WellBufferMe(float target, float *currentValue, float *currentSpeed, float maxSpeed, float acceleration, bool isAngle)
{
	float delta = target - *currentValue;
	if (isAngle == true)
		delta = CGeneral::LimitRadianAngle(delta);

	float targetSpeed = delta * maxSpeed;
	// Add or subtract absolute depending on sign, genius!
	if (targetSpeed - *currentSpeed > 0.0f)
		*currentSpeed += acceleration * Abs(targetSpeed - *currentSpeed) * CTimer::GetTimeStep();
	else
		*currentSpeed -= acceleration * Abs(targetSpeed - *currentSpeed) * CTimer::GetTimeStep();

	// Clamp speed if we overshot
	if (targetSpeed < 0.0f && *currentSpeed < targetSpeed)
		*currentSpeed = targetSpeed;
	else if (targetSpeed > 0.0f && *currentSpeed > targetSpeed)
		*currentSpeed = targetSpeed;

	*currentValue += *currentSpeed * MinOp(10.0f, CTimer::GetTimeStep());
}

// 277e28
void
MakeAngleLessThan180(float &angle)
{
	angle = CGeneral::LimitRadianAngle(angle);
}

// 287b78
void
CCamera::AvoidTheGeometry(const CVector &Source, const CVector &TargetPos, CVector &NewSource, float FOV)
{
	static float fClearGeomAmount = 0.0f;
	static float fClearGeomAmountSpeed = 0.0f;
	static float fAvoidProbTimerDamp = 0.9f;
	static float fAvoidTweakFOV = 1.15f;
	float Beta = 0.0f;
	float Alpha = 0.0f;
	CVector vDist = TargetPos - Source;
	m_vecClearGeometryVec = CVector(0.0f, 0.0f, 0.0f);
	float fDistOnGround = vDist.Magnitude2D();
	float fDist = Sqrt(vDist.MagnitudeSqr());

	if (vDist.x != 0.0f || vDist.y != 0.0f)
		Beta = CGeneral::GetATanOfXY(vDist.x, vDist.y);
	else
		Beta = CGeneral::GetATanOfXY(fx, fy);
	if (fDistOnGround != 0.0f || vDist.z != 0.0f)
		Alpha = CGeneral::GetATanOfXY(fDistOnGround, vDist.z);

	CVector Front(Cos(Beta) * Cos(Alpha), Sin(Beta) * Cos(Alpha), Sin(Alpha));
	NewSource = TargetPos - Front * fDist;
	Front.Normalise();

	// Clip camera source
	CColPoint point;
	CEntity *entity = nil;
	CWorld::pIgnoreEntity = pTargetEntity;
	if (CWorld::ProcessLineOfSight(
			TargetPos, NewSource, point, entity, true, false, false, true, false, false, true, false, false)) {
		CVector ColPoint = point.GetPoint();
		NewSource = point.GetPoint();
	}
	CWorld::pIgnoreEntity = nil;

	vDist = TargetPos - NewSource;
	fDist = vDist.Magnitude();
	if (FindPlayerPed()) {
		fDist -= fRangePlayerRadius;
		if (fDist < RslCameraGetNearClipPlane(Scene.camera))
			RslCameraSetNearClipPlane(Scene.camera, Max(fDist, fCloseNearClipLimit));
	}

	float ViewPlaneSize = Tan(DEGTORAD(FOV) / 2.0f);
	if (cPreferences::Instance()->GetWidescreen())
		ViewPlaneSize *= fAvoidTweakFOV * CDraw::GetAspectRatio();
	else
		ViewPlaneSize *= fAvoidTweakFOV * CDraw::GetAspectRatio();
	float Near = RslCameraGetNearClipPlane(Scene.camera);
	float fClearGeomTarget = 0.0f;
	float ViewPlaneWidth = Near * ViewPlaneSize;
	// centre of the near plane
	CVector ClipPoint1 = NewSource + Near * Front;
	if (CWorld::TestSphereAgainstWorld(
			ClipPoint1, ViewPlaneWidth, nil, true, false, false, true, false, true, false, false)) {
		CVector CenterToCol = gaTempSphereColPoints[0].GetPoint() - ClipPoint1;
		CVector CamToCol = gaTempSphereColPoints[0].GetPoint() - NewSource;
		float FrontDist = DotProduct(CamToCol, Front);
		if (FrontDist > fCloseNearClipLimit && FrontDist < DEFAULT_NEAR) {
			if (FrontDist < RslCameraGetNearClipPlane(Scene.camera))
				RslCameraSetNearClipPlane(Scene.camera, FrontDist);
		} else if (FrontDist < fCloseNearClipLimit)
			RslCameraSetNearClipPlane(Scene.camera, fCloseNearClipLimit);

		float ColDepth = ViewPlaneWidth - CenterToCol.Magnitude(); // amount of radius in collision
		CenterToCol.Normalise();
		CVector Normal = gaTempSphereColPoints[0].GetNormal();
		Normal.Normalise();
		CVector Move = ColDepth * CenterToCol;
		if (DotProduct(Normal, -CenterToCol) < 0.0f)
			Normal = -Normal; // always push away from col surface

		m_vecClearGeometryVec = DotProduct(Normal, -Move) * Normal; // move source so this point is out of collision
		fClearGeomTarget = 1.0f;

		if (pTargetEntity && pTargetEntity->IsPed() &&
			RslCameraGetNearClipPlane(Scene.camera) < 2.0f * fCloseNearClipLimit) {
			float TargetNormalDir = DotProduct(Normal, pTargetEntity->GetForward());
			if (TargetNormalDir < 0.0f) {
				// target looking towards collision
				if (m_fAvoidTheGeometryProbsTimer < 0.0f)
					m_fAvoidTheGeometryProbsTimer = 0.0f;
				m_fAvoidTheGeometryProbsTimer += CTimer::GetTimeStep();
			} else if (TargetNormalDir > 0.5f) {
				// target looking away from collision
				if (m_fAvoidTheGeometryProbsTimer > 0.0f)
					m_fAvoidTheGeometryProbsTimer = 0.0f;
				m_fAvoidTheGeometryProbsTimer -= CTimer::GetTimeStep();
			}
		}
	}

	m_fAvoidTheGeometryProbsTimer *= Pow(fAvoidProbTimerDamp, CTimer::GetTimeStep());
	WellBufferMe(fClearGeomTarget, &fClearGeomAmount, &fClearGeomAmountSpeed, 0.2f, 0.05f, false);

	m_vecClearGeometryVec = fClearGeomAmount * m_vecClearGeometryVec;
	m_bMoveCamToAvoidGeom = true;
}

int32 SequenceOfCarCams[16] = { OBBE_WHEEL, OBBE_21, OBBE_COPCAR, OBBE_3, OBBE_20, OBBE_1, OBBE_21, OBBE_COPCAR_WHEEL,
	OBBE_2, OBBE_20, OBBE_5, OBBE_2, OBBE_22, OBBE_1, OBBE_ONSTRING };
int32 SequenceOfBoatCams[11] = { OBBE_5, OBBE_20, OBBE_5, OBBE_COPCAR, OBBE_18, OBBE_5, OBBE_3, OBBE_20, OBBE_5,
	OBBE_COPCAR_WHEEL, OBBE_ONSTRING };
int32 SequenceOfHeliCams[7] = { OBBE_26, OBBE_27, OBBE_23, OBBE_20, OBBE_22, OBBE_28, OBBE_23 };
int32 SequenceOfPedCams[5] = { OBBE_9, OBBE_10, OBBE_11, OBBE_12, OBBE_13 };
static float DrunkAngle = 0.0f;
static bool bSwitchedToObbeCam = false;
int32 unk_488F74 = 0; // not used
bool bDidWeProcessAnyCinemaCam = false;
float unk_488F7C = 0.6f; // not used
float unk_488F80 = 0.8f; // not used

// ---- CCamera::CamControl. The names of the tweakable statics are ours

// 2886d8
// 372440, name ours: zoom 1 is left out for these when the player changes the camera
bool
IsVehicleWithoutNearZoom(int32 modelIndex)
{
	return modelIndex == MI_AUTOGYRO;
}

void
CCamera::CamControl()
{
	static int16 ReqMode;
	bool boatTarget = false;
	bool stairs = false;
	int32 PrevMode = Cams[ActiveCam].Mode;
	bool switchByJumpCut = false;
	CVector garageCenter, garageDoorPos1, garageDoorPos2;
	CVector targetPos;
	CVector garageCenterToDoor, garageCamPos;
	float distToDoor = 0.0f, distToDoor2 = 0.0f;
	float distGarageCam = 12.0f;
	int32 whichDoor = 0;
	bool stopArrestCam;

	m_bObbeCinematicPedCamOn = false;
	m_bObbeCinematicCarCamOn = false;
	m_bUseTransitionBeta = false;
	m_bUseSpecialFovTrain = false;
	m_bJustCameOutOfGarage = false;
	m_bTargetJustCameOffTrain = false;
	m_bInATunnelAndABigVehicle = false;
	m_bJustJumpedOutOf1stPersonBecauseOfTarget = false;
	bSwitchedToObbeCam = false;

	if (Cams[ActiveCam].CamTargetEntity == nil && pTargetEntity == nil)
		pTargetEntity = PLAYER;

	m_iZoneCullFrameNumWereAt++;
	if (m_iZoneCullFrameNumWereAt > 6)
		m_iZoneCullFrameNumWereAt = 1;
	if (m_iZoneCullFrameNumWereAt == 6)
		m_bCullZoneChecksOn = true;
	else
		m_bCullZoneChecksOn = false;
	//! MAYBE: read before the first test, needed for the match
	bool restoreByJumpCut = m_bRestoreByJumpCut;
	if (m_bCullZoneChecksOn == true || restoreByJumpCut) {
		if (CCullZones::CamCloseInForPlayer())
			m_bFailedCullZoneTestPreviously = true;
		else
			m_bFailedCullZoneTestPreviously = false;
	}

	if (m_bLookingAtPlayer == true) {
		CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_CAMERA);
		FindPlayerPed()->bIsVisible = true;
	}

	if (!CTimer::m_UserPause && !CTimer::m_CodePause && !m_bIdleOn) {
		float CloseInCarHeightTarget = 0.0f;
		float CloseInPedHeightTarget = 0.0f;

		if (m_bTargetJustBeenOnTrain == true) {
			// Getting off train
			bool bGotOff = false;
			if (!pTargetEntity->IsVehicle())
				bGotOff = true;
			else if (!((CVehicle *)pTargetEntity)->IsTrain())
				bGotOff = true;
			if (bGotOff) {
				Restore();
				m_bTargetJustBeenOnTrain = false;
				m_bTargetJustCameOffTrain = true;
				SetWideScreenOff();
			}
		}

		if (FindPlayerPed()->GetPedState() == PED_UNK_50 || FindPlayerPed()->m_nLastPedState == PED_UNK_50) {
			// the player shoots from the passenger seat
			ReqMode = CCam::MODE_SYPHON;
			pTargetEntity = FindPlayerPed();
		}
		// Vehicle target
		else if (pTargetEntity->IsVehicle()) {
			{
				if (((CVehicle *)pTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT ||
					((CVehicle *)pTargetEntity)->GetVehicleType() == VEHICLE_TYPE_JETSKI) {
					if (pTargetEntity->GetModelIndex() != MI_SKIMMER)
						boatTarget = true;
					else
						boatTarget = false;
				}

				// Change user selected mode
				if (CPad::GetPad(0)->CycleCameraModeUpJustDown() && !m_bPedZoomSwitchFrozen &&
					(m_bLookingAtPlayer == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) && !m_WideScreenOn) {
					CarZoomIndicator--;
					// disable topdown here
					if (CarZoomIndicator == CAM_ZOOM_TOPDOWN)
						CarZoomIndicator--;
					if (CarZoomIndicator == CAM_ZOOM_1 && IsVehicleWithoutNearZoom(pTargetEntity->GetModelIndex()))
						CarZoomIndicator--;
				}
				if (CPad::GetPad(0)->CycleCameraModeDownJustDown() && !m_bPedZoomSwitchFrozen &&
					(m_bLookingAtPlayer == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) && !m_WideScreenOn) {
					CarZoomIndicator++;
					if (CarZoomIndicator == CAM_ZOOM_TOPDOWN)
						CarZoomIndicator++;
				}
				if (!m_bFailedCullZoneTestPreviously) {
					if (CarZoomIndicator > CAM_ZOOM_CINEMATIC)
						CarZoomIndicator = CAM_ZOOM_1STPRS;
					else if (CarZoomIndicator < CAM_ZOOM_1STPRS)
						CarZoomIndicator = CAM_ZOOM_CINEMATIC;
				}

				if (m_bFailedCullZoneTestPreviously)
					if (CarZoomIndicator != CAM_ZOOM_TOPDOWN && CarZoomIndicator != CAM_ZOOM_1STPRS)
						ReqMode = CCam::MODE_CAM_ON_A_STRING;

				int32 vehType = ((CVehicle *)pTargetEntity)->m_vehType;
				if ((vehType == VEHICLE_TYPE_BOAT || vehType == VEHICLE_TYPE_JETSKI) &&
					ModelIndexOf(pTargetEntity) == (uint32)MI_SKIMMER)
					vehType = VEHICLE_TYPE_CAR;
				if (vehType == VEHICLE_TYPE_HELI || vehType == VEHICLE_TYPE_PLANE)
					vehType = VEHICLE_TYPE_CAR;
				if (vehType == VEHICLE_TYPE_BICYCLE || vehType == VEHICLE_TYPE_QUAD)
					vehType = VEHICLE_TYPE_BIKE;
				if (vehType == VEHICLE_TYPE_CAR || vehType == VEHICLE_TYPE_BIKE) {
					CAttributeZone *stairsZone = nil;
					if (vehType == VEHICLE_TYPE_BIKE && CCullZones::CamStairsForPlayer()) {
						stairsZone = CCullZones::FindZoneWithStairsAttributeForPlayer();
						if (stairsZone)
							stairs = true;
						else
							stairs = false;
					}

					if (CGarages::IsPointInAGarageCameraZone(pTargetEntity->GetPosition()) || stairs) {
						if (!m_bGarageFixedCamPositionSet && m_bLookingAtPlayer == true ||
							WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) {
							if (pToGarageWeAreIn || stairsZone) {
								float ground;
								bool foundGround;

								targetPos = pTargetEntity->GetPosition();
								if (pToGarageWeAreIn) {
									if (pToGarageWeAreIn->m_pDoor1) {
										garageDoorPos1.x = pToGarageWeAreIn->m_fDoor1X;
										garageDoorPos1.y = pToGarageWeAreIn->m_fDoor1Y;
										garageDoorPos1.z = 0.0f;
										targetPos.z = 0.0f;
										distToDoor = (targetPos - garageDoorPos1).Magnitude2D();
										whichDoor = 1;
									} else if (pToGarageWeAreIn->m_pDoor2) {
										if (whichDoor == 1) {
											garageDoorPos2.x = pToGarageWeAreIn->m_fDoor2X;
											garageDoorPos2.y = pToGarageWeAreIn->m_fDoor2Y;
											garageDoorPos2.z = 0.0f;
											targetPos.z = 0.0f;
											distToDoor2 = (targetPos - garageDoorPos2).Magnitude2D();
											if (distToDoor2 < distToDoor)
												whichDoor = 2;
										} else
											whichDoor = 2;
									} else {
										garageDoorPos1.x = pTargetEntity->GetPosition().x;
										garageDoorPos1.y = pTargetEntity->GetPosition().y;
										garageDoorPos2.z = 0.0f;
										whichDoor = 1;
									}
								} else {
									garageDoorPos1 = Cams[ActiveCam].Source;
									garageCenter = CVector((stairsZone->minx + stairsZone->maxx) / 2,
										(stairsZone->miny + stairsZone->maxy) / 2, 0.0f);
									whichDoor = 1;
									if ((garageCenter - garageDoorPos1).Magnitude2D() > 15.0f) {
										bool bClearViewOutside = true;
										CVector dirOutside = pTargetEntity->GetPosition() - garageCenter;
										dirOutside.z = 0.0f;
										dirOutside.Normalise();
										float zoneDim = Max(stairsZone->maxx - stairsZone->minx,
															stairsZone->maxy - stairsZone->miny) *
											2.0f;
										CVector posOutside = pTargetEntity->GetPosition() + zoneDim * dirOutside;
										if (!CWorld::GetIsLineOfSightClear(pTargetEntity->GetPosition(), posOutside,
												true, false, false, false, false, false, true)) {
											posOutside = pTargetEntity->GetPosition() - zoneDim * dirOutside;
											if (!CWorld::GetIsLineOfSightClear(pTargetEntity->GetPosition(), posOutside,
													true, false, false, false, false, false, true))
												bClearViewOutside = false;
										}
										if (bClearViewOutside)
											garageDoorPos1 = posOutside;
									}
								}

								if (pToGarageWeAreIn)
									garageCenter = CVector(pToGarageWeAreIn->GetGarageCenterX(),
										pToGarageWeAreIn->GetGarageCenterY(), 0.0f);
								else {
									garageDoorPos1.z = 0.0f;
									if (stairsZone == nil)
										garageCenter = CVector(
											pTargetEntity->GetPosition().x, pTargetEntity->GetPosition().y, 0.0f);
								}
								if (whichDoor == 1)
									garageCenterToDoor = garageDoorPos1 - garageCenter;
								else
									garageCenterToDoor = garageDoorPos2 - garageCenter;
								targetPos = pTargetEntity->GetPosition();
								ground =
									CWorld::FindGroundZFor3DCoord(targetPos.x, targetPos.y, targetPos.z, &foundGround);
								if (!foundGround)
									ground = targetPos.z - 0.2f;
								garageCenterToDoor.z = 0.0f;
								garageCenterToDoor.Normalise();
								if (whichDoor == 1) {
									if (pToGarageWeAreIn == nil && stairsZone) {
										float zoneDim = Max(
											stairsZone->maxx - stairsZone->minx, stairsZone->maxy - stairsZone->miny);
										distGarageCam = zoneDim * 0.7f + 3.75f;
										garageCamPos = garageCenter + distGarageCam * garageCenterToDoor;
									} else
										garageCamPos = garageDoorPos1 + distGarageCam * garageCenterToDoor;
								} else
									garageCamPos = garageDoorPos2 + distGarageCam * garageCenterToDoor;
								garageCamPos.z = ground + 3.1f;

								if (pToGarageWeAreIn && pToGarageWeAreIn->m_eGarageType == GARAGE_RESPRAY) {
									// go outside, in front of the wall nearest to the target
									float ground2;
									bool foundGround2;
									CVector corners[4];
									corners[0] = CVector(pToGarageWeAreIn->m_fInfX, pToGarageWeAreIn->m_fInfY, 0.0f);
									corners[1] = CVector(pToGarageWeAreIn->m_fInfX, pToGarageWeAreIn->m_fSupY, 0.0f);
									corners[2] = CVector(pToGarageWeAreIn->m_fSupX, pToGarageWeAreIn->m_fInfY, 0.0f);
									corners[3] = CVector(pToGarageWeAreIn->m_fSupX, pToGarageWeAreIn->m_fSupY, 0.0f);
									CVector walls[4];
									walls[0] = corners[0] +
										CVector(
											(pToGarageWeAreIn->m_fSupX - pToGarageWeAreIn->m_fInfX) * 0.5f, 0.0f, 0.0f);
									walls[1] = corners[0] +
										CVector(
											0.0f, (pToGarageWeAreIn->m_fSupY - pToGarageWeAreIn->m_fInfY) * 0.5f, 0.0f);
									walls[2] = corners[0] +
										CVector((pToGarageWeAreIn->m_fSupX - pToGarageWeAreIn->m_fInfX) * 0.5f,
											pToGarageWeAreIn->m_fSupY - pToGarageWeAreIn->m_fInfY, 0.0f);
									walls[3] = corners[0] +
										CVector(pToGarageWeAreIn->m_fSupX - pToGarageWeAreIn->m_fInfX,
											(pToGarageWeAreIn->m_fSupY - pToGarageWeAreIn->m_fInfY) * 0.5f, 0.0f);
									CVector centre((pToGarageWeAreIn->m_fInfX + pToGarageWeAreIn->m_fSupX) * 0.5f,
										(pToGarageWeAreIn->m_fInfY + pToGarageWeAreIn->m_fSupY) * 0.5f, 0.0f);
									int32 nearestCorner = 0, nearestWall = 0;
									for (int32 i = 1; i < 4; i++) {
										if ((corners[nearestCorner] - targetPos).MagnitudeSqr() >
											(corners[i] - targetPos).MagnitudeSqr())
											nearestCorner = i;
										if ((walls[nearestWall] - targetPos).MagnitudeSqr() >
											(walls[i] - targetPos).MagnitudeSqr())
											nearestWall = i;
									}
									CVector dir = walls[nearestWall] - centre;
									dir.Normalise();
									garageCamPos = walls[nearestWall] + dir * 13.0f -
										(walls[nearestWall] - corners[nearestCorner]) * 0.7f;
									ground2 = CWorld::FindGroundZFor3DCoord(
										targetPos.x, targetPos.y, targetPos.z, &foundGround2);
									if (!foundGround2)
										ground2 = targetPos.z - 0.2f;
									garageCamPos.z =
										ground2 + m_fNearClipScript * Tan(DEGTORAD(Cams[ActiveCam].FOV * 0.5f)) + 3.6f;
								}
								SetCamPositionForFixedMode(garageCamPos, CVector(0.0f, 0.0f, 0.0f));
								m_bGarageFixedCamPositionSet = true;
							}
						}
						if ((CGarages::CameraShouldBeOutside() || stairs) && m_bGarageFixedCamPositionSet == true &&
							(m_bLookingAtPlayer == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE)) {
							if (pToGarageWeAreIn || stairsZone) {
								ReqMode = CCam::MODE_FIXED;
								m_bPlayerIsInGarage = true;
							}
						} else {
							if (m_bPlayerIsInGarage) {
								m_bJustCameOutOfGarage = true;
								m_bPlayerIsInGarage = false;
							}
							ReqMode = CCam::MODE_CAM_ON_A_STRING;
						}
					} else {
						if (m_bPlayerIsInGarage) {
							m_bJustCameOutOfGarage = true;
							m_bPlayerIsInGarage = false;
						}
						m_bGarageFixedCamPositionSet = false;
						ReqMode = CCam::MODE_CAM_ON_A_STRING;
					}
				} else if (vehType == VEHICLE_TYPE_BOAT || vehType == VEHICLE_TYPE_JETSKI)
					ReqMode = CCam::MODE_BEHINDBOAT;

				eVehicleAppearance vehApp = (eVehicleAppearance)((CVehicle *)pTargetEntity)->GetVehicleAppearance();
				int32 vehArrPos = 0;
				GetArrPosForVehicleType(vehApp, vehArrPos);

				// Car zoom value
				if (CarZoomIndicator == CAM_ZOOM_1STPRS && !m_bPlayerIsInGarage) {
					CarZoomValue = 0.0f;
					ReqMode = CCam::MODE_1STPERSON;
				} else if (CarZoomIndicator == CAM_ZOOM_1)
					CarZoomValue = ZOOM_ONE_DISTANCE[vehArrPos];
				else if (CarZoomIndicator == CAM_ZOOM_2)
					CarZoomValue = ZOOM_TWO_DISTANCE[vehArrPos];
				else if (CarZoomIndicator == CAM_ZOOM_3)
					CarZoomValue = ZOOM_THREE_DISTANCE[vehArrPos];
				if (CarZoomIndicator == CAM_ZOOM_TOPDOWN && !m_bPlayerIsInGarage) {
					CarZoomValue = 1.0f;
					ReqMode = CCam::MODE_TOPDOWN;
				}

				// Check if we have to go into first person
				if (vehType == VEHICLE_TYPE_CAR && !m_bPlayerIsInGarage) {
					float vehHeight = pTargetEntity->GetColModel()->boundingBox.max.z -
						pTargetEntity->GetColModel()->boundingBox.min.z;
					if (CCullZones::Cam1stPersonForPlayer() && vehHeight >= 3.026f &&
						pToGarageWeAreInForHackAvoidFirstPerson == nil) {
						ReqMode = CCam::MODE_1STPERSON;
						m_bInATunnelAndABigVehicle = true;
					}
				}
				if (ReqMode == CCam::MODE_TOPDOWN &&
					(CCullZones::Cam1stPersonForPlayer() || CCullZones::CamNoRain() || CCullZones::PlayerNoRain()))
					ReqMode = CCam::MODE_1STPERSON;

				// Smooth zoom value - ugly code
				if (m_bUseScriptZoomValueCar == true) {
					if (CarZoomValueSmooth < m_fCarZoomValueScript) {
						CarZoomValueSmooth =
							Min(m_fCarZoomValueScript, CarZoomValueSmooth + CTimer::GetTimeStep() * 0.12f);
					} else {
						CarZoomValueSmooth =
							Max(m_fCarZoomValueScript, CarZoomValueSmooth - CTimer::GetTimeStep() * 0.12f);
					}
				} else if (m_bFailedCullZoneTestPreviously) {
					float CarZoomedInVal = -0.65f;
					CloseInCarHeightTarget = 0.65f;
					if (CarZoomValueSmooth < CarZoomedInVal) {
						CarZoomValueSmooth = Min(CarZoomedInVal, CarZoomValueSmooth + CTimer::GetTimeStep() * 0.12f);
					} else {
						CarZoomValueSmooth = Max(CarZoomedInVal, CarZoomValueSmooth - CTimer::GetTimeStep() * 0.12f);
					}
				} else if (!m_bUseScriptZoomValueCar) {
					if (CarZoomValueSmooth < CarZoomValue) {
						CarZoomValueSmooth = Min(CarZoomValue, CarZoomValueSmooth + CTimer::GetTimeStep() * 0.12f);
					} else {
						CarZoomValueSmooth = Max(CarZoomValue, CarZoomValueSmooth - CTimer::GetTimeStep() * 0.12f);
					}
					if (CarZoomIndicator == CAM_ZOOM_3 && CarZoomValue == 0.0f)
						CarZoomValueSmooth = CarZoomValue;
				}

				WellBufferMe(CloseInCarHeightTarget, &Cams[ActiveCam].m_fCloseInCarHeightOffset,
					&Cams[ActiveCam].m_fCloseInCarHeightOffsetSpeed, 0.1f, 0.25f, false);

				// Fallen into water
				if (Cams[ActiveCam].IsTargetInWater()) {
					if (!boatTarget && !Cams[ActiveCam].CamTargetEntity->IsPed())
						ReqMode = CCam::MODE_PLAYER_FALLEN_WATER;
				} else
					Cams[ActiveCam].m_vecLastAboveWaterCamPosition = Cams[ActiveCam].Source;
			}
		}
		// Ped target
		else if (pTargetEntity->IsPed()) {
			// Change user selected mode
			if (CPad::GetPad(0)->CycleCameraModeUpJustDown() &&
				(m_bLookingAtPlayer == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) && !m_WideScreenOn &&
				!m_bFailedCullZoneTestPreviously && !m_bFirstPersonBeingUsed && !m_bPedZoomSwitchFrozen &&
				CGame::currArea == AREA_MAIN_MAP)
				PedZoomIndicator--;
			if (CPad::GetPad(0)->CycleCameraModeDownJustDown() &&
				(m_bLookingAtPlayer == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) && !m_WideScreenOn &&
				!m_bFailedCullZoneTestPreviously && !m_bFirstPersonBeingUsed && !m_bPedZoomSwitchFrozen &&
				CGame::currArea == AREA_MAIN_MAP)
				PedZoomIndicator++;
			// disabled top down and obbe's cam here
			if (PedZoomIndicator > CAM_ZOOM_3)
				PedZoomIndicator = CAM_ZOOM_1;
			else if (PedZoomIndicator < CAM_ZOOM_1)
				PedZoomIndicator = CAM_ZOOM_3;

			ReqMode = CCam::MODE_FOLLOWPED;

			// Zoom value
			if (PedZoomIndicator == CAM_ZOOM_1)
				m_fPedZoomValue = 0.0f;
			else if (PedZoomIndicator == CAM_ZOOM_2)
				m_fPedZoomValue = 2.5f;
			else if (PedZoomIndicator == CAM_ZOOM_3)
				m_fPedZoomValue = 3.5f;
			if (FindPlayerPed()->GetPedState() == PED_ENTER_CAR && pTargetEntity &&
				pTargetEntity->GetModelIndex() == MI_RHINO)
				m_fPedZoomValue = 3.5f;

			// Smooth zoom value - ugly code
			if (m_bUseScriptZoomValuePed == true) {
				if (m_fPedZoomValueSmooth < m_fPedZoomValueScript) {
					m_fPedZoomValueSmooth =
						Min(m_fPedZoomValueScript, m_fPedZoomValueSmooth + CTimer::GetTimeStep() * 0.12f);
				} else {
					m_fPedZoomValueSmooth =
						Max(m_fPedZoomValueScript, m_fPedZoomValueSmooth - CTimer::GetTimeStep() * 0.12f);
				}
			} else if (m_bFailedCullZoneTestPreviously) {
				m_fPedZoomValue = 0.5f;
				CloseInPedHeightTarget = 0.7f;
				if (m_fPedZoomValueSmooth < m_fPedZoomValue) {
					m_fPedZoomValueSmooth = Min(m_fPedZoomValue, m_fPedZoomValueSmooth + CTimer::GetTimeStep() * 0.12f);
				} else {
					m_fPedZoomValueSmooth = Max(m_fPedZoomValue, m_fPedZoomValueSmooth - CTimer::GetTimeStep() * 0.12f);
				}
			} else if (!m_bUseScriptZoomValuePed) {
				if (m_fPedZoomValueSmooth < m_fPedZoomValue) {
					m_fPedZoomValueSmooth = Min(m_fPedZoomValue, m_fPedZoomValueSmooth + CTimer::GetTimeStep() * 0.12f);
				} else {
					m_fPedZoomValueSmooth = Max(m_fPedZoomValue, m_fPedZoomValueSmooth - CTimer::GetTimeStep() * 0.12f);
				}
				if (PedZoomIndicator == CAM_ZOOM_3 && m_fPedZoomValue == 0.0f)
					m_fPedZoomValueSmooth = m_fPedZoomValue;
			}

			WellBufferMe(CloseInPedHeightTarget, &Cams[ActiveCam].m_fCloseInPedHeightOffset,
				&Cams[ActiveCam].m_fCloseInPedHeightOffsetSpeed, 0.1f, 0.025f, false);

			// Garage cam
			CAttributeZone *stairsZone = nil;
			if (CCullZones::CamStairsForPlayer()) {
				stairsZone = CCullZones::FindZoneWithStairsAttributeForPlayer();
				stairs = stairsZone != nil;
			}

			if (CGarages::IsPointInAGarageCameraZone(pTargetEntity->GetPosition()) || stairs) {
				if (!m_bGarageFixedCamPositionSet && m_bLookingAtPlayer == true) {
					if (pToGarageWeAreIn || stairs) {
						float ground;
						bool foundGround;

						if (pToGarageWeAreIn) {
							targetPos = pTargetEntity->GetPosition();
							if (pToGarageWeAreIn->m_pDoor1) {
								garageDoorPos1.x = pToGarageWeAreIn->m_fDoor1X;
								garageDoorPos1.y = pToGarageWeAreIn->m_fDoor1Y;
								garageDoorPos1.z = 0.0f;
								targetPos.z = 0.0f;
								distToDoor = (targetPos - garageDoorPos1).Magnitude2D();
								whichDoor = 1;
							} else if (pToGarageWeAreIn->m_pDoor2) {
								if (whichDoor == 1) {
									garageDoorPos2.x = pToGarageWeAreIn->m_fDoor2X;
									garageDoorPos2.y = pToGarageWeAreIn->m_fDoor2Y;
									garageDoorPos2.z = 0.0f;
									targetPos.z = 0.0f;
									distToDoor2 = (targetPos - garageDoorPos2).Magnitude2D();
									if (distToDoor2 < distToDoor)
										whichDoor = 2;
								} else
									whichDoor = 2;
							} else {
								garageDoorPos1.x = pTargetEntity->GetPosition().x;
								garageDoorPos1.y = pTargetEntity->GetPosition().y;
								garageDoorPos2.z = 0.0f;
								whichDoor = 1;
							}
						} else {
							garageDoorPos1 = Cams[ActiveCam].Source;
							whichDoor = 1;
							if (stairsZone) { // always true
								garageCenter = CVector((stairsZone->minx + stairsZone->maxx) / 2,
									(stairsZone->miny + stairsZone->maxy) / 2, 0.0f);
								if ((garageCenter - garageDoorPos1).Magnitude2D() > 15.0f) {
									bool bClearViewOutside = true;
									CVector dirOutside = pTargetEntity->GetPosition() - garageCenter;
									dirOutside.z = 0.0f;
									dirOutside.Normalise();
									float zoneDim =
										Max(stairsZone->maxx - stairsZone->minx, stairsZone->maxy - stairsZone->miny) *
										2.0f;
									CVector posOutside = pTargetEntity->GetPosition() + zoneDim * dirOutside;
									if (!CWorld::GetIsLineOfSightClear(pTargetEntity->GetPosition(), posOutside, true,
											false, false, false, false, false, true)) {
										posOutside = pTargetEntity->GetPosition() - zoneDim * dirOutside;
										if (!CWorld::GetIsLineOfSightClear(pTargetEntity->GetPosition(), posOutside,
												true, false, false, false, false, false, true))
											bClearViewOutside = false;
									}
									if (bClearViewOutside)
										garageDoorPos1 = posOutside;
								}
							}
						}

						if (pToGarageWeAreIn)
							garageCenter = CVector(
								pToGarageWeAreIn->GetGarageCenterX(), pToGarageWeAreIn->GetGarageCenterY(), 0.0f);
						else {
							garageDoorPos1.z = 0.0f;
							if (stairsZone == nil)
								garageCenter =
									CVector(pTargetEntity->GetPosition().x, pTargetEntity->GetPosition().y, 0.0f);
						}
						if (whichDoor == 1)
							garageCenterToDoor = garageDoorPos1 - garageCenter;
						else
							garageCenterToDoor = garageDoorPos2 - garageCenter;
						targetPos = pTargetEntity->GetPosition();
						ground = CWorld::FindGroundZFor3DCoord(targetPos.x, targetPos.y, targetPos.z, &foundGround);
						if (!foundGround)
							ground = targetPos.z - 0.2f;
						garageCenterToDoor.z = 0.0f;
						if (whichDoor == 1) {
							if (pToGarageWeAreIn == nil && stairs) {
								garageCenterToDoor.Normalise();
								if (stairsZone) {
									float zoneDim =
										Max(stairsZone->maxx - stairsZone->minx, stairsZone->maxy - stairsZone->miny);
									distGarageCam = zoneDim * 0.7f + 3.75f;
									garageCamPos = garageCenter + distGarageCam * garageCenterToDoor;
								} else { // how can this be true?
									distGarageCam = 3.75f;
									garageCamPos = garageDoorPos1 + distGarageCam * garageCenterToDoor;
								}
							} else {
								garageCenterToDoor.Normalise();
								garageCamPos = garageDoorPos1 + distGarageCam * garageCenterToDoor;
							}
						} else {
							garageCenterToDoor.Normalise();
							garageCamPos = garageDoorPos2 + distGarageCam * garageCenterToDoor;
						}
						if (PedZoomIndicator == CAM_ZOOM_TOPDOWN && !stairs) {
							garageCamPos = garageCenter;
							garageCamPos.z += FindPlayerPed()->GetPosition().z + 2.1f;
							if (pToGarageWeAreIn && garageCamPos.z > pToGarageWeAreIn->m_fSupX) // What?
								garageCamPos.z = pToGarageWeAreIn->m_fSupX;
						} else
							garageCamPos.z = ground + 3.1f;
						SetCamPositionForFixedMode(garageCamPos, CVector(0.0f, 0.0f, 0.0f));
						m_bGarageFixedCamPositionSet = true;
					}
				}
				if ((CGarages::CameraShouldBeOutside() || stairs) && m_bLookingAtPlayer == true &&
					m_bGarageFixedCamPositionSet == true) {
					if (pToGarageWeAreIn || stairs) {
						ReqMode = CCam::MODE_FIXED;
						m_bPlayerIsInGarage = true;
					}
				} else {
					if (m_bPlayerIsInGarage) {
						m_bJustCameOutOfGarage = true;
						m_bPlayerIsInGarage = false;
					}
					ReqMode = CCam::MODE_FOLLOWPED;
				}
			} else {
				if (m_bPlayerIsInGarage) {
					m_bJustCameOutOfGarage = true;
					m_bPlayerIsInGarage = false;
				}
				m_bGarageFixedCamPositionSet = false;
			}

			// Fallen into water
			if (Cams[ActiveCam].IsTargetInWater()) {
				if (Cams[ActiveCam].CamTargetEntity->IsPed() == true)
					ReqMode = CCam::MODE_PLAYER_FALLEN_WATER;
			} else
				Cams[ActiveCam].m_vecLastAboveWaterCamPosition = Cams[ActiveCam].Source;

			// Set top down
			if (PedZoomIndicator == CAM_ZOOM_TOPDOWN && !CCullZones::Cam1stPersonForPlayer() &&
				!CCullZones::CamNoRain() && !CCullZones::PlayerNoRain() && !m_bFirstPersonBeingUsed &&
				!m_bPlayerIsInGarage)
				ReqMode = CCam::MODE_TOP_DOWN_PED;

			// Weapon mode
			if (m_PlayerMode.Mode != CCam::MODE_NONE)
				ReqMode = m_PlayerMode.Mode;
			if (PlayerWeaponMode.Mode != CCam::MODE_NONE && !stairs) {
				if (PlayerWeaponMode.Mode == CCam::MODE_SNIPER || PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER ||
					PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON ||
					PlayerWeaponMode.Mode == CCam::MODE_HELICANNON_1STPERSON ||
					PlayerWeaponMode.Mode == CCam::MODE_SNIPER || PlayerWeaponMode.Mode == CCam::MODE_CAMERA ||
					PlayerWeaponMode.Mode == CCam::MODE_47 || Cams[ActiveCam].GetWeaponFirstPersonOn()) {
					// First person weapon mode
					if (PLAYER->GetPedState() == PED_SEEK_CAR) {
						if (ReqMode != CCam::MODE_TOP_DOWN_PED && !Cams[ActiveCam].GetWeaponFirstPersonOn())
							ReqMode = CCam::MODE_FOLLOWPED;
						else
							ReqMode = PlayerWeaponMode.Mode;
					} else
						ReqMode = PlayerWeaponMode.Mode;
				} else if (ReqMode != CCam::MODE_TOP_DOWN_PED) {
					// Syphon mode
					float deadPedDist = 4.0f;
					static bool PlaceForFixedWhenSniperFound = false;
					static float alivePedDist = 2.0f; // original name lost
					float pedDist;
					float playerTargetDist;
					bool targetDead = false;
					float fixedModeDist;
					float camAngle;
					CVector playerPos = pTargetEntity->GetPosition();
					CVector playerToTarget = m_cvecAimingTargetCoors - playerPos;
					CVector playerToCam = Cams[ActiveCam].Source - playerPos;

					if (PedZoomIndicator == CAM_ZOOM_1)
						deadPedDist = 2.25f;
					if (FindPlayerPed()->m_pPointGunAt || FindPlayerPed()->bForcedFreeAim) {
						CPed *target = (CPed *)FindPlayerPed()->m_pPointGunAt;
						//! @bug this need not be a ped
						if (target && (target->GetPedState() == PED_DEAD || target->GetPedState() == PED_DIE)) {
							targetDead = true;
							pedDist = deadPedDist;
						} else
							pedDist = alivePedDist;
						playerTargetDist = playerToTarget.Magnitude2D();
						camAngle = CGeneral::GetATanOfXY(playerToCam.x, playerToCam.y);
						ReqMode = PlayerWeaponMode.Mode;

						// Check whether to go to special fixed mode
						fixedModeDist = 0.0f;
						if ((ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT || ReqMode == CCam::MODE_SYPHON) &&
							(m_uiTransitionState == 0 || Cams[ActiveCam].Mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON) &&
							playerTargetDist < pedDist && targetDead) {
							if (ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT)
								fixedModeDist = 5.0f;
							else
								fixedModeDist = 5.6f;
							ReqMode = CCam::MODE_SPECIAL_FIXED_FOR_SYPHON;
						}
						if (ReqMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON) {
							if (!PlaceForFixedWhenSniperFound) {
								// Find position
								CEntity *entity = nil;
								CVector fixedPos = pTargetEntity->GetPosition();
								CColPoint colPoint;
								fixedPos.x += Cos(camAngle) * fixedModeDist;
								fixedPos.y += Sin(camAngle) * fixedModeDist;
								fixedPos.z += 1.15f;
								if (CWorld::ProcessLineOfSight(pTargetEntity->GetPosition(), fixedPos, colPoint, entity,
										true, false, false, true, false, true, true, false, false))
									SetCamPositionForFixedMode(colPoint.point, CVector(0.0f, 0.0f, 0.0f));
								else
									SetCamPositionForFixedMode(fixedPos, CVector(0.0f, 0.0f, 0.0f));
								PlaceForFixedWhenSniperFound = true;
							}
						} else
							PlaceForFixedWhenSniperFound = false;
					}
				}
			}
		}
	}

	// Process arrested player
	static int32 LastPedState;
	static int32 ThePickedArrestMode;
	bool startArrestCam = false;
	static bool beingArrested = false;
	stopArrestCam = false;
	CPed *player = PLAYER;
	if (player->GetPedState() == PED_ARRESTED)
		beingArrested = true;
	else if (beingArrested) {
		stopArrestCam = true;
		beingArrested = false;
	}
	if (LastPedState != PED_ARRESTED && player->GetPedState() == PED_ARRESTED) {
		if (CarZoomIndicator != CAM_ZOOM_1STPRS || !pTargetEntity->IsVehicle())
			startArrestCam = true;
	} else
		startArrestCam = false;
	LastPedState = player->GetPedState();
	if (startArrestCam == true) {
		ReqMode = CCam::MODE_ARRESTCAM_ONE;
		ThePickedArrestMode = CCam::MODE_ARRESTCAM_ONE;
		Cams[ActiveCam].ResetStatics = true;
	} else if (player->GetPedState() == PED_ARRESTED)
		ReqMode = ThePickedArrestMode;

	// Process dead player
	if (PLAYER->GetPedState() == PED_DEAD) {
		if (Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
			ReqMode = CCam::MODE_PED_DEAD_BABY;
		else {
			bool useArrestCam = false;
			CPed *target = (CPed *)pTargetEntity;
			if (target->IsPed()) {
				for (int32 i = 0; i < target->m_numNearPeds; i++) {
					CPed *ped = target->m_nearPeds[i];
					if (ped && ped->GetPedState() == PED_ARREST_PLAYER)
						if ((ped->GetPosition() - target->GetPosition()).Magnitude() < 4.0f) {
							ReqMode = CCam::MODE_ARRESTCAM_ONE;
							useArrestCam = true;
							Cams[ActiveCam].ResetStatics = true;
							break;
						}
				}
			}
			if (!useArrestCam) {
				if (FindPlayerPed() && FindPlayerPed()->m_pMyVehicle &&
					FindPlayerPed()->m_pMyVehicle->m_vehType == VEHICLE_TYPE_HELI)
					m_bLookingAtPlayer = true;
				ReqMode = CCam::MODE_PED_DEAD_BABY;
				Cams[ActiveCam].ResetStatics = true;
			}
		}
	}

	// Restore with a jump cut
	if (m_bRestoreByJumpCut == true) {
		if (ReqMode != CCam::MODE_FOLLOWPED && ReqMode != CCam::MODE_M16_1STPERSON && ReqMode != CCam::MODE_SNIPER &&
			ReqMode != CCam::MODE_ROCKETLAUNCHER && ReqMode != CCam::MODE_CAMERA && ReqMode != CCam::MODE_47 &&
			ReqMode != CCam::MODE_SYPHON && ReqMode != CCam::MODE_SYPHON_CRIM_IN_FRONT &&
			ReqMode != CCam::MODE_SPECIAL_FIXED_FOR_SYPHON && ReqMode != CCam::MODE_CAM_ON_A_STRING &&
			ReqMode != CCam::MODE_BEHINDCAR && ReqMode != CCam::MODE_BEHINDBOAT && !m_bUseMouse3rdPerson)
			SetCameraDirectlyBehindForFollowPed_CamOnAString();

		ReqMode = m_iModeToGoTo;
		Cams[ActiveCam].Mode = ReqMode;
		m_bJust_Switched = true;
		Cams[ActiveCam].ResetStatics = true;
		Cams[ActiveCam].m_cvecCamFixedModeVector = m_vecFixedModeVector;
		Cams[ActiveCam].CamTargetEntity = pTargetEntity;
		Cams[ActiveCam].m_cvecCamFixedModeSource = m_vecFixedModeSource;
		Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = m_vecFixedModeUpOffSet;
		Cams[ActiveCam].m_bCamLookingAtVector = false;
		if (Cams[(uint32)(ActiveCam + 1) % 2].m_vecLastAboveWaterCamPosition != CVector(0.0f, 0.0f, 0.0f))
			Cams[ActiveCam].m_vecLastAboveWaterCamPosition =
				Cams[(uint32)(ActiveCam + 1) % 2].m_vecLastAboveWaterCamPosition;
		m_bRestoreByJumpCut = false;
		Cams[ActiveCam].ResetStatics = true;
		if (pTargetEntity)
			pTargetEntity->RegisterReference(&pTargetEntity);
		if (Cams[ActiveCam].CamTargetEntity)
			Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		CarZoomValueSmooth = CarZoomValue;
		m_fPedZoomValueSmooth = m_fPedZoomValue;
		m_uiTransitionState = 0;
		m_vecDoingSpecialInterPolation = false;
	}

	if (gbModelViewer)
		ReqMode = CCam::MODE_MODELVIEW;

	// Turn on Obbe's cam
	bool canUseObbeCam = true;
	if (pTargetEntity) {
		if (!pTargetEntity->IsVehicle()) {
			if (PedZoomIndicator == CAM_ZOOM_CINEMATIC)
				m_bObbeCinematicPedCamOn = true;
		} else {
			if (CarZoomIndicator == CAM_ZOOM_CINEMATIC)
				m_bObbeCinematicCarCamOn = true;
		}
	}
	if (m_bTargetJustBeenOnTrain == true || ReqMode == CCam::MODE_PED_DEAD_BABY ||
		ReqMode == CCam::MODE_PLAYER_FALLEN_WATER || ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT ||
		ReqMode == CCam::MODE_SYPHON || ReqMode == CCam::MODE_SNIPER ||
		ReqMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON || ReqMode == CCam::MODE_ROCKETLAUNCHER ||
		ReqMode == CCam::MODE_PLAYER_FALLEN_WATER || ReqMode == CCam::MODE_ARRESTCAM_ONE ||
		ReqMode == CCam::MODE_ARRESTCAM_TWO || ReqMode == CCam::MODE_M16_1STPERSON || ReqMode == CCam::MODE_FIGHT_CAM ||
		ReqMode == CCam::MODE_SNIPER_RUNABOUT || ReqMode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
		ReqMode == CCam::MODE_M16_1STPERSON_RUNABOUT || ReqMode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
		ReqMode == CCam::MODE_1STPERSON_RUNABOUT || ReqMode == CCam::MODE_HELICANNON_1STPERSON ||
		ReqMode == CCam::MODE_CAMERA || ReqMode == CCam::MODE_47 || WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT ||
		m_bJustCameOutOfGarage || m_bPlayerIsInGarage)
		canUseObbeCam = false;

	// m_bInitialNodeFound: cinema camera ordered by the script
	if (m_bObbeCinematicPedCamOn && canUseObbeCam == true || m_bInitialNodeFound && !pTargetEntity->IsVehicle())
		ProcessObbeCinemaCameraPed();
	else if (m_bObbeCinematicCarCamOn && canUseObbeCam == true || m_bInitialNodeFound) {
		if (pTargetEntity->IsVehicle() &&
			(((CVehicle *)pTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
				((CVehicle *)pTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE))
			ProcessObbeCinemaCameraHeli();
		else if (pTargetEntity->IsVehicle() &&
			(((CVehicle *)pTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT ||
				((CVehicle *)pTargetEntity)->GetVehicleType() == VEHICLE_TYPE_JETSKI))
			ProcessObbeCinemaCameraBoat();
		else
			ProcessObbeCinemaCameraCar();
	} else {
		if (m_bPlayerIsInGarage) {
			if (m_bObbeCinematicCarCamOn)
				switchByJumpCut = true;
			else
				switchByJumpCut = false;
		}
		canUseObbeCam = false;
		DontProcessObbeCinemaCamera();
	}

	// Start the transition or do a jump cut
	if (m_bLookingAtPlayer == true) {
		// Going into top down modes normally needs a jump cut (but see below)
		if (ReqMode == CCam::MODE_TOPDOWN || ReqMode == CCam::MODE_1STPERSON || ReqMode == CCam::MODE_TOP_DOWN_PED)
			switchByJumpCut = true;
		// Going from top down to vehicle
		else if (ReqMode == CCam::MODE_CAM_ON_A_STRING || ReqMode == CCam::MODE_BEHINDBOAT) {
			switch (Cams[ActiveCam].Mode)
			case CCam::MODE_TOPDOWN:
			case CCam::MODE_1STPERSON:
			case CCam::MODE_TOP_DOWN_PED: switchByJumpCut = true;
		} else if (ReqMode == CCam::MODE_FIXED) {
			if (Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN)
				switchByJumpCut = true;
		}

		// Going into Syphon mode
		if ((ReqMode == CCam::MODE_SYPHON || ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT) && pTargetEntity &&
			pTargetEntity->IsPed()) {
			if (ReqMode == CCam::MODE_SYPHON && Cams[ActiveCam].Mode == CCam::MODE_FOLLOWPED) {
				CPed *ped = (CPed *)pTargetEntity;
				float heading = 0.0f;
				if (ped->m_pPointGunAt) {
					CVector dir = ped->m_pPointGunAt->GetPosition() - ped->GetPosition();
					heading = Atan2(-dir.x, dir.y) - HALFPI;
				} else
					heading = Atan2(-ped->GetForward().x, ped->GetForward().y) - HALFPI;
				if (Cams[ActiveCam].Beta + PI < heading)
					heading -= TWOPI;
				else if (heading < Cams[ActiveCam].Beta - PI)
					heading += TWOPI;
				if (Abs(heading - Cams[ActiveCam].Beta) > DEGTORAD(30.0f))
					switchByJumpCut = true;
			} else
				switchByJumpCut = true;
		}

		// Top down modes can interpolate between each other
		if (ReqMode == CCam::MODE_TOPDOWN) {
			if (Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED || Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
				switchByJumpCut = false;
		} else if (ReqMode == CCam::MODE_TOP_DOWN_PED) {
			if (Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN || Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
				switchByJumpCut = false;
		}

		if ((ReqMode == CCam::MODE_1STPERSON || ReqMode == CCam::MODE_SNIPER || ReqMode == CCam::MODE_M16_1STPERSON ||
				ReqMode == CCam::MODE_ROCKETLAUNCHER || ReqMode == CCam::MODE_SNIPER_RUNABOUT ||
				ReqMode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT || ReqMode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
				ReqMode == CCam::MODE_FIGHT_CAM_RUNABOUT || ReqMode == CCam::MODE_1STPERSON_RUNABOUT ||
				ReqMode == CCam::MODE_HELICANNON_1STPERSON || ReqMode == CCam::MODE_ARRESTCAM_ONE ||
				ReqMode == CCam::MODE_ARRESTCAM_TWO || ReqMode == CCam::MODE_CAMERA || ReqMode == CCam::MODE_47) &&
			pTargetEntity->IsPed()) {
			// Going into any 1st person mode is a jump cut
			switchByJumpCut = true;
		} else if (ReqMode == CCam::MODE_FIXED && m_bPlayerIsInGarage == true) {
			// Going from 1st peron mode into garage
			if (Cams[ActiveCam].Mode == CCam::MODE_SNIPER || Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
				Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER || Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
				Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED || stairs ||
				Cams[ActiveCam].Mode == CCam::MODE_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT || Cams[ActiveCam].Mode == CCam::MODE_CAMERA ||
				Cams[ActiveCam].Mode == CCam::MODE_47) {
				if (pTargetEntity && pTargetEntity->IsVehicle())
					switchByJumpCut = true;
			}
		} else if (ReqMode == CCam::MODE_FOLLOWPED) {
			bool syphonJumpCut = false;
			if (Cams[ActiveCam].Mode == CCam::MODE_SYPHON || Cams[ActiveCam].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT)
				if (!((CPed *)pTargetEntity)->CanWeRunAndFireWithWeapon())
					syphonJumpCut = true;
			if (Cams[ActiveCam].Mode == CCam::MODE_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
				Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
				Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY || Cams[ActiveCam].Mode == CCam::MODE_ARRESTCAM_ONE ||
				Cams[ActiveCam].Mode == CCam::MODE_ARRESTCAM_TWO || Cams[ActiveCam].Mode == CCam::MODE_PILLOWS_PAPS ||
				Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN ||
				Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED || Cams[ActiveCam].Mode == CCam::MODE_CAMERA ||
				Cams[ActiveCam].Mode == CCam::MODE_47 || syphonJumpCut || stopArrestCam) {
				if (!m_bJustCameOutOfGarage) {
					if (Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
						Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
						Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
						Cams[ActiveCam].Mode == CCam::MODE_1STPERSON ||
						Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
						Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
						Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
						Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
						Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT ||
						Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
						Cams[ActiveCam].Mode == CCam::MODE_47) { // not MODE_CAMERA
						float angle = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y) - HALFPI;
						((CPed *)pTargetEntity)->m_fRotationCur = angle;
						((CPed *)pTargetEntity)->m_fRotationDest = angle;
					}
					switchByJumpCut = true;
					m_bUseTransitionBeta = true;
					if (Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED) {
						CVector front = Cams[ActiveCam].Source - FindPlayerPed()->GetPosition();
						front.z = 0.0f;
						front.Normalise();
						if (front.x == 0.001f && front.y == 0.001f)
							front.y = 1.0f;
						Cams[ActiveCam].m_fTransitionBeta = CGeneral::GetATanOfXY(front.x, front.y);
					} else
						Cams[ActiveCam].m_fTransitionBeta =
							CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y) + PI;
				}
			}
			if (m_bCameraJustRestored)
				switchByJumpCut = true;
		} else if (ReqMode == CCam::MODE_FIGHT_CAM) {
			if (Cams[ActiveCam].Mode == CCam::MODE_1STPERSON)
				switchByJumpCut = true;
		} else if (ReqMode == CCam::MODE_LIGHTHOUSE)
			switchByJumpCut = true;
		else if (ReqMode == CCam::MODE_ARRESTCAM_ONE || ReqMode == CCam::MODE_ARRESTCAM_TWO)
			switchByJumpCut = true;
		else if (ReqMode == CCam::MODE_PED_DEAD_BABY)
			switchByJumpCut = true;
		else if (Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY && ReqMode != CCam::MODE_PED_DEAD_BABY)
			switchByJumpCut = true;

		if (ReqMode != Cams[ActiveCam].Mode && Cams[ActiveCam].CamTargetEntity == nil)
			switchByJumpCut = true;

		if (m_bPlayerIsInGarage && pToGarageWeAreIn) {
			if (pToGarageWeAreIn->m_eGarageType == GARAGE_BOMBSHOP1 ||
				pToGarageWeAreIn->m_eGarageType == GARAGE_BOMBSHOP2 ||
				pToGarageWeAreIn->m_eGarageType == GARAGE_BOMBSHOP3) {
				if (pTargetEntity->IsVehicle() && pTargetEntity->GetModelIndex() == MI_MRWHOOP &&
					ReqMode != Cams[ActiveCam].Mode)
					switchByJumpCut = true;
			}
		}

		if ((m_uiTransitionState == 0 || switchByJumpCut == true) && ReqMode != Cams[ActiveCam].Mode) {
			if (switchByJumpCut == true) {
				if (!m_bPlayerIsInGarage || m_bJustCameOutOfGarage) {
					if (ReqMode != CCam::MODE_FOLLOWPED && ReqMode != CCam::MODE_M16_1STPERSON &&
						ReqMode != CCam::MODE_SNIPER && ReqMode != CCam::MODE_ROCKETLAUNCHER &&
						ReqMode != CCam::MODE_CAMERA && ReqMode != CCam::MODE_47 && ReqMode != CCam::MODE_SYPHON &&
						ReqMode != CCam::MODE_1STPERSON && ReqMode != CCam::MODE_SYPHON_CRIM_IN_FRONT &&
						ReqMode != CCam::MODE_SPECIAL_FIXED_FOR_SYPHON && !m_bUseMouse3rdPerson)
						SetCameraDirectlyBehindForFollowPed_CamOnAString();
				}
				Cams[ActiveCam].Mode = ReqMode;
				m_bJust_Switched = true;
				Cams[ActiveCam].m_cvecCamFixedModeVector = m_vecFixedModeVector;
				Cams[ActiveCam].CamTargetEntity = pTargetEntity;
				Cams[ActiveCam].m_cvecCamFixedModeSource = m_vecFixedModeSource;
				Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = m_vecFixedModeUpOffSet;
				Cams[ActiveCam].m_bCamLookingAtVector = m_bLookingAtVector;
				Cams[ActiveCam].m_vecLastAboveWaterCamPosition =
					Cams[(uint32)(ActiveCam + 1) % 2].m_vecLastAboveWaterCamPosition;
				CarZoomValueSmooth = CarZoomValue;
				m_fPedZoomValueSmooth = m_fPedZoomValue;
				m_uiTransitionState = 0;
				m_vecDoingSpecialInterPolation = false;
				m_bStartInterScript = false;
				Cams[ActiveCam].ResetStatics = true;
				if (pTargetEntity)
					pTargetEntity->RegisterReference(&pTargetEntity);
				if (Cams[ActiveCam].CamTargetEntity)
					Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
			} else if (!m_bWaitForInterpolToFinish) {
				StartTransition(ReqMode);
				if (pTargetEntity)
					pTargetEntity->RegisterReference(&pTargetEntity);
				if (Cams[ActiveCam].CamTargetEntity)
					Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
			}
		} else if (m_uiTransitionState != 0 && ReqMode != Cams[ActiveCam].Mode) {
			bool startTransition = true;
			if (ReqMode == CCam::MODE_FIGHT_CAM || Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM)
				startTransition = false;
			if (ReqMode == CCam::MODE_FOLLOWPED && Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM)
				startTransition = false;

			if (!m_bWaitForInterpolToFinish && m_bLookingAtPlayer && m_uiTransitionState != 0) {
				CVector playerDist;
				playerDist.x = FindPlayerPed()->px - px;
				playerDist.y = FindPlayerPed()->py - py;
				playerDist.z = FindPlayerPed()->pz - pz;
				// if player is too far away, keep interpolating and don't transition
				if (pTargetEntity && pTargetEntity->IsPed()) {
					if (playerDist.Magnitude() > 17.5f &&
						(ReqMode == CCam::MODE_SYPHON || ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT))
						m_bWaitForInterpolToFinish = true;
				}
			}
			if (m_bWaitForInterpolToFinish == true)
				startTransition = false;

			if (startTransition) {
				StartTransitionWhenNotFinishedInter(ReqMode);
				if (pTargetEntity)
					pTargetEntity->RegisterReference(&pTargetEntity);
				if (Cams[ActiveCam].CamTargetEntity)
					Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
			}
		} else if (ReqMode == CCam::MODE_FIXED && pTargetEntity != Cams[ActiveCam].CamTargetEntity &&
			m_bPlayerIsInGarage) {
			if (m_uiTransitionState == 0)
				StartTransition(ReqMode);
			else
				StartTransitionWhenNotFinishedInter(ReqMode);
			if (pTargetEntity)
				pTargetEntity->RegisterReference(&pTargetEntity);
			if (Cams[ActiveCam].CamTargetEntity)
				Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		}
	} else {
		// not following player
		bool jumpCutTo1stPrs = false;
		bool useWeaponMode = false;
		if (m_bEnable1rstPersonCamCntrlsScript == true || m_bAllow1rstPersonWeaponsCamera == true) {
			if (ReqMode == CCam::MODE_1STPERSON) {
				if (Cams[ActiveCam].Mode != CCam::MODE_1STPERSON)
					jumpCutTo1stPrs = true;
			} else if ((PlayerWeaponMode.Mode == CCam::MODE_SNIPER || PlayerWeaponMode.Mode == CCam::MODE_1STPERSON ||
						   PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER) &&
				CPad::GetPad(0)->GetTarget() && m_bAllow1rstPersonWeaponsCamera) {
				jumpCutTo1stPrs = true;
				useWeaponMode = true;
			} else if (Cams[ActiveCam].Mode != m_iModeToGoTo) {
				m_bStartInterScript = true;
				m_iTypeOfSwitch = JUMP_CUT;
				CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_CAMERA);
			}
		}

		if (m_uiTransitionState == 0 && m_bStartInterScript == true && m_iTypeOfSwitch == INTERPOLATION) {
			ReqMode = m_iModeToGoTo;
			StartTransition(ReqMode);
			if (pTargetEntity)
				pTargetEntity->RegisterReference(&pTargetEntity);
			if (Cams[ActiveCam].CamTargetEntity)
				Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		} else if (m_uiTransitionState != 0 && m_bStartInterScript == true && m_iTypeOfSwitch == INTERPOLATION) {
			ReqMode = m_iModeToGoTo;
			StartTransitionWhenNotFinishedInter(ReqMode);
			if (pTargetEntity)
				pTargetEntity->RegisterReference(&pTargetEntity);
			if (Cams[ActiveCam].CamTargetEntity)
				Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		} else if (m_bStartInterScript == true && m_iTypeOfSwitch == JUMP_CUT || jumpCutTo1stPrs) {
			m_uiTransitionState = 0;
			m_vecDoingSpecialInterPolation = false;
			if (m_bEnable1rstPersonCamCntrlsScript == true && ReqMode == CCam::MODE_1STPERSON)
				Cams[ActiveCam].Mode = ReqMode;
			else if (useWeaponMode)
				Cams[ActiveCam].Mode = PlayerWeaponMode.Mode;
			else
				Cams[ActiveCam].Mode = m_iModeToGoTo;
			m_bJust_Switched = true;
			Cams[ActiveCam].ResetStatics = true;
			Cams[ActiveCam].m_cvecCamFixedModeVector = m_vecFixedModeVector;
			Cams[ActiveCam].CamTargetEntity = pTargetEntity;
			Cams[ActiveCam].m_cvecCamFixedModeSource = m_vecFixedModeSource;
			Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = m_vecFixedModeUpOffSet;
			Cams[ActiveCam].m_bCamLookingAtVector = m_bLookingAtVector;
			Cams[ActiveCam].m_vecLastAboveWaterCamPosition =
				Cams[(uint32)(ActiveCam + 1) % 2].m_vecLastAboveWaterCamPosition;
			m_bJust_Switched = true;
			if (pTargetEntity)
				pTargetEntity->RegisterReference(&pTargetEntity);
			if (Cams[ActiveCam].CamTargetEntity)
				Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
			CarZoomValueSmooth = CarZoomValue;
			m_fPedZoomValueSmooth = m_fPedZoomValue;
		}
	}

	m_bStartInterScript = false;

	if (Cams[ActiveCam].CamTargetEntity == nil)
		Cams[ActiveCam].CamTargetEntity = pTargetEntity;

	// Ped visibility
	if (Cams[ActiveCam].Mode == CCam::MODE_FLYBY ||
		pTargetEntity->IsPed() &&
			(Cams[ActiveCam].Mode == CCam::MODE_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
				Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_CAMERA ||
				Cams[ActiveCam].Mode == CCam::MODE_47 || Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
				Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER))
		FindPlayerPed()->bIsVisible = false;
	else
		FindPlayerPed()->bIsVisible = true;

	bool switchedFromObbe = false;
	if (!canUseObbeCam && WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) {
		RestoreWithJumpCut();
		switchedFromObbe = true;
		SetCameraDirectlyBehindForFollowPed_CamOnAString();
	}

	if (PrevMode != Cams[ActiveCam].Mode || switchedFromObbe || PrevMode == CCam::MODE_FOLLOWPED ||
		PrevMode == CCam::MODE_CAM_ON_A_STRING)
		if (CPad::GetPad(0)->CycleCameraModeJustDown() &&
			(m_bLookingAtPlayer == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) && !m_WideScreenOn) {
			if (WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) {
				if (bSwitchedToObbeCam == true)
					DMAudio.PlayFrontEndSound(SOUND_HUD, 0);
			} else
				DMAudio.PlayFrontEndSound(SOUND_HUD, 0);
		}
}

// 28cc58
void
CamShakeNoPos(CCamera *camera, float strength)
{
	float curForce = MaxA(
		MinA(camera->m_fCamShakeForce - (CTimer::GetTimeInMilliseconds() - camera->m_uiCamShakeStart) / 1000.0f, 2.0f),
		0.0f);
	if (strength > curForce) {
		camera->m_fCamShakeForce = strength;
		camera->m_uiCamShakeStart = CTimer::GetTimeInMilliseconds();
	}
}

// 28ccf0
void
CCamera::CamShake(float strength, float x, float y, float z)
{
	CVector dist;
	dist.x = Cams[ActiveCam].Source.x - x;
	dist.y = Cams[ActiveCam].Source.y - y;
	dist.z = Cams[ActiveCam].Source.z - z;
	// a bit complicated...
	float dist2d = Sqrt(SQR(dist.x) + SQR(dist.y));
	float dist3d = Sqrt(SQR(dist2d) + SQR(dist.z));
	if (dist3d > 100.0f)
		dist3d = 100.0f;
	if (dist3d < 0.0f)
		dist3d = 0.0f;
	float mult = 1.0f + dist3d * -0.01f;

	float curForce = MaxA(
		MinA((m_fCamShakeForce - (CTimer::GetTimeInMilliseconds() - m_uiCamShakeStart) / 1000.0f) * mult, 2.0f), 0.0f);
	strength = mult * strength;
	if (strength > curForce) {
		m_fCamShakeForce = strength;
		m_uiCamShakeStart = CTimer::GetTimeInMilliseconds();
	}
}

// 28ce60
void
CCamera::ClearPlayerWeaponMode()
{
	if (CSpecialFX::bSnapShotActive == true)
		return;
	m_mblur.ClearSniperBlur();
	if (PlayerWeaponMode.Mode == CCam::MODE_SNIPER || PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER ||
		PlayerWeaponMode.Mode == CCam::MODE_CAMERA || PlayerWeaponMode.Mode == CCam::MODE_47 ||
		PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON)
		CHud::Instance()->m_cameraDontDisplayRadar = 0;
	PlayerWeaponMode.Mode = CCam::MODE_NONE;
}

// 376c40
#ifdef LCS_64
#include "chunk.h"
#include "native.h"
static base::sChunkHeader *gPathChunk; // in the streaming heap, where it may be moved: nothing points into it
static uint8 *gPathCopy;
static CCamPathSplines gPathSplines[MAX_NUM_OF_SPLINETYPES];
#endif
void
CCamera::DeleteCutSceneCamDataMemory()
{
	if (m_arrPathArray) {
#ifdef LCS_64
		CStreaming::UnregisterPointer(&gPathChunk, false);
		cSmallHeap::msInstance.Free(gPathChunk);
		delete[] gPathCopy;
		gPathCopy = nil;
#else
		CStreaming::UnregisterPointer(&m_arrPathArray, false);
		cSmallHeap::msInstance.Free((uint8 *)m_arrPathArray - 0x20); // the chunk header lies in front
#endif
		m_arrPathArray = nil;
	}
}

// 28cf00
void
CCamera::DontProcessObbeCinemaCamera()
{
	bDidWeProcessAnyCinemaCam = false;
}

// 28cf08
void
CCamera::DrawBordersForWideScreen()
{
	CSprite2d::DrawRect(CRect(0.0f, m_ScreenReductionPercentage * 1.36f, 480.0f, 0.0f), CRGBA(0, 0, 0, 255), true);
	CSprite2d::DrawRect(
		CRect(0.0f, 272.0f, 480.0f, 272.0f - m_ScreenReductionPercentage * 1.36f), CRGBA(0, 0, 0, 255), true);
}

// 28d038
void
CCamera::Fade(float timeout, int16 direction)
{
	if (GetScreenFadeStatus() == FADE_2 && direction != FADE_OUT) {
		CTimer::Suspend();
		Process();
		CStreaming::LoadScene(GetPosition());
		LoadSplash(GetLevelSplashScreen(CGame::currLevel));
		EnsureAsMuchOfStreamingMemIsAsMovableAsPossible();
		cSmallHeap::msInstance.DefragmentAll();
		CStreaming::FixupAfterDefrag();
		pTimeCycle->m_ExtraColourInter = pTimeCycle->m_bExtraColourOn ? 1.0f : 0.0f;
		pTimeCycle->ForceUpdate();
		CTimer::Resume();
		gbLoadingSplash = false;
	}
	m_bFading = true;
	m_bFadingStatusForScript = true;
	m_iFadingDirection = direction;
	m_fTimeToFadeOut = timeout;
	if (!m_bIgnoreFadingStuffForMusic) {
		m_bMusicFading = true;
		m_iMusicFadingDirection = direction;
		m_fTimeToFadeMusic = timeout;
	}
}

// 28d170
void
CCamera::FinishCutscene()
{
	SetPercentAlongCutScene(100.0f);
	m_fPositionAlongSpline = 1.0f;
	m_bcutsceneFinished = true;
}

CCamera TheCamera; // 386ea0 (table: CCamera::CCamera) is the static initialiser of this file
// 28d1b0
bool
CCamera::Find3rdPersonCamTargetVector(float dist, CVector pos, CVector &source, CVector &target)
{
	if (CPad::GetPad(0)->GetLookBehindForPed()) {
		source = pos;
		target = source + dist * Cams[ActiveCam].CamTargetEntity->GetForward();
	} else {
		float multX = 1.8f * CDraw::GetAspectRatio();
		float halfFov = 0.5f * Cams[ActiveCam].FOV;
		float multY = 0.9f * Cams[ActiveCam].FOV;
		float angleX = DEGTORAD((m_f3rdPersonCHairMultX - 0.5f) * multX * halfFov);
		float angleY = DEGTORAD((0.5f - m_f3rdPersonCHairMultY) * multY);
		source = Cams[ActiveCam].Source;
		target = Cams[ActiveCam].Front;
		target += Cams[ActiveCam].Up * Tan(angleY);
		target += CrossProduct(Cams[ActiveCam].Front, Cams[ActiveCam].Up) * Tan(angleX);
		target.Normalise();
		source += DotProduct(pos - source, target) * target;
		target = source + dist * target;
		return true;
	}
	return false;
}

// 28d570
float
CCamera::Find3rdPersonQuickAimPitch()
{
	float mult = 0.9f * Cams[ActiveCam].FOV;
	float rot = (0.5f - m_f3rdPersonCHairMultY) * mult;
	rot = DEGTORAD(rot);
	rot += Asin(Max(-1.0f, Min(1.0f, Cams[ActiveCam].Front.z)));
	return -rot;
}

// 28d618
uint32
CCamera::GetCutSceneFinishTime()
{
	uint32 cam = ActiveCam;
	if (Cams[cam].Mode == CCam::MODE_FLYBY)
		return Cams[cam].m_uiFinishTime;
	uint32 nextCam = (cam + 1) % 2;
	if (Cams[nextCam].Mode == CCam::MODE_FLYBY)
		return Cams[nextCam].m_uiFinishTime;
	return 0;
}

// 28d670
uint8
CCamera::GetFadingStatusForScript()
{
	return m_bFadingStatusForScript;
}

// 28d6a0
uint8
CCamera::Get_Just_Switched_Status()
{
	return m_bJust_Switched;
}

// 28d6a8
int32
CCamera::GetScreenFadeStatus()
{
	if (m_fFLOATingFade == 0.0f)
		return FADE_0;
	if (m_fFLOATingFade == 255.0f)
		return FADE_2;
	return FADE_1;
}

// 28d6f0
CVector &
CCamera::GetGameCamPosition()
{
	return m_vecGameCamPos;
}

// 28d6f8
bool
CCamera::GetLookingLRBFirstPerson()
{
	if (Cams[ActiveCam].Mode == CCam::MODE_1STPERSON && Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD)
		return true;
	return false;
}

// 28d738
int32
CCamera::GetLookDirection()
{
	if (Cams[ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING || Cams[ActiveCam].Mode == CCam::MODE_1STPERSON ||
		Cams[ActiveCam].Mode == CCam::MODE_BEHINDBOAT || Cams[ActiveCam].Mode == CCam::MODE_FOLLOWPED)
		if (Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD)
			return Cams[ActiveCam].DirectionWasLooking;
	return LOOKING_FORWARD;
}

// 28d7b0
bool
CCamera::GetLookingForwardFirstPerson()
{
	if (Cams[ActiveCam].Mode == CCam::MODE_1STPERSON && Cams[ActiveCam].DirectionWasLooking == LOOKING_FORWARD)
		return true;
	return false;
}

// 28d7f0
bool
CCamera::GetArrPosForVehicleType(eVehicleAppearance apperance, int32 &index)
{
	switch (apperance) {
	case VEHICLE_APPEARANCE_CAR: index = 0; return true;
	case VEHICLE_APPEARANCE_BIKE: index = 1; return true;
	case VEHICLE_APPEARANCE_HELI: index = 2; return true;
	case VEHICLE_APPEARANCE_PLANE: index = 3; return true;
	case VEHICLE_APPEARANCE_BOAT: index = 4; return true;
	default: return false;
	}
}

// 28d858
float
CCamera::GetPositionAlongSpline()
{
	return m_fPositionAlongSpline;
}

// 28d860
void
CCamera::Init()
{
	memset(this, 0, sizeof(CCamera)); // this is fine, no vtable
	m_arrPathArray = nil;
	m_pRslCamera = nil;
	m_bPlayerWasOnBike = false;
	m_fPositionAlongSpline = 0.0f;
	m_bCameraJustRestored = false;
	m_bPedZoomSwitchFrozen = false;
	Cams[0].Init();
	Cams[1].Init();
	Cams[2].Init();
	Cams[0].Mode = CCam::MODE_FOLLOWPED;
	Cams[1].Mode = CCam::MODE_FOLLOWPED;
	m_bEnable1rstPersonCamCntrlsScript = false;
	m_bAllow1rstPersonWeaponsCamera = false;
	Cams[0].m_fMinRealGroundDist = 1.85f;
	Cams[0].m_fTargetCloseInDist = 2.0837801f - Cams[0].m_fMinRealGroundDist;
	Cams[0].m_fTargetZoomOneZExtra = 0.06f;
	Cams[0].m_fTargetZoomTwoZExtra = -0.1f;
	Cams[0].m_fTargetZoomThreeZExtra = -0.07f;
	m_bMoveCamToAvoidGeom = false;
	ClearPlayerWeaponMode();
	m_bInATunnelAndABigVehicle = false;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	Cams[0].CamTargetEntity = nil;
	Cams[1].CamTargetEntity = nil;
	Cams[2].CamTargetEntity = nil;
	Cams[0].m_fCamBufferedHeight = 0.0f;
	Cams[0].m_fCamBufferedHeightSpeed = 0.0f;
	Cams[1].m_fCamBufferedHeight = 0.0f;
	Cams[1].m_fCamBufferedHeightSpeed = 0.0f;
	Cams[0].m_bCamLookingAtVector = false;
	Cams[1].m_bCamLookingAtVector = false;
	Cams[2].m_bCamLookingAtVector = false;
	m_fFractionInterToStopMoving = 0.25f;
	m_fFractionInterToStopCatchUp = 0.75f;
	m_bScriptParametersSetForInterPol = false;
	m_uiCamShakeStart = 0;
	m_fCamShakeForce = 0.0f;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	m_bIgnoreFadingStuffForMusic = false;
	m_bWaitForInterpolToFinish = false;
	pToGarageWeAreIn = nil;
	pToGarageWeAreInForHackAvoidFirstPerson = nil;
	m_bPlayerIsInGarage = false;
	m_bJustCameOutOfGarage = false;
	m_fNearClipScript = 0.9f;
	m_bUseNearClipScript = false;
	m_vecDoingSpecialInterPolation = false;
	m_bAboveGroundTrainNodesLoaded = false;
	m_bBelowGroundTrainNodesLoaded = false;
	m_bRestoreVolumeAfterWideScreen = false;
	m_WideScreenOn = false;
	m_bRestoreByJumpCut = false;
	CarZoomIndicator = CAM_ZOOM_2;
	PedZoomIndicator = CAM_ZOOM_2;
	CarZoomValueSmooth = 0.0f;
	m_fPedZoomValueSmooth = 0.0f;
	pTargetEntity = nil;
	if (FindPlayerVehicle() == nil)
		pTargetEntity = PLAYER;
	else
		pTargetEntity = FindPlayerVehicle();
	m_bInitialNodeFound = false;
	m_ScreenReductionPercentage = 0.0f;
	m_WideScreenOn = false;
	m_bWantsToSwitchWidescreenOff = false;
	WorldViewerBeingUsed = false;
	m_PedOrientForBehindOrInFront = 0.0f;
	if (!gbWantToRestart) {
		m_bFading = false;
		m_bFadingStatusForScript = false;
		CDraw::FadeValue = 0;
		m_fFLOATingFade = 0.0f;
		m_bMusicFading = false;
		m_fTimeToFadeMusic = 0.0f;
		m_fFLOATingFadeMusic = 0.0f;
		m_fMouseAccelHorzntl = 0.0025f;
		m_fMouseAccelVertical = 0.003f;
	}
	if (gbWantToRestart == true)
		m_fTimeToFadeMusic = 0.0f;
	m_bStartingSpline = false;
	m_iTypeOfSwitch = INTERPOLATION;
	m_bUseScriptZoomValuePed = false;
	m_bUseScriptZoomValueCar = false;
	m_fPedZoomValueScript = 0.0f;
	m_fCarZoomValueScript = 0.0f;
	m_bUseSpecialFovTrain = false;
	m_iModeToGoTo = CCam::MODE_FOLLOWPED;
	m_bJust_Switched = false;
	m_bUseTransitionBeta = false;
	SetScale(1.0f);
	m_bTargetJustBeenOnTrain = false;
	m_bInitialNoNodeStaticsSet = false;
	m_uiTimeLastChange = 0;
	m_bIdleOn = false;
	LODDistMultiplier = 1.0f;
	m_bCamDirectlyBehind = false;
	m_bCamDirectlyInFront = false;
	m_bGarageFixedCamPositionSet = false;
	m_mblur.Reset();
	m_bCullZoneChecksOn = false;
	m_bFailedCullZoneTestPreviously = false;
	m_iZoneCullFrameNumWereAt = 0;
	m_CameraAverageSpeed = 0.0f;
	m_CameraSpeedSoFar = 0.0f;
	m_PreviousCameraPosition = CVector(0.0f, 0.0f, 0.0f);
	m_iWorkOutSpeedThisNumFrames = 4;
	m_iNumFramesSoFar = 0;
	m_bJustInitalised = true;
	m_uiTransitionState = 0;
	m_uiTimeTransitionStart = 0;
	m_bLookingAtPlayer = true;
	m_f3rdPersonCHairMultX = 0.53f;
	m_f3rdPersonCHairMultY = 0.47f;
	m_fAvoidTheGeometryProbsTimer = 0.0f;
	m_fFLOATingFade = 255.0f;
	CDraw::FadeValue = 255;
}

// 28dc50
bool
CCamera::IsItTimeForNewcam(int32 obbeMode, int32 time)
{
	CVehicle *veh;
	uint32 t = time;
	CVector fwd;

	if (obbeMode < 0)
		return true;
	switch (obbeMode) {
	case OBBE_WHEEL:
		veh = FindPlayerVehicle();
		if (veh) {
			if ((veh->GetVehicleType() == VEHICLE_TYPE_BOAT || veh->GetVehicleType() == VEHICLE_TYPE_JETSKI) &&
				ModelIndexOf(pTargetEntity) != MI_SKIMMER)
				return true;
			if (veh->GetModelIndex() == MI_RHINO)
				return true;
			if (!CWorld::GetIsLineOfSightClear(pTargetEntity->GetPosition(), Cams[ActiveCam].Source, true, false, false,
					false, false, false, false, false))
				return true;
		}
		if (CTimer::GetTimeInMilliseconds() > t + 5000)
			return true;
		SetNearClipScript(0.6f);
		break;

	case OBBE_1:
		if (FindPlayerVehicle() &&
			(FindPlayerVehicle()->GetVehicleType() == VEHICLE_TYPE_BOAT ||
				FindPlayerVehicle()->GetVehicleType() == VEHICLE_TYPE_JETSKI) &&
			ModelIndexOf(pTargetEntity) != MI_SKIMMER)
			return true;
		if (!CWorld::GetIsLineOfSightClear(
				FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 40.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 2.5f)
			return true;
		break;

	case OBBE_2:
		if (FindPlayerVehicle() &&
			(FindPlayerVehicle()->GetVehicleType() == VEHICLE_TYPE_BOAT ||
				FindPlayerVehicle()->GetVehicleType() == VEHICLE_TYPE_JETSKI) &&
			ModelIndexOf(pTargetEntity) != MI_SKIMMER)
			return true;
		if (!CWorld::GetIsLineOfSightClear(
				FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;
		if (fwd.Magnitude() < 2.0f) {
			// very close, fix near clip
			float clip = fwd.Magnitude() * 0.5f;
			if (clip < 0.05f)
				clip = 0.05f;
			SetNearClipScript(clip);
		}
		// too far and driving away from cam
		if (fwd.Magnitude() > 29.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 2.0f)
			return true;
		break;

	case OBBE_3:
		if (!CWorld::GetIsLineOfSightClear(
				FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 48.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		break;

	case OBBE_1STPERSON:
		if (CTimer::GetTimeInMilliseconds() > t + 3000)
			return true;
		break;

	case OBBE_5:
		if (!CWorld::GetIsLineOfSightClear(
				FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 38.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		break;

	case OBBE_ONSTRING:
		if (CTimer::GetTimeInMilliseconds() > t + 3000)
			return true;
		break;
	case OBBE_COPCAR:
		if (CTimer::GetTimeInMilliseconds() > t + 2000 && !FindPlayerVehicle()->GetIsOnScreen())
			return true;
		break;

	case OBBE_COPCAR_WHEEL:
		if (FindPlayerVehicle() &&
			(FindPlayerVehicle()->GetVehicleType() == VEHICLE_TYPE_BOAT ||
				FindPlayerVehicle()->GetVehicleType() == VEHICLE_TYPE_JETSKI) &&
			ModelIndexOf(pTargetEntity) != MI_SKIMMER)
			return true;
		if (!CWorld::GetIsLineOfSightClear(pTargetEntity->GetPosition(), Cams[ActiveCam].Source, true, false, false,
				false, false, false, false, false))
			return true;
		if (CTimer::GetTimeInMilliseconds() > t + 1000)
			return true;
		SetNearClipScript(0.6f);
		break;

	// Ped modes
	case OBBE_9:
		if (!CWorld::GetIsLineOfSightClear(
				FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 20.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		break;

	case OBBE_10:
		if (!CWorld::GetIsLineOfSightClear(
				FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 8.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		break;

	case OBBE_11:
		if (!CWorld::GetIsLineOfSightClear(
				FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 25.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		break;

	case OBBE_12:
		if (!CWorld::GetIsLineOfSightClear(
				FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 8.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		break;

	case OBBE_13:
		if (CTimer::GetTimeInMilliseconds() > t + 5000)
			return true;
		break;

	// Heli modes
	case OBBE_14:
		if (FindPlayerVehicle())
			if (!CWorld::GetIsLineOfSightClear(pTargetEntity->GetPosition(), Cams[ActiveCam].Source, true, false, false,
					false, false, false, false, false))
				return true;
		if (CTimer::GetTimeInMilliseconds() > t + 8000)
			return true;
		SetNearClipScript(0.6f);
		break;

	case OBBE_15:
		if (FindPlayerVehicle() == nil)
			return false;
		if (!CWorld::GetIsLineOfSightClear(
				FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 44.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 3.0f)
			return true;
		break;

	case OBBE_16:
		if (FindPlayerVehicle() == nil)
			return false;
		if (!CWorld::GetIsLineOfSightClear(
				FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far
		if (fwd.Magnitude() > 50.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 3.0f)
			return true;
		break;

	case OBBE_17:
		if (FindPlayerVehicle() == nil)
			return false;
		if (!CWorld::GetIsLineOfSightClear(
				FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 50.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 2.0f)
			return true;
		break;

	case OBBE_18:
		if (!CWorld::GetIsLineOfSightClear(
				FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		// too far
		if (fwd.Magnitude() > 57.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 1.0f)
			return true;
		break;

	case OBBE_19:
		if (!CWorld::GetIsLineOfSightClear(
				FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far
		if (fwd.Magnitude() > 36.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 2.0f)
			return true;
		break;

	// film cameras
	case OBBE_20:
		if (!Cams[ActiveCam].Process_DW_HeliChaseCam(true))
			return true;
		break;
	case OBBE_21:
		if (!Cams[ActiveCam].Process_DW_CamManCam(true))
			return true;
		break;
	case OBBE_22:
		if (!Cams[ActiveCam].Process_DW_BirdyCam(true))
			return true;
		break;
	case OBBE_26:
		if (!Cams[ActiveCam].Process_DW_PlaneCam1(true))
			return true;
		break;
	case OBBE_27:
		if (!Cams[ActiveCam].Process_DW_PlaneCam2(true))
			return true;
		break;
	case OBBE_28:
		if (!Cams[ActiveCam].Process_DW_PlaneCam3(true))
			return true;
		break;

	case OBBE_ONSTRING_HELI:
		if (CTimer::GetTimeInMilliseconds() > t + 5000)
			return true;
		break;
	}
	return false;
}

// 378d90
void
CCamera::LoadPathSplines(CCamPathSplines *splines)
{
	DeleteCutSceneCamDataMemory();
	m_arrPathArray = splines;
	m_bStartingSpline = false;
#ifdef LCS_64
	gPathChunk = (base::sChunkHeader *)splines - 1;
	gPathCopy = new uint8[gPathChunk->fileSize];
	memcpy(gPathCopy, gPathChunk, gPathChunk->fileSize);
	for (int32 i = 0; i < MAX_NUM_OF_SPLINETYPES; i++)
		gPathSplines[i].m_arr_PathData =
			(float *)(gPathCopy + (FromDisc(((const uint32 *)splines)[i]) - (const uint8 *)gPathChunk));
	m_arrPathArray = gPathSplines;
	CStreaming::RegisterPointer(&gPathChunk, false, true);
#else
	CStreaming::RegisterPointer(&m_arrPathArray, false, true);
#endif
}

// 28fac8
void
CCamera::Process()
{
	static float PlayerMinDist = 1.3f;
	float shakeOffset = 0.0f;
	float oldBeta, newBeta;
	float FOV = 0.0f;
	float deltaBeta = 0.0f;
	bool lookLRBVehicle = false;
	CVector CamLeft, CamSource, CamFront, CamUp;
	//! GUESS: unused, inferred from the size of the frame
	CVector unused1, unused2, unused3;
	CVector CamRight, Target;

	m_bJust_Switched = false;
	m_RealPreviousCameraPosition = GetPosition();

	// Update target entity
	if (m_bLookingAtPlayer == true || m_bTargetJustBeenOnTrain == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE)
		UpdateTargetEntity();
	if (pTargetEntity == nil)
		pTargetEntity = FindPlayerPed();
	if (Cams[ActiveCam].CamTargetEntity == nil)
		Cams[ActiveCam].CamTargetEntity = pTargetEntity;
	if (Cams[(ActiveCam + 1) % 2].CamTargetEntity == nil)
		Cams[(ActiveCam + 1) % 2].CamTargetEntity = pTargetEntity;

	CamControl();
	ProcessFade();
	if (m_bMusicFading)
		ProcessMusicFade();
	if (m_WideScreenOn)
		ProcessWideScreenOn();

	RslCameraSetNearClipPlane(Scene.camera, CAM_DEFAULT_NEAR);

	if (Cams[ActiveCam].Front.x == 0.0f && Cams[ActiveCam].Front.y == 0.0f)
		oldBeta = 0.0f;
	else
		oldBeta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);

	Cams[ActiveCam].Process();
	Cams[ActiveCam].ProcessSpecialHeightRoutines();

	if (Cams[ActiveCam].Front.x == 0.0f && Cams[ActiveCam].Front.y == 0.0f)
		newBeta = 0.0f;
	else
		newBeta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);

	// Stop transition when it's done
	if (m_uiTransitionState != 0) {
		if (CTimer::GetTimeInMilliseconds() > m_uiTimeTransitionStart + m_uiTransitionDuration) {
			m_uiTransitionState = 0;
			m_vecDoingSpecialInterPolation = false;
			m_bWaitForInterpolToFinish = false;
		}
	}

	if (m_bUseNearClipScript)
		RslCameraSetNearClipPlane(Scene.camera, m_fNearClipScript);

	deltaBeta = CGeneral::LimitRadianAngle(newBeta - oldBeta);
	if (Abs(deltaBeta) > 0.3f)
		m_bJust_Switched = true;

	if (Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD && pTargetEntity->IsVehicle())
		lookLRBVehicle = true;

	if (m_uiTransitionState == 0 || lookLRBVehicle) {
		// No transition, take Cam values directly
		CamSource = Cams[ActiveCam].Source;
		CamUp = Cams[ActiveCam].Up;
		if (m_bMoveCamToAvoidGeom) {
			CamSource += m_vecClearGeometryVec;
			CamFront = Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter - CamSource;
			CamFront.Normalise();
			CVector Right = CrossProduct(CamFront, CamUp);
			Right.Normalise();
			CamUp = CrossProduct(Right, CamFront);
			CamUp.Normalise();
		} else {
			CamFront = Cams[ActiveCam].Front;
			CamUp = Cams[ActiveCam].Up;
		}
		FOV = Cams[ActiveCam].FOV;
	} else {
		// Process transition
		uint32 currentTime = Min(CTimer::GetTimeInMilliseconds() - m_uiTimeTransitionStart, m_uiTransitionDuration);
		float fractionInter = (float)currentTime / m_uiTransitionDuration;
		float fractionInterTarget = (float)currentTime / m_uiTransitionDurationTargetCoors;
		if (fractionInterTarget < 0.0f)
			fractionInterTarget = 0.0f;
		else if (fractionInterTarget > 1.0f)
			fractionInterTarget = 1.0f;

		float targetInter;
		// Interpolate target separately
		if (fractionInterTarget <= m_fFractionInterToStopMovingTarget) {
			if (m_fFractionInterToStopMovingTarget == 0.0f)
				targetInter = 0.0f;
			else
				targetInter =
					(m_fFractionInterToStopMovingTarget - fractionInterTarget) / m_fFractionInterToStopMovingTarget;
			targetInter = 0.5f - 0.5f * Cos(targetInter * PI); // smooth it
			m_vecTargetWhenInterPol = m_cvecStartingTargetForInterPol + targetInter * m_cvecTargetSpeedAtStartInter;
			Target = m_vecTargetWhenInterPol;
		} else if (fractionInterTarget > m_fFractionInterToStopMovingTarget) {
			if (m_fFractionInterToStopCatchUp == 0.0f)
				targetInter = 1.0f;
			else
				targetInter =
					(fractionInterTarget - m_fFractionInterToStopMovingTarget) / m_fFractionInterToStopCatchUpTarget;
			targetInter = 0.5f - 0.5f * Cos(targetInter * PI); // smooth it
			Target = m_vecTargetWhenInterPol +
				targetInter * (Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter - m_vecTargetWhenInterPol);
		}

		float inter;
		if (fractionInter <= m_fFractionInterToStopMoving) {
			if (m_fFractionInterToStopMoving == 0.0f)
				inter = 0.0f;
			else
				inter = (m_fFractionInterToStopMoving - fractionInter) / m_fFractionInterToStopMoving;
			inter = 0.5f - 0.5f * Cos(inter * PI); // smooth it
			m_vecSourceWhenInterPol = m_cvecStartingSourceForInterPol + inter * m_cvecSourceSpeedAtStartInter;

			if (m_bLookingAtPlayer) {
				CVector ToCam = m_vecSourceWhenInterPol - Target;
				if (ToCam.Magnitude2D() < PlayerMinDist) {
					float beta = CGeneral::GetATanOfXY(ToCam.x, ToCam.y);
					m_vecSourceWhenInterPol.x = Target.x + PlayerMinDist * Cos(beta);
					m_vecSourceWhenInterPol.y = Target.y + PlayerMinDist * Sin(beta);
				}
			}

			m_vecUpWhenInterPol = m_cvecStartingUpForInterPol + inter * m_cvecUpSpeedAtStartInter;
			m_fFOVWhenInterPol = m_fStartingFOVForInterPol + m_fFOVSpeedAtStartInter * inter;

			CamSource = m_vecSourceWhenInterPol;
			CamFront = Target - CamSource;
			StoreValuesDuringInterPol(CamSource, m_vecTargetWhenInterPol, m_vecUpWhenInterPol, m_fFOVWhenInterPol);
			CamFront.Normalise();
			if (m_bLookingAtPlayer == true)
				CamUp = CVector(0.0f, 0.0f, 1.0f);
			else
				CamUp = m_vecUpWhenInterPol;
			CamUp.Normalise();

			if (Cams[ActiveCam].Mode != CCam::MODE_TOPDOWN && Cams[ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED) {
				CamFront.Normalise();
				CamUp.Normalise();
				CamRight = CrossProduct(CamFront, CamUp);
				CamRight.Normalise();
				CamUp = CrossProduct(CamRight, CamFront);
				CamUp.Normalise();
			} else {
				CamFront.Normalise();
				CamRight = CVector(-1.0f, 0.0f, 0.0f);
				CamUp = CrossProduct(CamFront, CamRight);
				CamUp.Normalise();
			}
			FOV = m_fFOVWhenInterPol;
		} else if (fractionInter > m_fFractionInterToStopMoving && fractionInter <= 1.0f) {
			if (m_fFractionInterToStopCatchUp == 0.0f)
				inter = 1.0f;
			else
				inter = (fractionInter - m_fFractionInterToStopMoving) / m_fFractionInterToStopCatchUp;
			inter = 0.5f - 0.5f * Cos(inter * PI); // smooth it

			if (m_vecSourceWhenInterPol != CVector(0.0f, 0.0f, 0.0f))
				CamSource = m_vecSourceWhenInterPol + inter * (Cams[ActiveCam].Source - m_vecSourceWhenInterPol);
			else
				CamSource = Cams[ActiveCam].Source;

			if (m_bLookingAtPlayer) {
				CVector ToCam = CamSource - Target;
				if (ToCam.Magnitude2D() < PlayerMinDist) {
					float beta = CGeneral::GetATanOfXY(ToCam.x, ToCam.y);
					CamSource.x = Target.x + PlayerMinDist * Cos(beta);
					CamSource.y = Target.y + PlayerMinDist * Sin(beta);
				}
			}

			if (m_fFOVWhenInterPol != 0.0f)
				FOV = m_fFOVWhenInterPol + (Cams[ActiveCam].FOV - m_fFOVWhenInterPol) * inter;
			else
				FOV = Cams[ActiveCam].FOV;

			if (m_vecUpWhenInterPol != CVector(0.0f, 0.0f, 0.0f))
				CamUp = m_vecUpWhenInterPol + inter * (Cams[ActiveCam].Up - m_vecUpWhenInterPol);
			else
				CamUp = Cams[ActiveCam].Up;

			deltaBeta = Cams[ActiveCam].m_fTrueBeta - m_fBetaWhenInterPol;
			MakeAngleLessThan180(deltaBeta);

			CamFront = Target - CamSource;
			StoreValuesDuringInterPol(CamSource, Target, CamUp, FOV);
			CamFront.Normalise();
			if (m_bLookingAtPlayer == true)
				CamUp = CVector(0.0f, 0.0f, 1.0f);

			if (Cams[ActiveCam].Mode != CCam::MODE_TOPDOWN && Cams[ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED) {
				CamFront.Normalise();
				CamUp.Normalise();
				CamRight = CrossProduct(CamFront, CamUp);
				CamRight.Normalise();
				CamUp = CrossProduct(CamRight, CamFront);
				CamUp.Normalise();
			} else {
				CamFront.Normalise();
				CamRight = CVector(-1.0f, 0.0f, 0.0f);
				CamUp = CrossProduct(CamFront, CamRight);
				CamUp.Normalise();
			}
			//! @bug FOV was already interpolated but m_fFOVWhenInterPol was not
			if (m_fFOVWhenInterPol != 0.0f)
				FOV = m_fFOVWhenInterPol;
			else
				FOV = Cams[ActiveCam].FOV;
		}

		CVector Dist = CamSource - Target;
		float DistOnGround = Dist.Magnitude2D();
		float Alpha = CGeneral::GetATanOfXY(DistOnGround, Dist.z);
		float Beta = CGeneral::GetATanOfXY(Dist.x, Dist.y);
		Cams[ActiveCam].KeepTrackOfTheSpeed(CamSource, Target, CamUp, Alpha, Beta, FOV);
	}

	if (m_uiTransitionState != 0 && m_bLookingAtPlayer == true && m_bLookingAtVector == false &&
		!CCullZones::CamStairsForPlayer() && !m_bPlayerIsInGarage) {
		CEntity *entity = nil;
		CColPoint colPoint;
		if (CWorld::ProcessLineOfSight(pTargetEntity->GetPosition(), CamSource, colPoint, entity, true, false, false,
				true, false, true, true, false, false)) {
			CamSource = colPoint.GetPoint();
			RslCameraSetNearClipPlane(Scene.camera, 0.00625f);
		}
	}

	float drunk = m_mblur.GetDrunkness();
	if (drunk > 0.0f) {
		int32 tableIndex = (int32)(DrunkAngle / 360.0f * 1024);
		tableIndex &= 1023;
		DrunkAngle += 5.0f;
		Cams[ActiveCam].FOV *= 1.0f + drunk;

		float amount = drunk * -0.02f;
		CamSource.x += CParticle::Cos(tableIndex) * amount;
		CamSource.z += CParticle::Sin(tableIndex) * amount;

		amount = drunk * 0.05f;
		CamUp.x += CParticle::Cos(tableIndex) * amount;
		CamUp.y += CParticle::Sin(tableIndex) * amount;
		CamUp.Normalise();

		amount = drunk * -0.1f;
		CamFront.x += CParticle::Cos(tableIndex) * amount;
		CamFront.y += CParticle::Sin(tableIndex) * amount;
		CamFront.Normalise();
	}

	CamLeft = CrossProduct(CamUp, CamFront);
	rx = CamLeft.x;
	fx = CamFront.x;
	ux = CamUp.x;
	ry = CamLeft.y;
	fy = CamFront.y;
	uy = CamUp.y;
	rz = CamLeft.z;
	fz = CamFront.z;
	uz = CamUp.z;
	px = CamSource.x;
	py = CamSource.y;
	pz = CamSource.z;

	// Process Shake
	shakeOffset = m_fCamShakeForce - 0.28f * (CTimer::GetTimeInMilliseconds() - m_uiCamShakeStart) / 1000.0f;
	shakeOffset = Min(shakeOffset, 2.0f);
	shakeOffset = Max(shakeOffset, 0.0f);
	float shakeStrength = shakeOffset;
	uint32 shakeRand = CGeneral::GetRandomNumber();
	shakeOffset *= 0.1f;
	px += (int32)((shakeRand & 0xF) - 7) * shakeOffset;
	py += (int32)(((shakeRand & 0xF0) >> 4) - 7) * shakeOffset;
	pz += (int32)(((shakeRand & 0xF00) >> 8) - 7) * shakeOffset;

	if (shakeOffset > 0.0f && m_mblur.GetBlurType() != MOTION_BLUR_SNIPER) {
		int32 alpha = (int32)(shakeStrength * 255.0f) + 25;
		if (alpha > 150)
			alpha = 150;
		m_mblur.SetShakeBlur(alpha);
	} else
		m_mblur.ClearShakeBlur();

	UpdatePlayerVehicleSpeedBlur();
	CalculateDerivedValues();
	CDraw::SetFOV(FOV + CSpecialFX::DrunkFOV);

	// Set the engine's camera
	RslNode *node = RslCameraGetNode(m_pRslCamera);
	RslMatrix *mat = RslNodeGetMatrix(node);
	m_vecGameCamPos.x = mat->pos.x = px;
	m_vecGameCamPos.y = mat->pos.y = py;
	m_vecGameCamPos.z = mat->pos.z = pz;
	mat->at.x = fx;
	mat->at.y = fy;
	mat->at.z = fz;
	mat->up.x = ux;
	mat->up.y = uy;
	mat->up.z = uz;
	mat->right.x = rx;
	mat->right.y = ry;
	mat->right.z = rz;
	RslNodeUpdateObjects(node);

	UpdateSoundDistances();

	if ((CTimer::GetFrameCounter() & 0xF) == 3)
		DistanceToWater = CWaterLevel::CalcDistanceToWater(px, py);

	// LOD dist
	if (CCutsceneMgr::GetRunning() && !CCutsceneMgr::Instance()->UseLodMultiplier())
		LODDistMultiplier = 1.0f;
	else {
		LODDistMultiplier = 70.0f / CDraw::GetFOV();

		int32 flying = 0;
		if (FindPlayerVehicle()) {
			bool heli = FindPlayerVehicle()->IsRealHeli() != 0;
			bool plane = FindPlayerVehicle()->IsRealPlane() != 0;
			flying = heli | plane;
		}
		if (GetPosition().z > 55.0f && FindPlayerVehicle() && flying || FindPlayerPed()->m_attachedTo) {
			LODDistMultiplier *= MaxF(0.0f, (GetPosition().z - 55.0f) / 60.0f) + 1.0f;
			float NewNear = CAM_DEFAULT_NEAR * (1.0f + MinF(1.0f, (GetPosition().z - 55.0f) / 60.0f));
			if (RslCameraGetNearClipPlane(Scene.camera) >= CAM_DEFAULT_NEAR)
				RslCameraSetNearClipPlane(Scene.camera, NewNear);
		}
		if (LODDistMultiplier > 2.0f)
			LODDistMultiplier = 2.0f;
	}
	CDraw::ms_fNearClipZ = RslCameraGetNearClipPlane(m_pRslCamera);
	CDraw::ms_fFarClipZ = RslCameraGetFarClipPlane(m_pRslCamera);
	GenerationDistMultiplier = LODDistMultiplier;
	LODDistMultiplier *= CRenderer::ms_lodDistScale;

	// Keep track of speed
	if (m_bJustInitalised == true || m_bJust_Switched == true) {
		m_PreviousCameraPosition.x = px;
		m_PreviousCameraPosition.y = py;
		m_PreviousCameraPosition.z = pz;
		m_bJustInitalised = false;
	}
	m_CameraSpeedSoFar +=
		CVector(px - m_PreviousCameraPosition.x, py - m_PreviousCameraPosition.y, pz - m_PreviousCameraPosition.z)
			.Magnitude();
	m_iNumFramesSoFar++;
	if (m_iNumFramesSoFar == m_iWorkOutSpeedThisNumFrames) {
		m_CameraAverageSpeed = m_CameraSpeedSoFar / m_iWorkOutSpeedThisNumFrames;
		m_CameraSpeedSoFar = 0.0f;
		m_iNumFramesSoFar = 0;
	}
	m_PreviousCameraPosition.x = px;
	m_PreviousCameraPosition.y = py;
	m_PreviousCameraPosition.z = pz;

	float OppositeOrientation = Orientation + PI;
	if (Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD && Cams[ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED) {
		Cams[ActiveCam].Source = Cams[ActiveCam].SourceBeforeLookBehind;
		Orientation = OppositeOrientation;
	}

	if (m_uiTransitionState != 0) {
		uint32 cam = ActiveCam;
		uint32 OtherCam = (cam + 1) % 2;
		if (Cams[OtherCam].CamTargetEntity && pTargetEntity && pTargetEntity->IsPed() &&
			!Cams[OtherCam].CamTargetEntity->IsVehicle() && Cams[cam].Mode != CCam::MODE_TOP_DOWN_PED &&
			Cams[OtherCam].DirectionWasLooking != LOOKING_FORWARD) {
			Cams[OtherCam].Source = Cams[cam % 2].SourceBeforeLookBehind;
			Orientation = OppositeOrientation;
		}
	}

	m_bCameraJustRestored = false;
	m_bMoveCamToAvoidGeom = false;
}

// 291e90
void
CCamera::CalculateDerivedValues()
{
	m_cameraMatrix = Invert(GetMatrix());

	float hfov = CDraw::GetFOV() * 0.5f * 3.1415f / 180.0f;
	float c = cosf(hfov);
	float s = sinf(hfov);

	// right plane
	m_vecFrustumNormals[0] = CVector(c, -s, 0.0f);
	// left plane
	m_vecFrustumNormals[1] = CVector(-c, -s, 0.0f);

	c = cosf(hfov * 0.7f);
	s = sinf(hfov * 0.7f);
	// bottom plane
	m_vecFrustumNormals[2] = CVector(0.0f, -s, -c);
	// top plane
	m_vecFrustumNormals[3] = CVector(0.0f, -s, c);

	if (fx == 0.0f && fy == 0.0f)
		fx = 0.0001f;
	else
		Orientation = Atan2(fx, fy);

	CamFrontXNorm = fx;
	CamFrontYNorm = fy;
	float l = Sqrt(SQR(CamFrontXNorm) + SQR(CamFrontYNorm));
	if (l == 0.0f)
		CamFrontXNorm = 1.0f;
	else {
		CamFrontXNorm /= l;
		CamFrontYNorm /= l;
	}
}

// 2920e0
void
CCamera::ProcessFade()
{
	if (m_bFading) {
		if (m_iFadingDirection == FADE_IN) {
			if (m_fTimeToFadeOut == 0.0f)
				m_fFLOATingFade = 0.0f;
			else {
				m_fFLOATingFade -= CTimer::GetTimeStepInSeconds() * 255.0f / m_fTimeToFadeOut;
				CStreaming::LoadAllRequestedModels(true);
			}
			if (m_fFLOATingFade <= 0.0f) {
				m_bFading = false;
				m_fFLOATingFade = 0.0f;
			}
		} else if (m_iFadingDirection == FADE_OUT) {
			if (m_fTimeToFadeOut == 0.0f)
				m_fFLOATingFade = 255.0f;
			else
				m_fFLOATingFade += CTimer::GetTimeStepInSeconds() * 255.0f / m_fTimeToFadeOut;
			if (m_fFLOATingFade >= 255.0f) {
				m_bFading = false;
				m_fFLOATingFade = 255.0f;
			}
		}
		CDraw::FadeValue = m_fFLOATingFade;
	} else
		m_bFadingStatusForScript = false;
}

// 292208
void
CCamera::ProcessMusicFade()
{
	if (m_bMusicFading) {
		if (m_iMusicFadingDirection == FADE_IN) {
			if (m_fTimeToFadeMusic == 0.0f)
				m_fFLOATingFadeMusic = 0.0f;
			else
				m_fFLOATingFadeMusic -= CTimer::GetTimeStepInSeconds() * 255.0f / m_fTimeToFadeMusic;
			if (m_fFLOATingFadeMusic <= 0.0f) {
				m_bMusicFading = false;
				m_fFLOATingFadeMusic = 0.0f;
			}
		} else if (m_iFadingDirection == FADE_OUT) {
			if (m_fTimeToFadeMusic == 0.0f)
				m_fFLOATingFadeMusic = 255.0f;
			else
				m_fFLOATingFadeMusic += CTimer::GetTimeStepInSeconds() * 255.0f / m_fTimeToFadeMusic;
			if (m_fFLOATingFadeMusic >= 255.0f) {
				m_bMusicFading = false;
				m_fFLOATingFadeMusic = 255.0f;
			}
		}
		uint8 volume = 127 - m_fFLOATingFadeMusic / 255.0f * 127;
		DMAudio.SetEffectsFadeVol(volume);
		DMAudio.SetMusicFadeVol(volume);
	} else if (m_bRestoreVolumeAfterWideScreen) {
		m_bRestoreVolumeAfterWideScreen = false;
		m_bIgnoreFadingStuffForMusic = true;
		DMAudio.SetEffectsFadeVol(127);
		DMAudio.SetMusicFadeVol(127);
	}
}

// 2923b8
void
CCamera::ProcessObbeCinemaCameraCar()
{
	static int32 OldMode = -1;
	static int32 TimeForNext = 0;
	int32 i = 0;

	if (!bDidWeProcessAnyCinemaCam) {
		OldMode = -1;
		bSwitchedToObbeCam = true;
	}

	if (!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfCarCams[OldMode], TimeForNext)) {
		// This is very strange code...
		for (OldMode = (OldMode + 1) % 14; !TryToStartNewCamMode(SequenceOfCarCams[OldMode]) && i <= 14;
			OldMode = (OldMode + 1) % 14)
			i++;
		TimeForNext = CTimer::GetTimeInMilliseconds();
		if (i >= 14) {
			OldMode = 14;
			TryToStartNewCamMode(SequenceOfCarCams[14]);
		}
	}

	m_iModeObbeCamIsInForCar = OldMode;
	bDidWeProcessAnyCinemaCam = true;
}

// 37bab8
void
CCamera::ProcessObbeCinemaCameraBoat()
{
	static int32 OldMode = -1;
	static int32 TimeForNext = 0;
	int32 i = 0;

	if (!bDidWeProcessAnyCinemaCam) {
		OldMode = -1;
		bSwitchedToObbeCam = true;
	}

	if (!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfBoatCams[OldMode], TimeForNext)) {
		for (OldMode = (OldMode + 1) % 10; !TryToStartNewCamMode(SequenceOfBoatCams[OldMode]) && i <= 10;
			OldMode = (OldMode + 1) % 10)
			i++;
		TimeForNext = CTimer::GetTimeInMilliseconds();
		if (i >= 10) {
			OldMode = 10;
			TryToStartNewCamMode(SequenceOfBoatCams[10]);
		}
	}

	m_iModeObbeCamIsInForCar = OldMode;
	bDidWeProcessAnyCinemaCam = true;
}

// 37bc38
void
CCamera::ProcessObbeCinemaCameraHeli()
{
	static int32 OldMode = 14;
	static int32 TimeForNext = 0;
	int32 i = 0;

	if (!bDidWeProcessAnyCinemaCam) {
		OldMode = -1;
		bSwitchedToObbeCam = true;
	}

	if (!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfHeliCams[OldMode], TimeForNext)) {
		if (++OldMode >= 7)
			OldMode = 0;
		while (!TryToStartNewCamMode(SequenceOfHeliCams[OldMode]) && i <= 7) {
			if (++OldMode >= 7)
				OldMode = 0;
			i++;
		}
		if (i >= 7) {
			OldMode = 7;
			if (Cams[ActiveCam].Mode != CCam::MODE_CAM_ON_A_STRING) {
				TryToStartNewCamMode(OBBE_ONSTRING_HELI);
				TimeForNext = CTimer::GetTimeInMilliseconds();
			}
		} else
			TimeForNext = CTimer::GetTimeInMilliseconds();
	}

	m_iModeObbeCamIsInForCar = OldMode;
	bDidWeProcessAnyCinemaCam = true;
}

// 292628
void
CCamera::ProcessObbeCinemaCameraPed()
{
	static int32 PedOldMode = -1;
	static int32 PedTimeForNext = 0;

	if (!bDidWeProcessAnyCinemaCam)
		PedOldMode = -1;

	if (!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfPedCams[PedOldMode], PedTimeForNext)) {
		for (PedOldMode = (PedOldMode + 1) % 5; !TryToStartNewCamMode(SequenceOfPedCams[PedOldMode]);
			PedOldMode = (PedOldMode + 1) % 5)
			;
		PedTimeForNext = CTimer::GetTimeInMilliseconds();
	}
	bDidWeProcessAnyCinemaCam = true;
}

// 292a80
void
CCamera::ProcessWideScreenOn()
{
	if (!m_bWantsToSwitchWidescreenOff) {
		m_ScreenReductionPercentage = 0.0f;
	} else {
		m_bWantsToSwitchWidescreenOff = false;
		m_WideScreenOn = false;
		m_ScreenReductionPercentage = 0.0f;
	}
}

// 292ae0
void
CCamera::RenderMotionBlur()
{
	m_mblur.MotionBlurRender(m_pRslCamera);
}

// 292b00
void
CCamera::Restore()
{
	m_bLookingAtPlayer = true;
	m_bLookingAtVector = false;
	m_iTypeOfSwitch = INTERPOLATION;
	m_bUseNearClipScript = false;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	m_fPositionAlongSpline = 0.0f;
	m_bStartingSpline = false;
	m_bScriptParametersSetForInterPol = false;
	WhoIsInControlOfTheCamera = CAMCONTROL_GAME;

	if (!FindPlayerVehicle()) {
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		pTargetEntity = PLAYER;
	} else {
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = FindPlayerVehicle();
	}

	if (PLAYER->GetPedState() == PED_ENTER_CAR) {
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = PLAYER->GetSeekTarget();
	}
	if (PLAYER->GetPedState() == PED_CARJACK || PLAYER->GetPedState() == PED_OPEN_DOOR) {
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = PLAYER->GetSeekTarget();
	}
	if (PLAYER->GetPedState() == PED_EXIT_CAR) {
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		pTargetEntity = PLAYER;
	}

	m_bEnable1rstPersonCamCntrlsScript = false;
	m_bAllow1rstPersonWeaponsCamera = false;
	m_bUseScriptZoomValuePed = false;
	m_bUseScriptZoomValueCar = false;
	m_bStartInterScript = true;
	m_bCameraJustRestored = true;
	m_fAvoidTheGeometryProbsTimer = 0.0f;
}

// 292cd8
void
CCamera::RestoreWithJumpCut()
{
	m_bRestoreByJumpCut = true;
	m_bLookingAtPlayer = true;
	m_bLookingAtVector = false;
	m_iTypeOfSwitch = JUMP_CUT;
	WhoIsInControlOfTheCamera = CAMCONTROL_GAME;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	m_fPositionAlongSpline = 0.0f;
	m_bStartingSpline = false;
	m_bUseNearClipScript = false;
	m_bScriptParametersSetForInterPol = false;
	m_bCameraJustRestored = true;
	m_bEnable1rstPersonCamCntrlsScript = false;
	m_bAllow1rstPersonWeaponsCamera = false;

	if (!FindPlayerVehicle()) {
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		pTargetEntity = PLAYER;
	} else {
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = FindPlayerVehicle();
	}

	if (PLAYER->GetPedState() == PED_ENTER_CAR) {
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = PLAYER->GetSeekTarget();
	}
	if (PLAYER->GetPedState() == PED_CARJACK || PLAYER->GetPedState() == PED_OPEN_DOOR) {
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = PLAYER->GetSeekTarget();
	}
	if (PLAYER->GetPedState() == PED_EXIT_CAR) {
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		pTargetEntity = PLAYER;
	}

	m_bUseScriptZoomValuePed = false;
	m_bUseScriptZoomValueCar = false;
}

// 292eb8
void
CCamera::SetCamCutSceneOffSet(const CVector &pos)
{
	m_vecCutSceneOffset = pos;
}

// 292ee0
void
CCamera::SetCameraDirectlyBehindForFollowPed_CamOnAString()
{
	m_bCamDirectlyBehind = true;
	CPlayerPed *player = FindPlayerPed();
	if (player)
		m_PedOrientForBehindOrInFront = CGeneral::GetATanOfXY(player->GetForward().x, player->GetForward().y);
}

// 292f50
void
CCamera::SetCameraDirectlyInFrontForFollowPed_CamOnAString()
{
	m_bCamDirectlyInFront = true;
	CPlayerPed *player = FindPlayerPed();
	if (player)
		m_PedOrientForBehindOrInFront = CGeneral::GetATanOfXY(player->GetForward().x, player->GetForward().y);
}

// 292fc0
void
CCamera::SetCamPositionForFixedMode(const CVector &source, const CVector &upOffset)
{
	m_vecFixedModeSource = source;
	m_vecFixedModeUpOffSet = upOffset;
	m_bGarageFixedCamPositionSet = false;
}

// 293010
void
CCamera::SetFadeColour(uint8 r, uint8 g, uint8 b)
{
	if (m_bFading)
		return;
	if ((float)CDraw::FadeValue == 255.0f)
		return;
	m_FadeTargetIsSplashScreen = false;
	if (r == 2 && g == 2 && b == 2)
		m_FadeTargetIsSplashScreen = true;
	CDraw::SetFadeColour(r, g, b);
}

// 2930e0
void
CCamera::SetNearClipScript(float clip)
{
	m_fNearClipScript = clip;
	m_bUseNearClipScript = true;
}

// 2930f0
void
CCamera::SetNewPlayerWeaponMode(int16 mode, int16 minZoom, int16 maxZoom)
{
	if (CSpecialFX::bSnapShotActive == true)
		return;
	PlayerWeaponMode.Mode = mode;
	if (!m_bPlayerIsInGarage && Cams[ActiveCam].Mode != CCam::MODE_FIXED &&
		(mode == CCam::MODE_SNIPER || mode == CCam::MODE_ROCKETLAUNCHER || mode == CCam::MODE_CAMERA ||
			mode == CCam::MODE_47 || mode == CCam::MODE_M16_1STPERSON) &&
		(!FindPlayerPed() || !FindPlayerPed()->bForcedFreeAim))
		CHud::Instance()->m_cameraDontDisplayRadar = 2;
}

// 293198
bool
CCamera::Using1stPersonWeaponMode()
{
	if (PlayerWeaponMode.Mode == CCam::MODE_SNIPER || PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON ||
		PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER ||
		PlayerWeaponMode.Mode == CCam::MODE_HELICANNON_1STPERSON || PlayerWeaponMode.Mode == CCam::MODE_47 ||
		PlayerWeaponMode.Mode == CCam::MODE_CAMERA)
		return true;
	return false;
}

// 2931d8
void
CCamera::SetParametersForScriptInterpolation(float stopMoving, float catchUp, uint32 time)
{
	m_fScriptPercentageInterToStopMoving = stopMoving * 0.01f;
	m_fScriptPercentageInterToCatchUp = catchUp * 0.01f;
	m_fScriptTimeForInterPolation = time;
	m_bScriptParametersSetForInterPol = true;
}

// 293208
void
CCamera::SetPercentAlongCutScene(float percent)
{
	uint32 cam = ActiveCam;
	if (Cams[cam].Mode == CCam::MODE_FLYBY)
		Cams[cam].m_fTimeElapsedFloat = percent / 100.0f * Cams[cam].m_uiFinishTime;
	else {
		uint32 nextCam = (cam + 1) % 2;
		if (Cams[nextCam].Mode == CCam::MODE_FLYBY)
			Cams[nextCam].m_fTimeElapsedFloat = percent / 100.0f * Cams[nextCam].m_uiFinishTime;
	}
}

// 2932f8
void
CCamera::SetRslCamera(RslCamera *camera)
{
	m_pRslCamera = camera;
	m_viewMatrix.Attach(RslCameraGetViewMatrix(m_pRslCamera), false);
	m_mblur.MotionBlurOpen(m_pRslCamera);
}

// 293398
void
CCamera::SetWideScreenOn()
{
	m_WideScreenOn = true;
	CHud::Instance()->SetWantsToDrawHud(false);
}

// 2933a8
void
CCamera::SetWideScreenOff()
{
	if (m_WideScreenOn == true)
		m_bWantsToSwitchWidescreenOff = m_WideScreenOn;
	else
		m_bWantsToSwitchWidescreenOff = false;
	CHud::Instance()->SetWantsToDrawHud(true);
	CHud::Instance()->SetLastZoneName(CHud::Instance()->GetZoneName());
}

// 2933d8
void
CCamera::SetZoomValueFollowPedScript(int16 dist)
{
	if (dist == 0)
		m_fPedZoomValueScript = 0.0f;
	else if (dist == 1)
		m_fPedZoomValueScript = 2.5f;
	else if (dist == 2)
		m_fPedZoomValueScript = 3.5f;
	m_bUseScriptZoomValuePed = true;
}

// 293428
void
CCamera::SetZoomValueCamStringScript(int16 dist)
{
	if (!Cams[0].CamTargetEntity->IsVehicle())
		SetZoomValueFollowPedScript(dist);
	else {
		eVehicleAppearance appearance =
			(eVehicleAppearance)((CVehicle *)Cams[0].CamTargetEntity)->GetVehicleAppearance();
		int32 index = 0;
		GetArrPosForVehicleType(appearance, index);

		if (dist == 0)
			m_fCarZoomValueScript = ZOOM_ONE_DISTANCE[index];
		else if (dist == 1)
			m_fCarZoomValueScript = ZOOM_TWO_DISTANCE[index];
		else if (dist == 2)
			m_fCarZoomValueScript = ZOOM_THREE_DISTANCE[index];

		m_bUseScriptZoomValueCar = true;
	}
}

// 293520
void
CCamera::StartTransition(int16 newMode)
{
	int16 oldMode = Cams[ActiveCam].Mode;
	float betaOffset, targetBeta, camBeta, deltaBeta;

	m_fFractionInterToStopMoving = 0.25f;
	m_fFractionInterToStopCatchUp = 0.75f;
	m_bUseTransitionBeta = false;

	if ((Cams[ActiveCam].Mode == CCam::MODE_SNIPER || Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
			Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_CAMERA ||
			Cams[ActiveCam].Mode == CCam::MODE_47 || Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT) &&
		pTargetEntity->IsPed()) {
		float angle = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y) - HALFPI;
		((CPed *)pTargetEntity)->m_fRotationCur = angle;
		((CPed *)pTargetEntity)->m_fRotationDest = angle;
	}

	Cams[ActiveCam].m_cvecCamFixedModeVector = m_vecFixedModeVector;
	if (Cams[ActiveCam].CamTargetEntity)
		Cams[ActiveCam].CamTargetEntity->CleanUpOldReference(&Cams[ActiveCam].CamTargetEntity);
	Cams[ActiveCam].CamTargetEntity = pTargetEntity;
	if (Cams[ActiveCam].CamTargetEntity)
		Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
	Cams[ActiveCam].m_cvecCamFixedModeSource = m_vecFixedModeSource;
	Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = m_vecFixedModeUpOffSet;
	Cams[ActiveCam].m_bCamLookingAtVector = m_bLookingAtVector;

	switch (newMode) {
	case CCam::MODE_SNIPER:
	case CCam::MODE_ROCKETLAUNCHER:
	case CCam::MODE_M16_1STPERSON:
	case CCam::MODE_SNIPER_RUNABOUT:
	case CCam::MODE_ROCKETLAUNCHER_RUNABOUT:
	case CCam::MODE_1STPERSON_RUNABOUT:
	case CCam::MODE_M16_1STPERSON_RUNABOUT:
	case CCam::MODE_FIGHT_CAM_RUNABOUT:
	case CCam::MODE_HELICANNON_1STPERSON:
	case CCam::MODE_CAMERA:
	case CCam::MODE_47:
		if (FindPlayerVehicle())
			Cams[ActiveCam].Beta = Atan2(FindPlayerVehicle()->fx, FindPlayerVehicle()->fy);
		else
			Cams[ActiveCam].Beta = Atan2(PLAYER->fx, PLAYER->fy);
		Cams[ActiveCam].Alpha = 0.0f;
		break;

	case CCam::MODE_FOLLOWPED:
		betaOffset = DEGTORAD(55.0f);
		if (m_bJustCameOutOfGarage) {
			Cams[ActiveCam].Beta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y) + PI;
			Cams[ActiveCam].m_fTransitionBeta = 0.0f;
		}
		if (m_bTargetJustCameOffTrain)
			m_bCamDirectlyInFront = true;
		if (Cams[ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING) {
			bool front = false;
			m_bUseTransitionBeta = true;
			camBeta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);
			targetBeta = camBeta;
			deltaBeta = CGeneral::LimitRadianAngle(targetBeta - camBeta);
			if (Abs(deltaBeta) > HALFPI)
				front = true;
			if (front)
				Cams[ActiveCam].m_fTransitionBeta = targetBeta + betaOffset;
			else
				Cams[ActiveCam].m_fTransitionBeta = targetBeta + PI + betaOffset;
		}
		break;

	case CCam::MODE_BEHINDCAR:
	case CCam::MODE_BEHINDBOAT: Cams[ActiveCam].BetaSpeed = 0.0f; break;

	case CCam::MODE_CAM_ON_A_STRING:
		if (m_bLookingAtPlayer == true && !m_bJustCameOutOfGarage) {
			bool fromFixed;
			m_bUseTransitionBeta = true;
			if (Cams[ActiveCam].Mode == CCam::MODE_FIXED)
				fromFixed = true;
			else
				fromFixed = false;
			camBeta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);
			if (fromFixed) // both arms gave the same code
				Cams[ActiveCam].m_fTransitionBeta = camBeta;
			else
				Cams[ActiveCam].m_fTransitionBeta = camBeta;
		}
		break;

	case CCam::MODE_PED_DEAD_BABY: Cams[ActiveCam].Alpha = DEGTORAD(15.0f); break;
	}

	float beta = Cams[ActiveCam].Beta;
	if (Cams[ActiveCam].Mode == CCam::MODE_FOLLOWPED && newMode == CCam::MODE_CAM_ON_A_STRING ||
		Cams[ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING && newMode == CCam::MODE_FOLLOWPED)
		Cams[ActiveCam].Mode = newMode;
	else {
		Cams[ActiveCam].Init();
		Cams[ActiveCam].Mode = newMode;
		Cams[ActiveCam].Beta = beta;
	}

	bool switchPedMode = false;
	m_uiTransitionDuration = 1350;
	if (newMode == CCam::MODE_SYPHON && oldMode == CCam::MODE_SYPHON_CRIM_IN_FRONT)
		m_uiTransitionDuration = 1800;
	else if (newMode == CCam::MODE_CAM_ON_A_STRING &&
		(oldMode == CCam::MODE_SYPHON_CRIM_IN_FRONT || oldMode == CCam::MODE_FOLLOWPED ||
			oldMode == CCam::MODE_SYPHON || oldMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON)) {
		m_fFractionInterToStopMoving = 0.1f;
		m_fFractionInterToStopCatchUp = 0.9f;
		m_uiTransitionDuration = 750;
	} else if (oldMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON) {
		m_fFractionInterToStopMoving = FixedSyphonStopMoving;
		m_fFractionInterToStopCatchUp = FixedSyphonStopCatchUp;
		m_uiTransitionDuration = FixedSyphonDuration;
	} else if (oldMode == CCam::MODE_FIXED) {
		m_fFractionInterToStopMoving = 0.05f;
		m_fFractionInterToStopCatchUp = 0.95f;
	} else if (m_bPlayerWasOnBike && newMode == CCam::MODE_FOLLOWPED && oldMode == CCam::MODE_CAM_ON_A_STRING) {
		m_uiTransitionDuration = 800;
		m_fFractionInterToStopMoving = 0.02f;
		m_fFractionInterToStopCatchUp = 0.98f;
	} else if ((newMode == CCam::MODE_CAM_ON_A_STRING || newMode == CCam::MODE_BEHINDBOAT) &&
		(oldMode == CCam::MODE_SNIPER_RUNABOUT || oldMode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
			oldMode == CCam::MODE_1STPERSON_RUNABOUT || oldMode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
			oldMode == CCam::MODE_47 || oldMode == CCam::MODE_CAMERA)) {
		m_uiTransitionDuration = 1;
		m_fFractionInterToStopMoving = 0.0f;
		m_fFractionInterToStopCatchUp = 1.0f;
	} else if (newMode == CCam::MODE_SYPHON) {
		m_fFractionInterToStopMoving = SyphonStopMoving;
		m_fFractionInterToStopCatchUp = SyphonStopCatchUp;
		m_uiTransitionDuration = SyphonDuration;
		switchPedMode = true;
	} else if ((newMode == CCam::MODE_FOLLOWPED || newMode == CCam::MODE_SYPHON_CRIM_IN_FRONT ||
				   newMode == CCam::MODE_SYPHON || newMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON) &&
		(oldMode == CCam::MODE_SYPHON_CRIM_IN_FRONT || oldMode == CCam::MODE_FOLLOWPED ||
			oldMode == CCam::MODE_SYPHON || oldMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON)) {
		m_fFractionInterToStopMoving = 0.1f;
		m_fFractionInterToStopCatchUp = 0.9f;
		m_uiTransitionDuration = 350;
		switchPedMode = true;
	} else
		m_uiTransitionDuration = 1350; // already set above

	m_uiTransitionState = 1;
	m_uiTimeTransitionStart = CTimer::GetTimeInMilliseconds();
	if (m_vecDoingSpecialInterPolation) {
		m_cvecStartingSourceForInterPol = SourceDuringInter;
		m_cvecStartingTargetForInterPol = TargetDuringInter;
		m_cvecStartingUpForInterPol = UpDuringInter;
		m_fStartingAlphaForInterPol = m_fAlphaDuringInterPol;
	} else {
		m_cvecStartingSourceForInterPol = Cams[ActiveCam].Source;
		m_cvecStartingTargetForInterPol = Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter;
		m_cvecStartingUpForInterPol = Cams[ActiveCam].Up;
		m_fStartingAlphaForInterPol = Cams[ActiveCam].m_fTrueAlpha;
	}

	Cams[ActiveCam].m_bCamLookingAtVector = m_bLookingAtVector;
	Cams[ActiveCam].m_cvecCamFixedModeVector = m_vecFixedModeVector;
	Cams[ActiveCam].m_cvecCamFixedModeSource = m_vecFixedModeSource;
	Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = m_vecFixedModeUpOffSet;
	Cams[ActiveCam].Mode = newMode; // already done above
	Cams[ActiveCam].CamTargetEntity = pTargetEntity;
	m_uiTransitionState = 1; // these three already done above
	m_uiTimeTransitionStart = CTimer::GetTimeInMilliseconds();
	m_fStartingFOVForInterPol = Cams[ActiveCam].FOV;
	m_cvecSourceSpeedAtStartInter = Cams[ActiveCam].m_cvecSourceSpeedOverOneFrame;
	m_cvecTargetSpeedAtStartInter = Cams[ActiveCam].m_cvecTargetSpeedOverOneFrame;
	m_cvecUpSpeedAtStartInter = Cams[ActiveCam].m_cvecUpOverOneFrame;
	m_fFOVSpeedAtStartInter = Cams[ActiveCam].m_fFovSpeedOverOneFrame;
	Cams[ActiveCam].ResetStatics = true;

	if (!m_bLookingAtPlayer) {
		if (m_bScriptParametersSetForInterPol == true) {
			m_fFractionInterToStopMoving = m_fScriptPercentageInterToStopMoving;
			m_fFractionInterToStopCatchUp = m_fScriptPercentageInterToCatchUp;
			m_uiTransitionDuration = m_fScriptTimeForInterPolation;
		}
		m_uiTransitionDurationTargetCoors = m_uiTransitionDuration;
		m_fFractionInterToStopMovingTarget = m_fFractionInterToStopMoving;
		m_fFractionInterToStopCatchUpTarget = m_fFractionInterToStopCatchUp;
	} else {
		if (switchPedMode)
			m_uiTransitionDurationTargetCoors = 350;
		else
			m_uiTransitionDurationTargetCoors = 600;
		m_fFractionInterToStopMovingTarget = 0.0f;
		m_fFractionInterToStopCatchUpTarget = 1.0f;
	}
}

// 294160
void
CCamera::StoreValuesDuringInterPol(CVector &source, CVector &target, CVector &up, float &fov)
{
	SourceDuringInter = source;
	TargetDuringInter = target;
	UpDuringInter = up;
	CVector dist = source - TargetDuringInter;
	float distOnGround = dist.Magnitude2D();
	m_fBetaDuringInterPol = CGeneral::GetATanOfXY(dist.x, dist.y);
	m_fAlphaDuringInterPol = CGeneral::GetATanOfXY(distOnGround, dist.z);
}

// 2942b8
void
CCamera::UpdateSoundDistances()
{
	CVector center;
	CEntity *entity;
	CColPoint colPoint;
	float f;
	int8 n;

	if ((Cams[ActiveCam].Mode == CCam::MODE_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
			Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_CAMERA ||
			Cams[ActiveCam].Mode == CCam::MODE_47 || Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
			Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER) &&
		pTargetEntity->IsPed())
		center = GetPosition() + 0.5f * GetForward();
	else
		center = GetPosition() + 5.0f * GetForward();

	// check up
	n = CTimer::GetFrameCounter() % 12;
	if (n == 0) {
		SoundDistUpAsReadOld = SoundDistUpAsRead;
		if (CWorld::ProcessVerticalLine(
				center, center.z + 20.0f, colPoint, entity, true, false, false, false, true, false, nil))
			SoundDistUpAsRead = colPoint.GetPoint().z - center.z;
		else
			SoundDistUpAsRead = 20.0f;
	}
	f = (n + 1) / 6.0f;
	SoundDistUp = SoundDistUpAsRead * f + SoundDistUpAsReadOld * (1.0f - f);
}

// 2944f8
void
CCamera::UpdateTargetEntity()
{
	bool enteringCar = false;
	bool obbeCam = false;

	m_bPlayerWasOnBike = false;
	if (pTargetEntity && pTargetEntity->IsVehicle() && ((CVehicle *)pTargetEntity)->m_vehType == VEHICLE_TYPE_BIKE)
		m_bPlayerWasOnBike = true;

	if (WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) {
		obbeCam = true;
		if (m_iModeObbeCamIsInForCar == OBBE_COPCAR_WHEEL || m_iModeObbeCamIsInForCar == OBBE_COPCAR) {
			if (FindPlayerPed()->GetPedState() != PED_ARRESTED)
				obbeCam = false;
			if (FindPlayerVehicle() == nil)
				pTargetEntity = FindPlayerPed();
		}
	}

	if ((m_bLookingAtPlayer || obbeCam) && m_uiTransitionState == 0 || pTargetEntity == nil ||
		m_bTargetJustBeenOnTrain) {
		if (FindPlayerVehicle() == nil) {
			pTargetEntity = FindPlayerPed();
			if (pTargetEntity) {
				// this keeps the camera on the player while entering cars
				if (FindPlayerPed()->GetPedState() == PED_ENTER_CAR || FindPlayerPed()->GetPedState() == PED_CARJACK ||
					FindPlayerPed()->GetPedState() == PED_OPEN_DOOR)
					enteringCar = true;

				if (!enteringCar)
					if (pTargetEntity != Cams[ActiveCam].CamTargetEntity)
						Cams[ActiveCam].CamTargetEntity = pTargetEntity;
			}
		} else
			pTargetEntity = FindPlayerVehicle();

		bool cantOpen = true;
		if (PLAYER) {
			if (PLAYER->m_pMyVehicle) {
				CVehicle *vehicle = FindPlayerPed()->m_pMyVehicle;
				if (vehicle->CanPedOpenLocks(FindPlayerPed()))
					cantOpen = false;
			} else if (FindPlayerPed()->m_carInObjective &&
				(FindPlayerPed()->GetPedState() == PED_ENTER_CAR || FindPlayerPed()->GetPedState() == PED_CARJACK ||
					FindPlayerPed()->GetPedState() == PED_OPEN_DOOR)) {
				CVehicle *vehicle = FindPlayerPed()->m_carInObjective;
				if (vehicle->CanPedOpenLocks(FindPlayerPed()))
					cantOpen = false;
			}
		}

		if (PLAYER) {
			if (PLAYER->GetPedState() == PED_ENTER_CAR && !cantOpen) {
				if (!enteringCar && CarZoomIndicator != CAM_ZOOM_1STPRS) {
					pTargetEntity = PLAYER->m_pMyVehicle;
					if (PLAYER->m_pMyVehicle == nil)
						pTargetEntity = FindPlayerPed();
				}
			}

			if ((PLAYER->GetPedState() == PED_CARJACK || PLAYER->GetPedState() == PED_OPEN_DOOR) && !cantOpen) {
				if (!enteringCar && CarZoomIndicator != CAM_ZOOM_1STPRS)
					pTargetEntity = PLAYER->m_pMyVehicle;
				if (PLAYER->m_pMyVehicle == nil)
					pTargetEntity = FindPlayerPed();
			}

			if (PLAYER->GetPedState() == PED_EXIT_CAR)
				pTargetEntity = FindPlayerPed();
			if (PLAYER->GetPedState() == PED_DRAG_FROM_CAR)
				pTargetEntity = FindPlayerPed();
		}
	}
	if (FindPlayerPed() && pTargetEntity->IsVehicle() && CarZoomIndicator == CAM_ZOOM_1STPRS &&
		FindPlayerPed()->GetPedState() == PED_ARRESTED)
		pTargetEntity = FindPlayerPed();
}

// 2949e0
void
CCamera::TakeControl(CEntity *target, int16 mode, int16 typeOfSwitch, int32 controller)
{
	bool doSwitch = true;
	if ((controller == CAMCONTROL_FIGHT || controller == CAMCONTROL_OBBE) &&
		WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT)
		doSwitch = false;
	if (doSwitch) {
		WhoIsInControlOfTheCamera = controller;
		if (target == nil) {
			if (FindPlayerVehicle())
				target = FindPlayerVehicle();
			else
				target = PLAYER;
		} else if (mode == CCam::MODE_NONE) {
			// Why are we checking the old entity?
			if (pTargetEntity->IsPed())
				mode = CCam::MODE_FOLLOWPED;
			else if (pTargetEntity->IsVehicle())
				mode = CCam::MODE_CAM_ON_A_STRING;
		}

		m_bLookingAtVector = false;
		pTargetEntity = target;
		m_iModeToGoTo = mode;
		m_iTypeOfSwitch = typeOfSwitch;
		m_bLookingAtPlayer = false;
		m_bStartInterScript = true;
		FindPlayerPed();
	}
}

// 294b10
void
CCamera::TakeControlNoEntity(const CVector &position, int16 typeOfSwitch, int32 controller)
{
	bool doSwitch = true;
	if ((controller == CAMCONTROL_FIGHT || controller == CAMCONTROL_OBBE) &&
		WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT)
		doSwitch = false;
	if (doSwitch) {
		WhoIsInControlOfTheCamera = controller;
		m_bLookingAtVector = true;
		m_bLookingAtPlayer = false;
		m_iModeToGoTo = CCam::MODE_FIXED;
		m_vecFixedModeVector = position;
		m_iTypeOfSwitch = typeOfSwitch;
		m_bStartInterScript = true;
	}
}

// 294b88
void
CCamera::TakeControlWithSpline(int16 typeOfSwitch)
{
	m_iModeToGoTo = CCam::MODE_FLYBY;
	m_iTypeOfSwitch = typeOfSwitch;
	m_bLookingAtPlayer = false;
	m_bLookingAtVector = false;
	m_bcutsceneFinished = false;
	m_bStartInterScript = true;
}

// 37df48
void
CCamera::UpdatePlayerVehicleSpeedBlur()
{
	if (WhoIsInControlOfTheCamera != CAMCONTROL_OBBE &&
		TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_1STPERSON && FindPlayerVehicle()) {
		float speed = FindPlayerVehicle()->GetMoveSpeed().Magnitude();
		if (speed > fSpeedBlurStart && FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_BOAT &&
			FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_TRAIN &&
			FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_HELI &&
			FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_PLANE &&
			FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_FERRY) {
			int32 alpha = (MaxF(1.0f, speed) - fSpeedBlurStart) / (1.0f - fSpeedBlurStart) * nSpeedBlurAlpha;
			m_mblur.SetSpeedBlur(alpha < 0 ? 0 : alpha);
			if (FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_BIKE) {
				float shake = (speed - fSpeedBlurStart) / (1.0f - fSpeedBlurStart) / nSpeedBlurShakeDivisor;
				uint16 r = base::Random();
				px += (int32)(((r & 0xF) >> 0) - 7) * shake;
				py += (int32)(((r & 0xF0) >> 4) - 7) * shake;
				pz += (int32)(((r & 0xF00) >> 8) - 7) * shake;
			}
			return;
		}
	}
	m_mblur.SetSpeedBlur(0);
}

// not in reVC, names ours
static const float fHeliCamWaterOffset = 1.0f;
static const float fBoatCamWaterOffset = -2.0f;

// 294bb0
// 37e198, name ours: the film cameras are not used under water
static int32
IsActiveCamUnderWater()
{
	float level;
	CVector &source = TheCamera.Cams[TheCamera.ActiveCam].Source;
	if (!CWaterLevel::GetWaterLevel(source.x, source.y, source.z, &level, true))
		return false;
	if (level < source.z)
		return false;
	return true;
}

bool
CCamera::TryToStartNewCamMode(int32 obbeMode)
{
	CVector camPos, playerSpeed, fwd;
	float ground;
	bool foundGround;

	switch (obbeMode) {
	case OBBE_WHEEL: {
		CVehicle *veh = FindPlayerVehicle();
		if (veh == nil ||
			((veh->m_vehType == VEHICLE_TYPE_BOAT || veh->GetVehicleType() == VEHICLE_TYPE_JETSKI) &&
				ModelIndexOf(pTargetEntity) != MI_SKIMMER) ||
			veh->GetModelIndex() == MI_RHINO)
			return false;
		CVector target, forward;
		target = Multiply3x3(FindPlayerVehicle()->GetMatrix(), CVector(-1.4f, -2.3f, 0.3f));
		target += FindPlayerVehicle()->GetPosition();
		forward = FindPlayerVehicle()->GetForward();
		if (!CWorld::GetIsLineOfSightClear(veh->GetPosition(), target, true, false, false, false, false, false))
			return false;
		TakeControl(veh, CCam::MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	case OBBE_1:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 20.0f * playerSpeed;
		camPos += CVector(playerSpeed.y * 3.0f, -playerSpeed.x * 3.0f, 0.0f);
		if (FindPlayerVehicle() &&
			(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT ||
				FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_JETSKI) &&
			ModelIndexOf(pTargetEntity) != MI_SKIMMER)
			return false;
		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z + 5.0f, &foundGround);
		if (foundGround)
			camPos.z = ground + 1.5f;
		else {
			ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z - 5.0f, &foundGround);
			if (foundGround)
				camPos.z = ground + 1.5f;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		fwd = FindPlayerCoors() - camPos;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 40.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return false;
		// too close
		if (fwd.Magnitude() < 2.5f)
			return false;
		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_2:
		if (FindPlayerVehicle() &&
			(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT ||
				FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_JETSKI) &&
			ModelIndexOf(pTargetEntity) != MI_SKIMMER)
			return false;
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 16.0f * playerSpeed;
		camPos += CVector(playerSpeed.y * 2.5f, -playerSpeed.x * 2.5f, 0.0f);
		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z + 5.0f, &foundGround);
		if (foundGround)
			camPos.z = ground + 0.5f;
		else {
			ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z - 5.0f, &foundGround);
			if (foundGround)
				camPos.z = ground + 0.5f;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		fwd = FindPlayerCoors() - camPos;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 29.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return false;
		// too close
		if (fwd.Magnitude() < 2.0f)
			return false;
		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_3:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 30.0f * playerSpeed;
		camPos += CVector(8.0f * playerSpeed.y, -8.0f * playerSpeed.x, 0.0f);
		camPos.z += 16.0f;
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_1STPERSON: TakeControl(FindPlayerEntity(), CCam::MODE_1STPERSON, JUMP_CUT, CAMCONTROL_OBBE); return true;
	case OBBE_5:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 30.0f * playerSpeed;
		camPos += CVector(-6.0f * playerSpeed.y, 6.0f * playerSpeed.x, 0.0f);
		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z + 5.0f, &foundGround);
		if (foundGround)
			camPos.z = ground + 3.5f;
		else {
			ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z - 5.0f, &foundGround);
			if (foundGround)
				camPos.z = ground + 3.5f;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		if (FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT ||
			FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_JETSKI) {
			camPos.z += 2.0f;
			if (camPos.z < 8.0f)
				camPos.z = 8.0f;
		}
		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_ONSTRING:
		TakeControl(FindPlayerEntity(), CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_COPCAR:
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel <= 0)
			return false;
		if (FindPlayerVehicle() == nil)
			return false;
		if (FindPlayerVehicle() &&
			(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT ||
				FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_JETSKI) &&
			ModelIndexOf(pTargetEntity) != MI_SKIMMER)
			return false;
		{
			CVehiclePool *pool = CPools::GetVehiclePool();
			int32 i = pool->GetSize();
			while (i--) {
				CVehicle *veh = pool->GetSlot(i);
				if (veh && veh->IsCar() && veh != FindPlayerVehicle() && veh->bIsLawEnforcer &&
					veh->GetStatus() == STATUS_PHYSICS) {
					float dx = veh->GetPosition().x - FindPlayerCoors().x;
					float dy = veh->GetPosition().y - FindPlayerCoors().y;
					if ((FindPlayerCoors() - veh->GetPosition()).Magnitude() < 30.0f) {
						if (dx * FindPlayerVehicle()->GetForward().x + dy * FindPlayerVehicle()->GetForward().y <
								0.0f &&
							veh->GetForward().x * FindPlayerVehicle()->GetForward().x +
									veh->GetForward().y * FindPlayerVehicle()->GetForward().y >
								0.8f) {
							TakeControl(veh, CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
							return true;
						}
					}
				}
			}
			return false;
		}
	case OBBE_COPCAR_WHEEL:
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel <= 0)
			return false;
		if (FindPlayerVehicle() == nil)
			return false;
		{
			CVehiclePool *pool = CPools::GetVehiclePool();
			int32 i = pool->GetSize();
			if (FindPlayerVehicle() &&
				(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT ||
					FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_JETSKI) &&
				ModelIndexOf(pTargetEntity) != MI_SKIMMER)
				return false;
			while (i--) {
				CVehicle *veh = pool->GetSlot(i);
				if (veh && veh->IsCar() && veh != FindPlayerVehicle() && veh->bIsLawEnforcer) {
					float dx = veh->GetPosition().x - FindPlayerCoors().x;
					float dy = veh->GetPosition().y - FindPlayerCoors().y;
					if ((FindPlayerCoors() - veh->GetPosition()).Magnitude() < 30.0f) {
						if (dx * FindPlayerVehicle()->GetForward().x + dy * FindPlayerVehicle()->GetForward().y <
								0.0f &&
							veh->GetForward().x * FindPlayerVehicle()->GetForward().x +
									veh->GetForward().y * FindPlayerVehicle()->GetForward().y >
								0.8f) {
							CVector target, forward;
							target = Multiply3x3(veh->GetMatrix(), CVector(-1.4f, -2.3f, 0.3f));
							target += veh->GetPosition();
							forward = veh->GetForward();
							if (!CWorld::GetIsLineOfSightClear(
									veh->GetPosition(), target, true, false, false, false, false, false))
								return false;
							TakeControl(veh, CCam::MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
							return true;
						}
					}
				}
			}
			return false;
		}
	case OBBE_9:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 15.0f * playerSpeed;
		camPos += CVector(2.0f, 1.0f, 0.0f);
		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z + 5.0f, &foundGround);
		if (foundGround)
			camPos.z = ground + 0.5f;
		else {
			ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z - 5.0f, &foundGround);
			if (foundGround)
				camPos.z = ground + 0.5f;
		}
		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_10:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 5.0f * playerSpeed;
		camPos += CVector(2.0f, 1.0f, 0.5f);
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_11:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 20.0f * playerSpeed;
		camPos += CVector(2.0f, 1.0f, 20.0f);
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_12:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 5.0f * playerSpeed;
		camPos += CVector(2.0f, 1.0f, 10.5f);
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_13: TakeControl(FindPlayerEntity(), CCam::MODE_TOPDOWN, JUMP_CUT, CAMCONTROL_OBBE); return true;
	// Heli modes
	case OBBE_14: {
		CVehicle *veh = FindPlayerVehicle();
		if (veh == nil)
			return false;
		CVector target, forward;
		target = Multiply3x3(FindPlayerVehicle()->GetMatrix(), CVector(-1.4f, -2.3f, 0.3f));
		target += FindPlayerVehicle()->GetPosition();
		forward = FindPlayerVehicle()->GetForward();
		if (veh->m_vehType != VEHICLE_TYPE_BOAT && veh->GetVehicleType() != VEHICLE_TYPE_JETSKI &&
			!CWorld::GetIsLineOfSightClear(veh->GetPosition(), target, true, false, false, false, false, false))
			return false;
		TakeControl(veh, CCam::MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	case OBBE_15: {
		if (FindPlayerVehicle() == nil)
			return false;
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 34.0f * playerSpeed;
		camPos.z = FindPlayerCoors().z + 0.5f;
		if (FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT ||
			FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_JETSKI)
			camPos.z += 1.0f;
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		CVector fwdTotal = FindPlayerCoors() - camPos;
		fwd = FindPlayerCoors() - camPos;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwdTotal.Magnitude() > 44.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return false;
		// too close
		if (fwdTotal.Magnitude() < 3.0f)
			return false;
		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	case OBBE_16: {
		if (FindPlayerVehicle() == nil)
			return false;
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		float angle = CGeneral::GetATanOfXY(playerSpeed.x, playerSpeed.y) + DEGTORAD(60.0f);
		playerSpeed += CVector(Cos(angle), Sin(angle), 0.0f);
		playerSpeed.Normalise();
		camPos += 30.0f * playerSpeed;
		camPos.z = FindPlayerCoors().z - 5.5f;
		bool foundGround = false;
		float ground;
		ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z, &foundGround);
		if (foundGround == true)
			camPos.z = ground + 0.5f;
		else if (CWaterLevel::GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground)) {
			float waterOffset = fHeliCamWaterOffset;
			if (FindPlayerVehicle() &&
				(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT ||
					FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_JETSKI))
				waterOffset = fBoatCamWaterOffset;
			if (camPos.z < ground + waterOffset)
				camPos.z = ground + waterOffset;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		CVector fwdTotal = FindPlayerCoors() - camPos;
		// too far
		if (fwdTotal.Magnitude() > 50.0f)
			return false;
		// too close
		if (fwdTotal.Magnitude() < 3.0f)
			return false;
		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	case OBBE_17: {
		if (FindPlayerVehicle() == nil)
			return false;
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		float angle = CGeneral::GetATanOfXY(playerSpeed.x, playerSpeed.y) + DEGTORAD(190.0f);
		playerSpeed += CVector(Cos(angle), Sin(angle), 0.0f);
		playerSpeed.Normalise();
		camPos += 25.0f * playerSpeed;
		camPos.z = FindPlayerCoors().z - 1.0f;
		bool foundGround = false;
		float ground;
		ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z, &foundGround);
		if (foundGround == true)
			camPos.z = ground + 0.5f;
		else if (CWaterLevel::GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground)) {
			float waterOffset = fHeliCamWaterOffset;
			if (FindPlayerVehicle() &&
				(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT ||
					FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_JETSKI))
				waterOffset = fBoatCamWaterOffset;
			if (camPos.z < ground + waterOffset)
				camPos.z = ground + waterOffset;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		CVector fwdTotal = FindPlayerCoors() - camPos;
		fwd = FindPlayerCoors() - camPos;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwdTotal.Magnitude() > 50.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return false;
		// too close
		if (fwdTotal.Magnitude() < 2.0f)
			return false;
		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	case OBBE_18: {
		camPos = FindPlayerCoors();
		if (FindPlayerVehicle() &&
			(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT ||
				FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_JETSKI))
			camPos.z += 23.0f;
		else
			camPos.z -= 23.0f;
		playerSpeed = FindPlayerSpeed();
		float angle = CGeneral::GetATanOfXY(playerSpeed.x, playerSpeed.y) + DEGTORAD(145.0f);
		playerSpeed += CVector(Cos(angle), Sin(angle), 0.0f);
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		camPos += 15.0f * playerSpeed;
		bool foundGround = false;
		float ground;
		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z, &foundGround);
		if (foundGround) {
			if (camPos.z < ground)
				camPos.z = ground + 0.5f;
		} else if (CWaterLevel::GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground)) {
			float waterOffset = fHeliCamWaterOffset;
			if (FindPlayerVehicle() &&
				(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT ||
					FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_JETSKI))
				waterOffset = fBoatCamWaterOffset;
			if (camPos.z < ground + waterOffset)
				camPos.z = ground + waterOffset;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		CVector fwdTotal = FindPlayerCoors() - camPos;
		// too far
		if (fwdTotal.Magnitude() > 57.0f)
			return false;
		// too close
		if (fwdTotal.Magnitude() < 1.0f)
			return false;
		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	case OBBE_19: {
		camPos = FindPlayerCoors();
		if (FindPlayerVehicle() &&
			(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT ||
				FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_JETSKI))
			camPos.z += 4.0f;
		else
			camPos.z -= 1.0f;
		playerSpeed = FindPlayerSpeed();
		float angle = CGeneral::GetATanOfXY(playerSpeed.x, playerSpeed.y) + DEGTORAD(28.0f);
		playerSpeed += CVector(Cos(angle), Sin(angle), 0.0f);
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		camPos += 12.5f * playerSpeed;
		bool foundGround = false;
		float ground;
		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z, &foundGround);
		if (foundGround) {
			if (camPos.z < ground)
				camPos.z = ground + 0.5f;
		} else if (CWaterLevel::GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground)) {
			float waterOffset = fHeliCamWaterOffset;
			if (FindPlayerVehicle() &&
				(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT ||
					FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_JETSKI))
				waterOffset = fBoatCamWaterOffset;
			if (camPos.z < ground + waterOffset)
				camPos.z = ground + waterOffset;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		CVector fwdTotal = FindPlayerCoors() - camPos;
		// too far
		if (fwdTotal.Magnitude() > 36.0f)
			return false;
		// too close
		if (fwdTotal.Magnitude() < 2.0f)
			return false;
		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	// film cameras
	case OBBE_20:
		if (!Cams[ActiveCam].Process_DW_HeliChaseCam(true))
			return false;
		TakeControl(FindPlayerEntity(), CCam::MODE_DW_HELI_CHASE, JUMP_CUT, CAMCONTROL_OBBE);
		return !IsActiveCamUnderWater();
	case OBBE_21:
		if (!Cams[ActiveCam].Process_DW_CamManCam(true))
			return false;
		TakeControl(FindPlayerEntity(), CCam::MODE_DW_CAM_MAN, JUMP_CUT, CAMCONTROL_OBBE);
		return !IsActiveCamUnderWater();
	case OBBE_22:
		if (!Cams[ActiveCam].Process_DW_BirdyCam(true))
			return false;
		TakeControl(FindPlayerEntity(), CCam::MODE_DW_BIRDY, JUMP_CUT, CAMCONTROL_OBBE);
		return !IsActiveCamUnderWater();
	case OBBE_26:
		if (!Cams[ActiveCam].Process_DW_PlaneCam1(true))
			return false;
		TakeControl(FindPlayerEntity(), CCam::MODE_DW_PLANECAM1, JUMP_CUT, CAMCONTROL_OBBE);
		return !IsActiveCamUnderWater();
	case OBBE_27:
		if (!Cams[ActiveCam].Process_DW_PlaneCam2(true))
			return false;
		TakeControl(FindPlayerEntity(), CCam::MODE_DW_PLANECAM2, JUMP_CUT, CAMCONTROL_OBBE);
		return !IsActiveCamUnderWater();
	case OBBE_28:
		if (!Cams[ActiveCam].Process_DW_PlaneCam3(true))
			return false;
		TakeControl(FindPlayerEntity(), CCam::MODE_DW_PLANECAM3, JUMP_CUT, CAMCONTROL_OBBE);
		return !IsActiveCamUnderWater();
	case OBBE_ONSTRING_HELI:
		TakeControl(FindPlayerEntity(), CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	default: return false;
	}
}

// 297a08
void
CCamera::UpdateAimingCoors(const CVector &coors)
{
	m_cvecAimingTargetCoors = coors;
}

// 298c98

#ifndef LCS_LIBRW
struct CameraView // the part of RslCamera (RslCamera.cpp) that UpdateViewMatrix needs
{
	uint8 unk_00[0x20];
	RslMatrix viewMatrix;  // 0x20
	RslV2 viewWindow;  // 0x60
	RslV2 recipViewWindow;  // 0x68
};
#define VIEWMATRIX(camera) (&((CameraView *)(camera))->viewMatrix)
#define RECIPVIEWWINDOW(camera, axis) (((CameraView *)(camera))->recipViewWindow.axis)
#else // the camera of librw has other places for them, and no reciprocal values
#define VIEWMATRIX(camera) RslCameraGetViewMatrix(camera)
#define RECIPVIEWWINDOW(camera, axis) (1.0f / (camera)->viewWindow.axis)
#endif

void
CCamera::UpdateViewMatrix()
{
	RslMatrix *ltm = RslNodeGetLTM(RslCameraGetNode(m_pRslCamera));
	RslMatrix *view = VIEWMATRIX(m_pRslCamera);
	RslV3 v;
	const RslV3 *at = &ltm->at, *pos = &ltm->pos, *up = &ltm->up;

	float scale = RECIPVIEWWINDOW(m_pRslCamera, x) * -0.5f;
	v.x = ltm->right.x * scale;
	v.y = ltm->right.y * scale;
	v.z = ltm->right.z * scale;
	v.x += at->x * 0.5f;
	v.y += at->y * 0.5f;
	v.z += at->z * 0.5f;
	view->right.x = v.x;
	view->up.x = v.y;
	view->at.x = v.z;
	view->pos.x = -(pos->x * v.x + pos->y * v.y + pos->z * v.z);

	scale = RECIPVIEWWINDOW(m_pRslCamera, y) * -0.5f;
	v.x = up->x * scale;
	v.y = up->y * scale;
	v.z = up->z * scale;
	v.x += at->x * 0.5f;
	v.y += at->y * 0.5f;
	v.z += at->z * 0.5f;
	view->right.y = v.x;
	view->up.y = v.y;
	view->at.y = v.z;
	view->pos.y = -(pos->x * v.x + pos->y * v.y + pos->z * v.z);

	view->right.z = at->x;
	view->up.z = ltm->at.y;
	view->at.z = ltm->at.z;
	view->pos.z = -(pos->x * at->x + pos->y * at->y + pos->z * at->z);

	m_viewMatrix.Update();
}

// 3816f8
bool
CCamera::IsSphereVisible(const CVector &center, float radius, const CMatrix *mat)
{
	CVector c;
	TransformPointUnaligned(c, *mat, center);
	if (c.y + radius < CDraw::GetNearClipZ())
		return false;
	if (c.y - radius > CDraw::GetFarClipZ())
		return false;
	if (c.x * m_vecFrustumNormals[0].x + c.y * m_vecFrustumNormals[0].y > radius)
		return false;
	if (c.x * m_vecFrustumNormals[1].x + c.y * m_vecFrustumNormals[1].y > radius)
		return false;
	const CPlainVector *normal2 = &m_vecFrustumNormals[2];
	if (c.y * normal2->y + c.z * normal2->z > radius)
		return false;
	const CPlainVector *normal3 = &m_vecFrustumNormals[3];
	if (c.y * normal3->y + c.z * normal3->z > radius)
		return false;
	return true;
}

// ---- Height over the ground and the film cameras of CCam (MODE_DW_*). The names follow San Andreas where it has the
// same function, the others are ours

// interpolation from MODE_SPECIAL_FIXED_FOR_SYPHON and to MODE_SYPHON; names ours
float FixedSyphonStopMoving = 0.2f;
float FixedSyphonStopCatchUp = 0.8f;
uint32 FixedSyphonDuration = 1000;
float SyphonStopMoving = 0.0f;
float SyphonStopCatchUp = 1.0f;
uint32 SyphonDuration = 400;
// 381818
float
CCamera::CalculateGroundHeight(eGroundHeightType type)
{
	static CVector LastPos(0.0f, 0.0f, 0.0f);
	static float ExactGround = 0.0f, BoxBottom = 0.0f, BoxTop = 0.0f;
	CVector pos = GetPosition();
	if (Abs(LastPos.x - pos.x) > 20.0f || Abs(LastPos.y - pos.y) > 20.0f || Abs(LastPos.z - pos.z) > 20.0f) {
		CColPoint point;
		CEntity *entity;
		pos.z = 1000.0f;
		if (CWorld::ProcessVerticalLine(
				pos, -1000.0f, point, entity, true, false, false, false, true, false, nil, false)) {
			ExactGround = point.GetPoint().z;
			BoxTop = entity->GetPosition().z + entity->GetColModel()->boundingBox.max.z;
			const CVector &max = entity->GetColModel()->boundingBox.max;
			const CVector &min = entity->GetColModel()->boundingBox.min;
			if (max.x - min.x > 120.0f || max.y - min.y > 120.0f)
				BoxBottom = point.GetPoint().z;
			else {
				BoxBottom = entity->GetPosition().z;
				BoxBottom += entity->GetColModel()->boundingBox.min.z;
			}
			if (BoxBottom < 0.0f)
				BoxBottom = 0.0f;
		}
		LastPos = GetPosition();
	}
	if (type == ENTITY_BOUNDINGBOX_TOP)
		return BoxTop;
	if (type == EXACT_GROUND_HEIGHT)
		return ExactGround;
	return BoxBottom;
}

// 381ab0
float
CCamera::GetHeightOverGround()
{
	float ground = CalculateGroundHeight(ENTITY_BOUNDINGBOX_BOTTOM);
	return Cams[ActiveCam].Source.z - ground;
}

CVector gDWCineyCamLastPos; // 0x6F50E0
CVector gDWCineyCamLastUp; // 0x6F50F0
CVector gDWCineyCamLastRight; // 0x6F5100
CVector gDWCineyCamLastFwd; // 0x6F5110
CHandShaker gHandShaker[6]; // 0x6F5120
CDWHeliChase gDWHeliChase[1]; // 0x6F5540
float gDWCineyCamLastFov; // 0x6F5600
float gDWCineyCamLastNearClip; // 0x6F5604

int32 gLastFrameProcessedDWCineyCam = -1; // 0x488FD8
int32 gDWCineyCamStartTime = -1; // 0x488FDC
int32 gDWCineyCamEndTime = -1;  // 0x488FE0
int32 unk_488FE4 = 0; // not used
// one entry for each film camera, from MODE_DW_HELI_CHASE on
int32 gDWCineyCamDuration[9] = { 20000, 10000, 5000, 10000, 1, 1, 12000, 7000, 5000 }; // 0x488FE8
float gDWCineyCamMinDist[9] = { 3.0f, 3.0f, 1.0f, 3.0f, 5.0f, 3.0f, 3.0f, 3.0f, 3.0f }; // 0x489010
float gDWCineyCamMaxDist[9] = { 120.0f, 100.0f, 100.0f, 100.0f, 30.0f, 30.0f, 100.0f, 100.0f, 100.0f }; // 0x489038
bool gDWCineyCamFailed[9] = { false }; // 0x489060
int32 gDWLastModeForCineyCam = -1; // 0x489084

// 381af0
void
CCam::GetCoreDataForDWCineyCamMode(CEntity *&target, CVehicle *&vehicle, CVector &targetPos, CVector &camPos,
	CVector &up, CVector &right, CVector &forward, CVector &moveSpeed, float &speed, CVector &turnSpeed,
	float &turnSpeedMag, CColSphere &sphere)
{
	CEntity *entity = CamTargetEntity;
	target = entity;
	vehicle = (CVehicle *)entity;
	targetPos = entity->GetPosition();
	camPos = gDWCineyCamLastPos;
	up = vehicle->GetUp();
	right = vehicle->GetRight();
	forward = vehicle->GetForward();
	moveSpeed = vehicle->m_vecMoveSpeed;
	speed = moveSpeed.Magnitude();
	turnSpeed = vehicle->m_vecTurnSpeed;
	turnSpeedMag = turnSpeed.Magnitude();
	sphere.Set(vehicle->GetBoundRadius(), vehicle->GetBoundCentre(), 0, 0);
}

// 381db8
void
CCam::CacheLastSettingsDWCineyCam()
{
	gDWCineyCamLastUp = Up;
	gDWCineyCamLastRight = CrossProduct(Front, Up);
	gDWCineyCamLastFwd = Front;
	gDWCineyCamLastFov = FOV;
	gDWCineyCamLastNearClip = RslCameraGetNearClipPlane(Scene.camera);
	gDWCineyCamLastPos = Source;
}

// name ours
//! MAYBE: a helper of ours, whether the original had one is not known
inline float
RandomInRange(const float &low, float high)
{
	return low + (high - low) * base::RandomReal();
}

// 381f08
void
CHandShaker::Init()
{
	m_maxAngle = CVector(0.02f, 0.02f, 0.01f);
	m_randomForce = CVector(0.0002f, 0.0002f, 0.0001f);
	m_returnFactor = CVector(1.3f, 1.3f, 1.4f);
	m_minReaction = 0.3f;
	m_maxReaction = 1.0f;
	m_kickChance = 20;
	m_kickStrength = 0.001f;
	Reset();
}

// 382018
void
CHandShaker::Reset()
{
	m_angle = CVector(0.0f, 0.0f, 0.0f);
	m_speed = CVector(RandomInRange(0.0f, m_randomForce.x), RandomInRange(0.0f, m_randomForce.y),
		RandomInRange(0.0f, m_randomForce.z));
}

// 3820c0
void
CHandShaker::Process(float scale)
{
	CVector reaction(m_minReaction + Abs(m_angle.x / m_maxAngle.x) * (m_maxReaction - m_minReaction),
		m_minReaction + Abs(m_angle.y / m_maxAngle.y) * (m_maxReaction - m_minReaction),
		m_minReaction + Abs(m_angle.z / m_maxAngle.z) * (m_maxReaction - m_minReaction));
	if (m_angle.x > 0.0f && m_speed.x > 0.0f ? true : m_angle.x < 0.0f && m_speed.x < 0.0f)
		reaction.x *= m_returnFactor.x;
	if (m_angle.y > 0.0f && m_speed.y > 0.0f ? true : m_angle.y < 0.0f && m_speed.y < 0.0f)
		reaction.y *= m_returnFactor.y;
	if (m_angle.z > 0.0f && m_speed.z > 0.0f ? true : m_angle.z < 0.0f && m_speed.z < 0.0f)
		reaction.z *= m_returnFactor.z;
	CVector force(RandomInRange(0.0f, m_randomForce.x) * reaction.x, RandomInRange(0.0f, m_randomForce.y) * reaction.y,
		RandomInRange(0.0f, m_randomForce.z) * reaction.z);
	if (m_angle.x > 0.0f)
		force.x = -force.x;
	if (m_angle.y > 0.0f)
		force.y = -force.y;
	if (m_angle.z > 0.0f)
		force.z = -force.z;
	m_speed += force;
	if (CGeneral::GetRandomNumberInRange(1, m_kickChance) == 2) {
		CVector kick(RandomInRange(-m_kickStrength, m_kickStrength), RandomInRange(-m_kickStrength, m_kickStrength),
			RandomInRange(-m_kickStrength, m_kickStrength));
		m_speed += kick;
	}
	m_angle += m_speed;
	if (m_angle.x > m_maxAngle.x)
		m_angle.x = m_maxAngle.x;
	else if (m_angle.x < -m_maxAngle.x)
		m_angle.x = -m_maxAngle.x;
	if (m_angle.y > m_maxAngle.y)
		m_angle.y = m_maxAngle.y;
	else if (m_angle.y < -m_maxAngle.y)
		m_angle.y = -m_maxAngle.y;
	if (m_angle.z > m_maxAngle.z)
		m_angle.z = m_maxAngle.z;
	else if (m_angle.z < -m_maxAngle.z)
		m_angle.z = -m_maxAngle.z;
	m_matrix.SetRotate(m_angle.x * scale, m_angle.y * scale, m_angle.z * scale);
}

// 3825a8
void
CCam::FinaliseDWCineyCamMode(
	const CVector &source, const CVector &target, float roll, float fov, float nearClip, float shake)
{
	Front = target - source;
	Front.Normalise();
	Source = source;
	Up = CVector(sinf(roll), 0.0f, cosf(roll));
	CVector right = CrossProduct(Front, Up);
	right.Normalise();
	Up = CrossProduct(right, Front);
	if (Front.x == 0.0f && Front.y == 0.0f) {
		Front.x = 0.0001f;
		Front.y = 0.0001f;
	}
	right = CrossProduct(Front, Up);
	right.Normalise();
	Up = CrossProduct(right, Front);
	FOV = fov;
	RslCameraSetNearClipPlane(Scene.camera, nearClip);
	CacheLastSettingsDWCineyCam();
	gLastFrameProcessedDWCineyCam = CTimer::GetFrameCounter();
	gHandShaker[0].Process(shake);
	CVector shakenFront = Multiply3x3(Front, gHandShaker[0].m_matrix);
	roll = gHandShaker[0].m_angle.z * shake;
	Front = shakenFront;
	Front.Normalise();
	Source = source;
	Up = CVector(sinf(roll), 0.0f, cosf(roll));
	right = CrossProduct(Front, Up);
	right.Normalise();
	Up = CrossProduct(right, Front);
	if (Front.x == 0.0f && Front.y == 0.0f) {
		Front.x = 0.0001f;
		Front.y = 0.0001f;
	}
	right = CrossProduct(Front, Up);
	right.Normalise();
	Up = CrossProduct(right, Front);
}

// 382e30
void
CDWHeliChase::Randomise()
{
	m_distAhead *= CGeneral::GetRandomNumberInRange(0.1f, 1.5f);
	m_distBehind *= CGeneral::GetRandomNumberInRange(0.5f, 1.0f);
	m_height *= CGeneral::GetRandomNumberInRange(0.5f, 1.0f);
	m_distSideways *= CGeneral::GetRandomNumberInRange(0.5f, 1.0f);
	m_zoomInFraction *= CGeneral::GetRandomNumberInRange(0.5f, 2.0f);
}

// 382f08
void
CDWHeliChase::Reset()
{
	m_bLookAtLastSeen = false;
	m_framesHidden = m_maxFramesHidden;
	m_framesToLookAtLastSeen = m_maxFramesToLookAtLastSeen;
	m_bSmooth = false;
	m_fovRange = m_fovWide - m_fovNear;
	m_bWasHidden = false;
	m_bNoZoomIn = false;
	m_bZoomOut = false;
}

// 382f40
void
CDWHeliChase::Init()
{
	m_distAhead = 50.0f;
	m_distBehind = 30.0f;
	m_height = 55.0f;
	m_distSideways = 50.0f;
	m_zoomInFraction = 0.05f;
	m_fovWide = 70.0f;
	m_fovNear = 22.0f;
	m_leadFactor = 1.0f;
	m_roll = 0.0f;
	m_nearClip = 10.0f;
	m_maxFramesToLookAtLastSeen = 30;
	m_numTries = 8;
	m_maxFramesHidden = 10;
	m_closeDist = 60.0f;
	m_closeDistRange = 110.0f;
	m_closeFov = 10.0f;
	m_minDist = 5.0f;
	m_radius = 12.0f;
	m_zoomOutFraction = 0.75f;
	m_zoomOutDuration = 4000;
	Reset();
}

inline float
Clamp01(float f) // name ours
{
	if (f >= 0.0f)
		f = MinF(f, 1.0f);
	else
		f = 0.0f;
	return f;
}
// name ours: 0 to 2, starts and ends slowly
inline float
SinusRamp(float fraction)
{
	return sinf(DEGTORAD(270.0f - fraction * 180.0f)) + 1.0f;
}
inline float
HalfTimes(float ramp, float range)
{
	float half = range * 0.5f;
	return ramp * half;
}
// from and to are read after the call: no function
#define SinusInterpolation(from, to, fraction) ((from) + HalfTimes(SinusRamp(fraction), (to) - (from)))
#define ClampedSinusInterpolation(from, to, fraction) SinusInterpolation(from, to, Clamp01(fraction))
inline bool
IsSightBlockedForDWCineyCam(const CVector &targetPos, const CVector &camPos, CEntity *target) // name ours
{
	CColPoint point;
	CEntity *entity;
	CWorld::pIgnoreEntity = target;
	bool hit = CWorld::ProcessLineOfSight(targetPos, camPos, point, entity, true, true, false, false, false, false);
	CWorld::pIgnoreEntity = nil;
	return hit;
}
inline float
GetNearClipForFOV(float fov)
{
	return fov * (-9.7f / 70.0f) + 10.0f;
} // name ours

float gDWHeliChaseCamRadius = 15.0f; // 0x489088
float gDWHeliChaseSmoothing = 0.5f; // 0x48908C
int32 gDWHeliChaseSmoothFrames = 100; // 0x489090

// 383028
bool
CCam::Process_DW_HeliChaseCam(bool bCheckOnly)
{
	TheCamera.m_bUseNearClipScript = false;
	CGeneral::GetRandomNumber(); // result not used
	CDWHeliChase &heli = gDWHeliChase[0];
	if (CamTargetEntity == nil || !CamTargetEntity->IsVehicle())
		return false;

	CEntity *target;
	CVehicle *vehicle;
	CVector targetPos, camPos, up, right, forward, moveSpeed, turnSpeed;
	float speed, turnSpeedMag;
	CColSphere sphere;
	int32 type = MODE_DW_HELI_CHASE - MODE_DW_HELI_CHASE;
	GetCoreDataForDWCineyCamMode(
		target, vehicle, targetPos, camPos, up, right, forward, moveSpeed, speed, turnSpeed, turnSpeedMag, sphere);
	int32 time = CTimer::GetTimeInMilliseconds();

	if (gDWLastModeForCineyCam != MODE_DW_HELI_CHASE || gLastFrameProcessedDWCineyCam < CTimer::GetFrameCounter() - 1) {
		bool found;
		gDWCineyCamStartTime = time;
		gDWLastModeForCineyCam = MODE_DW_HELI_CHASE;
		gDWCineyCamEndTime = time + gDWCineyCamDuration[type];
		gDWCineyCamFailed[type] = false;
		heli.Init();
		found = false;
		heli.Reset();
		heli.Randomise();
		gHandShaker[0].Reset();
		for (int32 i = 0; i < heli.m_numTries; i++) {
			CVector dir = forward;
			heli.m_start = targetPos - heli.m_distBehind * dir;
			heli.m_end = targetPos + heli.m_distAhead * dir;
			heli.m_start.z += heli.m_height;
			heli.m_end.z += heli.m_height;
			bool startLeft = CGeneral::GetRandomOneInTwo();
			bool endLeft = CGeneral::GetRandomOneInTwo();
			float startSide = 1.0f, endSide = 1.0f;
			if (startLeft)
				startSide = -1.0f;
			if (endLeft)
				endSide = -1.0f;
			CVector side = right;
			side.z = 0.0f;
			heli.m_start += startSide * (heli.m_distSideways * side);
			heli.m_end += endSide * (heli.m_distSideways * side);
			if (CWorld::TestSphereAgainstWorld(
					heli.m_start, heli.m_radius, nil, true, true, false, false, false, false) == nil) {
				bool clear = !IsSightBlockedForDWCineyCam(targetPos, heli.m_start, target);
				if (clear) {
					found = true;
					break;
				}
			}
		}
		if (!found) {
			heli.Reset();
			gDWCineyCamFailed[type] = true;
			return false;
		}
		heli.m_bNoZoomIn = CGeneral::GetRandomOneInTwo();
		heli.m_bZoomOut = CGeneral::GetRandomOneInTwo();
	}
	if (gDWCineyCamFailed[type])
		return false;

	float fraction = (float)(time - gDWCineyCamStartTime) / (float)(gDWCineyCamEndTime - gDWCineyCamStartTime);
	camPos = CVector(heli.m_start.x + fraction * (heli.m_end.x - heli.m_start.x),
		heli.m_start.y + fraction * (heli.m_end.y - heli.m_start.y),
		heli.m_start.z + fraction * (heli.m_end.z - heli.m_start.z));
	targetPos += forward + (forward * speed) * heli.m_leadFactor;

	CVector dir = targetPos - camPos;
	float dist2D = dir.Magnitude2D();
	dir *= 1.0f / dist2D;
	if (dist2D < heli.m_minDist) {
		camPos.x = targetPos.x - dir.x * heli.m_minDist;
		camPos.y = targetPos.y - dir.y * heli.m_minDist;
	}
	float fov = heli.m_fovNear;
	if (fraction < heli.m_zoomInFraction && !heli.m_bNoZoomIn)
		fov = SinusInterpolation(heli.m_fovWide, heli.m_fovNear, fraction * (1.0f / heli.m_zoomInFraction));

	float dist = (camPos - targetPos).Magnitude();
	float closer = 0.0f;
	if (dist > heli.m_closeDist)
		closer = ClampedSinusInterpolation(
			0.0f, heli.m_closeFov, (dist - heli.m_closeDist) / (heli.m_closeDistRange - heli.m_closeDist));
	fov -= closer;
	float roll = fraction * heli.m_roll;

	if (heli.m_bSmooth ||
		CWorld::TestSphereAgainstWorld(camPos, gDWHeliChaseCamRadius, nil, true, true, false, false, false, false)) {
		static CVector SmoothedPos;
		if (!heli.m_bSmooth) {
			gDWHeliChaseSmoothFrames = 100;
			heli.m_bSmooth = true;
			SmoothedPos = camPos;
		}
		if (gDWHeliChaseSmoothFrames-- < 0) {
			gDWCineyCamFailed[type] = true;
			camPos = gDWCineyCamLastPos;
			return false;
		}
		CVector delta = camPos - SmoothedPos;
		camPos = SmoothedPos + gDWHeliChaseSmoothing * delta;
	}

	//! GUESS: inferred from the registers of fraction: the original has a test about here that sets something nobody
	//! reads afterwards. What it tests and sets is not known (several forms give the same code)
	if (heli.m_bSmooth)
		closer = 0.0f;

	if (!heli.m_bLookAtLastSeen) {
		CColPoint point;
		CEntity *entity;
		CWorld::pIgnoreEntity = target;
		bool clear =
			!CWorld::ProcessLineOfSight(targetPos, camPos, point, entity, true, true, false, false, false, false);
		CWorld::pIgnoreEntity = nil;
		if (!clear) {
			heli.m_bWasHidden = true;
			if (!heli.m_bZoomOut && heli.m_framesHidden < heli.m_maxFramesHidden / 4) {
				heli.m_bZoomOut = true;
				heli.m_zoomOutStartFov = fov;
				heli.m_zoomOutEndTime = time + heli.m_zoomOutDuration;
				heli.m_zoomOutStartTime = time;
			}
			if (heli.m_framesHidden-- == 0) {
				heli.m_lastSeenPos = targetPos;
				heli.m_bLookAtLastSeen = true;
			}
		} else {
			heli.m_framesHidden++;
			if (heli.m_framesHidden > heli.m_maxFramesHidden)
				heli.m_framesHidden = heli.m_maxFramesHidden;
		}
	} else {
		targetPos = heli.m_lastSeenPos;
		if (heli.m_framesToLookAtLastSeen-- == 0) {
			gDWCineyCamFailed[type] = true;
			return false;
		}
	}
	if (!heli.m_bZoomOut && heli.m_zoomOutFraction <= fraction) {
		heli.m_bZoomOut = true;
		heli.m_zoomOutStartFov = fov;
		heli.m_zoomOutEndTime = time + heli.m_zoomOutDuration;
		heli.m_zoomOutStartTime = time;
	}
	if (heli.m_bZoomOut)
		fov = ClampedSinusInterpolation(heli.m_zoomOutStartFov, heli.m_fovWide,
			((float)time - (float)heli.m_zoomOutStartTime) /
				((float)heli.m_zoomOutEndTime - (float)heli.m_zoomOutStartTime));

	if (IsTimeToExitThisDWCineyCamMode(OBBE_20, camPos, targetPos, fraction, false)) {
		gDWCineyCamFailed[type] = true;
		return false;
	}
	FinaliseDWCineyCamMode(camPos, targetPos, roll, fov, heli.m_nearClip, 1.0f);
	return true;
}

// 383c18
bool
IsStreetLightForDWCineyCam(int32 id)
{
	return id == gpModelIndices->MI_SINGLESTREETLIGHTS1 || id == gpModelIndices->MI_SINGLESTREETLIGHTS2 ||
		id == gpModelIndices->MI_SINGLESTREETLIGHTS3 || id == gpModelIndices->MI_BOLLARDLIGHT ||
		id == gpModelIndices->MI_MLAMPPOST || id == gpModelIndices->MI_STREETLAMP1 ||
		id == gpModelIndices->MI_STREETLAMP2 || id == gpModelIndices->MI_TELEGRAPH_POLE ||
		id == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI || id == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL;
}

int32 gDWCamManMaxFramesHidden = 100; // 0x489094
float gDWCamManSearchRadius = 50.0f; // 0x489098
float gDWCamManMinDist = 5.0f;  // 0x48909C
float gDWCamManSightDist = 6.0f; // 0x4890A0
float gDWCamManDistFromLamp = 1.0f; // 0x4890A4
float gDWCamManFovDist = 30.0f;  // 0x4890A8
float gDWCamManFovNear = 70.0f;  // 0x4890AC
float gDWCamManFovFar = 15.0f;  // 0x4890B0
float gDWCamManZoomFraction = 0.1f; // 0x4890B4
float gDWCamManZoomStartFov = 70.0f; // 0x4890B8
float gDWCamManShakeFactor = 8.0f; // 0x4890BC
float gDWCamManMinShake = 0.2f;  // 0x4890C0

// 383ca8
bool
CCam::Process_DW_CamManCam(bool bCheckOnly)
{
	TheCamera.m_bUseNearClipScript = false;
	if (CamTargetEntity == nil)
		return false;
	if (!CamTargetEntity->IsVehicle())
		return false;

	CEntity *target;
	CVehicle *vehicle;
	CVector targetPos, camPos, up, right, forward, moveSpeed, turnSpeed;
	float speed, turnSpeedMag;
	CColSphere sphere;
	int32 type = MODE_DW_CAM_MAN - MODE_DW_HELI_CHASE;
	GetCoreDataForDWCineyCamMode(
		target, vehicle, targetPos, camPos, up, right, forward, moveSpeed, speed, turnSpeed, turnSpeedMag, sphere);
	int32 time = CTimer::GetTimeInMilliseconds();

	static CVector LampPos;
	static int32 FramesHidden = gDWCamManMaxFramesHidden;
	if (gDWLastModeForCineyCam != MODE_DW_CAM_MAN || gLastFrameProcessedDWCineyCam < CTimer::GetFrameCounter() - 1) {
		CEntity *objects[16];
		CVector sight, top;
		CEntity *lamp = nil;
		gDWLastModeForCineyCam = MODE_DW_CAM_MAN;
		FramesHidden = gDWCamManMaxFramesHidden;
		gDWCineyCamFailed[type] = false;
		gDWCineyCamStartTime = time;
		gDWCineyCamEndTime = time + gDWCineyCamDuration[type];
		gHandShaker[0].Reset();

		int16 numObjects;
		CVector centre = targetPos + gDWCamManSearchRadius * forward;
		CWorld::FindObjectsInRange(
			centre, gDWCamManSearchRadius, true, &numObjects, 15, objects, false, false, false, true, true);
		float nearest = 10000.0f;
		for (int16 i = 0; i < numObjects; i++) {
			if (objects[i]->GetUp().z > 0.9f && IsStreetLightForDWCineyCam(objects[i]->GetModelIndex())) {
				float dist = (objects[i]->GetPosition() - targetPos).Magnitude2D();
				if (dist < nearest && dist > gDWCamManMinDist) {
					top = objects[i]->GetColModel()->boundingBox.max;
					top = objects[i]->GetMatrix() * top;
					top.z -= objects[i]->GetColModel()->boundingBox.max.z;
					top.z += 0.5f * objects[i]->GetColModel()->boundingBox.min.z;
					sight = top - targetPos;
					sight.Normalise();
					sight += targetPos;
					if (gDWCamManSightDist > 0.0f &&
						CWorld::GetIsLineOfSightClear(top, sight, true, false, false, false, false, true, true)) {
						nearest = dist;
						lamp = objects[i];
						camPos = top;
						LampPos = top;
					}
				}
			}
		}
		if (lamp == nil) {
			gDWCineyCamFailed[type] = true;
			return false;
		}
	}

	float fraction = (float)(time - gDWCineyCamStartTime) / (float)(gDWCineyCamEndTime - gDWCineyCamStartTime);
	if (!gDWCineyCamFailed[type]) {
		camPos = LampPos;
		CVector dir = targetPos - LampPos;
		dir.Normalise();
		camPos += gDWCamManDistFromLamp * dir;
	}
	float dist = (targetPos - camPos).Magnitude();
	float ramp = SinusRamp(Clamp01(dist / gDWCamManFovDist));
	float nearFov = gDWCamManFovNear;
	float farFov = gDWCamManFovFar;
	float fov = nearFov + HalfTimes(ramp, farFov - nearFov);
	if (fraction < gDWCamManZoomFraction) {
		float zoom;
		if (fraction / gDWCamManZoomFraction >= 0.0f) {
			//! MAYBE: a second division for the same value, needed for the match
			zoom = fraction / gDWCamManZoomFraction;
			zoom = MinF(zoom, 1.0f);
		} else
			zoom = 0.0f;
		fov = SinusInterpolation(gDWCamManZoomStartFov, fov, zoom);
	}

	if (IsTimeToExitThisDWCineyCamMode(OBBE_21, camPos, targetPos, fraction, false)) {
		gDWCineyCamFailed[type] = true;
		return false;
	}
	CColPoint point;
	CEntity *entity;
	CWorld::pIgnoreEntity = target;
	bool clear = !CWorld::ProcessLineOfSight(targetPos, camPos, point, entity, true, true, false, false, false, false);
	CWorld::pIgnoreEntity = nil;
	if (!clear) {
		if (FramesHidden-- == 0) {
			gDWCineyCamFailed[type] = true;
			return false;
		}
	} else if (FramesHidden++ > gDWCamManMaxFramesHidden)
		FramesHidden = gDWCamManMaxFramesHidden;

	float shake = MaxF(gDWCamManMinShake, moveSpeed.Magnitude() * gDWCamManShakeFactor);
	float amount;
	if (shake >= 0.0f) {
		if (shake <= 1.0f)
			amount = shake;
		else
			amount = 1.0f;
	} else
		amount = 0.0f;
	FinaliseDWCineyCamMode(camPos, targetPos, 0.0f, fov, GetNearClipForFOV(fov), amount);
	return true;
}

int32 gDWBirdyMaxFramesHidden = 30; // 0x4890C4
float gDWBirdySearchRadiusAhead = 50.0f; // 0x4890C8
float gDWBirdySearchRadiusBehind = 50.0f; // 0x4890CC
float unk_4890D0 = 2.0f;  // 0x4890D0, no reader seen
float gDWBirdyDistAhead = 2.0f;  // 0x4890D4
float gDWBirdyDistBehind = 1.0f; // 0x4890D8
float gDWBirdySightDist = 6.0f;  // 0x4890DC
float gDWBirdyDistFromLamp = 1.0f; // 0x4890E0

// 3846c8: flies from one street light to another one
bool
CCam::Process_DW_BirdyCam(bool bCheckOnly)
{
	TheCamera.m_bUseNearClipScript = false;
	if (CamTargetEntity == nil)
		return false;
	if (!CamTargetEntity->IsVehicle())
		return false;

	CEntity *target;
	CVehicle *vehicle;
	CVector targetPos, camPos, up, right, forward, moveSpeed, turnSpeed;
	float speed, turnSpeedMag;
	CColSphere sphere;
	GetCoreDataForDWCineyCamMode(
		target, vehicle, targetPos, camPos, up, right, forward, moveSpeed, speed, turnSpeed, turnSpeedMag, sphere);
	int32 time = CTimer::GetTimeInMilliseconds();

	int32 type = MODE_DW_BIRDY - MODE_DW_HELI_CHASE;
	static CVector LampPos[2];
	static int32 FramesHidden = gDWBirdyMaxFramesHidden;
	if (gDWLastModeForCineyCam != MODE_DW_BIRDY || gLastFrameProcessedDWCineyCam < CTimer::GetFrameCounter() - 1) {
		gDWCineyCamFailed[type] = false;
		gDWLastModeForCineyCam = MODE_DW_BIRDY;
		gDWCineyCamStartTime = time;
		FramesHidden = gDWBirdyMaxFramesHidden;
		gDWCineyCamEndTime = time + gDWCineyCamDuration[type];
		gHandShaker[0].Reset();

		CEntity *objectsAhead[128], *objectsBehind[128], *lampsAhead[128], *lampsBehind[128];
		int16 numLampsAhead = 0;
		CEntity *lamps[2] = { nil, nil };
		CVector sight, top1, top2;
		int16 numAhead, numBehind;
		CVector centreAhead = targetPos + gDWBirdyDistAhead * (gDWBirdySearchRadiusAhead * forward);
		CWorld::FindObjectsInRange(centreAhead, gDWBirdySearchRadiusAhead, true, &numAhead, 127, objectsAhead, false,
			false, false, true, true);
		CVector centreBehind = targetPos - gDWBirdyDistBehind * (gDWBirdySearchRadiusBehind * forward);
		CWorld::FindObjectsInRange(centreBehind, gDWBirdySearchRadiusBehind, true, &numBehind, 127, objectsBehind,
			false, false, false, true, true);
		for (int32 i = 0; i < numAhead; i++)
			if (objectsAhead[i]->GetUp().z > 0.9f && IsStreetLightForDWCineyCam(objectsAhead[i]->GetModelIndex()))
				lampsAhead[numLampsAhead++] = objectsAhead[i];
		int16 numLampsBehind = 0;
		for (int32 i = 0; i < numBehind; i++)
			if (objectsBehind[i]->GetUp().z > 0.9f && IsStreetLightForDWCineyCam(objectsBehind[i]->GetModelIndex()))
				lampsBehind[numLampsBehind++] = objectsBehind[i];

		bool found = false;
		for (int32 i = 0; i < numLampsAhead && !found; i++) {
			if (lampsAhead[i]->GetUp().z > 0.9f && IsStreetLightForDWCineyCam(lampsAhead[i]->GetModelIndex())) {
				top1 = lampsAhead[i]->GetColModel()->boundingBox.max;
				top1 = lampsAhead[i]->GetMatrix() * top1;
				float maxZ = lampsAhead[i]->GetColModel()->boundingBox.max.z;
				float minZ = lampsAhead[i]->GetColModel()->boundingBox.min.z;
				top1.z -= CGeneral::GetRandomNumberInRange(1.0f, maxZ - 0.5f * minZ);
				sight = top1 - targetPos;
				sight.Normalise();
				//! MAYBE: a variable of its own is needed for the match
				float minSightDist = 0.0f;
				sight += targetPos;
				if (gDWBirdySightDist > minSightDist) {
					for (int32 j = i; j < numLampsBehind && !found; j++) {
						if (lampsBehind[j]->GetUp().z > 0.9f &&
							IsStreetLightForDWCineyCam(lampsBehind[j]->GetModelIndex())) {
							// the collision model of [i], the matrix of [j]: like that in the original
							top2 = lampsBehind[i]->GetColModel()->boundingBox.max;
							top2 = lampsBehind[j]->GetMatrix() * top2;
							float maxZ = lampsBehind[i]->GetColModel()->boundingBox.max.z;
							float minZ = lampsBehind[i]->GetColModel()->boundingBox.min.z;
							top2.z -= CGeneral::GetRandomNumberInRange(1.0f, maxZ - 0.5f * minZ);
							if (CWorld::GetIsLineOfSightClear(
									top1, top2, true, false, false, false, false, true, true) &&
								CWorld::GetIsLineOfSightClear(
									top2, sight, true, false, false, false, false, true, true)) {
								camPos = top1;
								LampPos[0] = top1;
								LampPos[1] = top2;
								found = true;
							}
						}
					}
				}
			}
		}
		if (!found) {
			gDWCineyCamFailed[type] = true;
			return false;
		}
	}

	float fraction = (float)(time - gDWCineyCamStartTime) / (float)(gDWCineyCamEndTime - gDWCineyCamStartTime);
	CVector start = LampPos[1];
	CVector end = LampPos[0];
	CVector dir = start - end;
	dir.Normalise();
	start -= gDWBirdyDistFromLamp * dir;
	end += 2.0f * (gDWBirdyDistFromLamp * dir);
	if (!gDWCineyCamFailed[type])
		camPos = CVector(SinusInterpolation(start.x, end.x, fraction), SinusInterpolation(start.y, end.y, fraction),
			SinusInterpolation(start.z, end.z, fraction));

	if (IsTimeToExitThisDWCineyCamMode(OBBE_22, camPos, targetPos, fraction, false)) {
		gDWCineyCamFailed[type] = true;
		return false;
	}
	CColPoint point;
	CEntity *entity;
	CWorld::pIgnoreEntity = target;
	bool clear = !CWorld::ProcessLineOfSight(targetPos, camPos, point, entity, true, true, false, false, false, false);
	CWorld::pIgnoreEntity = nil;
	if (!clear) {
		if (FramesHidden-- == 0) {
			gDWCineyCamFailed[type] = true;
			return false;
		}
	} else if (FramesHidden++ > gDWBirdyMaxFramesHidden)
		FramesHidden = gDWBirdyMaxFramesHidden;
	FinaliseDWCineyCamMode(camPos, targetPos, 0.0f, 70.0f, 0.3f, 0.0f);
	return true;
}

int32 gDWPlaneSpotterNumTries = 8; // 0x4890E4
float gDWPlaneSpotterDistDown = 100.0f; // 0x4890E8
float gDWPlaneSpotterDist = 100.0f; // 0x4890EC
bool gDWPlaneSpotterZoom = false; // 0x4890F0
float gDWPlaneSpotterFovDist = 100.0f; // 0x4890F4
float gDWPlaneSpotterFovNear = 70.0f; // 0x4890F8
float gDWPlaneSpotterFovFar = 12.0f; // 0x4890FC
float gDWPlaneSpotterZoomFraction = 0.1f; // 0x489100
int32 gDWPlaneSpotterMaxFramesHidden = 100; // 0x489104

// 3853f8: stands on the ground
bool
CCam::Process_DW_PlaneSpotterCam(bool bCheckOnly)
{
	TheCamera.m_bUseNearClipScript = false;
	if (CamTargetEntity == nil)
		return false;
	if (!CamTargetEntity->IsVehicle())
		return false;

	CEntity *target;
	CVehicle *vehicle;
	CVector targetPos, camPos, up, right, forward, moveSpeed, turnSpeed;
	float speed, turnSpeedMag;
	CColSphere sphere;
	int32 type = MODE_DW_PLANE_SPOTTER - MODE_DW_HELI_CHASE;
	GetCoreDataForDWCineyCamMode(
		target, vehicle, targetPos, camPos, up, right, forward, moveSpeed, speed, turnSpeed, turnSpeedMag, sphere);
	int32 time = CTimer::GetTimeInMilliseconds();

	static CVector GroundPos;
	if (gDWLastModeForCineyCam != MODE_DW_PLANE_SPOTTER ||
		gLastFrameProcessedDWCineyCam < CTimer::GetFrameCounter() - 1) {
		gDWLastModeForCineyCam = MODE_DW_PLANE_SPOTTER;
		gDWCineyCamFailed[type] = false;
		gDWCineyCamStartTime = time;
		gDWCineyCamEndTime = time + gDWCineyCamDuration[type];
		bool noGround = false;
		CColPoint point;
		CEntity *entity;
		for (int32 i = 0; i < gDWPlaneSpotterNumTries; i++) {
			camPos = targetPos;
			camPos.z -= gDWPlaneSpotterDistDown;
			camPos.x += RandomInRange(gDWPlaneSpotterDist * 0.5f, gDWPlaneSpotterDist);
			camPos.y += RandomInRange(gDWPlaneSpotterDist * 0.5f, gDWPlaneSpotterDist);
			CWorld::pIgnoreEntity = target;
			noGround =
				!CWorld::ProcessLineOfSight(targetPos, camPos, point, entity, true, true, false, false, false, false);
			CWorld::pIgnoreEntity = nil;
			if (!noGround) {
				GroundPos = point.GetPoint();
				GroundPos.z += 2.0f;
				break;
			}
		}
		if (noGround) {
			gDWCineyCamFailed[type] = true;
			return false;
		}
		gDWPlaneSpotterZoom = CGeneral::GetRandomOneInTwo();
	}

	float fraction = (float)(time - gDWCineyCamStartTime) / (float)(gDWCineyCamEndTime - gDWCineyCamStartTime);
	camPos = GroundPos;
	CVector diff = camPos - targetPos;
	float fov = 70.0f;
	if (diff.Magnitude2D() < 5.0f) {
		gDWCineyCamFailed[type] = true;
		return false;
	}
	if (gDWPlaneSpotterZoom) {
		float dist = (targetPos - camPos).Magnitude();
		float ramp = SinusRamp(Clamp01(dist / gDWPlaneSpotterFovDist));
		float nearFov = gDWPlaneSpotterFovNear;
		float farFov = gDWPlaneSpotterFovFar;
		fov = nearFov + HalfTimes(ramp, farFov - nearFov);
		if (fraction < gDWPlaneSpotterZoomFraction) {
			static float StartFov = gDWPlaneSpotterFovNear;
			float zoom;
			if (fraction / gDWPlaneSpotterZoomFraction >= 0.0f) {
				zoom = fraction / gDWPlaneSpotterZoomFraction;
				zoom = MinF(zoom, 1.0f);
			} else
				zoom = 0.0f;
			fov = SinusInterpolation(StartFov, fov, zoom);
		}
	}
	CColPoint point;
	CEntity *entity;
	CWorld::pIgnoreEntity = target;
	bool clear = !CWorld::ProcessLineOfSight(targetPos, camPos, point, entity, true, true, false, false, false, false);
	CWorld::pIgnoreEntity = nil;
	static int32 FramesHidden = gDWPlaneSpotterMaxFramesHidden;
	if (!clear) {
		if (FramesHidden-- == 0) {
			gDWCineyCamFailed[type] = true;
			return false;
		}
	} else if (FramesHidden++ > gDWPlaneSpotterMaxFramesHidden)
		FramesHidden = gDWPlaneSpotterMaxFramesHidden;
	if (IsTimeToExitThisDWCineyCamMode(OBBE_23, camPos, targetPos, fraction, false)) {
		gDWCineyCamFailed[type] = true;
		return false;
	}
	FinaliseDWCineyCamMode(camPos, targetPos, 0.0f, fov, GetNearClipForFOV(fov), 1.0f);
	return true;
}

// 385aa0
bool
CCam::Process_DW_DogFightCam(bool bCheckOnly)
{
	TheCamera.m_bUseNearClipScript = false;
	return false;
}

// 385ab0
bool
CCam::Process_DW_FishCam(bool bCheckOnly)
{
	TheCamera.m_bUseNearClipScript = false;
	return false;
}

// 385ac0
float
GetSinusWave(float value, float start, float end, float numWaves)
{
	float angle = (value - start) / (end - start) * numWaves * 360.0f;
	return sinf(DEGTORAD(angle));
}

float gDWPlaneCam1Side = 1.0f;  // 0x489108
float gDWPlaneCam1MinZ = 80.0f;  // 0x48910C
float gDWPlaneCam1MinHeight = 30.0f; // 0x489110
float gDWPlaneCam1DistForward = 10.0f; // 0x489114
float gDWPlaneCam1DistSide = 30.0f; // 0x489118
float gDWPlaneCam1DistUp = 15.0f; // 0x48911C
float gDWPlaneCam1WaveHeight = 0.5f; // 0x489120
int32 gDWPlaneCam1NumWaves = 4;  // 0x489124
float gDWPlaneCam1MoveUp = -150.0f; // 0x489128
int32 gDWPlaneCam1MaxFramesHidden = 100; // 0x48912C

// 385b10
bool
CCam::Process_DW_PlaneCam1(bool bCheckOnly)
{
	TheCamera.m_bUseNearClipScript = false;
	if (CamTargetEntity == nil)
		return false;
	if (!CamTargetEntity->IsVehicle())
		return false;

	CEntity *target;
	CVehicle *vehicle;
	CVector targetPos, camPos, up, right, forward, moveSpeed, turnSpeed;
	float speed, turnSpeedMag;
	CColSphere sphere;
	int32 type = MODE_DW_PLANECAM1 - MODE_DW_HELI_CHASE;
	GetCoreDataForDWCineyCamMode(
		target, vehicle, targetPos, camPos, up, right, forward, moveSpeed, speed, turnSpeed, turnSpeedMag, sphere);
	int32 time = CTimer::GetTimeInMilliseconds();

	if (targetPos.z < gDWPlaneCam1MinZ) {
		gDWCineyCamFailed[type] = true;
		return false;
	}
	static float MoveDir;
	if (gDWLastModeForCineyCam != MODE_DW_PLANECAM1 || gLastFrameProcessedDWCineyCam < CTimer::GetFrameCounter() - 1) {
		gDWLastModeForCineyCam = MODE_DW_PLANECAM1;
		gDWCineyCamStartTime = time;
		gDWCineyCamEndTime = time + gDWCineyCamDuration[type];
		gDWCineyCamFailed[type] = false;
		if (IsSightBlockedForDWCineyCam(targetPos, camPos, target)) {
			gDWCineyCamFailed[type] = true;
			return false;
		}
		MoveDir = 1.0f;
		if (CGeneral::GetRandomOneInTwo())
			MoveDir = -MoveDir;
		if (CGeneral::GetRandomOneInTwo())
			gDWPlaneCam1Side = -1.0f;
	} else if (TheCamera.GetHeightOverGround() < gDWPlaneCam1MinHeight) {
		gDWCineyCamFailed[type] = true;
		return false;
	}

	float fraction = (float)(time - gDWCineyCamStartTime) / (float)(gDWCineyCamEndTime - gDWCineyCamStartTime);
	CVector fwd = forward;
	CVector side = right;
	fwd.Normalise();
	side.Normalise();
	side *= gDWPlaneCam1Side;
	camPos = targetPos + gDWPlaneCam1DistForward * fwd;
	camPos += gDWPlaneCam1DistSide * side;
	camPos += gDWPlaneCam1DistUp * up;
	camPos += MoveDir * ((fraction - 0.5f) * (gDWPlaneCam1MoveUp * up));
	float wave = GetSinusWave(time, gDWCineyCamStartTime, gDWCineyCamEndTime, gDWPlaneCam1NumWaves);
	camPos += wave * (gDWPlaneCam1WaveHeight * up);

	CColPoint point;
	CEntity *entity;
	CWorld::pIgnoreEntity = target;
	bool clear = !CWorld::ProcessLineOfSight(targetPos, camPos, point, entity, true, true, false, false, false, false);
	CWorld::pIgnoreEntity = nil;
	static int32 FramesHidden = gDWPlaneCam1MaxFramesHidden;
	if (!clear) {
		if (FramesHidden-- == 0) {
			gDWCineyCamFailed[type] = true;
			return false;
		}
	} else if (FramesHidden++ > gDWPlaneCam1MaxFramesHidden)
		FramesHidden = gDWPlaneCam1MaxFramesHidden;
	if (IsTimeToExitThisDWCineyCamMode(OBBE_26, camPos, targetPos, fraction, false)) {
		gDWCineyCamFailed[type] = true;
		return false;
	}
	FinaliseDWCineyCamMode(camPos, targetPos, 0.0f, 70.0f, 5.0f, 1.0f);
	return true;
}

float gDWPlaneCam2Side = 1.0f;  // 0x489130
float gDWPlaneCam2MinZ = 80.0f;  // 0x489134
float gDWPlaneCam2DistForward = 30.0f; // 0x489138
float gDWPlaneCam2DistSide = 30.0f; // 0x48913C
float gDWPlaneCam2DistUp = 5.0f; // 0x489140
float gDWPlaneCam2WaveHeight = 0.5f; // 0x489144
int32 gDWPlaneCam2NumWaves = 4;  // 0x489148
int32 gDWPlaneCam2MaxFramesHidden = 100; // 0x48914C

// 3861d8
bool
CCam::Process_DW_PlaneCam2(bool bCheckOnly)
{
	TheCamera.m_bUseNearClipScript = false;
	if (CamTargetEntity == nil)
		return false;
	if (!CamTargetEntity->IsVehicle())
		return false;

	CEntity *target;
	CVehicle *vehicle;
	CVector targetPos, camPos, up, right, forward, moveSpeed, turnSpeed;
	float speed, turnSpeedMag;
	CColSphere sphere;
	int32 type = MODE_DW_PLANECAM2 - MODE_DW_HELI_CHASE;
	GetCoreDataForDWCineyCamMode(
		target, vehicle, targetPos, camPos, up, right, forward, moveSpeed, speed, turnSpeed, turnSpeedMag, sphere);
	int32 time = CTimer::GetTimeInMilliseconds();

	if (targetPos.z < gDWPlaneCam2MinZ) {
		gDWCineyCamFailed[type] = true;
		return false;
	}
	static float unk_6F44B0; // chosen like MoveDir, but not used
	static float MoveDir;
	if (gDWLastModeForCineyCam != MODE_DW_PLANECAM2 || gLastFrameProcessedDWCineyCam < CTimer::GetFrameCounter() - 1) {
		gDWLastModeForCineyCam = MODE_DW_PLANECAM2;
		gDWCineyCamFailed[type] = false;
		gDWCineyCamStartTime = time;
		gDWCineyCamEndTime = time + gDWCineyCamDuration[type];
		CColPoint point;
		CEntity *entity;
		CWorld::pIgnoreEntity = target;
		bool hit = CWorld::ProcessLineOfSight(targetPos, camPos, point, entity, true, true, false, false, false, false);
		CWorld::pIgnoreEntity = nil;
		if (hit) {
			gDWCineyCamFailed[type] = true;
			return false;
		}
		unk_6F44B0 = 1.0f;
		if (CGeneral::GetRandomOneInTwo())
			unk_6F44B0 = -unk_6F44B0;
		MoveDir = 1.0f;
		if (CGeneral::GetRandomOneInTwo())
			MoveDir = -MoveDir;
		if (CGeneral::GetRandomOneInTwo())
			gDWPlaneCam2Side = -1.0f;
	}

	float fraction = (float)(time - gDWCineyCamStartTime) / (float)(gDWCineyCamEndTime - gDWCineyCamStartTime);
	CVector fwd = forward;
	CVector side = right;
	fwd.Normalise();
	side.Normalise();
	fwd *= 1.0f + fraction * -2.0f;
	fwd *= MoveDir;
	side *= 1.0f - fraction;
	side *= gDWPlaneCam2Side;
	camPos = targetPos + gDWPlaneCam2DistForward * fwd;
	camPos += gDWPlaneCam2DistSide * side;
	camPos += gDWPlaneCam2DistUp * up;
	float wave = GetSinusWave(time, gDWCineyCamStartTime, gDWCineyCamEndTime, gDWPlaneCam2NumWaves);
	camPos += wave * (gDWPlaneCam2WaveHeight * up);

	CColPoint point;
	CEntity *entity;
	CWorld::pIgnoreEntity = target;
	bool clear = !CWorld::ProcessLineOfSight(targetPos, camPos, point, entity, true, true, false, false, false, false);
	CWorld::pIgnoreEntity = nil;
	static int32 FramesHidden = gDWPlaneCam2MaxFramesHidden;
	if (!clear) {
		if (FramesHidden-- == 0) {
			gDWCineyCamFailed[type] = true;
			return false;
		}
	} else if (FramesHidden++ > gDWPlaneCam2MaxFramesHidden)
		FramesHidden = gDWPlaneCam2MaxFramesHidden;
	if (IsTimeToExitThisDWCineyCamMode(OBBE_27, camPos, targetPos, fraction, false)) {
		gDWCineyCamFailed[type] = true;
		return false;
	}
	FinaliseDWCineyCamMode(camPos, targetPos, 0.0f, 70.0f, 5.0f, 1.0f);
	return true;
}

float gDWPlaneCam3MinZ = 80.0f;  // 0x489150
float gDWPlaneCam3DistForward = 15.0f; // 0x489154, set to the length of the vehicle
float gDWPlaneCam3DistUp = 5.0f; // 0x489158
int32 gDWPlaneCam3MaxFramesHidden = 100; // 0x48915C

// 3868c0
bool
CCam::Process_DW_PlaneCam3(bool bCheckOnly)
{
	TheCamera.m_bUseNearClipScript = false;
	if (CamTargetEntity == nil)
		return false;
	if (!CamTargetEntity->IsVehicle())
		return false;

	CEntity *target;
	CVehicle *vehicle;
	CVector targetPos, camPos, up, right, forward, moveSpeed, turnSpeed;
	float speed, turnSpeedMag;
	CColSphere sphere;
	int32 type = MODE_DW_PLANECAM3 - MODE_DW_HELI_CHASE;
	GetCoreDataForDWCineyCamMode(
		target, vehicle, targetPos, camPos, up, right, forward, moveSpeed, speed, turnSpeed, turnSpeedMag, sphere);
	int32 time = CTimer::GetTimeInMilliseconds();

	if (targetPos.z < gDWPlaneCam3MinZ) {
		gDWCineyCamFailed[type] = true;
		return false;
	}
	if (gDWLastModeForCineyCam != MODE_DW_PLANECAM3 || gLastFrameProcessedDWCineyCam < CTimer::GetFrameCounter() - 1) {
		gDWLastModeForCineyCam = MODE_DW_PLANECAM3;
		gDWCineyCamFailed[type] = false;
		gDWCineyCamStartTime = time;
		gDWCineyCamEndTime = time + gDWCineyCamDuration[type];
		CColPoint point;
		CEntity *entity;
		CWorld::pIgnoreEntity = target;
		bool hit = CWorld::ProcessLineOfSight(targetPos, camPos, point, entity, true, true, false, false, false, false);
		CWorld::pIgnoreEntity = nil;
		if (hit) {
			gDWCineyCamFailed[type] = true;
			return false;
		}
	}

	float fraction = (float)(time - gDWCineyCamStartTime) / (float)(gDWCineyCamEndTime - gDWCineyCamStartTime);
	CColModel *colModel = target->GetColModel();
	CVector halfSize = colModel->boundingBox.max - colModel->boundingBox.min;
	halfSize *= 0.5f;
	gDWPlaneCam3DistForward = 2.0f * halfSize.y;
	camPos = targetPos + gDWPlaneCam3DistForward * forward;
	camPos += gDWPlaneCam3DistUp * up;

	CColPoint point;
	CEntity *entity;
	CWorld::pIgnoreEntity = target;
	bool clear = !CWorld::ProcessLineOfSight(targetPos, camPos, point, entity, true, true, false, false, false, false);
	CWorld::pIgnoreEntity = nil;
	static int32 FramesHidden = gDWPlaneCam3MaxFramesHidden;
	if (!clear) {
		if (FramesHidden-- == 0) {
			gDWCineyCamFailed[type] = true;
			return false;
		}
	} else if (FramesHidden++ > gDWPlaneCam3MaxFramesHidden)
		FramesHidden = gDWPlaneCam3MaxFramesHidden;
	if (IsTimeToExitThisDWCineyCamMode(OBBE_28, camPos, targetPos, fraction, false)) {
		gDWCineyCamFailed[type] = true;
		return false;
	}
	FinaliseDWCineyCamMode(camPos, targetPos, 0.0f, 70.0f, 5.0f, 1.0f);
	return true;
}

// 386d10
bool
CCam::IsTimeToExitThisDWCineyCamMode(
	int32 obbeMode, const CVector &source, const CVector &target, float fraction, bool bCheckSight)
{
	int32 type = obbeMode - OBBE_20;
	if (gDWCineyCamFailed[type])
		return true;
	bool inRange = false;
	float dist = (target - source).Magnitude();
	float *maxDist = &gDWCineyCamMaxDist[type];
	if (dist >= gDWCineyCamMinDist[type] && dist <= *maxDist)
		inRange = true;
	CEntity *entity = CamTargetEntity;
	bool clear = true;
	if (bCheckSight)
		clear = !IsSightBlockedForDWCineyCam(target, source, entity);
	bool timeOver = CTimer::GetTimeInMilliseconds() > gDWCineyCamEndTime;
	switch (type + OBBE_20) {
	case OBBE_20:
	case OBBE_21:
	case OBBE_22:
	case OBBE_23:
	case OBBE_24:
	case OBBE_25:
	case OBBE_26:
	case OBBE_27:
	case OBBE_28:
		if (!inRange || !clear || timeOver)
			return true;
	}
	return false;
}
