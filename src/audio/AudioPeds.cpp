// cAudioManager: sounds of the pedestrians, mood of the player, queue of the comments (part of AudioLogic.cpp in the
// original)
#include "audiomanager.h"
#include "sampman.h"
#include "camera.h"
#include "musicmanager.h"
#include "ped.h"
#include "netped.h"
#include "pools.h"
#include "script.h"
#include "surface.h"
#include "timer.h"
#include "vehicle.h"
#include "world.h"
extern "C" void *memmove(void *dst, const void *src, size_t n);
extern int32 gMissionAudioKeep[]; // AudioLogic.cpp
inline bool
IsInWater(CPed *ped)
{
	return ped->bIsInWater;
} // probably an accessor of CPhysical
// two sample numbers that no table has: a remainder of the comments of the player
enum { MISSION_AUDIO_PLAYER_COMMENT = 7, PLAYER_COMMENTS_START = 99998, PLAYER_COMMENTS_END = 99999 };

// peds of other players: entity type 7
void
cAudioManager::ProcessNetPed(CPhysical *ped)
{
	cNetPedParams params;
	m_sQueueSample.m_vecPos = ped->GetPosition();
	params.m_bDistanceCalculated = FALSE;
	params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
	params.m_pPed = (CNetPed *)ped;
	ProcessNetPedOneShots(params);
}

