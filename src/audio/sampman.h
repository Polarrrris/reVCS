// cSampleManager: sends commands and channel tables to the IOP. The stream part works through a second RPC client.
// Names as in Vice City where the function is there
#pragma once
#include "audio_enums.h"
struct tSampleInfo {
	uint32 unk_0;
	uint32 nLength;
	uint32 nFrequency;
}; // size 0xC
struct tChannelTable { // at 0x4CDC40, sent as a whole every frame by Service. size 0x5A4
	uint32 unk_0[2];
	uint32 unk_8;
	uint32 m_anStart[2]; // 0x0C, one bit for each channel, 24 channels in a word
	uint32 m_anStop[2]; // 0x14
	uint32 unk_1C[2];
	int32 m_anSample[NUM_CHANNELS]; // 0x24
	int32 m_anBank[NUM_CHANNELS]; // 0xD4
	int32 m_anType[NUM_CHANNELS]; // 0x184
	int32 m_anLoop[NUM_CHANNELS]; // 0x234
	int32 m_anFrequency[NUM_CHANNELS]; // 0x2E4
	int32 m_anPan[NUM_CHANNELS]; // 0x394
	int32 m_anVolume[NUM_CHANNELS]; // 0x444
	int32 unk_4F4[NUM_CHANNELS];
};
class cSampleManager {
public:
	uint32 unk_0;
	uint8 m_nEffectsVolume;  // 0x4
	uint8 m_nMusicVolume;  // 0x5
	uint8 m_nEffectsFadeVolume; // 0x6
	uint8 m_nMusicFadeVolume; // 0x7
	uint8 m_nMenuFadeVolume; // 0x8, name ours: rises by 4 a frame; counts instead of the music fade in the menu
	uint32 m_nLastMissionAudioTime; // 0xC, name ours
	uint8 m_nStreamVolume;  // 0x10, last values of SetStreamedVolumeAndPan, names ours
	uint8 m_nStreamPan;  // 0x11
	uint8 m_nStreamEffect;  // 0x12
	tSampleInfo *m_aSamples; // 0x14
	cSampleManager(); // 10D718
	uint8 Initialise(); // 114378
	int32 UsesMusicVolume(uint32 nSfx); // 114358, name ours; the tables call it SetChannelFRMix, which must be 114E20
	int32 LoadSampleBank(uint8 nBank); // 1148E8
	int32 IsSampleBankLoaded(uint8 nBank); // 114960
	int32 LoadPedComment(uint32 nComment); // 114998
	int32 IsPedCommentLoaded(uint32 nComment); // 114A08
	uint32 GetSampleBaseFrequency(uint32 nSample); // 114A38
	uint32 GetSampleLength(uint32 nSample); // 114A60
	void SetChannelVolume(uint32 nChannel, uint32 nVolume, bool bMusic); // 114A88
	void SetChannelPan(uint32 nChannel, uint32 nPan); // 114C10
	void SetChannelFrequency(uint32 nChannel, uint32 nFreq); // 114C38
	uint8 GetChannelUsedFlag(uint32 nChannel); // 114C60
	void StartChannel(uint32 nChannel); // 114C90
	void StopChannel(uint32 nChannel); // 114CF0
	void SetEffectsMasterVolume(uint8 nVolume); // 114D50
	void SetMusicMasterVolume(uint8 nVolume); // 114D58
	void SetEffectsFadeVolume(uint8 nVolume); // 114D60
	void SetMusicFadeVolume(uint8 nVolume); // 114D68
	uint8 GetMusicFadeVolume(); // 10E2D8, name ours
	void SetMenuFadeVolume(uint8 nVolume); // 10E320, name ours
	void InitialiseChannel(uint32 nChannel, uint32 nSfx, uint8 nBank, int32 nLoop, int32 nType); // 114D70
	int32 LoadMissionAudio(uint8 nSlot, uint32 nSample); // 114DA8
	int32 IsMissionAudioLoaded(uint8 nSlot, uint32 nSample); // 114DE8
	void SetChannelFRMix(uint32 nChannel, uint32 nPan); // 114E20
	void Terminate(); // 114E28
	void UnloadSampleBank(uint8 nBank); // 114E50
	void Service(); // 114E88
	void unk_10E8F8(); // VCS 0x10e8f8, called when setting 17 of cPreferences changes: sends command 0x90400
	void PreloadStreamedFile(uint8 nFile); // 114F40
	void StartPreloadedStreamedFile(); // 114F70, no arguments are passed
	int32 StartStreamedFile(uint8 nFile, uint32 nPos); // 114FE0
	void StopStreamedFile(); // 115018
	uint32 GetStreamedFilePosition(); // 115050
	void SetStreamedVolumeAndPan(uint8 nVolume, uint8 nPan, uint8 unk, uint8 bEffect, uint8 bSecondStream); // 115078
	uint32 GetStreamedFileLength(uint32 nFile); // 115158
	uint8 IsStreamPlaying(); // 10E8D0
	void SetStereoOff(bool bOff); // 10E8F8, name ours: mono output
};
extern cSampleManager SampleManager;
extern int32 unk_4CDA30[4];
extern int32 gMissionAudioLoaded[MISSION_AUDIO_SLOTS];
extern int32 gMissionAudioReserved[MISSION_AUDIO_SLOTS];
extern int32 gMissionAudioPed[MISSION_AUDIO_SLOTS];
extern char *gMissionAudioTextKey[MISSION_AUDIO_SLOTS];
extern int32 gMissionAudioKeep[MISSION_AUDIO_SLOTS];
extern int32 gMissionAudioTotalLength;
extern int32 gMissionAudioDuck[MISSION_AUDIO_SLOTS];
extern int32 gMissionAudioLength[MISSION_AUDIO_SLOTS];
extern int32 gMissionAudioReleasePending[MISSION_AUDIO_SLOTS];
extern uint32 *gMissionAudioLookupTable; // SampMan.cpp
extern int32 gbNoPspAudio; // name from the tables
