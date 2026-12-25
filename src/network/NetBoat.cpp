// The boats of the other players in a network game: state, queue of the states, and what stands in the world for it (new in VCS, a
// remainder of the PSP version); see NetAirplane.cpp. PreRender is not written yet. All names ours
#include "netped.h"
#include "vehicle.h"
#include "waterwake.h"
#include "rsl.h"

cNetBoatState::cNetBoatState() {}
cNetBoatState::cNetBoatState(CBoat *boat) {}

cNetBoatStates::cNetBoatStates()
{
	m_pNetEntity = new CNetBoat(this);
}

cNetBoatStates::cNetBoatStates(CBoat *vehicle)
{
	m_pNetEntity = new CNetBoat(this);
	AddState(m_time, new cNetBoatState(vehicle));
}

void cNetBoatStates::SetTime(tNetTime t) { cNetVehicleStates::SetTime(t); }

// The vehicle belongs to another player now. If that is this one, it becomes a real vehicle
void cNetBoatStates::SetOwner(int32 player, int32 number, tNetTime t)
{
	if(player == gNetGame.m_pLocalPlayer->m_number){
		cNetBoatState *state = (cNetBoatState*)Get();
		new CBoat(m_pNetEntity->GetModelIndex(), state->GetCreatedBy());
		CBoat *vehicle = (CBoat*)GetEntity();
		cNetVehicleStates::SetOwner(player, number, t);
		AddState(m_time, new cNetBoatState(vehicle));
	}else
		cNetVehicleStates::SetOwner(player, number, t);
}

// records the state of the real vehicle
void cNetBoatStates::unk_vt2C(tNetTime t)
{
	if(m_pEntity == nil)
		delete this;
	else
		AddState(t, new cNetBoatState((CBoat*)m_pEntity));
}

bool cNetBoatStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	if(last < m_states.front().first){	// not there any more
		cNetBoatState *state = (cNetBoatState*)FindAt(t);
		tNetBoatChanges changes(0xFFFFFFFF);
		WriteState(writer, state, &changes);
		return true;
	}
	cNetBoatState *state = (cNetBoatState*)FindAt(t);
	cNetBoatState *old = (cNetBoatState*)FindExactAt(last);
	return WriteChanges(writer, state, old, t - last);
}

bool cNetBoatStates::WriteChanges(cNetWriter *writer, cNetBoatState *state, cNetBoatState *old, int32 dt)
{
	tNetBoatChanges changes(0);
	Compare(state, old, dt, &changes);
	WriteState(writer, state, &changes);
	return true;
}

void cNetBoatStates::Compare(cNetBoatState *state, cNetBoatState *old, int32 dt, tNetBoatChanges *c)
{
	if(c->vehicle.flags[0])
		c->flags |= 1;
}

void cNetBoatStates::WriteState(cNetWriter *writer, cNetBoatState *state, tNetBoatChanges *c)
{
	uint32 flags = c->flags;
	writer->WriteUint32(flags);
}

void cNetBoatStates::Read(cNetReader *reader, cNetState *state) { reader->ReadUint32(); }

// 0x176E50
CNetBoat::CNetBoat(cNetPedStates *states)
{
	m_vehicleType = VEHICLE_TYPE_BOAT;
	m_wakes[0] = new CWaterWake;
	m_wakes[1] = new CWaterWake;
}

CNetBoat::~CNetBoat()
{
	delete m_wakes[0];
	delete m_wakes[1];
}

void CNetBoat::Render()
{
	m_wakes[0]->Render();
	m_wakes[1]->Render();
}

