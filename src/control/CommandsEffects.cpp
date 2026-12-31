// Commands of the scripts: Effects. See Script.cpp for the table
#include "commands.h"

extern int32 gScrollBarConcertState; // 0x487048, name ours, read at 0x2447E4

// 13C ADD_EXPLOSION
int32
CRunningScript::CommandAddExplosion(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	CExplosion::AddExplosion(nil, nil, (eExplosionType)ScriptParams[3], CVector(x, y, z), 0, 1, true, false);
	return 0;
}

// 142 SET_TAXI_LIGHTS
int32
CRunningScript::CommandSetTaxiLights(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		((CAutomobile *)pVehicle)->SetTaxiLight(true);
	else
		((CAutomobile *)pVehicle)->SetTaxiLight(false);
	return 0;
}

// 1BC START_SCRIPT_FIRE
int32
CRunningScript::CommandStartScriptFire(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 3);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	ScriptParams[0] = gFireManager.StartScriptFire(CVector(x, y, z), nil, 0.8f, 1);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 1BD IS_SCRIPT_FIRE_EXTINGUISHED
int32
CRunningScript::CommandIsScriptFireExtinguished(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(gFireManager.IsScriptFireExtinguished(ScriptParams[0]) != false);
	return 0;
}

// 1BE REMOVE_SCRIPT_FIRE
int32
CRunningScript::CommandRemoveScriptFire(int32 command)
{
	CollectParameters(&m_nIp, 1);
	gFireManager.RemoveScriptFire(ScriptParams[0]);
	return 0;
}

// 1ED REMOVE_ALL_SCRIPT_FIRES
int32
CRunningScript::CommandRemoveAllScriptFires(int32 command)
{
	gFireManager.RemoveAllScriptFires();
	return 0;
}

// 1F4 START_CAR_FIRE
int32
CRunningScript::CommandStartCarFire(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CVector pos = pVehicle->GetPosition();
	if (!pVehicle->m_pCarFire)
		ScriptParams[0] = gFireManager.StartScriptFire(pos, pVehicle, 0.8f, 1);
	else
		ScriptParams[0] = -1;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 1F5 START_CHAR_FIRE
int32
CRunningScript::CommandStartCharFire(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVector pos = pPed->GetPosition();
	if (!pPed->m_pFire)
		ScriptParams[0] = gFireManager.StartScriptFire(pos, pPed, 0.8f, 1);
	else
		ScriptParams[0] = -1;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 210 IS_EXPLOSION_IN_AREA
int32
CRunningScript::CommandIsExplosionInArea(int32 command)
{
	float infX, infY, infZ, supX, supY, supZ;
	CollectParameters(&m_nIp, 7);
	infX = GET_FLOAT_PARAM(1);
	infY = GET_FLOAT_PARAM(2);
	infZ = GET_FLOAT_PARAM(3);
	supX = GET_FLOAT_PARAM(4);
	supY = GET_FLOAT_PARAM(5);
	supZ = GET_FLOAT_PARAM(6);
	if (supX < infX) {
		float temp = infX;
		infX = supX;
		supX = temp;
	}
	if (supY < infY) {
		float temp = infY;
		infY = supY;
		supY = temp;
	}
	if (supZ < infZ) {
		float temp = infZ;
		infZ = supZ;
		supZ = temp;
	}
	UpdateCompareFlag(CExplosion::TestForExplosionInArea(
						  (eExplosionType)ScriptParams[0], infX, supX, infY, supY, infZ, supZ) != false);
	return 0;
}

// 23F SWITCH_RUBBISH
int32
CRunningScript::CommandSwitchRubbish(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CRubbish::SetVisibility(true);
	else
		CRubbish::SetVisibility(false);
	return 0;
}

// 29C START_CREDITS
int32
CRunningScript::CommandStartCredits(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CCredits::Start(ScriptParams[0]);
	return 0;
}

// 29D STOP_CREDITS
int32
CRunningScript::CommandStopCredits(int32 command)
{
	CCredits::Stop();
	return 0;
}

// 29E ARE_CREDITS_FINISHED
int32
CRunningScript::CommandAreCreditsFinished(int32 command)
{
	UpdateCompareFlag(CCredits::AreCreditsDone() != false);
	return 0;
}

// 312 ADD_SET_PIECE
int32
CRunningScript::CommandAddSetPiece(int32 command)
{
	float x1, y1, x2, y2;
	CollectParameters(&m_nIp, 13);
	float areaX1 = GET_FLOAT_PARAM(1);
	float areaY1 = GET_FLOAT_PARAM(2);
	float areaX2 = GET_FLOAT_PARAM(3);
	float areaY2 = GET_FLOAT_PARAM(4);
	float spawnX1 = GET_FLOAT_PARAM(5);
	float spawnY1 = GET_FLOAT_PARAM(6);
	x1 = GET_FLOAT_PARAM(7);
	y1 = GET_FLOAT_PARAM(8);
	float spawnX2 = GET_FLOAT_PARAM(9);
	float spawnY2 = GET_FLOAT_PARAM(10);
	x2 = GET_FLOAT_PARAM(11);
	y2 = GET_FLOAT_PARAM(12);
	CSetPieces::AddOne(ScriptParams[0], CVector2D(areaX1, areaY1), CVector2D(areaX2, areaY2),
		CVector2D(spawnX1, spawnY1), CVector2D(x1, y1), CVector2D(spawnX2, spawnY2), CVector2D(x2, y2));
	return 0;
}

// 31A CREATE_SWAT_ROPE
int32
CRunningScript::CommandCreateSwatRope(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 3);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	CRopes::CreateRopeWithSwatComingDown(CVector(x, y, z));
	return 0;
}

// 345 MAKE_HELI_COME_CRASHING_DOWN
int32
CRunningScript::CommandMakeHeliComeCrashingDown(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	((CAutomobile *)pVehicle)->bHeliDestroyed = true;
	return 0;
}

// 355 SET_ALLOW_HURRICANES
int32
CRunningScript::CommandSetAllowHurricanes(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CStats::NoMoreHurricanes = 0;
	else
		CStats::NoMoreHurricanes = 1;
	return 0;
}

// 360 ADD_BIG_GUN_FLASH
int32
CRunningScript::CommandAddBigGunFlash(int32 command)
{
	CollectParameters(&m_nIp, 6);
	CVector start(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	CVector dir;
	dir = CVector(GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5)) - start;
	CWeapon::AddGunFlashBigGuns(start, dir);
	return 0;
}

// 36D CREATE_DUST_EFFECT_FOR_CUTSCENE_HELI
int32
CRunningScript::CommandCreateDustEffectForCutsceneHeli(int32 command)
{
	CVector pos;
	CObject *pObject;
	CollectParameters(&m_nIp, 3);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	float radius = GET_FLOAT_PARAM(1);
	pos = pObject->GetPosition();
	bool found = false;
	float waterLevel = -1000.0f;
	float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &found);
	if (!CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &waterLevel, false))
		waterLevel = 0.0f;
	if (waterLevel > ground)
		ground = waterLevel;
	if (ScriptParams[2] > 8)
		ScriptParams[2] = 8;
	CVehicle::HeliDustGenerate(
		pObject, radius + (pObject->GetPosition().z - ground - 1.0f - radius) * 0.3f, ground, ScriptParams[2]);
	return 0;
}

