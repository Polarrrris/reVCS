// Writing and reading of the saved game. Names from Vice City (save/GenericGameStorage.cpp) and from the tables
#include "tinyxml.h"
#include "formats.h"
#include "types.h"
#include "memorycard.h"
#include "genericgamestorage.h"
#include "text.h"
#include "timer.h"
#include "clock.h"
#include "weather.h"
#include "timecycle.h"
#include "camera.h"
#include "pad.h"
#include "radar.h"
#include "mblur.h"
#include "frontend.h"
#include "vehicle.h"
#include "game.h"
#include "stats.h"
#include "world.h"
#include "playerinfo.h"
#include "ped.h"
#include "pools.h"
#include "object.h"
#include "projectileinfo.h"
#include "streaming.h"
#include "worldstream.h"
#include "heap.h"
#include "dmaudio.h"
#include "script.h"
#include "garages.h"
#include "preferences.h"
#include "gamelogic.h"
#include "musicmanager.h"
#include "timestep.h"
#ifdef LCS_LIBRW
#include "../extras/settings.h"
#endif

extern "C" {
char *strncat(char *dst, const char *src, size_t n);
int strncmp(const char *, const char *, size_t);
char *strcat(char *, const char *);
}
void RsSetScreenOffset(int32 x, int32 y); // 100448, name ours
extern cMusicManager MusicManager;

#define SAVE_BUFFER_SIZE 0x18000 // size of the file

// names of these ours
uint8 *pDataBuffer = nil;
uint8 *pDataSave = nil;  // where the next block is written
uint8 *pDataLoad = nil;  // the block that is read next
// Data that other files use (values and addresses from the original program)
bool gbUnk489EFC = false; // set by unk_3AE8F8 with the two below, names ours; nothing reads them
int32 gUnk489F00 = 0; // 0x489F00
uint32 nDataBufferSize = 0;
int32 unk_489F08 = 0; // a load buffer is left, name of the variable unknown
// Data that other files use (values and addresses from the original program)
int32 unk_489F0C = 0; // 0x489F0C, set to 0 at the end of a pause
int32 unk_489F10 = 0, unk_489F14 = 0; // only cleared, in ClearLoadBuffer

int32 TimeStartedCountingForFade = 0;
int32 TimeToStayFadedBeforeFadeOut = 1750;
int32 LevelToLoad = 0;  // 489f20
bool b_FoundRecentSavedGameWantToLoad = false;

uint16 SlotSaveDate[MAX_SLOTS][SLOT_NAME_LENGTH];
uint32 CheckSum;
char ValidSaveName[32];
char SaveFileNameJustSaved[32];
int32 Slots[MAX_SLOTS];
uint16 SlotFileName[MAX_SLOTS][SLOT_NAME_LENGTH];
//! @bug too short for the longest path of a save (this array and the next)
char LoadFileName[32 PC_ONLY(+96)];
char MostRecentFile[32 PC_ONLY(+96)];
uint32 RadioStationPosition[9];

struct DataBlock {
	char tag[4];
	uint32 size;
	uint8 data[1];
};

// 3ac678 and 3ac6b0, new, names ours: memory for the packed game out of the streaming heap
void *
AllocateSaveBuffer(uint32 size)
{
	CStreaming::MakeSpaceFor(size);
	return cSmallHeap::msInstance.Allocate(size);
}

void
FreeSaveBuffer(void *buffer)
{
	cSmallHeap::msInstance.Free(buffer);
}

void
GetBufferAddress(uint8 *buffer, uint32 size)
{
	pDataBuffer = buffer;
	pDataSave = buffer;
	pDataLoad = buffer;
	nDataBufferSize = size;
}

uint8 *
GetBuffer()
{
	return pDataBuffer;
}

void
writeDataBlock(const char *tag, const void *data, uint32 size)
{
	if (data == nil || size == 0)
		return;
	uint32 alignedSize = (size + 3) & ~3;
	*pDataSave = tag[0];
	*++pDataSave = tag[1];
	*++pDataSave = tag[2];
	*++pDataSave = tag[3];
	pDataSave++;
	*(uint32 *)pDataSave = size;
	pDataSave += 4;
	memset(pDataSave, 0, alignedSize);
	memcpy(pDataSave, data, size);
	pDataSave += alignedSize;
}

