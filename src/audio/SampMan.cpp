// cSampleManager: the PS2 side of the sound driver. Samples are played by the IOP: calls go through an RPC client, the
// state of all channels is sent once a frame
#include "formats.h"
#include "tinyxml.h"
#include "sampman.h"
#include "camera.h"
#include "musicmanager.h"
#include "timer.h"
#include "audiomanager.h"
#include "preferences.h"
#include "frontend.h"
#include "menu.h"
#include "cdfile.h"

extern "C" { // Sony's SIF RPC library
void sceSifInitRpc(uint32 mode);
int32 sceSifBindRpc(void *client, uint32 number, uint32 mode);
int32 sceSifCallRpc(void *client, uint32 command, uint32 mode, void *send, int32 sendSize, void *receive,
	int32 receiveSize, void *endFunc, void *endParam);
}
// Sony's structure, only `serve` is used here
struct sceSifClientData {
	uint8 unk_0[0x24];
	void *serve;
	uint8 unk_28[8];
};
struct tRpcBuffer {
	int32 data[16];
} __attribute__((aligned(64)));

// Names of all globals of this file are ours, except gbNoPspAudio, gMissionAudioLookupTable and g_ALChannels
// only the constructor is left, it does nothing
class cWaveLog {
public:
	cWaveLog(int32 size, int32 unk);
	uint32 unk_0;
};
cSampleManager SampleManager; // 0x4CDA08
cWaveLog gWaveLog(16384, 32); // 0x4CDA20
int32 gbNoPspAudio = 0; // 0x481900
int32 gSampManCounter = 0; // 0x481904
int32 gMissionAudioDelay = 0; // 0x481908
uint32 *gMissionAudioLookupTable = nil; // 0x48190C, AUDIO/M_LOOKUP.BIN: see FindMissionAudioSfx in AudioLogic.cpp
int32 gNumMissionAudioSamples = 0; // 0x481910
float gSfxDuckedVolume = 0.2f; // 0x481914
float gSfxVolumeScale = 1.0f; // 0x481918
float gSfxDuckStep = (1.0f - gSfxDuckedVolume) / 3.0f; // 0x4CDA24
float gSfxUnduckStep = (1.0f - gSfxDuckedVolume) / 12.0f; // 0x4CDA28

int32 SampManRpcInit();
int32 StreamRpcInit();
int32 SampManCommand(uint32 command, int32 arg);
int32 StreamCommand(uint32 command, int32 arg);
int32 unk_4CDA30[4]; // not used
int32 gMissionAudioLoaded[MISSION_AUDIO_SLOTS]; // 0x4CDA40
int32 gMissionAudioReserved[MISSION_AUDIO_SLOTS]; // 0x4CDA58
int32 gMissionAudioPed[MISSION_AUDIO_SLOTS]; // 0x4CDA70, handle of the speaker
char *gMissionAudioTextKey[MISSION_AUDIO_SLOTS]; // 0x4CDA88, subtitle
// 0x4CDAA0, set by KeepMissionAudio: a slot without the mark releases itself at the end
int32 gMissionAudioKeep[MISSION_AUDIO_SLOTS];
int32 gMissionAudioTotalLength; // 0x4CDAB4
int32 gMissionAudioDuck[MISSION_AUDIO_SLOTS]; // 0x4CDAB8
int32 gMissionAudioLength[MISSION_AUDIO_SLOTS]; // 0x4CDAD0
int32 gMissionAudioReleasePending[MISSION_AUDIO_SLOTS]; // 0x4CDAE8
uint32 BankStartOffset[MAX_SFX_BANKS]; // 0x4CDB00, only written
tChannelTable gChannels __attribute__((aligned(64))); // 0x4CDC40
tRpcBuffer unk_4CE200[2]; // not used
tRpcBuffer gStreamBuffer; // 0x4CE280
sceSifClientData gStreamClient; // 0x4CE2C0
// 0x4CE300, 0x5A40 bytes: Service receives as much as it sends
struct {
	int32 data[4 * sizeof(tChannelTable)];
} gSampleBuffer __attribute__((aligned(64)));
sceSifClientData gSampleClient; // 0x4D3D40
cWaveLog::cWaveLog(int32 size, int32 unk) {}
void
LogPrintf(cWaveLog *log, const char *format, ...)
{
}
int32
LoadComment(uint32 sample, uint32 slot)
{
	return SampManCommand(0xB0300, sample << 8 | slot);
}
int32 IsCommentLoaded(uint32 sample, uint32 slot);