// a copy of ProcessPedOneShots for the weapons, steps and blows. Only the first sound of the frame is played: the
// queueing stands behind the loop
void
cAudioManager::ProcessNetPedOneShots(cNetPedParams &params)
{
	static uint8 iSound = 21;
	uint8 vol;
	float maxDistSquared;
	uint8 narrowSoundRange;
	bool stereo;
	uint32 soundParams;
	uint16 i;
	for (i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		narrowSoundRange = FALSE;
		stereo = false;
		m_sQueueSample.m_bReflections = FALSE;
		switch (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]) {
		case SOUND_WEAPON_SHOT_FIRED:
			if (!params.m_pPed->m_nWeaponType)
				continue;
			switch (params.m_pPed->m_nWeaponType) {
			case WEAPONTYPE_PYTHON:
				m_sQueueSample.m_nSampleIndex = 233;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(233);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = 127;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_COLT45:
				m_sQueueSample.m_nSampleIndex = 91;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(91);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[1] % 10 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_ROCKET:
			case WEAPONTYPE_ROCKETLAUNCHER:
				m_sQueueSample.m_nSampleIndex = 246;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(246);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 1;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[0] % 20 + 95;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_FLAMETHROWER:
				m_sQueueSample.m_nSampleIndex = 153;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = 9;
				m_sQueueSample.m_nFrequency =
					SampleManager.GetSampleBaseFrequency(153) + (10 * m_sQueueSample.m_nEntityIndex & 2047);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_MaxDistance = 60.0f;
				vol = 105;
				maxDistSquared = 60.0f * 60.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nFramesToPlay = 6;
				m_sQueueSample.m_bStatic = FALSE;
				stereo = false;
				break;
			case WEAPONTYPE_M60:
			case WEAPONTYPE_HELICANNON:
				m_sQueueSample.m_nSampleIndex = 196;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(196);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = 127;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_MP5:
				m_sQueueSample.m_nSampleIndex = 213;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(213);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 113;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_TEC9:
				m_sQueueSample.m_nSampleIndex = 273;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = RandomDisplacement(500) + 17000;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 85;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SILENCED_INGRAM:
				m_sQueueSample.m_nSampleIndex = 273;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 34000;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 85;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_RUGER:
				m_sQueueSample.m_nSampleIndex = 249;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(249);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_M4:
				m_sQueueSample.m_nSampleIndex = 249;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 43150;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_MINIGUN:
				m_sQueueSample.m_nSampleIndex = 285;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(285);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 113;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE:
				m_sQueueSample.m_nSampleIndex = 261;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				if (params.m_pPed->m_nWeaponType == WEAPONTYPE_SNIPERRIFLE)
					m_sQueueSample.m_nFrequency = 25472;
				else
					m_sQueueSample.m_nFrequency = 20182;
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[4] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = FALSE;
				stereo = true;
				break;
			case WEAPONTYPE_SPAS12_SHOTGUN:
				m_sQueueSample.m_nSampleIndex = 263;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(263);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[2] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
				m_sQueueSample.m_nSampleIndex = 263;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(263);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[2] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = false;
				break;
			default: continue;
			}
			break;
		case SOUND_WEAPON_CHAINSAW_MADECONTACT:
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			m_sQueueSample.m_nSampleIndex = 5864;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = RandomDisplacement(500) + 22000;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 100;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_CHAINSAW_ATTACK:
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			m_sQueueSample.m_nSampleIndex = 5864;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = 27000;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 100;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_CHAINSAW_IDLE:
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			m_sQueueSample.m_nSampleIndex = 5863;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 70;
			m_sQueueSample.m_nFrequency = 27000;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 50.0f;
			vol = 100;
			maxDistSquared = 50.0f * 50.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_RELOAD:
			switch ((uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i]) {
			case WEAPONTYPE_COLT45:
			case WEAPONTYPE_PYTHON:
				m_sQueueSample.m_nSampleIndex = 228;
				narrowSoundRange = TRUE;
				vol = 75;
				m_sQueueSample.m_nCounter = iSound++;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(228) + RandomDisplacement(300);
				break;
			case WEAPONTYPE_TEC9:
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_SILENCED_INGRAM:
			case WEAPONTYPE_MP5:
			case WEAPONTYPE_M4:
			case WEAPONTYPE_M60:
			case WEAPONTYPE_HELICANNON:
				m_sQueueSample.m_nSampleIndex = 2;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = 39243;
				break;
			case WEAPONTYPE_SHOTGUN:
			case WEAPONTYPE_SPAS12_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
			case WEAPONTYPE_RUGER:
				m_sQueueSample.m_nSampleIndex = 2;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = 30290;
				break;
			case WEAPONTYPE_ROCKET:
			case WEAPONTYPE_ROCKETLAUNCHER:
				m_sQueueSample.m_nSampleIndex = 247;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(247);
				break;
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE:
				m_sQueueSample.m_nSampleIndex = 243;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(243);
				break;
			default: continue;
			}
			m_sQueueSample.m_nFrequency += RandomDisplacement(300);
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_STEP_START:
		case SOUND_STEP_END:
			if (params.m_pPed->GetState()->m_nPedState == PED_JUMP ||
				params.m_pPed->GetState()->m_nPedState == PED_FALL)
				continue;
			vol = m_anRandomTable[3] % 15 + 80;
			maxDistSquared = 20.0f * 20.0f;
			switch (params.m_pPed->GetState()->m_nSurfaceTouched) {
			case 2:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_GRASS) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[1] % 4 + 5942;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_GRASS;
				} else {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + 157;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				break;
			case 25:
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 3 + 121;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				break;
			case 18:
			case 33:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_SAND) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + 5965;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_SAND;
				} else {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + 157;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				break;
			case 3:
			case 4:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_GRAVEL) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 5 + 5946;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_GRAVEL;
				} else {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + 157;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				break;
			case 20:
			case 21:
			case 22:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_WOOD) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + 5951;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_WOOD;
				} else {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + 157;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				break;
			case 6:
			case 9:
			case 10:
			case 11:
			case 12:
			case 13:
			case 14:
			case 15:
			case 16:
			case 27:
			case 28:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_METAL) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[0] % 5 + 5956;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_METAL;
				} else {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + 157;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				break;
			case SURFACE_WATER:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_WATER) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 4 + 5961;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_WATER;
				} else {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + 157;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				break;
			default:
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + 157;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				break;
			}
			m_sQueueSample.m_nCounter =
				m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] - SOUND_STEP_START + 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 17);
			switch (params.m_pPed->GetState()->m_nMoveState) {
			case PEDMOVE_WALK:
			case PEDMOVE_THROWN:
				m_sQueueSample.m_nFrequency = 9 * m_sQueueSample.m_nFrequency / 10;
				vol >>= 2;
				break;
			case PEDMOVE_RUN:
				m_sQueueSample.m_nFrequency = 11 * m_sQueueSample.m_nFrequency / 10;
				vol >>= 1;
				break;
			case PEDMOVE_SPRINT: m_sQueueSample.m_nFrequency = 12 * m_sQueueSample.m_nFrequency / 10; break;
			default: break;
			}
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 20.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_WEAPON_BAT_ATTACK:
		case SOUND_WEAPON_KNIFE_ATTACK:
			soundParams = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			if ((uint8)soundParams == ENTITY_TYPE_PED) {
				switch (soundParams >> 8) {
				case WEAPONTYPE_SCREWDRIVER:
				case WEAPONTYPE_KNIFE:
				case WEAPONTYPE_CLEAVER:
				case WEAPONTYPE_MACHETE:
				case WEAPONTYPE_KATANA:
					if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_WEAPON_KNIFE_ATTACK)
						m_sQueueSample.m_nSampleIndex = 192;
					else
						m_sQueueSample.m_nSampleIndex = 193;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
					m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
					break;
				case WEAPONTYPE_HAMMER:
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 2 + 176;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
					m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
					break;
				default:
					m_sQueueSample.m_nSampleIndex = 10;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = RandomDisplacement(2000) + 22000;
					stereo = true;
					break;
				}
			} else {
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + 99;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			}
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[2] % 20 + 100;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_FIGHT_37:
			m_sQueueSample.m_nSampleIndex = 148;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_38:
			m_sQueueSample.m_nSampleIndex = 148;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_39:
			m_sQueueSample.m_nSampleIndex = 148;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_40:
		case SOUND_187:
			m_sQueueSample.m_nSampleIndex = 149;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_41:
			m_sQueueSample.m_nSampleIndex = 149;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_42:
			m_sQueueSample.m_nSampleIndex = 149;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_43:
			m_sQueueSample.m_nSampleIndex = 150;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_44:
			m_sQueueSample.m_nSampleIndex = 150;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_45:
			m_sQueueSample.m_nSampleIndex = 150;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_46:
		case SOUND_188:
			m_sQueueSample.m_nSampleIndex = 151;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_47:
			m_sQueueSample.m_nSampleIndex = 151;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_48:
			m_sQueueSample.m_nSampleIndex = 151;
			m_sQueueSample.m_nFrequency = 20000;
		AddFightSound:
			soundParams = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			if ((uint8)soundParams == ENTITY_TYPE_PED) {
				if (soundParams >> 8 == WEAPONTYPE_BRASSKNUCKLE)
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 2 + 176;
			} else {
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + 99;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[3] % 26 + 100;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		default: continue;
		}
		break;
	}
	if (narrowSoundRange && iSound > 60)
		iSound = 21;
	if (params.m_fDistance < maxDistSquared) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			if (stereo) {
				if (m_sQueueSample.m_fDistance < 0.2f * m_sQueueSample.m_MaxDistance) {
					m_sQueueSample.m_bIs2D = TRUE;
					m_sQueueSample.m_nPan = 0;
				} else
					stereo = false;
			}
			AudioManager.AddSampleToRequestedQueue();
			if (stereo) {
				m_sQueueSample.m_nPan = 127;
				m_sQueueSample.m_nSampleIndex++;
				if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_WEAPON_SHOT_FIRED &&
					params.m_pPed->m_nWeaponType == WEAPONTYPE_FLAMETHROWER)
					m_sQueueSample.m_nCounter++;
				else {
					m_sQueueSample.m_nCounter = iSound++;
					if (iSound > 60)
						iSound = 21;
				}
				AudioManager.AddSampleToRequestedQueue();
			}
		}
	}
}

