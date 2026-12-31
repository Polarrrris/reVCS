// Effects over the whole picture and the two functions that draw rectangles for them. All names ours.
// Rectangles are drawn in strips 32 pixels wide: that is the size of the pages of the texture memory, the GS is faster
// then
#include "display.h"
#include "stages.h"
#include "rgba.h"
#include "camera.h"
#include "coronas.h"
#include "lights.h"
#include "render.h"
#include "picture.h"

extern "C" float atan2f(float, float);
void SoftenPicture(CRGBA colour);

static int32 gSoftenPicture = 1; // 3D7498
static int32 gSoftenStretch = 16; // 3D749C, these in 1/16 pixels
static int32 gSoftenBottom = 32; // 3D74A0
static int32 gSoftenU = 15; // 3D74A4
static int32 gSoftenV = 15; // 3D74A8

void
SoftenPicture() // 0x2BA240
{
	if (gSoftenPicture)
		SoftenPicture(CRGBA(255, 255, 255, 255));
}

// Draws the picture over itself, moved by nearly a pixel and stretched by one or two: with the filter that softens it
void
SoftenPicture(CRGBA colour) // 0x2BA280
{
	uint32 logWidth = 0, logHeight = 0;
	uint32 r = colour.r >> 1, g = colour.g >> 1, b = colour.b >> 1;
	int32 source = GetDrawnPictureAddress();
	GetDrawnPictureAddress();
	int32 width = GetScreenWidth();
	int32 height = GetScreenHeight();
	uint32 format = GetPictureFormat();
	int32 depth = GetScreenX();
	uint32 depthFormat = GetDepthFormat();
	SetZBuffer(0, depth << 11, depthFormat, 1);
	while ((1 << logWidth) < width)
		logWidth++;
	while ((1 << logHeight) < height)
		logHeight++;
	SetTextureInMemory(0, format, width >> 6, logWidth, logHeight, false, source << 11);
	gGSDevice.SetRegion(1, 1, 0, width - 1, 0, height - 1);
	SetGSRegister(GS_TEST_1, 0x50003);
	SetGSRegister(GS_PRIM, 0x11C); // strip, IIP, TME, FST
	SetMinFilter(0, 0);
	SetMagFilter(0, 0);
	FlushState();

	uint32 numStrips = width >> 5;
	uint32 num = (numStrips + 1) * 6;
	sGsList *list = (sGsList *)gDisplayList.Alloc(num * 16 + 0x20);
	//! MAYBE: calculated before the list is written, needed for the match
	uint32 direct = (num + 1) | 0x51000000;
	list->dma = (num + 1) | 0x10000000;
	list->vif0 = 0;
	list->vif1 = direct;
	list->gif = PackGifTag(num, 1);
	list->regs = 0xE;
	int32 left = 0x800 - (width >> 1);
	int32 top = 0x800 - (height >> 1);
	sGsRegister *p = list->data;
	float step = 512.0f;
	step += (float)gSoftenStretch / (float)numStrips;
	uint32 v1 = gSoftenV;
	uint32 v2 = gSoftenV + (height << 4) + gSoftenBottom;
	uint32 y1 = top << 4;
	uint32 y2 = (top + height) << 4;
	uint32 x = left << 4;
	uint64 rgba = PackColour(r, g, b);
	float u = gSoftenU;
	for (uint32 i = 0; i <= numStrips; i++) {
		uint32 iu = (int32)u;
		p[0].reg = GS_UV;
		p[0].value = PackXY(iu, v1);
		p[1].reg = GS_RGBAQ;
		p[1].value = rgba;
		p[2].reg = GS_XYZ2;
		p[2].value = PackXY(x, y1);
		p[3].reg = GS_UV;
		p[3].value = PackXY(iu, v2);
		p[4].reg = GS_RGBAQ;
		p[4].value = rgba;
		p[5].reg = GS_XYZ2;
		p[5].value = PackXY(x, y2);
		x += 32 << 4;
		u += step;
		p += 6;
	}
	FlushState();
	WaitForVU1();
	SetZBuffer(0, depth << 11, depthFormat, 0);
	SetGSRegister(GS_TEST_1, 0x50003);
	SetGSRegister(GS_PRIM, 0x15C);
	SetMinFilter(0, 5);
	SetMagFilter(0, 1);
	gGSDevice.SetWrap(0, 0);
	FlushState();
	WaitForVU1();
}

