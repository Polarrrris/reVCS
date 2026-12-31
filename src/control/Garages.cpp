#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "tinyxml.h"
#include "garages.h"
#include "world.h"
#include "pools.h"
#include "timer.h"
#include "camera.h"
#include "streaming.h"
#include "hud.h"
#include "text.h"
#include "font.h"
#include "statlines.h"
#include "stats.h"
#include "messages.h"
#include "dmaudio.h"
#include "particle.h"
#include "general.h"
#include "modelinfo.h"
#include "modelindices.h"
#include "ped.h"
#include "vehicle.h"
#include "object.h"
#include "playerinfo.h"
#include "radar.h"
#include "game.h"
#include "entityext.h"
#include "script.h"
#include "debug.h"
#include "palette.h"
#include "newvehicles.h"
#include "heli.h"
#include "plane.h"
#include "netped.h"

#define AEHANDLE_NONE_GARAGE (-5)
#define SQR(x) ((x) * (x))

int32 CGarages::CrushedCarId = -1; // 0x487460
int32 unk_487464 = 0; // not used
uint8 CGarages::CrushedCarReward = 1; // 0x487468
int32 hGarages = AEHANDLE_NONE_GARAGE;
static uint32 GarageToBeTidied = 0;
uint32 CGarages::NumGarages;
uint32 CGarages::MessageEndTime;
uint32 CGarages::MessageStartTime;
bool CGarages::PlayerInGarage;
bool CGarages::BombsAreFree;
int32 CGarages::CarsCollected;
int32 CGarages::BankVansCollected;
int32 CGarages::PoliceCarsCollected;
uint32 CGarages::LastTimeHelpMessage;
bool CGarages::bCamShouldBeOutside;
bool CGarages::RespraysAreFree;
int32 CGarages::MessageNumberInString2;
char CGarages::MessageIDString[8];
int32 CGarages::MessageNumberInString;

void
CGarages::Init()
{
	NumGarages = 0;
	MessageStartTime = MessageEndTime = 0;
	BombsAreFree = false;
	RespraysAreFree = false;
	CarsCollected = 0;
	BankVansCollected = 0;
	PoliceCarsCollected = 0;
	CarTypesCollected[0] = 0;
	CarTypesCollected[1] = 0;
	CarTypesCollected[2] = 0;
	CarTypesCollected[3] = 0;
	CrushedCarId = -1;
	LastTimeHelpMessage = 0;
	CrushedCarReward = 1;
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		for (int j = 0; j < TOTAL_HIDEOUT_GARAGES; j++)
			aCarsInSafeHouse[j][i].m_nModelIndex = 0;
	}
	hGarages = DMAudio.CreateEntity(AUDIOTYPE_GARAGE, (void *)1);
	if (hGarages >= 0)
		DMAudio.SetEntityStatus(hGarages, true);
}

void
CGarages::Shutdown()
{
	NumGarages = 0;
	if (hGarages < 0)
		return;
	DMAudio.DestroyEntity(hGarages);
	hGarages = AEHANDLE_NONE_GARAGE;
}

void
CGarages::Update()
{
	bCamShouldBeOutside = false;
	TheCamera.pToGarageWeAreIn = nil;
	TheCamera.pToGarageWeAreInForHackAvoidFirstPerson = nil;
	for (int i = 0; i < NUM_GARAGES; i++) {
		if (aGarages[i].m_eGarageType != GARAGE_NONE)
			aGarages[i].Update();
	}
	if ((CTimer::m_FrameCounter & 0xF) != 0xC)
		return;
	if (++GarageToBeTidied >= NUM_GARAGES)
		GarageToBeTidied = 0;
	CGarage *pGarage = &aGarages[GarageToBeTidied];
	if (pGarage->m_eGarageType == GARAGE_NONE)
		return;
	bool bFarAway = false;
	if (__builtin_fabsf(TheCamera.GetPosition().x - pGarage->m_fInfX) > 40.0f ||
		__builtin_fabsf(TheCamera.GetPosition().y - pGarage->m_fInfY) > 40.0f)
		bFarAway = true;
	if (bFarAway)
		aGarages[GarageToBeTidied].TidyUpGarage();
	else
		aGarages[GarageToBeTidied].TidyUpGarageClose();
}