void
cAudioManager::ProcessPed(CPhysical *ped)
{
	cPedParams params;
	m_sQueueSample.m_vecPos = ped->GetPosition();
	params.m_bDistanceCalculated = FALSE;
	params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
	params.m_pPed = (CPed *)ped;
	ProcessPedOneShots(params);
}

void
cAudioManager::SetPedTalkingStatus(CPed *ped, uint8 status)
{
	if (ped)
		ped->m_speech.m_canTalk = status;
}

void
cAudioManager::SetPlayerStatusComments(int32 state)
{
	m_bPlayerStatusComments = state;
}
void
cAudioManager::KeepMissionAudio(int32 slot)
{
	gMissionAudioKeep[slot] = 1;
}

uint32
cAudioManager::GetRadioPosition()
{
	if (MusicManager.m_bHasSavedRadioPosition) {
		if (!MusicManager.IsChannelPlaying(23))
			return MusicManager.m_nSavedRadioPosition;
		MusicManager.m_bHasSavedRadioPosition = FALSE;
		PC_ONLY(return 0;) // no return value here in the original either
	} else
		return SampleManager.GetStreamedFilePosition();
}

void
cAudioManager::SetPedVoice(int32 pedHandle, int32 voice)
{
	CPools::GetPedPool()->GetAt(pedHandle)->m_nVoice = voice;
}

int32
cAudioManager::unk_1C20D8()
{
	return 0;
}
void
cAudioManager::unk_1C20E0()
{
}

void
cAudioManager::SetPlayersMood(uint8 mood, uint32 time)
{
	if (!m_bIsInitialised)
		return;
	if (mood < MAX_PLAYER_MOODS) {
		m_nPlayerMood = mood;
		m_nPlayerMoodTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

void
cAudioManager::ProcessPlayerMood()
{
	uint32 curTime = CTimer::GetTimeInMilliseconds();
	if (m_nPlayerMoodTimer > curTime)
		return;
	CPlayerPed *playerPed = FindPlayerPed();
	if (!playerPed)
		return;
	if (playerPed->m_Wanted.m_nWantedLevel > 3)
		m_nPlayerMood = PLAYER_MOOD_ANGRY;
	else if (playerPed->m_Wanted.m_nWantedLevel > 1)
		m_nPlayerMood = PLAYER_MOOD_PISSED_OFF;
	else if (CTheScripts::LastMissionPassedTime != -1) {
		if (curTime >= CTheScripts::LastMissionPassedTime) {
			if (curTime < CTheScripts::LastMissionPassedTime + 180000)
				m_nPlayerMood = PLAYER_MOOD_WISECRACKING;
			else
				m_nPlayerMood = PLAYER_MOOD_CALM;
		} else
			CTheScripts::LastMissionPassedTime = curTime;
	} else
		m_nPlayerMood = PLAYER_MOOD_CALM;
}

void
cAudioManager::SetupPedComments(cPedParams &params, uint16 sound)
{
	CPed *ped = params.m_pPed;
	uint8 vol;
	float maxDistSquared;
	tPedComment pedComment;
	if (ped) {
		if (!ped->m_speech.m_canTalk)
			return;
		m_bGenericSfx = FALSE;
		pedComment.m_nSampleIndex = GetPedCommentSfx(params.m_pPed, sound);
		if (pedComment.m_nSampleIndex == NO_SAMPLE)
			return;
		maxDistSquared = 40.0f * 40.0f;
	} else {
		m_bGenericSfx = TRUE;
		switch (sound) {
		case SOUND_INJURED_PED_MALE_OUCH:
			maxDistSquared = 40.0f * 40.0f;
			pedComment.m_nSampleIndex = m_anRandomTable[m_sQueueSample.m_nEntityIndex & 3] % 51 + 2544;
			break;
		case SOUND_INJURED_PED_FEMALE:
			maxDistSquared = 40.0f * 40.0f;
			pedComment.m_nSampleIndex = m_anRandomTable[m_sQueueSample.m_nEntityIndex & 3] % 34 + 1517;
			break;
		default: return;
		}
	}
	if (params.m_fDistance < maxDistSquared || sound == SOUND_PED_158) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		if (CWorld::GetIsLineOfSightClear(
				TheCamera.GetPosition(), m_sQueueSample.m_vecPos, true, false, false, false, false, false))
			vol = MAX_VOLUME;
		else
			vol = 31;
		m_sQueueSample.m_nVolume = ComputeVolume(vol, 40.0f, m_sQueueSample.m_fDistance);
		pedComment.m_nLoadingTimeout = 10;
		if (sound == SOUND_PED_158) { // heard at the camera, at any distance
			m_sQueueSample.m_nVolume = MAX_VOLUME;
			m_sQueueSample.m_fDistance = 1.0f;
			pedComment.m_vecPos = TheCamera.GetPosition();
		}
		if (m_sQueueSample.m_nVolume > 0) {
			pedComment.m_nEntityIndex = m_sQueueSample.m_nEntityIndex;
			pedComment.m_vecPos = m_sQueueSample.m_vecPos;
			pedComment.m_fDistance = m_sQueueSample.m_fDistance;
			pedComment.m_nVolume = m_sQueueSample.m_nVolume;
			pedComment.m_nSound = sound;
			switch (sound) {
			case SOUND_PED_DAMAGE:
			case SOUND_PED_HIT:
			case SOUND_PED_LAND: pedComment.m_bIsPainOrLanding = 1; break;
			default: pedComment.m_bIsPainOrLanding = 0; break;
			}
			m_sPedComments.Add(&pedComment);
		}
	}
}

struct tPedCommentQuads {
	uint128 q[3];
}; // tPedComment is copied in units of 16 bytes
void
cPedComments::Add(tPedComment *com)
{
	uint8 index;
	if (m_nPedCommentCount[m_nActiveQueue] < NUM_PED_COMMENTS_SLOTS)
		index = m_nPedCommentCount[m_nActiveQueue]++;
	else {
		index = m_aPedCommentOrderList[m_nActiveQueue][NUM_PED_COMMENTS_SLOTS - 1];
		if (m_aPedCommentQueue[m_nActiveQueue][index].m_nVolume > com->m_nVolume)
			return;
	}
	*(tPedCommentQuads *)&m_aPedCommentQueue[m_nActiveQueue][index] = *(tPedCommentQuads *)com;
	uint8 i;
	for (i = 0; i < index; i++) {
		if (m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][i]].m_nVolume <
			m_aPedCommentQueue[m_nActiveQueue][index].m_nVolume) {
			memmove(&m_aPedCommentOrderList[m_nActiveQueue][i + 1], &m_aPedCommentOrderList[m_nActiveQueue][i],
				NUM_PED_COMMENTS_SLOTS - 1 - i);
			break;
		}
	}
	m_aPedCommentOrderList[m_nActiveQueue][i] = index;
}

