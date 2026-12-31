// Vehicle.cpp: CVehicle. Functions in address order (0x3270B0 ... 0x32F134)
#include "formats.h"
#include "tinyxml.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "pools.h"
#include "stats.h"
#include "dmaudio.h"
#include "streaming.h"
#include "modelindices.h"
#include "carctrl.h"
#include "darkel.h"
#include "fire.h"
#include "radar.h"
#include "population.h"
#include "pad.h"
#include "particle.h"
#include "surface.h"
#include "modelinfo.h"
#include "handling.h"
#include "ropes.h"
#include "waterlevel.h"
#include "timecycle.h"
#include "game.h"
#include "audiomanager.h"
#include "waterwake.h"
#include "plane.h"
#include "weather.h"
#include "camera.h"
#include "visibility.h"
#include "script.h"
#include "particleobject.h"
#include "general.h"

#define GAME_SPEED_TO_CARAI_SPEED 60.0f
#define DAMAGE_FLEE_IN_CAR_PROBABILITY_VALUE 35000
#define DAMAGE_HEALTH_TO_CATCH_FIRE 250.0f
RslGeometry *RslGeometryForAllMaterials(
	RslGeometry *geometry, RslMaterial *(*callback)(RslMaterial *, void *), void *data);

float fWheelspinOnGround = 1.0f; // 0x3D88A4
float fWheelspinInAir = 10.0f; // 0x3D88A8
float fWheelspinRise = 0.95f; // 0x3D88AC
float fWheelspinDecay = 0.7f; // 0x3D88B0
float CVehicle::rcHeliHeightLimit = 60.0f; // 48a150, only written (command 394); GetHeightAboveCeiling has constants
int32 unk_48A154 = 0; // not used
int32 unk_48A158 = 0; // not used
int32 unk_48A15C = 0; // not used
int32 unk_48A160 = 0; // not used
bool CVehicle::bCheat5 = false;
int32 unk_48A168 = 0; // not used
int32 unk_48A16C = 0; // not used
int32 unk_48A170 = 0; // not used
int32 unk_48A174 = 0; // not used
int32 unk_48A178 = 0; // not used
int32 unk_48A17C = 0; // not used
int32 unk_48A180 = 0; // not used

static inline bool
IsTaxi(int32 model)
{
	return model == MI_TAXI || model == MI_CABBIE || model == MI_BORGNINE || model == MI_KAUFMAN;
}
static inline bool
IsLimo(int32 model)
{
	return model == MI_STRETCH || model == MI_LOVEFIST;
}

CVehicle::CVehicle(uint8 CreatedBy)
	: m_pWaterWakeLeft(nil), m_pWaterWakeRight(nil), m_fWheelspinShake(0.0f), m_fChangeGearTime(0.0f), unk_2AC(0),
	  m_nLastDamagePlayer(0), m_nCurrentGear(1), m_nBladeCollisionDelay(0), m_nLastHitNetPlayer(-1), m_pWakeTrail(nil)
{
	int i;

	m_nHoldStill = 0;
	CVector &v = m_vecRopeOffset;
	v.x = 0.0f;
	v.y = 0.0f;
	v.z = 0.0f;
	bWarnedPeds = false;
	m_fSteerInput = 0.0f;
	bTyresDontBurst = false;
	bFixedColour = false;
	bIsReward = false;
	bWaterTight = false;
	bMoreResistantToDamage = false;
	bFliesAsRCHeli = false;
	bNeverUseSmallerRemovalRange = false;
	bCanFireProjectiles = false;
	bHasFixedMachineGuns = false;
	bIsInWorld = false;
	bTouchesWater = false;
	bHasBeenPhotographed = false;
	bControlSkipped = false;
	bMayUseDisabledRoads = false;
	m_type = ENTITY_TYPE_VEHICLE;
	VehicleCreatedBy = CreatedBy;
	m_nRouteSeed = 0;
	m_nRopeType = 0;
	bIsLocked = false;
	bIsLawEnforcer = false;
	bIsAmbulanceOnDuty = false;
	bIsFireTruckOnDuty = false;
	CCarCtrl::UpdateCarCount(this, false);
	m_fMaxHealth = 1000.0f;
	m_fHealth = 1000.0f;
	bEngineOn = true;
	bFreebies = true;
	pDriver = nil;
	m_nNumGettingIn = 0;
	m_nGettingInFlags = 0;
	m_nGettingOutFlags = 0;
	m_nNumMaxPassengers = 8;
	for (i = 0; i < m_nNumMaxPassengers; i++)
		pPassengers[i] = nil;
	m_nNetDriver = -1;
	m_nBombTimer = 0;
	m_pBlowUpEntity = nil;
	bComedyControls = false;
	bCraneMessageDone = false;
	bExtendedRange = false;
	bTakeLessDamage = false;
	bIsDamaged = false;
	bFadeOut = false;
	bIsBeingCarJacked = false;
	m_nTimeOfDeath = 0;
	m_pCarFire = nil;
	bHasBeenOwnedByPlayer = false;
	bCreateRoadBlockPeds = false;
	bCanBeDamaged = true;
	bUsingSpecialColModel = false;
	unk_2C2 = 0;
	bOccupantsHaveBeenGenerated = false;
	bGunSwitchedOff = false;
	m_nGunFiringTime = 0;
	m_nTimeBlocked = 0;
	bLightsOn = false;
	bIsHandbrakeOn = false;
	bVehicleColProcessed = false;
	m_numPedsUseItAsCover = 0;
	bIsCarParkVehicle = false;
	bHasAlreadyBeenRecorded = false;
	m_bSirenOrAlarm = false;
	m_nCarHornTimer = 0;
	m_nCarHornPattern = 0;
	m_nCarHornDelay = 0;
	bPartOfConvoy = false;
	bHeliMinimumTilt = false;
	bAudioChangingGear = false;
	bIsDrowning = false;
	bTyresDontBurst = false;
	bCreatedAsPoliceVehicle = false;
	bRestingOnPhysical = false;
	bParking = false;
	//! @bug never true
	bCanPark = CGeneral::GetRandomNumberInRange(0.0f, 1.0f) < 0.0f;
	bIsVan = false;
	bIsBig = false;
	bIsBus = false;
	bLowVehicle = false;
	bPlayerIsEntering = false;
	bIsReward = false;
	bEngineBroken = false;
	m_fSummedAcceleration = 0.0f;
	m_nHandlingFlags = 0;
	m_nEngineSoundFreq = 0;
	m_nEngineSoundVolume = 0;
	m_nSetPieceExtendedRangeTime = 0;
	m_nAlarmState = 0;
	m_bGarageTurnedLightsOff = 0;
	m_nDoorLock = CARLOCK_UNLOCKED;
	m_nNextShotTime = 0;
	m_pLastDamageEntity = nil;
	int32 none = -1;
	m_nLastWeaponToDamage = none;
	m_fMapObjectHeightAhead = m_fMapObjectHeightBehind = 0.0f;
	m_audioEntityId = DMAudio.CreateEntity(AUDIOTYPE_PHYSICAL, this);
	if (m_audioEntityId >= 0)
		DMAudio.SetEntityStatus(m_audioEntityId, true);
	ChooseRadioStation();
	m_pCurGroundEntity = nil;
	m_bRainAudioCounter = 0;
	m_bRainSamplesCounter = 0;
	m_comedyControlState = 0;
	m_aCollPolys[0].valid = false;
	m_aCollPolys[1].valid = false;
	GetAutoPilot()->m_nCarMission = MISSION_NONE;
	GetAutoPilot()->m_nTempAction = TEMPACT_NONE;
	GetAutoPilot()->m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	GetAutoPilot()->m_bStayInCurrentLevel = false;
	GetAutoPilot()->m_bIgnorePathfinding = false;
	GetAutoPilot()->SetSwitchDistance(20);
}

// name ours: used where the vehicle is removed together with its occupants
void
CVehicle::FlagOccupantsToDestroy()
{
	if (pDriver)
		pDriver->FlagToDestroyWhenNextProcessed();
	for (uint16 i = 0; i < m_nNumMaxPassengers; i++)
		if (GetPassenger(i))
			GetPassenger(i)->FlagToDestroyWhenNextProcessed();
}

CVehicle::~CVehicle()
{
	m_nAlarmState = 0;
	if (m_audioEntityId >= 0) {
		DMAudio.DestroyEntity(m_audioEntityId);
		m_audioEntityId = -5;
	}
	CRadar::Instance()->ClearBlipForEntity(BLIP_CAR, CPools::GetVehiclePool()->GetIndex(this));
	for (uint16 i = 0; i < m_nNumMaxPassengers; i++)
		;
	if (m_pWakeTrail)
		delete m_pWakeTrail;
	if (m_pWaterWakeLeft)
		delete m_pWaterWakeLeft;
	if (m_pWaterWakeRight)
		delete m_pWaterWakeRight;
	if (m_pCarFire)
		m_pCarFire->Extinguish();
	CCarCtrl::UpdateCarCount(this, true);
	if (bIsAmbulanceOnDuty) {
		CCarCtrl::NumAmbulancesOnDuty--;
		bIsAmbulanceOnDuty = false;
	}
	if (bIsFireTruckOnDuty) {
		CCarCtrl::NumFiretrucksOnDuty--;
		bIsFireTruckOnDuty = false;
	}
	if (GetAutoPilot()->m_pTargetCar)
		GetAutoPilot()->m_pTargetCar->CleanUpOldReference((CEntity **)&GetAutoPilot()->m_pTargetCar);
}

void *
CVehicle::operator new(size_t size)
{
	return CPools::GetVehiclePool()->New();
}

void
CVehicle::operator delete(void *p)
{
	CPools::GetVehiclePool()->Delete((CVehicle *)p);
}

int32
CVehicle::GetVehicleAppearance()
{
	if (pHandling->ModelFlags & HANDLING_IS_BIKE)
		return VEHICLE_APPEARANCE_BIKE;
	else if (pHandling->ModelFlags & HANDLING_IS_HELI)
		return VEHICLE_APPEARANCE_HELI;
	else if (pHandling->ModelFlags & HANDLING_IS_PLANE)
		return VEHICLE_APPEARANCE_PLANE;
	else if (pHandling->ModelFlags & HANDLING_IS_BOAT)
		return VEHICLE_APPEARANCE_BOAT;
	else
		return VEHICLE_APPEARANCE_CAR;
}

void
CVehicle::SetModelIndex(uint32 id)
{
	CEntity::SetModelIndex(id);
	m_aExtras[0] = CVehicleModelInfo::mspInfo->m_compsUsed[0];
	m_aExtras[1] = CVehicleModelInfo::mspInfo->m_compsUsed[1];
	m_nNumMaxPassengers = CVehicleModelInfo::GetMaximumNumberOfPassengersFromNumberOfDoors(id);
}

bool
CVehicle::CanBeDeleted()
{
	if (m_nNumGettingIn)
		return false;
	if (m_nGettingOutFlags)
		return false;

	if (pDriver) {
		if (pDriver->CharCreatedBy == MISSION_CHAR)
			return false;
		if (pDriver->GetPedState() != PED_DRIVING && pDriver->GetPedState() != PED_DEAD)
			return false;
	}

	for (uint16 i = 0; i < m_nNumMaxPassengers; i++) {
		if (GetPassenger(i)) {
			if (GetPassenger(i)->CharCreatedBy == MISSION_CHAR)
				return false;
			if (GetPassenger(i)->GetPedState() != PED_DRIVING && GetPassenger(i)->GetPedState() != PED_DEAD)
				return false;
		}
		// and once more
		if (GetPassenger(i) && GetPassenger(i)->GetPedState() != PED_DRIVING &&
			GetPassenger(i)->GetPedState() != PED_DEAD)
			return false;
	}

	switch (VehicleCreatedBy) {
	case RANDOM_VEHICLE: return true;
	case MISSION_VEHICLE: return false;
	case PARKED_VEHICLE: return true;
	case PERMANENT_VEHICLE: return false;
	case 0: break;
	}
	return true;
}

float
CVehicle::ProcessWheelRotation(tWheelState state, const CVector &fwd, const CVector &speed, float radius)
{
	float angularVelocity;
	switch (state) {
	case WHEEL_STATE_SPINNING: angularVelocity = -1.1f; break;
	case WHEEL_STATE_FIXED: angularVelocity = 0.0f; break;
	default: angularVelocity = -DotProduct(speed, fwd) / radius; break;
	}
	return angularVelocity * CTimer::GetTimeStep();
}

// name ours
bool
CVehicle::TestAndClearControlSkipped()
{
	if (bControlSkipped) {
		bControlSkipped = false;
		return true;
	}
	return false;
}

// name ours; like CVector::Normalise, with the length already known
static inline void
NormaliseWithLength(CVector &v, float length)
{
	if (length <= 0.0f)
		v.x = 1.0f;
	else
		v = 1.0f / length * v;
}

float fBurstTyreMod = 0.13f;
float fBurstSpeedMax = 0.2f;
float fWheelSpinLimit = 0.3f; // name ours
float fWheelSpinPedalLoss = 0.2f; // name ours

void
CVehicle::ProcessWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed, CVector &wheelContactPoint,
	int32 wheelsOnGround, float thrust, float brake, float adhesion, int8 wheelId, float *wheelSpeed,
	tWheelState *wheelState, uint16 wheelStatus)
{
	static bool bBraking;
	static bool bDriving;
	static bool bAlreadySkidding = false; // never reset
	float contactSpeedFwd = DotProduct(wheelContactSpeed, wheelFwd);
	float fwd = 0.0f;
	float right = 0.0f;

	bBraking = brake != 0.0f;
	if (bBraking)
		bDriving = false;
	else
		bDriving = thrust != 0.0f;

	adhesion *= CTimer::GetTimeStep();
	if (*wheelState != WHEEL_STATE_NORMAL) {
		bAlreadySkidding = true;
		adhesion *= pHandling->fTractionLoss;
		if (*wheelState == WHEEL_STATE_SPINNING &&
			(GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PLAYER_REMOTE))
			adhesion *= 1.0f - Abs(m_fGasPedal) * fWheelSpinPedalLoss;
	}
	*wheelState = WHEEL_STATE_NORMAL;

	float contactSpeedRight = DotProduct(wheelContactSpeed, wheelRight);
	if (contactSpeedRight != 0.0f) {
		right = -contactSpeedRight / wheelsOnGround;
		if (wheelStatus == WHEEL_STATUS_BURST) {
			float fwdspeed = MinF(fBurstSpeedMax, contactSpeedFwd);
			float mod = fBurstTyreMod;
			right += fwdspeed * CGeneral::GetRandomNumberInRange(-mod, mod);
		}
	}

	if (bDriving) {
		fwd = thrust;
		if (right > 0.0f) {
			if (right > adhesion)
				right = adhesion;
		} else {
			if (right < -adhesion)
				right = -adhesion;
		}
	} else if (contactSpeedFwd != 0.0f) {
		fwd = -contactSpeedFwd / wheelsOnGround;
		if (!bBraking && Abs(m_fGasPedal) < 0.01f) {
			if (m_vehType == VEHICLE_TYPE_BIKE || m_vehType == VEHICLE_TYPE_BICYCLE)
				brake = 0.6f * fWheelFriction / (pHandling->GetMass() + 200.0f);
			else if (m_vehType == VEHICLE_TYPE_PLANE)
				brake = 0.0f;
			else if (pHandling->GetMass() < 500.0f)
				brake = 0.1f * fWheelFriction / pHandling->GetMass();
			else if (GetModelIndex() == MI_RCBANDIT)
				brake = 0.2f * fWheelFriction / pHandling->GetMass();
			else
				brake = fWheelFriction / pHandling->GetMass();
		}
		if (brake <= adhesion) {
			if (fwd > 0.0f) {
				if (fwd > brake)
					fwd = brake;
			} else {
				if (fwd < -brake)
					fwd = -brake;
			}
		} else if (Abs(contactSpeedFwd) > 0.005f)
			*wheelState = WHEEL_STATE_FIXED;
	}

	float speedSq = fwd * fwd + right * right;
	if (adhesion * adhesion < speedSq) {
		if (*wheelState != WHEEL_STATE_FIXED) {
			float limit = fWheelSpinLimit;
			if (contactSpeedFwd > 0.15f && (wheelId == CARWHEEL_FRONT_LEFT || wheelId == CARWHEEL_FRONT_RIGHT))
				limit *= 2.0f;
			if (bDriving && Abs(fwd) > limit * adhesion)
				*wheelState = WHEEL_STATE_SPINNING;
			else
				*wheelState = WHEEL_STATE_SKIDDING;
		}
		float tractionLoss = pHandling->fTractionLoss;
		if (bAlreadySkidding)
			tractionLoss = 1.0f;
		else if (*wheelState == WHEEL_STATE_SPINNING &&
			(GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PLAYER_REMOTE))
			tractionLoss *= 1.0f - Abs(m_fGasPedal) * fWheelSpinPedalLoss;
		float l = adhesion / Sqrt(speedSq) * tractionLoss;
		fwd *= l;
		right *= l;
	}

	if (fwd != 0.0f || right != 0.0f) {
		CVector totalSpeed = right * wheelRight + fwd * wheelFwd;
		CVector turnForce = totalSpeed;
		bool separateTurnForce = false;
		if (pHandling->fSuspensionAntidiveMultiplier > 0.0f) {
			if (bBraking) {
				separateTurnForce = true;
				turnForce -= pHandling->fSuspensionAntidiveMultiplier * wheelFwd * fwd;
			} else if (bDriving) {
				separateTurnForce = true;
				turnForce -= 0.5f * pHandling->fSuspensionAntidiveMultiplier * wheelFwd * fwd;
			}
		}
		CVector direction = totalSpeed;
		CVector turnDirection = turnForce;
		float turnSpeed = totalSpeed.Magnitude();
		float speed = turnSpeed;
		if (separateTurnForce)
			turnSpeed = turnForce.Magnitude();
		NormaliseWithLength(direction, speed);
		if (!separateTurnForce)
			turnDirection = direction;
		else
			NormaliseWithLength(turnDirection, turnSpeed);

		float mass = m_fMass;
		CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
		float turnMass =
			1.0f / (1.0f / m_fMass + CrossProduct(wheelContactPoint - com, turnDirection).MagnitudeSqr() / m_fTurnMass);
		float impulse = speed * mass;
		float turnImpulse = turnSpeed * turnMass;
		CVector vImpulse = impulse * direction;
		CVector vTurnImpulse = turnImpulse * turnDirection;
		ApplyMoveForce(vImpulse);
		ApplyTurnForce(vTurnImpulse, wheelContactPoint);
	}
}

