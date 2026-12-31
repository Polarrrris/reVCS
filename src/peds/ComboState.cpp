// cPedFight: the states of a fight (new in VCS, 0x120CE8 to 0x126643): which move follows which, the phases of a move,
// partial animations, holding the opponent, sounds, blood and the camera. The original called this file
// peds/combat/combostate.cpp; the names of functions and members are ours, there is no older version of it
#include "pedfight.h"
#include "animation.h"
#include "modelinfo.h"
#include "tempcolmodels.h"
#include "world.h"
#include "general.h"
#include "timer.h"
#include "camera.h"
#include "darkel.h"
#include "stats.h"
#include "dmaudio.h"
#include "particle.h"
#include "glass.h"
#include "netped.h"
#include "game.h"
#include "collision.h"

#define ASSOC_HIDDEN_BY_PARTIAL 0x80000 // a partial animation of its own plays over this one

extern const float gfHoldDistance; // 0x4AC864, PedFight.cpp
int32 GetDirection(const CMatrix &matrix, const CVector &dir); // 0x3561C0, eFightDir
void FightAnimCB(CAnimBlendAssociation *assoc, void *arg); // 0x1D6D48

bool
CheckDirection(int32 dir, int32 condition)
{
	switch (condition) {
	case FIGHTDIR_FRONT: return dir == FIGHTDIR_FRONT;
	case FIGHTDIR_BEHIND: return dir == FIGHTDIR_BEHIND;
	case FIGHTDIR_LEFT: return dir == FIGHTDIR_LEFT;
	case FIGHTDIR_RIGHT: return dir == FIGHTDIR_RIGHT;
	case 5: return dir != FIGHTDIR_BEHIND;
	default: return false;
	}
}

sFightMoveWeapon *
sFightMove::GetWeapon(CPed *ped)
{
	return GetWeapon(ped->GetWeapon()->m_eWeaponType);
}

sFightMoveWeapon *
sFightMove::GetWeapon(eWeaponType type)
{
	uint64 bit = (uint64)1 << type;
	for (int32 i = 0; i < m_numWeapons; i++)
		if (m_weapons[i].m_weapons & bit)
			return &m_weapons[i];
	return &m_weapons[0];
}

cPedFight::cPedFight()
	: m_energy(0.0f), m_assoc(nil), m_move(0), bPastHalf(false), bIsHeld(false), bIsHolding(false),
	  bLosesOpponentAfterMove(false), bWasPushed(false), bUnk08_13(false), bUnk08_14(false), bSoundPlayed(false),
	  bLooking(false), m_combo(0), m_keys(0), m_opponent(nil), m_phase(0), m_next(nil)
{
	m_hits.reserve(7);
}

void
cPedFight::CheckPed(CPed *ped)
{
	PedState state = ped->GetPedState();
	bool stop = false;
	if (ped->GetIsInWater()) {
		if (state == PED_FIGHT)
			ped->SetIdle();
		stop = true;
	} else if (!bIsHolding && !bIsHeld) {
		if (ped->bIsDucking)
			stop = true;
		else if (ped->bIsInTheAir || ped->bIsLanding) {
			if (!m_assoc || !ped->IsPlayingAirAnim())
				stop = true;
		}
	}
	if (ped->IsLyingOnGround()) {
		SetOpponent(ped, nil, true);
		SetSpecialMove(SPECIALMOVE_FALL, ped, true);
		return;
	}
	if (GetMove() == gpFightMoves->m_special[SPECIALMOVE_FALL])
		stop = true;
	if (stop) {
		SetOpponent(ped, nil, true);
		SetSpecialMove(SPECIALMOVE_IDLE, ped, true);
		return;
	}
	switch (state) {
	case PED_FLEE_POS:
	case PED_FLEE_ENTITY:
		if (m_opponent && ped->GetObjective() != OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE &&
			ped->GetObjective() != OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE &&
			ped->GetObjective() != OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS && ped->GetObjective() != OBJECTIVE_FLEE_CAR) {
			ped->SetStoredObjective();
			ped->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, m_opponent);
			ped->bUsePedNodeSeek = false;
		}
		SetOpponent(ped, nil, true);
		SetSpecialMove(SPECIALMOVE_FLEE, ped, true);
		return;
	case PED_DEAD:
		SetOpponent(ped, nil, true);
		SetSpecialMove(SPECIALMOVE_DEAD, ped, true);
		ped->bIsInTheAir = false;
		return;
	case PED_DIE:
		if (bIsHolding)
			EndHold(ped, true);
		SetOpponent(ped, nil, true);
		SetSpecialMove(SPECIALMOVE_DIE, ped, true);
		ped->bIsInTheAir = false;
		return;
	case PED_FALL:
	case PED_GETUP: SetSpecialMove(SPECIALMOVE_IDLE, ped, false); return;
	case PED_IDLE:
	case PED_CPR:
		if (!m_opponent) {
			if (GetFightMove().GetNeedsOpponent())
				SetSpecialMove(SPECIALMOVE_IDLE, ped, false);
		} else if (m_opponent->IsPed() && !((CPed *)m_opponent)->IsPlayer() &&
			((CPed *)m_opponent)->GetPedState() == PED_DEAD) {
			if (GetFightMove().GetNeedsOpponent()) {
				SetOpponent(ped, nil, true);
				SetSpecialMove(SPECIALMOVE_IDLE, ped, true);
			}
		}
		return;
	case PED_ATTACK:
	case PED_FIGHT:
	case PED_LOOK_ENTITY:
	case PED_LOOK_HEADING: return;
	default:
		SetOpponent(ped, nil, true);
		SetSpecialMove(SPECIALMOVE_IDLE, ped, false);
		return;
	}
}

void
cPedFight::PlayPartial(CPed *ped, CAnimBlendAssociation *assoc)
{
	CAnimBlendAssociation *partial = ped->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_FIGHT_IDLE_PARTIAL);
	partial->blendAmount = 0.00001f;
	partial->flags |= 0x10000 | ASSOC_FADEOUTWHENDONE | ASSOC_DELETEFADEDOUT | ASSOC_REPEAT;
	partial->SetCurrentTime(0.0f);
	partial->blendDelta = 0.0f;
	partial->speed = 1.0f;
	partial->flags |= ASSOC_RUNNING;
	assoc->flags |= ASSOC_HIDDEN_BY_PARTIAL;
}