bool
checkDataBlock(const char *tag)
{
	return strncmp((char *)pDataLoad, tag, 4) == 0;
}

uint32
readDataBlockSize()
{
	return ((DataBlock *)pDataLoad)->size;
}

uint8 *
readDataBlockData()
{
	return ((DataBlock *)pDataLoad)->data;
}

bool
readDataBlock(void *data, uint32 size)
{
	DataBlock *block = (DataBlock *)pDataLoad;
	uint8 *src = block->data;
	if (size < block->size)
		return false;
	memcpy(data, src, block->size);
	pDataLoad += block->size + 8;
	return true;
}

// 3ac8c0, new, name ours: takes as much as there is room for
void
readDataBlockPart(void *data, uint32 size)
{
	DataBlock *block = (DataBlock *)pDataLoad;
	uint32 blockSize = block->size;
	uint8 *src = block->data;
	if (size < blockSize)
		memcpy(data, src, size);
	else
		memcpy(data, src, blockSize);
	pDataLoad += blockSize + 8;
}

void
skipDataBlock()
{
	pDataLoad += ((((DataBlock *)pDataLoad)->size + 3) & ~3) + 8;
}

void
ClearLoadBuffer()
{
	if (GetBuffer() != nil) {
		FreeSaveBuffer(GetBuffer());
		pDataBuffer = nil;
		pDataSave = nil;
		pDataLoad = nil;
		nDataBufferSize = 0;
	}
	unk_489F10 = unk_489F14 = 0;
}

void
SetSaveData(SaveDataType *data)
{
	data->m_nVersion = 3;
	data->m_nLevel = CGame::currLevel;
	data->m_nArea = CGame::currArea;
	data->m_nLanguage = cLanguage::Instance()->language;
	data->m_nMillisecondsPerGameMinute = CClock::ms_nMillisecondsPerGameMinute;
	data->m_nLastClockTick = CClock::ms_nLastClockTick;
	data->m_nGameClockHours = CClock::ms_nGameClockHours;
	data->m_nGameClockMinutes = CClock::ms_nGameClockMinutes;
	data->m_nGameClockSeconds = (uint8)CClock::ms_nGameClockSeconds;
	data->m_nTotalTimePlayed = CTimer::m_snTotalTimePlayedInMilliseconds + CTimer::m_snTimeInMilliseconds;
	data->m_fTimeScale = CTimer::ms_fTimeScale;
	data->m_fTimeStep = CTimer::ms_fTimeStep;
	data->m_fTimeStepNonClipped = CTimer::ms_fTimeStepNonClipped;
	data->m_fTimeStep2 = CTimeStep::ms_fTimeStep;
	data->m_nFrameCounter = CTimer::m_FrameCounter;
	data->m_nOldWeatherType = CWeather::OldWeatherType;
	data->m_nNewWeatherType = CWeather::NewWeatherType;
	data->m_nForcedWeatherType = CWeather::ForcedWeatherType;
	data->m_nWeatherTypeInList = CWeather::WeatherTypeInList;
	data->m_fWeatherInterpolation = CWeather::InterpolationValue;
	data->m_fCameraPosX = TheCamera.GetMatrix().px;
	data->m_fCameraPosY = TheCamera.GetMatrix().py;
	data->m_fCameraPosZ = TheCamera.GetMatrix().pz;
	data->m_fCarZoomIndicator = TheCamera.CarZoomIndicator;
	data->m_fPedZoomIndicator = TheCamera.PedZoomIndicator;
	data->m_nExtraColour = pTimeCycle->m_ExtraColour;
	data->m_bExtraColourOn = pTimeCycle->m_bExtraColourOn;
	data->m_fExtraColourInter = pTimeCycle->m_ExtraColourInter;
	data->m_nBrightness = cPreferences::Instance()->GetBrightness();
	data->m_bShowHud = cPreferences::Instance()->GetShowHud();
	data->m_bShowSubtitles = cPreferences::Instance()->GetSubtitles();
	data->m_nRadarMode = cPreferences::Instance()->GetRadarMode();
	data->m_nBlurOn = CMBlur::BlurOn;
	data->m_nScreenOffsetX = cPreferences::Instance()->GetScreenOffsetX();
	data->m_nScreenOffsetY = cPreferences::Instance()->GetScreenOffsetY();
	data->m_bWideScreen = cPreferences::Instance()->GetWidescreen();
	data->m_nMusicVolume = cPreferences::Instance()->GetMusicVolume();
	data->m_nSfxVolume = cPreferences::Instance()->GetEffectsVolume();
	data->m_nRadioStation = cPreferences::Instance()->GetRadioStation();
	data->m_bMono = cPreferences::Instance()->GetMono();
	data->m_nPadMode = CPad::GetPad(0)->Mode;
	data->m_bInvertLook = CPad::bInvertLook4Pad;
	data->m_bUseVibration = cPreferences::Instance()->GetUseVibration();
	data->m_bTrails = cPreferences::Instance()->GetTrails();
	data->m_bAllTaxisHaveNitro = CVehicle::bAllTaxisHaveNitro;
	data->m_bMapTargetSet = cPreferences::Instance()->GetMapTargetSet();
	data->m_vecMapTarget.x = cPreferences::Instance()->GetMapTarget()->x;
	data->m_vecMapTarget.y = cPreferences::Instance()->GetMapTarget()->y;
	data->m_bUserTracks = cPreferences::Instance()->GetRadioMode() != 0;
	data->m_bHasPlayerCheated = CPad::bHasPlayerCheated;
	data->ShownSpots = cPreferences::Instance()->GetShownSpots();
	data->ShowEmpires = cPreferences::Instance()->GetShowEmpires();
	data->m_entranceX = CRadar::Instance()->GetEntrance().x;
	data->m_entranceY = CRadar::Instance()->GetEntrance().y;
	data->m_entranceZ = CRadar::Instance()->GetEntrance().z;
	data->m_date.GetCurrentSystemTimeStamp();
}

