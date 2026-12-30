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

int32 GetDrawnPictureAddress();
int32 GetShownPictureAddress();
int32 GetScreenX();  // page of the depth buffer
int32 GetScreenWidth();
int32 GetScreenHeight();
int32 GetPictureFormat();
int32 GetDepthFormat();
void WaitForVU1();
extern int32 gVideoMemoryStart;
extern "C" float atan2f(float, float);

struct sGsRegister {
	uint64 value, reg;
};
// DMA tag with the code DIRECT, GIF tag A+D
struct sGsList {
	uint64 dma;
	uint32 vif0, vif1;
	uint64 gif, regs;
	sGsRegister data[1];
};

inline uint64
PackXY(uint32 x, uint32 y)
{
	return (uint64)y << 16 | (uint64)x;
}
inline uint64
PackColour(uint8 r, uint8 g, uint8 b)
{
	return (uint64)r | ((uint64)b << 16 | (uint64)g << 8);
}

enum { GS_PRIM = 0, GS_RGBAQ = 1, GS_ST = 2, GS_UV = 3, GS_XYZ2 = 5, GS_XYOFFSET_1 = 0x18, GS_XYOFFSET_2 = 0x19 };

// ---- 0x1D17D8
static void DrawRectangle(
	const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y, uint64 primitive, CRGBA colour);

// Glow: a small copy of the picture (1 << logSize pixels wide and high) is drawn over the picture three times, each
// time shifted a little, then the copy, coloured with the inverted colour, is added. Called with alpha 64, logSize 9,
// format 0
void
DrawGlow(int32 alpha, int32 logSize, int32 format, CRGBA colour, float shiftX, float shiftY) // 0x1D17D8
{
	uint32 logWidth = 0, logHeight = 0;
	colour.r = 255 - colour.r;
	colour.g = 255 - colour.g;
	colour.b = 255 - colour.b;
	uint32 picture = GetDrawnPictureAddress() << 11;
	uint32 width = GetScreenWidth();
	uint32 height = GetScreenHeight();
	uint32 pictureFormat = GetPictureFormat();
	uint32 depth = GetScreenX() << 11;
	uint32 depthFormat = GetDepthFormat();
	uint32 size = 1 << logSize;
	uint32 pixelSize = format == 2 ? 2 : 4;
	uint32 address = (0x400000 - (pixelSize << (logSize * 2))) >> 2; // at the end of the memory of the GS
	SetFrameBuffer(1, address, size, size, format, 0);
	SetZBuffer(1, depth, depthFormat, 1);

	sDisplayRect source, dest;
	while ((uint32)(1 << logWidth) < width)
		logWidth++;
	while ((uint32)(1 << logHeight) < height)
		logHeight++;
	SetTextureInMemory(1, pictureFormat, width >> 6, logWidth, logHeight, false, picture);
	SetTextureFunction(1, 0);
	SetGSRegister(GS_XYOFFSET_2, 0);
	SetGSRegister(GS_TEST_2, 0x30003);
	SetGSRegister(GS_SCISSOR_2, (uint64)(uint32)(1 << logSize) << 48 | (uint64)(uint32)(1 << logSize) << 16);
	FlushState();
	source.x = 0.0f;
	source.y = 0.0f;
	source.w = width;
	source.h = height;
	dest.x = 0.0f;
	dest.y = 0.0f;
	dest.w = 1 << logSize;
	dest.h = 1 << logSize;
	DrawRectangle(&source, &dest, 0, 0, 0x31C, CRGBA(0xFFFFFFFF));

	SetFrameBuffer(1, picture, width, height, pictureFormat, 0);
	SetTextureInMemory(1, format, 1 << (logSize - 6), logSize, logSize, false, address);
	uint64 scissor = (uint64)height << 48 | (uint64)width << 16;
	SetGSRegister(GS_SCISSOR_2, scissor);
	SetGSRegister(GS_ALPHA_2, PackAlpha(0, 1, 2, 1, (uint32)alpha >> 1)); // picture + (copy - picture) * alpha
	FlushState();
	source.x = shiftX;
	DrawRectangle(&dest, &source, 0, 0, 0x35C, CRGBA(0xFFFFFFFF));
	source.x = shiftX;
	source.y = shiftY;
	DrawRectangle(&dest, &source, 0, 0, 0x35C, CRGBA(0xFFFFFFFF));
	source.y = shiftY;
	source.x = 0.0f;
	DrawRectangle(&dest, &source, 0, 0, 0x35C, CRGBA(0xFFFFFFFF));
	source.x = 0.0f;
	source.y = 0.0f;
	SetGSRegister(GS_ALPHA_2, PackAlpha(0, 2, 2, 1, 0x80)); // picture + copy * 1.0
	FlushState();
	DrawRectangle(&dest, &source, 0, 0, 0x35C, colour);

	SetZBuffer(1, depth, depthFormat, 0);
	SetGSRegister(GS_XYOFFSET_2, (uint64)((0x800 - (height >> 1)) << 4) << 32 | (0x800 - (width >> 1)) << 4);
	SetGSRegister(GS_SCISSOR_2, scissor);
	FlushState();
}

