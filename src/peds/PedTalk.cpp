// cPedTalk: comments of the pedestrians, one function for each model or character. The numbers are samples: first one
// and count
#include "tostring.h"
#include "audiomanager.h"
#include "ped.h"
#include "pedtalk.h"

uint32
cPedTalk::GetTalkSfx(CPed *ped, uint16 sound)
{
	switch (ped->GetModelIndex()) {
	case 120: return GetModel120TalkSfx(ped, sound);
	case 121: return GetModel121TalkSfx(ped, sound);
	case 97: return GetModel97TalkSfx(ped, sound);
	case 98: return GetModel98TalkSfx(ped, sound);
	case 122: return GetModel122TalkSfx(ped, sound);
	case 47: return GetModel47TalkSfx(ped, sound);
	case 43: return GetModel43TalkSfx(ped, sound);
	case 39: return GetModel39TalkSfx(ped, sound);
	case 51: return GetModel51TalkSfx(ped, sound);
	case 45: return GetModel45TalkSfx(ped, sound);
	case 50: return GetModel50TalkSfx(ped, sound);
	case 42: return GetModel42TalkSfx(ped, sound);
	case 38: return GetModel38TalkSfx(ped, sound);
	case 101: return GetModel101TalkSfx(ped, sound);
	case 119: return GetModel119TalkSfx(ped, sound);
	case 48: return GetModel48TalkSfx(ped, sound);
	case 36: return GetModel36TalkSfx(ped, sound);
	case 41: return GetModel41TalkSfx(ped, sound);
	case 52: return GetModel52TalkSfx(ped, sound);
	case 54: return GetModel54TalkSfx(ped, sound);
	case 46: return GetModel46TalkSfx(ped, sound);
	case 49: return GetModel49TalkSfx(ped, sound);
	case 37: return GetModel37TalkSfx(ped, sound);
	case 53: return GetModel53TalkSfx(ped, sound);
	case 44: return GetModel44TalkSfx(ped, sound);
	case 40: return GetModel40TalkSfx(ped, sound);
	case 93: return GetModel93TalkSfx(ped, sound);
	case 94: return GetModel94TalkSfx(ped, sound);
	case 91: return GetModel91TalkSfx(ped, sound);
	case 92: return GetModel92TalkSfx(ped, sound);
	case 128: return GetModel128TalkSfx(ped, sound);
	case 109: return GetModel109TalkSfx(ped, sound);
	case 110: return GetModel110TalkSfx(ped, sound);
	case 13: return GetModel13TalkSfx(ped, sound);
	case 124: return GetModel124TalkSfx(ped, sound);
	case 111: return GetModel111TalkSfx(ped, sound);
	case 112: return GetModel112TalkSfx(ped, sound);
	case 25: return GetModel25TalkSfx(ped, sound);
	case 21: return GetModel21TalkSfx(ped, sound);
	case 17: return GetModel17TalkSfx(ped, sound);
	case 32: return GetModel32TalkSfx(ped, sound);
	case 24: return GetModel24TalkSfx(ped, sound);
	case 28: return GetModel28TalkSfx(ped, sound);
	case 30: return GetModel30TalkSfx(ped, sound);
	case 29: return GetModel29TalkSfx(ped, sound);
	case 31: return GetModel31TalkSfx(ped, sound);
	case 20: return GetModel20TalkSfx(ped, sound);
	case 16: return GetModel16TalkSfx(ped, sound);
	case 107: return GetModel107TalkSfx(ped, sound);
	case 108: return GetModel108TalkSfx(ped, sound);
	case 27: return GetModel27TalkSfx(ped, sound);
	case 35: return GetModel35TalkSfx(ped, sound);
	case 23: return GetModel23TalkSfx(ped, sound);
	case 19: return GetModel19TalkSfx(ped, sound);
	case 33: return GetModel33TalkSfx(ped, sound);
	case 34: return GetModel34TalkSfx(ped, sound);
	case 26: return GetModel26TalkSfx(ped, sound);
	case 22: return GetModel22TalkSfx(ped, sound);
	case 18: return GetModel18TalkSfx(ped, sound);
	case 135: return GetModel135TalkSfx(ped, sound);
	case 87: return GetModel87TalkSfx(ped, sound);
	case 88: return GetModel88TalkSfx(ped, sound);
	case 138: return GetModel138TalkSfx(ped, sound);
	case 89: return GetModel89TalkSfx(ped, sound);
	case 90: return GetModel90TalkSfx(ped, sound);
	case 142: return GetModel142TalkSfx(ped, sound);
	case 103: return GetModel103TalkSfx(ped, sound);
	case 104: return GetModel104TalkSfx(ped, sound);
	case 143: return GetModel143TalkSfx(ped, sound);
	case 113: return GetModel113TalkSfx(ped, sound);
	case 114: return GetModel114TalkSfx(ped, sound);
	case 147: return GetModel147TalkSfx(ped, sound);
	case 146: return GetModel146TalkSfx(ped, sound);
	case 149: return GetModel149TalkSfx(ped, sound);
	case 148: return GetModel148TalkSfx(ped, sound);
	case 99: return GetModel99TalkSfx(ped, sound);
	case 100: return GetModel100TalkSfx(ped, sound);
	case 10012: return GetCharacter19TalkSfx(ped, sound);
	case 10013: return GetCharacter20TalkSfx(ped, sound);
	case 10014: return GetCharacter21TalkSfx(ped, sound);
	case 10015: return GetCharacter22TalkSfx(ped, sound);
	case 153: return GetModel153TalkSfx(ped, sound);
	case 10008: return GetPlayerAngry0TalkSfx(ped, sound);
	case 10009: return GetPlayerCalm0TalkSfx(ped, sound);
	case 10010: return GetPlayerPissedOff0TalkSfx(ped, sound);
	case 10011: return GetPlayerWisecracking0TalkSfx(ped, sound);
	case 10004: return GetPlayerAngry2TalkSfx(ped, sound);
	case 10005: return GetPlayerCalm2TalkSfx(ped, sound);
	case 10006: return GetPlayerPissedOff2TalkSfx(ped, sound);
	case 10007: return GetPlayerWisecracking2TalkSfx(ped, sound);
	case 10000: return GetPlayerAngry1TalkSfx(ped, sound);
	case 10001: return GetPlayerCalm1TalkSfx(ped, sound);
	case 10002: return GetPlayerPissedOff1TalkSfx(ped, sound);
	case 10003: return GetPlayerWisecracking1TalkSfx(ped, sound);
	case 66: return GetModel66TalkSfx(ped, sound);
	case 69: return GetModel69TalkSfx(ped, sound);
	case 61: return GetModel61TalkSfx(ped, sound);
	case 86: return GetModel86TalkSfx(ped, sound);
	case 57: return GetModel57TalkSfx(ped, sound);
	case 77: return GetModel77TalkSfx(ped, sound);
	case 64: return GetModel64TalkSfx(ped, sound);
	case 73: return GetModel73TalkSfx(ped, sound);
	case 81: return GetModel81TalkSfx(ped, sound);
	case 71: return GetModel71TalkSfx(ped, sound);
	case 60: return GetModel60TalkSfx(ped, sound);
	case 85: return GetModel85TalkSfx(ped, sound);
	case 83: return GetModel83TalkSfx(ped, sound);
	case 56: return GetModel56TalkSfx(ped, sound);
	case 14: return GetModel14TalkSfx(ped, sound);
	case 67: return GetModel67TalkSfx(ped, sound);
	case 75: return GetModel75TalkSfx(ped, sound);
	case 80: return GetModel80TalkSfx(ped, sound);
	case 70: return GetModel70TalkSfx(ped, sound);
	case 63: return GetModel63TalkSfx(ped, sound);
	case 59: return GetModel59TalkSfx(ped, sound);
	case 78: return GetModel78TalkSfx(ped, sound);
	case 65: return GetModel65TalkSfx(ped, sound);
	case 74: return GetModel74TalkSfx(ped, sound);
	case 55: return GetModel55TalkSfx(ped, sound);
	case 68: return GetModel68TalkSfx(ped, sound);
	case 82: return GetModel82TalkSfx(ped, sound);
	case 72: return GetModel72TalkSfx(ped, sound);
	case 79: return GetModel79TalkSfx(ped, sound);
	case 62: return GetModel62TalkSfx(ped, sound);
	case 84: return GetModel84TalkSfx(ped, sound);
	case 58: return GetModel58TalkSfx(ped, sound);
	case 10016: return GetCharacter29TalkSfx(ped, sound);
	default: return NO_SAMPLE;
	}
}

