// The fight of a ped that is not steered by the player (new in VCS, 0x3CC198 to 0x3CD670): chooses the next move with
// the weights of the fight style of the ped (PedFightStyles.cpp). Names ours
#include "pedfight.h"
#include "general.h"
static int32 gNumFightMovesStarting = 0; // 0x48A020: depth of StartMove; not read anywhere else

cPedFightAI::cPedFightAI()
{
	m_style = 0;
	m_nextMove = 0xFF;
	m_nextTime = 0xFF;
	m_situation = 15;
	m_wait = 0;
	m_energy = 255.0f;
}

int32
cPedFightAI::GetMove()
{
	return m_move;
}

void
cPedFightAI::ResetMove()
{
	ClearAnim();
	bPastHalf = false;
	bSoundPlayed = false;
	ClearHits();
	if (m_opponent && m_opponent->IsPed()) {
		if (GetFight((CPed *)m_opponent)->IsInShovedFall() == true)
			return;
	}
	bWasPushed = false;
}

bool
cPedFightAI::StartMove(uint8 move, CPed *ped, int32 dir, bool unk1, CPed *attacker, bool unk2)
{
	int32 index;
	sFightPhase *phase;
	gNumFightMovesStarting++;
	bool busy = IsBusy(ped);
	m_move = PrepareMove(ped, m_move, move, unk1, attacker);
	if (gpFightMoves->GetMove(move)->bIsDeath)
		phase = ChoosePhase(ped, &index, move, &dir);
	else
		phase = ChoosePhase(ped, &index, m_move, &dir);
	ResetMove();
	DoCameraEffect(ped, gpFightMoves->GetMove(m_move)->m_startEffect);
	bool result = StartPhase(ped, phase, busy, index, &dir);
	m_nextMove = 0xFF;
	if (m_opponent && m_opponent->IsPed())
		((cFightAttackers *)((CPed *)m_opponent)->GetFightAttackers())->Add(ped);
	m_style = gpFightStyles->GetStyle(ped);
	cPedFight::StartMove(move, ped, dir, unk1, attacker, false);
	PlaceOpponent(ped);
	gNumFightMovesStarting--;
	return result;
}

void
cPedFightAI::SetStyle(CPed *ped)
{
	ResetMove();
	m_move = gpFightMoves->m_special[SPECIALMOVE_IDLE];
	DoCameraEffect(ped, gpFightMoves->GetMove(m_move)->m_startEffect);
	StartPhase(ped, nil, false, 0, nil);
	m_nextMove = 0xFF;
	m_style = gpFightStyles->GetStyle(ped);
}

bool
cPedFightAI::CheckKeys(sFightMove *move, uint8 n, sFightKeys *keys)
{
	sFightNextMove *next = move->GetNext(n);
	for (int32 i = 0; i < next->m_numKeys; i++) {
		if (next->m_keys[i].m_key < 21) // only the facts count, not the buttons
			continue;
		sFightKey *key = &next->m_keys[i];
		uint32 state;
		if (keys->m_released & 1 << key->m_key)
			state = FIGHTKEY_RELEASED;
		else if (keys->m_pressed & 1 << key->m_key)
			state = FIGHTKEY_HELD | FIGHTKEY_PRESSED;
		else if (keys->m_held & 1 << key->m_key)
			state = FIGHTKEY_HELD;
		else
			state = 0;
		switch (key->m_state) {
		case WISH_DOWN: return state == FIGHTKEY_HELD || state == (FIGHTKEY_HELD | FIGHTKEY_PRESSED);
		case WISH_PRESSED_OR_TAPPED:
			return state == (FIGHTKEY_HELD | FIGHTKEY_RELEASED | FIGHTKEY_PRESSED) ||
				state == (FIGHTKEY_HELD | FIGHTKEY_PRESSED);
		case WISH_HELD: return state == FIGHTKEY_HELD;
		case WISH_HELD_AND_RELEASED: return state == (FIGHTKEY_HELD | FIGHTKEY_RELEASED);
		case WISH_PRESSED: return state == (FIGHTKEY_HELD | FIGHTKEY_PRESSED);
		case WISH_TAPPED: return state == (FIGHTKEY_HELD | FIGHTKEY_RELEASED | FIGHTKEY_PRESSED);
		case WISH_UP: return state == 0;
		case WISH_NOT_PRESSED: return !(state & FIGHTKEY_PRESSED);
		}
	}
	return true;
}

struct sFightChoice { // size 0xC
	float m_weight; // 0x00
	uint8 m_from, m_length, m_rest; // 0x04
	uint8 m_index; // 0x07
	uint8 m_styleMove; // 0x08
};