void
LoadSaveData(const SaveDataType *data)
{
	cLanguage::Instance();
	CGame::currLevel = (eLevelName)data->m_nLevel;
	CGame::currArea = data->m_nArea;
	CTimer::m_snTotalTimePlayedInMilliseconds = data->m_nTotalTimePlayed;
	CTimer::ms_fTimeScale = data->m_fTimeScale;
	CTimer::ms_fTimeStep = data->m_fTimeStep;
	CTimer::ms_fTimeStepNonClipped = data->m_fTimeStepNonClipped;
	CTimeStep::ms_fTimeStep = data->m_fTimeStep2;
	CTimer::m_FrameCounter = data->m_nFrameCounter;
	CWeather::OldWeatherType = data->m_nOldWeatherType;
	CWeather::NewWeatherType = data->m_nNewWeatherType;
	CWeather::ForcedWeatherType = data->m_nForcedWeatherType;
	CWeather::WeatherTypeInList = data->m_nWeatherTypeInList;
	CWeather::InterpolationValue = data->m_fWeatherInterpolation;
	TheCamera.GetMatrix().px = data->m_fCameraPosX;
	TheCamera.GetMatrix().py = data->m_fCameraPosY;
	TheCamera.GetMatrix().pz = data->m_fCameraPosZ;
	TheCamera.CarZoomIndicator = data->m_fCarZoomIndicator;
	TheCamera.PedZoomIndicator = data->m_fPedZoomIndicator;
	pTimeCycle->m_ExtraColour = data->m_nExtraColour;
	pTimeCycle->m_bExtraColourOn = data->m_bExtraColourOn;
	pTimeCycle->m_ExtraColourInter = data->m_fExtraColourInter;
	cPreferences::Instance()->SetBrightness(data->m_nBrightness);
	cPreferences::Instance()->SetShowHud(data->m_bShowHud != 0);
	cPreferences::Instance()->SetSubtitles(data->m_bShowSubtitles != 0);
	cPreferences::Instance()->SetRadarMode(data->m_nRadarMode);
	CMBlur::BlurOn = data->m_nBlurOn;
	cPreferences::Instance()->SetScreenOffsetX(data->m_nScreenOffsetX);
	cPreferences::Instance()->SetScreenOffsetY(data->m_nScreenOffsetY);
	cPreferences::Instance()->SetWidescreen(data->m_bWideScreen);
	// belongs to the machine, not to the game that was saved
	REPLAY(if (SettingAdapt()) cPreferences::Instance()->SetWidescreen(SettingWide());)
	RsSetScreenOffset(cPreferences::Instance()->GetScreenOffsetX(), cPreferences::Instance()->GetScreenOffsetY());
	cPreferences::Instance()->SetMusicVolume(data->m_nMusicVolume);
	cPreferences::Instance()->SetEffectsVolume(data->m_nSfxVolume);
	cPreferences::Instance()->SetRadioStation(data->m_nRadioStation);
	cPreferences::Instance()->SetMono(data->m_bMono != 0);
	CPad::GetPad(0)->Mode = data->m_nPadMode;
	CPad::bInvertLook4Pad = data->m_bInvertLook;
	cPreferences::Instance()->SetTrails(data->m_bTrails != 0);
	cPreferences::Instance()->SetUseVibration(data->m_bUseVibration != 0);
	CVehicle::bAllTaxisHaveNitro = data->m_bAllTaxisHaveNitro;
	CPad::bHasPlayerCheated = data->m_bHasPlayerCheated;
	if (data->m_bMapTargetSet) {
		cPreferences::Instance()->SetMapTarget(CVector2D(data->m_vecMapTarget.x, data->m_vecMapTarget.y));
		cPreferences::Instance()->SetMapTargetBlip(
			CRadar::Instance()->SetTargetBlip(CVector(data->m_vecMapTarget.x, data->m_vecMapTarget.y, 0.0f)));
		if (cPreferences::Instance()->GetMapTargetBlip() != 0)
			cPreferences::Instance()->SetMapTargetSet(true);
	} else
		cPreferences::Instance()->SetMapTargetSet(false);
	if (data->m_bUserTracks)
		cUserTracks::Instance();
	cPreferences::Instance()->SetRadioMode(0);
	cUserTracks::Instance();
	CClock::Initialise(data->m_nMillisecondsPerGameMinute);
	CClock::SetGameClock(data->m_nGameClockHours, data->m_nGameClockMinutes);
	cPreferences::Instance()->SetShownSpots(data->ShownSpots);
	cPreferences::Instance()->SetShowEmpires(data->ShowEmpires);
	CRadar::Instance()->SetEntrance(CVector(data->m_entranceX, data->m_entranceY, data->m_entranceZ));
}

