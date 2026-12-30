// cAudioManager and the classes it is made of. Offsets in comments; proven by the constructor (0x2A5F78) and matching
// code
#pragma once
#include "audio_enums.h"
#include "audiosamples.h"
#include "audiocollision.h"
#include "polradio.h"
#include "vehicle.h"
class CPlane;
class CPed;
class cTransmission;

class tSound {
public: // size 0x60
	int32 m_nEntityIndex; // 0x00
	uint32 m_nCounter; // 0x04, above 255: reflection
	uint32 m_nSampleIndex; // 0x08
	uint8 m_nBankIndex; // 0x0C
	bool8 m_bIs2D;  // 0x0D
	uint32 m_nPriority; // 0x10
	uint32 m_nFrequency; // 0x14
	uint8 m_nVolume; // 0x18
	float m_fDistance; // 0x1C
	uint32 m_nLoopCount; // 0x20, 0 = loop
	float m_fSpeedMultiplier; // 0x24
	float m_MaxDistance; // 0x28
	bool8 m_bStatic; // 0x2C
	CVector m_vecPos; // 0x30
	uint8 m_nReflectionDelay; // 0x40
	bool8 m_bReflections; // 0x41
	uint8 m_nPan;  // 0x42
	uint8 m_nFrontRearPan; // 0x43
	uint32 m_nFramesToPlay; // 0x44
	bool8 m_bIsBeingPlayed; // 0x48
	bool8 m_bIsPlayingFinished; // 0x49
	uint32 m_nFinalPriority; // 0x4C
	int8 m_nVolumeChange; // 0x50
	uint8 m_nType;  // 0x51, the parameter of AddSampleToRequestedQueue, goes to cSampleManager::InitialiseChannel
};
class tAudioEntity {
public: // size 0x38
	eAudioType m_nType; // 0x00
	void *m_pEntity; // 0x04
	bool8 m_bIsUsed; // 0x08
	bool8 m_bStatus; // 0x09
	uint16 m_awAudioEvent[NUM_AUDIOENTITY_EVENTS]; // 0x0A
	float m_afVolume[NUM_AUDIOENTITY_EVENTS]; // 0x14
	float m_afFrequencyFactor[NUM_AUDIOENTITY_EVENTS]; // 0x24, last parameter of PlayOneShot
	uint8 m_AudioEvents; // 0x34
};
class tPedComment {
public: // size 0x30
	uint32 m_nSampleIndex; // 0x00
	int32 m_nEntityIndex; // 0x04
	CVector m_vecPos; // 0x10
	float m_fDistance; // 0x20
	uint8 m_nVolume; // 0x24
	int8 m_nLoadingTimeout; // 0x25
	uint8 m_bIsPainOrLanding; // 0x26
	uint32 m_nSound; // 0x28
};
class cPedComments {
public: // size 0x7B0
	tPedComment m_aPedCommentQueue[NUM_SOUND_QUEUES][NUM_PED_COMMENTS_SLOTS]; // 0x000
	uint8 m_aPedCommentOrderList[NUM_SOUND_QUEUES][NUM_PED_COMMENTS_SLOTS]; // 0x780
	uint8 m_nPedCommentCount[NUM_SOUND_QUEUES]; // 0x7A8
	uint8 m_nActiveQueue; // 0x7AA
	cPedComments()
	{
		for (int i = 0; i < NUM_PED_COMMENTS_SLOTS; i++) {
			m_aPedCommentQueue[0][i].m_nLoadingTimeout = -1;
			m_aPedCommentQueue[0][i].m_bIsPainOrLanding = 0;
			m_aPedCommentQueue[1][i].m_nLoadingTimeout = -1;
			m_aPedCommentQueue[1][i].m_bIsPainOrLanding = 0;
			m_aPedCommentOrderList[0][i] = NUM_PED_COMMENTS_SLOTS;
			m_aPedCommentOrderList[1][i] = NUM_PED_COMMENTS_SLOTS;
		}
		m_nPedCommentCount[0] = 0;
		m_nPedCommentCount[1] = 0;
		m_nActiveQueue = 0;
	}
	void Add(tPedComment *com);
	void Process();
};
class cAudioScriptObjectManager {
public: // size 0xA4, name made up
	int32 m_anScriptObjectEntityIndices[NUM_SCRIPT_MAX_ENTITIES]; // 0x00
	int32 m_nScriptObjectEntityTotal; // 0xA0
	cAudioScriptObjectManager() { m_nScriptObjectEntityTotal = 0; }
	~cAudioScriptObjectManager() { m_nScriptObjectEntityTotal = 0; }
};
class CNetPed;
class cPedParams {
public: // size 0xC
	bool8 m_bDistanceCalculated; // 0x0
	float m_fDistance; // 0x4
	CPed *m_pPed;  // 0x8
	cPedParams()
	{
		m_bDistanceCalculated = false;
		m_fDistance = 0.0f;
		m_pPed = nil;
	}
};
class cNetPedParams {
public: // size 0xC
	bool8 m_bDistanceCalculated; // 0x0
	float m_fDistance; // 0x4
	CNetPed *m_pPed; // 0x8
};
class cVehicleParams {
public: // size 0x20
	int32 m_VehicleType; // 0x00
	bool8 m_bDistanceCalculated; // 0x04
	float m_fDistance; // 0x08
	CVehicle *m_pVehicle; // 0x0C
	cTransmission *m_pTransmission; // 0x10
	uint32 m_nIndex; // 0x14
	float m_fVelocityChange; // 0x18
	float m_fWheelspinShake; // 0x1C, copy of CVehicle 0x264
	cVehicleParams()
	{
		m_VehicleType = -1;
		m_bDistanceCalculated = false;
		m_fDistance = 0.0f;
		m_pVehicle = nil;
		m_pTransmission = nil;
		m_nIndex = 0;
		m_fVelocityChange = 0.0f;
	}
};
class CNetVehicle;
class cNetVehicleParams {
public: // size 0x1C, the same without the last member; name ours
	int32 m_VehicleType; // 0x00
	bool8 m_bDistanceCalculated; // 0x04
	float m_fDistance; // 0x08
	CNetVehicle *m_pVehicle; // 0x0C
	cTransmission *m_pTransmission; // 0x10
	uint32 m_nIndex; // 0x14
	float m_fVelocityChange; // 0x18
	cNetVehicleParams()
	{
		m_VehicleType = -1;
		m_bDistanceCalculated = false;
		m_fDistance = 0.0f;
		m_pVehicle = nil;
		m_pTransmission = nil;
		m_nIndex = 0;
		m_fVelocityChange = 0.0f;
	}
};
enum { REFLECTION_TOP, REFLECTION_BOTTOM, REFLECTION_LEFT, REFLECTION_RIGHT, REFLECTION_UP };
enum { PLAY_STATUS_STOPPED, PLAY_STATUS_PLAYING, PLAY_STATUS_FINISHED };
enum { LOADING_STATUS_NOT_LOADED, LOADING_STATUS_LOADED, LOADING_STATUS_LOADING, LOADING_STATUS_FAILED };
enum { PED_COMMENT_VOLUME = 127, PED_COMMENT_VOLUME_BEHIND_WALL = 31, COLLISION_MAX_DIST = 60 };