float fBurstBikeTyreMod = 0.05f;
float fBurstBikeSpeedMax = 0.08f;
float fTweakBikeWheelTurnForce = 2.0f;

void
CVehicle::ProcessBikeWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed,
	CVector &wheelContactPoint, int32 wheelsOnGround, float thrust, float brake, float adhesion, float destabTraction,
	int8 wheelId, float *wheelSpeed, tWheelState *wheelState, eBikeWheelSpecial special, uint16 wheelStatus)
{
	static bool bBraking;
	static bool bDriving;
	static bool bReversing;
	static bool bAlreadySkidding = false; // never reset
	float contactSpeedFwd = DotProduct(wheelContactSpeed, wheelFwd);
	float fwd = 0.0f;
	float right = 0.0f;

	bBraking = brake != 0.0f;
	if (bBraking) {
		bDriving = false;
		bReversing = false;
	} else {
		bDriving = thrust != 0.0f;
		bReversing = thrust < 0.0f;
	}

	float contactSpeedRight;
	if (*wheelState != WHEEL_STATE_NORMAL)
		bAlreadySkidding = true;
	*wheelState = WHEEL_STATE_NORMAL;
	adhesion *= CTimer::GetTimeStep();
	if (bAlreadySkidding)
		adhesion *= pHandling->fTractionLoss;

	if (special == BIKE_WHEELSPEC_2 || special == BIKE_WHEELSPEC_3)
		contactSpeedRight = 0.0f;
	else
		contactSpeedRight = DotProduct(wheelContactSpeed, wheelRight);
	if (contactSpeedRight != 0.0f) {
		right = -contactSpeedRight / wheelsOnGround;
		if (wheelStatus == WHEEL_STATUS_BURST) {
			float fwdspeed = MinF(fBurstBikeSpeedMax, contactSpeedFwd);
			float mod = fBurstBikeTyreMod;
			right += fwdspeed * CGeneral::GetRandomNumberInRange(-mod, mod);
		}
	}

	if (bDriving) {
		fwd = thrust;
		if (right > 0.0f) {
			if (right > adhesion)
				right = adhesion;
		} else {
			if (right < -adhesion)
				right = -adhesion;
		}
	} else if (contactSpeedFwd != 0.0f) {
		fwd = -contactSpeedFwd / wheelsOnGround;
		if (!bBraking && Abs(m_fGasPedal) < 0.01f) {
			if (m_vehType == VEHICLE_TYPE_BIKE || m_vehType == VEHICLE_TYPE_BICYCLE)
				brake = 0.6f * fWheelFriction / (pHandling->GetMass() + 200.0f);
			else if (pHandling->GetMass() < 500.0f)
				brake = 0.2f * fWheelFriction / pHandling->GetMass();
			else if (GetModelIndex() == MI_RCBANDIT)
				brake = 0.2f * fWheelFriction / pHandling->GetMass();
			else
				brake = fWheelFriction / pHandling->GetMass();
		}
		if (brake <= adhesion) {
			if (fwd > 0.0f) {
				if (fwd > brake)
					fwd = brake;
			} else {
				if (fwd < -brake)
					fwd = -brake;
			}
		} else if (Abs(contactSpeedFwd) > 0.005f)
			*wheelState = WHEEL_STATE_FIXED;
	}

	float speedSq = fwd * fwd + right * right;
	if (adhesion * adhesion < speedSq) {
		if (*wheelState != WHEEL_STATE_FIXED) {
			if (bDriving && contactSpeedFwd < 0.2f) {
				if (GetModelIndex() != MI_BMXGIRL && GetModelIndex() != MI_BMXBOY)
					*wheelState = WHEEL_STATE_SPINNING;
			} else
				*wheelState = WHEEL_STATE_SKIDDING;
		}
		float tractionLoss = pHandling->fTractionLoss;
		if (bAlreadySkidding)
			tractionLoss = 1.0f;
		float l = adhesion / Sqrt(speedSq) * tractionLoss;
		fwd *= l;
		right *= l;
		if (destabTraction < 1.0f)
			right *= destabTraction;
	} else if (destabTraction < 1.0f) {
		if (!bAlreadySkidding)
			destabTraction *= pHandling->fTractionLoss;
		if (adhesion * adhesion * destabTraction * destabTraction < speedSq)
			right *= destabTraction * adhesion / Sqrt(speedSq);
	}

	if (fwd != 0.0f || right != 0.0f) {
		CVector totalSpeed = right * wheelRight + fwd * wheelFwd;
		CVector direction = totalSpeed;
		direction.Normalise();
		float speed = totalSpeed.Magnitude();
		float mass = m_fMass;
		float turnMass =
			1.0f / (1.0f / m_fMass + CrossProduct(wheelContactPoint, direction).MagnitudeSqr() / m_fTurnMass);
		float impulse = speed * mass;
		float turnImpulse = speed * turnMass;
		CVector vImpulse = impulse * direction;
		CVector vTurnImpulse = turnImpulse * direction;
		ApplyMoveForce(vImpulse);

		float turnRight = DotProduct(vTurnImpulse, GetRight());
		float contactRight = DotProduct(wheelContactPoint, GetRight());
		float contactFwd = DotProduct(wheelContactPoint, GetForward());
		if (wheelId != BIKEWHEEL_REAR || !bBraking && !bReversing)
			ApplyTurnForce(fTweakBikeWheelTurnForce * (vTurnImpulse - turnRight * GetRight()),
				wheelContactPoint - contactRight * GetRight());
		ApplyTurnForce(turnRight * GetRight(), contactFwd * GetForward());
	}
}

int32
CVehicle::FindTyreNearestPoint(float x, float y)
{
	CVector pos(x - GetPosition().x, y - GetPosition().y, 0.0f);
	float fwd = DotProduct(pos, GetForward());
	float right = DotProduct(pos, GetRight());
	int32 piece = CAR_PIECE_WHEEL_LF;

	if (m_vehType == VEHICLE_TYPE_BIKE || m_vehType == VEHICLE_TYPE_BICYCLE) {
		if (fwd > 0.0f)
			piece = CAR_PIECE_WHEEL_LF;
		else
			piece = CAR_PIECE_WHEEL_LR;
	} else if (fwd > 0.0f) {
		if (right > 0.0f)
			piece = CAR_PIECE_WHEEL_RF;
	} else {
		if (right > 0.0f)
			piece = CAR_PIECE_WHEEL_RR;
		else
			piece = CAR_PIECE_WHEEL_LR;
	}
	return piece - CAR_PIECE_WHEEL_LF;
}

// name ours
bool
CVehicle::CanBeHurtBy(CEntity *damagedBy, eWeaponType weaponType, int8 *result)
{
	if (!bCanBeDamaged)
		return false;
	//! @bug nothing sets this flag, bOnlyDamagedByPlayer was meant, as in InflictDamage
	if (GetStatus() != STATUS_PLAYER && bPhysInvulnerable && damagedBy != FindPlayerPed() &&
		damagedBy != FindPlayerVehicle())
		return false;
	if (FindPlayerPed() && damagedBy == FindPlayerPed() && FindPlayerPed()->m_attachedTo == this)
		return false;
	*result = false;
	return true;
}

void
CVehicle::InflictDamage(CEntity *damagedBy, eWeaponType weaponType, float damage, CVector pos)
{
	if (!bCanBeDamaged)
		return;
	if (GetStatus() == STATUS_PLAYER && CStats::GetPercentageProgress() >= 100.0f)
		damage *= 0.5f;
	if (GetStatus() != STATUS_PLAYER && bOnlyDamagedByPlayer && damagedBy != FindPlayerPed() &&
		(damagedBy != FindPlayerVehicle() || !FindPlayerVehicle()))
		return;

	if (damage > 10.0f && (damagedBy == FindPlayerPed() || damagedBy == FindPlayerVehicle())) {
		FindPlayerInfo()->m_nHavocLevel += 2;
		FindPlayerInfo()->m_fMediaAttention += 1.0f;
		CStats::PropertyDestroyed += 5 + CGeneral::GetRandomNumber() % 20;
	}

	bool bFrightensDriver = false;
	switch (weaponType) {
	case WEAPONTYPE_UNARMED:
	case WEAPONTYPE_BRASSKNUCKLE:
	case WEAPONTYPE_SCREWDRIVER:
	case WEAPONTYPE_GOLFCLUB:
	case WEAPONTYPE_NIGHTSTICK:
	case WEAPONTYPE_KNIFE:
	case WEAPONTYPE_BASEBALLBAT:
	case WEAPONTYPE_HAMMER:
	case WEAPONTYPE_CLEAVER:
	case WEAPONTYPE_MACHETE:
	case WEAPONTYPE_KATANA:
	case WEAPONTYPE_CHAINSAW:
		if (bMeleeProof)
			return;
		break;
	case WEAPONTYPE_COLT45:
	case WEAPONTYPE_PYTHON:
	case WEAPONTYPE_SHOTGUN:
	case WEAPONTYPE_SPAS12_SHOTGUN:
	case WEAPONTYPE_STUBBY_SHOTGUN:
	case WEAPONTYPE_TEC9:
	case WEAPONTYPE_UZI:
	case WEAPONTYPE_SILENCED_INGRAM:
	case WEAPONTYPE_MP5:
	case WEAPONTYPE_M4:
	case WEAPONTYPE_RUGER:
	case WEAPONTYPE_SNIPERRIFLE:
	case WEAPONTYPE_LASERSCOPE:
	case WEAPONTYPE_M60:
	case WEAPONTYPE_MINIGUN:
	case WEAPONTYPE_HELICANNON:
	case WEAPONTYPE_UZI_DRIVEBY:
		if (bBulletProof)
			return;
		bFrightensDriver = true;
		break;
	case WEAPONTYPE_FLAMETHROWER:
		if (bFireProof)
			return;
		break;
	case WEAPONTYPE_GRENADE:
	case WEAPONTYPE_MOLOTOV:
	case WEAPONTYPE_ROCKET:
	case WEAPONTYPE_ROCKETLAUNCHER:
	case WEAPONTYPE_EXPLOSION:
		if (GetExplosionProof())
			return;
		bFrightensDriver = true;
		break;
	case WEAPONTYPE_RAMMEDBYCAR:
		if (bCollisionProof)
			return;
		break;
	default: break;
	}

	if (bFrightensDriver && GetStatus() == STATUS_PLAYER && m_fHealth < DAMAGE_HEALTH_TO_CATCH_FIRE)
		return;

	// Pop tires
	if (damagedBy && damagedBy->IsPed() && (IsCar() || m_vehType == VEHICLE_TYPE_BIKE)) {
		int32 accuracy = 0;
		switch (weaponType) {
		case WEAPONTYPE_COLT45: accuracy = 10; break;
		case WEAPONTYPE_TEC9:
		case WEAPONTYPE_UZI:
		case WEAPONTYPE_SILENCED_INGRAM:
		case WEAPONTYPE_MP5:
		case WEAPONTYPE_UZI_DRIVEBY: accuracy = 15; break;
		case WEAPONTYPE_SHOTGUN:
		case WEAPONTYPE_STUBBY_SHOTGUN:
		case WEAPONTYPE_M60:
		case WEAPONTYPE_HELICANNON: accuracy = 25; break;
		case WEAPONTYPE_PYTHON: accuracy = 64; break;
		case WEAPONTYPE_M4:
		case WEAPONTYPE_RUGER:
			if (!((CPed *)damagedBy)->IsPlayer())
				accuracy = 15;
			break;
		default: break;
		}

		int32 range = FindPlayerPed() == damagedBy ? 127 : 319;
		if (accuracy != 0 && !bTyresDontBurst && CGeneral::GetRandomNumberInRange(0, range) < accuracy) {
			if (m_vehType == VEHICLE_TYPE_BIKE || m_vehType == VEHICLE_TYPE_BICYCLE)
				BurstTyre(FindTyreNearestPoint(pos.x, pos.y) + CAR_PIECE_WHEEL_LF, false);
			else
				BurstTyre(FindTyreNearestPoint(pos.x, pos.y) + CAR_PIECE_WHEEL_LF, false);
		}
	}

	if (m_fHealth > 0.0f) {
		if (VehicleCreatedBy == RANDOM_VEHICLE && pDriver &&
			(GetStatus() == STATUS_SIMPLE || GetStatus() == STATUS_PHYSICS) &&
			GetAutoPilot()->m_nCarMission == MISSION_CRUISE) {
			if (m_randomSeed < DAMAGE_FLEE_IN_CAR_PROBABILITY_VALUE) {
				CCarCtrl::SwitchVehicleToRealPhysics(this);
				GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
				GetAutoPilot()->m_nCruiseSpeed = GAME_SPEED_TO_CARAI_SPEED * pHandling->Transmission.fMaxCruiseVelocity;
				SetStatus(STATUS_PHYSICS);
			}
		}
		m_nLastWeaponToDamage = weaponType;
		m_pLastDamageEntity = damagedBy;
		// the rockets of the player's own helicopter
		if (weaponType == WEAPONTYPE_ROCKET && damagedBy && FindPlayerPed() && damagedBy == FindPlayerPed() &&
			FindPlayerVehicle() && FindPlayerVehicle() == this && FindPlayerVehicle()->GetModelIndex() == MI_HUNTER)
			return;
		float oldHealth = m_fHealth;
		if (m_fHealth > damage) {
			m_fHealth -= damage;
			OccupantsReactToDamage(damagedBy);
			if (oldHealth >= DAMAGE_HEALTH_TO_CATCH_FIRE && m_fHealth < DAMAGE_HEALTH_TO_CATCH_FIRE) {
				if (IsCar()) {
					CAutomobile *automobile = (CAutomobile *)this;
					automobile->Damage.SetEngineStatus(ENGINE_STATUS_ON_FIRE);
					automobile->m_pSetOnFireEntity = damagedBy;
					if (damagedBy)
						damagedBy->RegisterReference((CEntity **)&automobile->m_pSetOnFireEntity);
				}
			}
		} else {
			m_fHealth = 0.0f;
			if (weaponType == WEAPONTYPE_EXPLOSION || weaponType == WEAPONTYPE_ROCKETLAUNCHER ||
				weaponType == WEAPONTYPE_ROCKET || weaponType == WEAPONTYPE_GRENADE ||
				weaponType == WEAPONTYPE_MOLOTOV || weaponType == WEAPONTYPE_NAVALMINE) {
				// between 1000 and 3047
				m_nBombTimer = 1000 + (CGeneral::GetRandomNumber() & 0x7FF);
				m_pBlowUpEntity = damagedBy;
				if (damagedBy)
					damagedBy->RegisterReference((CEntity **)&m_pBlowUpEntity);
			} else
				BlowUpCar(damagedBy);
		}
	}
}

void
CVehicle::ProcessDelayedExplosion()
{
	if (m_nBombTimer == 0)
		return;

	uint16 prev = m_nBombTimer;
	uint32 tick = CTimer::GetTimeStep() * (1000.0f / 60.0f);
	if (tick >= m_nBombTimer)
		m_nBombTimer = 0;
	else
		m_nBombTimer -= tick;

	if (m_vehType == VEHICLE_TYPE_CAR && ((CAutomobile *)this)->m_bombType == CARBOMB_TIMEDACTIVE &&
		(m_nBombTimer >> 9 << 9) != (prev >> 9 << 9))
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_BOMB_TICK, 0.0f);

	if (m_nBombTimer == 0)
		BlowUpCar(m_pBlowUpEntity);
}