// ---- 0x20CD68
static uint32 *
AllocFromDisplayList(uint32 numQuads)
{
	return (uint32 *)gDisplayList.AllocQuads(numQuads);
} // 0x20CE98
static uint32 *
AllocFromHeap(uint32 numQuads)
{
	return (uint32 *)new uint64[numQuads * 2];
} // 0x20CEB8

// 0x20D130: four bits behind the point; the same function as ToFixed4 below, each of the two original files has its own
static uint32
RectangleToFixed4(float x)
{
	return x * 16.0f;
}

static sGsList *
MakeRectangle(uint32 width, uint32 height, uint32 x, uint32 y, uint32 *(*alloc)(uint32), int32 forCall) // 0x20CED8
{
	uint32 numVertices = ((width >> 5) + 1) * 2;
	sGsList *list = (sGsList *)alloc(numVertices + 4);
	if (forCall) {
		list->dma = numVertices + 3 | 0x60000000; // `ret`
		list->vif0 = 0;
		list->vif1 = numVertices + 3 | 0x50000000; // DIRECT
	} else {
		list->dma = numVertices + 3 | 0x10000000; // `cnt`
		list->vif0 = 0;
		list->vif1 = numVertices + 3 | 0x50000000; // DIRECT
	}
	list->gif = PackGifTag(numVertices + 2, 1);
	list->regs = 0xE;
	list->data[0].value = 0x14C; // strip of triangles, IIP, ABE
	list->data[0].reg = GS_PRIM;
	list->data[1].reg = GS_RGBAQ;
	list->data[1].value = 0x80808080; // the caller puts the colour here
	float left = x;
	float step = 32.0f;
	sGsRegister *p = &list->data[2];
	for (uint32 i = 0; i < numVertices >> 1; i++) {
		p[0].reg = GS_XYZ2;
		p[0].value = PackXY(RectangleToFixed4(left), RectangleToFixed4(y));
		p[1].reg = GS_XYZ2;
		p[1].value = PackXY(RectangleToFixed4(left), RectangleToFixed4(y + height));
		p += 2;
		left += step;
	}
	return list;
}

static void
SetRectangleColour(uint32 r, uint32 g, uint32 b, uint32 a, sGsList *list) // 0x20CE68
{
	list->data[1].value = (uint64)(uint8)a << 24 | (uint64)(uint8)b << 16 | (uint64)(uint8)g << 8 | (uint8)r;
}

// Draws a rectangle in one colour with context 1; x and y in the coordinates of the GS (centre 0x800)
void
ClearRectangle(uint32 width, uint32 height, uint32 a, uint32 b, uint32 g, uint32 r, uint32 x, uint32 y) // 0x20CD68
{
	sGsList *list = MakeRectangle(width, height, x, y, AllocFromDisplayList, 0);
	SetRectangleColour(r, g, b, a, list);
}

// The same as a list on the heap that can be called; only the movie player uses it
sGsList *
CreateRectangleList(uint32 width, uint32 height, uint32 a, uint32 b, uint32 g, uint32 r, uint32 x, uint32 y) // 0x20CDE0
{
	sGsList *list = MakeRectangle(width, height, x, y, AllocFromHeap, 1);
	SetRectangleColour(r, g, b, a, list);
	return list;
}