bool
cPedFight::DoSpecialMove(CPed *ped, sFightPhase *phase)
{
	if (m_move == gpFightMoves->m_special[SPECIALMOVE_IDLE] ||
		(m_move == gpFightMoves->m_special[SPECIALMOVE_IDLE2] && ped->IsPed() && ped->IsPlayer() &&
			!((CPlayerPed *)ped)->unk_23ad18()))
		return true;
	if (m_move == gpFightMoves->m_special[SPECIALMOVE_FLEE]) {
		ped->StopFight(m_opponent);
		return true;
	}
	if (m_move == gpFightMoves->m_special[SPECIALMOVE_FALL])
		return true;
	uint8 move = m_move;
	if (move == gpFightMoves->m_special[SPECIALMOVE_DIE]) {
		if (ped->DyingOrDead())
			return true;
		if (!phase) {
			ped->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f, false);
			return true;
		}
		CStats::AnotherNeckSnap();
		CDarkel::RegisterKillByPlayer(ped, WEAPONTYPE_NECK_SNAP, false);
		ped->RegisterAttack(WEAPONTYPE_NECK_SNAP, m_opponent);
		CAnimBlendAssociation *assoc = ped->SetDie((AnimationId)phase->m_anim, 4.0f, 1.0f, phase->m_group);
		if (assoc->flags & ASSOC_PARTIAL && IsBusy(ped))
			PlayPartial(ped, assoc);
		return true;
	}
	if (move == gpFightMoves->m_special[SPECIALMOVE_DEAD]) {
		if (!ped->IsDead())
			ped->SetDead();
		return true;
	}
	return false;
}

extern bool4 gbSlowFights;

float
cPedFight::GetPhaseSpeed(CPed *ped)
{
	sFightMove *move = gpFightMoves->GetMove(m_move);
	sFightPhase *phase = &move->GetWeapon(ped)->m_phases[m_phase];
	float low = phase->m_speedLow / 127.0f;
	float high = phase->m_speedHigh / 127.0f;
	float energy = m_energy / 255.0f;
	float speed = (high - low) * energy + low;
	if (gbSlowFights && move->bCanBeSlowed)
		speed = 0.1f;
	return speed;
}

sFightPhase *
cPedFight::ChoosePhase(CPed *ped, int32 *index, uint8 move, int32 *pDir)
{
	sFightMoveWeapon *weapon = gpFightMoves->GetMove(move)->GetWeapon(ped);
	int32 dir = FIGHTDIR_ANY;
	if (pDir)
		dir = *pDir;
	else if (m_opponent) {
		CVector dist = ped->GetPosition() - m_opponent->GetPosition();
		dir = GetDirection(*m_opponent, dist);
	}
	return weapon->ChoosePhase(dir, index);
}

void
cPedFight::StopPartial(CPed *ped)
{
	for (CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetFirstAssociation(ped->GetClump()); assoc;
		assoc = assoc->next) {
		if (!(assoc->flags & ASSOC_PARTIAL) && assoc->GetAnimId() == ANIM_STD_FIGHT_IDLE_PARTIAL) {
			assoc->blendDelta = -1000.0f;
			break;
		}
	}
}

bool
cPedFight::StartPhase(CPed *ped, sFightPhase *phase, bool partial, int32 index, int32 *dir)
{
	ClearHits();
	sFightMove *move = gpFightMoves->GetMove(m_move);
	move->GetWeapon(ped);
	if (DoSpecialMove(ped, phase))
		return false;
	m_phase = index;
	CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType);
	RslElementGroup *clump = ped->GetClump();
	CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetAssociation(clump, phase->m_anim);
	if (assoc && assoc->flags & ASSOC_HIDDEN_BY_PARTIAL) {
		StopPartial(ped);
		assoc->flags &= ~ASSOC_HIDDEN_BY_PARTIAL;
		assoc->blendDelta = -1000.0f;
	}
	for (assoc = RslAnimBlendElementGroupGetFirstAssociation(clump); assoc; assoc = assoc->next) {
		if (assoc->flags & ASSOC_PARTIAL) {
			if (assoc->flags & ASSOC_HIDDEN_BY_PARTIAL) {
				StopPartial(ped);
				assoc->flags &= ~ASSOC_HIDDEN_BY_PARTIAL;
			}
			assoc->blendDelta = -1000.0f;
		}
	}
	m_assoc = ped->BlendAnimation(clump, (AssocGroupId)phase->m_group, (AnimationId)phase->m_anim, move->m_blendSpeed);
	m_assoc->flags |= 0x10000;
	if (m_assoc->flags & ASSOC_PARTIAL) {
		if (partial) {
			m_assoc->blendDelta = 0.0f;
			m_assoc->blendAmount = 1.0f;
			PlayPartial(ped, m_assoc);
		}
	}
	m_assoc->flags &= ~ASSOC_FADEOUTWHENDONE;
	m_assoc->flags |= ASSOC_DELETEFADEDOUT;
	m_assoc->SetFinishCallback(FightAnimCB, ped);
	m_assoc->flags &= ~ASSOC_REPEAT;
	m_assoc->SetCurrentTime(0.0f);
	m_assoc->flags |= ASSOC_RUNNING;
	m_assoc->speed = GetPhaseSpeed(ped);
	bool stop = true;
	if (ped->IsPlayer() && !((CPlayerPed *)ped)->unk_23ad18())
		stop = false;
	if (stop) {
		ped->SetMoveState(PEDMOVE_NONE);
		ped->SetMoveAnim();
	}
	bPastHalf = false;
	return true;
}

static inline bool
IsPossible(const sFightPhase &phase, uint8 dir)
{
	if (phase.m_dir != FIGHTDIR_ANY && dir != FIGHTDIR_ANY) {
		if (CheckDirection(dir, phase.m_dir))
			return true;
		return false;
	}
	return true;
}

sFightPhase *
sFightMoveWeapon::ChoosePhase(uint8 dir, int32 *index)
{
	_STL::vector<int32> list;
	int32 num = 0;
	for (int32 pass = 0; pass < 2; pass++) {
		for (int32 i = 0; i < m_numPhases; i++) {
			if (IsPossible(m_phases[i], dir)) {
				list.push_back(i);
				num++;
			}
		}
		if (num > 0) {
			*index = list[CGeneral::GetRandomNumber() % num];
			return &m_phases[*index];
		}
		dir = FIGHTDIR_ANY;
	}
	return nil;
}

