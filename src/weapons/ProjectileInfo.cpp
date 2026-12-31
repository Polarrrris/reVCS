// CProjectileInfo (0x1519F8-0x153068)
#include "formats.h"
#include "notext.h"
#include "types.h"
#include "ped.h"
#include "vehicle.h"
#include "projectileinfo.h"
#include "projectile.h"
#include "weapon.h"
#include "explosion.h"
#include "particle.h"
#include "world.h"
#include "pools.h"
#include "general.h"
#include "timer.h"
#include "camera.h"
#include "modelindices.h"
#include "heli.h"
#include "plane.h"

#define ARRAY_SIZE(array) (int32)(sizeof(array) / sizeof(array[0]))

CProjectileInfo gaProjectileInfo[NUM_PROJECTILES];
CProjectile *CProjectileInfo::ms_apProjectile[NUM_PROJECTILES];

void
CProjectileInfo::Initialise()
{
	for (int i = 0; i < ARRAY_SIZE(gaProjectileInfo); i++) {
		ms_apProjectile[i] = nil;
		gaProjectileInfo[i].m_eWeaponType = WEAPONTYPE_GRENADE;
		gaProjectileInfo[i].m_pSource = nil;
		gaProjectileInfo[i].m_nExplosionTime = 0;
		gaProjectileInfo[i].m_bInUse = false;
	}
}

void
CProjectileInfo::Shutdown() // only its strings are left in the original
{
}

CProjectileInfo *
CProjectileInfo::GetProjectileInfo(int32 id)
{
	return &gaProjectileInfo[id];
}

// name ours: the original has an empty statement macro between the value and its use, so probably network code
// that is left out in this version
static inline int32
GetLocalPlayerId()
{
	int32 id = -1;
	//! GUESS: an empty macro, inferred from the order of the instructions
	do {
	} while (0);
	return id;
}

