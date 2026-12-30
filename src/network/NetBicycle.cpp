// The bicycles of the other players in a network game: state, queue of the states, and what stands in the world for it
// (new in VCS, a remainder of the PSP version); see NetAirplane.cpp. PreRender is not written yet. All names ours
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
