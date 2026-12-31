// Boat.cpp: CBoat. Functions in address order (0x17CED0 ... 0x1837E0)
#include "vehicle.h"
#include "handling.h"
#include "ped.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "pools.h"
#include "camera.h"
#include "weather.h"
#include "shadows.h"
#include "explosion.h"
#include "darkel.h"
#include "object.h"
#include "streaming.h"
#include "render.h"
#include "pad.h"
#include "modelindices.h"
#include "buoyancy.h"
#include "particle.h"
#include "particleobject.h"
#include "timecycle.h"
#include "waterlevel.h"
#include "carctrl.h"
#include "carai.h"
#include "visibility.h"
#include "game.h"
#include "waterwake.h"
#include "weapon.h"
#include "stats.h"
#include "animation.h"
#include "dmaudio.h"

#define INVALID_ORIENTATION (-9999.99f)
extern RslPixelData *gpWaterPixelData;

float CBoat::MAX_WAKE_LENGTH = 50.0f;
float CBoat::MIN_WAKE_INTERVAL = 2.0f;
float CBoat::WAKE_LIFETIME = 150.0f;

CVehicle *CBoat::apNodeWakeGeneratingBoats[4];

static uint16 KeepWaterOutIndices[6];
static cVertex3D KeepWaterOutVertices[4];

static RslObject *
GetBoatElementObjectCB(RslObject *object, void *data)
{
	if (RslElementGetFlags((RslElement *)object) & 4)
		*(RslObject **)data = object;
	return object;
}

CBoat::CBoat(int32 id, uint8 CreatedBy) : CVehicle(CreatedBy)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(id);
	if (id == MI_JETSKI)
		m_vehType = VEHICLE_TYPE_JETSKI;
	else
		m_vehType = VEHICLE_TYPE_BOAT;
	m_nEngineSoundFreq = 0;
	m_vehClassType = VEHICLE_TYPE_BOAT;
	m_nEngineSoundVolume = 0;
	m_fAccelerate = 0.0f;
	m_fBrake = 0.0f;
	m_fSteeringLeftRight = 0.0f;
	m_fMovingRotation = 0.0f;
	m_fMovingSpeed = 0.0f;
	m_skimmerThingTimer = 0.0f;
	m_nPoliceShoutTimer = CTimer::GetTimeInMilliseconds();
	m_fLeanUDInput = 0.0f;
	m_fLeanLRInput = 0.0f;
	m_fRiderLeanLR = 0.0f;
	m_fRiderLeanUD = 0.0f;
	m_rideAnim.m_animGroup = ASSOCGRP_BIKE_STANDARD;
	SetModelIndex(id);

	pHandling = mi->m_pHandling;
	pFlyingHandling = mi->m_pFlyingHandling;
	pBoatHandling = mi->m_pBoatHandling;
	pJetskiHandling = (tJetskiHandlingData *)mi->m_pJetskiHandling;
	ChooseColours();
	ChooseRadioStation();

	m_fMass = pHandling->GetMass();
	m_fTurnMass = pHandling->GetTurnMass() * 0.5f;
	m_vecCentreOfMass = pHandling->CentreOfMass;
	if (pHandling->fDragMult > 0.01f)
		m_fAirResistance = pHandling->fDragMult * 0.0005f;
	else
		m_fAirResistance = pHandling->fDragMult;
	m_fElasticity = 0.1f;
	m_fBuoyancy = pHandling->fBuoyancy;
	m_fSteerAngle = 0.0f;
	m_fGasPedal = 0.0f;
	m_fBrakePedal = 0.0f;

	bBoatInWater = true;
	m_fVolumeUnderWater = 7.0f;
	m_boat_unused3 = 0;
	m_fPrevVolumeUnderWater = 7.0f;
	m_fJumpForce = 0.0f;
	unk_434 = 0;
	m_fDamage = 0.0f;
	m_pSetOnFireEntity = nil;

	bPropellerInWater = true;

	m_bIsAnchored = true;
	m_fOrientation = INVALID_ORIENTATION;
	bIsInWater = true;
	bTouchingWater = true;
	m_pWakeTrail = new CWakeTrail;

	m_nAmmoInClip = 20;

	if (CEntity::GetModelIndex() == MI_MARQUIS) {
		float maxAngle = PI / 10.0f;
		m_boom.Init(-PI / 10.0f, maxAngle, 0, 2);
	} else {
		float maxAngle = PI / 5.0f;
		m_boom.Init(-PI / 5.0f, maxAngle, 0, 2);
	}

	m_pWaterWakeLeft = new CWaterWake;
	m_pWaterWakeRight = new CWaterWake;
	m_fSinkDepth = 0.0f;
	if (CEntity::GetModelIndex() == MI_PREDATOR)
		bHasFixedMachineGuns = true;
}

void
CBoat::SetModelIndex(uint32 id)
{
	CVehicle::SetModelIndex(id);
	SetupModelNodes();
}

void
CBoat::SetupModelNodes()
{
	for (int32 i = 0; i < NUM_BOAT_NODES; i++)
		m_aBoatNodes[i] = 0;
	CElementGroupModelInfo::FillNodeArray((RslElementGroup *)m_rslObject, m_aBoatNodes);
}

void
CBoat::GetComponentWorldPosition(int32 component, CVector &pos)
{
	pos = CVector(RslNodeGetLTM(m_aBoatNodes[component])->pos);
}

bool
CBoat::IsComponentPresent(int32 component)
{
	return true;
}

// what the rider does with the wave jump of a jet ski, names ours
float fJetskiUnk474 = 0.707f;
float fJetskiJumpImpulseMult = 0.3f;
float fJetskiMaxJump = 50.0f;
float fJetskiJumpLeanBack = 0.3f;
float fJetskiJumpLeanForward = 1.0f;
float fJetskiJumpLeanSide = 1.0f;
float fJetskiJumpForwardZ = 0.5f;
float fJetskiJumpTurnForce = 100.0f;
float fPropellerOutOfWaterMult = 0.5f;
float fJetskiHandlebarMult = -5.5f;
float fJetskiHandlebarMax = 1.023f;

void
CBoat::PreRender()
{
	CVehicle::PreRender();

	CMatrix matrix;
	CVector pos;
	int32 alpha;
	RslElement *element = 0;
	RslElement **pElement = &element;

	if (GetModelIndex() == MI_SKIMMER) {
		m_fMovingRotation += m_fMovingSpeed * CTimer::GetTimeStep();
		m_fMovingRotation = fmodf(m_fMovingRotation, TWOPI);
		alpha = (1.0f - MinF(2.0f * m_fMovingSpeed * 8.0f / PI, 1.0f)) * 255.0f;
		if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PLAYER_REMOTE) {
			if (m_aBoatNodes[BOAT_RUDDER]) {
				float roll = Sin(m_fSteerAngle) * DEGTORAD(22.0f);
				matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_RUDDER]), false);
				pos = matrix.GetPosition();
				matrix.SetRotate(0.0f, 0.0f, -m_fSteerAngle);
				matrix.Rotate(0.0f, roll, 0.0f);
				matrix.Translate(pos);
				matrix.UpdateRW();
			}
			if (m_aBoatNodes[BOAT_FLAP_LEFT]) {
				matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_FLAP_LEFT]), false);
				pos = matrix.GetPosition();
				matrix.SetRotateX(-m_fSteerAngle);
				matrix.Translate(pos);
				matrix.UpdateRW();
			}
			if (m_aBoatNodes[BOAT_FLAP_RIGHT]) {
				matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_FLAP_RIGHT]), false);
				pos = matrix.GetPosition();
				matrix.SetRotateX(m_fSteerAngle);
				matrix.Translate(pos);
				matrix.UpdateRW();
			}
			if (m_aBoatNodes[BOAT_REARFLAP_LEFT]) {
				matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_REARFLAP_LEFT]), false);
				pos = matrix.GetPosition();
				matrix.SetRotateX(-CPad::GetPad(0)->GetSteeringUpDown() / 128.0f);
				matrix.Translate(pos);
				matrix.UpdateRW();
			}
			if (m_aBoatNodes[BOAT_REARFLAP_RIGHT]) {
				matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_REARFLAP_RIGHT]), false);
				pos = matrix.GetPosition();
				matrix.SetRotateX(-CPad::GetPad(0)->GetSteeringUpDown() / 128.0f);
				matrix.Translate(pos);
				matrix.UpdateRW();
			}
		}

		// the propeller, taken over from the helicopters with their node numbers
		int32 rotor = BOAT_STATIC_ROTOR;
		int32 movingRotor = BOAT_MOVING_ROTOR;
		float dir = 1.0f;
		RslElement *rotorElement = 0;
		RslElement **pRotorElement = &rotorElement;
		int32 movingAlpha = 150;
		while (rotor != 0) {
			if (m_aBoatNodes[rotor]) {
				SetNodeRotation(m_aBoatNodes[rotor], 1, true, 2.0f * dir * m_fMovingRotation);
				rotorElement = 0;
				RslNodeForAllObjects(m_aBoatNodes[rotor], GetCurrentElementObjectCB, pRotorElement);
				if (rotorElement)
					SetComponentElementAlpha(rotorElement, alpha);
			}
			if (m_aBoatNodes[movingRotor]) {
				SetNodeRotation(m_aBoatNodes[movingRotor], 1, true, -dir * m_fMovingRotation);
				rotorElement = 0;
				RslNodeForAllObjects(m_aBoatNodes[movingRotor], GetCurrentElementObjectCB, pRotorElement);
				if (rotorElement)
					SetComponentElementAlpha(rotorElement, MaxR(movingAlpha - alpha, 0));
			}
			if (rotor == HELI_STATIC_ROTOR) {
				rotor = HELI_STATIC_ROTOR2;
				movingRotor = HELI_MOVING_ROTOR2;
				dir = -1.0f;
			} else
				rotor = 0;
		}

		if (m_aBoatNodes[BOAT_MOVING]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_MOVING]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateY(m_fMovingRotation);
			matrix.Translate(pos);
			matrix.UpdateRW();

			element = 0;
			RslNodeForAllObjects(m_aBoatNodes[BOAT_MOVING], GetBoatElementObjectCB, pElement);
			if (element)
				SetComponentElementAlpha(element, alpha);
		}
		if (m_aBoatNodes[BOAT_WINDSCREEN]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_WINDSCREEN]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateY(-m_fMovingRotation);
			matrix.Translate(pos);
			matrix.UpdateRW();

			element = 0;
			RslNodeForAllObjects(m_aBoatNodes[BOAT_WINDSCREEN], GetBoatElementObjectCB, pElement);
			if (element)
				SetComponentElementAlpha(element, MaxR(150 - alpha, 0));
		}
		CShadows::StoreShadowForVehicle(this, VEH_SHD_TYPE_SEAPLANE);
	} else if (GetModelIndex() == MI_DINGHY || GetModelIndex() == MI_COASTG || GetModelIndex() == MI_RIO ||
		GetModelIndex() == MI_SQUALO || GetModelIndex() == MI_BOAT_225 || GetModelIndex() == MI_MARQUIS) {
		if (m_aBoatNodes[BOAT_RUDDER]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_RUDDER]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateZ(-m_fSteerAngle);
			matrix.Translate(pos);
			matrix.UpdateRW();
		}
		if (m_aBoatNodes[BOAT_REARFLAP_LEFT]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_REARFLAP_LEFT]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateZ(-m_fSteerAngle);
			matrix.Translate(pos);
			matrix.UpdateRW();
		}
		if (m_aBoatNodes[BOAT_REARFLAP_RIGHT]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_REARFLAP_RIGHT]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateZ(-m_fSteerAngle);
			matrix.Translate(pos);
			matrix.UpdateRW();
		}
	}

	if (GetModelIndex() == MI_RIO || GetModelIndex() == MI_MARQUIS) {
		if (m_aBoatNodes[BOAT_FLAP_LEFT]) {
			float axes[3] = { 0.0f, 0.0f, 0.0f };
			CDoor &boom = m_boom;
			boom.Process(this);
			axes[boom.GetAxis()] = boom.GetAngle();
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_FLAP_LEFT]), false);
			pos = matrix.GetPosition();
			matrix.SetRotate(axes[0], axes[1], axes[2]);
			matrix.Translate(pos);
			matrix.UpdateRW();
		}
	}

	if (GetModelIndex() == MI_RIO) {
		// that little wind propeller
		if (m_aBoatNodes[BOAT_FLAP_RIGHT]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_FLAP_RIGHT]), false);
			pos = matrix.GetPosition();

			float flapHeading = matrix.GetForward().Heading();
			float boatHeading = GetForward().Heading();
			float rot = -DEGTORAD(45.0f) - (flapHeading + boatHeading);
			CGeneral::LimitRadianAngle(rot);
			if (rot > HALFPI)
				rot = PI - rot;
			else if (rot < -HALFPI)
				rot = -PI - rot;
			if (rot > (0.35f * PI))
				rot = (0.35f * PI);
			else if (rot < -(0.35f * PI))
				rot = -(0.35f * PI);
			m_fMovingSpeed += rot * (0.008f * CWeather::Wind + 0.002f);
			m_fMovingSpeed *=
				Pow(0.9985f, CTimer::GetTimeStep()) * (1.0f / (500.0f * m_fMovingSpeed * m_fMovingSpeed + 1.0f));

			matrix.SetRotateZ(flapHeading + m_fMovingSpeed * CTimer::GetTimeStep());
			matrix.Translate(pos);
			matrix.UpdateRW();
		}
		if (m_aBoatNodes[BOAT_MOVING]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_MOVING]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateY(m_fMovingRotation);
			matrix.Translate(pos);
			matrix.UpdateRW();

			CVector speed = GetMoveSpeed() + (CWeather::Wind + 0.15f) * 0.4f * CVector(0.707f, 0.707f, 0.0f);
			m_fMovingRotation += speed.Magnitude() * CTimer::GetTimeStep();
		}
	} else if (GetModelIndex() == MI_PREDATOR || GetModelIndex() == MI_REEFER) {
		if (m_aBoatNodes[BOAT_MOVING]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_MOVING]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateZ(m_fMovingRotation);
			matrix.Translate(pos);
			matrix.UpdateRW();
			if (CVehicle::bWheelsOnlyCheat)
				RslElementRender((RslElement *)GetFirstObject(m_aBoatNodes[BOAT_MOVING]));
		}
		m_fMovingRotation += 0.02f * CTimer::GetTimeStep();
	}

	// the handlebar
	if (m_vehType == VEHICLE_TYPE_JETSKI && m_aBoatNodes[BOAT_MOVING]) {
		matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_MOVING]), false);
		pos = matrix.GetPosition();
		float angle = m_vecTurnSpeed.z * fJetskiHandlebarMult;
		angle = Clamp(angle, -fJetskiHandlebarMax, fJetskiHandlebarMax);
		matrix.SetRotateY(angle);
		matrix.Translate(pos);
		matrix.UpdateRW();
	}
}

