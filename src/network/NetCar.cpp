// The cars of the other players in a network game: state, queue of the states, and what stands in the world for it
// (0x361A50 to 0x3657BB, new in VCS, a remainder of the PSP version); see NetAirplane.cpp. All names ours
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "netped.h"
#include "vehicle.h"
#include "modelinfo.h"
#include "handling.h"
#include "damagemanager.h"
#include "collision.h"
#include "object.h"
#include "modelindices.h"
#include "visibility.h"
#include "streaming.h"
#include "world.h"
#include "timer.h"
#include "stl.h"
#include "rsl.h"
#include "particle.h"
#include "skidmarks.h"
#include "surface.h"
#include "camera.h"

// the same as in Automobile.cpp
static float fNetSpeedMult[] = { 0.8f, 0.75f, 0.85f, 0.9f, 0.85f, 0.85f };
static CVector vecNET_DAMAGE_ENGINE_POS_BIG(-0.5f, -0.3f, 0.0f);
static CVector vecNET_DAMAGE_ENGINE_POS_SMALL(-0.1f, -0.1f, 0.0f);
static float fDamagePosSpeedShift = 0.4f;

RslObject *GetCurrentElementObjectCB(RslObject *object, void *data);

inline tNetDamage::tNetDamage(CDamageManager &damage)
{
	m_fWheelDamageEffect = damage.m_fWheelDamageEffect;
	m_lightStatus = damage.m_lightStatus;
	m_panelStatus = damage.m_panelStatus;
	_STL::copy(damage.m_wheelStatus, End(damage.m_wheelStatus), m_wheelStatus);
	_STL::copy(damage.m_doorStatus, End(damage.m_doorStatus), m_doorStatus);
}

cNetCarState::cNetCarState() {}

cNetCarState::cNetCarState(CAutomobile *car) : cNetFourWheelerState(car), m_damage(car->Damage)
{
	m_fCarGunLR = car->m_fCarGunLR;
}

cNetCarStates::cNetCarStates() { m_pNetEntity = new CNetCar(this); }

cNetCarStates::cNetCarStates(CAutomobile *car)
{
	m_pNetEntity = new CNetCar(this);
	cNetFourWheelerStates::InitModel();
	m_fTraction = car->m_fTraction;
	memcpy(m_aSuspensionLineLength, car->m_aSuspensionLineLength, sizeof(m_aSuspensionLineLength));
	memcpy(m_aSuspensionSpringLength, car->m_aSuspensionSpringLength, sizeof(m_aSuspensionSpringLength));
	InitDamage();
	AddState(GetTime(), new cNetCarState(car));
	for (int32 i = 0; i < 4; i++)
		m_aSuspensionSpringRatio[i] = ((cNetCarState *)Get())->m_aSuspensionSpringRatio[i];
}

void
cNetCarStates::SetTime(tNetTime t)
{
	cNetFourWheelerStates::SetTime(t);
	for (int32 i = 0; i < 4; i++)
		m_aSuspensionSpringRatio[i] = ((cNetCarState *)Get())->m_aSuspensionSpringRatio[i];
}

void
cNetCarStates::InitDamage()
{
	tHandlingData *handling =
		((CVehicleModelInfo *)CModelInfo::GetModelInfo(m_pNetEntity->GetModelIndex()))->m_pHandling;
	if (handling->aModelFlags[1] & HANDLING_NO_DOORS >> 8) {
		m_damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_MISSING);
		m_damage.SetDoorStatus(DOOR_FRONT_RIGHT, DOOR_STATUS_MISSING);
		m_damage.SetDoorStatus(DOOR_REAR_LEFT, DOOR_STATUS_MISSING);
		m_damage.SetDoorStatus(DOOR_REAR_RIGHT, DOOR_STATUS_MISSING);
	}
}

