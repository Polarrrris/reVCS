// The helicopters of the other players in a network game: state, queue of the states, and what stands in the world for it (new in VCS, a
// remainder of the PSP version); see NetAirplane.cpp. PreRender is not written yet. All names ours
#include "netped.h"
#include "heli.h"
#include "rsl.h"

RslObject *GetCurrentElementObjectCB(RslObject *object, void *data);

cNetHeliState::cNetHeliState() {}

cNetHeliState::cNetHeliState(CHeli *vehicle) : cNetFourWheelerState(vehicle)
{
	_STL::copy(vehicle->m_aWheelColPoints, End(vehicle->m_aWheelColPoints), m_aWheelColPoints);	// a second time
}

cNetHeliStates::cNetHeliStates()
{
	m_pNetEntity = new CNetHeli(this);
}

cNetHeliStates::cNetHeliStates(CHeli *vehicle)
{
	m_pNetEntity = new CNetHeli(this);
	cNetHeliStates::InitModel();
	AddState(m_time, new cNetHeliState(vehicle));
}

void cNetHeliStates::InitModel() { cNetFourWheelerStates::InitModel(); }

void cNetHeliStates::SetTime(tNetTime t) { cNetFourWheelerStates::SetTime(t); }

// The vehicle belongs to another player now. If that is this one, it becomes a real vehicle
void cNetHeliStates::SetOwner(int32 player, int32 number, tNetTime t)
{
	if(player == gNetGame.m_pLocalPlayer->m_number){
		cNetHeliState *state = (cNetHeliState*)Get();
		new CHeli(m_pNetEntity->GetModelIndex(), state->GetCreatedBy());
		CHeli *vehicle = (CHeli*)GetEntity();
		cNetFourWheelerStates::SetOwner(player, number, t);
		AddState(m_time, new cNetHeliState(vehicle));
	}else
		cNetFourWheelerStates::SetOwner(player, number, t);
}

// records the state of the real vehicle
void cNetHeliStates::unk_vt2C(tNetTime t)
{
	if(m_pEntity == nil)
		delete this;
	else
		AddState(t, new cNetHeliState((CHeli*)m_pEntity));
}

bool cNetHeliStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	if(last < m_states.front().first){	// not there any more
		cNetHeliState *state = (cNetHeliState*)FindAt(t);
		tNetChanges<9> changes(0xFFFFFFFF);
		WriteState(writer, state, changes);
		return true;
	}
	cNetHeliState *state = (cNetHeliState*)FindAt(t);
	cNetHeliState *old = (cNetHeliState*)FindExactAt(last);
	return WriteChanges(writer, state, old, t - last);
}

bool cNetHeliStates::WriteChanges(cNetWriter *writer, cNetHeliState *state, cNetHeliState *old, int32 dt)
{
	tNetChanges<9> changes(0);
	Compare(state, old, dt, changes);
	WriteState(writer, state, changes);
	return true;
}

void cNetHeliStates::Compare(cNetHeliState *state, cNetHeliState *old, int32 dt, uint32 *changes)
{
	cNetFourWheelerStates::Compare(state, old, dt, &changes[1]);
	if(changes[1] || changes[2])
		changes[0] |= 1;
}

void cNetHeliStates::WriteState(cNetWriter *writer, cNetHeliState *state, uint32 *changes)
{
	uint32 flags = changes[0];
	writer->WriteUint32(flags);
	if(flags & 1)
		cNetFourWheelerStates::WriteState(writer, state, &changes[1]);
}

void cNetHeliStates::Read(cNetReader *reader, cNetState *state)
{
	uint32 flags = reader->ReadUint32();
	if(flags & 1)
		ReadState(reader, (cNetHeliState*)state);
}

inline void HideNode(RslNode *node)
{
	RslObject *object = GetFirstObject(node);
	if(object)
		object->flags = 0;
}

void cNetHeliStates::FindNodes()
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
	unk_180 = 0;
	unk_184 = 0;
}
CNetHeli::~CNetHeli() {}

inline void FindObject(RslNode *node, RslObject **object)
{
	if(node)
		RslNodeForAllObjects(node, GetCurrentElementObjectCB, object);
}

// a remainder: the objects of the rotors are looked up and not used
void CNetHeli::Render()
{
	FindState();
	cNetFourWheelerStates *states = (cNetFourWheelerStates*)m_pStates;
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
