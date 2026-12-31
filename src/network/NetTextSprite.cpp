// The texts that the Lua scripts put on the screens of all players in a network game (0x24B130 to 0x24C3FB,
// "textsprite", new in VCS, a remainder of the PSP version). All names ours
#include "tostring.h"
#include "net2d.h"

cNetTextSpriteState::cNetTextSpriteState() {}

cNetTextSpriteState::cNetTextSpriteState(int32 align, float x, float y)
	: cNet2dState(x, y, 0.0f, 0.0f), m_nStyle(0), m_scale(0.7f, 0.8f), m_nWrapX(480), m_nAlign(align),
	  m_speed(0.0f, 0.0f), m_target(x, y), m_nFlash(0), unk_50(1)
{
}

bool
cNetTextSpriteState::operator==(const cNetTextSpriteState &other) const
{
	return m_nStyle == other.m_nStyle && m_scale == other.m_scale && m_nWrapX == other.m_nWrapX &&
		m_nAlign == other.m_nAlign && m_speed == other.m_speed && m_target == other.m_target &&
		m_text == other.m_text && m_nFlash == other.m_nFlash;
}

cNetTextSpriteStates::cNetTextSpriteStates(int32 group, int32 align, float x, float y)
{
	unk_vt50();
	AddState(m_time, new cNetTextSpriteState(align, x, y));
	gNetGame.FindGroup(group)->Add(this);
}

cNetTextSpriteStates::cNetTextSpriteStates() {}

cNetTextSpriteStates::~cNetTextSpriteStates() {}

bool
cNetTextSpriteStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	bool dropped = last < m_states.front().first; // not there any more
	if (dropped) {
		tNet2dChanges changes(0xFFFFFFFF);
		WriteState(writer, (cNetTextSpriteState *)FindAt(t), &changes);
		return true;
	}
	cNetTextSpriteState *state = (cNetTextSpriteState *)FindAt(t);
	cNetTextSpriteState *old = (cNetTextSpriteState *)FindExactAt(last);
	return WriteChanges(writer, state, old);
}

void
cNetTextSpriteStates::Compare(cNetTextSpriteState *state, cNetTextSpriteState *old, tNet2dChanges *changes)
{
	cNet2dStates::Compare(state, old, &changes->base);
	if (old->m_text != state->m_text)
		changes->flags |= 2;
	if (old->m_scale != state->m_scale)
		changes->flags |= 8;
	if (old->m_nWrapX != state->m_nWrapX)
		changes->flags |= 0x10;
	if (old->m_speed != state->m_speed)
		changes->flags |= 0x20;
	if (old->m_target != state->m_target)
		changes->flags |= 0x40;
	if (old->m_nAlign != state->m_nAlign)
		changes->flags |= 0x80;
	if (old->m_nStyle != state->m_nStyle)
		changes->flags |= 4;
	if (old->m_nFlash != state->m_nFlash)
		changes->flags |= 0x100;
}

bool
cNetTextSpriteStates::WriteChanges(cNetWriter *writer, cNetTextSpriteState *state, cNetTextSpriteState *old)
{
	tNet2dChanges changes(0);
	Compare(state, old, &changes);
	if (changes.flags != 0 || changes.base != 0) {
		tNet2dChanges c = changes;
		WriteState(writer, state, &c);
		return true;
	}
	return false;
}

void
cNetTextSpriteStates::WriteState(cNetWriter *writer, cNetTextSpriteState *state, tNet2dChanges *changes)
{
	uint16 flags = changes->flags;
	writer->WriteUint16(flags);
	cNet2dStates::WriteState(writer, state, changes->base);
	if (flags & 2)
		writer->Write(state->m_text);
	if (flags & 8)
		writer->Write(state->m_scale);
	if (flags & 0x10)
		writer->WriteUint32(state->m_nWrapX);
	if (flags & 0x20)
		writer->Write(state->m_speed);
	if (flags & 0x40)
		writer->Write(state->m_target);
	if (flags & 0x80)
		writer->WriteUint8(state->m_nAlign);
	if (flags & 4)
		writer->WriteUint8(state->m_nStyle);
	if (flags & 0x100)
		writer->WriteUint32(state->m_nFlash);
}

void
cNetTextSpriteStates::Read(cNetReader *reader, cNetState *s)
{
	cNetTextSpriteState *state = (cNetTextSpriteState *)s;
	uint16 flags = reader->ReadUint16();
	cNet2dStates::Read(reader, state);
	if (flags & 2)
		reader->Read(state->m_text);
	if (flags & 8)
		reader->Read(state->m_scale);
	if (flags & 0x10)
		state->m_nWrapX = reader->ReadUint32();
	if (flags & 0x20)
		reader->Read(state->m_speed);
	if (flags & 0x40)
		reader->Read(state->m_target);
	if (flags & 0x80)
		state->m_nAlign = reader->ReadUint8();
	if (flags & 4)
		state->m_nStyle = reader->ReadUint8();
	if (flags & 0x100)
		state->m_nFlash = reader->ReadUint32();
}

void
cNetTextSpriteStates::Extrapolate(cNetState *state, int32 dt)
{
	((cNetTextSpriteState *)state)->Move(dt);
}

void
cNetTextSpriteState::Move(int32 dt)
{
	m_pos += m_speed;
	if (m_speed.x < 0.0f && m_pos.x <= m_target.x || m_speed.x > 0.0f && m_pos.x >= m_target.x ||
		m_speed.y < 0.0f && m_pos.y <= m_target.y || m_speed.y > 0.0f && m_pos.y >= m_target.y) {
		m_pos = m_target;
		m_speed = CVector2D(0.0f, 0.0f);
	}
}

// time 0: at once
void
cNetTextSpriteStates::MoveTo(float x, float y, float time)
{
	cNetTextSpriteState *state = GetState();
	state->m_target = CVector2D(x, y);
	if (time > 0.0f)
		state->m_speed = 1.0f / time * (state->m_target - state->m_pos);
	else {
		state->m_speed = CVector2D(0.0f, 0.0f);
		state->m_pos = state->m_target;
	}
}

const CVector2D &
cNetTextSpriteStates::GetTarget()
{
	return GetState()->m_target;
}
void
cNetTextSpriteStates::SetText(const base::cStringT<char> &text)
{
	GetState()->m_text = text;
}
const base::cStringT<char> &
cNetTextSpriteStates::GetText()
{
	return GetState()->m_text;
}
void
cNetTextSpriteStates::SetScale(float x, float y)
{
	GetState()->m_scale = CVector2D(x, y);
}
const CVector2D &
cNetTextSpriteStates::GetScale()
{
	return GetState()->m_scale;
}
void
cNetTextSpriteStates::SetStyle(int32 value)
{
	GetState()->m_nStyle = value;
}
uint8
cNetTextSpriteStates::GetStyle()
{
	return GetState()->m_nStyle;
}
void
cNetTextSpriteStates::SetAlign(int32 align)
{
	GetState()->m_nAlign = align;
}
uint8
cNetTextSpriteStates::GetAlign()
{
	return GetState()->m_nAlign;
}
void
cNetTextSpriteStates::SetWrapX(int32 x)
{
	GetState()->m_nWrapX = x;
}
int32
cNetTextSpriteStates::GetWrapX()
{
	return GetState()->m_nWrapX;
}
void
cNetTextSpriteStates::Draw()
{
	char text[16];
}

void
cNetTextSpriteStates::SetFlash(int32 flash)
{
	GetState()->m_nFlash = flash;
}

int32
cNetTextSpriteStates::GetFlash()
{
	return GetState()->m_nFlash;
}