// the bright parts of the picture are blurred and added to it. The work pictures are 256 x
// 256
extern int32 gVideoMemoryStart2;
int32 gBloomFormat = 0; // 0x488780

// The picture `source` becomes the texture and `dest` the target, which is cleared; what is drawn then is added
// 0x32D258
static void
SetBlurPictures(uint32 source, uint32 dest, uint32 width, uint32 height, uint32 logWidth, uint32 logHeight,
	int32 format, int32 unused)
{
	SetFrameBuffer(0, dest, width, height, format, 0);
	uint32 x = 0x800 - (width >> 1);
	uint32 y = 0x800 - (height >> 1);
	SetGSRegister(GS_XYOFFSET_1, (uint64)(y << 4) << 32 | (uint64)(x << 4));
	SetGSRegister(GS_SCISSOR_1, (uint64)height << 48 | (uint64)width << 16);
	SetGSRegister(GS_ALPHA_1, PackAlpha(0, 2, 2, 2, 0x80)); // only the new colour
	FlushState();
	ClearRectangle(width, height, 0x80, 0, 0, 0, x, y);
	FlushState();
	SetGSRegister(GS_TEST_1, 0x30003);
	SetGSRegister(GS_PRIM, 0x5C);
	SetGSRegister(GS_ALPHA_1, PackAlpha(0, 2, 2, 1, 0x80)); // picture + colour
	SetTextureInMemory(0, format, width >> 6, logWidth, logHeight, false, source);
	gGSDevice.SetWrap(1, 1);
	SetMinFilter(0, 0);
	SetMagFilter(0, 0);
	FlushState();
}

inline uint64
PackST(const float *s, const float *t)
{
	return (uint64) * (uint32 *)t << 32 | (uint64) * (uint32 *)s;
}
inline uint64
PackRGBAQ(uint32 r, uint32 g, uint32 b, uint32 a, const float *q)
{
	return (uint64) * (uint32 *)q << 32 | (uint64)a << 24 | (uint64)b << 16 | (uint64)g << 8 | (uint64)r;
}

// Draws the texture once over the target, moved by (u, v) sixteenths of a pixel
static void
DrawBlurPass(uint32 width, uint32 height, int32 u, int32 v, int32 brightness) // 0x32D480
{
	uint32 numStrips = width >> 5;
	uint32 num = (numStrips + 1) * 6;
	sGsList *list = (sGsList *)gDisplayList.Alloc(num * 16 + 0x20);
	list->dma = (num + 1) | 0x10000000;
	list->vif0 = 0;
	list->vif1 = (num + 1) | 0x51000000;
	uint32 x = (0x800 - (width >> 1)) << 4;
	list->gif = PackGifTag(num, 1);
	list->regs = 0xE;
	uint32 top = 0x800 - (height >> 1);
	uint32 y1 = top << 4;
	uint32 y2 = (top + height) << 4;
	float uu = u + 8;
	uint8 c = brightness;
	float step = 512.0f;
	int32 v1 = v + 8;
	int32 v2 = v1 + (height << 4);
	sGsRegister *p = list->data;
	for (uint32 i = 0; i <= numStrips; i++) {
		float st[4]; // S, T above, Q, T below
		st[0] = uu / (width * 16.0f);
		st[1] = v1 / (height * 16.0f);
		st[3] = v2 / (height * 16.0f);
		st[2] = 1.0f;
		p[0].reg = GS_ST;
		p[0].value = PackST(&st[0], &st[1]);
		p[1].reg = GS_RGBAQ;
		p[1].value = PackRGBAQ(c, c, c, 0x80, &st[2]);
		p[2].reg = GS_XYZ2;
		p[2].value = PackXY(x, y1);
		p[3].reg = GS_ST;
		p[3].value = PackST(&st[0], &st[3]);
		p[4].reg = GS_RGBAQ;
		p[4].value = PackRGBAQ(c, c, c, 0x80, &st[2]);
		p[5].reg = GS_XYZ2;
		p[5].value = PackXY(x, y2);
		x += 32 << 4;
		uu += step;
		p += 6;
	}
	FlushState();
}