// 3F1 SWITCH_EMERGENCY_VEHICLES
// Sanny Builder library: SWITCH_EMERGENCY_SERVICES
int32
CRunningScript::CommandSwitchEmergencyVehicles(int32 command)
{
	CollectParameters(&m_nIp, 1);
	gbEmergencyVehiclesEnabled = ScriptParams[0] != 0;
	return 0;
}

// 4EC EXTINGUISH_FIRE_AT_POINT
// Sanny Builder library: EXTINGUISH_FIRE_AT_POINT_RADIUS_USE_WATER
int32
CRunningScript::CommandExtinguishFireAtPoint(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 5);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	float radius = GET_FLOAT_PARAM(3);
	if (ScriptParams[4])
		gFireManager.ExtinguishPointWithWater(CVector(x, y, z), radius);
	else
		gFireManager.ExtinguishPoint(CVector(x, y, z), radius);
	return 0;
}

// 4EF SET_FLAG_487048
// name: Sanny Builder library
int32
CRunningScript::CommandSetTonightsEvent(int32 command)
{
	CollectParameters(&m_nIp, 1);
	gScrollBarConcertState = ScriptParams[0];
	return 0;
}

// 30B REQUEST_ANIMATION
int32
CRunningScript::CommandRequestAnimation(int32 command)
{
	int32 block;
	char *key = GetTextParam();
	block = CAnimManager::Instance()->GetAnimationBlockIndex(key);
	if (m_bIsMissionScript)
		CStreaming::RequestAnim(block, STREAMFLAGS_SCRIPTOWNED);
	else
		CStreaming::RequestAnim(block, STREAMFLAGS_AMBIENT_SCRIPT_OWNED);
	return 0;
}

// 30C HAS_ANIMATION_LOADED
int32
CRunningScript::CommandHasAnimationLoaded(int32 command)
{
	char *key = GetTextParam();
	UpdateCompareFlag(CAnimManager::Instance()->GetAnimationBlock(key)->isLoaded == true);
	return 0;
}