// New in VCS, names ours. The model indices are the frame and the two door posts of a garage that a multiplayer script
// puts anywhere
int16
CGarages::CreateGarageAt(CVector pos, float fAngle)
{
	CMatrix mat;
	mat.SetScale(1.0f);
	fAngle = DEGTORAD(fAngle);
	mat.SetRotateZOnly(fAngle);

	CStreaming::RequestModel(gpModelIndices->MI_MPLAYCRATE, STREAMFLAGS_DEPENDENCY);
	CObject *pFrame = new CObject(gpModelIndices->MI_MPLAYCRATE, false);
	pFrame->ObjectCreatedBy = MISSION_OBJECT;
	pFrame->SetPosition(pos);
	pFrame->SetOrientation(0.0f, 0.0f, fAngle);
	pFrame->GetMatrix().UpdateRW();
	pFrame->UpdateRslNode();
	pFrame->bAffectedByGravity = false;
	pFrame->m_phy_flagA08 = true;
	pFrame->SetExplosionProof(true);
	pFrame->bUsesCollision = true;

	CStreaming::RequestModel(gpModelIndices->MI_MPLAYCRATE_DOORA, STREAMFLAGS_DEPENDENCY);
	CObject *pDoor1 = new CObject(gpModelIndices->MI_MPLAYCRATE_DOORA, false);
	CVector offset1(0.0f, 5.64f, 5.168f);
	offset1 = mat * offset1;
	pDoor1->ObjectCreatedBy = MISSION_OBJECT;
	pDoor1->SetPosition(pos + offset1);
	pDoor1->SetOrientation(0.0f, 0.0f, fAngle);
	pDoor1->GetMatrix().UpdateRW();
	pDoor1->UpdateRslNode();
	pDoor1->bAffectedByGravity = false;
	pDoor1->m_phy_flagA08 = true;
	pDoor1->SetExplosionProof(true);
	pDoor1->bUsesCollision = true;

	CStreaming::RequestModel(gpModelIndices->MI_MPLAYCRATE_DOORB, STREAMFLAGS_DEPENDENCY);
	CObject *pDoor2 = new CObject(gpModelIndices->MI_MPLAYCRATE_DOORB, false);
	CVector offset2(0.0f, -5.64f, 5.168f);
	offset2 = mat * offset2;
	pDoor2->ObjectCreatedBy = MISSION_OBJECT;
	pDoor2->SetPosition(pos + offset2);
	pDoor2->SetOrientation(0.0f, 0.0f, fAngle);
	pDoor2->GetMatrix().UpdateRW();
	pDoor2->m_phy_flagA08 = true;
	pDoor2->UpdateRslNode();
	pDoor2->bAffectedByGravity = false;
	pDoor2->SetExplosionProof(true);
	pDoor2->bUsesCollision = true;

	CWorld::Add(pFrame);
	CWorld::Add(pDoor1);
	CWorld::Add(pDoor2);

	CVector corner1(-3.0f, -3.5f, -0.5f);
	CVector corner2(0.0f, 2.0f, 0.0f);
	CVector corner3(0.0f, 0.0f, 0.0f);
	corner1 = mat * corner1;
	corner2 = mat * corner2;
	corner3 = mat * corner3;
	corner1 += pos;
	//! MAYBE: corner3 before corner2 is needed for the match
	corner3 += pos;
	corner2 += pos;
	int32 garage = AddOne(
		corner1.x, corner1.y, corner1.z, corner2.x, corner2.y, corner3.x, corner3.y, pos.z + 4.0f, GARAGE_60SECONDS, 0);
	SetLeaveCameraForThisGarage(garage);
	CGarage *pGarage = &aGarages[garage];
	pGarage->m_bDeliveryDone = false;
	pGarage->m_bStateChanging = false;
	(CVector &)pGarage->m_vecPos = pos;
	return garage;
}

int16
CGarages::AddOne(
	float X1, float Y1, float Z1, float X2, float Y2, float X3, float Y3, float Z2, uint8 type, uint32 targetId)
{
	CGarage *pGarage = &aGarages[NumGarages];
	pGarage->m_fInfX = Min(Min(Min(X1, X2), X3), X2 + X3 - X1);
	pGarage->m_fSupX = Max(Max(Max(X1, X2), X3), X2 + X3 - X1);
	pGarage->m_fInfY = Min(Min(Min(Y1, Y2), Y3), Y2 + Y3 - Y1);
	pGarage->m_fSupY = Max(Max(Max(Y1, Y2), Y3), Y2 + Y3 - Y1);
	pGarage->m_vecCorner1.x = X1;
	pGarage->m_vecCorner1.y = Y1;
	pGarage->m_vecCorner1.z = Z1;
	pGarage->m_fSupZ = Z2;
	pGarage->m_nMaxStoredCars = NUM_GARAGE_STORED_CARS;
	pGarage->m_vDir1.x = X2 - X1;
	pGarage->m_vDir1.y = Y2 - Y1;
	pGarage->m_vDir2.x = X3 - X1;
	pGarage->m_vDir2.y = Y3 - Y1;
	pGarage->m_fDir1Len = sqrtf(SQR(X2 - X1) + SQR(Y2 - Y1));
	pGarage->m_fDir2Len = sqrtf(SQR(X3 - X1) + SQR(Y3 - Y1));
	pGarage->m_vDir1.x /= pGarage->m_fDir1Len;
	pGarage->m_vDir1.y /= pGarage->m_fDir1Len;
	pGarage->m_vDir2.x /= pGarage->m_fDir2Len;
	pGarage->m_vDir2.y /= pGarage->m_fDir2Len;
	pGarage->m_pDoor1 = nil;
	pGarage->m_pDoor2 = nil;
	pGarage->m_fDoor1Z = Z1;
	pGarage->m_fDoor2Z = Z1;
	pGarage->m_eGarageType = type;

	pGarage->m_bRecreateDoorOnNextRefresh = false;
	pGarage->m_bRotatedDoor = false;
	pGarage->m_bCameraFollowsPlayer = false;
	pGarage->m_nTimeToStartAction = 0;
	pGarage->m_nTargetModelIndex = targetId;
	pGarage->m_bCollectedCarsState = 0;
	pGarage->m_bDeactivated = false;
	pGarage->m_bResprayHappened = false;
	pGarage->m_bDeliveryDone = false;
	pGarage->m_bStateChanging = false;
	pGarage->m_bDoorsInitialised = false;
	aGarages[NumGarages].m_bDoorsInitialised = InitDoorGubbins(NumGarages, type);
	return NumGarages++;
}

