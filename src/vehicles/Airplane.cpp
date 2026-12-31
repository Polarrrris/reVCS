// CAirplane: the planes that can be flown, new in VCS (0x3F4C68 to 0x3F9D8B, between DamageManager and ResidentList).
// Written from the machine code. The names of the file, of the class, of its functions and of the variables are ours;
// many follow CPlane of San Andreas, which has the same functions
#include "formats.h"
#include "notext.h"
#include "vehicle.h"
#include "plane.h"
#include "heli.h"
#include "handling.h"
#include "ped.h"
#include "playerinfo.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "camera.h"
#include "carctrl.h"
#include "cutscenemgr.h"
#include "fire.h"
#include "shadows.h"
#include "explosion.h"
#include "darkel.h"
#include "stats.h"
#include "object.h"
#include "pad.h"
#include "pools.h"
#include "streaming.h"
#include "game.h"

int32 CAirplane::GenPlane_ModelIndex;  // 0x4CD664
int32 CAirplane::GenPlane_Status = 0;  // 0x48A228: 0 nothing, 1 wait for the model
uint32 CAirplane::GenPlane_LastTimeGenerated = 0; // 0x48A22C
bool CAirplane::GenPlane_Active = true;  // 0x48A230

float fPlane977TailAngle = 0.00015f;  // 0x48A234
int16 HARRIER_NOZZLE_ROTATE_LIMIT = 5000; // 0x48A238
int16 HARRIER_NOZZLE_SWITCH_LIMIT = 3000; // 0x48A23A: from here on it hovers
float PLANE_MIN_PROP_SPEED = 0.05f;  // 0x48A23C
float PLANE_STD_PROP_SPEED = 0.18f;  // 0x48A240
float PLANE_MAX_PROP_SPEED = 0.34f;  // 0x48A244
float PLANE_PROP_ACCEL = 0.01f;   // 0x48A248
float PLANE_GEAR_SPEED = 0.02f;   // 0x48A24C
float HARRIER_NOZZLE_ROTATE_RATE = 25.0f; // 0x48A250
float PLANE_DAMAGE_WAVE_COUNTER_VAR = 0.75f; // 0x48A254
float PLANE_DAMAGE_THROTTLE = 0.2f;  // 0x48A258
float PLANE_DAMAGE_THROTTLE_VAR = 0.8f;  // 0x48A25C
uint32 PLANE_DAMAGE_WAVE_LENGTH = 2500;  // 0x48A260
float PLANE_DAMAGE_YAW = 0.05f;   // 0x48A264
float PLANE_DAMAGE_PITCH = 0.05f;  // 0x48A268
float PLANE_DAMAGE_ROLL = 0.05f;  // 0x48A26C
float HARRIER_HOVER_THROTTLE = 0.25f;  // 0x48A270
float SKIRT_SPEED_MULT = 2.0f;   // 0x48A274
float SKIRT_SPEED_LIMIT = 0.3f;   // 0x48A278
float SKIRT_DAMPING = 0.9f;   // 0x48A27C
float SKIRT_PITCH_LIMIT = 0.1f;   // 0x48A280
float SKIRT_ROLL_LIMIT = 0.1f;   // 0x48A284
float SKIRT_HEIGHT_LIMIT = 1.3f;  // 0x48A288
float PLANE_DAMAGE_THRESHHOLD = 500.0f;  // 0x48A28C
float PLANE_DAMAGE_SCALE_MASS = 10000.0f; // 0x48A290
float PLANE_DAMAGE_DESTROY_THRESHHOLD = 5000.0f; // 0x48A294
CVector vecPlaneUnused(0.0f, 0.45f, 0.0f); // 0x711F60

#define IS_HOVERCRAFT \
	(((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_flags & \
		CVehicleModelInfo::VEHICLE_FLAG_HOVERCRAFT)

CAirplane::CAirplane(int32 id, uint8 CreatedBy) : CAutomobile(id, CreatedBy)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(id);

	m_vehType = VEHICLE_TYPE_PLANE;
	m_fYawInput = 0.0f;
	m_fPitchInput = 0.0f;
	m_fRollInput = 0.0f;
	m_fThrottleInput = 0.0f;
	m_fThrottleInputPrev = 1.0f;
	m_fPropSpeed = 0.0f;
	m_fPropAngle = 0.0f;
	m_fLandingGearStatus = 0.0f;
	m_nStallTime = 0;
	m_fMaxAltitude = 15.0f;
	m_fAltitude = 25.0f;
	m_fMinAltitude = 20.0f;
	m_fCreationHeading = 0.0f;
	m_fPlaneHeading = 0.0f;
	m_fPlaneHeadingPrev = 0.0f;
	m_nForwardZ = 0;
	m_nStartedFlyingTime = 0;
	m_nSteeringFactor = 0;
	m_fEngineSoundFreq = -1.0f;
	if (IS_HOVERCRAFT)
		m_pWakeTrail = new CWakeTrail;
	if (!IS_HOVERCRAFT)
		bDontCollideWithFlyers = true;
	bIsBig = true;

	if (id == MI_HARRIER || id == MI_PLANE_980 || id == MI_PLANE_981) {
		Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_OK);
		Doors[DOOR_FRONT_LEFT].Init(0.0f, DEGTORAD(108.0f), 0, 1);
	} else if (id == MI_PLANE_979) {
		Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_OK);
		Doors[DOOR_FRONT_LEFT].Init(0.0f, -0.75f * PI, 0, 1);
		RslElementSetFlags((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_LF]), 0);
	} else if (id == MI_PLANE_976) {
		Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_OK);
		Doors[DOOR_FRONT_LEFT].Init(0.0f, DEGTORAD(-72.0f), 0, 2);
	} else if (!IS_HOVERCRAFT && id == MI_PLANE_982) {
		Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_OK);
		Doors[DOOR_FRONT_LEFT].Init(0.0f, DEGTORAD(108.0f), 0, 1);
		RslElementSetFlags((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_LB]), 0);
		RslElementSetFlags((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_RB]), 0);
	}

	for (int32 i = 0; i < 4; i++) {
		CVector pos1, pos2;
		mi->GetWheelPosn(i, pos1, false);
		mi->GetWheelPosn(i, pos2, true);
		m_aWheelPosition[i] = m_aWheelPosition[i] - pos1.z + pos2.z;
	}

	m_nDamageWave = 0;
	m_nFiringMultiplier = 16;
	m_nFireMissilePressedTime = 0;
	m_nLastMissileTarget = 0;
	if (GetModelIndex() == MI_HARRIER)
		m_hydraulicState = HARRIER_NOZZLE_ROTATE_LIMIT;

	RslElement *element;
	if (element = (RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_LF]))
		RslElementSetFlags(element, 0);
	if (element = (RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_RF]))
		RslElementSetFlags(element, 0);
	if (element = (RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_LB]))
		RslElementSetFlags(element, 0);
	if (element = (RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_RB]))
		RslElementSetFlags(element, 0);
	SetHandbrake(true);
}

