// Pad.cpp: cheats, CControllerState, CPad
#include "pad.h"
#include "credits.h"
#include "devicemanager.h"
#include "text.h"
#include "font.h"
#include "sprite2d.h"
#include "hud.h"
#include "stats.h"
#include "streaming.h"
#include "modelinfo.h"
#include "modelindices.h"
#include "pools.h"
#include "ped.h"
#include "pedtype.h"
#include "vehicle.h"
#include "world.h"
#include "playerinfo.h"
#include "camera.h"
#include "game.h"
#include "frontend.h"
#include "general.h"
#include "timer.h"
#include "preferences.h"
#include "menu.h"
#include "darkel.h"
#include "weather.h"
#include "population.h"
#include "carctrl.h"
#include "wanted.h"
#include "pathfind.h"
#include "effects.h"
#include "handling.h"
#include "damagemanager.h"

#define CHEATED \
	CStats::CheatedCount += 1000; \
	CPad::bHasPlayerCheated = true

enum {
	MI_BRASS_KNUCKLES = 331,
	MI_KNIFE = 335,
	MI_KATANA = 340,
	MI_CHAINSAW,
	MI_COLT45 = 346,
	MI_PYTHON,
	MI_RUGER,
	MI_SPAS12_SHOTGUN = 350,
	MI_STUBBY_SHOTGUN,
	MI_M4,
	MI_TEC9,
	MI_UZI,
	MI_SILENCEDINGRAM,
	MI_MP5,
	// order of Vice City
	MI_SNIPERRIFLE,
	MI_LASERSCOPE,
	MI_ROCKETLAUNCHER,
	MI_FLAMETHROWER,
	MI_M60,
	MI_MINIGUN,
	MI_BOMB,
	MI_MINIGUN2 = 366
};

extern bool gMultiplayerCheat1, gMultiplayerCheat2, gMultiplayerCheat3, gMultiplayerCheat4; // 3d02dc..3d02e8
extern bool gGlassCarsCheat, gTopsyTurvyCheat;
extern bool gbFastTime, gbBlackCars, gbPinkCars;

CPad Pads[2];
bool CPad::bHasPlayerCheated = false;
bool CPad::bInvertLook4Pad = false;
bool CPad::bMapPadOneToPadTwo = false;
bool CPad::bDebug = false;
bool CPad::m_bSwapNippleAndDPad = false;

// Abs of the mathematics header for int16: takes a reference, so the values lie in the stack frame
inline int16
Abs(const int16 &x)
{
	return x < 0 ? -x : x;
}
extern bool gbLoadingSplash; // Main.cpp
enum { MI_198 = 198, MI_251 = 251, MI_275 = 275 }; // a plane, a car with a weapon that moves (?), a quad (?)

