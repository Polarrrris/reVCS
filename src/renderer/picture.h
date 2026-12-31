// The picture that is drawn and the one that is shown, and effects over the whole picture. Names ours
#pragma once
#include "display.h"
#include "rgba.h"

int32 GetDrawnPictureAddress();
int32 GetShownPictureAddress();
int32 GetScreenX();  // page of the depth buffer
int32 GetScreenWidth();
int32 GetScreenHeight();
int32 GetPictureFormat();
int32 GetDepthFormat();
void WaitForVU1();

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

void DrawGlow(int32 alpha, int32 logSize, int32 format, CRGBA colour, float shiftX, float shiftY);
void ClearRectangle(uint32 width, uint32 height, uint32 a, uint32 b, uint32 g, uint32 r, uint32 x, uint32 y);
sGsList *CreateRectangleList(uint32 width, uint32 height, uint32 a, uint32 b, uint32 g, uint32 r, uint32 x, uint32 y);
void ClearDepthBuffer(int32 contexts, uint32 mask, bool noDepth);
void DrawFullScreenAlpha(uint32 colour);
void DrawLastPicture(CRGBA colour);
void SoftenPicture();
void unk_32D880(int32 intensity, int32 limit);
void ClearDepth();
void DrawRectangle(
	const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y, uint64 primitive, CRGBA colour);
sGsList *CreateTexturedRectangleList(
	const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y, uint64 primitive, CRGBA colour);
void CreateOffscreenTextures(int32 interlace, int32 kind, int16 displayWidth, int16 displayHeight, int16 displayFormat,
	int16 width, int16 height, int16 format, int16 depthFormat);
bool DestroyOffscreenTextures(); // 0x2D95E8, name ours
int32 GetVBlankCount(); // 0x2D9350, name ours
void WaitForVBlank();
void SwapPictures();
void EnablePicture(int32 on); // 0x2D9A60
