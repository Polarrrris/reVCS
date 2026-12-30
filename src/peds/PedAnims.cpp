// CPed: the animations of a ped (0x2153D0 to 0x2159E0), new in VCS. Every animation number goes through ResolveAnim,
// which puts in the ones for swimming and for the weapon in the hand. Names ours
#include "ped.h"
#include "world.h"
#include "animation.h"

void
CPed::FadeOutWrongAnims(RslElementGroup *clump)
{
	CAnimBlendAssociation *next = RslAnimBlendElementGroupGetFirstAssociation(clump);
	while (next) {
		CAnimBlendAssociation *assoc = next;
		next = next->next;
		switch (assoc->animId) {
		case ANIM_STD_HIGHIMPACT_FRONT:
		case ANIM_STD_HIGHIMPACT_LEFT:
		case ANIM_STD_HIGHIMPACT_BACK:
		case ANIM_STD_HIGHIMPACT_RIGHT:
		case ANIM_STD_DROWN: break;
		case ANIM_SWIM_IDLE:
		case ANIM_SWIM_WALK:
		case ANIM_SWIM_RUN:
		case ANIM_SWIM_RUNFAST:
		case ANIM_SWIM_RUNSTOP1:
		case ANIM_SWIM_RUNSTOP2:
		case ANIM_SWIM_STARTWALK:
		case 257:
		case 258:
		case 259:
		case 260:
			if (!GetIsInWater() && !IsPlayer()) {
				assoc->SetBlendDelta(-8.0f);
				assoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			break;
		case ANIM_STD_WALK:
		case ANIM_STD_RUN:
		case ANIM_STD_RUNFAST:
		case ANIM_STD_IDLE:
		case ANIM_STD_STARTWALK:
		case ANIM_STD_RUNSTOP1:
		case ANIM_STD_RUNSTOP2:
		case ANIM_STD_FIGHT_IDLE:
			if (GetIsInWater() && !IsPlayer()) {
				assoc->SetBlendDelta(-8.0f);
				assoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			break;
		default:
			if (GetIsInWater() && !assoc->HasFlag(ASSOC_SWIM)) {
				assoc->SetBlendDelta(-1000.0f);
				assoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			break;
		}
	}
}

void
CPed::MapSwimAnim(RslElementGroup *clump, AssocGroupId *group, AnimationId *anim)
{
	switch (*anim) {
	case ANIM_STD_IDLE:
	case ANIM_STD_FIGHT_IDLE:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_IDLE;
		break;
	case ANIM_STD_WALK:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_WALK;
		break;
	case ANIM_STD_RUN:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_RUN;
		break;
	case ANIM_STD_RUNFAST:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_RUNFAST;
		break;
	case ANIM_STD_STARTWALK:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_STARTWALK;
		break;
	case ANIM_STD_RUNSTOP1:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_RUNSTOP1;
		break;
	case ANIM_STD_RUNSTOP2:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_RUNSTOP2;
		break;
	}
}

void
CPed::UnmapSwimAnim(RslElementGroup *clump, AssocGroupId *group, AnimationId *anim)
{
	IsPlayer(); // not used
	if (!IsPlayer())
		*group = ASSOCGRP_STD;
	else
		*group = GetGroupForWeapon();
	switch (*anim) {
	case ANIM_SWIM_IDLE: *anim = ANIM_STD_IDLE; break;
	case ANIM_SWIM_WALK: *anim = ANIM_STD_WALK; break;
	case ANIM_SWIM_RUN: *anim = ANIM_STD_RUN; break;
	case ANIM_SWIM_RUNFAST: *anim = ANIM_STD_RUNFAST; break;
	case ANIM_SWIM_STARTWALK: *anim = ANIM_STD_STARTWALK; break;
	case ANIM_SWIM_RUNSTOP1:
		*group = ASSOCGRP_STD;
		*anim = ANIM_STD_RUNSTOP1;
		break;
	case ANIM_SWIM_RUNSTOP2:
		*group = ASSOCGRP_STD;
		*anim = ANIM_STD_RUNSTOP2;
		break;
	}
}

void
CPed::ResolveAnim(RslElementGroup *clump, AssocGroupId *group, AnimationId *anim)
{
	if (GetIsInWater())
		MapSwimAnim(clump, group, anim);
	if (GetPedState() == PED_FIGHT && (GetWeaponBit() & WEAPONBIT(UNARMED)) && *anim == ANIM_STD_IDLE) {
		*group = ASSOCGRP_STD;
		*anim = ANIM_STD_FIGHT_IDLE;
	}
	if (!IsPlayer() &&
		(GetWeaponBit() &
			(WEAPONBIT(SHOTGUN) | WEAPONBIT(SPAS12_SHOTGUN) | WEAPONBIT(STUBBY_SHOTGUN) | WEAPONBIT(M4) |
				WEAPONBIT(RUGER) | WEAPONBIT(M60) | WEAPONBIT(MINIGUN))) &&
		(uint32)*anim <= ANIM_STD_STARTWALK && (uint32)*anim >= ANIM_STD_WALK)
		*group = ASSOCGRP_PLAYER2ARMED;
	if (!IsPlayer() && m_nPedType != PEDTYPE_COP && (GetWeaponBit() & WEAPONBIT(COLT45)) && *anim == ANIM_STD_IDLE)
		*group = ASSOCGRP_PLAYER1ARMED;
	if (IsPlayer() && *group == ASSOCGRP_UZI && *anim == ANIM_WEAPON_FIRE &&
		(GetWeapon()->m_eWeaponType == WEAPONTYPE_SILENCED_INGRAM || GetWeapon()->m_eWeaponType == WEAPONTYPE_TEC9))
		*group = (AssocGroupId)122;
}

CAnimBlendAssociation *
CPed::BlendAnimation(RslElementGroup *clump, AssocGroupId group, AnimationId anim, float delta)
{
	FadeOutWrongAnims(clump);
	ResolveAnim(clump, &group, &anim);
	CAnimBlendAssociation *assoc = GetVehicleAnim();
	if (assoc && (assoc->animId != anim || assoc->groupId != group))
		SetVehicleAnim(nil);
	return CAnimManager::Instance()->BlendAnimation(clump, group, anim, delta);
}

CAnimBlendAssociation *
CPed::AddAnimation(RslElementGroup *clump, AssocGroupId group, AnimationId anim)
{
	FadeOutWrongAnims(clump);
	ResolveAnim(clump, &group, &anim);
	return CAnimManager::Instance()->AddAnimation(clump, group, anim);
}

CAnimBlendAssociation *
CPed::GetAnimAssociation(RslElementGroup *clump, int32 anim)
{
	AssocGroupId group = ASSOCGRP_STD;
	ResolveAnim(clump, &group, (AnimationId *)&anim);
	return RslAnimBlendElementGroupGetAssociation(clump, anim);
}

// The arguments of this one were still copied in the original, the lines themselves were not drawn any more. Name ours
static inline void
DebugLine(CVector from, CVector to)
{
}

// Something in front of the ped to jump onto: a steep wall not too far away, room above the ped, and a flat top (or a
// vehicle) behind the edge
void
CPed::FindLedge(sLedge *ledge)
{
	CColPoint point;
	float height = GetColModel()->boundingSphere.radius * 0.5f;
	CVector from = GetPosition() + GetUp() * height + GetForward() * 0.24f;
	bool miss;
	CVector dir = GetForward() * 1.5f;
	if ((miss = !CWorld::ProcessLineOfSight(
			 from, from + dir, point, ledge->entity, true, true, false, true, false, false))) {
		from = GetPosition() + GetForward() * 0.24f;
		if ((miss = !CWorld::ProcessLineOfSight(
				 from, from + dir, point, ledge->entity, true, true, false, true, false, false))) {
			ledge->found = false;
			return;
		}
	}
	CVector toWall = point.point - from;
	ledge->distance = toWall.Magnitude2D();
	toWall.Normalise();
	CVector normal = point.GetNormal();
	normal.z = 0.0f;
	normal.Normalise();
	float dot;
	{
		dot = DotProduct(-normal, toWall);
		bool facing = false;
		CVector side = CrossProduct(normal, CVector(0.0f, 0.0f, 1.0f));
		if (DotProduct(side, toWall) > 0.0f) {
			if (dot > 0.88f)
				facing = true;
		} else if (dot > 0.939f)
			facing = true;
		if (!facing) {
			ledge->found = false;
			return;
		}
	}
	if (ledge->entity->IsVehicle())
		DebugLine(from, point.point);
	else
		DebugLine(from, point.point);

	CVector above = GetUp() * 2.0f;
	if ((miss = !CWorld::GetIsLineOfSightClear(from, from + above, true, true, false, true, false, false))) {
		DebugLine(from, from + above);
		ledge->found = false;
		return;
	}
	DebugLine(from, from + above);
	dir = GetForward() * (ledge->distance + 0.1f) + from;
	CEntity *entity;
	if ((miss = !CWorld::ProcessVerticalLine(
			 above + dir, dir.z, point, entity, true, true, false, true, false, false, nil))) {
		DebugLine(above + dir, dir);
		ledge->found = false;
		return;
	}
	DebugLine(above + dir, point.point);
	if (entity == nil || !entity->IsVehicle()) {
		dot = DotProduct(point.GetNormal(), CVector(0.0f, 0.0f, 1.0f));
		if (dot < 0.866f) {
			ledge->found = false;
			return;
		}
	}
	ledge->pos = point.point;
	ledge->pos -= GetForward() * 0.1f;
	ledge->found = true;
}