// 30D REMOVE_ANIMATION
int32
CRunningScript::CommandRemoveAnimation(int32 command)
{
	char *key = GetTextParam();
	CStreaming::RemoveAnim(CAnimManager::Instance()->GetAnimationBlockIndex(key));
	return 0;
}

// 3C4 LOAD_MULTIPLAYER_ANIMS
// name: Sanny Builder library
int32
CRunningScript::CommandLoadNonStandardPedAnim(int32 command)
{
	CollectParameters(&m_nIp, 1);
	LoadScriptAnimBlock(ScriptParams[0]);
	return 0;
}

// 3C5 REMOVE_MULTIPLAYER_ANIMS
// name: Sanny Builder library
int32
CRunningScript::CommandUnloadNonStandardPedAnim(int32 command)
{
	CollectParameters(&m_nIp, 1);
	RemoveScriptAnimBlock(ScriptParams[0]);
	return 0;
}

// 414 PLAY_CHAR_ANIM: the animation is played on the ped together with those that it has, once
// name: Sanny Builder library
int32
CRunningScript::CommandPlayCharAnimation(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CAnimBlendAssociation *pTemplate =
		CAnimManager::Instance()->GetAnimAssociation((AssocGroupId)ScriptParams[1], (AnimationId)ScriptParams[2]);
	if (pPed->CanPlayAnim(pTemplate)) {
		uint32 partial = pTemplate->HasFlag(ASSOC_PARTIAL);
		bool bPartial = partial != 0;
		pTemplate->flags |= ASSOC_PARTIAL;
		CAnimBlendAssociation *pAnim;
		if (bPartial)
			pAnim = pPed->BlendAnimation(
				pPed->GetClump(), (AssocGroupId)ScriptParams[1], (AnimationId)ScriptParams[2], 1.0f);
		else
			pAnim = pPed->BlendAnimation(
				pPed->GetClump(), (AssocGroupId)ScriptParams[1], (AnimationId)ScriptParams[2], 1000.0f);
		if (!bPartial)
			pTemplate->flags &= ~ASSOC_PARTIAL;
		pAnim->flags |= ASSOC_PARTIAL | ASSOC_SCRIPTED;
		UpdateCompareFlag(true);
	} else
		UpdateCompareFlag(false);
	return 0;
}

// 4B4 PLAY_CHAR_ANIM_WITH_BLEND: 414 with the speed of the change
int32
CRunningScript::CommandPlayCharAnimWithBlend(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	int32 group = ScriptParams[1];
	int32 anim = ScriptParams[2];
	float delta = GET_FLOAT_PARAM(3);
	if (group == ASSOCGRP_POSES || group == ASSOCGRP_PARTIALS || group == ASSOCGRP_CONCERT_PHIL) {
		CAnimBlendAssociation *pAnim =
			pPed->BlendAnimation(pPed->GetClump(), (AssocGroupId)group, (AnimationId)anim, delta);
		pAnim->flags |= ASSOC_SCRIPTED;
		UpdateCompareFlag(true);
	} else {
		CAnimBlendAssociation *pTemplate =
			CAnimManager::Instance()->GetAnimAssociation((AssocGroupId)group, (AnimationId)anim);
		if (pPed->CanPlayAnim(pTemplate)) {
			uint32 partial = pTemplate->HasFlag(ASSOC_PARTIAL);
			bool bPartial = partial != 0;
			pTemplate->flags |= ASSOC_PARTIAL;
			CAnimBlendAssociation *pAnim =
				pPed->BlendAnimation(pPed->GetClump(), (AssocGroupId)group, (AnimationId)anim, delta);
			if (!bPartial)
				pTemplate->flags &= ~ASSOC_PARTIAL;
			pAnim->flags |= ASSOC_SCRIPTED;
			UpdateCompareFlag(true);
		} else
			UpdateCompareFlag(false);
	}
	return 0;
}

// 42B GET_CHAR_ANIM_GROUP
// name: Sanny Builder library
int32
CRunningScript::CommandGetAnimGroupFromChar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pPed->m_animGroup;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 443 REQUEST_ANIM_GROUP: the block of an animation group
// name: Sanny Builder library
int32
CRunningScript::CommandRequestAnims(int32 command)
{
	CollectParameters(&m_nIp, 1);
	const char *name = CAnimManager::Instance()->data->assocDefinitions[ScriptParams[0]].blockName;
	int32 block = CAnimManager::Instance()->GetAnimationBlockIndex(name);
	if (m_bIsMissionScript)
		CStreaming::RequestAnim(block, STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_DEPENDENCY);
	else
		CStreaming::RequestAnim(block, STREAMFLAGS_AMBIENT_SCRIPT_OWNED | STREAMFLAGS_DEPENDENCY);
	return 0;
}

