// The moves of a fight (new in VCS, 0x123250 to 0x126643): which move follows which, the phases of a move, holding the
// opponent, sounds, blood and the camera. Names ours; there is no older version of this file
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

bool CheckDirection(int32 dir, int32 condition);
extern const float gfHoldDistance; // 0x4AC864, PedFight.cpp
int32 GetDirection(const CMatrix &matrix, const CVector &dir); // 0x3561C0, eFightDir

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
	if (m_special[SPECIALMOVE_8] == move)
		return 3;
	if (m_special[SPECIALMOVE_9] == move)
		return 4;
	if (m_special[SPECIALMOVE_6] == move)
		return 1;
	if (m_special[SPECIALMOVE_7] == move)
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
					if (weapon->m_sounds[i].m_sound != 0x35 && weapon->m_sounds[i].m_sound != 0x36)
						DMAudio.PlayOneShot(ped->m_audioEntityId, weapon->m_sounds[i].m_sound, 3.0f);
				} else if (m_assoc) {
					uint8 time = m_assoc->currentTime / m_assoc->hierarchy->totalLength * 255.0f;
					if (time >= weapon->m_sounds[i].m_time) {
						if (weapon->m_sounds[i].m_sound != 0x35 && weapon->m_sounds[i].m_sound != 0x36)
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
				(RslElementGroup *)victim->m_rslObject, ASSOCGRP_STD, (AnimationId)0x2A, 8.0f);
		else
			assoc = CAnimManager::Instance()->BlendAnimation(
				(RslElementGroup *)victim->m_rslObject, ASSOCGRP_STD, (AnimationId)0x28, 8.0f);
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
			CParticle::AddParticle((tParticleType)8, pos, speed);
		}
		float sizes[4] = { 0.0f, 0.05f, 0.125f, 0.2f };
		if (weapon->GetBloodPool() != 0)
			CParticle::AddParticle(
				(tParticleType)0x51, pos, CVector(0.0f, 0.0f, 0.0f), nil, sizes[weapon->GetBloodPool()]);
		int32 numChunks[4] = { 0, 1, 3, 6 };
		float chunkSpeeds[4] = { 0.0f, 0.01f, 0.02f, 0.03f };
		if (victim->GetIsOnScreen()) {
			float f = CGeneral::GetRandomNumberInRange(0.9f, 1.1f);
			CVector chunkSpeed = dist * chunkSpeeds[weapon->GetChunks()] * f;
			for (uint8 i = 0; i < numChunks[weapon->GetChunks()]; i++)
				CParticle::AddParticle((tParticleType)7, pos, chunkSpeed);
			chunkSpeed *= 0.3333333f;
			for (uint8 i = 0; i < numChunks[weapon->GetSmallChunks()]; i += 2)
				CParticle::AddParticle((tParticleType)10, pos, chunkSpeed);
		}
	}
	if (CGeneral::GetRandomNumberInRange(0, 100) < chances[weapon->GetGlassChance()])
		CGlass::BreakGlassPhysically(pos, force);
}

bool
cPedFight::unk_125F78()
{
	return GetFightMove().bUnk28_41;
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