void
ActivatePedThreat()
{
	CPedPool *pool = CPools::GetPedPool();
	int i = pool->GetSize();
	while (--i != -1) {
		CPed *ped = pool->GetSlot(i);
		if (ped)
			ped->m_fearFlags = CPedType::GetThreats(ped->m_nPedType);
	}
}
void
WeaponCheat1()
{
	if (CDarkel::FrenzyOnGoing())
		return;
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT2"), true, false, true);
	CStreaming::RequestModel(MI_BRASS_KNUCKLES, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_KNIFE, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_MOLOTOV, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_COLT45, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_SHOTGUN, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_TEC9, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_RUGER, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_SNIPERRIFLE, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_FLAMETHROWER, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_BRASSKNUCKLE, 1, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_KNIFE, 1, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_MOLOTOV, 10, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_COLT45, 100, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_SHOTGUN, 50, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_TEC9, 150, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_RUGER, 120, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_SNIPERRIFLE, 25, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_FLAMETHROWER, 250, true);
	CStreaming::SetModelIsDeletable(MI_BRASS_KNUCKLES);
	CStreaming::SetModelIsDeletable(MI_COLT45);
	CStreaming::SetModelIsDeletable(MI_TEC9);
	CStreaming::SetModelIsDeletable(MI_KNIFE);
	CStreaming::SetModelIsDeletable(MI_MOLOTOV);
	CStreaming::SetModelIsDeletable(MI_SHOTGUN);
	CStreaming::SetModelIsDeletable(MI_RUGER);
	CStreaming::SetModelIsDeletable(MI_SNIPERRIFLE);
	CStreaming::SetModelIsDeletable(MI_FLAMETHROWER);
	CHEATED;
}
void
WeaponCheat2()
{
	if (CDarkel::FrenzyOnGoing())
		return;
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT2"), true, false, true);
	CStreaming::RequestModel(MI_KATANA, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_GRENADE, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_BOMB, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_PYTHON, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_STUBBY_SHOTGUN, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_SILENCEDINGRAM, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_M4, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_LASERSCOPE, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_ROCKETLAUNCHER, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_KATANA, 0, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_DETONATOR_GRENADE, 10, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_PYTHON, 40, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_STUBBY_SHOTGUN, 25, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_SILENCED_INGRAM, 100, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_M4, 150, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_LASERSCOPE, 21, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_ROCKETLAUNCHER, 5, true);
	CStreaming::SetModelIsDeletable(MI_KATANA);
	CStreaming::SetModelIsDeletable(MI_GRENADE);
	CStreaming::SetModelIsDeletable(MI_BOMB);
	CStreaming::SetModelIsDeletable(MI_PYTHON);
	CStreaming::SetModelIsDeletable(MI_STUBBY_SHOTGUN);
	CStreaming::SetModelIsDeletable(MI_SILENCEDINGRAM);
	CStreaming::SetModelIsDeletable(MI_M4);
	CStreaming::SetModelIsDeletable(MI_LASERSCOPE);
	CStreaming::SetModelIsDeletable(MI_ROCKETLAUNCHER);
	CHEATED;
}
void
WeaponCheat3()
{
	if (CDarkel::FrenzyOnGoing())
		return;
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT2"), true, false, true);
	CStreaming::RequestModel(MI_CHAINSAW, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_GRENADE, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_PYTHON, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_SPAS12_SHOTGUN, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_MP5, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_M4, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_LASERSCOPE, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_MINIGUN, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_MINIGUN2, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_CHAINSAW, 0, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_GRENADE, 10, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_PYTHON, 40, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_SPAS12_SHOTGUN, 30, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_MP5, 100, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_M4, 150, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_LASERSCOPE, 21, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_MINIGUN, 500, true);
	CStreaming::SetModelIsDeletable(MI_CHAINSAW);
	CStreaming::SetModelIsDeletable(MI_GRENADE);
	CStreaming::SetModelIsDeletable(MI_PYTHON);
	CStreaming::SetModelIsDeletable(MI_SPAS12_SHOTGUN);
	CStreaming::SetModelIsDeletable(MI_MP5);
	CStreaming::SetModelIsDeletable(MI_M4);
	CStreaming::SetModelIsDeletable(MI_LASERSCOPE);
	CStreaming::SetModelIsDeletable(MI_MINIGUN);
	CStreaming::SetModelIsDeletable(MI_MINIGUN2);
	CHEATED;
}
void
GlassCarsCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gGlassCarsCheat = !gGlassCarsCheat;
	CHEATED;
}
void
HealthCheat(uint8 message)
{
	if (message)
		CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT3"), true, false, true);
	FindPlayerPed()->m_fHealth = CWorld::Players[0].m_nMaxHealth;
	if (FindPlayerVehicle()) {
		FindPlayerVehicle()->m_fHealth = FindPlayerVehicle()->m_fMaxHealth;
		if (FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_CAR) {
			((CAutomobile *)FindPlayerVehicle())->Damage.SetEngineStatus(0);
			((CAutomobile *)FindPlayerVehicle())->Damage.SetWheelStatus(0, WHEEL_STATUS_OK);
			((CAutomobile *)FindPlayerVehicle())->Damage.SetWheelStatus(1, WHEEL_STATUS_OK);
			((CAutomobile *)FindPlayerVehicle())->Damage.SetWheelStatus(2, WHEEL_STATUS_OK);
			((CAutomobile *)FindPlayerVehicle())->Damage.SetWheelStatus(3, WHEEL_STATUS_OK);
		}
	}
	CHEATED;
}
void
VehicleCheat(int model)
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	uint8 flags = CStreaming::GetModelFlags(model);
	CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	if (CStreaming::HasModelLoaded(model)) {
		CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
		if (!(flags & STREAMFLAGS_DONT_REMOVE)) {
			CStreaming::SetModelIsDeletable(model);
			CStreaming::SetModelTexListIsDeletable(model);
		}
		int32 node =
			gpThePaths->FindNodeClosestToCoors(FindPlayerCoors(), PATH_CAR, 100.0f, false, false, false, false);
		if (node >= 0) {
			CAutomobile *vehicle = new CAutomobile(model, RANDOM_VEHICLE);
			if (vehicle) {
				CVector pos;
				gpThePaths->m_pathNodes[node].GetPosition(pos);
				vehicle->SetPosition(pos.x, pos.y, pos.z + 4.0f);
				// with the SetOrientation of the group peds (stores the position, no Translate)
				vehicle->SetOrientation(0.0f, 0.0f, DEGTORAD(200.0f));
				vehicle->SetStatus(STATUS_ABANDONED);
				vehicle->m_nDoorLock = CARLOCK_UNLOCKED;
				CWorld::Add(vehicle);
			}
		}
	}
	CHEATED;
}
void
RhinoCheat()
{
	VehicleCheat(MI_RHINO);
} // 16d4e8, name ours
void
TrashmasterCheat()
{
	VehicleCheat(241);
} // MI_TRASH: 139 in LCS
void
BlowUpCarsCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (--i != -1) {
		CVehicle *veh = pool->GetSlot(i);
		if (veh)
			veh->BlowUpCar(nil);
	}
}
void
MayhemCheat()
{
	static uint8 bMayhem = false;
	bMayhem ^= 1;
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	for (int32 i = PEDTYPE_CIVMALE; i < 21; i++) {
		if (bMayhem)
			CPedType::SetThreats(i, 0xFFFFF);
		else
			CPedType::SetThreats(i, 0);
	}
	ActivatePedThreat();
	CHEATED;
}
void
EverybodyAttacksPlayerCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	for (int32 i = PEDTYPE_CIVMALE; i < 21; i++)
		CPedType::AddThreat(i, PED_FLAG_PLAYER1);
	ActivatePedThreat();
	CHEATED;
}
void
WeaponsForAllCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CPopulation::ms_bGivePedsWeapons = !CPopulation::ms_bGivePedsWeapons;
	CHEATED;
}
void
FastTimeCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	if (CTimer::ms_fTimeScale < 4.0f)
		CTimer::ms_fTimeScale *= 2.0f;
	CHEATED;
}
void
SlowTimeCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	if (CTimer::ms_fTimeScale > 0.25f)
		CTimer::ms_fTimeScale *= 0.5f;
	CHEATED;
}
void
MoneyCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT6"), true, false, true);
	CHEATED;
	CWorld::Players[CWorld::PlayerInFocus].m_nMoney += 250000;
}
void
ArmourCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT4"), true, false, true);
	FindPlayerPed()->m_fArmour = CWorld::Players[0].m_nMaxArmour;
	CHEATED;
}
void
WantedLevelUpCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT5"), true, false, true);
	CPlayerPed *player = FindPlayerPed();
	int32 level = Min(FindPlayerPed()->m_Wanted.m_nWantedLevel + 2, 6);
	player->CheatWantedLevel(level);
	CHEATED;
}
void
WantedLevelDownCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT5"), true, false, true);
	FindPlayerPed()->CheatWantedLevel(0);
	CHEATED;
}
void
SunnyWeatherCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT7"), true, false, true);
	CWeather::ForceWeatherNow(0);
	CHEATED;
}
void
ExtraSunnyWeatherCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT7"), true, false, true);
	CWeather::ForceWeatherNow(4);
	CHEATED;
}
void
CloudyWeatherCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT7"), true, false, true);
	CWeather::ForceWeatherNow(1);
	CHEATED;
}
void
RainyWeatherCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT7"), true, false, true);
	CWeather::ForceWeatherNow(2);
	CHEATED;
}
void
FoggyWeatherCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT7"), true, false, true);
	CWeather::ForceWeatherNow(3);
	CHEATED;
}
void
FastWeatherCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gbFastTime = !gbFastTime;
	CHEATED;
}
void
StrongGripCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CVehicle::bCheat3 = !CVehicle::bCheat3;
	CHEATED;
}
void
MultiplayerUnlockCheat1()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gMultiplayerCheat1 = !gMultiplayerCheat1;
	CHEATED;
}
void
MultiplayerUnlockCheat2()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gMultiplayerCheat2 = !gMultiplayerCheat2;
	CHEATED;
}
void
MultiplayerUnlockCheat3()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gMultiplayerCheat3 = !gMultiplayerCheat3;
	CHEATED;
}
void
MultiplayerUnlockCheat4()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gMultiplayerCheat4 = !gMultiplayerCheat4;
	CHEATED;
}
void
SuicideCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	FindPlayerPed()->InflictDamage(nil, WEAPONTYPE_UNARMED, 1000.0f, PEDPIECE_TORSO, 0, 0);
	CHEATED;
}
void
TrafficLightsCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CTrafficLights::bGreenLightsCheat = true;
	CHEATED;
}
void
MadCarsCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CCarCtrl::bMadDriversCheat = true;
	CHEATED;
}
void
BlackCarsCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gbBlackCars = true;
	gbPinkCars = false;
	CHEATED;
}
void
PickUpChicksCheat()
{
	if (FindPlayerVehicle() && (FindPlayerVehicle()->IsCar() || FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BIKE)) {
		CVehicle *vehicle = FindPlayerVehicle();
		if (FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BIKE) {
			if (vehicle->GetPassenger(0))
				vehicle->GetPassenger(0)->SetObjective(OBJECTIVE_LEAVE_CAR, vehicle);
		}
		CPed *someoneElse = (CPed *)CWorld::TestSphereAgainstWorld(
			vehicle->GetPosition(), 6.0f, FindPlayerPed(), false, false, true, false, false, false, false, false);
		if (someoneElse && someoneElse->m_nPedState != PED_DRIVING) {
			CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
			someoneElse->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, vehicle);
			CHEATED;
		}
	}
}
void
FannyMagnetCheat()
{
	CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CPed::bFannyMagnetCheat = true;
	CHEATED;
}

