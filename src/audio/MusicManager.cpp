// cMusicManager: radio, ambience, cutscene and front end music
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "tinyxml.h"
#include "musicmanager.h"
#include "audiomanager.h"
#include "sampman.h"
#include "usertracks.h"
#include "dmaudio.h"
#include "camera.h"
#include "font.h"
#include "hud.h"
#include "pad.h"
#include "text.h"
#include "timer.h"
#include "world.h"
#include "stats.h"
#include "script.h"
#include "ZoneCull.h"
#include "weather.h"
#include "waterlevel.h"
#include "general.h"
#include "statlines.h"
#include "preferences.h"
#include "fontface.h"
#include "game.h"

void CdStreamUpdate();
void unk_21C258(); // empty
extern "C" void DelayThread(int32 microseconds);

cMusicManager MusicManager;
CVector vecRiotPosition(300.7f, -322.0f, 12.0f); // 4E4800

int32 gNumRetunePresses = 0;
bool8 g_bAnnouncementReadPosAlready = FALSE;
int32 gWaterAmbienceCounter = 0; // 0 to 20
int32 gLastMusicFadeVolume = 0; // 486148, name ours
extern int32 gRetuneCounter; // 4E4810
extern const int32 aRadioStartPos[]; // ends with 0. Name ours

inline float
GetRandomFloat()
{
	return CGeneral::GetRandomNumberInRange(0.0f, 1.0f);
}

cMusicManager::cMusicManager()
{
	m_bIsInitialised = FALSE;
	m_bHideStationNameAfterFrontend = FALSE;
	m_bDisabled = FALSE;
	m_nFrontendTrack = NO_TRACK;
	m_nPlayingTrack = NO_TRACK;
	m_nUpcomingMusicMode = MUSICMODE_DISABLED;
	m_nMusicMode = MUSICMODE_DISABLED;
	m_nSavedRadioPosition = 0;
	m_bHasSavedRadioPosition = FALSE;
	m_bSetNextStation = FALSE;
	unk_1 = TRUE;
	for (int32 i = 0; i < NUM_RADIOS; i++)
		aListenTimeArray[i] = 0.0f;
	m_nLastTrackServiceTime = 0.0f;
	m_nVolumeLatency = 0;
	m_nCurrentVolume = 0;
	m_nMaxVolume = 0;
	m_nDisplayedUserTrack = -1;
	m_nCustomTrackMode = 0;
	m_bInAmbientZone = FALSE;
	m_ambientZone.track = 0;
	m_ambientZone.radius = 0;
	m_nAmbienceMuteFrames = 0;
	unk_618 = 0;
	m_nAnnouncement = NO_TRACK;
	m_bAnnouncementInProgress = FALSE;
	m_nSavedAnnouncement = NO_TRACK;
	m_bSavedAnnouncementInProgress = FALSE;
	m_nAnnouncementPos = 0;
	m_nRadioStartSet = 0;
	m_bClockTickPlaying = 0;
	m_nStationNameDelay = 0;
	m_bTrackServiced = FALSE;
	m_bFadeInFrontendTrack = FALSE;
	unk_610 = -1;
}

void
cMusicManager::ResetMusicAfterReload()
{
	m_bRadioSetByScript = FALSE;
	m_nRadioStationScript = 0;
	m_nRadioPosition = -1;
	m_nAnnouncement = NO_TRACK;
	m_bAnnouncementInProgress = FALSE;
	bool wasListened;
	m_bSetNextStation = FALSE;
	m_nSavedAnnouncement = NO_TRACK;
	m_bSavedAnnouncementInProgress = FALSE;
	gNumRetunePresses = 0;
	gRetuneCounter = 0;
	m_nFrontendTrack = NO_TRACK;
	m_nPlayingTrack = NO_TRACK;
	m_FrontendLoopFlag = FALSE;
	m_bTrackChangeStarted = FALSE;
	m_nNextTrack = NO_TRACK;
	m_nNextLoopFlag = FALSE;
	m_bVerifyNextTrackStartedToPlay = FALSE;
	m_bGameplayAllowsRadio = FALSE;
	m_bRadioStreamReady = FALSE;
	nFramesSinceCutsceneEnded = -1;
	float afRadioTime[NUM_RADIOS];
	m_bUserResumedGame = FALSE;
	m_bMusicModeChangeStarted = FALSE;
	m_bEarlyFrontendTrack = FALSE;
	m_nVolumeLatency = 0;
	m_nCurrentVolume = 0;
	m_nMaxVolume = 0;
	uint32 startPos = aRadioStartPos[++m_nRadioStartSet];
	if (startPos == 0)
		m_nRadioStartSet = 0;
	for (int32 i = 0; i < NUM_RADIOS; i++) {
		uint32 random = CGeneral::GetRandomNumberInRange(0, 0xFFFF) << 10;
		uint32 pos = m_aTracks[i].m_nLength * GetRandomFloat();
		pos += m_aTracks[i].m_nPosition + AudioManager.m_anRandomTable[i % 5] + random + startPos;
		pos %= m_aTracks[i].m_nLength;
		if (pos > m_aTracks[i].m_nLength)
			pos %= m_aTracks[i].m_nLength;
		m_aTracks[i].m_nPosition = pos;
		m_aTracks[i].m_nLastPosCheckTimer = 0;
	}
	int32 i;
	wasListened = false;
	for (i = 0; i < NUM_RADIOS; i++) {
		afRadioTime[i] = CStats::GetFavoriteRadioStationList(i);
		if (!wasListened && afRadioTime[i] != 0.0f)
			wasListened = true;
	}
	if (wasListened)
		for (i = 0; i < NUM_RADIOS; i++)
			aListenTimeArray[i] = afRadioTime[i];
	unk_618 = 0;
}

uint8
cMusicManager::Initialise()
{
	if (!m_bIsInitialised) {
		base::Random();
		cMusicStreamer::Init();
		for (uint8 i = 0; i < TOTAL_STREAMED_SOUNDS; i++) {
			bool8 isRadio = i < NUM_RADIOS;
			uint32 random = CGeneral::GetRandomNumberInRange(0, 0xFFFF) << 10;
			if (isRadio)
				m_aTracks[i].m_nLength = SampleManager.GetStreamedFileLength(i);
			else
				m_aTracks[i].m_nLength = 100;
			if (isRadio)
				m_aTracks[i].m_nPosition = AudioManager.m_anRandomTable[i % 5] * random % m_aTracks[i].m_nLength;
			//! FAKE: the same calculation a second time
			else if (i < 33)
				m_aTracks[i].m_nPosition = AudioManager.m_anRandomTable[i % 5] * random % m_aTracks[i].m_nLength;
			else
				m_aTracks[i].m_nPosition = 0;
			m_aTracks[i].m_nLastPosCheckTimer = 0;
		}
		m_bResetTimers = FALSE;
		m_nResetTime = 0;
		m_bRadioSetByScript = FALSE;
		m_nRadioStationScript = 0;
		m_nRadioPosition = -1;
		m_nRadioInCar = NO_TRACK;
		gNumRetunePresses = 0;
		gRetuneCounter = 0;
		m_nFrontendTrack = NO_TRACK;
		m_nPlayingTrack = NO_TRACK;
		m_nUpcomingMusicMode = MUSICMODE_DISABLED;
		m_nMusicMode = MUSICMODE_DISABLED;
		m_bIsInitialised = TRUE;
		m_FrontendLoopFlag = FALSE;
		m_bTrackChangeStarted = FALSE;
		m_nNextLoopFlag = FALSE;
		m_bVerifyNextTrackStartedToPlay = FALSE;
		m_bGameplayAllowsRadio = FALSE;
		m_bRadioStreamReady = FALSE;
		nFramesSinceCutsceneEnded = -1;
		m_bUserResumedGame = FALSE;
		m_nNextTrack = NO_TRACK;
		m_bMusicModeChangeStarted = FALSE;
		m_bEarlyFrontendTrack = FALSE;
		m_nVolumeLatency = 0;
		m_nMusicModeToBeSet = MUSICMODE_DISABLED;
		m_nCurrentVolume = 0;
		m_nMaxVolume = 0;
		m_nSavedRadioPosition = 0;
		m_bHasSavedRadioPosition = FALSE;
		unk_610 = -1;
		m_bFadeInFrontendTrack = FALSE;
		unk_618 = 0;
	}
	return m_bIsInitialised;
}

void
cMusicManager::Terminate()
{
	if (m_bIsInitialised) {
		if (cMusicStreamer::IsFilePlaying())
			cMusicStreamer::StopPlayFile(false);
		m_bIsInitialised = FALSE;
	}
}