// What was drawn just now can be used as texture only after this
static void
FlushTextureMemory() // 0x32D7C8
{
	gDisplayList.AddTag(0x10000002, (uint64)0x51000002 << 32);
	struct sPacket {
		uint64 gif, regs;
		sGsRegister data;
	} *packet = (sPacket *)gDisplayList.AllocQuads(2);
	packet->gif = PackGifTag(1, 1);
	packet->regs = 0xE;
	packet->data.reg = GS_TEXFLUSH;
	packet->data.value = 0x42; // any value
	FlushState();
}

// 0x32D880: a small copy of the picture, less the colour `limit`, is blurred and added with `intensity`
void
unk_32D880(int32 intensity, int32 limit)
{
	uint32 numStrips, num;
	float step;
	float u;
	sGsList *list;
	uint32 top;
	uint32 left;
	uint32 y1;
	uint32 y2;
	uint32 i;
	uint32 logWidth = 0, logHeight = 0;
	int32 width, height;
	uint32 format, depth, depthFormat;
	uint32 picture = GetDrawnPictureAddress() << 11;
	GetDrawnPictureAddress();
	width = GetScreenWidth();
	height = GetScreenHeight();
	format = GetPictureFormat();
	depth = GetScreenX() << 11;
	depthFormat = GetDepthFormat();
	intensity *= 4;
	limit /= 4;
	if (intensity < 0)
		intensity = 0;
	if (intensity > 255)
		intensity = 255;
	if (limit < 0)
		limit = 0;
	if (limit > 128)
		limit = 128;
	while ((1 << logWidth) < width)
		logWidth++;
	while ((1 << logHeight) < height)
		logHeight++;

	uint32 blurWidth = 256, blurHeight = 256;
	uint32 first = gVideoMemoryStart2;
	SetFrameBuffer(0, first, blurWidth, blurHeight, gBloomFormat, 0);
	SetZBuffer(0, depth, depthFormat, 1);
	SetGSRegister(GS_XYOFFSET_1,
		(uint64)(uint32)((0x800 - (blurHeight >> 1)) << 4) << 32 | (uint64)(uint32)((0x800 - (blurWidth >> 1)) << 4));
	SetGSRegister(GS_SCISSOR_1, (uint64)(uint32)blurHeight << 48 | (uint64)(uint32)blurWidth << 16);
	SetTextureInMemory(0, format, width >> 6, logWidth, logHeight, false, picture);
	gGSDevice.SetWrap(1, 1);
	SetGSRegister(GS_TEST_1, 0x30003);
	SetGSRegister(GS_PRIM, 0x11C);
	SetMinFilter(0, 1);
	SetMagFilter(0, 1);
	FlushState();
	{
		numStrips = blurWidth >> 5;
		num = (numStrips + 1) * 6;
		list = (sGsList *)gDisplayList.Alloc(num * 16 + 0x20);
		uint32 direct = (num + 1) | 0x51000000;
		list->dma = (uint32)((num + 1) | 0x10000000);
		list->vif0 = 0;
		list->vif1 = direct;
		list->gif = PackGifTag(num, 1);
		list->regs = 0xE;
		left = 0x800 - (blurWidth >> 1);
		top = 0x800 - (blurHeight >> 1);
		sGsRegister *p = list->data;
		step = (float)width * 512.0f / (float)blurWidth;
		y1 = top << 4;
		y2 = (top + blurHeight) << 4;
		uint32 v1 = 8;
		uint32 v2 = (height << 4) + 8;
		uint32 x = left << 4;
		u = 8.0f;
		for (i = 0; i <= numStrips; i++) {
			uint32 iu = (int32)u;
			p[0].reg = GS_UV;
			p[0].value = PackXY(iu, v1);
			p[1].reg = GS_RGBAQ;
			p[1].value = 0x80808080;
			p[2].reg = GS_XYZ2;
			p[2].value = PackXY(x, y1);
			p[3].reg = GS_UV;
			p[3].value = PackXY(iu, v2);
			p[4].reg = GS_RGBAQ;
			p[4].value = 0x80808080;
			p[5].reg = GS_XYZ2;
			p[5].value = PackXY(x, y2);
			x += 32 << 4;
			u += step;
			p += 6;
		}
		FlushState();
	}
	WaitForVU1();

	SetFrameBuffer(0, first, blurWidth, blurHeight, gBloomFormat, 0);
	uint32 second = first + blurWidth * blurHeight;
	uint32 x = 0x800 - (blurWidth >> 1);
	uint32 y = 0x800 - (blurHeight >> 1);
	SetGSRegister(GS_XYOFFSET_1, (uint64)(y << 4) << 32 | (uint64)(x << 4));
	SetZBuffer(0, depth, depthFormat, 1);
	SetGSRegister(GS_TEST_1, 0x30003);
	SetGSRegister(GS_ALPHA_1, PackAlpha(2, 0, 2, 1, limit)); // picture - white * limit
	FlushState();
	ClearRectangle(blurWidth, blurHeight, 0x80, 255, 255, 255, x, y);
	FlushState();
	FlushTextureMemory();
	for (i = 0; i < 2; i++) {
		SetBlurPictures(first, second, blurWidth, blurHeight, 8, 8, gBloomFormat, 0x13);
		DrawBlurPass(blurWidth, blurHeight, -16, 0, 0x13);
		DrawBlurPass(blurWidth, blurHeight, 16, 0, 0x13);
		DrawBlurPass(blurWidth, blurHeight, 0, -16, 0x13);
		DrawBlurPass(blurWidth, blurHeight, 0, 16, 0x13);
		FlushTextureMemory();
		SetBlurPictures(second, first, blurWidth, blurHeight, 8, 8, gBloomFormat, 0x13);
		DrawBlurPass(blurWidth, blurHeight, -16, -16, 0x13);
		DrawBlurPass(blurWidth, blurHeight, 16, -16, 0x13);
		DrawBlurPass(blurWidth, blurHeight, -16, 16, 0x13);
		DrawBlurPass(blurWidth, blurHeight, 16, 16, 0x13);
		FlushTextureMemory();
	}

	SetFrameBuffer(0, picture, width, height, format, 0);
	SetZBuffer(0, depth, depthFormat, 1);
	uint32 screenX = 0x800 - (width >> 1);
	uint32 screenY = 0x800 - (height >> 1);
	SetGSRegister(GS_XYOFFSET_1, (uint64)(screenY << 4) << 32 | (uint64)(screenX << 4));
	SetGSRegister(GS_SCISSOR_1, (uint64)(uint32)height << 48 | (uint64)(uint32)width << 16);
	SetTextureInMemory(0, gBloomFormat, blurWidth >> 6, 8, 8, false, first);
	SetGSRegister(GS_PRIM, 0x15C);
	SetGSRegister(GS_ALPHA_1, PackAlpha(0, 2, 2, 1, intensity)); // picture + blurred copy * intensity
	SetMinFilter(0, 1);
	SetMagFilter(0, 1);
	FlushState();
	{
		numStrips = width >> 5;
		num = (numStrips + 1) * 6;
		list = (sGsList *)gDisplayList.Alloc(num * 16 + 0x20);
		uint32 direct = (num + 1) | 0x51000000;
		list->dma = (uint32)((num + 1) | 0x10000000);
		list->vif0 = 0;
		list->vif1 = direct;
		list->gif = PackGifTag(num, 1);
		list->regs = 0xE;
		left = 0x800 - (width >> 1);
		top = 0x800 - (height >> 1);
		sGsRegister *p = list->data;
		step = (float)blurWidth * 512.0f / (float)width;
		y1 = top << 4;
		y2 = (top + height) << 4;
		uint32 v1 = 8;
		uint32 v2 = (blurHeight << 4) + 8;
		uint32 x = left << 4;
		u = 8.0f;
		for (i = 0; i <= numStrips; i++) {
			uint32 iu = (int32)u;
			p[0].reg = GS_UV;
			p[0].value = PackXY(iu, v1);
			p[1].reg = GS_RGBAQ;
			p[1].value = 0x80808080;
			p[2].reg = GS_XYZ2;
			p[2].value = PackXY(x, y1);
			p[3].reg = GS_UV;
			p[3].value = PackXY(iu, v2);
			p[4].reg = GS_RGBAQ;
			p[4].value = 0x80808080;
			p[5].reg = GS_XYZ2;
			p[5].value = PackXY(x, y2);
			x += 32 << 4;
			u += step;
			p += 6;
		}
		FlushState();
	}
	WaitForVU1();
	SetZBuffer(0, depth, depthFormat, 0);
	SetGSRegister(GS_TEST_1, 0x50003);
	SetGSRegister(GS_PRIM, 0x15C);
	SetMinFilter(0, 5);
	SetMagFilter(0, 1);
	gGSDevice.SetWrap(0, 0);
	FlushState();
	WaitForVU1();
}
