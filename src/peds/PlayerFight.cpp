// The fight of the player (new in VCS, 0x329C68 to 0x32C2D0): turns the pad into keys, remembers which keys of every
// following move have been pressed in time and starts the move whose keys are complete. Names ours
#include "pedfight.h"
#include "general.h"
#include "timer.h"
#include "camera.h"
#include "pad.h"
#include "netped.h"
static int32 gNumPlayerMovesStarting = 0; // 0x488764: depth of StartMove; not read anywhere else

cPedFightPlayer::cPedFightPlayer()
{
	m_stickX = 0;
	m_stickY = 0;
	ResetMove(false);
}

int32
cPedFightPlayer::GetMove()
{
	return m_move;
}

bool
cPedFightPlayer::StartMove(uint8 move, CPed *ped, int32 dir, bool unk1, CPed *attacker, bool unk2)
{
	int32 index;
	sFightPhase *phase;
	bool locked = false;
	gNumPlayerMovesStarting++;
	if (ped->m_pPointGunAt)
		locked = unk1;
	bool busy = IsBusy(ped);
	int32 idle = gpFightMoves->m_special[SPECIALMOVE_IDLE];
	int32 idle2 = gpFightMoves->m_special[SPECIALMOVE_IDLE2];
	m_move = PrepareMove(ped, m_move, move, locked, attacker);
	if (gpFightMoves->GetMove(move)->bIsDeath)
		phase = ChoosePhase(ped, &index, move, &dir);
	else
		phase = ChoosePhase(ped, &index, m_move, &dir);
	if (gpFightMoves->GetMove(m_move)->GetNeedsOpponent() && !m_opponent) {
		if (!attacker || (attacker->IsPed() && !GetFight(attacker)->IsInHoldMove()))
			SetSpecialMove(SPECIALMOVE_IDLE, ped, false);
	}
	ResetMove(false);
	sFightMove *newMove = gpFightMoves->GetMove(m_move);
	DoCameraEffect(ped, newMove->m_startEffect);
	bool result = StartPhase(ped, phase, busy, index, &dir);
	cPedFight::StartMove(move, ped, dir, locked, attacker, false);
	if (m_move == idle || m_move == idle2) {
		if (!((CPlayerPed *)ped)->unk_23ad18()) {
			for (CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetFirstAssociation(ped->GetClump()); assoc;
				assoc = assoc->next) {
				if (assoc->flags & 0x10000) {
					assoc->blendDelta = -1.0f;
					assoc->flags |= ASSOC_FADEOUTWHENDONE | ASSOC_DELETEFADEDOUT;
				}
			}
		}
	}
	if (newMove->DelaysAttack()) {
		float length = m_assoc->hierarchy->totalLength;
		ped->m_getUpTimer = CTimer::GetTimeInMilliseconds() + 1000.0f * length;
	}
	if (ped->GetPedState() != PED_FIGHT && m_move != gpFightMoves->m_special[SPECIALMOVE_IDLE])
		TurnToNearest(ped);
	PlaceOpponent(ped);
	gNumPlayerMovesStarting--;
	return result;
}

void
cPedFightPlayer::ResetMove(bool keepTimes)
{
	ClearAnim();
	bSoundPlayed = false;
	m_lastTime = 0xFF;
	m_complete = 0;
	m_held = 0;
	memset(m_states, 0, sizeof(m_states));
	if (!keepTimes)
		memset(m_times, 0xFF, sizeof(m_times));
	ClearHits();
	if (!(m_opponent && m_opponent->IsPed() && GetFight((CPed *)m_opponent)->IsInShovedFall() == true))
		bWasPushed = false;
	bPastHalf = false;
}

