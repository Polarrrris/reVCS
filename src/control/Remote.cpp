// Remote.cpp: remote controlled cars
#include "remote.h"
#include "vehicle.h"
#include "camera.h"
#include "carctrl.h"
#include "world.h"
#include "playerinfo.h"
#include "timer.h"

CVehicle *
CRemote::GivePlayerRemoteControlledCar(float x, float y, float z, float rot, uint16 model)
{
	CAutomobile *car = new CAutomobile(model, MISSION_VEHICLE);
	bool found;

	z = CWorld::FindGroundZFor3DCoord(x, y, z + 2.0f, &found) + car->GetDistanceFromCentreOfMassToBaseOfModel();

	car->SetRotateZOnly(rot);
	car->SetPosition(x, y, z);
	car->SetStatus(STATUS_PLAYER_REMOTE);
	car->bIsLocked = true;

	CCarCtrl::JoinCarWithRoadSystem(car);
	car->GetAutoPilot()->m_aRoute[ROUTE_PREV].m_nLane = 0;
	car->GetAutoPilot()->SetCarMission(MISSION_NONE);
	car->GetAutoPilot()->SetTempAction(TEMPACT_NONE);
	car->GetAutoPilot()->SetDrivingStyle(DRIVINGSTYLE_STOP_FOR_CARS);
	car->GetAutoPilot()->m_aRoute[ROUTE_CURRENT].m_nLane = car->GetAutoPilot()->m_aRoute[ROUTE_NEXT].m_nLane =
		car->GetAutoPilot()->m_aRoute[ROUTE_AFTERNEXT].m_nLane = 0;
	car->GetAutoPilot()->m_nCruiseSpeed = car->GetAutoPilot()->m_fMaxTrafficSpeed = 9.0f;
	car->bEngineOn = true;
	CWorld::Add(car);
	if (FindPlayerVehicle())
		FindPlayerVehicle()->SetStatus(STATUS_PLAYER_DISABLED);

	CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle = car;
	if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle)
		CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->RegisterReference(
			(CEntity **)&CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle);
	int32 appearance = CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->GetVehicleAppearance();
	if (appearance == VEHICLE_APPEARANCE_PLANE || appearance == VEHICLE_APPEARANCE_HELI) {
		TheCamera.TakeControl(car, CCam::MODE_CAM_ON_A_STRING, INTERPOLATION, CAMCONTROL_SCRIPT);
		TheCamera.SetZoomValueCamStringScript(0);
	} else
		TheCamera.TakeControl(car, CCam::MODE_BEHINDCAR, INTERPOLATION, CAMCONTROL_SCRIPT);
	return car;
}

void
CRemote::TakeRemoteControlledCarFromPlayer(bool blowUp)
{
	if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->VehicleCreatedBy == MISSION_VEHICLE) {
		if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->GetStatus() == STATUS_WRECKED) {
		} else
			CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->SetStatus(STATUS_ABANDONED);
		CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->VehicleCreatedBy = RANDOM_VEHICLE;
		CCarCtrl::NumMissionCars--;
		CCarCtrl::NumRandomCars++;
	}
	CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->bIsLocked = false;
	CWorld::Players[CWorld::PlayerInFocus].m_nTimeLostRemoteCar = CTimer::GetTimeInMilliseconds();
	CWorld::Players[CWorld::PlayerInFocus].m_bInRemoteMode = true;
	CWorld::Players[CWorld::PlayerInFocus].m_bBlowUpRemoteCar = blowUp;
	CWorld::Players[CWorld::PlayerInFocus].m_bFadeAfterRemoteCar = true;
}
