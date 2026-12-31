// cMusicManager: radio stations, ambience, cutscene and front end music
#pragma once
#include "radiostations.h"
#include "audio_enums.h"
#include "vector.h"
#include "stl.h"
enum eStreamedSounds { // 0 to 8: radio stations, 9 to 30: ambience
	STREAMED_SOUND_RADIO_FLASH_FM,
	STREAMED_SOUND_RADIO_VROCK,
	STREAMED_SOUND_RADIO_PARADISE_FM,
	STREAMED_SOUND_RADIO_VCPR,
	STREAMED_SOUND_RADIO_VCFL,
	STREAMED_SOUND_RADIO_WAVE_103,
	STREAMED_SOUND_RADIO_FRESH_105,
	STREAMED_SOUND_RADIO_ESPANTOSO,
	STREAMED_SOUND_RADIO_EMOTION,
	// ambience, as in Vice City
	STREAMED_SOUND_CITY_AMBIENT,
	STREAMED_SOUND_WATER_AMBIENT,
	STREAMED_SOUND_BEACH_AMBIENT,
	STREAMED_SOUND_HAVANA_CITY_AMBIENT,
	STREAMED_SOUND_HAVANA_WATER_AMBIENT,
	STREAMED_SOUND_HAVANA_BEACH_AMBIENT,
	STREAMED_SOUND_MALL_AMBIENT,
	STREAMED_SOUND_STRIPCLUB_AMBIENT,
	STREAMED_SOUND_MALIBU_AMBIENT,
	STREAMED_SOUND_HOTEL_AMBIENT,
	STREAMED_SOUND_DIRTRING_AMBIENT,
	STREAMED_SOUND_LAW4RIOT_AMBIENT,
	STREAMED_SOUND_RADIO_POLICE = 32,
	STREAMED_SOUND_MISSION_COMPLETED = 109,
	STREAMED_SOUND_110 = 110,
	STREAMED_SOUND_CUSTOM_TRACK = 111,
	TOTAL_STREAMED_SOUNDS = 112,
	NO_TRACK = 113
};
struct sAmbientZone { // size 0x20, new in VCS, name ours: a round area with its own ambience track
	CVector position; // 0x0
	int32 radius; // 0x10
	int32 track; // 0x14
};
namespace _STL {
template<> struct __type_traits<sAmbientZone> {
	typedef __false_type is_trivial;
};
}
class tStreamedSample {
public: // size 0xC
	uint32 m_nLength; // 0x0
	uint32 m_nPosition; // 0x4
	uint32 m_nLastPosCheckTimer; // 0x8
};
class cMusicStreamer {
public: // static functions around the stream part of SampleManager
	static void Init(); // 18CC48, empty
	static bool IsFilePlaying(); // 18CB18, no argument is passed (later tables: bool)
	static void StopPlayFile(bool unk); // 18CB40
	static void StopFileNow(bool unk); // 18CB60the same as StopPlayFile
	static void SetVolumeAndPan(uint8 volume, uint8 pan, uint8 unk, uint8 effect, uint8 secondStream); // 18CB80
	static void PlayFile(uint8 &unk1, int32 file, uint32 pos, bool preload, int32 unk2); // 18CBE8
	static void PlayPreLoadedFile(); // 18CC28
};
class CVehicle;
class CPed;
class cMusicManager {
public: // size 0x61C
	bool8 m_bIsInitialised; // 0x0
	bool8 unk_1;
	bool8 m_bDisabled; // 0x2
	bool8 m_bSetNextStation; // 0x3
	uint8 m_nCustomTrackMode; // 0x4, 1: next custom track
	uint8 m_nVolumeLatency; // 0x5
	uint8 m_nCurrentVolume; // 0x6
	uint8 m_nMaxVolume; // 0x7
	uint8 m_nAnnouncement; // 0x8
	bool8 m_bAnnouncementInProgress; // 0x9
	uint8 m_nSavedAnnouncement; // 0xA
	bool8 m_bSavedAnnouncementInProgress; // 0xB
	uint32 m_nAnnouncementPos; // 0xC
	bool8 m_bHideStationNameAfterFrontend; // 0x10
	int32 m_nDisplayedUserTrack; // 0x14, OnMemstickChange
	tStreamedSample m_aTracks[NO_TRACK]; // 0x18
	bool8 m_bResetTimers; // 0x564
	uint32 m_nResetTime; // 0x568
	bool8 m_bRadioSetByScript; // 0x56C
	uint8 m_nRadioStationScript; // 0x56D
	int32 m_nRadioPosition; // 0x570
	uint8 m_nRadioInCar; // 0x574
	uint8 m_nFrontendTrack; // 0x575
	uint8 m_nPlayingTrack; // 0x576
	uint8 m_nUpcomingMusicMode; // 0x577
	uint8 m_nMusicMode; // 0x578
	bool8 m_FrontendLoopFlag; // 0x579
	bool8 m_bTrackChangeStarted; // 0x57A
	int8 m_nNextTrack; // 0x57B
	bool8 m_nNextLoopFlag; // 0x57C
	bool8 m_bVerifyNextTrackStartedToPlay; // 0x57D
	bool8 m_bGameplayAllowsRadio; // 0x57E
	bool8 m_bRadioStreamReady; // 0x57F
	int8 nFramesSinceCutsceneEnded; // 0x580
	bool8 m_bUserResumedGame; // 0x581
	bool8 m_bMusicModeChangeStarted; // 0x582
	uint8 m_nMusicModeToBeSet; // 0x583
	bool8 m_bEarlyFrontendTrack; // 0x584
	float aListenTimeArray[NUM_RADIOS]; // 0x588
	float m_nLastTrackServiceTime; // 0x5AC
	int32 m_bInAmbientZone; // 0x5B0, names from here to 0x5E0 ours
	sAmbientZone m_ambientZone; // 0x5C0, the one the player is in
	int32 m_nAmbienceMuteFrames; // 0x5E0, frames without ambience
	int32 m_nRadioStartSet; // 0x5E4, name ours: index into aRadioStartPos
	uint32 m_bClockTickPlaying; // 0x5E8, set by the clock tick sound (ProcessFrontEnd): mission audio is ducked
	bool8 m_bRestoreUserTracks; // 0x5EC
	uint32 m_nStationNameDelay; // 0x5F0
	bool8 m_bTrackServiced;
	_STL::vector<sAmbientZone> m_ambientZones; // 0x5F8
	int32 m_nSavedRadioPosition; // 0x608, position returned by cAudioManager::GetRadioPosition
	bool8 m_bHasSavedRadioPosition; // 0x60C
	int32 unk_610;
	bool8 m_bFadeInFrontendTrack; // 0x614
	int32 unk_618;
	cMusicManager(); // 167490
	uint8 GetMusicMode() { return m_nMusicMode; }
	uint32 GetCurrentTrack() { return m_nPlayingTrack; }
	void ResetMusicAfterReload(); // 188A20
	uint8 Initialise(); // 18CC48, the later tables have a bool parameter
	void Terminate(); // 188ED0
	void SetRadioChannelByScript(uint8 station, int32 pos); // 188F18
	uint8 GetRadioInCar(); // 188F98
	bool IsChannelPlaying(uint8 station); // 189078
	void SetRadioInCar(uint32 station); // 1890C0
	void ChangeMusicMode(uint8 mode); // 1891A0
	void ResetTimers(uint32 time); // 189310
	void OnMemstickChange(bool state); // 167DE8
	void FixRequestedTrack(); // 189328
	void Service(); // 1893E8
	void ServiceFrontEndMode(); // 1896A0
	void ServiceGameMode(); // 189AD0
	void SetUpCorrectAmbienceTrack(); // 18A248
	void ComputeAmbienceVol(uint8 reset, uint8 &outVolume); // 18A538
	bool ServiceAnnouncement(uint32 pos); // 18A8C0
	void ServiceTrack(CVehicle *veh, CPed *ped); // 18AAD8
	bool SpecialFullVolumeTrack(); // 169C28
	void PreloadCutSceneMusic(uint8 track); // 18B358
	void PlayPreloadedCutSceneMusic(); // 18B450
	void StopCutSceneMusic(); // 18B4B8
	void PlayFrontEndTrack(uint8 track, uint8 loopFlag, uint8 unk); // 18B530
	void StopFrontEndTrack(); // 18B610
	void PlayAnnouncement(uint8 announcement); // 18B638
	void UpdateTrackTimers(); // 18B668
	uint32 GetTrackStartPos(uint8 track); // 18B6A8
	bool PlayerInCar(); // 18B738
	uint8 GetCarTuning(); // 18B820
	uint8 GetNextCarTuning(); // 18B8D8
	bool UsesNoRadio(CVehicle *veh); // 18BA10, name ours
	bool UsesPoliceRadio(CVehicle *veh); // 18BAB8
	void SetStartListenTime(uint32 track); // 18BAE0
	void RecordRadioStats(); // 18BB30
	float *GetListenTimeArray(); // 18BB38
	uint32 GetFavouriteRadioStation(); // 18BB50
	bool StationsAreSame(const uint16 *station1, const uint16 *station2) const; // 18BB98
	void DisplayRadioStationName(); // 18BBE0
	// new in VCS, names ours
	void SetTrackPosition(uint32 track, uint32 pos); // 188F80
	void SaveRadioPosition(); // 189150
	void ClearSavedRadioPosition(); // 189198
	void unk_18A240();
	void ClearAmbientZones(); // 18C3D0
	bool FindAmbientZone(); // 18C430
	bool ComputeZoneAmbienceVol(uint8 reset, uint8 &outVolume); // 18C5B8
	bool AddAmbientZone(CVector *pos, int32 radius, int32 track); // 18C760
	bool RemoveAmbientZone(CVector *pos); // 18CA28
};
extern cMusicManager MusicManager;