void
cMusicManager::SetRadioChannelByScript(uint8 station, int32 pos)
{
	if (m_bIsInitialised) {
		if (station < NO_TRACK) {
			m_bRadioSetByScript = TRUE;
			m_nRadioStationScript = station;
			if (pos != -1) {
				m_nRadioPosition = pos % m_aTracks[station].m_nLength;
				m_aTracks[station].m_nPosition = pos;
			} else
				m_nRadioPosition = pos;
		}
	}
}

void
cMusicManager::SetTrackPosition(uint32 track, uint32 pos)
{
	m_aTracks[track].m_nPosition = pos;
}

uint8
cMusicManager::GetRadioInCar()
{
	if (m_bIsInitialised) {
		if (PlayerInCar()) {
			CVehicle *veh = AudioManager.FindVehicleOfPlayer();
			if (veh) {
				if (UsesNoRadio(veh) || UsesPoliceRadio(veh)) {
					if (m_nRadioInCar != NO_TRACK)
						return m_nRadioInCar;
					return 31;
				}
				if (cUserTracks::Instance()->IsActive())
					return STREAMED_SOUND_CUSTOM_TRACK;
				return veh->m_nRadioStation;
			}
			if (m_nRadioInCar != NO_TRACK)
				return m_nRadioInCar;
			return RADIO_OFF;
		}
		if (m_nRadioInCar != NO_TRACK)
			return m_nRadioInCar;
		return RADIO_OFF;
	}
	return 0;
}

bool
cMusicManager::IsChannelPlaying(uint8 station)
{
	if (cMusicStreamer::IsFilePlaying())
		if (m_nPlayingTrack == station)
			return true;
	return false;
}

void
cMusicManager::SetRadioInCar(uint32 station)
{
	if (m_bIsInitialised) {
		if (PlayerInCar()) {
			CVehicle *veh = AudioManager.FindVehicleOfPlayer();
			if (veh) {
				if (UsesNoRadio(veh) || UsesPoliceRadio(veh))
					m_nRadioInCar = station;
				else
					veh->m_nRadioStation = station;
			}
		} else
			m_nRadioInCar = station;
	}
}

void
cMusicManager::SaveRadioPosition()
{
	if (IsChannelPlaying(23)) {
		m_bHasSavedRadioPosition = TRUE;
		m_nSavedRadioPosition = SampleManager.GetStreamedFilePosition();
	}
}

void
cMusicManager::ClearSavedRadioPosition()
{
	m_bHasSavedRadioPosition = FALSE;
}

