// The airplanes of the other players in a network game: state, queue of the states, and what stands in the world for it
// (0x11D5B0 to 0x120343, new in VCS, a remainder of the PSP version). CNetAirplane::PreRender (0x11E858, 1723
// instructions) is not written yet. All names ours
#include "netped.h"
#include "plane.h"
#include "handling.h"
#include "rsl.h"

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
	unk_180 = 0;
}
CNetAirplane::~CNetAirplane() {}
void
CNetAirplane::Render()
{
	CNetFourWheeler::Render();
}
