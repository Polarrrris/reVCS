// Building.cpp
#include "formats.h"
#include "pools.h"
#include "modelinfo.h"
#include "streaming.h"
#include "world.h"
#include "game.h"
#include "chunkclassinfo.h"
#include "effects.h"
#include "weather.h"

CBuilding::CBuilding()
{
	m_type = ENTITY_TYPE_BUILDING;
	SetUsesCollision(true);
}

CBuilding::~CBuilding() {}
void
CBuilding::operator delete(void *p)
{
	CPools::GetBuildingPool()->Delete((CBuilding *)p);
}

void
CBuilding::ReplaceWithNewModel(int32 id)
{
	m_modelIndex = id;
	m_modelIndex2 = id;
	SetUsesCollision(true);
	CWorld::Remove(this, 2);
	CWorld::Add(this);
}

bool
IsBuildingPointerValid(CBuilding *building)
{
	if (building == nil)
		return false;
	if (building->GetIsATreadable()) {
		int32 index = CPools::GetTreadablePool()->GetJustIndex_NoFreeAssert((CTreadable *)building);
		return index >= 0 && index <= CPools::GetTreadablePool()->GetSize();
	} else {
		int32 index = CPools::GetBuildingPool()->GetJustIndex_NoFreeAssert(building);
		return index >= 0 && index <= CPools::GetBuildingPool()->GetSize();
	}
}

