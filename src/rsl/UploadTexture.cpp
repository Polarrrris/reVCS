#include "textureupload.h"

// Writes the registers and the reference to the data into a list of 128 bytes
void
UploadTexture(
	uint8 *list, uint32 format, uint32 logWidth, uint32 logHeight, uint32 size, const void *data, uint32 address)
{
	//! MAYBE: that these values are calculated this early is needed for the match
	uint32 logBufferWidth = logWidth - 6;
	if (logWidth <= 5)
		logBufferWidth = 0;
	uint32 width = 1 << logWidth;
	uint32 bufferWidth = 1 << logBufferWidth;
	uint32 height = 1 << logHeight;
	uint32 numQuads = size >> 4;
	uint64 *p = (uint64 *)list;
	uint32 refTag = numQuads | DMA_REF;
	uint64 buffer = PackTransferBuffer(format, bufferWidth, address >> 6);
	uint64 transferSize = PackTransferSize(width, height);
	p[14] = (uint64)refTag | (uint64)(uint32)data << 32;
	((sDmaTag *)p)->SetCount(6, FLUSHE, DIRECT6);
	p[2] = PackGifTag(4, 0);
	p[3] = 0xE;
	p[5] = 0x50;
	p[4] = buffer;
	p[7] = 0x51;
	p[6] = 0;
	p[9] = 0x52;
	p[8] = transferSize;
	p[11] = 0x53;
	p[10] = 0;
	p[12] = PackImageTag(numQuads);
	p[13] = 0;
	p += 14;
	((uint32 *)p)[2] = 0;
	((uint32 *)p)[3] = numQuads | DIRECT;
}