void
CBoat::Render()
{
	((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))
		->SetVehicleColour(m_currentColour1, m_currentColour2);
	m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 3000;
	if (!CVehicle::bWheelsOnlyCheat)
		CEntity::Render();
}

// draws nothing visible, but writes depth: no water inside the boat
void
CBoat::RenderWaterOutPolys()
{
	if (GetStatus() == STATUS_WRECKED || CEntity::GetModelIndex() == MI_SKIMMER ||
		CEntity::GetModelIndex() == MI_JETSKI)
		return;
	KeepWaterOutIndices[0] = 0;
	KeepWaterOutIndices[1] = 2;
	KeepWaterOutIndices[2] = 1;
	KeepWaterOutIndices[3] = 1;
	KeepWaterOutIndices[4] = 2;
	KeepWaterOutIndices[5] = 3;
	KeepWaterOutVertices[0].SetRGBA(255, 255, 255, 0);
	KeepWaterOutVertices[1].SetRGBA(255, 255, 255, 0);
	KeepWaterOutVertices[2].SetRGBA(255, 255, 255, 0);
	KeepWaterOutVertices[3].SetRGBA(255, 255, 255, 0);
	float x1, y1, z1, x2, z2;
	switch (CEntity::GetModelIndex()) {
	case MI_SPEEDER:
		x1 = 1.0f;
		y1 = 3.5f;
		z1 = 1.0f;
		x2 = 1.24f;
		z2 = 1.0f;
		KeepWaterOutVertices[0].SetPos(-x1, y1, z1);
		KeepWaterOutVertices[1].SetPos(x1, y1, z1);
		KeepWaterOutVertices[2].SetPos(-x2, -1.367f, z2);
		KeepWaterOutVertices[3].SetPos(x2, -1.367f, z2);
		break;
	case MI_REEFER:
		KeepWaterOutVertices[2].SetPos(-1.9f, 2.83f, 1.0f);
		KeepWaterOutVertices[3].SetPos(1.9f, 2.83f, 1.0f);
		KeepWaterOutVertices[0].SetPos(-1.66f, -4.48f, 0.83f);
		KeepWaterOutVertices[1].SetPos(1.66f, -4.48f, 0.83f);
		break;
	case MI_PREDATOR:
		KeepWaterOutVertices[0].SetPos(-1.45f, 1.9f, 0.96f);
		KeepWaterOutVertices[1].SetPos(1.45f, 1.9f, 0.96f);
		KeepWaterOutVertices[2].SetPos(-1.45f, -3.75f, 0.96f);
		KeepWaterOutVertices[3].SetPos(1.45f, -3.75f, 0.96f);
		break;
	case MI_DINGHY:
		KeepWaterOutVertices[0].SetPos(-0.797f, 1.641f, 0.573f);
		KeepWaterOutVertices[1].SetPos(0.797f, 1.641f, 0.573f);
		KeepWaterOutVertices[2].SetPos(-0.865f, -1.444f, 0.509f);
		KeepWaterOutVertices[3].SetPos(0.865f, -1.444f, 0.509f);
		break;
	case MI_COASTG:
		x1 = 1.22f;
		y1 = -3.0f;
		z1 = 1.0f;
		x2 = 1.24f;
		z2 = 0.846f;
		KeepWaterOutVertices[0].SetPos(-x1, y1, z1);
		KeepWaterOutVertices[1].SetPos(x1, y1, z1);
		KeepWaterOutVertices[2].SetPos(-x2, 2.0f, z2);
		KeepWaterOutVertices[3].SetPos(x2, 2.0f, z2);
		break;
	case MI_RIO:
		KeepWaterOutVertices[0].SetPos(-1.3f, -1.016f, 0.51f);
		KeepWaterOutVertices[1].SetPos(1.3f, -1.016f, 0.51f);
		KeepWaterOutVertices[2].SetPos(-1.3f, -2.832f, 0.51f);
		KeepWaterOutVertices[3].SetPos(1.3f, -2.832f, 0.51f);
		break;
	case MI_SQUALO:
		x1 = 1.2f;
		y1 = 1.0f;
		z1 = 1.6f;
		x2 = 1.24f;
		z2 = 1.2f;
		KeepWaterOutVertices[0].SetPos(-x1, y1, z1);
		KeepWaterOutVertices[1].SetPos(x1, y1, z1);
		KeepWaterOutVertices[2].SetPos(-x2, -2.5f, z2);
		KeepWaterOutVertices[3].SetPos(x2, -2.5f, z2);
		break;
	case MI_MARQUIS:
		KeepWaterOutVertices[0].SetPos(-1.246f, -1.373f, 0.787f);
		KeepWaterOutVertices[1].SetPos(1.246f, -1.373f, 0.787f);
		KeepWaterOutVertices[2].SetPos(-1.023f, -5.322f, 0.787f);
		KeepWaterOutVertices[3].SetPos(1.023f, -5.322f, 0.787f);
		break;
	case MI_TROPIC:
		KeepWaterOutVertices[0].SetPos(-1.886f, -2.347f, -0.3f);
		KeepWaterOutVertices[1].SetPos(1.886f, -2.347f, -0.3f);
		KeepWaterOutVertices[2].SetPos(-1.886f, -4.67f, -0.2f);
		KeepWaterOutVertices[3].SetPos(1.886f, -4.67f, -0.2f);
		break;
	case MI_BOAT_185:
		x1 = 1.222f;
		y1 = 3.7f;
		z1 = 1.0f;
		x2 = 1.2f;
		z2 = 1.0f;
		KeepWaterOutVertices[0].SetPos(-x1, y1, z1);
		KeepWaterOutVertices[1].SetPos(x1, y1, z1);
		KeepWaterOutVertices[2].SetPos(-x2, -1.3f, z2);
		KeepWaterOutVertices[3].SetPos(x2, -1.3f, z2);
		break;
	case MI_BOAT_247:
		x1 = 0.8f;
		y1 = 1.5f;
		z1 = 0.8f;
		x2 = 1.0f;
		z2 = 0.65f;
		KeepWaterOutVertices[0].SetPos(-x1, y1, z1);
		KeepWaterOutVertices[1].SetPos(x1, y1, z1);
		KeepWaterOutVertices[2].SetPos(-x2, -1.367f, z2);
		KeepWaterOutVertices[3].SetPos(x2, -1.367f, z2);
		break;
	case MI_JETMAX:
		x1 = 1.8f;
		y1 = 2.5f;
		z1 = 0.9f;
		x2 = 1.8f;
		z2 = 0.9f;
		KeepWaterOutVertices[0].SetPos(-x1, y1, z1);
		KeepWaterOutVertices[1].SetPos(x1, y1, z1);
		KeepWaterOutVertices[2].SetPos(-x2, -2.0f, z2);
		KeepWaterOutVertices[3].SetPos(x2, -2.0f, z2);
		break;
	case MI_BOAT_264:
		x1 = 1.4f;
		y1 = 0.0f;
		z1 = 0.7f;
		x2 = 1.5f;
		z2 = 0.4f;
		KeepWaterOutVertices[0].SetPos(-x1, y1, z1);
		KeepWaterOutVertices[1].SetPos(x1, y1, z1);
		KeepWaterOutVertices[2].SetPos(-x2, -3.8f, z2);
		KeepWaterOutVertices[3].SetPos(x2, -3.8f, z2);
		break;
	case MI_BOAT_225:
		x1 = 1.4f;
		y1 = -5.7f;
		z1 = 0.6f;
		x2 = 1.7f;
		z2 = 0.6f;
		KeepWaterOutVertices[0].SetPos(-x1, y1, z1);
		KeepWaterOutVertices[1].SetPos(x1, y1, z1);
		KeepWaterOutVertices[2].SetPos(-x2, 1.0f, z2);
		KeepWaterOutVertices[3].SetPos(x2, 1.0f, z2);
		break;
	default: return;
	}
	KeepWaterOutVertices[0].SetUV(0.0f, 0.0f);
	KeepWaterOutVertices[1].SetUV(1.0f, 0.0f);
	KeepWaterOutVertices[2].SetUV(0.0f, 1.0f);
	KeepWaterOutVertices[3].SetUV(1.0f, 1.0f);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)FALSE);
	if (!CVehicle::bWheelsOnlyCheat && Draw3DBegin(KeepWaterOutVertices, 4, m_attachment, 1)) {
		Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, KeepWaterOutIndices, 6);
		Draw3DEnd();
	}
	bool drawAnotherRect = false;
	if (CEntity::GetModelIndex() == MI_COASTG) {
		drawAnotherRect = true;
		KeepWaterOutVertices[0].SetPos(-1.087f, 0.831f, 0.381f);
		KeepWaterOutVertices[1].SetPos(1.087f, 0.831f, 0.381f);
		KeepWaterOutVertices[2].SetPos(-1.097f, -2.977f, 0.381f);
		KeepWaterOutVertices[3].SetPos(1.097f, -2.977f, 0.381f);
	}
	if (drawAnotherRect) {
		KeepWaterOutVertices[0].SetUV(0.0f, 0.0f);
		KeepWaterOutVertices[1].SetUV(1.0f, 0.0f);
		KeepWaterOutVertices[2].SetUV(0.0f, 1.0f);
		KeepWaterOutVertices[3].SetUV(1.0f, 1.0f);
		if (!CVehicle::bWheelsOnlyCheat && Draw3DBegin(KeepWaterOutVertices, 4, m_attachment, 1)) {
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, KeepWaterOutIndices, 6);
			Draw3DEnd();
		}
	}
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)TRUE);
}

