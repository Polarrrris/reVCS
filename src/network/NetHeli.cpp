// The helicopters of the other players in a network game: state, queue of the states, and what stands in the world for
// it (new in VCS, a remainder of the PSP version); see NetAirplane.cpp. All names ours
#include "netped.h"
#include "heli.h"
#include "rsl.h"
#include "general.h"
#include "timer.h"
#include "vehicle.h"
#include "playerinfo.h"
#include "world.h"

RslObject *GetCurrentElementObjectCB(RslObject *object, void *data);

float gNetHeliRotorSpeedMult = 1.66f; // 0x48A4BC, name ours

cNetHeliState::cNetHeliState() {}

cNetHeliState::cNetHeliState(CHeli *vehicle) : cNetFourWheelerState(vehicle)
{
	_STL::copy(vehicle->m_aWheelColPoints, End(vehicle->m_aWheelColPoints), m_aWheelColPoints); // a second time
}

cNetHeliStates::cNetHeliStates() { m_pNetEntity = new CNetHeli(this); }

cNetHeliStates::cNetHeliStates(CHeli *vehicle)
{
	m_pNetEntity = new CNetHeli(this);
	cNetHeliStates::InitModel();
	AddState(m_time, new cNetHeliState(vehicle));
}

void
cNetHeliStates::InitModel()
{
	cNetFourWheelerStates::InitModel();
}

void
cNetHeliStates::SetTime(tNetTime t)
{
	cNetFourWheelerStates::SetTime(t);
}

// The vehicle belongs to another player now. If that is this one, it becomes a real vehicle
void
cNetHeliStates::SetOwner(int32 player, int32 number, tNetTime t)
{
	if (player == gNetGame.m_pLocalPlayer->m_number) {
		cNetHeliState *state = (cNetHeliState *)Get();
		new CHeli(m_pNetEntity->GetModelIndex(), state->GetCreatedBy());
		CHeli *vehicle = (CHeli *)GetEntity();
		cNetFourWheelerStates::SetOwner(player, number, t);
		AddState(m_time, new cNetHeliState(vehicle));
	} else
		cNetFourWheelerStates::SetOwner(player, number, t);
}

// records the state of the real vehicle
void
cNetHeliStates::Record(tNetTime t)
{
	if (m_pEntity == nil)
		delete this;
	else
		AddState(t, new cNetHeliState((CHeli *)m_pEntity));
}

bool
cNetHeliStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	if (last < m_states.front().first) { // not there any more
		cNetHeliState *state = (cNetHeliState *)FindAt(t);
		tNetChanges<9> changes(0xFFFFFFFF);
		WriteState(writer, state, changes);
		return true;
	}
	cNetHeliState *state = (cNetHeliState *)FindAt(t);
	cNetHeliState *old = (cNetHeliState *)FindExactAt(last);
	return WriteChanges(writer, state, old, t - last);
}

bool
cNetHeliStates::WriteChanges(cNetWriter *writer, cNetHeliState *state, cNetHeliState *old, int32 dt)
{
	tNetChanges<9> changes(0);
	Compare(state, old, dt, changes);
	WriteState(writer, state, changes);
	return true;
}

void
cNetHeliStates::Compare(cNetHeliState *state, cNetHeliState *old, int32 dt, uint32 *changes)
{
	cNetFourWheelerStates::Compare(state, old, dt, &changes[1]);
	if (changes[1] || changes[2])
		changes[0] |= 1;
}

void
cNetHeliStates::WriteState(cNetWriter *writer, cNetHeliState *state, uint32 *changes)
{
	uint32 flags = changes[0];
	writer->WriteUint32(flags);
	if (flags & 1)
		cNetFourWheelerStates::WriteState(writer, state, &changes[1]);
}

void
cNetHeliStates::Read(cNetReader *reader, cNetState *state)
{
	uint32 flags = reader->ReadUint32();
	if (flags & 1)
		ReadState(reader, (cNetHeliState *)state);
}

void
cNetHeliStates::FindNodes()
{
	cNetFourWheelerStates::FindNodes();
	InitDoors();
	HideNode(m_aNodes[5]);
	HideNode(m_aNodes[2]);
	HideNode(m_aNodes[7]);
	HideNode(m_aNodes[4]);
}