// ---- 0x263FD8
// name not good: sets the picture as target again. contexts 1, 2 or both; mask: colours that are written
void
ClearDepthBuffer(int32 contexts, uint32 mask, bool noDepth)
{
	int32 picture = GetDrawnPictureAddress();
	uint32 width = GetScreenWidth();
	uint32 height = GetScreenHeight();
	int32 depth = GetScreenX();
	uint32 format = GetPictureFormat();
	uint32 depthFormat = GetDepthFormat();
	if (contexts & 1) {
		SetZBuffer(0, depth << 11, depthFormat, noDepth);
		SetFrameBuffer(0, picture << 11, width, height, format, ~mask);
	}
	if (contexts & 2) {
		SetZBuffer(1, depth << 11, depthFormat, noDepth);
		SetFrameBuffer(1, picture << 11, width, height, format, ~mask);
	}
	FlushState();
}

void
DrawFullScreenAlpha(uint32 colour) // 0x2640E8
{
	uint32 width = GetScreenWidth();
	uint32 height = GetScreenHeight();
	uint32 x = 0x800 - (width >> 1);
	uint32 y = 0x800 - (height >> 1);
	ClearRectangle(width, height, colour >> 24, colour >> 16 & 0xFF, colour >> 8 & 0xFF, colour & 0xFF, x, y);
}

// ---- 0x272348
// Draws the picture that is on the screen over the new one, with half of the alpha of the colour: trails
void
DrawLastPicture(CRGBA colour) // 0x272348
{
	uint32 logWidth = 0, logHeight = 0;
	uint32 r = colour.r >> 1, g = colour.g >> 1, b = colour.b >> 1, a = colour.a >> 1;
	int32 source = GetShownPictureAddress();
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
	SetGSRegister(GS_TEST_1, 0x30003); // all pixels
	SetGSRegister(GS_PRIM, 0x15C); // strip, IIP, TME, ABE, FST
	SetGSRegister(GS_ALPHA_1, PackAlpha(0, 1, 2, 1, a));
	FlushState();

	uint32 numStrips = width >> 5;
	uint32 num = (numStrips + 1) * 6;
	sGsList *list = (sGsList *)gDisplayList.Alloc(num * 16 + 0x20);
	list->dma = (num + 1) | 0x10000000;
	list->vif0 = 0;
	list->vif1 = (num + 1) | 0x51000000; // DIRECTHL
	list->gif = PackGifTag(num, 1);
	list->regs = 0xE;
	int32 left = 0x800 - (width >> 1);
	int32 top = 0x800 - (height >> 1);
	sGsRegister *p = list->data;
	uint32 v1 = 8;
	uint32 y1 = top << 4;
	uint32 y2 = (top + height) << 4;
	uint32 v2 = (height << 4) + 8;
	uint32 x = left << 4;
	uint64 rgba = PackColour(r, g, b);
	uint32 u = 8;
	for (uint32 i = 0; i <= numStrips; i++) {
		p[i * 6 + 0].reg = GS_UV;
		p[i * 6 + 0].value = PackXY(u, v1);
		p[i * 6 + 1].reg = GS_RGBAQ;
		p[i * 6 + 1].value = rgba;
		p[i * 6 + 2].reg = GS_XYZ2;
		p[i * 6 + 2].value = PackXY(x, y1);
		p[i * 6 + 3].reg = GS_UV;
		p[i * 6 + 3].value = PackXY(u, v2);
		p[i * 6 + 4].reg = GS_RGBAQ;
		p[i * 6 + 4].value = rgba;
		p[i * 6 + 5].reg = GS_XYZ2;
		p[i * 6 + 5].value = PackXY(x, y2);
		x += 32 << 4;
		u += 32 << 4;
	}
	SetZBuffer(0, depth << 11, depthFormat, 0);
	SetGSRegister(GS_TEST_1, 0x50003);
	FlushState();
	WaitForVU1();
}

