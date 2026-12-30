// PedFight.cpp. Follows Vice City, adapted to the LCS code; state of every function: notes/progress.md
#include "ped.h"
#include "animation.h"
#include "modelinfo.h"
#include "world.h"
#include "vehicle.h"
#include "object.h"
#include "general.h"
#include "timer.h"
#include "pools.h"
#include "streaming.h"
#include "camera.h"
#include "dmaudio.h"
#include "surface.h"
#include "weather.h"
#include "stats.h"
#include "pad.h"
#include "pathfind.h"
#include "population.h"
#include "fire.h"
#include "pickups.h"
#include "phones.h"
#include "accident.h"
#include "explosion.h"
#include "particle.h"
#include "script.h"
#include "carctrl.h"
#include "radar.h"
#include "waterlevel.h"
#include "pointlights.h"
#include "shotinfo.h"
#include "bulletinfo.h"
#include "projectileinfo.h"
#include "darkel.h"
#include "pedplacement.h"
#include "particleobject.h"
#include "glass.h"
#include "carai.h"
#include "collision.h"
#include "coronas.h"
#include "shadows.h"
#include "timecycle.h"
#include "effect2d.h"
#include "pedattractor.h"
#include "pedmisc.h"
#include "render.h"
#include "trafficlights.h"
#include "clock.h"
#include "zones.h"
#include "garages.h"
#include "heli.h"
#include "eventlist.h"
#include "netped.h"
#include "netmessages.h"
#include "newvehicles.h"
#include "pedfight.h"

extern "C" void FlushCache(int32);
bool unk_199b68(CPed *ped); // a ped of a mission with one of certain models
int32 GetDirection(const CMatrix &matrix, const CVector &dir); // 0x3561C0, eFightDir
CPad *GetPadFromPlayer(CPlayerPed *player); // PlayerPed.cpp
bool unk_199bb8(); // 0x199BB8: TheCamera.m_WideScreenOn, a function without this
// variables of this file (read through $gp); the names of the fight constants are ours
float gfFightGroundRange = 1.2f; // 0x3D4B08
float gfFightRange = 2.0f; // 0x3D4B0C
float gfFightMaxRange = 3.5f; // 0x3D4B10
FightMove *tFightMoves = NULL; // 0x3D4B14, filled from the level data
uint16 nPlayerInComboMove = 0; // 0x3D4B18
float particleRightLen = 0.05f; // 0x3D4B20, static of FightHitPed in the original (names as in reVC)
float particleUpLen = 0.05f; // 0x3D4B24
extern const CVector aFightStrikeOffset[]; // 0x410110, by hit level, name ours
PedOnGroundState CheckForPedsOnGroundToAttack(CPed *attacker, CPhysical **pedOnGround);

static inline CPed *
GetNearPed(CPed *ped, uint8 i)
{
	if (i < ped->m_numNearPeds)
		return ped->m_nearPeds[i];
	return (CPed *)((cNetObjectStates *)ped->m_nearNetPeds[i - ped->m_numNearPeds])->m_pNetEntity;
}

PedOnGroundState
CheckForPedsOnGroundToAttack(CPed *attacker, CPhysical **pedOnGround)
{
	if (!CGame::nastyGame)
		return NO_PED;

	bool foundDead = false;
	bool foundOnTheFloor = false;
	bool foundBelow = false;
	CPed *pedOnTheFloor = nil;
	CPed *deadPed = nil;
	CPed *pedBelow = nil;

	for (uint8 i = 0; i < GetNumNearPeds(attacker); i++) {
		CPed *ped = GetNearPed(attacker, i);
		CVector posDifference = ped->GetPosition() - attacker->GetPosition();
		float distance = posDifference.Magnitude();
		if (distance < 2.0f) {
			float angleToFace = CGeneral::LimitRadianAngle(CGeneral::GetRadianAngleBetweenPoints(
				ped->GetPosition().x, ped->GetPosition().y, attacker->GetPosition().x, attacker->GetPosition().y));
			attacker->m_fRotationCur = CGeneral::LimitRadianAngle(attacker->m_fRotationCur);
			float angleDiff = Abs(angleToFace - attacker->m_fRotationCur);
			if (angleDiff > PI)
				angleDiff = TWOPI - angleDiff;

			int32 state = ::GetPedState(ped);
			if (state == PED_FALL || state == PED_GETUP || state == PED_DIE || state == PED_DEAD) {
				if (distance < 2.0f && angleDiff < DEGTORAD(65.0f)) {
					if (state == PED_DEAD) {
						foundDead = true;
						if (!deadPed)
							deadPed = ped;
					} else {
						//! FAKE: `!= false` and `: false` are needed for the match
						bool headAbove = ped->IsPed() ? ped->IsPedHeadAbovePos(-0.6f) != false : false;
						if (!headAbove) {
							foundOnTheFloor = true;
							if (!pedOnTheFloor)
								pedOnTheFloor = ped;
						}
					}
				}
			} else if ((distance < 0.8f && angleDiff < DEGTORAD(75.0f)) ||
				(distance < 1.3f && angleDiff < DEGTORAD(55.0f)) || (distance < 1.7f && angleDiff < DEGTORAD(35.0f)) ||
				(distance < 2.0f && angleDiff < DEGTORAD(30.0f))) {
				if (pedOnGround)
					*pedOnGround = ped;
				return PED_IN_FRONT_OF_ATTACKER;
			} else if (angleDiff < DEGTORAD(75.0f)) {
				foundBelow = true;
				if (!pedBelow)
					pedBelow = ped;
			}
		}
	}

	if (foundOnTheFloor) {
		if (pedOnGround)
			*pedOnGround = pedOnTheFloor;
		return PED_ON_THE_FLOOR;
	}
	if (foundDead) {
		if (pedOnGround)
			*pedOnGround = deadPed;
		return PED_DEAD_ON_THE_FLOOR;
	}
	if (foundBelow) {
		if (pedOnGround)
			*pedOnGround = pedBelow;
		return PED_IN_FRONT_OF_ATTACKER;
	}
	return NO_PED;
}

// 0x1D4320
void
CPed::StartFight(CEntity *opponent)
{
	cPedFight *fight = GetFight(this);
	if (IsPlayer()) {
		if (GetPedState() == PED_ROCKET_MODE || GetPedState() == PED_SNIPER_MODE)
			return;
		SetPedState(PED_FIGHT);
		if (!fight->m_opponent) {
			fight->SetOpponent(this, opponent, false);
			sFightKeys keys(0, 0, 0);
			CPad *pad = GetPadFromPlayer((CPlayerPed *)this);
			cPedFightPlayer *playerFight = (cPedFightPlayer *)GetFight(this);
			playerFight->GetKeys(this, pad, &keys);
			playerFight->UpdateKeys(this, &keys);
			playerFight->Process(&keys, this, false);
		}
	} else {
		if (opponent && opponent->IsPed() && ((CPed *)opponent)->IsPlayer()) {
			if (fight->m_opponent == opponent)
				return;
		} else if (fight->m_opponent)
			return;
		fight->SetOpponent(this, opponent, false);
		SetPedState(PED_FIGHT);
	}
}

// new in VCS: like StartFight, and the ped may shout
void
CPed::StartFightWithNoise(CEntity *opponent, bool noise)
{
	IsPlayer();
	if (IsPedInControl()) {
		MakeFightNoise(noise);
		StartFight(opponent);
	}
}

int32
GetMinHitsBeforeNoise(CPed *ped)
{
	return 1;
}
int32
GetMaxHitsBeforeNoise(CPed *ped)
{
	return 4;
}
bool
AlwaysMakesFightNoise(CPed *ped)
{
	return false;
}

// every second to fourth time
void
CPed::MakeFightNoise(bool noise)
{
	if (!noise && !AlwaysMakesFightNoise(this))
		return;
	if (m_nHitsBeforeNoise <= 0 || AlwaysMakesFightNoise(this)) {
		int32 min = GetMinHitsBeforeNoise(this);
		int32 max = GetMaxHitsBeforeNoise(this);
		m_nHitsBeforeNoise = CGeneral::GetRandomNumberInRange(min, max);
		if (CGeneral::GetRandomNumberInRange(0, 100) < 5 && !AlwaysMakesFightNoise(this))
			Say(0x8A);
		else {
			float speed = CGeneral::GetRandomNumberInRange(0.8f, 1.2f);
			if (!IsFemale()) {
				int32 sound = CGeneral::GetRandomNumberInRange(208, 215);
				DMAudio.PlayOneShot(m_audioEntityId, sound, 0.0f, speed);
			} else {
				int32 sound = CGeneral::GetRandomNumberInRange(216, 223);
				DMAudio.PlayOneShot(m_audioEntityId, sound, 0.0f, speed);
			}
		}
	} else
		m_nHitsBeforeNoise--;
}

// true: this move cannot hit anybody now
bool
CPed::IsNotStriking()
{
	cPedFight *fight = GetFight(this);
	if (gpFightMoves->IsIdle(this))
		return true;
	if (fight->GetFightMove().GetWeapon(this)->m_damage == 0 && !fight->GetFightMove().bHold)
		return true;
	if (fight->IsOutsideHitTime(this))
		return true;
	return false;
}

// is the weapon in the hand one of these?
static inline uint64
HasWeaponOf(CPed *ped, uint64 weapons)
{
	uint64 bit = (uint64)1 << ped->GetWeapon()->m_eWeaponType;
	return bit & weapons;
}
static inline uint64
IsWeaponOf(eWeaponType type, uint64 weapons)
{
	uint64 bit = (uint64)1 << type;
	return bit & weapons;
}
static inline uint64
WeaponBitOf(uint32 type)
{
	uint64 bit = 1;
	bit <<= type;
	return bit;
}
static inline uint64
TestBits(const uint64 &value, const uint64 &bits)
{
	return value & bits;
}
static inline uint64
IsWeaponIn(uint32 type, uint64 weapons)
{
	return TestBits(WeaponBitOf(type), weapons);
}

struct sStrikeCandidate { // size 0xC, a ped near enough to be hit
	CPed *m_ped;
	int32 m_state;
	uint32 bInVehicle : 1;
	uint32 bOnBike : 1;
	uint32 bHit : 1;
};
namespace _STL {
template<> struct __type_traits<sStrikeCandidate> {
	typedef __false_type is_trivial;
};
}
// by weapon type, name ours: from the hand to the part that hits
static const CVector aStrikeWeaponOffset[WEAPONTYPE_TOTALWEAPONS] = {
	// 0x7124F0
	CVector(0.0f, 0.0f, 0.0f), // unarmed
	CVector(0.0f, 0.01f, 0.0f), // brass knuckles
	CVector(0.0f, 0.1f, 0.0f), // screwdriver
	CVector(0.0f, 0.7f, 0.3f), // golf club
	CVector(0.0f, 0.5f, 0.2f), // nightstick
	CVector(0.0f, 0.1f, 0.0f), // knife
	CVector(0.0f, 0.5f, 0.2f), // baseball bat
	CVector(0.0f, 0.4f, 0.1f), // hammer
	CVector(0.0f, 0.4f, 0.2f), // cleaver
	CVector(0.0f, 0.4f, 0.2f), // machete
	CVector(0.0f, 0.6f, 0.3f), // katana
	CVector(0.0f, 0.8f, 0.3f), // chainsaw
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
};

// who is hit by the move of this ped, with the sphere at a bone; FightStrike of LCS
bool
CPed::FightStrike()
{
	if (IsNotStriking())
		return false;

	sStrikeCandidate candidate;
	eWeaponType weaponType = GetWeapon()->m_eWeaponType;
	CWeaponInfo::GetWeaponInfo(weaponType);
	cPedFight *fight = GetFight(this);
	uint8 phaseIndex = fight->m_phase;
	sFightMove *move = &fight->GetFightMove();
	sFightMoveWeapon *moveWeapon = move->GetWeapon(this);
	uint8 group = moveWeapon->m_phases[phaseIndex].m_group;
	uint16 anim = moveWeapon->m_phases[phaseIndex].m_anim;
	_STL::vector<sStrikeCandidate> candidates;
	CVector dist;
	CVector pos = GetPosition();
	int32 bone = gpFightMoves->m_anims.GetBone(group, anim);
	float radius = gpFightMoves->m_anims.GetRadius(group, anim);
	CVector strikePos;
	GetPedBoneWorldPosition(strikePos, bone);
	CVector weaponOffset = Multiply3x3(GetMatrix(), aStrikeWeaponOffset[weaponType]);
	strikePos += weaponOffset;
	int32 onlyOpponent = gpFightMoves->m_anims.GetOnlyOpponent(group, anim);

	int32 i; // for both loops
	for (i = 0; i < m_numNearPeds + m_numNearNetPeds; i++) {
		if (i >= m_numNearPeds)
			candidate.m_ped = (CPed *)((cNetObjectStates *)m_nearNetPeds[i - m_numNearPeds])->m_pNetEntity;
		else
			candidate.m_ped = m_nearPeds[i];
		if (fight->m_opponent == candidate.m_ped || !onlyOpponent) {
			dist = candidate.m_ped->GetPosition() - pos;
			if (dist.MagnitudeSqr() < sq(candidate.m_ped->GetBoundRadius() + GetBoundRadius() + 4.0f)) {
				CVehicle *vehicle;
				candidate.bOnBike = false;
				if (i >= m_numNearPeds) {
					cNetPedStates *states = ((CNetPed *)candidate.m_ped)->m_pStates;
					candidate.m_state = ((cNetPedState *)states->Get())->m_nPedState;
					candidate.bInVehicle = ((cNetPedState *)states->Get())->InVehicle();
					if (candidate.bInVehicle)
						// not used, bOnBike is never set for the peds of others
						vehicle = candidate.m_ped->m_pMyVehicle;
				} else {
					candidate.m_state = candidate.m_ped->GetPedState();
					candidate.bInVehicle = candidate.m_ped->InVehicle();
					if (candidate.bInVehicle) {
						vehicle = candidate.m_ped->m_pMyVehicle;
						candidate.bOnBike = vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE;
					}
				}
				if (!GetFight(this)->HasHit(candidate.m_ped) || IsWeaponIn(weaponType, 1 << WEAPONTYPE_CHAINSAW)) {
					if ((candidate.m_ped->GetUsesCollision() || candidate.m_state == PED_DEAD || candidate.bOnBike) &&
						(GetPedInObjective() != FindPlayerPed() || candidate.m_ped == FindPlayerPed())) {
						candidate.bHit = false;
						candidates.push_back(candidate);
					}
				}
			}
		}
	}

	CEntity *entity =
		CWorld::TestSphereAgainstWorld(strikePos, radius, nil, false, true, false, true, false, false, false, false);
	if (entity) {
		if (entity->IsVehicle()) {
			CVehicle *vehicle = (CVehicle *)entity;
			if (!GetFight(this)->HasHit(vehicle)) {
				if (vehicle->m_vehType == VEHICLE_TYPE_CAR || vehicle->m_vehType == VEHICLE_TYPE_BIKE ||
					vehicle->m_vehType == VEHICLE_TYPE_BOAT || vehicle->m_vehType == VEHICLE_TYPE_JETSKI ||
					vehicle->m_vehType == VEHICLE_TYPE_HELI || vehicle->m_vehType == VEHICLE_TYPE_BICYCLE ||
					vehicle->m_vehType == VEHICLE_TYPE_QUAD || vehicle->m_vehType == VEHICLE_TYPE_PLANE) {
					if (vehicle->m_vehType == VEHICLE_TYPE_BICYCLE)
						DMAudio.PlayOneShot(m_audioEntityId, 204, GetWeapon()->m_eWeaponType << 8);
					else
						DMAudio.PlayOneShot(m_audioEntityId, 45, GetWeapon()->m_eWeaponType << 8);
					float damage = moveWeapon->m_damage * 0.01f;
					vehicle->VehicleDamage(
						vehicle->pHandling->GetMass() * damage, gaTempSphereColPoints[0].surfaceB.piece);
					vehicle->OccupantsReactToDamage(this);
					GetFight(this)->AddHit(vehicle);
				}
			}
		} else if (entity->IsObject()) {
			CObject *object = (CObject *)entity;
			if (!GetFight(this)->HasHit(object) && !object->bInfiniteMass &&
				object->m_fCollisionDamageMultiplier < 99.9f) {
				if (object->GetIsStatic()) {
					if (object->m_fUprootLimit <= 0.0f) {
						object->bIsStatic = false;
						object->AddToMovingList();
					}
				}
				if (!object->GetIsStatic()) {
					CVector dir = object->GetPosition() - strikePos;
					dir.Normalise();
					object->ApplyMoveForce((float)moveWeapon->m_damage * dir);
					GetFight(this)->AddHit(object);
				}
			} else if (((int32)object->GetCollisionDamageEffect() >= (int32)DAMAGE_EFFECT_SMASH_COMPLETELY ||
						   object->m_nHealth != 0) &&
				!object->bMeleeProof) {
				object->ObjectDamage(moveWeapon->m_damage, nil);
				GetFight(this)->AddHit(object);
			}
			object->m_nLastWeaponToDamage = weaponType;
		}
	}

	if (candidates.size() == 0)
		return false;

	bool useLine = move->GetHitMode() == 2;  // the hit goes on in front of the ped
	bool lineHit = false; // never set back
	int32 lineIndex;
	CColLine line;
	if (useLine) {
		line.p0 = strikePos;
		CVector side = strikePos - pos;
		side = DotProduct(side, GetRight()) * GetRight();
		line.p1 = line.p0 + GetForward() * gpFightMoves->m_anims.GetReach(group, anim) - side;
	}
	CColSphere sphere, lineSphere;
	for (i = 0; i < candidates.size(); i++) {
		if (candidates[i].bHit)
			continue;
		bool hit = false;
		CColModel *colModel = ((CPedModelInfo *)CModelInfo::GetModelInfo(candidates[i].m_ped->m_modelIndex))
								  ->AnimatePedColModelSkinnedWorld((RslElementGroup *)candidates[i].m_ped->m_rslObject);
		float minDist = 999999.0f;
		for (int32 j = 0; j < colModel->numSpheres && !candidates[i].bHit; j++) {
			const CColSphere &modelSphere = colModel->spheres[j];
			sphere = modelSphere;
			CVector center = sphere.center;
			float combinedRadius = sphere.radius + radius;
			CVector dist = center - strikePos;
			bool touching = dist.MagnitudeSqr() <= sq(combinedRadius);
			if (touching) {
				hit = true;
				break;
			}
			if (useLine) {
				CColPoint point;
				if (CCollision::ProcessLineSphere(line, sphere, point, minDist)) {
					lineHit = true;
					lineSphere = sphere;
					lineIndex = i;
				}
			}
		}
		if (lineHit) {
			hit = true;
			sphere = lineSphere;
			i = lineIndex;
		}
		if (hit) {
			CVector hitPos = sphere.center;
			CVector dir = GetPosition() - candidates[i].m_ped->GetPosition();
			int32 direction = GetDirection(candidates[i].m_ped->GetMatrix(), dir);
			FightHitPed(candidates[i].m_ped, strikePos, hitPos, direction, sphere.surface.piece, radius);
			candidates[i].bHit = true;
		}
	}
	return false;
}

// true: a hit does not start the answer of the fight move, only ReactToAttack
bool
CPed::OnlyReactsToHit(CPed *attacker, uint32 *byPlayer)
{
	bool result = false;
	if (!m_attachedTo || m_attachedTo->IsPed())
		result = true;
	if (attacker->IsPlayer())
		*byPlayer = 1;
	else
		*byPlayer = 0;
	if (attacker->IsGangMember() && !CanBeDamagedByThisGangMember(attacker))
		result = false;
	if (m_nPedType == attacker->m_nPedType && this != attacker->GetSeekTarget() || this == attacker->m_leader)
		result = (CGeneral::GetRandomNumber() & 0x1F) == 0;
	if (!IsPedInControl() && GetPedState() != PED_DRIVING) {
		*byPlayer = 0;
		result = false;
	}
	if (m_leader == attacker)
		result = false;
	if (CharCreatedBy == MISSION_CHAR && attacker->IsPlayer() && bIsPlayerFriend)
		result = false;
	return result;
}

// what the other players are told of a hit; nothing sends it any more
struct tNetHitMessage {
	uint16 m_size; // 0x00
	uint8 m_type; // 0x02
	RslV3 m_strikePos, m_hitPos, m_push; // 0x04
	float m_radius; // 0x28
	uint16 m_victim, m_attacker; // 0x2C, numbers of the peds
	int16 m_piece; // 0x30
	uint8 m_damage, m_direction, m_weapon, m_answer, m_move; // 0x32
};

static inline bool
CannotBeHitInFight(CPed *ped)
{
	return ped->bCannotBeHitInFight;
}

