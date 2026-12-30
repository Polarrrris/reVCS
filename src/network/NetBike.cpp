// The bikes of the other players in a network game: state, queue of the states, and what stands in the world for it
// (new in VCS, a remainder of the PSP version); see NetAirplane.cpp. PreRender is not written yet. All names ours
#include "netped.h"
#include "vehicle.h"
#include "modelinfo.h"
#include "handling.h"
#include "stl.h"
#include "rsl.h"
#include "collision.h"

cNetBikeState::cNetBikeState() {}

cNetBikeState::cNetBikeState(CBike *bike)
{
	_STL::copy(bike->m_wheelStatus, End(bike->m_wheelStatus), m_wheelStatus);
	_STL::copy(bike->m_aWheelTimer, End(bike->m_aWheelTimer), m_aWheelTimer);
	_STL::copy(bike->m_aWheelState, End(bike->m_aWheelState), m_aWheelState);
	_STL::copy(bike->m_aWheelRotation, End(bike->m_aWheelRotation), m_aWheelRotation);
	_STL::copy(bike->m_aWheelPosition, End(bike->m_aWheelPosition), m_aWheelPosition);
	_STL::copy(bike->m_aWheelSpeed, End(bike->m_aWheelSpeed), m_aWheelSpeed);
	_STL::copy(bike->m_aSuspensionSpringRatio, End(bike->m_aSuspensionSpringRatio), m_aSuspensionSpringRatio);
	_STL::copy(bike->m_aWheelColPoints, End(bike->m_aWheelColPoints), m_aWheelColPoints);
	_STL::copy(bike->m_aWheelSkidmarkType, End(bike->m_aWheelSkidmarkType), m_aWheelSkidmarkType);
	m_fWheelAngle = bike->GetRideAnimData()->m_fWheelAngle;
	m_fLeanLRAngle = bike->GetRideAnimData()->m_fLeanLRAngle;
	m_wheelSkidmarkFlags = 0;
	for (int32 i = 0; i < 2; i++) {
		SetSkidmarkFlag(i, bike->m_aWheelSkidmarkBloody[i]);
		SetSkidmarkFlag(i + 4, bike->m_aWheelSkidmarkUnk[i]);
	}
}

cNetBikeStates::cNetBikeStates() { m_pNetEntity = new CNetBike(this); }

cNetBikeStates::cNetBikeStates(CBike *vehicle)
{
	m_pNetEntity = new CNetBike(this);
	m_fTraction = vehicle->m_fTraction;
	memcpy(m_aSuspensionLineLength, vehicle->m_aSuspensionLineLength, sizeof(m_aSuspensionLineLength));
	memcpy(m_aSuspensionSpringLength, vehicle->m_aSuspensionSpringLength, sizeof(m_aSuspensionSpringLength));
	AddState(m_time, new cNetBikeState(vehicle));
	for (int32 i = 0; i < 4; i++)
		m_aSuspensionSpringRatio[i] = ((cNetBikeState *)Get())->m_aSuspensionSpringRatio[i];
}

void
cNetBikeStates::SetTime(tNetTime t)
{
	cNetVehicleStates::SetTime(t);
	for (int32 i = 0; i < 4; i++)
		m_aSuspensionSpringRatio[i] = ((cNetBikeState *)Get())->m_aSuspensionSpringRatio[i];
}