void
CPad::Initialise()
{
	DeviceManager.Open();
	for (int i = 0; i < 2; i++) {
		Pads[i].Clear(true);
		Pads[i].Mode = 2;
		m_bSwapNippleAndDPad = false;
	}
	bObsoleteControllerMessage = false;
	bOldDisplayNoControllerMessage = false;
	bDisplayNoControllerMessage = false;
	bMapPadOneToPadTwo = false;
	bDebug = false;
	GetPad(0)->m_fRightStickMultiplier = 0.5f;
	GetPad(0)->m_fLeftStickMultiplier = 1.05f;
}
void
CControllerState::Clear()
{
	LeftStickX = LeftStickY = RightStickX = RightStickY = 0;
	LeftShoulder1 = LeftShoulder2 = RightShoulder1 = RightShoulder2 = 0;
	DPadUp = DPadDown = DPadLeft = DPadRight = 0;
	Start = Select = 0;
	Square = Triangle = Cross = Circle = 0;
	LeftShock = RightShock = 0;
	LeftStickUp = LeftStickDown = LeftStickLeft = LeftStickRight = 0;
}
void
CPad::Clear(bool bResetPlayerControls)
{
	unk_00 = 0;
	NewState.Clear();
	OldState.Clear();
	Phase = 0;
	ShakeFreq = 0;
	ShakeDur = 0;
	for (int32 i = 0; i < DRUNK_BUFFER_SIZE; i++) {
		SteeringLeftRightBuffer[i] = 0;
		SteeringUpDownBuffer[i] = 0;
	}
	DrunkDrivingBufferUsed = 0;
	if (bResetPlayerControls)
		DisablePlayerControls = 0;
	JustOutOfFrontend = 0;
	bApplyBrakes = 0;
	for (uint8 j = 0; j < 8; j++)
		bHornHistory[j] = 0;
	iCurrHornHistory = 0;
	for (int32 k = 0; k < 12; k++)
		CheatString[k] = ' ';
	LastTimeTouched = CTimer::GetTimeInMilliseconds();
	AverageWeapon = 0;
	AverageEntries = 0;
	NoShakeBeforeThis = -10000;
	unk_C4 = -10000;
	m_nCrossPressTime = -1;
}
uint32
CPad::InputHowLongAgo()
{
	return CTimer::GetTimeInMilliseconds() - LastTimeTouched;
}
void
CPad::SetDrunkInputDelay(int32 delay)
{
	DrunkDrivingBufferUsed = delay;
}
void
CPad::StartShake(int16 dur, uint8 freq)
{
	if (!cPreferences::Instance()->GetUseVibration())
		return;
	if (CCutsceneMgr::Instance()->m_running || CGame::playingIntro)
		return;
	if (freq == 0) {
		ShakeDur = 0;
		ShakeFreq = 0;
		return;
	}
	if (dur > ShakeDur) {
		ShakeDur = dur;
		ShakeFreq = freq;
	}
}
void
CPad::StartShake_Distance(int16 dur, uint8 freq, float x, float y, float z)
{
	if (!cPreferences::Instance()->GetUseVibration())
		return;
	if (CCutsceneMgr::Instance()->m_running || CGame::playingIntro)
		return;
	float dist = Sqrt(
		SQR(TheCamera.GetPosition().x - x) + SQR(TheCamera.GetPosition().y - y) + SQR(TheCamera.GetPosition().z - z));
	if (dist < 70.0f) {
		if (freq == 0) {
			ShakeDur = 0;
			ShakeFreq = 0;
			return;
		}
		if (dur > ShakeDur) {
			ShakeDur = dur;
			ShakeFreq = freq;
		}
	}
}
void
CPad::StartShake_Train(float x, float y)
{
	if (!cPreferences::Instance()->GetUseVibration())
		return;
	if (CCutsceneMgr::Instance()->m_running || CGame::playingIntro)
		return;
	if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_TRAIN)
		return;
	float dist = SQR(TheCamera.GetPosition().x - x) + SQR(TheCamera.GetPosition().y - y);
	if (dist < SQR(70.0f)) {
		dist = Sqrt(dist);
		uint8 freq = (70.0f - dist) + 30.0f;
		if (ShakeDur < 100) {
			ShakeDur = 100;
			ShakeFreq = freq;
		}
	}
}
int
Cheat_strncmp(char *sourceStr, char *origCheatStr)
{
#define ccmp(n) \
	if (sourceStr[i] != origCheatStr[i] - n) \
		return 1;
	int i = 0;
	for (;;) {
		if (origCheatStr[i] == 0)
			return 0;
		switch (i) {
		case 0: ccmp(2); break;
		case 1: ccmp(5); break;
		case 2: ccmp(10); break;
		case 3: ccmp(1); break;
		case 4: ccmp(7); break;
		case 5: ccmp(6); break;
		case 6: ccmp(10); break;
		case 7: ccmp(11); break;
		case 8: ccmp(7); break;
		case 9: ccmp(9); break;
		case 10: ccmp(3); break;
		case 11: ccmp(8); break;
		default: return 1;
		}
		i++;
	}
#undef ccmp
}

// The keys of the cheats, coded: Cheat_strncmp takes a number for each place off
static char sWeaponCheat1Keys[] = "TQ]E\\^\\W";
static char sWeaponCheat2Keys[] = "TQ^E\\Y\\W";
static char sWeaponCheat3Keys[] = "TQME\\Z\\W";
static char sMoneyCheatKeys[] = "46bYYRN`";
static char sArmourCheatKeys[] = "46]TYRN`";
static char sHealthCheatKeys[] = "46MDYRN`";
static char sWantedLevelUpCheatKeys[] = "EHVEZY\\`";
static char sWantedLevelDownCheatKeys[] = "Z]VE[Z\\`";
static char sSunnyWeatherCheatKeys[] = "EQ_S88NW";
static char sExtraSunnyWeatherCheatKeys[] = "ZQ_S88NW";
static char sCloudyWeatherCheatKeys[] = "UQ_S97NW";
static char sRainyWeatherCheatKeys[] = "VQ_S97NW";
static char sFoggyWeatherCheatKeys[] = "3Q_S_ZNW";
static char sRhinoCheatKeys[] = "4W;M9J;`";
static char sFastWeatherCheatKeys[] = "3IbVK7;=";
static char sBlowUpCarsCheatKeys[] = "4I]SS8<<";
static char sMayhemCheatKeys[] = "3IMMK7;=";
static char sEverybodyAttacksPlayerCheatKeys[] = "46<2_[^O";
static char sWeaponsForAllCheatKeys[] = "VWMM9J;`";
static char sFastTimeCheatKeys[] = "ZI^V98VW";
static char sSlowTimeCheatKeys[] = "ZY_EJIVW";
static char sStrongGripCheatKeys[] = "ZH^38[VO";
static char sSuicideCheatKeys[] = "ZI<2JI\\]";
static char sTrafficLightsCheatKeys[] = "EQ<2_ZN`";
static char sMadCarsCheatKeys[] = "UHMUSX_`";
static char sBlackCarsCheatKeys[] = "ZZMM97<<";
static char sTrashmasterCheatKeys[] = "V6^2[X_O";
static char sPickUpChicksCheatKeys[] = "3Z]28X_O";
static char sFannyMagnetCheatKeys[] = "U6_D8J;]";
static char sUpsideDownCheatKeys1[] = "TQ<28Y]^";
static char sUpsideDownCheatKeys2[] = "NW;39RVW";
static char sMultiplayerUnlockCheat1Keys[] = "37^TZ[_`";
static char sMultiplayerUnlockCheat2Keys[] = "46bDJ[_`";
static char sMultiplayerUnlockCheat3Keys[] = "37]Y_[_`";
static char sMultiplayerUnlockCheat4Keys[] = "46MU[[_`";
static char sGlassCarsCheatKeys[] = "46^UKR_]";