// 0x404008
CNetHeli::CNetHeli(cNetPedStates *states) : CNetFourWheeler(states)
{
	m_vehicleType = VEHICLE_TYPE_HELI;
	m_fRotorAngle = 0.0f;
	m_fRearRotorAngle = 0.0f;
}
CNetHeli::~CNetHeli() {}

inline void
FindObject(RslNode *node, RslObject **object)
{
	if (node)
		RslNodeForAllObjects(node, GetCurrentElementObjectCB, object);
}

// a remainder: the objects of the rotors are looked up and not used
void
CNetHeli::Render()
{
	FindState();
	cNetFourWheelerStates *states = (cNetFourWheelerStates *)m_pStates;
	RslObject *object = nil;
	FindObject(states->m_aNodes[12], &object);
	object = nil;
	FindObject(states->m_aNodes[14], &object);
	object = nil;
	FindObject(states->m_aNodes[13], &object);
	object = nil;
	FindObject(states->m_aNodes[15], &object);
	CNetFourWheeler::Render();
}

//! MAYBE: a function of ours
inline bool
IsRCHeli(uint32 model)
{
	return model == MI_RCRAIDER || model == MI_RCGOBLIN;
}

// after CHeli::PreRender: the dust under the rotor and the rotors, which turn with the speed of the state
void
CNetHeli::PreRender()
{
	CNetFourWheeler::PreRender();
	CMatrix mat;
	CVector pos;
	cNetFourWheelerStates *states = (cNetFourWheelerStates *)GetStates();
	cNetHeliState *state = (cNetHeliState *)states->FindAt(states->GetTime() - gNetGame.m_delay);

	if (!IsRCHeli(GetModelIndex()) && state->m_aWheelSpeed[1] > 0.05f) {
		float radius = 10.0f;
		radius += (GetPosition().z - FindPlayerCoors().z - 1.0f - 10.0f) * 0.3f;
		CVehicle::HeliDustGenerate(this, radius, FindPlayerCoors().z, MaxF(16.0f - 4.0f * CTimer::GetTimeStep(), 2.0f));
	}

	if ((uint32)GetModelIndex() == MI_SPARROW_VC || (uint32)GetModelIndex() == MI_SEASPAR ||
		(uint32)GetModelIndex() == MI_MAVERICK_VC || (uint32)GetModelIndex() == MI_VCNMAV ||
		(uint32)GetModelIndex() == MI_POLMAV)
		m_fRotorAngle -= state->m_aWheelSpeed[1] * gNetHeliRotorSpeedMult * CTimer::GetTimeStep();
	else
		m_fRotorAngle -= state->m_aWheelSpeed[1] * CTimer::GetTimeStep();
	while (m_fRotorAngle < -TWOPI)
		m_fRotorAngle += TWOPI;

	if ((uint32)GetModelIndex() == MI_HELI_978)
		m_fRearRotorAngle -= 2.0f * state->m_aWheelSpeed[1] * CTimer::GetTimeStep();
	else
		m_fRearRotorAngle -= 2.3f * state->m_aWheelSpeed[1] * CTimer::GetTimeStep();
	while (m_fRearRotorAngle > TWOPI)
		m_fRearRotorAngle -= TWOPI;

	if (states->m_aNodes[12]) {
		mat.Attach(RslNodeGetMatrix(states->m_aNodes[12]));
		pos = mat.GetPosition();
		mat.SetRotateZ(m_fRotorAngle);
		mat.Translate(pos);
		mat.UpdateRW();
	}
	if (states->m_aNodes[13]) {
		mat.Attach(RslNodeGetMatrix(states->m_aNodes[13]));
		pos = mat.GetPosition();
		mat.SetRotateZ(m_fRotorAngle);
		mat.Translate(pos);
		mat.UpdateRW();
	}
	if (states->m_aNodes[14]) {
		mat.Attach(RslNodeGetMatrix(states->m_aNodes[14]));
		pos = mat.GetPosition();
		mat.SetRotateX(m_fRearRotorAngle);
		mat.Translate(pos);
		mat.UpdateRW();
	}
	if (states->m_aNodes[15]) {
		mat.Attach(RslNodeGetMatrix(states->m_aNodes[15]));
		pos = mat.GetPosition();
		mat.SetRotateX(m_fRearRotorAngle);
		mat.Translate(pos);
		mat.UpdateRW();
	}
}
