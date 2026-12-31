// The fight of a ped (new in VCS). Every ped has a cPedFightAI at 0x7E0, the player one of a class of its own more
// (CPlayerPed 0xCEC, at 4 of CPlayerFight), both reached through the virtual function at vtable 0x70. The moves, their
// order and the sounds are tables of the resource image (gpFightMoves). Names of the classes and members ours
#pragma once
#include "entity.h"
#include "weapon.h"
#include "stl.h"
class CPed;
class CAnimBlendAssociation;
// where the other one stands
enum eFightDir { FIGHTDIR_FRONT, FIGHTDIR_LEFT, FIGHTDIR_BEHIND, FIGHTDIR_RIGHT, FIGHTDIR_ANY };
struct sFightPhase { // size 8: one animation of a move
	uint16 m_anim; // 0x00
	uint8 m_group; // 0x02
	uint8 m_speedLow, m_speedHigh; // 0x03, 127 = 1.0; without and with full energy
	uint8 m_hitFrom, m_hitTo; // 0x05, percent of the animation
	uint8 m_dir : 3; // 0x07, eFightDir
};
// m_time: 255 = end of the animation; m_hit: only when somebody is hit
struct sFightSound {
	uint16 m_sound;
	uint8 m_time;
	uint8 m_hit : 1;
};
struct sFightMoveWeapon { // size 0x20: what a move does with a set of weapons
	sFightPhase *m_phases; // 0x00
	float m_energy;  // 0x04, needed and used up
	uint64 m_weapons PC_ONLY(__attribute__((aligned(8)))); // 0x08, bit = weapon type
	sFightSound *m_sounds; // 0x10
	uint8 m_damage;  // 0x14
	uint8 m_answer, m_answerWeak; // 0x15, move of the one who is hit, 0xFF = none
	uint8 m_numPhases; // 0x17
	uint8 m_numSounds; // 0x18
	uint16 m_effects; // 0x1A, six indices of two bits: tables in cPedFight::DoHitEffects
	int32 GetBloodChance() { return m_effects & 3; }
	int32 GetBlood() { return (m_effects >> 2) & 3; }
	//! MAYBE: through a local, unlike the ones below: only so it gives the same instructions
	int32 GetBloodPool()
	{
		int32 effects = m_effects;
		return (effects >> 4) & 3;
	}
	int32 GetChunks() { return (m_effects >> 6) & 3; }
	int32 GetSmallChunks() { return (m_effects >> 8) & 3; }
	int32 GetGlassChance() { return (m_effects >> 10) & 3; }
	sFightPhase *ChoosePhase(uint8 dir, int32 *index); // 0x121960
};
// what a key has done, names ours
enum { FIGHTKEY_HELD = 1, FIGHTKEY_RELEASED = 2, FIGHTKEY_PRESSED = 4 };
// what a move wants of a key, names ours
enum eFightKeyWish {
	WISH_HELD,
	WISH_HELD_AND_RELEASED,
	WISH_PRESSED,
	WISH_TAPPED, // pressed and released
	WISH_DOWN, // pressed or held
	WISH_UP,
	WISH_NOT_PRESSED,
	WISH_PRESSED_OR_TAPPED
};
enum { FIGHTCAM_NONE, FIGHTCAM_SHAKE, FIGHTCAM_SHAKE_STRONG, FIGHTCAM_OPPONENT, FIGHTCAM_PED }; // names ours
struct sFightKey { // one key of a move, pressed or held within a time (254 = the whole move)
	uint8 m_key; // bit of sFightKeys
	uint8 m_state; // what has to be done with it: cPedFightAI::CheckKeys
	uint8 m_from, m_to;
	bool WantsHeld() { return m_state < WISH_PRESSED || m_state == WISH_DOWN || m_state == WISH_UP; }
	bool WantsPressed() { return m_state == WISH_DOWN || m_state == WISH_PRESSED || m_state == WISH_PRESSED_OR_TAPPED; }
	bool WantsReleased() { return m_state == WISH_HELD_AND_RELEASED || m_state == WISH_TAPPED; }
};
struct sFightNextMove { // size 0x18: a move that can follow
	uint64 m_weapons PC_ONLY(__attribute__((aligned(8)))); // 0x00
	sFightKey *m_keys; // 0x08
	uint8 m_move;  // 0x0C
	uint8 m_numKeys; // 0x0D
	uint8 m_opponentMove; // 0x0E, 0xFF any, from 0xF0 on a group of moves
	uint8 m_dir : 3; // 0x0F, eFightDir: where the ped stands seen from the opponent
	// names ours. bAtOnce: begins as soon as its keys are done, not at the end of the move before; bTimesOfMove: the
	// times of the keys count from the beginning of the move, otherwise from the first key; bKeysInOrder: one key
	// after the other, without times; bOtherMove turns the condition of m_opponentMove round
	uint8 bAtOnce : 1, bTimesOfMove : 1, bKeysInOrder : 1, bOtherMove : 1;
	uint8 m_combo : 4; // 0x10
	bool CheckOpponent(class cPedFight *fight); // 0x1240D8
	bool IsOpponentGroup(int32 group); // 0x124198
};
struct sFightMove { // size 0x40
	CVector m_push;  // 0x00, force on the opponent, relative to the ped
	CVector m_opponentPos; // 0x10, where the opponent is put
	sFightMoveWeapon *m_weapons; // 0x20
	sFightNextMove *m_next; // 0x24
	uint16 m_blendSpeed; // 0x28
	uint16 m_lookMode : 3;
	bool bHold : 1; // 19: the two are tied together
	bool bNeedsOpponent : 1; // 20
	uint16 m_startEffect : 5; // 21, camera effects (cPedFight::DoCameraEffect)
	uint16 m_hitEffect : 5; // 26
	bool bPush : 1; // 31
	bool unk_28_32 : 1;
	bool bKeepCamera : 1; // 33
	// a ped that does such a move does not flee, seek a car or duck (CPed::SetFlee, SetSeekCar, 0x2190C8)
	bool bCannotBeInterrupted : 1;
	bool CannotBeInterrupted() { return bCannotBeInterrupted; } // name ours
	bool bBlock : 1; // 35
	bool bKeepsCombo : 1; // 36
	bool bIsDeath : 1; // 37
	uint16 m_hitMode : 2;
	bool bCannotBeHit : 1;
	// names ours, after the moves that have them
	bool bIsShovedFall : 1; // flies back after a push
	bool bOnFloor : 1;
	bool bCanBeSlowed : 1; // held from behind; much slower with gbSlowFights
	// 1: the attack timer of the player runs until the end of the animation, 2: the ped is off balance
	// (CPed::IsOffBalance)
	uint16 m_downFlags : 2;
	uint16 unk_28_46 : 2;
	int32 LosesBalance() { return m_downFlags & 2; }
	uint8 m_opponentMove; // 0x2E, the move of the other one, 0xFF = none
	uint8 m_numNext; // 0x2F
	uint8 m_numWeapons; // 0x30
	uint8 m_parent;  // 0x31, its following moves come after the own ones, 0xFF = none
	uint8 m_walkForce; // 0x32, 255 = 10.0
	uint8 unk_33[13];
	sFightMoveWeapon *GetWeapon(CPed *ped);  // 0x120D50, name ours, for the weapon in the hand of the ped
	sFightMoveWeapon *GetWeapon(eWeaponType type); // 0x120D80
	sFightNextMove *GetNext(int32 i); // 0x1244A0
	int32 GetNumNext(); // 0x1244F8
	bool GetHold() { return bHold; }
	bool GetNeedsOpponent() { return bNeedsOpponent; }
	int32 GetHitMode() { return m_hitMode; } // 2: the hit goes on in front of the ped (FightStrike)
	bool GetPush() { return bPush; }
	int32 GetStartEffect() { return m_startEffect; }
	int32 GetHitEffect() { return m_hitEffect; }
	int32 GetLookMode() { return m_lookMode; }
	bool DelaysAttack() { return m_downFlags & 1; }
	bool GetHold_(); // 0x4726E8, the same as GetHold, not inline at the player
	bool GetBlock(); // 0x4726D0
};
enum eSpecialFightMove { // index of sFightMoves::m_special
	SPECIALMOVE_IDLE,
	SPECIALMOVE_IDLE2,
	SPECIALMOVE_ROUNDHOUSE,
	SPECIALMOVE_FLEE,
	SPECIALMOVE_DEAD,
	SPECIALMOVE_DIE,
	SPECIALMOVE_FORWARD,
	SPECIALMOVE_BACKWARD,
	SPECIALMOVE_LEFT,
	SPECIALMOVE_RIGHT,
	SPECIALMOVE_BLOCKED,
	SPECIALMOVE_FALL
};
struct sFightAnim { // size 0x20, where an animation hits (CPed::FightStrike, CPed::HoldPed)
	CVector m_offset; // 0x00, of the hand when two peds are tied together
	uint16 m_anim; // 0x10
	uint8 m_group; // 0x12
	uint8 m_bone; // 0x13
	float m_reach; // 0x14, in front of the ped
	float m_radius; // 0x18
	int32 m_onlyOpponent; // 0x1C
};
struct sFightAnims {
	sFightAnim *m_anims; // 0x00
	int32 m_num; // 0x04
	uint8 GetBone(uint8 group, uint16 anim); // 0x124218
	sFightAnim *Find(uint8 group, uint16 anim); // 0x124270
	int32 GetOnlyOpponent(uint8 group, uint16 anim); // 0x1242C0
	float GetReach(uint8 group, uint16 anim); // 0x124318
	float GetRadius(uint8 group, uint16 anim); // 0x124370, 0.3 if not found
};
struct sFightMoves {
	uint8 **m_groups; // 0x00, lists of moves that end with 0xFF
	uint8 unk_04[4];
	sFightMove *m_moves; // 0x08
	uint8 unk_0C[4];
	sFightAnims m_anims; // 0x10
	CEntity *m_cameraEntity; // 0x18, the ped whose fight holds the camera
	uint8 m_special[12]; // 0x1C, numbers of moves
	bool IsIdle(CPed *ped); // 0x123578, the ped does one of the two moves between two attacks
	int32 GetWalkKind(int32 move); // 0x123530
	bool IsInGroup(int32 group, int32 move); // 0x1241D0
	bool IsMelee(CWeapon *weapon); // 0x1243D0
	sFightMove *GetMove(int32 move) { return &m_moves[move]; }
	uint8 GetSpecial(int32 i) { return m_special[i]; }
	bool IsSpecial(int32 i, int32 move) { return m_special[i] == move; }
	void SetCameraEntity(CEntity *entity)
	{
		if (m_cameraEntity)
			m_cameraEntity->CleanUpOldReference(&m_cameraEntity);
		m_cameraEntity = entity;
		if (entity)
			entity->RegisterReference(&m_cameraEntity);
	}
};
extern sFightMoves *gpFightMoves; // 0x481960
struct sFightKeys {
	uint32 m_released, m_pressed, m_held;
	float x, y;
	sFightKeys() {}
	sFightKeys(uint32 released, uint32 pressed, uint32 held)
	{
		m_released = released;
		m_pressed = pressed;
		m_held = held;
		x = 0.0f;
		y = 0.0f;
	}
}; // the input of a fight; keys 0xF, 0x15 to 0x1E are facts, not buttons
class cPedFight {
public: // size 0x2C, vtable 0x48F6E0
	float m_energy;  // 0x00, 0 to 255
	CAnimBlendAssociation *m_assoc; // 0x04
	uint8 m_move;  // 0x08
	uint32 bPastHalf : 1;
	bool bIsHeld : 1, bIsHolding : 1;
	uint32 bLosesOpponentAfterMove : 1;
	bool bWasPushed : 1;
	uint32 bUnk08_13 : 1, bUnk08_14 : 1;
	uint32 bSoundPlayed : 1; // 15
	uint32 bLooking : 1; // 16
	uint32 m_combo : 4; // 17
	uint32 m_keys : 11; // 21, state of the keys that are facts
	CEntity *m_opponent; // 0x0C
	int32 m_phase;  // 0x10
	sFightNextMove *m_next; // 0x14
	_STL::vector<CEntity *> m_hits; // 0x18, who was hit by this move

