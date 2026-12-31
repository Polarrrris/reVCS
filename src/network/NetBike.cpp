// The bikes of the other players in a network game: state, queue of the states, and what stands in the world for it
// (new in VCS, a remainder of the PSP version); see NetAirplane.cpp. All names ours
#include "netped.h"
#include "vehicle.h"
#include "modelinfo.h"
#include "handling.h"
#include "stl.h"
#include "rsl.h"
#include "collision.h"
#include "general.h"
#include "timer.h"
#include "surface.h"
#include "particle.h"
#include "skidmarks.h"
#include "damagemanager.h"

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

// after CBike::PreRender: the parts of the bike, the smoke and the marks of the rear wheel, the exhaust
void
CNetBike::PreRender()
{
	if (GetStates()->m_nPlayer == gNetGame.m_pLocalPlayer->m_number)
		GetStates()->GetEntity()->PreRender();
	cNetBikeState *state = (cNetBikeState *)GetStates()->FindAt(GetStates()->GetTime() - gNetGame.m_delay);
	cNetBikeStates *myStates = (cNetBikeStates *)GetStates();
	//! MAYBE: as in CAutomobile::PreRender; drawParticles is not used and speed is computed again below, but the
	//! registers show that a condition stood between the two reads of the states
	float speed = DotProduct(state->GetMoveSpeed(), GetForward()) * 179.99986f;
	int32 drawParticles = AbsRef(speed) < 90.0f;
	cNetBikeStates *states = (cNetBikeStates *)GetStates();

	if (states->m_nPlayer != gNetGame.m_pLocalPlayer->m_number &&
		(((cNetBikeState *)states->Get())->m_nStatus == STATUS_PHYSICS ||
			((cNetBikeState *)states->Get())->m_nStatus == STATUS_PLAYER ||
			((cNetBikeState *)states->Get())->m_nStatus == STATUS_PLAYER_PLAYBACKFROMBUFFER ||
			((cNetBikeState *)states->Get())->m_nStatus == STATUS_SIMPLE)) {
		bool bloody = ((cNetBikeState *)myStates->Get())->GetSkidmarkFlag(BIKEWHEEL_REAR);

		// Wheel particles

		if (state->m_aWheelState[BIKEWHEEL_REAR] != WHEEL_STATE_NORMAL &&
			state->m_aWheelColPoints[BIKESUSP_R2].GetSurfaceB() != SURFACE_WATER) {
			if (state->m_aWheelTimer[BIKESUSP_R2] > 0) {
				static float smokeSize = 0.2f;
				const CVector &boxMin = GetColModel()->boundingBox.min;
				float s = 0.8f * Sin(state->m_fLeanLRAngle);
				float leanOffset = boxMin.z * s;
				CVector groundPos = state->m_aWheelColPoints[BIKESUSP_R2].GetPoint();
				if (myStates->m_aSuspensionSpringRatio[BIKESUSP_R1] < 1.0f)
					groundPos = (groundPos + state->m_aWheelColPoints[BIKESUSP_R1].GetPoint()) / 2.0f;
				groundPos += leanOffset * GetRight();
				CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, groundPos + CVector(0.0f, 0.0f, 0.25f),
					CVector(0.0f, 0.0f, 0.0f), nil, smokeSize);

				CSkidmarks::RegisterOne((uint32)this, groundPos, GetForward().x, GetForward().y,
					(eSkidmarkType)state->m_aWheelSkidmarkType[BIKEWHEEL_REAR], &bloody);

				if (state->m_aWheelState[BIKEWHEEL_REAR] == WHEEL_STATE_SPINNING &&
					(CSurfaceTable::GetAdhesionGroup(state->m_aWheelColPoints[BIKESUSP_R2].GetSurfaceB()) ==
							ADHESIVE_HARD ||
						CSurfaceTable::GetAdhesionGroup(state->m_aWheelColPoints[BIKESUSP_R2].GetSurfaceB()) ==
							ADHESIVE_ROAD)) {
					CParticle::AddParticle(PARTICLE_BURNINGRUBBER_SMOKE, groundPos + CVector(0.0f, 0.0f, 0.25f),
						CVector(0.0f, 0.0f, 0.0f));
					CParticle::AddParticle(PARTICLE_BURNINGRUBBER_SMOKE, groundPos + CVector(0.0f, 0.0f, 0.25f),
						CVector(0.0f, 0.0f, 0.05f));
				}
			}
		} else if (state->GetSkidmarkFlag(BIKEWHEEL_REAR) || state->GetSkidmarkFlag(BIKEWHEEL_REAR + 4)) {
			const CVector &boxMin = GetColModel()->boundingBox.min;
			float s = 0.8f * Sin(state->m_fLeanLRAngle);
			float leanOffset = boxMin.z * s;
			CVector groundPos = state->m_aWheelColPoints[BIKESUSP_R2].point + leanOffset * GetRight();

			CSkidmarks::RegisterOne((uint32)this, groundPos, GetForward().x, GetForward().y,
				(eSkidmarkType)state->m_aWheelSkidmarkType[BIKEWHEEL_REAR], &bloody);
		}
	}

	CMatrix mat;
	CVector pos;
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
	CColModel *colModel = mi->GetColModel();

	// Wheel rotation
	float s = Sin(state->m_fSteerAngle);
	float c = Cos(state->m_fSteerAngle);
	CVector frontWheelFwd = Multiply3x3(GetMatrix(), CVector(-s, c, 0.0f));
	CVector rearWheelFwd = state->m_matrix.GetForward();

	// Front fork
	if (states->m_aNodes[BIKE_FORKS_FRONT]) {
		mat.Attach(RslNodeGetMatrix(states->m_aNodes[BIKE_FORKS_FRONT]));
		pos = mat.GetPosition();

		CMatrix rot;
		RslMatrix rslRot;
		CQuaternion quat;
		CVector forkAxis;
		rot.m_attachment = &rslRot;
		rot.SetUnity();
		rot.UpdateRW();

		// Make rotation matrix with front fork as axis
		float s = Sin(DEGTORAD(mi->m_bikeSteerAngle));
		float c = Cos(DEGTORAD(mi->m_bikeSteerAngle));
		forkAxis.x = 0.0f;
		forkAxis.y = s;
		forkAxis.z = -c;
		forkAxis.Normalise();
		quat.Set(&forkAxis, -state->m_fWheelAngle);
		quat.Get(rot.m_attachment);
		rot.Update();

		// Transform fork
		mat.SetUnity();
		mat *= rot;
		mat.Translate(pos);
		mat.UpdateRW();

		if (states->m_aNodes[BIKE_HANDLEBARS]) {
			// Transform handle
			mat.Attach(RslNodeGetMatrix(states->m_aNodes[BIKE_HANDLEBARS]));
			pos = mat.GetPosition();
			if (GetStatus() == STATUS_ABANDONED || GetStatus() == STATUS_WRECKED) {
				mat.SetUnity();
				mat *= rot;
				mat.Translate(pos);
			} else
				mat.SetTranslate(pos.x, pos.y, pos.z);
			mat.UpdateRW();
		}
	}

	// Rear fork
	if (states->m_aNodes[BIKE_FORKS_REAR]) {
		float angle = -asinf(Clamp(
			(state->m_aWheelPosition[BIKEWHEEL_REAR] - states->m_aWheelZ[BIKEWHEEL_REAR]) / states->m_fRearForkLength,
			-1.0f, 1.0f));
		mat.Attach(RslNodeGetMatrix(states->m_aNodes[BIKE_FORKS_REAR]));
		pos = mat.GetPosition();
		mat.SetRotate(angle, 0.0f, 0.0f);
		mat.Translate(pos);
		mat.UpdateRW();
	}

	// Front wheel
	mat.Attach(RslNodeGetMatrix(states->m_aNodes[BIKE_WHEEL_FRONT]));
	pos = mat.GetPosition();
	pos.z = state->m_aWheelPosition[BIKEWHEEL_FRONT] - states->m_fFrontForkZ;
	pos.y = (colModel->lines[BIKESUSP_F1].p0.y + colModel->lines[BIKESUSP_F2].p0.y) * 0.5f - states->m_fFrontForkY;
	pos.y -=
		(state->m_aWheelPosition[BIKEWHEEL_FRONT] - states->m_aWheelZ[BIKEWHEEL_FRONT]) * states->m_fFrontForkSlope;
	if (state->m_wheelStatus[BIKEWHEEL_FRONT] == WHEEL_STATUS_BURST)
		mat.SetRotate(
			state->m_aWheelRotation[BIKEWHEEL_FRONT], 0.0f, 0.05f * Sin(state->m_aWheelRotation[BIKEWHEEL_FRONT]));
	else
		mat.SetRotateX(state->m_aWheelRotation[BIKEWHEEL_FRONT]);
	mat.Translate(pos);
	mat.UpdateRW();

	// and mudguard
	mat.Attach(RslNodeGetMatrix(states->m_aNodes[BIKE_MUDGUARD]));
	mat.px = pos.x;
	mat.py = pos.y;
	mat.pz = pos.z;
	mat.UpdateRW();

	// Rear wheel
	mat.Attach(RslNodeGetMatrix(states->m_aNodes[BIKE_WHEEL_REAR]));
	pos = mat.GetPosition();
	if (state->m_wheelStatus[BIKEWHEEL_REAR] == WHEEL_STATUS_BURST)
		mat.SetRotate(
			state->m_aWheelRotation[BIKEWHEEL_REAR], 0.0f, 0.07f * Sin(state->m_aWheelRotation[BIKEWHEEL_REAR]));
	else
		mat.SetRotateX(state->m_aWheelRotation[BIKEWHEEL_REAR]);
	mat.Translate(pos);
	mat.UpdateRW();

	// Chassis
	if (states->m_aNodes[BIKE_CHASSIS]) {
		mat.Attach(RslNodeGetMatrix(states->m_aNodes[BIKE_CHASSIS]));
		pos = mat.GetPosition();
		const CVector &boxMin = colModel->boundingBox.min;
		float lift = 0.9f * (1.0f - Cos(state->m_fLeanLRAngle));
		pos.z = boxMin.z * lift;
		mat.SetRotateX(-0.05f * Abs(state->m_fLeanLRAngle));
		mat.RotateY(state->m_fLeanLRAngle);
		mat.Translate(pos);
		mat.UpdateRW();
	}

	// Exhaust smoke
	tHandlingData *handling = mi->m_pHandling;
	if (state->bEngineOn && !(handling->ModelFlags & HANDLING_NO_EXHAUST)) {
		speed = DotProduct(state->GetMoveSpeed(), GetForward()) * 179.99986f;
		if (speed < 130.0f) {
			CVector exhaustPos = mi->m_positions[CAR_POS_EXHAUST];

			if (exhaustPos != CVector(0.0f, 0.0f, 0.0f)) {
				CVector dir;
				dir.z = 0.0f;
				if (speed < 10.0f) {
					float s = Sin(state->m_fSteerAngle);
					float c = Cos(state->m_fSteerAngle);
					CVector steerFwd = Multiply3x3(GetMatrix(), CVector(-s, c, 0.0f));
					float r = CGeneral::GetRandomNumberInRange(-0.06f, -0.03f);
					dir.x = r * steerFwd.x;
					dir.y = r * steerFwd.y;
				} else {
					dir.x = state->GetMoveSpeed().x;
					dir.y = state->GetMoveSpeed().y;
				}

				CVector pos1, pos2;
				bool dblExhaust = false;
				pos1 = GetMatrix() * exhaustPos;
				if (handling->ModelFlags & HANDLING_DBL_EXHAUST) {
					CVector otherPos = exhaustPos;
					otherPos.x = -otherPos.x;
					pos2 = GetMatrix() * otherPos;
					dblExhaust = true;
				}

				static float fumesLimit = 2.0f;
				float gas = state->m_fGasPedal;
				float fumes = (gas + 1.1f) * CGeneral::GetRandomNumberInRange(1.0f, 3.0f);
				if (fumes > fumesLimit) {
					CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos1, dir);
					if (dblExhaust)
						CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos2, dir);
				}
			}
		}
	}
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

void
cNetBikeStates::Fix()
{
}