// a ped or the ped of another player is hit by the move of this one; FightHitPed of LCS
void
CPed::FightHitPed(
	CPhysical *entity, const CVector &strikePos, const CVector &hitPos, int32 direction, int16 piece, float radius)
{
	cPedFight *fight = GetFight(this);
	sFightMove *move = &fight->GetFightMove();
	sFightMoveWeapon *moveWeapon = move->GetWeapon(this);
	CPed *ped = nil;
	cNetPedStates *states = nil;
	if (entity->Is7())
		states = ((CNetPed *)entity)->m_pStates;
	else
		ped = (CPed *)entity;
	if (ped && CannotBeHitInFight(ped))
		return;
	eWeaponType weaponType = GetWeapon()->m_eWeaponType;
	CWeaponInfo::GetWeaponInfo(weaponType);
	if (ped) {
		if (ped->GetPedState() == PED_GETUP)
			return;
		int32 hisMove = GetFight(ped)->GetMove();
		if (gpFightMoves->GetMove(hisMove)->bCannotBeHit)
			return;
		if (gpFightMoves->IsInGroup(0, hisMove) && fight->m_next && !fight->m_next->IsOpponentGroup(0))
			return;
	}
	if (move->bHold && !fight->CanHold(this, ped))
		return;

	GetFight(this)->AddHit(entity);
	float damage = GetFight(this)->GetFightMove().GetWeapon(this)->m_damage;
	if (IsPlayer() && damage > 0.0f)
		CPad::GetPad(0)->StartShake(120, 120);
	if (!HasWeaponOf(this, 0xFFF))
		weaponType = WEAPONTYPE_UNARMED;
	uint8 answer = GetFight(this)->GetAnswer(this, moveWeapon, false);
	uint8 moveIndex = fight->GetMove();
	CVector push(0.0f, 0.0f, 0.0f);
	if (move->m_push != CVector(0.0f, 0.0f, 0.0f) && !move->bPush) {
		push = move->m_push;
		push = Multiply3x3(GetMatrix(), push);
		if (states)
			GetFight(this)->bWasPushed = true;
	}

	if (ped) {
		sFightMove *hitMove = gpFightMoves->GetMove(moveIndex);
		if (ped->GetPedState() != PED_DIE && ped->GetPedState() != PED_DEAD) {
			if (GetFight(ped)->GetFightMove().bBlock)
				damage *= 0.1f;
			ped->InflictDamage(this, weaponType, damage, (ePedPieceTypes)piece, direction, &strikePos);
		} else if (CGame::nastyGame && HasWeaponOf(this, 1 << WEAPONTYPE_CHAINSAW)) {
			CVector dir = GetPosition() - ped->GetPosition();
			CVector pos = strikePos;
			dir *= 1.0f / (dir.Magnitude() * 20.0f);
			for (int32 i = 0; i < 2; i++) {
				CVector bloodDir = 1.0f / (dir.Magnitude() * 10.0f) * dir;
				bloodDir.x += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
				bloodDir.y += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
				bloodDir.z += CGeneral::GetRandomNumberInRange(0.1f, 0.2f);
				CParticle::AddParticle((tParticleType)6, pos, bloodDir, nil, 0.0f, 0, 0, 0, 0);
				CParticle::AddParticle((tParticleType)8, pos, dir, nil, 0.0f, 0, 0, 0, 0);
			}
		}
		uint32 byPlayer = 0;
		if (!ped->OnlyReactsToHit(this, &byPlayer)) {
			if (answer == 0xFF || !gpFightMoves->GetMove(answer)->bHold)
				GetFight(ped)->GetHit(ped, hitMove, weaponType, direction, true, this);
			if (byPlayer)
				ped->unk_219ff8();
		} else {
			ped->ReactToAttack(this);
			if (!ped->InVehicle()) {
				((cFightAttackers *)GetFightAttackers())->Force(ped);
				if (push != CVector(0.0f, 0.0f, 0.0f)) {
					ped->bIsStanding = false;
					ped->ApplyMoveForce(push);
				}
				if (fight->m_opponent == ped || !fight->GetFightMove().bHold) {
					if (GetFight(ped)->bIsHolding) {
						int32 hisAnswer = GetFight(ped)->GetAnswer(ped, moveWeapon, true);
						if (hisAnswer != 0xFF && hisAnswer != GetFight(ped)->GetMove())
							GetFight(ped)->EndHold(ped, true);
					}
					GetFight(this)->GetHit(this, hitMove, weaponType, 4, false, this);
					fight->GetFightMove().GetWeapon(this);
					GetFight(ped)->GetHit(ped, hitMove, weaponType, direction, true, this);
				}
				sFightMove *newMove = &fight->GetFightMove();
				sFightMoveWeapon *newWeapon = newMove->GetWeapon(this);
				GetFight(ped)->GetMove();
				if (newMove->bHold && newWeapon->m_damage == 0 && !fight->bIsHolding && fight->m_opponent == ped) {
					fight->StartHold(this);
					if (ped->GetPedState() != PED_FIGHT)
						ped->SetPedState(PED_FIGHT);
				}
				ped->StartFightWithNoise(this, moveWeapon->m_damage != 0);
			}
		}
		fight->PlaySound(this, fight->GetMove(), weaponType, true);
		CVector dir = strikePos - hitPos;
		dir.Normalise();
		fight->DoHitEffects(ped, fight->GetMove(), weaponType, strikePos, dir, radius);
	} else if (states) {
		GetFight(this)->GetHit(this, move, weaponType, 4, false, this);
		fight->PlaySound(this, fight->GetMove(), weaponType, true);
		CVector dir = strikePos - hitPos;
		dir.Normalise();
		fight->DoHitEffects(entity, fight->GetMove(), weaponType, strikePos, dir, radius);
		tNetHitMessage message;
		message.m_size = sizeof(message);
		message.m_type = gNetMsgFightHitPed.m_number;
		message.m_damage = damage;
		message.m_victim = states->m_nNumber;
		message.m_attacker = gNetGame.FindStates(this)->m_nNumber;
		message.m_piece = piece;
		message.m_direction = direction;
		message.m_weapon = weaponType;
		message.m_answer = answer;
		message.m_move = moveIndex;
		message.m_strikePos.x = strikePos.x;
		message.m_strikePos.y = strikePos.y;
		message.m_strikePos.z = strikePos.z;
		message.m_hitPos.x = hitPos.x;
		message.m_hitPos.y = hitPos.y;
		message.m_hitPos.z = hitPos.z;
		message.m_push.x = push.x;
		message.m_push.y = push.y;
		message.m_push.z = push.z;
		message.m_radius = radius;
	}
}

// new in VCS: ties the opponent to this ped, hand to body, by the bones of the two animations
void
CPed::HoldPed(CPed *opponent)
{
	if (!opponent)
		return;
	if (GetPedState() != PED_FIGHT) {
		GetFight(this)->SetSpecialMove(SPECIALMOVE_IDLE, this, true);
		GetFight(opponent)->SetSpecialMove(SPECIALMOVE_IDLE, opponent, true);
		return;
	}
	cPedFight *fight = GetFight(this);
	if (!fight->m_assoc)
		return;
	uint8 phaseIndex = fight->m_phase;
	sFightMoveWeapon *moveWeapon = fight->GetFightMove().GetWeapon(this);
	uint8 group = moveWeapon->m_phases[phaseIndex].m_group;
	uint16 anim = moveWeapon->m_phases[phaseIndex].m_anim;
	int32 bone = gpFightMoves->m_anims.GetBone(group, anim);
	sFightAnim *fightAnim = gpFightMoves->m_anims.Find(group, anim);
	if (!bone || !fightAnim)
		return;
	CVector pos;
	GetPedBoneWorldPosition(pos, bone);

	cPedFight *hisFight = GetFight(opponent);
	if (!hisFight->m_assoc)
		return;
	uint8 hisPhaseIndex = hisFight->m_phase;
	sFightMoveWeapon *hisMoveWeapon = hisFight->GetFightMove().GetWeapon(opponent);
	uint8 hisGroup = hisMoveWeapon->m_phases[hisPhaseIndex].m_group;
	uint16 hisAnim = hisMoveWeapon->m_phases[hisPhaseIndex].m_anim;
	int32 hisBone = gpFightMoves->m_anims.GetBone(hisGroup, hisAnim);
	sFightAnim *hisFightAnim = gpFightMoves->m_anims.Find(hisGroup, hisAnim);
	if (!hisBone || !hisFightAnim)
		return;
	CVector hisPos;
	opponent->GetPedBoneWorldPosition(hisPos, hisBone);

	opponent->m_attachedTo = this;
	CVector hisPosition = opponent->GetPosition();
	CVector hisOffset = hisPos - hisPosition;
	CVector handOffset = Multiply3x3(opponent->GetMatrix(), hisFightAnim->m_offset);
	hisOffset += handOffset;
	hisOffset = Multiply3x3(hisOffset, GetMatrix());
	CVector myOffset = pos - GetPosition();
	myOffset = Multiply3x3(myOffset, GetMatrix());
	myOffset += fightAnim->m_offset;
	myOffset = myOffset - hisOffset;
	opponent->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	opponent->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
	opponent->m_vecAttachOffset = myOffset;
	opponent->m_attachRotStep = 0.0f;
	int32 lookMode = GetFight(opponent)->GetLookMode(opponent);
	if (lookMode != 5)
		if (lookMode & 1)
			opponent->m_attachType = 0;
		else
			opponent->m_attachType = 2;
}

// called at the end of the animation of a move
void
FightAnimCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (!ped->IsPlayer() && ped->GetPedState() != PED_FIGHT && !ped->IsPlayingFullBodyAnim(assoc))
		ped->SetMoveAnim(assoc);
	if (GetFight(ped)->m_assoc == assoc && assoc->flags & ASSOC_PARTIAL)
		GetFight(ped)->StopPartial(ped);
}

void *
CPed::GetFightObject()
{
	return &m_fight;
} // 0x1D0180
void *
CPed::unk_vt74()
{
	return &m_fight;
} // 0x1D0188
void *
CPed::GetFightAttackers()
{
	return &m_attackers;
} // 0x1D0190

void
CPed::SetPointGunAt(CEntity *to, bool keepAttack)
{
	CWeaponInfo *curWeapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	if (curWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE)
		return;
	if (!CanBeInterrupted())
		return;
	if (to) {
		SetLookFlag(to, true, true);
		SetAimFlag(to);
		SetLookTimer(INT32_MAX);
	}
	if (GetPedState() == PED_AIM_GUN && unk_199bb8() && GetWeapon()->m_eWeaponType == WEAPONTYPE_COLT45) {
		CAnimBlendAssociation *assoc = GetAnimAssociation(GetClump(), ANIM_ATTACK_3);
		if (!assoc)
			assoc = GetAnimAssociation(GetClump(), (AnimationId)172);
		if (assoc && assoc->currentTime > 11 / 30.0f)
			assoc->SetCurrentTime(11 / 30.0f);
	}
	if (GetPedState() == PED_AIM_GUN || GetPedState() == PED_UNK_50 || (bIsDucking && !IsPlayer()) ||
		m_nWaitState == WAITSTATE_PLAYANIM_DUCK)
		return;
	if (GetPedState() != PED_ATTACK)
		SetStoredState();
	if (GetPedState() == PED_PASSENGER)
		SetPedState(PED_UNK_50);
	else if (!(keepAttack && IsPlayer() && GetPedState() == PED_ATTACK &&
				 (GetWeaponBit() & (WEAPONBIT(SHOTGUN) | WEAPONBIT(SPAS12_SHOTGUN) | WEAPONBIT(STUBBY_SHOTGUN)))))
		SetPedState(PED_AIM_GUN);
	bIsPointingGunAt = true;
	SetMoveState(PEDMOVE_STILL);
	CAnimBlendAssociation *aimAssoc;
	if (!curWeapon->CanAimWithArm()) {
		AnimationId moveAnims[] = { ANIM_STD_RUNFAST, ANIM_STD_RUNSTOP1, ANIM_STD_RUNSTOP2 };
		for (int i = 0; i < 3; i++) {
			aimAssoc = GetAnimAssociation(GetClump(), moveAnims[i]);
			if (aimAssoc) {
				aimAssoc->blendDelta = -15.0f;
				aimAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
	}
	if (bCrouchWhenShooting && bIsDucking && GetCrouchFireAnim(curWeapon)) {
		AnimationId anim = GetCrouchFireAnim(curWeapon);
		aimAssoc = GetAnimAssociation(GetClump(), anim);
	} else {
		aimAssoc = GetAnimAssociation(GetClump(), ANIM_WEAPON_FIRE);
	}
	if ((!aimAssoc || aimAssoc->blendDelta < 0.0f) && !bAimsFromVehicle && !bPlaysAnim414) {
		if (bCrouchWhenShooting && bIsDucking && GetCrouchFireAnim(curWeapon)) {
			AssocGroupId group = curWeapon->GetAnimToPlay();
			AnimationId anim = GetCrouchFireAnim(curWeapon);
			aimAssoc = BlendAnimation(GetClump(), group, anim, 4.0f);
		} else if (m_nPedType == PEDTYPE_COP && GetObjective() != (eObjective)46 &&
			(GetWeaponBit() & WEAPONBIT(COLT45))) {
			aimAssoc = nil;
		} else if (!IsPlayer() && m_nPedType != PEDTYPE_COP && (GetWeaponBit() & WEAPONBIT(COLT45))) {
			if ((m_randomSeed & 3) == 1)
				aimAssoc = BlendAnimation(GetClump(), ASSOCGRP_STD, (AnimationId)172, 8.0f);
			else
				aimAssoc = BlendAnimation(GetClump(), ASSOCGRP_COLT, ANIM_ATTACK_3, 8.0f);
		} else {
			aimAssoc = AddAnimation(GetClump(), curWeapon->GetAnimToPlay(), ANIM_WEAPON_FIRE);
		}
		if (aimAssoc) {
			aimAssoc->blendAmount = 0.0f;
			aimAssoc->blendDelta = 8.0f;
		}
	}
	if (to && !IsPlayer())
		Say(137);
}

void
CPed::PointGunAt()
{
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	if (weaponInfo->m_eWeaponFire == WEAPON_FIRE_MELEE)
		return;
	CAnimBlendAssociation *weaponAssoc = GetAnimAssociation(GetClump(), ANIM_WEAPON_FIRE);
	float animLoopStart = weaponInfo->m_fAnimLoopStart;
	if (!weaponAssoc || weaponAssoc->blendDelta < 0.0f) {
		if (GetCrouchFireAnim(weaponInfo)) {
			{
				AnimationId anim = GetCrouchFireAnim(weaponInfo);
				weaponAssoc = GetAnimAssociation(GetClump(), anim);
			}
			animLoopStart = weaponInfo->m_fAnim2LoopStart;
		}
	}
	if (weaponAssoc && weaponAssoc->currentTime > animLoopStart * 0.4f) {
		weaponAssoc->SetCurrentTime(animLoopStart);
		weaponAssoc->flags &= ~ASSOC_RUNNING;
		if (bIsDucking)
			m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
		if (CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM))
			m_pedIK.SetFlag(CPedIK::AIMS_WITH_ARM);
		else
			m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
	}
}

void
CPed::ClearPointGunAt()
{
	CAnimBlendAssociation *animAssoc;
	CWeaponInfo *weaponInfo;
	if (bIsAimingGun)
		ClearLookFlag();
	ClearAimFlag();
	bIsPointingGunAt = false;
	if (!IsShootingPassenger() && (GetPedState() == PED_AIM_GUN || GetPedState() == PED_ATTACK)) {
		SetPedState(PED_IDLE);
		RestorePreviousState();
	}
	weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	animAssoc = GetAnimAssociation(GetClump(), ANIM_WEAPON_FIRE);
	if (!animAssoc || animAssoc->blendDelta < 0.0f) {
		if (GetCrouchFireAnim(weaponInfo)) {
			AnimationId anim = GetCrouchFireAnim(weaponInfo);
			animAssoc = GetAnimAssociation(GetClump(), anim);
		}
	}
	if (animAssoc) {
		animAssoc->blendDelta = -4.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
}

void
CPed::SetAttack(CEntity *victim)
{
	CPed *victimPed = nil;
	CWeaponInfo *curWeapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	CAnimBlendAssociation *animAssoc;
	if (victim && victim->IsPed())
		victimPed = (CPed *)victim;
	if (GetIsInWater())
		return;
	if (curWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE) {
		StartFight(victimPed);
		return;
	}
	if (CTimer::GetTimeInMilliseconds() < m_attackTimer || m_nWaitState == WAITSTATE_SURPRISE ||
		(bIsDucking && !bCrouchWhenShooting))
		return;
	if ((GetPedState() == PED_FIGHT || GetPedState() == PED_AIM_GUN || GetPedState() == PED_IDLE) &&
		(GetFight(this)->bIsHeld || GetFight(this)->unk_125F78() ||
			GetFight(this)->GetFightMove().CannotBeInterrupted()))
		return;
	if (victim) {
		CVector dist = GetPosition() - victim->GetPosition();
		if (dist.Magnitude2D() < 1.6f && Abs(dist.z) > 3.0f)
			return;
	}
	if ((GetReloadAnim(curWeapon) && GetAnimAssociation((RslElementGroup *)m_rslObject, GetReloadAnim(curWeapon))) ||
		(GetCrouchReloadAnim(curWeapon) &&
			GetAnimAssociation((RslElementGroup *)m_rslObject, GetCrouchReloadAnim(curWeapon)))) {
		if (!IsPlayer() || GetPedState() != PED_ATTACK || ((CPlayerPed *)this)->m_bHaveTargetSelected)
			bIsAttacking = false;
		else
			bIsAttacking = true;
		return;
	}
	if (GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED || GetWeapon()->m_eWeaponType == WEAPONTYPE_BRASSKNUCKLE ||
		curWeapon->IsFlagSet(WEAPONFLAG_FIGHTMODE)) {
		if (!IsPlayer() &&
			(GetPedState() == PED_FIGHT || (GetMoveState() == PEDMOVE_NONE || GetMoveState() == PEDMOVE_STILL) ||
				(m_pedStats->m_flags & STAT_SHOPPING_BAGS) || !GetMeleeStartAnim(curWeapon))) {
			CGeneral::GetRandomNumber();
			StartFight(victimPed);
		} else {
			if (GetMeleeStartAnim(curWeapon) && GetPedState() != PED_ATTACK) {
				SetPedState(PED_ATTACK);
				bIsAttacking = false;
				animAssoc = BlendAnimation(
					(RslElementGroup *)m_rslObject, curWeapon->GetAnimToPlay(), GetMeleeStartAnim(curWeapon), 8.0f);
				animAssoc->SetRun();
				if (animAssoc->currentTime == animAssoc->hierarchy->totalLength)
					animAssoc->SetCurrentTime(0.0f);
				animAssoc->SetFinishCallback(FinishedAttackCB, this);
			}
		}
		return;
	}
	if (GetMeleeStartAnim(curWeapon) &&
		((IsPlayer() && ((CPlayerPed *)this)->m_fMoveSpeed >= 1.0f) || GetMoveState() == PEDMOVE_WALK ||
			GetMoveState() == (eMoveState)6 || GetMoveState() == PEDMOVE_RUN)) {
		if (GetPedState() != PED_ATTACK) {
			SetPedState(PED_ATTACK);
			bIsAttacking = false;
			animAssoc = BlendAnimation(
				(RslElementGroup *)m_rslObject, curWeapon->GetAnimToPlay(), GetMeleeStartAnim(curWeapon), 8.0f);
			animAssoc->SetRun();
			if (animAssoc->currentTime == animAssoc->hierarchy->totalLength)
				animAssoc->SetCurrentTime(0.0f);
			animAssoc->SetFinishCallback(FinishedAttackCB, this);
		}
		return;
	}
	SetSeekTarget(victim);
	if (curWeapon->IsFlagSet(WEAPONFLAG_CANAIM) && curWeapon->m_eWeaponFire != WEAPON_FIRE_MELEE) {
		CVector aimPos;
		aimPos = GetForward() * 0.2f + GetRight() * 0.1f + GetPosition();
		aimPos += GetUp() * 0.35f;
		CEntity *obstacle = CWorld::TestSphereAgainstWorld(aimPos, 0.2f, nil, true, false, false, true, false, false);
		if (obstacle && !IsShootThrough(gaTempSphereColPoints[0].surfaceB.type)) {
			if (!IsPlayer()) {
				bObstacleShowedUpDuringKillObjective = true;
				m_shootTimer = 0;
				SetAttackTimer(nCloseBlockedLosWaitTime);
				m_shotTime = CTimer::GetTimeInMilliseconds();
			}
			return;
		}
		m_pLookTarget = victim;
		if (m_pLookTarget)
			m_pLookTarget->RegisterReference(&m_pLookTarget);
		if (m_pLookTarget)
			SetAimFlag(m_pLookTarget);
		else if (curWeapon->CanAimWithArm())
			SetAimFlag(m_fRotationCur);
		else if (this == FindPlayerPed() && TheCamera.Cams[0].Using3rdPersonMouseCam()) {
			SetAimFlag(m_fRotationCur);
			((CPlayerPed *)this)->m_fFPSMoveHeading = TheCamera.Find3rdPersonQuickAimPitch();
		}
	}
	if (GetPedState() == PED_ATTACK || GetPedState() == PED_SNIPER_MODE ||
		(IsPlayer() && FindPlayerPed() && FindPlayerPed()->bForcedFreeAim && GetWeapon() &&
			(GetWeapon()->m_eWeaponType == WEAPONTYPE_LASERSCOPE ||
				GetWeapon()->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE))) {
		bIsAttacking = true;
		return;
	}
	if (IsPlayer())
		CPad::GetPad(0)->ResetAverageWeapon();
	else if (victimPed && !victimPed->IsPedInControl()) {
		if (GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT && victimPed->GetPedState() == PED_GETUP)
			SetWaitState(WAITSTATE_SURPRISE, nil);
		SetLookFlag(victim, true, true);
		SetLookTimer(100);
		return;
	}
	uint8 pointBlankStatus;
	if ((curWeapon->m_eWeaponFire == WEAPON_FIRE_INSTANT_HIT ||
			GetWeapon()->m_eWeaponType == WEAPONTYPE_FLAMETHROWER) &&
		TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON &&
		TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON_RUNABOUT &&
		TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER &&
		TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER_RUNABOUT &&
		TheCamera.PlayerWeaponMode.Mode != CCam::MODE_CAMERA && TheCamera.PlayerWeaponMode.Mode != CCam::MODE_47 &&
		TheCamera.PlayerWeaponMode.Mode != CCam::MODE_HELICANNON_1STPERSON &&
		(!IsPlayer() || (IsPlayer() && !((CPlayerPed *)this)->GetFreeAim())) &&
		(pointBlankStatus = CheckForPointBlankPeds(victimPed, IsPlayer())) != NO_POINT_BLANK_PED) {
		ClearAimFlag();
		if (pointBlankStatus == POINT_BLANK_FOR_WANTED_PED || (!victimPed && (IsPlayer() || !m_carInObjective)))
			StartFight(victimPed);
		return;
	}
	if (!curWeapon->IsFlagSet(WEAPONFLAG_CANAIM))
		SetSeekTarget(nil);
	if (GetPedState() != PED_AIM_GUN && GetPedState() != PED_UNK_50)
		SetStoredState();
	GetFight(this)->SetOpponent(this, nil, true);
	SetPedState(PED_ATTACK);
	SetMoveState(PEDMOVE_STILL);
	if (bCrouchWhenShooting && bIsDucking && GetCrouchFireAnim(curWeapon)) {
		animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetCrouchFireAnim(curWeapon));
		if (animAssoc)
			if (faststrcmp(CAnimManager::Instance()
							   ->GetAnimAssociation(curWeapon->GetAnimToPlay(), GetCrouchFireAnim(curWeapon))
							   ->hierarchy->name,
					animAssoc->hierarchy->name))
				delete animAssoc;
		animAssoc = BlendAnimation(
			(RslElementGroup *)m_rslObject, curWeapon->GetAnimToPlay(), GetCrouchFireAnim(curWeapon), 8.0f);
		animAssoc->SetRun();
		if (animAssoc->currentTime == animAssoc->hierarchy->totalLength)
			animAssoc->SetCurrentTime(0.0f);
	} else {
		float animDelta = 8.0f;
		if (curWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE)
			animDelta = 1000.0f;
		AssocGroupId group = curWeapon->GetAnimToPlay();
		AnimationId fireAnim;
		uint8 pedOnGround;
		if (GetThrowAnim(curWeapon))
			fireAnim = GetThrowAnim(curWeapon);
		else if (CGame::nastyGame && GetFireAnimGround(curWeapon, false) &&
			((pedOnGround = CheckForPedsOnGroundToAttack(this, nil)) > PED_IN_FRONT_OF_ATTACKER ||
				(pedOnGround == NO_PED && bIsStanding && m_pCurSurface && m_pCurSurface->IsVehicle()))) {
			AnimationId groundAnim = GetFireAnimGround(curWeapon, false);
			fireAnim = groundAnim;
		} else
			fireAnim = GetFireAnimNotDucking(curWeapon);
		if (!IsPlayer() && m_nPedType != PEDTYPE_COP && (GetWeaponBit() & WEAPONBIT(COLT45))) {
			if ((m_randomSeed & 3) == 1) {
				group = ASSOCGRP_STD;
				fireAnim = (AnimationId)172;
			} else {
				group = ASSOCGRP_COLT;
				fireAnim = ANIM_ATTACK_3;
			}
		}
		animAssoc = GetAnimAssociation(GetClump(), fireAnim);
		if (animAssoc)
			if (faststrcmp(CAnimManager::Instance()->GetAnimAssociation(group, fireAnim)->hierarchy->name,
					animAssoc->hierarchy->name))
				delete animAssoc;
		if (!bAimsFromVehicle && !bPlaysAnim414 && CStreaming::HasModelLoaded(curWeapon->m_nModelId)) {
			// the free aim of the player with the two small submachine guns starts out of the standing animation, a
			// moment later
			bool fromIdle = false;
			if (IsPlayer() && ((CPlayerPed *)this)->GetFreeAim() && group == ASSOCGRP_UZI &&
				fireAnim == ANIM_WEAPON_FIRE &&
				(GetWeapon()->m_eWeaponType == WEAPONTYPE_SILENCED_INGRAM ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_TEC9))
				fromIdle = true;
			if (fromIdle && !GetAnimAssociation(GetClump(), ANIM_STD_IDLE) &&
				!GetAnimAssociation(GetClump(), ANIM_STD_WALK) && !GetAnimAssociation(GetClump(), ANIM_STD_RUN))
				BlendAnimation(GetClump(), (AssocGroupId)32, ANIM_STD_IDLE, 100.0f);
			animAssoc = BlendAnimation(GetClump(), group, fireAnim, animDelta);
			animAssoc->SetRun();
			if (animAssoc->currentTime == animAssoc->hierarchy->totalLength)
				animAssoc->SetCurrentTime(0.0f);
			if (fromIdle && animAssoc->currentTime < 0.41222f) {
				animAssoc->SetCurrentTime(0.41222f);
				animAssoc->blendAmount = 1.0f;
			}
		}
	}
	if (animAssoc)
		animAssoc->SetFinishCallback(FinishedAttackCB, this);
}

void
CPed::ClearAttack()
{
	if (GetPedState() != PED_ATTACK)
		return;
	if (this == FindPlayerPed() && TheCamera.Using1stPersonWeaponMode()) {
		SetPointGunAt(NULL);
	} else if (bIsPointingGunAt) {
		if (m_pLookTarget)
			SetPointGunAt(m_pLookTarget);
		else
			ClearPointGunAt();
	} else if (GetObjective() == OBJECTIVE_NONE) {
		RestorePreviousState();
	} else {
		SetIdle();
	}
}

void
CPed::ClearAttackByRemovingAnim()
{
	if (GetPedState() != PED_ATTACK)
		return;
	CWeaponInfo *weapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	CAnimBlendAssociation *weaponAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetPrimaryFireAnim(weapon));
	if (!weaponAssoc) {
		if (GetCrouchFireAnim(weapon))
			weaponAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetCrouchFireAnim(weapon));
	}
	if (!weaponAssoc) {
		if (GetFinishingAttackAnim(weapon))
			weaponAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetFinishingAttackAnim(weapon));
	}
	if (!weaponAssoc) {
		if (GetSecondFireAnim(weapon))
			weaponAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetSecondFireAnim(weapon));
	}
	if (!weaponAssoc) {
		if (Get3rdFireAnim(weapon))
			weaponAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, Get3rdFireAnim(weapon));
	}
	if (weaponAssoc) {
		weaponAssoc->blendDelta = -8.0f;
		weaponAssoc->flags &= ~ASSOC_RUNNING;
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		weaponAssoc->SetDeleteCallback(FinishedAttackCB, this);
	} else {
		ClearAttack();
	}
}

