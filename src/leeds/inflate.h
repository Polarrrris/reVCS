// Unpacking of zlib data
#pragma once
#include "types.h"
struct z_stream {
	uint8 *next_in;
	uint32 avail_in;
	unsigned long total_in;
	uint8 *next_out;
	uint32 avail_out;
	unsigned long total_out;
	char *msg;
	void *state;
	void *zalloc, *zfree, *opaque; // 0x28
	int32 data_type;
	unsigned long adler, reserved; // long has 8 bytes: size 0x48
};
extern "C" int32 inflateInit_(z_stream *strm, const char *version, int32 stream_size);
extern "C" int32 inflate(z_stream *strm, int32 flush);
extern "C" int32 inflateEnd(z_stream *strm);
// 0x21FA38 (Main.cpp); size, if not nil: length of the unpacked data
int32 Inflate(void *dst, void *src, uint32 dstSize, uint32 *size);
