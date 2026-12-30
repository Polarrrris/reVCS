// cAudioManager: choice of the comments of the pedestrians. The phrases of the single models and characters are in
// PedTalk.cpp
#include "audiomanager.h"
#include "ped.h"
#include "pedtalk.h"
#include "timer.h"

uint32
cAudioManager::GetPedCommentSfx(CPed *ped, uint16 sound)
{
	if (ped->m_nPedState == PED_FALL) {
		switch (sound) {
		case SOUND_PED_DAMAGE:
		case SOUND_PED_HIT:
		case SOUND_PED_LAND: break;
		default: return NO_SAMPLE;
		}
	}
	if (ped->m_getUpTimer == -1 || CTimer::m_snTimeInMilliseconds < ped->m_getUpTimer) {
		switch (sound) {
		case SOUND_PED_DAMAGE:
		case SOUND_PED_HIT:
		case SOUND_PED_LAND: break;
		default: return NO_SAMPLE;
		}
	}
	if (ped->IsPlayer())
		return GetPlayerTalkSfx(ped, sound);
	if (ped->m_nVoice != -1) {
		if (ped->m_nVoice != 0 && ped->CharCreatedBy == MISSION_CHAR)
			return GetCharacterTalkSfx(ped, sound);
	}
	uint32 sfx = PedTalk.GetTalkSfx(ped, sound);
	if (sfx != NO_SAMPLE)
		return sfx;
	int32 variant;
	switch (ped->GetModelIndex()) {
	case 0: return GetPlayerTalkSfx(ped, sound);
	case 76: return GetGenericFemaleTalkSfx(ped, sound);
	case 95: return PedTalk.GetModel95TalkSfx(ped, sound);
	case 96: return PedTalk.GetModel96TalkSfx(ped, sound);
	case 144: return PedTalk.GetModel144TalkSfx(ped, sound);
	case 145: return PedTalk.GetModel145TalkSfx(ped, sound);
	case 139:
	case 140:
	case 141: return PedTalk.GetModel138TalkSfx(ped, sound);
	case 125:
	case 126: return PedTalk.GetModel124TalkSfx(ped, sound);
	case 8: {
		variant = m_sQueueSample.m_nEntityIndex % 5;
		switch (variant) {
		case 0: return PedTalk.GetModel8ATalkSfx(ped, sound);
		case 1: return PedTalk.GetModel8BTalkSfx(ped, sound);
		case 2: return PedTalk.GetModel8CTalkSfx(ped, sound);
		case 3: return PedTalk.GetModel8DTalkSfx(ped, sound);
		case 4: return PedTalk.GetModel8ETalkSfx(ped, sound);
		default: return NO_SAMPLE;
		}
	}
	case 9: {
		variant = m_sQueueSample.m_nEntityIndex % 2;
		switch (variant) {
		case 0: return PedTalk.GetModel9ATalkSfx(ped, sound);
		case 1: return PedTalk.GetModel9BTalkSfx(ped, sound);
		default: return NO_SAMPLE;
		}
	}
	case 12: {
		variant = m_sQueueSample.m_nEntityIndex % 2;
		switch (variant) {
		case 0: return PedTalk.GetModel12ATalkSfx(ped, sound);
		case 1: return PedTalk.GetModel12BTalkSfx(ped, sound);
		default: return NO_SAMPLE;
		}
	}
	case 133: {
		variant = m_sQueueSample.m_nEntityIndex % 2;
		switch (variant) {
		case 0: return PedTalk.GetModel133ATalkSfx(ped, sound);
		case 1: return PedTalk.GetModel133BTalkSfx(ped, sound);
		default: return NO_SAMPLE;
		}
	}
	case 150: {
		variant = m_sQueueSample.m_nEntityIndex % 2;
		switch (variant) {
		case 0: return PedTalk.GetModel150ATalkSfx(ped, sound);
		case 1: return PedTalk.GetModel150BTalkSfx(ped, sound);
		default: return NO_SAMPLE;
		}
	}
	case 152: {
		variant = m_sQueueSample.m_nEntityIndex % 4;
		switch (variant) {
		case 0: return PedTalk.GetModel152ATalkSfx(ped, sound);
		case 1: return PedTalk.GetModel152BTalkSfx(ped, sound);
		case 2: return PedTalk.GetModel152CTalkSfx(ped, sound);
		case 3: return PedTalk.GetModel152DTalkSfx(ped, sound);
		default: return NO_SAMPLE;
		}
	}
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
}

uint32
cAudioManager::GetPlayerTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	if (m_bIsPlayerShutUp)
		return NO_SAMPLE;
	if (sound == SOUND_PED_ATTACK) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound == SOUND_PED_ON_FIRE) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 8)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound == SOUND_PED_SOLICIT) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound == SOUND_PED_CAR_JACKING) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound == SOUND_PED_CAR_JACKED) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 2)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound >= SOUND_PED_CRASH_VEHICLE && sound <= SOUND_PED_ANNOYED_DRIVER) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound == SOUND_PED_PLAYER_FARFROMCOPS) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound == SOUND_PED_BURNING) {
		GetPhrase(sfx, ped->m_lastComment, 3279, 19);
		return sfx;
	}
	switch (m_bPlayerStatusComments) {
	case 0:
		switch (m_nPlayerMood) {
		case PLAYER_MOOD_PISSED_OFF: return PedTalk.GetPlayerPissedOff0TalkSfx(ped, sound);
		case PLAYER_MOOD_ANGRY: return PedTalk.GetPlayerAngry0TalkSfx(ped, sound);
		case PLAYER_MOOD_WISECRACKING: return PedTalk.GetPlayerWisecracking0TalkSfx(ped, sound);
		case PLAYER_MOOD_CALM:
		default: return PedTalk.GetPlayerCalm0TalkSfx(ped, sound);
		}
	case 1:
		switch (m_nPlayerMood) {
		case PLAYER_MOOD_PISSED_OFF: return PedTalk.GetPlayerPissedOff1TalkSfx(ped, sound);
		case PLAYER_MOOD_ANGRY: return PedTalk.GetPlayerAngry1TalkSfx(ped, sound);
		case PLAYER_MOOD_WISECRACKING: return PedTalk.GetPlayerWisecracking1TalkSfx(ped, sound);
		case PLAYER_MOOD_CALM:
		default: return PedTalk.GetPlayerCalm1TalkSfx(ped, sound);
		}
	case 2:
		switch (m_nPlayerMood) {
		case PLAYER_MOOD_PISSED_OFF: return PedTalk.GetPlayerPissedOff2TalkSfx(ped, sound);
		case PLAYER_MOOD_ANGRY: return PedTalk.GetPlayerAngry2TalkSfx(ped, sound);
		case PLAYER_MOOD_WISECRACKING: return PedTalk.GetPlayerWisecracking2TalkSfx(ped, sound);
		case PLAYER_MOOD_CALM:
		default: return PedTalk.GetPlayerCalm2TalkSfx(ped, sound);
		}
	default: return NO_SAMPLE;
	}
}