void
CBoat::ProcessControlInputs(uint8 pad)
{
	if (!CPad::GetPad(pad)->GetBrake() || !CPad::GetPad(pad)->GetAccelerate() || CPad::GetPad(pad)->GetHandBrake()) {
		if (!CPad::GetPad(pad)->GetHandBrake()) {
			m_fBrake += (CPad::GetPad(pad)->GetBrake() / 255.0f - m_fBrake) * 0.1f;
			m_fBrake = MinF(1.0f, MaxF(0.0f, m_fBrake));
		} else
			m_fBrake = 0.0f;

		if (m_fBrake < 0.05f) {
			m_fBrake = 0.0f;
			m_fAccelerate = CPad::GetPad(pad)->GetAccelerate() / 255.0f;
		} else
			m_fAccelerate = -m_fBrake * 0.3f;
	} else {
		m_fAccelerate = 0.0f;
		m_fBrake = 0.0f;
	}

	m_fSteeringLeftRight += (-CPad::GetPad(pad)->GetSteeringLeftRight() / 128.0f - m_fSteeringLeftRight) * 0.2f;
	m_fSteeringLeftRight = MinF(1.0f, MaxF(-1.0f, m_fSteeringLeftRight));

	if (m_vehType == VEHICLE_TYPE_JETSKI) {
		// the rider leans
		float leanUD = -CPad::GetPad(pad)->GetSteeringUpDown() / 128.0f;
		float lean = 0.2f * CTimer::GetTimeStep();
		m_fLeanUDInput += (leanUD - m_fLeanUDInput) * lean;
		m_fLeanUDInput = MinF(1.0f, MaxF(-1.0f, m_fLeanUDInput));
		float leanLR = -CPad::GetPad(pad)->GetSteeringLeftRight() / 128.0f;
		lean = 0.2f * CTimer::GetTimeStep();
		m_fLeanLRInput += (leanLR - m_fLeanLRInput) * lean;
		m_fLeanLRInput = MinF(1.0f, MaxF(-1.0f, m_fLeanLRInput));
	}

	float steering = m_fSteeringLeftRight;
	float steeringSq = steering >= 0.0f ? steering * steering : -steering * steering;
	float angle = DEGTORAD(steeringSq);
	m_fSteerAngle = angle * pHandling->fSteeringLock;
	m_fGasPedal = m_fAccelerate;

	if (CPad::GetPad(0)->DisablePlayerControls || CPad::GetPad(0)->unk_98 || unk_35C) {
		m_fBrakePedal = 1.0f;
		SetHandbrake(true);
		m_fGasPedal = 0.0f;

		FindPlayerPed()->KeepAreaAroundPlayerClear();

		// slow down boat immediately
		float speed = GetMoveSpeed().Magnitude();
		if (speed > 0.1f)
			SetMoveSpeed(GetMoveSpeed() * (0.1f / speed));
	}

	if (CEntity::GetModelIndex() == MI_PREDATOR && GetStatus() == STATUS_PLAYER) {
		CVector guns[2];
		guns[0] = CVector(-1.0f, 4.98f, 1.46f);
		guns[1] = CVector(1.0f, 4.98f, 1.46f);
		if (CPad::GetPad(0)->GetCarGunFired() && CTimer::GetTimeInMilliseconds() > m_nGunFiringTime + 90) {
			CWeapon weapon(WEAPONTYPE_M4, 5000);
			for (int32 i = 0; i < 2; i++) {
				CVector pos = guns[i];
				pos = GetMatrix() * pos + GetMoveSpeed() * CTimer::GetTimeStep();
				weapon.FireInstantHit(this, &pos);
				CWeapon::AddGunshell(this, pos, CVector2D(0.0f, 0.1f), 0.025f);
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
				m_nGunFiringTime = CTimer::GetTimeInMilliseconds();
			}
		}
	}
}

// Only on this check, the original writes no function for it
static inline bool
IsNearCamera(CEntity *ent, float dist)
{
	return Abs(ent->GetPosition().x - TheCamera.GetPosition().x) < dist &&
		Abs(ent->GetPosition().y - TheCamera.GetPosition().y) < dist;
}

float fSeaPlaneWaterResistance = 30.0f;