// as CBike::SetupModelNodes and CBike::SetupSuspensionLines
void
cNetBikeStates::FindNodes()
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_pNetEntity->GetModelIndex());
	for (int32 i = 0; i < 10; i++)
		m_aNodes[i] = nil;
	CElementGroupModelInfo::FillNodeArray((RslElementGroup *)m_pNetEntity->m_rslObject, m_aNodes);

	CColModel *colModel = mi->GetColModel();
	if (colModel->lines == nil) {
		colModel->numLines = 4;
		colModel->lines = (CColLine *)cMainMemoryManager::Instance()->Allocate(4 * sizeof(CColLine)); // no constructors
	}
	m_fFrontForkSlope = Tan(DEGTORAD(mi->m_bikeSteerAngle));

	CVector posn;
	RslMatrix matrix;
	RslMatrix *mat = &matrix;
	RslNode *node = nil;
	RslNode *end;
	float suspOffset = 0.0f;
	bool initialized = false; // always, a remainder of CBike::SetupSuspensionLines
	tHandlingData *handling = mi->m_pHandling;
	for (int32 i = 0; i < 4; i++) {
		if (initialized) {
			posn = colModel->lines[i].p0;
			if (i < 2)
				posn.z = m_aWheelZ[BIKEWHEEL_FRONT];
			else
				posn.z = m_aWheelZ[BIKEWHEEL_REAR];
		} else {
			switch (i) {
			case BIKESUSP_F1:
				node = m_aNodes[BIKE_WHEEL_FRONT];
				suspOffset = 0.25f * mi->m_wheelScale;
				break;
			case BIKESUSP_F2:
				node = m_aNodes[BIKE_WHEEL_FRONT];
				suspOffset = -0.25f * mi->m_wheelScale;
				break;
			case BIKESUSP_R1:
				node = m_aNodes[BIKE_WHEEL_REAR];
				suspOffset = 0.25f * mi->m_wheelScale;
				break;
			case BIKESUSP_R2:
				node = m_aNodes[BIKE_WHEEL_REAR];
				suspOffset = -0.25f * mi->m_wheelScale;
				break;
			}

			end = node;
			*mat = *RslNodeGetMatrix(node);
			node = RslNodeGetParent(node);
			while (node) {
				RslMatrixTransform(mat, RslNodeGetMatrix(node), rslCOMBINEPOSTCONCAT);
				node = RslNodeGetParent(node);
				if (node == end)
					node = nil;
			}
			posn = CVector(mat->pos);
			if (i == BIKESUSP_F1)
				m_aWheelZ[BIKEWHEEL_FRONT] = posn.z;
			else if (i == BIKESUSP_R1) {
				m_aWheelZ[BIKEWHEEL_REAR] = posn.z;

				node = m_aNodes[BIKE_FORKS_REAR];
				end = node;
				*mat = *RslNodeGetMatrix(node);
				node = RslNodeGetParent(node);
				while (node) {
					RslMatrixTransform(mat, RslNodeGetMatrix(node), rslCOMBINEPOSTCONCAT);
					node = RslNodeGetParent(node);
					if (node == end)
						node = nil;
				}
				float dy = posn.y - mat->pos.y;
				float dz = posn.z - mat->pos.z;
				m_fRearForkLength = Sqrt(dy * dy + dz * dz);
			}
			posn.y += suspOffset;
		}

		posn.z += handling->fSuspensionUpperLimit;
		colModel->lines[i].p0 = posn;
		float upper = handling->fSuspensionUpperLimit;
		float lower = handling->fSuspensionLowerLimit;
		posn.z += lower - upper - mi->m_wheelScale * 0.5f;
		colModel->lines[i].p1 = posn;
		m_aSuspensionSpringLength[i] = handling->fSuspensionUpperLimit - handling->fSuspensionLowerLimit;
		m_aSuspensionLineLength[i] = colModel->lines[i].p0.z - colModel->lines[i].p1.z;
	}

	node = m_aNodes[BIKE_FORKS_FRONT];
	end = node;
	*mat = *RslNodeGetMatrix(node);
	node = RslNodeGetParent(node);
	while (node) {
		RslMatrixTransform(mat, RslNodeGetMatrix(node), rslCOMBINEPOSTCONCAT);
		node = RslNodeGetParent(node);
		if (node == end)
			node = nil;
	}
	m_fFrontForkY = mat->pos.y;
	m_fFrontForkZ = mat->pos.z;

	if (colModel->boundingBox.min.z > colModel->lines[0].p1.z)
		colModel->boundingBox.min.z = colModel->lines[0].p1.z;
	float minRadius = colModel->boundingBox.min.Magnitude();
	float maxRadius = colModel->boundingBox.max.Magnitude();
	float radius = MaxF(maxRadius, minRadius);
	if (colModel->boundingSphere.radius < radius)
		colModel->boundingSphere.radius = radius;
}

