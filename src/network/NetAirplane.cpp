// The airplanes of the other players in a network game: state, queue of the states, and what stands in the world for it
// (0x11D5B0 to 0x12075F, new in VCS, a remainder of the PSP version). All names ours
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "netped.h"
#include "plane.h"
#include "handling.h"
#include "rsl.h"
#include "general.h"
#include "timer.h"
#include "vehicle.h"
#include "playerinfo.h"
#include "world.h"
#include "modelinfo.h"
#include "waterlevel.h"
#include "effects.h"
#include "surface.h"

RslObject *GetCurrentElementObjectCB(RslObject *object, void *data);

// the skirt of the hovercraft, the same numbers as in Airplane.cpp
float NET_SKIRT_SPEED_MULT = 2.0f; // 0x481948
float NET_SKIRT_SPEED_LIMIT = 0.3f; // 0x48194C
float NET_SKIRT_DAMPING = 0.9f; // 0x481950
float NET_SKIRT_PITCH_LIMIT = 0.1f; // 0x481954
float NET_SKIRT_ROLL_LIMIT = 0.1f; // 0x481958
float NET_SKIRT_HEIGHT_LIMIT = 1.3f; // 0x48195C

cNetAirplaneState::cNetAirplaneState()
{
	m_fAttackLift = 0.0f;
	m_fGearDownL = 0.0f;
	m_fPropSpeed = 0.0f;
	m_fYawInput = 0.0f;
	m_fPitchInput = 0.0f;
	m_fRollInput = 0.0f;
	m_fThrottleInput = 0.0f;
	m_fLandingGearStatus = 0.0f;
}

cNetAirplaneState::cNetAirplaneState(CAirplane *plane) : cNetFourWheelerState(plane)
{
	m_fAttackLift = plane->pFlyingHandling->fAttackLift;
	m_fGearDownL = plane->pFlyingHandling->fGearDownL;
	m_fPropSpeed = plane->m_fPropSpeed;
	m_fYawInput = plane->m_fYawInput;
	m_fPitchInput = plane->m_fPitchInput;
	m_fRollInput = plane->m_fRollInput;
	m_fThrottleInput = plane->m_fThrottleInput;
	m_fLandingGearStatus = plane->m_fLandingGearStatus;
}

cNetAirplaneStates::cNetAirplaneStates() { m_pNetEntity = new CNetAirplane(this); }

cNetAirplaneStates::cNetAirplaneStates(CAirplane *plane)
{
	m_pNetEntity = new CNetAirplane(this);
	cNetAirplaneStates::InitModel();
	AddState(m_time, new cNetAirplaneState(plane));
}

void
cNetAirplaneStates::InitModel()
{
	cNetFourWheelerStates::InitModel();
}

void
cNetAirplaneStates::SetTime(tNetTime t)
{
	cNetFourWheelerStates::SetTime(t);
}

// The airplane belongs to another player now. If that is this one, it becomes a real airplane
void
cNetAirplaneStates::SetOwner(int32 player, int32 number, tNetTime t)
{
	if (player == gNetGame.m_pLocalPlayer->m_number) {
		cNetAirplaneState *state = (cNetAirplaneState *)Get();
		new CAirplane(m_pNetEntity->GetModelIndex(), state->GetCreatedBy());
		CAirplane *plane = (CAirplane *)GetEntity();
		cNetFourWheelerStates::SetOwner(player, number, t);
		AddState(m_time, new cNetAirplaneState(plane));
	} else
		cNetFourWheelerStates::SetOwner(player, number, t);
}

// records the state of the real airplane
void
cNetAirplaneStates::Record(tNetTime t)
{
	if (m_pEntity == nil)
		delete this;
	else
		AddState(t, new cNetAirplaneState((CAirplane *)m_pEntity));
}

bool
cNetAirplaneStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	if (last < m_states.front().first) { // not there any more
		cNetAirplaneState *state = (cNetAirplaneState *)FindAt(t);
		tNetChanges<9> changes(0xFFFFFFFF);
		WriteState(writer, state, changes);
		return true;
	}
	cNetAirplaneState *state = (cNetAirplaneState *)FindAt(t);
	cNetAirplaneState *old = (cNetAirplaneState *)FindExactAt(last);
	return WriteChanges(writer, state, old, t - last);
}

bool
cNetAirplaneStates::WriteChanges(cNetWriter *writer, cNetAirplaneState *state, cNetAirplaneState *old, int32 dt)
{
	tNetChanges<9> changes(0);
	Compare(state, old, dt, changes);
	WriteState(writer, state, changes);
	return true;
}