void
CPed::FinishedAttackCB(CAnimBlendAssociation *attackAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CAnimBlendAssociation *assoc = nil;
	CWeaponInfo *weapon = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType);

	if (ped->GetPedState() != PED_ATTACK) {
		if (ped->bIsDucking && ped->IsPedInControl() && ped->GetPedState() != PED_FIGHT) {
			if (GetCrouchReloadAnim(weapon))
				assoc = ped->GetAnimAssociation((RslElementGroup *)ped->m_rslObject, GetCrouchReloadAnim(weapon));

			if (GetCrouchFireAnim(weapon) && attackAssoc) {
				if (attackAssoc->animId == GetCrouchFireAnim(weapon) && !assoc) {
					assoc = ped->BlendAnimation(
						(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 8.0f);
					assoc->SetCurrentTime(assoc->hierarchy->totalLength);
					assoc->flags &= ~ASSOC_RUNNING;
				}
			}
		}
		return;
	}
	if (attackAssoc && attackAssoc->animId == ANIM_THROWABLE_START_THROW && weapon->m_AnimToPlay == ASSOCGRP_THROW) {
		if ((ped->IsPlayer() && !((CPlayerPed *)ped)->m_bHaveTargetSelected && ped->GetWeapon()->m_eWeaponType != 14) ||
			!ped->IsPlayer()) {
			attackAssoc->blendDelta = -1000.0f;
			attackAssoc =
				ped->AddAnimation((RslElementGroup *)ped->m_rslObject, weapon->m_AnimToPlay, ANIM_THROWABLE_THROW);
		} else {
			attackAssoc->blendDelta = -1000.0f;
			attackAssoc =
				ped->AddAnimation((RslElementGroup *)ped->m_rslObject, weapon->m_AnimToPlay, ANIM_THROWABLE_THROWU);
		}
		attackAssoc->SetFinishCallback(FinishedAttackCB, ped);
		FlushCache(0);
		return;
	}
	if (ped->bIsDucking && ped->bCrouchWhenShooting) {
		if (GetCrouchReloadAnim(weapon))
			assoc = ped->GetAnimAssociation((RslElementGroup *)ped->m_rslObject, GetCrouchReloadAnim(weapon));

		if (GetCrouchFireAnim(weapon) && attackAssoc) {
			if (attackAssoc->animId == GetCrouchFireAnim(weapon) && !assoc) {
				assoc =
					ped->BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 8.0f);
				assoc->SetCurrentTime(assoc->hierarchy->totalLength);
				assoc->flags &= ~ASSOC_RUNNING;
			}
		}
	} else if (GetSecondFireAnim(weapon) && ped->bIsAttacking && weapon->m_AnimToPlay != ASSOCGRP_THROW) {
		if (GetFireAnimGround(weapon, false))
			assoc = ped->GetAnimAssociation((RslElementGroup *)ped->m_rslObject, GetFireAnimGround(weapon, false));
		else
			assoc = ped->GetAnimAssociation((RslElementGroup *)ped->m_rslObject, ANIM_STD_KICKGROUND);
		if (assoc && (assoc->blendAmount > 0.95f || assoc->blendDelta > 0.0f))
			return;

		if (attackAssoc && attackAssoc->animId == ANIM_MELEE_ATTACK)
			attackAssoc = ped->BlendAnimation(
				(RslElementGroup *)ped->m_rslObject, weapon->GetAnimToPlay(), GetSecondFireAnim(weapon), 8.0f);
		else
			attackAssoc = ped->BlendAnimation(
				(RslElementGroup *)ped->m_rslObject, weapon->GetAnimToPlay(), ANIM_MELEE_ATTACK, 8.0f);
		attackAssoc->SetFinishCallback(FinishedAttackCB, ped);
		FlushCache(0);
		return;
	} else {
		if (attackAssoc && attackAssoc->animId == ANIM_MELEE_ATTACK && weapon->m_AnimToPlay == ASSOCGRP_UNARMED) {
			attackAssoc->blendDelta = -8.0f;
			attackAssoc->flags |= ASSOC_DELETEFADEDOUT;
			ped->ClearAttack();
			FlushCache(0);
			return;
		}
		if (attackAssoc && weapon->m_AnimToPlay == ASSOCGRP_THROW) {
			if ((attackAssoc->GetAnimId() == ANIM_THROWABLE_THROW ||
					attackAssoc->GetAnimId() == ANIM_THROWABLE_THROWU) &&
				ped->GetWeapon()->m_nAmmoTotal > 0) {
				ped->RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType)->m_nModelId);
				ped->AddWeaponModel(CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType)->m_nModelId);
			}
		}
	}
	if (!ped->bIsAttacking) {
		ped->ClearAttack();
		FlushCache(0);
	}
}

void
CPed::FinishedReloadCB(CAnimBlendAssociation *reloadAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CAnimBlendAssociation *assoc = nil;
	CWeaponInfo *weapon = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType);

	if (ped->GetPedState() == PED_DEAD || ped->GetPedState() == PED_DIE)
		return;

	if (ped->bIsDucking && ped->bCrouchWhenShooting) {
		if (GetCrouchFireAnim(weapon)) {
			AnimationId anim = GetCrouchFireAnim(weapon);
			assoc = ped->GetAnimAssociation(ped->GetClump(), anim);
		}

		if (GetCrouchReloadAnim(weapon) && reloadAssoc) {
			if (reloadAssoc->animId == GetCrouchReloadAnim(weapon) && !assoc) {
				assoc = ped->BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 8.0f);
				assoc->SetCurrentTime(assoc->hierarchy->totalLength);
				assoc->flags &= ~ASSOC_RUNNING;
			}
		}
	} else if (weapon->IsFlagSet(WEAPONFLAG_RELOAD_LOOP2START) && ped->bIsAttacking) {
		{
			AssocGroupId group = weapon->GetAnimToPlay();
			AnimationId anim = GetPrimaryFireAnim(weapon);
			assoc = ped->BlendAnimation(ped->GetClump(), group, anim, 8.0f);
		}
		assoc->SetFinishCallback(FinishedAttackCB, ped);
		assoc->SetRun();
		if (assoc->currentTime == reloadAssoc->hierarchy->totalLength)
			assoc->SetCurrentTime(MaxOp(weapon->m_fAnimLoopStart - 0.04f, 0.0f));
		else if (assoc->currentTime < weapon->m_fAnimLoopStart)
			assoc->SetCurrentTime(MaxOp(weapon->m_fAnimLoopStart - 0.04f, 0.0f));
	}

	if (ped == FindPlayerPed() && ((CPlayerPed *)ped)->GetFreeAim()) {
		ped->SetWeaponLockOnTarget(((CPlayerPed *)ped)->GetFreeAimTarget());
		ped->SetPointGunAt(((CPlayerPed *)ped)->GetFreeAimTarget());
	}
}

uint8
CPed::CheckForPointBlankPeds(CPed *pedToVerify, bool unk)
{
	for (uint8 i = 0; i < GetNumNearPeds(this); i++) {
		CPed *nearPed = GetNearPed(this, i);
		if (!pedToVerify || pedToVerify == nearPed) {
			if (IsPointBlankRange(nearPed)) {
				float neededAngle = CGeneral::LimitRadianAngle(CGeneral::GetRadianAngleBetweenPoints(
					nearPed->GetPosition().x, nearPed->GetPosition().y, GetPosition().x, GetPosition().y));
				float neededTurn = Abs(neededAngle - CGeneral::LimitRadianAngle(m_fRotationCur));
				if (neededTurn > PI)
					neededTurn = TWOPI - neededTurn;
				int32 state = ::GetPedState(nearPed);
				if (!unk &&
					((state == PED_FALL || state == PED_GETUP) || state == PED_DIE || state == PED_DEAD ||
						state == PED_DIVE_AWAY))
					break;
				if (neededTurn < CAN_SEE_ENTITY_ANGLE_THRESHOLD) {
					if (pedToVerify != nearPed) {
						bHasPointBlankPed = true;
						return POINT_BLANK_FOR_SOMEONE_ELSE;
					} else {
						bHasPointBlankPed = true;
						return POINT_BLANK_FOR_WANTED_PED;
					}
				}
			}
		}
	}
	bHasPointBlankPed = false;
	return NO_POINT_BLANK_PED;
}

// within reach of a shot from the hip; a little further for a ped who was so already
bool
CPed::IsPointBlankRange(CPed *ped)
{
	if (ped) {
		float range = 1.1f;
		if (GetWeapon()->IsType2Handed())
			range = 1.6f;
		if (bHasPointBlankPed)
			range += 0.2f;
		CVector dist = ped->GetPosition() - GetPosition();
		return dist.MagnitudeSqr() < SQR(range);
	}
	return false;
}

// the player aims freely out of a vehicle: every call is a shot
static inline bool
IsAimingFreelyOutOfVehicle(CPed *ped)
{
	return ((CPlayerPed *)ped)->m_bFreeAim && ped->m_pMyVehicle && ped->InVehicle();
}