int8
CProjectileInfo::AddProjectile(CEntity *entity, eWeaponType weapon, CVector pos, float speed, bool unk)
{
	uint32 time = 0;
	uint8 SpecialCollisionResponseCase = COLLRESPONSE_NONE;
	bool gravity = true;
	CMatrix matrix;
	float elasticity = 0.75f;
	CPed *ped = (CPed *)entity;
	float scale;
	float angle = 0.0f;
	float offY = 0.0f, offZ = 0.0f; // names ours; the rocket without a thrower reads them
	CVector velocity;

	switch (weapon) {
	case WEAPONTYPE_TEARGAS: {
		time = CTimer::GetTimeInMilliseconds() + 20000;
		offY = 0.0f;
		offZ = 0.0f;
		if (speed == 0.0f)
			scale = 0.0f;
		else
			scale = speed * 0.22f + 0.15f;
		if (entity) {
			if (entity->GetType() == ENTITY_TYPE_PED)
				angle = entity->GetHeading();
			else if (entity->GetType() == ENTITY_TYPE_7)
				angle = entity->GetHeading();
		} else
			angle = 0.0f;
		matrix.SetTranslate(0.0f, offY, offZ);
		matrix.RotateZ(angle);
		matrix.Translate(pos);
		SpecialCollisionResponseCase = COLLRESPONSE_UNKNOWN5;
		velocity = CVector(scale * -Sin(angle), scale * Cos(angle), (speed * 0.4f + 0.4f) * scale);
		elasticity = 0.5f;
		break;
	}
	case WEAPONTYPE_GRENADE:
	case WEAPONTYPE_DETONATOR_GRENADE: {
		time = CTimer::GetTimeInMilliseconds() + 2100;
		offY = 0.0f;
		offZ = 0.0f;
		if (speed == 0.0f)
			scale = 0.0f;
		else
			scale = speed * 0.22f + 0.15f;
		if (entity) {
			if (entity->GetType() == ENTITY_TYPE_PED)
				angle = entity->GetHeading();
			else if (entity->GetType() == ENTITY_TYPE_7)
				angle = entity->GetHeading();
		} else
			angle = 0.0f;
		matrix.SetTranslate(0.0f, offY, offZ);
		matrix.RotateZ(angle);
		matrix.Translate(pos);
		velocity = CVector(scale * -Sin(angle), scale * Cos(angle), (speed * 0.4f + 0.4f) * scale);
		if (entity && entity->IsPed())
			velocity += ((CPhysical *)entity)->GetMoveSpeed();
		elasticity = 0.5f;
		SpecialCollisionResponseCase = COLLRESPONSE_UNKNOWN5;
		break;
	}
	case WEAPONTYPE_LANDMINE: // car mine
	case WEAPONTYPE_NAVALMINE: { // nautical mine
		time = 0; // explodes on contact only
		offY = 0.0f;
		offZ = 0.0f;
		if (entity) {
			if (entity->GetType() == ENTITY_TYPE_PED)
				angle = entity->GetHeading();
			else if (entity->GetType() == ENTITY_TYPE_7)
				angle = entity->GetHeading();
			else if (entity->IsVehicle())
				angle = entity->GetHeading();
		} else
			angle = 0.0f;
		matrix.SetTranslate(0.0f, offY, offZ);
		matrix.RotateZ(angle);
		matrix.Translate(pos);
		if (weapon == WEAPONTYPE_NAVALMINE)
			velocity = CVector(speed * Sin(angle), speed * -Cos(angle), speed); // behind the boat
		else
			velocity = CVector(speed * -Sin(angle), speed * Cos(angle), (speed * 0.4f + 0.4f) * speed);
		SpecialCollisionResponseCase = COLLRESPONSE_UNKNOWN5;
		elasticity = 0.0f;
		break;
	}
	case WEAPONTYPE_MOLOTOV: {
		time = CTimer::GetTimeInMilliseconds() + 2000;
		offY = 0.0f;
		offZ = 0.0f;
		scale = speed * 0.22f + 0.15f;
		scale = Max(0.23f, scale);
		if (entity)
			angle = entity->GetHeading();
		else
			angle = 0.0f;
		matrix.SetTranslate(0.0f, offY, offZ);
		matrix.RotateZ(angle);
		matrix.Translate(pos);
		velocity = CVector(scale * -Sin(angle), scale * Cos(angle), (speed * 0.2f + 0.4f) * scale);
		if (entity && entity->IsPed())
			velocity += ((CPhysical *)entity)->GetMoveSpeed();
		break;
	}
	case WEAPONTYPE_ROCKET: {
		scale = 0.35f;
		time = CTimer::GetTimeInMilliseconds() + 2000;
		if (entity) {
			if (entity->GetModelIndex() == MI_HUNTER) {
				matrix = entity->GetMatrix();
				scale += MaxF(DotProduct(((CPhysical *)entity)->GetMoveSpeed(), entity->GetForward()), 0.0f);
				scale += MaxF(DotProduct(((CPhysical *)entity)->GetMoveSpeed(), entity->GetUp()), 0.0f);
				matrix.px = pos.x;
				matrix.py = pos.y;
				matrix.pz = pos.z;
			} else if (entity->GetType() == ENTITY_TYPE_PED && ped->IsPlayer()) {
				uint8 cam = TheCamera.ActiveCam;
				matrix.fx = TheCamera.Cams[cam].Front.x;
				matrix.ux = TheCamera.Cams[cam].Up.x;
				matrix.fy = TheCamera.Cams[cam].Front.y;
				matrix.uy = TheCamera.Cams[cam].Up.y;
				matrix.fz = TheCamera.Cams[cam].Front.z;
				matrix.uz = TheCamera.Cams[cam].Up.z;
				CVector right = CrossProduct(TheCamera.Cams[cam].Up, TheCamera.Cams[cam].Front);
				matrix.rx = right.x;
				matrix.ry = right.y;
				matrix.rz = right.z;
				matrix.px = pos.x;
				matrix.py = pos.y;
				matrix.pz = pos.z;
			} else if (entity->GetType() == ENTITY_TYPE_PED && ped->GetSeekTarget() != nil) {
				offY = 1.0f;
				offZ = 1.0f;
				CVector target = ped->GetSeekTarget()->GetPosition();
				float ry = CGeneral::GetRadianAngleBetweenPoints(1.0f, target.z, 1.0f, pos.z);
				scale = speed * scale + 0.15f;
				angle = ped->GetHeading();
				matrix.SetTranslate(0.0f, offY, offZ);
				matrix.Rotate(0.0f, ry, angle);
				matrix.Translate(pos);
			} else
				matrix = entity->GetMatrix();
		} else {
			angle = 0.0f;
			matrix.SetTranslate(0.0f, offY, offZ);
			matrix.RotateZ(angle);
			matrix.Translate(pos);
		}
		velocity = Multiply3x3(matrix, CVector(0.0f, scale, 0.0f));
		matrix.GetForward() = -matrix.GetForward();
		gravity = false;
		break;
	}
	default: Error("Undefined projectile type, AddProjectile, ProjectileInfo.cpp"); break;
	}

	return CreateProjectile(weapon, entity, matrix, velocity, gravity, time, elasticity, SpecialCollisionResponseCase,
		unk, false, GetLocalPlayerId());
}

