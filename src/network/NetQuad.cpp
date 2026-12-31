// The quads of the other players in a network game: state, queue of the states, and what stands in the world for it
// (new in VCS, a remainder of the PSP version); see NetAirplane.cpp. All names ours
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "netped.h"
#include "newvehicles.h"
#include "rsl.h"

RslObject *GetCurrentElementObjectCB(RslObject *object, void *data);

cNetQuadState::cNetQuadState() {}

cNetQuadState::cNetQuadState(CQuad *vehicle) : cNetFourWheelerState(vehicle)
{
	_STL::copy(vehicle->m_aWheelColPoints, End(vehicle->m_aWheelColPoints), m_aWheelColPoints); // a second time
}

cNetQuadStates::cNetQuadStates() { m_pNetEntity = new CNetQuad(this); }

cNetQuadStates::cNetQuadStates(CQuad *vehicle)
{
	m_pNetEntity = new CNetQuad(this);
	cNetQuadStates::InitModel();
	AddState(m_time, new cNetQuadState(vehicle));
}

void
cNetQuadStates::InitModel()
{
	cNetFourWheelerStates::InitModel();
}

void
cNetQuadStates::SetTime(tNetTime t)
{
	cNetFourWheelerStates::SetTime(t);
}

// The vehicle belongs to another player now. If that is this one, it becomes a real vehicle
void
cNetQuadStates::SetOwner(int32 player, int32 number, tNetTime t)
{
	if (player == gNetGame.m_pLocalPlayer->m_number) {
		cNetQuadState *state = (cNetQuadState *)Get();
		new CQuad(m_pNetEntity->GetModelIndex(), state->GetCreatedBy());
		CQuad *vehicle = (CQuad *)GetEntity();
		cNetFourWheelerStates::SetOwner(player, number, t);
		AddState(m_time, new cNetQuadState(vehicle));
	} else
		cNetFourWheelerStates::SetOwner(player, number, t);
}

// records the state of the real vehicle
void
cNetQuadStates::Record(tNetTime t)
{
	if (m_pEntity == nil)
		delete this;
	else
		AddState(t, new cNetQuadState((CQuad *)m_pEntity));
}

bool
cNetQuadStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	if (last < m_states.front().first) { // not there any more
		cNetQuadState *state = (cNetQuadState *)FindAt(t);
		tNetChanges<9> changes(0xFFFFFFFF);
		WriteState(writer, state, changes);
		return true;
	}
	cNetQuadState *state = (cNetQuadState *)FindAt(t);
	cNetQuadState *old = (cNetQuadState *)FindExactAt(last);
	return WriteChanges(writer, state, old, t - last);
}

bool
cNetQuadStates::WriteChanges(cNetWriter *writer, cNetQuadState *state, cNetQuadState *old, int32 dt)
{
	tNetChanges<9> changes(0);
	Compare(state, old, dt, changes);
	WriteState(writer, state, changes);
	return true;
}

void
cNetQuadStates::Compare(cNetQuadState *state, cNetQuadState *old, int32 dt, uint32 *changes)
{
	cNetFourWheelerStates::Compare(state, old, dt, &changes[1]);
	changes[0] |= 1;
}

void
cNetQuadStates::WriteState(cNetWriter *writer, cNetQuadState *state, uint32 *changes)
{
	uint32 flags = changes[0];
	writer->WriteUint32(flags);
	if (flags & 1)
		cNetFourWheelerStates::WriteState(writer, state, &changes[1]);
}

void
cNetQuadStates::Read(cNetReader *reader, cNetState *state)
{
	uint32 flags = reader->ReadUint32();
	if (flags & 1)
		ReadState(reader, (cNetQuadState *)state);
}

void
cNetQuadStates::FindNodes()
{
	cNetFourWheelerStates::FindNodes();
}

// 0x2B64B0
CNetQuad::CNetQuad(cNetPedStates *states) : CNetFourWheeler(states) { m_vehicleType = VEHICLE_TYPE_QUAD; }
CNetQuad::~CNetQuad() {}

void
CNetQuad::Render()
{
	CNetFourWheeler::Render();
}

void
CNetQuad::PreRender()
{
	CNetFourWheeler::PreRender();

	cNetQuadStates *states = (cNetQuadStates *)m_pStates;
	cNetQuadState *state = (cNetQuadState *)states->FindAt(states->GetTime() - gNetGame.m_delay);
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
	CMatrix mat;
	CVector pos;
	CVector wheelPos;

	UpdateWheels(state, mi);

	// from here as in CQuad::PreRender
	mi->GetWheelPosn(CARWHEEL_REAR_LEFT, wheelPos, false);
	CVehicle::SetAxleRotation(states->m_aNodes[QUAD_REAR_AXLE], wheelPos, false,
		state->m_aWheelPosition[CARWHEEL_REAR_LEFT], state->m_aWheelPosition[CARWHEEL_REAR_RIGHT]);

	mi->GetWheelPosn(CARWHEEL_FRONT_LEFT, wheelPos, false);
	float angle;
	if (states->m_aNodes[QUAD_SUSPENSION_LF]) {
		mat.Attach(RslNodeGetMatrix(states->m_aNodes[QUAD_SUSPENSION_LF]));
		pos = mat.GetPosition();
		angle = Atan2(state->m_aWheelPosition[CARWHEEL_FRONT_LEFT] - wheelPos.z, Abs(wheelPos.x));
		mat.SetRotateY(angle);
		mat.Translate(pos);
		mat.UpdateRW();
	}
	if (states->m_aNodes[QUAD_SUSPENSION_RF]) {
		mat.Attach(RslNodeGetMatrix(states->m_aNodes[QUAD_SUSPENSION_RF]));
		pos = mat.GetPosition();
		angle = Atan2(state->m_aWheelPosition[CARWHEEL_FRONT_RIGHT] - wheelPos.z, Abs(wheelPos.x));
		mat.SetRotateY(-angle);
		mat.Translate(pos);
		mat.UpdateRW();
	}
}
