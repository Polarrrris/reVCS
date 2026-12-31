// The choice of the target the player aims at, new in VCS (0x2D61F8 to 0x2D784B); names ours.
// Replaces FindWeaponLockOnTarget, FindNextWeaponLockOnTarget, EvaluateTarget and IsThisPedAnAimingPriority of LCS
#include "formats.h"
#include "stl.h"
#include "ped.h"
#include "playerinfo.h"
#include "vehicle.h"
#include "object.h"
#include "game.h"
#include "pools.h"
#include "weapon.h"
#include "camera.h"
#include "pedmisc.h"

typedef _STL::list<tAimTarget> tAimTargetList;
// sort() of STLport: not in stl.h yet
namespace _STL {
struct _List_global_inst {
	template<class T> static void _Transfer(_List_node<T> *position, _List_node<T> *first, _List_node<T> *last);
};
// 0x479848
template<class T> void
_List_global_inst::_Transfer(_List_node<T> *position, _List_node<T> *first, _List_node<T> *last)
{
	if (position != last) {
		last->_M_prev->_M_next = position;
		first->_M_prev->_M_next = last;
		position->_M_prev->_M_next = first;
		_List_node<T> *tmp = position->_M_prev;
		position->_M_prev = last->_M_prev;
		last->_M_prev = first->_M_prev;
		first->_M_prev = tmp;
	}
}
template<class T> inline void
_Splice(list<T> &to, _List_iterator<T> position, list<T> &, _List_iterator<T> i)
{
	_List_iterator<T> j = i;
	++j;
	if (position == i || position == j)
		return;
	_List_global_inst::_Transfer(
		(_List_node<T> *)position._M_node, (_List_node<T> *)i._M_node, (_List_node<T> *)j._M_node);
}
template<class T> inline bool
_Empty(const list<T> &l)
{
	return l._M_node._M_data->_M_next == l._M_node._M_data;
}
template<class T, class Compare> void
_S_merge(list<T> &to, list<T> &x, Compare comp) // 0x479890
{
	_List_iterator<T> first1 = to.begin();
	_List_iterator<T> last1 = to.end();
	_List_iterator<T> first2 = x.begin();
	_List_iterator<T> last2 = x.end();
	while (first1 != last1 && first2 != last2)
		if (comp(*first2, *first1)) {
			_List_iterator<T> next = first2;
			++next;
			_List_global_inst::_Transfer(
				(_List_node<T> *)first1._M_node, (_List_node<T> *)first2._M_node, (_List_node<T> *)next._M_node);
			first2 = next;
		} else
			++first1;
	if (first2 != last2)
		_List_global_inst::_Transfer(
			(_List_node<T> *)last1._M_node, (_List_node<T> *)first2._M_node, (_List_node<T> *)last2._M_node);
}
template<class T, class Compare> void
_S_sort(list<T> &that, Compare comp) // 0x479958
{
	if (that._M_node._M_data->_M_next != that._M_node._M_data &&
		that._M_node._M_data->_M_next->_M_next != that._M_node._M_data) {
		list<T> carry;
		list<T> counter[64];
		int fill = 0;
		while (!_Empty(that)) {
			_Splice(carry, carry.begin(), that, that.begin());
			int i = 0;
			while (i < fill && !_Empty(counter[i])) {
				_S_merge(counter[i], carry, comp);
				swap(carry._M_node, counter[i++]._M_node);
			}
			swap(carry._M_node, counter[i]._M_node);
			if (i == fill)
				++fill;
		}
		for (int i = 1; i < fill; ++i)
			_S_merge(counter[i], counter[i - 1], comp);
		swap(that._M_node, counter[fill - 1]._M_node);
	}
}
}

void SortAimPriorities(CPlayerPed *player);
bool CollectAimTargets(CPlayerPed *player); // 0x2D7240

// within 0.15 metres of the line through the player in his direction
bool
IsAimTargetStraightAhead(tAimTarget *target)
{
	CVector2D targetPos(target->m_entity->GetPosition());
	CVector2D pos(FindPlayerPed()->GetPosition().x, FindPlayerPed()->GetPosition().y);
	CVector2D right(FindPlayerPed()->GetRight().x, FindPlayerPed()->GetRight().y);
	CVector2D edge, diff, left;
	edge.x = pos.x - right.x * 0.15f;
	edge.y = pos.y - right.y * 0.15f;
	diff.x = targetPos.x - edge.x;
	diff.y = targetPos.y - edge.y;
	if (DotProduct2D(diff, right) > 0.0f) {
		CVector2D offset = right * 0.15f;
		left.x = -right.x;
		left.y = -right.y;
		edge.x = pos.x + offset.x;
		edge.y = pos.y + offset.y;
		diff.x = targetPos.x - edge.x;
		diff.y = targetPos.y - edge.y;
		if (DotProduct2D(diff, left) > 0.0f)
			return true;
	}
	return false;
}