uint8
CGarages::InitDoorGubbins(uint32 garage, uint8 type)
{
	CGarage *pGarage = &aGarages[garage];
	pGarage->RefreshDoorPointers(true);
	if (pGarage->m_pDoor1) {
		pGarage->m_fDoor1Z = pGarage->m_pDoor1->GetPosition().z;
		pGarage->m_fDoor1X = pGarage->m_pDoor1->GetPosition().x;
		pGarage->m_fDoor1Y = pGarage->m_pDoor1->GetPosition().y;
	}
	if (pGarage->m_pDoor2) {
		pGarage->m_fDoor2Z = pGarage->m_pDoor2->GetPosition().z;
		pGarage->m_fDoor2X = pGarage->m_pDoor2->GetPosition().x;
		pGarage->m_fDoor2Y = pGarage->m_pDoor2->GetPosition().y;
	}
	if (pGarage->m_pDoor1)
		pGarage->m_fDoorHeight = FindDoorHeightForMI(pGarage->m_pDoor1->GetModelIndex());
	else
		pGarage->m_fDoorHeight = 4.0f;
	{
		CGarage *pThis = &aGarages[garage];
		pThis->m_fDoorPos = 0.0f;
		pThis->m_eGarageState = GS_FULLYCLOSED;
	}
	switch (type) {
	case GARAGE_MISSION:
	case GARAGE_COLLECTCARS_1:
	case GARAGE_COLLECTCARS_2:
	case GARAGE_COLLECTCARS_3:
	case GARAGE_FORCARTOCOMEOUTOF:
	case GARAGE_MISSION_KEEPCAR:
	case GARAGE_FOR_SCRIPT_TO_OPEN:
	case GARAGE_HIDEOUT_ONE:
	case GARAGE_HIDEOUT_TWO:
	case GARAGE_HIDEOUT_THREE:
	case GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE:
	case GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR:
	case GARAGE_MISSION_KEEPCAR_REMAINCLOSED:
	case GARAGE_COLLECTCARS_4:
	case GARAGE_FOR_SCRIPT_TO_OPEN_FOR_CAR:
	case GARAGE_HIDEOUT_FOUR:
	case GARAGE_HIDEOUT_FIVE:
	case GARAGE_HIDEOUT_SIX:
	case GARAGE_HIDEOUT_SEVEN:
	case GARAGE_HIDEOUT_EIGHT:
	case GARAGE_HIDEOUT_NINE:
	case GARAGE_HIDEOUT_TEN:
	case GARAGE_HIDEOUT_ELEVEN:
	case GARAGE_HIDEOUT_TWELVE: {
		CGarage *pThis = &aGarages[garage];
		pThis->m_eGarageState = GS_FULLYCLOSED;
		pThis->m_fDoorPos = 0.0f;
		break;
	}
	case GARAGE_BOMBSHOP1:
	case GARAGE_BOMBSHOP2:
	case GARAGE_BOMBSHOP3:
	case GARAGE_RESPRAY:
	case GARAGE_60SECONDS: {
		CGarage *pThis = &aGarages[garage];
		pThis->m_eGarageState = GS_OPENED;
		pThis->m_fDoorPos = pThis->m_fDoorHeight;
		break;
	}
	case GARAGE_CRUSHER: {
		CGarage *pThis = &aGarages[garage];
		pThis->m_eGarageState = GS_OPENED;
		pThis->m_fDoorPos = HALFPI;
		break;
	}
	}
	if (type == GARAGE_CRUSHER)
		aGarages[garage].UpdateCrusherAngle();
	else
		aGarages[garage].UpdateDoorsHeight();
	CGarage *pThis = &aGarages[garage];
	return pThis->m_fDoorHeight > 0.0f;
}

