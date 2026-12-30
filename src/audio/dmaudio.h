// cDMAudio: the calls the rest of the game makes; they go to cAudioManager and cMusicManager
#pragma once
#include "vector.h"
#include "crime.h"
#include "audio_enums.h"
class CEntity;
class CPed;
class cAudioScriptObject;
class cDMAudio {
public:
	~cDMAudio() {}
	void Initialise(); // 2a1db8; the tables have a parameter (bool), but CGame passes none and nobody reads it
	void Terminate();
	void Service();
	int32 CreateEntity(eAudioType type, void *entity);
	void DestroyEntity(int32 id);
	void SetEntityStatus(int32 id, uint8 status);
	// 2FA458, the last parameter is new in VCS
	void PlayOneShot(int32 id, uint16 sound, float volume, float unk = 1.0f);
	// 2FA480, name ours: not if (sound, key) was played less than 250 ms ago
	void PlayOneShotNotRepeated(int32 id, uint16 sound, uint32 key, float volume);
	void DestroyAllGameCreatedEntities();
	void SetEffectsMasterVolume(uint8 volume);
	void SetMusicMasterVolume(uint8 volume);
	void SetEffectsFadeVol(uint8 volume);
	void SetMusicFadeVol(uint8 volume);
	void ReportCrime(eCrimeType crime, const CVector &pos);
	int32 CreateLoopingScriptObject(cAudioScriptObject *scriptObject);
	void DestroyLoopingScriptObject(int32 id);
	void CreateOneShotScriptObject(cAudioScriptObject *scriptObject);
	void PlaySuspectLastSeen(float x, float y, float z);
	void ReportCollision(
		CEntity *entityA, CEntity *entityB, uint8 surfaceA, uint8 surfaceB, float impulse, float speed);
	void PlayFrontEndSound(uint16 sound, uint32 volume);
	void PlayRadioAnnouncement(uint8 announcement);
	void PlayFrontEndTrack(uint8 track, uint8 loop, uint8 unk);
	int32 SaveAnnouncementsWhenMissionPassedPlayed(); // not in VCS: only declared until Script4.cpp is converted
	void StopFrontEndTrack();
	void ResetTimers(uint32 time);
	void ChangeMusicMode(uint8 mode);
	void PreloadCutSceneMusic(uint8 track);
	void PlayPreloadedCutSceneMusic();
	void StopCutSceneMusic();
	void PreloadMissionAudioWithSpeaker(uint8 slot, char *name, int32 pedHandle, char *textKey); // 2FA998, name ours
	void PreloadMissionAudio(uint8 slot, char *name);
	int32 ReserveMissionAudioSlot(); // 2FA9F8, name ours: first free slot or -1
	int32 GetNumReservedMissionAudioSlots(); // 2FAA30, name ours
	void ReleaseMissionAudioSlot(uint8 slot); // 2FAA68, name ours
	uint8 GetMissionAudioLoadingStatus(uint8 slot);
	void SetMissionAudioLocation(uint8 slot, float x, float y, float z);
	int32 GetMissionAudioLength(uint8 slot); // 2FAB18, in ms, name ours
	void PlayLoadedMissionAudio(uint8 slot, int32 duck = 1); // 2FAB50, name of the second parameter ours
	void StopMissionAudioOfPed(CPed *ped); // 2FAB80, name ours
	int32 IsMissionAudioSampleFinished(uint8 slot);
	void ClearMissionAudio(uint8 slot);
	void SetOutputMode(uint8 surround);
	uint8 GetRadioInCar();
	void SetRadioInCar(uint32 radio);
	void SetRadioChannel(uint8 radio, int32 position);
	int32 IsChannelPlaying(uint8 radio);
	float *GetListenTimeArray();
	uint32 GetFavouriteRadioStation();
	void SetPedTalkingStatus(CPed *ped, uint8 status);
	void SetPlayersMood(uint8 mood, uint32 time);
	void ShutUpPlayerTalking(uint8 state);
	void SetPlayerStatusComments(int32 state); // 0x2FAD50, name ours
	void KeepMissionAudio(int32 slot);
	uint32 GetRadioPosition(); // 2FAD90, name ours
	void SetPedVoice(int32 pedHandle, int32 voice); // 2FADB0, name ours
	int32 SetPausedByOS(bool paused);
	uint8 IsAudioInitialised();
	int32 GetMissionAudioTime(int32 time); // 0x2FAE60, name ours: milliseconds into the units of the scripts
	int32 unk_2FADD0(int32 id); // the parameter is not used
	void unk_2FADF0(int32 id);
	int32 ScriptTimeToMilliseconds(int32 time); // 0x2FAE30, name ours, units of the scripts into milliseconds
	void SetTrackPosition(int32 id, int32 time); // 0x2FAE10, name ours
};
extern cDMAudio DMAudio;
#include "audioscriptobject.h"
