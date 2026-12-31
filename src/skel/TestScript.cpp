// For tests (from the LCS project, without the commands for its world format and missions): brings the game to a place
// or a situation at a given picture, the same way in pc and pc-ref. VCS_TEST=FILE, one command a line, pictures in
// rising order:
//   N kill, N arrest  (without numbers) wasted and busted as the game does it itself
//   N newgame, N load SLOT  as the items of the menu do it
//   N exit            as when a library ends the program (Xlib does that when the connection is gone)
//   N place X Y Z     the player (with the car) to this point, on the ground below Z; Z = -100: the highest ground
//   N turn ANGLE      heading in degrees
//   N weather W       eWeather of weather.h, at once and for good; -1: let go
//   N clock H M
//   N area A          what the scripts call SET_AREA_VISIBLE (interiors)
//   N fail            the running mission fails, if its script is at the first level just then (FailCurrentMission)
//   N explode T X Y   an explosion of type T, X to the right and Y ahead of the player
//   N health H
//   N wanted L
//   N money M
//   N garages         log: list of the garages
//   N forklift        log: height of the fork, crates near it
//   N god 1           health of the player and his vehicle full at every picture, the police leave him alone (0: off)
//   N language 2      the menu's choice: 0 American, 1 French, 2 German, 3 Italian, 4 Spanish
//   N god 2           and all persons and vehicles of the mission that have no red marker (Lance, the girls, the car to
//   protect) N near M DX DY    beside the nearest person of the mission with model M (0: any) N kill M R        the
//   persons of the mission with model M (0: all that are no friends) within R metres
//                     M = -1 for all of these: only with a red marker
//   N enter M         sits in the nearest vehicle of model M (0: of the mission)
//   N steal M         gets into the nearest vehicle of model M (0: of the mission) as with Triangle: pulls the driver
//   out N blow M R        destroys the vehicles of model M (0: of the mission) within R metres N text WORDS      waits
//   until a message of the game has these words; the pictures of all lines after it count from there, up to the next
//   `text` N pad LENGTH BUTTON[+BUTTON] LX LY RX RY   presses the pad for LENGTH pictures (like a line of VCS_PAD, but
//   also after `text`) N hurt M A        damage A by the player's gun for the nearest vehicle of model M (0: of the
//   mission) N smash R         destroys the objects with a marker on the radar within R metres (valves) N move M X Y Z
//   A    the vehicle of the mission with model M to this point, heading A in degrees (the Domestobot, in which nobody
//   sits) N code V W         enters the four digits of a number lock with the pad: V the first variable of the digits
//   shown, W of the right ones (the script draws them by lot) N block L          for L pictures the player's vehicle is
//   before the first vehicle with a red marker and always a little slower: stops it as a player would N tail D L the
//   player's vehicle follows the first vehicle with a marker for L pictures on the same way, D metres behind it N hover
//   M L        the helicopter of the player follows the vehicle of model M (0: the first object with a marker) for L
//   pictures, with its speed and always lower, until the hook on its rope holds it N speed V         gives the player's
//   vehicle the speed V (m/s) forward N face X Y        turns the player (with the car) to that point N mission M
//   starts mission script M as the command of the scripts does (tmp/missions.py lists them) N auto S          plays the
//   running mission without art: every S pictures one step towards the target on the radar (placed there, enemies
//   killed); cutscenes are skipped; 0: off; auto S 1: from the first mission on N script          runs the commands of
//   the file VCS_SCRIPT in the place of a mission (ScriptTest.cpp) N story S C M     story part S (0 to 2), mission M
//   (1..) of contact C (0 to 11) is the next: the function of the original scripts for this (195293 in MAIN.SCM) sets
//   the state of all missions and puts the player before the contact point N call F K A ..  the function F (address) of
//   MAIN.SCM with K whole numbers (up to 5) N scripts         log: the running scripts, INVALID if one runs twice N
//   contact C       the player on the contact point C, where the scripts start the mission N vehicle M H     vehicle
//   model M, H above the ground in front of the player, and he sits in it N weapon T A      weapon type T with A rounds
//   N var V N         global variable V of the scripts (number as in tmp/scm.py, G4: 4) becomes the whole number N
//   N probe           log: what the collision data has above the line from the camera forward
//   N goal DX DY      like place, to the first target of the script on the radar, DX and DY beside it
//   walk, route, drive .. : Pilot.cpp, with the pad only
//   N varpos V        global variables V, V+1, V+2 become the position of the player
#include "skel.h"
#include "camera.h"
#include "clock.h"
#include "cutscenemgr.h"
#include "explosion.h"
#include "game.h"
#include "3dmarkers.h"
#include "pathfind.h"
#include "garages.h"
#include "filemgr.h"
#include "modelindices.h"
#include "object.h"
#include "ped.h"
#include "pools.h"
#include "radar.h"
#include "script.h"
#include "timer.h"
#include "streaming.h"
#include "vehicle.h"
#include "waterlevel.h"
#include "weather.h"
#include "preferences.h"
#include "heli.h"
#include "newvehicles.h"
#include "plane.h"
#include "world.h"
#include "worldstream.h"
#include "messages.h"
#include "ropes.h"
#include "menu.h"
#include "menuitem.h"
typedef struct _IO_FILE FILE;
extern "C" {
FILE *fopen(const char *, const char *);
char *fgets(char *, int, FILE *);
int fclose(FILE *);
int sscanf(const char *, const char *, ...);
}

static bool gAutoWaits; // auto: until the first mission runs
struct sTest {
	uint32 picture;
	char name[12];
	float a[7];
	char text[48];
};
static sTest gTests[1024];
static int32 gNumTests, gNextTest;
static uint32 gFrom;
static bool gSaw; // `text`: picture at which the words came

void
TestScriptInit()
{
	const char *name = getenv("VCS_TEST");
	FILE *f = name ? fopen(name, "r") : nil;
	if (f == nil)
		return;
	char line[200];
	while (gNumTests < 1024 && fgets(line, sizeof(line), f)) {
		sTest &t = gTests[gNumTests];
		t.a[0] = t.a[1] = t.a[2] = 0.0f;
		if (sscanf(line, "%u %11s %f %f %f %f %f %f %f", &t.picture, t.name, &t.a[0], &t.a[1], &t.a[2], &t.a[3],
				&t.a[4], &t.a[5], &t.a[6]) < 2)
			continue;
		t.text[0] = 0;
		if (strcmp(t.name, "text") == 0)
			sscanf(line, "%*u %*s %47[^\n]", t.text);
		if (strcmp(t.name, "pad") == 0)
			sscanf(line, "%*u %*s %f %47s %f %f %f %f", &t.a[0], t.text, &t.a[1], &t.a[2], &t.a[3], &t.a[4]);
		gNumTests++;
	}
	fclose(f);
}

void PilotTask(const char *name, float x, float y); // Pilot.cpp
static bool
Is(const sTest &t, const char *name)
{
	return strncmp(t.name, name, sizeof(t.name)) == 0;
}

static void
Place(CPlayerPed *player, CVector pos)
{
	CPhysical *e = player->InVehicle() ? (CPhysical *)player->m_pMyVehicle : (CPhysical *)player;
	CStreaming::LoadSceneCollision(pos);
	bool found = true;
	float z = pos.z == -100.0f || pos.z == -99.0f ? CWorld::FindGroundZForCoord(pos.x, pos.y)
												  : CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &found);
	// the target of a script lies on the ground
	if (!found)
		z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 3.0f, &found);
	if (found)
		pos.z = z + 1.0f;
	printf("test: picture %u place %.1f %.1f %.1f%s\n", gNumPictures, pos.x, pos.y, pos.z, found ? "" : " (no ground)");
	e->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	e->Teleport(pos);
	// the scripts keep the place of the player there and renew it only now and then: "You abandoned Louise" (LOU_A4)
	// after a jump of 200 m
	float *at = (float *)&CTheScripts::ScriptSpace[681 * 4];
	at[0] = pos.x;
	at[1] = pos.y;
	at[2] = pos.z;
	int32 side = 0; // those who follow the player come along
	for (int32 i = CPools::GetPedPool()->GetSize() - 1; i >= 0; i--)
		if (CPed *p = CPools::GetPedPool()->GetSlot(i))
			if (p->m_leader == player && !p->InVehicle() && !p->DyingOrDead()) {
				side++;
				p->Teleport(pos + CVector(side & 1 ? 1.5f : -1.5f, -1.5f * (side + 1) / 2, 0.0f));
			}
}

bool BlipPosition(const sRadarTrace &b, CVector &pos); // Program.cpp
static void
Goal(CPlayerPed *player, float dx, float dy)
{
	CVector pos;
	for (int32 i = 0; i < 75; i++)
		if (BlipPosition(CRadar::Instance()->ms_RadarTrace[i], pos)) {
			Place(player, pos + CVector(dx, dy, 1.0f));
			return;
		}
	printf("test: picture %u no target\n", gNumPictures);
}

// What LOAD_AND_LAUNCH_MISSION_INTERNAL does (CommandsVariables.cpp)
static void
Mission(int32 n)
{
	if (CTheScripts::bAlreadyRunningAMissionScript || n >= CTheScripts::NumberOfMissionScripts) {
		printf("test: picture %u mission %d not started, %s\n", gNumPictures, n,
			CTheScripts::bAlreadyRunningAMissionScript ? "another one runs" : "no such mission");
		return;
	}
	int32 size = n + 1 < CTheScripts::NumberOfMissionScripts
		? CTheScripts::MultiScriptArray[n + 1] - CTheScripts::MultiScriptArray[n]
		: 0;
	if (size <= 0)
		size = CTheScripts::LargestMissionScriptSize;
	CTimer::Suspend();
	CFileMgr::Seek(gScriptsFile, CTheScripts::MultiScriptArray[n] + 8, 0);
	CFileMgr::Read(gScriptsFile, (char *)&CTheScripts::ScriptSpace[CTheScripts::MainScriptSize], size);
	CRunningScript *script = CTheScripts::StartNewScript(CTheScripts::MainScriptSize);
	CTimer::Resume();
	script->m_bIsMissionScript = script->m_bMissionFlag = true;
	CTheScripts::bAlreadyRunningAMissionScript = true;
	memset(&CTheScripts::ScriptSpace[CTheScripts::FirstMissionVar * 4 + 8], 0, CTheScripts::NumMissionVars * 4);
	printf("test: picture %u mission %d started\n", gNumPictures, n);
	script->Process();
}

