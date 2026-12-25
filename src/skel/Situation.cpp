#include "camera.h"
#include "clock.h"
#include "cutscenemgr.h"
#include "menu.h"
#include "pad.h"
#include "ped.h"
#include "vehicle.h"
#include "weather.h"
#include "situation.h"

enum { SITUATION_FOOT, SITUATION_FIRSTPERSON, SITUATION_CAR, SITUATION_FLY, SITUATION_SCENE, SITUATION_MENU };	// as in sdlinput.h

int
GameSituation()
{
	if(cMenu::Instance()->IsActive())
		return SITUATION_MENU;
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || CCutsceneMgr::GetRunning())
		return SITUATION_SCENE;
	switch(TheCamera.Cams[TheCamera.ActiveCam].Mode){	// the modes in which the left stick or the mouse of CCam::Process_Sniper and the like turns the view
	case CCam::MODE_SNIPER:
	case CCam::MODE_ROCKETLAUNCHER:
	case CCam::MODE_M16_1STPERSON:
	case CCam::MODE_HELICANNON_1STPERSON:
	case CCam::MODE_CAMERA:
		return SITUATION_FIRSTPERSON;
	}
	if(player->m_bFreeAim)	// with L3 while aiming, or as a passenger with a small machine gun: the left stick moves the sight
		return SITUATION_FIRSTPERSON;
	CVehicle *vehicle = FindPlayerVehicle();
	if(vehicle == nil)
		return SITUATION_FOOT;
	switch(vehicle->GetVehicleAppearance()){
	case VEHICLE_APPEARANCE_HELI:
	case VEHICLE_APPEARANCE_PLANE:
		return SITUATION_FLY;
	}
	return SITUATION_CAR;
}

void
GamePlace(float *place, int *hour, int *weather)
{
	const CVector where = FindPlayerPed() ? FindPlayerCoors() : TheCamera.GetPosition();
	place[0] = where.x; place[1] = where.y; place[2] = where.z;
	*hour = CClock::GetHours();
	*weather = CWeather::NewWeatherType;
}

bool GameStickDownLooksUp() { return !CPad::bInvertLook4Pad; }
