// Commands of the scripts: Audio. See Script.cpp for the table
#include "formats.h"
#include "notext.h"
#include "commands.h"

// D9 ADD_ONE_OFF_SOUND
int32
CRunningScript::CommandAddOneOffSound(int32 command)
{
	float x, y, z;
	cAudioScriptObject *obj;
	CollectParameters(&m_nIp, 4);
	if (ScriptParams[3] == SCRIPT_SOUND_PART_MISSION_COMPLETE)
		DMAudio.PlayFrontEndSound(SOUND_PART_MISSION_COMPLETE, 0);
	else if (ScriptParams[3] == SCRIPT_SOUND_RACE_START_3)
		DMAudio.PlayFrontEndSound(SOUND_RACE_START_3, 0);
	else if (ScriptParams[3] == SCRIPT_SOUND_RACE_START_2)
		DMAudio.PlayFrontEndSound(SOUND_RACE_START_2, 0);
	else if (ScriptParams[3] == SCRIPT_SOUND_RACE_START_1)
		DMAudio.PlayFrontEndSound(SOUND_RACE_START_1, 0);
	else if (ScriptParams[3] == SCRIPT_SOUND_RACE_START_GO)
		DMAudio.PlayFrontEndSound(SOUND_RACE_START_GO, 0);
	else if (ScriptParams[3] == SCRIPT_SOUND_AMMUNATION_BUY_WEAPON)
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_WEAPON_BOUGHT, 0);
	else if (ScriptParams[3] == SCRIPT_SOUND_AMMUNATION_BUY_WEAPON_DENIED)
		DMAudio.PlayFrontEndSound(SOUND_GARAGE_NO_MONEY, 0);
	else if (ScriptParams[3] == SCRIPT_SOUND_IMRAN_ARM_BOMB)
		DMAudio.PlayFrontEndSound(SOUND_AMMUNATION_IMRAN_ARM_BOMB, 0);
	else if (ScriptParams[3] == SCRIPT_SOUND_FRONTEND_SELECT)
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
	else if (ScriptParams[3] == SCRIPT_SOUND_BEEP)
		DMAudio.PlayFrontEndSound(SOUND_BEEP, 0);
	else if (ScriptParams[3] == SCRIPT_SOUND_PAGER)
		DMAudio.PlayFrontEndSound(SOUND_PAGER, 0);
	else {
		obj = new cAudioScriptObject();
		obj->Posn.x = GET_FLOAT_PARAM(0);
		obj->Posn.y = GET_FLOAT_PARAM(1);
		obj->Posn.z = GET_FLOAT_PARAM(2);
		obj->AudioId = ScriptParams[3];
		obj->AudioEntity = AEHANDLE_NONE;
		DMAudio.CreateOneShotScriptObject(obj);
	}
	return 0;
}