void
CPed::Attack()
{
	CAnimBlendAssociation *weaponAnimAssoc;
	float weaponAnimTime;
	float animLoopEnd;
	CWeaponInfo *ourWeapon;
	bool attackShouldContinue;
	CAnimBlendAssociation *reloadAnimAssoc;
	CAnimBlendAssociation *throwAssoc;
	float delayBetweenAnimAndFire;
	float animLoopStart;
	CVector firePos;
	if (GetPedState() == PED_FIGHT)
		return;
	ourWeapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	weaponAnimAssoc = NULL;
	attackShouldContinue = !!bIsAttacking;
	reloadAnimAssoc = NULL;
	throwAssoc = NULL;
	animLoopStart = ourWeapon->m_fAnimLoopStart;
	animLoopEnd = ourWeapon->m_fAnimLoopEnd;
	delayBetweenAnimAndFire = ourWeapon->m_fAnimFrameFire;
	if (bIsDucking) {
		if (GetCrouchFireAnim(ourWeapon) && bCrouchWhenShooting) {
			weaponAnimAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetCrouchFireAnim(ourWeapon));
			if (weaponAnimAssoc) {
				animLoopStart = ourWeapon->m_fAnim2LoopStart;
				animLoopEnd = ourWeapon->m_fAnim2LoopEnd;
				delayBetweenAnimAndFire = ourWeapon->m_fAnim2FrameFire;
			}
		}
	} else if (m_nPedType == PEDTYPE_COP && Get3rdFireAnim(ourWeapon)) {
		weaponAnimAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, Get3rdFireAnim(ourWeapon));
		if (weaponAnimAssoc) {
			animLoopStart = 11.f / 30.f;
			animLoopEnd = 19.f / 30.f;
			delayBetweenAnimAndFire = 14.f / 30.f;
		}
	} else if (!IsPlayer() && m_nPedType != PEDTYPE_COP && (GetWeaponBit() & WEAPONBIT(COLT45))) {
		weaponAnimAssoc = GetAnimAssociation(GetClump(), (AnimationId)172);
		if (!weaponAnimAssoc)
			weaponAnimAssoc = GetAnimAssociation(GetClump(), ANIM_ATTACK_3);
		if (weaponAnimAssoc) {
			animLoopStart = 11.f / 30.f;
			animLoopEnd = 19.f / 30.f;
			delayBetweenAnimAndFire = 14.f / 30.f;
		}
	} else {
		weaponAnimAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetPrimaryFireAnim(ourWeapon));
		if ((GetWeaponBit() & 0x7F000) && weaponAnimAssoc) // the seven weapons to throw
			bIsAboutToThrow = true;
	}
	if (GetReloadAnim(ourWeapon)) {
		reloadAnimAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetReloadAnim(ourWeapon));
	}
	if (GetCrouchReloadAnim(ourWeapon) && !reloadAnimAssoc) {
		reloadAnimAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetCrouchReloadAnim(ourWeapon));
	}
	if (reloadAnimAssoc && reloadAnimAssoc->IsRunning()) {
		if (!IsPlayer() || ((CPlayerPed *)this)->m_bHaveTargetSelected)
			ClearAttack();
		return;
	}
	if (reloadAnimAssoc) {
		reloadAnimAssoc->flags |= ASSOC_DELETEFADEDOUT;
		if (reloadAnimAssoc->blendDelta >= 0.0f)
			reloadAnimAssoc->blendDelta = -8.0f;
	}
	if (GetThrowAnim(ourWeapon)) {
		throwAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetThrowAnim(ourWeapon));
	}
	if (CTimer::GetTimeInMilliseconds() < m_shootTimer)
		attackShouldContinue = true;
	bool meleeAttackStarted = false;
	if (!weaponAnimAssoc) {
		if (GetMeleeStartAnim(ourWeapon)) {
			weaponAnimAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetMeleeStartAnim(ourWeapon));
			if (weaponAnimAssoc) {
				if (IsPlayer())
					meleeAttackStarted = true;
				switch (ourWeapon->GetAnimToPlay()) {
				case ASSOCGRP_UNARMED:
					delayBetweenAnimAndFire = 6.0f * (1.0f / 30.0f);
					animLoopStart = 3.0f * (1.0f / 30.0f);
					break;
				case ASSOCGRP_SCREWDRIVER:
					delayBetweenAnimAndFire = 6.0f * (1.0f / 30.0f);
					animLoopStart = 3.0f * (1.0f / 30.0f);
					break;
				case ASSOCGRP_KNIFE:
				case ASSOCGRP_BASEBALLBAT:
					delayBetweenAnimAndFire = 6.0f * (1.0f / 30.0f);
					animLoopStart = 3.0f * (1.0f / 30.0f);
					break;
				case ASSOCGRP_GOLFCLUB:
				case ASSOCGRP_CHAINSAW:
					delayBetweenAnimAndFire = 6.0f * (1.0f / 30.0f);
					animLoopStart = 3.0f * (1.0f / 30.0f);
					break;
				default: break;
				}
				animLoopEnd = 99.9f;
			}
		}
	}
	if (!weaponAnimAssoc) {
		if (GetSecondFireAnim(ourWeapon)) {
			weaponAnimAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetSecondFireAnim(ourWeapon));
			if (weaponAnimAssoc) {
				animLoopStart = ourWeapon->m_fAnim2LoopStart;
				animLoopEnd = ourWeapon->m_fAnim2LoopEnd;
				delayBetweenAnimAndFire = ourWeapon->m_fAnim2FrameFire;
			}
		}
	}
	if (!weaponAnimAssoc) {
		if (GetFireAnimGround(ourWeapon, false))
			weaponAnimAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetFireAnimGround(ourWeapon, false));
		else
			weaponAnimAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_KICKGROUND);
		if (weaponAnimAssoc) {
			animLoopStart = ourWeapon->m_fAnim2LoopStart;
			animLoopEnd = ourWeapon->m_fAnim2LoopEnd;
			delayBetweenAnimAndFire = ourWeapon->m_fAnim2FrameFire;
		}
	}
	if (IsPlayer() && IsAimingFreelyOutOfVehicle(this)) {
		firePos = ourWeapon->m_vecFireOffset;
		TransformToNode(firePos, PED_HANDR);
		GetWeapon()->Fire(this, &firePos);
		SetPedState(PED_UNK_50);
		return;
	}
	if (weaponAnimAssoc) {
		float animStart = animLoopStart * 0.4f;
		weaponAnimTime = weaponAnimAssoc->currentTime;
		if (weaponAnimTime > animStart && weaponAnimTime - weaponAnimAssoc->timeStep <= animStart) {
			if (!bIsDucking && (m_nPedType != PEDTYPE_COP || weaponAnimAssoc->animId != Get3rdFireAnim(ourWeapon)) &&
				ourWeapon->CanAimWithArm())
				m_pedIK.SetFlag(CPedIK::AIMS_WITH_ARM);
			else
				m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
		}

		bool usedByFight = gpFightMoves->IsMelee(GetWeapon());
		if (GetWeapon()->m_eWeaponType == WEAPONTYPE_CHAINSAW &&
			(meleeAttackStarted || delayBetweenAnimAndFire - 0.5f < weaponAnimAssoc->currentTime) &&
			weaponAnimAssoc->currentTime - weaponAnimAssoc->timeStep <= delayBetweenAnimAndFire && !usedByFight) {
			firePos = ourWeapon->m_vecFireOffset;
			if (weaponAnimAssoc->animId == ANIM_MELEE_ATTACK_2ND)
				firePos.z = 0.7f * ourWeapon->m_fRadius - 1.0f;

			firePos = GetMatrix() * firePos;
			GetWeapon()->Fire(this, &firePos);
			if (GetWeapon()->m_eWeaponState == WEAPONSTATE_MELEE_MADECONTACT) {
				float damagerType = ENTITY_TYPE_PED;
				if (m_pDamageEntity)
					damagerType = (int32)m_pDamageEntity->GetType();

				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_CHAINSAW_MADECONTACT, damagerType);
				if (IsPlayer())
					CPad::GetPad(0)->StartShake(240, 180);
			} else {
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_CHAINSAW_ATTACK, 0.0f);
				if (IsPlayer())
					CPad::GetPad(0)->StartShake(240, 90);
			}
			attackShouldContinue = false;
		} else if (GetWeapon()->m_eWeaponType == WEAPONTYPE_CHAINSAW) {
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_CHAINSAW_IDLE, 0.0f);
		} else if (weaponAnimAssoc->currentTime > delayBetweenAnimAndFire &&
			weaponAnimAssoc->currentTime - weaponAnimAssoc->timeStep <= delayBetweenAnimAndFire &&
			weaponAnimAssoc->IsRunning() && !usedByFight) {
			firePos = ourWeapon->m_vecFireOffset;
			if (ourWeapon->GetAnimToPlay() == ASSOCGRP_BASEBALLBAT || ourWeapon->GetAnimToPlay() == ASSOCGRP_GOLFCLUB) {
				if (weaponAnimAssoc->animId == ANIM_MELEE_ATTACK_2ND)
					firePos.z = 0.7f * ourWeapon->m_fRadius - 1.0f;

				firePos = GetMatrix() * firePos;
			} else if (ourWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE) {
				firePos = GetMatrix() * firePos;
			} else {
				RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(GetClump());
				int32 idx;
				if (weaponAnimAssoc->animId == ANIM_MELEE_ATTACK_2ND && ourWeapon->GetAnimToPlay() == ASSOCGRP_UNARMED)
					idx = RslTAnimIDGetIndex(tree, m_pFrames[PED_FOOTR]->nodeID);
				else
					idx = RslTAnimIDGetIndex(tree, m_pFrames[PED_HANDR]->nodeID);
				RslV3TransformPoints(&firePos, &firePos, 1, &RslTAnimTreeGetMatrixArray(tree)[idx]);
			}
			if (IsPlayer() && ((CPlayerPed *)this)->bForcedFreeAim && m_attachedTo && m_attachedTo->IsVehicle())
				firePos += ((CPhysical *)m_attachedTo)->m_vecMoveSpeed * 3.5f;

			GetWeapon()->Fire(this, &firePos);

			if (GetWeapon()->m_eWeaponType == WEAPONTYPE_GRENADE ||
				GetWeapon()->m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE ||
				GetWeapon()->m_eWeaponType == WEAPONTYPE_UNK_14 || GetWeapon()->m_eWeaponType == WEAPONTYPE_UNK_15 ||
				GetWeapon()->m_eWeaponType == WEAPONTYPE_MOLOTOV || GetWeapon()->m_eWeaponType == WEAPONTYPE_TEARGAS) {
				RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
			}
			if (GetWeapon()->m_nAmmoTotal == 0 && ourWeapon->m_eWeaponFire != WEAPON_FIRE_MELEE &&
				FindPlayerPed() != this)
				SelectGunIfArmed();

			if (GetWeapon()->m_eWeaponState == WEAPONSTATE_MELEE_MADECONTACT) {
				uint32 damagerType = ENTITY_TYPE_NOTHING;
				if (m_pDamageEntity && (m_fDamageImpulse == 0.0f || !m_pDamageEntity->IsBuilding()))
					damagerType = m_pDamageEntity->GetType();

				switch (ourWeapon->GetAnimToPlay()) {
				case ASSOCGRP_UNARMED:
					if (weaponAnimAssoc->animId == ANIM_MELEE_ATTACK ||
						weaponAnimAssoc->animId == ANIM_MELEE_ATTACK_START)
						DMAudio.PlayOneShot(
							m_audioEntityId, SOUND_FIGHT_46, (GetWeapon()->m_eWeaponType << 8) | damagerType);
					break;
				case ASSOCGRP_KNIFE:
				case ASSOCGRP_BASEBALLBAT:
				case ASSOCGRP_GOLFCLUB:
				case ASSOCGRP_CHAINSAW:
					DMAudio.PlayOneShot(
						m_audioEntityId, SOUND_WEAPON_BAT_ATTACK, (GetWeapon()->m_eWeaponType << 8) | damagerType);
					break;
				default: break;
				}
				if (bIsAttacking || CTimer::GetTimeInMilliseconds() < m_shootTimer)
					weaponAnimAssoc->callbackType = 0;
			}
			attackShouldContinue = false;
		} else if (weaponAnimAssoc->speed < 1.0f) {
			weaponAnimAssoc->speed = 1.0f;
		}

		if (ourWeapon->GetAnimToPlay() == ASSOCGRP_SHOTGUN && ourWeapon->m_eWeaponFire == WEAPON_FIRE_INSTANT_HIT) {
			weaponAnimTime = weaponAnimAssoc->currentTime;
			if (weaponAnimTime > 1.0f && weaponAnimTime - weaponAnimAssoc->timeStep <= 1.0f &&
				weaponAnimAssoc->IsRunning()) {
				firePos = ourWeapon->m_vecFireOffset;
				TransformToNode(firePos, PED_HANDR);

				CVector gunshellPos = firePos;
				gunshellPos.x -= 0.6f * GetForward().x;
				gunshellPos.y -= 0.6f * GetForward().y;
				gunshellPos.z -= 0.15f * GetUp().z;
				CVector2D gunshellRot(GetRight().x, GetRight().y);
				gunshellRot.Normalise();
				GetWeapon()->AddGunshell(this, gunshellPos, gunshellRot, 0.025f);
			}
		}
		if (IsPlayer()) {
			if (GetWeapon()->m_eWeaponType == 6 || GetWeapon()->m_eWeaponType == 3 ||
				GetWeapon()->m_eWeaponType == 10) {
				float loopEndWithDelay = animLoopEnd;
				if (loopEndWithDelay >= 98.0f)
					loopEndWithDelay = (14.0f / 30.0f) + delayBetweenAnimAndFire;
				if (weaponAnimAssoc->flags & ASSOC_RUNNING) {
					if (weaponAnimAssoc->currentTime >= animLoopStart &&
						weaponAnimAssoc->currentTime <= loopEndWithDelay)
						CSpecialFX::AddWeaponStreak(GetWeapon()->m_eWeaponType);
				}
			}
		}
		// Anim breakout on running
		if (IsPlayer()) {
			if (CPad::GetPad(0)->GetSprint()) {
				if (!attackShouldContinue && weaponAnimAssoc->currentTime > ourWeapon->m_fAnimBreakout) {
					weaponAnimAssoc->blendDelta = -4.0f;
					FinishedAttackCB(NULL, this);
					return;
				}
			}
		}

		// Anim loop end, either start the loop again or finish the attack
		if (weaponAnimAssoc->currentTime > animLoopEnd ||
			!weaponAnimAssoc->IsRunning() && ourWeapon->m_eWeaponFire != WEAPON_FIRE_PROJECTILE) {
			if (GetWeapon()->m_eWeaponState == WEAPONSTATE_RELOADING && GetReloadAnim(ourWeapon) && !reloadAnimAssoc) {
				if (!CWorld::Players[CWorld::PlayerInFocus].m_bFastReload) {
					if (bIsDucking && GetCrouchReloadAnim(ourWeapon)) {
						if (GetWeapon()->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE)
							weaponAnimAssoc = NULL;
						else
							weaponAnimAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(),
								GetCrouchReloadAnim(ourWeapon), 8.0f);
					} else {
						weaponAnimAssoc = BlendAnimation(
							(RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(), GetReloadAnim(ourWeapon), 8.0f);
					}
					if (weaponAnimAssoc)
						weaponAnimAssoc->SetFinishCallback(FinishedReloadCB, this);
				}
				ClearLookFlag();
				ClearAimFlag();
				bIsPointingGunAt = false;
				bIsAttacking = false;
				m_shootTimer = CTimer::GetTimeInMilliseconds();
				if (weaponAnimAssoc) {
					float length = weaponAnimAssoc->hierarchy->totalLength;
					m_attackTimer = CTimer::GetTimeInMilliseconds() + length * 1000.0f + 250.0f;
				}
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_AK47_BULLET_ECHO, GetWeapon()->m_eWeaponType);
				return;
			}
			if (weaponAnimAssoc->currentTime - 2.0f * weaponAnimAssoc->timeStep <= animLoopEnd &&
				(bIsAttacking || CTimer::GetTimeInMilliseconds() < m_shootTimer) &&
				(GetWeapon()->m_eWeaponState != WEAPONSTATE_RELOADING ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_MINIGUN)) {
				uint8 pedOnGroundState;
				if (ourWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE &&
					(CGame::nastyGame &&
							((pedOnGroundState = CheckForPedsOnGroundToAttack(this, NULL)) >
								PED_IN_FRONT_OF_ATTACKER) ||
						GetWeapon()->m_eWeaponType == 6 && pedOnGroundState == NO_PED && bIsStanding && m_pCurSurface &&
							m_pCurSurface->IsVehicle())) {
					if (weaponAnimAssoc->animId == GetFireAnimGround(ourWeapon, false))
						weaponAnimAssoc->SetCurrentTime(3.0f * (1.0f / 30.0f));
					else if (GetFireAnimGround(ourWeapon, false))
						weaponAnimAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(),
							GetFireAnimGround(ourWeapon, false), 8.0f);
					else
						weaponAnimAssoc =
							BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_KICKGROUND, 8.0f);

					weaponAnimAssoc->SetFinishCallback(FinishedAttackCB, this);
				} else if (GetSecondFireAnim(ourWeapon)) {
					if (weaponAnimAssoc->animId == GetSecondFireAnim(ourWeapon))
						weaponAnimAssoc = BlendAnimation(
							(RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(), ANIM_WEAPON_FIRE, 8.0f);
					else
						weaponAnimAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(),
							GetSecondFireAnim(ourWeapon), 8.0f);

					weaponAnimAssoc->SetFinishCallback(FinishedAttackCB, this);
				} else if (GetWeapon()->m_nAmmoTotal != 0) {
					weaponAnimAssoc->SetCurrentTime(animLoopStart);
					weaponAnimAssoc->SetRun();
				}
			} else if (IsPlayer() && m_pPointGunAt && bIsAimingGun &&
				GetWeapon()->m_eWeaponState != WEAPONSTATE_RELOADING) {
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_AK47_BULLET_ECHO, GetWeapon()->m_eWeaponType);
				weaponAnimAssoc->SetCurrentTime(animLoopEnd);
				weaponAnimAssoc->flags &= ~ASSOC_RUNNING;
				SetPointGunAt(m_pPointGunAt);
			} else {
				ClearAimFlag();

				//! @bug the echoes of bullets at the end of the attack don't play while reloading
				if (weaponAnimAssoc->currentTime - weaponAnimAssoc->timeStep < animLoopEnd)
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_AK47_BULLET_ECHO, GetWeapon()->m_eWeaponType);

				// Fun fact: removing this part leds to reloading flamethrower
				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_FLAMETHROWER && weaponAnimAssoc->IsRunning()) {
					weaponAnimAssoc->flags |= ASSOC_DELETEFADEDOUT;
					weaponAnimAssoc->flags &= ~ASSOC_RUNNING;
					weaponAnimAssoc->blendDelta = -4.0f;
				}
			}
		}
		if (weaponAnimAssoc->currentTime > delayBetweenAnimAndFire)
			attackShouldContinue = false;

		bIsAttacking = attackShouldContinue;
	} else if (!throwAssoc) {
		if (!attackShouldContinue) {
			FinishedAttackCB(NULL, this);
		} else if (ourWeapon->m_eWeaponFire != WEAPON_FIRE_PROJECTILE || !IsPlayer() ||
			((CPlayerPed *)this)->m_bHaveTargetSelected) {
			if (bCrouchWhenShooting && bIsDucking && GetCrouchFireAnim(ourWeapon)) {
				weaponAnimAssoc = BlendAnimation(
					(RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(), GetCrouchFireAnim(ourWeapon), 8.0f);
			} else if (GetSecondFireAnim(ourWeapon) && CGeneral::GetRandomNumber() & 1) {
				weaponAnimAssoc = BlendAnimation(
					(RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(), GetSecondFireAnim(ourWeapon), 8.0f);
			} else if (CGame::nastyGame && ourWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE &&
				GetFireAnimGround(ourWeapon, false) &&
				(uint32)CheckForPedsOnGroundToAttack(this, NULL) >= PED_ON_THE_FLOOR) {
				weaponAnimAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(),
					GetFireAnimGround(ourWeapon, false), 8.0f);
			} else if (m_nPedType == PEDTYPE_COP && Get3rdFireAnim(ourWeapon)) {
				weaponAnimAssoc = BlendAnimation(
					(RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(), Get3rdFireAnim(ourWeapon), 8.0f);
			} else if (!IsPlayer() && m_nPedType != PEDTYPE_COP && (GetWeaponBit() & WEAPONBIT(COLT45))) {
				if ((m_randomSeed & 3) == 1)
					weaponAnimAssoc = BlendAnimation(GetClump(), ASSOCGRP_STD, (AnimationId)172, 8.0f);
				else
					weaponAnimAssoc = BlendAnimation(GetClump(), ASSOCGRP_COLT, ANIM_ATTACK_3, 8.0f);
			} else {
				weaponAnimAssoc = BlendAnimation(
					(RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(), GetPrimaryFireAnim(ourWeapon), 8.0f);
			}

			weaponAnimAssoc->SetFinishCallback(FinishedAttackCB, this);
			weaponAnimAssoc->SetRun();
			if (weaponAnimAssoc->currentTime == weaponAnimAssoc->hierarchy->totalLength)
				weaponAnimAssoc->SetCurrentTime(0.0f);

			if (IsPlayer()) {
				((CPlayerPed *)this)->m_fAttackButtonCounter = 0.0f;
				((CPlayerPed *)this)->m_bHaveTargetSelected = false;
			}
		}
	}
}

// StartFightAttack, StartFightDefend, StartFightMove, Fight, ChooseAttackAI, ChooseAttackPlayer, EndFight,
// PlayHitSound, FightStrike, FightHitPed and FinishFightMoveCB of LCS (still in ref/lcs) are gone in this form: their
// members left CPed, the player has a fight class of its own (CPlayerFight). The successors have not been looked for
// yet

void
CPed::SetInvestigateEvent(eEventType event, CVector2D pos, float distanceToCountDone, uint16 time, float angle)
{
	if (!IsPedInControl() || CharCreatedBy == MISSION_CHAR || GetPedState() == PED_FIGHT || GetIsInWater())
		return;
	SetStoredState();
	bFindNewNodeAfterStateRestore = false;
	SetPedState(PED_INVESTIGATE);
	m_chatTimer = CTimer::GetTimeInMilliseconds() + time;
	m_eventType = event;
	SetEventOrThreat(pos);
	SetDistanceToCountSeekDone(distanceToCountDone);
	m_fAngleToEvent = angle;
	if (m_eventType < EVENT_ICECREAM)
		BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_HANDSCOWER, 4.0f);
	else
		m_lookTimer = 0;
}

void
CPed::InvestigateEvent()
{
	CAnimBlendAssociation *animAssoc;

	if (GetIsInWater())
		return;
	if (m_nWaitState == WAITSTATE_TURN180)
		return;

	if (CTimer::GetTimeInMilliseconds() > m_chatTimer) {
		if (!m_chatTimer) {
			ClearInvestigateEvent();
		} else {
			if (m_eventType < EVENT_UNK)
				SetWaitState(WAITSTATE_TURN180, NULL);
			m_chatTimer = 0;
		}
		return;
	}

	CVector2D vecDist;
	vecDist.x = GetEventOrThreat().x - GetPosition().x;
	vecDist.y = GetEventOrThreat().y - GetPosition().y;
	float distSqr = vecDist.MagnitudeSqr();
	if (sq(m_distanceToCountSeekDone) < distSqr) {
		SetSeekPos(CVector(GetEventOrThreat().x, GetEventOrThreat().y, GetPosition().z));
		Seek();

		if (m_eventType < EVENT_ICECREAM) {
			if (sq(m_distanceToCountSeekDone + 5.0f) < distSqr) {
				SetMoveState(PEDMOVE_RUN);
				return;
			}
		}
		if (m_eventType <= EVENT_EXPLOSION || m_eventType >= EVENT_SHOPSTALL || distSqr > sq(1.2f)) {
			SetMoveState(PEDMOVE_WALK);
		} else {
			bool willStandStill = false;
			for (int16 i = 0; i < m_numNearPeds; i++) {
				vecDist.x = GetEventOrThreat().x - m_nearPeds[i]->GetPosition().x;
				vecDist.y = GetEventOrThreat().y - m_nearPeds[i]->GetPosition().y;
				distSqr = vecDist.MagnitudeSqr();
				if (distSqr < sq(0.4f)) {
					SetMoveState(PEDMOVE_STILL);
					willStandStill = true;
					break;
				}
			}
			if (!willStandStill)
				SetMoveState(PEDMOVE_WALK);
		}
	} else {
		m_fRotationDest = atan2f(-vecDist.x, vecDist.y);
		SetMoveState(PEDMOVE_STILL);
		switch (m_eventType) {
		case EVENT_DEAD_PED:
		case EVENT_HIT_AND_RUN:
		case EVENT_HIT_AND_RUN_COP:
			if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
				animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_ROADCROSS);
				if (animAssoc) {
					animAssoc->blendDelta = -8.0f;
					animAssoc->flags |= ASSOC_DELETEFADEDOUT;
					if (m_pEventEntity)
						SetLookFlag(m_pEventEntity, true);
					SetLookTimer(CGeneral::GetRandomNumberInRange(1500, 4000));
				} else if (CGeneral::GetRandomNumber() & 3) {
					ClearLookFlag();
					BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_ROADCROSS, 4.0f);
					SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));
					Say(SOUND_PED_CHAT_EVENT);
				} else {
					ClearInvestigateEvent();
				}
			}
			break;
		case EVENT_FIRE:
		case EVENT_EXPLOSION:
			if (bHasACamera) {
				if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
					animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_IDLE_CAM);
					if (!animAssoc)
						animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_IDLE);
					if (!animAssoc)
						animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_FIGHT_IDLE);

					if (animAssoc && animAssoc->animId == ANIM_STD_IDLE_CAM) {
						BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 4.0f);
						SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));
					} else if (CGeneral::GetRandomNumber() & 3) {
						BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_CAM, 4.0f);
						SetLookTimer(CGeneral::GetRandomNumberInRange(2500, 5000));
						if (!CGame::germanGame)
							Say(SOUND_PED_CHAT_EVENT);
					} else {
						m_chatTimer = 0;
					}
				}
			} else if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
				animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_IDLE);
				if (!animAssoc)
					animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_FIGHT_IDLE);
				if (!animAssoc)
					animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_IDLE_HBHB);
				if (!animAssoc)
					animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_XPRESS_SCRATCH);

				if (animAssoc && (animAssoc->animId == ANIM_STD_IDLE || animAssoc->animId == ANIM_STD_FIGHT_IDLE)) {
					if (CGeneral::GetRandomNumber() & 1)
						BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_HBHB, 4.0f);
					else
						BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
					SetLookTimer(CGeneral::GetRandomNumberInRange(1500, 4000));
				} else if (animAssoc && animAssoc->animId == ANIM_STD_IDLE_HBHB) {
					animAssoc->blendDelta = -8.0f;
					animAssoc->flags |= ASSOC_DELETEFADEDOUT;
					if (CGeneral::GetRandomNumber() & 1)
						BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 4.0f);
					else
						BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
					SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));
				} else {
					if (CGeneral::GetRandomNumber() & 1)
						BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 4.0f);
					else
						BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_HBHB, 4.0f);
					SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));
				}
				if (!CGame::germanGame)
					Say(SOUND_PED_CHAT_EVENT);
			}
			break;
		case EVENT_ICECREAM:
		case EVENT_SHOPSTALL:
			m_fRotationDest = m_fAngleToEvent;
			if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
				if (!m_lookTimer) {
					BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_ROADCROSS, 4.0f);
					SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));
				} else {
					animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_ROADCROSS);
					if (animAssoc) {
						animAssoc->blendDelta = -8.0f;
						animAssoc->flags |= ASSOC_DELETEFADEDOUT;
						if (m_eventType == EVENT_ICECREAM)
							BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_ATM, 4.0f);
						else
							BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
						SetLookTimer(CGeneral::GetRandomNumberInRange(2000, 5000));
					} else {
						animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CHAT);
						if (animAssoc) {
							animAssoc->blendDelta = -8.0f;
							animAssoc->flags |= ASSOC_DELETEFADEDOUT;
							ClearInvestigateEvent();
						} else {
							animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_XPRESS_SCRATCH);
							if (animAssoc) {
								animAssoc->blendDelta = -8.0f;
								animAssoc->flags |= ASSOC_DELETEFADEDOUT;
								ClearInvestigateEvent();
							} else
								ClearInvestigateEvent();
						}
					}
				}
			}
			break;
		}
	}
}

