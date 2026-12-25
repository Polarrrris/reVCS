// Zones. In LCS the zone data sits in one object loaded from the level resource (gpTheZones), so CTheZones has members, not statics.
#pragma once
#include "game.h"
enum eZoneType { ZONE_DEFAULT, ZONE_NAVIG, ZONE_INFO, ZONE_MAPZONE };
enum { NUM_CAR_CLASSES = 13, NUM_GANGS = 9 };	// 13: cars and boats in one row now
enum { LEVEL_BEACH = 1, LEVEL_MAINLAND = 2, LEVEL_UNDERGROUND = 3 };	// eLevelName of VCS, names ours; everything below z = -100 has level 3

class CZone { public:	// size 0x38, ok
	union {
		char name[8];	// 0x00
		uint64 nameKey;	// names are compared as one 64-bit value
	};
	float minx, miny, minz;	// 0x08
	float maxx, maxy, maxz;	// 0x14
	eZoneType type;		// 0x20
	eLevelName level;	// 0x24
	uint16 zoneinfoDay;	// 0x28
	uint16 zoneinfoNight;	// 0x2A
	CZone *child;		// 0x2C
	CZone *parent;		// 0x30
	CZone *next;		// 0x34
	uint16 *GetTranslatedName();
};

class CZoneInfo { public:	// size 0x48, ok
	uint16 carDensity;			// 0x00
	uint16 carThreshold[NUM_CAR_CLASSES];	// 0x02, cars and boats
	uint16 gangThreshold[NUM_GANGS];	// 0x1C
	uint16 copThreshold;			// 0x2E
	uint16 pedDensity;			// 0x30
	uint16 gangPedThreshold[NUM_GANGS];	// 0x32
	uint16 copPedThreshold;			// 0x44
	uint16 pedGroup;			// 0x46
};

class CTheZones { public:
	enum { NUMAUDIOZONES = 36 };
	eLevelName m_CurrLevel;			// 0x00 ok
	uint16 FindIndex;			// 0x04 ok
	int32 m_lastMapZone;			// 0x08 ok, new, name ours: number of the map zone found last by GetLevelFromPosition
	CZone *NavigationZoneArray;		// 0x0C ok
	CZone *InfoZoneArray;			// 0x10 ok
	CZoneInfo *ZoneInfoArray;		// 0x14 ok
	uint16 TotalNumberOfNavigationZones;	// 0x18 ok
	uint16 TotalNumberOfInfoZones;		// 0x1A ok
	uint16 TotalNumberOfZoneInfos;		// 0x1C (by position)
	CZone *MapZoneArray;			// 0x20 ok
	uint16 AudioZoneArray[NUMAUDIOZONES];	// 0x24 ok
	uint16 TotalNumberOfMapZones;		// 0x6C ok
	uint16 NumberOfAudioZones;		// 0x6E ok

	void Update();
	bool PointLiesWithinZone(const CVector *v, CZone *zone);
	int16 FindZoneByLabelAndReturnIndex(char *name, eZoneType type);
	int16 FindNextZoneByLabelAndReturnIndex(char *name, eZoneType type);
	eLevelName GetLevelFromPosition(const CVector *v);
	eLevelName GetCollisionLevelFromPosition(const CVector *v);	// 0x3679D8, new, name ours
	CZone *FindNavigationZoneForPosition(const CVector *v);	// 0x367AC8, new, name ours
	CZone *FindInformationZoneForPosition(const CVector *v);
	CZone *FindSmallestNavigationZoneForPosition(const CVector *v, bool findDefault, bool findNavig);
	CZoneInfo *GetZoneInfo(const CVector *v, uint8 day);
	CZoneInfo *GetZoneInfo(char *name, uint8 day);	// 0x367E00, new
	void SetZoneCarInfo(int zoneid, uint8 day, int16 carDensity, int16 copCarDensity, const int16 *gangCarDensities);
	void SetZoneCivilianCarInfo(int zoneid, uint8 day, const int16 *densities);
	void SetZonePedInfo(int zoneid, uint8 day, int16 pedDensity, int16 gang0Density, int16 gang1Density, int16 gang2Density,
		int16 gang3Density, int16 gang4Density, int16 gang5Density, int16 gang6Density, int16 gang7Density, int16 gang8Density, int16 copDensity);
	void SetCarDensity(uint16 zoneid, uint8 day, uint16 cardensity);
	void SetPedDensity(uint16 zoneid, uint8 day, uint16 peddensity);
	void SetPedGroup(uint16 zoneid, uint8 day, uint16 pedgroup);
	CZone *GetInfoZone(uint16 i);
	CZone *GetNavigationZone(uint16 i);
	CZone *GetMapZone(uint16 i);
	void GetZoneInfoForTimeOfDay(const CVector *pos, CZoneInfo *info);
	int16 FindAudioZone(CVector *pos);
};
extern CTheZones *gpTheZones;