void
CPad::AddToCheatString(char c)
{
	for (int16 i = ARRAY_SIZE(CheatString) - 2; i >= 0; i--)
		CheatString[i + 1] = CheatString[i];
	CheatString[0] = c;
	if (CCutsceneMgr::Instance()->m_running)
		return;
#define _CHEATCMP(str) Cheat_strncmp(CheatString, str)
#define _CHEAT_DONE CheatString[0] = ' '
	if (!_CHEATCMP(sWeaponCheat1Keys)) {
		_CHEAT_DONE;
		WeaponCheat1();
	} else if (!_CHEATCMP(sWeaponCheat2Keys)) {
		_CHEAT_DONE;
		WeaponCheat2();
	} else if (!_CHEATCMP(sWeaponCheat3Keys)) {
		_CHEAT_DONE;
		WeaponCheat3();
	} else if (!_CHEATCMP(sMoneyCheatKeys)) {
		_CHEAT_DONE;
		MoneyCheat();
	} else if (!_CHEATCMP(sArmourCheatKeys)) {
		_CHEAT_DONE;
		ArmourCheat();
	} else if (!_CHEATCMP(sHealthCheatKeys)) {
		_CHEAT_DONE;
		HealthCheat(true);
	} else if (!_CHEATCMP(sWantedLevelUpCheatKeys)) {
		_CHEAT_DONE;
		WantedLevelUpCheat();
	} else if (!_CHEATCMP(sWantedLevelDownCheatKeys)) {
		_CHEAT_DONE;
		WantedLevelDownCheat();
	} else if (!_CHEATCMP(sSunnyWeatherCheatKeys)) {
		_CHEAT_DONE;
		SunnyWeatherCheat();
	} else if (!_CHEATCMP(sExtraSunnyWeatherCheatKeys)) {
		_CHEAT_DONE;
		ExtraSunnyWeatherCheat();
	} else if (!_CHEATCMP(sCloudyWeatherCheatKeys)) {
		_CHEAT_DONE;
		CloudyWeatherCheat();
	} else if (!_CHEATCMP(sRainyWeatherCheatKeys)) {
		_CHEAT_DONE;
		RainyWeatherCheat();
	} else if (!_CHEATCMP(sFoggyWeatherCheatKeys)) {
		_CHEAT_DONE;
		FoggyWeatherCheat();
	} else if (!_CHEATCMP(sRhinoCheatKeys)) {
		_CHEAT_DONE;
		RhinoCheat();
	} else if (!_CHEATCMP(sFastWeatherCheatKeys)) {
		_CHEAT_DONE;
		FastWeatherCheat();
	} else if (!_CHEATCMP(sBlowUpCarsCheatKeys)) {
		_CHEAT_DONE;
		BlowUpCarsCheat();
	} else if (!_CHEATCMP(sMayhemCheatKeys)) {
		_CHEAT_DONE;
		MayhemCheat();
	} else if (!_CHEATCMP(sEverybodyAttacksPlayerCheatKeys)) {
		_CHEAT_DONE;
		EverybodyAttacksPlayerCheat();
	} else if (!_CHEATCMP(sWeaponsForAllCheatKeys)) {
		_CHEAT_DONE;
		WeaponsForAllCheat();
	} else if (!_CHEATCMP(sFastTimeCheatKeys)) {
		_CHEAT_DONE;
		FastTimeCheat();
	} else if (!_CHEATCMP(sSlowTimeCheatKeys)) {
		_CHEAT_DONE;
		SlowTimeCheat();
	} else if (!_CHEATCMP(sStrongGripCheatKeys)) {
		_CHEAT_DONE;
		StrongGripCheat();
	} else if (!_CHEATCMP(sSuicideCheatKeys)) {
		_CHEAT_DONE;
		SuicideCheat();
	} else if (!_CHEATCMP(sTrafficLightsCheatKeys)) {
		_CHEAT_DONE;
		TrafficLightsCheat();
	} else if (!_CHEATCMP(sMadCarsCheatKeys)) {
		_CHEAT_DONE;
		MadCarsCheat();
	} else if (!_CHEATCMP(sBlackCarsCheatKeys)) {
		_CHEAT_DONE;
		BlackCarsCheat();
	} else if (!_CHEATCMP(sTrashmasterCheatKeys)) {
		_CHEAT_DONE;
		TrashmasterCheat();
	} else if (!_CHEATCMP(sUpsideDownCheatKeys1) || !_CHEATCMP(sUpsideDownCheatKeys2)) {
		_CHEAT_DONE;
		gTopsyTurvyCheat = !gTopsyTurvyCheat;
		CHud::Instance()->SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	} else if (!_CHEATCMP(sPickUpChicksCheatKeys)) {
		_CHEAT_DONE;
		PickUpChicksCheat();
	} else if (!_CHEATCMP(sFannyMagnetCheatKeys)) {
		_CHEAT_DONE;
		FannyMagnetCheat();
	} else if (!_CHEATCMP(sMultiplayerUnlockCheat1Keys)) {
		_CHEAT_DONE;
		MultiplayerUnlockCheat1();
	} else if (!_CHEATCMP(sMultiplayerUnlockCheat2Keys)) {
		_CHEAT_DONE;
		MultiplayerUnlockCheat2();
	} else if (!_CHEATCMP(sMultiplayerUnlockCheat3Keys)) {
		_CHEAT_DONE;
		MultiplayerUnlockCheat3();
	} else if (!_CHEATCMP(sMultiplayerUnlockCheat4Keys)) {
		_CHEAT_DONE;
		MultiplayerUnlockCheat4();
	} else if (!_CHEATCMP(sGlassCarsCheatKeys)) {
		_CHEAT_DONE;
		GlassCarsCheat();
	}
}
void
CPad::UpdatePads()
{
	GetPad(0)->Update(0);
	GetPad(1)->NewState.Clear();
	GetPad(1)->OldState.Clear();
}
// 16f870, "OS_GamepadButton" in the table: pressure of a button, four times as sensitive
void
unk_16f870(int16 *button)
{
	*button = Min(255, *button * 4);
}
static unsigned char act_direct[6];
static unsigned char act_align[6];
// 16f7e8
void
unk_16f7e8(int16 *axis)
{
	int16 v = *axis - 128;
	if (v < 43 && v >= -42)
		*axis = 0;
	else
		*axis = v > 0 ? Max(0, v - 42) * 127 / 85 : Min(0, v + 42) * 127 / 85;
}
#define ANY_BUTTON_PRESSED(s) \
	(s.RightStickX || s.RightStickY || s.LeftStickX || s.LeftStickY || s.DPadUp || s.DPadDown || s.DPadLeft || \
		s.DPadRight || s.Triangle || s.Cross || s.Circle || s.Square || s.Start || s.Select || s.LeftShoulder1 || \
		s.LeftShoulder2 || s.RightShoulder1 || s.RightShoulder2 || s.LeftShock || s.RightShock)