#define FIRST_COMMENT m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][0]]
void
cPedComments::Process()
{
	static uint8 counter = 0;
	static uint32 prevSamples[10] = { NO_SAMPLE, NO_SAMPLE, NO_SAMPLE, NO_SAMPLE, NO_SAMPLE, NO_SAMPLE, NO_SAMPLE,
		NO_SAMPLE, NO_SAMPLE, NO_SAMPLE };
	uint32 sampleIndex;
	uint8 queue, loaded, i;
	bool isPlayerComment;
	if (AudioManager.m_bIsPaused)
		return;
	if (m_nPedCommentCount[m_nActiveQueue]) {
		sampleIndex = FIRST_COMMENT.m_nSampleIndex;
		uint32 sound = FIRST_COMMENT.m_nSound;
		if (!FIRST_COMMENT.m_bIsPainOrLanding) {
			for (i = 0; i < 10; i++) {
				if (prevSamples[(counter + 1 + i) % 10] == sampleIndex) {
					FIRST_COMMENT.m_nLoadingTimeout = -1;
					goto PedCommentAlreadyAdded;
				}
			}
		}
		if (sampleIndex >= PLAYER_COMMENTS_START && sampleIndex <= PLAYER_COMMENTS_END) {
			loaded = SampleManager.IsMissionAudioLoaded(MISSION_AUDIO_PLAYER_COMMENT, sampleIndex);
			isPlayerComment = true;
		} else {
			loaded = SampleManager.IsPedCommentLoaded(sampleIndex);
			isPlayerComment = false;
		}
		switch (loaded) {
		case LOADING_STATUS_NOT_LOADED:
			if (isPlayerComment)
				SampleManager.LoadMissionAudio(MISSION_AUDIO_PLAYER_COMMENT, sampleIndex);
			else
				SampleManager.LoadPedComment(sampleIndex);
			break;
		case LOADING_STATUS_LOADED:
			AudioManager.m_sQueueSample.m_nEntityIndex = FIRST_COMMENT.m_nEntityIndex;
			AudioManager.m_sQueueSample.m_nCounter = 0;
			AudioManager.m_sQueueSample.m_nSampleIndex = sampleIndex;
			AudioManager.m_sQueueSample.m_nBankIndex = SFX_BANK_PED_COMMENTS;
			AudioManager.m_sQueueSample.m_nPriority = 3;
			AudioManager.m_sQueueSample.m_nVolume = FIRST_COMMENT.m_nVolume;
			AudioManager.m_sQueueSample.m_fDistance = FIRST_COMMENT.m_fDistance;
			AudioManager.m_sQueueSample.m_nLoopCount = 1;
			AudioManager.m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			AudioManager.m_sQueueSample.m_MaxDistance = 40.0f;
			if (sound == SOUND_PED_158)
				AudioManager.m_sQueueSample.m_MaxDistance = 100.0f;
			AudioManager.m_sQueueSample.m_bStatic = TRUE;
			AudioManager.m_sQueueSample.m_vecPos = FIRST_COMMENT.m_vecPos;
			AudioManager.m_sQueueSample.m_bReflections = TRUE;
			AudioManager.m_sQueueSample.m_bIs2D = FALSE;
			AudioManager.m_sQueueSample.m_nFrequency =
				SampleManager.GetSampleBaseFrequency(AudioManager.m_sQueueSample.m_nSampleIndex) +
				AudioManager.RandomDisplacement(750);
			FIRST_COMMENT.m_nLoadingTimeout = -1;
			if (!FIRST_COMMENT.m_bIsPainOrLanding) {
				prevSamples[counter] = sampleIndex;
				if (++counter == 10)
					counter = 0;
			}
			AudioManager.AddSampleToRequestedQueue();
			break;
		case LOADING_STATUS_LOADING: break;
		default: break;
		}
	}
PedCommentAlreadyAdded:
	if (m_nActiveQueue == 0) {
		m_nActiveQueue = 1;
		queue = 0;
	} else {
		m_nActiveQueue = 0;
		queue = 1;
	}
	for (i = 0; i < m_nPedCommentCount[queue]; i++) {
		if (m_aPedCommentQueue[queue][m_aPedCommentOrderList[queue][i]].m_nLoadingTimeout > 0) {
			m_aPedCommentQueue[queue][m_aPedCommentOrderList[queue][i]].m_nLoadingTimeout--;
			Add(&m_aPedCommentQueue[queue][m_aPedCommentOrderList[queue][i]]);
		}
	}
	for (i = 0; i < NUM_PED_COMMENTS_SLOTS; i++)
		m_aPedCommentOrderList[queue][i] = NUM_PED_COMMENTS_SLOTS;
	m_nPedCommentCount[queue] = 0;
}