void
CGarages::SetupAnyGaragesForThisIsland()
{
	for (uint32 i = 0; i < NumGarages; i++) {
		if (!aGarages[i].m_bDoorsInitialised)
			aGarages[i].m_bDoorsInitialised = InitDoorGubbins(i, aGarages[i].m_eGarageType);
	}
}

void
CGarages::ChangeGarageType(int16 garage, uint8 type, uint32 mi)
{
	CGarage *pGarage = &aGarages[garage];
	pGarage->m_eGarageType = type;
	pGarage->m_nTargetModelIndex = mi;
	pGarage->m_eGarageState = GS_FULLYCLOSED;
}

void
CGarages::LockGarage(int16 garage, bool bLock)
{
	CGarage *pGarage = &aGarages[garage];
	pGarage->m_bLocked = bLock;
	if (bLock) {
		pGarage->m_fDoorPos = 0.0f;
		pGarage->m_eGarageState = GS_FULLYCLOSED;
		pGarage->m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + 2000;
		pGarage->UpdateDoorsHeight();
	} else
		pGarage->m_eGarageState = GS_OPENING;
}

void
CGarages::PrintMessages()
{
	if (CTimer::GetTimeInMilliseconds() > MessageStartTime && CTimer::GetTimeInMilliseconds() < MessageEndTime) {
		CRadar::Instance()->m_bSubtitleShown = true;
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::Reset();
		CFont::SetJustify(2);
		CFont::SetColour(cColour(27, 89, 130, 255));
		CFont::SetRect(cTextRect(24.0f, 0.0f, 456.0f, 272.0f));
		if (MessageNumberInString2 >= 0) {
			CMessages::InsertNumberInString(
				TheText.Get(MessageIDString), MessageNumberInString, MessageNumberInString2, -1, -1, -1, -1, gUString);
			CFont::PrintString(gUString, 0, 140);
		} else if (MessageNumberInString >= 0) {
			CMessages::InsertNumberInString(
				TheText.Get(MessageIDString), MessageNumberInString, -1, -1, -1, -1, -1, gUString);
			CFont::PrintString(gUString, 0, 140);
		} else
			CFont::PrintString(TheText.Get(MessageIDString), 0, 170);
	}
}

bool
CGarages::IsCarSprayable(CAutomobile *pVehicle)
{
	switch (pVehicle->GetModelIndex()) { // emergency vehicles, buses and the like
	case MI_ELECTRAP:
	case MI_FBICAR:
	case MI_FIRETRUCK:
	case MI_VICECHEE:
	case MI_POLICE:
	case MI_PATRIOT:
	case MI_BARRACKS:
	case MI_AMBULAN:
	case MI_ENFORCER:
	case MI_COACH:
	case MI_RHINO:
	case MI_DODO:
	case MI_BUS: return false;
	default: break;
	}
	switch (pVehicle->m_vehType) {
	case VEHICLE_TYPE_HELI: return false;
	case VEHICLE_TYPE_PLANE: return false;
	default: return true;
	}
}

void
CGarages::TriggerMessage(const char *text, int16 num1, uint16 time, int16 num2)
{
	if (CHud::Instance()->m_BigMessage[0][0] != 0)
		return;
	if (strcmp(text, MessageIDString) != 0 || CTimer::GetTimeInMilliseconds() < MessageStartTime ||
		CTimer::GetTimeInMilliseconds() > MessageEndTime) {
		CMessages::AddToPreviousBriefArray(TheText.Get(text), -1, -1, -1, -1, -1, -1, nil);
		strcpy(MessageIDString, text);
		MessageStartTime = CTimer::GetTimeInMilliseconds();
		MessageEndTime = MessageStartTime + time;
		MessageNumberInString = num1;
		MessageNumberInString2 = num2;
	} else if (CTimer::GetTimeInMilliseconds() - MessageStartTime > 500) {
		MessageStartTime = CTimer::GetTimeInMilliseconds() - 500;
		MessageEndTime = MessageStartTime + time;
		MessageNumberInString = num1;
		MessageNumberInString2 = num2;
	}
}

void
CGarages::SetTargetCarForMissionGarage(int16 garage, CAutomobile *pVehicle)
{
	int32 i = garage;
	if (pVehicle == nil) {
		CGarage *pGarage = &aGarages[i];
		pGarage->m_pTarget = nil;
	} else {
		CGarage *pGarage = &aGarages[i];
		pGarage->m_pTarget = pVehicle;
		pVehicle->RegisterReference((CEntity **)&aGarages[i].m_pTarget);
		if (pGarage->m_eGarageState == GS_CLOSEDCONTAINSCAR)
			pGarage->m_eGarageState = GS_FULLYCLOSED;
	}
}

