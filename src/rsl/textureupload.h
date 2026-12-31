// Lists that send a picture to the memory of the graphics chip (UploadTexture.cpp, TextureUpload.cpp). Names ours
#pragma once
#include "display.h"
#define DIRECT6 0x51000006 // VIF: 6 quadwords for the GS
#define DIRECT 0x51000000
#define FLUSHE 0x10000000
#define DMA_CNT 0x10000000
#define DMA_REF 0x30000000

struct sDmaTag {
	uint64 tag;
	uint32 vif0, vif1;
	void SetCount(uint32 count, uint32 v0, uint32 v1)
	{
		tag = count | DMA_CNT;
		vif0 = v0;
		vif1 = v1;
	}
	void Set(uint32 count, const void *addr, uint32 v0, uint32 v1)
	{
		tag = (count | DMA_REF) | (uint64)(uint32)addr << 32;
		vif0 = v0;
		vif1 = v1;
	}
};

inline uint64
PackImageTag(uint32 num)
{
	return (uint64)num | (uint64)2 << 58;
}
inline uint64
PackTransferBuffer(uint32 format, uint32 width, uint32 address)
{
	return (uint64)format << 56 | (uint64)width << 48 | (uint64)address << 32 | (uint64)format << 24;
}
inline uint64
PackTransferSize(uint32 width, uint32 height)
{
	return (uint64)height << 32 | (uint64)width;
}
void UploadTexture(
	uint8 *list, uint32 format, uint32 logWidth, uint32 logHeight, uint32 size, const void *data, uint32 address);
void UploadTextureQueued(
	uint8 *list, uint32 format, uint32 logWidth, uint32 logHeight, uint32 size, const void *data, uint32 address);
void InitTextureQueue(uint32 size); // 0x321C28