void
CBoat::ProcessControl()
{
	if (pDriver)
		pDriver->UpdateBreath();

	bool onLand = false;
	m_pWaterWakeLeft->Update();
	m_pWaterWakeRight->Update();

	if (m_fDamageImpulse > 0.0f && m_vecDamageNormal.z > 0.1f)
		onLand = true;

	if (FindPlayerPed()->m_Wanted.m_nWantedLevel > 0 && GetModelIndex() == MI_PREDATOR) {
		CVehicle *playerVeh = FindPlayerVehicle();
		if (playerVeh && playerVeh->GetVehicleAppearance() == VEHICLE_APPEARANCE_BOAT) {
			switch (AutoPilot.GetCarMission()) {
			case MISSION_RAMPLAYER_FARAWAY:
			case MISSION_RAMPLAYER_CLOSE:
			case MISSION_BLOCKPLAYER_FARAWAY:
			case MISSION_BLOCKPLAYER_CLOSE:
			case MISSION_ATTACKPLAYER:
				uint32 time = CTimer::GetTimeInMilliseconds();
				if (time > m_nPoliceShoutTimer) {
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_PED_VCPA_PLAYER_FOUND, 0.0f);
					m_nPoliceShoutTimer = time + 4500 + (CGeneral::GetRandomNumber() & 0xFFF);
				}
				break;
			}
		}
	}

	RslRGBA splashColor = pTimeCycle->GetSplashColour(0.5f, 0.5f, 160, 196);
	RslRGBA jetColor = pTimeCycle->GetSplashColour(0.9f, 0.85f, 196, 228);
	pTimeCycle->GetSplashColour(0.6f, 0.5f, 196, 228); // unused

	UpdateElementGroupAlpha();
	ProcessCarAlarm();

	switch (GetStatus()) {
	case STATUS_PLAYER:
		m_bIsAnchored = false;
		m_fOrientation = INVALID_ORIENTATION;
		if (GetUp().z >= -0.6f) {
			ProcessControlInputs(0);
			if (bHasFixedMachineGuns)
				DoFixedMachineGuns();
			if (bCanFireProjectiles && CPad::GetPad(0)->CarGunJustDown())
				FireProjectileFromVehicle();
			if (CRecordDataForChase::Status != RECORDSTATE_1)
				DoDriveByShootings();
		}
		break;
	case STATUS_SIMPLE:
		m_bIsAnchored = false;
		m_fOrientation = INVALID_ORIENTATION;
		CCarAI::UpdateCarAI(this);
		CPhysical::ProcessControl();
		bBoatInWater = true;
		m_boat_unused3 = 0;
		bPropellerInWater = true;
		bIsInWater = true;
		return;
	case STATUS_PHYSICS:
		m_bIsAnchored = false;
		m_fOrientation = INVALID_ORIENTATION;
		CCarAI::UpdateCarAI(this);
		CCarCtrl::SteerAICarWithPhysics(this);
		break;
	case STATUS_ABANDONED:
	case STATUS_WRECKED:
		bBoatInWater = true;
		m_boat_unused3 = 0;
		bPropellerInWater = true;
		bIsInWater = true;
		if (m_vehType == VEHICLE_TYPE_JETSKI) {
			m_fSteerAngle = DEGTORAD(pHandling->fSteeringLock);
			SetHandbrake(false);
			m_fGasPedal = 0.0f;
			m_fBrakePedal = 1.0f;
			m_fLeanUDInput = 0.0f;
			m_fLeanLRInput = 0.0f;
		} else {
			m_fSteerAngle = 0.0f;
			SetHandbrake(false);
			m_fGasPedal = 0.0f;
			m_fBrakePedal = 0.9f;
		}
		m_fRiderLeanLR = 0.0f;
		m_fRiderLeanUD = 0.0f;
		CVector dist = GetPosition() - FindPlayerCentreOfWorld_NoSniperShift();
		if (GetStatus() == STATUS_ABANDONED && dist.Magnitude() > 150.0f) {
			SetMoveSpeed(0.0f, 0.0f, 0.0f);
			m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
			return;
		}
		break;
	}

	VehicleDamage(0.0f, 0);

	bool bSeparateTurnForce = bHasHitWall;
	CPhysical::ProcessControl();

	if (GetModelIndex() == MI_SKIMMER) {
		// the sea plane turns back at the end of the world
		CVector speed = GetMoveSpeed();
		float angle = 0.0f;
		if (px > 1550.0f) {
			if (speed.x > 0.0f)
				speed.x = -speed.x;
			angle = GetForward().Heading();
			if (angle < 0.0f)
				SetHeading(-angle);
		} else if (px < -2100.0f) {
			if (speed.x < 0.0f)
				speed.x = -speed.x;
			angle = GetForward().Heading();
			if (angle > 0.0f)
				SetHeading(-angle);
		}
		if (py > 1900.0f) {
			if (speed.y > 0.0f)
				speed.y = -speed.y;
			angle = GetForward().Heading();
			if (angle < HALFPI && angle > 0.0f)
				SetHeading(PI - angle);
			else if (angle < -HALFPI && angle < 0.0f)
				SetHeading(-PI - angle);
		} else if (py < -1900.0f) {
			if (speed.y < 0.0f)
				speed.y = -speed.y;
			angle = GetForward().Heading();
			if (angle > HALFPI)
				SetHeading(PI - angle);
			else if (angle < -HALFPI)
				SetHeading(-PI - angle);
		}
		SetMoveSpeed(speed);
	}

	CVector buoyancePoint(0.0f, 0.0f, 0.0f);
	CVector buoyanceImpulse(0.0f, 0.0f, 0.0f);
	if (mod_Buoyancy.ProcessBuoyancyBoat(this, m_fBuoyancy, &buoyancePoint, &buoyanceImpulse, bSeparateTurnForce)) {
		// Process boat in water
		m_boat_unused3 = 0;
		if (SQR(0.1f * m_fMass * GRAVITY * CTimer::GetTimeStep()) < buoyanceImpulse.MagnitudeSqr()) {
			if (bRenderScorched && GetPosition().z > -15.0f)
				buoyanceImpulse *= 0.5f; // a wreck sinks
			bBoatInWater = true;
			bIsInWater = true;
			if (GetUp().z < -0.6f) {
				if (m_vehType == VEHICLE_TYPE_JETSKI) {
					bIsDrowning = false;
					KnockOffRiders();
					ApplyTurnForce(10.0f * CTimer::GetTimeStep() * GetRight(), m_vecCentreOfMass + GetUp());
				} else {
					bIsDrowning = true;
					if (pDriver) {
						pDriver->bTouchingWater = true;
						pDriver->InflictDamage(nil, WEAPONTYPE_DROWNING, CTimer::GetTimeStep(), PEDPIECE_TORSO, 0);
					}
				}
			} else
				bIsDrowning = false;
		} else {
			bBoatInWater = false;
			bIsInWater = false;
			bIsDrowning = false;
		}

		// A jet ski that has jumped is held down less by the water
		if (m_vehType == VEHICLE_TYPE_JETSKI) {
			if (bSeparateTurnForce)
				m_fJumpForce = 0.0f;
			if (m_fJumpForce < 0.0f) {
				CVector forward = GetForward();
				forward.Normalise();
				CVector moveDir = GetMoveSpeed();
				moveDir.Normalise();
				float dot = DotProduct(forward, moveDir);
				float level = 1.0f - Abs(GetRight().z);
				float pitch = Abs(GetForward().z + fJetskiJumpForwardZ);
				pitch = 1.0f - Clamp(pitch, 0.0f, 1.0f);
				m_fJumpForce = Clamp(fJetskiMaxJump * level * pitch * dot * Abs(fz), 0.0f, fJetskiMaxJump);
				if (GetStatus() == STATUS_PLAYER)
					CPad::GetPad(0)->StartShake_Distance(240, 128, GetPosition().x, GetPosition().y, GetPosition().z);
			}
			if (m_fJumpForce > 0.0f) {
				m_fJumpForce -= CTimer::GetTimeStep();
				if (m_fLeanUDInput < 0.0f) {
					m_fJumpForce += m_fLeanUDInput * (CTimer::GetTimeStep() * fJetskiJumpLeanForward);
					ApplyTurnForce(-m_fLeanUDInput * fJetskiJumpTurnForce * GetUp(), GetForward());
				} else
					m_fJumpForce += m_fLeanUDInput * (CTimer::GetTimeStep() * fJetskiJumpLeanBack);
				if (Abs(m_fLeanLRInput) > 0.1f)
					m_fJumpForce -= Abs(m_fLeanLRInput) * (CTimer::GetTimeStep() * fJetskiJumpLeanSide);
				if (m_fJumpForce < 0.0f)
					m_fJumpForce = 0.0f;
				else
					buoyanceImpulse = fJetskiJumpImpulseMult * buoyanceImpulse;
			}
		}

		// this was for debug lines and is not used
		CVector up = 5.0f * GetUp();
		CVector linePoint = GetPosition();
		linePoint = linePoint + Multiply3x3(*this, m_vecCentreOfMass);
		float lineScale = 1.0f / (0.02f * m_fMass);
		linePoint = GetPosition() + buoyancePoint;
		CVector lineForce = lineScale * buoyanceImpulse;

		m_fVolumeUnderWater = mod_Buoyancy.m_volumeUnderWater;
		if (GetModelIndex() == MI_SKIMMER && GetUp().z < -0.5f && Abs(GetMoveSpeed().x) < 0.2f &&
			Abs(GetMoveSpeed().y) < 0.2f)
			ApplyMoveForce(0.03f * buoyanceImpulse);
		else
			ApplyMoveForce(buoyanceImpulse);
		if (bSeparateTurnForce)
			ApplyTurnForce(0.4f * buoyanceImpulse, buoyancePoint);

		// A plane that dives into the water with its nose
		if (GetModelIndex() == MI_SKIMMER)
			if (m_skimmerThingTimer != 0.0f ||
				GetForward().z < -0.5f && GetUp().z > -0.5f && GetMoveSpeed().z < -0.15f &&
					buoyanceImpulse.z > 0.01f * m_fMass * GRAVITY * CTimer::GetTimeStep() &&
					buoyanceImpulse.z < 0.4f * m_fMass * GRAVITY * CTimer::GetTimeStep()) {
				float turnImpulse =
					-0.00017f * GetForward().z * buoyanceImpulse.z * m_fTurnMass * CTimer::GetTimeStep();
				ApplyTurnForce(turnImpulse * GetForward(), GetUp());
				bBoatInWater = false;
				float moveImpulse = -0.5f * DotProduct(GetMoveSpeed(), GetForward()) * m_fMass;
				ApplyMoveForce(moveImpulse * GetForward());
				if (m_skimmerThingTimer == 0.0f)
					m_skimmerThingTimer = CTimer::GetTimeInMilliseconds() + 300.0f;
				else if (m_skimmerThingTimer < CTimer::GetTimeInMilliseconds())
					m_skimmerThingTimer = 0.0f;
			}

		if (m_vehType == VEHICLE_TYPE_JETSKI)
			ProcessRiderLean(false);

		if (!onLand && bBoatInWater && uz > 0.0f) {
			float impulse = pBoatHandling->fAqPlaneForce * buoyanceImpulse.z * GetMoveSpeed().MagnitudeSqr() *
				CTimer::GetTimeStep() * 0.5f;
			if (GetModelIndex() == MI_SKIMMER)
#ifdef LCS_PC
				// in this order on every compiler (the original turns impulse*(gas + 1) into it)
				impulse = m_fGasPedal * impulse + impulse;
#else
				impulse *= m_fGasPedal + 1.0f;
#endif
			else if (m_fGasPedal > 0.05f)
				impulse *= m_fGasPedal;
			else
				impulse = 0.0f;
			float limit = GRAVITY * pBoatHandling->fAqPlaneLimit * m_fMass * CTimer::GetTimeStep();
			if (impulse > limit)
				impulse = limit;
			CVector force = impulse * GetUp();
			ApplyMoveForce(force);
			ApplyTurnForce(force, buoyancePoint - pBoatHandling->fAqPlaneOffset * GetForward());
		}

		// Handle boat moving forward
		float fwdSpeed = 1.0f;
		if (!bIsDrowning && (Abs(m_fGasPedal) > 0.05f || (fwdSpeed = GetMoveSpeed().Magnitude2D()) > 0.01f)) {
			if (bBoatInWater && fwdSpeed > 0.05f && m_pWakeTrail)
				m_pWakeTrail->AddPoint(this);

			float steerFactor = 1.0f;
			if (GetStatus() == STATUS_PLAYER) {
				steerFactor = pHandling->fTractionBias * DotProduct(GetMoveSpeed(), GetForward());
				if (m_vehType != VEHICLE_TYPE_JETSKI && CPad::GetPad(0)->GetHandBrake())
					steerFactor *= 0.5f;
				steerFactor = 1.0f - steerFactor;
				if (steerFactor < 0.0f)
					steerFactor = 0.0f;
				else if (steerFactor > 1.0f)
					steerFactor = 1.0f;
			}

			CVector propeller = GetColModel()->boundingBox.min;
			propeller.x = 0.0f;
			propeller.y *= pBoatHandling->fThrustY;
			propeller.z *= pBoatHandling->fThrustZ;
			propeller = Multiply3x3(*this, propeller);
			CVector propellerWorld = GetPosition() + propeller;

			float steerSin = Sin(-m_fSteerAngle * steerFactor);
			float steerCos = Cos(-m_fSteerAngle * steerFactor);
			float waterLevel;
			CWaterLevel::GetWaterLevel(propellerWorld.x, propellerWorld.y, propellerWorld.z, &waterLevel, true);
			if (propellerWorld.z - 0.5f < waterLevel) {
				// from here on the depth of the propeller
				waterLevel = waterLevel - propellerWorld.z + 0.5f;
				if (waterLevel > 1.0f)
					waterLevel = 1.0f;
				else
					waterLevel = SQR(waterLevel);
				bPropellerInWater = true;

				CVector force;
				bool bSlowAhead = false;
				if (GetModelIndex() != MI_SKIMMER) {
					if (Abs(m_fGasPedal) < 0.5f)
						bSlowAhead = GetStatus() != STATUS_PLAYER;

					float fwdSpeed = DotProduct(GetMoveSpeed(), GetForward());
					float mult = 1.0f;
					if (m_fGasPedal < 0.0f && GetMoveSpeed().MagnitudeSqr() > 0.001f && fwdSpeed > 0.0f)
						mult = pHandling->fBrakeDeceleration * 2500.0f;

					force = mult * waterLevel * Multiply3x3(*this, CVector(-steerSin, steerCos, -Abs(m_fSteerAngle))) *
						Abs(m_fGasPedal) * 40.0f * pHandling->Transmission.fEngineAcceleration * m_fMass;
					CVector turnForce(0.0f, 0.0f, 0.0f);
					if (Abs(m_fGasPedal) < 0.1f) {
						// steering without gas
						float speed2D = GetMoveSpeed().Magnitude2D();
						float turnMult = 1.0f;
						if (speed2D < 0.15f)
							turnMult = speed2D / 0.15f;
						if (m_fGasPedal < 0.0f)
							turnMult = -turnMult;
						turnForce = waterLevel * Multiply3x3(*this, CVector(-steerSin, steerCos, -Abs(m_fSteerAngle))) *
							Abs(turnMult) * 40.0f * pHandling->Transmission.fEngineAcceleration * m_fMass;
						if (turnForce.z > 0.2f)
							turnForce.z = SQR(1.2f - turnForce.z) + 0.2f;
					} else
						turnForce = force;

					if (force.z > 0.8f) {
						CVector pos = GetPosition();
						float level = 0.0f;
						if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &level, false) && pos.z < level) {
							// the boat itself is in the water
						} else {
							force.z = 0.0f;
							force.x *= fPropellerOutOfWaterMult;
							force.y *= fPropellerOutOfWaterMult;
						}
					} else if (force.z > 0.2f)
						force.z = SQR(1.2f - force.z) + 0.2f;

					if (!onLand) {
						if (m_fGasPedal < 0.0f)
							ApplyMoveForce(-force * CTimer::GetTimeStep());
						else
							ApplyMoveForce(force * CTimer::GetTimeStep());
						if (fwdSpeed > 0.0f)
							ApplyTurnForce(
								turnForce * CTimer::GetTimeStep(), propeller - pBoatHandling->fThrustAppZ * GetUp());
						else
							ApplyTurnForce(
								-turnForce * CTimer::GetTimeStep(), propeller - pBoatHandling->fThrustAppZ * GetUp());
						float rightForce = -(DotProduct(GetRight(), turnForce) * pHandling->fTractionMultiplier);
						ApplyTurnForce(rightForce * GetRight() * CTimer::GetTimeStep(), GetUp());
					} else {
						if (m_fGasPedal < 0.0f) {
							force.x *= 5.0f;
							force.y *= 5.0f;
						}
						if (force.z < 0.0f)
							force.z = 0.0f;
						ApplyMoveForce(force * CTimer::GetTimeStep());
					}

					// Spray some particles
					CVector jetDir = -0.04f * force;
					if (m_fGasPedal > 0.0f) {
						if (GetStatus() == STATUS_PLAYER) {
							bool cameraHack = TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN ||
								TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_OBBE;
							CVector sternPos = GetColModel()->boundingBox.min;
							sternPos.x = 0.0f;
							sternPos.z = 0.0f;
							sternPos = Multiply3x3(*this, sternPos);

							CVector jetPos = GetPosition() + sternPos;
							if (cameraHack)
								jetPos.z = 1.0f;
							else
								jetPos.z = 0.0f;

							CVector wakePos = GetPosition();
							wakePos += sternPos;
							wakePos.z -= 0.65f;
							CVector wakeDir = jetDir;
							wakeDir *= 0.75f;
							// no particles for the player any more
						} else if (IsVisible() && ((CTimer::GetFrameCounter() + m_randomSeed) & 1) &&
							CVisibilityComponents::GetDistanceSquaredFromCamera((RslV3 *)&propellerWorld) <
								SQR(70.0f * TheCamera.GenerationDistMultiplier)) {
							jetDir.z = 0.015f;
							jetDir.x *= 3.5f;
							jetDir.y *= 3.5f;
							propellerWorld.z += 0.5f;

							CParticle::AddParticle(PARTICLE_BOAT_SPLASH, propellerWorld, jetDir, nil, 1.25f, jetColor,
								CGeneral::GetRandomNumberInRange(0.0f, 5.0f),
								CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1, 500);

							CParticle::AddParticle(PARTICLE_CAR_SPLASH, propellerWorld, 0.75f * jetDir, nil, 0.5f,
								splashColor, CGeneral::GetRandomNumberInRange(0.0f, 30.0f),
								CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 3, 500);
						}
					}
				} else
					bSlowAhead = true;

				if (!onLand && bSlowAhead) {
					float brake = pHandling->fTractionLoss * DotProduct(GetMoveSpeed(), GetForward());
					float limit = 0.01f * m_fTurnMass;
					if (brake > limit)
						brake = limit;
					if (Abs(m_fGasPedal) > 0.01f) {
						if (GetStatus() == STATUS_PLAYER) {
							float mult = brake * 1.3f;
							brake = mult * (0.55f - Abs(m_fGasPedal));
						} else {
							float mult = brake * 1.5f;
							brake = mult * (0.55f - Abs(m_fGasPedal));
						}
					}
					if (m_fGasPedal < 0.0f && brake > 0.0f || m_fGasPedal > 0.0f && brake < 0.0f)
						brake = -brake;
					force = waterLevel * Multiply3x3(*this, brake * CVector(-steerSin, 0.0f, 0.0f));
					ApplyMoveForce(force * CTimer::GetTimeStep());
					ApplyTurnForce(force * CTimer::GetTimeStep(), propeller);
					brake *= -steerSin;
					waterLevel = brake * 0.75f / steerFactor * Max(0.5f, CTimer::GetTimeStep());
					ApplyTurnForce(waterLevel * GetRight(), GetUp());
				}
			} else
				bPropellerInWater = false;
		}

		if (pHandling->fSuspensionBias != 0.0f) {
			CVector right = CrossProduct(GetForward(), CVector(0.0f, 0.0f, 1.0f));
			float impulse = -(0.1f * pHandling->fSuspensionBias * m_fMass * m_fVolumeUnderWater *
				DotProduct(GetMoveSpeed(), right) * CTimer::GetTimeStep());
			right += 0.3f * CVector(-right.y, right.x, 0.0f);
			ApplyMoveForce(impulse * right);
		}

		if (GetStatus() == STATUS_PLAYER && CPad::GetPad(0)->GetHandBrake() && m_vehType != VEHICLE_TYPE_JETSKI) {
			float fwdSpeed = DotProduct(GetMoveSpeed(), GetForward());
			if (fwdSpeed > 0.0f) {
				float impulse = 0.1f * (-pHandling->fSuspensionLowerLimit * fwdSpeed) * m_fMass * m_fVolumeUnderWater *
					CTimer::GetTimeStep();
				ApplyMoveForce(impulse * GetForward());
			}
		}

		// Slow down or push back boat as it approaches the world limits
		CVector speed = GetMoveSpeed();
		if (GetModelIndex() != MI_SKIMMER) {
			float distance;
			speed.x = Min((1550.0f - GetPosition().x) * 0.01f, speed.x); // east
			distance = -2100.0f - GetPosition().x; // west
			speed.x = Max(distance * 0.01f, speed.x);
			speed.y = Min((1900.0f - GetPosition().y) * 0.01f, speed.y); // north
			distance = -1900.0f - GetPosition().y; // south
			speed.y = Max(distance * 0.01f, speed.y);
		}
		SetMoveSpeed(speed);

		if (bBoatInWater && !onLand && !bSeparateTurnForce)
			ApplyWaterResistance();

		float speed2D = GetMoveSpeed().Magnitude2D();
		if ((GetModelIndex() != MI_SKIMMER || m_skimmerThingTimer == 0.0f) && !bSeparateTurnForce) {
			// drag around the axes of the boat
			float resX = pBoatHandling->vecTurnRes.x;
			float resZ = pBoatHandling->vecTurnRes.z;
			if (m_vehType == VEHICLE_TYPE_JETSKI && speed2D > 0.1f) {
				float mult = 1.0f;
				if (speed2D < 0.2f)
					mult = (speed2D - 0.1f) * 10.0f;
				if (CPad::GetPad(0)->GetHandBrake())
					resZ += mult * 0.09f;
				else {
					float lean = mult * 0.09f;
					resZ -= m_fLeanUDInput * lean;
				}
				resZ = Clamp(resZ, 0.1f, 0.99f);
			}
			CVector res(Pow(resX, CTimer::GetTimeStep()), Pow(pBoatHandling->vecTurnRes.y, CTimer::GetTimeStep()),
				Pow(resZ, CTimer::GetTimeStep()));
			m_vecTurnSpeed = Multiply3x3(m_vecTurnSpeed, *this); // to local space
			m_vecTurnSpeed.x *= res.x;
			m_vecTurnSpeed.y *= res.y;
			m_vecTurnSpeed.z *= res.z;
			m_vecTurnSpeed = Multiply3x3(*this, m_vecTurnSpeed); // back to world
		}

		int32 deltaVolumeUnderWater = (m_fVolumeUnderWater - m_fPrevVolumeUnderWater) * 10000.0f;

		// Falling into water
		if (!onLand && bBoatInWater && uz > 0.0f) {
			float splashVol = deltaVolumeUnderWater * pBoatHandling->fWaveAudioMult;
			if (splashVol > 200.0f) {
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_SPLASH, splashVol);
				if (GetStatus() == STATUS_PLAYER && deltaVolumeUnderWater > 200) {
					uint8 freq = MinF(deltaVolumeUnderWater * 400.0f / m_fMass + 100.0f, 250.0f);
					uint16 dur = 40000 / freq / 3u;
					CPad::GetPad(0)->StartShake(dur, freq);
				}
			}
		}

		AddBowSplashes(jetColor, splashColor, deltaVolumeUnderWater);

		if (m_fPrevVolumeUnderWater == 0.0f && m_fVolumeUnderWater > 0.0f && GetModelIndex() != MI_SKIMMER) {
			CVector splashDir(0.0f, 0.0f, 0.25f * speed2D);
			CVector splashPos = GetPosition();
			float level;
			CWaterLevel::GetWaterLevel(splashPos.x, splashPos.y, splashPos.z, &level, true);
			splashPos.z = level;
			CParticleObject::AddObject(POBJECT_CAR_WATER_SPLASH, splashPos, splashDir, 0.0f, 65, splashColor, true);
		}

		m_fPrevVolumeUnderWater = m_fVolumeUnderWater;
	} else {
		if (m_boat_unused3 < 5) {
			m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
			m_boat_unused3++;
		} else if (m_vehType == VEHICLE_TYPE_JETSKI)
			m_fJumpForce = -1.0f;
		bBoatInWater = false;
		bIsInWater = false;
		if (m_vehType == VEHICLE_TYPE_JETSKI && !onLand)
			ProcessRiderLean(true);
	}

	if (GetModelIndex() == MI_SKIMMER && CTimer::GetTimeStep() > 0.0f) {
		if (GetStatus() == STATUS_PLAYER) {
			if (m_fMovingSpeed < 0.22f)
				m_fMovingSpeed += 0.001f * CTimer::GetTimeStep();
			FlyingControl(FLIGHT_MODEL_SEAPLANE);
		} else {
			if (m_fMovingSpeed > 0.0005f * CTimer::GetTimeStep())
				m_fMovingSpeed -= 0.0005f * CTimer::GetTimeStep();
			else
				m_fMovingSpeed = 0.0f;
		}
	} else if (bCheat8)
		FlyingControl(FLIGHT_MODEL_PLANE);

	if (m_bIsAnchored) {
		CVector speed = GetMoveSpeed();
		speed.x = 0.0f;
		speed.y = 0.0f;
		SetMoveSpeed(speed);

		if (m_fOrientation == INVALID_ORIENTATION) {
			m_fOrientation = GetForward().Heading();
		} else {
			float angle = GetForward().Heading();
			CVector pos = GetPosition();
			RotateZ(m_fOrientation - angle);
			px = pos.x;
			py = pos.y;
			pz = pos.z;
		}
	}

	ProcessDelayedExplosion();
}

