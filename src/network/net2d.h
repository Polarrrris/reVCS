// Things on the screen that the Lua scripts of a network game can make and that all players see: texts ("textsprite")
// and meters ("net2dMeter"). States and queues as for the vehicles (netped.h). New in VCS, a remainder of the PSP
// version; all names ours
#pragma once
#include "netped.h"
#include "basestring.h"
#include "preferences.h"
class cNet2dState : public cNetState {
public: // vtable 0x490930
	CRGBA m_colour;  // 0x8
	CVector2D m_pos; // 0xC
	float m_fWidth, m_fHeight; // 0x14
	float m_fOrder;
	cNet2dState();   // 0x2DFEC8
	cNet2dState(float x, float y, float width, float height); // 0x2DFF28
	cNet2dState(const cNet2dState &other); // 0x2DFFB8
};
class cNet2dStates : public cNetPedStates {
public: // vtable 0x4908D0
	cNet2dStates();   // 0x2E0010
	virtual void *GetType(); // 0x479D78
	virtual bool IsA(void *(*type)()); // 0x479D88
	virtual ~cNet2dStates(); // 0x2E01B0
	virtual void SetTime(tNetTime t) { cNetPedStates::SetTime(t); } // 0x479DB8
	virtual void Read(cNetReader *reader, cNetState *state); // 0x2E0638
	virtual void Draw() = 0; // vtable 0x58
	cNet2dState *GetState() { return (cNet2dState *)Get(); }
	void SetColour(const CRGBA &colour); // 0x2E07D8
	const CRGBA &GetColour(); // 0x2E0860
	void SetOrder(float order); // 0x2E08C0
	float GetOrder(); // 0x2E0928
	static void DrawAll();  // 0x2DFE10
	void Compare(cNet2dState *state, cNet2dState *old, uint16 *changes); // 0x2E0270
	void WriteState(cNetWriter *writer, cNet2dState *state, uint32 changes); // 0x2E0420
};
inline void *
Net2dType()
{
	return (void *)Net2dType;
}
inline void *
cNet2dStates::GetType()
{
	return (void *)Net2dType;
}
inline bool
cNet2dStates::IsA(void *(*type)())
{
	return type == Net2dType || cNetPedStates::IsA(type);
}
// one bit for each member that is sent
struct tNet2dChanges {
	uint16 flags, base;
	tNet2dChanges(uint32 value) { memset(this, value, sizeof(*this)); }
};

inline void *
TextSpriteType()
{
	return (void *)TextSpriteType;
}
class cNetTextSpriteState : public cNet2dState {
public: // vtable 0x490428, size 0x54
	base::cStringT<char> m_text; // 0x20
	uint8 m_nStyle;
	CVector2D m_scale; // 0x2C
	int32 m_nWrapX;  // 0x34
	uint8 m_nAlign;  // 0x38
	CVector2D m_speed; // 0x3C
	CVector2D m_target; // 0x44, where it stops
	int32 m_nFlash;
	int32 unk_50;
	cNetTextSpriteState();  // 0x24B130
	cNetTextSpriteState(int32 align, float x, float y); // 0x24B178
	cNetTextSpriteState(const cNetTextSpriteState &s)
		: cNet2dState(s), m_text(s.m_text), m_nStyle(s.m_nStyle), m_scale(s.m_scale), m_nWrapX(s.m_nWrapX),
		  m_nAlign(s.m_nAlign), m_speed(s.m_speed), m_target(s.m_target), m_nFlash(s.m_nFlash), unk_50(s.unk_50)
	{
	}
	bool operator==(const cNetTextSpriteState &other) const; // 0x24B240
	void Move(int32 dt);  // 0x24BCA0
};
// vtable 0x490368; its base 0x4903C8
class cNetTextSpriteStates : public tNetStates<cNet2dStates, cNetTextSpriteState, 6, TextSpriteType> {
public:
	cNetTextSpriteStates(int32 group, int32 align, float x, float y); // 0x24B3A0
	cNetTextSpriteStates();  // 0x24B470
	virtual ~cNetTextSpriteStates(); // 0x24B4A8
	virtual bool Write(cNetWriter *writer, tNetTime t, tNetTime last); // 0x24B4F0
	virtual void Read(cNetReader *reader, cNetState *state); // 0x24BAD8
	virtual void Extrapolate(cNetState *state, int32 dt); // vtable 0x3C, name ours, 0x24BC80
	virtual void Draw();  // 0x24C328, empty
	void Compare(cNetTextSpriteState *state, cNetTextSpriteState *old, tNet2dChanges *changes); // 0x24B638
	bool WriteChanges(cNetWriter *writer, cNetTextSpriteState *state, cNetTextSpriteState *old); // 0x24B818
	void WriteState(cNetWriter *writer, cNetTextSpriteState *state, tNet2dChanges *changes); // 0x24B8C0
	cNetTextSpriteState *GetState() { return (cNetTextSpriteState *)Get(); }
	void MoveTo(float x, float y, float time); // 0x24BDA8
	const CVector2D &GetTarget(); // 0x24BEC0
	void SetText(const base::cStringT<char> &text); // 0x24BF20
	const base::cStringT<char> &GetText(); // 0x24BF90
	void SetScale(float x, float y); // 0x24BFF0
	const CVector2D &GetScale(); // 0x24C070
	void SetStyle(int32 value); // 0x24C0D0
	uint8 GetStyle();  // 0x24C138
	void SetAlign(int32 align); // 0x24C198
	uint8 GetAlign();  // 0x24C200
	void SetWrapX(int32 x);  // 0x24C260
	int32 GetWrapX();  // 0x24C2C8
	void SetFlash(int32 flash); // 0x24C338
	int32 GetFlash(); // 0x24C3A0
};

inline void *
MeterType()
{
	return (void *)MeterType;
}
class cNetMeterState : public cNet2dState {
public: // vtable 0x491DD8, size 0x34
	uint8 m_nAlpha; // 0x20
	float m_fRatio; // 0x24
	uint8 m_bFlashing; // 0x28
	uint8 m_bTitle; // 0x29
	base::cStringT<char> m_title; // 0x2C, its key in the text file
	cNetMeterState(); // 0x406570
	cNetMeterState(float x, float y, float width, float height); // 0x4065E0
	cNetMeterState(const cNetMeterState &other); // 0x406650
	bool operator==(const cNetMeterState &other) const; // 0x4066C0
};
// vtable 0x491D18; its base 0x491D78
class cNetMeterStates : public tNetStates<cNet2dStates, cNetMeterState, 12, MeterType> {
public: // size 0x8C
	cHudBar m_bar; // 0x88
	cNetMeterStates(int32 group, float x, float y, float width, float height); // 0x406740
	cNetMeterStates(); // 0x406838
	virtual ~cNetMeterStates(); // 0x406888
	virtual void SetTime(tNetTime t); // 0x406A58
	virtual bool Write(cNetWriter *writer, tNetTime t, tNetTime last); // 0x4068D0
	virtual void Read(cNetReader *reader, cNetState *state); // 0x406910
	virtual void Draw(); // 0x406AB8, empty
	cNetMeterState *GetState() { return (cNetMeterState *)Get(); }
	void SetAlpha(uint8 alpha); // 0x406AC8
	uint8 GetAlpha(); // 0x406B30
	void SetRatio(float ratio); // 0x406B90
	float GetRatio(); // 0x406BF8
	void SetFlashing(uint8 flashing); // 0x406C58
	bool IsFlashing(); // 0x406CC0
	void SetTitleShown(uint8 shown); // 0x406D20
	void SetTitle(const char *key); // 0x406D88
};