// the second half is CAutomobile::SetupSuspensionLines
void
cNetCarStates::FindNodes()
{
	cNetFourWheelerStates::FindNodes();
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_pNetEntity->GetModelIndex());
	InitDoors();
	InitDamage();

	CColModel *colModel = mi->GetColModel();
	if (colModel->lines == nil) {
		colModel->numLines = 4;
		colModel->lines = (CColLine *)cMainMemoryManager::Instance()->Allocate(4 * sizeof(CColLine)); // no constructors
	}
	tHandlingData *handling = mi->m_pHandling;
	for (int32 i = 0; i < 4; i++) {
		CVector posn;
		mi->GetWheelPosn(i, posn, false);
		posn.z += handling->fSuspensionUpperLimit;
		colModel->lines[i].p0 = posn;
		float upper = handling->fSuspensionUpperLimit;
		float lower = handling->fSuspensionLowerLimit;
		posn.z += lower - upper - mi->m_wheelScale * 0.5f;
		colModel->lines[i].p1 = posn;
		m_aSuspensionSpringLength[i] = handling->fSuspensionUpperLimit - handling->fSuspensionLowerLimit;
		m_aSuspensionLineLength[i] = colModel->lines[i].p0.z - colModel->lines[i].p1.z;
	}
	float radius = m_aSuspensionSpringLength[0];
	radius *= (1.0f - 1.0f / (4.0f * handling->fSuspensionForceLevel));
	float heightAboveRoad = radius - colModel->lines[0].p0.z + mi->m_wheelScale * 0.5f;

	if (colModel->boundingBox.min.z > colModel->lines[0].p1.z)
		colModel->boundingBox.min.z = colModel->lines[0].p1.z;
	float minRadius = colModel->boundingBox.min.Magnitude();
	float maxRadius = colModel->boundingBox.max.Magnitude();
	radius = MaxF(maxRadius, minRadius);
	if (colModel->boundingSphere.radius < radius)
		colModel->boundingSphere.radius = radius;

	if (handling->Flags & HANDLING_FORCE_GROUND_CLEARANCE) {
		float minZ = 0.25f - heightAboveRoad;
		for (int32 i = 0; i < colModel->numSpheres; i++) {
			if (colModel->spheres[i].center.z - colModel->spheres[i].radius < minZ) {
				if (colModel->spheres[i].radius > 0.4f)
					colModel->spheres[i].radius = MaxF(colModel->spheres[i].center.z - minZ, 0.4f);
				colModel->spheres[i].center.z = minZ + colModel->spheres[i].radius;
			}
		}
	}

	tHandlingData *handling2 = mi->m_pHandling;
	m_handlingFlags = handling2->Flags;
	if (handling2->ModelFlags & HANDLING_IS_HELI) {
		RslElementSetFlags((RslElement *)GetFirstObject(m_aNodes[CAR_WHEEL_LF]), 0);
		RslElementSetFlags((RslElement *)GetFirstObject(m_aNodes[CAR_WHEEL_RF]), 0);
		RslElementSetFlags((RslElement *)GetFirstObject(m_aNodes[CAR_WHEEL_LB]), 0);
		RslElementSetFlags((RslElement *)GetFirstObject(m_aNodes[CAR_WHEEL_RB]), 0);
	}
}

void
CNetCar::Render()
{
}

