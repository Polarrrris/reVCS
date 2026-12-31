// CFileMgr
#pragma once
#include "types.h"
class CFileMgr {
public:
	static void Initialise();
	static void SetDir(const char *dir);
	static uint32 OpenFile(const char *file, const char *mode);
	static size_t Read(uint32 fd, char *buf, size_t len);
	static int32 Seek(uint32 fd, int32 offset, int32 whence);
	static bool ReadLine(uint32 fd, char *buf, int32 len);
	static int32 CloseFile(uint32 fd);
	static int32 LoadFile(const char *file, uint8 *buf, int32 maxlen, const char *mode);
	static char ms_dirName[128]; // 0x72D288
};
void unk_146F10();
int32 unk_179268();