uint32
cAudioManager::GetGenericMaleTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	m_bGenericSfx = TRUE;
	switch (sound) {
	case SOUND_PED_BULLET_HIT:
	case SOUND_PED_DEFEND: GetPhrase(sfx, ped->m_lastComment, 2544, 51); break;
	case SOUND_PED_DEATH: GetPhrase(sfx, ped->m_lastComment, 2516, 28); break;
	case SOUND_PED_BURNING: GetPhrase(sfx, ped->m_lastComment, 2595, 21); break;
	case SOUND_PED_FLEE_SPRINT: GetPhrase(sfx, ped->m_lastComment, 2616, 23); break;
	default: return NO_SAMPLE;
	}
	return sfx;
}

uint32
cAudioManager::GetGenericFemaleTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	m_bGenericSfx = TRUE;
	switch (sound) {
	case SOUND_PED_BULLET_HIT:
	case SOUND_PED_DEFEND: GetPhrase(sfx, ped->m_lastComment, 1517, 34); break;
	case SOUND_PED_DEATH: GetPhrase(sfx, ped->m_lastComment, 1501, 16); break;
	case SOUND_PED_BURNING: GetPhrase(sfx, ped->m_lastComment, 1551, 11); break;
	case SOUND_PED_FLEE_SPRINT: GetPhrase(sfx, ped->m_lastComment, 1562, 13); break;
	case SOUND_PED_PLAYER_BEFORESEX: GetPhrase(sfx, ped->m_lastComment, 1575, 11); break;
	default: return NO_SAMPLE;
	}
	return sfx;
}