bool
CVehicle::AddPassenger(CPed *passenger)
{
	if (m_vehType == VEHICLE_TYPE_BIKE || m_vehType == VEHICLE_TYPE_BICYCLE)
		ApplyTurnForce(-0.02f * passenger->m_fMass * GetUp(), -0.1f * GetForward());
	else
		ApplyTurnForce(0.0f, 0.0f, -0.2f * passenger->m_fMass, passenger->GetPosition().x - GetPosition().x,
			passenger->GetPosition().y - GetPosition().y, 0.0f);

	for (int i = 0; i < m_nNumMaxPassengers; i++)
		if (GetPassenger(i) == nil) {
			SetPassenger(i, passenger);
			return true;
		}
	return false;
}

bool
CVehicle::AddPassenger(CPed *passenger, uint8 n)
{
	if (bIsBus)
		return AddPassenger(passenger);

	if (m_vehType == VEHICLE_TYPE_BIKE || m_vehType == VEHICLE_TYPE_BICYCLE)
		ApplyTurnForce(-0.02f * passenger->m_fMass * GetUp(), -0.1f * GetForward());
	else
		ApplyTurnForce(0.0f, 0.0f, -0.2f * passenger->m_fMass, passenger->GetPosition().x - GetPosition().x,
			passenger->GetPosition().y - GetPosition().y, 0.0f);

	if (n < m_nNumMaxPassengers && GetPassenger(n) == nil) {
		SetPassenger(n, passenger);
		return true;
	}
	return false;
}

// name ours
static inline int32
GetPassengerDoorNode(int32 n)
{
	switch (n) {
	case 0: return CAR_DOOR_RF;
	case 1: return CAR_DOOR_LR;
	case 2: return CAR_DOOR_RR;
	}
	return -1;
}

void
CVehicle::RemovePassenger(CPed *p)
{
	if (m_vehType == VEHICLE_TYPE_TRAIN) {
		for (int i = 0; i < 8; i++)
			if (GetPassenger(i) == p) {
				if (p->InVehicle())
					p->SetPedState(PED_IDLE);
				SetPassenger(i, nil);
				return;
			}
	} else {
		for (int i = 0; i < m_nNumMaxPassengers; i++)
			if (GetPassenger(i) == p) {
				if (p->InVehicle())
					p->SetPedState(PED_IDLE);
				int32 node = GetPassengerDoorNode(i);
				if (node != -1) {
					CVehicleDoorInfo info(this, node);
					uint8 flag = info.m_flag;
					m_nGettingInFlags &= ~flag;
					m_nGettingOutFlags &= ~flag;
				}
				SetPassenger(i, nil);
				return;
			}
	}
}

void
CVehicle::SetDriver(CPed *driver)
{
	bPlayerIsEntering = false;
	bCraneMessageDone = false;
	SetDriverPointer(driver);
	if (driver == nil)
		return;

	if (bFreebies && driver == FindPlayerPed()) {
		bFreebies = false;
		switch (m_modelIndex) {
		case MI_POLICE:
			CStreaming::RequestModel(MI_SHOTGUN, STREAMFLAGS_DONT_REMOVE, "VehWeapon");
			bFreebies = true;
			break;
		case MI_TAXI:
		case MI_CABBIE:
		case MI_BORGNINE: FindPlayerInfo()->m_nMoney += 12; break;
		case MI_AMBULAN:
			FindPlayerPed()->m_fHealth =
				(uint8)MinF(FindPlayerPed()->m_fHealth + 20.0f, CWorld::Players[0].m_nMaxHealth);
			break;
		case MI_ENFORCER: driver->m_fArmour = (uint8)MaxF(driver->m_fArmour, CWorld::Players[0].m_nMaxArmour); break;
		case MI_CADDY_VC:
			if (!driver->IsPlayer() || ((CPlayerPed *)driver)->DoesPlayerWantNewWeapon(WEAPONTYPE_GOLFCLUB, true))
				CStreaming::RequestModel(MI_GOLFCLUB, STREAMFLAGS_DONT_REMOVE, "VehWeapon");
			break;
		}
	}

	if (m_vehType == VEHICLE_TYPE_BIKE || m_vehType == VEHICLE_TYPE_BICYCLE)
		ApplyMoveForce(-0.02f * driver->m_fMass * GetUp());
	else
		ApplyTurnForce(0.0f, 0.0f, -0.02f * driver->m_fMass, driver->GetPosition().x - GetPosition().x,
			driver->GetPosition().y - GetPosition().y, 0.0f);
}

void
CVehicle::RemoveDriver()
{
	m_nNetDriver = -1;
	SetStatus(STATUS_ABANDONED);
	CPed *driver = pDriver;
	if (driver == FindPlayerPed()) {
		if (GetModelIndex() == MI_POLICE && CStreaming::HasModelLoaded(MI_SHOTGUN)) {
			if (bFreebies) {
				if (((CPlayerPed *)pDriver)->DoesPlayerWantNewWeapon(WEAPONTYPE_SHOTGUN, true))
					pDriver->GiveWeapon(WEAPONTYPE_SHOTGUN, 5, true);
				else
					pDriver->GrantAmmo(WEAPONTYPE_SHOTGUN, 5);
				bFreebies = false;
			}
			CStreaming::SetModelIsDeletable(MI_SHOTGUN);
		} else if (m_modelIndex == MI_CADDY_VC && CStreaming::HasModelLoaded(MI_GOLFCLUB)) {
			if (((CPlayerPed *)pDriver)->DoesPlayerWantNewWeapon(WEAPONTYPE_GOLFCLUB, true))
				pDriver->GiveWeapon(WEAPONTYPE_GOLFCLUB, 1, true);
			CStreaming::SetModelIsDeletable(MI_GOLFCLUB);
		}
	}
	if (pDriver->InVehicle())
		pDriver->SetPedState(PED_IDLE);
	CVehicleDoorInfo info(this, CAR_DOOR_LF);
	uint8 flag = info.m_flag;
	m_nGettingInFlags &= ~flag;
	m_nGettingOutFlags &= ~flag;
	SetDriverPointer(nil);
}

CPed *
CVehicle::SetUpDriver()
{
	if (pDriver)
		return pDriver;
	if (VehicleCreatedBy != RANDOM_VEHICLE)
		return nil;

	CPed *ped = CPopulation::AddPedInCar(this, true);
	ped->SetMyVehicle(this);
	ped->SetInVehicle(true);
	ped->SetPedState(PED_DRIVING);
	ped->AddInCarAnims(this, true);
	SetDriverPointer(ped);
	if (bIsBus)
		pDriver->bRenderPedInCar = false;
	return pDriver;
}

CPed *
CVehicle::SetupPassenger(int32 n)
{
	if (GetPassenger(n))
		return GetPassenger(n);

	bool isTaxi = ::IsTaxi(GetModelIndex());
	bool isLimo = IsLimo(GetModelIndex());
	if ((isTaxi || isLimo) && n == 0)
		SetPassenger(0, nil);
	else {
		CPed *ped = CPopulation::AddPedInCar(this, false);
		int16 model = ped->GetModelIndex();
		SetPassenger(n, ped);
		ped->SetMyVehicle(this);
		ped->SetInVehicle(true);
		ped->SetPedState(PED_DRIVING);
		ped->AddInCarAnims(this, false);
		if (ped->GetPedType() == PEDTYPE_CIVMALE || ped->GetPedType() == PEDTYPE_CIVFEMALE) {
			// no two passengers of the same model
			if (pDriver && pDriver->GetModelIndex() == model) {
				SetPassenger(n, nil);
				CPopulation::RemovePed(ped);
			} else
				for (int i = 0; i < n; i++) {
					CPed *other = GetPassenger(i);
					if (other && GetPassenger(n) &&
						(other->GetPedType() == PEDTYPE_CIVMALE || other->GetPedType() == PEDTYPE_CIVFEMALE) &&
						other->GetModelIndex() == model) {
						SetPassenger(n, nil);
						CPopulation::RemovePed(ped);
					}
				}
		}
	}

	if (bIsBus && GetPassenger(n))
		GetPassenger(n)->bRenderPedInCar = false;
	return GetPassenger(n);
}

bool
CVehicle::IsPassenger(CPed *ped)
{
	if (ped == nil)
		return false;
	for (int i = 0; i < m_nNumMaxPassengers; i++)
		if (GetPassenger(i) == ped)
			return true;
	return false;
}

bool
CVehicle::IsPassenger(int32 model)
{
	for (int i = 0; i < m_nNumMaxPassengers; i++)
		if (GetPassenger(i) && GetPassenger(i)->GetModelIndex() == model)
			return true;
	return false;
}

bool
CVehicle::IsDriver(CPed *ped)
{
	if (ped == nil)
		return false;
	return ped == pDriver;
}

bool
CVehicle::IsDriver(int32 model)
{
	if (pDriver && pDriver->GetModelIndex() == model)
		return true;
	return false;
}

void
CVehicle::KillPedsInVehicle(CEntity *culprit)
{
	if (pDriver) {
		CDarkel::RegisterKillByPlayer(pDriver, WEAPONTYPE_EXPLOSION, false);
		CPed *driver = pDriver;
		if (driver) {
			if (driver->GetPedState() == PED_DRIVING) {
				if (!driver->IsPlayer())
					driver->FlagToDestroyWhenNextProcessed();
				else {
					driver->RemoveFromVehicle(PED_DIE);
					driver->bIsHidden = true;
				}
				driver->SetDead();
			} else
				driver->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);
		}
	}
	for (int i = 0; i < m_nNumMaxPassengers; i++)
		if (GetPassenger(i)) {
			CDarkel::RegisterKillByPlayer(GetPassenger(i), WEAPONTYPE_EXPLOSION, false);
			CPed *passenger = GetPassenger(i);
			if (passenger) {
				if (!passenger->IsPlayer())
					passenger->FlagToDestroyWhenNextProcessed();
				else {
					passenger->RemoveFromVehicle(PED_DIE);
					passenger->bIsHidden = true;
					((CPlayerPed *)passenger)->ClearWeaponTarget();
				}
				passenger->SetDead();
			}
		}
}

bool
CVehicle::AreThereAnyPassengers()
{
	for (int i = 0; i < m_nNumMaxPassengers; i++)
		if (GetPassenger(i))
			return true;
	return false;
}

bool
CVehicle::UsesSiren()
{
	switch (m_modelIndex) {
	case MI_FIRETRUCK:
	case MI_AMBULAN:
	case MI_FBICAR:
	case MI_MRWHOOP:
	case MI_POLICE:
	case MI_ENFORCER:
	case MI_PREDATOR:
	case MI_ELECTRAP:
	case MI_VICECHEE:
	case MI_FBIRANCH:
	case MI_SIREN_992:
	case MI_SIREN_935:
	case MI_SIREN_934: return true;
	}
	return false;
}

bool
CVehicle::PedsShouldScreamOnDisembarking()
{
	switch (GetModelIndex()) {
	case MI_AMBULAN:
	case MI_TAXI:
	case MI_CABBIE: return false;
	}
	return true;
}

bool
CVehicle::IsUpsideDown()
{
	CVector up = GetUp();
	if (up.z <= -0.9f)
		return true;
	return false;
}

bool
CVehicle::IsOnItsSide()
{
	CVector right = GetRight();
	if (right.z >= 0.8f || right.z <= -0.8f)
		return true;
	return false;
}

bool
CVehicle::CanPedOpenLocks(const CPed *ped)
{
	if (m_nDoorLock == CARLOCK_LOCKED || m_nDoorLock == CARLOCK_LOCKED_INITIALLY ||
		m_nDoorLock == CARLOCK_LOCKED_PLAYER_INSIDE || m_nDoorLock == CARLOCK_LOCKED_BUT_CAN_BE_DAMAGED)
		return false;
	if (ped->IsPlayer() && m_nDoorLock == CARLOCK_LOCKOUT_PLAYER_ONLY)
		return false;
	return true;
}

bool
CVehicle::CanDoorsBeDamaged()
{
	if (m_nDoorLock == CARLOCK_NOT_USED || m_nDoorLock == CARLOCK_UNLOCKED ||
		m_nDoorLock == CARLOCK_LOCKED_BUT_CAN_BE_DAMAGED)
		return true;
	return false;
}

bool
CVehicle::CanPedEnterCar()
{
	CVector up = GetUp();
	// can't enter when car is on side
	if (m_vehType != VEHICLE_TYPE_BIKE && m_vehType != VEHICLE_TYPE_BICYCLE && m_vehType != VEHICLE_TYPE_JETSKI &&
		up.z <= 0.1f && up.z >= -0.1f)
		return false;
	// also when car is moving too fast
	if (m_vecMoveSpeed.MagnitudeSqr() > SQR(0.2f))
		return false;
	if (m_vecTurnSpeed.MagnitudeSqr() > SQR(0.2f))
		return false;
	return true;
}

bool
CVehicle::CanPedExitCar(bool jumpExit)
{
	CVector up = GetUp();
	if ((IsRealHeli() || IsRealPlane()) && GetHeightAboveGroundOrWater() > 2.0f)
		return false;
	if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_flags &
		CVehicleModelInfo::VEHICLE_FLAG_HOVERCRAFT) {
		if (m_vecMoveSpeed.MagnitudeSqr() < 0.01f)
			return true;
		return false;
	}
	if (m_vehType == VEHICLE_TYPE_BOAT)
		return true;
	if (up.z <= 0.1f && up.z >= -0.1f) {
		// on its side
		if (m_vecMoveSpeed.MagnitudeSqr() < 0.005f && Abs(m_vecTurnSpeed.x) < 0.03f && Abs(m_vecTurnSpeed.y) < 0.03f &&
			Abs(m_vecTurnSpeed.z) < 0.03f)
			return true;
		return false;
	}
	// can't exit when car is moving too fast
	if (m_vecMoveSpeed.MagnitudeSqr() > 0.005f && !jumpExit)
		return false;
	// if car is slow enough, check turn speed
	if (Abs(m_vecTurnSpeed.x) > 0.03f || Abs(m_vecTurnSpeed.y) > 0.03f || Abs(m_vecTurnSpeed.z) > 0.03f)
		return false;
	return true;
}

bool
CVehicle::CanPedJumpOffBike()
{
	if (pPassengers[0])
		return false;
	if (m_vecMoveSpeed.MagnitudeSqr() < 0.07f)
		return false;
	return true;
}

bool
CVehicle::CanPedJumpOutCar()
{
	if (GetUp().z < 0.3f)
		return false;
	if (GetHeightAboveGroundOrWater() > 15.0f)
		return false;
	if (bIsDrowning)
		return true;
	float speed = m_vecMoveSpeed.MagnitudeSqr();
	if (speed < 0.1f || speed > 0.5f)
		return false;
	return true;
}

void
CVehicle::ProcessCarAlarm()
{
	if (m_nAlarmState == 0 || m_nAlarmState == 0xFFFF)
		return;

	if (m_nAlarmState < (uint32)(CTimer::GetTimeStep() * 20.0f)) {
		m_nAlarmState = 0;
		m_nCarHornTimer = 0;
	} else
		m_nAlarmState -= (uint32)(CTimer::GetTimeStep() * 20.0f);
}

void
DestroyVehicleAndDriverAndPassengers(CVehicle *vehicle)
{
	if (vehicle->pDriver) {
		CDarkel::RegisterKillByPlayer(vehicle->pDriver, WEAPONTYPE_UNIDENTIFIED, false);
		vehicle->pDriver->FlagToDestroyWhenNextProcessed();
	}
	for (int i = 0; i < vehicle->m_nNumMaxPassengers; i++)
		if (vehicle->GetPassenger(i)) {
			CDarkel::RegisterKillByPlayer(vehicle->GetPassenger(i), WEAPONTYPE_UNIDENTIFIED, false);
			vehicle->GetPassenger(i)->FlagToDestroyWhenNextProcessed();
		}
	CWorld::Remove(vehicle);
	delete vehicle;
}

bool
IsVehiclePointerValid(CVehicle *vehicle)
{
	if (!IsVehiclePointerValid_NotInWorld(vehicle))
		return false;
	return vehicle->m_vehType == VEHICLE_TYPE_PLANE || vehicle->m_entryInfoList.first;
}

bool
IsVehiclePointerValid_NotInWorld(CVehicle *vehicle)
{
	if (vehicle == nil)
		return false;
	return (uint32)CPools::GetVehiclePool()->GetJustIndex_NoFreeAssert(vehicle) < 41;
}