void
CGarages::SetCarrierForThisGarage(uint8 a, int16 garage, cNetPedStates *pCarrier) // new, names ours
{
	CGarage *pGarage = &aGarages[garage];
	pGarage->m_nCarrierPlayer = a;
	pGarage->m_pCarrier = pCarrier;
	pGarage->m_bDeliveryDone = false;
	if (pCarrier == nil) {
		if (pGarage->m_pDelivered)
			pGarage->m_pDelivered->CleanUpOldReference((CEntity **)&aGarages[garage].m_pDelivered);
		pGarage->m_pDelivered = nil;
	}
}

bool
CGarages::IsDeliveryDone(int16 garage) // new, name ours
{
	CGarage *pGarage = &aGarages[garage];
	return pGarage->m_bDeliveryDone;
}

bool
CGarages::HasCarBeenDroppedOffYet(int16 garage)
{
	return aGarages[garage].m_eGarageState == GS_CLOSEDCONTAINSCAR;
}

bool
CGarages::HasImportExportGarageCollectedThisCar(int16 garage, int32 car)
{
	bool bResult = false;
	switch (aGarages[garage].m_eGarageType) {
	case GARAGE_COLLECTCARS_1:
		if ((uint32)CarTypesCollected[0] & (1 << car))
			bResult = true;
		else
			bResult = false;
		break;
	case GARAGE_COLLECTCARS_2:
		if ((uint32)CarTypesCollected[1] & (1 << car))
			bResult = true;
		else
			bResult = false;
		break;
	case GARAGE_COLLECTCARS_3:
		if ((uint32)CarTypesCollected[2] & (1 << car))
			bResult = true;
		else
			bResult = false;
		break;
	case GARAGE_COLLECTCARS_4:
		if ((uint32)CarTypesCollected[3] & (1 << car))
			bResult = true;
		else
			bResult = false;
		break;
	}
	return bResult;
}

bool
CGarages::IsGarageOpen(int16 garage)
{
	if (aGarages[garage].m_eGarageState == GS_OPENED || aGarages[garage].m_eGarageState == GS_OPENEDCONTAINSCAR)
		return true;
	return false;
}

bool
CGarages::IsGarageClosed(int16 garage)
{
	return aGarages[garage].m_eGarageState == GS_FULLYCLOSED;
}

bool
CGarages::HasResprayHappened(int16 garage)
{
	CGarage *pGarage = &aGarages[garage];
	bool result = pGarage->m_bResprayHappened;
	pGarage->m_bResprayHappened = false;
	return result;
}

void
CGarages::SetGarageDoorToRotate(int16 garage)
{
	CGarage *pGarage = &aGarages[garage];
	if (!pGarage->m_bRotatedDoor) {
		pGarage->m_bRotatedDoor = true;
		pGarage->m_fDoorHeight /= 2.0f;
		pGarage->m_fDoorHeight -= 0.1f;
		pGarage->m_fDoorPos = Min(aGarages[garage].m_fDoorHeight, aGarages[garage].m_fDoorPos);
		pGarage->UpdateDoorsHeight();
	}
}

void
CGarages::SetLeaveCameraForThisGarage(int16 garage)
{
	CGarage *pGarage = &aGarages[garage];
	pGarage->m_bCameraFollowsPlayer = true;
}

bool
CGarages::IsThisCarWithinGarageArea(int16 garage, CEntity *pCar)
{
	return aGarages[garage].IsEntityEntirelyInside3D(pCar, 0.0f);
}

bool
CGarages::HasCarBeenCrushed(int32 handle)
{
	return CrushedCarId == handle;
}

bool
CGarages::IsPointInAGarageCameraZone(CVector point)
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		switch (aGarages[i].m_eGarageType) {
		case GARAGE_NONE: break;
		case GARAGE_COLLECTCARS_1:
		case GARAGE_COLLECTCARS_2:
		case GARAGE_COLLECTCARS_3:
		case GARAGE_COLLECTCARS_4:
			if (aGarages[i].IsPointInsideGarage(point, 0.5f))
				return true;
			break;
		default:
			if (aGarages[i].IsPointInsideGarage(point, 0.5f))
				return true;
			break;
		}
	}
	return false;
}

bool
CGarages::CameraShouldBeOutside()
{
	return bCamShouldBeOutside;
}

void
CGarages::GivePlayerDetonator()
{
	CPlayerPed *pPed = FindPlayerPed();
	int slot = CWeaponInfo::GetWeaponInfo(WEAPONTYPE_DETONATOR)->m_nWeaponSlot;
	pPed->GiveWeapon(WEAPONTYPE_DETONATOR, 1, true);
	pPed->m_weapons[slot].m_eWeaponState = WEAPONSTATE_READY;
	pPed->m_nSelectedWepSlot = slot;
	if (pPed->m_storedWeapon != WEAPONTYPE_UNIDENTIFIED)
		pPed->m_storedWeapon = WEAPONTYPE_DETONATOR;
}