bool
cPedFight::StartMove(uint8 move, CPed *ped, int32 dir, bool unk1, CPed *attacker, bool unk2)
{
	if (m_opponent && m_opponent->IsPed() && gpFightMoves->GetMove(m_move)->m_opponentMove != 0xFF) {
		CPed *opponent = (CPed *)m_opponent;
		cPedFight *fight = GetFight(opponent);
		bool ok;
		if (bIsHolding && !CanHold(ped, opponent)) {
			EndHold(ped, false);
			ok = false;
		} else
			ok = true;
		if (ok) {
			if (fight->GetMove() == gpFightMoves->GetMove(m_move)->m_opponentMove)
				ok = false;
			if (ok)
				fight->StartMove(
					gpFightMoves->GetMove(m_move)->m_opponentMove, opponent, FIGHTDIR_ANY, true, ped, false);
		}
	}
	return true;
}

void
cPedFight::SetOpponent(CPed *ped, CEntity *opponent, bool now)
{
	if (m_opponent == opponent && !bLosesOpponentAfterMove)
		return;
	if (!opponent && !now) {
		bLosesOpponentAfterMove = true;
		return;
	}
	if (opponent && !now) {
		bLosesOpponentAfterMove = false;
		if (m_opponent == opponent)
			return;
	}
	EndHolds(ped, true);
	if (m_opponent)
		m_opponent->CleanUpOldReference(&m_opponent);
	m_opponent = opponent;
	if (opponent)
		opponent->RegisterReference(&m_opponent);
}

float
cPedFight::GetProgress(CPed *ped)
{
	CAnimBlendAssociation *assoc;
	for (assoc = RslAnimBlendElementGroupGetFirstAssociation(ped->GetClump()); assoc; assoc = assoc->next)
		if (assoc == m_assoc)
			break;
	if (!assoc) {
		if (!m_assoc)
			return (CTimer::GetFrameCounter() % 31) / 30.0f;
		m_assoc = nil;
		return 1.0f;
	}
	return m_assoc->GetProgress();
}

uint8
cPedFight::ChooseMove(CPed *ped, uint8 oldMove, uint8 move, bool unk)
{
	uint8 idle = gpFightMoves->m_special[SPECIALMOVE_IDLE];
	uint8 idle2 = gpFightMoves->m_special[SPECIALMOVE_IDLE2];
	if (m_opponent && ped->GetPedState() == PED_FIGHT && (ped->GetObjective() != OBJECTIVE_NONE || ped->IsPlayer())) {
		if (unk && move == idle)
			move = idle2;
	} else if (move == idle2 && oldMove != idle)
		move = idle;
	if (gpFightMoves->GetMove(move)->bIsDeath)
		move = gpFightMoves->m_special[SPECIALMOVE_DIE];
	return move;
}

uint8
cPedFight::PrepareMove(CPed *ped, uint8 oldMove, uint8 newMove, bool unk1, CPed *attacker)
{
	uint8 move = ChooseMove(ped, oldMove, newMove, unk1);
	if (move == gpFightMoves->m_special[SPECIALMOVE_IDLE] && !ped->IsPlayer()) {
		if (ped->GetObjective() != OBJECTIVE_KILL_CHAR_ON_FOOT &&
			ped->GetObjective() != OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE &&
			ped->GetObjective() != OBJECTIVE_DESTROY_OBJECT && ped->GetObjective() != OBJECTIVE_DESTROY_CAR &&
			ped->GetPedState() == PED_FIGHT) {
			ped->SetIdle();
			SetOpponent(ped, nil, false);
		}
	}
	sFightMove *pOld = gpFightMoves->GetMove(oldMove);
	sFightMove *pMove = gpFightMoves->GetMove(move);
	if (pOld->GetHold() && !pMove->GetHold() && bIsHolding) {
		if (bLosesOpponentAfterMove && !attacker)
			EndHold(ped, true);
		else
			EndHold(ped, false);
	}
	if (bLosesOpponentAfterMove && !attacker) {
		SetOpponent(ped, nil, true);
		bLosesOpponentAfterMove = false;
	}
	if (oldMove != move && (!pMove->bKeepsCombo || !pOld->bKeepsCombo))
		m_combo = 0;
	else if (m_combo < 15)
		m_combo++;
	return move;
}

void
cPedFight::PlaceOpponent(CPed *ped)
{
	sFightMove *move = gpFightMoves->GetMove(m_move);
	if (m_opponent && move->m_opponentPos != CVector(0.0f, 0.0f, 0.0f)) {
		//! MAYBE: opponent, offset, force and holding as variables are needed for the match
		CEntity *opponent = m_opponent;
		opponent->SetHeading(ped->GetHeading() + PI);
		CVector offset = Multiply3x3(*m_opponent, move->m_opponentPos);
		offset = ped->GetPosition() - offset;
		m_opponent->SetPosition(offset);
	}
	if (m_opponent && move->m_push != CVector(0.0f, 0.0f, 0.0f) && move->GetPush()) {
		if (m_opponent->IsPed()) {
			((CPed *)m_opponent)->bIsStanding = false;
			bWasPushed = true;
		}
		CVector force = move->m_push;
		force = Multiply3x3(*ped, force);
		((CPhysical *)m_opponent)->ApplyMoveForce(force);
	}
	if (!bIsHeld && ped->m_attachedTo && ped->m_attachedTo->IsPed())
		ped->m_attachedTo = nil;
	if (!ped->GetIsInWater()) {
		// new in VCS: a third collision model for two peds
		bool holding = bIsHolding;
		if (holding &&
			CModelInfo::ms_modelInfoPtrs[ped->GetModelIndex()]->GetColModel() != &gpTempColModels->ms_colModelBBox + 2)
			CModelInfo::GetModelInfo(ped->GetModelIndex())->SetColModel(&gpTempColModels->ms_colModelBBox + 2);
		else if (!bIsHolding &&
			CModelInfo::ms_modelInfoPtrs[ped->GetModelIndex()]->GetColModel() != &gpTempColModels->ms_colModelPed1)
			CModelInfo::GetModelInfo(ped->GetModelIndex())->SetColModel(&gpTempColModels->ms_colModelPed1);
	}
}

CVector
cPedFight::FindCameraPos(CPed *ped, const CVector &target)
{
	CVector pedPos = ped->GetPosition();
	CVector dir = target - pedPos;
	dir.Normalise();
	CVector side = CrossProduct(dir, CVector(0.0f, 0.0f, 1.0f));
	//! MAYBE: a variable of its own is needed for the match
	float tanHalfFov = 0.577f;
	float dist = dir.Magnitude() * 1.5f / tanHalfFov;
	if (DotProduct(TheCamera.GetRight(), target - TheCamera.GetPosition()) > 0.0f)
		side = -side;
	CVector pos = side * dist + dir * 0.5f + pedPos;
	if (!CWorld::GetIsLineOfSightClear(pos, target, true, true, false, true, true, false) ||
		!CWorld::GetIsLineOfSightClear(pos, pedPos, true, true, false, true, true, false))
		pos = -side * dist + dir * 0.5f + pedPos;
	pos.z += CModelInfo::ms_modelInfoPtrs[ped->GetModelIndex()]->GetColModel()->boundingSphere.radius;
	return pos;
}