static void
CheckScripts() // no script twice: a contact with two scripts starts the same mission and cutscene twice
{
	if (CPlayerPed *p = FindPlayerPed())
		printf(
			"test: picture %u player state %d objective %d in the air %d landing %d standing %d health %.0f G684 %d G686 %d controls off %x\n",
			gNumPictures, p->GetPedState(), p->m_objective, (int)p->bIsInTheAir, (int)p->bIsLanding,
			(int)p->bIsStanding, p->m_fHealth, *(int32 *)&CTheScripts::ScriptSpace[684 * 4],
			*(int32 *)&CTheScripts::ScriptSpace[686 * 4], CPad::GetPad(0)->DisablePlayerControls);
	printf("test: picture %u scripts", gNumPictures);
	for (CRunningScript *a = CTheScripts::pActiveScripts; a; a = a->next)
		printf(" %.8s@%u", a->m_abScriptName, a->m_nIp);
	printf("\n");
	for (CRunningScript *a = CTheScripts::pActiveScripts; a; a = a->next)
		for (CRunningScript *b = a->next; b; b = b->next)
			if (strncmp(a->m_abScriptName, b->m_abScriptName, 8) == 0)
				printf("test: picture %u INVALID: script %.8s runs twice\n", gNumPictures, a->m_abScriptName);
}

// (then: a second one without values; before both the living contact scripts are ended the way a mission does it, with
// G684 = 1 for 1.5 s: 196758) a function of MAIN.SCM with n whole numbers, as a small script in the place of a mission
static void
CallScript(uint32 address, const float *a, uint32 n, uint32 then = 0)
{
	if (CTheScripts::bAlreadyRunningAMissionScript) {
		printf("test: picture %u call: a mission runs\n", gNumPictures);
		return;
	}
	uint8 *p = &CTheScripts::ScriptSpace[CTheScripts::MainScriptSize];
	if (then) { // G684 = 1, WAIT 1500, G684 = 0
		static const uint8 END_CONTACTS[] = { 0x04, 0x00, 0xCF, 0xAC, 0x07, 0x01, 0x01, 0x00, 0x08, 0xDC, 0x05, 0x04,
			0x00, 0xCF, 0xAC, 0x01 };
		memcpy(p, END_CONTACTS, sizeof(END_CONTACTS));
		p += sizeof(END_CONTACTS);
	}
	*p++ = 0x7B;
	*p++ = 0x03;
	*p++ = n;
	*p++ = 0;
	*p++ = 0;
	*p++ = 6;
	memcpy(p, &address, 4);
	p += 4;
	for (uint32 i = 0; i < n; i++) {
		int32 v = (int32)a[i];
		*p++ = 6;
		memcpy(p, &v, 4);
		p += 4;
	}
	if (then) {
		*p++ = 0x7B;
		*p++ = 0x03;
		*p++ = 0;
		*p++ = 0;
		*p++ = 0;
		*p++ = 6;
		memcpy(p, &then, 4);
		p += 4;
	}
	*p++ = 0x23;
	*p++ = 0;
	CTheScripts::StartNewScript(CTheScripts::MainScriptSize);
	printf("test: picture %u call %u with %u values\n", gNumPictures, address, n);
}

static CVehicle *
CreateVehicle(int32 model) // the classes as in CommandCreateCar
{
	if (CModelInfo::IsBoatModel(model))
		return new CBoat(model, RANDOM_VEHICLE);
	if (CModelInfo::IsBikeModel(model))
		return new CBike(model, RANDOM_VEHICLE);
	if (CModelInfo::IsBicycleModel(model))
		return new CBicycle(model, RANDOM_VEHICLE);
	if (CModelInfo::IsQuadModel(model))
		return new CQuad(model, RANDOM_VEHICLE);
	if (CModelInfo::IsHeliModel(model))
		return new CHeli(model, RANDOM_VEHICLE);
	if (CModelInfo::IsPlaneModel(model))
		return new CAirplane(model, RANDOM_VEHICLE);
	return new CAutomobile(model, RANDOM_VEHICLE);
}

static void
SitIn(CPlayerPed *player, CVehicle *v)
{
	const bool change = player->InVehicle() && player->m_pMyVehicle && player->m_pMyVehicle != v;
	if (change) {
		CVehicle *old = player->m_pMyVehicle;
		old->RemoveDriver();
		old->SetStatus(STATUS_ABANDONED);
	}
	player->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, v); // as WARP_CHAR_INTO_CAR
	player->WarpPedIntoCar(v);
	player->RestorePreviousObjective();
	v->SetStatus(STATUS_PLAYER);
	v->m_nDoorLock = CARLOCK_UNLOCKED;
	if (change)
		TheCamera.RestoreWithJumpCut(); // the camera takes another vehicle only when the player gets in or out
}

// A vehicle in front of the player, as the cheats make it (Pad.cpp), and the player in it
static void
Vehicle(CPlayerPed *player, int32 model, float height)
{
	CStreaming::RequestModel(model, STREAMFLAGS_DEPENDENCY);
	CStreaming::LoadAllRequestedModels(false);
	CBaseModelInfo *info = CModelInfo::GetModelInfo(model);
	if (info == nil || info->GetModelType() != MITYPE_VEHICLE || !CStreaming::HasModelLoaded(model)) {
		printf("test: picture %u model %d is no vehicle or not loaded\n", gNumPictures, model);
		return;
	}
	if (model == MI_AIRTRAIN || info->GetColModel() == nil) {
		printf("test: picture %u model %d left out: %s\n", gNumPictures, model,
			model == MI_AIRTRAIN ? "the game makes it as CPlane only" : "no collision data");
		return;
	}
	CVehicle *v = CreateVehicle(model);
	if (v == nil)
		return;
	CVehicle *old = player->InVehicle() ? player->m_pMyVehicle : nil;
	CVector pos = old ? old->GetPosition() : player->GetPosition() + player->GetForward() * 6.0f;
	float water;
	if (v->IsBoat() && CWaterLevel::GetWaterLevelNoWaves(pos.x, pos.y, pos.z, &water))
		pos.z = water;
	pos.z += height;
	v->SetPosition(pos);
	v->SetStatus(STATUS_ABANDONED);
	v->m_nDoorLock = CARLOCK_UNLOCKED;
	CWorld::Add(v);
	printf("test: picture %u vehicle %d type %d at %.1f %.1f %.1f\n", gNumPictures, model, v->GetVehicleType(), pos.x,
		pos.y, pos.z);
	SitIn(player, v);
	// the camera keeps the old target without a reference (as in the original, where this cannot happen)
	if (old && old->VehicleCreatedBy == RANDOM_VEHICLE) {
		if (TheCamera.pTargetEntity == old)
			TheCamera.pTargetEntity = nil;
		for (int32 i = 0; i < ARRAY_SIZE(TheCamera.Cams); i++)
			if (TheCamera.Cams[i].CamTargetEntity == old)
				TheCamera.Cams[i].CamTargetEntity = nil;
		CWorld::Remove(old);
		delete old;
	}
}

// Plays the running mission without art, so that its script goes on: every gAuto pictures one step towards the first
// target on the radar. Red persons and vehicles are killed or blown up, others visited, vehicles entered.
static int32 gGod;
static uint32 gAuto, gKillAt;
static int32 gKill;
static void
KillTarget(CPlayerPed *player)
{
	CPed *p = CPools::GetPedPool()->GetAt(gKill);
	gKillAt = 0;
	if (p && !p->DyingOrDead()) {
		p->m_fHealth = 1.0f;
		p->m_fArmour = 0.0f;
		p->InflictDamage(player, WEAPONTYPE_M4, 200.0f, PEDPIECE_TORSO, 0);
	}
}

bool
TestSkips()
{
	return gAuto && CCutsceneMgr::Instance()->IsRunning();
} // Pilot.cpp presses the cross then
static bool
Friend(CEntity *e) // has a marker on the radar that is not red, or goes with the player
{
	if (e == nil || !e->IsPed())
		return false;
	CPed *p = (CPed *)e;
	if (p == FindPlayerPed() || p->m_leader == FindPlayerPed())
		return true;
	// Lance (two suits), Phil: often without a marker
	switch (p->GetModelIndex()) {
	case MI_LANSM:
	case MI_LANST:
	case MI_PHIL: return true;
	}
	for (int32 i = 0; i < 75; i++) {
		const sRadarTrace &b = CRadar::Instance()->ms_RadarTrace[i];
		if (b.m_flags.m_bInUse && b.m_eBlipType == BLIP_CHAR && b.m_nColor != 0 &&
			CPools::GetPedPool()->GetAt(b.m_nEntityHandle) == p)
			return true;
	}
	return false;
}