float
CGarages::FindDoorHeightForMI(uint32 mi)
{
	return CModelInfo::GetColModel(mi)->boundingBox.max.z - CModelInfo::GetColModel(mi)->boundingBox.min.z - 0.1f;
}

void
CGarages::PlayerArrestedOrDied()
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		if (aGarages[i].m_eGarageType != GARAGE_NONE)
			aGarages[i].PlayerArrestedOrDied();
	}
	MessageEndTime = 0;
	MessageStartTime = 0;
}

void
CGarages::CloseHideOutGaragesBeforeSave()
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		if (aGarages[i].m_eGarageType == GARAGE_HIDEOUT_ONE || aGarages[i].m_eGarageType == GARAGE_HIDEOUT_TWO ||
			aGarages[i].m_eGarageType == GARAGE_HIDEOUT_THREE || aGarages[i].m_eGarageType == GARAGE_HIDEOUT_FOUR ||
			aGarages[i].m_eGarageType == GARAGE_HIDEOUT_FIVE || aGarages[i].m_eGarageType == GARAGE_HIDEOUT_SIX ||
			aGarages[i].m_eGarageType == GARAGE_HIDEOUT_SEVEN || aGarages[i].m_eGarageType == GARAGE_HIDEOUT_EIGHT ||
			aGarages[i].m_eGarageType == GARAGE_HIDEOUT_NINE || aGarages[i].m_eGarageType == GARAGE_HIDEOUT_TEN ||
			aGarages[i].m_eGarageType == GARAGE_HIDEOUT_ELEVEN || aGarages[i].m_eGarageType == GARAGE_HIDEOUT_TWELVE) {
			CGarage *pGarage = &aGarages[i];
			if (pGarage->m_eGarageState != GS_FULLYCLOSED) {
				pGarage->m_eGarageState = GS_FULLYCLOSED;
				pGarage->StoreAndRemoveCarsForThisHideOut(
					aCarsInSafeHouse[FindSafeHouseIndexForGarageType(pGarage->m_eGarageType)], NUM_GARAGE_STORED_CARS);
				pGarage->RemoveCarsBlockingDoorNotInside();
				pGarage->m_fDoorPos = 0.0f;
				pGarage->UpdateDoorsHeight();
			}
		}
	}
}

int32
CGarages::CountCarsInHideoutGarage(uint8 type)
{
	int32 total = 0;
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		if (aCarsInSafeHouse[FindSafeHouseIndexForGarageType(type)][i].HasCar())
			total++;
	}
	return total;
}

bool
CGarages::IsPointWithinHideOutGarage(CVector &point)
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		switch (aGarages[i].m_eGarageType) {
		case GARAGE_HIDEOUT_ONE:
		case GARAGE_HIDEOUT_TWO:
		case GARAGE_HIDEOUT_THREE:
		case GARAGE_HIDEOUT_FOUR:
		case GARAGE_HIDEOUT_FIVE:
		case GARAGE_HIDEOUT_SIX:
		case GARAGE_HIDEOUT_SEVEN:
		case GARAGE_HIDEOUT_EIGHT:
		case GARAGE_HIDEOUT_NINE:
		case GARAGE_HIDEOUT_TEN:
		case GARAGE_HIDEOUT_ELEVEN:
		case GARAGE_HIDEOUT_TWELVE:
			if (aGarages[i].IsPointInsideGarage(point))
				return true;
			break;
		}
	}
	return false;
}

bool
CGarages::IsPointWithinAnyGarage(CVector &point)
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		switch (aGarages[i].m_eGarageType) {
		case GARAGE_NONE: break;
		default:
			if (aGarages[i].IsPointInsideGarage(point))
				return true;
			break;
		}
	}
	return false;
}

void
CGarages::SetAllDoorsBackToOriginalHeight()
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		CGarage *pGarage = &aGarages[i];
		switch (pGarage->m_eGarageType) {
		case GARAGE_NONE: break;
		default:
			pGarage->RefreshDoorPointers(true);
			if (aGarages[i].m_pDoor1) {
				aGarages[i].m_pDoor1->GetPosition().x = pGarage->m_fDoor1X;
				aGarages[i].m_pDoor1->GetPosition().y = pGarage->m_fDoor1Y;
				aGarages[i].m_pDoor1->GetPosition().z = pGarage->m_fDoor1Z;
				if (aGarages[i].m_pDoor1->IsObject()) {
					CObject *pObject = (CObject *)aGarages[i].m_pDoor1;
					CMatrix matrix(pObject->m_objectMatrix);
					matrix.pz = pGarage->m_fDoor1Z;
					pObject->m_objectMatrix = matrix;
				}
				if (pGarage->m_bRotatedDoor)
					pGarage->BuildRotatedDoorMatrix(aGarages[i].m_pDoor1, 0.0f);
				aGarages[i].m_pDoor1->UpdateRW();
				aGarages[i].m_pDoor1->UpdateRslNode();
			}
			if (pGarage->m_pDoor2) {
				pGarage->m_pDoor2->GetPosition().x = pGarage->m_fDoor2X;
				pGarage->m_pDoor2->GetPosition().y = pGarage->m_fDoor2Y;
				pGarage->m_pDoor2->GetPosition().z = pGarage->m_fDoor2Z;
				if (pGarage->m_pDoor2->IsObject()) {
					CObject *pObject = (CObject *)pGarage->m_pDoor2;
					CMatrix matrix(pObject->m_objectMatrix);
					matrix.pz = pGarage->m_fDoor2Z;
					pObject->m_objectMatrix = matrix;
				}
				if (pGarage->m_bRotatedDoor)
					pGarage->BuildRotatedDoorMatrix(pGarage->m_pDoor2, 0.0f);
				pGarage->m_pDoor2->UpdateRW();
				pGarage->m_pDoor2->UpdateRslNode();
			}
			break;
		}
	}
}

