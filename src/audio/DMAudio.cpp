// cDMAudio: the interface of the audio code to the game
#include "tostring.h"
#include "tinyxml.h"
#include "preferences.h"
#include "dmaudio.h"
#include "audiomanager.h"
#include "audioscriptobject.h"
#include "musicmanager.h"

extern int32 gbNoPspAudio; // name from the tables

void
cDMAudio::Initialise()
{
	AudioManager.Initialise();
}
void
cDMAudio::Terminate()
{
	AudioManager.Terminate();
}
void
cDMAudio::Service()
{
	AudioManager.Service();
}
int32
cDMAudio::CreateEntity(eAudioType type, void *entity)
{
	return AudioManager.CreateEntity(type, entity);
}
void
cDMAudio::DestroyEntity(int32 id)
{
	AudioManager.DestroyEntity(id);
}
void
cDMAudio::SetEntityStatus(int32 id, uint8 status)
{
	AudioManager.SetEntityStatus(id, status);
}
void
cDMAudio::PlayOneShot(int32 id, uint16 sound, float volume, float unk)
{
	AudioManager.PlayOneShot(id, sound, volume, unk);
}
void
cDMAudio::PlayOneShotNotRepeated(int32 id, uint16 sound, uint32 key, float volume)
{
	if (!AudioManager.HasPedSoundBeenPlayedRecently(sound, key)) {
		AudioManager.PlayOneShot(id, sound, volume, 1.0f);
		AudioManager.AddRecentPedSound(sound, key);
	}
}
void
cDMAudio::DestroyAllGameCreatedEntities()
{
	AudioManager.DestroyAllGameCreatedEntities();
}

void
cDMAudio::SetEffectsMasterVolume(uint8 volume)
{
	uint8 vol = volume;
	if (vol > MAX_VOLUME)
		vol = MAX_VOLUME;
	AudioManager.SetEffectsMasterVolume(vol);
	cPreferences::Instance()->SetEffectsVolume(vol);
}
void
cDMAudio::SetMusicMasterVolume(uint8 volume)
{
	uint8 vol = volume;
	if (vol > MAX_VOLUME)
		vol = MAX_VOLUME;
	AudioManager.SetMusicMasterVolume(vol);
	cPreferences::Instance()->SetMusicVolume(vol);
}
void
cDMAudio::SetEffectsFadeVol(uint8 volume)
{
	uint8 vol = volume;
	if (vol > MAX_VOLUME)
		vol = MAX_VOLUME;
	AudioManager.SetEffectsFadeVol(vol);
}
void
cDMAudio::SetMusicFadeVol(uint8 volume)
{
	uint8 vol = volume;
	if (vol > MAX_VOLUME)
		vol = MAX_VOLUME;
	AudioManager.SetMusicFadeVol(vol);
}
void
cDMAudio::ReportCrime(eCrimeType crime, const CVector &pos)
{
	AudioManager.ReportCrime(crime, pos);
}

