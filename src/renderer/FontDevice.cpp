// FontDevice.cpp: the part of cFontFace that draws, on CSprite2d. New in VCS, file name and names ours
#include "font.h"
#include "display.h"
#include "inflate.h"
#include "texlist.h"
#include "streaming.h"
#include "heap.h"
#include "volatileram.h"

float floorf(float x);
void SetScissor(int32 x, int32 y, int32 w, int32 h);	// 0x175408
inline float Ceil(float x) { return -floorf(-x); }

#ifndef LCS_LIBRW
struct RslRaster { uint8 *data; uint32 unk_4, unk_8; uint32 log2Width : 6; uint32 log2Height : 6; uint32 rest : 20; };	// as far as needed here
inline uint32 GetLogWidth(RslTexture *texture) { return texture->raster->log2Width; }
inline uint32 GetLogHeight(RslTexture *texture) { return texture->raster->log2Height; }
#else
#include "../rw/gfx.h"
inline uint32 GetLogWidth(RslTexture *texture) { return gfx::GetTextureInfo(texture->raster)->logWidth; }
inline uint32 GetLogHeight(RslTexture *texture) { return gfx::GetTextureInfo(texture->raster)->logHeight; }
#endif

static CSprite2d *gpFontSprite = nil;	// 0x489F70
static void *gFontTexBuffer;	// 0x70F314

void cFontFace::SetTexture()
{
	CTexListStore::SetCurrentTexList(GetTexList());
	if(gpFontSprite == nil)
		gpFontSprite = new CSprite2d;
	gpFontSprite->SetTexture(GetTextureName(), "");
	SetTextureWidth(1 << GetLogWidth(gpFontSprite->m_pTexture));
	SetTextureHeight(1 << GetLogHeight(gpFontSprite->m_pTexture));
	gpFontSprite->SetRenderState();
}

void cFontFace::ResetTexture() {}

void cFontFace::SetClip(const cTextRect &rect)
{
	cTextRect clip = rect;
	SetScissor((int32)clip.left, (int32)clip.top, (int32)Ceil(clip.right - clip.left), (int32)Ceil(clip.bottom - clip.top));
}

void cFontFace::ResetClip() { SetScissor(0, 0, 640, 448); }

void cFontFace::DrawGlyph(const sFontGlyph *glyph, const cTextRect &rect, const cColour &colour, float scale)
{
	float half = 0.5f;	// texels
	CRGBA col(colour.r, colour.g, colour.b, colour.a);
	CRect r(rect.left, rect.top, rect.right, rect.bottom);
	if(CFont::GetFontStyle() == FONT_HEADING)
		r.right -= 1.0f;
	CSprite2d::AddToBuffer(r, col,
		(glyph->GetU() + half)/GetTextureWidth(), (float)glyph->GetV()/GetTextureHeight(),
		(glyph->GetU() - half + glyph->GetFullWidth()/scale)/GetTextureWidth(), (float)glyph->GetV()/GetTextureHeight(),
		(glyph->GetU() + half)/GetTextureWidth(), (glyph->GetV() + (glyph->GetHeight() - half))/GetTextureHeight(),
		(glyph->GetU() - half + glyph->GetFullWidth()/scale)/GetTextureWidth(), (glyph->GetV() + (glyph->GetHeight() - half))/GetTextureHeight());
}

void cFontFace::Flush() { CSprite2d::RenderVertexBuffer(); }

void cFontFace::DrawBackground(const cTextRect &rect, int32 border, const cColour &colour)
{
	CSprite2d::DrawRect(CRect(rect.left - border, rect.top - border, rect.right + border, rect.bottom + border),
		CRGBA(colour.r, colour.g, colour.b, colour.a), true);
}

void cFontFace::DrawOutline(const cTextRect &rect, int32 border, const cColour &colour)
{
	{
		CRect side(rect.left - border, rect.top - border, rect.right + border, rect.top - border + 1.0f);
		CSprite2d::DrawRect(side, CRGBA(colour.r, colour.g, colour.b, colour.a), true);
	}
	{
		CRect side(rect.left - border, rect.bottom + border, rect.right + border, rect.bottom + border - 1.0f);
		CSprite2d::DrawRect(side, CRGBA(colour.r, colour.g, colour.b, colour.a), true);
	}
	{
		CRect side(rect.left - border, rect.top - border, rect.left - border + 1.0f, rect.bottom + border);
		CSprite2d::DrawRect(side, CRGBA(colour.r, colour.g, colour.b, colour.a), true);
	}
	{
		CRect side(rect.right + border, rect.top - border, rect.right + border - 1.0f, rect.bottom + border);
		CSprite2d::DrawRect(side, CRGBA(colour.r, colour.g, colour.b, colour.a), true);
	}
}

void cFontFace::Initialise()
{
	CFont::Reset();
	if(CFont::GetCompressedTexList()){
		cVolatileRam *ram = &cVolatileRam::msInstance;
		ram->AddCallback(MakeVolatileCallback(SuspendHandler));
	}
}

void cFontFace::SuspendHandler(eVolatileCallbackState state)
{
	int32 slot = CTexListStore::FindTexListSlot("fsfonts");
	if(state == VOLATILE_UNK1 || state == VOLATILE_UNK2){
		CTexListStore::LoadTexList(slot, nil, nil);
	}else{
		void *buf = cMainMemoryManager::Instance()->Allocate(CFont::GetTexListSize());
		gFontTexBuffer = buf;
		Inflate(buf, CFont::GetCompressedTexList(), 0x100000, nil);
		CTexListStore::LoadChunk(buf, slot);
	}
}

// 0x175408, from the size of the PSP's screen to ours
void SetScissor(int32 x, int32 y, int32 w, int32 h)
{
	sDisplayRect rect;
	rect.x = x * (640.0f / 480.0f);
	rect.y = y * (448.0f / 272.0f);
	rect.h = h * (448.0f / 272.0f);
	rect.w = w * (640.0f / 480.0f);
	REPLAY(HudClip(&rect.x, &rect.y, &rect.w, &rect.h);)
	SetScissor(0, &rect);
	SetScissor(1, &rect);
	FlushState();
}