CAirplane::~CAirplane() {}

void
CAirplane::ProcessControl()
{
	if (GetStatus() == STATUS_PLAYER && (GetModelIndex() == MI_PLANE_981 || GetModelIndex() == MI_PLANE_982) &&
		CPad::GetPad(pDriver && pDriver->m_nPedType == PEDTYPE_PLAYER2)->GetLeftShockJustDown())
		m_bSmokeEjectorOn = !m_bSmokeEjectorOn;
	if (m_bSmokeEjectorOn) {
		if (!bEngineOn)
			m_bSmokeEjectorOn = false;
		else if (bIsDrowning)
			m_bSmokeEjectorOn = false;
		else if (!pDriver)
			m_bSmokeEjectorOn = false;
	}

	if (GetModelIndex() == MI_SKIMMER) // it has no wheels
		for (int32 i = 0; i < 4; i++)
			Damage.SetWheelStatus(i, WHEEL_STATUS_MISSING);

	CAutomobile::ProcessControl();

	if (m_pWakeTrail && bIsInWater && m_vecMoveSpeed.Magnitude2D() > 0.05f)
		m_pWakeTrail->AddPoint(this);
	if (m_nStallTime)
		m_nStallTime = 0;
	if (IS_HOVERCRAFT)
		for (int32 i = 0; i < 4; i++)
			m_aWheelState[i] = WHEEL_STATE_NORMAL;
}

void
CAirplane::ProcessControlInputs(uint8 pad)
{
	float speed = DotProduct(m_vecMoveSpeed, GetForward());

	m_fRollInput += (CPad::GetPad(pad)->GetSteeringLeftRight() / 128.0f - m_fRollInput) * 0.2f * CTimer::GetTimeStep();
	m_fRollInput = MinF(1.0f, MaxF(-1.0f, m_fRollInput));
	m_fPitchInput += (CPad::GetPad(pad)->GetSteeringUpDown() / 128.0f - m_fPitchInput) * 0.2f * CTimer::GetTimeStep();
	m_fPitchInput = MinF(1.0f, MaxF(-1.0f, m_fPitchInput));

	if (IS_HOVERCRAFT) {
		m_fYawInput +=
			(CPad::GetPad(pad)->GetSteeringLeftRight() / 128.0f - m_fYawInput) * 0.2f * CTimer::GetTimeStep();
		m_fYawInput = MinF(1.0f, MaxF(-1.0f, m_fYawInput));
	} else {
		float yaw = CPad::GetPad(pad)->GetLookRight();
		if (CPad::GetPad(pad)->GetLookLeft())
			yaw = -1.0f;
		m_fYawInput += (yaw - m_fYawInput) * 0.2f * CTimer::GetTimeStep();
		m_fYawInput = MinF(1.0f, MaxF(-1.0f, m_fYawInput));
	}

	float steer = DEGTORAD(-m_fYawInput);
	m_fSteerAngle = steer * pHandling->fSteeringLock * MaxF(1.0f - speed, 0.1f);
	if (IS_HOVERCRAFT && CPad::GetPad(pad)->GetHandBrake()) {
		m_fSteerAngle *= 1.5f;
		m_fYawInput *= 1.5f;
	}
	m_fThrottleInput = (CPad::GetPad(pad)->GetAccelerate() - CPad::GetPad(pad)->GetBrake()) / 255.0f;

	// Landing gear
	if (CPad::GetPad(pad)->GetLeftShockJustDown() && m_aSuspensionSpringRatio[0] == 1.0f &&
		m_aSuspensionSpringRatio[1] == 1.0f && m_aSuspensionSpringRatio[2] == 1.0f &&
		m_aSuspensionSpringRatio[3] == 1.0f && pFlyingHandling->fGearUpR < 1.0f && GetModelIndex() != MI_RCBARON) {
		if (m_fLandingGearStatus == 0.0f) {
			m_fLandingGearStatus += PLANE_GEAR_SPEED * CTimer::GetTimeStep();
			Damage.m_wheelStatus[0] = WHEEL_STATUS_MISSING;
			Damage.m_wheelStatus[1] = WHEEL_STATUS_MISSING;
			Damage.m_wheelStatus[2] = WHEEL_STATUS_MISSING;
			Damage.m_wheelStatus[3] = WHEEL_STATUS_MISSING;
		} else if (m_fLandingGearStatus == 1.0f)
			m_fLandingGearStatus = -1.0f + PLANE_GEAR_SPEED * CTimer::GetTimeStep();
		else
			m_fLandingGearStatus = -m_fLandingGearStatus;
	} else if (m_fLandingGearStatus < 0.0f) {
		m_fLandingGearStatus += PLANE_GEAR_SPEED * CTimer::GetTimeStep();
		if (m_fLandingGearStatus >= 0.0f)
			SetGearDown();
	} else if (m_fLandingGearStatus > 0.0f && m_fLandingGearStatus < 1.0f) {
		m_fLandingGearStatus += PLANE_GEAR_SPEED * CTimer::GetTimeStep();
		if (m_fLandingGearStatus >= 1.0f)
			SetGearUp();
	}

	// Nozzles
	if (GetModelIndex() == MI_HARRIER && Abs((float)CPad::GetPad(pad)->GetCarGunUpDown()) > 10.0f) {
		int32 state = m_hydraulicState +
			(int16)(CPad::GetPad(pad)->GetCarGunUpDown() * HARRIER_NOZZLE_ROTATE_RATE * CTimer::GetTimeStep() / 128.0f);
		m_hydraulicState = Max(0, state);
		if (m_hydraulicState > HARRIER_NOZZLE_ROTATE_LIMIT)
			m_hydraulicState = HARRIER_NOZZLE_ROTATE_LIMIT;
	}

	SetHandbrake(false);
	m_fGasPedal = 0.0f;
	if (speed > 0.0f && CPad::GetPad(pad)->GetBrake()) {
		if (speed > 0.35f)
			m_fBrakePedal = CPad::GetPad(pad)->GetBrake() * 0.5f / 255.0f;
		else
			m_fBrakePedal = CPad::GetPad(pad)->GetBrake() / 255.0f;
	} else if (m_vecMoveSpeed.Magnitude() < 0.1f && CPad::GetPad(pad)->GetBrake() < 10 &&
		CPad::GetPad(pad)->GetAccelerate() < 10)
		m_fBrakePedal = 0.5f;
	else
		m_fBrakePedal = 0.01f;

	if (CPad::GetPad(pad)->DisablePlayerControls) {
		m_fBrakePedal = 1.0f;
		SetHandbrake(true);
		m_fGasPedal = 0.0f;
		FindPlayerPed()->KeepAreaAroundPlayerClear();

		// slow down immediately
		float moveSpeed = m_vecMoveSpeed.Magnitude();
		if (moveSpeed > 0.28f)
			SetMoveSpeed(m_vecMoveSpeed * (0.28f / moveSpeed));
	}
}

