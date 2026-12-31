// The bicycles of the other players in a network game: state, queue of the states, and what stands in the world for it
// (new in VCS, a remainder of the PSP version); see NetAirplane.cpp. All names ours
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "netped.h"
#include "vehicle.h"
#include "newvehicles.h"
#include "modelinfo.h"
#include "stl.h"
#include "rsl.h"

cNetBicycleState::cNetBicycleState()
{
	m_fRightPedalAngle = 0.0f;
	m_fLeftPedalAngle = 0.0f;
	m_fCrankAngle = 0.0f;
}

cNetBicycleState::cNetBicycleState(CBicycle *bicycle)
{
	m_fRightPedalAngle = bicycle->m_fRightPedalAngle;
	m_fLeftPedalAngle = bicycle->m_fLeftPedalAngle;
	m_fCrankAngle = bicycle->m_fCrankAngle;
	_STL::copy(bicycle->m_aWheelTimer, End(bicycle->m_aWheelTimer), m_aWheelTimer);
	_STL::copy(bicycle->m_aWheelState, End(bicycle->m_aWheelState), m_aWheelState);
	_STL::copy(bicycle->m_aWheelRotation, End(bicycle->m_aWheelRotation), m_aWheelRotation);
	_STL::copy(bicycle->m_aWheelPosition, End(bicycle->m_aWheelPosition), m_aWheelPosition);
	_STL::copy(bicycle->m_aWheelSpeed, End(bicycle->m_aWheelSpeed), m_aWheelSpeed);
	_STL::copy(bicycle->m_aSuspensionSpringRatio, End(bicycle->m_aSuspensionSpringRatio), m_aSuspensionSpringRatio);
	_STL::copy(bicycle->m_aWheelColPoints, End(bicycle->m_aWheelColPoints), m_aWheelColPoints);
	_STL::copy(bicycle->m_aWheelSkidmarkType, End(bicycle->m_aWheelSkidmarkType), m_aWheelSkidmarkType);
}

cNetBicycleStates::cNetBicycleStates()
{
	for (int32 i = 0; i < 4; i++)
		m_aSuspensionSpringRatio[i] = 0.0f;
	m_pNetEntity = new CNetBicycle(this);
}

cNetBicycleStates::cNetBicycleStates(CBicycle *vehicle)
{
	for (int32 i = 0; i < 4; i++)
		m_aSuspensionSpringRatio[i] = 0.0f;
	m_pNetEntity = new CNetBicycle(this);
	cNetBicycleStates::InitModel();
	AddState(m_time, new cNetBicycleState(vehicle));
}

void
cNetBicycleStates::InitModel()
{
}

void
cNetBicycleStates::SetTime(tNetTime t)
{
	cNetVehicleStates::SetTime(t);
	for (int32 i = 0; i < 4; i++)
		m_aSuspensionSpringRatio[i] = ((cNetBicycleState *)Get())->m_aSuspensionSpringRatio[i];
}

// The vehicle belongs to another player now. If that is this one, it becomes a real vehicle
void
cNetBicycleStates::SetOwner(int32 player, int32 number, tNetTime t)
{
	if (player == gNetGame.m_pLocalPlayer->m_number) {
		cNetBicycleState *state = (cNetBicycleState *)Get();
		new CBicycle(m_pNetEntity->GetModelIndex(), state->GetCreatedBy());
		CBicycle *vehicle = (CBicycle *)GetEntity();
		cNetVehicleStates::SetOwner(player, number, t);
		AddState(m_time, new cNetBicycleState(vehicle));
	} else
		cNetVehicleStates::SetOwner(player, number, t);
}

// records the state of the real vehicle
void
cNetBicycleStates::Record(tNetTime t)
{
	if (m_pEntity == nil)
		delete this;
	else
		AddState(t, new cNetBicycleState((CBicycle *)m_pEntity));
}