void
cMusicManager::ChangeMusicMode(uint8 mode)
{
	if (!m_bIsInitialised)
		return;
	switch (mode) {
	case MUSICMODE_FRONTEND:
		m_nUpcomingMusicMode = MUSICMODE_FRONTEND;
		if (!m_bSavedAnnouncementInProgress) {
			m_bSavedAnnouncementInProgress = m_bAnnouncementInProgress;
			m_nSavedAnnouncement = m_nAnnouncement;
		}
		m_bHideStationNameAfterFrontend = TRUE;
		break;
	case MUSICMODE_GAME:
		m_nUpcomingMusicMode = MUSICMODE_GAME;
		m_bAnnouncementInProgress = m_bSavedAnnouncementInProgress;
		m_nAnnouncement = m_nSavedAnnouncement;
		m_bHideStationNameAfterFrontend = FALSE;
		break;
	case MUSICMODE_CUTSCENE:
		m_nUpcomingMusicMode = MUSICMODE_CUTSCENE;
		if (cMusicStreamer::IsFilePlaying()) {
			if (m_nPlayingTrack != NO_TRACK) {
				RecordRadioStats();
				m_aTracks[m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
				m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
			}
		}
		cMusicStreamer::StopPlayFile(false);
		while (cMusicStreamer::IsFilePlaying()) {
			cMusicStreamer::StopPlayFile(false);
			DelayThread(1000);
		}
		m_nMusicMode = m_nUpcomingMusicMode;
		m_bMusicModeChangeStarted = FALSE;
		m_bTrackChangeStarted = FALSE;
		m_nNextTrack = NO_TRACK;
		m_nNextLoopFlag = FALSE;
		m_bVerifyNextTrackStartedToPlay = FALSE;
		m_nPlayingTrack = NO_TRACK;
		m_nFrontendTrack = NO_TRACK;
		m_bAnnouncementInProgress = FALSE;
		m_nAnnouncement = NO_TRACK;
		g_bAnnouncementReadPosAlready = FALSE;
		break;
	case MUSICMODE_DISABLE: m_nUpcomingMusicMode = MUSICMODE_DISABLED; break;
	default: return;
	}
}

void
cMusicManager::ResetTimers(uint32 time)
{
	m_nResetTime = time;
	m_bResetTimers = TRUE;
}
// Empty: the only call (cUserTracks::Reset, 183b80) goes to 167df0; the store at 167de8 in front of it is never reached
void
cMusicManager::OnMemstickChange(bool state)
{
}

void
cMusicManager::FixRequestedTrack()
{
	if (m_nFrontendTrack == STREAMED_SOUND_CUSTOM_TRACK) {
		CVehicle *veh = AudioManager.FindVehicleOfPlayer();
		m_nFrontendTrack = veh ? veh->m_nRadioStation : STREAMED_SOUND_WATER_AMBIENT;
		if (m_nFrontendTrack == STREAMED_SOUND_CUSTOM_TRACK) {
			m_nFrontendTrack = cPreferences::Instance()->GetRadioStation();
			if (veh)
				veh->m_nRadioStation = m_nFrontendTrack;
			if (m_nFrontendTrack == STREAMED_SOUND_CUSTOM_TRACK) {
				m_nFrontendTrack = STREAMED_SOUND_RADIO_FLASH_FM;
				if (veh)
					veh->m_nRadioStation = 0;
			}
		}
	}
}

void
cMusicManager::Service()
{
	if (m_bResetTimers) {
		m_bResetTimers = FALSE;
		m_nLastTrackServiceTime = m_nResetTime;
	}
	static bool8 bRadioStatsRecorded = FALSE;
	if (m_bIsInitialised && !m_bDisabled) {
		if (!m_bMusicModeChangeStarted)
			m_nMusicModeToBeSet = m_nUpcomingMusicMode;
		if (TheCamera.m_bMusicFading && SampleManager.GetMusicFadeVolume() != gLastMusicFadeVolume) {
			gLastMusicFadeVolume = SampleManager.GetMusicFadeVolume();
			cMusicStreamer::SetVolumeAndPan(
				SampleManager.m_nStreamVolume, SampleManager.m_nStreamPan, 30, SampleManager.m_nStreamEffect, TRUE);
		}
		if (m_nMusicModeToBeSet != m_nMusicMode) {
			m_bMusicModeChangeStarted = TRUE;
			if (!m_bUserResumedGame && !AudioManager.m_bIsPaused && AudioManager.m_bWasPaused)
				m_bUserResumedGame = TRUE;
			if (AudioManager.m_FrameCounter % 4 == 0) {
				gNumRetunePresses = 0;
				gRetuneCounter = 0;
				m_bSetNextStation = FALSE;
				if (cMusicStreamer::IsFilePlaying()) {
					if (m_nPlayingTrack != NO_TRACK && !bRadioStatsRecorded) {
						RecordRadioStats();
						m_aTracks[m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
						m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
						bRadioStatsRecorded = TRUE;
					}
					cMusicStreamer::StopPlayFile(false);
				} else {
					bRadioStatsRecorded = FALSE;
					m_nMusicMode = m_nMusicModeToBeSet;
					m_bMusicModeChangeStarted = FALSE;
					m_bTrackChangeStarted = FALSE;
					m_nNextTrack = NO_TRACK;
					m_nNextLoopFlag = FALSE;
					m_bVerifyNextTrackStartedToPlay = FALSE;
					m_nPlayingTrack = NO_TRACK;
					if (!m_bEarlyFrontendTrack)
						m_nFrontendTrack = NO_TRACK;
					else
						m_bEarlyFrontendTrack = FALSE;
				}
			}
		} else if (AudioManager.m_bIsPaused && !AudioManager.m_bWasPaused && m_nMusicMode == MUSICMODE_FRONTEND)
			m_nMusicMode = MUSICMODE_DISABLED;
		else {
			switch (m_nMusicMode) {
			case MUSICMODE_FRONTEND: ServiceFrontEndMode(); break;
			case MUSICMODE_GAME: ServiceGameMode(); break;
			case MUSICMODE_CUTSCENE: cMusicStreamer::SetVolumeAndPan(MAX_VOLUME, 63, 30, TRUE, FALSE); break;
			}
		}
	}
}

void
cMusicManager::ServiceFrontEndMode()
{
	static bool8 bRadioStatsRecorded = FALSE;
	if (m_bAnnouncementInProgress) {
		cMusicStreamer::StopPlayFile(false);
		m_nAnnouncementPos = SampleManager.GetStreamedFilePosition();
		if (cMusicStreamer::IsFilePlaying()) {
			UpdateTrackTimers();
			return;
		}
		g_bAnnouncementReadPosAlready = FALSE;
		m_nAnnouncement = NO_TRACK;
		m_bAnnouncementInProgress = FALSE;
		m_nNextTrack = NO_TRACK;
		if (m_nFrontendTrack != STREAMED_SOUND_110)
			m_nFrontendTrack = NO_TRACK;
		m_nPlayingTrack = NO_TRACK;
	} else if (m_nAnnouncementPos != 0) {
		g_bAnnouncementReadPosAlready = FALSE;
		m_nAnnouncement = NO_TRACK;
		m_bAnnouncementInProgress = FALSE;
	}
	if (AudioManager.m_FrameCounter % 4 != 0)
		return;
	if (!m_bTrackChangeStarted && !m_bVerifyNextTrackStartedToPlay) {
		m_nNextTrack = m_nFrontendTrack;
		m_nNextLoopFlag = m_FrontendLoopFlag;
	}
	if (m_nNextTrack != m_nPlayingTrack) {
		m_bTrackChangeStarted = TRUE;
		if (!m_bVerifyNextTrackStartedToPlay && cMusicStreamer::IsFilePlaying()) {
			if (m_nPlayingTrack != NO_TRACK && !bRadioStatsRecorded) {
				m_aTracks[m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
				m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
				RecordRadioStats();
				bRadioStatsRecorded = TRUE;
			}
			cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE, FALSE);
			cMusicStreamer::StopPlayFile(false);
		} else {
			bRadioStatsRecorded = FALSE;
			if (cMusicStreamer::IsFilePlaying() || m_nNextTrack == NO_TRACK) {
				m_nPlayingTrack = m_nNextTrack;
				m_bVerifyNextTrackStartedToPlay = FALSE;
				m_bTrackChangeStarted = FALSE;
			} else {
				uint32 trackStartPos = m_nNextTrack < STREAMED_SOUND_RADIO_POLICE ? GetTrackStartPos(m_nNextTrack) : 0;
				if (m_nNextTrack != NO_TRACK) {
					cMusicStreamer::PlayFile(m_nCustomTrackMode, m_nNextTrack, trackStartPos, false, 1);
					m_nVolumeLatency = 3;
					if (m_nNextTrack == STREAMED_SOUND_110)
						m_nCurrentVolume = 100;
					else
						m_nCurrentVolume = 0;
					m_nMaxVolume = 100;
					cMusicStreamer::SetVolumeAndPan(m_nCurrentVolume, 63, 30, FALSE, FALSE);
					SetStartListenTime(m_nNextTrack);
					m_bVerifyNextTrackStartedToPlay = TRUE;
				}
			}
		}
	} else {
		if (!cMusicStreamer::IsFilePlaying()) {
			switch (m_nPlayingTrack) {
			case STREAMED_SOUND_110:
				if (!AudioManager.m_bIsPaused) {
					ChangeMusicMode(MUSICMODE_GAME);
					if (m_bRestoreUserTracks)
						cUserTracks::Instance()->SetActive(true);
					m_bRestoreUserTracks = FALSE;
				}
				break;
			case STREAMED_SOUND_RADIO_FLASH_FM:
			case STREAMED_SOUND_RADIO_VROCK:
			case STREAMED_SOUND_RADIO_PARADISE_FM:
			case STREAMED_SOUND_RADIO_VCPR:
			case STREAMED_SOUND_RADIO_VCFL:
			case STREAMED_SOUND_RADIO_WAVE_103:
			case STREAMED_SOUND_RADIO_FRESH_105:
			case STREAMED_SOUND_RADIO_ESPANTOSO:
			case STREAMED_SOUND_RADIO_EMOTION:
			case STREAMED_SOUND_MISSION_COMPLETED:
				m_aTracks[m_nPlayingTrack].m_nPosition = 0;
				m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
				cMusicStreamer::PlayFile(m_nCustomTrackMode, m_nPlayingTrack, 0, false, 1);
				break;
			case STREAMED_SOUND_CUSTOM_TRACK:
				m_nCustomTrackMode = 1;
				cMusicStreamer::PlayFile(m_nCustomTrackMode, m_nPlayingTrack, 0, false, 1);
				break;
			}
		} else {
			if (m_nVolumeLatency > 0)
				m_nVolumeLatency--;
			else {
				if (m_bFadeInFrontendTrack && TheCamera.GetScreenFadeStatus() != FADE_2 &&
					SampleManager.GetMusicFadeVolume() < 126) {
					SampleManager.SetMusicFadeVolume(SampleManager.GetMusicFadeVolume() + 10);
					if (SampleManager.GetMusicFadeVolume() > MAX_VOLUME) {
						m_bFadeInFrontendTrack = FALSE;
						SampleManager.SetMusicFadeVolume(MAX_VOLUME);
					}
				}
				if (m_nCurrentVolume < m_nMaxVolume)
					m_nCurrentVolume = MinV<int32>(m_nMaxVolume, m_nCurrentVolume + 6);
				cMusicStreamer::SetVolumeAndPan(m_nCurrentVolume, 63, 30, FALSE, FALSE);
			}
		}
	}
}

inline void
PlayFrontEnd(uint16 sound)
{
	AudioManager.PlayOneShot(AudioManager.m_nFrontEndEntity, sound, 0.0f, 1.0f);
}

void
cMusicManager::ServiceGameMode()
{
	static uint32 nLastStaticTime = 0;
	m_bTrackServiced = FALSE;
	m_bInAmbientZone = FALSE;
	CPed *ped = FindPlayerPed();
	CVehicle *vehicle = AudioManager.FindVehicleOfPlayer();
	m_bRadioStreamReady = m_bGameplayAllowsRadio;
	m_bGameplayAllowsRadio = FALSE;
	switch (CGame::currArea) {
	case AREA_HOTEL:
	case AREA_STRIP_CLUB:
	case AREA_DIRT:
	case AREA_BLOOD:
	case AREA_OVALRING:
	case AREA_MALIBU_CLUB: m_bGameplayAllowsRadio = FALSE; break;
	default:
		if (SampleManager.m_nMusicVolume == 0)
			m_bGameplayAllowsRadio = FALSE;
		else if (PlayerInCar())
			m_bGameplayAllowsRadio = TRUE;
		break;
	}
	bool8 jumped = FALSE;
	if (m_bGameplayAllowsRadio && !m_bSavedAnnouncementInProgress) {
		if (ped && ped->m_nPedState != PED_DIE && ped->m_nPedState != PED_DEAD) {
			if (vehicle && vehicle->m_modelIndex == MI_FIRETRUCK)
				jumped = CPad::GetPad(0)->GetCarGunFired() != 0;
			if ((CPad::GetPad(0)->ChangeStationUpJustDown() || CPad::GetPad(0)->ChangeStationDownJustDown()) &&
				!jumped && vehicle && !UsesNoRadio(vehicle) && !UsesPoliceRadio(vehicle)) {
				gRetuneCounter = 25;
				if (CPad::GetPad(0)->ChangeStationUpJustDown()) {
					gNumRetunePresses++;
					if (m_nPlayingTrack == STREAMED_SOUND_CUSTOM_TRACK) {
						cUserTracks::Instance()->NextTrack();
						m_nCustomTrackMode = 1;
					}
				} else {
					gNumRetunePresses += NUM_RADIOS;
					if (m_nPlayingTrack == STREAMED_SOUND_CUSTOM_TRACK) {
						cUserTracks::Instance()->PreviousTrack();
						m_nCustomTrackMode = 1;
					}
				}
				if ((uint32)gNumRetunePresses >= NUM_RADIOS + 1)
					gNumRetunePresses -= NUM_RADIOS + 1;
			}
		}
	} else {
		nFramesSinceCutsceneEnded = -1;
		gNumRetunePresses = 0;
		gRetuneCounter = 0;
		m_bSetNextStation = FALSE;
		if (m_bAnnouncementInProgress) {
			m_bSavedAnnouncementInProgress = m_bAnnouncementInProgress;
			m_nSavedAnnouncement = m_nAnnouncement;
			if (!m_bUserResumedGame)
				m_nAnnouncementPos = SampleManager.GetStreamedFilePosition();
			m_aTracks[m_nAnnouncement].m_nPosition = m_nAnnouncementPos;
			m_aTracks[m_nAnnouncement].m_nLastPosCheckTimer = 0;
		}
	}
	if (m_bUserResumedGame) {
		m_bRadioStreamReady = FALSE;
		m_bUserResumedGame = FALSE;
	}
	if (m_nPlayingTrack == NO_TRACK && m_nFrontendTrack == NO_TRACK)
		m_bRadioStreamReady = FALSE;
	uint32 announcementPos = 0;
	if (m_bSavedAnnouncementInProgress && PlayerInCar()) {
		m_bRadioStreamReady = TRUE;
		m_bSavedAnnouncementInProgress = FALSE;
		m_bAnnouncementInProgress = FALSE;
		m_nAnnouncement = m_nSavedAnnouncement;
		announcementPos = m_nAnnouncementPos;
	}
	if (m_bGameplayAllowsRadio) {
		if (m_bRadioStreamReady) {
			if (m_nAnnouncement < TOTAL_STREAMED_SOUNDS) {
				bool8 ready = TRUE;
				if (!m_bAnnouncementInProgress && m_nFrontendTrack != m_nPlayingTrack)
					ready = FALSE;
				if (ready && ServiceAnnouncement(announcementPos)) {
					if (m_bAnnouncementInProgress) {
						m_bSetNextStation = FALSE;
						gNumRetunePresses = 0;
						gRetuneCounter = 0;
						UpdateTrackTimers();
						return;
					}
					if (m_nAnnouncement == NO_TRACK) {
						m_nNextTrack = NO_TRACK;
						m_nFrontendTrack = GetCarTuning();
						m_bSetNextStation = FALSE;
						gNumRetunePresses = 0;
						gRetuneCounter = 0;
					}
				}
			}
			if (m_bRadioSetByScript) {
				if (UsesNoRadio(vehicle))
					m_nFrontendTrack = RADIO_OFF;
				else if (UsesPoliceRadio(vehicle))
					m_nFrontendTrack = STREAMED_SOUND_RADIO_POLICE;
				else {
					m_nFrontendTrack = m_nRadioStationScript;
					vehicle->m_nRadioStation = m_nRadioStationScript;
				}
				if (m_nRadioPosition != -1) {
					m_aTracks[m_nFrontendTrack].m_nPosition = m_nRadioPosition;
					m_aTracks[m_nFrontendTrack].m_nLastPosCheckTimer = 0;
				}
				gNumRetunePresses = 0;
				gRetuneCounter = 0;
				m_bSetNextStation = FALSE;
			} else {
				if (gNumRetunePresses != 0) {
					gRetuneCounter--;
					if (gRetuneCounter == 0) {
						m_bSetNextStation = TRUE;
						gRetuneCounter = 0;
					}
				} else if (gRetuneCounter != 0)
					gRetuneCounter--;
				if (gRetuneCounter != 0 && m_nPlayingTrack != STREAMED_SOUND_CUSTOM_TRACK &&
					!cUserTracks::Instance()->IsActive()) {
					uint32 station = vehicle->m_nRadioStation + gNumRetunePresses;
					while (station >= NUM_RADIOS + 1)
						station -= NUM_RADIOS + 1;
					if (station == RADIO_OFF) {
						if (gRetuneCounter == 24)
							unk_1 = TRUE;
					} else {
						if (unk_1)
							unk_1 = FALSE;
						if (CTimer::GetTimeInMilliseconds() > nLastStaticTime + 100) {
							PlayFrontEnd(195);
							nLastStaticTime = CTimer::GetTimeInMilliseconds();
						}
						AudioManager.DoPoliceRadioCrackle();
					}
				}
				if (m_bSetNextStation) {
					int32 oldTrack = m_nFrontendTrack;
					unk_618 = 75;
					m_nFrontendTrack = GetNextCarTuning();
					if (oldTrack != m_nFrontendTrack && (oldTrack == RADIO_OFF || m_nFrontendTrack == RADIO_OFF)) {
						if (oldTrack != RADIO_OFF)
							unk_618 = 0;
						PlayFrontEnd(178);
					}
					gRetuneCounter = 0;
					gNumRetunePresses = 0;
				}
			}
			if (m_nFrontendTrack >= STREAMED_SOUND_CITY_AMBIENT && m_nFrontendTrack <= 30)
				SetUpCorrectAmbienceTrack();
			if (!m_bTrackServiced)
				ServiceTrack(vehicle, ped);
			if (m_bSetNextStation)
				m_bSetNextStation = FALSE;
		} else {
			if (vehicle) {
				if (m_bRadioSetByScript) {
					if (UsesNoRadio(vehicle))
						m_nFrontendTrack = RADIO_OFF;
					else if (UsesPoliceRadio(vehicle))
						m_nFrontendTrack = STREAMED_SOUND_RADIO_POLICE;
					else {
						m_nFrontendTrack = m_nRadioStationScript;
						vehicle->m_nRadioStation = m_nRadioStationScript;
					}
					if (m_nRadioPosition != -1) {
						m_aTracks[m_nFrontendTrack].m_nPosition = m_nRadioPosition;
						m_aTracks[m_nFrontendTrack].m_nLastPosCheckTimer = 0;
					}
					m_bRadioSetByScript = FALSE;
				} else {
					m_nFrontendTrack = GetCarTuning();
					if (m_nFrontendTrack < NUM_RADIOS)
						cPreferences::Instance()->SetRadioStation(m_nFrontendTrack);
				}
			} else
				m_nFrontendTrack = STREAMED_SOUND_RADIO_EMOTION;
		}
	} else {
		if (m_bAnnouncementInProgress) {
			cMusicStreamer::StopPlayFile(false);
			if (cMusicStreamer::IsFilePlaying()) {
				UpdateTrackTimers();
				return;
			}
			g_bAnnouncementReadPosAlready = FALSE;
			m_nAnnouncement = NO_TRACK;
			m_bAnnouncementInProgress = FALSE;
			m_nNextTrack = NO_TRACK;
			m_nFrontendTrack = NO_TRACK;
			m_nPlayingTrack = NO_TRACK;
		}
		SetUpCorrectAmbienceTrack();
		if (!m_bTrackServiced)
			ServiceTrack(nil, ped);
	}
	UpdateTrackTimers();
	m_bClockTickPlaying = 0;
}

void
cMusicManager::unk_18A240()
{
	unk_618 = 0;
}

void
cMusicManager::SetUpCorrectAmbienceTrack()
{
	if (FindAmbientZone() && m_nFrontendTrack != NO_TRACK)
		return;
	switch (CGame::currArea) {
	case AREA_MAIN_MAP:
	case AREA_EVERYWHERE:
		if (CTheScripts::RiotIntensity != 0 &&
			(TheCamera.GetPosition() - vecRiotPosition).MagnitudeSqr() < 65.0f * 65.0f) {
			m_nFrontendTrack = STREAMED_SOUND_LAW4RIOT_AMBIENT;
			break;
		}
		if (CWaterLevel::NearWater() == 19) {
			if (gWaterAmbienceCounter > 0)
				gWaterAmbienceCounter--;
		} else
			gWaterAmbienceCounter = 20;
		if (CWaterLevel::NearWater() <= 0) {
			if (gWaterAmbienceCounter == 0)
				goto water;
			if ((CWeather::OldWeatherType == WEATHER_HURRICANE || CWeather::NewWeatherType == WEATHER_HURRICANE) &&
				CWeather::Wind > 1.0f)
				m_nFrontendTrack = STREAMED_SOUND_HAVANA_CITY_AMBIENT;
			else
				m_nFrontendTrack = STREAMED_SOUND_CITY_AMBIENT;
		} else if (gWaterAmbienceCounter == 0) {
		water:
			if (CCullZones::bAtBeachForAudio) {
				if ((CWeather::OldWeatherType == WEATHER_HURRICANE || CWeather::NewWeatherType == WEATHER_HURRICANE) &&
					CWeather::Wind > 1.0f)
					m_nFrontendTrack = STREAMED_SOUND_HAVANA_BEACH_AMBIENT;
				else
					m_nFrontendTrack = STREAMED_SOUND_WATER_AMBIENT;
			} else if ((CWeather::OldWeatherType == WEATHER_HURRICANE ||
						   CWeather::NewWeatherType == WEATHER_HURRICANE) &&
				CWeather::Wind > 1.0f)
				m_nFrontendTrack = STREAMED_SOUND_HAVANA_WATER_AMBIENT;
			else
				m_nFrontendTrack = STREAMED_SOUND_WATER_AMBIENT;
		}
		break;
	case AREA_STRIP_CLUB: m_nFrontendTrack = STREAMED_SOUND_STRIPCLUB_AMBIENT; break;
	case AREA_MALL: m_nFrontendTrack = STREAMED_SOUND_MALL_AMBIENT; break;
	case AREA_DIRT:
	case AREA_BLOOD:
	case AREA_OVALRING: m_nFrontendTrack = STREAMED_SOUND_DIRTRING_AMBIENT; break;
	case AREA_HOTEL:
	case AREA_MANSION: m_nFrontendTrack = STREAMED_SOUND_HOTEL_AMBIENT; break;
	case AREA_MALIBU_CLUB: m_nFrontendTrack = STREAMED_SOUND_MALIBU_AMBIENT; break;
	case AREA_BANK: m_nFrontendTrack = STREAMED_SOUND_BEACH_AMBIENT; break;
	case AREA_LAWYERS:
	case AREA_COFFEE_SHOP:
	case AREA_CONCERT_HALL:
	case AREA_STUDIO:
	case AREA_RIFLE_RANGE:
	case AREA_BIKER_BAR:
	case AREA_POLICE_STATION:
	default: m_nFrontendTrack = 30; break;
	}
}

float
GetHeightScale()
{
	float z = TheCamera.GetPosition().z;
	if (z <= 20.0f)
		return 1.0f;
	if (z >= 90.0f)
		return 0.0f;
	return 1.0f - (z - 20.0f) / 70.0f;
}

void
cMusicManager::ComputeAmbienceVol(uint8 reset, uint8 &outVolume)
{
	static float fVol = 0.0f;
	float vol;
	float fHeightScale = GetHeightScale();
	if (CTheScripts::RiotIntensity > 0) {
		CVector pos = TheCamera.GetPosition();
		CVector dist = pos - vecRiotPosition;
		float distSq = dist.MagnitudeSqr();
		if (distSq < 100.0f * 100.0f) {
			if (distSq < 65.0f * 65.0f) {
				if (distSq < 20.0f * 20.0f)
					outVolume = (uint8)(fHeightScale * 127.0f) * CTheScripts::RiotIntensity / 127;
				else {
					distSq = Sqrt(distSq);
					vol = (distSq - 20.0f) / 45.0f;
					vol = 1.0f - vol;
					float volume = vol * 127.0f;
					outVolume = (uint8)(fHeightScale * volume) * CTheScripts::RiotIntensity / 127;
				}
			} else {
				distSq = Sqrt(distSq);
				vol = distSq - 65.0f;
				vol /= 35.0f;
				float volume = vol * 127.0f;
				outVolume = fHeightScale * volume;
			}
			return;
		}
	}
	if (reset)
		fVol = 0.0f;
	else if (fVol < 40.0f) {
		if (m_nPlayingTrack >= STREAMED_SOUND_HAVANA_CITY_AMBIENT &&
			m_nPlayingTrack <= STREAMED_SOUND_HAVANA_BEACH_AMBIENT)
			fVol += 20.0f;
		else
			fVol += 40.0f / 60.0f;
		if (fVol > 40.0f)
			fVol = 40.0f;
	}
	if (m_nFrontendTrack == STREAMED_SOUND_WATER_AMBIENT) {
		vol = CWaterLevel::NearWater() / 20.0f;
		outVolume = vol * 40.0f;
		if (CGame::currArea == AREA_MANSION)
			outVolume >>= 2;
	} else if (m_nFrontendTrack == STREAMED_SOUND_CITY_AMBIENT) {
		vol = gWaterAmbienceCounter / 20.0f;
		outVolume = vol * 40.0f;
		if (CGame::currArea == AREA_MANSION)
			outVolume >>= 2;
	} else if (m_nFrontendTrack == STREAMED_SOUND_HOTEL_AMBIENT) {
		outVolume = (uint8)(fVol * fHeightScale) * 0.3f;
	} else
		outVolume = fVol * fHeightScale;
	ComputeZoneAmbienceVol(reset, outVolume);
}

bool
cMusicManager::ServiceAnnouncement(uint32 pos)
{
	if (m_bAnnouncementInProgress) {
		if (!cMusicStreamer::IsFilePlaying()) {
			if (m_nPlayingTrack != NO_TRACK) {
				m_bAnnouncementInProgress = FALSE;
				m_nAnnouncement = NO_TRACK;
				m_nAnnouncementPos = 0;
				m_bSavedAnnouncementInProgress = FALSE;
				m_nPlayingTrack = NO_TRACK;
				m_nSavedAnnouncement = NO_TRACK;
				cMusicStreamer::SetVolumeAndPan(MAX_VOLUME, 63, 30, FALSE, FALSE);
			} else
				cMusicStreamer::PlayFile(
					m_nCustomTrackMode, m_nNextTrack, m_nAnnouncementPos != 0 ? m_nAnnouncementPos : pos, false, 1);
		} else {
			m_nPlayingTrack = m_nNextTrack;
			if (AudioManager.ShouldDuckMissionAudio(0) || AudioManager.ShouldDuckMissionAudio(1) ||
				AudioManager.ShouldDuckMissionAudio(2) || AudioManager.ShouldDuckMissionAudio(3) ||
				AudioManager.ShouldDuckMissionAudio(4))
				cMusicStreamer::SetVolumeAndPan(20, 63, 30, FALSE, FALSE);
			else
				cMusicStreamer::SetVolumeAndPan(MAX_VOLUME, 63, 30, FALSE, FALSE);
		}
	} else if (cMusicStreamer::IsFilePlaying()) {
		if (m_nPlayingTrack != NO_TRACK && !g_bAnnouncementReadPosAlready) {
			RecordRadioStats();
			m_aTracks[m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
			m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
			g_bAnnouncementReadPosAlready = TRUE;
		}
		cMusicStreamer::StopPlayFile(false);
		m_bTrackServiced = TRUE;
	} else {
		g_bAnnouncementReadPosAlready = FALSE;
		m_nNextTrack = m_nAnnouncement;
		m_nPlayingTrack = NO_TRACK;
		cMusicStreamer::PlayFile(
			m_nCustomTrackMode, m_nNextTrack, m_nAnnouncementPos != 0 ? m_nAnnouncementPos : pos, false, 1);
		cMusicStreamer::SetVolumeAndPan(MAX_VOLUME, 63, 30, FALSE, FALSE);
		m_bAnnouncementInProgress = TRUE;
	}
	return true;
}

void
cMusicManager::ServiceTrack(CVehicle *veh, CPed *ped)
{
	static bool8 bRadioStatsRecorded = FALSE;
	static bool8 bRadioStatsRecorded2 = FALSE;
	uint8 volume;
	if (!m_bTrackChangeStarted)
		m_nNextTrack = m_nFrontendTrack;
	if (gRetuneCounter != 0 || m_bSetNextStation) {
		if (cMusicStreamer::IsFilePlaying()) {
			if (m_nPlayingTrack != NO_TRACK && !bRadioStatsRecorded) {
				m_aTracks[m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
				m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
				RecordRadioStats();
				bRadioStatsRecorded = TRUE;
			}
			cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE, FALSE);
			cMusicStreamer::StopPlayFile(false);
		}
		return;
	}
	if (bRadioStatsRecorded) {
		bRadioStatsRecorded = FALSE;
		m_nPlayingTrack = NO_TRACK;
	}
	if (m_nNextTrack != m_nPlayingTrack || m_bRadioSetByScript) {
		m_bTrackChangeStarted = TRUE;
		cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE, FALSE);
		if (AudioManager.m_FrameCounter & 1)
			return;
		m_bRadioSetByScript = FALSE;
		if (!m_bVerifyNextTrackStartedToPlay && cMusicStreamer::IsFilePlaying()) {
			if (m_nPlayingTrack != NO_TRACK && !bRadioStatsRecorded2) {
				m_aTracks[m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
				m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
				bRadioStatsRecorded2 = TRUE;
				RecordRadioStats();
			}
			cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE, FALSE);
			cMusicStreamer::StopPlayFile(false);
		} else {
			bRadioStatsRecorded2 = FALSE;
			if (cMusicStreamer::IsFilePlaying()) {
				m_nPlayingTrack = m_nNextTrack;
				m_bVerifyNextTrackStartedToPlay = FALSE;
				m_bTrackChangeStarted = FALSE;
				if (veh) {
					if (veh->m_nRadioStation >= STREAMED_SOUND_CITY_AMBIENT && veh->m_nRadioStation <= 30)
						veh->m_nRadioStation = RADIO_OFF;
					else
						veh->m_nRadioStation = m_nPlayingTrack;
				}
			} else {
				uint32 pos = GetTrackStartPos(m_nNextTrack);
				if (m_nNextTrack != NO_TRACK) {
					cMusicStreamer::PlayFile(m_nCustomTrackMode, m_nNextTrack, pos, false, 1);
					if ((m_nFrontendTrack >= STREAMED_SOUND_CITY_AMBIENT && m_nFrontendTrack <= 30) ||
						m_bInAmbientZone) {
						ComputeAmbienceVol(TRUE, volume);
						cMusicStreamer::SetVolumeAndPan(volume, 63, 30, TRUE, FALSE);
					} else {
						m_nVolumeLatency = 0;
						m_nCurrentVolume = 0;
						m_nMaxVolume = MAX_VOLUME;
						cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE, FALSE);
					}
					SetStartListenTime(m_nNextTrack);
					m_bVerifyNextTrackStartedToPlay = TRUE;
				}
			}
		}
		return;
	}
	if (!cMusicStreamer::IsFilePlaying()) {
		if (m_nPlayingTrack < 31) {
			m_aTracks[m_nPlayingTrack].m_nPosition = 0;
			m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
			cMusicStreamer::PlayFile(m_nCustomTrackMode, m_nPlayingTrack, 0, false, 1);
		} else if (m_nPlayingTrack == STREAMED_SOUND_CUSTOM_TRACK) {
			m_nCustomTrackMode = 1;
			cMusicStreamer::PlayFile(m_nCustomTrackMode, m_nPlayingTrack, 0, false, 1);
		}
	}
	bool duck = false;
	if (AudioManager.ShouldDuckMissionAudio(0) || AudioManager.ShouldDuckMissionAudio(1) ||
		AudioManager.ShouldDuckMissionAudio(2) || AudioManager.ShouldDuckMissionAudio(3) ||
		AudioManager.ShouldDuckMissionAudio(4))
		duck = true;
	if ((m_nPlayingTrack >= STREAMED_SOUND_CITY_AMBIENT && m_nPlayingTrack <= 30) || (m_bInAmbientZone && !duck)) {
		ComputeAmbienceVol(FALSE, volume);
		cMusicStreamer::SetVolumeAndPan(volume, 63, 30, TRUE, FALSE);
		return;
	}
	if (CTimer::GetIsSlowMotionActive()) {
		if (TheCamera.pTargetEntity) {
			CVector dist;
			dist = TheCamera.pTargetEntity->GetPosition() - TheCamera.GetPosition();
			float distSq = dist.MagnitudeSqr();
			if (distSq < 55.0f * 55.0f) {
				if (distSq < 10.0f * 10.0f) {
					if (AudioManager.ShouldDuckMissionAudio(0) || AudioManager.ShouldDuckMissionAudio(1) ||
						AudioManager.ShouldDuckMissionAudio(2) || AudioManager.ShouldDuckMissionAudio(3) ||
						AudioManager.ShouldDuckMissionAudio(4))
						cMusicStreamer::SetVolumeAndPan(m_nCurrentVolume >> 2, 63, 30, FALSE, FALSE);
					else if (gRetuneCounter != 0)
						cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE, FALSE);
					else
						cMusicStreamer::SetVolumeAndPan(m_nCurrentVolume, 63, 30, FALSE, FALSE);
				} else {
					volume = m_nCurrentVolume * ((45.0f - (Sqrt(distSq) - 10.0f)) / 45.0f);
					if (AudioManager.ShouldDuckMissionAudio(0) || AudioManager.ShouldDuckMissionAudio(1) ||
						AudioManager.ShouldDuckMissionAudio(2) || AudioManager.ShouldDuckMissionAudio(3) ||
						AudioManager.ShouldDuckMissionAudio(4))
						volume >>= 2;
					uint8 pan;
					if (volume != 0) {
						CVector trans;
						AudioManager.TranslateEntity(&TheCamera.pTargetEntity->GetPosition(), &trans);
						pan = AudioManager.ComputePan(55.0f, &trans);
					} else
						pan = 0;
					if (gRetuneCounter != 0)
						volume = 0;
					cMusicStreamer::SetVolumeAndPan(volume, pan, 30, FALSE, FALSE);
				}
			} else
				cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE, FALSE);
		}
	} else {
		int8 next = m_nNextTrack;
		if (next == m_nPlayingTrack && ((uint8)next < NUM_RADIOS || (next >= 33 && next <= 52)) &&
			m_nFrontendTrack >= NUM_RADIOS && m_bTrackChangeStarted && !PlayerInCar() && !m_bInAmbientZone)
			m_bTrackChangeStarted = FALSE;
		int32 duckedVolume = 20;
		if (m_bInAmbientZone) {
			ComputeAmbienceVol(FALSE, volume);
			duckedVolume = volume >> 2;
		}
		if (SpecialFullVolumeTrack())
			cMusicStreamer::SetVolumeAndPan(MAX_VOLUME, 63, 30, FALSE, FALSE);
		else if (duck) {
			if (m_nCurrentVolume < duckedVolume)
				cMusicStreamer::SetVolumeAndPan(m_nCurrentVolume, 63, 30, FALSE, FALSE);
			else
				cMusicStreamer::SetVolumeAndPan(duckedVolume, 63, 30, FALSE, FALSE);
			nFramesSinceCutsceneEnded = 0;
		} else {
			if (nFramesSinceCutsceneEnded != -1) {
				if (nFramesSinceCutsceneEnded < 20) {
					if (m_nCurrentVolume < duckedVolume)
						volume = m_nCurrentVolume;
					else
						volume = duckedVolume;
					nFramesSinceCutsceneEnded++;
				} else if (nFramesSinceCutsceneEnded < 40) {
					volume = duckedVolume + 5 * (nFramesSinceCutsceneEnded - 20);
					if (m_nCurrentVolume < volume)
						volume = m_nCurrentVolume;
					nFramesSinceCutsceneEnded++;
				} else {
					nFramesSinceCutsceneEnded = -1;
					volume = m_nCurrentVolume;
				}
			} else
				volume = m_nCurrentVolume;
			if (gRetuneCounter != 0)
				volume = 0;
			cMusicStreamer::SetVolumeAndPan(volume, 63, 30, FALSE, FALSE);
		}
	}
	if (m_nVolumeLatency > 0)
		m_nVolumeLatency--;
	else if (m_nCurrentVolume < m_nMaxVolume)
		m_nCurrentVolume = MinV<int32>(m_nMaxVolume, m_nCurrentVolume + 6);
}

