// The boats of the other players in a network game: state, queue of the states, and what stands in the world for it
// (new in VCS, a remainder of the PSP version); see NetAirplane.cpp. All names ours
#include "general.h"
#include "netped.h"
#include "vehicle.h"
#include "waterwake.h"
#include "rsl.h"
#include "camera.h"
#include "modelinfo.h"
#include "particle.h"
#include "timecycle.h"
#include "visibility.h"
#include "waterlevel.h"

cNetBoatState::cNetBoatState() {}
cNetBoatState::cNetBoatState(CBoat *boat) {}

cNetBoatStates::cNetBoatStates() { m_pNetEntity = new CNetBoat(this); }

cNetBoatStates::cNetBoatStates(CBoat *vehicle)
{
	m_pNetEntity = new CNetBoat(this);
	AddState(m_time, new cNetBoatState(vehicle));
}

void
cNetBoatStates::SetTime(tNetTime t)
{
	cNetVehicleStates::SetTime(t);
}

// The vehicle belongs to another player now. If that is this one, it becomes a real vehicle
void
cNetBoatStates::SetOwner(int32 player, int32 number, tNetTime t)
{
	if (player == gNetGame.m_pLocalPlayer->m_number) {
		cNetBoatState *state = (cNetBoatState *)Get();
		new CBoat(m_pNetEntity->GetModelIndex(), state->GetCreatedBy());
		CBoat *vehicle = (CBoat *)GetEntity();
		cNetVehicleStates::SetOwner(player, number, t);
		AddState(m_time, new cNetBoatState(vehicle));
	} else
		cNetVehicleStates::SetOwner(player, number, t);
}

// records the state of the real vehicle
void
cNetBoatStates::Record(tNetTime t)
{
	if (m_pEntity == nil)
		delete this;
	else
		AddState(t, new cNetBoatState((CBoat *)m_pEntity));
}

bool
cNetBoatStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	if (last < m_states.front().first) { // not there any more
		cNetBoatState *state = (cNetBoatState *)FindAt(t);
		tNetBoatChanges changes(0xFFFFFFFF);
		WriteState(writer, state, &changes);
		return true;
	}
	cNetBoatState *state = (cNetBoatState *)FindAt(t);
	cNetBoatState *old = (cNetBoatState *)FindExactAt(last);
	return WriteChanges(writer, state, old, t - last);
}

bool
cNetBoatStates::WriteChanges(cNetWriter *writer, cNetBoatState *state, cNetBoatState *old, int32 dt)
{
	tNetBoatChanges changes(0);
	Compare(state, old, dt, &changes);
	WriteState(writer, state, &changes);
	return true;
}

void
cNetBoatStates::Compare(cNetBoatState *state, cNetBoatState *old, int32 dt, tNetBoatChanges *c)
{
	if (c->vehicle.flags[0])
		c->flags |= 1;
}

void
cNetBoatStates::WriteState(cNetWriter *writer, cNetBoatState *state, tNetBoatChanges *c)
{
	writer->WriteUint32(c->flags);
}

void
cNetBoatStates::Read(cNetReader *reader, cNetState *state)
{
	reader->ReadUint32();
}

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

void
CNetBoat::Render()
{
	m_wakes[0]->Render();
	m_wakes[1]->Render();
}