// ---- 0x274910
void
ClearDepth() // 0x274910: sets the depth buffer to 0
{
	uint32 picture = GetDrawnPictureAddress() << 11;
	uint32 width = GetScreenWidth();
	uint32 height = GetScreenHeight();
	uint32 format = GetPictureFormat();
	uint32 depth = GetScreenX() << 11;
	uint32 depthFormat = GetDepthFormat();
	SetFrameBuffer(0, picture, width, height, format, 0xFFFFFFFF);
	SetZBuffer(0, depth, depthFormat, 0);
	SetGSRegister(GS_TEST_1, 0x30002);
	FlushState();
	ClearRectangle(width, height, 0, 0, 0, 0, 0x800 - (width >> 1), 0x800 - (height >> 1));
	SetFrameBuffer(0, picture, width, height, format, 0);
	SetZBuffer(0, depth, depthFormat, 0);
	FlushState();
}

// ---- 0x2BA240
static int32 gSoftenPicture = 1; // 3D7498
static int32 gSoftenStretch = 16; // 3D749C, these in 1/16 pixels
static int32 gSoftenBottom = 32; // 3D74A0
static int32 gSoftenU = 15; // 3D74A4
static int32 gSoftenV = 15; // 3D74A8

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

void
SoftenPicture() // 0x2BA240
{
	if (gSoftenPicture)
		SoftenPicture(CRGBA(255, 255, 255, 255));
}

// ---- 0x32D258. New in VCS: the bright parts of the picture are blurred and added to it. The work pictures are 256 x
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

// ---- 0x2C9288
bool DrawVertices2D(
	uint32 type, uint32 flags, uint32 num, uint16 *indices, cVertex2D *vertices, int32 context, int32 inPixels);

inline void
SetVertexColour(cVertex2D *v, uint32 rgba)
{
	v->r = rgba >> 24;
	v->g = rgba >> 16;
	v->b = rgba >> 8;
	v->a = rgba;
}

// 0x2C9288: does not use the texture coordinates, always the whole texture
static void
DrawTexturedRectangle(int32 left, int32 top, int32 u1, int32 v1, int32 right, int32 bottom, int32 u2, int32 v2)
{
	cVertex2D vertices[4];
	left += 0x800;
	top += 0x800;
	right += 0x800;
	bottom += 0x800;
	int16 x1 = left;
	int16 x2 = right;
	int16 y1 = top;
	int16 y2 = bottom;
	vertices[2].x = vertices[0].x = x1;
	vertices[3].x = vertices[1].x = x2;
	vertices[1].y = vertices[0].y = y1;
	vertices[3].y = vertices[2].y = y2;
	vertices[0].u = 0;
	vertices[0].v = 0;
	vertices[1].u = 0x8000;
	vertices[1].v = 0;
	vertices[2].u = 0;
	vertices[2].v = 0x8000;
	vertices[3].u = 0x8000;
	vertices[3].v = 0x8000;
	for (int32 i = 0; i != 4; i++) {
		cVertex2D *v = &vertices[i];
		SetVertexColour(v, 0xFFFFFFFF);
		v->z = 0;
	}
	DrawVertices2D(4, 0, 4, 0, vertices, 1, 1);
}

// 3D757C, position and size of the two lights, 1.0 is the width of the texture
static float gReflectionLight1X = 0.20000002f;
static float gReflectionLight1Y = 0.0f; // 3D7580
static float gReflectionLight1Size = 0.7f; // 3D7584
static float gReflectionLight2X = 0.9f; // 3D7588
static float gReflectionLight2Y = 0.1f; // 3D758C
static float gReflectionLight2Size = 0.3f; // 3D7590