void
cPedFight::SetCameraToOpponent(CPed *ped, const CVector &target)
{
	CVector pos = FindCameraPos(ped, target);
	TheCamera.SetCamPositionForFixedMode(pos, CVector(0.0f, 0.0f, 1.0f));
	TheCamera.TakeControl(m_opponent, 15, 2, 2);
	gpFightMoves->SetCameraEntity(ped);
}

void
cPedFight::SetCameraToPed(CPed *ped, const CVector &target)
{
	CVector pos = FindCameraPos(ped, target);
	TheCamera.SetCamPositionForFixedMode(pos, CVector(0.0f, 0.0f, 1.0f));
	TheCamera.TakeControl(ped, CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_FIGHT);
	gpFightMoves->SetCameraEntity(ped);
}

void
cPedFight::DoCameraEffect(CPed *ped, uint32 effect)
{
	if (TheCamera.WhoIsInControlOfTheCamera != CAMCONTROL_GAME)
		return;
	CVector pos;
	if (m_opponent) {
		if (m_opponent->IsPed() && !((CPed *)m_opponent)->IsPlayer() && !ped->IsPlayer())
			return;
		pos = m_opponent->GetPosition();
	} else {
		if (!ped->IsPlayer())
			return;
		pos = ped->GetPosition();
		pos.y += 0.01f;
	}
	switch (effect) {
	case FIGHTCAM_NONE: break;
	case FIGHTCAM_SHAKE_STRONG: TheCamera.CamShake(0.15f, pos.x, pos.y, pos.z); break;
	case FIGHTCAM_SHAKE: TheCamera.CamShake(0.05f, pos.x, pos.y, pos.z); break;
	case FIGHTCAM_OPPONENT: SetCameraToOpponent(ped, pos); break;
	case FIGHTCAM_PED: SetCameraToPed(ped, pos); break;
	}
}

void
cPedFight::Release(CPed *ped)
{
	RestoreCamera(ped);
	if (bIsHolding)
		EndHold(ped, false);
	if (bIsHeld) {
		CPed *opponent = (CPed *)m_opponent;
		if (opponent && opponent->IsPed())
			GetFight(opponent)->EndHold(opponent, false);
	}
}

void
cPedFight::RestoreCamera(CPed *ped)
{
	if (gpFightMoves->m_cameraEntity == ped && !GetFightMove().bKeepCamera &&
		TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_FIGHT) {
		TheCamera.Restore();
		gpFightMoves->SetCameraEntity(nil);
	}
}

// The fight indicator (0x122FC0 to 0x123238): nothing calls it, and the function that draws one shape is empty

void
DrawFightShape(float x, int32 shape, float y, float w, float h, const RslRGBA *colour)
{
}

// Goes along the line in steps of two radii; the points are not used
void
DrawFightLine(const CVector2D &from, const CVector2D &to, float radius, const RslRGBA *colour)
{
	CVector2D dir = to - from;
	float lengthSqr = dir.MagnitudeSqr();
	float length = sqrtf(lengthSqr);
	int32 num = length / (2.0f * radius);
	if (lengthSqr <= 0.0f)
		dir.x = 1.0f;
	else
		dir *= 1.0f / length;
	CVector2D pos = from;
	for (int32 i = 0; i < num; i++) {
		CVector2D centre = pos + dir;
		pos += dir * 2.0f;
	}
}

void
DrawFightMove(uint16 move, float x, float y, float w, float h, const RslRGBA *colour)
{
	switch (move) {
	case 4: {
		CVector2D from(x, y), to(x, y + w);
		DrawFightLine(from, to, 1.0f, colour);
		DrawFightShape(x, 1, y, w, h, colour);
		break;
	}
	case 0: DrawFightShape(x, 1, y, w, h, colour); break;
	case 1: DrawFightShape(x, 3, y, w, h, colour); break;
	case 2: DrawFightShape(x, 5, y, w, h, colour); break;
	case 3: DrawFightShape(x, 7, y, w, h, colour); break;
	case 7: {
		DrawFightShape(x, 5, y, w, h, colour);
		CVector2D from(x + h, y), to(x + h, y + w);
		DrawFightLine(from, to, 1.0f, colour);
		break;
	}
	}
}

// Data that other files use (values and addresses from the original program)
sFightMoves *gpFightMoves = nil; // 0x481960, set by LoadResourceImage
void
cPedFight::ClearAnim()
{
	m_assoc = nil;
}

bool
cPedFight::TurnTo(CPed *ped, const CVector &target, int32 mode)
{
	if (mode == 5 || bIsHolding || bIsHeld) {
		if (bLooking) {
			ped->ClearLookFlag();
			bLooking = false;
		} else
			return true;
	} else {
		CVector dir;
		if (mode & 1)
			dir = ped->GetPosition() - target;
		else
			dir = target - ped->GetPosition();
		dir.z = 0.0f;
		dir.Normalise();
		float heading;
		if (dir.x > 0.0f)
			heading = -Acos(dir.y);
		else
			heading = Acos(dir.y);
		if (mode & 2) {
			ped->m_fRotationCur = heading;
			ped->m_fRotationDest = heading;
			ped->ClearLookFlag();
			bLooking = true;
		} else {
			float diff = CGeneral::LimitRadianAngle(heading - CGeneral::LimitRadianAngle(ped->m_fRotationCur));
			float maxDiff = CTimer::GetTimeStep() * (PI * 0.015f);
			if (diff < 0.0f) {
				if (diff < -maxDiff)
					diff = -maxDiff;
			} else if (diff > maxDiff)
				diff = maxDiff;
			diff = CGeneral::LimitRadianAngle(ped->m_fRotationCur + diff);
			ped->m_fRotationDest = heading;
			ped->m_fRotationCur = diff;
			ped->ClearLookFlag();
			bLooking = true;
		}
	}
	return true;
}

int32
sFightMoves::GetWalkKind(int32 move)
{
	if (m_special[SPECIALMOVE_LEFT] == move)
		return 3;
	if (m_special[SPECIALMOVE_RIGHT] == move)
		return 4;
	if (m_special[SPECIALMOVE_FORWARD] == move)
		return 1;
	if (m_special[SPECIALMOVE_BACKWARD] == move)
		return 2;
	return 0;
}