bool IsAimTargetMissionPed(tAimTarget *target);
bool IsAimTargetAttackingPlayer(tAimTarget *target);
bool IsAimTargetAttackingGang(tAimTarget *target);

bool
IsAimTargetHostileMissionPed(tAimTarget *target)
{
	if (IsAimTargetMissionPed(target) && (IsAimTargetAttackingPlayer(target) || IsAimTargetAttackingGang(target)))
		return true;
	return false;
}

bool
IsAimTargetNever(tAimTarget *target)
{
	return false;
}

bool
IsAimTargetMissionPed(tAimTarget *target)
{
	if (target->m_entity->IsPed() && target->GetPed()->CharCreatedBy == MISSION_CHAR)
		return true;
	return false;
}

bool
IsAimTargetAttackingPlayer(tAimTarget *target)
{
	CPed *ped = target->GetPed();
	if (ped->IsPed()) {
		CEntity *pointGunAt = ped->m_pPointGunAt;
		if (pointGunAt == FindPlayerPed())
			return true;
		if (ped->m_nPedState == PED_ABSEIL)
			return true;
		switch (ped->m_objective) {
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
			CPed *pedInObjective = ped->m_pedInObjective;
			if (pedInObjective == FindPlayerPed())
				return true;
		}
		CPed *victim = (CPed *)ped->GetFightObject()->m_opponent;
		if (victim == FindPlayerPed())
			return true;
	}
	return false;
}