uint32
cAudioManager::GetCharacterTalkSfx(CPed *ped, uint16 sound)
{
	switch (ped->m_nVoice) {
	case 1: return NO_SAMPLE;
	case 2: return PedTalk.GetCharacter2TalkSfx(ped, sound);
	case 3: return PedTalk.GetCharacter3TalkSfx(ped, sound);
	case 4: return PedTalk.GetCharacter4TalkSfx(ped, sound);
	case 5: return PedTalk.GetCharacter5TalkSfx(ped, sound);
	case 6: return PedTalk.GetCharacter6TalkSfx(ped, sound);
	case 7: return PedTalk.GetCharacter7TalkSfx(ped, sound);
	case 8: return PedTalk.GetCharacter8TalkSfx(ped, sound);
	case 9: return PedTalk.GetCharacter9TalkSfx(ped, sound);
	case 10: return PedTalk.GetCharacter10TalkSfx(ped, sound);
	case 11: return PedTalk.GetCharacter11TalkSfx(ped, sound);
	case 12: return PedTalk.GetCharacter12TalkSfx(ped, sound);
	case 13: return PedTalk.GetCharacter13TalkSfx(ped, sound);
	case 14: return PedTalk.GetCharacter14TalkSfx(ped, sound);
	case 15: return PedTalk.GetCharacter15TalkSfx(ped, sound);
	case 16: return PedTalk.GetCharacter16TalkSfx(ped, sound);
	case 17: return PedTalk.GetCharacter17TalkSfx(ped, sound);
	case 18: return PedTalk.GetCharacter18TalkSfx(ped, sound);
	case 19: return PedTalk.GetCharacter19TalkSfx(ped, sound);
	case 20: return PedTalk.GetCharacter20TalkSfx(ped, sound);
	case 21: return PedTalk.GetCharacter21TalkSfx(ped, sound);
	case 22: return PedTalk.GetCharacter22TalkSfx(ped, sound);
	case 23: return PedTalk.GetCharacter23TalkSfx(ped, sound);
	case 24: return PedTalk.GetCharacter24TalkSfx(ped, sound);
	case 25: return PedTalk.GetCharacter25TalkSfx(ped, sound);
	case 26: return PedTalk.GetCharacter26TalkSfx(ped, sound);
	case 27: return PedTalk.GetCharacter27TalkSfx(ped, sound);
	case 28: return PedTalk.GetCharacter28TalkSfx(ped, sound);
	case 29: return PedTalk.GetCharacter29TalkSfx(ped, sound);
	} // no return value for other numbers in the original either
	PC_ONLY(return 0;)
}

void
cAudioManager::GetPhrase(uint32 &phrase, uint32 &prevPhrase, uint32 sample, uint32 maxOffset)
{
	if (maxOffset == 0)
		phrase = NO_SAMPLE;
	else {
		phrase = sample + m_anRandomTable[m_sQueueSample.m_nEntityIndex & 3] % maxOffset;
		if (phrase == prevPhrase && ++phrase >= sample + maxOffset)
			phrase = sample;
	}
	prevPhrase = phrase;
}