void
CAirplane::ProcessFlight()
{
	if (CTimer::GetTimeStep() <= 0.0f)
		return;

	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	uint32 time = CTimer::GetTimeStep() * 20.0f;
	m_nDamageWave += (uint32)(time *
		CGeneral::GetRandomNumberInRange(1.0f - PLANE_DAMAGE_WAVE_COUNTER_VAR, 1.0f + PLANE_DAMAGE_WAVE_COUNTER_VAR));

	float yaw = m_fYawInput;
	float pitch = m_fPitchInput;
	float roll = m_fRollInput;
	float speed = MinF(m_vecMoveSpeed.Magnitude() * 3.0f, 1.0f);

	// the player loses the control over a plane that burns
	if (m_fHealth < 250.0f && GetStatus() == STATUS_PLAYER) {
		Damage.SetAeroplaneCompStatus(PLANE_STATIC_PROP, 2);
		Damage.SetAeroplaneCompStatus(PLANE_MOVING_PROP, 2);
		yaw += 0.5f;
		if (Abs(Atan2(-rz, uz)) < 0.75f * PI)
			roll += 0.75f;
		if (Abs(Atan2(-rz, uz)) > HALFPI)
			pitch += 0.5f;
	}

	// damaged parts
	if (GetModelIndex() != MI_RCBARON)
		for (int32 i = PLANE_STATIC_PROP; i < NUM_PLANE_NODES; i++) {
			int32 status = Damage.GetAeroplaneCompStatus(i);
			if (!m_aCarNodes[i])
				continue;
			if (status > 0) {
				switch (i) {
				case PLANE_STATIC_PROP:
				case PLANE_MOVING_PROP:
				case PLANE_STATIC_PROP2:
				case PLANE_MOVING_PROP2:
					if (m_fThrottleInput > 0.0f)
						m_fThrottleInput += PLANE_DAMAGE_THROTTLE * status * status * CTimer::GetTimeStep() *
							CGeneral::GetRandomNumberInRange(
								1.0f - PLANE_DAMAGE_THROTTLE_VAR, 1.0f + PLANE_DAMAGE_THROTTLE_VAR) *
							(Sin(m_nDamageWave * TWOPI / PLANE_DAMAGE_WAVE_LENGTH) - 1.0f);
					break;
				case PLANE_RUDDER:
					m_fYawInput *= 1.0f - status * 0.2f;
					{
						float range = PLANE_DAMAGE_YAW;
						m_fYawInput += status * status * speed * CGeneral::GetRandomNumberInRange(-range, range) *
							CTimer::GetTimeStep();
						yaw = m_fYawInput;
					}
					break;
				case PLANE_ELEVATOR_L:
				case PLANE_ELEVATOR_R:
					m_fPitchInput *= 1.0f - status * 0.2f;
					{
						float range = PLANE_DAMAGE_PITCH;
						m_fPitchInput += status * status * speed * CGeneral::GetRandomNumberInRange(-range, range) *
							CTimer::GetTimeStep();
						pitch = m_fPitchInput;
					}
					break;
				case PLANE_AILERON_L:
				case PLANE_AILERON_R:
					m_fRollInput *= 1.0f - status * 0.2f;
					{
						float range = PLANE_DAMAGE_ROLL;
						m_fRollInput += status * status * speed * CGeneral::GetRandomNumberInRange(-range, range) *
							CTimer::GetTimeStep();
						roll = m_fRollInput;
					}
					break;
				case PLANE_GEAR_L:
				case PLANE_GEAR_R:
				case PLANE_MISC_A:
				case PLANE_MISC_B: break;
				}
			}
		}

	if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PLAYER_REMOTE || GetStatus() == STATUS_PHYSICS) {
		// the propeller
		float propSpeed = PLANE_STD_PROP_SPEED;
		if (m_fThrottleInput > 0.0f)
			propSpeed += m_fThrottleInput * (PLANE_MAX_PROP_SPEED - PLANE_STD_PROP_SPEED);
		else if (m_fThrottleInput < 0.0f)
			propSpeed += m_fThrottleInput * (PLANE_STD_PROP_SPEED - PLANE_MIN_PROP_SPEED);
		m_fPropSpeed += (propSpeed - m_fPropSpeed) * PLANE_PROP_ACCEL * CTimer::GetTimeStep();
		if (bIsDrowning) {
			m_fPropSpeed = 0.0f;
			m_fThrottleInput = 0.0f;
			bEngineOn = false;
		}

		if (m_modelIndex == MI_RCBARON) {
			if (!bIsDrowning && bEngineOn)
				FlyingControl(FLIGHT_MODEL_RCPLANE, yaw, pitch, roll, m_fThrottleInput);
		} else if (bEngineOn && (m_fPropSpeed > PLANE_MIN_PROP_SPEED || m_vecMoveSpeed.MagnitudeSqr() > 0.05f)) {
			if (GetModelIndex() == MI_HARRIER && GetStatus() == STATUS_PLAYER &&
				m_hydraulicState >= HARRIER_NOZZLE_SWITCH_LIMIT) {
				// hovers like the Hunter
				tFlyingHandlingData *oldHandling = pFlyingHandling;
				pFlyingHandling = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(MI_HUNTER))->m_pFlyingHandling;
				if (m_fThrottleInput > 0.0f || m_nWheelsOnGround < 4 && !bTouchingWater)
					FlyingControl(FLIGHT_MODEL_HELI, yaw, pitch, -roll, HARRIER_HOVER_THROTTLE * m_fThrottleInput);
				pFlyingHandling = oldHandling;
			} else
				FlyingControl(FLIGHT_MODEL_SEAPLANE, yaw, pitch, roll, m_fThrottleInput);
		}
	} else {
		// nobody flies it: the propeller comes to rest
		if (m_fPropSpeed > CTimer::GetTimeStep() * 0.001f) {
			if (m_fPropSpeed > PLANE_STD_PROP_SPEED)
				m_fPropSpeed -= CTimer::GetTimeStep() * 0.003f;
			else
				m_fPropSpeed -= CTimer::GetTimeStep() * 0.001f;
			m_nStaticFrames = 0;
		} else {
			m_fPropSpeed = 0.0f;
			bEngineOn = false;
		}
	}
}