bool
cMusicManager::SpecialFullVolumeTrack()
{
	return false;
}

void
cMusicManager::PreloadCutSceneMusic(uint8 track)
{
	if (m_bIsInitialised && !m_bDisabled && track < TOTAL_STREAMED_SOUNDS && m_nMusicMode == MUSICMODE_CUTSCENE) {
		AudioManager.ResetPoliceRadio();
		cMusicStreamer::StopPlayFile(false);
		for (int32 i = 0; i < 5; i++) {
			CdStreamUpdate();
			unk_21C258();
		}
		while (cMusicStreamer::IsFilePlaying()) {
			cMusicStreamer::StopFileNow(false);
			DelayThread(1000);
		}
		cMusicStreamer::PlayFile(m_nCustomTrackMode, track, 0, true, 1);
		cMusicStreamer::SetVolumeAndPan(MAX_VOLUME, 63, 30, TRUE, FALSE);
		m_nPlayingTrack = track;
	}
}

void
cMusicManager::PlayPreloadedCutSceneMusic()
{
	if (m_bIsInitialised && !m_bDisabled && m_nMusicMode == MUSICMODE_CUTSCENE) {
		if (m_bAnnouncementInProgress) {
			g_bAnnouncementReadPosAlready = FALSE;
			m_nAnnouncement = NO_TRACK;
			m_bAnnouncementInProgress = FALSE;
			m_nNextTrack = NO_TRACK;
			m_nFrontendTrack = NO_TRACK;
			m_nPlayingTrack = NO_TRACK;
		}
		cMusicStreamer::PlayPreLoadedFile();
	}
}