CDate::CDate()
{
	m_nSecond = 0;
	m_nMinute = 0;
	m_nHour = 0;
	m_nDay = 0;
	m_nMonth = 0;
	m_nYear = 0;
}

void
CDate::Clear()
{
	m_nSecond = 0;
	m_nMinute = 0;
	m_nHour = 0;
	m_nDay = 0;
	m_nMonth = 0;
	m_nYear = 0;
}

bool
CDate::IsZero() const
{
	if (m_nSecond == 0 && m_nMinute == 0 && m_nHour == 0 && m_nDay == 0 && m_nMonth == 0 && m_nYear == 0)
		return true;
	return false;
}

bool
CDate::IsValid() const
{
	if (m_nSecond < 60 && m_nMinute < 60 && m_nHour < 24 && m_nDay != 0 && m_nDay < 32 && m_nMonth != 0 &&
		m_nMonth < 13)
		return true;
	return false;
}

#define ROUNDHACK(a) (((a) >> 4) * 10 + ((a) & 15))

bool
CDate::GetCurrentSystemTimeStamp()
{
	sceMcTblGetDir info;
	sceCdCLOCK rtc;

	if (!sceCdReadClock(&rtc))
		return false;
	sceScfGetLocalTimefromRTC(&rtc);
	info._Create.Sec = ROUNDHACK(rtc.second);
	info._Create.Min = ROUNDHACK(rtc.minute);
	info._Create.Hour = ROUNDHACK(rtc.hour);
	info._Create.Day = ROUNDHACK(rtc.day);
	info._Create.Month = ROUNDHACK(rtc.month);
	info._Create.Year = ROUNDHACK(rtc.year) + 2000;
	PopulateDateFields((int8 &)info._Create.Sec, (int8 &)info._Create.Min, (int8 &)info._Create.Hour,
		(int8 &)info._Create.Day, (int8 &)info._Create.Month, info._Create.Year);
	return true;
}