// persons of the mission within 40 m that have the order to kill die too, two at each step (they have no target on the
// radar: "protect ..")
static void
Defend(CPlayerPed *player)
{
	int32 n = 0;
	for (int32 i = CPools::GetPedPool()->GetSize() - 1; i >= 0 && n < 2; i--) {
		CPed *p = CPools::GetPedPool()->GetSlot(i);
		if (p == nil || p == player || p->CharCreatedBy != MISSION_CHAR || p->DyingOrDead() || p->m_leader == player)
			continue;
		if (p->GetObjective() != OBJECTIVE_KILL_CHAR_ON_FOOT && p->GetObjective() != OBJECTIVE_KILL_CHAR_ANY_MEANS)
			continue;
		// Lance and Phil have the same order against their enemies
		if (Friend(p) || (p->m_pedInObjective != player && !Friend(p->m_pedInObjective)))
			continue;
		if ((p->GetPosition() - player->GetPosition()).Magnitude() > 40.0f)
			continue;
		n++;
		printf("test: picture %u kills an attacker, model %d\n", gNumPictures, p->GetModelIndex());
		p->m_fHealth = 1.0f;
		p->m_fArmour = 0.0f;
		p->InflictDamage(player, WEAPONTYPE_M4, 200.0f, PEDPIECE_TORSO, 0);
	}
	// and vehicles of the mission that ram or block another one ("protect Phil"): the driver is shot
	for (int32 i = CPools::GetVehiclePool()->GetSize() - 1; i >= 0 && n < 2; i--) {
		CVehicle *v = CPools::GetVehiclePool()->GetSlot(i);
		if (v == nil || v->VehicleCreatedBy != MISSION_VEHICLE || v->pDriver == nil || v->pDriver == player ||
			v->pDriver->DyingOrDead())
			continue;
		int32 m = v->AutoPilot.GetCarMission();
		if (Friend(v->pDriver))
			continue;
		if (m < MISSION_RAMCAR_FARAWAY || m > MISSION_BLOCKCAR_HANDBRAKESTOP)
			continue;
		if ((v->GetPosition() - player->GetPosition()).Magnitude() > 40.0f)
			continue;
		CPed *p = v->pDriver;
		n++;
		printf(
			"test: picture %u kills the driver of an attacking vehicle, model %d\n", gNumPictures, v->GetModelIndex());
		p->m_fHealth = 1.0f;
		p->m_fArmour = 0.0f;
		p->InflictDamage(player, WEAPONTYPE_M4, 200.0f, PEDPIECE_TORSO, 0);
	}
}

// no target, a garage of the mission nearby that is open ("drive into the garage"): in, get out, go before the door
static bool
IntoGarage(CPlayerPed *player)
{
	static int32 step;
	for (int32 k = 0; k < NUM_GARAGES; k++) {
		CGarage &g = CGarages::aGarages[k];
		if (g.m_eGarageType != GARAGE_MISSION && g.m_eGarageType != GARAGE_MISSION_KEEPCAR &&
			g.m_eGarageType != GARAGE_MISSION_KEEPCAR_REMAINCLOSED)
			continue;
		CVector centre(g.GetGarageCenterX(), g.GetGarageCenterY(), g.m_vecCorner1.z + 1.0f);
		if ((centre - player->GetPosition()).Magnitude() > 30.0f || g.m_eGarageState == GS_FULLYCLOSED)
			continue;
		printf("test: picture %u mission garage %d type %d state %d, step %d\n", gNumPictures, k, g.m_eGarageType,
			g.m_eGarageState, step);
		if (player->InVehicle()) {
			if (++step % 3 == 1)
				Place(player, centre);
			else if (step % 3 == 0)
				PilotTask("leave", 0.0f, 0.0f);
		} else
			Place(player,
				CVector(g.m_fDoor1X + (g.m_fDoor1X - centre.x) * 1.5f, g.m_fDoor1Y + (g.m_fDoor1Y - centre.y) * 1.5f,
					centre.z));
		return true;
	}
	return false;
}

static void
Followers(CPlayerPed *player) // who goes with the player sits down in his car
{
	CVehicle *v = player->m_pMyVehicle;
	for (int32 i = 0; v && i < CPools::GetPedPool()->GetSize() && v->GetNumPassengers() < v->m_nNumMaxPassengers; i++) {
		CPed *p = CPools::GetPedPool()->GetSlot(i);
		if (p == nil || p == player || p->m_leader != player || p->DyingOrDead() || p->InVehicle())
			continue;
		p->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, v);
		p->WarpPedIntoCar(v);
		printf("test: picture %u model %d sits down in the car of the player\n", gNumPictures, p->GetModelIndex());
	}
}