void
cMusicManager::StopCutSceneMusic()
{
	if (m_bIsInitialised && !m_bDisabled && m_nMusicMode == MUSICMODE_CUTSCENE) {
		while (cMusicStreamer::IsFilePlaying()) {
			cMusicStreamer::StopPlayFile(false);
			DelayThread(1000);
		}
		m_nPlayingTrack = NO_TRACK;
	}
}

void
cMusicManager::PlayFrontEndTrack(uint8 track, uint8 loopFlag, uint8 unk)
{
	if (track == STREAMED_SOUND_110) {
		unk_610 = 0;
		m_nPlayingTrack = RADIO_OFF;
	}
	if (track == STREAMED_SOUND_MISSION_COMPLETED)
		m_bFadeInFrontendTrack = TRUE;
	else
		m_bFadeInFrontendTrack = FALSE;
	m_bRestoreUserTracks = FALSE;
	if (cUserTracks::Instance()->IsActive()) {
		if (unk) {
			if (cMusicStreamer::IsFilePlaying())
				cMusicStreamer::StopPlayFile(false);
			cUserTracks::Instance()->SetActive(false);
			m_bRestoreUserTracks = TRUE;
		} else {
			track = STREAMED_SOUND_CUSTOM_TRACK;
			loopFlag = FALSE;
		}
	}
	if (m_bIsInitialised && !m_bDisabled && track < TOTAL_STREAMED_SOUNDS &&
		(m_nUpcomingMusicMode == MUSICMODE_FRONTEND || m_nMusicMode == MUSICMODE_FRONTEND)) {
		if (m_nUpcomingMusicMode == m_nMusicMode && m_bMusicModeChangeStarted)
			m_bMusicModeChangeStarted = FALSE;
		m_nFrontendTrack = track;
		m_FrontendLoopFlag = loopFlag;
		if (m_nMusicMode != MUSICMODE_FRONTEND)
			m_bEarlyFrontendTrack = TRUE;
	}
}