bool
CVehicle::IsVehicleNormal()
{
	return pDriver && GetNumPassengers() == 0 && GetStatus() != STATUS_WRECKED &&
		((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_vehicleClass != -1;
}

void
CVehicle::ChangeLawEnforcerState(uint8 enable)
{
	if (enable) {
		if (!bIsLawEnforcer) {
			bIsLawEnforcer = true;
			CCarCtrl::NumLawEnforcerCars++;
		}
	} else {
		if (bIsLawEnforcer) {
			bIsLawEnforcer = false;
			CCarCtrl::NumLawEnforcerCars--;
		}
	}
}

bool
CVehicle::IsLawEnforcementVehicle()
{
	switch (GetModelIndex()) {
	case MI_FBICAR:
	case MI_POLICE:
	case MI_ENFORCER:
	case MI_RHINO:
	case MI_BARRACKS:
	case MI_PREDATOR:
	case MI_VICECHEE:
	case MI_ELECTRAP:
	case MI_FBIRANCH: return true;
	}
	return false;
}

bool
CVehicle::ShufflePassengersToMakeSpace()
{
	bool moved = false;
	if (GetNumPassengers() < m_nNumMaxPassengers) {
		if (GetPassenger(1) && !(m_nGettingInFlags & CAR_DOOR_FLAG_LR) && !(m_nGettingOutFlags & CAR_DOOR_FLAG_LR) &&
			IsRoomForPedToLeaveCar(CAR_DOOR_LR, nil)) {
			if (GetPassenger(2) == nil && !(m_nGettingInFlags & CAR_DOOR_FLAG_RR)) {
				SetPassenger(2, GetPassenger(1));
				SetPassenger(1, nil);
				GetPassenger(2)->m_vehDoor = CAR_DOOR_RR;
				moved = true;
			} else if (GetPassenger(0) == nil && !GetPassenger(1)->bOnlySitsInRear &&
				!(m_nGettingInFlags & CAR_DOOR_FLAG_RF)) {
				SetPassenger(0, GetPassenger(1));
				SetPassenger(1, nil);
				GetPassenger(0)->m_vehDoor = CAR_DOOR_RF;
				moved = true;
			}
		} else if (GetPassenger(2) && !(m_nGettingInFlags & CAR_DOOR_FLAG_RR) &&
			!(m_nGettingOutFlags & CAR_DOOR_FLAG_RR) && IsRoomForPedToLeaveCar(CAR_DOOR_RR, nil)) {
			if (GetPassenger(1) == nil && !(m_nGettingInFlags & CAR_DOOR_FLAG_LR)) {
				SetPassenger(1, GetPassenger(2));
				SetPassenger(2, nil);
				GetPassenger(1)->m_vehDoor = CAR_DOOR_LR;
				moved = true;
			} else if (GetPassenger(0) == nil && !GetPassenger(2)->bOnlySitsInRear &&
				!(m_nGettingInFlags & CAR_DOOR_FLAG_RF)) {
				SetPassenger(0, GetPassenger(2));
				SetPassenger(2, nil);
				GetPassenger(0)->m_vehDoor = CAR_DOOR_RF;
				moved = true;
			}
		} else if (GetPassenger(0) && !GetPassenger(0)->bOnlySitsInFront && !(m_nGettingInFlags & CAR_DOOR_FLAG_RF) &&
			!(m_nGettingOutFlags & CAR_DOOR_FLAG_RF) && IsRoomForPedToLeaveCar(CAR_DOOR_RF, nil)) {
			if (GetPassenger(1) == nil && !(m_nGettingInFlags & CAR_DOOR_FLAG_LR)) {
				SetPassenger(1, GetPassenger(0));
				SetPassenger(0, nil);
				GetPassenger(1)->m_vehDoor = CAR_DOOR_LR;
				moved = true;
			} else if (GetPassenger(2) == nil && !(m_nGettingInFlags & CAR_DOOR_FLAG_RR)) {
				SetPassenger(2, GetPassenger(0));
				SetPassenger(0, nil);
				GetPassenger(2)->m_vehDoor = CAR_DOOR_RR;
				moved = true;
			}
		}
	}
	return moved;
}

void
CVehicle::ExtinguishCarFire()
{
	m_fHealth = MaxF(301.0f, m_fHealth);
	if (m_pCarFire)
		m_pCarFire->Extinguish();
	if (IsCar()) {
		CAutomobile *car = (CAutomobile *)this;
		if (car->Damage.GetEngineStatus() >= ENGINE_STATUS_ON_FIRE)
			car->Damage.SetEngineStatus(ENGINE_STATUS_ON_FIRE - 10);
		car->m_fFireBlowUpTimer = 0.0f;
	}
}

bool
CVehicle::CarHasRoof()
{
	if (pHandling->ModelFlags & HANDLING_HAS_NO_ROOF) {
		if (m_aExtras[0] == 0 || m_aExtras[1] == 0)
			return true;
		return false;
	}
	return true;
}

float fRCPlaneMaxFormLift = 0.5f;  // 0x48A1A8, name ours

static CColModel rotorColModel;
static CColSphere rotorColSphere;
float ROTOR_SEMI_THICKNESS = 0.05f;
float ROTOR_TURN_SPEED = 0.2f;
float ROTOR_DISGUARD_MULT = 0.3f;
float ROTOR_COL_ELASTICITY = 1.0f;
float ROTOR_COL_TURNMULT = -0.001f;
float ROTOR_DEFAULT_DAMAGE = 100.0f;

float
CVehicle::GetHeightAboveCeiling(float height, eFlightModel flightModel)
{
	if (flightModel == FLIGHT_MODEL_RCPLANE || flightModel == FLIGHT_MODEL_RCHELI) {
		if (height < 70.0f)
			return -1.0f;
		if (height < 80.0f)
			return height - 70.0f;
		if (height < 70.0f)
			return -1.0f;
		return height + 70.0f;
	}
	if (height < 80.0f)
		return -1.0f;
	return height - 80.0f;
}

void
CVehicle::FlyingControl(
	eFlightModel flightModel, float yawInput, float pitchInput, float rollInput, float throttleInput)
{
	float fUpSpeed;
	if (pFlyingHandling == nil || CTimer::GetTimeStep() <= 0.0f)
		return;

	CPad *pad = nil;
	if (GetStatus() == STATUS_PLAYER && pDriver && pDriver->IsPlayer())
		pad = CPad::GetPad(0);

	//! GUESS: name ours, nothing sets it: the code behind it is not in the binary, but it was still there when the
	//! common expressions were moved
	bool bNoControl = false;

	// the speed through the air
	CVector moveSpeed(0.0f, 0.0f, 0.0f);
	if (VehicleCreatedBy != MISSION_VEHICLE)
		moveSpeed -= pFlyingHandling->fWindMult * CWeather::WindVector;
	moveSpeed += GetMoveSpeed();

	CVector centreOfMass = Multiply3x3(GetMatrix(), m_vecCentreOfMass);

	switch (flightModel) {
	case FLIGHT_MODEL_DODO: {
		// Move left/right
		float slip = -DotProduct(moveSpeed, GetRight()) / moveSpeed.Magnitude();
		CVector tail = GetMatrix().GetForward();
		float magic = DotProduct(moveSpeed, tail);
		magic = magic * (moveSpeed.MagnitudeSqr() * magic);
		tail *= -4.0f;
		CVector force = GetRight();
		force *= (m_fSteerAngle * 0.001f + slip * 0.003f) * magic * m_fTurnMass * CTimer::GetTimeStep();
		ApplyTurnForce(force, tail);

		force = GetRight();
		force *= slip * 0.2f * magic * m_fMass * CTimer::GetTimeStep();
		ApplyMoveForce(force);
		ApplyTurnForce(force, 2.0f * GetMatrix().GetUp());

		// Move up/down
		slip = -DotProduct(moveSpeed, GetMatrix().GetUp()) / moveSpeed.Magnitude();
		float steer = 0.0f;
		if (pad)
			steer = pad->GetSteeringUpDown() / -128.0f;
		float turnImpulse = (steer * 0.001f + slip * 0.002f) * magic * m_fTurnMass * CTimer::GetTimeStep();
		force = GetMatrix().GetUp();
		force *= turnImpulse;
		ApplyTurnForce(force, tail);

		magic = (slip * 3.5f + 0.5f) * 0.05f * magic * m_fMass * CTimer::GetTimeStep();
		if ((GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PLAYER_REMOTE) &&
			CTimer::GetTimeStep() * GRAVITY * m_fMass < magic &&
			GetHeightAboveCeiling(GetPosition().z, flightModel) > 0.0f)
			magic = CTimer::GetTimeStep() * (0.9f * GRAVITY) * m_fMass;
		force = magic * GetMatrix().GetUp();
		tail = 2.0f * GetMatrix().GetUp() + centreOfMass;
		ApplyMoveForce(force);
		ApplyTurnForce(force, tail);

		m_vecTurnSpeed.y *= Pow(0.9f, CTimer::GetTimeStep());
		break;
	}

	case FLIGHT_MODEL_RCPLANE:
	case FLIGHT_MODEL_SEAPLANE:
	case FLIGHT_MODEL_PLANE_UNUSED:
	case FLIGHT_MODEL_PLANE: {
		if (yawInput == -9999.99f) {
			yawInput = 0.0f;
			if (pad)
				yawInput = pad->GetSteeringLeftRight() / 128.0f;
		}
		if (bNoControl &&
			!(((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_flags &
				CVehicleModelInfo::VEHICLE_FLAG_HOVERCRAFT))
			pitchInput = 0.0f;
		if (pitchInput == -9999.99f) {
			pitchInput = 0.0f;
			if (pad &&
				!(((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_flags &
					CVehicleModelInfo::VEHICLE_FLAG_HOVERCRAFT))
				pitchInput = pad->GetSteeringUpDown() / 128.0f;
		}

		float fSteerAngle = Atan2(pitchInput, yawInput);
		float fSteerMult = 1.0f;
		if (fSteerAngle > -PI / 4.0f && fSteerAngle <= PI / 4.0f)
			fSteerMult = 1.0f / Cos(fSteerAngle);
		else if (fSteerAngle > PI / 4.0f && fSteerAngle <= PI * 3.0f / 4.0f)
			fSteerMult = 1.0f / Cos(fSteerAngle - HALFPI);
		else if (fSteerAngle > PI * 3.0f / 4.0f)
			fSteerMult = 1.0f / Cos(fSteerAngle - PI);
		else if (fSteerAngle <= -PI * 3.0f / 4.0f)
			fSteerMult = 1.0f / Cos(fSteerAngle + PI);
		else if (fSteerAngle > -PI * 3.0f / 4.0f && fSteerAngle < -PI / 4.0f)
			fSteerMult = 1.0f / Cos(fSteerAngle + HALFPI);

		yawInput *= fSteerMult;
		pitchInput *= -fSteerMult;

		// thrust
		CVector fwd = GetMatrix().GetForward();
		CVector vecTail = CModelInfo::GetModelInfo(GetModelIndex())->GetColModel()->boundingBox.min.y * fwd;
		float fForwSpeed = DotProduct(moveSpeed, fwd);
		float fForwSpeedSq = SQR(fForwSpeed);

		if (flightModel == FLIGHT_MODEL_RCPLANE)
			ApplyMoveForce(GRAVITY * (0.5f * CVector(0.0f, 0.0f, 1.0f)) * m_fMass * CTimer::GetTimeStep());

		if (throttleInput == -9999.99f) {
			throttleInput = 0.0f;
			if (pad)
				throttleInput = (pad->GetAccelerate() - pad->GetBrake()) / 255.0f;
		}

		bool bInTheAir = false;
		if (m_vehClassType != 0 ||
			!(((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_flags &
				CVehicleModelInfo::VEHICLE_FLAG_HOVERCRAFT) &&
				((CAutomobile *)this)->m_aSuspensionSpringRatio[0] == 1.0f &&
				((CAutomobile *)this)->m_aSuspensionSpringRatio[1] == 1.0f &&
				((CAutomobile *)this)->m_aSuspensionSpringRatio[2] == 1.0f &&
				((CAutomobile *)this)->m_aSuspensionSpringRatio[3] == 1.0f &&
				(CEntity::GetModelIndex() != MI_SKIMMER || !bIsInWater || fForwSpeed > 0.2f))
			bInTheAir = true;

		if (bInTheAir || throttleInput > 0.0f) {
			if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_flags &
				CVehicleModelInfo::VEHICLE_FLAG_HOVERCRAFT) {
				if (bIsInWater)
					throttleInput = pFlyingHandling->fThrust * throttleInput * 2.0f;
				else
					throttleInput *= pFlyingHandling->fThrust;
			} else
				throttleInput = pFlyingHandling->fThrust * 0.5f * (throttleInput + 1.0f);
			if (fForwSpeed > 0.0f && pFlyingHandling->fThrustFallOff < 1.0f) {
				if (pFlyingHandling->fThrustFallOff >= 0.0f)
					throttleInput *= Max(0.0f,
						1.0f -
							0.65f * (fForwSpeed - pFlyingHandling->fThrustFallOff) *
								(fForwSpeed - pFlyingHandling->fThrustFallOff));
				else
					throttleInput *= Max(0.0f,
						1.0f -
							3.0f * (fForwSpeed + pFlyingHandling->fThrustFallOff) *
								(fForwSpeed + pFlyingHandling->fThrustFallOff));
			}
		} else if (throttleInput < 0.0f && DotProduct(GetMatrix().GetForward(), GetMoveSpeed()) < 0.02f)
			throttleInput = pFlyingHandling->fThrust * MinF(throttleInput - fForwSpeed * (0.97f * 8.0f), 0.0f);
		else
			throttleInput = 0.0f;
		if (flightModel == FLIGHT_MODEL_PLANE_UNUSED)
			throttleInput *= 0.3f;
		else if (flightModel == FLIGHT_MODEL_PLANE)
			throttleInput *= 0.1f;

		CVector thrustDir = GetMatrix().GetForward();
		if (GetModelIndex() == MI_HARRIER) {
			float fNozzleAngle = ((CAutomobile *)this)->m_hydraulicState * HALFPI / HARRIER_NOZZLE_ROTATE_LIMIT;
			thrustDir = Cos(fNozzleAngle) * GetMatrix().GetForward() + Sin(fNozzleAngle) * GetMatrix().GetUp();
		}
		ApplyMoveForce(GRAVITY * thrustDir * throttleInput * m_fMass * CTimer::GetTimeStep());

		// left/right
		float fSideSpeed = -DotProduct(moveSpeed, GetRight());
		CVector force = GetRight();
		force *= pFlyingHandling->fSideSlip * fSideSpeed * Abs(fSideSpeed);
		ApplyMoveForce(m_fMass * force * CTimer::GetTimeStep());

		force = GetRight();
		fSideSpeed = -DotProduct(GetSpeed(vecTail), GetRight());
		if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_flags &
			CVehicleModelInfo::VEHICLE_FLAG_HOVERCRAFT) {
			float fSteerSpeed = MaxF(throttleInput, fForwSpeed);
			if (fForwSpeed <= 0.0f)
				fSteerSpeed = MinF(throttleInput, fForwSpeed);
			force *= (pFlyingHandling->fYaw * yawInput * fSteerSpeed +
						 pFlyingHandling->fYawStab * fSideSpeed * Abs(fSideSpeed)) *
				m_fTurnMass * CTimer::GetTimeStep();
		} else
			force *= (pFlyingHandling->fYaw * yawInput * fForwSpeed +
						 pFlyingHandling->fYawStab * fSideSpeed * Abs(fSideSpeed)) *
				m_fTurnMass * CTimer::GetTimeStep();
		ApplyTurnForce(force, vecTail + centreOfMass);

		force = GetRight();
		if (rollInput == -9999.99f)
			force *= pFlyingHandling->fRoll * yawInput * fForwSpeed * m_fTurnMass * CTimer::GetTimeStep();
		else
			force *= pFlyingHandling->fRoll * rollInput * fForwSpeed * m_fTurnMass * CTimer::GetTimeStep();
		ApplyTurnForce(force, GetMatrix().GetUp() + centreOfMass);

		force = CrossProduct(GetMatrix().GetForward(), CVector(0.0f, 0.0f, 1.0f));
		float fStabilise = 1.0f;
		if (GetMatrix().GetUp().z > 0.0f) {
			if (GetRight().z > 0.0f)
				fStabilise = -1.0f;
		} else {
			force.x = -force.x;
			force.y = -force.y;
			force.z = -force.z;
			if (GetRight().z > 0.0f)
				fStabilise = -1.0f;
		}
		fStabilise *= (1.0f - DotProduct(GetRight(), force));
		fStabilise *= (1.0f - Abs(GetMatrix().GetForward().z));
		if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_flags &
			CVehicleModelInfo::VEHICLE_FLAG_HOVERCRAFT)
			fStabilise *= 10.0f;
		ApplyTurnForce(
			pFlyingHandling->fRollStab * fStabilise * m_fTurnMass * 0.5f * CTimer::GetTimeStep() * GetRight(),
			GetMatrix().GetUp() + centreOfMass);

		// up/down
		force = GetMatrix().GetUp();
		float fLift = -1.0f * DotProduct(GetSpeed(vecTail), GetMatrix().GetUp());
		force *=
			(pFlyingHandling->fPitch * pitchInput * fForwSpeed + pFlyingHandling->fPitchStab * fLift * Abs(fLift)) *
			m_fTurnMass * CTimer::GetTimeStep();
		ApplyTurnForce(force, vecTail + centreOfMass);

		fLift = DotProduct(moveSpeed, GetMatrix().GetUp()) / MaxF(moveSpeed.Magnitude(), 0.01f);
		fLift = -Asin(MaxF(MinF(fLift, 1.0f), -1.0f));
		if (m_vehType == VEHICLE_TYPE_PLANE && fLift > DEGTORAD(20.0f)) // stalls
			((CAirplane *)this)->m_nStallTime += (uint32)(20.0f * CTimer::GetTimeStep());
		float fFormLift = pFlyingHandling->fFormLift;
		if (flightModel == FLIGHT_MODEL_RCPLANE) {
			float fMaxLift = fRCPlaneMaxFormLift * GRAVITY;
			if (fMaxLift < fFormLift * fForwSpeedSq)
				fFormLift = fMaxLift / fForwSpeedSq;
		} else if (m_vehType == VEHICLE_TYPE_PLANE && ((CAirplane *)this)->m_fLandingGearStatus < 1.0f)
			fFormLift *= pFlyingHandling->fGearDownL;
		float fLiftImpulse =
			(fFormLift + pFlyingHandling->fAttackLift * fLift) * fForwSpeedSq * m_fMass * CTimer::GetTimeStep();
		if (CTimer::GetTimeStep() * GRAVITY * m_fMass < fLiftImpulse &&
			GetHeightAboveCeiling(GetPosition().z, flightModel) > 0.0f)
			fLiftImpulse = MaxF(1.0f - GetHeightAboveCeiling(GetPosition().z, flightModel) * 0.02f, 0.0f) * GRAVITY *
				CTimer::GetTimeStep() * m_fMass;
		force = fLiftImpulse * GetMatrix().GetUp();
		ApplyMoveForce(force);
		break;
	}

	case FLIGHT_MODEL_RCHELI:
	case FLIGHT_MODEL_HELI:
	case FLIGHT_MODEL_AUTOGYRO: {
		float fMoveRes = Pow(pFlyingHandling->fMoveRes, CTimer::GetTimeStep());
		CVector newSpeed = GetMoveSpeed();
		newSpeed *= fMoveRes;
		SetMoveSpeed(newSpeed);

		if (flightModel == FLIGHT_MODEL_AUTOGYRO) {
			// the propeller
			float fThrust = DotProduct(moveSpeed, GetMatrix().GetForward());
			if (throttleInput == -9999.99f) {
				throttleInput = 0.0f;
				if (pad)
					throttleInput = (pad->GetAccelerate() - pad->GetBrake()) / 255.0f;
			}
			if (fThrust > 0.0f || throttleInput > 0.0f)
				fThrust = pFlyingHandling->fThrust * (throttleInput - pFlyingHandling->fThrustFallOff * fThrust);
			else
				fThrust = pFlyingHandling->fThrust *
					MinF(throttleInput - pFlyingHandling->fThrustFallOff * 8.0f * fThrust, 0.0f);
			ApplyMoveForce(fThrust * GetMatrix().GetForward() * m_fMass * CTimer::GetTimeStep());

			// the rotor turns in the wind
			CVector rotorUp = GetMatrix().GetUp() - 0.25f * GetMatrix().GetForward();
			rotorUp.Normalise();
			fUpSpeed = DotProduct(moveSpeed, rotorUp);
			float fRotorSpeed = 0.22f;
			if (m_vehClassType == 0) {
				CAutomobile *car = (CAutomobile *)this;
				fUpSpeed = MinF(MaxF(fUpSpeed, -0.25f), 0.0f);
				car->m_aWheelSpeed[1] -= fUpSpeed * 0.006f * CTimer::GetTimeStep();
				car->m_aWheelSpeed[1] *= Pow(0.997f, CTimer::GetTimeStep());
				if (car->m_aWheelSpeed[1] > 0.4f)
					car->m_aWheelSpeed[1] = 0.4f;
				else if (car->m_aWheelSpeed[1] < 0.08f)
					car->m_aWheelSpeed[1] = 0.08f;
				fRotorSpeed = car->m_aWheelSpeed[1];
			}
			if (bNoControl)
				rotorUp = GetMatrix().GetUp();
			fRotorSpeed *= 4.5f;
			fRotorSpeed -= 0.75f * fUpSpeed;
			ApplyMoveForce(GRAVITY * rotorUp * fRotorSpeed * m_fMass * CTimer::GetTimeStep());
		} else {
			CVector up = GetMatrix().GetUp();
			if (bHeliMinimumTilt) {
				up.x = Sin(4.0f * Asin(up.x));
				up.y = Sin(4.0f * Asin(up.y));
				up.z = Cos(4.0f * Acos(up.z));
			} else if (GetModelIndex() == MI_HARRIER) {
				float fNozzleAngle = ((CAutomobile *)this)->m_hydraulicState * HALFPI / HARRIER_NOZZLE_ROTATE_LIMIT;
				up = Cos(fNozzleAngle) * GetMatrix().GetForward() + Sin(fNozzleAngle) * GetMatrix().GetUp();
			}

			fUpSpeed = DotProduct(moveSpeed, up);
			if (fUpSpeed > 0.0f)
				fUpSpeed *= 2.0f;
			if (throttleInput == -9999.99f) {
				throttleInput = 0.0f;
				if (pad) {
					throttleInput = (pad->GetAccelerate() - pad->GetBrake()) / 255.0f;
					if (Abs((float)pad->GetCarGunUpDown()) > 1.0f)
						throttleInput = pad->GetCarGunUpDown() / 128.0f;
				}
			}
			float fThrust = pFlyingHandling->fThrust * throttleInput + 0.45f;
			ApplyMoveForce(
				GRAVITY * ((0.5f - GetMoveSpeed().z) * CVector(0.0f, 0.0f, 1.0f)) * m_fMass * CTimer::GetTimeStep());
			fThrust -= pFlyingHandling->fThrustFallOff * fUpSpeed;
			if (GetHeightAboveCeiling(GetPosition().z, flightModel) > 0.0f)
				fThrust *= 10.0f / (GetHeightAboveCeiling(GetPosition().z, flightModel) + 10.0f);
			ApplyMoveForce(GRAVITY * up * fThrust * m_fMass * CTimer::GetTimeStep());
		}

		float upRight = 0.0f;
		if (GetMatrix().GetUp().z > 0.0f) {
			CVector windUp(0.0f, 0.0f, 1.0f);
			windUp += pFlyingHandling->fWindMult * CWeather::WindVector;
			windUp.Normalise();

			upRight =
				-MinF(MaxF(DotProduct(GetRight(), windUp), -pFlyingHandling->fFormLift), pFlyingHandling->fFormLift);
			ApplyTurnForce(
				pFlyingHandling->fAttackLift * upRight * m_fTurnMass * CTimer::GetTimeStep() * GetMatrix().GetUp(),
				GetRight() + centreOfMass);

			upRight = -MinF(MaxF(DotProduct(GetMatrix().GetForward(), windUp), -pFlyingHandling->fFormLift),
				pFlyingHandling->fFormLift);
			ApplyTurnForce(
				pFlyingHandling->fAttackLift * upRight * m_fTurnMass * CTimer::GetTimeStep() * GetMatrix().GetUp(),
				GetMatrix().GetForward() + centreOfMass);
		} else {
			upRight = GetRight().z < 0.0f ? pFlyingHandling->fFormLift : -pFlyingHandling->fFormLift;
			ApplyTurnForce(
				pFlyingHandling->fAttackLift * upRight * m_fTurnMass * CTimer::GetTimeStep() * GetMatrix().GetUp(),
				GetRight() + centreOfMass);

			upRight = GetMatrix().GetForward().z < 0.0f ? pFlyingHandling->fFormLift : -pFlyingHandling->fFormLift;
			ApplyTurnForce(
				pFlyingHandling->fAttackLift * upRight * m_fTurnMass * CTimer::GetTimeStep() * GetMatrix().GetUp(),
				GetMatrix().GetForward() + centreOfMass);
		}

		if (!gbHeliAlternativeControls) {
			if (pitchInput == -9999.99f) {
				pitchInput = 0.0f;
				if (pad)
					pitchInput = pad->GetSteeringUpDown() / 128.0f;
			}
			if (rollInput == -9999.99f) {
				rollInput = 0.0f;
				if (pad)
					rollInput = -pad->GetSteeringLeftRight() / 128.0f;
			}
			if (yawInput == -9999.99f) {
				yawInput = 0.0f;
				if (pad) {
					yawInput = pad->GetLookRight();
					if (pad->GetLookLeft())
						yawInput = -1.0f;
					if (Abs((float)pad->GetCarGunLeftRight(false)) > 1.0f)
						yawInput = pad->GetCarGunLeftRight(false) / 128.0f;
				}
			}
		} else {
			if (pitchInput == -9999.99f) {
				pitchInput = 0.0f;
				if (pad)
					pitchInput = pad->GetSteeringUpDown() / 128.0f;
			}
			if (rollInput == -9999.99f) {
				rollInput = 0.0f;
				if (pad)
					rollInput = pad->GetLookLeft();
			}
			if (yawInput == -9999.99f) {
				yawInput = 0.0f;
				if (pad) {
					if (pad->GetLookRight())
						rollInput = -1.0f;
					yawInput = pad->GetSteeringLeftRight() / 128.0f;
				}
			}
		}
		if (bHeliMinimumTilt) {
			float fTiltMult = Sin(0.25f * Asin(pFlyingHandling->fPitch / pFlyingHandling->fAttackLift)) *
				pFlyingHandling->fAttackLift / pFlyingHandling->fPitch;
			pitchInput *= fTiltMult;
			rollInput *= fTiltMult;
		}
		ApplyTurnForce(pitchInput * GetMatrix().GetUp() * pFlyingHandling->fPitch * m_fTurnMass * CTimer::GetTimeStep(),
			GetMatrix().GetForward() + centreOfMass);
		ApplyTurnForce(rollInput * GetMatrix().GetUp() * pFlyingHandling->fRoll * m_fTurnMass * CTimer::GetTimeStep(),
			GetRight() + centreOfMass);

		float fSideSpeed = -DotProduct(moveSpeed, GetRight());
		CVector force = GetRight();
		force *= pFlyingHandling->fSideSlip * fSideSpeed * Abs(fSideSpeed);
		ApplyMoveForce(m_fMass * force * CTimer::GetTimeStep());

		force = GetRight();
		force *= (pFlyingHandling->fYaw * yawInput + pFlyingHandling->fYawStab * fSideSpeed * Abs(fSideSpeed)) *
			m_fTurnMass * CTimer::GetTimeStep();
		ApplyTurnForce(force, -GetMatrix().GetForward() + centreOfMass);

		ApplyTurnForce(
			yawInput * GetMatrix().GetForward() * pFlyingHandling->fYaw * m_fTurnMass * CTimer::GetTimeStep(),
			GetRight() + centreOfMass);
		break;
	}
	}

	// air resistance against turning
	CVector vecImpulse(0.0f, 0.0f, 0.0f);
	CVector vecResistance;
	vecResistance.x = Pow(pFlyingHandling->vecTurnRes.x, CTimer::GetTimeStep());
	vecResistance.y = Pow(pFlyingHandling->vecTurnRes.y, CTimer::GetTimeStep());
	vecResistance.z = Pow(pFlyingHandling->vecTurnRes.z, CTimer::GetTimeStep());
	CVector vecTurnSpeed = Multiply3x3(m_vecTurnSpeed, GetMatrix());
	float fSpeedMult = 1.0f;
	if (flightModel == FLIGHT_MODEL_SEAPLANE || flightModel == FLIGHT_MODEL_PLANE_UNUSED ||
		flightModel == FLIGHT_MODEL_PLANE)
		fSpeedMult = 2.0f * GetMoveSpeed().Magnitude();
	else if (flightModel == FLIGHT_MODEL_RCPLANE)
		fSpeedMult = 6.0f * GetMoveSpeed().Magnitude();
	else if (flightModel == FLIGHT_MODEL_HELI || flightModel == FLIGHT_MODEL_AUTOGYRO)
		fSpeedMult = 1.0f + GetMoveSpeed().Magnitude();

	if (pFlyingHandling->vecSpeedRes.x > 0.0f) {
		vecImpulse.x = vecResistance.x / (pFlyingHandling->vecSpeedRes.x * vecTurnSpeed.x * vecTurnSpeed.x + 1.0f);
		vecImpulse.x = vecTurnSpeed.x * Pow(vecImpulse.x, CTimer::GetTimeStep()) - vecTurnSpeed.x;
	} else
		vecTurnSpeed.x *= Pow(vecResistance.x, fSpeedMult);
	if (pFlyingHandling->vecSpeedRes.y > 0.0f) {
		vecImpulse.y = vecResistance.y / (pFlyingHandling->vecSpeedRes.y * vecTurnSpeed.y * vecTurnSpeed.y + 1.0f);
		vecImpulse.y = vecTurnSpeed.y * Pow(vecImpulse.y, CTimer::GetTimeStep()) - vecTurnSpeed.y;
	} else
		vecTurnSpeed.y *= Pow(vecResistance.y, fSpeedMult);
	if (pFlyingHandling->vecSpeedRes.z > 0.0f) {
		vecImpulse.z = vecResistance.z / (pFlyingHandling->vecSpeedRes.z * vecTurnSpeed.z * vecTurnSpeed.z + 1.0f);
		vecImpulse.z = vecTurnSpeed.z * Pow(vecImpulse.z, CTimer::GetTimeStep()) - vecTurnSpeed.z;
	} else
		vecTurnSpeed.z *= Pow(vecResistance.z, fSpeedMult);
	m_vecTurnSpeed = Multiply3x3(GetMatrix(), vecTurnSpeed);

	vecImpulse *= fSpeedMult;
	if (vecImpulse.x != 0.0f) {
		CVector force, arm;
		force = m_fTurnMass * (vecImpulse.x * -GetMatrix().GetForward());
		arm = GetMatrix().GetUp() + centreOfMass;
		ApplyTurnForce(force, arm);
	}
	if (vecImpulse.y != 0.0f) {
		CVector force, arm;
		force = m_fTurnMass * (vecImpulse.y * -GetMatrix().GetUp());
		arm = GetRight() + centreOfMass;
		ApplyTurnForce(force, arm);
	}
	if (vecImpulse.z != 0.0f) {
		CVector force, arm;
		force = m_fTurnMass * (vecImpulse.z * -GetRight());
		arm = GetMatrix().GetForward() + centreOfMass;
		ApplyTurnForce(force, arm);
	}
}

// CVector2D::Normalise with the scaling written out
static inline void
NormaliseInPlace(CVector2D &v)
{
	float sq = v.MagnitudeSqr();
	if (sq <= 0.0f)
		v.x = 1.0f;
	else {
		float scale = RecipSqrt(sq);
		v.x *= scale;
		v.y *= scale;
	}
}

bool
CVehicle::DoBladeCollision(CVector pos, CMatrix &matrix, int16 rotorType, float radius, float damageMult)
{
	CVector min(-radius, -radius, -radius);
	CVector max(radius, radius, radius);
	// tested in every 12th frame only while there is nothing in the way
	if (m_nBladeCollisionDelay != 0) {
		m_nBladeCollisionDelay--;
		return false;
	}
	switch (rotorType) {
	case ROTOR_RIGHT:
	case ROTOR_LEFT:
		min.x = -ROTOR_SEMI_THICKNESS;
		max.x = ROTOR_SEMI_THICKNESS;
		break;
	case ROTOR_FRONT:
	case ROTOR_BACK:
		min.y = -ROTOR_SEMI_THICKNESS;
		max.y = ROTOR_SEMI_THICKNESS;
		break;
	case ROTOR_TOP:
	case ROTOR_BOTTOM:
		min.z = -ROTOR_SEMI_THICKNESS;
		max.z = ROTOR_SEMI_THICKNESS;
		break;
	}
	min += pos;
	max += pos;
	rotorColModel.boundingBox.Set(min, max);
	rotorColModel.boundingSphere.Set(radius, pos);
	rotorColSphere.Set(radius, pos, 0, 0);
	rotorColModel.spheres = &rotorColSphere;
	rotorColModel.numSpheres = 1;

	CVector turnSpeed(0.0f, 0.0f, 0.0f);
	CVector axis;
	CVector center;
	switch (rotorType) {
	case ROTOR_RIGHT:
		turnSpeed.x = ROTOR_TURN_SPEED;
		axis = matrix.GetRight();
		break;
	case ROTOR_LEFT:
		turnSpeed.x = -ROTOR_TURN_SPEED;
		axis = -matrix.GetRight();
		break;
	case ROTOR_FRONT:
		turnSpeed.y = ROTOR_TURN_SPEED;
		axis = matrix.GetForward();
		break;
	case ROTOR_BACK:
		turnSpeed.y = -ROTOR_TURN_SPEED;
		axis = -matrix.GetForward();
		break;
	case ROTOR_TOP:
		turnSpeed.z = ROTOR_TURN_SPEED;
		axis = matrix.GetUp();
		break;
	case ROTOR_BOTTOM:
		turnSpeed.z = -ROTOR_TURN_SPEED;
		axis = -matrix.GetUp();
		break;
	}
	turnSpeed = Multiply3x3(matrix, turnSpeed);
	center = matrix * CVector(rotorColModel.boundingSphere.center);

	bool hadCollision = false;
	int32 minX = Max(GetSectorIndexX(center.x - radius), 0);
	int32 minY = Max(GetSectorIndexY(center.y - radius), 0);
	int32 maxX = Min(GetSectorIndexX(center.x + radius), NUMSECTORS_X);
	int32 maxY = Min(GetSectorIndexY(center.y + radius), NUMSECTORS_Y);

	if (CWorld::ms_nCurrentScanCode <= 65534)
		CWorld::ms_nCurrentScanCode++;
	else {
		CWorld::ClearScanCodes();
		CWorld::ms_nCurrentScanCode = 1;
	}
	for (int32 y = minY; y <= maxY; y++)
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = CWorld::GetSector(x, y);
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_BUILDINGS], rotorColModel, matrix, center, axis,
					turnSpeed, rotorType, radius, damageMult))
				hadCollision = true;
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], rotorColModel, matrix, center, axis,
					turnSpeed, rotorType, radius, damageMult))
				hadCollision = true;
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_TYPE_5], rotorColModel, matrix, center, axis, turnSpeed,
					rotorType, radius, damageMult))
				hadCollision = true;
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_TYPE_5_OVERLAP], rotorColModel, matrix, center, axis,
					turnSpeed, rotorType, radius, damageMult))
				hadCollision = true;
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_VEHICLES], rotorColModel, matrix, center, axis, turnSpeed,
					rotorType, radius, damageMult))
				hadCollision = true;
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], rotorColModel, matrix, center, axis,
					turnSpeed, rotorType, radius, damageMult))
				hadCollision = true;
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_PEDS], rotorColModel, matrix, center, axis, turnSpeed,
					rotorType, radius, 0.0f))
				hadCollision = true;
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_PEDS_OVERLAP], rotorColModel, matrix, center, axis,
					turnSpeed, rotorType, radius, 0.0f))
				hadCollision = true;
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_OBJECTS], rotorColModel, matrix, center, axis, turnSpeed,
					rotorType, radius, damageMult))
				hadCollision = true;
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], rotorColModel, matrix, center, axis,
					turnSpeed, rotorType, radius, damageMult))
				hadCollision = true;
		}
	rotorColModel.spheres = nil;
	rotorColModel.numSpheres = 0;
	if (hadCollision)
		m_nBladeCollisionDelay = 0;
	else
		m_nBladeCollisionDelay = 12;
	return hadCollision;
}