void
CPad::Update(int16 pad)
{
	OldState = NewState;
	if (pad != 0)
		return;
	bObsoleteControllerMessage = false;
	DeviceManager.Update();
	int16 id;
	int16 ext_id;
	int16 state;
	unsigned short paddata;
	unsigned char rdata[32];
	state = scePadGetState(pad, 0);
	switch (Phase) {
	case 0:
		if (state != 6 && state != 2)
			break;
		id = scePadInfoMode(pad, 0, 1, 0);
		if (id == 0)
			break;
		ext_id = scePadInfoMode(pad, 0, 2, 0);
		if (ext_id > 0)
			id = ext_id;
		switch (id) {
		case 4: // Digital controller
			Phase = 40; // Try for analog(dualshock)
			break;
		case 7: // Dualshock2 controller
			Phase = 70;
			break;
		default: Phase = 99; break;
		}
		break;
		// Analog Controller (old dualshock)
	case 40: // Analog Contoller check valid (otherwise fail phase)
		if (scePadInfoMode(pad, 0, 4, -1) == 0) {
			Phase = 99;
			break;
		}
		Phase++;
	case 41: // Analog controller: Request Lock analog mode (asynchronous)
		if (scePadSetMainMode(pad, 0, 1, 3) == 1)
			Phase++;
		break;
	case 42: // Analog controller: Check state of previous request
		if (scePadGetReqState(pad, 0) == 1) {
			Phase--;
		}
		if (scePadGetReqState(pad, 0) == 0) {
			// Lock mode complete
			Phase = 0; // Accept normal dualshock
		}
		break;
		// DualShock 2 Controller
	case 50: // Analog Contoller check valid (otherwise fail phase)
		if (scePadInfoMode(pad, 0, 4, -1) == 0) {
			Phase = 99;
			break;
		}
		Phase++;
	case 51: // Analog controller: Request Lock analog mode (asynchronous)
		if (scePadSetMainMode(pad, 0, 1, 3) == 1)
			Phase++;
		break;
	case 52: // Analog controller: Check state of previous request
		if (scePadGetReqState(pad, 0) == 1) {
			Phase--;
		}
		if (scePadGetReqState(pad, 0) == 0) {
			// Lock mode complete
			Phase = 70;
		}
		break;
	case 70: // DualShock 2 check pressure sensitive possible
		if (scePadInfoPressMode(pad, 0) == 1) {
			Phase = 76;
			break;
		}
		Phase = 99;
		break;
	case 76: // DualShock2 enable pressure sensitive mode (asynchronous function)
		if (scePadEnterPressMode(pad, 0) == 1)
			Phase++;
		break;
	case 77: // Dualshock2 check status of request pressure sensitive mode
		if (scePadGetReqState(pad, 0) == 1)
			Phase--;
		if (scePadGetReqState(pad, 0) == 0) {
			Phase = 80;
		}
		break;
		// DualShock 2 Controller
	case 80: // Set motors
		if (scePadInfoAct(pad, 0, -1, 0) == 0) {
			Phase = 99;
		}
		act_align[0] = 0; // Offset 0 for motor0
		act_align[1] = 1; // Offset 1 for motor1
		for (uint16 i = 2; i < 6; i++)
			act_align[i] = 0xff;
		// Asynchronous function
		if (scePadSetActAlign(pad, 0, act_align) == 0)
			break;
		Phase++;
		break;
	case 81:
		if (scePadGetState(pad, 0) != 5) {
			Phase = 99;
		}
		break;
	default:
		if (state == 7)
			break;
		if (state == 6 || state == 2) {
			if (ShakeDur) {
				if (cMenu::Instance()->IsActive()) {
					ShakeDur -= CTimer::GetTimeInMillisecondsPauseMode() - LastTimeTouched;
					if (ShakeDur < 0)
						ShakeDur = 0;
				} else
					ShakeDur = Max(0, ShakeDur - (int32)CTimer::GetTimeStepInMilliseconds());
				if (ShakeDur == 0) {
					act_direct[0] = 0;
					act_direct[1] = 0;
					scePadSetActDirect(pad, 0, act_direct);
				} else {
					act_direct[0] = 0;
					act_direct[1] = (unsigned char)ShakeFreq;
					scePadSetActDirect(pad, 0, act_direct);
				}
			}
			if (scePadRead(pad, 0, rdata) == 0) {
				NewState.Clear();
				break;
			}
			if ((rdata[0] == 0)) {
				paddata = (unsigned short)(0xffff ^ ((rdata[2] << 8) | rdata[3]));
				if ((rdata[1] >> 4) != 7) {
					NewState.Clear();
					if (pad == 0 && !ArePlayerControlsDisabled())
						bObsoleteControllerMessage = true;
				} else {
					if (CRecordDataForGame::RecordingState != RECORDSTATE_2 &&
						!CRecordDataForChase::ShouldThisPadBeLeftAlone(pad)) {
						if ((rdata[1] & 0xF) != 9) {
							NewState.DPadUp = (paddata & 0x1000) ? 255 : 0;
							NewState.DPadDown = (paddata & 0x4000) ? 255 : 0;
							NewState.DPadLeft = (paddata & 0x8000) ? 255 : 0;
							NewState.DPadRight = (paddata & 0x2000) ? 255 : 0;
							NewState.Triangle = (paddata & 0x10) ? 255 : 0;
							NewState.Cross = (paddata & 0x40) ? 255 : 0;
							NewState.Square = (paddata & 0x80) ? 255 : 0;
							NewState.Circle = (paddata & 0x20) ? 255 : 0;
							NewState.Start = (paddata & 0x800) ? 255 : 0;
							NewState.Select = (paddata & 0x100) ? 255 : 0;
							NewState.LeftShoulder1 = (paddata & 4) ? 255 : 0;
							NewState.LeftShoulder2 = (paddata & 1) ? 255 : 0;
							NewState.RightShoulder1 = (paddata & 8) ? 255 : 0;
							NewState.RightShoulder2 = (paddata & 2) ? 255 : 0;
							NewState.LeftShock = (paddata & 0x200) ? 255 : 0;
							NewState.RightShock = (paddata & 0x400) ? 255 : 0;
							NewState.RightStickX = rdata[4];
							NewState.RightStickY = rdata[5];
							NewState.LeftStickX = rdata[6];
							NewState.LeftStickY = rdata[7];
							unk_16f7e8(&NewState.RightStickX);
							unk_16f7e8(&NewState.RightStickY);
							unk_16f7e8(&NewState.LeftStickX);
							unk_16f7e8(&NewState.LeftStickY);
						} else {
							NewState.DPadUp = rdata[10];
							unk_16f870(&NewState.DPadUp);
							NewState.DPadDown = rdata[11];
							unk_16f870(&NewState.DPadDown);
							NewState.DPadLeft = rdata[9];
							unk_16f870(&NewState.DPadLeft);
							NewState.DPadRight = rdata[8];
							unk_16f870(&NewState.DPadRight);
							NewState.Triangle = rdata[12];
							unk_16f870(&NewState.Triangle);
							NewState.Cross = rdata[14];
							unk_16f870(&NewState.Cross);
							NewState.Square = rdata[15];
							unk_16f870(&NewState.Square);
							NewState.Circle = rdata[13];
							unk_16f870(&NewState.Circle);
							NewState.Start = (paddata & 0x800) ? 255 : 0;
							NewState.Select = (paddata & 0x100) ? 255 : 0;
							NewState.LeftShoulder1 = rdata[16];
							NewState.LeftShoulder2 = rdata[18];
							NewState.RightShoulder1 = rdata[17];
							NewState.RightShoulder2 = rdata[19];
							NewState.LeftShock = (paddata & 0x200) ? 255 : 0;
							NewState.RightShock = (paddata & 0x400) ? 255 : 0;
							NewState.RightStickX = rdata[4];
							NewState.RightStickY = rdata[5];
							NewState.LeftStickX = rdata[6];
							NewState.LeftStickY = rdata[7];
							unk_16f7e8(&NewState.RightStickX);
							unk_16f7e8(&NewState.RightStickY);
							unk_16f7e8(&NewState.LeftStickX);
							unk_16f7e8(&NewState.LeftStickY);
						}
					}
				}
				if (ANY_BUTTON_PRESSED(NewState))
					LastTimeTouched = CTimer::GetTimeInMilliseconds();
				break;
			}
			if (++iCurrHornHistory >= 8)
				iCurrHornHistory = 0;
			bHornHistory[iCurrHornHistory] = GetHorn();
			NewState.Clear();
			return;
		}
		break;
	}
	if (pad == 0) {
		bOldDisplayNoControllerMessage = bDisplayNoControllerMessage;
		if (state == 0) {
			bDisplayNoControllerMessage = true;
			Phase = 0;
			if (!cMenu::Instance()->IsActive())
				cMenu::Instance()->m_bControllerMessage = true;
			if (cMenu::Instance()->IsDisabled() || gbLoadingSplash)
				cMenu::Instance()->m_bControllerMessage = false;
		} else
			bDisplayNoControllerMessage = false;
		if (bObsoleteControllerMessage) {
			if (!cMenu::Instance()->IsActive())
				cMenu::Instance()->m_bControllerMessage = true;
			if (cMenu::Instance()->IsDisabled() || gbLoadingSplash)
				cMenu::Instance()->m_bControllerMessage = false;
		}
	}
	if (ANY_BUTTON_PRESSED(NewState))
		if (cMenu::Instance()->IsActive())
			LastTimeTouched = CTimer::GetTimeInMillisecondsPauseMode();
		else
			LastTimeTouched = CTimer::GetTimeInMilliseconds();
	// The same slip as in IsCrossHeld: the address of the function instead of the time
	if (GetCrossJustDown_())
		m_nCrossPressTime = cMenu::Instance()->IsActive() ? CTimer::GetTimeInMillisecondsPauseMode()
														  : (uint32)&CTimer::GetTimeInMillisecondsNonClipped;
	if (GetCrossJustUp())
		m_nCrossPressTime = 0xFFFFFFFF;
	if (++iCurrHornHistory >= 8)
		iCurrHornHistory = 0;
	bHornHistory[iCurrHornHistory] = GetHorn();
	for (int32 i = 8; i >= 0; i--) {
		SteeringLeftRightBuffer[i + 1] = SteeringLeftRightBuffer[i];
		SteeringUpDownBuffer[i + 1] = SteeringUpDownBuffer[i];
	}
	if (!bDisplayNoControllerMessage)
		CGame::bDemoMode = false;
	if (JustOutOfFrontend != 0)
		--JustOutOfFrontend;
}
void
CPad::FixPadsAfterSave()
{
	UpdatePads();
	if (bObsoleteControllerMessage) {
		GetPad(0)->Phase = 0;
		bObsoleteControllerMessage = false;
	}
}
void
CPad::DoCheats()
{
	GetPad(0)->DoCheats(0);
}
void
CPad::DoCheats(int16)
{
	if (GetTriangleJustDown())
		AddToCheatString('T');
	if (GetCircleJustDown())
		AddToCheatString('C');
	if (GetCrossJustDown_())
		AddToCheatString('X');
	if (GetSquareJustDown())
		AddToCheatString('S');
	if (DPadUpJustDown())
		AddToCheatString('U');
	if (GetDPadDownJustDown())
		AddToCheatString('D');
	if (GetDPadLeftJustDown())
		AddToCheatString('L');
	if (GetDPadRightJustDown_())
		AddToCheatString('R');
	if (GetLeftShoulder1JustDown())
		AddToCheatString('1');
	if (GetRightShoulder1JustDown())
		AddToCheatString('2');
}
void
CPad::StopPadsShaking()
{
	GetPad(0)->StopShaking(0);
}
void
CPad::StopShaking(int16 pad)
{
	ShakeDur = 0;
	ShakeFreq = 0;
	if (Phase == 99) {
		act_direct[0] = 0;
		act_direct[1] = 0;
		scePadSetActDirect(pad, 0, act_direct);
	}
}
CPad *
CPad::GetPad(int32 pad)
{
	return &Pads[pad];
}
int16
CPad::GetSteeringLeftRight()
{
	static int16 sDrift = 0; // name ours; drives in curves
	int16 value = GetAnalogueLeftRight();
	uint8 factor = CSpecialFX::DrunkLevel;
	if (factor) {
		if (sDrift == 0)
			sDrift = 1;
		if (sDrift > 0) {
			if (value < -32)
				sDrift = -1;
			else
				sDrift += (factor + 1) >> 1;
		} else if (sDrift < 0) {
			if (value > 32)
				sDrift = 1;
			else
				sDrift -= (factor + 1) >> 1;
		}
		sDrift = ClampRef<int16>(sDrift, -96, 96);
	} else
		sDrift = 0;
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0:
	case 1: SteeringLeftRightBuffer[0] = value; return SteeringLeftRightBuffer[DrunkDrivingBufferUsed] + sDrift;
	case 2:
	case 3: {
		SteeringLeftRightBuffer[0] = value;
		CVehicle *vehicle = FindPlayerVehicle();
		if (vehicle &&
			(vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
				vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE && vehicle->GetModelIndex() != MI_198))
			return SteeringLeftRightBuffer[DrunkDrivingBufferUsed] + sDrift;
		if (NewState.LeftShoulder1)
			return 0;
		return SteeringLeftRightBuffer[DrunkDrivingBufferUsed] + sDrift;
	}
	}
	return 0;
}
int16
CPad::GetSteeringUpDown()
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 2:
	case 3: {
		CVehicle *vehicle = FindPlayerVehicle();
		if (vehicle &&
			(vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
				vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE))
			return GetLeftStickY();
		if (NewState.LeftShoulder1)
			return 0;
	}
	case 0:
	case 1: return GetAnalogueUpDown();
	}
	return 0;
}
int16
CPad::GetCarGunUpDown()
{
	if (ArePlayerControlsDisabled())
		return 0;
	if (GetCarGunFired()) {
		switch (Mode) {
		case 0:
		case 1:
		case 2:
		case 3: return GetLeftStickY();
		}
	}
	return 0;
}
// 285580, new, name ours: used by CAutomobile only
int16
CPad::GetTurretUpDown()
{
	if (ArePlayerControlsDisabled())
		return 0;
	CVehicle *vehicle = FindPlayerVehicle();
	if (vehicle && vehicle->GetModelIndex() != MI_251)
		return 0;
	return (GetDPadDown() - GetDPadUp()) / 2;
}
int16
CPad::GetCarGunLeftRight(bool)
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0:
	case 1:
	case 2: return NewState.RightStickX;
	case 3: return (GetDPadRight() - GetDPadLeft()) / 2;
	}
	return 0;
}
int16
CPad::GetPedWalkLeftRight()
{
	if (ArePlayerControlsDisabled())
		return 0;
	if (unk_00 >= 7)
		return 0;
	switch (Mode) {
	case 0:
	case 1:
	case 2:
	case 3: SteeringLeftRightBuffer[0] = GetAnalogueLeftRight(); return SteeringLeftRightBuffer[DrunkDrivingBufferUsed];
	}
	return 0;
}
int16
CPad::GetAnalogueLeftRight()
{
	switch (Mode) {
	case 0:
	case 2: {
		int16 axis = GetLeftStickX();
		int16 dpad = (GetDPadRight() - GetDPadLeft()) / 2;
		if (Abs(axis) > Abs(dpad))
			return axis;
		else
			return dpad;
	}
	case 1:
	case 3: return GetLeftStickX();
	}
	return 0;
}
int16
CPad::GetPedWalkUpDown()
{
	if (ArePlayerControlsDisabled())
		return 0;
	if (unk_00 >= 7)
		return 0;
	switch (Mode) {
	case 0:
	case 1:
	case 2:
	case 3: SteeringUpDownBuffer[0] = GetAnalogueUpDown(); return SteeringUpDownBuffer[DrunkDrivingBufferUsed];
	}
	return 0;
}
int16
CPad::GetAnalogueUpDown()
{
	switch (Mode) {
	case 0:
	case 2: {
		int16 axis = GetLeftStickY();
		int16 dpad = (GetDPadDown() - GetDPadUp()) / 2;
		if (Abs(axis) > Abs(dpad))
			return axis;
		else
			return dpad;
	}
	case 1:
	case 3: return GetLeftStickY();
	}
	return 0;
}
bool
CPad::GetLookLeft()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle &&
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON)
		return false;
	CVehicle *vehicle = FindPlayerVehicle();
	if (vehicle &&
		(vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
			vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE && vehicle->GetModelIndex() != MI_198))
		return !NewState.RightShoulder2 && NewState.LeftShoulder2;
	switch (Mode) {
	case 0:
	case 1:
		if (GetLeftShoulder2JustDown())
			return false;
		if (GetRightShoulder2JustUp())
			return false;
		return NewState.LeftShoulder2 && !NewState.RightShoulder2;
	case 2:
	case 3:
		if (NewState.LeftShoulder1)
			return GetLeftStickX() < -10;
		return false;
	}
	return false;
}
bool
CPad::GetLookRight()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle &&
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON)
		return false;
	CVehicle *vehicle = FindPlayerVehicle();
	if (vehicle &&
		(vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
			vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE && vehicle->GetModelIndex() != MI_198))
		return NewState.RightShoulder2 && !NewState.LeftShoulder2;
	switch (Mode) {
	case 0:
	case 1:
		if (GetRightShoulder2JustDown())
			return false;
		if (GetLeftShoulder2JustUp())
			return false;
		return NewState.RightShoulder2 && !NewState.LeftShoulder2;
	case 2:
	case 3:
		if (NewState.LeftShoulder1)
			return GetLeftStickX() > 10;
		return false;
	}
	return false;
}
bool
CPad::GetLookBehindForCar()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle &&
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON)
		return false;
	switch (Mode) {
	case 0:
	case 1: {
		bool left = NewState.LeftShoulder2 || OldState.LeftShoulder2;
		bool right = NewState.RightShoulder2 || OldState.RightShoulder2;
		return left && right;
	}
	case 2:
	case 3: {
		CVehicle *vehicle = FindPlayerVehicle();
		if (vehicle &&
			(vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
				vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE && vehicle->GetModelIndex() != MI_198)) {
			bool left = NewState.LeftShoulder1 || OldState.LeftShoulder1;
			bool right = NewState.RightShoulder1 || OldState.RightShoulder1;
			return left && right;
		}
		if (NewState.LeftShoulder1 && Abs(GetLeftStickX()) < 30)
			return GetLeftStickY() > 10;
		return false;
	}
	}
	return false;
}
bool
CPad::GetLookBehindForPed()
{
	if (CGame::currArea != 0)
		return false;
	if (ArePlayerControlsDisabled())
		return false;
	return NewState.RightShock != 0;
}
bool
CPad::GetHorn()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0: return NewState.LeftShock != 0;
	case 1: return NewState.LeftShoulder1 != 0;
	case 2: return NewState.RightShoulder1 != 0;
	case 3: return NewState.LeftShock != 0;
	}
	return false;
}
bool
CPad::HornJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0: return NewState.LeftShock && !OldState.LeftShock;
	case 1: return NewState.LeftShoulder1 && !OldState.LeftShoulder1;
	case 2: return NewState.RightShoulder1 && !OldState.RightShoulder1;
	case 3: return NewState.LeftShock && !OldState.LeftShock;
	}
	return false;
}
bool
CPad::GetCarGunFired()
{
	if (ArePlayerControlsDisabled())
		return false;
	return NewState.Circle != 0;
}
bool
CPad::CarGunJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	return NewState.Circle && !OldState.Circle;
}
bool
CPad::CarGunJustUp()
{
	if (ArePlayerControlsDisabled())
		return false;
	return !NewState.Circle && OldState.Circle;
}
int16
CPad::GetHandBrake()
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0:
	case 1: return NewState.RightShoulder1;
	case 2:
	case 3: {
		CVehicle *vehicle = FindPlayerVehicle();
		if (vehicle && vehicle->GetModelIndex() == MI_275)
			return NewState.Cross && NewState.Square;
		return NewState.RightShoulder1;
	}
	}
	return 0;
}
int16
CPad::GetBrake()
{
	if (ArePlayerControlsDisabled())
		return 0;
	return NewState.Square;
}
bool
CPad::JumpJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 2:
	case 3: return NewState.Square && !OldState.Square;
	}
	return false;
}
bool
CPad::GetExitVehicle()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (unk_98 != 0)
		return false;
	if (JustOutOfFrontend != 0)
		return false;
	return NewState.Triangle != 0;
}
bool
CPad::GetExitVehicleForScript()
{
	return NewState.Triangle != 0;
}
bool
CPad::ExitVehicleJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (JustOutOfFrontend != 0)
		return false;
	if (unk_98 != 0)
		return false;
	return NewState.Triangle && !OldState.Triangle;
}
int32
CPad::GetWeapon()
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0:
	case 1:
	case 2:
	case 3: return NewState.Circle;
	}
	return 0;
}
bool
CPad::WeaponJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 2:
	case 3: return NewState.Circle && !OldState.Circle;
	}
	return false;
}
int16
CPad::GetAccelerate()
{
	if (ArePlayerControlsDisabled())
		return 0;
	return NewState.Cross;
}
// 2861f0, new, name ours
bool
CPad::AccelerateJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	return NewState.Cross && !OldState.Cross;
}
bool
CPad::CycleCameraModeUpJustDown()
{
	switch (Mode) {
	case 0:
	case 2:
	case 3: return NewState.Select && !OldState.Select;
	case 1: return DPadUpJustDown();
	}
	return false;
}
bool
CPad::CycleCameraModeDownJustDown()
{
	switch (Mode) {
	case 0:
	case 2:
	case 3: return false;
	case 1: return GetDPadDownJustDown();
	}
	return false;
}
bool
CPad::CycleCameraModeJustDown()
{
	return CycleCameraModeUpJustDown() || CycleCameraModeDownJustDown();
}
bool
CPad::ChangeStationUpJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0: return NewState.LeftShoulder1 && !OldState.LeftShoulder1;
	case 1: return NewState.Select && !OldState.Select;
	case 2: return NewState.LeftShock && !OldState.LeftShock;
	case 3: return NewState.Circle && !OldState.Circle;
	}
	return false;
}
bool
CPad::ChangeStationDownJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 2:
	case 3: return false;
	}
	return false;
}
bool
CPad::CycleWeaponLeftJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 2:
	case 3: return NewState.LeftShoulder2 && !OldState.LeftShoulder2;
	}
	return false;
}
bool
CPad::CycleWeaponRightJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 2:
	case 3: return NewState.RightShoulder2 && !OldState.RightShoulder2;
	}
	return false;
}
bool
CPad::GetTarget()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 2: return NewState.RightShoulder1 != 0;
	case 3: return NewState.LeftShoulder1 != 0;
	}
	return false;
}
bool
CPad::TargetJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 2: return NewState.RightShoulder1 && !OldState.RightShoulder1;
	case 3: return NewState.LeftShoulder1 && !OldState.LeftShoulder1;
	}
	return false;
}
bool
CPad::DuckJustDown()
{
	return false;
}
bool
CPad::GetSprint()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 2:
	case 3:
		if (NewState.Cross && Abs(GetPedWalkLeftRight()) + Abs(GetPedWalkUpDown()) > 64)
			return true;
	}
	return false;
}
bool
CPad::ForceCameraBehindPlayer()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (GetLookBehindForPed() &&
		(FindPlayerPed()->m_nPedState == PED_ATTACK || FindPlayerPed()->m_nPedState == PED_FIGHT))
		return false;
	return NewState.LeftShoulder1 != 0;
}
// 2866a8, new, name ours: CCam::Process_FollowCar_SA
bool
CPad::GetLookDownForCar()
{
	if (ArePlayerControlsDisabled())
		return false;
	CVehicle *vehicle = FindPlayerVehicle();
	if (vehicle &&
		(vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
			vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE))
		return GetDPadDown() != 0;
	switch (Mode) {
	case 0:
	case 1: return false;
	case 2:
	case 3: return NewState.LeftShoulder1 && GetLeftStickX() < 10;
	}
	return false;
}
bool
CPad::SniperZoomIn()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 2:
	case 3: return NewState.Square != 0;
	}
	return false;
}
bool
CPad::SniperZoomOut()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 3: return NewState.Cross != 0;
	case 2: return NewState.Square != 0;
	}
	return false;
}
bool
CPad::ShiftTargetLeftJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (NewState.RightShoulder1 && GetLeftShoulder2JustDown())
		return true;
	return false;
}
bool
CPad::ShiftTargetRightJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (NewState.RightShoulder1 && GetRightShoulder2JustDown())
		return true;
	return false;
}
bool
CPad::ForceCameraBehindPlayerJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1: return NewState.LeftShoulder1 && !OldState.LeftShoulder1;
	case 2: return NewState.Triangle && !OldState.Triangle;
	case 3: return NewState.Circle && !OldState.Circle;
	}
	PC_ONLY(return false;)
}
int16
CPad::SniperModeLookLeftRight()
{
	int16 axis = GetLeftStickX();
	int16 dpad = (GetDPadRight() - GetDPadLeft()) / 2;
	if (TheCamera.PlayerWeaponMode.Mode == 45 || TheCamera.PlayerWeaponMode.Mode == 11) {
		axis = axis * m_fLeftStickMultiplier;
		dpad = dpad * m_fLeftStickMultiplier;
	}
	if (Abs(axis) > Abs(dpad))
		return axis;
	else
		return dpad;
}
int16
CPad::SniperModeLookUpDown()
{
	int16 axis, dpad;
	if (bInvertLook4Pad) {
		axis = -GetLeftStickY();
		dpad = (GetDPadUp() - GetDPadDown()) / 2;
	} else {
		axis = GetLeftStickY();
		dpad = (GetDPadDown() - GetDPadUp()) / 2;
	}
	if (Abs(axis) > Abs(dpad))
		return axis;
	else
		return dpad;
}
int16
CPad::LookAroundLeftRight()
{
	if (ArePlayerControlsDisabled())
		return 0;
	return GetPad(0)->NewState.RightStickX;
}
int16
CPad::LookAroundUpDown()
{
	if (ArePlayerControlsDisabled())
		return 0;
	if (bInvertLook4Pad) {
		int16 y = GetPad(0)->NewState.RightStickY;
		return -y;
	}
	return GetPad(0)->NewState.RightStickY;
}
// 286b78, new, name ours: whether m_nCrossPressTime is a time that lies more than 320 ms back; used by the map of the
// menu
//! @bug out of the menu the brackets behind the name of the function are missing, so its address is taken as the time
bool
CPad::IsCrossHeld()
{
	uint32 time = m_nCrossPressTime;
	if ((cMenu::Instance()->IsActive() ? CTimer::GetTimeInMillisecondsPauseMode() - time > 320
									   : (uint32)&CTimer::GetTimeInMillisecondsNonClipped - time > 320) &&
		m_nCrossPressTime != 0xFFFFFFFF)
		return true;
	return false;
}
bool
CPad::GuiSelect()
{
	if (GetAnaloguePadLeft() || GetDPadLeftJustDown())
		return true;
	return false;
}
bool
CPad::GuiBack()
{
	if (GetAnaloguePadRight() || GetDPadRightJustDown_())
		return true;
	return false;
}
bool
CPad::GuiUp()
{
	if (GetAnaloguePadUp() || DPadUpJustDown())
		return true;
	return false;
}
bool
CPad::GetSkipCutscene()
{
	if (GetAnaloguePadDown() || GetDPadDownJustDown())
		return true;
	return false;
}
bool
CPad::GetCross()
{
	return NewState.Cross != 0;
}
bool
CPad::GetTriangle()
{
	return NewState.Triangle != 0;
}
// 286d28, new, name ours
bool
CPad::GetCrossJustDownForMenu()
{
	if (GetPad(0)->DisablePlayerControls & 0x200)
		return false;
	return NewState.Cross && !OldState.Cross;
}
bool
CPad::GetTriangleJustUp()
{
	if (GetPad(0)->DisablePlayerControls & 0x200)
		return false;
	return !NewState.Triangle && OldState.Triangle;
}
bool
CPad::GetCrossJustDown()
{
	return NewState.Cross && !OldState.Cross;
}
bool
CPad::GetOddJobTrigger()
{
	switch (Mode) {
	case 0:
	case 1:
	case 2: return NewState.RightShock != 0;
	case 3: return NewState.Square != 0;
	}
	return false;
}
bool
CPad::EnterFreeAim()
{
	switch (Mode) {
	case 0:
	case 1:
	case 2:
	case 3: return NewState.LeftShock != 0;
	}
	PC_ONLY(return false;)
}
void
CPad::ResetAverageWeapon()
{
	AverageWeapon = GetWeapon();
	AverageEntries = 1;
}
void
CPad::ResetCheats()
{
	CWeather::ReleaseWeather();
	gbFastTime = false;
	CPopulation::ms_bGivePedsWeapons = false;
	CTimer::ms_fTimeScale = 1.0f;
	CVehicle::bWheelsOnlyCheat = false;
	CVehicle::bAllDodosCheat = false;
	CVehicle::bCheat3 = false;
	CVehicle::bCheat4 = false;
	CVehicle::bCheat5 = false;
	CVehicle::bAllTaxisHaveNitro = false;
	CVehicle::bHoverCheat = false;
	CVehicle::bCheat8 = false;
	CVehicle::bCheat9 = false;
	CVehicle::bCheat10 = false;
	gbBlackCars = false;
	gbPinkCars = false;
	CCarCtrl::bMadDriversCheat = false;
	CTrafficLights::bGreenLightsCheat = false;
	CStats::ShowChaseStatOnScreen = false;
	CPed::unk_3d4e84 = false;
	CPed::bNastyLimbsCheat = false;
	CPed::bFannyMagnetCheat = false;
	CPed::bPedCheat3 = false;
}
bool
CPad::GetAnaloguePadUp()
{
	static int16 oldfStickY = 0;
	int16 leftStickY = GetPad(0)->GetLeftStickY();
	if (leftStickY < -15 && oldfStickY >= -5) {
		oldfStickY = leftStickY;
		return true;
	} else {
		oldfStickY = leftStickY;
		return false;
	}
}
bool
CPad::GetAnaloguePadDown()
{
	static int16 oldfStickY = 0;
	int16 leftStickY = GetPad(0)->GetLeftStickY();
	if (leftStickY > 15 && oldfStickY <= 5) {
		oldfStickY = leftStickY;
		return true;
	} else {
		oldfStickY = leftStickY;
		return false;
	}
}
bool
CPad::GetAnaloguePadLeft()
{
	static int16 oldfStickX = 0;
	int16 leftStickX = GetPad(0)->GetLeftStickX();
	if (leftStickX < -15 && oldfStickX >= -5) {
		oldfStickX = leftStickX;
		return true;
	} else {
		oldfStickX = leftStickX;
		return false;
	}
}
bool
CPad::GetAnaloguePadRight()
{
	static int16 oldfStickX = 0;
	int16 leftStickX = GetPad(0)->GetLeftStickX();
	if (leftStickX > 25 && oldfStickX <= 20) {
		oldfStickX = leftStickX;
		return true;
	} else {
		oldfStickX = leftStickX;
		return false;
	}
}
int32
CPad::GetDPadUp()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickUp;
	return NewState.DPadUp;
}
int32
CPad::GetDPadDown()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickDown;
	return NewState.DPadDown;
}
int32
CPad::GetDPadLeft()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickLeft;
	return NewState.DPadLeft;
}
int32
CPad::GetDPadRight()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickRight;
	return NewState.DPadRight;
}
bool
CPad::DPadUpJustDown()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickUp && !OldState.LeftStickUp;
	return NewState.DPadUp && !OldState.DPadUp;
}
bool
CPad::GetDPadDownJustDown()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickDown && !OldState.LeftStickDown;
	return NewState.DPadDown && !OldState.DPadDown;
}
bool
CPad::GetDPadLeftJustDown()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickLeft && !OldState.LeftStickLeft;
	return NewState.DPadLeft && !OldState.DPadLeft;
}
bool
CPad::GetDPadLeftJustUp()
{
	if (m_bSwapNippleAndDPad)
		return !NewState.LeftStickLeft && OldState.LeftStickLeft;
	return !NewState.DPadLeft && OldState.DPadLeft;
}
bool
CPad::GetDPadRightJustDown_()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickRight && !OldState.LeftStickRight;
	return NewState.DPadRight && !OldState.DPadRight;
}
bool
CPad::GetDPadRightJustUp()
{
	if (m_bSwapNippleAndDPad)
		return !NewState.LeftStickRight && OldState.LeftStickRight;
	return !NewState.DPadRight && OldState.DPadRight;
}
int16
CPad::GetOldLeftStickX()
{
	if (m_bSwapNippleAndDPad)
		return (OldState.DPadRight - OldState.DPadLeft) / 2;
	return OldState.LeftStickX;
}
int16
CPad::GetOldLeftStickY()
{
	if (m_bSwapNippleAndDPad)
		return (OldState.DPadDown - OldState.DPadUp) / 2;
	return OldState.LeftStickY;
}
int16
CPad::GetLeftStickX()
{
	if (m_bSwapNippleAndDPad)
		return (NewState.DPadRight - NewState.DPadLeft) / 2;
	return NewState.LeftStickX;
}
int16
CPad::GetLeftStickY()
{
	if (m_bSwapNippleAndDPad)
		return (NewState.DPadDown - NewState.DPadUp) / 2;
	return NewState.LeftStickY;
}

