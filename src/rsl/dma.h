// The DMA channels (DmaController.cpp, DmaChannel.cpp)
#pragma once
#include "types.h"
void DmaStartChain(void *chain, uint32 mode); // 18a140, name ours
void DmaInit();
void DmaSetup(int32 channel, int32 fromMemory, int32 transferTag, int32 interrupt, int32 unk, int32 skip, int32 size);
void DmaSendChainDouble(void *start, void *tag);
void DmaSend(int32 channel, void *tag);
void DmaFlush(); // 0x212610
void DmaSendChainFirst(void *chain, void *tag); // 0x2126E8
void DmaWaitVu0(); // 0x18A100