int32
GetChannelBit(int32 channel, int32 *bit, int32 *word)
{
	if (channel < NUM_CHANNELS) {
		if (channel >= 24) {
			*bit = channel - 24;
			*word = 1;
		} else {
			*bit = channel;
			*word = 0;
		}
		return 1;
	}
	return 0;
}

cSampleManager::cSampleManager()
{
	m_nEffectsVolume = 112;
	m_nMusicVolume = 80;
	unk_0 = 0;
	m_nEffectsFadeVolume = 127;
	m_nMusicFadeVolume = 127;
	m_nMenuFadeVolume = 127;
	m_nLastMissionAudioTime = 0;
	m_nStreamVolume = 0;
	m_nStreamPan = 0;
	m_nStreamEffect = 0;
}

int32
cSampleManager::UsesMusicVolume(uint32 nSfx)
{
	return nSfx >= 235 && nSfx <= 238;
}

bool
LoadMissionAudioLookupTable()
{
	char name[80];
	sprintf(name, "%sAUDIO/M_LOOKUP.BIN", "cdrom0:/");
	cUmdFile *file = UmdOpen(name);
	if (file == nil) {
		debug(" Error reading %s\n", name);
		return false;
	}
	uint32 size = UmdGetSize(file);
	gNumMissionAudioSamples = size / sizeof(uint32);
	gMissionAudioLookupTable = new uint32[gNumMissionAudioSamples];
	if (gMissionAudioLookupTable == nil) {
		debug(" Failed to allocate gMissionAudioLookupTable \n");
		return false;
	}
	if (UmdRead(file, gMissionAudioLookupTable, size) != size) {
		debug("Error reading mission lookup table\n");
		return false;
	}
	UmdClose(file);
	return true;
}