void
cMusicManager::StopFrontEndTrack()
{
	if (m_nUpcomingMusicMode == MUSICMODE_FRONTEND || m_nMusicMode == MUSICMODE_FRONTEND)
		m_nFrontendTrack = NO_TRACK;
}

void
cMusicManager::PlayAnnouncement(uint8 announcement)
{
	if (m_bIsInitialised && !m_bDisabled && !m_bAnnouncementInProgress)
		m_nAnnouncement = announcement;
}

void
cMusicManager::UpdateTrackTimers()
{
	for (uint8 i = 0; i < 53; i++)
		m_aTracks[i].m_nLastPosCheckTimer++;
}

uint32
cMusicManager::GetTrackStartPos(uint8 track)
{
	uint32 pos = m_aTracks[track].m_nPosition + m_aTracks[track].m_nLastPosCheckTimer * 1500 + 100;
	if (track >= 21 && track <= 28)
		pos = m_aTracks[track].m_nPosition;
	else if (track >= NUM_RADIOS)
		pos = 0;
	if (pos > m_aTracks[track].m_nLength && track != 23)
		pos %= m_aTracks[track].m_nLength;
	return pos;
}

bool
cMusicManager::PlayerInCar()
{
	CVehicle *vehicle = AudioManager.FindVehicleOfPlayer();
	CPed *ped = FindPlayerPed();
	if (vehicle == nil)
		return false;
	if (ped->m_nPedState == PED_DRAG_FROM_CAR || ped->m_nPedState == PED_EXIT_CAR || ped->m_nPedState == PED_ARRESTED)
		return false;
	if (ped->bKnockedUpIntoAir || ped->bKnockedOffBike)
		return false;
	if (vehicle->GetStatus() == STATUS_WRECKED)
		return false;
	switch ((uint32)vehicle->m_modelIndex) {
	default: return true;
	case MI_BMXBOY:
	case MI_BMXGIRL:
	case MI_RHINO:
	case MI_FORKLIFT:
	case (uint32)MI_TRAIN: return false;
	}
}