void
CBoat::ProcessRiderLean(bool applyForce)
{
	if (m_vehType != VEHICLE_TYPE_JETSKI)
		return;

	float strength = 0.0f;
	if (m_fLeanUDInput < 0.0f) {
		m_vecCentreOfMass.y = pHandling->CentreOfMass.y + m_fLeanUDInput * pJetskiHandling->fLeanFwdCOM;
		if (applyForce) {
			strength =
				m_fLeanUDInput * m_fTurnMass * pJetskiHandling->fLeanFwdCOM * MinF(GetMoveSpeed().Magnitude(), 0.1f);
			CVector force = -strength * CTimer::GetTimeStep() * GetUp();
			ApplyTurnForce(force, m_vecCentreOfMass + GetForward());
		}
	} else {
		m_vecCentreOfMass.y = pHandling->CentreOfMass.y + m_fLeanUDInput * pJetskiHandling->fLeanBakCOM;
		if (applyForce) {
			strength =
				m_fLeanUDInput * m_fTurnMass * pJetskiHandling->fLeanBakCOM * MinF(GetMoveSpeed().Magnitude(), 0.1f);
			CVector force = -strength * CTimer::GetTimeStep() * GetUp();
			ApplyTurnForce(force, m_vecCentreOfMass + GetForward());
		}
	}

	m_vecCentreOfMass.x = -(pHandling->CentreOfMass.x + m_fLeanLRInput * pJetskiHandling->fLeanSideCOM);
	if (applyForce) {
		CVector force = -(m_fLeanLRInput * m_fTurnMass * pJetskiHandling->fLeanSideCOM *
							MinF(GetMoveSpeed().Magnitude(), 0.1f) * 0.01f) *
			CTimer::GetTimeStep() * GetRight();
		ApplyTurnForce(force, m_vecCentreOfMass + GetForward());
	}
}