void
cNetAirplaneStates::Compare(cNetAirplaneState *state, cNetAirplaneState *old, int32 dt, uint32 *changes)
{
	cNetFourWheelerStates::Compare(state, old, dt, &changes[1]);
	if (changes[1] || changes[2])
		changes[0] |= 1;
	if (!IsSame(old->m_fAttackLift, state->m_fAttackLift))
		changes[0] |= 2;
	if (!IsSame(old->m_fGearDownL, state->m_fGearDownL))
		changes[0] |= 4;
	if (!IsSame(old->m_fPropSpeed, state->m_fPropSpeed))
		changes[0] |= 8;
	if (!IsSame(old->m_fYawInput, state->m_fYawInput))
		changes[0] |= 0x10;
	if (!IsSame(old->m_fPitchInput, state->m_fPitchInput))
		changes[0] |= 0x20;
	if (!IsSame(old->m_fRollInput, state->m_fRollInput))
		changes[0] |= 0x40;
	if (!IsSame(old->m_fThrottleInput, state->m_fThrottleInput))
		changes[0] |= 0x80;
	if (!IsSame(old->m_fLandingGearStatus, state->m_fLandingGearStatus))
		changes[0] |= 0x100;
}

void
cNetAirplaneStates::WriteState(cNetWriter *writer, cNetAirplaneState *state, uint32 *changes)
{
	uint32 flags = changes[0];
	writer->WriteUint32(flags);
	if (flags & 1)
		cNetFourWheelerStates::WriteState(writer, state, &changes[1]);
	if (flags & 2)
		writer->WriteFloat(state->m_fAttackLift);
	if (flags & 4)
		writer->WriteFloat(state->m_fGearDownL);
	if (flags & 8)
		writer->WriteFloat(state->m_fPropSpeed);
	if (flags & 0x10)
		writer->WriteFloat(state->m_fYawInput);
	if (flags & 0x20)
		writer->WriteFloat(state->m_fPitchInput);
	if (flags & 0x40)
		writer->WriteFloat(state->m_fRollInput);
	if (flags & 0x80)
		writer->WriteFloat(state->m_fThrottleInput);
	if (flags & 0x100)
		writer->WriteFloat(state->m_fLandingGearStatus);
}

void
cNetAirplaneStates::Read(cNetReader *reader, cNetState *s)
{
	cNetAirplaneState *state = (cNetAirplaneState *)s;
	uint32 flags = reader->ReadUint32();
	if (flags & 1)
		ReadState(reader, state);
	if (flags & 2)
		state->m_fAttackLift = reader->ReadFloat();
	if (flags & 4)
		state->m_fGearDownL = reader->ReadFloat();
	if (flags & 8)
		state->m_fPropSpeed = reader->ReadFloat();
	if (flags & 0x10)
		state->m_fYawInput = reader->ReadFloat();
	if (flags & 0x20)
		state->m_fPitchInput = reader->ReadFloat();
	if (flags & 0x40)
		state->m_fRollInput = reader->ReadFloat();
	if (flags & 0x80)
		state->m_fThrottleInput = reader->ReadFloat();
	if (flags & 0x100)
		state->m_fLandingGearStatus = reader->ReadFloat();
}

void
cNetAirplaneStates::FindNodes()
{
	cNetFourWheelerStates::FindNodes();
	HideNode(m_aNodes[5]);
	HideNode(m_aNodes[2]);
	HideNode(m_aNodes[7]);
	HideNode(m_aNodes[4]);
}

// 0x11E7D0
CNetAirplane::CNetAirplane(cNetPedStates *states) : CNetFourWheeler(states)
{
	m_vehicleType = VEHICLE_TYPE_PLANE;
	m_fPropAngle = 0.0f;
}
CNetAirplane::~CNetAirplane() {}
void
CNetAirplane::Render()
{
	CNetFourWheeler::Render();
}

//! MAYBE: a function of ours, the original has the same code twice
inline void
ExtendFlap(CMatrix &mat, CVehicleModelInfo *mi, CColModel *colModel, const CVector &axis, CVector &pos, float scale,
	float side, int32 node)
{
	if (scale > 1.0f) {
		mat.Update();
		if (axis.x == side)
			mat.GetForward().y *= scale;
		else if (mi->GetNodePosn(pos, node)) {
			float offset = (1.0f - scale) * 0.03f;
			pos.y += colModel->boundingBox.max.y * offset;
			mat.GetPosition() = pos;
		}
		mat.UpdateRW();
	}
}