// DA ADD_CONTINUOUS_SOUND
int32
CRunningScript::CommandAddContinuousSound(int32 command)
{
	float x, y, z;
	cAudioScriptObject *obj;
	CollectParameters(&m_nIp, 4);
	obj = new cAudioScriptObject();
	obj->Posn.x = GET_FLOAT_PARAM(0);
	obj->Posn.y = GET_FLOAT_PARAM(1);
	obj->Posn.z = GET_FLOAT_PARAM(2);
	obj->AudioId = ScriptParams[3];
	obj->AudioEntity = DMAudio.CreateLoopingScriptObject(obj);
	ScriptParams[0] = CPools::GetAudioScriptObjectPool()->GetIndex(obj);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// DB REMOVE_SOUND
int32
CRunningScript::CommandRemoveSound(int32 command)
{
	cAudioScriptObject *obj;
	CollectParameters(&m_nIp, 1);
	obj = CPools::GetAudioScriptObjectPool()->GetAt(ScriptParams[0]);
	if (obj) {
		DMAudio.DestroyLoopingScriptObject(obj->AudioEntity);
		delete obj;
	} else {
	}
	return 0;
}

// 22B PLAY_MISSION_PASSED_TUNE
int32
CRunningScript::CommandPlayMissionPassedTune(int32 command)
{
	CollectParameters(&m_nIp, 1);
	DMAudio.ChangeMusicMode(0);
	DMAudio.PlayFrontEndTrack(ScriptParams[0] + 109, 0, 1);
	return 0;
}

// 23C POLICE_RADIO_MESSAGE
int32
CRunningScript::CommandPoliceRadioMessage(int32 command)
{
	CollectParameters(&m_nIp, 3);
	DMAudio.PlaySuspectLastSeen(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	return 0;
}

// 257 LOAD_MISSION_AUDIO
int32
CRunningScript::CommandLoadMissionAudio(int32 command)
{
	CollectParameters(&m_nIp, 1);
	int32 slot = ScriptParams[0];
	char *name = GetTextParam();
	DMAudio.PreloadMissionAudio(slot, name);
	return 0;
}

// 413 LOAD_MISSION_AUDIO_WITH_SPEAKER
// name: Sanny Builder library
int32
CRunningScript::CommandLoadMissionEntityAudio(int32 command)
{
	char name[52];
	strncpy(name, GetTextParam(), KEY_LENGTH_IN_SCRIPT);
	char *key = GetTextParam();
	CollectParameters(&m_nIp, 2);
	DMAudio.PreloadMissionAudioWithSpeaker(ScriptParams[0], name, ScriptParams[1], key);
	return 0;
}

// 258 HAS_MISSION_AUDIO_LOADED
int32
CRunningScript::CommandHasMissionAudioLoaded(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(DMAudio.GetMissionAudioLoadingStatus(ScriptParams[0]) == 1);
	return 0;
}

// 259 PLAY_MISSION_AUDIO
int32
CRunningScript::CommandPlayMissionAudio(int32 command)
{
	CollectParameters(&m_nIp, 2);
	DMAudio.PlayLoadedMissionAudio(ScriptParams[0], ScriptParams[1] != 0);
	return 0;
}

// 25A HAS_MISSION_AUDIO_FINISHED
int32
CRunningScript::CommandHasMissionAudioFinished(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(DMAudio.IsMissionAudioSampleFinished(ScriptParams[0]));
	return 0;
}

// 25F SET_MISSION_AUDIO_POSITION
int32
CRunningScript::CommandSetMissionAudioPosition(int32 command)
{
	CollectParameters(&m_nIp, 4);
	DMAudio.SetMissionAudioLocation(ScriptParams[0], GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3));
	return 0;
}

// 4A1 AUDIO_4A1
// name: Sanny Builder library
int32
CRunningScript::CommandGetMissionAudioDuration(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = DMAudio.GetMissionAudioLength(ScriptParams[0]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 284 CLEAR_MISSION_AUDIO
int32
CRunningScript::CommandClearMissionAudio(int32 command)
{
	CollectParameters(&m_nIp, 1);
	DMAudio.ClearMissionAudio(ScriptParams[0]);
	return 0;
}

// 2A0 SET_MUSIC_DOES_FADE
int32
CRunningScript::CommandSetMusicDoesFade(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		TheCamera.m_bIgnoreFadingStuffForMusic = false;
	else
		TheCamera.m_bIgnoreFadingStuffForMusic = true;
	return 0;
}

// 2A1 PLAY_END_OF_GAME_TUNE
int32
CRunningScript::CommandPlayEndOfGameTune(int32 command)
{
	DMAudio.ChangeMusicMode(0);
	DMAudio.PlayFrontEndTrack(109, 1, 1);
	return 0;
}

// 2A2 STOP_END_OF_GAME_TUNE
int32
CRunningScript::CommandStopEndOfGameTune(int32 command)
{
	DMAudio.StopCutSceneMusic();
	DMAudio.ChangeMusicMode(1);
	return 0;
}

// 2AA LOAD_END_OF_GAME_TUNE
int32
CRunningScript::CommandLoadEndOfGameTune(int32 command)
{
	return 0;
}

// 356 PLAY_ANNOUNCEMENT
int32
CRunningScript::CommandPlayAnnouncement(int32 command)
{
	CollectParameters(&m_nIp, 1);
	DMAudio.PlayRadioAnnouncement(ScriptParams[0] + 33);
	return 0;
}

// 402 IS_AUDIO_CHANNEL_PLAYING
// Sanny Builder library: IS_CHANNEL_PLAYING
int32
CRunningScript::CommandIsAudioChannelPlaying(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(DMAudio.IsChannelPlaying(ScriptParams[0]));
	return 0;
}

// 410 GET_FREE_AUDIO_CHANNEL
// name: Sanny Builder library
int32
CRunningScript::CommandGetFreeMissionAudioSlot(int32 command)
{
	ScriptParams[0] = DMAudio.ReserveMissionAudioSlot();
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 411 GET_FREE_AUDIO_CHANNEL_2
// name: Sanny Builder library
int32
CRunningScript::CommandGetMissionAudioSlotBusyCount(int32 command)
{
	ScriptParams[0] = DMAudio.GetNumReservedMissionAudioSlots();
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 412 FREE_AUDIO_CHANNEL
// name: Sanny Builder library
int32
CRunningScript::CommandClearMissionEntityAudioSlot(int32 command)
{
	CollectParameters(&m_nIp, 1);
	DMAudio.ReleaseMissionAudioSlot(ScriptParams[0]);
	return 0;
}

// 417 SET_RADIO_417
// name: Sanny Builder library
int32
CRunningScript::CommandSetPlayAudioStreamAtCoords(int32 command)
{
	CollectParameters(&m_nIp, 5);
	float x = GET_FLOAT_PARAM(0);
	float y = GET_FLOAT_PARAM(1);
	float z = GET_FLOAT_PARAM(2);
	int32 radius = ScriptParams[3];
	int32 track = ScriptParams[4];
	CVector pos(x, y, z);
	MusicManager.AddAmbientZone(&pos, radius, track);
	return 0;
}

// 418 SET_RADIO_418
// name: Sanny Builder library
int32
CRunningScript::CommandStopAudioStreamAtCoords(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CVector pos(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	MusicManager.RemoveAmbientZone(&pos);
	return 0;
}

// 4CC AUDIO_4CC
int32
CRunningScript::CommandAudio4cc(int32 command)
{
	return 0;
}

// 4E2 AUDIO_4E2
// name: Sanny Builder library
int32
CRunningScript::CommandSetPlayerStatusComments(int32 command)
{
	CollectParameters(&m_nIp, 1);
	DMAudio.SetPlayerStatusComments(ScriptParams[0]);
	return 0;
}

// 4EB AUDIO_4EB
// name: Sanny Builder library
int32
CRunningScript::CommandLockReleaseMissionAudioSlot(int32 command)
{
	CollectParameters(&m_nIp, 1);
	DMAudio.KeepMissionAudio(ScriptParams[0]);
	return 0;
}

// 4FB AUDIO_4FB
// name: Sanny Builder library
int32
CRunningScript::CommandGetStreamedTrackPositionSampleCount(int32 command)
{
	ScriptParams[0] = DMAudio.GetRadioPosition();
	ScriptParams[0] = DMAudio.GetMissionAudioTime(ScriptParams[0]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 507 AUDIO_507
// name: Sanny Builder library
int32
CRunningScript::CommandSetMissionCharTalkSfx(int32 command)
{
	CollectParameters(&m_nIp, 2);
	DMAudio.SetPedVoice(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 52E AUDIO_52E
// name: Sanny Builder library
int32
CRunningScript::CommandGetRadioChannelAllValues(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = DMAudio.unk_2FADD0(ScriptParams[0]);
	ScriptParams[0] = DMAudio.GetMissionAudioTime(ScriptParams[0]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 53F AUDIO_53F
// name: Sanny Builder library
int32
CRunningScript::CommandSetCharSayPickupCashPedComment(int32 command)
{
	CollectParameters(&m_nIp, 1);
	DMAudio.unk_2FADF0(ScriptParams[0]);
	return 0;
}

// 540 AUDIO_540
// name: Sanny Builder library
int32
CRunningScript::CommandSetStreamedTrackPositionSampleCount(int32 command)
{
	CollectParameters(&m_nIp, 2);
	ScriptParams[1] = DMAudio.ScriptTimeToMilliseconds(ScriptParams[1]);
	DMAudio.SetTrackPosition(ScriptParams[0], ScriptParams[1]);
	return 0;
}
