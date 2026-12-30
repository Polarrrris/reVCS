// Texts of the game (Text.cpp)
#pragma once
#include "types.h"

char *UnicodeToAscii(uint16 *src);
char *UnicodeToAnsi(uint16 *src);
char *UnicodeToAsciiForSaveLoad(uint16 *src);

struct CKeyEntry {
	uint16 *value;
	char key[8];
};

class CKeyArray {
public:
	CKeyEntry *entries;
	uint32 numEntries;

	CKeyArray() : entries(nil), numEntries(0) {}
	void Load(uint32 length, uint32 file, uint32 *offset);
	void Unload();
	void Update(uint16 *chars);
	CKeyEntry *BinarySearch(const char *key, CKeyEntry *entries, int16 low, int16 high);
	uint16 *Search(const char *key, uint8 *result);
};

class CData {
public:
	uint16 *chars;
	uint32 numChars;

	CData() : chars(nil), numChars(0) {}
	void Load(uint32 length, size_t file, uint32 *offset);
	void Unload();
};

class CMissionTextOffsets {
public:
	struct Entry {
		char szMissionName[8];
		uint32 offset;
	};
	enum { MAX_MISSION_TEXTS = 200 };

	Entry data[MAX_MISSION_TEXTS];
	uint16 size; // 0x960

	CMissionTextOffsets() : size(0) {}
	void Load(uint32 table_size, size_t file, uint32 *bytes_read, int32 unused);
};

struct ChunkHeader {
	char magic[4];
	uint32 size;
};

class CText {
public: // 0x1388
	CKeyArray keyArray;  // 0x00
	CData data;   // 0x08
	CKeyArray mission_keyArray; // 0x10
	CData mission_data;  // 0x18
	char encoding;   // 0x20
	uint8 bHasMissionTextOffsets; // 0x21
	uint8 bIsMissionTextLoaded; // 0x22
	char szMissionTableName[8]; // 0x23
	CMissionTextOffsets MissionTextOffsets; // 0x2C
	uint8 bIsLoaded;   // 0x990
	uint8 bDiscMessagesLoaded; // 0x991, name ours like the next ones
	// Copies of the messages for a disc error: they can be shown while the texts are being read again
	uint16 msgDiscError[255]; // 0x992
	uint16 msgLoading[255];  // 0xB90
	uint16 msgWrongDisc[255]; // 0xD8E
	uint16 msgOpenCover[255]; // 0xF8C
	uint16 msgNoDisc[255];  // 0x118A

	static CText *msInstance;
	CText();
	static CText *GetInstance()
	{
		if (msInstance == nil)
			msInstance = new CText;
		return msInstance;
	}
	void Load();
	int32 GetNumMissionTexts() { return mission_keyArray.numEntries; } // name ours, inline in CCredits::Render
	void Unload();
	uint16 *GetDiscErrorMessage();
	uint16 *GetLoadingMessage();
	uint16 *GetWrongDiscMessage();
	uint16 *GetOpenCoverMessage();
	uint16 *GetNoDiscMessage();
	uint8 AreDiscMessagesLoaded();
	uint16 *Get(const char *key);
	uint8 Exists(const char *key);
	uint16 GetUpperCase(uint16 c);
	void GetNameOfLoadedMissionText(char *outName);
	void ReadChunkHeader(ChunkHeader *buf, uint32 file, uint32 *bytes_read);
	void LoadMissionText(char *MissionTableName);
};
#define TheText (*CText::GetInstance())