// Makes the texture that the cars reflect: a small copy of the last picture (128 x 128) and two coronas, which move
// with the direction of the camera
void
MakeEnvironmentTexture() // 0x2C9378
{
	int32 picture = GetDrawnPictureAddress();
	int32 width = GetScreenWidth();
	int32 height = GetScreenHeight();
	uint32 format = GetPictureFormat();
	int32 depth = GetScreenX();
	uint32 depthFormat = GetDepthFormat();
	GetDisplayState()->environment->MakeTexture(
		picture << 11, format, width, height, depth, depthFormat, gVideoMemoryStart, 7, 7, 2);

	float angle = Atan2(-TheCamera.GetForward().x, TheCamera.GetForward().y);
	int32 shift = (angle * (1.0f / TWOPI) + 0.5f) * 128.0f;
	int32 x = gReflectionLight1X * 128.0f;
	int32 y = gReflectionLight1Y * 128.0f;
	int32 size = gReflectionLight1Size * 128.0f;
	int32 shift2 = shift - 128;
	C_Texture *texture = *(C_Texture **)gpCoronaTexture[0];
	gGSDevice.SetTextureStage(texture, 1, 0);
	SetGSRegister(&gDisplayList, GS_ALPHA_2, (uint64)0xFF << 32 | 0x68); // add
	DrawTexturedRectangle(
		shift + x, y, 0, 0, shift + x + size, y + size, 1 << texture->info.logWidth, 1 << texture->info.logHeight);
	DrawTexturedRectangle(
		shift2 + x, y, 0, 0, shift2 + x + size, y + size, 1 << texture->info.logWidth, 1 << texture->info.logHeight);
	x = gReflectionLight2X * 128.0f;
	y = gReflectionLight2Y * 128.0f;
	size = gReflectionLight2Size * 128.0f;
	DrawTexturedRectangle(
		shift + x, y, 0, 0, shift + x + size, y + size, 1 << texture->info.logWidth, 1 << texture->info.logHeight);
	DrawTexturedRectangle(
		shift2 + x, y, 0, 0, shift2 + x + size, y + size, 1 << texture->info.logWidth, 1 << texture->info.logHeight);

	SetFrameBuffer(1, picture << 11, width, height, format, 0);
	SetZBuffer(1, depth << 11, depthFormat, 0);
	SetGSRegister(GS_XYOFFSET_2,
		(uint64)(uint32)((0x800 - (height >> 1)) << 4) << 32 | (uint64)(uint32)((0x800 - (width >> 1)) << 4));
	SetGSRegister(GS_TEST_2, 0x50002);
	gGSDevice.FlushTextures();
}

void
unk_2C9700()
{
	MakeEnvironmentTexture();
} // 0x2C9700, does nothing else

// ---- 0x2E75A8
static uint32 *
AllocFromDisplayList2(uint32 numQuads)
{
	return (uint32 *)gDisplayList.AllocQuads(numQuads);
} // 0x2E7608
static uint32 *
AllocFromHeap2(uint32 numQuads)
{
	return (uint32 *)new uint64[numQuads * 2];
} // 0x2E7628

static uint32
ToFixed4(float x) // 0x2E7E00: four bits behind the point
{
	return x * 16.0f;
}

struct sLinear {
	float scale, offset;
};

static void
GetMapping(const sDisplayRect *from, const sDisplayRect *to, sLinear *map) // 0x2E7F50: only across
{
	map->scale = to->w / from->w;
	map->offset = to->x - from->x * to->w / from->w;
}

// 0x2E7E28: whole part of a number that is not negative, without the conversion to int; below 1 it is 0
static float
TruncatePositive(float x)
{
	uint32 bits = *(uint32 *)&x;
	if (x < 1.0f)
		return 0.0f;
	bits &= ~(0x7FFFFF >> ((bits >> 23) + 1));
	return *(float *)&bits;
}

// The next multiple of 32, or the end
static float
NextStrip(uint32 end, int32 *atEnd, float x) // 0x2E7E78
{
	uint32 n = TruncatePositive(x);
	*atEnd = 0;
	int32 step;
	if ((n & 31) == 0)
		step = 32;
	else
		step = ((n + 31) & ~31) - n;
	uint32 next = n + step;
	if (next >= end) {
		*atEnd = 1;
		return end;
	}
	*atEnd = 0;
	return next;
}

inline uint64
HalfColour(const CRGBA &c)
{
	//! MAYBE: only blue has a variable of its own, needed for the match
	uint64 b = c.b;
	return (uint64)(c.a >> 1) << 24 | (b >> 1) << 16 | (uint64)(c.g >> 1) << 8 | (uint64)(c.r >> 1);
}

