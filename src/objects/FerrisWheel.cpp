// FerrisWheel.cpp: the wheel of the amusement park, new in VCS (0x1755E8). It takes the place of the lift bridge of LCS
#include "formats.h"
#include "ferriswheel.h"
#include "camera.h"
#include "modelindices.h"
#include "object.h"
#include "pools.h"
#include "streaming.h"
#include "timer.h"
#include "world.h"
#include "worldstream.h"

#define ANGLE_BETWEEN_CABINS (TWOPI / NUM_FERRISWHEEL_CABINS)
#define MAX_SPEED 0.05f

extern bool gbDeletingObject;

CEntity *CFerrisWheel::pWheel;
float CFerrisWheel::Speed;
float CFerrisWheel::Angle;
float CFerrisWheel::AngleToGo;
uint8 CFerrisWheel::State;
uint8 CFerrisWheel::bStopRequested;
uint8 CFerrisWheel::bCabinsCreated;
uint8 CFerrisWheel::bCabinModelRequested;
float CFerrisWheel::SwingTurning = 0.001f;
float CFerrisWheel::SwingStopping = 0.001f;
float CFerrisWheel::CabinDistance = 23.0f;
float CFerrisWheel::SwingSpring = 0.1f;
float CFerrisWheel::SwingDamping = 0.95f;
float CFerrisWheel::aSwingSpeed[NUM_FERRISWHEEL_CABINS];
float CFerrisWheel::aSwingAngle[NUM_FERRISWHEEL_CABINS];
CObject *CFerrisWheel::aCabins[NUM_FERRISWHEEL_CABINS];

void
CFerrisWheel::Init()
{
	FindWheel();
}

void
CFerrisWheel::Shutdown()
{
	DeleteCabins();
}

// The level renderer draws the wheel
static inline void
SetAnimatedMatrix(int32 i)
{
	if (cWorldStream::Instance()->m_animated[i].active) {
		cWorldStream *stream = cWorldStream::Instance();
		CMatrix &matrix = CFerrisWheel::pWheel->GetMatrix();
		stream->m_animated[i].changed = 1;
		stream->m_animated[i].original = matrix;
	}
}

void
CFerrisWheel::Update()
{
	if (pWheel == nil)
		return;

	CVector dist = TheCamera.GetPosition() - pWheel->GetPosition();
	float distSq = dist.MagnitudeSqr();
	if (distSq > 300.0f * 300.0f)
		DeleteCabins();
	else if (distSq < 275.0f * 275.0f)
		CreateCabins();

	float swing = 0.0f;
	switch (State) {
	case FERRISWHEEL_STOPPED: Speed = 0.0f; break;
	case FERRISWHEEL_STARTING:
		Speed += CTimer::GetTimeStepInSeconds() * 0.01f;
		swing = SwingTurning;
		if (Speed >= MAX_SPEED) {
			State = FERRISWHEEL_TURNING;
			Speed = MAX_SPEED;
		}
		break;
	case FERRISWHEEL_TURNING:
		Speed = MAX_SPEED;
		if (bStopRequested) {
			float angle = Angle;
			while (angle > TWOPI)
				angle -= TWOPI;
			if (angle < ANGLE_BETWEEN_CABINS)
				angle += ANGLE_BETWEEN_CABINS;
			AngleToGo = ANGLE_BETWEEN_CABINS - fmodf(angle, ANGLE_BETWEEN_CABINS);
			if (AngleToGo < ANGLE_BETWEEN_CABINS / 4.0f)
				AngleToGo += ANGLE_BETWEEN_CABINS;
			State = FERRISWHEEL_STOPPING;
			bStopRequested = false;
		}
		break;
	case FERRISWHEEL_STOPPING:
		if (AngleToGo < ANGLE_BETWEEN_CABINS / 4.0f) {
			Speed = Sin(AngleToGo / (ANGLE_BETWEEN_CABINS / 4.0f)) * MAX_SPEED;
			swing = SwingStopping;
		}
		if (Speed <= 0.003f) {
			State = FERRISWHEEL_STOPPED;
			Speed = 0.0f;
			AngleToGo = 0.0f;
		}
		break;
	}

	if (AngleToGo > 0.0f)
		AngleToGo -= Speed * CTimer::GetTimeStepInSeconds();
	float turn = Speed * CTimer::GetTimeStepInSeconds();
	Angle += turn;
	if (Angle > TWOPI)
		Angle -= TWOPI;

	CMatrix rotation;
	rotation.SetRotateX(turn);
	pWheel->GetMatrix() *= rotation;

	SetAnimatedMatrix(0);
	SetAnimatedMatrix(1);

	if (bCabinsCreated) {
		CVector centre = pWheel->GetPosition();
		CVector arm(0.0f, 0.0f, CabinDistance);
		for (int32 i = 0; i < NUM_FERRISWHEEL_CABINS; i++) {
			if (aCabins[i]) {
				aSwingSpeed[i] += swing;
				aSwingSpeed[i] -= aSwingAngle[i] * SwingSpring;
				aSwingSpeed[i] *= SwingDamping;
				aSwingAngle[i] += aSwingSpeed[i] * CTimer::GetTimeStep();
				rotation.SetRotateX(Angle + i * ANGLE_BETWEEN_CABINS);
				CVector offset = Multiply3x3(arm, rotation);
				CVector oldPos = aCabins[i]->GetPosition();
				CVector pos = centre + offset;
				CVector speed = (1.0f / MaxOp(CTimer::GetTimeStep(), 1.0f)) * (pos - oldPos);
				aCabins[i]->SetMoveSpeed(speed);
				aCabins[i]->SetPosition(pos);
				aCabins[i]->SetOrientation(aSwingAngle[i], 0.0f, PI);
				aCabins[i]->GetMatrix().UpdateRW();
				aCabins[i]->UpdateRslNode();
				aCabins[i]->RemoveAndAdd();
			}
		}
	}
}