uint8
cSampleManager::Initialise()
{
	if (gbNoPspAudio)
		return TRUE;
	LogPrintf(&gWaveLog, "Initialising libwave... ");
	LogPrintf(&gWaveLog, "Initialising SAS... ");
	m_nEffectsFadeVolume = 127;
	m_nMusicFadeVolume = 127;
	m_nMenuFadeVolume = 127;
	BankStartOffset[0] = 0;
	BankStartOffset[1] = 292;
	BankStartOffset[2] = 293;
	BankStartOffset[3] = 5819;
	BankStartOffset[4] = 5827;
	BankStartOffset[5] = 5830;
	BankStartOffset[6] = 5833;
	BankStartOffset[7] = 5836;
	BankStartOffset[8] = 5839;
	BankStartOffset[9] = 5842;
	BankStartOffset[10] = 5845;
	BankStartOffset[11] = 5848;
	BankStartOffset[12] = 5851;
	BankStartOffset[13] = 5854;
	BankStartOffset[14] = 5857;
	BankStartOffset[15] = 5860;
	BankStartOffset[16] = 5863;
	BankStartOffset[17] = 5866;
	BankStartOffset[18] = 5869;
	BankStartOffset[19] = 5871;
	BankStartOffset[20] = 5872;
	BankStartOffset[21] = 5876;
	BankStartOffset[22] = 5880;
	BankStartOffset[23] = 5884;
	BankStartOffset[24] = 5888;
	BankStartOffset[25] = 5891;
	BankStartOffset[26] = 5895;
	BankStartOffset[27] = 5896;
	BankStartOffset[28] = 5897;
	BankStartOffset[29] = 5898;
	BankStartOffset[30] = 5899;
	BankStartOffset[31] = 5903;
	BankStartOffset[32] = 5904;
	BankStartOffset[33] = 5905;
	BankStartOffset[34] = 5906;
	BankStartOffset[35] = 5907;
	BankStartOffset[36] = 5912;
	BankStartOffset[37] = 5913;
	BankStartOffset[38] = 5914;
	BankStartOffset[39] = 5915;
	BankStartOffset[40] = 5916;
	BankStartOffset[41] = 5917;
	BankStartOffset[42] = 5918;
	BankStartOffset[43] = 5919;
	BankStartOffset[44] = 5920;
	BankStartOffset[45] = 5921;
	BankStartOffset[46] = 5922;
	BankStartOffset[47] = 5923;
	BankStartOffset[48] = 5924;
	BankStartOffset[49] = 5925;
	BankStartOffset[50] = 5926;
	BankStartOffset[51] = 5927;
	BankStartOffset[52] = 5928;
	BankStartOffset[53] = 5929;
	BankStartOffset[54] = 5930;
	BankStartOffset[55] = 5933;
	BankStartOffset[56] = 5934;
	BankStartOffset[57] = 5938;
	BankStartOffset[58] = 5939;
	BankStartOffset[59] = 5940;
	BankStartOffset[60] = 5941;
	BankStartOffset[61] = 5942;
	BankStartOffset[62] = 5946;
	BankStartOffset[63] = 5951;
	BankStartOffset[64] = 5956;
	BankStartOffset[65] = 5961;
	BankStartOffset[66] = 5965;
	BankStartOffset[67] = 5969;
	if (!LoadMissionAudioLookupTable())
		return FALSE;
	m_aSamples = new tSampleInfo[TOTAL_AUDIO_SAMPLES];
	for (int32 i = 0; i < 2; i++) {
		gChannels.m_anStart[i] = 0;
		gChannels.m_anStop[i] = 0;
	}
	for (int32 i = 0; i < NUM_CHANNELS; i++) {
		gChannels.m_anSample[i] = -1;
		gChannels.m_anLoop[i] = 0;
		gChannels.m_anBank[i] = -1;
		gChannels.m_anFrequency[i] = -1;
		gChannels.m_anPan[i] = -1;
		gChannels.m_anVolume[i] = -1;
	}
	gSampManCounter = 0;
	if (SampManRpcInit() < 0)
		return FALSE;
	if (SampManCommand(0xA0000, gNumMissionAudioSamples) <= 0)
		return FALSE;
	int32 i;
	gChannels.unk_8 = 0;
	for (i = 0; i < 2; i++) {
		gChannels.unk_0[i] = 0;
		gChannels.m_anStart[i] = 0;
		gChannels.m_anStop[i] = 0;
		gChannels.unk_1C[i] = 0;
	}
	for (i = 0; i < NUM_CHANNELS; i++) {
		gChannels.m_anSample[i] = -1;
		gChannels.m_anBank[i] = -1;
		gChannels.m_anFrequency[i] = -1;
		gChannels.m_anPan[i] = -1;
		gChannels.m_anVolume[i] = -1;
	}
	for (int32 i = 0; i < TOTAL_AUDIO_SAMPLES; i++) {
		m_aSamples[i].nLength = SampManCommand(0xA0B00, i);
		m_aSamples[i].nFrequency = SampManCommand(0xA0C00, i);
	}
	if (StreamRpcInit() < 0) {
		debug("music_RPCinit failed\n");
		return FALSE;
	}
	if (StreamCommand(0x80000, 0) <= 0) {
		debug("MUSIC INIT failed (rpc)\n");
		return FALSE;
	}
	return TRUE;
}

int32
StreamRpcInit()
{
	sceSifInitRpc(0);
	do {
		if (sceSifBindRpc(&gStreamClient, 0x65686578, 0) < 0) {
			debug("error: sceSifBindRpc \n");
			return -1;
		}
	} while (gStreamClient.serve == nil);
	return 0;
}