//! GUESS: nothing but the fetch of the state is left of it; the block behind it in PreRender is deleted, but it
//! separates the code before and after
inline bool
AddWheelDirtAndWater(CColPoint &colpoint, int32 drawParticles)
{
	return false;
}
void
CNetCar::PreRender()
{
	CNetFourWheeler::PreRender();

	cNetCarState *state = (cNetCarState *)GetStates()->FindAt(GetStates()->GetTime() - gNetGame.m_delay);
	CMatrix mat;
	CVector pos;
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());

	if (GetModelIndex() == MI_RHINO) {
		mat.Attach(RslNodeGetMatrix(((cNetCarStates *)GetStates())->m_aNodes[CAR_WINDSCREEN]));
		pos = mat.GetPosition();
		mat.SetRotateZ(state->m_fCarGunLR);
		mat.Scale(mi->m_wheelScale);
		mat.Translate(pos);
		mat.UpdateRW();
	}

	UpdateWheels(state, mi);

	((cNetCarStates *)GetStates())->SetPanelDamage(state, CAR_WING_LF, VEHPANEL_FRONT_LEFT);
	((cNetCarStates *)GetStates())->SetPanelDamage(state, CAR_WING_RF, VEHPANEL_FRONT_RIGHT);
	((cNetCarStates *)GetStates())->SetPanelDamage(state, CAR_WING_LR, VEHPANEL_REAR_LEFT);
	((cNetCarStates *)GetStates())->SetPanelDamage(state, CAR_WING_RR, VEHPANEL_REAR_RIGHT);
	((cNetCarStates *)GetStates())->SetPanelDamage(state, CAR_WINDSCREEN, VEHPANEL_WINDSCREEN);
	((cNetCarStates *)GetStates())->SetBumperDamage(state, CAR_BUMP_FRONT, VEHBUMPER_FRONT);
	((cNetCarStates *)GetStates())->SetBumperDamage(state, CAR_BUMP_REAR, VEHBUMPER_REAR);
	((cNetCarStates *)GetStates())->SetDoorDamage(state, CAR_BONNET, DOOR_BONNET);
	((cNetCarStates *)GetStates())->SetDoorDamage(state, CAR_BOOT, DOOR_BOOT);
	((cNetCarStates *)GetStates())->SetDoorDamage(state, CAR_DOOR_LF, DOOR_FRONT_LEFT);
	((cNetCarStates *)GetStates())->SetDoorDamage(state, CAR_DOOR_RF, DOOR_FRONT_RIGHT);
	((cNetCarStates *)GetStates())->SetDoorDamage(state, CAR_DOOR_LR, DOOR_REAR_LEFT);
	((cNetCarStates *)GetStates())->SetDoorDamage(state, CAR_DOOR_RR, DOOR_REAR_RIGHT);

	// Wheel particles, as in CAutomobile::PreRender
	cNetPedStates &base = *GetStates();
	cNetCarStates &states = (cNetCarStates &)base;
	if (GetModelIndex() != MI_DODO) {
		float fwdSpeed = DotProduct(GetMoveSpeed(), GetForward()) * 179.99986f;
		int32 drawParticles = AbsRef(fwdSpeed) < 90.0f;
		if (((cNetCarState *)states.Get())->m_nStatus == STATUS_PHYSICS ||
			((cNetCarState *)states.Get())->m_nStatus == STATUS_PLAYER ||
			((cNetCarState *)states.Get())->m_nStatus == STATUS_PLAYER_PLAYBACKFROMBUFFER ||
			((cNetCarState *)states.Get())->m_nStatus == STATUS_SIMPLE) {
			bool rearSkidding = false;
			if (((cNetCarState *)states.Get())->m_aWheelState[CARWHEEL_REAR_LEFT] == WHEEL_STATE_SKIDDING ||
				((cNetCarState *)states.Get())->m_aWheelState[CARWHEEL_REAR_RIGHT] == WHEEL_STATE_SKIDDING)
				rearSkidding = true;

			for (int32 i = 0; i < 4; i++) {
				bool isBloody = ((cNetCarState *)states.Get())->GetSkidmarkFlag(i);
				if (states.m_aSuspensionSpringRatio[i] < 1.0f &&
					((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetSurfaceB() != SURFACE_WATER)
					switch ((int32)((cNetCarState *)states.Get())->m_aWheelState[i]) {
					case WHEEL_STATE_SPINNING:
						if (AddWheelDirtAndWater(((cNetCarState *)states.Get())->m_aWheelColPoints[i], drawParticles)) {
							CParticle::AddParticle(PARTICLE_BURNINGRUBBER_SMOKE,
								((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint() +
									CVector(0.0f, 0.0f, 0.25f),
								CVector(0.0f, 0.0f, 0.0f));
							CParticle::AddParticle(PARTICLE_BURNINGRUBBER_SMOKE,
								((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint() +
									CVector(0.0f, 0.0f, 0.25f),
								CVector(0.0f, 0.0f, 0.05f));
						}
						CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
							((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint() +
								CVector(0.0f, 0.0f, 0.25f),
							CVector(0.0f, 0.0f, 0.0f));
						if (((cNetCarState *)states.Get())->m_aWheelTimer[i] > 0)
							CSkidmarks::RegisterOne((uint32)&states + i,
								((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint(), GetForward().x,
								GetForward().y, (eSkidmarkType)((cNetCarState *)states.Get())->m_aWheelSkidmarkType[i],
								&isBloody);
						break;

					case WHEEL_STATE_SKIDDING:
						if (i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT || rearSkidding) {
							if (5.0f < AbsRef(fwdSpeed)) {
								AddWheelDirtAndWater(
									((cNetCarState *)states.Get())->m_aWheelColPoints[i], drawParticles);
								CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
									((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint() +
										CVector(0.0f, 0.0f, 0.25f),
									CVector(0.0f, 0.0f, 0.0f));
							}
							if (((cNetCarState *)states.Get())->m_aWheelTimer[i] > 0)
								CSkidmarks::RegisterOne((uint32)&states + i,
									((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint(), GetForward().x,
									GetForward().y,
									(eSkidmarkType)((cNetCarState *)states.Get())->m_aWheelSkidmarkType[i], &isBloody);
						}
						break;

					case WHEEL_STATE_FIXED:
						if (5.0f < AbsRef(fwdSpeed)) {
							AddWheelDirtAndWater(((cNetCarState *)states.Get())->m_aWheelColPoints[i], drawParticles);
							CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
								((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint() +
									CVector(0.0f, 0.0f, 0.25f),
								CVector(0.0f, 0.0f, 0.0f));
						}
						if (((cNetCarState *)states.Get())->m_aWheelTimer[i] > 0)
							CSkidmarks::RegisterOne((uint32)&states + i,
								((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint(), GetForward().x,
								GetForward().y, (eSkidmarkType)((cNetCarState *)states.Get())->m_aWheelSkidmarkType[i],
								&isBloody);
						break;

					default:
						if (5.0f < AbsRef(fwdSpeed))
							AddWheelDirtAndWater(((cNetCarState *)states.Get())->m_aWheelColPoints[i], drawParticles);
						if ((isBloody || ((cNetCarState *)states.Get())->GetSkidmarkFlag(i + 4)) &&
							((cNetCarState *)states.Get())->m_aWheelTimer[i] > 0)
							CSkidmarks::RegisterOne((uint32)&states + i,
								((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint(), GetForward().x,
								GetForward().y, (eSkidmarkType)((cNetCarState *)states.Get())->m_aWheelSkidmarkType[i],
								&isBloody);
					}

				((cNetCarState *)states.Get())->SetSkidmarkFlag(i, isBloody);
				if (states.m_pEntity)
					((CAutomobile *)states.m_pEntity)->m_aWheelSkidmarkBloody[i] = isBloody;

				// Sparks for friction of burst wheels
				if (states.m_damage.m_wheelStatus[i] == WHEEL_STATUS_BURST &&
					states.m_aSuspensionSpringRatio[i] < 1.0f) {
					static float speedSq;
					speedSq = GetMoveSpeed().MagnitudeSqr();
					if (speedSq > 0.01f &&
						((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetSurfaceB() != SURFACE_GRASS &&
						((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetSurfaceB() != SURFACE_MUD_DRY &&
						((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetSurfaceB() != SURFACE_SAND &&
						((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetSurfaceB() != SURFACE_SAND_BEACH &&
						((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetSurfaceB() != SURFACE_WATER) {
						float normalSpeed = DotProduct(
							((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetNormal(), GetMoveSpeed());
						CVector frictionSpeed = GetMoveSpeed() -
							normalSpeed * ((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetNormal();
						CVector sparkPos = ((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint();
						if (i == CARWHEEL_FRONT_LEFT || i == CARWHEEL_REAR_LEFT) {
							frictionSpeed -= 0.05f * GetRight();
							sparkPos -= 0.15f * GetRight();
						} else {
							frictionSpeed += 0.05f * GetRight();
							sparkPos += 0.15f * GetRight();
						}
						CParticle::AddParticle(PARTICLE_SPARK_SMALL,
							((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint(), 0.25f * frictionSpeed);
						if (speedSq > 0.04f)
							CParticle::AddParticle(PARTICLE_SPARK_SMALL,
								((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint(), 0.25f * frictionSpeed);
						if (speedSq > 0.16f) {
							CParticle::AddParticle(PARTICLE_SPARK_SMALL,
								((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint(), 0.25f * frictionSpeed);
							CParticle::AddParticle(PARTICLE_SPARK_SMALL,
								((cNetCarState *)states.Get())->m_aWheelColPoints[i].GetPoint(), 0.25f * frictionSpeed);
						}
					}
				}
			}
		}
	}
	AddDamagedVehicleParticles();
}

// CAutomobile::AddDamagedVehicleParticles without the special models and the electric engines
void
CNetCar::AddDamagedVehicleParticles()
{
	cNetPedStates &base = *m_pStates;
	cNetCarStates &states = (cNetCarStates &)base;
	if ((CTimer::GetFrameCounter() + m_randomSeed) & 1)
		return;
	float health = ((cNetCarState *)states.Get())->m_fHealth;
	if (health < 650.0f) {
		CVector direction = fNetSpeedMult[5] * GetMoveSpeed();
		CVector damagePos =
			((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_positions[CAR_POS_HEADLIGHTS];

		switch ((uint32)((cNetCarState *)states.Get())->m_damage.m_doorStatus[DOOR_BONNET]) {
		case DOOR_STATUS_OK:
		case DOOR_STATUS_SMASHED:
			// Bonnet is still there, smoke comes out at the edge
			damagePos += vecNET_DAMAGE_ENGINE_POS_SMALL;
			break;
		case DOOR_STATUS_SWINGING:
		case DOOR_STATUS_MISSING:
			// Bonnet is gone, smoke comes out at the engine
			damagePos += vecNET_DAMAGE_ENGINE_POS_BIG;
			break;
		}

		damagePos.z += fDamagePosSpeedShift * (GetColModel()->boundingBox.max.z - damagePos.z) *
			DotProduct(GetMoveSpeed(), GetForward());
		damagePos = GetMatrix() * damagePos;
		damagePos.z += 0.15f;

		if (health < 250.0f) {
			// fire
		} else if (health < 320.0f) {
			direction = fNetSpeedMult[0] * direction;
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, damagePos, direction);
		} else if (health < 390.0f) {
			CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, fNetSpeedMult[1] * direction);
			direction = fNetSpeedMult[2] * direction;
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE, damagePos, direction);
		} else if (health < 460.0f) {
			if (((CTimer::GetFrameCounter() + m_randomSeed) & 3) == 0 ||
				((CTimer::GetFrameCounter() + m_randomSeed) & 3) == 2)
				CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, fNetSpeedMult[3] * direction);
		} else {
			int32 rnd = (CTimer::GetFrameCounter() + m_randomSeed) & 0xFF;
			if (rnd < 10 || rnd < 70 && rnd > 25 || rnd < 160 && rnd > 100 || rnd < 200 && rnd > 175 || rnd > 235)
				return;
			direction.z += 0.05f * MaxR(1.0f - 1.6f * GetMoveSpeed().Magnitude(), 0.0f);
			if (TheCamera.GetLookDirection() != LOOKING_FORWARD) {
				CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, direction, nil, 0.1f, 0, 0, 0, 1000);
			} else if (((CTimer::GetFrameCounter() + m_randomSeed) & 1) == 0) {
				direction = fNetSpeedMult[4] * GetMoveSpeed();
				CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, direction, nil, 0.1f, 0, 0, 0, 1000);
			}
		}
	}
}

// The car belongs to another player now. If that is this one, it becomes a real car
void
cNetCarStates::SetOwner(int32 player, int32 number, tNetTime t)
{
	if (player == gNetGame.GetLocalPlayer()->m_number) {
		cNetCarState *state = (cNetCarState *)Get();
		new CAutomobile(m_pNetEntity->GetModelIndex(), state->GetCreatedBy());
		CAutomobile *car = (CAutomobile *)m_pEntity;
		_STL::copy(state->m_damage.m_doorStatus, End(state->m_damage.m_doorStatus), car->Damage.m_doorStatus);
		_STL::copy(state->m_damage.m_wheelStatus, End(state->m_damage.m_wheelStatus), car->Damage.m_wheelStatus);
		car->Damage.m_fWheelDamageEffect = state->m_damage.m_fWheelDamageEffect;
		car->Damage.m_lightStatus = state->m_damage.m_lightStatus;
		car->Damage.m_panelStatus = state->m_damage.m_panelStatus;
		_STL::copy(state->m_aWheelTimer, End(state->m_aWheelTimer), car->m_aWheelTimer);
		_STL::copy(state->m_aWheelState, End(state->m_aWheelState), (int32 *)car->m_aWheelState);
		_STL::copy(state->m_aWheelRotation, End(state->m_aWheelRotation), car->m_aWheelRotation);
		_STL::copy(state->m_aWheelPosition, End(state->m_aWheelPosition), car->m_aWheelPosition);
		_STL::copy(state->m_aWheelSpeed, End(state->m_aWheelSpeed), car->m_aWheelSpeed);
		_STL::copy(
			state->m_aSuspensionSpringRatio, End(state->m_aSuspensionSpringRatio), car->m_aSuspensionSpringRatio);
		_STL::copy(state->m_aWheelColPoints, End(state->m_aWheelColPoints), car->m_aWheelColPoints);
		_STL::copy(state->m_aWheelSkidmarkType, End(state->m_aWheelSkidmarkType), car->m_aWheelSkidmarkType);
		for (int32 i = 0; i < 4; i++) {
			car->m_aWheelSkidmarkBloody[i] = state->GetSkidmarkFlag(i);
			car->m_aWheelSkidmarkUnk[i] = state->GetSkidmarkFlag(i + 4);
		}
		cNetFourWheelerStates::SetOwner(player, number, t);
		car->ResetSuspension();
		AddState(GetTime(), new cNetCarState(car));
	} else
		cNetFourWheelerStates::SetOwner(player, number, t);
}

void
cNetCarStates::SetPanelDamage(cNetCarState *state, int32 component, int32 panel)
{
	int32 status = state->m_damage.GetPanelStatus(panel);
	if (status != m_damage.GetPanelStatus(panel))
		m_damage.SetPanelStatus(panel, status);
}

void
cNetCarStates::SetBumperDamage(cNetCarState *state, int32 component, int32 panel)
{
	SetPanelDamage(state, component, panel);
}

void
cNetCarStates::SetDoorDamage(cNetCarState *state, int32 component, int32 door)
{
	int32 status = state->m_damage.GetDoorStatus(door);
	if (status == m_damage.GetDoorStatus(door))
		return;
	m_damage.SetDoorStatus(door, status);
	if (m_aNodes[component] == nil)
		return;
	if (status == DOOR_STATUS_SMASHED) {
	} else if (status == DOOR_STATUS_MISSING) {
		RslObject *object = nil;
		RslNodeForAllObjects(m_aNodes[component], GetVisibleObjectCB, &object);
		if (object && object->flags & 4) {
			RslNodeForAllObjects(m_aNodes[component], CVehicleModelInfo::SetElementFlagCB, (void *)ELEMENT_FLAG_NOCULL);
			m_damage.SetDoorStatus(door, DOOR_STATUS_SWINGING);
		}
	} else if (status == DOOR_STATUS_SWINGING)
		RslNodeForAllObjects(m_aNodes[component], CVehicleModelInfo::SetElementFlagCB, (void *)ELEMENT_FLAG_NOCULL);
}

// records the state of the real car
void
cNetCarStates::Record(tNetTime t)
{
	if (m_pEntity == nil)
		delete this;
	else
		AddState(t, new cNetCarState((CAutomobile *)m_pEntity));
}

bool
cNetCarStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	if (last < m_states.front().first) { // not there any more
		cNetCarState *state = (cNetCarState *)FindAt(t);
		tNetCarChanges changes(0xFFFFFFFF);
		WriteState(writer, state, &changes);
		return true;
	}
	cNetCarState *state = (cNetCarState *)FindAt(t);
	cNetCarState *old = (cNetCarState *)FindExactAt(last);
	return WriteChanges(writer, state, old, t - last);
}

bool
cNetCarStates::WriteChanges(cNetWriter *writer, cNetCarState *state, cNetCarState *old, int32 dt)
{
	tNetCarChanges changes(0);
	Compare(state, old, dt, &changes);
	if (changes.flags) {
		WriteState(writer, state, &changes);
		return true;
	}
	return false;
}

void
cNetCarStates::Compare(cNetCarState *state, cNetCarState *old, int32 dt, tNetCarChanges *c)
{
	cNetFourWheelerStates::Compare(state, old, dt, c->fourWheeler);
	if (c->fourWheeler[0])
		c->flags |= 0x2000;
	if (c->damage = CompareDamage(&state->m_damage, &old->m_damage))
		c->flags |= 1;
	if (!IsSame(old->m_fCarGunLR, state->m_fCarGunLR))
		c->flags |= 0x4000;
}

void
cNetCarStates::WriteState(cNetWriter *writer, cNetCarState *state, tNetCarChanges *c)
{
	uint32 flags = c->flags;
	writer->WriteUint32(flags);
	if (flags & 0x2000)
		cNetFourWheelerStates::WriteState(writer, state, c->fourWheeler);
	if (flags & 1)
		WriteDamage(writer, &state->m_damage, c->damage);
	if (flags & 0x4000)
		writer->WriteFloat(state->m_fCarGunLR);
}

void
cNetCarStates::Read(cNetReader *reader, cNetState *s)
{
	cNetCarState *state = (cNetCarState *)s;
	uint32 flags = reader->ReadUint32();
	if (flags & 0x2000)
		ReadState(reader, state);
	if (flags & 1)
		ReadDamage(reader, &state->m_damage);
	if (flags & 0x4000)
		state->m_fCarGunLR = reader->ReadFloat();
}

uint32
cNetCarStates::CompareDamage(tNetDamage *damage, tNetDamage *old)
{
	uint32 changes = 0;
	if (old->m_fWheelDamageEffect != damage->m_fWheelDamageEffect)
		changes |= 1;
	if (old->m_wheelStatus[0] != damage->m_wheelStatus[0] || old->m_wheelStatus[1] != damage->m_wheelStatus[1])
		changes |= 2;
	if (old->m_wheelStatus[2] != damage->m_wheelStatus[2] || old->m_wheelStatus[3] != damage->m_wheelStatus[3])
		changes |= 4;
	if (old->m_doorStatus[0] != damage->m_doorStatus[0] || old->m_doorStatus[1] != damage->m_doorStatus[1])
		changes |= 8;
	if (old->m_doorStatus[2] != damage->m_doorStatus[2] || old->m_doorStatus[3] != damage->m_doorStatus[3])
		changes |= 0x10;
	if (old->m_doorStatus[4] != damage->m_doorStatus[4] || old->m_doorStatus[5] != damage->m_doorStatus[5])
		changes |= 0x20;
	if (old->m_lightStatus != damage->m_lightStatus)
		changes |= 0x40;
	if (old->m_panelStatus != damage->m_panelStatus)
		changes |= 0x80;
	return changes;
}

void
cNetCarStates::WriteDamage(cNetWriter *writer, tNetDamage *damage, uint32 flags)
{
	writer->WriteUint8(flags);
	if (flags & 1)
		writer->WriteFloat(damage->m_fWheelDamageEffect);
	if (flags & 2) {
		writer->WriteUint8(damage->m_wheelStatus[0]);
		writer->WriteUint8(damage->m_wheelStatus[1]);
	}
	if (flags & 4) {
		writer->WriteUint8(damage->m_wheelStatus[2]);
		writer->WriteUint8(damage->m_wheelStatus[3]);
	}
	if (flags & 8) {
		writer->WriteUint8(damage->m_doorStatus[0]);
		writer->WriteUint8(damage->m_doorStatus[1]);
	}
	if (flags & 0x10) {
		writer->WriteUint8(damage->m_doorStatus[2]);
		writer->WriteUint8(damage->m_doorStatus[3]);
	}
	if (flags & 0x20) {
		writer->WriteUint8(damage->m_doorStatus[4]);
		writer->WriteUint8(damage->m_doorStatus[5]);
	}
	if (flags & 0x40)
		writer->WriteUint32(damage->m_lightStatus);
	if (flags & 0x80)
		writer->WriteUint32(damage->m_panelStatus);
}

void
cNetCarStates::ReadDamage(cNetReader *reader, tNetDamage *damage)
{
	uint8 flags = reader->ReadUint8();
	if (flags & 1)
		damage->m_fWheelDamageEffect = reader->ReadFloat();
	if (flags & 2) {
		damage->m_wheelStatus[0] = reader->ReadUint8();
		damage->m_wheelStatus[1] = reader->ReadUint8();
	}
	if (flags & 4) {
		damage->m_wheelStatus[2] = reader->ReadUint8();
		damage->m_wheelStatus[3] = reader->ReadUint8();
	}
	if (flags & 8) {
		damage->m_doorStatus[0] = reader->ReadUint8();
		damage->m_doorStatus[1] = reader->ReadUint8();
	}
	if (flags & 0x10) {
		damage->m_doorStatus[2] = reader->ReadUint8();
		damage->m_doorStatus[3] = reader->ReadUint8();
	}
	if (flags & 0x20) {
		damage->m_doorStatus[4] = reader->ReadUint8();
		damage->m_doorStatus[5] = reader->ReadUint8();
	}
	if (flags & 0x40)
		damage->m_lightStatus = reader->ReadUint32();
	if (flags & 0x80)
		damage->m_panelStatus = reader->ReadUint32();
}

// CAutomobile::SpawnFlyingComponent; no caller in the program
bool
cNetCarStates::SpawnFlyingComponent(
	int32 component, uint32 type, int32 unused, const CVector &moveSpeed, const CVector &turnSpeed, bool scorched)
{
	if (CObject::nNoTempObjects >= 40)
		return false;

	RslElement *element = nil;
	RslElement **pElement = &element;
	if (m_aNodes[component])
		RslNodeForAllObjects(m_aNodes[component], GetCurrentElementObjectCB, pElement);
	if (element == nil)
		return false;

	CObject *obj = new CObject();
	if (obj == nil)
		return false;

	obj->bCollidesWithEntities = 0;
	if (component == CAR_WINDSCREEN) {
		obj->SetModelIndexNoCreate(MI_CAR_BONNET);
	} else
		switch (type) {
		case COMPGROUP_WHEEL: obj->SetModelIndexNoCreate(MI_CAR_WHEEL); break;
		case COMPGROUP_BONNET:
			obj->SetModelIndexNoCreate(MI_CAR_BONNET);
			obj->m_vecCentreOfMass = CVector(0.0f, 0.4f, 0.0f);
			break;
		case COMPGROUP_BOOT:
			obj->SetModelIndexNoCreate(MI_CAR_BOOT);
			obj->m_vecCentreOfMass = CVector(0.0f, -0.3f, 0.0f);
			break;
		case COMPGROUP_DOOR:
			obj->SetModelIndexNoCreate(MI_CAR_DOOR);
			obj->m_vecCentreOfMass = CVector(0.0f, -0.5f, 0.0f);
			obj->bDrawLast = true;
			break;
		case COMPGROUP_BUMPER: obj->SetModelIndexNoCreate(MI_CAR_BUMPER); break;
		case COMPGROUP_PANEL:
		default: obj->SetModelIndexNoCreate(MI_CAR_PANEL); break;
		}

	RslMatrix *matrix = RslNodeGetLTM(m_aNodes[component]);
	RslNode *node = RslNodeCreate();
	element = RslElementDuplicate(element, nil);
	*RslNodeGetMatrix(node) = *matrix;
	RslElementSetNode(element, node);
	CVisibilityComponents::SetElementRenderCallback(element, nil);
	CStreaming::RegisterInstance(element, nil);
	obj->AttachToRslObject((RslObject *)element);
	obj->bDontStream = true;

	obj->m_fMass = 10.0f;
	obj->m_fTurnMass = 25.0f;
	obj->m_fAirResistance = 0.97f;
	obj->m_fElasticity = 0.1f;
	obj->m_fBuoyancy = obj->m_fMass * GRAVITY / 0.75f;
	obj->ObjectCreatedBy = TEMP_OBJECT;
	obj->SetIsStatic(false);
	obj->bUseVehicleColours = obj->bIsPickup = false;
	obj->bUseVehicleColours = true;
	obj->m_colour1 = m_currentColour1;
	obj->m_colour2 = m_currentColour2;

	CObject::nNoTempObjects++;
	uint16 num = CObject::nNoTempObjects;
	if (num > 20)
		obj->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000 / 5.0f;
	else if (num > 10)
		obj->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000 / 2.0f;
	else
		obj->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000;

	obj->SetMoveSpeed(moveSpeed);
	obj->m_vecTurnSpeed = turnSpeed;
	obj->bRenderScorched = scorched;
	CWorld::Add(obj);
	return true;
}

// CAutomobile::Fix
void
cNetCarStates::Fix()
{
	m_damage.Reset();
	RslElementGroupForAllElements((RslElementGroup *)m_pNetEntity->m_rslObject,
		CVehicleModelInfo::HideAllComponentsElementCB, (void *)ELEMENT_FLAG_DAM);
	for (int32 i = CAR_BUMP_FRONT; i < 29; i++) {
		if (m_aNodes[i]) {
			CMatrix mat(RslNodeGetMatrix(m_aNodes[i]));
			mat.SetTranslate(mat.GetPosition().x, mat.GetPosition().y, mat.GetPosition().z);
			mat.UpdateRW();
		}
	}
}