void
CPed::ClearInvestigateEvent()
{
	CAnimBlendAssociation *animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_ROADCROSS);
	if (!animAssoc)
		animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_XPRESS_SCRATCH);
	if (!animAssoc)
		animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_IDLE_HBHB);
	if (!animAssoc)
		animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CHAT);
	if (animAssoc) {
		animAssoc->blendDelta = -8.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	if (m_eventType > EVENT_EXPLOSION)
		m_chatTimer = CTimer::GetTimeInMilliseconds() + 15000;
	bGonnaInvestigateEvent = false;
	m_pEventEntity = NULL;
	ClearLookFlag();
	RestorePreviousState();
	if (GetMoveState() == PEDMOVE_STILL || GetMoveState() == PEDMOVE_NONE)
		SetMoveState(PEDMOVE_WALK);
}

// name ours
static inline bool
ArmourHelpsAgainst(eWeaponType method)
{
	if (method == WEAPONTYPE_DROWNING || method == WEAPONTYPE_FALL)
		return false;
	return true;
}

// the two gangs that the player can belong to
static inline bool
IsAlliedGang(int32 type)
{
	return type == 13 || type == 15;
}

bool
CPed::InflictDamage(void *damagedByPtr, eWeaponType method, float damage, ePedPieceTypes pedPiece, uint8 direction,
	const CVector *hitPos)
{
	CEntity *damagedBy = (CEntity *)damagedByPtr;
	float dieDelta = 4.0f;
	float dieSpeed = 0.0f;
	AnimationId dieAnim = ANIM_STD_KO_FRONT;
	bool headShot = false;
	bool willLinger = false;
	if (damagedBy == FindPlayerPed() && damagedBy != this && damage > 3.0f)
		++CWorld::Players[CWorld::PlayerInFocus].m_nHavocLevel;
	if (GetPedState() == PED_FIGHT)
		dieSpeed = 1.0f;
	if (this == FindPlayerPed()) {
		if (!FindPlayerPed()->m_bCanBeDamaged)
			return false;
		if (damagedBy && damagedBy->IsPed() && IsAlliedGang(((CPed *)damagedBy)->m_nPedType) &&
			!CanBeDamagedByThisGangMember((CPed *)damagedBy))
			return false;
		if ((method == WEAPONTYPE_MOLOTOV || method == WEAPONTYPE_FLAMETHROWER) &&
			CWorld::Players[CWorld::PlayerInFocus].m_bFireproof)
			return false;
		FindPlayerPed()->AnnoyPlayerPed(false);
	}
	if (GetPedState() == PED_DIE || GetPedState() == PED_DEAD)
		return false;
	if (method == WEAPONTYPE_DROWNING && !bDrownsInWater)
		return false;
	if (!bUsesCollision && (!InVehicle() || GetPedState() != PED_DRIVING) && method != WEAPONTYPE_DROWNING)
		return false;
	if (bOnlyDamagedByPlayer && damagedBy != FindPlayerPed() && damagedBy != FindPlayerVehicle() &&
		method != WEAPONTYPE_DROWNING && method != WEAPONTYPE_EXPLOSION)
		return false;
	if (IsPlayer() && damage > 0.0f)
		CPad::GetPad(0)->StartShake(180, 230);
	if (IsPlayer())
		damage *= 0.33f;
	else
		damage *= m_pedStats->m_defendWeakness;
	if (!IsPlayer() &&
		(method == WEAPONTYPE_SCREWDRIVER || method == WEAPONTYPE_KNIFE || method == WEAPONTYPE_CLEAVER ||
			method == WEAPONTYPE_MACHETE || method == WEAPONTYPE_KATANA || method == WEAPONTYPE_CHAINSAW))
		m_bleedCounter = 200;
	bool detectDieAnim = true;
	if (GetPedState() == PED_GETUP) {
		if (!IsPedHeadAbovePos(-0.3f)) {
			if (RslAnimBlendElementGroupGetFirstAssociation(GetClump(), ASSOC_FRONTAL))
				dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
			else
				dieAnim = ANIM_STD_HIT_FLOOR;
			dieDelta *= 2.0f;
			dieSpeed = 0.5f;
			detectDieAnim = false;
		}
	} else if (GetPedState() == PED_FALL) {
		CAnimBlendAssociation *fallAssoc = RslAnimBlendElementGroupGetFirstAssociation(GetClump(), ASSOC_PARTIAL);
		if (fallAssoc && !fallAssoc->IsRunning()) {
			if (fallAssoc->flags & ASSOC_FRONTAL)
				dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
			else
				dieAnim = ANIM_STD_HIT_FLOOR;
			dieDelta *= 2.0f;
			dieSpeed = 0.5f;
		} else {
			if (fallAssoc && fallAssoc->blendDelta >= 0.0f)
				dieAnim = ANIM_STD_NUM;
			else
				dieAnim = ANIM_STD_KO_FRONT;
		}
		detectDieAnim = false;
	}
	if (detectDieAnim) {
		switch (method) {
		case WEAPONTYPE_UNARMED:
		case WEAPONTYPE_BRASSKNUCKLE:
			if (bMeleeProof)
				return false;
			if (GetPedState() == PED_FALL) {
				if (!IsPedHeadAbovePos(-0.3f)) {
					if (RslAnimBlendElementGroupGetFirstAssociation(GetClump(), ASSOC_FRONTAL))
						dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
					else
						dieAnim = ANIM_STD_HIT_FLOOR;
					dieDelta = dieDelta * 2.0f;
					dieSpeed = 0.5f;
				} else {
					dieAnim = ANIM_STD_NUM;
				}
			} else {
				switch (direction) {
				case 0: dieAnim = ANIM_STD_HIGHIMPACT_FRONT; break;
				case 1: dieAnim = ANIM_STD_HIGHIMPACT_LEFT; break;
				case 2: dieAnim = ANIM_STD_HIGHIMPACT_BACK; break;
				case 3: dieAnim = ANIM_STD_HIGHIMPACT_RIGHT; break;
				}
			}
			break;
		case WEAPONTYPE_SCREWDRIVER:
		case WEAPONTYPE_GOLFCLUB:
		case WEAPONTYPE_NIGHTSTICK:
		case WEAPONTYPE_KNIFE:
		case WEAPONTYPE_BASEBALLBAT:
		case WEAPONTYPE_HAMMER:
		case WEAPONTYPE_CLEAVER:
		case WEAPONTYPE_MACHETE:
		case WEAPONTYPE_KATANA:
		case WEAPONTYPE_CHAINSAW:
			if (bMeleeProof)
				return false;
			if (GetPedState() == PED_FALL) {
				if (!IsPedHeadAbovePos(-0.3f)) {
					if (RslAnimBlendElementGroupGetFirstAssociation(GetClump(), ASSOC_FRONTAL))
						dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
					else
						dieAnim = ANIM_STD_HIT_FLOOR;
					dieDelta = dieDelta * 2.0f;
					dieSpeed = 0.5f;
				} else {
					dieAnim = ANIM_STD_NUM;
				}
			} else {
				switch (direction) {
				case 0: dieAnim = ANIM_STD_HIGHIMPACT_FRONT; break;
				case 1: dieAnim = ANIM_STD_HIGHIMPACT_LEFT; break;
				case 2: dieAnim = ANIM_STD_HIGHIMPACT_BACK; break;
				case 3: dieAnim = ANIM_STD_HIGHIMPACT_RIGHT; break;
				}
			}
			break;
		case WEAPONTYPE_COLT45:
		case WEAPONTYPE_SHOTGUN:
		case WEAPONTYPE_STUBBY_SHOTGUN:
		case WEAPONTYPE_SPAS12_SHOTGUN:
		case WEAPONTYPE_TEC9:
		case WEAPONTYPE_UZI:
		case WEAPONTYPE_SILENCED_INGRAM:
		case WEAPONTYPE_MP5:
		case WEAPONTYPE_M4:
		case WEAPONTYPE_RUGER:
		case WEAPONTYPE_SNIPERRIFLE:
		case WEAPONTYPE_LASERSCOPE:
		case WEAPONTYPE_M60:
		case WEAPONTYPE_MINIGUN:
		case WEAPONTYPE_UZI_DRIVEBY:
			if (bBulletProof)
				return false;
			int32 dontRemoveLimb;
			if (IsPlayer() || bNoCriticalHits)
				dontRemoveLimb = 1;
			else if (method == WEAPONTYPE_M4 || method == WEAPONTYPE_RUGER || method == WEAPONTYPE_SNIPERRIFLE ||
				method == WEAPONTYPE_LASERSCOPE || method == WEAPONTYPE_M60)
				dontRemoveLimb = 0;
			else if (method == WEAPONTYPE_SHOTGUN)
				dontRemoveLimb = CGeneral::GetRandomNumber() & 7;
			else
				dontRemoveLimb = CGeneral::GetRandomNumber() & 15;
			if (dontRemoveLimb) {
				if (method == WEAPONTYPE_SHOTGUN) {
					switch (direction) {
					case 0: dieAnim = ANIM_STD_HIGHIMPACT_FRONT; break;
					case 1: dieAnim = ANIM_STD_HIGHIMPACT_LEFT; break;
					case 2: dieAnim = ANIM_STD_HIGHIMPACT_BACK; break;
					case 3: dieAnim = ANIM_STD_HIGHIMPACT_RIGHT; break;
					}
				} else
					dieAnim = ANIM_STD_KO_FRONT;
				willLinger = false;
			} else {
				switch (pedPiece) {
				case PEDPIECE_HEAD:
					dieAnim = ANIM_STD_KO_SHOT_FACE;
					RemoveBodyPart(PED_HEAD, direction);
					willLinger = true;
					headShot = true;
					break;
				case PEDPIECE_TORSO:
					dieAnim = ANIM_STD_KO_FRONT;
					willLinger = false;
					break;
				case PEDPIECE_MID:
					dieAnim = ANIM_STD_KO_SHOT_STOMACH;
					willLinger = false;
					break;
				case PEDPIECE_LEFTARM:
					dieAnim = ANIM_STD_KO_SHOT_ARM_L;
					RemoveBodyPart(PED_UPPERARML, direction);
					willLinger = true;
					break;
				case PEDPIECE_RIGHTARM:
					dieAnim = ANIM_STD_KO_SHOT_ARM_R;
					RemoveBodyPart(PED_UPPERARMR, direction);
					willLinger = true;
					break;
				case PEDPIECE_LEFTLEG:
					dieAnim = ANIM_STD_KO_SHOT_LEG_L;
					RemoveBodyPart(PED_UPPERLEGL, direction);
					willLinger = true;
					break;
				case PEDPIECE_RIGHTLEG:
					dieAnim = ANIM_STD_KO_SHOT_LEG_R;
					RemoveBodyPart(PED_UPPERLEGR, direction);
					willLinger = true;
					break;
				}
			}
			break;
		case WEAPONTYPE_FLAMETHROWER:
			if (bFireProof)
				return false;
			dieAnim = ANIM_STD_KO_FRONT;
			break;
		case WEAPONTYPE_GRENADE:
		case WEAPONTYPE_UNK_15: // nautical mine
		case WEAPONTYPE_ROCKET:
		case WEAPONTYPE_ROCKETLAUNCHER:
		case WEAPONTYPE_EXPLOSION:
			if (bExplosionProof)
				return false;
			if (CGame::nastyGame && !IsPlayer() && !InVehicle() && damage + 1.0f > m_fArmour + m_fHealth) {
				uint16 random = CGeneral::GetRandomNumber();
				if (random & 1)
					RemoveBodyPart(PED_UPPERARML, direction);
				if (random & 2)
					RemoveBodyPart(PED_UPPERLEGR, direction);
				if (random & 4)
					RemoveBodyPart(PED_HEAD, direction);
				if (random & 8)
					RemoveBodyPart(PED_UPPERARMR, direction);
				if (random & 0x10)
					RemoveBodyPart(PED_UPPERLEGL, direction);
				if (bBodyPartJustCameOff)
					willLinger = true;
			}
			// fall through
		case WEAPONTYPE_MOLOTOV:
			if (bExplosionProof)
				return false;
			switch (direction) {
			case 0: dieAnim = ANIM_STD_HIGHIMPACT_FRONT; break;
			case 1: dieAnim = ANIM_STD_HIGHIMPACT_LEFT; break;
			case 2: dieAnim = ANIM_STD_HIGHIMPACT_BACK; break;
			case 3: dieAnim = ANIM_STD_HIGHIMPACT_RIGHT; break;
			}
			break;
		case WEAPONTYPE_RAMMEDBYCAR:
		case WEAPONTYPE_RUNOVERBYCAR: {
			if (unk_199b68(this))
				damage *= 0.25f;
			uint8 random = CGeneral::GetRandomNumber() & 3;
			if (bCollisionProof)
				return false;
			switch (direction) {
			case 0:
				if (pedPiece == PEDPIECE_LEFTARM && random > 1 || pedPiece == PEDPIECE_MID && random == 1)
					dieAnim = ANIM_STD_HIGHIMPACT_LEFT;
				else if (pedPiece == PEDPIECE_RIGHTARM && random > 1 || pedPiece == PEDPIECE_MID && random == 2)
					dieAnim = ANIM_STD_HIGHIMPACT_RIGHT;
				else
					dieAnim = ANIM_STD_HIGHIMPACT_FRONT;
				break;
			case 1:
				if (GetPedState() == PED_DIVE_AWAY)
					dieAnim = ANIM_STD_SPINFORWARD_LEFT;
				else
					dieAnim = ANIM_STD_HIGHIMPACT_LEFT;
				break;
			case 2:
				if (pedPiece == PEDPIECE_LEFTARM && random > 1 || pedPiece == PEDPIECE_MID && random == 1)
					dieAnim = ANIM_STD_SPINFORWARD_LEFT;
				else if (pedPiece == PEDPIECE_RIGHTARM && random > 1 || pedPiece == PEDPIECE_MID && random == 2)
					dieAnim = ANIM_STD_SPINFORWARD_RIGHT;
				else
					dieAnim = ANIM_STD_HIGHIMPACT_BACK;
				break;
			case 3:
				if (GetPedState() == PED_DIVE_AWAY)
					dieAnim = ANIM_STD_SPINFORWARD_RIGHT;
				else
					dieAnim = ANIM_STD_HIGHIMPACT_RIGHT;
				break;
			}
			if (damagedBy && pedPiece != PEDPIECE_TORSO) {
				CVehicle *vehicle = (CVehicle *)damagedBy;
				if (method == WEAPONTYPE_RAMMEDBYCAR) {
					float vehSpeed = vehicle->m_vecMoveSpeed.Magnitude();
					dieDelta = vehSpeed * 8.0f + 4.0f;
				} else {
					float vehSpeed = vehicle->m_vecMoveSpeed.Magnitude();
					dieDelta = vehSpeed * 12.0f + 4.0f;
					dieSpeed = vehSpeed * 16.0f + 1.0f;
				}
			}
			if (dieSpeed > 2.0f)
				dieSpeed = 2.0f;
		} break;
		case WEAPONTYPE_DROWNING: dieAnim = ANIM_STD_DROWN; break;
		case WEAPONTYPE_FALL:
			if (bCollisionProof)
				return false;
			switch (direction) {
			case 0: dieAnim = ANIM_STD_HIGHIMPACT_FRONT; break;
			case 1: dieAnim = ANIM_STD_HIGHIMPACT_LEFT; break;
			case 2: dieAnim = ANIM_STD_HIGHIMPACT_BACK; break;
			case 3: dieAnim = ANIM_STD_HIGHIMPACT_RIGHT; break;
			}
			break;
		}
	}
	if (m_fArmour != 0.0f && ArmourHelpsAgainst(method)) {
		if (this == FindPlayerPed())
			CWorld::Players[CWorld::PlayerInFocus].m_nTimeLastArmourLoss = CTimer::GetTimeInMilliseconds();

		if (m_fArmour <= damage) {
			damage -= m_fArmour;
			m_fArmour = 0.0f;
		} else {
			m_fArmour -= damage;
			damage = 0.0f;
		}
	}

	if (damage != 0.0f) {
		if (this == FindPlayerPed())
			CWorld::Players[CWorld::PlayerInFocus].m_nTimeLastHealthLoss = CTimer::GetTimeInMilliseconds();

		m_nLastWeaponToDamage = method;
		m_lastDamEntity = damagedBy;
	}

	if (!CGame::nastyGame && damagedBy && damagedBy->IsPed() && hitPos) {
		CVector pos;
		CVector dir = damagedBy->GetPosition() - GetPosition();
		//! GUESS: never true here, the compiler removes it: inferred from the room in the frame and from the chainsaw
		//! in FightHitPed
		if (CGame::nastyGame && method == WEAPONTYPE_CHAINSAW) {
			pos = *hitPos + 0.5f * dir;
			dir *= 1.0f / (dir.Magnitude() * 20.0f);
			for (int32 i = 0; i < 2; i++) {
				CVector bloodDir = 1.0f / (dir.Magnitude() * 10.0f) * dir;
				bloodDir.x += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
				bloodDir.y += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
				bloodDir.z += CGeneral::GetRandomNumberInRange(0.1f, 0.2f);
				CParticle::AddParticle((tParticleType)6, pos, bloodDir, nil, 0.0f, 0, 0, 0, 0);
				CParticle::AddParticle((tParticleType)8, pos, dir, nil, 0.0f, 0, 0, 0, 0);
			}
		}
	}
	RegisterAttack(method, damagedBy);

	if (method == WEAPONTYPE_FALL && GetAnimAssociation(GetClump(), ANIM_STD_ROLLOUT_LHS) && m_fHealth >= 1.0f &&
		m_fHealth - damage < 5.0f) {
		m_fHealth = Min(m_fHealth, 5.0f);
	} else if (m_fHealth - damage > 1.0f && !willLinger) {
		m_fHealth -= damage;
	} else if (!InVehicle()) {
		m_fHealth = 0.0f;
		if (dieAnim == ANIM_STD_DROWN)
			m_fBreath = 0.0f;
		SetDie(dieAnim, dieDelta, dieSpeed);

		if (damagedBy == FindPlayerPed() || damagedBy && damagedBy == FindPlayerVehicle()) {
			CDarkel::RegisterKillByPlayer(this, method, headShot);
			CWorld::Players[CWorld::PlayerInFocus].m_nHavocLevel += 10;
			CWorld::Players[CWorld::PlayerInFocus].m_fMediaAttention += 5.0f;
			SetThreatEntity(FindPlayerPed());
		} else {
			CDarkel::RegisterKillNotByPlayer(this, method);
		}
		if (method == WEAPONTYPE_DROWNING) {
			bIsInTheAir = false;
			if (this == FindPlayerPed())
				CStats::TimesDrowned++;
		}
		return true;
	} else if (method == WEAPONTYPE_DROWNING) {
		m_fHealth = 0.0f;
		if (this == FindPlayerPed())
			m_pMyVehicle->SetStatus(STATUS_WRECKED);

		SetDie(ANIM_STD_NUM, 4.0f, 0.0f);
		if (this == FindPlayerPed())
			CStats::TimesDrowned++;
		return true;
	} else {
		if (m_pMyVehicle &&
			(!bNoCriticalHits || m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE ||
				(m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT && m_fHealth <= 1.0f))) {
			CVehicle *pVehicle = m_pMyVehicle;
			bool bDone = false;
			if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE || pVehicle->m_vehType == VEHICLE_TYPE_JETSKI) {
				m_fHealth = 0.0f;
				((CBike *)pVehicle)->KnockOffRider(method, direction, this, false);
				bDone = true;
			} else {
				if (pVehicle->pDriver == this) {
					if (pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_CAR) {
						if (m_pMyVehicle->GetStatus() == STATUS_SIMPLE) {
							m_pMyVehicle->SetStatus(STATUS_PHYSICS);
							CCarCtrl::SwitchVehicleToRealPhysics(m_pMyVehicle);
						}
						m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
						m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
						m_pMyVehicle->AutoPilot.m_nTempAction = TEMPACT_HANDBRAKESTRAIGHT;
						m_pMyVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
					} else if (m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI) {
						CHeli *heli = (CHeli *)m_pMyVehicle;
						if (heli && heli->m_vehType == VEHICLE_TYPE_HELI) {
							heli->m_fPlaneSteer = CGeneral::GetRandomOneInTwo() * 0.1f + -0.05f;
							((CHeli *)m_pMyVehicle)->m_numSwat = 0;
							m_pMyVehicle->BlowUpCar(damagedBy);
							return false;
						}
					}
				}
				if (m_pMyVehicle->CanPedExitCar(true)) {
					SetObjective(OBJECTIVE_LEAVE_CAR_AND_DIE, m_pMyVehicle);
				} else {
					m_fHealth = 0.0f;
					if (m_pMyVehicle && m_pMyVehicle->pDriver == this) {
						SetRadioStation();
						m_pMyVehicle->SetStatus(STATUS_ABANDONED);
					}
					SetDie(dieAnim, dieDelta, dieSpeed);

					if (damagedBy == FindPlayerPed() && damagedBy != this) {
						CWorld::Players[CWorld::PlayerInFocus].m_nHavocLevel += 10;
						CWorld::Players[CWorld::PlayerInFocus].m_fMediaAttention += 5.0f;
					}
				}
			}

			for (int16 i = 0; i < 8; i++) {
				if (pVehicle->GetPassenger(i) && pVehicle->GetPassenger(i) != this && damagedBy)
					pVehicle->GetPassenger(i)->ReactToAttack(damagedBy);
			}

			if (pVehicle->pDriver && pVehicle->pDriver != this && damagedBy)
				pVehicle->pDriver->ReactToAttack(damagedBy);

			if (damagedBy == FindPlayerPed() || damagedBy && damagedBy == FindPlayerVehicle()) {
				CDarkel::RegisterKillByPlayer(this, method, headShot);
				SetThreatEntity(FindPlayerPed());
			} else {
				CDarkel::RegisterKillNotByPlayer(this, method);
			}
			if (bDone)
				return true;
		}
		m_fHealth = 1.0f;
	}
	return false;
}