bool
CVehicle::BladeColSectorList(CPtrList &list, CColModel &rotorColModel, CMatrix &matrix, const CVector &center,
	const CVector &axis, const CVector &turnSpeed, int16 rotorType, float radius, float damageMult)
{
	bool result = false;
	int32 numCollisions;
	CPtrNode *node = list.first;

	while (node) {
		CEntity *entity = (CEntity *)node->item;
		node = node->next;
		if (entity == this || !entity->bUsesCollision || entity->m_scanCode == CWorld::ms_nCurrentScanCode)
			continue;
		entity->m_scanCode = CWorld::ms_nCurrentScanCode;

		CColModel *col;
		if (entity->IsPed())
			col = ((CPedModelInfo *)CModelInfo::GetModelInfo(entity->m_modelIndex))
					  ->AnimatePedColModelSkinned((RslElementGroup *)entity->m_rslObject);
		else
			col = entity->GetColModel();
		CVector dist;
		dist = center - entity->GetMatrix() * entity->GetColModel()->boundingSphere.center;
		if (dist.MagnitudeSqr() < SQR(entity->GetColModel()->boundingSphere.radius + radius)) {
			if (col)
				numCollisions = CCollision::ProcessColModels(
					matrix, rotorColModel, entity->GetMatrix(), *col, CWorld::m_aTempColPts, nil, nil);
			else
				numCollisions = 0;
			if (numCollisions <= 0)
				continue;

			if (entity->IsPed()) {
				result = true;
				CPed *ped = (CPed *)entity;
				CVector2D dir = GetPosition() - ped->GetPosition();
				NormaliseInPlace(dir);
				int32 localDir = ped->GetLocalDirection(dir);
				if (ped->m_attachedTo)
					continue;
				ped->bIsStanding = false;
				ped->ApplyMoveForce(CVector(dir.x * -5.0f, dir.y * -5.0f, 5.0f));
				ped->InflictDamage(this, WEAPONTYPE_RUNOVERBYCAR, 1000.0f, PEDPIECE_TORSO, localDir);
				if (CGame::nastyGame) {
					CVector bloodDir;
					bloodDir.x = dir.x * 0.01f;
					bloodDir.y = dir.y * 0.01f;
					bloodDir.z = 0.01f;
					CVector bloodPos = ped->GetPosition();
					if (ped->GetIsOnScreen()) {
						for (uint8 i = 0; i < 16; i++)
							CParticle::AddParticle(PARTICLE_BLOOD_SMALL, bloodPos, bloodDir);
						CParticle::AddParticle(PARTICLE_TEST, bloodPos, CVector(0.0f, 0.0f, 0.02f), nil, 0.1f);
						CParticle::AddParticle(PARTICLE_TEST, bloodPos + CVector(0.0f, 0.0f, 0.2f),
							CVector(0.0f, 0.0f, -0.01f), nil, 0.1f);
					}
				}
			} else if (entity->m_modelIndex != MI_MISSILE) {
				bool hadCollision = false;
				float impulse = 0.0f;
				float savedElasticity = m_fElasticity;
				m_fElasticity = ROTOR_COL_ELASTICITY;
				for (int16 i = 0; i < numCollisions; i++) {
					CVector tangentSpeed;
					CVector colpos = CWorld::m_aTempColPts[i].GetPoint();
					float axisDir = DotProduct(colpos - center, axis);
					float colDir = DotProduct(colpos - center, CWorld::m_aTempColPts[i].GetNormal());
					if (2.0f * ROTOR_SEMI_THICKNESS < Abs(axisDir) && ROTOR_DISGUARD_MULT * Abs(colDir) < Abs(axisDir))
						continue;
					result = true;
					hadCollision = true;
					colpos -= axisDir * axis;
					tangentSpeed = colpos - center;
					tangentSpeed = CrossProduct(turnSpeed, tangentSpeed);
					for (int16 j = 0; j < 4; j++) {
						CParticle::AddParticle(PARTICLE_SPARK_SMALL, colpos, 0.5f * (tangentSpeed + GetMoveSpeed()));
						CParticle::AddParticle(PARTICLE_SPARK, colpos, 0.1f * CWorld::m_aTempColPts[i].GetNormal());
					}
					if (m_vehType == VEHICLE_TYPE_CAR) {
						CAutomobile *heli = (CAutomobile *)this;
						if (heli->m_aWheelSpeed[1] > 0.15f) {
							ApplyCollision(CWorld::m_aTempColPts[i], impulse);
							ApplyTurnForce(m_fTurnMass * ROTOR_COL_TURNMULT * tangentSpeed, colpos - center);
							heli->m_aWheelSpeed[1] = 0.15f;
						} else if (heli->m_aWheelSpeed[1] < 0.075f && heli->m_aWheelSpeed[1] > 0.0f)
							heli->m_aWheelSpeed[1] = -heli->m_aWheelSpeed[1];
					}
					float damageImpulse = MaxF(impulse, ROTOR_DEFAULT_DAMAGE * m_fMass / 3000.0f) * damageMult;
					SetDamagedPieceRecord(0, damageImpulse, entity, CWorld::m_aTempColPts[i].GetNormal());
				}
				if (hadCollision && !entity->IsPed())
					DMAudio.ReportCollision(this, entity, SURFACE_CAR_PANEL, SURFACE_TARMAC, 50.0f, 0.09f);
				m_fElasticity = savedElasticity;
			}
		}
	}
	return result;
}

