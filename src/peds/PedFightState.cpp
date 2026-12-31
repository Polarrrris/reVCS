// cPedFight, the first part: the phases of a move, partial animations, the opponent and the camera. Names ours, see
// PedFightMoves.cpp
#include "tempcolmodels.h"
#include "world.h"
#include "general.h"
#include "camera.h"
#include "darkel.h"
#include "stats.h"

#define ASSOC_HIDDEN_BY_PARTIAL 0x80000 // a partial animation of its own plays over this one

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
		if (m_opponent && ped->GetObjective() != 3 && ped->GetObjective() != 10 && ped->GetObjective() != 11 &&
			ped->GetObjective() != 0x29) {
			ped->SetStoredObjective();
			ped->SetObjective((eObjective)10, m_opponent);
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
	case (PedState)27:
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
	case (PedState)2:
	case (PedState)3: return;
	default:
		SetOpponent(ped, nil, true);
		SetSpecialMove(SPECIALMOVE_IDLE, ped, false);
		return;
	}
}

void
cPedFight::PlayPartial(CPed *ped, CAnimBlendAssociation *assoc)
{
	CAnimBlendAssociation *partial = ped->AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_170);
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
		CDarkel::RegisterKillByPlayer(ped, (eWeaponType)0x35, false);
		ped->RegisterAttack((eWeaponType)53, m_opponent);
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

bool4 gbSlowFights = BOOL4(false); // 0x48A634

float
cPedFight::GetPhaseSpeed(CPed *ped)
{
	sFightMove *move = gpFightMoves->GetMove(m_move);
	sFightPhase *phase = &move->GetWeapon(ped)->m_phases[m_phase];
	float low = phase->m_speedLow / 127.0f;
	float high = phase->m_speedHigh / 127.0f;
	float energy = m_energy / 255.0f;
	float speed = (high - low) * energy + low;
	if (gbSlowFights && move->bUnk28_43)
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
		if (!(assoc->flags & ASSOC_PARTIAL) && assoc->GetAnimId() == ANIM_STD_170) {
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
		if (ped->GetObjective() != 8 && ped->GetObjective() != 10 && ped->GetObjective() != 0x15 &&
			ped->GetObjective() != 0x16 && ped->GetPedState() == PED_FIGHT) {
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
	TheCamera.TakeControl(ped, 15, 2, 2);
	gpFightMoves->SetCameraEntity(ped);
}

void
cPedFight::DoCameraEffect(CPed *ped, uint32 effect)
{
	if (TheCamera.WhoIsInControlOfTheCamera != 0)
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
	case 0: break;
	case 2: TheCamera.CamShake(0.15f, pos.x, pos.y, pos.z); break;
	case 1: TheCamera.CamShake(0.05f, pos.x, pos.y, pos.z); break;
	case 3: SetCameraToOpponent(ped, pos); break;
	case 4: SetCameraToPed(ped, pos); break;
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
		TheCamera.WhoIsInControlOfTheCamera == 2) {
		TheCamera.Restore();
		gpFightMoves->SetCameraEntity(nil);
	}
}