// 0x1D8B30: the event for the peds and cops around when the player hurts this ped
void
CPed::RegisterAttack(eWeaponType method, CEntity *attacker)
{
	if (attacker == FindPlayerPed()) {
		if (method == WEAPONTYPE_KNIFE || method == WEAPONTYPE_KATANA || method == WEAPONTYPE_MACHETE ||
			method == WEAPONTYPE_CHAINSAW || method == (eWeaponType)53) {
			if (m_nPedType == PEDTYPE_COP)
				CEventList::RegisterEvent(
					EVENT_ASSAULT_NASTYWEAPON_POLICE, EVENT_ENTITY_PED, this, (CPed *)attacker, 2000);
			else
				CEventList::RegisterEvent(EVENT_ASSAULT_NASTYWEAPON, EVENT_ENTITY_PED, this, (CPed *)attacker, 2000);
		} else {
			if (m_nPedType == PEDTYPE_COP)
				CEventList::RegisterEvent(EVENT_ASSAULT_POLICE, EVENT_ENTITY_PED, this, (CPed *)attacker, 2000);
			else
				CEventList::RegisterEvent(EVENT_ASSAULT, EVENT_ENTITY_PED, this, (CPed *)attacker, 2000);
		}
	}
}

void
CPed::RemoveBodyPart(int32 nodeId, int8 direction)
{
	if (m_pFrames[nodeId]->hanimFrame && CGame::nastyGame) {
		if (GetIsOnScreen()) {
			CVector pos(0.0f, 0.0f, 0.0f);
			m_pedIK.GetComponentPosition(pos, nodeId);
			CParticle::AddParticle((tParticleType)81, pos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.1f, 0, 0, 0, 0);
			for (uint8 i = 0; i < 16; i++)
				CParticle::AddParticle((tParticleType)7, pos, CVector(0.0f, 0.0f, 0.03f), NULL, 0.0f, 0, 0, 0, 0);
		}
		if (nodeId == PED_HEAD)
			bBodyPartJustCameOff = true;
		m_bodyPartBleeding = nodeId;
	}
}

bool
CPed::IsPedHeadAbovePos(float zOffset)
{
	CVector pos(0.0f, 0.0f, 0.0f);
	TransformToNode(pos, PED_HEAD);
	if (GetPosition().z + zOffset < pos.z)
		return true;
	return false;
}

bool
CPed::GetPedBoneWorldPosition(CVector &pos, int32 node) const
{
	CVector result(0.0f, 0.0f, 0.0f);
	if (node < 1 || node > 17) {
		pos = result;
		return false;
	} else {
		RslTAnimTree *hier = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
		int32 index = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(node));
		RslMatrix *matrices = RslTAnimTreeGetMatrixArray(hier);
		RslV3TransformPoints(&result, &result, 1, &matrices[index]);
		pos = result;
		return true;
	}
}

bool
CPed::PlacePedOnDryLand()
{
	float waterLevel = 0.0f;

	CWaterLevel::GetWaterLevelNoWaves(px, py, pz, &waterLevel);

	CVector potentialGround = GetPosition();
	potentialGround.z = waterLevel;

	if (!CWorld::TestSphereAgainstWorld(potentialGround, 5.0f, NULL, true, false, false, false, false, false))
		return false;

	potentialGround = gaTempSphereColPoints[0].point;
	CVector potentialGroundDist = potentialGround - GetPosition();
	potentialGroundDist.z = 0.0f;
	potentialGroundDist.Normalise();

	CVector posToCheck = potentialGround + potentialGroundDist * 0.5f;
	posToCheck.z = waterLevel + 3.0f;
	CColPoint foundCol;
	CEntity *foundEnt = NULL;
	if (CWorld::ProcessVerticalLine(
			posToCheck, waterLevel - 1.0f, foundCol, foundEnt, true, true, false, true, false, false, NULL) &&
		foundCol.GetPoint().z >= waterLevel && foundEnt != m_pCurSurface) {
		SetPosition(posToCheck.x, posToCheck.y, foundCol.GetPoint().z + 0.8f);
		SetIsStanding(true);
		SetWasStanding(true);
		return true;
	}
	posToCheck = GetPosition() + potentialGroundDist * 5.0f;
	posToCheck.z = waterLevel + 3.0f;
	if (CWorld::ProcessVerticalLine(
			posToCheck, waterLevel - 1.0f, foundCol, foundEnt, true, true, false, true, false, false, NULL) &&
		foundCol.GetPoint().z >= waterLevel && foundEnt != m_pCurSurface) {
		SetPosition(posToCheck.x, posToCheck.y, foundCol.GetPoint().z + 0.8f);
		SetIsStanding(true);
		SetWasStanding(true);
		return true;
	}
	return false;
}

void
CPed::CollideWithPed(CPed *collideWith)
{
	CAnimBlendAssociation *animAssoc;
	AnimationId animToPlay;

	bool weAreMissionChar = CharCreatedBy == MISSION_CHAR;
	bool heIsMissionChar = collideWith->CharCreatedBy == MISSION_CHAR;
	CVector posDiff = collideWith->GetPosition() - GetPosition();
	int waitTime = 0;

	bool weDontLookToHim = false;
	if (DotProduct(posDiff, GetForward()) > 0.0f)
		weDontLookToHim = true;
	bool heLooksToUs = false;
	if (DotProduct(posDiff, collideWith->GetForward()) < 0.0f)
		heLooksToUs = true;

	if (GetFight(this)->unk_125F78() && !collideWith->IsPlayingAirAnim()) {
		if (DotProduct(posDiff, collideWith->GetRight()) > 0.0f) {
			ApplyMoveForce(GetRight() + CVector(0.0f, 0.0f, 0.1f));
			if (heLooksToUs)
				animToPlay = ANIM_STD_HIGHIMPACT_LEFT;
			else
				animToPlay = ANIM_STD_SPINFORWARD_LEFT;
		} else {
			ApplyMoveForce(-GetRight() + CVector(0.0f, 0.0f, 0.1f));
			if (heLooksToUs)
				animToPlay = ANIM_STD_HIGHIMPACT_RIGHT;
			else
				animToPlay = ANIM_STD_SPINFORWARD_RIGHT;
		}
		if (GetPedState() == PED_ATTACK && collideWith->IsPedInControl())
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_49, 0.0f);
		collideWith->SetFall(3000, animToPlay, 0);
	}
	if (!collideWith->CanBeInterrupted())
		return;

	if (!weAreMissionChar && collideWith->IsPlayer() && collideWith->GetPedState() == PED_MAKE_CALL) {
		bool isRunning = false;
		if (GetMoveState() == PEDMOVE_RUN || GetMoveState() == PEDMOVE_SPRINT)
			isRunning = true;
		SetFindPathAndFlee(collideWith, 5000);
		if (!isRunning)
			SetMoveState(PEDMOVE_WALK);
		return;
	}
	if (m_nWaitState == WAITSTATE_SUN_BATHE_IDLE) {
		SetGetUp();
		return;
	}
	if (collideWith->m_nWaitState == WAITSTATE_SUN_BATHE_IDLE) {
		collideWith->SetGetUp();
		return;
	}

	if (GetMoveState() == PEDMOVE_NONE || GetMoveState() == PEDMOVE_STILL) {
		if (!IsPedInControl())
			return;
		if (collideWith->GetMoveState() == PEDMOVE_NONE || collideWith->GetMoveState() == PEDMOVE_STILL)
			return;

		if (m_nPedType == collideWith->m_nPedType && m_nPedType != PEDTYPE_CIVMALE && m_nPedType != PEDTYPE_CIVFEMALE) {
			if (heLooksToUs && collideWith->GetPedState() != PED_STEP_AWAY && GetPedState() != PED_STEP_AWAY &&
				CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
				SetEvasiveStep(collideWith, 1);
				m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 3000;
			}
		} else if (!weAreMissionChar && heLooksToUs && m_pedStats->m_fear > 100 - collideWith->m_pedStats->m_temper) {
			if (CGeneral::GetRandomNumber() & 1 && CTimer::GetTimeInMilliseconds() < m_nPedStateTimer) {
				SetEvasiveStep(collideWith, 2);
				m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 3000;
			} else if (collideWith->GetMoveState() > PEDMOVE_WALK && collideWith->GetMoveState() < PEDMOVE_THROWN) {
				waitTime = 2000;
				SetWaitState(WAITSTATE_PLAYANIM_DUCK, &waitTime);
			}
		}
	} else if (IsPlayer() && ((CPlayerPed *)this)->m_fMoveSpeed > 1.8f ||
		!IsPlayer() && !(heIsMissionChar && weAreMissionChar) &&
			(GetMoveState() == PEDMOVE_RUN || GetMoveState() == PEDMOVE_SPRINT) &&
			!(GetObjective() == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION && GetPedInObjective() == collideWith) &&
			!(collideWith->GetObjective() == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION &&
				collideWith->GetPedInObjective() == this)) {
		if (!heIsMissionChar && collideWith->m_pedStats->m_defendWeakness > 1.5f &&
			m_pedStats->m_defendWeakness > collideWith->m_pedStats->m_defendWeakness) {
			if (DotProduct(posDiff, collideWith->GetRight()) > 0.0f) {
				ApplyMoveForce(GetRight() + CVector(0.0f, 0.0f, 0.1f));
				if (heLooksToUs)
					animToPlay = ANIM_STD_HIGHIMPACT_LEFT;
				else
					animToPlay = ANIM_STD_SPINFORWARD_LEFT;
			} else {
				ApplyMoveForce(-GetRight() + CVector(0.0f, 0.0f, 0.1f));
				if (heLooksToUs)
					animToPlay = ANIM_STD_HIGHIMPACT_RIGHT;
				else
					animToPlay = ANIM_STD_SPINFORWARD_RIGHT;
			}
			if (GetPedState() == PED_ATTACK && collideWith->IsPedInControl())
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_49, 0.0f);
			collideWith->SetFall(3000, animToPlay, 0);
		} else {
			if (heLooksToUs) {
				if (DotProduct(posDiff, collideWith->GetRight()) > 0.0f) {
					ApplyMoveForce(GetRight() + CVector(0.0f, 0.0f, 0.1f));
					if (collideWith->GetMoveState() == PEDMOVE_RUN || collideWith->GetMoveState() == PEDMOVE_SPRINT)
						animToPlay = ANIM_STD_HITBYGUN_LEFT;
					else
						animToPlay = ANIM_STD_HIT_LEFT;
				} else {
					ApplyMoveForce(-GetRight() + CVector(0.0f, 0.0f, 0.1f));
					if (collideWith->GetMoveState() == PEDMOVE_RUN || collideWith->GetMoveState() == PEDMOVE_SPRINT)
						animToPlay = ANIM_STD_HITBYGUN_RIGHT;
					else
						animToPlay = ANIM_STD_HIT_RIGHT;
				}
			} else {
				if (collideWith->GetMoveState() == PEDMOVE_RUN || collideWith->GetMoveState() == PEDMOVE_SPRINT)
					animToPlay = ANIM_STD_HITBYGUN_BACK;
				else
					animToPlay = ANIM_STD_HIT_BACK;
			}
			if (collideWith->IsPedInControl() && CTimer::GetTimeInMilliseconds() > collideWith->m_nPedStateTimer) {
				animAssoc = collideWith->BlendAnimation(
					(RslElementGroup *)collideWith->m_rslObject, ASSOCGRP_STD, animToPlay, 8.0f);
				animAssoc->flags |= ASSOC_FADEOUTWHENDONE;
				collideWith->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 1000;
				if (GetPedState() == PED_ATTACK)
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_49, 0.0f);
			}
		}
	} else if (GetObjective() == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION || GetObjective() == OBJECTIVE_GOTO_CHAR_ON_FOOT) {
		if (GetPedInObjective() &&
			(collideWith == GetPedInObjective() || collideWith->GetPedInObjective() == GetPedInObjective()) &&
			CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
			if (heLooksToUs) {
				SetEvasiveStep(collideWith, 1);
				m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 3000;
			}
		} else if (weDontLookToHim && IsPedInControl() && m_pedStats != collideWith->m_pedStats) {
			if (collideWith->m_pedStats->m_fear > 100 - m_pedStats->m_temper && !collideWith->IsPlayer() &&
				CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
				SetLookFlag(collideWith, false);
				TurnBody();
				animAssoc = BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_PARTIAL_PUNCH, 8.0f);
				animAssoc->flags |= ASSOC_FADEOUTWHENDONE;
				m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 2000;
			} else if (!collideWith->IsPlayer()) {
				if (DotProduct(posDiff, collideWith->GetRight()) > 0.0f)
					collideWith->m_fRotationCur -= collideWith->m_headingRate;
				else
					collideWith->m_fRotationCur += collideWith->m_headingRate;
			} else {
				if (DotProduct(posDiff, GetRight()) > 0.0f)
					m_fRotationCur += m_headingRate;
				else
					m_fRotationCur -= m_headingRate;
			}
		}
	} else if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
		if (!heIsMissionChar && (weAreMissionChar || collideWith->GetMoveState() == PEDMOVE_STILL)) {
			if (m_pedStats->m_temper > m_pedStats->m_fear && GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED &&
				CharCreatedBy != MISSION_CHAR && collideWith->m_nPedType != PEDTYPE_CIVFEMALE &&
				collideWith->m_nPedType != m_nPedType &&
				collideWith->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED) {
				SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, collideWith);
				SetObjectiveTimer(2000);
			} else {
				SetDirectionToWalkAroundObject(collideWith);
				Say(SOUND_PED_PED_COLLISION);
			}
			m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(250, 450);
		} else if (!gbPathSeekForAll && weAreMissionChar &&
			(GetPedState() == PED_SEEK_POS || GetPedState() == PED_SEEK_ENTITY)) {
			if (collideWith->GetMoveState() != PEDMOVE_STILL &&
				(!collideWith->IsPlayer() || collideWith->IsPlayer() && CPad::GetPad(0)->ArePlayerControlsDisabled())) {
				CVector2D ourDist, hisDist;
				ourDist = CVector2D(GetPosition() - GetSeekPos());
				hisDist = CVector2D(collideWith->GetPosition() - GetSeekPos());
				if (ourDist.MagnitudeSqr() > hisDist.MagnitudeSqr() || ourDist.MagnitudeSqr() < 1.5f) {
					waitTime = 500;
					SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
					m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + waitTime;
				} else {
					waitTime = 1000;
					collideWith->SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
					collideWith->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + waitTime;
				}
			} else if (collideWith->GetMoveState() == PEDMOVE_STILL) {
				SetDirectionToWalkAroundObject(collideWith);
			}
		} else if (GetPedInObjective() == FindPlayerPed() &&
			(GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT || GetObjective() == OBJECTIVE_KILL_CHAR_ANY_MEANS) &&
			collideWith != GetPedInObjective()) {
			if (collideWith->GetMoveState() != PEDMOVE_STILL && GetWeapon()->IsTypeMelee() &&
				collideWith->GetPedInObjective() == GetPedInObjective()) {
				CPlayerPed *player = (CPlayerPed *)GetPedInObjective();
				int16 ourIndex = -1;
				int16 hisIndex = -1;
				for (int i = 0; i < 6; i++) {
					if (player->m_pFight->m_pMeleeList[i] == this)
						ourIndex = i;
					else if (player->m_pFight->m_pMeleeList[i] == collideWith)
						hisIndex = i;
				}
				CVector2D ourDist, hisDist;
				ourDist = CVector2D(GetPosition() - GetSeekPos());
				hisDist = CVector2D(collideWith->GetPosition() - GetSeekPos());
				bool weAreCloser = ourDist.MagnitudeSqr() < hisDist.MagnitudeSqr();
				if (ourIndex > 0) {
					if (!weAreCloser) {
						if (hisIndex > 0) {
							waitTime = 300;
							SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
							m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + waitTime;
						} else if (collideWith->GetPedInObjective() == FindPlayerPed()) {
							player->RemovePedFromMeleeList(this);
							waitTime = 500;
							SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
							m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + waitTime;
						}
					}
				} else if (!weAreCloser) {
					waitTime = 300;
					SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
					m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + waitTime;
				}
			} else {
				SetDirectionToWalkAroundObject(collideWith);
			}
		} else {
			if (!weAreMissionChar && m_pedStats->m_fear > 100 - collideWith->m_pedStats->m_temper &&
				(!collideWith->IsPlayer() && collideWith->GetMoveState() != PEDMOVE_NONE &&
						collideWith->GetMoveState() != PEDMOVE_STILL ||
					collideWith->IsPlayer() && ((CPlayerPed *)collideWith)->m_fMoveSpeed > 1.0f)) {
				SetEvasiveStep(collideWith, 2);
			} else {
				SetDirectionToWalkAroundObject(collideWith);
				if (!weAreMissionChar)
					Say(SOUND_PED_PED_COLLISION);
			}
		}
	}

	if (IsPlayer()) {
		SetLookFlag(collideWith, true);
		SetLookTimer(800);
	}
}

// the length; without a length the result is the null vector
static inline float
NormaliseSafe(CVector &v)
{
	float length = v.Magnitude();
	if (length > 0.0f)
		v *= 1.0f / length;
	else
		v = CVector(0.0f, 0.0f, 0.0f);
	return length;
}