static RslMaterial *
SetCompAlphaCB(RslMaterial *material, void *data)
{
	RslMaterialSetAlpha(material, (uint32)data);
	return material;
}

void
CVehicle::SetComponentElementAlpha(RslElement *element, int32 alpha)
{
	RslGeometry *geometry = RslElementGetGeometry(element);
	RslGeometryAddFlags(geometry, rslGEOMETRYMODULATEMATERIALCOLOR);
	RslGeometryForAllMaterials(geometry, SetCompAlphaCB, (void *)alpha);
}

void
CVehicle::UpdateElementGroupAlpha()
{
	int32 clumpAlpha = CVisibilityComponents::GetElementGroupAlpha((RslElementGroup *)m_rslObject);
	if (bFadeOut) {
		clumpAlpha -= 8;
		if (clumpAlpha < 0)
			clumpAlpha = 0;
	} else if (clumpAlpha < 255) {
		clumpAlpha += 16;
		if (clumpAlpha > 255)
			clumpAlpha = 255;
	}
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)m_rslObject, clumpAlpha);
}

bool
CVehicle::IsClearToDriveAway()
{
	const CBox &box = GetColModel()->boundingBox;
	float dist = (box.max.y - box.min.y) * 0.5f + 3.0f;
	CVector front = GetForward();
	front *= dist;
	CColPoint point;
	CEntity *ent = nil;
	bool blocked = CWorld::ProcessLineOfSight(
		GetPosition() + front, GetPosition(), point, ent, true, true, false, false, false, true, true, false, false);
	if (blocked && ent != this)
		return false;
	return true;
}

void
CVehicle::MakeNonDraggedPedsLeaveVehicle(CPed *ped1, CPed *ped2, CPlayerPed *&player, CCopPed *&cop)
{
	player = nil;
	cop = nil;

	if (ped1->IsPlayer() && ped2->m_nPedType == PEDTYPE_COP && ((CPlayerPed *)ped1)->m_Wanted.m_nWantedLevel > 0 &&
		ped2->m_pedInObjective == ped1) {
		player = (CPlayerPed *)ped1;
		cop = (CCopPed *)ped2;
		return;
	}

	int i;
	bool ped1IsDriver = ped1 == pDriver;

	CPed *peds[9];
	CPed *peds2[9];
	int numPeds, numPeds2;
	for (i = 0, numPeds = 0, numPeds2 = 0; i < m_nNumMaxPassengers; i++) {
		if (GetPassenger(i) && GetPassenger(i) != ped1) {
			bool stays = GetPassenger(i)->bStayInCarOnJack;
			if (!ped2->IsPlayer()) {
				CVehicleDoorInfo info(this, ped2->m_vehDoor);
				if (info.m_occupant == ped1)
					stays = false;
			}
			if (!stays) {
				peds[numPeds++] = GetPassenger(i);
				if (i > 0)
					peds2[numPeds2++] = GetPassenger(i);
				else if (ped1IsDriver)
					peds2[numPeds2++] = GetPassenger(i);
			}
		}
	}

	CPed *peds3[9];
	int numPeds3 = 0;
	for (i = 0; i < numPeds; i++) {
		CPed *p = peds[i];
		if (p->IsPlayer() && ped2->m_nPedType == PEDTYPE_COP && ((CPlayerPed *)p)->m_Wanted.m_nWantedLevel > 0 &&
			ped2->m_pedInObjective == p) {
			player = (CPlayerPed *)p;
			cop = (CCopPed *)ped2;
			return;
		}
		peds3[numPeds3++] = p;
	}

	int time = 1800;
	for (i = 0; i < numPeds3; i++) {
		CPed *p = peds3[i];
		p->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + time;
		if (!p->bStayInCarOnJack) {
			p->SetObjective(OBJECTIVE_LEAVE_CAR, this);
			time += CGeneral::GetRandomNumberInRange(300, 600);
		}
	}

	if (IsCar() && numPeds2 > 0 && CGeneral::GetRandomOneInTwo())
		for (i = 0; i < numPeds2; i++) {
			CPed *p = peds2[i];
			if (p->IsFemale() || CGeneral::GetRandomOneInTwo()) {
				p->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 10000;
				if (p->bFrightenedInJackedCar)
					p->bHeldHostageInCar = true;
				p->bFleeAfterExitingCar = true;
			}
		}
}

void
CVehicle::HeliDustGenerate(CEntity *heli, float radius, float ground, int32 rnd)
{
	CColPoint point;
	CEntity *entity;
	CVector pos, dir;

	if (heli == nil)
		return;

	uint8 frm = CTimer::GetFrameCounter() & 7;
	float testLowZ = ground - 10.0f;
	float dustSize = 0.0f;
	float angleStep = TWOPI / 32.0f;
	float baseSize = 1.0f;
	float offset = 1.0f; // when the heli is tilted
	uint8 surface = SURFACE_TARMAC;
	float particleZ = -101.0f;
	uint8 n = 0;

	if ((uint32)heli->GetModelIndex() == MI_RCGOBLIN || (uint32)heli->GetModelIndex() == MI_RCRAIDER) {
		radius = 3.0f;
		dustSize = 0.04f;
		baseSize = 0.07f;
		offset = 0.3f;
	}

	CVector heliPos = heli->GetPosition();
	if (heli->IsVehicle() && ((CVehicle *)heli)->m_vehType == VEHICLE_TYPE_CAR) {
		float height = heliPos.z - ground;
		heliPos.x -= heli->GetUp().x * height * offset * 0.5f;
		heliPos.y -= heli->GetUp().y * height * offset * 0.5f;
	}

	for (uint8 i = 0; i < 32 + rnd; i++) {
		float angle = i * angleStep;
		pos.x = radius * Cos(angle);
		pos.y = radius * Sin(angle);
		pos.z = 0.0f;
		dir.x = pos.x * 0.01f;
		dir.y = pos.y * 0.01f;
		dir.z = 0.01f;
		pos = pos + heliPos;

		if (i < 32 && i == 4 * frm) {
			if (CWorld::ProcessVerticalLine(
					pos, testLowZ, point, entity, true, false, false, false, true, false, nil)) {
				n = rnd;
				particleZ = point.GetPoint().z;
				surface = point.GetSurfaceB();
			} else
				n = 0;

			float waterLevel = 0.0f;
			if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &waterLevel, false) && waterLevel > particleZ) {
				particleZ = waterLevel;
				surface = SURFACE_WATER;
				n = rnd;
			}
		}

		if (n) {
			pos.z = particleZ;
			if (surface == SURFACE_WATER) {
				RslRGBA splashColour = pTimeCycle->GetSplashColour(0.25f, 0.3f, 8, 32);
				RslRGBA steamColour = { 255, 255, 255, 32 };
				if (n & 1)
					CParticle::AddParticle(
						PARTICLE_STEAM_NY_SLOWMOTION, pos, dir, nil, radius * baseSize * 0.25f, steamColour);
				else {
					dir.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
					dir.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
					dir.z += 0.5f;
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, pos, dir, nil, radius * baseSize * 0.3f, splashColour,
						CGeneral::GetRandomNumberInRange(0.0f, 10.0f), CGeneral::GetRandomNumberInRange(0.0f, 90.0f),
						1);
				}
			} else {
				uint8 r, g, b;
				switch (surface) {
				case SURFACE_GRASS:
					r = 10;
					g = 10;
					b = 3;
					break;
				case SURFACE_GRAVEL:
					r = 10;
					g = 8;
					b = 7;
					break;
				case SURFACE_MUD_DRY:
					r = 10;
					g = 6;
					b = 3;
					break;
				case SURFACE_SAND:
				case SURFACE_SAND_BEACH:
					r = 10;
					g = 10;
					b = 7;
					break;
				default:
				case SURFACE_TARMAC:
					r = 10;
					g = 10;
					b = 10;
					break;
				}
				RslRGBA col = { r, g, b, 32 };
				if (heliPos.z - pos.z < 20.0f)
					CParticle::AddParticle(PARTICLE_HELI_DUST, pos, dir, nil, dustSize, col);
			}
			n--;
		}
	}
}

void
CVehicle::PreRender()
{
}

void
CVehicle::OccupantsReactToDamage(CEntity *damagedBy)
{
	bool isRandomCar = false;
	if (VehicleCreatedBy == RANDOM_VEHICLE && m_vehType != VEHICLE_TYPE_BOAT)
		isRandomCar = true;
	if (!isRandomCar)
		return;
	if (GetStatus() != STATUS_SIMPLE && GetStatus() != STATUS_PHYSICS)
		return;

	if ((bIsLawEnforcer || GetModelIndex() == MI_POLMAV || GetModelIndex() == MI_PREDATOR ||
			GetModelIndex() == MI_POLICE || GetModelIndex() == MI_ENFORCER) &&
		damagedBy == FindPlayerPed()) {
		FindPlayerPed()->SetWantedLevelNoDrop(1);
		return;
	}

	if (pDriver && pDriver->CharCreatedBy != MISSION_CHAR &&
		(pDriver->GetPedType() == PEDTYPE_GANG1 || pDriver->GetPedType() == PEDTYPE_GANG2 ||
			pDriver->GetPedType() == PEDTYPE_GANG3 || pDriver->GetPedType() == PEDTYPE_GANG4 ||
			pDriver->GetPedType() == PEDTYPE_GANG5 || pDriver->GetPedType() == PEDTYPE_GANG6 ||
			pDriver->GetPedType() == PEDTYPE_GANG7 || pDriver->GetPedType() == PEDTYPE_GANG8 ||
			pDriver->GetPedType() == PEDTYPE_GANG9) &&
		damagedBy == FindPlayerPed()) {
		pDriver->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, damagedBy);
		int time = 200;
		for (int i = 0; i < m_nNumMaxPassengers; i++)
			if (GetPassenger(i) && GetPassenger(i)->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT &&
				GetPassenger(i)->CharCreatedBy != MISSION_CHAR) {
				GetPassenger(i)->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, damagedBy);
				GetPassenger(i)->m_objectiveTimer = CTimer::GetTimeInMilliseconds() + time;
				time += 200;
			}
		return;
	}

	if (GetAutoPilot()->m_nDrivingStyle == DRIVINGSTYLE_PLOUGH_THROUGH ||
		(base::RandomReal() > 0.5f && GetAutoPilot()->m_nCarMission == MISSION_CRUISE)) {
		// Drive away like a maniac
		if (pDriver && pDriver->m_objective != OBJECTIVE_LEAVE_CAR) {
			if (GetAutoPilot()->m_nDrivingStyle != DRIVINGSTYLE_PLOUGH_THROUGH)
				GetAutoPilot()->m_nCruiseSpeed *= 1.5f;
			GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_PLOUGH_THROUGH;
		}
	} else {
		// Leave vehicle
		CPed *driver = pDriver;
		if (driver && driver->CharCreatedBy != MISSION_CHAR && m_vehType != VEHICLE_TYPE_HELI) {
			driver->bFleeAfterExitingCar = true;
			driver->SetObjective(OBJECTIVE_LEAVE_CAR, this);
			driver->Say(SOUND_PED_FLEE_SPRINT);
		}
		int time = 200;
		for (int i = 0; i < m_nNumMaxPassengers; i++)
			if (GetPassenger(i) && GetPassenger(i)->m_objective != OBJECTIVE_LEAVE_CAR &&
				GetPassenger(i)->CharCreatedBy != MISSION_CHAR) {
				GetPassenger(i)->bFleeAfterExitingCar = true;
				GetPassenger(i)->SetObjective(OBJECTIVE_LEAVE_CAR, this);
				GetPassenger(i)->m_objectiveTimer = CTimer::GetTimeInMilliseconds() + time;
				GetPassenger(i)->Say(SOUND_PED_FLEE_SPRINT);
				time += 200;
			}
	}
}