bool
CDate::operator>(const CDate &right) const
{
	if (m_nYear > right.m_nYear)
		return true;
	if (m_nYear == right.m_nYear) {
		if (m_nMonth > right.m_nMonth)
			return true;
		if (m_nMonth == right.m_nMonth) {
			if (m_nDay > right.m_nDay)
				return true;
			if (m_nDay == right.m_nDay) {
				if (m_nHour > right.m_nHour)
					return true;
				if (m_nHour == right.m_nHour) {
					if (m_nMinute > right.m_nMinute)
						return true;
					if (m_nMinute == right.m_nMinute) {
						if (m_nSecond > right.m_nSecond)
							return true;
					}
				}
			}
		}
	}
	return false;
}

bool
CDate::operator<(const CDate &right) const
{
	if (m_nYear < right.m_nYear)
		return true;
	if (m_nYear == right.m_nYear) {
		if (m_nMonth < right.m_nMonth)
			return true;
		if (m_nMonth == right.m_nMonth) {
			if (m_nDay < right.m_nDay)
				return true;
			if (m_nDay == right.m_nDay) {
				if (m_nHour < right.m_nHour)
					return true;
				if (m_nHour == right.m_nHour) {
					if (m_nMinute < right.m_nMinute)
						return true;
					if (m_nMinute == right.m_nMinute) {
						if (m_nSecond < right.m_nSecond)
							return true;
					}
				}
			}
		}
	}
	return false;
}

void
CDate::PopulateDateFields(int8 &second, int8 &minute, int8 &hour, int8 &day, int8 &month, int16 year)
{
	m_nSecond = second;
	m_nMinute = minute;
	m_nHour = hour;
	m_nDay = day;
	m_nMonth = month;
	m_nYear = year;
}

void
InitRadioStationPositionList()
{
	for (int32 i = 0; i < 9; i++)
		RadioStationPosition[i] = 0xFFFFFFFF;
}

bool
GenericSave(int32 file)
{
	uint32 scriptSize = 0;
	uint32 garageSize = 0;
	uint32 playerSize = 0;
	uint32 statsSize = 0;

	uint8 *work_buff = (uint8 *)AllocateSaveBuffer(SAVE_BUFFER_SIZE);
	ClearLoadBuffer();
	GetBufferAddress((uint8 *)AllocateSaveBuffer(SAVE_BUFFER_SIZE), SAVE_BUFFER_SIZE);
	SaveDataType saveData;
	SetSaveData(&saveData);
	writeDataBlock("SIMP", &saveData, sizeof(saveData));
	CTheScripts::SaveAllScripts(work_buff, &scriptSize);
	writeDataBlock("SRPT", work_buff, scriptSize);
	CGarages::Save(work_buff, &garageSize);
	writeDataBlock("GRGE", work_buff, garageSize);
	CWorld::Players[CWorld::PlayerInFocus].SavePlayerInfo(work_buff, &playerSize);
	writeDataBlock("PLYR", work_buff, playerSize);
	CStats::SaveStats(work_buff, &statsSize);
	writeDataBlock("STAT", work_buff, statsSize);
	CRadar::Instance()->SavePaths(work_buff, &statsSize);
	writeDataBlock("OVER", work_buff, statsSize);

	uint32 sum = 0;
	uint8 *buffer = GetBuffer();
	TheMemoryCard.WritetoMemCard(file, buffer, Align4Bytes(SAVE_BUFFER_SIZE - 4));
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS)
		goto error;
	{
		uint8 *p = GetBuffer();
		while (p - GetBuffer() < Align4Bytes(SAVE_BUFFER_SIZE - 4))
			sum += *p++;
	}
	TheMemoryCard.WritetoMemCard(file, &sum, sizeof(sum));
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS) {
	error:
		if (work_buff)
			FreeSaveBuffer(work_buff);
		ClearLoadBuffer();
		return false;
	}
	CPad::FixPadsAfterSave();
	if (work_buff)
		FreeSaveBuffer(work_buff);
	ClearLoadBuffer();
	return true;
}

