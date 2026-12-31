// The state of the network game (new in VCS, a remainder of the PSP version); 0x324840 is the initialiser of this file
#include "netped.h"
#include "carctrl.h"
#include "heli.h"
#include "modelinfo.h"
#include "newvehicles.h"
#include "plane.h"
#include "streaming.h"
#include "vehicle.h"
#include "world.h"
#include "zones.h"

cNetGame gNetGame;

//! GUESS: two instructions stand in the other order in the original
cNetVehicleStates *
CreateNetVehicle(int32 model, CVector pos, float heading)
{
	CVehicle *vehicle = nil;
	CBike *bike = nil;
	CBicycle *bicycle = nil;
	CHeli *heli = nil;
	CAutomobile *car = nil;
	CQuad *quad = nil;
	CAirplane *plane = nil;
	CBoat *boat = nil;
	CStreaming::FlushRequestList();
	CStreaming::RequestModel(model, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_NOFADE);
	CStreaming::LoadAllRequestedModels(false);
	if (CModelInfo::IsBikeModel(model)) {
		bike = new CBike(model, MISSION_VEHICLE);
		vehicle = bike;
		bike->bIsStanding = true;
	} else if (CModelInfo::IsBicycleModel(model)) {
		bicycle = new CBicycle(model, MISSION_VEHICLE);
		vehicle = bicycle;
		bicycle->bIsStanding = true;
	} else if (CModelInfo::IsQuadModel(model)) {
		quad = new CQuad(model, MISSION_VEHICLE);
		vehicle = quad;
	} else if (CModelInfo::IsHeliModel(model)) {
		heli = new CHeli(model, MISSION_VEHICLE);
		heli->unk_820 = 0;
		vehicle = heli;
	} else if (CModelInfo::IsPlaneModel(model)) {
		plane = new CAirplane(model, MISSION_VEHICLE);
		vehicle = plane;
	} else if (CModelInfo::IsBoatModel(model)) {
		boat = new CBoat(model, MISSION_VEHICLE);
		vehicle = boat;
	} else if (CModelInfo::IsCarModel(model)) {
		car = new CAutomobile(model, MISSION_VEHICLE);
		vehicle = car;
	}
	float x = pos.x, y = pos.y, z = pos.z;
	if (z <= -100.0f)
		z = CWorld::FindGroundZForCoord(x, y);
	z += vehicle->GetDistanceFromCentreOfMassToBaseOfModel();
	CVector position(x, y, z);
	vehicle->SetPosition(position);
	vehicle->SetHeading(DEGTORAD(heading));
	vehicle->SetStatus(STATUS_PHYSICS);
	vehicle->bIsLocked = true;
	CCarCtrl::JoinCarWithRoadSystem(vehicle);
	vehicle->GetAutoPilot()->SetCarMission(MISSION_NONE);
	vehicle->GetAutoPilot()->SetTempAction(TEMPACT_NONE);
	vehicle->GetAutoPilot()->SetDrivingStyle(DRIVINGSTYLE_STOP_FOR_CARS);
	vehicle->GetAutoPilot()->SetCruiseSpeed(9);
	vehicle->GetAutoPilot()->m_fMaxTrafficSpeed = 9.0f;
	vehicle->GetAutoPilot()->m_aRoute[0].m_nLane = vehicle->GetAutoPilot()->m_aRoute[1].m_nLane =
		vehicle->GetAutoPilot()->m_aRoute[2].m_nLane = vehicle->GetAutoPilot()->m_aRoute[3].m_nLane = 0;
	vehicle->bEngineOn = false;
	vehicle->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&position);
	vehicle->bHasBeenOwnedByPlayer = true;
	vehicle->m_nDoorLock = CARLOCK_UNLOCKED;
	CWorld::Add(vehicle);
	if (CModelInfo::IsCarModel(model))
		return new cNetCarStates(car);
	if (CModelInfo::IsBikeModel(model))
		return new cNetBikeStates(bike);
	if (CModelInfo::IsBicycleModel(model))
		return new cNetBicycleStates(bicycle);
	if (CModelInfo::IsQuadModel(model))
		return new cNetQuadStates(quad);
	if (CModelInfo::IsHeliModel(model))
		return new cNetHeliStates(heli);
	if (CModelInfo::IsPlaneModel(model))
		return new cNetAirplaneStates(plane);
	if (CModelInfo::IsBoatModel(model))
		return new cNetBoatStates(boat);
	return nil;
}