int32
StreamCommand(uint32 command, int32 arg)
{
	//! FAKE: both branches are the same
	if ((command & 0xFFF00) == 0x80200) {
		gStreamBuffer.data[0] = arg;
		sceSifCallRpc(&gStreamClient, command, 0, &gStreamBuffer, 16, &gStreamBuffer, 64, nil, nil);
	} else {
		gStreamBuffer.data[0] = arg;
		sceSifCallRpc(&gStreamClient, command, 0, &gStreamBuffer, 16, &gStreamBuffer, 64, nil, nil);
	}
	return gStreamBuffer.data[0];
}

int32
cSampleManager::LoadSampleBank(uint8 nBank)
{
	if (CTimer::m_CodePause)
		return FALSE;
	if (MusicManager.m_bIsInitialised && MusicManager.m_nMusicMode == MUSICMODE_CUTSCENE &&
		nBank >= SFX_BANK_PED_COMMENTS)
		return FALSE;
	return (int8)SampManCommand(0xA0D00, nBank << 8 | 0xFF);
}
int32
cSampleManager::IsSampleBankLoaded(uint8 nBank)
{
	return (int8)SampManCommand(0xB0100, nBank << 8 | 0xFF);
}

int32
cSampleManager::LoadPedComment(uint32 nComment)
{
	if (CTimer::m_CodePause)
		return FALSE;
	if (MusicManager.m_bIsInitialised && MusicManager.m_nMusicMode == MUSICMODE_CUTSCENE)
		return FALSE;
	return (int8)SampManCommand(0xB0300, nComment << 8 | 0xFF);
}
int32
cSampleManager::IsPedCommentLoaded(uint32 nComment)
{
	return (int8)SampManCommand(0xB0200, nComment << 8 | 0xFF);
}
uint32
cSampleManager::GetSampleBaseFrequency(uint32 nSample)
{
	if (m_aSamples == nil)
		return 0;
	else
		return m_aSamples[nSample].nFrequency;
}
uint32
cSampleManager::GetSampleLength(uint32 nSample)
{
	if (m_aSamples == nil)
		return 0;
	else
		return m_aSamples[nSample].nLength;
}

void
cSampleManager::SetChannelVolume(uint32 nChannel, uint32 nVolume, bool bMusic)
{
	uint32 masterVolume = m_nEffectsVolume;
	if (bMusic)
		masterVolume = m_nMusicVolume;
	if (nVolume > 127)
		nVolume = 127;
	if (nChannel >= CHANNEL_MISSION_AUDIO_1 && nChannel <= CHANNEL_MISSION_AUDIO_5) {
		if (TheCamera.m_bMusicFading) {
			gChannels.m_anVolume[nChannel] = nVolume * masterVolume * m_nEffectsFadeVolume / (127 * 168);
			gChannels.m_anPan[nChannel] = 64;
		} else
			gChannels.m_anVolume[nChannel] = nVolume * masterVolume / 127;
	} else if (gChannels.m_anBank[nChannel] == 3)
		gChannels.m_anVolume[nChannel] = nVolume * masterVolume / 168;
	else if (gChannels.m_anType[nChannel] == 0)
		gChannels.m_anVolume[nChannel] = nVolume * masterVolume * m_nEffectsFadeVolume * gSfxVolumeScale / (127 * 168);
	else
		gChannels.m_anVolume[nChannel] = nVolume * masterVolume * m_nEffectsFadeVolume / (127 * 168);
}
void
cSampleManager::SetChannelPan(uint32 nChannel, uint32 nPan)
{
	if (cPreferences::Instance()->GetMono())
		nPan = 63;
	gChannels.m_anPan[nChannel] = Min<uint32>(nPan, 127);
}
void
cSampleManager::SetChannelFrequency(uint32 nChannel, uint32 nFreq)
{
	if (nFreq > 44000)
		nFreq = 44000;
	gChannels.m_anFrequency[nChannel] = nFreq;
}
uint8
cSampleManager::GetChannelUsedFlag(uint32 nChannel)
{
	return SampManCommand(nChannel | 0xA0A00, 0);
}