void
CPed::KillPedWithCar(CPhysical *entity, float impulse)
{
	CVehicle *car = (CVehicle *)entity;
	if (GetPedState() == PED_FALL || GetPedState() == PED_DIE) {
		if (!m_pCollidingEntity || car->GetStatus() == STATUS_PLAYER)
			m_pCollidingEntity = car;
		return;
	}
	if (GetPedState() == PED_DEAD)
		return;
	if (m_pCurSurface && m_pCurSurface->IsVehicle() &&
		(((CVehicle *)m_pCurSurface)->GetVehicleType() == VEHICLE_TYPE_BOAT ||
			((CVehicle *)m_pCurSurface)->GetVehicleType() == VEHICLE_TYPE_JETSKI || IsPlayer()))
		return;
	CVector distVec = GetPosition() - car->GetPosition();
	if ((impulse > 12.0f || car->GetModelIndex() == MI_TRAIN) && !IsPlayer()) {
		uint8 randVal = CGeneral::GetRandomNumber() & 3;
		int32 nodeToDamage = PED_TORSO;
		eWeaponType killMethod = WEAPONTYPE_RAMMEDBYCAR;
		if (car == FindPlayerVehicle()) {
			uint8 shakeFreq = Min(250.0f, car->GetMoveSpeed().Magnitude() * 200000.0f / car->m_fMass + 80.0f);
			uint16 shakeTime = 40000 / shakeFreq;
			CPad::GetPad(0)->StartShake(shakeTime, shakeFreq);
		}
		bIsStanding = false;
		CVector2D carDir(-car->GetMoveSpeed().x, -car->GetMoveSpeed().y);
		int32 damageDir = GetLocalDirection(carDir);
		CColModel *colModel = CModelInfo::ms_modelInfoPtrs[car->GetModelIndex()]->GetColModel();
		float rightDot = DotProduct(distVec, car->GetRight());
		float carMaxX = colModel->boundingBox.max.x;
		float upDot = DotProduct(distVec, car->GetUp());
		if (car->GetModelIndex() == MI_TRAIN) {
			nodeToDamage = PED_HEAD;
			killMethod = WEAPONTYPE_RUNOVERBYCAR;
			CVector speed = car->GetMoveSpeed() * 0.9f;
			speed.z = 0.0f;
			SetMoveSpeed(speed);
			if (damageDir == 1 || damageDir == 3)
				damageDir = 2;
			if (CGame::nastyGame)
				DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_SPLATTER, 1.0f, 1.0f);
		} else if (DotProduct(car->GetMoveSpeed(), car->GetForward()) < 0.0f) {
		} else {
			if (Abs(rightDot) > carMaxX * 0.99f) {
				nodeToDamage = PED_UPPERARML;
				if (rightDot > 0.0f)
					nodeToDamage = PED_UPPERARMR;
				if (Abs(DotProduct(distVec, car->GetForward())) < colModel->boundingBox.max.y * 0.85f) {
					killMethod = WEAPONTYPE_RUNOVERBYCAR;
					CVector speed;
					speed = car->GetMoveSpeed() * 0.9f;
					speed.z = 0.0f;
					SetMoveSpeed(speed);
					if (damageDir == 1 || damageDir == 3)
						damageDir = 2;
					if (CGame::nastyGame)
						DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_SPLATTER, 1.0f, 1.0f);
				}
			} else if ((upDot > 0.1f && randVal > 1) || randVal == 0) {
				nodeToDamage = PED_MID;
				CColModel *col = CModelInfo::ms_modelInfoPtrs[car->GetModelIndex()]->GetColModel();
				const CVector &max = col->boundingBox.max;
				float carLength = col->boundingBox.min.y;
				float maxY = max.y;
				float carHighestZ = max.z;
				if (car->GetForward().z < -0.2f) {
					CVector highest = car->GetPosition() + carHighestZ * car->GetUp() + carLength * car->GetForward();
					carHighestZ = highest.z;
					carLength = maxY - carLength;
				} else if (car->GetForward().z > 0.1f) {
					CVector highest = car->GetPosition() + carHighestZ * car->GetUp() + maxY * car->GetForward();
					carHighestZ = highest.z;
					carLength = maxY;
					float highestZDist = carHighestZ - GetPosition().z;
					if (highestZDist > 0.0f) {
						GetMatrix().pz += highestZDist * 0.5f;
						carHighestZ += (carHighestZ - GetPosition().z) * 0.25f;
					}
				} else {
					CVector highest = car->GetPosition() + carHighestZ * car->GetUp();
					carHighestZ = highest.z;
					carLength = CModelInfo::ms_modelInfoPtrs[car->GetModelIndex()]->GetColModel()->boundingBox.max.y;
				}
				float jumpSpeed = (carHighestZ - GetPosition().z) / (carLength / car->GetMoveSpeed().Magnitude());
				jumpSpeed *= (CGeneral::GetRandomNumber() & 0xFF) * 0.002f + 1.5f;
				distVec = car->GetMoveSpeed();
				distVec.Normalise();
				distVec = distVec * (jumpSpeed * 0.2f);
				if (damageDir == 1 || damageDir == 3)
					distVec.z += jumpSpeed * 1.5f;
				else
					distVec.z += jumpSpeed;
				distVec.z = Min(0.1f, distVec.z);
				SetMoveSpeed(distVec);
				ApplyMoveForce(0.0f, 0.0f, Min(1.0f, m_fMass / 90.0f) * 0.2f);
				damageDir += 2;
				if (damageDir > 3)
					damageDir -= 4;
				if (car->IsVehicle() && car->GetVehicleType() == VEHICLE_TYPE_CAR) {
					CObject *bonnet = ((CAutomobile *)car)->RemoveBonnetInPedCollision();
					if (bonnet) {
						if (CGeneral::GetRandomNumber() & 1)
							bonnet->SetMoveSpeed(GetMoveSpeed() + 0.1f * car->GetRight() + 0.5f * car->GetUp());
						else
							bonnet->SetMoveSpeed(GetMoveSpeed() - 0.1f * car->GetRight() + 0.5f * car->GetUp());
						CVector force = car->GetUp() * 10.0f;
						bonnet->ApplyTurnForce(
							force.x, force.y, force.z, car->GetForward().x, car->GetForward().y, car->GetForward().z);
					}
				}
				distVec = GetPosition() - car->GetPosition();
			} else {
				nodeToDamage = PED_HEAD;
				killMethod = WEAPONTYPE_RUNOVERBYCAR;
				CVector speed;
				speed = car->GetMoveSpeed() * 0.9f;
				speed.z = 0.0f;
				SetMoveSpeed(speed);
				if (damageDir == 1 || damageDir == 3)
					damageDir = 2;
				if (CGame::nastyGame)
					DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_SPLATTER, 1.0f, 1.0f);
			}
		}
		if (car->IsVehicle() && car->pDriver) {
			if (m_nPedType == PEDTYPE_COP)
				CEventList::RegisterEvent(EVENT_HIT_AND_RUN_COP, EVENT_ENTITY_PED, this, car->pDriver, 1000);
			else
				CEventList::RegisterEvent(EVENT_HIT_AND_RUN, EVENT_ENTITY_PED, this, car->pDriver, 1000);
		}
		switch (nodeToDamage) {
		case PED_UPPERARMR: InflictDamage(car, killMethod, 1000.0f, PEDPIECE_RIGHTARM, damageDir); break;
		case PED_UPPERARML: InflictDamage(car, killMethod, 1000.0f, PEDPIECE_LEFTARM, damageDir); break;
		case PED_HEAD: InflictDamage(car, killMethod, 1000.0f, PEDPIECE_HEAD, damageDir); break;
		case PED_MID:
		default: InflictDamage(car, killMethod, 1000.0f, PEDPIECE_MID, damageDir); break;
		}
		if ((GetPedState() == PED_DIE || GetPedState() == PED_DEAD) && bIsPedDieAnimPlaying && !m_pCollidingEntity)
			m_pCollidingEntity = car;
		if (nodeToDamage == PED_MID)
			bKnockedUpIntoAir = true;
		else
			bKnockedUpIntoAir = false;
		distVec.Normalise();
		CVector force = distVec * (Min(1.0f, car->m_fMass / 1400.0f) * -100.0f);
		car->ApplyMoveForce(force.x, force.y, force.z);
		Say(SOUND_PED_DEFEND);
	} else if ((m_vecDamageNormal.z < -0.8f && impulse > 3.0f) ||
		(impulse > 6.0f && (!IsPlayer() || impulse > 10.0f))) {
		bIsStanding = false;
		CVector2D carDir(-car->GetMoveSpeed().x, -car->GetMoveSpeed().y);
		int32 fallDirection = GetLocalDirection(carDir);
		if (IsPlayer() && car->GetModelIndex() == MI_TRAIN)
			InflictDamage(car, WEAPONTYPE_RAMMEDBYCAR, 150.0f, PEDPIECE_TORSO, fallDirection);
		else
			InflictDamage(car, WEAPONTYPE_RAMMEDBYCAR, 30.0f, PEDPIECE_TORSO, fallDirection);
		SetFall(1000, (AnimationId)(fallDirection + ANIM_STD_HIGHIMPACT_FRONT), true);
		if ((GetPedState() == PED_FALL || GetPedState() == PED_DIE || GetPedState() == PED_DEAD) &&
			!m_pCollidingEntity &&
			(!IsPlayer() || bHasHitWall != 0 || car->GetModelIndex() == MI_TRAIN || m_vecDamageNormal.z < -0.8f))
			m_pCollidingEntity = car;
		bKnockedUpIntoAir = false;
		CVector speed = GetMoveSpeed();
		if (car->GetModelIndex() != MI_TRAIN && bHasHitWall == 0)
			speed = car->GetMoveSpeed() * 0.75f;
		speed.z = 0.0f;
		SetMoveSpeed(speed);
		distVec.Normalise();
		// pushed mostly in the direction of the car
		CVector carSpeedDir = car->GetMoveSpeed();
		carSpeedDir.z = 0.0f;
		float carSpeed = NormaliseSafe(carSpeedDir);
		CVector pushDir = distVec * 0.05f + carSpeedDir * 0.95f;
		{
			CVector force = Max(0.0f, Min(1.5f, carSpeed * 10.0f)) * 2.0f * Min(1.0f, m_fMass / 90.0f) * pushDir;
			ApplyMoveForce(force.x, force.y, force.z);
		}
		CVector carForce = distVec * (Min(1.0f, car->m_fMass / 1000.0f) * -60.0f);
		car->ApplyMoveForce(carForce.x, carForce.y, carForce.z);
		Say(SOUND_PED_DEFEND);
	}
	if (IsGangMember() && car->pDriver && car->pDriver->IsPlayer())
		RegisterThreatWithGangPeds(car->pDriver);
}

// the virtual functions that CQuad adds to CAutomobile (vtable 0x491AC0), until they are in newvehicles.h
class CQuadVirtuals : public CQuad {
public:
	CQuadVirtuals();
	virtual void unk_vtE0(); // 0x401C90
	virtual void unk_vtE4(); // 0x401CB8
	virtual void ProcessRider(CPed *rider, int32 unk); // 0x4027A0
};

static inline CAnimBlendAssociation *
GetRiderAnim(CPed *ped, AnimationId anim)
{
	return ped->GetAnimAssociation(ped->GetClump(), anim);
}
static inline float
GetAnimLength(CAnimBlendAssociation *assoc)
{
	return assoc->hierarchy->totalLength;
}
static inline CAnimBlendAssociation *
AddRiderAnim(CPed *ped, AssocGroupId group, AnimationId anim)
{
	return ped->AddAnimation(ped->GetClump(), group, anim);
}
static inline CAnimBlendAssociation *
BlendRiderAnim(CPed *ped, AssocGroupId group, AnimationId anim, float delta)
{
	return ped->BlendAnimation(ped->GetClump(), group, anim, delta);
}

// new in VCS, the parts of DriveVehicle are functions of their own: the rider of a motor bike
void
CPed::DriveBike()
{
	CBike *bike = (CBike *)m_pMyVehicle;
	float blendDelta = 1.0f;
	float targetUDLean = 0.0f;
	CAnimBlendAssociation *leftAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_LEFT);
	CAnimBlendAssociation *rightAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_RIGHT);
	CAnimBlendAssociation *stillAssoc = GetRiderAnim(this, bike->GetReadyAnim());
	CAnimBlendAssociation *fwdAssoc, *backAssoc;
	if (IsPlayer()) {
		fwdAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_LEANF);
		backAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_LEANB);
	}
	CAnimBlendAssociation *walkbackAssoc = GetRiderAnim(this, bike->GetWalkBackAnim());
	CAnimBlendAssociation *drivebyAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_DRIVEBY_LHS);
	if (!drivebyAssoc)
		drivebyAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_DRIVEBY_RHS);
	if (!drivebyAssoc)
		drivebyAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_DRIVEBY_FORWARD);
	float velocityFwdDotProd = DotProduct(bike->m_vecMoveSpeed, bike->GetForward());

	if (m_vecTurnSpeed.MagnitudeSqr() > 0.09f) {
		bike->KnockOffRider(WEAPONTYPE_FALL, 2, this, false);
		if (bike->GetPassenger(0))
			bike->KnockOffRider(WEAPONTYPE_FALL, 2, bike->GetPassenger(0), false);
		return;
	}
	if (!drivebyAssoc && Abs(velocityFwdDotProd) < 0.02f) {
		if (!stillAssoc || stillAssoc->blendAmount < 1.0f && stillAssoc->blendDelta <= 0.0f)
			stillAssoc = BlendRiderAnim(this, bike->GetAnimGroupId(), bike->GetReadyAnim(), 2.0f);
	} else if (velocityFwdDotProd < 0.0f) {
		if (velocityFwdDotProd < bike->pHandling->Transmission.fMaxReverseVelocity * 3.5f &&
			(bike->m_nWheelsOnGround || bike->GetUp().z < -0.5f)) {
			bike->KnockOffRider(WEAPONTYPE_FALL, 2, this, false);
			if (bike->GetPassenger(0))
				bike->KnockOffRider(WEAPONTYPE_FALL, 2, bike->GetPassenger(0), false);
			return;
		}
		if (bike->m_fGasPedal < 0.0f && velocityFwdDotProd > bike->pHandling->Transmission.fMaxReverseVelocity * 1.5f) {
			if (!walkbackAssoc || walkbackAssoc->blendAmount < 1.0f && walkbackAssoc->blendDelta <= 0.0f)
				walkbackAssoc = BlendRiderAnim(this, bike->GetAnimGroupId(), m_pMyVehicle->GetWalkBackAnim(), 4.0f);
		} else {
			if (IsPlayer() && velocityFwdDotProd < bike->pHandling->Transmission.fMaxReverseVelocity * 1.5f)
				targetUDLean = -1.0f;
			if (stillAssoc && stillAssoc->blendDelta >= 0.0f)
				stillAssoc->blendDelta = -4.0f;
			if (walkbackAssoc && walkbackAssoc->blendDelta >= 0.0f)
				walkbackAssoc->blendDelta = -4.0f;
		}
	} else {
		if (stillAssoc && stillAssoc->blendDelta >= 0.0f)
			stillAssoc->blendDelta = -4.0f;
		if (walkbackAssoc && walkbackAssoc->blendDelta >= 0.0f)
			walkbackAssoc->blendDelta = -4.0f;
	}

	if (stillAssoc)
		blendDelta -=
			Min(1.0f, stillAssoc->blendAmount + stillAssoc->blendDelta * CTimer::GetTimeStepNonClippedInSeconds());
	if (drivebyAssoc)
		blendDelta -= Min(blendDelta,
			drivebyAssoc->blendAmount + drivebyAssoc->blendDelta * CTimer::GetTimeStepNonClippedInSeconds());
	if (walkbackAssoc)
		blendDelta -= Min(blendDelta,
			walkbackAssoc->blendAmount + walkbackAssoc->blendDelta * CTimer::GetTimeStepNonClippedInSeconds());

	float targetLRLean, timeBlend, neededAngForWheelie, stoppieAng;

	// Smooth the lean amount
	targetLRLean = bike->GetRideAnimData()->m_fLeanLRAngle / bike->pBikeHandling->fFullAnimLean;
	if (targetUDLean == -1.0f)
		targetLRLean = 0.0f;
	if (targetLRLean > 1.0f)
		targetLRLean = 1.0f;
	else if (targetLRLean < -1.0f)
		targetLRLean = -1.0f;
	timeBlend = Pow(0.86f, CTimer::GetTimeStep());
	bike->GetRideAnimData()->m_fPedLeanAmountLR =
		targetLRLean * (1.0f - timeBlend) + bike->GetRideAnimData()->m_fPedLeanAmountLR * timeBlend;

	if (!IsPlayer()) {
		targetUDLean = 0.0f;
	} else if (targetUDLean > -1.0f) {
		targetUDLean = bike->GetRideAnimData()->m_fLeanInput;
		bike->bWheelieCam = false;
		neededAngForWheelie = 1.0f;
		if (bike->m_aWheelTimer[0] == 0.0f && bike->m_aWheelTimer[1] == 0.0f && bike->GetForward().z > 0.0f &&
			(bike->m_aWheelTimer[2] != 0.0f || bike->m_aWheelTimer[3] != 0.0f)) {
			neededAngForWheelie = bike->pBikeHandling->fWheelieAng - bike->GetForward().z;
			if (neededAngForWheelie < bike->pBikeHandling->fWheelieAng * 0.5f)
				bike->bWheelieCam = true;
		} else if (bike->m_aWheelTimer[2] == 0.0f && bike->m_aWheelTimer[3] == 0.0f && bike->GetForward().z < 0.0f &&
			(bike->m_aWheelTimer[0] != 0.0f || bike->m_aWheelTimer[1] != 0.0f)) {
			if (bike->pBikeHandling->fStoppieAng - bike->GetForward().z > bike->pBikeHandling->fStoppieAng * 0.6f)
				bike->bWheelieCam = true;
		}
		if (neededAngForWheelie < 0.15f)
			targetUDLean = Max(targetUDLean, 0.25f);
		else if (bike->m_fBrakePedal > 0.5f && velocityFwdDotProd > 0.01f)
			targetUDLean = Max(targetUDLean, 0.1f);
		else if (bike->m_fGasPedal > 0.5f && targetUDLean <= 0.0f &&
			velocityFwdDotProd < bike->pHandling->Transmission.fMaxCruiseVelocity * 0.3f)
			targetUDLean = Min(targetUDLean, 0.1f);

		float targetLRLeanABS = Abs(targetLRLean);
		if (targetLRLeanABS > 0.3f)
			targetUDLean *= Max(0.0f, 1.0f - (targetLRLeanABS - 0.3f) * (50.0f / 13.0f));
	}

	if (IsPlayer()) {
		float timeBlend = Pow(0.89f, CTimer::GetTimeStep());
		bike->GetRideAnimData()->m_fPedLeanAmountUD =
			targetUDLean * (1.0f - timeBlend) + bike->GetRideAnimData()->m_fPedLeanAmountUD * timeBlend;
	} else {
		bike->GetRideAnimData()->m_fPedLeanAmountUD = 0.0f;
	}

	float leftRightLeanAmount, fwdBackLeanAmount;
	if (Abs(bike->GetRideAnimData()->m_fPedLeanAmountLR) > 0.56f || !IsPlayer()) {
		fwdBackLeanAmount = 0.0f;
		leftRightLeanAmount = 1.0f;
	} else if (Abs(bike->GetRideAnimData()->m_fPedLeanAmountUD) > 0.56f) {
		fwdBackLeanAmount = 1.0f;
		leftRightLeanAmount = 0.0f;
	} else {
		fwdBackLeanAmount = bike->GetRideAnimData()->m_fPedLeanAmountUD;
		leftRightLeanAmount = bike->GetRideAnimData()->m_fPedLeanAmountLR;
		float smoothLeanMag = Sqrt(fwdBackLeanAmount * fwdBackLeanAmount + leftRightLeanAmount * leftRightLeanAmount);
		if (smoothLeanMag > 0.01f) {
			fwdBackLeanAmount = Abs(fwdBackLeanAmount / smoothLeanMag);
			leftRightLeanAmount = Abs(leftRightLeanAmount / smoothLeanMag);
		} else {
			fwdBackLeanAmount = Abs(fwdBackLeanAmount);
			leftRightLeanAmount = Abs(leftRightLeanAmount);
		}
	}
	fwdBackLeanAmount *= blendDelta;
	leftRightLeanAmount *= blendDelta;
	if (drivebyAssoc) {
		leftRightLeanAmount = 0.0f;
		fwdBackLeanAmount = 0.0f;
	}

	if (IsPlayer()) {
		if (!fwdAssoc)
			fwdAssoc = AddRiderAnim(this, bike->GetAnimGroupId(), ANIM_BIKE_LEANF);
		if (!backAssoc)
			backAssoc = AddRiderAnim(this, bike->GetAnimGroupId(), ANIM_BIKE_LEANB);

		if (bike->GetRideAnimData()->m_fPedLeanAmountUD >= 0.0f) {
			fwdAssoc->blendAmount = fwdBackLeanAmount;
			fwdAssoc->SetCurrentTime(GetAnimLength(fwdAssoc) * bike->GetRideAnimData()->m_fPedLeanAmountUD);
			fwdAssoc->flags &= ~ASSOC_RUNNING;
			backAssoc->blendAmount = 0.0f;
		} else {
			backAssoc->blendAmount = fwdBackLeanAmount;
			backAssoc->SetCurrentTime(GetAnimLength(backAssoc) * -bike->GetRideAnimData()->m_fPedLeanAmountUD);
			backAssoc->flags &= ~ASSOC_RUNNING;
			fwdAssoc->blendAmount = 0.0f;
		}
	}

	if (!leftAssoc)
		leftAssoc = AddRiderAnim(this, bike->GetAnimGroupId(), ANIM_BIKE_LEFT);
	if (!rightAssoc)
		rightAssoc = AddRiderAnim(this, bike->GetAnimGroupId(), ANIM_BIKE_RIGHT);
	if (bike->GetRideAnimData()->m_fPedLeanAmountLR >= 0.0f) {
		rightAssoc->blendAmount = leftRightLeanAmount;
		rightAssoc->SetCurrentTime(GetAnimLength(rightAssoc) * bike->GetRideAnimData()->m_fPedLeanAmountLR);
		rightAssoc->flags &= ~ASSOC_RUNNING;
		leftAssoc->blendAmount = 0.0f;
	} else {
		leftAssoc->blendAmount = leftRightLeanAmount;
		leftAssoc->SetCurrentTime(GetAnimLength(leftAssoc) * -bike->GetRideAnimData()->m_fPedLeanAmountLR);
		leftAssoc->flags &= ~ASSOC_RUNNING;
		rightAssoc->blendAmount = 0.0f;
	}
	if (velocityFwdDotProd > 0.3f) {
		RslTAnimInterpFrame *headFrame = m_pFrames[PED_HEAD]->hanimFrame;
		RslV3 Xaxis = { 1.0f, 0.0f, 0.0f };
		RslV3 Yaxis = { 0.0f, 1.0f, 0.0f };
		RslQuatRotate(&headFrame->q, &Xaxis,
			CGeneral::GetRandomNumberInRange(velocityFwdDotProd * -6.0f, velocityFwdDotProd * 6.0f),
			rslCOMBINEPOSTCONCAT);
		RslQuatRotate(&headFrame->q, &Yaxis,
			CGeneral::GetRandomNumberInRange(velocityFwdDotProd * -6.0f, velocityFwdDotProd * 6.0f),
			rslCOMBINEPOSTCONCAT);
		bDontAcceptIKLookAts = true;
	}
}

