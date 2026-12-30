// What the texts and meters of the Lua scripts in a network game have in common (0x2DFE10 to 0x2E07D7, new in VCS, a
// remainder of the PSP version). All names ours
#include "net2d.h"
#include "stlalgo.h"

static _STL::vector<cNet2dStates *> sNet2dStates; // 0x51E4F8, all that there are

// Not identical: the original reads an 8-byte struct that is passed by value as two words (lwu, lwu, dsll32, or); this
// compiler build cannot be made to do that
void
cNet2dStates::DrawAll()
{
	_STL::for_each(sNet2dStates.begin(), sNet2dStates.end(), boost::mem_fn(&cNet2dStates::Draw));
}

cNet2dState::cNet2dState()
	: m_colour(255, 255, 255, 255), m_pos(0.0f, 0.0f), m_fWidth(0.0f), m_fHeight(0.0f), unk_1C(0.0f)
{
}

cNet2dState::cNet2dState(float x, float y, float width, float height)
	: m_colour(255, 255, 255, 255), m_pos(x, y), m_fWidth(width), m_fHeight(height), unk_1C(0.0f)
{
}

cNet2dState::cNet2dState(const cNet2dState &s)
	: m_colour(s.m_colour), m_pos(s.m_pos), m_fWidth(s.m_fWidth), m_fHeight(s.m_fHeight), unk_1C(s.unk_1C)
{
}

cNet2dStates::cNet2dStates() { sNet2dStates.push_back(this); }

cNet2dStates::~cNet2dStates()
{
	sNet2dStates.erase(_STL::remove(sNet2dStates.begin(), sNet2dStates.end(), this), sNet2dStates.end());
}

void
cNet2dStates::Compare(cNet2dState *state, cNet2dState *old, uint16 *changes)
{
	if (!IsSame(old->m_pos.x, state->m_pos.x) || !IsSame(old->m_pos.y, state->m_pos.y))
		*changes |= 1;
	if (!IsSame(old->m_fWidth, state->m_fWidth))
		*changes |= 2;
	if (!IsSame(old->m_fHeight, state->m_fHeight))
		*changes |= 4;
	if (*(uint32 *)&old->m_colour != *(uint32 *)&state->m_colour)
		*changes |= 8;
	if (old->unk_1C != state->unk_1C)
		*changes |= 16;
}

void
cNet2dStates::WriteState(cNetWriter *writer, cNet2dState *state, uint32 changes)
{
	writer->WriteUint16(changes);
	if (changes & 1)
		writer->Write(state->m_pos);
	if (changes & 2)
		writer->WriteFloat(state->m_fWidth);
	if (changes & 4)
		writer->WriteFloat(state->m_fHeight);
	if (changes & 8)
		writer->Write(state->m_colour);
	if (changes & 16)
		writer->WriteFloat(state->unk_1C);
}

void
cNet2dStates::Read(cNetReader *reader, cNetState *s)
{
	cNet2dState *state = (cNet2dState *)s;
	uint16 changes = reader->ReadUint16();
	if (changes & 1)
		reader->Read(state->m_pos);
	if (changes & 2)
		state->m_fWidth = reader->ReadFloat();
	if (changes & 4)
		state->m_fHeight = reader->ReadFloat();
	if (changes & 8)
		reader->Read(state->m_colour);
	if (changes & 16)
		state->unk_1C = reader->ReadFloat();
}