static uint32 gHold;
static bool gFollow;
static void
Auto(CPlayerPed *player)
{
	gFollow = false;
	static int32 times;
	static CVector last;
	static int32 next;
	if (CCutsceneMgr::Instance()->IsRunning() || player->DyingOrDead() || CPad::GetPad(0)->ArePlayerControlsDisabled())
		return;
	if (gAutoWaits && !CTheScripts::bAlreadyRunningAMissionScript)
		return;
	gAutoWaits = false;
	if (gNumPictures < gHold)
		return;
	const sRadarTrace *b = CRadar::Instance()->ms_RadarTrace;
	CVector pos;
	int32 i, n;
	Defend(player);
	// the first target; not 0 0 0 (a target without a place yet), not the own vehicle and who sits in it
	for (n = 0; n < 75; n++) {
		i = (next + n) % 75;
		// 0: the script has switched it off (Lance is with him)
		if (!BlipPosition(b[i], pos) || pos.Magnitude() <= 1.0f || b[i].m_flags.m_eBlipDisplay == 0)
			continue;
		if (player->InVehicle() && b[i].m_eBlipType == BLIP_CAR && b[i].m_nColor != 0 &&
			CPools::GetVehiclePool()->GetAt(b[i].m_nEntityHandle) == player->m_pMyVehicle)
			continue;
		// some scripts take the marker away only in a later part
		if (b[i].m_eBlipType == BLIP_CHAR) {
			CPed *p = CPools::GetPedPool()->GetAt(b[i].m_nEntityHandle);
			if (p && p->DyingOrDead())
				continue;
		}
		if (player->InVehicle() && b[i].m_eBlipType == BLIP_CHAR) {
			CPed *p = CPools::GetPedPool()->GetAt(b[i].m_nEntityHandle);
			if (p && p->InVehicle() && p->m_pMyVehicle == player->m_pMyVehicle)
				continue;
		}
		break;
	}
	static int32 without; // no target: some missions wait until he has got himself a car
	if (n == 75) {
		if (CGame::currArea == AREA_MAIN_MAP && CTheScripts::bAlreadyRunningAMissionScript && IntoGarage(player))
			return;
		if (++without == 5 && !player->InVehicle() && CGame::currArea == AREA_MAIN_MAP &&
			CTheScripts::bAlreadyRunningAMissionScript)
			Vehicle(player, 211, 0.5f);
		return;
	}
	without = 0;
	// persons and vehicles move: the same target as long as its number is the same
	static int32 lastTarget;
	static uint8 lastType;
	const bool moves = b[i].m_eBlipType == BLIP_CAR || b[i].m_eBlipType == BLIP_CHAR;
	if ((pos - last).Magnitude() < 1.0f ||
		(moves && lastTarget == b[i].m_nEntityHandle && lastType == b[i].m_eBlipType))
		times++;
	else
		times = 0;
	last = pos;
	lastTarget = b[i].m_nEntityHandle;
	lastType = b[i].m_eBlipType;
	// another target, if there is one
	if (times >= 6 && !(b[i].m_eBlipType == BLIP_CAR && b[i].m_nColor == 0)) {
		times = 0;
		next = i + 1;
	}
	bool red = b[i].m_nColor == 0;
	// a cylinder in the world that is not the place of the target on the radar ("in front of King Knut's", mission 62)
	if (times == 3 && !red)
		for (int32 k = 0; k < NUM3DMARKERS; k++) {
			C3dMarker &m = C3dMarkers::m_aMarkerArray[k];
			if (!m.m_bIsUsed || m.m_nType < MARKERTYPE_4 || m.m_nType > MARKERTYPE_8 ||
				(m.m_Matrix.GetPosition() - pos).Magnitude() < 1.5f ||
				(m.m_Matrix.GetPosition() - player->GetPosition()).Magnitude() > 80.0f)
				continue;
			printf("test: picture %u marker in the world %d type %d\n", gNumPictures, k, m.m_nType);
			Place(player, m.m_Matrix.GetPosition() + CVector(0.0f, 0.0f, 1.0f));
			return;
		}
	CVehicle *mine = player->InVehicle() ? player->m_pMyVehicle : nil;
	printf("test: picture %u auto target %d type %d colour %u at %.1f %.1f %.1f, time %d\n", gNumPictures, i,
		b[i].m_eBlipType, b[i].m_nColor, pos.x, pos.y, pos.z, times);
	const uint16 *brief = (const uint16 *)CMessages::BriefMessages[0].m_pText;
	// "Follow ~r~Gonzalez's goon": 35 m behind him, not seen and not lost
	if (red && mine && b[i].m_eBlipType == BLIP_CAR && brief && brief[0] == 'F' && brief[1] == 'o' && brief[2] == 'l' &&
		brief[8] == 'r') {
		CVehicle *v = CPools::GetVehiclePool()->GetAt(b[i].m_nEntityHandle);
		gFollow = true;
		times = 0;
		if ((mine->GetPosition() - pos).Magnitude() < 45.0f && (mine->GetPosition() - pos).Magnitude() > 20.0f)
			return;
		Place(player, pos - v->GetForward() * 35.0f);
		mine->SetHeading(atan2f(-v->GetForward().x, v->GetForward().y));
		mine->SetMoveSpeed(v->GetMoveSpeed());
		return;
	}
	if (b[i].m_eBlipType == BLIP_CAR) {
		CVehicle *v = CPools::GetVehiclePool()->GetAt(b[i].m_nEntityHandle);
		// "Destroy the gang car" (mission 53) while sitting in it
		if (v == mine) {
			if (red && times >= 3)
				PilotTask("leave", 0.0f, 0.0f);
			return;
		}
		if (red && !mine && times >= 4 && v->pDriver == nil && (player->GetPosition() - pos).Magnitude() < 8.0f) {
			Place(player, pos + CVector(18.0f, 0.0f, 1.0f));
			v->m_fHealth = 0.0f;
			v->BlowUpCar(player);
			return;
		}
		static int32 near;
		if (times == 0)
			near = 0;
		if (red)
			near++;
		// "stop Marty", "ram Forbes": as if rammed
		if (red && near == 7 && v->m_fHealth > 400.0f) {
			v->m_fHealth = 400.0f;
			printf("test: picture %u damages model %d\n", gNumPictures, v->GetModelIndex());
		}
		if (red && near == 11 && v->m_fHealth > 270.0f) {
			v->m_fHealth = 270.0f;
			printf("test: picture %u damages model %d more\n", gNumPictures, v->GetModelIndex());
		}
		// before that only near it: some are to be stopped or taken, not destroyed
		if (red && near >= 16) {
			near = 12;
			Place(player, pos + CVector(18.0f, 0.0f, 1.0f));
			v->m_fHealth = 0.0f;
			v->BlowUpCar(player);
			return;
		}
		// "recover the second car"
		if (gGod != 2 && !mine && !red && v->pDriver && times >= 2 && !Friend(v->pDriver)) {
			CPed *p = v->pDriver;
			p->m_fHealth = 1.0f;
			p->m_fArmour = 0.0f;
			p->InflictDamage(player, WEAPONTYPE_M4, 200.0f, PEDPIECE_TORSO, 0);
			printf("test: picture %u shoots the driver, model %d\n", gNumPictures, p->GetModelIndex());
			return;
		}
		if (!mine && v->pDriver == nil && times >= 1) {
			SitIn(player, v);
			return;
		}
	} else if (b[i].m_eBlipType == BLIP_CHAR) {
		CPed *p = CPools::GetPedPool()->GetAt(b[i].m_nEntityHandle);
		// not at once: BEACHPL (254140) never ends its loop if a person that it has just made is dead already
		if (red && !p->DyingOrDead()) {
			gKill = b[i].m_nEntityHandle;
			gKillAt = gNumPictures + 25;
			return;
		}
	} else if (b[i].m_eBlipType == BLIP_OBJECT && times == 3 && !mine &&
		CPools::GetObjectPool()->GetAt(b[i].m_nEntityHandle)) {
		CPools::GetObjectPool()->GetAt(b[i].m_nEntityHandle)->ObjectDamage(2000.0f, nil);
		return;
	} else if (b[i].m_eBlipType == BLIP_OBJECT && times == 5 && !mine) {
		Place(player, pos + CVector(18.0f, 0.0f, 1.0f));
		CExplosion::AddExplosion(nil, player, EXPLOSION_GRENADE, pos, 0, 1, true, false);
		return;
	}
	if (mine && !moves)
		// the marker of a Pay 'n' Spray lies in the wall behind it (-876.2 -105.5): into the middle of the garage
		for (int32 k = 0; k < NUM_GARAGES; k++) {
			CGarage &g = CGarages::aGarages[k];
			// first before the door (a mission has its own marker there), then inside
			if (g.m_eGarageType == GARAGE_RESPRAY &&
				(CVector(g.GetGarageCenterX(), g.GetGarageCenterY(), pos.z) - pos).Magnitude() < 15.0f) {
				float x = g.GetGarageCenterX(), y = g.GetGarageCenterY();
				if (times % 2 == 0) {
					x = g.m_fDoor1X + (g.m_fDoor1X - x) * 0.4f;
					y = g.m_fDoor1Y + (g.m_fDoor1Y - y) * 0.4f;
				}
				Place(player, CVector(x, y, g.m_vecCorner1.z + 1.0f));
				return;
			}
		}
	// in the air: over the target (rope and hook of the air ambulance), at every third time on the ground; rings high
	// above the ground at their own height
	if (mine && (mine->IsHeli() || mine->IsPlane())) {
		Place(player, pos);
		CVector on = mine->GetPosition();
		if (pos.z > on.z + 4.0f)
			mine->Teleport(pos);
		else if (mine->IsHeli() && times % 3 != 2)
			mine->Teleport(on + CVector(0.0f, 0.0f, times % 3 == 0 ? 9.0f : 5.0f));
		if (mine->IsPlane())
			mine->SetMoveSpeed(mine->GetForward() * 0.6f);
		return;
	}
	// "stay close to Phil": behind him, three times as often
	if (mine && !red && b[i].m_eBlipType == BLIP_CAR &&
		CPools::GetVehiclePool()->GetAt(b[i].m_nEntityHandle)->GetMoveSpeed().Magnitude() > 0.1f) {
		CVehicle *v = CPools::GetVehiclePool()->GetAt(b[i].m_nEntityHandle);
		gFollow = true;
		times = 0;
		Place(player, pos - v->GetForward() * 9.0f);
		mine->SetHeading(atan2f(-v->GetForward().x, v->GetForward().y));
		mine->SetMoveSpeed(v->GetMoveSpeed());
		return;
	}
	CVehicle *other = b[i].m_eBlipType == BLIP_CAR ? CPools::GetVehiclePool()->GetAt(b[i].m_nEntityHandle) : nil;
	if (moves && !red && mine && times == 5) { // "get away from Lance", "lose him": to a road 170 m away
		int32 node = gpThePaths->FindNodeClosestToCoors(pos + CVector(0.0f, -170.0f, 0.0f), 0, 999999.9f);
		if (node >= 0) {
			Place(player, gpThePaths->m_pathNodes[node].GetPosition() + CVector(0.0f, 0.0f, 1.0f));
			return;
		}
	}
	if (times % 3 == 2 && mine && !(red && moves) && !(other && other->pDriver)) {
		PilotTask("leave", 0.0f, 0.0f);
		return;
	}
	// some want him to come by car, with those who are with him ("stakeout")
	if (times == 4 && !mine && !moves && b[i].m_eBlipType != BLIP_OBJECT && CGame::currArea == AREA_MAIN_MAP) {
		Vehicle(player, 211, 0.5f);
		Followers(player);
		Place(player, pos + CVector(0.0f, 0.0f, 1.0f));
		gHold = gNumPictures + 260;
		return;
	}
	if (times % 3 == 1 && !mine && b[i].m_eBlipType != BLIP_CAR) {
		PilotTask("walkgoal", 0.0f, 0.0f);
		return;
	}
	Place(player,
		pos +
			(b[i].m_eBlipType == BLIP_CAR || b[i].m_eBlipType == BLIP_CHAR ? CVector(2.5f, 0.0f, 1.0f)
																		   : CVector(0.0f, 0.0f, 1.0f)));
}

void
TestSees(const char *text) // Program.cpp: every message of the game
{
	int32 i = gNextTest; // while the game loads the commands wait: those that were due before this message do not count
	while (i < gNumTests && strcmp(gTests[i].name, "text") != 0 && gTests[i].picture + gFrom <= gNumPictures)
		i++;
	if (i < gNumTests && strcmp(gTests[i].name, "text") == 0 && strstr(text, gTests[i].text))
		gSaw = true;
}

static uint32 gPadUntil;
static sPadState gPadHeld;
void
TestPad(sPadState *s) // Pilot.cpp
{
	if (gNumPictures >= gPadUntil)
		return;
	s->buttons |= gPadHeld.buttons;
	if (gPadHeld.leftX != 128)
		s->leftX = gPadHeld.leftX;
	if (gPadHeld.leftY != 128)
		s->leftY = gPadHeld.leftY;
	if (gPadHeld.rightX != 128)
		s->rightX = gPadHeld.rightX;
	if (gPadHeld.rightY != 128)
		s->rightY = gPadHeld.rightY;
}
static void
HoldPad(const sTest &t)
{
	static const char *names[] = { "L2", "R2", "L1", "R1", "TRIANGLE", "CIRCLE", "CROSS", "SQUARE", "SELECT", "L3",
		"R3", "START", "UP", "RIGHT", "DOWN", "LEFT" };
	gPadUntil = gNumPictures + (uint32)t.a[0];
	gPadHeld.buttons = 0;
	for (const char *k = t.text; *k;) {
		int32 n = 0;
		while (k[n] && k[n] != '+')
			n++;
		for (int32 i = 0; i < ARRAY_SIZE(names); i++)
			if ((int32)strlen(names[i]) == n && strncmp(names[i], k, n) == 0)
				gPadHeld.buttons |= 1 << i;
		k += n;
		if (*k)
			k++;
	}
	const bool stick = t.a[1] != 0.0f || t.a[2] != 0.0f, right = t.a[3] != 0.0f || t.a[4] != 0.0f;
	gPadHeld.leftX = stick ? (uint8)t.a[1] : 128;
	gPadHeld.leftY = stick ? (uint8)t.a[2] : 128;
	gPadHeld.rightX = right ? (uint8)t.a[3] : 128;
	gPadHeld.rightY = right ? (uint8)t.a[4] : 128;
}

static int32 gCodeGiven, gCodeWanted, gCodeDigit = -1;
static void
Code() // reads the variables, but changes them only with the pad
{
	static uint32 next;
	if (gNumPictures < next)
		return;
	next = gNumPictures + 12;
	const int32 *space = (const int32 *)CTheScripts::ScriptSpace;
	sTest t;
	memset(&t, 0, sizeof(t));
	t.a[0] = 3.0f;
	if (gCodeDigit == 4) {
		strcpy(t.text, "CROSS");
		gCodeDigit = -1;
	} else if (space[gCodeGiven + gCodeDigit] != space[gCodeWanted + gCodeDigit])
		strcpy(t.text, "UP");
	else {
		strcpy(t.text, "RIGHT");
		gCodeDigit++;
	}
	if (gCodeDigit == -1)
		printf("test: picture %u code entered\n", gNumPictures);
	HoldPad(t);
}