// New in VCS: from one position to another, for the scripts (rockets only)
int8
CProjectileInfo::AddProjectile(CEntity *source, eWeaponType weapon, CVector from, CVector to, float speed, bool unk)
{
	CMatrix matrix;
	uint32 time = 0;
	bool gravity = true;
	float scale = 0.0f;
	CVector velocity;

	matrix.GetForward() = to - from;
	matrix.GetForward().Normalise();
	matrix.GetRight() = CrossProduct(matrix.GetForward(), CVector(0.0f, 0.0f, 1.0f));
	matrix.GetUp() = CrossProduct(matrix.GetRight(), matrix.GetForward());
	matrix.GetPosition() = from;

	switch (weapon) {
	case WEAPONTYPE_ROCKET:
		scale = 0.35f;
		time = CTimer::GetTimeInMilliseconds() + 2000;
		if (source) {
			if (source->GetModelIndex() == MI_HUNTER) {
				scale += MaxF(DotProduct(((CPhysical *)source)->GetMoveSpeed(), source->GetForward()), 0.0f);
				scale += MaxF(DotProduct(((CPhysical *)source)->GetMoveSpeed(), source->GetUp()), 0.0f);
			} else if (source->GetType() == ENTITY_TYPE_PED)
				scale = speed * scale + 0.15f;
		}
		velocity = Multiply3x3(matrix, CVector(0.0f, scale, 0.0f));
		matrix.GetForward() = -matrix.GetForward();
		gravity = false;
		break;
	default: Error("Undefined projectile type, AddProjectile, ProjectileInfo.cpp"); break;
	}

	return CreateProjectile(weapon, source, matrix, velocity, gravity, time, 0.75f, COLLRESPONSE_NONE, unk, false, -1);
}

int8
CProjectileInfo::CreateProjectile(eWeaponType weapon, CEntity *source, CMatrix &matrix, CVector &velocity, bool gravity,
	uint32 time, float elasticity, uint8 SpecialCollisionResponseCase, bool unk, bool unk2, int32 playerId)
{
	int i = 0;
	while (gaProjectileInfo[i].m_bInUse && i < ARRAY_SIZE(gaProjectileInfo))
		i++;
	if (i == ARRAY_SIZE(gaProjectileInfo))
		return 0;

	switch (weapon) {
	case WEAPONTYPE_TEARGAS: ms_apProjectile[i] = new CProjectile(MI_TEARGAS); break;
	case WEAPONTYPE_GRENADE:
	case WEAPONTYPE_DETONATOR_GRENADE:
		ms_apProjectile[i] = new CProjectile(MI_GRENADE, false);
		ms_apProjectile[i]->m_fTurnMass = 10000.0f;
		break;
	case WEAPONTYPE_LANDMINE: // car mine
		ms_apProjectile[i] = new CProjectile(gpModelIndices->MI_CARMINE, false);
		ms_apProjectile[i]->m_fTurnMass = 10000.0f;
		ms_apProjectile[i]->SetUseCollisionRecords(true);
		ms_apProjectile[i]->SetExplosionProof(false);
		ms_apProjectile[i]->SetIsProjectile(true);
		break;
	case WEAPONTYPE_NAVALMINE: // nautical mine
		ms_apProjectile[i] = new CProjectile(gpModelIndices->MI_NAUTICALMINE, false);
		ms_apProjectile[i]->m_fBuoyancy = ms_apProjectile[i]->m_fMass * 0.016f;
		ms_apProjectile[i]->m_fTurnMass = 10000.0f;
		ms_apProjectile[i]->SetUseCollisionRecords(true);
		ms_apProjectile[i]->SetExplosionProof(false);
		ms_apProjectile[i]->SetIsProjectile(true);
		break;
	case WEAPONTYPE_MOLOTOV: ms_apProjectile[i] = new CProjectile(MI_MOLOTOV); break;
	case WEAPONTYPE_ROCKET: ms_apProjectile[i] = new CProjectile(MI_MISSILE, unk2); break;
	default: break;
	}

	if (ms_apProjectile[i] == nil)
		return -1;

	gaProjectileInfo[i].m_eWeaponType = weapon;
	gaProjectileInfo[i].m_pSource = source;
	if (source)
		source->RegisterReference(&gaProjectileInfo[i].m_pSource);
	ms_apProjectile[i]->GetMatrix() = matrix;
	ms_apProjectile[i]->SetMoveSpeed(velocity);
	ms_apProjectile[i]->bAffectedByGravity = gravity;
	gaProjectileInfo[i].m_nExplosionTime = time;
	ms_apProjectile[i]->m_fElasticity = elasticity;
	ms_apProjectile[i]->m_nSpecialCollisionResponseCases = SpecialCollisionResponseCase;
	gaProjectileInfo[i].m_bInUse = true;
	gaProjectileInfo[i].m_bQuadDamage = unk;
	gaProjectileInfo[i].m_nPlayerId = playerId;
	ms_apProjectile[i]->SetHasBeenDamaged(false);
	CWorld::Add(ms_apProjectile[i]);

	gaProjectileInfo[i].m_vecPos = ms_apProjectile[i]->GetPosition();
	if (source && source->IsPed() && ((CPed *)source)->m_pCollidingEntity == nil)
		((CPed *)source)->m_pCollidingEntity = ms_apProjectile[i];
	return i;
}