// 444 REMOVE_ANIM_GROUP: and what the peds still play of it
// name: Sanny Builder library
int32
CRunningScript::CommandRemoveAnims(int32 command)
{
	CollectParameters(&m_nIp, 1);
	const char *name = CAnimManager::Instance()->data->assocDefinitions[ScriptParams[0]].blockName;
	int32 block = CAnimManager::Instance()->GetAnimationBlockIndex(name);
	CPedPool *pPool = CPools::GetPedPool();
	for (int32 i = 0; i < pPool->GetSize(); i++) {
		CPed *pPed = pPool->GetSlot(i);
		if (pPed == nil)
			continue;
		CAnimBlendAssociation *pAnim = RslAnimBlendElementGroupGetFirstAssociation(pPed->GetClump());
		while (pAnim) {
			CAnimBlendAssociation *pScriptAnim = nil;
			if (pAnim)
				pScriptAnim = pAnim->flags & ASSOC_SCRIPTED ? pAnim : nil;
			pAnim = pAnim->next;
			if (pScriptAnim)
				delete pScriptAnim;
		}
	}
	if (m_bIsMissionScript)
		CStreaming::SetMissionDoesntRequireAnim(block);
	else
		CStreaming::SetAmbientMissionDoesntRequireAnim(block);
	return 0;
}

// 445 HAS_ANIM_GROUP_LOADED
// name: Sanny Builder library
int32
CRunningScript::CommandHaveAnimsLoaded(int32 command)
{
	CollectParameters(&m_nIp, 1);
	const char *name = CAnimManager::Instance()->data->assocDefinitions[ScriptParams[0]].blockName;
	int32 block = CAnimManager::Instance()->GetAnimationBlockIndex(name);
	UpdateCompareFlag(CStreaming::HasAnimLoaded(block));
	return 0;
}

// 485 IS_CHAR_PLAYING_ANIM
int32
CRunningScript::CommandIsCharPlayingAnim(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->GetAnimAssociation(pPed->GetClump(), ScriptParams[1]))
		UpdateCompareFlag(true);
	else
		UpdateCompareFlag(false);
	return 0;
}

// 523 ADD_CHAR_ANIM
// name: Sanny Builder library
int32
CRunningScript::CommandPlayCharAnimSecondary(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CAnimBlendAssociation *pAnim =
		pPed->AddAnimation(pPed->GetClump(), (AssocGroupId)ScriptParams[1], (AnimationId)ScriptParams[2]);
	pAnim->flags |= ASSOC_SCRIPTED;
	return 0;
}

// 526 SET_CHAR_ANIMS_BLEND_DELTA: of all animations started by the script; they end with it
// name: Sanny Builder library
int32
CRunningScript::CommandSetCharAnimBlendDeltaForAllScriptedAnims(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CAnimBlendAssociation *pAnim = (CAnimBlendAssociation *)RslElementGroupGetAnimBlend(pPed->GetClump())->link.next;
	float delta = GET_FLOAT_PARAM(1);
	while (pAnim) {
		if (pAnim->flags & ASSOC_SCRIPTED) {
			pAnim->flags |= ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE;
			pAnim->blendDelta = delta;
		}
		pAnim = pAnim->next;
	}
	return 0;
}

// 528 SET_CHAR_ANIM_BLEND_DELTA
int32
CRunningScript::CommandSetCharAnimBlendDelta(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	float delta = GET_FLOAT_PARAM(2);
	CAnimBlendAssociation *pAnim = pPed->GetAnimAssociation(pPed->GetClump(), ScriptParams[1]);
	if (pAnim) {
		pAnim->blendDelta = delta;
		pAnim->flags |= ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE;
	}
	return 0;
}

// 529 GET_CHAR_ANIM_CURRENT_TIME
int32
CRunningScript::CommandGetCharAnimCurrentTime(int32 command)
{
	float time = -1.0f;
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CAnimBlendAssociation *pAnim = pPed->GetAnimAssociation(pPed->GetClump(), ScriptParams[1]);
	if (pAnim)
		time = pAnim->currentTime;
	ScriptParams[0] = *(int32 *)&time;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 52A SET_CHAR_ANIM_CURRENT_TIME
int32
CRunningScript::CommandSetCharAnimCurrentTime(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	float time = GET_FLOAT_PARAM(2);
	CAnimBlendAssociation *pAnim = pPed->GetAnimAssociation(pPed->GetClump(), ScriptParams[1]);
	if (pAnim)
		pAnim->SetCurrentTime(time);
	return 0;
}
