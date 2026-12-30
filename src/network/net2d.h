// Things on the screen that the Lua scripts of a network game can make and that all players see: texts ("textsprite")
// and meters ("net2dMeter"). States and queues as for the vehicles (netped.h). New in VCS, a remainder of the PSP
// version; all names ours
#pragma once
#include "netped.h"
#include "basestring.h"
class cNet2dState : public cNetState {
public: // vtable 0x490930
	CRGBA m_colour;  // 0x8
	CVector2D m_pos; // 0xC
	float m_fWidth, m_fHeight; // 0x14
	float unk_1C;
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
	static void DrawAll();  // 0x2DFE10
	void Compare(cNet2dState *state, cNet2dState *old, uint16 *changes); // 0x2E0270
	void WriteState(cNetWriter *writer, cNet2dState *state, uint32 changes); // 0x2E0420
};
void *Net2dType(); // 0x479D68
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

void *TextSpriteType(); // 0x478918
class cNetTextSpriteState : public cNet2dState {
public: // vtable 0x490428, size 0x54
	base::cStringT<char> m_text; // 0x20
	uint8 unk_28;
	CVector2D m_scale; // 0x2C
	int32 m_nWrapX;  // 0x34
	uint8 m_nFont;  // 0x38
	CVector2D m_speed; // 0x3C
	CVector2D m_target; // 0x44, where it stops
	int32 unk_4C;
	int32 unk_50;
	cNetTextSpriteState();  // 0x24B130
	cNetTextSpriteState(int32 font, float x, float y); // 0x24B178
	cNetTextSpriteState(const cNetTextSpriteState &s)
		: cNet2dState(s), m_text(s.m_text), unk_28(s.unk_28), m_scale(s.m_scale), m_nWrapX(s.m_nWrapX),
		  m_nFont(s.m_nFont), m_speed(s.m_speed), m_target(s.m_target), unk_4C(s.unk_4C), unk_50(s.unk_50)
	{
	}
	bool operator==(const cNetTextSpriteState &other) const; // 0x24B240
	void Move(int32 dt);  // 0x24BCA0
};
// vtable 0x490368; its base 0x4903C8
class cNetTextSpriteStates : public tNetStates<cNet2dStates, cNetTextSpriteState, 6, TextSpriteType> {
public:
	cNetTextSpriteStates(int32 group, int32 font, float x, float y); // 0x24B3A0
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
	void SetUnk28(int32 value); // 0x24C0D0
	uint8 GetUnk28();  // 0x24C138
	void SetFont(int32 font); // 0x24C198
	uint8 GetFont();  // 0x24C200
	void SetWrapX(int32 x);  // 0x24C260
	int32 GetWrapX();  // 0x24C2C8
};