uint8
cMusicManager::GetCarTuning()
{
	CVehicle *veh = AudioManager.FindVehicleOfPlayer();
	if (veh) {
		if (UsesNoRadio(veh))
			return RADIO_OFF;
		if (UsesPoliceRadio(veh))
			return STREAMED_SOUND_RADIO_POLICE;
		if (cUserTracks::Instance()->IsActive())
			return STREAMED_SOUND_CUSTOM_TRACK;
		if (veh->m_nRadioStation == STREAMED_SOUND_CUSTOM_TRACK)
			return cPreferences::Instance()->GetRadioStation();
		return veh->m_nRadioStation;
	}
	return RADIO_OFF;
}

uint8
cMusicManager::GetNextCarTuning()
{
	CVehicle *veh = AudioManager.FindVehicleOfPlayer();
	if (veh) {
		if (UsesNoRadio(veh))
			return RADIO_OFF;
		if (UsesPoliceRadio(veh))
			return STREAMED_SOUND_RADIO_POLICE;
		if (cUserTracks::Instance()->IsActive())
			return STREAMED_SOUND_CUSTOM_TRACK;
		if (gNumRetunePresses != 0) {
			veh->m_nRadioStation += gNumRetunePresses;
			while (veh->m_nRadioStation >= NUM_RADIOS + 1)
				veh->m_nRadioStation -= NUM_RADIOS + 1;
			cPreferences::Instance()->SetRadioStation(veh->m_nRadioStation);
			gNumRetunePresses = 0;
		}
		if (veh->m_nRadioStation == STREAMED_SOUND_CUSTOM_TRACK)
			return cPreferences::Instance()->GetRadioStation();
		return veh->m_nRadioStation;
	}
	return RADIO_OFF;
}

bool
cMusicManager::UsesNoRadio(CVehicle *veh)
{
	switch (veh->m_modelIndex) {
	case MI_SIREN_992:
	case MI_ELECTRAP:
	case MI_FBICAR:
	case MI_FIRETRUCK:
	case MI_POLICE:
	case MI_PREDATOR:
	case MI_AMBULAN:
	case MI_ENFORCER:
	case MI_POLMAV:
	case MI_HUNTER:
	case MI_CHOPPER: return true;
	}
	return false;
}

bool
cMusicManager::UsesPoliceRadio(CVehicle *veh)
{
	switch ((uint32)veh->m_modelIndex) {
	// 4CD2A8, set by SET_PLAYER_HAS_MET_DEBBIE_HARRY
	case (uint32)MI_KAUFMAN: return CTheScripts::bPlayerHasMetDebbieHarry != 0;
	}
	return false;
}

void
cMusicManager::SetStartListenTime(uint32 track)
{
	if (track < NUM_RADIOS)
		m_nLastTrackServiceTime = CTimer::GetTimeInMillisecondsPauseMode();
}

void
cMusicManager::RecordRadioStats()
{
}

float *
cMusicManager::GetListenTimeArray()
{
	return aListenTimeArray;
}

uint32
cMusicManager::GetFavouriteRadioStation()
{
	uint32 favstation = 0;
	float favtime = aListenTimeArray[0];
	for (uint32 i = 1; i < NUM_RADIOS; i++) {
		if (aListenTimeArray[i] > favtime) {
			favtime = aListenTimeArray[i];
			favstation = i;
		}
	}
	return favstation;
}

extern uint16 gUserTrackName[];
bool
cMusicManager::StationsAreSame(const uint16 *station1, const uint16 *station2) const
{
	if (cUserTracks::Instance()->IsActive()) {
		if (station2 != gUserTrackName)
			return true;
		return cUserTracks::Instance()->GetCurrentTrack() == m_nDisplayedUserTrack;
	}
	return station1 == station2;
}