bool
cNetBicycleStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	if (last < m_states.front().first) { // not there any more
		cNetBicycleState *state = (cNetBicycleState *)FindAt(t);
		tNetChanges<8> changes(0xFFFFFFFF);
		WriteState(writer, state, &changes);
		return true;
	}
	cNetBicycleState *state = (cNetBicycleState *)FindAt(t);
	cNetBicycleState *old = (cNetBicycleState *)FindExactAt(last);
	return WriteChanges(writer, state, old, t - last);
}

bool
cNetBicycleStates::WriteChanges(cNetWriter *writer, cNetBicycleState *state, cNetBicycleState *old, int32 dt)
{
	tNetChanges<8> changes(0);
	Compare(state, old, dt, &changes);
	WriteState(writer, state, &changes);
	return true;
}

void
cNetBicycleStates::Compare(cNetBicycleState *state, cNetBicycleState *old, int32 dt, tNetChanges<8> *c)
{
	if (c->flags[1])
		c->flags[0] |= 1;
	if (!IsSame(old->m_fRightPedalAngle, state->m_fRightPedalAngle))
		c->flags[0] |= 2;
	if (!IsSame(old->m_fLeftPedalAngle, state->m_fLeftPedalAngle))
		c->flags[0] |= 4;
	if (!IsSame(old->m_fCrankAngle, state->m_fCrankAngle))
		c->flags[0] |= 8;
}

void
cNetBicycleStates::WriteState(cNetWriter *writer, cNetBicycleState *state, tNetChanges<8> *c)
{
	uint32 flags = c->flags[0];
	writer->WriteUint32(flags);
	if (flags & 2)
		writer->WriteFloat(state->m_fRightPedalAngle);
	if (flags & 4)
		writer->WriteFloat(state->m_fLeftPedalAngle);
	if (flags & 8)
		writer->WriteFloat(state->m_fCrankAngle);
}

void
cNetBicycleStates::Read(cNetReader *reader, cNetState *s)
{
	cNetBicycleState *state = (cNetBicycleState *)s;
	uint32 flags = reader->ReadUint32();
	if (flags & 2)
		state->m_fRightPedalAngle = reader->ReadFloat();
	if (flags & 4)
		state->m_fLeftPedalAngle = reader->ReadFloat();
	if (flags & 8)
		state->m_fCrankAngle = reader->ReadFloat();
}

void
cNetBicycleStates::FindNodes()
{
	for (int32 i = 0; i < 10; i++)
		m_aNodes[i] = nil;
	CElementGroupModelInfo::FillNodeArray((RslElementGroup *)m_pNetEntity->m_rslObject, m_aNodes);
}

// 0x103BD8
CNetBicycle::CNetBicycle(cNetPedStates *states) { m_vehicleType = VEHICLE_TYPE_BICYCLE; }
CNetBicycle::~CNetBicycle() {}
void
CNetBicycle::Render()
{
}