bool
sFightMoves::IsIdle(CPed *ped)
{
	bool result = false;
	cPedFight *fight = GetFight(ped);
	if (IsSpecial(SPECIALMOVE_IDLE, fight->GetMove()) || IsSpecial(SPECIALMOVE_IDLE2, fight->GetMove()))
		result = true;
	return result;
}

bool
cPedFight::UseEnergy(float energy)
{
	float left = m_energy / 255.0f;
	left -= energy;
	if (left < 0.0f)
		left = 0.0f;
	m_energy = left * 255.0f;
	return m_energy == 0.0f;
}

void
cPedFight::RecoverEnergy(CPed *ped)
{
	float gain;
	if (GetFightMove().GetWeapon(ped)->m_energy > 0.0f)
		gain = 0.0f;
	else
		gain = CTimer::GetTimeStep() * 0.005f;
	float energy = m_energy / 255.0f + gain;
	if (energy > 1.0f)
		energy = 1.0f;
	m_energy = energy * 255.0f;
}

bool
cPedFight::PassesHalf(float progress)
{
	bool result;
	if (bPastHalf && (progress >= 1.0f || progress <= 0.5f))
		result = true;
	else
		result = false;
	if (progress > 0.5f)
		bPastHalf = true;
	else
		bPastHalf = false;
	return result;
}

static inline CVector
Rotate2D(const CMatrix &m, float x, float y)
{
	CVector out(m.rx * x + m.fx * y, m.ry * x + m.fy * y, m.rz * x + m.fz * y);
	return out;
}

void
cPedFight::Walk(CPed *ped, float x, float y)
{
	float part = GetFightMove().m_walkForce / 255.0f;
	float force = part * 10.0f;
	if (force > 0.0f) {
		float length = x * x + y * y;
		if (length > 1.0f) {
			length = RecipSqrt(length);
			x *= length;
			y *= length;
			length = 1.0f;
		} else
			length = Sqrt(length);
		if (length > 0.0f) {
			CVector move;
			move = Rotate2D(*ped, x * force, y * force);
			bool ok = true;
			if (ped->bHasMovementZone && ped->bStoppedByMovementZone) {
				CVector out =
					ClampToArea(ped->GetPosition(), ped->GetPosition() + move * 100.0f, ped->m_areaMin, ped->m_areaMax);
				CVector dist = out - ped->GetPosition();
				if (dist.MagnitudeSqr() < 0.25f)
					ok = false;
			}
			if (m_opponent && m_opponent->IsPed()) {
				CVector dist = m_opponent->GetPosition() - ped->GetPosition();
				if (dist.MagnitudeSqr() < SQR(gfHoldDistance) && DotProduct(move, dist) >= 0.0f)
					ok = false;
			}
			if (ok)
				ped->ApplyMoveForce(move);
			else
				length = 0.1f;
		}
		if (gpFightMoves->GetWalkKind(GetMove()) && GetProgress(ped) < 1.0f && m_assoc)
			m_assoc->speed = GetPhaseSpeed(ped) * length;
	}
}

void
cPedFight::ProcessWalk(CPed *ped, sFightKeys *keys)
{
	if (!ped->bIsInTheAir)
		Walk(ped, keys->x, keys->y);
}

bool
cPedFight::Process(CPed *ped, float x, float y)
{
	CheckPed(ped);
	RecoverEnergy(ped);
	sFightMove *move = gpFightMoves->GetMove(GetMove());
	if (move->GetHold() && m_opponent && m_opponent->IsPed()) {
		CPed *opponent = (CPed *)m_opponent;
		if (GetFight(opponent)->bIsHeld) {
			if (CanHold(ped, opponent))
				ped->HoldPed(opponent);
		} else if (opponent->DyingOrDead()) {
			if (bIsHolding)
				EndHold(ped, false);
			SetSpecialMove(SPECIALMOVE_IDLE, ped, true);
		}
	}
	float progress = GetProgress(ped);
	if (move->GetWeapon(ped)->m_numSounds != 0 && !bSoundPlayed)
		PlaySound(ped, GetMove(), ped->GetWeapon()->m_eWeaponType, false);
	return PassesHalf(progress);
}

int32
cPedFight::CheckNextMove(sFightMove *move, int32 n, CPed *ped)
{
	CPed *opponent = nil;
	move->GetWeapon(ped);
	sFightNextMove *next = move->GetNext(n);
	sFightMove *newMove = gpFightMoves->GetMove(next->m_move);
	sFightMoveWeapon *weapon = newMove->GetWeapon(ped);
	if (m_opponent && m_opponent->IsPed())
		opponent = (CPed *)m_opponent;
	if (ped->GetIsInWater() && n != 0 && next->m_move != gpFightMoves->m_special[SPECIALMOVE_IDLE])
		return 14;
	if (newMove->GetNeedsOpponent() && !m_opponent)
		return 9;
	uint64 bit = ped->GetWeaponBit();
	if (m_energy / 255.0f < weapon->m_energy)
		return 3;
	if (n == 0)
		return 0;
	if (!(next->m_weapons & bit))
		return 4;
	if (m_opponent) {
		if (next->m_dir != FIGHTDIR_ANY) {
			CVector dist = ped->GetPosition() - m_opponent->GetPosition();
			int32 dir = GetDirection(*m_opponent, dist);
			if (dir != FIGHTDIR_ANY && !CheckDirection(dir, next->m_dir))
				return 5;
		}
		if (bit & 0xFFFF80000ULL && !GetFightMove().bCannotBeInterrupted && !ped->IsPointBlankRange((CPed *)m_opponent))
			return 12;
	} else if (next->m_dir != FIGHTDIR_ANY)
		return 5;
	if (opponent) {
		if (!next->CheckOpponent(GetFight(opponent)))
			return 6;
		if (opponent->unk_219d80())
			return 0;
		if (gpFightMoves->IsInGroup(0, GetFight(opponent)->GetMove()) && (float)weapon->m_damage > 0.0f)
			return 8;
	} else if (next->m_opponentMove != 0xFF)
		return 6;
	return 0;
}

bool
sFightNextMove::CheckOpponent(cPedFight *fight)
{
	if (m_opponentMove == 0xFF)
		return true;
	int32 move = fight->GetMove();
	if (m_opponentMove < 0xF0) {
		if (bOtherMove)
			return move != m_opponentMove;
		return move == m_opponentMove;
	}
	int32 group = m_opponentMove - 0xF0;
	if (gpFightMoves->IsInGroup(group, move))
		return !bOtherMove;
	return bOtherMove;
}