// The get-in animations 78 and 79
bool
CVehicle::UsesJumpInAnims()
{
	bool result = false;
	if (pHandling->ModelFlags & HANDLING_MIDDLE_SEAT) {
		uint32 tandem = pHandling->ModelFlags & HANDLING_TANDEM_SEATS;
		result = !tandem;
	}
	return result;
}

// The end of CPed::PedAnimAlignCB of LCS: the ped stands at the door
void
CVehicle::PedStartOpeningDoor(CPed *ped, eDoors door)
{
	bool isVan = bIsVan && (door == DOOR_REAR_LEFT || door == DOOR_REAR_RIGHT);

	if (!IsDoorMissing(door) && !IsDoorFullyOpen(door)) {
		if (CanPedOpenLocks(ped)) {
			AutoPilot.m_nCruiseSpeed = 0;
			if (door == DOOR_FRONT_LEFT || door == DOOR_REAR_LEFT) {
				if (!isVan) {
					if (!bIsBus) {
						if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && pDriver && !bLowVehicle &&
							pDriver->m_nPedState == PED_DRIVING) {
							ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
								ped->GetClump(), ASSOCGRP_STD, ANIM_STD_QUICKJACK));
							ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
							CPlayerPed *player = nil;
							CCopPed *cop = nil;
							MakeNonDraggedPedsLeaveVehicle(pDriver, ped, player, cop);
							if (player && cop) {
								cop->QuitEnteringCar();
								cop->SetArrestPlayer(player);
							}
							CPed *driver = pDriver;
							if (player != driver) {
								pDriver->SetBeingDraggedFromCar(this, ped->m_vehDoor, true);
								if (pDriver->IsGangMember())
									pDriver->RegisterThreatWithGangPeds(ped);
							}
							return;
						}
						if (HasNoDoors() ||
							IsOpenTopCar() && !CarHasRoof() && !pDriver &&
								ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
							ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
								ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_JUMP_IN_LO_LHS));
							ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
							return;
						}
						ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
							ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_OPEN_DOOR_LHS));
					} else
						ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
							ped->GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_OPEN_LHS));
				} else
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_OPEN_DOOR_REAR_LHS));
			} else {
				if (!isVan) {
					if (!bIsBus)
						ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
							ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_OPEN_DOOR_RHS));
					else
						ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
							ped->GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_OPEN_RHS));
				} else
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_OPEN_DOOR_REAR_RHS));
			}
		} else {
			if (door == DOOR_FRONT_LEFT || door == DOOR_REAR_LEFT)
				ped->SetVehicleAnim(
					CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CARDOOR_LOCKED_LHS));
			else
				ped->SetVehicleAnim(
					CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CARDOOR_LOCKED_RHS));
			ped->bCancelEnteringCar = true;
			AudioManager.DirectlyEnqueueSample(67, 0, 0, 1, 12000, 127, 4, 0);
		}
		if (ped->GetVehicleAnim())
			ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimDoorOpenCB, ped);
		else
			CPed::PedAnimDoorOpenCB(nil, ped);
	} else {
		AutoPilot.m_nCruiseSpeed = 0;
		if (ped->m_nPedState == PED_CARJACK || pHandling->ModelFlags & HANDLING_MIDDLE_SEAT && pDriver ||
			m_nNumMaxPassengers == 0 && pDriver && door == DOOR_FRONT_RIGHT) {
			CPed::PedAnimDoorOpenCB(nil, ped);
			return;
		}
		if (door == DOOR_FRONT_LEFT || door == DOOR_REAR_LEFT) {
			if (!isVan) {
				if (bIsBus)
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						ped->GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_GET_IN_LHS));
				else if (bLowVehicle)
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS));
				else if (UsesJumpInAnims())
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_JUMP_IN_LHS));
				else
					ped->SetVehicleAnim(
						CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS));
			} else
				ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
					ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_LHS));
		} else {
			if (!isVan) {
				if (bIsBus)
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						ped->GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_GET_IN_RHS));
				else if (bLowVehicle)
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_RHS));
				else if (UsesJumpInAnims())
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_JUMP_IN_RHS));
				else
					ped->SetVehicleAnim(
						CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_RHS));
			} else
				ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
					ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_RHS));
		}
		ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
	}
}

// The end of CPed::PedAnimDoorOpenCB of LCS
void
CVehicle::PedStartGettingIn(CPed *ped)
{
	bool isVan = bIsVan && (ped->GetVehDoor() == CAR_DOOR_LR || ped->GetVehDoor() == CAR_DOOR_RR);

	if (ped->GetVehDoor() == CAR_DOOR_LF || ped->GetVehDoor() == CAR_DOOR_LR) {
		if (!isVan) {
			if (!bIsBus) {
				if (bLowVehicle)
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS));
				else
					ped->SetVehicleAnim(
						CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS));
			} else
				ped->SetVehicleAnim(
					CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_GET_IN_LHS));
		} else
			ped->SetVehicleAnim(
				CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_LHS));
	} else {
		if (!isVan) {
			if (!bIsBus) {
				if (bLowVehicle)
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_RHS));
				else
					ped->SetVehicleAnim(
						CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_RHS));
			} else
				ped->SetVehicleAnim(
					CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_GET_IN_RHS));
		} else
			ped->SetVehicleAnim(
				CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_RHS));

		CPed *pedInSeat;
		switch (ped->GetVehDoor()) {
		case CAR_DOOR_LR: pedInSeat = GetPassenger(1); break;
		case CAR_DOOR_RF:
			pedInSeat = GetPassenger(0);
			if (pedInSeat == nil && ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)
				pedInSeat = pDriver;
			break;
		case CAR_DOOR_LF: pedInSeat = pDriver; break;
		case CAR_DOOR_RR: pedInSeat = GetPassenger(2); break;
		default: pedInSeat = nil; break;
		}
		if (ped->GetVehDoor() == CAR_DOOR_RF && pedInSeat && !bIsBus)
			pedInSeat->SetObjective(OBJECTIVE_LEAVE_CAR, this);
	}
	ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
}

// The end of CPed::PedAnimPullPedOutCB of LCS
void
CVehicle::PedStartGettingInAfterPullOut(CPed *ped)
{
	if (UsesJumpInAnims()) {
		if (ped->GetVehDoor() == CAR_DOOR_LF || ped->GetVehDoor() == CAR_DOOR_LR)
			ped->SetVehicleAnim(
				CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_JUMP_IN_LHS));
		else
			ped->SetVehicleAnim(
				CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_JUMP_IN_RHS));
	} else if (ped->GetVehDoor() == CAR_DOOR_LF || ped->GetVehDoor() == CAR_DOOR_LR) {
		if (m_vehType == VEHICLE_TYPE_JETSKI)
			ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
				(RslElementGroup *)ped->m_rslObject, GetAnimGroupId(), ANIM_JETSKI_ON_LHS));
		else if (bLowVehicle)
			ped->SetVehicleAnim(
				CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS));
		else
			ped->SetVehicleAnim(
				CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS));
	} else {
		if (m_vehType == VEHICLE_TYPE_JETSKI)
			ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
				(RslElementGroup *)ped->m_rslObject, GetAnimGroupId(), ANIM_JETSKI_ON_RHS));
		else if (bLowVehicle)
			ped->SetVehicleAnim(
				CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_RHS));
		else
			ped->SetVehicleAnim(
				CAnimManager::Instance()->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_RHS));
	}
	ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
}

inline void
CVehicle::SetRemoveAnimFlags(CPed *ped)
{
	if (ped->IsPed()) {
		CAnimBlendAssociation *assoc;
		for (assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)ped->m_rslObject, ASSOC_DRIVING);
			assoc; assoc = RslAnimBlendGetNextAssociation(assoc, ASSOC_DRIVING))
			assoc->flags |= ASSOC_DELETEFADEDOUT;
	}
}

float fKnockOffForceMult = -0.6f; // names ours
float fKnockOffMinForceZ = 8.0f;
float fKnockOffMaxForceZ = 15.0f;

CPed *
CVehicle::KnockOffRider(eWeaponType weapon, uint8 direction, CPed *ped, bool bGetBackOn)
{
	AnimationId anim = ANIM_STD_KO_FRONT;
	if (ped) {
		if (!ped->IsPlayer()) {
			if (!bGetBackOn) {
				if (ped->m_leader == nil) {
					if (ped->bDoesNotGetBackOn)
						ped->SetObjective(OBJECTIVE_NONE);
					else if (pDriver == ped)
						ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, this);
					else
						ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, this);
				}
			} else {
				if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
					ped->m_pMyVehicle->VehicleCreatedBy != MISSION_VEHICLE &&
					FindPlayerPed()->m_carInObjective == ped->m_pMyVehicle && !CTheScripts::IsPlayerOnAMission())
					ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
				else if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
					ped->m_pMyVehicle->VehicleCreatedBy != MISSION_VEHICLE && !CTheScripts::IsPlayerOnAMission())
					ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
				else if (ped->m_pedStats->m_temper <= ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
					ped->m_pMyVehicle->VehicleCreatedBy != MISSION_VEHICLE && !CTheScripts::IsPlayerOnAMission()) {
					ped->SetObjective(OBJECTIVE_WANDER);
					ped->m_nPathDir = CGeneral::GetRandomNumberInRange(0, 8);
				}
			}
		}

		SetRemoveAnimFlags(ped);

		ped->SetPedState(PED_IDLE);
		CAnimManager::Instance()->BlendAnimation(
			(RslElementGroup *)ped->m_rslObject, ped->m_animGroup, ANIM_STD_IDLE, 100.0f);
		ped->m_vehDoor = CAR_DOOR_LF;
		CPed::PedSetOutCarCB(nil, ped);
		ped->SetMoveState(PEDMOVE_STILL);
		if (GetUp().z < 0.0f)
			ped->SetHeading(CGeneral::LimitRadianAngle(Atan2(-fx, fy) + PI));
		else
			ped->SetHeading(Atan2(-fx, fy));
		float massRatio = ped->m_fMass / m_fMass;

		switch (weapon) {
		case WEAPONTYPE_FALL: {
			ped->SetMoveSpeed(GetMoveSpeed());
			float forceXY = massRatio * fKnockOffForceMult * m_fDamageImpulse;
			ped->ApplyMoveForce(forceXY * m_vecDamageNormal.x, forceXY * m_vecDamageNormal.y,
				CGeneral::GetRandomNumberInRange(3.0f, 7.0f));
			ped->m_pCollidingEntity = this;
			switch (direction) {
			case CPed::LOCALDIR_FRONT: anim = ANIM_STD_HIGHIMPACT_BACK; break;
			case CPed::LOCALDIR_LEFT: anim = ANIM_STD_SPINFORWARD_RIGHT; break;
			case CPed::LOCALDIR_BACK: anim = ANIM_STD_BIKE_FALLBACK; break;
			case CPed::LOCALDIR_RIGHT: anim = ANIM_STD_SPINFORWARD_LEFT; break;
			}
			if ((m_vehType == VEHICLE_TYPE_BIKE || m_vehType == VEHICLE_TYPE_BICYCLE) &&
				((CBike *)this)->m_nWheelsOnGround == 0)
				ped->bKnockedOffBike = true;
			if (m_vehType == VEHICLE_TYPE_QUAD)
				anim = ANIM_STD_SPINFORWARD_LEFT;
			break;
		}

		case WEAPONTYPE_RAMMEDBYCAR: {
			ped->SetMoveSpeed(GetMoveSpeed());
			float forceXY = massRatio * fKnockOffForceMult * m_fDamageImpulse;
			float minForceZ = fKnockOffMinForceZ;
			float maxForceZ = fKnockOffMaxForceZ;
			ped->ApplyMoveForce(forceXY * m_vecDamageNormal.x, forceXY * m_vecDamageNormal.y,
				CGeneral::GetRandomNumberInRange(minForceZ, maxForceZ));
			ped->m_pCollidingEntity = this;
			switch (direction) {
			case CPed::LOCALDIR_FRONT: anim = ANIM_STD_HIGHIMPACT_BACK; break;
			case CPed::LOCALDIR_LEFT: anim = ANIM_STD_SPINFORWARD_RIGHT; break;
			case CPed::LOCALDIR_BACK: anim = ANIM_STD_HIGHIMPACT_FRONT; break;
			case CPed::LOCALDIR_RIGHT: anim = ANIM_STD_SPINFORWARD_LEFT; break;
			}
			ped->bKnockedOffBike = true;
			if (ped->IsPlayer())
				ped->Say(SOUND_PED_DAMAGE);
			break;
		}

		case WEAPONTYPE_UNARMED:
		case WEAPONTYPE_UNIDENTIFIED:
			anim = ANIM_STD_NUM;
			ped->SetMoveSpeed(GetMoveSpeed());
			ped->m_pCollidingEntity = this;
			break;

		case WEAPONTYPE_DROWNING: {
			anim = ANIM_STD_FALL;
			CVector speed = GetMoveSpeed() * 0.2f;
			speed.z = 0.0f;
			ped->SetMoveSpeed(speed);
			ped->m_pCollidingEntity = this;
			float red = (pTimeCycle->m_fCurrentAmbientRed_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalRed) * 255.0f;
			float green =
				(pTimeCycle->m_fCurrentAmbientGreen_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalGreen) * 255.0f;
			float blue =
				(pTimeCycle->m_fCurrentAmbientBlue_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalBlue) * 255.0f;
			red *= 0.5f;
			green *= 0.5f;
			blue *= 0.5f;
			uint8 r = red, g = green, b = blue, a = CGeneral::GetRandomNumberInRange(48, 96);
			RslRGBA color = { r, g, b, a };
			DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_SPLASH, 0.0f);
			CVector splashPos = ped->GetPosition() + 2.2f * ped->GetMoveSpeed();
			float waterZ = 0.0f;
			if (CWaterLevel::GetWaterLevel(splashPos.x, splashPos.y, splashPos.z, &waterZ, false))
				splashPos.z = waterZ;
			CParticleObject::AddObject(
				POBJECT_PED_WATER_SPLASH, splashPos, CVector(0.0f, 0.0f, 0.1f), 0.0f, 200, color, true);
			break;
		}

		default:
			switch (direction) {
			case CPed::LOCALDIR_FRONT:
				ped->SetMoveSpeed(0.0f, 0.0f, 0.1f);
				anim = ANIM_STD_BIKE_FALLBACK;
				if (GetMoveSpeed().MagnitudeSqr() < SQR(0.3f))
					ped->ApplyMoveForce(-6.0f * GetForward() + 5.0f * GetUp());
				ped->m_pCollidingEntity = this;
				break;
			case CPed::LOCALDIR_LEFT:
			case CPed::LOCALDIR_BACK:
				if (GetMoveSpeed().MagnitudeSqr() > SQR(0.3f)) {
					anim = ANIM_STD_HIGHIMPACT_LEFT;
					ped->SetMoveSpeed(0.3f * GetMoveSpeed());
					ped->ApplyMoveForce(6.0f * GetRight() + 5.0f * GetUp());
				} else {
					anim = ANIM_STD_SPINFORWARD_LEFT;
					ped->SetMoveSpeed(GetMoveSpeed());
					ped->ApplyMoveForce(8.0f * GetRight() + 4.0f * GetUp());
				}
				break;
			case CPed::LOCALDIR_RIGHT:
				if (GetMoveSpeed().MagnitudeSqr() > SQR(0.3f)) {
					anim = ANIM_STD_HIGHIMPACT_RIGHT;
					ped->SetMoveSpeed(0.3f * GetMoveSpeed());
					ped->ApplyMoveForce(-6.0f * GetRight() + 5.0f * GetUp());
				} else {
					anim = ANIM_STD_SPINFORWARD_RIGHT;
					ped->SetMoveSpeed(GetMoveSpeed());
					ped->ApplyMoveForce(-8.0f * GetRight() + 4.0f * GetUp());
				}
				break;
			}
			break;
		}

		if (weapon == WEAPONTYPE_DROWNING) {
			ped->bIsStanding = false;
			ped->bWasStanding = false;
			ped->bIsInTheAir = true;
			ped->bIsInWater = true;
			ped->bTouchingWater = true;
			CAnimManager::Instance()->BlendAnimation(
				(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_FALL, 4.0f);
		} else if (weapon != WEAPONTYPE_UNARMED) {
			if (ped->m_fHealth > 0.0f)
				ped->SetFall(1000, anim, 0);
			else
				ped->SetDie(anim);
			ped->bIsStanding = false;
		}

		CEntity *ent = CWorld::TestSphereAgainstWorld(
			ped->GetPosition() + 0.5f * CVector(0.0f, 0.0f, 1.0f), 0.4f, nil, true, false, false, false, false, false);
		if (ent == nil)
			ent = CWorld::TestSphereAgainstWorld(ped->GetPosition() + 0.8f * CVector(0.0f, 0.0f, 1.0f), 0.4f, nil, true,
				false, false, false, false, false);
		if (ent == nil)
			ent = CWorld::TestSphereAgainstWorld(
				ped->GetPosition() + CTimer::GetTimeStep() * ped->GetMoveSpeed() + 0.5f * CVector(0.0f, 0.0f, 1.0f),
				0.4f, nil, true, false, false, false, false, false);
		if (ent == nil)
			ent = CWorld::TestSphereAgainstWorld(
				ped->GetPosition() + CTimer::GetTimeStep() * ped->GetMoveSpeed() + 0.8f * CVector(0.0f, 0.0f, 1.0f),
				0.4f, nil, true, false, false, false, false, false);
		if (ent) {
			CColPoint point;
			CVector pos = ped->GetPosition();
			ent = nil;
			if (CWorld::ProcessVerticalLine(
					pos, pos.z - 2.0f, point, ent, true, false, false, false, false, false, nil)) {
				ped->SetMyVehicle(this);
				ped->PositionPedOutOfCollision();
				ped->SetMyVehicle(nil);
			} else {
				float x = GetPosition().x;
				float y = GetPosition().y;
				float z = GetPosition().z - 2.0f;
				ped->px = x;
				ped->py = y;
				ped->pz = z;
			}
			ped->m_pCollidingEntity = this;
			ped->bKnockedOffBike = true;
			ped->bHeadStuckInCollision = true;
		} else if (CWorld::TestSphereAgainstWorld(ped->GetPosition() + CVector(0.0f, 0.0f, 1.3f), 0.6f, nil, true,
					   false, false, false, false, false) == nil)
			ped->SetPosition(ped->GetPosition() + CVector(0.0f, 0.0f, 0.5f));
		ped->SetMyVehicle(nil);
	}
	return ped;
}