int32
CGarages::FindSafeHouseIndexForGarageType(int32 type)
{
	switch (type) {
	case GARAGE_HIDEOUT_ONE: return 0;
	case GARAGE_HIDEOUT_TWO: return 1;
	case GARAGE_HIDEOUT_THREE: return 2;
	case GARAGE_HIDEOUT_FOUR: return 3;
	case GARAGE_HIDEOUT_FIVE: return 4;
	case GARAGE_HIDEOUT_SIX: return 5;
	case GARAGE_HIDEOUT_SEVEN: return 6;
	case GARAGE_HIDEOUT_EIGHT: return 7;
	case GARAGE_HIDEOUT_NINE: return 8;
	case GARAGE_HIDEOUT_TEN: return 9;
	case GARAGE_HIDEOUT_ELEVEN: return 10;
	case GARAGE_HIDEOUT_TWELVE: return 11;
	}
	return 0;
}

#define WRITE_GARAGE_DATA(value) (*(__typeof__(value) *)buf = value, buf += sizeof(value))

#ifdef LCS_64
// A garage in a saved game has the layout of the original: five pointers of 4 bytes, which mean nothing after loading
struct sSavedGarage { // 0xD0
	uint32 pointers[4]; // 0x00
	uint8 middle[0xA4]; // 0x10
	uint32 target;  // 0xB4
	uint8 end[0x18]; // 0xB8
};
typedef char check_saved_garage[(sizeof(sSavedGarage) == 0xD0 &&
									offsetof(CGarage, m_bCollectedCarsState) - offsetof(CGarage, m_fInfX) == 0xA0 &&
									sizeof(CGarage) - offsetof(CGarage, m_bDoorsInitialised) >= 0x18)
		? 1
		: -1] __attribute__((unused));
static void
SaveGarage(uint8 *buf, const CGarage &garage)
{
	sSavedGarage saved;
	memset(&saved, 0, sizeof(saved));
	memcpy(saved.middle, &garage.m_fInfX, sizeof(saved.middle));
	memcpy(saved.end, &garage.m_bDoorsInitialised, sizeof(saved.end));
	memcpy(buf, &saved, sizeof(saved));
}
static void
LoadGarage(CGarage &garage, const uint8 *buf)
{
	sSavedGarage saved;
	memcpy(&saved, buf, sizeof(saved));
	memcpy(&garage.m_fInfX, saved.middle, sizeof(saved.middle));
	memcpy(&garage.m_bDoorsInitialised, saved.end, sizeof(saved.end));
	garage.m_pDelivered = nil; // the original keeps the old addresses in these two
	garage.m_pCarrier = nil;
}
#endif

void
CGarages::Save(uint8 *buffer, uint32 *size)
{
	CloseHideOutGaragesBeforeSave();
	uint8 *buf = buffer;
	*size = 9156; // more than is written: 44 + sizeof(aCarsInSafeHouse) + sizeof(aGarages)
	WRITE_GARAGE_DATA(NumGarages);
	if (BombsAreFree)
		*(int32 *)buf = 1;
	else
		*(int32 *)buf = 0;
	buf += 4;
	if (RespraysAreFree)
		*(int32 *)buf = 1;
	else
		*(int32 *)buf = 0;
	buf += 4;
	WRITE_GARAGE_DATA(CarsCollected);
	WRITE_GARAGE_DATA(BankVansCollected);
	WRITE_GARAGE_DATA(PoliceCarsCollected);
	WRITE_GARAGE_DATA(CarTypesCollected[0]);
	WRITE_GARAGE_DATA(CarTypesCollected[1]);
	WRITE_GARAGE_DATA(CarTypesCollected[2]);
	WRITE_GARAGE_DATA(CarTypesCollected[3]);
	WRITE_GARAGE_DATA(LastTimeHelpMessage);
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		for (int j = 0; j < TOTAL_HIDEOUT_GARAGES; j++)
			WRITE_GARAGE_DATA(aCarsInSafeHouse[j][i]);
	}
	for (int i = 0; i < NUM_GARAGES; i++) {
#ifdef LCS_64
		SaveGarage(buf, aGarages[i]);
		buf += sizeof(sSavedGarage);
#else
		WRITE_GARAGE_DATA(aGarages[i]);
#endif
	}
}