void
CBoat::Teleport(CVector pos)
{
	CWorld::Remove(this, 2);

	SetPosition(pos);
	SetOrientation(0.0f, 0.0f, 0.0f);
	SetMoveSpeed(0.0f, 0.0f, 0.0f);
	SetTurnSpeed(0.0f, 0.0f, 0.0f);

	CWorld::Add(this);
}

void
CBoat::ApplyWaterResistance()
{
	CVector res;
	float vol = m_fVolumeUnderWater * 0.001f;
	float resistance = pHandling->fSuspensionForceLevel * vol * m_fVolumeUnderWater * m_fMass;
	if (CEntity::GetModelIndex() == MI_SKIMMER)
		resistance *= fSeaPlaneWaterResistance;
	float magic = DotProduct(GetMoveSpeed(), GetForward());
	float sideRes = pBoatHandling->vecMoveRes.x;
	magic = (SQR(magic) + 0.05f) * resistance;
	magic = 1.0f / Abs(magic + 1.0f);
	CVector speed(0.0f, 0.0f, 1.0f);
	float upright = DotProduct(speed, GetUp());
	if (m_vehType == VEHICLE_TYPE_JETSKI) {
		float lean = m_fLeanUDInput * 0.2f;
		if (CPad::GetPad(0)->GetHandBrake())
			lean = -0.2f;
		sideRes -= lean;
		sideRes = Clamp(sideRes, 0.001f, 0.99f);
	}
	sideRes += (1.0f - sideRes) * (1.0f - upright);
	sideRes = Clamp(sideRes, 0.001f, 0.99f);
	float upRes = pBoatHandling->vecMoveRes.z;
	upRes += (1.0f - upRes) * Abs(fz);
	upRes = Clamp(upRes, 0.001f, 0.99f);
	if (GetStatus() == STATUS_WRECKED || GetStatus() == STATUS_ABANDONED)
		magic *= 0.97f;
	res.x = Pow(magic * sideRes, 0.5f * CTimer::GetTimeStep());
	res.y = Pow(magic * pBoatHandling->vecMoveRes.y, 0.5f * CTimer::GetTimeStep());
	res.z = Pow(magic * upRes, 0.5f * CTimer::GetTimeStep());

	speed = Multiply3x3(GetMoveSpeed(), GetMatrix()); // to local space
	speed.x *= res.x;
	speed.y *= res.y;
	speed.z *= res.z;
	magic = GetMoveSpeed().y * (res.y - 1.0f);
	speed = Multiply3x3(GetMatrix(), speed); // back to world

	ApplyTurnForce(m_fMass * magic * GetForward(), -GetUp());

	speed.z *= res.z;
	SetMoveSpeed(speed);
}

void
CBoat::BlowUpCar(CEntity *culprit, bool unk)
{
	RslElement *element;
	RslNode *node;
	RslMatrix *matrix;
	CObject *obj;

	if (!bCanBeDamaged || GetStatus() == STATUS_WRECKED)
		return;

	// explosion pushes vehicle up
	SetMoveSpeed(GetMoveSpeed() +
		CVector(
			CGeneral::GetRandomNumberInRange(-0.13f, 0.13f), CGeneral::GetRandomNumberInRange(-0.13f, 0.13f), 0.2f));
	m_vecTurnSpeed = GetTurnSpeed() +
		CVector(CGeneral::GetRandomNumberInRange(-0.13f, 0.13f), CGeneral::GetRandomNumberInRange(-0.13f, 0.13f),
			CGeneral::GetRandomNumberInRange(-0.13f, 0.13f));
	SetStatus(STATUS_WRECKED);
	bRenderScorched = true;

	m_fHealth = 0.0f;
	m_nBombTimer = 0;
	TheCamera.CamShake(0.7f, GetPosition().x, GetPosition().y, GetPosition().z);

	KillPedsInVehicle(culprit);

	m_fBuoyancy = pHandling->fBuoyancy * 0.5f;
	bEngineOn = false;
	bLightsOn = false;
	ChangeLawEnforcerState(false);

	CExplosion::AddExplosion(this, culprit, EXPLOSION_BOAT, GetPosition(), 0, true, true, false);
	CDarkel::RegisterCarBlownUpByPlayer(this);

	// splashes, as for a ped that falls into the water
	RslRGBA noColor = { 0, 0, 0, 0 };
	uint8 red = (pTimeCycle->m_fCurrentAmbientRed_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalRed) * 114.75f;
	uint8 green = (pTimeCycle->m_fCurrentAmbientGreen_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalGreen) * 114.75f;
	uint8 blue = (pTimeCycle->m_fCurrentAmbientBlue_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalBlue) * 114.75f;
	int32 alpha = CGeneral::GetRandomNumberInRange(128, 160);
	RslRGBA splashColor = { red, green, blue, alpha };
	CVector pos = GetPosition();
	CVector splashDir(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(0.15f, 0.45f));
	CParticleObject::AddObject(POBJECT_CAR_WATER_SPLASH, pos, splashDir, 0.0f, 75, splashColor, true);
	CVector right = CrossProduct(GetForward(), CVector(0.0f, 0.0f, 1.0f));
	uint32 nGenerateRaindrops = CTimer::GetTimeInMilliseconds() + 300;
	uint32 nGenerateWaterCircles = CTimer::GetTimeInMilliseconds() + 60;
	CParticleObject::AddObject(POBJECT_CAR_WATER_SPLASH, pos + right, splashDir, 0.0f, 75, splashColor, true);
	CParticleObject::AddObject(POBJECT_CAR_WATER_SPLASH, pos - right, splashDir, 0.0f, 75, splashColor, true);
	DMAudio.PlayOneShot(m_audioEntityId, SOUND_WATER_FALL, 0.0f);

	//! @bug the times are never reached here
	if (nGenerateWaterCircles && CTimer::GetTimeInMilliseconds() >= nGenerateWaterCircles) {
		CVector circlePos = GetPosition();
		float waterZ = 0.0f;
		if (CWaterLevel::GetWaterLevel(circlePos.x, circlePos.y, circlePos.z, &waterZ, false))
			circlePos.z = waterZ;
		if (circlePos.z != 0.0f) {
			circlePos.z += 1.0f;
			for (int32 i = 0; i < 4; i++) {
				CVector newPos = circlePos;
				newPos.x += CGeneral::GetRandomNumberInRange(-2.5f, 2.5f);
				newPos.y += CGeneral::GetRandomNumberInRange(-2.5f, 2.5f);
				CParticle::AddParticle(
					PARTICLE_RAIN_SPLASH_BIGGROW, newPos, CVector(0.0f, 0.0f, 0.1f), nil, 0.0f, noColor, 0, 0, 0, 0);
			}
		}
	}
	if (nGenerateRaindrops && CTimer::GetTimeInMilliseconds() >= nGenerateRaindrops) {
		CVector dropPos = GetPosition();
		float waterZ = 0.0f;
		if (CWaterLevel::GetWaterLevel(dropPos.x, dropPos.y, dropPos.z, &waterZ, false))
			dropPos.z = waterZ;
		if (dropPos.z >= 0.0f) {
			dropPos.z += 0.1f;
			CParticleObject::AddObject(
				POBJECT_SPLASHES_AROUND, dropPos, CVector(0.0f, 0.0f, 0.1f), 6.5f, 2500, noColor, true);
		}
	}

	if (m_aBoatNodes[BOAT_MOVING] == 0)
		return;

	// the propeller flies off, see CAutomobile::SpawnFlyingComponent
	element = nil;
	void *data = &element;
	RslNodeForAllObjects(m_aBoatNodes[BOAT_MOVING], GetBoatElementObjectCB, data);
	if (element == 0)
		return;

	obj = new CObject();
	if (obj == 0)
		return;

	obj->SetModelIndexNoCreate(MI_CAR_BOOT + 1);
	obj->RefModelInfo(CEntity::GetModelIndex());

	matrix = RslNodeGetLTM(m_aBoatNodes[BOAT_MOVING]);
	node = RslNodeCreate();
	element = RslElementDuplicate(element, nil);
	*RslNodeGetMatrix(node) = *matrix;
	RslElementSetNode(element, node);
	CVisibilityComponents::SetElementRenderCallback(element, 0);
	CStreaming::RegisterInstance(element, 0);
	obj->AttachToRslObject((RslObject *)element);
	obj->bDontStream = true;

	obj->m_fMass = 10.0f;
	obj->m_fTurnMass = 25.0f;
	obj->m_fAirResistance = 0.99f;
	obj->m_fElasticity = 0.1f;
	obj->m_fBuoyancy = obj->m_fMass * GRAVITY / 0.75f;
	obj->ObjectCreatedBy = TEMP_OBJECT;
	obj->SetIsStatic(false);
	obj->bIsPickup = false;

	CObject::nNoTempObjects++;
	obj->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000;

	CVector speed = GetMoveSpeed();
	if (uz > 0.0f)
		speed.z = 0.3f;
	else
		speed.z = 0.0f;
	obj->SetMoveSpeed(speed);

	obj->m_vecTurnSpeed = m_vecTurnSpeed * 2.0f;
	obj->m_vecTurnSpeed.x = 0.5f;

	// push component away from boat
	CVector dist = obj->GetPosition() - GetPosition();
	dist.Normalise();
	if (uz > 0.0f)
		dist += GetUp();
	obj->GetMatrix().Translate(dist);

	CWorld::Add(obj);

	element = 0;
	RslNodeForAllObjects(m_aBoatNodes[BOAT_MOVING], GetBoatElementObjectCB, data);
	if (element)
		RslElementSetFlags(element, 0);
}

