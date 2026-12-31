// The states and the drawing that cars, quads, helicopters and airplanes of the other players in a network game have in
// common: the six doors (0x3A36B0 to 0x3A4398, new in VCS). All names ours
#include "netped.h"
#include "vehicle.h"
#include "modelinfo.h"
#include "handling.h"
#include "rsl.h"
#include "stl.h"

inline void *
FourWheelerType()
{
	return (void *)FourWheelerType;
}

cNetFourWheelerState::cNetFourWheelerState()
{
	_STL::fill(m_aWheelTimer, End(m_aWheelTimer), 0);
	_STL::fill(m_aWheelState, End(m_aWheelState), 0);
	_STL::fill(m_aWheelRotation, End(m_aWheelRotation), 0.0f);
	_STL::fill(m_aWheelPosition, End(m_aWheelPosition), 0.0f);
	_STL::fill(m_aWheelSpeed, End(m_aWheelSpeed), 0.0f);
	_STL::fill(m_aSuspensionSpringRatio, End(m_aSuspensionSpringRatio), 0.0f);
	for (int32 i = 0; i < 4; i++)
		memset(&m_aWheelColPoints[i], 0, sizeof(CColPoint));
	_STL::fill(m_aWheelSkidmarkType, End(m_aWheelSkidmarkType), 0);
}

cNetFourWheelerState::cNetFourWheelerState(CAutomobile *car)
{
	_STL::copy(car->m_aWheelColPoints, End(car->m_aWheelColPoints), m_aWheelColPoints);
	_STL::copy(car->m_aSuspensionSpringRatio, End(car->m_aSuspensionSpringRatio), m_aSuspensionSpringRatio);
	_STL::copy(car->m_aWheelTimer, End(car->m_aWheelTimer), m_aWheelTimer);
	_STL::copy(car->m_aWheelSkidmarkType, End(car->m_aWheelSkidmarkType), m_aWheelSkidmarkType);
	_STL::copy(car->m_aWheelRotation, End(car->m_aWheelRotation), m_aWheelRotation);
	_STL::copy(car->m_aWheelPosition, End(car->m_aWheelPosition), m_aWheelPosition);
	_STL::copy(car->m_aWheelSpeed, End(car->m_aWheelSpeed), m_aWheelSpeed);
	_STL::copy(car->m_aWheelState, End(car->m_aWheelState), m_aWheelState);
	m_wheelSkidmarkFlags = 0;
	for (int32 i = 0; i < 4; i++) {
		SetSkidmarkFlag(i, car->m_aWheelSkidmarkBloody[i]);
		SetSkidmarkFlag(i + 4, car->m_aWheelSkidmarkUnk[i]);
	}
	for (uint32 i = 0; i < 6; i++) {
		m_doors[i].m_fAngle = car->Doors[i].m_fAngle;
		m_doors[i].m_fAngVel = car->Doors[i].m_fAngVel;
		m_doors[i].m_fPrevAngle = car->Doors[i].m_fPrevAngle;
		m_doors[i].m_vecSpeed = car->Doors[i].m_vecSpeed;
	}
}

cNetFourWheelerStates::cNetFourWheelerStates() {}

cNetFourWheelerStates::~cNetFourWheelerStates() {}

void
cNetFourWheelerStates::InitModel()
{
	InitDoors();
}

// as in the constructor of CAutomobile
void
cNetFourWheelerStates::InitDoors()
{
	tHandlingData *handling =
		((CVehicleModelInfo *)CModelInfo::GetModelInfo(m_pNetEntity->GetModelIndex()))->m_pHandling;
	if (handling->ModelFlags & 2) {
		m_doors[DOOR_FRONT_LEFT].Init(-HALFPI, 0.0f, 0, 2);
		m_doors[DOOR_FRONT_RIGHT].Init(0.0f, HALFPI, 1, 2);
	} else {
		m_doors[DOOR_FRONT_LEFT].Init(-PI * 0.4f, 0.0f, 0, 2);
		m_doors[DOOR_FRONT_RIGHT].Init(0.0f, PI * 0.4f, 1, 2);
	}
	if (handling->ModelFlags & 1) {
		m_doors[DOOR_REAR_LEFT].Init(-HALFPI, 0.0f, 1, 2);
		m_doors[DOOR_REAR_RIGHT].Init(0.0f, HALFPI, 0, 2);
	} else {
		m_doors[DOOR_REAR_LEFT].Init(-PI * 0.4f, 0.0f, 0, 2);
		m_doors[DOOR_REAR_RIGHT].Init(0.0f, PI * 0.4f, 1, 2);
	}
	if (handling->ModelFlags & HANDLING_REV_BONNET)
		m_doors[DOOR_BONNET].Init(-PI * 0.3f, 0.0f, 1, 0);
	else
		m_doors[DOOR_BONNET].Init(0.0f, PI * 0.3f, 1, 0);
	if (handling->ModelFlags & HANDLING_HANGING_BOOT)
		m_doors[DOOR_BOOT].Init(-PI * 0.4f, 0.0f, 0, 0);
	else if (handling->ModelFlags & HANDLING_TAILGATE_BOOT)
		m_doors[DOOR_BOOT].Init(0.0f, HALFPI, 1, 0);
	else
		m_doors[DOOR_BOOT].Init(-PI * 0.3f, 0.0f, 1, 0);
}