// after CAirplane::PreRender; the rudder and the flaps turn about the hinges of the model
void
CNetAirplane::PreRender()
{
	CNetFourWheeler::PreRender();
	cNetAirplaneState *state = (cNetAirplaneState *)GetStates()->FindAt(GetStates()->GetTime() - gNetGame.m_delay);
	cNetAirplaneStates *states = (cNetAirplaneStates *)GetStates();
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
	CColModel *colModel = mi->GetColModel();
	CMatrix mat;
	int32 model = GetModelIndex();
	RslElement *element = 0;
	RslElement **pElement = &element;
	CQuaternion q;
	CVector axis;
	CVector pos;

	if (mi->m_flags & CVehicleModelInfo::VEHICLE_FLAG_HOVERCRAFT)
		DoHoverSuspensionRatios();

	m_fPropAngle += state->m_fPropSpeed * CTimer::GetTimeStep();
	while (m_fPropAngle > TWOPI)
		m_fPropAngle -= TWOPI;

	if ((int32)GetStatus() < STATUS_ABANDONED || states->m_nPlayer != gNetGame.m_pLocalPlayer->m_number) {
		if (states->m_aNodes[PLANE_RUDDER]) {
			mat.Attach(RslNodeGetMatrix(states->m_aNodes[PLANE_RUDDER]));
			mat.UpdateRW();
			axis = mi->m_positions[11];
			if (axis.x == 0.0f && axis.y == 0.0f && axis.z == 0.0f)
				axis.z = 1.0f;
			else {
				axis -= mat.GetPosition();
				axis.Normalise();
			}
			q.Set(&axis, state->m_fYawInput * DEGTORAD(40.0f));
			q.Get(mat.m_attachment);
			if (mi->m_flags & CVehicleModelInfo::VEHICLE_FLAG_HOVERCRAFT && states->m_aNodes[PLANE_MISC_B]) {
				mat.Attach(RslNodeGetMatrix(states->m_aNodes[PLANE_MISC_B]));
				mat.UpdateRW();
				q.Get(mat.m_attachment);
			}
		}
		if (states->m_aNodes[PLANE_AILERON_R]) {
			float scale = 1.0f;
			float extra = 0.0f;
			if (state->m_fGearDownL > 1.0f && Abs(state->m_fLandingGearStatus) < 1.0f &&
				(states->m_aNodes[PLANE_GEAR_L] || states->m_aNodes[PLANE_GEAR_R])) {
				scale += (1.0f - Abs(state->m_fLandingGearStatus)) * 0.5f;
				extra = (1.0f - Abs(state->m_fLandingGearStatus)) * 0.3f;
			}
			mat.Attach(RslNodeGetMatrix(states->m_aNodes[PLANE_AILERON_R]));
			mat.UpdateRW();
			axis = mi->m_positions[9];
			if (axis.x == 0.0f && axis.y == 0.0f && axis.z == 0.0f)
				axis.x = 1.0f;
			else {
				axis -= mat.GetPosition();
				axis.Normalise();
			}
			q.Set(&axis, state->m_fRollInput * DEGTORAD(-30.0f) + extra);
			q.Get(mat.m_attachment);
			ExtendFlap(mat, mi, colModel, axis, pos, scale, 1.0f, PLANE_AILERON_R);
			if (states->m_aNodes[PLANE_AILERON_L]) {
				mat.Attach(RslNodeGetMatrix(states->m_aNodes[PLANE_AILERON_L]));
				mat.UpdateRW();
				axis.x = -axis.x;
				q.Set(&axis, state->m_fRollInput * DEGTORAD(-30.0f) - extra);
				q.Get(mat.m_attachment);
				ExtendFlap(mat, mi, colModel, axis, pos, scale, -1.0f, PLANE_AILERON_L);
			}
		}
		if (states->m_aNodes[PLANE_ELEVATOR_R]) {
			mat.Attach(RslNodeGetMatrix(states->m_aNodes[PLANE_ELEVATOR_R]));
			mat.UpdateRW();
			axis = mi->m_positions[10];
			if (axis.x == 0.0f && axis.y == 0.0f && axis.z == 0.0f)
				axis.x = 1.0f;
			else {
				axis -= mat.GetPosition();
				axis.Normalise();
			}
			q.Set(&axis, -state->m_fPitchInput * DEGTORAD(25.0f));
			q.Get(mat.m_attachment);
			if (states->m_aNodes[PLANE_ELEVATOR_L]) {
				mat.Attach(RslNodeGetMatrix(states->m_aNodes[PLANE_ELEVATOR_L]));
				mat.UpdateRW();
				float angle = state->m_fPitchInput * DEGTORAD(25.0f);
				axis.x = -axis.x;
				q.Set(&axis, angle);
				q.Get(mat.m_attachment);
			}
		}
	}

	int32 staticProp = PLANE_STATIC_PROP;
	int32 movingProp = PLANE_MOVING_PROP;
	float direction = 1.0f;
	while (staticProp) {
		if (states->m_aNodes[staticProp]) {
			CVehicle::SetNodeRotation(states->m_aNodes[staticProp], 1, true, 2.0f * direction * m_fPropAngle);
			element = 0;
			RslNodeForAllObjects(states->m_aNodes[staticProp], GetCurrentElementObjectCB, pElement);
		}
		if (states->m_aNodes[movingProp]) {
			CVehicle::SetNodeRotation(states->m_aNodes[movingProp], 1, true, -direction * m_fPropAngle);
			element = 0;
			RslNodeForAllObjects(states->m_aNodes[movingProp], GetCurrentElementObjectCB, pElement);
		}
		if (staticProp == PLANE_STATIC_PROP) {
			staticProp = PLANE_STATIC_PROP2;
			movingProp = PLANE_MOVING_PROP2;
			direction = -1.0f;
		} else
			staticProp = 0;
	}

	// the landing gear
	int32 gearAxis = -1;
	int32 miscAxis = -1;
	float gearLAngle = 0.0f;
	float gearRAngle = 0.0f;
	float miscAAngle = 0.0f;
	float miscBAngle = 0.0f;
	switch (model) {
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
		CVehicle::SetNodeRotation(
			states->m_aNodes[PLANE_GEAR_L], gearAxis, true, Abs(state->m_fLandingGearStatus) * gearLAngle);
		CVehicle::SetNodeRotation(
			states->m_aNodes[PLANE_GEAR_R], gearAxis, true, Abs(state->m_fLandingGearStatus) * gearRAngle);
	}
	if (miscAxis > -1)
		CVehicle::SetNodeRotation(
			states->m_aNodes[PLANE_MISC_A], miscAxis, true, Abs(state->m_fLandingGearStatus) * miscAAngle);
	if (miscAxis > -1 && miscBAngle > 0.0f)
		CVehicle::SetNodeRotation(
			states->m_aNodes[PLANE_MISC_B], miscAxis, true, Abs(state->m_fLandingGearStatus) * miscBAngle);

	if (model == MI_PLANE_977)
		CVehicle::SetNodeRotation(
			states->m_aNodes[PLANE_MISC_B], 0, true, fPlane977TailAngle * state->m_hydraulicState);
	else if (model == MI_HARRIER) {
		float angle = state->m_hydraulicState * HALFPI / HARRIER_NOZZLE_ROTATE_LIMIT;
		CVehicle::SetNodeRotation(states->m_aNodes[CAR_WHEEL_LM], 0, true, angle);
		CVehicle::SetNodeRotation(states->m_aNodes[CAR_WHEEL_RM], 0, true, angle);
		if (state->bEngineOn && state->m_hydraulicState >= HARRIER_NOZZLE_SWITCH_LIMIT)
			CVehicle::HeliDustGenerate(
				this, 2.0f, FindPlayerCoors().z, MaxF(16.0f - 4.0f * CTimer::GetTimeStep(), 2.0f));
	} else if (mi->m_flags & CVehicleModelInfo::VEHICLE_FLAG_HOVERCRAFT && states->m_aNodes[PLANE_MISC_A]) {
		// the skirt of the hovercraft follows the speed and the four corners
		CColModel *colModel = mi->GetColModel();
		CVector wheelPos;
		mi->GetWheelPosn(0, wheelPos, false);
		mat.Attach(RslNodeGetMatrix(states->m_aNodes[PLANE_MISC_A]));
		mat.GetUp().y =
			MaxF(MinF(NET_SKIRT_SPEED_MULT * DotProduct(GetMoveSpeed(), GetForward()), NET_SKIRT_SPEED_LIMIT),
				-NET_SKIRT_SPEED_LIMIT);
		mat.GetUp().x = MaxF(MinF(NET_SKIRT_SPEED_MULT * DotProduct(GetMoveSpeed(), GetRight()), NET_SKIRT_SPEED_LIMIT),
			-NET_SKIRT_SPEED_LIMIT);
		float damping = Pow(NET_SKIRT_DAMPING, CTimer::GetTimeStep());
		float pitch = (state->m_aWheelPosition[0] - state->m_aWheelPosition[1] +
						  (state->m_aWheelPosition[2] - state->m_aWheelPosition[3])) *
			0.5f;
		pitch /= (colModel->lines[0].p0.y - colModel->lines[1].p0.y);
		if (pitch > NET_SKIRT_PITCH_LIMIT)
			pitch = NET_SKIRT_PITCH_LIMIT;
		else if (pitch < -NET_SKIRT_PITCH_LIMIT)
			pitch = -NET_SKIRT_PITCH_LIMIT;
		mat.GetForward().z = damping * mat.GetForward().z + (1.0f - damping) * pitch;
		float roll = (state->m_aWheelPosition[2] - state->m_aWheelPosition[0] +
						 (state->m_aWheelPosition[3] - state->m_aWheelPosition[1])) *
			0.5f;
		roll /= (colModel->lines[3].p0.x - colModel->lines[1].p0.x);
		if (roll > NET_SKIRT_ROLL_LIMIT)
			roll = NET_SKIRT_ROLL_LIMIT;
		else if (roll < -NET_SKIRT_ROLL_LIMIT)
			roll = -NET_SKIRT_ROLL_LIMIT;
		mat.GetRight().z = damping * mat.GetRight().z + (1.0f - damping) * roll;
		float radius = mi->m_wheelScale * 0.5f;
		float height = (state->m_aWheelPosition[0] + state->m_aWheelPosition[2] + state->m_aWheelPosition[1] +
						   state->m_aWheelPosition[3]) *
			0.25f;
		height = 1.0f - (height - wheelPos.z) / radius;
		if (height > NET_SKIRT_HEIGHT_LIMIT)
			height = NET_SKIRT_HEIGHT_LIMIT;
		mat.GetUp().z = damping * mat.GetUp().z + (1.0f - damping) * height;
		mat.UpdateRW();
	}

	// streaks behind the tips of the wings
	if (!state->IsDrowning() && mi->m_flags & CVehicleModelInfo::VEHICLE_FLAG_HOVERCRAFT &&
		(uint32)GetModelIndex() != MI_RCBARON) {
		float lift = DotProduct(GetMoveSpeed(), GetUp()) * 6400.0f;
		uint8 alpha = MaxF(Abs(lift * state->m_fAttackLift) - 32.0f, 0.0f);
		CVector tip = mi->m_positions[12];
		CVector inner = tip;
		inner.x -= 0.1f;
		CVector start = GetMatrix() * tip;
		CVector end = GetMatrix() * inner;
		CMotionBlurStreaks::RegisterStreak((uint32)this, 255, 255, 255, alpha, start, end);
		tip.x = -tip.x;
		inner.x = -inner.x;
		start = GetMatrix() * tip;
		end = GetMatrix() * inner;
		CMotionBlurStreaks::RegisterStreak((uint32)this + 1, 255, 255, 255, alpha, start, end);
	}
}