bool
GenericLoad()
{
	int32 file;
	int32 size;

	file = 0;
	CheckSum = 0;
	cLanguage::Instance();
	CPad::ResetCheats();
	size = 0;
	if (!OpenSlotFileForLoad(&file, &size))
		return false;
	size = SAVE_BUFFER_SIZE;
	CStreaming::MakeSpaceFor(SAVE_BUFFER_SIZE);
	GetBufferAddress((uint8 *)cSmallHeap::msInstance.Allocate(SAVE_BUFFER_SIZE), SAVE_BUFFER_SIZE);
	TheMemoryCard.ReadFromMemCard(file, GetBuffer(), SAVE_BUFFER_SIZE);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS) {
		TheMemoryCard.CloseMemCardFile(file);
		ClearLoadBuffer();
	failed:
		return false;
	}
	SaveDataType saveData;
	uint8 *data;
	if (!checkDataBlock("SIMP")) {
		ClearLoadBuffer();
		return false;
	}
	readDataBlockPart(&saveData, sizeof(saveData));
	if (!checkDataBlock("SRPT")) {
		ClearLoadBuffer();
		return false;
	}
	data = readDataBlockData();
	if (!CTheScripts::LoadAllScripts(data, readDataBlockSize())) {
		ClearLoadBuffer();
		//! FAKE: `return false` as in the other places does not match
		goto failed;
	}
	skipDataBlock();
	LoadSaveData(&saveData);
	if (!checkDataBlock("GRGE")) {
		ClearLoadBuffer();
		return false;
	}
	data = readDataBlockData();
	CGarages::Load(data, readDataBlockSize());
	skipDataBlock();
	CProjectileInfo::RemoveAllProjectiles();
	CObject::DeleteAllTempObjects();
	// the original has a second copy of this string and the next two, so they were not written like the first ones
	if (!checkDataBlock("PLYR\0")) {
		ClearLoadBuffer();
		return false;
	}
	CWorld::Players[CWorld::PlayerInFocus].LoadPlayerInfo(readDataBlockData(), readDataBlockSize());
	skipDataBlock();
	if (!checkDataBlock("STAT\0")) {
		ClearLoadBuffer();
		return false;
	}
	data = readDataBlockData();
	CStats::LoadStats(data, readDataBlockSize());
	skipDataBlock();
	if (!checkDataBlock("OVER\0")) {
		ClearLoadBuffer();
		return false;
	}
	CRadar::Instance()->LoadPaths(readDataBlockData(), readDataBlockSize());
	skipDataBlock();
	CStreaming::ReInit();
	DMAudio.SetMusicMasterVolume(cPreferences::Instance()->GetMusicVolume());
	DMAudio.SetEffectsMasterVolume(cPreferences::Instance()->GetEffectsVolume());
	TheMemoryCard.CloseMemCardFile(file);
	ClearLoadBuffer();
	return true;
}

bool
OpenSlotFileForLoad(int32 *file, int32 *size)
{
	TheMemoryCard.ChangeDirectory(TheMemoryCard.CurrentCard, TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dir);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS)
		return false;
	*file = TheMemoryCard.OpenMemCardFile(TheMemoryCard.CurrentCard, LoadFileName, SCE_RDONLY);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS) {
		TheMemoryCard.CloseMemCardFile(*file);
		return false;
	}
	return true;
}

bool
ReadFromMemCard(int32 file, void *buff, int32 size)
{
	TheMemoryCard.ReadFromMemCard(file, buff, size);
	return TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS;
}

bool
CheckSlotDataValid(int32 slotID)
{
	strcpy(LoadFileName, UnicodeToAsciiForSaveLoad(SlotFileName[slotID]));
	if (CheckDataNotCorrupt(slotID, LoadFileName)) {
		CStreaming::DeleteAllRslObjects();
		return true;
	}
	return false;
}

void
DoGameSpecificStuffBeforeSave()
{
	CGameLogic::PassTime(360);
	CPlayerPed *player = FindPlayerPed();
	player->m_fCurrentStamina = player->m_fMaxStamina;
	MusicManager.ResetMusicAfterReload();
}