static bool
Red(CEntity *e) // has a red marker on the radar
{
	for (int32 i = 0; i < 75; i++) {
		const sRadarTrace &b = CRadar::Instance()->ms_RadarTrace[i];
		if (!b.m_flags.m_bInUse || b.m_nColor != 0)
			continue;
		if (b.m_eBlipType == BLIP_CHAR && (CEntity *)CPools::GetPedPool()->GetAt(b.m_nEntityHandle) == e)
			return true;
		if (b.m_eBlipType == BLIP_CAR && (CEntity *)CPools::GetVehiclePool()->GetAt(b.m_nEntityHandle) == e)
			return true;
	}
	return false;
}

static void
Protect()
{
	if (CPlayerPed *player = FindPlayerPed())
		if (player->InVehicle() && player->m_pMyVehicle) {
			CVehicle *v = player->m_pMyVehicle;
			v->bBulletProof = v->bFireProof = v->bExplosionProof = v->bCollisionProof = v->bMeleeProof = true;
		}
	if (CPlayerPed *player = FindPlayerPed())
		player->bBulletProof = player->bFireProof = player->bExplosionProof = player->bCollisionProof =
			player->bMeleeProof = true;
	for (int32 i = CPools::GetPedPool()->GetSize() - 1; i >= 0; i--) {
		CPed *p = CPools::GetPedPool()->GetSlot(i);
		if (p && p->CharCreatedBy == MISSION_CHAR && !p->DyingOrDead() && p->m_fHealth < 100.0f && !Red(p))
			p->m_fHealth = 100.0f;
	}
	for (int32 i = CPools::GetVehiclePool()->GetSize() - 1; i >= 0; i--) {
		CVehicle *v = CPools::GetVehiclePool()->GetSlot(i);
		if (v && v->VehicleCreatedBy == MISSION_VEHICLE && v->GetStatus() != STATUS_WRECKED && v->m_fHealth < 1000.0f &&
			!Red(v))
			v->m_fHealth = 1000.0f;
	}
}

static void
KillPed(CPed *p)
{
	printf("test: picture %u kills model %d at %.1f %.1f %.1f\n", gNumPictures, p->GetModelIndex(), p->GetPosition().x,
		p->GetPosition().y, p->GetPosition().z);
	p->m_fHealth = 1.0f;
	p->m_fArmour = 0.0f;
	p->InflictDamage(FindPlayerPed(), WEAPONTYPE_M4, 200.0f, PEDPIECE_TORSO, 0);
}
static int32 gHoverModel, gHoverFor, gHoverLeft;
static void
Hover(CPlayerPed *player)
{
	CPhysical *e = nil;
	CVehicle *mine = player->InVehicle() ? player->m_pMyVehicle : nil;
	if (gHoverModel == 0) {
		for (int32 i = 0; i < 75 && e == nil; i++) {
			sRadarTrace &b = CRadar::Instance()->ms_RadarTrace[i];
			if (b.m_flags.m_bInUse && b.m_eBlipType == BLIP_OBJECT)
				e = CPools::GetObjectPool()->GetAt(b.m_nEntityHandle);
		}
	} else
		for (int32 i = CPools::GetVehiclePool()->GetSize() - 1; i >= 0; i--) {
			CVehicle *v = CPools::GetVehiclePool()->GetSlot(i);
			if (v && v != mine && v->GetModelIndex() == gHoverModel && v->VehicleCreatedBy == MISSION_VEHICLE)
				e = v;
		}
	gHoverLeft--;
	if (mine == nil || e == nil) {
		printf("test: picture %u hover: %s\n", gNumPictures, mine ? "nothing to follow" : "no helicopter");
		gHoverLeft = 0;
		return;
	}
	float f = (float)gHoverLeft / gHoverFor;
	CVector top = *e * CVector(0.0f, 0.0f, e->GetColModel()->boundingBox.max.z);
	CVector to = top + CVector(0.0f, 0.0f, 4.0f + 10.0f * f), d = to - mine->GetPosition();
	if (d.Magnitude() > 30.0f) {
		mine->Teleport(to + CVector(0.0f, 0.0f, 6.0f));
		mine->SetMoveSpeed(e->GetMoveSpeed());
		return;
	}
	// the hook itself, not the helicopter, has to get to the thing: it hangs behind when the thing moves
	for (int32 i = 0; i < NUMROPES; i++)
		if (CRopes::aRopes[i].m_bActive && CRopes::aRopes[i].m_pOwner == mine && CRopes::aRopes[i].m_type > ROPE_SWAT) {
			CRope &r = CRopes::aRopes[i];
			if (r.m_pAttached) {
				if (r.m_pAttached == e) {
					printf("test: picture %u hover: the hook holds model %d\n", gNumPictures, e->GetModelIndex());
					gHoverLeft = 0;
					return;
				}
			} else { // its mean place, because it swings
				static CVector hang;
				CVector now = mine->GetPosition() - r.m_pos[31];
				if (gHoverLeft == gHoverFor - 1)
					hang = now;
				hang += (now - hang) * 0.03f;
				d = top + CVector(0.0f, 0.0f, 8.0f * f - 0.5f) + hang - mine->GetPosition();
			}
		}
	if (gHoverLeft % 50 == 0)
		printf("test: picture %u hover: still %.1f %.1f %.1f from it, %.1f above, speed %.2f\n", gNumPictures, d.x, d.y,
			d.z, mine->GetPosition().z - top.z, e->GetMoveSpeed().Magnitude());
	mine->SetMoveSpeed(e->GetMoveSpeed() + d * 0.1f);
	mine->SetTurnSpeed(0.0f, 0.0f, 0.0f);
}
static float gTailDistance;
static int32 gTailLeft, gNumTrail;
static CVector gTrail[8000];
static void
Tail(CPlayerPed *player)
{
	CVehicle *mine = player->InVehicle() ? player->m_pMyVehicle : nil, *other = nil;
	for (int32 i = 0; i < 75 && (other == nil || !Red(other)); i++) {
		sRadarTrace &b = CRadar::Instance()->ms_RadarTrace[i];
		if (!b.m_flags.m_bInUse || b.m_eBlipType != BLIP_CAR)
			continue;
		CVehicle *v = CPools::GetVehiclePool()->GetAt(b.m_nEntityHandle);
		if (v && v != mine && (other == nil || Red(v)))
			other = v;
	}
	gTailLeft--;
	static int32 lost;
	if (mine && other)
		lost = 0;
	else if (++lost < 200)
		return; // the marker changes to the friend for a moment
	if (mine == nil || other == nil) {
		printf("test: picture %u tail: %s\n", gNumPictures, mine ? "nothing to follow" : "no vehicle");
		gTailLeft = lost = 0;
		return;
	}
	if (gNumTrail < 8000 && (gNumTrail == 0 || (other->GetPosition() - gTrail[gNumTrail - 1]).Magnitude() > 1.0f))
		gTrail[gNumTrail++] = other->GetPosition();
	int32 i = gNumTrail - 1;
	float back = 0.0f;
	while (i > 0 && back < gTailDistance) {
		back += (gTrail[i] - gTrail[i - 1]).Magnitude();
		i--;
	}
	if (back < gTailDistance)
		return; // he is not away far enough yet
	CVector to = gTrail[i], on = gTrail[i + 1] - to, d = to - mine->GetPosition();
	if (d.Magnitude() > 12.0f) {
		mine->Teleport(to + CVector(0.0f, 0.0f, 0.5f));
		d = CVector(0.0f, 0.0f, 0.0f);
	}
	mine->SetHeading(atan2f(-on.x, on.y));
	mine->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	mine->SetMoveSpeed(CVector(d.x * 0.1f, d.y * 0.1f, mine->GetMoveSpeed().z));
}
static int32 gBlockLeft;
static void
Block(CPlayerPed *player)
{
	CVehicle *mine = player->InVehicle() ? player->m_pMyVehicle : nil, *other = nil;
	for (int32 i = 0; i < 75 && other == nil; i++) {
		sRadarTrace &b = CRadar::Instance()->ms_RadarTrace[i];
		if (b.m_flags.m_bInUse && b.m_eBlipType == BLIP_CAR && b.m_nColor == 0)
			other = CPools::GetVehiclePool()->GetAt(b.m_nEntityHandle);
	}
	if (mine == nil || other == nil) {
		printf("test: picture %u block: %s\n", gNumPictures, mine ? "nothing to stop" : "no vehicle");
		gBlockLeft = 0;
		return;
	}
	CVector front = other->GetPosition() + other->GetForward() * 9.0f;
	if ((front - mine->GetPosition()).Magnitude() > 6.0f)
		mine->Teleport(front + CVector(0.0f, 0.0f, 0.5f));
	mine->SetHeading(atan2f(-other->GetForward().x, other->GetForward().y));
	mine->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	CVector v = other->GetMoveSpeed() * 0.85f;
	mine->SetMoveSpeed(CVector(v.x, v.y, mine->GetMoveSpeed().z));
	if (gBlockLeft-- % 50 == 0)
		printf("test: picture %u block: model %d has %.1f m/s, health %.0f\n", gNumPictures, other->GetModelIndex(),
			other->GetMoveSpeed().Magnitude() * 50.0f, other->m_fHealth);
}
void ScriptTestStart();
void ScriptTestPicture(); // ScriptTest.cpp
static void
ListVehicles()
{
	for (int32 i = 0; i < CModelInfo::ms_numModelInfos; i++) {
		CBaseModelInfo *info = CModelInfo::GetModelInfo(i);
		if (info && info->GetModelType() == MITYPE_VEHICLE)
			printf("test: vehicle model %d %s type %d class %d\n", i, ((CVehicleModelInfo *)info)->m_gameName,
				((CVehicleModelInfo *)info)->m_vehicleType, ((CVehicleModelInfo *)info)->m_vehicleClass);
	}
}