void
cPedFightPlayer::AddStick(sFightKeys *keys, int32 x, int32 y, int32 oldX, int32 oldY, int32 leftKey, int32 rightKey,
	int32 upKey, int32 downKey)
{
	bool left = x < -27, up = y < -27, oldLeft = oldX < -27, oldUp = oldY < -27;
	bool right = x > 27, down = y > 27, oldRight = oldX > 27, oldDown = oldY > 27;
	if (left) {
		keys->m_held |= 1 << leftKey;
		if (!oldLeft)
			keys->m_pressed |= 1 << leftKey;
	} else if (right) {
		keys->m_held |= 1 << rightKey;
		if (!oldRight)
			keys->m_pressed |= 1 << rightKey;
	}
	if (oldLeft && !left)
		keys->m_released |= 1 << leftKey;
	if (oldRight && !right)
		keys->m_released |= 1 << rightKey;
	if (up) {
		keys->m_held |= 1 << upKey;
		if (!oldUp)
			keys->m_pressed |= 1 << upKey;
	} else if (down) {
		keys->m_held |= 1 << downKey;
		if (!oldDown)
			keys->m_pressed |= 1 << downKey;
	}
	if (oldUp && !up)
		keys->m_released |= 1 << upKey;
	if (oldDown && !down)
		keys->m_released |= 1 << downKey;
}

// then the stick: 7 to 10 seen from the ped, 11 to 14 only the main direction, 16 to 19 as it is
enum { FIGHTKEY_CROSS = 1, FIGHTKEY_CIRCLE, FIGHTKEY_SQUARE, FIGHTKEY_TRIANGLE, FIGHTKEY_L1, FIGHTKEY_R1 };

static inline bool
IsJustUp(const int16 &now, const int16 &before)
{
	return now == 0 && before != 0;
}
static inline void
AddButton(sFightKeys *keys, int32 key, const int16 &now, const int16 &before)
{
	if (now > 0) {
		if (before == 0)
			keys->m_pressed |= 1 << key;
		keys->m_held |= 1 << key;
	} else if (IsJustUp(now, before))
		keys->m_released |= 1 << key;
}

void
cPedFightPlayer::GetKeys(CPed *ped, CPad *pad, sFightKeys *keys)
{
	keys->m_pressed = 0;
	keys->m_released = 0;
	keys->m_held = 0;
	if (pad->DisablePlayerControls)
		return;
	AddButton(keys, FIGHTKEY_SQUARE, pad->NewState.Square, pad->OldState.Square);
	AddButton(keys, FIGHTKEY_TRIANGLE, pad->NewState.Triangle, pad->OldState.Triangle);
	AddButton(keys, FIGHTKEY_CIRCLE, pad->NewState.Circle, pad->OldState.Circle);
	AddButton(keys, FIGHTKEY_CROSS, pad->NewState.Cross, pad->OldState.Cross);
	AddButton(keys, FIGHTKEY_L1, pad->NewState.LeftShoulder1, pad->OldState.LeftShoulder1);
	AddButton(keys, FIGHTKEY_R1, pad->NewState.RightShoulder1, pad->OldState.RightShoulder1);
	int32 x = pad->GetLeftStickX();
	int32 y = pad->GetLeftStickY();
	int32 oldX = pad->GetOldLeftStickX();
	int32 oldY = pad->GetOldLeftStickY();
	AddStick(keys, x, y, oldX, oldY, 16, 17, 18, 19);

	CVector main, oldMain;
	main.z = 0.0f;
	oldMain.z = 0.0f;
	if (Abs((float)x) > Abs((float)y)) {
		main.x = x;
		main.y = 0.0f;
	} else {
		main.y = y;
		main.x = 0.0f;
	}
	if (Abs((float)oldX) > Abs((float)oldY)) {
		oldMain.x = oldX;
		oldMain.y = 0.0f;
	} else {
		oldMain.y = oldY;
		oldMain.x = 0.0f;
	}
	AddStick(keys, main.x, main.y, oldMain.x, oldMain.y, 11, 12, 13, 14);

	CVector forward = TheCamera.GetUp();
	forward.z = 0.0f;
	CVector right = TheCamera.GetRight();
	right.z = 0.0f;
	forward.Normalise();
	right.Normalise();
	CVector move = -forward * y + -right * x;
	CMatrix inverse;
	Invert(*ped, inverse);
	CVector dir = Multiply3x3(inverse, move);
	if (dir.x < -128.0f)
		dir.x = -128.0f;
	else if (dir.x > 127.0f)
		dir.x = 127.0f;
	if (dir.y < -128.0f)
		dir.y = -128.0f;
	else if (dir.y > 127.0f)
		dir.y = 127.0f;
	AddStick(keys, dir.x, dir.y, m_stickX, m_stickY, 7, 8, 9, 10);
	keys->x = dir.x / 128.0f;
	keys->y = dir.y / 128.0f;
	m_stickX = (int32)dir.x;
	m_stickY = (int32)dir.y;
}