struct tRecentScriptSound { // size 0x30, name ours: see 2A66D0
	uint32 m_nKey;  // 0x00
	CVector m_vecPos; // 0x10
	uint8 m_nSound;  // 0x20
	uint32 m_nTime;  // 0x24
};
struct tRecentPedSound { // size 0xC, name ours: see 2A67E8
	uint32 m_nKey; // 0x0
	uint32 m_nSound; // 0x4
	uint32 m_nTime; // 0x8
};
enum { NUM_RECENT_SCRIPT_SOUNDS = 10, NUM_RECENT_PED_SOUNDS = 15 };

class cAudioManager {
public: // size 0x7C30
	bool8 m_bIsInitialised; // 0x0
	bool8 m_bIsSurround; // 0x1
	bool8 unk_2;  // 0x2, flips with every mission sample started
	bool8 m_bReduceReleasingPriority; // 0x3
	uint8 m_nActiveSamples; // 0x4
	bool8 m_bDoubleVolume; // 0x5
	bool8 m_bDynamicAcousticModelingStatus; // 0x6
	uint8 m_nChannelOffset; // 0x7
	float m_fSpeedOfSound; // 0x8
	bool8 m_bTimerJustReset; // 0xC
	uint32 m_nTimer; // 0x10
	uint32 m_nNextRepeatTime; // 0x14, time until which no second script sound 0x55 at the same place is started
	CVector m_vecLastRepeatPos; // 0x20, that place
	tSound m_sQueueSample; // 0x30
	uint8 m_nActiveQueue; // 0x90
	tSound m_aRequestedQueue[NUM_SOUND_QUEUES][NUM_CHANNELS_GENERIC]; // 0xA0
	uint8 m_aRequestedOrderList[NUM_SOUND_QUEUES][NUM_CHANNELS_GENERIC]; // 0x1C60
	uint8 m_nRequestedCount[NUM_SOUND_QUEUES]; // 0x1CAA
	tSound m_asActiveSamples[NUM_CHANNELS_GENERIC]; // 0x1CB0
	tAudioEntity m_asAudioEntities[NUM_AUDIOENTITIES]; // 0x2A90
	uint32 m_aAudioEntityOrderList[NUM_AUDIOENTITIES]; // 0x6140
	uint32 m_nAudioEntitiesCount; // 0x6528
	CVector m_avecReflectionsPos[MAX_REFLECTIONS]; // 0x6530
	float m_afReflectionsDistances[MAX_REFLECTIONS]; // 0x6580
	cAudioScriptObjectManager m_sAudioScriptObjectManager; // 0x6594
	bool8 m_bIsPlayerShutUp; // 0x6638
	uint8 m_nPlayerMood; // 0x6639
	uint32 m_nPlayerMoodTimer; // 0x663C
	uint32 unk_6640;
	bool8 m_bGenericSfx; // 0x6644
	cPedComments m_sPedComments; // 0x6650
	int32 m_nFireAudioEntity; // 0x6E00
	int32 m_nWaterCannonEntity; // 0x6E04
	int32 m_nPoliceChannelEntity; // 0x6E08
	cPoliceRadioQueue m_sPoliceRadioQueue; // 0x6E0C
	cAMCrime m_aCrimes[10]; // 0x6F00
	int32 m_nFrontEndEntity; // 0x70E0
	int32 m_nCollisionEntity; // 0x70E4
	cAudioCollisionManager m_sCollisionManager; // 0x70F0
	int32 m_nProjectileEntity; // 0x7840
	int32 m_nEscalatorEntity; // 0x7844
	int32 m_nBridgeEntity; // 0x7848, still created, but nothing processes it
	CVector m_vecMissionAudioPosition[MISSION_AUDIO_SLOTS]; // 0x7850
	bool8 m_bIsMissionAudio2D[MISSION_AUDIO_SLOTS]; // 0x78A0
	uint32 m_nMissionAudioSampleIndex[MISSION_AUDIO_SLOTS]; // 0x78A8
	uint8 m_nMissionAudioLoadingStatus[MISSION_AUDIO_SLOTS]; // 0x78BC
	uint8 m_nMissionAudioPlayStatus[MISSION_AUDIO_SLOTS]; // 0x78C1
	bool8 m_bIsMissionAudioPlaying[MISSION_AUDIO_SLOTS]; // 0x78C6
	uint32 m_nMissionAudioFramesToPlay[MISSION_AUDIO_SLOTS]; // 0x78CC
	bool8 m_bIsMissionAudioAllowedToPlay[MISSION_AUDIO_SLOTS]; // 0x78E0
	bool8 m_bIsMissionAudioPhoneCall[MISSION_AUDIO_SLOTS]; // 0x78E5
	uint8 m_nMissionAudioChannel[MISSION_AUDIO_SLOTS]; // 0x78EA, number of the mission audio channel, name ours
	uint8 m_nGlobalSfxVolumeMultiplier; // 0x78EF
	uint32 m_anRandomTable[5]; // 0x78F0
	uint8 m_nTimeSpent; // 0x7904
	bool8 m_bIsPaused; // 0x7905
	bool8 m_bWasPaused; // 0x7906
	uint32 m_FrameCounter; // 0x7908
	int32 unk_790C;
	bool8 m_bPlayerStatusComments;      // 0x7910
	tRecentScriptSound m_aRecentScriptSounds[NUM_RECENT_SCRIPT_SOUNDS]; // 0x7920
	tRecentPedSound m_aRecentPedSounds[NUM_RECENT_PED_SOUNDS]; // 0x7B00
	uint32 m_nPlayerFootstepBank; // 0x7BB4, name ours: ProcessSpecial loads the bank for the surface under the player
	uint32 GetRandomNumber(uint32 i) { return m_anRandomTable[i]; }