void
cMusicManager::DisplayRadioStationName()
{
	static uint16 *pCurrentStation = nil;
	static uint8 cDisplay = 0;
	static uint8 nNumDisplays = 5;
	static uint8 nHelpMessageDelay = 0;
	if (!(!CTimer::m_UserPause && !CTimer::m_CodePause && !TheCamera.m_WideScreenOn)) {
		nNumDisplays = 5;
		return;
	}
	if (!(PlayerInCar() &&
			(!FindPlayerVehicle() ||
				(!FindPlayerVehicle()->bIsLawEnforcer && FindPlayerVehicle()->m_modelIndex != MI_POLMAV &&
					FindPlayerVehicle()->m_modelIndex != MI_PREDATOR &&
					FindPlayerVehicle()->m_modelIndex != MI_POLICE &&
					FindPlayerVehicle()->m_modelIndex != MI_ENFORCER &&
					FindPlayerVehicle()->m_modelIndex != MI_ELECTRAP &&
					FindPlayerVehicle()->m_modelIndex != MI_CHOPPER &&
					FindPlayerVehicle()->m_modelIndex != MI_FIRETRUCK &&
					FindPlayerVehicle()->m_modelIndex != MI_POLMAV &&
					FindPlayerVehicle()->m_modelIndex != MI_HUNTER)))) {
		nNumDisplays = 5;
		return;
	}
	CVehicle *vehicle = AudioManager.FindVehicleOfPlayer();
	if (!vehicle) {
		nNumDisplays = 5;
		return;
	}
	uint8 station = vehicle->m_nRadioStation;
	uint8 track;
	if (station >= STREAMED_SOUND_CITY_AMBIENT && station <= 30)
		station = RADIO_OFF;
	if (station > 10 && station != STREAMED_SOUND_CUSTOM_TRACK) {
		nNumDisplays = 5;
		return;
	}
	if (gNumRetunePresses != 0 && m_nFrontendTrack != STREAMED_SOUND_CUSTOM_TRACK) {
		track = station + gNumRetunePresses;
		while (track >= NUM_RADIOS + 1)
			track -= NUM_RADIOS + 1;
	} else
		track = m_nFrontendTrack;
	uint16 *name;
	switch (track) {
	case STREAMED_SOUND_RADIO_FLASH_FM: name = TheText.Get("FEA_FM0"); break;
	case STREAMED_SOUND_RADIO_VROCK: name = TheText.Get("FEA_FM1"); break;
	case STREAMED_SOUND_RADIO_PARADISE_FM: name = TheText.Get("FEA_FM2"); break;
	case STREAMED_SOUND_RADIO_VCPR: name = TheText.Get("FEA_FM3"); break;
	case STREAMED_SOUND_RADIO_VCFL: name = TheText.Get("FEA_FM4"); break;
	case STREAMED_SOUND_RADIO_WAVE_103: name = TheText.Get("FEA_FM5"); break;
	case STREAMED_SOUND_RADIO_FRESH_105: name = TheText.Get("FEA_FM6"); break;
	case STREAMED_SOUND_RADIO_ESPANTOSO: name = TheText.Get("FEA_FM7"); break;
	case STREAMED_SOUND_RADIO_EMOTION: name = TheText.Get("FEA_FM8"); break;
	case STREAMED_SOUND_CUSTOM_TRACK:
		if (!cUserTracks::Instance()->IsEmpty() && cUserTracks::Instance()->IsActive()) {
			name = cUserTracks::Instance()->GetTrackName();
			break;
		}
		if (m_nFrontendTrack == STREAMED_SOUND_CUSTOM_TRACK)
			FixRequestedTrack();
		track = m_nFrontendTrack;
		if (track == STREAMED_SOUND_CUSTOM_TRACK)
			return;
	case STREAMED_SOUND_CITY_AMBIENT:
	case STREAMED_SOUND_WATER_AMBIENT:
	case STREAMED_SOUND_BEACH_AMBIENT:
	case STREAMED_SOUND_HAVANA_CITY_AMBIENT:
	case STREAMED_SOUND_HAVANA_WATER_AMBIENT:
	case STREAMED_SOUND_HAVANA_BEACH_AMBIENT:
	case STREAMED_SOUND_MALL_AMBIENT:
	case STREAMED_SOUND_STRIPCLUB_AMBIENT:
	case STREAMED_SOUND_MALIBU_AMBIENT:
	case STREAMED_SOUND_HOTEL_AMBIENT:
	case STREAMED_SOUND_DIRTRING_AMBIENT:
	case STREAMED_SOUND_LAW4RIOT_AMBIENT:
	case 21:
	case 22:
	case 23:
	case 30: name = TheText.Get("FEA_NON"); break;
	default: return;
	}
	if (CHud::Instance()->IsHelpMessageBeingDisplayed()) {
		cDisplay = 0;
		nHelpMessageDelay = 10;
		nNumDisplays = 5;
		return;
	}
	if (nHelpMessageDelay != 0) {
		nHelpMessageDelay--;
		cDisplay = 0;
		nNumDisplays = 5;
		return;
	}
	if (m_nAnnouncement != NO_TRACK)
		m_nStationNameDelay = 1;
	if (StationsAreSame(pCurrentStation, name)) {
		if (cDisplay == 0) {
			nNumDisplays = 5;
			return;
		}
		cDisplay--;
	} else {
		pCurrentStation = name;
		if (track == STREAMED_SOUND_CUSTOM_TRACK)
			m_nDisplayedUserTrack = cUserTracks::Instance()->GetCurrentTrack();
		else
			m_nDisplayedUserTrack = -1;
		if (m_nStationNameDelay != 0) {
			m_nStationNameDelay--;
			return;
		}
		if (m_bHideStationNameAfterFrontend) {
			cDisplay = 0;
			m_bHideStationNameAfterFrontend = FALSE;
			nNumDisplays = 5;
			return;
		}
		cDisplay = 60;
	}
	if (cDisplay != 0 && nNumDisplays != 0) {
		cDisplay = 60;
		nNumDisplays--;
		return;
	}
	CFont::SetFontStyle(FONT_BANK);
	CFont::Reset();
	CFont::SetJustify(TEXT_CENTRE);
	CFont::SetColour(cColour(77, 155, 210, 255));
	uint16 string[72];
	uint16 dots[4];
	UnicodeStrcpy(string, name);
	if (track == STREAMED_SOUND_CUSTOM_TRACK) {
		AsciiToUnicode("...", dots);
		int32 lines = CFont::GetNumberLines(string, 0, cTextRect(0.0f, 0.0f, 640.0f, 10000.0f), true);
		int32 width = CFont::GetLineWidth(string, nil, 0, cTextRect(0.0f, 0.0f, 640.0f, 10000.0f), true);
		if (width > 529 && lines == 1) {
			// a long name goes into two lines
			CFont::SetRect(cTextRect(50.0f, 0.0f, 428.0f, 270.0f));
			uint16 tail[5];
			int32 i;
			for (i = 0; i < 5; i++)
				tail[i] = string[15 + i];
			string[15] = ' ';
			for (i = 0; i < 5; i++)
				string[16 + i] = tail[i];
			UnicodeStrcpy(&string[17 + i], dots);
		} else if (cUserTracks::Instance()->GetTrackNameLength() > 64)
			UnicodeStrcat(string, dots);
	}
	CFont::GetMetrics()->ReplaceUnknownCharacters(string);
	CFont::PrintString(string, 0, 7);
}

void
cMusicManager::ClearAmbientZones()
{
	ClearSavedRadioPosition();
	m_ambientZones.erase_all();
}

bool
cMusicManager::FindAmbientZone()
{
	CPed *player = FindPlayerPed();
	if (player) {
		CVector pos = player->GetPosition();
		for (uint32 i = 0; i < m_ambientZones.size(); i++) {
			float distance = (pos - m_ambientZones.at(i).position).Magnitude();
			if (distance < m_ambientZones.at(i).radius) {
				m_bInAmbientZone = TRUE;
				m_ambientZone = m_ambientZones.at(i);
				m_nFrontendTrack = m_ambientZone.track;
				return true;
			}
		}
	}
	return false;
}

bool
cMusicManager::ComputeZoneAmbienceVol(uint8 reset, uint8 &outVolume)
{
	uint32 maxVolume = 40;
	CPed *player = FindPlayerPed();
	if (!player)
		return false;
	CVector pos = player->GetPosition();
	if (m_bInAmbientZone) {
		if (m_ambientZone.track == 23 && TheCamera.m_WideScreenOn)
			maxVolume = MAX_VOLUME;
		if (m_nPlayingTrack != m_ambientZone.track) {
			outVolume = 0;
			return false;
		}
		m_nFrontendTrack = m_ambientZone.track;
		float distance = (pos - m_ambientZone.position).Magnitude();
		if (m_ambientZone.radius <= 0)
			m_ambientZone.radius = 1;
		distance /= m_ambientZone.radius;
		distance = 1.0f - distance;
		int32 volume = maxVolume * distance;
		outVolume = volume;
		m_nCurrentVolume = volume;
		m_nVolumeLatency = 40;
		if (outVolume > maxVolume)
			outVolume = maxVolume;
		return true;
	}
	if (m_nAmbienceMuteFrames > 0) {
		outVolume = 0;
		m_nAmbienceMuteFrames--;
	}
	return false;
}

bool
cMusicManager::AddAmbientZone(CVector *pos, int32 radius, int32 track)
{
	ClearSavedRadioPosition();
	sAmbientZone zone;
	zone.position = *pos;
	zone.radius = radius;
	zone.track = track;
	m_ambientZones.push_back(zone);
	return true;
}

bool
cMusicManager::RemoveAmbientZone(CVector *pos)
{
	for (sAmbientZone *zone = m_ambientZones.begin(); zone != m_ambientZones.end(); ++zone) {
		if (*pos == zone->position) {
			m_ambientZones.erase(zone);
			return true;
		}
	}
	return false;
}

bool
cMusicStreamer::IsFilePlaying()
{
	return SampleManager.IsStreamPlaying() != 0;
}
void
cMusicStreamer::StopPlayFile(bool unk)
{
	SampleManager.StopStreamedFile();
}
void
cMusicStreamer::StopFileNow(bool unk)
{
	SampleManager.StopStreamedFile();
}
void
cMusicStreamer::SetVolumeAndPan(uint8 volume, uint8 pan, uint8 unk, uint8 effect, uint8 secondStream)
{
	if (MusicManager.m_nPlayingTrack == STREAMED_SOUND_110 || MusicManager.m_nFrontendTrack == STREAMED_SOUND_110)
		effect = TRUE;
	SampleManager.SetStreamedVolumeAndPan(volume, pan, unk, effect, secondStream);
}
void
cMusicStreamer::PlayFile(uint8 &unk1, int32 file, uint32 pos, bool preload, int32 unk2)
{
	if (preload)
		SampleManager.PreloadStreamedFile(file);
	else
		SampleManager.StartStreamedFile(file, pos);
}
void
cMusicStreamer::PlayPreLoadedFile()
{
	SampleManager.StartPreloadedStreamedFile();
}

void
cMusicStreamer::Init()
{
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
// clang-format off
const int32 aRadioStartPos[30] = {
	1000000, 15000000, 22000000, 6000000, 19000000, 33000000, 18000000, 26000000, 2000000, 14000000, 29000000, 10000000,
	20000000, 34000000, 4000000, 17000000, 25000000, 31000000, 8000000, 16000000, 5000000, 24000000, 30000000, 7000000,
	11000000, 21000000, 12000000, 3000000, 23000000, 0
};
// clang-format on
int32 gRetuneCounter; // 4E4810