void
cPedFightPlayer::SetStyle(CPed *ped)
{
	m_energy = 255.0f;
	m_move = gpFightMoves->m_special[SPECIALMOVE_IDLE];
	ResetMove(false);
	DoCameraEffect(ped, gpFightMoves->GetMove(m_move)->m_startEffect);
	StartPhase(ped, nil, false, 0, nil);
}

void
cPedFightPlayer::TurnToNearest(CPed *ped)
{
	cNetPedStates *nearestNet = nil;
	CPed *nearest = nil;
	CVector nearestDir;
	const CVector &pos = ped->GetPosition();
	float dist, cosine;
	float minCos = Cos(15.0f); // meant as degrees
	float minDist = 1000000000000.0f;
	for (int32 i = 0; i < ped->m_numNearNetPeds; i++) {
		cNetPedStates *net = (cNetPedStates *)ped->m_nearNetPeds[i];
		CVector dir;
		dir = ((cNetPedState *)net->Get())->m_matrix.GetPosition() - pos;
		dist = dir.MagnitudeSqr();
		if (dist < SQR(2.0f) && ((cNetPedState *)net->Get())->m_nPedState != PED_DEAD) {
			dir *= RecipSqrt(dist);
			cosine = DotProduct(dir, ped->GetForward());
			if (cosine > minCos && dist < minDist) {
				minDist = dist;
				nearestDir = dir;
				nearestNet = net;
			}
		}
	}
	if (!nearestNet) {
		for (int32 i = 0; i < ped->m_numNearPeds; i++) {
			CPed *other = ped->m_nearPeds[i];
			CVector dir;
			dir = other->GetPosition() - pos;
			dist = dir.MagnitudeSqr();
			if (dist < SQR(2.0f) && other->GetPedState() != PED_DEAD) {
				dir *= RecipSqrt(dist);
				cosine = DotProduct(dir, ped->GetForward());
				if (cosine > minCos && dist < minDist && !other->bNeverEverTargetThisPed) {
					minDist = dist;
					nearestDir = dir;
					nearest = other;
				}
			}
		}
		if (!nearest)
			return;
	}
	float heading = CGeneral::LimitRadianAngle(Atan2(-nearestDir.x, nearestDir.y));
	ped->m_fRotationDest = heading;
	ped->m_fRotationCur = heading;
	ped->SetHeading(heading);
}

bool
cPedFightPlayer::StartNextMove(sFightKeys *keys, CPed *ped)
{
	uint8 newMove;
	RestoreCamera(ped);
	sFightMove *move = gpFightMoves->GetMove(m_move);
	int32 num = move->GetNumNext();
	int32 i;
	for (i = 1; i < num; i++) {
		if (m_complete & 1 << i) {
			newMove = move->GetNext(i)->m_move;
			break;
		}
	}
	if (i == move->GetNumNext()) {
		newMove = move->GetNext(0)->m_move;
		i = 0;
	}
	m_next = move->GetNext(i);
	m_next = move->GetNext(i);
	UseMoveEnergy(ped);
	return StartMove(newMove, ped, FIGHTDIR_ANY, true, nil, false);
}