void
RemoveInvalidCharacters(char *name)
{
	for (; *name != '\0' && *name != '\n'; name++) {
		if (*name == '?')
			*name = ' ';
	}
}

void
MakeValidSaveName(int32 slotID)
{
	char name[100];

	ValidSaveName[0] = '\0';
	sprintf(ValidSaveName, "%i ", slotID + 1);
	if (CStats::LastMissionPassedName[0] != '\0') {
		strcpy(name, UnicodeToAsciiForSaveLoad(TheText.Get(CStats::LastMissionPassedName)));
		strncat(ValidSaveName + 1, name, 21);
		if (strlen(name) > 21)
			strncat(ValidSaveName + 1, "...", 3);
	} else {
		strcpy(name, UnicodeToAsciiForSaveLoad(TheText.Get("ITBEG")));
		strncat(ValidSaveName + 1, name, 21);
	}
	RemoveInvalidCharacters(ValidSaveName);
}

uint16 *
GetNameOfSavedGame(int32 slotID)
{
	return SlotFileName[slotID];
}

// Reads the date of a saved game from its block SIMP into CMemoryCardInfo::dates. A game without a valid date gets the
// first of January 2000
int32
ReadSlotDate(int32 slotID)
{
	char path[100];
	char filename[100];
	SaveDataType saveData;
	CDate noDate;
	int8 second = 0;
	int8 minute = 0;
	int8 hour = 0;
	int8 day = 1;
	int8 month = 1;

	noDate.PopulateDateFields(second, minute, hour, day, month, 2000);
	TheMemoryCard.PopulateCardFlags(TheMemoryCard.CurrentCard, false, false, true, true);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS)
		return TheMemoryCard.nError;
	ClearLoadBuffer();
	TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dates[slotID].Clear();
	strcpy(filename, UnicodeToAsciiForSaveLoad(SlotFileName[slotID]));
	strncpy(path, TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dir, sizeof(path) - 1);
	strncat(path, "/", sizeof(path) - 1);
	strcat(path, filename);
	int32 file = TheMemoryCard.OpenMemCardFile(TheMemoryCard.CurrentCard, path, SCE_RDONLY);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS) {
		TheMemoryCard.CloseMemCardFile(file);
		return TheMemoryCard.nError;
	}
	CStreaming::MakeSpaceFor(sizeof(saveData) + 8);
	GetBufferAddress((uint8 *)cSmallHeap::msInstance.Allocate(sizeof(saveData) + 8), sizeof(saveData) + 8);
	TheMemoryCard.ReadFromMemCard(file, GetBuffer(), sizeof(saveData) + 8);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS) {
		TheMemoryCard.CloseMemCardFile(file);
		ClearLoadBuffer();
		return TheMemoryCard.nError;
	}
	checkDataBlock("SIMP");
	if (!readDataBlock(&saveData, sizeof(saveData))) {
		TheMemoryCard.CloseMemCardFile(file);
		ClearLoadBuffer();
		debug("Game save is of the wrong size\n");
		return TheMemoryCard.nError;
	}
	if (!saveData.m_date.IsZero() && saveData.m_date.IsValid())
		TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dates[slotID] = saveData.m_date;
	else
		TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dates[slotID] = noDate;
	ClearLoadBuffer();
	TheMemoryCard.CloseMemCardFile(file);
	return CMemoryCard::NO_ERR_SUCCESS;
}