void
CProjectileInfo::RemoveDetonatorProjectiles(int32 playerId)
{
	for (int i = 0; i < ARRAY_SIZE(ms_apProjectile); i++) {
		if (gaProjectileInfo[i].m_bInUse) {
			CProjectile *projectile = ms_apProjectile[i];
			if (gaProjectileInfo[i].m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE &&
				(playerId == -1 || gaProjectileInfo[i].m_nPlayerId == playerId))
				RemoveProjectile(&gaProjectileInfo[i], projectile, true);
		}
	}
}

void
CProjectileInfo::RemoveProjectile(int32 id, bool explode) // new in VCS
{
	RemoveProjectile(&gaProjectileInfo[id], ms_apProjectile[id], explode);
	ms_apProjectile[id] = nil;
}

void
CProjectileInfo::RemoveProjectile(CProjectileInfo *info, CProjectile *projectile, bool explode)
{
	if (projectile && info && info->m_bInUse) {
		info->m_bInUse = false;
		if (explode && !projectile->bHasBeenDamaged) {
			projectile->SetHasBeenDamaged(true);
			switch (info->m_eWeaponType) {
			case WEAPONTYPE_GRENADE:
			case WEAPONTYPE_DETONATOR_GRENADE:
				CExplosion::AddExplosion(nil, info->m_pSource, EXPLOSION_GRENADE, projectile->GetPosition(), 0, 1,
					false, info->m_bQuadDamage);
				break;
			case WEAPONTYPE_MOLOTOV:
				CExplosion::AddExplosion(
					nil, info->m_pSource, EXPLOSION_MOLOTOV, projectile->GetPosition(), 0, 1, false, false);
				break;
			case WEAPONTYPE_ROCKET:
				if (info->m_pSource && info->m_pSource->GetType() == ENTITY_TYPE_VEHICLE) {
					if (!projectile->m_bNoExplosion)
						CExplosion::AddExplosion(nil, ((CVehicle *)info->m_pSource)->pDriver, EXPLOSION_ROCKET,
							projectile->GetPosition(), 0, 1, true, false);
				} else if (!projectile->m_bNoExplosion)
					CExplosion::AddExplosion(
						nil, info->m_pSource, EXPLOSION_ROCKET, projectile->GetPosition(), 0, 1, true, false);
				break;
			case WEAPONTYPE_LANDMINE: // car mine
			case WEAPONTYPE_NAVALMINE: // nautical mine
				CExplosion::AddExplosion(
					nil, info->m_pSource, EXPLOSION_MINE, projectile->GetPosition(), 0, 1, false, info->m_bQuadDamage);
				break;
			}
		}
		CWorld::Remove(projectile);
		delete projectile;
	}
}