bool
cPedFightPlayer::IsInTime(uint8 now, sFightKey *key, int32 next, uint8 *left)
{
	int32 start = m_times[next - 1];
	start = start != 0xFF ? start : 0;
	uint8 from = (key->m_from + start) % 255;
	uint8 to = (key->m_to + start) % 255;
	if (to < from) {
		if (now < to) {
			*left = now - from - 1;
			return true;
		}
		if (now >= from) {
			*left = now - from;
			return true;
		}
	} else if (now >= from && now < to) {
		*left = now - from;
		return true;
	}
	return false;
}

void
cPedFightPlayer::SetState(uint32 index, uint16 state)
{
	uint32 shift = index % 5 * 3;
	uint16 mask = 7 << shift;
	uint32 word = index / 5;
	m_states[word] = (m_states[word] & ~mask) | state << shift;
}

uint16
cPedFightPlayer::GetState(uint32 index)
{
	return m_states[index / 5] >> index % 5 * 3 & 7;
}

bool
cPedFightPlayer::IsKeyDone(sFightKey *key, uint16 state)
{
	if (key->m_key == 20)
		return true;
	switch (key->m_state) {
	case WISH_DOWN: return state == FIGHTKEY_HELD || state == (FIGHTKEY_HELD | FIGHTKEY_PRESSED);
	case WISH_HELD: return state == FIGHTKEY_HELD;
	case WISH_HELD_AND_RELEASED: return state == (FIGHTKEY_HELD | FIGHTKEY_RELEASED);
	case WISH_PRESSED: return state == (FIGHTKEY_HELD | FIGHTKEY_PRESSED);
	case WISH_TAPPED: return state == (FIGHTKEY_HELD | FIGHTKEY_RELEASED | FIGHTKEY_PRESSED);
	case WISH_UP: return state == 0;
	case WISH_NOT_PRESSED: return !(state >> 2 & 1);
	case WISH_PRESSED_OR_TAPPED:
		return state == (FIGHTKEY_HELD | FIGHTKEY_RELEASED | FIGHTKEY_PRESSED) ||
			state == (FIGHTKEY_HELD | FIGHTKEY_PRESSED);
	default: return false;
	}
}

int32
cPedFightPlayer::GetStateIndex(uint32 next, int32 key)
{
	int32 index = 0;
	sFightMove *move = gpFightMoves->GetMove(m_move);
	for (uint32 i = 1; i < next; i++)
		index += move->GetNext(i)->m_numKeys;
	return index + key;
}