// new in VCS: like DriveBike, with the lean values that CBoat has itself
void
CPed::DriveJetSki()
{
	CBoat *boat = (CBoat *)m_pMyVehicle;
	float blendDelta = 1.0f;
	float targetUDLean = 0.0f;
	CAnimBlendAssociation *leftAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_LEFT);
	CAnimBlendAssociation *rightAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_RIGHT);
	CAnimBlendAssociation *stillAssoc = GetRiderAnim(this, boat->GetReadyAnim());
	CAnimBlendAssociation *fwdAssoc, *backAssoc;
	if (IsPlayer()) {
		fwdAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_LEANF);
		backAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_LEANB);
	}
	CAnimBlendAssociation *walkbackAssoc = GetRiderAnim(this, boat->GetWalkBackAnim());
	CAnimBlendAssociation *drivebyAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_DRIVEBY_LHS);
	if (!drivebyAssoc)
		drivebyAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_DRIVEBY_RHS);
	if (!drivebyAssoc)
		drivebyAssoc = GetAnimAssociation(GetClump(), ANIM_BIKE_DRIVEBY_FORWARD);
	float velocityFwdDotProd = DotProduct(boat->GetMoveSpeed(), boat->GetForward());

	if (m_vecTurnSpeed.MagnitudeSqr() > 0.09f) {
		boat->KnockOffRider(WEAPONTYPE_FALL, 2, this, false);
		if (boat->GetPassenger(0))
			boat->KnockOffRider(WEAPONTYPE_FALL, 2, boat->GetPassenger(0), false);
		return;
	}
	if (!drivebyAssoc && Abs(velocityFwdDotProd) < 0.02f) {
		if (!stillAssoc || stillAssoc->blendAmount < 1.0f && stillAssoc->blendDelta <= 0.0f)
			stillAssoc = BlendRiderAnim(this, boat->GetAnimGroupId(), boat->GetReadyAnim(), 2.0f);
	} else if (velocityFwdDotProd < 0.0f) {
		if (velocityFwdDotProd < boat->pHandling->Transmission.fMaxReverseVelocity * 3.5f && boat->GetUp().z < -0.5f) {
			boat->KnockOffRider(WEAPONTYPE_FALL, 2, this, false);
			if (boat->GetPassenger(0))
				boat->KnockOffRider(WEAPONTYPE_FALL, 2, boat->GetPassenger(0), false);
			return;
		}
		if (boat->m_fGasPedal < 0.0f && velocityFwdDotProd > boat->pHandling->Transmission.fMaxReverseVelocity * 1.5f) {
			if (!walkbackAssoc || walkbackAssoc->blendAmount < 1.0f && walkbackAssoc->blendDelta <= 0.0f)
				walkbackAssoc = BlendRiderAnim(this, boat->GetAnimGroupId(), boat->GetWalkBackAnim(), 4.0f);
		} else {
			if (IsPlayer() && velocityFwdDotProd < boat->pHandling->Transmission.fMaxReverseVelocity * 1.5f)
				targetUDLean = -1.0f;
			if (stillAssoc && stillAssoc->blendDelta >= 0.0f)
				stillAssoc->blendDelta = -4.0f;
			if (walkbackAssoc && walkbackAssoc->blendDelta >= 0.0f)
				walkbackAssoc->blendDelta = -4.0f;
		}
	} else {
		if (stillAssoc && stillAssoc->blendDelta >= 0.0f)
			stillAssoc->blendDelta = -4.0f;
		if (walkbackAssoc && walkbackAssoc->blendDelta >= 0.0f)
			walkbackAssoc->blendDelta = -4.0f;
	}

	if (stillAssoc)
		blendDelta -=
			Min(1.0f, stillAssoc->blendAmount + stillAssoc->blendDelta * CTimer::GetTimeStepNonClippedInSeconds());
	if (drivebyAssoc)
		blendDelta -= Min(blendDelta,
			drivebyAssoc->blendAmount + drivebyAssoc->blendDelta * CTimer::GetTimeStepNonClippedInSeconds());
	if (walkbackAssoc)
		blendDelta -= Min(blendDelta,
			walkbackAssoc->blendAmount + walkbackAssoc->blendDelta * CTimer::GetTimeStepNonClippedInSeconds());

	float targetLRLean, timeBlend;

	// Smooth the lean amount
	targetLRLean = -(boat->m_fLeanLRInput * (35.0f / 38.0f));
	if (targetUDLean == -1.0f)
		targetLRLean = 0.0f;
	if (targetLRLean > 1.0f)
		targetLRLean = 1.0f;
	else if (targetLRLean < -1.0f)
		targetLRLean = -1.0f;
	timeBlend = Pow(0.86f, CTimer::GetTimeStep());
	boat->m_fRiderLeanLR = targetLRLean * (1.0f - timeBlend) + boat->m_fRiderLeanLR * timeBlend;

	if (!IsPlayer()) {
		targetUDLean = 0.0f;
	} else if (targetUDLean > -1.0f) {
		targetUDLean = boat->m_fLeanUDInput;
		if (boat->m_fBrakePedal > 0.5f && velocityFwdDotProd > 0.01f)
			targetUDLean = Max(targetUDLean, 0.1f);
		else if (boat->m_fGasPedal > 0.5f && targetUDLean <= 0.0f &&
			velocityFwdDotProd < boat->pHandling->Transmission.fMaxCruiseVelocity * 0.3f)
			targetUDLean = Min(targetUDLean, 0.1f);

		float targetLRLeanABS = Abs(targetLRLean);
		if (targetLRLeanABS > 0.3f)
			targetUDLean *= Max(0.0f, 1.0f - (targetLRLeanABS - 0.3f) * (50.0f / 13.0f));
	}

	if (IsPlayer()) {
		float timeBlend = Pow(0.89f, CTimer::GetTimeStep());
		boat->m_fRiderLeanUD = targetUDLean * (1.0f - timeBlend) + boat->m_fRiderLeanUD * timeBlend;
	} else {
		boat->m_fRiderLeanUD = 0.0f;
	}

	float leftRightLeanAmount, fwdBackLeanAmount;
	if (Abs(boat->m_fRiderLeanLR) > 0.56f || !IsPlayer()) {
		fwdBackLeanAmount = 0.0f;
		leftRightLeanAmount = 1.0f;
	} else if (Abs(boat->m_fRiderLeanUD) > 0.56f) {
		fwdBackLeanAmount = 1.0f;
		leftRightLeanAmount = 0.0f;
	} else {
		leftRightLeanAmount = boat->m_fRiderLeanLR;
		fwdBackLeanAmount = boat->m_fRiderLeanUD;
		float smoothLeanMag = Sqrt(fwdBackLeanAmount * fwdBackLeanAmount + leftRightLeanAmount * leftRightLeanAmount);
		if (smoothLeanMag > 0.01f) {
			fwdBackLeanAmount = Abs(fwdBackLeanAmount / smoothLeanMag);
			leftRightLeanAmount = Abs(leftRightLeanAmount / smoothLeanMag);
		} else {
			leftRightLeanAmount = Abs(leftRightLeanAmount);
			fwdBackLeanAmount = Abs(fwdBackLeanAmount);
		}
	}
	fwdBackLeanAmount *= blendDelta;
	leftRightLeanAmount *= blendDelta;
	if (drivebyAssoc) {
		leftRightLeanAmount = 0.0f;
		fwdBackLeanAmount = 0.0f;
	}

	if (IsPlayer()) {
		if (!fwdAssoc)
			fwdAssoc = AddRiderAnim(this, boat->GetAnimGroupId(), ANIM_BIKE_LEANF);
		if (!backAssoc)
			backAssoc = AddRiderAnim(this, boat->GetAnimGroupId(), ANIM_BIKE_LEANB);

		if (boat->m_fRiderLeanUD >= 0.0f) {
			fwdAssoc->blendAmount = fwdBackLeanAmount;
			fwdAssoc->SetCurrentTime(fwdAssoc->hierarchy->totalLength * boat->m_fRiderLeanUD);
			fwdAssoc->flags &= ~ASSOC_RUNNING;
			backAssoc->blendAmount = 0.0f;
		} else {
			backAssoc->blendAmount = fwdBackLeanAmount;
			backAssoc->SetCurrentTime(backAssoc->hierarchy->totalLength * -boat->m_fRiderLeanUD);
			backAssoc->flags &= ~ASSOC_RUNNING;
			fwdAssoc->blendAmount = 0.0f;
		}
	}

	if (!leftAssoc)
		leftAssoc = AddRiderAnim(this, boat->GetAnimGroupId(), ANIM_BIKE_LEFT);
	if (!rightAssoc)
		rightAssoc = AddRiderAnim(this, boat->GetAnimGroupId(), ANIM_BIKE_RIGHT);
	if (boat->m_fRiderLeanLR >= 0.0f) {
		rightAssoc->blendAmount = leftRightLeanAmount;
		rightAssoc->SetCurrentTime(rightAssoc->hierarchy->totalLength * boat->m_fRiderLeanLR);
		rightAssoc->flags &= ~ASSOC_RUNNING;
		leftAssoc->blendAmount = 0.0f;
	} else {
		leftAssoc->blendAmount = leftRightLeanAmount;
		leftAssoc->SetCurrentTime(leftAssoc->hierarchy->totalLength * -boat->m_fRiderLeanLR);
		leftAssoc->flags &= ~ASSOC_RUNNING;
		rightAssoc->blendAmount = 0.0f;
	}
	if (velocityFwdDotProd > 0.3f) {
		RslTAnimInterpFrame *headFrame = m_pFrames[PED_HEAD]->hanimFrame;
		RslV3 Xaxis = { 1.0f, 0.0f, 0.0f };
		RslV3 Yaxis = { 0.0f, 1.0f, 0.0f };
		RslQuatRotate(&headFrame->q, &Xaxis,
			CGeneral::GetRandomNumberInRange(velocityFwdDotProd * -6.0f, velocityFwdDotProd * 6.0f),
			rslCOMBINEPOSTCONCAT);
		RslQuatRotate(&headFrame->q, &Yaxis,
			CGeneral::GetRandomNumberInRange(velocityFwdDotProd * -6.0f, velocityFwdDotProd * 6.0f),
			rslCOMBINEPOSTCONCAT);
		bDontAcceptIKLookAts = true;
	}
}

enum { MODELFLAG_SIT_IN_BOAT = 0x400 }; // name ours; HANDLING_SIT_IN_BOAT of LCS is in the second word of the flags
// new in VCS: the last branch of DriveVehicle in LCS
void
CPed::DriveCar()
{
	float steerAngle = m_pMyVehicle->m_fSteerAngle;
	CAnimBlendAssociation *lDriveAssoc;
	CAnimBlendAssociation *rDriveAssoc;
	CAnimBlendAssociation *lbAssoc;
	CAnimBlendAssociation *sitAssoc;
	if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT &&
		!(m_pMyVehicle->pHandling->ModelFlags & MODELFLAG_SIT_IN_BOAT)) {
		sitAssoc = GetAnimAssociation(GetClump(), ANIM_STD_BOAT_DRIVE);
		if (!sitAssoc || sitAssoc->blendAmount < 1.0f)
			return;

		lDriveAssoc = GetAnimAssociation(GetClump(), ANIM_STD_BOAT_DRIVE_LEFT);
		rDriveAssoc = GetAnimAssociation(GetClump(), ANIM_STD_BOAT_DRIVE_RIGHT);
		lbAssoc = GetAnimAssociation(GetClump(), ANIM_STD_BOAT_LOOKBEHIND);
	} else if (m_pMyVehicle->bLowVehicle) {
		sitAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CAR_SIT_LO);
		if (!sitAssoc || sitAssoc->blendAmount < 1.0f)
			return;

		lDriveAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CAR_DRIVE_LEFT_LO);
		rDriveAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CAR_DRIVE_RIGHT_LO);
		lbAssoc = NULL;
	} else {
		sitAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CAR_SIT);
		if (!sitAssoc || sitAssoc->blendAmount < 1.0f)
			return;

		lDriveAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CAR_DRIVE_LEFT);
		rDriveAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CAR_DRIVE_RIGHT);
		lbAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CAR_LOOKBEHIND);
	}

	if (lbAssoc && TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON &&
		TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking == LOOKING_LEFT) {
		lbAssoc->blendDelta = -1000.0f;
	}

	CAnimBlendAssociation *driveByAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CAR_DRIVEBY_LEFT);
	if (!driveByAssoc)
		driveByAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT);
	if (!driveByAssoc)
		driveByAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT_LO);
	if (!driveByAssoc)
		driveByAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT_LO); // twice the same in the original

	if (!m_pMyVehicle->bLowVehicle && m_pMyVehicle->m_fGasPedal < 0.0f && !driveByAssoc) {
		if ((TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_1STPERSON ||
				TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking != LOOKING_LEFT) &&
			(!lbAssoc || lbAssoc->blendAmount < 1.0f && lbAssoc->blendDelta <= 0.0f)) {
			if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT &&
				!(m_pMyVehicle->pHandling->ModelFlags & MODELFLAG_SIT_IN_BOAT))
				BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_LOOKBEHIND, 4.0f);
			else
				BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_LOOKBEHIND, 4.0f);
		}
	} else {
		if (steerAngle == 0.0f || driveByAssoc) {
			if (lDriveAssoc)
				lDriveAssoc->blendAmount = 0.0f;
			if (rDriveAssoc)
				rDriveAssoc->blendAmount = 0.0f;
		} else if (steerAngle > 0.0f) {
			float amount = steerAngle * (100.0f / 61.0f);
			if (amount < 0.0f)
				amount = 0.0f;
			if (amount > 1.0f)
				amount = 1.0f;
			if (rDriveAssoc)
				rDriveAssoc->blendAmount = 0.0f;
			if (!lDriveAssoc) {
				if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT &&
					!(m_pMyVehicle->pHandling->ModelFlags & MODELFLAG_SIT_IN_BOAT))
					AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE_LEFT);
				else if (m_pMyVehicle->bLowVehicle)
					AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_LEFT_LO);
				else
					AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_LEFT);
			} else
				lDriveAssoc->blendAmount = amount;
		} else {
			float amount = steerAngle * (-100.0f / 61.0f);
			if (amount < 0.0f)
				amount = 0.0f;
			if (amount > 1.0f)
				amount = 1.0f;
			if (lDriveAssoc)
				lDriveAssoc->blendAmount = 0.0f;
			if (!rDriveAssoc) {
				if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT &&
					!(m_pMyVehicle->pHandling->ModelFlags & MODELFLAG_SIT_IN_BOAT))
					AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE_RIGHT);
				else if (m_pMyVehicle->bLowVehicle)
					AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_RIGHT_LO);
				else
					AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_RIGHT);
			} else
				rDriveAssoc->blendAmount = amount;
		}

		if (lbAssoc)
			lbAssoc->blendDelta = -4.0f;
	}
}

void
CPed::DriveVehicle()
{
	if (bOffscreen != 0)
		return;
	if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)
		DriveBike();
	else if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_JETSKI)
		DriveJetSki();
	else if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_QUAD)
		((CQuadVirtuals *)m_pMyVehicle)->ProcessRider(this, 0);
	else if (m_pMyVehicle->pDriver->IsPlayer())
		DriveCar();
}

void
CPed::RemoveWeaponAnims(int unused, float animDelta)
{
	CAnimBlendAssociation *weaponAssoc = GetAnimAssociation(GetClump(), ANIM_WEAPON_FIRE);
	if (weaponAssoc) {
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		weaponAssoc->blendDelta = animDelta;
	}
	weaponAssoc = GetAnimAssociation(GetClump(), ANIM_WEAPON_CROUCHFIRE);
	if (weaponAssoc) {
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		weaponAssoc->blendDelta = animDelta;
	}
	weaponAssoc = GetAnimAssociation(GetClump(), ANIM_WEAPON_FIRE_3RD);
	if (weaponAssoc) {
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		weaponAssoc->blendDelta = animDelta;
	}
	weaponAssoc = GetAnimAssociation(GetClump(), ANIM_WEAPON_RELOAD);
	if (weaponAssoc) {
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		weaponAssoc->blendDelta = animDelta;
	}
	weaponAssoc = GetAnimAssociation(GetClump(), ANIM_WEAPON_CROUCHRELOAD);
	if (weaponAssoc) {
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		if (weaponAssoc->flags & ASSOC_PARTIAL)
			weaponAssoc->blendDelta = animDelta;
		else
			BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, -animDelta);
	}
}

bool
CPed::CanStrikeLockonTarget() const
{
	if (m_pPointGunAt) {
		CVector dist = m_pPointGunAt->GetPosition() - GetPosition();
		CVector forward = ((CPed *)this)->GetForward();
		if (dist.Magnitude() <= 1.6f && DotProduct(dist, forward) >= 0.0f)
			return true;
	}
	return false;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
extern const uint16 aHitSounds[17][10] = {
	{ 37, 46, 41, 41, 46, 46, 40, 41, 43, 40 },
	{ 46, 46, 46, 46, 37, 47, 37, 38, 43, 38 },
	{ 46, 46, 46, 46, 46, 46, 40, 41, 43, 46 },
	{ 46, 46, 46, 46, 37, 47, 37, 38, 43, 38 },
	{ 46, 46, 46, 46, 46, 46, 40, 41, 43, 46 },
	{ 46, 46, 46, 46, 46, 46, 40, 41, 43, 40 },
	{ 46, 46, 46, 46, 46, 46, 40, 41, 43, 40 },
	{ 46, 46, 37, 46, 37, 47, 40, 47, 43, 37 },
	{ 46, 46, 46, 46, 46, 46, 43, 44, 43, 43 },
	{ 37, 46, 46, 46, 38, 47, 40, 38, 43, 46 },
	{ 46, 37, 46, 37, 39, 46, 40, 39, 43, 37 },
	{ 46, 37, 46, 46, 38, 47, 40, 38, 43, 46 },
	{ 37, 37, 46, 46, 38, 47, 48, 38, 43, 37 },
	{ 46, 46, 46, 46, 37, 46, 40, 38, 43, 46 },
	{ 46, 46, 46, 37, 39, 46, 40, 39, 43, 46 },
	{ 37, 46, 46, 46, 37, 46, 40, 37, 43, 46 },
	{ 43, 43, 43, 43, 43, 43, 43, 43, 43, 43 },
}; // 0x3B3E80
// 0x410110, by a constructor
extern const CVector aFightStrikeOffset[5] = { CVector(0.0f, 0.0f, 0.0f), CVector(0.0f, 0.7f, -1.0f),
	CVector(0.0f, 0.7f, 0.0f), CVector(0.0f, 0.7f, 0.2f), CVector(0.0f, 0.7f, 0.5f) };

// Data that other files use (values and addresses from the original program)
sFightMoves *gpFightMoves = nil; // 0x481960, set by LoadResourceImage
extern const float gfHoldDistance;
const float gfHoldDistance = 0.5f; // 0x4AC864; not in PedFightMoves.cpp, whose code loads it from memory