int32
cDMAudio::CreateLoopingScriptObject(cAudioScriptObject *scriptObject)
{
	int32 audioEntity = AudioManager.CreateEntity(AUDIOTYPE_SCRIPTOBJECT, scriptObject);
	if (audioEntity >= 0)
		AudioManager.SetEntityStatus(audioEntity, TRUE);
	return audioEntity;
}
void
cDMAudio::DestroyLoopingScriptObject(int32 id)
{
	AudioManager.DestroyEntity(id);
}
void
cDMAudio::CreateOneShotScriptObject(cAudioScriptObject *scriptObject)
{
	int32 audioEntity = AudioManager.CreateEntity(AUDIOTYPE_SCRIPTOBJECT, scriptObject);
	if (audioEntity >= 0) {
		AudioManager.SetEntityStatus(audioEntity, TRUE);
		AudioManager.PlayOneShot(audioEntity, scriptObject->AudioId, 0.0f, 1.0f);
	}
}
void
cDMAudio::PlaySuspectLastSeen(float x, float y, float z)
{
	AudioManager.PlaySuspectLastSeen(x, y, z);
}
void
cDMAudio::ReportCollision(
	CEntity *entityA, CEntity *entityB, uint8 surfaceA, uint8 surfaceB, float impulse, float speed)
{
	AudioManager.ReportCollision(entityA, entityB, surfaceA, surfaceB, impulse, speed);
}
void
cDMAudio::PlayFrontEndSound(uint16 sound, uint32 volume)
{
	AudioManager.PlayOneShot(AudioManager.m_nFrontEndEntity, sound, volume, 1.0f);
}
void
cDMAudio::PlayRadioAnnouncement(uint8 announcement)
{
	MusicManager.PlayAnnouncement(announcement);
}
void
cDMAudio::PlayFrontEndTrack(uint8 track, uint8 loop, uint8 unk)
{
	MusicManager.PlayFrontEndTrack(track, loop, unk);
}
void
cDMAudio::StopFrontEndTrack()
{
	MusicManager.StopFrontEndTrack();
}
void
cDMAudio::ResetTimers(uint32 time)
{
	AudioManager.ResetTimers(time);
}
void
cDMAudio::ChangeMusicMode(uint8 mode)
{
	MusicManager.ChangeMusicMode(mode);
}
void
cDMAudio::PreloadCutSceneMusic(uint8 track)
{
	MusicManager.PreloadCutSceneMusic(track);
}
void
cDMAudio::PlayPreloadedCutSceneMusic()
{
	MusicManager.PlayPreloadedCutSceneMusic();
}
void
cDMAudio::StopCutSceneMusic()
{
	MusicManager.StopCutSceneMusic();
}
void
cDMAudio::PreloadMissionAudioWithSpeaker(uint8 slot, char *name, int32 pedHandle, char *textKey)
{
	if (!gbNoPspAudio)
		AudioManager.PreloadMissionAudioWithSpeaker(slot, name, pedHandle, textKey);
}
void
cDMAudio::PreloadMissionAudio(uint8 slot, char *name)
{
	if (!gbNoPspAudio)
		AudioManager.PreloadMissionAudio(slot, name);
}
int32
cDMAudio::ReserveMissionAudioSlot()
{
	int32 slot;
	if (gbNoPspAudio)
		slot = 0;
	else
		slot = AudioManager.ReserveMissionAudioSlot();
	return slot;
}
int32
cDMAudio::GetNumReservedMissionAudioSlots()
{
	int32 num;
	if (gbNoPspAudio)
		num = 0;
	else
		num = AudioManager.GetNumReservedMissionAudioSlots();
	return num;
}
void
cDMAudio::ReleaseMissionAudioSlot(uint8 slot)
{
	if (slot < MISSION_AUDIO_SLOTS && !gbNoPspAudio)
		AudioManager.ReleaseMissionAudioSlot(slot);
}
uint8
cDMAudio::GetMissionAudioLoadingStatus(uint8 slot)
{
	uint8 status;
	if (gbNoPspAudio)
		status = 1;
	else
		status = AudioManager.GetMissionAudioLoadingStatus(slot);
	return status;
}
void
cDMAudio::SetMissionAudioLocation(uint8 slot, float x, float y, float z)
{
	if (!gbNoPspAudio)
		AudioManager.SetMissionAudioLocation(slot, x, y, z);
}
int32
cDMAudio::GetMissionAudioLength(uint8 slot)
{
	int32 length;
	if (gbNoPspAudio)
		length = 0;
	else
		length = AudioManager.GetMissionAudioLength(slot);
	return length;
}
void
cDMAudio::PlayLoadedMissionAudio(uint8 slot, int32 duck)
{
	if (!gbNoPspAudio)
		AudioManager.PlayLoadedMissionAudio(slot, duck);
}
void
cDMAudio::StopMissionAudioOfPed(CPed *ped)
{
	if (!gbNoPspAudio)
		AudioManager.StopMissionAudioOfPed(ped);
}
int32
cDMAudio::IsMissionAudioSampleFinished(uint8 slot)
{
	int32 ret;
	if (gbNoPspAudio)
		ret = 1;
	else
		ret = AudioManager.IsMissionAudioSampleFinished(slot);
	return ret;
}
void
cDMAudio::ClearMissionAudio(uint8 slot)
{
	if (!gbNoPspAudio)
		AudioManager.ClearMissionAudio(slot);
}
void
cDMAudio::SetOutputMode(uint8 surround)
{
	AudioManager.SetOutputMode(surround);
}
uint8
cDMAudio::GetRadioInCar()
{
	return MusicManager.GetRadioInCar();
}
void
cDMAudio::SetRadioInCar(uint32 radio)
{
	MusicManager.SetRadioInCar(radio);
}
void
cDMAudio::SetRadioChannel(uint8 radio, int32 position)
{
	MusicManager.SetRadioChannelByScript(radio, position);
}
int32
cDMAudio::IsChannelPlaying(uint8 radio)
{
	return MusicManager.IsChannelPlaying(radio);
}
float *
cDMAudio::GetListenTimeArray()
{
	return MusicManager.GetListenTimeArray();
}
uint32
cDMAudio::GetFavouriteRadioStation()
{
	return MusicManager.GetFavouriteRadioStation();
}
void
cDMAudio::SetPedTalkingStatus(CPed *ped, uint8 status)
{
	AudioManager.SetPedTalkingStatus(ped, status);
}
void
cDMAudio::SetPlayersMood(uint8 mood, uint32 time)
{
	AudioManager.SetPlayersMood(mood, time);
}
void
cDMAudio::ShutUpPlayerTalking(uint8 state)
{
	AudioManager.m_bIsPlayerShutUp = state;
}
void
cDMAudio::SetPlayerStatusComments(int32 state)
{
	AudioManager.SetPlayerStatusComments(state);
}
void
cDMAudio::KeepMissionAudio(int32 slot)
{
	AudioManager.KeepMissionAudio(slot);
}
uint32
cDMAudio::GetRadioPosition()
{
	return AudioManager.GetRadioPosition();
}
void
cDMAudio::SetPedVoice(int32 pedHandle, int32 voice)
{
	AudioManager.SetPedVoice(pedHandle, voice);
}
int32
cDMAudio::unk_2FADD0(int32 id)
{
	return AudioManager.unk_1C20D8();
}
void
cDMAudio::unk_2FADF0(int32 id)
{
	AudioManager.unk_1C20E0();
}
void
cDMAudio::SetTrackPosition(int32 id, int32 time)
{
	MusicManager.SetTrackPosition(id, time);
}
// The scripts count the positions of the tracks in units of the PSP version: 308 of them are 256 milliseconds
int32
cDMAudio::ScriptTimeToMilliseconds(int32 time)
{
	int64 units = time;
	return units * 256 / 308;
}
int32
cDMAudio::GetMissionAudioTime(int32 time)
{
	int64 ms = time;
	return ms * 308 / 256;
}
cDMAudio DMAudio;
