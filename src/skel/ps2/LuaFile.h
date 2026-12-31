// The file functions of the Lua library (names ours)
#pragma once
#include "types.h"
int32 LuaFileOpen(const char *name, const char *mode, bool); // 0x32C890
int32 LuaFileClose(int32 id); // 0x32CA40
uint32 LuaFileRead(void *data, uint32 size, uint32 count, int32 id); // 0x32CA98
int32 LuaFileSeek(int32 id, int32 offset, int32 whence); // 0x32CC08
bool LuaFileAtEnd(int32 id); // 0x32CCD8
int32 LuaFileError(int32 id); // 0x32CD08
