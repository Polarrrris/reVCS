// The airplanes of the other players in a network game: state, queue of the states, and what stands in the world for it (0x11D5B0 to 0x120343,
// new in VCS, a remainder of the PSP version). CNetAirplane::PreRender (0x11E858, 1723 instructions) is not written yet. All names ours
#include "netped.h"
#include "plane.h"
#include "handling.h"
#include "rsl.h"

// CAirplane has these as unk_OFFSET, some of them as integers
#define PLANE_FLOAT(member) (*(float*)&plane->member)

cNetAirplaneState::cNetAirplaneState()
{
	unk_370 = 0.0f;
	unk_374 = 0.0f;
	unk_378 = 0.0f;
	unk_37C = 0.0f;
	unk_380 = 0.0f;
	unk_384 = 0.0f;
	unk_388 = 0.0f;
	unk_38C = 0.0f;
}

cNetAirplaneState::cNetAirplaneState(CAirplane *plane) : cNetFourWheelerState(plane)
{
	unk_370 = plane->pFlyingHandling->fAttackLift;
	unk_374 = plane->pFlyingHandling->fGearDownL;
	unk_378 = PLANE_FLOAT(unk_85C);
	unk_37C = PLANE_FLOAT(unk_820);
	unk_380 = PLANE_FLOAT(unk_824);
	unk_384 = PLANE_FLOAT(unk_828);
	unk_388 = PLANE_FLOAT(unk_82C);
	unk_38C = PLANE_FLOAT(unk_864);
}

cNetAirplaneStates::cNetAirplaneStates()
{
	m_pNetEntity = new CNetAirplane(this);
}

cNetAirplaneStates::cNetAirplaneStates(CAirplane *plane)
{
	m_pNetEntity = new CNetAirplane(this);
	cNetAirplaneStates::InitModel();
	AddState(m_time, new cNetAirplaneState(plane));
}

void cNetAirplaneStates::InitModel() { cNetFourWheelerStates::InitModel(); }

void cNetAirplaneStates::SetTime(tNetTime t) { cNetFourWheelerStates::SetTime(t); }

// The airplane belongs to another player now. If that is this one, it becomes a real airplane
void cNetAirplaneStates::SetOwner(int32 player, int32 number, tNetTime t)
{
	if(player == gNetGame.m_pLocalPlayer->m_number){
		cNetAirplaneState *state = (cNetAirplaneState*)Get();
		new CAirplane(m_pNetEntity->GetModelIndex(), state->GetCreatedBy());
		CAirplane *plane = (CAirplane*)GetEntity();
		cNetFourWheelerStates::SetOwner(player, number, t);
		AddState(m_time, new cNetAirplaneState(plane));
	}else
		cNetFourWheelerStates::SetOwner(player, number, t);
}

// records the state of the real airplane
void cNetAirplaneStates::unk_vt2C(tNetTime t)
{
	if(m_pEntity == nil)
		delete this;
	else
		AddState(t, new cNetAirplaneState((CAirplane*)m_pEntity));
}

bool cNetAirplaneStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	if(last < m_states.front().first){	// not there any more
		cNetAirplaneState *state = (cNetAirplaneState*)FindAt(t);
		tNetChanges<9> changes(0xFFFFFFFF);
		WriteState(writer, state, changes);
		return true;
	}
	cNetAirplaneState *state = (cNetAirplaneState*)FindAt(t);
	cNetAirplaneState *old = (cNetAirplaneState*)FindExactAt(last);
	return WriteChanges(writer, state, old, t - last);
}

bool cNetAirplaneStates::WriteChanges(cNetWriter *writer, cNetAirplaneState *state, cNetAirplaneState *old, int32 dt)
{
	tNetChanges<9> changes(0);
	Compare(state, old, dt, changes);
	WriteState(writer, state, changes);
	return true;
}

void cNetAirplaneStates::Compare(cNetAirplaneState *state, cNetAirplaneState *old, int32 dt, uint32 *changes)
{
	cNetFourWheelerStates::Compare(state, old, dt, &changes[1]);
	if(changes[1] || changes[2])
		changes[0] |= 1;
	if(!IsSame(old->unk_370, state->unk_370)) changes[0] |= 2;
	if(!IsSame(old->unk_374, state->unk_374)) changes[0] |= 4;
	if(!IsSame(old->unk_378, state->unk_378)) changes[0] |= 8;
	if(!IsSame(old->unk_37C, state->unk_37C)) changes[0] |= 0x10;
	if(!IsSame(old->unk_380, state->unk_380)) changes[0] |= 0x20;
	if(!IsSame(old->unk_384, state->unk_384)) changes[0] |= 0x40;
	if(!IsSame(old->unk_388, state->unk_388)) changes[0] |= 0x80;
	if(!IsSame(old->unk_38C, state->unk_38C)) changes[0] |= 0x100;
}

void cNetAirplaneStates::WriteState(cNetWriter *writer, cNetAirplaneState *state, uint32 *changes)
{
	uint32 flags = changes[0];
	writer->WriteUint32(flags);
	if(flags & 1) cNetFourWheelerStates::WriteState(writer, state, &changes[1]);
	if(flags & 2) writer->WriteFloat(state->unk_370);
	if(flags & 4) writer->WriteFloat(state->unk_374);
	if(flags & 8) writer->WriteFloat(state->unk_378);
	if(flags & 0x10) writer->WriteFloat(state->unk_37C);
	if(flags & 0x20) writer->WriteFloat(state->unk_380);
	if(flags & 0x40) writer->WriteFloat(state->unk_384);
	if(flags & 0x80) writer->WriteFloat(state->unk_388);
	if(flags & 0x100) writer->WriteFloat(state->unk_38C);
}

void cNetAirplaneStates::Read(cNetReader *reader, cNetState *s)
{
	cNetAirplaneState *state = (cNetAirplaneState*)s;
	uint32 flags = reader->ReadUint32();
	if(flags & 1) ReadState(reader, state);
	if(flags & 2) state->unk_370 = reader->ReadFloat();
	if(flags & 4) state->unk_374 = reader->ReadFloat();
	if(flags & 8) state->unk_378 = reader->ReadFloat();
	if(flags & 0x10) state->unk_37C = reader->ReadFloat();
	if(flags & 0x20) state->unk_380 = reader->ReadFloat();
	if(flags & 0x40) state->unk_384 = reader->ReadFloat();
	if(flags & 0x80) state->unk_388 = reader->ReadFloat();
	if(flags & 0x100) state->unk_38C = reader->ReadFloat();
}

inline void HideNode(RslNode *node)
{
	RslObject *object = GetFirstObject(node);
	if(object)
		object->flags = 0;
}

void cNetAirplaneStates::FindNodes()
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
void CNetAirplane::Render() { CNetFourWheeler::Render(); }