void
cSampleManager::StartChannel(uint32 nChannel)
{
	int32 bit, word = 0;
	if (GetChannelBit(nChannel, &bit, &word))
		gChannels.m_anStart[word] |= 1 << bit;
}
void
cSampleManager::StopChannel(uint32 nChannel)
{
	int32 bit, word = 0;
	if (GetChannelBit(nChannel, &bit, &word))
		gChannels.m_anStop[word] |= 1 << bit;
}

void
cSampleManager::SetEffectsMasterVolume(uint8 nVolume)
{
	m_nEffectsVolume = nVolume;
}
void
cSampleManager::SetMusicMasterVolume(uint8 nVolume)
{
	m_nMusicVolume = nVolume;
}
void
cSampleManager::SetEffectsFadeVolume(uint8 nVolume)
{
	m_nEffectsFadeVolume = nVolume;
}
void
cSampleManager::SetMusicFadeVolume(uint8 nVolume)
{
	m_nMusicFadeVolume = nVolume;
}
uint8
cSampleManager::GetMusicFadeVolume()
{
	if (cMenu::Instance()->IsActive())
		return 127;
	if (m_nMenuFadeVolume < 127)
		return m_nMenuFadeVolume;
	return m_nMusicFadeVolume;
}
void
cSampleManager::SetMenuFadeVolume(uint8 nVolume)
{
	m_nMenuFadeVolume = nVolume;
}
void
cSampleManager::InitialiseChannel(uint32 nChannel, uint32 nSfx, uint8 nBank, int32 nLoop, int32 nType)
{
	gChannels.m_anSample[nChannel] = nSfx;
	gChannels.m_anBank[nChannel] = nBank;
	gChannels.m_anType[nChannel] = nType;
	gChannels.m_anLoop[nChannel] = nLoop;
}

int32
cSampleManager::LoadMissionAudio(uint8 nSlot, uint32 nSample)
{
	if (nSlot < 8) {
		gMissionAudioDelay = 300;
		return (int8)LoadComment(nSample, nSlot);
	}
	return FALSE;
}
int32
cSampleManager::IsMissionAudioLoaded(uint8 nSlot, uint32 nSample)
{
	return nSlot < 8 ? IsCommentLoaded(nSample, nSlot) : FALSE;
}
void
cSampleManager::SetChannelFrontRearPan(uint32 nChannel, uint32 nPan)
{
}
void
cSampleManager::Terminate()
{
	SampManCommand(0xA0200, 0);
}
void
cSampleManager::UnloadSampleBank(uint8 nBank)
{
}
int32
IsCommentLoaded(uint32 sample, uint32 slot)
{
	return (int8)SampManCommand(0xB0200, sample << 8 | slot);
}

void
cSampleManager::Service()
{
	if (gbNoPspAudio)
		return;
	int32 volume = m_nMenuFadeVolume;
	if (volume < 127)
		volume = volume + 4 > 127 ? 127 : volume + 4;
	SetMenuFadeVolume(volume);
	bool duck = false;
	for (int32 slot = 0; slot < MISSION_AUDIO_SLOTS; slot++) {
		if (AudioManager.IsMissionAudioSamplePlaying(slot) && AudioManager.IsMissionAudioDucking(slot)) {
			duck = true;
			break;
		}
	}
	if (duck) {
		m_nLastMissionAudioTime = CTimer::GetTimeInMilliseconds();
		gSfxVolumeScale = MaxF(gSfxDuckedVolume, gSfxVolumeScale - gSfxDuckStep);
	} else
		gSfxVolumeScale = MinF(1.0f, gSfxVolumeScale + gSfxUnduckStep);
	sceSifCallRpc(
		&gSampleClient, 0xB0000, 0, &gChannels, sizeof(tChannelTable), &gSampleBuffer, sizeof(tChannelTable), nil, nil);
	int32 i;
	gChannels.unk_8 = 0;
	for (i = 0; i < 2; i++) {
		gChannels.m_anStart[i] = 0;
		gChannels.m_anStop[i] = 0;
	}
	for (i = 0; i < NUM_CHANNELS; i++) {
		gChannels.m_anSample[i] = -1;
		gChannels.m_anBank[i] = -1;
		gChannels.m_anFrequency[i] = -1;
		gChannels.m_anPan[i] = -1;
		gChannels.m_anVolume[i] = -1;
	}
}