bool
cPedFightAI::ChooseNextMove(sFightKeys *keys, CPed *ped)
{
	sFightChoice list[48];
	sFightStyle *style = &gpFightStyles->m_styles[m_style];
	sFightMove *move = gpFightMoves->GetMove(m_move);
	int32 situation = style->GetSituation(ped, m_opponent);
	if (m_nextMove != 0xFF) {
		if (m_wait)
			return false;
		if (situation == m_situation && CheckNextMove(move, m_nextMove, ped) == 0)
			return false;
	}
	int32 i;
	int32 num = 0;
	float progress = GetProgress(ped);
	uint8 now = progress * 254.0f;
	int32 numNext = move->GetNumNext();
	for (i = 0; i < numNext; i++) {
		sFightNextMove *next = move->GetNext(i);
		bool ok;
		if (i != 0) {
			if (!CheckKeys(move, i, keys))
				continue;
			ok = GetKeyTimes(move, i, &list[num].m_from, &list[num].m_length, &list[num].m_rest, progress);
		} else {
			ok = true;
			list[num].m_from = 0;
			list[num].m_length = 0;
			list[num].m_rest = 254 - now;
		}
		if (ok && gpFightMoves->GetSpecial(SPECIALMOVE_ROUNDHOUSE) == next->m_move)
			ok = false;
		if (ok && CheckNextMove(move, i, ped) != 0)
			ok = false;
		if (ok) {
			for (int32 j = 0; j < num - 1; j++) {
				sFightNextMove *other = move->GetNext(list[j].m_index);
				if (other->m_numKeys == next->m_numKeys) {
					int32 k;
					for (k = 0; k < next->m_numKeys; k++)
						if (next->m_keys[k].m_key != other->m_keys[k].m_key ||
							next->m_keys[k].m_state != other->m_keys[k].m_state)
							break;
					if (k == next->m_numKeys)
						ok = false;
				}
			}
			if (ok) {
				int32 styleMove = style->FindMove(next);
				list[num].m_index = i;
				list[num].m_styleMove = styleMove;
				for (int32 j = 0; j < num; j++) {
					uint8 real = GetRealMove(ped, list[num].m_index);
					if (real == GetRealMove(ped, list[j].m_index)) {
						ok = false;
						bool replace = false;
						bool compare = false;
						if (real == next->m_move) {
							if (real != move->GetNext(list[j].m_index)->m_move)
								replace = true;
							else
								compare = true;
						} else {
							if (real != move->GetNext(list[j].m_index)->m_move)
								compare = true;
						}
						if (compare && list[j].m_from + list[j].m_length > list[num].m_from + list[num].m_length)
							replace = true;
						if (replace) {
							list[j].m_from = list[num].m_from;
							list[j].m_length = list[num].m_length;
							list[j].m_rest = list[num].m_rest;
							list[j].m_index = list[num].m_index;
						}
						break;
					}
				}
				if (ok)
					num++;
			}
		}
	}
	if (num == 0) {
		m_nextMove = 0;
		m_nextTime = 0xFF;
		return true;
	}
	m_situation = situation;
	m_wait = 15;
	float sum = 0.0f;
	for (i = 0; i < num; i++) {
		if (list[i].m_styleMove == 0xFF) {
			if (i == 0 && num >= 2)
				list[0].m_weight = 0.0f;
			else
				list[i].m_weight = 0.001f;
		} else {
			sFightStyleMove *entry = &style->m_moves[list[i].m_styleMove];
			list[i].m_weight = entry->m_weights[situation];
		}
		if (move->GetNext(list[i].m_index)->m_move == m_move)
			list[i].m_weight /= 6.0f;
		sum += list[i].m_weight;
	}
	i = 0;
	if (sum != 0.0f) {
		for (i = 0; i < num; i++) {
			list[i].m_weight *= 100.0f / sum;
			if (i != 0)
				list[i].m_weight += list[i - 1].m_weight;
		}
		uint16 random = CGeneral::GetRandomNumber() % 100;
		for (i = 0; i < num; i++)
			if (random < list[i].m_weight)
				break;
	}
	m_nextMove = list[i].m_index;
	if (m_nextMove == 0)
		m_nextTime = 0xFF;
	else
		m_nextTime = now + list[i].m_from + list[i].m_length + list[i].m_rest;
	return true;
}

uint8
cPedFightAI::GetRealMove(CPed *ped, uint8 next)
{
	uint8 move = m_move;
	return ChooseMove(ped, move, gpFightMoves->GetMove(move)->GetNext(next)->m_move, true);
}

