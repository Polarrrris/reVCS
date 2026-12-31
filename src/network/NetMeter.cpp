// The meters that the Lua scripts put on the screens of all players in a network game (0x406570 to 0x406E17,
// "net2dMeter", new in VCS, a remainder of the PSP version). All names ours
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "net2d.h"

cNetMeterState::cNetMeterState() : m_bTitle(false), m_title(" ") {}

cNetMeterState::cNetMeterState(float x, float y, float width, float height)
	: cNet2dState(x, y, width, height), m_bTitle(false), m_title(" ")
{
}

cNetMeterState::cNetMeterState(const cNetMeterState &s)
	: cNet2dState(s), m_nAlpha(s.m_nAlpha), m_fRatio(s.m_fRatio), m_bFlashing(s.m_bFlashing), m_bTitle(s.m_bTitle),
	  m_title(s.m_title)
{
}

bool
cNetMeterState::operator==(const cNetMeterState &other) const
{
	return m_nAlpha == other.m_nAlpha && m_fRatio == other.m_fRatio && m_bFlashing == other.m_bFlashing &&
		m_bTitle == other.m_bTitle && m_title == other.m_title;
}

cNetMeterStates::cNetMeterStates(int32 group, float x, float y, float width, float height)
{
	unk_vt50();
	AddState(m_time, new cNetMeterState(x, y, width, height));
	gNetGame.FindGroup(group)->Add(this);
	m_bar.SetState(cHudBar::STATE_ON);
}

cNetMeterStates::cNetMeterStates() { m_bar.SetState(cHudBar::STATE_ON); }

cNetMeterStates::~cNetMeterStates() {}

//! @bug nothing is written, and only one of the two ways returns a value
bool
cNetMeterStates::Write(cNetWriter *writer, tNetTime t, tNetTime last)
{
	if (last < m_states.front().first)
		return true;
}

void
cNetMeterStates::Read(cNetReader *reader, cNetState *s)
{
	cNetMeterState *state = (cNetMeterState *)s;
	uint16 changes = reader->ReadUint16();
	if (changes & 1)
		cNet2dStates::Read(reader, state);
	if (changes & 2)
		state->m_nAlpha = reader->ReadUint8();
	if (changes & 4)
		state->m_fRatio = reader->ReadFloat();
	if (changes & 8)
		state->m_bFlashing = reader->ReadUint8();
	if (changes & 0x10)
		state->m_bTitle = reader->ReadUint8();
	if (changes & 0x20)
		reader->Read(state->m_title);
}

void
cNetMeterStates::SetTime(tNetTime t)
{
	cNet2dStates::SetTime(t);
	m_bar.Update(0.02f);
}

void
cNetMeterStates::Draw()
{
	CVector unused1, unused2, unused3; //! GUESS: only the size of the stack is known
}

void
cNetMeterStates::SetAlpha(uint8 alpha)
{
	GetState()->m_nAlpha = alpha;
}

uint8
cNetMeterStates::GetAlpha()
{
	return GetState()->m_nAlpha;
}

void
cNetMeterStates::SetRatio(float ratio)
{
	GetState()->m_fRatio = ratio;
}

float
cNetMeterStates::GetRatio()
{
	return GetState()->m_fRatio;
}

void
cNetMeterStates::SetFlashing(uint8 flashing)
{
	GetState()->m_bFlashing = flashing;
}

bool
cNetMeterStates::IsFlashing()
{
	return GetState()->m_bFlashing;
}

void
cNetMeterStates::SetTitleShown(uint8 shown)
{
	GetState()->m_bTitle = shown;
}

void
cNetMeterStates::SetTitle(const char *key)
{
	GetState()->m_title = key;
}