bool
CPad::GetSwapNippleAndDPad()
{
	return m_bSwapNippleAndDPad;
} // 0x3300D0

// 286e90: the message that no controller, or the wrong one, is in port 1; behind it stays only a dark box
bool gbControllerMessageShown; // 0x487A60, name ours
void
CPad::PrintErrorMessage()
{
	static uint8 bShow = false; // 0x487A7A
	static uint32 nLastTime = 2000; // 0x487A7C
	gbControllerMessageShown = false;
	if (CPad::GetPad(0)->DisablePlayerControls && CPad::GetPad(0)->DisablePlayerControls != 0x20)
		return;
	if (TheCamera.m_WideScreenOn && CPad::GetPad(0)->DisablePlayerControls != 0x20)
		return;
	bool change = false;
	if (bDisplayNoControllerMessage || bObsoleteControllerMessage) {
		nLastTime = CTimer::GetTimeInMillisecondsPauseMode();
		change = true;
	} else if (CTimer::GetTimeInMillisecondsPauseMode() - nLastTime > 2000) {
		nLastTime = CTimer::GetTimeInMillisecondsPauseMode();
		change = true;
	}
	if (change) {
		if (bDisplayNoControllerMessage || bObsoleteControllerMessage)
			bShow = true;
		else
			bShow = false;
	}
	gbControllerMessageShown = bShow != 0;
	if (bShow && !CGame::playingIntro) {
		CSprite2d::DrawRect(CRect(0.0f, 76.0f, 480.0f, 196.0f), CRGBA(50, 50, 50, 210), true);
		CFont::SetScale(0.75f);
		CFont::SetFontStyle(1);
		CFont::Reset();
		CFont::SetJustify(2);
		CFont::SetColour(cColour(255, 255, 200, 200));
		CFont::SetRect(cTextRect(20.0f, 0.0f, 460.0f, 272.0f));
		int32 lines = CFont::GetNumberLines(TheText.Get("NOCONT"), 0, cTextRect(20.0f, 0.0f, 460.0f, 272.0f), true);
		float height = lines * CFont::GetHeight() * 0.5f;
		CFont::PrintString(TheText.Get("NOCONT"), 240, 136.0f - height);
	}
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
bool CPad::bOldDisplayNoControllerMessage;
bool gTopsyTurvyCheat; // 0x3CEF08
bool CPad::bObsoleteControllerMessage; // 0x3D9CD4
bool CPad::bDisplayNoControllerMessage; // 0x3D9CDC

// Data that other files use (values and addresses from the original program)
float gBikeWheelCheat = 1.0f; // 0x487A68, name ours: height and length of the wheels of a bike; nothing sets it