void
CAirplane::PreRender()
{
	CVector right;
	CMatrix mat;
	CVector pos;
	CVector up;
	CVector forward(0.0f, 1.0f, 0.0f);
	CVector start;
	bool bShowDirections = false;
	RslElement *element = 0;
	RslElement **pElement = &element;
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());

	CVehicle::PreRender();

	if (IS_HOVERCRAFT) {
		DoHoverSuspensionRatios();
		AddDamagedVehicleParticles();
		if (bEngineOn)
			HeliDustGenerate(this, 1.0f, FindPlayerCoors().z, MaxF(16.0f - 4.0f * CTimer::GetTimeStep(), 2.0f));
	}

	if (bVehicleColProcessed)
		for (int32 i = 0; i < 4; i++) {
			float ratio = 1.0f - m_aSuspensionSpringLength[i] / m_aSuspensionLineLength[i];
			ratio = (m_aSuspensionSpringRatio[i] - ratio) / (1.0f - ratio);
			mi->GetWheelPosn(i, pos, true);
			float height = pos.z + pHandling->fSuspensionUpperLimit;
			if (ratio > 0.0f)
				height -= ratio * m_aSuspensionSpringLength[i];
			if (height > m_aWheelPosition[i])
				m_aWheelPosition[i] = height;
			else if (bAddMovingCollisionSpeed && m_nHandlingFlags & VEHICLE_HYDRAULIC_INST)
				m_aWheelPosition[i] = height;
			else
				m_aWheelPosition[i] += (height - m_aWheelPosition[i]) * 0.75f;

			// the wheels of the big plane tilt with the ground
			if (GetModelIndex() == MI_PLANE_977) {
				if (m_aSuspensionSpringRatio[i] < 1.0f)
					m_aWheelRotation[i] = -asinf(ClampR(
						Min(1.0f, MaxR(DotProduct(m_aWheelColPoints[i].normal, GetForward()), -1.0f)), -1.0f, 1.0f));
				else
					m_aWheelRotation[i] *= 0.95f;
			}
		}

	if (GetStatus() == STATUS_ABANDONED) {
		m_fPitchInput *= 0.6f;
		m_fRollInput *= 0.6f;
		m_fYawInput *= 0.6f;
	}

	m_fPropAngle += m_fPropSpeed * CTimer::GetTimeStep();
	while (m_fPropAngle > TWOPI)
		m_fPropAngle -= TWOPI;
	int32 alpha = (1.0f - MinF(2.0f * m_fPropSpeed * 2.546479f, 1.0f)) * 255.0f;

	if ((int32)GetStatus() < STATUS_WRECKED) {
		if (m_aCarNodes[PLANE_RUDDER]) {
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[PLANE_RUDDER]));
			pos = mat.GetPosition();
			mat.SetRotateZ(m_fYawInput * DEGTORAD(40.0f));
			mat.Translate(pos);
			mat.UpdateRW();
			if (IS_HOVERCRAFT && m_aCarNodes[PLANE_MISC_B]) { // the second one
				mat.Attach(RslNodeGetMatrix(m_aCarNodes[PLANE_MISC_B]));
				pos = mat.GetPosition();
				mat.SetRotateZ(m_fYawInput * DEGTORAD(40.0f));
				mat.Translate(pos);
				mat.UpdateRW();
			}
		}
		if (m_aCarNodes[PLANE_AILERON_L]) {
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[PLANE_AILERON_L]));
			pos = mat.GetPosition();
			mat.SetRotateX(m_fPitchInput * DEGTORAD(-30.0f));
			mat.Translate(pos);
			mat.UpdateRW();
		}
		if (m_aCarNodes[PLANE_AILERON_R]) {
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[PLANE_AILERON_R]));
			pos = mat.GetPosition();
			mat.SetRotateX(m_fPitchInput * DEGTORAD(-30.0f));
			mat.Translate(pos);
			mat.UpdateRW();
		}
		if (m_aCarNodes[PLANE_ELEVATOR_R]) {
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[PLANE_ELEVATOR_R]));
			pos = mat.GetPosition();
			mat.SetRotateX(-m_fRollInput * DEGTORAD(25.0f));
			mat.Translate(pos);
			mat.UpdateRW();
		}
		if (m_aCarNodes[PLANE_F_ELEVATOR_R]) {
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[PLANE_F_ELEVATOR_R]));
			pos = mat.GetPosition();
			mat.SetRotateX(-m_fRollInput * DEGTORAD(25.0f));
			mat.Translate(pos);
			mat.UpdateRW();
		}
		if (m_aCarNodes[PLANE_ELEVATOR_L]) {
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[PLANE_ELEVATOR_L]));
			pos = mat.GetPosition();
			mat.SetRotateX(m_fRollInput * DEGTORAD(25.0f));
			mat.Translate(pos);
			mat.UpdateRW();
		}
		if (m_aCarNodes[PLANE_F_ELEVATOR_L]) {
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[PLANE_F_ELEVATOR_L]));
			pos = mat.GetPosition();
			mat.SetRotateX(m_fRollInput * DEGTORAD(25.0f));
			mat.Translate(pos);
			mat.UpdateRW();
		}
	}

	// the propellers: the turning blades fade into a disc
	int32 staticProp = PLANE_STATIC_PROP;
	int32 movingProp = PLANE_MOVING_PROP;
	float direction = 1.0f;
	while (staticProp) {
		if (m_aCarNodes[staticProp]) {
			SetNodeRotation(m_aCarNodes[staticProp], 1, true, 2.0f * direction * m_fPropAngle);
			element = 0;
			RslNodeForAllObjects(m_aCarNodes[staticProp], GetCurrentElementObjectCB, pElement);
			if (element)
				SetComponentElementAlpha(element, alpha);
		}
		if (m_aCarNodes[movingProp]) {
			SetNodeRotation(m_aCarNodes[movingProp], 1, true, -direction * m_fPropAngle);
			element = 0;
			RslNodeForAllObjects(m_aCarNodes[movingProp], GetCurrentElementObjectCB, pElement);
			if (element)
				SetComponentElementAlpha(element, MaxR(150 - alpha, 0));
		}
		if (staticProp == PLANE_STATIC_PROP) {
			staticProp = PLANE_STATIC_PROP2;
			movingProp = PLANE_MOVING_PROP2;
			direction = -1.0f;
		} else
			staticProp = 0;
	}

	//! GUESS: a block that never runs, found to be dead only by the global passes of the compiler. No instruction of it
	//! is left, but the original has room for three more vectors in the frame, sets forward without using it, and has
	//! more expressions when gcse numbers its registers
	if (bShowDirections) {
		right = GetRight();
		up = GetUp();
		forward = GetForward();
		start = GetPosition();
	}

	// the landing gear
	int32 gearAxis = -1;
	int32 miscAxis = -1;
	float gearLAngle = 0.0f;
	float gearRAngle = 0.0f;
	float miscAAngle = 0.0f;
	float miscBAngle = 0.0f;
	switch (GetModelIndex()) {
	case MI_PLANE_980:
		gearAxis = 1;
		gearLAngle = DEGTORAD(-85.0f);
		gearRAngle = DEGTORAD(85.0f);
		break;
	case MI_PLANE_979:
	case MI_PLANE_975:
		gearAxis = 1;
		miscAxis = 0;
		gearLAngle = DEGTORAD(-85.0f);
		gearRAngle = DEGTORAD(85.0f);
		miscAAngle = DEGTORAD(130.0f);
		break;
	case MI_HARRIER:
		gearAxis = 0;
		miscAxis = 0;
		gearLAngle = DEGTORAD(-90.0f);
		gearRAngle = DEGTORAD(-90.0f);
		miscAAngle = DEGTORAD(-80.0f);
		miscBAngle = DEGTORAD(130.0f);
		break;
	case MI_PLANE_977:
		gearAxis = 0;
		miscAxis = 0;
		gearLAngle = gearRAngle = DEGTORAD(130.0f);
		miscAAngle = DEGTORAD(-130.0f);
		break;
	case MI_PLANE_976:
		gearAxis = 0;
		gearLAngle = gearRAngle = DEGTORAD(75.0f);
		break;
	}
	if (gearAxis >= 0) {
		SetNodeRotation(m_aCarNodes[PLANE_GEAR_L], gearAxis, true, Abs(m_fLandingGearStatus) * gearLAngle);
		SetNodeRotation(m_aCarNodes[PLANE_GEAR_R], gearAxis, true, Abs(m_fLandingGearStatus) * gearRAngle);
	}
	if (miscAxis > -1)
		SetNodeRotation(m_aCarNodes[PLANE_MISC_A], miscAxis, true, Abs(m_fLandingGearStatus) * miscAAngle);
	if (miscAxis > -1 && miscBAngle > 0.0f)
		SetNodeRotation(m_aCarNodes[PLANE_MISC_B], miscAxis, true, Abs(m_fLandingGearStatus) * miscBAngle);

	if (GetModelIndex() == MI_PLANE_977)
		SetNodeRotation(m_aCarNodes[PLANE_MISC_B], 0, true, fPlane977TailAngle * m_hydraulicState);
	else if (GetModelIndex() == MI_HARRIER) {
		float angle = m_hydraulicState * HALFPI / HARRIER_NOZZLE_ROTATE_LIMIT;
		SetNodeRotation(m_aCarNodes[CAR_WHEEL_LM], 0, true, angle);
		SetNodeRotation(m_aCarNodes[CAR_WHEEL_RM], 0, true, angle);
		if (bEngineOn && m_hydraulicState >= HARRIER_NOZZLE_SWITCH_LIMIT)
			HeliDustGenerate(this, 2.0f, FindPlayerCoors().z, MaxF(16.0f - 4.0f * CTimer::GetTimeStep(), 2.0f));
	} else if (IS_HOVERCRAFT && m_aCarNodes[PLANE_MISC_A]) {
		// the skirt of the hovercraft follows the speed and the four corners
		CColModel *colModel = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->GetColModel();
		CVector wheelPos;
		mi->GetWheelPosn(0, wheelPos, false);
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[PLANE_MISC_A]));
		mat.GetUp().y = MaxF(
			MinF(SKIRT_SPEED_MULT * DotProduct(GetMoveSpeed(), GetForward()), SKIRT_SPEED_LIMIT), -SKIRT_SPEED_LIMIT);
		mat.GetUp().x = MaxF(
			MinF(SKIRT_SPEED_MULT * DotProduct(GetMoveSpeed(), GetRight()), SKIRT_SPEED_LIMIT), -SKIRT_SPEED_LIMIT);
		float damping = Pow(SKIRT_DAMPING, CTimer::GetTimeStep());
		float pitch = (m_aWheelPosition[0] - m_aWheelPosition[1] + (m_aWheelPosition[2] - m_aWheelPosition[3])) * 0.5f;
		pitch /= (colModel->lines[0].p0.y - colModel->lines[1].p0.y);
		if (pitch > SKIRT_PITCH_LIMIT)
			pitch = SKIRT_PITCH_LIMIT;
		else if (pitch < -SKIRT_PITCH_LIMIT)
			pitch = -SKIRT_PITCH_LIMIT;
		mat.GetForward().z = damping * mat.GetForward().z + (1.0f - damping) * pitch;
		float roll = (m_aWheelPosition[2] - m_aWheelPosition[0] + (m_aWheelPosition[3] - m_aWheelPosition[1])) * 0.5f;
		roll /= (colModel->lines[3].p0.x - colModel->lines[1].p0.x);
		if (roll > SKIRT_ROLL_LIMIT)
			roll = SKIRT_ROLL_LIMIT;
		else if (roll < -SKIRT_ROLL_LIMIT)
			roll = -SKIRT_ROLL_LIMIT;
		mat.GetRight().z = damping * mat.GetRight().z + (1.0f - damping) * roll;
		float height = (m_aWheelPosition[0] + m_aWheelPosition[2] + m_aWheelPosition[1] + m_aWheelPosition[3]) * 0.25f;
		height = 1.0f - (height - wheelPos.z) / (mi->m_wheelScale * 0.5f);
		if (height > SKIRT_HEIGHT_LIMIT)
			height = SKIRT_HEIGHT_LIMIT;
		mat.GetUp().z = damping * mat.GetUp().z + (1.0f - damping) * height;
		mat.UpdateRW();
	}

	if (IS_HOVERCRAFT)
		CShadows::StoreShadowForVehicle(this, VEH_SHD_TYPE_CAR);
	else if (GetModelIndex() == MI_PLANE_975 || GetModelIndex() == MI_PLANE_977)
		CShadows::StoreShadowForVehicle(this, (VEH_SHD_TYPE)5);
	else
		CShadows::StoreShadowForVehicle(this, VEH_SHD_TYPE_SEAPLANE);
}