void
cPedFightPlayer::ClearStates(int32 next, CPed *ped)
{
	int32 index = GetStateIndex(next, 0);
	int32 num = gpFightMoves->GetMove(m_move)->GetNext(next)->m_numKeys;
	for (int32 i = 0; i < num; i++)
		SetState(index + i, 0);
	m_times[next - 1] = 0xFF;
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline bool
WantsHeld(uint8 state)
{
	return state < WISH_PRESSED || state == WISH_DOWN || state == WISH_UP;
}

// The keys of a following move: returns true if it has been started
bool
cPedFightPlayer::CheckKeys(int32 n, uint8 now, sFightMove *move, sFightKeys *keys, CPed *ped, bool again, uint8 last)
{
	uint8 left, lastLeft;
	sFightNextMove *next = move->GetNext(n);
	int32 numDone = 0;
	bool any = false;
	if (!again && CheckNextMove(move, n, ped) != 0) {
		ClearStates(n, ped);
		sFightKeys held(0, 0, keys->m_held);
		CheckKeys(n, now, move, &held, ped, true, last);
		m_complete &= ~(1 << n);
		return false;
	}
	bool notStarted = false;
	if (!next->bTimesOfMove)
		notStarted = m_times[n - 1] == 0xFF;
	for (int32 i = 0; i < next->m_numKeys; i++) {
		uint32 index = GetStateIndex(n, i);
		uint16 state = GetState(index);
		sFightKey *key = &next->m_keys[i];
		bool done = IsKeyDone(key, state);
		bool inTime, wasInTime;
		if (notStarted) {
			inTime = false;
			wasInTime = false;
		} else {
			inTime = IsInTime(now, &next->m_keys[i], n, &left);
			wasInTime = IsInTime(last, &next->m_keys[i], n, &lastLeft);
		}
		if (!next->bTimesOfMove && next->bKeysInOrder) { // the keys one after the other
			inTime = false;
			if (!done) {
				if (i == numDone)
					inTime = true;
			} else if (i < next->m_numKeys - 1) {
				if (!IsKeyDone(&next->m_keys[i + 1], GetState(index + 1)))
					inTime = true;
			}
		}
		if (notStarted)
			inTime = i == 0 ? true : inTime;
		if (!again && i == 0) {
			if (inTime) {
				if (!wasInTime && m_held & 1 << n) {
					if (m_complete & 1 << n) {
						StartNextMove(keys, ped);
						sFightKeys held(0, 0, keys->m_released | (keys->m_held & ~keys->m_pressed));
						Process(&held, ped, true);
						Process(keys, ped, false);
						return true;
					}
					if (!next->bKeysInOrder) {
						ClearStates(n, ped);
						sFightKeys held(0, 0, keys->m_released | (keys->m_held & ~keys->m_pressed));
						CheckKeys(n, now, move, &held, ped, true, last);
						m_held &= ~(1 << n);
						return CheckKeys(n, now, move, keys, ped, false, now);
					}
					return false;
				}
			} else if (wasInTime)
				m_held |= 1 << n;
		}
		uint16 change = 0;
		if (inTime) {
			if (numDone < i && !next->bTimesOfMove && !next->bKeysInOrder) {
				ClearStates(n, ped);
				return false;
			}
			any = true;
			uint32 bit = 1 << key->m_key;
			if (keys->m_released & bit) {
				if (state & FIGHTKEY_HELD)
					change |= FIGHTKEY_RELEASED;
			} else if (keys->m_pressed & bit)
				change = FIGHTKEY_HELD | FIGHTKEY_PRESSED;
			else if (keys->m_held & bit) {
				uint8 keyState = key->m_state;
				bool counts;
				if (i != 0 || WantsHeld(keyState))
					counts = true;
				else if (state & FIGHTKEY_PRESSED)
					counts = true;
				else
					counts = false;
				if (counts)
					change |= FIGHTKEY_HELD;
			}
			if (key->m_state == WISH_UP)
				state &= ~FIGHTKEY_HELD;
			if (!again && !next->bTimesOfMove && i == 0 && state != change) {
				uint8 &time = m_times[n - 1];
				if (time == 0xFF)
					time = now;
			}
			state |= change;
			SetState(index, state);
		}
		if (!again) {
			if (IsKeyDone(&next->m_keys[i], state))
				numDone++;
			if (!inTime && wasInTime && i == next->m_numKeys - 1 && numDone != next->m_numKeys && next->bAtOnce &&
				!next->bTimesOfMove && !next->bKeysInOrder) {
				ClearStates(n, ped);
				return false;
			}
		}
	}
	if (!again) {
		if (numDone == next->m_numKeys) {
			uint32 bit = 1 << n;
			m_complete |= bit;
			if (next->bAtOnce && (next->bKeysInOrder || !any)) {
				bool first = false;
				if (!(m_complete & (bit - 1)))
					first = true;
				StartNextMove(keys, ped);
				if (next->bKeysInOrder && first) { // the last key counts again for the new move
					sFightKeys rest(keys->m_released, keys->m_pressed, keys->m_held);
					sFightKey *key = &next->m_keys[next->m_numKeys - 1];
					if (!(rest.m_released & 1 << key->m_key) && key->WantsPressed())
						rest.m_pressed &= ~(1 << key->m_key);
					if (key->WantsReleased())
						rest.m_released &= ~(1 << key->m_key);
					Process(&rest, ped, false);
				} else {
					sFightKeys held(0, 0, keys->m_released | (keys->m_held & ~keys->m_pressed));
					Process(&held, ped, true);
					Process(keys, ped, false);
				}
				return true;
			}
		} else
			m_complete &= ~(1 << n);
	}
	return false;
}

int32
cPedFightPlayer::GetLookMode(CPed *ped)
{
	sFightMove *move = gpFightMoves->GetMove(m_move);
	if (m_opponent) {
		bool look = true;
		if (m_opponent->IsPed() && ((CPed *)m_opponent)->DyingOrDead())
			look = false;
		if (move->GetLookMode() == 4 && !((CPlayerPed *)ped)->unk_23ad18())
			return 2;
		if (move->GetLookMode() == 4 || move->GetLookMode() == 5)
			look = false;
		if (look)
			return move->GetLookMode();
	}
	return 5;
}

void
cPedFightPlayer::Process(sFightKeys *keys, CPed *ped, bool again)
{
	bool half = again ? false : cPedFight::Process(ped, keys->x, keys->y);
	uint8 now = GetProgress(ped) * 254.0f;
	sFightMove *move = gpFightMoves->GetMove(m_move);
	if (!again && half) {
		bool blocked = CheckNextMove(move, 0, ped) != 0;
		if (m_move == move->GetNext(0)->m_move || blocked) { // the same move once more
			struct {
				uint16 states[24];
			} saved;
			if (blocked) {
				StartMove(gpFightMoves->m_special[SPECIALMOVE_IDLE], ped, FIGHTDIR_FRONT, true, nil, false);
				ResetMove(false);
				memcpy(&saved, m_states, sizeof(saved));
			} else {
				memcpy(&saved, m_states, sizeof(saved));
				UseMoveEnergy(ped);
				ResetMove(false);
			}
			StartMove(m_move, ped, FIGHTDIR_ANY, true, nil, false);
			sFightKeys held(0, 0, keys->m_released | (keys->m_held & ~keys->m_pressed));
			Process(&held, ped, true);
			memcpy(m_states, &saved, sizeof(saved));
			Process(keys, ped, false);
		} else if (StartNextMove(keys, ped))
			Process(keys, ped, false);
		return;
	}
	bool look = true;
	if (!((CPlayerPed *)ped)->unk_23ad18() &&
		(gpFightMoves->GetSpecial(SPECIALMOVE_IDLE) == GetMove() ||
			gpFightMoves->GetSpecial(SPECIALMOVE_IDLE2) == GetMove()))
		look = false;
	if (!again && look && m_opponent) {
		CVector pos;
		if (m_opponent->IsPed())
			((CPed *)m_opponent)->GetPedBoneWorldPosition(pos, 2);
		else
			pos = m_opponent->GetPosition();
		TurnTo(ped, pos, GetLookMode(ped));
	}
	if (m_lastTime == 0xFF)
		m_lastTime = now;
	int32 num = move->GetNumNext();
	for (int32 i = 1; i < num; i++)
		if (CheckKeys(i, now, move, keys, ped, again, m_lastTime))
			return;
	m_lastTime = now;
}

void
cPedFightPlayer::UseMoveEnergy(CPed *ped)
{
	sFightMoveWeapon weapon = *GetFightMove().GetWeapon(ped);
	UseEnergy(weapon.m_energy);
}

int32
cPedFightPlayer::CheckNextMove(sFightMove *move, int32 n, CPed *ped)
{
	uint8 newMove = move->GetNext(n)->m_move;
	if (newMove == gpFightMoves->m_special[SPECIALMOVE_BACKWARD] ||
		newMove == gpFightMoves->m_special[SPECIALMOVE_FORWARD] ||
		newMove == gpFightMoves->m_special[SPECIALMOVE_LEFT] || newMove == gpFightMoves->m_special[SPECIALMOVE_RIGHT]) {
		if (ped->IsPlayer() && !((CPlayerPed *)ped)->unk_23ad18())
			return 12;
	}
	return cPedFight::CheckNextMove(move, n, ped);
}

void
cPedFightPlayer::Reset()
{
	ResetMove(false);
}

void
cPedFight::FadeOutAnim()
{
	if (m_assoc) {
		m_assoc->flags |= ASSOC_REPEAT;
		m_assoc->flags |= ASSOC_FADEOUTWHENDONE;
		m_assoc->flags |= ASSOC_DELETEFADEDOUT;
	}
}