void
CProjectileInfo::RemoveNotAdd(CEntity *entity, eWeaponType weaponType, CVector pos)
{
	if (weaponType == WEAPONTYPE_GRENADE)
		CExplosion::AddExplosion(nil, entity, EXPLOSION_GRENADE, pos, 0, 1, false, false);
	else if (weaponType == WEAPONTYPE_MOLOTOV)
		CExplosion::AddExplosion(nil, entity, EXPLOSION_MOLOTOV, pos, 0, 1, false, false);
	else if (weaponType == WEAPONTYPE_ROCKET)
		CExplosion::AddExplosion(nil, entity, EXPLOSION_ROCKET, pos, 0, 1, false, false);
}

void
CProjectileInfo::Update()
{
	const float tearGasOffset = -0.0f;

	for (int i = 0; i < ARRAY_SIZE(gaProjectileInfo); i++) {
		CProjectileInfo *info = &gaProjectileInfo[i];
		CProjectile *projectile = ms_apProjectile[i];
		if (!info->m_bInUse)
			continue;

		if (info->m_pSource && info->m_pSource->GetType() == ENTITY_TYPE_PED &&
			!((CPed *)info->m_pSource)->IsPointerValid())
			info->m_pSource = nil;

		if (projectile) {
			if ((info->m_eWeaponType == WEAPONTYPE_GRENADE || info->m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE ||
					info->m_eWeaponType == WEAPONTYPE_TEARGAS) &&
				projectile->m_fElasticity > 0.1f && Abs(projectile->GetMoveSpeed().x) < 0.05f &&
				Abs(projectile->GetMoveSpeed().y) < 0.05f && Abs(projectile->GetMoveSpeed().z) < 0.05f)
				projectile->m_fElasticity = 0.03f;

			CVector nextPos = projectile->GetPosition() + CTimer::GetTimeStep() * projectile->GetMoveSpeed();
			if (nextPos.x <= -2390.0f || nextPos.x >= 1590.0f || nextPos.y <= -1990.0f || nextPos.y >= 1990.0f) {
				RemoveProjectile(info, projectile, false); // no explosion out there
				continue;
			}
			if (info->m_eWeaponType == WEAPONTYPE_TEARGAS &&
				CTimer::GetTimeInMilliseconds() > info->m_nExplosionTime - 19500) {
				CVector dir; // the size is read from dir.z (0.0) in the original
				dir.x = 0.2f;
				dir.y = tearGasOffset;
				dir.z = 0.0f;
				CParticle::AddParticle(PARTICLE_TEARGAS, projectile->GetPosition(), dir, nil, dir.z, 0, 0, 0, 0);
				dir.x = -0.2f;
				dir.y = tearGasOffset;
				dir.z = 0.0f;
				CParticle::AddParticle(PARTICLE_TEARGAS, projectile->GetPosition(), dir, nil, dir.z, 0, 0, 0, 0);
				dir.x = tearGasOffset;
				dir.y = tearGasOffset;
				dir.z = 0.0f;
				CParticle::AddParticle(PARTICLE_TEARGAS, projectile->GetPosition(), dir, nil, dir.z, 0, 0, 0, 0);
				if (CTimer::GetTimeInMilliseconds() & 0x200)
					CWorld::SetPedsChoking(projectile->GetPosition().x, projectile->GetPosition().y,
						projectile->GetPosition().z, 6.0f, info->m_pSource);
			}

			if (info->m_eWeaponType == WEAPONTYPE_ROCKET)
				CParticle::AddParticlesAlongLine(PARTICLE_ROCKET_SMOKE, info->m_vecPos, projectile->GetPosition(),
					CVector(0.0f, 0.0f, 0.0f), 0.7f, nil, 0.0f, 0, 0, 0, 3000);

			if (CTimer::GetTimeInMilliseconds() > info->m_nExplosionTime && info->m_nExplosionTime != 0) {
				if (info->m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE) {
					if (info->m_pSource && info->m_pSource->IsPed() && ((CPed *)info->m_pSource)->IsPlayer()) {
						CPed *ped = (CPed *)info->m_pSource;
						if (ped->m_weapons[ped->GetWeaponSlot(WEAPONTYPE_DETONATOR)].m_eWeaponType !=
								WEAPONTYPE_DETONATOR ||
							ped->m_weapons[ped->GetWeaponSlot(WEAPONTYPE_DETONATOR)].m_nAmmoTotal == 0)
							info->m_nExplosionTime = 0;
					}
				} else
					RemoveProjectile(info, projectile, true);
			} else if (info->m_eWeaponType == WEAPONTYPE_ROCKET) {
				CVector pos = projectile->GetPosition();
				bool includeDeadPeds = CWorld::bIncludeDeadPeds;
				CWorld::pIgnoreEntity = projectile;
				CWorld::bIncludeDeadPeds = false;
				if (projectile->bHasCollided != 0 ||
					!CWorld::GetIsLineOfSightClear(info->m_vecPos, pos, true, true, true, true, false, false) ||
					CHeli::TestRocketCollision(&pos, &projectile->GetMoveSpeed()) || CPlane::TestRocketCollision(&pos))
					RemoveProjectile(info, projectile, true);
				CWorld::bIncludeDeadPeds = includeDeadPeds;
				CWorld::pIgnoreEntity = nil;
				//! @bug used after RemoveProjectile may have deleted it
				projectile->SetMoveSpeed(CVector(projectile->GetMoveSpeed().x * 1.07f,
					projectile->GetMoveSpeed().y * 1.07f, projectile->GetMoveSpeed().z * 1.07f));
			} else if (info->m_eWeaponType == WEAPONTYPE_MOLOTOV) {
				CVector pos = projectile->GetPosition();
				CWorld::pIgnoreEntity = projectile;
				if (info->m_pSource && (info->m_vecPos - info->m_pSource->GetPosition()).MagnitudeSqr() < 2.0f)
					; // still at the thrower
				else if (projectile->bHasCollided != 0 ||
					!CWorld::GetIsLineOfSightClear(info->m_vecPos, pos, true, true, true, true, false, false))
					RemoveProjectile(info, projectile, true);
				CWorld::pIgnoreEntity = nil;
			} else if (info->m_eWeaponType == WEAPONTYPE_LANDMINE || info->m_eWeaponType == WEAPONTYPE_NAVALMINE) {
				if (projectile->m_nLastWeaponToDamage != -1)
					RemoveProjectile(info, projectile, true);
				else if (info->m_eWeaponType == WEAPONTYPE_LANDMINE &&
						projectile->GetMoveSpeed().MagnitudeSqr() == 0.0f ||
					info->m_eWeaponType == WEAPONTYPE_NAVALMINE && projectile->bIsInWater) {
					if (projectile->m_nCollisionRecords != 0) {
						for (int j = 0; j < projectile->m_nCollisionRecords; j++) {
							CEntity *collided = projectile->m_aCollisionRecords[j];
							if (collided) {
								bool isBuilding = collided->IsBuilding();
								bool isObject = collided->IsObject();
								if (!isBuilding && !isObject)
									RemoveProjectile(info, projectile, true);
							}
						}
					} else {
						CVehiclePool *vehiclePool = CPools::GetVehiclePool();
						int32 j = vehiclePool->GetSize();
						while (j--) {
							CVehicle *vehicle = vehiclePool->GetSlot(j);
							if (vehicle &&
								vehicle->IsSphereTouchingVehicle(projectile->GetPosition().x,
									projectile->GetPosition().y, projectile->GetPosition().z, 1.0f))
								RemoveProjectile(info, projectile, true);
						}
						CPedPool *pedPool = CPools::GetPedPool();
						j = pedPool->GetSize();
						while (j--) {
							CPed *ped = pedPool->GetSlot(j);
							// the same function in the original
							if (ped &&
								((CVehicle *)ped)
									->IsSphereTouchingVehicle(projectile->GetPosition().x, projectile->GetPosition().y,
										projectile->GetPosition().z, 1.0f))
								RemoveProjectile(info, projectile, true);
						}
					}
				}
			}
			info->m_vecPos = projectile->GetPosition();
		} else
			info->m_bInUse = false;
	}
}

void
CProjectileInfo::RemoveAllProjectiles()
{
	for (int i = 0; i < ARRAY_SIZE(ms_apProjectile); i++) {
		CProjectile *projectile = ms_apProjectile[i];
		if (gaProjectileInfo[i].m_bInUse)
			RemoveProjectile(&gaProjectileInfo[i], projectile, false);
	}
}

bool
CProjectileInfo::RemoveIfThisIsAProjectile(CObject *object, bool explode)
{
	for (int i = 0; i < ARRAY_SIZE(ms_apProjectile); i++) {
		if (ms_apProjectile[i] == object) {
			RemoveProjectile(&gaProjectileInfo[i], ms_apProjectile[i], explode);
			ms_apProjectile[i] = nil;
			return true;
		}
	}
	return false;
}