// The splashes at the bow, as in CVehicle::AddBowSplashes
void
CNetBoat::PreRender()
{
	m_wakes[0]->Update();
	m_wakes[1]->Update();

	cNetBoatState *state = (cNetBoatState *)GetStates()->FindAt(GetStates()->GetTime() - gNetGame.m_delay);
	RslRGBA splashColor = pTimeCycle->GetSplashColour(0.5f, 0.5f, 160, 196);
	RslRGBA jetColor = pTimeCycle->GetSplashColour(0.6f, 0.85f, 196, 228);
	float speed = state->m_vecMoveSpeed.Magnitude2D();
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
	tBoatHandlingData *handling = mi ? mi->m_pBoatHandling : nil;
	const float lifeMult = 1000.0f;
	const float lifeBase = 300.0f;

	if (speed > 0.05f && GetUp().z > 0.0f && IsVisible() && handling) {
		float front = GetColModel()->boundingBox.max.y * handling->fSplashPosFront;
		float splashSize = speed * handling->fSplashSize;

		CVector dirLeft, dirRight, posLeft, posRight;

		dirRight = handling->fSplashDirMult * state->m_vecMoveSpeed;
		dirRight.z += handling->fSplashUpMult * speed;
		dirLeft = dirRight;
		CVector side = speed * (handling->fSplashSideMult * GetRight());
		dirRight += side;
		dirLeft -= side;

		// more on the outer side of a bend
		CVector turnSpeed = state->m_vecTurnSpeed;
		//! GUESS: unused, inferred from the size of the frame, as in CVehicle::AddBowSplashes
		CVector unused;
		float turn = turnSpeed.z * 70.0f;
		if (turn > 0.0f)
			dirRight += turn * dirRight;
		if (turn < 0.0f)
			dirLeft += -turn * dirLeft;

		CVector sideOffset = handling->fSplashPosSide * GetRight();
		CVector frontOffset = front * GetForward();
		posRight = GetPosition() + sideOffset + frontOffset;
		posRight.z += handling->fSplashPosUp;
		posLeft = GetPosition() - sideOffset + frontOffset;
		posLeft.z += handling->fSplashPosUp;

		if (splashSize > 0.75f)
			splashSize = 0.75f;

		float waterLevel;
		float deltaVolume = 0.0f;
		dirRight.z += 0.0003f * deltaVolume;
		CWaterLevel::GetWaterLevel(posRight.x, posRight.y, posRight.z, &waterLevel, true);
		if (posRight.z - waterLevel < 3.0f &&
			CVisibilityComponents::GetDistanceSquaredFromCamera((RslV3 *)&posRight) <
				SQR(70.0f * TheCamera.GenerationDistMultiplier)) {
			posRight.z = waterLevel;
			CParticle::AddParticle(PARTICLE_CAR_SPLASH, posRight, 0.75f * dirRight, nil, splashSize + 0.1f, splashColor,
				CGeneral::GetRandomNumberInRange(0.0f, 10.0f), CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1,
				lifeBase + lifeMult * dirRight.z);
			CParticle::AddParticle(PARTICLE_BOAT_SPLASH, posRight, dirRight, nil, splashSize, jetColor,
				CGeneral::GetRandomNumberInRange(0.0f, 0.4f), CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 0,
				lifeBase + lifeMult * dirRight.z);
			m_wakes[1]->AddPoint(posRight, dirRight, side);
		}

		dirLeft.z += 0.0003f * deltaVolume;
		CWaterLevel::GetWaterLevel(posLeft.x, posLeft.y, posLeft.z, &waterLevel, true);
		if (posLeft.z - waterLevel < 3.0f &&
			CVisibilityComponents::GetDistanceSquaredFromCamera((RslV3 *)&posLeft) <
				SQR(70.0f * TheCamera.GenerationDistMultiplier)) {
			posLeft.z = waterLevel;
			CParticle::AddParticle(PARTICLE_CAR_SPLASH, posLeft, 0.75f * dirLeft, nil, splashSize + 0.1f, splashColor,
				CGeneral::GetRandomNumberInRange(0.0f, 10.0f), CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1,
				lifeBase + lifeMult * dirLeft.z);
			CParticle::AddParticle(PARTICLE_BOAT_SPLASH, posLeft, dirLeft, nil, splashSize, jetColor,
				CGeneral::GetRandomNumberInRange(0.0f, 0.4f), CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 0,
				lifeBase + lifeMult * dirLeft.z);
			m_wakes[0]->AddPoint(posLeft, dirLeft, -side);
		}
	}
}