bool
IsAimTargetArmed(tAimTarget *target)
{
	CPed *ped = target->GetPed();
	if (ped->IsPed() && ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
		return true;
	return false;
}

bool
IsAimTargetCop(tAimTarget *target)
{
	if (target->m_entity->IsPed() && target->GetPed()->m_nPedType == PEDTYPE_COP)
		return true;
	return false;
}

bool
IsAimTargetOnBike(tAimTarget *target)
{
	CPed *ped = target->GetPed();
	if (ped->IsPed() && ped->InVehicle() && ped->m_pMyVehicle && ped->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)
		return true;
	return false;
}

bool
IsAimTargetValid(tAimTarget *target)
{
	return target->m_entity != NULL;
}

bool
IsAimTargetObject(tAimTarget *target)
{
	if (target->m_entity->m_type == ENTITY_TYPE_OBJECT)
		return true;
	return false;
}

// The table calls this CPed::ExitTrain
bool
IsAimTargetAttackingGang(tAimTarget *target)
{
	CPed *ped = target->GetPed();
	if (ped->IsPed() && ped->GetThreatEntity() && ped->GetThreatEntity()->IsPed()) {
		CPed *threat = (CPed *)ped->GetThreatEntity();
		if (threat->IsPlayer() || threat->m_leader == FindPlayerPed())
			return true;
	}
	return false;
}

bool
CanAimTargetBeSkipped(tAimTarget *target)
{
	if (!IsAimTargetAttackingPlayer(target) && target->GetPed()->m_nLockOnPriority <= 0 &&
		!IsAimTargetAttackingGang(target)) {
		if (!CGame::nastyGame && FindPlayerPed()->m_pLastTarget == target->m_entity)
			return false;
		return true;
	}
	return false;
}

void
InitAimPriorities(CPlayerPed *player)
{
	player->m_pFight->m_aimPriorities[0].m_priority = 7;
	player->m_pFight->m_aimPriorities[1].m_priority = 8;
	player->m_pFight->m_aimPriorities[2].m_priority = 6;
	player->m_pFight->m_aimPriorities[3].m_priority = 5;
	player->m_pFight->m_aimPriorities[4].m_priority = 9;
	player->m_pFight->m_aimPriorities[5].m_priority = 2;
	player->m_pFight->m_aimPriorities[6].m_priority = 3;
	player->m_pFight->m_aimPriorities[7].m_priority = 1;
	player->m_pFight->m_aimPriorities[8].m_priority = 0;
	player->m_pFight->m_aimPriorities[9].m_priority = 4;
	player->m_pFight->m_aimPriorities[0].m_test = IsAimTargetStraightAhead;
	player->m_pFight->m_aimPriorities[1].m_test = IsAimTargetHostileMissionPed;
	player->m_pFight->m_aimPriorities[2].m_test = IsAimTargetNever;
	player->m_pFight->m_aimPriorities[3].m_test = IsAimTargetMissionPed;
	player->m_pFight->m_aimPriorities[4].m_test = IsAimTargetAttackingPlayer;
	player->m_pFight->m_aimPriorities[5].m_test = IsAimTargetArmed;
	player->m_pFight->m_aimPriorities[6].m_test = IsAimTargetCop;
	player->m_pFight->m_aimPriorities[7].m_test = IsAimTargetOnBike;
	player->m_pFight->m_aimPriorities[8].m_test = IsAimTargetValid;
	player->m_pFight->m_aimPriorities[9].m_test = IsAimTargetObject;
	SortAimPriorities(player);
}

void
SortAimPriorities(CPlayerPed *player)
{
	bool sorted;
	do {
		sorted = true;
		for (int32 i = 0; i < NUM_AIM_PRIORITIES - 1; i++) {
			if (player->m_pFight->m_aimPriorities[i].m_priority < player->m_pFight->m_aimPriorities[i + 1].m_priority) {
				tAimPriority tmp = player->m_pFight->m_aimPriorities[i];
				player->m_pFight->m_aimPriorities[i] = player->m_pFight->m_aimPriorities[i + 1];
				player->m_pFight->m_aimPriorities[i + 1] = tmp;
				sorted = false;
			}
		}
	} while (!sorted);
}

CEntity *FindBestAimTarget(CPlayerPed *player, float maxAngle, float maxDistance, int32 *priority);
CEntity *FindNearestAimTarget(CPlayerPed *player, int32 *priority, float maxAngle, float maxDistance);

// CPlayerPed::FindWeaponLockOnTarget
bool
FindAimTarget(CPlayerPed *player)
{
	bool result = false;
	CEntity *target;
	if (player->GetWeaponBit() & 0xFFFF80000LL) {
		int32 priority;
		target = FindBestAimTarget(
			player, PI, CWeaponInfo::GetWeaponInfo(player->GetWeapon()->m_eWeaponType)->m_fRange, &priority);
		if (target) {
			player->SetWeaponLockOnTarget(target);
			result = true;
			CPlayerPed::bDontAllowWeaponChange = true;
			player->SetPointGunAt(target, true);
			if (target->IsPed() && !((CPed *)target)->bNeverEverTargetThisPed)
				player->Say(SOUND_PED_AIMING);
		}
	} else {
		int32 priority;
		float range = CWeaponInfo::GetWeaponInfo(player->GetWeapon()->m_eWeaponType)->m_fRange;
		target = FindNearestAimTarget(player, &priority, HALFPI, 5.0f);
		if (!target)
			target = FindBestAimTarget(player, PI, range, &priority);
		if (target) {
			player->SetWeaponLockOnTarget(target);
			result = true;
			CPlayerPed::bDontAllowWeaponChange = true;
		}
	}
	return result;
}

CEntity *
FindBestAimTarget(CPlayerPed *player, float maxAngle, float maxDistance, int32 *priority)
{
	CEntity *best = NULL;
	float bestValue = 999999.0f;
	for (int32 i = 0; i < NUM_AIM_PRIORITIES; i++) {
		for (tAimTargetList::iterator it = player->m_pFight->m_aimTargets.begin();
			it != player->m_pFight->m_aimTargets.end(); ++it) {
			CEntity *entity = (*it).m_entity;
			bool valid = false;
			if ((*it).m_distance < maxDistance && (*it).m_angle < maxAngle &&
				player->OurPedCanSeeThisOne(entity, true) &&
				player->CanIKReachThisTarget(entity->GetPosition(), player->GetWeapon(), true)) {
				if (entity->IsPed() &&
						((CPed *)entity)->m_nLockOnPriority >= player->m_pFight->m_aimPriorities[i].m_priority ||
					player->m_pFight->m_aimPriorities[i].m_test(&*it))
					valid = true;
			}
			if (valid) {
				float value = (*it).m_angle * (*it).m_distance;
				if (value < bestValue) {
					best = (*it).m_entity;
					*priority = i;
					bestValue = value;
				}
			}
		}
		if (best)
			break;
	}
	return best;
}

CEntity *
FindNearestAimTarget(CPlayerPed *player, int32 *priority, float maxAngle, float maxDistance)
{
	CEntity *nearest = NULL;
	for (tAimTargetList::iterator it = player->m_pFight->m_aimTargets.begin();
		it != player->m_pFight->m_aimTargets.end(); ++it) {
		if ((*it).m_distance < maxDistance && (*it).m_angle < maxAngle) {
			nearest = (*it).m_entity;
			maxDistance = (*it).m_distance;
			for (int32 i = 0; i < NUM_AIM_PRIORITIES; i++)
				if (nearest->IsPed())
					if (((CPed *)nearest)->m_nLockOnPriority >= player->m_pFight->m_aimPriorities[i].m_priority ||
						player->m_pFight->m_aimPriorities[i].m_test(&*it))
						*priority = i;
		}
	}
	return nearest;
}

bool HasAimTargetForSkipping(CPlayerPed *player);
void SkipAimTargets(CPlayerPed *player);
void SkipAimTargets2(CPlayerPed *player);

// CPlayerPed::FindNextWeaponLockOnTarget; the list is sorted by the heading
bool
FindNextAimTarget(CPlayerPed *player, int32 left)
{
	CollectAimTargets(player);
	if (HasAimTargetForSkipping(player)) {
		if (player->m_nPedState == PED_FIGHT)
			SkipAimTargets(player);
		else
			SkipAimTargets2(player);
	}
	if (player->m_pFight->m_aimTargets.size() < 2)
		return false;
	CEntity *target = NULL;
	for (tAimTargetList::iterator it = player->m_pFight->m_aimTargets.begin();
		it != player->m_pFight->m_aimTargets.end(); ++it) {
		if (player->m_pPointGunAt == (*it).m_entity || !CGame::nastyGame && player->m_pLastTarget == (*it).m_entity) {
			bool wrapped = false;
			switch (left) {
			case 0:
				do {
					++it;
					if (!(it != player->m_pFight->m_aimTargets.end())) {
						if (wrapped)
							return false;
						it = player->m_pFight->m_aimTargets.begin();
						wrapped = true;
					}
					target = (*it).m_entity;
				} while (!CPed::IsLineOfSightClear(player, target, true) || (*it).m_skip == true);
				break;
			case 1:
				do {
					if (!(it != player->m_pFight->m_aimTargets.begin())) {
						if (wrapped)
							return false;
						it = player->m_pFight->m_aimTargets.end();
						wrapped = true;
					}
					it._M_node = ((_STL::_List_node<tAimTarget> *)it._M_node)->_M_prev;
					target = (*it).m_entity;
				} while (!CPed::IsLineOfSightClear(player, target, true) || (*it).m_skip == true);
				break;
			}
			player->SetWeaponLockOnTarget(target);
			CPlayerPed::bDontAllowWeaponChange = true;
			player->SetPointGunAt(target, true);
			return true;
		}
	}
	return false;
}

bool
HasAimTargetForSkipping(CPlayerPed *player)
{
	for (tAimTargetList::iterator it = player->m_pFight->m_aimTargets.begin();
		it != player->m_pFight->m_aimTargets.end(); ++it) {
		CEntity *entity = (*it).m_entity;
		if (entity->IsPed() && !CanAimTargetBeSkipped(&*it) && entity != player->m_pPointGunAt) {
			if (CGame::nastyGame)
				return true;
			if (entity != player->m_pLastTarget)
				return true;
		}
	}
	return false;
}

void
SkipAimTargets(CPlayerPed *player)
{
	for (tAimTargetList::iterator it = player->m_pFight->m_aimTargets.begin();
		it != player->m_pFight->m_aimTargets.end(); ++it) {
		if ((*it).m_entity->IsPed()) {
			if (CanAimTargetBeSkipped(&*it))
				(*it).m_skip = true;
		} else
			(*it).m_skip = true;
	}
}

void
SkipAimTargets2(CPlayerPed *player)
{
	for (tAimTargetList::iterator it = player->m_pFight->m_aimTargets.begin();
		it != player->m_pFight->m_aimTargets.end(); ++it) {
		if ((*it).m_entity->IsPed()) {
			if (CanAimTargetBeSkipped(&*it))
				(*it).m_skip = true;
		} else
			(*it).m_skip = true;
	}
}

void AddAimTarget(CPlayerPed *player, CEntity *entity, float range);

// The table calls this CPlayerPed::FindNextWeaponLockOnTarget
bool
CollectAimTargets(CPlayerPed *player)
{
	player->m_pFight->m_aimTargets.clear();
	CVector unused1, unused2, unused3; // 48 bytes on the stack that nothing uses
	float range = CWeaponInfo::GetWeaponInfo(player->GetWeapon()->m_eWeaponType)->m_fRange;
	if (range < nThreatReactionRangeMultiplier * 30.0f) {
		for (int32 i = 0; i < player->m_numNearPeds; i++) {
			CPed *&nearPed = player->m_nearPeds[i];
			CPed *ped = nearPed;
			if ((ped->GetPedState() != PED_DIE && ped->GetPedState() != PED_DEAD ||
					CGame::nastyGame && ped == player->m_pPointGunAt ||
					!CGame::nastyGame && ped == player->m_pLastTarget) &&
				(CGame::nastyGame ||
					ped->GetPedState() != PED_FALL && ped->GetPedState() != PED_DIVE_AWAY &&
						ped->GetPedState() != PED_GETUP)) {
				if ((!ped->InVehicle() == true ||
						ped->m_pMyVehicle && ped->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE) &&
					(ped->m_leader != player || ped->bCanBeTargetedByLeader) && !ped->bNeverEverTargetThisPed)
					AddAimTarget(player, ped, range);
				else if (ped == player->m_pPointGunAt)
					AddAimTarget(player, ped, range);
			}
		}
	} else {
		CPedPool *pool = CPools::GetPedPool();
		int32 i = pool->GetSize();
		while (i--) {
			CPed *ped = pool->GetSlot(i);
			if (ped && ped != player) {
				if ((ped->GetPedState() != PED_DIE && ped->GetPedState() != PED_DEAD ||
						CGame::nastyGame && ped == player->m_pPointGunAt ||
						!CGame::nastyGame && ped == player->m_pLastTarget) &&
					(CGame::nastyGame ||
						ped->GetPedState() != PED_FALL && ped->GetPedState() != PED_DIVE_AWAY &&
							ped->GetPedState() != PED_GETUP)) {
					if ((!ped->InVehicle() || ped->m_pMyVehicle && ped->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE) &&
						(ped->m_leader != player || ped->bCanBeTargetedByLeader) && !ped->bNeverEverTargetThisPed)
						AddAimTarget(player, ped, range);
					else if (ped == player->m_pPointGunAt)
						AddAimTarget(player, ped, range);
				}
			}
			//! GUESS: an empty macro, shown by the alignment of the next label
			do {
			} while (0);
		}
	}
	for (int32 i = 0; i < 4; i++) {
		CObject *object = CPools::GetObjectPool()->GetAt(player->m_nTargettableObjects[i]);
		if (object && !object->bHasBeenDamaged)
			AddAimTarget(player, object, range);
	}
	_STL::_S_sort(player->m_pFight->m_aimTargets, _STL::less<tAimTarget>()); // the smallest heading first
	// not empty
	return player->m_pFight->m_aimTargets._M_node._M_data->_M_next != player->m_pFight->m_aimTargets._M_node._M_data;
}

void
AddAimTarget(CPlayerPed *player, CEntity *entity, float range)
{
	CVector2D dir(entity->GetPosition().x - player->GetPosition().x, entity->GetPosition().y - player->GetPosition().y);
	float distance = dir.Magnitude();
	if (distance <= range) {
		tAimTarget target;
		target.m_entity = entity;
		target.m_angle = 0.0f;
		target.m_heading = 0.0f;
		target.m_distance = distance;
		target.m_skip = false;
		dir.Normalise();
		CVector forward = player->GetForward();
		target.m_angle = Acos(DotProduct2D(dir, CVector2D(forward.x, forward.y)));
		target.m_dir = dir;
		target.m_heading = Acos(DotProduct2D(dir, CVector2D(0.0f, 1.0f)));
		if (DotProduct2D(dir, CVector2D(1.0f, 0.0f)) < 0.0f)
			target.m_heading = -target.m_heading;
		player->m_pFight->m_aimTargets.push_back(target);
	}
}