// after CAutomobile::DoHoverSuspensionRatios: over water the hovercraft stands on the surface
void
CNetAirplane::DoHoverSuspensionRatios()
{
	cNetAirplaneState *state = (cNetAirplaneState *)GetStates()->FindAt(GetStates()->GetTime() - gNetGame.m_delay);
	int i;

	if (GetUp().z < 0.1f)
		return;

	CColModel *colModel = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->GetColModel();
	CVector upper, lower;
	for (i = 0; i < 4; i++) {
		upper = GetMatrix() * colModel->lines[i].p0;
		lower = GetMatrix() * colModel->lines[i].p1;
		float z = -100.0f;
		if (state->m_aSuspensionSpringRatio[i] < 1.0f)
			z = state->m_aWheelColPoints[i].GetPoint().z;

		float waterZ;
		if (CWaterLevel::GetWaterLevel(lower.x, lower.y, lower.z, &waterZ, false) && waterZ > z &&
			waterZ > lower.z - 1.0f) {
			if (waterZ <= lower.z)
				state->m_aSuspensionSpringRatio[i] = 0.99999f;
			else if (waterZ > upper.z)
				state->m_aSuspensionSpringRatio[i] = 0.0f;
			else
				state->m_aSuspensionSpringRatio[i] = (upper.z - waterZ) / (upper.z - lower.z);

			lower = upper + state->m_aSuspensionSpringRatio[i] * (lower - upper);
			lower.z = waterZ;
			state->m_aWheelColPoints[i].point = lower;
			state->m_aWheelColPoints[i].normal = CVector(0.0f, 0.0f, 1.0f);
			state->m_aWheelColPoints[i].SetSurfaceB(SURFACE_WATER);
		}
	}
}