bool
cPedFightAI::GetKeyTimes(sFightMove *move, uint8 n, uint8 *from, uint8 *length, uint8 *rest, float progress)
{
	uint8 now = progress * 254.0f;
	sFightNextMove *next = move->GetNext(n);
	bool possible = true;
	uint8 first = next->m_keys[0].m_from;
	uint8 end = next->m_keys[next->m_numKeys - 1].m_to;
	uint8 last = next->m_keys[next->m_numKeys - 1].m_from;
	if (next->bTimesOfMove) {
		*from = first;
		if (next->bKeysInOrder)
			*length = last - first;
		else
			*length = end - first;
	} else {
		*from = 0;
		if (next->bKeysInOrder)
			*length = 2;
		else
			*length = end;
	}
	if (next->bTimesOfMove) {
		if (*from + *length < now)
			possible = false;
	} else if (move->GetNext(0)->m_move != GetMove()) {
		if (254 - (*from + *length) < now)
			possible = false;
	}
	if (next->bAtOnce || !possible)
		*rest = 0;
	else
		*rest = 254 - *from - *length - now;
	return possible;
}

void
cPedFightAI::StartNextMove(CPed *ped)
{
	sFightMove *move = gpFightMoves->GetMove(m_move);
	RestoreCamera(ped);
	UseEnergy(move->GetWeapon(ped)->m_energy);
	int32 old = GetMove();
	m_next = move->GetNext(m_nextMove);
	StartMove(move->GetNext(m_nextMove)->m_move, ped, FIGHTDIR_ANY, true, nil, false);
	if (old == GetMove())
		m_nextMove = 0xFF;
}

void
cPedFightAI::GetWalk(CPed *ped, float *x, float *y)
{
	sFightStyle *style = &gpFightStyles->m_styles[gpFightStyles->GetStyle(ped)];
	int32 kind = gpFightMoves->GetWalkKind(GetMove());
	float force = style->m_walkForce / 255.0f;
	struct {
		float x, y;
	} aWalk[] = { { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 0.0f, -1.0f }, { -1.0f, 0.0f }, { 1.0f, 0.0f } };
	*x = aWalk[kind].x * force;
	*y = aWalk[kind].y * force;
}

int32
cPedFightAI::GetLookMode(CPed *ped)
{
	sFightMove *move = gpFightMoves->GetMove(m_move);
	if (m_opponent) {
		int32 mode = move->m_lookMode;
		CPed *opponent = m_opponent->IsPed() ? (CPed *)m_opponent : nil;
		if (!opponent || !opponent->DyingOrDead())
			return mode != 4 ? mode : 0;
	}
	return 5;
}

void
cPedFightAI::Process(sFightKeys *keys, CPed *ped)
{
	bool start = false;
	bool half = cPedFight::Process(ped, keys->x, keys->y);
	float progress = GetProgress(ped);
	sFightMove *move = gpFightMoves->GetMove(m_move);
	if (move->GetHold() && !bIsHolding && !bIsHeld) {
		SetSpecialMove(SPECIALMOVE_IDLE, ped, true);
		return;
	}
	if (m_opponent) {
		CVector pos;
		if (m_opponent->IsPed())
			((CPed *)m_opponent)->GetPedBoneWorldPosition(pos, 2);
		else
			pos = m_opponent->GetPosition();
		TurnTo(ped, pos, GetLookMode(ped));
		if (m_wait)
			m_wait--;
	} else {
		if (ped->GetPedState() == PED_FIGHT)
			ped->ClearLookFlag();
		m_wait = 0;
	}
	DoCameraEffect(ped, move->m_startEffect);
	ChooseNextMove(keys, ped);
	if (m_nextTime != 0xFF && progress >= m_nextTime / 254.0f && m_nextMove != 0xFF) {
		int32 result = CheckNextMove(move, m_nextMove, ped);
		start = true;
		if (result != 0) {
			m_wait = 0;
			start = false;
			ChooseNextMove(keys, ped);
		}
	}
	if (half) {
		if (CheckNextMove(move, m_nextMove, ped) == 0)
			start = true;
		else
			m_nextMove = 0xFF;
	}
	if (start)
		StartNextMove(ped);
}

void
cPedFightAI::Reset()
{
	ResetMove();
}

int32
cPedFightAI::CheckNextMove(sFightMove *move, int32 n, CPed *ped)
{
	sFightNextMove *next = move->GetNext(n);
	if (m_move == gpFightMoves->m_special[SPECIALMOVE_IDLE] && n != 0 && ped->GetPedState() != PED_FIGHT)
		return 13;
	if (next->m_combo > m_combo)
		return 15;
	return cPedFight::CheckNextMove(move, n, ped);
}

void
cPedFightAI::GetKeys(CPed *ped, sFightKeys *keys)
{
	keys->m_pressed = 0;
	keys->m_released = 0;
	keys->m_held = 0;
	GetWalk(ped, &keys->x, &keys->y);
}

void
cPedFightAI::Start(CPed *ped)
{
	cPedFight::Start(ped);
	if (!bIsHolding && !bIsHeld && !m_assoc) {
		ped->SetMoveState(PEDMOVE_STILL);
		ped->SetMoveAnim();
	}
	m_nextMove = 0xFF;
}