bool
sFightNextMove::IsOpponentGroup(int32 group)
{
	if (bOtherMove)
		return group + 0xF0 != m_opponentMove;
	return group + 0xF0 == m_opponentMove;
}

bool
sFightMoves::IsInGroup(int32 group, int32 move)
{
	uint8 *list = m_groups[group];
	while (*list != 0xFF) {
		if (*list == move)
			return true;
		list++;
	}
	return false;
}

uint8
sFightAnims::GetBone(uint8 group, uint16 anim)
{
	for (int32 i = 0; i < m_num; i++)
		if (group == m_anims[i].m_group && anim == m_anims[i].m_anim)
			return m_anims[i].m_bone;
	return 0;
}

sFightAnim *
sFightAnims::Find(uint8 group, uint16 anim)
{
	for (int32 i = 0; i < m_num; i++)
		if (group == m_anims[i].m_group && anim == m_anims[i].m_anim)
			return &m_anims[i];
	return nil;
}

int32
sFightAnims::GetOnlyOpponent(uint8 group, uint16 anim)
{
	for (int32 i = 0; i < m_num; i++)
		if (group == m_anims[i].m_group && anim == m_anims[i].m_anim)
			return m_anims[i].m_onlyOpponent;
	return 0;
}

float
sFightAnims::GetReach(uint8 group, uint16 anim)
{
	for (int32 i = 0; i < m_num; i++)
		if (group == m_anims[i].m_group && anim == m_anims[i].m_anim)
			return m_anims[i].m_reach;
	return 0.0f;
}

float
sFightAnims::GetRadius(uint8 group, uint16 anim)
{
	for (int32 i = 0; i < m_num; i++)
		if (group == m_anims[i].m_group && anim == m_anims[i].m_anim)
			return m_anims[i].m_radius;
	return 0.3f;
}

bool
sFightMoves::IsMelee(CWeapon *weapon)
{
	uint64 bit = (uint64)1 << weapon->m_eWeaponType;
	return bit & 0xFFF ? true : false;
}

bool
cPedFight::IsOutsideHitTime(CPed *ped)
{
	if (!m_assoc)
		return true;
	sFightPhase *phase = &gpFightMoves->GetMove(GetMove())->GetWeapon(ped)->m_phases[m_phase];
	int32 percent = GetProgress(ped) * 100.0f;
	if (percent >= phase->m_hitFrom && percent <= phase->m_hitTo)
		return false;
	return true;
}

sFightNextMove *
sFightMove::GetNext(int32 i)
{
	if (i < m_numNext)
		return &m_next[i];
	return &gpFightMoves->GetMove(m_parent)->m_next[i - m_numNext + 1];
}

int32
sFightMove::GetNumNext()
{
	if (m_parent == 0xFF)
		return m_numNext;
	return m_numNext + gpFightMoves->GetMove(m_parent)->m_numNext - 1;
}

bool
cPedFight::CanHold(CPed *ped, CPed *opponent)
{
	if (bIsHeld)
		return false;
	cPedFight *fight = GetFight(opponent);
	if (opponent->DyingOrDead() || ped->m_attachedTo)
		return false;
	if (opponent->m_attachedTo && opponent->m_attachedTo != ped)
		return false;
	if (fight->bIsHeld && fight->m_opponent != ped)
		return false;
	if (fight->GetFightMove().bCannotBeHit)
		return false;
	if (opponent->bCanBeHeld) // two returns: ld + andi
		return true;
	return false;
}

void
cPedFight::StartHold(CPed *ped)
{
	CPed *opponent = (CPed *)m_opponent;
	cPedFight *fight = GetFight(opponent);
	if (fight->bIsHolding)
		fight->EndHold(opponent, false);
	if (bIsHolding)
		EndHold(ped, true);
	fight->bIsHeld = true;
	bIsHolding = true;
	opponent->m_attachedTo = ped;
	fight->SetOpponent(opponent, ped, true);
	ped->HoldPed(opponent);
}

void
cPedFight::EndHold(CPed *ped, bool resetOpponent)
{
	CPed *opponent = (CPed *)m_opponent;
	cPedFight *fight = GetFight(opponent);
	fight->bIsHeld = false;
	bIsHolding = false;
	opponent->m_attachedTo = nil;
	if (GetFightMove().GetHold())
		SetSpecialMove(SPECIALMOVE_IDLE, ped, true);
	if (resetOpponent && fight->m_move != gpFightMoves->m_special[SPECIALMOVE_IDLE])
		fight->SetSpecialMove(SPECIALMOVE_IDLE, opponent, true);
}

void
cPedFight::EndHolds(CPed *ped, bool resetOpponent)
{
	if (bIsHolding)
		EndHold(ped, resetOpponent);
	if (bIsHeld) {
		CPed *opponent = (CPed *)m_opponent;
		if (opponent && opponent->IsPed() && GetFight(opponent)->bIsHolding)
			GetFight(opponent)->EndHold(opponent, false);
	}
}

void
cPedFight::SetSpecialMove(int32 special, CPed *ped, bool unk)
{
	RestoreCamera(ped);
	uint8 move = gpFightMoves->GetSpecial(special);
	if (GetMove() != move) {
		EndHolds(ped, false);
		StartMove(move, ped, 0, unk, nil, true);
		Reset();
	}
}

int32
cPedFight::GetAnswer(CPed *attacker, sFightMoveWeapon *weapon, bool strong)
{
	if (strong) {
		if (GetFight(attacker)->GetFightMove().bBlock)
			return gpFightMoves->m_special[SPECIALMOVE_BLOCKED];
		return weapon->m_answer;
	}
	return weapon->m_answerWeak;
}

void
cPedFight::GetHit(CPed *ped, sFightMove *move, eWeaponType type, int32 dir, bool strong, CPed *attacker)
{
	sFightMoveWeapon *weapon = move->GetWeapon(type);
	if (move->GetStartEffect())
		RestoreCamera(ped);
	int32 effect = move->GetHitEffect();
	if (effect)
		DoCameraEffect(ped, effect);
	int32 answer = GetAnswer(ped, weapon, strong);
	if (answer != 0xFF && !ped->DyingOrDead() && !bIsHeld)
		StartMove(answer, ped, dir, true, attacker, false);
}

extern const int32 aKeyFlags[]; // PedFightNames.cpp

