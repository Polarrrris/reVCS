// The fight styles (new in VCS, 0x1792A0 to 0x179648): how much a ped likes each move, depending on the health, the
// distance and the energy. The tables are in the resource image. Names ours
#include "pedfight.h"

// Data that other files use (values and addresses from the original program)
cFightStyles *gpFightStyles = nil; // 0x4860E0, set by LoadResourceImage
float
sFightRange::GetWeight(float value)
{
	if (m_to > m_from) {
		if (value > m_to)
			return 1.0f;
		if (value < m_from)
			return 0.0f;
	} else {
		if (value < m_to)
			return 1.0f;
		if (value > m_from)
			return 0.0f;
	}
	return (value - m_from) / (m_to - m_from);
}

float
sFightRange::GetValue(int32 kind, CPed *ped, CEntity *opponent)
{
	switch (kind) {
	case 0: return ped->m_fHealth;
	case 1:
		if (opponent) {
			CVector dist = opponent->GetPosition() - ped->GetPosition();
			return dist.Magnitude();
		}
		return 1.0f;
	case 2: return GetFight(ped)->m_energy / 255.0f;
	}
	return 0.0f;
}

int32
sFightStyle::FindMove(sFightNextMove *next)
{
	for (int32 i = 0; i < m_numMoves; i++)
		if (m_moves[i].m_move == next->m_move)
			return i;
	return 0xFF;
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline float
Weighted(sFightRange &r, float value)
{
	return r.GetWeight(value) * r.m_weight;
}
int32
sFightStyle::GetSituation(CPed *ped, CEntity *opponent)
{
	int32 best = 0;
	float bestWeight = 0.0f;
	for (int32 i = 0; i < m_numRanges; i++) {
		float value = sFightRange::GetValue(m_ranges[i].m_kind, ped, opponent);
		float weight = Weighted(m_ranges[i], value);
		if (weight > bestWeight) {
			best = i + 1;
			bestWeight = weight;
		}
	}
	return best;
}

// 0x179528: only the last instruction (m_styles = nil) of a function that was removed from the program

int32
cFightStyles::GetStyle(int32 pedStat)
{
	for (int32 i = 0; i < m_numStyles; i++)
		if (m_styles[i].m_pedStat == pedStat || m_styles[i].m_pedStat == 42)
			return i;
	return -1;
}

int32
cFightStyles::GetStyle(CPed *ped)
{
	if (((cPedFight *)ped->unk_vt74())->m_opponent && ((cPedFight *)ped->unk_vt74())->m_opponent->IsPed()) {
		CPed *opponent = (CPed *)((cPedFight *)ped->unk_vt74())->m_opponent;
		if (((cFightAttackers *)opponent->GetFightAttackers())->Has(ped))
			return GetStyle(ped->m_pedStats->m_type);
	}
	return GetStyle(43); // the ped is not one of those who may attack now
}