// The parts of CBicycle::PreRender that need no physics
void
CNetBicycle::PreRender()
{
	cNetBicycleState *state = (cNetBicycleState *)GetStates()->FindAt(GetStates()->GetTime() - gNetGame.m_delay);
	cNetBicycleStates *states = (cNetBicycleStates *)GetStates();
	CColModel *colModel = GetColModel();
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
	CVector pos;
	CMatrix mat;
	CVector contactPoint, contactSpeed;

	// Height of the wheels
	float ratio = 1.0f - states->m_aSuspensionSpringLength[BIKESUSP_F1] / states->m_aSuspensionLineLength[BIKESUSP_F1];
	if (state->m_aSuspensionSpringRatio[BIKESUSP_F2] < state->m_aSuspensionSpringRatio[BIKESUSP_F1])
		ratio = (state->m_aSuspensionSpringRatio[BIKESUSP_F2] - ratio) / (1.0f - ratio);
	else
		ratio = (state->m_aSuspensionSpringRatio[BIKESUSP_F1] - ratio) / (1.0f - ratio);
	float height = colModel->lines[BIKESUSP_F1].p0.z;
	if (ratio > 0.0f)
		height -= ratio * states->m_aSuspensionSpringLength[BIKESUSP_F1];
	state->m_aWheelPosition[BIKEWHEEL_FRONT] += (height - state->m_aWheelPosition[BIKEWHEEL_FRONT]) * 0.75f;

	ratio = 1.0f - states->m_aSuspensionSpringLength[BIKESUSP_R1] / states->m_aSuspensionLineLength[BIKESUSP_R1];
	if (state->m_aSuspensionSpringRatio[BIKESUSP_R2] < state->m_aSuspensionSpringRatio[BIKESUSP_R1])
		ratio = (state->m_aSuspensionSpringRatio[BIKESUSP_R2] - ratio) / (1.0f - ratio);
	else
		ratio = (state->m_aSuspensionSpringRatio[BIKESUSP_R1] - ratio) / (1.0f - ratio);
	height = colModel->lines[BIKESUSP_R1].p0.z;
	if (ratio > 0.0f)
		height -= ratio * states->m_aSuspensionSpringLength[BIKESUSP_R1];
	state->m_aWheelPosition[BIKEWHEEL_REAR] += (height - state->m_aWheelPosition[BIKEWHEEL_REAR]) * 0.75f;

	// Wheel rotation
	float s = Sin(state->m_fSteerAngle);
	float c = Cos(state->m_fSteerAngle);
	CVector frontWheelFwd = Multiply3x3(GetMatrix(), CVector(-s, c, 0.0f));
	CVector rearWheelFwd = GetForward();
	if (state->m_aWheelTimer[BIKESUSP_F1] > 0.0f || state->m_aWheelTimer[BIKESUSP_F2] > 0.0f) {
		contactPoint.x = 0.0f;
		contactPoint.y = (colModel->lines[BIKESUSP_F1].p0.y + colModel->lines[BIKESUSP_F2].p0.y) * 0.5f;
		contactPoint.z = colModel->lines[BIKESUSP_F1].p0.z -
			MinF(states->m_aSuspensionSpringRatio[BIKESUSP_F2], states->m_aSuspensionSpringRatio[BIKESUSP_F1]) *
				states->m_aSuspensionSpringLength[BIKESUSP_F1] -
			0.5f * mi->m_wheelScale;
		contactSpeed = GetSpeed(contactPoint);
		state->m_aWheelSpeed[BIKEWHEEL_FRONT] =
			CVehicle::ProcessWheelRotation(WHEEL_STATE_NORMAL, frontWheelFwd, contactSpeed, 0.5f * mi->m_wheelScale);
		state->m_aWheelRotation[BIKEWHEEL_FRONT] += state->m_aWheelSpeed[BIKEWHEEL_FRONT] * CTimer::GetTimeStep();
	}

	// Crank and pedals
	if (states->m_aNodes[BICYCLE_CRANK]) {
		mat.Attach(RslNodeGetMatrix(states->m_aNodes[BICYCLE_CRANK]));
		pos = mat.GetPosition();
		mat.SetRotate(state->m_fCrankAngle, 0.0f, 0.0f);
		mat.Translate(pos);
		mat.UpdateRW();
	}
	if (states->m_aNodes[BICYCLE_PEDAL_RIGHT]) {
		mat.Attach(RslNodeGetMatrix(states->m_aNodes[BICYCLE_PEDAL_RIGHT]));
		pos = mat.GetPosition();
		mat.SetRotate(state->m_fRightPedalAngle, 0.0f, 0.0f);
		mat.Translate(pos);
		mat.UpdateRW();
	}
	if (states->m_aNodes[BICYCLE_PEDAL_LEFT]) {
		mat.Attach(RslNodeGetMatrix(states->m_aNodes[BICYCLE_PEDAL_LEFT]));
		pos = mat.GetPosition();
		mat.SetRotate(state->m_fLeftPedalAngle, 0.0f, 0.0f);
		mat.Translate(pos);
		mat.UpdateRW();
	}
}