void
PruneWakeTrail(CWakeTrail *trail) // of CBoat in LCS
{
	for (uint16 i = 0; i < 32; i++) {
		if (trail->lifeTime[i] > 0.0f) {
			if (trail->lifeTime[i] > CTimer::GetTimeStep()) {
				trail->lifeTime[i] -= CTimer::GetTimeStep();
				continue;
			}
			trail->lifeTime[i] = 0.0f;
		}
		trail->numPoints = i;
		return;
	}
}

void
CWakeTrail::AddPoint(CVehicle *vehicle)
{
	float minInterval = SQR(CBoat::MIN_WAKE_INTERVAL);
	if (vehicle->CEntity::GetModelIndex() == MI_170)
		minInterval *= 0.125f;
	if (lifeTime[0] <= 0.0f) {
		points[0].x = vehicle->GetPosition().x;
		points[0].y = vehicle->GetPosition().y;
		lifeTime[0] = CBoat::WAKE_LIFETIME;
		numPoints = 1;
	} else if (SQR(vehicle->GetPosition().x - points[0].x) + SQR(vehicle->GetPosition().y - points[0].y) >
		minInterval) {
		uint16 i;
		if (vehicle->GetStatus() == STATUS_PLAYER) {
			int32 n = numPoints, max = 31;
			i = n < max ? n : max;
		} else if (vehicle->VehicleCreatedBy == MISSION_VEHICLE) {
			int32 n = numPoints, max = 20;
			i = n < max ? n : max;
		} else {
			int32 n = numPoints, max = 15;
			i = n < max ? n : max;
		}
		for (; i != 0; i--) {
			points[i] = points[i - 1];
			lifeTime[i] = lifeTime[i - 1];
		}
		points[0].x = vehicle->GetPosition().x;
		points[0].y = vehicle->GetPosition().y;
		lifeTime[0] = CBoat::WAKE_LIFETIME;
		if (numPoints < 32)
			numPoints++;
	}
}

void
CBoat::FillBoatList()
{
	int16 frameId;
	for (frameId = 0; frameId < 4; frameId++)
		apNodeWakeGeneratingBoats[frameId] = 0;
	frameId = 0;
	float camPosX = TheCamera.GetPosition().x;
	float camPosY = TheCamera.GetPosition().y;
	float camFwdX = TheCamera.GetForward().x;
	float camFwdY = TheCamera.GetForward().y;
	float camDist = Sqrt(SQR(camFwdX) + SQR(camFwdY));
	if (camDist > 0.0f) {
		camFwdX /= camDist;
		camFwdY /= camDist;
	}
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CVehicle *boat = pool->GetSlot(i);
		if (boat && boat->m_pWakeTrail && boat->m_pWakeTrail->numPoints != 0) {
			float dx = boat->GetPosition().x - camPosX;
			float dy = boat->GetPosition().y - camPosY;
			float distToCam = camFwdX * dx + camFwdY * dy;
			if (distToCam > 100.0f || distToCam < -15.0f)
				continue;
			float distSq = SQR(dx) + SQR(dy);
			if (distSq > SQR(100.0f))
				continue;
			if (frameId < 4) {
				apNodeWakeGeneratingBoats[frameId] = boat;
				frameId++;
			} else {
				float nearest = 999999.9f;
				int16 frameId2 = -1;
				for (int16 j = 0; j < 4; j++) {
					float ddx = apNodeWakeGeneratingBoats[j]->GetPosition().x - camPosX;
					float ddy = apNodeWakeGeneratingBoats[j]->GetPosition().y - camPosY;
					float tmpDistSq = SQR(ddx) + SQR(ddy);
					if (tmpDistSq < nearest) {
						nearest = tmpDistSq;
						frameId2 = j;
					}
				}
				if (frameId2 != -1 && (distSq < nearest || boat->GetStatus() == STATUS_PLAYER))
					apNodeWakeGeneratingBoats[frameId2] = boat;
			}
		}
	}
}

void
CBoat::PedStartOpeningDoor(CPed *ped, eDoors door)
{
	if (m_vehType == VEHICLE_TYPE_JETSKI) {
		CPed *victim = nil;

		if (GetStatus() == STATUS_ABANDONED) {
			if (ped->m_vehDoor == CAR_WINDSCREEN) {
				ped->SetVehicleAnim(CAnimManager::Instance()->BlendAnimation(
					(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_KICK, 6.0f));
				ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
			} else {
				if (door == DOOR_FRONT_LEFT || door == DOOR_REAR_LEFT)
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, GetJumpOnAnim(true)));
				else
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, GetJumpOnAnim(false)));
				ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
			}
		} else if (ped->m_vehDoor == CAR_WINDSCREEN) {
			if (pDriver->GetPedState() == PED_DRIVING && !pDriver->bDontDragMeOutCar) {
				ped->SetVehicleAnim(CAnimManager::Instance()->BlendAnimation(
					(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_KICK, 6.0f));
				ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
				victim = pDriver;
			} else {
				ped->QuitEnteringCar();
			}
		} else if (door == DOOR_FRONT_LEFT || door == DOOR_FRONT_RIGHT) {
			if (pDriver) {
				if (pDriver->GetPedState() == PED_DRIVING && !pDriver->bDontDragMeOutCar) {
					if (door == DOOR_FRONT_LEFT)
						ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
							(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_ELBOW_LHS));
					else
						ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
							(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_ELBOW_RHS));
					ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimPullPedOutCB, ped);
					victim = pDriver;
					unk_26C = -1;
				} else {
					ped->QuitEnteringCar();
				}
			} else {
				if (door == DOOR_FRONT_LEFT)
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, GetJumpOnAnim(true)));
				else
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, GetJumpOnAnim(false)));
				ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
			}
		} else {
			if (GetPassenger(0)) {
				if (GetPassenger(0)->GetPedState() == PED_DRIVING && !GetPassenger(0)->bDontDragMeOutCar) {
					if (door == DOOR_REAR_LEFT)
						ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
							(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_ELBOW_LHS));
					else
						ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
							(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_ELBOW_RHS));
					ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimPullPedOutCB, ped);
					victim = GetPassenger(0);
					unk_26C = -1;
				} else {
					ped->QuitEnteringCar();
				}
			} else {
				if (door == DOOR_REAR_LEFT)
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, GetJumpOnAnim(true)));
				else
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, GetJumpOnAnim(false)));
				ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
			}
		}

		if (victim) {
			victim->SetBeingDraggedFromCar(this, ped->m_vehDoor, false);
			if (victim->IsGangMember())
				victim->RegisterThreatWithGangPeds(ped);
			if (ped->m_nPedType == PEDTYPE_COP && victim == FindPlayerPed() && m_vehType == VEHICLE_TYPE_BIKE)
				((CCopPed *)ped)->m_bDragsPlayerFromCar = true;
			if (victim == pDriver && GetPassenger(0))
				GetPassenger(0)->SetBeingDraggedFromCar(this, CAR_DOOR_LR, false);
		}
	} else {
		ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
			(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, GetJumpOnAnim(false)));
		ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
	}
}

void
CBoat::KnockOffRiders()
{
	if (pDriver && pDriver->GetPedState() == PED_DRIVING) {
		CVector2D moveDir = -GetMoveSpeed();
		int32 dir = pDriver->GetLocalDirection(moveDir);
		if (pDriver && pDriver->GetPedState() == PED_DRIVING)
			KnockOffRider(WEAPONTYPE_RAMMEDBYCAR, dir, pDriver, false);
		if (GetPassenger(0)) {
			if (dir == -10)
				dir = GetPassenger(0)->GetLocalDirection(moveDir);
			if (GetPassenger(0) && GetPassenger(0)->GetPedState() == PED_DRIVING)
				KnockOffRider(WEAPONTYPE_RAMMEDBYCAR, dir, GetPassenger(0), false);
		}
	}
}

// names ours
float fJetskiKnockOffMinImpulse = 30.0f;
float fJetskiKnockOffImpulse = 100.0f;
float fJetskiKnockOffFrontUpMult = 7.0f;
float fJetskiKnockOffFrontMult = 0.6f;
float fJetskiKnockOffSideMult = 0.45f;
float fJetskiKnockOffUpMult = 0.05f;
float fJetskiKnockOffDownMult = 1.5f;
float fJetskiKnockOffDamageMult = 0.05f;

