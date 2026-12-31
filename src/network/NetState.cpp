// The common part of the states in a network game (0x367340, new in VCS). Names ours
#include "tostring.h"
#include "notext.h"
#include "netped.h"

cNetObjectState::cNetObjectState()
	: m_vecMoveSpeed(0.0f, 0.0f, 0.0f), m_vecTurnSpeed(0.0f, 0.0f, 0.0f), unk_80(0.0f, 0.0f, 0.0f),
	  unk_90(0.0f, 0.0f, 0.0f)
{
	unk_A0 = 0;
	m_matrix.SetTranslate(0.0f, 0.0f, 0.0f);
}