	virtual int32 GetMove() = 0; // vtable 0x08
	// 0x0C, 0x121C90: here the opponent's answer
	virtual bool StartMove(uint8 move, CPed *ped, int32 dir, bool unk1, CPed *attacker, bool unk2);
	virtual int32 GetLookMode(CPed *ped) = 0; // 0x10
	virtual void Start(CPed *ped); // 0x14, 0x126110: when the ped enters PED_FIGHT
	virtual void SetOpponent(CPed *ped, CEntity *opponent, bool now); // 0x18, 0x121DF0
	virtual void Release(CPed *ped); // 0x1C, 0x122E58
	// 0x20, 0x123D88: 0 = possible, otherwise the reason
	virtual int32 CheckNextMove(sFightMove *move, int32 next, CPed *ped);
	virtual void Reset() = 0; // 0x24

	cPedFight(); // 0x120DC8
	sFightMove &GetFightMove() { return *gpFightMoves->GetMove(GetMove()); }
	void CheckPed(CPed *ped); // 0x120E38
	void PlayPartial(CPed *ped, CAnimBlendAssociation *assoc); // 0x1211F8
	bool DoSpecialMove(CPed *ped, sFightPhase *phase); // 0x1212A0
	float GetPhaseSpeed(CPed *ped); // 0x121478
	sFightPhase *ChoosePhase(CPed *ped, int32 *index, uint8 move, int32 *dir); // 0x121550
	void StopPartial(CPed *ped); // 0x121628
	bool StartPhase(CPed *ped, sFightPhase *phase, bool partial, int32 index, int32 *dir); // 0x121688
	float GetProgress(CPed *ped); // 0x121EA8
	uint8 ChooseMove(CPed *ped, uint8 oldMove, uint8 move, bool unk); // 0x121FA0
	uint8 PrepareMove(CPed *ped, uint8 oldMove, uint8 move, bool unk1, CPed *attacker); // 0x122088
	void PlaceOpponent(CPed *ped); // 0x1222C0
	CVector FindCameraPos(CPed *ped, const CVector &target); // 0x122718
	void SetCameraToOpponent(CPed *ped, const CVector &target); // 0x122B48
	void SetCameraToPed(CPed *ped, const CVector &target); // 0x122C08
	void DoCameraEffect(CPed *ped, uint32 effect); // 0x122CC0
	void RestoreCamera(CPed *ped); // 0x122F08
	void ClearAnim(); // 0x123250
	bool TurnTo(CPed *ped, const CVector &target, int32 mode); // 0x123258
	bool UseEnergy(float energy); // 0x123600 (wrong name in the table: CFont::SetOutlineColor)
	void RecoverEnergy(CPed *ped); // 0x123658
	bool PassesHalf(float progress); // 0x123720
	void Walk(CPed *ped, float x, float y); // 0x1237A0
	void ProcessWalk(CPed *ped, sFightKeys *keys); // 0x123B78
	bool Process(CPed *ped, float x, float y); // 0x123BA8, x and y are not used
	bool IsOutsideHitTime(CPed *ped); // 0x1243E8
	bool CanHold(CPed *ped, CPed *opponent); // 0x124540
	void StartHold(CPed *ped); // 0x124640
	void EndHold(CPed *ped, bool resetOpponent); // 0x124718
	void EndHolds(CPed *ped, bool resetOpponent); // 0x124818
	void SetSpecialMove(int32 special, CPed *ped, bool unk); // 0x1248D8
	int32 GetAnswer(CPed *attacker, sFightMoveWeapon *weapon, bool strong); // 0x124990
	void GetHit(CPed *ped, sFightMove *move, eWeaponType weapon, int32 dir, bool strong, CPed *attacker); // 0x124A10
	bool SetKey(sFightKeys *keys, int32 key, bool down); // 0x124B48
	bool UpdateKeys(CPed *ped, sFightKeys *keys); // 0x124C20
	void AddHit(CEntity *entity); // 0x1253A8
	bool HasHit(CEntity *entity);  // 0x125520: is in m_hits
	void ClearHits(); // 0x125568
	void PlaySound(CPed *ped, int32 move, eWeaponType weapon, bool hit); // 0x125578
	// 0x125830
	void DoHitEffects(
		CEntity *victim, int32 move, eWeaponType weapon, const CVector &pos, const CVector &dir, float force);
	bool IsInShovedFall();
	bool IsBusy(CPed *ped); // 0x125FC0
	void LimitSpeed(CPed *ped, CVector2D &speed); // 0x126060
	bool IsBlocking(); // name ours
	bool IsInHoldMove(); // name ours
	void FadeOutAnim(); // 0x32C298, called by CCopPed::SetArrestPlayer
};
class cPedFightAI : public cPedFight {
public: // size 0x30, vtable 0x4916E8: the one at 0x7E0 of CPed
	uint8 m_nextMove; // 0x2C, 0xFF = none
	uint8 m_nextTime; // 0x2D, 254 = end of the animation
	uint8 m_style;  // 0x2E
	uint8 m_situation : 4; // 0x2F
	uint8 m_wait : 4;
	cPedFightAI(); // 0x3CC198
	int32 GetMove(); // 0x3CC208
	bool StartMove(uint8 move, CPed *ped, int32 dir, bool unk1, CPed *attacker, bool unk2); // 0x3CC2B8
	int32 GetLookMode(CPed *ped); // 0x3CD180
	void Start(CPed *ped); // 0x3CD5F0
	int32 CheckNextMove(sFightMove *move, int32 next, CPed *ped); // 0x3CD500
	void Reset(); // 0x3CD4E0
	void ResetMove(); // 0x3CC210
	void SetStyle(CPed *ped); // 0x3CC4D8, called when the kind of fighter changes with the ped stats
	bool CheckKeys(sFightMove *move, uint8 next, sFightKeys *keys); // 0x3CC580
	bool ChooseNextMove(sFightKeys *keys, CPed *ped); // 0x3CC6D0
	uint8 GetRealMove(CPed *ped, uint8 next); // 0x3CCD30
	bool GetKeyTimes(sFightMove *move, uint8 next, uint8 *from, uint8 *length, uint8 *rest, float progress); // 0x3CCDA0
	void StartNextMove(CPed *ped); // 0x3CCF70
	void GetWalk(CPed *ped, float *x, float *y); // 0x3CD058
	void Process(sFightKeys *keys, CPed *ped); // 0x3CD208
	void GetKeys(CPed *ped, sFightKeys *keys); // 0x3CD5C0
};
class CPad;
class cPedFightPlayer : public cPedFight {
public: // size 0x98, vtable 0x490DA8: at 4 of CPlayerFight
	uint16 m_states[24]; // 0x2C, three bits for every key of the following moves
	uint32 m_complete; // 0x5C, bits of the following moves whose keys are complete
	uint32 m_held; // 0x60, bits of the following moves whose time was over once
	uint8 m_times[48]; // 0x64, when the first key was pressed; 254 = end of the animation, 0xFF = not yet
	uint8 m_lastTime; // 0x94
	int8 m_stickX, m_stickY; // 0x95, seen from the ped
	cPedFightPlayer(); // 0x329C68
	int32 GetMove(); // 0x329CB0
	bool StartMove(uint8 move, CPed *ped, int32 dir, bool unk1, CPed *attacker, bool unk2); // 0x329CB8
	int32 GetLookMode(CPed *ped); // 0x32BB80
	int32 CheckNextMove(sFightMove *move, int32 next, CPed *ped); // 0x32C1B0
	void Reset(); // 0x32C278
	void ResetMove(bool keepTimes); // 0x32A040
	// 0x32A130
	void AddStick(sFightKeys *keys, int32 x, int32 y, int32 oldX, int32 oldY, int32 leftKey, int32 rightKey,
		int32 upKey, int32 downKey);
	void GetKeys(CPed *ped, CPad *pad, sFightKeys *keys); // 0x32A288
	void SetStyle(CPed *ped); // 0x32AA78
	void TurnToNearest(CPed *ped); // 0x32AB20
	bool StartNextMove(sFightKeys *keys, CPed *ped); // 0x32AF08
	bool IsInTime(uint8 now, sFightKey *key, int32 next, uint8 *left); // 0x32B020
	void SetState(uint32 index, uint16 state); // 0x32B0C8
	uint16 GetState(uint32 index); // 0x32B120
	bool IsKeyDone(sFightKey *key, uint16 state); // 0x32B160
	int32 GetStateIndex(uint32 next, int32 key); // 0x32B220
	void ClearStates(int32 next, CPed *ped); // 0x32B2B8; ped is not used (the callers in CheckKeys load it)
	// 0x32B368
	bool CheckKeys(int32 next, uint8 now, sFightMove *move, sFightKeys *keys, CPed *ped, bool again, uint8 last);
	void Process(sFightKeys *keys, CPed *ped, bool again); // 0x32BC90
	void UseMoveEnergy(CPed *ped); // 0x32C130
};
// 0x1792A0, 0x179330
struct sFightRange {
	float m_from, m_to;
	int32 m_kind;
	float m_weight;
	float GetWeight(float value);
	static float GetValue(int32 kind, CPed *ped, CEntity *opponent);
};
struct sFightStyleMove {
	uint16 m_move;
	uint8 *m_weights;
}; // a weight for every situation
struct sFightStyle { // size 0x2C
	int32 m_pedStat; // 0x00
	uint8 m_walkForce; // 0x04, 255 = 1.0
	uint8 m_numRanges; // 0x05
	sFightRange *m_ranges; // 0x08
	sFightStyleMove *m_moves; // 0x0C
	uint8 m_numMoves; // 0x10
	uint8 unk_11[0x1B];
	int32 FindMove(sFightNextMove *next); // 0x179410
	int32 GetSituation(CPed *ped, CEntity *opponent); // 0x179450
};
class cFightStyles {
public:
	sFightStyle *m_styles; // 0x00
	uint16 m_numStyles; // 0x04
	int32 GetStyle(int32 pedStat); // 0x179530
	int32 GetStyle(CPed *ped); // 0x179578
};
extern cFightStyles *gpFightStyles; // 0x4860E0
#include "ped.h" // at the end: CPed has a cPedFightAI as a member

// before the two of sFightMove, which are therefore not inline in them
inline bool
cPedFight::IsBlocking()
{
	return GetFightMove().GetBlock();
}

inline bool
cPedFight::IsInHoldMove()
{
	return GetFightMove().GetHold_();
}

inline bool
sFightMove::GetBlock()
{
	return bBlock;
}

inline bool
sFightMove::GetHold_()
{
	return bHold;
}
extern const float gfHoldDistance; // 0x4AC864, PedFight.cpp
extern const int32 aKeyFlags[]; // PedFightNames.cpp
void FightAnimCB(CAnimBlendAssociation *assoc, void *arg); // 0x1D6D48