void
CBoat::KnockOffRidersByDamage()
{
	float impulse = m_fDamageImpulse * 800.0f / m_fMass;

	if (GetStatus() == STATUS_PLAYER)
		impulse *= 0.65f;
	else if (VehicleCreatedBy == MISSION_VEHICLE)
		impulse *= 0.4f;

	if (!bCanBeDamaged)
		return;

	if (GetStatus() == STATUS_PLAYER)
		CStats::GetPercentageProgress();

	CVector2D damageDir(-m_vecDamageNormal.x, -m_vecDamageNormal.y);
	if (pDriver && pDriver->GetPedState() == PED_DRIVING && impulse > fJetskiKnockOffMinImpulse) {
		float fwd;
		if (Abs(DotProduct(m_vecDamageNormal, GetForward())) > 0.85f) {
			fwd = Max(0.0f, DotProduct(m_vecDamageNormal, CVector(0.0f, 0.0f, 1.0f)));
			if (fwd < 0.85f)
				fwd = 0.0f;
			fwd = fJetskiKnockOffFrontMult + fJetskiKnockOffFrontUpMult * fwd * fwd;
		} else
			fwd = fJetskiKnockOffFrontMult;

		float upNormal = DotProduct(m_vecDamageNormal, GetUp());
		impulse *= fwd * Abs(DotProduct(m_vecDamageNormal, GetForward())) +
			fJetskiKnockOffSideMult * Abs(DotProduct(m_vecDamageNormal, GetRight())) +
			fJetskiKnockOffUpMult * MaxF(upNormal, 0.0f) - fJetskiKnockOffDownMult * MinF(upNormal, 0.0f);

		if (impulse > fJetskiKnockOffImpulse) {
			int32 dir = -10;
			if (pDriver) {
				dir = pDriver->GetLocalDirection(damageDir);
				if (pDriver->m_fHealth > 0.0f)
					pDriver->InflictDamage(m_pDamageEntity, WEAPONTYPE_RAMMEDBYCAR, fJetskiKnockOffDamageMult * impulse,
						PEDPIECE_TORSO, dir);
				if (pDriver && pDriver->GetPedState() == PED_DRIVING)
					KnockOffRider(WEAPONTYPE_RAMMEDBYCAR, dir, pDriver, false);
			}
			if (GetPassenger(0)) {
				if (dir == -10)
					dir = GetPassenger(0)->GetLocalDirection(damageDir);
				if (GetPassenger(0)->m_fHealth > 0.0f)
					GetPassenger(0)->InflictDamage(m_pDamageEntity, WEAPONTYPE_RAMMEDBYCAR,
						fJetskiKnockOffDamageMult * impulse, PEDPIECE_TORSO, dir);
				if (GetPassenger(0) && GetPassenger(0)->GetPedState() == PED_DRIVING)
					KnockOffRider(WEAPONTYPE_RAMMEDBYCAR, dir, GetPassenger(0), false);
			}
		}
	}
}

bool
CBoat::IsRoomForPedToLeaveCar(uint32 component, CVector *doorOffset)
{
	CVector seatOffset, seatPos, doorPos, offset, pedPos, dist, off;
	CColPoint colpoint;
	CVehicleModelInfo *mi = GetModelInfo();
	CEntity *ent = nil;
	colpoint.point.x = 0.0f;
	colpoint.point.y = 0.0f;
	colpoint.point.z = 0.0f;

	seatOffset = mi->GetFrontSeatPosn();
	if (component == CAR_DOOR_LR || component == CAR_DOOR_RR)
		seatOffset = mi->m_positions[CAR_POS_BACKSEAT];
	if (component == CAR_DOOR_LF || component == CAR_DOOR_LR)
		seatOffset.x = -seatOffset.x;
	seatPos = GetMatrix() * seatOffset;

	doorPos = CPed::GetPositionToOpenCarDoor(this, component);
	if (doorOffset) {
		off = *doorOffset;
		if (component == CAR_DOOR_RF || component == CAR_DOOR_RR)
			off.x = -off.x;
		offset = Multiply3x3(GetMatrix(), off);
		doorPos += offset;
	}

	if (GetUp().z < 0.0f) {
		seatPos.z += 0.5f;
		doorPos.z += 0.5f;
	}

	dist = doorPos - seatPos;

	// Removing that makes this func. return false for van doors.
	doorPos.z += 0.5f;
	float length = dist.Magnitude();
	pedPos = seatPos + dist * ((length + 0.6f) / length);

	if (!CWorld::GetIsLineOfSightClear(seatPos, pedPos, true, false, false, true, false, false, false, true))
		return false;
	if (CWorld::TestSphereAgainstWorld(doorPos, 0.6f, this, true, true, false, true, false, false, false, true))
		return false;
	bool found =
		CWorld::ProcessVerticalLine(doorPos, 1000.0f, colpoint, ent, true, false, false, true, false, false, nil, true);
	float upperZ = colpoint.GetPoint().z;
	if (found && upperZ > doorPos.z && upperZ < doorPos.z + 0.6f)
		return false;
	float lowerZ;
	if (!bIsInWater) {
		if (!CWorld::ProcessVerticalLine(
				doorPos, -1000.0f, colpoint, ent, true, false, false, true, false, false, nil, true))
			return false;
		lowerZ = colpoint.GetPoint().z;
	} else
		CWaterLevel::GetWaterLevel(doorPos.x, doorPos.y, doorPos.z, &lowerZ, false);
	if (upperZ != 0.0f && upperZ < lowerZ)
		return false;
	return true;
}

void
CBoat::VehicleDamage(float impulse, uint16 damagedPiece, CEntity *, CVector *, CVector *, eWeaponType)
{
	if (!bCanBeDamaged)
		return;
	if (bCollisionProof)
		return;
	if (GetStatus() != STATUS_PLAYER && bOnlyDamagedByPlayer) {
		CEntity *pPed = m_pDamageEntity;
		if (pPed != FindPlayerPed()) {
			CEntity *pVehicle = m_pDamageEntity;
			if (pVehicle != FindPlayerVehicle())
				return;
		}
	}

	if (impulse == 0.0f)
		impulse = m_fDamageImpulse * pHandling->GetCollisionDamageMultiplier();

	if (GetStatus() == STATUS_PLAYER && impulse > 50.0f) {
		uint8 freq = MinOp(impulse * 800.0f / m_fMass + 100.0f, 250.0f);
		uint16 dur = 40000 / freq;
		CPad::GetPad(0)->StartShake(dur, freq);
	}

	if (impulse > 25.0f && GetStatus() != STATUS_WRECKED) {
		float prevHealth = m_fHealth;
		if (prevHealth >= 250.0f) {
			if (GetStatus() == STATUS_PLAYER && CStats::GetPercentageProgress() >= 100.0f)
				impulse *= 0.5f;

			if (this == FindPlayerVehicle()) {
				if (!bTakeLessDamage)
					m_fHealth -= (impulse - 25.0f) / 2.0f;
				else
					m_fHealth -= (impulse - 25.0f) / 6.0f;
			} else {
				if (impulse > 60.0f && pDriver)
					pDriver->Say(SOUND_PED_ANNOYED_DRIVER);
				if (!bTakeLessDamage)
					m_fHealth -= (impulse - 25.0f) / 4.0f;
				else
					m_fHealth -= (impulse - 25.0f) / 12.0f;

				if (bIsLawEnforcer && FindPlayerVehicle()) {
					CEntity *pEntity = m_pDamageEntity;
					if (pEntity == FindPlayerVehicle() && GetStatus() != STATUS_ABANDONED &&
						m_vecMoveSpeed.Magnitude() <= FindPlayerVehicle()->m_vecMoveSpeed.Magnitude() &&
						FindPlayerVehicle()->m_vecMoveSpeed.Magnitude() > 0.1f)
						FindPlayerPed()->SetWantedLevelNoDrop(1);
				}
			}

			if (m_fHealth <= 0.0f && prevHealth > 0.0f) {
				m_fHealth = 1.0f;
				m_pSetOnFireEntity = m_pDamageEntity;
			}
		}
	}

	if (m_vehType == VEHICLE_TYPE_JETSKI)
		KnockOffRidersByDamage();

	// Damage particles
	if (m_fHealth <= 460.0f && GetStatus() != STATUS_WRECKED && IsNearCamera(this, 200.0f)) {
		float speedSq = GetMoveSpeed().MagnitudeSqr();
		CVector smokePos;
		CVector smokeDir = 0.8f * GetMoveSpeed();
		switch (m_modelIndex) {
		case MI_SQUALO:
		case MI_SPEEDER:
		case MI_JETMAX:
			smokePos = CVector(0.4f, -2.4f, 0.8f);
			smokeDir += 0.05f * GetRight();
			smokeDir.z += 0.2f * GetMoveSpeed().z;
			break;
		case MI_REEFER:
			smokePos = CVector(-2.1f, -2.0f, 0.6f);
			smokeDir -= 0.07f * GetRight();
			break;
		case MI_JETSKI:
			smokePos = CVector(0.0f, 1.1f, 0.5f);
			smokeDir -= 0.08f * GetRight();
			break;
		case MI_BOAT_264:
			smokePos = CVector(0.0f, -3.5f, 0.5f);
			smokeDir += 0.05f * GetRight();
			smokeDir.z += 0.2f * GetMoveSpeed().z;
			break;
		case MI_COASTG:
			smokePos = CVector(0.2f, -3.5f, 0.8f);
			smokeDir += 0.05f * GetRight();
			smokeDir.z += 0.2f * GetMoveSpeed().z;
			break;
		default:
			smokePos = CVector(-1.5f, -0.5f, 1.2f);
			smokeDir -= 0.08f * GetRight();
			break;
		}

		smokePos = GetMatrix() * smokePos;

		// On fire
		if (m_fHealth < 250.0f) {
			CVector flameDir;
			flameDir.x = 0.0f;
			flameDir.y = 0.0f;
			flameDir.z = CGeneral::GetRandomNumberInRange(2.25f * 0.005f, 2.25f * 0.04f);
			CParticle::AddParticle(PARTICLE_CARFLAME, smokePos, flameDir, nil, 0.9f);
			CVector smokePos2 = smokePos;
			smokePos2.x += CGeneral::GetRandomNumberInRange(-2.25f / 4.0f, 2.25f / 4.0f);
			smokePos2.y += CGeneral::GetRandomNumberInRange(-2.25f / 4.0f, 2.25f / 4.0f);
			smokePos2.z += CGeneral::GetRandomNumberInRange(2.25f / 4.0f, 2.25f);
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, smokePos2, CVector(0.0f, 0.0f, 0.0f));

			m_fDamage += CTimer::GetTimeStepInMilliseconds();
			if (m_fDamage > 5000.0f)
				BlowUpCar(m_pSetOnFireEntity, false);
		}

		if (speedSq < 0.25f && (CTimer::GetFrameCounter() + m_randomSeed) & 1)
			CParticle::AddParticle(PARTICLE_ENGINE_STEAM, smokePos, smokeDir);
		if (speedSq < 0.25f && m_fHealth <= 390.0f) {
			smokeDir *= 1.25f;
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE, smokePos, smokeDir);
		}
	}
}
