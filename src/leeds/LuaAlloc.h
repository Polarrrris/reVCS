// The memory functions of the Lua library
#pragma once
#include "types.h"
void *LuaReallocate(void *p, uint32 oldSize, uint32 size); // 0x1789B0
void LuaFree(void *p, uint32 size); // 0x1789F8