static void
ListCollision(const char *name, CColModel *c)
{
	for (int32 i = 0; i < c->numSpheres; i++)
		printf("test: %s sphere %d at %.2f %.2f %.2f radius %.2f\n", name, i, c->spheres[i].center.x,
			c->spheres[i].center.y, c->spheres[i].center.z, c->spheres[i].radius);
	for (int32 i = 0; i < c->numBoxes; i++)
		printf("test: %s box %d %.2f %.2f %.2f to %.2f %.2f %.2f\n", name, i, c->boxes[i].min.x, c->boxes[i].min.y,
			c->boxes[i].min.z, c->boxes[i].max.x, c->boxes[i].max.y, c->boxes[i].max.z);
	printf("test: %s %d triangles, bounds %.2f %.2f %.2f to %.2f %.2f %.2f\n", name, c->numTriangles,
		c->boundingBox.min.x, c->boundingBox.min.y, c->boundingBox.min.z, c->boundingBox.max.x, c->boundingBox.max.y,
		c->boundingBox.max.z);
}

static void
Run(const sTest &t)
{
	CPlayerPed *player = FindPlayerPed();
	if (Is(t, "weather")) {
		if (t.a[0] < 0.0f)
			CWeather::ReleaseWeather();
		else
			CWeather::ForceWeatherNow((int16)t.a[0]);
	} else if (Is(t, "clock"))
		CClock::SetGameClock((uint8)t.a[0], (uint8)t.a[1]);
	else if (Is(t, "area")) {
		CGame::currArea = (int32)t.a[0];
		CStreaming::RemoveBuildingsNotInArea(CGame::currArea);
	} else if (Is(t, "fail"))
		CTheScripts::FailCurrentMission = 2; // counted down once before the scripts run
	else if (Is(t, "var"))
		*(int32 *)&CTheScripts::ScriptSpace[(int32)t.a[0] * 4] = (int32)t.a[1];
	else if (Is(t, "walk") || Is(t, "route") || Is(t, "drive") || Is(t, "walkgoal") || Is(t, "routegoal") ||
		Is(t, "drivegoal") || Is(t, "car") || Is(t, "hunt") || Is(t, "cargoal") || Is(t, "steer") || Is(t, "leave") ||
		Is(t, "attack") || Is(t, "shoot") || Is(t, "wait"))
		PilotTask(t.name, t.a[0], t.a[1]);
	else if (player == nil)
		printf("test: no player for %s\n", t.name);
	else if (Is(t, "varpos"))
		*(CVector *)&CTheScripts::ScriptSpace[(int32)t.a[0] * 4] = player->GetPosition();
	else if (Is(t, "probe")) { // what is above the line from the camera forward
		CVector cam = TheCamera.GetPosition(), front = TheCamera.GetForward();
		front.z = 0.0f;
		front.Normalise();
		for (int32 i = 0; i <= 24; i++) {
			CVector p = cam + front * (i * 0.25f);
			CColPoint point;
			CEntity *e = nil;
			if (CWorld::ProcessVerticalLine(p, p.z + 15.0f, point, e, true, false, false, true, false, false, nil))
				printf(
					"test: probe %.2f ahead: %.2f above the camera, model %d key %08x at %.1f %.1f %.1f surface %d\n",
					i * 0.25f, point.point.z - p.z, e->GetModelIndex(),
					CModelInfo::GetModelInfo(e->GetModelIndex())->m_nameKey, e->GetPosition().x, e->GetPosition().y,
					e->GetPosition().z, point.surfaceB);
			else
				printf("test: probe %.2f ahead: nothing\n", i * 0.25f);
		}
	} else if (Is(t, "goal"))
		Goal(player, t.a[0], t.a[1]);
	else if (Is(t, "place"))
		Place(player, CVector(t.a[0], t.a[1], t.a[2]));
	else if (Is(t, "story"))
		CallScript(195293, t.a, 3, 41928); // 41928 makes the contact points, as after a mission
	else if (Is(t, "call"))
		CallScript((uint32)t.a[0], &t.a[2], (uint32)t.a[1]);
	else if (Is(t, "scripts"))
		CheckScripts();
	else if (Is(t, "boss")) {
		// to the nearest person with a blip (the one who gives the empire mission), `boss DX DY` beside them
		int32 best = -1;
		float bestDistance = 0.0f;
		CVector pos, bestPos;
		for (int32 i = 0; i < 75; i++) {
			const sRadarTrace &trace = CRadar::Instance()->ms_RadarTrace[i];
			if (trace.m_eBlipType != BLIP_CHAR || !BlipPosition(trace, pos))
				continue;
			float distance = (pos - player->GetPosition()).Magnitude();
			if (best < 0 || distance < bestDistance) {
				best = i;
				bestDistance = distance;
				bestPos = pos;
			}
		}
		if (best >= 0)
			Place(player, bestPos + CVector(t.a[0], t.a[1], 0.0f));
		else
			printf("test: picture %u no person with a blip\n", gNumPictures);
	} else if (Is(t, "ground")) {
		// `ground X Y Z`: every surface below that point and what it belongs to; and on what the player stands
		CVector from(t.a[0], t.a[1], t.a[2]);
		CColPoint point;
		CEntity *e;
		for (int32 i = 0;
			i < 8 && CWorld::ProcessVerticalLine(from, -20.0f, point, e, true, true, false, true, false, false, nil);
			i++) {
			CColModel *c = CModelInfo::GetColModel(e->GetModelIndex());
			CVector at = e->GetPosition();
			printf(
				"test: picture %u ground %.2f of type %d model %d at %.1f %.1f %.1f level %d area %d uses collision %d, collision: %d triangles %d boxes slot %d, box %.1f %.1f %.1f to %.1f %.1f %.1f\n",
				gNumPictures, point.GetPoint().z, (int)e->m_type, (int)e->GetModelIndex(), at.x, at.y, at.z,
				(int)e->m_level, (int)e->m_area, (int)e->bUsesCollision, c->numTriangles, c->numBoxes, c->level,
				c->boundingBox.min.x, c->boundingBox.min.y, c->boundingBox.min.z, c->boundingBox.max.x,
				c->boundingBox.max.y, c->boundingBox.max.z);
			from.z = point.GetPoint().z - 0.02f;
		}
		CPhysical *on = player->m_pCurrentPhysSurface;
		printf("test: picture %u player %.2f %.2f %.2f standing %d on %d\n", gNumPictures, player->GetPosition().x,
			player->GetPosition().y, player->GetPosition().z, (int)player->bIsStanding,
			on ? (int)on->GetModelIndex() : -1);
	} else if (Is(t, "contacts")) {
		// `contacts`: what the player's vehicle touches, in its own coordinates (x right, y forward): buildings and
		// objects
		CVehicle *v = FindPlayerVehicle();
		static CColPoint points[128], wheels[4];
		float ratios[4];
		if (v)
			for (int32 kind = 0; kind < 2; kind++)
				for (int32 i = (kind ? CPools::GetObjectPool()->GetSize() : CPools::GetBuildingPool()->GetSize()) - 1;
					i >= 0; i--) {
					CEntity *e = kind ? (CEntity *)CPools::GetObjectPool()->GetSlot(i)
									  : (CEntity *)CPools::GetBuildingPool()->GetSlot(i);
					if (e == nil || !e->bUsesCollision || (e->GetPosition() - v->GetPosition()).Magnitude() > 250.0f)
						continue;
					CColModel *c = CModelInfo::GetColModel(e->GetModelIndex());
					if (c == nil)
						continue;
					for (int32 k = 0; k < 4; k++)
						ratios[k] = 1.0f;
					int32 n = CCollision::ProcessColModels(v->GetMatrix(), *CModelInfo::GetColModel(v->GetModelIndex()),
						e->GetMatrix(), *c, points, wheels, ratios);
					for (int32 k = 0; k < n; k++) {
						CVector d = points[k].GetPoint() - v->GetPosition(), m = points[k].GetNormal();
						printf(
							"test: picture %u contact with model %d kind %d: right %.2f forward %.2f up %.2f normal %.2f %.2f %.2f depth %.3f sphere %d surface %d\n",
							gNumPictures, e->GetModelIndex(), kind, DotProduct(d, v->GetRight()),
							DotProduct(d, v->GetForward()), DotProduct(d, v->GetUp()), DotProduct(m, v->GetRight()),
							DotProduct(m, v->GetForward()), DotProduct(m, v->GetUp()), points[k].GetDepth(),
							points[k].surfaceA.piece, points[k].surfaceB.type);
					}
				}
		CColModel *c = v ? CModelInfo::GetColModel(v->GetModelIndex()) : nil;
		if (c)
			for (int32 i = 0; i < c->numSpheres; i++)
				printf("test: picture %u sphere %d at %.2f %.2f %.2f radius %.2f\n", gNumPictures, i,
					c->spheres[i].center.x, c->spheres[i].center.y, c->spheres[i].center.z, c->spheres[i].radius);
	} else if (Is(t, "arrow")) { // `arrow 1`: onto the nearest arrow of a door (marker 7); `arrow 0`: only where it is
		int32 best = -1;
		float bestDistance = 0.0f;
		for (int32 i = 0; i < MAX_NUM_SCRIPT_SPHERES; i++) {
			const script_sphere_struct &m = CTheScripts::ScriptSphereArray[i];
			if (!m.m_bInUse || (m.m_nType != 7 && t.a[0] != 2.0f))
				continue; // `arrow 2`: any marker
			float distance = (m.m_vecCenter - player->GetPosition()).Magnitude();
			printf("test: picture %u arrow %d at %.1f %.1f %.1f, %.1f m\n", gNumPictures, i, m.m_vecCenter.x,
				m.m_vecCenter.y, m.m_vecCenter.z, distance);
			if (best < 0 || distance < bestDistance) {
				best = i;
				bestDistance = distance;
			}
		}
		if (t.a[0] != 0.0f && best >= 0)
			Place(player, CTheScripts::ScriptSphereArray[best].m_vecCenter + CVector(0.0f, 0.0f, 1.0f));
	} else if (Is(t, "print"))
		for (int32 i = (int32)t.a[0]; i <= Max((int32)t.a[0], (int32)t.a[1]); i++)
			printf("test: picture %u G%d = %d (%g)\n", gNumPictures, i, *(int32 *)&CTheScripts::ScriptSpace[i * 4],
				*(float *)&CTheScripts::ScriptSpace[i * 4]);
	else if (Is(t, "cars")) {
		// the vehicles of the mission; `behind MODEL METRES`: the player's vehicle behind that one, facing it
		for (int32 i = CPools::GetVehiclePool()->GetSize() - 1; i >= 0; i--) {
			CVehicle *v = CPools::GetVehiclePool()->GetSlot(i);
			if (v && v->VehicleCreatedBy == MISSION_VEHICLE)
				printf(
					"test: picture %u vehicle %d model %d at %.2f %.2f %.2f forward %.2f %.2f %.2f health %.0f driver %d mission %d\n",
					gNumPictures, i, v->GetModelIndex(), v->GetPosition().x, v->GetPosition().y, v->GetPosition().z,
					v->GetForward().x, v->GetForward().y, v->GetForward().z, v->m_fHealth,
					v->pDriver ? v->pDriver->GetModelIndex() : -1, v->AutoPilot.GetCarMission());
		}
	} else if (Is(t, "crate")) { // the forklift with its fork at the first crate that stands on the ground (PHI_A2)
		for (int32 i = 0; i < CPools::GetObjectPool()->GetSize(); i++) {
			CObject *o = CPools::GetObjectPool()->GetSlot(i);
			CVehicle *v = FindPlayerVehicle();
			if (v == nil || o == nil || o->GetModelIndex() != gpModelIndices->MI_FORKLIFT_CRATE ||
				(o->GetPosition() - v->GetPosition()).Magnitude() > 60.0f || Abs(o->GetPosition().z - 10.7f) > 0.3f)
				continue;
			v->SetHeading(t.a[0] * 3.14159265f / 180.0f);
			Place(player, o->GetPosition() - v->GetForward() * 2.0f + CVector(0.0f, 0.0f, 1.0f));
			v->SetHeading(t.a[0] * 3.14159265f / 180.0f); // Teleport turns it to the north
			printf("test: picture %u fork at crate %d\n", gNumPictures, i);
			break;
		}
	} else if (Is(t, "behind")) {
		for (int32 i = CPools::GetVehiclePool()->GetSize() - 1; i >= 0; i--) {
			CVehicle *v = CPools::GetVehiclePool()->GetSlot(i);
			if (v == nil || v->VehicleCreatedBy != MISSION_VEHICLE || v->GetModelIndex() != (int32)t.a[0] ||
				v == player->m_pMyVehicle)
				continue;
			Place(player, v->GetPosition() - v->GetForward() * t.a[1]);
			if (player->InVehicle())
				player->m_pMyVehicle->SetHeading(atan2f(-v->GetForward().x, v->GetForward().y));
			break;
		}
	} else if (Is(t, "persons")) { // the persons of the mission and where they are
		for (int32 i = CPools::GetPedPool()->GetSize() - 1; i >= 0; i--) {
			CPed *p = CPools::GetPedPool()->GetSlot(i);
			if (p == nil || p == player || p->CharCreatedBy != MISSION_CHAR)
				continue;
			CVector d = p->GetPosition() - player->GetPosition();
			printf(
				"test: picture %u person %d model %d at %.1f %.1f %.1f, %.1f m, direction %.1f, state %d objective %d health %.0f%s\n",
				gNumPictures, i, p->GetModelIndex(), p->GetPosition().x, p->GetPosition().y, p->GetPosition().z,
				d.Magnitude(), atan2f(-d.x, d.y) * 57.29578f, p->GetPedState(), p->GetObjective(), p->m_fHealth,
				p->InVehicle() ? " in a vehicle" : "");
		}
	} else if (Is(t, "next")) {
		// G6..: the next mission of each contact, G1492 the contact of the present one, G130 the part
		printf("test: picture %u contact %d part %d next missions", gNumPictures,
			*(int32 *)&CTheScripts::ScriptSpace[1492 * 4], *(int32 *)&CTheScripts::ScriptSpace[130 * 4]);
		for (int32 i = 0; i < 12; i++)
			printf(" %d", *(int32 *)&CTheScripts::ScriptSpace[(6 + i) * 4]);
		printf("\n");
	} else if (Is(t, "contact")) { // G1506, G1518, G1530: places of the contact points
		const float *v = (const float *)&CTheScripts::ScriptSpace[(1506 + (int32)t.a[0]) * 4];
		printf("test: contact %d at %.1f %.1f %.1f, next mission %d\n", (int32)t.a[0], v[0], v[12], v[24],
			*(int32 *)&CTheScripts::ScriptSpace[(6 + (int32)t.a[0]) * 4]);
		for (int32 i = 0; i < 12; i++)
			printf("test: contact place %d %.1f %.1f %.1f mission %d active %d\n", i, v[i - (int32)t.a[0]],
				v[i - (int32)t.a[0] + 12], v[i - (int32)t.a[0] + 24], *(int32 *)&CTheScripts::ScriptSpace[(6 + i) * 4],
				*(int32 *)&CTheScripts::ScriptSpace[(1494 + i) * 4]);
		CheckScripts();
		// `story` moves him and changes his clothes before the animation of the landing has ended, so nothing ends it
		// any more; the contacts wait for it
		if (player->bIsLanding && !RslAnimBlendElementGroupGetAssociation(player->GetClump(), ANIM_STD_FALL_LAND))
			player->bIsLanding = false;
		Place(player, CVector(v[0], v[12], v[24]));
	} else if (Is(t, "turn")) {
		player->m_fRotationCur = player->m_fRotationDest = t.a[0] * 3.14159265f / 180.0f;
		if (player->InVehicle())
			player->m_pMyVehicle->SetHeading(player->m_fRotationCur);
		else
			player->SetHeading(player->m_fRotationCur);
	} else if (Is(t, "explode")) {
		CVector pos = player->GetPosition() + player->GetRight() * t.a[1] + player->GetForward() * t.a[2];
		CExplosion::AddExplosion(nil, nil, (eExplosionType)(int32)t.a[0], pos, 0, 1, true, false);
	} else if (Is(t, "god"))
		gGod = (int32)t.a[0];
	else if (Is(t, "kill") && t.a[0] == 0.0f && t.a[1] == 0.0f)
		CWorld::Players[0].KillPlayer();
	else if (Is(t, "language"))
		cPreferences::Instance()->Set(PREF_LANGUAGE, (int32)t.a[0]);
	else if (Is(t, "exit"))
		exit(1);
	else if (Is(t, "arrest"))
		CWorld::Players[0].ArrestPlayer();
	else if (Is(t, "newgame"))
		cMenuAction(0, "", "").NewGame();
	else if (Is(t, "load"))
		cMenu::Instance()->LoadGame((uint8)t.a[0]);
	else if (Is(t, "near") || Is(t, "kill")) {
		CPed *best = nil;
		float bestDistance = 0.0f;
		bool kill = Is(t, "kill");
		for (int32 i = CPools::GetPedPool()->GetSize() - 1; i >= 0; i--) {
			CPed *p = CPools::GetPedPool()->GetSlot(i);
			if (p == nil || p == player || p->CharCreatedBy != MISSION_CHAR || p->DyingOrDead() ||
				(t.a[0] < 0.0f && !Red(p)) || (t.a[0] > 0.0f && p->GetModelIndex() != (int32)t.a[0]))
				continue;
			float distance = (p->GetPosition() - player->GetPosition()).Magnitude();
			if (kill) {
				if (distance < t.a[1] && (t.a[0] != 0.0f || !Friend(p)))
					KillPed(p);
			} else if (best == nil || distance < bestDistance) {
				best = p;
				bestDistance = distance;
			}
		}
		if (best)
			Place(player, best->GetPosition() + CVector(t.a[1], t.a[2], 0.5f));
		else if (!kill)
			printf("test: picture %u no person %d\n", gNumPictures, (int32)t.a[0]);
	} else if (Is(t, "pad"))
		HoldPad(t);
	else if (Is(t, "smash")) {
		for (int32 i = 0; i < 75; i++) {
			sRadarTrace &b = CRadar::Instance()->ms_RadarTrace[i];
			if (!b.m_flags.m_bInUse || b.m_eBlipType != BLIP_OBJECT)
				continue;
			CObject *o = CPools::GetObjectPool()->GetAt(b.m_nEntityHandle);
			if (o && (o->GetPosition() - player->GetPosition()).Magnitude() < t.a[0]) {
				printf("test: picture %u smashes model %d at %.1f %.1f %.1f\n", gNumPictures, o->GetModelIndex(),
					o->GetPosition().x, o->GetPosition().y, o->GetPosition().z);
				o->ObjectDamage(2000.0f, nil);
			}
		}
	} else if (Is(t, "move")) {
		CVehicle *best = nil;
		for (int32 i = CPools::GetVehiclePool()->GetSize() - 1; i >= 0; i--) {
			CVehicle *v = CPools::GetVehiclePool()->GetSlot(i);
			if (v && v->VehicleCreatedBy == MISSION_VEHICLE && v->GetModelIndex() == (int32)t.a[0])
				best = v;
		}
		printf("test: picture %u move model %d%s\n", gNumPictures, (int32)t.a[0], best ? "" : ": none");
		if (best) {
			best->Teleport(CVector(t.a[1], t.a[2], t.a[3]));
			best->SetHeading(t.a[4] * 3.14159265f / 180.0f);
			best->SetMoveSpeed(0.0f, 0.0f, 0.0f);
			best->SetTurnSpeed(0.0f, 0.0f, 0.0f);
		}
	} else if (Is(t, "code")) {
		gCodeGiven = (int32)t.a[0];
		gCodeWanted = (int32)t.a[1];
		gCodeDigit = 0;
	} else if (Is(t, "block"))
		gBlockLeft = (int32)t.a[0];
	else if (Is(t, "tail")) {
		gTailDistance = t.a[0];
		gTailLeft = (int32)t.a[1];
		gNumTrail = 0;
	} else if (Is(t, "hover")) {
		gHoverModel = (int32)t.a[0];
		gHoverFor = gHoverLeft = (int32)t.a[1];
	} else if (Is(t, "speed")) {
		CPhysical *e = player->InVehicle() ? (CPhysical *)player->m_pMyVehicle : (CPhysical *)player;
		e->SetMoveSpeed(e->GetForward() * (t.a[0] / 50.0f));
	} else if (Is(t, "face")) {
		CPhysical *e = player->InVehicle() ? (CPhysical *)player->m_pMyVehicle : (CPhysical *)player;
		float h = atan2f(-(t.a[0] - e->GetPosition().x), t.a[1] - e->GetPosition().y);
		e->SetHeading(h);
		if (!player->InVehicle())
			player->m_fRotationCur = player->m_fRotationDest = h;
	} else if (Is(t, "enter") || Is(t, "blow") || Is(t, "hurt") || Is(t, "steal")) {
		CVehicle *best = nil;
		float bestDistance = 0.0f;
		bool blow = Is(t, "blow");
		for (int32 i = CPools::GetVehiclePool()->GetSize() - 1; i >= 0; i--) {
			CVehicle *v = CPools::GetVehiclePool()->GetSlot(i);
			if (v == nil || v == player->m_pMyVehicle && player->InVehicle() || v->GetStatus() == STATUS_WRECKED ||
				(t.a[0] < 0.0f           ? !Red(v)
						: t.a[0] == 0.0f ? v->VehicleCreatedBy != MISSION_VEHICLE
										 : v->GetModelIndex() != (int32)t.a[0]))
				continue;
			float distance = (v->GetPosition() - player->GetPosition()).Magnitude();
			if (blow) {
				if (distance < t.a[1]) {
					printf("test: picture %u destroys model %d\n", gNumPictures, v->GetModelIndex());
					v->m_fHealth = 0.0f;
					v->BlowUpCar(player);
				}
			} else if (best == nil || distance < bestDistance) {
				best = v;
				bestDistance = distance;
			}
		}
		if (best && Is(t, "hurt")) {
			best->InflictDamage(player, WEAPONTYPE_M4, t.a[1], best->GetPosition());
			printf("test: picture %u hurts model %d, now %.0f\n", gNumPictures, best->GetModelIndex(), best->m_fHealth);
		} else if (best && Is(t, "steal")) {
			printf("test: picture %u steals model %d, %.0f m\n", gNumPictures, best->GetModelIndex(), bestDistance);
			player->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, best);
		} else if (best) {
			printf("test: picture %u sits in model %d, %.0f m\n", gNumPictures, best->GetModelIndex(), bestDistance);
			SitIn(player, best);
		} else if (!blow)
			printf("test: picture %u no vehicle %d\n", gNumPictures, (int32)t.a[0]);
	} else if (Is(t, "auto")) {
		gKillAt = 0;
		gAuto = (uint32)t.a[0];
		gAutoWaits = t.a[1] != 0.0f;
	} else if (Is(t, "vehicles"))
		ListVehicles();
	else if (Is(t, "forklift")) { // log: height of the fork, crate on it, crates near it
		CAutomobile *v = (CAutomobile *)FindPlayerVehicle();
		if (v == nil || v->GetModelIndex() != MI_FORKLIFT) {
			printf("test: no forklift\n");
			return;
		}
		printf("test: picture %u forklift at %.2f %.2f %.2f forward %.2f %.2f height %d crate %d\n", gNumPictures,
			v->GetPosition().x, v->GetPosition().y, v->GetPosition().z, v->GetForward().x, v->GetForward().y,
			v->m_hydraulicState, v->m_nForkObject);
		static bool shown;
		RslNode *forks = CElementGroupModelInfo::GetNodeFromId(
			(RslElementGroup *)((CVehicleModelInfo *)CModelInfo::GetModelInfo(MI_FORKLIFT))->GetRslObject(), CAR_FORKS);
		if (!shown) {
			shown = true;
			if (forks)
				printf("test: fork node at %.2f %.2f %.2f\n", RslNodeGetMatrix(forks)->pos.x,
					RslNodeGetMatrix(forks)->pos.y, RslNodeGetMatrix(forks)->pos.z);
			ListCollision("forklift", v->GetColModel());
			ListCollision("crate", CModelInfo::GetModelInfo(gpModelIndices->MI_FORKLIFT_CRATE)->GetColModel());
		}
		for (int32 i = 0; i < CPools::GetObjectPool()->GetSize(); i++) {
			CObject *o = CPools::GetObjectPool()->GetSlot(i);
			if (o && (o->GetPosition() - v->GetPosition()).Magnitude() < 5.0f) {
				CVector d = o->GetPosition() - v->GetPosition();
				printf("test: object %d model %d%s ahead %.2f right %.2f above %.2f\n", i, o->GetModelIndex(),
					o->GetModelIndex() == gpModelIndices->MI_FORKLIFT_CRATE ? " (crate)" : "",
					DotProduct(d, v->GetForward()), DotProduct(d, v->GetRight()), d.z);
			}
		}
	} else if (Is(t, "garages"))
		for (int32 i = 0; i < NUM_GARAGES; i++) {
			CGarage &g = CGarages::aGarages[i];
			if (g.m_eGarageType != GARAGE_NONE)
				printf(
					"test: garage %d type %d state %d x %.1f %.1f y %.1f %.1f z %.1f door %d at %.1f %.1f height %.1f\n",
					i, g.m_eGarageType, g.m_eGarageState, g.m_fInfX, g.m_fSupX, g.m_fInfY, g.m_fSupY, g.m_vecCorner1.z,
					g.m_pDoor1 != nil, g.m_fDoor1X, g.m_fDoor1Y, g.m_fDoorPos);
		}
	else if (Is(t, "script"))
		ScriptTestStart();
	else if (Is(t, "mission"))
		Mission((int32)t.a[0]);
	else if (Is(t, "vehicle"))
		Vehicle(player, (int32)t.a[0], t.a[1]);
	else if (Is(t, "weapon")) {
		player->GiveWeapon((eWeaponType)(int32)t.a[0], t.a[1] > 0.0f ? (uint32)t.a[1] : 500, true);
		player->SetCurrentWeapon((eWeaponType)(int32)t.a[0]);
	} else if (Is(t, "health"))
		player->m_fHealth = t.a[0];
	else if (Is(t, "money"))
		CWorld::Players[CWorld::PlayerInFocus].m_nMoney = (int32)t.a[0];
	else if (Is(t, "wanted"))
		player->SetWantedLevel((int32)t.a[0]);
	else
		printf("test: unknown command %s\n", t.name);
}