	cAudioManager(); // 237C28
	bool8 IsPhoneCallActive() // name ours
	{
		for (int32 i = 0; i < MISSION_AUDIO_SLOTS; i++)
			if (m_bIsMissionAudioPhoneCall[i])
				return TRUE;
		return FALSE;
	}
	~cAudioManager();
	void PostInitialiseGameSpecificSetup(); // 19E270
	void PreTerminateGameSpecificShutdown(); // 19E4B0
	void PostTerminateGameSpecificShutdown(); // 19E5D0
	void ResetAudioLogicTimers(uint32 timer); // 19E5D8
	float GetDistanceSquared(const CVector &v); // 19E6F0
	void CalculateDistance(uint8 &condition, float dist); // 19E770
	CVehicle *FindVehicleOfPlayer(); // 19E798
	void ProcessSpecial(); // 19E808
	void ProcessEntity(int32 sound); // 19EB48
	void ProcessPhysical(int32 id); // 19ED18
	// 356448, entities of type 7 (other players of a network game), names ours
	void ProcessNetVehicle(CPhysical *vehicle);
	void UpdateNetGasPedalAudio(CNetVehicle *veh, int32 vehType); // 356808
	bool ProcessNetVehicleEngine(cNetVehicleParams &params); // 3568C8
	bool ProcessNetReverseGear(cNetVehicleParams &params); // 3573E8
	// 357658
	float GetNetVehicleDriveWheelSkidValue(CNetVehicle *veh, tWheelState wheelState, float gasPedalAudio,
		cTransmission *transmission, float velocityChange);
	// 357818
	float GetNetVehicleNonDriveWheelSkidValue(
		CNetVehicle *veh, tWheelState wheelState, cTransmission *transmission, float velocityChange);
	bool ProcessNetVehicleSkidding(cNetVehicleParams &params); // 3578E0
	bool ProcessNetVehicleRoadNoise(cNetVehicleParams &params); // 357D90
	bool ProcessNetEngineDamage(cNetVehicleParams &params); // 358110
	bool ProcessNetVehicleDoors(cNetVehicleParams &params); // 358358
	bool ProcessNetVehicleFlatTyre(cNetVehicleParams &params); // 358628
	bool ProcessNetVehicleHorn(cNetVehicleParams &params); // 3589B0
	bool ProcessNetVehicleSiren(cNetVehicleParams &params); // 358D18
	bool NetVehicleUsesSiren(cNetVehicleParams &params); // 358FE8
	void ProcessNetPed(CPhysical *ped); // 1BE720
	void ProcessNetPedOneShots(cNetPedParams &params); // 1BE798
	void ProcessVehicle(CPhysical *vehicle); // 19ED80
	void ProcessModelPlane(cVehicleParams &params); // 1B7B20, names of the new functions are ours
	bool ProcessJetskiEngine(cVehicleParams &params); // 1BD438
	// a vehicle other than a boat (model plane, jet ski) moving over water, 1BD8D0
	bool ProcessVehicleOnWater(cVehicleParams &params);
	bool ProcessFork(cVehicleParams &params); // 1BE640
	void ProcessBicycle(cVehicleParams &params); // 1C7B60
	void ProcessPlayersBicycle(cVehicleParams &params); // 1C7F60
	float GetPedalVolume(float speed); // volume curve of the pedalling, 1C8410
	float GetChainVolume(float speed); // 1C8518
	bool ProcessCarHeli(cVehicleParams &params); // 19F2A8
	void ProcessRainOnVehicle(cVehicleParams &params); // 1A0280
	bool ProcessReverseGear(cVehicleParams &params); // 1A0428
	void ProcessModelHeliVehicle(cVehicleParams &params); // 1A0628
	void ProcessModelVehicle(cVehicleParams &params); // 1A0860
	bool ProcessVehicleFlatTyre(cVehicleParams &params); // 1A0ED0
	bool ProcessVehicleRoadNoise(cVehicleParams &params); // 1A1160
	bool ProcessWetRoadNoise(cVehicleParams &params); // 1A1168
	bool ProcessVehicleEngine(cVehicleParams &params); // 1A1368
	void UpdateGasPedalAudio(CVehicle *veh, int32 vehType); // 1A1BB8
	void PlayerJustGotInCar(); // 1A1C30
	void PlayerJustLeftCar(); // 1A1C48
	// 1A1C50
	void AddPlayerCarSample(uint8 emittingVolume, uint32 freq, uint32 sample, uint8 bank, uint8 counter,
		uint8 notLooping, cVehicleParams &params);
	void ProcessCesna(cVehicleParams &params); // 1A1D58
	void ProcessPlayersVehicleEngine(cVehicleParams &params, CVehicle *veh); // 1A1ED8
	bool ProcessVehicleSkidding(cVehicleParams &params); // 1A2BD0
	// 1A2F38
	float GetVehicleDriveWheelSkidValue(
		CVehicle *veh, tWheelState wheelState, float gasPedalAudio, cTransmission *transmission, float velocityChange);
	// 1A30A8
	float GetVehicleNonDriveWheelSkidValue(
		CVehicle *veh, tWheelState wheelState, cTransmission *transmission, float velocityChange);
	bool ProcessVehicleHorn(cVehicleParams &params); // 1A3120
	bool UsesSiren(const cVehicleParams &params); // 1A3338
	bool UsesSirenSwitching(const cVehicleParams &params); // 1A3358
	bool ProcessVehicleSirenOrAlarm(cVehicleParams &params); // 1A3398
	bool ProcessVehicleReverseWarning(cVehicleParams &params); // 1A3678
	bool ProcessVehicleDoors(cVehicleParams &params); // 1A37D0
	bool ProcessAirBrakes(cVehicleParams &params); // 1A39D0
	bool ProcessEngineDamage(cVehicleParams &params); // 1A3BA0
	bool ProcessCarBombTick(cVehicleParams &params); // 1A3D40
	void ProcessVehicleOneShots(cVehicleParams &params); // 1A3EA0
	bool ProcessTrainNoise(cVehicleParams &params); // 1A50D0
	bool ProcessFerryNoise(cVehicleParams &params); // 1A5228
	bool ProcessBoatEngine(cVehicleParams &params); // 1A5418
	bool ProcessBoatMovingOverWater(cVehicleParams &params); // 1A5940
	void ProcessPlane(cVehicleParams &params); // 1A5AA8
	void ProcessJumbo(cVehicleParams &params); // 1A5B50
	void ProcessJumboTaxi(); // 1A5CD8
	void ProcessJumboAccel(CPlane *plane); // 1A5D28
	void ProcessJumboTakeOff(CPlane *plane); // 1A5E90
	void ProcessJumboFlying(); // 1A5F78
	void ProcessJumboLanding(CPlane *plane); // 1A5FB8
	void ProcessJumboDecel(CPlane *plane); // 1A60B8
	bool SetupJumboTaxiSound(uint8 vol); // 1A6180
	bool SetupJumboWhineSound(uint8 emittingVol, uint32 freq); // 1A62B0
	bool SetupJumboEngineSound(uint8 vol, uint32 freq); // 1A6378
	bool SetupJumboFlySound(uint8 emittingVol); // 1A6468
	bool SetupJumboRumbleSound(uint8 emittingVol); // 1A6530
	int32 GetJumboTaxiFreq(); // 1A6648
	void ProcessPed(CPhysical *ped); // 1A6688
	void ProcessPedOneShots(cPedParams &params); // 1A6708
	void SetPedTalkingStatus(CPed *ped, uint8 status); // 1A8508
	void SetPlayersMood(uint8 mood, uint32 time); // 1A8520
	void ProcessPlayerMood(); // 1A8558
	void SetupPedComments(cPedParams &params, uint16 sound); // 1A8618
	uint32 GetPedCommentSfx(CPed *ped, uint16 sound); // 1A88D8
	uint32 GetPlayerTalkSfx(CPed *ped, uint16 sound); // 1A9238
	uint32 GetGenericMaleTalkSfx(CPed *ped, uint16 sound); // 1AA260
	uint32 GetGenericFemaleTalkSfx(CPed *ped, uint16 sound); // 1AA330
	uint32 GetCharacterTalkSfx(CPed *ped, uint16 sound); // 1C8558, name ours: by CPed::m_nVoice
	void ProcessExplosions(int32 explosion); // 1B1630
	void ProcessFires(int32 entity); // 1B1898
	void ProcessWaterCannon(int32 id); // 1B1BF0
	void ProcessScriptObject(int32 id); // 1B1D68
	void ProcessOneShotScriptObject(uint8 sound); // 1B1DF0
	void ProcessLoopingScriptObject(uint8 sound); // 1B2A98
	void ProcessWeather(int32 id); // 1B2EC0
	void ProcessFrontEnd(); // 1B3300
	void ProcessProjectiles(); // 1B3868
	// 1C5B60, name ours
	void SetUpPedOneShot(uint32 sample, uint8 &counter, uint8 &vol, float &maxDistSquared, uint8 &unk);
	// 1C5BE8, name ours
	void SetUpPedOneShot(uint32 sample, uint8 &counter, uint8 &vol, float &maxDistSquared, uint8 &unk, uint32 frequency,
		uint8 volume, const wchar_t *name);
	void ProcessEscalators(); // 1C5ED8
	void ProcessGarages(); // 1B3D00
	void ProcessFireHydrant(); // 1B4170
	bool8 MissionScriptAudioUsesPoliceChannel(uint32 sfx); // 1B4390, always FALSE
	uint8 GetMissionScriptPoliceAudioPlayingStatus(); // 22CB70
	void PreloadMissionAudioWithSpeaker(uint8 slot, char *name, int32 pedHandle, char *textKey); // 1C6788, name ours
	void PreloadMissionAudio(uint8 slot, char *name); // 1C6820
	int32 ReserveMissionAudioSlot(); // 1C6968, name ours
	int32 GetNumReservedMissionAudioSlots(); // 1C69A8, name ours
	void SetMissionAudioLoaded(uint8 slot, uint32 length); // 1C69E0, name ours
	void ReleaseMissionAudioSlot(uint8 slot); // 1C6A30, name ours
	void ResetMissionAudioSlot(uint8 slot); // 1C6AA8, name ours
	bool ReleasesMissionAudioSlotItself(uint8 slot); // 1C6B78, name ours
	int32 GetMissionAudioLength(uint8 slot); // 1C6C68, in ms, name ours
	void StopMissionAudioOfPed(CPed *ped); // 1C6FA8, name ours
	int32 IsMissionAudioDucking(uint8 slot); // 1C7138, name ours: second parameter of PlayLoadedMissionAudio
	void AddRecentScriptSound(uint8 sound, const CVector &pos, uint32 unk); // 2A66D0, name ours
	bool HasScriptSoundBeenPlayedRecently(uint8 sound, const CVector &pos, uint32 unk); // 2A6740, name ours
	void AddRecentPedSound(uint32 sound, uint32 key); // 2A67E8, name ours
	bool HasPedSoundBeenPlayedRecently(uint8 sound, uint32 key); // 2A6838, name ours
	void SetPlayerStatusComments(int32 state); // 0x1C2028, name ours, sets m_bPlayerStatusComments
	void KeepMissionAudio(int32 slot); // 1C2030, name ours: the slot is not released at the end
	uint32 GetRadioPosition(); // 1C2050, name ours
	void SetPedVoice(int32 pedHandle, int32 voice); // 1C20A8, name ours: CPed 0x8F8
	int32 unk_1C20D8(); // returns 0
	void unk_1C20E0(); // empty
	uint8 GetMissionAudioLoadingStatus(uint8 slot); // 1B44B8
	void SetMissionAudioLocation(uint8 slot, float x, float y, float z); // 1B4510
	void PlayLoadedMissionAudio(uint8 slot, int32 duck); // 1C6D78
	bool ShouldDuckMissionAudio(uint8 slot); // 1B45C0
	bool IsMissionAudioSampleFinished(uint8 slot); // 1B4610
	void ClearMissionAudio(uint8 slot); // 1B46C0
	void ProcessMissionAudio(); // 1B4768
	void ProcessMissionAudioSlot(uint8 slot); // 1B4800
	void GetPhrase(uint32 &phrase, uint32 &prevPhrase, uint32 sample, uint32 maxOffset); // 1B5098
	void InitialisePoliceRadioZones(); // 22C798
	void InitialisePoliceRadio(); // 22CA28
	void ResetPoliceRadio(); // 22CAA0
	void DoPoliceRadioCrackle(); // 22CB78
	void ReportCrime(eCrimeType crime, const CVector &pos); // 22D220
	bool8 SetupCrimeReport(); // 22CC18, no caller
	void AgeCrimes(); // 22D830
	void PlaySuspectLastSeen(float x, float y, float z); // 22D378
	void Initialise(); // 237F38
	void Terminate(); // 237FD0
	void Service(); // 2380B0
	int32 CreateEntity(eAudioType type, void *entity); // 238160
	void DestroyEntity(int32 id); // 238238
	void SetEntityStatus(int32 id, uint8 status); // 238320
	void PlayOneShot(int32 index, uint16 sound, float vol, float unk); // 2A69E0
	void SetEffectsMasterVolume(uint8 volume); // 238558
	void SetMusicMasterVolume(uint8 volume); // 238580
	void SetEffectsFadeVol(uint8 volume); // 2385A8
	void SetMusicFadeVol(uint8 volume); // 2385D0
	void SetOutputMode(uint8 surround); // 2385F8
	void ResetTimers(uint32 time); // 238600
	void DestroyAllGameCreatedEntities(); // 238720
	void ServiceSoundEffects(); // 2387D8
	uint8 ComputeVolume(uint8 emittingVolume, float maxDistance, float distance); // 238A10
	void TranslateEntity(CVector *v1, CVector *v2); // 238A98
	uint8 ComputeFrontRearMix(float dist, CVector *vec); // 238BE8
	uint8 ComputePan(float dist, CVector *vec); // 238C90
	// 238D30
	uint32 ComputeDopplerEffectedFrequency(uint32 oldFreq, float position1, float position2, float speedMultiplier);
	int32 RandomDisplacement(uint32 seed); // 238E80
	void InterrogateAudioEntities(); // 238EF0
	void AddSampleToRequestedQueue(uint8 unk = 0); // 238F70
	void AddDetailsToRequestedOrderList(uint8 sample); // 2391E0
	void AddReflectionsToRequestedQueue(); // 2392C8
	void UpdateReflections(); // 2395F8
	void AddReleasingSounds(); // 239B48
	void ProcessActiveQueues(); // 239DF0
	void ClearRequestedQueue(); // 23A788
	void ClearActiveSamples(); // 23A7E0
	void GenerateIntegerRandomNumberTable(); // 23A8A0
	// 23A940
	void DirectlyEnqueueSample(uint32 sample, uint8 bank, uint32 counter, uint32 priority, uint32 freq, uint8 volume,
		uint8 framesToPlay, uint32 mono = 0);
	// 2B3740
	void ReportCollision(
		CEntity *entity1, CEntity *entity2, uint8 surface1, uint8 surface2, float collisionPower, float intensity2);
	void ServiceCollisions(); // 2B3BF0
	void SetUpOneShotCollisionSound(const cAudioCollision &col); // 2B3EA8
	void SetUpLoopingCollisionSound(const cAudioCollision &col, uint8 counter); // 2B4348
	uint8 SetLoopingCollisionRequestedSfxFreqAndGetVol(const cAudioCollision &audioCollision); // 2B4458
	float GetCollisionOneShotRatio(uint32 a, float b); // 2B46D0
	void SetUpBicycleCollisionSound(uint32 index, const cAudioCollision &col); // 312B40
	float GetCollisionRatio(float a, float b, float c, float d); // 2B49F0
	bool UsesReverseWarning(uint32 model); // 1A3640
	bool HasAirBrakes(uint32 model); // 1A3B68
	bool8 LoadBankIfNecessary(uint8 bank); // 23A8E8
	bool8 IsMissionAudioSamplePlaying(uint8 slot); // 1B4668
};
extern cAudioManager AudioManager;