void
cAudioManager::ProcessPedOneShots(cPedParams &params)
{
	static uint8 iSound = 21;
	static uint32 iSplashFrame = 0;
	uint8 vol;
	float maxDistSquared;
	uint8 narrowSoundRange;
	bool stereo;
	CWeapon *weapon = nil;
	uint32 soundParams;
	for (uint16 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		narrowSoundRange = FALSE;
		stereo = false;
		m_sQueueSample.m_bReflections = FALSE;
		// the last argument of PlayOneShot is a factor of the frequency
		float slowness = 1.0f / m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afFrequencyFactor[i];
		switch (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]) {
		case SOUND_FRONTEND_HURRICANE: {
			if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] > 800.0f)
				m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] = 800.0f;
			float factor = (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] - 150.0f) / 650.0f;
			m_sQueueSample.m_nSampleIndex = 266;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nFrequency = factor * 4000.0f + 20000.0f;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = factor * 60.0f;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_nFramesToPlay = 5;
			stereo = false;
			break;
		}
		case SOUND_CAR_SPLASH:
			m_sQueueSample.m_nSampleIndex = 136;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			m_sQueueSample.m_nFrequency = 14000;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 60;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_nFramesToPlay = 0;
			break;
		case SOUND_SHIRT_WIND_FLAP:
			if (!params.m_pPed->IsPlayer() || !params.m_pPed->m_pMyVehicle)
				continue;
			if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] > 0.0f) {
				if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] > 1.0f)
					m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] = 1.0f;
				vol = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] * 90.0f;
			} else
				continue;
			switch (params.m_pPed->m_pMyVehicle->GetModelIndex()) {
			case 231:
			case 232:
				m_sQueueSample.m_nSampleIndex = 5875;
				m_sQueueSample.m_nBankIndex = 20;
				break;
			case 212:
				m_sQueueSample.m_nSampleIndex = 5887;
				m_sQueueSample.m_nBankIndex = 23;
				break;
			case 205:
				m_sQueueSample.m_nSampleIndex = 5883;
				m_sQueueSample.m_nBankIndex = 22;
				break;
			case 229:
			case -968:
			case -969:
				m_sQueueSample.m_nSampleIndex = 5879;
				m_sQueueSample.m_nBankIndex = 21;
				break;
			default: continue;
			}
			m_sQueueSample.m_nCounter = 71;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 15.0f;
			maxDistSquared = 15.0f * 15.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_MINIGUN_ATTACK:
			m_sQueueSample.m_nSampleIndex = 207;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(207);
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 150.0f;
			vol = 127;
			maxDistSquared = 150.0f * 150.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_MINIGUN_2:
			m_sQueueSample.m_nSampleIndex = 206;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 69;
			m_sQueueSample.m_nFrequency = 18569;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 150.0f;
			vol = 127.0f * m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			maxDistSquared = 150.0f * 150.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_MINIGUN_3:
			m_sQueueSample.m_nSampleIndex = 208;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(208);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 150.0f;
			vol = 127;
			maxDistSquared = 150.0f * 150.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case 207:
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nSampleIndex = 171;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(171);
			m_sQueueSample.m_nPriority = 0;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 100.0f;
			vol = 127;
			maxDistSquared = 100.0f * 100.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = FALSE;
			break;
		case SOUND_SKATING: {
			uint8 volume = (uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			uint32 kind = (uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] >> 8;
			m_sQueueSample.m_nSampleIndex = (m_anRandomTable[3] & 1) + 258;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nFrequency = m_anRandomTable[1] % 1000 + 17000;
			if (kind == 2)
				m_sQueueSample.m_nFrequency = 3 * m_sQueueSample.m_nFrequency >> 2;
			m_sQueueSample.m_nPriority = 6;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 20.0f;
			vol = m_anRandomTable[2] % 20 + 70;
			vol = vol * volume / (uint32)MAX_VOLUME;
			maxDistSquared = 20.0f * 20.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		}
		case SOUND_STEP_START:
		case SOUND_STEP_END:
		case SOUND_FALL_LAND:
		case SOUND_FALL_COLLAPSE:
			if (params.m_pPed->bIsInTheAir)
				continue;
			vol = m_anRandomTable[3] % 15 + 80;
			if (FindPlayerPed() != m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_pEntity)
				vol >>= 1;
			maxDistSquared = 20.0f * 20.0f;
			switch (params.m_pPed->m_nSurfaceTouched) {
			case 2:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_GRASS) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[1] % 4 + 5942;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_GRASS;
					break;
				}
				goto concrete;
			case 25:
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 3 + 121;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				break;
			case 18:
			case 33:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_SAND) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + 5965;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_SAND;
					break;
				}
				goto concrete;
			case 3:
			case 4:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_GRAVEL) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 5 + 5946;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_GRAVEL;
					break;
				}
				goto concrete;
			case 20:
			case 21:
			case 22:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_WOOD) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + 5951;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_WOOD;
					break;
				}
				goto concrete;
			case 6:
			case 9:
			case 10:
			case 11:
			case 12:
			case 13:
			case 14:
			case 15:
			case 16:
			case 27:
			case 28:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_METAL) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[0] % 5 + 5956;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_METAL;
					break;
				}
				goto concrete;
			case SURFACE_WATER:
				vol = m_anRandomTable[3] % 15 + 30;
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_WATER) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 4 + 5961;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_WATER;
					break;
				}
				goto concrete;
			default:
			concrete:
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + 157;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				break;
			}
			m_sQueueSample.m_nCounter =
				m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] - SOUND_STEP_START + 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 17);
			switch (params.m_pPed->m_nMoveState) {
			case PEDMOVE_WALK:
			case PEDMOVE_THROWN:
				m_sQueueSample.m_nFrequency = 9 * m_sQueueSample.m_nFrequency / 10;
				vol >>= 2;
				break;
			case PEDMOVE_RUN:
				m_sQueueSample.m_nFrequency = 11 * m_sQueueSample.m_nFrequency / 10;
				vol >>= 1;
				break;
			case PEDMOVE_SPRINT: m_sQueueSample.m_nFrequency = 12 * m_sQueueSample.m_nFrequency / 10; break;
			default: break;
			}
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 20.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_WEAPON_AK47_BULLET_ECHO: {
			uint32 weaponType = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			switch (weaponType) {
			case WEAPONTYPE_SPAS12_SHOTGUN: m_sQueueSample.m_nSampleIndex = 265; break;
			case WEAPONTYPE_M60:
			case WEAPONTYPE_HELICANNON: m_sQueueSample.m_nSampleIndex = 265; break;
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_MP5: m_sQueueSample.m_nSampleIndex = 284; break;
			case WEAPONTYPE_TEC9:
			case WEAPONTYPE_SILENCED_INGRAM: m_sQueueSample.m_nSampleIndex = 275; break;
			case WEAPONTYPE_M4:
			case WEAPONTYPE_RUGER:
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE: m_sQueueSample.m_nSampleIndex = 251; break;
			default: continue;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			switch (weaponType) {
			case WEAPONTYPE_SILENCED_INGRAM: m_sQueueSample.m_nFrequency = 26000; break;
			case WEAPONTYPE_TEC9: m_sQueueSample.m_nFrequency = 13000; break;
			case WEAPONTYPE_M4: m_sQueueSample.m_nFrequency = 15600; break;
			case WEAPONTYPE_LASERSCOPE: m_sQueueSample.m_nFrequency = 7904; break;
			case WEAPONTYPE_SNIPERRIFLE: m_sQueueSample.m_nFrequency = 9959; break;
			default:
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
				break;
			}
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 120.0f;
			vol = m_anRandomTable[4] % 10 + 95;
			maxDistSquared = 120.0f * 120.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		}
		case SOUND_WEAPON_FLAMETHROWER_FIRE:
			m_sQueueSample.m_nSampleIndex = 155;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(155);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 85;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			stereo = true;
			break;
		case SOUND_WEAPON_SHOT_FIRED:
			weapon = params.m_pPed->GetWeapon();
			if (!weapon)
				continue;
			switch (weapon->m_eWeaponType) {
			case WEAPONTYPE_PYTHON:
				m_sQueueSample.m_nSampleIndex = 233;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(233);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = 127;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_COLT45:
				m_sQueueSample.m_nSampleIndex = 91;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(91);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[1] % 10 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_ROCKET:
			case WEAPONTYPE_ROCKETLAUNCHER:
				m_sQueueSample.m_nSampleIndex = 246;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(246);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 1;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[0] % 20 + 95;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_FLAMETHROWER:
				m_sQueueSample.m_nSampleIndex = 153;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = 9;
				m_sQueueSample.m_nFrequency =
					SampleManager.GetSampleBaseFrequency(153) + (10 * m_sQueueSample.m_nEntityIndex & 2047);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_MaxDistance = 60.0f;
				vol = 105;
				maxDistSquared = 60.0f * 60.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nFramesToPlay = 6;
				m_sQueueSample.m_bStatic = FALSE;
				stereo = true;
				break;
			case WEAPONTYPE_M60:
			case WEAPONTYPE_HELICANNON:
				m_sQueueSample.m_nSampleIndex = 196;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(196);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = 127;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_MP5:
				m_sQueueSample.m_nSampleIndex = 213;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(213);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 113;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_TEC9:
				m_sQueueSample.m_nSampleIndex = 273;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = RandomDisplacement(500) + 17000;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 85;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SILENCED_INGRAM:
				m_sQueueSample.m_nSampleIndex = 273;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 34000;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 85;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_RUGER:
				m_sQueueSample.m_nSampleIndex = 249;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(249);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_M4:
				m_sQueueSample.m_nSampleIndex = 249;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 43150;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_MINIGUN:
				m_sQueueSample.m_nSampleIndex = 285;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(285);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 113;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE:
				m_sQueueSample.m_nSampleIndex = 261;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				if (weapon->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE)
					m_sQueueSample.m_nFrequency = 25472;
				else
					m_sQueueSample.m_nFrequency = 20182;
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[4] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SHOTGUN:
				m_sQueueSample.m_nSampleIndex = 256;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(256);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[2] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = false;
				break;
			case WEAPONTYPE_SPAS12_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
				m_sQueueSample.m_nSampleIndex = 263;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(263);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[2] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			default: continue;
			}
			break;
		case SOUND_WEAPON_RELOAD:
			switch ((uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i]) {
			case WEAPONTYPE_COLT45:
			case WEAPONTYPE_PYTHON:
				m_sQueueSample.m_nSampleIndex = 228;
				narrowSoundRange = TRUE;
				vol = 75;
				m_sQueueSample.m_nCounter = iSound++;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(228) + RandomDisplacement(300);
				break;
			case WEAPONTYPE_TEC9:
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_SILENCED_INGRAM:
			case WEAPONTYPE_MP5:
			case WEAPONTYPE_M4:
			case WEAPONTYPE_M60:
			case WEAPONTYPE_HELICANNON:
				m_sQueueSample.m_nSampleIndex = 2;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = 39243;
				break;
			case WEAPONTYPE_SHOTGUN:
			case WEAPONTYPE_SPAS12_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
			case WEAPONTYPE_RUGER:
				m_sQueueSample.m_nSampleIndex = 2;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = 30290;
				break;
			case WEAPONTYPE_ROCKET:
			case WEAPONTYPE_ROCKETLAUNCHER:
				m_sQueueSample.m_nSampleIndex = 247;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(247);
				break;
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE:
				m_sQueueSample.m_nSampleIndex = 243;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(243);
				break;
			default: continue;
			}
			m_sQueueSample.m_nFrequency += RandomDisplacement(300);
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_WEAPON_HIT_PED:
			m_sQueueSample.m_nSampleIndex = 30;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(30);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 3);
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[0] % 20 + 90;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			break;
		case SOUND_WEAPON_CHAINSAW_MADECONTACT:
			if (FindVehicleOfPlayer())
				continue;
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			if (SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW) == LOADING_STATUS_LOADING)
				continue;
			if ((uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] != ENTITY_TYPE_PED)
				ReportCollision(params.m_pPed, params.m_pPed, 6, 1, 0.0f, 0.09f);
			m_sQueueSample.m_nSampleIndex = 5864;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = RandomDisplacement(500) + 22000;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 100;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_CHAINSAW_ATTACK:
			if (FindVehicleOfPlayer())
				continue;
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			if (SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW) == LOADING_STATUS_LOADING)
				continue;
			m_sQueueSample.m_nSampleIndex = 5864;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = 27000;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 100;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_CHAINSAW_IDLE:
			if (FindVehicleOfPlayer())
				continue;
			if (IsInWater(params.m_pPed))
				continue;
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			if (SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW) == LOADING_STATUS_LOADING)
				continue;
			m_sQueueSample.m_nSampleIndex = 5863;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 70;
			m_sQueueSample.m_nFrequency = 27000;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 50.0f;
			vol = 100;
			maxDistSquared = 50.0f * 50.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_SET_204:
			vol = 127;
			maxDistSquared = 40.0f * 40.0f;
			m_sQueueSample.m_nSampleIndex = 15;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 72;
			m_sQueueSample.m_nFrequency = 18000;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 40.0f;
			break;
		case SOUND_WEAPON_BAT_ATTACK:
		case SOUND_WEAPON_KNIFE_ATTACK:
			soundParams = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			if ((uint8)soundParams == ENTITY_TYPE_PED) {
				switch (soundParams >> 8) {
				case WEAPONTYPE_SCREWDRIVER:
				case WEAPONTYPE_KNIFE:
				case WEAPONTYPE_CLEAVER:
				case WEAPONTYPE_MACHETE:
				case WEAPONTYPE_KATANA:
					if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_WEAPON_KNIFE_ATTACK)
						m_sQueueSample.m_nSampleIndex = 192;
					else
						m_sQueueSample.m_nSampleIndex = 193;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
					m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
					break;
				case WEAPONTYPE_HAMMER:
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 2 + 176;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
					m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
					break;
				default:
					m_sQueueSample.m_nSampleIndex = 10;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = RandomDisplacement(2000) + 22000;
					stereo = true;
					break;
				}
			} else {
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + 99;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			}
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[2] % 20 + 100;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_FIGHT_37:
			m_sQueueSample.m_nSampleIndex = 148;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_38:
			m_sQueueSample.m_nSampleIndex = 148;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_39:
			m_sQueueSample.m_nSampleIndex = 148;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_40:
		case SOUND_187:
			m_sQueueSample.m_nSampleIndex = 149;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_41:
			m_sQueueSample.m_nSampleIndex = 149;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_42:
			m_sQueueSample.m_nSampleIndex = 149;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_43:
			m_sQueueSample.m_nSampleIndex = 150;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_44:
			m_sQueueSample.m_nSampleIndex = 150;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_45:
			m_sQueueSample.m_nSampleIndex = 150;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_46:
		case SOUND_188:
			m_sQueueSample.m_nSampleIndex = 151;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_47:
			m_sQueueSample.m_nSampleIndex = 151;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_48:
			m_sQueueSample.m_nSampleIndex = 151;
			m_sQueueSample.m_nFrequency = 20000;
		AddFightSound:
			soundParams = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			if ((uint8)soundParams != ENTITY_TYPE_PED) {
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + 99;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[3] % 26 + 100;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case 208: SetUpPedOneShot(198, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 209: SetUpPedOneShot(199, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 210: SetUpPedOneShot(200, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 211: SetUpPedOneShot(201, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 212: SetUpPedOneShot(202, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 213: SetUpPedOneShot(203, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 214: SetUpPedOneShot(204, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 215: SetUpPedOneShot(205, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 216: SetUpPedOneShot(140, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 217: SetUpPedOneShot(141, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 218: SetUpPedOneShot(142, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 219: SetUpPedOneShot(143, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 220: SetUpPedOneShot(144, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 221: SetUpPedOneShot(145, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 222: SetUpPedOneShot(146, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 223: SetUpPedOneShot(147, iSound, vol, maxDistSquared, narrowSoundRange); break;
		case 224: SetUpPedOneShot(8, iSound, vol, maxDistSquared, narrowSoundRange, 16500, 127, L"BH1"); break;
		case 225: SetUpPedOneShot(9, iSound, vol, maxDistSquared, narrowSoundRange, 16500, 127, L"BH2"); break;
		case 226: SetUpPedOneShot(133, iSound, vol, maxDistSquared, narrowSoundRange, 22000, 127, L"DYN"); break;
		case 227: SetUpPedOneShot(190, iSound, vol, maxDistSquared, narrowSoundRange, 22000, 127, L"KCK"); break;
		case 228: SetUpPedOneShot(191, iSound, vol, maxDistSquared, narrowSoundRange, 22000, 127, L"KB1"); break;
		case 229: SetUpPedOneShot(231, iSound, vol, maxDistSquared, narrowSoundRange, 22000, 127, L"PN1"); break;
		case 230: SetUpPedOneShot(232, iSound, vol, maxDistSquared, narrowSoundRange, 20000, 127, L"PN2"); break;
		case 231: SetUpPedOneShot(269, iSound, vol, maxDistSquared, narrowSoundRange, 22000, 127, L"ST1"); break;
		case 232: SetUpPedOneShot(287, iSound, vol, maxDistSquared, narrowSoundRange, 18500, 127, L"WWH"); break;
		case 233: SetUpPedOneShot(215, iSound, vol, maxDistSquared, narrowSoundRange, 22050, 127, L"NBR"); break;
		case 234:
			SetUpPedOneShot(193, iSound, vol, maxDistSquared, narrowSoundRange,
				SampleManager.GetSampleBaseFrequency(193), 127, L"KST");
			break;
		case 235:
			SetUpPedOneShot(194, iSound, vol, maxDistSquared, narrowSoundRange,
				SampleManager.GetSampleBaseFrequency(194), 127, L"KSW");
			break;
		case 236:
			SetUpPedOneShot(192, iSound, vol, maxDistSquared, narrowSoundRange,
				SampleManager.GetSampleBaseFrequency(192), 127, L"KSL");
			break;
		case SOUND_SPLASH:
			if (m_FrameCounter <= iSplashFrame)
				continue;
			iSplashFrame = m_FrameCounter + 6;
			m_sQueueSample.m_nSampleIndex = 267;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nFrequency = RandomDisplacement(1400) + 20000;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 40.0f;
			vol = m_anRandomTable[2] % 30 + 70;
			maxDistSquared = 40.0f * 40.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case 205:
			m_sQueueSample.m_nSampleIndex = 225;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 48;
			m_sQueueSample.m_nFrequency = RandomDisplacement(6000) + 16000;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 40.0f;
			vol = m_anRandomTable[4] % 20 + 55;
			maxDistSquared = 40.0f * 40.0f;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_MELEE_ATTACK_START:
			soundParams = (uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] >> 8;
			switch (soundParams) {
			case WEAPONTYPE_SCREWDRIVER:
			case WEAPONTYPE_KNIFE:
			case WEAPONTYPE_CLEAVER:
			case WEAPONTYPE_MACHETE:
			case WEAPONTYPE_KATANA: m_sQueueSample.m_nSampleIndex = 194; break;
			default: m_sQueueSample.m_nSampleIndex = 171; break;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			if (soundParams == WEAPONTYPE_UNARMED || soundParams == WEAPONTYPE_BRASSKNUCKLE)
				vol = m_anRandomTable[1] % 10 + 35;
			else
				vol = m_anRandomTable[2] % 20 + 70;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		default: SetupPedComments(params, m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]); continue;
		}
		m_sQueueSample.m_nFrequency = m_sQueueSample.m_nFrequency / slowness;
		if (narrowSoundRange && iSound > 60)
			iSound = 21;
		if (params.m_fDistance < maxDistSquared) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (stereo) {
					if (m_sQueueSample.m_fDistance < 0.2f * m_sQueueSample.m_MaxDistance) {
						m_sQueueSample.m_bIs2D = TRUE;
						m_sQueueSample.m_nPan = 0;
					} else
						stereo = false;
				}
				AudioManager.AddSampleToRequestedQueue();
				if (stereo) {
					m_sQueueSample.m_nPan = 127;
					m_sQueueSample.m_nSampleIndex++;
					if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_WEAPON_SHOT_FIRED &&
						weapon->m_eWeaponType == WEAPONTYPE_FLAMETHROWER)
						m_sQueueSample.m_nCounter++;
					else {
						m_sQueueSample.m_nCounter = iSound++;
						if (iSound > 60)
							iSound = 21;
					}
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}