void
cSampleManager::PreloadStreamedFile(uint8 nFile)
{
	StreamCommand(nFile | 0x90200, 0);
}
void
cSampleManager::StartPreloadedStreamedFile()
{
	StreamCommand(0x90300, 0);
}
int32
cSampleManager::StartStreamedFile(uint8 nFile, uint32 nPos)
{
	return StreamCommand(nFile | 0x80200, nPos * 7 / 256) == 1;
}
void
cSampleManager::StopStreamedFile()
{
	if (StreamCommand(0x80E00, 0))
		StreamCommand(0x80700, 0);
}
uint32
cSampleManager::GetStreamedFilePosition()
{
	static int32 lastPosition = 0; // 0x48191C
	static uint32 lastTime = 0; // 0x481920
	int32 position = StreamCommand(0x90100, 0);
	if (MusicManager.IsChannelPlaying(23)) {
		if (position != lastPosition) {
			lastPosition = position;
			lastTime = CTimer::m_snTimeInMilliseconds;
		}
		int32 elapsed = CTimer::m_snTimeInMilliseconds - lastTime;
		position += elapsed;
	}
	return position * 256 / 7;
}

void
cSampleManager::SetStreamedVolumeAndPan(uint8 nVolume, uint8 nPan, uint8 unk, uint8 bEffect, uint8 bSecondStream)
{
	m_nStreamVolume = nVolume;
	m_nStreamPan = nPan;
	m_nStreamEffect = bEffect;
	uint32 left, right; // left: upper half, voice 46 of the sound chip; pan 0 is left
	if (nPan < 64) {
		left = nVolume;
		right = (int32)((nPan << 1) * left) / 127;
	} else {
		left = ((127 - nPan) * nVolume) >> 6;
		right = nVolume;
	}
	if (bEffect) {
		left = left * m_nEffectsVolume * m_nMusicFadeVolume / (127 * 127);
		right = right * m_nEffectsVolume * m_nMusicFadeVolume / (127 * 127);
	} else {
		left = left * m_nMusicVolume * m_nMusicFadeVolume / (127 * 127);
		right = right * m_nMusicVolume * m_nMusicFadeVolume / (127 * 127);
	}
	left <<= 8;
	right <<= 8;
	if (left > 0x3FFF)
		left = 0x3FFF;
	if (right > 0x3FFF)
		right = 0x3FFF;
	uint32 volumes = left << 16 | right;
	if (bSecondStream)
		StreamCommand(0xC00, volumes);
	else
		StreamCommand(0xB00, volumes);
}
uint32
cSampleManager::GetStreamedFileLength(uint32 nFile)
{
	int32 length = StreamCommand(0x90000, (uint8)nFile);
	return length == -1 ? 0 : length * 256 / 7;
}
uint8
cSampleManager::IsStreamPlaying()
{
	return StreamCommand(0x80E00, 0) != 0;
}
void
cSampleManager::SetStereoOff(bool bOff)
{
	StreamCommand(0x90400, bOff);
}

int32
SampManRpcInit()
{
	sceSifInitRpc(0);
	do {
		if (sceSifBindRpc(&gSampleClient, 0x65686579, 0) < 0)
			return -1;
	} while (gSampleClient.serve == nil);
	return 0;
}

int32
SampManCommand(uint32 command, int32 arg)
{
	gSampleBuffer.data[0] = arg;
	sceSifCallRpc(&gSampleClient, command, 0, &gSampleBuffer, 16, &gSampleBuffer, 64, nil, nil);
	return gSampleBuffer.data[0];
}