// The vehicle belongs to another player now. If that is this one, it becomes a real vehicle
void
cNetBikeStates::SetOwner(int32 player, int32 number, tNetTime t)
{
	if (player == gNetGame.m_pLocalPlayer->m_number) {
		cNetBikeState *state = (cNetBikeState *)Get();
		new CBike(m_pNetEntity->GetModelIndex(), state->GetCreatedBy());
		CBike *vehicle = (CBike *)GetEntity();
		_STL::copy(state->m_aWheelTimer, End(state->m_aWheelTimer), vehicle->m_aWheelTimer);
		_STL::copy(state->m_aWheelState, state->m_aWheelState + 2, (int32 *)vehicle->m_aWheelState);
		_STL::copy(state->m_aWheelRotation, state->m_aWheelRotation + 2, vehicle->m_aWheelRotation);
		_STL::copy(state->m_aWheelPosition, state->m_aWheelPosition + 2, vehicle->m_aWheelPosition);
		_STL::copy(state->m_aWheelSpeed, state->m_aWheelSpeed + 2, vehicle->m_aWheelSpeed);
		_STL::copy(
			state->m_aSuspensionSpringRatio, End(state->m_aSuspensionSpringRatio), vehicle->m_aSuspensionSpringRatio);
		_STL::copy(state->m_aWheelColPoints, End(state->m_aWheelColPoints), vehicle->m_aWheelColPoints);
		_STL::copy(state->m_aWheelSkidmarkType, state->m_aWheelSkidmarkType + 2, vehicle->m_aWheelSkidmarkType);
		_STL::copy(state->m_wheelStatus, End(state->m_wheelStatus), vehicle->m_wheelStatus);
		vehicle->GetRideAnimData()->m_fLeanLRAngle = state->m_fLeanLRAngle;
		vehicle->GetRideAnimData()->m_fWheelAngle = state->m_fWheelAngle;
		for (int32 i = 0; i < 2; i++) {
			vehicle->m_aWheelSkidmarkBloody[i] = state->GetSkidmarkFlag(i);
			vehicle->m_aWheelSkidmarkUnk[i] = state->GetSkidmarkFlag(i + 4);
		}
		cNetVehicleStates::SetOwner(player, number, t);
		vehicle->ResetSuspension();
		AddState(m_time, new cNetBikeState(vehicle));
	} else
		cNetVehicleStates::SetOwner(player, number, t);
}

// records the state of the real vehicle
void
cNetBikeStates::Record(tNetTime t)
{
	if (m_pEntity == nil)
		delete this;
	else
		AddState(t, new cNetBikeState((CBike *)m_pEntity));
}

bool
cNetBikeStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	if (last < m_states.front().first) { // not there any more
		cNetBikeState *state = (cNetBikeState *)FindAt(t);
		tNetBikeChanges changes(0xFFFFFFFF);
		WriteState(writer, state, &changes);
		return true;
	}
	cNetBikeState *state = (cNetBikeState *)FindAt(t);
	cNetBikeState *old = (cNetBikeState *)FindExactAt(last);
	return WriteChanges(writer, state, old, t - last);
}

bool
cNetBikeStates::WriteChanges(cNetWriter *writer, cNetBikeState *state, cNetBikeState *old, int32 dt)
{
	tNetBikeChanges changes(0);
	Compare(state, old, dt, &changes);
	if (changes.flags) {
		WriteState(writer, state, &changes);
		return true;
	}
	return false;
}

void
cNetBikeStates::Compare(cNetBikeState *state, cNetBikeState *old, int32 dt, tNetBikeChanges *c)
{
	uint32 *flags = &c->flags;
	if (c->vehicle.flags[0])
		*flags |= 1;
	if (!IsSame(state->m_fWheelAngle, old->m_fWheelAngle))
		*flags |= 2;
	else
		state->m_fWheelAngle = old->m_fWheelAngle;
	if (old->m_wheelStatus[0] != state->m_wheelStatus[0])
		*flags |= 4;
	if (old->m_wheelStatus[1] != state->m_wheelStatus[1])
		*flags |= 8;
	if (old->m_fLeanLRAngle != state->m_fLeanLRAngle)
		*flags |= 0x10;
}

void
cNetBikeStates::WriteState(cNetWriter *writer, cNetBikeState *state, tNetBikeChanges *c)
{
	uint16 flags = c->flags;
	writer->WriteUint16(flags);
	if (flags & 2)
		writer->WriteFloat(state->m_fWheelAngle);
	if (flags & 4)
		writer->WriteUint8(state->m_wheelStatus[0]);
	if (flags & 8)
		writer->WriteUint8(state->m_wheelStatus[1]);
	if (flags & 0x10)
		writer->WriteFloat(state->m_fLeanLRAngle);
}

void
cNetBikeStates::Read(cNetReader *reader, cNetState *s)
{
	cNetBikeState *state = (cNetBikeState *)s;
	uint16 flags = reader->ReadUint16();
	if (flags & 2)
		state->m_fWheelAngle = reader->ReadFloat();
	if (flags & 4)
		state->m_wheelStatus[0] = reader->ReadUint8();
	if (flags & 8)
		state->m_wheelStatus[1] = reader->ReadUint8();
	if (flags & 0x10)
		state->m_fLeanLRAngle = reader->ReadFloat();
}