void
cNetFourWheelerStates::SetDoorAngle(cNetFourWheelerState *state, int32 component, int32 door)
{
	if (m_aNodes[component] == nil)
		return;
	CMatrix mat(RslNodeGetMatrix(m_aNodes[component]));
	CVector pos = mat.GetPosition();
	float axes[3] = { 0.0f, 0.0f, 0.0f };
	axes[m_doors[door].m_nAxis] = state->m_doors[door].m_fAngle;
	mat.SetRotate(axes[0], axes[1], axes[2]);
	mat.px = pos.x;
	mat.py = pos.y;
	mat.pz = pos.z;
	mat.UpdateRW();
}

void
cNetFourWheelerStates::SetTime(tNetTime t)
{
	cNetVehicleStates::SetTime(t);
}

// the vehicle belongs to another player now
void
cNetFourWheelerStates::SetOwner(int32 player, int32 number, tNetTime t)
{
	cNetFourWheelerState *state = (cNetFourWheelerState *)Get();
	CAutomobile *car = (CAutomobile *)GetEntity();
	for (int32 i = 0; i < 6; i++) {
		car->Doors[i].m_fAngle = state->m_doors[i].m_fAngle;
		car->Doors[i].m_fAngVel = state->m_doors[i].m_fAngVel;
	}
	cNetVehicleStates::SetOwner(player, number, t);
}

// Which members have to be sent; a member that is not sent keeps its old value, so that small changes add up
void
cNetFourWheelerStates::Compare(cNetFourWheelerState *state, cNetFourWheelerState *old, int32 dt, uint32 *changes)
{
	*changes |= 1;
	if (!IsSame(old->m_hydraulicState, state->m_hydraulicState))
		*changes |= 0x2000;
	for (int32 i = 0; i < 6; i++) {
		if (!IsSame(old->m_doors[i].m_fAngle, state->m_doors[i].m_fAngle))
			*changes |= 2 << i;
		else
			state->m_doors[i].m_fAngle = old->m_doors[i].m_fAngle;
		if (!IsSame(old->m_doors[i].m_fAngVel, state->m_doors[i].m_fAngVel))
			*changes |= 0x80 << i;
		else
			state->m_doors[i].m_fAngVel = old->m_doors[i].m_fAngVel;
	}
}

void
cNetFourWheelerStates::WriteState(cNetWriter *writer, cNetFourWheelerState *state, uint32 *changes)
{
	uint32 flags = *changes;
	writer->WriteUint32(flags);
	if (flags & 0x2000)
		writer->WriteUint16(state->m_hydraulicState);
	for (int32 i = 0; i < 6; i++) {
		if (flags & 2 << i)
			writer->WriteFloat(state->m_doors[i].m_fAngle);
		if (flags & 0x80 << i)
			writer->WriteFloat(state->m_doors[i].m_fAngVel);
	}
}

void
cNetFourWheelerStates::ReadState(cNetReader *reader, cNetFourWheelerState *state)
{
	uint32 flags = reader->ReadUint32();
	if (flags & 0x2000)
		state->m_hydraulicState = reader->ReadUint16();
	for (int32 i = 0; i < 6; i++) {
		if (flags & 2 << i)
			state->m_doors[i].m_fAngle = reader->ReadFloat();
		if (flags & 0x80 << i)
			state->m_doors[i].m_fAngVel = reader->ReadFloat();
	}
}

void
cNetFourWheelerStates::unk_vt4C()
{
}
int32
cNetFourWheelerStates::unk_vt48()
{
	return 0;
}

void
cNetFourWheelerStates::FindNodes()
{
	for (int32 i = 0; i < 29; i++)
		m_aNodes[i] = nil;
	CElementGroupModelInfo::FillNodeArray((RslElementGroup *)m_pNetEntity->m_rslObject, m_aNodes);
}