void
CAirplane::Render()
{
	m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 3000;
	((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))
		->SetVehicleColour(m_currentColour1, m_currentColour2);
	CEntity::Render();
}

void
CAirplane::Fix()
{
	Damage.ResetDamageStatus();
	if (HasNoDoors()) {
		Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_MISSING);
		Damage.SetDoorStatus(DOOR_FRONT_RIGHT, DOOR_STATUS_MISSING);
		Damage.SetDoorStatus(DOOR_REAR_LEFT, DOOR_STATUS_MISSING);
		Damage.SetDoorStatus(DOOR_REAR_RIGHT, DOOR_STATUS_MISSING);
	}
	bIsDamaged = false;
}

void
CAirplane::SetupDamageAfterLoad()
{
	bIsDamaged = false;
}

void
CAirplane::VehicleDamage(
	float impulse, uint16 damagedPiece, CEntity *culprit, CVector *from, CVector *to, eWeaponType weapon)
{
	int8 result; // not used
	bool byWeapon = false;
	float particleMult = 0.333f;
	float threshold = PLANE_DAMAGE_THRESHHOLD;
	float destroyThreshold = PLANE_DAMAGE_DESTROY_THRESHHOLD;

	if (IS_HOVERCRAFT) {
		CAutomobile::VehicleDamage(impulse, damagedPiece, culprit, from, to, weapon);
		return;
	}
	if (!bCanBeDamaged)
		return;
	//! @bug nothing sets this flag, bOnlyDamagedByPlayer was meant (CAutomobile, CBoat): the script command has no
	//! effect
	if (GetStatus() != STATUS_PLAYER && bPhysInvulnerable) {
		CEntity *pPed = m_pDamageEntity;
		if (pPed != FindPlayerPed()) {
			CEntity *pVehicle = m_pDamageEntity;
			if (pVehicle != FindPlayerVehicle())
				return;
		}
	}

	if (impulse == 0.0f) {
		// a collision
		from = &m_vecLastDamagePos;
		particleMult = 1.0f;
		float massRatio = m_fMass / PLANE_DAMAGE_SCALE_MASS;
		impulse = m_fDamageImpulse;
		culprit = m_pDamageEntity;
		destroyThreshold *= massRatio;
		threshold *= MaxF(massRatio, 1.0f);
		if (impulse <= 0.0f)
			return;
		//! @bug nothing sets this flag, bCollisionProof was meant
		if (bPhysCollisionProof)
			return;
		if (culprit && culprit->IsPed())
			return;
	} else {
		result = false;
		if (!CanBeHurtBy(culprit, weapon, &result))
			return;
		if (weapon != WEAPONTYPE_ROCKET && weapon != 52 && weapon != 51 && weapon != WEAPONTYPE_EXPLOSION)
			return;
		byWeapon = true;
		impulse = 0.0f;
	}

	float damage = impulse * pHandling->GetCollisionDamageMultiplier();
	float oldHealth = m_fHealth;
	if (this == FindPlayerVehicle()) {
		if (!bTakeLessDamage)
			m_fHealth -= damage / 2.0f;
		else
			m_fHealth -= damage / 6.0f;
	} else if (!bTakeLessDamage) {
		CEntity *pOther = m_pDamageEntity;
		if (pOther && pOther == FindPlayerVehicle())
			m_fHealth -= damage / 1.5f;
		else
			m_fHealth -= damage / 4.0f;
	} else
		m_fHealth -= damage / 12.0f;
	if (m_fHealth <= 0.0f && oldHealth > 0.0f)
		m_fHealth = 1.0f;

	if (impulse > destroyThreshold || m_fHealth <= 1.0f && oldHealth > 0.0f) {
		BlowUpCar(pDriver, false);
		return;
	}
	if ((impulse > threshold || byWeapon) && GetStatus() != STATUS_WRECKED && m_fMass > 1000.0f) {
		// the nearest part is damaged
		CVector localPos = *from - GetPosition();
		localPos = Multiply3x3(localPos, GetMatrix());
		CVector nodePos;
		float nearestDist = 1000.0f;
		int32 nearest = -1;
		for (int32 i = PLANE_STATIC_PROP; i < NUM_PLANE_NODES; i++)
			if (m_aCarNodes[i]) {
				nodePos = CVector(RslNodeGetMatrix(m_aCarNodes[i])->pos);
				float distSq = (nodePos - localPos).MagnitudeSqr();
				if (distSq < SQR(nearestDist)) {
					nearest = i;
					nearestDist = Sqrt(distSq);
				}
			}
		if (nearest < 0)
			return;
		if (nearest == PLANE_RUDDER && CGeneral::GetRandomTrueFalse()) {
			if (m_aCarNodes[PLANE_ELEVATOR_L] && CGeneral::GetRandomTrueFalse())
				nearest = PLANE_ELEVATOR_L;
			else if (m_aCarNodes[PLANE_ELEVATOR_R])
				nearest = PLANE_ELEVATOR_R;
		}
		if (Damage.ProgressAeroplaneDamage(nearest)) {
			if (Damage.GetAeroplaneCompStatus(nearest) == 1 && nearest >= PLANE_RUDDER && nearest < PLANE_MISC_A)
				;
			else if (Damage.GetAeroplaneCompStatus(nearest) == 2)
				SetComponentVisibility(m_aCarNodes[nearest], 2);
		}
		dmgDrawCarCollidingParticles(*from, impulse * particleMult);
		nodePos = CVector(RslNodeGetMatrix(m_aCarNodes[nearest])->pos);
	}
}