bool
cPedFight::SetKey(sFightKeys *keys, int32 key, bool down)
{
	bool changed = false;
	int32 flag = aKeyFlags[key];
	if (down) {
		keys->m_held |= 1 << key;
		if (!(m_keys & flag)) {
			keys->m_pressed |= 1 << key;
			m_keys |= flag;
			changed = true;
		}
	} else {
		if (m_keys & flag) {
			keys->m_released |= 1 << key;
			changed = true;
		}
		m_keys &= ~flag;
	}
	return changed;
}

bool
cPedFight::UpdateKeys(CPed *ped, sFightKeys *keys)
{
	bool changed = false;
	bool unk = false;
	bool walks = ped->GetMoveState() >= PEDMOVE_WALK;
	bool nearVehicle = false;
	if (ped->IsPlayer()) {
		float range = 2.0f;
		CRect rect;
		const CVector &pos = ped->GetPosition();
		const CVector &forward = ped->GetForward();
		rect.left = pos.x - range;
		rect.top = pos.y - range;
		rect.right = pos.x + range;
		rect.bottom = pos.y + range;
		int32 xstart = GetSectorIndexX(rect.left);
		int32 ystart = GetSectorIndexY(rect.top);
		int32 xend = GetSectorIndexX(rect.right);
		int32 yend = GetSectorIndexY(rect.bottom);
		float rangeSq = range * range;
		for (int32 y = ystart; y <= yend && !nearVehicle; y++)
			for (int32 x = xstart; x <= xend && !nearVehicle; x++)
				for (CPtrNode *node = CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS].first; node && !nearVehicle;
					node = node->next) {
					CEntity *entity = (CEntity *)node->item;
					CVector2D dist(entity->GetPosition().x - pos.x, entity->GetPosition().y - pos.y);
					float sq = dist.MagnitudeSqr();
					if (sq > rangeSq)
						continue;
					if (sq != 0.0f)
						dist *= RecipSqrt(sq);
					else
						nearVehicle = true;
					if (DotProduct2D(dist, forward) > 0.707f)
						nearVehicle = true;
				}
	}
	bool pointBlank = false;
	CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType);
	if (ped->GetWeaponBit() & 0xFFFF80000ULL && (!ped->IsPlayer() || !((CPlayerPed *)ped)->GetFreeAim())) {
		bool isPlayer = ped->IsPlayer();
		CPed *opponent = m_opponent && m_opponent->IsPed() ? (CPed *)m_opponent : nil;
		int32 result = ped->CheckForPointBlankPeds(opponent, isPlayer);
		if (result == 0)
			;
		else if (result == 1)
			pointBlank = true;
		else if (!opponent && (ped->IsPlayer() || !ped->m_carInObjective))
			pointBlank = true;
	}
	if (ped->GetPedState() == PED_FIGHT) {
		bool ground = false;
		if (!bIsHeld) {
			if (ped->GetIsInWater())
				ground = true;
			else if (ped->m_vecMoveSpeed.z <= 0.0f) {
				float radius = ped->GetBoundRadius();
				CVector pos = ped->GetPosition();
				CColPoint point;
				CEntity *entity;
				if (CWorld::ProcessVerticalLine(
						pos, pos.z - radius * 1.25f, point, entity, true, true, false, true, false, false, nil))
					ground = true;
			}
			if (SetKey(keys, 0x15, ground) && keys->m_pressed & (1 << 0x15)) {
				ped->bIsInTheAir = false;
				changed = true;
			}
		}
		bool isFar = false, isNear = false, isVeryNear = false, isUnk = false, isDucking = false;
		if (m_opponent) {
			if (m_opponent->IsPed()) {
				CVector dist = ped->GetPosition() - m_opponent->GetPosition();
				float sq = dist.MagnitudeSqr();
				if (sq >= SQR(3.3f))
					isFar = true;
				if (sq <= SQR(3.0f))
					isNear = true;
				if (sq <= SQR(1.6f))
					isVeryNear = true;
				if (((CPed *)m_opponent)->bIsDucking)
					isDucking = true;
			}
			if (ped->IsPlayer() && ((CPlayerPed *)ped)->unk_23ad18())
				isUnk = true;
		}
		if (SetKey(keys, 0x1B, isDucking))
			changed = true;
		if (SetKey(keys, 0x16, isFar))
			changed = true;
		if (SetKey(keys, 0x17, isNear))
			changed = true;
		if (SetKey(keys, 0x18, isVeryNear))
			changed = true;
		if (SetKey(keys, 0x19, isUnk))
			changed = true;
	}
	if (m_opponent && m_opponent->IsPed() && ((CPed *)m_opponent)->unk_219d80())
		unk = true;
	if (SetKey(keys, 0xF, walks))
		changed = true;
	if (SetKey(keys, 0x1C, nearVehicle))
		changed = true;
	if (SetKey(keys, 0x1A, pointBlank))
		changed = true;
	if (SetKey(keys, 0x1D, unk))
		changed = true;
	if (SetKey(keys, 0x1E, true))
		changed = true;
	return changed;
}

void
cPedFight::AddHit(CEntity *entity)
{
	m_hits.push_back(entity);
}

bool
cPedFight::HasHit(CEntity *entity)
{
	for (uint32 i = 0; i < m_hits.size(); i++)
		if (entity == m_hits[i])
			return true;
	return false;
}

void
cPedFight::ClearHits()
{
	m_hits.clear();
}

void
cPedFight::PlaySound(CPed *ped, int32 move, eWeaponType type, bool hit)
{
	sFightMoveWeapon *weapon = gpFightMoves->GetMove(move)->GetWeapon(type);
	if (weapon->m_numSounds == 0)
		return;
	int32 num = weapon->m_numSounds;
	int32 count = 0;
	for (int32 i = 0; i < num; i++)
		if (weapon->m_sounds[i].m_hit == hit)
			count++;
	if (count == 0)
		return;
	if (hit && m_opponent && m_opponent->IsPed() && GetFight((CPed *)m_opponent)->IsBlocking()) {
		DMAudio.PlayOneShot(ped->m_audioEntityId, 0xE4, 3.0f);
		return;
	}
	count = CGeneral::GetRandomNumberInRange(0, count - 1);
	for (int32 i = 0; i < num; i++) {
		if (weapon->m_sounds[i].m_hit == hit) {
			if (count == 0) {
				base::RandomReal();
				if (hit) {
					if (weapon->m_sounds[i].m_sound != SOUND_WEAPON_CHAINSAW_ATTACK &&
						weapon->m_sounds[i].m_sound != SOUND_WEAPON_CHAINSAW_MADECONTACT)
						DMAudio.PlayOneShot(ped->m_audioEntityId, weapon->m_sounds[i].m_sound, 3.0f);
				} else if (m_assoc) {
					uint8 time = m_assoc->currentTime / m_assoc->hierarchy->totalLength * 255.0f;
					if (time >= weapon->m_sounds[i].m_time) {
						if (weapon->m_sounds[i].m_sound != SOUND_WEAPON_CHAINSAW_ATTACK &&
							weapon->m_sounds[i].m_sound != SOUND_WEAPON_CHAINSAW_MADECONTACT)
							DMAudio.PlayOneShot(ped->m_audioEntityId, weapon->m_sounds[i].m_sound, 3.0f);
						bSoundPlayed = true;
					}
				}
				return;
			}
			count--;
		}
	}
}