CNetFourWheeler::CNetFourWheeler(cNetPedStates *states) {}
CNetFourWheeler::~CNetFourWheeler() {}

void
CNetFourWheeler::PreRender()
{
	cNetFourWheelerState *state = (cNetFourWheelerState *)FindState();
	((cNetFourWheelerStates *)m_pStates)->SetDoorAngle(state, CAR_DOOR_LF, DOOR_FRONT_LEFT);
	((cNetFourWheelerStates *)m_pStates)->SetDoorAngle(state, CAR_DOOR_RF, DOOR_FRONT_RIGHT);
	((cNetFourWheelerStates *)m_pStates)->SetDoorAngle(state, CAR_DOOR_LR, DOOR_REAR_LEFT);
	((cNetFourWheelerStates *)m_pStates)->SetDoorAngle(state, CAR_DOOR_RR, DOOR_REAR_RIGHT);
	((cNetFourWheelerStates *)m_pStates)->SetDoorAngle(state, CAR_BONNET, DOOR_BONNET);
	((cNetFourWheelerStates *)m_pStates)->SetDoorAngle(state, CAR_BOOT, DOOR_BOOT);
}

void
CNetFourWheeler::Render()
{
}

// CAutomobile::PreRender, the wheels; the quads use it too
void
CNetFourWheeler::UpdateWheels(cNetFourWheelerState *state, CVehicleModelInfo *mi)
{
	CMatrix mat;
	CVector pos;

	mat.Attach(RslNodeGetMatrix(((cNetFourWheelerStates *)m_pStates)->m_aNodes[CAR_WHEEL_RB]));
	pos = mat.GetPosition();
	pos.z = state->m_aWheelPosition[CARWHEEL_REAR_RIGHT];
	mat.SetRotateX(state->m_aWheelRotation[CARWHEEL_REAR_RIGHT]);
	mat.Scale(mi->m_wheelScale);
	mat.Translate(pos);
	mat.UpdateRW();

	mat.Attach(RslNodeGetMatrix(((cNetFourWheelerStates *)m_pStates)->m_aNodes[CAR_WHEEL_LB]));
	pos = mat.GetPosition();
	pos.z = state->m_aWheelPosition[CARWHEEL_REAR_LEFT];
	mat.SetRotate(-state->m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI);
	mat.Scale(mi->m_wheelScale);
	mat.Translate(pos);
	mat.UpdateRW();

	if (((cNetFourWheelerStates *)m_pStates)->m_aNodes[CAR_WHEEL_RM]) {
		mat.Attach(RslNodeGetMatrix(((cNetFourWheelerStates *)m_pStates)->m_aNodes[CAR_WHEEL_RM]));
		pos = mat.GetPosition();
		pos.z = state->m_aWheelPosition[CARWHEEL_REAR_RIGHT];
		mat.SetRotateX(state->m_aWheelRotation[CARWHEEL_REAR_RIGHT]);
		mat.Scale(mi->m_wheelScale);
		mat.Translate(pos);
		mat.UpdateRW();
	}

	if (((cNetFourWheelerStates *)m_pStates)->m_aNodes[CAR_WHEEL_LM]) {
		mat.Attach(RslNodeGetMatrix(((cNetFourWheelerStates *)m_pStates)->m_aNodes[CAR_WHEEL_LM]));
		pos = mat.GetPosition();
		pos.z = state->m_aWheelPosition[CARWHEEL_REAR_LEFT];
		mat.SetRotate(-state->m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI);
		mat.Scale(mi->m_wheelScale);
		mat.Translate(pos);
		mat.UpdateRW();
	}

	mat.Attach(RslNodeGetMatrix(((cNetFourWheelerStates *)m_pStates)->m_aNodes[CAR_WHEEL_RF]));
	pos = mat.GetPosition();
	pos.z = state->m_aWheelPosition[CARWHEEL_FRONT_RIGHT];
	mat.SetRotate(state->m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, state->m_fSteerAngle);
	mat.Scale(mi->m_wheelScale);
	mat.Translate(pos);
	mat.UpdateRW();

	mat.Attach(RslNodeGetMatrix(((cNetFourWheelerStates *)m_pStates)->m_aNodes[CAR_WHEEL_LF]));
	pos = mat.GetPosition();
	pos.z = state->m_aWheelPosition[CARWHEEL_FRONT_LEFT];
	mat.SetRotate(-state->m_aWheelRotation[CARWHEEL_FRONT_LEFT], 0.0f, PI + state->m_fSteerAngle);
	mat.Scale(mi->m_wheelScale);
	mat.Translate(pos);
	mat.UpdateRW();
}