void
CAirplane::SetGearUp()
{
	m_fLandingGearStatus = 1.0f;
	m_fAirResistance = pFlyingHandling->fGearUpR * (pHandling->fDragMult * 0.0005f);
	Damage.m_wheelStatus[0] = WHEEL_STATUS_MISSING;
	Damage.m_wheelStatus[1] = WHEEL_STATUS_MISSING;
	Damage.m_wheelStatus[2] = WHEEL_STATUS_MISSING;
	Damage.m_wheelStatus[3] = WHEEL_STATUS_MISSING;
}

void
CAirplane::SetGearDown()
{
	m_fLandingGearStatus = 0.0f;
	m_fAirResistance = pHandling->fDragMult * 0.0005f;
	Damage.m_wheelStatus[0] = WHEEL_STATUS_OK;
	Damage.m_wheelStatus[1] = WHEEL_STATUS_OK;
	Damage.m_wheelStatus[2] = WHEEL_STATUS_OK;
	Damage.m_wheelStatus[3] = WHEEL_STATUS_OK;
}

void
CAirplane::FindPlaneCreationCoors(CVector *pos, CVector *dest, float *heading, float *height, bool bigPlane)
{
	int32 i = 0;
	float distance, minHeight;
	if (bigPlane) {
		distance = 340.0f;
		minHeight = 200.0f;
	} else {
		distance = 140.0f;
		minHeight = 25.0f;
	}

	bool found = false;
	while (!found && i < 500) {
		float angle = DEGTORAD(CGeneral::GetRandomNumber() % 360);
		*pos = FindPlayerCoors();
		*height = minHeight + (CGeneral::GetRandomNumber() & 0xF) + i;
		pos->x += distance * Cos(angle);
		pos->y += distance * Sin(angle);
		pos->z += *height;

		*dest = FindPlayerCoors();
		*dest += TheCamera.GetForward() * ((CGeneral::GetRandomNumber() & 0x1F) + 20.0f);
		dest->z += *height;
		*heading = CGeneral::GetATanOfXY(dest->x - pos->x, dest->y - pos->y);

		CVector end = *dest + (*dest - *pos);
		CWorld::AdvanceCurrentScanCode();
		//! GUESS: unused, the frame has 48 bytes for it, the type is a guess
		CColBox box;
		CColSphere sphere;
		sphere.Set(15.0f, *pos, 0, 0);
		if (CWorld::GetIsLineOfSightClear(*pos, end, true, false, false, false, false, false, false, false))
			found = true;
		else
			i += 10;
	}
	*height += 20.0f;
	dest->z += 20.0f;
}