void
CVehicle::GetCorrectedWorldDoorPosition(CVector &pos, CVector p1, CVector p2)
{
	if (m_vehType == VEHICLE_TYPE_BICYCLE) {
		pos = p2 + p1;
		CMatrix mat;
		mat.SetRotateZ(GetForward().Heading());
		mat.GetPosition() = GetPosition();
		pos = mat * pos;
	} else {
		CVector &fwd = GetForward();
		CVector rightWorld = CrossProduct(fwd, CVector(0.0f, 0.0f, 1.0f));
		CVector upWorld = CrossProduct(rightWorld, fwd);
		CColModel *colModel = GetColModel();
		float onSide = DotProduct(GetUp(), rightWorld);
		float height = colModel->boundingBox.max.z;
		float halfWidth = colModel->boundingBox.max.x;
		float diff = 0.0f;
		if (height > halfWidth)
			diff = height - halfWidth;
		pos = CVector(0.0f, 0.0f, 0.0f);
		float y = p2.y - p1.y;
		pos += y * fwd;
		float x = p2.x + p1.x + onSide * diff;
		pos += x * rightWorld;
		float z = p2.z - p1.z;
		pos += z * upWorld;
		pos += GetPosition();
	}
}

// Turns the node of an axle so that it goes through both wheels; wheelPos: where one of them is
void
CVehicle::SetAxleRotation(RslNode *node, CVector wheelPos, bool turned, float leftHeight, float rightHeight)
{
	if (node == nil)
		return;
	CMatrix mat(RslNodeGetMatrix(node), false);
	CVector pos = mat.GetPosition();
	float length = pos.y - wheelPos.y;
	float height = (leftHeight + rightHeight) * 0.5f - wheelPos.z;
	float diff = leftHeight - rightHeight;
	float pitch = -Atan2(height, length);
	float roll = Atan2(diff, 2.0f * Abs(wheelPos.x));
	if (turned)
		pitch += PI;
	mat.SetRotateX(pitch);
	mat.RotateY(roll);
	mat.Translate(pos);
	mat.UpdateRW();
}

void
CVehicle::VehicleDamage(float impulse, uint16 damagedPiece, CEntity *, CVector *, CVector *, eWeaponType)
{
}

void
CVehicle::SetComponentVisibility(RslNode *node, uint32 flags)
{
	bIsDamaged = true;
	RslNodeForAllObjects(node, SetVehicleElementVisibilityCB, (void *)flags);
}

// Turns a node (a rotor, a propeller, a wheel) about one of its axes
void
CVehicle::SetNodeRotation(RslNode *node, int32 axis, bool set, float angle)
{
	if (node == nil)
		return;
	CMatrix mat(RslNodeGetMatrix(node), false);
	CVector pos = mat.GetPosition();
	if (set) {
		if (axis == 2)
			mat.SetRotateZ(angle);
		else if (axis == 1)
			mat.SetRotateY(angle);
		else if (axis == 0)
			mat.SetRotateX(angle);
	} else {
		mat.Translate(-pos);
		if (axis == 2)
			mat.RotateZ(angle);
		else if (axis == 1)
			mat.RotateY(angle);
		else if (axis == 0)
			mat.RotateX(angle);
	}
	mat.Translate(pos);
	mat.UpdateRW();
}

// The matrix of a rotation by angle - 90 degrees about z
void
SetRotationFromHeading(CMatrix &matrix, float angle)
{
	matrix.rx = Sin(angle);
	matrix.ry = -Cos(angle);
	matrix.rz = 0.0f;
	matrix.fx = Cos(angle);
	matrix.fy = Sin(angle);
	matrix.fz = 0.0f;
	matrix.ux = 0.0f;
	matrix.uy = 0.0f;
	matrix.uz = 1.0f;
}

void
CVehicle::RenderWakes()
{
	if (m_pWaterWakeLeft)
		m_pWaterWakeLeft->Render();
	if (m_pWaterWakeRight)
		m_pWaterWakeRight->Render();
}

// The splashes at the bow of a boat or an amphibious car
void
CVehicle::AddBowSplashes(const RslRGBA &jetColor, const RslRGBA &splashColor, float deltaVolume)
{
	float speed = GetMoveSpeed().Magnitude2D();
	if (bIsInWater && speed > 0.05f && GetUp().z > 0.0f && !TheCamera.GetLookingForwardFirstPerson() && IsVisible() &&
		(AutoPilot.GetCarMission() != MISSION_CRUISE || (CTimer::GetFrameCounter() & 2) == 0)) {
		static float lifeMult = 1000.0f;
		static float lifeBase = 300.0f;
		float front = GetColModel()->boundingBox.max.y * pBoatHandling->fSplashPosFront;
		float splashSize = speed * pBoatHandling->fSplashSize;

		CVector dirLeft, dirRight, posLeft, posRight;

		dirRight = pBoatHandling->fSplashDirMult * GetMoveSpeed();
		dirRight.z += pBoatHandling->fSplashUpMult * speed;
		dirLeft = dirRight;
		CVector side = speed * (pBoatHandling->fSplashSideMult * GetRight());
		dirRight += side;
		dirLeft -= side;

		// more on the outer side of a bend
		CVector turnSpeed = GetTurnSpeed();
		//! GUESS: unused, inferred from the size of the frame
		CVector unused;
		float turn = turnSpeed.z * 70.0f;
		if (turn > 0.0f)
			dirRight += turn * dirRight;
		if (turn < 0.0f)
			dirLeft += -turn * dirLeft;

		CVector sideOffset = pBoatHandling->fSplashPosSide * GetRight();
		CVector frontOffset = front * GetForward();
		posRight = GetPosition() + sideOffset + frontOffset;
		posRight.z += pBoatHandling->fSplashPosUp;
		posLeft = GetPosition() - sideOffset + frontOffset;
		posLeft.z += pBoatHandling->fSplashPosUp;

		if (splashSize > 0.75f)
			splashSize = 0.75f;
		if (AutoPilot.GetCarMission() == MISSION_CRUISE) {
			dirRight *= 1.5f;
			dirLeft *= 1.5f;
		}

		float waterLevel;
		dirRight.z += 0.0003f * deltaVolume;
		CWaterLevel::GetWaterLevel(posRight.x, posRight.y, posRight.z, &waterLevel, true);
		if (posRight.z - waterLevel < 3.0f &&
			CVisibilityComponents::GetDistanceSquaredFromCamera((RslV3 *)&posRight) <
				SQR(70.0f * TheCamera.GenerationDistMultiplier)) {
			posRight.z = waterLevel;
			CParticle::AddParticle(PARTICLE_CAR_SPLASH, posRight, 0.75f * dirRight, nil, splashSize + 0.1f, splashColor,
				CGeneral::GetRandomNumberInRange(0.0f, 10.0f), CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1,
				lifeBase + lifeMult * dirRight.z);
			CParticle::AddParticle(PARTICLE_BOAT_SPLASH, posRight, dirRight, nil, splashSize, jetColor,
				CGeneral::GetRandomNumberInRange(0.0f, 0.4f), CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 0,
				lifeBase + lifeMult * dirRight.z);
			m_pWaterWakeRight->AddPoint(posRight, dirRight, side);
		}

		dirLeft.z += 0.0003f * deltaVolume;
		CWaterLevel::GetWaterLevel(posLeft.x, posLeft.y, posLeft.z, &waterLevel, true);
		if (posLeft.z - waterLevel < 3.0f &&
			CVisibilityComponents::GetDistanceSquaredFromCamera((RslV3 *)&posLeft) <
				SQR(70.0f * TheCamera.GenerationDistMultiplier)) {
			posLeft.z = waterLevel;
			CParticle::AddParticle(PARTICLE_CAR_SPLASH, posLeft, 0.75f * dirLeft, nil, splashSize + 0.1f, splashColor,
				CGeneral::GetRandomNumberInRange(0.0f, 10.0f), CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1,
				lifeBase + lifeMult * dirLeft.z);
			CParticle::AddParticle(PARTICLE_BOAT_SPLASH, posLeft, dirLeft, nil, splashSize, jetColor,
				CGeneral::GetRandomNumberInRange(0.0f, 0.4f), CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 0,
				lifeBase + lifeMult * dirLeft.z);
			m_pWaterWakeLeft->AddPoint(posLeft, dirLeft, -side);
		}
	}
}

bool
CVehicle::HasOpenSeats()
{
	if (m_vehType == VEHICLE_TYPE_BIKE || m_vehType == VEHICLE_TYPE_BOAT || m_vehType == VEHICLE_TYPE_JETSKI ||
		m_vehType == VEHICLE_TYPE_QUAD || m_vehType == VEHICLE_TYPE_BICYCLE)
		return true;
	if (m_modelIndex == MI_6ATV)
		return true;
	return false;
}

CEntity *
CVehicle::GetEntityOnRope()
{
	CRope *rope = CRopes::FindRope((uint32)this);
	if (rope)
		return rope->m_pAttached;
	return nil;
}

CObject *
CVehicle::GetRopeHook()
{
	CRope *rope = CRopes::FindRope((uint32)this);
	if (rope)
		return rope->m_pHook;
	return nil;
}

int8
CVehicle::ChooseColours()
{
	m_nColourVariation = GetModelInfo()->ChooseVehicleColour(m_currentColour1, m_currentColour2);
	m_nScriptColourSet = -1;
	return m_nColourVariation;
}

float
CVehicle::GetHeightAboveGroundOrWater()
{
	bool found;
	float waterLevel;
	float ground = CWorld::FindGroundZFor3DCoord(GetPosition().x, GetPosition().y, GetPosition().z, &found);
	if (CWaterLevel::GetWaterLevel(GetPosition().x, GetPosition().y, GetPosition().z, &waterLevel, true) &&
		waterLevel > ground)
		ground = waterLevel;
	float height = GetPosition().z - ground;
	if ((GetVehicleType() == VEHICLE_TYPE_HELI || GetVehicleType() == VEHICLE_TYPE_PLANE) && height > 2.0f) {
		CColPoint *point = ((CAutomobile *)this)->m_aWheelColPoints;
		for (int32 i = 0; i < 4; i++, point++)
			point->surfaceB.type = 0;
	}
	return height;
}

// Lifts a wheel that rolls over a ped lying on the ground
void
CVehicle::ProcessWheelOverPeds(const CVector &wheelPos)
{
	if (pDriver == nil || GetStatus() == STATUS_WRECKED || GetStatus() == STATUS_ABANDONED)
		return;
	if (GetUp().z < 0.1f || m_vehType == VEHICLE_TYPE_JETSKI || m_vehType == VEHICLE_TYPE_BOAT)
		return;
	if (!pDriver->IsPlayer() || m_vecMoveSpeed.MagnitudeSqr() < 0.0001f)
		return;
	CVector2D pos(GetPosition().x + wheelPos.x, GetPosition().y + wheelPos.y);
	float force = m_fMass * 0.01f;
	if (m_vehType == VEHICLE_TYPE_CAR)
		force *= 1.5f;
	for (int32 i = 0;; i++) {
		if (i >= pDriver->m_numNearPeds)
			break;
		if (pDriver->m_nearPeds[i]->Dead() || pDriver->m_nearPeds[i]->IsLyingOnGround()) {
			CVector2D dist(
				pos.x - pDriver->m_nearPeds[i]->GetPosition().x, pos.y - pDriver->m_nearPeds[i]->GetPosition().y);
			if (dist.MagnitudeSqr() < 1.0f) {
				ApplyTurnForce(CVector(0.0f, 0.0f, force), wheelPos);
				return;
			}
		}
	}
}

void
CVehicle::SetHandbrake(bool on)
{
	if (GetModelInfo()->m_pHandling->Flags & HANDLING_NO_HANDBRAKE)
		on = false;
	bIsHandbrakeOn = on;
}

void
CVehicle::ChooseRadioStation()
{
	m_nRadioStation = CGeneral::GetRandomNumber() % NUM_RADIOS;
	switch (m_modelIndex) {
	case MI_RCGOBLIN:
	case MI_RCRAIDER: m_nRadioStation = RADIO_OFF; break;
	case MI_ANGEL:
	case MI_FREEWAY:
	case MI_HUNTER: m_nRadioStation = 4; break;
	case MI_CADDY_VC:
	case MI_RCBARON:
	case MI_TOPFUN_VC:
	case MI_RCBANDIT:
	case MI_BAGGAGE: m_nRadioStation = RADIO_OFF; break;
	default: m_nRadioStation = CGeneral::GetRandomNumber() % NUM_RADIOS; break;
	}
	if (m_modelIndex >= 0 && GetModelInfo()->m_sampleData.m_nRadioStation >= 0)
		m_nRadioStation = GetModelInfo()->m_sampleData.m_nRadioStation;
}

void
CVehicle::SetDriverPointer(CPed *driver)
{
	if (pDriver)
		pDriver->CleanUpOldReference((CEntity **)&pDriver);
	pDriver = driver;
	if (pDriver)
		pDriver->RegisterReference((CEntity **)&pDriver);
}

CPed *
CVehicle::GetPassenger(int32 n)
{
	return pPassengers[n];
}

void
CVehicle::SetPassenger(int32 n, CPed *passenger)
{
	if (pPassengers[n])
		pPassengers[n]->CleanUpOldReference((CEntity **)&pPassengers[n]);
	pPassengers[n] = passenger;
	if (pPassengers[n])
		pPassengers[n]->RegisterReference((CEntity **)&pPassengers[n]);
}

int32
CVehicle::GetNumPassengers()
{
	int32 num = 0;
	for (int32 i = 0; i < m_nNumMaxPassengers; i++)
		if (pPassengers[i])
			num++;
	return num;
}

bool CVehicle::bWheelsOnlyCheat; // 0x3D88B8
bool CVehicle::bAllDodosCheat; // 0x3D88BC
bool CVehicle::bCheat3; // 0x3D88C0
bool CVehicle::bCheat4; // 0x3D88C4
bool CVehicle::bAllTaxisHaveNitro; // 0x3D88CC
bool CVehicle::bHoverCheat; // 0x3D88D0
bool CVehicle::bCheat8; // 0x3D88D4
bool CVehicle::bCheat9; // 0x3D88D8
bool CVehicle::bCheat10; // 0x3D88DC
bool CVehicle::bDisableRemoteDetonation; // 0x3D88E0
bool CVehicle::bDisableRemoteDetonationOnContact; // 0x3D88E4