void
CFerrisWheel::FindWheel()
{
	CPool<CBuilding> *pool = CPools::GetBuildingPool();
	for (int32 i = 0; i < NUM_FERRISWHEEL_CABINS; i++)
		aCabins[i] = nil;
	pWheel = nil;
	int32 i = pool->GetSize();
	while (--i != -1) {
		CBuilding *building = pool->GetSlot(i);
		if (building && building->GetModelIndex() == gpModelIndices->MI_FERRISWHEEL[0])
			pWheel = building;
	}
}

void
CFerrisWheel::CreateCabins()
{
	if (bCabinsCreated)
		return;
	if (!bCabinModelRequested) {
		CStreaming::RequestModel(gpModelIndices->MI_FERRISWHEEL[1], STREAMFLAGS_DONT_REMOVE, "Ferris Wheel");
		bCabinModelRequested = true;
	}
	if (!CStreaming::HasModelLoaded(gpModelIndices->MI_FERRISWHEEL[1]))
		return;
	for (int32 i = 0; i < NUM_FERRISWHEEL_CABINS; i++) {
		aSwingAngle[i] = 0.0f;
		aSwingSpeed[i] = 0.0f;
		aCabins[i] = new CObject(gpModelIndices->MI_FERRISWHEEL[1], true);
		if (aCabins[i]) {
			aCabins[i]->SetPosition(pWheel->GetPosition());
			aCabins[i]->SetOrientation(0.0f, 0.0f, PI);
			CWorld::Add(aCabins[i]);
			uint8 owner = CONTROLLED_SUB_OBJECT;
			aCabins[i]->ObjectCreatedBy = owner;
		}
	}
	CStreaming::SetModelIsDeletable(gpModelIndices->MI_FERRISWHEEL[1]);
	bCabinModelRequested = false;
	bCabinsCreated = true;
}

void
CFerrisWheel::DeleteCabins()
{
	if (bCabinsCreated) {
		if (bCabinModelRequested) {
			CStreaming::SetModelIsDeletable(gpModelIndices->MI_FERRISWHEEL[1]);
			bCabinModelRequested = false;
		}
		for (int32 i = 0; i < NUM_FERRISWHEEL_CABINS; i++) {
			aSwingAngle[i] = 0.0f;
			aSwingSpeed[i] = 0.0f;
			CWorld::Remove(aCabins[i]);
			gbDeletingObject = true;
			delete aCabins[i];
			gbDeletingObject = false;
			aCabins[i] = nil;
		}
		bCabinsCreated = false;
	}
}

void
CFerrisWheel::Start()
{
	if (State != FERRISWHEEL_TURNING) {
		State = FERRISWHEEL_STARTING;
		bStopRequested = false;
	}
}

void
CFerrisWheel::Stop()
{
	bStopRequested = true;
}

bool
CFerrisWheel::HasStopped()
{
	return State == FERRISWHEEL_STOPPED;
}

CObject *
CFerrisWheel::GetCabin(int32 i)
{
	return aCabins[i];
}