void
cPedFight::DoHitEffects(
	CEntity *victim, int32 move, eWeaponType type, const CVector &pos, const CVector &dir, float force)
{
	if (!CGame::nastyGame)
		return;
	int32 victimMove; // not set for any other entity
	uint8 state = 0;
	if (victim->IsPed()) {
		victimMove = ((cPedFight *)((CPed *)victim)->unk_vt74())->GetMove();
		state = ((CPed *)victim)->GetPedState();
	} else if (victim->Is7()) {
		if (((CNetPed *)victim)->m_pStates)
			state = ((CNetPed *)victim)->GetState()->m_nPedState;
		victimMove = -1;
	}
	if (state == PED_DEAD) {
		CAnimBlendAssociation *assoc;
		if (RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)victim->m_rslObject, ASSOC_FRONTAL))
			assoc = CAnimManager::Instance()->BlendAnimation(
				(RslElementGroup *)victim->m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f);
		else
			assoc = CAnimManager::Instance()->BlendAnimation(
				(RslElementGroup *)victim->m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_FLOOR, 8.0f);
		if (assoc) {
			assoc->SetCurrentTime(0.0f);
			assoc->flags |= ASSOC_RUNNING;
			assoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		}
	}
	if (victimMove != -1 && gpFightMoves->GetMove(victimMove)->bBlock)
		return;
	sFightMoveWeapon *weapon = gpFightMoves->GetMove(move)->GetWeapon(type);
	int32 chances[4] = { 0, 25, 60, 101 };
	if (CGeneral::GetRandomNumberInRange(0, 100) < chances[weapon->GetBloodChance()]) {
		CVector dist = dir;
		dist.z += 0.25f;
		dist.Normalise();
		float speeds[4] = { 0.0f, 0.002f, 0.0035f, 0.005f };
		int32 numBlood[4] = { 0, 2, 2, 4 };
		for (int32 i = 0; i < numBlood[weapon->GetBlood()]; i++) {
			float f = CGeneral::GetRandomNumberInRange(0.9f, 1.1f);
			CVector speed = dir * speeds[weapon->GetBlood()] * f;
			CParticle::AddParticle(PARTICLE_BLOOD_SPURT, pos, speed);
		}
		float sizes[4] = { 0.0f, 0.05f, 0.125f, 0.2f };
		if (weapon->GetBloodPool() != 0)
			CParticle::AddParticle(PARTICLE_TEST, pos, CVector(0.0f, 0.0f, 0.0f), nil, sizes[weapon->GetBloodPool()]);
		int32 numChunks[4] = { 0, 1, 3, 6 };
		float chunkSpeeds[4] = { 0.0f, 0.01f, 0.02f, 0.03f };
		if (victim->GetIsOnScreen()) {
			float f = CGeneral::GetRandomNumberInRange(0.9f, 1.1f);
			CVector chunkSpeed = dist * chunkSpeeds[weapon->GetChunks()] * f;
			for (uint8 i = 0; i < numChunks[weapon->GetChunks()]; i++)
				CParticle::AddParticle(PARTICLE_BLOOD_SMALL, pos, chunkSpeed);
			chunkSpeed *= 0.3333333f;
			for (uint8 i = 0; i < numChunks[weapon->GetSmallChunks()]; i += 2)
				CParticle::AddParticle(PARTICLE_DEBRIS2, pos, chunkSpeed);
		}
	}
	if (CGeneral::GetRandomNumberInRange(0, 100) < chances[weapon->GetGlassChance()])
		CGlass::BreakGlassPhysically(pos, force);
}

bool
cPedFight::IsInShovedFall()
{
	return GetFightMove().bIsShovedFall;
}

bool
cPedFight::IsBusy(CPed *ped)
{
	if (GetMove() == gpFightMoves->m_special[SPECIALMOVE_IDLE])
		return false;
	if (GetMove() == gpFightMoves->m_special[SPECIALMOVE_IDLE2] && ped->IsPlayer() &&
		!((CPlayerPed *)ped)->unk_23ad18())
		return false;
	return true;
}

void
cPedFight::LimitSpeed(CPed *ped, CVector2D &speed)
{
	if (m_assoc && m_opponent) {
		CVector2D dist = m_opponent->GetPosition() - ped->GetPosition();
		if (dist.MagnitudeSqr() < SQR(gfHoldDistance) && DotProduct2D(dist, speed) > 0.0f) {
			speed.x = 0.0f;
			speed.y = 0.0f;
		}
	}
}

void
cPedFight::Start(CPed *ped)
{
	if (ped->m_rslObject) {
		if (ped->bIsDucking)
			ped->ClearDuck(false);
	} else if (ped->bIsDucking)
		ped->bIsDucking = false;
}

//! GUESS: a table of colours that nothing reads, only the values are certain; the last eleven are not set
CRGBAValue gUnk4DC818[31] = { CRGBA(0xFFFFFFFFu), CRGBA(0x7F7FFFFFu), CRGBA(0xFF7F7FFFu), CRGBA(0xFF7FFFFFu),
	CRGBA(0x7FFF7FFFu), CRGBA(0x1F1F1FFFu), CRGBA(0x2F2F2FFFu), CRGBA(0x7F7F7FFFu), CRGBA(0x9F9F9FFFu),
	CRGBA(0xBFBFBFFFu), CRGBA(0xDFDFDFFFu), CRGBA(0x7F7F7FFFu), CRGBA(0x9F9F9FFFu), CRGBA(0xBFBFBFFFu),
	CRGBA(0xDFDFDFFFu), CRGBA(0xC0FF33FFu), CRGBA(0x777777FFu), CRGBA(0x1F2F3FFFu), CRGBA(0x3F2F1FFFu),
	CRGBA(0x2F3F1FFFu), CRGBA(), CRGBA(), CRGBA(), CRGBA(), CRGBA(), CRGBA(), CRGBA(), CRGBA(), CRGBA(), CRGBA(),
	CRGBA() };