// Adds up the bytes of the file and compares the sum with the word at its end. filename becomes the path with the
// folder
bool
CheckDataNotCorrupt(int32 slotID, char *filename)
{
	char path[100];
	uint8 unused[16];
	int32 part = 0;
	uint32 bytes = 0;
	uint32 size = SAVE_BUFFER_SIZE;
	int32 level = 0; // of the saved game, only used in Vice City
	uint32 sum;

	CheckSum = 0;
	CStreaming::MakeSpaceFor(SAVE_BUFFER_SIZE);
	uint8 *buffer = (uint8 *)cSmallHeap::msInstance.Allocate(SAVE_BUFFER_SIZE);
	strncpy(path, TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dir, sizeof(path) - 1);
	strncat(path, "/", sizeof(path) - 1);
	strcat(path, filename);
	TheMemoryCard.ChangeDirectory(TheMemoryCard.CurrentCard, TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dir);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS) {
		if (buffer)
			cSmallHeap::msInstance.Free(buffer);
		return false;
	}
	int32 file = TheMemoryCard.OpenMemCardFile(TheMemoryCard.CurrentCard, path, SCE_RDONLY);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS) {
		if (buffer)
			cSmallHeap::msInstance.Free(buffer);
		return false;
	}
	strcpy(filename, path);
	do {
		if (!ReadFromMemCard(file, buffer, Align4Bytes(SAVE_BUFFER_SIZE - 4))) {
			cSmallHeap::msInstance.Free(buffer);
			TheMemoryCard.CloseMemCardFile(file);
			return false;
		}
		uint8 *p = buffer;
		while (p - buffer < Align4Bytes(SAVE_BUFFER_SIZE - 4)) {
			CheckSum += *p++;
			bytes++;
		}
		if (part == 0)
			memcpy(&level, buffer + 0x34, sizeof(level));
		part++;
	} while (size - bytes > 4 && part < 8);
	cSmallHeap::msInstance.Free(buffer);
	if (!ReadFromMemCard(file, &sum, sizeof(sum))) {
		TheMemoryCard.CloseMemCardFile(file);
		return false;
	}
	if (!TheMemoryCard.CloseMemCardFile(file))
		return false;
	if (CheckSum == sum) {
		LevelToLoad = level;
		return true;
	}
	return false;
}

// Takes the level and the position of the camera from the start of the file
bool
RestoreForStartLoad()
{
	uint8 buffer[999];

	int32 file = TheMemoryCard.OpenMemCardFile(TheMemoryCard.CurrentCard, LoadFileName, SCE_RDONLY);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS)
		return false;
	TheMemoryCard.ReadFromMemCard(file, buffer, sizeof(buffer));
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS)
		return false;
	//! @bug the place in the file of Vice City; here these are m_fTimeStep2 and what follows
	uint8 *buf = buffer + 0x38;
	memcpy(&CGame::currLevel, buf, sizeof(CGame::currLevel));
	buf += 4;
	memcpy(&((CVector *)&TheCamera.px)->x, buf, sizeof(float));
	buf += 4;
	memcpy(&((CVector *)&TheCamera.px)->y, buf, sizeof(float));
	buf += 4;
	memcpy(&((CVector *)&TheCamera.px)->z, buf, sizeof(float));
	TheMemoryCard.CloseMemCardFile(file);
	return TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS;
}

int32
Align4Bytes(int32 size)
{
	return (size + 3) & ~3;
}

int32
LookForRecentSave()
{
	if (TheMemoryCard.CheckCardFormatted(CARD_ONE) == CMemoryCard::NO_ERR_SUCCESS) {
		if (TheMemoryCard.ChangeDirectory(CARD_ONE, TheMemoryCard.Cards[CARD_ONE].dir)) {
			if (TheMemoryCard.FindMostRecentFileName(CARD_ONE, MostRecentFile) == true) {
				if (CheckDataNotCorrupt(0, MostRecentFile) == true) {
					b_FoundRecentSavedGameWantToLoad = true;
					strcpy(LoadFileName, MostRecentFile);
					CGame::currLevel = (eLevelName)TheMemoryCard.GetLevelToLoad();
				}
			}
		}
	}
	return 0;
}

extern CVector gUnk70EE40; // names ours
extern bool gbUnk489EFC;
extern int32 gUnk489F00;
// notes a position and two values that nothing reads
void
unk_3AE8F8(CVector pos, bool flag, int32 value)
{
	gUnk70EE40 = pos;
	gbUnk489EFC = flag;
	gUnk489F00 = value;
}

CVector gUnk70EE40; // 0x70EE40
//! GUESS: an object of which only the constructor is left
struct sUnk70EE50 {
	int32 unk_0[7];
	sUnk70EE50() { memset(this, 0, sizeof(*this)); }
} gUnk70EE50;