uint32
cPedTalk::GetModel120TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 299, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 296, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 293, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 302, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel121TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 310, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 307, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 305, 2); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::unk_158F68(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ARREST_COP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 365, 2); break;
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 390, 6); break;
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 381, 3); break;
	case SOUND_PED_COP_LITTLECOPSAROUND: AudioManager.GetPhrase(sfx, ped->m_lastComment, 370, 6); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 378, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 376, 2); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 367, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel97TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 331, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 333, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 325, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 321, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 319, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 323, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 336, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 312, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 315, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 328, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel98TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 356, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 358, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 350, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 346, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 344, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 348, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 363, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 337, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 340, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 353, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel122TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 401, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 398, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 396, 2); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 403, 2); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel47TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 424, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 426, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 418, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 414, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 412, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 416, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 429, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 405, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 408, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 421, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel43TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 448, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 450, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 443, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 439, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 437, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 441, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 453, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 430, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 433, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 446, 2); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel39TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 473, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 475, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 467, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 463, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 461, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 465, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 478, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 454, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 457, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 470, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel51TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 497, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 499, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 492, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 488, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 486, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 490, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 502, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 479, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 482, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 495, 2); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel45TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 522, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 524, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 516, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 512, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 510, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 514, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 527, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 503, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 506, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 519, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel50TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 546, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 548, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 541, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 537, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 535, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 539, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 551, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 528, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 531, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 544, 2); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel42TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 571, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 573, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 565, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 561, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 559, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 563, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 576, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 552, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 555, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 568, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel38TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 595, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 597, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 590, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 586, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 584, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 588, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 600, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 577, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 580, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 593, 2); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel101TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 622, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 624, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 616, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 612, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 609, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 614, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 627, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 601, 4); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 605, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 619, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::unk_15A188(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 646, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 648, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 640, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 636, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 634, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 638, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 651, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 628, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 631, 3); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 643, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::unk_15A2F0(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 668, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 670, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 665, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 661, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 659, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 663, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 673, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 652, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 655, 4); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel119TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ARREST_COP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 698, 2); break;
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 716, 6); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 711, 2); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 709, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 703, 6); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 700, 3); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 713, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel48TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 741, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 743, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 735, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 731, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 729, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 733, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 746, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 722, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 725, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 738, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel36TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 766, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 768, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 760, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 756, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 754, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 758, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 771, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 747, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 750, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 763, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel41TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 791, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 793, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 785, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 781, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 779, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 783, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 796, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 772, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 775, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 788, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel52TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 816, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 818, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 810, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 806, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 804, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 808, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 821, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 797, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 800, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 813, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel54TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 840, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 842, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 834, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 830, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 828, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 832, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 845, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 822, 2); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 824, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 837, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel46TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 865, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 867, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 859, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 855, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 853, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 857, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 870, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 846, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 849, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 862, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel49TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 890, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 892, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 884, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 880, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 878, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 882, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 895, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 871, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 874, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 887, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel37TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 915, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 917, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 909, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 905, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 903, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 907, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 920, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 896, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 899, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 912, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel53TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 940, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 942, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 934, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 930, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 928, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 932, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 945, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 921, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 924, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 937, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel44TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 965, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 967, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 959, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 955, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 953, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 957, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 970, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 946, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 949, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 962, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel40TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 990, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 992, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 984, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 980, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 978, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 982, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 995, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 971, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 974, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 987, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter2TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1002, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 999, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 996, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1005, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel93TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1051, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1053, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1044, 4); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1040, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1038, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1042, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1056, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1031, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1034, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1048, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel94TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1076, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1078, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1070, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1066, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1064, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1068, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1081, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1057, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1060, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1073, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter3TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1088, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1085, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1082, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1091, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel8ATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ARREST_COP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1106, 2); break;
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1125, 6); break;
	case SOUND_PED_COP_LITTLECOPSAROUND: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1111, 6); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1119, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1117, 2); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1108, 3); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1122, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::unk_15BB68(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ARREST_COP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1131, 1); break;
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1151, 6); break;
	case SOUND_PED_COP_LITTLECOPSAROUND: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1136, 6); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1144, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1142, 2); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1133, 3); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1147, 4); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel8BTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ARREST_COP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1157, 2); break;
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1175, 6); break;
	case SOUND_PED_COP_LITTLECOPSAROUND: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1162, 6); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1170, 2); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1168, 2); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1159, 3); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1172, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel8CTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ARREST_COP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1181, 2); break;
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1200, 7); break;
	case SOUND_PED_COP_LITTLECOPSAROUND: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1186, 6); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1194, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1192, 2); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1183, 3); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1197, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel8DTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ARREST_COP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1207, 2); break;
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1226, 6); break;
	case SOUND_PED_COP_LITTLECOPSAROUND: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1212, 6); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1220, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1218, 2); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1209, 3); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1223, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel8ETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ARREST_COP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1232, 2); break;
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1251, 6); break;
	case SOUND_PED_COP_LITTLECOPSAROUND: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1237, 6); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1245, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1243, 2); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1234, 3); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1248, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel91TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1301, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1303, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1296, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1292, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1289, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1294, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1306, 2); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1281, 4); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1285, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1299, 2); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel92TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1328, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1330, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1322, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1317, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1315, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1319, 3); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1333, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1308, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1311, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1325, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter4TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1340, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1337, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1334, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1343, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter5TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1352, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1349, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1346, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1355, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel128TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1432, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1360, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1358, 2); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1434, 2); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel109TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1380, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1382, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1374, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1370, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1367, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1372, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1385, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1362, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1365, 2); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1377, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel110TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1402, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1404, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1396, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1392, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1390, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1394, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1407, 1); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1386, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1399, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter6TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1442, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1439, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1436, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1445, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter7TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1454, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1451, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1448, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1457, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter8TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1466, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1463, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1460, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1469, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter9TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1494, 5); break;
	case SOUND_PED_LEAVE_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1499, 2); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel13TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1602, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1604, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1596, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1591, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1589, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1593, 3); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1607, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1586, 3); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1599, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel124TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1612, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1610, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1608, 2); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1614, 2); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel111TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1635, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1637, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1629, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1625, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1623, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1627, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1640, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1616, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1619, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1632, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel112TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1662, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1664, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1656, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1652, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1649, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1654, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1667, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1641, 4); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1645, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1659, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter10TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1698, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1695, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1692, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1701, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter11TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1710, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1707, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1704, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1713, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::unk_15D340(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1723, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1718, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1716, 2); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1725, 2); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1720, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter12TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1735, 6); break;
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1730, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1727, 3); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1733, 2); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel25TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1760, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1762, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1754, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1750, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1748, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1752, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1765, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1741, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1744, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1757, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel21TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1782, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1784, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1779, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1775, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1773, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1777, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1787, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1766, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1769, 4); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel17TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1806, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1808, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1801, 2); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1797, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1795, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1799, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1811, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1788, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1791, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1803, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel32TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1831, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1833, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1825, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1821, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1819, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1823, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1836, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1812, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1815, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1828, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel24TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1856, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1858, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1850, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1846, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1844, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1848, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1861, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1837, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1840, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1853, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel28TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1881, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1883, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1875, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1871, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1869, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1873, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1886, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1862, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1865, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1878, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel30TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1907, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1909, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1901, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1897, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1894, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1899, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1912, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1887, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1890, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1904, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel29TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1931, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1933, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1926, 2); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1922, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1920, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1924, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1936, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1913, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1916, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1928, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel31TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1956, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1958, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1950, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1946, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1944, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1948, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1961, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1937, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1940, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1953, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel20TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1981, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1983, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1975, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1971, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1969, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1973, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1986, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1962, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1965, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1978, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel16TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2006, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2008, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2000, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1996, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1994, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1998, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2011, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1987, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 1990, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2003, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel107TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2031, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2033, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2025, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2021, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2019, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2023, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2036, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2012, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2015, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2028, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel108TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2053, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2055, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2050, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2046, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2044, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2048, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2058, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2037, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2040, 4); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter13TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2065, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2062, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2059, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2068, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel133ATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2077, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2074, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2071, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2080, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel133BTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2089, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2086, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2083, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2091, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel27TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2113, 3); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2116, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2107, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2103, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2101, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2105, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2119, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2094, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2097, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2110, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel35TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2139, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2141, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2133, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2129, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2127, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2131, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2144, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2120, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2123, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2136, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel23TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2165, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2167, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2158, 4); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2154, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2152, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2156, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2169, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2145, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2148, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2162, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel19TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2189, 3); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2192, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2183, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2179, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2177, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2181, 2); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2170, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2173, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2186, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel33TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2214, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2216, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2208, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2204, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2202, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2206, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2218, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2195, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2198, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2211, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel34TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2238, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2240, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2232, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2228, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2226, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2230, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2243, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2219, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2222, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2235, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel26TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2263, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2265, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2257, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2253, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2251, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2255, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2268, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2244, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2247, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2260, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel22TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2289, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2291, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2283, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2278, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2276, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2281, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2294, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2269, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2272, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2286, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel18TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2314, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2316, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2308, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2304, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2302, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2306, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2319, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2295, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2298, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2311, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter14TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2326, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2323, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2320, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2329, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel135TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2372, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2370, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2368, 2); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2374, 1); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter15TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2381, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2378, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2375, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2384, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter16TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2393, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2390, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2387, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2396, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel87TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2418, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2420, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2412, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2408, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2406, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2410, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2422, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2399, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2402, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2415, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel88TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2442, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2444, 4); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2436, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2432, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2430, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2434, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2448, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2423, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2426, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2439, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel138TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2462, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2460, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2458, 2); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2464, 2); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel89TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2485, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2487, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2479, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2475, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2473, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2477, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2490, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2466, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2469, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2482, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel90TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2510, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2512, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2504, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2500, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2498, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2502, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2515, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2491, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2494, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2507, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel142TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2692, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2690, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2688, 2); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2694, 2); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel103TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2658, 3); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2661, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2652, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2648, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2646, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2650, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2664, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2639, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2642, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2655, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel104TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2684, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2678, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2674, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2672, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2676, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2687, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2665, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2668, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2681, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel143TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2702, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2699, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2696, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2705, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel113TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2727, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2729, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2721, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2717, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2715, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2719, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2732, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2708, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2711, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2724, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel114TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2752, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2754, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2746, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2742, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2740, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2744, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2757, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2733, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2736, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2749, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel12ATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HEALING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2790, 4); break;
	case SOUND_PED_LEAVE_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2786, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2783, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel12BTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HEALING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2798, 4); break;
	case SOUND_PED_LEAVE_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2794, 4); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter17TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2808, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2805, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2802, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2811, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel147TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2818, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2816, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2814, 2); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2820, 2); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel146TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2826, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2824, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2822, 2); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2828, 2); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel149TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2834, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2832, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2830, 2); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2844, 2); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel148TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2840, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2838, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2836, 2); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2842, 2); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter18TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2852, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2849, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2846, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2854, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel99TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2876, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2878, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2870, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2866, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2864, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2868, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2881, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2857, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2860, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2873, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel100TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2901, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2903, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2895, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2891, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2889, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2893, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2906, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2882, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2885, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2898, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter19TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2907, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter20TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2910, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter21TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2913, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter22TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2916, 5); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel95TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2927, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2924, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2921, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2930, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel96TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2939, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2936, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2933, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2942, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel152ATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2951, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2948, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2945, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2954, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel152BTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2963, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2960, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2957, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2966, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel152CTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2975, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2972, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2969, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2978, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel152DTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2987, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2984, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2981, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2990, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel144TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2999, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2996, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 2993, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3002, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel145TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3011, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3008, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3005, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3014, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::unk_1619F8(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3036, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3038, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3030, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3026, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3024, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3028, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3041, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3017, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3020, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3033, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::unk_161B70(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3061, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3063, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3055, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3051, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3049, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3053, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3066, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3042, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3045, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3058, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter23TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3073, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3070, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3067, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3076, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter24TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3085, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3082, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3079, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3088, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel9ATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_COP_HELIPILOTPHRASE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3094, 2); break;
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3096, 5); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3091, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel9BTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_COP_HELIPILOTPHRASE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3104, 2); break;
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3106, 5); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3101, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel150ATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3117, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3114, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3111, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3120, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel150BTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3129, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3126, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3123, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3132, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter25TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3141, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3138, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3135, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3144, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter26TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3153, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3150, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3147, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3156, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel153TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3164, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3162, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3159, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3166, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetPlayerAngry0TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3396, 13); break;
	case SOUND_PED_COP_LITTLECOPSAROUND: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3331, 10); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3351, 8); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3359, 3); break;
	case SOUND_PED_CAR_JACKING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3362, 8); break;
	case SOUND_PED_PLAYER_BEFORESEX: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3393, 3); break;
	case SOUND_PED_PLAYER_FARFROMCOPS: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3331, 10); break;
	case SOUND_PED_PLAYER_REACTTOCOP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3326, 5); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3341, 10); break;
	case SOUND_PED_AIMING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3381, 12); break;
	case SOUND_PED_SOLICIT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3378, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetPlayerCalm0TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3474, 10); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3431, 8); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3439, 3); break;
	case SOUND_PED_CAR_JACKING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3442, 8); break;
	case SOUND_PED_PLAYER_BEFORESEX: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3471, 3); break;
	case SOUND_PED_COP_LITTLECOPSAROUND:
	case SOUND_PED_PLAYER_FARFROMCOPS: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3414, 8); break;
	case SOUND_PED_PLAYER_REACTTOCOP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3409, 5); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3422, 9); break;
	case SOUND_PED_AIMING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3461, 10); break;
	case SOUND_PED_SOLICIT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3458, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetPlayerPissedOff0TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3544, 13); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3508, 5); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3513, 3); break;
	case SOUND_PED_CAR_JACKING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3516, 8); break;
	case SOUND_PED_COP_LITTLECOPSAROUND:
	case SOUND_PED_PLAYER_FARFROMCOPS: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3489, 9); break;
	case SOUND_PED_PLAYER_REACTTOCOP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3484, 5); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3498, 10); break;
	case SOUND_PED_AIMING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3534, 10); break;
	case SOUND_PED_SOLICIT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3532, 2); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetPlayerWisecracking0TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3601, 9); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3563, 8); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3571, 3); break;
	case SOUND_PED_CAR_JACKING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3574, 8); break;
	case SOUND_PED_PLAYER_BEFORESEX: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3598, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3557, 6); break;
	case SOUND_PED_AIMING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3590, 8); break;
	case SOUND_PED_SOLICIT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3587, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetPlayerAngry2TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3781, 35); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3662, 12); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3674, 12); break;
	case SOUND_PED_CAR_JACKING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3686, 25); break;
	case SOUND_PED_PLAYER_BEFORESEX: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3771, 10); break;
	case SOUND_PED_COP_LITTLECOPSAROUND:
	case SOUND_PED_PLAYER_FARFROMCOPS: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3618, 19); break;
	case SOUND_PED_PLAYER_REACTTOCOP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3610, 8); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3637, 25); break;
	case SOUND_PED_AIMING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3741, 30); break;
	case SOUND_PED_SOLICIT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3733, 8); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetPlayerCalm2TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4001, 35); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3867, 19); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3886, 15); break;
	case SOUND_PED_CAR_JACKING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3901, 30); break;
	case SOUND_PED_PLAYER_BEFORESEX: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3991, 10); break;
	case SOUND_PED_COP_LITTLECOPSAROUND:
	case SOUND_PED_PLAYER_FARFROMCOPS: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3824, 18); break;
	case SOUND_PED_PLAYER_REACTTOCOP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3816, 8); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3842, 25); break;
	case SOUND_PED_AIMING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3956, 35); break;
	case SOUND_PED_SOLICIT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 3948, 8); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetPlayerPissedOff2TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4160, 35); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4085, 10); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4095, 10); break;
	case SOUND_PED_CAR_JACKING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4105, 20); break;
	case SOUND_PED_COP_LITTLECOPSAROUND:
	case SOUND_PED_PLAYER_FARFROMCOPS: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4042, 24); break;
	case SOUND_PED_PLAYER_REACTTOCOP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4036, 6); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4066, 19); break;
	case SOUND_PED_AIMING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4130, 30); break;
	case SOUND_PED_SOLICIT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4125, 5); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetPlayerWisecracking2TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4286, 15); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4213, 10); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4223, 8); break;
	case SOUND_PED_CAR_JACKING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4231, 12); break;
	case SOUND_PED_PLAYER_BEFORESEX: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4278, 8); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4195, 18); break;
	case SOUND_PED_AIMING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4263, 15); break;
	case SOUND_PED_SOLICIT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4258, 5); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetPlayerAngry1TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4456, 38); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4344, 12); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4356, 13); break;
	case SOUND_PED_CAR_JACKING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4369, 23); break;
	case SOUND_PED_PLAYER_BEFORESEX: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4444, 12); break;
	case SOUND_PED_COP_LITTLECOPSAROUND:
	case SOUND_PED_PLAYER_FARFROMCOPS: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4309, 17); break;
	case SOUND_PED_PLAYER_REACTTOCOP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4301, 8); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4326, 18); break;
	case SOUND_PED_AIMING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4415, 29); break;
	case SOUND_PED_SOLICIT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4408, 7); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetPlayerCalm1TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4662, 31); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4537, 16); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4553, 15); break;
	case SOUND_PED_CAR_JACKING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4568, 30); break;
	case SOUND_PED_PLAYER_BEFORESEX: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4650, 12); break;
	case SOUND_PED_COP_LITTLECOPSAROUND:
	case SOUND_PED_PLAYER_FARFROMCOPS: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4501, 15); break;
	case SOUND_PED_PLAYER_REACTTOCOP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4494, 7); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4516, 21); break;
	case SOUND_PED_AIMING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4622, 28); break;
	case SOUND_PED_SOLICIT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4615, 7); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetPlayerPissedOff1TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4802, 32); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4733, 9); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4742, 8); break;
	case SOUND_PED_CAR_JACKING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4750, 17); break;
	case SOUND_PED_COP_LITTLECOPSAROUND:
	case SOUND_PED_PLAYER_FARFROMCOPS: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4699, 19); break;
	case SOUND_PED_PLAYER_REACTTOCOP: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4693, 6); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4718, 15); break;
	case SOUND_PED_AIMING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4772, 30); break;
	case SOUND_PED_SOLICIT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4767, 5); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetPlayerWisecracking1TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ON_FIRE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4918, 15); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4848, 10); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4858, 8); break;
	case SOUND_PED_CAR_JACKING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4866, 16); break;
	case SOUND_PED_PLAYER_BEFORESEX: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4909, 9); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4834, 14); break;
	case SOUND_PED_AIMING: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4899, 10); break;
	case SOUND_PED_SOLICIT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4894, 5); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter27TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4939, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4936, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4933, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4942, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel66TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4965, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4967, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4959, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4955, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4953, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4957, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4970, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4945, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4948, 5); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4962, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel69TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4990, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4992, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4984, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4980, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4978, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4982, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4995, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4971, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4974, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4987, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel61TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5015, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5017, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5009, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5005, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5003, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5007, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5020, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4996, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 4999, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5012, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel86TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5040, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5042, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5034, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5030, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5028, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5032, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5045, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5021, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5024, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5037, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel57TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5065, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5067, 2); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5059, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5055, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5053, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5057, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5069, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5046, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5049, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5062, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel77TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5089, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5091, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5083, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5079, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5077, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5081, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5094, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5070, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5073, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5086, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel64TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5114, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5116, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5108, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5104, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5102, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5106, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5119, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5095, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5098, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5111, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel73TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5139, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5141, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5133, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5129, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5127, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5131, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5144, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5120, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5123, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5136, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel81TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5164, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5166, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5158, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5154, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5152, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5156, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5169, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5145, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5148, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5161, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel71TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5189, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5191, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5183, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5179, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5177, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5181, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5194, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5170, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5173, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5186, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::unk_164630(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5213, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5215, 4); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5208, 2); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5204, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5202, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5206, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5219, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5195, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5198, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5210, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel60TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5239, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5241, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5233, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5229, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5227, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5231, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5244, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5220, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5223, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5236, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel85TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5264, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5266, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5258, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5254, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5252, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5256, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5269, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5245, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5248, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5261, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel83TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5288, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5290, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5282, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5278, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5276, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5280, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5293, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5270, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5273, 3); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5285, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel56TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5313, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5315, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5307, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5303, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5301, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5305, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5318, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5294, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5297, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5310, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel14TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5339, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5341, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5333, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5328, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5326, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5331, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5344, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5319, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5322, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5336, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel67TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5364, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5366, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5358, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5354, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5352, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5356, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5369, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5345, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5348, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5361, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel75TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5390, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5392, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5384, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5379, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5377, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5382, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5395, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5370, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5373, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5387, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel80TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5415, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5417, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5409, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5405, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5403, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5407, 2); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5396, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5399, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5412, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel70TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5439, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5441, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5433, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5429, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5427, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5431, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5444, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5420, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5423, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5436, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel63TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5464, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5466, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5458, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5454, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5452, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5456, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5469, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5445, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5448, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5461, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel59TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5489, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5491, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5483, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5479, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5477, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5481, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5494, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5470, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5473, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5486, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel78TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5514, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5516, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5508, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5504, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5502, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5506, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5519, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5495, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5498, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5511, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel65TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5539, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5541, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5533, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5529, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5527, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5531, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5544, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5520, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5523, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5536, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel74TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5564, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5566, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5558, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5554, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5552, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5556, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5569, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5545, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5548, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5561, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel55TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5589, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5591, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5583, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5579, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5577, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5581, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5594, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5570, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5573, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5586, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel68TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5614, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5616, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5608, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5604, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5602, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5606, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5619, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5595, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5598, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5611, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::unk_165EF0(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5638, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5640, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5633, 2); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5629, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5627, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5631, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5643, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5620, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5623, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5635, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel82TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5663, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5665, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5657, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5653, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5651, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5655, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5668, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5644, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5647, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5660, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel72TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5688, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5690, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5682, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5678, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5676, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5680, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5693, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5669, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5672, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5685, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel79TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5713, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5715, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5707, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5703, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5701, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5705, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5718, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5694, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5697, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5710, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel62TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5738, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5740, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5732, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5728, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5726, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5730, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5743, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5719, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5722, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5735, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel84TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5763, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5765, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5757, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5753, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5751, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5755, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5768, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5744, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5747, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5760, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetModel58TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5789, 2); break;
	case SOUND_PED_CAR_JACKED: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5791, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5783, 3); break;
	case SOUND_PED_EVADE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5779, 2); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5776, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5781, 2); break;
	case SOUND_PED_CHAT_EVENT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5794, 1); break;
	case SOUND_PED_PED_COLLISION: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5769, 3); break;
	case SOUND_PED_CHAT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5772, 4); break;
	case SOUND_PED_158: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5786, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter29TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5801, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5798, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5795, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5804, 3); break;
	default: return AudioManager.GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cPedTalk::GetCharacter28TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_FLEE_SPRINT: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5813, 3); break;
	case SOUND_PED_ATTACK: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5810, 3); break;
	case SOUND_PED_CRASH_VEHICLE: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5807, 3); break;
	case SOUND_PED_159: AudioManager.GetPhrase(sfx, ped->m_lastComment, 5816, 3); break;
	default: return AudioManager.GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}