int32
CAirplane::CountPlanesAndHelis()
{
	int32 n = 0;
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CVehicle *veh = pool->GetSlot(i);
		if (veh && (veh->GetVehicleType() == VEHICLE_TYPE_HELI || veh->GetVehicleType() == VEHICLE_TYPE_PLANE))
			n++;
	}
	return n;
}

bool
CAirplane::AreWeInNoPlaneZone()
{
	CVector pos = TheCamera.GetPosition();
	if ((pos - CVector(-1073.0f, -675.0f, 50.0f)).Magnitude() < 200.0f)
		return true;
	if (pos.x > -2743.0f && pos.x < -2626.0f && pos.y > 1300.0f && pos.y < 2200.0f)
		return true;
	if (pos.x > -1668.0f && pos.x < -1122.0f && pos.y > 541.0f && pos.y < 1118.0f)
		return true;
	return false;
}

bool
CAirplane::AreWeInNoBigPlaneZone()
{
	CVector pos = TheCamera.GetPosition();
	if ((pos - CVector(1522.0f, -1237.0f, 0.0f)).Magnitude2D() < 800.0f)
		return true;
	if ((pos - CVector(-1836.0f, 659.0f, 0.0f)).Magnitude2D() < 800.0f)
		return true;
	return false;
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline bool
PlaneGenerationIdle()
{
	return CAirplane::GenPlane_Status == 0;
}

void
CAirplane::DoPlaneGenerationAndRemoval()
{
	if ((CTimer::GetFrameCounter() & 31) != 30)
		return;
	if (!GenPlane_Active)
		return;

	int32 numPlanes = CountPlanesAndHelis();
	switch (GenPlane_Status) {
	case 0:
		if (CGame::currArea == AREA_MAIN_MAP && numPlanes < 5 && !AreWeInNoPlaneZone() &&
			!CCutsceneMgr::Instance()->IsCutsceneProcessing()) {
			// the army sends one after a wanted player in the air
			if (FindPlayerPed()->m_Wanted.m_nWantedLevel >= 4 && FindPlayerVehicle() &&
				(FindPlayerVehicle()->GetVehicleType() == VEHICLE_TYPE_PLANE ||
					FindPlayerVehicle()->GetVehicleType() == VEHICLE_TYPE_HELI) &&
				FindPlayerVehicle()->GetModelIndex() != MI_PLANE_975 &&
				FindPlayerVehicle()->GetModelIndex() != MI_PLANE_977 &&
				CTimer::GetTimeInMilliseconds() > GenPlane_LastTimeGenerated + 60000) {
				int32 numAttacking = 0;
				CVehiclePool *pool = CPools::GetVehiclePool();
				int32 i = pool->GetSize();
				while (i--) {
					CVehicle *veh = pool->GetSlot(i);
					if (veh && veh->AutoPilot.GetCarMission() == MISSION_PLANE_ATTACKPLAYER)
						numAttacking++;
				}
				if (numAttacking <= 0 || numAttacking < 2 && FindPlayerPed()->m_Wanted.m_nWantedLevel >= 5) {
					GenPlane_ModelIndex = MI_HARRIER;
					GenPlane_Status = 1;
				}
			}

			if (numPlanes < 1) {
				if (PlaneGenerationIdle() &&
					!(FindPlayerVehicle() &&
						(FindPlayerVehicle()->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
							FindPlayerVehicle()->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE)) &&
					CTimer::GetTimeInMilliseconds() > GenPlane_LastTimeGenerated + 120000) {
					switch (CGeneral::GetRandomNumber() & 7) {
					case 0:
					case 1:
					case 2:
					case 7: GenPlane_ModelIndex = MI_PLANE_980; break;
					case 3:
					case 4: GenPlane_ModelIndex = MI_PLANE_981; break;
					case 5:
					case 6: GenPlane_ModelIndex = MI_PLANE_974; break;
					}
					GenPlane_Status = 1;
				}
				if (PlaneGenerationIdle() && CTimer::GetTimeInMilliseconds() > GenPlane_LastTimeGenerated + 350000) {
					GenPlane_Status = 1;
					GenPlane_ModelIndex = MI_POLMAV;
				}
				if (GenPlane_Status == 0 && CTimer::GetTimeInMilliseconds() > GenPlane_LastTimeGenerated + 200000 &&
					!AreWeInNoBigPlaneZone() &&
					!(FindPlayerVehicle() &&
						(FindPlayerVehicle()->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
							FindPlayerVehicle()->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE))) {
					switch (CGeneral::GetRandomNumber() & 1) {
					case 0: GenPlane_ModelIndex = MI_PLANE_975; break;
					case 1: GenPlane_ModelIndex = MI_PLANE_977; break;
					}
					GenPlane_Status = 1;
				}
			}
		} else
			GenPlane_LastTimeGenerated = CTimer::GetTimeInMilliseconds();
		break;

	case 1:
		if (!CStreaming::HasModelLoaded(GenPlane_ModelIndex)) {
			CStreaming::RequestModel(GenPlane_ModelIndex, STREAMFLAGS_DEPENDENCY, "Plane");
			return;
		}
		CVector pos, dest;
		if (GenPlane_ModelIndex == MI_POLMAV) {
			float heading, height;
			FindPlaneCreationCoors(&pos, &dest, &heading, &height, false);
			CHeli *heli = new CHeli(GenPlane_ModelIndex, RANDOM_VEHICLE);
			heli->SetPosition(pos);
			SetRotationFromHeading(heli->GetMatrix(), heading);
			CCarCtrl::JoinCarWithRoadSystem(heli);
			heli->m_aWheelSpeed[1] = 0.22f;
			heli->SetStatus(STATUS_PHYSICS);
			CWorld::Add(heli);
			heli->AutoPilot.SetCarMission(MISSION_32);
			heli->m_fCreationHeading = heading;
			heli->m_fTargetHeight = height;
			heli->m_fMinHeightAboveGround = height;
			heli->SetMoveSpeed(Cos(heading) / 1.5f, Sin(heading) / 1.5f, 0.0f);
			heli->bNeverUseSmallerRemovalRange = true;
			heli->m_nExtendedRemovalRange = 240;
			heli->AutoPilot.SetCruiseSpeed(50);
			if (!heli->bEngineBroken)
				heli->SetEngineOn(true);
			else
				heli->SetEngineOn(false);
			CGeneral::GetRandomNumber();
		} else {
			bool bigPlane = GenPlane_ModelIndex == MI_PLANE_975 || GenPlane_ModelIndex == MI_PLANE_977;
			float heading, height;
			FindPlaneCreationCoors(&pos, &dest, &heading, &height, bigPlane);
			CAirplane *plane = new CAirplane(GenPlane_ModelIndex, RANDOM_VEHICLE);
			plane->SetPosition(pos);
			plane->m_fCreationHeading = heading;
			SetRotationFromHeading(plane->GetMatrix(), heading);
			CCarCtrl::JoinCarWithRoadSystem(plane);
			plane->SetStatus(STATUS_PHYSICS);
			CWorld::Add(plane);
			plane->AutoPilot.SetCarMission(MISSION_PLANE_FLYPAST);
			plane->m_fPlaneHeading = heading;
			plane->m_fPlaneHeadingPrev = heading;
			plane->m_fMaxAltitude = height;
			plane->m_fMinAltitude = height;
			plane->SetMoveSpeed(Cos(heading) / 1.5f, Sin(heading) / 1.5f, 0.0f);
			plane->bNeverUseSmallerRemovalRange = true;
			if (bigPlane || GenPlane_ModelIndex == MI_HARRIER) {
				plane->m_nExtendedRemovalRange = 360;
				if (bigPlane)
					plane->bUsesCollision = false;
			} else
				plane->m_nExtendedRemovalRange = 150;
			if (GenPlane_ModelIndex == MI_HARRIER) {
				plane->m_hydraulicState = 0;
				plane->AutoPilot.SetCarMission(MISSION_PLANE_ATTACKPLAYER);
			}
			plane->SetGearUp();
			if (!plane->bEngineBroken)
				plane->SetEngineOn(true);
			else
				plane->SetEngineOn(false);
			CStreaming::SetModelIsDeletable(GenPlane_ModelIndex);
			CStreaming::SetModelTexListIsDeletable(GenPlane_ModelIndex);
		}
		GenPlane_Status = 0;
		GenPlane_LastTimeGenerated = CTimer::GetTimeInMilliseconds();
		break;
	}
}

void
CAirplane::BlowUpCar(CEntity *culprit, bool unk)
{
	if (!bCanBeDamaged)
		return;

	// an AI pilot loses control first
	if (GetStatus() != STATUS_PLAYER && AutoPilot.GetCarMission() != MISSION_PLANE_OUTOFCONTROL &&
		GetModelIndex() != MI_RCBARON) {
		AutoPilot.SetCarMission(MISSION_PLANE_OUTOFCONTROL);
		m_fHealth = 0.0f;
		return;
	}

	if (culprit == FindPlayerPed() || culprit == FindPlayerVehicle()) {
		CWorld::Players[CWorld::PlayerInFocus].m_nHavocLevel += 20;
		CWorld::Players[CWorld::PlayerInFocus].m_fMediaAttention += 10.0f;
		CStats::PropertyDestroyed += CGeneral::GetRandomNumber() % 6000 + 4000;
	}

	if (GetStatus() == STATUS_PLAYER) {
		bIsVisible = false;
		bUsesCollision = false;
		GetMoveSpeed().x = GetMoveSpeed().y = GetMoveSpeed().z = 0.0f;
		m_vecTurnSpeed.x = m_vecTurnSpeed.y = m_vecTurnSpeed.z = 0.0f;
	}
	SetStatus(STATUS_WRECKED);
	bRenderScorched = true;
	m_nTimeOfDeath = CTimer::GetTimeInMilliseconds();
	Damage.FuckCarCompletely();

	if (m_modelIndex != MI_RCBARON) {
		SetBumperDamage(CAR_BUMP_FRONT, VEHBUMPER_FRONT);
		SetBumperDamage(CAR_BUMP_REAR, VEHBUMPER_REAR);
		SetDoorDamage(CAR_BONNET, DOOR_BONNET);
		SetDoorDamage(CAR_BOOT, DOOR_BOOT);
		SetDoorDamage(CAR_DOOR_LF, DOOR_FRONT_LEFT);
		SetDoorDamage(CAR_DOOR_RF, DOOR_FRONT_RIGHT);
		SetDoorDamage(CAR_DOOR_LR, DOOR_REAR_LEFT);
		SetDoorDamage(CAR_DOOR_RR, DOOR_REAR_RIGHT);
		SpawnFlyingComponent(CAR_WHEEL_LF, COMPGROUP_WHEEL);
		if (m_aCarNodes[CAR_WHEEL_LF]) {
			RslElement *element = 0;
			RslNodeForAllObjects(m_aCarNodes[CAR_WHEEL_LF], GetCurrentElementObjectCB, &element);
			if (element)
				RslElementSetFlags(element, 0);
		}
	}

	m_fHealth = 0.0f;
	m_nBombTimer = 0;
	m_bombType = CARBOMB_NONE;

	TheCamera.CamShake(0.4f, GetPosition().x, GetPosition().y, GetPosition().z);

	// kill driver and passengers
	CVector pos = GetPosition();
	KillPedsInVehicle(culprit);

	unk_2C2 = 0;
	bEngineOn = false;
	bLightsOn = false;
	m_bSirenOrAlarm = false;
	m_bSmokeEjectorOn = false;
	SetTaxiLight(false);
	if (bIsAmbulanceOnDuty) {
		bIsAmbulanceOnDuty = false;
		CCarCtrl::NumAmbulancesOnDuty--;
	}
	if (bIsFireTruckOnDuty) {
		bIsFireTruckOnDuty = false;
		CCarCtrl::NumFiretrucksOnDuty--;
	}
	ChangeLawEnforcerState(false);

	gFireManager.StartFire(this, culprit, 0.8f, true, true);
	CDarkel::RegisterCarBlownUpByPlayer(this);
	if (GetModelIndex() == MI_RCBARON)
		CExplosion::AddExplosion(this, culprit, EXPLOSION_RC, GetPosition(), 0, true, true, false);
	else
		CExplosion::AddExplosion(this, culprit, EXPLOSION_HELI, GetPosition(), 0, true, true, false);
}

bool
CAirplane::IsDoorMissing(eDoors door)
{
	uint8 status = Damage.GetDoorStatus(door);
	return status == DOOR_STATUS_MISSING;
}

bool
CAirplane::CanPedJumpOutCar()
{
	if (IS_HOVERCRAFT)
		return m_vecMoveSpeed.Magnitude2D() > 0.3f;
	if (GetUp().z < 0.3f)
		return false;
	if (GetHeightAboveGroundOrWater() > 50.0f)
		return false;
	return true;
}