void
TestScriptPicture()
{
	for (; gNextTest < gNumTests && gTests[gNextTest].picture + gFrom <= gNumPictures; gNextTest++) {
		if (strcmp(gTests[gNextTest].name, "text") == 0) {
			if (!gSaw)
				break;
			gSaw = false;
			gFrom = gNumPictures;
			printf("test: picture %u text %s\n", gNumPictures, gTests[gNextTest].text);
		} else
			Run(gTests[gNextTest]);
	}
	ScriptTestPicture();
	static uint32 lastAuto; // this runs more than once for a picture
	if (gAuto && gNumPictures >= lastAuto + (gFollow ? gAuto / 3 : gAuto))
		if (CPlayerPed *player = FindPlayerPed()) {
			lastAuto = gNumPictures;
			Auto(player);
		}
	if (gKillAt && gNumPictures >= gKillAt)
		if (CPlayerPed *player = FindPlayerPed())
			KillTarget(player);
	if (gCodeDigit >= 0)
		Code();
	if (gBlockLeft > 0)
		if (CPlayerPed *player = FindPlayerPed())
			Block(player);
	if (gTailLeft > 0)
		if (CPlayerPed *player = FindPlayerPed())
			Tail(player);
	if (gHoverLeft > 0)
		if (CPlayerPed *player = FindPlayerPed())
			Hover(player);
	if (gGod == 2)
		Protect();
	if (gGod)
		if (CPlayerPed *player = FindPlayerPed()) { // what killed the player in spite of it
			static bool dead;
			bool now = player->DyingOrDead();
			CVehicle *v = player->m_pMyVehicle;
			if (now && !dead)
				printf("test: picture %u the player died, vehicle %d status %d health %.0f, last damage by %d\n",
					gNumPictures, v ? v->GetModelIndex() : -1, v ? (int)v->GetStatus() : -1, v ? v->m_fHealth : 0.0f,
					player->m_lastDamEntity ? player->m_lastDamEntity->GetModelIndex() : -1);
			dead = now;
		}
	if (gGod)
		if (CPlayerPed *player = FindPlayerPed())
			if (!player->DyingOrDead()) {
				player->m_fHealth = 100.0f;
				player->m_Wanted.m_bIgnoredByCops = true;
				if (player->InVehicle() && player->m_pMyVehicle)
					player->m_pMyVehicle->m_fHealth = 1000.0f;
			}
}