void
CGarages::Load(uint8 *buf, uint32 size)
{
	CloseHideOutGaragesBeforeSave();
	NumGarages = *(uint32 *)buf;
	buf += sizeof(uint32);
	if (*(int32 *)buf)
		BombsAreFree = true;
	else
		BombsAreFree = false;
	buf += 4;
	if (*(int32 *)buf)
		RespraysAreFree = true;
	else
		RespraysAreFree = false;
	buf += 4;
	CarsCollected = *(int32 *)buf;
	buf += sizeof(int32);
	BankVansCollected = *(int32 *)buf;
	buf += sizeof(int32);
	PoliceCarsCollected = *(int32 *)buf;
	buf += sizeof(int32);
	CarTypesCollected[0] = *(int32 *)buf;
	buf += sizeof(int32);
	CarTypesCollected[1] = *(int32 *)buf;
	buf += sizeof(int32);
	CarTypesCollected[2] = *(int32 *)buf;
	buf += sizeof(int32);
	CarTypesCollected[3] = *(int32 *)buf;
	buf += sizeof(int32);
	LastTimeHelpMessage = *(uint32 *)buf;
	buf += sizeof(uint32);
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		for (int j = 0; j < TOTAL_HIDEOUT_GARAGES; j++) {
			aCarsInSafeHouse[j][i] = *(CStoredCar *)buf;
			buf += sizeof(CStoredCar);
		}
	}
	for (int i = 0; i < NUM_GARAGES; i++) {
#ifdef LCS_64
		LoadGarage(aGarages[i], buf);
		buf += sizeof(sSavedGarage);
#else
		aGarages[i] = *(CGarage *)buf;
		buf += sizeof(CGarage);
#endif
		CGarage *pGarage = &aGarages[i];
		pGarage->m_pDoor1 = nil;
		pGarage->m_pDoor2 = nil;
		pGarage->m_pTarget = nil;
		pGarage->m_bRecreateDoorOnNextRefresh = true;
		pGarage->RefreshDoorPointers(true);
		if (pGarage->m_eGarageType == GARAGE_CRUSHER)
			pGarage->UpdateCrusherAngle();
		else
			pGarage->UpdateDoorsHeight();
	}
	MessageEndTime = 0;
	MessageStartTime = 0;
	bCamShouldBeOutside = false;
	if (hGarages == AEHANDLE_NONE_GARAGE) {
		hGarages = DMAudio.CreateEntity(AUDIOTYPE_GARAGE, (void *)1);
		if (hGarages >= 0)
			DMAudio.SetEntityStatus(hGarages, true);
	}
}

bool
CGarages::IsModelIndexADoor(uint32 id)
{
	if (id == gpModelIndices->MI_GARAGEDOOR[0] || id == gpModelIndices->MI_GARAGEDOOR[1] ||
		id == gpModelIndices->MI_GARAGEDOOR[2] || id == gpModelIndices->MI_GARAGEDOOR[3] ||
		id == gpModelIndices->MI_GARAGEDOOR[4] || id == gpModelIndices->MI_GARAGEDOOR[5] ||
		id == gpModelIndices->MI_GARAGEDOOR[6] || id == gpModelIndices->MI_GARAGEDOOR[7] ||
		id == gpModelIndices->MI_GARAGEDOOR[8] || id == gpModelIndices->MI_GARAGEDOOR[9] ||
		id == gpModelIndices->MI_GARAGEDOOR[10] || id == gpModelIndices->MI_GARAGEDOOR[11] ||
		id == gpModelIndices->MI_GARAGEDOOR[12] || id == gpModelIndices->MI_GARAGEDOOR[13] ||
		id == gpModelIndices->MI_GARAGEDOOR[14] || id == gpModelIndices->MI_GARAGEDOOR[15] ||
		id == gpModelIndices->MI_GARAGEDOOR[16] || id == gpModelIndices->MI_GARAGEDOOR[17] ||
		id == gpModelIndices->MI_GARAGEDOOR[18] || id == gpModelIndices->MI_GARAGEDOOR[19] ||
		id == gpModelIndices->MI_GARAGEDOOR[20] || id == gpModelIndices->MI_GARAGEDOOR[21] ||
		id == gpModelIndices->MI_GARAGEDOOR[22])
		return true;
	return id == gpModelIndices->MI_MPLAYCRATE_DOORB;
}

CGarage CGarages::aGarages[32]; // 0x40A870
int32 CGarages::CarTypesCollected[4]; // 0x661990
CStoredCar CGarages::aCarsInSafeHouse[12][4]; // 0x6619A0