// Draws a part of a texture into a rectangle; a new strip begins where the page of the texture or of the picture
// changes 0x2E7648
static sGsList *
MakeTexturedRectangle(const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y, uint64 primitive,
	uint32 *(*alloc)(uint32), int32 forCall, CRGBA colour)
{
	sLinear toDest, toSource;
	GetMapping(source, dest, &toDest);
	GetMapping(dest, source, &toSource);
	int32 sourceEnd = 0, destEnd = 0;
	uint32 num = 2;
	float s = source->x;
	float left = dest->x;
	float d = NextStrip(dest->x + dest->w, &destEnd, left);
	while (!sourceEnd) {
		s = NextStrip(source->x + source->w, &sourceEnd, s);
		if (d <= toDest.scale * s + toDest.offset) {
			s = toSource.scale * d + toSource.offset;
			if (destEnd)
				sourceEnd = 1;
			else
				sourceEnd = 0;
			d = NextStrip(dest->x + dest->w, &destEnd, d);
		}
		num += 2;
	}
	num = num * 3 + 1;
	sGsList *list;
	if (forCall)
		list = (sGsList *)alloc((num * 16 + 0x30) >> 4);
	else
		list = (sGsList *)alloc((num * 16 + 0x20) >> 4);
	uint32 direct = (num + 1) | 0x51000000;
	list->dma = (num + 1) | 0x10000000;
	list->vif0 = 0;
	list->vif1 = direct;
	list->gif = PackGifTag(num, 1);
	list->regs = 0xE;
	list->data[0].value = primitive;
	list->data[0].reg = GS_PRIM;

	sGsRegister *p = &list->data[1];
	sourceEnd = 0;
	destEnd = 0;
	s = source->x;
	left = dest->x;
	d = NextStrip(dest->x + dest->w, &destEnd, left);
	p[0].reg = GS_UV;
	p[0].value = PackXY(ToFixed4(s + 0.5f), ToFixed4(source->y + 0.5f));
	p[1].reg = GS_RGBAQ;
	p[1].value = HalfColour(colour);
	p[2].reg = GS_XYZ2;
	p[2].value = PackXY(ToFixed4(left + x), ToFixed4(dest->y + y));
	p[3].reg = GS_UV;
	p[3].value = PackXY(ToFixed4(s + 0.5f), ToFixed4(source->y + source->h + 0.5f));
	p[4].reg = GS_RGBAQ;
	p[4].value = HalfColour(colour);
	p[5].reg = GS_XYZ2;
	p[5].value = PackXY(ToFixed4(left + x), ToFixed4(dest->y + y + dest->h));
	p += 6;
	while (!sourceEnd) {
		s = NextStrip(source->x + source->w, &sourceEnd, s);
		//! MAYBE: a variable of its own is needed for the match
		float mapped = toDest.scale * s + toDest.offset;
		if (d <= mapped) {
			left = d;
			s = toSource.scale * left + toSource.offset;
			if (destEnd)
				sourceEnd = 1;
			else
				sourceEnd = 0;
			d = NextStrip(dest->x + dest->w, &destEnd, d);
		} else
			left = mapped;
		p[0].reg = GS_UV;
		p[0].value = PackXY(ToFixed4(s + 0.5f), ToFixed4(source->y + 0.5f));
		p[1].reg = GS_RGBAQ;
		p[1].value = HalfColour(colour);
		p[2].reg = GS_XYZ2;
		p[2].value = PackXY(ToFixed4(left + x), ToFixed4(dest->y + y));
		p[3].reg = GS_UV;
		p[3].value = PackXY(ToFixed4(s + 0.5f), ToFixed4(source->y + source->h + 0.5f));
		p[4].reg = GS_RGBAQ;
		p[4].value = HalfColour(colour);
		p[5].reg = GS_XYZ2;
		p[5].value = PackXY(ToFixed4(left + x), ToFixed4(dest->y + y + dest->h));
		p += 6;
	}
	if (forCall) {
		sGsList *end = (sGsList *)p;
		end->dma = 0x60000000; // `ret`
		end->vif0 = 0;
		end->vif1 = 0;
	}
	return list;
}

// 0x2E75A8
static void
DrawRectangle(const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y, uint64 primitive, CRGBA colour)
{
	MakeTexturedRectangle(source, dest, x, y, primitive, AllocFromDisplayList2, 0, colour);
}

// 0x2E75D8, for the movie player
sGsList *
CreateTexturedRectangleList(
	const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y, uint64 primitive, CRGBA colour)
{
	return MakeTexturedRectangle(source, dest, x, y, primitive, AllocFromHeap2, 1, colour);
}