// 32e750
void
CEntity::unk_32E750()
{
	int i;
	CBaseModelInfo *mi;
	CVector pos;
	bool lightOn, lightFlickering;

	if (bRenderDamaged == true || bIsVisible == false || uz < 0.96f)
		return;

	mi = CModelInfo::GetModelInfo(GetModelIndex());
	for (i = 0; i < mi->m_num2dEffects; i++) {
		C2dEffect *effect = mi->Get2dEffect(i);

		switch (effect->type) {
		case EFFECT_LIGHT:
			pos = *this * effect->pos;

			lightOn = false;
			lightFlickering = false;
			switch (effect->light.lightType) {
			case LIGHT_ON: lightOn = true; break;
			case LIGHT_ON_NIGHT:
				if (CClock::GetHours() > 18 || CClock::GetHours() < 7)
					lightOn = true;
				break;
			case LIGHT_FLICKER:
				if ((CTimer::GetTimeInMilliseconds() ^ m_randomSeed) & 0x60)
					lightOn = true;
				else
					lightFlickering = true;
				if ((CTimer::GetTimeInMilliseconds() >> 11 ^ m_randomSeed) & 3)
					lightOn = true;
				break;
			case LIGHT_FLICKER_NIGHT:
				if (CClock::GetHours() > 18 || CClock::GetHours() < 7 || CWeather::WetRoads > 0.5f) {
					if ((CTimer::GetTimeInMilliseconds() ^ m_randomSeed) & 0x60)
						lightOn = true;
					else
						lightFlickering = true;
					if ((CTimer::GetTimeInMilliseconds() >> 11 ^ m_randomSeed) & 3)
						lightOn = true;
				}
				break;
			case LIGHT_FLASH1:
				if ((CTimer::GetTimeInMilliseconds() + i * 0x80) & 0x200)
					lightOn = true;
				break;
			case LIGHT_FLASH1_NIGHT:
				if (CClock::GetHours() > 18 || CClock::GetHours() < 7)
					if ((CTimer::GetTimeInMilliseconds() + i * 0x80) & 0x200)
						lightOn = true;
				break;
			case LIGHT_FLASH2:
				if ((CTimer::GetTimeInMilliseconds() + i * 0x100) & 0x400)
					lightOn = true;
				break;
			case LIGHT_FLASH2_NIGHT:
				if (CClock::GetHours() > 18 || CClock::GetHours() < 7)
					if ((CTimer::GetTimeInMilliseconds() + i * 0x100) & 0x400)
						lightOn = true;
				break;
			case LIGHT_FLASH3:
				if ((CTimer::GetTimeInMilliseconds() + i * 0x200) & 0x800)
					lightOn = true;
				break;
			case LIGHT_FLASH3_NIGHT:
				if (CClock::GetHours() > 18 || CClock::GetHours() < 7)
					if ((CTimer::GetTimeInMilliseconds() + i * 0x200) & 0x800)
						lightOn = true;
				break;
			case LIGHT_RANDOM_FLICKER:
				if ((uint8)m_randomSeed <= 16) {
					if ((CTimer::GetTimeInMilliseconds() ^ m_randomSeed * 8) & 0x60)
						lightOn = true;
					else
						lightFlickering = true;
					if ((CTimer::GetTimeInMilliseconds() >> 11 ^ m_randomSeed) & 3)
						lightOn = true;
				} else
					lightOn = true;
				break;
			case LIGHT_RANDOM_FLICKER_NIGHT:
				if (CClock::GetHours() > 18 || CClock::GetHours() < 7) {
					if ((uint8)m_randomSeed <= 16) {
						if ((CTimer::GetTimeInMilliseconds() ^ m_randomSeed * 8) & 0x60)
							lightOn = true;
						else
							lightFlickering = true;
						if ((CTimer::GetTimeInMilliseconds() >> 11 ^ m_randomSeed) & 3)
							lightOn = true;
					} else
						lightOn = true;
				}
				break;
			case LIGHT_BRIDGE_FLASH1: // not used any more
			case LIGHT_BRIDGE_FLASH2: break;
			}

			if (effect->light.flags & LIGHTFLAG_HIDE_OBJECT) {
				if (lightOn)
					bDoNotRender = false;
				else
					bDoNotRender = true;
				return;
			}

			// Corona
			if (lightOn)
				CCoronas::RegisterCorona((uint32)this + i, effect->col.r, effect->col.g, effect->col.b, 255, pos,
					effect->light.size, effect->light.dist, effect->light.corona, effect->light.flareType,
					effect->light.roadReflection, effect->light.flags & LIGHTFLAG_LOSCHECK, CCoronas::STREAK_OFF, 0.0f,
					!!(effect->light.flags & LIGHTFLAG_LONG_DIST));
			else if (lightFlickering)
				CCoronas::RegisterCorona((uint32)this + i, 0, 0, 0, 255, pos, effect->light.size, effect->light.dist,
					effect->light.corona, effect->light.flareType, effect->light.roadReflection,
					effect->light.flags & LIGHTFLAG_LOSCHECK, CCoronas::STREAK_OFF, 0.0f,
					!!(effect->light.flags & LIGHTFLAG_LONG_DIST));

			// Pointlight
			bool alreadyProcessedFog;
			alreadyProcessedFog = false;
			if (effect->light.range != 0.0f && lightOn) {
				if (effect->col.r != 0 || effect->col.g != 0 || effect->col.b != 0) {
					CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f),
						effect->light.range, effect->col.r * pTimeCycle->GetSpriteBrightness() / 256.0f,
						effect->col.g * pTimeCycle->GetSpriteBrightness() / 256.0f,
						effect->col.b * pTimeCycle->GetSpriteBrightness() / 256.0f,
						(effect->light.flags & LIGHTFLAG_FOG) >> 1, true);
					alreadyProcessedFog = true;
				} else
					CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f),
						effect->light.range, 0.0f, 0.0f, 0.0f, CPointLights::FOG_NONE, true);
			}

			if (!alreadyProcessedFog) {
				if (effect->light.flags & LIGHTFLAG_FOG_ALWAYS) {
					CPointLights::AddLight(CPointLights::LIGHT_FOGONLY_ALWAYS, pos, CVector(0.0f, 0.0f, 0.0f), 0.0f,
						effect->col.r / 256.0f, effect->col.g / 256.0f, effect->col.b / 256.0f,
						CPointLights::FOG_ALWAYS, true);
				} else if (effect->light.flags & LIGHTFLAG_FOG_NORMAL && lightOn && effect->light.range == 0.0f) {
					CPointLights::AddLight(CPointLights::LIGHT_FOGONLY, pos, CVector(0.0f, 0.0f, 0.0f), 0.0f,
						effect->col.r / 256.0f, effect->col.g / 256.0f, effect->col.b / 256.0f,
						CPointLights::FOG_NORMAL, true);
				}
			}

			// Light shadow
			if (effect->light.shadowSize != 0.0f) {
				if (lightOn) {
					//! GUESS: a value is limited to 1.0 here and not used; which one is not known any more
					float wetness = CWeather::WetRoads;
					if (wetness > 1.0f)
						wetness = 1.0f;
					float intensity = effect->light.shadowIntensity * 6.3f;
					CShadows::StoreStaticShadow((uint32)this + i, CShadows::SHADOWTYPE_ADDITIVE, effect->light.shadow,
						&pos, effect->light.shadowSize, 0.0f, 0.0f, -effect->light.shadowSize, 128,
						Min(255.0f, effect->col.r * intensity / 256.0f),
						Min(255.0f, effect->col.g * intensity / 256.0f),
						Min(255.0f, effect->col.b * intensity / 256.0f), 15.0f, 1.0f, 40.0f, false, 0.0f);
				} else if (lightFlickering) {
					CShadows::StoreStaticShadow((uint32)this + i, CShadows::SHADOWTYPE_ADDITIVE, effect->light.shadow,
						&pos, effect->light.shadowSize, 0.0f, 0.0f, -effect->light.shadowSize, 0, 0, 0, 0, 15.0f, 1.0f,
						40.0f, false, 0.0f);
				}
			}
			break;

		case EFFECT_SUNGLARE:
			if (CWeather::SunGlare >= 0.0f) {
				pos = *this * effect->pos;
				CVector glareDir = pos - CVector(px, py, pz);
				glareDir.Normalise();
				CVector camDir = TheCamera.GetPosition() - pos;
				float dist = camDir.Magnitude();
				camDir *= 2.0f / dist;
				glareDir += camDir;
				glareDir.Normalise();
				float camAngle = -DotProduct(glareDir, pTimeCycle->m_VectorToSun[pTimeCycle->m_CurrentStoredValue]);
				if (camAngle > 0.0f) {
					camAngle = sqrtf(camAngle) * CWeather::SunGlare;
					pos += camDir;
					CCoronas::RegisterCorona((uint32)this + 33 + i,
						camAngle * (pTimeCycle->m_nCurrentSunCoreRed + 2 * 255) / 3.0f,
						camAngle * (pTimeCycle->m_nCurrentSunCoreGreen + 2 * 255) / 3.0f,
						camAngle * (pTimeCycle->m_nCurrentSunCoreBlue + 2 * 255) / 3.0f, 255, pos,
						0.5f * CWeather::SunGlare * sqrtf(dist), 120.0f, CCoronas::TYPE_STAR, CCoronas::FLARE_NONE,
						CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
				}
			}
			break;
		}
	}
}

// for the address of the virtual table in relocatable chunks
static CBuilding sInstance; // 60bea0
static base::cRelocatableChunkClassInfo sClassInfo("CBuilding", &sInstance, 0x60); // 60bf00
